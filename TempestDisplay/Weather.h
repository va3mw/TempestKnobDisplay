#pragma once
#include <Arduino.h>

// Latest Tempest readings plus values derived from them.
// All units metric: C, km/h, hPa, mm, km.
struct Weather {
  // From obs_st (once a minute)
  bool     haveObs = false;
  uint32_t obsEpoch = 0;       // station time of last obs_st
  uint32_t obsMillis = 0;      // millis() when it arrived
  float tempC = 0, rh = 0;
  float stationHpa = 0, seaLevelHpa = 0;
  float windAvgKmh = 0, windGustKmh = 0, windLullKmh = 0;
  int   windDirObs = 0;
  float lux = 0, uv = 0, solarWm2 = 0;
  float rainLastMinMm = 0;
  float battV = 0;

  // From rapid_wind (every 3 s)
  bool     haveWind = false;
  uint32_t windMillis = 0;
  float windNowKmh = 0;
  int   windDirNow = 0;

  // Derived
  float feelsC = 0, dewC = 0;
  float rainTodayMm = 0;
  int   rainDay = -1;            // day-of-year the total belongs to
  float pressTrend3h = NAN;      // hPa change over ~3 h (NAN until enough history)

  // Lightning
  uint32_t lastStrikeEpoch = 0;
  float    lastStrikeKm = 0;
  int      strikes3h = 0;

  // Hub
  int hubRssi = 0;
};

extern Weather wx;

// Feed one UDP packet (JSON text). Returns true if something on screen changed.
bool weatherHandlePacket(const char* json, size_t len);

// Call about once a second: expires old lightning strikes etc.
void weatherTick();

const char* compassPoint(int deg);
