#include "settings.h"
#include <M5Cardputer.h>
#include <Preferences.h>

namespace settings {
static Data s_data;
Data& get() { return s_data; }

void load() {
  Preferences p;
  p.begin("decoy", true);
  s_data.brightness = p.getUChar("bright", 160);
  s_data.keySound = p.getBool("ksound", false);
  s_data.introDone = p.getBool("intro", false);
  p.end();
}

void save() {
  Preferences p;
  p.begin("decoy", false);
  p.putUChar("bright", s_data.brightness);
  p.putBool("ksound", s_data.keySound);
  p.putBool("intro", s_data.introDone);
  p.end();
}

void applyBrightness() { M5Cardputer.Display.setBrightness(s_data.brightness); }
}
