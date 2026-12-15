#pragma once

// ============================================================================
// CONFIRM - the guard in front of anything that erases saved data (v8.0.0, tally #7)
// ============================================================================
// Step 1, "are you sure?": YES is a small red zone at a random place in the middle of the
// rail, at least 9 LEDs from the ball. Balancing the ball there for 3 s says yes. Rolling
// to either end and resting there says no, and so do lifting the ball and waiting 15 s.
// (YES is not at an end on purpose: an end stop is where a ball comes to rest when
// somebody just tilts the rig about.)
// Step 2, the reading check: four colored lights appear at random places, and the OLED
// names three of them in words only. Hold the ball on each for 1.5 s, in that order. The
// strip gives no hint of the order, so somebody who can't read the screen can't pass.
// Holding on a wrong color, or 20 s without progress, cancels.
void resetScores(int which);             // defined after the games
namespace calibrate { void begin(bool force, int backTo); }
namespace confirm {
  enum : uint8_t { A_NONE, A_RESET, A_UNDO_CAL, A_RECAL };
  enum CS : uint8_t { ASK, READ, RESULT };
  uint8_t act = A_NONE; int arg = 0; int backScr = SCR_MENU; bool reading = false;
  char title[22] = "", subject[22] = "";
  CS st; uint32_t t0, lastFrame, lastOled, holdT0, endT0, lastProgress;
  float yesC; bool leftEnds;
  const char* const COLOR_NAME[4] = {"RED", "GREEN", "BLUE", "YELLOW"};
  const uint32_t COLOR_RGB[4] = {0xFF0000, 0x00DC28, 0x0050FF, 0xFFC800};
  const float SPOTS[6] = {4.5f, 11.5f, 18.5f, 24.5f, 31.5f, 37.5f};   // light centers; each light is 4 LEDs
  float lightC[4]; bool lightOn[4]; uint8_t lightCol[4], order[3], step; uint32_t zoneT0[4];
  char resultA[22], resultB[30]; bool didIt;

  // Ask. `ttl` is the question, `subj` what it is about; `readingCheck` adds step 2.
  void ask(uint8_t action, int a, const char* ttl, const char* subj, bool readingCheck, int back) {
    act = action; arg = a; reading = readingCheck; backScr = back;
    snprintf(title, sizeof title, "%s", ttl); snprintf(subject, sizeof subject, "%s", subj);
    goScreen(SCR_CONFIRM);
  }

  void enter() {
    st = ASK; t0 = millis(); lastFrame = lastOled = 0; holdT0 = endT0 = 0;
    float p = present ? ballPos : 21.0f;
    yesC = 21.0f;
    for (int k = 0; k < 40; k++) {
      float c = 6.0f + random(0, 31);                    // LED 6 .. 36
      if (fabsf(c - p) >= 9.0f) { yesC = c; break; }
    }
    if (fabsf(yesC - p) < 9.0f) yesC = (p < 21.0f) ? p + 12.0f : p - 12.0f;
    leftEnds = !(present && (ballPos <= 2.5f || ballPos >= NUM_LEDS - 3.5f));
  }

  void finish(bool yes, const char* a, const char* b) {
    didIt = yes;
    snprintf(resultA, sizeof resultA, "%s", a); snprintf(resultB, sizeof resultB, "%s", b);
    st = RESULT; t0 = millis();
    strip.clear(); strip.show();
    showMessage(resultA, resultB);
    if (yes) jingleDown(); else cue(CUE_CANCEL, 300, 150);
  }

  void execute() {
    if (act == A_RESET) { resetScores(arg); finish(true, "SCORES RESET", subject); }
    else if (act == A_UNDO_CAL) {
      bool ok = rails::undo();
      finish(ok, ok ? "CALIBRATION" : "NOTHING TO UNDO", ok ? "the one before is back" : "no earlier calibration");
    }
    else if (act == A_RECAL) { act = A_NONE; calibrate::begin(false, backScr); }
    else finish(false, "CANCELED", "nothing changed");
  }

  void startReading() {
    st = READ; t0 = millis(); step = 0; lastProgress = t0; lastOled = 0;
    float p = present ? ballPos : -99.0f;
    uint8_t pick[6]; int n = 0;
    for (uint8_t i = 0; i < 6; i++) if (fabsf(SPOTS[i] - p) > 5.0f) pick[n++] = i;
    for (int i = n - 1; i > 0; i--) { int j = random(0, i + 1); uint8_t t = pick[i]; pick[i] = pick[j]; pick[j] = t; }
    uint8_t col[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) { int j = random(0, i + 1); uint8_t t = col[i]; col[i] = col[j]; col[j] = t; }
    for (int i = 0; i < 4; i++) { lightC[i] = SPOTS[pick[i]]; lightCol[i] = col[i]; lightOn[i] = true; zoneT0[i] = 0; }
    // three of the four colors, in a random order of their own (the lights' places are shuffled
    // separately, so neither the places nor the colors give the order away)
    uint8_t ord[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) { int j = random(0, i + 1); uint8_t t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    for (int i = 0; i < 3; i++) order[i] = ord[i];
    cue(CUE_READY, 880, 80);
  }

  void tick(uint32_t now) {
    if (st == RESULT) {
      if (now - t0 >= 1700) { act = A_NONE; goScreen(backScr); }
      return;
    }

    if (st == ASK) {
      bool yes = ballStableNear(yesC, 2.6f, 3000, now, holdT0);
      bool atEnd = present && (ballPos <= 2.5f || ballPos >= NUM_LEDS - 3.5f);
      if (present && !atEnd) leftEnds = true;
      if (atEnd && leftEnds) { if (!endT0) endT0 = now; } else endT0 = 0;
      if (yes) { if (reading) startReading(); else execute(); return; }
      if ((endT0 && now - endT0 >= 1500) || now - t0 >= 15000) { finish(false, "CANCELED", "nothing changed"); return; }

      float fill = holdT0 ? fminf((now - holdT0) / 3000.0f, 1.0f) : 0;
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        fillLeds(0, 2, strip.Color(40, 40, 40)); fillLeds(NUM_LEDS - 3, NUM_LEDS - 1, strip.Color(40, 40, 40));
        float pulse = 0.5f + 0.5f * sinf(now * 0.008f);
        uint8_t r = (uint8_t)(90 + 60 * pulse + 105 * fill);
        fillLeds((int)yesC - 2, (int)yesC + 2, strip.gamma32(strip.Color(r, 0, 0)));
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
      }
      if (now - lastOled >= 200) {
        lastOled = now;
        oled.clearBuffer();
        drawTitle(title, 13);
        oled.setFont(u8g2_font_6x10_tr);
        drawCentered(subject, 26);
        drawCentered("YES: hold on RED", 40);
        drawCentered("NO: roll to an end", 51);
        if (fill > 0.03f) { oled.drawFrame(14, 56, 100, 6); oled.drawBox(14, 56, (int)(100 * fill), 6); }
        oled.sendBuffer();
      }
      return;
    }

    // READ: hold on the named colors, in order
    for (int i = 0; i < 4; i++) {
      if (!lightOn[i]) continue;
      if (ballStableNear(lightC[i], 2.3f, 1500, now, zoneT0[i])) {
        if (lightCol[i] == order[step]) {
          lightOn[i] = false; zoneT0[i] = 0; step++; lastProgress = now; lastOled = 0;
          cueRate(CUE_STEP, 0.9f + 0.1f * step, 700 + step * 150, 90);
          if (step >= 3) { execute(); return; }
        } else { finish(false, "CANCELED", "wrong color: nothing changed"); return; }
      }
    }
    if (now - lastProgress >= 20000) { finish(false, "CANCELED", "nothing changed"); return; }

    if (now - lastFrame >= 25) {
      lastFrame = now;
      strip.clear();
      for (int i = 0; i < 4; i++) {
        if (!lightOn[i]) continue;
        float k = zoneT0[i] ? 0.55f + 0.45f * fminf((now - zoneT0[i]) / 1500.0f, 1.0f) : 0.55f;
        fillLeds((int)(lightC[i] - 1.5f), (int)(lightC[i] + 1.5f), strip.gamma32(dimColor(COLOR_RGB[lightCol[i]], k)));
      }
      ballGlow(0xFFFFFF, 1.5f);
      strip.show();
    }
    if (now - lastOled >= 250) {
      lastOled = now;
      oled.clearBuffer();
      drawTitle(title, 13);
      oled.setFont(u8g2_font_6x10_tr);
      drawCentered("hold on, in order:", 30);
      // the three names on one line; the ones already done are struck through
      char line[26]; snprintf(line, sizeof line, "%s, %s, %s", COLOR_NAME[order[0]], COLOR_NAME[order[1]], COLOR_NAME[order[2]]);
      int x = (128 - oled.getStrWidth(line)) / 2; if (x < 0) x = 0;
      for (int k = 0; k < 3; k++) {
        const char* nm = COLOR_NAME[order[k]];
        oled.drawStr(x, 46, nm);
        int w = oled.getStrWidth(nm);
        if (k < step) oled.drawHLine(x, 42, w);
        x += w;
        if (k < 2) { oled.drawStr(x, 46, ","); x += oled.getStrWidth(", "); }
      }
      oled.setFont(u8g2_font_5x7_tr);
      drawCentered("a wrong color cancels", 61);
      oled.sendBuffer();
    }
  }
}
