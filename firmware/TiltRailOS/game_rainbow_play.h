// Rainbow Play: no rules and no score. The ball glows in the color of its place and plays a
// tone that gets higher toward the left.
//
// This is the shortest game, and a good one to copy. README.md tells how to add your own.
#pragma once
#include "game_kit.h"

namespace rainbowPlay {
  uint32_t lastFrame, lastTone;

  void enter() {
    introCard("RAINBOW PLAY", "roll and listen. lift the ball to leave");
  }

  void tick(uint32_t now) {
    if (every(8, lastFrame, now)) {
      strip.clear();
      for (int i = 0; i < NUM_LEDS && present; i++) {
        float light = 1.0f - fabsf(i - ballPos) / 2.5f;        // brightest at the ball, dark 2.5 LEDs away
        if (light > 0) strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(rainbowHue(i), 255, (uint8_t)(255 * light))));
      }
      strip.show();
    }

    if (!present) silence();
    else if (every(20, lastTone, now)) {
      float share = 1.0f - ballPos / LAST_LED;                 // 0 at the right end, 1 at the left
      beep(165.0f * powf(2.0f, 3.0f * share));                 // three octaves
    }
  }
}

const Screen RAINBOW_PLAY = {"Rainbow Play", rainbowPlay::enter, rainbowPlay::tick, silence};
