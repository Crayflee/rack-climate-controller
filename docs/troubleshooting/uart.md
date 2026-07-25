# Troubleshooting: UART

## Expected Data Path

```text
ESP2 GPIO17 TX -> ESP1 GPIO3 RXD0
ESP2 GPIO16 RX <- ESP1 GPIO1 TXD0
GND            <-> GND
```

Baud rate: 115200.

## Display Receives No Values

Use the display debug screen.

| Debug value | Interpretation |
|---|---|
| RX chars does not increase | No live UART data reaches ESP1. |
| RX chars increases, RX lines does not | No newline or corrupted stream. |
| RX lines increases, valid status remains 0 | Lines are not valid `type:"status"` JSON packets. |
| Valid status increases, values not shown | Display parsing/state/rendering issue. |
| JSON errors increase | Invalid or truncated JSON. |

## Last Raw Line Shows Boot Text

A raw line such as `0x400805e4` is an ESP32 boot trace, not a RackCooler status packet.

If only boot text is seen, but no live JSON status:

- Check RX/TX wiring.
- Check that ESP2 actually sends status on GPIO17 / Serial2.
- Check that ESP1 reads from `Serial` when using UART0.
- Check common ground.

## Debug Text on Communication UART

The communication UART must contain only JSON Lines. Debug lines such as `[SENSORS] ...` must not be sent to ESP1.

Allowed:

- ESP2 USB Serial debug output.
- ESP2 Serial2 JSON status to display.

Not allowed:

- ESP2 debug logs on Serial2.
- ESP1 `Serial.print()` debug logs during normal operation.

## Mirror Status Debug

The current firmware does not implement a dedicated `DEBUG_MIRROR_STATUS_JSON_TO_USB` switch. The closest built-in option is enabling verbose UART debug so the transmitted JSON payload is also logged on USB Serial while still being sent on `Serial2`. If you document or add a dedicated mirror flag later, keep it separate from the communication UART.

## Newline Termination

Every JSON message must end with `\n`. The receiver should parse only complete lines.
