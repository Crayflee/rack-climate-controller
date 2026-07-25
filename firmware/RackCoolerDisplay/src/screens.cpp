#include "screens.h"

#include <stdio.h>

#include "config.h"

namespace {

constexpr ScreenId kNavigationScreens[] = {
    ScreenId::DASHBOARD,
    ScreenId::SENSORS,
    ScreenId::FANS,
    ScreenId::MODES,
    ScreenId::ALARMS,
    ScreenId::DEBUG_VIEW,
    ScreenId::TOUCH_CAL,
    ScreenId::UART_MONITOR,
};

constexpr OperationMode kModeButtons[] = {
    OperationMode::AUTO,
    OperationMode::SILENT,
    OperationMode::PERFORMANCE,
    OperationMode::MANUAL,
    OperationMode::EMERGENCY,
};

constexpr int kManualFanButtonDeltas[] = {
    -static_cast<int>(Config::kManualFanStepLarge),
    -static_cast<int>(Config::kManualFanStepSmall),
    static_cast<int>(Config::kManualFanStepSmall),
    static_cast<int>(Config::kManualFanStepLarge),
};

constexpr bool kBuzzerMuteButtons[] = {true, false};

constexpr int kContentX = 0;
constexpr int kContentY = Config::kTopBarHeight;
constexpr int kContentW = Config::kScreenWidth;
constexpr int kContentH = Config::kScreenHeight - Config::kTopBarHeight - Config::kBottomNavHeight;
constexpr int kPad = Config::kContentPadding;
constexpr int kInnerX = kContentX + kPad;
constexpr int kInnerY = kContentY + kPad;
constexpr int kInnerW = kContentW - (kPad * 2);
constexpr int kInnerH = kContentH - (kPad * 2);

constexpr int kHalfGap = 8;
constexpr int kHalfWidth = (kInnerW - kHalfGap) / 2;
constexpr int kMetricHeight = 40;
constexpr int kCompactBoxHeight = 18;
constexpr int kButtonGap = 8;

const char* yesNo(bool value) {
    return value ? "yes" : "no";
}

uint32_t ageSince(unsigned long timestampMs) {
    if (timestampMs == 0) {
        return 0;
    }
    return millis() - timestampMs;
}

String truncateText(const String& text, size_t maxChars) {
    if (text.length() <= maxChars) {
        return text;
    }
    if (maxChars <= 3) {
        return text.substring(0, maxChars);
    }
    return text.substring(0, maxChars - 3) + "...";
}

String formatTemp(float value) {
    if (!isStatusValueValid(value)) {
        return "--.- C";
    }
    return String(value, 1) + " C";
}

String formatHumidity(float value) {
    if (!isStatusValueValid(value)) {
        return "--.- %%";
    }
    return String(value, 1) + " %";
}

String formatPercent(int value) {
    if (value < 0) {
        return "-- %";
    }

    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d %%", value);
    return String(buffer);
}

String formatRpm(int value) {
    if (value < 0) {
        return "-- rpm";
    }

    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d rpm", value);
    return String(buffer);
}

String formatUnsigned(uint32_t value) {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%lu", static_cast<unsigned long>(value));
    return String(buffer);
}

String formatAgeDisplay(uint32_t value) {
    if (value > 9999) {
        return formatUnsigned(value);
    }

    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%04lu", static_cast<unsigned long>(value));
    return String(buffer);
}

String formatSigned(int value) {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d", value);
    return String(buffer);
}

String formatStatusAgeMs(const ClimateStatus& status) {
    if (!status.valid) {
        return "----";
    }
    return formatAgeDisplay(ageSince(status.lastUpdateMs));
}

String formatRxAgeMs(const CommunicationDiagnostics& diagnostics) {
    if (diagnostics.lastRxCharMs == 0) {
        return "----";
    }
    return formatAgeDisplay(ageSince(diagnostics.lastRxCharMs));
}

String formatTouchPair(int x, int y) {
    char buffer[24];
    snprintf(buffer, sizeof(buffer), "%d / %d", x, y);
    return String(buffer);
}

String formatLiveState(const CommunicationDiagnostics& diagnostics) {
    if (diagnostics.lastRxCharMs == 0 || ageSince(diagnostics.lastRxCharMs) > Config::kStatusTimeoutMs) {
        return "No live UART data";
    }
    return "Live UART data";
}

String formatPrintablePreview(const CommunicationDiagnostics& diagnostics) {
    if (diagnostics.rawPrintablePreview.isEmpty()) {
        return "<none>";
    }
    return diagnostics.rawPrintablePreview;
}

String formatRawHistoryLine(const CommunicationDiagnostics& diagnostics, size_t index) {
    if (index >= 3 || diagnostics.rawLineHistory[index].isEmpty()) {
        return String("<none>");
    }
    return diagnostics.rawLineHistory[index];
}

void resetTextDefaults(TFT_eSPI& tft) {
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Config::kColorText, Config::kColorBackground);
}

void drawSectionTitle(TFT_eSPI& tft, const char* title, int y, bool fullRefresh) {
    if (!fullRefresh) {
        return;
    }

    tft.fillRect(kInnerX, y, kInnerW, 16, Config::kColorBackground);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Config::kColorAccent, Config::kColorBackground);
    tft.drawString(title, kInnerX, y, 2);
    tft.drawFastHLine(kInnerX, y + 15, kInnerW, Config::kColorBorder);
    resetTextDefaults(tft);
}

void drawColumnTitle(TFT_eSPI& tft, const char* title, int x, int y, int w, bool fullRefresh) {
    if (!fullRefresh) {
        return;
    }

    tft.fillRect(x, y, w, 12, Config::kColorBackground);
    tft.setTextColor(Config::kColorAccent, Config::kColorBackground);
    tft.drawString(title, x, y, 1);
    tft.drawFastHLine(x, y + 11, w, Config::kColorBorder);
    resetTextDefaults(tft);
}

void drawMetricBox(
    TFT_eSPI& tft,
    const char* label,
    const String& value,
    int x,
    int y,
    int w,
    int h,
    bool fullRefresh,
    uint8_t valueFont = 2,
    uint16_t valueColor = Config::kColorText) {
    if (fullRefresh) {
        tft.fillRect(x, y, w, h, Config::kColorSurface);
        tft.drawRect(x, y, w, h, Config::kColorBorder);
        tft.setTextColor(Config::kColorMuted, Config::kColorSurface);
        tft.drawString(label, x + 4, y + 3, 1);
    }

    const int valueY = y + 14;
    const int valueH = h - 16;
    tft.fillRect(x + 2, valueY, w - 4, valueH - 2, Config::kColorSurfaceAlt);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(valueColor, Config::kColorSurfaceAlt);
    tft.drawString(truncateText(value, valueFont >= 4 ? 10 : 14), x + (w / 2), valueY + (valueH / 2), valueFont);
    resetTextDefaults(tft);
}

void drawCompactBox(
    TFT_eSPI& tft,
    const char* label,
    const String& value,
    int x,
    int y,
    int w,
    bool fullRefresh,
    uint16_t valueColor = Config::kColorText) {
    if (fullRefresh) {
        tft.fillRect(x, y, w, kCompactBoxHeight, Config::kColorSurface);
        tft.drawRect(x, y, w, kCompactBoxHeight, Config::kColorBorder);
        tft.setTextColor(Config::kColorMuted, Config::kColorSurface);
        tft.drawString(label, x + 3, y + 2, 1);
    }

    const int bodyX = x + 52;
    const int bodyW = w - 55;
    tft.fillRect(bodyX, y + 2, bodyW, kCompactBoxHeight - 4, Config::kColorSurface);
    int maxChars = bodyW / 6;
    if (maxChars < 1) {
        maxChars = 1;
    }
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(valueColor, Config::kColorSurface);
    tft.drawString(truncateText(value, static_cast<size_t>(maxChars)), x + w - 4, y + 10, 1);
    resetTextDefaults(tft);
}

void drawRowValue(
    TFT_eSPI& tft,
    const char* label,
    const String& value,
    int x,
    int y,
    int w,
    bool fullRefresh,
    uint16_t valueColor = Config::kColorText) {
    if (fullRefresh) {
        tft.fillRect(x, y, w, 14, Config::kColorBackground);
        tft.setTextColor(Config::kColorMuted, Config::kColorBackground);
        tft.drawString(label, x, y + 2, 1);
        tft.drawFastHLine(x, y + 13, w, Config::kColorBorder);
    }

    const int valueX = x + 72;
    const int valueW = w - 72;
    tft.fillRect(valueX, y, valueW, 13, Config::kColorBackground);
    int maxChars = valueW / 6;
    if (maxChars < 1) {
        maxChars = 1;
    }
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(valueColor, Config::kColorBackground);
    tft.drawString(truncateText(value, static_cast<size_t>(maxChars)), x + w, y + 7, 1);
    resetTextDefaults(tft);
}

void drawTextBlock(
    TFT_eSPI& tft,
    const char* title,
    const String& text,
    int x,
    int y,
    int w,
    int h,
    int lines,
    bool fullRefresh,
    uint16_t textColor = Config::kColorText) {
    if (fullRefresh) {
        tft.fillRect(x, y, w, h, Config::kColorSurface);
        tft.drawRect(x, y, w, h, Config::kColorBorder);
        tft.setTextColor(Config::kColorMuted, Config::kColorSurface);
        tft.drawString(title, x + 4, y + 3, 1);
    }

    const int bodyX = x + 3;
    const int bodyY = y + 12;
    const int bodyW = w - 6;
    const int bodyH = h - 15;
    tft.fillRect(bodyX, bodyY, bodyW, bodyH, Config::kColorSurfaceAlt);

    int charsPerLine = bodyW / 6;
    if (charsPerLine < 1) {
        charsPerLine = 1;
    }
    const int maxChars = charsPerLine * lines;
    String visible = text;
    if (visible.length() > static_cast<unsigned int>(maxChars)) {
        visible = visible.substring(visible.length() - maxChars);
    }

    tft.setTextColor(textColor, Config::kColorSurfaceAlt);
    tft.setTextDatum(TL_DATUM);
    for (int i = 0; i < lines; ++i) {
        const int start = i * charsPerLine;
        if (start >= visible.length()) {
            break;
        }

        String line = visible.substring(start, start + charsPerLine);
        tft.drawString(line, bodyX + 1, bodyY + 2 + (i * 9), 1);
    }
    resetTextDefaults(tft);
}

void drawButton(TFT_eSPI& tft, const UiRect& rect, const char* label, bool active, bool enabled = true) {
    const uint16_t fillColor = !enabled ? Config::kColorSurfaceAlt : (active ? Config::kColorNavActive : Config::kColorButton);
    const uint16_t textColor = enabled ? Config::kColorText : Config::kColorMuted;

    tft.fillRect(rect.x, rect.y, rect.w, rect.h, fillColor);
    tft.drawRect(rect.x, rect.y, rect.w, rect.h, Config::kColorBorder);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(textColor, fillColor);
    tft.drawString(label, rect.x + (rect.w / 2), rect.y + (rect.h / 2), 2);
    resetTextDefaults(tft);
}

const char* uartSourceLabel() {
    return Config::kUseUart0ForClimate ? "UART0 / Serial" : "UART1";
}

}  // namespace

namespace Screens {

UiRect contentArea() {
    return UiRect{kContentX, kContentY, kContentW, kContentH};
}

size_t navigationScreenCount() {
    return sizeof(kNavigationScreens) / sizeof(kNavigationScreens[0]);
}

ScreenId navigationScreenAt(size_t index) {
    if (index >= navigationScreenCount()) {
        return ScreenId::DASHBOARD;
    }
    return kNavigationScreens[index];
}

UiRect navigationButtonRect(size_t index) {
    const int buttonW = Config::kScreenWidth / static_cast<int>(navigationScreenCount());
    const int x = static_cast<int>(index) * buttonW;
    const int y = Config::kScreenHeight - Config::kBottomNavHeight;
    const int w = (index + 1 == navigationScreenCount()) ? (Config::kScreenWidth - x) : buttonW;
    return UiRect{
        static_cast<int16_t>(x),
        static_cast<int16_t>(y),
        static_cast<int16_t>(w),
        static_cast<int16_t>(Config::kBottomNavHeight)};
}

size_t modeButtonCount() {
    return sizeof(kModeButtons) / sizeof(kModeButtons[0]);
}

OperationMode modeButtonMode(size_t index) {
    if (index >= modeButtonCount()) {
        return OperationMode::UNKNOWN;
    }
    return kModeButtons[index];
}

UiRect modeButtonRect(size_t index) {
    const int buttonW = kHalfWidth;
    const int buttonH = 28;
    const int leftX = kInnerX;
    const int rightX = kInnerX + buttonW + kHalfGap;
    const int row1Y = kInnerY + 52;
    const int row2Y = row1Y + buttonH + kButtonGap;
    const int row3Y = row2Y + buttonH + kButtonGap;
    const int centeredX = kInnerX + ((kInnerW - buttonW) / 2);

    switch (index) {
        case 0:
            return UiRect{leftX, row1Y, buttonW, buttonH};
        case 1:
            return UiRect{rightX, row1Y, buttonW, buttonH};
        case 2:
            return UiRect{leftX, row2Y, buttonW, buttonH};
        case 3:
            return UiRect{rightX, row2Y, buttonW, buttonH};
        case 4:
            return UiRect{centeredX, row3Y, buttonW, buttonH};
        default:
            return UiRect{leftX, row1Y, buttonW, buttonH};
    }
}

size_t manualFanButtonCount() {
    return sizeof(kManualFanButtonDeltas) / sizeof(kManualFanButtonDeltas[0]);
}

int manualFanButtonDelta(size_t index) {
    if (index >= manualFanButtonCount()) {
        return 0;
    }
    return kManualFanButtonDeltas[index];
}

UiRect manualFanButtonRect(size_t index) {
    const int buttonW = (kInnerW - (kButtonGap * 3)) / 4;
    const int buttonH = 28;
    const int y = kContentY + kContentH - kPad - buttonH;
    const int x = kInnerX + static_cast<int>(index) * (buttonW + kButtonGap);
    return UiRect{
        static_cast<int16_t>(x),
        static_cast<int16_t>(y),
        static_cast<int16_t>(buttonW),
        static_cast<int16_t>(buttonH)};
}

size_t buzzerButtonCount() {
    return sizeof(kBuzzerMuteButtons) / sizeof(kBuzzerMuteButtons[0]);
}

bool buzzerButtonMute(size_t index) {
    if (index >= buzzerButtonCount()) {
        return false;
    }
    return kBuzzerMuteButtons[index];
}

UiRect buzzerButtonRect(size_t index) {
    const int buttonW = (kInnerW - kButtonGap) / 2;
    const int buttonH = 30;
    const int y = kContentY + kContentH - kPad - buttonH;
    const int x = index == 0 ? kInnerX : kInnerX + buttonW + kButtonGap;
    return UiRect{
        static_cast<int16_t>(x),
        static_cast<int16_t>(y),
        static_cast<int16_t>(buttonW),
        static_cast<int16_t>(buttonH)};
}

void drawDashboard(TFT_eSPI& tft, const ClimateStatus& status, bool offline, bool fullRefresh) {
    const int top = kInnerY;
    const int row1Y = top + 20;
    const int row2Y = row1Y + kMetricHeight + 6;
    const int row3Y = row2Y + kMetricHeight + 6;
    const int rightX = kInnerX + kHalfWidth + kHalfGap;

    drawSectionTitle(tft, "Overview", top, fullRefresh);
    drawMetricBox(tft, "Rack Top", formatTemp(status.rackTop), kInnerX, row1Y, kHalfWidth, kMetricHeight, fullRefresh);
    drawMetricBox(tft, "Rack Mid", formatTemp(status.rackMid), rightX, row1Y, kHalfWidth, kMetricHeight, fullRefresh);
    drawMetricBox(tft, "Rack Bottom", formatTemp(status.rackBottom), kInnerX, row2Y, kHalfWidth, kMetricHeight, fullRefresh);
    drawMetricBox(tft, "Room", formatTemp(status.room), rightX, row2Y, kHalfWidth, kMetricHeight, fullRefresh);

    const char* stateLabel = offline ? "OFFLINE" : (status.alarm ? "ALARM" : "OK");
    const uint16_t stateColor = offline ? Config::kColorWarn : (status.alarm ? Config::kColorAlarm : Config::kColorOk);
    drawMetricBox(tft, "State", String(stateLabel), kInnerX, row3Y, kHalfWidth, kMetricHeight, fullRefresh, 2, stateColor);
    drawMetricBox(tft, "Main RPM", formatRpm(status.fanRpm), rightX, row3Y, kHalfWidth, kMetricHeight, fullRefresh);
}

void drawSensors(TFT_eSPI& tft, const ClimateStatus& status, bool, bool fullRefresh) {
    const int leftX = kInnerX;
    const int rightX = kInnerX + kHalfWidth + kHalfGap;
    const int titleY = kInnerY;
    const int rowStartY = titleY + 16;

    drawColumnTitle(tft, "Temp", leftX, titleY, kHalfWidth, fullRefresh);
    drawColumnTitle(tft, "Humidity", rightX, titleY, kHalfWidth, fullRefresh);

    drawRowValue(tft, "Rack Top", formatTemp(status.rackTop), leftX, rowStartY + 0, kHalfWidth, fullRefresh);
    drawRowValue(tft, "Rack Mid", formatTemp(status.rackMid), leftX, rowStartY + 16, kHalfWidth, fullRefresh);
    drawRowValue(tft, "Rack Bot", formatTemp(status.rackBottom), leftX, rowStartY + 32, kHalfWidth, fullRefresh);
    drawRowValue(tft, "Top Space", formatTemp(status.topSpace), leftX, rowStartY + 48, kHalfWidth, fullRefresh);
    drawRowValue(tft, "Room", formatTemp(status.room), leftX, rowStartY + 64, kHalfWidth, fullRefresh);
    drawRowValue(tft, "Box", formatTemp(status.box), leftX, rowStartY + 80, kHalfWidth, fullRefresh);

    drawRowValue(tft, "RH Top", formatHumidity(status.rhTop), rightX, rowStartY + 0, kHalfWidth, fullRefresh);
    drawRowValue(tft, "RH Mid", formatHumidity(status.rhMid), rightX, rowStartY + 16, kHalfWidth, fullRefresh);
    drawRowValue(tft, "RH Bot", formatHumidity(status.rhBottom), rightX, rowStartY + 32, kHalfWidth, fullRefresh);
    drawRowValue(tft, "RH Space", formatHumidity(status.rhTopSpace), rightX, rowStartY + 48, kHalfWidth, fullRefresh);
    drawRowValue(tft, "RH Room", formatHumidity(status.rhRoom), rightX, rowStartY + 64, kHalfWidth, fullRefresh);
}

void drawFans(TFT_eSPI& tft, const ClimateStatus& status, bool offline, int requestedManualPwm, bool fullRefresh) {
    const int rightX = kInnerX + kHalfWidth + kHalfGap;
    const int row1Y = kInnerY + 20;
    const int row2Y = row1Y + 34;
    const int row3Y = row2Y + 34;
    const bool locked = offline || status.mode != OperationMode::MANUAL;

    drawSectionTitle(tft, "Fan Control", kInnerY, fullRefresh);
    drawMetricBox(tft, "Mode", String(offline ? "OFFLINE" : operationModeLabel(status.mode)), kInnerX, row1Y, kHalfWidth, 28, fullRefresh, 2, offline ? Config::kColorWarn : Config::kColorText);
    drawMetricBox(tft, "Requested", formatPercent(requestedManualPwm), rightX, row1Y, kHalfWidth, 28, fullRefresh);
    drawMetricBox(tft, "Fan PWM", formatPercent(status.fanPwm), kInnerX, row2Y, kHalfWidth, 28, fullRefresh);
    drawMetricBox(tft, "Main RPM", formatRpm(status.fanRpm), rightX, row2Y, kHalfWidth, 28, fullRefresh);
    drawMetricBox(tft, "Box PWM", formatPercent(status.boxFanPwm), kInnerX, row3Y, kHalfWidth, 28, fullRefresh);
    drawMetricBox(tft, "Locked", String(yesNo(locked)), rightX, row3Y, kHalfWidth, 28, fullRefresh, 2, locked ? Config::kColorWarn : Config::kColorOk);

    for (size_t i = 0; i < manualFanButtonCount(); ++i) {
        const UiRect rect = manualFanButtonRect(i);
        const int delta = manualFanButtonDelta(i);
        char buffer[8];
        snprintf(buffer, sizeof(buffer), "%+d", delta);
        drawButton(tft, rect, buffer, false, !locked);
    }
}

void drawModes(TFT_eSPI& tft, const ClimateStatus& status, bool offline, bool fullRefresh) {
    drawSectionTitle(tft, "Mode Select", kInnerY, fullRefresh);
    drawCompactBox(
        tft,
        "Current",
        String(offline ? "OFFLINE" : operationModeLabel(status.mode)),
        kInnerX,
        kInnerY + 20,
        kInnerW,
        fullRefresh,
        offline ? Config::kColorWarn : Config::kColorText);

    for (size_t i = 0; i < modeButtonCount(); ++i) {
        const OperationMode mode = modeButtonMode(i);
        const UiRect rect = modeButtonRect(i);
        const bool active = !offline && status.mode == mode;
        drawButton(tft, rect, operationModeLabel(mode), active);
    }
}

void drawAlarms(TFT_eSPI& tft, const ClimateStatus& status, bool offline, bool fullRefresh) {
    drawSectionTitle(tft, "Alarm / Error", kInnerY, fullRefresh);

    const char* alarmState = offline ? "OFFLINE" : (status.alarm ? "ACTIVE" : "CLEAR");
    const uint16_t alarmColor = offline ? Config::kColorWarn : (status.alarm ? Config::kColorAlarm : Config::kColorOk);
    drawMetricBox(tft, "State", String(alarmState), kInnerX, kInnerY + 20, kHalfWidth, 28, fullRefresh, 2, alarmColor);
    drawMetricBox(
        tft,
        "Type",
        String(offline ? "--" : alarmTypeLabel(status.alarmType)),
        kInnerX + kHalfWidth + kHalfGap,
        kInnerY + 20,
        kHalfWidth,
        28,
        fullRefresh,
        1,
        Config::kColorText);

    const String controllerError = status.error.isEmpty() ? String("none") : status.error;
    drawTextBlock(tft, "Controller", controllerError, kInnerX, kInnerY + 56, kInnerW, 48, 3, fullRefresh);

    drawCompactBox(
        tft,
        "Buzzer",
        status.buzzerMuted ? String("MUTED") : String("LIVE"),
        kInnerX,
        kInnerY + 110,
        kInnerW,
        fullRefresh,
        status.buzzerMuted ? Config::kColorWarn : Config::kColorOk);

    for (size_t i = 0; i < buzzerButtonCount(); ++i) {
        const UiRect rect = buzzerButtonRect(i);
        const bool muteButton = buzzerButtonMute(i);
        const bool active = muteButton ? status.buzzerMuted : !status.buzzerMuted;
        drawButton(tft, rect, muteButton ? "Mute" : "Unmute", active);
    }
}

void drawDebug(
    TFT_eSPI& tft,
    const ClimateStatus& status,
    bool offline,
    const UiDiagnostics& uiDiagnostics,
    const CommunicationDiagnostics& diagnostics,
    const TouchDiagnostics& touch,
    bool fullRefresh) {
    const int leftX = kInnerX;
    const int rightX = kInnerX + kHalfWidth + kHalfGap;
    const int rowStartY = kInnerY + 14;
    const int rowGap = 16;

    drawSectionTitle(tft, "Debug", kInnerY, fullRefresh);

    drawCompactBox(tft, "FW", String(Config::kFirmwareVersion), leftX, rowStartY + (rowGap * 0), kHalfWidth, fullRefresh);
    drawCompactBox(tft, "Redraw", formatUnsigned(uiDiagnostics.redrawCount), rightX, rowStartY + (rowGap * 0), kHalfWidth, fullRefresh);
    drawCompactBox(tft, "RX chars", formatUnsigned(diagnostics.rxCharCount), leftX, rowStartY + (rowGap * 1), kHalfWidth, fullRefresh);
    drawCompactBox(tft, "RX lines", formatUnsigned(diagnostics.rxLineCount), rightX, rowStartY + (rowGap * 1), kHalfWidth, fullRefresh);
    drawCompactBox(tft, "Valid", formatUnsigned(diagnostics.validStatusCount), leftX, rowStartY + (rowGap * 2), kHalfWidth, fullRefresh, diagnostics.validStatusCount > 0 ? Config::kColorOk : Config::kColorWarn);
    drawCompactBox(tft, "JSON err", formatUnsigned(diagnostics.jsonParseErrors), rightX, rowStartY + (rowGap * 2), kHalfWidth, fullRefresh, diagnostics.jsonParseErrors > 0 ? Config::kColorAlarm : Config::kColorText);
    drawCompactBox(tft, "Overflow", formatUnsigned(diagnostics.bufferOverflows), leftX, rowStartY + (rowGap * 3), kHalfWidth, fullRefresh, diagnostics.bufferOverflows > 0 ? Config::kColorAlarm : Config::kColorText);
    drawCompactBox(tft, "Stat age", formatStatusAgeMs(status), rightX, rowStartY + (rowGap * 3), kHalfWidth, fullRefresh);
    drawCompactBox(tft, "Offline", String(yesNo(offline)), leftX, rowStartY + (rowGap * 4), kHalfWidth, fullRefresh, offline ? Config::kColorWarn : Config::kColorOk);
    drawCompactBox(tft, "Rx age", formatRxAgeMs(diagnostics), rightX, rowStartY + (rowGap * 4), kHalfWidth, fullRefresh);

    String touchState = String("irq=") + touch.irqLevel;
    touchState += " p=";
    touchState += touch.pressed ? "yes" : "no";
    touchState += " z=";
    touchState += touch.pressure;
    drawRowValue(tft, "Touch", touchState, kInnerX, rowStartY + (rowGap * 5), kInnerW, fullRefresh);

    String touchCoords = String("raw ");
    touchCoords += formatTouchPair(touch.rawX, touch.rawY);
    touchCoords += " map ";
    touchCoords += formatTouchPair(touch.mappedX, touch.mappedY);
    drawRowValue(tft, "Coords", touchCoords, kInnerX, rowStartY + (rowGap * 6), kInnerW, fullRefresh);

    drawRowValue(
        tft,
        "Last raw",
        diagnostics.lastRawLine.isEmpty() ? String("<none>") : diagnostics.lastRawLine,
        kInnerX,
        rowStartY + (rowGap * 7),
        kInnerW,
        fullRefresh);
}

void drawTouchCalibration(TFT_eSPI& tft, const TouchDiagnostics& touch, bool fullRefresh) {
    const int rightX = kInnerX + kHalfWidth + kHalfGap;

    drawSectionTitle(tft, "Touch Calibration", kInnerY, fullRefresh);
    drawMetricBox(tft, "Raw X", formatSigned(touch.rawX), kInnerX, kInnerY + 20, kHalfWidth, 34, fullRefresh, 4);
    drawMetricBox(tft, "Raw Y", formatSigned(touch.rawY), rightX, kInnerY + 20, kHalfWidth, 34, fullRefresh, 4);
    drawMetricBox(tft, "Map X", formatSigned(touch.mappedX), kInnerX, kInnerY + 58, kHalfWidth, 34, fullRefresh, 4, Config::kColorAccent);
    drawMetricBox(tft, "Map Y", formatSigned(touch.mappedY), rightX, kInnerY + 58, kHalfWidth, 34, fullRefresh, 4, Config::kColorAccent);

    drawCompactBox(tft, "Init", String(yesNo(touch.initialized)), kInnerX, kInnerY + 98, kHalfWidth, fullRefresh, touch.initialized ? Config::kColorOk : Config::kColorAlarm);
    drawCompactBox(tft, "Pressed", String(yesNo(touch.pressed)), rightX, kInnerY + 98, kHalfWidth, fullRefresh, touch.pressed ? Config::kColorOk : Config::kColorText);
    drawCompactBox(tft, "IRQ", formatSigned(touch.irqLevel), kInnerX, kInnerY + 118, kHalfWidth, fullRefresh);
    drawCompactBox(tft, "Pressure", formatSigned(touch.pressure), rightX, kInnerY + 118, kHalfWidth, fullRefresh);

    drawCompactBox(
        tft,
        !touch.initialized ? "Error" : "Hint",
        !touch.initialized
            ? (touch.lastError.isEmpty() ? String("Touch init failed") : touch.lastError)
            : String("Adjust TOUCH_RAW_* in config.h"),
        kInnerX,
        kInnerY + 138,
        kInnerW,
        fullRefresh,
        !touch.initialized ? Config::kColorAlarm : Config::kColorMuted);
}

void drawUartMonitor(TFT_eSPI& tft, const CommunicationDiagnostics& diagnostics, bool fullRefresh) {
    const int quarterGap = 6;
    const int quarterW = (kInnerW - (quarterGap * 3)) / 4;
    const int row1Y = kInnerY + 16;
    const int row2Y = row1Y + 24;
    const int x1 = kInnerX;
    const int x2 = x1 + quarterW + quarterGap;
    const int x3 = x2 + quarterW + quarterGap;
    const int x4 = x3 + quarterW + quarterGap;
    const String liveState = formatLiveState(diagnostics);
    const bool live = liveState == "Live UART data";

    drawSectionTitle(tft, "UART Raw Monitor", kInnerY, fullRefresh);
    drawCompactBox(tft, "RX chars", formatUnsigned(diagnostics.rxCharCount), x1, row1Y, quarterW, fullRefresh);
    drawCompactBox(tft, "RX lines", formatUnsigned(diagnostics.rxLineCount), x2, row1Y, quarterW, fullRefresh);
    drawCompactBox(tft, "Valid", formatUnsigned(diagnostics.validStatusCount), x3, row1Y, quarterW, fullRefresh, diagnostics.validStatusCount > 0 ? Config::kColorOk : Config::kColorWarn);
    drawCompactBox(tft, "Age ms", formatRxAgeMs(diagnostics), x4, row1Y, quarterW, fullRefresh);

    drawCompactBox(tft, "JSON err", formatUnsigned(diagnostics.jsonParseErrors), x1, row2Y, quarterW, fullRefresh, diagnostics.jsonParseErrors > 0 ? Config::kColorAlarm : Config::kColorText);
    drawCompactBox(tft, "Overflow", formatUnsigned(diagnostics.bufferOverflows), x2, row2Y, quarterW, fullRefresh, diagnostics.bufferOverflows > 0 ? Config::kColorAlarm : Config::kColorText);
    drawCompactBox(tft, "Source", String(uartSourceLabel()), x3, row2Y, quarterW * 2 + quarterGap, fullRefresh);

    drawRowValue(tft, "Live", liveState, kInnerX, kInnerY + 58, kInnerW, fullRefresh, live ? Config::kColorOk : Config::kColorWarn);
    drawTextBlock(tft, "Printable RX tail", formatPrintablePreview(diagnostics), kInnerX, kInnerY + 78, kInnerW, 32, 2, fullRefresh);

    String rawLines = String("1: ") + formatRawHistoryLine(diagnostics, 0);
    rawLines += " | 2: ";
    rawLines += formatRawHistoryLine(diagnostics, 1);
    rawLines += " | 3: ";
    rawLines += formatRawHistoryLine(diagnostics, 2);
    drawTextBlock(tft, "Last 3 raw lines", rawLines, kInnerX, kInnerY + 116, kInnerW, 46, 3, fullRefresh);
}

}  // namespace Screens
