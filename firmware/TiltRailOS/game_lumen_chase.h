// Lumen Chase: a yellow zone lights up. Hold the ball in it for a second, and the zone jumps
// somewhere else. A game takes 70 seconds. Meanwhile the zones shrink from 7 LEDs to 4, and the
// narrower they are, the more points they give.
#pragma once
#include "game_kit.h"

namespace lumenChase {
  const uint32_t GAME_MS = 70000;
  const uint32_t HOLD_MS = 1000;
  const uint32_t SLIP_MS = 150;               // the ball may leave the zone for this long
  const int WIDEST = 7, NARROWEST = 4;
  const int MIN_JUMP = 8;                     // a new zone is at least this far from the ball

  enum Phase : uint8_t { TITLE, COUNTDOWN, PLAY, RESULT };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText;
  StillBall still;
  Countdown countdown;

  int score, bestScoreNow;
  bool newBest, flash;
  int shownSeconds;                           // the time on the display, -1 = not drawn yet
  float zone;                                 // its middle
  int width;
  uint32_t holdSince, lastInZone;             // holdSince 0: the ball isn't in the zone

  // The best score is kept under the name the game had first.
  int best() {
    prefs.begin("lumen", true);
    int value = prefs.getInt("high", 0);
    prefs.end();
    return value;
  }
  void saveBest(int value) {
    JobNote note(JOB_SAVING);
    prefs.begin("lumen", false);
    prefs.putInt("high", value);
    prefs.end();
  }
  void eraseBest() { saveBest(0); }

  // ---- the display ----
  void drawOpening(bool hint) {
    char text[24];
    snprintf(text, sizeof text, "HIGH %d", bestScoreNow);
    oled.clearBuffer();
    drawCentered("LUMEN", 16, FONT_BIG);
    drawCentered("CHASE", 34);
    drawCentered(text, 48, FONT_TEXT);
    if (hint) drawCentered("hold ball to start", 62);
    oled.sendBuffer();
  }

  void drawPlay() {
    char text[20];
    oled.clearBuffer();
    snprintf(text, sizeof text, "%d:%02d", shownSeconds / 60, shownSeconds % 60);
    drawCentered(text, 30, FONT_DIGITS);
    snprintf(text, sizeof text, "%d", score);
    oled.setFont(FONT_NUMBER);
    oled.drawStr(0, 62, text);
    snprintf(text, sizeof text, "HI %d", bestScoreNow);
    oled.setFont(FONT_TEXT);
    oled.drawStr(128 - oled.getStrWidth(text), 60, text);
    oled.sendBuffer();
  }

  void drawScore(bool inverted) {
    char text[20];
    snprintf(text, sizeof text, "high %d", bestScoreNow);
    drawResult(newBest ? "NEW HIGH SCORE!" : "GAME OVER", score, text, inverted);
  }

  // ---- the zone ----
  void keepZoneOnStrip() { zone = constrain(zone, width / 2.0f, LAST_LED - width / 2.0f); }

  void newZone() {
    for (int tries = 0; tries < 40; tries++) {
      float place = random(0, NUM_LEDS);
      if (place - width / 2.0f < 0 || place + width / 2.0f > LAST_LED) continue;
      if (present && fabsf(place - ballPos) < MIN_JUMP) continue;
      zone = place;
      break;
    }
    keepZoneOnStrip();
    holdSince = 0;
  }

  bool inZone() { return present && fabsf(ballPos - zone) <= width / 2.0f + 0.25f; }

  void drawZone(uint32_t now, bool hurry) {
    strip.clear();
    float pulse = 0.55f + 0.45f * sinf(now * 0.008f);
    uint32_t color = ledColor((uint8_t)(255 * pulse), (uint8_t)((hurry ? 60 : 160) * pulse), 0);
    uint32_t green = ledColor(0, 200, 30);
    float held = holdSince ? min((float)(now - holdSince) / HOLD_MS, 1.0f) : 0;
    int first = (int)ceilf(zone - width / 2.0f), last = (int)floorf(zone + width / 2.0f);
    float toMiddle = (last - first) / 2.0f + 1;
    for (int i = first; i <= last; i++) {
      // While the ball is held, the zone turns green from its ends to its middle.
      float fromEnd = min(i - first, last - i) + 1;
      bool done = holdSince && held >= fromEnd / toMiddle * 0.999f;
      strip.setPixelColor(i, done ? green : color);
    }
    ballGlow(0xFFFFFF, 2.0f);
    strip.show();
  }

  // Two rising beeps, higher for a narrower zone, and one for the new zone.
  void pointSound(int points) {
    static TuneStep steps[3];
    steps[0] = {(uint16_t)(660 + points * 60), 80};
    steps[1] = {(uint16_t)(990 + points * 90), 95};
    steps[2] = {523, 70};
    playTune(steps, 3, beep);
  }

  // ---- the game ----
  void startCountdown(uint32_t now) {
    phase = COUNTDOWN;
    countdown.begin(now);
  }

  void tickTitle(uint32_t now) {
    if (every(12, lastFrame, now)) {
      strip.clear();
      uint8_t level = (uint8_t)(255 * (0.35f + 0.30f * sinf(now * 0.002f)));
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, strip.gamma32(strip.ColorHSV((uint16_t)(rainbowHue(i) + now * 6), 255, level)));
      }
      ballGlow(0xFFFFFF, 2.5f);
      strip.show();
    }
    if (every(800, lastText, now)) {
      flash = !flash;
      drawOpening(flash);
    }
    if (still.ready(now)) startCountdown(now);
  }

  void tickCountdown(uint32_t now) {
    bool go = countdown.done(now);
    strip.clear();                            // two white bars, shorter with every number
    int bar = 6 * countdown.number(now);
    fillLeds(0, bar - 1, strip.Color(200, 200, 200));
    fillLeds(NUM_LEDS - bar, LAST_LED, strip.Color(200, 200, 200));
    strip.show();
    if (!go) return;
    phase = PLAY;
    phaseStart = now;
    score = 0;
    newBest = false;
    shownSeconds = -1;
    width = WIDEST;
    newZone();
    beep(523, 60);
  }

  void finish(uint32_t now) {
    phase = RESULT;
    phaseStart = now;
    againPad.begin();
    newBest = score > bestScoreNow;
    if (newBest) {
      bestScoreNow = score;
      saveBest(score);
    }
    drawScore(newBest);
    cue(newBest ? CUE_BEST : CUE_OVER);
  }

  void tickPlay(uint32_t now) {
    uint32_t played = now - phaseStart;       // (the clock runs on while the ball is off the rails)
    if (played >= GAME_MS) { finish(now); return; }
    int seconds = (GAME_MS - played) / 1000;
    width = WIDEST - played * (WIDEST - NARROWEST + 1) / GAME_MS;
    keepZoneOnStrip();

    bool point = false;
    if (inZone()) {
      lastInZone = now;
      if (!holdSince) holdSince = now;
      point = now - holdSince >= HOLD_MS;
    } else if (now - lastInZone > SLIP_MS) {
      holdSince = 0;
    }
    if (point) {
      int points = 8 - width;
      score += points;
      pointSound(points);
      newZone();
    }

    bool newSecond = seconds != shownSeconds;
    shownSeconds = seconds;
    if (point || newSecond) drawPlay();
    if (newSecond && seconds <= 10 && seconds > 0 && !tunePlaying()) beep(1200, 25);
    if (every(8, lastFrame, now)) drawZone(now, GAME_MS - played <= 10000);
  }

  void tickResult(uint32_t now) {
    bool showScore = now - phaseStart < 3000;            // the score on the strip, then the "again" pad
    if (every(newBest && showScore ? 45 : 25, lastFrame, now)) {
      strip.clear();
      if (!showScore) {
        if (againPad.draw(now)) {
          startCountdown(now);
          strip.clear();
        }
        ballGlow(0xFFFFFF, 1.8f);
      } else if (newBest) {
        for (int k = 0; k < 12; k++) {
          int led = random(0, NUM_LEDS);
          strip.setPixelColor(led, strip.gamma32(strip.ColorHSV(random(0, 65535))));
        }
      } else if (bestScoreNow) {
        fillLeds(0, NUM_LEDS * score / bestScoreNow - 1, strip.Color(0, 160, 40));
      }
      strip.show();
    }
    if (phase != RESULT) return;
    if (newBest && every(300, lastText, now)) {
      flash = !flash;
      drawScore(flash);
    }
    if (now - phaseStart >= RESULT_MS) goScreen(GAMES_MENU);
  }

  void enter() {
    phase = TITLE;
    lastFrame = lastText = 0;
    flash = false;
    bestScoreNow = best();
    still.begin();
    drawOpening(true);
  }

  void tick(uint32_t now) {
    switch (phase) {
      case TITLE:     tickTitle(now); break;
      case COUNTDOWN: tickCountdown(now); break;
      case PLAY:      tickPlay(now); break;
      case RESULT:    tickResult(now); break;
    }
  }
}

const Screen LUMEN_CHASE = {"Lumen Chase", lumenChase::enter, lumenChase::tick};
