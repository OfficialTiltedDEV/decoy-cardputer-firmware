// Renders Decoy screens on a PC with the firmware's own UI kit (src/ui.cpp,
// src/launcher.cpp) and M5GFX fonts, using sample data in place of radios/SD.
// The per-app screens mirror the drawing code in src/apps/*.cpp.
#include "../../src/ui.h"
#include "../../src/launcher.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cmath>

using namespace ui;

// launcher.cpp references these through kApps in main.cpp; stub them here.
void app_wifi() {}
void app_ble() {}
void app_ir() {}
void app_files() {}
void app_settings() {}
void app_qr() {}
void app_torch() {}
void app_clock() {}

static const App kApps[] = {
    {"WiFi", "Scan nearby networks", Icon::Wifi, C::CYAN, app_wifi},
    {"Bluetooth", "Discover BLE devices", Icon::Bluetooth, C::INDIGO, app_ble},
    {"IR Remote", "TV power, hex codes, replay", Icon::Remote, C::ROSE, app_ir},
    {"Files", "Browse SD card & flash", Icon::Folder, C::AMBER, app_files},
    {"QR Code", "Make a QR from text or a URL", Icon::Qr, C::INDIGO, app_qr},
    {"Torch", "Turn the screen into a light", Icon::Sun, C::AMBER, app_torch},
    {"Clock", "Clock and stopwatch", Icon::Clock, C::EMERALD, app_clock},
    {"Settings", "Display, sound, device info", Icon::Gear, C::EMERALD, app_settings},
};
static constexpr int kN = sizeof(kApps) / sizeof(kApps[0]);

static void save(const char* name) {
  FILE* f = fopen(name, "wb");
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      uint16_t c = cv.readPixel(x, y);
      unsigned char rgb[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2),
                              (unsigned char)((c & 31) << 3)};
      fwrite(rgb, 1, 3, f);
    }
  fclose(f);
}

static void settle(List& l) { l.hy = l.sel * l.rowH; }

struct Net { const char* ssid; int ch; const char* auth; int rssi; bool open; };
static const Net kNets[] = {
    {"Basement-5G", 36, "WPA2", -44, false}, {"TheLAN", 6, "WPA2/WPA3", -58, false},
    {"Coffee Guest", 11, "Open", -66, true}, {"DIRECT-7F-Printer", 1, "WPA2", -79, false},
    {"<hidden>", 6, "WPA2", -85, false}, {"NETGEAR41", 3, "WPA2", -88, false},
};

static void wifiList() {
  background();
  statusBar("WiFi", C::CYAN, "6");
  busy(C::CYAN);
  List l; l.accent = C::CYAN; l.count = 6; l.sel = 1; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    const Net& n = kNets[i];
    row(x, y, w, h, sel, n.open ? Icon::Unlock : Icon::Wifi, n.open ? C::WARN : C::CYAN, n.ssid,
        String("ch ") + n.ch + SEP + n.auth, "", 0, 26);
    signalBars(x + w - 22, y + 4, n.rssi, rssiColor(n.rssi));
    cv.setFont(&fonts::Font0); cv.setTextDatum(top_right); cv.setTextColor(C::TEXT_FAINT);
    cv.drawString(String(n.rssi), x + w - 7, y + 15);
  });
  hints({{"\x18\x19", "move"}, {"OK", "details"}, {"R", "rescan"}, {"ESC", "back"}});
}

static void detailCommon(const char* title, int rssi, const char* name, const char* k[4], String v[4]) {
  background();
  statusBar(title, C::CYAN);
  int cx = 44, cy = 68;
  progressRing(cx, cy, 30, rssiPercent(rssi) / 100.0f, rssiColor(rssi), 5);
  cv.setFont(&fonts::FreeSansBold9pt7b); cv.setTextDatum(middle_center); cv.setTextColor(C::TEXT);
  cv.drawString(String(rssi), cx, cy - 3);
  cv.setFont(&fonts::Font0); cv.setTextColor(C::TEXT_DIM); cv.drawString("dBm", cx, cy + 10);
  int x = 80;
  cv.setFont(&fonts::DejaVu12); cv.setTextDatum(top_left); cv.setTextColor(C::TEXT);
  cv.drawString(name, x, TOP + 6);
  for (int i = 0; i < 4; ++i) {
    int y = TOP + 26 + i * 18;
    cv.setFont(&fonts::Font0); cv.setTextColor(C::TEXT_FAINT); cv.drawString(k[i], x, y);
    cv.setTextColor(C::TEXT); cv.drawString(v[i], x + 52, y);
    if (i < 3) cv.drawFastHLine(x, y + 12, W - x - 8, C::SURFACE);
  }
  icon(Icon::Lock, W - 14, TOP + 12, 6, C::TEXT_DIM, C::BG);
  hints({{"ESC", "back"}});
}

static void wifiDetail() {
  const char* k[4] = {"BSSID", "Channel", "Security", "Signal"};
  String v[4] = {"3C:84:6A:1F:22:9B", "6  \xf8  2.4 GHz", "WPA2/WPA3", "67%"};
  detailCommon("Network", -58, "TheLAN", k, v);
}

static void bleList() {
  struct D { const char* t; const char* sub; int rssi; } d[] = {
      {"AirPods Pro", "Apple  \xf8  5e:21:9a:c0:11:7d", -51}, {"Galaxy Watch5", "Samsung  \xf8  e4:7d:bd:02:9c:3a", -63},
      {"Apple device", "Apple  \xf8  71:3f:08:aa:41:c2", -70}, {"MX Keys", "d1:a8:33:5b:e0:19", -77},
      {"Unknown", "c3:00:5a:17:8e:44", -90}};
  background();
  statusBar("Bluetooth", C::INDIGO, "5");
  busy(C::INDIGO);
  List l; l.accent = C::INDIGO; l.count = 5; l.sel = 0; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    row(x, y, w, h, sel, Icon::Bluetooth, C::INDIGO, d[i].t, d[i].sub, "", 0, 26);
    signalBars(x + w - 22, y + 4, d[i].rssi, rssiColor(d[i].rssi));
    cv.setFont(&fonts::Font0); cv.setTextDatum(top_right); cv.setTextColor(C::TEXT_FAINT);
    cv.drawString(String(d[i].rssi), x + w - 7, y + 15);
  });
  hints({{"\x18\x19", "move"}, {"OK", "info"}, {"P", "pause"}, {"C", "clear"}});
}

static void irMenu() {
  struct It { Icon ic; const char* t; const char* s; } it[] = {
      {Icon::Tv, "TV power", "Power codes for common brands"}, {Icon::Bolt, "Send all", "Cycle every TV power code"},
      {Icon::Hex, "Custom code", "NEC, Samsung, Sony or LG hex"}, {Icon::Record, "Record & replay", "Needs an IR receiver"}};
  background();
  statusBar("IR Remote", C::ROSE);
  List l; l.accent = C::ROSE; l.count = 4; l.sel = 0; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    row(x, y, w, h, sel, it[i].ic, C::ROSE, it[i].t, it[i].s, sel ? ">" : "", C::ROSE);
  });
  hints({{"\x18\x19", "move"}, {"OK", "open"}, {"ESC", "home"}});
}

static void irCustom() {
  const uint16_t A = C::ROSE;
  const char* names[] = {"NEC", "Samsung", "Sony", "LG"};
  background();
  statusBar("Custom code", A);
  cv.setFont(&fonts::Font0);
  int sx = 10, sy = TOP + 8, segW = (W - 20) / 4, pi = 0;
  cv.fillSmoothRoundRect(sx, sy, W - 20, 16, 8, C::SURFACE);
  cv.fillSmoothRoundRect(sx + pi * segW + 1, sy + 1, segW - 2, 14, 7, A);
  for (int i = 0; i < 4; ++i) {
    cv.setTextDatum(middle_center); cv.setTextColor(i == pi ? C::BG : C::TEXT_DIM);
    cv.drawString(names[i], sx + i * segW + segW / 2, sy + 8);
  }
  int fx = 10, fy = TOP + 34, fw = W - 20, fh = 30;
  cv.fillSmoothRoundRect(fx, fy, fw, fh, 8, blend(C::BORDER, A, 140));
  cv.fillSmoothRoundRect(fx + 1, fy + 1, fw - 2, fh - 2, 7, C::SURFACE);
  cv.setFont(&fonts::FreeSansBold9pt7b); cv.setTextDatum(middle_left); cv.setTextColor(C::TEXT_FAINT);
  int px = fx + 10 + cv.drawString("0x", fx + 10, fy + fh / 2);
  cv.setTextColor(C::TEXT);
  int tw = cv.drawString("20DF10EF", px + 2, fy + fh / 2);
  cv.fillRect(px + 3 + tw, fy + 8, 2, fh - 16, A);
  cv.setFont(&fonts::Font0); cv.setTextDatum(top_left); cv.setTextColor(C::TEXT_FAINT);
  cv.drawString("Type hex digits" SEP "38 kHz carrier", 12, fy + fh + 8);
  hints({{"\x11\x10", "protocol"}, {"OK", "send"}, {"ESC", "back"}});
}

static void irSendAll() {
  const uint16_t A = C::ROSE;
  float p = 0.58f;
  background();
  statusBar("Send all", A);
  int cx = 60, cy = 68;
  progressRing(cx, cy, 32, p, A, 6);
  cv.setFont(&fonts::FreeSansBold9pt7b); cv.setTextDatum(middle_center); cv.setTextColor(C::TEXT);
  cv.drawString("58%", cx, cy);
  cv.setTextDatum(top_left);
  cv.setFont(&fonts::Font0); cv.setTextColor(C::TEXT_FAINT); cv.drawString("NOW SENDING", 112, 40);
  cv.setFont(&fonts::FreeSansBold9pt7b); cv.setTextColor(C::TEXT); cv.drawString("Panasonic", 112, 52);
  cv.setFont(&fonts::Font0); cv.setTextColor(C::TEXT_DIM); cv.drawString("4 of 6  \xf8  PANASONIC", 112, 76);
  bar(112, 90, 112, 4, p, A);
  hints({{"ESC", "stop"}});
}

static void filesPicker() {
  const uint16_t A = C::AMBER;
  background();
  statusBar("Files", A);
  List l; l.accent = A; l.count = 2; l.rowH = 34; l.sel = 0; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    bool mounted = true;
    float used = i == 0 ? 0.31f : 0.07f;
    const char* sub = i == 0 ? "20.6 GB free of 29.7 GB" : "1.4 MB free of 1.5 MB";
    iconBubble(i == 0 ? Icon::Sd : Icon::Chip, x + 8, y + 6, 22, mounted ? A : C::TEXT_FAINT);
    cv.setFont(&fonts::DejaVu12); cv.setTextDatum(top_left); cv.setTextColor(sel ? C::TEXT : C::TEXT_DIM);
    cv.drawString(i == 0 ? "SD card" : "Internal flash", x + 38, y + 2);
    cv.setFont(&fonts::Font0); cv.setTextDatum(top_right); cv.setTextColor(sel ? A : C::TEXT_FAINT);
    cv.drawString(String((int)(used * 100 + 0.5f)) + "% used", x + w - 10, y + 5);
    bar(x + 38, y + 16, w - 48, 4, used, A);
    cv.setTextDatum(top_left); cv.setTextColor(C::TEXT_FAINT);
    cv.drawString(sub, x + 38, y + 23);
  });
  hints({{"\x18\x19", "move"}, {"OK", "open"}, {"R", "remount"}, {"ESC", "home"}});
}

static void filesBrowse() {
  const uint16_t A = C::AMBER;
  struct E { const char* n; Icon ic; uint16_t c; const char* sub; const char* r; } e[] = {
      {"ir_codes", Icon::Folder, A, "FOLDER", ">"}, {"logs", Icon::Folder, A, "FOLDER", ">"},
      {"notes.txt", Icon::FileText, C::CYAN, "TXT FILE", "2.1 KB"}, {"wallpaper.png", Icon::Image, C::ROSE, "PNG FILE", "48.3 KB"},
      {"firmware.bin", Icon::File, C::TEXT_DIM, "BIN FILE", "1.3 MB"}};
  background();
  statusBar("SD card", A);
  cv.setFont(&fonts::Font0); cv.setTextDatum(middle_right); cv.setTextColor(C::TEXT_DIM);
  cv.drawString("/", W - 50, 10);
  List l; l.accent = A; l.count = 5; l.sel = 2; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    row(x, y, w, h, sel, e[i].ic, e[i].c, e[i].n, e[i].sub, e[i].r, e[i].ic == Icon::Folder ? A : C::TEXT_DIM);
  });
  hints({{"\x18\x19", "move"}, {"OK", "open"}, {"ESC", "back"}});
}

static void textView() {
  const uint16_t A = C::AMBER;
  const char* lines[] = {"# Decoy notes", "", "Cardputer ADV keys:", "  ; up   . down", "  , left / right",
                         "  Enter = open, Esc = back", "", "TODO", "- verify SD pins on ADV", "- add IR receiver on G1",
                         "- check screen rotation", "- battery calibration"};
  background();
  statusBar("notes.txt", A);
  cv.fillSmoothRoundRect(3, TOP + 2, W - 10, BOTTOM - TOP - 3, 6, blend(C::BG, C::SURFACE, 160));
  cv.setFont(&fonts::Font0); cv.setTextDatum(top_left);
  for (int i = 0; i < 11; ++i) {
    int y = TOP + 5 + i * 9;
    cv.setTextColor(C::TEXT_FAINT); cv.drawRightString(String(i + 1), 22, y);
    cv.setTextColor(C::TEXT); cv.drawString(lines[i], 27, y);
  }
  cv.fillSmoothRoundRect(W - 5, TOP + 3, 3, BOTTOM - TOP - 6, 1, C::SURFACE);
  cv.fillSmoothRoundRect(W - 5, TOP + 3, 3, 70, 1, A);
  hints({{"\x18\x19", "scroll"}, {"\x11\x10", "page"}, {"ESC", "back"}});
  cv.setFont(&fonts::Font0); cv.setTextDatum(middle_right); cv.setTextColor(C::TEXT_FAINT);
  cv.drawString("11/58", W - 4, H - 6);
}

static void settingsScreen() {
  const uint16_t A = C::EMERALD;
  background();
  statusBar("Settings", A);
  List l; l.accent = A; l.count = 4; l.sel = 0; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    switch (i) {
      case 0: row(x, y, w, h, sel, Icon::Sun, A, "Brightness", "62%", "", 0, 74);
              slider(x + w - 76, y + h / 2 - 4, 66, 0.62f, A); break;
      case 1: row(x, y, w, h, sel, Icon::Speaker, A, "Key sound", "Click on every key", "", 0, 34);
              toggle(x + w - 30, y + h / 2 - 6, true, A); break;
      case 2: row(x, y, w, h, sel, Icon::Info, A, "About", "Chip, memory, battery", "", A); break;
      case 3: row(x, y, w, h, sel, Icon::Power, C::BAD, "Reboot", "Restart the device", "", C::BAD); break;
    }
  });
  hints({{"\x18\x19", "move"}, {"\x11\x10", "adjust"}, {"ESC", "save & home"}});
}

static void rebootConfirm() {
  const uint16_t A = C::EMERALD, accent = C::BAD;
  background();
  statusBar("Settings", A);
  int x = 22, y = TOP + 8, w = W - 44, h = 92;
  cv.fillSmoothRoundRect(x, y, w, h, 12, C::BORDER);
  cv.fillSmoothRoundRect(x + 1, y + 1, w - 2, h - 2, 11, C::SURFACE);
  uint16_t bub = blend(C::SURFACE, accent, 60);
  cv.fillSmoothCircle(x + 20, y + 20, 11, bub);
  icon(Icon::Power, x + 20, y + 20, 6, accent, bub);
  cv.setFont(&fonts::FreeSansBold9pt7b); cv.setTextDatum(middle_left); cv.setTextColor(C::TEXT);
  cv.drawString("Reboot?", x + 38, y + 20);
  cv.setFont(&fonts::Font0); cv.setTextDatum(top_left); cv.setTextColor(C::TEXT_DIM);
  cv.drawString("The device will restart now.", x + 12, y + 40);
  int bw = (w - 30) / 2, by = y + h - 28;
  cv.fillSmoothRoundRect(x + 10, by, bw, 20, 10, C::SURFACE_HI);
  cv.fillSmoothRoundRect(x + 20 + bw, by, bw, 20, 10, accent);
  cv.setFont(&fonts::DejaVu12); cv.setTextDatum(middle_center);
  cv.setTextColor(C::TEXT_DIM); cv.drawString("Cancel", x + 10 + bw / 2, by + 10);
  cv.setTextColor(C::BG); cv.drawString("Reboot", x + 20 + bw + bw / 2, by + 10);
  hints({{"\x11\x10", "choose"}, {"OK", "confirm"}, {"ESC", "cancel"}});
}

static void bleInspect() {
  const uint16_t A = C::CYAN;
  struct F { const char* type; const char* name; const char* val; } f[] = {
      {"01", "Flags", "0x06"},
      {"FF", "Manufacturer data", "Apple  0C 0E 08 10 ..."},
      {"09", "Complete name", "\"Galaxy Watch5\""},
      {"03", "16-bit UUIDs", "FE 9F"},
      {"0A", "TX power level", "-21 dBm"},
  };
  background();
  statusBar("Raw AD", A, "31 B");
  const int rowH = 22;
  for (int i = 0; i < 4; ++i) {   // 4 fit; the real view scrolls the rest
    int y = TOP + 3 + i * rowH;
    cv.fillSmoothRoundRect(3, y, W - 10, rowH - 2, 6, C::SURFACE);
    chip(8, y + 2, f[i].type, C::BG, A);
    cv.setFont(&fonts::Font0); cv.setTextDatum(top_left); cv.setTextColor(C::TEXT_DIM);
    cv.drawString(f[i].name, 30, y + 3);
    cv.setFont(&fonts::DejaVu12); cv.setTextColor(C::TEXT);
    cv.drawString(f[i].val, 30, y + 11);
  }
  hints({{"\x18\x19", "scroll"}, {"OK", "back"}});
}

static void bleLogging() {
  struct D { const char* t; const char* sub; int rssi; } d[] = {
      {"AirPods Pro", "Apple  \xf8  5e:21:9a:c0:11:7d", -51}, {"Galaxy Watch5", "Samsung  \xf8  e4:7d:bd:02:9c:3a", -63},
      {"Apple device", "Apple  \xf8  71:3f:08:aa:41:c2", -70}, {"MX Keys", "d1:a8:33:5b:e0:19", -77}};
  background();
  statusBar("Bluetooth", C::INDIGO, "4");
  busy(C::INDIGO);
  chip(W - 108, 4, "REC", C::BG, C::BAD);
  cv.fillSmoothCircle(W - 108 - 6, 9, 2, C::BAD);
  List l; l.accent = C::INDIGO; l.count = 4; l.sel = 0; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    row(x, y, w, h, sel, Icon::Bluetooth, C::INDIGO, d[i].t, d[i].sub, "", 0, 26);
    signalBars(x + w - 22, y + 4, d[i].rssi, rssiColor(d[i].rssi));
    cv.setFont(&fonts::Font0); cv.setTextDatum(top_right); cv.setTextColor(C::TEXT_FAINT);
    cv.drawString(String(d[i].rssi), x + w - 7, y + 15);
  });
  hints({{"\x18\x19", "move"}, {"OK", "info"}, {"P", "pause"}, {"L", "stop log"}});
}

static void beaconBroadcast() {
  const uint16_t A = C::INDIGO;
  background();
  statusBar("iBeacon", A, "ON AIR");
  int cx = W / 2, cy = TOP + 28;
  for (int i = 0; i < 3; ++i) {
    float p = i * 0.33f + 0.1f;
    int r = 10 + (int)(26 * p);
    cv.fillArc(cx, cy, r - 2, r, 0, 360, blend(C::BG2, A, (uint8_t)(150 * (1 - p))));
  }
  cv.fillSmoothCircle(cx, cy, 11, A);
  icon(Icon::Bluetooth, cx, cy, 6, C::BG, A);
  int y = cy + 26;
  cv.fillSmoothRoundRect(10, y, W - 20, 50, 8, C::SURFACE);
  const char* lines[] = {"UUID   DEC01ADE-0000-...34FB", "Major 1   Minor 7", "Power -59 dBm"};
  cv.setFont(&fonts::Font0); cv.setTextDatum(top_left);
  for (int i = 0; i < 3; ++i) {
    cv.setTextColor(i == 0 ? C::TEXT : C::TEXT_DIM);
    cv.drawString(lines[i], 18, y + 6 + i * 13);
  }
  hints({{"OK", "stop"}, {"ESC", "back"}});
}

static void beaconMenu() {
  const uint16_t A = C::INDIGO;
  struct It { Icon ic; const char* t; const char* s; } it[] = {
      {Icon::Bluetooth, "iBeacon", "Apple-style UUID beacon"},
      {Icon::Hex, "Eddystone URL", "Broadcast a web link"},
      {Icon::FileText, "Named node", "A plain named advertiser"}};
  background();
  statusBar("BLE Beacon", A);
  List l; l.accent = A; l.count = 3; l.sel = 0; settle(l);
  l.draw([&](int i, int x, int y, int w, int h, bool sel) {
    row(x, y, w, h, sel, it[i].ic, A, it[i].t, it[i].s, sel ? ">" : "", A);
  });
  hints({{"\x18\x19", "move"}, {"OK", "broadcast"}, {"ESC", "home"}});
}

static void qrScreen() {
  const uint16_t A = C::INDIGO;
  const char* text = "https://officialtilteddev.github.io/decoy-cardputer-firmware/";
  background();
  int side = BOTTOM - TOP - 20;
  int qx = (W - side) / 2, qy = TOP + 2;
  cv.fillSmoothRoundRect(qx - 4, qy - 1, side + 8, side + 2, 5, C::TEXT);
  cv.qrcode(text, qx, qy, side, 4);
  cv.setFont(&fonts::Font0); cv.setTextDatum(top_center); cv.setTextColor(C::TEXT_DIM);
  cv.drawString(ellipsize(text, W - 20), W / 2, BOTTOM - 14);
  hints({{"ESC", "back"}});
}

static void torchScreen() {
  cv.fillScreen(C::rgb(255, 214, 150));
  uint16_t ink = C::rgb(40, 40, 40);
  cv.setFont(&fonts::Font0); cv.setTextDatum(bottom_center); cv.setTextColor(ink);
  cv.drawString("OK off    up/down brightness", W / 2, H - 15);
  cv.drawString("left/right colour    ESC back", W / 2, H - 4);
  cv.setTextDatum(top_right); cv.setTextColor(C::rgb(60, 60, 60));
  cv.drawString("Warm  75%", W - 6, 4);
}

static void clockScreen() {
  const uint16_t A = C::EMERALD;
  background();
  statusBar("Clock", A);
  cv.setFont(&fonts::Orbitron_Light_32); cv.setTextDatum(middle_center); cv.setTextColor(C::TEXT);
  cv.drawString("09:24", W / 2, TOP + 34);
  cv.setFont(&fonts::DejaVu18); cv.setTextColor(A); cv.drawString(":47", W / 2, TOP + 66);
  hints({{"any key", "back"}});
}

static void stopwatchScreen() {
  const uint16_t A = C::EMERALD;
  background();
  statusBar("Stopwatch", A, "RUN");
  cv.setFont(&fonts::Orbitron_Light_32); cv.setTextDatum(middle_center); cv.setTextColor(A);
  cv.drawString("1:08.3", W / 2, TOP + 36);
  progressRing(W / 2, TOP + 36, 44, 0.3f, blend(A, C::BG2, 120), 2);
  hints({{"OK", "stop"}, {"R", "reset"}, {"ESC", "back"}});
}

int main() {
  init(nullptr);
  battery = 82;
  if (getenv("INTRO")) {
    const float ts[] = {0.15f, 0.35f, 0.55f, 0.75f, 0.9f, 1.0f};
    char nm[32];
    for (int i = 0; i < 6; ++i) { drawSplash(ts[i]); snprintf(nm, sizeof nm, "boot_%d.ppm", i); save(nm); }
    for (int p = 0; p < kIntroPages; ++p) {
      drawIntro(kApps, kN, p, 0, 600); snprintf(nm, sizeof nm, "tour_%d.ppm", p); save(nm);
    }
    return 0;
  }
  if (getenv("BLE")) {
    beaconMenu(); save("b0_beacon_menu.ppm");
    beaconBroadcast(); save("b1_beacon_onair.ppm");
    bleInspect(); save("b2_inspect.ppm");
    bleLogging(); save("b3_logging.ppm");
    return 0;
  }
  if (getenv("NEW")) {
    drawLauncher(kApps, kN, 4); save("n0_home_qr.ppm");
    drawLauncher(kApps, kN, 6); save("n1_home_clock.ppm");
    qrScreen(); save("n2_qr.ppm");
    torchScreen(); save("n3_torch.ppm");
    clockScreen(); save("n4_clock.ppm");
    stopwatchScreen(); save("n5_stopwatch.ppm");
    return 0;
  }
  drawSplash(1.0f); save("00_splash.ppm");
  drawLauncher(kApps, kN, 0); save("01_home_wifi.ppm");
  drawLauncher(kApps, kN, 2); save("02_home_ir.ppm");
  drawLauncher(kApps, kN, 3.45f); save("03_home_sliding.ppm");
  wifiList(); save("04_wifi.ppm");
  wifiDetail(); save("05_wifi_detail.ppm");
  bleList(); toast("5 devices", C::GOOD); present(); save("06_ble.ppm");
  irMenu(); save("07_ir.ppm");
  irCustom(); save("08_ir_custom.ppm");
  irSendAll(); save("09_ir_sendall.ppm");
  filesPicker(); save("10_files.ppm");
  filesBrowse(); save("11_files_browse.ppm");
  textView(); save("12_text.ppm");
  settingsScreen(); save("13_settings.ppm");
  rebootConfirm(); save("14_reboot.ppm");
  return 0;
}
