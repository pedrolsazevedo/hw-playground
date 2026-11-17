# Board Manager

CLI + desktop GUI for managing development boards, over two different
transports:

- **ESP8266/ESP32 boards**, over USB serial — identify the chip, read
  (dump) flash, write (flash) a `.bin`, erase flash, or stream a live
  serial monitor. Built on `esptool` (shelled out to, same proven
  approach as the other scripts in `tools/esp/`) and `pyserial` for
  cross-platform port listing and serial monitoring.
- **SWD/CMSIS-DAP debug-probe targets** (e.g. a Raspberry Pi Debug
  Probe talking to a TI MSP432/Tiva-C board), over a CMSIS-DAP USB
  interface — connect, halt/reset, read a register, flash an image.
  Built on OpenOCD (also shelled out to), invoked one-shot per command
  the same way this tool invokes `esptool`.

Formerly `esp_manager` — renamed once SWD/debug-probe support meant it
was no longer just an ESP tool. Everything ESP-related kept working
identically through the rename; only the package/command name changed
(`python -m esp_manager` → `python -m board_manager`).

![Board Manager GUI](../esp/docs/imgs/00_esp_manager.png)
*(screenshot predates the rename — window title has since changed from
"ESP Manager" to "Board Manager"; everything else about the layout is
unchanged)*

## Requirements

Uses the same dependencies as the rest of `tools/esp/`:
```
pip install -r ../esp/requirements.txt
```
Plus OpenOCD on your `PATH` for the SWD commands (not needed for the
ESP commands at all) — see `tools/esp/README.md` / the
`hardware-and-tools` skill for the install command already confirmed
working on this repo's machine.

The GUI uses Tkinter, which ships with Python on Windows and macOS. On
Linux, install it via your package manager if it's missing, e.g.:
```
sudo apt install python3-tk        # Debian/Ubuntu
sudo dnf install python3-tkinter   # Fedora
```

## Usage

Run from inside `tools/` (so `board_manager` is importable as a package),
or use the standalone launcher (`python tools/run_board_manager.py ...`)
from anywhere.

### GUI
```
python -m board_manager
```
Pick a port, click **Refresh** if it's not listed yet, or leave
**Auto-refresh** checked (on by default) to have the port list re-scan
every 2 seconds on its own — handy for noticing a board the moment it's
plugged in without touching anything. The manual **Refresh** button always
works regardless of the checkbox.

Buttons are grouped into columns side by side, by what they do:

- **Board Info** — parsed Identify results. Values are read-only text
  fields (not plain labels), so you can select and copy them like any
  normal text — e.g. to paste a MAC address elsewhere.
- **Board Operations** — **Identify** / **Read Flash...** / **Write
  Flash...** / **Erase Flash**. These are esptool-based and need exclusive
  access to the port — only one runs at a time, and none can run while the
  monitor is active. Output streams live into the log panel and is also
  written to a log file under `board_manager/logs/`. Also has a **Flash
  Mode** selector (`keep`/`qio`/`qout`/`dio`/`dout`) — the SPI flash mode
  written into a `.bin`'s header, used only by **Write Flash**. Defaults to
  **keep**, leaving the image's existing mode untouched; only change it if
  you specifically need to override it.
- **Monitor & Info** — **Start Monitor** (toggles to **Stop Monitor** while
  running; disables the operations above while active, since only one
  process can hold the port at a time) and **Device Info**, which reads
  OS/USB descriptor info (manufacturer, product, serial number, VID:PID)
  straight from the port listing, without opening the port or running any
  chip-specific protocol. That makes it work for *any* USB serial device,
  not just ESP8266/ESP32 boards — e.g. it identifies a TI XDS110 debug
  probe (as found on the MSP432 LaunchPad) via its manufacturer string
  ("Texas Instruments Incorporated"). On Windows, some devices (e.g. the
  Raspberry Pi Debug Probe) use the generic USB-serial class driver
  instead of a vendor one, so the OS only reports unhelpful placeholder
  fields (`manufacturer: Microsoft`, `product: -`) — for those, `core.
  KNOWN_DEVICES` is a small VID:PID → friendly-name table that adds a
  `known_as` field when there's a match (both List Ports and Device Info
  show it). It only covers devices this toolbox has actually plugged in
  and confirmed the VID:PID for — add a new entry there as you run into
  more. Since it never touches the port, Device Info is safe to use even
  while another action or the monitor is running. Also has a **Baud**
  selector — connection speed for the monitor *and* every button in Board
  Operations (it lives here since a wrong baud is most obvious on the
  monitor, as garbled text). Defaults to **Default**, which omits the flag
  entirely and lets esptool pick its own speed for Board Operations (it's
  not real auto-detection of the link — just esptool's own built-in
  behavior when `--baud` isn't passed: sync at 115200, then switch to its
  default fast speed for stub-based operations); the monitor has no such
  concept (it's a raw serial connection, not an esptool session), so it
  falls back to 115200 if Default is selected. The field is editable, not
  a fixed dropdown — presets are
  `9600`/`19200`/`38400`/`57600`/`74880`/`115200`/`230400`/`460800`/`921600`
  for one-click convenience, but any rate can be typed directly, since the
  monitor is also useful for non-ESP UART targets (e.g. a router's console
  header) with their own rates. `74880` is the ESP8266 ROM bootloader's own
  non-standard boot-log rate. Invalid (non-numeric) input shows a warning
  and cancels the action instead of running.
- **Log Tools** — don't touch the board at all, just what's already on screen:
  - **Export Log...** — saves the log panel's current contents to a file you
    choose (separate from the automatic per-action logs in `board_manager/logs/`).
  - **Save Board Info...** — saves the parsed Identify results (port, chip
    type, features, MAC, flash size) to a text file. Run Identify first —
    it warns if there's nothing to save yet.
  - **Clear Log** — clears the log panel on screen (doesn't touch the log
    files already written to `board_manager/logs/`).

### CLI

ESP commands (unchanged from `esp_manager` apart from the invocation name):
```
python -m board_manager list-ports
python -m board_manager device-info --port COM4        # works for any USB serial device
python -m board_manager identify --port COM4 [--baud 460800]
python -m board_manager read --port COM4 --out dump.bin [--offset 0x0] [--size 0x400000] [--baud 460800]
python -m board_manager write --port COM4 --file firmware.bin [--offset 0x0] [--baud 460800] [--flash-mode dio]
python -m board_manager erase --port COM4 [--baud 460800]  # prompts for confirmation
python -m board_manager erase --port COM4 --yes            # skips the prompt
python -m board_manager monitor --port COM4 [--baud 115200]   # Ctrl+C to stop
```

Driver commands (new -- for when a board doesn't show up as a COM port
at all, or Windows flags its USB-UART bridge chip with a driver error):
```
python -m board_manager list-drivers
python -m board_manager install-driver --vid-pid 0403:6001     # from `device-info`
python -m board_manager install-driver                         # auto-detects a flagged device (Windows only)
```

SWD commands (new -- see "SWD / debug-probe support" below for the
full picture of what these do and don't do):
```
python -m board_manager swd-targets
python -m board_manager swd-connect --target msp432 [--interface cmsis-dap]
python -m board_manager swd-flash --target msp432 --file firmware.elf [--interface cmsis-dap]
```

On Linux, ports look like `/dev/ttyUSB0` or `/dev/ttyACM0` instead of
`COMn` — everything else works identically.

Every CLI command logs to both the screen and a date-prefixed log file
under `board_manager/logs/`, same convention as `serial_monitor.py` and
`flash_tool.py`.

## SWD / debug-probe support

Separate code path from the ESP commands above — different transport
(CMSIS-DAP USB instead of a serial bootloader protocol), different
underlying tool (OpenOCD instead of esptool), different target chips
(ARM Cortex-M parts like TI's MSP432/Tiva-C, not ESP8266/ESP32).
Added for this repo's MSP432 LaunchPad recovery effort (see
`tools/msp432/`) once a Raspberry Pi Debug Probe (a CMSIS-DAP probe)
was on hand.

- `swd-targets` lists the target configs this tool knows about
  (`core.SWD_TARGETS`) -- a small, explicit table, not every target
  OpenOCD ships, so it only shows targets this repo has actually
  worked with (currently `msp432` and `tiva-c`, for the two configs
  confirmed installed per the hardware-and-tools skill notes:
  `target/ti_msp432.cfg`, `target/stellaris.cfg`).
- `swd-connect` runs a one-shot OpenOCD invocation
  (`openocd -f interface/<interface>.cfg -f target/<target>.cfg -c "init; <probe commands>; exit"`)
  that connects, reads the target's IDCODE/DP ID, and exits -- a
  read-only connectivity check, safe to run repeatedly while you're
  still getting physical probe contact right (fine-pitch test clips,
  etc.). A real chip ID back means the wiring is good; `0xffffffff` or
  a timeout means it isn't yet.
- `swd-flash` runs OpenOCD's `program` command against a `.elf`/`.bin` --
  destructive, same caution as `erase`/`write` on the ESP side.
- `--interface` defaults to `cmsis-dap` (what the Raspberry Pi Debug
  Probe and the TI XDS110 both are) -- only change it for a different
  probe type.
- These need OpenOCD on `PATH`. If `openocd` isn't found, the command
  fails with a clear message rather than a Python traceback.
- **Not supported**: live interactive debugging (breakpoints, single-
  step, register/memory inspection beyond the one-shot read in
  `swd-connect`). This tool runs OpenOCD in one-shot command mode, the
  same pattern as the ESP side's esptool wrapping, not as a live GDB
  server. For actual step-through debugging, run OpenOCD yourself in
  server mode and attach GDB -- that's a fundamentally interactive
  workflow this tool's log-everything, one-command-at-a-time design
  isn't built for.

## USB-UART driver detection

`core.USB_UART_CHIPSETS` is a small VID:PID → {vendor name, driver page,
auto-downloadable?} table for the common bridge chipsets this toolbox has
run into (Silicon Labs CP210x, WCH CH340/CH341, FTDI FT232R) that need a
vendor VCP (Virtual COM Port) driver installed on Windows before the board
shows up as a COM port at all.

- `list-drivers` prints the table.
- `install-driver --vid-pid XXXX:YYYY` looks up that chipset. With no
  `--vid-pid`, it shells out to `Get-PnpDevice` (Windows only) to find a
  device Device Manager has flagged with an error and matches it against
  the table automatically.
- None of the three vendors above currently allow a background download:
  Silicon Labs' and FTDI's driver pages return HTTP 403 to a non-browser
  request, and WCH's page is a JS single-page app whose real download
  link is fetched from an API at render time rather than present in the
  static HTML (confirmed by testing each directly, not assumed). So today
  `install-driver` always opens the right vendor page in your default
  browser for a manual download — but it still saves the step of figuring
  out *which* page, since the VID:PID → vendor match is automatic. The
  download+launch code path (`auto_downloadable: True` case) is real and
  will trigger automatically the moment any vendor's page becomes
  fetchable this way again, or a new chipset with a stable direct link is
  added to the table.
- Confirmed working end-to-end on a YD-ESP32-S3 board whose FTDI FT232R
  UART bridge hit Windows error Code 52 ("unsigned driver") — see
  `hardware-and-tools` skill notes for the symptom (board showed up fine
  at the USB-descriptor level over its native-USB port, but not at all
  over its UART/FTDI port until the driver was installed).

## Notes

- `erase` and `swd-flash` are destructive and irreversible — the CLI
  requires typing `erase` to confirm (or pass `--yes` to skip) for
  `erase`, and the GUI shows a confirmation dialog for `erase`.
- Only one process can hold a serial port (or, for SWD, the debug
  probe) at a time — close any other serial monitor/Arduino IDE window
  or OpenOCD/debugger session on that port/probe before using this tool.
- `identify` uses `esptool flash-id`, which also reports flash size (not
  just chip type) — see `docs/esp_boards/` for real identification results
  from this tool used against this project's boards.
- `device-info` is protocol-agnostic (plain USB descriptor lookup via
  `pyserial`), so it works on non-ESP boards too — it does not run
  `esptool` and won't report chip type, flash size, or MAC.
