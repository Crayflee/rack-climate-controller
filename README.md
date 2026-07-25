# Rack Climate Controller

An ESP32-based climate, fan-control, and monitoring system for a closed network cabinet or homelab rack.

The project is split into two controllers:

- **RackCooler / ESP2**: autonomous climate controller for sensors, fan control, alarms, and failsafe behavior.
- **RackCoolerDisplay / ESP1**: separate 2.8" TFT touch display used as the local HMI.

The climate controller remains fully functional without the display. The display only shows status data and sends explicit user commands.

> Project status: active work in progress. ESP2 control, sensing, alarms, and UART status exchange are functional. ESP1 now includes dedicated touch calibration, UART raw monitoring, and display-side diagnostics; remaining work is mainly refinement, validation, and hardware bring-up polish.

---

## Features

- 5× SHT31 temperature and humidity sensors through a PCA/TCA9548A I²C multiplexer.
- 1× DS18B20 temperature sensor inside the climate control box.
- 3× 140 mm PWM main exhaust fans for the rack.
- Additional control-box fan.
- Active buzzer for warnings and critical faults.
- Autonomous failsafe behavior on the climate controller.
- Operating modes: Auto, Silent, Performance, Manual, Emergency.
- UART communication between controller and display using JSON Lines.
- 2.8" ILI9341 TFT with XPT2046 resistive touch panel.
- Built-in diagnostics for sensors, fans, display, touch, and UART.

---

## System Overview

```mermaid
flowchart LR
    ESP1["ESP1 / RackCoolerDisplay<br/>2.8 in TFT Touch HMI"] <-->|"UART JSON Lines"| ESP2["ESP2 / RackCooler<br/>Climate Controller"]

    ESP2 --> FAN["3x Arctic P14 Pro PST<br/>Main Fan Cluster"]
    ESP2 --> BOXFAN["Control Box Fan"]
    ESP2 --> BUZZER["Active Buzzer"]
    ESP2 --> DS18B20["DS18B20<br/>Box Temperature"]

    ESP2 -->|"I2C 50 kHz"| PCA["PCA/TCA9548A<br/>I2C Multiplexer"]
    PCA --> S1["SHT31 Rack Top"]
    PCA --> S2["SHT31 Rack Mid"]
    PCA --> S3["SHT31 Rack Bottom"]
    PCA --> S4["SHT31 Top Space"]
    PCA --> S5["SHT31 Room"]
```
## Repository Structure

```text
rack-climate-controller/
├── README.md
├── LICENSE
├── THIRD_PARTY_NOTICES.md
├── docs/
│   ├── system-architecture.md
│   ├── hardware/
│   │   ├── wiring.md
│   │   ├── climate-controller-box.md
│   │   ├── display-unit.md
│   │   ├── sensor-board.md
│   │   ├── fan-control.md
│   │   └── safety.md
│   ├── firmware/
│   │   ├── esp2-rackcooler.md
│   │   ├── esp1-rackcooler-display.md
│   │   ├── uart-protocol.md
│   │   ├── control-logic.md
│   │   └── debug-and-diagnostics.md
│   ├── mechanical/
│   │   ├── enclosure.md
│   │   ├── rack-modification.md
│   │	├── third-party-models.md
│   │   └── airflow.md
│   ├── setup/
│   │   ├── platformio.md
│   │   ├── flashing.md
│   │   ├── calibration.md
│   │   └── commissioning.md
│   └── troubleshooting/
│       ├── i2c.md
│       ├── fans.md
│       ├── display.md
│       ├── touch.md
│       └── uart.md
├── firmware/
│   ├── RackCooler/
│   └── RackCoolerDisplay/
├── hardware/
├── mechanical/
└── images/
```

---

## Documentation

Start here:

- [System Architecture](docs/system-architecture.md)
- [Wiring](docs/hardware/wiring.md)
- [UART Protocol](docs/firmware/uart-protocol.md)
- [ESP2 RackCooler Firmware](docs/firmware/esp2-rackcooler.md)
- [ESP1 RackCoolerDisplay Firmware](docs/firmware/esp1-rackcooler-display.md)
- [Troubleshooting: I²C](docs/troubleshooting/i2c.md)
- [Troubleshooting: Fans](docs/troubleshooting/fans.md)
- [Troubleshooting: Display](docs/troubleshooting/display.md)

---

## Safety Notice

The climate control box contains an internal 230 V AC power supply. Mains voltage is dangerous and can be lethal. Work on mains wiring must only be performed by qualified people with the required knowledge and precautions. Low-voltage circuitry and mains wiring must be mechanically and electrically separated.

See [Safety](docs/hardware/safety.md).

---

## License

MIT License. See [LICENSE](LICENSE).
