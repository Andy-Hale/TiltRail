// Calibrate: learns what the rails read at their two ends.
//
//   1. Tilt the device, so the ball rolls to the left end stop and lies there. Gravity puts it in
//      the same place every time, which no hand can do.
//   2. The same at the right end.
//   3. Try it: the light should follow the ball.
//   4. Save it, by holding the ball on the green zone in the middle. With a wrong calibration the
//      ball doesn't get there, so it can't be saved. The orange zone at the left starts again.
//
// Rails that the device doesn't know have to be calibrated, and there is no other way out. But
// after three failed tries an estimate is used, so nobody is ever locked out.
#pragma once
#include "screens.h"

namespace calibrate {
  const uint32_t STEADY_MS = 1500;
  const uint32_t DOUBT_MS = 6000;             // when it looks like the wrong end
  const float HIGH_END = 0.80f * 4095, LOW_END = 0.30f * 4095;      // a ball that reads between these isn't at an end
  const float MIN_DISTANCE = 0.50f * 4095;                          // between the two ends

  enum Phase : uint8_t { WHY, LEFT_END, RIGHT_END, CHECK_JUMPERS, TRY, SAVE };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText;
  bool required;                              // there is no way out but a saved calibration
  const Screen* back;
  int failures;

  Calibration before, fresh;                  // the old one comes back if the new one isn't saved
  bool saved;
  uint16_t topMv, leftMv, lowMv;              // at the top of the rail, and the wiper at the ends

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
  }

  // ---- a steady reading: the average while the ball lies still ----
  struct {
    uint32_t since;                           // 0: there is no ball, or it moves
    int start, count;
    uint32_t sum, mvSum;

    bool ready(uint32_t ms, uint32_t now) {
      if (!present) { since = 0; return false; }
      if (!since || abs(reading - start) > 30) {
        since = now;
        start = reading;
        count = sum = mvSum = 0;
      }
      count++;
      sum += reading;
      mvSum += wiperMv;
      return now - since >= ms && count > 100;
    }
    float average() const { return (float)sum / count; }
    uint16_t averageMv() const { return mvSum / count; }
  } steady;

  // ---- steps 1 and 2 ----
  bool showHint;                              // "all the way to the end"

  void rollTo(Phase end, uint32_t now) {
    setPhase(end, now);
    steady.since = 0;
    showHint = false;
    lastText = 0;
  }

  // Can this be the reading at the end stop?
  bool couldBeEnd(float r) {
    if (phase == LEFT_END) return r > HIGH_END || r < LOW_END;
    return fabsf(r - fresh.leftEnd) >= MIN_DISTANCE;
  }

  void drawEndLeds(uint32_t now, bool left) {
    strip.clear();
    for (int i = 4; i < NUM_LEDS - 4; i++) {                   // dots that run toward the end
      uint32_t t = now / 70;
      if ((left ? i + t : i - t) % 8 == 0) strip.setPixelColor(i, strip.Color(30, 30, 30));
    }
    float pulse = 0.55f + 0.45f * sinf(now * 0.008f);
    int first = left ? 0 : LAST_LED - 2;
    fillLeds(first, first + 2, ledColor(0, (uint8_t)(255 * pulse), 30));
    strip.show();
  }

  // A tilted beam, and a ball that rolls down to its low end.
  void drawEnd(uint32_t now, bool left, bool doubt, float progress) {
    oled.clearBuffer();
    drawCentered(doubt ? "is the ball at the" : "roll the ball to the", 9, FONT_TEXT);
    drawCentered(doubt ? "GREEN end?" : "GREEN end and wait", 20);
    int leftY = left ? 50 : 36, rightY = left ? 36 : 50;
    oled.drawLine(14, leftY, 114, rightY);
    oled.drawLine(14, leftY + 1, 114, rightY + 1);
    oled.drawBox(left ? 10 : 115, 41, 4, 11);                  // the end stop
    float way = min(now % 1600 / 1100.0f, 1.0f);
    way = way * way;                                           // it gets faster
    float x = left ? 64 - 40 * way : 64 + 40 * way;
    float y = leftY + (rightY - leftY) * (x - 14) / 100.0f - 7;
    oled.drawDisc((int)x, (int)y, 6);
    if (progress > 0.02f) drawProgressBar(57, progress);
    else if (showHint) drawCentered("all the way to the end", 63, FONT_SMALL);
    oled.sendBuffer();
  }

  void startTrial(uint32_t now) {
    setPhase(TRY, now);
    showMessage("TRY IT", "the light should follow the ball");
  }

  void bothEndsKnown(uint32_t now) {
    topMv = railTopMv;
    lowMv = min(leftMv, steady.averageMv());
    fresh.touchMv = rails::touchLimit(lowMv);
    calibration = fresh;                      // in use from now on, but not saved yet
    if (lowMv > 0) {
      Serial.printf("\n>> the powered rail has about %.0f ohm, if R8/R9 are the factory 1.47k/480 (README jumper table)\n",
                    480.0f * (topMv - lowMv) / lowMv);
    }
    char text[64] = "";
    if (topMv > 2800) {
      snprintf(text, sizeof text, "rail top reads %u mV (2800 max). see README R8/R9 table", topMv);
    } else if (lowMv < 150) {
      snprintf(text, sizeof text, "low end reads %u mV (150 min). see README R8/R9 table", lowMv);
    }
    if (!text[0]) {
      startTrial(now);
      return;
    }
    setPhase(CHECK_JUMPERS, now);
    strip.clear();
    strip.show();
    showMessage("CHECK JUMPERS", text);
  }

  // ---- how it ends ----
  void fail(uint32_t now) {
    calibration = before;
    failures++;
    if (!required) {
      showMessage("NOT SAVED", "the old calibration stays", 1800, *back);
    } else if (failures < 3) {
      cue(CUE_ERROR);
      rollTo(LEFT_END, now);
    } else {
      rails::state = rails::ESTIMATED;
      rails::active = -1;
      rails::apply();
      before = calibration;
      showMessage("USING AN ESTIMATE", "calibrate later: Settings, Tools", 1800, MAIN_MENU);
    }
  }

  void save() {
    rails::store(topMv, fresh, lowMv);
    rails::pastEndCount = 0;
    rails::askedToRecalibrate = false;
    saved = true;
    Serial.printf("\n>> calibrated: left %.0f  right %.0f  top %u mV  low end %u mV\n",
                  fresh.leftEnd, fresh.rightEnd, topMv, lowMv);
    cue(CUE_SELECT);
    showMessage("CALIBRATED", "saved for these rails", 1800, *back);
  }

  void tickEnd(uint32_t now) {
    bool left = phase == LEFT_END;
    bool atEnd = present && couldBeEnd(reading);
    if (atEnd) showHint = false;
    // The left end of a TiltRail reads high. A low reading nearly always means the ball is at the
    // other end, and then every light would be mirrored. So the display asks, and only a long hold
    // is accepted. (Rails that really are wired the other way round can still be used.)
    bool doubt = left && present && reading < LOW_END;
    uint32_t needed = doubt ? DOUBT_MS : STEADY_MS;

    if (steady.ready(needed, now)) {
      if (!couldBeEnd(steady.average())) {
        showHint = true;
        steady.since = 0;
        lastText = 0;
      } else if (left) {
        fresh.leftEnd = steady.average();
        leftMv = steady.averageMv();
        cue(CUE_STEP);
        rollTo(RIGHT_END, now);
      } else {
        fresh.rightEnd = steady.average();
        cue(CUE_STEP, 1.12f);
        bothEndsKnown(now);
      }
      return;
    }
    if (now - phaseStart >= 60000) {
      fail(now);
      return;
    }
    if (every(25, lastFrame, now)) drawEndLeds(now, left);
    if (every(120, lastText, now)) {
      float progress = atEnd && steady.since ? (float)(now - steady.since) / needed : 0;
      drawEnd(now, left, doubt, progress);
    }
  }

  // ---- steps 3 and 4 ----
  Hold saveHold, againHold;

  void tickTry(uint32_t now) {
    if (every(16, lastFrame, now)) {
      strip.clear();
      strip.setPixelColor(0, strip.Color(0, 40, 0));
      strip.setPixelColor(LAST_LED, strip.Color(0, 40, 0));
      ballGlow(0xFFFFFF, 2.5f);
      strip.show();
    }
    if (now - phaseStart < 4000) return;
    setPhase(SAVE, now);
    saveHold.reset();
    againHold.reset();
    showMessage("SAVE IT?", "hold on GREEN to save. ORANGE = do again");
  }

  void tickSave(uint32_t now) {
    if (saveHold.at(CENTER_LED, 3.2f, 1200, now)) {
      save();
      return;
    }
    if (againHold.at(2, 2.6f, 1500, now)) {
      cue(CUE_CANCEL);
      calibration = before;
      rollTo(LEFT_END, now);
      return;
    }
    if (now - phaseStart >= 30000) {
      fail(now);
      return;
    }
    if (every(16, lastFrame, now)) {
      float green = saveHold.progress(now), orange = againHold.progress(now);
      strip.clear();
      fillLeds(18, 24, ledColor(0, (uint8_t)(110 + 145 * green), 25));
      fillLeds(0, 4, ledColor((uint8_t)(150 + 105 * orange), (uint8_t)(55 + 40 * orange), 0));
      ballGlow(0xFFFFFF, 2.0f);
      strip.show();
    }
  }

  void enter() {
    if (required) ballMayBeOffUntil = FOREVER;
    setPhase(WHY, millis());
    lastFrame = lastText = 0;
    failures = 0;
    before = calibration;
    saved = false;
    showMessage("CALIBRATE", !required          ? "two quick steps"
                           : rails::firstEver ? "first run: two quick steps"
                                              : "new rails: two quick steps");
  }
  void leave() {
    if (!saved) calibration = before;
  }

  void tick(uint32_t now) {
    switch (phase) {
      case WHY:           if (now - phaseStart >= 1600) rollTo(LEFT_END, now); break;
      case LEFT_END:
      case RIGHT_END:     tickEnd(now); break;
      case CHECK_JUMPERS: if (now - phaseStart >= 4500) startTrial(now); break;
      case TRY:           tickTry(now); break;
      case SAVE:          tickSave(now); break;
    }
  }
}

const Screen CALIBRATE = {"Calibrate", calibrate::enter, calibrate::tick, calibrate::leave};

void openCalibrate(bool required, const Screen& back) {
  goScreen(CALIBRATE);
  calibrate::required = required;
  calibrate::back = &back;
}
