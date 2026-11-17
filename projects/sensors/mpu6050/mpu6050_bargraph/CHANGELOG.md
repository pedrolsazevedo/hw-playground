# mpu6050_bargraph changelog

## v1 (2026-09-22)

Initial standalone project: MPU6050 6-axis accel + gyro on a live bar
graph, driven by an ESP32-C3 Super Mini + the Estardyn 0.96" ST7735S
160x80 SPI display. Separate physical board from the weather station
(`projects/weather/clock_weather_tft`) -- no WiFi, NTP, or weather data,
just the sensor and the display.

- SPI pins (MOSI=6, SCLK=7, CS=10, DC=2, RST=3, BL=4) follow the same
  convention as `clock_weather_tft` (avoids GPIO12-17, reserved for this
  module's internal SPI flash). I2C for the MPU6050 reuses GPIO8/GPIO9,
  the same pins `clock_weather`'s OLED uses -- proven to boot cleanly
  despite being ESP32-C3 strapping pins.
- 6 bidirectional bars (aX/aY/aZ accel in m/s^2, gX/gY/gZ gyro in deg/s),
  X=red/Y=green/Z=blue per the common IMU axis-color convention. Each bar
  redraws its full track every tick, so it's self-clearing without a
  full-screen flash.
- Screen is tiny (160x80), so values are printed as integers rather than
  with a decimal -- full float precision still goes out over Serial at
  115200 for anything needing more accuracy.
- If MPU6050 init fails, the screen shows a wiring-check message instead
  of bars rather than silently reading garbage.
- Assumes the ST7735S module has a BLK backlight pin (driven HIGH in
  setup) -- unlike the 2.0" ST7789V used elsewhere, this hasn't been
  confirmed against real hardware yet. If your module has no BLK pin, tie
  it straight to 3.3V and drop the pinMode/digitalWrite calls.

Compiles clean at 26% flash usage (347KB / 1.31MB partition). Not yet
tested against real hardware -- wiring and first-boot verification still
pending.

## v2 (2026-09-22)

Confirmed working on real hardware (accel/gyro values tracked live
movement correctly), then made bigger and more colorful per user
feedback -- the 0.96" screen's original 6-bars-at-once layout was hard
to read. Split into two alternating pages (ACCEL-only, GYRO-only, 3
bars each instead of 6), roughly doubling each bar's height and using
a size-2 axis-letter label, at the cost of only seeing half the axes at
a glance.

## v3 (2026-09-22)

Switched from the assumed 0.96" ST7735S (160x80) to the 2.0" ST7789V
(240x320) -- a display bring-up tool (`projects/display/`) revealed the
board actually has the larger panel, not the smaller one originally
assumed from the parts list. With ~4x the pixels, went back to showing
all 6 axes on one screen at once (no more paging), with bars far larger
than either 0.96" layout could fit.

## v4 (2026-09-22)

Fixed visible flicker: `drawAxisBar()` was clearing each bar's entire
track to background and redrawing it every ~100ms tick, even when the
value barely changed -- same full-redraw-every-tick mistake
`clock_weather_tft` had already hit and fixed. Switched to delta
drawing: track the previous bar's pixel extent and only paint the
grown/shrunk sliver each tick, so a near-static reading doesn't
blank-and-refill the whole bar.

## v5 (2026-09-24)

Switched from software (bit-banged) SPI to real hardware SPI. The
`Adafruit_ST7789(cs, dc, mosi, sclk, rst)` constructor picks
`Adafruit_SPITFT`'s bit-banged path, not hardware SPI -- discovered and
measured in `glass_cockpit_st7789v` at ~46us/pixel (a full-frame push
took 3.5 SECONDS there), regardless of `setSPISpeed()`. Switched to
`Adafruit_ST7789(&SPI, cs, dc, rst)` plus `SPI.begin(sck, -1, mosi, cs)`
in `setup()`, which selects real hardware SPI -- ESP32-C3's SPI
peripheral still remaps onto the same GPIOs, so the wiring is unchanged.
Also added `tft.setSPISpeed(40000000)`, which only actually does
anything once hardware SPI is in use. The v4 delta-draw fix already kept
per-tick redraw regions small, so the practical impact here is smaller
than in a project pushing full frames, but every draw call now runs
through the fast path instead of the slow one. Compiles clean; not yet
re-flashed to hardware (only one board exists and it's currently running
`glass_cockpit_st7789v`).
