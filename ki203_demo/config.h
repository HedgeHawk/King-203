// KI 203 demo - user configuration
#pragma once
#include <Arduino.h>

// ---- Audio output -----------------------------------------------------------
// AUDIO_PCM5102A : external I2S DAC breakout (recommended, known voltage)
// AUDIO_PDM      : no DAC, just 1 kOhm + 10 nF on PIN_DATA (needs the level calibration)
#define AUDIO_PCM5102A 1
#define AUDIO_PDM      2
#define AUDIO_OUT      AUDIO_PCM5102A

// ---- Pins (XIAO silkscreen names, identical for ESP32-C3 and ESP32-S3) ------
// D0, D2, D8, D9 are left free: strapping pins on one board or the other.
constexpr int PIN_ILS  = D1;   // -> NPN base; HIGH grounds KI 203 pin K = LOC mode
constexpr int PIN_BCK  = D3;   // PCM5102A BCK
constexpr int PIN_LRCK = D4;   // PCM5102A LCK
constexpr int PIN_DATA = D5;   // PCM5102A DIN, or the PDM output
constexpr int PIN_LAMP = D10;  // -> MOSFET gate, panel light dimming (optional)

// ---- WiFi -------------------------------------------------------------------
// Leave WIFI_SSID empty to always open the access point below.
#define WIFI_SSID ""
#define WIFI_PASS ""
#define AP_SSID   "KI203-DEMO"
#define AP_PASS   "ki203demo"   // at least 8 characters
#define HOSTNAME  "ki203"       // http://ki203.local
