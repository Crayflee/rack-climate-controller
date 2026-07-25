#include "system_manager.h"

#include <cmath>

#include "config.h"
#include "debug_log.h"

namespace {

bool sensorFailureDebounced(uint8_t failureCount) {
  return failureCount >= Config::SENSOR_FAILURE_TRIGGER_POLLS;
}

void updateSensorFailureCount(const SensorState& sensor, uint8_t& failureCount) {
  if (sensor.valid) {
    failureCount = 0;
    return;
  }

  if (failureCount < 0xFF) {
    ++failureCount;
  }
}

void appendInvalidSensor(String& summary, const SensorState& sensor, uint8_t failureCount) {
  if (!sensorFailureDebounced(failureCount)) {
    return;
  }

  if (!summary.isEmpty()) {
    summary += ", ";
  }

  summary += sensor.name;
  summary += "=";
  summary += Config::sensorErrorToString(sensor.errorReason);
}

}  // namespace

void SystemManager::begin() {
  DebugLog::begin();

  debugLogf(DEBUG_BOOT, "BOOT", "Starting %s v%s", Config::FIRMWARE_NAME, Config::FIRMWARE_VERSION);
  debugLogf(DEBUG_BOOT, "BOOT", "Build %s %s", __DATE__, __TIME__);

  logBootSummary();
  initializeSensorMetadata();
  loadSettings();

  m_sensors.begin();
  m_fans.begin();
  m_alarms.begin();
  m_comm.begin();

  m_state.nowMs = millis();
  m_bootStartedMs = m_state.nowMs;
  m_state.bootSequenceActive = true;
  m_state.effectiveMode = m_state.selectedMode;
  m_state.alarms.muted = false;
  m_state.alarms.muteUntilMs = 0;
  m_state.fans.mainCurveName = "BOOT_TEST";
  m_state.fans.boxCurveName = "BOOT_TEST";

  m_alarms.playBootTest(m_state.nowMs);
  m_fans.setMainFanPwmPercent(100);
  m_fans.setBoxFanPwmPercent(100);

  debugLog(DEBUG_BOOT, "BOOT", "Main fan test 100%");
  debugLog(DEBUG_BOOT, "BOOT", "Box fan test 100%");
  debugLogf(
      DEBUG_BOOT,
      "BOOT",
      "Boot sequence active, target mode after boot=%s",
      Config::modeToLabel(m_state.selectedMode));
}

void SystemManager::update() {
  m_state.nowMs = millis();

  applyPendingCommands();

  if (m_state.nowMs - m_lastSensorUpdateMs >= Config::SENSOR_POLL_INTERVAL_MS) {
    m_sensors.update(m_state);
    updateSensorFailureDebounce();
    refreshControlTemperature();
    m_lastSensorUpdateMs = m_state.nowMs;
  }

  m_state.alarms.sensorFailure = hasSensorFailure();
  m_state.alarms.fanFailure = m_state.fans.failure;

  refreshEffectiveMode();

  if (m_state.bootSequenceActive) {
    updateBootSequence();
  } else if (m_state.nowMs - m_lastFanUpdateMs >= Config::FAN_CONTROL_INTERVAL_MS) {
    m_fans.update(m_state);
    m_state.alarms.fanFailure = m_state.fans.failure;
    refreshEffectiveMode();
    m_lastFanUpdateMs = m_state.nowMs;
  }

  if (m_state.nowMs - m_lastAlarmUpdateMs >= Config::ALARM_CHECK_INTERVAL_MS) {
    m_alarms.update(m_state);
    m_lastAlarmUpdateMs = m_state.nowMs;
  }

  persistSettingsIfNeeded();
  m_comm.update(m_state);
  logStateTransitions();
}

void SystemManager::updateSensorFailureDebounce() {
  updateSensorFailureCount(m_state.rackTop, m_sensorFailureCounts[0]);
  updateSensorFailureCount(m_state.rackMid, m_sensorFailureCounts[1]);
  updateSensorFailureCount(m_state.rackBottom, m_sensorFailureCounts[2]);
  updateSensorFailureCount(m_state.topSpace, m_sensorFailureCounts[3]);
  updateSensorFailureCount(m_state.room, m_sensorFailureCounts[4]);
  updateSensorFailureCount(m_state.box, m_sensorFailureCounts[5]);

  m_sensorFailureActive =
      sensorFailureDebounced(m_sensorFailureCounts[0]) ||
      sensorFailureDebounced(m_sensorFailureCounts[1]) ||
      sensorFailureDebounced(m_sensorFailureCounts[2]) ||
      sensorFailureDebounced(m_sensorFailureCounts[3]) ||
      sensorFailureDebounced(m_sensorFailureCounts[4]) ||
      sensorFailureDebounced(m_sensorFailureCounts[5]);
}

void SystemManager::initializeSensorMetadata() {
  m_state.rackTop.name = Config::SHT_SENSOR_NAMES[0];
  m_state.rackTop.jsonKey = Config::SHT_SENSOR_KEYS[0];
  m_state.rackTop.tcaChannel = 0;
  m_state.rackTop.hasHumidity = true;

  m_state.rackMid.name = Config::SHT_SENSOR_NAMES[1];
  m_state.rackMid.jsonKey = Config::SHT_SENSOR_KEYS[1];
  m_state.rackMid.tcaChannel = 1;
  m_state.rackMid.hasHumidity = true;

  m_state.rackBottom.name = Config::SHT_SENSOR_NAMES[2];
  m_state.rackBottom.jsonKey = Config::SHT_SENSOR_KEYS[2];
  m_state.rackBottom.tcaChannel = 2;
  m_state.rackBottom.hasHumidity = true;

  m_state.topSpace.name = Config::SHT_SENSOR_NAMES[3];
  m_state.topSpace.jsonKey = Config::SHT_SENSOR_KEYS[3];
  m_state.topSpace.tcaChannel = 3;
  m_state.topSpace.hasHumidity = true;

  m_state.room.name = Config::SHT_SENSOR_NAMES[4];
  m_state.room.jsonKey = Config::SHT_SENSOR_KEYS[4];
  m_state.room.tcaChannel = 4;
  m_state.room.hasHumidity = true;

  m_state.box.name = Config::BOX_SENSOR_NAME;
  m_state.box.jsonKey = Config::BOX_SENSOR_KEY;
  m_state.box.tcaChannel = Config::SENSOR_CHANNEL_NONE;
  m_state.box.hasHumidity = false;
}

void SystemManager::loadSettings() {
  m_preferences.begin("climate", false);

  const bool modePresent = m_preferences.isKey("mode");
  debugLogf(DEBUG_BOOT, "BOOT", "NVS mode key present=%s", modePresent ? "true" : "false");

  OperationMode parsedMode = OperationMode::Auto;
  if (modePresent) {
    const String storedMode = m_preferences.getString("mode", "auto");
    if (Config::tryParseMode(storedMode, parsedMode) && parsedMode != OperationMode::Emergency) {
      m_state.selectedMode = parsedMode;
    } else {
      m_state.selectedMode = OperationMode::Auto;
      debugLogf(DEBUG_BOOT, "BOOT", "Invalid stored mode=%s, fallback=AUTO", storedMode.c_str());
    }
  } else {
    m_state.selectedMode = OperationMode::Auto;
    debugLog(DEBUG_BOOT, "BOOT", "No stored mode found, defaulting to AUTO");
  }

  m_state.manualFanPwm = Config::clampPercent(m_preferences.getUChar("manual_pwm", 50));

  debugLogf(
      DEBUG_BOOT,
      "BOOT",
      "Loaded settings mode=%s manual_pwm=%u",
      Config::modeToLabel(m_state.selectedMode),
      m_state.manualFanPwm);
}

void SystemManager::persistSettingsIfNeeded() {
  if (!m_settingsDirty) {
    return;
  }

  m_preferences.putString("mode", Config::modeToString(m_state.selectedMode));
  m_preferences.putUChar("manual_pwm", m_state.manualFanPwm);
  m_settingsDirty = false;

  debugLogf(
      DEBUG_STATE,
      "STATE",
      "Persisted settings mode=%s manual_pwm=%u",
      Config::modeToLabel(m_state.selectedMode),
      m_state.manualFanPwm);
}

void SystemManager::applyPendingCommands() {
  if (m_state.pendingCommand.hasMode) {
    if (m_state.selectedMode != m_state.pendingCommand.mode) {
      m_state.selectedMode = m_state.pendingCommand.mode;
      m_settingsDirty = true;
    }
    m_state.pendingCommand.hasMode = false;
  }

  if (m_state.pendingCommand.hasManualPwm) {
    const uint8_t clamped = Config::clampPercent(m_state.pendingCommand.manualPwm);
    if (m_state.manualFanPwm != clamped) {
      m_state.manualFanPwm = clamped;
      m_settingsDirty = true;
    }
    m_state.pendingCommand.hasManualPwm = false;
  }
}

void SystemManager::updateBootSequence() {
  const uint32_t elapsedMs = m_state.nowMs - m_bootStartedMs;

  m_fans.setMainFanPwmPercent(100);
  m_state.fans.mainPwmPercent = 100;

  if (elapsedMs < Config::BOOT_BOX_FAN_DURATION_MS) {
    m_fans.setBoxFanPwmPercent(100);
    m_state.fans.boxPwmPercent = 100;
  } else {
    m_fans.setBoxFanPwmPercent(0);
    m_state.fans.boxPwmPercent = 0;
  }

  if (elapsedMs >= Config::BOOT_MAIN_FAN_DURATION_MS) {
    m_state.bootSequenceActive = false;
    m_lastFanUpdateMs = m_state.nowMs - Config::FAN_CONTROL_INTERVAL_MS;
    debugLogf(
        DEBUG_BOOT,
        "BOOT",
        "Boot sequence complete, entering mode=%s",
        Config::modeToLabel(m_state.selectedMode));
  }
}

void SystemManager::refreshControlTemperature() {
  float controlTemp = NAN;

  if (m_state.rackTop.valid) {
    controlTemp = m_state.rackTop.temperature;
  }

  if (m_state.rackMid.valid && (std::isnan(controlTemp) || m_state.rackMid.temperature > controlTemp)) {
    controlTemp = m_state.rackMid.temperature;
  }

  if (m_state.rackBottom.valid && (std::isnan(controlTemp) || m_state.rackBottom.temperature > controlTemp)) {
    controlTemp = m_state.rackBottom.temperature;
  }

  m_state.controlTemp = controlTemp;
}

void SystemManager::refreshEffectiveMode() {
  m_state.forceEmergency =
      isSensorCritical() ||
      (!std::isnan(m_state.controlTemp) && m_state.controlTemp >= Config::RACK_CRITICAL_TEMP_C) ||
      (m_state.box.valid && m_state.box.temperature >= Config::BOX_CRITICAL_TEMP_C) ||
      m_state.fans.failure;

  m_state.effectiveMode = m_state.forceEmergency ? OperationMode::Emergency : m_state.selectedMode;
}

bool SystemManager::hasSensorFailure() const {
  return m_sensorFailureActive;
}

bool SystemManager::isSensorCritical() const {
  return hasSensorFailure();
}

void SystemManager::logBootSummary() const {
  const String chipModel = ESP.getChipModel();

  debugLogf(
      DEBUG_BOOT,
      "BOOT",
      "ESP chip=%s rev=%u cpu=%uMHz cores=%u flash=%lu heap=%lu",
      chipModel.c_str(),
      static_cast<unsigned>(ESP.getChipRevision()),
      static_cast<unsigned>(ESP.getCpuFreqMHz()),
      static_cast<unsigned>(ESP.getChipCores()),
      static_cast<unsigned long>(ESP.getFlashChipSize()),
      static_cast<unsigned long>(ESP.getFreeHeap()));

  debugLog(DEBUG_BOOT, "BOOT", "Pinout summary:");
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u Fan Tach", Config::PIN_FAN_TACH);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u Fan PWM", Config::PIN_FAN_PWM);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u Buzzer", Config::PIN_BUZZER);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u Control Box Fan", Config::PIN_BOX_FAN);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u I2C SDA", Config::PIN_I2C_SDA);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u I2C SCL", Config::PIN_I2C_SCL);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u DS18B20", Config::PIN_ONE_WIRE);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u UART2 TX -> ESP1 RX", Config::PIN_UART_TX);
  debugLogf(DEBUG_BOOT, "BOOT", "GPIO%u UART2 RX <- ESP1 TX", Config::PIN_UART_RX);
}

void SystemManager::logStateTransitions() {
  if (!m_stateTrackingInitialized) {
    m_lastSelectedMode = m_state.selectedMode;
    m_lastEffectiveMode = m_state.effectiveMode;
    m_lastSensorFailure = m_state.alarms.sensorFailure;
    m_lastFanFailure = m_state.alarms.fanFailure;
    m_lastForceEmergency = m_state.forceEmergency;
    m_stateTrackingInitialized = true;

    debugLogf(
        DEBUG_STATE,
        "STATE",
        "Initial selected=%s effective=%s emergency=%s",
        Config::modeToLabel(m_state.selectedMode),
        Config::modeToLabel(m_state.effectiveMode),
        m_state.forceEmergency ? "true" : "false");
    return;
  }

  if (m_lastSelectedMode != m_state.selectedMode) {
    debugLogf(
        DEBUG_STATE,
        "STATE",
        "Selected mode changed %s -> %s",
        Config::modeToLabel(m_lastSelectedMode),
        Config::modeToLabel(m_state.selectedMode));
  }

  if (m_lastEffectiveMode != m_state.effectiveMode) {
    if (m_state.effectiveMode == OperationMode::Emergency) {
      debugLogf(
          DEBUG_STATE,
          "STATE",
          "Entering EMERGENCY reason=%s",
          buildEmergencyReasonSummary().c_str());
    } else if (m_lastEffectiveMode == OperationMode::Emergency) {
      debugLogf(
          DEBUG_STATE,
          "STATE",
          "Leaving EMERGENCY -> %s",
          Config::modeToLabel(m_state.effectiveMode));
    } else {
      debugLogf(
          DEBUG_STATE,
          "STATE",
          "Effective mode changed %s -> %s",
          Config::modeToLabel(m_lastEffectiveMode),
          Config::modeToLabel(m_state.effectiveMode));
    }
  }

  if (m_lastSensorFailure != m_state.alarms.sensorFailure) {
    if (m_state.alarms.sensorFailure) {
      debugLogf(
          DEBUG_STATE,
          "STATE",
          "Sensor failure active: %s",
          buildInvalidSensorSummary().c_str());
    } else {
      debugLog(DEBUG_STATE, "STATE", "Sensor failure cleared");
    }
  }

  if (m_lastFanFailure != m_state.alarms.fanFailure) {
    debugLogf(
        DEBUG_STATE,
        "STATE",
        "Fan failure %s",
        m_state.alarms.fanFailure ? "active" : "cleared");
  }

  if (m_lastForceEmergency != m_state.forceEmergency) {
    debugLogf(
        DEBUG_STATE,
        "STATE",
        "forceEmergency=%s",
        m_state.forceEmergency ? "true" : "false");
  }

  m_lastSelectedMode = m_state.selectedMode;
  m_lastEffectiveMode = m_state.effectiveMode;
  m_lastSensorFailure = m_state.alarms.sensorFailure;
  m_lastFanFailure = m_state.alarms.fanFailure;
  m_lastForceEmergency = m_state.forceEmergency;
}

String SystemManager::buildInvalidSensorSummary() const {
  String summary;

  appendInvalidSensor(summary, m_state.rackTop, m_sensorFailureCounts[0]);
  appendInvalidSensor(summary, m_state.rackMid, m_sensorFailureCounts[1]);
  appendInvalidSensor(summary, m_state.rackBottom, m_sensorFailureCounts[2]);
  appendInvalidSensor(summary, m_state.topSpace, m_sensorFailureCounts[3]);
  appendInvalidSensor(summary, m_state.room, m_sensorFailureCounts[4]);
  appendInvalidSensor(summary, m_state.box, m_sensorFailureCounts[5]);

  if (summary.isEmpty()) {
    summary = "none";
  }

  return summary;
}

String SystemManager::buildEmergencyReasonSummary() const {
  String summary;

  if (m_state.alarms.sensorFailure) {
    summary += "sensor_failure";
  }

  if (m_state.alarms.fanFailure) {
    if (!summary.isEmpty()) {
      summary += ",";
    }
    summary += "fan_failure";
  }

  if (!std::isnan(m_state.controlTemp) && m_state.controlTemp >= Config::RACK_CRITICAL_TEMP_C) {
    if (!summary.isEmpty()) {
      summary += ",";
    }
    summary += "rack_critical";
  }

  if (m_state.box.valid && m_state.box.temperature >= Config::BOX_CRITICAL_TEMP_C) {
    if (!summary.isEmpty()) {
      summary += ",";
    }
    summary += "box_critical";
  }

  if (summary.isEmpty()) {
    summary = "unknown";
  }

  return summary;
}
