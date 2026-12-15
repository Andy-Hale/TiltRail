// Lava: the floor is lava. Keep the ball on the dark ground.
//
// The ground starts around the ball, and lava covers the rest of the strip. Lava doesn't end the
// game at once: it heats the ball, and ground cools it. At 100 degrees the ball burns up. A new wave
// begins every 20 seconds, and each one is harder:
//   Shift      The next ground blinks green at its edges, then the lava flows. Race it there.
//   Creep      From wave 2: the edges of the ground slowly move inward.
//   Eruption   From wave 3: a spot of the ground bubbles, then turns to lava for 2 seconds.
//   Leap       From wave 4: some shifts go to ground that lies behind 2 or 3 LEDs of lava.
//   Embers     Golden sparks, 5 points each. From wave 5 some of them lie in the lava.
//
// Where and when all this happens is random. These rules keep it fair:
//   - No ground turns to lava without a warning of at least 1.2 seconds. (Creep is slow enough to see.)
//   - The next ground is at most 28 LEDs away, and lava flows at most 25 LEDs per second.
//   - An eruption leaves 6 LEDs of ground in one piece.
//   - The middle of the ball may be half an LED inside the lava for free.
#pragma once
#include "game_kit.h"

namespace lava {
  const uint32_t WAVE_MS = 20000;
  const uint32_t ERUPTION_MS = 2000;
  const uint32_t EMBER_MS = 5000;             // how long an ember glows
  const int EMBER_POINTS = 5;
  const float MIN_GROUND = 6.0f;              // an eruption and the creep always leave this much
  const float CREEP_SPEED = 0.2f;             // LEDs per second, at each edge

  // ---- how hard is a wave? ----
  struct Wave {
    float width;                              // of the ground, in LEDs
    float warning;                            // how long a shift or an eruption is announced, in seconds
    float flow;                               // how fast the lava comes, in LEDs per second
    uint16_t minRest, maxRest;                // the time between two shifts, in ms
  };
  const Wave WAVES[5] = {
    {16, 2.5f, 10, 7000, 9000},
    {14, 2.2f, 12, 6000, 8000},
    {12, 2.0f, 14, 6000, 8000},
    {11, 1.8f, 16, 5000, 7000},
    {10, 1.6f, 18, 5000, 7000}
  };
  Wave waveRules(int n) {
    if (n <= 5) return WAVES[n - 1];
    int late = n - 5;
    uint16_t rest = max(4000 - 300 * (late - 1), 1500);
    return {max(10.0f - late, 7.0f), max(1.6f - 0.1f * late, 1.2f), min(18.0f + 2 * late, 25.0f),
            rest, (uint16_t)(rest + 2000)};
  }
  // In degrees per second. From wave 16 on the ground doesn't cool any more, so every game ends.
  float heating(int n) { return n <= 2 ? 50 : n <= 5 ? 70 : min(70.0f + 6 * (n - 5), 130.0f); }
  float cooling(int n) { return n <= 6 ? 20 : max(20.0f - 2 * (n - 6), 0.0f); }

  // ---- the state of the game ----
  struct Zone {                               // a stretch of the strip
    float left, right;
    bool contains(float pos) const { return pos >= left && pos <= right; }
    float width() const { return right - left; }
    float middle() const { return (left + right) / 2; }
  };

  enum Phase : uint8_t { OPENING, COUNTDOWN, PLAY, BURNING, RESULT };
  Phase phase;
  uint32_t phaseStart, lastTick, lastFrame, lastText;
  StillBall still;
  Countdown countdown;

  Wave rules;                                 // of the present wave
  int wave, embers, score, bestScoreNow;
  bool newBest;
  uint32_t bannerUntil;                       // the display shows "WAVE 2"
  float heat;                                 // of the ball, 0 to 100

  Zone ground;
  float creepSpeed;

  enum Shift : uint8_t { NO_SHIFT, SHIFT_WARNING, LAVA_FLOWS };
  Shift shift;
  uint32_t shiftStart, nextShift;
  bool isLeap, lastWasLeap;
  int direction, sameDirection;               // -1 or 1; how many shifts in a row have gone that way
  Zone nextGround, shrinkingGround;
  float middleBefore;                         // of the ground before this one

  enum Eruption : uint8_t { NO_ERUPTION, BUBBLING, ERUPTING };
  Eruption eruption;
  uint32_t eruptionStart, nextEruption;
  Zone eruptionZone;

  bool emberOn;
  float emberPos;
  uint32_t emberStart, nextEmber;

  int best() { return bestScore("lava2", 0); }
  void eraseBest() { eraseBestScore("lava2"); }

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
  }
  int liveScore(uint32_t now) { return (now - phaseStart) / 1000 + EMBER_POINTS * embers; }
  uint32_t warningMs() { return rules.warning * 1000; }

  // ---- ground or lava? ----
  bool isSafe(float pos) {
    if (eruption == ERUPTING && eruptionZone.contains(pos)) return false;
    if (shift != LAVA_FLOWS) return ground.contains(pos);
    return shrinkingGround.contains(pos) || (isLeap && nextGround.contains(pos));
  }
  bool ballInLava() {                         // (a lifted ball counts as in the lava)
    return !present || !(isSafe(ballPos) || isSafe(ballPos - 0.5f) || isSafe(ballPos + 0.5f));
  }

  // ---- shifts ----
  // Ground behind a narrow band of lava. False: there is no room for it.
  bool planLeap() {
    float band = random(2, 4);
    bool roomRight = ground.right + band + rules.width <= LAST_LED;
    bool roomLeft = ground.left - band - rules.width >= 0;
    if (!roomRight && !roomLeft) return false;
    int way = roomRight ? 1 : -1;
    if (roomRight && roomLeft) {
      way = random(0, 2) ? 1 : -1;
      if (sameDirection >= 2 && way == direction) way = -way;
    }
    if (way > 0) nextGround = {ground.right + band, ground.right + band + rules.width};
    else nextGround = {ground.left - band - rules.width, ground.left - band};
    return true;
  }

  // Ground anywhere on the strip, with a safe way to it.
  void planSlide() {
    float half = rules.width / 2, from = ground.middle();
    float minMove = max(rules.width * 0.6f, 6.0f);
    float middle = from < CENTER_LED ? from + minMove + 2 : from - minMove - 2;      // if no try is any good
    middle = constrain(middle, half, LAST_LED - half);
    for (int tries = 0; tries < 60; tries++) {
      float place = half + random(0, (int)((LAST_LED - rules.width) * 10) + 1) / 10.0f;
      float move = place - from;
      if (fabsf(move) < minMove || fabsf(move) > 28) continue;
      if (fabsf(place - middleBefore) < 3) continue;                                 // not straight back
      if (sameDirection >= 2 && (move > 0 ? 1 : -1) == direction && tries < 40) continue;
      middle = place;
      break;
    }
    nextGround = {middle - half, middle + half};
  }

  void announceShift(uint32_t now) {
    isLeap = wave >= 4 && !lastWasLeap && random(0, 100) < (wave >= 9 ? 50 : 35) && planLeap();
    if (!isLeap) planSlide();
    int way = nextGround.middle() > ground.middle() ? 1 : -1;
    sameDirection = way == direction ? sameDirection + 1 : 1;
    direction = way;
    lastWasLeap = isLeap;
    middleBefore = ground.middle();
    shift = SHIFT_WARNING;
    shiftStart = now;
    static const TuneStep SOUND[] = {{880, 90}, {0, 60}, {880, 90}};
    playTune(SOUND);
  }

  void startFlow() {
    shift = LAVA_FLOWS;
    eruption = NO_ERUPTION;
    emberOn = false;
    shrinkingGround = ground;
    if (!isLeap) {                            // the way there is safe too, until the lava comes
      shrinkingGround.left = min(ground.left, nextGround.left);
      shrinkingGround.right = max(ground.right, nextGround.right);
    }
  }

  // The lava comes from behind. True when the shift is over.
  bool flow(float seconds) {
    float step = rules.flow * seconds;
    if (isLeap) {
      if (direction > 0) shrinkingGround.left += step;
      else shrinkingGround.right -= step;
      return shrinkingGround.left >= shrinkingGround.right;
    }
    if (shrinkingGround.left < nextGround.left) shrinkingGround.left = min(nextGround.left, shrinkingGround.left + step);
    if (shrinkingGround.right > nextGround.right) shrinkingGround.right = max(nextGround.right, shrinkingGround.right - step);
    return shrinkingGround.left >= nextGround.left && shrinkingGround.right <= nextGround.right;
  }

  void updateShift(uint32_t now, float seconds) {
    if (shift == NO_SHIFT) {
      bool wait = eruption != NO_ERUPTION && wave < 6;         // from wave 6 both can happen together
      if (now >= nextShift && !wait) announceShift(now);
    } else if (shift == SHIFT_WARNING) {
      if (now - shiftStart >= warningMs()) startFlow();
    } else if (flow(seconds)) {
      ground = nextGround;
      shift = NO_SHIFT;
      nextShift = now + random(rules.minRest, rules.maxRest + 1);
      creepSpeed = CREEP_SPEED * (0.75f + random(0, 51) / 100.0f);
      nextEruption = now + random(1200, 2500);
    }
  }

  void updateCreep(float seconds) {
    if (shift != NO_SHIFT || wave < 2 || ground.width() <= max(rules.width - 3, MIN_GROUND)) return;
    if (ground.left > 0.01f) ground.left += creepSpeed * seconds;         // (no lava beyond the end of the strip)
    if (ground.right < LAST_LED - 0.01f) ground.right -= creepSpeed * seconds;
  }

  // ---- eruptions ----
  void announceEruption(uint32_t now) {
    float size = random(2, 4);
    if (ground.width() < size + MIN_GROUND + 1) size = 2;
    if (ground.width() < size + MIN_GROUND + 1) {              // too little ground: try again later
      nextEruption = now + 3000;
      return;
    }
    float half = size / 2;
    float first = ground.left + half + 1, last = ground.right - half - 1;
    float middle;
    if (present && random(0, 2)) middle = ballPos;             // half the time right under the ball
    else middle = first + random(0, (int)((last - first) * 10) + 1) / 10.0f;
    middle = constrain(middle, first, last);
    float leftPart = middle - half - ground.left, rightPart = ground.right - (middle + half);
    if (max(leftPart, rightPart) < MIN_GROUND) {
      middle = leftPart >= rightPart ? ground.left + MIN_GROUND + half : ground.right - MIN_GROUND - half;
    }
    eruptionZone = {middle - half, middle + half};
    eruption = BUBBLING;
    eruptionStart = now;
  }

  void updateEruption(uint32_t now) {
    if (wave < 3) return;
    if (eruption == NO_ERUPTION) {
      bool timeLeft = shift == NO_SHIFT && nextShift > now + warningMs() + ERUPTION_MS + 300;
      if (wave >= 6) timeLeft = shift != LAVA_FLOWS;
      if (timeLeft && now >= nextEruption) announceEruption(now);
    } else if (eruption == BUBBLING) {
      if (now - eruptionStart >= warningMs()) {
        eruption = ERUPTING;
        eruptionStart = now;
      }
    } else if (now - eruptionStart >= ERUPTION_MS) {
      eruption = NO_ERUPTION;
      nextEruption = now + random(5000, 9001);
    }
  }

  // ---- embers ----
  // A place for an ember, -1 = none found.
  float emberPlace() {
    if (wave >= 5 && random(0, 100) < 40) {                    // 1 LED inside the lava
      bool left = ground.left >= 1.5f, right = ground.right <= LAST_LED - 1.5f;
      if (left && (!right || random(0, 2))) return ground.left - 1;
      if (right) return ground.right + 1;
    }
    for (int tries = 0; tries < 12; tries++) {
      float place = ground.left + 1.5f + random(0, (int)((ground.width() - 3) * 10) + 1) / 10.0f;
      if (present && fabsf(place - ballPos) < 4) continue;
      if (eruption != NO_ERUPTION && place >= eruptionZone.left - 1 && place <= eruptionZone.right + 1) continue;
      return place;
    }
    return -1;
  }

  void updateEmber(uint32_t now) {
    if (emberOn) {
      bool caught = present && fabsf(ballPos - emberPos) <= 1.2f;
      if (!caught && now - emberStart < EMBER_MS) return;
      emberOn = false;
      nextEmber = now + random(6000, 10001);
      if (caught) {
        embers++;
        static const TuneStep SOUND[] = {{1318, 45}, {1568, 70}};
        playTune(SOUND);
      }
    } else if (shift == NO_SHIFT && now >= nextEmber && ground.width() >= 5) {
      emberPos = emberPlace();
      emberOn = emberPos >= 0;
      if (emberOn) emberStart = now;
      else nextEmber = now + 1500;
    }
  }

  // ---- heat ----
  void updateHeat(uint32_t now, float seconds) {
    static uint32_t lastSound = 0;
    bool hot = ballInLava() && now - phaseStart >= 1000;       // the first second is free
    heat = max(heat + (hot ? heating(wave) : -cooling(wave)) * seconds, 0.0f);
    if (tunePlaying()) return;
    if (hot && present) {
      if (every(45, lastSound, now)) sizzle();
    } else if (!hot && eruption == BUBBLING && every(120, lastSound, now)) {
      beep(300 + 900.0f * (now - eruptionStart) / warningMs(), 40);
    }
  }

  // ---- drawing ----
  uint32_t lavaColor(int led, uint32_t now) {                  // each LED boils on its own
    float boil = 0.5f + 0.5f * flicker(led, now / 90);
    if (eruption == ERUPTING && eruptionZone.contains(led)) {
      return strip.Color(255, (uint8_t)(150 + 90 * boil), (uint8_t)(40 * boil));
    }
    if (isSafe(led - 1) || isSafe(led + 1)) return strip.Color(255, (uint8_t)(120 + 60 * boil), 0);     // the shore
    float glow = flicker(led + 77, now / 140);
    return strip.Color((uint8_t)(230 * boil), (uint8_t)((18 + 60 * glow) * boil), 0);
  }

  uint32_t groundColor(int led, uint32_t now) {                // dark, unless it will soon be lava
    bool willGo = shift == SHIFT_WARNING && (isLeap || !nextGround.contains(led));
    if (eruption == BUBBLING && eruptionZone.contains(led)) {  // quicker and brighter as its time comes
      float share = min((float)(now - eruptionStart) / warningMs(), 1.0f);
      float bubble = flicker(led, now / (uint32_t)(70 - 40 * share));
      return strip.Color((uint8_t)(110 + 145 * share * bubble), (uint8_t)((50 + 80 * share) * bubble), 0);
    }
    if (!willGo) return 0;
    float shimmer = 0.5f + 0.5f * flicker(led, now / 110);
    return strip.Color((uint8_t)(110 * shimmer), (uint8_t)(38 * shimmer), 0);
  }

  uint32_t ballColor() {                                       // white, then yellow, orange and red
    float share = heat / 100;
    return strip.Color(255, (uint8_t)(255 - 215 * share), (uint8_t)(share < 0.33f ? 255 * (1 - share * 3) : 0));
  }

  void drawField(uint32_t now, float lavaLevel) {
    strip.clear();
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = isSafe(i) ? groundColor(i, now) : dimColor(lavaColor(i, now), lavaLevel);
      strip.setPixelColor(i, strip.gamma32(color));
    }
    if (shift == SHIFT_WARNING && (now / 120) % 2) {           // the next ground: its edges blink
      uint32_t green = ledColor(0, 255, 40);
      int first = (int)ceilf(nextGround.left), last = (int)floorf(nextGround.right);
      fillLeds(first, first + 1, green);
      fillLeds(last - 1, last, green);
    }
    if (emberOn) {
      float twinkle = 0.45f + 0.55f * flicker(3, now / 60);
      strip.setPixelColor((int)lroundf(emberPos), strip.gamma32(dimColor(strip.Color(255, 175, 20), twinkle)));
    }
    ballGlow(ballColor(), 2.0f);
    strip.show();
  }

  void drawText(uint32_t now) {
    char text[16];
    oled.clearBuffer();
    oled.setFont(FONT_TEXT);
    snprintf(text, sizeof text, "wave %d", wave);
    oled.drawStr(0, 9, text);
    snprintf(text, sizeof text, "best %d", bestScoreNow);
    oled.drawStr(128 - oled.getStrWidth(text), 9, text);
    if (now < bannerUntil) {
      snprintf(text, sizeof text, "WAVE %d", wave);
      drawCentered(text, 40, FONT_BIG);
    } else {
      snprintf(text, sizeof text, "%d", liveScore(now));
      drawCentered(text, 42, FONT_DIGITS);
    }
    oled.setFont(FONT_SMALL);
    oled.drawStr(0, 62, "HEAT");
    oled.drawFrame(24, 54, 104, 9);
    if (heat >= 1) oled.drawBox(26, 56, min((int)heat, 100), 5);
    oled.sendBuffer();
  }

  // ---- the phases ----
  void startRound(float place, uint32_t now) {
    setPhase(COUNTDOWN, now);
    countdown.begin(now);
    wave = 1;
    rules = waveRules(wave);
    embers = 0;
    heat = 0;
    newBest = emberOn = false;
    bannerUntil = 0;
    float left = constrain(place - rules.width / 2, 0.0f, LAST_LED - rules.width);
    ground = {left, left + rules.width};
    creepSpeed = CREEP_SPEED;
    shift = NO_SHIFT;
    eruption = NO_ERUPTION;
    lastWasLeap = false;
    direction = sameDirection = 0;
    middleBefore = -99;
  }

  void tickOpening(uint32_t now) {
    float place = constrain(ballPos, 3.0f, LAST_LED - 3.0f);
    if (still.ready(now)) {
      startRound(place, now);
      return;
    }
    if (!every(25, lastFrame, now)) return;
    strip.clear();
    if (present) {
      int middle = (int)lroundf(place);
      fillLeds(middle - 3, middle + 3, ledColor(0, (uint8_t)(90 + 165 * still.progress(now)), 25));
    }
    ballGlow(0xFFFFFF, 2.0f);
    strip.show();
  }

  void tickCountdown(uint32_t now) {
    bool go = countdown.done(now);
    if (every(12, lastFrame, now)) drawField(now, (now - phaseStart) / 2400.0f);       // the lava fades in
    if (!go) return;
    setPhase(PLAY, now);
    lastText = 0;
    nextShift = now + random(rules.minRest, rules.maxRest + 1) - 2500;                 // the first one comes sooner
    nextEmber = now + random(3000, 6001);
  }

  void burn(uint32_t now) {
    score = liveScore(now);
    newBest = score > bestScoreNow;
    if (newBest) {
      bestScoreNow = score;
      saveBestScore("lava2", score);
    }
    setPhase(BURNING, now);
    silence();
    static const TuneStep SOUND[] = {{440, 120}, {330, 120}, {220, 160}, {150, 320}};
    playTune(SOUND);
  }

  void tickPlay(uint32_t now, float seconds) {
    int waveNow = 1 + (now - phaseStart) / WAVE_MS;
    if (waveNow != wave) {
      wave = waveNow;
      rules = waveRules(wave);
      bannerUntil = now + 1300;
      lastText = 0;
      static const TuneStep SOUND[] = {{523, 70}, {659, 70}, {784, 70}, {1046, 120}};
      playTune(SOUND);
    }
    updateShift(now, seconds);
    updateCreep(seconds);
    updateEruption(now);
    updateEmber(now);
    updateHeat(now, seconds);
    if (heat >= 100) {
      burn(now);
      return;
    }
    if (every(12, lastFrame, now)) drawField(now, 1);
    if (every(250, lastText, now)) drawText(now);
  }

  void tickBurning(uint32_t now) {                             // the lava takes the whole strip, then it fades
    uint32_t ms = now - phaseStart;
    if (every(12, lastFrame, now)) {
      float level = ms < 700 ? 1 : max(1 - (ms - 700) / 600.0f, 0.0f);
      strip.clear();
      for (int i = 0; i < NUM_LEDS; i++) {
        float boil = (0.5f + 0.5f * flicker(i, now / 70)) * level;
        strip.setPixelColor(i, ledColor((uint8_t)(255 * boil), (uint8_t)(70 * boil), 0));
      }
      strip.show();
    }
    if (ms < 1300) return;
    setPhase(RESULT, now);
    againPad.begin();
    char text[26];
    snprintf(text, sizeof text, "wave %d   best %d", wave, bestScoreNow);
    drawResult(newBest ? "NEW BEST!" : "BURNED UP", score, text);
  }

  void tickResult(uint32_t now) {
    if (every(25, lastFrame, now)) {
      strip.clear();
      bool again = againPad.draw(now);
      ballGlow(0xFFFFFF, 1.8f);
      strip.show();
      if (again) {
        startRound(againPad.place, now);
        return;
      }
    }
    if (now - phaseStart >= RESULT_MS) goScreen(GAMES_MENU);
  }

  void enter() {
    setPhase(OPENING, millis());
    still.begin();
    lastTick = millis();
    bestScoreNow = best();
    introCard("LAVA", "keep off the red! hold still to start", ONE_PLAYER);
  }

  void tick(uint32_t now) {
    // Drawing takes time, so the passes are not evenly spaced. Everything moves by the time that has gone by.
    float seconds = min((now - lastTick) / 1000.0f, 0.05f);
    lastTick = now;
    switch (phase) {
      case OPENING:   tickOpening(now); break;
      case COUNTDOWN: tickCountdown(now); break;
      case PLAY:      tickPlay(now, seconds); break;
      case BURNING:   tickBurning(now); break;
      case RESULT:    tickResult(now); break;
    }
  }
}

const Screen LAVA = {"Lava", lava::enter, lava::tick};
