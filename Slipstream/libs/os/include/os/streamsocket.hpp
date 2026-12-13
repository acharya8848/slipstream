#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

class StreamSocket {
  public:
	// Don't allow for default construction
	StreamSocket() = delete;

	/**
	 * Default constructor
	 * @param int the file descriptor corresponding to the underlying socket
	 */
	StreamSocket(int);

	/**
	 * Default destructor
	 */
	~StreamSocket();

	/**
	 * Read raw bytes from the socket to the given buffer
	 * @param void* The buffer pointer to use as byte array
	 * @param max_bytes_to_read The max number of bytes to be read
	 * @returns Number of bytes that were read
	 */
	int64_t recv(void *, size_t);

	/**
	 * Read data for one packet
	 * Will block until either something goes wrong or the packet is filled
	 *
	 * @oparam T& will be filled with data
	 * @returns false if the connection was disrupted, true otherwise
	 */
	template <typename T>
	bool recv_one(T &data_packet) {
		return recv_one(reinterpret_cast<void *>(&data_packet), sizeof(T));
	}

  private:
	bool recv_one(void *, uint64_t);

	// Hide OS interactions
	struct SocketPrivate;
	std::unique_ptr<SocketPrivate> pImpl;
};
