// Tracer, for two players. The leader rolls a path for 20 seconds, then hands the device over, and
// the follower chases the leader's "ghost" along the same path.
//   Co-op    The team scores for every LED the ghost moves while the follower is close to it.
//            So the leader should make it hard, but not too hard.
//   Versus   The leader wins if the follower was more than 3 LEDs away on average.
#pragma once
#include "game_kit.h"

namespace tracer {
  const int STEP_MS = 50;                     // the path is recorded 20 times a second
  const int STEPS = 20000 / STEP_MS;
  const float CLOSE = 2.5f;                   // the follower is "together" with the ghost up to here
  const float FAR = 8.0f;                     // a ball farther away, or off the rails, counts as this far
  const float LEADER_WINS = 3.0f;
  const uint32_t GHOST = 0x00FFFF;            // cyan

  enum Phase : uint8_t { CHOOSE, INTRO, LEADER_READY, RECORD, HAND_OVER, FOLLOWER_READY, CHASE };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText, lastStep;
  bool coop;
  uint8_t path[STEPS];                        // in quarters of an LED
  int recorded;
  float lastPos;
  Hold hold;

  float gapSum, points;
  int gaps, together;                         // how often the gap was measured, and how often it was small

  int best() { return bestScore("tracer", 0); }
  void eraseBest() { eraseBestScore("tracer"); }

  float ghostAt(int step) { return path[step] / 4.0f; }
  float gapAt(int step) { return present ? min(fabsf(ghostAt(step) - ballPos), FAR) : FAR; }

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
  }

  const char* describeMode(int item) {
    return item == 0 ? "stay close: team score" : item == 1 ? "leader shakes follower" : "";
  }

  void tickChoose(uint32_t now) {
    static const char* const MODES[] = {"Co-op", "Versus", "< Back"};
    int picked = listMenu(now, "TRACER", MODES, nullptr, describeMode);
    if (picked == 2) goScreen(GAMES_MENU);
    else if (picked >= 0) {
      coop = picked == 0;
      setPhase(INTRO, now);
      strip.clear();
      strip.show();
      introCard("TRACER", "leader rolls a path. follower chases it", TWO_PLAYERS);
    }
  }

  void tickIntro(uint32_t now) {
    if (now - phaseStart < INTRO_MS) return;
    setPhase(LEADER_READY, now);
    showMessage("LEADER: READY", "recording in 3 s");
    cue(CUE_READY);
  }

  void tickLeaderReady(uint32_t now) {
    if (now - phaseStart < 3000) return;
    setPhase(RECORD, now);
    lastStep = 0;
    recorded = 0;
    lastPos = present ? ballPos : CENTER_LED;
    cue(CUE_GO);
  }

  void tickRecord(uint32_t now) {
    if (every(STEP_MS, lastStep, now)) {
      if (present) lastPos = ballPos;
      path[recorded++] = (uint8_t)(constrain(lastPos, 0.0f, (float)LAST_LED) * 4);
    }
    if (every(12, lastFrame, now)) {
      strip.clear();
      fillLeds(0, recorded * NUM_LEDS / STEPS - 1, strip.Color(0, 30, 0));   // how much is done
      ballGlow(GHOST, 2.2f);
      strip.show();
    }
    if (every(500, lastText, now)) {
      char text[40];
      snprintf(text, sizeof text, "recording: %d s left", (STEPS - recorded) * STEP_MS / 1000);
      showMessage("LEADER", text);
    }
    if (recorded == STEPS) {
      setPhase(HAND_OVER, now);
      hold.reset();
      ballMayBeOffUntil = now + 25000;
      showMessage("PASS THE RIG", "follower: hold the ball on the blue light");
      cue(CUE_SELECT);
    }
  }

  // The follower starts from the ghost's first place.
  void drawStart(float level) {
    strip.clear();
    glowAt(ghostAt(0), dimColor(GHOST, level), 2.2f);
    ballGlow(0xFFFFFF, 2.0f);
    strip.show();
  }

  void tickHandOver(uint32_t now) {
    if (every(25, lastFrame, now)) drawStart(0.5f + 0.5f * sinf(now * 0.010f));
    uint32_t waited = now - phaseStart;
    if (waited < 3000) hold.reset();          // a ball that lies there already is still the leader's
    if (!hold.at(ghostAt(0), 2.5f, 800, now) && waited < 25000) return;
    setPhase(FOLLOWER_READY, now);
    ballMayBeOffUntil = 0;
    showMessage("FOLLOW THE GHOST", "starting in 3 s");
    cue(CUE_READY);
  }

  void tickFollowerReady(uint32_t now) {
    if (every(25, lastFrame, now)) drawStart(1);
    if (now - phaseStart < 3000) return;
    setPhase(CHASE, now);
    lastStep = 0;
    gapSum = points = 0;
    gaps = together = 0;
    cue(CUE_GO);
  }

  void finish() {
    char title[22], text[64];
    float average = gapSum / gaps;
    if (coop) {
      int score = (int)points;
      if (score > best()) saveBestScore("tracer", score);
      snprintf(title, sizeof title, "TEAM SCORE %d", score);
      snprintf(text, sizeof text, "together %d%% of the time. best %d", 100 * together / gaps, best());
    } else {
      snprintf(title, sizeof title, "%s", average > LEADER_WINS ? "LEADER WINS" : "FOLLOWER WINS");
      snprintf(text, sizeof text, "average gap %.1f LEDs. under %.1f: follower wins", average, LEADER_WINS);
    }
    showMessage(title, text, 6500, GAMES_MENU);
    cue(CUE_SELECT);
  }

  void tickChase(uint32_t now) {
    int step = (now - phaseStart) / STEP_MS;
    if (step >= STEPS) {
      finish();
      return;
    }
    if (every(STEP_MS, lastStep, now)) {
      float gap = gapAt(step);
      gapSum += gap;
      gaps++;
      if (gap < CLOSE) {
        together++;
        if (step > 0) points += fabsf(ghostAt(step) - ghostAt(step - 1));
      }
    }
    if (every(12, lastFrame, now)) {
      strip.clear();
      glowAt(ghostAt(step), GHOST, 2.2f);
      ballGlow(0xFFFFFF, 2.0f);
      strip.show();
    }
    if (every(500, lastText, now)) {
      char text[20];
      snprintf(text, sizeof text, "%d s left", (STEPS - step) * STEP_MS / 1000);
      oled.clearBuffer();
      drawCentered(coop ? "STAY LOCKED!" : "DON'T LOSE IT!", 12, FONT_TEXT);
      drawProgressBar(26, 1 - gapAt(step) / FAR, 10);       // full: right on the ghost
      drawCentered(text, 56);
      oled.sendBuffer();
    }
  }

  void enter() { phase = CHOOSE; }

  void tick(uint32_t now) {
    switch (phase) {
      case CHOOSE:         tickChoose(now); break;
      case INTRO:          tickIntro(now); break;
      case LEADER_READY:   tickLeaderReady(now); break;
      case RECORD:         tickRecord(now); break;
      case HAND_OVER:      tickHandOver(now); break;
      case FOLLOWER_READY: tickFollowerReady(now); break;
      case CHASE:          tickChase(now); break;
    }
  }
}

const Screen TRACER = {"Tracer", tracer::enter, tracer::tick};
