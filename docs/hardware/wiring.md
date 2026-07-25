# Wiring

This document describes the electrical wiring of the Rack Climate Controller.

## ESP2 Climate Controller Pinout

| GPIO | Function | Notes |
|---:|---|---|
| GPIO34 | Main fan tach input | Input-only, external 10 kΩ pullup to 3.3 V. |
| GPIO25 | Main fan PWM output | NPN/open-collector driver; hardware signal is inverted. |
| GPIO27 | Active buzzer output | Driven through an NPN transistor. |
| GPIO26 | Control-box fan output | Driven through an NPN transistor. |
| GPIO21 | I²C SDA | Through 47 Ω series resistor and 4,7k Ω pullup to the sensor bus. |
| GPIO22 | I²C SCL | Through 47 Ω series resistor and 4,7k Ω pullup to the sensor bus. |
| GPIO32 | DS18B20 1-Wire data | 4.7 kΩ pullup to 3.3 V. |
| GPIO17 | UART TX to ESP1 | JSON status to the display. |
| GPIO16 | UART RX from ESP1 | Commands from the display. |

## ESP1 Display Unit UART

The display board uses its 4-pin serial connector, which is connected to UART0.

| ESP1 | Connection | ESP2 |
|---|---|---|
| TXD0 / GPIO1 | → | GPIO16 / RX |
| RXD0 / GPIO3 | ← | GPIO17 / TX |
| GND | ↔ | GND |
| VIN | ← | 5 V |

> Because UART0 is used for communication with ESP2, the display firmware must not write debug logs using `Serial.print()` during normal operation.

## GX12 Fan Cluster Connector

| GX12 Pin | Signal | Wire color |
|---:|---|---|
| 1 | PWM | Yellow |
| 2 | TACH | White |
| 3 | +12 V | Red |
| 4 | GND | Black |

GX12 pin numbering can be mirrored depending on whether the connector is viewed from the solder side or the front side. Always verify the actual wiring with a multimeter.

## GX12 Sensor Bus Connector

| GX12 Pin | Signal | Wire color |
|---:|---|---|
| 1 | VCC / 3.3 V | Red |
| 2 | GND | Black |
| 3 | SDA | White |
| 4 | SCL | Yellow |

## I²C Sensor Bus

```text
ESP2 GPIO21 SDA -> 47 Ω -> 4,7k Ω pullup -> GX12 Sensor Pin 3 -> PCA/TCA SDA
ESP2 GPIO22 SCL -> 47 Ω -> 4,7k Ω pullup -> GX12 Sensor Pin 4 -> PCA/TCA SCL
ESP2 3V3        -> GX12 Sensor Pin 1 -> PCA/TCA VCC
ESP2 GND        -> GX12 Sensor Pin 2 -> PCA/TCA GND
```


## PCA/TCA9548A Addressing

| Pin | State | Meaning |
|---|---|---|
| A0 | LOW | Address bit 0 = 0 |
| A1 | LOW | Address bit 1 = 0 |
| A2 | LOW | Address bit 2 = 0 |

With A0/A1/A2 tied low, the I²C address is:

```text
0x70
```

Recommended wiring:

```text
A0    -> 10 kΩ -> GND
A1    -> 10 kΩ -> GND
A2    -> 10 kΩ -> GND
RESET -> 10 kΩ -> 3.3 V
```

RESET is active-low and must be high during normal operation.

## Main Fan PWM Driver

The main fan PWM path uses an NPN transistor as an open-collector driver.

```text
ESP GPIO25 -> 1 kΩ -> NPN base
NPN emitter -> GND
NPN collector -> fan PWM
```

This circuit inverts the PWM signal:

```text
GPIO HIGH -> transistor ON  -> fan PWM LOW
GPIO LOW  -> transistor OFF -> fan PWM open/HIGH
```

Therefore the firmware must invert the hardware PWM output.

## Fan Tach Input

```text
Fan TACH -> GPIO34
Fan TACH -> 10 kΩ -> 3.3 V
Fan GND  -> ESP GND
```

GPIO34 has no internal pullup. The external pullup is mandatory.

## DS18B20

```text
DS18B20 VCC  -> 3.3 V
DS18B20 GND  -> GND
DS18B20 DATA -> GPIO32
DATA         -> 4.7 kΩ -> 3.3 V
```
