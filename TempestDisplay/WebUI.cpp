#include "WebUI.h"
#include "Units.h"
#include "Weather.h"
#include "WebPage.h"
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WebServer.h>

static WebServer server(80);
static bool started = false;
static bool changed = false;

// Current metric value of a reading. Returns false if there isn't one yet.
static bool currentValue(Reading r, float& v) {
  switch (r) {
    case RD_TEMP:     v = wx.tempC;                 return wx.haveObs;
    case RD_FEELS:    v = wx.feelsC;                return wx.haveObs;
    case RD_DEW:      v = wx.dewC;                  return wx.haveObs && !isnan(v);
    case RD_WIND:     v = wx.windNowKmh;            return wx.haveObs || wx.haveWind;
    case RD_GUST:     v = wx.windGustKmh;           return wx.haveObs;
    case RD_PRESSURE: v = wx.seaLevelHpa;           return wx.haveObs;
    case RD_TREND:    v = wx.pressTrend3h;          return !isnan(v);
    case RD_RAIN:     v = wx.rainTodayMm;           return wx.haveObs;
    case RD_RAINRATE: v = wx.rainLastMinMm * 60.0f; return wx.haveObs;
    case RD_STRIKE:   v = wx.lastStrikeKm;          return wx.lastStrikeEpoch != 0;
    default:          return false;
  }
}

static void sendUnits() {
  JsonDocument doc;
  JsonArray list = doc["readings"].to<JsonArray>();
  for (int i = 0; i < RD_COUNT; i++) {
    Reading r = (Reading)i;
    const ReadingDef& d = readingDef(r);
    JsonObject o = list.add<JsonObject>();
    o["key"]  = d.key;
    o["name"] = d.name;
    o["unit"] = unitOf(r).id;
    float v;
    if (currentValue(r, v)) {
      char buf[32];
      fmtValue(buf, sizeof(buf), r, v, true);
      o["now"] = buf;                    // char array: ArduinoJson copies it
    }
    JsonArray us = o["units"].to<JsonArray>();
    for (int u = 0; u < d.unitCount; u++) {
      JsonObject uo = us.add<JsonObject>();
      uo["id"]   = d.units[u].id;
      uo["name"] = d.units[u].name;
    }
  }
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

// Form fields are reading=unit, e.g. temp=F&wind=kmh. Fields left out keep
// their unit. If any unit is unknown, nothing is changed.
static void handleSave() {
  int pick[RD_COUNT];
  for (int i = 0; i < RD_COUNT; i++) {
    const char* key = readingDef((Reading)i).key;
    pick[i] = -1;
    if (!server.hasArg(key)) continue;
    pick[i] = unitFind((Reading)i, server.arg(key).c_str());
    if (pick[i] < 0) {
      server.send(400, "text/plain", String("Unknown unit for ") + key);
      return;
    }
  }
  for (int i = 0; i < RD_COUNT; i++)
    if (pick[i] >= 0) unitSet((Reading)i, pick[i]);
  changed = true;
  sendUnits();
}

void webStart() {
  if (!started) {
    server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
    server.on("/api/units", HTTP_GET, sendUnits);
    server.on("/api/units", HTTP_POST, handleSave);
    server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
    server.begin();
    started = true;
  }
  MDNS.end();
  if (MDNS.begin(WEB_HOSTNAME)) MDNS.addService("http", "tcp", 80);
}

bool webHandle() {
  if (!started) return false;
  server.handleClient();
  bool c = changed;
  changed = false;
  return c;
}
