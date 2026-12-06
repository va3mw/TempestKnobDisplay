#pragma once
// ---- Settings you may want to change ----

// Your station's height above sea level, in metres. Used to convert the
// Tempest's raw station pressure to sea-level pressure (what the Tempest app
// and weather reports show). Leave at 0 to display raw station pressure.
#define STATION_ELEVATION_M   250.0f

// Time zone (POSIX format), used to reset "rain today" at local midnight.
//   US Eastern   "EST5EDT,M3.2.0,M11.1.0"
//   US Central   "CST6CDT,M3.2.0,M11.1.0"
//   US Mountain  "MST7MDT,M3.2.0,M11.1.0"
//   US Pacific   "PST8PDT,M3.2.0,M11.1.0"
//   UK           "GMT0BST,M3.5.0/1,M10.5.0"
#define TIME_ZONE  "EST5EDT,M3.2.0,M11.1.0"

// Screen brightness, 0-100.
#define BACKLIGHT_PERCENT  80

// Flip knob direction if turning clockwise goes the "wrong" way.
#define KNOB_REVERSED  false

// Readings older than this are shown as stale (seconds).
#define STALE_AFTER_S  180

// UDP port the Tempest hub broadcasts on (don't change).
#define TEMPEST_PORT  50222
