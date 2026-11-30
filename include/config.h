#pragma once

#include <cstdint>

#include <driver/gpio.h>

namespace config {

// --- Wi-Fi ---
/** Give up on a connection attempt after this long. */
constexpr unsigned long kWifiConnectTimeoutMs = 15000;
/** After losing a saved network, retry it at this interval (background). */
constexpr unsigned long kWifiReconnectIntervalMs = 15000;
/** Most networks listed on the Wi-Fi screen (strongest first). */
constexpr int kWifiMaxListedNetworks = 15;

#ifdef PLANE_RADAR_CARDPUTER

// --- M5Stack Cardputer-ADV + ScreenDriver external screen ---
// The external screen (XIAO ESP32-C6 + ILI9341 320x240) is driven over a UART
// link on G13/G15/G4/G6 (UART1) by the RemoteDisplay library; nothing else may
// use those pins.

// G0 button (active LOW): tap = next range. Settings open with the S key.
constexpr gpio_num_t kBootPin = GPIO_NUM_0;
constexpr unsigned long kBootHoldMs = 3000UL;
constexpr unsigned long kBootTapMinMs = 40UL;

/** External screen: radar, Settings and Wi-Fi (LVGL display 1). */
constexpr int kDisplayWidth = 320;
constexpr int kDisplayHeight = 240;
/** RemoteDisplay rotation (both landscape); "Flip screen 180" uses the second. */
constexpr int kDisplayRotation = 1;
constexpr int kDisplayRotationFlipped = 3;
/** Wait this long for the C6 at boot; it connects later by itself if absent. */
constexpr uint32_t kExtScreenBeginTimeoutMs = 1500;

/** Cardputer's own screen: plane details (LVGL display 2). */
constexpr int kInternalWidth = 240;
constexpr int kInternalHeight = 135;

/** Keyboard: a held arrow key repeats after this delay, at this interval. */
constexpr unsigned long kKeyRepeatDelayMs = 400UL;
constexpr unsigned long kKeyRepeatIntervalMs = 120UL;

// --- microSD slot (FSPI) ---
constexpr int kSdPinSclk = 40;
constexpr int kSdPinMiso = 39;
constexpr int kSdPinMosi = 14;
constexpr int kSdPinCs = 12;
constexpr uint32_t kSdSpiHz = 20000000;

#else  // CYD

// --- Touch ---
/** Touch dropouts shorter than this don't count as a release (resistive panel). */
constexpr unsigned long kTouchDropoutMs = 150UL;

// --- BOOT button (active LOW) ---
// CYD: GPIO 0. Tap = next range, hold = open Settings.
constexpr gpio_num_t kBootPin = GPIO_NUM_0;
constexpr unsigned long kBootHoldMs = 3000UL;
/** Ignore BOOT taps shorter than this (debounce). */
constexpr unsigned long kBootTapMinMs = 40UL;

// --- Display: ESP32-2432S028R (CYD), ILI9341 320x240 on HSPI ---
constexpr int kDisplayPinSclk = 14;
constexpr int kDisplayPinMosi = 13;
constexpr int kDisplayPinMiso = 12;
constexpr int kDisplayPinCs = 15;
constexpr int kDisplayPinDc = 2;
constexpr int kDisplayPinRst = -1;        // tied to EN on the CYD
constexpr int kDisplayPinBacklight = 21;  // PWM, active HIGH

constexpr int kDisplayWidth = 320;
constexpr int kDisplayHeight = 240;
/** LovyanGFX rotation for landscape, USB connector on the right. The
 *  "Flip screen 180°" setting uses kDisplayRotationFlipped instead (USB on
 *  the left); touch follows the rotation (recalibrated when it changes). */
constexpr int kDisplayRotation = 1;
constexpr int kDisplayRotationFlipped = 3;

constexpr uint32_t kDisplaySpiWriteHz = 40000000;
constexpr uint32_t kDisplaySpiReadHz = 16000000;
constexpr bool kDisplayInvert = false;
constexpr bool kDisplayRgbOrder = false;
/** Backlight at boot, before the saved brightness setting is applied. */
constexpr uint8_t kDisplayBrightness = 255;

// --- Touch: XPT2046 over software SPI (bit-banged) ---
constexpr int kTouchPinSclk = 25;
constexpr int kTouchPinMosi = 32;
constexpr int kTouchPinMiso = 39;
constexpr int kTouchPinCs = 33;
constexpr int kTouchPinIrq = 36;
/** Hold a finger on the screen this long during power-up to redo calibration. */
constexpr unsigned long kTouchRecalibrateHoldMs = 3000UL;

// --- microSD slot: VSPI (touch is bit-banged, so VSPI is free) ---
constexpr int kSdPinSclk = 18;
constexpr int kSdPinMiso = 19;
constexpr int kSdPinMosi = 23;
constexpr int kSdPinCs = 5;
constexpr uint32_t kSdSpiHz = 20000000;

// --- On-board RGB LED (active LOW) — kept off ---
constexpr int kLedPinRed = 4;
constexpr int kLedPinGreen = 16;
constexpr int kLedPinBlue = 17;

#endif  // PLANE_RADAR_CARDPUTER

// --- Radar center defaults (until a location is saved) ---
constexpr double kDefaultRadarLat = 52.3676;
constexpr double kDefaultRadarLon = 4.9041;

/** Poll adsb.fi (API public limit: 1 req/s). */
constexpr unsigned long kAdsbFetchIntervalMs = 5000;
/** Radar refresh: positions are dead-reckoned between fetches, and only the
 *  areas that changed are redrawn. */
constexpr unsigned long kRadarRedrawIntervalMs = 1000;

}  // namespace config
