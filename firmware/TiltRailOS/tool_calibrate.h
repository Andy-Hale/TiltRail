#pragma once

// ============================================================================
// APP: CALIBRATE (v8.0.0, tally #11) — rest the ball at each end, try it, save it
// ============================================================================
// 1. "roll the ball to the GREEN end and wait": the left end glows green. Tilt the rig and let the
//    ball rest against the end stop. Gravity puts it in the same place every time, which
//    holding it "at the first LED" by eye never did. 1.5 s of steady reading is taken.
//    A steady reading that isn't near an end of the rail is refused (a ball left in the
//    middle can't calibrate anything).
// 2. The same at the right end. The two readings must be at least half the range apart.
// 3. Checks from the board's README: rail top at most 2.8 V, low end at least 0.15 V.
//    A miss shows what to look at, and calibration carries on.
// 4. "TRY IT": the new calibration is live, not yet saved. The light follows the ball.
// 5. Save by using it: hold the ball on the green zone in the middle. A calibration that
//    maps the rail wrongly can't put the ball there, so it can't be saved. The orange
//    zone at the left end starts again.
// When Calibrate was required (no calibration for these rails) there is no way out except
// a saved calibration; after 3 failed tries the estimate is used for this session, so a
// rail the checks don't suit can never lock the device. Started from Tools, lifting the
// ball or a timeout keeps the old calibration.
// On a G2 the ball's center at an end stop is 0.65 mm past the end LED (END_REST_OVER).
namespace calibrate {
  enum CS : uint8_t { WHY, END_A, END_B, WARN, TRY, PICK, DONE };
  CS st; bool forced = false, saved = false; int backScr = SCR_TOOLS, doneScr = SCR_MENU; uint8_t fails = 0;
  uint32_t t0, lastFrame, lastOled, stableT0, zoneT0[2]; bool hintMid;
  const uint32_t HOLD_MS = 1500, DOUBT_HOLD_MS = 6000;
  float lastC, acc, cA, cB, oldA, oldB; uint32_t mvAcc; int nAcc;
  uint16_t oldPresent, mvA, mvB, lowMv, topAtCal; char warn[64];

  void begin(bool force, int backTo) { goScreen(SCR_CAL); forced = force; backScr = backTo; fails = 0; }
  void toEnd(CS which, uint32_t now) { st = which; t0 = now; stableT0 = 0; hintMid = false; lastOled = 0; }
  // put the calibration back as it was (leaving without saving)
  void leave() { if (!saved) { leftEnd = oldA; rightEnd = oldB; touchMv = oldPresent; } forced = false; }
  void enter() {
    onLeave = leave;
    st = WHY; t0 = millis(); saved = false; lastFrame = lastOled = 0;
    oldA = leftEnd; oldB = rightEnd; oldPresent = touchMv;
    showMessage("CALIBRATE", !forced ? "two quick steps" : rails::firstEver ? "first run: two quick steps" : "new rails: two quick steps");
  }

  void finish(const char* a, const char* b, int next) {
    st = DONE; t0 = millis(); doneScr = next;
    strip.clear(); strip.show();
    showMessage(a, b);
  }
  void fail(uint32_t now) {
    leftEnd = oldA; rightEnd = oldB; touchMv = oldPresent;
    fails++;
    if (!forced) { finish("NOT SAVED", "the old calibration stays", backScr); return; }
    if (fails >= 3) {                                     // never lock the device: fall back to the estimate
      rails::state = rails::ST_ESTIMATE; rails::active = -1; rails::apply();
      oldA = leftEnd; oldB = rightEnd; oldPresent = touchMv;
      finish("USING AN ESTIMATE", "calibrate later: Settings, Tools", SCR_MENU);
      return;
    }
    cue(CUE_ERROR, 200, 200); toEnd(END_A, now);
  }

  // true once the raw reading has held within +/-30 counts for `need` ms
  bool steady(uint32_t now, uint32_t need, float& avg, uint16_t& mv) {
    if (!present) { stableT0 = 0; return false; }
    if (!stableT0 || fabsf((float)rawCounts - lastC) > 30.0f) { stableT0 = now; lastC = rawCounts; acc = 0; mvAcc = 0; nAcc = 0; }
    acc += rawCounts; mvAcc += wiperMv; nAcc++;
    if (now - stableT0 >= need && nAcc > 100) { avg = acc / nAcc; mv = (uint16_t)(mvAcc / nAcc); return true; }
    return false;
  }

  void save(uint32_t now) {
    rails::store(topAtCal, cA, cB, lowMv);
    offEndCount = 0; askedToRecalibrate = false;                   // a fresh calibration: start the drift watch again
    saved = true; forced = false;
    Serial.printf("\n>> calibrated: left %.0f  right %.0f  top %u mV  low end %u mV\n", cA, cB, topAtCal, lowMv);
    jingleUp();
    finish("CALIBRATED", "saved for these rails", backScr);
    (void)now;
  }

  // the picture for steps 1 and 2: a tilted beam, the ball rolling to its low end
  void drawEnd(uint32_t now, bool left, bool doubt, float prog) {
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr);
    drawCentered(doubt ? "is the ball at the" : "roll the ball to the", 9);
    drawCentered(doubt ? "GREEN end?" : "GREEN end and wait", 20);
    int xl = 14, xr = 114, yl = left ? 50 : 36, yr = left ? 36 : 50;
    oled.drawLine(xl, yl, xr, yr); oled.drawLine(xl, yl + 1, xr, yr + 1);
    oled.drawBox(left ? xl - 4 : xr + 1, (left ? yl : yr) - 9, 4, 11);            // the end stop
    float k = fminf((now % 1600) / 1100.0f, 1.0f); k = k * k;                     // the ball speeds up down the slope
    float bx = left ? 64 - 40 * k : 64 + 40 * k;
    float by = yl + (yr - yl) * (bx - xl) / (float)(xr - xl) - 7;
    oled.drawDisc((int)bx, (int)by, 6);
    oled.setFont(u8g2_font_5x7_tr);
    if (prog > 0.02f) { oled.drawFrame(14, 57, 100, 6); oled.drawBox(14, 57, 1 + (int)(99 * prog), 6); }
    else if (hintMid) drawCentered("all the way to the end", 63);
    oled.sendBuffer();
  }
  void stripEnd(uint32_t now, bool left) {
    strip.clear();
    uint32_t t = now / 70;
    for (int i = 4; i < NUM_LEDS - 4; i++)                                         // dots that run toward the end
      if ((left ? (i + t) : (i + 8000 - t)) % 8 == 0) strip.setPixelColor(i, strip.Color(30, 30, 30));
    float pulse = 0.55f + 0.45f * sinf(now * 0.008f);
    uint32_t g = strip.gamma32(strip.Color(0, (uint8_t)(255 * pulse), 30));
    if (left) fillLeds(0, 2, g); else fillLeds(NUM_LEDS - 3, NUM_LEDS - 1, g);
    strip.show();
  }

  void tick(uint32_t now) {
    switch (st) {
    case WHY:
      if (now - t0 >= 1600) toEnd(END_A, now);
      break;

    case END_A:
    case END_B: {
      bool first = (st == END_A);
      const float full = 4095.0f;
      const float hiEnd = 0.80f * full, loEnd = 0.30f * full, farEnough = 0.50f * full;
      // could the reading be an end stop at all? A ball resting mid-rail is not, and its
      // "hold still" bar must not fill: the hint shows in its place.
      bool plausible = present && (first ? (rawCounts > hiEnd || rawCounts < loEnd) : (fabsf((float)rawCounts - cA) >= farEnough));
      if (plausible) hintMid = false;
      // The left end reads high on a TiltRail. A low reading there nearly always means the ball
      // is at the other end, and saving it would mirror every light. So the screen asks, and only
      // a long hold is accepted: rails that really are wired the other way round still work.
      bool doubt = first && present && rawCounts < loEnd;
      uint32_t need = doubt ? DOUBT_HOLD_MS : HOLD_MS;
      float c; uint16_t mv;
      if (steady(now, need, c, mv)) {
        bool ok = first ? (c > hiEnd || c < loEnd) : (fabsf(c - cA) >= farEnough);
        if (!ok) { hintMid = true; stableT0 = 0; lastOled = 0; }
        else if (first) { cA = c; mvA = mv; cue(CUE_STEP, 880, 90); toEnd(END_B, now); }
        else {
          cB = c; mvB = mv; topAtCal = railTopMv; lowMv = mvA < mvB ? mvA : mvB;
          cueRate(CUE_STEP, 1.12f, 1175, 90);
          warn[0] = 0;
          if (topAtCal > 2800)
            snprintf(warn, sizeof warn, "rail top reads %u mV (2800 max). see README R8/R9 table", topAtCal);
          else if (lowMv < 150)
            snprintf(warn, sizeof warn, "low end reads %u mV (150 min). see README R8/R9 table", lowMv);
          if (lowMv > 0)
            Serial.printf("\n>> rail A is about %.0f ohm if R8/R9 are the factory 1.47k/480 (README jumper table)\n",
                          480.0f * (topAtCal - lowMv) / lowMv);
          leftEnd = cA; rightEnd = cB; touchMv = rails::presenceFor(lowMv);   // live, not saved yet
          if (warn[0]) { st = WARN; t0 = now; strip.clear(); strip.show(); showMessage("CHECK JUMPERS", warn); }
          else { st = TRY; t0 = now; showMessage("TRY IT", "the light should follow the ball"); }
        }
        break;
      }
      if (now - t0 >= 60000) { fail(now); break; }
      if (now - lastFrame >= 25) { lastFrame = now; stripEnd(now, first); }
      if (now - lastOled >= 120) {
        lastOled = now;
        drawEnd(now, first, doubt, (plausible && stableT0) ? fminf((float)(now - stableT0) / need, 1.0f) : 0);
      }
      break; }

    case WARN:
      if (now - t0 >= 4500) { st = TRY; t0 = now; showMessage("TRY IT", "the light should follow the ball"); }
      break;

    case TRY:
      if (now - lastFrame >= 16) {
        lastFrame = now; strip.clear();
        strip.setPixelColor(0, strip.Color(0, 40, 0)); strip.setPixelColor(NUM_LEDS - 1, strip.Color(0, 40, 0));
        ballGlow(0xFFFFFF, 2.5f);
        strip.show();
      }
      if (now - t0 >= 4000) {
        st = PICK; t0 = now; zoneT0[0] = zoneT0[1] = 0;
        showMessage("SAVE IT?", "hold on GREEN to save. ORANGE = do again");
      }
      break;

    case PICK: {
      bool yes = ballStableNear(21.0f, 3.2f, 1200, now, zoneT0[0]);
      bool redo = ballStableNear(2.0f, 2.6f, 1500, now, zoneT0[1]);
      if (yes) { save(now); break; }
      if (redo) { cue(CUE_CANCEL, 440, 120); toEnd(END_A, now); leftEnd = oldA; rightEnd = oldB; touchMv = oldPresent; break; }
      if (now - t0 >= 30000) { fail(now); break; }
      if (now - lastFrame >= 16) {
        lastFrame = now; strip.clear();
        float f0 = zoneT0[0] ? fminf((now - zoneT0[0]) / 1200.0f, 1.0f) : 0;
        float f1 = zoneT0[1] ? fminf((now - zoneT0[1]) / 1500.0f, 1.0f) : 0;
        fillLeds(18, 24, strip.gamma32(strip.Color(0, (uint8_t)(110 + 145 * f0), 25)));
        fillLeds(0, 4, strip.gamma32(strip.Color((uint8_t)(150 + 105 * f1), (uint8_t)(55 + 40 * f1), 0)));
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      break; }

    case DONE:
      if (now - t0 >= 1800) goScreen(doneScr);
      break;
    }
  }
}
