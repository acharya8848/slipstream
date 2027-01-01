#include "fmt/format.h"

#include "options/options.hpp"

fmt::format_context::iterator fmt::formatter<SlipStreamOptions::Transport>::format(const SlipStreamOptions::Transport &transport,
																				   format_context					  &ctx) const {
	string_view name{"TCP"};
	switch(transport) {
		case SlipStreamOptions::Transport::UDP: name = "UDP"; break;
		default: break;
	}
	return formatter<string_view>::format(name, ctx);
}
