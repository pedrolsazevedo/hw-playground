# Glass Cockpit — ESP32 + GC9A01 + MPU6050 / Samsung Watch 4

A DIY car glass cockpit (artificial horizon / AHRS) using an ESP32,
a 1.28" round GC9A01 IPS display, and either an MPU6050 IMU or a
Samsung Galaxy Watch 4 as the motion sensor.

See [`CONTEXT.md`](CONTEXT.md) for current build status.

---

## Folder Structure

```
esp32_firmware/
├── glass_cockpit/              ← MPU6050 + round GC9A01, generic ESP32, TFT_eSPI
│   ├── glass_cockpit.ino
│   └── tft_espi_config.h       ← TFT_eSPI setup instructions
├── glass_cockpit_st7789v/      ← MPU6050 + ST7789V 240x320, this repo's ESP32-C3
│   └── glass_cockpit_st7789v.ino
└── glass_cockpit_wifi/         ← Galaxy Watch 4 version (WiFi UDP)
    └── glass_cockpit_wifi.ino
```

`glass_cockpit_st7789v/` is a port of `glass_cockpit/` onto this repo's
actual ESP32-C3 Super Mini + Estardyn ST7789V 240x320 hardware (the same
board used by `projects/sensors/mpu6050/mpu6050_bargraph`), using
`Adafruit_ST7789`/`Adafruit_MPU6050`/`Adafruit_GFX`'s `GFXcanvas16`
instead of `TFT_eSPI`/register-level MPU6050/`TFT_eSprite`. Same
rendering logic and features (complementary filter, flicker-free
double-buffering, pitch ladder, bank indicator), landscape 320x240
instead of round 240x240. See that folder's own `CHANGELOG.md` for the
full list of what changed in the port.

The Android/Wear OS companion apps live in [`android/`](android/):
- `android/watch_app/wear_os/` — Wear OS app for Galaxy Watch 4
- `android/phone_app/` — Android phone relay app

Wiring diagrams: [`../../docs/wiring.md`](../../docs/wiring.md)

---

## Hardware

| Component | Details |
|-----------|---------|
| ESP32 | Any variant (DevKit, ESP32-S3, etc.) |
| Display | 1.28" GC9A01 round IPS TFT, 240×240, SPI |
| IMU | MPU6050 (I2C) — for MPU6050 version |
| Watch | Samsung Galaxy Watch 4 — for WiFi version |

---

## Wiring

### MPU6050 Version

| MPU6050 | ESP32 |
|---------|-------|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

| GC9A01 | ESP32 |
|--------|-------|
| VCC | 3.3V |
| GND | GND |
| SCL | GPIO 18 |
| SDA/MOSI | GPIO 23 |
| RST | GPIO 4 |
| DC | GPIO 2 |
| CS | GPIO 5 |
| BL | GPIO 21 (PWM backlight) |

---

## Setup Instructions

### 1. Install Arduino Libraries

In Arduino IDE → Library Manager, install:
- `TFT_eSPI` by Bodmer
- `MPU6050` by Electronic Cats

### 2. Configure TFT_eSPI

Follow the instructions in `glass_cockpit/tft_espi_config.h`
to edit your TFT_eSPI library files.

### 3. Flash ESP32

- For MPU6050 version: open `glass_cockpit/glass_cockpit.ino`
- For Watch 4 version: open `glass_cockpit_wifi/glass_cockpit_wifi.ino`

Select your ESP32 board in Arduino IDE and upload.

---

## Galaxy Watch 4 Setup (WiFi version only)

### Architecture
```
Watch 4  →(BT/Wearable API)→  Android Phone  →(UDP/WiFi)→  ESP32
```

### Steps
1. Create a new Wear OS project in Android Studio
2. Add `WatchSensorService.kt` and `MainActivity.kt` (from `android/watch_app/wear_os/`) to the watch app
3. Create a new Android phone project
4. Add `PhoneListenerService.kt` and `PhoneMainActivity.kt` (from `android/phone_app/`)
5. Connect your phone to the `GlassCockpit` WiFi network (created by ESP32)
6. Start the Watch app, then Start the Phone relay app

### UDP Packet Format
```
ACC,<ax>,<ay>,<az>   # accelerometer in m/s²
GYR,<gx>,<gy>,<gz>  # gyroscope in rad/s
```

---

## Display Toggle: Round ↔ Square

In `glass_cockpit.ino`, change:
```cpp
#define DISPLAY_ROUND   // ← round GC9A01
// #define DISPLAY_SQUARE  // ← rectangular ILI9341/ST7789
```

This single line switches circular pixel clipping on/off and adjusts
screen dimensions accordingly.

---

## Features

- ✅ Artificial horizon (pitch + roll)
- ✅ Rotated horizon line (true roll rendering)
- ✅ Pitch ladder (±30°)
- ✅ Bank angle indicator
- ✅ Aircraft symbol
- ✅ Flicker-free sprite double-buffering
- ✅ Circular clipping for round display
- ✅ PWM backlight control (day/night)
- ✅ Engine vibration filtering (MPU6050 DLPF)
- ✅ Complementary filter (gyro + accel fusion)

---

## Car Installation Tips

- Mount MPU6050 flat and level in the car (or calibrate offsets)
- Use PWM backlight dimming for night driving
- Power ESP32 from a USB car charger (5V/1A minimum)
- The GC9A01 display runs on 3.3V only
