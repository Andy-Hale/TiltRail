// Screens: a menu, a game, a message. One is open at a time, and has the display, the LED
// strips and the ball to itself.
//
// To make one, write its functions, name them in a `const Screen`, and open it with goScreen().
// game_rainbow_play.h is the shortest example.
#pragma once
#include "display.h"
#include "rail_calibration.h"

struct Screen {
  const char* name;                           // up to 15 letters. A game's name is also its line in the menu
  void (*enter)() = nullptr;                  // runs once, when the screen opens
  void (*tick)(uint32_t now) = nullptr;       // needed. Runs 500 times a second while it is open. now = millis()
  void (*leave)() = nullptr;                  // runs once, when another screen opens
  bool staysAwake = false;                    // true: the device doesn't fall asleep while it is open
};

// These are opened from files that come before their own.
extern const Screen MAIN_MENU, GAMES_MENU, ONLINE_MENU, DEVICE_MENU, TOOLS_MENU, CHARGE_SCREEN, SCORE_SYNC;

const Screen* screen = &MAIN_MENU;            // the open one
bool entered = false;                         // has its enter() run?
bool isOpen(const Screen& s) { return screen == &s; }

// Without the ball for 4 seconds, any screen gives way to the main menu. A screen that can do
// without the ball for longer sets `ballMayBeOffUntil`, for example in its enter().
const uint32_t BALL_OFF_EXIT_MS = 4000;
const uint32_t FOREVER = 0xFFFFFFFF;
uint32_t ballMayBeOffUntil = 0;
uint32_t ballOffSince = 0;                    // 0: the ball is on the rails

void goScreen(const Screen& next) {
  if (entered && screen->leave) screen->leave();
  screen = &next;
  entered = false;
  snprintf(currentScreen, sizeof currentScreen, "%s", next.name);
  ballMayBeOffUntil = 0;
  applyRearStrip();                           // a game's own picture on the rear strip ends with the game
  strip.clear();
  if (bus5V) strip.show();
}

void restartList();                           // in list_menu.h

// loop() calls this on every pass.
void runScreen(uint32_t now) {
  bool mayStay = now < ballMayBeOffUntil || isOpen(MAIN_MENU) || !entered;      // (enter() may set ballMayBeOffUntil)
  if (present) ballOffSince = 0;
  else if (!ballOffSince) ballOffSince = now;
  else if (now - ballOffSince >= BALL_OFF_EXIT_MS && !mayStay) {
    ballOffSince = 0;
    silence();
    cue(CUE_BACK);
    goScreen(MAIN_MENU);
  }
  while (!entered) {                          // (an enter() may open yet another screen)
    entered = true;
    restartList();
    if (screen->enter) screen->enter();
    now = millis();                           // enter() can take a while
  }
  screen->tick(now);
}

// True once every `ms` milliseconds. Drawing takes time, so a tick() draws only now and then:
//   static uint32_t lastFrame;
//   if (every(25, lastFrame, now)) { strip.clear(); ... strip.show(); }
bool every(uint32_t ms, uint32_t& last, uint32_t now) {
  if (now - last < ms) return false;
  last = now;
  return true;
}

// ---- a message that closes by itself ----
namespace message {
  const Screen* next;
  uint32_t closeAt;
  void tick(uint32_t now) { if (now >= closeAt) goScreen(*next); }
}
const Screen MESSAGE = {"message", nullptr, message::tick};

void showMessage(const char* title, const char* text, uint32_t ms, const Screen& next) {
  goScreen(MESSAGE);
  showMessage(title, text);
  message::next = &next;
  message::closeAt = millis() + ms;
}
