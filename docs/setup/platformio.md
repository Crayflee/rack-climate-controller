# PlatformIO Setup

Both firmware projects are intended to be built with PlatformIO and the Arduino framework.

## Install PlatformIO

On Linux, a clean approach is using `pipx`:

```bash
sudo apt install pipx python3-venv
pipx ensurepath
pipx install platformio
```

Restart the shell or source the updated path if needed.

## Build

From a firmware project directory:

```bash
pio run
```

## Upload

```bash
pio run -t upload
```

## Serial Monitor

```bash
pio device monitor -b 115200
```

For RackCoolerDisplay, remember that UART0 is used for ESP2 communication. Disconnect the ESP2 RX/TX link when flashing or when using UART0 for development.
