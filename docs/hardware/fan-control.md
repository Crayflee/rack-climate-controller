# Fan Control

The rack exhaust is handled by a cluster of three 140 mm 4-pin PWM fans. The current build uses Arctic P14 Pro PST fans in a shared-control configuration.

## Fan Cluster

The PST chain shares power and PWM control. Only one tach signal should be connected to ESP2 during debugging and normal RPM measurement.

| Signal | Description |
|---|---|
| +12 V | Fan power rail. |
| GND | Fan ground, shared with ESP2 ground. |
| PWM | 25 kHz control input, open-collector/open-drain style. |
| TACH | Open-collector tachometer output. |

## Basic Fan Test

A 4-pin PC PWM fan should run when only +12 V and GND are connected and the PWM wire is left open.

Test sequence:

1. Connect fan +12 V and GND directly to a bench supply.
2. Leave PWM open.
3. The fan should run.
4. Temporarily connect PWM to GND.
5. The fan should stop or slow down significantly.

If this works, the fan is healthy and the issue is likely in the PWM path.

## PWM Driver

The ESP32 drives the fan PWM line through an NPN open-collector stage:

```text
GPIO25 -> 1 kΩ -> NPN base
NPN emitter -> GND
NPN collector -> fan PWM
```

This driver inverts the logic:

```text
GPIO HIGH -> transistor ON  -> fan PWM LOW
GPIO LOW  -> transistor OFF -> fan PWM open/HIGH
```

Firmware must therefore invert the value written to the hardware PWM output.

For an 8-bit LEDC channel:

```cpp
uint8_t requestedPercent = constrain(percent, 0, 100);
uint8_t hwPercent = 100 - requestedPercent;
uint32_t duty = map(hwPercent, 0, 100, 0, 255);
ledcWrite(channel, duty);
```

Internally and in UART status messages, the firmware should still report the real requested fan percentage, not the inverted hardware value.

## Tach Input

The tach output is open-collector and requires an external pullup:

```text
Fan TACH -> GPIO34
Fan TACH -> 10 kΩ -> 3.3 V
Fan GND  -> ESP GND
```

GPIO34 is input-only and has no internal pullup.

## Fan Failure Detection

The intended logic is:

```text
If commanded main fan PWM > 25% and RPM remains 0 for more than 10 seconds:
    trigger fan failure alarm
```

Only evaluate tach failure once the PWM path is known to work and the fans actually spin.
