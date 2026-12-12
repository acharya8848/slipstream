#include <chrono>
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
	child_thread.~thread();

	// Validate
	EXPECT_EQ(-1, data);
}

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly) {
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
