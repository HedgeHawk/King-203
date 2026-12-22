/*
  Bendix/King KI 203 VOR/LOC indicator demo for Seeed XIAO ESP32-C3 / ESP32-S3.

  The KI 203 contains its own VOR/LOC converter, so the needle is not driven directly.
  This sketch synthesizes the audio composite a NAV receiver would deliver to pin Y:
    VOR: 30 Hz variable phase + 9960 Hz subcarrier, FM +/-480 Hz at 30 Hz reference phase
    LOC: 90 Hz + 150 Hz, needle follows the amplitude difference (ILS energize, pin K, low)

  Bench demo only. Not for use in an aircraft, and never connect it to a transmitter.
  Needs the "esp32" board package 3.x or newer. No extra libraries.
*/
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "config.h"
#include "signal_gen.h"
#include "audio_out.h"
#include "web_page.h"

static WebServer   server(80);
static Preferences prefs;
static NavSignal   nav;
static float obsDeg     = 0;     // what the user says the card shows; used by the page only
static int   lampPct    = 0;
static float outputGain = 1.0f;  // calibration, stored in flash
static float radialTrim = 0.0f;  // calibration, stored in flash

static void applyOutputs() {
  // Pin K is grounded in LOC mode, and for the 90 Hz calibration tone (manual 5.4.5.3).
  digitalWrite(PIN_ILS, (nav.mode == MODE_LOC || nav.calTone) ? HIGH : LOW);
  ledcWrite(PIN_LAMP, lampPct * 1023 / 100);
  audioSetMix(CompositeGen::makeMix(nav, FULL_SCALE_V, outputGain, radialTrim));
}

static void sendState() {
  char json[320];
  snprintf(json, sizeof(json),
           "{\"mode\":\"%s\",\"radial\":%.1f,\"dots\":%.2f,\"a\":%d,\"b\":%d,\"level\":%d,"
           "\"lamp\":%d,\"obs\":%.1f,\"cal\":%d,\"gain\":%.3f,\"trim\":%.1f}",
           nav.mode == MODE_LOC ? "loc" : "vor", nav.radial, nav.dots, nav.toneA, nav.toneB,
           (int)lroundf(nav.level * 100), lampPct, obsDeg, nav.calTone, outputGain, radialTrim);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// Reads a numeric argument. Leaves v alone when it is missing or not a number.
static bool numArg(const char *name, float lo, float hi, float &v) {
  if (!server.hasArg(name)) return false;
  const String s = server.arg(name);
  char *end;
  const float x = strtof(s.c_str(), &end);
  if (end == s.c_str() || !isfinite(x)) return false;
  v = constrain(x, lo, hi);
  return true;
}

static float wrap360(float d) {
  d = fmodf(d, 360.0f);
  return d < 0 ? d + 360.0f : d;
}

static void handleSet() {
  float v;
  if (server.hasArg("mode")) nav.mode = server.arg("mode") == "loc" ? MODE_LOC : MODE_VOR;
  if (numArg("radial", -720, 720, v)) nav.radial = wrap360(v);
  if (numArg("obs", -720, 720, v)) obsDeg = wrap360(v);
  if (numArg("dots", -6, 6, v)) nav.dots = v;
  if (numArg("a", 0, 1, v)) nav.toneA = v > 0.5f;
  if (numArg("b", 0, 1, v)) nav.toneB = v > 0.5f;
  if (numArg("level", 0, 120, v)) nav.level = v / 100.0f;
  if (numArg("lamp", 0, 100, v)) lampPct = (int)v;
  if (numArg("cal", 0, 1, v)) nav.calTone = v > 0.5f;
  if (numArg("gain", 0.5f, 2.0f, v)) outputGain = v;
  if (numArg("trim", -180, 180, v)) radialTrim = v;
  if (server.hasArg("save")) {
    prefs.putFloat("gain", outputGain);
    prefs.putFloat("trim", radialTrim);
  }
  applyOutputs();
  sendState();
}

static void startWifi() {
  WiFi.setHostname(HOSTNAME);
  if (strlen(WIFI_SSID) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    const uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(200);
    if (WiFi.status() != WL_CONNECTED) WiFi.disconnect(true);
  }
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
  }
  WiFi.setSleep(false);
  MDNS.begin(HOSTNAME);
}

void setup() {
  Serial.begin(115200);
  digitalWrite(PIN_ILS, LOW);
  pinMode(PIN_ILS, OUTPUT);
  ledcAttach(PIN_LAMP, 20000, 10);   // 20 kHz keeps lamp noise away from the 9960 Hz subcarrier

  prefs.begin("ki203");
  outputGain = prefs.getFloat("gain", 1.0f);
  radialTrim = prefs.getFloat("trim", 0.0f);

  applyOutputs();
  audioBegin();
  startWifi();

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/set", HTTP_POST, handleSet);
  server.onNotFound([] { server.send(404, "text/plain", "not found"); });
  server.begin();
}

void loop() {
  server.handleClient();
  static uint32_t last = 0;
  if (millis() - last > 5000) {      // repeated, so it also shows up if the monitor opens late
    last = millis();
    const bool ap = WiFi.getMode() == WIFI_AP;
    Serial.printf("KI 203 demo: http://%s  (%s)\n",
                  (ap ? WiFi.softAPIP() : WiFi.localIP()).toString().c_str(),
                  ap ? "access point " AP_SSID : "home WiFi");
  }
  delay(2);
}
