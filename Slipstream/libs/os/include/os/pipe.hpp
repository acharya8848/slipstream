#pragma once

#include <memory>

extern "C" {
#include <sys/types.h>
}

#include "os/filedescriptor.hpp"

/**
 * Simple abstraction over non-blocking pipes
 * Calling exec at any time during execution will result in automatic closure
 */
class Pipe {
  public:
	/**
	 * Default constructor
	 */
	Pipe();

	/**
	 * Default destructor
	 */
	~Pipe();

	/**
	 * Move semantics
	 */
	Pipe(Pipe &&);
	Pipe &operator=(Pipe &&);

	/**
	 * Push the given bytes into the write end of the pipe
	 * @param void* pointer to the byte buffer
	 * @param size_t number of bytes to push into the pipe
	 * @returns Number of bytes pushed into the pipe
	 */
	long push(const void *, size_t);

	/**
	 * Pull some bytes from the read end of the pipe
	 * @param void* pointer to the byte buffer
	 * @param size_t number of bytes to push into the pipe
	 * @returns Number of bytes read
	 */
	long pull(void *, size_t);

	/**
	 * Retrieve the read file descriptor associated with this pipe
	 */
	const FileDescriptor &get_read_fd() const noexcept;

	/**
	 * Retrieve the write file descriptor associated with this pipe
	 */
	const FileDescriptor &get_write_fd() const noexcept;

  private:
	// Hide OS interactions
	struct PipePrivate;
	std::unique_ptr<PipePrivate> pImpl;
};
