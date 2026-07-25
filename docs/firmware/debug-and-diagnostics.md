# Debug and Diagnostics

This project benefits from strong diagnostics because it involves multiple buses, connectors, and timing-sensitive peripherals.

## ESP2 Diagnostics

ESP2 may use USB Serial for diagnostics. The display UART must remain clean and contain only JSON Lines.

Useful debug categories:

- Boot information.
- I²C bus scan.
- PCA/TCA9548A channel selection.
- SHT31 sensor readings and errors.
- DS18B20 status.
- Fan PWM and tach RPM.
- Alarm state changes.
- UART status transmission and command parsing.

## I²C Diagnostics

At boot, report:

- SDA/SCL pins.
- I²C clock speed.
- Detected devices on the main bus.
- Whether the PCA/TCA at `0x70` is reachable.
- Per-channel SHT31 initialization and read state.

Common error labels:

- `OK`
- `TCA_SELECT_FAILED`
- `SHT31_BEGIN_FAILED`
- `READ_NAN`
- `TEMP_OUT_OF_RANGE`
- `HUMIDITY_OUT_OF_RANGE`
- `DS18B20_DISCONNECTED`
- `DS18B20_READ_FAILED`

## Fan Diagnostics

Log or display:

- Requested fan percentage.
- Effective fan percentage after mode/failsafe logic.
- Inverted hardware PWM value.
- Raw LEDC duty.
- Tach RPM.
- Fan failure timer state.

## ESP1 Diagnostics

Because ESP1 uses UART0 for communication, normal serial debug output must be disabled. Diagnostics should be shown on the display.

Suggested debug screen fields:

- Firmware version.
- Redraw counter.
- RX character count.
- RX line count.
- Valid status packet count.
- JSON parse error count.
- Buffer overflow count.
- Last valid status age.
- Offline state.
- Last raw line, truncated.
- Status age and RX age.
- Touch IRQ state.
- Touch pressure / pressed state.
- Touch raw X/Y.
- Touch mapped X/Y.
- A separate UART monitor with printable RX tail and the last three raw lines.

## UART Raw Test Mode

A display-side raw UART test mode is useful. It should:

- Show received characters or recent raw lines.
- Count live RX characters.
- Show time since last RX character.
- Avoid any `Serial.print()` output.

This mode helps distinguish wiring/baud problems from JSON parsing problems.
