#pragma once

// ============================================================================
// APP: RAINBOW PLAY (v5 freeplay: positional rainbow glow + theremin)
// ============================================================================
namespace rainbowPlay {
  uint32_t lastShow = 0, lastTone = 0;
  void enter() { introCard("RAINBOW PLAY", "roll and listen. lift the ball to leave", PS_NONE); }
  void tick(uint32_t now) {
    if (now - lastShow >= 8) {
      strip.clear();
      if (present) {
        int base = (int)floorf(ballPos);
        for (int i = base - 2; i <= base + 3; i++) {
          if (i < 0 || i >= NUM_LEDS) continue;
          float w = 1.0f - fabsf((float)i - ballPos) / 2.5f;
          if (w <= 0) continue;
          uint16_t hue = (uint16_t)((uint32_t)i * 54613UL / (NUM_LEDS - 1));
          strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, (uint8_t)(255 * w))));
        }
      }
      strip.show(); lastShow = now;
    }
    if (!present) buzzOff();
    else if (now - lastTone >= 20) {
#if !HAS_SPEAKER
      beep(120.0f * powf(2.0f, rawCounts / 1024.0f));
#else
      beep(165.0f * powf(2.0f, rawCounts / 1365.0f));     // v9.0.0: three octaves, E3 to E6: lower and rounder on a speaker
#endif
      lastTone = now;
    }
  }
}
