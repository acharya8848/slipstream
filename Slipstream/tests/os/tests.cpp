#include <gtest/gtest.h>
#include <thread>

#include "os/signal.hpp"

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
