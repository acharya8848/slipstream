#pragma once

#include <array>
#include <functional>
#include <memory>

#include "data/data.hpp"
#include "options/options.hpp"
#include "os/streamsocket.hpp"
#include "spsc_queue/spsc_queue.hpp"

/**
 * Simple type that encapsulates the storage poitners for a client
 */
struct ClientInteractionBlock {
	// SPSC Queue type alias
	using FastQueue = SPSCQueue<SlipStreamData::DataPacketWithType, SlipStreamOptions::SPSCQueueBufferSize>;

	/**
	 * Pointer to the read queue
	 */
	FastQueue *read_storage;

	/**
	 * Pointer to the write queue
	 */
	FastQueue *write_storage;

	/**
	 * Check if the client connection is still active
	 * @returns True if the client is still connected, false otherwise
	 */
	std::function<bool()> is_active;
};

/**
 * Single threaded asynchronous connections manager
 */
class ConnMan {
  public:
	/**
	 * Retrieve the singleton instance
	 */
	static ConnMan &getInstance() {
		static ConnMan obj;
		return obj;
	}

  public:
	/**
	 * Register handler for a new client
	 */
	ClientInteractionBlock register_client(StreamSocket &&);

	/**
	 * Check if the IO thread is running
	 */
	bool is_io_thread_running() const;

	/**
	 * Start the IO work
	 */
	void start_io();

	/**
	 * Signal the IO thread to stop (at most 1.5 ms acknowledgment time)
	 */
	void stop_io_thread();

	/**
	 * Total number of connections being handled by connman
	 */
	size_t get_connections_count() const;

  public:
	/**
	 * Default destructor
	 */
	~ConnMan();

  private:
	/**
	 * Private default constructor
	 */
	ConnMan();

	/**
	 * Transparent storage for clients
	 */
	std::array<ClientInteractionBlock::FastQueue, SlipStreamOptions::ConnManMaxClients> client_read_data;
	std::array<SlipStreamData::FrameHeader, SlipStreamOptions::ConnManMaxClients>		client_read_headers;
	std::array<ClientInteractionBlock::FastQueue, SlipStreamOptions::ConnManMaxClients> client_write_data;
	std::array<SlipStreamData::FrameHeader, SlipStreamOptions::ConnManMaxClients>		client_write_headers;

  private:
	// Hide private implementation details
	struct ConnManPrivate;
	std::unique_ptr<ConnMan::ConnManPrivate> pImpl;
};
