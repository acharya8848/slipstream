#include <memory>

extern "C" {
#include <fcntl.h>
#include <unistd.h>
}

#include "os/filedescriptor.hpp"

struct FileDescriptor::FileDescriptorPrivate {
	/**
	 * The underlying file descriptor
	 */
	int _fd{-1};

	/**
	 * Default constructor
	 * @param fd The integer file descriptor
	 */
	FileDescriptorPrivate(int fd) : _fd{fd} {}

	/**
	 * Default descturctor to automatically close descriptors
	 */
	~FileDescriptorPrivate() {
		if(_fd != -1) { close(_fd); }
	}
};

FileDescriptor::FileDescriptor(int fd) : pImpl{std::make_unique<FileDescriptorPrivate>(fd)} {}
FileDescriptor::FileDescriptor(FileDescriptor &&other) : pImpl{std::make_unique<FileDescriptorPrivate>(other.pImpl->_fd)} {
	// Prevent the old descriptor from cleaning up
	other.pImpl->_fd = -1;
}
FileDescriptor &FileDescriptor::operator=(FileDescriptor &&other) {
	this->pImpl->_fd = other.pImpl->_fd;
	// Prevent the old descriptor from cleaning up
	other.pImpl->_fd = -1;

	return *this;
}
FileDescriptor::~FileDescriptor() {}

bool FileDescriptor::operator<(const FileDescriptor &other) const { return pImpl->_fd < other.pImpl->_fd; }
bool FileDescriptor::operator>(const FileDescriptor &other) const { return pImpl->_fd > other.pImpl->_fd; }

int FileDescriptor::operator()() const { return pImpl->_fd; }

int FileDescriptor::operator()(int new_fd) {
	pImpl->_fd = new_fd;
	return new_fd;
}

int FileDescriptor::set_nonblocking() {
	int flags = fcntl(pImpl->_fd, F_GETFL, 0);
	if(flags < 0) { return -1; }
	if(fcntl(pImpl->_fd, F_SETFL, flags | O_NONBLOCK) < 0) { return -1; }
	return 0;
}

int FileDescriptor::set_blocking() {
	int flags = fcntl(pImpl->_fd, F_GETFL, 0);
	if(flags < 0) return -1;
	return fcntl(pImpl->_fd, F_SETFL, flags & ~O_NONBLOCK);
}
