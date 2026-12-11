#include <gtest/gtest.h>
#include <thread>

#include "poll_lib/poll_lib.hpp"

TEST(PollLibTest, NoReadySignalTimeout) {
	// Setup
	EPoll epoll{};
	bool  unblocked{false};

	// Execute
	std::thread child_thread([&]() { unblocked = epoll.wait_ready_signal(10); });
	child_thread.join();

	// Validate
	EXPECT_FALSE(unblocked);
}

TEST(PollLibTest, ReadySignalHit) {
	// Setup
	EPoll epoll{};
	bool  unblocked{false};

	// Execute
	std::thread child_thread([&]() { unblocked = epoll.wait_ready_signal(10); });
	epoll.send_ready_signal();
	child_thread.join();

	// Validate
	EXPECT_TRUE(unblocked);
}
