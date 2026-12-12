#include <format>

#include "os/epoll.hpp"

extern "C" {
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <unistd.h>
}

/**
 * Reusable space for an epoll event
 */
struct epoll_event ev;

/**
 * Thin abstraction over an epoll instance
 */
struct EPoll::EPollPrivate {
	/**
	 * Integer file-director corresponding to the epoll instance
	 */
	const int epoll_fd{-1};

	EPollPrivate() : epoll_fd{epoll_create1(0)} {
		// Create the epoll fd
		if(epoll_fd == -1) { throw std::runtime_error(std::format("Unable to create an epoll instance; ERRNO: {}", errno)); }
	}

	~EPollPrivate() {
		if(epoll_fd != -1) close(epoll_fd);
	}

	/**
	 * Think wrapper over epoll_ctl
	 * @param operation one of EPOLL_CTL_* operations
	 * @param fd_to_track the valid file descriptor to operate on
	 * @param event epoll event data
	 * @returns True if the ctl call succeeds, false otherwise
	 */
	bool ctl(const int &operation, const int &fd_to_track, epoll_event &event) { return (epoll_ctl(epoll_fd, operation, fd_to_track, &event) == -1 ? false : true); }

	/**
	 * Thin wrapper over epoll_wait
	 * @param timeout number of milliseconds to wait for (-1 blocks forever)
	 * @returns True if there is activity in the fd being tracked, false if the timeout was hit
	 */
	bool wait(const int &timeout) { return (epoll_wait(epoll_fd, &ev, 1, timeout) == 0 ? false : true); }
};

EPoll::EPoll() : pImpl{std::make_unique<EPollPrivate>()} {}
EPoll::~EPoll() {}

int EPoll::get_epoll_fd() const noexcept { return pImpl->epoll_fd; }

bool EPoll::track_input_edge_triggered(int fd_to_track) noexcept {
	ev.events = EPOLLIN | EPOLLET;
	ev.data.fd = fd_to_track;
	return pImpl->ctl(EPOLL_CTL_ADD, fd_to_track, ev);
}

bool EPoll::untrack_input_edge_triggered(int fd_to_untrack) noexcept {
	ev.events = EPOLLIN | EPOLLET;
	ev.data.fd = fd_to_untrack;
	return pImpl->ctl(EPOLL_CTL_DEL, fd_to_untrack, ev);
}

bool EPoll::is_valid() const noexcept { return (get_epoll_fd() != -1); }

bool EPoll::wait(int timeout) noexcept { return pImpl->wait(timeout); }
