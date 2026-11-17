# st7735s_160x80 changelog

## v1 (2026-09-22)

Initial bring-up/test-pattern tool for the Estardyn 0.96" ST7735S
160x80 SPI panel. 6 cycling patterns (color bars, solid R/G/B, border +
corner labels + crosshair, checkerboard) every 3s, with the active
pattern and init params printed over Serial so it's easy to correlate
what's on screen with the log. Used `tft.initR(INITR_MINI160x80)`,
rotation 1 for landscape. Built alongside `st7789v_240x320` to diagnose
a "weird pattern" issue -- turned out the board under test actually has
the 2.0" ST7789V panel, not this 0.96" ST7735S; this tool itself wasn't
the bug, it was being pointed at the wrong physical hardware.

## v2 (2026-09-24)

Switched from software (bit-banged) SPI to real hardware SPI. The
`Adafruit_ST7735(cs, dc, mosi, sclk, rst)` constructor picks
`Adafruit_SPITFT`'s bit-banged path, not hardware SPI -- discovered and
measured on the same library/base class (in `glass_cockpit_st7789v`) at
~46us/pixel, regardless of `setSPISpeed()`. Switched to
`Adafruit_ST7735(&SPI, cs, dc, rst)` plus `SPI.begin(sck, -1, mosi, cs)`
in `setup()`, which selects real hardware SPI -- ESP32-C3's SPI
peripheral still remaps onto the same GPIOs, so the wiring is unchanged.
Also added `tft.setSPISpeed(40000000)`, which only actually does
anything once hardware SPI is in use. Pattern logic itself is untouched.
Compiles clean; not yet re-flashed to hardware (no ST7735S module is
currently wired to any board this session).
