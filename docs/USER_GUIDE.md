# EssentialWatch user guide

For firmware **2.8.1**, on the Waveshare ESP32-S3-Touch-AMOLED-2.06.

EssentialWatch shows your boat's NMEA 0183 data on your wrist: wind, speed, depth, AIS targets, time and battery.
It can also raise a man-overboard alarm on an EssentialSail tablet.

> EssentialWatch is an aid, not a certified navigation or safety device. Do not rely on it as your only watch for
> collisions, depth or man overboard.

## Contents

1. [First setup](#1-first-setup)
2. [Buttons and gestures](#2-buttons-and-gestures)
3. [The pages](#3-the-pages)
4. [Themes and background pictures](#4-themes-and-background-pictures)
5. [Alarms](#5-alarms)
6. [Watch menu](#6-watch-menu)
7. [Web configuration page](#7-web-configuration-page)
8. [Man overboard (MOB)](#8-man-overboard-mob)
9. [Testing with the simulator](#9-testing-with-the-simulator)
10. [Firmware, backup and factory reset](#10-firmware-backup-and-factory-reset)
11. [Troubleshooting](#11-troubleshooting)
12. [Reference](#12-reference)

## 1. First setup

You need a 2.4 GHz Wi-Fi network and an NMEA 0183 server on it that offers **TCP** (a boat Wi-Fi gateway, EssentialSail,
or the simulator of chapter 9). The watch connects to the server as a client.

A new board must first be flashed over USB with the firmware built from this repository (see "Build" in the
[README](../README.md)). Later updates are installed from the web page.

1. Switch the watch on. With no Wi-Fi saved, it shows **Welcome - first setup**.
2. On a phone or PC, join the open Wi-Fi network **EssentialView Network**.
3. The setup page opens by itself. If it does not, open `http://192.168.4.1`.
4. Log in with user `admin`, password `admin`.
5. Set a new password and press **Save**. Everything else stays locked until you do.
6. Choose the boat Wi-Fi (**Scan**), type its password, and enter the NMEA server address and port.
7. Press **Save and restart**.

From then on the page is at `http://essentialview.local` (or the name you give the watch), or at the IP address shown in
the watch menu under **Diagnostics**.

If the saved Wi-Fi cannot be reached for 30 seconds, the watch opens its own network **EssentialView-XXXX**, password
`essentialview`, with the page at `http://192.168.4.1`. It closes when the boat Wi-Fi is back and nobody is using it.

## 2. Buttons and gestures

| On the dashboard pages | Result |
|---|---|
| Swipe left / right | next / previous page |
| Long press (1 s) | open the menu (on the MOB page it works the alarm instead) |
| Double tap | next theme |
| Drag on the lower half of the Battery page | screen brightness |

| Physical button | Result |
|---|---|
| **PWR**, short press | screen on / off |
| **PWR**, hold 4 s | power off (one click switches it on again) |
| **BOOT** | silence the alarm for 5 minutes |

The menus use four keys at the bottom of the screen:

| Key | In a list | In the text editor |
|---|---|---|
| UP / DOWN | move (hold to repeat) | change the character (hold to go faster) |
| OK | select | add the character; **hold** to confirm the whole text |
| BACK | leave | delete the last character; **hold** to cancel |

## 3. The pages

| | | |
|---|---|---|
| ![Home](images/home.png) | ![Wind](images/wind.png) | ![SOG and depth](images/sog-depth.png) |
| Home | Wind | SOG / depth |
| ![AIS](images/ais.png) | ![Battery](images/battery.png) | ![Home at night](images/home-night.png) |
| AIS | Battery | Home, night theme |

**Home.** Time and date; **AWA** (apparent wind angle) on the left; **TWS** (true wind speed) on the right; in the centre a
compass that turns with the heading, an arrow for the apparent wind and **AWS** (apparent wind speed). At the bottom:
battery, the boat symbol (bright when the NMEA server is connected, faded when not) and the **water** temperature.

**Wind.** Large dial with heading, AWS and TWS. The blue (orange in Elegant Black) triangle is the apparent wind, the yellow
one the true wind. The coloured half ring shows the side the apparent wind comes from: green starboard, red port.
If your system does not send true wind, the watch computes it from apparent wind and boat speed.

**SOG / depth.** Speed over ground and depth. The depth turns red below the minimum depth.

**AIS.** Up to 5 boats within 3 nm or on a collision course, with name (or MMSI) and distance. A boat is red when it will
pass closer than the CPA limit within the TCPA limit, or is already closer than the CPA limit. Positions older than
5 minutes are dropped. The page needs your own position from the NMEA data.

**Battery.** Charge level (top) and brightness (bottom).

**MOB.** A sixth page, present only when MOB messages are on (chapter 8).

A value shows `--` when it has not arrived for 6 seconds. When no navigation data arrives at all, the wind, SOG / depth
and AIS pages show **SIGNAL LOST**.

## 4. Themes and background pictures

Double tap to go through the themes, or choose one in the menu or on the web page.

| Theme | Look |
|---|---|
| **EssentialSail** (default) | white, cyan and yellow on black, with the background picture |
| **Elegant Black** | off-white and orange on black, with the background picture |
| **Night (red only)** | red on black, no picture; the home page shows only time, date, AWA, AWS, TWS and battery |

The background picture changes with the time of day:

| Picture | Shown |
|---|---|
| Morning | 06:00 - 10:00 |
| Day | 10:00 - 15:00 |
| Afternoon | 15:00 - 17:00 |
| Sunset | 17:00 - 20:00 |
| Night | 20:00 - 06:00 |

These hours are fixed; they do not follow sunrise and sunset. Until the clock is set, the Day picture is used.

On the web page, section **Home page background** (it applies to all pages):

- **Picture**: changes with the time of day, none (black), or always the same one.
- **Visibility**: 0 to 100 % (default 45 %). Lower is easier to read.
- **Replace the picture of**: pick a time slot, choose a photo and press **Load picture**. It is cropped to 410 x 502.
  **Restore original** brings back the built-in picture.

## 5. Alarms

| Alarm | Starts when | What happens |
|---|---|---|
| Collision | a boat is inside the CPA / TCPA limits | red flashing frame, vibration, the screen wakes, the AIS page opens |
| Depth | depth below the minimum depth | the same, with the SOG / depth page |

Press **BOOT** to silence it for 5 minutes; the remaining time is shown at the bottom. The vibration motor is on GPIO 18
by default; the web page can change the pin and has a **Test vibration** button.

## 6. Watch menu

Long press on a dashboard page. Language, theme, screen timeout, raise to wake and MOB messages are saved at once.
For the other items choose **Save and restart**.

| Item | What it sets |
|---|---|
| WiFi network | scans and lets you pick the boat network |
| WiFi password | its password |
| NMEA server IP | address of the NMEA server |
| Port | TCP port (default 10110) |
| Depth alarm | minimum depth in metres (default 2.0) |
| Collision CPA | closest-approach limit in nm (default 0.30) |
| Collision TCPA | time limit in minutes (default 15) |
| Language | English, French, Spanish |
| Theme | EssentialSail, Elegant Black, Night |
| Screen timeout | Never, 15 s, 30 s (default), 1, 2 or 5 min |
| Raise to wake | wake the screen when you lift your wrist |
| MOB messages | man-overboard link on / off |
| MOB server IP | address of the EssentialSail tablet or gateway |
| MOB owner name | your name, as shown on the tablet |
| MOB pairing code | the 6 digits shown by the tablet |
| Diagnostics | Wi-Fi, IP, server state, sentence counters, last sentence, web address |
| Save and restart | keep the changes |
| Restart | restart the watch |
| Factory reset | erase everything (hold OK to confirm) |
| Power off | switch the watch off |
| Exit without saving | drop the unsaved changes (BACK does the same) |

## 7. Web configuration page

Open `http://essentialview.local` or the IP address of the watch and log in as `admin`. After 5 wrong passwords you are
locked out for 30 seconds, doubling each time. The page uses plain HTTP: use it only on a network you trust.
The language selector (English, French, Spanish) is at the top right.

**Status** shows Wi-Fi, signal, NMEA server, sentence counters, wind, depth, battery, watch time and alarm state.

**Settings** (press **Save**, or **Save and restart** for Wi-Fi and name changes):

| Section | Option | Values / notes |
|---|---|---|
| Boat WiFi | Network | 2.4 GHz only; **Scan** lists the networks |
| | Password | 8 to 63 characters; tick "Open network" if there is none |
| NMEA 0183 server | IP address, Port | port 1 - 65535, default 10110 |
| | Search NMEA server | scans your Wi-Fi (ports 10110, 10111, 10112, 2000, 4242, 3000) |
| Man overboard | see chapter 8 | |
| Display | Language | watch and page |
| | Minimum depth (m) | 0 - 100 |
| | Orientation | normal or rotated 180° |
| | Collision CPA / within | 0.05 - 5 nm / 1 - 120 minutes |
| | Time zone | POSIX string; default Central Europe `CET-1CEST,M3.5.0,M10.5.0/3`, UTC is `UTC0` |
| | Screen timeout, Raise to wake | the screen never turns off during an alarm |
| | Theme | EssentialSail, Elegant Black, Night |
| Home page background | Picture, Visibility, Load picture | see chapter 4 |
| Date and time | Set time / Use computer time | normally not needed: the time comes from the Internet (NTP) or GPS |
| Device | Name | the watch answers at `http://name.local`; letters, digits and `-` |
| | Vibration motor GPIO | -1 = off; default 18 |
| | GPS module RX pad, baud rate | optional external GPS; -1 = none |
| Administrator login | New password | 4 to 32 characters |

**Screen** mirrors the watch (refreshed every 10 s) with the buttons **Right**, **Left**, **Double Tap**, **Power** and
**Boot**.

**Firmware** and **Maintenance** are described in chapter 10.

## 8. Man overboard (MOB)

The watch sends an alarm over Wi-Fi to **EssentialSail** on the tablet. It is off by default, and only works while the watch
is in range of the boat Wi-Fi.

**Pairing with the code**

1. On the tablet: **Settings > MOB Messages**, switch it on, then **Pair a watch**. A 6-digit code appears.
2. On the watch web page, type it in **Pairing code** and press **Pair** (or use the menu item **MOB pairing code**).
3. The watch finds the tablet and shows that it is paired. The code lasts 2 minutes.

You can instead paste the tablet's **pairing link**, or type address, device ID and key by hand.
**Search EssentialSail** looks for the tablet on the network. Set the **owner name** so the crew knows who it is.

**Use**

- Open the MOB page and **hold** the screen to raise the alarm. The page shows whether it is being delivered, delivered,
  or **not delivered**. If it is not delivered, raise the alarm by other means.
- To cancel, **hold twice**.
- The tablet sends back the distance and direction of the boat. The arrow is drawn north up: the watch has no compass.
- **Ring watch** on the tablet makes the watch vibrate; a tap mutes it for 20 seconds.

Without an external GPS module the watch has no position, and the tablet uses the boat position.
Test details: [MOB_TESTING.md](MOB_TESTING.md).

## 9. Testing with the simulator

The simulator is a pretend boat: it serves NMEA data to the watch and can read the watch screen and press its buttons.
Its positions and depths are invented. Never use them for navigation.

### 9.1 Install

- Python 3.9 or newer, with Tkinter.
- Optional: `pip install pillow` (live screen copy) and `pip install pyserial` (USB connection).
- Start it with `tools/watch_sim/EssentialWatch_Sim.bat` on Windows, or `python tools/watch_sim/essentialwatch_sim.py`.

### 9.2 Connect the watch

1. Put the PC and the watch on the same Wi-Fi network.
2. Start the simulator. The NMEA server starts by itself; the **Simulator** tab shows "This PC: *address*" and the port
   (default **10112**).
3. On the watch web page set **NMEA server** to that address and port, and save. Over USB you can instead press
   **Save this PC as the NMEA server of the watch** in the **Tools** tab.
4. The simulator shows "watch connected" and the boat symbol on the watch home page turns bright.

If Windows asks about the firewall, allow Python on private networks. If the PC address changes later, repeat step 3
(a DHCP reservation in the router avoids this).

When you finish testing, put your boat's NMEA server address and port back.

### 9.3 Simulator tab

| Control | Effect |
|---|---|
| Scenario | picks the situation (table below) |
| Wind from, Wind speed | true wind |
| Depth, Depth from the scenario | fixed depth, or the scenario's own |
| Collision course now | adds a boat heading for you |
| Add a harmless target / Remove all targets | AIS traffic |
| Signal lost (send nothing) | stops the data |
| AIS targets | distance, bearing, CPA, TCPA; red rows are red on the watch |
| Stop other simulators | closes forgotten copies that hold the port |

| Scenario | What it does | Use it to check |
|---|---|---|
| Cadaques coastal | 28 kn of wind, 18 - 40 m, 4 boats | everyday display |
| 12 nm off Corsica | 22 kn, deep water, a collision course every 150 s | AIS list and alarm |
| L'Espiguette shallow shelf | depth 5 m down to 1.3 m | depth alarm |
| Strong wind and drift | 40 - 50 kn turning all round | large values, turning compass |
| Drill: collision | a collision course every 90 s | frame, vibration, BOOT snooze |
| Drill: shallow water | depth 8 m to 1 m and back | depth alarm |
| Drill: signal lost | 25 s of data, 20 s of silence | `--` and SIGNAL LOST |

### 9.4 Tools tab

1. **Connection to the watch**: by network (watch IP and admin password) or by USB cable (choose the port, **Connect**).
2. **Device address**: shows the watch IP, signal, server and battery; copy the address or open its web page.
3. **Screen of the watch**: live mirror, **Save PNG**, the watch buttons, **Vib. test** and the USB log with a command line.

The tool stores the watch IP and admin password **in plain text** in `~/.essentialwatch_sim.json`.

### 9.5 Without a window

```
python tools/watch_sim/essentialwatch_sim.py --headless --scenario corsica --port 10112 --seconds 600
```

Other options: `--tab tools` opens the Tools tab; `--no-autostart` does not start the server at launch.

### 9.6 Test checklist

| # | Do | Expect |
|---|---|---|
| 1 | Scenario Cadaques | home shows AWA, AWS, TWS, water temperature; boat symbol bright |
| 2 | Swipe through the pages | wind, SOG / depth, AIS (with boats), battery |
| 3 | Change wind direction and speed | arrow and values follow |
| 4 | Drill: collision | red frame, vibration, AIS page with a red boat |
| 5 | Press BOOT | alarm silenced, 5-minute countdown |
| 6 | Drill: shallow water | depth turns red below the minimum, alarm |
| 7 | Drill: signal lost | values become `--`, SIGNAL LOST, then recovery |
| 8 | Double tap three times | EssentialSail, Elegant Black, Night, and back |
| 9 | Web page: change picture and visibility | the watch screen changes |
| 10 | Web page: load your own photo, then restore | the photo appears, then the original returns |
| 11 | Leave the watch untouched | screen off after the timeout; raising it wakes it |
| 12 | Stop and start the server | the watch reconnects by itself |

For the MOB link without a tablet, use the scripts in `tools/mob_test/` (see [MOB_TESTING.md](MOB_TESTING.md)).

## 10. Firmware, backup and factory reset

**Update from GitHub.** Web page > **Firmware** > **Search firmware**, choose a version, read its changes, press
**Install selected firmware**. The watch needs Wi-Fi with Internet. Settings are kept.

**Update from a file.** Open **Install a .bin file from this computer**, choose the file, **Install file**.
Do not switch the watch off during an update.

**Backup.** **Download backup** saves the settings to a `.json` file. It contains the **Wi-Fi password** in clear text, so
keep it private. It does not contain the administrator password, the MOB pairing key or your own pictures.
**Restore configuration** loads it back.

**Factory reset.** From the menu or the web page. It erases the settings and your own pictures; the password goes back to
`admin` and the watch restarts with the open setup network.

## 11. Troubleshooting

| Problem | Check |
|---|---|
| Wi-Fi does not connect | the network must be 2.4 GHz; password; open **Diagnostics** |
| Server "not connected" | address and port; the server must offer TCP, not only UDP; some servers accept few clients |
| Connected but only `--` | Diagnostics: do the sentence counters grow? Look at "Last" and "Bad checksum" |
| No true wind | the watch needs STW or SOG to compute it |
| AIS page empty | own position missing, or no boat within 3 nm |
| Wrong time | set the time zone; the watch needs Internet or GPS sentences once |
| `essentialview.local` not found | use the IP address shown in Diagnostics |
| Locked out of the web page | wait; after a forgotten password use Factory reset from the watch menu |
| No vibration | vibration GPIO 18; press **Test vibration** |
| Screen goes off | change **Screen timeout** |

## 12. Reference

### NMEA 0183 sentences read

| Data | Sentences |
|---|---|
| Wind | MWV, VWR, VWT |
| Speed, course | VTG, RMC, VHW |
| Heading | HDT (preferred), HDG, HDM |
| Depth | DBT, DPT, DBK |
| Water temperature | MTW |
| Position | RMC, GLL, GGA |
| Time | RMC, ZDA |
| AIS | VDM, VDO (messages 1-3, 5, 18, 19, 24) |

### USB commands

Serial over the USB cable, one line each; used by the Tools tab and by test scripts.

| Command | Action |
|---|---|
| `CSTATUS`, `CGET`, `CBACKUP`, `CSCAN` | state, settings, backup (includes the Wi-Fi password), Wi-Fi scan |
| `CSET {json}` | change settings, for example `CSET {"theme":1,"bgvis":30}` |
| `CRESTART`, `CFACTORY` | restart, factory reset (immediate, no confirmation) |
| `CPAIR 123456` | pair with a tablet code |
| `N<sentence>` | feed one NMEA sentence |
| `H<ip>:<port>` | use another NMEA server until restart |
| `S` | copy of the screen |
| `U`, `D`, `O`, `L`, `B`, `K` | previous, next, OK, long OK, BACK (theme on the dashboard), long BACK |
| `T`, `Z`, `Y`, `P` | next theme (not saved), wake, vibration test, power off |

Settings accepted by `CSET`: `name`, `ssid`, `pass`, `host`, `port`, `dalarm`, `cpa`, `tcpa`, `lang` (`en`, `fr`, `es`),
`theme` (0 EssentialSail, 1 Elegant Black, 2 Night), `rot` (0, 2), `bright` (5-100), `sleep` (seconds, 0 = never), `raise`,
`tz`, `vib` (motor GPIO), `bgmode` (0 none, 1 time of day, 2-6 one picture), `bgvis` (0-100), `mobon`, `mobhost`, `mobport`, `mobid`, `mobkey`,
`mobowner`, `gpsrx`, `gpsbaud`, `webpass`.
