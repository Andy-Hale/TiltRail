#pragma once

// ============================================================================
// APP: RECALL (v9.0.0) - watch the colors, then roll into each one in order
// ============================================================================
// A memory game in the family of the classic "repeat the growing sequence" toys, made
// for a rolling ball. Four colored pads fill the rail. The rig plays a sequence: each
// pad lights and sounds its own note. Then the player copies it by rolling the ball into
// each pad in order and letting it settle there. Every round adds one step.
//   - The sequence is drawn at random for every game, one step at a time, from all four
//     pads with equal odds. So the same color can come up several times in a row.
//   - A step counts when the ball ROLLS INTO a pad and settles there. A ball that is
//     already resting on a pad does not count: to repeat a color, or to play the pad
//     the ball starts on, roll out of the pad and back in.
//   - Rolling THROUGH a pad on the way to another one is free: only settling counts.
//   - Classic rules: the first mistake ends the game. Settling on the wrong pad is a
//     mistake, and so is taking longer than STEP_MS for one step.
//   - The score is the longest sequence copied. The best is saved (key "recall").
// One mistake ends the game, so a sensing error must never look like a mistake:
//   - a pad counts only well inside it (EDGE_IN LEDs from its inner edges; the dark LED
//     between two pads belongs to neither), and only after the ball has been there for
//     SETTLE_MS and nearly still for STILL_MS;
//   - if the rails have read poorly since power-up, the game says so before it starts.
// Each pad keeps its place and its note, so the game can be played by place and by ear,
// without telling the colors apart.
// Numbers to tune by play-testing are the constants just below.
namespace recall {
  const int NPAD = 4, PAD_W = 10, PAD_PITCH = 11;        // 10 lit LEDs, then 1 dark LED: 4 pads fill 43 LEDs
  const int MAXLEN = 64;
  const float EDGE_IN   = 1.5f;       // a pad counts this far inside its inner edges, LEDs
  const float EDGE_OUT  = 0.5f;       // "rolled out": the ball's center this far past the pad's last LED
  const uint32_t SETTLE_MS = 550;     // in the pad this long...
  const uint32_t STILL_MS  = 350;     // ...and slower than STILL_LPS for this long
  const float STILL_LPS = 6.0f;       // LEDs per second (about 42 mm/s)
  const uint32_t STEP_MS = 9000;      // time allowed for one step
  const uint32_t SHOW_MS_START = 620, SHOW_MS_MIN = 340, SHOW_MS_STEP = 20;   // how long each pad shows in the playback; shorter as the sequence grows
  const uint32_t SHOW_GAP_MS = 130;   // dark time between two pads of the playback
  const uint32_t INTRO_MS = 2600;
  const uint32_t PAD_RGB[NPAD] = {0x00C8FF, 0xFF6E00, 0xFF00A0, 0x78FF00};   // cyan, orange, magenta, lime
  enum RS : uint8_t { R_INTRO, R_WIPE, R_WATCH, R_INPUT, R_ROUND, R_FAIL, R_RESULT };
  RS st;
  uint8_t seq[MAXLEN]; int len, pos, shown, score, best; bool newBest, slow;
  uint32_t t0, lastFrame, lastOled, nextAt, stepT0, zoneT0, stillT0, flashUntil;
  int zone, flashPad, showPad; bool armed; int outOf;     // outOf: the pad the ball must leave before any pad can count

  int padLo(int k) { return k * PAD_PITCH; }
  int padHi(int k) { return k * PAD_PITCH + PAD_W - 1; }
  // the pad the ball is well inside, or -1 (an end pad reaches to its end stop)
  int zoneOf(float p) {
    for (int k = 0; k < NPAD; k++) {
      float lo = (k == 0) ? -99.0f : padLo(k) + EDGE_IN - 0.5f;
      float hi = (k == NPAD - 1) ? 999.0f : padHi(k) - EDGE_IN + 0.5f;
      if (p >= lo && p <= hi) return k;
    }
    return -1;
  }
  // has the ball's center left pad k altogether?
  bool outside(int k, float p) { return p < padLo(k) - 0.5f - EDGE_OUT || p > padHi(k) + 0.5f + EDGE_OUT; }
  uint32_t showMs() { int v = (int)SHOW_MS_START - (int)SHOW_MS_STEP * (len - 1); return (uint32_t)(v < (int)SHOW_MS_MIN ? (int)SHOW_MS_MIN : v); }

  void padNote(int k, uint16_t ms) {
#if !HAS_SPEAKER
    static const float OFF[NPAD] = {-4.0f, -1.0f, 2.0f, 5.0f};       // semitones round the buzzer's loud spot
    playNote(MUSIC_CENTER_HZ * powf(2.0f, OFF[k] / 12.0f), ms, 1.0f + MUSIC_TRIM * fabsf(OFF[k]));
#else
    static const float HZ[NPAD] = {261.63f, 329.63f, 392.00f, 523.25f};   // C4 E4 G4 C5: low, warm notes for the speaker
    playNote(HZ[k], ms, 1.0f);
#endif
  }

  // the pads: every pad at `base` (0..1), pad `lit` at full, and the ball's glow
  void drawPads(uint32_t now, float base, int lit, bool ballToo) {
    strip.clear();
    for (int k = 0; k < NPAD; k++) {
      uint32_t c;
      if (k == lit || (k == flashPad && now < flashUntil)) c = strip.gamma32(PAD_RGB[k]);
      else c = strip.gamma32(dimColor(PAD_RGB[k], base));
      fillLeds(padLo(k), padHi(k), c);
    }
    if (ballToo && present) glowAt(ballPos, 0xFFFFFF, 1.6f);
  }
  void drawStatus(const char* head, const char* line, int dots, int filled) {
    oled.clearBuffer();
    oled.setFont(u8g2_font_5x7_tr);
    char b[26]; snprintf(b, sizeof b, "RECALL   best %d", best); drawCentered(b, 8);
    drawTitle(head, 30);
    oled.setFont(u8g2_font_6x10_tr); drawCentered(line, 44);
    if (dots > 0 && dots <= 20) {                          // one dot per step; done ones are filled
      int x0 = (128 - (dots * 6 - 2)) / 2;
      for (int i = 0; i < dots; i++) { if (i < filled) oled.drawBox(x0 + i * 6, 54, 4, 4); else oled.drawFrame(x0 + i * 6, 54, 4, 4); }
    } else if (dots > 20) { snprintf(b, sizeof b, "%d of %d", filled, dots); drawCentered(b, 60); }
    oled.sendBuffer();
  }

  void startWatch(uint32_t now) { st = R_WATCH; shown = 0; showPad = -1; nextAt = now + 700; lastOled = 0; flashPad = -1; }
  void newGame(uint32_t now) {
    len = 1; score = 0; newBest = false; slow = false;
    seq[0] = (uint8_t)random(0, NPAD);
    startWatch(now);
  }
  void enter() {
    best = bestScore("recall", 0);
    introCard("RECALL", "watch, then roll into each color in order", PS_SOLO);
    st = R_INTRO; t0 = millis(); lastFrame = lastOled = 0; flashPad = -1; flashUntil = 0; showPad = -1;
  }
  void fail(uint32_t now, bool tooSlow) {
    slow = tooSlow; st = R_FAIL; t0 = now; lastOled = 0; flashPad = -1;
    cue(CUE_ERROR, 170, 300);
  }

  void tick(uint32_t now) {
    switch (st) {
    case R_INTRO: {
      if (now - lastFrame >= 25) { lastFrame = now; drawPads(now, 0.10f, (int)((now - t0) / 300) % NPAD, true); strip.show(); }
      if (now - t0 >= INTRO_MS) {
        // v8.1.0's contact score, since power-up: poor contact makes the reading wander
        if (rollSamples >= 5000 && contactScore(rollSamples, rollBad) < CONTACT_FAIR) {
          char b[64]; snprintf(b, sizeof b, "rail contact %d%%. wipe the rails for a fair game", (int)(contactScore(rollSamples, rollBad) + 0.5f));
          showMessage("WIPE THE RAILS?", b); cue(CUE_WARN, 300, 150);
          st = R_WIPE; t0 = now;
        } else newGame(now);
      }
      break; }

    case R_WIPE:
      if (now - lastFrame >= 25) { lastFrame = now; drawPads(now, 0.10f, -1, true); strip.show(); }
      if (now - t0 >= 3000) newGame(now);
      break;

    case R_WATCH: {
      if (now >= nextAt) {
        if (showPad >= 0) { showPad = -1; nextAt = now + SHOW_GAP_MS; }            // the dark gap after a pad
        else if (shown < len) {
          showPad = seq[shown++]; uint32_t d = showMs();
          padNote(showPad, (uint16_t)d); nextAt = now + d;
        } else {                                                                    // your turn
          st = R_INPUT; pos = 0; stepT0 = now; lastOled = 0;
          zone = present ? zoneOf(ballPos) : -1; zoneT0 = now; stillT0 = now;
          outOf = -1; armed = true;
          if (zone >= 0) { outOf = zone; armed = false; }  // a ball resting well inside a pad has to roll out first
          cue(CUE_READY, 1200, 40);
          break;
        }
      }
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.05f, showPad, false); strip.show(); }
      if (now - lastOled >= 400) {
        lastOled = now; char b[26]; snprintf(b, sizeof b, "round %d", len);
        drawStatus("WATCH", b, len, 0);
      }
      break; }

    case R_INPUT: {
      int z = present ? zoneOf(ballPos) : -1;
      if (z != zone) { zone = z; zoneT0 = now; }
      if (!present || fabsf(ballSpeed) >= STILL_LPS) stillT0 = now;
      if (!armed && (!present || outOf < 0 || outside(outOf, ballPos))) { armed = true; outOf = -1; }
      bool settled = armed && z >= 0 && now - zoneT0 >= SETTLE_MS && now - stillT0 >= STILL_MS;
      if (settled) {
        if (z != seq[pos]) { fail(now, false); break; }
        padNote(z, 300); flashPad = z; flashUntil = now + 240;
        armed = false; outOf = z;                          // this pad has to be left before anything counts again
        pos++; stepT0 = now; lastOled = 0;
        if (pos >= len) {                                  // the whole sequence copied
          score = len;
          if (score > best) { best = score; newBest = true; saveBestScore("recall", best); }
          st = R_ROUND; t0 = now;
          break;
        }
      } else if (now - stepT0 >= STEP_MS) { fail(now, true); break; }
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.22f, -1, true); strip.show(); }
      if (now - lastOled >= 300) {
        lastOled = now;
        const char* hint = (!armed && outOf >= 0 && pos < len && present) ? "roll out, then in" : "roll into each color";
        drawStatus("YOUR TURN", hint, len, pos);
      }
      break; }

    case R_ROUND: {                                        // a short breath, then one step more
      uint32_t el = now - t0;
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.22f, -1, true); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char b[26]; snprintf(b, sizeof b, "%d in a row", score); drawStatus("GOOD!", b, len, len); }
      if (el >= 350 && el < 380 && !tune::busy()) tune::play(SFX_WIN, 2);
      if (el >= 1100) {
        if (len >= MAXLEN) { st = R_RESULT; t0 = now; againPlace(); lastOled = 0; jingleHigh(); break; }
        seq[len++] = (uint8_t)random(0, NPAD);
        startWatch(now);
      }
      break; }

    case R_FAIL: {                                         // show and play the step it should have been
      uint32_t el = now - t0;
      int want = seq[pos];
      if (el >= 500 && flashPad != want) { padNote(want, 500); flashPad = want; flashUntil = now + 900; }
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.05f, -1, true); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; drawStatus(slow ? "TOO SLOW" : "NOT QUITE", "it was this one", len, pos); }
      if (el >= 1900) {
        st = R_RESULT; t0 = now; againPlace(); lastOled = 0; flashPad = -1;
        strip.clear(); strip.show();
        if (newBest) jingleHigh(); else jingleOver();
      }
      break; }

    case R_RESULT: {
      if (now - lastFrame >= 25) {
        lastFrame = now; strip.clear();
        bool again = againTick(now, 1500);
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
        if (again) { cue(CUE_STEP, 880, 80); newGame(now); break; }
      }
      if (now - lastOled >= 500) {
        lastOled = now;
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        drawCentered(newBest ? "NEW BEST!" : "RECALL", 10);
        char b[30]; snprintf(b, sizeof b, "%d", score);
        oled.setFont(u8g2_font_logisoso24_tn); drawCentered(b, 40);
        oled.setFont(u8g2_font_5x7_tr);
        snprintf(b, sizeof b, "steps in a row   best %d", best); drawCentered(b, 52);
        drawCentered("again: roll onto GREEN", 62);
        oled.sendBuffer();
      }
      if (now - t0 >= 60000) goScreen(SCR_GAMES);
      break; }
    }
  }
}
