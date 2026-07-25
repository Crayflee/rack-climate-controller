# Control Logic

The climate control logic runs entirely on ESP2.

## Control Temperature

The main control value is the maximum of the three rack sensors:

```text
control_temp = max(rack_top, rack_mid, rack_bottom)
```

Top-space and room sensors provide context but are not the primary control input.

## Main Fan Curves

### Auto

| Control temperature | Main fan PWM |
|---|---:|
| < 25 °C | 20 % |
| 25–28 °C | 35 % |
| 28–31 °C | 55 % |
| 31–34 °C | 75 % |
| >= 35 °C | 100 % |

### Silent

| Control temperature | Main fan PWM |
|---|---:|
| < 27 °C | 0 % |
| 27–30 °C | 20 % |
| 30–33 °C | 35 % |
| >= 33 °C | 60 % |
| >= 35 °C | Emergency / 100 % |

### Performance

| Control temperature | Main fan PWM |
|---|---:|
| < 25 °C | 35 % |
| 25–28 °C | 50 % |
| 28–31 °C | 70 % |
| 31–34 °C | 90 % |
| >= 35 °C | 100 % |

### Manual

Manual mode allows the user to select a fan percentage. Safety and emergency overrides still apply.

## Hysteresis

A hysteresis of approximately 1.5 °C is recommended to avoid frequent switching between adjacent fan levels.

## Control-Box Fan Curve

Based on DS18B20 box temperature:

| Box temperature | Box fan PWM |
|---|---:|
| < 35 °C | 0 % |
| 35–42 °C | 40 % |
| 42–50 °C | 70 % |
| >= 50 °C | 100 % |
| >= 55 °C | Critical alarm |

## Alarm Conditions

| Condition | Action |
|---|---|
| Rack temperature >= 35 °C | Emergency / main fan 100 %. |
| Box temperature >= 55 °C | Critical alarm. |
| Required sensor failure for 2 consecutive sensor polls | Emergency / main fan 100 %. |
| Fan commanded > 25 % and RPM = 0 for > 10 s | Fan failure alarm. |

## Boot Behavior

Suggested boot sequence:

- Main fan 100 % for 3 seconds.
- Box fan 100 % for 2 seconds.
- Short buzzer test beep.
- Enter stored/default mode after boot test.

Emergency mode must not be persisted as the normal mode.
