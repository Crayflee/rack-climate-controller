#pragma once

#include "state.h"

class CommunicationManager {
 public:
  void begin();
  void update(SystemState& state);

 private:
  void processIncoming(SystemState& state);
  void handleLine(const String& line, SystemState& state);
  void sendStatus(const SystemState& state);

  uint32_t m_lastStatusMs = 0;
  String m_rxBuffer;
  bool m_discardingLine = false;
};
