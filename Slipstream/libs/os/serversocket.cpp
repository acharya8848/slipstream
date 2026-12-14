#include <format>
#include <memory>
#include <stdexcept>

extern "C" {
#include <errno.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "os/epoll.hpp"
#include "os/serversocket.hpp"
#include "os/streamsocket.hpp"

struct ServerSocket::ServerSocketPrivate {
	/**
	 * The underlying socket file descriptor
	 */
	int socketfd{-1};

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
	ServerSocketPrivate(int sockfd) : socketfd{sockfd} { epoll.track_input_edge_triggered(sockfd); }

	/**
	 * Default destructor
	 */
	~ServerSocketPrivate() {}

	int ss_accept(struct sockaddr *ext_client_address, socklen_t *ext_client_address_length) {
		int client_socket{-1};
		while((client_socket = accept(socketfd, ext_client_address, ext_client_address_length)) == -1) {
			if(errno != EAGAIN) { break; }

			epoll.wait(1);
		}

		StreamSocket::set_nonblocking(client_socket);
		return client_socket;
	}

	int ss_accept() {
		int client_socket{-1};
		while((client_socket = accept(socketfd, &client_address, &client_address_length)) == -1) {
			if(errno != EAGAIN) { break; }

			epoll.wait(1);
		}

		StreamSocket::set_nonblocking(client_socket);
		return client_socket;
	}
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
		int server_socket{-1};
		if((server_socket = socket(result->ai_family, result->ai_socktype | SOCK_NONBLOCK, result->ai_protocol)) == -1) { continue; }

		if(bind(server_socket, result->ai_addr, result->ai_addrlen) == 0) {
			StreamSocket::set_reusable(server_socket);
			listen(server_socket, 8);
			pImpl = std::make_unique<ServerSocket::ServerSocketPrivate>(server_socket);
			break;
		}

		close(server_socket);
	}
	freeaddrinfo(results);

	if(pImpl == nullptr) { throw std::runtime_error(std::format("Unable to bind to any address;", errno)); }
}
ServerSocket::~ServerSocket() {
	if(pImpl->socketfd != -1) close(pImpl->socketfd);
}

int ServerSocket::ss_accept(struct sockaddr *client_address, uint32_t *client_address_length) {
	return pImpl->ss_accept(client_address, client_address_length);
}
int ServerSocket::ss_accept() { return pImpl->ss_accept(); }
