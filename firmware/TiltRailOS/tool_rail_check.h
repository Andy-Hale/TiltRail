// Rail Check: finds dirt and damage. Follow the green light with the ball, four times along the
// rails. Then the display says how good the contact was, and the strips show where it was bad.
#pragma once
#include "screens.h"

namespace railCheck {
  const int PASSES = 4;
  const float SPEED = 7.0f;                   // of the green light, in LEDs per second: a slow roll

  enum Phase : uint8_t { INTRO, TO_START, READY, PASS, RESULT };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText, lastSample;
  int passes;                                 // that are done
  bool toRight;
  float guide;                                // where the green light is
  uint32_t guideMoved;
  Hold hold;

  float lastPos;
  bool ballWasOn;
  uint32_t lastGaps, rollingBefore, badBefore;
  uint8_t gaps[NUM_LEDS], jumps[NUM_LEDS];    // the faults found at each LED
  float score;

  int faultsAt(int led) { return gaps[led] * 3 + jumps[led]; }
  float startPlace() { return toRight ? 1 : LAST_LED - 1; }
  float endPlace() { return toRight ? LAST_LED - 1 : 1; }

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
  }

  void goToStart(uint32_t now) {
    setPhase(TO_START, now);
    hold.reset();
  }

  void tickToStart(uint32_t now) {
    if (every(25, lastFrame, now)) {
      strip.clear();
      float blink = 0.5f + 0.5f * sinf(now * 0.012f);
      strip.setPixelColor((int)startPlace(), ledColor(0, (uint8_t)(200 * blink), 0));
      ballGlow(0xFFFFFF, 2.0f);
      strip.show();
    }
    if (hold.at(startPlace(), 3.0f, 800, now)) {
      setPhase(READY, now);
      cue(CUE_READY);
    }
  }

  void startPass(uint32_t now) {
    setPhase(PASS, now);
    guide = startPlace();
    guideMoved = lastSample = now;
    ballWasOn = false;
    lastGaps = contact.longGaps;
    cue(CUE_GO);
  }

  // Which faults belong to the place where the ball is now?
  void lookForFaults() {
    if (present) {
      int led = constrain((int)(rawPos + 0.5f), 0, LAST_LED);
      if (contact.longGaps != lastGaps && gaps[led] < 250) gaps[led]++;
      if (ballWasOn && fabsf(rawPos - lastPos) > 2.0f && jumps[led] < 250) jumps[led]++;
      lastPos = rawPos;
    }
    ballWasOn = present;                      // (a ball that was lifted may come back anywhere)
    lastGaps = contact.longGaps;
  }

  void showResult(uint32_t now) {
    setPhase(RESULT, now);
    int worst = 0, flagged = 0;               // worst 0: there is no bad spot
    for (int led = 1; led < LAST_LED; led++) {
      if (faultsAt(led) > 0) flagged++;
      if (faultsAt(led) > (worst ? faultsAt(worst) : 0)) worst = led;
    }
    score = contactScore(contact.rolling - rollingBefore, contact.bad - badBefore);
    bool good = score >= CONTACT_GOOD;
    char title[24], text[64];
    snprintf(title, sizeof title, "CONTACT %d%%", (int)(score + 0.5f));
    if (score < CONTACT_FAIR) strcpy(text, "wipe the rails and ball with alcohol");
    else if (!good) strcpy(text, "fair: wipe the rails and ball soon");
    else if (!worst) strcpy(text, "rails clean, no bad spots");
    else snprintf(text, sizeof text, "rails clean. look near LED %d", worst);
    showMessage(title, text);
    cue(good && !worst ? CUE_SELECT : CUE_BACK);
    Serial.printf("\n>> Rail Check: contact score %.1f %%, worst spot %s%d, %d LEDs flagged\n",
                  score, worst ? "near LED " : "none ", worst, flagged);
  }

  void passDone(uint32_t now) {
    passes++;
    toRight = !toRight;
    if (passes == PASSES) {
      showResult(now);
      return;
    }
    goToStart(now);
    cue(CUE_STEP);
    showMessage("GOOD PASS", toRight ? "now: ball to LEFT end" : "now: ball to RIGHT end");
  }

  void tickPass(uint32_t now) {
    int direction = toRight ? 1 : -1;
    bool keepsUp = present && (guide - ballPos) * direction < 5.0f;
    if (keepsUp) guide += direction * SPEED * (now - guideMoved) / 1000.0f;      // otherwise it waits
    guideMoved = now;

    if (every(50, lastSample, now)) lookForFaults();
    if (every(12, lastFrame, now)) {
      strip.clear();
      glowAt(guide, 0x00C832, 2.0f);
      ballGlow(0xFFFFFF, 1.8f);
      strip.show();
    }
    if (every(600, lastText, now)) {
      char text[40];
      snprintf(text, sizeof text, "pass %d of %d: nice and steady", passes + 1, PASSES);
      showMessage("FOLLOW THE PACER", text);
    }
    if ((guide - endPlace()) * direction >= 0) passDone(now);
  }

  void tickResult(uint32_t now) {
    if (every(40, lastFrame, now)) {
      strip.clear();
      for (int led = 1; led < LAST_LED; led++) {
        int faults = faultsAt(led);
        strip.setPixelColor(led, faults == 0 ? strip.Color(0, 55, 0)
                               : faults < 3  ? ledColor(200, 130, 0)
                                             : ledColor(230, 0, 0));
      }
      strip.show();
    }
    if (now - phaseStart >= 15000) goScreen(TOOLS_MENU);
  }

  void enter() {
    setPhase(INTRO, millis());
    passes = 0;
    toRight = true;
    rollingBefore = contact.rolling;
    badBefore = contact.bad;
    memset(gaps, 0, sizeof gaps);
    memset(jumps, 0, sizeof jumps);
    showMessage("RAIL CHECK", "follow the green pacer");
  }

  void tick(uint32_t now) {
    uint32_t ms = now - phaseStart;
    switch (phase) {
      case INTRO:
        if (ms < 2600) break;
        goToStart(now);
        showMessage("ALIGN", "ball to the LEFT end");
        break;
      case TO_START: tickToStart(now); break;
      case READY:    if (ms >= 1200) startPass(now); break;
      case PASS:     tickPass(now); break;
      case RESULT:   tickResult(now); break;
    }
  }
}

const Screen RAIL_CHECK = {"Rail Check", railCheck::enter, railCheck::tick};
