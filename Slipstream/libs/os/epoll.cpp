#include <array>
#include <format>
#include <vector>

#include "os/epoll.hpp"

extern "C" {
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <unistd.h>
}

/**
 * Thin abstraction over an epoll instance
 */
struct EPoll::EPollPrivate {
	/**
	 * Reusable space for an epoll event
	 */
	struct epoll_event				ev{};
	std::vector<struct epoll_event> evs;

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
	bool ctl(const int &operation, const int &fd_to_track, struct epoll_event &event) { return (epoll_ctl(epoll_fd, operation, fd_to_track, &event) == -1 ? false : true); }

	/**
	 * Thin wrapper over epoll_wait
	 * @param timeout number of milliseconds to wait for (-1 blocks forever)
	 * @param ev_arr The array of epoll_event structs to fill with event data
	 * @param max_events The maximum number of events to report on at one time
	 * @returns True if there is activity in the fd being tracked, false if the timeout was hit
	 */
	int wait(const int &timeout, struct epoll_event *ev_arr, const int &max_events) { return epoll_wait(epoll_fd, ev_arr, max_events, timeout); }
};

EPoll::EPoll() : pImpl{std::make_unique<EPollPrivate>()} {}
EPoll::~EPoll() {}

int EPoll::get_epoll_fd() const noexcept { return pImpl->epoll_fd; }

bool EPoll::track_input_edge_triggered(int fd_to_track) noexcept {
	pImpl->ev.events = EPOLLIN | EPOLLET;
	pImpl->ev.data.fd = fd_to_track;
	return pImpl->ctl(EPOLL_CTL_ADD, fd_to_track, pImpl->ev);
}

bool EPoll::untrack_input_edge_triggered(int fd_to_untrack) noexcept {
	pImpl->ev.events = EPOLLIN | EPOLLET;
	pImpl->ev.data.fd = fd_to_untrack;
	return pImpl->ctl(EPOLL_CTL_DEL, fd_to_untrack, pImpl->ev);
}

bool EPoll::is_valid() const noexcept { return (get_epoll_fd() != -1); }

bool EPoll::wait(int timeout) noexcept {
	struct epoll_event wait_event[1];
	return (pImpl->wait(timeout, wait_event, 1) != 0);
}

template <std::size_t N>
int EPoll::wait_many(int timeout, std::array<SubjectFD, N> &subject_fds) noexcept {
	if(pImpl->evs.capacity() < N) { pImpl->evs.reserve(N); }

	int events_count = pImpl->wait(timeout, pImpl->evs.data(), N);
	if(events_count == 0) { return events_count; }

	for(int i = 0; i < events_count; i++) {
		struct epoll_event event = pImpl->evs[static_cast<size_t>(i)];
		subject_fds[i] = event.data.fd;
	}
}
