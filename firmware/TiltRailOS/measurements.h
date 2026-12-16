// Measurements for the serial console: how good are the rails, and what disturbs the position?
// console.h starts and stops them.
#pragma once
#include "ball_sensing.h"
#include "power.h"

// Collects numbers, for their average and how far they spread around it.
struct Numbers {
  uint32_t count = 0;
  double sum = 0, squares = 0;
  float lowest = 1e9f, highest = -1e9f;
  void add(float value) {
    count++;
    sum += value;
    squares += (double)value * value;
    lowest = min(lowest, value);
    highest = max(highest, value);
  }
  double average() const { return count ? sum / count : 0; }
  double spread() const {                     // the standard deviation
    double variance = count ? squares / count - average() * average() : 0;
    return variance > 0 ? sqrt(variance) : 0;
  }
};

// ---- d: a line of statistics every second ----
namespace statistics {
  bool on = false;
  Numbers raw, smooth;                        // the position, before and after smoothing
  uint32_t firstSample;
  decltype(contact) before;

  void restart() {
    raw = smooth = Numbers();
    firstSample = samplesTaken;
    before = contact;
  }
  void add() {
    if (!present) return;
    raw.add(rawPos);
    smooth.add(ballPos);
  }

  void print() {
    if (raw.count < 10) {
      Serial.printf("stats: ball absent  (top %u mV, wiper %u mV)\n", railTopMv, wiperMv);
      return;
    }
    uint32_t samples = samplesTaken - firstSample, rolling = contact.rolling - before.rolling;
    float touched = samples ? 100.0f * (1.0f - (float)(contact.gaps - before.gaps) / samples) : 0;
    char score[12] = "   -- ";                // (there is no score while the ball lies still)
    if (rolling >= 100) snprintf(score, sizeof score, "%5.1f%%", contactScore(rolling, contact.bad - before.bad));
    Serial.printf("top %4u mV, wiper %4u mV | position %6.2f | raw noise %5.3f LED (%4.2f mm), range %5.2f LED | "
                  "smoothed noise %5.3f LED | contact %5.1f%% | score %s | LEDs %.2f A | dropped frames %lu%s\n",
                  railTopMv, wiperMv, raw.average(), raw.spread(), raw.spread() * MM_PER_LED,
                  raw.highest - raw.lowest, smooth.spread(), touched, score, battery::ledAmps,
                  (unsigned long)strip.droppedFrames, sensorOn ? "" : "  << top under 2,000 mV: sensor off?");
  }
}

// ---- q: a line for each roll of the ball ----
// How good was the contact? And how far did the position still move after the ball had stopped?
// (A ball at rest settles into the rails. That distance is how far off the light was before.)
namespace rollTest {
  enum Phase : uint8_t { OFF, WAITING, ROLLING, SETTLING };
  Phase phase = OFF;
  int rolls;

  // Where the ball was over the last 0.6 seconds. A roll starts and ends by how far the ball really
  // got in that time, so a position that only trembles is not a roll.
  const int PLACES = 12;
  const uint32_t PLACE_MS = 50;
  float places[PLACES];
  int placeCount;
  uint32_t lastPlace;

  void notePlace(uint32_t now) {
    if (!present) placeCount = 0;
    else if (every(PLACE_MS, lastPlace, now)) {
      if (placeCount == PLACES) memmove(places, places + 1, sizeof places - sizeof places[0]);
      else placeCount++;
      places[placeCount - 1] = ballPos;
    }
  }
  float averageSpeed() {                      // in LEDs per second
    if (!present || placeCount < 6) return 0;
    return fabsf(ballPos - places[0]) / (PLACE_MS / 1000.0f * (placeCount - 1));
  }

  // The noise in the position. For a steady roll a - 2b + c of three positions in a row is 0, and
  // noise makes it sqrt(6) times as big as the noise is.
  Numbers noise;
  float earlier[2];                           // the positions before this one
  int earlierCount;
  uint32_t lastNoise;

  void addNoise(uint32_t now) {
    if (!present || !touching || !every(16, lastNoise, now)) return;
    if (earlierCount == 2) noise.add(rawPos - 2 * earlier[1] + earlier[0]);
    else earlierCount++;
    earlier[0] = earlier[1];
    earlier[1] = rawPos;
  }
  float noiseLeds() { return noise.count ? sqrtf(noise.squares / noise.count / 6) : 0; }

  uint32_t fastSince, slowSince;              // 0: it isn't
  uint32_t rollStart, rollEnd;
  float startPos, endPos;
  decltype(contact) before;

  void start() {
    phase = WAITING;
    rolls = placeCount = 0;
    fastSince = 0;
  }

  void tickWaiting(uint32_t now) {
    if (averageSpeed() <= 4) fastSince = 0;
    else if (!fastSince) fastSince = now;
    if (!fastSince || now - fastSince < 150) return;
    phase = ROLLING;
    rollStart = fastSince - PLACE_MS * (placeCount - 1);      // it started where the ball was 0.6 s ago
    startPos = places[0];
    fastSince = slowSince = 0;
    before = contact;
    contact.longestGap = 0;
    noise = Numbers();
    earlierCount = 0;
    lastNoise = now;
  }

  void printRoll() {
    uint32_t ms = rollEnd - rollStart, sagWindows = contact.sagWindows - before.sagWindows;
    float distance = fabsf(endPos - startPos);
    if (ms < 400 || distance < 3) return;     // a twitch
    Serial.printf("ROLL %d: %.1f s, LED %.1f -> %.1f, %.0f LED/s | contact score %.1f %% | gaps of 6 ms+ %lu (longest %lu ms) | "
                  "sag %.1f %% | noise %.2f LED (%.1f mm)\n",
                  ++rolls, ms / 1000.0f, startPos, endPos, distance * 1000 / ms,
                  contactScore(contact.rolling - before.rolling, contact.bad - before.bad),
                  (unsigned long)(contact.longGaps - before.longGaps), (unsigned long)contact.longestGap,
                  sagWindows ? 100 * (contact.sagSum - before.sagSum) / sagWindows : 0.0f,
                  noiseLeds(), noiseLeds() * MM_PER_LED);
    if (present) phase = SETTLING;
  }

  void tickRolling(uint32_t now) {
    addNoise(now);
    if (present && averageSpeed() >= ROLLING_SPEED) slowSince = 0;
    else if (!slowSince) slowSince = now;
    if (!slowSince || (present && now - slowSince < 300)) return;
    phase = WAITING;
    rollEnd = slowSince;
    slowSince = now;
    endPos = ballPos;
    printRoll();
  }

  void tickSettling(uint32_t now) {
    if (!present || fabsf(ballPos - endPos) > 8) {             // lifted, or rolling again
      phase = WAITING;
    } else if (now - slowSince >= 2500) {
      phase = WAITING;
      float moved = endPos - ballPos;
      Serial.printf("     roll %d at rest for 2.5 s: the reading moved %+.2f LED (%+.1f mm; + is toward LED 0), now at LED %.1f\n",
                    rolls, moved, moved * MM_PER_LED, ballPos);
    }
  }

  void tick(uint32_t now) {
    if (phase == OFF) return;
    notePlace(now);
    switch (phase) {
      case WAITING:  tickWaiting(now); break;
      case ROLLING:  tickRolling(now); break;
      case SETTLING: tickSettling(now); break;
      case OFF:      break;
    }
  }
}

// ---- L: 6 seconds of raw samples, as a table (CSV) with the numbers to work out the position ----
namespace rawRecording {
  const uint32_t SAMPLES = 6000;

  void start() {
    if (recording.size) {
      Serial.println("\n>> a capture is already running");
      return;
    }
    recording.top = (uint16_t*)malloc(SAMPLES * sizeof(uint16_t));
    recording.wiper = (uint16_t*)malloc(SAMPLES * sizeof(uint16_t));
    if (!recording.top || !recording.wiper) {
      free(recording.top);
      free(recording.wiper);
      Serial.println("\n>> capture: not enough memory");
      return;
    }
    recording.count = 0;
    recording.size = SAMPLES;                 // updateBall() fills it from now on
    Serial.println("\n>> capture: recording 6 s now - roll the ball");
  }

  void printWhenFull() {
    if (!recording.size || recording.count < recording.size) return;
    pauseGuard();                             // this takes a second or two
    Serial.println("#TILTRAIL-CAPTURE 1");
    Serial.printf("#fw=%s,rate_hz=1000,samples=%lu,calA=%.1f,calB=%.1f,present_mV=%u,leds=%d,end_rest_over=%.2f,mm_per_led=%.3f\n",
                  FW_VERSION, (unsigned long)recording.count, calibration.leftEnd, calibration.rightEnd,
                  calibration.touchMv, NUM_LEDS, END_STOP_LEDS, MM_PER_LED);
    Serial.println("#top_mV,wiper_mV");
    uint32_t start = millis(), i = 0;
    while (i < recording.count && millis() - start < 15000) {  // (longer: nobody is reading)
      Serial.printf("%u,%u\n", recording.top[i], recording.wiper[i]);
      if (++i % 256 == 0) Serial.flush();
    }
    Serial.println(i < recording.count ? "#CUT SHORT" : "#END");
    free(recording.top);
    free(recording.wiper);
    recording.size = 0;
    resumeGuard();
  }
}

// ---- t: does lighting the strips move the position? ----
// The strips are dark for 2 seconds, white for 2 seconds, and so on, while the ball lies still.
namespace ledTest {
  const int STEPS = 10;
  const uint32_t STEP_MS = 2000;
  bool running = false;
  uint32_t started, lastFrame;
  int step;                                   // even: dark, odd: white
  Numbers positions[2];                       // [0] dark, [1] white

  void start(uint32_t now) {
    if (running) return;
    running = true;
    started = now;
    step = -1;
    positions[0] = positions[1] = Numbers();
    Serial.println("\n>> LED test: hold the ball still mid-rail. 20 s, dark and white alternating every 2 s");
  }

  void finish() {
    running = false;
    applyBrightness();
    strip.clear();
    strip.show();
    Numbers &dark = positions[0], &white = positions[1];
    Serial.printf(">> dark:  position %7.3f, noise %5.3f LED  (%lu readings)\n",
                  dark.average(), dark.spread(), (unsigned long)dark.count);
    Serial.printf(">> white: position %7.3f, noise %5.3f LED  (%lu readings)\n",
                  white.average(), white.spread(), (unsigned long)white.count);
    if (dark.count < 100 || white.count < 100) {
      Serial.println(">> not enough readings - was the ball on the rails the whole time?");
      return;
    }
    double moved = white.average() - dark.average();
    Serial.printf(">> white minus dark = %+.3f LED = %+.2f mm  (under 0.2 LED: the strips don't disturb the rail)\n",
                  moved, moved * MM_PER_LED);
  }

  void tick(uint32_t now, bool newSamples) {
    int before = step;
    step = (now - started) / STEP_MS;
    if (step >= STEPS) return finish();
    bool white = step % 2;
    if (step != before) Serial.printf(">> %s\n", white ? "white" : "dark");
    if (every(25, lastFrame, now)) {
      strip.setBrightness(allowedBrightness(255));              // as bright as it ever gets
      strip.clear();
      if (white) fillLeds(0, LAST_LED, 0xFFFFFF);
      strip.show();
    }
    bool settled = (now - started) % STEP_MS >= STEP_MS / 2;
    if (settled && newSamples && present) positions[white].add(rawPos);
  }
}
