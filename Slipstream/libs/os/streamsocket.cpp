#include <cstddef>
#include <cstdint>
#include <memory>

extern "C" {
#include <errno.h>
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

StreamSocket::StreamSocket(int socketfd) : pImpl{std::make_unique<StreamSocket::SocketPrivate>(socketfd)} {}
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
		}
	} while(remaining_bytes > 0);

	return (remaining_bytes == 0);
}
