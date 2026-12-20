#pragma once

#include <cstdint>
#include <spdlog/common.h>
#include <spdlog/logger.h>
#include <string>

#include "logger/logger.hpp"

#include "options.hpp"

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
			   SlipstreamOptions::Transport _transport,
			   std::string					_symbol,
			   uint16_t						_max_quantity,
			   uint16_t						_participation_cap,
			   uint16_t						_vwap_window_ms,
			   uint32_t						_band_bps) :
		md_host{_md_host},
		md_port{_md_port},
		oe_host{_oe_host},
		oe_port{_oe_port},
		transport{_transport},
		symbol{_symbol},
		max_quantity{_max_quantity},
		participation_cap{_participation_cap},
		vwap_window_ms{_vwap_window_ms},
		band_bps{_band_bps},
		logger{Logger::getInstance().new_logger("slipstream_server")} {
		logger.set_level(spdlog::level::trace);
	}

	/**
	 * Start the server
	 */
	void run();

  private:
	// Storage for privates
	std::string					 md_host;
	std::string					 md_port;
	std::string					 oe_host;
	std::string					 oe_port;
	SlipstreamOptions::Transport transport;
	std::string					 symbol;
	uint16_t					 max_quantity;
	uint16_t					 participation_cap;
	uint16_t					 vwap_window_ms;
	uint32_t					 band_bps;

	// Logger
	spdlog::logger logger;
};
