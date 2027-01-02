#pragma once

#include <array>
#include <atomic>
#include <cstddef>

#include "data/data.hpp"
#include "os/signal.hpp"

/**
 * A generic lock free single-produer single-consumer queue
 */
template <typename E, std::size_t N>
	requires(N >= 2)
class SPSCQueue {
  public:
	/**
	 * Default constructor that determines the small object optimization
	 */
	SPSCQueue() {}

	/**
	 * Copy constructor
	 */
	SPSCQueue(const SPSCQueue<E, N> &other) { *this = other; }

	/**
	 * Copy assignment operator overload
	 */
	SPSCQueue<E, N> &operator=(const SPSCQueue<E, N> &other) {
		// Self-assignment guard
		if(this == &other) { return *this; }

		// Preserve read and write head positions
		read_head = other.read_head;
		read_light = other.read_light;
		write_head = other.write_head;
		write_light = other.write_light;

		// Preserve queue data
		for(std::size_t i = 0; i < N; i++) { circular_buffer[i] = other.circular_buffer[i]; }

		return *this;
	}

	/**
	 * Check if we can start writing data
	 * @returns true if writing is permitted, false otherwise
	 */
	inline bool write_ready() const {
#ifdef DEBUG
		bool heads_overlap = (read_head != write_head);
		bool cycles_overlap = static_cast<bool>(read_light) ^ static_cast<bool>(write_light);
		return (heads_overlap || cycles_overlap);
#else
		return ((read_head != write_head) || (static_cast<bool>(read_light) ^ static_cast<bool>(write_light)));
#endif
	}

	/**
	 * Block until we're ready to push new data into the queue
	 * @param timeout number of milliseconds to wait for queue to be read ready (-1 blocks forever)
	 */
	inline void wait_write_ready(int timeout = -1) {
		// Write head has caught up to the read head iff both lights are the same color
		if(!write_ready()) {
			write_waiting = true;
			read_to_write_signal.wait_ready(timeout);
			write_waiting = false;
		}
	}

	/**
	 * Raw access to the current write queue position
	 */
	std::byte *raw_write_location() {
#ifdef DEBUG
		size_t	   current_write_head = write_head;
		E		  *current_write_element_ptr = &circular_buffer[current_write_head];
		std::byte *current_write_element_raw_ptr = reinterpret_cast<std::byte *>(current_write_element_ptr);

		return current_write_element_raw_ptr;
#else
		return reinterpret_cast<std::byte *>(&circular_buffer[write_head]);
#endif
	}

	/**
	 * Move write head by one step
	 * Does not check if it permissible to do this
	 */
	void push_write_forward() {
		// Push write head forward
		write_head = (write_head + 1) % N;
		if(write_head == 0) { write_light = static_cast<bool>(write_light) ? SlipStreamData::Light::Green : SlipStreamData::Light::Red; }

		// Signal availability
		if(read_waiting.exchange(false, std::memory_order::acq_rel)) { write_to_read_signal.send_ready(); }
	}

	// TODO: Create something similar to std::vector<T>::emplace_back for practice

	/**
	 * Reference to the element at the read head
	 */
	E &peek_write() { return circular_buffer[write_head]; }

	/**
	 * Check if we can start reading data
	 * @returns true if reading is permitted, false otherwise
	 */
	inline bool read_ready() const {
#ifdef DEBUG
		bool heads_overlap = (read_head != write_head);
		bool cycles_overlap = static_cast<bool>(read_light) ^ static_cast<bool>(write_light);
		return (heads_overlap || !cycles_overlap);
#else
		return ((read_head != write_head) || !(static_cast<bool>(read_light) ^ static_cast<bool>(write_light)));
#endif
	}

	/**
	 * Block until we're ready to read new data from the queue
	 * @param timeout number of milliseconds to wait for queue to be write ready (-1 blocks forever)
	 */
	inline void wait_read_ready(int timeout = -1) {
		// Read has caught up to the write head iff both lights are different color
		if(!read_ready()) {
			read_waiting = true;
			write_to_read_signal.wait_ready(timeout);
		}
	}

	/**
	 * Raw access to the current read queue position
	 */
	const std::byte *raw_read_location() const { return reinterpret_cast<const std::byte *>(&circular_buffer[read_head]); }

	/**
	 * Move read head by one step
	 * Does not check if it is permissible to do this
	 */
	void push_read_forward() {
		read_head = (read_head + 1) % N;
		if(read_head == 0) { read_light = static_cast<bool>(read_light) ? SlipStreamData::Light::Green : SlipStreamData::Light::Red; }

		// Singal data availability
		if(write_waiting.exchange(false, std::memory_order::acq_rel)) { read_to_write_signal.send_ready(); }
	}

	/**
	 * Reference to the element at the read head
	 */
	const E &peek_read() const { return circular_buffer[read_head]; }

	/**
	 * Resets the queue as if it were just created.
	 * Nothing needs to be waiting to either read or write to the queue
	 * for this to succeed.
	 *
	 * @returns true if reset happened, false otherwise
	 */
	bool reset() {
		if(read_waiting || write_waiting) { return false; }

		write_head = 0;
		write_light = SlipStreamData::Light::Green;
		read_head = 0;
		read_light = SlipStreamData::Light::Red;

		return true;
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
	std::atomic<bool> read_waiting{false};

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
	std::atomic<bool> write_waiting{false};
};
