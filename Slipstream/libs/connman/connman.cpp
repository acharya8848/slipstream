#include <array>
#include <atomic>
#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <spdlog/logger.h>
#include <thread>
#include <utility>

#include "connman/connman.hpp"
#include "data/data.hpp"
#include "logger/logger.hpp"
#include "options/options.hpp"
#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/streamsocket.hpp"
#include "spsc_queue/spsc_queue.hpp"

// Logs will be written under this name
#define CONNMAN_NAME "connman"

/**
 * Forward declarations (Data)
 */
struct ClientControlBlock {
	StreamSocket				client;
	size_t						storage_space_location;
	size_t						read_bytes_counter;
	SlipStreamData::MessageType incoming_message_type;
	size_t						incoming_message_size;
	SlipStreamData::Light		light;
	bool						error;
};

/**
 * Private implementation
 */
struct ConnMan::ConnManPrivate {
	std::map<int, ClientControlBlock> raw_socket_to_control_block;
	std::vector<size_t>				  storage_locations;
	std::mutex						  storage_locations_lock;
	EPoll							  epoll{};
	std::atomic<size_t>				  connections_count{0};
	bool							  stop{false};

	// Logger
	spdlog::logger logger;

	// non-blocking data read helper
	bool read_data(const StreamSocket &streamsocket, ClientControlBlock &streamsocket_control_block, std::byte *data, size_t BytesToFill) {
		// Read remaining bytes
		int64_t read_bytes_in_turn{0};
		if((read_bytes_in_turn = streamsocket.recv((data + streamsocket_control_block.read_bytes_counter),
												   (BytesToFill - streamsocket_control_block.read_bytes_counter))) <= 0) {
			streamsocket_control_block.error = true;
			return false;
		}

		// Increment read bytes count
		streamsocket_control_block.read_bytes_counter += static_cast<size_t>(read_bytes_in_turn);

		// If we've read the full packet, return true
		if(streamsocket_control_block.read_bytes_counter >= BytesToFill) { return true; }
		return false;
	}

	ConnManPrivate() : logger{SlipStreamLogger::Logger::getInstance().new_logger(CONNMAN_NAME)} {
		// Initialize the storage locations vector
		storage_locations.reserve(SlipStreamOptions::ConnManMaxClients + 1);
		for(size_t i = 0; i < SlipStreamOptions::ConnManMaxClients; i++) { storage_locations.push_back(i); }
	}
	~ConnManPrivate() {}
};

ConnMan::ConnMan() : pImpl{std::make_unique<ConnMan::ConnManPrivate>()} {}
ConnMan::~ConnMan() {}

SPSCQueue<SlipStreamData::DataPacket, SlipStreamOptions::SPSCQueueBufferSize> *ConnMan::register_client(StreamSocket &&client) {
	int raw_client_socket = client.get_fd()();
	pImpl->logger.info("attempting to establish client connection from socket '{}';", raw_client_socket);
	if(!pImpl->epoll.track_io_edge_triggered(client.get_fd())) {
		pImpl->logger.error("incoming client connection from socket '{}' cannot be tracked via epoll;", raw_client_socket);
		return nullptr;
	}

	// Client storage offset
	pImpl->storage_locations_lock.lock();
	if(pImpl->storage_locations.empty()) {
		pImpl->logger.error(
			"connman at connection limit of '{}'; refusing new client request from socket '{}';", pImpl->connections_count.load(), raw_client_socket);
		pImpl->storage_locations_lock.unlock();
		return nullptr;
	}
	size_t storage_space_location = *pImpl->storage_locations.rbegin();
	pImpl->storage_locations.pop_back();
	pImpl->storage_locations_lock.unlock();
	pImpl->logger.info("new client storage offset '{}';", storage_space_location);

	// Register incoming client with a control block of its own
	pImpl->raw_socket_to_control_block[raw_client_socket] = ClientControlBlock{.client = std::move(client),
																			   .storage_space_location = storage_space_location,
																			   .read_bytes_counter = 0,
																			   .incoming_message_type = SlipStreamData::MessageType::None,
																			   .incoming_message_size = 0,
																			   .light = SlipStreamData::Light::Green,
																			   .error = false};

	// Track the new client with epoll
	pImpl->logger.info("connman now handling '{}' clients;", ++pImpl->connections_count);

	return &client_data[storage_space_location];
}

size_t ConnMan::get_connections_count() const { return pImpl->connections_count; }

void ConnMan::start_io_thread() {
	// Ready clients epoll storage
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

	while(!pImpl->stop) {
		// If nothing to do, wait for something
		if(pImpl->connections_count == 0) {
			// Might cause the CPU to just sit and burn if yield doesn't do anything
			std::this_thread::yield();
			continue;
		}

		// Wait for events
		int ready_count = pImpl->epoll.wait_many(1, ready_raw_fds);
		if(ready_count <= 0) {
			std::this_thread::yield();
			continue;
		}

		// Loop over ready clients
		for(size_t ready_index = 0; ready_index < static_cast<size_t>(ready_count); ready_index++) {
			// Find the corresponding socket control block
			auto socket_control_block_itr = pImpl->raw_socket_to_control_block.find(ready_raw_fds.at(ready_index)());
			if(socket_control_block_itr == pImpl->raw_socket_to_control_block.end()) { continue; }

			auto &socket_control_block = socket_control_block_itr->second;
			auto &streamsocket = socket_control_block_itr->second.client;

			// Data storage for this client
			auto &client_header = client_message_headers.at(socket_control_block.storage_space_location);
			auto &client_storage = client_data.at(socket_control_block.storage_space_location);

			// Read
			if(socket_control_block.light == SlipStreamData::Light::Green) {
				// Header
				if(pImpl->read_data(
					   streamsocket, socket_control_block, reinterpret_cast<std::byte *>(&client_header), SlipStreamData::FrameHeaderSize)) {
					socket_control_block.read_bytes_counter = 0;
					socket_control_block.light = SlipStreamData::Light::Red;
				} else if(socket_control_block.error) {
					// There was an error when reading the client, so we disconnect
					size_t storage_space_location = socket_control_block.storage_space_location;
					pImpl->epoll.untrack_io_edge_triggered(streamsocket.get_fd());
					pImpl->storage_locations_lock.lock();
					pImpl->raw_socket_to_control_block.erase(socket_control_block_itr);
					pImpl->storage_locations.push_back(storage_space_location);
					pImpl->storage_locations_lock.unlock();
				}
			} else if(socket_control_block.light == SlipStreamData::Light::Red) {
				// Message
				if(pImpl->read_data(streamsocket, socket_control_block, client_storage.raw_write_location(), client_header.body_len)) {
					socket_control_block.read_bytes_counter = 0;
					socket_control_block.light = SlipStreamData::Light::Green;
					client_storage.data_type = static_cast<uint8_t>(client_header.msg_type);
					client_storage.push_write_forward();
				} else if(socket_control_block.error) {
					// There was an error when reading the client, so we disconnect
					size_t storage_space_location = socket_control_block.storage_space_location;
					pImpl->epoll.untrack_io_edge_triggered(streamsocket.get_fd());
					pImpl->storage_locations_lock.lock();
					pImpl->raw_socket_to_control_block.erase(socket_control_block_itr);
					pImpl->storage_locations.push_back(storage_space_location);
					pImpl->storage_locations_lock.unlock();
				}
			}

			// Write
		}
	}
}

void ConnMan::stop_io_thread() { pImpl->stop = true; }
