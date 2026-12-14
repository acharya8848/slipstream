#pragma once

#include <cstdint>
#include <memory>

class ServerSocket {
  public:
	/**
	 * Default constructor
	 * @param the port to bind to
	 */
	ServerSocket(const char * = "3773");

	/**
	 * Default destructor
	 */
	~ServerSocket();

	/**
	 * Accept connections on this socket
	 * @param client_address The socket address to accept
	 * @param client_address_length The length of the address
	 * @returns -1 in case of errors, file descriptor that can be used with StreamSocket
	 */
	int ss_accept(struct sockaddr *, uint32_t *);
	int ss_accept();

  private:
	// Hide OS interactions
	struct ServerSocketPrivate;
	std::unique_ptr<struct ServerSocketPrivate> pImpl;
};
