# ESP Manager

CLI + desktop GUI for managing ESP8266/ESP32 boards: identify the chip,
read (dump) flash, write (flash) a `.bin`, erase flash, or stream a live
serial monitor. Works on Windows and Linux — built on `esptool` (shelled
out to, same proven approach as the other scripts in `tools/esp/`) and
`pyserial` for cross-platform port listing and serial monitoring.

![ESP Manager GUI](../docs/imgs/00_esp_manager.png)

## Requirements

Uses the same dependencies as the rest of `tools/esp/`:
```
pip install -r ../requirements.txt
```

The GUI uses Tkinter, which ships with Python on Windows and macOS. On
Linux, install it via your package manager if it's missing, e.g.:
```
sudo apt install python3-tk        # Debian/Ubuntu
sudo dnf install python3-tkinter   # Fedora
```

## Usage

Run from inside `tools/esp/` (so `esp_manager` is importable as a package):

### GUI
```
python -m esp_manager
```
Pick a port, click **Refresh** if it's not listed yet, or leave
**Auto-refresh** checked (on by default) to have the port list re-scan
every 2 seconds on its own — handy for noticing a board the moment it's
plugged in without touching anything. The manual **Refresh** button always
works regardless of the checkbox.

Buttons are grouped into three columns side by side, by what they do:

- **Board Info** — parsed Identify results. Values are read-only text
  fields (not plain labels), so you can select and copy them like any
  normal text — e.g. to paste a MAC address elsewhere.
- **Board Operations** — **Identify** / **Read Flash...** / **Write
  Flash...** / **Erase Flash**. These are esptool-based and need exclusive
  access to the port — only one runs at a time, and none can run while the
  monitor is active. Output streams live into the log panel and is also
  written to a log file under `esp_manager/logs/`. Also has a **Flash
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
  not just ESP8266/ESP32 boards — e.g. it correctly identifies a TI XDS110
  debug probe (as found on the MSP432 LaunchPad) as "Texas Instruments
  Incorporated". Since it never touches the port, it's safe to use even
  while another action or the monitor is running. Also has a **Baud**
  selector — connection speed for the monitor *and* every button in Board
  Operations (it lives here since a wrong baud is most obvious on the
  monitor, as garbled text). Defaults to **Default**, which omits the flag
  entirely and lets esptool pick its own speed for Board Operations (it's
  not real auto-detection of the link — just esptool's own built-in
  behavior when `--baud` isn't passed: sync at 115200, then switch to its
  default fast speed for stub-based operations); the monitor has no such
  concept (it's a raw serial connection, not an esptool session), so it
  falls back to 115200 if Default is selected. Choices are
  `9600`/`57600`/`74880`/`115200`/`230400`/`460800`/`921600` —
  `74880` is the ESP8266 ROM bootloader's own non-standard boot-log rate,
  useful for watching an ESP8266's earliest boot messages on the monitor.
- **Log Tools** — don't touch the board at all, just what's already on screen:
  - **Export Log...** — saves the log panel's current contents to a file you
    choose (separate from the automatic per-action logs in `esp_manager/logs/`).
  - **Save Board Info...** — saves the parsed Identify results (port, chip
    type, features, MAC, flash size) to a text file. Run Identify first —
    it warns if there's nothing to save yet.
  - **Clear Log** — clears the log panel on screen (doesn't touch the log
    files already written to `esp_manager/logs/`).

### CLI
```
python -m esp_manager list-ports
python -m esp_manager device-info --port COM4        # works for any USB serial device
python -m esp_manager identify --port COM4 [--baud 460800]
python -m esp_manager read --port COM4 --out dump.bin [--offset 0x0] [--size 0x400000] [--baud 460800]
python -m esp_manager write --port COM4 --file firmware.bin [--offset 0x0] [--baud 460800] [--flash-mode dio]
python -m esp_manager erase --port COM4 [--baud 460800]  # prompts for confirmation
python -m esp_manager erase --port COM4 --yes            # skips the prompt
python -m esp_manager monitor --port COM4 [--baud 115200]   # Ctrl+C to stop
```

On Linux, ports look like `/dev/ttyUSB0` or `/dev/ttyACM0` instead of
`COMn` — everything else works identically.

Every CLI command logs to both the screen and a date-prefixed log file
under `esp_manager/logs/`, same convention as `serial_monitor.py` and
`flash_tool.py`.

## Notes

- `erase` is destructive and irreversible — the CLI requires typing `erase`
  to confirm (or pass `--yes` to skip), and the GUI shows a confirmation
  dialog.
- Only one process can hold a serial port at a time — close any other
  serial monitor/Arduino IDE window on that port before using this tool.
- `identify` uses `esptool flash-id`, which also reports flash size (not
  just chip type) — see `docs/esp_boards/` for real identification results
  from this tool used against this project's boards.
- `device-info` is protocol-agnostic (plain USB descriptor lookup via
  `pyserial`), so it works on non-ESP boards too — it does not run
  `esptool` and won't report chip type, flash size, or MAC.
