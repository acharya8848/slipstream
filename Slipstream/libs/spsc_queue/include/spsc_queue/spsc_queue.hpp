#pragma once

#include <array>
#include <cstddef>
#include <type_traits>
#include <vector>

#include "os/signal.hpp"

/**
 * A generic lock free single-produer single-consumer queue
 * with compile-time small object optimization
 */
template <typename E, std::size_t N>
	requires(N >= 2)
class SPSCQueue {
  public:
	/**
	 * Number of bytes an object needs to fit in to qualify for small-object-optimization
	 */
	static const size_t SMALL_OBJECT_MAX_SIZE = 16;

  public:
	/**
	 * Default constructor that determines the small object optimization
	 */
	SPSCQueue() : circular_buffer(create_storage()) {}

	/**
	 * Copy assignment operator overload
	 */
	SPSCQueue<E, N> &operator=(const SPSCQueue<E, N> &other) {
		// Self-assignment guard
		if(this == &other) { return *this; }

		// Preserve read and write head positions
		read_head = other.read_head;
		write_head = other.write_head;

		// Preserve queue data
		for(std::size_t i = 0; i < N; i++) { circular_buffer[i] = other.circular_buffer[i]; }
	}

	/**
	 * Copy constructor
	 */
	SPSCQueue(const SPSCQueue<E, N> &other) {
		// Preserve read and write head positions
		read_head = other.read_head;
		write_head = other.write_head;

		// Preserve queue data
		for(std::size_t i = 0; i < N; i++) { circular_buffer[i] = other.circular_buffer[i]; }
	}

	/**
	 * Insert the element into the queue
	 * @param element The element to append to the end of the queue
	 */
	void append(E element) {
		// Insert the element at the current write head and move it forward
		circular_buffer[write_head] = element;
		write_head = (write_head + 1) % N;

		// Singal data availability
		signal.send_ready();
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
			signal.wait_ready(timeout);
		}

		// if we're here, there's guaranteed to be at least one element ready
		return circular_buffer[read_head];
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
	InterProcessSignal signal{};

	/**
	 * Private array to be used as a circular buffer
	 */
	using ArrayOrVector = std::conditional_t<(sizeof(E) <= SMALL_OBJECT_MAX_SIZE), std::array<E, N>, std::vector<E>>;
	static ArrayOrVector create_storage() {
		if constexpr(sizeof(E) <= SMALL_OBJECT_MAX_SIZE) return {};
		else return ArrayOrVector(N);
	}
	ArrayOrVector circular_buffer;

	/**
	 * Position of the read head on the circular buffer
	 */
	std::size_t read_head{0};

	/**
	 * Position for the write head on the circular buffer
	 */
	std::size_t write_head{0};
};
