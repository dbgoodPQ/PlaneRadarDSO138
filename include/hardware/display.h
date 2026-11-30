#pragma once

#include <cstdint>

#ifndef PLANE_RADAR_CARDPUTER
#include "hardware/lgfx_config.hpp"

extern LGFX tft;
#endif

/**
 * Start the panel(s) in the orientation from services::settings::flipScreen().
 * CYD: the ILI9341. Cardputer: the Cardputer's own screen and the external
 * ScreenDriver screen (the app runs on without the external one; it connects
 * by itself when it appears).
 */
void displayInit();

/** The rotation set by displayInit() (LovyanGFX / RemoteDisplay value). */
int displayRotation();

/** True when the (external) panel was started turned 180 degrees. */
bool displayFlipped();

/** Backlight, 0..255 (Cardputer: both screens). */
void displaySetBrightness(uint8_t level);
