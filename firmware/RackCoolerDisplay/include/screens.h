#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

#include "communication.h"
#include "state.h"
#include "touch_manager.h"

struct UiDiagnostics {
    uint32_t redrawCount = 0;

    UiDiagnostics() = default;
    explicit UiDiagnostics(uint32_t value) : redrawCount(value) {}
};

struct UiRect {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;

    bool contains(int16_t px, int16_t py) const {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }
};

namespace Screens {

UiRect contentArea();

size_t navigationScreenCount();
ScreenId navigationScreenAt(size_t index);
UiRect navigationButtonRect(size_t index);

size_t modeButtonCount();
OperationMode modeButtonMode(size_t index);
UiRect modeButtonRect(size_t index);

size_t manualFanButtonCount();
int manualFanButtonDelta(size_t index);
UiRect manualFanButtonRect(size_t index);

size_t buzzerButtonCount();
bool buzzerButtonMute(size_t index);
UiRect buzzerButtonRect(size_t index);

void drawDashboard(TFT_eSPI& tft, const ClimateStatus& status, bool offline, bool fullRefresh);
void drawSensors(TFT_eSPI& tft, const ClimateStatus& status, bool offline, bool fullRefresh);
void drawFans(TFT_eSPI& tft, const ClimateStatus& status, bool offline, int requestedManualPwm, bool fullRefresh);
void drawModes(TFT_eSPI& tft, const ClimateStatus& status, bool offline, bool fullRefresh);
void drawAlarms(TFT_eSPI& tft, const ClimateStatus& status, bool offline, bool fullRefresh);
void drawDebug(
    TFT_eSPI& tft,
    const ClimateStatus& status,
    bool offline,
    const UiDiagnostics& uiDiagnostics,
    const CommunicationDiagnostics& diagnostics,
    const TouchDiagnostics& touch,
    bool fullRefresh);
void drawTouchCalibration(TFT_eSPI& tft, const TouchDiagnostics& touch, bool fullRefresh);
void drawUartMonitor(TFT_eSPI& tft, const CommunicationDiagnostics& diagnostics, bool fullRefresh);

}  // namespace Screens
