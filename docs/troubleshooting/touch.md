# Troubleshooting: Touch

## Touch IRQ Works but Coordinates Are Wrong

If touch IRQ changes and raw values update, the touch hardware is working. The problem is calibration or coordinate mapping.

Record raw values at:

- Top left.
- Top right.
- Bottom left.
- Bottom right.
- Center.

Then adjust:

```cpp
TOUCH_RAW_X_MIN
TOUCH_RAW_X_MAX
TOUCH_RAW_Y_MIN
TOUCH_RAW_Y_MAX
TOUCH_SWAP_XY
TOUCH_INVERT_X
TOUCH_INVERT_Y
```

## No Touch Response

Check:

- Touch CS pin.
- Touch SPI pins.
- Touch IRQ pin.
- Separate SPI instance for XPT2046.
- Whether GPIO36/GPIO39 are used only as inputs.

## Wrong Button Hit Areas

If button presses work only at different screen positions:

- Rotation does not match coordinate mapping.
- X/Y are swapped.
- X or Y is inverted.
- Raw min/max values are wrong.

The UI should only use mapped coordinates in the 0..319 and 0..239 range.
