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
	streamsocket_control_block.read_bytes_counter += static_cast<size_t>(sent_bytes_in_turn);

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
	using DataQueueArray = std::array<ClientReadWriteStorage::FastQueue, SlipStreamOptions::ConnManMaxClients>;

	// Private fields
	std::map<int, ClientControlBlock> raw_socket_to_control_block;
	std::vector<size_t>				  storage_locations;
	std::mutex						  storage_locations_lock;
	EPoll							  epoll{};
	std::atomic<size_t>				  connections_count{0};
	std::atomic<bool>				  is_running{false};
	bool							  stop{false};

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
	void disconnect(std::map<int, ClientControlBlock>::iterator &socket_control_block_itr) {
		// Copy the storage location from the control block
		size_t storage_space_location = socket_control_block_itr->second.storage_space_location;

		epoll.untrack_io_edge_triggered(socket_control_block_itr->second.client.get_fd()); // Ask epoll to not watch the fd anymore
		std::lock_guard<std::mutex> storage_locations_guard(storage_locations_lock);
		raw_socket_to_control_block.erase(socket_control_block_itr); // Erase control block
		storage_locations.push_back(storage_space_location);		 // Mark the current storage location as available
	}

	/**
	 * IO processing helper
	 * @param ready_raw_fds array containing the fds to loop over
	 * @param ready_count count of ready file descriptors (0 to ready_count will be looped over)
	 */
	void process_io(std::array<FileDescriptor, SlipStreamOptions::ConnManMaxClients> &ready_raw_fds, int &ready_count) {
		// Loop over ready clients
		for(size_t ready_index = 0; ready_index < static_cast<size_t>(ready_count); ready_index++) {
			// Find the corresponding socket control block
			auto socket_control_block_itr = raw_socket_to_control_block.find(ready_raw_fds[ready_index]());
			if(socket_control_block_itr == raw_socket_to_control_block.end()) { continue; }
			ClientControlBlock &socket_control_block = socket_control_block_itr->second;

			// Compute data storage location for this client
			auto client_read_header = &((*_client_read_headers)[socket_control_block.storage_space_location]);
			auto client_read_storage = &((*_client_read_data)[socket_control_block.storage_space_location]);
			auto client_write_header = &((*_client_write_headers)[socket_control_block.storage_space_location]);
			auto client_write_storage = &((*_client_write_data)[socket_control_block.storage_space_location]);

			// Read
			if(socket_control_block.read_light == SlipStreamData::Light::Green) {
				// Header
				if(read_client_data(socket_control_block, reinterpret_cast<std::byte *>(client_read_header), SlipStreamData::FrameHeaderSize)) {
					socket_control_block.read_bytes_counter = 0;				  // Read counter reset
					socket_control_block.read_light = SlipStreamData::Light::Red; // Flip to reading data
				} else if(socket_control_block.error) {
					// There was an error when writing to the client, so we clean up
					disconnect(socket_control_block_itr);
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
					disconnect(socket_control_block_itr);
					continue;
				}
			}

			// Write (if there's data waiting for that)
			if(!client_write_storage->read_ready()) { continue; }
			if(!socket_control_block.header_created) {
				client_write_header->msg_type = client_write_storage->peek_read().data_type;
				switch(client_write_header->msg_type) {
					case SlipStreamData::MessageType::Trade: client_write_header->body_len = static_cast<uint16_t>(SlipStreamData::TradeSize); break;
					case SlipStreamData::MessageType::ExecReport:
						client_write_header->body_len = static_cast<uint16_t>(SlipStreamData::ExecReportSize);
						break;
					case SlipStreamData::MessageType::HeartBeat:
						client_write_header->body_len = static_cast<uint16_t>(SlipStreamData::HeartBeatSize);
						break;
					case SlipStreamData::MessageType::SessionControl:
						client_write_header->body_len = static_cast<uint16_t>(SlipStreamData::SessionControlSize);
						break;
					case SlipStreamData::MessageType::Quote: client_write_header->body_len = static_cast<uint16_t>(SlipStreamData::QuoteSize); break;
					case SlipStreamData::MessageType::None: client_write_header->body_len = 0; break;
				}
				client_write_header->version = 1;
				socket_control_block.header_created = !socket_control_block.header_created;
				socket_control_block.write_light = SlipStreamData::Light::Green;
			}
			if(socket_control_block.read_light == SlipStreamData::Light::Green) {
				// Header
				if(write_client_data(socket_control_block, reinterpret_cast<std::byte *>(client_write_header), sizeof(SlipStreamData::FrameHeader))) {
					socket_control_block.write_bytes_counter = 0;
					socket_control_block.write_light = SlipStreamData::Light::Red;
				} else if(socket_control_block.error) {
					// There was an error when writing to the client, so we clean up
					disconnect(socket_control_block_itr);
					continue;
				}
			} else if(socket_control_block.write_light == SlipStreamData::Light::Red) {
				// Message
				if(write_client_data(socket_control_block, client_write_storage->raw_read_location(), client_write_header->body_len)) {
					socket_control_block.read_bytes_counter = 0;
					socket_control_block.read_light = SlipStreamData::Light::Green;
					client_read_storage->push_write_forward();
					socket_control_block.header_created = !socket_control_block.header_created;
				} else if(socket_control_block.error) {
					// There was an error when writing to the client, so we clean up
					disconnect(socket_control_block_itr);
					continue;
				}
			}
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
		storage_locations.reserve(SlipStreamOptions::ConnManMaxClients + 1);
		for(size_t i = 0; i < SlipStreamOptions::ConnManMaxClients; i++) { storage_locations.push_back(i); }
	}

	// Destructor
	~ConnManPrivate() {}
};

ConnMan::ConnMan() :
	pImpl{std::make_unique<ConnMan::ConnManPrivate>(&client_read_headers, &client_read_data, &client_write_headers, &client_write_data)} {}
ConnMan::~ConnMan() {}

ClientReadWriteStorage ConnMan::register_client(StreamSocket &&client) {
	// Reserve some space
	ClientReadWriteStorage storage{.read_storage = nullptr, .write_storage = nullptr};

	int raw_client_socket = client.get_fd()();
	pImpl->logger.info("attempting to establish client connection from socket '{}';", raw_client_socket);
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
	pImpl->logger.info("new client storage offset '{}';", storage_space_location);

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
	pImpl->logger.info("connman now handling '{}' clients;", ++pImpl->connections_count);

	// Storage setup and return
	storage.read_storage = &client_read_data[storage_space_location];
	storage.write_storage = &client_write_data[storage_space_location];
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

		// Wait for events
		int ready_count = pImpl->epoll.wait_many(1, ready_raw_fds);
		if(ready_count <= 0) {
			std::this_thread::yield();
			continue;
		}

		// Process ready events
		pImpl->process_io(ready_raw_fds, ready_count);
	}

	// Ensure we don't close any active descriptors
	for(auto &fd : ready_raw_fds) { fd(-1); }

	// We are no longer running
	pImpl->is_running = false;
}

void ConnMan::stop_io_thread() { pImpl->stop = true; }
