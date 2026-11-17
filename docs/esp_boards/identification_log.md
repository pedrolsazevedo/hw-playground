# ESP Board Identification Log

Raw `esptool` output captured while identifying each board. Useful for
re-confirming a board later (e.g. after reflashing) by comparing MAC
addresses.

## Board #1: "Wemos D1 Mini" (suspected burned)

- USB-UART chip: CH340, enumerated as `COM4`
- `esptool --port COM4 chip-id` result: **failed twice**, with
  `ERROR: A fatal error occurred: Failed to connect to Espressif device: No serial data received.`
- Next step: force bootloader mode by bridging GPIO0 (D3) to GND during
  reset, then retry. See main [README's Troubleshooting section](README.md#troubleshooting).
- Status: unresolved as of last check.

## Board #2: "ESP32 DevKitV1"

- USB-UART chip: CP2102 (Silicon Labs), initially showed **Code 28 /
  driver not installed**; resolved by installing the official Silicon Labs
  CP210x VCP driver, after which it enumerated as `COM6`.
- `esptool --port COM6 chip-id` result:
  ```
  Detecting chip type... ESP32
  Connected to ESP32 on COM6:
  Chip type:          ESP32-D0WDQ6 (revision v1.0)
  Features:           Wi-Fi, BT, Dual Core + LP Core, 240MHz, Vref calibration in eFuse, Coding Scheme None
  Crystal frequency:  40MHz
  MAC:                [redacted]
  ```
- `esp_manager identify --port COM6` (re-confirmed with the new tool, also
  measured flash size this time):
  ```
  Manufacturer: 0b
  Device: 4016
  Detected flash size: 4MB
  Flash voltage set by a strapping pin: 3.3V
  ```
- Status: confirmed genuine ESP32, working. Flash: 4MB.

## Board #3: NodeMCU V3

- USB-UART chip: CH340, enumerated as `COM4` (same COM port/PnP instance ID
  as board #1 showed, which is expected: CH340 chips have no unique serial
  number, so Windows assigns identical IDs to any CH340 device plugged into
  the same physical USB port. Confirmed via esptool to be a genuinely
  different board, not board #1's D1 Mini working again.)
- `esptool --port COM4 chip-id` result:
  ```
  Detecting chip type... ESP8266
  Connected to ESP8266 on COM4:
  Chip type:          ESP8266EX
  Features:           Wi-Fi, 160MHz
  Crystal frequency:  26MHz
  MAC:                [redacted]
  Chip ID: 0x0024c1ee
  ```
- `esptool --port COM4 flash-id` result:
  ```
  Manufacturer: 5e
  Device: 4016
  Detected flash size: 4MB
  ```
- Status: confirmed genuine ESP8266EX, working. Flash: 4MB.

## Board #4: YD-ESP32-S3 (YD-ESP32-23), board rev 2022-v1.3 v2356

- Two USB-C ports, labeled **USB** and **COM**.
- **USB** port: native USB-Serial/JTAG (`303A:4001`). OS-level device-info
  recognized it fine, but `esptool` couldn't sync. The auto-reset circuit
  isn't wired to this port on this clone:
  ```
  ERROR: A fatal error occurred: Failed to connect to Espressif device: Invalid head of packet (0x1B): Possible serial noise or corruption.
  ```
  (also tried `--before usb-reset`, which got `No serial data received`
  instead, the same underlying problem with a different symptom.)
- **COM** port: FTDI FT232R bridge (`0403:6001`), initially **Code 52**
  ("unsigned driver") in Device Manager. No COM port appeared at all until the
  official FTDI VCP driver (CDM v2.12.36.20, WHQL-certified) was installed.
  After that, enumerated as `COM6`.
- `board_manager identify --port COM6` result:
  ```
  Detecting chip type... ESP32-S3
  Connected to ESP32-S3 on COM6:
  Chip type:          ESP32-S3 (QFN56) (revision v0.2)
  Features:           Wi-Fi, BT 5 (LE), Dual Core + LP Core, 240MHz, Embedded PSRAM 8MB (AP_3v3)
  Crystal frequency:  40MHz
  MAC:                [redacted]

  Flash Memory Information:
  Manufacturer: 68
  Device: 4018
  Detected flash size: 16MB
  Flash type set in eFuse: quad (4 data lines)
  Flash voltage set by eFuse: 3.3V
  ```
- Status: confirmed genuine ESP32-S3 N16R8, working via the COM/FTDI port.
  Flash: 16MB. PSRAM: 8MB. No manual BOOT/RST button presses needed once
  on the right port with the driver installed.

## Board #5: ESP32 DevKitV1 (second unit)

- Same silkscreen label as board #2, but a distinct physical board.
  A different chip revision and MAC confirm it's not the same unit.
- USB-UART chip: CP2102 (Silicon Labs), already had a working driver
  (installed once for board #2), enumerated immediately as `COM4`.
- `board_manager identify --port COM4` result:
  ```
  Detecting chip type... ESP32
  Connected to ESP32 on COM4:
  Chip type:          ESP32-D0WD-V3 (revision v3.1)
  Features:           Wi-Fi, BT, Dual Core + LP Core, 240MHz, Vref calibration in eFuse, Coding Scheme None
  Crystal frequency:  40MHz
  MAC:                [redacted]

  Flash Memory Information:
  Manufacturer: 68
  Device: 4016
  Detected flash size: 4MB
  Flash voltage set by a strapping pin: 3.3V
  ```
- Status: confirmed genuine ESP32-D0WD-V3, working. Flash: 4MB. Newer
  silicon revision (v3.1) than board #2's D0WDQ6 v1.0.
