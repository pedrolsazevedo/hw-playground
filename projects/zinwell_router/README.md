# Zinwell Router Hacking

UART-based reverse engineering of a Zinwell ZWA-G120 router (Realtek
RTL8186 MIPS SoC), using an ESP32 as a USB-serial bridge to the router's
console header. This folder may grow to cover other router PoCs later —
`esp32_uart_bridge/` is the first one.

See `notes.md` for the original working notes (hardware, UART pinout,
firmware-extraction plan, a power-supply mod, and the long-term Doom
stretch goal). Status below reflects what's actually been confirmed since.

## Current status (superseding the UART plan in notes.md)

- **UART console is a confirmed dead end.** `/proc/cmdline` shows
  `console=0` — deliberately disabled at the kernel level, not a wiring
  problem. Exhaustively tested (all 3 non-power header pins, multiple
  reboots, on-demand writes to both `/dev/ttyS0` and `/dev/ttyS1` with a
  verified-persistent heartbeat) — zero correlated activity every time.
- **Full SSH root shell works instead**: `root`/`root` via Dropbear 0.47.
  Needs legacy algorithms modern OpenSSH disables by default:
  ```
  ssh -o KexAlgorithms=+diffie-hellman-group1-sha1 -o HostKeyAlgorithms=+ssh-rsa -o Ciphers=+aes128-cbc \
      -o PreferredAuthentications=password root@<router-ip>
  ```
- **Full flash backup exists**: `firmware_dumps/zinwell_g120_flash_20260921.bin`
  (4MB, verified against the chip spec) via `cat /dev/mtd` over SSH.
- **CSYS firmware header format decoded** — see
  `firmware_dumps/analysis/parse_csys_header.py`. 16 or 20-byte header
  (20 if it carries a 4-char ASCII product tag), followed by the payload
  size as a big-endian u32, then the MIPS payload itself.
- **License system reverse-engineered** — see
  `firmware_dumps/analysis/generate_license.py` (faithful Python port of
  the decompiled `APLicGen.jar`). The actual per-unit processing script
  (`/bin/licence.sh`) is missing from this firmware build even though the
  web UI (`licenca.asp`) and `webs` binary both reference it — uploading a
  generated license clears a "PUT_YOUR_LICENSE" nag SSID at runtime, but
  doesn't appear to persist any file to disk, so it may not survive a
  reboot.
- **`flash set` writes are gated by the `LICENCA` MIB, not generally
  broken.** Confirmed empirically: `WAN_DHCP` set/get round-trips fine
  while `LICENCA` is non-zero, but the *exact same* CLI call silently
  no-ops (reports success, value unchanged, verified against raw
  `/dev/mtd` bytes) once `LICENCA` drops to 0 — including attempts to set
  `LICENCA` itself back to non-zero, a chicken-and-egg lockout. We hit
  this for real: a boundary-value test (`flash set DHCP 9`, an
  out-of-range value) appears to have corrupted the current-config
  checksum, which the firmware silently "recovered" from by falling back
  to a hardcoded factory template baked into `/bin/flash`'s own
  `.rodata` — wiping the SSID and license flag on **both** `csconf` and
  `dsconf`, live, with no reboot. Recovered via the router's own
  `/goform/formSaveConfig` config-backup/restore upload endpoint, which
  goes through a different code path than the gated CLI. `flash set
  DHCP <anything>` specifically is *also* separately bugged — every value
  we tried collapses to `0` on write, independent of the licensing gate.
- **MIPS variant is not what it looks like.** `/proc/cpuinfo` reports a
  generic "R3000", but the RTL8186's actual core is a **Lexra LX5280** —
  a MIPS-I-*like* CPU that deliberately omits unaligned load/store
  instructions (`lwl`/`lwr`/`swl`/`swr`) for patent reasons. This ruled out
  Go entirely (its MIPS backend targets MIPS32+, and mainline Linux
  support for this exact SoC exists only as a never-merged 2018 boot-only
  RFC patch series — see `router_admin/`). A C toolchain does work: the
  Realtek RSDK 1.3.6 Lexra-patched GCC 3.4.6 cross-compiler (same
  generation as the GCC 3.3.x that built this firmware) successfully
  builds and runs real binaries on the actual hardware.
- **Full flash layout reverse-engineered** — bootloader, `hsconf`
  (hardware calibration, magic `HS02`, 8KB @ `0x6000`), `dsconf` (factory
  defaults, magic `DS03`, 16KB @ `0x8000`), `csconf` (live config, magic
  `CS03`, 16KB @ `0xC000`), then ~2.2MB of compressed kernel+ramdisk, then
  ~1.75MB completely unused/erased. Each MIB block: 4-byte magic + 2-byte
  big-endian content length + content + 1-byte trailing checksum (content
  bytes sum to 0 mod 256 — same style as the license checksum below). See
  `firmware_dumps/analysis/unpack_flash.py`.
- **Building a full replacement management interface in C** — see
  `router_admin/`. Toolchain validated end-to-end (real binaries compiled
  and executed on the router). A minimal from-scratch HTTP server skeleton
  runs successfully on port 8080 alongside the existing `webs`. A direct
  MIB-block reader (`mibtool dump`) bypasses the gated CLI entirely and is
  fully working; the direct-write path is blocked because this kernel only
  registers the MTD *block* device, not the character device the standard
  erase/write ioctls need — real writes for now go through the proven
  `/goform/formSaveConfig` HTTP endpoint instead. Not attempting a kernel
  upgrade (evaluated and ruled out — see `router_admin/CHANGELOG.md` for
  the toolchain notes and reasoning).

## Hardware

- **Router**: Zinwell ZWA-G120, RTL8186 @ ~180MHz MIPS, 4MB RAM (2×
  Winbond W981216BH75I), 4MB parallel NOR flash (Macronix
  MX29LV320ABTC-90, TSOP48).
- **UART header**: 6 pins, 3.3V logic — safe for direct ESP32 connection,
  no level shifting needed.

  | Pin | Voltage | Function |
  |---|---|---|
  | 1 | 5.2V | VCC 5V — **DO NOT CONNECT** |
  | 2 | 0V | GND |
  | 3 | 0V | RX (router input) |
  | 4 | 3.25V | TX (router output) |
  | 5 | 3.20V | 3.3V rail — **DO NOT CONNECT** |
  | 6 | 0V | NC |

## esp32_uart_bridge

USB↔UART passthrough sketch — flash it to an ESP32-C3, then wire it to
the router's console header, and talk to the router through a normal
serial terminal (e.g. `board_manager`'s `monitor` command) on the PC side.

**Flash the ESP32 before wiring it to the router** — do the flash/reset
cycle with the board isolated on USB only.

```
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc projects/zinwell_router/esp32_uart_bridge
arduino-cli upload --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc -p COMx projects/zinwell_router/esp32_uart_bridge
```

Wiring after flashing:
```
Router pin 2 (GND) -> ESP32 GND
Router pin 3 (RX)   -> ESP32 GPIO5 (TX1)
Router pin 4 (TX)   -> ESP32 GPIO4 (RX1)
```

Uses GPIO4/5 (Serial1, remapped via the GPIO matrix), not GPIO16/17 as in
early notes — GPIO12-17 are reserved for this ESP32-C3 module's internal
SPI flash and must not be reused for other I/O.

Baud: try 38400 first (per the router's confirmed rate); fall back to
19200 / 9600 / 115200 if output is garbled.

Every compiled `.bin` is archived in `bin/` (e.g. `esp32_uart_bridge_v1.bin`)
alongside `CHANGELOG.md`, which records what changed in each version. Bump
the version number and add a changelog entry whenever the sketch changes
meaningfully enough to want to be able to go back to the prior build.

## router_admin

From-scratch C replacement for the router's flaky `webs`/`.asp` management
UI. Cross-compiled for the router's Lexra LX5280 CPU with the Realtek RSDK
1.3.6 toolchain, run via Docker since the toolchain's `gcc` is a Linux x86
binary and can't execute directly on a Windows host.

**One-time toolchain setup:**
```
git clone https://github.com/qq431169079/rsdk-1.3.6-toolchain.git <TOOLCHAIN_DIR>
```
Then, on Windows, replace `<TOOLCHAIN_DIR>/rsdk-1.3.6/mips-linux/{include,lib,sys-include}`
with real recursive copies of `../include` and `../lib` — git checks these
out as plain-text files (not real symlinks) without symlink support
enabled, and NTFS junctions don't survive the Docker Desktop WSL2
bind-mount boundary either, so a plain copy is the reliable fix. Full
detail in `build/build.sh`'s header comment.

**Build:**
```
TOOLCHAIN_DIR=/path/to/rsdk-1.3.6-toolchain/rsdk-1.3.6 bash router_admin/build/build.sh
```
Binaries land in `bin/`.

**Deploy/run** (no persistent install yet — copies to `/tmp` over SSH,
lost on reboot):
```
cat router_admin/bin/httpd_skeleton | ssh root@<router-ip> 'cat > /tmp/httpd_skeleton && chmod +x /tmp/httpd_skeleton && /tmp/httpd_skeleton &'
```
(Router's Dropbear needs legacy SSH algorithms — see the SSH command
under "Current status" above. Also: don't pipe a file through `ssh` with
`< /dev/null` on the same command, that clobbers the piped stdin.)

Current pieces:
- **`mibtool`** — reads and validates the `hsconf`/`dsconf`/`csconf` MIB
  blocks directly from `/dev/mtd`, bypassing the licensing-gated
  `/bin/flash` CLI. Read path (`mibtool dump`) is fully working. Write
  path (`mibtool set-ssid`) is implemented but **not yet usable on the
  real hardware** — see `CHANGELOG.md` for why.
- **`httpd_skeleton`** — minimal raw-socket HTTP server, no dependencies
  beyond libc, listening on :8080 so it can run side-by-side with the
  existing `webs` on :80. This is the seed of the actual UI replacement.

See `CHANGELOG.md` in this folder for version history and known gaps.
