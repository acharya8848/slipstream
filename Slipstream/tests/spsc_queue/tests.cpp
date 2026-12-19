#include <atomic>
#include <chrono>
#include <cstdint>
#include <gtest/gtest.h>
#include <thread>

#include "spsc_queue/spsc_queue.hpp"

TEST(SPSCQueueLibTest, EmptyQueueBlocksWhileEmpty) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	std::atomic<bool> consumer_started{false};
	std::thread		  child_thread([&]() {
		consumer_started = true;
		data = spsc_queue.peek();
	});
	while(!consumer_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	// Validate
	// Consumer stays blocked while the queue is empty
	EXPECT_EQ(-1, data);
	// Cleanup
	spsc_queue.append(1);
	child_thread.join();
	EXPECT_EQ(1, data);
}

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly_ConsumerBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	std::atomic<bool> consumer_started{false};
	std::thread		  child_thread([&]() {
		consumer_started = true;
		data = spsc_queue.peek();
	});
	while(!consumer_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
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
	std::atomic<bool> consumer_started{false};
	std::thread		  child_thread([&]() {
		consumer_started = true;
		data = spsc_queue.peek();
	});
	while(!consumer_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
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
	std::atomic<bool> consumer_started{false};
	std::thread		  child_thread([&]() {
		consumer_started = true;
		data = spsc_queue.peek();
	});
	while(!consumer_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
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
	std::atomic<bool> consumer_started{false};
	std::thread		  child_thread([&]() {
		consumer_started = true;
		data = spsc_queue.peek();
	});
	while(!consumer_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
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

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly_WriterBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Fill queue to capacity so the next append must block
	spsc_queue.append(1);
	spsc_queue.append(2);

	// Execute
	std::atomic<bool> append_started{false};
	std::atomic<bool> append_completed{false};
	std::thread		  child_thread([&]() {
		append_started = true;
		spsc_queue.append(3);
		append_completed = true;
	});
	while(!append_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	EXPECT_FALSE(append_completed);
	spsc_queue.pop();
	child_thread.join();

	// Validate
	EXPECT_TRUE(append_completed);
	data = spsc_queue.peek();
	EXPECT_EQ(2, data);
	spsc_queue.pop();
	data = spsc_queue.peek();
	EXPECT_EQ(3, data);
}

TEST(SPSCQueueLibTest, SingleElementAppendReturnsCorrectly_WriterUnBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	spsc_queue.append(2);
	spsc_queue.pop();
	spsc_queue.append(3);

	// Validate
	data = spsc_queue.peek();
	EXPECT_EQ(2, data);
	spsc_queue.pop();
	data = spsc_queue.peek();
	EXPECT_EQ(3, data);
}

TEST(SPSCQueueLibTest, MultiElementAppendReturnsCorrectly_WriterBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Fill queue to capacity so the next append must block
	spsc_queue.append(1);
	spsc_queue.append(2);

	// Execute
	std::atomic<bool> append_started{false};
	std::atomic<bool> append_completed{false};
	std::thread		  child_thread([&]() {
		append_started = true;
		spsc_queue.append(3);
		append_completed = true;
	});
	while(!append_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	EXPECT_FALSE(append_completed);
	spsc_queue.pop();
	child_thread.join();

	// Validate
	EXPECT_TRUE(append_completed);
	data = spsc_queue.peek();
	EXPECT_EQ(2, data);
	spsc_queue.pop();
	spsc_queue.append(4);
	data = spsc_queue.peek();
	EXPECT_EQ(3, data);
	spsc_queue.pop();
	data = spsc_queue.peek();
	EXPECT_EQ(4, data);
}

TEST(SPSCQueueLibTest, MultiElementAppendReturnsCorrectly_WriterUnBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	spsc_queue.append(2);
	spsc_queue.pop();
	spsc_queue.append(3);

	// Validate
	data = spsc_queue.peek();
	EXPECT_EQ(2, data);
	spsc_queue.pop();
	spsc_queue.append(4);
	data = spsc_queue.peek();
	EXPECT_EQ(3, data);
	spsc_queue.pop();
	data = spsc_queue.peek();
	EXPECT_EQ(4, data);
}

TEST(SPSCQueueLibTest, WrapAroundAppendReturnsCorrectly_WriterBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Wrap the heads around before filling the queue
	spsc_queue.append(1);
	spsc_queue.pop();
	spsc_queue.append(2);
	spsc_queue.pop();

	// Fill queue to capacity so the next append must block
	spsc_queue.append(3);
	spsc_queue.append(4);

	// Execute
	std::atomic<bool> append_started{false};
	std::atomic<bool> append_completed{false};
	std::thread		  child_thread([&]() {
		append_started = true;
		spsc_queue.append(5);
		append_completed = true;
	});
	while(!append_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	EXPECT_FALSE(append_completed);
	spsc_queue.pop();
	child_thread.join();

	// Validate
	EXPECT_TRUE(append_completed);
	data = spsc_queue.peek();
	EXPECT_EQ(4, data);
	spsc_queue.pop();
	data = spsc_queue.peek();
	EXPECT_EQ(5, data);
}

TEST(SPSCQueueLibTest, WrapAroundAppendReturnsCorrectly_WriterUnBlocked) {
	// Setup
	SPSCQueue<int, 2> spsc_queue;
	int				  data{-1};

	// Execute
	spsc_queue.append(1);
	spsc_queue.pop();
	spsc_queue.append(2);
	spsc_queue.pop();
	spsc_queue.append(3);
	spsc_queue.append(4);
	spsc_queue.pop();
	spsc_queue.append(5);

	// Validate
	data = spsc_queue.peek();
	EXPECT_EQ(4, data);
	spsc_queue.pop();
	data = spsc_queue.peek();
	EXPECT_EQ(5, data);
}

TEST(SPSCQueueLibTest, HighUsageWrapAroundAppendReturnsCorrectly_WriterBlocked) {
	// Setup
	uint64_t				queue_size{512};
	SPSCQueue<uint64_t, 48> spsc_queue;
	uint64_t				data{0};

	// Execute
	for(uint64_t i = 0; i < (queue_size * 2); i++) {
		spsc_queue.append(i);
		spsc_queue.pop();
	}

	// Fill queue to capacity so the next append must block
	for(uint64_t i = 0; i < 48; i++) { spsc_queue.append(i); }

	std::atomic<bool> append_started{false};
	std::atomic<bool> append_completed{false};
	std::thread		  child_thread([&]() {
		append_started = true;
		spsc_queue.append(128);
		append_completed = true;
	});
	while(!append_started) { std::this_thread::yield(); }
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	EXPECT_FALSE(append_completed);
	spsc_queue.pop();
	child_thread.join();

	// Validate
	EXPECT_TRUE(append_completed);
	for(uint64_t i = 1; i < 48; i++) {
		data = spsc_queue.peek();
		EXPECT_EQ(i, data);
		spsc_queue.pop();
	}
	data = spsc_queue.peek();
	EXPECT_EQ(128, data);
}

TEST(SPSCQueueLibTest, HighUsageWrapAroundAppendReturnsCorrectly_WriterUnBlocked) {
	// Setup
	uint64_t				queue_size{512};
	SPSCQueue<uint64_t, 48> spsc_queue;
	uint64_t				data{0};

	// Execute
	for(uint64_t i = 0; i < (queue_size * 2); i++) {
		spsc_queue.append(i);
		spsc_queue.pop();
	}
	for(uint64_t i = 0; i < 48; i++) { spsc_queue.append(i); }
	spsc_queue.pop();
	spsc_queue.append(128);

	// Validate
	for(uint64_t i = 1; i < 48; i++) {
		data = spsc_queue.peek();
		EXPECT_EQ(i, data);
		spsc_queue.pop();
	}
	data = spsc_queue.peek();
	EXPECT_EQ(128, data);
}
