# clock_weather_tft changelog

## v1 (2026-09-22)

Initial color-TFT variant of `clock_weather/`, built for the Estardyn
2.0" ST7789V 240x320 SPI IPS display (one of the newly-acquired parts).
Same data sources (NTP + OpenWeatherMap) as the OLED version, redesigned
for the much larger color canvas:

- Vector-drawn weather icons (sun/cloud/rain/snow/storm/mist), instead of
  the OLED version's single ASCII glyph -- drawn with basic `Adafruit_GFX`
  primitives, no new bitmap assets needed.
- Per-condition accent color (warm yellow for clear, blue for rain,
  purple for storms, pale blue for snow, muted teal for mist/fog, gray
  for clouds) applied to the icon, temperature, and clock-page accents.
- Shows more of what's already being fetched from OWM that the tiny OLED
  never had room for: full description text alongside feels-like and
  humidity, all at once instead of packed into 2 lines.
- Easter-egg bitmaps (Clawd/UFO) reused as-is from `clock_weather/`,
  scaled 2x and centered rather than stretched.
- Uses `Adafruit_ST7789` (sketch-local pin config via constructor) rather
  than `TFT_eSPI` (used by `glass_cockpit/`, which requires editing the
  library's own header file) -- simpler and fully reproducible from a
  clean checkout for this display's needs.

Compiles clean at 90% flash usage (1.18MB / 1.31MB partition). Not yet
tested against real hardware -- wiring and first-boot verification still
pending.

## v2 (2026-09-22)

First real-hardware flash and wiring correction, against the actual board
in hand: an ESP32-C3 Super Mini clone (not the official DevKitM-1 assumed
in v1), confirmed via a product pinout photo the user provided. See
`wiring_esp32c3_st7789v.png` and the board's own entry in
`.claude/skills/hardware-and-tools/SKILL.md` for the real layout.

- Removed `TFT_BL` entirely -- this display module has no backlight
  control pin (backlight is wired on internally, always on), so GPIO4 is
  unused and free for other purposes.
- Added `#pragma once` to `weather_config.h` / `.h.example`, matching
  `clock_weather/`'s config header (was missing in the initial v1 files).
- Confirmed `tft.init()` completes and the board proceeds to WiFi scan on
  first boot -- SPI wiring (MOSI/SCLK/CS/DC/RST) verified working.

## v3 (2026-09-22)

Fixed visible flicker: `loop()` was calling `tft.fillScreen()` + a full
page redraw unconditionally every ~200ms (5Hz), flashing the whole panel
black before every redraw regardless of whether anything had changed.

- The screen now only does a full `fillScreen()` + full-page redraw when
  the active page changes or weather data refreshes (`pageChanged` /
  `weatherChanged` / `firstDraw`), not on every loop iteration.
- Added a once-a-second partial "tick" redraw for the clock page only,
  touching just the time, seconds, and signal-bar regions --
  `tft.setTextColor(fg, COL_BG)`'s background argument makes each glyph
  self-clearing, so no full-screen flash is needed to avoid ghosting from
  the old digits.
- The weather page and easter-egg page are static between data/page
  changes, so they no longer redraw at all outside of those events.

## v4 (2026-09-24)

Switched from software (bit-banged) SPI to real hardware SPI. The
`Adafruit_ST7789(cs, dc, mosi, sclk, rst)` constructor picks
`Adafruit_SPITFT`'s bit-banged path, not hardware SPI -- discovered and
measured in `glass_cockpit_st7789v` at ~46us/pixel (a full-frame push
took 3.5 SECONDS there), regardless of `setSPISpeed()`. Switched to
`Adafruit_ST7789(&SPI, cs, dc, rst)` plus `SPI.begin(sck, -1, mosi, cs)`
in `setup()`, which selects real hardware SPI -- ESP32-C3's SPI
peripheral still remaps onto the same GPIOs, so the wiring is unchanged.
Also added `tft.setSPISpeed(40000000)`, which only actually does
anything once hardware SPI is in use. This project already avoided large
full-screen redraws (see v3), so the practical impact here is smaller
than in a project that pushes full frames, but every `fillRect`/text draw
now runs through the fast path instead of the slow one. Compiles clean;
not yet re-flashed to hardware (only one board exists and it's currently
running `glass_cockpit_st7789v`).
