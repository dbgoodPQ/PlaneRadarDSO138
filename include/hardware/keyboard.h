#pragma once

#ifdef PLANE_RADAR_CARDPUTER

#include <cstdint>

/**
 * Cardputer keyboard (read through M5Cardputer, which also handles the ADV's
 * TCA8418). The arrow keys are the ; . , / keys: with Fn held they always come
 * out as arrows; without Fn they come out as characters, and each screen
 * decides (the radar takes them as arrows, a text field types them).
 * Held arrows and Backspace repeat.
 */
namespace hardware::keyboard {

enum class Type : uint8_t {
  Char,       // printable character in `ch` (Shift applied)
  Up,         // Fn + ;
  Down,       // Fn + .
  Left,       // Fn + ,
  Right,      // Fn + /
  Enter,
  Backspace,  // Del key
  Tab,
  Esc,        // the ` key (Fn + ` types a backtick)
};

struct Key {
  Type type;
  char ch;  // Type::Char only
};

/** Scan the keyboard; call once per loop() (also updates M5's buttons). */
void update();

/** Next key press since update(); false when none is left. */
bool next(Key* out);

/** Plain ; . , / -> the arrow they carry (for screens without text input). */
Type asArrow(const Key& key);

}  // namespace hardware::keyboard

#endif  // PLANE_RADAR_CARDPUTER
