#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <gtest/gtest.h>
#include <thread>
#include <vector>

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

// Test helpers
static SlipStreamData::Trade make_unique_trade(size_t index) {
	SlipStreamData::Trade trade = trade_data_packet;
	trade.symbol[15] = static_cast<std::byte>('A' + index);
	trade.ts_ns = trade_data_packet.ts_ns + index;
	trade.id = trade_data_packet.id + static_cast<int64_t>(index);
	trade.px = trade_data_packet.px + static_cast<int64_t>(index * 10);
	trade.qty = trade_data_packet.qty + static_cast<uint32_t>(index);
	trade.aggressor = (index % 2 == 0) ? SlipStreamData::Aggressor::Buy : SlipStreamData::Aggressor::Sell;
	return trade;
}
static void expect_trades_equal(const SlipStreamData::Trade &expected, const SlipStreamData::Trade &actual) {
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(expected.symbol[i], actual.symbol[i]); }
	EXPECT_EQ(expected.ts_ns, actual.ts_ns);
	EXPECT_EQ(expected.id, actual.id);
	EXPECT_EQ(expected.px, actual.px);
	EXPECT_EQ(expected.qty, actual.qty);
	EXPECT_EQ(expected.aggressor, actual.aggressor);
}
static void queue_trade_write(ClientReadWriteStorage &server_client_read_write_storage, const SlipStreamData::Trade &trade) {
	auto &queue_block = server_client_read_write_storage.write_storage->peek_write();
	queue_block.data_type = SlipStreamData::MessageType::Trade;
	queue_block.data.trade = trade;
	server_client_read_write_storage.write_storage->push_write_forward();
}

// Tests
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
	expect_trades_equal(trade_data_packet, data_packet_copy.data.trade);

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
	expect_trades_equal(trade_data_packet, data_packet_copy.data.trade);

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
	queue_trade_write(server_client_read_write_storage, trade_data_packet);
	SlipStreamData::FrameHeader data_packet_header_copy;
	ASSERT_TRUE(client.recv_one(data_packet_header_copy));
	SlipStreamData::Trade data_packet_copy;
	ASSERT_TRUE(client.recv_one(data_packet_copy));
	EXPECT_EQ(data_packet.data_type, data_packet_header_copy.msg_type);
	expect_trades_equal(trade_data_packet, data_packet_copy);

	// Cleanup
	connman.stop_io_thread();
	global_server.stop();
}

TEST(ConnMan, MultipleClients_ServerRead_ClientWrite_NoInterrupt) {
	// Setup
	// References to instances for easier access
	ConnMan		 &connman = ConnMan::getInstance();
	ServerSocket &global_server = ServerSocket::getInstance();
	// Start the IO thread
	std::jthread io_thread{[&]() { connman.start_io(); }};
	std::jthread server_thread{[&]() { global_server.start_listening(); }};
	// Networking setup
	constexpr size_t								 client_count{3};
	std::array<ClientReadWriteStorage, client_count> server_client_read_write_storage{};
	std::atomic<size_t>								 registered_clients{0};
	ASSERT_TRUE(global_server.listen("localhost", "1340", [&](StreamSocket &&client) {
		const size_t index = registered_clients.fetch_add(1);
		server_client_read_write_storage[index] = connman.register_client(std::move(client));
	}));
	std::vector<StreamSocket> clients;
	clients.reserve(client_count);
	for(size_t i = 0; i < client_count; i++) { clients.emplace_back("localhost", "1340"); }
	while(registered_clients.load() < client_count) { std::this_thread::yield(); }
	for(const auto &storage : server_client_read_write_storage) {
		ASSERT_NE(storage.read_storage, nullptr);
		ASSERT_NE(storage.write_storage, nullptr);
	}

	// Execute + Validate
	// All clients send distinct trade packets to server simultaneously
	std::array<SlipStreamData::Trade, client_count> sent_trades;
	for(size_t i = 0; i < client_count; i++) {
		sent_trades[i] = make_unique_trade(i);
		ASSERT_FALSE(server_client_read_write_storage[i].read_storage->read_ready());
		ASSERT_TRUE(clients[i].send_one(trade_data_packet_header));
	}
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	for(size_t i = 0; i < client_count; i++) { ASSERT_TRUE(clients[i].send_one(sent_trades[i])); }
	for(size_t i = 0; i < client_count; i++) {
		auto *read_storage = server_client_read_write_storage[i].read_storage;
		read_storage->wait_read_ready(-1);
		const SlipStreamData::DataPacketWithType &data_packet_copy = read_storage->peek_read();
		EXPECT_EQ(SlipStreamData::MessageType::Trade, data_packet_copy.data_type);
		expect_trades_equal(sent_trades[i], data_packet_copy.data.trade);
		read_storage->push_read_forward();
	}

	// Cleanup
	for(auto &client : clients) { client = StreamSocket{}; }
	while(connman.get_connections_count() != 0) { std::this_thread::yield(); }
	connman.stop_io_thread();
	global_server.stop();
}

TEST(ConnMan, MultipleClients_ServerWrite_ClientRead_NoInterrupt) {
	// Setup
	// References to instances for easier access
	ConnMan		 &connman = ConnMan::getInstance();
	ServerSocket &global_server = ServerSocket::getInstance();
	// Start the server listening thread
	std::jthread server_thread{[&]() { global_server.start_listening(); }};
	// Networking setup
	constexpr size_t								 client_count{3};
	std::array<ClientReadWriteStorage, client_count> server_client_read_write_storage{};
	std::atomic<size_t>								 registered_clients{0};
	ASSERT_TRUE(global_server.listen("localhost", "1341", [&](StreamSocket &&client) {
		const size_t index = registered_clients.fetch_add(1);
		server_client_read_write_storage[index] = connman.register_client(std::move(client));
	}));
	std::vector<StreamSocket> clients;
	clients.reserve(client_count);
	for(size_t i = 0; i < client_count; i++) { clients.emplace_back("localhost", "1341"); }
	while(registered_clients.load() < client_count) { std::this_thread::yield(); }
	for(const auto &storage : server_client_read_write_storage) {
		ASSERT_NE(storage.read_storage, nullptr);
		ASSERT_NE(storage.write_storage, nullptr);
	}
	// Queue distinct trade packets for every client before IO starts
	std::array<SlipStreamData::Trade, client_count> sent_trades;
	for(size_t i = 0; i < client_count; i++) {
		sent_trades[i] = make_unique_trade(i + 10);
		ASSERT_FALSE(server_client_read_write_storage[i].read_storage->read_ready());
		queue_trade_write(server_client_read_write_storage[i], sent_trades[i]);
	}
	// Start the IO thread so queued writes are flushed to all clients
	std::jthread io_thread{[&]() { connman.start_io(); }};

	// Execute + Validate
	// All clients receive their distinct trade packets from server
	for(size_t i = 0; i < client_count; i++) {
		SlipStreamData::FrameHeader data_packet_header_copy;
		ASSERT_TRUE(clients[i].recv_one(data_packet_header_copy));
		SlipStreamData::Trade data_packet_copy;
		ASSERT_TRUE(clients[i].recv_one(data_packet_copy));
		EXPECT_EQ(SlipStreamData::MessageType::Trade, data_packet_header_copy.msg_type);
		expect_trades_equal(sent_trades[i], data_packet_copy);
	}

	// Cleanup
	for(auto &client : clients) { client = StreamSocket{}; }
	while(connman.get_connections_count() != 0) { std::this_thread::yield(); }
	connman.stop_io_thread();
	global_server.stop();
}

TEST(ConnMan, MultipleClients_ServerReadWrite_ClientWriteRead_NoInterrupt) {
	// Setup
	// References to instances for easier access
	ConnMan		 &connman = ConnMan::getInstance();
	ServerSocket &global_server = ServerSocket::getInstance();
	// Start the IO thread
	std::jthread io_thread{[&]() { connman.start_io(); }};
	std::jthread server_thread{[&]() { global_server.start_listening(); }};
	// Networking setup
	constexpr size_t								 client_count{2};
	std::array<ClientReadWriteStorage, client_count> server_client_read_write_storage{};
	std::atomic<size_t>								 registered_clients{0};
	ASSERT_TRUE(global_server.listen("localhost", "1342", [&](StreamSocket &&client) {
		const size_t index = registered_clients.fetch_add(1);
		server_client_read_write_storage[index] = connman.register_client(std::move(client));
	}));
	std::vector<StreamSocket> clients;
	clients.reserve(client_count);
	for(size_t i = 0; i < client_count; i++) { clients.emplace_back("localhost", "1342"); }
	while(registered_clients.load() < client_count) { std::this_thread::yield(); }
	for(const auto &storage : server_client_read_write_storage) {
		ASSERT_NE(storage.read_storage, nullptr);
		ASSERT_NE(storage.write_storage, nullptr);
	}

	// Execute + Validate
	// Both directions are exercised on every connection simultaneously
	std::array<SlipStreamData::Trade, client_count> client_trades;
	std::array<SlipStreamData::Trade, client_count> server_trades;
	for(size_t i = 0; i < client_count; i++) {
		client_trades[i] = make_unique_trade(i);
		server_trades[i] = make_unique_trade(i + 10);
		ASSERT_FALSE(server_client_read_write_storage[i].read_storage->read_ready());
		queue_trade_write(server_client_read_write_storage[i], server_trades[i]);
	}
	for(size_t i = 0; i < client_count; i++) { ASSERT_TRUE(clients[i].send_one(trade_data_packet_header)); }
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	for(size_t i = 0; i < client_count; i++) { ASSERT_TRUE(clients[i].send_one(client_trades[i])); }
	// Validate server writes reaching clients
	for(size_t i = 0; i < client_count; i++) {
		SlipStreamData::FrameHeader data_packet_header_copy;
		ASSERT_TRUE(clients[i].recv_one(data_packet_header_copy));
		SlipStreamData::Trade data_packet_copy;
		ASSERT_TRUE(clients[i].recv_one(data_packet_copy));
		EXPECT_EQ(SlipStreamData::MessageType::Trade, data_packet_header_copy.msg_type);
		expect_trades_equal(server_trades[i], data_packet_copy);
	}
	// Validate client writes reaching server
	for(size_t i = 0; i < client_count; i++) {
		auto *read_storage = server_client_read_write_storage[i].read_storage;
		read_storage->wait_read_ready(-1);
		const SlipStreamData::DataPacketWithType &data_packet_copy = read_storage->peek_read();
		EXPECT_EQ(SlipStreamData::MessageType::Trade, data_packet_copy.data_type);
		expect_trades_equal(client_trades[i], data_packet_copy.data.trade);
		read_storage->push_read_forward();
	}

	// Cleanup
	for(auto &client : clients) { client = StreamSocket{}; }
	while(connman.get_connections_count() != 0) { std::this_thread::yield(); }
	connman.stop_io_thread();
	global_server.stop();
}

TEST(ConnMan, MultipleClients_MixedReadWrite_NoInterrupt) {
	// Setup
	// References to instances for easier access
	ConnMan		 &connman = ConnMan::getInstance();
	ServerSocket &global_server = ServerSocket::getInstance();
	// Start the IO thread
	std::jthread io_thread{[&]() { connman.start_io(); }};
	std::jthread server_thread{[&]() { global_server.start_listening(); }};
	// Networking setup
	constexpr size_t								 client_count{3};
	std::array<ClientReadWriteStorage, client_count> server_client_read_write_storage{};
	std::atomic<size_t>								 registered_clients{0};
	ASSERT_TRUE(global_server.listen("localhost", "1343", [&](StreamSocket &&client) {
		const size_t index = registered_clients.fetch_add(1);
		server_client_read_write_storage[index] = connman.register_client(std::move(client));
	}));
	std::vector<StreamSocket> clients;
	clients.reserve(client_count);
	for(size_t i = 0; i < client_count; i++) { clients.emplace_back("localhost", "1343"); }
	while(registered_clients.load() < client_count) { std::this_thread::yield(); }
	for(const auto &storage : server_client_read_write_storage) {
		ASSERT_NE(storage.read_storage, nullptr);
		ASSERT_NE(storage.write_storage, nullptr);
	}

	// Execute + Validate
	// Connection 0: client writes only
	// Connection 1: server writes only
	// Connection 2: both directions
	std::array<SlipStreamData::Trade, client_count> client_trades;
	std::array<SlipStreamData::Trade, client_count> server_trades;
	for(size_t i = 0; i < client_count; i++) {
		client_trades[i] = make_unique_trade(i);
		server_trades[i] = make_unique_trade(i + 10);
		ASSERT_FALSE(server_client_read_write_storage[i].read_storage->read_ready());
	}
	queue_trade_write(server_client_read_write_storage[1], server_trades[1]);
	queue_trade_write(server_client_read_write_storage[2], server_trades[2]);
	ASSERT_TRUE(clients[0].send_one(trade_data_packet_header));
	ASSERT_TRUE(clients[2].send_one(trade_data_packet_header));
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	ASSERT_TRUE(clients[0].send_one(client_trades[0]));
	ASSERT_TRUE(clients[2].send_one(client_trades[2]));
	// Validate server reads on connections 0 and 2; connection 1 sent nothing
	for(size_t i = 0; i < client_count; i++) {
		if(i == 1) { continue; }
		auto *read_storage = server_client_read_write_storage[i].read_storage;
		read_storage->wait_read_ready(-1);
		const SlipStreamData::DataPacketWithType &data_packet_copy = read_storage->peek_read();
		EXPECT_EQ(SlipStreamData::MessageType::Trade, data_packet_copy.data_type);
		expect_trades_equal(client_trades[i], data_packet_copy.data.trade);
		read_storage->push_read_forward();
	}
	EXPECT_FALSE(server_client_read_write_storage[1].read_storage->read_ready());
	// Validate client reads on connections 1 and 2; connection 0 was sent nothing
	for(size_t i = 1; i < client_count; i++) {
		SlipStreamData::FrameHeader data_packet_header_copy;
		ASSERT_TRUE(clients[i].recv_one(data_packet_header_copy));
		SlipStreamData::Trade data_packet_copy;
		ASSERT_TRUE(clients[i].recv_one(data_packet_copy));
		EXPECT_EQ(SlipStreamData::MessageType::Trade, data_packet_header_copy.msg_type);
		expect_trades_equal(server_trades[i], data_packet_copy);
	}

	// Cleanup
	for(auto &client : clients) { client = StreamSocket{}; }
	while(connman.get_connections_count() != 0) { std::this_thread::yield(); }
	connman.stop_io_thread();
	global_server.stop();
}
