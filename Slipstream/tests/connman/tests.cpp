#include <cstddef>
#include <gtest/gtest.h>
#include <thread>

#include "connman/connman.hpp"
#include "data/data.hpp"
#include "options/options.hpp"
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

TEST(ConnMan, SingleClientReadWrite_NoInterrupt) {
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
