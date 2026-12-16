#include "ui.h"
#include <math.h>

namespace ui {

M5Canvas cv;
int battery = -1;
bool charging = false;
static LovyanGFX* s_parent = nullptr;

static String s_toast;
static uint16_t s_toastColor = C::TEXT;
static uint32_t s_toastUntil = 0;

void init(LovyanGFX* parent) {
  s_parent = parent;
  cv.setColorDepth(16);
  cv.createSprite(W, H);
  cv.setTextWrap(false);
}

uint16_t blend(uint16_t a, uint16_t b, uint8_t t) {
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  int r = ar + ((br - ar) * t) / 255;
  int g = ag + ((bg - ag) * t) / 255;
  int bl = ab + ((bb - ab) * t) / 255;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

float ease(float cur, float target, float k) {
  float d = target - cur;
  if (fabsf(d) < 0.5f) return target;
  return cur + d * k;
}

void background() {
  for (int y = 0; y < H; ++y) cv.drawFastHLine(0, y, W, blend(C::BG, C::BG2, y * 255 / H));
}

static void battIcon(int x, int y) {
  uint16_t col = battery < 0 ? C::TEXT_FAINT : battery <= 15 ? C::BAD : battery <= 35 ? C::WARN : C::TEXT_DIM;
  cv.drawRoundRect(x, y, 17, 9, 2, col);
  cv.fillRect(x + 17, y + 3, 2, 3, col);
  if (battery >= 0) {
    int w = (13 * battery + 50) / 100;
    if (w > 0) cv.fillRect(x + 2, y + 2, w, 5, battery <= 15 ? C::BAD : C::GOOD);
  }
  if (charging) {
    cv.fillTriangle(x + 9, y + 1, x + 5, y + 5, x + 9, y + 5, C::TEXT);
    cv.fillTriangle(x + 8, y + 4, x + 12, y + 4, x + 8, y + 8, C::TEXT);
  }
}

void statusBar(const char* title, uint16_t accent, const char* badge) {
  cv.fillSmoothCircle(8, 9, 3, accent);
  cv.setFont(&fonts::FreeSansBold9pt7b);
  cv.setTextDatum(middle_left);
  cv.setTextColor(C::TEXT);
  int tw = cv.drawString(title, 16, 9);
  if (badge && *badge) {
    cv.setFont(&fonts::Font0);
    int bw = cv.textWidth(badge) + 8;
    int bx = 16 + tw + 6;
    cv.fillSmoothRoundRect(bx, 4, bw, 11, 5, blend(C::BG, accent, 60));
    cv.setTextColor(accent);
    cv.setTextDatum(middle_center);
    cv.drawString(badge, bx + bw / 2, 10);
  }
  // battery
  battIcon(W - 24, 5);
  cv.setFont(&fonts::Font0);
  cv.setTextDatum(middle_right);
  cv.setTextColor(C::TEXT_DIM);
  if (battery >= 0) {
    char b[8];
    snprintf(b, sizeof b, "%d%%", battery);
    cv.drawString(b, W - 28, 10);
  }
  // hairline fading out to the right
  cv.drawGradientHLine(0, TOP - 1, W, blend(C::BG, accent, 90), C::BG2);
}

// Font0 can't draw control characters, so arrow keys are drawn as triangles:
// \x18 up, \x19 down, \x11 left, \x10 right.
static bool isArrow(char ch) { return ch == 0x18 || ch == 0x19 || ch == 0x11 || ch == 0x10; }

static void arrow(int x, int cy, char ch, uint16_t c) {
  switch (ch) {
    case 0x18: cv.fillTriangle(x, cy + 2, x + 4, cy + 2, x + 2, cy - 2, c); break;
    case 0x19: cv.fillTriangle(x, cy - 2, x + 4, cy - 2, x + 2, cy + 2, c); break;
    case 0x11: cv.fillTriangle(x + 3, cy - 3, x + 3, cy + 3, x, cy, c); break;
    case 0x10: cv.fillTriangle(x + 1, cy - 3, x + 1, cy + 3, x + 4, cy, c); break;
  }
}

static int glyphRunWidth(const char* t) {
  int w = 0;
  for (const char* p = t; *p; ++p) w += isArrow(*p) ? 6 : 6;
  return w ? w - 1 : 0;
}

int chip(int x, int y, const char* text, uint16_t fg, uint16_t bg) {
  cv.setFont(&fonts::Font0);
  int w = glyphRunWidth(text) + 7;
  cv.fillSmoothRoundRect(x, y, w, 10, 3, bg);
  cv.setTextColor(fg);
  cv.setTextDatum(middle_left);
  int cx = x + 4;
  for (const char* p = text; *p; ++p) {
    if (isArrow(*p)) arrow(cx, y + 5, *p, fg);
    else { char s[2] = {*p, 0}; cv.drawString(s, cx, y + 5); }
    cx += 6;
  }
  return w;
}

void chevron(int x, int cy, uint16_t c) {
  cv.drawWideLine(x, cy - 3, x + 3, cy, 0.9f, c);
  cv.drawWideLine(x + 3, cy, x, cy + 3, 0.9f, c);
}

void hints(std::initializer_list<Hint> hs) {
  int x = 4, y = H - 11;
  for (auto& h : hs) {
    x += chip(x, y, h.key, C::TEXT, C::SURFACE_HI) + 3;
    cv.setTextDatum(middle_left);
    cv.setTextColor(C::TEXT_FAINT);
    x += cv.drawString(h.label, x, y + 5) + 8;
  }
}

void busy(uint16_t accent) {
  cv.setFont(&fonts::Font0);
  int x = battery >= 0 ? W - 28 - cv.textWidth("100%") - 10 : W - 36;
  spinner(x, 9, 5, accent, 2);
}

void toast(const char* msg, uint16_t color) {
  s_toast = msg;
  s_toastColor = color;
  s_toastUntil = lgfx::millis() + 1400;
}

void present() {
  if (s_toast.length() && lgfx::millis() < s_toastUntil) {
    cv.setFont(&fonts::DejaVu12);
    int w = cv.textWidth(s_toast) + 26;
    int x = (W - w) / 2, y = BOTTOM - 24;
    cv.fillSmoothRoundRect(x - 1, y - 1, w + 2, 22, 11, C::BORDER);
    cv.fillSmoothRoundRect(x, y, w, 20, 10, C::SURFACE_HI);
    cv.fillSmoothCircle(x + 10, y + 10, 3, s_toastColor);
    cv.setTextColor(C::TEXT);
    cv.setTextDatum(middle_left);
    cv.drawString(s_toast, x + 18, y + 10);
  }
  if (s_parent) cv.pushSprite(s_parent, 0, 0);
}

// ---------------------------------------------------------------- icons
static void wideLine(float x0, float y0, float x1, float y1, float r, uint16_t c) {
  cv.drawWideLine((int)lroundf(x0), (int)lroundf(y0), (int)lroundf(x1), (int)lroundf(y1), r, c);
}

void icon(Icon ic, int cx, int cy, int s, uint16_t c, uint16_t bg) {
  float t = s > 14 ? 1.6f : 1.0f;  // stroke half-width
  switch (ic) {
    case Icon::Wifi: {
      int by = cy + s * 6 / 10;
      for (int i = 0; i < 3; ++i) {
        int r = s * (5 + i * 5) / 14 + 2;
        cv.fillArc(cx, by, r - (int)(t * 2), r, 225, 315, c);
      }
      cv.fillSmoothCircle(cx, by - 1, (int)(t + 1), c);
      break;
    }
    case Icon::Bluetooth: {
      float h = s * 0.85f, w = s * 0.45f;
      wideLine(cx, cy - h, cx, cy + h, t, c);
      wideLine(cx, cy - h, cx + w, cy - h / 2, t, c);
      wideLine(cx + w, cy - h / 2, cx - w, cy + h / 2, t, c);
      wideLine(cx, cy + h, cx + w, cy + h / 2, t, c);
      wideLine(cx + w, cy + h / 2, cx - w, cy - h / 2, t, c);
      break;
    }
    case Icon::Remote: {
      // remote body with one power button, two signal waves above it
      int bw = s * 7 / 10, bh = s * 11 / 10;
      int x = cx - bw / 2, y = cy - s / 5;
      cv.fillSmoothRoundRect(x, y, bw, bh, bw / 3, c);
      cv.fillSmoothCircle(cx, y + bw / 2, bw / 5 + 1, bg);
      cv.fillRect(cx - bw / 4, y + bw - 1, bw / 2, 1 + (s > 14), bg);
      for (int i = 0; i < 2; ++i) {
        int r = s * (4 + i * 3) / 10 + 1;
        cv.fillArc(cx, y + 1, r - (int)t - 1, r, 240, 300, c);
      }
      break;
    }
    case Icon::Folder: {
      int w = s * 17 / 10, h = s * 12 / 10;
      int x = cx - w / 2, y = cy - h / 2 + 1;
      cv.fillSmoothRoundRect(x, y - 3, w * 4 / 10, 6, 2, c);
      cv.fillSmoothRoundRect(x, y, w, h, s > 14 ? 4 : 2, c);
      cv.drawFastHLine(x + 1, y + 2, w - 2, blend(c, bg, 70));
      break;
    }
    case Icon::Gear: {
      int r = s * 7 / 10;
      for (int i = 0; i < 8; ++i) {
        float a = i * (float)M_PI / 4;
        wideLine(cx + cosf(a) * r * 0.5f, cy + sinf(a) * r * 0.5f, cx + cosf(a) * r * 1.15f,
                 cy + sinf(a) * r * 1.15f, t * 1.4f, c);
      }
      cv.fillSmoothCircle(cx, cy, r, c);
      cv.fillSmoothCircle(cx, cy, r * 45 / 100, bg);
      break;
    }
    case Icon::File:
    case Icon::FileText:
    case Icon::Image: {
      int w = s * 11 / 10, h = s * 14 / 10, f = w / 3;
      int x = cx - w / 2, y = cy - h / 2;
      cv.fillRect(x, y, w - f, h, c);
      cv.fillRect(x, y + f, w, h - f, c);
      cv.fillTriangle(x + w - f, y, x + w - 1, y + f, x + w - f, y + f, blend(c, bg, 110));
      if (ic == Icon::FileText) {
        for (int i = 0; i < 3; ++i) cv.drawFastHLine(x + 2, y + f + 2 + i * 3, w - 4 - (i == 2 ? 3 : 0), bg);
      } else if (ic == Icon::Image) {
        cv.fillTriangle(x + 1, y + h - 2, x + w / 2, y + h / 2, x + w - 2, y + h - 2, bg);
        cv.fillCircle(x + w - 4, y + f + 2, 1, bg);
      }
      break;
    }
    case Icon::Sd: {
      int w = s * 11 / 10, h = s * 14 / 10;
      int x = cx - w / 2, y = cy - h / 2;
      cv.fillRect(x, y + 3, w, h - 3, c);
      cv.fillRect(x + 3, y, w - 3, 4, c);
      cv.fillTriangle(x, y + 3, x + 3, y, x + 3, y + 3, c);
      for (int i = 0; i < 3; ++i) cv.fillRect(x + 3 + i * 3, y + 1, 1, 4, bg);
      break;
    }
    case Icon::Chip: {
      int w = s * 11 / 10;
      int x = cx - w / 2, y = cy - w / 2;
      for (int i = 0; i < 3; ++i) {
        int o = x + 2 + i * (w - 4) / 2;
        cv.drawFastVLine(o, y - 2, w + 4, c);
        cv.drawFastHLine(x - 2, y + 2 + i * (w - 4) / 2, w + 4, c);
      }
      cv.fillSmoothRoundRect(x, y, w, w, 2, c);
      cv.fillRect(x + w / 3, y + w / 3, w / 3 + 1, w / 3 + 1, bg);
      break;
    }
    case Icon::Sun: {
      int r = s * 4 / 10;
      for (int i = 0; i < 8; ++i) {
        float a = i * (float)M_PI / 4;
        wideLine(cx + cosf(a) * (r + 2), cy + sinf(a) * (r + 2), cx + cosf(a) * (r + 4),
                 cy + sinf(a) * (r + 4), t * 0.8f, c);
      }
      cv.fillSmoothCircle(cx, cy, r, c);
      break;
    }
    case Icon::Speaker: {
      int h = s * 6 / 10;
      cv.fillRect(cx - s * 7 / 10, cy - h / 2, s / 3, h, c);
      cv.fillTriangle(cx - s * 4 / 10, cy - h / 2, cx, cy - s * 8 / 10, cx, cy + s * 8 / 10, c);
      cv.fillTriangle(cx - s * 4 / 10, cy - h / 2, cx - s * 4 / 10, cy + h / 2, cx, cy + s * 8 / 10, c);
      cv.fillArc(cx + 1, cy, s * 4 / 10, s * 4 / 10 + 1, 300, 60, c);
      cv.fillArc(cx + 1, cy, s * 7 / 10, s * 7 / 10 + 1, 300, 60, c);
      break;
    }
    case Icon::Info: {
      cv.fillSmoothCircle(cx, cy, s * 8 / 10, c);
      cv.fillRect(cx - 1, cy - 1, 3, s * 6 / 10, bg);
      cv.fillRect(cx - 1, cy - s * 5 / 10, 3, 2, bg);
      break;
    }
    case Icon::Power: {
      int r = s * 7 / 10;
      cv.fillArc(cx, cy, r - (int)(t * 2), r, 300, 240, c);
      wideLine(cx, cy - r - 1, cx, cy - 1, t, c);
      break;
    }
    case Icon::Tv: {
      int w = s * 17 / 10, h = s * 11 / 10;
      int x = cx - w / 2, y = cy - h / 2 - 1;
      cv.fillSmoothRoundRect(x, y, w, h, 3, c);
      cv.fillRect(x + 2, y + 2, w - 4, h - 4, bg);
      cv.fillRect(cx - w / 4, y + h + 1, w / 2, 2, c);
      break;
    }
    case Icon::Hex: {
      int r = s * 8 / 10;
      int px[6], py[6];
      for (int i = 0; i < 6; ++i) {
        float a = (float)M_PI / 6 + i * (float)M_PI / 3;
        px[i] = cx + (int)lroundf(cosf(a) * r);
        py[i] = cy + (int)lroundf(sinf(a) * r);
      }
      for (int i = 0; i < 6; ++i) wideLine(px[i], py[i], px[(i + 1) % 6], py[(i + 1) % 6], t, c);
      cv.fillSmoothCircle(cx, cy, s / 4, c);
      break;
    }
    case Icon::Record: {
      cv.fillSmoothCircle(cx, cy, s * 8 / 10, c);
      cv.fillSmoothCircle(cx, cy, s * 6 / 10, bg);
      cv.fillSmoothCircle(cx, cy, s * 4 / 10, c);
      break;
    }
    case Icon::Lock:
    case Icon::Unlock: {
      int w = s * 12 / 10, h = s * 9 / 10;
      int x = cx - w / 2, y = cy - h / 2 + s / 4;
      int r = w * 3 / 10 + 1;
      cv.fillArc(ic == Icon::Lock ? cx : cx + w / 3, y, r - 2, r, 180, 360, c);
      if (ic == Icon::Lock) cv.fillRect(cx - r, y - 1, 2, 2, c);
      cv.fillRect(cx + r - 2 + (ic == Icon::Unlock ? w / 3 : 0), y - 1, 2, 2, c);
      cv.fillSmoothRoundRect(x, y, w, h, 2, c);
      cv.fillRect(cx, y + h / 3, 1, h / 3 + 1, bg);
      break;
    }
    case Icon::Play: {
      int r = s * 7 / 10;
      cv.fillTriangle(cx - r / 2, cy - r, cx - r / 2, cy + r, cx + r, cy, c);
      break;
    }
    case Icon::Bolt: {
      cv.fillTriangle(cx + s / 4, cy - s, cx - s / 2, cy + s / 6, cx + s / 10, cy + s / 6, c);
      cv.fillTriangle(cx - s / 10, cy - s / 6, cx + s / 2, cy - s / 6, cx - s / 4, cy + s, c);
      break;
    }
    case Icon::Clock: {
      int r = s * 9 / 10;
      cv.fillSmoothCircle(cx, cy, r, c);
      cv.fillSmoothCircle(cx, cy, r - (int)(t * 1.4f) - 1, bg);
      wideLine(cx, cy, cx, cy - r * 55 / 100, t * 0.9f, c);         // minute hand
      wideLine(cx, cy, cx + r * 42 / 100, cy + r * 20 / 100, t * 0.9f, c);  // hour hand
      cv.fillSmoothCircle(cx, cy, (int)t, c);
      break;
    }
    case Icon::Qr: {
      int g = s * 16 / 10;            // grid span
      int x = cx - g / 2, y = cy - g / 2;
      int u = g / 4;                  // module size
      // three finder squares
      for (int k = 0; k < 3; ++k) {
        int fx = x + (k == 1 ? g - u * 2 : 0);
        int fy = y + (k == 2 ? g - u * 2 : 0);
        cv.fillRect(fx, fy, u * 2 - 1, u * 2 - 1, c);
        cv.fillRect(fx + (u > 2 ? 1 : 1), fy + 1, u * 2 - 3, u * 2 - 3, bg);
        cv.fillRect(fx + u - u / 2, fy + u - u / 2, u - (u > 2 ? 1 : 0), u - (u > 2 ? 1 : 0), c);
      }
      // a few scattered modules
      cv.fillRect(x + g - u + 1, y + g - u + 1, u - 1, u - 1, c);
      cv.fillRect(cx, cy, 2, 2, c);
      cv.fillRect(x + g - u / 2, cy - u / 2, 2, 2, c);
      break;
    }
  }
}

void iconBubble(Icon ic, int x, int y, int size, uint16_t accent) {
  uint16_t bg = blend(C::SURFACE, accent, 55);
  cv.fillSmoothRoundRect(x, y, size, size, size / 3, bg);
  icon(ic, x + size / 2, y + size / 2, size * 4 / 10, accent, bg);
}

// ---------------------------------------------------------------- widgets
void spinner(int cx, int cy, int r, uint16_t color, int thick) {
  cv.fillArc(cx, cy, r - thick, r, 0, 360, blend(C::BG2, color, 45));
  float a = (lgfx::millis() % 900) * 360.0f / 900.0f;
  float len = 70 + 50 * sinf(lgfx::millis() / 300.0f);
  cv.fillArc(cx, cy, r - thick, r, a, a + len, color);
}

void progressRing(int cx, int cy, int r, float p, uint16_t color, int thick) {
  if (p < 0) p = 0;
  if (p > 1) p = 1;
  cv.fillArc(cx, cy, r - thick, r, 0, 360, blend(C::BG2, color, 45));
  if (p > 0.001f) cv.fillArc(cx, cy, r - thick, r, 270, 270 + 360 * p, color);
}

int rssiPercent(int rssi) {
  int p = (rssi + 95) * 100 / 55;  // -95 dBm = 0%, -40 dBm = 100%
  return p < 0 ? 0 : p > 100 ? 100 : p;
}

uint16_t rssiColor(int rssi) {
  return rssi >= -60 ? C::GOOD : rssi >= -75 ? C::WARN : C::BAD;
}

void signalBars(int x, int y, int rssi, uint16_t color) {
  int lit = rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -78 ? 2 : 1;
  for (int i = 0; i < 4; ++i) {
    int h = 3 + i * 2 + (i > 0);
    cv.fillSmoothRoundRect(x + i * 4, y + 10 - h, 3, h, 1, i < lit ? color : C::SURFACE_HI);
  }
}

void bar(int x, int y, int w, int h, float p, uint16_t color) {
  if (p < 0) p = 0;
  if (p > 1) p = 1;
  cv.fillSmoothRoundRect(x, y, w, h, h / 2, C::SURFACE_HI);
  int fw = (int)(w * p);
  if (fw >= h) cv.fillSmoothRoundRect(x, y, fw, h, h / 2, color);
  else if (fw > 0) cv.fillSmoothCircle(x + h / 2, y + h / 2, h / 2, color);
}

void slider(int x, int y, int w, float v, uint16_t accent) {
  bar(x, y + 2, w, 4, v, accent);
  int kx = x + (int)((w - 1) * v);
  cv.fillSmoothCircle(kx, y + 4, 5, C::TEXT);
  cv.fillSmoothCircle(kx, y + 4, 2, accent);
}

void toggle(int x, int y, bool on, uint16_t accent) {
  cv.fillSmoothRoundRect(x, y, 22, 12, 6, on ? accent : C::SURFACE_HI);
  cv.fillSmoothCircle(on ? x + 16 : x + 6, y + 6, 4, on ? C::TEXT : C::TEXT_DIM);
}

String ellipsize(const String& s, int maxW) {
  if (cv.textWidth(s) <= maxW) return s;
  String t = s;
  while (t.length() > 1 && cv.textWidth(t + "..") > maxW) t.remove(t.length() - 1);
  return t + "..";
}

void card(int x, int y, int w, int h, uint16_t accent, bool lit) {
  cv.fillSmoothRoundRect(x, y, w, h, 8, lit ? blend(C::SURFACE, accent, 70) : C::BORDER);
  cv.fillSmoothRoundRect(x + 1, y + 1, w - 2, h - 2, 7, lit ? blend(C::SURFACE, accent, 22) : C::SURFACE);
}

void emptyState(Icon ic, const char* title, const char* sub, uint16_t accent) {
  int cy = (TOP + BOTTOM) / 2 - 10;
  uint16_t bg = blend(C::BG2, accent, 40);
  cv.fillSmoothCircle(W / 2, cy, 17, bg);
  icon(ic, W / 2, cy, 9, accent, bg);
  cv.setFont(&fonts::DejaVu12);
  cv.setTextDatum(top_center);
  cv.setTextColor(C::TEXT);
  cv.drawString(title, W / 2, cy + 23);
  cv.setFont(&fonts::Font0);
  cv.setTextColor(C::TEXT_DIM);
  cv.drawString(sub, W / 2, cy + 39);
}

// ---------------------------------------------------------------- list
void List::clamp() {
  if (count <= 0) { sel = top = 0; return; }
  if (sel < 0) sel = 0;
  if (sel >= count) sel = count - 1;
  int v = visible();
  if (sel < top) top = sel;
  if (sel >= top + v) top = sel - v + 1;
  if (top > count - v) top = count - v;
  if (top < 0) top = 0;
}

bool List::nav(int dir) {
  if (count <= 0) return false;
  sel = (sel + dir + count) % count;  // wrap around
  clamp();
  return true;
}

bool List::page(int dir) {
  if (count <= 0) return false;
  sel += dir * visible();
  clamp();
  return true;
}

void List::draw(const std::function<void(int, int, int, int, int, bool)>& rowFn) {
  clamp();
  int y0 = TOP + 2;
  int w = W - 10;
  hy = ease(hy, (float)(sel * rowH), 0.45f);
  int hyScreen = y0 + (int)hy - top * rowH;
  if (count > 0 && hyScreen > TOP - rowH && hyScreen < BOTTOM) {
    cv.setClipRect(0, TOP, W, BOTTOM - TOP);
    cv.fillSmoothRoundRect(3, hyScreen, w, rowH - 1, 7, blend(C::SURFACE, accent, 40));
    cv.fillSmoothRoundRect(3, hyScreen + 5, 3, rowH - 11, 1, accent);
    cv.clearClipRect();
  }
  int v = visible();
  for (int i = top; i < count && i < top + v; ++i) rowFn(i, 3, y0 + (i - top) * rowH, w, rowH - 1, i == sel);
  if (count > v) {
    int trackH = BOTTOM - TOP - 6;
    int th = trackH * v / count;
    if (th < 8) th = 8;
    int ty = TOP + 3 + (trackH - th) * top / (count - v);
    cv.fillSmoothRoundRect(W - 5, TOP + 3, 3, trackH, 1, C::SURFACE);
    cv.fillSmoothRoundRect(W - 5, ty, 3, th, 1, blend(C::SURFACE_HI, accent, 120));
  }
}

void row(int x, int y, int w, int h, bool sel, Icon ic, uint16_t iconColor, const String& title,
         const String& sub, const String& right, uint16_t rightColor, int reserve) {
  iconBubble(ic, x + 8, y + (h - 18) / 2, 18, iconColor);
  int tx = x + 32;
  int rw = reserve;
  if (right == ">") {
    chevron(x + w - 12, y + h / 2, rightColor);
    rw = 16;
  } else if (right.length()) {
    cv.setFont(&fonts::Font0);
    rw = cv.textWidth(right) + 8;
    cv.setTextDatum(middle_right);
    cv.setTextColor(rightColor);
    cv.drawString(right, x + w - 6, y + h / 2);
  }
  cv.setFont(&fonts::DejaVu12);
  cv.setTextColor(sel ? C::TEXT : blend(C::TEXT, C::TEXT_DIM, 110));
  bool hasSub = sub.length() > 0;
  cv.setTextDatum(hasSub ? top_left : middle_left);
  cv.drawString(ellipsize(title, w - (tx - x) - rw - 4), tx, hasSub ? y + 2 : y + h / 2);
  if (hasSub) {
    cv.setFont(&fonts::Font0);
    cv.setTextColor(sel ? C::TEXT_DIM : C::TEXT_FAINT);
    cv.drawString(ellipsize(sub, w - (tx - x) - rw - 4), tx, y + 15);
  }
}

}  // namespace ui
