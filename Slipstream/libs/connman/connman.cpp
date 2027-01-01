#include <array>
#include <atomic>
#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

#include "spdlog/logger.h"

#include "connman/connman.hpp"
#include "data/data.hpp"
#include "logger/logger.hpp"
#include "options/options.hpp"
#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/streamsocket.hpp"

// Logs will be written under this name
#define CONNMAN_NAME "connman"

/**
 * Client connection control block
 */
struct ClientControlBlock {
	// IO controls
	StreamSocket client;
	size_t		 storage_space_location;
	bool		 error;
	// Input controls
	size_t						read_bytes_counter;
	SlipStreamData::MessageType incoming_message_type;
	size_t						incoming_message_size;
	SlipStreamData::Light		read_light;
	// Output controls
	size_t						write_bytes_counter;
	SlipStreamData::MessageType outgoing_message_type;
	size_t						outgoing_message_size;
	SlipStreamData::Light		write_light;
	bool						header_created;
};

// Anonymous namespace for independent utilities
namespace {
/**
 * non-blocking data read helper
 * @param streamsocket_control_block reference to the control block associated with the client
 * @param data the raw byte buffer
 * @param BytesToFill total number of bytes until the buffer is dealt with
 * @returns true once the number of bytes are satisfied, flase otherwise (can set error flag in control block)
 */
bool read_client_data(ClientControlBlock &streamsocket_control_block, std::byte *data, size_t BytesToFill) {
	// Read remaining bytes
	int64_t read_bytes_in_turn{0};
	if((read_bytes_in_turn = streamsocket_control_block.client.recv((data + streamsocket_control_block.read_bytes_counter),
																	(BytesToFill - streamsocket_control_block.read_bytes_counter))) < 0) {
		streamsocket_control_block.error = true;
		return false;
	} else if(read_bytes_in_turn == 0) {
		return (streamsocket_control_block.read_bytes_counter >= BytesToFill ? true : false);
	}

	// Increment read bytes count
	streamsocket_control_block.read_bytes_counter += static_cast<size_t>(read_bytes_in_turn);

	// If we've read the full packet, return true
	return (streamsocket_control_block.read_bytes_counter >= BytesToFill ? true : false);
}

/**
 * non-blocking data write helper
 * @param streamsocket_control_block reference to the control block associated with the client
 * @param data the raw byte buffer
 * @param BytesToFill total number of bytes until the buffer is dealt with
 * @returns true once the number of bytes are satisfied, flase otherwise (can set error flag in control block)
 */
bool write_client_data(ClientControlBlock &streamsocket_control_block, const std::byte *data, size_t BytesToFill) {
	int64_t sent_bytes_in_turn{0};
	if((sent_bytes_in_turn = streamsocket_control_block.client.send((data + streamsocket_control_block.write_bytes_counter),
																	(BytesToFill - streamsocket_control_block.write_bytes_counter))) < 0) {
		streamsocket_control_block.error = true;
		return false;
	} else if(sent_bytes_in_turn == 0) {
		return (streamsocket_control_block.write_bytes_counter >= BytesToFill ? true : false);
	}

	// Increment written bytes count
	streamsocket_control_block.write_bytes_counter += static_cast<size_t>(sent_bytes_in_turn);

	// If we've written the full packet, return true
	return (streamsocket_control_block.write_bytes_counter >= BytesToFill ? true : false);
}
}; // namespace

/**
 * Private implementation
 */
struct ConnMan::ConnManPrivate {
	// Type aliases
	using FrameHeaderArray = std::array<SlipStreamData::FrameHeader, SlipStreamOptions::ConnManMaxClients>;
	using DataQueueArray = std::array<ClientInteractionBlock::FastQueue, SlipStreamOptions::ConnManMaxClients>;
	using ControlBlockMap = std::map<int, ClientControlBlock>;

	// Private fields
	ControlBlockMap		raw_socket_to_control_block;
	std::vector<size_t> storage_locations;
	std::mutex			storage_locations_lock;
	EPoll				epoll{};
	std::atomic<size_t> connections_count{0};
	std::atomic<bool>	is_running{false};
	bool				stop{false};

	// A collection of connections to drop
	std::vector<int> connections_to_drop;

	// Clients storage pointers
	FrameHeaderArray *_client_read_headers;
	DataQueueArray	 *_client_read_data;
	FrameHeaderArray *_client_write_headers;
	DataQueueArray	 *_client_write_data;

	// Logger
	spdlog::logger logger;

	/**
	 * Client disconnect helper
	 * @param socket_control_block_itr the iterator into the location within the control block map (will be invalidated)
	 */
	void disconnect(ControlBlockMap::iterator &&socket_control_block_itr) {
		// Copy the storage location from the control block
		size_t storage_space_location = socket_control_block_itr->second.storage_space_location;

		epoll.untrack_io_edge_triggered(socket_control_block_itr->second.client.get_fd()); // Ask epoll to not watch the fd anymore
		std::lock_guard<std::mutex> storage_locations_guard(storage_locations_lock);
		connections_count--;
		raw_socket_to_control_block.erase(socket_control_block_itr); // Erase control block
		storage_locations.push_back(storage_space_location);		 // Mark the current storage location as available
	}

	/**
	 * Client storage location computation helpers
	 */
	inline SlipStreamData::FrameHeader *get_client_read_header(size_t &storage_space_offset) {
		return &((*_client_read_headers)[storage_space_offset]);
	}
	inline ClientInteractionBlock::FastQueue *get_client_read_storage(size_t &storage_space_offset) {
		return &((*_client_read_data)[storage_space_offset]);
	}
	inline SlipStreamData::FrameHeader *get_client_write_header(size_t &storage_space_offset) {
		return &((*_client_write_headers)[storage_space_offset]);
	}
	inline ClientInteractionBlock::FastQueue *get_client_write_storage(size_t &storage_space_offset) {
		return &((*_client_write_data)[storage_space_offset]);
	}

	/**
	 * Read IO processing helper
	 * @param ready_raw_fds array containing the fds to loop over
	 * @param ready_count count of ready file descriptors (0 to ready_count will be looped over)
	 */
	void process_read_io(std::array<FileDescriptor, SlipStreamOptions::ConnManMaxClients> &ready_raw_fds, int &ready_count) {
		// Loop over ready clients
		for(size_t ready_index = 0; ready_index < static_cast<size_t>(ready_count); ready_index++) {
			// Find the corresponding socket control block
			auto socket_control_block_itr = raw_socket_to_control_block.find(ready_raw_fds[ready_index]());
			if(socket_control_block_itr == raw_socket_to_control_block.end()) { continue; }
			ClientControlBlock &socket_control_block = socket_control_block_itr->second;

			// Compute data storage location for this client
			auto client_read_header = get_client_read_header(socket_control_block.storage_space_location);
			auto client_read_storage = get_client_read_storage(socket_control_block.storage_space_location);

			// Read
			if(socket_control_block.read_light == SlipStreamData::Light::Green) {
				// Header
				if(read_client_data(socket_control_block, reinterpret_cast<std::byte *>(client_read_header), sizeof(SlipStreamData::FrameHeader))) {
					socket_control_block.read_bytes_counter = 0;				  // Read counter reset
					socket_control_block.read_light = SlipStreamData::Light::Red; // Flip to reading data
				} else if(socket_control_block.error) {
					// There was an error when writing to the client, so we clean up
#ifdef DEBUG
					logger.error("error reading header from socket '{}';", socket_control_block.client.get_fd()());
#endif
					disconnect(std::move(socket_control_block_itr));
					continue;
				}
			} else if(socket_control_block.read_light == SlipStreamData::Light::Red) {
				// Message
				if(read_client_data(socket_control_block, client_read_storage->raw_write_location(), client_read_header->body_len)) {
					socket_control_block.read_bytes_counter = 0;					// Read counter reset
					socket_control_block.read_light = SlipStreamData::Light::Green; // Flip to reading header
					client_read_storage->peek_write().data_type = client_read_header->msg_type;
					client_read_storage->push_write_forward();
				} else if(socket_control_block.error) {
					// There was an error when writing to the client, so we clean up
#ifdef DEBUG
					logger.error("error reading data from socket '{}';", socket_control_block.client.get_fd()());
#endif
					disconnect(std::move(socket_control_block_itr));
					continue;
				}
			}
		}
	}

	/**
	 * Write IO processing helper
	 */
	void process_write_io() {
		// Clear drop tracking vector
		connections_to_drop.clear();

		// Loop over all tracked sockets writing to ones where we have the data
		for(size_t i = 0; i < connections_count; i++) {
			// Current client
			auto socket_control_block_itr = raw_socket_to_control_block.begin();
			for(size_t j = 0; j < i; j++) { socket_control_block_itr++; }
			ClientControlBlock &socket_control_block = socket_control_block_itr->second;

			// Compute data storage location for this client
			auto client_write_header = get_client_write_header(socket_control_block.storage_space_location);
			auto client_write_storage = get_client_write_storage(socket_control_block.storage_space_location);

			// Write (if there's data waiting for that)
			if(!client_write_storage->read_ready()) { continue; }
			if(!socket_control_block.header_created) {
				client_write_header->msg_type = client_write_storage->peek_read().data_type;
				switch(client_write_header->msg_type) {
					case SlipStreamData::MessageType::Trade: client_write_header->body_len = sizeof(SlipStreamData::Trade); break;
					case SlipStreamData::MessageType::ExecReport: client_write_header->body_len = sizeof(SlipStreamData::ExecReport); break;
					case SlipStreamData::MessageType::HeartBeat: client_write_header->body_len = sizeof(SlipStreamData::HeartBeat); break;
					case SlipStreamData::MessageType::SessionControl: client_write_header->body_len = sizeof(SlipStreamData::SessionControl); break;
					case SlipStreamData::MessageType::Quote: client_write_header->body_len = sizeof(SlipStreamData::Quote); break;
					default: client_write_header->body_len = 0; break;
				}
				client_write_header->version = 1;
				socket_control_block.header_created = true;
				socket_control_block.write_light = SlipStreamData::Light::Green;
			}
			if(socket_control_block.write_light == SlipStreamData::Light::Green) {
				// Header
				if(write_client_data(
					   socket_control_block, reinterpret_cast<const std::byte *>(client_write_header), sizeof(SlipStreamData::FrameHeader))) {
					socket_control_block.write_bytes_counter = 0;
					socket_control_block.write_light = SlipStreamData::Light::Red;
				} else if(socket_control_block.error) {
					// There was an error when writing to the client, so we clean up
					logger.error("error writing header to socket '{}';", socket_control_block.client.get_fd()());
					connections_to_drop.push_back(socket_control_block_itr->first);
					continue;
				}
			} else if(socket_control_block.write_light == SlipStreamData::Light::Red) {
				// Message
				// Line 220 assumes the union is the first memeber of the SlipStreamData::DataPacketWithType
				if(write_client_data(socket_control_block, client_write_storage->raw_read_location(), client_write_header->body_len)) {
					socket_control_block.write_bytes_counter = 0;
					socket_control_block.write_light = SlipStreamData::Light::Green;
					client_write_storage->push_read_forward();
					socket_control_block.header_created = false;
				} else if(socket_control_block.error) {
					// There was an error when writing to the client, so we clean up
					logger.error("error writing data to socket '{}';", socket_control_block.client.get_fd()());
					connections_to_drop.push_back(socket_control_block_itr->first);
					continue;
				}
			}
		}

		// Drop errored out connections
		if(connections_to_drop.size() == 0) { return; }
		for(auto &socket_to_drop : connections_to_drop) {
			auto socket_control_block_itr = raw_socket_to_control_block.find(socket_to_drop);
			if(socket_control_block_itr == raw_socket_to_control_block.end()) { continue; }

			disconnect(std::move(socket_control_block_itr));
		}
	}

	// Constructor
	ConnManPrivate(FrameHeaderArray *client_read_headers,
				   DataQueueArray	*client_read_data,
				   FrameHeaderArray *client_write_headers,
				   DataQueueArray	*client_write_data) :
		_client_read_headers{client_read_headers},
		_client_read_data{client_read_data},
		_client_write_headers{client_write_headers},
		_client_write_data{client_write_data},
		logger{SlipStreamLogger::Logger::getInstance().new_logger(CONNMAN_NAME)} {

		// Initialize the storage locations vector
		connections_to_drop.reserve(SlipStreamOptions::ConnManMaxClients + 1);
		storage_locations.reserve(SlipStreamOptions::ConnManMaxClients + 1);
		for(size_t i = 0; i < SlipStreamOptions::ConnManMaxClients; i++) { storage_locations.push_back(i); }
	}

	// Destructor
	~ConnManPrivate() {}
};

ConnMan::ConnMan() :
	pImpl{std::make_unique<ConnMan::ConnManPrivate>(&client_read_headers, &client_read_data, &client_write_headers, &client_write_data)} {}
ConnMan::~ConnMan() {}

ClientInteractionBlock ConnMan::register_client(StreamSocket &&client) {
	// Reserve some space
	ClientInteractionBlock storage{.read_storage = nullptr, .write_storage = nullptr, .is_active = []() { return false; }};

	int raw_client_socket = client.get_fd()();
	if(!pImpl->epoll.track_io_edge_triggered(client.get_fd())) {
		pImpl->logger.error("incoming client connection from socket '{}' cannot be tracked via epoll;", raw_client_socket);
		return storage;
	}

	// Client storage offset
	if(pImpl->storage_locations.empty()) {
		pImpl->logger.error(
			"connman at connection limit of '{}'; refusing new client request from socket '{}';", pImpl->connections_count.load(), raw_client_socket);
		return storage;
	}
	pImpl->storage_locations_lock.lock();
	size_t storage_space_location = *pImpl->storage_locations.rbegin();
	pImpl->storage_locations.pop_back();
	pImpl->storage_locations_lock.unlock();

	// Register incoming client with a control block of its own
	pImpl->raw_socket_to_control_block[raw_client_socket] = ClientControlBlock{.client = std::move(client),
																			   .storage_space_location = storage_space_location,
																			   .error = false,
																			   .read_bytes_counter = 0,
																			   .incoming_message_type = SlipStreamData::MessageType::None,
																			   .incoming_message_size = 0,
																			   .read_light = SlipStreamData::Light::Green,
																			   .write_bytes_counter = 0,
																			   .outgoing_message_type = SlipStreamData::MessageType::None,
																			   .outgoing_message_size = 0,
																			   .write_light = SlipStreamData::Light::Green,
																			   .header_created = false};

	// Track the new client with epoll
#ifdef DEBUG
	pImpl->logger.info("connman now handling '{}' clients;", ++pImpl->connections_count);
#endif

	// Storage setup
	storage.read_storage = &client_read_data[storage_space_location];
	storage.write_storage = &client_write_data[storage_space_location];
	storage.is_active = [this, raw_client_socket]() -> bool {
		auto raw_socket_control_block_itr = this->pImpl->raw_socket_to_control_block.find(raw_client_socket);
		if(raw_socket_control_block_itr == this->pImpl->raw_socket_to_control_block.end()) { return false; }

		return !raw_socket_control_block_itr->second.error;
	};

	// Reset storage set
	storage.read_storage->reset();
	storage.write_storage->reset();

	return storage;
}

size_t ConnMan::get_connections_count() const { return pImpl->connections_count; }

bool ConnMan::is_io_thread_running() const { return pImpl->is_running; }

void ConnMan::start_io() {
	// Make the call thread safe
	if(pImpl->is_running.exchange(true, std::memory_order::acq_rel)) {
		// Thread already active in another thread, bail out
		return;
	}

#ifdef DEBUG
	std::ostringstream thread_id;
	thread_id << std::this_thread::get_id();
	this->pImpl->logger.info("IO thread started in thread id '{}';", thread_id.str());
#endif

	// Storage backing epoll (all start with invalid descriptors)
	std::array<FileDescriptor, SlipStreamOptions::ConnManMaxClients> ready_raw_fds{{FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1},
																					FileDescriptor{-1}}};

	// Work loop
	while(!pImpl->stop) {
		// If nothing to do, wait for something
		if(pImpl->connections_count == 0) {
			// Might cause the CPU to just sit and burn if yield doesn't do anything on the platform
			std::this_thread::yield();
			continue;
		}

		// Wait for and process read events
		int read_ready_count = pImpl->epoll.wait_many(1, ready_raw_fds);
		if(read_ready_count > 0) { pImpl->process_read_io(ready_raw_fds, read_ready_count); }

		// Writes
		pImpl->process_write_io();
	}

	// Ensure we don't close any active descriptors
	for(auto &fd : ready_raw_fds) { fd(-1); }

	// Acknowledge the stop
	pImpl->is_running = false;
	pImpl->stop = false;
}

void ConnMan::stop_io_thread() { pImpl->stop = true; }
