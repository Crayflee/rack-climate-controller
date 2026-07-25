# Firmware

This directory is intended to contain the two PlatformIO firmware projects:

```text
firmware/RackCooler/
firmware/RackCoolerDisplay/
```

`RackCooler` runs on ESP2 and is the autonomous climate controller.

`RackCoolerDisplay` runs on ESP1 and is only the TFT touch HMI.

Keep both projects in the same repository so that protocol changes can be versioned together.
