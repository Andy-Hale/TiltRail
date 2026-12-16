// WiFi Status: the saved network, its signal, the device's address, and whether the internet
// answers. The strips show the signal: green with internet, amber without, red = not connected.
#pragma once
#include "internet.h"
#include "wifi_setup.h"

namespace wifiStatus {
  const uint32_t CHECK_AGAIN_MS = 20000;
  enum : uint8_t { CHECKING, ANSWERS, NO_ANSWER } internet;
  uint32_t opened, lastCheck, lastFrame, lastText;

  const char* signalWord(int dBm) {
    return dBm >= -60 ? "strong" : dBm >= -72 ? "good" : dBm >= -82 ? "weak" : "poor";
  }

  // Why isn't it connected? As far as the ESP32 can tell.
  const char* problem() {
    int status = WiFi.status();
    if (!settings.wifiName[0]) return "use WiFi Setup";
    if (status == WL_NO_SSID_AVAIL) return "network not found";
    if (status == WL_CONNECT_FAILED || status == WL_CONNECTION_LOST) return "wrong password?";
    return millis() - opened < 12000 ? "connecting..." : "not connected";
  }

  void drawText(uint32_t now) {
    bool connected = wifiConnected();
    char name[sizeof settings.wifiName], signal[30];
    strcpy(name, settings.wifiName[0] ? settings.wifiName : "no network saved");
    for (char* c = name; *c; c++) if (*c < ' ' || *c > '~') *c = '?';      // the font has only plain letters
    if (connected) snprintf(signal, sizeof signal, "signal: %s (%d)", signalWord(WiFi.RSSI()), (int)WiFi.RSSI());
    else snprintf(signal, sizeof signal, "%s", problem());
    bool showAddress = connected && (now - opened) / 3000 % 2 == 0;

    oled.clearBuffer();
    drawCentered("WIFI STATUS", 12, FONT_BOLD);
    oled.setFont(FONT_TEXT);
    shorten(name, 126);
    drawCentered(name, 26);
    drawCentered(signal, 38);
    drawCentered(!connected || internet == NO_ANSWER ? "internet: no"
               : internet == ANSWERS               ? "internet: yes"
                                                   : "internet: checking", 50);
    drawCentered(showAddress ? WiFi.localIP().toString().c_str() : "lift the ball to leave", 62, FONT_SMALL);
    oled.sendBuffer();
  }

  void drawSignal() {
    strip.clear();
    if (wifiConnected()) {                    // -90 dBm: nearly nothing, -40 dBm: the whole strip
      float share = constrain((WiFi.RSSI() + 90.0f) / 50.0f, 0.05f, 1.0f);
      fillLeds(0, (int)(NUM_LEDS * share + 0.5f) - 1, strip.gamma32(internet == ANSWERS ? 0x00B43C : 0xC88200));
    } else {
      fillLeds(0, 1, strip.gamma32(0xB40000));
    }
    ballGlow(0xFFFFFF, 1.6f);
    strip.show();
  }

  void enter() {
    opened = lastText = millis();
    lastFrame = lastCheck = 0;
    internet = CHECKING;
    drawText(opened);                         // before the first check, which can take some seconds
  }

  void tick(uint32_t now) {
    if (present) ballMayBeOffUntil = 0;
    if (!wifiConnected()) {
      internet = CHECKING;
    } else if (!tunePlaying() && (internet == CHECKING || now - lastCheck >= CHECK_AGAIN_MS)) {
      startLongJob();
      internet = internetAnswers() ? ANSWERS : NO_ANSWER;
      endLongJob();
      lastCheck = now = millis();
      lastText = 0;
    }
    if (every(500, lastText, now)) drawText(now);
    if (every(25, lastFrame, now)) drawSignal();
  }
}

const Screen WIFI_STATUS = {"WiFi Status", wifiStatus::enter, wifiStatus::tick};
