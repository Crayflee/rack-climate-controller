# Troubleshooting: Display

## UI Appears but Flickers

If all UI elements are visible but the screen flickers, the display pinout is likely mostly correct. Common causes:

- Full-screen redraws too often.
- `fillScreen()` called on every update.
- Backlight pin toggled repeatedly.
- Large areas cleared and redrawn every cycle.

Fixes:

- Set the backlight once during initialization.
- Use full refresh only on screen change.
- Update dynamic values with small dirty rectangles.
- Consider small TFT_eSPI sprites for frequently changing fields.

## Display Does Not Initialize

Check:

- TFT_eSPI is actually compiled with the correct pin configuration.
- `USER_SETUP_LOADED` or the correct setup file is active.
- Backlight pin state.
- Board variant pinout.
- Power supply stability.

## Backlight

The tested board uses GPIO21 for backlight:

```cpp
pinMode(TFT_BL, OUTPUT);
digitalWrite(TFT_BL, HIGH);
```

Some board variants may use inverted logic or a different pin.

## UART0 Side Effects

ESP1 uses UART0 for ESP2 communication. Boot messages can appear on this UART. ESP2 must ignore malformed JSON, and ESP1 must not print debug logs during normal operation.

## Board Variants

ESP32-2432S028 boards exist in multiple variants. If display, touch, or backlight behavior does not match expectations, verify the board markings, schematic, or working example code for that exact board.
