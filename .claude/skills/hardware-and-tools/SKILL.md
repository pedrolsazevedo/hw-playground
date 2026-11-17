---
name: hardware-and-tools
description: Reference for this repo's physical boards, toolchain, and hardware-specific gotchas (ESP32/ESP8266, board_manager, MSP432/XDS110 recovery, connector terminology). Load before any firmware, flashing, or debug-probe task in this repo.
---

# Hardware & Tools Reference

## Firmware build archiving (standing convention)

Whenever a compiled `.bin` is meaningfully new (not just a rebuild of the
same code), archive it inside the corresponding project's own `bin/`
folder as a versioned file (e.g. `<sketch_name>_v1.bin`, `_v2.bin`, ...),
alongside a `CHANGELOG.md` in the same directory recording what changed in
each version and its date. Established for `projects/zinwell_router/esp32_uart_bridge/`;
apply the same pattern to other projects' firmware going forward.

## Physical board inventory

| Board | Chip | Status | Notes |
|---|---|---|---|
| ESP32-C3 Super Mini | ESP32-C3 (QFN32, rev v0.4) | Working | Runs `projects/weather/clock_weather` (weather station) and `clock_weather_tft`. Compact clone board, single-row 8-pins-per-side header (not the official DevKitM-1's 15-per-side layout) — reference pinout photo (as sold, usinainfo.com.br listing): `.claude/skills/hardware-and-tools/reference/esp32c3_super_mini_pinout.jpg`; confirmed real-world wiring for the TFT project: `projects/weather/clock_weather_tft/wiring_esp32c3_st7789v.png`. Native USB-Serial/JTAG — **must compile with `--fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc`** or Serial output silently goes to physical UART pins instead of USB. Commonly reported to have a 3.3V regulator with limited headroom — if a peripheral misbehaves under load, try powering it from a separate 3.3V source. |
| ESP32 DevKitV1 | ESP32-D0WDQ6 rev v1.0 | Working | CP2102 USB-UART bridge — needed the official Silicon Labs driver installed once (fixed a Code 28 error). 4MB flash, 520KB SRAM, dual-core 240MHz. |
| NodeMCU V3 | ESP8266EX | Working | CH340 USB-UART bridge. 4MB flash. |
| Wemos D1 Mini (clone) | ESP8266 | **Dead** | 3.3V rail measured 0.9V instead of ~3.3V — confirmed hardware power-regulator/short fault, not a bootloader-entry issue. Not economical to repair. |
| MSP-EXP432P401R LaunchPad (Rev 1.0) | MSP432P401R (target) + TM4C1294NCPDT (onboard XDS110-ET debug probe) | Target chip OK, **debug probe bricked** | See "MSP432 / XDS110 recovery" below. |
| YD-ESP32-S3 (YD-ESP32-23), board rev 2022-v1.3 v2356 | ESP32-S3 (QFN56, rev v0.2), N16R8 | Working | 16MB flash, 8MB embedded PSRAM. Two USB-C ports, labeled **USB** and **COM**: **USB** is the chip's native USB-Serial/JTAG peripheral (enumerates `303A:4001`) — esptool failed to sync over it (`Invalid head of packet 0x1B` / `No serial data received`) because this clone's auto-reset circuit isn't wired to the native USB port, only manual BOOT+RST entry would work there. **COM** goes through an onboard **FTDI FT232R** bridge (`0403:6001`) — reliable esptool auto-reset, this is the port to use. First connection hit Windows error **Code 52** ("unsigned driver") on the FTDI chip until the official FTDI VCP driver was installed (see `board_manager`'s `install-driver` below) — once fixed, `identify` worked cleanly with no manual button presses needed. |
| ESP32 DevKitV1 (second unit) | ESP32-D0WD-V3 rev v3.1 | Working | CP2102 bridge, enumerated immediately as a COM port (driver already installed from the first DevKitV1). Same silkscreen label as the other ESP32 DevKitV1 row above, but a genuinely different physical board — confirmed by a different MAC (`b8:bb:11:5b:01:ac`) and a newer silicon revision (v3.1 vs the other board's v1.0 D0WDQ6). 4MB flash. |

## Peripherals & sensor modules

Displays, sensors, and other non-MCU parts that plug into the boards above.

| Part | Interface | Status | Notes |
|---|---|---|---|
| Estardyn 0.96" IPS TFT (ST7735S, 160x80) | SPI, 3.3V | Working | Drives the bring-up tool `projects/display/st7735s_160x80` via `Adafruit_ST7735` (`tft.initR(INITR_MINI160x80)`, rotation 1 for landscape 160x80). Not currently used by any sensor project — `mpu6050_bargraph` moved to the 2.0" ST7789V instead (see below). |
| Estardyn 2.0" TFT (ST7789V, 240x320) | SPI, 3.3V | Working | Drives `projects/weather/clock_weather_tft` and `projects/sensors/mpu6050/mpu6050_bargraph` via `Adafruit_ST7789`, sketch-local pin config (not `TFT_eSPI`). Flashed and confirmed booting on real hardware in both projects. No backlight control pin — BLK is wired on internally, always on. Bring-up tool: `projects/display/st7789v_240x320`. |
| MPU6050 (6-axis gyro + accel) | I2C, PH2.0 connector | Working | Drives `projects/sensors/mpu6050/mpu6050_bargraph` (standalone, separate ESP32-C3 board from the weather station) — 6 live bidirectional bars on the 2.0" ST7789V, delta-redrawn per tick to avoid full-track flicker. I2C on GPIO8(SDA)/GPIO9(SCL), same pins `clock_weather`'s OLED uses. Flashed and confirmed reading correctly on real hardware. |
| NEO-M10 GNSS module (GPS/GLONASS/Galileo/BeiDou) | UART, ceramic patch antenna | In progress | `projects/sensors/gps/gps_neo_m10` -- corrected from an initial NEO-M8N assumption (see that project's CHANGELOG). Auto-sweeps UART baud rather than assuming one, since M10 clones vary their factory default. |
| GY-91 (MPU9250 9-axis + BMP280 baro) | I2C | Untested | 10-DOF combo: gyro+accel+compass+barometric altitude. |

## Toolchain locations & invocation patterns

- **esptool**: invoked via `python -m esptool ...` subprocess (not the internal Python API — more stable across versions). Wrapped by `tools/board_manager`.
- **arduino-cli**: `C:\Espressif\arduino-cli\arduino-cli.exe`, `esp32:esp32` core installed. Compile/upload pattern:
  ```
  arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc <sketch_dir>
  arduino-cli upload --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc -p COMx <sketch_dir>
  ```
- **ESP-IDF**: `C:\Espressif\esp-idf` (v5.3).
- **OpenOCD**: install via `winget install xpack-dev-tools.openocd-xpack` (0.12.0 confirmed). Includes `target/ti_msp432.cfg`, `target/stellaris.cfg` (also covers TM4C129x), `interface/cmsis-dap.cfg`, and the `remote_bitbang` driver (JTAG+SWD). Wrapped by `tools/board_manager`'s `swd-*` commands.
- **CCS (Code Composer Studio)**: `C:\ti\ccs2101\ccs` for the MSP432 project. Headless CLI at `ccs\eclipse\ccs-server-cli.bat` — run `-application initialize` once per fresh workspace before build/create commands will work.

## board_manager (`tools/board_manager`)

CLI + Tkinter GUI wrapping esptool/pyserial (ESP8266/ESP32 boards) and
OpenOCD (SWD/CMSIS-DAP debug-probe targets). Formerly `esp_manager`,
renamed once the OpenOCD/SWD side meant it was no longer ESP-only. Run
from inside `tools/`:
```
python -m board_manager <command>          # or: python run_board_manager.py <command>
```
ESP commands: `list-ports`, `device-info --port`, `identify --port [--baud]`, `read --port --out [--offset] [--size] [--baud]`, `write --port --file [--offset] [--baud] [--flash-mode]`, `erase --port [--yes] [--baud]`, `monitor --port [--baud]`.

Driver commands: `list-drivers` (prints `core.USB_UART_CHIPSETS` — CP210x/CH340/CH341/FTDI FT232R, each with its vendor driver page), `install-driver [--vid-pid XXXX:YYYY]` (no `--vid-pid` auto-detects a Windows-flagged problem device via `Get-PnpDevice`) — opens the matched vendor's driver page in the default browser; none of these three vendors' pages can currently be fetched headlessly (Silicon Labs/FTDI return 403 to non-browser requests, WCH's download link is JS-rendered), confirmed by testing directly rather than assumed, so this is detect-and-point-to-the-right-page rather than a silent install. Use this whenever a board's USB-UART bridge chip shows a Windows driver error (Device Manager Code 52 etc.) or doesn't enumerate as a COM port at all.

SWD commands: `swd-targets` (lists `core.SWD_TARGETS` — currently `msp432`/`tiva-c`), `swd-connect --target <name> [--interface cmsis-dap]` (read-only connectivity check: one-shot `openocd -f interface/<x>.cfg -f target/<x>.cfg -c "init; exit"`, real chip examine in the output = good wiring, a timeout/junk ID = not yet), `swd-flash --target <name> --file <elf/bin> [--interface cmsis-dap] [--yes]` (destructive — `program ... verify reset exit`).

- `device-info` is protocol-agnostic (plain USB descriptor read, no port open) — works on ANY USB serial device, not just ESP chips (confirmed identifying both a TI XDS110 and a Raspberry Pi Debug Probe correctly; `core.KNOWN_DEVICES` adds a friendly `known_as` label for VID:PID pairs the OS itself reports unhelpfully, e.g. Windows' generic USB-serial driver shows `manufacturer: Microsoft` for the Debug Probe).
- Baud left at default/omitted lets esptool auto-negotiate (115200 handshake, then its own fast speed for stub-based ops) — this is not real link auto-detection, just esptool's built-in behavior.
- Flash mode only affects `write` (`keep`/`qio`/`qout`/`dio`/`dout`).
- SWD commands need `openocd` on `PATH` — a clear message (not a Python traceback) if it isn't found. One-shot per command, same pattern as the ESP side's esptool wrapping — **not** a live GDB-attached debug session (no breakpoints/single-step); that's a deliberately different, more interactive workflow this tool isn't built for.
- Full docs: `tools/board_manager/README.md`.

## Standing gotchas

- **ESP32-C3 CDCOnBoot**: always build with `CDCOnBoot=cdc` or serial is silent.
- **WiFi handshake timeouts on ESP32**: fix is `WiFi.setSleep(false)` before connecting — modem sleep interferes with the WPA handshake on this network.
- **Erasing an ESP32 wipes bootloader+partitions too**: `board_manager write` (single-file/single-offset) can't restore a fully-erased chip by itself unless you write a full-flash dump back at offset `0x0` — a fresh Arduino build needs bootloader@`0x0` + partitions@`0x8000` + boot_app0@`0xe000` + app@`0x10000`, which `arduino-cli upload` handles automatically but board_manager's single-file write does not.
- **esptool's auto-reset causes a one-time reconnect blip** after any operation (RTS toggle) — refresh the port list / reselect before the next action rather than assuming a stale GUI selection is still valid (this is what board_manager's auto-refresh option is for).
- **ESP8266 GPIO0(D3)→GND bootloader entry** needs an actual reset event WHILE grounded (power-cycle or RST pulse) — just holding GPIO0 low without a fresh reset does nothing, since the ROM only samples it at boot.
- **Grounding an actively-driven GPIO output is a real short risk.** Before probing/grounding any pin a microcontroller might be driving as an output, prefer read-only continuity testing (board unpowered) over touching live/powered pins, unless the pin is confirmed floating/input first.

## MSP432 / XDS110 recovery (ongoing)

- Root cause: CCS's own XDS110 firmware auto-update failed mid-flight (2.2.4.0 → 3.0.0.43), bricking the onboard TM4C1294NCPDT debug-probe chip. The **target MSP432P401R chip itself is unaffected**.
- This board's revision (Rev 1.0, "black" pre-production) matches a known TI E2E report where even a full, correctly-executed JTAG reflash didn't fully recover the XDS110 — likely a hardware-generation incompatibility with current firmware, not just corrupted flash.
- **Manuals** (full PDFs, downloaded and saved locally so this doesn't depend on the vendor's site staying up): `reference/manuals/tm4c1294ncpdt_datasheet.pdf` (TI, full 1893-page part datasheet), `reference/manuals/debug_probe_connector_spec.pdf` (Raspberry Pi's "3-pin Debug Connector Specification", RP-003139-SP), `reference/manuals/debug_probe_schematics.pdf` and `reference/manuals/debug_probe_mechanical.pdf` (Raspberry Pi Debug Probe, official schematic/mechanical drawings).
- **Confirmed JTAG/SWD pins on the TM4C1294NCPDT**, directly from TI's datasheet (`tm4c1294ncpdt_datasheet.pdf`, Figure 25-1 "128-Pin TQFP Package Pin Diagram", page 1771 — package is **TQFP, not LQFP** as earlier noted) — also saved as standalone images: `reference/tm4c1294ncpdt_pin_diagram_full.png` (whole diagram) and `reference/tm4c1294ncpdt_swd_jtag_pins_detail.png` (cropped close-up of just this cluster, pins 94-101):
  - Pin 100 = PC0 = **TCK/SWCLK**
  - Pin 99 = PC1 = **TMS/SWDIO**
  - Pin 98 = PC2 = **TDI**
  - Pin 97 = PC3 = **TDO/SWO**
  - This corrects an earlier guess in this file: TDI(98)/TDO(97) turned out right, but TCK/TMS had been inferred at 95/96 (wrong) — the real pins are 100/99. Pins 96/95/94 are unrelated GPIOs (PB1/PB0/PL6), not part of this cluster at all.
- **Confirmed Raspberry Pi Debug Probe SWD cable pinout**, directly from `debug_probe_connector_spec.pdf` (Raspberry Pi's own "3-pin Debug Connector Specification"): a straight-through (pin 1 → pin 1, no crossover), 1.0mm-pitch JST 'SH' 3-pin cable (`BM03B-SRSS-TB` top-entry or `SM03B-SRSS-TB` side-entry connector) —
  - **Pin 1 = SC** (orange wire) = **SWCLK**
  - **Pin 2 = GND** (black wire)
  - **Pin 3 = SD** (yellow wire) = **SWDIO**
  - **So, to wire the probe to this target**: probe pin 1 (orange/SC) → TM4C1294NCPDT pin 100 (PC0/TCK-SWCLK); probe pin 2 (black/GND) → any TM4C1294NCPDT GND pin (e.g. 17, 55, or 80 per the pin diagram); probe pin 3 (yellow/SD) → TM4C1294NCPDT pin 99 (PC1/TMS-SWDIO). TDI (98) and TDO (97) are JTAG-only pins the probe's 3-wire SWD cable doesn't use at all — fine to leave unconnected for SWD (as opposed to full JTAG).
- **J103** (7-pin, 1.27mm/50-mil header next to the debug chip: GND/RXD/TXD/RST/SWCLK/SWDIO/3V3) does **not** reach the target MSP432's SWD pins — confirmed via OpenOCD SWD connect tests (consistent `0xffffffff` JUNK DP read regardless of wiring changes). It's the XDS110 chip's own bit-banged GPIO output, not a target pass-through.
- Recovery approach in progress: `tools/msp432/esp32_remote_bitbang/` — an ESP32-C3 running OpenOCD's `remote_bitbang` wire protocol over WiFi/TCP as a dumb GPIO bridge; OpenOCD (PC-side) does the actual SWD protocol + flash algorithm via `target/stellaris.cfg` (`CHIPNAME tm4c1294ncpdt`, covers TM4C129x). Blocked on reliable physical contact to the TM4C1294NCPDT's 0.5mm-pitch package pins — a Raspberry Pi Debug Probe (CMSIS-DAP, USB-wired) was identified as a more reliable alternative to the WiFi bridge for the *protocol* side, but doesn't solve the physical pin-access problem either way.
- Raspberry Pi Debug Probe + fine-pitch (QFP/TQFP) test clips acquired. `python -m board_manager swd-connect --target msp432` confirmed the full tool chain works end-to-end (probe enumerates as `2E8A:000C`, OpenOCD finds it, CMSIS-DAP interface initializes at 100kHz) but got `Error: Error connecting DP: cannot read IDR` — same failure signature as the earlier WiFi-bridge attempts (no electrical connection to the target yet), now reproduced on the simpler probe-direct path too. Confirms the blocker is still physical pin contact to the TM4C1294NCPDT, not the SWD tooling/protocol side — next step is wiring the test clips per the probe-to-target mapping above (probe SC→pin100, GND→any GND, SD→pin99) and re-running `swd-connect` to check for a real DP ID instead of the IDR read failure.
- **Debug Probe firmware version** — OpenOCD's `CMSIS-DAP: FW Version = 2.0.0` line (seen in the `swd-connect` output above) is the CMSIS-DAP *protocol* level, **not** the probe's actual firmware version — don't read that number as the firmware version. To check the real one on Windows (no `lsusb` here): `Get-PnpDevice | Where-Object { $_.InstanceId -like "*VID_2E8A&PID_000C*" } | ForEach-Object { Get-PnpDeviceProperty -InstanceId $_.InstanceId -KeyName DEVPKEY_Device_HardwareIds }` and read the `REV_xxxx` suffix as `bcdDevice` (e.g. `REV_0231` = firmware **2.3.1**). Latest firmware saved locally (verified via GitHub's release API, checksum-matched against the download): `reference/manuals/debugprobe_v2.3.1.uf2`. To update: hold the probe's **BOOTSEL** button while plugging it in (mounts an `RPI-RP2` drive), copy that `.uf2` onto it, and it reboots automatically on completion.
- **Firmware updated**: this repo's probe shipped with firmware **1.0.1** (`REV_0101`), confirmed updated to **2.3.1** (`REV_0231`) — re-checked via the same `Get-PnpDeviceProperty` command immediately after the `RPI-RP2` drive auto-unmounted. The changelog between those versions includes an SWCLK-divisor-rounding fix and a change to put SWD/nRESET into HiZ when the DAP is deactivated, either of which could plausibly affect connection reliability — worth re-running `swd-connect` against the MSP432 target with this newer firmware once the physical wiring (probe SC/GND/SD → target pins 100/any-GND/99, per above) is in place, rather than assuming the earlier `cannot read IDR` result still holds unchanged.
- **The firmware update briefly broke `swd-connect` entirely**: right after updating, OpenOCD started failing with `Error: unable to find a matching CMSIS-DAP device` (no target wiring involved at all -- this happened before even getting to the IDR read). Root cause: the new firmware switched the exposed USB interface from CMSIS-DAPv1 (HID) to **CMSIS-DAPv2** (WinUSB/bulk, confirmed via Windows Device Manager showing `CMSIS-DAP v2 Interface` / `Service: WINUSB`, status OK -- not a driver problem), and OpenOCD's default CMSIS-DAP backend selection in this installed version doesn't reliably find a bulk-only v2 interface on its own. Fixed by adding `-c "cmsis-dap backend auto"` before the target config whenever `board_manager`'s SWD commands use the `cmsis-dap` interface (now automatic, in `core._run_openocd()` -- not a manual step). Confirmed fixed: `python -m board_manager swd-connect --target msp432` now gets as far as the expected `cannot read IDR` (no target wired) instead of failing to find the probe at all. Also confirms the firmware update really did take effect operationally, independent of the version-string check: the new firmware reports extra DAP capabilities (`Atomic commands supported`, `Test domain timer supported`) that the old one didn't.

## Roomba 960 debug access (unexplored, likely dead end on the micro-USB port)

- The 960 has **two distinct debug-adjacent interfaces**, not one:
  1. A **micro-USB port on the right side of the robot**, which enumerates on Windows as a plain CDC-ACM serial port, `VID:PID 27A6:0002` (`27A6` = iRobot Corporation, confirmed via the-sz.com's USB ID database -- PID 0002 itself isn't catalogued there). This is the one physically accessible without opening the robot.
  2. An **internal edge connector on the camera/navigation board** (900-series onward), accessed by removing a silicone dust cover inside the dust bin bay -- community nickname "LW port." iRobot uses a proprietary internal programmer/tool on this connector; the same connector family is reportedly used on the Create3 robot's motherboard for the same purpose. No pinout, protocol, or connector-part documentation exists publicly for this one (per direct testimony from someone who researched this specifically -- see below), and it wasn't physically accessed in this investigation at all.
- **The micro-USB port does not speak plain serial console or the documented Open Interface (OI) protocol** -- tested directly, both negatively:
  - Swept 9600/19200/38400/57600/115200/230400 baud with DTR+RTS both asserted high (ruling out "it's gated waiting for DTR," the usual Linux USB-gadget-serial behavior) -- zero bytes back at any rate, across multiple full robot reboots captured during the whole boot sequence.
  - Sent the actual documented OI wake sequence from iRobot's own Open Interface Specification (`cdn-shop.adafruit.com/datasheets/create_2_Open_Interface_Spec.pdf`) -- `[128]` (Start opcode) followed by `[142][7]` (Sensors request, packet 7 = Bumps and Wheel Drops, 1 byte, read-only, valid in Passive mode) at the OI's own documented default of 115200 baud -- still zero bytes back. This rules out "it's OI tunneled over USB and just needs the real wake command" specifically, not just a wrong-baud guess.
  - Net result: this port likely carries a proprietary/undocumented diagnostic protocol (matching firsthand community research, not just silence from under-testing).
- A Reddit comment from someone who researched this specifically (r/roomba, "Controlling 960 series through microUSB with Open...") confirms: the micro-USB port gives only "diagnostic data," no root/full access is documented or known to exist, and **nobody has publicly reverse-engineered the internal edge-connector port** on the 900-series-onward camera board or the Create3's equivalent -- no GitHub projects, no public teardown of iRobot's own internal programmer tool. They consider the edge connector "the key" to full access but explicitly say they aren't equipped to pursue it further themselves.
- **Conclusion**: the micro-USB port is a dead end for anything beyond whatever iRobot's own (unpublished) diagnostic tool does. Making real progress here would mean either (a) physically accessing and reverse-engineering the internal edge connector from scratch (no existing documentation to build on at all), or (b) capturing real USB traffic between an authentic iRobot factory tool and the robot (which would require obtaining that tool -- also not available for sale per the same Reddit account). Neither was attempted in this session. The externally-documented 7-pin Mini-DIN **Open Interface** port (separate from both of the above -- the one iRobot *does* publish a full spec for) remains the only well-documented way to talk to this robot, and runs at 5V logic (needs a level shifter for any 3.3V tool, the Debug Probe included).

## Connector / component terminology

- **1.27mm pitch (50-mil) header**: half of standard 2.54mm/0.1" pin spacing. Same pitch as ARM's compact Cortex Debug connector standard.
- **Stacking header** (a.k.a. long-pin/female stacking header): a female socket with pins long enough to pass through the PCB and protrude as male pins on the other side — the standard TI BoosterPack / Arduino-shield connector style, letting you both plug something in on top and probe/stack from the bottom.
- **QFP/TQFP/LQFP test clip**: an individual spring clip that grips one IC lead in-circuit (chip stays soldered) — distinct from a **burn-in/test socket**, which requires desoldering the chip entirely. Check the clip's rated pitch (e.g. a 0.13mm clip diameter comfortably fits 0.5mm-pitch legs) before buying.
