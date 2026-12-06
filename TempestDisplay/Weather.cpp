#include "Weather.h"
#include "config.h"
#include <ArduinoJson.h>
#include <sys/time.h>
#include <time.h>
#include <math.h>

Weather wx;

// ---- history buffers ----
static const int PRESS_SLOTS = 24;           // one sample per 10 min = 4 h
static uint32_t pressEpoch[PRESS_SLOTS];
static float    pressVal[PRESS_SLOTS];
static int      pressHead = 0, pressCount = 0;

static const int STRIKE_SLOTS = 128;
static uint32_t strikeEpoch[STRIKE_SLOTS];
static int      strikeHead = 0, strikeCount = 0;

static inline float kmh(float mps) { return mps * 3.6f; }

const char* compassPoint(int deg) {
  static const char* d[] = {"N","NNE","NE","ENE","E","ESE","SE","SSE",
                            "S","SSW","SW","WSW","W","WNW","NW","NNW"};
  deg = ((deg % 360) + 360) % 360;
  return d[(deg * 16 + 180) / 360 % 16];
}

static uint32_t nowEpoch() { return (uint32_t)time(nullptr); }

// Keep the ESP32 clock in step with the station (no NTP needed).
static void syncClock(uint32_t epoch) {
  if (epoch < 1600000000UL) return;
  int32_t diff = (int32_t)(epoch - nowEpoch());
  if (diff > 2 || diff < -2) {
    struct timeval tv = { (time_t)epoch, 0 };
    settimeofday(&tv, nullptr);
  }
}

static float feelsLike(float t, float rh, float windKmh) {
  if (t <= 10.0f && windKmh > 4.8f) {                       // wind chill
    float v = powf(windKmh, 0.16f);
    return 13.12f + 0.6215f * t - 11.37f * v + 0.3965f * t * v;
  }
  if (t >= 26.7f && rh >= 40.0f) {                          // heat index
    float f = t * 9.0f / 5.0f + 32.0f;
    float hi = -42.379f + 2.04901523f * f + 10.14333127f * rh
             - 0.22475541f * f * rh - 0.00683783f * f * f
             - 0.05481717f * rh * rh + 0.00122874f * f * f * rh
             + 0.00085282f * f * rh * rh - 0.00000199f * f * f * rh * rh;
    return (hi - 32.0f) * 5.0f / 9.0f;
  }
  return t;
}

static float dewPoint(float t, float rh) {
  if (rh <= 0) return NAN;
  const float a = 17.62f, b = 243.12f;
  float g = logf(rh / 100.0f) + a * t / (b + t);
  return b * g / (a - g);
}

static float seaLevel(float p, float t, float h) {
  if (h <= 0) return p;
  return p * powf(1.0f - 0.0065f * h / (t + 0.0065f * h + 273.15f), -5.257f);
}

static void recordPressure(uint32_t epoch, float hpa) {
  if (pressCount > 0) {
    int last = (pressHead + PRESS_SLOTS - 1) % PRESS_SLOTS;
    if (epoch - pressEpoch[last] < 600) return;              // 10-min spacing
  }
  pressEpoch[pressHead] = epoch;
  pressVal[pressHead] = hpa;
  pressHead = (pressHead + 1) % PRESS_SLOTS;
  if (pressCount < PRESS_SLOTS) pressCount++;

  // Trend: compare with the sample nearest to 3 h ago (needs >= 2h50 of history).
  wx.pressTrend3h = NAN;
  int bestIdx = -1; int32_t bestErr = INT32_MAX;
  for (int i = 0; i < pressCount; i++) {
    int32_t age = (int32_t)(epoch - pressEpoch[i]);
    if (age < 170 * 60) continue;
    int32_t err = abs(age - 180 * 60);
    if (err < bestErr) { bestErr = err; bestIdx = i; }
  }
  if (bestIdx >= 0) wx.pressTrend3h = hpa - pressVal[bestIdx];
}

static void addRain(uint32_t epoch, float mm) {
  time_t t = epoch;
  struct tm lt;
  localtime_r(&t, &lt);
  if (lt.tm_yday != wx.rainDay) { wx.rainDay = lt.tm_yday; wx.rainTodayMm = 0; }
  wx.rainTodayMm += mm;
}

static void countStrikes() {
  uint32_t now = nowEpoch();
  int n = 0;
  for (int i = 0; i < strikeCount; i++)
    if (now - strikeEpoch[i] <= 3 * 3600) n++;
  wx.strikes3h = n;
}

void weatherTick() { countStrikes(); }

bool weatherHandlePacket(const char* json, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, json, len)) return false;
  const char* type = doc["type"] | "";

  if (strcmp(type, "obs_st") == 0) {
    JsonArray o = doc["obs"][0];
    uint32_t epoch = o[0] | 0;
    syncClock(epoch);
    wx.obsEpoch      = epoch;
    wx.obsMillis     = millis();
    wx.windLullKmh   = kmh(o[1] | 0.0f);
    wx.windAvgKmh    = kmh(o[2] | 0.0f);
    wx.windGustKmh   = kmh(o[3] | 0.0f);
    wx.windDirObs    = o[4] | 0;
    wx.stationHpa    = o[6] | 0.0f;
    wx.tempC         = o[7] | 0.0f;
    wx.rh            = o[8] | 0.0f;
    wx.lux           = o[9] | 0.0f;
    wx.uv            = o[10] | 0.0f;
    wx.solarWm2      = o[11] | 0.0f;
    wx.rainLastMinMm = o[12] | 0.0f;
    wx.battV         = o[16] | 0.0f;

    wx.seaLevelHpa = seaLevel(wx.stationHpa, wx.tempC, STATION_ELEVATION_M);
    wx.feelsC = feelsLike(wx.tempC, wx.rh, wx.windAvgKmh);
    wx.dewC   = dewPoint(wx.tempC, wx.rh);
    addRain(epoch, wx.rainLastMinMm);
    recordPressure(epoch, wx.seaLevelHpa);
    if (!wx.haveWind) { wx.windNowKmh = wx.windAvgKmh; wx.windDirNow = wx.windDirObs; }
    wx.haveObs = true;
    return true;
  }
  if (strcmp(type, "rapid_wind") == 0) {
    JsonArray ob = doc["ob"];
    syncClock(ob[0] | 0);
    wx.windNowKmh = kmh(ob[1] | 0.0f);
    if (wx.windNowKmh > 0.05f) wx.windDirNow = ob[2] | 0;   // keep last direction when calm
    wx.windMillis = millis();
    wx.haveWind = true;
    return true;
  }
  if (strcmp(type, "evt_strike") == 0) {
    JsonArray e = doc["evt"];
    uint32_t epoch = e[0] | 0;
    wx.lastStrikeEpoch = epoch ? epoch : nowEpoch();
    wx.lastStrikeKm = e[1] | 0.0f;
    strikeEpoch[strikeHead] = wx.lastStrikeEpoch;
    strikeHead = (strikeHead + 1) % STRIKE_SLOTS;
    if (strikeCount < STRIKE_SLOTS) strikeCount++;
    countStrikes();
    return true;
  }
  if (strcmp(type, "hub_status") == 0) {
    wx.hubRssi = doc["rssi"] | 0;
    return false;
  }
  return false;
}
