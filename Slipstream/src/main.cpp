#include <CLI/CLI.hpp>
#include <cstdint>
#include <format>
#include <string>

#include "slipstream/options.hpp"
#include "slipstream/slipstream.hpp"

#define SLIPSTREAM_VERSION "0.0.1a"

namespace {

// Custom help text formatter (trivial for the time being)
class HelpFormatter : public CLI::Formatter {
  public:
	/**
	 * Default constructor
	 */
	HelpFormatter() : Formatter() {}
};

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
// The symbol to trade and benchmark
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
uint16_t md_port_uint16;
// Order entry listen host
std::string oe_host;
// Order entry listen port
uint16_t oe_port_uint16;
// Transport protocol to use
SlipstreamOptions::Transport transport{SlipstreamOptions::Transport::TCP};

/**
 * Add options the server is capable of handling
 * @param app Pointer to the CLI11 application to set with options
 */
void construct_cli_parser(CLI::App *app) {
	// Name and description
	app->name("Slipstream")->description("Lightspeed trade engine with vwap benchmarking.");

	// Help formatting
	auto fmt = std::make_shared<HelpFormatter>();
	fmt->column_width(15);
	app->set_help_flag("");
	app->set_help_all_flag("-h,--help", "Display this help contents");
	app->formatter(fmt);

	// Options
	app->set_version_flag("-v,--version", SLIPSTREAM_VERSION);
	app->add_option("-s,--symbol", symbol, "the instrument symbol to trade")->ignore_case()->required();
	app->add_option("-q,--max-quantity", max_quantity, "the maximum quantity of an instrument a single trade can mobilize")
		->ignore_case()
		->required();
	app->add_option("-c,--participation-cap", participation_cap, "the overall market participation cap")
		->ignore_case()
		->check(CLI::Range(0.0, 1.0))
		->required();
	app->add_option("-w,--vwap-window-ms", vwap_window_ms, "the window duration in milliseconds for the weighted average computation")
		->ignore_case()
		->required();
	app->add_option("-b,--band-bps", band_bps, "the basis point edge required for a trade to be accepted")
		->ignore_case()
		->check(CLI::Range(0.0, 10000.0))
		->required();
	app->add_option("--md-host", md_host, "the hostname to listen at for the market data client")->ignore_case()->required();
	app->add_option("--md-port", md_port_uint16, "the port to listen at for the market data client")
		->ignore_case()
		->check(CLI::Range(1025, 65535))
		->required();
	app->add_option("--oe-host", oe_host, "the hostname to listen at for the order entry client")->ignore_case()->required();
	app->add_option("--oe-port", oe_port_uint16, "the port to listen at for the order entry client")
		->ignore_case()
		->check(CLI::Range(1025, 65535))
		->required();
	app->add_option("-t,--transport", transport, "the transport protocol to use")
		->transform(CLI::CheckedTransformer(SlipstreamOptions::TransportMap, CLI::ignore_case));
}

}; // namespace

int main(int argc, char **argv) {
	// CLI setup
	CLI::App app;
	construct_cli_parser(&app);

	// Parse the provided arguments
	CLI11_PARSE(app, argc, argv);

	// Convert the input into proper formats
	// Ports need to be strings
	std::string md_port = std::format("{}", md_port_uint16);
	std::string oe_port = std::format("{}", oe_port_uint16);
	// Basis points to fixed point fraction
	uint32_t band_bps_fixed = static_cast<uint32_t>(band_bps * 100);
	// Participation cap to fixed point fraction
	uint16_t participation_cap_fixed = static_cast<uint16_t>(participation_cap * 100);

	// Construct slipstream and tell it to start up
	SlipStream slipstream_server{
		md_host, md_port, oe_host, oe_port, transport, symbol, max_quantity, participation_cap_fixed, vwap_window_ms, band_bps_fixed};

	slipstream_server.run();

	return 0;
}
