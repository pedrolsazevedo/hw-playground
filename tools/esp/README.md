# ESP Tools

General-purpose scripts for talking to an ESP8266/ESP32 board over USB serial, independent of
any specific firmware project in this repo.

```
tools/esp/
├── serial_monitor.py   ← live serial console, logs to screen + file, auto-reconnects
├── flash_tool.py        ← download (dump) / upload (flash) a raw .bin via esptool
├── dumps/                ← flash dump .bin files (git-ignore if these get large)
└── logs/                 ← session logs from serial_monitor.py / flash_tool.py
```

The CLI + desktop GUI app (identify/flash/read/erase/monitor, plus SWD
debug-probe support) used to live here as `esp_manager/` — it's moved
up to [`tools/board_manager/`](../board_manager/) and been renamed,
since it now covers more than just ESP boards.

Requires `esptool` and `pyserial` (`pip install esptool`, which pulls in pyserial).

## serial_monitor.py

```
python serial_monitor.py <PORT> [BAUD] [-o LOGFILE]
python serial_monitor.py COM3 115200 -o logs/serial_20260909.txt
```

Opens the port, resets the chip (DTR/RTS toggle, same as esptool), and streams every line to
both stdout and the log file. Auto-reconnects if the port drops (e.g. native USB CDC boards
re-enumerating on reset).

## flash_tool.py

```
python flash_tool.py download dumps/flash_backup.bin --port COM3 [--offset 0x0] [--size 0x400000]
python flash_tool.py upload   dumps/flash_backup.bin --port COM3 [--offset 0x0]
```

Wraps `esptool read-flash` / `esptool write-flash`. Defaults to a 4MB read size and 460800 baud.
Output is streamed to both the screen and a timestamped log file under `logs/` (override with
`-o`).


## ESP Manager

img_00
