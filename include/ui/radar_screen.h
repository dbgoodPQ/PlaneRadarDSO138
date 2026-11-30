#pragma once

#include <cstdint>

/**
 * The radar as an LVGL screen: the radar fills the left 2/3 of the panel, the
 * selected plane's details (ui::detail_panel) the right 1/3. LVGL draws it
 * through its partial buffer, so no full-frame buffer is needed.
 *
 * Tap a plane = select it (tap empty space to deselect). Tap the range
 * indicator (top right of the radar) = next range. The gear button (top-left
 * corner) = settings request (see takeSettingsRequest()).
 */
namespace ui::radar_screen {

/** Create the radar screen, load it, and delete the previous screen. */
void open();

/** False once another screen replaced (deleted) it. */
bool isOpen();

/** Cycle to the next range preset and redraw. */
void nextRange();

/** True once after the gear button was tapped. */
bool takeSettingsRequest();

/** Keyboard actions on the radar (Cardputer). */
enum class Nav : uint8_t {
  Up,         // move the selection to the closest plane in that direction
  Down,       //   (from the radar centre when nothing is selected)
  Left,
  Right,
  Next,       // next plane in distance order, nearest first (wraps)
  Nearest,    // the nearest plane
  Emergency,  // the next plane squawking an emergency
  Clear,      // no selection (the panel shows the summary)
  ZoomIn,     // smaller range
  ZoomOut,    // larger range
};

void navigate(Nav nav);

}  // namespace ui::radar_screen
