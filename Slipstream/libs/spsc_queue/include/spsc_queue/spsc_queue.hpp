#include <array>
#include <cstddef>

#include "poll_lib/poll_lib.hpp"

/**
 * A generic lock free single-produer single-consumer queue that makes use of epoll
 */
template <typename E, std::size_t N>
class SPSCQueue {
  public:
	/**
	 * Insert the element into the queue
	 * @param element The element to append to the end of the queue
	 */
	void append(E element);

	/**
	 * Reference to the first element in the queue
	 * Blocks until something can be returned
	 */
	const E &peek() const;

	/**
	 * Pop the first element in the queue
	 * Doesn't block so be caseful with this one
	 */
	void pop();

  private:
	/**
	 * Low-level signalling mechanism
	 */
	EPoll epoll;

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
