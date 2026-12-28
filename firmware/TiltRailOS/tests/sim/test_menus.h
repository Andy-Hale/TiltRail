// The menus, the idle scenes, "are you sure?", and the settings.
#pragma once
#include "test_rails.h"

SCENARIO(menus_and_idle) {
  loadNvs(CALIBRATED);
  boot();
  check(rails::state == rails::READY && isOpen(MAIN_MENU), "known rails: no calibration asked for");
  // no ball: the attract scenes
  check(runUntil([] { return idleScenes::on; }, 4000), "attract mode starts with no ball");
  int seen = 0;
  bool got[5] = {false, false, false, false, false};
  for (int k = 0; k < 400 && seen < 5; k++) {
    run(250);
    int s = idleScenes::scene;
    float t = (millis() - idleScenes::sceneStart) / 1000.0f;
    if (s >= 0 && !got[s] && t > 3.0f && t < 3.6f) {
      got[s] = true;
      seen++;
      char b[40];
      snprintf(b, sizeof b, "attract scene %d at %.1f s", s, t);
      snap(b);
    }
  }
  check(seen == 5, "all five attract scenes played");
  check(world::toneChanges == 0 || world::buzzer.duty == 0, "attract mode is silent");
  printf("    attract: peak LED current %.3f A\n", mostAmps);
  place(21);
  check(runUntil([] { return !idleScenes::on && present; }, 1000), "the ball ends attract mode at once");
  run(300);
  snap("main menu: Settings hovered");
  // walk the menus
  for (int i = 0; i < 4; i++) {
    goTo(itemCenter(i, 4));
    run(1300);
    char b[40];
    snprintf(b, sizeof b, "main menu item %d", i);
    snap(b);
    goTo(itemCenter(i, 4) + 1.2);
    run(250);
  }
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games opens");
  for (int i = 0; i < N_GAMES; i++) {
    goTo(itemCenter(i, N_GAMES));
    run(1200);
    char b[40];
    snprintf(b, sizeof b, "games item %d", i);
    snap(b);
    goTo(itemCenter(i, N_GAMES) + 1.1);
    run(200);
  }
  check(pick(N_GAMES - 1, N_GAMES, [] { return isOpen(MAIN_MENU); }), "< Back returns");
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings opens");
  for (int i = 0; i < 7; i++) {
    goTo(itemCenter(i, 7));
    run(1200);
    char b[40];
    snprintf(b, sizeof b, "settings item %d", i);
    snap(b);
    goTo(itemCenter(i, 7) + 1.1);
    run(200);
  }
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools opens");
  for (int i = 0; i < 6; i++) {
    goTo(itemCenter(i, 6));
    run(1200);
    char b[40];
    snprintf(b, sizeof b, "tools item %d", i);
    snap(b);
    goTo(itemCenter(i, 6) + 1.3);
    run(200);
  }
  // lift the ball: "place the ball", then the universal exit
  lift();
  run(900);
  snap("tools, ball lifted");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 5000), "lifting the ball for 4 s returns to the main menu");
  // About
  place(40);
  check(pick(3, 4, [] { return isOpen(ABOUT); }), "About opens");
  run(1500);
  snap("about");
  run(2600);
  snap("about (next footer)");
  run(2600);
  snap("about (third footer)");
}

// No list has more than 6 items. Longer ones have two pages.
SCENARIO(menus) {
  bootCalibrated(21);
  check(PICK_MS == 3000, "a menu picks after 3.0 s on an item");
  // Games and More Games
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }) && gamesMenu::list.page == 0, "Games");
  run(1300);
  check(!drew("MORE GAMES") && drew("Lumen Chase"), "the first page");
  check(pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }), "More Games");
  run(1300);
  snap("more games");
  check(isOpen(GAMES_MENU) && gamesMenu::list.page == 1, "the second page");
  int items = itemsOnPage(gamesMenu::list);
  check(pick(items - 1, items, [] { return gamesMenu::list.page == 0; }) && isOpen(GAMES_MENU),
        "< Back goes to the first page");
  check(drew("MORE GAMES"), "the second page has its own title");
  run(1300);
  check(pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }), "More Games again");
  run(1300);
  check(pick(3, items, [] { return isOpen(RAINBOW_PLAY); }), "Rainbow Play opens from More Games");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball: the main menu");
  place(21);
  run(300);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }) && gamesMenu::list.page == 0,
        "Games from the main menu starts on the first page");
  run(1300);
  check(pick(5, N_GAMES, [] { return isOpen(MAIN_MENU); }), "< Back");
  run(1300);
  // Settings > Device
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  run(1300);
  check(pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }), "Device");
  run(1300);
  snap("device");
  check(drew("DEVICE"), "the Device list");
  check(pick(3, 4, [] { return isOpen(SETTINGS_MENU); }), "< Back");
  run(1300);
  // Tools > Reset Scores, two pages
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  run(1300);
  check(pick(TOOL_RESET, TOOL_N, [] { return isOpen(RESET_SCORES_MENU); }) && resetScoresMenu::list.page == 0, "Reset Scores");
  run(1300);
  check(pick(4, 6, [] { return resetScoresMenu::list.page == 1; }), "More");
  run(1300);
  items = itemsOnPage(resetScoresMenu::list);
  check(pick(items - 1, items, [] { return resetScoresMenu::list.page == 0; }), "< Back to the first page");
  run(1300);
  check(pick(2, 6, [] { return isOpen(CONFIRM); }) && !strcmp(confirm::subject, "Recall"), "Recall asks about Recall");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 20000), "not answered: back to Tools");
  run(1300);
  check(pick(TOOL_RESET, TOOL_N, [] { return isOpen(RESET_SCORES_MENU); }) && resetScoresMenu::list.page == 0,
        "Reset Scores starts on its first page");
  run(1300);
  check(pick(4, 6, [] { return resetScoresMenu::list.page == 1; }), "More");
  run(1300);
  check(pick(0, items, [] { return isOpen(CONFIRM); }) && !strcmp(confirm::subject, "Tracer"),
        "Tracer (second page) asks about Tracer");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 20000), "back to Tools");
  run(1300);
  check(pick(TOOL_RESET, TOOL_N, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores");
  run(1300);
  check(pick(4, 6, [] { return resetScoresMenu::list.page == 1; }), "More");
  run(1300);
  check(pick(items - 2, items, [] { return isOpen(CONFIRM); }) && !strcmp(confirm::subject, "All games"),
        "All games asks about all games");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 20000), "back to Tools");
  // Music: the songs in two pages
  goScreen(MAIN_MENU);
  run(300);
  check(openGame(MUSIC), "Music");
  run(1300);
  check(pick(modePlace(music::PLAY_ALONG), 4, [] { return music::phase == music::CHOOSE_SONG; }) && music::songList.page == 0,
        "Play Along: the first song page");
  run(1300);
  check(pick(4, 6, [] { return music::songList.page == 1; }), "More Songs");
  run(1300);
  snap("more songs");
  items = itemsOnPage(music::songList);
  check(pick(items - 1, items, [] { return music::songList.page == 0; }), "< Back to the first page");
  run(1300);
  check(pick(4, 6, [] { return music::songList.page == 1; }), "More Songs");
  run(1300);
  check(pick(1, items, [] { return music::phase == music::INTRO; }) && music::songNumber == 5,
        "Jingle Bells is the sixth song");
}

// Wherever the ball rests, the item shown is the one whose LEDs are under it.
SCENARIO(menu_agree) {
  bootCalibrated(21);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games");
  int bad = 0, n = 0;
  double worst = 0;
  for (bool fromRight : {false, true})
    for (double x = (fromRight ? 41.5 : 0.5); x >= 0.4 && x <= 41.6; x += (fromRight ? -0.7 : 0.7)) {
      place(x);
      restartList();
      run(700);
      int under = -1;
      for (int it = 0; it < N_GAMES; it++) {
        LedRange leds = itemLeds(it, N_GAMES);
        if (std::lround(ball.x) >= leds.first && std::lround(ball.x) <= leds.last) under = it;
      }
      n++;
      if (hoveredItem() != under) {
        LedRange leds = itemLeds(under, N_GAMES);
        double edge = std::min(std::fabs(ball.x - (leds.first - 0.5)),
                               std::fabs(ball.x - (leds.last + 0.5)));  // how far inside its own segment
        if (edge > worst) worst = edge;
        if (edge > 1.45) bad++;
      }
    }
  printf("    %d resting places: the item shown is another than the lit one only within %.2f LED of a boundary\n", n,
         worst);
  check(bad == 0, "the item shown is the one lit under the ball, except within 1.5 LEDs of a boundary");
}

SCENARIO(menu_grace) {
  bootCalibrated(21);
  // a menu that opens under a resting ball must leave time to read it
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings (the ball now rests over an item)");
  level();
  uint32_t t0 = millis();
  runUntil([] { return !isOpen(SETTINGS_MENU); }, 10000);
  printf("    unmoved ball: the item under it was picked after %.1f s\n", (millis() - t0) / 1000.0);
  check(millis() - t0 >= FIRST_PICK_EXTRA_MS + PICK_MS - 100,
        "a ball nobody moved waits the extra grace before its dwell");
  // moving the ball first gives the normal dwell
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21);
  run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings again");
  goTo(itemCenter(SET_VOLUME, SET_N));
  runUntil([] { return hoveredItem() == SET_VOLUME; }, 3000);
  t0 = millis();
  runUntil([] { return isOpen(VOLUME_MENU); }, 6000);
  printf("    after moving to an item: picked in %.1f s\n", (millis() - t0) / 1000.0);
  check(millis() - t0 <= PICK_MS + 400, "a deliberate move keeps the normal dwell");
}

// Each menu opens with its most used item under the ball: the ball still rests where the menu's
// name was in the menu before. So the usual pick needs no move.
bool restsOn(int item) {
  run(400);
  return hoveredItem() == item;
}
bool backToMainMenu() {
  lift();
  bool back = runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21);
  run(300);
  return back;
}

SCENARIO(menu_order) {
  bootCalibrated(21);
  check(pick(SET_IN_MAIN, 4, [] { return isOpen(SETTINGS_MENU); }) && restsOn(SET_TOOLS), "Settings opens on Tools");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 6000) && restsOn(TOOL_CHECK), "no move: Tools, and it opens on Rail Check");
  check(runUntil([] { return isOpen(RAIL_CHECK); }, 6000), "no move: Rail Check");
  snap("menu order: Settings, Tools, Rail Check without a move");

  check(backToMainMenu() && pick(SET_IN_MAIN, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  run(1300);
  check(pick(SET_ONLINE, SET_N, [] { return isOpen(ONLINE_MENU); }) && restsOn(ONL_UPDATE), "Online opens on Check Update");
  run(1300);
  check(pick(ONL_SYNC, ONL_N, [] { return isOpen(SCORE_SYNC); }) && restsOn(SYN_SEND), "Score Sync opens on Send Now");

  check(backToMainMenu() && pick(SET_IN_MAIN, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  run(1300);
  check(pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) && restsOn(DVC_REAR), "Device opens on Rear Strip");
  run(1300);
  check(pick(DVC_NAME, DVC_N, [] { return isOpen(DEVICE_NAME_MENU); }) && restsOn(NAME_CUSTOM), "Device Name opens on Type Custom");

  check(backToMainMenu() && pick(0, 4, [] { return isOpen(GAMES_MENU); }) && restsOn(0) && &GAMES[0].screen == &LUMEN_CHASE,
        "Games opens on Lumen Chase");
  run(1300);
  check(pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) && restsOn(3) &&
            &GAMES[gamesMenu::list.itemAt(3)].screen == &RAINBOW_PLAY,
        "More Games opens on Rainbow Play");
  run(1300);
  int musicPlace = 0;
  while (&GAMES[gamesMenu::list.itemAt(musicPlace)].screen != &MUSIC) musicPlace++;
  check(pick(musicPlace, itemsOnPage(gamesMenu::list), [] { return isOpen(MUSIC); }), "Music");
  run(400);
  check(hoveredItem() == modePlace(music::PLAY_ALONG) || hoveredItem() == modePlace(music::ECHO),
        "Music opens on Play Along or Echo");
}

bool flicked = false;

// A short flick to the next item doesn't restart the wait for a pick. A long one does, and so does lifting the ball.
SCENARIO(menu_keep) {
  bootCalibrated(21);
  // the ball seems to jump 6 LEDs to the right, for `awayMs`, while it is picking Recall
  auto flick = [](uint32_t awayMs) {
    goTo(itemCenter(2, N_GAMES));
    runUntil([] { return hoveredItem() == 2 && !listState.graceUntil; }, 4000);
    uint32_t t0 = millis();
    run(1200);
    flicked = false;
    perLoop = [] {
      if (hoveredItem() == 3) flicked = true;
    };
    float keepCal = calibration.leftEnd;
    calibration.leftEnd += 900;
    run(awayMs);
    calibration.leftEnd = keepCal;
    runUntil([] { return !isOpen(GAMES_MENU); }, 9000);
    perLoop = nullptr;
    return millis() - t0;
  };
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games");
  uint32_t quick = flick(260);
  printf("    a quarter-second flick to the next item, 1.2 s into a dwell: picked %.1f s after the dwell began\n",
         quick / 1000.0);
  check(flicked, "the menu did show the next item for a moment");
  check(isOpen(RECALL) && quick < PICK_MS + 800, "a short flick does not restart the dwell");
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21);
  run(300);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games again");
  uint32_t slow = flick(1100);
  printf("    a 1.1 s stay on the next item: picked %.1f s after the dwell began\n", slow / 1000.0);
  check(isOpen(RECALL) && slow >= 1200 + 1100 + PICK_MS - 200, "a long one does restart it");
  // lifting the ball restarts the dwell
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21);
  run(300);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games a third time");
  goTo(itemCenter(5, N_GAMES));
  runUntil([] { return hoveredItem() == 5 && !listState.graceUntil; }, 4000);
  uint32_t t0 = millis();
  run(1300);
  {
    double x = ball.x;
    lift();
    run(450);
    place(x);
  }
  runUntil([] { return !isOpen(GAMES_MENU); }, 9000);
  printf("    the ball lifted for 0.45 s: picked %.1f s after the dwell began\n", (millis() - t0) / 1000.0);
  check(isOpen(MAIN_MENU) && millis() - t0 >= 1300 + 450 + PICK_MS - 200,
        "lifting the ball restarts the dwell (the item is < Back)");
}

SCENARIO(reset_scores) {
  bootCalibrated(30);
  saveBestScore("lava2", 77);
  saveBestScore("summit", 20);
  saveBestScore("mp2", 411);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  check(pick(TOOL_RESET, TOOL_N, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores");
  run(1400);
  snap("reset: which game");
  check(pick(1, 6, [] { return isOpen(CONFIRM); }), "Lava -> the guard");
  run(500);
  snap("reset: are you sure (YES is the red zone)");
  perLoop = confirmReader;
  check(runUntil([] { return confirm::phase == confirm::READ; }, 12000), "holding on red goes on to the reading check");
  run(500);
  snap("reset: the reading check");
  runUntil([] { return confirm::step == 1; }, 9000);
  run(300);
  snap("reset: first color done (struck through)");
  check(runUntil([] { return !isOpen(CONFIRM); }, 25000) && drew("SCORES RESET"), "three right holds finish it");
  perLoop = nullptr;
  snap("reset: done");
  check(bestScore("lava2", 0) == 0, "Lava's best is gone");
  check(bestScore("summit", 99) == 20 && music::bestTime(2) == 411, "the other games' scores are untouched");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 4000), "back in Tools");
  // "no": roll to an end
  check(pick(TOOL_RESET, TOOL_N, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores again");
  check((pick(4, 6, [] { return resetScoresMenu::list.page == 1; }) &&
         (run(1300), pick(1, 4, [] { return isOpen(CONFIRM); }))),
        "Music (on the second page) -> the guard");
  tilt(80);
  check(runUntil([] { return !isOpen(CONFIRM); }, 9000) && drew("CANCELED"), "rolling to an end cancels");
  snap("reset: canceled");
  check(music::bestTime(2) == 411, "nothing was reset");
  // a wrong color cancels
  runUntil([] { return isOpen(TOOLS_MENU); }, 4000);
  check(pick(TOOL_RESET, TOOL_N, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores a third time");
  check(pick(3, 6, [] { return isOpen(CONFIRM); }), "Summit Putt -> the guard");
  run(200);
  goTo(confirm::yesPlace);
  check(runUntil([] { return confirm::phase == confirm::READ; }, 12000), "to the reading check");
  for (auto& light : confirm::lights)
    if (light.color != confirm::order[0]) {
      goTo(light.place);
      break;
    }
  check(runUntil([] { return !isOpen(CONFIRM); }, 9000) && bestScore("summit", 99) == 20,
        "holding on a wrong color cancels");
  check(bestScore("summit", 99) == 20, "and nothing was reset");
}

// A child who can't read, tilting the rails about: how often does "are you sure?" give way?
SCENARIO(reset_kid) {
  bootCalibrated(21);
  int trials = 400, passedAsk = 0, resets = 0, cancels = 0;
  for (int t = 0; t < trials; t++) {
    saveBestScore("lava2", 50);
    place(2 + world::frand() * 38);
    askToConfirm(
        "RESET SCORES?", "Lava", true,
        [] {
          lava::eraseBest();
          goScreen(TOOLS_MENU);
        },
        TOOLS_MENU);
    uint64_t next = 0;
    bool sawRead = false;
    uint64_t end = world::us + 70ull * 1000000;
    while (isOpen(CONFIRM) && world::us < end) {
      if (world::us >= next) {  // a new random tilt every 0.3-1.6 s; sometimes level
        double r = world::frand();
        tilt(r < 0.25 ? 0 : (world::frand() * 240 - 120));
        next = world::us + (uint64_t)((0.3 + world::frand() * 1.3) * 1e6);
      }
      oneLoop();
      if (confirm::phase == confirm::READ) sawRead = true;
    }
    if (sawRead) passedAsk++;
    if (bestScore("lava2", 0) == 0)
      resets++;
    else
      cancels++;
    run(50);
  }
  printf("    random tilting, %d tries: got past 'are you sure' %d times, reset the score %d times\n", trials,
         passedAsk, resets);
  check(resets == 0, "random tilting never resets a score");
  // the rig left lying still: times out, nothing reset
  saveBestScore("lava2", 50);
  place(20);
  level();
  askToConfirm(
      "RESET SCORES?", "Lava", true,
      [] {
        lava::eraseBest();
        goScreen(TOOLS_MENU);
      },
      TOOLS_MENU);
  runUntil([] { return !isOpen(CONFIRM); }, 30000);
  check(bestScore("lava2", 0) == 50, "left alone, the guard times out and nothing is reset");
}

// Types a letter of a name or a tag: its page, its group of up to 5 letters, the letter.
bool nameWord(const char* w) {
  return !strcmp(w, "DONE") || !strcmp(w, "More") || !strcmp(w, "DELETE") || !strcmp(w, "< Back");
}

bool nameType(char c) {
  bool tag = textEntry::lettersOnly;
  const char* const* P1 = tag ? textEntry::FIRST_PAGE : textEntry::FIRST_PAGE;
  const char* const* P2 = tag ? textEntry::LETTERS_ONLY : textEntry::SECOND_PAGE;
  int n2 = tag ? 4 : 6;
  for (int pg = 0; pg < 2; pg++)
    for (int i = 0; i < (pg ? n2 : 6); i++) {
      const char* w = (pg ? P2 : P1)[i];
      if (nameWord(w)) continue;
      const char* cs = !strcmp(w, "9 - space") ? "9- " : w;
      const char* at = strchr(cs, c);
      if (!at) continue;
      if (pg == 1) {
        if (!pick(4, 6, [] { return textEntry::secondPage == 1; })) return false;
        run(1300);
      }
      if (strlen(cs) > 1) {
        if (!pick(i, pg ? n2 : 6, [] { return textEntry::group != nullptr; })) return false;
        run(1300);
        if (!pick((int)(at - cs), (int)strlen(cs) + 1, [] { return textEntry::group == nullptr; })) return false;
      } else if (!pick(i, pg ? n2 : 6, [] { return textEntry::secondPage == 0; }))
        return false;
      run(1300);
      return true;
    }
  return false;
}

bool nameDone(const std::function<bool()>& after) {
  return textEntry::secondPage == 0 && !textEntry::group && pick(5, 6, after);
}

SCENARIO(settings) {
  bootCalibrated(30);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_BRIGHT, SET_N, [] { return isOpen(BRIGHTNESS_MENU); }), "Brightness");
  for (int i = 0; i < 6; i++) {
    goTo(itemCenter(i, 6));
    run(1500);
    const uint8_t* px = strip.frontPixels();
    LedRange item = itemLeds(i, 6);
    int hov = 0, oth = 0;  // the brightest channel on the hovered item, and on the others
    for (int k = 0; k < 43; k++)
      for (int ch = 0; ch < 3; ch++) {
        int v = px[k * 3 + ch];
        if (k >= item.first && k <= item.last) {
          if (v > hov) hov = v;
        } else if (v > oth)
          oth = v;
      }
    printf("    brightness %-8s (%3d): %2d of 43 LEDs lit; hovered item level %d, other items level %d (of 255)\n",
           brightnessMenu::ITEMS[i], strip.getBrightness(), litPixels(), hov, oth);
    check(litPixels() == 43, "every menu segment is visible at this brightness");
    check(hov >= 2 * oth && hov >= oth + 2, "the hovered item stands out from the others");
    if (i == 0) snap("brightness: Night");
    goTo(itemCenter(i, 6) + 1.3);
    run(200);
  }
  check(pick(0, 6, [] { return isOpen(SETTINGS_MENU); }), "pick Night");
  check(settings.brightness == 10, "Night = 10 is saved");
  run(1300);
  snap("settings at Night brightness");
  check(litPixels() == 43, "the menu is still fully drawn at Night");
  check(pick(SET_VOLUME, SET_N, [] { return isOpen(VOLUME_MENU); }), "Volume");
#if !HAS_SPEAKER
  for (int i = 0; i < 5; i++) {
    goTo(itemCenter(i, 5));
    run(900);
    world::buzzer.duty = -1;
    goTo(itemCenter(i, 5) + 0.3);
    // hover again from a neighbor to hear the preview
    goTo(itemCenter(i == 0 ? 1 : i - 1, 5));
    run(1100);
    int dOther = 0;
    (void)dOther;
    uint32_t seenDuty = 0;
    goTo(itemCenter(i, 5));
    runUntil(
        [&] {
          if (world::buzzer.duty > (int)seenDuty) seenDuty = world::buzzer.duty;
          return hoveredItem() == i && listState.since && millis() - listState.since > 400;
        },
        4000);
    printf("    volume %-8s: buzzer pulse width %u / 1024\n", volumeMenu::ITEMS[i], seenDuty);
    check(seenDuty == PULSE_WIDTH[i], "hovering a volume step plays it at that step");
    goTo(itemCenter(i, 5) + 1.5);
    run(150);
  }
#endif
  check(pick(1, 5, [] { return isOpen(SETTINGS_MENU); }), "pick Whisper");
  check(settings.volume == 1, "Whisper is saved");
  // name entry: type A, 7, then DONE
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) &&
         (run(1300), pick(DVC_NAME, DVC_N, [] { return isOpen(DEVICE_NAME_MENU); }))),
        "Device Name");
  run(1300);
  snap("device name menu");
  check(pick(NAME_CUSTOM, NAME_N, [] { return isOpen(TEXT_ENTRY); }), "Type Custom");
  run(1500);
  snap("name entry: groups");
  check(nameType('A') && !strcmp(textEntry::text, "A"), "A");
  snap("name entry: after A");
  check(nameType('7') && !strcmp(textEntry::text, "A7"), "7 (on the second page)");
  check(nameType(' ') && !strcmp(textEntry::text, "A7 "), "space");
  check(nameType('N') && !strcmp(textEntry::text, "A7 N"), "N");
  check(pick(4, 6, [] { return textEntry::secondPage == 1; }), "More: the second page");
  run(1300);
  snap("name entry: second page");
  check(pick(4, 6, [] { return strlen(textEntry::text) == 3; }), "DELETE removes one");
  run(1300);
  check(pick(5, 6, [] { return textEntry::secondPage == 0; }), "< Back: the first page");
  run(1300);
  snap("name entry: A7 + space");
  check(nameDone([] { return isOpen(DEVICE_MENU); }), "DONE goes back to Device");
  check(!strcmp(settings.name, "A7 "), "the typed name is saved");
  run(1300);
  check(pick(3, 4, [] { return isOpen(SETTINGS_MENU); }), "< Back to Settings");
}

double rearSum() {
  const uint8_t* p = strip.rearPixels();
  double s = 0;
  for (int i = 0; i < 43 * 3; i++) s += p[i];
  return s;
}

SCENARIO(rear_strip) {
  bootCalibrated(21);
  run(1200);
  check(strip.rearMode() == LedStrips::REAR_MIRROR && rearSum() > 0 && strip.rearPixels() == strip.frontPixels(),
        "by default the rear strip shows the front picture");
  float both = battery::stripAmps();
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) &&
         (run(1300), pick(DVC_REAR, DVC_N, [] { return isOpen(REAR_STRIP_MENU); }))),
        "Rear Strip");
  run(1300);
  snap("rear strip setting");
  goTo(itemCenter(1, 2));
  run(1200);
  snap("rear strip: Off hovered");
  check(strip.rearMode() == LedStrips::REAR_OFF && rearSum() == 0,
        "hovering Off shows it at once: the rear strip is dark");
  check(runUntil([] { return isOpen(DEVICE_MENU); }, 6000) && settings.rearStripOff == 1,
        "Off is saved (and the Device list comes back)");
  run(1200);
  check(rearSum() == 0 && litPixels() == 43, "the rear strip stays dark; the front still shows the menu");
  float one = battery::stripAmps();
  printf("    LED current in the Settings menu: %.3f A with both strips, %.3f A with the rear strip off\n", both, one);
  check(one < both, "and the strips draw less");
  // it survives a restart
  saveNvs("nvs_rear.txt");
  world::nvs.clear();
  loadNvs("nvs_rear.txt");
  place(21);
  boot();
  run(800);
  check(settings.rearStripOff == 1 && strip.rearMode() == LedStrips::REAR_OFF && rearSum() == 0,
        "the setting is kept over a restart");
  // a game can draw the rear strip itself, for somebody facing it
  strip.setRearMode(LedStrips::REAR_OWN);
  strip.setRearPixelColor(5, 0xFF0000);
  {
    const uint8_t* p = strip.rearPixels();
    check(p != strip.frontPixels() && p[5 * 3 + 1] > 0 && p[5 * 3] == 0 && p[0] + p[1] + p[2] == 0,
          "a game can draw its own picture on the rear strip");
  }
  goScreen(MAIN_MENU);
  run(300);
  check(strip.rearMode() == LedStrips::REAR_OFF, "changing screen ends a game's own rear picture");
  // back to Mirror
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) &&
         (run(1300), pick(DVC_REAR, DVC_N, [] { return isOpen(REAR_STRIP_MENU); }))),
        "Rear Strip");
  check(pick(0, 2, [] { return isOpen(DEVICE_MENU); }) && settings.rearStripOff == 0, "Mirror is saved");
  run(800);
  check(rearSum() > 0, "the rear strip shows the front picture again");
}

SCENARIO(names) {
  // 1. a device with saved data from an earlier version
  loadNvs(CALIBRATED);
  world::nvs["cfg"]["name"] = "TILTRAIL-1";
  world::nvs["lumen"]["high"] = "41";
  world::nvs["scores"]["lava2"] = "77";
  world::nvs["cfg"]["ssid"] = "home";
  place(21);
  boot();
  snap("boot screen");
  check(drew("TiltRail OS"), "the boot screen says TiltRail OS");
  check(drew(FW_VERSION), "with the version number");
  check(isOpen(MAIN_MENU) && rails::state == rails::READY, "the saved calibration is in use (no new one is asked for)");
  check(lumenChase::best() == 41 && bestScore("lava2", 0) == 77, "saved bests carry over");
  check(world::hostName == "TILTRAIL-1", "the network name follows");
  check(world::serialLog.find(std::string("TiltRail OS ") + FW_VERSION) != std::string::npos &&
            world::serialLog.find("Type h for a list of commands.") != std::string::npos,
        "the console says TiltRail OS and how to get help");
  run(1500);
  snap("main menu: title");
  lift();
  run(2000);
  // 2. the logo scene spells the new name
  check(runUntil([] { return idleScenes::on; }, 4000), "attract starts");
  idleScenes::scene = 4;
  idleScenes::sceneStart = millis();
  for (int k = 0; k < 6; k++) {
    static const int at[6] = {700, 1500, 2300, 3300, 5100, 5500};
    runUntil([&] { return millis() - idleScenes::sceneStart >= (uint32_t)at[k] || idleScenes::scene != 4; }, 7000);
    if (idleScenes::scene == 4)
      snap(k < 3 ? "logo: letters landing" : k == 3 ? "logo: TiltRail" : "logo: letters fall away");
  }
  check(drew("\tT") && drew("\tR") && drew("\ta"), "the logo scene draws the letters of TiltRail");
  // 3. About and WiFi setup
  place(38);
  check(runUntil([] { return isOpen(MAIN_MENU) && present; }, 3000), "ball back");
  check(pick(3, 4, [] { return isOpen(ABOUT); }), "About");
  run(1500);
  snap("about");
  check(drew((std::string("TiltRail OS ") + FW_VERSION).c_str()), "About shows the OS name with the version");
  run(9000);
  check(drew("github.com/Andy-Hale") && drew("repo: TiltRail"), "About points at the TiltRail repository");
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21);
  run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(openOnline(ONL_WIFI, [] { return isOpen(WIFI_SETUP); }), "WiFi Setup");
  run(400);
  snap("wifi setup");
  check(world::apName == "TILTRAIL-SETUP" && drew("join: TILTRAIL-SETUP"),
        "the setup access point is TILTRAIL-SETUP, and the screen says so");
  check(!strcmp(FW_DEVICE, DEVICE == DEV_G2   ? "g2"
                           : DEVICE == DEV_E2 ? "e2"
                                              : "s3"),
        "the update entry is this device's own");
  check(!strcmp(RELEASES, "https://github.com/Andy-Hale/TiltRail/releases/"),
        "Check Update asks the TiltRail repository");
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  // 4. a name somebody chose is left alone; a brand-new unit starts as TILTRAIL-1
  world::nvs["cfg"]["name"] = "ZIPPY-OTTER";
  place(21);
  boot();
  check(!strcmp(settings.name, "ZIPPY-OTTER"), "a chosen name is not changed");
  world::nvs.clear();
  boot();
  check(!strcmp(settings.name, "TILTRAIL-1"), "a new unit is TILTRAIL-1");
  // 5. waking from sleep
  loadNvs(CALIBRATED);
  place(21);
  boot(ESP_SLEEP_WAKEUP_EXT0);
  snap("boot screen after sleep");
  check(drew("GOOD MORNING"), "waking from sleep still says GOOD MORNING");
}

SCENARIO(text_stress) {
  // the longest name, the biggest numbers
  loadNvs(CALIBRATED);
  world::nvs["cfg"]["name"] = "PLASMA-WOMBAT-9";
  world::nvs["lumen"]["high"] = "999";
  world::nvs["scores"]["lava2"] = "9999";
  world::nvs["scores"]["tracer"] = "9999";
  world::nvs["scores"]["summit"] = "9";
  world::usb = true;
  world::chg = true;
  world::vbat = 4.25;
  world::wifiUp = true;
  place(40);
  boot();
  check(pick(3, 4, [] { return isOpen(ABOUT); }), "About");
  run(1500);
  snap("about, long name");
  run(8000);
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21);
  run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) &&
         (run(1300), pick(DVC_NAME, DVC_N, [] { return isOpen(DEVICE_NAME_MENU); }))),
        "Device Name");
  run(1500);
  snap("device name, long name");
  check(pick(NAME_CUSTOM, NAME_N, [] { return isOpen(TEXT_ENTRY); }), "Type Custom");
  run(200);
  strcpy(textEntry::text, "PLASMA-WOMBAT-9");
  run(1500);
  snap("name entry, full buffer");
  check(nameType('K'), "a group and a letter can be picked with the name full");
  check(strlen(textEntry::text) == 15, "a 16th letter is not added");
  run(1300);
  snap("name entry, after trying a 16th letter");
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  // result screens with big numbers
  lava::score = 12345;
  lava::bestScoreNow = 12345;
  lava::wave = 23;
  lava::newBest = false;
  lava::phase = lava::BURNING;
  lava::phaseStart = millis() - 1300;
  screen = &LAVA;
  entered = true;
  place(10);
  run(400);
  snap("lava result, big numbers");
  lava::phase = lava::PLAY;
  lava::phaseStart = millis() - 9999000;
  lava::embers = 99;
  lava::heat = 100;
  lava::wave = 23;
  lava::bannerUntil = 0;
  lava::lastText = 0;
  lava::drawText(millis());
  snap("lava play, big numbers");
  lava::bannerUntil = millis() + 1000;
  lava::drawText(millis());
  snap("lava wave banner");
  showMessage("ROUND DONE", "123 strokes, par 18 (+105). best 99");
  showMessage("TEAM SCORE 9999", "together 100% of the time. best 9999");
  showMessage("LEADER WINS", "average gap 8.0 LEDs. under 3.0: follower wins");
  showMessage("PLAYER 2 WINS", "P1 25.0 s   P2 24.9 s. lowest time wins");
  snap("quick draw result, long");
  showMessage("CHECK JUMPERS", "rail top reads 3150 mV (2800 max). see README R8/R9 table");
  snap("jumper warning, long");
  showMessage("CHECK JUMPERS", "low end reads 149 mV (150 min). see README R8/R9 table");
  showMessage("SLEEPING", "battery empty - charge me");
  snap("sleep message");
  showMessage("CAN'T SLEEP", "no IMU found to wake it");
  showMessage("UP TO DATE", "v8.0.0 G2 is current");
  showMessage("CHECK TRACK", "worst near LED 41. 39 LEDs flagged");
  showMessage("FOLLOW THE PACER", "pass 4 of 4: nice and steady");
  snap("rail check pass text");
}
