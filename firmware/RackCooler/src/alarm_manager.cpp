#include "alarm_manager.h"

#include <cmath>

#include "config.h"
#include "debug_log.h"

void AlarmManager::begin() {
  pinMode(Config::PIN_BUZZER, OUTPUT);
  setBuzzer(false);
}

void AlarmManager::update(SystemState& state) {
  applyPendingBuzzerCommand(state);
  evaluateAlarms(state);
  updateBuzzer(state);
}

void AlarmManager::playBootTest(uint32_t nowMs) {
  m_bootTestUntilMs = nowMs + Config::BOOT_BUZZER_DURATION_MS;
  debugLog(DEBUG_BOOT, "BOOT", "Buzzer test started");
}

void AlarmManager::applyPendingBuzzerCommand(SystemState& state) {
  switch (state.pendingCommand.buzzer) {
    case BuzzerCommand::None:
      return;
    case BuzzerCommand::Mute:
      state.alarms.muted = true;
      state.alarms.muteUntilMs = state.nowMs + Config::BUZZER_MUTE_DURATION_MS;
      debugLogf(DEBUG_ALARMS, "ALARM", "Mute enabled until=%lu", static_cast<unsigned long>(state.alarms.muteUntilMs));
      break;
    case BuzzerCommand::Unmute:
      state.alarms.muted = false;
      state.alarms.muteUntilMs = 0;
      debugLog(DEBUG_ALARMS, "ALARM", "Mute cleared by command");
      break;
  }

  state.pendingCommand.buzzer = BuzzerCommand::None;
}

void AlarmManager::evaluateAlarms(SystemState& state) {
  const uint32_t previousSignature = m_lastAlarmSignature;
  const AlarmType previousType = m_lastLoggedAlarmType;

  state.alarms.rackCritical = !std::isnan(state.controlTemp) && state.controlTemp >= Config::RACK_CRITICAL_TEMP_C;
  state.alarms.boxCritical = state.box.valid && state.box.temperature >= Config::BOX_CRITICAL_TEMP_C;

  state.alarms.active = false;
  state.alarms.critical = false;
  state.alarms.type = AlarmType::None;
  state.errorMessage = "";

  if (state.alarms.sensorFailure) {
    state.alarms.active = true;
    state.alarms.critical = true;
    state.alarms.type = AlarmType::SensorFailure;
    state.errorMessage = "sensor_failure";
  } else if (state.alarms.fanFailure) {
    state.alarms.active = true;
    state.alarms.critical = true;
    state.alarms.type = AlarmType::FanFailure;
    state.errorMessage = "fan_failure";
  } else if (state.alarms.rackCritical) {
    state.alarms.active = true;
    state.alarms.critical = true;
    state.alarms.type = AlarmType::RackCritical;
    state.errorMessage = "rack_critical";
  } else if (state.alarms.boxCritical) {
    state.alarms.active = true;
    state.alarms.critical = true;
    state.alarms.type = AlarmType::BoxCritical;
    state.errorMessage = "box_critical";
  }

  const uint32_t signature = buildAlarmSignature(state);

  if (signature != 0 && signature != previousSignature) {
    if (state.alarms.muted) {
      debugLog(DEBUG_ALARMS, "ALARM", "New alarm cleared active mute");
    }
    state.alarms.muted = false;
    state.alarms.muteUntilMs = 0;
  }

  if (state.alarms.muted && state.alarms.muteUntilMs > 0 && state.nowMs >= state.alarms.muteUntilMs) {
    state.alarms.muted = false;
    state.alarms.muteUntilMs = 0;
    debugLog(DEBUG_ALARMS, "ALARM", "Mute expired");
  }

  if (signature == 0 && previousSignature != 0) {
    debugLogf(DEBUG_ALARMS, "ALARM", "Alarm cleared previous=%s", Config::alarmToLabel(previousType));
  } else if (signature != 0 && previousSignature == 0) {
    debugLogf(DEBUG_ALARMS, "ALARM", "New alarm type=%s", Config::alarmToLabel(state.alarms.type));
  } else if (signature != previousSignature || state.alarms.type != previousType) {
    debugLogf(DEBUG_ALARMS, "ALARM", "Alarm changed type=%s", Config::alarmToLabel(state.alarms.type));
  }

  m_lastAlarmSignature = signature;
}

void AlarmManager::updateBuzzer(SystemState& state) {
  BuzzerPattern pattern = BuzzerPattern::Off;

  if (state.bootSequenceActive && state.nowMs < m_bootTestUntilMs) {
    pattern = BuzzerPattern::BootTest;
    setBuzzer(true);
  } else if (!state.alarms.active || state.alarms.muted) {
    pattern = BuzzerPattern::Off;
    setBuzzer(false);
  } else {
    pattern = resolvePattern(state);
    const uint32_t cycleMs =
        pattern == BuzzerPattern::Warning ? Config::WARNING_PATTERN_INTERVAL_MS : Config::CRITICAL_PATTERN_INTERVAL_MS;
    const uint32_t cyclePosition = cycleMs == 0 ? 0 : (state.nowMs % cycleMs);

    if (pattern == BuzzerPattern::Warning) {
      setBuzzer(cyclePosition < Config::BUZZER_SHORT_BEEP_MS);
    } else if (pattern == BuzzerPattern::Critical) {
      const uint32_t first = Config::BUZZER_SHORT_BEEP_MS;
      const uint32_t second = first + Config::BUZZER_SHORT_PAUSE_MS + Config::BUZZER_SHORT_BEEP_MS;
      const uint32_t third =
          second + Config::BUZZER_SHORT_PAUSE_MS + Config::BUZZER_SHORT_BEEP_MS;

      const bool enabled =
          cyclePosition < Config::BUZZER_SHORT_BEEP_MS ||
          (cyclePosition >= (first + Config::BUZZER_SHORT_PAUSE_MS) && cyclePosition < second) ||
          (cyclePosition >= (second + Config::BUZZER_SHORT_PAUSE_MS) && cyclePosition < third);

      setBuzzer(enabled);
    } else {
      setBuzzer(false);
    }
  }

  if (m_lastLoggedSummarySignature != m_lastAlarmSignature ||
      m_lastLoggedAlarmType != state.alarms.type ||
      m_lastLoggedMuted != state.alarms.muted ||
      m_lastLoggedPattern != pattern) {
    debugLogf(
        DEBUG_ALARMS,
        "ALARM",
        "sensor_failure=%s fan_failure=%s rack_critical=%s box_critical=%s active=%s muted=%s pattern=%s",
        state.alarms.sensorFailure ? "true" : "false",
        state.alarms.fanFailure ? "true" : "false",
        state.alarms.rackCritical ? "true" : "false",
        state.alarms.boxCritical ? "true" : "false",
        Config::alarmToLabel(state.alarms.type),
        state.alarms.muted ? "true" : "false",
        patternToString(pattern));
  }

  m_lastLoggedSummarySignature = m_lastAlarmSignature;
  m_lastLoggedAlarmType = state.alarms.type;
  m_lastLoggedMuted = state.alarms.muted;
  m_lastLoggedPattern = pattern;
}

void AlarmManager::setBuzzer(bool enabled) {
  if (m_buzzerOn == enabled) {
    return;
  }

  digitalWrite(Config::PIN_BUZZER, enabled ? HIGH : LOW);
  m_buzzerOn = enabled;
}

uint32_t AlarmManager::buildAlarmSignature(const SystemState& state) const {
  uint32_t signature = 0;

  if (state.alarms.rackCritical) {
    signature |= 1U << 0;
  }

  if (state.alarms.boxCritical) {
    signature |= 1U << 1;
  }

  if (state.alarms.sensorFailure) {
    signature |= 1U << 2;
  }

  if (state.alarms.fanFailure) {
    signature |= 1U << 3;
  }

  return signature;
}

AlarmManager::BuzzerPattern AlarmManager::resolvePattern(const SystemState& state) const {
  if (!state.alarms.active) {
    return BuzzerPattern::Off;
  }

  if (state.alarms.critical) {
    return BuzzerPattern::Critical;
  }

  return BuzzerPattern::Warning;
}

const char* AlarmManager::patternToString(BuzzerPattern pattern) const {
  switch (pattern) {
    case BuzzerPattern::Off:
      return "off";
    case BuzzerPattern::BootTest:
      return "boot_test";
    case BuzzerPattern::Warning:
      return "warning";
    case BuzzerPattern::Critical:
      return "critical";
  }

  return "off";
}
