#pragma once

// ============================================================================
// MENUS, SETTINGS + small screens
// ============================================================================
// v8.0.0 (tally #10): the main menu is four wide items. Calibrate and Rail Check live in
// Settings > Tools with Reset Scores, one level further from small hands. No list has
// more than 7 items, so every item's LED segment stays wider than the ball (4.2 LEDs).
// v9.2.0: NO LIST HAS MORE THAN 6 ITEMS (7.2 LEDs each). Longer lists are split in two pages.
const char* MENU_ITEMS[]  = {"Games", "Leaderboard", "Settings", "About"};
const int N_GAMES = 6, N_GAMES2 = 5;
const char* GAMES_ITEMS[]  = {"Lumen Chase", "Lava", "Recall", "Summit Putt", "More Games", "< Back"};
const char* GAMES2_ITEMS[] = {"Music", "Tracer", "Quick Draw", "Rainbow Play", "< Back"};
const uint8_t GAME_STYLE[]  = {PS_SOLO, PS_SOLO, PS_SOLO, PS_SOLO, PS_NONE, PS_NONE};
const uint8_t GAME2_STYLE[] = {PS_SOLO, PS_TURNS, PS_TURNS, PS_NONE, PS_NONE};
uint8_t gamesPage = 0;                   // 0 = Games, 1 = More Games. A game that ends comes back to its own page
const char* SET_ITEMS[]   = {"Brightness", "Volume", "Online", "Device", "Tools", "< Back"};
const char* ONLINE_ITEMS[] = {"WiFi Setup", "WiFi Status", "Check Update", "Score Sync", "< Back"};   // v9.0.1: WiFi Status. v9.1.0: Score Sync
const char* DEVICE_ITEMS[] = {"Device Name", "Rear Strip", "< Back"};   // v9.2.0
const char* REAR_ITEMS[]  = {"Mirror", "Off"};
const char* TOOLS_ITEMS[] = {"Calibrate", "Rail Check", "Contact Meter", "Undo Calibrate", "Reset Scores", "< Back"};   // v8.1.0: 6 items
const char* RESET_ITEMS[]  = {"Lumen Chase", "Lava", "Recall", "Summit Putt", "More", "< Back"};
const char* RESET2_ITEMS[] = {"Music", "Tracer", "All games", "< Back"};
const int8_t RESET_ARG[]  = {0, 1, 5, 4};        // the item's number for resetScores()
const int8_t RESET2_ARG[] = {3, 2, 6};
uint8_t resetPage = 0;
const char* BR_ITEMS[]    = {"Night", "Dim", "Low", "Medium", "High", "Blazing"};
const uint8_t BR_VALS[]   = {10, 20, 40, 60, 100, 160};      // "Blazing" is held to BRIGHT_MAX by clampBright()
const char* VOL_ITEMS[]   = {"Mute", "Whisper", "Quiet", "Normal", "Loud"};
const char* NAME_ITEMS[]  = {"Random Name", "Type Custom", "Keep Current", "< Back"};
// v9.2.0: the rule, checked by the compiler. (Music's song lists and the name entry's lists are declared with their sizes.)
const int MENU_MAX_ITEMS = 6;
#define MENU_FITS(a) static_assert(sizeof(a) / sizeof(a[0]) <= MENU_MAX_ITEMS, #a " has more than 6 items")
MENU_FITS(MENU_ITEMS); MENU_FITS(GAMES_ITEMS); MENU_FITS(GAMES2_ITEMS); MENU_FITS(SET_ITEMS); MENU_FITS(ONLINE_ITEMS); MENU_FITS(DEVICE_ITEMS);
MENU_FITS(REAR_ITEMS); MENU_FITS(TOOLS_ITEMS); MENU_FITS(RESET_ITEMS); MENU_FITS(RESET2_ITEMS); MENU_FITS(BR_ITEMS); MENU_FITS(VOL_ITEMS); MENU_FITS(NAME_ITEMS);
const char* ADJ[] = {"TURBO","ZIPPY","PIXEL","ROLLY","MAGNA","SPARK","QUARK","GONZO","PLASMA","VOLT","COMET","LUCKY"};
const char* NOUN[] = {"OTTER","BADGER","FALCON","MARBLE","WOMBAT","PHOTON","GECKO","YETI","DYNAMO","ORBIT","PINION","NEWTON"};

uint8_t gameStyle(int item) { return gamesPage ? (item < N_GAMES2 ? GAME2_STYLE[item] : (uint8_t)PS_NONE) : (item < N_GAMES ? GAME_STYLE[item] : (uint8_t)PS_NONE); }
void gamesIcon(int item, int x, int y) { drawStyleIcon(gameStyle(item), x, y); }
const char* gamesTop(int item) { return PS_LINE[gameStyle(item)]; }
const char* rearTop(int item) { return item == 0 ? "same as the front" : item == 1 ? "dark: saves battery" : ""; }
// main-menu pictures, for players who can't read yet
void mainIcon(int item, int x, int y) {
  if (item == 0) {                         // Games: a ball on the rails
    oled.drawDisc(x + 9, y + 4, 4); oled.drawHLine(x, y + 9, 19); oled.drawHLine(x, y + 10, 19);
  } else if (item == 1) {                  // Leaderboard: a winners' stand
    oled.drawBox(x + 1, y + 5, 5, 6); oled.drawBox(x + 7, y + 1, 5, 10); oled.drawBox(x + 13, y + 7, 5, 4);
  } else if (item == 2) {                  // Settings: a gear
    oled.drawCircle(x + 9, y + 5, 3);
    oled.drawVLine(x + 9, y, 2); oled.drawVLine(x + 9, y + 9, 2); oled.drawHLine(x + 4, y + 5, 2); oled.drawHLine(x + 13, y + 5, 2);
    oled.drawPixel(x + 5, y + 1); oled.drawPixel(x + 13, y + 1); oled.drawPixel(x + 5, y + 9); oled.drawPixel(x + 13, y + 9);
  } else if (item == 3) {                  // About: an "i" in a circle
    oled.drawCircle(x + 9, y + 5, 5); oled.drawPixel(x + 9, y + 2); oled.drawVLine(x + 9, y + 4, 4);
  }
}

// which: 0 Lumen Chase, 1 Lava, 2 Tracer, 3 Music, 4 Summit Putt, 5 Recall, 6 all of them
void resetScores(int which) {
  const int ALL = 6;
  if (which == 0 || which == ALL) lumenChase::resetHigh();
  if (which == 1 || which == ALL) eraseBestScore("lava2");
  if (which == 2 || which == ALL) eraseBestScore("tracer");
  if (which == 3 || which == ALL) music::resetBests();
  if (which == 4 || which == ALL) eraseBestScore("summit");
  if (which == 5 || which == ALL) eraseBestScore("recall");
}

// small status marks for the top corners: USB power at the right, low battery at the left
void drawBadges() {
  if (usbConnected()) {                      // a plug
    oled.drawBox(120, 2, 5, 5); oled.drawVLine(121, 0, 2); oled.drawVLine(123, 0, 2); oled.drawVLine(122, 7, 2);
  }
  if (batteryLow) {                           // an empty battery
    oled.drawFrame(0, 1, 11, 6); oled.drawVLine(11, 3, 2); oled.drawVLine(2, 3, 2);
  }
}
