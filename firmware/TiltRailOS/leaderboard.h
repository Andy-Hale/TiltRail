// The Leaderboard: the best scores of all TiltRails. Roll the ball to change the game.
#pragma once
#include "score_sync.h"

#define SCORES_FILE "https://raw.githubusercontent.com/Andy-Hale/TiltRail-scores/main/docs/scores.json"

namespace leaderboard {
  using scoreSync::BOARDS;
  using scoreSync::BOARD_COUNT;

  const int ROWS = 4;                         // that fit on the display
  struct {
    struct { char tag[4]; int score; } top[ROWS];
    int entries;
    int myRank, myScore;                      // rank 0: this device isn't on the board
  } boards[BOARD_COUNT];

  // "chase.g2":[   is the line before the scores of Lumen Chase on a handheld's rails.
  int boardOfLine(const String& line) {
    for (int i = 0; i < BOARD_COUNT; i++) {
      if (line == String("\"") + BOARDS[i].id + "." + RAILS_NAME + "\":[") return i;
    }
    return -1;
  }

  // The file has one entry on each line, the best one first:
  //   {"tag":"AJH","score":1840,"dev":"0123456789ab","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
  // Returns the number of boards it found.
  int readFile(const String& text) {
    memset(boards, 0, sizeof boards);
    int board = -1, found = 0, lineEnd;
    for (int start = 0; start < (int)text.length(); start = lineEnd + 1) {
      lineEnd = text.indexOf('\n', start);
      if (lineEnd < 0) lineEnd = text.length();
      String line = text.substring(start, lineEnd);
      if (line.startsWith("\"")) {
        board = boardOfLine(line);
        if (board >= 0) found++;
      } else if (line.startsWith("]")) {
        board = -1;
      } else if (board >= 0 && line.startsWith("{\"tag\"")) {
        auto& b = boards[board];
        String tag = jsonValue(line, "tag"), score = jsonValue(line, "score");
        if (!tag.length() || !score.length()) continue;        // a broken line
        if (b.entries < ROWS) {
          strlcpy(b.top[b.entries].tag, tag.c_str(), sizeof b.top[0].tag);
          b.top[b.entries].score = score.toInt();
        }
        b.entries++;
        if (scoreSync::hasKey && jsonValue(line, "dev") == scoreSync::deviceId) {
          b.myRank = b.entries;
          b.myScore = score.toInt();
        }
      }
    }
    return found;
  }

  // ---- the screen ----
  // The boards along the strip, from left to right: Tracer, Summit Putt, Recall, Lava, Lumen Chase,
  // then the six songs. Lumen Chase and Lava are where the ball rests when the Leaderboard opens.
  const uint8_t BOARD_AT[] = {4, 3, 2, 1, 0, 5, 6, 7, 8, 9, 10};
  static_assert(sizeof BOARD_AT == BOARD_COUNT, "one place for each board");
  int placeOf(int board) {
    for (int place = 0; place < BOARD_COUNT; place++) if (BOARD_AT[place] == board) return place;
    return -1;
  }

  enum Phase : uint8_t { LOADING, SHOWING, FAILED };
  Phase phase;
  uint32_t phaseStart, lastFrame;
  int board;                                  // the one on the display, -1 = none yet

  void fail(const char* title, const char* text) {
    phase = FAILED;
    phaseStart = millis();
    showMessage(title, text);
  }

  void drawBoard() {
    const auto& b = boards[board];
    oled.clearBuffer();
    drawCentered(BOARDS[board].title, 9, FONT_TEXT);
    oled.drawHLine(0, 11, 128);
    if (!b.entries) drawCentered("no scores yet", 34);
    for (int row = 0; row < min(b.entries, ROWS); row++) {
      bool mine = row == ROWS - 1 && b.myRank > ROWS;          // further down: it takes the last row
      int rank = mine ? b.myRank : row + 1;
      int score = mine ? b.myScore : b.top[row].score;
      char number[20], text[40];
      if (BOARDS[board].isTime) snprintf(number, sizeof number, "%d.%d s", score / 10, score % 10);
      else snprintf(number, sizeof number, "%d", score);
      snprintf(text, sizeof text, "%c%2d %s %12s", rank == b.myRank ? '>' : ' ', rank,
               mine ? scoreSync::tag : b.top[row].tag, number);
      oled.drawStr(4, 22 + 10 * row, text);
    }
    drawCentered("roll: games   lift: leave", 63, FONT_SMALL);
    oled.sendBuffer();
  }

  void load() {
    String text;
    startLongJob();
    int code = httpsGet(SCORES_FILE, text, 60000);
    endLongJob();
    if (code != 200 || text.indexOf("\"boards\"") < 0) {
      fail("NOT LOADED", "no answer. try again later");
      return;
    }
    readFile(text);
    phase = SHOWING;
  }

  void tickShowing(uint32_t now) {
    int before = board;
    if (present) board = BOARD_AT[itemUnderBall(placeOf(board), BOARD_COUNT)];
    if (board < 0) board = 0;
    if (board != before) {
      if (before >= 0) cue(CUE_HOVER);
      drawBoard();
    }
    if (!every(25, lastFrame, now)) return;
    strip.clear();
    for (int place = 0; place < BOARD_COUNT; place++) {
      int here = BOARD_AT[place];
      LedRange leds = itemLeds(place, BOARD_COUNT);
      uint32_t color = here == board ? 0x00C8C8 : boards[here].entries ? 0x004878 : 0x3A3A3A;
      fillLeds(leds.first, place < BOARD_COUNT - 1 ? leds.last - 1 : leds.last, strip.gamma32(color));
    }
    ballGlow(0xFFFFFF, 1.2f);
    strip.show();
  }

  void enter() {
    phase = LOADING;
    board = -1;
    if (wifiConnected()) showMessage("LEADERBOARD", "loading the scores");
    else fail("NO WIFI", "run WiFi Setup first");
  }

  void tick(uint32_t now) {
    switch (phase) {
      case LOADING: if (!tunePlaying()) load(); break;
      case SHOWING: tickShowing(now); break;
      case FAILED:  if (now - phaseStart >= 3500) goScreen(MAIN_MENU); break;
    }
  }
}

const Screen LEADERBOARD = {"Leaderboard", leaderboard::enter, leaderboard::tick};
