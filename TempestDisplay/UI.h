#pragma once
#include <Arduino.h>

enum Screen { SCREEN_MAIN = 0, SCREEN_RAIN, SCREEN_STATION, SCREEN_COUNT };

struct UiStatus {
  bool wifiOk;
  String ip;
};

bool uiInit();                                   // display + backlight
void uiSplash(const char* line1, const char* line2);
void uiDraw(int screen, const UiStatus& st);
