#pragma once

// ============================================================================
// SCREENS / dispatcher
// ============================================================================
enum Screen { SCR_MENU, SCR_GAMES, SCR_CHASE, SCR_LAVA, SCR_TRACER, SCR_MUSIC,
              SCR_SUMMIT, SCR_DRAW, SCR_RAINBOW, SCR_SETTINGS, SCR_BRIGHT, SCR_VOLUME,
              SCR_TOOLS, SCR_CAL, SCR_RAILCHECK, SCR_METER, SCR_RESET, SCR_CONFIRM,
              SCR_NAME, SCR_NAMETYPE, SCR_WIFI, SCR_UPDATE, SCR_ABOUT, SCR_CHARGE,
              SCR_RECALL, SCR_ONLINE, SCR_REAR,                       // v9.0.0
              SCR_NETSTAT,                                            // v9.0.1
              SCR_SYNC, SCR_BOARD,                                    // v9.1.0
              SCR_DEVICE,                                             // v9.2.0
              SCR_NOTE, SCR_COUNT };
Screen scr = SCR_MENU;
bool scrEntered = false;            // set false on transitions; screens init on first tick
// (int parameter on purpose: the IDE auto-prototypes functions at the top of the
//  file, before the enum exists — a user-defined type here breaks compilation)
// ---- THE universal exit: ball absent this long -> back to main menu.
// v7.2.4: 4s, from play-testing — "if the ball fell off, you already lost." Snappy quit
// beats stray-ball mercy.
// v8.0.0: a screen that expects the rig to change hands sets absentHoldUntil, and the
// exit waits until then. Changing screen clears it.
const uint32_t ABSENT_EXIT_MS = 4000;
uint8_t offEndCount = 0; bool askedToRecalibrate = false;   // readings past an end stop (see driftWatch)
uint32_t ballOffSince = 0, ballMayBeOffUntil = 0;
void (*onLeave)() = nullptr;        // a screen with something to put back sets this when it opens
void goScreen(int s) {
  if (onLeave) { void (*tidyUp)() = onLeave; onLeave = nullptr; tidyUp(); }
  scr = (Screen)s; scrEntered = false; ballMayBeOffUntil = 0;
  strip.setRearMode(settings.rearStripOff ? LedStrips::REAR_OFF : LedStrips::REAR_MIRROR);   // v9.0.0: a game's own rear picture ends with its screen
  strip.clear();
  if (bus5V) strip.show();
}

// ---- a message that goes away by itself ----
namespace note {
  int nextScr; uint32_t t0, showMs;
  void show(const char* title, const char* text, uint32_t ms, int next) {
    goScreen(SCR_NOTE);
    showMessage(title, text);
    nextScr = next; showMs = ms; t0 = millis();
  }
  void tick(uint32_t now) { if (now - t0 >= showMs) goScreen(nextScr); }
}
