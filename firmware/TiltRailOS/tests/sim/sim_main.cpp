// TiltRail OS simulator: the scenarios. The firmware itself is included here, so a test can look at anything in it.
#include "../../TiltRailOS.ino"
#include <unistd.h>
#include "sim_core.h"
using namespace sim;

// was this text drawn on the OLED at any time in this scenario?
static bool drew(const char* text) { for (auto& s : simw::strings) if (s.find(text) != std::string::npos) return true; return false; }
const int N_GAMES = 6, N_GAMES2 = 5;                     // the items on the two pages of the games list

static std::string nvsPath(const char* n) { return outDir + "/" + n; }
#define NVS_CAL nvsPath("nvs_calibrated.txt")

// Go through Calibrate the way a person would. Returns true if it ended saved.
static bool doCalibration(bool expectForced) {
  check(isOpen(CALIBRATE), "Calibrate is on screen");
  check(calibrate::required == expectForced, expectForced ? "Calibrate is the required kind" : "Calibrate is the optional kind");
  run(700); snap("calibrate: why");
  check(runUntil([] { return calibrate::phase == calibrate::LEFT_END; }, 4000), "reaches step 1");
  run(400); snap("calibrate step 1 (ball mid-rail)");
  tilt(-70);
  check(runUntil([] { return calibrate::phase == calibrate::RIGHT_END; }, 9000), "left end accepted");
  snap("calibrate step 2");
  tilt(70);
  check(runUntil([] { return calibrate::phase == calibrate::TRY || calibrate::phase == calibrate::CHECK_JUMPERS; }, 9000), "right end accepted");
  if (calibrate::phase == calibrate::CHECK_JUMPERS) { snap("calibrate: jumper warning"); runUntil([] { return calibrate::phase == calibrate::TRY; }, 6000); }
  snap("calibrate: try it");
  goTo(30); run(1500); goTo(12); run(1500);
  snap("calibrate: trying");
  check(runUntil([] { return calibrate::phase == calibrate::SAVE; }, 5000), "reaches save / redo");
  goTo(21);
  run(600); snap("calibrate: save?");
  bool saved = runUntil([] { return isOpen(MESSAGE); }, 8000) && calibrate::saved;
  snap("calibrate: done");
  runUntil([] { return !isOpen(CALIBRATE) && !isOpen(MESSAGE); }, 4000);
  return saved;
}

// how far the firmware's idea of the ball is from the truth, over the whole rail
static double positionError() {
  double worst = 0;
  for (double x : {0.0, 3.0, 10.5, 21.0, 30.0, 39.0, 42.0}) {
    goTo(x); run(2600);
    double e = std::fabs(ballPos - ball.x); if (e > worst) worst = e;
  }
  return worst;
}

static void toMenuWithBall(double x) {
  place(x); level();
  check(runUntil([] { return isOpen(MAIN_MENU) && present && !idleScenes::on; }, 5000), "the menu is up with the ball on");
}

// ---------------------------------------------------------------- scenarios
static void sc_first_boot() {
  place(20);
  boot();
  check(rails::state == rails::NEED_CALIBRATION || isOpen(CALIBRATE), "a first boot asks for calibration");
  check(rails::firstEver, "it knows nothing was ever saved");
  check(doCalibration(true), "the calibration was saved");
  check(isOpen(MAIN_MENU), "back at the main menu");
  check(rails::state == rails::READY && rails::active == 0, "slot 0 is in use");
  printf("    cal left %.0f right %.0f (model: 3983 / 515), presence above %u mV, top %u mV\n", calibration.leftEnd, calibration.rightEnd, calibration.touchMv, rails::slot[0].topMv);
  double e = positionError();
  printf("    worst position error %.2f LED\n", e);
  check(e < 0.35, "position is within 0.35 LED everywhere");
  // tally #4: the far left end selects the first item, the far right end the last
  tilt(-70); run(1500);
  check(runUntil([] { return isOpen(GAMES_MENU); }, 6000), "ball at the left end stop selects Games (item 0)");
  run(300); snap("games menu after left-end select");
  tilt(70);
  check(runUntil([] { return isOpen(MAIN_MENU); }, 9000), "ball at the right end stop selects < Back (last item)");
  nvsSave(NVS_CAL);
}

static void sc_known_rails() {
  nvsLoad(NVS_CAL);
  boot();
  check(rails::state == rails::READY && isOpen(MAIN_MENU), "known rails: no calibration asked for");
  // no ball: the attract scenes
  check(runUntil([] { return idleScenes::on; }, 4000), "attract mode starts with no ball");
  int seen = 0; bool got[5] = {false, false, false, false, false};
  for (int k = 0; k < 400 && seen < 5; k++) {
    run(250);
    int s = idleScenes::scene; float t = (millis() - idleScenes::sceneStart) / 1000.0f;
    if (s >= 0 && !got[s] && t > 3.0f && t < 3.6f) { got[s] = true; seen++; char b[40]; snprintf(b, sizeof b, "attract scene %d at %.1f s", s, t); snap(b); }
  }
  check(seen == 5, "all five attract scenes played");
  check(simw::toneChanges == 0 || simw::buzzer.duty == 0, "attract mode is silent");
  printf("    attract: peak LED current %.3f A\n", maxAmps);
  place(21);
  check(runUntil([] { return !idleScenes::on && present; }, 1000), "the ball ends attract mode at once");
  run(300); snap("main menu: Settings hovered");
  // walk the menus
  for (int i = 0; i < 4; i++) { goTo(segCenter(i, 4)); run(1300); char b[40]; snprintf(b, sizeof b, "main menu item %d", i); snap(b); goTo(segCenter(i, 4) + 1.2); run(250); }
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games opens");
  for (int i = 0; i < N_GAMES; i++) { goTo(segCenter(i, N_GAMES)); run(1200); char b[40]; snprintf(b, sizeof b, "games item %d", i); snap(b); goTo(segCenter(i, N_GAMES) + 1.1); run(200); }
  check(pick(N_GAMES - 1, N_GAMES, [] { return isOpen(MAIN_MENU); }), "< Back returns");
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings opens");
  for (int i = 0; i < 7; i++) { goTo(segCenter(i, 7)); run(1200); char b[40]; snprintf(b, sizeof b, "settings item %d", i); snap(b); goTo(segCenter(i, 7) + 1.1); run(200); }
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools opens");
  for (int i = 0; i < 6; i++) { goTo(segCenter(i, 6)); run(1200); char b[40]; snprintf(b, sizeof b, "tools item %d", i); snap(b); goTo(segCenter(i, 6) + 1.3); run(200); }
  // lift the ball: "place the ball", then the universal exit
  lift(); run(900); snap("tools, ball lifted");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 5000), "lifting the ball for 4 s returns to the main menu");
  // About
  place(40); check(pick(3, 4, [] { return isOpen(ABOUT); }), "About opens");
  run(1500); snap("about"); run(2600); snap("about (next footer)"); run(2600); snap("about (third footer)");
}

static void sc_new_rails() {
  nvsLoad(NVS_CAL);
  simw::rail.Rr = 6600;                                   // a different rail module
  place(15);
  boot();
  check(isOpen(CALIBRATE) && calibrate::required && !rails::firstEver, "different rails: calibration is required, as 'new rails'");
  check(doCalibration(true), "saved");
  check(rails::active == 1 && rails::savedPairs() == 2, "the new module got its own slot");
  double e = positionError(); printf("    worst position error on the new rails %.2f LED\n", e);
  check(e < 0.35, "position within 0.35 LED on the new rails");
  nvsSave(nvsPath("nvs_two_modules.txt"));
}
static void sc_swap_back() {
  nvsLoad(nvsPath("nvs_two_modules.txt"));
  place(15);
  boot();
  check(rails::state == rails::READY && rails::active == 0 && isOpen(MAIN_MENU), "the first module is recognised again, no calibration");
  double e = positionError(); check(e < 0.35, "and its own calibration is in use");
  // warm rails (+5 % resistance) must still match
  printf("    slot 0 top %u mV\n", rails::slot[0].topMv);
}
static void sc_warm_rails() {
  nvsLoad(nvsPath("nvs_two_modules.txt"));
  simw::rail.Rr = 5200 * 1.06;
  place(15); boot();
  check(rails::state == rails::READY && rails::active == 0, "rails 6 % up in resistance (warm) still match their slot");
}
static void sc_low_battery_boot() {
  nvsLoad(nvsPath("nvs_two_modules.txt"));               // the module used last is the second one (6.6 k)
  simw::rail.Rr = 6600;
  simw::vbat = 3.22;                                      // the 3.3 V rail sags, and the top voltage with it
  place(15); boot();
  check(!isOpen(CALIBRATE), "a nearly flat cell does not trigger 'new rails'");
  check(rails::active == 1, "the module used last stays in use");
  double e = positionError(); printf("    low-battery position error %.2f LED\n", e);
  check(e < 0.35, "position still good on a sagging 3.3 V rail (ratiometric)");
}
static void sc_low_battery_swap() {
  // the worst case of that rule: the module is swapped while the cell is nearly flat
  nvsLoad(nvsPath("nvs_two_modules.txt"));
  simw::rail.Rr = 5200;
  simw::vbat = 3.22;
  place(15); boot();
  check(!isOpen(CALIBRATE) && rails::active == 1, "the other module's calibration is used for now");
  double e = positionError(); printf("    wrong module's calibration at low battery: position error %.2f LED\n", e);
  check(e < 1.0, "and costs under 1 LED");
}
static void sc_no_rails() {
  nvsLoad(NVS_CAL);
  simw::rail.fitted = false;
  boot();
  check(rails::state == rails::NO_RAILS && isOpen(MAIN_MENU), "no rail module: no calibration demanded");
  check(runUntil([] { return idleScenes::on; }, 4000), "attract runs");
  run(1500); snap("no rails fitted");
  simw::rail.fitted = true; place(21); lift();
  check(runUntil([] { return rails::state == rails::READY; }, 5000), "plugging the module back in is noticed");
}

static void sc_calibration_refused() {
  // a ball left in the middle (or a child holding it there) cannot calibrate
  place(20); boot();
  check(isOpen(CALIBRATE), "required calibration");
  level(); run(9000);
  check(calibrate::phase == calibrate::LEFT_END, "a ball resting mid-rail is not accepted as an end");
  snap("calibrate: mid-rail hint");
  // three failed tries -> the estimate, so the device is never locked
  for (int k = 0; k < 3; k++) {
    tilt(-70); runUntil([] { return calibrate::phase == calibrate::RIGHT_END; }, 9000);
    tilt(70);  runUntil([] { return calibrate::phase == calibrate::SAVE; }, 20000);
    tilt(70);  // ...and never go to the save zone
    runUntil([k] { return calibrate::failures > k; }, 40000);
  }
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "after 3 failed tries the menu opens anyway");
  check(rails::state == rails::ESTIMATED, "on the estimate");
  goTo(21); run(600);
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) && (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))), "menus work on the estimate");
  double e = positionError(); printf("    position error on the estimate alone %.2f LED\n", e);
  check(e < 2.0, "the estimate is within 2 LEDs");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "back to the menu");
  place(21);
  // the estimate reads past the end stops, so the menu offers Calibrate once
  if (runUntil([] { return isOpen(CONFIRM); }, 1500)) {
    printf("    on the estimate, the menu offered Calibrate\n");
    run(500); snap("estimate: recalibrate? prompt");
    tilt(80); check(runUntil([] { return isOpen(MAIN_MENU); }, 9000), "no: back to the menu");
    goTo(21); run(800);
  }
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games opens on the estimate");
}

static void sc_calibrate_from_tools() {
  nvsLoad(NVS_CAL);
  place(21); boot();
  // tap rescue: 5 taps
  for (int k = 0; k < 5; k++) { lift(); run(500); place(21); run(500); }
  check(isOpen(CALIBRATE) && !calibrate::required, "5 taps of the ball start Calibrate");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves it");
  check(std::fabs(calibration.leftEnd - rails::slot[0].left) < 1 && rails::state == rails::READY, "and the old calibration stays");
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
  run(400); snap("undo calibrate: are you sure");
  goTo(confirm::yesPlace);
  check(runUntil([] { return !isOpen(CONFIRM); }, 9000) && isOpen(MESSAGE), "holding on red confirms");
  snap("undo done");
  check(std::fabs(rails::slot[0].left - before) < 0.5f, "the earlier calibration is back");
}

#include "scenarios2.h"
#include "scenarios3.h"
#include "scenarios4.h"
#include "scenarios5.h"
#include "scenarios6.h"
#include "scenarios7.h"

int main(int argc, char** argv) {
  std::map<std::string, std::function<void()>> all = {
    {"first_boot", sc_first_boot}, {"known_rails", sc_known_rails}, {"new_rails", sc_new_rails}, {"swap_back", sc_swap_back},
    {"warm_rails", sc_warm_rails}, {"low_battery_boot", sc_low_battery_boot}, {"low_battery_swap", sc_low_battery_swap}, {"no_rails", sc_no_rails},
    {"calibration_refused", sc_calibration_refused}, {"calibrate_from_tools", sc_calibrate_from_tools},
#include "more_scenarios.inc"
  };
  if (argc < 2 || !all.count(argv[1])) { for (auto& s : all) printf("%s\n", s.first.c_str()); return 2; }
  scenario = argv[1];
  if (getenv("SIM_OUT")) outDir = getenv("SIM_OUT");
  if (argc > 2) simw::rng.seed((unsigned)atoi(argv[2]));
  alarm(1500);                                            // a scenario that hangs is ended after 25 minutes
  try { all[scenario](); }
  catch (simw::Sleep& s) { fail(std::string("unexpected deep sleep (") + (s.motionWake ? "motion wake" : "USB wake") + ")"); }
  catch (simw::Restart&) { fail("unexpected restart"); }
  return report();
}
