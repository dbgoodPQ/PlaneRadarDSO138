#pragma once

#ifdef PLANE_RADAR_CARDPUTER

#include "RemoteDisplay.h"

/**
 * The ScreenDriver external screen (XIAO ESP32-C6 + ILI9341 320x240), started
 * by displayInit(). Only the loop task uses it (LVGL flush, poll).
 */
RemoteDisplay& extScreen();

/** Re-send what the C6 forgets when it restarts (backlight level). */
void extScreenRestoreState();

#endif  // PLANE_RADAR_CARDPUTER
