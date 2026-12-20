
#include "slipstream/slipstream.hpp"
#include "slipstream/options.hpp"

void SlipStream::run() {
	// Given input echo for debugging
	logger.debug("MarketData Host:\t'{}'", md_host);
	logger.debug("MarketData Port:\t'{}'", md_port);
	logger.debug("OrderEntry Host:\t'{}'", oe_host);
	logger.debug("OrderEntry Port:\t'{}'", oe_port);
	logger.debug("Transport:\t\t'{}'", (transport == SlipstreamOptions::Transport::TCP ? "TCP" : "UDP"));
	logger.debug("symbol:\t\t\t'{}'", symbol);
	logger.debug("MaxQuantity:\t\t'{}'", max_quantity);
	logger.debug("ParticipationCap:\t'{}'", participation_cap);
	logger.debug("Averaging Window:\t'{}ms'", vwap_window_ms);
	logger.debug("BandBasis:\t\t'{}'", band_bps);

	logger.critical("Not Implemented yet!!");
}
