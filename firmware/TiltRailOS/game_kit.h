#pragma once

// ---- how a game is played (v8.0.0, tally #9) ----
enum : uint8_t { PS_SOLO, PS_TURNS, PS_LINKED, PS_NONE };
const char* const PS_LINE[] = {"1 player", "2P: pass the rig", "2P: two linked rigs", ""};
// a little person: head and body, 5 x 11 pixels
void drawPerson(int x, int y) { oled.drawDisc(x + 2, y + 2, 2); oled.drawBox(x, y + 6, 5, 5); }
// the play-style icon, in a box 19 wide and 11 high with its top-left corner at (x, y)
void drawStyleIcon(uint8_t ps, int x, int y) {
  if (ps == PS_SOLO) drawPerson(x + 7, y);
  else if (ps == PS_TURNS) {                 // two people and an arrow from one to the other
    drawPerson(x, y); drawPerson(x + 14, y);
    oled.drawHLine(x + 6, y + 5, 7);
    oled.drawLine(x + 12, y + 5, x + 10, y + 3); oled.drawLine(x + 12, y + 5, x + 10, y + 7);
  } else if (ps == PS_LINKED) {              // two rigs with waves between them
    oled.drawBox(x, y + 7, 7, 3); oled.drawBox(x + 12, y + 7, 7, 3);
    oled.drawDisc(x + 3, y + 5, 1); oled.drawDisc(x + 15, y + 5, 1);
    oled.drawPixel(x + 8, y + 3); oled.drawPixel(x + 9, y + 1); oled.drawPixel(x + 10, y + 3);
    oled.drawPixel(x + 9, y + 5);
  }
}

// ---- a game's opening card: its name, how to play in a few words, and the play style ----
void introCard(const char* title, const char* how, uint8_t ps) {
  oled.clearBuffer();
  drawTitle(title, 14);
  oled.setFont(u8g2_font_6x10_tr);
  char ln[3][26]; int n = wrapText(how, ln, ps == PS_NONE ? 3 : 2, 126);
  int y0 = (ps == PS_NONE) ? (n <= 1 ? 40 : n == 2 ? 34 : 30) : (n <= 1 ? 34 : 28);
  for (int k = 0; k < n; k++) drawCentered(ln[k], y0 + k * 12);
  if (ps != PS_NONE) {
    oled.setFont(u8g2_font_5x7_tr);
    int w = oled.getStrWidth(PS_LINE[ps]) + 23;
    int x = (128 - w) / 2;
    drawStyleIcon(ps, x, 52);
    oled.drawStr(x + 23, 61, PS_LINE[ps]);
  }
  oled.sendBuffer();
}

// ---- "again": after a game, a green pad a little way from the ball. Rolling onto it and
// holding starts another round; a ball left where it stopped never restarts one. ----
struct AgainPad { float c = 21; uint32_t holdT0 = 0; };
AgainPad againPad;
void againPlace() {
  float p = present ? ballPos : 21.0f;
  againPad.c = (p < 21.0f) ? p + 12.0f : p - 12.0f;
  if (againPad.c < 3) againPad.c = 3;
  if (againPad.c > NUM_LEDS - 4) againPad.c = NUM_LEDS - 4;
  againPad.holdT0 = 0;
}
// draws the pad into the strip buffer; true once the ball has been held on it
bool againTick(uint32_t now, uint32_t holdMs) {
  bool done = ballStableNear(againPad.c, 2.6f, holdMs, now, againPad.holdT0);
  float fill = againPad.holdT0 ? fminf((float)(now - againPad.holdT0) / holdMs, 1.0f) : 0;
  float pulse = 0.5f + 0.5f * sinf(now * 0.006f);
  float gv = 70.0f + 70.0f * pulse + 115.0f * fill;      // stays clearly green at the low point of the pulse
  uint8_t g = (uint8_t)(gv > 255.0f ? 255.0f : gv);
  fillLeds((int)againPad.c - 2, (int)againPad.c + 2, strip.gamma32(strip.Color(0, g, g / 10)));
  return done;
}
