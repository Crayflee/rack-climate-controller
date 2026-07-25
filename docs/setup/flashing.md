# Flashing

## ESP2 RackCooler

ESP2 can usually be flashed over USB while its UART2 link to ESP1 remains connected.

```bash
cd firmware/RackCooler
pio run -t upload
```

Use the serial monitor for USB debug logs:

```bash
pio device monitor -b 115200
```

## ESP1 RackCoolerDisplay

The display board uses UART0 for both flashing/debug and ESP2 communication through the 4-pin serial connector.

During flashing, disconnect ESP1 RX/TX from ESP2 or add a small jumper/DIP switch to isolate the link.

```bash
cd firmware/RackCoolerDisplay
pio run -t upload
```

## Boot Messages

ESP32 boot messages may appear on UART0. ESP2 must ignore malformed or non-JSON command lines received from the display UART.

RackCoolerDisplay must not print debug logs to `Serial` during normal operation.
