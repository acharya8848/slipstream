#pragma once

#include <cstdint>
#include <memory>
#include <spdlog/common.h>
#include <spdlog/logger.h>
#include <string>

#include "options/options.hpp"

class SlipStream {
  public:
	/**
	 * Constructor for the slipstream server
	 * @param md_host Hostname for market data client (can be empty)
	 * @param md_port Port for market data client
	 * @param oe_host Hostname for order entry client (can be empty)
	 * @param oe_port Port for order entry client
	 * @param transport The transport protocol to use for communication
	 * @param symbol The instrument symbol to trade
	 * @param max_quantity The maximum quantity a single order cannot exceed
	 * @param participation_cap Market participation cap for the instrument being traded
	 * @param vwap_window_ms Size of rolling window for volume averaging in ms
	 * @param band_bps THe basis points edge needed for trade to be allowed
	 */
	SlipStream(std::string					_md_host,
			   std::string					_md_port,
			   std::string					_oe_host,
			   std::string					_oe_port,
			   SlipStreamOptions::Transport _transport,
			   std::string					_symbol,
			   uint16_t						_max_quantity,
			   uint16_t						_participation_cap,
			   uint16_t						_vwap_window_ms,
			   uint32_t						_band_bps);

	/**
	 * Default destructor
	 */
	~SlipStream();

	/**
	 * Start the server
	 */
	void run();

  private:
	struct SlipStreamPrivate;
	std::unique_ptr<SlipStreamPrivate> pImpl;
};
