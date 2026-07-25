# Troubleshooting: I²C

## PCA/TCA Not Found

Expected boot result:

```text
I2C device at 0x70 found
```

If the scan finds zero devices, check:

- VCC and GND at the PCA/TCA board.
- Common ground between ESP2 and the sensor board.
- SDA/SCL continuity from ESP2 to the multiplexer main bus.
- SDA/SCL not swapped.
- ESP connected to main SDA/SCL, not SD0/SC0.
- RESET pulled high.
- A0/A1/A2 set correctly.

## RESET Pin

RESET is active-low. It must be high during normal operation.

```text
RESET -> 10 kΩ -> 3.3 V
```

A RESET voltage near 0 V keeps the chip disabled.

Do not connect RESET to the A0/A1/A2 pulldown network.

## Address Pins

For address `0x70`:

```text
A0 = LOW
A1 = LOW
A2 = LOW
```

Use separate pulldowns if future address changes should be possible.

## SDA or SCL Held Low

Idle I²C lines should be high:

```text
SDA ≈ 3.3 V
SCL ≈ 3.3 V
```

If either line is low, look for:

- Solder bridge.
- Wrong stripboard cut.
- Sensor board pulling the bus down.
- SDA/SCL connected to GND through a misplaced resistor.
- Pullups to the wrong rail.

## Stripboard Debugging

With the PCA/TCA breakout removed and power off:

```text
SDA -> GND: high impedance
SCL -> GND: high impedance
SDA -> SCL: high impedance
A0/A1/A2 -> GND: about 10 kΩ each
RESET -> GND: high impedance unless intentionally connected
```

A low value such as 35 Ω from SDA to GND indicates a wiring fault.

## Pullups

Many breakout boards already include pullups. Too many parallel pullups can make the bus harder to pull low, but missing pullups or pullups to 5 V are more serious.

For ESP32, SDA/SCL must not be pulled up to 5 V.
