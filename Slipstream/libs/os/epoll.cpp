#include <atomic>
#include <cstdint>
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
	 * Total count of fds being tracked by this instance
	 */
	std::atomic<size_t> tracked_fds_count{0};

	/**
	 * Integer file-director corresponding to the epoll instance
	 */
	FileDescriptor epoll_fd{-1};

	/**
	 * Thin wrapper over epoll_ctl
	 */
	bool ctl(int op, const FileDescriptor &fd_to_track, uint32_t fd_triggers) {
		ev.events = fd_triggers;
		ev.data.fd = fd_to_track();
		if(epoll_ctl(epoll_fd(), op, fd_to_track(), &ev) == -1) {
			return false;
		} else {
			tracked_fds_count++;
			return true;
		}
	}

	EPollPrivate() {
		// Create the epoll fd
		epoll_fd(epoll_create1(0));
		if(epoll_fd() == -1) { throw std::runtime_error(std::format("Unable to create an epoll instance; ERRNO: {}", errno)); }
	}

	~EPollPrivate() {}
};

EPoll::EPoll() : pImpl{std::make_unique<EPollPrivate>()} {}
EPoll::~EPoll() {}

EPoll::EPoll(EPoll &&other) : pImpl{std::move(other.pImpl)} {}
EPoll &EPoll::operator=(EPoll &&other) {
	if(this != &other) { pImpl = std::move(other.pImpl); }
	return *this;
}

const FileDescriptor &EPoll::get_epoll_fd() const noexcept { return pImpl->epoll_fd; }

bool EPoll::track_input_edge_triggered(const FileDescriptor &fd_to_track) noexcept {
	return pImpl->ctl(EPOLL_CTL_ADD, fd_to_track, EPOLLIN | EPOLLET);
}

bool EPoll::untrack_input_edge_triggered(const FileDescriptor &fd_to_untrack) noexcept {
	return pImpl->ctl(EPOLL_CTL_DEL, fd_to_untrack, EPOLLIN | EPOLLET);
}

bool EPoll::track_io_edge_triggered(const FileDescriptor &fd_to_track) noexcept {
	return pImpl->ctl(EPOLL_CTL_ADD, fd_to_track, EPOLLIN | EPOLLOUT | EPOLLET);
}

bool EPoll::untrack_io_edge_triggered(const FileDescriptor &fd_to_untrack) noexcept {
	return pImpl->ctl(EPOLL_CTL_DEL, fd_to_untrack, EPOLLIN | EPOLLOUT | EPOLLET);
}

bool EPoll::is_valid() const noexcept { return (pImpl->epoll_fd() != -1); }

bool EPoll::wait(int timeout) noexcept {
	struct epoll_event wait_event[1];
	return epoll_wait(this->pImpl->epoll_fd(), wait_event, 1, timeout);
}

int EPoll::wait_many(int timeout, FileDescriptor *subject_fds, size_t N) {
	if(pImpl->evs.capacity() < N) {
		pImpl->evs.reserve(N);
		for(size_t i = 0; i < N; i++) { pImpl->evs.emplace_back(epoll_event{}); }
	}

	int events_count{0};
	if((events_count = epoll_wait(pImpl->epoll_fd(), pImpl->evs.data(), static_cast<int>(N), timeout)) > 0) {
		for(int i = 0; i < events_count; i++) {
			const auto &event = this->pImpl->evs[static_cast<size_t>(i)];
			subject_fds[i](event.data.fd);
		}
	}
	return events_count;
}

int EPoll::wait_many(int timeout, std::vector<int> &subject_fds) {
	size_t tracked_fds_count{pImpl->tracked_fds_count};
	if(pImpl->evs.capacity() < tracked_fds_count) { pImpl->evs.reserve(tracked_fds_count); }
	if(subject_fds.capacity() < tracked_fds_count) { subject_fds.reserve(tracked_fds_count); }

	// Clean old data
	subject_fds.clear();

	// Check for new events
	int events_count{-1};
	if((events_count = epoll_wait(pImpl->epoll_fd(), pImpl->evs.data(), static_cast<int>(tracked_fds_count), timeout)) > 0) {
		for(int i = 0; i < events_count; i++) {
			const auto &event = pImpl->evs.data()[i];
			subject_fds.push_back(event.data.fd);
		}
	}
	return events_count;
}
