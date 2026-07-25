# ESP2 Firmware: RackCooler

RackCooler is the autonomous climate controller firmware. It runs on the ESP2 controller inside the climate control box.

## Responsibilities

- Poll rack and ambient sensors.
- Calculate the control temperature.
- Control the main rack fan cluster.
- Control the climate-box fan.
- Monitor tach RPM.
- Detect sensor and fan failures.
- Manage warnings, alarms, and emergency mode.
- Send status data to RackCoolerDisplay.
- Receive explicit commands from RackCoolerDisplay.

## Project Structure

Suggested structure:

```text
RackCooler/
├── platformio.ini
├── src/
│   ├── main.cpp
│   ├── config.cpp
│   ├── sensors.cpp
│   ├── fan_controller.cpp
│   ├── alarm_manager.cpp
│   ├── communication.cpp
│   └── system_manager.cpp
└── include/
    ├── config.h
    ├── state.h
    ├── sensors.h
    ├── fan_controller.h
    ├── alarm_manager.h
    ├── communication.h
    └── system_manager.h
```

## Sensors

### SHT31 Sensors

Five SHT31 sensors are connected through a PCA/TCA9548A multiplexer at address `0x70`.

| Channel | Name |
|---:|---|
| 0 | Rack Top |
| 1 | Rack Mid |
| 2 | Rack Bottom |
| 3 | Top Space |
| 4 | Room |

I²C speed target: 50 kHz.

### DS18B20

The DS18B20 measures the temperature inside the climate control box.

```text
GPIO32 = 1-Wire data
```

## Fan Control

### Main Fan Cluster

```text
GPIO25 = main fan PWM output
GPIO34 = main fan tach input
```

The PWM hardware path is inverted by the NPN open-collector stage. The firmware must invert only the hardware output. Internal status values and UART status fields must still use the real fan percentage.

### Control-Box Fan

```text
GPIO26 = control-box fan output
```

## Buzzer

```text
GPIO27 = active buzzer output
```

Suggested patterns:

- Warning: one short beep every 10 seconds.
- Critical/failure: three short beeps every 5 seconds.
- Buzzer mute can be requested by the display and should expire after a defined timeout.

## Operating Modes

- Auto
- Silent
- Performance
- Manual
- Emergency

Emergency is controlled internally by ESP2 and must not be treated as a normal user-selectable mode.

## Scheduling

The firmware should avoid blocking calls and use `millis()` scheduling.

Suggested intervals:

| Task | Interval |
|---|---:|
| Sensor polling | 2000 ms |
| Fan control update | 1000 ms |
| Alarm check | 500 ms |
| Status UART output | 500 ms |
| UART receive | Continuously, non-blocking |

## Communication

ESP2 sends JSON status messages to ESP1 and receives JSON command messages from ESP1.

See [UART Protocol](uart-protocol.md).

## Debugging

USB serial debug output is allowed for ESP2, as long as it is not sent to the ESP1 communication UART.

The communication UART must contain only JSON Lines intended for the display.
