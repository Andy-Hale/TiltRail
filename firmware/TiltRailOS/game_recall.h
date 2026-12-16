// Recall: the device plays a sequence of colors, with a note for each. Repeat it: roll the ball
// onto each color in turn and let it rest there. Every round adds one, and the first mistake ends
// the game. The score is the longest sequence you repeated.
//
// Rolling across a color on the way to another one is free: only resting counts. To play the
// color the ball already lies on, roll out of it and back in.
#pragma once
#include "game_kit.h"

namespace recall {
  const int PADS = 4, PAD_LEDS = 10, PAD_STEP = 11;            // 10 LEDs and a dark one, four times
  const uint32_t COLORS[PADS] = {0x00C8FF, 0xFF6E00, 0xFF00A0, 0x78FF00};   // cyan, orange, magenta, lime
  const int NOTES[PADS] = {0, 4, 7, 12};                       // C, E, G and the C above
  const int LONGEST = 64;

  // One mistake ends the game, so a pad counts only when there is no doubt about it.
  const float MARGIN = 1.0f;                  // in a pad: 1 LED inside its ends. Out of it: 1 LED past them
  const uint32_t ON_PAD_MS = 550;             // the ball has to be on the pad this long...
  const uint32_t STILL_MS = 350;              // ...and nearly still this long
  const float STILL_SPEED = 6.0f;             // in LEDs per second
  const uint32_t STEP_LIMIT_MS = 9000;        // the time for one step

  enum Phase : uint8_t { INTRO, DIRTY_RAILS, WATCH, REPEAT, ROUND_DONE, MISTAKE, RESULT };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText;

  uint8_t sequence[LONGEST];
  int length, step;                           // step: how many of them have been played or repeated
  int score, bestLength;
  bool newBest, tooSlow;

  int playing;                                // WATCH: the pad that is lit now, -1 = the dark pause between two
  uint32_t nextAt;
  int pad, mustLeave;                         // the pad under the ball; the one it has to leave first. -1 = none
  uint32_t onPadSince, stillSince, stepStart;
  int flashPad;
  uint32_t flashUntil;

  int best() { return bestScore("recall", 0); }
  void eraseBest() { eraseBestScore("recall"); }

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
    lastText = 0;
  }

  // ---- the four pads ----
  LedRange padLeds(int k) { return {k * PAD_STEP, k * PAD_STEP + PAD_LEDS - 1}; }

  int padUnderBall() {                        // the outer pads reach to the end stops
    for (int k = 0; k < PADS && present; k++) {
      LedRange leds = padLeds(k);
      if ((k == 0 || ballPos >= leds.first + MARGIN) && (k == PADS - 1 || ballPos <= leds.last - MARGIN)) return k;
    }
    return -1;
  }
  bool hasLeft(int k) {
    LedRange leds = padLeds(k);
    return !present || ballPos < leds.first - MARGIN || ballPos > leds.last + MARGIN;
  }

  void playPad(int k, uint16_t ms) { playMelodyNote(NOTES[k], 6, ms); }

  // All pads glow at `level` (0 to 1). The pad `lit` and one that flashes are at full brightness.
  void drawPads(uint32_t now, float level, int lit, bool withBall = true) {
    strip.clear();
    for (int k = 0; k < PADS; k++) {
      LedRange leds = padLeds(k);
      bool full = k == lit || (k == flashPad && now < flashUntil);
      fillLeds(leds.first, leds.last, strip.gamma32(dimColor(COLORS[k], full ? 1 : level)));
    }
    if (withBall) ballGlow(0xFFFFFF, 1.6f);
    strip.show();
  }
  void flash(int k, uint32_t now, uint32_t ms) {
    flashPad = k;
    flashUntil = now + ms;
  }

  // ---- the display: a headline, a line, and a small square for each step ----
  void drawText(const char* title, const char* line, int done) {
    char text[26];
    oled.clearBuffer();
    snprintf(text, sizeof text, "RECALL   best %d", bestLength);
    drawCentered(text, 8, FONT_SMALL);
    drawTitle(title, 30);
    drawCentered(line, 44, FONT_TEXT);
    if (length <= 20) {
      int x = (128 - (length * 6 - 2)) / 2;
      for (int i = 0; i < length; i++, x += 6) {
        if (i < done) oled.drawBox(x, 54, 4, 4);
        else oled.drawFrame(x, 54, 4, 4);
      }
    } else {
      snprintf(text, sizeof text, "%d of %d", done, length);
      drawCentered(text, 60);
    }
    oled.sendBuffer();
  }

  // ---- the game ----
  void startWatch(uint32_t now) {
    setPhase(WATCH, now);
    step = 0;
    playing = flashPad = -1;
    nextAt = now + 700;
  }

  void newGame(uint32_t now) {
    length = 1;
    score = 0;
    newBest = false;
    sequence[0] = random(0, PADS);
    startWatch(now);
  }

  void tickIntro(uint32_t now) {
    uint32_t ms = now - phaseStart;
    if (every(25, lastFrame, now)) drawPads(now, 0.10f, ms / 300 % PADS);
    if (ms < INTRO_MS) return;
    // With a poor contact the position wanders, and that could look like a mistake.
    float contactNow = contactScore(contact.rolling, contact.bad);
    if (contact.rolling < 5000 || contactNow >= CONTACT_FAIR) {
      newGame(now);
      return;
    }
    char text[64];
    snprintf(text, sizeof text, "rail contact %d%%. wipe the rails for a fair game", (int)(contactNow + 0.5f));
    showMessage("WIPE THE RAILS?", text);
    cue(CUE_WARN);
    setPhase(DIRTY_RAILS, now);
  }

  void tickDirtyRails(uint32_t now) {
    if (every(25, lastFrame, now)) drawPads(now, 0.10f, -1);
    if (now - phaseStart >= 3000) newGame(now);
  }

  void startRepeat(uint32_t now) {
    setPhase(REPEAT, now);
    step = 0;
    stepStart = onPadSince = stillSince = now;
    pad = mustLeave = padUnderBall();
    cue(CUE_READY);
  }

  void tickWatch(uint32_t now) {
    if (now >= nextAt) {
      if (playing >= 0) {
        playing = -1;
        nextAt = now + 130;
      } else if (step < length) {
        uint32_t ms = max(620 - 20 * (length - 1), 340);       // longer sequences play faster
        playing = sequence[step++];
        playPad(playing, ms);
        nextAt = now + ms;
      } else {
        startRepeat(now);
        return;
      }
    }
    if (every(16, lastFrame, now)) drawPads(now, 0.05f, playing, false);
    if (every(400, lastText, now)) {
      char text[26];
      snprintf(text, sizeof text, "round %d", length);
      drawText("WATCH", text, 0);
    }
  }

  void mistake(uint32_t now, bool slow) {
    setPhase(MISTAKE, now);
    tooSlow = slow;
    flashPad = -1;
    cue(CUE_ERROR);
  }

  void stepDone(uint32_t now) {
    playPad(pad, 300);
    flash(pad, now, 240);
    mustLeave = pad;
    stepStart = now;
    lastText = 0;
    step++;
    if (step < length) return;
    score = length;
    if (score > bestLength) {
      newBest = true;
      bestLength = score;
      saveBestScore("recall", bestLength);
    }
    setPhase(ROUND_DONE, now);
    static const TuneStep CHEER[] = {{0, 350}, {523, 90}, {659, 90}};
    playTune(CHEER);
  }

  void tickRepeat(uint32_t now) {
    int under = padUnderBall();
    if (under != pad) {
      pad = under;
      onPadSince = now;
    }
    if (!present || fabsf(ballSpeed) >= STILL_SPEED) stillSince = now;
    if (mustLeave >= 0 && hasLeft(mustLeave)) mustLeave = -1;
    bool rests = pad >= 0 && now - onPadSince >= ON_PAD_MS && now - stillSince >= STILL_MS;
    if (rests && mustLeave < 0) {
      if (pad != sequence[step]) {
        mistake(now, false);
        return;
      }
      stepDone(now);
      if (phase != REPEAT) return;
    } else if (now - stepStart >= STEP_LIMIT_MS) {
      mistake(now, true);
      return;
    }
    if (every(16, lastFrame, now)) drawPads(now, 0.22f, -1);
    if (every(300, lastText, now)) {
      drawText("YOUR TURN", mustLeave >= 0 && present ? "roll out, then in" : "roll into each color", step);
    }
  }

  void showResult(uint32_t now) {
    setPhase(RESULT, now);
    flashPad = -1;
    againPad.begin();
    char text[30];
    snprintf(text, sizeof text, "steps in a row   best %d", bestLength);
    drawResult(newBest ? "NEW BEST!" : "RECALL", score, text);
    cue(newBest ? CUE_BEST : CUE_OVER);
  }

  void tickRoundDone(uint32_t now) {
    if (every(16, lastFrame, now)) drawPads(now, 0.22f, -1);
    if (every(400, lastText, now)) {
      char text[26];
      snprintf(text, sizeof text, "%d in a row", score);
      drawText("GOOD!", text, length);
    }
    if (now - phaseStart < 1100) return;
    if (length == LONGEST) {
      showResult(now);
      return;
    }
    sequence[length++] = random(0, PADS);
    startWatch(now);
  }

  void tickMistake(uint32_t now) {
    uint32_t ms = now - phaseStart;
    int wanted = sequence[step];
    if (ms >= 500 && flashPad != wanted) {
      playPad(wanted, 500);
      flash(wanted, now, 900);
    }
    if (every(16, lastFrame, now)) drawPads(now, 0.05f, -1);
    if (every(400, lastText, now)) drawText(tooSlow ? "TOO SLOW" : "NOT QUITE", "it was this one", step);
    if (ms >= 1900) showResult(now);
  }

  void tickResult(uint32_t now) {
    if (every(25, lastFrame, now)) {
      strip.clear();
      bool again = againPad.draw(now);
      ballGlow(0xFFFFFF, 1.8f);
      strip.show();
      if (again) {
        cue(CUE_STEP);
        newGame(now);
        return;
      }
    }
    if (now - phaseStart >= RESULT_MS) goScreen(GAMES_MENU);
  }

  void enter() {
    setPhase(INTRO, millis());
    bestLength = best();
    flashPad = -1;
    introCard("RECALL", "watch, then roll into each color in order", ONE_PLAYER);
  }

  void tick(uint32_t now) {
    switch (phase) {
      case INTRO:       tickIntro(now); break;
      case DIRTY_RAILS: tickDirtyRails(now); break;
      case WATCH:       tickWatch(now); break;
      case REPEAT:      tickRepeat(now); break;
      case ROUND_DONE:  tickRoundDone(now); break;
      case MISTAKE:     tickMistake(now); break;
      case RESULT:      tickResult(now); break;
    }
  }
}

const Screen RECALL = {"Recall", recall::enter, recall::tick};
