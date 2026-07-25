#pragma once

#include <Arduino.h>

#include "communication.h"
#include "display_manager.h"
#include "state.h"
#include "touch_manager.h"

class UiManager {
public:
    void begin(DisplayManager* display, TouchManager* touch, CommunicationManager* comm);
    void update();

private:
    void handleTouch(const TouchEvent& event);
    void draw();
    void drawTopBar(const ClimateStatus& status, bool offline, bool fullRefresh);
    void drawBottomNav();
    void syncManualFanSetpoint(const ClimateStatus& status, bool offline);

    UiState ui_;
    DisplayManager* display_ = nullptr;
    TouchManager* touch_ = nullptr;
    CommunicationManager* comm_ = nullptr;
    unsigned long lastRedrawMs_ = 0;
    uint32_t redrawCounter_ = 0;
    ScreenId lastDrawnScreen_ = ScreenId::DASHBOARD;
    bool lastOffline_ = true;
    bool lastDrawnOffline_ = true;
    bool lastFansLocked_ = true;
    OperationMode lastDrawnMode_ = OperationMode::UNKNOWN;
    bool lastDrawnAlarm_ = false;
    bool hasDrawnFrame_ = false;
};
