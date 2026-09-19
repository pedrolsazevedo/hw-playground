# ESP Board Identification Log

Raw `esptool` output captured while identifying each board. Useful for
re-confirming a board later (e.g. after reflashing) by comparing MAC
addresses.

## Board #1 — "Wemos D1 Mini" (suspected burned)

- USB-UART chip: CH340, enumerated as `COM4`
- `esptool --port COM4 chip-id` result: **failed twice** —
  `ERROR: A fatal error occurred: Failed to connect to Espressif device: No serial data received.`
- Next step: force bootloader mode by bridging GPIO0 (D3) to GND during
  reset, then retry. See main [README's Troubleshooting section](README.md#troubleshooting).
- Status: unresolved as of last check.

## Board #2 — "ESP32 DevKitV1"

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

## Board #3 — NodeMCU V3

- USB-UART chip: CH340, enumerated as `COM4` (same COM port/PnP instance ID
  as board #1 showed — expected, since CH340 chips have no unique serial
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
