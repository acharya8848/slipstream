#include "spsc_queue/spsc_queue.hpp"

template <typename E, std::size_t N>
void SPSCQueue<E, N>::append(E element) {
	// Insert the element at the current write head and move it forward
	circular_buffer[write_head] = element;
	write_head = (write_head % N);

	// Singal data availability
	epoll.send_ready_signal();
}

template <typename E, std::size_t N>
const E &SPSCQueue<E, N>::peek() const {
	// If the read head is ahead of the write head, we gotta wait for more data
}
