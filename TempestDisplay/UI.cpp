#include "UI.h"
#include "config.h"
#include "Weather.h"
#include "Units.h"
#include <Arduino_GFX_Library.h>
#include "Display_ST77916.h"
#include "Canvas16.h"
#include "FreeSans9pt7b.h"
#include "FreeSans12pt7b.h"
#include "FreeSansBold12pt7b.h"
#include "FreeSansBold18pt7b.h"
#include "FreeSansBold24pt7b.h"
#include <math.h>
#include <time.h>

// ---- colours (RGB565) ----
static constexpr uint16_t c565(uint32_t rgb) {
  return (uint16_t)(((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x001F));
}
static const uint16_t BLACK      = 0x0000;
static const uint16_t TEXT       = c565(0xF1EFE8);
static const uint16_t MUTED      = c565(0x888780);
static const uint16_t DIM        = c565(0x444441);
static const uint16_t TICK_MID   = c565(0x5F5E5A);
static const uint16_t LABEL      = c565(0xB4B2A9);
static const uint16_t NORTH      = c565(0xF0997B);
static const uint16_t WIND       = c565(0x5DCAA5);
static const uint16_t WIND_TEXT  = c565(0x9FE1CB);
static const uint16_t WIND_DIM   = c565(0x1D9E75);
static const uint16_t HUMID      = c565(0x85B7EB);
static const uint16_t PRESS      = c565(0xFAC775);
static const uint16_t RAIN       = c565(0x85B7EB);
static const uint16_t BOLT       = c565(0xFAC775);
static const uint16_t WARN       = c565(0xF09595);

static const int CX = LCD_WIDTH / 2, CY = LCD_HEIGHT / 2;
static Canvas16* gfx = nullptr;

// ---- text helpers ----
static int textWidth(const char* s, const GFXfont* f, int size = 1) {
  int16_t x1, y1; uint16_t w, h;
  gfx->setFont(f);
  gfx->setTextSize(size);
  gfx->getTextBounds(s, 0, 100, &x1, &y1, &w, &h);
  return w + x1;   // include left bearing so centring is visual
}

static void text(const char* s, int x, int baseline, const GFXfont* f, uint16_t col, int size = 1) {
  gfx->setFont(f);
  gfx->setTextSize(size);
  gfx->setTextColor(col);
  gfx->setCursor(x, baseline);
  gfx->print(s);
}

static void textC(const char* s, int cx, int baseline, const GFXfont* f, uint16_t col, int size = 1) {
  text(s, cx - textWidth(s, f, size) / 2, baseline, f, col, size);
}

static void ring(int x, int y, int r, int thick, uint16_t col) {
  for (int i = 0; i < thick; i++) gfx->drawCircle(x, y, r - i, col);
}

// Number followed by a degree ring with the unit letter (C or F) under it,
// centred on cx. capH = font cap height.
static void drawTemp(const char* buf, int cx, int baseline, const GFXfont* f, int size, int capH, uint16_t col) {
  const char* unit = unitOf(RD_TEMP).label;
  int r = max(3, capH / 9), gap = r + 2;
  int w = textWidth(buf, f, size) + gap + max(2 * r, textWidth(unit, &FreeSansBold12pt7b));
  int x = cx - w / 2;
  text(buf, x, baseline, f, col, size);
  int ux = x + textWidth(buf, f, size) + gap;
  ring(ux + r, baseline - capH + r, r, max(2, r / 2), col);
  text(unit, ux, baseline, &FreeSansBold12pt7b, MUTED);
}

static void hline(int y, int halfW, uint16_t col) {
  gfx->drawFastHLine(CX - halfW, y, halfW * 2, col);
}

static void polar(float deg, float r, int& x, int& y) {
  float a = deg * (float)M_PI / 180.0f;
  x = CX + (int)lroundf(r * sinf(a));
  y = CY - (int)lroundf(r * cosf(a));
}

static void dots(int active) {
  for (int i = 0; i < SCREEN_COUNT; i++) {
    int x = CX + (i - 1) * 16, y = LCD_HEIGHT - 30;
    if (i == active) gfx->fillCircle(x, y, 4, TEXT);
    else gfx->drawCircle(x, y, 4, MUTED);
  }
}

static bool obsFresh() {
  return wx.haveObs && (millis() - wx.obsMillis) < STALE_AFTER_S * 1000UL;
}

static void fmtAge(char* buf, size_t n, uint32_t secs) {
  if (secs < 90) snprintf(buf, n, "%lu s ago", (unsigned long)secs);
  else if (secs < 90 * 60) snprintf(buf, n, "%lu min ago", (unsigned long)(secs / 60));
  else snprintf(buf, n, "%lu h ago", (unsigned long)(secs / 3600));
}

// ---- screen 1: compass, wind, temperature ----
static void drawMain(const UiStatus& st) {
  // Bezel ticks
  for (int d = 0; d < 360; d += 5) {
    int r1; uint16_t col;
    if (d % 90 == 0)      { r1 = 150; col = MUTED; }
    else if (d % 30 == 0) { r1 = 157; col = TICK_MID; }
    else                  { r1 = 163; col = DIM; }
    int x1, y1, x2, y2;
    polar(d, r1, x1, y1);
    polar(d, 173, x2, y2);
    gfx->drawLine(x1, y1, x2, y2, col);
    if (d % 90 == 0) { polar(d + 0.5f, r1, x1, y1); polar(d + 0.5f, 173, x2, y2); gfx->drawLine(x1, y1, x2, y2, col); }
  }
  const char* card[] = {"N", "E", "S", "W"};
  for (int i = 0; i < 4; i++) {
    int x, y;
    polar(i * 90, 134, x, y);
    textC(card[i], x, y + 8, &FreeSansBold12pt7b, i == 0 ? NORTH : LABEL);
  }

  // Wind marker on the bezel, pointing inward from where the wind comes from
  if (wx.haveWind || wx.haveObs) {
    float d = wx.windDirNow;
    int tx, ty, lx, ly, rx, ry;
    polar(d, 146, tx, ty);
    polar(d - 5.0f, 175, lx, ly);
    polar(d + 5.0f, 175, rx, ry);
    gfx->fillTriangle(tx, ty, lx, ly, rx, ry, WIND);
  }

  char buf[48], val[24], val2[24];
  // Wind text
  if (!st.wifiOk) {
    textC("No Wi-Fi", CX, 98, &FreeSansBold12pt7b, WARN);
  } else if (!wx.haveWind && !wx.haveObs) {
    textC("Waiting for", CX, 98, &FreeSans9pt7b, MUTED);
    textC("Tempest hub", CX, 120, &FreeSans9pt7b, MUTED);
  } else {
    if (wx.windNowKmh < 1.0f) snprintf(buf, sizeof(buf), "Calm");
    else {
      fmtWithUnit(val, sizeof(val), RD_WIND, wx.windNowKmh, false);
      snprintf(buf, sizeof(buf), "%s %s", compassPoint(wx.windDirNow), val);
    }
    textC(buf, CX, 98, &FreeSansBold12pt7b, WIND_TEXT);
    if (wx.haveObs) {
      fmtWithUnit(val, sizeof(val), RD_GUST, wx.windGustKmh, false);
      snprintf(buf, sizeof(buf), "gust %s", val);
      textC(buf, CX, 121, &FreeSans9pt7b, WIND_DIM);
    }
  }

  // Temperature (big)
  if (wx.haveObs) {
    char t[16]; fmtValue(t, sizeof(t), RD_TEMP, wx.tempC, true);
    int size = (textWidth(t, &FreeSansBold24pt7b, 2) <= 200) ? 2 : 1;
    drawTemp(t, CX, size == 2 ? 200 : 188, &FreeSansBold24pt7b, size, 34 * size, obsFresh() ? TEXT : MUTED);
    fmtWithUnit(val, sizeof(val), RD_FEELS, wx.feelsC, false);
    fmtWithUnit(val2, sizeof(val2), RD_DEW, wx.dewC, false);
    snprintf(buf, sizeof(buf), "feels %s   dew %s", val, val2);
    textC(obsFresh() ? buf : "reading is old", CX, 226, &FreeSans9pt7b, obsFresh() ? MUTED : WARN);
  } else {
    textC("--", CX, 196, &FreeSansBold24pt7b, MUTED, 2);
  }

  hline(240, 85, DIM);

  // Humidity | pressure | rain today
  const int y1 = 268, y2 = 287;
  if (wx.haveObs) {
    snprintf(buf, sizeof(buf), "%.0f%%", wx.rh);
    textC(buf, CX - 72, y1, &FreeSansBold12pt7b, HUMID);
    fmtValue(buf, sizeof(buf), RD_PRESSURE, wx.seaLevelHpa, false);
    textC(buf, CX, y1, &FreeSansBold12pt7b, PRESS);
    fmtValue(buf, sizeof(buf), RD_RAIN, wx.rainTodayMm, false);
    textC(buf, CX + 72, y1, &FreeSansBold12pt7b, RAIN);
  }
  textC("humid", CX - 72, y2, &FreeSans9pt7b, MUTED);
  textC(unitOf(RD_PRESSURE).label, CX, y2, &FreeSans9pt7b, MUTED);
  snprintf(buf, sizeof(buf), "rain %s", unitOf(RD_RAIN).label);
  textC(buf, CX + 72, y2, &FreeSans9pt7b, MUTED);
  // pressure trend arrow, beside the value
  if (!isnan(wx.pressTrend3h) && fabsf(wx.pressTrend3h) >= 0.5f) {
    fmtValue(buf, sizeof(buf), RD_PRESSURE, wx.seaLevelHpa, false);
    int ax = CX + textWidth(buf, &FreeSansBold12pt7b) / 2 + 7, ay = y1 - 8;
    if (wx.pressTrend3h > 0) gfx->fillTriangle(ax, ay - 5, ax - 5, ay + 4, ax + 5, ay + 4, PRESS);
    else                     gfx->fillTriangle(ax, ay + 4, ax - 5, ay - 5, ax + 5, ay - 5, PRESS);
  }
}

// ---- screen 2: rain, lightning, sun ----
static void drawRain(const UiStatus& st) {
  ring(CX, CY, 173, 1, DIM);
  textC("rain and lightning", CX, 66, &FreeSans9pt7b, MUTED);
  char buf[48], val[24];

  textC("rain today", CX, 98, &FreeSans9pt7b, MUTED);
  fmtWithUnit(buf, sizeof(buf), RD_RAIN, wx.rainTodayMm, true);
  textC(wx.haveObs ? buf : "--", CX, 142, &FreeSansBold24pt7b, RAIN);
  fmtWithUnit(val, sizeof(val), RD_RAINRATE, wx.rainLastMinMm * 60.0f, true);
  snprintf(buf, sizeof(buf), "now %s", val);
  textC(buf, CX, 168, &FreeSans9pt7b, MUTED);

  hline(186, 110, DIM);

  if (wx.lastStrikeEpoch == 0) {
    textC("no lightning seen", CX, 220, &FreeSans9pt7b, MUTED);
    textC("since power-on", CX, 241, &FreeSans9pt7b, MUTED);
  } else {
    fmtWithUnit(val, sizeof(val), RD_STRIKE, wx.lastStrikeKm, true);
    snprintf(buf, sizeof(buf), "strike %s", val);
    textC(buf, CX, 218, &FreeSansBold12pt7b, BOLT);
    char age[24];
    uint32_t now = (uint32_t)time(nullptr);
    fmtAge(age, sizeof(age), now > wx.lastStrikeEpoch ? now - wx.lastStrikeEpoch : 0);
    snprintf(buf, sizeof(buf), "%s, %d in 3 h", age, wx.strikes3h);
    textC(buf, CX, 241, &FreeSans9pt7b, MUTED);
  }

  hline(256, 110, DIM);

  if (wx.haveObs) {
    snprintf(buf, sizeof(buf), "UV %.1f   %.0f W/m2", wx.uv, wx.solarWm2);
    textC(buf, CX, 286, &FreeSansBold12pt7b, TEXT);
  }
  dots(SCREEN_RAIN);
}

// ---- screen 3: pressure and station health ----
static void drawStation(const UiStatus& st) {
  ring(CX, CY, 173, 1, DIM);
  textC("pressure and station", CX, 66, &FreeSans9pt7b, MUTED);
  char buf[48], val[24];

  fmtValue(buf, sizeof(buf), RD_PRESSURE, wx.seaLevelHpa, true);
  textC(wx.haveObs ? buf : "--", CX, 122, &FreeSansBold24pt7b, PRESS);
  snprintf(buf, sizeof(buf), "%s, %s", unitOf(RD_PRESSURE).label,
           STATION_ELEVATION_M > 0 ? "sea level" : "at station");
  textC(buf, CX, 146, &FreeSans9pt7b, MUTED);

  if (isnan(wx.pressTrend3h)) {
    textC("3 h trend after 3 h", CX, 176, &FreeSans9pt7b, MUTED);
  } else {
    float t = wx.pressTrend3h;
    const char* word = t >= 0.5f ? "rising" : (t <= -0.5f ? "falling" : "steady");
    fmtWithUnit(val, sizeof(val), RD_TREND, t, true);
    snprintf(buf, sizeof(buf), "%s %s / 3 h", word, val);
    textC(buf, CX, 176, &FreeSansBold12pt7b, TEXT);
  }

  hline(194, 120, DIM);

  if (wx.haveObs) {
    char age[24];
    fmtAge(age, sizeof(age), (millis() - wx.obsMillis) / 1000);
    snprintf(buf, sizeof(buf), "updated %s", age);
    textC(buf, CX, 222, &FreeSans9pt7b, obsFresh() ? TEXT : WARN);
    snprintf(buf, sizeof(buf), "sensor battery %.2f V", wx.battV);
    textC(buf, CX, 246, &FreeSans9pt7b, wx.battV > 0 && wx.battV < 2.40f ? WARN : TEXT);
  } else {
    textC("no reading yet", CX, 222, &FreeSans9pt7b, MUTED);
  }
  if (wx.hubRssi != 0) {
    snprintf(buf, sizeof(buf), "hub Wi-Fi %d dBm", wx.hubRssi);
    textC(buf, CX, 270, &FreeSans9pt7b, TEXT);
  }
  if (st.wifiOk) {
    snprintf(buf, sizeof(buf), "http://%s", st.ip.c_str());
    textC(buf, CX, 294, &FreeSans9pt7b, MUTED);
  } else {
    textC("No Wi-Fi", CX, 294, &FreeSans9pt7b, WARN);
  }
  dots(SCREEN_STATION);
}

// ---- public ----
bool uiInit() {
  Backlight_Init();
  Set_Backlight(0);
  ST77916_Init();
  gfx = new Canvas16(LCD_WIDTH, LCD_HEIGHT);
  if (!gfx->begin()) return false;
  gfx->fillScreen(BLACK);
  gfx->flush();
  Set_Backlight(BACKLIGHT_PERCENT);
  return true;
}

void uiSplash(const char* line1, const char* line2) {
  gfx->fillScreen(BLACK);
  ring(CX, CY, 173, 2, DIM);
  textC("Tempest", CX, 160, &FreeSansBold18pt7b, TEXT);
  if (line1) textC(line1, CX, 200, &FreeSans9pt7b, MUTED);
  if (line2) textC(line2, CX, 224, &FreeSans9pt7b, MUTED);
  gfx->flush();
}

void uiDraw(int screen, const UiStatus& st) {
  gfx->fillScreen(BLACK);
  switch (screen) {
    case SCREEN_RAIN:    drawRain(st);    break;
    case SCREEN_STATION: drawStation(st); break;
    default:             drawMain(st);    break;
  }
  gfx->flush();
}
