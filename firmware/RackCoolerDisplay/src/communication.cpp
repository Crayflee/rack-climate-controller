#include "communication.h"

#include <ArduinoJson.h>

#include "config.h"

namespace {

HardwareSerial& climateSerial() {
#if USE_UART0_FOR_CLIMATE
    return Serial;
#else
    return Serial1;
#endif
}

float readFloatOrNan(JsonVariantConst value) {
    if (value.isNull()) {
        return NAN;
    }
    return value.as<float>();
}

int readIntOrDefault(JsonVariantConst value, int defaultValue = -1) {
    if (value.isNull()) {
        return defaultValue;
    }
    return value.as<int>();
}

}  // namespace

void CommunicationManager::begin() {
    rxBuffer_.reserve(Config::kRxBufferLimit);
    diagnostics_.lastError.reserve(64);
    diagnostics_.lastRawLine.reserve(Config::kJsonPreviewLimit);
    diagnostics_.rawPrintablePreview.reserve(Config::kRawMonitorCharLimit);
    for (String& line : diagnostics_.rawLineHistory) {
        line.reserve(Config::kRawMonitorLineLimit);
    }

#if USE_UART0_FOR_CLIMATE
    climateSerial().begin(Config::kClimateBaud);
    Serial.setDebugOutput(false);
#else
    climateSerial().begin(
        Config::kClimateBaud,
        SERIAL_8N1,
        Config::kClimateRxPin,
        Config::kClimateTxPin);
#endif
}

void CommunicationManager::update() {
    while (climateSerial().available() > 0) {
        const char ch = static_cast<char>(climateSerial().read());
        diagnostics_.rxCharCount++;
        diagnostics_.lastRxCharMs = millis();
        appendRawPrintable(ch);

        if (ch == '\r') {
            continue;
        }

        if (discardingLine_) {
            if (ch == '\n') {
                discardingLine_ = false;
            }
            continue;
        }

        if (ch == '\n') {
            if (!rxBuffer_.isEmpty()) {
                diagnostics_.rxLineCount++;
                handleLine(rxBuffer_);
                rxBuffer_.clear();
            }
            continue;
        }

        if (rxBuffer_.length() >= Config::kRxBufferLimit) {
            rxBuffer_.clear();
            discardingLine_ = true;
            diagnostics_.bufferOverflows++;
            setLastError("RX buffer overflow");
            continue;
        }

        rxBuffer_ += ch;
    }
}

const ClimateStatus& CommunicationManager::getStatus() const {
    return status_;
}

const CommunicationDiagnostics& CommunicationManager::diagnostics() const {
    return diagnostics_;
}

bool CommunicationManager::isOffline() const {
    if (!status_.valid) {
        return true;
    }
    return millis() - status_.lastUpdateMs > Config::kStatusTimeoutMs;
}

bool CommunicationManager::hasNewStatus() {
    const bool hadNewStatus = newStatus_;
    newStatus_ = false;
    return hadNewStatus;
}

void CommunicationManager::sendModeCommand(OperationMode mode) {
    if (mode == OperationMode::MANUAL) {
        sendManualFanCommand(Config::kDefaultManualFanPwm);
        return;
    }

    StaticJsonDocument<128> doc;
    doc["type"] = "cmd";
    doc["mode"] = operationModeToProtocol(mode);
    sendJsonLine(doc);
}

void CommunicationManager::sendManualFanCommand(uint8_t percent) {
    StaticJsonDocument<128> doc;
    doc["type"] = "cmd";
    doc["mode"] = "manual";
    doc["fan_pwm"] = percent;
    sendJsonLine(doc);
}

void CommunicationManager::sendBuzzerMute() {
    StaticJsonDocument<96> doc;
    doc["type"] = "cmd";
    doc["buzzer"] = "mute";
    sendJsonLine(doc);
}

void CommunicationManager::sendBuzzerUnmute() {
    StaticJsonDocument<96> doc;
    doc["type"] = "cmd";
    doc["buzzer"] = "unmute";
    sendJsonLine(doc);
}

bool CommunicationManager::parseStatus(JsonVariantConst root) {
    const char* type = root["type"] | "";
    if (strcmp(type, "status") != 0) {
        return false;
    }

    ClimateStatus next;
    next.valid = true;
    next.lastUpdateMs = millis();
    next.mode = operationModeFromString(root["mode"] | "");
    next.alarmType = alarmTypeFromString(root["alarm_type"] | "none");
    next.alarm = root["alarm"] | false;
    next.buzzerMuted = root["buzzer_muted"] | false;

    next.rackTop = readFloatOrNan(root["rack_top"]);
    next.rackMid = readFloatOrNan(root["rack_mid"]);
    next.rackBottom = readFloatOrNan(root["rack_bottom"]);
    next.topSpace = readFloatOrNan(root["topspace"]);
    next.room = readFloatOrNan(root["room"]);
    next.box = readFloatOrNan(root["box"]);

    next.rhTop = readFloatOrNan(root["rh_top"]);
    next.rhMid = readFloatOrNan(root["rh_mid"]);
    next.rhBottom = readFloatOrNan(root["rh_bottom"]);
    next.rhTopSpace = readFloatOrNan(root["rh_topspace"]);
    next.rhRoom = readFloatOrNan(root["rh_room"]);

    next.fanPwm = readIntOrDefault(root["fan_pwm"]);
    next.fanRpm = readIntOrDefault(root["fan_rpm"]);
    next.boxFanPwm = readIntOrDefault(root["boxfan_pwm"]);

    if (!root["error"].isNull()) {
        next.error = String(root["error"].as<const char*>());
    }

    status_ = next;
    diagnostics_.validStatusCount++;
    newStatus_ = true;
    return true;
}

void CommunicationManager::handleLine(const String& line) {
    rememberRawLine(line);

    StaticJsonDocument<768> doc;
    const DeserializationError error = deserializeJson(doc, line);
    if (error) {
        diagnostics_.jsonParseErrors++;
        setLastError(String("JSON parse failed: ") + error.c_str());
        return;
    }

    if (!parseStatus(doc.as<JsonVariantConst>())) {
        setLastError("Ignored non-status JSON line");
    }
}

void CommunicationManager::sendJsonLine(JsonDocument& doc) {
    serializeJson(doc, climateSerial());
    climateSerial().write('\n');
}

void CommunicationManager::appendRawPrintable(char ch) {
    if (ch == '\n') {
        diagnostics_.rawPrintablePreview += '|';
    } else if (isPrintable(static_cast<unsigned char>(ch)) || ch == ' ') {
        diagnostics_.rawPrintablePreview += ch;
    }

    const int overflow = diagnostics_.rawPrintablePreview.length() - static_cast<int>(Config::kRawMonitorCharLimit);
    if (overflow > 0) {
        diagnostics_.rawPrintablePreview.remove(0, overflow);
    }
}

void CommunicationManager::rememberRawLine(const String& line) {
    const String preview = truncatedLine(line);
    diagnostics_.lastRawLine = preview;
    diagnostics_.rawLineHistory[0] = diagnostics_.rawLineHistory[1];
    diagnostics_.rawLineHistory[1] = diagnostics_.rawLineHistory[2];
    diagnostics_.rawLineHistory[2] = preview;
}

void CommunicationManager::setLastError(const String& error) {
    diagnostics_.lastError = error;
}

String CommunicationManager::truncatedLine(const String& line) const {
    if (line.length() <= Config::kJsonPreviewLimit) {
        return line;
    }
    return line.substring(0, Config::kJsonPreviewLimit - 3) + "...";
}
