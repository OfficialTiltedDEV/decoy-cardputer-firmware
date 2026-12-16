#include <NimBLEDevice.h>
#include <vector>
#include <algorithm>
#include "../app.h"

using namespace ui;

namespace {
struct Dev {
  String addr, name;
  int rssi;
  int txPower;      // -128 = unknown
  uint16_t company; // 0xFFFF = unknown
  bool connectable;
  int services;
  uint32_t seen;
};

const char* companyName(uint16_t id) {
  switch (id) {
    case 0x004C: return "Apple";
    case 0x0006: return "Microsoft";
    case 0x0075: return "Samsung";
    case 0x00E0: return "Google";
    case 0x0087: return "Garmin";
    case 0x038F: return "Xiaomi";
    case 0x0059: return "Nordic";
    case 0x000F: return "Broadcom";
    case 0x02E5: return "Espressif";
    case 0x0499: return "Ruuvi";
    case 0x0171: return "Amazon";
    case 0x012D: return "Sony";
    case 0x0002: return "Intel";
    case 0x000D: return "Texas Instr.";
    case 0x000A: return "Qualcomm";
    case 0x009E: return "Bose";
    case 0x00C4: return "LG";
    case 0x027D: return "Huawei";
    default: return nullptr;
  }
}

std::vector<Dev> g_devs;
SemaphoreHandle_t g_lock = nullptr;

class ScanCB : public NimBLEAdvertisedDeviceCallbacks {
  void onResult(NimBLEAdvertisedDevice* d) override {
    Dev v;
    v.addr = d->getAddress().toString().c_str();
    v.name = d->haveName() ? d->getName().c_str() : "";
    v.rssi = d->getRSSI();
    v.txPower = d->haveTXPower() ? d->getTXPower() : -128;
    v.company = 0xFFFF;
    if (d->haveManufacturerData()) {
      std::string m = d->getManufacturerData();
      if (m.size() >= 2) v.company = (uint8_t)m[0] | ((uint8_t)m[1] << 8);
    }
    v.connectable = d->isConnectable();
    v.services = d->getServiceUUIDCount();
    v.seen = millis();
    if (xSemaphoreTake(g_lock, pdMS_TO_TICKS(5)) != pdTRUE) return;
    bool found = false;
    for (auto& e : g_devs) {
      if (e.addr == v.addr) {
        if (v.name.length() == 0) v.name = e.name;  // keep a name seen earlier
        if (v.company == 0xFFFF) v.company = e.company;
        e = v;
        found = true;
        break;
      }
    }
    if (!found && g_devs.size() < 120) g_devs.push_back(v);
    xSemaphoreGive(g_lock);
  }
};
ScanCB g_cb;

String devTitle(const Dev& d) {
  if (d.name.length()) return d.name;
  const char* c = companyName(d.company);
  return c ? String(c) + " device" : String("Unknown");
}

void detail(const Dev& d) {
  const uint16_t A = C::INDIGO;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e) || e.k == K::Ok) return;
    background();
    statusBar("Device", A);
    int cx = 44, cy = 68;
    progressRing(cx, cy, 30, rssiPercent(d.rssi) / 100.0f, rssiColor(d.rssi), 5);
    cv.setFont(&fonts::FreeSansBold9pt7b);
    cv.setTextDatum(middle_center);
    cv.setTextColor(C::TEXT);
    cv.drawString(String(d.rssi), cx, cy - 3);
    cv.setFont(&fonts::Font0);
    cv.setTextColor(C::TEXT_DIM);
    cv.drawString("dBm", cx, cy + 10);

    int x = 80;
    cv.setFont(&fonts::DejaVu12);
    cv.setTextDatum(top_left);
    cv.setTextColor(C::TEXT);
    cv.drawString(ellipsize(devTitle(d), W - x - 6), x, TOP + 6);
    const char* comp = companyName(d.company);
    char cid[16];
    snprintf(cid, sizeof cid, "0x%04X", d.company);
    struct KV { const char* k; String v; } kv[] = {
        {"Address", d.addr},
        {"Maker", comp ? String(comp) : d.company == 0xFFFF ? String("-") : String(cid)},
        {"TX power", d.txPower == -128 ? String("-") : String(d.txPower) + " dBm"},
        {"Type", String(d.connectable ? "Connectable" : "Beacon") + SEP + d.services + " svc"},
    };
    for (int i = 0; i < 4; ++i) {
      int y = TOP + 26 + i * 18;
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString(kv[i].k, x, y);
      cv.setTextColor(C::TEXT);
      cv.drawString(ellipsize(kv[i].v, W - x - 52), x + 52, y);
      if (i < 3) cv.drawFastHLine(x, y + 12, W - x - 8, C::SURFACE);
    }
    hints({{"ESC", "back"}});
    present();
    delay(16);
  }
}
}  // namespace

void app_ble() {
  const uint16_t A = C::INDIGO;
  if (!g_lock) g_lock = xSemaphoreCreateMutex();
  g_devs.clear();
  NimBLEDevice::init("");
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(&g_cb, true);
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(90);
  scan->start(0, nullptr, false);  // continuous until stopped
  bool running = true;

  List list;
  list.accent = A;
  std::vector<Dev> view;
  uint32_t lastCopy = 0;
  String selAddr;

  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) break;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Left) list.page(-1);
    if (e.k == K::Right) list.page(1);
    if (e.k == K::Ok && !view.empty()) detail(view[list.sel]);
    if (e.k == K::Char && (e.c == 'p' || e.c == 'P' || e.c == ' ')) {
      if (running) scan->stop();
      else scan->start(0, nullptr, true);
      running = !running;
      toast(running ? "Scanning resumed" : "Scan paused", running ? C::GOOD : C::WARN);
    }
    if (e.k == K::Char && (e.c == 'c' || e.c == 'C')) {
      xSemaphoreTake(g_lock, portMAX_DELAY);
      g_devs.clear();
      xSemaphoreGive(g_lock);
      scan->clearResults();
      toast("Cleared");
    }

    // copy + sort twice a second so the list doesn't jump around constantly
    if (millis() - lastCopy > 500) {
      lastCopy = millis();
      if (!view.empty() && list.sel < (int)view.size()) selAddr = view[list.sel].addr;
      xSemaphoreTake(g_lock, portMAX_DELAY);
      view = g_devs;
      xSemaphoreGive(g_lock);
      std::sort(view.begin(), view.end(), [](const Dev& a, const Dev& b) { return a.rssi > b.rssi; });
      list.count = view.size();
      for (size_t i = 0; i < view.size(); ++i)
        if (view[i].addr == selAddr) { list.sel = i; break; }
      list.clamp();
    }

    background();
    char badge[12];
    snprintf(badge, sizeof badge, "%d", (int)view.size());
    statusBar("Bluetooth", A, view.empty() ? nullptr : badge);
    if (running) busy(A);
    else chip(W - 66, 4, "PAUSED", C::WARN, blend(C::BG, C::WARN, 50));

    if (view.empty()) {
      int cy = (TOP + BOTTOM) / 2 - 6;
      if (running) {
        spinner(W / 2, cy, 16, A, 3);
        icon(Icon::Bluetooth, W / 2, cy, 7, A, C::BG2);
        cv.setFont(&fonts::DejaVu12);
        cv.setTextDatum(top_center);
        cv.setTextColor(C::TEXT);
        cv.drawString("Listening for devices", W / 2, cy + 24);
      } else {
        emptyState(Icon::Bluetooth, "Scan paused", "press P to resume", A);
      }
    } else {
      list.draw([&](int i, int x, int y, int w, int h, bool sel) {
        const Dev& d = view[i];
        const char* comp = companyName(d.company);
        String sub = comp ? String(comp) + SEP + d.addr : d.addr;
        bool stale = millis() - d.seen > 10000;
        row(x, y, w, h, sel, Icon::Bluetooth, stale ? C::TEXT_FAINT : A, devTitle(d), sub, "", 0, 26);
        signalBars(x + w - 22, y + 4, d.rssi, stale ? C::TEXT_FAINT : rssiColor(d.rssi));
        cv.setFont(&fonts::Font0);
        cv.setTextDatum(top_right);
        cv.setTextColor(C::TEXT_FAINT);
        cv.drawString(String(d.rssi), x + w - 7, y + 15);
      });
    }
    hints({{"\x18\x19", "move"}, {"OK", "info"}, {"P", running ? "pause" : "resume"}, {"C", "clear"}});
    present();
    delay(16);
  }
  scan->stop();
  scan->setAdvertisedDeviceCallbacks(nullptr);
  NimBLEDevice::deinit(true);
}
