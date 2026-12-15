#pragma once

// ============================================================================
// ATTRACT MODE (v8.0.0, tally #12) — the main menu with no ball on the rails
// ============================================================================
// Short scenes on the OLED, in random order, each ending on a line that asks for the
// ball; on the strip a dim "ghost ball" rolls about with a fading rainbow trail. Silent.
// It ends the moment a ball touches the rails. The idle timer is untouched: after
// 5 minutes the device sleeps (or shows the charge screen) exactly as before.
// The ghost lights a handful of pixels, where the old no-ball menu lit all 86.
namespace idleScenes {
  const int NSCENE = 5;
  const float SCENE_S[NSCENE] = {5.6f, 5.2f, 5.6f, 5.2f, 6.0f};
  const char* const LINE[NSCENE] = {"put me on the rails!", "ready to roll?", "tilt to play", "roll with me", "drop the ball in!"};
  bool on = false; int scene = -1;
  uint32_t sceneT0, lastOled, lastStrip, nextTilt, nextSpark, sparkT0;
  float gp, gv, ga, sparkP, trail[NUM_LEDS];

  void line(const char* s, int y) { oled.setFont(u8g2_font_6x10_tr); drawCentered(s, y); }

  void sceneDrop(float t) {               // a ball drops onto the rail, bounces, and rolls as the beam tips
    float s = t < 2.2f ? 0 : 0.12f * sinf((t - 2.2f) * 1.9f);
    float X = t < 2.2f ? 0 : 36.0f * sinf((t - 2.2f) * 1.9f - 1.0f) * fminf((t - 2.2f) / 0.8f, 1.0f);
    oled.drawLine(14, (int)(44 - 50 * s), 114, (int)(44 + 50 * s));
    oled.drawLine(14, (int)(45 - 50 * s), 114, (int)(45 + 50 * s));
    float by = 44 + s * X - 8;             // resting on the beam
    int rx = 7, ry = 7;
    if (t < 0.55f) by = -9 + (by + 9) * (t / 0.55f) * (t / 0.55f);
    else if (t < 0.66f) { rx = 8; ry = 5; by += 2; }                 // squash
    else if (t < 1.06f) by -= 10 * sinf(3.1416f * (t - 0.66f) / 0.40f);
    else if (t < 1.30f) by -= 3 * sinf(3.1416f * (t - 1.06f) / 0.24f);
    oled.drawFilledEllipse(64 + (int)X, (int)by, rx, ry);
    if (t > 1.4f) line(LINE[0], 62);
  }
  void scenePeek(float t) {               // the ball pops up from its pocket and looks around
    oled.drawHLine(0, 55, 48); oled.drawHLine(80, 55, 48); oled.drawVLine(48, 55, 9); oled.drawVLine(80, 55, 9);
    float rise = t < 0.8f ? 1 - (1 - t / 0.8f) * (1 - t / 0.8f) : 1;
    if (t > 4.4f) rise = fmaxf(0, 1 - (t - 4.4f) / 0.5f);
    float by = 76 - 40 * rise;
    if (t > 2.8f && t < 3.2f) by -= 7 * sinf(3.1416f * (t - 2.8f) / 0.4f);
    if (t > 3.3f && t < 3.7f) by -= 7 * sinf(3.1416f * (t - 3.3f) / 0.4f);
    int ex = (t > 1.0f && t < 1.8f) ? -3 : (t > 1.8f && t < 2.6f) ? 3 : 0;
    oled.drawDisc(64, (int)by, 11);
    oled.setDrawColor(0);
    oled.drawBox(64 - 6 + ex, (int)by - 4, 3, 3); oled.drawBox(64 + 3 + ex, (int)by - 4, 3, 3);   // eyes
    oled.drawHLine(64 - 3 + ex, (int)by + 4, 7);                                                 // a small smile
    oled.drawBox(49, 56, 31, 8);            // the part of the ball still inside the pocket is hidden
    oled.setDrawColor(1);
    if (t > 0.9f) line(LINE[1], 11);
  }
  void sceneTilt(float t) {               // a see-saw: tip it and the ball follows
    float a = 0.17f * sinf(t * 1.8f);
    float X = 40.0f * sinf(t * 1.8f - 0.9f);
    int dy = (int)(50 * a);
    oled.drawLine(14, 42 - dy, 114, 42 + dy); oled.drawLine(14, 43 - dy, 114, 43 + dy);
    oled.drawTriangle(64, 45, 56, 58, 72, 58);
    oled.drawDisc(64 + (int)X, (int)(42 + a * X - 7), 6);
    int ax = a > 0 ? 8 : 120, ay = 36;      // an arrow at the end that is going down
    oled.drawVLine(ax, ay - 12, 9); oled.drawLine(ax, ay - 3, ax - 3, ay - 6); oled.drawLine(ax, ay - 3, ax + 3, ay - 6);
    line(LINE[2], 11);
  }
  void sceneRun(float t) {                // rails running into the distance, a ball rolling up to the viewer
    oled.drawLine(64, 10, 24, 63); oled.drawLine(64, 10, 104, 63);
    for (int k = 0; k < 6; k++) {
      float d = fmodf(k / 6.0f + t * 0.5f, 1.0f); d = d * d;
      int y = 10 + (int)(53 * d), hw = (int)(40 * d);
      if (hw > 1) oled.drawHLine(64 - hw, y, 2 * hw);
    }
    float u = fminf(t / 3.0f, 1.0f); u = u * u;
    float by = 13 + 22 * u, r = 1 + 13 * u;
    if (t > 3.0f && t < 3.5f) by -= 5 * sinf(3.1416f * (t - 3.0f) / 0.5f);
    oled.setDrawColor(0); oled.drawDisc(64, (int)by, (int)r + 1); oled.setDrawColor(1);
    oled.drawDisc(64, (int)by, (int)r);
    if (t > 3.2f) {
      oled.setDrawColor(0); oled.drawBox(0, 52, 128, 12); oled.setDrawColor(1);
      line(LINE[3], 62);
    }
  }
  void sceneLogo(float t) {               // eight balls drop in and turn into the letters of TiltRail
    static const char* const L[8] = {"T", "i", "l", "t", "R", "a", "i", "l"};
    const int N = 8;
    oled.setFont(u8g2_font_ncenB14_tr);
    int w[N], total = 0;
    for (int i = 0; i < N; i++) { w[i] = oled.getStrWidth(L[i]) + 3; if (w[i] < 9) w[i] = 9; total += w[i]; }
    int x = (128 - total) / 2;
    float fall = t > 4.8f ? 90 * (t - 4.8f) * (t - 4.8f) : 0;
    for (int i = 0; i < N; i++) {
      float ti = 0.3f + 0.27f * i, land = ti + 0.45f;    // the last letter lands at 2.6 s; the word then rests 2 s
      int cx = x + w[i] / 2;
      int ly = 36 + (int)(fall * (1 + 0.16f * i));
      if (t >= land) { if (ly < 82) oled.drawStr(cx - oled.getStrWidth(L[i]) / 2, ly, L[i]); }
      else if (t >= ti) { float k = (t - ti) / 0.45f; oled.drawDisc(cx, (int)(-8 + 37 * k * k), 4); }
      x += w[i];
    }
    if (t > 2.6f && t < 4.8f) line(LINE[4], 58);
  }

  void start(uint32_t now) {
    on = true; scene = -1; sceneT0 = now; lastOled = lastStrip = 0;
    gp = 21; gv = 0; ga = 0; nextTilt = now; nextSpark = now + random(5000, 9000); sparkT0 = 0;
    memset(trail, 0, sizeof trail);
  }
  void stop() { on = false; strip.clear(); strip.show(); }

  void tick(uint32_t now) {
    // ---- the strip: a ghost ball with a rainbow trail ----
    if (now - lastStrip >= 25) {
      float dt = lastStrip ? fminf((now - lastStrip) / 1000.0f, 0.06f) : 0.025f;
      lastStrip = now;
      if (now >= nextTilt) { ga = (float)random(-60, 61); nextTilt = now + random(1200, 2800); }
      gv = (gv + ga * dt) * 0.992f;
      if (gv > 45) gv = 45;
      if (gv < -45) gv = -45;
      gp += gv * dt;
      if (gp < 0) { gp = 0; gv = -gv * 0.35f; ga = fabsf(ga); }
      if (gp > NUM_LEDS - 1) { gp = NUM_LEDS - 1; gv = -gv * 0.35f; ga = -fabsf(ga); }
      if (now >= nextSpark) {             // now and then it "drops in" somewhere new, with a sparkle
        sparkP = gp = (float)random(4, NUM_LEDS - 4); gv = 0; sparkT0 = now;
        nextSpark = now + random(6000, 10000);
      }
      strip.clear();
      for (int i = 0; i < NUM_LEDS; i++) {
        trail[i] *= 0.90f;
        float w = 1.0f - fabsf((float)i - gp) / 1.6f;
        if (w > trail[i]) trail[i] = w;
        if (trail[i] < 0.04f) continue;
        uint16_t hue = (uint16_t)((uint32_t)i * 54613UL / (NUM_LEDS - 1));
        strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, (uint8_t)(170 * trail[i]))));
      }
      if (sparkT0 && now - sparkT0 < 450) {
        float k = 1.0f - (now - sparkT0) / 450.0f;
        glowAt(sparkP, dimColor(0xFFFFFF, k), 2.5f);
      }
      strip.show();
    }

    // ---- the OLED: one scene after another, about 15 frames a second ----
    bool railsOdd = (rails::state == rails::ST_OPEN || rails::state == rails::ST_SENSOR_OFF);
    if (now - lastOled < (railsOdd ? 1000u : 66u)) return;
    lastOled = now;
    if (railsOdd) {                       // no rail module answers: say so instead of asking for the ball
      if (rails::state == rails::ST_OPEN) showMessage("NO RAILS FOUND", "plug in a rail module, or check the R8/R9 jumpers");
      else showMessage("RAIL SENSOR OFF", "rail A's top reads under 2 V");
      return;
    }
    float t = (now - sceneT0) / 1000.0f;
    if (scene < 0 || t >= SCENE_S[scene]) {
      int nx = random(0, NSCENE);
      if (nx == scene) nx = (nx + 1 + random(0, NSCENE - 1)) % NSCENE;
      scene = nx; sceneT0 = now; t = 0;
    }
    oled.clearBuffer();
    switch (scene) {
      case 0: sceneDrop(t); break;
      case 1: scenePeek(t); break;
      case 2: sceneTilt(t); break;
      case 3: sceneRun(t);  break;
      default: sceneLogo(t); break;
    }
    drawBadges();
    oled.sendBuffer();
  }
}
