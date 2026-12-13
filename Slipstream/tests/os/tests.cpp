#include <gtest/gtest.h>
#include <thread>

#include "os/epoll.hpp"
#include "os/pipe.hpp"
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
