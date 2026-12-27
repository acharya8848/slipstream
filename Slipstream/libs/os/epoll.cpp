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
 * Custom enumerated type for epoll operation types
 */
enum class EPollOperation : uint8_t { Add = EPOLL_CTL_ADD, Delete = EPOLL_CTL_DEL, Modify = EPOLL_CTL_MOD };

/**
 * Custom enumerated type for epoll trigger types
 */
enum class EPollTrigger : uint8_t { Input = EPOLLIN, Output = EPOLLOUT, InOut = EPOLLIN | EPOLLOUT };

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
	bool ctl_et(EPollOperation &op, const FileDescriptor &subject_fd, EPollTrigger &fd_triggers) {
		ev.events = static_cast<uint32_t>(fd_triggers) | EPOLLET;
		ev.data.fd = subject_fd();

		if(epoll_ctl(epoll_fd(), static_cast<int>(op), subject_fd(), &ev) == -1) { return false; }

		// Book-keeping
		switch(op) {
			case EPollOperation::Add: tracked_fds_count++; break;
			case EPollOperation::Delete: tracked_fds_count--; break;
			default: break;
		}

		return true;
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
	EPollOperation operation = EPollOperation::Add;
	EPollTrigger   trigger = EPollTrigger::Input;
	return pImpl->ctl_et(operation, fd_to_track, trigger);
}

bool EPoll::untrack_input_edge_triggered(const FileDescriptor &fd_to_untrack) noexcept {
	EPollOperation operation = EPollOperation::Delete;
	EPollTrigger   trigger = EPollTrigger::Input;
	return pImpl->ctl_et(operation, fd_to_untrack, trigger);
}

bool EPoll::track_io_edge_triggered(const FileDescriptor &fd_to_track) noexcept {
	EPollOperation operation = EPollOperation::Add;
	EPollTrigger   trigger = EPollTrigger::InOut;
	return pImpl->ctl_et(operation, fd_to_track, trigger);
}

bool EPoll::untrack_io_edge_triggered(const FileDescriptor &fd_to_untrack) noexcept {
	EPollOperation operation = EPollOperation::Delete;
	EPollTrigger   trigger = EPollTrigger::InOut;
	return pImpl->ctl_et(operation, fd_to_untrack, trigger);
}

size_t EPoll::tracked_fds_count() const noexcept { return pImpl->tracked_fds_count.load(); }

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
