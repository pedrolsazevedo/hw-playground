# router_admin changelog

## v7 (2026-09-22)

Firmware-repack groundwork for permanently removing the license gate
(patching `init.sh`, not just working around it live).

- **Decoded the full boot image layout.** The kernel+ramdisk region
  (0x10000-0x240000) is actually two separate pieces: a small (~20KB
  compressed) gzip+tar `/etc` config overlay at 0x10000 (4-byte
  big-endian length prefix + gzip stream containing a plain USTAR tar of
  just `/etc/*`), zero padding until 0x30000, then a CSYS-wrapped section
  (same header format as the standalone firmware update files in
  `firmware_dumps/analysis/samples/`) containing a raw MIPS decompression
  stub followed by a **bzip2**-compressed ~7.3MB real kernel (`Linux
  version 2.4.18-MIPS-01.00`, matching `/proc/version` exactly). The
  `/etc` overlay is confirmed authoritative for `init.sh` -- content
  matches byte-for-byte what SSH returns live.
- **Resolved the "can plain write() set bits without an erase ioctl"
  question empirically** (`mtdwritetest.c`): wrote a test pattern to a
  confirmed-unused region of flash, then wrote an all-0xFF pattern over
  it (forcing real 0->1 transitions on every differing bit) and read it
  back -- exact match. Plain `lseek`+`write()` to `/dev/mtd` does correct
  erase-equivalent writes on this hardware, no `MEMERASE` ioctl needed
  (that ioctl isn't available on this kernel at all, see `mibtool.c`).
  This reframes today's earlier write-path corruption as most likely
  application-level bugs in `webs`'s form handlers, not a fundamental
  flash-write limitation.
- `firmware_dumps/analysis/patch_etc_overlay.py`: unpack/patch/repack/
  splice pipeline for the `/etc` overlay. Removes the `LICENCA` gate
  around `init.sh`'s SSH-daemon-and-friends block (`if [ "$LICENCA" !=
  0 ] ... then` -> `if true; then`) while leaving `S04check`'s unrelated
  `[ -z $LICENCA ]` corrupted-MIB recovery check untouched. Verified:
  round-trips correctly (re-unpacking the patched image shows the fix),
  and diffing the patched flash image against the original confirms
  **only** `0x010002-0x030000` differs -- the overlay region exactly,
  nothing in the bootloader/hsconf/dsconf/csconf/kernel sections touched.
  License generation itself (`mibtool gen-license`) is untouched by this
  -- it stays available as a standalone capability, just no longer gates
  anything.
- `overlaywrite.c`: writes a patched overlay blob to `/dev/mtd` at
  0x10000 and reads it back for byte-for-byte verification before
  reporting success. Built and ready; **not yet run against the live
  router** -- this is the first write targeting the boot-critical
  kernel/ramdisk region rather than just the MIB config blocks, a higher
  risk tier than anything attempted so far, so it's pending explicit
  go-ahead before executing.

## v6 (2026-09-22)

- Added a real "Reconnect (DHCP, falls back to static)" button on the
  Network page. Runs `/bin/dhcpc.sh br0 no` directly (`system()`, no MIB
  write involved) -- a one-shot DHCP request that already auto-falls-back
  to the static IP/mask/gateway via its own generated `deconfig` script
  if no DHCP server responds. This is the same command used manually all
  session to get the router onto the main network; now it's a button.
  Live-only, same as the static-config `DHCP` MIB field itself -- doesn't
  survive a reboot (that needs the same firmware-repack work noted for
  the license gate).
- Found `/goform/formApply` (backing `aplicar.asp`, "Aplicar
  Modificações") -- the original UI's real save pattern is two-phase:
  each section's own Save (`formTcpipSetup`, `formWlanSetup`, etc.)
  stages a change, and a separate final Apply step commits everything at
  once. All of today's per-field write testing called section handlers
  in isolation and never called formApply -- worth retesting whether that
  explains the corruption seen on DHCP/SSID before concluding those
  handlers are unsafe in general. Not retested live yet given today's
  volatility; flagging for the next write-path session.

## v5 (2026-09-22)

Embedded the license generator (previously a standalone Python script,
`firmware_dumps/analysis/generate_license.py`) directly into `mibtool` --
`router_admin` no longer needs Python/Docker/openssl on a PC to relicense
a unit, a step toward making it actually distributable.

- `aprouter61_template.bin`/`.h`: the license-file template resource
  (extracted from APLicGen.jar, decompiled earlier this session) copied
  into the project and embedded as a C byte array. `make_template_header.py`
  regenerates the header if the template ever needs updating.
- `licensegen.c`/`.h`: C port of `generate_license.py`'s algorithm (MAC
  bytes at 4 fixed offsets, two additive checksums, MD5-crypt hash,
  whole-file obfuscation). The MD5-crypt step uses the router's own
  `crypt()` (via `-lcrypt`) instead of hand-rolling MD5 -- verified
  byte-identical to `openssl passwd -1`'s output for the same input on
  the actual router hardware before relying on it.
- New `mibtool gen-license <mac-hex> <output-file>` command. Pure file
  I/O, no MTD/flash access at all, so it's safe to run without any of
  the write-path caveats above. Tested live: output is byte-for-byte
  identical to the existing Python-generated reference license file for
  the same MAC.

## v4 (2026-09-21)

Added a setup wizard, following the same step sequence as the original
firmware's `wizard.asp` (reverse-engineered from its form field names and
JS function names: `saveClick_opmode/_lan/_wan/_wlan1`, `opModeClick`,
etc.) -- Welcome -> Operation Mode -> LAN -> WAN -> Wireless -> Review.
Not a functional configurator yet, same reason as the other settings
pages: it's a guided tour of live current values, explicit that Apply
isn't wired up, rather than pretending to support edits that wouldn't
persist.

- Factored the page shell (nav/CSS/head/foot) out of `httpd.c` into
  shared `page.c`/`page.h`, now used by both `httpd.c` and the new
  `wizard.c`. Added a 5th nav link ("Wizard").
- New `wizard.c`/`wizard.h`: 6 steps (`/wizard`, `/wizard/mode`,
  `/wizard/lan`, `/wizard/wan`, `/wizard/wireless`, `/wizard/review`),
  each with a progress bar bolding the current step, Back/Next buttons,
  and live values from the same `flash_get()` reads as Network/Wireless.
- Caught and fixed a real bug during testing: after adding the 5th nav
  link, the substituted header grew to 1236 bytes but the `nav[]` stack
  buffers were still sized 1200 -- `snprintf` silently truncated mid-nav,
  cutting off the last link entirely (`<a href="/wizard" ` with nothing
  after it, then jumping straight into the page body). Bumped all `nav[]`
  buffers to 1600 bytes across `httpd.c` and `wizard.c`. Verified live:
  full nav renders correctly with all 5 links closed, and all 11 routes
  (4 main pages + 6 wizard steps + `/api/status`) return correct content
  with no truncation.

## v3 (2026-09-21)

Redesigned as a simplified 4-section UI (Dashboard / Network / Wireless /
System) instead of mirroring the vendor's ~40-page `.asp` structure --
not a 1:1 clone, a smaller and more sensibly-grouped replacement covering
the same core capabilities.

- Added `flashget.c`/`.h`: a read-only `flash get` wrapper giving complete,
  correctly-formatted field values (IPs, per-wlan fields) without having
  to hand-map every byte offset in the raw MIB block ourselves.
- `/network`: LAN/WAN IP, subnet, gateway, DHCP/PPPoE mode.
- `/wireless`: SSID, channel, encryption, hidden-SSID, radio-disabled.
- `/system`: kernel version, admin username, license flag.
- All three are explicitly read-only for now, with an on-page note
  explaining why (writes still blocked on the `/bin/flash` licensing gate
  / missing MTD char device -- see mibtool's changelog entry above).
- Fixed a real bug caught during testing: a literal `%` in the nav CSS
  (`width:100%;`) was being consumed by `snprintf`'s format-string parsing
  (PAGE_HEAD is used as a printf format string for the active-nav
  highlighting), corrupting the whole page and leaving literal `%s` in
  the output. Fixed by escaping to `%%`. Also bumped the nav buffer from
  600 to 1200 bytes, which was cutting it too close to the substituted
  header's real size.
- Tested live: all four routes (`/`, `/network`, `/wireless`, `/system`)
  return correct HTML with the right page's nav link highlighted active,
  and `/api/status` still returns correct JSON.

## v2 (2026-09-21)

- Factored the MIB block reader out of `mibtool.c` into shared
  `mib.c`/`mib.h`, used by both `mibtool` and the HTTP server now.
- Replaced `httpd_skeleton.c` with `httpd.c`: real request routing (was a
  single static response before), a live `/` status page rendering
  `hsconf`/`dsconf`/`csconf` magic + checksum + SSID read directly from
  `/dev/mtd`, a `/api/status` JSON endpoint, and proper 404s for anything
  else. Tested live: status page and JSON both render real, correct data
  matching `mibtool dump`'s output; 404 confirmed for unknown paths.
- `build.sh` now builds each binary from multiple source files
  (`mibtool.c`+`mib.c`, `httpd.c`+`mib.c`).

## v1 (2026-09-21)

Initial toolchain validation and two proof-of-concept binaries, cross-compiled
with the Realtek RSDK 1.3.6 Lexra-patched MIPS toolchain
(github.com/qq431169079/rsdk-1.3.6-toolchain) via Docker.

- **mibtool**: direct reader for the csconf/dsconf/hsconf MIB blocks,
  bypassing `/bin/flash`'s CLI (which silently no-ops `set` operations once
  `LICENCA` drops to 0 -- a lockout we hit and diagnosed this session).
  - `mibtool dump [device]`: read-only, validates each block's magic/
    checksum, prints the SSID field. Tested against the live router,
    output matches known-good state exactly.
  - `mibtool set-ssid <name> [device]`: **write path is NOT functional on
    the real router yet.** It's implemented against the standard Linux MTD
    character-device ioctls (`MEMGETINFO`/`MEMERASE`), but this router's
    kernel only registers the MTD *block* device (major 31, `/proc/devices`
    confirms no major 90) -- the ioctls this code calls simply aren't
    available. Tested live: `MEMGETINFO` correctly fails with EINVAL and
    the tool aborts before touching flash, so no corruption occurred, but
    the feature needs a different approach (see below) before it's usable.
- **httpd_skeleton**: minimal single-file HTTP server (raw sockets, no
  dependencies beyond libc), listening on :8080 alongside the existing
  `webs` on :80. Tested live: real HTTP 200 response received from the
  router over the network. This is the starting point for the from-scratch
  web UI replacement.

### Known gap / next step for mibtool's write path

`/bin/flash` itself has no `ioctl` symbol in its binary (confirmed via
strings dump) -- it appears to just do plain `lseek`/`write`/`sync` to
`/dev/mtd`. Whether this kernel's mtdblock driver does a transparent
erase-on-write underneath is unconfirmed; a naive plain write risks
silently failing to set bits that need to go 0->1 (NOR flash can only
clear bits without an explicit erase), which could corrupt a block's
checksum. Don't attempt a live write via this path until that's resolved.
In the meantime, `/goform/formSaveConfig` (the router's own config.dat
backup/restore HTTP endpoint) is the proven-working way to write real
config changes -- see firmware_dumps/analysis/ for the reverse-engineered
config.dat format, which matches mibtool's block parsing exactly.
