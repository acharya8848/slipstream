#include "spsc_queue/spsc_queue.hpp"

template <typename E, std::size_t N>
void SPSCQueue<E, N>::append(E element) {
	// Insert the element at the current write head and move it forward
	circular_buffer[write_head] = element;
	write_head = (write_head + 1) % N;

	// Singal data availability
	epoll.send_ready_signal();
}

template <typename E, std::size_t N>
const E &SPSCQueue<E, N>::peek() {
	// If read and write heads are at the same position, gotta wait for data
	if(read_head == write_head) {
		// Block until data availability signal comes through (does not timeout for now)
		int timeout = -1;
		epoll.wait_ready_signal(timeout);
	}

	// if we're here, there's guaranteed to be at least one element ready
	return circular_buffer.at(read_head);
}

template <typename E, std::size_t N>
void SPSCQueue<E, N>::pop() {
	// Push the read head forward
	read_head = (read_head + 1) % N;
}
