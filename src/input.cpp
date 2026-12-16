#include "input.h"
#include <M5Cardputer.h>
#include "settings.h"

namespace input {
static Ev s_held;
static uint32_t s_pressAt = 0, s_lastRepeat = 0;

void begin() {}

static Ev translate(const Keyboard_Class::KeysState& ks) {
  Ev e;
  e.fn = ks.fn;
  if (ks.enter) { e.k = K::Ok; return e; }
  if (ks.del) { e.k = K::Del; return e; }
  if (ks.tab) { e.k = K::Tab; return e; }
  if (ks.space) { e.k = K::Char; e.c = ' '; return e; }
  if (ks.word.empty()) return e;
  char c = ks.word.back();
  e.c = c;
  switch (c) {
    case ';': e.k = K::Up; break;
    case '.': e.k = K::Down; break;
    case ',': e.k = K::Left; break;
    case '/': e.k = K::Right; break;
    case '`': case '~': e.k = K::Back; break;
    default: e.k = K::Char; break;
  }
  return e;
}

Ev poll() {
  M5Cardputer.update();
  auto& kb = M5Cardputer.Keyboard;
  uint32_t now = millis();
  if (kb.isChange()) {
    if (kb.isPressed()) {
      Ev e = translate(kb.keysState());
      s_held = e;
      s_pressAt = s_lastRepeat = now;
      if (e.k != K::None && settings::get().keySound) M5Cardputer.Speaker.tone(3800, 12);
      return e;
    }
    s_held = Ev();
    return Ev();
  }
  // auto-repeat for navigation keys and backspace
  bool repeatable = s_held.k == K::Up || s_held.k == K::Down || s_held.k == K::Left ||
                    s_held.k == K::Right || s_held.k == K::Del;
  if (repeatable && kb.isPressed() && now - s_pressAt > 380 && now - s_lastRepeat > 85) {
    s_lastRepeat = now;
    Ev e = s_held;
    e.repeat = true;
    return e;
  }
  return Ev();
}

bool isBack(const Ev& e) { return e.k == K::Back || (e.k == K::Del && !e.repeat); }
}  // namespace input
