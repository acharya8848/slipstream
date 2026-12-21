#pragma once

#include <map>
#include <string>

namespace SlipStreamOptions {
/**
 * Enumerated type for transport protocols
 */
enum class Transport { TCP, UDP };

/**
 * Map from raw string to transport protocol
 */
inline std::map<std::string, Transport> TransportMap{{"tcp", Transport::TCP}, {"udp", Transport::UDP}};

/**
 * Buffer size for SPSC queues used in the server
 */
inline const size_t SPSCQueueBufferSize = 128;

/**
 * Tototal number of parallel connections connman should manage
 */
inline const size_t ConnManMaxClients = 10;

}; // namespace SlipStreamOptions
