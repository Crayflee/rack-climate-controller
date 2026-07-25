# Sensor Board

The sensor distribution board is mounted in or near the rack and hosts the PCA/TCA9548A I²C multiplexer connection point.

## Purpose

The board reduces cable clutter by routing only one I²C bus from the climate control box to the rack. The individual SHT31 sensors are connected to the multiplexer channels locally.

## Multiplexer

Supported chips:

- PCA9548A
- TCA9548A

Both are 8-channel I²C multiplexers and are software-compatible for this project.

## Address Pins

For address `0x70`:

```text
A0 -> LOW
A1 -> LOW
A2 -> LOW
```

Recommended implementation:

```text
A0 -> 10 kΩ -> GND
A1 -> 10 kΩ -> GND
A2 -> 10 kΩ -> GND
```

Do not connect RESET to the address-pin pulldown network. RESET must be pulled high.

## Reset Pin

RESET is active-low.

```text
RESET -> 10 kΩ -> 3.3 V
```

Optional reset button:

```text
RESET -> push button -> GND
```

## Channel Assignment

| Channel | Sensor | Location |
|---:|---|---|
| 0 | SHT31 | Rack top |
| 1 | SHT31 | Rack middle |
| 2 | SHT31 | Rack bottom |
| 3 | SHT31 | Top space between rack and shelf |
| 4 | SHT31 | Room / ambient reference |
| 5–7 | Free | Future expansion |

## Debug-Friendly Board Design

For stripboard or perfboard builds, use screw terminals and test points for:

- VCC
- GND
- SDA
- SCL
- RESET
- A0
- A1
- A2
- Each channel's SDx/SCx pair

Before inserting the PCA/TCA breakout, measure the empty board for shorts:

```text
SDA -> GND: high impedance
SCL -> GND: high impedance
RESET -> GND: high impedance unless intentionally pulled
A0/A1/A2 -> GND: about 10 kΩ each
```

A low resistance such as a few tens of ohms from SDA to GND indicates a wiring or stripboard cut error.
