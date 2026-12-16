#include <array>
#include <format>
#include <vector>

extern "C" {
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <unistd.h>
}

#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"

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
	FileDescriptor epoll_fd{-1};

	EPollPrivate() {
		// Create the epoll fd
		epoll_fd(epoll_create1(0));
		if(epoll_fd() == -1) { throw std::runtime_error(std::format("Unable to create an epoll instance; ERRNO: {}", errno)); }
	}

	~EPollPrivate() {}
};

EPoll::EPoll() : pImpl{std::make_unique<EPollPrivate>()} {}
EPoll::~EPoll() {}

const FileDescriptor &EPoll::get_epoll_fd() const noexcept { return pImpl->epoll_fd; }

bool EPoll::track_input_edge_triggered(const FileDescriptor &fd_to_track) noexcept {
	pImpl->ev.events = EPOLLIN | EPOLLET;
	pImpl->ev.data.fd = fd_to_track();
	return (epoll_ctl(pImpl->epoll_fd(), EPOLL_CTL_ADD, fd_to_track(), &pImpl->ev) == -1 ? false : true);
}

bool EPoll::untrack_input_edge_triggered(const FileDescriptor &fd_to_untrack) noexcept {
	pImpl->ev.events = EPOLLIN | EPOLLET;
	pImpl->ev.data.fd = fd_to_untrack();
	return (epoll_ctl(pImpl->epoll_fd(), EPOLL_CTL_DEL, fd_to_untrack(), &pImpl->ev) == -1 ? false : true);
}

bool EPoll::track_io_edge_triggered(const FileDescriptor &fd_to_track) noexcept {
	pImpl->ev.events = EPOLLIN | EPOLLOUT | EPOLLET;
	pImpl->ev.data.fd = fd_to_track();
	return (epoll_ctl(pImpl->epoll_fd(), EPOLL_CTL_ADD, fd_to_track(), &pImpl->ev) == -1 ? false : true);
}

bool EPoll::untrack_io_edge_triggered(const FileDescriptor &fd_to_untrack) noexcept {
	pImpl->ev.events = EPOLLIN | EPOLLOUT | EPOLLET;
	pImpl->ev.data.fd = fd_to_untrack();
	return (epoll_ctl(pImpl->epoll_fd(), EPOLL_CTL_DEL, fd_to_untrack(), &pImpl->ev) == -1 ? false : true);
}

bool EPoll::is_valid() const noexcept { return (pImpl->epoll_fd() != -1); }

bool EPoll::wait(int timeout) noexcept {
	struct epoll_event wait_event[1];
	return epoll_wait(pImpl->epoll_fd(), wait_event, 1, timeout);
}

template <std::size_t N>
int EPoll::wait_many(int timeout, std::array<FileDescriptor, N> &subject_fds) noexcept {
	if(pImpl->evs.capacity() < N) { pImpl->evs.reserve(N); }

	int events_count{0};
	if((events_count = epoll_wait(pImpl->epoll_fd(), pImpl->evs.data(), N, timeout)) != 0) {
		for(int i = 0; i < events_count; i++) {
			const auto &event = pImpl->evs.at(static_cast<size_t>(i));
			subject_fds[i](event.data.fd);
		}
	}
	return events_count;
}
