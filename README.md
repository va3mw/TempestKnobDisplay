# Tempest Knob Display

A round desk display for the **WeatherFlow Tempest** weather station, running on the
**Waveshare ESP32-S3-Knob-Touch-LCD-1.8** (360×360 round LCD with a rotary knob).

It listens to the Tempest hub's local UDP broadcasts on your own network, so it needs
no cloud account, API key or internet connection. Turn the knob to switch between three screens:

1. **Wind and temperature:** a compass ring showing live wind direction (updated every
   3 s), with wind speed and gust, temperature, feels-like, dew point, humidity,
   pressure and rain today.
2. **Rain and lightning:** rain today and current rate, last lightning strike
   (distance and time), strikes in the last 3 h, UV and solar radiation.
3. **Pressure and station:** sea-level pressure with its 3-hour trend, sensor
   battery, time since the last reading, hub Wi-Fi signal and the display's IP address.

Units are metric (°C, km/h, hPa, mm).

## How it works

The outdoor Tempest sensor talks to its hub over its own radio link. The hub then
rebroadcasts every reading as JSON over **UDP port 50222** to the whole local network.
The ESP32 joins your Wi-Fi and listens for those packets:

| Message | How often | Used for |
|---|---|---|
| `rapid_wind` | 3 s | compass marker, wind speed |
| `obs_st` | 1 min | everything else |
| `evt_strike` | on event | lightning |
| `hub_status` | 10 s | hub signal |

The display must be on the **same network/VLAN** as the hub, because broadcasts don't
cross routers. It also needs **2.4 GHz** Wi-Fi, since the ESP32 has no 5 GHz radio.

## What you need

- Waveshare **ESP32-S3-Knob-Touch-LCD-1.8**
- Arduino IDE 2.x (or arduino-cli)
- Arduino libraries:
  - **esp32** board package by Espressif (tested with 3.3.x)
  - **ArduinoJson** (v7)
  - **GFX Library for Arduino** by moononournation (tested with 1.7.0)

## Setup

1. Copy `TempestDisplay/secrets.example.h` to `TempestDisplay/secrets.h` and enter your
   Wi-Fi name and password. `secrets.h` is git-ignored.
2. Edit `TempestDisplay/config.h`:
   - `STATION_ELEVATION_M`: your station's height above sea level in metres, used for
     sea-level pressure. Set it to 0 to show raw station pressure.
   - `TIME_ZONE`: POSIX time zone string, used to reset "rain today" at midnight.
   - `BACKLIGHT_PERCENT`, `KNOB_REVERSED`
3. In the Arduino IDE, open `TempestDisplay/TempestDisplay.ino` and set **Tools**:

   | Setting | Value |
   |---|---|
   | Board | ESP32S3 Dev Module |
   | USB CDC On Boot | Enabled |
   | Flash Size | 16MB |
   | PSRAM | OPI PSRAM |
   | Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |

4. Upload.

Or with arduino-cli:

```
arduino-cli compile --upload -p COMx --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc" TempestDisplay
```

The first build compiles the whole ESP32 core and the GFX library, so it can take
15–20 minutes on Windows. Later builds take under a minute.

### The two-chip USB quirk

This board has **two processors**: the ESP32-S3 that runs this display, and a plain
ESP32. One USB-C port is shared between them, and **which chip you reach depends on
which way up the USB-C plug is inserted**. If the upload fails with
`This chip is ESP32, not ESP32-S3`, flip the plug over and pick the new COM port.

## Test sketch

`TempestTest/` is a minimal sketch that just prints the Tempest broadcasts to the Serial
Monitor (115200 baud), with no display code. It's useful for checking that your network
passes the broadcasts through. It also needs its own `secrets.h`, made from
`secrets.example.h`.

## Notes

- "Rain today" and the lightning history start from zero at power-on.
- The pressure trend appears after about 3 hours of readings.
- The display clock is set from the Tempest's own timestamps, so no NTP is needed.

## Credits

- Display driver layer (ST77916 QSPI panel init, flush, backlight) from
  [Chuck3CZ/WS-Knob-MeteoPlaneRadar](https://github.com/Chuck3CZ/WS-Knob-MeteoPlaneRadar),
  MIT. Its notes on this panel's init sequence saved a lot of time.
- `esp_lcd_st77916` component by Espressif, Apache-2.0.
- Fonts: GNU FreeFont, via the Adafruit GFX Library font conversions.
- Tempest UDP format: [WeatherFlow Tempest UDP API](https://weatherflow.github.io/Tempest/api/udp/v171/).

## License

MIT, see [LICENSE](LICENSE). The third-party files keep their own licenses, which are
listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
