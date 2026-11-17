# hw-playground

A collection of ESP8266/ESP32 hardware projects, plus general-purpose
tooling for working with these boards on Windows and Linux.

## Projects

### [`projects/esp32_firmware/`](projects/esp32_firmware/) — Glass Cockpit
DIY car glass cockpit (artificial horizon / AHRS) using an ESP32, a 1.28"
round GC9A01 IPS display, and either an MPU6050 IMU or a Samsung Galaxy
Watch 4 as the motion sensor. Companion Android/Wear OS apps live in
[`projects/esp32_firmware/android/`](projects/esp32_firmware/android/).

### [`projects/weather/`](projects/weather/) — Clock + Weather Station
ESP32-C3 + SSD1306 OLED showing NTP-synced time and live weather
(OpenWeatherMap), with a background WiFi/NTP retry design and a random
"easter egg" (Clawd/UFO bitmap) page. Includes a parametric OpenSCAD 3D
enclosure in [`projects/weather/enclosure/`](projects/weather/enclosure/).

More hardware projects will land under `projects/` as new modules arrive.

### [`tools/esp/`](tools/esp/) — ESP dev tools
General-purpose scripts and example firmware for ESP8266/ESP32 bring-up:
a serial monitor with screen+file logging, a flash read/write wrapper, an
I2C bus scanner, and ESP-IDF examples (`hello_world`, `blink_button_test`,
`public_ip_logger`).

### [`tools/board_manager/`](tools/board_manager/) — Board manager
CLI + desktop GUI app for identifying/flashing/reading/erasing ESP8266/
ESP32 boards over USB serial, plus SWD/CMSIS-DAP debug-probe operations
(connect/flash a target via OpenOCD, e.g. a Raspberry Pi Debug Probe
talking to a TI MSP432/Tiva-C board) — cross-platform (Windows/Linux).
Formerly `esp_manager`, renamed once it grew past ESP-only scope.

### [`docs/esp_boards/`](docs/esp_boards/) — Board inventory
Tracks every physical ESP board in this collection: which USB-UART chip it
uses, driver download links, measured specs (chip, cores, flash size), and
troubleshooting notes for common issues (driver Code 28, unresponsive
boards, etc.).

## Getting started with an unknown/new board

1. See [`docs/esp_boards/README.md`](docs/esp_boards/README.md) for driver
   links and how to identify a board via `esptool`.
2. See [`tools/esp/README.md`](tools/esp/README.md) for the general
   toolchain setup (ESP-IDF, arduino-cli) and utility scripts.

## License

MIT — free to use, modify, and share.
