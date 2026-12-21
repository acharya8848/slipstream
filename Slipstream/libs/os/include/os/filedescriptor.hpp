#pragma once

#include <memory>

class FileDescriptor {
  public:
	/**
	 * Constructor
	 */
	explicit FileDescriptor(int);

	/**
	 * Move constructor
	 */
	FileDescriptor(FileDescriptor &&);

	/**
	 * Move assignment
	 */
	FileDescriptor &operator=(FileDescriptor &&);

	/**
	 * Destructor
	 */
	~FileDescriptor();

	/**
	 * Coparison operators
	 */
	bool operator<(const FileDescriptor &) const;
	bool operator>(const FileDescriptor &) const;
	/**
	 * Retrieve the integer file descriptor
	 */
	int operator()() const;

	/**
	 * Setter for the integer file descriptor
	 * Also returns the provided integer
	 */
	int operator()(int);

	/**
	 * Set the file descriptor to non-blocking mode.
	 * Returns 0 on success, -1 on error.
	 */
	int set_nonblocking();

	/**
	 * Set the file descriptor to blocking mode.
	 * Returns 0 on success, -1 on error.
	 */
	int set_blocking();

  private:
	// Hide OS interactions
	struct FileDescriptorPrivate;
	std::unique_ptr<FileDescriptorPrivate> pImpl;
};
