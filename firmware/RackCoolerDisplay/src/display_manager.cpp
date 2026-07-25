#include "display_manager.h"

#include "config.h"

void DisplayManager::begin() {
    tft_.init();
    tft_.setRotation(1);
    tft_.fillScreen(Config::kColorBackground);
    tft_.setTextWrap(false);
    tft_.setTextColor(Config::kColorText, Config::kColorBackground);
    tft_.setTextDatum(TL_DATUM);

    pinMode(Config::kTftBacklightPin, OUTPUT);
    digitalWrite(Config::kTftBacklightPin, HIGH);
}

void DisplayManager::clear(uint16_t color) {
    tft_.fillScreen(color);
}

TFT_eSPI& DisplayManager::tft() {
    return tft_;
}
