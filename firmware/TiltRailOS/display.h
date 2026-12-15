#pragma once

// ---- display: pick ONE (clock IO16, data IO15) ----
// typedef U8G2_SSD1306_128X64_NONAME_F_HW_I2C OledBase;  // 0.96" SSD1306
typedef U8G2_SH1106_128X64_NONAME_F_HW_I2C OledBase;       // 1.3" SH1106 (yours)
// v7.5.2: the same display, with sendBuffer() marking the hang guard's breadcrumb
class TiltRailOled : public OledBase {
public:
#if HANDHELD
  TiltRailOled() : OledBase(U8G2_R2, U8X8_PIN_NONE, 16, 15) {}   // v7.5.3: pins-down OLED (G2, E2), picture turned 180 degrees
#else
  TiltRailOled() : OledBase(U8G2_R0, U8X8_PIN_NONE, 16, 15) {}
#endif
  void sendBuffer() { uint8_t k = currentJob; currentJob = JOB_DISPLAY; OledBase::sendBuffer(); currentJob = k; }
};
TiltRailOled oled;

// ============================================================================
// OLED helpers
// ============================================================================
// v8.0.0: text that always fits. The screen is 128 pixels wide: 21 characters of the
// 6x10 font. Messages longer than that are wrapped at spaces, never left to run off.
// Screen text is plain ASCII only: the "_tr" fonts hold nothing else.
const uint8_t OLED_CONTRAST = 0xCF;          // U8g2's own setting for this display
void drawCentered(const char* s, int y) {
  int w = oled.getStrWidth(s);
  oled.drawStr(w >= 128 ? 0 : (128 - w) / 2, y, s);
}
// Break s into lines no wider than maxW pixels in the current font. Returns how many
// lines (at most maxLines); a single word wider than the screen is cut.
int wrapText(const char* s, char out[][26], int maxLines, int maxW) {
  int n = 0; char line[26] = "";
  const char* p = s;
  while (*p && n < maxLines) {
    while (*p == ' ') p++;
    if (!*p) break;
    const char* e = p; while (*e && *e != ' ') e++;
    int wl = (int)(e - p); if (wl > 25) wl = 25;
    char word[26]; memcpy(word, p, wl); word[wl] = 0;
    char trial[54];
    if (line[0]) snprintf(trial, sizeof trial, "%s %s", line, word);
    else snprintf(trial, sizeof trial, "%s", word);
    if (strlen(trial) <= 25 && oled.getStrWidth(trial) <= maxW) { strcpy(line, trial); p = e; }
    else if (line[0]) { strcpy(out[n++], line); line[0] = 0; }      // this word starts the next line
    else {                                                          // one word, too wide: cut it
      while (wl > 1 && oled.getStrWidth(word) > maxW) word[--wl] = 0;
      strcpy(out[n++], word); p += wl;
    }
  }
  if (line[0] && n < maxLines) { strcpy(out[n++], line); line[0] = 0; }
  while (*p == ' ') p++;
  if (*p || line[0]) { SIM_NOTE("text cut", s); }
  return n;
}
// A title in the bold font, or in a narrower bold one when it is too wide.
void drawTitle(const char* a, int y) {
  oled.setFont(u8g2_font_ncenB10_tr);
  if (oled.getStrWidth(a) > 126) oled.setFont(u8g2_font_7x13B_tr);
  if (oled.getStrWidth(a) > 126) oled.setFont(u8g2_font_6x10_tr);
  drawCentered(a, y);
}
// Up to 3 centered lines of body text, wrapped, laid out below a title.
void drawBody(const char* b) {
  oled.setFont(u8g2_font_6x10_tr);
  char ln[3][26]; int n = wrapText(b, ln, 3, 126);
  int y0 = n <= 1 ? 46 : n == 2 ? 42 : 38;
  for (int k = 0; k < n; k++) drawCentered(ln[k], y0 + k * 12);
}
void showMessage(const char* a, const char* b) {
  oled.clearBuffer();
  drawTitle(a, 24);
  drawBody(b);
  oled.sendBuffer();
}
