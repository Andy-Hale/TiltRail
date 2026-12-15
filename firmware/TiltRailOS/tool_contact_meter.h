#pragma once

// ============================================================================
// APP: CONTACT METER (v8.1.0) - the contact score, live. Roll the ball end to end and
// watch the number: it covers the last 3 seconds the ball was rolling. The ball's light
// is green, amber or red by the last quarter second. Lift the ball to leave.
// ============================================================================
namespace contactMeter {
  const int BUCKETS = 12;                       // 12 x 250 ms
  uint32_t bN[BUCKETS], bBad[BUCKETS]; int bi; uint32_t s0, b0, lastBucket, lastFrame, lastOled;
  float shown; bool any;
  void enter() {
    memset(bN, 0, sizeof bN); memset(bBad, 0, sizeof bBad); bi = 0;
    s0 = rollSamples; b0 = rollBad; lastBucket = millis(); lastFrame = lastOled = 0; shown = 100.0f; any = false;
    showMessage("CONTACT METER", "roll the ball end to end");
  }
  void tick(uint32_t now) {
    if (now - lastBucket >= 250) {
      lastBucket = now;
      uint32_t n = rollSamples - s0, bad = rollBad - b0; s0 = rollSamples; b0 = rollBad;
      if (n >= 50) { bN[bi] = n; bBad[bi] = bad; bi = (bi + 1) % BUCKETS; any = true; }   // only time spent rolling counts
      uint32_t tn = 0, tb = 0;
      for (int k = 0; k < BUCKETS; k++) { tn += bN[k]; tb += bBad[k]; }
      shown = contactScore(tn, tb);
    }
    if (now - lastFrame >= 25) {
      lastFrame = now;
      int last = (bi + BUCKETS - 1) % BUCKETS;
      float q = contactScore(bN[last], bBad[last]);
      strip.clear();
      ballGlow(!any ? 0xFFFFFF : q >= CONTACT_GOOD ? 0x00FF30 : q >= CONTACT_FAIR ? 0xFFA000 : 0xFF0000, 2.2f);
      strip.show();
    }
    if (now - lastOled >= 250) {
      lastOled = now;
      oled.clearBuffer();
      oled.setFont(u8g2_font_6x10_tr); drawCentered("CONTACT METER", 10);
      if (!any) { drawCentered("roll the ball", 28); drawCentered("end to end", 40); }
      else {
        oled.setFont(u8g2_font_logisoso24_tn);
        char num[8]; snprintf(num, sizeof num, "%d", (int)(shown + 0.5f));
        int w = oled.getStrWidth(num);
        oled.drawStr((128 - w - 12) / 2, 38, num);
        oled.setFont(u8g2_font_ncenB10_tr); oled.drawStr((128 - w - 12) / 2 + w + 2, 38, "%");
        oled.setFont(u8g2_font_6x10_tr);
        drawCentered(shown >= CONTACT_GOOD ? "clean" : shown >= CONTACT_FAIR ? "fair: wipe soon" : "wipe rails and ball", 50);
      }
      oled.setFont(u8g2_font_5x7_tr); drawCentered("lift the ball to leave", 62);
      oled.sendBuffer();
    }
  }
}
