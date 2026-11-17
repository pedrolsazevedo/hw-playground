# ESP Board Inventory & Setup

Tracks every ESP8266/ESP32 board in this collection: which USB-UART chip it
uses, what driver it needs, and how to identify/flash it. See
`tools/esp/README.md` for the general serial monitor / flash tool scripts.

## Board inventory

| # | Silkscreen label | USB-UART chip | Driver needed | Actual chip (via esptool) | Status |
|---|---|---|---|---|---|
| 1 | Wemos D1 Mini | CH340 | [CH340](#ch340) | ESP8266 (unconfirmed — sync failing) | Not responding to esptool; suspected burned. Manual bootloader entry (D3→GND) in progress — see [Troubleshooting](#troubleshooting) |
| 2 | ESP32 DevKitV1 | CP2102 | [CP210x](#cp210x-cp2102--cp2104) | **ESP32-D0WDQ6** rev v1.0 (genuine, dual-core, WiFi+BT) | Working — COM6 |
| 3 | NodeMCU V3 (label says "Install CH340G driver, use 9600bps") | CH340G | [CH340](#ch340) | **ESP8266EX**, WiFi, 160MHz | Working — COM4 |
| 4 | YD-ESP32-S3 (YD-ESP32-23), board rev 2022-v1.3 v2356 | FTDI FT232R (on the **COM** port; the separate **USB** port is the chip's native USB-Serial/JTAG, no bridge chip) | [FTDI VCP](#ftdi-ft232r) | **ESP32-S3** (QFN56, rev v0.2), N16R8 — WiFi, BT 5 (LE), Dual Core + LP Core, 240MHz, 8MB embedded PSRAM | Working — COM6 (via the COM/FTDI port only — see [Troubleshooting](#troubleshooting) for why the native USB port doesn't work with esptool on this clone) |
| 5 | ESP32 DevKitV1 (second unit — same silkscreen as board #2, but a distinct physical board: different chip revision and MAC) | CP2102 | [CP210x](#cp210x-cp2102--cp2104) | **ESP32-D0WD-V3** rev v3.1 (genuine, dual-core, WiFi+BT) | Working — COM4 |

## Specifications

Cores/clock/SRAM are fixed per chip family (from Espressif's datasheets).
Flash size varies per board/batch even within the same chip, so those are
measured directly via `esptool flash-id` rather than assumed — "pending"
means not yet queried.

| # | Chip | Cores | Max CPU clock | SRAM | Flash (measured) |
|---|---|---|---|---|---|
| 1 | ESP8266 (unconfirmed) | 1 | 160MHz | ~80KB usable | pending |
| 2 | ESP32-D0WDQ6 | 2 | 240MHz | 520KB | **4MB** (confirmed via `flash-id`) |
| 3 | ESP8266EX | 1 | 160MHz | ~80KB usable | **4MB** (confirmed via `flash-id`) |
| 4 | ESP32-S3 (QFN56) | 2 + LP core | 240MHz | 512KB | **16MB** flash, **8MB** embedded PSRAM (confirmed via `flash-id`) |
| 5 | ESP32-D0WD-V3 | 2 | 240MHz | 520KB | **4MB** (confirmed via `flash-id`) |

MAC addresses and full esptool output for each confirmed board are in
[`identification_log.md`](identification_log.md).

## How to identify an unknown ESP board

1. Plug it in via USB.
2. Check Windows Device Manager (or `Get-PnpDevice -Class Ports -PresentOnly`
   in PowerShell) for the COM port and which USB-UART chip is present —
   look at the `FriendlyName`. A device stuck with **Status: Error** /
   **Code 28** means the chip was detected but its driver isn't installed
   yet (see [Drivers](#drivers) below).
3. Once it has a COM port, query the actual chip directly — this is the
   authoritative answer, more reliable than any silkscreen printing, which
   can be wrong on clone boards:
   ```
   python -m esptool --port COM<n> chip-id
   ```
   This prints the real chip model (ESP8266, ESP32, ESP32-C3, ESP32-S3,
   etc.), silicon revision, features (WiFi/BT/BLE), and MAC address.

## Drivers

Each board needs the correct **USB-UART bridge driver** installed on the PC
before Windows will assign it a COM port. The bridge chip is separate from
the ESP chip itself — check the board photo/silkscreen or the PnP device
list to tell which one you have.

### CH340

Common on Wemos D1 Mini, NodeMCU, and many ESP8266 clones.

- Download: [WCH's official CH340 driver page](https://www.wch.cn/downloads/CH341SER_EXE.html)
- Windows usually has this in its built-in driver catalog already — try
  **Device Manager → right-click the device → Update driver → Search
  automatically** before downloading manually.
- Some older NodeMCU V3 boards have a sticker/label saying "use 9600bps" —
  that's leftover advice from older bootloaders/tools with a fixed initial
  handshake baud. `esptool` auto-negotiates the baud rate itself, so this
  isn't needed with the tooling in this repo; it only matters if you're
  using a legacy tool that requires manually matching that rate.

### CP210x (CP2102 / CP2104)

Common on many ESP32 DevKit boards (like board #2 above), some ESP8266
boards, and various Silicon-Labs-based modules.

- Download: [Silicon Labs CP210x VCP driver page](https://www.silabs.com/software-and-tools/usb-to-uart-bridge-vcp-drivers)
- Same fix as above: try Windows' automatic driver search first — it found
  this one for board #2 without needing the manual download in one case,
  but needed the manual installer in another. If automatic search doesn't
  work, download the Windows VCP driver installer from the Silicon Labs
  page and run it (needs admin/UAC approval).

### FTDI (FT232R)

Found on the YD-ESP32-S3's **COM** port (board #4 above) — less common than
CH340/CP210x on ESP clones, but used by this one.

- Download: [FTDI VCP driver page](https://ftdichip.com/drivers/vcp-drivers/)
  — get the "Setup Executable", not D2XX/D3XX (those skip the COM-port
  abstraction entirely; esptool/pyserial need a real COM port, so VCP is
  the right choice).
- Showed up as Windows error **Code 52** ("Windows cannot verify the
  digital signature for the drivers required for this device") until the
  official signed VCP driver was installed — different failure mode than
  CH340/CP210x's Code 28, same fix shape (install the vendor driver).
- `tools/board_manager` can help find the right page automatically — see
  `list-drivers` / `install-driver` in its README.

### Native USB (no separate bridge chip)

ESP32-C3, ESP32-S3, and other newer chips can present a "USB Serial/JTAG"
or "USB CDC" interface directly from the chip itself — no CH340/CP210x
needed, and no driver install required on Windows 10/11 (it uses the
built-in USB-CDC class driver). Shows up in Device Manager as
"USB Serial Device" or similar with a Silicon-Labs-unrelated VID
(Espressif's own VID is `303A`).

## How to flash

- **Arduino sketches (.ino)**: see `tools/esp/README.md` for the
  `arduino-cli` setup and compile/upload commands. For ESP32-C3 boards
  specifically, remember the `CDCOnBoot=cdc` board option — without it,
  `Serial` output silently goes to the wrong physical pins. See
  `projects/weather/README.md` for a worked example.
- **ESP-IDF projects**: see `tools/esp/hello_world/` and
  `tools/esp/blink_button_test/` for working examples, and
  `tools/esp/README.md` for the toolchain install steps.
- **Raw flash read/write**: `tools/esp/flash_tool.py` wraps
  `esptool read-flash` / `write-flash` with screen+file logging.

## Troubleshooting

- **`esptool` says "No serial data received"**: the board isn't entering
  bootloader mode. Most dev boards auto-reset via DTR/RTS during the
  esptool handshake, but cheap clones (especially bare D1 Mini boards
  without proper auto-program circuitry) sometimes need it forced manually:
  bridge **GPIO0** (labeled **D3** on a D1 Mini) to **GND**, reset the
  board (tap RST-to-GND or replug USB) while still bridged, then retry
  `esptool` immediately. If it still fails with GPIO0 forced low, that's
  strong evidence of real chip/board damage rather than just a bad
  auto-reset circuit.
- **Device shows in Device Manager with a yellow warning / Status: Error /
  Code 28**: driver not installed — see [Drivers](#drivers) above.
- **Port assigned but esptool still can't connect**: make sure nothing else
  (Arduino IDE Serial Monitor, PuTTY, another `esptool`/`arduino-cli`
  process) has the port open — only one process can hold a COM port at a
  time on Windows.
- **Board has two USB-C ports (e.g. labeled "USB" and "COM" on the
  YD-ESP32-S3, board #4)**: these are two different physical interfaces to
  the same chip, not interchangeable. The native-USB port enumerates fine
  (Espressif's own VID `303A`) but its auto-reset-into-bootloader circuit
  wasn't reliable on this clone — esptool failed with `Invalid head of
  packet (0x1B)` or `No serial data received` depending on reset strategy.
  The UART/bridge-chip port (FTDI/CP210x/CH340, whichever the board has)
  had working auto-reset and connected cleanly. If esptool won't sync on
  one port of a dual-port board, try the other one before assuming the
  board itself is bad.
