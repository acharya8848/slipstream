#pragma once

#include <map>
#include <string>

namespace SlipstreamOptions {
/**
 * Enumerated type for transport protocols
 */
enum class Transport { TCP, UDP };

/**
 * Map from raw string to transport protocol
 */
inline std::map<std::string, Transport> TransportMap{{"tcp", Transport::TCP}, {"udp", Transport::UDP}};

}; // namespace SlipstreamOptions
