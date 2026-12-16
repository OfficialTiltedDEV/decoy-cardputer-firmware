// Host-side stand-in for <M5GFX.h>: same drawing engine and fonts, no hardware.
#pragma once
#include "WString_shim.h"
#include <lgfx/v1/platforms/device.hpp>
#include <lgfx/v1/platforms/common.hpp>
#include <lgfx/v1/LGFXBase.hpp>
#include <lgfx/v1/LGFX_Sprite.hpp>
using M5Canvas = lgfx::LGFX_Sprite;
using LovyanGFX = lgfx::LovyanGFX;
using namespace lgfx::v1::textdatum;
