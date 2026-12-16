// What the main menu shows while there is no ball on the rails: on the display short scenes that
// ask for the ball, and on the LED strips a faint light that rolls about with a rainbow trail.
#pragma once
#include "power.h"
#include "screens.h"

namespace idleScenes {
  // ---- the scenes. t: seconds since the scene began ----
  // How high a hop is at the time t, 0 before and after it.
  float hop(float t, float start, float seconds, float height) {
    if (t <= start || t >= start + seconds) return 0;
    return height * sinf(3.1416f * (t - start) / seconds);
  }

  // A ball drops onto a beam, bounces, and rolls to and fro as the beam tilts.
  void drop(float t) {
    float slope = 0, ballX = 0;                                // ballX: from the middle of the beam
    if (t > 2.2f) {
      slope = 0.12f * sinf((t - 2.2f) * 1.9f);
      ballX = 36.0f * sinf((t - 2.2f) * 1.9f - 1.0f) * min((t - 2.2f) / 0.8f, 1.0f);
    }
    oled.drawLine(14, (int)(44 - 50 * slope), 114, (int)(44 + 50 * slope));
    oled.drawLine(14, (int)(45 - 50 * slope), 114, (int)(45 + 50 * slope));
    float ballY = 44 + slope * ballX - 8;
    if (t < 0.55f) ballY = -9 + (ballY + 9) * (t / 0.55f) * (t / 0.55f);
    bool squashed = t >= 0.55f && t < 0.66f;
    if (squashed) ballY += 2;
    ballY -= hop(t, 0.66f, 0.40f, 10) + hop(t, 1.06f, 0.24f, 3);
    oled.drawFilledEllipse(64 + (int)ballX, (int)ballY, squashed ? 8 : 7, squashed ? 5 : 7);
    if (t > 1.4f) drawCentered("put me on the rails!", 62, FONT_TEXT);
  }

  // A ball looks out of a hole in the ground, to the left and to the right, and hops twice.
  void peek(float t) {
    oled.drawHLine(0, 55, 48);
    oled.drawHLine(80, 55, 48);
    oled.drawVLine(48, 55, 9);
    oled.drawVLine(80, 55, 9);
    float out = t < 0.8f ? 1 - (1 - t / 0.8f) * (1 - t / 0.8f) : 1;
    if (t > 4.4f) out = max(1 - (t - 4.4f) / 0.5f, 0.0f);
    int y = (int)(76 - 40 * out - hop(t, 2.8f, 0.4f, 7) - hop(t, 3.3f, 0.4f, 7));
    int look = t > 1.0f && t < 1.8f ? -3 : t > 1.8f && t < 2.6f ? 3 : 0;
    oled.drawDisc(64, y, 11);
    oled.setDrawColor(0);
    oled.drawBox(58 + look, y - 4, 3, 3);                      // eyes and a small smile
    oled.drawBox(67 + look, y - 4, 3, 3);
    oled.drawHLine(61 + look, y + 4, 7);
    oled.drawBox(49, 56, 31, 8);                               // the part that is still in the hole
    oled.setDrawColor(1);
    if (t > 0.9f) drawCentered("ready to roll?", 11, FONT_TEXT);
  }

  // A see-saw with a ball on it. An arrow points at the end that goes down.
  void seesaw(float t) {
    float slope = 0.17f * sinf(t * 1.8f);
    float ballX = 40.0f * sinf(t * 1.8f - 0.9f);
    int rise = (int)(50 * slope);
    oled.drawLine(14, 42 - rise, 114, 42 + rise);
    oled.drawLine(14, 43 - rise, 114, 43 + rise);
    oled.drawTriangle(64, 45, 56, 58, 72, 58);
    oled.drawDisc(64 + (int)ballX, (int)(42 + slope * ballX - 7), 6);
    int x = slope > 0 ? 8 : 120;
    oled.drawVLine(x, 24, 9);
    oled.drawLine(x, 33, x - 3, 30);
    oled.drawLine(x, 33, x + 3, 30);
    drawCentered("tilt to play", 11, FONT_TEXT);
  }

  // Rails that run into the distance, and a ball that comes rolling down to the viewer.
  void approach(float t) {
    oled.drawLine(64, 10, 24, 63);
    oled.drawLine(64, 10, 104, 63);
    for (int i = 0; i < 6; i++) {                              // the ties between the rails
      float near = fmodf(i / 6.0f + t * 0.5f, 1.0f);
      near = near * near;
      int half = (int)(40 * near);
      if (half > 1) oled.drawHLine(64 - half, 10 + (int)(53 * near), 2 * half);
    }
    float near = min(t / 3.0f, 1.0f);
    near = near * near;
    int y = (int)(13 + 22 * near - hop(t, 3.0f, 0.5f, 5)), radius = (int)(1 + 13 * near);
    oled.setDrawColor(0);
    oled.drawDisc(64, y, radius + 1);
    oled.setDrawColor(1);
    oled.drawDisc(64, y, radius);
    if (t <= 3.2f) return;
    oled.setDrawColor(0);
    oled.drawBox(0, 52, 128, 12);
    oled.setDrawColor(1);
    drawCentered("roll with me", 62, FONT_TEXT);
  }

  // Eight balls drop in and turn into the letters of TiltRail. At the end the letters fall.
  void logo(float t) {
    static const char* const LETTERS[8] = {"T", "i", "l", "t", "R", "a", "i", "l"};
    oled.setFont(FONT_BIG);
    int width[8], total = 0;
    for (int i = 0; i < 8; i++) {
      width[i] = max(oled.getStrWidth(LETTERS[i]) + 3, 9);
      total += width[i];
    }
    int x = (128 - total) / 2;
    float fall = t > 4.8f ? 90 * (t - 4.8f) * (t - 4.8f) : 0;
    for (int i = 0; i < 8; i++) {
      float start = 0.3f + 0.27f * i;
      int middle = x + width[i] / 2;
      int y = 36 + (int)(fall * (1 + 0.16f * i));
      if (t >= start + 0.45f) {
        if (y < 82) oled.drawStr(middle - oled.getStrWidth(LETTERS[i]) / 2, y, LETTERS[i]);
      } else if (t >= start) {
        float share = (t - start) / 0.45f;
        oled.drawDisc(middle, (int)(-8 + 37 * share * share), 4);
      }
      x += width[i];
    }
    if (t > 2.6f && t < 4.8f) drawCentered("drop the ball in!", 58, FONT_TEXT);
  }

  const struct { void (*draw)(float t); float seconds; } SCENES[] = {
    {drop, 5.6f}, {peek, 5.2f}, {seesaw, 5.6f}, {approach, 5.2f}, {logo, 6.0f}
  };
  const int SCENE_COUNT = sizeof SCENES / sizeof SCENES[0];

  bool on = false;
  int scene;                                  // -1 = none yet
  uint32_t sceneStart, lastFrame, lastText;

  void nextScene(uint32_t now) {
    int next = random(0, SCENE_COUNT);
    if (next == scene) next = (next + 1 + random(0, SCENE_COUNT - 1)) % SCENE_COUNT;
    scene = next;
    sceneStart = now;
  }

  // In the top corners: a plug when there is USB power, and an empty battery when it is low.
  void drawPowerMarks() {
    if (usbConnected()) {
      oled.drawBox(120, 2, 5, 5);
      oled.drawVLine(121, 0, 2);
      oled.drawVLine(123, 0, 2);
      oled.drawVLine(122, 7, 2);
    }
    if (batteryLow) {
      oled.drawFrame(0, 1, 11, 6);
      oled.drawVLine(11, 3, 2);
      oled.drawVLine(2, 3, 2);
    }
  }

  // ---- the light on the strips: it rolls like a ball on rails that somebody tilts ----
  float pos, speed, push;
  float trail[NUM_LEDS];                      // how bright each LED still is, 0 to 1
  uint32_t nextPush, nextJump, jumpedAt;      // now and then it appears somewhere else, with a flash
  float jumpPos;

  void moveLight(uint32_t now, float seconds) {
    if (now >= nextPush) {
      push = random(-60, 61);
      nextPush = now + random(1200, 2800);
    }
    speed = constrain((speed + push * seconds) * 0.992f, -45.0f, 45.0f);
    pos += speed * seconds;
    if (pos < 0 || pos > LAST_LED) {          // it bounces off the ends
      push = pos < 0 ? fabsf(push) : -fabsf(push);
      pos = constrain(pos, 0.0f, (float)LAST_LED);
      speed = -speed * 0.35f;
    }
    if (now >= nextJump) {
      jumpPos = pos = random(4, NUM_LEDS - 4);
      speed = 0;
      jumpedAt = now;
      nextJump = now + random(6000, 10000);
    }
  }

  void drawLight(uint32_t now) {
    strip.clear();
    for (int i = 0; i < NUM_LEDS; i++) {
      trail[i] = max(trail[i] * 0.90f, 1.0f - fabsf(i - pos) / 1.6f);
      if (trail[i] >= 0.04f) strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(rainbowHue(i), 255, (uint8_t)(170 * trail[i]))));
    }
    if (jumpedAt && now - jumpedAt < 450) glowAt(jumpPos, dimColor(0xFFFFFF, 1.0f - (now - jumpedAt) / 450.0f), 2.5f);
    strip.show();
  }

  void start(uint32_t now) {
    on = true;
    scene = -1;
    lastText = 0;
    lastFrame = now - 25;
    pos = CENTER_LED;
    speed = push = 0;
    nextPush = now;
    nextJump = now + random(5000, 9000);
    jumpedAt = 0;
    memset(trail, 0, sizeof trail);
  }
  void stop() {
    on = false;
    strip.clear();
    strip.show();
  }

  void tick(uint32_t now) {
    if (!on) start(now);
    uint32_t ms = now - lastFrame;
    if (every(25, lastFrame, now)) {
      moveLight(now, min(ms / 1000.0f, 0.06f));
      drawLight(now);
    }

    bool noRails = rails::state == rails::NO_RAILS, noPower = rails::state == rails::NO_POWER;
    if (!every(noRails || noPower ? 1000 : 66, lastText, now)) return;
    if (noRails) {
      showMessage("NO RAILS FOUND", "plug in a rail module, or check the R8/R9 jumpers");
    } else if (noPower) {
      showMessage("RAIL SENSOR OFF", "the top of the powered rail reads under 2 V");
    } else {
      if (scene < 0 || now - sceneStart >= SCENES[scene].seconds * 1000) nextScene(now);
      oled.clearBuffer();
      SCENES[scene].draw((now - sceneStart) / 1000.0f);
      drawPowerMarks();
      oled.sendBuffer();
    }
  }
}
