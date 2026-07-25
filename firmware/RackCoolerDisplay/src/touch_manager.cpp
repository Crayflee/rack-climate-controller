#include "touch_manager.h"

#include "config.h"

namespace {

const SPISettings kTouchSpiSettings(2000000, MSBFIRST, SPI_MODE0);
constexpr int kTouchPressureThreshold = 400;

int clampToRange(int value, int minValue, int maxValue) {
    if (value < minValue) {
        return minValue;
    }
    if (value > maxValue) {
        return maxValue;
    }
    return value;
}

int16_t bestTwoAverage(int16_t a, int16_t b, int16_t c) {
    const int16_t diffAB = abs(a - b);
    const int16_t diffAC = abs(a - c);
    const int16_t diffBC = abs(b - c);

    if (diffAB <= diffAC && diffAB <= diffBC) {
        return (a + b) >> 1;
    }
    if (diffAC <= diffAB && diffAC <= diffBC) {
        return (a + c) >> 1;
    }
    return (b + c) >> 1;
}

}  // namespace

void TouchManager::begin() {
    event_ = TouchEvent{};
    diagnostics_ = TouchDiagnostics{};
    diagnostics_.lastError.reserve(48);

    if (Config::kTouchSclkPin < 0 ||
        Config::kTouchMosiPin < 0 ||
        Config::kTouchMisoPin < 0 ||
        Config::kTouchCsPin < 0 ||
        Config::kTouchIrqPin < 0) {
        available_ = false;
        diagnostics_.lastError = "Invalid touch pin config";
        return;
    }

    pinMode(Config::kTouchIrqPin, INPUT);
    pinMode(Config::kTouchCsPin, OUTPUT);
    digitalWrite(Config::kTouchCsPin, HIGH);
    touchSpi_.begin(
        Config::kTouchSclkPin,
        Config::kTouchMisoPin,
        Config::kTouchMosiPin,
        Config::kTouchCsPin);

    available_ = true;
    diagnostics_.initialized = true;
    diagnostics_.irqLevel = digitalRead(Config::kTouchIrqPin);
}

void TouchManager::update() {
    TouchEvent next = event_;
    next.justPressed = false;
    next.justReleased = false;
    next.pressure = 0;

    if (!available_) {
        event_ = TouchEvent{};
        diagnostics_.pressed = false;
        diagnostics_.pressure = 0;
        diagnostics_.rawX = 0;
        diagnostics_.rawY = 0;
        diagnostics_.mappedX = 0;
        diagnostics_.mappedY = 0;
        return;
    }

    int16_t pressure = 0;
    int16_t rawX = 0;
    int16_t rawY = 0;
    diagnostics_.irqLevel = digitalRead(Config::kTouchIrqPin);
    const bool pressed = available_ && readRawPoint(rawX, rawY, pressure);
    next.pressed = pressed;
    next.pressure = pressure;

    if (pressed) {
        next.rawX = rawX;
        next.rawY = rawY;
        applyCalibration(next);
    } else {
        next.pressure = 0;
        next.rawX = 0;
        next.rawY = 0;
        next.x = 0;
        next.y = 0;
    }

    next.justPressed = pressed && !lastPressed_;
    next.justReleased = !pressed && lastPressed_;

    event_ = next;
    lastPressed_ = pressed;

    diagnostics_.pressed = next.pressed;
    diagnostics_.pressure = next.pressure;
    diagnostics_.rawX = next.rawX;
    diagnostics_.rawY = next.rawY;
    diagnostics_.mappedX = next.x;
    diagnostics_.mappedY = next.y;
}

TouchEvent TouchManager::getEvent() const {
    return event_;
}

bool TouchManager::isAvailable() const {
    return available_;
}

const TouchDiagnostics& TouchManager::diagnostics() const {
    return diagnostics_;
}

bool TouchManager::readRawPoint(int16_t& rawX, int16_t& rawY, int16_t& pressure) {
    if (digitalRead(Config::kTouchIrqPin) == HIGH) {
        return false;
    }

    int16_t samples[6] = {};

    touchSpi_.beginTransaction(kTouchSpiSettings);
    digitalWrite(Config::kTouchCsPin, LOW);

    touchSpi_.transfer(0xB1);
    const int16_t z1 = touchSpi_.transfer16(0xC1) >> 3;
    pressure = z1 + 4095;
    const int16_t z2 = touchSpi_.transfer16(0x91) >> 3;
    pressure -= z2;

    if (pressure >= kTouchPressureThreshold) {
        touchSpi_.transfer16(0x91);
        samples[0] = touchSpi_.transfer16(0xD1) >> 3;
        samples[1] = touchSpi_.transfer16(0x91) >> 3;
        samples[2] = touchSpi_.transfer16(0xD1) >> 3;
        samples[3] = touchSpi_.transfer16(0x91) >> 3;
    }

    samples[4] = touchSpi_.transfer16(0xD0) >> 3;
    samples[5] = touchSpi_.transfer16(0) >> 3;

    digitalWrite(Config::kTouchCsPin, HIGH);
    touchSpi_.endTransaction();

    if (pressure < kTouchPressureThreshold) {
        return false;
    }

    rawX = bestTwoAverage(samples[0], samples[2], samples[4]);
    rawY = bestTwoAverage(samples[1], samples[3], samples[5]);
    return true;
}

void TouchManager::applyCalibration(TouchEvent& event) const {
    long axisX = event.rawX;
    long axisY = event.rawY;

    // TODO: Replace these raw corner limits with measured values from the target panel.
    if (Config::kTouchSwapXy) {
        const long tmp = axisX;
        axisX = axisY;
        axisY = tmp;
    }

    const int mappedX = mapAxis(axisX, Config::kTouchRawXMin, Config::kTouchRawXMax, Config::kScreenWidth - 1, Config::kTouchInvertX);
    const int mappedY = mapAxis(axisY, Config::kTouchRawYMin, Config::kTouchRawYMax, Config::kScreenHeight - 1, Config::kTouchInvertY);

    event.x = mappedX;
    event.y = mappedY;
}

int TouchManager::mapAxis(long raw, int rawMin, int rawMax, int outMax, bool invert) const {
    if (rawMax == rawMin) {
        return 0;
    }
    long mapped = map(raw, rawMin, rawMax, 0, outMax);
    if (invert) {
        mapped = outMax - mapped;
    }
    return constrain(static_cast<int>(mapped), 0, outMax);
}
