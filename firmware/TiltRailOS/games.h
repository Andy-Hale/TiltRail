// The games, in the order of the Games menu.
//
// To add one: write its file (game_rainbow_play.h is the shortest example), include it here and
// give it a line in GAMES. The first four are on the menu's first page, from left to right, and the
// others on "More Games". menus.h tells how the order of a menu is chosen.
#pragma once
#include "game_lumen_chase.h"
#include "game_lava.h"
#include "game_recall.h"
#include "game_summit_putt.h"
#include "game_music.h"
#include "game_tracer.h"
#include "game_quick_draw.h"
#include "game_rainbow_play.h"

struct Game {
  const Screen& screen;
  Players players;                            // how many play it, for the menu
  void (*eraseBest)();                        // for Reset Scores. nullptr: it has no best score
};

const Game GAMES[] = {
  {LUMEN_CHASE,  ONE_PLAYER,  lumenChase::eraseBest},
  {LAVA,         ONE_PLAYER,  lava::eraseBest},
  {RECALL,       ONE_PLAYER,  recall::eraseBest},
  {SUMMIT_PUTT,  ONE_PLAYER,  summitPutt::eraseBest},
  {QUICK_DRAW,   TWO_PLAYERS, nullptr},
  {TRACER,       TWO_PLAYERS, tracer::eraseBest},
  {MUSIC,        ONE_PLAYER,  music::eraseBests},
  {RAINBOW_PLAY, ANY_PLAYERS, nullptr},            // under the ball when "More Games" opens
};
const int GAME_COUNT = sizeof GAMES / sizeof GAMES[0];

void eraseAllBests() {
  for (const Game& game : GAMES) if (game.eraseBest) game.eraseBest();
}
