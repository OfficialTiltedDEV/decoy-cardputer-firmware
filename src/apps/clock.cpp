// A settable clock and a stopwatch. Time is kept from millis() and a base you
// set, so it runs while powered and resets on reboot (there's no backup clock
// assumed). Handy for timing things and reading the clock at a glance.
#include "../app.h"

using namespace ui;

namespace {
const uint16_t A = C::EMERALD;

// seconds-since-midnight that the clock reads right now
long baseSecs = 9 * 3600;            // default 09:00
uint32_t baseMs = 0;

long nowSecs() { return ((baseSecs + (millis() - baseMs) / 1000) % 86400 + 86400) % 86400; }

void drawBigTime(int cx, int cy, const String& s, uint16_t col) {
  cv.setFont(&fonts::Orbitron_Light_32);
  cv.setTextDatum(middle_center);
  cv.setTextColor(col);
  cv.drawString(s, cx, cy);
}

void setClock() {
  long secs = nowSecs();
  int h = secs / 3600, m = (secs / 60) % 60;
  int field = 0;  // 0 hours, 1 minutes
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Left || e.k == K::Right || e.k == K::Tab) field ^= 1;
    int d = e.k == K::Up ? 1 : e.k == K::Down ? -1 : 0;
    if (d) {
      if (field == 0) h = (h + d + 24) % 24;
      else m = (m + d + 60) % 60;
    }
    if (e.k == K::Ok) {
      baseSecs = h * 3600L + m * 60L;
      baseMs = millis();
      toast("Clock set", C::GOOD);
      return;
    }
    background();
    statusBar("Set clock", A);
    char buf[6];
    snprintf(buf, sizeof buf, "%02d:%02d", h, m);
    drawBigTime(W / 2, TOP + 34, buf, C::TEXT);
    // underline the active field
    int fw = 44, gap = 20;
    int ux = field == 0 ? W / 2 - fw - gap / 2 : W / 2 + gap / 2;
    cv.fillSmoothRoundRect(ux, TOP + 58, fw, 4, 2, A);
    hints({{"\x11\x10", "field"}, {"\x18\x19", "adjust"}, {"OK", "set"}, {"ESC", "cancel"}});
    present();
    delay(16);
  }
}

void stopwatch() {
  bool running = false;
  uint32_t startMs = 0, acc = 0;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    if (e.k == K::Ok) {
      if (running) acc += millis() - startMs;
      else startMs = millis();
      running = !running;
    }
    if (e.k == K::Char && (e.c == 'r' || e.c == 'R') && !running) { acc = 0; }
    uint32_t ms = acc + (running ? millis() - startMs : 0);
    background();
    statusBar("Stopwatch", A, running ? "RUN" : nullptr);
    char buf[16];
    snprintf(buf, sizeof buf, "%lu:%02lu.%01lu", (unsigned long)(ms / 60000),
             (unsigned long)(ms / 1000 % 60), (unsigned long)(ms % 1000 / 100));
    drawBigTime(W / 2, TOP + 36, buf, running ? A : C::TEXT);
    if (running) progressRing(W / 2, TOP + 36, 44, (ms % 1000) / 1000.0f, blend(A, C::BG2, 120), 2);
    hints({{"OK", running ? "stop" : "start"}, {"R", "reset"}, {"ESC", "back"}});
    present();
    delay(16);
  }
}
}  // namespace

void app_clock() {
  if (baseMs == 0) baseMs = millis();
  struct Item { Icon ic; const char* t; const char* s; };
  const Item items[] = {
      {Icon::Info, "Clock", "A big read-out you can set"},
      {Icon::Play, "Stopwatch", "Time something"},
      {Icon::Gear, "Set time", "Adjust the clock"},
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
    if (e.k == K::Ok) {
      if (list.sel == 0) {
        // live clock until a key is pressed
        while (true) {
          sys::frame();
          Ev ev = input::poll();
          if (ev.k != K::None) break;
          long s = nowSecs();
          char buf[6];
          snprintf(buf, sizeof buf, "%02ld:%02ld", s / 3600, (s / 60) % 60);
          background();
          statusBar("Clock", A);
          drawBigTime(W / 2, TOP + 34, buf, C::TEXT);
          cv.setFont(&fonts::DejaVu18);
          cv.setTextDatum(middle_center);
          cv.setTextColor(A);
          char sec[4];
          snprintf(sec, sizeof sec, ":%02ld", s % 60);
          cv.drawString(sec, W / 2, TOP + 66);
          hints({{"any key", "back"}});
          present();
          delay(100);
        }
      } else if (list.sel == 1) stopwatch();
      else setClock();
    }
    background();
    statusBar("Clock", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      row(x, y, w, h, sel, items[i].ic, A, items[i].t, items[i].s, sel ? ">" : "", A);
    });
    hints({{"\x18\x19", "move"}, {"OK", "open"}, {"ESC", "home"}});
    present();
    delay(16);
  }
}
