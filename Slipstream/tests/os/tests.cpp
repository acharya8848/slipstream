#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <thread>

extern "C" {
#include <sys/socket.h>
}

#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/pipe.hpp"
#include "os/serversocket.hpp"
#include "os/signal.hpp"
#include "os/streamsocket.hpp"

TEST(OSTest, NoReadySignalTimeout) {
	// Setup
	InterProcessSignal signal{};
	bool			   unblocked{false};

	// Execute
	std::thread child_thread([&]() { unblocked = signal.wait_ready(10); });
	child_thread.join();

	// Validate
	EXPECT_FALSE(unblocked);
}

TEST(OSTest, ReadySignalHit) {
	// Setup
	InterProcessSignal signal{};
	bool			   unblocked{false};

	// Execute
	std::thread child_thread([&]() { unblocked = signal.wait_ready(10); });
	signal.send_ready();
	child_thread.join();

	// Validate
	EXPECT_TRUE(unblocked);
}

TEST(OSTest, PipeWriteRead) {
	// Setup
	Pipe pipe;
	char byte = '\x1';

	// Execute
	while(pipe.push(&byte, 1) != 1) {}
	while(pipe.pull(&byte, 1) != 1) {}

	// Validate
	EXPECT_EQ('\x1', byte);
}

TEST(OSTest, EPollTracking) {
	// Setup
	Pipe  pipe;
	EPoll epoll;
	char  byte = '\x1';
	bool  ready = false;

	// Execute
	epoll.track_input_edge_triggered(pipe.get_read_fd());
	ASSERT_EQ(epoll.tracked_fds_count(), 1);
	std::thread child_thread([&]() { ready = epoll.wait(10); });
	pipe.push(&byte, 1);
	child_thread.join();

	// Validate
	EXPECT_TRUE(ready);
}

TEST(OSTest, EPollUnTracking) {
	// Setup
	Pipe  pipe;
	EPoll epoll;
	char  byte = '\x1';
	bool  ready = false;

	// Execute
	epoll.track_input_edge_triggered(pipe.get_read_fd());
	ASSERT_EQ(epoll.tracked_fds_count(), 1);
	epoll.untrack_input_edge_triggered(pipe.get_read_fd());
	ASSERT_EQ(epoll.tracked_fds_count(), 0);
	std::thread child_thread([&]() { ready = epoll.wait(10); });
	pipe.push(&byte, 1);
	child_thread.join();

	// Validate
	EXPECT_FALSE(ready);
}

TEST(OSTest, SocketRawReceive_NoInterrupt) {
	// Setup
	Pipe					 pipe;
	FileDescriptor			 pipe_read_fd{pipe.get_read_fd()()};
	StreamSocket			 socket(pipe_read_fd);
	std::array<std::byte, 1> bytes;

	// Execute
	while(pipe.push("\x1", 1) != 1) {}
	while(socket.recv(bytes.data(), 1) != 1) {}

	// Validate
	EXPECT_EQ(bytes.at(0), std::byte(1));
}

TEST(OSTest, SocketRawReceive_Interrupt) {
	// Setup
	Pipe					  pipe;
	FileDescriptor			  pipe_read_fd{pipe.get_read_fd()()};
	StreamSocket			  socket(pipe_read_fd);
	std::array<std::byte, 64> bytes;

	// Execute
	// Start writing
	bool		write_started{false};
	std::thread write_thread{[&]() {
		write_started = true;
		for(int i = 0; i < 16; i++) {
			while(pipe.push("\x1", 1) != 1) {}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		for(int i = 0; i < 16; i++) {
			while(pipe.push("\x1", 1) != 1) {}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		for(int i = 0; i < 16; i++) {
			while(pipe.push("\x1", 1) != 1) {}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		for(int i = 0; i < 16; i++) {
			while(pipe.push("\x1", 1) != 1) {}
		}
	}};
	// Wait for the writes to begin
	while(!write_started) { std::this_thread::yield(); }
	// Continuously read until we get to 64 bytes of data
	int64_t total_read_bytes{0};
	while(total_read_bytes != 64) {
		// socket read
		int64_t read_bytes{0};
		if((read_bytes = socket.recv(bytes.data() + total_read_bytes, (64 - static_cast<size_t>(total_read_bytes)))) < 0) { continue; }
		total_read_bytes += read_bytes;
	}
	// Wait for writer to end
	write_thread.join();

	// Validate
	EXPECT_EQ(bytes.at(63), std::byte(1));
}

TEST(OSTest, SocketRawSend_NoInterrupt) {
	// Setup
	Pipe					 pipe;
	FileDescriptor			 pipe_write_fd{pipe.get_write_fd()()};
	StreamSocket			 socket(pipe_write_fd);
	std::array<std::byte, 1> bytes;

	// Execute
	while(socket.send(reinterpret_cast<const std::byte *>("\x1"), 1) != 1) {}
	while(pipe.pull(bytes.data(), 1) != 1) {}

	// Validate
	EXPECT_EQ(bytes.at(0), std::byte(1));
}

TEST(OSTest, SocketRawSend_Interrupt) {
	// Setup
	Pipe					  pipe;
	FileDescriptor			  pipe_write_fd{pipe.get_write_fd()()};
	StreamSocket			  socket(pipe_write_fd);
	std::array<std::byte, 64> bytes;

	// Execute
	// Start writing
	bool		write_started{false};
	std::thread write_thread{[&]() {
		write_started = true;
		for(int i = 0; i < 4; i++) {
			// Write 16 bytes at once
			socket.send(reinterpret_cast<const std::byte *>("\x1\x1\x1\x1\x1\x1\x1\x1\x1\x1\x1\x1\x1\x1\x1\x1"), 16);
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
	}};
	// Wait for the writes to begin
	while(!write_started) { std::this_thread::yield(); }
	// Continuously read until we get to 64 bytes of data
	int64_t total_read_bytes{0};
	while(total_read_bytes != 64) {
		// socket read
		int64_t read_bytes{0};
		if((read_bytes = pipe.pull(bytes.data() + total_read_bytes, (64 - static_cast<size_t>(total_read_bytes)))) < 0) { continue; }
		total_read_bytes += read_bytes;
	}
	// Wait for writer to end
	write_thread.join();

	// Validate
	EXPECT_EQ(bytes.at(63), std::byte(1));
}
TEST(OSTest, SocketUnitReceive) {
	// Setup
	Pipe		   pipe;
	FileDescriptor pipe_read_fd{pipe.get_read_fd()()};
	StreamSocket   socket(pipe_read_fd);

	struct DataUnit {
		uint64_t one{0};
		uint64_t two{0};
		uint64_t three{0};
	};
	struct DataUnit dataunit_orig = {.one = 1, .two = 2, .three = 3};
	struct DataUnit dataunit_copy;

	// Execute
	pipe.push(reinterpret_cast<std::byte *>(&dataunit_orig), sizeof(DataUnit));
	socket.recv(reinterpret_cast<std::byte *>(&dataunit_copy), sizeof(DataUnit));

	// Validate
	EXPECT_EQ(dataunit_copy.one, dataunit_orig.one);
	EXPECT_EQ(dataunit_copy.two, dataunit_orig.two);
	EXPECT_EQ(dataunit_copy.three, dataunit_orig.three);
}

TEST(OSTest, SocketUnitReceive_MT) {
	// Setup
	Pipe		   pipe;
	FileDescriptor pipe_read_fd{pipe.get_read_fd()()};
	StreamSocket   socket(pipe_read_fd);

	struct DataUnit {
		uint64_t one{0};
		uint64_t two{0};
		uint64_t three{0};
	};
	struct DataUnit dataunit_orig = {.one = 1, .two = 2, .three = 3};
	struct DataUnit dataunit_copy;

	// Execute
	std::thread child_thread([&]() { socket.recv_one<DataUnit>(dataunit_copy); });
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	pipe.push(reinterpret_cast<void *>(&dataunit_orig), sizeof(DataUnit));
	child_thread.join();

	// Validate
	EXPECT_EQ(dataunit_copy.one, dataunit_orig.one);
	EXPECT_EQ(dataunit_copy.two, dataunit_orig.two);
	EXPECT_EQ(dataunit_copy.three, dataunit_orig.three);
}

TEST(OSTest, ClientServerConnectionTest) {
	// Setup + Execute
	// Server setup
	StreamSocket server_client_stream_socket;
	EXPECT_TRUE(ServerSocket::getInstance().listen("3773", [&](StreamSocket &&client_stream_socket) {
		// Move the socket into our local scope
		server_client_stream_socket = std::move(client_stream_socket);
	}));
	std::thread server_accept_thread{[&]() { ServerSocket::getInstance().start_listening(); }};
	// Client setup
	StreamSocket stream_socket{"localhost", "3773"};
	ServerSocket::getInstance().stop();
	server_accept_thread.join();

	// Validate
	EXPECT_TRUE(server_client_stream_socket.is_valid());
}

TEST(OSTest, ClientServerCommunicationTest_NoInterrupt) {
	// Setup + Execute
	// Server setup
	StreamSocket server_client_stream_socket;
	ServerSocket::getInstance().listen("3774",
									   [&](StreamSocket &&client_stream_socket) { server_client_stream_socket = std::move(client_stream_socket); });
	std::thread server_accept_thread{[&]() { ServerSocket::getInstance().start_listening(); }};
	// Client setup
	StreamSocket client_socket{"localhost", "3774"};
	ServerSocket::getInstance().stop();
	server_accept_thread.join();

	struct Data {
		uint64_t one;
		uint64_t two;
		uint64_t three;
		uint64_t four;
		uint64_t five;
	};
	Data data_orig{.one = 1, .two = 2, .three = 3, .four = 4, .five = 5};
	Data data_copy;

	// Execute
	bool server_send_okay = server_client_stream_socket.send_one(data_orig);
	bool client_receive_okay = client_socket.recv_one(data_copy);

	// Validate
	EXPECT_TRUE(server_send_okay);
	EXPECT_TRUE(client_receive_okay);
	EXPECT_EQ(data_orig.one, data_copy.one);
	EXPECT_EQ(data_orig.two, data_copy.two);
	EXPECT_EQ(data_orig.three, data_copy.three);
	EXPECT_EQ(data_orig.four, data_copy.four);
	EXPECT_EQ(data_orig.five, data_copy.five);
}

TEST(OSTest, ClientServerCommunicationTest_Interrupt) {
	// Setup + Execute
	// Server setup
	StreamSocket server_client_stream_socket;
	ServerSocket::getInstance().listen("3775",
									   [&](StreamSocket &&client_stream_socket) { server_client_stream_socket = std::move(client_stream_socket); });
	std::thread server_accept_thread{[&]() { ServerSocket::getInstance().start_listening(); }};
	// Client setup
	StreamSocket client_socket{"localhost", "3775"};
	ServerSocket::getInstance().stop();
	server_accept_thread.join();

	struct Data {
		uint64_t one;
		uint64_t two;
		uint64_t three;
		uint8_t	 four;
		uint8_t	 five;
	};
	Data data_orig{.one = 1, .two = 2, .three = 3, .four = 4, .five = 5};
	Data data_copy;

	// Execute
	// Send each piece with a delay
	bool server_send_okay{true};
	bool client_receive_okay{false};
	// Receive in bulk
	std::thread client_receive_thread([&]() {
		// Receive everything written from the other end
		client_receive_okay =
			client_socket.recv_one(reinterpret_cast<std::byte *>(&data_copy),
								   (sizeof(Data::one) + sizeof(Data::two) + sizeof(Data::three) + sizeof(Data::four) + sizeof(Data::five)));
	});
	std::thread server_send_thread([&]() {
		server_send_okay &= server_client_stream_socket.send_one(reinterpret_cast<std::byte *>(&data_orig.one), sizeof(Data::one));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay &= server_client_stream_socket.send_one(reinterpret_cast<std::byte *>(&data_orig.two), sizeof(Data::two));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay &= server_client_stream_socket.send_one(reinterpret_cast<std::byte *>(&data_orig.three), sizeof(Data::three));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay &= server_client_stream_socket.send_one(reinterpret_cast<std::byte *>(&data_orig.four), sizeof(Data::four));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay &= server_client_stream_socket.send_one(reinterpret_cast<std::byte *>(&data_orig.five), sizeof(Data::five));
	});

	server_send_thread.join();
	client_receive_thread.join();

	// Validate
	EXPECT_TRUE(server_send_okay);
	EXPECT_TRUE(client_receive_okay);
	EXPECT_EQ(data_orig.one, data_copy.one);
	EXPECT_EQ(data_orig.two, data_copy.two);
	EXPECT_EQ(data_orig.three, data_copy.three);
	EXPECT_EQ(data_orig.four, data_copy.four);
	EXPECT_EQ(data_orig.five, data_copy.five);
}

TEST(OSTest, MultiClientServerCommunicationTest_Interrupt) {
	// Setup + Execute
	// Server setup
	StreamSocket server_client_stream_socket_3776;
	StreamSocket server_client_stream_socket_3777;
	ServerSocket::getInstance().listen(
		"3776", [&](StreamSocket &&client_stream_socket) { server_client_stream_socket_3776 = std::move(client_stream_socket); });
	ServerSocket::getInstance().listen(
		"3777", [&](StreamSocket &&client_stream_socket) { server_client_stream_socket_3777 = std::move(client_stream_socket); });
	std::thread server_accept_thread{[&]() { ServerSocket::getInstance().start_listening(); }};
	// Client setup
	StreamSocket client_socket_3776{"localhost", "3776"};
	StreamSocket client_socket_3777{"localhost", "3777"};
	ServerSocket::getInstance().stop();
	server_accept_thread.join();

	struct Data {
		uint64_t one;
		uint64_t two;
		uint64_t three;
		uint8_t	 four;
		uint8_t	 five;
	};
	Data data_orig{.one = 1, .two = 2, .three = 3, .four = 4, .five = 5};
	Data data_copy_3776;
	Data data_copy_3777;

	// Execute
	// Send each piece with a delay
	bool server_send_okay_3776{true};
	bool client_receive_okay_3776{false};
	bool server_send_okay_3777{true};
	bool client_receive_okay_3777{false};
	// Receive in bulk
	std::thread client_receive_thread([&]() {
		// Receive everything written from the other end
		client_receive_okay_3776 =
			client_socket_3776.recv_one(reinterpret_cast<std::byte *>(&data_copy_3776),
										(sizeof(Data::one) + sizeof(Data::two) + sizeof(Data::three) + sizeof(Data::four) + sizeof(Data::five)));
		client_receive_okay_3777 =
			client_socket_3777.recv_one(reinterpret_cast<std::byte *>(&data_copy_3777),
										(sizeof(Data::one) + sizeof(Data::two) + sizeof(Data::three) + sizeof(Data::four) + sizeof(Data::five)));
	});
	std::thread server_send_thread([&]() {
		server_send_okay_3776 &= server_client_stream_socket_3776.send_one(reinterpret_cast<std::byte *>(&data_orig.one), sizeof(Data::one));
		server_send_okay_3777 &= server_client_stream_socket_3777.send_one(reinterpret_cast<std::byte *>(&data_orig.one), sizeof(Data::one));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay_3776 &= server_client_stream_socket_3776.send_one(reinterpret_cast<std::byte *>(&data_orig.two), sizeof(Data::two));
		server_send_okay_3777 &= server_client_stream_socket_3777.send_one(reinterpret_cast<std::byte *>(&data_orig.two), sizeof(Data::two));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay_3776 &= server_client_stream_socket_3776.send_one(reinterpret_cast<std::byte *>(&data_orig.three), sizeof(Data::three));
		server_send_okay_3777 &= server_client_stream_socket_3777.send_one(reinterpret_cast<std::byte *>(&data_orig.three), sizeof(Data::three));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay_3776 &= server_client_stream_socket_3776.send_one(reinterpret_cast<std::byte *>(&data_orig.four), sizeof(Data::four));
		server_send_okay_3777 &= server_client_stream_socket_3777.send_one(reinterpret_cast<std::byte *>(&data_orig.four), sizeof(Data::four));
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		server_send_okay_3776 &= server_client_stream_socket_3776.send_one(reinterpret_cast<std::byte *>(&data_orig.five), sizeof(Data::five));
		server_send_okay_3777 &= server_client_stream_socket_3777.send_one(reinterpret_cast<std::byte *>(&data_orig.five), sizeof(Data::five));
	});

	server_send_thread.join();
	client_receive_thread.join();

	// Validate
	EXPECT_TRUE(server_send_okay_3776);
	EXPECT_TRUE(server_send_okay_3777);
	EXPECT_TRUE(client_receive_okay_3776);
	EXPECT_TRUE(client_receive_okay_3777);
	EXPECT_EQ(data_orig.one, data_copy_3776.one);
	EXPECT_EQ(data_orig.one, data_copy_3777.one);
	EXPECT_EQ(data_orig.two, data_copy_3776.two);
	EXPECT_EQ(data_orig.two, data_copy_3777.two);
	EXPECT_EQ(data_orig.three, data_copy_3776.three);
	EXPECT_EQ(data_orig.three, data_copy_3777.three);
	EXPECT_EQ(data_orig.four, data_copy_3776.four);
	EXPECT_EQ(data_orig.four, data_copy_3777.four);
	EXPECT_EQ(data_orig.five, data_copy_3776.five);
	EXPECT_EQ(data_orig.five, data_copy_3777.five);
}
