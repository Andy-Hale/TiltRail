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
#if HAS_SPEAKER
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
  runUntil([] { return calibrate::st == calibrate::PICK; }, 20000);
  goTo(21);
  check(runUntil([] { return calibrate::saved; }, 20000), "the calibration is saved");
  runUntil([] { return scr == SCR_MENU; }, 5000);
  for (double x : {5.0, 15.0, 30.0, 38.0}) {
    goTo(x); run(1800);
    check(std::fabs(ball.x - ballPos) < 1, "the light is where the ball is");
  }
}
static void sc_calibrate_wrong_end() {
  place(20); boot();
  check(scr == SCR_CAL, "calibration required");
  tilt(70);                                                // to the right, not to the green light
  check(!runUntil([] { return calibrate::st == calibrate::END_B; }, 5500), "the wrong end is not taken for the green one");
  snap("calibrate: wrong end");
  check(drew("is the ball at the"), "the screen asks about it");
  tilt(-70);
  check(runUntil([] { return calibrate::st == calibrate::END_B; }, 5000), "the green end is accepted as usual");
  tilt(70);
  finishCalibration();
}
static void sc_calibrate_reversed() {
  std::swap(simw::rail.fTop, simw::rail.fBot);             // rails wired the other way round
  place(20); boot();
  tilt(-70);
  check(runUntil([] { return calibrate::st == calibrate::END_B; }, 12000), "reversed rails can be calibrated, with a longer hold");
  tilt(70);
  finishCalibration();
}

// ================================================================= GAME RULES
static int playChase(bool lifts) {
  static uint32_t liftedAt; static float aim; static bool lifting;
  liftedAt = 0; aim = -1; lifting = lifts;
  place(21); check(openGame(0, SCR_CHASE), "Lumen Chase opens");
  runUntil([] { return lumenChase::st == lumenChase::PLAY; }, 12000);
  uint32_t t0 = millis();
  perLoop = [] {
    if (lumenChase::st != lumenChase::PLAY) return;
    if (!lifting) { goTo(lumenChase::zoneC); return; }
    // lift the ball, take a moment to aim, and drop it into the zone
    if (lumenChase::zoneC != aim) { aim = lumenChase::zoneC; lift(); liftedAt = millis(); }
    else if (!ball.on && millis() - liftedAt >= 700) place(aim);
  };
  runUntil([] { return lumenChase::st == lumenChase::GAMEOVER; }, 400000);
  perLoop = nullptr;
  printf("    Lumen Chase, %s: %d points in %.0f s\n", lifts ? "lifting the ball and dropping it in" : "rolling the ball", lumenChase::score, (millis() - t0) / 1000.0);
  check(millis() - t0 < 75000, "the round takes 70 s, however the ball is moved");
  return lumenChase::score;
}
static void sc_chase_lift() {
  bootCalibrated(21);
  int rolling = playChase(false);
  if (scr != SCR_MENU) { lift(); runUntil([] { return scr == SCR_MENU; }, 12000); }
  int lifting = playChase(true);
  check(lifting <= rolling * 1.15, "lifting the ball and aiming is worth about as much as rolling it");
}
static int summitStrokes() { return summitPutt::totalStrokes + (summitPutt::st == summitPutt::HOLE ? summitPutt::strokes : 0); }
static void sc_summit_edge() {
  bootCalibrated(28);
  check(openGame(3, SCR_SUMMIT), "Summit Putt opens");
  runUntil([] { return summitPutt::st == summitPutt::HOLE; }, 5000);
  // a ball held by hand on the edge of the green: it trembles by a third of an LED
  int worst = 0, tried = 0;
  for (double off = 0.6; off >= -0.61 && summitPutt::st == summitPutt::HOLE; off -= 0.05) {
    static double edge; edge = summitPutt::pin + summitPutt::tol + off; if (edge > 41) edge = summitPutt::pin - summitPutt::tol - off;
    lift(); run(600);
    int before = summitStrokes();
    place(edge);
    perLoop = [] { if (ball.on) ball.x = edge + 0.3 * std::sin(millis() * 0.02); };
    run(4000);
    perLoop = nullptr;
    worst = std::max(worst, summitStrokes() - before); tried++;
  }
  printf("    Summit Putt: a ball trembling on the green's edge costs up to %d stroke(s), %d places tried\n", worst, tried);
  check(tried >= 10 && worst == 1, "a ball that trembles on the edge of the green counts as one stroke");
}
static void sc_quickdraw_lift() {
  bootCalibrated(21);
  check(openGame(5, SCR_DRAW), "Quick Draw opens");
  perLoop = [] { if (quickDraw::st == quickDraw::PROMPT) { if (!ball.on) place(21); goTo(21); } };
  check(runUntil([] { return quickDraw::st == quickDraw::ARM; }, 20000), "armed");
  perLoop = nullptr;
  lift();                                                  // before the flash, to drop it on the light afterwards
  runUntil([] { return quickDraw::totals[0] > 0; }, 6000);
  check(quickDraw::st != quickDraw::FIRE && quickDraw::totals[0] == 1500, "lifting the ball early is a false start");
}

// ================================================================= WIFI SETUP
static void openWifiSetup() {
  if (!present) { place(21); runUntil([] { return present; }, 2000); run(300); }
  if (scr == SCR_MENU) check(pick(SET_IN_MAIN, 4, [] { return scr == SCR_SETTINGS; }), "Settings");
  check(openOnline(ONL_WIFI, [] { return scr == SCR_WIFI; }), "WiFi Setup"); run(300);
}
static void sc_wifi_setup() {
  bootCalibrated(21);
  strcpy(settings.wifiName, "old network"); strcpy(settings.wifiPassword, "old password"); saveSettings();
  // nobody joins: lifting the ball cancels, and the saved network stays
  openWifiSetup();
  check(simw::webUp && simw::webRequest("/").find("<form") != std::string::npos, "a phone gets the form");
  size_t pages = simw::webPages.size();
  lift(); check(runUntil([] { return scr == SCR_MENU; }, 6000), "with no phone connected, lifting the ball cancels");
  check(!simw::webUp && !strcmp(settings.wifiName, "old network"), "the setup network closes, and the saved one stays");
  // somebody puts the TiltRail down to type on the phone
  openWifiSetup();
  check(simw::webPages.size() == pages, "the second visit doesn't register the pages again");
  simw::phones = 1; run(1000); snap("wifi setup: phone connected"); lift(); run(30000);
  check(scr == SCR_WIFI && drew("phone connected"), "with a phone connected, WiFi Setup waits for it");
  simw::webRequest("/save", {{"s", ""}, {"p", ""}}); run(2000);
  check(simw::webAnswer.find("<form") != std::string::npos && !strcmp(settings.wifiName, "old network"), "an empty form doesn't erase the saved network");
  simw::webRequest("/save", {{"s", "home"}, {"p", "short"}}); run(2000);
  check(!strcmp(settings.wifiName, "old network"), "a password of fewer than 8 letters is refused");
  simw::webRequest("/save", {{"s", "home"}, {"p", "correct horse"}});
  check(simw::webAnswer.find("Saved") != std::string::npos, "the phone is told that it worked");
  bool restarted = false;
  try { run(3000); } catch (simw::Restart&) { restarted = true; }
  check(restarted, "the device restarts");
  // after the restart: is the password right? The ball is still off.
  simw::wifiUp = false; simw::wifiProblem = WL_DISCONNECTED; boot(); run(1500); snap("after the restart: connecting");
  check(!strcmp(settings.wifiName, "home") && !strcmp(settings.wifiPassword, "correct horse"), "the new login is saved");
  check(scr == SCR_NETSTAT && drew("connecting..."), "WiFi Status opens by itself");
  simw::wifiProblem = WL_CONNECT_FAILED; run(6000); snap("after the restart: wrong password");
  check(scr == SCR_NETSTAT && drew("wrong password?"), "and says when the password is refused");
  simw::wifiProblem = WL_NO_SSID_AVAIL; run(1000);
  check(drew("network not found"), "or when the network isn't there");
  simw::wifiUp = true; run(1500);
  check(drew("internet: yes"), "or that all is well");
  place(21); run(1000); lift(); check(runUntil([] { return scr == SCR_MENU; }, 6000), "lifting the ball leaves as usual");
  simw::phones = 0; boot();
  check(scr == SCR_MENU, "the next start is a normal one");
  // an open network shouldn't stay up all night
  openWifiSetup(); level();
  check(runUntil([] { return scr != SCR_WIFI; }, 11 * 60 * 1000) && !simw::webUp, "WiFi Setup closes by itself after 10 minutes");
  // a name with spaces can't be a network name
  strcpy(settings.name, "MY RAIL 2"); wifiTryConnect();
  check(simw::hostName == "MY-RAIL-2", "a device name with spaces joins the network with hyphens");
}

// ================================================================= BRIGHTNESS
static void sc_brightness_low_battery() {
  bootCalibrated(21);
  lift(); simw::vbat = 3.25; runUntil([] { return batteryLow; }, 30000);
  check(batteryLow, "the battery is low: the strips are dimmed");
  place(21); run(300);
  check(pick(SET_IN_MAIN, 4, [] { return scr == SCR_SETTINGS; }), "Settings");
  check(pick(SET_BRIGHT, SET_N, [] { return scr == SCR_BRIGHT; }), "Brightness");
  check(pick(5, 6, [] { return scr == SCR_SETTINGS; }), "the brightest setting");
  check(strip.getBrightness() == BRIGHT_LOWBATT, "a low battery still limits it");
  lift(); simw::vbat = 3.95; runUntil([] { return !batteryLow; }, 60000);
  check(strip.getBrightness() == MAX_BRIGHTNESS, "charged again, the strips get the brightness that was chosen");
  boot();
  check(strip.getBrightness() == MAX_BRIGHTNESS, "also after a restart");
}
static void sc_chase_again() {
  bootCalibrated(21);
  check(openGame(0, SCR_CHASE), "Lumen Chase opens");
  runUntil([] { return lumenChase::st == lumenChase::PLAY; }, 12000);
  check(runUntil([] { return lumenChase::st == lumenChase::GAMEOVER; }, 80000), "the round ends");
  run(1000); snap("chase: game over"); level(); run(6000); snap("chase: again?");
  check(lumenChase::st == lumenChase::GAMEOVER && litPixels() > 0, "a ball left where it is doesn't start a new round");
  goTo(againPad.c);
  check(runUntil([] { return lumenChase::st == lumenChase::COUNTDOWN; }, 8000), "holding it on the green pad does");
  runUntil([] { return lumenChase::st == lumenChase::GAMEOVER; }, 90000); level();
  check(runUntil([] { return scr == SCR_GAMES; }, 65000), "after a minute alone it goes back to the list of games");
}
static void sc_echo_timeout() {
  bootCalibrated(21);
  check(openGame(0, SCR_MUSIC), "Music opens");
  check(pick(1, 4, [] { return music::st == music::M_SONG; }), "Echo"); check(pick(0, 6, [] { return music::st == music::M_INTRO; }), "Hot Cross Buns");
  perLoop = [] { if (music::st != music::M_ECHO_IN) return; goTo(segCenter(music::laneOf(music::SONGS[music::songI].n[music::ePos].s), music::nLane)); if (music::ePos == 1) perLoop = nullptr; };
  check(runUntil([] { return music::st == music::M_ECHO_IN && music::ePos == 1; }, 30000), "the first note is copied");
  perLoop = nullptr; level();                              // the ball stays on that note, and the next one is another
  check(runUntil([] { return music::strikes == 1; }, 20000), "Echo doesn't wait for ever: 15 s without the next note is a strike");
}
static void sc_tracer_dark() {
  bootCalibrated(21);
  check(openGame(0, SCR_TRACER), "Tracer opens");
  check(pick(0, 3, [] { return tracer::st == tracer::INTRO; }), "Co-op"); run(300);
  check(litPixels() == 0, "the menu's lights are off while Tracer explains itself");
}
