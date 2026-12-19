# Portal Calendar

An ESP32 based, Portal themed e-ink calendar that can run on AAA batteries for years, with optional weather integration through OpenWeatherMap.

- [Bill of Materials](#bill-of-materials)
- [Assembly](#assembly)
- [Firmware](#firmware)
  - [Building with Arduino IDE](#building-with-arduino-ide)
  - [Building with PlatformIO](#building-with-platformio)
- [More Info](#more-info)
  - [Timekeeping](#timekeeping)
  - [Graphics](#graphics)
  - [Event Icons](#event-icons)
- [Changelog](#changelog)
- [License](#license)

This project was inspired by Reddit user u/feefifofeddit who made [a prototype of a Raspberry Pi-powered Portal calendar](https://www.reddit.com/r/RASPBERRY_PI_PROJECTS/comments/qujt3i/wip_portal_desktop_calendar/). Unfortunately the display they used has been discontinued, and I wanted a battery powered and wall mountable version, so I designed my own based on the ESP32 platform with the goal of being as low-power and game accurate as possible.

By default, chamber hazard icons from both Portal and Portal 2 are shown below the current date. Portal icons are shown for day 1 through 16, while Portal 2 icons are shown for day 17 through 31.

![](images/1.jpg)

With the weather feature enabled, the chamber hazard icons are replace by either a 5-day or 12-hour weather forecast provided by OpenWeatherMap that shows the average weather condition, the high & low temperatures, the chance of rain, or the humidity, at your preference.

![](images/2.jpg)

The weather icons are based on the designs by Lukas Bischoff and Erik Flowers, available [here](https://github.com/erikflowers/weather-icons/).

# Bill of Materials

- **Waveshare 7.5" 800x480 E-Ink display**

    Available [directly from Waveshare](https://www.waveshare.com/product/displays/e-paper/epaper-1/7.5inch-e-paper-hat.htm) or [from Amazon](https://www.amazon.com/gp/product/B075R4QY3L). The display itself is the Good Display GDEW075T7, Waveshare just resells it and gives you a breakout board.

    Make sure you buy the bare display with breakout board. Don't buy the one preinstalled in a case. Don't buy the Black/White/Red version of this display either, just the standard Black/White one.

    This display is intended only for 2-color greyscale (full black or full white, with no grey levels). However, this code does some hacks to it to make it support 4-color greyscale for better antialiasing. I didn't invent this technique, the [GxEPD2](https://github.com/ZinggJM/GxEPD2_4G) project among others does the same thing. The downside of doing this, however, is that results can vary from display to display. The greyscale levels may not look as good on your particular display as they do on mine. I've tried to design the graphics with that in mind so that the grey level isn't critical to get things to look good, but I've only tried this on two of these displays, and I can't guarantee yours will look perfect.

- **EzSBC ESP32 breakout board**

    Available [here](https://www.ezsbc.com/product/esp32-breakout-and-development-board/) or [here](https://www.tindie.com/products/ddebeer/esp32-dev-board-wifibluetooth/). This will run on any ESP32, but this particular board is perfect for alkaline battery power due to its efficient voltage regulator and flexible input voltage. If you use a different board, you will need to modify the case and come up with your own power solution.

- **4xAAA battery holder**

    Pretty much all of them will work. [This is a good one](https://www.pololu.com/product/1145/specs).

- **9x M3x8 cap head screws**

# Assembly

Before you begin, note that this project does require soldering and cutting the included display wiring harness. Since it's the most expensive part of the project, I recommend testing your display first before cutting anything so you can easily return it if it's defective. The breakout board comes with pin headers you can solder and directly connect to the stock wiring harness, so I highly recommend skipping down to step 5 and connecting everything up to make sure the dispaly works first. Once you've done that, desolder the pin headers from the breakout board and follow these instructions from the beginning.

1. Print [front.stl](frame/front.stl) and [back.stl](frame/back.stl). Once those are done you can start putting things together, and get [cover.stl](frame/cover.stl) printing while you work. Print with a **0.2mm layer height**, other than that print settings really don't matter that much.
2. Remove the protective film on the front of the e-ink display if it has one (there should be a colored tab in one corner you can pull).
3. Insert the display into [front.stl](frame/front.stl), oriented so the ribbon cable goes into slot on the side. The easiest way to do this is to gently pre-bend the ribbon cable, then slide the display in from the opposite side.

    ![](images/display.jpg)

    This should go without saying, but the display and the ribbon cable connection are very fragile. Here's a close-up of how the ribbon cable should seat in the slot.

    Recent versions of this display have a slimmer ribbon cable than shown in these pictures, however it should be the same length and have the same pinout, and is fully compatible.

    ![](images/ribboncable.jpg)

    Once it's inserted, make sure the display is sitting flat and that the edges of the display are flush with the edges of the case on the top and bottom.

4. Insert [back.stl](frame/back.stl) on top of the display, flat side down, being careful that the ribbon cable doesn't get snagged when sliding in the slot on the side.

   ![](images/back.jpg)

   The back cover should be flush with the edges of the front cover. If it's not, the display may not be seated correctly in the front cover. Don't try to force it, remove the back cover and re-seat the display.

   Once the back cover is installed, you can secure it with an **M3x8** screw in each corner.

5. Insert the e-Paper Driver HAT into the slot by the ribbon cable and clip the ribbon cable into the connector. Make sure you get it fully seated in the connector, and **make sure to latch it closed**, otherwise the display may not work when you try to power it on. Also, make sure the **Display Config** switch is in the **B** position, and the **Interface Config** switch is in the **0** position.

6. Now the fun part begins, cutting wires to length and soldering them to the ESP32. Note the colors listed below are the ones used in the wiring harness I got, yours is probably the same but it may be different if Waveshare changed it.

    Note that the PWR pin does not exist prior to revision 2.3 of the waveshare driver board. If you have revision 2.2 or earlier, ignore that pin in the chart below. The firmware will work with both, no other changes are needed.

    | e-Paper HAT   |     | ESP32 |
    | ------------  | --- | ----- |
    | VCC (Grey)    | <-> | 3.3v  |
    | GND (Brown)   | <-> | GND   |
    | DIN (Blue)    | <-> | IO13  |
    | CLK (Yellow)  | <-> | IO14  |
    | CS (Orange)   | <-> | IO15  |
    | DC (Green)    | <-> | IO23  |
    | RST (White)   | <-> | IO33  |
    | BUSY (Purple) | <-> | IO27  |
    | PWR (Red)     | <-> | IO32  |

7. Glue in the battery holder (I used JB weld plastic bonder), and solder the red and black wires to the **Vin** and **GND** pins on the ESP32.

    Here's what everything should look like once wired up. Note that this photo shows the older waveshare driver board without PWR pin.

    ![](images/back2.jpg)

8. Make sure all the wires are inside the recess on the back cover so they aren't pinched, and make sure the ESP32 is seated in its recess. Then you can install [cover.stl](frame/cover.stl) and secure it with an **M3x8** screw in each corner, and one in the center above the battery holder.

    ![](images/cover.jpg)

    There's no point in putting the batteries in yet since the ESP32 still needs to be programmed.

# Firmware

## Building with Arduino IDE

This project requires the following dependencies to be installed through the library manager

 - **ArduinoJson** by Benoit Blanchon - 7.4.1
 - **ESP Async WebServer** by ESP32Async - 3.7.7
 - **Async TCP** by ESP32Async - 3.4.1

 Make sure you install the correct versions of these libraries, and for ESP Async WebServer and Async TCP, **install the ones by ESP32Async**, as there are many forks of these libraries out there and I can't guarantee compatability with any others.

 You also need to install the ESP32 board package 3.0+. Go to `Tools -> Board -> Boards Manager...` and search for "esp32". **Install the one by Espressif Systems, not Arduino.**

![](images/arduino1.png)

If you can't find the esp32 board package, you might need an additional board manager URL for it. This shouldn't be necessary anymore, but I'm still including this step just in case. Go to `File -> Preferences` and add the following URL to `Additional Boards Manager URLs`

    https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

After the board package is installed, go to `Select Board -> Select other board and port...` and select `ESP32 Dev Module` for your board.

![](images/arduino2.png)

Once that's selected you'll see a bunch of other options show up in the Tools menu.

![](images/arduino3.png)

 **The partition scheme will need to be changed to allow the app to fit.** Other than that, the rest of the options *should* already be what you want, but make sure they match these settings.

 | Option | Value |
 | ------ | ----- |
 | CPU Frequency | 240 Mhz (WiFi/BT) |
 | Core Debug Level | None* |
 | Events Run On | Core 1 |
 | Flash Frequency | 80Mhz |
 | Flash Mode | QIO |
 | Flash Size | 4MB (32Mb) |
 | JTAG Adapter | Disabled |
 | Arduino Runs On | Core 1 |
 | **Partition Scheme** | **Huge APP (3MB No OTA/1MB SPIFFS)** |
 | PSRAM | Disabled |
 | Upload Speed | 921600 |
 | Zigbee Mode | Disabled |

*To enable debug logs, choose `Info` for Core Debug Level. Otherwise, leave it set to `None`.

Now you can just flash it like any other arduino.

## Building with PlatformIO

Assuming you already have PlatformIO installed, there shouldn't be anything else you need to do before building and flashing. Just select Build or Upload under the EzSBC environment.

To enable debug logs, add `-DCORE_DEBUG_LEVEL=3` as a build flag in [platformio.ini](platformio.ini) (it should already be there as a line you can uncomment).

# More Info

## Timekeeping

The internal clock in the ESP32 is very inaccurate with a specified inaccuracy of 5%, which corresponds to 72 minutes per day. This is obviously useless for long-term timekeeping so an external clock is required. One solution would be to use an RTC module like a DS3231, but that still requires an external time source for initialization. Given that, I decided to just ditch that extra cost and require a Wi-Fi connection for daily NTP time syncing, which would be required for OpenWeatherMap anyway if you decide to use it. The default NTP servers are `pool.ntp.org` and `time.google.com`, but they can be changed if you want.

The Wi-Fi connection is also used to lookup information for the timezone you provide, using the timezoned service from the [ezTime project](https://github.com/ropg/ezTime). The default timezoned servers are the original one at `timezoned.rop.nl` and mine at `timezoned.jacobjordan.tech`. This does introduce a failure point if these services both go down, and if that's something you're worried about you can host your own timezoned service. The original PHP code is available in ropg's repository, and my Rust rewirite is availble [here](https://github.com/wuspy/timezoned_rs).

## Graphics

Like I mentioned in the [Bill of Materials](#bill-of-materials) section, I'm doing some hacky stuff with the e-ink display to get it to support 4-color greyscale, both for antaialising and so the inactive chamber icons look better. The specifics on how all this works are outside the scope of this readme, but if you'd like to learn the basics of how e-ink displays work I recommend watching [Applied Science's video](https://youtu.be/MsbiO8EAsGw).

A consequence of this is that I've had to write my own simple 2-bit drawing library for this project, since [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) doesn't support that and I don't know of any other libraries that do. The low-level code for drawing to the display is located in [DisplayGDEW075T7.cpp](DisplayGDEW075T7.cpp), which includes low-level drawing commands like `setPx`, `drawVLine`, `drawHLine`, `fillRect`, and `strokeRect`, but also more advanced commands like `drawImage`, `drawText`, and `drawMultilineText`, which I'd like to explain a bit further in case you want to modify the icons or fonts used in this project.

All of the bitmap and font resources are in the [resources](resources) directory, which can be compiled to C header files using [build_image.py](resources/build_image.py) and [build_font.py](resources/build_font.py) respectively. I chose to simply compile resources to C code that can be embedded into the firmware instead of loading them from the ESP32's SPIFFS because it greatly simplifies the flashing process.

The build_image.py script can take in any image format supported by PIL and will output a 2-bit-per-pixel [run-length encoded](https://en.wikipedia.org/wiki/Run-length_encoding) C header file of the same name that can be included and drawn to the display. All of the images used in this project are inclued in this repo both as the original GIF images and the compiled C header files.

The build_font.py script will take in TrueType or OpenType fonts and output a bitmap font rendered at the specified size to a C header file, using the same encoding format as build_image. Look at [build_fonts.sh](resources/build_fonts.sh) for usage examples. Unlike for the images, I haven't included the source fonts in this repository because they are the original, proprietary fonts used in the Portal games. If you want to rebuild those fonts, it's up to you to find them online.

## Event Icons

In chamber-icon mode, two custom icons can light up for significant days taken from your Google Calendar:

* **Bike ride** — a cyclist silhouette, new in this fork (`resources/bike_on.gif` / `resources/bike_off.gif`, 64x64 like the other icons, with thick spokes so it stays readable at small size).
* **Birthday** — a left-facing cake slice with a single candle and a curved crust back, new in this fork (`resources/birthday_on.gif` / `resources/birthday_off.gif`). It mirrors the original Portal cake slice, which keeps its own slot (see below); candle-versus-cherry and the opposite handedness keep the two apart when they sit side by side.

There is no hard-coded birthday in the firmware. Event dates come only from the calendar feed described below, and the only date-specific override in the original code is preserved: on leap day (Feb 29) the turret-hazard set is shown and event icons do not override it.

### Lighting logic

The chamber icons are a 2-by-5 grid of 10, and the event icons only ever replace two bottom-row slots, leaving the rest of the day-of-month set untouched. The far-right bottom slot (index 9) is never overridden, so the original cake icon there keeps its own timing:

* **7 days to 2 days before an event:** the icon appears at half intensity (the `_off` version).
* **The day before the event, and the event day itself:** full intensity (the `_on` version).
* **The day after the event:** regular operation resumes — the slot goes back to its normal chamber icon.
* **A single event** (only a birthday or only a bike ride in the window) goes second from the right on the bottom row (index 8).
* **Both a birthday and a bike ride in the same 7-day window:** the birthday goes second from the right (index 8) and the bike ride third from the right (index 7). Those are the two least-lit remaining bottom-row slots, so the day-of-month set loses the least.

Event icons only apply in chamber-icon mode. When the weather display is shown, the weather replaces the chamber icons as before and no event icon is drawn.

### Calendar feed setup

1. In Google Calendar, open Settings for the calendar you want to use and copy the **Secret address in iCal format**. That URL is the credential for read-only access to that calendar — keep it private, and reset it in Google Calendar to revoke the calendar's access.
2. Open the calendar's setup page: plug the calendar into USB power and press the **RESET** button on the back. (Do not use the boot button, labelled "mode" — that toggles the weather display instead, it does not open setup.)
3. On the **Date & Time** page, paste the URL into **Calendar feed URL (optional)** and save. It is stored on the device in Preferences, like the Wi-Fi password and the OpenWeatherMap key. Leave it blank to turn event icons off entirely.
4. In Google Calendar, add `#bike` or `#birthday` to the **description** of an event (not the title). The firmware scans event descriptions for those two hashtags, case-insensitively — `#ride` does not trigger anything. The nearest upcoming event of each type is what lights up, so recurring events work as long as they appear in the feed (Google's iCal feed expands recurring events into individual entries).

No Google account sign-in or OAuth is involved in the firmware: the calendar just fetches the private `.ics` feed over HTTPS when it wakes up for its scheduled syncs (alongside the NTP/timezone/weather syncs, before the daily display refresh). The nearest upcoming event date of each type is kept in RTC memory, so the icon state is worked out from the current date on each refresh. If a feed fetch fails, the previously stored event dates are kept and the sync is retried on the next wakeup. The feed URL is fetched over HTTPS, but the server certificate is not pinned or verified on the device, so treat the feed URL as a secret and do not reuse it elsewhere.

A feed that stalls or ends without `END:VCALENDAR` is treated as a failed sync: the stored event dates are left untouched and the sync is retried, so a partial feed can never blank the icons.

### Installed version

**The version in this repo is not necessarily the version installed on the wall calendar.** The unit was re-flashed and hung back up on Dec 7, 2026 with fresh batteries, and it may not come down for servicing for over a year. Before servicing it, check what is installed against what is here, and re-flash from this repo so the unit picks up everything since — including the partial-feed guard above. A paper note stuck across the batteries says the same thing.

# Changelog

### 12/18/2026

* New birthday icon: a left-facing cake slice with a single candle and curved crust back (`birthday_on` / `birthday_off`), replacing the original cake icon for `#birthday` events.
* Event icons moved off the far-right bottom slot: a single event now goes second from the right (index 8), and with both events in the window the bike ride goes third from the right (index 7). The original cake icon at index 9 is never overridden and keeps its own timing.
* Confirmed there is no hard-coded all-cake date routine in this codebase: no birthday dates are baked in, and the only date-specific override is leap day (Feb 29 turret hazards), which is unchanged.

### 12/07/2026

* Lighter dim bike icon: the dim bike's fill went from grey 85 to grey 170 (matching the dim cake), with the square frame kept at grey 85 like the other dim icons, so dim and full are clearly distinct on e-paper.
* Guard the calendar feed sync against stalled or truncated feeds: a feed that stalls or ends without `END:VCALENDAR` no longer overwrites the stored event dates; the old dates are kept and the sync is retried.

* Add event icons: a bike icon and the original cake icon for birthdays, lit up for the 7 days up to and including an event, driven by hashtags (#bike / #birthday) in Google Calendar event descriptions via a private iCal feed URL.

### 10/29/2025

* Fix bug in network port assignments.

### 9/14/2025

* Add Portuguese localization.

### 5/25/2025

* Add frame around start screen QR code.

### 5/15/2025

* Switch to ESP32Async's fork of ESP Async WebServer.
* Refactor some display code, and blank the display before/after entering settings mode for quicker feedback.
* Show a crash screen if the device crashed on last boot.

### 10/9/2024

* Add compatibility with arduino-esp32 v3 and latest Arduino IDE.
* Support 64-bit time_t if the environment uses it.

### 2/12/2024

* Add compatibility with Rev2.3 Waveshare driver board.
* Slightly adjust VCOM_DC for a bit better contrast.

### 12/12/2023

* Compress images with simple run-length encoding to save a bit of flash.
* Draw progress bar with vector draw commands instead of an image to save a bit more flash.
* Add STEP file.

### 12/11/2023

* Add the ability to setup the calendar through a web app instead of changing the firmware and re-flashing. There is no longer any need to edit config.h unless you need to change pin assignments or other advanced settings.
* **This update changes the partition scheme.** If you're building with Arduino IDE, read through the Firmware section again and update your build options.

### 4/18/2023

* Add ability to toggle between the weather and chamber icon display using a button on GPIO0.
* Frame REV 04: Fix the boot and reset buttons being labeled backwards, and call the boot button 'mode' since it does something now. If you have frame REV 03 and want to fix this, you only need to print cover.stl since the front and back parts are compatible with it.

# License

* All code in this repository is licensed under the MIT license.
* All images in this repository are licensed under the Creative Commons Attribution-NonCommercial license.
* All STL and 3D CAD files in this repository are licensed under the Creative Commons Attribution-ShareAlike license.
