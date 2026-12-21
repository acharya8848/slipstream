#include <array>
#include <atomic>
#include <cstddef>
#include <map>
#include <memory>
#include <thread>
#include <utility>

#include "connman/connman.hpp"
#include "data/data.hpp"
#include "options/options.hpp"
#include "os/filedescriptor.hpp"
#include "os/streamsocket.hpp"
#include "spsc_queue/spsc_queue.hpp"

/**
 * Forward declarations (Data)
 */
struct StreamSocketControlBlock {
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
	std::map<StreamSocket, StreamSocketControlBlock> socket_to_storage_space_map;
	std::atomic<size_t>								 connections_count{0};

	bool read_data(const StreamSocket &streamsocket, StreamSocketControlBlock &streamsocket_control_block, std::byte *data, size_t BytesToFill) {
		int64_t read_bytes_in_turn{0};
		if((read_bytes_in_turn = streamsocket.recv(data, streamsocket_control_block.read_bytes_counter)) != -1) {
			streamsocket_control_block.error = true;
			return false;
		}

		streamsocket_control_block.read_bytes_counter += static_cast<size_t>(read_bytes_in_turn);

		if(streamsocket_control_block.read_bytes_counter >= BytesToFill) { return true; }
		return false;
	}

	ConnManPrivate() {}
	~ConnManPrivate() {}
};

ConnMan::ConnMan() : pImpl{std::make_unique<ConnMan::ConnManPrivate>()} {}
ConnMan::~ConnMan() {}

SPSCQueue<SlipStreamData::DataPacket, SlipStreamOptions::SPSCQueueBufferSize> *ConnMan::register_client(StreamSocket &&client) {
	size_t new_connection_count = (++pImpl->connections_count);
	pImpl->socket_to_storage_space_map[client] = StreamSocketControlBlock{.storage_space_location = (new_connection_count - 1),
																		  .read_bytes_counter = 0,
																		  .incoming_message_type = SlipStreamData::MessageType::None,
																		  .incoming_message_size = 0,
																		  .light = SlipStreamData::Light::Green,
																		  .error = false};

	return &client_data[new_connection_count - 1];
}

size_t ConnMan::get_connections_count() const { return pImpl->connections_count; }

void ConnMan::work() {
	// Storage
	std::array<FileDescriptor, SlipStreamOptions::ConnManMaxClients> ready_sockets{{{-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}}};

	// If nothing to do, wait for something
	while(true) {
		if(pImpl->connections_count == 0) {
			std::this_thread::yield();
			continue;
		}

		// The very first socket for reference
		auto &first_streamsocket = pImpl->socket_to_storage_space_map.begin()->first;

		// Wait for events
		int ready_count = first_streamsocket.get_epoll().wait_many(1, ready_sockets);
		if(ready_count == 0) {
			std::this_thread::yield();
			continue;
		}

		// Loop over
		for(auto &socket_dataptr_pair : pImpl->socket_to_storage_space_map) {
			auto &streamsocket = socket_dataptr_pair.first;
			auto &socket_control_block = socket_dataptr_pair.second;

			// Data storage for this client
			auto &client_header = client_message_headers.at(socket_control_block.storage_space_location);
			auto &client_storage = client_data.at(socket_control_block.storage_space_location);

			first_streamsocket.link(streamsocket);

			if(socket_control_block.light == SlipStreamData::Light::Green) {
				// Header
				if(pImpl->read_data(
					   streamsocket, socket_control_block, reinterpret_cast<std::byte *>(&client_header), SlipStreamData::FrameHeaderSize)) {
					socket_control_block.read_bytes_counter = 0;
					socket_control_block.light = SlipStreamData::Light::Red;
				}
			} else if(socket_control_block.light == SlipStreamData::Light::Red) {
				// Message
				if(pImpl->read_data(streamsocket, socket_control_block, client_storage.raw_write_location(), client_header.body_len)) {
					socket_control_block.read_bytes_counter = 0;
					socket_control_block.light = SlipStreamData::Light::Green;
					client_storage.data_type = static_cast<uint8_t>(client_header.msg_type);
					client_storage.push_write_forward();
				}
			}
		}
	}
}
