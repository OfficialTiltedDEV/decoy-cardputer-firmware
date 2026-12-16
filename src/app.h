#pragma once
#include "ui.h"
#include "input.h"

// Every app runs its own loop and returns when the user backs out.
struct App {
  const char* name;
  const char* desc;
  Icon icon;
  uint16_t accent;
  void (*run)();
};

namespace sys {
void frame();   // refresh battery/status; call once per frame inside apps
}

void app_wifi();
void app_ble();
void app_ir();
void app_files();
void app_settings();
void app_qr();
void app_torch();
void app_clock();
void app_beacon();
void run_intro();   // welcome tour (main.cpp)
