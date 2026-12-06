// Tempest UDP test for Waveshare ESP32-S3-Knob-Touch-LCD-1.8
// Prints Tempest hub broadcasts to the Serial Monitor (115200 baud).
// Units: Celsius, km/h, hPa, mm.

#include <WiFi.h>
#include <WiFiUdp.h>
#include <ArduinoJson.h>
#include "secrets.h"

const uint16_t TEMPEST_PORT = 50222;

WiFiUDP udp;
char buf[1024];

static float mps_to_kmh(float v) { return v * 3.6f; }

static const char* compass(int deg) {
  static const char* d[] = {"N","NNE","NE","ENE","E","ESE","SE","SSE",
                            "S","SSW","SW","WSW","W","WNW","NW","NNW"};
  return d[((deg % 360) * 16 + 180) / 360 % 16];
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\nTempest UDP test");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // power-save drops broadcast packets
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.printf("\nConnected, IP %s\n", WiFi.localIP().toString().c_str());

  udp.begin(TEMPEST_PORT);
  Serial.printf("Listening on UDP %u...\n", TEMPEST_PORT);
}

void loop() {
  int len = udp.parsePacket();
  if (len <= 0) { delay(5); return; }
  len = udp.read(buf, sizeof(buf) - 1);
  buf[len] = 0;

  JsonDocument doc;
  if (deserializeJson(doc, buf)) return;
  const char* type = doc["type"] | "";

  if (strcmp(type, "obs_st") == 0) {
    JsonArray o = doc["obs"][0];
    float windAvg = mps_to_kmh(o[2] | 0.0f);
    float gust    = mps_to_kmh(o[3] | 0.0f);
    int   dir     = o[4] | 0;
    float press   = o[6] | 0.0f;   // station pressure, hPa (= mb)
    float tempC   = o[7] | 0.0f;
    float rh      = o[8] | 0.0f;
    float uv      = o[10] | 0.0f;
    float rainMin = o[12] | 0.0f;  // mm in the last minute
    float strikeKm= o[14] | 0.0f;
    int   strikes = o[15] | 0;
    float battV   = o[16] | 0.0f;
    Serial.printf("OBS  %.1f C  RH %.0f%%  %.1f hPa  wind %s %.1f km/h gust %.1f  UV %.1f  rain %.2f mm  strikes %d (%.0f km)  batt %.2f V\n",
                  tempC, rh, press, compass(dir), windAvg, gust, uv, rainMin, strikes, strikeKm, battV);
  }
  else if (strcmp(type, "rapid_wind") == 0) {
    JsonArray ob = doc["ob"];
    int dir = ob[2] | 0;
    Serial.printf("WIND %s (%d deg) %.1f km/h\n", compass(dir), dir, mps_to_kmh(ob[1] | 0.0f));
  }
  else if (strcmp(type, "evt_strike") == 0) {
    Serial.printf("LIGHTNING  %d km away\n", (int)(doc["evt"][1] | 0));
  }
  else if (strcmp(type, "evt_precip") == 0) {
    Serial.println("RAIN STARTED");
  }
}
