/*
  Portable ESP32 Network Radar + Home WiFi
  -----------------------------------------
  Board : ESP32 DevKit (ESP32-WROOM-32)
  OLED  : 0.96" I2C (SSD1306 128x64) -> SDA = GPIO21, SCL = GPIO22
  Power : 18650 + TP4056 -> VIN

  Library needed (Arduino Library Manager):
    - U8g2 by olikraus
*/

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <U8g2lib.h>
#include <math.h>

// ---------- Home WiFi (2.4 GHz only) ----------
const char* HOME_WIFI_SSID     = "YOUR_HOME_WIFI_SSID";
const char* HOME_WIFI_PASSWORD = "YOUR_HOME_WIFI_PASSWORD";
bool homeWiFiPrintedIP = false;
unsigned long lastWiFiRetry = 0;
const unsigned long WIFI_RETRY_INTERVAL = 10000; // 10 seconds

// ---------- Display ----------
#define SDA_PIN 21
#define SCL_PIN 22

// SSD1306 128x64 hardware I2C constructor
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ---------- Radar geometry ----------
const int CX = 32;   // radar center X
const int CY = 32;   // radar center Y
const int R  = 30;   // radar radius

// ---------- Networks ----------
const int MAX_NET = 20;

struct Blip {
  float angle;       // radians
  float dist;        // pixels from center
  int   rssi;
  char  ssid[22];
};

Blip blips[MAX_NET];
int  netCount = 0;
int  strongestIdx = -1;

// ---------- State ----------
float sweepAngle = 0.0f;
const float SWEEP_STEP = 0.07f;
bool  scanRunning = false;
unsigned long lastFrame = 0;

// ---------- Helpers ----------
float rssiToDist(int rssi) {
  // -30 dBm (very strong) -> close to center, -95 dBm (weak) -> edge
  int r = constrain(rssi, -95, -30);
  float t = (float)(-30 - r) / 65.0f;      // 0..1
  return 5.0f + t * (R - 8);
}

void startScan() {
  WiFi.scanNetworks(true /*async*/, true /*show hidden*/);
  scanRunning = true;
}

void maintainHomeWiFi() {
  if (strcmp(HOME_WIFI_SSID, "YOUR_HOME_WIFI_SSID") == 0 || strlen(HOME_WIFI_SSID) == 0) {
    return; // لم يتم إدخال اسم الشبكة المنزلية بعد
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (!homeWiFiPrintedIP) {
      Serial.print("Home WiFi connected! IP: ");
      Serial.println(WiFi.localIP());
      homeWiFiPrintedIP = true;
    }
    return;
  }

  homeWiFiPrintedIP = false;

  if (millis() - lastWiFiRetry >= WIFI_RETRY_INTERVAL || lastWiFiRetry == 0) {
    lastWiFiRetry = millis();
    Serial.printf("Connecting to Home WiFi (%s)...\n", HOME_WIFI_SSID);
    WiFi.begin(HOME_WIFI_SSID, HOME_WIFI_PASSWORD);
  }
}

void collectResults(int n) {
  netCount = min(n, MAX_NET);
  strongestIdx = -1;
  int best = -200;

  for (int i = 0; i < netCount; i++) {
    uint8_t *b = WiFi.BSSID(i);
    uint16_t h = b ? ((b[4] << 8) | b[5]) : (uint16_t)(i * 977);
    blips[i].angle = (h % 360) * DEG_TO_RAD;
    blips[i].rssi  = WiFi.RSSI(i);
    blips[i].dist  = rssiToDist(blips[i].rssi);

    String s = WiFi.SSID(i);
    if (s.length() == 0) s = "(hidden)";
    s.toCharArray(blips[i].ssid, sizeof(blips[i].ssid));

    if (blips[i].rssi > best) {
      best = blips[i].rssi;
      strongestIdx = i;
    }
  }
  WiFi.scanDelete();
}

// ---------- Drawing ----------
void drawRadarGrid() {
  u8g2.drawCircle(CX, CY, R);
  u8g2.drawCircle(CX, CY, (R * 2) / 3);
  u8g2.drawCircle(CX, CY, R / 3);
  u8g2.drawHLine(CX - R, CY, 2 * R + 1);
  u8g2.drawVLine(CX, CY - R, 2 * R + 1);
}

void drawSweep() {
  // main line + short trail
  for (int k = 0; k < 4; k++) {
    float a = sweepAngle - k * 0.08f;
    int x = CX + (int)(cosf(a) * R);
    int y = CY + (int)(sinf(a) * R);
    u8g2.drawLine(CX, CY, x, y);
  }
}

void drawBlips() {
  for (int i = 0; i < netCount; i++) {
    int x = CX + (int)(cosf(blips[i].angle) * blips[i].dist);
    int y = CY + (int)(sinf(blips[i].angle) * blips[i].dist);

    float diff = fmodf(sweepAngle - blips[i].angle + TWO_PI * 2, TWO_PI);
    if (diff < 0.9f) {
      u8g2.drawDisc(x, y, 2);           // just swept -> bright ping
    } else {
      u8g2.drawPixel(x, y);             // idle
    }
  }
}

void drawInfoPanel() {
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(68, 8, "NETWORKS");

  // Home WiFi connected indicator ("W")
  if (WiFi.status() == WL_CONNECTED) {
    u8g2.drawStr(114, 8, "W");
  }

  u8g2.setFont(u8g2_font_logisoso16_tn);
  char buf[8];
  snprintf(buf, sizeof(buf), "%d", netCount);
  u8g2.drawStr(68, 30, buf);

  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(68, 42, "STRONGEST");

  if (strongestIdx >= 0) {
    char name[12];
    strncpy(name, blips[strongestIdx].ssid, 10);
    name[10] = '\0';
    u8g2.drawStr(68, 51, name);

    char rs[16];
    snprintf(rs, sizeof(rs), "%d dBm", blips[strongestIdx].rssi);
    u8g2.drawStr(68, 61, rs);
  } else {
    u8g2.drawStr(68, 51, "--");
  }

  // scanning indicator (blinking dot top right)
  if (scanRunning && ((millis() / 300) % 2 == 0)) {
    u8g2.drawDisc(124, 4, 2);
  }
}

void showSplash() {
  u8g2.clearBuffer();
  drawRadarGrid();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(70, 28, "Network");
  u8g2.drawStr(70, 40, "Radar");
  u8g2.sendBuffer();
  delay(1500);
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
  u8g2.setContrast(180);
  showSplash();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  maintainHomeWiFi();
  startScan();
}

void loop() {
  maintainHomeWiFi();

  // Check async scan
  if (scanRunning) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      collectResults(n);
      Serial.printf("Found %d networks\n", n);
      scanRunning = false;
      startScan();                       // keep scanning continuously
    } else if (n == WIFI_SCAN_FAILED) {
      scanRunning = false;
      startScan();
    }
  }

  // Frame limiter (~30 FPS)
  if (millis() - lastFrame < 33) return;
  lastFrame = millis();

  sweepAngle += SWEEP_STEP;
  if (sweepAngle >= TWO_PI) sweepAngle -= TWO_PI;

  u8g2.clearBuffer();
  drawRadarGrid();
  drawSweep();
  drawBlips();
  drawInfoPanel();
  u8g2.sendBuffer();
}