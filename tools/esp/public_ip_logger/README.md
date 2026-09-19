# Public IP Logger

Standalone ESP32 firmware: joins WiFi, periodically asks
[api.ipify.org](https://www.ipify.org/) what public IP address your network
is currently using, and appends a timestamped line to a log file whenever it
changes. The log lives in a SPIFFS partition on the chip's own flash, so it
keeps growing across reboots and power cycles with no PC attached — you only
need a computer to read it back.

Log format (`/spiffs/ip_log.txt`):
```
2026-09-10T14:32:07Z 203.0.113.42
2026-09-10T18:07:41Z 203.0.113.91
2026-09-11T14:32:10Z 203.0.113.91 (unchanged)
```
The `(unchanged)` heartbeat line proves the device is still alive even when
your IP hasn't moved; see `IP_LOGGER_HEARTBEAT_INTERVAL_SEC` below to tune or
disable it.

## Setup

1. Set your WiFi credentials and timing (all in `main/Kconfig.projbuild`):
   ```
   idf.py set-target esp32c3   # first time only, matches this repo's other esp32 tools
   idf.py menuconfig
   ```
   Under **Public IP Logger Configuration**, set:
   - `IP_LOGGER_WIFI_SSID` / `IP_LOGGER_WIFI_PASSWORD` — your network's credentials
   - `IP_LOGGER_POLL_INTERVAL_SEC` — how often to check (default 900s / 15 min)
   - `IP_LOGGER_HEARTBEAT_INTERVAL_SEC` — force a line even if unchanged (default 86400s / 24h, 0 to disable)

   (Credentials go into the generated `sdkconfig`, which is per-checkout —
   don't commit it if you don't want your WiFi password in git history.)

2. Build and flash on COM3:
   ```
   idf.py -p COM3 build flash monitor
   ```
   Use `idf.py`, not `tools/esp/flash_tool.py`, for this project — it needs
   the bootloader, partition table, and app image flashed together, and
   `idf.py flash` handles all three offsets automatically.

3. Leave it running. It logs to serial as it goes; press `Ctrl+]` to exit the
   monitor without stopping the device — it keeps running and logging on its
   own.

## Reading the log later

Reconnect a serial monitor any time (`idf.py -p COM3 monitor` or
`python ../serial_monitor.py COM3`) and reset the board — on boot it prints
the entire existing log before resuming normal operation, so you don't need
to have been watching the whole time.

## Notes

- Uses plain `http://api.ipify.org` (not HTTPS) to avoid needing a TLS
  certificate bundle for a value this non-sensitive.
- Timestamps are UTC, synced over SNTP (`pool.ntp.org`) at boot — the ESP32
  has no battery-backed clock, so if SNTP can't reach the internet the first
  timestamp(s) may be wrong until it catches up.
- If WiFi can't connect after `IP_LOGGER_WIFI_MAX_RETRY` attempts, the device
  reboots itself and tries again — no manual intervention needed.
