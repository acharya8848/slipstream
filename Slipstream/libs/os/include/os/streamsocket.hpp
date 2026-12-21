#pragma once

#include <cstdint>
#include <memory>

#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"

class StreamSocket {
  public:
	/**
	 * Defaut constructor that will need its file descriptor replaced later on
	 */
	StreamSocket();

	/**
	 * Use the provided file descriptor as a connected socket
	 * @param FileDescriptor the file descriptor corresponding to the underlying socket
	 */
	StreamSocket(FileDescriptor &);

	/**
	 * Connect to a server+port as a client
	 * @param char* The string address of the server
	 * @param char* The port to connect to on the server
	 */
	StreamSocket(const char *, const char *);

	/**
	 * Move cnstructor
	 */
	StreamSocket(StreamSocket &&);

	/**
	 * Move assignment
	 */
	StreamSocket &operator=(StreamSocket &&);

	/**
	 * Link this socket with that other one for epoll
	 */
	void link(const StreamSocket &) const;

	/**
	 * Coparison operators
	 */
	bool operator<(const StreamSocket &) const;
	bool operator>(const StreamSocket &) const;
	/**
	 * Default destructor
	 */
	~StreamSocket();

	/**
	 * Check if the socket file descriptor is valid
	 */
	bool is_valid() const noexcept;

	/**
	 * Retrieve the internal epoll instance
	 */
	EPoll &get_epoll() const;

	/**
	 * Block execution until something happens on the underlying socket
	 * Utilizes the kernel level epoll structure for efficient event tracking
	 * @param int The timeout in millisecond (-1 blocks forever)
	 */
	void io_wait(int &);

	/**
	 * Read raw bytes from the socket to the given buffer
	 * @param void* The buffer pointer to use as byte array
	 * @param max_bytes_to_read The max number of bytes to be read
	 * @returns Number of bytes that were read
	 */
	int64_t recv(std::byte *, size_t) const;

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
	bool recv_one(T &data_packet) const {
		return recv_one(reinterpret_cast<std::byte *>(&data_packet), sizeof(T));
	}

	/**
	 * Raw receive that guarantees the number of bytes read
	 * @param void* buffer to fill with bytes
	 * @param uint64_t size of the buffer in bytes
	 * @returns True if the buffer was successfully filled, false otherwise
	 */
	bool recv_one(std::byte *, uint64_t) const;

	/**
	 * Raw write bytes from the given buffer to the socket
	 * @param void* buffer to read data from
	 * @param size_t number of bytes to read from the buffer
	 * @returns The number of bytes that were written to the socket
	 */
	int64_t send(const std::byte *, size_t) const;

	/**
	 * Write data for one packet
	 * Note that sizeof returns the size of the type padded to the nearest
	 * multiple of a single stack line.
	 *
	 * @oparam T& will be filled with data
	 * @returns false if the connection was disrupted, true otherwise
	 */
	template <typename T>
	bool send_one(const T &data_packet) const {
		return send_one(reinterpret_cast<const std::byte *>(&data_packet), sizeof(T));
	}

	/**
	 * Raw send that guarantees the number of bytes written
	 * @param void* buffer to read bytes from
	 * @param uint64_t size of the buffer in bytes
	 * @returns True if the buffer was successfully sent, false otherwise
	 */
	bool send_one(const std::byte *, uint64_t) const;

	/**
	 * Set the socket to reusable mode
	 */
	static int set_reusable(const FileDescriptor &);

	/**
	 * Set the socket to non-reusable mode
	 */
	static int set_nonreusable(const FileDescriptor &);

  private:
	// Hide OS interactions
	struct StreamSocketPrivate;
	std::unique_ptr<StreamSocketPrivate> pImpl;
};
