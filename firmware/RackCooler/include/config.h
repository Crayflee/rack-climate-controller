#pragma once

#include <Arduino.h>

#include "state.h"

namespace Config {

constexpr const char* FIRMWARE_NAME = "Rack Climate Controller ESP2";
constexpr const char* FIRMWARE_VERSION = "0.3.0";

constexpr bool DEBUG_ENABLED = true;
constexpr bool DEBUG_BOOT = false;
constexpr bool DEBUG_SENSORS = true;
constexpr bool DEBUG_I2C = true;
constexpr bool DEBUG_FANS = false;
constexpr bool DEBUG_ALARMS = false;
constexpr bool DEBUG_UART = false;
constexpr bool DEBUG_UART_VERBOSE = false;
constexpr bool DEBUG_STATE = true;
constexpr uint32_t DEBUG_BAUDRATE = 115200;

constexpr uint8_t PIN_FAN_TACH = 34;
constexpr uint8_t PIN_FAN_PWM = 25;
constexpr uint8_t PIN_BUZZER = 27;
constexpr uint8_t PIN_BOX_FAN = 26;
constexpr uint8_t PIN_I2C_SDA = 21;
constexpr uint8_t PIN_I2C_SCL = 22;
constexpr uint8_t PIN_ONE_WIRE = 32;
constexpr uint8_t PIN_UART_TX = 17;
constexpr uint8_t PIN_UART_RX = 16;

constexpr uint8_t MAIN_FAN_PWM_CHANNEL = 0;
constexpr uint8_t BOX_FAN_PWM_CHANNEL = 1;
constexpr uint8_t PWM_RESOLUTION_BITS = 8;
constexpr uint32_t MAIN_FAN_PWM_FREQUENCY_HZ = 25000;
constexpr uint32_t BOX_FAN_PWM_FREQUENCY_HZ = 25000;
constexpr uint16_t PWM_MAX_DUTY = (1U << PWM_RESOLUTION_BITS) - 1U;
constexpr uint8_t TACH_PULSES_PER_REVOLUTION = 2;

constexpr uint8_t TCA9548A_ADDRESS = 0x70;
constexpr uint8_t SHT31_ADDRESS = 0x44;
constexpr uint8_t SHT_SENSOR_COUNT = 5;
constexpr uint8_t SENSOR_CHANNEL_NONE = 0xFF;

constexpr uint32_t I2C_BUS_FREQUENCY_HZ = 50000;
constexpr uint32_t UART_BAUDRATE = 115200;

constexpr uint32_t SENSOR_POLL_INTERVAL_MS = 2000;
constexpr uint32_t FAN_CONTROL_INTERVAL_MS = 1000;
constexpr uint32_t ALARM_CHECK_INTERVAL_MS = 500;
constexpr uint32_t UART_STATUS_INTERVAL_MS = 500;
constexpr uint8_t SENSOR_FAILURE_TRIGGER_POLLS = 2;

constexpr uint32_t BOOT_MAIN_FAN_DURATION_MS = 3000;
constexpr uint32_t BOOT_BOX_FAN_DURATION_MS = 2000;
constexpr uint32_t BOOT_BUZZER_DURATION_MS = 120;

constexpr uint8_t MIN_NORMAL_MAIN_PWM_PERCENT = 20;
constexpr uint8_t FAN_FAILURE_MIN_COMMAND_PERCENT = 25;
constexpr uint32_t FAN_FAILURE_TIMEOUT_MS = 10000;

constexpr float FAN_CURVE_HYSTERESIS_C = 1.5f;
constexpr float BOX_FAN_HYSTERESIS_C = 1.5f;

constexpr float RACK_CRITICAL_TEMP_C = 35.0f;
constexpr float BOX_CRITICAL_TEMP_C = 55.0f;

constexpr float SENSOR_MIN_TEMP_C = -20.0f;
constexpr float SENSOR_MAX_TEMP_C = 85.0f;
constexpr float BOX_SENSOR_MIN_TEMP_C = -20.0f;
constexpr float BOX_SENSOR_MAX_TEMP_C = 100.0f;
constexpr float SENSOR_MIN_HUMIDITY_PERCENT = 0.0f;
constexpr float SENSOR_MAX_HUMIDITY_PERCENT = 100.0f;

constexpr uint32_t BUZZER_MUTE_DURATION_MS = 15UL * 60UL * 1000UL;
constexpr uint32_t WARNING_PATTERN_INTERVAL_MS = 10000;
constexpr uint32_t CRITICAL_PATTERN_INTERVAL_MS = 5000;
constexpr uint32_t BUZZER_SHORT_BEEP_MS = 120;
constexpr uint32_t BUZZER_SHORT_PAUSE_MS = 140;
constexpr uint32_t MAX_UART_LINE_LENGTH = 256;

extern const char* const SHT_SENSOR_NAMES[SHT_SENSOR_COUNT];
extern const char* const SHT_SENSOR_KEYS[SHT_SENSOR_COUNT];
extern const char* const BOX_SENSOR_NAME;
extern const char* const BOX_SENSOR_KEY;

extern const float AUTO_BOUNDARIES_C[4];
extern const uint8_t AUTO_OUTPUTS_PERCENT[5];

extern const float SILENT_BOUNDARIES_C[4];
extern const uint8_t SILENT_OUTPUTS_PERCENT[5];

extern const float PERFORMANCE_BOUNDARIES_C[4];
extern const uint8_t PERFORMANCE_OUTPUTS_PERCENT[5];

extern const float BOX_FAN_BOUNDARIES_C[3];
extern const uint8_t BOX_FAN_OUTPUTS_PERCENT[4];

const char* modeToString(OperationMode mode);
const char* modeToLabel(OperationMode mode);
const char* alarmToString(AlarmType type);
const char* alarmToLabel(AlarmType type);
const char* sensorErrorToString(SensorErrorReason reason);
bool tryParseMode(const String& value, OperationMode& mode);
uint8_t clampPercent(int value);

}  // namespace Config
