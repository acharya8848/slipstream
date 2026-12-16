#pragma once

#include <memory>

#include "os/filedescriptor.hpp"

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
	 * @returns Valid file descriptor if a client connected successfully, invalid file descriptor otherwise
	 */
	FileDescriptor accept_incoming_client();

  private:
	// Hide OS interactions
	struct ServerSocketPrivate;
	std::unique_ptr<struct ServerSocketPrivate> pImpl;
};
