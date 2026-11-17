# st7789v_240x320 changelog

## v1 (2026-09-22)

Initial bring-up/test-pattern tool for the Estardyn 2.0" ST7789V
240x320 SPI panel -- same init as `clock_weather_tft` (confirmed working
on real hardware). 6 cycling patterns (color bars, solid R/G/B, border +
corner labels + crosshair, checkerboard) every 3s, with the active
pattern and init params printed over Serial so it's easy to correlate
what's on screen with the log. Built to diagnose a "weird pattern" issue
that turned out to be a different, unrelated cause: the board this was
first tested on was actually running the wrong panel's driver
(`st7735s_160x80`'s ST7735S init against an ST7789V panel). Confirmed
correct on real hardware once pointed at the right sketch.

## v2 (2026-09-24)

Switched from software (bit-banged) SPI to real hardware SPI. The
`Adafruit_ST7789(cs, dc, mosi, sclk, rst)` constructor picks
`Adafruit_SPITFT`'s bit-banged path, not hardware SPI -- discovered and
measured in `glass_cockpit_st7789v` at ~46us/pixel (a full-frame push
took 3.5 SECONDS there), regardless of `setSPISpeed()`. Switched to
`Adafruit_ST7789(&SPI, cs, dc, rst)` plus `SPI.begin(sck, -1, mosi, cs)`
in `setup()`, which selects real hardware SPI -- ESP32-C3's SPI
peripheral still remaps onto the same GPIOs, so the wiring is unchanged.
Also added `tft.setSPISpeed(40000000)`, which only actually does
anything once hardware SPI is in use. Pattern logic itself is untouched.
Compiles clean; not yet re-flashed to hardware (only one board exists
and it's currently running `glass_cockpit_st7789v`).
