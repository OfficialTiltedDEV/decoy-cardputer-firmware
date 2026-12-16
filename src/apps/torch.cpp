// A simple flashlight: a bright screen with a couple of colour/level options.
#include <M5Cardputer.h>
#include "../app.h"
#include "../settings.h"

using namespace ui;

void app_torch() {
  const uint16_t A = C::AMBER;
  uint8_t savedBright = settings::get().brightness;
  int level = 3;              // 0..3 -> brightness steps
  int tint = 0;              // 0 white, 1 warm, 2 red, 3 cyan
  const uint8_t steps[] = {60, 120, 190, 255};
  const uint16_t tints[] = {C::rgb(255, 255, 255), C::rgb(255, 214, 150), C::rgb(255, 60, 40), C::rgb(120, 220, 255)};
  const char* tintName[] = {"White", "Warm", "Red", "Cyan"};
  bool on = true;

  while (true) {
    sys::frame();
    Ev e = input::poll();
    if (input::isBack(e)) break;
    if (e.k == K::Ok) on = !on;
    if (e.k == K::Up && level < 3) level++;
    if (e.k == K::Down && level > 0) level--;
    if (e.k == K::Left) tint = (tint + 3) % 4;
    if (e.k == K::Right) tint = (tint + 1) % 4;
    M5Cardputer.Display.setBrightness(on ? steps[level] : 12);

    if (on) {
      cv.fillScreen(tints[tint]);
      // small readout so the controls are discoverable; dark on the light fill
      uint16_t ink = tint == 2 ? C::rgb(255, 210, 210) : C::rgb(40, 40, 40);
      cv.setFont(&fonts::Font0);
      cv.setTextDatum(bottom_center);
      cv.setTextColor(ink);
      cv.drawString("OK off    up/down brightness", W / 2, H - 15);
      cv.drawString("left/right colour    ESC back", W / 2, H - 4);
    } else {
      background();
      statusBar("Torch", A);
      emptyState(Icon::Sun, "Torch off", "press OK to turn on", A);
    }
    if (on) {
      cv.setTextDatum(top_right);
      cv.setTextColor(tint == 2 ? C::rgb(255, 210, 210) : C::rgb(60, 60, 60));
      cv.drawString(String(tintName[tint]) + "  " + String(steps[level] * 100 / 255) + "%", W - 6, 4);
    }
    present();
    delay(16);
  }
  M5Cardputer.Display.setBrightness(savedBright);
}
