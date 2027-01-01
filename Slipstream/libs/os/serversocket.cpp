#include <atomic>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <thread>

extern "C" {
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "spdlog/logger.h"

#include "logger/logger.hpp"
#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/serversocket.hpp"
#include "os/streamsocket.hpp"

// Logs will be written under this name
#define SERVER_NAME "listen"

// Maximum number of connection requests the server sockets can service simultaneously
#define MAX_CONNECTION_QUEUE 8

struct Server::ServerSocketPrivate {
	/**
	 * The underlying socket file descriptor
	 */
	std::map<int, std::function<void(StreamSocket &&)>> client_callbacks;

	/**
	 * Synchronization mechanism
	 */
	EPoll epoll{};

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

	// Logger
	spdlog::logger logger;

	/**
	 * Default constructor
	 */
	ServerSocketPrivate() : logger{SlipStreamLogger::Logger::getInstance().new_logger(SERVER_NAME)} {}

	/**
	 * Register new accept handler for a server socket
	 * @param server_fd The server file descriptor to listen for new connections at
	 * @param new_cliet_handler Callback that takes the stream socket to the new client as its sole argument
	 */
	void register_new_acept_handler(FileDescriptor &&server_fd, std::function<void(StreamSocket &&)> new_client_handler) {
		// Track input on this socket
		if(!epoll.track_input_edge_triggered(server_fd)) {
			logger.error("unable to track server file descriptor {}; ERROR: {};", server_fd(), strerror(errno));
			throw std::runtime_error(std::format("Unable to track server file descriptor {}; ERROR: {}", server_fd(), strerror(errno)));
		}

		// Register new connection callback for this socket
		client_callbacks[server_fd()] = new_client_handler;
		logger.info("monitoring server socket '{}' for incoming connections;", server_fd());
		// Don't let the destructor close the file descriptor
		server_fd(-1);
	}

	/**
	 * Listen and accept connections on the server socket until told to stop
	 */
	void start_listening() {
		// Only one instance ever
		if(currently_listening.exchange(true, std::memory_order_acq_rel)) { return; }

#ifdef DEBUG
		std::ostringstream thread_id;
		thread_id << std::this_thread::get_id();
		logger.info("Accept thread started in thread id '{}';", thread_id.str());
#endif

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
					if((client_socket = accept4(ready_file_descriptor, NULL, NULL, SOCK_NONBLOCK | SOCK_CLOEXEC)) == -1) { break; }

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
			if(addrinfo_result == EAI_SYSTEM) {
				logger.error("unable to resolve addrinfo for '{}:{}'; ERROR: '{}';", host, port, strerror(errno));
				throw std::runtime_error(std::format("Unable to resolve self addrinfo; ERROR: {}", strerror(errno)));
			} else {
				logger.error("unable to resolve addrinfo for '{}:{}'; ERROR: '{}';", host, port, gai_strerror(addrinfo_result));
				throw std::runtime_error(std::format("Unable to resolve self addrinfo; ERROR: {}", gai_strerror(addrinfo_result)));
			}
		}
		logger.info("resolved addrinfo for '{}:{}';", host, port);
		bool server_socket_creation_success{false};
		for(result = results; result != NULL; result = result->ai_next) {
			// Create a new reusable socket (blocking)
			FileDescriptor server_socket{-1};
			if(server_socket(socket(result->ai_family, result->ai_socktype, result->ai_protocol)) == -1) {
				logger.warn("unable to create a socket of family: '{}', type: '{}', and protocol: '{}';",
							result->ai_family,
							result->ai_socktype,
							result->ai_protocol);
				continue;
			}
			StreamSocket::set_reusable(server_socket);
			logger.info("successfully created socket of family: '{}', type: '{}', and protocol: '{}';",
						result->ai_family,
						result->ai_socktype,
						result->ai_protocol);

#ifdef DEBUG
			// Translate the resolved address into human readable form
			std::unique_ptr<char> str_addr{nullptr};
			switch(result->ai_family) {
				case AF_INET: {
					struct sockaddr_in	 *inet_result_addr = reinterpret_cast<struct sockaddr_in *>(result->ai_addr);
					std::unique_ptr<char> str_addr_tmp = std::make_unique<char>(INET_ADDRSTRLEN);
					if(inet_ntop(AF_INET, &(inet_result_addr->sin_addr), str_addr_tmp.get(), INET_ADDRSTRLEN) != NULL) {
						str_addr = std::move(str_addr_tmp);
					}
					break;
				}
				case AF_INET6: {
					struct sockaddr_in6	 *inet6_result_addr = reinterpret_cast<struct sockaddr_in6 *>(result->ai_addr);
					std::unique_ptr<char> str_addr6_tmp = std::make_unique<char>(INET6_ADDRSTRLEN);
					if(inet_ntop(AF_INET6, &(inet6_result_addr->sin6_addr), str_addr6_tmp.get(), INET6_ADDRSTRLEN) != NULL) {
						str_addr = std::move(str_addr6_tmp);
					}
					break;
				}
				default: logger.warn("unable to translate unknown socket family '{}' to human-readable address;", result->ai_family);
			}
#endif

			// Attempt to bind socket to resolved address and port
			if(bind(server_socket(), result->ai_addr, result->ai_addrlen) != 0) {
#ifdef DEBUG
				logger.warn("unable to bind socket '{}' to address '{}';", server_socket(), str_addr.get());
#else
				logger.warn("unable to bind socket '{}';", server_socket());
#endif
				continue;
			} else {
#ifdef DEBUG
				logger.info("successfully bound socket '{}' to address '{}';", server_socket(), str_addr.get());
#else
				logger.info("successfully bound socket '{}';", server_socket());
#endif
			}

			// Ready up to listen on the new socket
			::listen(server_socket(), MAX_CONNECTION_QUEUE);
			logger.info("server socket '{}' set to handle '{}' connection requets in parallel;", server_socket(), MAX_CONNECTION_QUEUE);

			// Turn into a non-blocking socket
			server_socket.set_nonblocking();
			logger.info("server socket '{}' set to non-blocking mode;", server_socket());

			// Register the callback with the server
			register_new_acept_handler(std::move(server_socket), new_client_handler);

			// At least one resolved address was successfully bound to
			server_socket_creation_success = true;
		}

		// Cleanup
		freeaddrinfo(results);

		if(!server_socket_creation_success) { logger.error("unable to setup connection listening for '{}:{}';", host, port); }

		return server_socket_creation_success;
	}

	/**
	 * Default destructor
	 */
	~ServerSocketPrivate() {
		// Loop over each socket we're listening on and close them
		for(const auto &socket_handler_pair : client_callbacks) {
			FileDescriptor socket_fd{socket_handler_pair.first};
			shutdown(socket_fd(), SHUT_RDWR);
			logger.info("closed server socket '{}';", socket_fd());
		}
	}
};

Server::Server() : pImpl{std::make_unique<ServerSocketPrivate>()} {}
Server::~Server() {}

Server::Server(Server &&other) : pImpl{std::move(other.pImpl)} {}
Server &Server::operator=(Server &&other) {
	if(this != &other) { pImpl = std::move(other.pImpl); }

	return *this;
}

bool Server::listen(std::string port, std::function<void(StreamSocket &&)> new_client_handler) {
	return pImpl->listen(NULL, port.c_str(), new_client_handler);
}

bool Server::listen(std::string host, std::string port, std::function<void(StreamSocket &&)> new_client_handler) {
	if(host.empty()) { return pImpl->listen(NULL, port.c_str(), new_client_handler); }
	return pImpl->listen(host.c_str(), port.c_str(), new_client_handler);
}

void Server::start_listening() { pImpl->start_listening(); }

bool Server::is_listening() const { return pImpl->currently_listening; }

void Server::stop() {
	// Signal stop intent
	pImpl->stop = true;

	// Wait for acknowldgement
	while(!pImpl->stop) { std::this_thread::sleep_for(std::chrono::microseconds(500)); }
}
