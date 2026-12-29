#pragma once

#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <string>
#include <vector>

#define ALF_LOG_DEBUG(...) spdlog::debug(__VA_ARGS__)
#define ALF_LOG_INFO(...)  spdlog::info(__VA_ARGS__)
#define ALF_LOG_WARN(...)  spdlog::warn(__VA_ARGS__)
#define ALF_LOG_ERROR(...) spdlog::error(__VA_ARGS__)

namespace logging
{

inline void init(const std::string& filename = "", bool verbose = false)
{
  std::vector<spdlog::sink_ptr> sinks;
  sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());

  if (!filename.empty()) {
    sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(filename));
  }

  auto logger = std::make_shared<spdlog::logger>("alfipbus", sinks.begin(), sinks.end());
  logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [t:%t] %v");
  logger->set_level(verbose ? spdlog::level::debug : spdlog::level::info);
  logger->flush_on(spdlog::level::warn);

  spdlog::set_default_logger(logger);

  ALF_LOG_DEBUG("Debug log mode enabled");
}

inline void sync()
{
  if (auto logger = spdlog::default_logger()) {
    logger->flush();
  }
  spdlog::shutdown();
}

} // namespace logging
