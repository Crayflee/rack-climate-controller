# Calibration

## Touch Calibration

The XPT2046 touch controller returns raw coordinates. These must be mapped to the 320×240 display coordinate system.

Use the dedicated Touch Calibration screen to record raw values at these points:

| Touch point | Raw X | Raw Y |
|---|---:|---:|
| Top left | TBD | TBD |
| Top right | TBD | TBD |
| Bottom left | TBD | TBD |
| Bottom right | TBD | TBD |
| Center | TBD | TBD |

Then configure:

```cpp
#define TOUCH_RAW_X_MIN 240
#define TOUCH_RAW_X_MAX 3800
#define TOUCH_RAW_Y_MIN 200
#define TOUCH_RAW_Y_MAX 3800
#define TOUCH_SWAP_XY 0
#define TOUCH_INVERT_X 0
#define TOUCH_INVERT_Y 0
```

Depending on board rotation, axes may need to be swapped or inverted.

## Fan RPM Calibration

PC fan tach signals commonly provide two pulses per revolution. Verify the firmware constant used for pulses per revolution against the actual fan behavior.

## Temperature Offset

If required, apply small offsets per sensor after comparing all sensors in the same environment. Do not compensate wiring or airflow placement issues with large offsets.


The current firmware already exposes live `Raw X`, `Raw Y`, `Map X`, `Map Y`, IRQ level, and pressure on the calibration screen, so corner capture should be done there instead of the generic debug overview.
