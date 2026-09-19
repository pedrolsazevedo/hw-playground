# Glass Cockpit Project

## Hardware
- ESP32 (any variant)
- GC9A01 1.28" round IPS display, 240x240, SPI
- MPU6050 IMU (I2C, GPIO 21/22)
- Optional: Samsung Galaxy Watch 4 via WiFi UDP

## Architecture
- TFT_eSPI library with Setup200_GC9A01.h
- TFT_eSprite for double-buffered rendering
- Complementary filter for pitch/roll
- #define DISPLAY_ROUND toggles round vs square clipping

## Status
- Base artificial horizon: done
- Round clipping: done
- Watch 4 integration: designed, not yet coded