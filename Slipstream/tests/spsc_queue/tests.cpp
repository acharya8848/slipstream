#include <chrono>
#include <cstdint>
#include <gtest/gtest.h>
#include <thread>

#include "spsc_queue/spsc_queue.hpp"

TEST(SPSCQueueLibTest, EmptyQueueBlocksForever) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	std::thread child_thread([&]() { data = spsc_queue.peek(); });
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	child_thread.detach();

	// Validate
	EXPECT_EQ(-1, data);
}

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	std::thread child_thread([&]() { data = spsc_queue.peek(); });
	spsc_queue.append(1);
	child_thread.join();

	// Validate
	EXPECT_EQ(1, data);
}

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly_ConsumerUnBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	data = spsc_queue.peek();

	// Validate
	EXPECT_EQ(1, data);
}

TEST(SPSCQueueLibTest, MultiElementAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	spsc_queue.pop();
	std::thread child_thread([&]() { data = spsc_queue.peek(); });
	spsc_queue.append(2);
	child_thread.join();

	// Validate
	EXPECT_EQ(2, data);
}

TEST(SPSCQueueLibTest, MultiElementAppendReturnsCorrectly_ConsumerUnBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	spsc_queue.pop();
	spsc_queue.append(2);
	data = spsc_queue.peek();

	// Validate
	EXPECT_EQ(2, data);
}

TEST(SPSCQueueLibTest, WrapAroundAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	spsc_queue.pop();
	spsc_queue.append(2);
	spsc_queue.pop();
	std::thread child_thread([&]() { data = spsc_queue.peek(); });
	spsc_queue.append(3);
	child_thread.join();

	// Validate
	EXPECT_EQ(3, data);
}

TEST(SPSCQueueLibTest, WrapAroundAppendReturnsCorrectly_ConsumerUnBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	spsc_queue.pop();
	spsc_queue.append(2);
	spsc_queue.pop();
	spsc_queue.append(3);
	data = spsc_queue.peek();

	// Validate
	EXPECT_EQ(3, data);
}

TEST(SPSCQueueLibTest, HighUsageWrapAroundAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	uint64_t				queue_size{512};
	SPSCQueue<uint64_t, 48> spsc_queue;
	uint64_t				data{0};

	// Execute
	for(uint64_t i = 0; i < (queue_size * 2); i++) {
		spsc_queue.append(i);
		spsc_queue.pop();
	}
	std::thread child_thread([&]() { data = spsc_queue.peek(); });
	spsc_queue.append(128);
	child_thread.join();

	// Validate
	EXPECT_EQ(128, data);
}

TEST(SPSCQueueLibTest, HighUsageAroundAppendReturnsCorrectly_ConsumerUnBlocked) {
	// Setup
	uint64_t				queue_size{512};
	SPSCQueue<uint64_t, 48> spsc_queue;
	uint64_t				data{0};

	// Execute
	for(uint64_t i = 0; i < (queue_size * 2); i++) {
		spsc_queue.append(i);
		spsc_queue.pop();
	}
	spsc_queue.append(128);
	data = spsc_queue.peek();

	// Validate
	EXPECT_EQ(128, data);
}
