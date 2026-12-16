// The charge screen. The main menu opens it on USB power when there is no ball on the rails, and a
// ball on the rails brings the menu back.
//
// For three minutes the display shows the battery filling up, and the strips show its level. Then
// the strips go dark, so the charger can finish and a room at night stays dark, and the display
// dims. Picking the device up starts the three minutes again. Half an hour after the battery is
// full the device goes to sleep.
#pragma once
#include "auto_sleep.h"

namespace chargeScreen {
  const uint32_t BRIGHT_MS = 3 * 60 * 1000;
  const uint32_t FULL_MS = 30 * 60 * 1000;

  bool bright;
  uint32_t opened, brightSince, lastFrame, lastText;
  uint32_t fullSince;                         // 0: it still charges

  // ---- what the charger says ----
  // PIN_CHARGING is steadily LOW while it charges. If it blinks, twice a second, something is wrong.
  bool wasCharging, fault;
  int changes;
  uint32_t countSince;

  void watchCharger(uint32_t now) {
    bool isCharging = charging();
    if (isCharging != wasCharging) {
      if (!isCharging && !fault && changes == 0 && now - countSince > 1000) cue(CUE_SUCCESS);      // full
      wasCharging = isCharging;
      changes++;
    }
    if (every(3000, countSince, now)) {
      if (changes >= 4) fault = true;
      changes = 0;
    }
  }

  // ---- has somebody picked it up? ----
  const int MOVEMENT = 1300;                  // about 0.08 g
  int16_t lying[3];                           // the motion sensor's reading while the device lies still
  bool lyingKnown;
  uint32_t lastLook;

  bool pickedUp(uint32_t now) {
    int16_t a[3];
    if (!every(200, lastLook, now) || !motionSensor::readAcceleration(a)) return false;
    if (!lyingKnown) {
      lyingKnown = now - opened >= 1500;
      memcpy(lying, a, sizeof lying);
      return false;
    }
    for (int i = 0; i < 3; i++) if (abs(a[i] - lying[i]) > MOVEMENT) return true;
    for (int i = 0; i < 3; i++) lying[i] += (a[i] - lying[i]) / 8;       // follows slow changes
    return false;
  }

  // ---- drawing ----
  // While it charges the level is only roughly known, so it goes in steps of 5 %.
  int roughPercent() {
    int percent = battery::shownPercent();
    return charging() ? min((percent + 2) / 5 * 5, 99) : percent;
  }

  void drawText(uint32_t now) {
    bool isCharging = charging();
    int percent = battery::shownPercent();
    // A dim picture stays for hours. It drifts slowly, so that no dot of the display wears out.
    int dx = bright ? 0 : (int)lroundf(6.0f * sinf(now / 47000.0f));
    int dy = bright ? 0 : (int)lroundf(3.0f * sinf(now / 31000.0f));
    const char* title = fault ? "CHARGER FAULT" : percent < 0 ? "USB POWER" : isCharging ? "CHARGING" : "CHARGED";
    char text[26];
    if (fault) strcpy(text, "unplug USB to clear");
    else if (percent < 0) strcpy(text, "no battery found");
    else if (isCharging) snprintf(text, sizeof text, "about %d%%", roughPercent());
    else if (percent >= 95) strcpy(text, "full");
    else snprintf(text, sizeof text, "%d%%", percent);

    oled.clearBuffer();
    setFontToFit(title, 114);
    oled.drawStr((128 - oled.getStrWidth(title)) / 2 + dx, 14 + dy, title);
    oled.setFont(FONT_TEXT);
    oled.drawStr((128 - oled.getStrWidth(text)) / 2 + dx, (bright ? 50 : 52) + dy, text);

    int x = 38 + dx, y = (bright ? 21 : 24) + dy;              // the inside of the battery, 48 x 16 dots
    oled.drawFrame(x - 2, y - 2, 52, 20);
    oled.drawBox(x + 50, y + 4, 3, 8);
    if (percent >= 0) {
      int full = 48 * percent / 100;
      if (full > 0) oled.drawBox(x, y, full, 16);
      if (isCharging && bright) {                              // stripes run through the empty part
        for (int i = full; i < 48; i++) {
          if ((i + 8 - now / 90 % 8) % 8 < 3) oled.drawVLine(x + i, y + 3, 10);
        }
      } else if (isCharging && now / 1000 % 2 && full < 44) {
        oled.drawBox(x + full, y, 4, 16);                      // or it blinks slowly
      }
    }
    if (bright) drawCentered("place the ball to play", 62, FONT_SMALL);
    oled.sendBuffer();
  }

  void drawLevel(uint32_t now) {              // on the strips. While it charges, a light runs up to the level
    int percent = battery::shownPercent();
    strip.clear();
    if (fault) {
      if (now / 400 % 2) fillLeds(0, 2, strip.Color(120, 0, 0));
    } else if (percent >= 0) {
      float top = roughPercent() * LAST_LED / 100.0f;
      uint32_t color = percent < 20 ? 0xFF2000 : percent < 50 ? 0xFFA000 : 0x00FF40;
      float breath = 0.5f + 0.5f * sinf(now * 0.0021f);
      fillLeds(0, (int)top, strip.gamma32(dimColor(color, 0.30f)));
      glowAt(top, dimColor(color, 0.55f + 0.45f * breath), 1.6f);
      float runner = fmodf(now / 2400.0f, 1.0f) * (top + 3.0f) - 1.5f;
      if (charging() && runner < top - 0.5f) glowAt(runner, 0xFFFFFF, 1.4f);
    }
    strip.show();
  }

  // ---- the screen ----
  void goBright(uint32_t now) {
    bright = true;
    brightSince = now;
    lastFrame = lastText = 0;
    oled.setContrast(NORMAL_CONTRAST);
    switchOn5V();
  }
  void goDim(uint32_t now) {
    bright = false;
    lastText = 0;
    lyingKnown = false;
    lastLook = now;
    switchOff5V();
    oled.setContrast(40);
  }

  void enter() {
    ballMayBeOffUntil = FOREVER;
    opened = countSince = millis();
    fullSince = 0;
    changes = 0;
    wasCharging = charging();
    fault = false;
    bool nobodyThere = opened - autoSleep::lastActivity >= autoSleep::IDLE_MS;
    if (nobodyThere) goDim(opened);
    else goBright(opened);
  }
  void leave() {
    oled.setContrast(NORMAL_CONTRAST);
    switchOn5V();
    autoSleep::lastActivity = millis();
  }

  void tick(uint32_t now) {
    if (!usbConnected()) {
      cue(CUE_UNPLUG);
      if (!bright && motionSensor::address) autoSleep::sleepNow("idle - tilt to wake", true);
      goScreen(MAIN_MENU);
      return;
    }
    if (autoSleep::lastActivity > opened + 300) {              // the ball was placed
      goScreen(MAIN_MENU);
      return;
    }
    if (bright && now - brightSince >= BRIGHT_MS) goDim(now);
    if (!bright && pickedUp(now)) {
      goBright(now);
      return;
    }
    watchCharger(now);
    if (charging() || fault) fullSince = 0;
    else if (!fullSince) fullSince = now;
    else if (now - fullSince >= FULL_MS && motionSensor::address) autoSleep::sleepNow("charged - tilt to wake", true);

    if (every(bright ? 180 : 1000, lastText, now)) drawText(now);
    if (bright && every(30, lastFrame, now)) drawLevel(now);
  }
}

const Screen CHARGE_SCREEN = {"charging", chargeScreen::enter, chargeScreen::tick, chargeScreen::leave, true};
