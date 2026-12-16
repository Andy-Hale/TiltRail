// Summit Putt: golf on the rails. Stop the ball on the green. Every time the ball rolls onto the
// green counts as a stroke, so rolling past costs one. Nine holes, and the fewest strokes win.
#pragma once
#include "game_kit.h"

namespace summitPutt {
  const int HOLES = 9, PAR = 2 * HOLES;
  const uint32_t HOLED_MS = 1200;             // how long the ball has to stay on the green
  const float LEAVE_LEDS = 0.8f;              // it has left the green when it is this far past the edge

  bool playing;
  uint32_t opened, lastFrame, lastText;
  int hole, strokes, total;
  float pin, reach;                           // the middle of the green, and how far it goes to each side
  uint32_t onGreenSince;                      // 0: the ball isn't on the green

  int best() { return bestScore("summit", 99); }
  void eraseBest() { eraseBestScore("summit"); }

  void newHole() {
    float from = present ? ballPos : pin;
    for (int tries = 0; tries < 30; tries++) {
      pin = 2 + random(0, NUM_LEDS - 4);
      if (fabsf(pin - from) >= 8) break;
    }
    if (fabsf(pin - from) < 8) pin = from < CENTER_LED ? from + 10 : from - 10;
    reach = max(3.0f - hole * 0.25f, 1.5f);   // the greens get smaller
    strokes = 0;
    onGreenSince = 0;
  }

  void finish() {
    if (total < best()) saveBestScore("summit", total);
    char text[48];
    snprintf(text, sizeof text, "%d strokes, par %d (%+d). best %d", total, PAR, total - PAR, best());
    showMessage("ROUND DONE", text, 6500, GAMES_MENU);
  }

  void drawStrip(uint32_t now) {
    float held = onGreenSince ? min((now - onGreenSince) / (float)HOLED_MS, 1.0f) : 0;
    strip.clear();
    fillLeds((int)ceilf(pin - reach), (int)floorf(pin + reach), ledColor(0, (uint8_t)(80 + 175 * held), 20));
    strip.setPixelColor((int)pin, ledColor(255, 180, 0));
    ballGlow(0xFFFFFF, 1.8f);
    strip.show();
  }

  void drawText() {
    char text[28];
    oled.clearBuffer();
    snprintf(text, sizeof text, "HOLE %d/%d   par 2", hole + 1, HOLES);
    drawCentered(text, 10, FONT_TEXT);
    snprintf(text, sizeof text, "%d", strokes);
    drawCentered(text, 33, FONT_NUMBER);
    snprintf(text, sizeof text, "strokes   total %d", total);
    drawCentered(text, 48, FONT_TEXT);
    drawCentered("entering green = 1 stroke", 62, FONT_SMALL);
    oled.sendBuffer();
  }

  void enter() {
    playing = false;
    opened = millis();
    lastText = 0;
    hole = total = 0;
    pin = CENTER_LED;
    introCard("SUMMIT PUTT", "stop on the green. fewest strokes wins", ONE_PLAYER);
  }

  void tick(uint32_t now) {
    if (!playing) {
      if (now - opened < INTRO_MS) return;
      playing = true;
      newHole();
      return;
    }

    bool onGreen = present && fabsf(ballPos - pin) <= reach + (onGreenSince ? LEAVE_LEDS : 0);
    if (!onGreen) onGreenSince = 0;
    else if (!onGreenSince) {
      onGreenSince = now;
      strokes++;
      beep(700, 30);
    }
    if (onGreenSince && now - onGreenSince >= HOLED_MS) {
      cue(CUE_SELECT);
      total += strokes;
      hole++;
      if (hole == HOLES) {
        finish();
        return;
      }
      newHole();
    }
    if (every(12, lastFrame, now)) drawStrip(now);
    if (every(400, lastText, now)) drawText();
  }
}

const Screen SUMMIT_PUTT = {"Summit Putt", summitPutt::enter, summitPutt::tick};
