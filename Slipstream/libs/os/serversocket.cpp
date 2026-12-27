#include <atomic>
#include <cerrno>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <thread>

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

// Maximum number of connection requests the server sockets can service simultaneously
#define MAX_CONNECTION_QUEUE 8

struct ServerSocket::ServerSocketPrivate {
	/**
	 * The underlying socket file descriptor
	 */
	std::map<int, std::function<void(StreamSocket &&)>> client_callbacks;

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
	 * Storage to retrieve the file descriptors that are ready for some processing
	 */
	std::vector<int> triggered_events;

	/**
	 * Stop signal
	 */
	bool stop{false};

	/**
	 * Running signal
	 */
	std::atomic<bool> currently_listening{false};

	/**
	 * Default constructor
	 */
	ServerSocketPrivate() {}

	/**
	 * Register new accept handler for a server socket
	 * @param server_fd The server file descriptor to listen for new connections at
	 * @param new_cliet_handler Callback that takes the stream socket to the new client as its sole argument
	 */
	void register_new_acept_handler(FileDescriptor &&server_fd, std::function<void(StreamSocket &&)> new_client_handler) {
		// Track input on this socket
		if(!epoll.track_input_edge_triggered(server_fd)) {
			throw std::runtime_error(std::format("Unable to track server file descriptor {}; ERRNO: {}", server_fd(), errno));
		}

		// Register new connection callback for this socket
		// WARNING: Unsure if the server_fd is moved into the map or copied.
		//			If it is copied, the server file descriptor will be closed immediately after return!!
		client_callbacks[server_fd()] = new_client_handler;

		// Don't let the destructor close the file descriptor
		server_fd(-1);
	}

	/**
	 * Listen and accept connections on the server socket until told to stop
	 */
	void start_listening() {
		// Only one instance ever
		if(currently_listening.exchange(true, std::memory_order_acq_rel)) { return; }

		// Go until told to stop
		while(!stop) {
			// Don't syscall if nothing is registered yet
			if(client_callbacks.size() == 0) {
				std::this_thread::yield();
				continue;
			}

			// Wait on input activity on server sockets
			int ready_events_count = epoll.wait_many(1, triggered_events);
			if(ready_events_count <= 0) {
				std::this_thread::yield();
				continue;
			}

			for(const int &ready_file_descriptor : triggered_events) {
				// Accept all connections
				while(true) {
					int client_socket{-1};
					if((client_socket = accept4(ready_file_descriptor, &client_address, &client_address_length, SOCK_NONBLOCK | SOCK_CLOEXEC)) ==
					   -1) {
						break;
					}

					// Create a stream socket and invoke the registered callback
					FileDescriptor new_client_fd{client_socket};
					StreamSocket   new_client{std::move(new_client_fd)};
					client_callbacks[ready_file_descriptor](std::move(new_client));
				}
			}
		}

		// Acknowledge the stop
		currently_listening = false;
		stop = false;
	}

	/**
	 * Do the setup to perform the setup for listening on the given host and port
	 */
	bool listen(const char *host, const char *port, std::function<void(StreamSocket &&)> new_client_handler) {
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
		if((addrinfo_result = getaddrinfo(host, port, &hints, &results)) != 0) {
			throw std::runtime_error(std::format("Unable to resolve self addrinfo; RETURN: {}", gai_strerror(addrinfo_result)));
		}
		bool server_socket_creation_success{false};
		for(result = results; result != NULL; result = result->ai_next) {
			// Create a new reusable socket (blocking)
			FileDescriptor server_socket{-1};
			if(server_socket(socket(result->ai_family, result->ai_socktype, result->ai_protocol)) == -1) { continue; }
			StreamSocket::set_reusable(server_socket);

			// Attempt to bind socket to resolved address and port
			if(bind(server_socket(), result->ai_addr, result->ai_addrlen) != 0) { continue; }

			// Ready up to listen on the new socket
			::listen(server_socket(), MAX_CONNECTION_QUEUE);

			// Turn into a non-blocking socket
			server_socket.set_nonblocking();

			// Register the callback with the server
			register_new_acept_handler(std::move(server_socket), new_client_handler);

			// Mark successful setup
			server_socket_creation_success = true;

			break;
		}
		freeaddrinfo(results);

		return server_socket_creation_success;
	}

	/**
	 * Default destructor
	 */
	~ServerSocketPrivate() {
		// Loop over each socket we're listening on and close them
		for(const auto &socket_handler_pair : client_callbacks) { FileDescriptor socket_fd{socket_handler_pair.first}; }
	}
};

ServerSocket::ServerSocket() : pImpl{std::make_unique<ServerSocketPrivate>()} {}
ServerSocket::~ServerSocket() {}

ServerSocket::ServerSocket(ServerSocket &&other) : pImpl{std::move(other.pImpl)} {}
ServerSocket &ServerSocket::operator=(ServerSocket &&other) {
	if(this != &other) { pImpl = std::move(other.pImpl); }

	return *this;
}

bool ServerSocket::listen(std::string port, std::function<void(StreamSocket &&)> new_client_handler) {
	return pImpl->listen(NULL, port.c_str(), new_client_handler);
}

bool ServerSocket::listen(std::string host, std::string port, std::function<void(StreamSocket &&)> new_client_handler) {
	if(host.empty()) { return pImpl->listen(NULL, port.c_str(), new_client_handler); }
	return pImpl->listen(host.c_str(), port.c_str(), new_client_handler);
}

void ServerSocket::start_listening() { pImpl->start_listening(); }

bool ServerSocket::is_listening() const { return pImpl->currently_listening; }

void ServerSocket::stop() {
	// Signal stop intent
	pImpl->stop = true;

	// Wait for acknowldgement
	while(!pImpl->stop) { std::this_thread::sleep_for(std::chrono::microseconds(500)); }
}
