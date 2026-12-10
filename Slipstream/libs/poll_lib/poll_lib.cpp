#include <memory>
#include <stdexcept>

extern "C" {
#include <sys/epoll.h>
#include <unistd.h>
}

#include "poll_lib.hpp"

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
	 * Integer file-director corresponding to the epoll instance
	 */
	int epoll_fd{-1};

	/**
	 * Constructor
	 */
	impl() {
		// Create the epoll fd
		epoll_fd = epoll_create1(0);
		if(epoll_fd == -1) { throw std::runtime_error("Unable to create an epoll instance."); }

		// Create the signalling pipe
		int pipefd[2];
		if(pipe2(pipefd, O_NONBLOCK | O_CLOEXEC) == -1) {
			close(epoll_fd);
			throw std::runtime_error("Unable to create a pipe instance.");
		}
		pipe_fds = {.readfd = pipefd[0], .writefd = pipefd[1]};

		// Connect the epoll instance with the newly created pipe
		struct epoll_event ev{.events = EPOLLIN | EPOLLET, .data{.fd = pipe_fds.readfd}};
		if(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, pipe_fds.readfd, &ev) == -1) {
			close(epoll_fd);
			throw std::runtime_error("Failed to connect the epoll instance with the pipe.");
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

EPoll::EPoll() : pImpl{std::make_unique<impl>()} {}

void EPoll::wait_ready_signal(int timeout = -1) {
	// Wait for a signal from the write side
	struct epoll_event ev;
	epoll_wait(pImpl->epoll_fd, &ev, 1, timeout);
}

void EPoll::send_ready_signal() {
	// Simple byte write to signal whatever is waiting on the other end
	write(pImpl->pipe_fds.writefd, "\x1", 1);

	// Clean the pipe
	char byte;
	read(pImpl->pipe_fds.writefd, &byte, 1);
}
