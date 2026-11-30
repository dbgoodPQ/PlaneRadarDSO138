// Cardputer-ADV build: LVGL on two screens (see platformio.ini).
//   display 1 (default): the external 320x240 screen, flushed over the
//                        ScreenDriver link (RemoteDisplay::pushImage)
//   display 2:           the Cardputer's own 240x135 screen (M5GFX)
// Input: a keypad device fed from the Cardputer keyboard (sendKey()).
#include <Arduino.h>
#include <M5Cardputer.h>
#include <esp_heap_caps.h>
#include <lvgl.h>

#include "config.h"
#include "hardware/display.h"
#include "hardware/ext_screen.h"
#include "ui/lvgl_port.h"
#include "ui/perf.h"

namespace ui::lvgl_port {

namespace {

/** Partial render buffers (internal RAM). The external screen's strips go out
 *  over a ~350 KB/s link, so a bigger buffer would not make them faster. */
constexpr int kExtBufferLines = 20;      // 12.8 KB
constexpr int kInternalBufferLines = 45; // 21.6 KB, a third of the screen

lv_display_t* s_ext_display = nullptr;
lv_display_t* s_int_display = nullptr;
lv_indev_t* s_keypad = nullptr;

bool s_frame_open = false;      // ext.startFrame() sent for this refresh
bool s_ext_redraw = false;      // the C6 lost its picture: redraw everything

// Cardputer screen: a hint under the radar's detail panel (seen while Settings
// or Wi-Fi is open) and a banner on top while the external screen is missing.
lv_obj_t* s_banner = nullptr;
bool s_banner_shown = false;

constexpr int kKeyQueueSize = 8;
uint32_t s_keys[kKeyQueueSize];
int s_key_head = 0;
int s_key_count = 0;
bool s_key_down = false;  // the last key was reported pressed: release it next
uint32_t s_last_key = 0;

uint32_t tickMs() { return millis(); }

void flushExt(lv_display_t* display, const lv_area_t* area, uint8_t* px_map) {
  RemoteDisplay& ext = extScreen();
  const int32_t w = lv_area_get_width(area);
  const int32_t h = lv_area_get_height(area);
  const uint32_t t0 = micros();
  if (!s_frame_open) {
    ext.startFrame();
    s_frame_open = true;
  }
  // LVGL renders native RGB565 values, which is what pushImage takes.
  ext.pushImage(static_cast<int16_t>(area->x1), static_cast<int16_t>(area->y1),
                static_cast<uint16_t>(w), static_cast<uint16_t>(h),
                reinterpret_cast<const uint16_t*>(px_map));
  if (lv_display_flush_is_last(display)) {
    ext.endFrame();  // the C6 flushes the changed areas to the panel
    s_frame_open = false;
  }
  perf::addFlush(static_cast<uint32_t>(w * h), micros() - t0);
  lv_display_flush_ready(display);
}

void flushInternal(lv_display_t* display, const lv_area_t* area,
                   uint8_t* px_map) {
  const int32_t w = lv_area_get_width(area);
  const int32_t h = lv_area_get_height(area);
  auto& lcd = M5Cardputer.Display;
  lcd.startWrite();
  // rgb565_t: native RGB565, M5GFX byte-swaps for the panel.
  lcd.pushImage(area->x1, area->y1, w, h,
                reinterpret_cast<const lgfx::rgb565_t*>(px_map));
  lcd.endWrite();
  lv_display_flush_ready(display);
}

void readKeypad(lv_indev_t*, lv_indev_data_t* data) {
  // One press + one release per key, so LVGL sees every key of a quick burst.
  if (s_key_down) {
    s_key_down = false;
    data->key = s_last_key;
    data->state = LV_INDEV_STATE_RELEASED;
    data->continue_reading = s_key_count > 0;
    return;
  }
  if (s_key_count == 0) {
    data->key = s_last_key;
    data->state = LV_INDEV_STATE_RELEASED;
    return;
  }
  s_last_key = s_keys[s_key_head];
  s_key_head = (s_key_head + 1) % kKeyQueueSize;
  --s_key_count;
  s_key_down = true;
  data->key = s_last_key;
  data->state = LV_INDEV_STATE_PRESSED;
  data->continue_reading = true;
}

lv_display_t* makeDisplay(int w, int h, int lines, lv_display_flush_cb_t cb) {
  lv_display_t* disp = lv_display_create(w, h);
  const size_t bytes = static_cast<size_t>(w) * lines * sizeof(uint16_t);
  void* buf = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (buf == nullptr) {
    Serial.println("lvgl: draw buffer alloc failed");
    return disp;
  }
  lv_display_set_buffers(disp, buf, nullptr, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, cb);
  lv_theme_t* theme = lv_theme_default_init(
      disp, lv_palette_main(LV_PALETTE_GREEN),
      lv_palette_main(LV_PALETTE_LIGHT_BLUE), /*dark=*/true,
      &lv_font_montserrat_14);
  lv_display_set_theme(disp, theme);
  return disp;
}

}  // namespace

void init() {
  lv_init();
  lv_tick_set_cb(tickMs);

  // The external screen first: the first display is LVGL's default.
  s_ext_display = makeDisplay(config::kDisplayWidth, config::kDisplayHeight,
                              kExtBufferLines, flushExt);
  perf::attach(s_ext_display);
  s_int_display = makeDisplay(config::kInternalWidth, config::kInternalHeight,
                              kInternalBufferLines, flushInternal);
  lv_display_set_default(s_ext_display);

  lv_obj_t* scr = lv_display_get_screen_active(s_int_display);
  lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* hint = lv_label_create(scr);
  lv_label_set_text(hint,
                    "Settings and Wi-Fi are on\nthe external screen\n\n"
                    "; .  move     , /  change\nEnter  select     `  back");
  lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(hint, lv_color_hex(0x9AA4B2), 0);
  lv_obj_center(hint);

  s_banner = lv_label_create(lv_display_get_layer_top(s_int_display));
  lv_label_set_text(s_banner, LV_SYMBOL_WARNING " External screen not connected");
  lv_obj_set_width(s_banner, lv_pct(100));
  lv_obj_set_style_text_align(s_banner, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(s_banner, lv_color_white(), 0);
  lv_obj_set_style_bg_color(s_banner, lv_color_hex(0xB02020), 0);
  lv_obj_set_style_bg_opa(s_banner, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_ver(s_banner, 3, 0);
  lv_obj_align(s_banner, LV_ALIGN_BOTTOM_MID, 0, 0);
  s_banner_shown = !extScreen().connected();
  if (!s_banner_shown) {
    lv_obj_add_flag(s_banner, LV_OBJ_FLAG_HIDDEN);
  }

  // After a C6 reboot or a lost command the library calls this inside
  // startFrame(), i.e. during an LVGL refresh, where invalidating is not
  // allowed: just note it and redraw from handle().
  extScreen().onRedraw([] { s_ext_redraw = true; });

  s_keypad = lv_indev_create();
  lv_indev_set_type(s_keypad, LV_INDEV_TYPE_KEYPAD);
  lv_indev_set_read_cb(s_keypad, readKeypad);
  lv_indev_set_display(s_keypad, s_ext_display);
  lv_group_t* group = lv_group_create();
  lv_group_set_default(group);
  lv_indev_set_group(s_keypad, group);
}

void handle() {
  RemoteDisplay& ext = extScreen();
  ext.poll();  // link checks and reconnection (cheap when nothing is due)
  if (ext.wasReset()) {
    s_ext_redraw = true;
  }
  if (s_ext_redraw) {
    s_ext_redraw = false;
    extScreenRestoreState();
    lv_obj_invalidate(lv_display_get_screen_active(s_ext_display));
    lv_obj_invalidate(lv_display_get_layer_top(s_ext_display));
  }
  const bool missing = !ext.connected();
  if (missing != s_banner_shown) {
    s_banner_shown = missing;
    if (missing) {
      lv_obj_remove_flag(s_banner, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(s_banner, LV_OBJ_FLAG_HIDDEN);
    }
  }
  lv_timer_handler();
  perf::logIfDue();
}

void ignoreTouchUntilRelease() {}

lv_obj_t* internalScreen() { return lv_display_get_screen_active(s_int_display); }

void sendKey(uint32_t key) {
  if (s_key_count == kKeyQueueSize) {
    return;
  }
  s_keys[(s_key_head + s_key_count) % kKeyQueueSize] = key;
  ++s_key_count;
}

bool extConnected() { return extScreen().connected(); }

bool focusedIsText() {
  lv_obj_t* obj = lv_group_get_focused(lv_group_get_default());
  return obj != nullptr && lv_obj_check_type(obj, &lv_textarea_class);
}

}  // namespace ui::lvgl_port
