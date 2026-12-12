#pragma once

#include <array>
#include <cstddef>

#include "poll_lib/poll_lib.hpp"

/**
 * A generic lock free single-produer single-consumer queue
 */
template <typename E, std::size_t N>
	requires(N >= 2)
class SPSCQueue {
  public:
	/**
	 * Insert the element into the queue
	 * @param element The element to append to the end of the queue
	 */
	void append(E element) {
		// Insert the element at the current write head and move it forward
		circular_buffer[write_head] = element;
		write_head = (write_head + 1) % N;

		// Singal data availability
		epoll.send_ready_signal();
	}

	/**
	 * Reference to the first element in the queue
	 * Blocks until something can be returned
	 */
	const E &peek() {
		// If read and write heads are at the same position, gotta wait for data
		if(read_head == write_head) {
			// Block until data availability signal comes through (does not timeout for now)
			int timeout = -1;
			epoll.wait_ready_signal(timeout);
		}

		// if we're here, there's guaranteed to be at least one element ready
		return circular_buffer.at(read_head);
	}

	/**
	 * Pop the first element in the queue
	 * Doesn't block so be caseful with this one
	 */
	void pop() {
		// Push the read head forward
		read_head = (read_head + 1) % N;
	}

  private:
	/**
	 * Low-level signalling mechanism
	 */
	EPoll epoll{};

	/**
	 * Private array to be used as a circular buffer
	 */
	std::array<E, N> circular_buffer;

	/**
	 * Position of the read head on the circular buffer
	 */
	std::size_t read_head{0};

	/**
	 * Position for the write head on the circular buffer
	 */
	std::size_t write_head{0};
};
