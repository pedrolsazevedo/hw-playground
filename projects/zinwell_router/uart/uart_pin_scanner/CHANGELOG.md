# Changelog — uart_pin_scanner

Each entry corresponds to a `.bin` archived in `bin/`, built with:
```
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc projects/zinwell_router/uart_pin_scanner
```

## v1 — 2026-09-21

- Initial version. Watches router pins 3/4/6 on three separate GPIOs
  (GPIO4/5/6, never shorted together), digital-level toggle detection
  (not full UART decode), reports changes over USB Serial at 115200.
- Built to test the "RX/TX might be inverted, or pin 6 is the real TX"
  hypothesis after the direct UART bridge attempts (pins 3+4, then 3+6)
  produced no real router boot text.
