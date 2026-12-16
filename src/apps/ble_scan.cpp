#include <NimBLEDevice.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <vector>
#include <algorithm>
#include "../app.h"
#include "../../include/config.h"

using namespace ui;

namespace {
struct Dev {
  String addr, name;
  int rssi;
  int txPower;      // -128 = unknown
  uint16_t company; // 0xFFFF = unknown
  bool connectable;
  int services;
  uint8_t advType;
  uint32_t seen;
  std::vector<uint8_t> payload;   // raw advertising data, for the inspector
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
    v.advType = d->getAdvType();
    v.seen = millis();
    uint8_t* pl = d->getPayload();
    size_t pn = d->getPayloadLength();
    if (pl && pn) v.payload.assign(pl, pl + pn);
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

// Human name for an AD (advertising data) type, per the Bluetooth
// "Generic Access Profile" assigned numbers. Used by the inspector.
const char* adTypeName(uint8_t t) {
  switch (t) {
    case 0x01: return "Flags";
    case 0x02: return "16-bit UUIDs (partial)";
    case 0x03: return "16-bit UUIDs";
    case 0x04: return "32-bit UUIDs (partial)";
    case 0x05: return "32-bit UUIDs";
    case 0x06: return "128-bit UUIDs (partial)";
    case 0x07: return "128-bit UUIDs";
    case 0x08: return "Short name";
    case 0x09: return "Complete name";
    case 0x0A: return "TX power level";
    case 0x12: return "Conn interval range";
    case 0x16: return "Service data (16-bit)";
    case 0x19: return "Appearance";
    case 0x1B: return "LE device address";
    case 0x20: return "Service data (32-bit)";
    case 0x21: return "Service data (128-bit)";
    case 0xFF: return "Manufacturer data";
    default: return "Type";
  }
}

String hexBytes(const uint8_t* p, int n, int maxShown = 16) {
  String s;
  char b[4];
  for (int i = 0; i < n && i < maxShown; ++i) {
    snprintf(b, sizeof b, "%02X", p[i]);
    s += b;
    if (i + 1 < n && i + 1 < maxShown) s += ' ';
  }
  if (n > maxShown) s += " ...";
  return s;
}

// Break the raw advertising payload into its [len][type][value] structures
// and show them in a scrollable list. This is the "packet inspector".
void inspect(const Dev& d) {
  const uint16_t A = C::CYAN;
  // pre-parse into lines so scrolling is cheap
  struct Field { uint8_t type; String value; };
  std::vector<Field> fields;
  const auto& p = d.payload;
  for (size_t i = 0; i < p.size();) {
    uint8_t len = p[i];
    if (len == 0 || i + 1 + len > p.size() + 0) {
      if (len == 0) break;
    }
    if (i + 1 >= p.size()) break;
    uint8_t type = p[i + 1];
    int vlen = (int)len - 1;
    if (vlen < 0) vlen = 0;
    const uint8_t* v = &p[i + 2];
    int avail = (int)p.size() - (int)(i + 2);
    if (vlen > avail) vlen = avail;
    Field f;
    f.type = type;
    if (type == 0x09 || type == 0x08) {
      String s;
      for (int k = 0; k < vlen; ++k) s += (char)(v[k] >= 32 && v[k] < 127 ? v[k] : '.');
      f.value = String("\"") + s + "\"";
    } else if (type == 0x01 && vlen >= 1) {
      char b[8];
      snprintf(b, sizeof b, "0x%02X", v[0]);
      f.value = b;
    } else if (type == 0x0A && vlen >= 1) {
      f.value = String((int8_t)v[0]) + " dBm";
    } else if (type == 0xFF && vlen >= 2) {
      uint16_t cc = v[0] | (v[1] << 8);
      const char* cn = companyName(cc);
      char b[8];
      snprintf(b, sizeof b, "0x%04X", cc);
      f.value = String(cn ? cn : b) + "  " + hexBytes(v + 2, vlen - 2, 10);
    } else {
      f.value = hexBytes(v, vlen);
    }
    fields.push_back(f);
    i += 1 + len;
  }

  int top = 0;
  const int rowH = 22;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e) || e.k == K::Ok) return;
    int vis = (BOTTOM - TOP - 4) / rowH;
    int maxTop = (int)fields.size() - vis;
    if (maxTop < 0) maxTop = 0;
    if (e.k == K::Down && top < maxTop) top++;
    if (e.k == K::Up && top > 0) top--;

    background();
    char badge[12];
    snprintf(badge, sizeof badge, "%d B", (int)d.payload.size());
    statusBar("Raw AD", A, badge);
    if (fields.empty()) {
      emptyState(Icon::Hex, "No advertising data", "nothing to decode", A);
    } else {
      for (int i = top; i < (int)fields.size() && i < top + vis; ++i) {
        int y = TOP + 3 + (i - top) * rowH;
        cv.fillSmoothRoundRect(3, y, W - 10, rowH - 2, 6, C::SURFACE);
        char tb[6];
        snprintf(tb, sizeof tb, "%02X", fields[i].type);
        chip(8, y + 2, tb, C::BG, A);
        cv.setFont(&fonts::Font0);
        cv.setTextDatum(top_left);
        cv.setTextColor(C::TEXT_DIM);
        cv.drawString(adTypeName(fields[i].type), 30, y + 3);
        cv.setFont(&fonts::DejaVu12);
        cv.setTextColor(C::TEXT);
        cv.drawString(ellipsize(fields[i].value, W - 40), 30, y + 11);
      }
      if ((int)fields.size() > vis) {
        int trackH = BOTTOM - TOP - 6;
        int th = trackH * vis / (int)fields.size();
        if (th < 8) th = 8;
        int ty = TOP + 3 + (maxTop ? (trackH - th) * top / maxTop : 0);
        cv.fillSmoothRoundRect(W - 5, TOP + 3, 3, trackH, 1, C::SURFACE);
        cv.fillSmoothRoundRect(W - 5, ty, 3, th, 1, A);
      }
    }
    hints({{"\x18\x19", "scroll"}, {"OK", "back"}});
    present();
    delay(16);
  }
}

void detail(const Dev& d) {
  const uint16_t A = C::INDIGO;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Ok || (e.k == K::Char && (e.c == 'i' || e.c == 'I'))) { inspect(d); continue; }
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
    hints({{"OK", "inspect AD"}, {"ESC", "back"}});
    present();
    delay(16);
  }
}

// ---------------------------------------------------------------- SD logging
SPIClass g_logSpi(HSPI);
File g_logFile;
bool g_logging = false;
std::vector<String> g_logged;   // addresses already written this session

bool logStart() {
  g_logSpi.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  if (!SD.begin(SD_CS_PIN, g_logSpi, 25000000)) return false;
  if (!SD.exists("/decoy")) SD.mkdir("/decoy");
  // pick a fresh file name
  char path[32];
  int n = 0;
  do {
    snprintf(path, sizeof path, "/decoy/ble_%03d.csv", n++);
  } while (SD.exists(path) && n < 1000);
  g_logFile = SD.open(path, FILE_WRITE);
  if (!g_logFile) { SD.end(); return false; }
  g_logFile.println("ms,address,name,rssi,company,connectable,adv_type");
  g_logFile.flush();
  g_logged.clear();
  g_logging = true;
  return true;
}

void logStop() {
  if (g_logFile) g_logFile.close();
  if (g_logging) SD.end();
  g_logging = false;
}

void logDevice(const Dev& d) {
  if (!g_logging || !g_logFile) return;
  for (const auto& a : g_logged) if (a == d.addr) return;  // first sighting only
  g_logged.push_back(d.addr);
  String name = d.name;
  name.replace(',', ' ');  // keep the CSV intact
  char comp[8];
  snprintf(comp, sizeof comp, "0x%04X", d.company);
  g_logFile.printf("%lu,%s,%s,%d,%s,%d,%u\n", (unsigned long)d.seen, d.addr.c_str(), name.c_str(),
                   d.rssi, d.company == 0xFFFF ? "-" : comp, d.connectable ? 1 : 0, d.advType);
  g_logFile.flush();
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
    if (e.k == K::Char && (e.c == 'l' || e.c == 'L')) {
      if (g_logging) { logStop(); toast("Log saved to SD", C::GOOD); }
      else if (logStart()) toast("Logging to SD", C::GOOD);
      else toast("No SD card", C::BAD);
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
      if (g_logging) for (const auto& d : view) logDevice(d);
    }

    background();
    char badge[12];
    snprintf(badge, sizeof badge, "%d", (int)view.size());
    statusBar("Bluetooth", A, view.empty() ? nullptr : badge);
    if (running) busy(A);
    else chip(W - 66, 4, "PAUSED", C::WARN, blend(C::BG, C::WARN, 50));
    if (g_logging) {
      int cw = chip(W - 108, 4, "REC", C::BG, C::BAD) ;
      cv.fillSmoothCircle(W - 108 - 6, 9, 2, C::BAD);
      (void)cw;
    }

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
    hints({{"\x18\x19", "move"}, {"OK", "info"}, {"P", running ? "pause" : "resume"},
           {"L", g_logging ? "stop log" : "log SD"}});
    present();
    delay(16);
  }
  if (g_logging) logStop();
  scan->stop();
  scan->setAdvertisedDeviceCallbacks(nullptr);
  NimBLEDevice::deinit(true);
}
