// Quick Draw: a duel for two players who take turns. Hold the ball on the center light. When a
// white target flashes up, race to it. Five rounds each, and the lowest total time wins.
#pragma once
#include "game_kit.h"

namespace quickDraw {
  const int ROUNDS = 5;
  const uint32_t PENALTY_MS = 1500;           // for rolling off before the flash
  const uint32_t TIMEOUT_MS = 5000;

  enum Phase : uint8_t { INTRO, GET_READY, STEADY, FALSE_START, RACE, HIT };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText;
  int player, round;                          // both from 0
  uint32_t totalMs[2];
  Hold hold;
  uint32_t flashAt;
  float target;

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
  }

  void getReady(uint32_t now) {
    setPhase(GET_READY, now);
    hold.reset();
    lastText = 0;
    ballMayBeOffUntil = now + 15000;          // the device is changing hands
  }

  void falseStart(uint32_t now) {
    totalMs[player] += PENALTY_MS;
    cue(CUE_ERROR);
    strip.clear();
    strip.show();
    showMessage("FALSE START", "+1.5 s penalty");
    setPhase(FALSE_START, now);
  }

  void tickGetReady(uint32_t now) {
    if (every(1000, lastText, now)) {
      char title[24], text[72];
      snprintf(title, sizeof title, "PLAYER %d", player + 1);
      snprintf(text, sizeof text, "round %d of %d: hold the ball at the center light", round + 1, ROUNDS);
      showMessage(title, text);
    }
    if (every(25, lastFrame, now)) {
      strip.clear();
      strip.setPixelColor((int)CENTER_LED, strip.Color(60, 60, 60));
      ballGlow(0xFFFF00, 1.5f);
      strip.show();
    }
    if (hold.at(CENTER_LED, 2.5f, 900, now)) {
      setPhase(STEADY, now);
      flashAt = now + random(1200, 3500);
      ballMayBeOffUntil = 0;
      showMessage("STEADY...", "wait for the flash");
    }
  }

  void tickSteady(uint32_t now) {
    if (every(25, lastFrame, now)) {
      strip.clear();
      strip.show();
    }
    if (!present || fabsf(ballPos - CENTER_LED) > 3.0f) {
      falseStart(now);
    } else if (now >= flashAt) {
      target = random(0, 2) ? CENTER_LED + random(9, 17) : CENTER_LED - random(9, 15);
      setPhase(RACE, now);
      beep(1400, 120);
    }
  }

  void tickRace(uint32_t now) {
    uint32_t ms = now - phaseStart;
    // `present` ends a moment after the ball was lifted. So this ball was lifted before the flash.
    if (!present && ms < LEAVE_MS) {
      falseStart(now);
      return;
    }
    if (every(12, lastFrame, now)) {
      strip.clear();
      fillLeds((int)target - 1, (int)target + 1, strip.Color(255, 255, 255));
      ballGlow(0xFFFF00, 1.8f);
      strip.show();
    }
    bool hit = present && fabsf(ballPos - target) <= 1.7f;
    if (!hit && ms < TIMEOUT_MS) return;
    if (!hit) ms = TIMEOUT_MS;
    totalMs[player] += ms;
    char text[24];
    snprintf(text, sizeof text, "%lu ms", (unsigned long)ms);
    showMessage(hit ? "HIT!" : "TIMEOUT", text);
    cue(hit ? CUE_POINT : CUE_ERROR);
    setPhase(HIT, now);
  }

  void nextTurn(uint32_t now) {
    player = 1 - player;
    if (player == 0) round++;
    if (round < ROUNDS) {
      getReady(now);
      return;
    }
    char text[48];
    snprintf(text, sizeof text, "P1 %.1f s   P2 %.1f s. lowest time wins", totalMs[0] / 1000.0f, totalMs[1] / 1000.0f);
    const char* title = totalMs[0] < totalMs[1] ? "PLAYER 1 WINS" : totalMs[1] < totalMs[0] ? "PLAYER 2 WINS" : "DEAD HEAT";
    showMessage(title, text, 6500, GAMES_MENU);
    cue(CUE_BEST);
  }

  void enter() {
    setPhase(INTRO, millis());
    player = round = 0;
    totalMs[0] = totalMs[1] = 0;
    introCard("QUICK DRAW", "wait for the flash, then race to it", TWO_PLAYERS);
  }

  void tick(uint32_t now) {
    uint32_t ms = now - phaseStart;
    switch (phase) {
      case INTRO:       if (ms >= INTRO_MS) getReady(now); break;
      case GET_READY:   tickGetReady(now); break;
      case STEADY:      tickSteady(now); break;
      case FALSE_START: if (ms >= 900) getReady(now); break;
      case RACE:        tickRace(now); break;
      case HIT:         if (ms >= 1400) nextTurn(now); break;
    }
  }
}

const Screen QUICK_DRAW = {"Quick Draw", quickDraw::enter, quickDraw::tick};
