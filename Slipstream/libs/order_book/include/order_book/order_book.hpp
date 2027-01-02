#include <cstddef>

/**
 * Order-book implementation
 */
class OrderBook {
  public:
	/**
	 * Defaults
	 */
	OrderBook();
	~OrderBook();

  private:
	/**
	 * Unix epoc nanoseconds as the tick counter
	 */
	std::size_t tick_ns{0};

	/**
	 * Permanent storage for active orders
	 */
};
