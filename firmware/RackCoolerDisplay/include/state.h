#pragma once

#include <Arduino.h>

enum class OperationMode {
    AUTO,
    SILENT,
    PERFORMANCE,
    MANUAL,
    EMERGENCY,
    UNKNOWN
};

enum class AlarmType {
    NONE,
    SENSOR_FAILURE,
    FAN_FAILURE,
    RACK_CRITICAL,
    BOX_CRITICAL,
    UNKNOWN
};

enum class ScreenId {
    DASHBOARD,
    SENSORS,
    FANS,
    MODES,
    ALARMS,
    DEBUG_VIEW,
    TOUCH_CAL,
    UART_MONITOR
};

struct ClimateStatus {
    bool valid = false;
    unsigned long lastUpdateMs = 0;

    OperationMode mode = OperationMode::UNKNOWN;
    AlarmType alarmType = AlarmType::NONE;
    bool alarm = false;
    bool buzzerMuted = false;

    float rackTop = NAN;
    float rackMid = NAN;
    float rackBottom = NAN;
    float topSpace = NAN;
    float room = NAN;
    float box = NAN;

    float rhTop = NAN;
    float rhMid = NAN;
    float rhBottom = NAN;
    float rhTopSpace = NAN;
    float rhRoom = NAN;

    int fanPwm = -1;
    int fanRpm = -1;
    int boxFanPwm = -1;

    String error;
};

struct UiState {
    ScreenId currentScreen = ScreenId::DASHBOARD;
    bool needsRedraw = true;
    int manualFanPwm = 50;
    bool buzzerMuted = false;
};

const char* operationModeLabel(OperationMode mode);
const char* operationModeToProtocol(OperationMode mode);
OperationMode operationModeFromString(const char* value);

const char* alarmTypeLabel(AlarmType type);
AlarmType alarmTypeFromString(const char* value);

const char* screenLabel(ScreenId screen);

bool isStatusValueValid(float value);
