#include <cstdint>
#include <memory>
#include <sstream>
#include <thread>

#include "spdlog/common.h"
#include "spdlog/logger.h"

#include "connman/connman.hpp"
#include "data/data.hpp"
#include "logger/logger.hpp"
#include "options/options.hpp"
#include "os/serversocket.hpp"
#include "os/streamsocket.hpp"
#include "slipstream/slipstream.hpp"

#define SLIPSTREAM_SERVER_NAME "slipstream_server"

struct SlipStream::SlipStreamPrivate {
	// Storage
	std::string					 md_host;
	std::string					 md_port;
	std::string					 oe_host;
	std::string					 oe_port;
	SlipStreamOptions::Transport transport;
	std::string					 symbol;
	uint16_t					 max_quantity;
	uint16_t					 participation_cap;
	uint16_t					 vwap_window_ms;
	uint32_t					 band_bps;

	// Logger
	spdlog::logger logger;

	// Storage
	ClientInteractionBlock order_entry_client_data{.read_storage = nullptr, .write_storage = nullptr, .is_active = []() { return false; }};
	ClientInteractionBlock market_data_client_data{.read_storage = nullptr, .write_storage = nullptr, .is_active = []() { return false; }};

	// Default constructor
	SlipStreamPrivate(std::string				   _md_host,
					  std::string				   _md_port,
					  std::string				   _oe_host,
					  std::string				   _oe_port,
					  SlipStreamOptions::Transport _transport,
					  std::string				   _symbol,
					  uint16_t					   _max_quantity,
					  uint16_t					   _participation_cap,
					  uint16_t					   _vwap_window_ms,
					  uint32_t					   _band_bps) :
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
		logger{SlipStreamLogger::Logger::getInstance().new_logger(SLIPSTREAM_SERVER_NAME)} {

		// Tell the logger to log everything
		logger.set_level(spdlog::level::trace);

		// Set up the new client handlers
		// Order Entry client setup
		Server::getInstance().listen(oe_host, oe_port, [this](StreamSocket &&new_client) {
			// If we're already connected, refuse the connection
			if(this->order_entry_client_data.read_storage != nullptr) {
				this->logger.warn("order entry client already connected; refusing new attempt;");
				return;
			}

			this->order_entry_client_data = ConnMan::getInstance().register_client(std::move(new_client));
			this->logger.info("handed new order entry client connection to connman");
		});
		// Market Data client setup
		Server::getInstance().listen(md_host, md_port, [this](StreamSocket &&new_client) {
			// Only a single market data client for the time being
			if(this->market_data_client_data.read_storage != nullptr) {
				this->logger.warn("market data client already connected; refusing new attempt;");
				return;
			}

			this->market_data_client_data = ConnMan::getInstance().register_client(std::move(new_client));
			this->logger.info("handed new market data client connection to connman");
		});
	}

	// Run loop
	void run() {
#ifdef DEBUG
		// Given input echo for debugging
		logger.debug("MarketData Host:\t'{}'", md_host);
		logger.debug("MarketData Port:\t'{}'", md_port);
		logger.debug("OrderEntry Host:\t'{}'", oe_host);
		logger.debug("OrderEntry Port:\t'{}'", oe_port);
		logger.debug("Transport:\t\t'{}'", transport);
		logger.debug("symbol:\t\t\t'{}'", symbol);
		logger.debug("MaxQuantity:\t\t'{}'", max_quantity);
		logger.debug("ParticipationCap:\t'{}'", participation_cap);
		logger.debug("Averaging Window:\t'{}ms'", vwap_window_ms);
		logger.debug("BandBasis:\t\t'{}'", band_bps);
#endif

		// Start IO thread
		std::jthread connman_io{[]() { ConnMan::getInstance().start_io(); }};
		// Start server thread
		std::jthread server_accept{[]() { Server::getInstance().start_listening(); }};

		// TODO: Fully implement the slipstream logic later
		// Wait for the market data client to connect
		logger.info("waiting for market data client;");
		do {
			if(market_data_client_data.is_active()) { break; }

			std::this_thread::yield();
		} while(true);
		logger.info("market data client connected successfully;");
		while(market_data_client_data.is_active()) {
			if(!market_data_client_data.read_storage->read_ready()) {
				std::this_thread::yield();
				continue;
			}

			logger.info("market data client sent something;");

			const SlipStreamData::DataPacketWithType &incoming_packet_with_type = market_data_client_data.read_storage->peek_read();
			const SlipStreamData::MessageType		 &data_type = incoming_packet_with_type.data_type;
			const SlipStreamData::DataPacket		 &data_packet = incoming_packet_with_type.data;

			logger.info("received data packet type: '{}';", incoming_packet_with_type.data_type);
			switch(data_type) {
				case SlipStreamData::MessageType::Quote: {
					const SlipStreamData::Quote &quote = data_packet.quote;
					logger.info("Quote {{ Symbol: '{}', Timestamp: '{}', BidPrice: '{}', AskPrice: '{}', BidQuantity: '{}', AskQuantity: '{}' }};",
								reinterpret_cast<const char *>(quote.symbol),
								quote.ts_ns,
								quote.bid_px,
								quote.ask_px,
								quote.bid_qty,
								quote.ask_qty);
					break;
				}
				case SlipStreamData::MessageType::Trade: logger.info("processing trade data packet;"); break;
				case SlipStreamData::MessageType::HeartBeat: logger.info("processing heartbeat data packet;"); break;
				case SlipStreamData::MessageType::SessionControl: logger.info("processing sessioncontrol data packet;"); break;
				case SlipStreamData::MessageType::ExecReport: logger.info("processing execreport data packet;"); break;
				case SlipStreamData::MessageType::NewOrder: logger.info("processing neworder data packet;"); break;
				default: logger.error("cannot process unknown data type;"); break;
			}

			market_data_client_data.read_storage->push_read_forward();
		}
		logger.info("market data client disconnected;");

		// IO thread graceful stop signal
		ConnMan::getInstance().stop_io_thread();
		Server::getInstance().stop();
	}

	~SlipStreamPrivate() {}
};

SlipStream::SlipStream(std::string					_md_host,
					   std::string					_md_port,
					   std::string					_oe_host,
					   std::string					_oe_port,
					   SlipStreamOptions::Transport _transport,
					   std::string					_symbol,
					   uint16_t						_max_quantity,
					   uint16_t						_participation_cap,
					   uint16_t						_vwap_window_ms,
					   uint32_t						_band_bps) :
	pImpl{std::make_unique<SlipStreamPrivate>(
		_md_host, _md_port, _oe_host, _oe_port, _transport, _symbol, _max_quantity, _participation_cap, _vwap_window_ms, _band_bps)} {}

SlipStream::~SlipStream() {}

void SlipStream::run() { pImpl->run(); }
