#pragma once
// Decoy UI kit: theme, off-screen canvas and reusable components.
// Only depends on M5GFX, so it can also be built on a PC for previews.
#include <M5GFX.h>
#include <functional>
#include <initializer_list>

namespace C {
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
constexpr uint16_t BG        = rgb(9, 11, 19);
constexpr uint16_t BG2       = rgb(17, 21, 36);
constexpr uint16_t SURFACE   = rgb(24, 29, 46);
constexpr uint16_t SURFACE_HI= rgb(36, 43, 66);
constexpr uint16_t BORDER    = rgb(52, 61, 90);
constexpr uint16_t TEXT      = rgb(238, 241, 250);
constexpr uint16_t TEXT_DIM  = rgb(148, 158, 184);
constexpr uint16_t TEXT_FAINT= rgb(88, 97, 124);
constexpr uint16_t CYAN      = rgb(56, 189, 248);
constexpr uint16_t INDIGO    = rgb(139, 148, 255);
constexpr uint16_t ROSE      = rgb(251, 113, 133);
constexpr uint16_t AMBER     = rgb(251, 191, 36);
constexpr uint16_t EMERALD   = rgb(52, 211, 153);
constexpr uint16_t GOOD      = EMERALD;
constexpr uint16_t WARN      = AMBER;
constexpr uint16_t BAD       = ROSE;
}  // namespace C

enum class Icon : uint8_t {
  Wifi, Bluetooth, Remote, Folder, Gear, File, FileText, Image, Sd, Chip,
  Sun, Speaker, Info, Power, Tv, Hex, Record, Lock, Unlock, Play, Bolt,
  Clock, Qr
};

namespace ui {
constexpr int W = 240, H = 135;
constexpr int TOP = 19;      // content starts below the status bar
constexpr int BOTTOM = 122;  // content ends above the hint bar

extern M5Canvas cv;
extern int battery;          // 0..100, or -1 if unknown (set by the app)
extern bool charging;

void init(LovyanGFX* parent);
void present();              // draws toast, pushes the frame
uint16_t blend(uint16_t a, uint16_t b, uint8_t t);  // t: 0 = a, 255 = b
float ease(float cur, float target, float k = 0.35f);

void background();
void statusBar(const char* title, uint16_t accent, const char* badge = nullptr);
struct Hint { const char* key; const char* label; };
void hints(std::initializer_list<Hint> h);
void toast(const char* msg, uint16_t color = C::TEXT);
void busy(uint16_t accent);   // small spinner in the status bar
void chevron(int x, int cy, uint16_t color);
#define SEP "  \xf8  "  // Font0 middle dot (M5GFX draws high glyphs shifted by one)

void icon(Icon ic, int cx, int cy, int s, uint16_t color, uint16_t bg);
void iconBubble(Icon ic, int x, int y, int size, uint16_t accent);

void spinner(int cx, int cy, int r, uint16_t color, int thick = 3);
void progressRing(int cx, int cy, int r, float p, uint16_t color, int thick = 4);
void signalBars(int x, int y, int rssi, uint16_t color);  // 13x10
uint16_t rssiColor(int rssi);
int  rssiPercent(int rssi);
void bar(int x, int y, int w, int h, float p, uint16_t color);
void slider(int x, int y, int w, float v, uint16_t accent);
void toggle(int x, int y, bool on, uint16_t accent);
int  chip(int x, int y, const char* text, uint16_t fg, uint16_t bg);  // returns width
String ellipsize(const String& s, int maxW);
void emptyState(Icon ic, const char* title, const char* sub, uint16_t accent);
void card(int x, int y, int w, int h, uint16_t accent, bool lit = false);

// Vertical list with an animated highlight and a slim scrollbar.
struct List {
  int sel = 0, top = 0, count = 0;
  int rowH = 25;
  float hy = 0;
  uint16_t accent = C::CYAN;
  int visible() const { return (BOTTOM - TOP - 2) / rowH; }
  // Returns true if the key moved the selection.
  bool nav(int dir);     // +1 / -1
  bool page(int dir);
  void clamp();
  void draw(const std::function<void(int i, int x, int y, int w, int h, bool sel)>& row);
};
void row(int x, int y, int w, int h, bool sel, Icon ic, uint16_t iconColor,
         const String& title, const String& sub, const String& right = "",  // ">" draws a chevron
         uint16_t rightColor = C::TEXT_DIM, int reserve = 0);
}  // namespace ui
