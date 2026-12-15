// Scenarios for what goes wrong in real hands: a cable plugged in at a bad moment, a bump in
// a bag, the wrong end first, a ball that is lifted or sits on an edge.
#pragma once

// ================================================================= SLEEP
static void emptyBattery(bool plugIn) {
  bootCalibrated(21); run(1000);
  simw::vbat = 2.85;
  // the cable goes in while "charge me" is still on the screen
  static uint64_t shownAt; shownAt = 0;
  simw::everyMs = [plugIn] {
    if (!shownAt && drew("charge me")) shownAt = simw::us;
    if (plugIn && shownAt && simw::us - shownAt > 600000) simw::usb = true;
  };
  bool slept = false;
  try { run(120000); } catch (simw::Sleep&) { slept = true; }
  simw::everyMs = nullptr;
  check(slept, "an empty battery puts the device to sleep");
  check(!simw::ext0Armed, "a movement does not wake it: that would empty the cell further");
  check(simw::ext1Armed, "plugging in USB wakes it");
}
static void sc_empty_battery()      { emptyBattery(false); }
static void sc_empty_battery_plug() { emptyBattery(true); }

static void sc_bump_wake() {
  nvsLoad(NVS_CAL);
  // in a bag: a movement wakes it, and nobody places a ball
  boot(ESP_SLEEP_WAKEUP_EXT0);
  uint32_t t0 = millis(); bool slept = false;
  try { run(8 * 60 * 1000); } catch (simw::Sleep& s) { slept = s.motionWake; }
  printf("    woken by a bump, no ball: awake for %.0f s\n", (millis() - t0) / 1000.0);
  check(slept && millis() - t0 < 45000, "woken by a bump, it goes back to sleep within 45 s");
#if !DEVICE_G2
  uint32_t sounds = synth::kicks;
  boot(ESP_SLEEP_WAKEUP_EXT0);
  check(synth::kicks == sounds, "the next bump wakes it quietly");
#else
  boot(ESP_SLEEP_WAKEUP_EXT0);
#endif
  // somebody has picked it up: with a ball on the rails it stays awake as usual
  run(5000); place(21); run(1000); lift();
  t0 = millis(); slept = false;
  try { run(8 * 60 * 1000); } catch (simw::Sleep&) { slept = true; }
  check(slept && millis() - t0 >= 290000, "once a ball has been placed, the idle time is 5 minutes again");
}

// ================================================================= CALIBRATE
static void finishCalibration() {
  runUntil([] { return calib::st == calib::PICK; }, 20000);
  goTo(21);
  check(runUntil([] { return calib::saved; }, 20000), "the calibration is saved");
  runUntil([] { return scr == SCR_MENU; }, 5000);
  for (double x : {5.0, 15.0, 30.0, 38.0}) {
    goTo(x); run(1800);
    check(std::fabs(ball.x - ballP) < 1, "the light is where the ball is");
  }
}
static void sc_calibrate_wrong_end() {
  place(20); boot();
  check(scr == SCR_CAL, "calibration required");
  tilt(70);                                                // to the right, not to the green light
  check(!runUntil([] { return calib::st == calib::END_B; }, 5500), "the wrong end is not taken for the green one");
  snap("calibrate: wrong end");
  check(drew("is the ball at the"), "the screen asks about it");
  tilt(-70);
  check(runUntil([] { return calib::st == calib::END_B; }, 5000), "the green end is accepted as usual");
  tilt(70);
  finishCalibration();
}
static void sc_calibrate_reversed() {
  std::swap(simw::rail.fTop, simw::rail.fBot);             // rails wired the other way round
  place(20); boot();
  tilt(-70);
  check(runUntil([] { return calib::st == calib::END_B; }, 12000), "reversed rails can be calibrated, with a longer hold");
  tilt(70);
  finishCalibration();
}

// ================================================================= GAME RULES
static int playChase(bool lifts) {
  static uint32_t liftedAt; static float aim; static bool lifting;
  liftedAt = 0; aim = -1; lifting = lifts;
  place(21); check(openGame(0, SCR_CHASE), "Lumen Chase opens");
  runUntil([] { return chase::st == chase::PLAY; }, 12000);
  uint32_t t0 = millis();
  perLoop = [] {
    if (chase::st != chase::PLAY) return;
    if (!lifting) { goTo(chase::zoneC); return; }
    // lift the ball, take a moment to aim, and drop it into the zone
    if (chase::zoneC != aim) { aim = chase::zoneC; lift(); liftedAt = millis(); }
    else if (!ball.on && millis() - liftedAt >= 700) place(aim);
  };
  runUntil([] { return chase::st == chase::GAMEOVER; }, 400000);
  perLoop = nullptr;
  printf("    Lumen Chase, %s: %d points in %.0f s\n", lifts ? "lifting the ball and dropping it in" : "rolling the ball", chase::score, (millis() - t0) / 1000.0);
  check(millis() - t0 < 75000, "the round takes 70 s, however the ball is moved");
  return chase::score;
}
static void sc_chase_lift() {
  bootCalibrated(21);
  int rolling = playChase(false);
  if (scr != SCR_MENU) { lift(); runUntil([] { return scr == SCR_MENU; }, 12000); }
  int lifting = playChase(true);
  check(lifting <= rolling, "lifting the ball is no better than rolling it");
}
static void sc_summit_edge() {
  bootCalibrated(28);
  check(openGame(3, SCR_SUMMIT), "Summit Putt opens");
  runUntil([] { return summit::st == summit::HOLE; }, 5000); run(300);
  int worst = 0;
  for (double off = -0.6; off <= 0.61 && summit::st == summit::HOLE; off += 0.05) {
    double edge = summit::pin + summit::tol + off; if (edge > 40) edge = summit::pin - summit::tol - off;
    place(21); run(400);
    int before = summit::totalStrokes + summit::strokes;
    place(edge); goTo(edge);                               // steadied by hand, right on the edge of the green
    run(8000);
    worst = std::max(worst, summit::totalStrokes + summit::strokes - before);
  }
  printf("    Summit Putt: a ball steadied on the green's edge costs up to %d stroke(s)\n", worst);
  check(worst <= 1, "a ball that trembles on the edge of the green counts as one stroke");
}
static void sc_quickdraw_lift() {
  bootCalibrated(21);
  check(openGame(5, SCR_DRAW), "Quick Draw opens");
  perLoop = [] { if (draw::st == draw::PROMPT) { if (!ball.on) place(21); goTo(21); } };
  check(runUntil([] { return draw::st == draw::ARM; }, 20000), "armed");
  perLoop = nullptr;
  lift();                                                  // before the flash, to drop it on the light afterwards
  runUntil([] { return draw::totals[0] > 0; }, 6000);
  check(draw::st != draw::FIRE && draw::totals[0] == 1500, "lifting the ball early is a false start");
}
