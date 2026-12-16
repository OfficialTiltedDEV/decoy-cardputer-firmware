// A single-beacon advertiser. It broadcasts ONE steady advertisement at a
#include <math.h>
// normal rate (~100 ms) so you can see how BLE advertising data is built and
// watch it turn up in the scanner. It is not a flood: one payload, one device
// identity, a standard interval.
#include <NimBLEDevice.h>
#include "../app.h"

using namespace ui;

namespace {
const uint16_t A = C::INDIGO;

// A fixed sample iBeacon UUID (nothing special, just a stable value to show).
const uint8_t kUuid[16] = {0xDE, 0xC0, 0x1A, 0xDE, 0x00, 0x00, 0x40, 0x00,
                           0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB};

enum class Kind { IBeacon, Eddystone, Named };

struct Info {
  String l1, l2, l3;  // three key/value lines shown while advertising
};

Info buildIBeacon(NimBLEAdvertisementData& data) {
  // Apple iBeacon manufacturer-specific data.
  std::vector<uint8_t> m;
  m.push_back(0x4C);
  m.push_back(0x00);           // company id: Apple
  m.push_back(0x02);
  m.push_back(0x15);           // iBeacon type + length (21 bytes follow)
  for (int i = 0; i < 16; ++i) m.push_back(kUuid[i]);
  m.push_back(0x00); m.push_back(0x01);   // major = 1
  m.push_back(0x00); m.push_back(0x07);   // minor = 7
  m.push_back(0xC5);                        // measured power: -59 dBm
  data.setFlags(0x06);
  data.setManufacturerData(std::string((char*)m.data(), m.size()));
  Info in;
  in.l1 = "UUID   DEC01ADE-0000-...34FB";
  in.l2 = "Major 1   Minor 7";
  in.l3 = "Power -59 dBm";
  return in;
}

Info buildEddystone(NimBLEAdvertisementData& data) {
  // Eddystone-URL frame in service data for UUID 0xFEAA.
  // URL scheme 0x03 = "https://www.", then "github" + 0x00 (.com/) suffix.
  const char* host = "github";
  std::string sd;
  sd.push_back(0x10);     // frame type: URL
  sd.push_back(0xEB);     // ranging data (tx power at 0 m)
  sd.push_back(0x03);     // url scheme prefix: https://www.
  sd += host;
  sd.push_back(0x07);     // ".com/" suffix code
  data.setFlags(0x06);
  data.setCompleteServices(NimBLEUUID((uint16_t)0xFEAA));
  data.setServiceData(NimBLEUUID((uint16_t)0xFEAA), sd);
  Info in;
  in.l1 = "Eddystone-URL";
  in.l2 = "https://www.github.com/";
  in.l3 = "Service 0xFEAA";
  return in;
}

Info buildNamed(NimBLEAdvertisementData& data) {
  data.setFlags(0x06);
  data.setName("Decoy-Beacon");
  Info in;
  in.l1 = "Name   Decoy-Beacon";
  in.l2 = "Flags  0x06 (LE general)";
  in.l3 = "Connectable: no";
  return in;
}

void broadcast(Kind kind, const char* title) {
  NimBLEDevice::init("Decoy-Beacon");
  NimBLEDevice::setPower(ESP_PWR_LVL_P3);
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  NimBLEAdvertisementData data;
  Info info;
  switch (kind) {
    case Kind::IBeacon: info = buildIBeacon(data); break;
    case Kind::Eddystone: info = buildEddystone(data); break;
    default: info = buildNamed(data); break;
  }
  adv->setAdvertisementData(data);
  adv->setMinInterval(0xA0);   // 160 * 0.625 ms = 100 ms
  adv->setMaxInterval(0xC0);   // 192 * 0.625 ms = 120 ms
  bool on = false;
  adv->start();
  on = true;

  uint32_t sent0 = millis();
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) break;
    if (e.k == K::Ok) {
      if (on) adv->stop();
      else { adv->start(); sent0 = millis(); }
      on = !on;
      toast(on ? "Advertising" : "Stopped", on ? C::GOOD : C::WARN);
    }

    background();
    statusBar(title, A, on ? "ON AIR" : nullptr);
    int cx = W / 2, cy = TOP + 28;
    if (on) {
      // gentle outward pulses to show it is transmitting at a steady rate
      for (int i = 0; i < 3; ++i) {
        float p = fmodf((millis() - sent0) / 1200.0f + i / 3.0f, 1.0f);
        int r = 10 + (int)(26 * p);
        cv.fillArc(cx, cy, r - 2, r, 0, 360, blend(C::BG2, A, (uint8_t)(150 * (1 - p))));
      }
      cv.fillSmoothCircle(cx, cy, 11, A);
      icon(Icon::Bluetooth, cx, cy, 6, C::BG, A);
    } else {
      cv.fillSmoothCircle(cx, cy, 11, C::SURFACE_HI);
      icon(Icon::Bluetooth, cx, cy, 6, C::TEXT_FAINT, C::SURFACE_HI);
    }
    // details card
    int y = cy + 26;
    cv.fillSmoothRoundRect(10, y, W - 20, 50, 8, C::SURFACE);
    const String* lines[] = {&info.l1, &info.l2, &info.l3};
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_left);
    for (int i = 0; i < 3; ++i) {
      cv.setTextColor(i == 0 ? C::TEXT : C::TEXT_DIM);
      cv.drawString(ellipsize(*lines[i], W - 32), 18, y + 6 + i * 13);
    }
    hints({{"OK", on ? "stop" : "start"}, {"ESC", "back"}});
    present();
    delay(16);
  }
  adv->stop();
  NimBLEDevice::deinit(true);
}
}  // namespace

void app_beacon() {
  struct Item { Icon ic; const char* title; const char* sub; Kind kind; };
  const Item items[] = {
      {Icon::Bluetooth, "iBeacon", "Apple-style UUID beacon", Kind::IBeacon},
      {Icon::Hex, "Eddystone URL", "Broadcast a web link", Kind::Eddystone},
      {Icon::FileText, "Named node", "A plain named advertiser", Kind::Named},
  };
  List list;
  list.accent = A;
  list.count = 3;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Ok) broadcast(items[list.sel].kind, items[list.sel].title);
    background();
    statusBar("BLE Beacon", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      row(x, y, w, h, sel, items[i].ic, A, items[i].title, items[i].sub, sel ? ">" : "", A);
    });
    hints({{"\x18\x19", "move"}, {"OK", "broadcast"}, {"ESC", "home"}});
    present();
    delay(16);
  }
}
