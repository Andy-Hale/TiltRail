// The menus, each from left to right on the rail.
//
//   Main       Games · Leaderboard · Settings · About
//   Settings   Device · Online · Brightness · Tools · Volume
//   Online     Score Sync · Check Update · WiFi Status · WiFi Setup
//   Device     Rear Strip · Device Name · Ship Mode
//   Tools      Reset Scores · Undo Calibrate · Calibrate · Rail Check · Contact Meter
//
// The order of a menu: when it opens, the ball still rests where its name was in the menu before.
// The item that is picked most often is at that place, so that it needs no move. The next ones are
// the nearest to it. "< Back" is always the last item, at the right end. Lists of letters, numbers
// and levels keep their natural order.
//
// The Games menu is made from the list in games.h. Lifting the ball off the rails for 4 seconds
// leads back to the main menu from anywhere.
#pragma once
#include "charge_screen.h"
#include "confirm.h"
#include "games.h"
#include "idle_scenes.h"
#include "leaderboard.h"
#include "score_sync.h"
#include "ship_mode.h"
#include "text_entry.h"
#include "tool_calibrate.h"
#include "tool_contact_meter.h"
#include "tool_rail_check.h"
#include "updates.h"
#include "wifi_status.h"

extern const Screen SETTINGS_MENU;

// ---- Games ----
namespace gamesMenu {
  LongList list;

  Players playersAt(int place) {
    int game = list.itemAt(place);
    return game >= 0 ? GAMES[game].players : ANY_PLAYERS;
  }
  void icon(int place, int x, int y) { drawPlayers(playersAt(place), x, y); }
  const char* describe(int place) { return PLAYERS_TEXT[playersAt(place)]; }

  void enter() { sendNewScores(GAMES_MENU); }
  void tick(uint32_t now) {
    const char* names[GAME_COUNT];
    for (int i = 0; i < GAME_COUNT; i++) names[i] = GAMES[i].screen.name;
    int picked = list.pick(now, "GAMES", "MORE GAMES", "More Games", names, GAME_COUNT, icon, describe);
    if (picked >= 0) goScreen(GAMES[picked].screen);
    else if (picked == LongList::BACK) goScreen(MAIN_MENU);
  }
}
const Screen GAMES_MENU = {"games", gamesMenu::enter, gamesMenu::tick};

// ---- Settings ----
namespace brightnessMenu {
  const char* const ITEMS[] = {"Night", "Dim", "Low", "Medium", "High", "Blazing"};
  const uint8_t VALUES[] = {10, 20, 40, 60, 100, 160};

  void tick(uint32_t now) {
    int picked = listMenu(now, "BRIGHTNESS", ITEMS);
    if (hoveredItem() >= 0) strip.setBrightness(allowedBrightness(VALUES[hoveredItem()]));       // try it
    if (picked < 0) return;
    settings.brightness = VALUES[picked];
    saveSettings();
    goScreen(SETTINGS_MENU);
  }
}
const Screen BRIGHTNESS_MENU = {"Brightness", nullptr, brightnessMenu::tick, applyBrightness};

namespace volumeMenu {
  const char* const ITEMS[VOLUME_STEPS] = {"Mute", "Whisper", "Quiet", "Normal", "Loud"};
  int heard;                                  // the item that was played last

  void preview(int volume) {
    uint8_t before = settings.volume;
    settings.volume = volume;
    applyVolume();
    cue(CUE_VOLUME);
    settings.volume = before;
  }

  void enter() { heard = -1; }
  void tick(uint32_t now) {
    int picked = listMenu(now, "VOLUME", ITEMS);
    if (picked >= 0) {
      settings.volume = picked;
      saveSettings();
      goScreen(SETTINGS_MENU);
      cue(CUE_VOLUME);
    } else if (hoveredItem() != heard) {
      heard = hoveredItem();
      if (heard >= 0) preview(heard);
    }
  }
}
const Screen VOLUME_MENU = {"Volume", volumeMenu::enter, volumeMenu::tick, applyVolume};

namespace onlineMenu {
  void tick(uint32_t now) {
    static const char* const ITEMS[] = {"Score Sync", "Check Update", "WiFi Status", "WiFi Setup", "< Back"};
    switch (listMenu(now, "ONLINE", ITEMS)) {
      case 0: goScreen(SCORE_SYNC); break;
      case 1: goScreen(CHECK_UPDATE); break;
      case 2: goScreen(WIFI_STATUS); break;
      case 3: goScreen(WIFI_SETUP); break;
      case 4: goScreen(SETTINGS_MENU); break;
    }
  }
}
const Screen ONLINE_MENU = {"Online", nullptr, onlineMenu::tick};

namespace settingsMenu {
  void tick(uint32_t now) {
    static const char* const ITEMS[] = {"Device", "Online", "Brightness", "Tools", "Volume", "< Back"};
    switch (listMenu(now, "SETTINGS", ITEMS)) {
      case 0: goScreen(DEVICE_MENU); break;
      case 1: goScreen(ONLINE_MENU); break;
      case 2: goScreen(BRIGHTNESS_MENU); break;
      case 3: goScreen(TOOLS_MENU); break;
      case 4: goScreen(VOLUME_MENU); break;
      case 5: goScreen(MAIN_MENU); break;
    }
  }
}
const Screen SETTINGS_MENU = {"Settings", nullptr, settingsMenu::tick};

// ---- Settings > Device ----
namespace deviceNameMenu {
  const char* const FIRST[] = {
    "TURBO", "ZIPPY", "PIXEL", "ROLLY", "MAGNA", "SPARK", "QUARK", "GONZO", "PLASMA", "VOLT", "COMET", "LUCKY"
  };
  const char* const SECOND[] = {
    "OTTER", "BADGER", "FALCON", "MARBLE", "WOMBAT", "PHOTON", "GECKO", "YETI", "DYNAMO", "ORBIT", "PINION", "NEWTON"
  };

  void useTyped(const char* text) {
    if (text[0]) {
      strcpy(settings.name, text);
      saveSettings();
    }
    goScreen(DEVICE_MENU);
  }

  void tick(uint32_t now) {
    static const char* const ITEMS[] = {"Keep Current", "Type Custom", "Random Name", "< Back"};
    switch (listMenu(now, settings.name, ITEMS)) {
      case 1: askForText("name", sizeof settings.name - 1, false, useTyped); break;
      case 2:
        snprintf(settings.name, sizeof settings.name, "%s-%s", FIRST[random(0, 12)], SECOND[random(0, 12)]);
        saveSettings();
        break;
      case 0:
      case 3: goScreen(DEVICE_MENU); break;
    }
  }
}
const Screen DEVICE_NAME_MENU = {"Device Name", nullptr, deviceNameMenu::tick};

namespace rearStripMenu {
  const char* describe(int item) { return item == 0 ? "same as the front" : "dark: saves battery"; }

  void tick(uint32_t now) {
    static const char* const ITEMS[] = {"Mirror", "Off"};
    int picked = listMenu(now, "REAR STRIP", ITEMS, nullptr, describe);
    if (hoveredItem() >= 0) strip.setRearMode(hoveredItem() == 1 ? LedStrips::REAR_OFF : LedStrips::REAR_MIRROR);
    if (picked < 0) return;
    settings.rearStripOff = picked == 1;
    saveSettings();
    cue(settings.rearStripOff ? CUE_OFF : CUE_ON);
    goScreen(DEVICE_MENU);
  }
}
const Screen REAR_STRIP_MENU = {"Rear Strip", nullptr, rearStripMenu::tick};

namespace deviceMenu {
  void tick(uint32_t now) {
    static const char* const ITEMS[] = {"Rear Strip", "Device Name", "Ship Mode", "< Back"};
    switch (listMenu(now, "DEVICE", ITEMS)) {
      case 0: goScreen(REAR_STRIP_MENU); break;
      case 1: goScreen(DEVICE_NAME_MENU); break;
      case 2: goScreen(SHIP_MODE); break;
      case 3: goScreen(SETTINGS_MENU); break;
    }
  }
}
const Screen DEVICE_MENU = {"Device", nullptr, deviceMenu::tick};

// ---- Settings > Tools ----
namespace resetScoresMenu {
  LongList list;
  void (*erase)();                            // what YES does

  void eraseScores() {
    erase();
    showMessage("SCORES RESET", confirm::subject, 1700, TOOLS_MENU);
    cue(CUE_BACK);
  }

  void enter() { list.page = 0; }
  void tick(uint32_t now) {                   // every game that has a best score, and "All games"
    const char* names[GAME_COUNT + 1];
    void (*erasers[GAME_COUNT + 1])();
    int count = 0;
    for (const Game& game : GAMES) {
      if (!game.eraseBest) continue;
      names[count] = game.screen.name;
      erasers[count++] = game.eraseBest;
    }
    names[count] = "All games";
    erasers[count++] = eraseAllBests;

    const char* title = "RESET WHICH SCORES?";
    int picked = list.pick(now, title, title, "More", names, count);
    if (picked >= 0) {
      erase = erasers[picked];
      askToConfirm("RESET SCORES?", names[picked], true, eraseScores, TOOLS_MENU);
    } else if (picked == LongList::BACK) {
      goScreen(TOOLS_MENU);
    }
  }
}
const Screen RESET_SCORES_MENU = {"Reset Scores", resetScoresMenu::enter, resetScoresMenu::tick};

namespace toolsMenu {
  void undoCalibration() {
    rails::undo();
    showMessage("CALIBRATION", "the one before is back", 1700, TOOLS_MENU);
    cue(CUE_BACK);
  }
  void askForUndo() {
    if (rails::canUndo()) {
      askToConfirm("UNDO CALIBRATE?", "use the one before", false, undoCalibration, TOOLS_MENU);
    } else {
      showMessage("NOTHING TO UNDO", "no earlier calibration for these rails", 1600, TOOLS_MENU);
      cue(CUE_ERROR);
    }
  }

  void tick(uint32_t now) {
    static const char* const ITEMS[] = {
      "Reset Scores", "Undo Calibrate", "Calibrate", "Rail Check", "Contact Meter", "< Back"
    };
    switch (listMenu(now, "TOOLS", ITEMS)) {
      case 0: goScreen(RESET_SCORES_MENU); break;
      case 1: askForUndo(); break;
      case 2: openCalibrate(false, TOOLS_MENU); break;
      case 3: goScreen(RAIL_CHECK); break;
      case 4: goScreen(CONTACT_METER); break;
      case 5: goScreen(SETTINGS_MENU); break;
    }
  }
}
const Screen TOOLS_MENU = {"Tools", nullptr, toolsMenu::tick};

// ---- About ----
namespace about {
  uint32_t lastFrame, lastText;

  // The last line changes every 2.5 seconds.
  void drawFooter(uint32_t now) {
    char railsText[44], contactText[28], ledText[32];
    if (rails::active >= 0) snprintf(railsText, sizeof railsText, "rails: set %d of %d saved", rails::active + 1, rails::savedPairs());
    else strcpy(railsText, rails::state == rails::NO_RAILS ? "rails: none found" : "rails: not calibrated");
    snprintf(contactText, sizeof contactText, "rail contact %d%%", (int)(contactScore(contact.rolling, contact.bad) + 0.5f));
    snprintf(ledText, sizeof ledText, "LED recoveries: %lu", (unsigned long)strip.droppedFrames);

    const char* lines[7] = {"lift the ball to leave", railsText};
    int count = 2;
    if (contact.rolling >= 5000) lines[count++] = contactText;       // the ball has rolled for 5 s
    lines[count++] = "github.com/Andy-Hale";
    lines[count++] = "repo: TiltRail";
    if (strip.droppedFrames) lines[count++] = ledText;
    if (lastRun.note[0]) lines[count++] = lastRun.note;
    drawCentered(lines[now / 2500 % count], 62, FONT_SMALL);
  }

  void enter() { lastFrame = lastText = 0; }
  void tick(uint32_t now) {
    if (every(25, lastFrame, now)) strip.show();               // (dark)
    if (!every(1000, lastText, now)) return;
    const char* version = OS_NAME " " FW_VERSION;
    int percent = battery::shownPercent();
    char text[30];
    oled.clearBuffer();
    drawCentered(settings.name, 10, FONT_TEXT);
    drawCentered(oled.getStrWidth(version) <= 128 ? version : FW_VERSION, 22);
    drawCentered(wifiConnected() ? WiFi.localIP().toString().c_str() : "no wifi", 34);
    if (percent < 0) strcpy(text, "no battery found");
    else snprintf(text, sizeof text, "battery %d%%%s", percent, charging() ? " charging" : usbConnected() ? " on USB" : "");
    drawCentered(text, 46);
    drawFooter(now);
    oled.sendBuffer();
  }
}
const Screen ABOUT = {"About", about::enter, about::tick};

// ---- the main menu ----
namespace mainMenu {
  // Pictures, for players who can't read yet.
  void icon(int item, int x, int y) {
    switch (item) {
      case 0:                                 // Games: a ball on the rails
        oled.drawDisc(x + 9, y + 4, 4);
        oled.drawHLine(x, y + 9, 19);
        oled.drawHLine(x, y + 10, 19);
        break;
      case 1:                                 // Leaderboard: a winners' stand
        oled.drawBox(x + 1, y + 5, 5, 6);
        oled.drawBox(x + 7, y + 1, 5, 10);
        oled.drawBox(x + 13, y + 7, 5, 4);
        break;
      case 2:                                 // Settings: a gear
        oled.drawCircle(x + 9, y + 5, 3);
        oled.drawVLine(x + 9, y, 2);
        oled.drawVLine(x + 9, y + 9, 2);
        oled.drawHLine(x + 4, y + 5, 2);
        oled.drawHLine(x + 13, y + 5, 2);
        for (int dx : {5, 13}) for (int dy : {1, 9}) oled.drawPixel(x + dx, y + dy);
        break;
      case 3:                                 // About: an "i" in a circle
        oled.drawCircle(x + 9, y + 5, 5);
        oled.drawPixel(x + 9, y + 2);
        oled.drawVLine(x + 9, y + 4, 4);
        break;
    }
  }

  // A way into Calibrate that works even with a wrong calibration: put the ball on the rails five
  // times within 8 seconds.
  bool fiveTaps(uint32_t now) {
    static bool wasPresent = false;
    static uint32_t taps[5] = {};             // when each one was, the oldest first
    bool placed = present && !wasPresent;
    wasPresent = present;
    if (!placed) return false;
    for (int i = 0; i < 4; i++) taps[i] = taps[i + 1];
    taps[4] = now;
    if (!taps[0] || now - taps[0] > 8000) return false;
    memset(taps, 0, sizeof taps);
    return true;
  }

  void recalibrate() { openCalibrate(false, MAIN_MENU); }

  void enter() {
    idleScenes::on = false;
    sendNewScores(MAIN_MENU);
  }

  void tick(uint32_t now) {
    rails::watchForSwap(now);
    if (rails::state == rails::NEED_CALIBRATION) return openCalibrate(true, MAIN_MENU);
    if (fiveTaps(now)) return recalibrate();

    bool noBall = !present && ballOffSince && now - ballOffSince >= 1500;
    if (noBall && usbConnected() && battery::found) return goScreen(CHARGE_SCREEN);
    if (noBall) return idleScenes::tick(now);
    if (idleScenes::on) {
      idleScenes::stop();
      cue(CUE_PLACE);
      restartList();
    }

    if (present && rails::state == rails::READY && rails::pastEndCount >= 3 && !rails::askedToRecalibrate) {
      rails::askedToRecalibrate = true;
      return askToConfirm("RECALIBRATE?", "the reading looks off", false, recalibrate, MAIN_MENU);
    }

    static const char* const ITEMS[] = {"Games", "Leaderboard", "Settings", "About"};
    switch (listMenu(now, OS_NAME, ITEMS, icon)) {
      case 0:
        gamesMenu::list.page = 0;
        goScreen(GAMES_MENU);
        break;
      case 1: goScreen(LEADERBOARD); break;
      case 2: goScreen(SETTINGS_MENU); break;
      case 3: goScreen(ABOUT); break;
    }
  }
}
const Screen MAIN_MENU = {"menu", mainMenu::enter, mainMenu::tick};
