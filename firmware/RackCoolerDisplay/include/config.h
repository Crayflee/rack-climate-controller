#pragma once

#include <Arduino.h>

#ifndef USE_UART0_FOR_CLIMATE
#define USE_UART0_FOR_CLIMATE 1
#endif

#ifndef DEBUG_SERIAL_ENABLED
#define DEBUG_SERIAL_ENABLED 0
#endif

#ifndef DISPLAY_UART_RAW_TEST
#define DISPLAY_UART_RAW_TEST 0
#endif

#ifndef TOUCH_RAW_X_MIN
#define TOUCH_RAW_X_MIN 240
#endif

#ifndef TOUCH_RAW_X_MAX
#define TOUCH_RAW_X_MAX 3800
#endif

#ifndef TOUCH_RAW_Y_MIN
#define TOUCH_RAW_Y_MIN 200
#endif

#ifndef TOUCH_RAW_Y_MAX
#define TOUCH_RAW_Y_MAX 3800
#endif

#ifndef TOUCH_SWAP_XY
#define TOUCH_SWAP_XY 0
#endif

#ifndef TOUCH_INVERT_X
#define TOUCH_INVERT_X 0
#endif

#ifndef TOUCH_INVERT_Y
#define TOUCH_INVERT_Y 0
#endif

#if DEBUG_SERIAL_ENABLED && USE_UART0_FOR_CLIMATE
#error "DEBUG_SERIAL_ENABLED must stay off while UART0 is used for climate communication."
#endif

namespace Config {

extern const char* const kFirmwareName;
extern const char* const kFirmwareVersion;

constexpr bool kUseUart0ForClimate = USE_UART0_FOR_CLIMATE != 0;
constexpr bool kDebugSerialEnabled = DEBUG_SERIAL_ENABLED != 0;
constexpr bool kDisplayUartRawTest = DISPLAY_UART_RAW_TEST != 0;

constexpr uint32_t kClimateBaud = 115200;
constexpr uint32_t kStatusTimeoutMs = 3000;
constexpr uint32_t kDiagnosticRedrawIntervalMs = 250;
constexpr uint32_t kTouchPollIntervalMs = 50;
constexpr size_t kRxBufferLimit = 1024;
constexpr size_t kJsonPreviewLimit = 96;
constexpr size_t kRawMonitorCharLimit = 120;
constexpr size_t kRawMonitorLineLimit = 64;

constexpr uint16_t kScreenWidth = 320;
constexpr uint16_t kScreenHeight = 240;

constexpr int kTftCsPin = 15;
constexpr int kTftDcPin = 2;
constexpr int kTftSclkPin = 14;
constexpr int kTftMosiPin = 13;
constexpr int kTftMisoPin = 12;
constexpr int kTftResetPin = -1;
constexpr int kTftBacklightPin = 21;

constexpr int kTouchSclkPin = 25;
constexpr int kTouchMosiPin = 32;
constexpr int kTouchMisoPin = 39;
constexpr int kTouchCsPin = 33;
constexpr int kTouchIrqPin = 36;
constexpr int kTouchRawXMin = TOUCH_RAW_X_MIN;
constexpr int kTouchRawXMax = TOUCH_RAW_X_MAX;
constexpr int kTouchRawYMin = TOUCH_RAW_Y_MIN;
constexpr int kTouchRawYMax = TOUCH_RAW_Y_MAX;
constexpr bool kTouchSwapXy = TOUCH_SWAP_XY != 0;
constexpr bool kTouchInvertX = TOUCH_INVERT_X != 0;
constexpr bool kTouchInvertY = TOUCH_INVERT_Y != 0;

constexpr int kClimateTxPin = 1;
constexpr int kClimateRxPin = 3;

constexpr uint16_t kTopBarHeight = 30;
constexpr uint16_t kBottomNavHeight = 44;
constexpr uint16_t kContentPadding = 8;

constexpr uint8_t kDefaultManualFanPwm = 50;
constexpr uint8_t kManualFanStepSmall = 5;
constexpr uint8_t kManualFanStepLarge = 10;

constexpr uint16_t kColorBackground = 0x0841;
constexpr uint16_t kColorSurface = 0x10C3;
constexpr uint16_t kColorSurfaceAlt = 0x18E4;
constexpr uint16_t kColorBorder = 0x39E7;
constexpr uint16_t kColorText = 0xFFFF;
constexpr uint16_t kColorMuted = 0xBDF7;
constexpr uint16_t kColorAccent = 0x2E7D;
constexpr uint16_t kColorOk = 0x07E0;
constexpr uint16_t kColorWarn = 0xFD20;
constexpr uint16_t kColorAlarm = 0xF800;
constexpr uint16_t kColorNavIdle = 0x2104;
constexpr uint16_t kColorNavActive = 0x041F;
constexpr uint16_t kColorButton = 0x2965;

}  // namespace Config

#if DEBUG_SERIAL_ENABLED && !USE_UART0_FOR_CLIMATE
#define DEBUG_LOGF(...) Serial.printf(__VA_ARGS__)
#else
#define DEBUG_LOGF(...) do { } while (0)
#endif
