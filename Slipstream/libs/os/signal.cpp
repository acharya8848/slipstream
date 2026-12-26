#include <memory>
#include <utility>

#include "os/epoll.hpp"
#include "os/pipe.hpp"
#include "os/signal.hpp"

struct InterProcessSignal::InterProcessSignalPrivate {
	/**
	 * EPoll abstraction instance
	 */
	EPoll epoll{};

	/**
	 * The pipe to be used for low-level signalling
	 */
	Pipe pipe{};

	/**
	 * Signal to clean the pipe up
	 */
	bool pipe_needs_cleaning{false};

	/**
	 * Constructor
	 */
	InterProcessSignalPrivate() {
		// Set the poll to track the pipe
		epoll.track_input_edge_triggered(pipe.get_read_fd());
	}
};

InterProcessSignal::InterProcessSignal() : pImpl{std::make_unique<InterProcessSignalPrivate>()} {}
InterProcessSignal::~InterProcessSignal() {}

InterProcessSignal::InterProcessSignal(InterProcessSignal &&other) : pImpl{std::move(other.pImpl)} {}
InterProcessSignal &InterProcessSignal::operator=(InterProcessSignal &&other) {
	if(this != &other) { pImpl = std::move(other.pImpl); }

	return *this;
}

bool InterProcessSignal::wait_ready(const int &timeout) {
	// Wait for a signal from the write side
	return pImpl->epoll.wait(timeout);
}

void InterProcessSignal::send_ready() {
	// Simple byte write to signal whatever is waiting on the other end
	while(pImpl->pipe.push("\x1", 1) != 1) {}

	// Ping back and forth on cleaning the pipe
	if(pImpl->pipe_needs_cleaning) {
		char byte;
		pImpl->pipe.pull(&byte, 1);
	} else {
		pImpl->pipe_needs_cleaning = true;
	}
}
