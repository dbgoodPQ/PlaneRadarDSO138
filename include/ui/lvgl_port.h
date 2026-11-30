#pragma once

#ifdef PLANE_RADAR_CARDPUTER
#include <lvgl.h>
#endif

namespace ui::lvgl_port {

/**
 * Create the LVGL display (flushing through LovyanGFX) and the touch input
 * device. Call once after displayInit() and touch init.
 */
void init();

/**
 * Run LVGL timers/redraws. Call often from loop(). Only call LVGL from the
 * loop task: LVGL is not thread-safe.
 */
void handle();

/**
 * Ignore the touch panel until the finger is lifted once. Use when opening a
 * screen with a long press, so the press is not taken as a tap on it.
 */
void ignoreTouchUntilRelease();

#ifdef PLANE_RADAR_CARDPUTER
// Cardputer build: two LVGL displays. The external screen is the default one
// (lv_obj_create(nullptr), lv_screen_active() and the keypad use it); the
// Cardputer's own 240x135 screen keeps one screen object for the whole run.

/** The Cardputer screen's (only) LVGL screen object. */
lv_obj_t* internalScreen();

/** Hand a key to the focused widget on the external screen (LV_KEY_* or a
 *  character). */
void sendKey(uint32_t key);

/** False while the external screen is unplugged or the C6 is down. */
bool extConnected();

/** True when the focused widget is a text field (keys type into it). */
bool focusedIsText();
#endif

}  // namespace ui::lvgl_port
