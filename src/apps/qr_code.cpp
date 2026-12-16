// Turn typed text or a URL into a QR code on the screen.
#include "../app.h"
#include <vector>

using namespace ui;

namespace {
const uint16_t A = C::INDIGO;

struct Preset { const char* label; const char* text; };
const Preset kPresets[] = {
    {"GitHub repo", "https://github.com/OfficialTiltedDEV/decoy-cardputer-firmware"},
    {"Installer", "https://officialtilteddev.github.io/decoy-cardputer-firmware/"},
    {"Wi-Fi join", "WIFI:T:WPA;S:MyNetwork;P:password;;"},
};
constexpr int kPresetN = sizeof(kPresets) / sizeof(kPresets[0]);

// Full-screen QR with the text underneath.
void showQr(const String& text) {
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e) || e.k == K::Ok) return;
    background();
    // white quiet-zone card, QR drawn black-on-white so phones read it
    int side = BOTTOM - TOP - 20;
    int qx = (W - side) / 2, qy = TOP + 2;
    cv.fillSmoothRoundRect(qx - 4, qy - 1, side + 8, side + 2, 5, C::TEXT);
    cv.qrcode(text, qx, qy, side, text.length() > 120 ? 6 : text.length() > 60 ? 4 : 3);
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_center);
    cv.setTextColor(C::TEXT_DIM);
    cv.drawString(ellipsize(text, W - 20), W / 2, BOTTOM - 14);
    hints({{"ESC", "back"}});
    present();
    delay(16);
  }
}

void presets() {
  List list;
  list.accent = A;
  list.count = kPresetN;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Ok) showQr(kPresets[list.sel].text);
    background();
    statusBar("QR presets", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      row(x, y, w, h, sel, Icon::Hex, A, kPresets[i].label, kPresets[i].text, sel ? ">" : "", A);
    });
    hints({{"\x18\x19", "move"}, {"OK", "show"}, {"ESC", "back"}});
    present();
    delay(16);
  }
}

void typeText() {
  String text;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (e.k == K::Back || (e.k == K::Del && text.length() == 0 && !e.repeat)) return;
    if (e.k == K::Del && text.length()) text.remove(text.length() - 1);
    // Accept any printable character, including the keys that normally act as
    // arrows (, . ; /), so URLs can be typed. Enter shows the code.
    else if (e.k == K::Ok) {
      if (text.length()) showQr(text);
      else toast("Type something first", C::WARN);
    } else if (e.c >= 32 && e.c < 127 && text.length() < 256) {
      text += e.c;
    }

    background();
    statusBar("QR code", A);
    int fx = 10, fy = TOP + 10, fw = W - 20, fh = 46;
    cv.fillSmoothRoundRect(fx, fy, fw, fh, 8, blend(C::BORDER, A, 120));
    cv.fillSmoothRoundRect(fx + 1, fy + 1, fw - 2, fh - 2, 7, C::SURFACE);
    cv.setFont(&fonts::DejaVu12);
    cv.setTextDatum(top_left);
    cv.setClipRect(fx + 8, fy + 6, fw - 16, fh - 12);
    // wrap the text across up to three lines
    String line;
    int ly = fy + 7, maxChars = (fw - 18) / 7;
    int shown = 0;
    for (int i = 0; i < (int)text.length() && ly < fy + fh - 10; ++i) {
      line += text[i];
      shown++;
      if ((int)line.length() >= maxChars) {
        cv.setTextColor(C::TEXT);
        cv.drawString(line, fx + 8, ly);
        line = "";
        ly += 13;
      }
    }
    cv.setTextColor(C::TEXT);
    int lw = cv.drawString(line, fx + 8, ly);
    if ((millis() / 500) % 2 == 0 && ly < fy + fh - 10)
      cv.fillRect(fx + 8 + lw + 1, ly, 2, 11, A);
    cv.clearClipRect();
    if (!text.length()) {
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString("type a URL or message", fx + 8, fy + 16);
    }
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_right);
    cv.setTextColor(C::TEXT_FAINT);
    cv.drawString(String(text.length()) + " chars", W - 12, fy + fh + 6);
    hints({{"OK", "show"}, {"DEL", "erase"}, {"ESC", "back"}});
    present();
    delay(16);
  }
}
}  // namespace

void app_qr() {
  struct Item { Icon ic; const char* title; const char* sub; };
  const Item items[] = {
      {Icon::FileText, "Type text", "Make a QR from a URL or message"},
      {Icon::Hex, "Presets", "Repo, installer, Wi-Fi join"},
  };
  List list;
  list.accent = A;
  list.count = 2;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Ok) {
      if (list.sel == 0) typeText();
      else presets();
    }
    background();
    statusBar("QR code", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      row(x, y, w, h, sel, items[i].ic, A, items[i].title, items[i].sub, sel ? ">" : "", A);
    });
    hints({{"\x18\x19", "move"}, {"OK", "open"}, {"ESC", "home"}});
    present();
    delay(16);
  }
}
