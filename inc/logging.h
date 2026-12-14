#pragma once

#include "NanoLogCpp17.h"

#include <string>

#define ALF_LOG_DEBUG(fmt, ...) NANO_LOG(DEBUG, fmt __VA_OPT__(,) __VA_ARGS__)
#define ALF_LOG_INFO(fmt, ...)  NANO_LOG(NOTICE, fmt __VA_OPT__(,) __VA_ARGS__)
#define ALF_LOG_WARN(fmt, ...)  NANO_LOG(WARNING, fmt __VA_OPT__(,) __VA_ARGS__)
#define ALF_LOG_ERROR(fmt, ...) NANO_LOG(ERROR, fmt __VA_OPT__(,) __VA_ARGS__)

namespace logging
{

inline constexpr const char* DefaultLogFile = "alfipbus.log";

inline void init(const std::string& filename = "", bool verbose = false)
{
  const std::string logPath = filename.empty() ? DefaultLogFile : filename;
  NanoLog::setLogFile(logPath.c_str());
  NanoLog::setLogLevel(verbose ? NanoLog::DEBUG : NanoLog::NOTICE);
  NanoLog::preallocate();

  ALF_LOG_DEBUG("Debug log mode enabled");
}

inline void sync()
{
  NanoLog::sync();
}

} // namespace logging
