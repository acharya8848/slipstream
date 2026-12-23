#pragma once

#include <array>
#include <memory>

#include "data/data.hpp"
#include "options/options.hpp"
#include "os/streamsocket.hpp"
#include "spsc_queue/spsc_queue.hpp"

/**
 * Simple type that encapsulates the storage poitners for a client
 */
struct ClientReadWriteStorage {
	// SPSC Queue type alias
	using FastQueue = SPSCQueue<SlipStreamData::DataPacket, SlipStreamOptions::SPSCQueueBufferSize>;

	// // Copy semantics
	// ClientReadWriteStorage(const ClientReadWriteStorage &other) {
	// 	this->read_storage = other.read_storage;
	// 	this->write_storage = other.write_storage;
	// }
	// ClientReadWriteStorage &operator=(const ClientReadWriteStorage &other) {
	// 	this->read_storage = other.read_storage;
	// 	this->write_storage = other.write_storage;
	// 	return *this;
	// }

	/**
	 * Pointer to the read queue
	 */
	FastQueue *read_storage;

	/**
	 * Pointer to the write queue
	 */
	FastQueue *write_storage;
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
	ClientReadWriteStorage register_client(StreamSocket &&);

	/**
	 * Check if the IO thread is running
	 */
	bool is_io_thread_running() const;

	/**
	 * Start the IO work
	 */
	void spin_io();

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
	std::array<ClientReadWriteStorage::FastQueue, SlipStreamOptions::ConnManMaxClients> client_read_data;
	std::array<SlipStreamData::FrameHeader, SlipStreamOptions::ConnManMaxClients>		client_read_headers;
	std::array<ClientReadWriteStorage::FastQueue, SlipStreamOptions::ConnManMaxClients> client_write_data;
	std::array<SlipStreamData::FrameHeader, SlipStreamOptions::ConnManMaxClients>		client_write_headers;

  private:
	// Hide private implementation details
	struct ConnManPrivate;
	std::unique_ptr<ConnMan::ConnManPrivate> pImpl;
};
