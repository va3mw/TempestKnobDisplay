#pragma once
#include <Arduino.h>

// Display units. Weather.h always stays metric; values are converted here, just
// before they are shown. Every reading has its own unit, so any mix is allowed.
// Choices are made on the display's web page and kept in flash.

enum Reading {
  RD_TEMP = 0, RD_FEELS, RD_DEW, RD_WIND, RD_GUST, RD_PRESSURE, RD_TREND,
  RD_RAIN, RD_RAINRATE, RD_STRIKE, RD_COUNT
};

struct UnitDef {
  const char* id;        // saved in flash and used by the web page: don't rename
  const char* label;     // on the round screen (its fonts are ASCII only)
  const char* name;      // on the web page (UTF-8)
  float   mul, add;      // shown = metric * mul + add
  uint8_t decShort;      // decimals where space is tight
  uint8_t decLong;       // decimals where there is room
};

struct ReadingDef {
  const char* key;       // saved in flash and used by the web page: don't rename
  const char* name;
  const UnitDef* units;
  int unitCount;
};

void unitsLoad();                                        // call once at start-up
const ReadingDef& readingDef(Reading r);
const UnitDef& unitOf(Reading r);                        // the chosen unit
int  unitFind(Reading r, const char* id);                // index, or -1 if unknown
void unitSet(Reading r, int index);                      // change and save

// Number only, converted to the chosen unit. detail = use decLong.
void fmtValue(char* buf, size_t n, Reading r, float metric, bool detail);
// Number, space, unit label.
void fmtWithUnit(char* buf, size_t n, Reading r, float metric, bool detail);
