# Changelog — esp32_uart_bridge

Each entry corresponds to a `.bin` archived in `bin/`, built with:
```
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc projects/zinwell_router/esp32_uart_bridge
```

## v1 — 2026-09-21

- Initial USB↔UART passthrough bridge. `Serial` (USB CDC) ↔ `Serial1`
  remapped to GPIO4 (RX1) / GPIO5 (TX1), default 38400 baud.
- Flashed to the ESP32-C3 and boot-verified (no panic/crash) before wiring
  to the router's UART header.
