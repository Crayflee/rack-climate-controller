#pragma once

#include <Arduino.h>

#include "config.h"

namespace DebugLog {

void begin();
void log(const char* category, const char* message);
void log(const char* category, const String& message);
void logf(const char* category, const char* format, ...);

}  // namespace DebugLog

#define debugLog(flag, category, message)    \
  do {                                       \
    if (Config::DEBUG_ENABLED && Config::flag) { \
      DebugLog::log(category, message);      \
    }                                        \
  } while (false)

#define debugLogf(flag, category, format, ...) \
  do {                                         \
    if (Config::DEBUG_ENABLED && Config::flag) { \
      DebugLog::logf(category, format, ##__VA_ARGS__);     \
    }                                          \
  } while (false)
