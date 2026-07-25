#include "config.h"

namespace Config {

const char* const SHT_SENSOR_NAMES[SHT_SENSOR_COUNT] = {
    "Rack Top",
    "Rack Mid",
    "Rack Bottom",
    "Top Space",
    "Room",
};

const char* const SHT_SENSOR_KEYS[SHT_SENSOR_COUNT] = {
    "rack_top",
    "rack_mid",
    "rack_bottom",
    "topspace",
    "room",
};

const char* const BOX_SENSOR_NAME = "Control Box";
const char* const BOX_SENSOR_KEY = "box";

const float AUTO_BOUNDARIES_C[4] = {25.0f, 28.0f, 31.0f, 35.0f};
const uint8_t AUTO_OUTPUTS_PERCENT[5] = {20, 35, 55, 75, 100};

const float SILENT_BOUNDARIES_C[4] = {27.0f, 30.0f, 33.0f, 35.0f};
const uint8_t SILENT_OUTPUTS_PERCENT[5] = {0, 20, 35, 60, 100};

const float PERFORMANCE_BOUNDARIES_C[4] = {25.0f, 28.0f, 31.0f, 35.0f};
const uint8_t PERFORMANCE_OUTPUTS_PERCENT[5] = {35, 50, 70, 90, 100};

const float BOX_FAN_BOUNDARIES_C[3] = {35.0f, 42.0f, 50.0f};
const uint8_t BOX_FAN_OUTPUTS_PERCENT[4] = {0, 40, 70, 100};

const char* modeToString(OperationMode mode) {
  switch (mode) {
    case OperationMode::Auto:
      return "auto";
    case OperationMode::Silent:
      return "silent";
    case OperationMode::Performance:
      return "performance";
    case OperationMode::Manual:
      return "manual";
    case OperationMode::Emergency:
      return "emergency";
  }

  return "auto";
}

const char* modeToLabel(OperationMode mode) {
  switch (mode) {
    case OperationMode::Auto:
      return "AUTO";
    case OperationMode::Silent:
      return "SILENT";
    case OperationMode::Performance:
      return "PERFORMANCE";
    case OperationMode::Manual:
      return "MANUAL";
    case OperationMode::Emergency:
      return "EMERGENCY";
  }

  return "AUTO";
}

const char* alarmToString(AlarmType type) {
  switch (type) {
    case AlarmType::None:
      return "none";
    case AlarmType::Warning:
      return "warning";
    case AlarmType::RackCritical:
      return "rack_critical";
    case AlarmType::BoxCritical:
      return "box_critical";
    case AlarmType::SensorFailure:
      return "sensor_failure";
    case AlarmType::FanFailure:
      return "fan_failure";
  }

  return "none";
}

const char* alarmToLabel(AlarmType type) {
  switch (type) {
    case AlarmType::None:
      return "NONE";
    case AlarmType::Warning:
      return "WARNING";
    case AlarmType::RackCritical:
      return "RACK_CRITICAL";
    case AlarmType::BoxCritical:
      return "BOX_CRITICAL";
    case AlarmType::SensorFailure:
      return "SENSOR_FAILURE";
    case AlarmType::FanFailure:
      return "FAN_FAILURE";
  }

  return "NONE";
}

const char* sensorErrorToString(SensorErrorReason reason) {
  switch (reason) {
    case SensorErrorReason::Ok:
      return "OK";
    case SensorErrorReason::TcaSelectFailed:
      return "TCA_SELECT_FAILED";
    case SensorErrorReason::Sht31BeginFailed:
      return "SHT31_BEGIN_FAILED";
    case SensorErrorReason::ReadNan:
      return "READ_NAN";
    case SensorErrorReason::TempOutOfRange:
      return "TEMP_OUT_OF_RANGE";
    case SensorErrorReason::HumidityOutOfRange:
      return "HUMIDITY_OUT_OF_RANGE";
    case SensorErrorReason::Ds18b20Disconnected:
      return "DS18B20_DISCONNECTED";
    case SensorErrorReason::Ds18b20ReadFailed:
      return "DS18B20_READ_FAILED";
  }

  return "OK";
}

bool tryParseMode(const String& value, OperationMode& mode) {
  if (value.equalsIgnoreCase("auto")) {
    mode = OperationMode::Auto;
    return true;
  }

  if (value.equalsIgnoreCase("silent")) {
    mode = OperationMode::Silent;
    return true;
  }

  if (value.equalsIgnoreCase("performance")) {
    mode = OperationMode::Performance;
    return true;
  }

  if (value.equalsIgnoreCase("manual")) {
    mode = OperationMode::Manual;
    return true;
  }

  if (value.equalsIgnoreCase("emergency")) {
    mode = OperationMode::Emergency;
    return true;
  }

  return false;
}

uint8_t clampPercent(int value) {
  if (value <= 0) {
    return 0;
  }

  if (value >= 100) {
    return 100;
  }

  return static_cast<uint8_t>(value);
}

}  // namespace Config
