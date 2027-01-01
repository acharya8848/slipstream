#include <memory>
#include <spdlog/common.h>
#include <spdlog/logger.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>
#include <string>

#include "logger/logger.hpp"

namespace SlipStreamLogger {

struct Logger::LoggerPrivate {
	/**
	 * List of all sinks
	 */
	std::vector<std::shared_ptr<spdlog::sinks::sink>> sinks;

	LoggerPrivate() {
		// Reserve necessary size upfront
		sinks.reserve(2);

		// Create and register sinks
		// Console sink ( >= warning) [0]
		auto console_color_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
#ifdef DEBUG
		console_color_sink->set_level(spdlog::level::trace);
#else
		console_color_sink->set_level(spdlog::level::warn);
#endif
		console_color_sink->set_pattern("[slipstream] [%^%l%$] %v");
		sinks.push_back(console_color_sink);
		// File sink (everything) [1]
		auto universal_file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>("logs/slipstream.txt", true);
		universal_file_sink->set_level(spdlog::level::trace);
		sinks.push_back(universal_file_sink);
	}
};

spdlog::logger Logger::new_logger(std::string logger_name) { return spdlog::logger{logger_name, pImpl->sinks.begin(), pImpl->sinks.end()}; }

Logger::Logger() : pImpl{std::make_unique<LoggerPrivate>()} {}
Logger::~Logger() {}

}; // namespace SlipStreamLogger
