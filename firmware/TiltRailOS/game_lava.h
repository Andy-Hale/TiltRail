#pragma once

// ============================================================================
// APP: LAVA (v8.0.0 rebuild, tally #5 and #6) — the floor is lava: stay on the dark ground
// ============================================================================
// The round starts with safe ground built round wherever the ball is. Lava (red) covers
// the rest. It does not kill on touch: it heats the ball, and ground cools it. At 100
// heat the ball burns up. Every 20 s a new wave makes it harder:
//   Shift     the next ground's edges blink green, the ground that will be lost shimmers
//             orange, then a path opens and lava pours in from the far side. Race it.
//   Creep     (wave 2) between shifts the ground's edges inch inward.
//   Eruption  (wave 3) a spot of ground bubbles, bursts for 2 s, then cools.
//   Leap      (wave 4) a shift with no path: 2-3 LEDs of lava to dash across.
//   Embers    gold sparks worth 5 points; from wave 5 some sit 1 LED inside the lava.
//   Wave 6+   narrower ground, shorter warnings, faster lava, hazards overlap; from wave 7
//             shorter rests between shifts, hotter lava, and ground that cools the ball
//             less and less (not at all from wave 16), so every round does end.
// Where and when things happen is drawn at random as the round plays; only the
// difficulty table is fixed. Fairness rules the code keeps at every wave:
//   1. the first ground is built round the ball
//   2. no ground turns to lava without a visible warning of at least the wave's warning
//      time (never under 1.2 s); creep is the one slow, always-visible exception
//   3. a shift shows where it is going when its warning starts, and moves at most 28 LEDs
//   4. lava flows at 25 LEDs/s at most
//   5. a leap's band is 3 LEDs at most
//   6. an eruption leaves 6 LEDs of ground in one piece
//   7. the ball's center may sit half an LED into lava for free, the same at both ends
namespace lava {
  // ---- numbers to tune by feel ----
  const uint32_t WAVE_MS = 20000, EMBER_LIFE_MS = 5000, ERUPT_HOT_MS = 2000, INTRO_MS = 1500;
  const float MIN_SAFE = 6.0f;
  const float HEAT_EARLY = 50.0f, HEAT_LATE = 70.0f, COOL = 20.0f;   // heat per second
  const float HEAT_STEP = 6.0f, HEAT_MAX = 130.0f;      // from wave 6 lava heats a little more each wave
  const int   LATE_GAP_STEP_MS = 300, LATE_GAP_MIN_MS = 1500;
  const float COOL_STEP = 2.0f;         // from wave 7 the ground cools the ball less each wave (none from wave 16)
  const int   LEAP_PCT = 35, LEAP_PCT_LATE = 50;        // how often a shift is a leap (late = wave 9 on)
  const int   EMBER_PTS = 5;
  const float CREEP = 0.20f;            // LEDs per second per side, jittered +/- 25 %
  const float EDGE_GRACE = 0.5f;
  struct Wave { float width, warnS, flow; uint16_t gapLo, gapHi; };
  const Wave WAVES[5] = {{16, 2.5f, 10, 7000, 9000}, {14, 2.2f, 12, 6000, 8000}, {12, 2.0f, 14, 6000, 8000},
                         {11, 1.8f, 16, 5000, 7000}, {10, 1.6f, 18, 5000, 7000}};
  Wave waveSpec(int n) {
    if (n <= 5) return WAVES[n < 1 ? 0 : n - 1];
    Wave w = WAVES[4]; int k = n - 5;
    w.width = fmaxf(7.0f, 10.0f - k); w.warnS = fmaxf(1.2f, 1.6f - 0.1f * k);
    w.flow = fminf(25.0f, 18.0f + 2.0f * k);
    int lo = 4000 - LATE_GAP_STEP_MS * (k - 1);          // from wave 7 the rests between shifts shorten,
    if (lo < LATE_GAP_MIN_MS) lo = LATE_GAP_MIN_MS;      // so every round does end
    w.gapLo = (uint16_t)lo; w.gapHi = (uint16_t)(lo + 2000);
    return w;
  }
  float heatRate(int n) {                                // heat per second while in lava
    if (n <= 2) return HEAT_EARLY;
    if (n <= 5) return HEAT_LATE;
    return fminf(HEAT_MAX, HEAT_LATE + HEAT_STEP * (n - 5));
  }
  float coolRate(int n) {                                // heat lost per second on safe ground
    if (n <= 6) return COOL;
    return fmaxf(0.0f, COOL - COOL_STEP * (n - 6));
  }

  enum LS : uint8_t { PAD, COUNT, PLAY, BURN, OVER };
  enum : uint8_t { S_IDLE, S_WARN, S_FLOW };
  enum : uint8_t { E_IDLE, E_WARN, E_HOT };
  LS st; uint32_t t0, playT0, lastTick, lastFrame, lastOled, lastSizzle, bannerUntil;
  float gA, gB;                         // the safe ground, from LED position gA to gB
  uint8_t sh; bool leap, lastLeap; int dir, lastDir, sameDir;
  float nA, nB, fA, fB; uint32_t shT0, nextShift; float prevC[2];
  uint8_t er; float eA, eB; uint32_t erT0, nextErupt;
  float creepRate;
  bool emberOn; float emberP; uint32_t emberT0, nextEmber;
  float heat, padC, holdP; uint32_t holdT0;
  int score, embers, wave, best; bool newBest;

  const TuneStep SFX_SHIFT[] = {{880, 90}, {0, 60}, {880, 90}};
  const TuneStep SFX_WAVE[]  = {{523, 70}, {659, 70}, {784, 70}, {1046, 120}};
  const TuneStep SFX_EMBER[] = {{1318, 45}, {1568, 70}};
  const TuneStep SFX_BURN[]  = {{440, 120}, {330, 120}, {220, 160}, {150, 320}};

  // Is position p safe ground right now?
  bool safeAt(float p) {
    if (sh == S_FLOW) {
      if (leap) { if (!((p >= fA && p <= fB) || (p >= nA && p <= nB))) return false; }
      else if (p < fA || p > fB) return false;
    } else if (p < gA || p > gB) return false;
    if (er == E_HOT && p >= eA && p <= eB) return false;
    return true;
  }
  bool ballInLava() {
    if (!present) return true;          // a lifted ball heats like lava: no lifting it over a shift
    return !(safeAt(ballPos) || safeAt(ballPos - EDGE_GRACE) || safeAt(ballPos + EDGE_GRACE));
  }
  // Is LED i showing a warning (ground that is about to become lava)?
  bool warnAt(int i) {
    float p = (float)i;
    if (sh == S_WARN && p >= gA && p <= gB && (leap || p < nA || p > nB)) return true;
    if (er == E_WARN && p >= eA && p <= eB) return true;
    return false;
  }

  void startRound(float c) {
    Wave w = waveSpec(1);
    gA = c - w.width / 2; gB = c + w.width / 2;
    if (gA < 0) { gB -= gA; gA = 0; }
    if (gB > NUM_LEDS - 1) { gA -= gB - (NUM_LEDS - 1); gB = NUM_LEDS - 1; }
    sh = S_IDLE; er = E_IDLE; leap = lastLeap = false; dir = lastDir = 0; sameDir = 0;
    prevC[0] = (gA + gB) / 2; prevC[1] = -99;
    emberOn = false; heat = 0; score = 0; embers = 0; wave = 1; newBest = false;
    creepRate = CREEP; bannerUntil = 0;
    st = COUNT; t0 = millis(); lastOled = 0;
  }

  void enter() {
    st = PAD; t0 = millis(); lastFrame = lastOled = lastTick = 0; holdP = -99; holdT0 = 0; padC = 21;
    best = bestScore("lava2", 0);
    sh = S_IDLE; er = E_IDLE; emberOn = false; heat = 0;
    introCard("LAVA", "keep off the red! hold still to start", PS_SOLO);
  }

  void planShift(uint32_t now) {
    Wave w = waveSpec(wave);
    float width = w.width, half = width / 2, curC = (gA + gB) / 2;
    leap = false;
    if (wave >= 4 && !lastLeap && random(0, 100) < (wave >= 9 ? LEAP_PCT_LATE : LEAP_PCT)) {
      float band = (float)random(2, 4);                  // 2 or 3 LEDs of lava to cross
      bool canR = gB + band + width <= NUM_LEDS - 1, canL = gA - band - width >= 0;
      int d = 0;
      if (canR && canL) d = random(0, 2) ? 1 : -1;
      else if (canR) d = 1;
      else if (canL) d = -1;
      if (d && sameDir >= 2 && d == lastDir && (d > 0 ? canL : canR)) d = -d;
      if (d > 0) { leap = true; dir = 1; nA = gB + band; nB = nA + width; }
      if (d < 0) { leap = true; dir = -1; nB = gA - band; nA = nB - width; }
    }
    if (!leap) {
      float c = curC, need = fmaxf(6.0f, width * 0.6f); bool found = false;
      for (int t = 0; t < 60 && !found; t++) {
        c = half + random(0, (int)((NUM_LEDS - 1 - width) * 10.0f) + 1) / 10.0f;
        float d = c - curC;
        if (fabsf(d) < need || fabsf(d) > 28.0f) continue;       // you always have to move; never too far
        if (fabsf(c - prevC[1]) < 3.0f) continue;                // not back onto the ground before this one
        if (sameDir >= 2 && (d > 0 ? 1 : -1) == lastDir && t < 40) continue;   // no third shift the same way
        found = true;
      }
      if (!found) {
        c = (curC < (NUM_LEDS - 1) / 2.0f) ? curC + need + 2.0f : curC - need - 2.0f;
        if (c < half) c = half;
        if (c > NUM_LEDS - 1 - half) c = NUM_LEDS - 1 - half;
      }
      dir = c > curC ? 1 : -1; nA = c - half; nB = c + half;
    }
    sameDir = (dir == lastDir) ? sameDir + 1 : 1; lastDir = dir; lastLeap = leap;
    prevC[1] = prevC[0]; prevC[0] = (nA + nB) / 2;
    sh = S_WARN; shT0 = now;
    tune::play(SFX_SHIFT, 3);
  }

  void planEruption(uint32_t now) {
    float gw = gB - gA;
    float size = (float)random(2, 4);
    if (gw < size + MIN_SAFE + 1.0f) size = 2.0f;
    if (gw < size + MIN_SAFE + 1.0f) { nextErupt = now + 3000; return; }    // the ground is too small for one
    float lo = gA + size / 2 + 1.0f, hi = gB - size / 2 - 1.0f, c;
    if (present && random(0, 2)) c = ballPos;                                  // half the time: right under the ball
    else c = lo + random(0, (int)((hi - lo) * 10.0f) + 1) / 10.0f;
    if (c < lo) c = lo;
    if (c > hi) c = hi;
    float left = (c - size / 2) - gA, right = gB - (c + size / 2);
    if (fmaxf(left, right) < MIN_SAFE) {                                     // keep 6 LEDs in one piece
      if (left >= right) c = gA + MIN_SAFE + size / 2; else c = gB - MIN_SAFE - size / 2;
    }
    eA = c - size / 2; eB = c + size / 2;
    er = E_WARN; erT0 = now;
  }

  void gameOver(uint32_t now) {
    score = (int)((now - playT0) / 1000) + EMBER_PTS * embers;
    newBest = score > best;
    if (newBest) { best = score; saveBestScore("lava2", best); }
    st = BURN; t0 = now; buzzOff();
    tune::play(SFX_BURN, 4);
  }

  void step(uint32_t now, float dt) {
    Wave w = waveSpec(wave);
    int wv = 1 + (int)((now - playT0) / WAVE_MS);
    if (wv != wave) { wave = wv; w = waveSpec(wave); bannerUntil = now + 1300; lastOled = 0; tune::play(SFX_WAVE, 4); }

    // ---- shifts ----
    if (sh == S_IDLE) {
      bool eruptBusy = (er != E_IDLE) && wave < 6;       // from wave 6 hazards may overlap
      if (now >= nextShift && !eruptBusy) planShift(now);
    } else if (sh == S_WARN) {
      if (now - shT0 >= (uint32_t)(w.warnS * 1000)) {
        sh = S_FLOW; er = E_IDLE; emberOn = false;
        if (leap) { fA = gA; fB = gB; }                  // the old ground, shrinking from its far side
        else { fA = fminf(gA, nA); fB = fmaxf(gB, nB); } // old + path + new, closing onto the new ground
      }
    } else {
      float d = w.flow * dt; bool done;
      if (leap) {
        if (dir > 0) fA += d; else fB -= d;
        done = fA >= fB;
      } else {
        if (fA < nA) fA = fminf(nA, fA + d);
        if (fB > nB) fB = fmaxf(nB, fB - d);
        done = fA >= nA && fB <= nB;
      }
      if (done) {
        gA = nA; gB = nB; sh = S_IDLE;
        nextShift = now + random(w.gapLo, w.gapHi + 1);
        creepRate = CREEP * (0.75f + random(0, 51) / 100.0f);
        nextErupt = now + random(1200, 2500);
      }
    }

    // ---- creep ----
    if (sh == S_IDLE && wave >= 2) {
      float floorW = fmaxf(MIN_SAFE, w.width - 3.0f);
      if (gB - gA > floorW) {
        if (gA > 0.01f) gA += creepRate * dt;            // an edge at the end of the strip has no lava to creep
        if (gB < NUM_LEDS - 1.01f) gB -= creepRate * dt;
      }
    }

    // ---- eruptions ----
    if (wave >= 3) {
      if (er == E_IDLE) {
        bool room = (wave >= 6) ? (sh != S_FLOW)
                                : (sh == S_IDLE && nextShift > now + (uint32_t)(w.warnS * 1000) + ERUPT_HOT_MS + 300);
        if (room && now >= nextErupt) planEruption(now);
      } else if (er == E_WARN) {
        if (now - erT0 >= (uint32_t)(w.warnS * 1000)) { er = E_HOT; erT0 = now; }
      } else if (now - erT0 >= ERUPT_HOT_MS) { er = E_IDLE; nextErupt = now + random(5000, 9001); }
    }

    // ---- embers ----
    if (emberOn) {
      if (present && fabsf(ballPos - emberP) <= 1.2f) { emberOn = false; embers++; tune::play(SFX_EMBER, 2); nextEmber = now + random(6000, 10001); }
      else if (now - emberT0 >= EMBER_LIFE_MS) { emberOn = false; nextEmber = now + random(6000, 10001); }
    } else if (sh == S_IDLE && now >= nextEmber && gB - gA >= 5.0f) {
      float p = -1;
      bool edge = wave >= 5 && random(0, 100) < 40;
      if (edge) {                                         // 1 LED inside the lava, where there is lava
        bool canL = gA >= 1.5f, canR = gB <= NUM_LEDS - 2.5f;
        if (canL && (!canR || random(0, 2))) p = gA - 1.0f;
        else if (canR) p = gB + 1.0f;
      }
      if (p < 0) {
        for (int t = 0; t < 12 && p < 0; t++) {
          float c = gA + 1.5f + random(0, (int)((gB - gA - 3.0f) * 10.0f) + 1) / 10.0f;
          if (present && fabsf(c - ballPos) < 4.0f) continue;
          if (er != E_IDLE && c >= eA - 1 && c <= eB + 1) continue;
          p = c;
        }
      }
      if (p >= 0) { emberOn = true; emberP = p; emberT0 = now; }
      else nextEmber = now + 1500;
    }

    // ---- heat ----
    bool hot = ballInLava() && now - playT0 >= 1000;      // the first second is free
    if (hot) heat += heatRate(wave) * dt;
    else     heat -= coolRate(wave) * dt;
    if (heat < 0) heat = 0;
    if (hot && present && !tune::busy() && now - lastSizzle >= 45) { lastSizzle = now; sizzle(); }
    if (er == E_WARN && !hot && !tune::busy() && now - lastSizzle >= 120) {
      lastSizzle = now;
      float k = (now - erT0) / (w.warnS * 1000.0f);
      beep((uint16_t)(300 + 900 * k), 40);
    }
    if (heat >= 100.0f) { heat = 100.0f; gameOver(now); }
  }

  uint32_t heatColor() {                                  // white -> yellow -> orange -> red
    float h = heat / 100.0f;
    uint8_t g = (uint8_t)(255 - 215 * h), b = (uint8_t)(h < 0.33f ? 255 * (1 - h * 3) : 0);
    return strip.Color(255, g, b);
  }

  void render(uint32_t now, float fade) {
    Wave w = waveSpec(wave);
    strip.clear();
    uint32_t tick90 = now / 90;
    for (int i = 0; i < NUM_LEDS; i++) {
      float p = (float)i;
      uint32_t c = 0;
      if (!safeAt(p)) {                                   // lava: each pixel boils on its own
        float f = 0.50f + 0.50f * flicker(i, tick90);
        float o = flicker(i + 77, now / 140);
        bool edge = safeAt(p - 1.0f) || safeAt(p + 1.0f);
        if (er == E_HOT && p >= eA && p <= eB) c = strip.Color(255, (uint8_t)(150 + 90 * f), (uint8_t)(40 * f));
        else if (edge) c = strip.Color(255, (uint8_t)(120 + 60 * f), 0);
        else c = strip.Color((uint8_t)(230 * f), (uint8_t)((18 + 60 * o) * f), 0);
        c = dimColor(c, fade);
      } else if (warnAt(i)) {
        if (er == E_WARN && p >= eA && p <= eB) {         // bubbling: faster and brighter as it nears
          float k = (now - erT0) / (w.warnS * 1000.0f);
          float f = flicker(i, now / (uint32_t)(70 - 40 * (k > 1 ? 1 : k)));
          c = strip.Color((uint8_t)(110 + 145 * k * f), (uint8_t)((50 + 80 * k) * f), 0);
        } else {                                          // ground that is about to be lost
          float f = 0.5f + 0.5f * flicker(i, now / 110);
          c = strip.Color((uint8_t)(110 * f), (uint8_t)(38 * f), 0);
        }
      }
      if (c) strip.setPixelColor(i, strip.gamma32(c));
    }
    if (sh == S_WARN && ((now / 120) & 1)) {              // the next ground: its two edges blink green
      uint32_t g = strip.gamma32(strip.Color(0, 255, 40));
      fillLeds((int)ceilf(nA), (int)ceilf(nA) + 1, g);
      fillLeds((int)floorf(nB) - 1, (int)floorf(nB), g);
    }
    if (emberOn) {
      float tw = 0.45f + 0.55f * flicker(3, now / 60);
      strip.setPixelColor((int)lroundf(emberP), strip.gamma32(strip.Color((uint8_t)(255 * tw), (uint8_t)(175 * tw), (uint8_t)(20 * tw))));
    }
    ballGlow(heatColor(), 2.0f);
    strip.show();
  }

  void drawPlay(uint32_t now) {
    char b[16];
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr);
    snprintf(b, sizeof b, "wave %d", wave); oled.drawStr(0, 9, b);
    snprintf(b, sizeof b, "best %d", best); oled.drawStr(128 - oled.getStrWidth(b), 9, b);
    int live = (int)((now - playT0) / 1000) + EMBER_PTS * embers;
    if (now < bannerUntil) { oled.setFont(u8g2_font_ncenB14_tr); snprintf(b, sizeof b, "WAVE %d", wave); drawCentered(b, 40); }
    else { oled.setFont(u8g2_font_logisoso24_tn); snprintf(b, sizeof b, "%d", live); drawCentered(b, 42); }
    oled.setFont(u8g2_font_5x7_tr);
    oled.drawStr(0, 62, "HEAT");
    oled.drawFrame(24, 54, 104, 9);
    int hw = (int)heat;
    if (hw > 100) hw = 100;
    if (hw > 0) oled.drawBox(26, 56, hw, 5);
    oled.sendBuffer();
  }

  void tick(uint32_t now) {
    float dt = lastTick ? (now - lastTick) / 1000.0f : 0.002f;
    if (dt > 0.05f) dt = 0.05f;                           // a slow OLED frame never makes lava jump
    lastTick = now;

    switch (st) {
    case PAD: {
      // the ground will be built round the ball: hold still for a second to begin
      if (present) {
        padC = fminf(fmaxf(ballPos, 3.0f), (float)NUM_LEDS - 4.0f);
        if (holdP < -50 || fabsf(ballPos - holdP) > 1.5f || now - t0 < INTRO_MS) { holdP = ballPos; holdT0 = now; }
        else if (now - holdT0 >= 1000) { startRound(padC); break; }
      } else holdP = -99;
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        float fill = (present && holdP > -50 && now - t0 >= INTRO_MS) ? fminf((now - holdT0) / 1000.0f, 1.0f) : 0;
        if (present) fillLeds((int)lroundf(padC) - 3, (int)lroundf(padC) + 3, strip.gamma32(strip.Color(0, (uint8_t)(90 + 165 * fill), 25)));
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      break; }

    case COUNT: {
      uint32_t el = now - t0;
      int k = 3 - (int)(el / 800);
      if (now - lastOled >= 800 || !lastOled) {
        lastOled = now;
        oled.clearBuffer();
        if (k > 0) { char s[12]; snprintf(s, sizeof s, "%d", k); oled.setFont(u8g2_font_logisoso24_tn); drawCentered(s, 44); }
        else { oled.setFont(u8g2_font_ncenB14_tr); drawCentered("GO!", 40); }
        oled.sendBuffer();
        if (k <= 0) cue(CUE_GO, 1046, 300); else cue(CUE_TICK, 523, 120);
      }
      if (now - lastFrame >= 12) { lastFrame = now; render(now, fminf(el / 2400.0f, 1.0f)); }
      if (el >= 2800) {
        st = PLAY; playT0 = now; lastOled = 0; lastSizzle = 0;
        Wave w = waveSpec(1);
        nextShift = now + random(w.gapLo, w.gapHi + 1) - 2500;       // the first shift comes a little sooner
        nextErupt = now + 4000; nextEmber = now + random(3000, 6001);
      }
      break; }

    case PLAY:
      step(now, dt);
      if (st != PLAY) break;
      if (now - lastFrame >= 12) { lastFrame = now; render(now, 1.0f); }
      if (now - lastOled >= 250) { lastOled = now; drawPlay(now); }
      break;

    case BURN: {                                           // the lava takes the whole strip, then fades
      uint32_t el = now - t0;
      if (now - lastFrame >= 12) {
        lastFrame = now;
        float k = el < 700 ? 1.0f : fmaxf(0.0f, 1.0f - (el - 700) / 600.0f);
        strip.clear();
        for (int i = 0; i < NUM_LEDS; i++) {
          float f = 0.5f + 0.5f * flicker(i, now / 70);
          strip.setPixelColor(i, strip.gamma32(strip.Color((uint8_t)(255 * f * k), (uint8_t)(70 * f * k), 0)));
        }
        strip.show();
      }
      if (el >= 1300) {
        st = OVER; t0 = now; againPlace();
        char b[26];
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        drawCentered(newBest ? "NEW BEST!" : "BURNED UP", 9);
        oled.setFont(u8g2_font_logisoso24_tn);
        snprintf(b, sizeof b, "%d", score); drawCentered(b, 38);
        oled.setFont(u8g2_font_6x10_tr);
        snprintf(b, sizeof b, "wave %d   best %d", wave, best); drawCentered(b, 51);
        oled.setFont(u8g2_font_5x7_tr);
        drawCentered("again: roll onto GREEN", 62);
        oled.sendBuffer();
      }
      break; }

    case OVER:
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        bool again = againTick(now, 1500);
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
        if (again) { startRound(againPad.c); break; }
      }
      if (now - t0 >= 60000) goScreen(SCR_GAMES);
      break;
    }
  }
}
