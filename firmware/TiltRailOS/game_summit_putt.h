#pragma once

// ============================================================================
// APP: SUMMIT PUTT — stop the ball inside the window. 9 holes, golf scoring.
// v8.0.0: the first green is never under the ball; the green stops shrinking at 3 LEDs
// (Lumen Chase's own floor; it used to reach 2); a how-to card; the screen says what a
// stroke is.
// ============================================================================
namespace summitPutt {
  enum SS : uint8_t { INTRO, HOLE, DONE };
  SS st; int hole, strokes, totalStrokes; float pin, tol;
  const float EDGE_MARGIN = 0.8f;      // LEDs. A ball has to go this far off the green before it can come back for another stroke
  bool wasIn; uint32_t settleT0, t0, lastFrame, lastOled;

  void newHole() {
    float from = present ? ballPos : pin;
    for (int t = 0; t < 30; t++) { pin = 2 + random(0, NUM_LEDS - 4); if (fabsf(pin - from) >= 8) break; }
    if (fabsf(pin - from) < 8) pin = from < 21 ? from + 10 : from - 10;
    tol = fmaxf(1.5f, 3.0f - hole * 0.25f);
    strokes = 0; wasIn = false; settleT0 = 0;
  }
  void enter() {
    st = INTRO; hole = 0; totalStrokes = 0; pin = 21; t0 = millis(); lastOled = 0;
    introCard("SUMMIT PUTT", "stop on the green. fewest strokes wins", PS_SOLO);
  }

  void tick(uint32_t now) {
    if (st == INTRO) { if (now - t0 >= 2600) { st = HOLE; newHole(); } return; }
    if (st == DONE) { if (now - t0 >= 6500) goScreen(SCR_GAMES); return; }

    bool in = present && fabsf(ballPos - pin) <= tol + (wasIn ? EDGE_MARGIN : 0);
    if (in && !wasIn) { strokes++; settleT0 = now; beep(700, 30); }
    if (!in) settleT0 = 0;
    wasIn = in;

    if (settleT0 && now - settleT0 >= 1200) {    // HOLED
      totalStrokes += strokes;
      jingleUp();
      hole++;
      if (hole >= 9) {
        st = DONE; t0 = now;
        int par = 18, diff = totalStrokes - par;
        int best = bestScore("summit", 99);
        if (totalStrokes < best) { saveBestScore("summit", totalStrokes); best = totalStrokes; }
        char b[48]; snprintf(b, sizeof b, "%d strokes, par %d (%+d). best %d", totalStrokes, par, diff, best);
        showMessage("ROUND DONE", b);
        return;
      }
      newHole();
    }

    if (now - lastFrame >= 12) {
      lastFrame = now;
      strip.clear();
      float fill = settleT0 ? fminf((now - settleT0) / 1200.0f, 1.0f) : 0;
      for (int i = (int)ceilf(pin - tol); i <= (int)floorf(pin + tol); i++)
        if (i >= 0 && i < NUM_LEDS)
          strip.setPixelColor(i, strip.gamma32(strip.Color(0, (uint8_t)(80 + 175 * fill), 20)));
      if ((int)pin >= 0 && (int)pin < NUM_LEDS)
        strip.setPixelColor((int)pin, strip.gamma32(strip.Color(255, 180, 0)));
      ballGlow(0xFFFFFF, 1.8f);
      strip.show();
    }
    if (now - lastOled >= 400) {
      lastOled = now;
      oled.clearBuffer();
      oled.setFont(u8g2_font_6x10_tr);
      char b[28];
      snprintf(b, sizeof b, "HOLE %d/9   par 2", hole + 1); drawCentered(b, 10);
      oled.setFont(u8g2_font_10x20_tr);
      snprintf(b, sizeof b, "%d", strokes); drawCentered(b, 33);
      oled.setFont(u8g2_font_6x10_tr);
      snprintf(b, sizeof b, "strokes   total %d", totalStrokes); drawCentered(b, 48);
      oled.setFont(u8g2_font_5x7_tr);
      drawCentered("entering green = 1 stroke", 62);
      oled.sendBuffer();
    }
  }
}
