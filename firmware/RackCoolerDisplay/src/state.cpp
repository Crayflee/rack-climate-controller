#include "state.h"

#include <cstring>

const char* operationModeLabel(OperationMode mode) {
    switch (mode) {
        case OperationMode::AUTO:
            return "AUTO";
        case OperationMode::SILENT:
            return "SILENT";
        case OperationMode::PERFORMANCE:
            return "PERFORMANCE";
        case OperationMode::MANUAL:
            return "MANUAL";
        case OperationMode::EMERGENCY:
            return "EMERGENCY";
        case OperationMode::UNKNOWN:
        default:
            return "UNKNOWN";
    }
}

const char* operationModeToProtocol(OperationMode mode) {
    switch (mode) {
        case OperationMode::AUTO:
            return "auto";
        case OperationMode::SILENT:
            return "silent";
        case OperationMode::PERFORMANCE:
            return "performance";
        case OperationMode::MANUAL:
            return "manual";
        case OperationMode::EMERGENCY:
            return "emergency";
        case OperationMode::UNKNOWN:
        default:
            return "unknown";
    }
}

OperationMode operationModeFromString(const char* value) {
    if (value == nullptr) {
        return OperationMode::UNKNOWN;
    }
    if (std::strcmp(value, "auto") == 0 || std::strcmp(value, "AUTO") == 0) {
        return OperationMode::AUTO;
    }
    if (std::strcmp(value, "silent") == 0 || std::strcmp(value, "SILENT") == 0) {
        return OperationMode::SILENT;
    }
    if (std::strcmp(value, "performance") == 0 || std::strcmp(value, "PERFORMANCE") == 0) {
        return OperationMode::PERFORMANCE;
    }
    if (std::strcmp(value, "manual") == 0 || std::strcmp(value, "MANUAL") == 0) {
        return OperationMode::MANUAL;
    }
    if (std::strcmp(value, "emergency") == 0 || std::strcmp(value, "EMERGENCY") == 0) {
        return OperationMode::EMERGENCY;
    }
    return OperationMode::UNKNOWN;
}

const char* alarmTypeLabel(AlarmType type) {
    switch (type) {
        case AlarmType::NONE:
            return "none";
        case AlarmType::SENSOR_FAILURE:
            return "sensor_failure";
        case AlarmType::FAN_FAILURE:
            return "fan_failure";
        case AlarmType::RACK_CRITICAL:
            return "rack_critical";
        case AlarmType::BOX_CRITICAL:
            return "box_critical";
        case AlarmType::UNKNOWN:
        default:
            return "unknown";
    }
}

AlarmType alarmTypeFromString(const char* value) {
    if (value == nullptr) {
        return AlarmType::UNKNOWN;
    }
    if (std::strcmp(value, "none") == 0) {
        return AlarmType::NONE;
    }
    if (std::strcmp(value, "sensor_failure") == 0) {
        return AlarmType::SENSOR_FAILURE;
    }
    if (std::strcmp(value, "fan_failure") == 0) {
        return AlarmType::FAN_FAILURE;
    }
    if (std::strcmp(value, "rack_critical") == 0) {
        return AlarmType::RACK_CRITICAL;
    }
    if (std::strcmp(value, "box_critical") == 0) {
        return AlarmType::BOX_CRITICAL;
    }
    return AlarmType::UNKNOWN;
}

const char* screenLabel(ScreenId screen) {
    switch (screen) {
        case ScreenId::DASHBOARD:
            return "Dash";
        case ScreenId::SENSORS:
            return "Sens";
        case ScreenId::FANS:
            return "Fan";
        case ScreenId::MODES:
            return "Mode";
        case ScreenId::ALARMS:
            return "Alarm";
        case ScreenId::DEBUG_VIEW:
            return "Debug";
        case ScreenId::TOUCH_CAL:
            return "Touch";
        case ScreenId::UART_MONITOR:
            return "UART";
        default:
            return "?";
    }
}

bool isStatusValueValid(float value) {
    return !isnan(value);
}
