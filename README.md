# Decoy

A menu-driven multitool firmware for the **M5Stack Cardputer ADV**, in the spirit of Bruce,
limited to receive-only and your-own-device tools.

![Screens](docs/screens.png)

## Intro

On power-up Decoy plays a 2.4-second boot animation: three coloured arcs spin into a ring,
the logo pops in, the name rises letter by letter and an underline in the five app colours
draws out. Any key skips it.

The first boot then shows a four-page **welcome tour**: hello, the arrow and action keys
(with the arrow keys lighting up in turn), the five apps, and "you're all set". `OK` or `→`
goes forward, `←` back, `Esc` skips. It's shown once. Replay it from **Settings → Welcome tour**.

![Intro](docs/intro.png)

## Apps

| App | What it does |
|---|---|
| **WiFi** | Async scan with a live spinner, networks sorted by signal, signal bars, a detail view with a signal gauge, BSSID, channel/band and security. `R` rescans. |
| **Bluetooth** | Continuous BLE scan with manufacturer names, RSSI bars and a detail view. Press `OK` on a device to **inspect its raw advertising packet** field by field (flags, UUIDs, manufacturer data, TX power). `L` logs every device seen to a CSV on the SD card. `P` pauses. |
| **BLE Beacon** | Broadcast a single advertisement at a normal rate: an iBeacon, an Eddystone URL, or a plain named node. For testing your own scanners and learning how advertising data is built — it is not a spammer, it sends one steady payload. |
| **IR Remote** | Power codes for common TV brands, "send all" with a progress ring, custom hex codes (NEC / Samsung / Sony / LG) and record-and-replay if you wire up an IR receiver. |
| **Files** | Read-only browser for the SD card and internal flash, with usage bars, file-type icons, a text viewer with line numbers and a hex viewer for binaries. |
| **QR Code** | Turn a typed URL or message into a scannable QR code on the screen, with a few presets. |
| **Torch** | A bright screen in white, warm, red or cyan with brightness steps. |
| **Clock** | A big settable clock and a stopwatch. Time is kept from power-on, so it resets on reboot. |
| **Settings** | Brightness slider and key-click toggle (both saved across reboots), replay of the welcome tour, an About page (chip, flash, PSRAM, heap, battery, MAC, uptime) and reboot. |

## Controls

| Key | Action |
|---|---|
| `;` `.` | up / down |
| `,` `/` | left / right (carousel, page, adjust) |
| `Enter` | open / select |
| `` ` `` (Esc) or `Del` | back |
| `1`–`9` | jump to an app on the home screen |

Holding a direction key auto-repeats.

## Design

The UI is drawn into an off-screen 240×135 canvas each frame and pushed in one go, so nothing
flickers. It uses anti-aliased shapes from M5GFX (`fillSmoothRoundRect`, `fillSmoothCircle`,
arcs, wide lines). Fonts are FreeSans Bold for headings, DejaVu for list titles and the 6×8
pixel font for small labels. Each app has its own accent colour, which tints the status bar,
selection highlight, scrollbar and icons. The whole kit is in `src/ui.h` / `src/ui.cpp`.

## Install from your browser

**https://officialtilteddev.github.io/decoy-cardputer-firmware/**

Open the page in Chrome, Edge or Opera on a computer, plug in the Cardputer ADV over USB-C and
click **Install**. It uses [ESP Web Tools](https://esphome.github.io/esp-web-tools/) to flash a
single merged image over Web Serial. If the Cardputer isn't listed, hold **G0** while plugging it in.

The page lives in [`site/`](site/). On every push to `main`, the
[`Web installer`](.github/workflows/installer.yml) workflow builds the firmware, merges it into
one image (`tools/merge_bin.sh`), assembles the site (`tools/build_site.sh`) and deploys it to
GitHub Pages. The merged `decoy.bin` is also attached to each run as an artifact.

To try the page locally after `pio run`:

```sh
tools/build_site.sh _site && python3 -m http.server -d _site 8000   # open http://localhost:8000
```

## Build and flash

Requires [PlatformIO](https://platformio.org/) (VS Code extension or `pip install platformio`).

```sh
pio run                 # build
pio run -t upload       # flash over USB-C
pio device monitor      # serial log
```

> **Windows:** keep the project in a short path such as `C:\dev\cardputer-adv-fw`.
> Deep folders can exceed Windows' 260-character path limit and break the build.

If upload fails, hold **G0** while plugging in USB to enter download mode.

Libraries (fetched automatically): M5Cardputer ≥ 1.1.1 (needed for the ADV keyboard),
NimBLE-Arduino 1.4, IRremoteESP8266 2.9, on Arduino-ESP32 core 2.0.17 (`espressif32@6.9.0`).

## Hardware notes (verify on your ADV)

Pins are set in [`include/config.h`](include/config.h). They are the **original Cardputer's**
values and have **not** been verified on the ADV:

- SD: SCK 40, MISO 39, MOSI 14, CS 12
- IR LED: GPIO 44
- IR receiver (optional, for record/replay): GPIO 1 on the Grove port. Set `IR_RX_PIN` to `-1` if you have none.
- Display rotation: the M5GFX board default (`DISPLAY_ROTATION -1`). On a real ADV, v0.2.0 forced rotation `1` and the picture came out sideways. v0.2.1 keeps the default and is not yet confirmed on hardware.

The build assumes 8 MB flash and no PSRAM. Settings → About shows the real values on the device.

## Preview on a PC

`tools/preview` builds the firmware's UI code (`src/ui.cpp`, `src/launcher.cpp`) on Linux
against the same M5GFX fonts and renders the screens to PNG with sample data. The per-app
screens in `preview.cpp` mirror the drawing code in `src/apps/`.

```sh
pio run                          # once, to download M5GFX
sudo apt install libsdl2-dev     # headers only; no window is opened
tools/preview/build.sh           # writes tools/preview/out/*.ppm
# INTRO=1 tools/preview/obj/preview renders the boot animation and tour frames instead
python3 tools/preview/sheet.py tools/preview/out   # PNGs + contact sheet (needs Pillow)
```

## Project layout

```
include/config.h        pins, version
src/main.cpp            boot splash, home carousel loop, app table
src/launcher.cpp        carousel, boot animation, welcome tour (hardware-free)
src/ui.{h,cpp}          theme, components, icons, list view (hardware-free)
src/input.{h,cpp}       keyboard → navigation events, key repeat, key click
src/settings.{h,cpp}    persisted settings (NVS)
src/apps/*.cpp          WiFi, Bluetooth (+ AD inspector, SD log),
                        BLE beacon, IR, Files, QR, Torch, Clock, Settings
tools/preview/          PC renderer for screenshots
site/                   web installer page (GitHub Pages)
tools/build_site.sh     assembles the installer site; tools/merge_bin.sh makes the image
.github/workflows/      builds firmware and deploys the installer
```

## Adding an app

Write a `void app_foo()` that loops until `input::isBack(e)`, drawing with
`ui::background()`, `ui::statusBar()`, a `ui::List` and `ui::hints()`, then `ui::present()`.
Declare it in `src/app.h` and add a line to `kApps` in `src/main.cpp`.
