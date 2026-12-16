#include <WiFi.h>
#include <vector>
#include <algorithm>
#include "../app.h"

using namespace ui;

namespace {
struct Net {
  String ssid, bssid;
  int rssi;
  int ch;
  wifi_auth_mode_t auth;
};

const char* authName(wifi_auth_mode_t a) {
  switch (a) {
    case WIFI_AUTH_OPEN: return "Open";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Ent";
    case WIFI_AUTH_WPA3_PSK: return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    default: return "Other";
  }
}

const char* band(int ch) { return ch > 14 ? "5 GHz" : "2.4 GHz"; }

void detail(const Net& n) {
  const uint16_t A = C::CYAN;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e) || e.k == K::Ok) return;
    background();
    statusBar("Network", A);
    // signal gauge
    int cx = 44, cy = 68;
    progressRing(cx, cy, 30, rssiPercent(n.rssi) / 100.0f, rssiColor(n.rssi), 5);
    cv.setFont(&fonts::FreeSansBold9pt7b);
    cv.setTextDatum(middle_center);
    cv.setTextColor(C::TEXT);
    cv.drawString(String(n.rssi), cx, cy - 3);
    cv.setFont(&fonts::Font0);
    cv.setTextColor(C::TEXT_DIM);
    cv.drawString("dBm", cx, cy + 10);

    int x = 80;
    cv.setFont(&fonts::DejaVu12);
    cv.setTextDatum(top_left);
    cv.setTextColor(C::TEXT);
    cv.drawString(ellipsize(n.ssid.length() ? n.ssid : String("<hidden>"), W - x - 6), x, TOP + 6);
    struct KV { const char* k; String v; } kv[] = {
        {"BSSID", n.bssid},
        {"Channel", String(n.ch) + SEP + band(n.ch)},
        {"Security", authName(n.auth)},
        {"Signal", String(rssiPercent(n.rssi)) + "%"},
    };
    for (int i = 0; i < 4; ++i) {
      int y = TOP + 26 + i * 18;
      cv.setFont(&fonts::Font0);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString(kv[i].k, x, y);
      cv.setTextColor(C::TEXT);
      cv.drawString(kv[i].v, x + 52, y);
      if (i < 3) cv.drawFastHLine(x, y + 12, W - x - 8, C::SURFACE);
    }
    icon(n.auth == WIFI_AUTH_OPEN ? Icon::Unlock : Icon::Lock, W - 14, TOP + 12, 6,
         n.auth == WIFI_AUTH_OPEN ? C::WARN : C::TEXT_DIM, C::BG);
    hints({{"ESC", "back"}});
    present();
    delay(16);
  }
}
}  // namespace

void app_wifi() {
  const uint16_t A = C::CYAN;
  // Bring the radio up cleanly. The first scan on the ADV often comes back
  // empty if it starts before the modem has settled, so we disable modem
  // sleep, give it a moment, and auto-retry a couple of times below.
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect(false, true);
  delay(120);
  std::vector<Net> nets;
  List list;
  list.accent = A;
  bool scanning = true;
  int attempt = 1;
  const int kMaxAttempts = 3;
  uint32_t scanStart = millis();
  WiFi.scanNetworks(true, true);

  while (true) {
    sys::frame();
    if (scanning) {
      int r = WiFi.scanComplete();
      bool done = r >= 0 || r == WIFI_SCAN_FAILED;
      // An empty or failed early scan is common; try again before giving up.
      if (done && r <= 0 && attempt < kMaxAttempts) {
        WiFi.scanDelete();
        ++attempt;
        scanStart = millis();
        WiFi.scanNetworks(true, true);
        done = false;
      }
      if (done) {
        scanning = false;
        nets.clear();
        for (int i = 0; i < r; ++i)
          nets.push_back({WiFi.SSID(i), WiFi.BSSIDstr(i), WiFi.RSSI(i), WiFi.channel(i), WiFi.encryptionType(i)});
        std::sort(nets.begin(), nets.end(), [](const Net& a, const Net& b) { return a.rssi > b.rssi; });
        WiFi.scanDelete();
        list.count = nets.size();
        list.clamp();
        if (r == WIFI_SCAN_FAILED) toast("Scan failed", C::BAD);
        else toast((String(r) + (r == 1 ? " network" : " networks")).c_str(), C::GOOD);
      }
    }

    Ev e = input::poll();
    if (input::isBack(e)) break;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Left) list.page(-1);
    if (e.k == K::Right) list.page(1);
    if (e.k == K::Ok && !nets.empty()) detail(nets[list.sel]);
    if (e.k == K::Char && (e.c == 'r' || e.c == 'R') && !scanning) {
      scanning = true;
      attempt = 1;
      scanStart = millis();
      WiFi.scanNetworks(true, true);
    }

    background();
    char badge[12];
    snprintf(badge, sizeof badge, "%d", (int)nets.size());
    statusBar("WiFi", A, nets.empty() ? nullptr : badge);
    if (scanning) busy(A);

    if (nets.empty()) {
      if (scanning) {
        int cy = (TOP + BOTTOM) / 2 - 6;
        spinner(W / 2, cy, 16, A, 3);
        icon(Icon::Wifi, W / 2, cy, 7, A, C::BG2);
        cv.setFont(&fonts::DejaVu12);
        cv.setTextDatum(top_center);
        cv.setTextColor(C::TEXT);
        cv.drawString("Scanning", W / 2, cy + 24);
        cv.setFont(&fonts::Font0);
        cv.setTextColor(C::TEXT_DIM);
        String s = String((millis() - scanStart) / 1000.0f, 1) + " s";
        if (attempt > 1) s += "   try " + String(attempt) + "/" + String(kMaxAttempts);
        cv.drawString(s, W / 2, cy + 40);
      } else {
        emptyState(Icon::Wifi, "No networks found", "press R to scan again", A);
      }
    } else {
      list.draw([&](int i, int x, int y, int w, int h, bool sel) {
        const Net& n = nets[i];
        String sub = String("ch ") + n.ch + SEP + authName(n.auth);
        row(x, y, w, h, sel, n.auth == WIFI_AUTH_OPEN ? Icon::Unlock : Icon::Wifi,
            n.auth == WIFI_AUTH_OPEN ? C::WARN : A, n.ssid.length() ? n.ssid : String("<hidden>"), sub, "", 0, 26);
        signalBars(x + w - 22, y + 4, n.rssi, rssiColor(n.rssi));
        cv.setFont(&fonts::Font0);
        cv.setTextDatum(top_right);
        cv.setTextColor(C::TEXT_FAINT);
        cv.drawString(String(n.rssi), x + w - 7, y + 15);
      });
    }
    hints({{"\x18\x19", "move"}, {"OK", "details"}, {"R", "rescan"}, {"ESC", "back"}});
    present();
    delay(16);
  }
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
}
