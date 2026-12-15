// The display: 128 x 64 dots, on or off.
//
// Draw with the U8g2 library (github.com/olikraus/u8g2/wiki) between oled.clearBuffer() and
// oled.sendBuffer(), or use the helpers below. y is the line the letters stand on, 0 = top.
#pragma once
#include <U8g2lib.h>
#include "hang_guard.h"

// A different display? Put its U8g2 class here. (For a 0.96" one that is
// U8G2_SSD1306_128X64_NONAME_F_HW_I2C.)
typedef U8G2_SH1106_128X64_NONAME_F_HW_I2C DisplayDriver;

class Display : public DisplayDriver {
public:
  Display() : DisplayDriver(HANDHELD ? U8G2_R2 : U8G2_R0, U8X8_PIN_NONE, PIN_SCL, PIN_SDA) {}
  void sendBuffer() {                         // takes about 25 ms
    JobNote note(JOB_DISPLAY);
    DisplayDriver::sendBuffer();
  }
};
Display oled;
const uint8_t NORMAL_CONTRAST = 0xCF;

const uint8_t* const FONT_BIG    = u8g2_font_ncenB14_tr;
const uint8_t* const FONT_TITLE  = u8g2_font_ncenB10_tr;
const uint8_t* const FONT_BOLD   = u8g2_font_7x13B_tr;
const uint8_t* const FONT_TEXT   = u8g2_font_6x10_tr;        // 21 letters on a line
const uint8_t* const FONT_SMALL  = u8g2_font_5x7_tr;         // 25 letters on a line
const uint8_t* const FONT_NUMBER = u8g2_font_10x20_tr;
const uint8_t* const FONT_DIGITS = u8g2_font_logisoso24_tn;  // very big digits, no letters

// The simulator (tests/sim) sets this to list every text that doesn't fit.
#ifndef SIM_NOTE
#define SIM_NOTE(problem, text)
#endif

void drawCentered(const char* text, int y) {
  oled.drawStr(max((128 - oled.getStrWidth(text)) / 2, 0), y, text);
}
void drawCentered(const char* text, int y, const uint8_t* font) {
  oled.setFont(font);
  drawCentered(text, y);
}

// Picks the biggest of three fonts in which `text` is at most `width` dots wide.
void setFontToFit(const char* text, int width) {
  for (const uint8_t* font : {FONT_TITLE, FONT_BOLD, FONT_TEXT}) {
    oled.setFont(font);
    if (oled.getStrWidth(text) <= width) return;
  }
}
void drawTitle(const char* title, int y) {
  setFontToFit(title, 126);
  drawCentered(title, y);
}

// Splits a text at its spaces into lines of at most `width` dots in the current font.
// Returns how many lines it made.
const int LINE_SIZE = 26;                     // 25 letters and the 0 that ends a text
int wrapText(const char* text, char lines[][LINE_SIZE], int maxLines, int width) {
  const char* rest = text;
  char line[LINE_SIZE] = "";
  int count = 0;
  while (count < maxLines) {
    while (*rest == ' ') rest++;
    if (!*rest) break;
    int fullLength = strcspn(rest, " ");
    int length = min(fullLength, LINE_SIZE - 1);
    char word[LINE_SIZE], longer[2 * LINE_SIZE];
    snprintf(word, sizeof word, "%.*s", length, rest);
    snprintf(longer, sizeof longer, "%s%s%s", line, line[0] ? " " : "", word);

    if (strlen(longer) < LINE_SIZE && oled.getStrWidth(longer) <= width) {
      strcpy(line, longer);                   // the word fits on this line
      rest += fullLength;
    } else if (line[0]) {
      strcpy(lines[count++], line);           // the word starts the next line
      line[0] = 0;
    } else {                                  // a word wider than the screen is cut in two
      while (length > 1 && oled.getStrWidth(word) > width) word[--length] = 0;
      strcpy(lines[count++], word);
      rest += length;
    }
  }
  if (line[0] && count < maxLines) {
    strcpy(lines[count++], line);
    line[0] = 0;
  }
  while (*rest == ' ') rest++;
  if (*rest || line[0]) { SIM_NOTE("text cut", text); }
  return count;
}

// Up to three lines of text below a title, centered.
void drawBody(const char* text) {
  oled.setFont(FONT_TEXT);
  char lines[3][LINE_SIZE];
  int count = wrapText(text, lines, 3, 126);
  int y = count <= 1 ? 46 : count == 2 ? 42 : 38;
  for (int i = 0; i < count; i++) drawCentered(lines[i], y + i * 12);
}

// A whole screen: a title and a short text.
void showMessage(const char* title, const char* text) {
  oled.clearBuffer();
  drawTitle(title, 24);
  drawBody(text);
  oled.sendBuffer();
}

// A bar that fills from left to right as `share` goes from 0 to 1.
void drawProgressBar(int y, float share, int height = 6) {
  int filled = 100 * constrain(share, 0.0f, 1.0f);
  oled.drawFrame(14, y, 100, height);
  if (filled) oled.drawBox(14, y, filled, height);
}
