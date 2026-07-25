# ESP1 Firmware: RackCoolerDisplay

RackCoolerDisplay is the display and touch HMI firmware. It runs on the ESP32-2432S028 / ESP32-32E display board.

## Responsibilities

- Display status values received from ESP2.
- Provide touch navigation.
- Send explicit user commands to ESP2.
- Show diagnostics for display, touch, and UART.
- Avoid all safety-relevant decisions.

ESP1 must never implement fan-control or alarm logic. ESP2 is the source of truth.

## Hardware

- ILI9341V 320×240 TFT.
- XPT2046 resistive touch controller.
- UART0 serial connector for communication with ESP2.

## UART0 Limitation

The display board uses UART0 for the 4-pin serial connector.

```text
ESP1 TXD0 / GPIO1 -> ESP2 RX / GPIO16
ESP1 RXD0 / GPIO3 <- ESP2 TX / GPIO17
```

Because UART0 is used for ESP2 communication, normal debug logs must not be printed via `Serial`.

Recommended compile-time flags:

```cpp
#define USE_UART0_FOR_CLIMATE 1
#define DEBUG_SERIAL_ENABLED 0
```

## Project Structure

Suggested structure:

```text
RackCoolerDisplay/
├── platformio.ini
├── src/
│   ├── main.cpp
│   ├── config.cpp
│   ├── state.cpp
│   ├── display_manager.cpp
│   ├── touch_manager.cpp
│   ├── communication.cpp
│   ├── ui_manager.cpp
│   └── screens.cpp
└── include/
    ├── config.h
    ├── state.h
    ├── display_manager.h
    ├── touch_manager.h
    ├── communication.h
    ├── ui_manager.h
    └── screens.h
```

## Display Handling

The display should be initialized once and then updated carefully to avoid flicker.

Recommendations:

- Do not call `fillScreen()` on every redraw.
- Draw static screen elements only on screen change or full refresh.
- Update dynamic values using small dirty rectangles.
- Consider small TFT_eSPI sprites for frequently changing value fields.
- Keep the backlight pin stable during normal operation.

## Touch Handling

The touch system should map raw XPT2046 readings into 320×240 screen coordinates.

Configuration values should be kept in `config.h`:

```cpp
#define TOUCH_RAW_X_MIN 240
#define TOUCH_RAW_X_MAX 3800
#define TOUCH_RAW_Y_MIN 200
#define TOUCH_RAW_Y_MAX 3800
#define TOUCH_SWAP_XY 0
#define TOUCH_INVERT_X 0
#define TOUCH_INVERT_Y 0
```

Final values must be determined by touching known screen corners.

## UI Screens

Current screens:

- Dashboard
- Sensors
- Fans
- Modes
- Alarms
- Debug
- Touch Calibration
- UART Monitor

The debug screen now shows redraw count, UART counters, status/RX age, last raw line, and compact touch diagnostics. Separate Touch Calibration and UART Monitor screens are available for bring-up and troubleshooting.

## State Handling

The display must not optimistically show a mode change as confirmed. It may show that a command was sent, but the active mode should update only after ESP2 reports the new mode in a status packet.

## Offline Handling

If no valid status packet is received for more than 3000 ms, the display should show offline/no-data state and keep the last values visually distinct or replaced with `--`.

No automatic control commands should be sent when offline.


## Diagnostic Compile-Time Flags

Useful display-side flags in `config.h`:

```cpp
#define DISPLAY_UART_RAW_TEST 0
```

If `DISPLAY_UART_RAW_TEST` is enabled, the display boots directly into the raw UART monitor and suppresses the normal UI. This is useful when verifying only the live data path from ESP2.
