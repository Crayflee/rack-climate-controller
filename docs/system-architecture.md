# System Architecture

The Rack Climate Controller is a two-controller system. The climate controller is responsible for all real-time and safety-relevant logic. The display controller is only a human-machine interface.

## Design Goals

- Keep the rack temperature under control during warm days.
- Monitor multiple temperature zones inside and around the cabinet.
- Keep the main controller autonomous and safe even if the display is disconnected.
- Provide a local touch interface for mode selection and diagnostics.
- Keep the electrical design serviceable and debuggable.

## Controller Roles

### ESP2: RackCooler Climate Controller

ESP2 is the source of truth. It reads all sensors, calculates the control temperature, controls the fans, manages alarms, and exposes status data over UART.

Responsibilities:

- SHT31 temperature/humidity polling through a PCA/TCA9548A I²C multiplexer.
- DS18B20 box temperature polling.
- Main fan PWM output and tachometer measurement.
- Control-box fan output.
- Buzzer patterns for warnings and failures.
- Operating mode handling.
- Emergency/failsafe behavior.
- JSON status output over UART.
- JSON command input from the display.

### ESP1: RackCoolerDisplay HMI

ESP1 is not safety critical. It displays status values and sends explicit user commands.

Responsibilities:

- Receive JSON status lines from ESP2.
- Display temperatures, humidity, fan speed, alarms, and modes.
- Provide touch navigation and buttons.
- Send mode and buzzer commands to ESP2.
- Show communication, display, and touch diagnostics.

ESP1 must never implement its own fan-control or alarm decision logic.

## High-Level Data Flow

```mermaid
flowchart TD
    subgraph Rack[Network Rack]
        S1[SHT31 Rack Top]
        S2[SHT31 Rack Mid]
        S3[SHT31 Rack Bottom]
        S4[SHT31 Top Space]
        S5[SHT31 Room]
        FAN[3x 140 mm PWM Fan Cluster]
    end

    PCA[PCA/TCA9548A I2C Multiplexer]
    ESP2[ESP2 RackCooler\nAutonomous Climate Controller]
    BOX[Climate Control Box\n12 V PSU / Buck / Drivers]
    DS[DS18B20 Box Sensor]
    DISP[ESP1 RackCoolerDisplay\n2.8in TFT Touch]

    S1 --> PCA
    S2 --> PCA
    S3 --> PCA
    S4 --> PCA
    S5 --> PCA
    PCA <-->|I2C 50 kHz| ESP2
    DS --> ESP2
    ESP2 --> FAN
    ESP2 --> BOX
    ESP2 <-->|UART JSON Lines| DISP
```

## Sensor Layout

| PCA/TCA Channel | Sensor | Purpose |
|---:|---|---|
| 0 | Rack Top | Detect heat accumulation near the top of the cabinet. |
| 1 | Rack Mid | Monitor the central rack area. |
| 2 | Rack Bottom | Monitor intake/lower rack temperature. |
| 3 | Top Space | Monitor the space between rack and shelf. |
| 4 | Room | Ambient room reference temperature. |
| 5–7 | Reserved | Future expansion. |

The primary control temperature is:

```text
control_temp = max(rack_top, rack_mid, rack_bottom)
```

## Communication Contract

Communication between ESP2 and ESP1 uses UART at 115200 baud. Messages are JSON Lines: exactly one JSON object per line, terminated by `\n`.

- ESP2 sends `type:"status"` messages periodically.
- ESP1 sends `type:"cmd"` messages only after user interaction.
- ESP2 remains functional without ESP1.
- ESP1 treats ESP2 as the source of truth.

See [UART Protocol](firmware/uart-protocol.md).

## Safety Model

Safety-relevant behavior is implemented only on ESP2:

- Sensor failure forces emergency/failsafe behavior.
- Critical temperature forces maximum cooling.
- Fan failure can trigger alarms.
- Display communication loss does not disable control.

The display may show warnings, but it does not decide whether the system is safe.
