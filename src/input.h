#pragma once
#include <stdint.h>

// Cardputer navigation: ; up  . down  , left  / right  Enter ok  ` (Esc) back
enum class K : uint8_t { None, Up, Down, Left, Right, Ok, Back, Del, Tab, Char };
struct Ev {
  K k = K::None;
  char c = 0;     // printable character for K::Char (also set for arrows)
  bool fn = false;
  bool repeat = false;
};

namespace input {
void begin();
Ev poll();                        // call once per frame
bool isBack(const Ev& e);         // Back or Del
}
