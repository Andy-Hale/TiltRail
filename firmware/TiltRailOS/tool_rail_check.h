#pragma once

// v8.1.0: what a contact score means (first estimates from the first G2: about 99 % and up
// just after an alcohol wipe; the device was hard to use when the old "contact" figure read
// 87-98 %). Tune them once more units have been measured.
const float CONTACT_GOOD = 97.0f;      // at or above: clean
const float CONTACT_FAIR = 90.0f;      // below: wipe the rails and ball now

// ============================================================================
// APP: RAIL CHECK — guided self-diagnosis. The user follows a green pacer
// end-to-end 4 times at steady speed; the firmware logs micro-dropouts and
// position glitches per LED bin, then paints a defect map on the strip.
// (The FDC concept as a user routine: the track inspects itself.)
// ============================================================================
namespace railCheck {
  enum RS { INTRO, ALIGN, COUNT, PASS, RESULT };
  RS st; int passN; bool fwd;
  float pacer, lastP;
  bool wasPresent;
  uint32_t lastGaps;                // v7.5.1: gapEvents at the previous 20 Hz sample
  uint32_t t0, lastFrame, lastOled, lastSamp, lastMove, holdT0v;
  uint16_t visits[43]; uint8_t drops[43]; uint8_t stut[43];
  int worstBin, worstScore, binsBad;
  uint32_t rs0, rb0; float score;   // v8.1.0: the contact score over the four passes
  const int PASSES = 4;
  const float SPEED = 7.0f;      // pacer speed, LEDs/second (~steady slow roll)

  int binOf(float p) { int b = (int)(p + 0.5f); if (b < 0) b = 0; if (b > 42) b = 42; return b; }
  float startP() { return fwd ? 1.0f : (float)(NUM_LEDS - 2); }
  float endP()   { return fwd ? (float)(NUM_LEDS - 2) : 1.0f; }

  void enter() {
    st = INTRO; t0 = millis(); holdT0v = 0; passN = 0; fwd = true;
    rs0 = rollSamples; rb0 = rollBad; score = 100.0f;
    memset(visits, 0, sizeof visits); memset(drops, 0, sizeof drops); memset(stut, 0, sizeof stut);
    showMessage("RAIL CHECK", "follow the green pacer");
  }

  void tick(uint32_t now) {

    switch (st) {
    case INTRO:
      if (now - t0 >= 2600) {
        st = ALIGN; holdT0v = 0;
        showMessage("ALIGN", fwd ? "ball to the LEFT end" : "ball to the RIGHT end");
      }
      break;

    case ALIGN:
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        float blink = 0.5f + 0.5f * sinf(now * 0.012f);
        strip.setPixelColor((int)startP(), strip.gamma32(strip.Color(0, (uint8_t)(200 * blink), 0)));
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (ballStableNear(startP(), 3.0f, 800, now, holdT0v)) { st = COUNT; t0 = now; cue(CUE_READY, 523, 120); }
      break;

    case COUNT:
      if (now - t0 >= 1200) {
        st = PASS; pacer = startP(); t0 = now; lastSamp = lastMove = now;
        lastP = present ? rawPos : pacer; wasPresent = present; lastGaps = gapEvents;
        cue(CUE_GO, 1046, 150);
      }
      break;

    case PASS: {
      // pacer advances only while the user keeps up (pace guidance, not a test of speed)
      float lag = present ? (fwd ? pacer - ballPos : ballPos - pacer) : 99.0f;
      if (lag < 5.0f) pacer += (fwd ? 1.0f : -1.0f) * SPEED * (now - lastMove) / 1000.0f;
      lastMove = now;
      bool done = fwd ? (pacer >= endP()) : (pacer <= endP());

      if (now - lastSamp >= 50) {                        // data collection @ 20Hz
        lastSamp = now;
        if (present) {
          int b = binOf(rawPos);
          if (visits[b] < 60000) visits[b]++;
          // v7.5.1: presence now rides through short gaps, so count the gaps themselves -
          // 6 ms or longer, the size the August tests tied to track defects
          if (gapEvents != lastGaps && drops[b] < 250) drops[b]++;
          if (fabsf(rawPos - lastP) > 2.0f && stut[b] < 250) stut[b]++;           // position jump glitch
          lastP = rawPos;
        }
        lastGaps = gapEvents;
        wasPresent = present;
      }

      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        glowAt(pacer, 0x00C832, 2.0f);                   // the green pacer
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
      }
      if (now - lastOled >= 600) {
        lastOled = now;
        char b[40]; snprintf(b, sizeof b, "pass %d of %d: nice and steady", passN + 1, PASSES);
        showMessage("FOLLOW THE PACER", b);
      }

      if (done) {
        passN++; fwd = !fwd;
        if (passN >= PASSES) {                           // analyze
          worstBin = -1; worstScore = 0; binsBad = 0;
          for (int b = 1; b <= NUM_LEDS - 2; b++) {
            int s = drops[b] * 3 + stut[b];
            if (s > 0) binsBad++;
            if (s > worstScore) { worstScore = s; worstBin = b; }
          }
          // v8.1.0: the contact score first (dirt on the rails or ball shows up here long
          // before it shows as a bad spot), then the worst spot, if there is one
          score = contactScore(rollSamples - rs0, rollBad - rb0);
          char ttl[24], b[64];
          snprintf(ttl, sizeof ttl, "CONTACT %d%%", (int)(score + 0.5f));
          bool good = score >= CONTACT_GOOD;
          if (score < CONTACT_FAIR)  snprintf(b, sizeof b, "wipe the rails and ball with alcohol");
          else if (!good)            snprintf(b, sizeof b, "fair: wipe the rails and ball soon");
          else if (worstScore == 0)  snprintf(b, sizeof b, "rails clean, no bad spots");
          else                       snprintf(b, sizeof b, "rails clean. look near LED %d", worstBin);
          showMessage(ttl, b);
          Serial.printf("\n>> Rail Check: contact score %.1f %%, worst spot %s%d, %d LEDs flagged\n",
                        score, worstScore ? "near LED " : "none ", worstScore ? worstBin : 0, binsBad);
          if (good && worstScore == 0) jingleUp(); else jingleDown();
          st = RESULT; t0 = now;
        } else {
          st = ALIGN; holdT0v = 0; cue(CUE_STEP, 880, 100);
          showMessage("GOOD PASS", fwd ? "now: ball to LEFT end" : "now: ball to RIGHT end");
        }
      }
      break; }

    case RESULT:                                          // defect map on the strip
      if (now - lastFrame >= 40) {
        lastFrame = now;
        strip.clear();
        for (int b = 1; b <= NUM_LEDS - 2; b++) {
          int s = drops[b] * 3 + stut[b];
          strip.setPixelColor(b, s == 0 ? strip.Color(0, 55, 0)
                              : s < 3  ? strip.gamma32(strip.Color(200, 130, 0))
                                       : strip.gamma32(strip.Color(230, 0, 0)));
        }
        strip.show();
      }
      if (now - t0 >= 15000) goScreen(SCR_TOOLS);
      break;
    }
  }
}
