#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "state.h"

struct CommunicationDiagnostics {
    uint32_t rxCharCount = 0;
    uint32_t rxLineCount = 0;
    uint32_t validStatusCount = 0;
    uint32_t jsonParseErrors = 0;
    uint32_t bufferOverflows = 0;
    uint32_t lastRxCharMs = 0;
    String lastError;
    String lastRawLine;
    String rawPrintablePreview;
    String rawLineHistory[3];
};

class CommunicationManager {
public:
    void begin();
    void update();

    const ClimateStatus& getStatus() const;
    const CommunicationDiagnostics& diagnostics() const;

    bool isOffline() const;
    bool hasNewStatus();

    void sendModeCommand(OperationMode mode);
    void sendManualFanCommand(uint8_t percent);
    void sendBuzzerMute();
    void sendBuzzerUnmute();

private:
    bool parseStatus(JsonVariantConst root);
    void handleLine(const String& line);
    void sendJsonLine(JsonDocument& doc);
    void appendRawPrintable(char ch);
    void rememberRawLine(const String& line);
    void setLastError(const String& error);
    String truncatedLine(const String& line) const;

    String rxBuffer_;
    ClimateStatus status_;
    CommunicationDiagnostics diagnostics_;
    bool newStatus_ = false;
    bool discardingLine_ = false;
};
