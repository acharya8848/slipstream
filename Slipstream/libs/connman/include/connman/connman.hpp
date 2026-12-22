#pragma once

#include <array>
#include <memory>

#include "data/data.hpp"
#include "options/options.hpp"
#include "os/streamsocket.hpp"
#include "spsc_queue/spsc_queue.hpp"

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
	SPSCQueue<SlipStreamData::DataPacket, SlipStreamOptions::SPSCQueueBufferSize> *register_client(StreamSocket &&);

	/**
	 * Start the IO work
	 */
	void start_io_thread();

	/**
	 * Signal the IO thread to stop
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
	std::array<SPSCQueue<SlipStreamData::DataPacket, SlipStreamOptions::SPSCQueueBufferSize>, SlipStreamOptions::ConnManMaxClients> client_read_data;
	std::array<SlipStreamData::FrameHeader, SlipStreamOptions::ConnManMaxClients> client_read_headers;
	std::array<SPSCQueue<SlipStreamData::DataPacket, SlipStreamOptions::SPSCQueueBufferSize>, SlipStreamOptions::ConnManMaxClients> client_write_data;
	std::array<SlipStreamData::FrameHeader, SlipStreamOptions::ConnManMaxClients> client_write_headers;

  private:
	// Hide private implementation details
	struct ConnManPrivate;
	std::unique_ptr<ConnMan::ConnManPrivate> pImpl;
};
