# Tempest Knob Display

A round desk display for the **WeatherFlow Tempest** weather station, built on the
**Waveshare ESP32-S3-Knob-Touch-LCD-1.8**, a small round 360×360 screen with a turning knob.

**Web page:** https://va3mw.github.io/TempestKnobDisplay/

It reads the weather straight from your Tempest hub over your home Wi-Fi, so it needs
**no cloud account, no API key and no internet connection**. Turn the knob to switch between three screens:

| Screen | What it shows |
|---|---|
| 1. Wind and temperature | compass ring with live wind direction (every 3 s), wind speed and gust, temperature, feels-like, dew point, humidity, pressure, rain today |
| 2. Rain and lightning | rain today and current rate, last lightning strike (distance and time), strikes in the last 3 h, UV, solar radiation |
| 3. Pressure and station | sea-level pressure and its 3-hour trend, sensor battery, time since the last reading, hub Wi-Fi signal, the display's IP address |

Each reading can be shown in metric or British/imperial units, in any mix you like. You choose them on
the display's own [settings web page](#choose-your-units).

---

## Contents

- [How it works](#how-it-works)
- [Step-by-step: build one](#step-by-step-build-one)
- [Choose your units](#choose-your-units)
- [Troubleshooting](#troubleshooting)
- [Build your own version with Claude Code (different hardware)](#build-your-own-version-with-claude-code-different-hardware)
- [Credits and license](#credits)

---

## How it works

The outdoor Tempest sensor sends its readings to the Tempest **hub** by radio. The hub then
**broadcasts every reading on your local network**, as small text (JSON) messages on
**UDP port 50222**. Any device on the same network can listen to them. This display does
exactly that: it joins your Wi-Fi and listens.

| Message | How often | Used for |
|---|---|---|
| `rapid_wind` | every 3 s | compass marker, wind speed |
| `obs_st` | every minute | temperature, humidity, pressure, rain, UV and the rest |
| `evt_strike` | when it happens | lightning |
| `hub_status` | every 10 s | hub Wi-Fi signal |

Two things follow from this:

- The display must be on the **same network as the hub**. Broadcasts don't pass between
  networks, so a guest network or an IoT VLAN, for example, won't work.
- The display needs **2.4 GHz Wi-Fi**. The ESP32 chip has no 5 GHz radio.

> **Mesh Wi-Fi caveat:** On some home **mesh Wi-Fi** systems, the display may never show any
> weather. Some mesh systems don't pass network broadcasts on to every device, or only pass them
> between some of their access points, so the hub's messages never reach the display. This is
> usually a simple setting in the mesh system's app. Look for options such as *multicast/broadcast
> forwarding*, *IGMP snooping*, *client isolation* or *IoT / smart-home device* settings, and make
> sure broadcasts are sent to all devices.

---

## Step-by-step: build one

Allow about an hour the first time, most of which is waiting for software to install and compile.
You don't need any programming experience.

### What you need

- A **WeatherFlow Tempest** station that already works in the Tempest app
- A **Waveshare ESP32-S3-Knob-Touch-LCD-1.8** (check the exact name: there are similar
  boards that use different wiring)
- A **USB-C data cable**. Some cheap cables only charge, so if the computer doesn't see the board, try another cable.
- A Windows, Mac or Linux computer

### Step 1: Install the Arduino IDE

Download and install **Arduino IDE 2** from https://www.arduino.cc/en/software.
(On Windows you can also run `winget install ArduinoSA.IDE.stable`.)

### Step 2: Add ESP32 support

1. Open the Arduino IDE.
2. Go to **Tools → Board → Boards Manager**.
3. Search for **esp32** and install **esp32 by Espressif Systems**. This project was tested with version 3.3.x.

### Step 3: Install the two libraries

Go to **Tools → Manage Libraries**, then search for and install:

- **ArduinoJson** by Benoit Blanchon (version 7)
- **GFX Library for Arduino** by moononournation (tested with 1.7.0)

### Step 4: Download this project

On the GitHub page, click the green **Code** button, then **Download ZIP**, and unzip it anywhere.
(Or, if you use git: `git clone https://github.com/va3mw/TempestKnobDisplay`.)

### Step 5: Enter your Wi-Fi details

1. Open the `TempestDisplay` folder.
2. Make a copy of `secrets.example.h` and name the copy **`secrets.h`**.
3. Open `secrets.h` in any text editor and type in your Wi-Fi name and password:

   ```cpp
   const char* WIFI_SSID = "your-network-name";
   const char* WIFI_PASS = "your-password";
   ```

### Step 6: Set your location details

Open `TempestDisplay/config.h` and change:

| Setting | What to put |
|---|---|
| `STATION_ELEVATION_M` | Your station's height above sea level, in metres. The Tempest app shows it under station settings. It's used to show sea-level pressure, which is what weather reports use. |
| `TIME_ZONE` | Your time zone. The common ones are listed in the file. It's used to reset "rain today" at midnight. |
| `BACKLIGHT_PERCENT` | Screen brightness, from 0 to 100. |
| `KNOB_REVERSED` | Set to `true` if turning the knob clockwise goes backwards through the screens. |

### Step 7: Open the sketch and choose the board settings

1. In the Arduino IDE, choose **File → Open** and open `TempestDisplay/TempestDisplay.ino`.
2. Plug the board into your computer.
3. Set these options in the **Tools** menu:

   | Setting | Value |
   |---|---|
   | Board | **ESP32S3 Dev Module** |
   | Port | the COM port that appeared when you plugged in the board |
   | USB CDC On Boot | **Enabled** |
   | Flash Size | **16MB** |
   | PSRAM | **OPI PSRAM** |
   | Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |

### Step 8: Upload

Click the **Upload** button (the right-arrow icon).

> **Be patient the first time.** The first build compiles the whole ESP32 system and the
> display library, which can take **15–20 minutes** on Windows. Later builds take under a minute.

> **Important: the board has two chips.** It has the ESP32-S3 that runs the display and
> a second, plain ESP32, which share one USB-C port. **Which chip you reach depends on which way
> up the USB-C plug is inserted.** If the upload fails with
> `This chip is ESP32, not ESP32-S3`, unplug the cable, **flip the plug over**, plug it back in,
> choose the new port under **Tools → Port**, and upload again.

When the output ends with `Hash of data verified`, the upload worked. The screen shows
"Connecting to Wi-Fi", then the compass appears. The wind marker updates within a few seconds,
and the full reading arrives within a minute.

### Optional: test your network first

If you want to check that the Tempest broadcasts reach your network before dealing with the
display, open `TempestTest/TempestTest.ino` instead. It needs its own `secrets.h`, which you make
the same way as in Step 5. Upload it, then open **Tools → Serial Monitor** at **115200 baud**.
You should see lines like:

```
WIND SW (224 deg) 12.6 km/h
OBS  22.4 C  RH 48%  1013.2 hPa  wind SW 13.0 km/h gust 21.6  UV 3.0 ...
```

---

## Choose your units

The display has its own settings page. On a phone or computer on the same network, open:

- **http://tempestknob.local**, or
- the `http://…` address shown at the bottom of screen 3, if the first one doesn't open

Pick a unit for each reading and press **Save**. The screen changes straight away, and your choices
are kept when the power goes off. Every reading is separate, so you can have °C with mph and inches of rain, for example.
The **Metric**, **British / US (imperial)** and **UK mix** buttons fill in a full set to start from.

| Reading | Units |
|---|---|
| Temperature, feels like, dew point | °C, °F |
| Wind speed, wind gust | km/h, mph, m/s, knots |
| Pressure, pressure trend | hPa, mb, inHg, mmHg, kPa |
| Rain today | mm, inches, cm |
| Rain rate | mm/h, inches/hour, cm/h |
| Lightning distance | km, miles, nautical miles |

A new display starts in metric. The page has no password, so anyone on your network can change the units.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| `This chip is ESP32, not ESP32-S3` | Flip the USB-C plug over and choose the new port (see Step 8). |
| No COM port appears | Try a different USB-C cable (it must carry data, not just charge). |
| Upload keeps failing | Hold **BOOT**, tap **RST**, release BOOT, then upload. |
| Screen stays on "Connecting to Wi-Fi" | Check the name and password in `secrets.h`, and make sure the network is 2.4 GHz. |
| Says "Waiting for Tempest hub" forever | The display isn't hearing the broadcasts. Make sure it's on the same network as the hub (not a guest or IoT network), and turn off "client isolation" or "AP isolation" on your router if it's on. On a **mesh Wi-Fi** system, turn on broadcast/multicast forwarding to all devices (see the [mesh caveat](#how-it-works)). |
| Screen stays black | Check that **PSRAM** is set to **OPI PSRAM** and **USB CDC On Boot** to **Enabled**, then upload again. |
| `tempestknob.local` doesn't open | Use the `http://…` address at the bottom of screen 3. Some phones and networks don't support `.local` names. |
| Pressure differs from the app | Set `STATION_ELEVATION_M` in `config.h`. |
| Knob goes the wrong way | Set `KNOB_REVERSED` to `true`. |

Things that are normal:

- "Rain today" and the lightning history start again from zero when the display restarts.
- The pressure trend appears after about 3 hours of readings.
- The clock is set from the Tempest's own timestamps, so no time server is needed.

---

## Build your own version with Claude Code (different hardware)

Have a different ESP32 display, such as a different round Waveshare board, a LilyGO T-Display, an
M5Stack, or a plain ESP32 with an SPI screen? You can use
[Claude Code](https://claude.com/claude-code), Anthropic's coding assistant, to adapt this
project to your hardware. That's how this one was built.

### What carries over to other hardware

The project is split so that most of it doesn't depend on the hardware:

| File | Depends on hardware? | What it does |
|---|---|---|
| `Weather.cpp` / `Weather.h` | **No:** reuse as-is | Parses Tempest packets and works out feels-like, dew point, sea-level pressure, rain today, pressure trend and lightning count |
| `Units.cpp` / `Units.h` | **No:** reuse as-is | Unit choices for each reading, and the conversions |
| `WebUI.cpp` / `WebUI.h` / `WebPage.h` | **No:** reuse as-is | The settings web page |
| `TempestTest/` | **No:** works on any ESP32 | Serial-only listener for testing your network |
| `config.h` | Mostly no | Your location settings |
| `UI.cpp` | Partly | Screen layouts. Drawing calls are standard Arduino_GFX, but positions assume a 360×360 round screen. |
| `Display_ST77916.*`, `Canvas16.h`, `esp_lcd_st77916.*` | **Yes:** replace these | The driver for this specific screen chip |
| `TempestDisplay.ino` | A little | Wi-Fi, the knob pins and the main loop |

### Before you start, find out:

1. **The exact model name** of your board, from the box, the listing or the label on the board.
2. **The display controller chip**, for example ST7789, GC9A01, ILI9341 or ST77916. It's on the maker's wiki or product page.
3. **The screen size and shape**, for example 240×240 round or 320×170 rectangular.
4. **The inputs** it has, for example buttons, a touchscreen or a knob.
5. **The maker's example code**, if any. Download it, because it has the correct pin numbers.

### Step-by-step with Claude Code

1. **Install Claude Code** (see https://claude.com/claude-code). You can use it in the terminal, in VS Code,
   or in the Claude desktop app.
2. **Clone this repository** and open the folder in Claude Code:
   ```
   git clone https://github.com/va3mw/TempestKnobDisplay
   cd TempestKnobDisplay
   ```
3. **If you have the maker's example code, put it in a subfolder** (for example `vendor-demo/`) so
   Claude can read the correct pin numbers and display set-up from it.
4. **Start with the network test.** Ask Claude to get `TempestTest` running on your board first.
   It works on any ESP32, and it proves your Wi-Fi and the Tempest broadcasts work
   before you deal with the screen.
5. **Then ask for the port.** For example:

   > I have a **[your board name]** with a **[size] [round/rectangular]** display using the
   > **[controller]** chip. Its example code is in `vendor-demo/`. Adapt this Tempest display
   > project to my board: keep `Weather.cpp` as it is, replace the display driver files with
   > one that works for my screen, and redesign the three screens in `UI.cpp` to fit
   > my screen size. My board has **[buttons / touch / a knob]**; use that to switch screens.
   > Compile it with arduino-cli to check it builds.

6. **Upload, look and describe what you see.** If the picture is upside down, mirrored,
   has the wrong colours or is shifted, say so (a photo helps). These are usually one-line
   fixes in the display set-up.
7. **Change it to suit you.** For example: "add a big clock screen",
   "dim the screen at night", "add a screen with today's high and low".

### Tips

- **Name the exact board model.** Similar-sounding boards often have completely different wiring.
- **Let it find community code.** Ask Claude to look for open-source projects on GitHub
  for your board. A working example is the fastest way to get the screen pins and
  start-up sequence right, as it was here (see Credits).
- **Keep your password out of the code.** This project keeps Wi-Fi details in `secrets.h`, which
  git ignores. If you publish your version, check that `secrets.h` isn't included.
- **Point it at the official message format** if you want different data:
  [Tempest UDP API](https://weatherflow.github.io/Tempest/api/udp/v171/).

---

## Credits

- Display driver layer (ST77916 QSPI set-up, screen updates, backlight) from
  [Chuck3CZ/WS-Knob-MeteoPlaneRadar](https://github.com/Chuck3CZ/WS-Knob-MeteoPlaneRadar),
  MIT. Its notes on this panel's start-up sequence saved a lot of time.
- `esp_lcd_st77916` component by Espressif, Apache-2.0.
- Fonts: GNU FreeFont, via the Adafruit GFX Library font conversions.
- Tempest message format: [WeatherFlow Tempest UDP API](https://weatherflow.github.io/Tempest/api/udp/v171/).
- Built with [Claude Code](https://claude.com/claude-code).

## License

MIT, see [LICENSE](LICENSE). Third-party files keep their own licenses, which are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
