#include "Units.h"
#include <Preferences.h>
#include <math.h>

// The first unit in each table is the default.
static const UnitDef TEMP_UNITS[] = {
  {"C",    "C",    "°C",   1.0f,       0.0f,  0, 1},
  {"F",    "F",    "°F",   1.8f,       32.0f, 0, 1},
};
static const UnitDef WIND_UNITS[] = {
  {"kmh",  "km/h", "km/h", 1.0f,       0.0f,  0, 0},
  {"mph",  "mph",  "mph",  0.621371f,  0.0f,  0, 0},
  {"ms",   "m/s",  "m/s",  0.277778f,  0.0f,  1, 1},
  {"kn",   "kn",   "knots", 0.539957f, 0.0f,  0, 0},
};
static const UnitDef PRESSURE_UNITS[] = {
  {"hPa",  "hPa",  "hPa",  1.0f,       0.0f,  0, 1},
  {"mb",   "mb",   "mb", 1.0f, 0.0f, 0, 1},
  {"inHg", "inHg", "inHg", 0.0295300f, 0.0f, 2, 2},
  {"mmHg", "mmHg", "mmHg", 0.750062f,  0.0f,  0, 1},
  {"kPa",  "kPa",  "kPa",  0.1f,       0.0f,  1, 2},
};
static const UnitDef RAIN_UNITS[] = {
  {"mm",   "mm",   "mm",     1.0f,       0.0f,  1, 1},
  {"in",   "in",   "inches", 0.0393701f, 0.0f,  2, 2},
  {"cm",   "cm",   "cm",     0.1f,       0.0f,  2, 2},
};
static const UnitDef RATE_UNITS[] = {
  {"mm",   "mm/h", "mm/h",        1.0f,       0.0f,  1, 1},
  {"in",   "in/h", "inches/hour", 0.0393701f, 0.0f,  2, 2},
  {"cm",   "cm/h", "cm/h",        0.1f,       0.0f,  2, 2},
};
static const UnitDef DISTANCE_UNITS[] = {
  {"km",   "km",   "km",             1.0f,      0.0f,  0, 0},
  {"mi",   "mi",   "miles",          0.621371f, 0.0f,  0, 0},
  {"nmi",  "nmi",  "nautical miles", 0.539957f, 0.0f,  0, 0},
};

#define UNITS(t) t, (int)(sizeof(t) / sizeof(t[0]))
static const ReadingDef READINGS[RD_COUNT] = {   // same order as enum Reading
  {"temp",     "Temperature",        UNITS(TEMP_UNITS)},
  {"feels",    "Feels like",         UNITS(TEMP_UNITS)},
  {"dew",      "Dew point",          UNITS(TEMP_UNITS)},
  {"wind",     "Wind speed",         UNITS(WIND_UNITS)},
  {"gust",     "Wind gust",          UNITS(WIND_UNITS)},
  {"pressure", "Pressure",           UNITS(PRESSURE_UNITS)},
  {"trend",    "Pressure trend",     UNITS(PRESSURE_UNITS)},
  {"rain",     "Rain today",         UNITS(RAIN_UNITS)},
  {"rainrate", "Rain rate",          UNITS(RATE_UNITS)},
  {"strike",   "Lightning distance", UNITS(DISTANCE_UNITS)},
};

static const char* PREFS_NAME = "units";
static int chosen[RD_COUNT];     // index into READINGS[r].units

const ReadingDef& readingDef(Reading r) { return READINGS[r]; }
const UnitDef& unitOf(Reading r) { return READINGS[r].units[chosen[r]]; }

int unitFind(Reading r, const char* id) {
  for (int i = 0; i < READINGS[r].unitCount; i++)
    if (strcmp(READINGS[r].units[i].id, id) == 0) return i;
  return -1;
}

void unitsLoad() {
  Preferences prefs;
  if (!prefs.begin(PREFS_NAME, true)) return;    // nothing saved yet: defaults
  for (int i = 0; i < RD_COUNT; i++) {
    if (!prefs.isKey(READINGS[i].key)) continue;
    int u = unitFind((Reading)i, prefs.getString(READINGS[i].key).c_str());
    if (u >= 0) chosen[i] = u;
  }
  prefs.end();
}

void unitSet(Reading r, int index) {
  if (index < 0 || index >= READINGS[r].unitCount || index == chosen[r]) return;
  chosen[r] = index;
  Preferences prefs;
  if (!prefs.begin(PREFS_NAME, false)) return;
  prefs.putString(READINGS[r].key, READINGS[r].units[index].id);
  prefs.end();
}

void fmtValue(char* buf, size_t n, Reading r, float metric, bool detail) {
  const UnitDef& u = unitOf(r);
  int dec = detail ? u.decLong : u.decShort;
  float v = metric * u.mul + u.add;
  if (fabsf(v) < 0.5f * powf(10.0f, -dec)) v = 0.0f;     // never show "-0"
  snprintf(buf, n, r == RD_TREND ? "%+.*f" : "%.*f", dec, v);
}

void fmtWithUnit(char* buf, size_t n, Reading r, float metric, bool detail) {
  char num[16];
  fmtValue(num, sizeof(num), r, metric, detail);
  snprintf(buf, n, "%s %s", num, unitOf(r).label);
}
