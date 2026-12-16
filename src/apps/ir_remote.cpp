#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRrecv.h>
#include <IRutils.h>
#include <vector>
#include <functional>
#include "../app.h"
#include "../../include/config.h"

using namespace ui;

namespace {
const uint16_t A = C::ROSE;
IRsend g_ir(IR_TX_PIN);

struct TvCode {
  const char* brand;
  decode_type_t proto;
  uint64_t value;
  uint16_t bits;
};
// Power toggle codes for your own TVs.
const TvCode kTv[] = {
    {"Samsung", SAMSUNG, 0xE0E040BF, 32},
    {"LG", NEC, 0x20DF10EF, 32},
    {"Sony", SONY, 0xA90, 12},
    {"Panasonic", PANASONIC, 0x40040100BCBDULL, 48},
    {"Toshiba", NEC, 0x02FD48B7, 32},
    {"Philips", RC5, 0x0C, 12},
};
constexpr int kTvN = sizeof(kTv) / sizeof(kTv[0]);

void sendTv(const TvCode& c) {
  if (c.proto == RC5) g_ir.sendRC5(g_ir.encodeRC5(0x00, (uint8_t)c.value), kRC5Bits);
  else if (c.proto == SONY) g_ir.sendSony(c.value, c.bits, 2);
  else g_ir.send(c.proto, c.value, c.bits);
}

void drawCheck(int cx, int cy, uint16_t c) {
  cv.drawWideLine(cx - 7, cy, cx - 2, cy + 5, 1.6f, c);
  cv.drawWideLine(cx - 2, cy + 5, cx + 8, cy - 6, 1.6f, c);
}

// Animated "transmitting" screen. Fires `fn` once, then shows a check mark.
void transmit(const char* title, const String& sub, const std::function<void()>& fn) {
  uint32_t t0 = millis();
  bool sent = false;
  while (millis() - t0 < 900) {
    sys::frame();
    input::poll();
    float t = (millis() - t0) / 420.0f;
    background();
    statusBar("IR Remote", A);
    int cx = W / 2, cy = 58;
    // ripples
    for (int i = 0; i < 3; ++i) {
      float p = fmodf((millis() - t0) / 600.0f + i / 3.0f, 1.0f);
      int r = 22 + (int)(22 * p);
      cv.fillArc(cx, cy, r - 1, r, 0, 360, blend(C::BG2, A, (uint8_t)(150 * (1 - p))));
    }
    progressRing(cx, cy, 20, t, A, 4);
    uint16_t inner = blend(C::BG2, A, 40);
    cv.fillSmoothCircle(cx, cy, 15, inner);
    if (t >= 1) drawCheck(cx, cy, C::TEXT);
    else icon(Icon::Remote, cx, cy, 7, A, inner);
    cv.setFont(&fonts::DejaVu12);
    cv.setTextDatum(top_center);
    cv.setTextColor(C::TEXT);
    cv.drawString(t >= 1 ? "Sent" : title, cx, cy + 32);
    cv.setFont(&fonts::Font0);
    cv.setTextColor(C::TEXT_DIM);
    cv.drawString(sub, cx, cy + 48);
    present();
    if (!sent) { fn(); sent = true; }
    delay(12);
  }
}

void tvPower() {
  List list;
  list.accent = A;
  list.count = kTvN;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Ok) {
      const TvCode& c = kTv[list.sel];
      transmit(c.brand, typeToString(c.proto) + " " + uint64ToString(c.value, 16), [&] { sendTv(c); });
    }
    background();
    statusBar("TV Power", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      const TvCode& c = kTv[i];
      row(x, y, w, h, sel, Icon::Tv, A, c.brand, typeToString(c.proto) + SEP "0x" + uint64ToString(c.value, 16),
          sel ? "SEND" : "", A);
    });
    hints({{"\x18\x19", "move"}, {"OK", "send"}, {"ESC", "back"}});
    present();
    delay(16);
  }
}

void sendAll() {
  for (int i = 0; i < kTvN; ++i) {
    uint32_t t0 = millis();
    sendTv(kTv[i]);
    while (millis() - t0 < 450) {
      sys::frame();
      Ev e = input::poll();
      if (input::isBack(e)) { toast("Stopped", C::WARN); return; }
      float p = (i + (millis() - t0) / 450.0f) / kTvN;
      background();
      statusBar("Send all", A);
      int cx = 60, cy = 68;
      progressRing(cx, cy, 32, p, A, 6);
      cv.setFont(&fonts::FreeSansBold9pt7b);
      cv.setTextDatum(middle_center);
      cv.setTextColor(C::TEXT);
      cv.drawString(String((int)(p * 100)) + "%", cx, cy);
      cv.setTextDatum(top_left);
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString("NOW SENDING", 112, 40);
      cv.setFont(&fonts::FreeSansBold9pt7b);
      cv.setTextColor(C::TEXT);
      cv.drawString(kTv[i].brand, 112, 52);
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_DIM);
      cv.drawString(String(i + 1) + " of " + kTvN + SEP + typeToString(kTv[i].proto), 112, 76);
      bar(112, 90, 112, 4, p, A);
      hints({{"ESC", "stop"}});
      present();
      delay(12);
    }
  }
  toast("All codes sent", C::GOOD);
}

void customCode() {
  struct P { const char* name; decode_type_t t; } protos[] = {
      {"NEC", NEC}, {"Samsung", SAMSUNG}, {"Sony", SONY}, {"LG", LG}};
  const int np = 4;
  int pi = 0;
  float pillX = -1;
  String hex;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (e.k == K::Back || (e.k == K::Del && hex.length() == 0 && !e.repeat)) return;
    if (e.k == K::Del && hex.length()) hex.remove(hex.length() - 1);
    if (e.k == K::Left) pi = (pi + np - 1) % np;
    if (e.k == K::Right || e.k == K::Tab) pi = (pi + 1) % np;
    if (e.k == K::Char && isxdigit((unsigned char)e.c) && hex.length() < 16) hex += (char)toupper(e.c);
    if (e.k == K::Ok) {
      if (!hex.length()) {
        toast("Type a hex code first", C::WARN);
      } else {
        uint64_t v = strtoull(hex.c_str(), nullptr, 16);
        uint16_t bits = protos[pi].t == SONY ? (hex.length() <= 3 ? 12 : hex.length() <= 4 ? 15 : 20)
                        : protos[pi].t == LG ? 28 : 32;
        transmit(protos[pi].name, "0x" + hex + SEP + bits + " bits",
                 [&] { g_ir.send(protos[pi].t, v, bits); });
      }
    }

    background();
    statusBar("Custom code", A);
    // protocol segmented control
    cv.setFont(&fonts::Font0);
    int sx = 10, sy = TOP + 8, segW = (W - 20) / np;
    cv.fillSmoothRoundRect(sx, sy, W - 20, 16, 8, C::SURFACE);
    float target = sx + pi * segW;
    pillX = pillX < 0 ? target : ease(pillX, target, 0.4f);
    cv.fillSmoothRoundRect((int)pillX + 1, sy + 1, segW - 2, 14, 7, A);
    for (int i = 0; i < np; ++i) {
      cv.setTextDatum(middle_center);
      cv.setTextColor(i == pi ? C::BG : C::TEXT_DIM);
      cv.drawString(protos[i].name, sx + i * segW + segW / 2, sy + 8);
    }
    // input field
    int fx = 10, fy = TOP + 34, fw = W - 20, fh = 30;
    cv.fillSmoothRoundRect(fx, fy, fw, fh, 8, blend(C::BORDER, A, 140));
    cv.fillSmoothRoundRect(fx + 1, fy + 1, fw - 2, fh - 2, 7, C::SURFACE);
    cv.setFont(&fonts::FreeSansBold9pt7b);
    cv.setTextDatum(middle_left);
    cv.setTextColor(C::TEXT_FAINT);
    int px = fx + 10 + cv.drawString("0x", fx + 10, fy + fh / 2);
    cv.setTextColor(C::TEXT);
    int tw = cv.drawString(hex, px + 2, fy + fh / 2);
    if ((millis() / 500) % 2 == 0) cv.fillRect(px + 3 + tw, fy + 8, 2, fh - 16, A);
    if (!hex.length()) {
      cv.setFont(&fonts::DejaVu12);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString("e.g. 20DF10EF", px + 10, fy + fh / 2);
    }
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_left);
    cv.setTextColor(C::TEXT_FAINT);
    cv.drawString("Type hex digits" SEP "38 kHz carrier", 12, fy + fh + 8);
    hints({{"\x11\x10", "protocol"}, {"OK", "send"}, {"ESC", "back"}});
    present();
    delay(16);
  }
}

void recordReplay() {
#if IR_RX_PIN >= 0
  static IRrecv* rx = nullptr;
  if (!rx) rx = new IRrecv(IR_RX_PIN, 1024, 15, true);
  rx->enableIRIn();
  decode_results res;
  std::vector<uint16_t> raw;
  String proto, value;
  uint16_t bits = 0;
  while (true) {
    sys::frame();
    if (raw.empty() && rx->decode(&res)) {
      uint16_t* r = resultToRawArray(&res);
      uint16_t len = getCorrectedRawLength(&res);
      raw.assign(r, r + len);
      delete[] r;
      proto = typeToString(res.decode_type, res.repeat);
      value = uint64ToString(res.value, 16);
      bits = res.bits;
      rx->resume();
      toast("Signal captured", C::GOOD);
    }
    Ev e = input::poll();
    if (input::isBack(e)) break;
    if (!raw.empty() && e.k == K::Ok) {
      rx->disableIRIn();
      transmit("Replaying", proto, [&] { g_ir.sendRaw(raw.data(), raw.size(), 38); });
      rx->enableIRIn();
    }
    if (!raw.empty() && e.k == K::Char && (e.c == 'r' || e.c == 'R')) {
      raw.clear();
      rx->resume();
    }

    background();
    statusBar("Record", A, raw.empty() ? "LISTENING" : nullptr);
    int cx = W / 2, cy = 56;
    if (raw.empty()) {
      for (int i = 0; i < 3; ++i) {
        float p = fmodf(millis() / 1400.0f + i / 3.0f, 1.0f);
        int r = 12 + (int)(30 * p);
        cv.fillArc(cx, cy, r - 2, r, 0, 360, blend(C::BG2, A, (uint8_t)(170 * (1 - p))));
      }
      cv.fillSmoothCircle(cx, cy, 12, A);
      icon(Icon::Record, cx, cy, 6, C::BG, A);
      cv.setFont(&fonts::DejaVu12);
      cv.setTextDatum(top_center);
      cv.setTextColor(C::TEXT);
      cv.drawString("Point a remote at the receiver", cx, cy + 34);
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_DIM);
      cv.drawString("and press any button", cx, cy + 50);
    } else {
      card(10, TOP + 6, W - 20, 78, A, true);
      iconBubble(Icon::Record, 20, TOP + 16, 26, A);
      cv.setFont(&fonts::FreeSansBold9pt7b);
      cv.setTextDatum(top_left);
      cv.setTextColor(C::TEXT);
      cv.drawString(ellipsize(proto, W - 80), 54, TOP + 14);
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_DIM);
      cv.drawString(String(bits) + " bits  \xf8  " + raw.size() + " timings", 54, TOP + 32);
      cv.setFont(&fonts::DejaVu12);
      cv.setTextColor(C::TEXT);
      cv.drawString(ellipsize("0x" + value, W - 44), 22, TOP + 54);
    }
    if (raw.empty()) hints({{"ESC", "back"}});
    else hints({{"OK", "replay"}, {"R", "record again"}, {"ESC", "back"}});
    present();
    delay(16);
  }
  rx->disableIRIn();
#endif
}
}  // namespace

void app_ir() {
  g_ir.begin();
  struct Item { Icon ic; const char* title; const char* sub; bool enabled; };
  const Item items[] = {
      {Icon::Tv, "TV power", "Power codes for common brands", true},
      {Icon::Bolt, "Send all", "Cycle every TV power code", true},
      {Icon::Hex, "Custom code", "NEC, Samsung, Sony or LG hex", true},
      {Icon::Record, "Record & replay", IR_RX_PIN >= 0 ? "Needs an IR receiver" : "No receiver configured",
       IR_RX_PIN >= 0},
  };
  List list;
  list.accent = A;
  list.count = 4;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Ok) {
      switch (list.sel) {
        case 0: tvPower(); break;
        case 1: sendAll(); break;
        case 2: customCode(); break;
        case 3:
          if (items[3].enabled) recordReplay();
          else toast("Set IR_RX_PIN in config.h", C::WARN);
          break;
      }
    }
    background();
    statusBar("IR Remote", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      row(x, y, w, h, sel, items[i].ic, items[i].enabled ? A : C::TEXT_FAINT, items[i].title, items[i].sub,
          sel ? ">" : "", A);
    });
    hints({{"\x18\x19", "move"}, {"OK", "open"}, {"ESC", "home"}});
    present();
    delay(16);
  }
}
