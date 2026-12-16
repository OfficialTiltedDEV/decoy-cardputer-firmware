#include <M5Cardputer.h>
#include <WiFi.h>
#include <esp_mac.h>
#include "../app.h"
#include "../settings.h"
#include "../../include/config.h"

using namespace ui;

namespace {
const uint16_t A = C::EMERALD;

bool confirm(const char* title, const char* msg, uint16_t accent) {
  int choice = 0;  // 0 = cancel, 1 = confirm
  float px = -1;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return false;
    if (e.k == K::Left || e.k == K::Right || e.k == K::Tab) choice ^= 1;
    if (e.k == K::Ok) return choice == 1;
    background();
    statusBar("Settings", A);
    int x = 22, y = TOP + 8, w = W - 44, h = 92;
    cv.fillSmoothRoundRect(x, y, w, h, 12, C::BORDER);
    cv.fillSmoothRoundRect(x + 1, y + 1, w - 2, h - 2, 11, C::SURFACE);
    uint16_t bub = blend(C::SURFACE, accent, 60);
    cv.fillSmoothCircle(x + 20, y + 20, 11, bub);
    icon(Icon::Power, x + 20, y + 20, 6, accent, bub);
    cv.setFont(&fonts::FreeSansBold9pt7b);
    cv.setTextDatum(middle_left);
    cv.setTextColor(C::TEXT);
    cv.drawString(title, x + 38, y + 20);
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_left);
    cv.setTextColor(C::TEXT_DIM);
    cv.drawString(msg, x + 12, y + 40);
    int bw = (w - 30) / 2, by = y + h - 28;
    float target = x + 10 + choice * (bw + 10);
    px = px < 0 ? target : ease(px, target, 0.45f);
    cv.fillSmoothRoundRect(x + 10, by, bw, 20, 10, C::SURFACE_HI);
    cv.fillSmoothRoundRect(x + 20 + bw, by, bw, 20, 10, C::SURFACE_HI);
    cv.fillSmoothRoundRect((int)px, by, bw, 20, 10, choice ? accent : C::TEXT_DIM);
    cv.setFont(&fonts::DejaVu12);
    cv.setTextDatum(middle_center);
    cv.setTextColor(choice == 0 ? C::BG : C::TEXT_DIM);
    cv.drawString("Cancel", x + 10 + bw / 2, by + 10);
    cv.setTextColor(choice == 1 ? C::BG : C::TEXT_DIM);
    cv.drawString("Reboot", x + 20 + bw + bw / 2, by + 10);
    hints({{"\x11\x10", "choose"}, {"OK", "confirm"}, {"ESC", "cancel"}});
    present();
    delay(16);
  }
}

void about() {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char macs[20];
  snprintf(macs, sizeof macs, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  List list;
  list.accent = A;
  list.rowH = 17;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e) || e.k == K::Ok) return;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    uint32_t up = millis() / 1000;
    char upt[24];
    snprintf(upt, sizeof upt, "%luh %02lum %02lus", (unsigned long)(up / 3600), (unsigned long)(up / 60 % 60),
             (unsigned long)(up % 60));
    int mv = M5Cardputer.Power.getBatteryVoltage();
    struct KV { const char* k; String v; } kv[] = {
        {"Firmware", String(FW_NAME " " FW_VERSION)},
        {"Chip", String(ESP.getChipModel()) + " rev " + ESP.getChipRevision()},
        {"CPU", String(ESP.getChipCores()) + " cores @ " + ESP.getCpuFreqMHz() + " MHz"},
        {"Flash", String(ESP.getFlashChipSize() / (1024 * 1024)) + " MB"},
        {"PSRAM", ESP.getPsramSize() ? String(ESP.getPsramSize() / (1024 * 1024)) + " MB" : String("none")},
        {"Free heap", String(ESP.getFreeHeap() / 1024) + " KB"},
        {"Battery", battery >= 0 ? String(battery) + "%  \xf8  " + String(mv / 1000.0f, 2) + " V" : String("-")},
        {"MAC", String(macs)},
        {"Uptime", String(upt)},
        {"SDK", String(ESP.getSdkVersion())},
    };
    list.count = sizeof(kv) / sizeof(kv[0]);
    background();
    statusBar("About", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      cv.setFont(&fonts::Font0);
      cv.setTextDatum(middle_left);
      cv.setTextColor(sel ? A : C::TEXT_FAINT);
      cv.drawString(kv[i].k, x + 12, y + h / 2);
      cv.setTextDatum(middle_right);
      cv.setTextColor(C::TEXT);
      cv.drawString(ellipsize(kv[i].v, w - 80), x + w - 8, y + h / 2);
    });
    hints({{"\x18\x19", "scroll"}, {"ESC", "back"}});
    present();
    delay(16);
  }
}
}  // namespace

void app_settings() {
  auto& s = settings::get();
  List list;
  list.accent = A;
  list.count = 5;
  bool dirty = false;
  float sliderV = s.brightness / 255.0f;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) break;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    int dir = e.k == K::Left ? -1 : e.k == K::Right ? 1 : 0;
    if (list.sel == 0 && dir) {
      int b = s.brightness + dir * 16;
      s.brightness = b < 16 ? 16 : b > 255 ? 255 : b;
      settings::applyBrightness();
      dirty = true;
    }
    if (list.sel == 1 && (dir || e.k == K::Ok)) {
      s.keySound = !s.keySound;
      dirty = true;
    }
    if (e.k == K::Ok && list.sel == 2) about();
    if (e.k == K::Ok && list.sel == 3) run_intro();
    if (e.k == K::Ok && list.sel == 4) {
      if (dirty) settings::save();
      if (confirm("Reboot?", "The device will restart now.", C::BAD)) ESP.restart();
    }
    sliderV = ease(sliderV * 100, s.brightness / 2.55f, 0.4f) / 100;

    background();
    statusBar("Settings", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      switch (i) {
        case 0:
          row(x, y, w, h, sel, Icon::Sun, A, "Brightness", String(s.brightness * 100 / 255) + "%", "", 0, 74);
          slider(x + w - 76, y + h / 2 - 4, 66, sliderV, A);
          break;
        case 1:
          row(x, y, w, h, sel, Icon::Speaker, A, "Key sound", s.keySound ? "Click on every key" : "Silent", "", 0, 34);
          toggle(x + w - 30, y + h / 2 - 6, s.keySound, A);
          break;
        case 2:
          row(x, y, w, h, sel, Icon::Info, A, "About", "Chip, memory, battery", sel ? ">" : "", A);
          break;
        case 3:
          row(x, y, w, h, sel, Icon::Play, A, "Welcome tour", "Replay the intro", sel ? ">" : "", A);
          break;
        case 4:
          row(x, y, w, h, sel, Icon::Power, C::BAD, "Reboot", "Restart the device", sel ? ">" : "", C::BAD);
          break;
      }
    });
    if (list.sel == 0) hints({{"\x18\x19", "move"}, {"\x11\x10", "adjust"}, {"ESC", "save & home"}});
    else if (list.sel == 1) hints({{"\x18\x19", "move"}, {"OK", "toggle"}, {"ESC", "save & home"}});
    else hints({{"\x18\x19", "move"}, {"OK", "open"}, {"ESC", "save & home"}});
    present();
    delay(16);
  }
  if (dirty) settings::save();
}
