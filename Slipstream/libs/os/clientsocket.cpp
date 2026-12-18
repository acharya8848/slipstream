#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <memory>
#include <stdexcept>

extern "C" {
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "os/clientsocket.hpp"
#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/streamsocket.hpp"

struct ClientSocket::ClientSocketPrivate {
	StreamSocket stream_socket;

	ClientSocketPrivate(FileDescriptor &sockfd) : stream_socket{sockfd} {}

	~ClientSocketPrivate() {}
};

ClientSocket::ClientSocket(const char *server_name, const char *port) : pImpl{nullptr} {
	// Some space
	struct addrinfo hints, *results, *result;

	// Name resolution
	hints.ai_family = AF_UNSPEC;	 /* Allow IPv4 or IPv6 */
	hints.ai_socktype = SOCK_STREAM; /* TCP socket */
	hints.ai_flags = 0;				 /* No flags */
	hints.ai_protocol = 0;			 /* Any protocol */
	int getaddrinfo_result;
	if((getaddrinfo_result = getaddrinfo(server_name, port, &hints, &results)) < 0) {
		throw std::runtime_error(std::format("Unable to resolve hostname '{}'; ERRNO: {}", server_name, gai_strerror(getaddrinfo_result)));
	}

	EPoll epoll{};
	for(result = results; result != NULL; result = result->ai_next) {
		// Client socket setup
		FileDescriptor client_socket{-1};
		if(client_socket(socket(result->ai_family, result->ai_socktype | SOCK_NONBLOCK, result->ai_protocol)) == -1) { continue; }

		// Connect
		epoll.track_input_edge_triggered(client_socket);
		int connect_result{-1};
		while((connect_result = connect(client_socket(), result->ai_addr, result->ai_addrlen)) != 0) {
			if(errno == EINPROGRESS || errno == EALREADY) {
				epoll.wait(1);
				continue;
			} else {
				break;
			}
		}
		epoll.untrack_input_edge_triggered(client_socket);

		if(connect_result != 0) { continue; }

		pImpl = std::make_unique<ClientSocket::ClientSocketPrivate>(client_socket);
		break;
	}

	// Cleanup
	freeaddrinfo(results);

	// Unsuccessful
	if(this->pImpl == nullptr) { throw std::runtime_error(std::format("Unable to connect to {}:{}", server_name, port)); }
}
ClientSocket::~ClientSocket() {}

int64_t ClientSocket::recv(std::byte *buffer, size_t max_bytes_to_read) { return pImpl->stream_socket.recv(buffer, max_bytes_to_read); }
bool	ClientSocket::recv_one(std::byte *here, uint64_t remaining_bytes) { return pImpl->stream_socket.recv_one(here, remaining_bytes); }

int64_t ClientSocket::send(const std::byte *buffer, size_t max_bytes_to_read) { return pImpl->stream_socket.send(buffer, max_bytes_to_read); }
bool	ClientSocket::send_one(const std::byte *here, uint64_t remaining_bytes) { return pImpl->stream_socket.send_one(here, remaining_bytes); }
