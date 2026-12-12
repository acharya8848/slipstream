#include <format>
#include <memory>
#include <stdexcept>

extern "C" {
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <unistd.h>
}

#include "poll_lib/poll_lib.hpp"

/**
 * Simple abstraction to represent a pipe with its read and write heads
 */
struct PipeFDs {
	int readfd{-1};
	int writefd{-1};
};

struct EPoll::impl {
	/**
	 * The pipe to be used for low-level signalling
	 */
	PipeFDs pipe_fds;

	/**
	 * Signal to clean the pipe up
	 */
	bool pipe_needs_cleaning{false};

	/**
	 * Integer file-director corresponding to the epoll instance
	 */
	int epoll_fd{-1};

	/**
	 * Constructor
	 */
	impl() {
		// Create the epoll fd
		if((epoll_fd = epoll_create1(0)) == -1) { throw std::runtime_error(std::format("Unable to create an epoll instance; ERRNO: {}", errno)); }

		// Create the signalling pipe
		if(pipe2(reinterpret_cast<int *>(&pipe_fds), O_NONBLOCK | O_CLOEXEC) == -1) {
			close(epoll_fd);
			throw std::runtime_error(std::format("Unable to create a pipe instance; ERRNO: {}", errno));
		}

		// Connect the epoll instance with the newly created pipe
		struct epoll_event event{.events = EPOLLIN | EPOLLET, .data{.fd = pipe_fds.readfd}};
		if(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, pipe_fds.readfd, &event) == -1) {
			close(epoll_fd);
			throw std::runtime_error(std::format("Failed to connect the epoll instance with the pipe; ERRNO: {}", errno));
		}
	}

	/**
	 * Destructor
	 */
	~impl() {
		// Close open epoll file descriptor
		if(epoll_fd != -1) close(epoll_fd);

		// Close pipe file descriptors
		if(pipe_fds.readfd != -1) close(pipe_fds.readfd);
		if(pipe_fds.writefd != -1) close(pipe_fds.writefd);
	}
};

/**
 * Reusable memory space for event storage
 */
epoll_event ev;

EPoll::EPoll() : pImpl{std::make_unique<impl>()} {}
EPoll::~EPoll() {}

bool EPoll::wait_ready_signal(const int &timeout) {
	// Wait for a signal from the write side
	return (epoll_wait(pImpl->epoll_fd, &ev, 1, timeout) == 1 ? true : false);
}

void EPoll::send_ready_signal() {
	// Simple byte write to signal whatever is waiting on the other end
	while(write(pImpl->pipe_fds.writefd, "\x1", 1) != 1) {}

	// Clean the pipe starting with the second signal
	if(pImpl->pipe_needs_cleaning) {
		char byte;
		read(pImpl->pipe_fds.readfd, &byte, 1);
	}
	pImpl->pipe_needs_cleaning = true;
}
