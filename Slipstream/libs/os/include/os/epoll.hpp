#pragma once

#include <memory>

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
	 * Retrieve the file descriptor of this epoll instance
	 * @returns Integer representing the file descriptor for the epoll instance
	 */
	int get_epoll_fd() const noexcept;

	/**
	 * Check if the epoll file descriptor is still valid
	 */
	bool is_valid() const noexcept;

	/**
	 * Setup the epoll to track the given input in edge triggered mode
	 * @param int Valid file descriptor to track
	 */
	bool track_input_edge_triggered(int) noexcept;

	/**
	 * Modify the epoll to untrack the given input
	 * @param int Valid file descriptor to untrack
	 */
	bool untrack_input_edge_triggered(int) noexcept;

	/**
	 * Wait for data to be available in the tracked input
	 * @param int Timeout in number of milliseconds to wait for (-1 waits forever
	 * @returns False if the timeout was hit, true if the input is ready
	 */
	bool wait(int) noexcept;

  private:
	// Hide OS interactions
	struct EPollPrivate;
	std::unique_ptr<EPollPrivate> pImpl;
};
