#include <format>
#include <utility>

extern "C" {
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/types.h>
#include <unistd.h>
}

#include "os/filedescriptor.hpp"
#include "os/pipe.hpp"

/**
 * Thin abstraction over an epoll instance
 */
struct Pipe::PipePrivate {
	/**
	 * Integer file-director corresponding the read head
	 */
	FileDescriptor readfd{-1};

	/**
	 * Integer file-director corresponding the write head
	 */
	FileDescriptor writefd{-1};

	PipePrivate() {
		// Create the signalling pipe
		int pipefds[2];
		if(pipe2(pipefds, O_NONBLOCK | O_CLOEXEC) == -1) {
			throw std::runtime_error(std::format("Unable to create a pipe instance; ERRNO: {}", errno));
		}
		readfd(pipefds[0]);
		writefd(pipefds[1]);
	}

	~PipePrivate() {}
};

Pipe::Pipe() : pImpl{std::make_unique<PipePrivate>()} {}
Pipe::~Pipe() {}

Pipe::Pipe(Pipe &&other) : pImpl{std::move(other.pImpl)} {}
Pipe &Pipe::operator=(Pipe &&other) {
	if(this != &other) { pImpl = std::move(other.pImpl); }

	return *this;
}

ssize_t Pipe::push(const void *buf, size_t count) { return write(pImpl->writefd(), buf, count); }
ssize_t Pipe::pull(void *buf, size_t count) { return read(pImpl->readfd(), buf, count); }

const FileDescriptor &Pipe::get_read_fd() const noexcept { return pImpl->readfd; }
const FileDescriptor &Pipe::get_write_fd() const noexcept { return pImpl->writefd; }
