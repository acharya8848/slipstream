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
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "os/epoll.hpp"
#include "os/filedescriptor.hpp"
#include "os/streamsocket.hpp"

struct StreamSocket::StreamSocketPrivate {
	FileDescriptor socketfd{-1};
	EPoll		   epoll{};

	/**
	 * Default constructor
	 * Provided file descriptor will be in an invalid state after successful construction
	 * @param sockfd The file descriptor of the socket to use for streaming
	 */
	StreamSocketPrivate(FileDescriptor &sockfd) {
		if(sockfd() != -1) {
			if(!epoll.track_io_edge_triggered(sockfd)) {
				throw std::runtime_error(std::format("Unable to track filedescriptor {} with an epoll instance; ERRNO: {}", sockfd(), errno));
			}
			socketfd(sockfd());
			sockfd(-1);
		}
	}

	/**
	 * Default destructor
	 */
	~StreamSocketPrivate() { epoll.untrack_io_edge_triggered(socketfd); }
};

StreamSocket::StreamSocket() {
	FileDescriptor fd = FileDescriptor{-1};
	pImpl = std::make_unique<StreamSocketPrivate>(fd);
}
StreamSocket::StreamSocket(FileDescriptor &socketfd) : pImpl{std::make_unique<StreamSocket::StreamSocketPrivate>(socketfd)} {}
StreamSocket::StreamSocket(const char *server_name, const char *port) : pImpl{nullptr} {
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
		while((connect_result = connect(client_socket(), result->ai_addr, result->ai_addrlen)) == -1) {
			if(errno != EINPROGRESS && errno != EALREADY) { break; }

			epoll.wait(1);
			continue;
		}

		epoll.untrack_input_edge_triggered(client_socket);

		if(connect_result < 0) { continue; }

		pImpl = std::make_unique<StreamSocket::StreamSocketPrivate>(client_socket);
		break;
	}

	// Cleanup
	freeaddrinfo(results);

	// Unsuccessful
	if(this->pImpl == nullptr) { throw std::runtime_error(std::format("Unable to connect to {}:{}", server_name, port)); }
}

StreamSocket::StreamSocket(StreamSocket &&other) {
	FileDescriptor other_socketfd = std::move(other.pImpl->socketfd);
	other.pImpl->epoll.untrack_input_edge_triggered(other_socketfd);
	pImpl->epoll.track_input_edge_triggered(other_socketfd);
	pImpl = std::make_unique<StreamSocketPrivate>(other_socketfd);
}

StreamSocket &StreamSocket::operator=(StreamSocket &&other) {
	FileDescriptor other_socketfd = std::move(other.pImpl->socketfd);
	other.pImpl->epoll.untrack_input_edge_triggered(other_socketfd);
	pImpl->epoll.track_input_edge_triggered(other_socketfd);
	pImpl = std::make_unique<StreamSocketPrivate>(other_socketfd);

	return *this;
}

bool StreamSocket::operator<(const StreamSocket &other) const { return pImpl->socketfd() < other.pImpl->socketfd(); }
bool StreamSocket::operator>(const StreamSocket &other) const { return pImpl->socketfd() > other.pImpl->socketfd(); }

StreamSocket::~StreamSocket() {}

bool StreamSocket::is_valid() const noexcept { return (pImpl->socketfd() != -1); }

const FileDescriptor &StreamSocket::get_fd() const { return pImpl->socketfd; }

void StreamSocket::io_wait(int &timeout) { pImpl->epoll.wait(timeout); }

int64_t StreamSocket::recv(std::byte *buffer, size_t max_bytes_to_read) const {
	int64_t total_bytes_read{0}, bytes_read{0};
	size_t	remaining_bytes{max_bytes_to_read};
	while((bytes_read = read(pImpl->socketfd(), buffer + total_bytes_read, (max_bytes_to_read - static_cast<size_t>(total_bytes_read)))) > 0) {
		total_bytes_read += bytes_read;
		remaining_bytes -= static_cast<size_t>(bytes_read);

		if(remaining_bytes == 0) {
			// Buffer full
			return total_bytes_read;
		}
	}

	// Client disconnect detection
	if(bytes_read == 0) { return 0; }

	// Nonblocking errors
	if((bytes_read == -1) && ((errno == EAGAIN) || (errno == EWOULDBLOCK))) { return total_bytes_read; }

	// Any other errors
	return -1;
}

bool StreamSocket::recv_one(std::byte *here, uint64_t remaining_bytes) const {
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

int64_t StreamSocket::send(const std::byte *buffer, size_t max_bytes_to_send) const {
	int64_t total_bytes_sent{0}, bytes_sent{0};
	size_t	remaining_bytes{max_bytes_to_send};
	while((bytes_sent = write(pImpl->socketfd(), buffer + total_bytes_sent, remaining_bytes)) > 0) {
		total_bytes_sent += bytes_sent;
		remaining_bytes -= static_cast<size_t>(bytes_sent);

		if(remaining_bytes == 0) {
			// Buffer exhausted
			return total_bytes_sent;
		}
	}

	// Non-blocking errors
	if((bytes_sent == -1) && ((errno == EAGAIN) || (errno == EWOULDBLOCK))) { return total_bytes_sent; }

	// Error (client probably disconnected
	return -1;
}

bool StreamSocket::send_one(const std::byte *buffer, uint64_t remaining_bytes) const {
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
