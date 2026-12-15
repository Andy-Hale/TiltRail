#pragma once

// ============================================================================
// WIFI STATUS (v9.0.1) - Settings > Online > WiFi Status
// ============================================================================
// Shows the saved network, whether the device is connected to it and how strong the
// signal is, the device's address, and whether the internet answers. The internet check
// is fw::netReachable(): it runs when the screen opens and every NET_RECHECK_MS after,
// and the main loop waits while it runs (a few seconds at most), like Check Update.
// The strips show the signal as a bar: green when the internet answers, amber when only
// the WiFi is there, a short red bar when the device is not connected.
// Lift the ball to leave, as on About.
namespace wifiStatus {
  const uint32_t NET_RECHECK_MS = 20000;
  int8_t net = -1;                    // -1 not checked yet, 0 no answer, 1 the internet answers
  bool shown = false;                 // the screen has been drawn once since it opened
  uint32_t lastDraw = 0, lastCheck = 0, lastFrame = 0, t0 = 0;

  const char* signalWord(int rssi) { return rssi >= -60 ? "strong" : rssi >= -72 ? "good" : rssi >= -82 ? "weak" : "poor"; }
  // why the saved network isn't connected, as far as the ESP32 can tell
  const char* problem() {
    int s = WiFi.status();
    if (s == WL_NO_SSID_AVAIL) return "network not found";
    if (s == WL_CONNECT_FAILED || s == WL_CONNECTION_LOST) return "wrong password?";
    return millis() - t0 < 12000 ? "connecting..." : "not connected";
  }
  void quickDraw(uint32_t now) {
    bool up = WiFi.status() == WL_CONNECTED;
    char name[24], l2[30], l3[30], l4[30];
    if (!settings.wifiName[0]) snprintf(name, sizeof name, "no network saved");
    else {                                           // the font holds plain ASCII only; a long name is cut
      size_t n = strlen(settings.wifiName); if (n > 21) n = 21;
      for (size_t i = 0; i < n; i++) { char ch = settings.wifiName[i]; name[i] = (ch >= 32 && ch < 127) ? ch : '?'; }
      name[n] = 0;
      if (strlen(settings.wifiName) > 21) { name[19] = '.'; name[20] = '.'; }
    }
    if (up) snprintf(l2, sizeof l2, "signal: %s (%d)", signalWord(WiFi.RSSI()), (int)WiFi.RSSI());
    else    snprintf(l2, sizeof l2, "%s", settings.wifiName[0] ? problem() : "use WiFi Setup");
    if (!up)          snprintf(l3, sizeof l3, "internet: no");
    else if (net < 0) snprintf(l3, sizeof l3, "internet: checking");
    else              snprintf(l3, sizeof l3, "%s", net ? "internet: yes" : "internet: no");
    if (up && ((now - t0) / 3000) % 2 == 0) snprintf(l4, sizeof l4, "%s", WiFi.localIP().toString().c_str());
    else snprintf(l4, sizeof l4, "lift the ball to leave");
    oled.clearBuffer();
    oled.setFont(u8g2_font_7x13B_tr); drawCentered("WIFI STATUS", 12);
    oled.setFont(u8g2_font_6x10_tr);
    drawCentered(name, 26); drawCentered(l2, 38); drawCentered(l3, 50);
    oled.setFont(u8g2_font_5x7_tr); drawCentered(l4, 62);
    oled.sendBuffer();
  }
  void enter() { net = -1; shown = false; lastDraw = lastCheck = lastFrame = 0; t0 = millis(); }
  void tick(uint32_t now) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (present) ballMayBeOffUntil = 0;
    if (!shown) { quickDraw(now); shown = true; lastDraw = now; return; }      // show the screen before the first check
    if (up && !tune::busy() && (net < 0 || now - lastCheck >= NET_RECHECK_MS)) {
      guardPause(true);
      net = fw::netReachable() ? 1 : 0;
      guardPause(false);
      now = millis(); lastCheck = now; lastDraw = 0;
    }
    if (!up) net = -1;
    if (now - lastDraw >= 500) { lastDraw = now; quickDraw(now); }
    if (now - lastFrame >= 25) {
      lastFrame = now; strip.clear();
      if (up) {
        float v = ((float)WiFi.RSSI() + 90.0f) / 50.0f;                    // -90 dBm: nothing, -40 dBm: the whole strip
        int n = (int)(NUM_LEDS * (v < 0.05f ? 0.05f : v > 1.0f ? 1.0f : v) + 0.5f);
        fillLeds(0, n - 1, strip.gamma32(net == 1 ? 0x00B43C : 0xC88200));
      } else fillLeds(0, 1, strip.gamma32(0xB40000));
      ballGlow(0xFFFFFF, 1.6f);
      strip.show();
    }
  }
}
