# Wiring Reference

## MPU6050 → ESP32

```
MPU6050        ESP32
-------        -----
VCC    ──────  3.3V
GND    ──────  GND
SDA    ──────  GPIO 21
SCL    ──────  GPIO 22
```

## GC9A01 Round Display → ESP32

```
GC9A01         ESP32
------         -----
VCC    ──────  3.3V
GND    ──────  GND
SCL    ──────  GPIO 18  (SPI Clock)
SDA    ──────  GPIO 23  (MOSI)
RES    ──────  GPIO 4   (Reset)
DC     ──────  GPIO 2   (Data/Command)
CS     ──────  GPIO 5   (Chip Select)
BL     ──────  GPIO 21  (Backlight PWM — optional)
```

> ⚠️ The GC9A01 is 3.3V only. Do NOT connect to 5V.

## Notes

- If SDA (GPIO 21) conflicts between MPU6050 and BL pin,
  move BL to GPIO 15 or any free GPIO and update TFT_BL_PIN in the sketch.
- SPI and I2C are different buses — no conflict between display (SPI)
  and MPU6050 (I2C).
- GPIO 21 and 22 are the default I2C pins on most ESP32 boards.
