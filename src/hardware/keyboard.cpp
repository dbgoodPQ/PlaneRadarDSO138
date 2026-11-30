// Cardputer-ADV build only (see platformio.ini build_src_filter).
#include "hardware/keyboard.h"

#include <Arduino.h>
#include <M5Cardputer.h>

#include "config.h"

namespace hardware::keyboard {

namespace {

constexpr int kQueueSize = 8;
Key s_queue[kQueueSize];
int s_head = 0;
int s_count = 0;

// The key being held, for auto-repeat (arrows and Backspace only).
bool s_held = false;
Key s_held_key = {};
unsigned long s_next_repeat_ms = 0;

void push(const Key& key) {
  if (s_count == kQueueSize) {
    return;  // the loop is busy; drop rather than block
  }
  s_queue[(s_head + s_count) % kQueueSize] = key;
  ++s_count;
}

bool repeats(Type t) {
  return t == Type::Up || t == Type::Down || t == Type::Left ||
         t == Type::Right || t == Type::Backspace;
}

Type fnArrow(char c) {
  switch (c) {
    case ';':
      return Type::Up;
    case '.':
      return Type::Down;
    case ',':
      return Type::Left;
    case '/':
      return Type::Right;
    default:
      return Type::Char;
  }
}

/** The key pressed in this state, if any. */
bool decode(const Keyboard_Class::KeysState& ks, Key* out) {
  out->ch = 0;
  if (ks.enter) {
    out->type = Type::Enter;
    return true;
  }
  if (ks.del) {
    out->type = Type::Backspace;
    return true;
  }
  if (ks.tab) {
    out->type = Type::Tab;
    return true;
  }
  if (ks.word.empty()) {
    return false;  // modifiers only
  }
  const char c = ks.word.back();  // the newest key
  if (ks.fn) {
    if (c == '`') {
      out->type = Type::Char;  // Fn + ` types a backtick
      out->ch = '`';
      return true;
    }
    out->type = fnArrow(c);
    if (out->type == Type::Char) {
      out->ch = c;
    }
    return true;
  }
  if (c == '`') {
    out->type = Type::Esc;
    return true;
  }
  out->type = Type::Char;
  out->ch = c;
  return true;
}

}  // namespace

void update() {
  M5Cardputer.update();
  const unsigned long now = millis();
  auto& kb = M5Cardputer.Keyboard;
  if (kb.isChange()) {
    Key key;
    if (kb.isPressed() && decode(kb.keysState(), &key)) {
      push(key);
      s_held = repeats(key.type);
      s_held_key = key;
      s_next_repeat_ms = now + config::kKeyRepeatDelayMs;
    } else {
      s_held = false;  // released, or only a modifier is down
    }
    return;
  }
  if (s_held && static_cast<long>(now - s_next_repeat_ms) >= 0) {
    push(s_held_key);
    s_next_repeat_ms = now + config::kKeyRepeatIntervalMs;
  }
}

bool next(Key* out) {
  if (s_count == 0) {
    return false;
  }
  *out = s_queue[s_head];
  s_head = (s_head + 1) % kQueueSize;
  --s_count;
  return true;
}

Type asArrow(const Key& key) {
  if (key.type != Type::Char) {
    return key.type;
  }
  const Type t = fnArrow(key.ch);
  return t;
}

}  // namespace hardware::keyboard
