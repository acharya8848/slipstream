#include <cstddef>
#include <cstdint>
#include <unordered_map>

#include "data/data.hpp"

/**
 * Order-book implementation
 */
class OrderBook {
  public:
	// A pseudo ID for orders
	using QuotePID = uint16_t;
	// Hash type for symbol string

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
	size_t tick_ns;

	/**
	 * Simple counter (no mt please)
	 */
	QuotePID order_counter;

	/**
	 * Permanent storage for all active orders
	 */
	std::unordered_map<QuotePID, SlipStreamData::Quote> quote_storage;

	/**
	 * Quote indices
	 */
};
