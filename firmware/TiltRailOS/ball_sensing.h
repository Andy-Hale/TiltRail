// Where is the ball?
//
// The powered rail is a long resistor with about 3 V across it. The ball connects the other
// rail, the "wiper", to the place it touches, so the wiper's voltage tells how far along the
// ball is. The voltage at the top of the powered rail is measured too, and the position comes
// from the ratio of the two: when the supply sags, both change alike.
//
// A task on the ESP32's other core takes a sample every millisecond, whatever the main loop
// is doing. updateBall() looks at the last 16 of them together, because a rolling ball hops:
// it loses contact 2 to 5 times in every roll, for 1 to 4.5 ms.
#pragma once
#include "leds.h"
#include "power.h"

// What the rest of the code reads:
bool present = false;         // is the ball on the rails?
float ballPos = -1.0f;        // its place, 0 = the first LED, 42 = the last one. Quick, for games
float menuPos = CENTER_LED;   // the same, smoothed more. Steady, for menus
float ballSpeed = 0;          // in LEDs per second, + to the right

const float MM_PER_LED = HANDHELD ? 1000.0f / 144 : 268.0f / LAST_LED;   // (144 LEDs on a meter)
const float END_STOP_LEDS = HANDHELD ? 0.10f : 0.0f;   // at an end stop the ball rests this far past the last LED

// ---- sampling ----
const uint32_t SAMPLES_KEPT = 128;
volatile uint16_t topSamples[SAMPLES_KEPT], wiperSamples[SAMPLES_KEPT];   // in mV
volatile uint32_t samplesTaken = 0;

// The only place where anything is measured: two measurements at the same time would collide.
void takeSample() {
  uint16_t top = analogReadMilliVolts(PIN_RAIL_TOP);
  uint16_t wiper = analogReadMilliVolts(PIN_WIPER);
  uint32_t n = samplesTaken;
  topSamples[n % SAMPLES_KEPT] = top;
  wiperSamples[n % SAMPLES_KEPT] = wiper;
  __sync_synchronize();                       // the other core must see the samples before the new count
  samplesTaken = n + 1;
  if (samplesTaken % 50 == 0) batteryPinMv = analogReadMilliVolts(PIN_BATTERY);
  samplerBeatMs = millis();
}
void samplerTask(void*) {
  static_assert(configTICK_RATE_HZ == 1000, "the sampler counts on 1 ms ticks");
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    takeSample();
    xTaskDelayUntil(&last, 1);
  }
}
void startSampler() { xTaskCreatePinnedToCore(samplerTask, "rail", 4096, nullptr, 3, nullptr, 0); }

// ---- from a voltage to a place ----
// A "reading" is wiper / top, as a number from 0 to 4095. The calibration holds the readings with
// the ball resting at the two end stops. rail_calibration.h keeps it.
const uint16_t TOUCH_MV = 140;                // without the ball the wiper is near 0, at the far end 280
struct Calibration {
  float leftEnd = 3950.0f, rightEnd = 450.0f;
  uint16_t touchMv = TOUCH_MV;                // a wiper voltage above this means the ball touches
} calibration;
uint16_t reading = 0;

float readingToLeds(float r) {
  float span = calibration.rightEnd - calibration.leftEnd;
  if (fabsf(span) < 1.0f) span = -4095.0f;    // not a usable calibration
  return (r - calibration.leftEnd) * (LAST_LED + 2 * END_STOP_LEDS) / span - END_STOP_LEDS;
}

// ---- the last 16 samples ----
const int WINDOW = 16;
const uint16_t TOP_ON_MV = 2000;              // a lower top voltage: the rails have no power

uint16_t railTopMv = 0, wiperMv = 0;
uint16_t wiperMinMv = 0, wiperMaxMv = 0, wiperMedianMv = 0;
uint16_t lastTouchMv = 0;                     // the wiper when the ball last touched
bool sensorOn = false;
bool touching = false;                        // does the ball touch in this window?
float rawPos = -1.0f;                         // the place this window gives, not smoothed

void sortSamples(uint16_t* a, int n) {
  for (int i = 1; i < n; i++) {
    for (int j = i; j > 0 && a[j - 1] > a[j]; j--) std::swap(a[j - 1], a[j]);
  }
}

void readWindow(uint32_t taken) {
  uint16_t top[WINDOW], wiper[WINDOW], touch[WINDOW];
  int n = min(taken, (uint32_t)WINDOW), touches = 0;
  for (int i = 0; i < n; i++) {
    top[i] = topSamples[(taken - 1 - i) % SAMPLES_KEPT];
    wiper[i] = wiperSamples[(taken - 1 - i) % SAMPLES_KEPT];
  }
  sortSamples(top, n);
  sortSamples(wiper, n);
  railTopMv = top[n / 2];
  wiperMinMv = wiper[0];
  wiperMaxMv = wiper[n - 1];
  sensorOn = railTopMv >= TOP_ON_MV;

  // The samples taken while the ball touched are the high ones. A quarter of 16 is enough.
  uint16_t limit = max((uint16_t)(wiperMaxMv / 2), calibration.touchMv);
  for (int i = 0; i < n; i++) if (wiper[i] >= limit) touch[touches++] = wiper[i];
  touching = sensorOn && touches >= 3 && touches * 4 >= n;
  if (!touching) {
    wiperMv = wiperMedianMv = wiper[n / 2];
    return;
  }
  // A poor contact can only pull a sample down, never up. So the true voltage is among the
  // highest samples: take the third highest of 16, in case one or two are noise.
  wiperMedianMv = touch[touches / 2];
  wiperMv = touch[touches - 1 - (touches >= 8 ? touches / 8 : 1)];
  lastTouchMv = wiperMv;
  float r = min((float)wiperMv / railTopMv * 4095.0f, 4095.0f);
  reading = (uint16_t)(r + 0.5f);
  rawPos = readingToLeds(r);
}

// ---- how good is the contact? ----
// Dirt on the rails makes gaps in the contact, and lets samples sag below their neighbors. These
// counts only go up. Take them before and after a roll: the difference tells how clean the rails are.
const uint32_t LONG_GAP_MS = 6;               // shorter ones are normal
const float ROLLING_SPEED = 2.0f;             // LEDs per second: slower counts as lying still
struct {
  uint32_t rolling = 0, bad = 0;              // samples while the ball rolled, and the faulty ones of them
  uint32_t gaps = 0, sags = 0;                // all faulty samples, by kind
  uint32_t longGaps = 0, longestGap = 0;      // gaps of LONG_GAP_MS or more; the longest one in ms
  uint32_t sagWindows = 0;                    // for the average depth of the sags:
  float sagSum = 0;                           // sagSum / sagWindows
} contact;

const float CONTACT_GOOD = 97.0f, CONTACT_FAIR = 90.0f;   // a clean G2 scores 99 and more
float contactScore(uint32_t samples, uint32_t bad) {      // the share of good samples, 0 to 100
  return samples ? 100.0f * (1.0f - (float)bad / samples) : 100.0f;
}

void judgeContact(uint32_t first, uint32_t end, bool rolling) {
  static uint32_t gap = 0;                    // how long the gap has lasted that is going on now
  if (!present) { gap = 0; return; }
  uint16_t gapBelow = max((uint16_t)(lastTouchMv / 2), calibration.touchMv);
  uint16_t sag = max((uint16_t)(lastTouchMv * 0.06f), (uint16_t)30);   // (a fast ball moves 25 mV in one window)
  uint16_t sagBelow = lastTouchMv > sag ? lastTouchMv - sag : 0;
  for (uint32_t i = first; i < end; i++) {
    uint16_t mv = wiperSamples[i % SAMPLES_KEPT];
    bool bad = mv < sagBelow || mv < gapBelow;
    if (mv < gapBelow) {
      contact.gaps++;
      gap++;
      contact.longestGap = max(contact.longestGap, gap);
    } else {
      if (gap >= LONG_GAP_MS) contact.longGaps++;
      gap = 0;
      if (bad) contact.sags++;
    }
    if (rolling) {
      contact.rolling++;
      if (bad) contact.bad++;
    }
  }
}

// The serial console's L command keeps raw samples here.
struct {
  uint16_t *top = nullptr, *wiper = nullptr;
  uint32_t count = 0, size = 0;
} recording;

void recordSamples(uint32_t first, uint32_t end) {
  for (uint32_t i = first; i < end && recording.count < recording.size; i++) {
    recording.top[recording.count] = topSamples[i % SAMPLES_KEPT];
    recording.wiper[recording.count++] = wiperSamples[i % SAMPLES_KEPT];
  }
}

// ---- smoothing ----
// The "1-euro filter" (Casiez, Roussel, Vogel 2012): it smooths a lot while the ball is nearly
// still and little while it moves, so the position neither trembles nor lags.
struct PositionFilter {
  float stillHz;                              // the cutoff frequency for a ball at rest: lower is steadier
  float perSpeed;                             // what each LED per second adds to it: higher is quicker
  float speedHz;                              // the cutoff for the speed itself
  float pos = 0, speed = 0;

  static float share(float cutoffHz, float seconds) {
    float r = 6.2831853f * cutoffHz * seconds;
    return r / (r + 1.0f);
  }
  void start(float at) { pos = at; speed = 0; }
  float step(float measured, float seconds) {
    speed += share(speedHz, seconds) * ((measured - pos) / seconds - speed);
    pos += share(stillHz + perSpeed * fabsf(speed), seconds) * (measured - pos);
    return pos;
  }
};
PositionFilter gameFilter = {3.0f, 0.15f, 2.0f}, menuFilter = {1.0f, 0.05f, 1.0f};

// ---- is it there, and where? ----
const uint32_t ARRIVE_MS = 40;                // the ball has to touch this long to count as placed
const uint32_t LEAVE_MS = 250;                // and lose contact this long to count as lifted

// loop() calls this on every pass. Returns true if there were new samples.
bool updateBall() {
  static uint32_t seen = 0, touchingSince = 0, lastTouch = 0, lastStepUs = 0;
  uint32_t taken = samplesTaken;
  __sync_synchronize();                       // (see takeSample)
  if (taken == seen) return false;

  uint32_t first = taken - seen > SAMPLES_KEPT ? taken - SAMPLES_KEPT : seen;
  bool rolling = present && fabsf(ballSpeed) > ROLLING_SPEED;
  judgeContact(first, taken, rolling);
  recordSamples(first, taken);
  seen = taken;

  readWindow(taken);
  uint32_t now = millis(), us = micros();
  if (!touching) {
    touchingSince = 0;
    if (present && now - lastTouch >= LEAVE_MS) present = false;
    return true;                              // in a gap the last position stands
  }
  lastTouch = now;
  if (rolling) {
    contact.sagSum += 1.0f - (float)wiperMedianMv / wiperMv;
    contact.sagWindows++;
  }
  if (!present) {
    if (!touchingSince) touchingSince = now;
    if (now - touchingSince < ARRIVE_MS) return true;
    touchingSince = 0;
    present = true;
    gameFilter.start(rawPos);
    menuFilter.start(rawPos);
    ballPos = menuPos = rawPos;
    ballSpeed = 0;
    lastStepUs = us;
  }
  float seconds = constrain((us - lastStepUs) / 1e6f, 0.0005f, 0.1f);
  lastStepUs = us;
  float before = ballPos;
  ballPos = gameFilter.step(rawPos, seconds);
  menuPos = menuFilter.step(rawPos, seconds);
  ballSpeed += seconds / (seconds + 0.05f) * ((ballPos - before) / seconds - ballSpeed);
  return true;
}

// ---- helpers for games and tools ----
// Is the ball being held at one place? Ask on every tick:
//   static Hold hold;
//   if (hold.at(CENTER_LED, 3, 1000, now)) ...   // true once it has been within 3 LEDs for 1 s
struct Hold {
  uint32_t since = 0, needed = 1;             // since 0: it isn't there
  bool at(float place, float tolerance, uint32_t ms, uint32_t now) {
    needed = ms;
    if (!present || fabsf(ballPos - place) > tolerance) since = 0;
    else if (!since) since = now;
    return since && now - since >= ms;
  }
  float progress(uint32_t now) const {        // 0 to 1, for a bar that fills
    return since ? min((float)(now - since) / needed, 1.0f) : 0;
  }
  void reset() { since = 0; }
};

// The ball's own light.
void ballGlow(uint32_t color, float reach) {
  if (present) glowAt(ballPos, color, reach);
}
