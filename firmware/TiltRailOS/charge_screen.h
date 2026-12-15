#pragma once

// ============================================================================
// CHARGE SCREEN (v8.0.0, tally #1; v9.0.0: sooner, and animated) — on USB power, no ball
// ============================================================================
// v9.0.0: whenever the device is on USB power with a battery fitted and no ball on the
// rails, the main menu gives way to this screen after 1.5 s (it used to take 5 idle
// minutes). A ball on the rails always brings the normal OS straight back.
//   - LIVE, the first LIVE_MS (3 minutes): the OLED shows CHARGING with a battery that
//     fills, and the strips show the level as a soft gauge with a light running up it.
//   - REST, after that: the 5 V bus and the LEDs go off, so the charger can finish and
//     a charging rig does not light a dark room all night. The OLED dims and its picture
//     drifts slowly. Picking the device up (IMU) starts the 3 minutes again.
//   - The ESP32 stays awake, because the OLED can't be driven from deep sleep; the board
//     runs from USB here.
//   - USB unplugged: back to the menu during LIVE (somebody is here), the normal sleep
//     from REST.
//   - The level shown while charging has the charge current's lift taken off, and stops at
//     99 % until the charger says it has finished (batt::pctShown).
//   - CHG blinking about twice a second is the charger's fault signal: it is shown.
//   - 30 minutes after the charge finishes the device sleeps with the screen off.
namespace chargeScreen {
  const uint32_t FULL_SHOW_MS = 30UL * 60UL * 1000UL;
  const uint32_t LIVE_MS = 3UL * 60UL * 1000UL;
  const int16_t MOTION_LSB = 1300;         // about 80 mg on either IMU at +/-2 g
  uint32_t enterT, liveT0, lastDraw, lastStrip, fullT0, lastImu, edgeT0; uint8_t edges;
  bool lastChg, fault, haveBase, live; int16_t base[3];

  void goLive(uint32_t now) {
    live = true; liveT0 = now; lastDraw = 0; lastStrip = 0;
    oled.setContrast(OLED_CONTRAST);
    power::busOnNow();
  }
  void goRest() {
    live = false; lastDraw = 0; haveBase = false; lastImu = millis();
    silence();
    power::busOff();
    oled.setContrast(40);
  }
  void enter() {
    enterT = millis(); fullT0 = 0; lastImu = enterT; edgeT0 = enterT; edges = 0;
    lastChg = charging(); fault = false; haveBase = false;
    // after 5 idle minutes nobody is watching: straight to the dim screen
    if (enterT - autoSleep::lastAct >= autoSleep::IDLE_MS) goRest(); else goLive(enterT);
  }
  void wake() {
    oled.setContrast(OLED_CONTRAST);
    power::busOnNow();
    autoSleep::touch(millis());
    goScreen(SCR_MENU);
  }
  int shownPct(int pct, bool chg) { return chg ? ((pct + 2) / 5 * 5 > 99 ? 99 : (pct + 2) / 5 * 5) : pct; }
  void quickDraw(uint32_t now) {
    bool chg = charging();
    int pct = battery::pctShown();
    int dx = live ? 0 : (int)lroundf(6.0f * sinf(now / 47000.0f)), dy = live ? 0 : (int)lroundf(3.0f * sinf(now / 31000.0f));
    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB10_tr);
    const char* head = fault ? "CHARGER FAULT" : pct < 0 ? "USB POWER" : chg ? "CHARGING" : "CHARGED";
    if (oled.getStrWidth(head) > 114) oled.setFont(u8g2_font_7x13B_tr);
    oled.drawStr((128 - oled.getStrWidth(head)) / 2 + dx, 14 + dy, head);
    int bx = 36 + dx, by = (live ? 19 : 22) + dy;      // the battery: 52 x 20 with a nub
    oled.drawFrame(bx, by, 52, 20); oled.drawBox(bx + 52, by + 6, 3, 8);
    if (pct >= 0) {
      int w = 48 * pct / 100;
      if (w > 0) oled.drawBox(bx + 2, by + 2, w, 16);
      if (chg && live) {                                // stripes march through the empty part, toward full
        int ph = (int)((now / 90) % 8);
        for (int x = w; x < 48; x++) if (((x - ph) % 8 + 8) % 8 < 3) oled.drawVLine(bx + 2 + x, by + 5, 10);
      } else if (chg && ((now / 1000) & 1) && w < 44) oled.drawBox(bx + 2 + w, by + 2, 4, 16);   // REST: a slow blink
    }
    oled.setFont(u8g2_font_6x10_tr);
    char b[26];
    if (fault) snprintf(b, sizeof b, "unplug USB to clear");
    else if (pct < 0) snprintf(b, sizeof b, "no battery found");
    else if (chg) snprintf(b, sizeof b, "about %d%%", shownPct(pct, true));
    else if (pct >= 95) snprintf(b, sizeof b, "full");
    else snprintf(b, sizeof b, "%d%%", pct);
    oled.drawStr((128 - oled.getStrWidth(b)) / 2 + dx, (live ? 50 : 52) + dy, b);
    if (live) { oled.setFont(u8g2_font_5x7_tr); drawCentered("place the ball to play", 62); }
    oled.sendBuffer();
  }
  // the strips as a gauge: lit up to the level, with a light running up it while charging
  void drawStrip(uint32_t now) {
    strip.clear();
    int pct = battery::pctShown();
    if (pct >= 0 && !fault) {
      bool chg = charging();
      float top = shownPct(pct, chg) * (NUM_LEDS - 1) / 100.0f;
      uint32_t col = pct < 20 ? 0xFF2000 : pct < 50 ? 0xFFA000 : 0x00FF40;
      float breathe = 0.5f + 0.5f * sinf(now * 0.0021f);
      for (int i = 0; i <= (int)top; i++) strip.setPixelColor(i, strip.gamma32(dimColor(col, 0.30f)));
      glowAt(top, dimColor(col, 0.55f + 0.45f * breathe), 1.6f);                    // the level itself breathes
      if (chg) {
        float run = fmodf(now / 2400.0f, 1.0f) * (top + 3.0f) - 1.5f;
        if (run < top - 0.5f) glowAt(run, 0xFFFFFF, 1.4f);
      }
    } else if (fault) {
      if ((now / 400) & 1) fillLeds(0, 2, strip.Color(120, 0, 0));
    }
    strip.show();
  }
  void tick(uint32_t now) {
    if (!usbConnected()) {                    // unplugged
      cue(CUE_UNPLUG);
      if (!live && motionSensor::addr) autoSleep::sleepNow("idle - tilt to wake", true);   // nobody about: the normal sleep
      wake(); return;                       // somebody is here (or it can't sleep): back to the menu
    }
    if (autoSleep::lastAct > enterT + 300) { wake(); return; }     // the ball was placed or moved
    if (live && now - liveT0 >= LIVE_MS) goRest();
    if (!live && motionSensor::addr && now - lastImu >= 200) {             // picked up? show the level again
      lastImu = now;
      int16_t a[3];
      if (motionSensor::readAccel(a)) {
        if (!haveBase) { if (now - enterT >= 1500) { memcpy(base, a, sizeof base); haveBase = true; } }
        else {
          bool moved = false;
          for (int k = 0; k < 3; k++) if (abs(a[k] - base[k]) > MOTION_LSB) moved = true;
          if (moved) { goLive(now); return; }
          for (int k = 0; k < 3; k++) base[k] += (a[k] - base[k]) / 8;    // follow slow drift
        }
      }
    }
    bool chg = charging();
    if (chg != lastChg) {
      if (lastChg && !chg && !fault && now - edgeT0 > 1000 && edges == 0) cue(CUE_SUCCESS);   // the charge has finished
      lastChg = chg; edges++;
    }
    if (now - edgeT0 >= 3000) { if (edges >= 4) fault = true; edges = 0; edgeT0 = now; }
    if (chg || fault) fullT0 = 0;
    else if (!fullT0) fullT0 = now;
    else if (now - fullT0 >= FULL_SHOW_MS && motionSensor::addr) autoSleep::sleepNow("charged - tilt to wake", true);
    if (now - lastDraw >= (live ? 180u : 1000u) || !lastDraw) { lastDraw = now; quickDraw(now); }
    if (live && now - lastStrip >= 30) { lastStrip = now; drawStrip(now); }
  }
}
