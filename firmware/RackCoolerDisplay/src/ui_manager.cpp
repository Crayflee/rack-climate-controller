#include "ui_manager.h"

#include "config.h"
#include "screens.h"

namespace {

int clampPercent(int value) {
    if (value < 0) {
        return 0;
    }
    if (value > 100) {
        return 100;
    }
    return value;
}

bool isDiagnosticScreen(ScreenId screen) {
    return screen == ScreenId::DEBUG_VIEW ||
           screen == ScreenId::TOUCH_CAL ||
           screen == ScreenId::UART_MONITOR;
}

}  // namespace

void UiManager::begin(DisplayManager* display, TouchManager* touch, CommunicationManager* comm) {
    display_ = display;
    touch_ = touch;
    comm_ = comm;
    ui_.manualFanPwm = Config::kDefaultManualFanPwm;
    ui_.needsRedraw = true;
    if (Config::kDisplayUartRawTest) {
        ui_.currentScreen = ScreenId::UART_MONITOR;
    }
    lastOffline_ = true;
}

void UiManager::update() {
    if (display_ == nullptr || touch_ == nullptr || comm_ == nullptr) {
        return;
    }

    const ClimateStatus& status = comm_->getStatus();
    const bool offline = comm_->isOffline();
    const TouchEvent event = touch_->getEvent();
    const bool diagnosticScreen = Config::kDisplayUartRawTest || isDiagnosticScreen(ui_.currentScreen);

    syncManualFanSetpoint(status, offline);

    if (!Config::kDisplayUartRawTest && event.justPressed) {
        handleTouch(event);
    }

    if (offline != lastOffline_) {
        lastOffline_ = offline;
        ui_.needsRedraw = true;
    }

    if (comm_->hasNewStatus()) {
        ui_.needsRedraw = true;
    }

    if (Config::kDisplayUartRawTest) {
        ui_.currentScreen = ScreenId::UART_MONITOR;
    }

    const unsigned long now = millis();
    const bool diagnosticIntervalElapsed =
        lastRedrawMs_ == 0 || (now - lastRedrawMs_ >= Config::kDiagnosticRedrawIntervalMs);
    if (ui_.needsRedraw || (diagnosticScreen && diagnosticIntervalElapsed)) {
        draw();
        ui_.needsRedraw = false;
        lastRedrawMs_ = now;
    }
}

void UiManager::handleTouch(const TouchEvent& event) {
    for (size_t i = 0; i < Screens::navigationScreenCount(); ++i) {
        const UiRect rect = Screens::navigationButtonRect(i);
        if (!rect.contains(event.x, event.y)) {
            continue;
        }

        const ScreenId target = Screens::navigationScreenAt(i);
        if (ui_.currentScreen != target) {
            ui_.currentScreen = target;
            ui_.needsRedraw = true;
        }
        return;
    }

    switch (ui_.currentScreen) {
        case ScreenId::MODES: {
            for (size_t i = 0; i < Screens::modeButtonCount(); ++i) {
                const UiRect rect = Screens::modeButtonRect(i);
                if (!rect.contains(event.x, event.y)) {
                    continue;
                }

                const OperationMode mode = Screens::modeButtonMode(i);
                if (mode == OperationMode::MANUAL) {
                    comm_->sendManualFanCommand(static_cast<uint8_t>(ui_.manualFanPwm));
                } else {
                    comm_->sendModeCommand(mode);
                }
                return;
            }
            break;
        }

        case ScreenId::FANS: {
            const ClimateStatus& status = comm_->getStatus();
            if (status.mode != OperationMode::MANUAL || comm_->isOffline()) {
                return;
            }

            for (size_t i = 0; i < Screens::manualFanButtonCount(); ++i) {
                const UiRect rect = Screens::manualFanButtonRect(i);
                if (!rect.contains(event.x, event.y)) {
                    continue;
                }

                ui_.manualFanPwm = clampPercent(ui_.manualFanPwm + Screens::manualFanButtonDelta(i));
                comm_->sendManualFanCommand(static_cast<uint8_t>(ui_.manualFanPwm));
                ui_.needsRedraw = true;
                return;
            }
            break;
        }

        case ScreenId::ALARMS: {
            for (size_t i = 0; i < Screens::buzzerButtonCount(); ++i) {
                const UiRect rect = Screens::buzzerButtonRect(i);
                if (!rect.contains(event.x, event.y)) {
                    continue;
                }

                if (Screens::buzzerButtonMute(i)) {
                    comm_->sendBuzzerMute();
                } else {
                    comm_->sendBuzzerUnmute();
                }
                return;
            }
            break;
        }

        case ScreenId::DASHBOARD:
        case ScreenId::SENSORS:
        case ScreenId::DEBUG_VIEW:
        case ScreenId::TOUCH_CAL:
        case ScreenId::UART_MONITOR:
        default:
            break;
    }
}

void UiManager::draw() {
    const ClimateStatus& status = comm_->getStatus();
    const bool offline = comm_->isOffline();
    const bool rawTestMode = Config::kDisplayUartRawTest;
    const bool fansLocked = offline || status.mode != OperationMode::MANUAL;
    const ScreenId currentScreen = rawTestMode ? ScreenId::UART_MONITOR : ui_.currentScreen;
    const bool screenChanged = !hasDrawnFrame_ || currentScreen != lastDrawnScreen_;
    const bool fullRefresh =
        screenChanged ||
        offline != lastDrawnOffline_ ||
        (currentScreen == ScreenId::FANS && fansLocked != lastFansLocked_);
    TFT_eSPI& tft = display_->tft();

    if (screenChanged) {
        display_->clear(Config::kColorBackground);
    }

    if (rawTestMode) {
        Screens::drawUartMonitor(tft, comm_->diagnostics(), fullRefresh);
        redrawCounter_++;
        lastDrawnScreen_ = currentScreen;
        lastDrawnOffline_ = offline;
        lastFansLocked_ = fansLocked;
        hasDrawnFrame_ = true;
        return;
    }

    const bool topBarRefresh =
        fullRefresh ||
        offline != lastDrawnOffline_ ||
        status.mode != lastDrawnMode_ ||
        status.alarm != lastDrawnAlarm_;
    drawTopBar(status, offline, topBarRefresh);

    switch (currentScreen) {
        case ScreenId::DASHBOARD:
            Screens::drawDashboard(tft, status, offline, fullRefresh);
            break;
        case ScreenId::SENSORS:
            Screens::drawSensors(tft, status, offline, fullRefresh);
            break;
        case ScreenId::FANS:
            Screens::drawFans(tft, status, offline, ui_.manualFanPwm, fullRefresh);
            break;
        case ScreenId::MODES:
            Screens::drawModes(tft, status, offline, fullRefresh);
            break;
        case ScreenId::ALARMS:
            Screens::drawAlarms(tft, status, offline, fullRefresh);
            break;
        case ScreenId::DEBUG_VIEW:
            Screens::drawDebug(
                tft,
                status,
                offline,
                UiDiagnostics{redrawCounter_ + 1},
                comm_->diagnostics(),
                touch_->diagnostics(),
                fullRefresh);
            break;
        case ScreenId::TOUCH_CAL:
            Screens::drawTouchCalibration(tft, touch_->diagnostics(), fullRefresh);
            break;
        case ScreenId::UART_MONITOR:
            Screens::drawUartMonitor(tft, comm_->diagnostics(), fullRefresh);
            break;
    }

    if (screenChanged) {
        drawBottomNav();
    }
    redrawCounter_++;
    lastDrawnScreen_ = currentScreen;
    lastDrawnOffline_ = offline;
    lastFansLocked_ = fansLocked;
    lastDrawnMode_ = status.mode;
    lastDrawnAlarm_ = status.alarm;
    hasDrawnFrame_ = true;
}

void UiManager::drawTopBar(const ClimateStatus& status, bool offline, bool fullRefresh) {
    TFT_eSPI& tft = display_->tft();
    if (fullRefresh) {
        tft.fillRect(0, 0, Config::kScreenWidth, Config::kTopBarHeight, Config::kColorSurface);
        tft.drawFastHLine(0, Config::kTopBarHeight - 1, Config::kScreenWidth, Config::kColorBorder);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Config::kColorText, Config::kColorSurface);
        tft.drawString("Rack Climate", Config::kScreenWidth / 2, 15);
    }

    const bool leftChanged = fullRefresh || offline != lastDrawnOffline_ || status.mode != lastDrawnMode_;
    const bool rightChanged = fullRefresh || offline != lastDrawnOffline_ || status.alarm != lastDrawnAlarm_;

    if (leftChanged) {
        tft.fillRect(0, 0, 110, Config::kTopBarHeight - 1, Config::kColorSurface);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(Config::kColorText, Config::kColorSurface);
        tft.drawString(offline ? "OFFLINE" : operationModeLabel(status.mode), 8, 8, 2);
    }

    if (rightChanged) {
        tft.fillRect(Config::kScreenWidth - 110, 0, 110, Config::kTopBarHeight - 1, Config::kColorSurface);
        tft.setTextDatum(TR_DATUM);
        tft.setTextColor(
            offline ? Config::kColorWarn : (status.alarm ? Config::kColorAlarm : Config::kColorOk),
            Config::kColorSurface);
        tft.drawString(
            offline ? "NO DATA" : (status.alarm ? "ALARM" : "OK"),
            Config::kScreenWidth - 8,
            8,
            2);
    }

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Config::kColorText, Config::kColorBackground);
}

void UiManager::drawBottomNav() {
    TFT_eSPI& tft = display_->tft();
    tft.fillRect(
        0,
        Config::kScreenHeight - Config::kBottomNavHeight,
        Config::kScreenWidth,
        Config::kBottomNavHeight,
        Config::kColorSurface);
    tft.drawFastHLine(
        0,
        Config::kScreenHeight - Config::kBottomNavHeight,
        Config::kScreenWidth,
        Config::kColorBorder);

    for (size_t i = 0; i < Screens::navigationScreenCount(); ++i) {
        const ScreenId screen = Screens::navigationScreenAt(i);
        const UiRect rect = Screens::navigationButtonRect(i);
        const bool active = screen == ui_.currentScreen;
        const uint16_t fillColor = active ? Config::kColorNavActive : Config::kColorNavIdle;
        const uint16_t textColor = active ? Config::kColorText : Config::kColorMuted;
        const uint8_t font = Screens::navigationScreenCount() > 6 ? 1 : 2;

        tft.fillRect(rect.x + 1, rect.y + 2, rect.w - 2, rect.h - 4, fillColor);
        tft.drawRect(rect.x, rect.y, rect.w, rect.h, Config::kColorBorder);
        tft.setTextDatum(MC_DATUM);
        tft.setTextFont(font);
        tft.setTextColor(textColor, fillColor);
        tft.drawString(screenLabel(screen), rect.x + (rect.w / 2), rect.y + (rect.h / 2));
    }

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Config::kColorText, Config::kColorBackground);
}

void UiManager::syncManualFanSetpoint(const ClimateStatus& status, bool offline) {
    if (offline || status.mode != OperationMode::MANUAL || status.fanPwm < 0) {
        return;
    }

    const int confirmedPwm = clampPercent(status.fanPwm);
    if (ui_.manualFanPwm != confirmedPwm) {
        ui_.manualFanPwm = confirmedPwm;
        if (ui_.currentScreen == ScreenId::FANS) {
            ui_.needsRedraw = true;
        }
    }
}
