#pragma once

// ============================================================================
// SENSING
// ============================================================================
uint16_t rawCounts = 0;                // position in 0..4095 "virtual counts" (calibration units)
bool  present = false;
float ballPos = -1.0f;                 // position in LEDs, lightly smoothed - games
float menuPos   = 21.0f;                 // position in LEDs, smoothed more - menus

// ---- the TiltRail board's buffered ratiometric front end (v7.5.0) -------------
// Rail A runs from 3V3_SENSE through R8 (top) to R9 (bottom); the ball joins rail B (the
// wiper) to rail A. MCP6002 followers buffer the wiper (IO1) and the top of rail A (IO2),
// so position ~ wiper / top: supply droop, the ADC's reference and its gain all cancel.
// R9 holds the bottom of travel near 0.28 V, well clear of "ball off" (~0 V through R11's
// 1M bleed) - so the wiper's level, not its steadiness, decides "present".
//
// ---- v7.5.1: why sampling moved to its own task -------------------------------
// LumenChase v6 sampled the rail in a tight 2 kHz loop and its detection was solid.
// The OS kept that code but added an OLED whose every redraw blocks the loop ~25 ms,
// and it judged "present" by whether the last few milliseconds of readings agreed. The
// August roll tests measured 2-5 contact gaps per roll, 1-4.5 ms each, on clean track.
// With nothing loading the pickup those gaps were harmless; R11's bleed now pulls the
// reading toward 0 in each one. So: sample steadily on core 0, and judge 16 ms windows.

// ---- SENSE CORE (host-tested: the same code runs in a simulator) ----
const uint16_t RAIL_TOP_MIN_MV = 2000;    // top below this: the sensor is off or still waking - ignore
const uint16_t TOUCH_MV = 140;     // wiper above this: touching (R9 end ~280 mV, ball off ~0)
uint16_t touchMv = TOUCH_MV;     // v8.0.0: the threshold in use (RAILS lowers it for a rail with a weak low end)
const uint32_t ARRIVE_MS  = 40;      // contact this long before the ball counts as placed
const uint32_t LEAVE_MS   = 250;     // no contact this long before it counts as lifted
const uint32_t GAP_FLAG_MS = 6;      // contact gaps this long are worth reporting (Rail Check)
const int      SENSE_WIN  = 16;      // samples per judgment = 16 ms at 1 kHz
#if HANDHELD
const float MM_PER_LED = 1000.0f / 144.0f;          // G2 and E2: the ball's travel matches the strip, 6.94 mm per LED
#else
const float MM_PER_LED = 268.0f / (NUM_LEDS - 1);   // ~6.38 mm of rail per LED
#endif
uint16_t railTopMv = 0, wiperMv = 0;         // the latest window: top, and the wiper while touching, mV
uint16_t wiperMinMv = 0, wiperMaxMv = 0;       // the latest window's lowest and highest wiper sample, mV
bool sensorOn = false;
bool touching = false;                // the latest window shows the ball touching both rails
float rawPos = -1.0f;                  // position from the latest window, LEDs, unsmoothed
uint32_t gapSamples = 0;             // samples lost to contact gaps while the ball was present
uint32_t gapEvents = 0;              // contact gaps of GAP_FLAG_MS or longer
// v8.1.0: contact quality. A sample is "sagged" when it touches but reads well under its
// window's level: the contact's resistance, against R11's bleed, pulled it down.
const float    SAG_FRAC   = 0.06f;   // sagged = more than 6 % under the window's level...
const uint16_t SAG_MIN_MV = 30;      // ...and more than 30 mV (a fast ball moves the level 25 mV in a window)
const float    MOVING_LPS = 2.0f;    // LEDs per second (14 mm/s): faster than this counts as rolling
float ballSpeed = 0;                     // the ball's speed, LEDs per second, + toward the tail: the slope of ballP, smoothed over 50 ms
uint16_t wiperMedianMv = 0;                  // the latest window: the median of its touching samples, mV
uint32_t sagSamples = 0;             // touching samples that sagged, while the ball was present
uint32_t gapLongest = 0;             // the longest contact gap since something last zeroed this, ms
uint32_t rollSamples = 0;            // samples taken while the ball was present and rolling
uint32_t rollBad = 0;                // of those: lost to a gap, or sagged
float    sagSum = 0; uint32_t sagWindows = 0;   // 1 - median / level, summed over rolling windows
// the contact score: the share of rolling samples that were neither a gap nor sagged
float contactScore(uint32_t samples, uint32_t bad) { return samples ? 100.0f * (1.0f - (float)bad / (float)samples) : 100.0f; }
// console L (v8.1.0): a few seconds of raw samples, copied out of the ring as they arrive
uint16_t *capT = nullptr, *capW = nullptr;
uint32_t capN = 0, capLen = 0;

// the sampler task (core 0) writes here; updateSense() (core 1) reads
const int SAMPLES_KEPT = 128;           // the last 128 ms
volatile uint16_t topSamples[SAMPLES_KEPT], wiperSamples[SAMPLES_KEPT];
volatile uint32_t samplesTaken = 0;         // samples written so far

// v8.0.0: the calibration in use - the counts read with the ball resting against the left
// end stop (calA) and the right one (calB). RAILS sets them: from the fitted rail module's
// saved calibration, or from an estimate when there is none.
float leftEnd = 3950.0f, rightEnd = 450.0f;
float countsToLeds(float c) {
  float den = rightEnd - leftEnd;
  if (fabsf(den) < 1.0f) den = -4095.0f;               // a broken calibration: use the default span
  return (c - leftEnd) * ((NUM_LEDS - 1) + 2.0f * END_STOP_LEDS) / den - END_STOP_LEDS;
}

uint16_t medianOf(uint16_t* a, int n) {               // sorts a[] in place
  for (int i = 1; i < n; i++) {
    uint16_t v = a[i]; int j = i - 1;
    while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; }
    a[j + 1] = v;
  }
  return n > 0 ? a[n / 2] : 0;
}
// v8.1.0: the level of a window of touching samples, a[] sorted by medianOf(). Contact
// resistance and contact gaps only ever pull a sample DOWN (R11 bleeds the pickup toward
// 0 V), so the truest samples are the high ones. Take the third highest of 16 (one in
// eight is skipped, so a single noise spike can't set the level).
uint16_t levelOf(const uint16_t* a, int n) {
  if (n <= 0) return 0;
  int skip = n >= 8 ? n / 8 : (n >= 3 ? 1 : 0);
  return a[n - 1 - skip];
}

// "1-euro" filter (Casiez et al., CHI 2012): a low-pass whose cutoff rises with speed -
// heavy smoothing when the ball is nearly still, little lag when it moves.
struct OneEuro {
  float minCut, beta, dCut;          // Hz, Hz per (LED/s), Hz
  float x = 0, dx = 0; bool on = false;
  OneEuro(float m, float b, float d) : minCut(m), beta(b), dCut(d) {}
  static float alpha(float cut, float dt) { float r = 6.2831853f * cut * dt; return r / (r + 1.0f); }
  void reset(float v) { x = v; dx = 0; on = true; }
  float step(float v, float dt) {
    if (!on) { reset(v); return x; }
    dx += alpha(dCut, dt) * ((v - x) / dt - dx);
    x  += alpha(minCut + beta * fabsf(dx), dt) * (v - x);
    return x;
  }
};
OneEuro gameF(3.0f, 0.15f, 2.0f);    // ballP: games - quick
OneEuro menuF(1.0f, 0.05f, 1.0f);    // uiP: menus - steady

// Digest the samples taken since the last call; true when there were new ones.
bool updateBall() {
  static uint32_t seen = 0, acqT0 = 0, lastContactMs = 0, lastStepUs = 0, gapRun = 0;
  static uint16_t lastWtouch = 0;
  uint32_t n = samplesTaken;
  __sync_synchronize();                               // the count before the data it covers
  if (n == seen) return false;

  // contact gaps among the new samples: under half the touching level (or PRESENT_MV)
  uint32_t first = (n - seen > (uint32_t)SAMPLES_KEPT) ? n - SAMPLES_KEPT : seen;
  bool rolling = present && fabsf(ballSpeed) > MOVING_LPS;
  if (present) {
    uint16_t gapMv = lastWtouch / 2 > touchMv ? lastWtouch / 2 : touchMv;
    uint16_t sagTol = (uint16_t)(lastWtouch * SAG_FRAC) > SAG_MIN_MV ? (uint16_t)(lastWtouch * SAG_FRAC) : SAG_MIN_MV;
    uint16_t sagMv = lastWtouch > sagTol ? lastWtouch - sagTol : 0;
    for (uint32_t i = first; i < n; i++) {
      uint16_t v = wiperSamples[i % SAMPLES_KEPT];
      bool bad = false;
      if (v < gapMv) { gapSamples++; gapRun++; if (gapRun > gapLongest) gapLongest = gapRun; bad = true; }
      else {
        if (gapRun >= GAP_FLAG_MS) gapEvents++;
        gapRun = 0;
        if (v < sagMv) { sagSamples++; bad = true; }
      }
      if (rolling) { rollSamples++; if (bad) rollBad++; }
    }
  } else gapRun = 0;
  if (capT && capN < capLen)                           // console L: keep the raw samples
    for (uint32_t i = first; i < n && capN < capLen; i++) { capT[capN] = topSamples[i % SAMPLES_KEPT]; capW[capN] = wiperSamples[i % SAMPLES_KEPT]; capN++; }
  seen = n;

  // judge the latest window
  int m = n < (uint32_t)SENSE_WIN ? (int)n : SENSE_WIN;
  uint16_t t[SENSE_WIN], w[SENSE_WIN], wt[SENSE_WIN];
  uint16_t wmin = 65535, wmax = 0;
  for (int i = 0; i < m; i++) {
    uint32_t j = (n - 1 - i) % SAMPLES_KEPT;
    t[i] = topSamples[j]; w[i] = wiperSamples[j];
    if (w[i] > wmax) wmax = w[i];
    if (w[i] < wmin) wmin = w[i];
  }
  wiperMinMv = wmin; wiperMaxMv = wmax;
  uint16_t thr = wmax / 2 > touchMv ? wmax / 2 : touchMv;
  int mt = 0;
  for (int i = 0; i < m; i++) if (w[i] >= thr) wt[mt++] = w[i];
  railTopMv = medianOf(t, m);
  sensorOn = railTopMv >= RAIL_TOP_MIN_MV;
  bool c = sensorOn && mt >= 3 && mt * 4 >= m;         // touching in at least a quarter of it
  if (c) {                                            // v8.1.0: the window's level is a high sample, not the median
    wiperMedianMv = medianOf(wt, mt);
    wiperMv = levelOf(wt, mt);
    if (rolling && wiperMv > 0) { sagSum += 1.0f - (float)wiperMedianMv / (float)wiperMv; sagWindows++; }
  } else wiperMv = wiperMedianMv = medianOf(w, m);
  if (c) {
    lastWtouch = wiperMv;
    float counts = (float)wiperMv / (float)railTopMv * 4095.0f;
    if (counts > 4095.0f) counts = 4095.0f;
    rawCounts = (uint16_t)(counts + 0.5f);
    rawPos = countsToLeds(counts);
  }
  touching = c;

  // presence with hysteresis: a gap never reads as "the ball was lifted"
  uint32_t now = millis(), us = micros();
  if (c) {
    lastContactMs = now;
    if (!present) {
      if (!acqT0) acqT0 = now;
      if (now - acqT0 >= ARRIVE_MS) {
        present = true; acqT0 = 0;
        gameF.reset(rawPos); menuF.reset(rawPos); ballPos = menuPos = rawPos; lastStepUs = us; ballSpeed = 0;
      }
    }
  } else {
    acqT0 = 0;
    if (present && now - lastContactMs >= LEAVE_MS) present = false;
  }
  // smooth only real readings; through a gap the last position holds
  if (present && c) {
    float dt = (us - lastStepUs) / 1e6f;
    if (dt < 0.0005f) dt = 0.0005f;
    if (dt > 0.1f) dt = 0.1f;
    lastStepUs = us;
    float was = ballPos;
    ballPos = gameF.step(rawPos, dt);
    menuPos   = menuF.step(rawPos, dt);
    ballSpeed += (dt / (dt + 0.05f)) * ((ballPos - was) / dt - ballSpeed);       // v8.1.0
  }
  return true;
}
// ---- END SENSE CORE ----

static_assert(configTICK_RATE_HZ == 1000, "the rail sampler assumes a 1 ms FreeRTOS tick");
// one sample (v8.0.0: split out of the task so the host simulator can call it too)
void takeSample() {
  static uint32_t k = 0;
  uint16_t tt = analogReadMilliVolts(PIN_RAIL_TOP);
  uint16_t ww = analogReadMilliVolts(PIN_WIPER);
  uint32_t n = samplesTaken;
  topSamples[n % SAMPLES_KEPT] = tt;
  wiperSamples[n % SAMPLES_KEPT] = ww;
  __sync_synchronize();                               // the data before the count, for core 1
  samplesTaken = n + 1;
  if (++k % 50 == 0) batteryPinMv = analogReadMilliVolts(PIN_BATTERY);     // the battery, every 50 ms
}
void samplerTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    takeSample();
    xTaskDelayUntil(&last, 1);                        // 1 kHz
  }
}
// Every ADC read in the firmware happens in this one task, so no two can collide.
void startSampler() {
  xTaskCreatePinnedToCore(samplerTask, "rail", 4096, nullptr, 3, nullptr, 0);
}

void ballGlow(uint32_t color, float halfw) { if (present) glowAt(ballPos, color, halfw); }

// stable-hold helper: true once the ball has stayed within tol of target for `need` ms
bool ballStableNear(float target, float tol, uint32_t need, uint32_t now, uint32_t& t0) {
  if (present && fabsf(ballPos - target) <= tol) {
    if (!t0) t0 = now;
    return (now - t0) >= need;
  }
  t0 = 0; return false;
}
