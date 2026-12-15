// TiltRail OS simulator: v8.1.0 scenarios - dirty rails (contact resistance against the R11 bleed).
// Included after scenarios2.h.

struct RollMeasure { double errLeft, errRight, sdLeft, contactPct, score; };
// Roll the ball end to end a few times the way a person does, and compare the firmware's
// position with where the ball really is, while it moves. Positive error = the reading is
// to the right (tail side) of the ball.
static RollMeasure measureRolling(int passes = 6) {
  double sL = 0, s2L = 0, nL = 0, sR = 0, nR = 0;
  uint32_t g0 = contact.gaps, r0 = samplesTaken, rs0 = contact.rolling, rb0 = contact.bad;
  perLoop = [&] {
    if (!present || std::fabs(ball.v) < 3.0) return;
    double e = ballPos - ball.x;
    if (ball.x < 12) { sL += e; s2L += e * e; nL++; } else if (ball.x > 30) { sR += e; nR++; }
  };
  for (int k = 0; k < passes; k++) { goTo(k % 2 ? 2.0 : 40.0); run(3200); }
  perLoop = nullptr;
  RollMeasure m;
  m.errLeft = nL ? sL / nL : 0; m.errRight = nR ? sR / nR : 0;
  m.sdLeft = nL ? std::sqrt(std::max(0.0, s2L / nL - m.errLeft * m.errLeft)) : 0;
  m.contactPct = 100.0 * (1.0 - (double)(contact.gaps - g0) / (double)(samplesTaken - r0));
  m.score = contactScore(contact.rolling - rs0, contact.bad - rb0);
  return m;
}
// How long a menu item takes to pick, in ms (0 = not within the limit).
static uint32_t timeToPick(int item, int count, const Screen& want, uint32_t limitMs = 20000) {
  uint32_t t0 = millis();
  goTo(segCenter(item, count));
  if (!runUntil([&] { return isOpen(want); }, limitMs)) return 0;
  return millis() - t0;
}

// The fault the first G2 showed, and what v8.1.0 does about it.
static void sc_dirty_rails() {
  bootCalibrated(21);
  const double dirts[] = {0.0, 0.1, 0.3, 1.0};
  RollMeasure r[4];
  for (int k = 0; k < 4; k++) {
    simw::rail.dirt = dirts[k];
    place(21); run(1500);
    r[k] = measureRolling();
    printf("    dirt %.1f: while rolling, the reading is %+.2f LED from the ball at the head end (sd %.2f), %+.2f LED at the tail end | "
           "contact score %.1f %% (old contact figure %.1f %%)\n", dirts[k], r[k].errLeft, r[k].sdLeft, r[k].errRight, r[k].score, r[k].contactPct);
  }
  check(std::fabs(r[0].errLeft) < 0.5 && std::fabs(r[0].errRight) < 0.5, "clean rails: the light is within half an LED of a rolling ball");
  check(r[0].score >= CONTACT_GOOD, "clean rails score as clean");
  check(r[3].score < CONTACT_FAIR, "rails as dirty as the first G2's score as 'wipe now'");
  check(r[1].score > r[2].score && r[2].score > r[3].score, "the contact score falls as the rails get dirtier");
  check(r[3].errLeft > 0 && r[3].errLeft > 2.0 * r[3].errRight, "dirty rails read toward the tail, and most at the head end (as on the G2)");
  check(r[3].errLeft < 5.0, "dirty rails: the head-end shift is under 5 LEDs (v8.0.2: 6.4 in this model)");
  // a steady hand can still use the menus on dirty rails
  simw::rail.dirt = 1.0;
  int ok = 0; uint32_t total = 0;
  for (int k = 0; k < 6; k++) {
    lift(); run(4500); place(30); runUntil([] { return isOpen(MAIN_MENU) && present; }, 3000);
    uint32_t t = timeToPick(0, 4, GAMES_MENU);
    if (t) { ok++; total += t; }
  }
  printf("    dirty rails, steady hand: Games (the head-end item) picked %d of 6 times, %u ms on average\n", ok, ok ? total / ok : 0);
  check(ok == 6, "the head-end menu item can be picked on dirty rails");
  // the at-rest reading comes back to the ball
  goTo(6); run(1500); level(); run(6000);
  printf("    dirty rails, ball left to rest near LED 6: the reading is %+.2f LED from it\n", ballPos - ball.x);
  check(std::fabs(ballPos - ball.x) < 1.6, "at rest the reading returns to the ball");
  simw::rail.dirt = 0;
}

// Rail Check and the Contact Meter on dirty and on clean rails.
static bool drewText(const char* t) { for (auto& x : simw::strings) if (x.find(t) != std::string::npos) return true; return false; }
static void runRailCheck(double dirt) {
  check(pick(1, 6, [] { return isOpen(RAIL_CHECK); }), "Rail Check");
  simw::rail.dirt = dirt;
  perLoop = [] {
    using namespace railCheck;
    if (phase == TO_START || phase == READY) goTo(startPlace()); else if (phase == PASS) goTo(guide + (toRight ? 2.0 : -2.0));
  };
  check(runUntil([] { return railCheck::phase == railCheck::RESULT; }, 120000), "four passes finish");
  perLoop = nullptr;
}
static void sc_contact_tools() {
  bootCalibrated(30);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  for (int i = 0; i < 6; i++) { goTo(segCenter(i, 6)); run(1200); if (i == 2) snap("tools: Contact Meter hovered"); goTo(segCenter(i, 6) + 1.3); run(200); }
  // clean rails
  runRailCheck(0);
  run(300); snap("rail check result: clean rails");
  printf("    Rail Check, clean rails: contact score %.1f %%\n", railCheck::score);
  check(railCheck::score >= CONTACT_GOOD && drewText("rails clean"), "clean rails: Rail Check says so");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 17000), "back in Tools");
  // dirty rails
  runRailCheck(1.0);
  run(300); snap("rail check result: dirty rails");
  printf("    Rail Check, dirty rails: contact score %.1f %%\n", railCheck::score);
  check(railCheck::score < CONTACT_FAIR && drewText("wipe the rails"), "dirty rails: Rail Check says to wipe them");
  check(simw::serialLog.find(">> Rail Check: contact score") != std::string::npos, "and prints the score on the console");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 17000), "back in Tools");
  // the Contact Meter
  check(pick(2, 6, [] { return isOpen(CONTACT_METER); }), "Contact Meter opens");
  run(600); snap("contact meter: before rolling");
  for (int k = 0; k < 4; k++) { goTo(k % 2 ? 4.0 : 38.0); run(2500); if (k == 1) snap("contact meter: dirty rails"); }
  printf("    Contact Meter, dirty rails: shows %.0f %%\n", contactMeter::shown);
  check(contactMeter::hasRolled && contactMeter::shown < CONTACT_FAIR && drewText("wipe rails and ball"), "dirty rails: the meter reads low and says to wipe");
  simw::rail.dirt = 0;
  for (int k = 0; k < 4; k++) { goTo(k % 2 ? 4.0 : 38.0); run(2500); }
  snap("contact meter: clean rails");
  printf("    Contact Meter, clean rails: shows %.0f %%\n", contactMeter::shown);
  check(contactMeter::shown >= CONTACT_GOOD, "clean rails: the meter reads clean within a few rolls");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves the meter");
}

// A dwell survives a short flick to the next item. A long flick, or lifting the ball, restarts it.
static bool flicked = false;
static void sc_menu_keep() {
  bootCalibrated(21);
  // the reading jumps about 6 LEDs toward the tail for `awayMs`, part way through a dwell on Recall
  auto flick = [](uint32_t awayMs) {
    goTo(segCenter(2, N_GAMES)); runUntil([] { return hoveredItem() == 2 && !listState.graceUntil; }, 4000);
    uint32_t t0 = millis(); run(1200);
    flicked = false; perLoop = [] { if (hoveredItem() == 3) flicked = true; };
    float keepCal = calibration.leftEnd; calibration.leftEnd += 900; run(awayMs); calibration.leftEnd = keepCal;      // (reads about 6 LEDs toward the tail: the next item)
    runUntil([] { return !isOpen(GAMES_MENU); }, 9000);
    perLoop = nullptr;
    return millis() - t0;
  };
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games");
  uint32_t quick = flick(260);
  printf("    a quarter-second flick to the next item, 1.2 s into a dwell: picked %.1f s after the dwell began\n", quick / 1000.0);
  check(flicked, "the menu did show the next item for a moment");
  check(isOpen(RECALL) && quick < PICK_MS + 800, "a short flick does not restart the dwell (v8.0.2: it did)");
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000); place(21); run(300);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games again");
  uint32_t slow = flick(1100);
  printf("    a 1.1 s stay on the next item: picked %.1f s after the dwell began\n", slow / 1000.0);
  check(isOpen(RECALL) && slow >= 1200 + 1100 + PICK_MS - 200, "a long one does restart it");
  // lifting the ball restarts the dwell
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000); place(21); run(300);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games a third time");
  goTo(segCenter(5, N_GAMES)); runUntil([] { return hoveredItem() == 5 && !listState.graceUntil; }, 4000);
  uint32_t t0 = millis(); run(1300);
  { double x = ball.x; lift(); run(450); place(x); }
  runUntil([] { return !isOpen(GAMES_MENU); }, 9000);
  printf("    the ball lifted for 0.45 s: picked %.1f s after the dwell began\n", (millis() - t0) / 1000.0);
  check(isOpen(MAIN_MENU) && millis() - t0 >= 1300 + 450 + PICK_MS - 200, "lifting the ball restarts the dwell (the item is < Back)");
}

// The console's roll test and raw capture.
static void sc_roll_console() {
  bootCalibrated(21);
  simw::rail.dirt = 1.0;
  simw::serialLog.clear(); simw::serialIn += "q";
  run(200);
  for (int k = 0; k < 3; k++) { goTo(k % 2 ? 36.0 : 4.0); run(2600); level(); run(5000); }
  size_t rolls = 0, at = 0; while ((at = simw::serialLog.find("\nROLL ", at)) != std::string::npos) { rolls++; at++; }
  size_t settles = 0; at = 0; while ((at = simw::serialLog.find("at rest for 2.5 s", at)) != std::string::npos) { settles++; at++; }
  { size_t a = simw::serialLog.find("ROLL 1:"); if (a != std::string::npos) printf("    %s\n", simw::serialLog.substr(a, simw::serialLog.find('\n', a) - a).c_str());
    a = simw::serialLog.find("     roll 1 at rest"); if (a != std::string::npos) printf("    %s\n", simw::serialLog.substr(a, simw::serialLog.find('\n', a) - a).c_str()); }
  printf("    roll test: %zu roll lines, %zu settle lines for 3 rolls\n", rolls, settles);
  check(rolls >= 3 && rolls <= 5, "q prints a line for each roll");
  check(settles >= 2, "and how far the reading moved once the ball rested");
  simw::serialIn += "q"; run(100);
  { FILE* f = fopen((outDir + "/roll_test_console.txt").c_str(), "w"); fputs(simw::serialLog.c_str(), f); fclose(f); }
  // raw capture
  simw::serialLog.clear(); simw::serialIn += "L";
  goTo(30); run(3000); goTo(8); run(3600);
  size_t head = simw::serialLog.find("#TILTRAIL-CAPTURE 1"), end = simw::serialLog.find("#END");
  check(head != std::string::npos && end != std::string::npos, "L prints a capture, from its header to #END");
  size_t lines = 0;
  if (head != std::string::npos && end != std::string::npos) {
    size_t data = simw::serialLog.find("#top_mV,wiper_mV\n", head) + 17;
    for (size_t i = data; i < end; i++) if (simw::serialLog[i] == '\n') lines++;
    int top = 0, wip = 0; sscanf(simw::serialLog.c_str() + data, "%d,%d", &top, &wip);
    printf("    capture: %zu samples, first line top %d mV wiper %d mV\n", lines, top, wip);
    check(top > 2400 && top < 2800 && wip > 100 && wip < 2800, "the samples are the top and wiper voltages");
  }
  check(lines == 6000, "6,000 samples (6 s at 1 kHz)");
  check(recording.size == 0, "the capture memory is given back");
  check(simw::serialLog.find("calA=") != std::string::npos && simw::serialLog.find(std::string("#fw=") + FW_VERSION) != std::string::npos, "the header carries the calibration and the version");
  simw::rail.dirt = 0;
}
