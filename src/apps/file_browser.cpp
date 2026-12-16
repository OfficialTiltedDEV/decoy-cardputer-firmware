// Read-only file browser for the SD card and the internal flash (LittleFS).
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <LittleFS.h>
#include <vector>
#include <algorithm>
#include "../app.h"
#include "../../include/config.h"

using namespace ui;

namespace {
const uint16_t A = C::AMBER;
SPIClass g_sdSpi(HSPI);
bool g_sdTried = false, g_sdOk = false, g_lfsOk = false;

struct Entry {
  String name;
  bool dir;
  size_t size;
};

String human(uint64_t b) {
  char s[16];
  if (b < 1024) snprintf(s, sizeof s, "%u B", (unsigned)b);
  else if (b < 1024ULL * 1024) snprintf(s, sizeof s, "%.1f KB", b / 1024.0);
  else if (b < 1024ULL * 1024 * 1024) snprintf(s, sizeof s, "%.1f MB", b / 1048576.0);
  else snprintf(s, sizeof s, "%.1f GB", b / 1073741824.0);
  return s;
}

String ext(const String& n) {
  int d = n.lastIndexOf('.');
  if (d < 0) return "";
  String e = n.substring(d + 1);
  e.toLowerCase();
  return e;
}

bool isText(const String& e) {
  static const char* t[] = {"txt", "md", "csv", "json", "log", "ini", "cfg", "conf", "xml", "html",
                            "htm", "js", "css", "py", "c", "h", "cpp", "yaml", "yml", "sub", "ir", "sh"};
  for (auto x : t) if (e == x) return true;
  return false;
}
bool isImage(const String& e) { return e == "png" || e == "jpg" || e == "jpeg" || e == "bmp" || e == "gif"; }

Icon iconFor(const Entry& en) {
  if (en.dir) return Icon::Folder;
  String e = ext(en.name);
  if (isText(e)) return Icon::FileText;
  if (isImage(e)) return Icon::Image;
  return Icon::File;
}
uint16_t colorFor(const Entry& en) {
  if (en.dir) return A;
  String e = ext(en.name);
  if (isText(e)) return C::CYAN;
  if (isImage(e)) return C::ROSE;
  return C::TEXT_DIM;
}

bool listDir(fs::FS& fs, const String& path, std::vector<Entry>& out) {
  out.clear();
  File d = fs.open(path);
  if (!d || !d.isDirectory()) return false;
  File f = d.openNextFile();
  while (f && out.size() < 400) {
    String n = f.name();
    int s = n.lastIndexOf('/');
    if (s >= 0) n = n.substring(s + 1);
    out.push_back({n, f.isDirectory(), f.isDirectory() ? 0 : (size_t)f.size()});
    f = d.openNextFile();
  }
  std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) {
    if (a.dir != b.dir) return a.dir;
    String x = a.name, y = b.name;
    x.toLowerCase();
    y.toLowerCase();
    return x < y;
  });
  return true;
}

String joinPath(const String& dir, const String& name) { return dir == "/" ? "/" + name : dir + "/" + name; }

// ----------------------------------------------------------------- viewers
void viewText(fs::FS& fs, const String& path, const String& name) {
  File f = fs.open(path);
  if (!f) { toast("Can't open file", C::BAD); return; }
  size_t total = f.size();
  const size_t kMax = 24 * 1024;
  std::vector<String> lines;
  String cur;
  const int cols = 37;
  size_t n = 0;
  while (f.available() && n < kMax) {
    char c = f.read();
    ++n;
    if (c == '\r') continue;
    if (c == '\t') c = ' ';
    if (c == '\n' || cur.length() >= cols) {
      lines.push_back(cur);
      cur = "";
      if (c == '\n') continue;
    }
    cur += (c >= 32 && c < 127) ? c : '.';
  }
  if (cur.length()) lines.push_back(cur);
  f.close();
  bool truncated = total > kMax;
  if (lines.empty()) lines.push_back("(empty file)");

  int top = 0;
  const int rows = 11;
  float sy = 0;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) return;
    int maxTop = std::max(0, (int)lines.size() - rows);
    if (e.k == K::Down) top = std::min(top + 1, maxTop);
    if (e.k == K::Up) top = std::max(top - 1, 0);
    if (e.k == K::Right || e.k == K::Char && e.c == ' ') top = std::min(top + rows, maxTop);
    if (e.k == K::Left) top = std::max(top - rows, 0);
    sy = ease(sy, (float)top, 0.5f);

    background();
    statusBar(ellipsize(name, 150).c_str(), A, truncated ? "24 KB" : nullptr);
    cv.fillSmoothRoundRect(3, TOP + 2, W - 10, BOTTOM - TOP - 3, 6, blend(C::BG, C::SURFACE, 160));
    cv.setClipRect(3, TOP + 4, W - 10, BOTTOM - TOP - 7);
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_left);
    int first = (int)sy;
    float frac = sy - first;
    for (int i = 0; i <= rows; ++i) {
      int li = first + i;
      if (li >= (int)lines.size()) break;
      int y = TOP + 5 + (int)((i - frac) * 9);
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawRightString(String(li + 1), 22, y);
      cv.setTextColor(C::TEXT);
      cv.drawString(lines[li], 27, y);
    }
    cv.clearClipRect();
    if ((int)lines.size() > rows) {
      int trackH = BOTTOM - TOP - 6;
      int th = std::max(8, trackH * rows / (int)lines.size());
      int ty = TOP + 3 + (trackH - th) * top / std::max(1, maxTop);
      cv.fillSmoothRoundRect(W - 5, TOP + 3, 3, trackH, 1, C::SURFACE);
      cv.fillSmoothRoundRect(W - 5, ty, 3, th, 1, A);
    }
    char pos[24];
    snprintf(pos, sizeof pos, "%d/%d", std::min(top + rows, (int)lines.size()), (int)lines.size());
    hints({{"\x18\x19", "scroll"}, {"\x11\x10", "page"}, {"ESC", "back"}});
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(middle_right);
    cv.setTextColor(C::TEXT_FAINT);
    cv.drawString(pos, W - 4, H - 6);
    present();
    delay(16);
  }
}

void viewHex(fs::FS& fs, const String& path, const String& name, size_t size) {
  File f = fs.open(path);
  if (!f) { toast("Can't open file", C::BAD); return; }
  const int perRow = 8, rows = 11;
  size_t off = 0;
  uint8_t buf[perRow * rows];
  bool dirty = true;
  int got = 0;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) break;
    size_t last = size > (size_t)perRow * rows ? ((size - perRow * rows + perRow - 1) / perRow) * perRow : 0;
    if (e.k == K::Down && off < last) { off += perRow; dirty = true; }
    if (e.k == K::Up && off >= (size_t)perRow) { off -= perRow; dirty = true; }
    if (e.k == K::Right) { off = std::min(last, off + perRow * rows); dirty = true; }
    if (e.k == K::Left) { off = off > (size_t)perRow * rows ? off - perRow * rows : 0; dirty = true; }
    if (dirty) {
      f.seek(off);
      got = f.read(buf, sizeof buf);
      dirty = false;
    }
    background();
    statusBar(ellipsize(name, 130).c_str(), A, human(size).c_str());
    cv.fillSmoothRoundRect(3, TOP + 2, W - 6, BOTTOM - TOP - 3, 6, blend(C::BG, C::SURFACE, 160));
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(top_left);
    for (int r = 0; r * perRow < got; ++r) {
      int y = TOP + 5 + r * 9;
      char a[12];
      snprintf(a, sizeof a, "%06X", (unsigned)(off + r * perRow));
      cv.setTextColor(C::TEXT_FAINT);
      cv.drawString(a, 7, y);
      for (int c = 0; c < perRow && r * perRow + c < got; ++c) {
        uint8_t b = buf[r * perRow + c];
        char h[4];
        snprintf(h, sizeof h, "%02X", b);
        cv.setTextColor(b == 0 ? C::TEXT_FAINT : C::TEXT);
        cv.drawString(h, 48 + c * 16 + (c >= 4 ? 4 : 0), y);
        cv.setTextColor(b >= 32 && b < 127 ? C::CYAN : C::TEXT_FAINT);
        char ch[2] = {(char)(b >= 32 && b < 127 ? b : '.'), 0};
        cv.drawString(ch, 184 + c * 6, y);
      }
    }
    hints({{"\x18\x19", "scroll"}, {"\x11\x10", "page"}, {"ESC", "back"}});
    present();
    delay(16);
  }
  f.close();
}

// ----------------------------------------------------------------- browser
void browse(fs::FS& fs, const char* label) {
  String path = "/";
  std::vector<Entry> entries;
  std::vector<int> selStack;
  List list;
  list.accent = A;
  bool ok = listDir(fs, path, entries);
  list.count = entries.size();

  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) {
      if (path == "/") return;
      path = path.substring(0, path.lastIndexOf('/'));
      if (path == "") path = "/";
      ok = listDir(fs, path, entries);
      list.count = entries.size();
      list.sel = selStack.empty() ? 0 : selStack.back();
      if (!selStack.empty()) selStack.pop_back();
      list.clamp();
      list.hy = list.sel * list.rowH;
    }
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Left) list.page(-1);
    if (e.k == K::Right) list.page(1);
    if (e.k == K::Ok && !entries.empty()) {
      const Entry en = entries[list.sel];
      String p = joinPath(path, en.name);
      if (en.dir) {
        selStack.push_back(list.sel);
        path = p;
        ok = listDir(fs, path, entries);
        list.count = entries.size();
        list.sel = list.top = 0;
        list.hy = 0;
      } else if (isText(ext(en.name)) || en.size == 0) {
        viewText(fs, p, en.name);
      } else {
        viewHex(fs, p, en.name, en.size);
      }
    }

    background();
    statusBar(label, A);
    // breadcrumb, trimmed from the left
    cv.setFont(&fonts::Font0);
    String crumb = path;
    while (crumb.length() > 1 && cv.textWidth(crumb) > 120) crumb = ".." + crumb.substring(3);
    cv.setTextDatum(middle_right);
    cv.setTextColor(C::TEXT_DIM);
    cv.drawString(crumb, W - 50, 10);

    if (!ok) emptyState(Icon::Folder, "Can't read folder", path.c_str(), A);
    else if (entries.empty()) emptyState(Icon::Folder, "Empty folder", "nothing in here yet", A);
    else
      list.draw([&](int i, int x, int y, int w, int h, bool sel) {
        const Entry& en = entries[i];
        String sub = en.dir ? String("Folder") : ext(en.name).length() ? ext(en.name) + " file" : String("File");
        sub.toUpperCase();
        row(x, y, w, h, sel, iconFor(en), colorFor(en), en.name, sub, en.dir ? String(">") : human(en.size),
            en.dir ? A : C::TEXT_DIM);
      });
    hints({{"\x18\x19", "move"}, {"OK", "open"}, {"ESC", path == "/" ? "back" : "up"}});
    present();
    delay(16);
  }
}

bool mountSd() {
  if (!g_sdTried) {
    g_sdTried = true;
    g_sdSpi.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
    g_sdOk = SD.begin(SD_CS_PIN, g_sdSpi, 25000000);
  }
  if (!g_sdOk || SD.cardType() == CARD_NONE) { g_sdTried = false; g_sdOk = false; SD.end(); }
  return g_sdOk;
}
}  // namespace

void app_files() {
  g_lfsOk = LittleFS.begin(false);  // never format: this browser is read-only
  mountSd();
  List list;
  list.accent = A;
  list.count = 2;
  list.rowH = 34;
  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) break;
    if (e.k == K::Up) list.nav(-1);
    if (e.k == K::Down) list.nav(1);
    if (e.k == K::Char && (e.c == 'r' || e.c == 'R')) {
      g_sdTried = false;
      toast(mountSd() ? "SD card mounted" : "No SD card found", g_sdOk ? C::GOOD : C::BAD);
    }
    if (e.k == K::Ok) {
      if (list.sel == 0) {
        if (mountSd()) browse(SD, "SD card");
        else toast("No SD card found", C::BAD);
      } else {
        if (g_lfsOk) browse(LittleFS, "Flash");
        else toast("Flash storage not formatted", C::WARN);
      }
    }
    background();
    statusBar("Files", A);
    list.draw([&](int i, int x, int y, int w, int h, bool sel) {
      bool mounted = i == 0 ? g_sdOk : g_lfsOk;
      uint64_t total = 0, used = 0;
      if (mounted) {
        if (i == 0) { total = SD.totalBytes(); used = SD.usedBytes(); }
        else { total = LittleFS.totalBytes(); used = LittleFS.usedBytes(); }
      }
      String sub = mounted ? human(total - used) + " free of " + human(total) : String(i == 0 ? "Not inserted" : "Not formatted");
      iconBubble(i == 0 ? Icon::Sd : Icon::Chip, x + 8, y + 6, 22, mounted ? A : C::TEXT_FAINT);
      cv.setFont(&fonts::DejaVu12);
      cv.setTextDatum(top_left);
      cv.setTextColor(sel ? C::TEXT : C::TEXT_DIM);
      cv.drawString(i == 0 ? "SD card" : "Internal flash", x + 38, y + 2);
      cv.setFont(&fonts::Font0);
      if (mounted) {
        float p = total ? (float)used / total : 0;
        cv.setTextDatum(top_right);
        cv.setTextColor(sel ? A : C::TEXT_FAINT);
        cv.drawString(String((int)(p * 100 + 0.5f)) + "% used", x + w - 10, y + 5);
        bar(x + 38, y + 16, w - 48, 4, p, p > 0.9f ? C::BAD : A);
        cv.setTextDatum(top_left);
        cv.setTextColor(C::TEXT_FAINT);
        cv.drawString(sub, x + 38, y + 23);
      } else {
        cv.setTextDatum(top_left);
        cv.setTextColor(C::TEXT_FAINT);
        cv.drawString(sub + SEP + (i == 0 ? "R to retry" : "read-only"), x + 38, y + 18);
      }
    });
    hints({{"\x18\x19", "move"}, {"OK", "open"}, {"R", "remount"}, {"ESC", "home"}});
    present();
    delay(16);
  }
  LittleFS.end();
}
