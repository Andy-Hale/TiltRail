#pragma once

// ---- generic list menu (position hovers, dwell selects). Returns -1 until pick.
// v8.0.0:
//   - A ball left of the first item takes the first item, as one right of the last
//     always took the last (the left end used to answer "move the ball").
//   - When a menu opens with the ball already resting on an item, that item waits
//     MENU_GRACE_MS before its dwell starts, unless the ball moves first. A menu no
//     longer picks whatever happens to be under a ball nobody has moved yet.
//   - A screen can add an icon beside the hovered item (menuIcon) and a line of its own
//     in place of the title (menuTop), and can shorten the dwell (menuDwellMs).
const uint32_t MENU_DWELL_MS = 3000;        // long enough to actually READ the hovered item first (v9.2.0: 3.0 s, it was 2.5 s)
const uint32_t MENU_GRACE_MS = 1200;
// v8.1.0: an item left for another item for less than MENU_KEEP_MS keeps its dwell: coming
// back carries on from where it stopped. (On rails that need a wipe the reading flicks to
// the next item for a moment; each flick used to send the dwell bar back to zero.)
// Lifting the ball still starts the dwell again: "no ball" already means 250 ms without
// contact, and the 5-tap way into Calibrate must not add up to a menu pick.
const uint32_t MENU_KEEP_MS = 700;
const uint32_t MENU_KEEP_MIN_MS = 200;      // a dwell shorter than this is not worth keeping
typedef void (*MenuIconFn)(int item, int x, int y);      // draws up to 19 x 11 pixels at (x, y)
typedef const char* (*MenuTopFn)(int item);              // nullptr or "" keeps the title
MenuIconFn menuIcon = nullptr;
MenuTopFn  menuTop  = nullptr;
uint32_t   menuDwellMs = MENU_DWELL_MS;
struct ListState { int hover = -1; uint32_t dwellT0 = 0, graceUntil = 0; float entryP = 0; bool fresh = true;
                   int keepItem = -1; uint32_t keepMs = 0, keepUntil = 0; } ls;
void restartList() {
  ls.hover = -1; ls.dwellT0 = 0; ls.graceUntil = 0; ls.fresh = true; ls.keepItem = -1;
  menuIcon = nullptr; menuTop = nullptr; menuDwellMs = MENU_DWELL_MS;
}

// Menu hover with hysteresis (Schmitt behavior, no flicker at a boundary): to move to the
// next item the smoothed position has to go MENU_HYST_LEDS past the boundary.
// v8.0.0: this was 0.30 of a segment (1.8 LEDs in a 7-item menu), so a ball resting on a
// segment's lit LEDs, a little short of its middle, could still select the item before it.
const float MENU_HYST_LEDS = 0.8f;
int hoverWithHyst(int cur, float span, int count) {
  if (!present) return -1;
  // v9.0.0: an item's edges are the edges of its lit LED segment (menuSegment), not the
  // unrounded i * span. With 8 items the two differed by up to 0.9 LED, so the item shown
  // could be the neighbor of the segment under the ball.
  int raw = 0;
  for (int i = 1; i < count; i++) if (menuPos >= (float)((int)(i * span)) - 0.5f) raw = i;
  if (cur < 0 || raw == cur) return raw;
  if (abs(raw - cur) >= 2) return raw;                    // deliberate jump: accept
  float hyst = MENU_HYST_LEDS;
  if (hyst > 0.30f * span) hyst = 0.30f * span;
  if (raw > cur && menuPos - ((float)((int)((cur + 1) * span)) - 0.5f) < hyst) return cur;
  if (raw < cur && ((float)((int)(cur * span)) - 0.5f) - menuPos < hyst) return cur;
  return raw;
}

// one item's LED segment: first and last LED
void itemLeds(int it, int count, int& a, int& b) {
  float span = (float)NUM_LEDS / count;
  a = (int)(it * span); b = (int)((it + 1) * span) - 1;
  if (it == count - 1) b = NUM_LEDS - 1;
}

// A menu neighbor's name, shortened to fit maxW pixels in the current font.
static void menuFit(const char* src, char* out, size_t cap, int maxW) {
  snprintf(out, cap, "%s", src);
  if (oled.getStrWidth(out) <= maxW) return;
  int n = strlen(out);
  while (n > 1) {
    n--;
    if (n + 3 > (int)cap) continue;
    out[n] = '.'; out[n + 1] = '.'; out[n + 2] = 0;
    if (oled.getStrWidth(out) <= maxW) return;
  }
}
int listMenu(uint32_t now, const char* title, const char* const* items, int count) {
  float span = (float)NUM_LEDS / count;
  if (ls.fresh) {
    ls.fresh = false;
    if (present) { ls.graceUntil = now + MENU_GRACE_MS; ls.entryP = menuPos; }
  }
  int hover = hoverWithHyst(ls.hover, span, count);

  bool hoverChanged = (hover != ls.hover);
  if (hoverChanged) {
    bool first = (ls.hover < 0 && ls.graceUntil);
    int left = ls.hover;                                                   // the item being left, if any
    uint32_t had = (left >= 0 && !ls.graceUntil && ls.dwellT0) ? now - ls.dwellT0 : 0;
    ls.hover = hover; ls.dwellT0 = now;
    if (!first) ls.graceUntil = 0;
    if (hover < 0) ls.keepItem = -1;                                        // the ball was lifted: nothing is kept
    else if (hover == ls.keepItem && now <= ls.keepUntil) {                 // v8.1.0: back in time - carry on
      ls.dwellT0 = now - ls.keepMs; ls.keepItem = -1;
    } else if (left >= 0 && had >= MENU_KEEP_MIN_MS) {
      ls.keepItem = left; ls.keepMs = had; ls.keepUntil = now + MENU_KEEP_MS;
    }
    if (hover >= 0) cueRate(CUE_HOVER, 0.84f + 0.045f * hover, 500 + hover * 60, 18);
  }
  if (ls.graceUntil) {
    if (!present || fabsf(menuPos - ls.entryP) > 1.0f) { ls.graceUntil = 0; ls.dwellT0 = now; }
    else if (now >= ls.graceUntil) { ls.dwellT0 = ls.graceUntil; ls.graceUntil = 0; }
  }
  float frac = (hover >= 0 && present && !ls.graceUntil) ? (float)(now - ls.dwellT0) / menuDwellMs : 0;

  // render throttles (input logic above runs every tick; drawing must not)
  static uint32_t lastStripM = 0, lastOledM = 0;
  bool doStrip = (now - lastStripM >= 25);
  bool doOled  = hoverChanged || (now - lastOledM >= 120);
  if (doStrip) lastStripM = now;
  if (doOled)  lastOledM = now;

  if (doStrip) {
    // LEDs: item segments, hovered glows with dwell fill
    strip.clear();
    for (int it = 0; it < count; it++) {
      int a, b; itemLeds(it, count, a, b);
      uint16_t hue = (uint16_t)((uint32_t)it * 54613UL / (count > 1 ? count - 1 : 1));
      // v8.0.0: the other items were 25, which gamma and the brightness scale turned into 0
      // (black) at every brightness setting. 80 gives 1 at Night .. 6 at Blazing, and the
      // hovered item starts at 170 so it stands out from them even at Night (3 against 1).
      uint8_t v = (it == hover) ? (uint8_t)(170 + 85 * (frac > 1 ? 1 : frac)) : 80;
      for (int i = a; i <= b; i++) strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, v)));
    }
    strip.show();
  }

  if (doOled) {
    // OLED: title (or the screen's own line) + hovered item + neighbors
    oled.clearBuffer();
    const char* top = (hover >= 0 && menuTop) ? menuTop(hover) : nullptr;
    if (!top || !top[0]) top = title;
    oled.setFont(u8g2_font_6x10_tr);
    if (oled.getStrWidth(top) > 126) oled.setFont(u8g2_font_5x7_tr);
    drawCentered(top, 10);
    if (hover >= 0) {
      const char* name = items[hover];
      bool icon = (menuIcon != nullptr);
      int room = icon ? 126 - 23 : 126;
      oled.setFont(u8g2_font_ncenB10_tr);
      if (oled.getStrWidth(name) > room) oled.setFont(u8g2_font_7x13B_tr);
      if (oled.getStrWidth(name) > room) oled.setFont(u8g2_font_6x10_tr);
      int w = oled.getStrWidth(name) + (icon ? 23 : 0);
      int x = (128 - w) / 2; if (x < 0) x = 0;
      if (icon) { menuIcon(hover, x, 23); x += 23; }
      oled.drawStr(x, 34, name);
      oled.setFont(u8g2_font_5x7_tr);
      // the two neighbors share the row; a long name borrows room a short one leaves,
      // and a name that still does not fit is cut at a whole letter and ends in ".."
      const char* lf = hover > 0 ? items[hover - 1] : "";
      const char* rt = hover < count - 1 ? items[hover + 1] : "";
      int lw = oled.getStrWidth(lf), rw = oled.getStrWidth(rt);
      int lmax = 116 - rw, rmax = 116 - lw;
      if (lmax < 58) lmax = 58;
      if (rmax < 58) rmax = 58;
      char nb[26];
      if (lf[0]) { menuFit(lf, nb, sizeof nb, lmax); oled.drawStr(2, 50, nb); }
      if (rt[0]) { menuFit(rt, nb, sizeof nb, rmax); oled.drawStr(126 - oled.getStrWidth(nb), 50, nb); }
      if (frac > 0.05f) {
        oled.drawFrame(14, 56, 100, 6);
        oled.drawBox(14, 56, (int)(100 * (frac > 1 ? 1 : frac)), 6);
      }
    } else {
      oled.setFont(u8g2_font_ncenB10_tr);
      drawCentered("place the ball", 34);
    }
    oled.sendBuffer();
  }

  if (hover >= 0 && present && frac >= 1.0f) { jingleUp(); int picked = hover; restartList(); return picked; }
  return -1;
}
