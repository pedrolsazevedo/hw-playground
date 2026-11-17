// ============================================================
// NEO-M10 GNSS bring-up
// ESP32-C3 + u-blox NEO-M10 (GPS/GLONASS/Galileo/BeiDou) UART module
// Standalone project. Serial is still the primary/detailed interface
// (raw char/sentence counters etc), but this board's TFT is already
// wired from mpu6050_bargraph -- since this sketch previously left it
// untouched, it just showed a frozen leftover frame from whichever
// firmware ran before it (TFTs hold their last frame with no refresh
// needed, so "not updating" looked like "stuck"). Now shows a live
// summary so the screen always reflects what THIS sketch is doing.
// ============================================================
// Libraries (install via Arduino IDE Library Manager):
//   - TinyGPSPlus (by Mikal Hart)
//   - Adafruit ST7735 and ST7789 Library
//   - Adafruit GFX Library
// ============================================================

#include <HardwareSerial.h>
#include <TinyGPSPlus.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// Same pins/init as mpu6050_bargraph and clock_weather_tft -- this is the
// same physical board's ST7789V, confirmed to have no backlight pin.
#define TFT_MOSI 6
#define TFT_SCLK 7
#define TFT_CS   10
#define TFT_DC   2
#define TFT_RST  3
#define TFT_W 240
#define TFT_H 320

// The (cs, dc, mosi, sclk, rst) constructor picks Adafruit_SPITFT's
// bit-banged SOFTWARE SPI path, not hardware SPI -- measured on this same
// panel (in glass_cockpit_st7789v) at ~46us/pixel, regardless of
// setSPISpeed(). The (SPIClass*, cs, dc, rst) constructor selects real
// hardware SPI; ESP32-C3's SPI peripheral still remaps to any GPIO via
// SPI.begin() in setup(), so the wiring is unchanged.
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

#define COL_BG      0x0000
#define COL_FG      0xFFFF
#define COL_DIM     0x7BEF
#define COL_ACCENT  0x07FF
#define COL_WARN    0x780F
#define COL_GOOD    0x07E0

// GPIO20/21 are this ESP32-C3 Super Mini's own silkscreen-labeled RX/TX
// pins (default UART0) -- free to reuse for a second UART here because
// Serial (USB-CDC, CDCOnBoot=cdc) doesn't touch them. Not shared with the
// TFT (SPI: 6/7/10/2/3) or MPU6050 (I2C: 8/9) from the other sensor
// project on this same board -- see .claude/skills/hardware-and-tools/SKILL.md
#define GPS_RX_PIN 20  // ESP receives <- GPS TX
#define GPS_TX_PIN 21  // ESP transmits -> GPS RX

// PPS (pulse-per-second): a precise ~100us-wide pulse the instant each
// UTC second begins, output once the receiver has enough satellites for
// time discipline -- often BEFORE a full position fix, so it's a useful
// early sign the module is actually locking onto satellites at all.
// GPIO4 is otherwise unused on this board (freed up when the TFT turned
// out to have no backlight pin -- see mpu6050_bargraph's wiring notes).
#define GPS_PPS_PIN 4

HardwareSerial GPSSerial(1);
TinyGPSPlus gps;

volatile unsigned long ppsCount = 0;
volatile unsigned long lastPpsMicros = 0;

void IRAM_ATTR onPpsPulse() {
  ppsCount++;
  lastPpsMicros = micros();
}

// u-blox M10 modules commonly ship at 38400 by default (unlike the
// classic M8N's 9600), but resellers/clones vary this depending on their
// own factory config -- sweep instead of guessing. Same technique used to
// find the Zinwell router's console baud rate earlier in this project.
const long CANDIDATE_BAUDS[] = {38400, 9600, 4800, 115200, 57600};
const int NUM_BAUDS = sizeof(CANDIDATE_BAUDS) / sizeof(CANDIDATE_BAUDS[0]);
#define BAUD_TRIAL_MS 2500
int baudIndex = 0;
unsigned long baudTrialStart = 0;
unsigned long charsAtTrialStart = 0;
unsigned long sentencesAtTrialStart = 0;
bool baudLocked = false;

#define STATUS_INTERVAL_MS 1000
unsigned long lastStatus = 0;

void beginGpsSerial(long baud) {
  GPSSerial.end();
  GPSSerial.begin(baud, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  baudTrialStart = millis();
  charsAtTrialStart = gps.charsProcessed();
  sentencesAtTrialStart = gps.passedChecksum();
  Serial.printf("=== trying %ld baud ===\n", baud);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  Serial.println("NEO-M10 GPS bring-up -- sweeping baud rates, feeding raw NMEA into TinyGPSPlus.");
  Serial.println("No fix indoors is normal; this module needs open sky. Watch 'chars processed'");
  Serial.println("below to confirm wiring even before a fix or before the baud rate locks in.");

  pinMode(GPS_PPS_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(GPS_PPS_PIN), onPpsPulse, RISING);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(TFT_W, TFT_H);
  tft.setSPISpeed(40000000);
  tft.setRotation(0);
  drawStatic();

  beginGpsSerial(CANDIDATE_BAUDS[baudIndex]);
}

void loop() {
  while (GPSSerial.available()) {
    gps.encode(GPSSerial.read());
  }

  unsigned long now = millis();

  if (!baudLocked && now - baudTrialStart >= BAUD_TRIAL_MS) {
    // Gate on an actual VALID (checksum-passed) sentence, not raw byte
    // volume -- a wrong baud rate still streams a continuous flood of
    // misframed bytes into gps.encode(), so charsProcessed() alone
    // false-locks onto the very first candidate almost every time.
    unsigned long sentGained = gps.passedChecksum() - sentencesAtTrialStart;
    if (sentGained > 0) {
      baudLocked = true;
      Serial.printf("GPS baud locked at %ld (%lu valid sentence(s) parsed in this window)\n",
                    CANDIDATE_BAUDS[baudIndex], sentGained);
    } else {
      baudIndex = (baudIndex + 1) % NUM_BAUDS;
      beginGpsSerial(CANDIDATE_BAUDS[baudIndex]);
    }
  }

  if (now - lastStatus >= STATUS_INTERVAL_MS) {
    lastStatus = now;
    printStatus();
  }
}

void printStatus() {
  noInterrupts();
  unsigned long ppsCountSnapshot = ppsCount;
  unsigned long lastPpsMicrosSnapshot = lastPpsMicros;
  interrupts();
  unsigned long ppsAgoMs = (micros() - lastPpsMicrosSnapshot) / 1000;

  Serial.printf("pps=%lu (last %lums ago)  |  ", ppsCountSnapshot, ppsCountSnapshot ? ppsAgoMs : 0);

  Serial.printf("chars=%lu sentences=%lu withFix=%lu failedChecksum=%lu  |  ",
                gps.charsProcessed(), gps.passedChecksum(), gps.sentencesWithFix(), gps.failedChecksum());

  if (!baudLocked) {
    Serial.printf("still sweeping baud (currently %ld)\n", CANDIDATE_BAUDS[baudIndex]);
  } else if (!gps.location.isValid()) {
    Serial.printf("no fix yet (sats=%d)\n", gps.satellites.isValid() ? gps.satellites.value() : 0);
  } else {
    Serial.printf("FIX lat=%.6f lon=%.6f alt=%.1fm sats=%d hdop=%.1f",
                  gps.location.lat(), gps.location.lng(),
                  gps.altitude.isValid() ? gps.altitude.meters() : 0.0,
                  gps.satellites.isValid() ? gps.satellites.value() : 0,
                  gps.hdop.isValid() ? gps.hdop.hdop() : 0.0);
    if (gps.time.isValid()) {
      Serial.printf(" utc=%02d:%02d:%02d", gps.time.hour(), gps.time.minute(), gps.time.second());
    }
    Serial.println();
  }

  drawStatus(ppsCountSnapshot, ppsAgoMs);
}

// ============================================================
// DISPLAY
// ============================================================
// Static labels, drawn once. Values redraw every status tick via
// setTextColor(fg, bg), which self-clears each glyph -- no full-screen
// flash, same technique used in mpu6050_bargraph.
void drawStatic() {
  tft.fillScreen(COL_BG);

  tft.setTextColor(COL_ACCENT);
  tft.setTextSize(3);
  tft.setCursor(8, 8);
  tft.print("GPS NEO-M10");

  tft.setTextColor(COL_DIM);
  tft.setTextSize(1);
  tft.setCursor(8, 38);
  tft.print("live status -- see Serial for detail");

  tft.drawFastHLine(8, 50, TFT_W - 16, COL_DIM);

  tft.setTextColor(COL_DIM);
  tft.setTextSize(1);
  tft.setCursor(8, 60);
  tft.print("BAUD");
  tft.setCursor(8, 122);
  tft.print("SATELLITES");
  tft.setCursor(8, 192);
  tft.print("FIX");
  tft.setCursor(8, 290);
  tft.print("PPS PULSES");
}

void drawStatus(unsigned long ppsCountSnapshot, unsigned long ppsAgoMs) {
  char buf[32];

  tft.setTextSize(2);
  tft.setTextColor(COL_FG, COL_BG);
  tft.setCursor(8, 78);
  if (baudLocked) snprintf(buf, sizeof(buf), "%-6ld locked   ", CANDIDATE_BAUDS[baudIndex]);
  else            snprintf(buf, sizeof(buf), "%-6ld sweeping ", CANDIDATE_BAUDS[baudIndex]);
  tft.print(buf);

  tft.setTextSize(4);
  tft.setTextColor(gps.satellites.isValid() && gps.satellites.value() > 0 ? COL_GOOD : COL_DIM, COL_BG);
  tft.setCursor(8, 140);
  snprintf(buf, sizeof(buf), "%-3d", gps.satellites.isValid() ? gps.satellites.value() : 0);
  tft.print(buf);

  bool hasFix = gps.location.isValid();
  tft.setTextSize(3);
  tft.setTextColor(hasFix ? COL_GOOD : COL_WARN, COL_BG);
  tft.setCursor(8, 210);
  tft.print(hasFix ? "3D FIX   " : "NO FIX   ");

  tft.setTextSize(1);
  tft.setTextColor(COL_FG, COL_BG);
  tft.setCursor(8, 250);
  if (hasFix) snprintf(buf, sizeof(buf), "lat %.5f       ", gps.location.lat());
  else        snprintf(buf, sizeof(buf), "lat ---              ");
  tft.print(buf);
  tft.setCursor(8, 264);
  if (hasFix) snprintf(buf, sizeof(buf), "lon %.5f       ", gps.location.lng());
  else        snprintf(buf, sizeof(buf), "lon ---              ");
  tft.print(buf);

  tft.setTextSize(2);
  tft.setTextColor(ppsCountSnapshot > 0 ? COL_GOOD : COL_DIM, COL_BG);
  tft.setCursor(8, 308);
  snprintf(buf, sizeof(buf), "%-6lu (%lums ago)   ", ppsCountSnapshot, ppsCountSnapshot ? ppsAgoMs : 0);
  tft.print(buf);
}
