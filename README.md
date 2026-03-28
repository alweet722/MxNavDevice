# Navigation Display created specifically for NA and NB Miatas/MX-5

A real-time navigation display system for ESP32-based embedded devices. This project uses Bluetooth Low Energy (BLE) to receive turn-by-turn navigation directions and displays them on a TFT screen with animated direction icons and dynamic ETA/distance information.

## Features

- 📡 **Bluetooth LE Communication** - Receives navigation data from a companion mobile app or navigation service
- 🎨 **High-Quality TFT Display** - Real-time rendering of navigation instructions with custom fonts
- 🧭 **Turn-by-Turn Navigation** - Shows next instruction, distance, ETA, and exit numbers
- 🎭 **Direction Icons** - Navigation direction icons (arrive, continue, turn, fork, merge, etc.)
- 📄 **Multi-Page Display** - Navigate through multiple information screens with hardware buttons
- 🔆 **Backlight Control** - Automated LED backlight with smooth fade-in
- ⚡ **Multi-Task Architecture** - Dedicated UI rendering task with event-driven updates
- 💾 **Persistent Storage** - Uses LittleFS for fonts and assets with PSRAM support
- 🔌 **Flexible Configuration** - Build profiles for ESP32 and ESP32-S3 variants

## Hardware Requirements

### Supported Boards
- **ESP32** / ESP32-WROOM-32
- **ESP32-S3** (with PSRAM recommended)
- Should also work on **ESP32-C3**

### Display Connections
- TFT LCD with SPI interface (parallel pin configuration in TFT_eSPI)
- Backlight LED with PWM control
- Touch-capable display (optional, for future expansion)

### Input Controls
- 2x buttons for page navigation (GPIO pins configurable)

## Software Requirements

- **PlatformIO** (recommended) or Arduino IDE
- **Arduino Framework** for ESP32
- **NimBLE** - Bluetooth Low Energy stack for ESP32
- **TFT_eSPI** - Display driver library
- **LittleFS** - File system for asset storage

## Installation

### 1. Clone the Repository
```bash
git clone https://github.com/yourusername/nav_display.git
cd nav_display
```

### 2. Install Dependencies

Using PlatformIO:
```bash
platformio lib install
```

Or manually add to your libraries directory:
- NimBLE (via Arduino Library Manager)
- TFT_eSPI (via Arduino Library Manager)

### 3. Configure for Your Hardware

Edit `platformio.ini` to select your board:
```ini
[env:esp32dev]
# For standard ESP32-DevKit
platform = espressif32
board = esp32dev

# OR for ESP32-S3 with PSRAM:
[env:esp32-s3-n16r8]
platform = espressif32
board = esp32-s3-n16r8
```

### 4. Configure TFT_eSPI

Edit your local TFT_eSPI `User_Setup.h`:
- Set display driver (ILI9341, ST7789, etc.)
- Configure SPI pins for your hardware
- Set display resolution and rotation

## Building & Uploading

### Using PlatformIO

Build for your target environment:
```bash
platformio run -e esp32dev
```

Upload to board:
```bash
platformio upload -e esp32dev
```

Monitor serial output:
```bash
platformio run -e esp32dev -t monitor
```

### Using Arduino IDE

1. Copy project files to Arduino sketch directory
2. Install required libraries
3. Select board and COM port
4. Click Upload

## Project Structure

```
nav_display/
├── src/
│   ├── main.cpp                 # Entry point
│   ├── app/
│   │   ├── App.h/cpp           # Main application controller
│   ├── ble/
│   │   ├── BleNavServer.h/cpp   # BLE server and message handling
│   ├── model/
│   │   ├── NavModel.h/cpp       # Navigation data model
│   ├── ui/
│   │   ├── DisplayUI.h/cpp      # Display rendering engine
│   ├── util/
│   │   ├── NameParser.h/cpp     # Road name parsing utilities
│   └── assets/
│       ├── glyphs.h             # Navigation icon data
│       └── glyphs/              # Icon sources (SVG, PNG, Android XML)
├── data/
│   ├── fonts/                   # TrueType font files (.vlw format)
│   └── icons/                   # Display assets
├── test/                        # Unit tests
└── platformio.ini              # PlatformIO configuration
```

## Architecture

### Core Components

**App** - Main application orchestrator
- Initializes all subsystems
- Manages multi-tasking (UI task on Core 1)
- Handles button interrupts and page navigation
- Coordinates between BLE server and display UI

**BleNavServer** - Bluetooth Low Energy communication
- Advertises as a BLE GATT server
- Receives navigation data from companion device
- Triggers UI updates via callbacks
- Connection status monitoring

**NavModel** - Navigation data storage
- Stores current navigation state
- Manages instruction queue
- Distance, ETA, and turn information
- Connection status flags

**DisplayUI** - Display rendering
- Initializes and manages TFT display
- Renders navigation instructions with icons
- Supports multiple display pages
- Dynamic color scheme based on connection status
- Font caching and PSRAM optimization

**NameParser** - Utility for road name processing
- Parses and formats street/road names
- Handles special characters and abbreviations

## Configuration

### Build Flags

In `platformio.ini`:
```ini
build_flags =
  -D MX_5          # To show the MX-5 logo when idle
```
Or:
```ini
build_flags =
  -D MIATA         # To show the Miata logo when idle
```

### Serial Monitor
```ini
monitor_speed = 115200
monitor_filters = esp32_exception_decoder
```

### File System
- **LittleFS** partitioning configured in `default.csv`
- Font files stored in `/data/fonts/` directory
- Assets uploaded via SPIFFS/LittleFS

## Usage

### Companion Application Protocol

The device expects BLE GATT characteristics containing:
- Current navigation instruction type
- Distance to next instruction
- Current ETA
- Exit numbers
- Road names
- Connection/status information

### Hardware Controls

- **Next Button** (GPIO) - Advance to next display page
- **Prev Button** (GPIO) - Return to previous display page
- **Status LED** - Indicates connection and system status

### Display Pages

1. **Navigation Page** - Primary turn-by-turn view
2. **Summary Page** - Route overview and ETA
3. **Status Page** - Connection and system information
4. **Startup Page** - Splash screen until connected

## Building for Production

### Optimize for Size
```bash
platformio run -e esp32dev --target clean
platformio run -e esp32dev -e release
```

### Generate Firmware Binary
```bash
platformio run -e esp32dev --target buildfs
```

This creates:
- `.pio/build/esp32dev/firmware.bin` - Application firmware
- `.pio/build/esp32dev/spiffs.bin` - File system with fonts/assets

## Font Files

Fonts are pre-compiled in TrueType Visual Format (.vlw):
- **SF-Automaton18.vlw** - Small text (18pt)
- **SF-Automaton24.vlw** - Standard text (24pt)
- **SF-Automaton36.vlw** - Large text (36pt)
- **SF-Automaton48.vlw** - XL text (48pt)

To add new fonts:
1. Generate .vlw files using SPIFFS Font File Generator
2. Place in `data/fonts/`
3. Update font references in `DisplayUI.cpp`
4. Rebuild and upload file system

## Navigation Icons

40+ vector-based navigation direction icons:
- Arrive (left/right/straight)
- Depart
- Turn (left/right/sharp/slight)
- Round about
- New Name
- And more...

## Troubleshooting

### Display Not Initializing
- Verify SPI pin configuration in TFT_eSPI User_Setup.h
- Check display power supply
- Ensure CS, MOSI, CLK pins are correctly wired

### BLE Connection Issues
- Ensure NimBLE library is installed
- Check device name in `platformio.ini`
- Verify BLE permissions in companion app
- Use serial monitor to debug BLE callbacks

### Memory Issues (Out of RAM)
- Enable PSRAM if available (`board_build.psram = on`)
- Use `#ifdef BOARD_HAS_PSRAM` for dynamic allocation
- Check font cache size in DisplayUI.cpp

### Serial Monitor Not Working
- Install `esp32_exception_decoder` filter
- Verify USB cable supports data transfer
- Check board COM port selection in Device Manager

## Development

### Code Style
- **C++ Standard**: C++17
- **Architecture**: Event-driven with callbacks
- **Concurrency**: FreeRTOS tasks with synchronization
- **No RTOS Kernel Changes**: Uses standard Arduino/ESP-IDF defaults

### Testing

Unit tests in `test/` directory:
```bash
platformio test -e esp32dev
```

### Contributing

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit changes (`git commit -m 'Add amazing feature'`)
4. Push to branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## License

This project is provided as-is for personal and educational use.

## Support & Resources

- [PlatformIO Documentation](https://docs.platformio.org/)
- [Arduino-ESP32 GitHub](https://github.com/espressif/arduino-esp32)
- [NimBLE Documentation](https://github.com/h2zero/NimBLE-Arduino)
- [TFT_eSPI GitHub](https://github.com/Bodmer/TFT_eSPI)

## Acknowledgments

- Built with Arduino Framework and ESP-IDF
- Uses NimBLE for efficient Bluetooth Low Energy connectivity
- Display rendering with TFT_eSPI
- Navigation icons inspired by Android Material Design guidelines

---

**Last Updated:** March 2026  
**Status:** Active Development
