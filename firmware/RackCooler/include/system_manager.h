#pragma once

#include <Preferences.h>

#include "alarm_manager.h"
#include "communication.h"
#include "config.h"
#include "fan_controller.h"
#include "sensors.h"
#include "state.h"

class SystemManager {
 public:
  void begin();
  void update();

 private:
  static constexpr uint8_t kTrackedSensorCount = Config::SHT_SENSOR_COUNT + 1;

  void initializeSensorMetadata();
  void loadSettings();
  void persistSettingsIfNeeded();
  void applyPendingCommands();
  void updateBootSequence();
  void updateSensorFailureDebounce();
  void refreshControlTemperature();
  void refreshEffectiveMode();
  bool hasSensorFailure() const;
  bool isSensorCritical() const;
  void logBootSummary() const;
  void logStateTransitions();
  String buildInvalidSensorSummary() const;
  String buildEmergencyReasonSummary() const;

  SystemState m_state;
  SensorManager m_sensors;
  FanController m_fans;
  AlarmManager m_alarms;
  CommunicationManager m_comm;
  Preferences m_preferences;

  uint32_t m_lastSensorUpdateMs = 0;
  uint32_t m_lastFanUpdateMs = 0;
  uint32_t m_lastAlarmUpdateMs = 0;
  uint32_t m_bootStartedMs = 0;
  uint8_t m_sensorFailureCounts[kTrackedSensorCount] = {};
  bool m_sensorFailureActive = false;
  bool m_settingsDirty = false;
  bool m_stateTrackingInitialized = false;
  OperationMode m_lastSelectedMode = OperationMode::Auto;
  OperationMode m_lastEffectiveMode = OperationMode::Auto;
  bool m_lastSensorFailure = false;
  bool m_lastFanFailure = false;
  bool m_lastForceEmergency = false;
};
