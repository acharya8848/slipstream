#include <cstddef>
#include <cstring>
#include <gtest/gtest.h>
#include <thread>

#include "data/data.hpp"
#include "spsc_queue/spsc_queue.hpp"

// Test data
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

TEST(SPSCQueueLibTest, EmptyQueueAccurateReadSignal) {
	// Setup
	SPSCQueue<SlipStreamData::DataPacketWithType, 2> spsc_queue;

	// Execute
	bool read_ready = spsc_queue.read_ready();

	// Validate
	EXPECT_FALSE(read_ready);
}

TEST(SPSCQueueLibTest, FullQueueAccurateWriteSignal) {
	// Setup
	SPSCQueue<SlipStreamData::DataPacketWithType, 2> spsc_queue;

	// Execute
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	bool write_ready = spsc_queue.write_ready();

	// Validate
	EXPECT_FALSE(write_ready);
}

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	SPSCQueue<SlipStreamData::DataPacketWithType, 2> spsc_queue;
	SlipStreamData::DataPacketWithType				 local_data_copy;

	// Execute
	bool		read_waiting{false};
	std::thread read_thread{[&]() {
		// Signal outer context thread now waiting
		read_waiting = true;
		// Block until new data is available
		spsc_queue.wait_read_ready();
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
	}};
	while(!read_waiting) { std::this_thread::yield(); }
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	read_thread.join();

	// Validate
	EXPECT_EQ(local_data_copy.data_type, data_packet.data_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(local_data_copy.data.trade.symbol[i], data_packet.data.trade.symbol[i]); }
	EXPECT_EQ(local_data_copy.data.trade.id, data_packet.data.trade.id);
	EXPECT_EQ(local_data_copy.data.trade.px, data_packet.data.trade.px);
	EXPECT_EQ(local_data_copy.data.trade.qty, data_packet.data.trade.qty);
	EXPECT_EQ(local_data_copy.data.trade.aggressor, data_packet.data.trade.aggressor);
}

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly_ConsumerUnBlocked) {
	// Setup
	SPSCQueue<SlipStreamData::DataPacketWithType, 2> spsc_queue;
	SlipStreamData::DataPacketWithType				 local_data_copy;

	// Execute
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	std::thread read_thread{[&]() {
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
	}};
	read_thread.join();

	// Validate
	EXPECT_EQ(local_data_copy.data_type, data_packet.data_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(local_data_copy.data.trade.symbol[i], data_packet.data.trade.symbol[i]); }
	EXPECT_EQ(local_data_copy.data.trade.id, data_packet.data.trade.id);
	EXPECT_EQ(local_data_copy.data.trade.px, data_packet.data.trade.px);
	EXPECT_EQ(local_data_copy.data.trade.qty, data_packet.data.trade.qty);
	EXPECT_EQ(local_data_copy.data.trade.aggressor, data_packet.data.trade.aggressor);
}

TEST(SPSCQueueLibTest, MultiElementAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	SPSCQueue<SlipStreamData::DataPacketWithType, 2> spsc_queue;
	SlipStreamData::DataPacketWithType				 local_data_copy;

	// Execute
	bool		read_waiting{false};
	std::thread read_thread{[&]() {
		// Signal outer context thread now waiting
		read_waiting = true;
		// Block until new data is available
		spsc_queue.wait_read_ready();
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
		// Push read head forward
		spsc_queue.push_read_forward();
		// Block until new data is available
		spsc_queue.wait_read_ready();
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
		// Push read head forward
		spsc_queue.push_read_forward();
	}};
	while(!read_waiting) { std::this_thread::yield(); }
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	read_thread.join();

	// Validate
	EXPECT_EQ(local_data_copy.data_type, data_packet.data_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(local_data_copy.data.trade.symbol[i], data_packet.data.trade.symbol[i]); }
	EXPECT_EQ(local_data_copy.data.trade.id, data_packet.data.trade.id);
	EXPECT_EQ(local_data_copy.data.trade.px, data_packet.data.trade.px);
	EXPECT_EQ(local_data_copy.data.trade.qty, data_packet.data.trade.qty);
	EXPECT_EQ(local_data_copy.data.trade.aggressor, data_packet.data.trade.aggressor);
}

TEST(SPSCQueueLibTest, MultiElementAppendReturnsCorrectly_ConsumerUnBlocked) {
	// Setup
	SPSCQueue<SlipStreamData::DataPacketWithType, 2> spsc_queue;
	SlipStreamData::DataPacketWithType				 local_data_copy;

	// Execute
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	std::thread read_thread{[&]() {
		// Block until new data is available
		spsc_queue.wait_read_ready();
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
		// Push read head forward
		spsc_queue.push_read_forward();
		// Block until new data is available
		spsc_queue.wait_read_ready();
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
	}};
	read_thread.join();

	// Validate
	EXPECT_EQ(local_data_copy.data_type, data_packet.data_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(local_data_copy.data.trade.symbol[i], data_packet.data.trade.symbol[i]); }
	EXPECT_EQ(local_data_copy.data.trade.id, data_packet.data.trade.id);
	EXPECT_EQ(local_data_copy.data.trade.px, data_packet.data.trade.px);
	EXPECT_EQ(local_data_copy.data.trade.qty, data_packet.data.trade.qty);
	EXPECT_EQ(local_data_copy.data.trade.aggressor, data_packet.data.trade.aggressor);
}

TEST(SPSCQueueLibTest, WrapAroundAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	SPSCQueue<SlipStreamData::DataPacketWithType, 2> spsc_queue;
	SlipStreamData::DataPacketWithType				 local_data_copy;

	// Execute
	std::thread read_thread{[&]() { // Read thread
		// Block until new data is available
		while(!spsc_queue.read_ready()) { spsc_queue.wait_read_ready(1); }
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
		// Push read head forward
		spsc_queue.push_read_forward();
		// Block until new data is available
		while(!spsc_queue.read_ready()) { spsc_queue.wait_read_ready(1); }
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
		// Push read head forward
		spsc_queue.push_read_forward();
		// Block until new data is available
		while(!spsc_queue.read_ready()) { spsc_queue.wait_read_ready(1); }
		// Read written data into local buffer
		std::memcpy(reinterpret_cast<std::byte *>(&local_data_copy), spsc_queue.raw_read_location(), sizeof(SlipStreamData::DataPacketWithType));
	}};
	// Write
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	while(!spsc_queue.write_ready()) { spsc_queue.wait_write_ready(1); }
	spsc_queue.push_write_forward();
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	ASSERT_FALSE(spsc_queue.write_ready());
	while(!spsc_queue.write_ready()) { spsc_queue.wait_write_ready(1); }
	ASSERT_TRUE(spsc_queue.write_ready());
	std::memcpy(spsc_queue.raw_write_location(), reinterpret_cast<const std::byte *>(&data_packet), sizeof(SlipStreamData::DataPacketWithType));
	spsc_queue.push_write_forward();
	read_thread.join();

	// Validate
	EXPECT_EQ(local_data_copy.data_type, data_packet.data_type);
	for(size_t i = 0; i < 16; i++) { EXPECT_EQ(local_data_copy.data.trade.symbol[i], data_packet.data.trade.symbol[i]); }
	EXPECT_EQ(local_data_copy.data.trade.id, data_packet.data.trade.id);
	EXPECT_EQ(local_data_copy.data.trade.px, data_packet.data.trade.px);
	EXPECT_EQ(local_data_copy.data.trade.qty, data_packet.data.trade.qty);
	EXPECT_EQ(local_data_copy.data.trade.aggressor, data_packet.data.trade.aggressor);
}
