# ESP32-as-SWD-probe: MSP432P401R recovery

The onboard XDS110 debug probe on this MSP-EXP432P401R LaunchPad (Rev 1.0) is
dead — bricked by a CCS auto-firmware-update that failed mid-flight, and
unrecoverable by TI's own documented procedures (see the project notes: a TI
E2E thread with the identical board revision hit the same wall even with a
proper JTAG reflash). The **MSP432P401R target chip itself is fine** — it was
never touched by any of this. This tool bypasses the dead XDS110 entirely and
talks to the target chip's own SWD pins directly, using an ESP32 as a dumb
GPIO bridge and OpenOCD (running on the PC) for the real SWD/flash logic.

## How it works

- `esp32_remote_bitbang.ino` — ESP32 firmware implementing OpenOCD's
  `remote_bitbang` wire protocol over WiFi/TCP. It only toggles/samples a
  few GPIO pins on simple ASCII commands; it has no SWD or flash-programming
  logic of its own.
- `openocd_esp32_remote_bitbang.cfg` — OpenOCD config that connects to the
  ESP32 over TCP, selects SWD transport, and loads OpenOCD's official
  `target/ti_msp432.cfg` (TI's MSP432 flash controller support, upstream in
  OpenOCD — confirmed present in the installed `xpack-openocd` 0.12.0 build).
  All SWD bit-level protocol and the MSP432-specific flash algorithm run
  here, on the PC, not on the ESP32.

## Status / what's still needed

**Not yet wired up.** The physical pin locations for the MSP432P401R's own
SWCLK / SWDIO / RST are not yet confirmed. The board has a header (J103,
silkscreened GND / RXD>> / TXD<< / RST / SWCLK / SWDIO / 3V3) right next to
the dead XDS110 chip, but it's suspected to be the XDS110's own *output*
pins (for driving an external target when switch S101 is set to "Ext
Debug") rather than a pass-through to the onboard MSP432 — unconfirmed.
Before wiring anything, verify with a multimeter (board fully unpowered,
continuity/resistance mode — zero risk of damage regardless of precision):
check whether J103's SWCLK/SWDIO/RST pads are electrically continuous with
pins on the MSP432P401R chip itself. If not, the target's debug pins will
need to be identified directly on that chip's own package.

Once confirmed, update `PIN_SWCLK`, `PIN_SWDIO`, `PIN_SRST` at the top of
`esp32_remote_bitbang.ino` to whichever ESP32 GPIOs you wire to those points,
and wire:

| ESP32 | MSP432P401R target |
|---|---|
| GPIO 25 (default) | SWCLK |
| GPIO 26 (default) | SWDIO |
| GPIO 27 (default) | RST (SRST) |
| GND | GND |

No level shifting needed — the ESP32 DevKitV1 and the MSP432P401R are both
3.3V logic.

## Setup

1. Copy `wifi_config.h.example` to `wifi_config.h` (gitignored) and fill in
   your real WiFi SSID/password.
2. Flash the sketch to the ESP32 (arduino-cli, or `board_manager`'s write
   command with a compiled `.bin`, or the Arduino IDE directly):
   ```
   arduino-cli compile --fqbn esp32:esp32:esp32 tools/msp432/esp32_remote_bitbang
   arduino-cli upload --fqbn esp32:esp32:esp32 -p <ESP32_COM_PORT> tools/msp432/esp32_remote_bitbang
   ```
3. Open a serial monitor on the ESP32 (115200 baud) — it prints its IP
   address once connected to WiFi.
4. Edit `openocd_esp32_remote_bitbang.cfg`, replacing `REMOTE_BITBANG_HOST`
   with that IP.
5. Wire the ESP32 to the MSP432P401R's confirmed SWD pins per the table
   above (board unpowered while wiring).
6. Power the LaunchPad via USB as normal (this still powers the MSP432
   target chip — only the XDS110 side is dead) and run:
   ```
   openocd -f tools/msp432/esp32_remote_bitbang/openocd_esp32_remote_bitbang.cfg
   ```
   A successful connect will print the target's SWD-DP IDCODE
   (`0x2ba01477` expected) and halt the CPU — that alone confirms the wiring
   and bridge both work, with zero risk (read-only). Flashing/erasing comes
   only after that's confirmed.

## OpenOCD install

Already installed via `winget install xpack-dev-tools.openocd-xpack` on this
machine (0.12.0, confirmed `target/ti_msp432.cfg` and `remote_bitbang { jtag
swd }` both present). On a fresh machine, the same winget command installs
it, or use the [xPack OpenOCD releases](https://github.com/xpack-dev-tools/openocd-xpack/releases)
directly.
