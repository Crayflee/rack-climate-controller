#pragma once

#include "state.h"

class AlarmManager {
 public:
  void begin();
  void update(SystemState& state);
  void playBootTest(uint32_t nowMs);

 private:
  enum class BuzzerPattern : uint8_t {
    Off,
    BootTest,
    Warning,
    Critical,
  };

  void applyPendingBuzzerCommand(SystemState& state);
  void evaluateAlarms(SystemState& state);
  void updateBuzzer(SystemState& state);
  void setBuzzer(bool enabled);
  uint32_t buildAlarmSignature(const SystemState& state) const;
  BuzzerPattern resolvePattern(const SystemState& state) const;
  const char* patternToString(BuzzerPattern pattern) const;

  uint32_t m_lastAlarmSignature = 0;
  uint32_t m_lastLoggedSummarySignature = 0;
  uint32_t m_bootTestUntilMs = 0;
  bool m_buzzerOn = false;
  AlarmType m_lastLoggedAlarmType = AlarmType::None;
  BuzzerPattern m_lastLoggedPattern = BuzzerPattern::Off;
  bool m_lastLoggedMuted = false;
};
