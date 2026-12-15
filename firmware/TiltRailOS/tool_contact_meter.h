// Contact Meter: how good the contact between the ball and the rails is, live. The number covers
// the last 3 seconds in which the ball rolled. The ball's light shows the last quarter second.
#pragma once
#include "screens.h"

namespace contactMeter {
  const int PARTS = 12;                       // of a quarter second each
  struct { uint32_t samples, bad; } parts[PARTS];
  int last;                                   // the newest of them
  bool hasRolled;
  float shown;
  uint32_t samplesBefore, badBefore, lastPart, lastFrame, lastText;

  void collect() {
    uint32_t samples = contact.rolling - samplesBefore, bad = contact.bad - badBefore;
    samplesBefore = contact.rolling;
    badBefore = contact.bad;
    if (samples >= 50) {                      // it counts only if the ball rolled
      last = (last + 1) % PARTS;
      parts[last] = {samples, bad};
      hasRolled = true;
    }
    samples = bad = 0;
    for (auto& part : parts) {
      samples += part.samples;
      bad += part.bad;
    }
    shown = contactScore(samples, bad);
  }

  void drawBall() {
    float now = contactScore(parts[last].samples, parts[last].bad);
    uint32_t color = !hasRolled ? 0xFFFFFF : now >= CONTACT_GOOD ? 0x00FF30 : now >= CONTACT_FAIR ? 0xFFA000 : 0xFF0000;
    strip.clear();
    ballGlow(color, 2.2f);
    strip.show();
  }

  void drawText() {
    oled.clearBuffer();
    drawCentered("CONTACT METER", 10, FONT_TEXT);
    if (!hasRolled) {
      drawCentered("roll the ball", 28);
      drawCentered("end to end", 40);
    } else {
      char number[8];
      snprintf(number, sizeof number, "%d", (int)(shown + 0.5f));
      oled.setFont(FONT_DIGITS);
      int width = oled.getStrWidth(number), x = (128 - width - 12) / 2;
      oled.drawStr(x, 38, number);
      oled.setFont(FONT_TITLE);
      oled.drawStr(x + width + 2, 38, "%");
      const char* text = shown >= CONTACT_GOOD ? "clean" : shown >= CONTACT_FAIR ? "fair: wipe soon" : "wipe rails and ball";
      drawCentered(text, 50, FONT_TEXT);
    }
    drawCentered("lift the ball to leave", 62, FONT_SMALL);
    oled.sendBuffer();
  }

  void enter() {
    memset(parts, 0, sizeof parts);
    last = 0;
    hasRolled = false;
    samplesBefore = contact.rolling;
    badBefore = contact.bad;
    lastPart = millis();
    lastFrame = lastText = 0;
    showMessage("CONTACT METER", "roll the ball end to end");
  }

  void tick(uint32_t now) {
    if (every(250, lastPart, now)) collect();
    if (every(25, lastFrame, now)) drawBall();
    if (every(250, lastText, now)) drawText();
  }
}

const Screen CONTACT_METER = {"Contact Meter", contactMeter::enter, contactMeter::tick};
