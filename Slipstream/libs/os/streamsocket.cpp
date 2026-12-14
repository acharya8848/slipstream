#include <cstddef>
#include <cstdint>
#include <memory>

extern "C" {
#include <asm-generic/socket.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "os/epoll.hpp"
#include "os/streamsocket.hpp"

struct StreamSocket::SocketPrivate {
	int	  socketfd{-1};
	EPoll epoll{};

	SocketPrivate() = delete;
	SocketPrivate(int sockfd) : socketfd{sockfd} { epoll.track_input_edge_triggered(sockfd); }

	~SocketPrivate() {
		if(socketfd != -1) close(socketfd);
	}

	int64_t recv(void *buffer, size_t &max_bytes_to_read) { return read(socketfd, buffer, max_bytes_to_read); }

	int64_t send(const void *buffer, size_t max_bytes_send) { return write(socketfd, buffer, max_bytes_send); }
};

StreamSocket::StreamSocket(StreamSocket::StreamSocketFD socketfd) : pImpl{std::make_unique<StreamSocket::SocketPrivate>(socketfd)} {}
StreamSocket::~StreamSocket() {}

int64_t StreamSocket::recv(void *buffer, size_t max_bytes_to_read) { return pImpl->recv(buffer, max_bytes_to_read); }

bool StreamSocket::recv_one(void *here, uint64_t remaining_bytes) {
	do {
		// Read
		int64_t read_this_turn{0};
		if((read_this_turn = pImpl->recv(here, remaining_bytes)) == -1) {
			if(errno != EWOULDBLOCK) { break; }
			pImpl->epoll.wait(1);
		} else {
			remaining_bytes -= static_cast<uint64_t>(read_this_turn);
			here = reinterpret_cast<void *>(reinterpret_cast<uint64_t>(here) + static_cast<uint64_t>(read_this_turn));
		}
	} while(remaining_bytes > 0);

	return (remaining_bytes == 0);
}

int64_t StreamSocket::send(const void *buffer, size_t max_bytes_to_send) { return pImpl->send(buffer, max_bytes_to_send); }

bool StreamSocket::send_one(const void *buffer, uint64_t remaining_bytes) {
	do {
		// Write
		int64_t written_this_turn{0};
		if((written_this_turn = pImpl->send(buffer, remaining_bytes)) == -1) {
			if(errno != EWOULDBLOCK) { break; }
		} else {
			remaining_bytes -= static_cast<uint64_t>(written_this_turn);
			buffer = reinterpret_cast<void *>(reinterpret_cast<uint64_t>(buffer) + static_cast<uint64_t>(written_this_turn));
		}
	} while(remaining_bytes > 0);

	return (remaining_bytes == 0);
}

int StreamSocket::set_nonblocking(int fd) {
	int flags = fcntl(fd, F_GETFL, 0);
	if(flags < 0) {
		perror("fcntl F_GETFL");
		return -1;
	}
	if(fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
		perror("fcntl F_SETFL");
		return -1;
	}
	return 0;
}

int StreamSocket::set_blocking(int fd) {
	int flags = fcntl(fd, F_GETFL, 0);
	if(flags < 0) return -1;
	return fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);
}

int StreamSocket::set_reusable(int fd) {
	int par = 1;
	return setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &par, sizeof(int));
}

int StreamSocket::set_nonreusable(int fd) {
	int par = 0;
	return setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &par, sizeof(int));
}
