#include <format>

#include "os/pipe.hpp"

extern "C" {
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/types.h>
#include <unistd.h>
}

/**
 * Thin abstraction over an epoll instance
 */
struct Pipe::PipePrivate {
	/**
	 * Integer file-director corresponding the read head
	 */
	int readfd{-1};

	/**
	 * Integer file-director corresponding the write head
	 */
	int writefd{-1};

	PipePrivate() {
		// Create the signalling pipe
		if(pipe2(reinterpret_cast<int *>(this), O_NONBLOCK | O_CLOEXEC) == -1) { throw std::runtime_error(std::format("Unable to create a pipe instance; ERRNO: {}", errno)); }
	}

	~PipePrivate() {
		if(readfd != -1) close(readfd);
		if(writefd != -1) close(writefd);
	}
};

Pipe::Pipe() : pImpl{std::make_unique<PipePrivate>()} {}
Pipe::~Pipe() {}

ssize_t Pipe::push(const void *buf, size_t count) { return write(pImpl->writefd, buf, count); }
ssize_t Pipe::pull(void *buf, size_t count) { return read(pImpl->readfd, buf, count); }

int Pipe::get_read_fd() const noexcept { return pImpl->readfd; }
int Pipe::get_write_fd() const noexcept { return pImpl->writefd; }
