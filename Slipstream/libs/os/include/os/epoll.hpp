#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

#include "os/filedescriptor.hpp"

/**
 * Simple abstraction over linux epoll
 */
class EPoll {
  public:
	/**
	 * Default constructor
	 */
	EPoll();

	/**
	 * Default destructor
	 */
	~EPoll();

	/**
	 * Move semantics
	 */
	EPoll(EPoll &&);
	EPoll &operator=(EPoll &&);

	/**
	 * Retrieve the file descriptor of this epoll instance
	 * @returns Integer representing the file descriptor for the epoll instance
	 */
	const FileDescriptor &get_epoll_fd() const noexcept;

	/**
	 * Check if the epoll file descriptor is still valid
	 */
	bool is_valid() const noexcept;

	/**
	 * Setup the epoll to track the given input in edge triggered mode
	 * @param FileDescriptor Valid file descriptor to track
	 */
	bool track_input_edge_triggered(const FileDescriptor &) noexcept;

	/**
	 * Modify the epoll to untrack the given input
	 * @param FileDescriptor Valid file descriptor to untrack
	 */
	bool untrack_input_edge_triggered(const FileDescriptor &) noexcept;

	/**
	 * Setup the epoll to track the given output in edge triggered mode
	 * @param FileDescriptor Valid file descriptor to track
	 */
	bool track_io_edge_triggered(const FileDescriptor &) noexcept;

	/**
	 * Modify the epoll to untrack the given output
	 * @param FileDescriptor Valid file descriptor to untrack
	 */
	bool untrack_io_edge_triggered(const FileDescriptor &) noexcept;

	/**
	 * Retrieve the number of fds this instance is tracking
	 */
	size_t tracked_fds_count() const noexcept;

	/**
	 * Wait for data to be available in one of the tracked inputs
	 * When used with an instance tracking multiple inputs, any one of them can be returned randomly
	 * @param int Timeout in number of milliseconds to wait for (-1 waits forever
	 * @returns False if the timeout was hit, true if the input is ready
	 */
	bool wait(int) noexcept;

	/**
	 * Wait for tracked inputs to be ready
	 * @param timeout Timeout in number of milliseconds to wait for (-1 waits forever)
	 * @param subject_fds The array to put event triggering FDs in
	 * @returns Number of events that fired
	 */
	template <std::size_t N>
	inline int wait_many(int timeout, std::array<FileDescriptor, N> &subject_fds) {
		return wait_many(timeout, subject_fds.data(), N);
	}

	/**
	 * Wait for tracked inputs to be ready
	 * @param int Timeout in number of milliseconds to wait for (-1 waits forever)
	 * @param vector<SubjectFD> The array to put event triggering FDs in
	 * @returns Number of events that fired
	 */
	int wait_many(int, std::vector<int> &);

	/**
	 * Wait for the tracked inputs to be ready
	 * @param int Timeout in number of milliseconds to wait for (-1 waits forever)
	 * @param FileDescriptor* raw access to array of file descriptors to store event generating ones into
	 * @param size_t maximum capacity of the passed in file descriptor raw array
	 * @returns Number of events that fired
	 */
	int wait_many(int, FileDescriptor *, size_t);

  private:
	// Hide OS interactions
	struct EPollPrivate;
	std::unique_ptr<EPollPrivate> pImpl;
};
