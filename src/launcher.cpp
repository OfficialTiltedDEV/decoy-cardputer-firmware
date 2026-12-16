#include "launcher.h"
#include "../include/config.h"
#include <math.h>
#include <string.h>

using namespace ui;

static int wrap(int i, int n) { return ((i % n) + n) % n; }

void drawLauncher(const App* apps, int n, float pos) {
  background();
  int cur = (int)floorf(pos + 0.5f);
  float frac = pos - floorf(pos);
  uint16_t accent = blend(apps[wrap((int)floorf(pos), n)].accent,
                          apps[wrap((int)floorf(pos) + 1, n)].accent, (uint8_t)(frac * 255));

  // soft glow behind the focused card
  for (int r = 70; r > 20; r -= 10)
    cv.fillSmoothCircle(W / 2, 62, r, blend(blend(C::BG, C::BG2, 140), accent, (uint8_t)((70 - r) * 0.55f)));

  statusBar(FW_NAME, accent, "v" FW_VERSION);

  const int spacing = 104, cy = 61;
  // draw far cards first so the focused one sits on top
  int order[5] = {cur - 2, cur + 2, cur - 1, cur + 1, cur};
  for (int k : order) {
    float off = k - pos;
    float d = fabsf(off);
    if (d > 2.2f) continue;
    float s = d > 1 ? 1 : d;  // 0 = focused, 1 = side
    const App& a = apps[wrap(k, n)];
    int w = (int)(112 - 22 * s), h = (int)(76 - 16 * s);
    int x = W / 2 + (int)(off * spacing) - w / 2, y = cy - h / 2;
    uint16_t edge = blend(C::BORDER, a.accent, (uint8_t)(150 * (1 - s)));
    uint16_t fill = blend(C::SURFACE, blend(C::SURFACE, a.accent, 38), (uint8_t)(255 * (1 - s)));
    cv.fillSmoothRoundRect(x, y, w, h, 14, edge);
    cv.fillSmoothRoundRect(x + 1, y + 1, w - 2, h - 2, 13, fill);
    // top sheen
    cv.drawGradientHLine(x + 14, y + 1, w - 28, blend(fill, C::TEXT, 40), fill);

    int r = (int)(19 - 5 * s);
    int icy = y + 8 + r;
    uint16_t bubble = blend(blend(C::SURFACE_HI, a.accent, 90), a.accent, (uint8_t)(255 * (1 - s)));
    cv.fillSmoothCircle(W / 2 + (int)(off * spacing), icy, r, bubble);
    icon(a.icon, W / 2 + (int)(off * spacing), icy, (int)(11 - 3 * s),
         blend(a.accent, C::BG, (uint8_t)(220 * (1 - s))), bubble);

    cv.setTextDatum(top_center);
    if (s < 0.5f) {
      cv.setFont(&fonts::FreeSansBold9pt7b);
      cv.setTextColor(C::TEXT);
    } else {
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_FAINT);
    }
    cv.drawString(a.name, W / 2 + (int)(off * spacing), icy + r + (s < 0.5f ? 5 : 4));
  }

  // description of the focused app
  cv.setFont(&fonts::Font0);
  cv.setTextDatum(top_center);
  cv.setTextColor(C::TEXT_DIM);
  cv.drawString(apps[wrap(cur, n)].desc, W / 2, 103);

  // page dots
  int dotsW = (n - 1) * 8 + 14;
  int dx = (W - dotsW) / 2;
  for (int i = 0; i < n; ++i) {
    if (i == wrap(cur, n)) {
      cv.fillSmoothRoundRect(dx, 114, 14, 4, 2, accent);
      dx += 18;
    } else {
      cv.fillSmoothCircle(dx + 2, 116, 2, C::SURFACE_HI);
      dx += 8;
    }
  }
  hints({{"\x11 \x10", "browse"}, {"OK", "open"}, {"1-9", "jump"}});
}

// ------------------------------------------------------------------ boot intro
static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float phase(float t, float a, float b) { return clamp01((t - a) / (b - a)); }
static float easeOut(float p) { return 1 - (1 - p) * (1 - p) * (1 - p); }
static float easeBack(float p) {  // overshoots a little, then settles
  const float c1 = 1.9f, c3 = c1 + 1;
  return 1 + c3 * powf(p - 1, 3) + c1 * powf(p - 1, 2);
}
static const uint16_t kAppColors[5] = {C::CYAN, C::INDIGO, C::ROSE, C::AMBER, C::EMERALD};

void drawSplash(float t) {
  background();
  const int cx = W / 2, cy = 42;

  // 1. three coloured arcs spin in and lock into a ring
  for (int i = 0; i < 3; ++i) {
    float p = easeOut(phase(t, 0.02f + i * 0.06f, 0.42f + i * 0.06f));
    if (p <= 0) continue;
    int r = 30 - i * 5;
    float start = -90 + i * 120 + (1 - p) * 300;
    float len = 30 + 80 * p;
    uint16_t col = i == 0 ? C::CYAN : i == 1 ? C::INDIGO : C::ROSE;
    cv.fillArc(cx, cy, r - 2, r, start, start + len, blend(C::BG, col, (uint8_t)(90 + 140 * p)));
  }

  // 2. the core pops in with a slight overshoot
  float pop = phase(t, 0.22f, 0.48f);
  if (pop > 0) {
    float sc = easeBack(pop);
    int r = (int)(11 * sc);
    if (r > 0) {
      cv.fillSmoothCircle(cx, cy, r + 3, blend(C::BG2, C::CYAN, 50));
      cv.fillSmoothCircle(cx, cy, r, C::TEXT);
      cv.fillSmoothCircle(cx, cy, r / 2, C::BG);
      if (r > 6) cv.fillSmoothCircle(cx, cy, r / 4 + 1, C::CYAN);
    }
  }
  // a single pulse ring right after the pop
  float pulse = phase(t, 0.42f, 0.70f);
  if (pulse > 0 && pulse < 1) {
    int r = 14 + (int)(18 * easeOut(pulse));
    cv.fillArc(cx, cy, r - 1, r, 0, 360, blend(C::BG2, C::CYAN, (uint8_t)(160 * (1 - pulse))));
  }

  // 3. wordmark: letters rise in one after another
  cv.setFont(&fonts::Orbitron_Light_24);
  cv.setTextDatum(top_left);
  const char* word = FW_NAME;
  int n = strlen(word);
  int total = cv.textWidth(word);
  int x = cx - total / 2;
  for (int i = 0; i < n; ++i) {
    char ch[2] = {word[i], 0};
    int w = cv.textWidth(ch);
    float p = easeOut(phase(t, 0.44f + i * 0.05f, 0.62f + i * 0.05f));
    if (p > 0) {
      cv.setTextColor(blend(C::BG, C::TEXT, (uint8_t)(255 * p)));
      cv.drawString(ch, x, 76 + (int)(10 * (1 - p)));
    }
    x += w;
  }

  // 4. underline grows from the centre in the five app colours
  float ul = easeOut(phase(t, 0.66f, 0.86f));
  if (ul > 0) {
    int full = total + 16, half = (int)(full * ul / 2);
    int seg = full / 5;
    for (int i = 0; i < 5; ++i) {
      int sx = cx - full / 2 + i * seg, ex = sx + seg - 2;
      if (ex < cx - half || sx > cx + half) continue;
      sx = sx < cx - half ? cx - half : sx;
      ex = ex > cx + half ? cx + half : ex;
      if (ex > sx) cv.fillSmoothRoundRect(sx, 104, ex - sx, 3, 1, kAppColors[i]);
    }
  }

  // 5. tagline fades in
  float tg = phase(t, 0.80f, 1.0f);
  if (tg > 0) {
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_center);
    cv.setTextColor(blend(C::BG, C::TEXT_FAINT, (uint8_t)(255 * tg)));
    cv.drawString("pocket multitool" SEP "v" FW_VERSION, cx, 115);
  }
}

// ------------------------------------------------------------------ welcome tour
static void keycap(int x, int y, int w, const char* label, char arrowCh, uint16_t accent, bool lit) {
  const int h = 22;
  cv.fillSmoothRoundRect(x, y + 2, w, h, 5, blend(C::BG, C::BORDER, 160));  // key shadow
  cv.fillSmoothRoundRect(x, y, w, h, 5, lit ? blend(C::SURFACE_HI, accent, 90) : C::SURFACE_HI);
  cv.drawFastHLine(x + 4, y + 1, w - 8, blend(C::SURFACE_HI, C::TEXT, 40));
  cv.setFont(&fonts::Font0);
  cv.setTextColor(lit ? C::TEXT : C::TEXT_DIM);
  cv.setTextDatum(top_left);
  cv.drawString(label, x + 4, y + 3);
  if (arrowCh) {
    int ax = x + w - 9, ay = y + h - 8;
    uint16_t c = lit ? accent : C::TEXT_FAINT;
    switch (arrowCh) {
      case 'u': cv.fillTriangle(ax, ay + 3, ax + 6, ay + 3, ax + 3, ay - 1, c); break;
      case 'd': cv.fillTriangle(ax, ay - 1, ax + 6, ay - 1, ax + 3, ay + 3, c); break;
      case 'l': cv.fillTriangle(ax + 5, ay - 2, ax + 5, ay + 4, ax + 1, ay + 1, c); break;
      case 'r': cv.fillTriangle(ax + 1, ay - 2, ax + 1, ay + 4, ax + 5, ay + 1, c); break;
    }
  }
}

static void titleBlock(int ox, const char* title, const char* sub) {
  cv.setFont(&fonts::FreeSansBold9pt7b);
  cv.setTextDatum(top_left);
  cv.setTextColor(C::TEXT);
  cv.drawString(title, ox + 12, TOP + 5);
  cv.setFont(&fonts::Font0);
  cv.setTextColor(C::TEXT_DIM);
  cv.drawString(sub, ox + 12, TOP + 25);
}

void drawIntro(const App* apps, int n, int page, float slide, uint32_t ms) {
  background();
  uint16_t accent = kAppColors[page % 5];
  char badge[8];
  snprintf(badge, sizeof badge, "%d/%d", page + 1, kIntroPages);
  statusBar("Welcome", accent, badge);
  cv.setClipRect(0, TOP, W, BOTTOM - TOP - 4);
  int ox = (int)slide;

  switch (page) {
    case 0: {  // hello
      titleBlock(ox, "Hi, this is " FW_NAME, "A pocket multitool for Cardputer.");
      // the five app bubbles bob gently in a row
      for (int i = 0; i < n && i < 5; ++i) {
        int bx = ox + 22 + i * 42;
        int by = TOP + 46 + (int)(3 * sinf(ms / 350.0f + i * 0.9f));
        uint16_t bg = blend(C::BG2, apps[i].accent, 70);
        cv.fillSmoothCircle(bx + 14, by + 14, 15, bg);
        icon(apps[i].icon, bx + 14, by + 14, 7, apps[i].accent, bg);
      }
      cv.setFont(&fonts::Font0);
      cv.setTextDatum(top_center);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString("A quick tour takes 10 seconds.", ox + W / 2, TOP + 86);
      break;
    }
    case 1: {  // keys
      titleBlock(ox, "Getting around", "The arrow keys are printed on these:");
      // which arrow lights up cycles every 600 ms
      int lit = (ms / 600) % 4;
      int kx = ox + 16, ky = TOP + 40;
      keycap(kx + 30, ky, 28, ";", 'u', C::INDIGO, lit == 0);
      keycap(kx, ky + 26, 28, ",", 'l', C::INDIGO, lit == 1);
      keycap(kx + 30, ky + 26, 28, ".", 'd', C::INDIGO, lit == 2);
      keycap(kx + 60, ky + 26, 28, "/", 'r', C::INDIGO, lit == 3);
      // action keys
      struct A { const char* key; const char* what; uint16_t c; } acts[] = {
          {"OK", "open / select", C::EMERALD}, {"ESC", "back", C::ROSE}, {"DEL", "back too", C::ROSE}};
      for (int i = 0; i < 3; ++i) {
        int y = ky + i * 15;
        int w = chip(ox + 126, y + 2, acts[i].key, C::BG, acts[i].c);
        cv.setFont(&fonts::Font0);
        cv.setTextDatum(top_left);
        cv.setTextColor(C::TEXT_DIM);
        cv.drawString(acts[i].what, ox + 126 + w + 6, y + 3);
      }
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString("(ESC is the ` key)", ox + 126, ky + 47);
      break;
    }
    case 2: {  // apps
      titleBlock(ox, "Five tools", "Pick one from the home carousel.");
      for (int i = 0; i < n && i < 5; ++i) {
        int col = i < 3 ? 0 : 1, rowi = i < 3 ? i : i - 3;
        int x = ox + 12 + col * 116, y = TOP + 40 + rowi * 20;
        iconBubble(apps[i].icon, x, y, 16, apps[i].accent);
        cv.setFont(&fonts::DejaVu12);
        cv.setTextDatum(middle_left);
        cv.setTextColor(C::TEXT);
        cv.drawString(apps[i].name, x + 21, y + 8);
      }
      cv.setFont(&fonts::Font0);
      cv.setTextDatum(top_left);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString("Keys 1-5 jump", ox + 128, TOP + 86);
      break;
    }
    default: {  // ready
      int cx = ox + W / 2, cy = TOP + 34;
      float p = (ms % 1600) / 1600.0f;
      cv.fillArc(cx, cy, 20 + (int)(10 * p), 21 + (int)(10 * p), 0, 360,
                 blend(C::BG2, C::EMERALD, (uint8_t)(150 * (1 - p))));
      cv.fillSmoothCircle(cx, cy, 18, C::EMERALD);
      cv.drawWideLine(cx - 8, cy, cx - 2, cy + 6, 2.0f, C::BG);
      cv.drawWideLine(cx - 2, cy + 6, cx + 9, cy - 6, 2.0f, C::BG);
      cv.setFont(&fonts::FreeSansBold9pt7b);
      cv.setTextDatum(top_center);
      cv.setTextColor(C::TEXT);
      cv.drawString("You're all set", cx, cy + 26);
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_DIM);
      cv.drawString("Replay this tour from Settings.", cx, cy + 48);
      break;
    }
  }
  cv.clearClipRect();

  // page dots, right side of the hint bar
  int dx = W - 8 - ((kIntroPages - 1) * 7 + 12);
  for (int i = 0; i < kIntroPages; ++i) {
    if (i == page) { cv.fillSmoothRoundRect(dx, H - 8, 12, 4, 2, accent); dx += 15; }
    else { cv.fillSmoothCircle(dx + 2, H - 6, 2, C::SURFACE_HI); dx += 7; }
  }
  bool last = page == kIntroPages - 1;
  hints({{"OK", last ? "start" : "next"}, {"\x11\x10", "page"}, {"ESC", "skip"}});
}
