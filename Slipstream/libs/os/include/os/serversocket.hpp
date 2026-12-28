#pragma once

#include <functional>
#include <memory>
#include <string>

#include "os/streamsocket.hpp"

/**
 * Use this as a singleton object across slipstream
 */
class Server {
  public:
	/**
	 * Retrieve the singleton instance
	 */
	static Server &getInstance() {
		static Server obj;
		return obj;
	}

  public:
	/**
	 * Default destructor
	 */
	~Server();

	/**
	 * Move semantics
	 */
	Server(Server &&);
	Server &operator=(Server &&);

	/**
	 * Register a new server that listens for incoming connection requests
	 * @param string the hostname to bind to
	 * @param string the port to listen at for connections in
	 * @param void(FileDescriptor&&) Callback to hit when a new client connects successfully
	 * @returns true if a server listening on the given port was successfully spun up, false otherwise
	 */
	bool listen(std::string, std::string, std::function<void(StreamSocket &&)>);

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
	 * Check if the server is actively listening
	 * @returns true if the server is actively listening, false otherwise
	 */
	bool is_listening() const;

	/**
	 * Stop signal (at most 1.5 ms acknowledgment time)
	 */
	void stop();

  private:
	/**
	 * Default constructor
	 */
	Server();

	// Hide OS interactions
	struct ServerSocketPrivate;
	std::unique_ptr<struct ServerSocketPrivate> pImpl;
};
