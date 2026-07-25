# Display Unit

The display unit is the ESP1 human-machine interface. It displays status values and allows the user to select modes or mute the buzzer.

## Board

The current display board is an ESP32-2432S028 / ESP32-32E based 2.8" TFT touch board.

Typical components:

- ESP32E N4 module.
- 2.8" 320×240 ILI9341V TFT.
- XPT2046 resistive touch controller.
- 4-pin UART0 serial connector.

Board variants exist. Always verify the actual pinout if the display or touch behaves unexpectedly.

## Display Pinout

```cpp
#define TFT_CS    15
#define TFT_DC     2
#define TFT_SCLK  14
#define TFT_MOSI  13
#define TFT_MISO  12
#define TFT_RST   -1
#define TFT_BL    21
```

Backlight is controlled by GPIO21 on the tested board. It should be set once during display initialization:

```cpp
pinMode(TFT_BL, OUTPUT);
digitalWrite(TFT_BL, HIGH);
```

Avoid repeatedly toggling or PWM-driving the backlight during early debugging.

## Touch Pinout

```cpp
#define TOUCH_SCLK 25
#define TOUCH_MOSI 32
#define TOUCH_MISO 39
#define TOUCH_CS   33
#define TOUCH_IRQ  36
```

The touch controller may use a different SPI bus than the display. Use a separate SPI instance for XPT2046 if required.

## UART to ESP2

The 4-pin serial connector uses UART0:

```text
ESP1 TXD0 / GPIO1 -> ESP2 RX / GPIO16
ESP1 RXD0 / GPIO3 <- ESP2 TX / GPIO17
GND               <-> GND
VIN               <- 5 V
```

Because UART0 is used for ESP2 communication, the display firmware must not print debug logs to `Serial` in normal operation.

## Flashing Consideration

UART0 is also used for flashing and boot messages. During development, it may be necessary to disconnect the RX/TX lines between ESP1 and ESP2 while flashing ESP1.

A small jumper or DIP switch on the RX/TX lines is recommended for long-term serviceability.
