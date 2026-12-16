#pragma once
#include <stdint.h>
namespace settings {
struct Data {
  uint8_t brightness = 160;  // 0..255
  bool keySound = false;
  bool introDone = false;   // welcome tour seen
};
void load();
void save();
Data& get();
void applyBrightness();
}
