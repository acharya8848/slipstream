#pragma once

#include <functional>
#include <memory>
#include <string>

#include "os/streamsocket.hpp"

class ServerSocket {
  public:
	/**
	 * Default constructor
	 */
	ServerSocket();

	/**
	 * Default destructor
	 */
	~ServerSocket();

	/**
	 * Register a new server that listens for incoming connection requests
	 * @param string the port to listen at for connections in
	 * @param void(FileDescriptor&&) Callback to hit when a new client connects successfully
	 * @returns true if a server listening on the given port was successfully spun up, false otherwise
	 */
	bool listen(std::string, std::function<void(StreamSocket &&)>);

	/**
	 * Start listening on the registered set of servers
	 * Blocking function expected to be run on an independent thread
	 * Will close all servers when returning
	 */
	void start_listening();

	/**
	 * Stop signal (at most 1.5 ms acknowledgment time)
	 */
	void stop();

  private:
	// Hide OS interactions
	struct ServerSocketPrivate;
	std::unique_ptr<struct ServerSocketPrivate> pImpl;
};
