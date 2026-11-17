// ============================================================
// Clock + Weather Station — color TFT variant
// ESP32-C3 + Estardyn 2.0" ST7789V 240x320 SPI IPS TFT
// Same data sources as clock_weather/ (NTP + OpenWeatherMap), redesigned
// for the much larger color canvas: bigger text, per-condition accent
// colors, and vector-drawn weather icons instead of tiny ASCII glyphs.
// ============================================================
// Libraries (install via Arduino IDE Library Manager):
//   - Adafruit ST7735 and ST7789 Library
//   - Adafruit GFX Library
//   - ArduinoJson  (by Benoit Blanchon)
// ============================================================

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <esp_system.h>
#include "weather_config.h"  // copy weather_config.h.example -> weather_config.h and fill in your values
#include "bitmaps.h"          // easter-egg Clawd/UFO bitmaps, shared with clock_weather/ -- copy that file here too

// How often to refresh weather (ms)
#define WEATHER_INTERVAL_MS  600000UL  // 10 minutes
#define NTP_SYNC_MAX_ATTEMPTS 20
#define NTP_RETRY_INTERVAL_MS 30000UL
#define WIFI_RETRY_INTERVAL_MS 30000UL

// ============================================================
// TFT — Estardyn ST7789V, 240x320, SPI
// ============================================================
// avoids GPIO12-17 (reserved for this ESP32-C3 module's internal SPI
// flash) -- see .claude/skills/hardware-and-tools/SKILL.md
#define TFT_MOSI 6
#define TFT_SCLK 7
#define TFT_CS   10
#define TFT_DC   2
#define TFT_RST  3
// no backlight pin -- this module's backlight is wired on internally, always on

#define TFT_W 240
#define TFT_H 320

// The (cs, dc, mosi, sclk, rst) constructor picks Adafruit_SPITFT's
// bit-banged SOFTWARE SPI path, not hardware SPI -- measured on this same
// panel (in glass_cockpit_st7789v) at ~46us/pixel, regardless of
// setSPISpeed(). The (SPIClass*, cs, dc, rst) constructor selects real
// hardware SPI; ESP32-C3's SPI peripheral still remaps to any GPIO via
// SPI.begin() in setup(), so the wiring is unchanged.
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// ============================================================
// Color palette (RGB565)
// ============================================================
#define COL_BG      0x0000  // black
#define COL_FG      0xFFFF  // white
#define COL_DIM     0x7BEF  // mid gray
#define COL_ACCENT  0x07FF  // cyan (default/neutral accent)
#define COL_SUN     0xFEA0  // warm yellow
#define COL_CLOUD   0x8C71  // light gray-blue
#define COL_RAIN    0x241F  // deep blue
#define COL_STORM   0x780F  // purple
#define COL_SNOW    0xE71C  // pale blue-white
#define COL_MIST    0x6B4D  // muted teal-gray

// ============================================================
// State
// ============================================================
struct Weather {
  float   temp      = 0;
  float   feelsLike = 0;
  int     humidity  = 0;
  int     conditionId = 0;
  char    desc[32]  = "---";
  bool    valid     = false;
};

Weather weather;
unsigned long lastWeatherFetch = 0;
unsigned long lastNtpRetry = 0;
unsigned long lastWifiRetry = 0;

#define PAGE_INTERVAL_MS 6000
unsigned long lastPageSwitch = 0;
int currentPage = 0;
#define NUM_PAGES 2   // 0 = clock, 1 = weather

// Clock page redraws in two tiers: a full layout redraw on page/data change,
// and a lightweight once-a-second "portion" redraw (time/seconds/signal only)
// the rest of the loop -- avoids the full-screen flicker of redrawing
// everything at loop speed.
#define TICK_INTERVAL_MS 1000
unsigned long lastTick = 0;
bool firstDraw = true;

#define EASTER_EGG_CHANCE 8  // 1-in-N chance per page switch
bool showEasterEgg = false;
bool eggIsUfo = false;

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(TFT_W, TFT_H);
  tft.setSPISpeed(40000000);
  tft.setRotation(0); // portrait; use 1 or 3 for landscape depending on your module's orientation
  tft.fillScreen(COL_BG);

  showBootScreen();

  WiFi.onEvent(onWifiEvent);
  connectWiFi();

  configTzTime(TIMEZONE, NTP_SERVER1, NTP_SERVER2);
  Serial.print("Syncing NTP");
  struct tm t;
  bool ntpSynced = false;
  for (int i = 0; i < NTP_SYNC_MAX_ATTEMPTS; i++) {
    if (getLocalTime(&t, 10)) { ntpSynced = true; break; }
    Serial.print(".");
    delay(500);
  }
  Serial.println(ntpSynced ? " OK" : " FAILED (will keep retrying in background)");

  fetchWeather();
  lastWeatherFetch = millis();
  lastPageSwitch   = millis();
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  unsigned long now = millis();

  if (WiFi.status() != WL_CONNECTED && now - lastWifiRetry >= WIFI_RETRY_INTERVAL_MS) {
    Serial.println("Retrying WiFi connection...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWifiRetry = now;
  }

  struct tm t;
  if (!getLocalTime(&t, 10) && now - lastNtpRetry >= NTP_RETRY_INTERVAL_MS) {
    Serial.println("Retrying NTP sync...");
    configTzTime(TIMEZONE, NTP_SERVER1, NTP_SERVER2);
    lastNtpRetry = now;
  }

  bool weatherChanged = false;
  if (now - lastWeatherFetch >= WEATHER_INTERVAL_MS) {
    fetchWeather();
    lastWeatherFetch = now;
    weatherChanged = true;
  }

  bool pageChanged = false;
  if (now - lastPageSwitch >= PAGE_INTERVAL_MS) {
    currentPage = (currentPage + 1) % NUM_PAGES;
    lastPageSwitch = now;
    long r = random(EASTER_EGG_CHANCE * 2);
    showEasterEgg = (r < 2);
    eggIsUfo = (r == 1);
    pageChanged = true;
    if (showEasterEgg) {
      Serial.printf("Easter egg: %s (r=%ld)\n", eggIsUfo ? "UFO" : "Clawd", r);
    }
  }

  if (firstDraw || pageChanged || weatherChanged) {
    tft.fillScreen(COL_BG);
    if (showEasterEgg)         drawEasterEggPage();
    else if (currentPage == 0) drawClockPage(true);
    else                        drawWeatherPage();
    lastTick = now;
    firstDraw = false;
  } else if (!showEasterEgg && currentPage == 0 && now - lastTick >= TICK_INTERVAL_MS) {
    drawClockPage(false);
    lastTick = now;
  }

  delay(50);
}

// ============================================================
// WEATHER -> THEME COLOR / ICON
// ============================================================
uint16_t conditionColor(int code) {
  if (code >= 200 && code < 300) return COL_STORM;
  if (code >= 300 && code < 600) return COL_RAIN;   // drizzle + rain
  if (code >= 600 && code < 700) return COL_SNOW;
  if (code >= 700 && code < 800) return COL_MIST;
  if (code == 800)                return COL_SUN;
  if (code > 800)                 return COL_CLOUD;
  return COL_ACCENT;
}

// Vector-drawn weather icons, centered at (cx, cy), sized by `r`.
void drawWeatherIcon(int cx, int cy, int r, int code) {
  uint16_t col = conditionColor(code);

  if (code == 800) { // clear sky -- sun
    tft.fillCircle(cx, cy, r * 0.5, col);
    for (int i = 0; i < 8; i++) {
      float a = i * PI / 4.0;
      int x1 = cx + cos(a) * r * 0.7,  y1 = cy + sin(a) * r * 0.7;
      int x2 = cx + cos(a) * r,        y2 = cy + sin(a) * r;
      tft.drawLine(x1, y1, x2, y2, col);
    }
    return;
  }

  if (code > 800 || (code >= 700 && code < 800)) { // clouds / mist -- cloud shape
    tft.fillCircle(cx - r * 0.35, cy, r * 0.4, col);
    tft.fillCircle(cx + r * 0.1,  cy - r * 0.2, r * 0.5, col);
    tft.fillCircle(cx + r * 0.5,  cy, r * 0.35, col);
    tft.fillRect(cx - r * 0.35, cy, r * 0.9, r * 0.35, col);
    if (code >= 700 && code < 800) { // mist lines under the cloud
      for (int i = 0; i < 3; i++) {
        tft.drawFastHLine(cx - r * 0.6, cy + r * 0.5 + i * 8, r * 1.2, COL_DIM);
      }
    }
    return;
  }

  // storm / drizzle / rain / snow -- cloud on top, precipitation below
  tft.fillCircle(cx - r * 0.35, cy - r * 0.3, r * 0.4, COL_CLOUD);
  tft.fillCircle(cx + r * 0.1,  cy - r * 0.5, r * 0.5, COL_CLOUD);
  tft.fillCircle(cx + r * 0.5,  cy - r * 0.3, r * 0.35, COL_CLOUD);
  tft.fillRect(cx - r * 0.35, cy - r * 0.3, r * 0.9, r * 0.35, COL_CLOUD);

  if (code >= 200 && code < 300) { // thunderstorm -- bolt
    int bx = cx, by = cy + r * 0.2;
    tft.fillTriangle(bx, by, bx + r * 0.3, by, bx - r * 0.1, by + r * 0.5, col);
    tft.fillTriangle(bx - r * 0.1, by + r * 0.5, bx + r * 0.2, by + r * 0.3, bx - r * 0.3, by + r * 0.9, col);
  } else if (code >= 600 && code < 700) { // snow -- flakes
    for (int i = -1; i <= 1; i++) {
      int fx = cx + i * r * 0.35, fy = cy + r * 0.5;
      tft.drawLine(fx - 4, fy, fx + 4, fy, col);
      tft.drawLine(fx, fy - 4, fx, fy + 4, col);
      tft.drawLine(fx - 3, fy - 3, fx + 3, fy + 3, col);
      tft.drawLine(fx - 3, fy + 3, fx + 3, fy - 3, col);
    }
  } else { // drizzle / rain -- drops
    for (int i = -1; i <= 1; i++) {
      int dx = cx + i * r * 0.35, dy = cy + r * 0.4;
      tft.drawLine(dx, dy, dx - 3, dy + 10, col);
    }
  }
}

// ============================================================
// PAGES
// ============================================================
// fullRedraw draws the whole page (called on page/data change); the
// once-a-second partial tick (fullRedraw=false) only touches the time,
// seconds, and signal bars -- setTextColor's bg argument makes each glyph
// self-clearing, so no full-screen flash is needed to avoid ghosting.
void drawClockPage(bool fullRedraw) {
  struct tm t;
  if (!getLocalTime(&t, 10)) return;

  tft.setTextSize(6);
  tft.setTextColor(COL_ACCENT, COL_BG);
  char timeBuf[6];
  strftime(timeBuf, sizeof(timeBuf), "%H:%M", &t);
  tft.setCursor(20, 60);
  tft.print(timeBuf);

  tft.setTextSize(2);
  tft.setTextColor(COL_DIM, COL_BG);
  char secBuf[3];
  strftime(secBuf, sizeof(secBuf), "%S", &t);
  tft.setCursor(198, 90);
  tft.print(secBuf);

  drawSignalBars(TFT_W - 40, 10, WiFi.RSSI());

  if (!fullRedraw) return;

  tft.drawFastHLine(10, 140, TFT_W - 20, COL_DIM);

  char dateBuf[24];
  strftime(dateBuf, sizeof(dateBuf), "%A", &t);
  tft.setTextColor(COL_FG);
  tft.setTextSize(2);
  tft.setCursor(20, 160);
  tft.print(dateBuf);

  strftime(dateBuf, sizeof(dateBuf), "%d %b %Y", &t);
  tft.setTextColor(COL_DIM);
  tft.setTextSize(2);
  tft.setCursor(20, 190);
  tft.print(dateBuf);

  if (weather.valid) {
    const char* unit = strcmp(OWM_UNITS, "metric") == 0 ? "C" : "F";
    tft.setTextColor(conditionColor(weather.conditionId));
    tft.setTextSize(3);
    tft.setCursor(20, 250);
    tft.printf("%.0f%s", weather.temp, unit);
    drawWeatherIcon(TFT_W - 60, 265, 35, weather.conditionId);
  }
}

void drawWeatherPage() {
  if (!weather.valid) {
    tft.setTextColor(COL_DIM);
    tft.setTextSize(2);
    tft.setCursor(20, 140);
    tft.print("Fetching weather...");
    return;
  }

  tft.setTextColor(COL_FG);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print(OWM_CITY);

  tft.drawFastHLine(10, 36, TFT_W - 20, COL_DIM);

  drawWeatherIcon(TFT_W / 2, 110, 55, weather.conditionId);

  const char* unit = strcmp(OWM_UNITS, "metric") == 0 ? "C" : "F";
  uint16_t accent = conditionColor(weather.conditionId);

  tft.setTextColor(accent);
  tft.setTextSize(5);
  char tempBuf[8];
  snprintf(tempBuf, sizeof(tempBuf), "%.0f%s", weather.temp, unit);
  int16_t x1, y1; uint16_t tw, th;
  tft.getTextBounds(tempBuf, 0, 0, &x1, &y1, &tw, &th);
  tft.setCursor((TFT_W - tw) / 2, 190);
  tft.print(tempBuf);

  tft.setTextColor(COL_DIM);
  tft.setTextSize(2);
  char descBuf[32];
  strncpy(descBuf, weather.desc, sizeof(descBuf) - 1);
  descBuf[sizeof(descBuf) - 1] = '\0';
  tft.getTextBounds(descBuf, 0, 0, &x1, &y1, &tw, &th);
  tft.setCursor((TFT_W - tw) / 2, 235);
  tft.print(descBuf);

  tft.drawFastHLine(10, 265, TFT_W - 20, COL_DIM);

  tft.setTextColor(COL_FG);
  tft.setTextSize(2);
  tft.setCursor(20, 280);
  tft.printf("Feels %.0f%s", weather.feelsLike, unit);
  tft.setCursor(20, 300);
  tft.printf("Humidity %d%%", weather.humidity);
}

void drawEasterEggPage() {
  // Original bitmaps are 128x32 monochrome; scale 2x and center on the
  // much larger color canvas rather than stretching to fill it.
  int scale = 2;
  int w = 128 * scale, h = 32 * scale;
  int x0 = (TFT_W - w) / 2, y0 = (TFT_H - h) / 2;
  const uint8_t* bmp = eggIsUfo ? BITMAP_UFO : BITMAP_CLAWD;

  for (int y = 0; y < 32; y++) {
    for (int x = 0; x < 128; x++) {
      int byteIndex = (y * 128 + x) / 8;
      int bitIndex  = 7 - (x % 8);
      bool on = (bmp[byteIndex] >> bitIndex) & 1;
      if (on) {
        tft.fillRect(x0 + x * scale, y0 + y * scale, scale, scale, COL_ACCENT);
      }
    }
  }
}

// ============================================================
// BOOT SCREEN
// ============================================================
void showBootScreen() {
  tft.fillScreen(COL_BG);
  tft.setTextColor(COL_ACCENT);
  tft.setTextSize(4);
  tft.setCursor(30, 100);
  tft.print("CLOCK");
  tft.setTextSize(2);
  tft.setTextColor(COL_DIM);
  tft.setCursor(30, 150);
  tft.print("WEATHER STATION");
  tft.drawRect(10, 10, TFT_W - 20, TFT_H - 20, COL_DIM);
  delay(1500);
}

// ============================================================
// WIFI
// ============================================================
const char* wifiDisconnectReasonStr(uint8_t reason) {
  switch (reason) {
    case 2:   return "AUTH_EXPIRE";
    case 3:   return "AUTH_LEAVE";
    case 4:   return "ASSOC_EXPIRE";
    case 5:   return "ASSOC_TOOMANY";
    case 6:   return "NOT_AUTHED";
    case 7:   return "NOT_ASSOCED";
    case 8:   return "ASSOC_LEAVE";
    case 9:   return "ASSOC_NOT_AUTHED";
    case 15:  return "4WAY_HANDSHAKE_TIMEOUT";
    case 200: return "BEACON_TIMEOUT";
    case 201: return "NO_AP_FOUND";
    case 202: return "AUTH_FAIL";
    case 203: return "ASSOC_FAIL";
    case 204: return "HANDSHAKE_TIMEOUT";
    default:  return "unknown";
  }
}

void onWifiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    uint8_t reason = info.wifi_sta_disconnected.reason;
    Serial.printf("WiFi disconnect event: reason=%d (%s)\n", reason, wifiDisconnectReasonStr(reason));
  }
}

void scanForTargetSSID() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect();
  delay(100);

  Serial.println("Scanning WiFi networks...");
  int n = WiFi.scanNetworks();
  bool found = false;
  for (int i = 0; i < n; i++) {
    bool isTarget = WiFi.SSID(i) == WIFI_SSID;
    if (isTarget) found = true;
    Serial.printf("  %s\"%s\" RSSI=%d ch=%d\n", isTarget ? "[TARGET] " : "",
                  WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
  }
  if (!found) {
    Serial.println("  Target SSID not found in scan! (out of range, hidden, or wrong name)");
  }
  WiFi.scanDelete();
  WiFi.disconnect();
  delay(100);
}

void connectWiFi() {
  tft.fillScreen(COL_BG);
  tft.setTextColor(COL_FG);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("WiFi...");

  scanForTargetSSID();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    attempts++;
    tft.fillCircle(10 + (attempts % 20) * 11, 50, 3, COL_ACCENT);
  }

  tft.fillScreen(COL_BG);
  tft.setCursor(10, 10);
  if (WiFi.status() == WL_CONNECTED) {
    tft.setTextColor(COL_SUN);
    tft.print("Connected!");
    tft.setTextColor(COL_DIM);
    tft.setCursor(10, 40);
    tft.print(WiFi.localIP().toString());
    Serial.println("WiFi OK: " + WiFi.localIP().toString());
  } else {
    tft.setTextColor(COL_STORM);
    tft.print("WiFi FAIL");
    Serial.printf("WiFi failed! status=%d (see WL_* enum in wl_definitions.h), attempts=%d\n",
                  WiFi.status(), attempts);
  }
  delay(1500);
}

// ============================================================
// OPENWEATHERMAP
// ============================================================
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Skipping weather fetch: WiFi not connected");
    return;
  }

  String city = OWM_CITY;
  city.replace(" ", "%20");

  String url = OWM_BASE_URL "?q=";
  url += city;
  url += "&units=";
  url += OWM_UNITS;
  url += "&appid=";
  url += OWM_API_KEY;

  HTTPClient http;
  http.begin(url);
  int code = http.GET();

  if (code == 200) {
    String payload = http.getString();
    StaticJsonDocument<1024> doc;
    if (deserializeJson(doc, payload) == DeserializationError::Ok) {
      weather.temp        = doc["main"]["temp"];
      weather.feelsLike   = doc["main"]["feels_like"];
      weather.humidity    = doc["main"]["humidity"];
      weather.conditionId = doc["weather"][0]["id"];
      const char* desc    = doc["weather"][0]["description"];
      strncpy(weather.desc, desc, sizeof(weather.desc) - 1);
      weather.valid = true;
      Serial.printf("Weather: %.1f° %s\n", weather.temp, weather.desc);
    }
  } else {
    Serial.printf("OWM error: %d\n", code);
  }
  http.end();
}

// ============================================================
// WIFI SIGNAL BARS
// ============================================================
void drawSignalBars(int x, int y, int rssi) {
  int bars = 0;
  if      (rssi > -55) bars = 3;
  else if (rssi > -70) bars = 2;
  else if (rssi > -85) bars = 1;

  for (int i = 0; i < 3; i++) {
    int bh = 6 + i * 6;
    int bx = x + i * 10;
    int by = y + 18 - bh;
    uint16_t col = (i < bars) ? COL_ACCENT : COL_DIM;
    tft.fillRect(bx, by, 7, bh, col);
  }
}
