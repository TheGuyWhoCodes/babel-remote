# Babel Remote

A universal remote control built on ESP32, supporting IR and Bluetooth control for TVs, soundbars, Google TV, and more.

## Features

- **IR Control**: Send and learn IR codes for TVs, soundbars, receivers, and other IR devices
- **Bluetooth HID**: Control Google TV / Android TV devices via BLE
- **TFT Display**: Visual UI for device selection and remote feedback
- **Physical Buttons**: D-pad navigation, volume, power, and media controls
- **Multi-device Support**: Store profiles for up to 10 devices
- **IR Learning**: Learn IR codes from existing remotes

## Hardware Requirements

### Recommended Board
- Adafruit Feather ESP32-S3 (best BLE performance)
- Adafruit Feather ESP32 V2
- Any ESP32 DevKit board

### Components
- TFT Display (240x320 ILI9341 or similar)
- IR LED (940nm recommended)
- IR Receiver (TSOP38238 for learning, optional)
- Buttons (11 recommended for full functionality)
- 3.3V/5V power supply or LiPo battery

### Wiring

See `include/config.h` for pin assignments. Default configuration for Feather ESP32-S3:

| Component | Pin |
|-----------|-----|
| IR Send | GPIO 11 |
| IR Receive | GPIO 12 |
| TFT MOSI | GPIO 35 |
| TFT SCLK | GPIO 36 |
| TFT CS | GPIO 7 |
| TFT DC | GPIO 39 |
| TFT RST | GPIO 40 |
| Button Up | GPIO 1 |
| Button Down | GPIO 2 |
| Button Left | GPIO 3 |
| Button Right | GPIO 4 |
| Button Select | GPIO 5 |
| Button Back | GPIO 6 |
| Button Home | GPIO 8 |
| Button Power | GPIO 9 |
| Button Vol+ | GPIO 10 |
| Button Vol- | GPIO 13 |
| Button Mute | GPIO 14 |

## Building & Flashing

### Prerequisites
- [PlatformIO](https://platformio.org/) (VS Code extension recommended)

### Build
```bash
# For Adafruit Feather ESP32-S3
pio run -e feather_esp32s3

# For Adafruit Feather ESP32 V2
pio run -e feather_esp32_v2

# For generic ESP32
pio run -e esp32dev
```

### Flash
```bash
pio run -e feather_esp32s3 -t upload
```

### Monitor Serial Output
```bash
pio device monitor
```

## Usage

### Home Screen
- Use **Up/Down** to navigate menu
- Press **Select** to choose device or enter settings
- Long press **Back** to return to home from any screen

### Remote Mode
- **D-Pad**: Navigate menus on target device
- **Select**: Confirm/Enter
- **Back**: Go back
- **Home**: Home screen on target device
- **Vol +/-**: Volume control
- **Mute**: Mute toggle
- **Power**: Power on/off

### Pairing Google TV
1. Go to Settings > Pair Bluetooth
2. On Google TV, go to Settings > Remotes & Accessories > Pair remote
3. Select "Babel Remote" when it appears
4. Complete pairing

### Learning IR Codes
1. Go to Settings > IR Learn Mode
2. Point your existing remote at the IR receiver
3. Press the button you want to learn
4. Assign to a button on Babel Remote

## Architecture

```
babel-remote/
├── include/
│   ├── config.h              # Pin definitions, constants
│   ├── remote_codes.h        # IR code database
│   ├── ir_controller.h       # IR send/receive
│   ├── bluetooth_controller.h # BLE HID
│   ├── display_controller.h  # TFT display UI
│   ├── input_controller.h    # Button handling
│   └── storage_controller.h  # NVS/SPIFFS persistence
├── src/
│   ├── main.cpp              # Entry point, FreeRTOS tasks
│   ├── ir_controller.cpp
│   ├── bluetooth_controller.cpp
│   ├── display_controller.cpp
│   ├── input_controller.cpp
│   └── storage_controller.cpp
├── platformio.ini            # Build configuration
└── README.md
```

### FreeRTOS Tasks
- **InputTask** (Core 1, Priority 3): Button polling, event processing
- **DisplayTask** (Core 1, Priority 2): Screen updates
- **BLETask** (Core 0, Priority 1): Bluetooth handling

## Customization

### Adding New IR Codes
Edit `include/remote_codes.h` to add manufacturer codes:

```cpp
namespace IRCodes {
    constexpr uint64_t YOUR_DEVICE_POWER = 0x12345678;
    // ...
}
```

### Changing Pin Assignments
Edit `include/config.h` and modify the pin definitions for your board.

### Different Display
Edit `platformio.ini` build flags for your display driver (ILI9341, ST7789, etc.)

## Troubleshooting

### IR Not Working
- Verify IR LED is connected to PWM-capable pin
- Check LED polarity (long leg to GPIO, short to GND via resistor)
- Test with phone camera to see if LED lights up

### BLE Not Connecting
- Ensure device is in pairing mode
- Try forgetting and re-pairing
- Check ESP32 is advertising (serial monitor)

### Display Issues
- Verify SPI connections
- Check TFT_eSPI configuration in platformio.ini
- Try reducing SPI frequency

## License

MIT License - Feel free to modify and use for your projects.
