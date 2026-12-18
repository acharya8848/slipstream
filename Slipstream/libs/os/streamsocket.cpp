#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <format>
#include <memory>
#include <stdexcept>

extern "C" {
#include <asm-generic/socket.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/streamsocket.hpp"

struct StreamSocket::SocketPrivate {
	FileDescriptor socketfd{-1};
	EPoll		   epoll{};

	/**
	 * Default constructor
	 * Provided file descriptor will be in an invalid state after successful construction
	 * @param sockfd The file descriptor of the socket to use for streaming
	 */
	SocketPrivate(FileDescriptor &sockfd) {
		if(!epoll.track_io_edge_triggered(sockfd)) {
			throw std::runtime_error(std::format("Unable to track filedescriptor {} with an epoll instance; ERRNO: {}", sockfd(), errno));
		}
		socketfd(sockfd());
		sockfd(-1);
	}

	/**
	 * Default destructor
	 */
	~SocketPrivate() { epoll.untrack_io_edge_triggered(socketfd); }
};

StreamSocket::StreamSocket(FileDescriptor &socketfd) : pImpl{std::make_unique<StreamSocket::SocketPrivate>(socketfd)} {}
StreamSocket::~StreamSocket() {}

void StreamSocket::io_wait(int &timeout) { pImpl->epoll.wait(timeout); }

int64_t StreamSocket::recv(std::byte *buffer, size_t max_bytes_to_read) { return read(pImpl->socketfd(), buffer, max_bytes_to_read); }

bool StreamSocket::recv_one(std::byte *here, uint64_t remaining_bytes) {
	do {
		// Read
		int64_t read_this_turn = read(pImpl->socketfd(), here, remaining_bytes);
		if(read_this_turn < 0) {
			if(errno != EAGAIN && errno != EWOULDBLOCK) { break; }
			// Nonblocking behavior handling
			pImpl->epoll.wait(1);
		} else if(read_this_turn == 0) {
			// Peer closed the connection
			break;
		} else {
			remaining_bytes -= static_cast<uint64_t>(read_this_turn);
			here = reinterpret_cast<std::byte *>(reinterpret_cast<uint64_t>(here) + static_cast<uint64_t>(read_this_turn));
		}
	} while(remaining_bytes > 0);

	return (remaining_bytes <= 0);
}

int64_t StreamSocket::send(const std::byte *buffer, size_t max_bytes_to_send) { return write(pImpl->socketfd(), buffer, max_bytes_to_send); }

bool StreamSocket::send_one(const std::byte *buffer, uint64_t remaining_bytes) {
	do {
		// Write
		int64_t written_this_turn{0};
		if((written_this_turn = write(pImpl->socketfd(), buffer, remaining_bytes)) == -1) {
			if(errno != EAGAIN || errno != EWOULDBLOCK) { break; }
			pImpl->epoll.wait(1);
		} else {
			remaining_bytes -= static_cast<uint64_t>(written_this_turn);
			buffer = reinterpret_cast<std::byte *>(reinterpret_cast<uint64_t>(buffer) + static_cast<uint64_t>(written_this_turn));
		}
	} while(remaining_bytes > 0);

	return (remaining_bytes <= 0);
}

int StreamSocket::set_reusable(const FileDescriptor &fd) {
	int par = 1;
	return setsockopt(fd(), SOL_SOCKET, SO_REUSEADDR, &par, sizeof(int));
}

int StreamSocket::set_nonreusable(const FileDescriptor &fd) {
	int par = 0;
	return setsockopt(fd(), SOL_SOCKET, SO_REUSEADDR, &par, sizeof(int));
}
