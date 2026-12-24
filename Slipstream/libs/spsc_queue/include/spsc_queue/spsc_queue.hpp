#pragma once

#include <array>
#include <cstddef>

#include "data/data.hpp"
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
	 * Optional data type signal */
	uint8_t data_type{0};

  public:
	/**
	 * Default constructor that determines the small object optimization
	 */
	SPSCQueue() {}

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
	 * Block until we're ready
	 */
	inline void wait_write_ready() {
		if((read_head == write_head) && !(static_cast<bool>(read_light) ^ static_cast<bool>(write_light))) {
			// Block until data can be inserted
			write_waiting = true;
			int timeout = -1;
			read_to_write_signal.wait_ready(timeout);
			write_waiting = false;
		}
	}

	/**
	 * Insert the element into the queue
	 * @param element The element to append to the end of the queue
	 */
	void append(E element) {
		wait_write_ready();

		// Insert the element at the current write head and move it forward
		circular_buffer[write_head] = element;
		write_head = (write_head + 1) % N;
		if(write_head == 0) { write_light = static_cast<bool>(write_light) ? SlipStreamData::Light::Green : SlipStreamData::Light::Red; }

		// Singal data availability
		if(read_waiting) { write_to_read_signal.send_ready(); }
	}

	/**
	 * Raw access to the current write queue position
	 */
	std::byte *raw_write_location() const {
		// const_cast to work around the const-ness of the function
		E *element_ptr = const_cast<E *>(&circular_buffer[write_head]);

		return reinterpret_cast<std::byte *>(element_ptr);
	}

	/**
	 * Raw access to the current read queue position
	 */
	std::byte *raw_read_location() const {
		// const_cast to work around the const-ness of the function
		E *element_ptr = const_cast<E *>(&circular_buffer[read_head]);

		return reinterpret_cast<std::byte *>(element_ptr);
	}

	/**
	 * Move write head by one step
	 */
	void push_write_forward() {
		wait_write_ready();

		// Push write head forward
		write_head = (write_head + 1) % N;
		if(write_head == 0) { write_light = static_cast<bool>(write_light) ? SlipStreamData::Light::Green : SlipStreamData::Light::Red; }

		// Signal availability
		if(read_waiting) { write_to_read_signal.send_ready(); }
	}

	/**
	 * Check if either retrieving or writing something to the queue would cause a block
	 * @param write If the block check needs to be done for write operations, pass true here (defaults to false)
	 * @returns true if the operation would block, false otherwise
	 */
	bool would_block(bool write = false) const {
		if(write && (read_head == write_head) && !(static_cast<bool>(read_light) ^ static_cast<bool>(write_light))) {
			return true;
		} else if((read_head == write_head) && (static_cast<bool>(read_light) ^ static_cast<bool>(write_light))) {
			return true;
		}

		return false;
	}

	/**
	 * Reference to the first element in the queue
	 * Blocks until something can be returned
	 */
	const E &peek() {
		// If read and write heads are at the same position, gotta wait for data
		if((read_head == write_head) && (static_cast<bool>(read_light) ^ static_cast<bool>(write_light))) {
			// Block until data availability signal comes through (does not timeout for now)
			read_waiting = true;
			int timeout = -1;
			write_to_read_signal.wait_ready(timeout);
			read_waiting = false;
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
		if(read_head == 0) { read_light = static_cast<bool>(read_light) ? SlipStreamData::Light::Green : SlipStreamData::Light::Red; }

		// If the write is waiting, signal it to go ahead
		if(write_waiting) { read_to_write_signal.send_ready(); }
	}

  private:
	/**
	 * Low-level signalling mechanism
	 */
	InterProcessSignal write_to_read_signal{};
	InterProcessSignal read_to_write_signal{};

	/**
	 * Private array to be used as a circular buffer
	 */
	std::array<E, N> circular_buffer;

	/**
	 * Position of the read head on the circular buffer
	 */
	std::size_t read_head{0};

	/**
	 * Read light switch
	 */
	SlipStreamData::Light read_light{SlipStreamData::Light::Red};

	/**
	 * If a read is waiting for data to come in, this will be set
	 */
	bool read_waiting{false};

	/**
	 * Position for the write head on the circular buffer
	 */
	std::size_t write_head{0};

	/**
	 * Write light switch
	 */
	SlipStreamData::Light write_light{SlipStreamData::Light::Green};

	/**
	 * If the write is waiting for a spot to write things to, this will be set
	 */
	bool write_waiting{false};
};
