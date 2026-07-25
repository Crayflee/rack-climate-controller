# Troubleshooting: Fans

## Fan Does Not Spin

First isolate the fan from the controller.

1. Connect fan +12 V and GND directly to a bench supply.
2. Leave PWM open.
3. The fan should spin.
4. Ground PWM briefly.
5. The fan should stop or slow down.

If this works, the fan is healthy and the controller PWM path is suspect.

## PWM Path Holds Fan Off

With an NPN open-collector driver:

```text
GPIO HIGH -> transistor ON  -> PWM LOW
GPIO LOW  -> transistor OFF -> PWM HIGH/open
```

If the transistor is permanently on, the fan PWM input is held low and the fan may stop.

Fix: invert the hardware PWM output in firmware.

## Transistor Pinout

2N2222/PN2222 pinouts vary by package and manufacturer. Verify the exact E/B/C order for the installed part.

A swapped collector/emitter can cause strange behavior or constant conduction.

## Tach Signal Missing

Tach is only useful once the fan spins.

Check:

- Fan GND and ESP GND are common.
- Tach line goes to GPIO34.
- 10 kΩ pullup to 3.3 V is installed.
- Only one tach output is connected from the PST chain.

With a multimeter, tach may appear as an average voltage. A logic analyzer or oscilloscope is preferred.

## Fan Failure False Positive

If the PWM path is inverted incorrectly, the firmware may command 100 % while the hardware holds the fan off. This results in zero RPM and a false fan failure.

Confirm actual fan movement before trusting tach failure diagnostics.
