#include <CLI/CLI.hpp>
#include <cstdint>
#include <string>

namespace {

/**
slipstream \
  --symbol    SYNTH1 \
  --max-quantity  500 \
  --participation-cap 0.15 \
  --vwap-window-ms 30000 \
  --band-bps       25.5 \
  --md-host 127.0.0.1 --md-port 14200 \
  --oe-host 127.0.0.1 --oe-port 14300 \
  --transport      tcp
*/
// The symbol to benchmark
std::string symbol;
// The maximum quantity a single trade can mobilize
uint16_t max_quantity;
// The market participation cap
float participation_cap;
// Voume weighted average window duraton
uint16_t vwap_window_ms;
// Required basis point edge for trade to be accepted
float band_bps;
// Market data listen host
std::string md_host;
// Market data listen port
std::string md_port;
// Order entry listen host
std::string oe_host;
// Order entry listen port
std::string oe_port;
// Transport protocol to use
std::string transport;

void construct_cli_parser(CLI::App *app) {
	// Name and description
	app->name("Slipstream")->description("Lightspeed volume weighted trade benchmarking system.");

	// Options
	app->add_option("-s,--symbol", symbol, "the symbol to track and benchmark")->ignore_case();
	app->add_option("");
}

}; // namespace

int main(int argc, char **argv) {
	// CLI setup
	CLI::App app;
	construct_cli_parser(&app);

	// Add

	return 0;
}
