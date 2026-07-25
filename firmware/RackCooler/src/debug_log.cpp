#include "debug_log.h"

#include <cstdarg>
#include <cstdio>

namespace DebugLog {

void begin() {
  if (Config::DEBUG_ENABLED) {
    Serial.begin(Config::DEBUG_BAUDRATE);
  }
}

void log(const char* category, const char* message) {
  if (!Config::DEBUG_ENABLED) {
    return;
  }

  Serial.print("[");
  Serial.print(category);
  Serial.print("] ");
  Serial.println(message);
}

void log(const char* category, const String& message) {
  log(category, message.c_str());
}

void logf(const char* category, const char* format, ...) {
  if (!Config::DEBUG_ENABLED) {
    return;
  }

  char buffer[192];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  log(category, buffer);
}

}  // namespace DebugLog
