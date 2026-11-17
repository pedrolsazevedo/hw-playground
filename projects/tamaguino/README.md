# Tamaguino

A Tamagotchi clone, ported to this repo's ESP32-C3 Super Mini + ST7789V
hardware from [pedrolsazevedo/Tamaguino](https://github.com/pedrolsazevedo/Tamaguino)
(originally by [Alojz Jakob](http://jakobdesign.com), forked from the
upstream `Tamaguino-WifiKit32` ESP32 variant).

```
tamaguino_st7789v/
├── tamaguino_st7789v.ino   ← ported game (see its own CHANGELOG.md)
├── animations.h            ← original sprite data, byte-for-byte unchanged
└── wiring_esp32c3_tamaguino.png
```

## Hardware

- ESP32-C3 Super Mini
- Estardyn 2.0" ST7789V 240x320 SPI TFT (same wiring as this repo's
  other ST7789V projects)
- 3 momentary pushbuttons (menu/jump, select/pause, back)
- A piezo buzzer

See `tamaguino_st7789v/wiring_esp32c3_tamaguino.png` for the full wiring.

## Why a port instead of using the original directly

The original targets a 128x64 monochrome OLED over I2C, generic ESP32
GPIO numbering, and an older Arduino-ESP32 core's `ledc` sound API (all
since changed in the installed core here). The port keeps every pixel
coordinate and all game logic/timing untouched -- it renders into a
128x64 logical canvas exactly matching the original OLED's resolution,
then upscales 2x onto the real 320x240 screen, so none of the original's
tuned animation math needed rewriting. See the sketch's own header
comment and `CHANGELOG.md` for the full list of what changed and why.
