#include "os/clientsocket.hpp"
#include "os/serversocket.hpp"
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
	epoll.untrack_input_edge_triggered(pipe.get_read_fd());
	std::thread child_thread([&]() { ready = epoll.wait(10); });
	pipe.push(&byte, 1);
	child_thread.join();

	// Validate
	EXPECT_FALSE(ready);
}

TEST(OSTest, SocketRawReceive) {
	// Setup
	Pipe					 pipe;
	FileDescriptor			 pipe_read_fd{pipe.get_read_fd()()};
	StreamSocket			 socket(pipe_read_fd);
	std::array<std::byte, 1> bytes;

	// Execute
	while(pipe.push("\x1", 1) != 1) {}
	socket.recv(bytes.data(), 1);

	// Validate
	EXPECT_EQ(bytes.at(0), std::byte(1));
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
	pipe.push(reinterpret_cast<void *>(&dataunit_orig), sizeof(DataUnit));
	socket.recv(reinterpret_cast<void *>(&dataunit_copy), sizeof(DataUnit));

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

TEST(OSTest, ServerSocketAcceptTest) {
	// Setup
	ServerSocket   server_socket{}; // Default port 3773
	FileDescriptor serverside_client_socket_fd{-1};

	// Execute
	std::thread	 child_thread([&]() { serverside_client_socket_fd = server_socket.ss_accept(); });
	ClientSocket client_socket{"localhost", "3773"};
	child_thread.join();

	// Validate
	EXPECT_NE(serverside_client_socket_fd(), -1);
}
