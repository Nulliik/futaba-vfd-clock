# Contribution Guidelines

The firmware in `firmware/` uses **PlatformIO** with the `nodemcuv2` environment; run the commands below from `firmware/`. Building requires Python and the PlatformIO CLI.

## Build Environment
- **Platform**: `espressif8266`
- **Board**: `nodemcuv2`
- **Framework**: `arduino`

## Test Commands
Run the following to compile the firmware:

```bash
platformio run
```

Use this to upload the firmware to the device:

```bash
platformio run --target upload
```

Monitor serial output with:

```bash
platformio device monitor
```

## Code Contribution Rules
- Firmware sources go in `firmware/src/`, local libraries in `firmware/lib/`, enclosure files in `cad/`, documentation and images in `docs/`.
- Document any new dependencies in `platformio.ini`.
- Ensure builds succeed by running the commands above before committing.
