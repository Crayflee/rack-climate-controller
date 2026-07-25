#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

class DisplayManager {
public:
    void begin();
    void clear(uint16_t color = 0);
    TFT_eSPI& tft();

private:
    TFT_eSPI tft_;
};
