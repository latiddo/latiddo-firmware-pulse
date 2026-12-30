# Latiddo Pulse · firmware

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/banner-oscuro.png">
  <img alt="Latiddo Pulse · Tu mesa tiene pulso (your desk has a pulse)." src="docs/banner-claro.png" width="100%">
</picture>

[![version 3.19.0](https://img.shields.io/badge/version-v3.19.0-FFB000?labelColor=0c0e1a)](https://releases.latiddo.com/pulse/latest.json)
[![license PolyForm NC 1.0.0](https://img.shields.io/badge/license-PolyForm%20NC%201.0.0-E69500?labelColor=0c0e1a)](LICENSE)
[![boards: SmallTV Pro · ESP32 4 MB](https://img.shields.io/badge/boards-SmallTV%20Pro%20%C2%B7%20ESP32%204%20MB-7df0ff?labelColor=0c0e1a)](#boards)
[![secrets: gitleaks](https://img.shields.io/badge/secrets-gitleaks-a59b88?labelColor=0c0e1a)](.github/workflows/gitleaks.yml)

[Español](README.md)

**Free firmware · version 3.19.0.** A small screen for your desk: how much Claude you have left, what is
going on at home and how your crypto is doing, without opening anything. It runs on a GeekMagic SmallTV
Pro or on an ESP32 with a screen that you build yourself.

**Contents:** [What it does](#what-it-does) · [How to install it](#how-to-install-it) · [Boards](#boards) ·
[What data it sends](#what-data-it-sends-and-where) · [Building](#building) · [Flashing](#flashing) ·
[License](#license) · [Related](#related)

## What it does

Seven apps, one button: a short press to move on, a long press to go in.

- 🕒 **Clock.** The time, the weather and your Claude session at a glance.
- 📊 **Claude.** Session, week and Fable. It jumps in by itself when your usage changes.
- 🏠 **Home.** Home Assistant panels and alerts, from any screen.
- 🖼️ **Picture.** Your photos, one after another, with a smooth transition.
- 📈 **Ticker.** Up to 9 rows: crypto with no key, stocks with yours.
- 🕯️ **Crypto chart.** Binance candles for the crypto you choose.
- 🎯 **Focus.** A focus countdown: 15, 25, 45 or 60 min.
- ☰ **Menu.** One button for everything, and it tells you when a new version is out.

🔔 **Claude lets you know.** While Claude Code works, the Pulse tells you how it is going, so you do not
have to look at the computer. It also has a night mode, and it is set up from a web portal.

## How to install it

Install it from the **latiddo.com web installer** (in Spanish):

- **GeekMagic SmallTV Pro** (the Pro; the Ultra is a different device): it installs over WiFi, from its own
  page. **→ [latiddo.com/portal-center/#smalltv](https://latiddo.com/portal-center/#smalltv)**
- **I built it myself** (a 30-pin ESP32 and a 240 × 240 ST7789 screen):
  **→ [latiddo.com/portal-center/#arma](https://latiddo.com/portal-center/#arma)** · guide at
  [latiddo.com/pulse/arma/](https://latiddo.com/pulse/arma/)

The Claude session and alerts arrive through a small bridge that you install on your computer with one
line: [latiddo-puente](https://github.com/latiddo/latiddo-puente). It passes them to the Pulse over your
home network. It needs a Claude Code Pro or Max subscription (the Console API does not work).

If you would rather build it yourself, go on to [Building](#building).

## This repository

This repository is the firmware source of version **3.19.0**: the same code as the published binaries,
unchanged. Even so, because the build embeds
the date and time, **the binaries you build will not be byte-for-byte identical to the published
ones**.

> [!NOTE]
> For now we **do not accept contributions** (pull requests). If you find a bug, write to
> hola@latiddo.com.

## Boards

| Board | `LATIDDO_BOARD` | Hardware |
|---|---|---|
| GeekMagic SmallTV Pro | `smalltv-pro` (default) | ESP32 with 16 MB flash, ST7789 240×240 display and capacitive touch on GPIO 32. Flashing Latiddo replaces the maker's firmware; the portal explains how to go back to it |
| 4 MB ESP32 (DIY) | `esp32-4mb` | Classic ESP32 with 4 MB flash and an ST7789 240×240 display on the same pins. Touch on GPIO 32 with a TTP223 or a wire |

Display pins (both boards): MOSI 23, SCLK 18, DC 2, RST 4, backlight 25, no CS.

## What data it sends, and where

How to read it: ☁️ if the device connects to a server on the Internet; 🏠 if the connection stays on
your local network; ☁️/🏠 if it depends on the server you set up.

| Where | When | What |
|---|---|---|
| ☁️ `api.open-meteo.com` (**over plain http, unencrypted**) and `geocoding-api.open-meteo.com` (https) | For the weather | Your city's coordinates, or the name you search for in the wizard |
| ☁️ `releases.latiddo.com` | When checking for updates (the Pulse, and the browser that opens the portal) | A GET of `latest.json`, and of the binary if you update |
| ☁️ `pool.ntp.org` and `time.nist.gov` | When it connects | A time request (NTP) |
| ☁️ `data-api.binance.vision`, `api.coingecko.com`, `www.alphavantage.co` and `query1.finance.yahoo.com` (Yahoo Finance, unofficial API) | Only if you set up quotes or charts | The symbols you pick; to Alpha Vantage, your key |
| ☁️ `open.er-api.com` (ExchangeRate-API), `cdn.jsdelivr.net` and `latest.currency-api.pages.dev` (currency-api, if the first one fails), and `dolarapi.com` and its per-country subdomains (DolarApi) | Only if you add currency rows to the Ticker | The base currency of each row, or the rate type on DolarApi |
| 🏠 Home Assistant (on your network) | Only if you set it up | Nothing: Home Assistant sends the images and alerts to the Pulse over your network. |

The images are sent by the [geekmagic-hacs](https://github.com/adrienbrault/geekmagic-hacs) integration by
adrienbrault (MIT), which you install with HACS: it is someone else's project, not Latiddo's. The Pulse receives
them at `/doUpload`, like the SmallTV Pro factory firmware.

The Pulse also accepts alerts at `/alert`: you can send them from a Home Assistant automation or from any program
on your network. The integration's `geekmagic.notify` action shows alerts too: they arrive as one more image
through `/doUpload`, so you see them when the Pulse is on Home, or over any screen if you call `/alert` first.

Leave the integration's animations turned off: the Pulse only shows JPEG images and drops GIFs without any
warning. The Home Assistant theme selector does not change anything on the Pulse.

> [!WARNING]
> The bridge on your PC **sends** data to the Pulse over your local network: Claude usage and the Claude
> Code status. The Pulse does not forward it anywhere. Its portal and API (`/api/status`, no password) are
> on your local network: do not expose them to the Internet.

## Security

> [!IMPORTANT]
> If you find a vulnerability, write to **hola@latiddo.com** and do not open a public issue. More in
> [SECURITY.md](SECURITY.md).

## First setup

If at start-up it cannot connect to a Wi-Fi network within 15 seconds (because none is saved or because
it cannot find it), the Pulse creates the `Latiddo Pulse` network with the password `12345678` and shows
this on screen. Join it, open `http://192.168.4.1` and follow the wizard: city, time zone and Wi-Fi.

The official binaries are at `https://releases.latiddo.com/pulse/` (SmallTV Pro) and
`https://releases.latiddo.com/pulse/esp32-4mb/`. The Pulse tells you from there when a new version is out.

## Building

Exact versions 3.19.0 was built with:

| Part | Version |
|---|---|
| Arduino core for ESP32 (`esp32:esp32`) | 3.3.8 |
| TFT_eSPI | 2.5.43, with this repository's `arduino/User_Setup.h` |
| TJpg_Decoder | 1.1.0 |
| ArduinoJson | 7.4.3 |

Options per board:

| Board | FQBN and options |
|---|---|
| `smalltv-pro` | `esp32:esp32:esp32:UploadSpeed=921600,CPUFreq=240,FlashFreq=80,FlashMode=qio,FlashSize=16M,PartitionScheme=custom,DebugLevel=none,PSRAM=disabled,LoopCore=1,EventsCore=1,EraseFlash=none,JTAGAdapter=default,ZigbeeMode=default` (in Arduino IDE: «ESP32 Dev Module», Flash Size 16MB, Partition Scheme «Custom», which uses `LatiddoPulse/partitions.csv`) |
| `esp32-4mb` | `esp32:esp32:esp32:FlashSize=4M,PartitionScheme=min_spiffs,PSRAM=disabled` and the property `compiler.cpp.extra_flags=-DLATIDDO_BOARD="esp32-4mb"`, from a **copy of `LatiddoPulse/` without `partitions.csv`** (otherwise that file overrides «Minimal SPIFFS») |

With [arduino-cli](https://arduino.github.io/arduino-cli/):

```sh
arduino-cli core install esp32:esp32@3.3.8
arduino-cli lib install "TFT_eSPI@2.5.43" "TJpg_Decoder@1.1.0" "ArduinoJson@7.4.3"
cp arduino/User_Setup.h "<libraries folder>/TFT_eSPI/User_Setup.h"

# SmallTV Pro
arduino-cli compile --fqbn "esp32:esp32:esp32:UploadSpeed=921600,CPUFreq=240,FlashFreq=80,FlashMode=qio,FlashSize=16M,PartitionScheme=custom,DebugLevel=none,PSRAM=disabled,LoopCore=1,EventsCore=1,EraseFlash=none,JTAGAdapter=default,ZigbeeMode=default" \
  --output-dir out-smalltv-pro LatiddoPulse

# 4 MB ESP32
cp -r LatiddoPulse /tmp/LatiddoPulse && rm /tmp/LatiddoPulse/partitions.csv
arduino-cli compile --fqbn "esp32:esp32:esp32:FlashSize=4M,PartitionScheme=min_spiffs,PSRAM=disabled" \
  --build-property 'compiler.cpp.extra_flags=-DLATIDDO_BOARD="esp32-4mb"' \
  --output-dir out-esp32-4mb /tmp/LatiddoPulse
```

Out come `LatiddoPulse.ino.bin` (the app) and `LatiddoPulse.ino.merged.bin` (the whole flash). In Arduino
IDE 2 you get the same with *Sketch → Export Compiled Binary* and the options in the table.

## Flashing

- **First time, over USB**, with [esptool](https://github.com/espressif/esptool):
  `esptool --chip esp32 -p PORT write-flash 0x0 LatiddoPulse.ino.merged.bin` (esptool 5 syntax:
  `esptool` without `.py`, and `write-flash` with a hyphen).
- **Afterwards, over Wi-Fi**: upload `LatiddoPulse.ino.bin` at `http://<Pulse IP>/update`. Before
  installing, the Pulse checks that the binary is for its board and that it fits.

## Tests on the PC

The Claude Code status core (`LatiddoPulse/cc_core.h`) is dependency-free C++ and has tests:

```sh
g++ -std=c++17 -I LatiddoPulse tools/test_cc_core.cpp -o test_cc_core && ./test_cc_core
```

On Windows without g++, `python -m ziglang c++` with the same arguments works.

<details>
<summary><b>Repository layout</b></summary>

```
LICENSE                 PolyForm Noncommercial 1.0.0 and its exceptions
AVISOS_TERCEROS.md      third-party licenses
LatiddoPulse/           the Arduino sketch
  LatiddoPulse.ino      start-up, Wi-Fi, web server and main loop
  config.h              version, board (LATIDDO_BOARD) and settings
  portal.h              the web portal (embedded HTML) and its API
  cc_core.h, cc_status.h   live Claude Code status (sent by the bridge)
  screen.h, chart.h, ticker*.h, focus.h, night.h, update_check.h, net_https.h
  logo_heart.h          the heart (made by tools/gen_heart.py)
  tz_zones.h            time zones (made by tools/gen_tz.py)
  partitions.csv        16 MB partition table (SmallTV Pro)
arduino/User_Setup.h    TFT_eSPI configuration
tools/                  gen_heart.py, gen_tz.py, preview-portal.py (the portal without a device), test_cc_core.cpp
```

</details>

## License

The code is under the **PolyForm Noncommercial License 1.0.0**
(`Required Notice: Latiddo (hola@latiddo.com)`). It lets you use, study, change and share it **for
noncommercial purposes**. It is not an open source license.

Exceptions (details in `LICENSE`):
- `LatiddoPulse/tz_zones.h` comes from the posix_tz_db data (MIT) and the IANA tz database (public domain).
- The Arduino core for ESP32 (LGPL-2.1) and the TFT_eSPI, TJpg_Decoder and ArduinoJson libraries are not
  in the repository and keep their licenses: see [AVISOS_TERCEROS.md](AVISOS_TERCEROS.md).

The full license texts for the published binaries (including the LGPL-2.1 of the Arduino core) are at
[releases.latiddo.com/pulse/LICENSES.txt](https://releases.latiddo.com/pulse/LICENSES.txt).

## Relationship with GeekMagic

Latiddo Pulse runs on the GeekMagic SmallTV Pro, but GeekMagic is not related to Latiddo and does not
endorse it.

## Name and logo

The name «Latiddo» and its logo are not included in this license: you have no right to use them to
identify your own products or services.

## Related

- [latiddo-puente](https://github.com/latiddo/latiddo-puente): the PC bridge (Claude Code, Pulse and
  Latiddo).
- [latiddo-asistente-ia](https://github.com/latiddo/latiddo-asistente-ia): the firmware of the
  Latiddo desk companion.
