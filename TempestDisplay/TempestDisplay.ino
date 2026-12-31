// Tempest weather display for the Waveshare ESP32-S3-Knob-Touch-LCD-1.8
//
// Listens for the Tempest hub's local UDP broadcasts (port 50222) and shows
// them on the round 360x360 screen. Turn the knob to change screens:
//   1. wind compass, temperature, humidity, pressure, rain today
//   2. rain, lightning, UV and sunlight
//   3. pressure trend and station health
//
// Units are chosen per reading on the web page: http://tempestknob.local
//
// Settings: config.h    Wi-Fi name and password: secrets.h
//
// Display driver (Display_ST77916.*, Canvas16.h, esp_lcd_st77916.*) comes from
// MeteoPlaneRadar for this board (MIT, see LICENSE-MeteoPlaneRadar.txt) and
// Espressif's esp_lcd_st77916 component (Apache-2.0).
// Fonts: GNU FreeFont (FreeSans), as converted by Adafruit GFX.

#include <WiFi.h>
#include <WiFiUdp.h>
#include <time.h>
#include "config.h"
#include "secrets.h"
#include "Weather.h"
#include "UI.h"
#include "Units.h"
#include "WebUI.h"

// Rotary encoder (no push button on this board)
#define PIN_ENC_A 8
#define PIN_ENC_B 7

static WiFiUDP udp;
static char packet[1500];

static volatile int32_t encCount = 0;
static volatile uint32_t encLastUs = 0;

static int screen = SCREEN_MAIN;
static bool dirty = true;
static uint32_t lastDraw = 0, lastTick = 0, lastWifiTry = 0;
static bool wasConnected = false;

void IRAM_ATTR onEncoder() {
  uint32_t now = micros();
  if (now - encLastUs < 2000) return;          // debounce
  encLastUs = now;
  encCount += (digitalRead(PIN_ENC_B) == HIGH) ? 1 : -1;
}

static void startWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);          // power-save drops broadcast packets
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiTry = millis();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nTempest display starting");

  setenv("TZ", TIME_ZONE, 1);
  tzset();
  unitsLoad();

  if (!uiInit()) {
    Serial.println("Display init failed (PSRAM enabled? Tools > PSRAM > OPI PSRAM)");
    while (true) delay(1000);
  }
  uiSplash("Connecting to Wi-Fi", WIFI_SSID);

  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncoder, RISING);

  startWifi();
}

void loop() {
  uint32_t now = millis();

  // ---- Wi-Fi state ----
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    Serial.printf("Wi-Fi connected, IP %s\n", WiFi.localIP().toString().c_str());
    udp.stop();
    udp.begin(TEMPEST_PORT);
    webStart();
    dirty = true;
  } else if (!connected && wasConnected) {
    Serial.println("Wi-Fi lost");
    dirty = true;
  }
  if (!connected && now - lastWifiTry > 30000) {   // nudge if auto-reconnect stalls
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    lastWifiTry = now;
  }
  wasConnected = connected;

  // ---- Tempest packets ----
  if (connected) {
    int len;
    while ((len = udp.parsePacket()) > 0) {
      int n = udp.read(packet, sizeof(packet) - 1);
      if (n <= 0) break;
      packet[n] = 0;
      if (weatherHandlePacket(packet, n)) dirty = true;
    }
  }

  // ---- Settings web page ----
  if (connected && webHandle()) {
    dirty = true;
    lastDraw = 0;                 // show the new units immediately
  }

  // ---- Knob ----
  noInterrupts();
  int32_t steps = encCount;
  encCount = 0;
  interrupts();
  if (steps != 0) {
    if (KNOB_REVERSED) steps = -steps;
    screen = (screen + (steps > 0 ? 1 : SCREEN_COUNT - 1)) % SCREEN_COUNT;
    dirty = true;
    lastDraw = 0;                 // respond immediately
  }

  // ---- Once a second: ages, stale checks ----
  if (now - lastTick >= 1000) {
    lastTick = now;
    weatherTick();
    dirty = true;
  }

  // ---- Redraw (at most ~6 times a second) ----
  if (dirty && (now - lastDraw >= 150 || lastDraw == 0)) {
    if (!connected && !wx.haveObs && !wx.haveWind) {
      uiSplash("Connecting to Wi-Fi", WIFI_SSID);
    } else {
      UiStatus st{connected, connected ? WiFi.localIP().toString() : String()};
      uiDraw(screen, st);
    }
    dirty = false;
    lastDraw = now;
  }

  delay(5);
}
