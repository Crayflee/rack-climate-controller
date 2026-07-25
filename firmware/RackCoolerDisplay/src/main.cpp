#include <Arduino.h>

#include "communication.h"
#include "config.h"
#include "display_manager.h"
#include "touch_manager.h"
#include "ui_manager.h"

namespace {

DisplayManager gDisplay;
TouchManager gTouch;
CommunicationManager gCommunication;
UiManager gUi;

}  // namespace

void setup() {
    gDisplay.begin();
    gTouch.begin();
    gCommunication.begin();
    gUi.begin(&gDisplay, &gTouch, &gCommunication);
}

void loop() {
    gCommunication.update();

    static unsigned long lastTouchMs = 0;
    const unsigned long now = millis();
    if (now - lastTouchMs >= Config::kTouchPollIntervalMs) {
        lastTouchMs = now;
        gTouch.update();
    }

    gUi.update();
}
