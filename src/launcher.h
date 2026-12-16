#pragma once
#include "app.h"
// Draws the home carousel. pos is a fractional index (animates between apps).
void drawLauncher(const App* apps, int n, float pos);
void drawSplash(float t);  // boot intro, t: 0..1 animation progress
constexpr int kIntroPages = 4;
// Welcome tour page. slide = horizontal offset in px during page transitions.
void drawIntro(const App* apps, int n, int page, float slide, uint32_t ms);
