#pragma once

#include <cstdint>
#include <memory>

class ClientSocket {
  public:
	/**
	 * Default constructor
	 * @param char* The string address of the server
	 * @param char* The port to connect to on the server
	 */
	ClientSocket(const char *, const char *);

	/**
	 * Default destructor
	 */
	~ClientSocket();

	/**
	 * Read raw bytes from the socket to the given buffer
	 * @param void* The buffer pointer to use as byte array
	 * @param max_bytes_to_read The max number of bytes to be read
	 * @returns Number of bytes that were read
	 */
	int64_t recv(std::byte *, size_t);

	/**
	 * Read data for one packet
	 * Note that sizeof returns the size of the type padded to the nearest
	 * multiple of a single stack line.
	 * Will block until either something goes wrong or the packet is filled
	 *
	 * @oparam T& will be filled with data
	 * @returns false if the connection was disrupted, true otherwise
	 */
	template <typename T>
	bool recv_one(T &data_packet) {
		return recv_one(reinterpret_cast<std::byte *>(&data_packet), sizeof(T));
	}

	/**
	 * Raw receive that guarantees the number of bytes read
	 * @param void* buffer to fill with bytes
	 * @param uint64_t size of the buffer in bytes
	 * @returns True if the buffer was successfully filled, false otherwise
	 */
	bool recv_one(std::byte *, uint64_t);

	/**
	 * Read raw bytes from the socket to the given buffer
	 * @param void* The buffer pointer to use as byte array
	 * @param max_bytes_to_read The max number of bytes to be read
	 * @returns Number of bytes that were read
	 */
	int64_t send(const std::byte *, size_t);

	/**
	 * Read data for one packet
	 * Note that sizeof returns the size of the type padded to the nearest
	 * multiple of a single stack line.
	 * Will block until either something goes wrong or the packet is filled
	 *
	 * @oparam T& will be filled with data
	 * @returns false if the connection was disrupted, true otherwise
	 */
	template <typename T>
	bool send_one(const T &data_packet) {
		return send_one(reinterpret_cast<const std::byte *>(&data_packet), sizeof(T));
	}

	/**
	 * Raw send that guarantees the number of bytes written
	 * @param void* buffer to read bytes from
	 * @param uint64_t size of the buffer in bytes
	 * @returns True if the buffer was successfully sent, false otherwise
	 */
	bool send_one(const std::byte *, uint64_t);

  private:
	// Hide OS interactions
	struct ClientSocketPrivate;
	std::unique_ptr<ClientSocketPrivate> pImpl;
};
