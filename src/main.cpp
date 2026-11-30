/**
 * Plane Radar — CYD (ESP32-2432S028R), or Cardputer-ADV + ScreenDriver
 * external screen (PLANE_RADAR_CARDPUTER).
 *
 * Boot: touch calibration (CYD, first boot) -> Wi-Fi screen -> radar screen.
 * From the radar, the gear button (top left) or holding BOOT opens Settings
 * (Cardputer: the S key); Settings can open the Wi-Fi screen, which then
 * returns to Settings.
 * Everything on the panel(s) is LVGL; the loop task is the only one calling it.
 * Network work (HTTP) runs on services::network_task.
 */

#include <Arduino.h>

#include "config.h"
#include "hardware/boot_button.h"
#include "hardware/display.h"
#ifdef PLANE_RADAR_CARDPUTER
#include "hardware/keyboard.h"
#else
#include "hardware/touch.h"
#endif
#include "services/adsb_client.h"
#include "services/config_store.h"
#include "services/geocode.h"
#include "services/network_task.h"
#include "services/radar_location.h"
#include "services/route_lookup.h"
#include "services/settings.h"
#include "services/wifi_conn.h"
#include "ui/lvgl_port.h"
#include "ui/radar_screen.h"
#include "ui/settings_screen.h"
#include "ui/wifi_screen.h"

namespace {

/** The Wi-Fi screen was opened from Settings: go back there when it closes. */
bool s_wifi_from_settings = false;

void openSettings() {
  // A BOOT hold or the gear tap may still be down: don't let it hit a row.
  ui::lvgl_port::ignoreTouchUntilRelease();
  ui::settings_screen::open();  // replaces the radar screen
}

#ifdef PLANE_RADAR_CARDPUTER
namespace kb = hardware::keyboard;

/** Esc: the open screen's back button. */
void screenBack() {
  if (ui::wifi_screen::isOpen()) {
    ui::wifi_screen::back();
  } else if (ui::settings_screen::isOpen()) {
    ui::settings_screen::back();
  }
}

/**
 * A key for the Settings / Wi-Fi screens (LVGL keypad focus). Up/Down move
 * between items, Left/Right change the focused control, Enter selects, Esc
 * goes back. On a text field the keys type (; . , / too; Fn + them moves).
 */
void sendToScreen(const kb::Key& key) {
  namespace port = ui::lvgl_port;
  const bool text = port::focusedIsText();
  if (key.type == kb::Type::Esc) {
    screenBack();
    return;
  }
  switch (text ? key.type : kb::asArrow(key)) {
    case kb::Type::Up:
      port::sendKey(LV_KEY_PREV);
      break;
    case kb::Type::Down:
    case kb::Type::Tab:
      port::sendKey(LV_KEY_NEXT);
      break;
    case kb::Type::Left:
      port::sendKey(LV_KEY_LEFT);
      break;
    case kb::Type::Right:
      port::sendKey(LV_KEY_RIGHT);
      break;
    case kb::Type::Enter:
      port::sendKey(LV_KEY_ENTER);
      break;
    case kb::Type::Backspace:
      if (text) {
        port::sendKey(LV_KEY_BACKSPACE);
      } else {
        screenBack();
      }
      break;
    case kb::Type::Char:
      if (text) {
        port::sendKey(static_cast<uint8_t>(key.ch));
      }
      break;
    default:
      break;
  }
}

/** True when the radar asked for Settings (S key). Other keys go to the open
 *  screen. */
bool handleKeys() {
  bool settings = false;
  kb::Key key;
  while (kb::next(&key)) {
    if (ui::radar_screen::isOpen()) {
      using ui::radar_screen::Nav;
      using ui::radar_screen::navigate;
      switch (kb::asArrow(key)) {  // plain ; . , / are arrows on the radar
        case kb::Type::Up:
          navigate(Nav::Up);
          continue;
        case kb::Type::Down:
          navigate(Nav::Down);
          continue;
        case kb::Type::Left:
          navigate(Nav::Left);
          continue;
        case kb::Type::Right:
          navigate(Nav::Right);
          continue;
        case kb::Type::Tab:
          navigate(Nav::Next);
          continue;
        case kb::Type::Esc:
        case kb::Type::Backspace:
          navigate(Nav::Clear);
          continue;
        default:
          break;
      }
      if (key.type != kb::Type::Char) {
        continue;
      }
      switch (key.ch) {
        case 's':
        case 'S':
          settings = true;
          break;
        case 'n':
        case 'N':
          navigate(Nav::Nearest);
          break;
        case 'e':
        case 'E':
          navigate(Nav::Emergency);
          break;
        case '=':
        case '+':
          navigate(Nav::ZoomIn);
          break;
        case '-':
        case '_':
          navigate(Nav::ZoomOut);
          break;
        default:
          break;
      }
      continue;
    }
    sendToScreen(key);
  }
  return settings;
}
#endif

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
#ifdef PLANE_RADAR_CARDPUTER
  Serial.println("Plane Radar (Cardputer-ADV + external screen)");
#else
  Serial.println("Plane Radar (CYD)");
#endif

  hardware::boot_button::init();

  // Settings: NVS first, then the SD card file (if any) overrides it. Loaded
  // before the display, which starts in the saved orientation (flip screen).
  // The card has its own SPI bus, so it does not need the display.
  services::settings::init();
  services::location::init();
  services::config_store::init();

  displayInit();
#ifndef PLANE_RADAR_CARDPUTER
  hardware::touch::init();  // recalibrates if the orientation changed
#endif
  ui::lvgl_port::init();
  displaySetBrightness(static_cast<uint8_t>(
      services::settings::brightnessPct() * 255 / 100));
  services::adsb::init();
  services::route::init();
  services::geocode::init();
  services::wifi::init();

  if (services::wifi::hasSaved()) {
    ui::wifi_screen::openConnecting(/*cancelable=*/false);
  } else {
    ui::wifi_screen::openScan(/*cancelable=*/false);
  }

  services::network_task::start();
}

void loop() {
  services::wifi::loop();
#ifdef PLANE_RADAR_CARDPUTER
  hardware::keyboard::update();
  const bool settings_key = handleKeys();
#else
  constexpr bool settings_key = false;
#endif
  const auto button = hardware::boot_button::poll();

  if (ui::wifi_screen::isOpen()) {
    ui::wifi_screen::update();
    if (!ui::wifi_screen::isOpen()) {
      if (s_wifi_from_settings) {
        s_wifi_from_settings = false;
        ui::settings_screen::open();
      } else {
        ui::radar_screen::open();
      }
    }
  } else if (ui::settings_screen::isOpen()) {
    ui::settings_screen::update();
    switch (ui::settings_screen::takeExit()) {
      case ui::settings_screen::Exit::Radar:
        ui::radar_screen::open();
        break;
      case ui::settings_screen::Exit::Wifi:
        s_wifi_from_settings = true;
        ui::wifi_screen::openScan(/*cancelable=*/true);
        break;
      case ui::settings_screen::Exit::None:
      default:
        break;
    }
  } else if (button == hardware::boot_button::Event::Hold || settings_key ||
             ui::radar_screen::takeSettingsRequest()) {
    openSettings();
  } else if (button == hardware::boot_button::Event::Tap) {
    ui::radar_screen::nextRange();
  }

  ui::lvgl_port::handle();
  delay(5);
}
