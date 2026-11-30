// Cardputer-ADV build: the Cardputer's own screen (M5GFX) + the ScreenDriver
// external screen (RemoteDisplay). Excluded from the CYD build.
#include <Arduino.h>
#include <M5Cardputer.h>

#include "config.h"
#include "hardware/display.h"
#include "hardware/ext_screen.h"
#include "services/settings.h"

namespace {

RemoteDisplay s_ext;
int s_rotation = config::kDisplayRotation;
uint8_t s_brightness = 255;

}  // namespace

RemoteDisplay& extScreen() { return s_ext; }

void extScreenRestoreState() { s_ext.setBrightness(s_brightness); }

void displayInit() {
  // M5GFX already starts the Cardputer screen in 240x135 landscape.
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, /*enableKeyboard=*/true);
  M5Cardputer.Display.fillScreen(TFT_BLACK);

  s_rotation = services::settings::flipScreen() ? config::kDisplayRotationFlipped
                                                : config::kDisplayRotation;
  // After M5Cardputer.begin(): the link resets its pins, which board
  // detection may have left driven. No retry loop: without the C6 the app runs
  // on, and the library connects by itself when the C6 appears.
  if (!s_ext.begin(static_cast<uint8_t>(s_rotation),
                   config::kExtScreenBeginTimeoutMs)) {
    Serial.printf("external screen: %s\n", s_ext.lastError());
  } else {
    Serial.println("external screen: connected");
  }
}

int displayRotation() { return s_rotation; }

bool displayFlipped() { return s_rotation == config::kDisplayRotationFlipped; }

void displaySetBrightness(uint8_t level) {
  s_brightness = level;
  M5Cardputer.Display.setBrightness(level);
  s_ext.setBrightness(level);
}
