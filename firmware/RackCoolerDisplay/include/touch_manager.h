#pragma once

#include <Arduino.h>
#include <SPI.h>

struct TouchEvent {
    bool pressed = false;
    bool justPressed = false;
    bool justReleased = false;
    int pressure = 0;
    int rawX = 0;
    int rawY = 0;
    int x = 0;
    int y = 0;
};

struct TouchDiagnostics {
    bool initialized = false;
    int irqLevel = HIGH;
    bool pressed = false;
    int pressure = 0;
    int rawX = 0;
    int rawY = 0;
    int mappedX = 0;
    int mappedY = 0;
    String lastError;
};

class TouchManager {
public:
    void begin();
    void update();
    TouchEvent getEvent() const;
    bool isAvailable() const;
    const TouchDiagnostics& diagnostics() const;

private:
    bool readRawPoint(int16_t& rawX, int16_t& rawY, int16_t& pressure);
    void applyCalibration(TouchEvent& event) const;
    int mapAxis(long raw, int rawMin, int rawMax, int outMax, bool invert) const;

    SPIClass touchSpi_{HSPI};
    TouchEvent event_;
    TouchDiagnostics diagnostics_;
    bool available_ = false;
    bool lastPressed_ = false;
};
