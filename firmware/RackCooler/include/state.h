#pragma once

#include <Arduino.h>

enum class OperationMode : uint8_t {
  Auto,
  Silent,
  Performance,
  Manual,
  Emergency,
};

enum class AlarmType : uint8_t {
  None,
  Warning,
  RackCritical,
  BoxCritical,
  SensorFailure,
  FanFailure,
};

enum class BuzzerCommand : uint8_t {
  None,
  Mute,
  Unmute,
};

enum class SensorErrorReason : uint8_t {
  Ok,
  TcaSelectFailed,
  Sht31BeginFailed,
  ReadNan,
  TempOutOfRange,
  HumidityOutOfRange,
  Ds18b20Disconnected,
  Ds18b20ReadFailed,
};

struct SensorState {
  const char* name = "";
  const char* jsonKey = "";
  uint8_t tcaChannel = 0xFF;
  float temperature = NAN;
  float humidity = NAN;
  bool valid = false;
  bool connected = false;
  bool hasHumidity = true;
  SensorErrorReason errorReason = SensorErrorReason::Ok;
  uint32_t lastUpdateMs = 0;
};

struct FanState {
  uint8_t mainRequestedPwmPercent = 0;
  uint8_t mainPwmPercent = 0;
  uint8_t mainInvertedHardwarePercent = 100;
  uint16_t mainRawLedcDuty = 0;
  uint8_t boxPwmPercent = 0;
  uint32_t rpm = 0;
  bool failure = false;
  bool failureTimerActive = false;
  const char* mainCurveName = "INIT";
  const char* boxCurveName = "INIT";
  uint32_t commandAboveThresholdSinceMs = 0;
};

struct AlarmState {
  bool active = false;
  bool critical = false;
  bool muted = false;
  AlarmType type = AlarmType::None;
  uint32_t muteUntilMs = 0;
  bool rackCritical = false;
  bool boxCritical = false;
  bool sensorFailure = false;
  bool fanFailure = false;
};

struct PendingCommand {
  bool hasMode = false;
  OperationMode mode = OperationMode::Auto;
  bool hasManualPwm = false;
  uint8_t manualPwm = 0;
  BuzzerCommand buzzer = BuzzerCommand::None;
};

struct SystemState {
  OperationMode selectedMode = OperationMode::Auto;
  OperationMode effectiveMode = OperationMode::Auto;
  uint8_t manualFanPwm = 50;

  SensorState rackTop;
  SensorState rackMid;
  SensorState rackBottom;
  SensorState topSpace;
  SensorState room;
  SensorState box;

  float controlTemp = NAN;

  FanState fans;
  AlarmState alarms;
  PendingCommand pendingCommand;

  bool forceEmergency = false;
  bool bootSequenceActive = true;
  uint32_t nowMs = 0;
  String errorMessage;
};
