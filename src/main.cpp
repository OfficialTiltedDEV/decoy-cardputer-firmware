// Decoy: a menu-driven multitool for the M5Stack Cardputer ADV.
#include <M5Cardputer.h>
#include "../include/config.h"
#include "app.h"
#include "launcher.h"
#include "settings.h"

static const App kApps[] = {
    {"WiFi", "Scan nearby networks", Icon::Wifi, C::CYAN, app_wifi},
    {"Bluetooth", "Discover BLE devices", Icon::Bluetooth, C::INDIGO, app_ble},
    {"BLE Beacon", "Broadcast one test beacon", Icon::Bluetooth, C::INDIGO, app_beacon},
    {"IR Remote", "TV power, hex codes, replay", Icon::Remote, C::ROSE, app_ir},
    {"Files", "Browse SD card & flash", Icon::Folder, C::AMBER, app_files},
    {"QR Code", "Make a QR from text or a URL", Icon::Qr, C::INDIGO, app_qr},
    {"Torch", "Turn the screen into a light", Icon::Sun, C::AMBER, app_torch},
    {"Clock", "Clock and stopwatch", Icon::Clock, C::EMERALD, app_clock},
    {"Settings", "Display, sound, device info", Icon::Gear, C::EMERALD, app_settings},
};
static constexpr int kNumApps = sizeof(kApps) / sizeof(kApps[0]);

namespace sys {
void frame() {
  static uint32_t last = 0;
  if (last == 0 || millis() - last > 5000) {
    last = millis();
    ui::battery = M5Cardputer.Power.getBatteryLevel();
    if (ui::battery > 100) ui::battery = 100;
    ui::charging = M5Cardputer.Power.isCharging() == m5::Power_Class::is_charging;
  }
}
}  // namespace sys

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  auto& lcd = M5Cardputer.Display;
#if DISPLAY_ROTATION >= 0
  lcd.setRotation(DISPLAY_ROTATION);
#endif
  // The UI is drawn for a 240x135 landscape screen. If the panel reports
  // portrait, turn it a quarter so the frame isn't drawn sideways.
  if (lcd.width() < lcd.height()) lcd.setRotation((lcd.getRotation() + 3) & 3);
  settings::load();
  settings::applyBrightness();
  M5Cardputer.Speaker.setVolume(60);
  ui::init(&M5Cardputer.Display);
  input::begin();
  sys::frame();

  // boot animation, held briefly on the last frame (any key skips)
  const uint32_t kIntroMs = 2400, kHoldMs = 500;
  uint32_t t0 = millis();
  while (millis() - t0 < kIntroMs + kHoldMs) {
    float t = (millis() - t0) / (float)kIntroMs;
    drawSplash(t > 1 ? 1 : t);
    ui::present();
    if (input::poll().k != K::None) break;
    delay(10);
  }

  if (!settings::get().introDone) run_intro();
}

void run_intro() {
  int page = 0;
  float slide = 0;
  uint32_t t0 = millis();
  while (true) {
    sys::frame();
    Ev e = input::poll();
    int dir = 0;
    if (e.k == K::Ok || e.k == K::Right || e.k == K::Down || e.k == K::Tab) dir = 1;
    if (e.k == K::Left || e.k == K::Up) dir = -1;
    if (input::isBack(e) || (dir == 1 && page == kIntroPages - 1)) break;
    if (dir && page + dir >= 0 && page + dir < kIntroPages) {
      page += dir;
      slide = dir * 60.0f;  // new page slides in from that side
    }
    slide = ui::ease(slide, 0, 0.3f);
    drawIntro(kApps, kNumApps, page, slide, millis() - t0);
    ui::present();
    delay(12);
  }
  if (!settings::get().introDone) {
    settings::get().introDone = true;
    settings::save();
  }
}

void loop() {
  static int target = 0;
  static float pos = 0;
  sys::frame();
  Ev e = input::poll();
  switch (e.k) {
    case K::Left: case K::Up: --target; break;
    case K::Right: case K::Down: case K::Tab: ++target; break;
    case K::Char:
      if (e.c >= '1' && e.c < '1' + kNumApps) {
        int want = e.c - '1';
        int curIdx = ((target % kNumApps) + kNumApps) % kNumApps;
        target += want - curIdx;
      }
      break;
    case K::Ok: {
      pos = target;
      const App& a = kApps[((target % kNumApps) + kNumApps) % kNumApps];
      a.run();
      break;
    }
    default: break;
  }
  pos = ui::ease(pos * 100, target * 100.0f, 0.3f) / 100;
  drawLauncher(kApps, kNumApps, pos);
  ui::present();
  delay(12);
}
