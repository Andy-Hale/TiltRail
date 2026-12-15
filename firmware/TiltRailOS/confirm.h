// "Are you sure?" - the question before something is erased or replaced.
//
// YES is a red zone in the middle of the strip, away from the ball: hold the ball on it for 3
// seconds. Rolling to an end, lifting the ball or waiting 15 seconds means no. (YES is never at an
// end, because that is where the ball goes when somebody just tilts the device about.)
//
// The reading check comes on top of that. Four colored lights appear, and the display names three
// of them: hold the ball on each, in that order. Children who can't read yet don't get past it.
#pragma once
#include "screens.h"

namespace confirm {
  const uint32_t YES_MS = 3000, NO_MS = 1500, COLOR_MS = 1500;

  const char* question;
  const char* subject;
  bool readingCheck;
  void (*onYes)();
  const Screen* back;

  enum Phase : uint8_t { ASK, READ };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText;

  void cancel(const char* why) {
    showMessage("CANCELED", why, 1700, *back);
    cue(CUE_CANCEL);
  }

  // ---- the question ----
  float yesPlace;
  Hold yesHold;
  uint32_t atEndSince;
  bool endCounts;                             // false: the ball has been at an end since before the question

  bool atAnEnd() { return present && (ballPos <= 2.5f || ballPos >= LAST_LED - 2.5f); }

  void enter() {
    phase = ASK;
    phaseStart = millis();
    lastFrame = lastText = 0;
    yesHold.reset();
    atEndSince = 0;
    endCounts = !atAnEnd();
    float ball = present ? ballPos : CENTER_LED;
    for (int tries = 0; tries < 40; tries++) {
      yesPlace = 6.0f + random(0, 31);
      if (fabsf(yesPlace - ball) >= 9.0f) return;
    }
    yesPlace = ball < CENTER_LED ? ball + 12 : ball - 12;
  }

  void drawQuestion() {
    oled.clearBuffer();
    drawTitle(question, 13);
    drawCentered(subject, 26, FONT_TEXT);
    drawCentered("YES: hold on RED", 40);
    drawCentered("NO: roll to an end", 51);
  }

  void startReading(uint32_t now);

  void tickQuestion(uint32_t now) {
    if (yesHold.at(yesPlace, 2.6f, YES_MS, now)) {
      if (readingCheck) startReading(now);
      else onYes();
      return;
    }
    if (present && !atAnEnd()) endCounts = true;
    if (!atAnEnd() || !endCounts) atEndSince = 0;
    else if (!atEndSince) atEndSince = now;
    if ((atEndSince && now - atEndSince >= NO_MS) || now - phaseStart >= 15000) {
      cancel("nothing changed");
      return;
    }

    float held = yesHold.progress(now);
    if (every(25, lastFrame, now)) {
      strip.clear();
      fillLeds(0, 2, strip.Color(40, 40, 40));
      fillLeds(LAST_LED - 2, LAST_LED, strip.Color(40, 40, 40));
      float pulse = 0.5f + 0.5f * sinf(now * 0.008f);
      fillLeds((int)yesPlace - 2, (int)yesPlace + 2, ledColor((uint8_t)(90 + 60 * pulse + 105 * held), 0, 0));
      ballGlow(0xFFFFFF, 1.8f);
      strip.show();
    }
    if (every(200, lastText, now)) {
      drawQuestion();
      if (held > 0.03f) drawProgressBar(56, held);
      oled.sendBuffer();
    }
  }

  // ---- the reading check ----
  const char* const COLOR_NAMES[4] = {"RED", "GREEN", "BLUE", "YELLOW"};
  const uint32_t COLORS[4] = {0xFF0000, 0x00DC28, 0x0050FF, 0xFFC800};
  const float PLACES[6] = {4.5f, 11.5f, 18.5f, 24.5f, 31.5f, 37.5f};
  struct Light {
    float place;
    uint8_t color;
    bool on;
    Hold hold;
  } lights[4];
  uint8_t order[4];                           // the first three are asked for
  int step;
  uint32_t lastStep;

  void shuffle(uint8_t* list, int count) {
    for (int i = count - 1; i > 0; i--) std::swap(list[i], list[random(0, i + 1)]);
  }

  void startReading(uint32_t now) {
    phase = READ;
    step = 0;
    lastStep = now;
    lastText = 0;
    uint8_t places[6], colors[4] = {0, 1, 2, 3};
    int count = 0;
    for (int i = 0; i < 6; i++) {
      if (!present || fabsf(PLACES[i] - ballPos) > 5.0f) places[count++] = i;
    }
    for (int i = 0; i < 4; i++) order[i] = i;
    shuffle(places, count);
    shuffle(colors, 4);
    shuffle(order, 4);
    for (int i = 0; i < 4; i++) lights[i] = {PLACES[places[i]], colors[i], true, Hold()};
    cue(CUE_READY);
  }

  // The three names on one line. Those already done are struck through.
  void drawColorNames() {
    const char* names[3];
    for (int i = 0; i < 3; i++) names[i] = COLOR_NAMES[order[i]];
    char line[26];
    snprintf(line, sizeof line, "%s, %s, %s", names[0], names[1], names[2]);
    oled.setFont(FONT_TEXT);
    int x = max((128 - oled.getStrWidth(line)) / 2, 0);
    for (int i = 0; i < 3; i++) {
      int width = oled.getStrWidth(names[i]);
      oled.drawStr(x, 46, names[i]);
      if (i < step) oled.drawHLine(x, 42, width);
      x += width;
      if (i < 2) oled.drawStr(x, 46, ",");
      x += oled.getStrWidth(", ");
    }
  }

  void tickReading(uint32_t now) {
    for (Light& light : lights) {
      if (!light.on || !light.hold.at(light.place, 2.3f, COLOR_MS, now)) continue;
      if (light.color != order[step]) {
        cancel("wrong color: nothing changed");
        return;
      }
      light.on = false;
      step++;
      lastStep = now;
      lastText = 0;
      cue(CUE_STEP, 0.9f + 0.1f * step);
      if (step == 3) {
        onYes();
        return;
      }
    }
    if (now - lastStep >= 20000) {
      cancel("nothing changed");
      return;
    }

    if (every(25, lastFrame, now)) {
      strip.clear();
      for (const Light& light : lights) {
        if (!light.on) continue;
        float level = 0.55f + 0.45f * light.hold.progress(now);
        fillLeds((int)(light.place - 1.5f), (int)(light.place + 1.5f), strip.gamma32(dimColor(COLORS[light.color], level)));
      }
      ballGlow(0xFFFFFF, 1.5f);
      strip.show();
    }
    if (every(250, lastText, now)) {
      oled.clearBuffer();
      drawTitle(question, 13);
      drawCentered("hold on, in order:", 30, FONT_TEXT);
      drawColorNames();
      drawCentered("a wrong color cancels", 61, FONT_SMALL);
      oled.sendBuffer();
    }
  }

  void tick(uint32_t now) {
    if (phase == ASK) tickQuestion(now);
    else tickReading(now);
  }
}

const Screen CONFIRM = {"confirm", confirm::enter, confirm::tick};

// Asks. `yes` does what was asked for and opens the next screen; a "no" goes to `back`.
void askToConfirm(const char* question, const char* subject, bool readingCheck, void (*yes)(), const Screen& back) {
  confirm::question = question;
  confirm::subject = subject;
  confirm::readingCheck = readingCheck;
  confirm::onYes = yes;
  confirm::back = &back;
  goScreen(CONFIRM);
}
