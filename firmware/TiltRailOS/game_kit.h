// What several games share: the opening card, "hold still to start", 3 - 2 - 1 - GO, and what
// comes after a game.
#pragma once
#include "list_menu.h"

const uint32_t INTRO_MS = 2600;               // how long an opening card stays

// ---- the opening card: the game's name, how to play it, and for how many ----
enum Players : uint8_t { ANY_PLAYERS, ONE_PLAYER, TWO_PLAYERS };
const char* const PLAYERS_TEXT[] = {"", "1 player", "2P: pass the rig"};

void drawPerson(int x, int y) {
  oled.drawDisc(x + 2, y + 2, 2);
  oled.drawBox(x, y + 6, 5, 5);
}
void drawPlayers(Players players, int x, int y) {   // 19 x 11 dots
  if (players == ONE_PLAYER) drawPerson(x + 7, y);
  if (players == TWO_PLAYERS) {                      // two people, and an arrow from one to the other
    drawPerson(x, y);
    drawPerson(x + 14, y);
    oled.drawHLine(x + 6, y + 5, 7);
    oled.drawLine(x + 12, y + 5, x + 10, y + 3);
    oled.drawLine(x + 12, y + 5, x + 10, y + 7);
  }
}

void introCard(const char* title, const char* how, Players players = ANY_PLAYERS) {
  bool footer = players != ANY_PLAYERS;
  oled.clearBuffer();
  drawTitle(title, 14);
  oled.setFont(FONT_TEXT);
  char lines[3][LINE_SIZE];
  int count = wrapText(how, lines, footer ? 2 : 3, 126);
  int y = footer ? (count == 1 ? 34 : 28) : (count == 1 ? 40 : count == 2 ? 34 : 30);
  for (int i = 0; i < count; i++) drawCentered(lines[i], y + i * 12);
  if (footer) {
    oled.setFont(FONT_SMALL);
    int x = (128 - 23 - oled.getStrWidth(PLAYERS_TEXT[players])) / 2;
    drawPlayers(players, x, 52);
    oled.drawStr(x + 23, 61, PLAYERS_TEXT[players]);
  }
  oled.sendBuffer();
}

// ---- "hold still to start" ----
// The ball has to rest for a second, anywhere on the rails. The first 1.5 s don't count, so
// there is time to read the screen.
struct StillBall {
  uint32_t opened = 0, since = 0;             // since 0: no ball
  float place = 0;

  void begin() {
    opened = millis();
    since = 0;
  }
  bool ready(uint32_t now) {
    if (!present) { since = 0; return false; }
    if (!since || fabsf(ballPos - place) > 1.5f || now - opened < 1500) {
      place = ballPos;
      since = now;
    }
    return now - since >= 1000;
  }
  float progress(uint32_t now) const {        // 0 to 1
    return since && now - opened >= 1500 ? min((now - since) / 1000.0f, 1.0f) : 0;
  }
};

// ---- 3 - 2 - 1 - GO! ----
struct Countdown {
  uint32_t start = 0, lastStep = 0;

  void begin(uint32_t now) {
    start = now;
    lastStep = 0;
  }
  int number(uint32_t now) const { return max(3 - (int)((now - start) / 800), 0); }   // 3, 2, 1, 0 = GO!

  // Call it on every tick. True when the game can start.
  bool done(uint32_t now) {
    if (!lastStep || now - lastStep >= 800) {
      lastStep = now;
      int n = number(now);
      cue(n ? CUE_TICK : CUE_GO);
      char digit[2] = {(char)('0' + n), 0};
      oled.clearBuffer();
      if (n) drawCentered(digit, 44, FONT_DIGITS);
      else drawCentered("GO!", 40, FONT_BIG);
      oled.sendBuffer();
    }
    return now - start >= 2800;
  }
};

// ---- after a game ----
// The score, and how to play again. `inverted`: dark letters on a lit screen.
void drawResult(const char* title, int score, const char* detail, bool inverted = false) {
  char digits[12];
  snprintf(digits, sizeof digits, "%d", score);
  oled.clearBuffer();
  if (inverted) {
    oled.drawBox(0, 0, 128, 64);
    oled.setDrawColor(0);
  }
  drawCentered(title, 10, FONT_TEXT);
  drawCentered(digits, 40, FONT_DIGITS);
  drawCentered(detail, 52, FONT_SMALL);
  drawCentered("again: roll onto GREEN", 62);
  oled.setDrawColor(1);
  oled.sendBuffer();
}
const uint32_t RESULT_MS = 60000;             // then back to the games

// A green pad, a little way from the ball. Holding the ball on it starts another round. A ball
// that just stays where it stopped never does.
struct AgainPad {
  static const uint32_t HOLD_MS = 1500;
  float place = CENTER_LED;
  Hold hold;

  void begin() {
    float ball = present ? ballPos : CENTER_LED;
    place = constrain(ball < CENTER_LED ? ball + 12 : ball - 12, 3.0f, LAST_LED - 3.0f);
    hold.reset();
  }
  // Draws the pad. True once the ball has been held on it.
  bool draw(uint32_t now) {
    bool again = hold.at(place, 2.6f, HOLD_MS, now);
    float pulse = 0.5f + 0.5f * sinf(now * 0.006f);
    uint8_t green = (uint8_t)(70 + 70 * pulse + 115 * hold.progress(now));
    fillLeds((int)place - 2, (int)place + 2, ledColor(0, green, green / 10));
    return again;
  }
} againPad;
