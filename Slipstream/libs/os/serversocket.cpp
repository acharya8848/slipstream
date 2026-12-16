#include <cerrno>
#include <format>
#include <memory>
#include <stdexcept>
#include <utility>

extern "C" {
#include <errno.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/serversocket.hpp"
#include "os/streamsocket.hpp"

struct ServerSocket::ServerSocketPrivate {
	/**
	 * The underlying socket file descriptor
	 */
	FileDescriptor socketfd{-1};

	/**
	 * Synchronization mechanism
	 */
	EPoll epoll{};

	/**
	 * Address of the most recent stream socket connection
	 */
	struct sockaddr client_address;

	/**
	 * Data length for the address of the most recent stream socket connection
	 */
	socklen_t client_address_length;

	/**
	 * Default constructor
	 * @param sockfd The file descriptor for the underlying socket
	 */
	ServerSocketPrivate(FileDescriptor &sockfd) {
		if(!epoll.track_input_edge_triggered(sockfd)) {
			throw std::runtime_error(std::format("Unable to track server file descriptor {}; ERRNO: {}", sockfd(), errno));
		}
		listen(sockfd(), 8);
		sockfd.set_nonblocking();
		socketfd = std::move(sockfd);
	}

	/**
	 * Default destructor
	 */
	~ServerSocketPrivate() { epoll.untrack_input_edge_triggered(socketfd); }
};

ServerSocket::ServerSocket(const char *port) : pImpl{nullptr} {
	struct addrinfo	 hints;
	struct addrinfo *results, *result;

	// Name resolution
	hints.ai_family = AF_UNSPEC;	 /* Allow IPv4 or IPv6 */
	hints.ai_socktype = SOCK_STREAM; /* TCP socket */
	hints.ai_flags = AI_PASSIVE;	 /* For wildcard IP address */
	hints.ai_protocol = 0;			 /* Any protocol */
	hints.ai_canonname = NULL;
	hints.ai_addr = NULL;
	hints.ai_next = NULL;
	int addrinfo_result;
	if((addrinfo_result = getaddrinfo(NULL, port, &hints, &results)) != 0) {
		throw std::runtime_error(std::format("Unable to resolve self addrinfo; RETURN: {}", gai_strerror(addrinfo_result)));
	}
	for(result = results; result != NULL; result = result->ai_next) {
		// Create a new reusable socket (blocking)
		FileDescriptor server_socket{-1};
		if(server_socket(socket(result->ai_family, result->ai_socktype, result->ai_protocol)) == -1) { continue; }
		StreamSocket::set_reusable(server_socket);

		// Attempt to bind socket to resolved address and port
		if(bind(server_socket(), result->ai_addr, result->ai_addrlen) != 0) { continue; }

		pImpl = std::make_unique<ServerSocket::ServerSocketPrivate>(server_socket);
		break;
	}
	freeaddrinfo(results);

	if(this->pImpl == nullptr) { throw std::runtime_error(std::format("Unable to bind to any address; ERRNO: {}", errno)); }
}
ServerSocket::~ServerSocket() {}

/**
 * The OS interactions escape through the header definitions if I were to expose this implementation.
 * I am unable to think of a way to facilitate this without making use of void*, so I'll let it be.
 * For the time being, that is.
 */
// FileDescriptor alt_ss_accept(struct sockaddr *client_address, uint32_t *client_address_length) {
// 	FileDescriptor client_socket{-1};
// 	while(client_socket(accept(pImpl->socketfd(), client_address, client_address_length)) == -1) {
// 		if(errno != EAGAIN) { break; }
//
// 		pImpl->epoll.wait(1);
// 	}
//
// 	client_socket.set_nonblocking();
// 	return client_socket;
// }

FileDescriptor ServerSocket::accept_incoming_client() {
	FileDescriptor client_socket{-1};
	while(client_socket(accept4(pImpl->socketfd(), &(pImpl->client_address), &(pImpl->client_address_length), SOCK_NONBLOCK | SOCK_CLOEXEC)) == -1) {
		if(errno != EAGAIN) { break; }

		pImpl->epoll.wait(1);
	}

	return client_socket;
}
