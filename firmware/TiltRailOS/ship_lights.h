// The light show of Ship Mode. It uses up the battery's extra charge in a few hours and looks good
// doing it: four slow scenes take turns, five minutes each. The colors show how far it has come. They
// begin warm and lively, and end in a deep and slow blue, like an evening.
//
// Every frame takes the same current, whatever it shows, so the battery drains evenly.
#pragma once
#include "leds.h"

namespace shipLights {
  const float AMPS = 0.62f;                   // both strips. With the 0.9 mA each LED takes anyway it's 0.7 A
  const uint32_t SCENE_MS = 5 * 60 * 1000;
  const uint32_t FADE_MS = 10 * 1000;

  struct Light { float red, green, blue; };   // in any unit: draw() scales the whole picture

  Light mix(const Light& a, const Light& b, float share) {
    return {a.red + (b.red - a.red) * share, a.green + (b.green - a.green) * share, a.blue + (b.blue - a.blue) * share};
  }
  // Goes from 0 to 1 and back once in every turn.
  float wave(float turns) { return 0.5f + 0.5f * sinf(2 * (float)PI * turns); }

  // ---- the scenes: the color at x (0 = left end, 1 = right end) after t seconds ----
  Light ember(float x, float t) {             // a warm glow that breathes along the rail
    float glow = 0.2f + 0.8f * wave(0.8f * x + t / 23) * wave(1.7f * x - t / 31);
    return {glow, 0.3f * glow * glow, 0};
  }
  Light aurora(float x, float t) {            // green, teal and violet waves
    float green = wave(1.3f * x + t / 29), teal = wave(0.9f * x - t / 37), violet = wave(1.6f * x - t / 47);
    green *= green;
    teal *= teal;
    violet *= violet;
    return {0.5f * violet, 0.05f + green + 0.4f * teal, 0.08f + 0.6f * teal + violet};
  }
  Light drift(float x, float t) {             // a rainbow that moves very slowly
    uint32_t color = strip.ColorHSV((uint16_t)(int)((0.8f * x - t / 200) * 65536));
    return {(float)(color >> 16 & 0xFF), (float)(color >> 8 & 0xFF), (float)(color & 0xFF)};
  }
  Light tide(float x, float t) {              // a blue swell that rolls from end to end
    float middle = 1.3f * wave(t / 40) - 0.15f;
    float swell = expf(-16 * (x - middle) * (x - middle));
    return {0, 0.1f + 0.35f * swell, 0.25f + swell};
  }
  Light (*const SCENES[])(float x, float t) = {ember, aurora, drift, tide};
  const int SCENE_COUNT = 4;

  uint32_t started, lastDrawn;
  float showTime;                             // in seconds. It runs slower toward the end
  float evening;                              // the progress, without its steps of one percent

  void start(uint32_t now) {
    started = lastDrawn = now;
    showTime = evening = 0;
  }

  // Call it about 30 times a second. `progress` goes from 0 to 1 during the drain.
  void draw(uint32_t now, float progress) {
    evening += 0.002f * (progress - evening);
    showTime += (now - lastDrawn) / 1000.0f * (1 - 0.65f * evening);
    lastDrawn = now;
    uint32_t ms = now - started;
    int scene = ms / SCENE_MS % SCENE_COUNT, sceneBefore = (scene + SCENE_COUNT - 1) % SCENE_COUNT;
    float fade = ms < SCENE_MS ? 1 : min(ms % SCENE_MS / (float)FADE_MS, 1.0f);
    float warm = max(1 - 2.5f * evening, 0.0f);                // at first: less green and blue
    float night = 0.85f * max((evening - 0.4f) / 0.6f, 0.0f);  // later: more and more blue and violet

    Light picture[NUM_LEDS];
    float total = 0;
    for (int i = 0; i < NUM_LEDS; i++) {
      float x = (float)i / LAST_LED;
      Light c = SCENES[scene](x, showTime);
      if (fade < 1) c = mix(SCENES[sceneBefore](x, showTime), c, fade);
      c.green *= 1 - 0.15f * warm;
      c.blue *= 1 - 0.5f * warm;
      float sum = c.red + c.green + c.blue, violet = 0.4f * wave(0.6f * x + showTime / 53);
      c = mix(c, {violet * sum, 0, (1 - violet) * sum}, night);
      picture[i] = c;
      total += c.red + c.green + c.blue;
    }

    float scale = AMPS / 2 / AMPS_PER_LEVEL / total;
    auto level = [scale](float light) { return (uint8_t)min(light * scale + 0.5f, 255.0f); };
    strip.setBrightness(255);                 // the user's setting doesn't count here
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.Color(level(picture[i].red), level(picture[i].green), level(picture[i].blue));
      strip.setPixelColor(i, color);
      strip.setRearPixelColor(LAST_LED - i, color);              // the rear strip runs the other way
    }
    strip.show();
  }

  // The last seconds: the light draws in from both ends and goes out. `share` goes from 0 to 1.
  void drawEnding(float share) {
    float reach = (1 - share) * NUM_LEDS / 2;
    float level = min(5 * (1 - share), 1.0f);
    strip.setBrightness(255);
    for (int i = 0; i < NUM_LEDS; i++) {
      float inside = constrain(reach - fabsf(i - CENTER_LED) + 1, 0.0f, 1.0f) * level;
      uint32_t color = strip.Color((uint8_t)(25 * inside), 0, (uint8_t)(70 * inside));
      strip.setPixelColor(i, color);
      strip.setRearPixelColor(i, color);
    }
    strip.show();
  }
}
