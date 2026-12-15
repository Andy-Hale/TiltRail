// Calibrate, rails that are swapped, worn, or dirty, and the tools that look after them.
#pragma once
#include "player.h"

// How far the firmware's idea of the ball is from the truth, over the whole rail.
double positionError() {
  double worst = 0;
  for (double x : {0.0, 3.0, 10.5, 21.0, 30.0, 39.0, 42.0}) {
    goTo(x);
    run(2600);
    double e = std::fabs(ballPos - ball.x);
    if (e > worst) worst = e;
  }
  return worst;
}

void toMenuWithBall(double x) {
  place(x);
  level();
  check(runUntil([] { return isOpen(MAIN_MENU) && present && !idleScenes::on; }, 5000),
        "the menu is up with the ball on");
}

// Go through Calibrate the way a person would. Returns true if it ended saved.
bool doCalibration(bool expectForced) {
  check(isOpen(CALIBRATE), "Calibrate is on screen");
  check(calibrate::required == expectForced,
        expectForced ? "Calibrate is the required kind" : "Calibrate is the optional kind");
  run(700);
  snap("calibrate: why");
  check(runUntil([] { return calibrate::phase == calibrate::LEFT_END; }, 4000), "reaches step 1");
  run(400);
  snap("calibrate step 1 (ball mid-rail)");
  tilt(-70);
  check(runUntil([] { return calibrate::phase == calibrate::RIGHT_END; }, 9000), "left end accepted");
  snap("calibrate step 2");
  tilt(70);
  check(
      runUntil([] { return calibrate::phase == calibrate::TRY || calibrate::phase == calibrate::CHECK_JUMPERS; }, 9000),
      "right end accepted");
  if (calibrate::phase == calibrate::CHECK_JUMPERS) {
    snap("calibrate: jumper warning");
    runUntil([] { return calibrate::phase == calibrate::TRY; }, 6000);
  }
  snap("calibrate: try it");
  goTo(30);
  run(1500);
  goTo(12);
  run(1500);
  snap("calibrate: trying");
  check(runUntil([] { return calibrate::phase == calibrate::SAVE; }, 5000), "reaches save / redo");
  goTo(21);
  run(600);
  snap("calibrate: save?");
  bool saved = runUntil([] { return isOpen(MESSAGE); }, 8000) && calibrate::saved;
  snap("calibrate: done");
  runUntil([] { return !isOpen(CALIBRATE) && !isOpen(MESSAGE); }, 4000);
  return saved;
}

SCENARIO(first_boot) {
  place(20);
  boot();
  check(rails::state == rails::NEED_CALIBRATION || isOpen(CALIBRATE), "a first boot asks for calibration");
  check(rails::firstEver, "it knows nothing was ever saved");
  check(doCalibration(true), "the calibration was saved");
  check(isOpen(MAIN_MENU), "back at the main menu");
  check(rails::state == rails::READY && rails::active == 0, "slot 0 is in use");
  printf("    cal left %.0f right %.0f (model: 3983 / 515), presence above %u mV, top %u mV\n", calibration.leftEnd,
         calibration.rightEnd, calibration.touchMv, rails::slot[0].topMv);
  double e = positionError();
  printf("    worst position error %.2f LED\n", e);
  check(e < 0.35, "position is within 0.35 LED everywhere");
  // the far left end selects the first item, the far right end the last
  tilt(-70);
  run(1500);
  check(runUntil([] { return isOpen(GAMES_MENU); }, 6000), "ball at the left end stop selects Games (item 0)");
  run(300);
  snap("games menu after left-end select");
  tilt(70);
  check(runUntil([] { return isOpen(MAIN_MENU); }, 9000), "ball at the right end stop selects < Back (last item)");
  saveNvs(CALIBRATED);
}

SCENARIO(new_rails) {
  loadNvs(CALIBRATED);
  world::rail.ohms = 6600;  // a different rail module
  place(15);
  boot();
  check(isOpen(CALIBRATE) && calibrate::required && !rails::firstEver,
        "different rails: calibration is required, as 'new rails'");
  check(doCalibration(true), "saved");
  check(rails::active == 1 && rails::savedPairs() == 2, "the new module got its own slot");
  double e = positionError();
  printf("    worst position error on the new rails %.2f LED\n", e);
  check(e < 0.35, "position within 0.35 LED on the new rails");
  saveNvs("nvs_two_modules.txt");
}

SCENARIO(swap_back) {
  loadNvs("nvs_two_modules.txt");
  place(15);
  boot();
  check(rails::state == rails::READY && rails::active == 0 && isOpen(MAIN_MENU),
        "the first module is recognized again, no calibration");
  double e = positionError();
  check(e < 0.35, "and its own calibration is in use");
}

SCENARIO(warm_rails) {
  loadNvs("nvs_two_modules.txt");
  world::rail.ohms = 5200 * 1.06;
  place(15);
  boot();
  check(rails::state == rails::READY && rails::active == 0, "rails 6 % up in resistance (warm) still match their slot");
}

SCENARIO(low_battery_boot) {
  loadNvs("nvs_two_modules.txt");  // the module used last is the second one (6.6 k)
  world::rail.ohms = 6600;
  world::vbat = 3.22;  // the 3.3 V rail sags, and the top voltage with it
  place(15);
  boot();
  check(!isOpen(CALIBRATE), "a nearly flat cell does not trigger 'new rails'");
  check(rails::active == 1, "the module used last stays in use");
  double e = positionError();
  printf("    low-battery position error %.2f LED\n", e);
  check(e < 0.35, "position still good on a sagging 3.3 V rail (ratiometric)");
}

SCENARIO(low_battery_swap) {
  // the worst case of that rule: the module is swapped while the cell is nearly flat
  loadNvs("nvs_two_modules.txt");
  world::rail.ohms = 5200;
  world::vbat = 3.22;
  place(15);
  boot();
  check(!isOpen(CALIBRATE) && rails::active == 1, "the other module's calibration is used for now");
  double e = positionError();
  printf("    wrong module's calibration at low battery: position error %.2f LED\n", e);
  check(e < 1.0, "and costs under 1 LED");
}

SCENARIO(no_rails) {
  loadNvs(CALIBRATED);
  world::rail.fitted = false;
  boot();
  check(rails::state == rails::NO_RAILS && isOpen(MAIN_MENU), "no rail module: no calibration demanded");
  check(runUntil([] { return idleScenes::on; }, 4000), "attract runs");
  run(1500);
  snap("no rails fitted");
  world::rail.fitted = true;
  place(21);
  lift();
  check(runUntil([] { return rails::state == rails::READY; }, 5000), "plugging the module back in is noticed");
}

SCENARIO(calibration_refused) {
  // a ball left in the middle (or a child holding it there) cannot calibrate
  place(20);
  boot();
  check(isOpen(CALIBRATE), "required calibration");
  level();
  run(9000);
  check(calibrate::phase == calibrate::LEFT_END, "a ball resting mid-rail is not accepted as an end");
  snap("calibrate: mid-rail hint");
  // three failed tries -> the estimate, so the device is never locked
  for (int k = 0; k < 3; k++) {
    tilt(-70);
    runUntil([] { return calibrate::phase == calibrate::RIGHT_END; }, 9000);
    tilt(70);
    runUntil([] { return calibrate::phase == calibrate::SAVE; }, 20000);
    tilt(70);  // ...and never go to the save zone
    runUntil([k] { return calibrate::failures > k; }, 40000);
  }
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "after 3 failed tries the menu opens anyway");
  check(rails::state == rails::ESTIMATED, "on the estimate");
  goTo(21);
  run(600);
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) &&
         (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))),
        "menus work on the estimate");
  double e = positionError();
  printf("    position error on the estimate alone %.2f LED\n", e);
  check(e < 2.0, "the estimate is within 2 LEDs");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "back to the menu");
  place(21);
  // the estimate reads past the end stops, so the menu offers Calibrate once
  if (runUntil([] { return isOpen(CONFIRM); }, 1500)) {
    printf("    on the estimate, the menu offered Calibrate\n");
    run(500);
    snap("estimate: recalibrate? prompt");
    tilt(80);
    check(runUntil([] { return isOpen(MAIN_MENU); }, 9000), "no: back to the menu");
    goTo(21);
    run(800);
  }
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games opens on the estimate");
}

SCENARIO(calibrate_from_tools) {
  loadNvs(CALIBRATED);
  place(21);
  boot();
  // tap rescue: 5 taps
  for (int k = 0; k < 5; k++) {
    lift();
    run(500);
    place(21);
    run(500);
  }
  check(isOpen(CALIBRATE) && !calibrate::required, "5 taps of the ball start Calibrate");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves it");
  check(std::fabs(calibration.leftEnd - rails::slot[0].left) < 1 && rails::state == rails::READY,
        "and the old calibration stays");
  // through the menus, then redo once, then save
  toMenuWithBall(30);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  check(pick(0, 6, [] { return isOpen(CALIBRATE); }), "Calibrate");
  check(!calibrate::required, "optional kind");
  float before = rails::slot[0].left;
  check(doCalibration(false), "saved from Tools");
  check(isOpen(TOOLS_MENU), "returns to Tools");
  check(rails::canUndo() && std::fabs(rails::slot[0].oldLeft - before) < 0.5f, "the one before is kept for Undo");
  // Undo Calibrate
  check(pick(3, 6, [] { return isOpen(CONFIRM); }), "Undo Calibrate asks first");
  run(400);
  snap("undo calibrate: are you sure");
  goTo(confirm::yesPlace);
  check(runUntil([] { return !isOpen(CONFIRM); }, 9000) && isOpen(MESSAGE), "holding on red confirms");
  snap("undo done");
  check(std::fabs(rails::slot[0].left - before) < 0.5f, "the earlier calibration is back");
}

void finishCalibration() {
  runUntil([] { return calibrate::phase == calibrate::SAVE; }, 20000);
  goTo(21);
  check(runUntil([] { return calibrate::saved; }, 20000), "the calibration is saved");
  runUntil([] { return isOpen(MAIN_MENU); }, 5000);
  for (double x : {5.0, 15.0, 30.0, 38.0}) {
    goTo(x);
    run(1800);
    check(std::fabs(ball.x - ballPos) < 1, "the light is where the ball is");
  }
}

SCENARIO(calibrate_wrong_end) {
  place(20);
  boot();
  check(isOpen(CALIBRATE), "calibration required");
  tilt(70);  // to the right, not to the green light
  check(!runUntil([] { return calibrate::phase == calibrate::RIGHT_END; }, 5500),
        "the wrong end is not taken for the green one");
  snap("calibrate: wrong end");
  check(drew("is the ball at the"), "the screen asks about it");
  tilt(-70);
  check(runUntil([] { return calibrate::phase == calibrate::RIGHT_END; }, 5000), "the green end is accepted as usual");
  tilt(70);
  finishCalibration();
}

SCENARIO(calibrate_reversed) {
  std::swap(world::rail.topAt, world::rail.endAt);  // rails wired the other way round
  place(20);
  boot();
  tilt(-70);
  check(runUntil([] { return calibrate::phase == calibrate::RIGHT_END; }, 12000),
        "reversed rails can be calibrated, with a longer hold");
  tilt(70);
  finishCalibration();
}

SCENARIO(tap_rescue) {
  bootCalibrated(21);
  // ordinary handling at the main menu must not start Calibrate
  for (int k = 0; k < 3; k++) {
    lift();
    run(700);
    place(10 + 8 * k);
    run(900);
  }
  check(!isOpen(CALIBRATE), "three taps do nothing");
  lift();
  run(9000);
  place(21);
  run(400);
  // five quick taps do
  for (int k = 0; k < 5 && !isOpen(CALIBRATE); k++) {
    lift();
    run(450);
    place(21);
    run(450);
  }
  check(isOpen(CALIBRATE) && !calibrate::required, "five taps in 8 s at the main menu open Calibrate");
  check(doCalibration(false), "and it can be finished from there");
  // a wildly wrong calibration can be escaped the same way (the menu itself may be unusable)
  calibration.leftEnd = 2300;
  calibration.rightEnd = 1900;  // the whole rail now reads as a few LEDs
  lift();
  run(1500);
  place(21);
  run(300);
  for (int k = 0; k < 5 && !isOpen(CALIBRATE); k++) {
    lift();
    run(450);
    place(21);
    run(450);
  }
  check(isOpen(CALIBRATE), "the taps work whatever the position reads");
}

SCENARIO(drift) {
  bootCalibrated(21);
  // the rails now read about 3 LEDs further left than the calibration says
  calibration.leftEnd -= 250;
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) &&
         (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))),
        "Rainbow Play");
  for (int k = 0; k < 3; k++) {
    tilt(-70);
    run(2500);
    goTo(20);
    run(2500);
  }
  printf("    ball at the left stop reads %.1f LEDs; counted %d times\n", readingToLeds(3987), rails::pastEndCount);
  check(rails::pastEndCount >= 3, "readings beyond the end stop are counted");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "back to the menu");
  place(21);
  check(runUntil([] { return isOpen(CONFIRM); }, 4000), "the main menu asks once whether to recalibrate");
  run(500);
  snap("recalibrate? prompt");
  tilt(70);
  check(runUntil([] { return isOpen(MAIN_MENU); }, 9000), "no: back to the menu");
  goTo(21);
  run(600);
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) &&
         (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))),
        "Rainbow Play again");
  for (int k = 0; k < 3; k++) {
    tilt(-70);
    run(2500);
    goTo(20);
    run(2500);
  }
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21);
  run(1500);
  check(isOpen(MAIN_MENU), "and it does not ask again this session");
  // saying yes goes to Calibrate
  lift();
  run(1500);
  rails::askedToRecalibrate = false;
  place(21);
  check(runUntil([] { return isOpen(CONFIRM); }, 4000), "asked again (new session)");
  run(200);
  goTo(confirm::yesPlace);
  check(runUntil([] { return isOpen(CALIBRATE); }, 12000), "yes: Calibrate opens");
  check(!calibrate::required, "as the optional kind");
  rails::apply();  // (puts back the saved calibration, which this test changed)
  check(doCalibration(false), "saved");
  check(rails::pastEndCount == 0 && !rails::askedToRecalibrate, "a saved calibration starts the drift watch again");
}

struct RollMeasure {
  double errLeft, errRight, sdLeft, contactPct, score;
};

// Rolls the ball from end to end as a person does, and compares the firmware's position with the real
// one while it moves. A positive error is to the right of the ball.
RollMeasure measureRolling(int passes = 6) {
  double sL = 0, s2L = 0, nL = 0, sR = 0, nR = 0;
  uint32_t g0 = contact.gaps, r0 = samplesTaken, rs0 = contact.rolling, rb0 = contact.bad;
  perLoop = [&] {
    if (!present || std::fabs(ball.v) < 3.0) return;
    double e = ballPos - ball.x;
    if (ball.x < 12) {
      sL += e;
      s2L += e * e;
      nL++;
    } else if (ball.x > 30) {
      sR += e;
      nR++;
    }
  };
  for (int k = 0; k < passes; k++) {
    goTo(k % 2 ? 2.0 : 40.0);
    run(3200);
  }
  perLoop = nullptr;
  RollMeasure m;
  m.errLeft = nL ? sL / nL : 0;
  m.errRight = nR ? sR / nR : 0;
  m.sdLeft = nL ? std::sqrt(std::max(0.0, s2L / nL - m.errLeft * m.errLeft)) : 0;
  m.contactPct = 100.0 * (1.0 - (double)(contact.gaps - g0) / (double)(samplesTaken - r0));
  m.score = contactScore(contact.rolling - rs0, contact.bad - rb0);
  return m;
}

// How long a menu item takes to pick, in ms (0 = not within the limit).
uint32_t timeToPick(int item, int count, const Screen& want, uint32_t limitMs = 20000) {
  uint32_t t0 = millis();
  goTo(itemCenter(item, count));
  if (!runUntil([&] { return isOpen(want); }, limitMs)) return 0;
  return millis() - t0;
}

// Dirt makes the ball read too far to the right while it rolls (see world.h). The games have to stay playable.
SCENARIO(dirty_rails) {
  bootCalibrated(21);
  const double dirts[] = {0.0, 0.1, 0.3, 1.0};
  RollMeasure r[4];
  for (int k = 0; k < 4; k++) {
    world::rail.dirt = dirts[k];
    place(21);
    run(1500);
    r[k] = measureRolling();
    printf(
        "    dirt %.1f: while rolling, the reading is off by %+.2f LED at the left end (sd %.2f), %+.2f at the right end | "
        "contact score %.1f %%, readings in contact %.1f %%\n",
        dirts[k], r[k].errLeft, r[k].sdLeft, r[k].errRight, r[k].score, r[k].contactPct);
  }
  check(std::fabs(r[0].errLeft) < 0.5 && std::fabs(r[0].errRight) < 0.5,
        "clean rails: the light is within half an LED of a rolling ball");
  check(r[0].score >= CONTACT_GOOD, "clean rails score as clean");
  check(r[3].score < CONTACT_FAIR, "rails as dirty as the first G2's score as 'wipe now'");
  check(r[1].score > r[2].score && r[2].score > r[3].score, "the contact score falls as the rails get dirtier");
  check(r[3].errLeft > 0 && r[3].errLeft > 2.0 * r[3].errRight,
        "dirty rails read toward the tail, and most at the head end (as on the G2)");
  check(r[3].errLeft < 5.0, "dirty rails: the head-end shift is under 5 LEDs");
  // a steady hand can still use the menus on dirty rails
  world::rail.dirt = 1.0;
  int ok = 0;
  uint32_t total = 0;
  for (int k = 0; k < 6; k++) {
    lift();
    run(4500);
    place(30);
    runUntil([] { return isOpen(MAIN_MENU) && present; }, 3000);
    uint32_t t = timeToPick(0, 4, GAMES_MENU);
    if (t) {
      ok++;
      total += t;
    }
  }
  printf("    dirty rails, steady hand: Games (the head-end item) picked %d of 6 times, %u ms on average\n", ok,
         ok ? total / ok : 0);
  check(ok == 6, "the head-end menu item can be picked on dirty rails");
  // the at-rest reading comes back to the ball
  goTo(6);
  run(1500);
  level();
  run(6000);
  printf("    dirty rails, ball left to rest near LED 6: the reading is %+.2f LED from it\n", ballPos - ball.x);
  check(std::fabs(ballPos - ball.x) < 1.6, "at rest the reading returns to the ball");
  world::rail.dirt = 0;
}

void runRailCheck(double dirt) {
  check(pick(1, 6, [] { return isOpen(RAIL_CHECK); }), "Rail Check");
  world::rail.dirt = dirt;
  perLoop = [] {
    using namespace railCheck;
    if (phase == TO_START || phase == READY)
      goTo(startPlace());
    else if (phase == PASS)
      goTo(guide + (toRight ? 2.0 : -2.0));
  };
  check(runUntil([] { return railCheck::phase == railCheck::RESULT; }, 120000), "four passes finish");
  perLoop = nullptr;
}

// Rail Check and the Contact Meter, on dirty and on clean rails.
SCENARIO(contact_tools) {
  bootCalibrated(30);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  for (int i = 0; i < 6; i++) {
    goTo(itemCenter(i, 6));
    run(1200);
    if (i == 2) snap("tools: Contact Meter hovered");
    goTo(itemCenter(i, 6) + 1.3);
    run(200);
  }
  // clean rails
  runRailCheck(0);
  run(300);
  snap("rail check result: clean rails");
  printf("    Rail Check, clean rails: contact score %.1f %%\n", railCheck::score);
  check(railCheck::score >= CONTACT_GOOD && drew("rails clean"), "clean rails: Rail Check says so");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 17000), "back in Tools");
  // dirty rails
  runRailCheck(1.0);
  run(300);
  snap("rail check result: dirty rails");
  printf("    Rail Check, dirty rails: contact score %.1f %%\n", railCheck::score);
  check(railCheck::score < CONTACT_FAIR && drew("wipe the rails"), "dirty rails: Rail Check says to wipe them");
  check(world::serialLog.find(">> Rail Check: contact score") != std::string::npos,
        "and prints the score on the console");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 17000), "back in Tools");
  // the Contact Meter
  check(pick(2, 6, [] { return isOpen(CONTACT_METER); }), "Contact Meter opens");
  run(600);
  snap("contact meter: before rolling");
  for (int k = 0; k < 4; k++) {
    goTo(k % 2 ? 4.0 : 38.0);
    run(2500);
    if (k == 1) snap("contact meter: dirty rails");
  }
  printf("    Contact Meter, dirty rails: shows %.0f %%\n", contactMeter::shown);
  check(contactMeter::hasRolled && contactMeter::shown < CONTACT_FAIR && drew("wipe rails and ball"),
        "dirty rails: the meter reads low and says to wipe");
  world::rail.dirt = 0;
  for (int k = 0; k < 4; k++) {
    goTo(k % 2 ? 4.0 : 38.0);
    run(2500);
  }
  snap("contact meter: clean rails");
  printf("    Contact Meter, clean rails: shows %.0f %%\n", contactMeter::shown);
  check(contactMeter::shown >= CONTACT_GOOD, "clean rails: the meter reads clean within a few rolls");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves the meter");
}

SCENARIO(rail_check) {
  bootCalibrated(21);
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) &&
         (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))),
        "Rainbow Play opens");
  run(800);
  snap("rainbow play");
  goTo(10);
  run(1500);
  {
    const uint8_t* px = strip.frontPixels();
    int best = 0, bi = -1;
    for (int i = 0; i < 43; i++) {
      int v = px[i * 3] + px[i * 3 + 1] + px[i * 3 + 2];
      if (v > best) {
        best = v;
        bi = i;
      }
    }
    printf("    Rainbow Play: ball at %.2f, brightest LED %d\n", ball.x, bi);
    check(std::abs(bi - (int)std::lround(ball.x)) <= 0, "the glow is centered on the ball");
  }
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lift to leave");
  // Rail Check from Tools
  place(30);
  runUntil([] { return present && isOpen(MAIN_MENU); }, 2000);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  check(pick(1, 6, [] { return isOpen(RAIL_CHECK); }), "Rail Check");
  run(800);
  snap("rail check: intro");
  perLoop = [] {
    using namespace railCheck;
    if (phase == TO_START || phase == READY)
      goTo(startPlace());
    else if (phase == PASS)
      goTo(guide + (toRight ? 2.0 : -2.0));
  };
  check(runUntil([] { return railCheck::phase == railCheck::PASS; }, 9000), "first pass");
  run(2500);
  snap("rail check: following the pacer");
  check(runUntil([] { return railCheck::phase == railCheck::RESULT; }, 90000), "four passes finish");
  perLoop = nullptr;
  snap("rail check: result");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 17000), "Rail Check returns to Tools");
}
