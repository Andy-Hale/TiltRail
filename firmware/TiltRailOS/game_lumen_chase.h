#pragma once

// ============================================================================
// APP: LUMEN CHASE (game logic from v6.1, screens fixed, big score font)
// ============================================================================
namespace lumenChase {
  const uint32_t GAME_MS = 70000UL, DWELL_MS = 1000, GRACE_MS = 150;   // 70s game (2026 request)
  const uint32_t SHOW_MS = 3000;
  const int W_START = 7, W_END = 3, MIN_JUMP = 8;                      // difficulty floor: 3-LED zones
  enum CState { ATTRACT, COUNTDOWN, PLAY, GAMEOVER };
  CState st;
  uint32_t stateT0, lastFrame, lastTick, lastOled, enterT;
  int score, high, zoneW, lastSecLeft;
  float zoneC;
  uint32_t dwellStart, lastInZone;
  bool dwelling, newHigh, oledFlash;
  float holdP; uint32_t holdT0;

  // (the saved-data name "lumen" is from the game's first version; keeping it keeps the best)
  void loadHigh()  { prefs.begin("lumen", false); high = prefs.getInt("high", 0); prefs.end(); }
  void saveHigh()  { prefs.begin("lumen", false); prefs.putInt("high", high); prefs.end(); }
  void resetHigh() { high = 0; saveHigh(); }

  void oledAttract(bool blink) {
    char s[24];
    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB14_tr);
    drawCentered("LUMEN", 16); drawCentered("CHASE", 34);          // two lines: never clips
    oled.setFont(u8g2_font_6x10_tr);
    snprintf(s, sizeof s, "HIGH %d", high); drawCentered(s, 48);
    if (blink) drawCentered("hold ball to start", 62);        // 18 chars: fits
    oled.sendBuffer();
  }
  void oledCountdown(int k) {
    oled.clearBuffer();
    if (k > 0) { char s[12]; snprintf(s, sizeof s, "%d", k);
      oled.setFont(u8g2_font_logisoso24_tn); drawCentered(s, 44); }
    else { oled.setFont(u8g2_font_ncenB14_tr); drawCentered("GO!", 40); }
    oled.sendBuffer();
  }
  void oledPlay(int secLeft) {
    char t[16], s[20];
    snprintf(t, sizeof t, "%d:%02d", secLeft / 60, secLeft % 60);
    oled.clearBuffer();
    oled.setFont(u8g2_font_logisoso24_tn); drawCentered(t, 30);
    oled.setFont(u8g2_font_10x20_tr);                    // BIG score (per request)
    snprintf(s, sizeof s, "%d", score); oled.drawStr(0, 62, s);
    oled.setFont(u8g2_font_6x10_tr);
    snprintf(s, sizeof s, "HI %d", high);
    oled.drawStr(128 - oled.getStrWidth(s), 60, s);
    oled.sendBuffer();
  }
  void oledOver(bool flashOn) {
    char s[20];
    oled.clearBuffer();
    if (newHigh && flashOn) { oled.setDrawColor(1); oled.drawBox(0, 0, 128, 64); oled.setDrawColor(0); }
    oled.setFont(u8g2_font_6x10_tr);
    drawCentered(newHigh ? "NEW HIGH SCORE!" : "GAME OVER", 10);
    oled.setFont(u8g2_font_logisoso24_tn);
    snprintf(s, sizeof s, "%d", score); drawCentered(s, 40);
    oled.setFont(u8g2_font_5x7_tr);
    snprintf(s, sizeof s, "high %d", high); drawCentered(s, 52);
    drawCentered("again: roll onto GREEN", 62);
    oled.setDrawColor(1);
    oled.sendBuffer();
  }

  int widthFor(uint32_t el) {
    int w = W_START - (int)((uint32_t)(W_START - W_END) * el / GAME_MS);
    return w < W_END ? W_END : w;
  }
  void clampZone() {
    float half = zoneW / 2.0f;
    if (zoneC - half < 0) zoneC = half;                  // full rail (v7.2.3)
    if (zoneC + half > NUM_LEDS - 1) zoneC = NUM_LEDS - 1 - half;
  }
  void spawnZone() {
    for (int t = 0; t < 40; t++) {
      float c = random(0, NUM_LEDS);
      float half = zoneW / 2.0f;
      if (c - half < 0 || c + half > NUM_LEDS - 1) continue;
      if (present && fabsf(c - ballPos) < MIN_JUMP) continue;
      zoneC = c; break;
    }
    clampZone(); dwelling = false;
  }
  // a point: two rising beeps, higher for a narrower zone, then the new zone's own
  void pointSound(int pts) {
    static TuneStep tune[3];
    tune[0] = {(uint16_t)(660 + pts * 60), 80};
    tune[1] = {(uint16_t)(990 + pts * 90), 95};
    tune[2] = {523, 70};
    tune::play(tune, 3, beep);
  }
  bool inZone() { return present && fabsf(ballPos - zoneC) <= zoneW / 2.0f + 0.25f; }

  void renderPlay(uint32_t now, uint32_t elapsed) {
    strip.clear();
    bool lastTen = (GAME_MS - elapsed) <= 10000;
    float pulse = 0.55f + 0.45f * sinf(now * 0.008f);
    int zLo = (int)ceilf(zoneC - zoneW / 2.0f), zHi = (int)floorf(zoneC + zoneW / 2.0f);
    float fill = dwelling ? (float)(now - dwellStart) / DWELL_MS : 0.0f;
    if (fill > 1) fill = 1;
    for (int i = zLo; i <= zHi; i++) {
      if (i < 0 || i >= NUM_LEDS) continue;
      float dEdge = fminf(i - zLo, zHi - i) + 1.0f;
      float need  = (zHi - zLo) / 2.0f + 1.0f;
      bool greened = dwelling && (fill >= dEdge / need * 0.999f);
      uint32_t c = greened ? strip.Color(0, 200, 30)
                 : lastTen ? strip.Color((uint8_t)(255 * pulse), (uint8_t)(60 * pulse), 0)
                           : strip.Color((uint8_t)(255 * pulse), (uint8_t)(160 * pulse), 0);
      strip.setPixelColor(i, strip.gamma32(c));
    }
    ballGlow(0xFFFFFF, 2.0f);
    strip.show();
  }

  void enter() {
    st = ATTRACT; holdP = -1; lastOled = 0; lastFrame = 0; oledFlash = false;
    enterT = millis();
    oledAttract(true);
  }

  void tick(uint32_t now) {
    switch (st) {
    case ATTRACT: {
      if (now - lastFrame >= 12) {
        strip.clear();
        float breathe = 0.35f + 0.30f * sinf(now * 0.002f);
        for (int i = 0; i < NUM_LEDS; i++) {
          uint16_t hue = (uint16_t)((uint32_t)i * 54613UL / (NUM_LEDS - 1) + now * 6);
          strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, (uint8_t)(255 * breathe))));
        }
        ballGlow(0xFFFFFF, 2.5f);
        strip.show();
        lastFrame = now;
      }
      if (now - lastOled >= 800) { oledFlash = !oledFlash; oledAttract(oledFlash); lastOled = now; }
      if (present) {                                     // start-hold anywhere (v7.2.3)
        // v8.0.0: the hold can't start in the first 1.5 s, so the title and high score are seen
        if (holdP < 0 || fabsf(ballPos - holdP) > 1.5f || now - enterT < 1500) { holdP = ballPos; holdT0 = now; }
        else if (now - holdT0 >= 1000) { st = COUNTDOWN; stateT0 = now; holdP = -1; lastTick = 0; }
      } else holdP = -1;
      break; }

    case COUNTDOWN: {
      uint32_t el = now - stateT0;
      int k = 3 - (int)(el / 800);
      if (now - lastTick >= 800 || lastTick < stateT0) {
        if (k == 0) cue(CUE_GO, 1046, 300); else cue(CUE_TICK, 523, 120);
        oledCountdown(k); lastTick = now;
      }
      strip.clear();
      int bar = (k > 0) ? k * 6 : 0;
      for (int i = 0; i < bar; i++) {
        strip.setPixelColor(i, strip.Color(200, 200, 200));
        strip.setPixelColor(NUM_LEDS - 1 - i, strip.Color(200, 200, 200));
      }
      strip.show();
      if (el >= 2800) {
        st = PLAY; stateT0 = now; score = 0; newHigh = false;
        zoneW = W_START; spawnZone(); beep(523, 60); lastSecLeft = -1;
      }
      break; }

    case PLAY: {
      uint32_t elapsed = now - stateT0;                  // the clock runs on while the ball is off the rails
      if (elapsed >= GAME_MS) {
        st = GAMEOVER; stateT0 = now; againPlace();
        newHigh = (score > high);
        if (newHigh) { high = score; saveHigh(); }
        oledOver(true);
        if (newHigh) jingleHigh(); else jingleOver();
        break;
      }
      int w = widthFor(elapsed);
      if (w != zoneW) { zoneW = w; clampZone(); }
      if (inZone()) {
        lastInZone = now;
        if (!dwelling) { dwelling = true; dwellStart = now; }
        if (now - dwellStart >= DWELL_MS) {
          int pts = 8 - zoneW; score += pts;
          pointSound(pts);
          spawnZone();
          oledPlay(lastSecLeft < 0 ? (int)((GAME_MS - elapsed) / 1000) : lastSecLeft);
        }
      } else if (dwelling && now - lastInZone > GRACE_MS) dwelling = false;
      int secLeft = (int)((GAME_MS - elapsed) / 1000);
      if (secLeft != lastSecLeft) {
        lastSecLeft = secLeft; oledPlay(secLeft);
        if (secLeft <= 10 && secLeft > 0 && !tune::busy()) beep(1200, 25);
      }
      if (now - lastFrame >= 8) { renderPlay(now, elapsed); lastFrame = now; }
      break; }

    case GAMEOVER: {
      bool showing = now - stateT0 < SHOW_MS;            // first the score on the strip, then the "again" pad
      if (now - lastFrame >= (newHigh && showing ? 45 : 25)) {
        strip.clear();
        if (!showing) {
          if (againTick(now, 1200)) { st = COUNTDOWN; stateT0 = now; lastTick = 0; strip.clear(); }
          ballGlow(0xFFFFFF, 1.8f);
        } else if (newHigh) {
          for (int k = 0; k < 12; k++)
            strip.setPixelColor(random(0, NUM_LEDS), strip.gamma32(strip.ColorHSV(random(0, 65535), 255, 255)));
        } else {
          int bar = high > 0 ? (int)((float)score / high * NUM_LEDS) : score;
          if (bar > NUM_LEDS) bar = NUM_LEDS;
          for (int i = 0; i < bar; i++) strip.setPixelColor(i, strip.Color(0, 160, 40));
        }
        strip.show(); lastFrame = now;
      }
      if (newHigh && st == GAMEOVER && now - lastOled >= 300) { oledFlash = !oledFlash; oledOver(oledFlash); lastOled = now; }
      if (st == GAMEOVER && now - stateT0 >= 60000) goScreen(SCR_GAMES);
      break; }
    }
  }
}
