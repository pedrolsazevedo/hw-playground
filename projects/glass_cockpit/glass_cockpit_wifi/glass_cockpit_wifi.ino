// ============================================================
// Glass Cockpit — ESP32 + GC9A01 + Samsung Watch 4 via WiFi UDP
// ============================================================
// This variant receives IMU data from Samsung Galaxy Watch 4
// via a companion Android phone app over UDP/WiFi.
//
// The ESP32 acts as a WiFi Access Point.
// Phone connects to it and forwards watch sensor data as UDP.
//
// Packet format:
//   "ACC,<ax>,<ay>,<az>"  — accelerometer (m/s²)
//   "GYR,<gx>,<gy>,<gz>"  — gyroscope (rad/s)
// ============================================================

#include <WiFi.h>
#include <WiFiUdp.h>
#include <TFT_eSPI.h>
#include <SPI.h>

// WiFi Access Point credentials
const char* AP_SSID = "GlassCockpit";
const char* AP_PASS = "cockpit123";
const int   UDP_PORT = 4210;

// Display
#define CENTER_X 120
#define CENTER_Y 120
#define RADIUS   120
#define SCREEN_W 240
#define SCREEN_H 240

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);
WiFiUDP udp;

// Sensor state
float ax = 0, ay = 0, az = 9.81f;
float gx = 0, gy = 0, gz = 0;
float filtPitch = 0, filtRoll = 0;
unsigned long lastTime = 0;
unsigned long lastPacket = 0;

void setup() {
  Serial.begin(115200);

  // Start ESP32 as WiFi hotspot
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("AP started: %s  IP: %s\n", AP_SSID,
                WiFi.softAPIP().toString().c_str());

  udp.begin(UDP_PORT);

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  canvas.createSprite(SCREEN_W, SCREEN_H);
  canvas.setColorDepth(16);

  lastTime = millis();

  // Show waiting screen
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(30, 100);
  tft.println("Waiting for Watch...");
  tft.setCursor(30, 120);
  tft.printf("WiFi: %s", AP_SSID);
}

void loop() {
  int pktSize = udp.parsePacket();
  if (pktSize > 0) {
    char buf[64] = {0};
    udp.read(buf, sizeof(buf) - 1);
    lastPacket = millis();

    String msg(buf);
    if (msg.startsWith("ACC,")) {
      sscanf(buf, "ACC,%f,%f,%f", &ax, &ay, &az);
    } else if (msg.startsWith("GYR,")) {
      sscanf(buf, "GYR,%f,%f,%f", &gx, &gy, &gz);
    }
  }

  // Complementary filter
  float dt = (millis() - lastTime) / 1000.0f;
  lastTime = millis();

  if (dt > 0 && dt < 0.5f) {
    float accelPitch = atan2(ay, az) * 180.0f / PI;
    float accelRoll  = atan2(-ax, az) * 180.0f / PI;
    filtPitch = 0.95f * (filtPitch + (gy * 180.0f / PI) * dt) + 0.05f * accelPitch;
    filtRoll  = 0.95f * (filtRoll  + (gx * 180.0f / PI) * dt) + 0.05f * accelRoll;
  }

  // Draw frame
  canvas.fillSprite(TFT_BLACK);
  renderHorizon(filtPitch, filtRoll);
  drawAircraftSymbol();
  drawBankIndicator(filtRoll);
  drawPitchLadder(filtPitch);
  drawHUD(filtPitch, filtRoll);

  // Show connection warning if no data for >2s
  if (millis() - lastPacket > 2000) {
    canvas.setTextColor(TFT_RED);
    canvas.setTextSize(1);
    canvas.setCursor(55, CENTER_Y - 10);
    canvas.print("NO SIGNAL");
  }

  canvas.pushSprite(0, 0);
  delay(20);
}

void renderHorizon(float pitch, float roll) {
  float rollRad = roll * PI / 180.0f;
  float sinR = sin(rollRad);
  float cosR = cos(rollRad);

  for (int x = 0; x < SCREEN_W; x++) {
    int dx = x - CENTER_X;
    int horizonY = CENTER_Y + (int)(dx * sinR + (pitch * 3.0f) * cosR);
    for (int y = 0; y < SCREEN_H; y++) {
      int ddx = x - CENTER_X, ddy = y - CENTER_Y;
      if ((ddx * ddx + ddy * ddy) > (RADIUS * RADIUS)) continue;
      canvas.drawPixel(x, y, y < horizonY ? 0x02DF : 0x5200);
    }
  }
  // Horizon line
  for (int x = 0; x < SCREEN_W; x++) {
    int dx = x - CENTER_X;
    int hy = CENTER_Y + (int)(dx * sinR + (pitch * 3.0f) * cosR);
    for (int t = -2; t <= 2; t++) {
      int py = hy + t;
      int ddx = x - CENTER_X, ddy = py - CENTER_Y;
      if ((ddx * ddx + ddy * ddy) > (RADIUS * RADIUS)) continue;
      if (py >= 0 && py < SCREEN_H)
        canvas.drawPixel(x, py, TFT_YELLOW);
    }
  }
}

void drawAircraftSymbol() {
  canvas.fillCircle(CENTER_X, CENTER_Y, 5, TFT_GREEN);
  canvas.fillRect(CENTER_X - 55, CENTER_Y - 3, 44, 6, TFT_GREEN);
  canvas.fillRect(CENTER_X + 11, CENTER_Y - 3, 44, 6, TFT_GREEN);
  canvas.fillRect(CENTER_X - 2, CENTER_Y - 18, 4, 14, TFT_GREEN);
}

void drawBankIndicator(float roll) {
  int bx = CENTER_X + (int)(roll * 1.2f);
  bx = constrain(bx, CENTER_X - 80, CENTER_X + 80);
  canvas.fillTriangle(bx, 12, bx - 7, 26, bx + 7, 26, TFT_WHITE);
  int marks[] = {-60, -30, -20, -10, 0, 10, 20, 30, 60};
  for (int b : marks) {
    int mx = CENTER_X + (int)(b * 1.2f);
    canvas.drawFastVLine(mx, 4, (b % 30 == 0) ? 14 : 8, TFT_WHITE);
  }
}

void drawPitchLadder(float pitch) {
  for (int deg = -30; deg <= 30; deg += 10) {
    if (deg == 0) continue;
    int y = CENTER_Y - (deg * 3) + (int)(pitch * 3);
    if (y < 30 || y > SCREEN_H - 30) continue;
    int lw = (abs(deg) <= 10) ? 30 : 50;
    canvas.drawFastHLine(CENTER_X - lw, y, lw - 5, TFT_WHITE);
    canvas.drawFastHLine(CENTER_X + 5,  y, lw - 5, TFT_WHITE);
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(1);
    canvas.setCursor(CENTER_X - lw - 16, y - 4);
    canvas.print(abs(deg));
  }
}

void drawHUD(float pitch, float roll) {
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(1);
  canvas.setCursor(CENTER_X - 55, SCREEN_H - 25);
  canvas.printf("P: %+.1f", pitch);
  canvas.setCursor(CENTER_X + 10, SCREEN_H - 25);
  canvas.printf("R: %+.1f", roll);
  canvas.drawCircle(CENTER_X, CENTER_Y, RADIUS - 1, TFT_DARKGREY);
}
