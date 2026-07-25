# Commissioning Checklist

Use this checklist when bringing the system up after wiring changes.

## 1. Power Checks

Before inserting controller boards:

- Verify 12 V rail polarity.
- Verify 5 V buck output.
- Verify there is no short between VCC and GND.
- Verify mains wiring is enclosed and separated.

## 2. ESP2 Basic Boot

- Flash RackCooler firmware.
- Confirm boot logs over USB.
- Confirm stored mode/default mode loading.
- Confirm boot fan and buzzer tests.

## 3. I²C Sensor Bus

- Confirm main I²C scan finds PCA/TCA at `0x70`.
- Confirm channels 0–4 can be selected.
- Confirm each SHT31 returns temperature and humidity.
- Confirm DS18B20 returns a valid temperature.

## 4. Fan Path

- Test one fan directly on 12 V/GND with PWM open.
- Confirm fan stops or slows when PWM is grounded.
- Confirm PWM path works through ESP2 with inverted output logic.
- Confirm tach RPM is read on GPIO34 with external pullup.

## 5. Display

- Flash RackCoolerDisplay.
- Confirm display initializes.
- Confirm touch IRQ and raw coordinates change on touch.
- Calibrate mapped touch coordinates.
- Confirm no excessive flicker during normal updates.

## 6. UART

- Confirm ESP2 sends JSON status lines on GPIO17.
- Confirm ESP1 RX character count increases.
- Confirm valid status packet count increases.
- Confirm display values match ESP2 debug values.
- Confirm commands from ESP1 are received by ESP2.

## 7. Safety Behavior

- Simulate sensor failure if practical.
- Confirm emergency/failsafe fan output.
- Confirm buzzer warning behavior.
- Confirm display loss does not stop ESP2 control.
