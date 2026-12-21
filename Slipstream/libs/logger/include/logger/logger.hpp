#pragma once

#include <memory>
#include <spdlog/common.h>
#include <spdlog/logger.h>

namespace SlipStreamLogger {

class Logger {
  public:
	/**
	 * Retrieve the singleton instance
	 */
	static Logger &getInstance() {
		static Logger obj;
		return obj;
	}

  public:
	/**
	 * Destructor
	 */
	~Logger();

	/**
	 * Create a new logger instance
	 * @param logger_name Name for the new logger instance
	 * @returns the new spdlog::logger instance
	 */
	spdlog::logger new_logger(std::string);

  private:
	/**
	 * Creates all necessary sinks
	 */
	Logger();

  private:
	struct LoggerPrivate;
	std::unique_ptr<LoggerPrivate> pImpl;
};
}; // namespace SlipStreamLogger
