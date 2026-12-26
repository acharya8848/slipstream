#pragma once

#include <memory>

/**
 * Simple abstraction over the linux epoll interface
 */
class InterProcessSignal {
  public:
	/**
	 * Default constructor
	 */
	InterProcessSignal();

	/**
	 * Default destructor
	 */
	~InterProcessSignal();

	/**
	 * Move semantics
	 */
	InterProcessSignal(InterProcessSignal &&);
	InterProcessSignal &operator=(InterProcessSignal &&);

	/**
	 * Helper that blocks execution until the other side signals
	 * Note that this will block execution until either there is an event, there is an OS signal, or the timeout is exceeded (if not -1)
	 * @param timeout The maximum amount of time to wait in milliseconds; uses monotonic clock; -1 blocks forever
	 * @returns False if the timeout was hit, true otherwise
	 */
	bool wait_ready(const int &timeout);

	/**
	 * Helper to send the signal that data is available to the other side
	 */
	void send_ready();

  private:
	// Hide OS interactions
	struct InterProcessSignalPrivate;
	std::unique_ptr<InterProcessSignalPrivate> pImpl;
};
