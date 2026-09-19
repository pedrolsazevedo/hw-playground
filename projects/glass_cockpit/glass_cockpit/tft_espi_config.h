// ============================================================
// TFT_eSPI Configuration for GC9A01 Round Display
// ============================================================
// INSTRUCTIONS:
// 1. Find your Arduino libraries folder (usually ~/Arduino/libraries/)
// 2. Open TFT_eSPI/User_Setup_Select.h
// 3. Comment out: #include <User_Setup.h>
// 4. Uncomment:   #include <User_Setups/Setup200_GC9A01.h>
// 5. Open TFT_eSPI/User_Setups/Setup200_GC9A01.h
// 6. Replace its contents with the block below
// ============================================================

/*
--- PASTE THIS INTO: TFT_eSPI/User_Setups/Setup200_GC9A01.h ---

#define USER_SETUP_ID 200
#define GC9A01_DRIVER

#define TFT_WIDTH  240
#define TFT_HEIGHT 240

// ---- Pin definitions — adjust to YOUR wiring ----
#define TFT_MOSI 23   // SDA / MOSI
#define TFT_SCLK 18   // SCL / Clock
#define TFT_CS    5   // Chip Select
#define TFT_DC    2   // Data/Command
#define TFT_RST   4   // Reset
// TFT_BL (backlight) is handled via ledcWrite in the sketch

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF

#define SMOOTH_FONT

#define SPI_FREQUENCY     40000000
#define SPI_READ_FREQUENCY 20000000

--- END PASTE ---
*/

// ============================================================
// Wiring Reference
// ============================================================
// GC9A01 Pin  | ESP32 GPIO
// ------------|------------
// VCC         | 3.3V
// GND         | GND
// SCL         | GPIO 18
// SDA (MOSI)  | GPIO 23
// RES (RST)   | GPIO 4
// DC          | GPIO 2
// CS          | GPIO 5
// BL          | GPIO 21  (PWM backlight)
//
// MPU6050 Pin | ESP32 GPIO
// ------------|------------
// VCC         | 3.3V
// GND         | GND
// SDA         | GPIO 21
// SCL         | GPIO 22
// ============================================================
