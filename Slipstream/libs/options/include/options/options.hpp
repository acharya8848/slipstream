#pragma once

#include <cstdint>
#include <map>
#include <string>

#include "fmt/core.h"

namespace SlipStreamOptions {
/**
 * Enumerated type for transport protocols
 */
enum class Transport : uint8_t { TCP, UDP };

/**
 * Map from raw string to transport protocol
 */
inline const std::map<std::string, Transport> TransportMap{{"tcp", Transport::TCP}, {"udp", Transport::UDP}};

/**
 * Buffer size for SPSC queues used in the server
 */
inline const size_t SPSCQueueBufferSize = 128;

/**
 * Tototal number of parallel connections connman should manage
 */
inline const size_t ConnManMaxClients = 10;

}; // namespace SlipStreamOptions

/**
 * Formatter declaration for Transport
 */
template <>
struct fmt::formatter<SlipStreamOptions::Transport> : formatter<string_view> {
	format_context::iterator format(const SlipStreamOptions::Transport &, format_context &) const;
};
