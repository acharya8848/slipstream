#include <cstddef>
#include <gtest/gtest.h>
#include <thread>

#include "connman/connman.hpp"
#include "data/data.hpp"
#include "os/serversocket.hpp"
#include "os/streamsocket.hpp"

// Test data
static const SlipStreamData::FrameHeader trade_data_packet_header{
	.body_len = sizeof(SlipStreamData::Trade), .msg_type = SlipStreamData::MessageType::Trade, .version = 1};
static const SlipStreamData::Trade				trade_data_packet{.symbol = {std::byte('\x0'),
																			 std::byte('\x1'),
																			 std::byte('\x2'),
																			 std::byte('\x3'),
																			 std::byte('\x4'),
																			 std::byte('\x5'),
																			 std::byte('\x6'),
																			 std::byte('\x7'),
																			 std::byte('\x8'),
																			 std::byte('\x9'),
																			 std::byte('\x10'),
																			 std::byte('\x11'),
																			 std::byte('\x12'),
																			 std::byte('\x13'),
																			 std::byte('\x14'),
																			 std::byte('\x15')},
																  .ts_ns = 1798094865,
																  .id = 1798094879,
																  .px = 100000,
																  .qty = 100000,
																  .aggressor = SlipStreamData::Aggressor::Buy};
static const SlipStreamData::DataPacketWithType data_packet{.data = {.trade = {.symbol = {std::byte('\x0'),
																						  std::byte('\x1'),
																						  std::byte('\x2'),
																						  std::byte('\x3'),
																						  std::byte('\x4'),
																						  std::byte('\x5'),
																						  std::byte('\x6'),
																						  std::byte('\x7'),
																						  std::byte('\x8'),
																						  std::byte('\x9'),
																						  std::byte('\x10'),
																						  std::byte('\x11'),
																						  std::byte('\x12'),
																						  std::byte('\x13'),
																						  std::byte('\x14'),
																						  std::byte('\x15')},
																			   .ts_ns = 1798094865,
																			   .id = 1798094879,
																			   .px = 100000,
																			   .qty = 100000,
																			   .aggressor = SlipStreamData::Aggressor::Buy}},
															.data_type = SlipStreamData::MessageType::Trade};

TEST(ConnMan, ConnManGoStopGo) {
	// Setup
	// References to instances for easier access
	ConnMan		 &connman = ConnMan::getInstance();
	ServerSocket &global_server = ServerSocket::getInstance();
	// Start the IO thread
	std::jthread io_thread_tmp{[&]() { connman.start_io(); }};
	while(!connman.is_io_thread_running()) { std::this_thread::yield(); }
	std::jthread server_thread{[&]() { global_server.start_listening(); }};
	while(!global_server.is_listening()) { std::this_thread::yield(); }
	// Networking setup
	ClientReadWriteStorage server_client_read_write_storage;
	bool				   unblock{false};
	global_server.listen("localhost", "1337", [&](StreamSocket &&client) {
		server_client_read_write_storage = connman.register_client(std::move(client));
		unblock = true;
	});
	StreamSocket client{"localhost", "1337"};
	while(!unblock) { std::this_thread::yield(); }
	ASSERT_NE(server_client_read_write_storage.read_storage, nullptr);
	ASSERT_NE(server_client_read_write_storage.write_storage, nullptr);

	// Execute + Validate
	// Client Sends Server Reads
	ASSERT_FALSE(server_client_read_write_storage.read_storage->read_ready());
	client.send(reinterpret_cast<const std::byte *>(&trade_data_packet_header), sizeof(SlipStreamData::FrameHeader));
	connman.stop_io_thread();
	io_thread_tmp.join();
	std::jthread io_thread{[&]() { connman.start_io(); }};
	client.send(reinterpret_cast<const std::byte *>(&trade_data_packet), sizeof(SlipStreamData::Trade));
	server_client_read_write_storage.read_storage->wait_read_ready(-1);
	const SlipStreamData::DataPacketWithType &data_packet_copy = server_client_read_write_storage.read_storage->peek_read();
	EXPECT_EQ(data_packet.data_type, data_packet_copy.data_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(data_packet.data.trade.symbol[i], data_packet_copy.data.trade.symbol[i]); }
	EXPECT_EQ(data_packet.data.trade.ts_ns, data_packet_copy.data.trade.ts_ns);
	EXPECT_EQ(data_packet.data.trade.id, data_packet_copy.data.trade.id);
	EXPECT_EQ(data_packet.data.trade.px, data_packet_copy.data.trade.px);
	EXPECT_EQ(data_packet.data.trade.qty, data_packet_copy.data.trade.qty);
	EXPECT_EQ(data_packet.data.trade.aggressor, data_packet_copy.data.trade.aggressor);

	// Cleanup
	connman.stop_io_thread();
	global_server.stop();
}

TEST(ConnMan, SingleClient_ServerRead_ClientWrite_NoInterrupt) {
	// Setup
	// References to instances for easier access
	ConnMan		 &connman = ConnMan::getInstance();
	ServerSocket &global_server = ServerSocket::getInstance();
	// Start the IO thread
	std::jthread io_thread{[&]() { connman.start_io(); }};
	std::jthread server_thread{[&]() { global_server.start_listening(); }};
	// Networking setup
	ClientReadWriteStorage server_client_read_write_storage;
	bool				   unblock{false};
	global_server.listen("localhost", "1338", [&](StreamSocket &&client) {
		server_client_read_write_storage = connman.register_client(std::move(client));
		unblock = true;
	});
	StreamSocket client{"localhost", "1338"};
	while(!unblock) { std::this_thread::yield(); }
	ASSERT_NE(server_client_read_write_storage.read_storage, nullptr);
	ASSERT_NE(server_client_read_write_storage.write_storage, nullptr);

	// Execute + Validate
	// Client Sends Server Reads
	ASSERT_FALSE(server_client_read_write_storage.read_storage->read_ready());
	ASSERT_TRUE(client.send_one(trade_data_packet_header));
	ASSERT_TRUE(client.send_one(trade_data_packet));
	server_client_read_write_storage.read_storage->wait_read_ready(-1);
	const SlipStreamData::DataPacketWithType &data_packet_copy = server_client_read_write_storage.read_storage->peek_read();
	EXPECT_EQ(data_packet.data_type, data_packet_copy.data_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(data_packet.data.trade.symbol[i], data_packet_copy.data.trade.symbol[i]); }
	EXPECT_EQ(data_packet.data.trade.ts_ns, data_packet_copy.data.trade.ts_ns);
	EXPECT_EQ(data_packet.data.trade.id, data_packet_copy.data.trade.id);
	EXPECT_EQ(data_packet.data.trade.px, data_packet_copy.data.trade.px);
	EXPECT_EQ(data_packet.data.trade.qty, data_packet_copy.data.trade.qty);
	EXPECT_EQ(data_packet.data.trade.aggressor, data_packet_copy.data.trade.aggressor);

	// Cleanup
	connman.stop_io_thread();
	global_server.stop();
}

TEST(ConnMan, SingleClient_ServerWrite_ClientRead_NoInterrupt) {
	// Setup
	// References to instances for easier access
	ConnMan		 &connman = ConnMan::getInstance();
	ServerSocket &global_server = ServerSocket::getInstance();
	// Start the IO thread
	std::jthread io_thread{[&]() { connman.start_io(); }};
	std::jthread server_thread{[&]() { global_server.start_listening(); }};
	// Networking setup
	ClientReadWriteStorage server_client_read_write_storage;
	bool				   unblock{false};
	global_server.listen("localhost", "1339", [&](StreamSocket &&client) {
		server_client_read_write_storage = connman.register_client(std::move(client));
		unblock = true;
	});
	StreamSocket client{"localhost", "1339"};
	while(!unblock) { std::this_thread::yield(); }
	ASSERT_NE(server_client_read_write_storage.read_storage, nullptr);
	ASSERT_NE(server_client_read_write_storage.write_storage, nullptr);

	// Execute + Validate
	// Client Sends Server Reads
	ASSERT_FALSE(server_client_read_write_storage.read_storage->read_ready());
	auto &queue_block = server_client_read_write_storage.write_storage->peek_write();
	queue_block.data_type = data_packet.data_type;
	queue_block.data = data_packet.data;
	server_client_read_write_storage.write_storage->push_write_forward();
	SlipStreamData::FrameHeader data_packet_header_copy;
	ASSERT_TRUE(client.recv_one(data_packet_header_copy));
	SlipStreamData::Trade data_packet_copy;
	ASSERT_TRUE(client.recv_one(data_packet_copy));
	EXPECT_EQ(data_packet.data_type, data_packet_header_copy.msg_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(data_packet.data.trade.symbol[i], data_packet_copy.symbol[i]); }
	EXPECT_EQ(data_packet.data.trade.ts_ns, data_packet_copy.ts_ns);
	EXPECT_EQ(data_packet.data.trade.id, data_packet_copy.id);
	EXPECT_EQ(data_packet.data.trade.px, data_packet_copy.px);
	EXPECT_EQ(data_packet.data.trade.qty, data_packet_copy.qty);
	EXPECT_EQ(data_packet.data.trade.aggressor, data_packet_copy.aggressor);

	// Cleanup
	connman.stop_io_thread();
	global_server.stop();
}
