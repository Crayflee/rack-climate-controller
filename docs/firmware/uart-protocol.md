# UART JSON Lines Protocol

RackCooler and RackCoolerDisplay communicate using UART at 115200 baud. The protocol uses JSON Lines: one complete JSON object per line, terminated by `\n`.

## UART Parameters

| Parameter | Value |
|---|---|
| Baud rate | 115200 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Framing | JSON Line, newline terminated |

## Physical Connection

```text
ESP2 GPIO17 TX -> ESP1 GPIO3 RXD0
ESP2 GPIO16 RX <- ESP1 GPIO1 TXD0
GND            <-> GND
```

## Status Message

Direction: ESP2 → ESP1

Interval target: approximately 500 ms.

Example:

```json
{"type":"status","mode":"auto","rack_top":26.59,"rack_mid":24.94,"rack_bottom":26.13,"topspace":24.83,"room":25.32,"box":27.69,"rh_top":54.30,"rh_mid":58.89,"rh_bottom":56.39,"rh_topspace":59.53,"rh_room":61.97,"fan_pwm":35,"fan_rpm":720,"boxfan_pwm":0,"alarm":false,"alarm_type":"none","buzzer_muted":false,"error":null}
```

### Status Fields

| Field | Type | Description |
|---|---|---|
| `type` | string | Must be `status`. |
| `mode` | string | Current effective or selected mode, depending on firmware implementation. |
| `rack_top` | number | Rack top temperature in °C. |
| `rack_mid` | number | Rack middle temperature in °C. |
| `rack_bottom` | number | Rack bottom temperature in °C. |
| `topspace` | number | Temperature above the rack / shelf gap in °C. |
| `room` | number | Room reference temperature in °C. |
| `box` | number | Climate control box temperature in °C. |
| `rh_top` | number | Rack top relative humidity in %. |
| `rh_mid` | number | Rack middle relative humidity in %. |
| `rh_bottom` | number | Rack bottom relative humidity in %. |
| `rh_topspace` | number | Top-space relative humidity in %. |
| `rh_room` | number | Room relative humidity in %. |
| `fan_pwm` | integer | Main fan command in percent, not inverted hardware duty. |
| `fan_rpm` | integer | Main fan tachometer RPM. |
| `boxfan_pwm` | integer | Control-box fan output in percent. |
| `alarm` | boolean | Whether an alarm is active. |
| `alarm_type` | string | Active alarm type. |
| `buzzer_muted` | boolean | Whether the ESP2 alarm buzzer is currently muted. |
| `error` | string or null | Optional error text. |

## Allowed Modes

| Mode | Meaning |
|---|---|
| `auto` | Normal automatic control. |
| `silent` | Noise-reduced mode with higher temperature thresholds. |
| `performance` | More aggressive cooling. |
| `manual` | User-selected main fan PWM, still overridden by safety rules. |
| `emergency` | Failsafe state controlled by ESP2 only. |

The display should never send `emergency` as a user command. It should only display it.

## Alarm Types

| Alarm type | Meaning |
|---|---|
| `none` | No active alarm. |
| `sensor_failure` | One or more required sensors failed. |
| `fan_failure` | Main fan command is active but tach RPM remains zero. |
| `rack_critical` | Rack temperature is critically high. |
| `box_critical` | Control-box temperature is critically high. |
| `unknown` | Unknown or unmapped alarm type. |

## Command Messages

Direction: ESP1 → ESP2

Commands must also be newline-terminated JSON objects.

### Mode Commands

```json
{"type":"cmd","mode":"auto"}
{"type":"cmd","mode":"silent"}
{"type":"cmd","mode":"performance"}
{"type":"cmd","mode":"manual","fan_pwm":50}
```

### Buzzer Commands

```json
{"type":"cmd","buzzer":"mute"}
{"type":"cmd","buzzer":"unmute"}
```

## Robustness Requirements

Both firmwares should:

- Ignore malformed JSON without blocking.
- Ignore unknown message types.
- Ignore unknown modes or command fields.
- Limit receive buffers.
- Parse only complete newline-terminated messages.
- Avoid printing debug text to the communication UART.

## Display Timeout

RackCoolerDisplay should show offline/no-data status if no valid status packet is received for more than 3000 ms.

ESP2 must continue controlling the rack regardless of display state.
