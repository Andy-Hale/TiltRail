// Ship Mode: the drain, what is erased, the sleep that only USB ends, and the way back.
#pragma once
#include "test_rails.h"

void useCell(double percent, double ampHours) {
  world::cell = world::Cell();
  world::cell.percent = percent;
  world::cell.ampHours = ampHours;
  world::cell.step(0);
}

void openShipMode() {
  lift();
  runUntil([] { return isOpen(MAIN_MENU) && !present; }, 15000);
  place(21);
  run(700);
  check(pick(SET_IN_MAIN, 4, [] { return isOpen(SETTINGS_MENU); }) &&
            pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }),
        "Settings > Device");
  run(1300);
  check(pick(DVC_SHIP, DVC_N, [] { return isOpen(SHIP_MODE); }), "Ship Mode");
}

void sayYes() {  // the guard, as somebody who can read
  check(runUntil([] { return isOpen(CONFIRM); }, 15000), "then it asks");
  perLoop = confirmReader;
  check(runUntil([] { return isOpen(SHIP_DRAIN); }, 40000), "yes, three colors");
  perLoop = nullptr;
}

std::string everythingSaved() {
  std::string s;
  for (auto& space : world::nvs)
    for (auto& v : space.second) s += space.first + "/" + v.first + "=" + v.second + "\n";
  return s;
}

void somebodysDevice() {  // scores, a tag, WiFi, a name, and other settings
  world::nvs["scores"]["lava2"] = "300";
  world::nvs["scores"]["summit"] = "21";
  world::nvs["scores"]["mp3"] = "251";
  world::nvs["lumen"]["high"] = "120";
  world::nvs["cfg"]["name"] = "ZIPPY-OTTER";
  world::nvs["cfg"]["ssid"] = "Maple Street";
  world::nvs["cfg"]["pass"] = "correct horse";
  world::nvs["cfg"]["br"] = "160";
  world::nvs["cfg"]["vol2"] = "1";
  world::nvs["cfg"]["rear"] = "1";
  world::nvs["cfg"]["vcal"] = "2.011";
  world::nvs["cfg"]["rpk"] = "82";
  world::nvs["sync"]["on"] = "1";
  world::nvs["sync"]["tagd"] = "1";
  world::nvs["sync"]["tag"] = "AJH";
  world::nvs["sync"]["chase"] = "120";
}

// Starts the device and tells whether it goes straight back to sleep, with nothing lit and no way to wake it but USB.
bool darkLit = false;

bool staysAsleep(esp_sleep_wakeup_cause_t cause) {
  auto before = world::everyMs;
  darkLit = false;
  world::oledOn = false;
  world::ext0Armed = world::ext1Armed = false;
  world::imuReg[0x10] = 0x40;
  world::everyMs = [] {
    if (world::busLive || world::oledOn || world::buzzer.duty) darkLit = true;
  };
  uint32_t strips = world::stripFrames, t0 = millis();
  bool slept = false;
  try {
    boot(cause);
    run(5000);
  } catch (Sleep& s) {
    slept = true;
  }
  world::everyMs = before;
  return slept && !darkLit && world::stripFrames == strips && !world::sensorPower && millis() - t0 < 500 &&
         world::ext1Armed && !world::ext0Armed && world::imuReg[0x10] == 0 && world::imuReg[0x11] == 0;
}

double leastLeds, mostLeds;
int brightest;

SCENARIO(ship_mode) {
  loadNvs(CALIBRATED);
  somebodysDevice();
  place(21);
  boot();
  run(500);
  check(!strcmp(settings.name, "ZIPPY-OTTER") && settings.brightness == 160 && scoreSync::on, "somebody's device");
  useCell(62, 0.5);  // a tenth of the real battery, so this test is ten times shorter
  lift();
  run(20000);
  openShipMode();
  run(700);
  snap("ship mode: the plan");
  check(drew("% to 25%"), "it tells the level now and the target");
  check(drew("then it erases scores,") && drew("names, WiFi and settings"), "and what it will erase");
  sayYes();
  run(700);
  snap("ship mode: take the ball off");
  check(world::nvs["ship"].empty(), "nothing has started while the ball is on the rails");
  std::string before = everythingSaved();
  lift();
  check(runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000), "it starts once the ball is off");
  // the load is steady, whatever the lights show, and whatever Brightness and Rear Strip are set to
  leastLeds = 9;
  mostLeds = 0;
  brightest = 0;
  perLoop = [] {
    if (shipDrain::phase != shipDrain::DRAIN || millis() - shipDrain::phaseStart < 100) return;
    double amps = battery::stripAmps();
    leastLeds = std::min(leastLeds, amps);
    mostLeds = std::max(mostLeds, amps);
    for (int i = 0; i < NUM_LEDS * 3; i++) brightest = std::max<int>(brightest, strip.frontPixels()[i]);
  };
  run(2000);
  snap("ship mode: status");
  run(8000);
  snap("ship mode: why");
  run(8000);
  snap("ship mode: next");
  for (int k = 0; k < 8; k++) {
    run(40000);
    char b[40];
    snprintf(b, sizeof b, "ship mode: lights %d", k);
    snap(b);
  }
  check(runUntil([] { return shipDrain::phase == shipDrain::REST; }, 3600000), "at 25 % it rests");
  printf(
      "    the drain: %.0f %% left when the rest began, %d %% on the display; "
      "the colors took %.3f to %.3f A, brightest level %d\n",
      world::cell.percent, battery::percent, leastLeds, mostLeds, brightest);
  check(leastLeds > 0.60 && mostLeds < 0.64, "every picture takes the same current");
  check(brightest < 250, "and no LED is at its limit");
  run(1500);
  snap("ship mode: resting");
  check(!world::busLive && drew("for a true reading."), "with the lights and their supply off");
  int rests = 1;
  static bool resting;
  resting = true;
  while (shipDrain::phase != shipDrain::ENDING && rests < 9) {
    runUntil([] { return shipDrain::phase != (resting ? shipDrain::REST : shipDrain::DRAIN); }, 3600000);
    resting = shipDrain::phase == shipDrain::REST;
    if (resting) rests++;
  }
  printf("    %d rest(s), %.1f %% left at the end, %d %% on the display\n", rests, world::cell.percent,
         battery::percent);
  check(shipDrain::phase == shipDrain::ENDING && battery::percent <= 25 && battery::percent >= 22,
        "it ends at 25 % on its own display, measured at rest");
  perLoop = nullptr;
  check(everythingSaved().find("ZIPPY-OTTER") != std::string::npos, "until then nothing is erased");
  run(2500);
  snap("ship mode: the ending");
  check(runUntil([] { return shipDrain::phase == shipDrain::GOODBYE; }, 9000), "the light draws in and goes out");
  run(800);
  snap("ship mode: goodbye");
  check(drew("Only USB wakes it."), "the last screen");
  bool slept = false;
  try {
    run(15000);
  } catch (Sleep& s) {
    slept = !s.motionWakes;
  }
  check(slept && !world::busLive && !world::oledOn && !world::sensorPower, "then everything is dark");
  check(world::ext1Armed && !world::ext0Armed && world::imuReg[0x10] == 0,
        "only USB wakes it, and the motion sensor is off");

  // what is left in the flash
  std::string after = everythingSaved();
  for (const char* gone : {"ZIPPY", "Maple", "correct horse", "AJH", "scores/", "lumen/", "sync/", "nvs.net80211/"})
    check(after.find(gone) == std::string::npos, std::string("erased: ") + gone);
  check(after.find("cfg/br=60\n") != std::string::npos && after.find("cfg/vol2=3\n") != std::string::npos &&
            after.find("cfg/rear=0\n") != std::string::npos && after.find("cfg/name=TILTRAIL-1\n") != std::string::npos,
        "the settings are the defaults");
  check(std::fabs(atof(world::nvs["cfg"]["vcal"].c_str()) - 2.011) < 0.001 && world::nvs["cfg"]["rpk"] == "82",
        "the battery's calibration stays");
  std::string railsBefore, railsAfter;
  for (auto* t : {&before, &after}) {
    std::stringstream lines(*t);
    std::string l;
    while (std::getline(lines, l))
      if (l.rfind("rails/", 0) == 0 && l.rfind("rails/st", 0) != 0) {     // (st: when a pair was last used)
        (t == &before ? railsBefore : railsAfter) += l + "\n";
      }
  }
  check(railsBefore == railsAfter && !railsAfter.empty(), "and so does the calibration of the rails");
}

// From full, with the real capacity: how long does it take?
SCENARIO(ship_full) {
  bootCalibrated(21);
  useCell(100, 5);
  lift();
  run(20000);
  openShipMode();
  run(700);
  snap("ship mode: the plan, full battery");
  sayYes();
  lift();
  check(runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000), "it starts");
  static double least, most;
  least = 9;
  most = 0;
  perLoop = [] {
    if (shipDrain::phase == shipDrain::DRAIN && millis() - shipDrain::phaseStart > 1000) {
      least = std::min(least, world::cell.amps);
      most = std::max(most, world::cell.amps);
    }
  };
  uint64_t t0 = world::us;
  bool slept = false;
  std::string minutes;
  try {
    for (int k = 0; k < 60; k++) {
      run(5 * 60000);
      if (k % 6 == 0) {
        char b[60];
        snprintf(b, sizeof b, "ship mode: after %d min", (k + 1) * 5);
        snap(b);
        snprintf(b, sizeof b, " %d:%.0f%%", (k + 1) * 5, world::cell.percent);
        minutes += b;
      }
    }
  } catch (Sleep&) {
    slept = true;
  }
  perLoop = nullptr;
  double hours = (world::us - t0) / 3.6e9;
  printf("    from a full battery: %.1f h,%s; %.2f to %.2f A from the cell; %.1f %% left\n", hours, minutes.c_str(),
         least, most, world::cell.percent);
  check(slept && hours > 3 && hours < 5, "from a full battery it takes about 4 hours");
  check(world::cell.percent > 20 && world::cell.percent < 30, "and leaves 25 % in the battery");
}

SCENARIO(ship_checks) {
  bootCalibrated(21);
  openShipMode();
  run(300);
  world::usb = true;
  run(1200);
  snap("ship mode: unplug USB");
  check(isOpen(SHIP_MODE) && drew("UNPLUG USB FIRST"), "with USB in, it asks to unplug it");
  run(20000);
  check(isOpen(SHIP_MODE), "and waits for that");
  world::usb = false;
  run(1000);
  snap("ship mode: the plan");
  check(drew("then it erases scores,"), "then it shows the plan");
  // the guard: rolling to an end is a no
  check(runUntil([] { return isOpen(CONFIRM); }, 15000), "it asks");
  tilt(80);
  check(runUntil([] { return isOpen(DEVICE_MENU); }, 9000) && drew("CANCELED") && world::nvs["ship"].empty(),
        "no: back to Device");
  // the ball stays on: nothing starts
  level();
  lift();
  run(5000);
  openShipMode();
  sayYes();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 70000) && shipMode::state == shipMode::OFF,
        "if nobody takes the ball off, it gives up after a minute");
  // too little in the battery
  world::vbat = 3.42;
  run(60000);
  openShipMode();
  run(800);
  snap("ship mode: charge first");
  check(drew("CHARGE FIRST") && runUntil([] { return isOpen(DEVICE_MENU); }, 6000),
        "with less than 15 % it wants to be charged first");
  // between 15 and 25 %: no drain
  lift();
  world::vbat = 3.50;
  run(60000);
  openShipMode();
  run(800);
  snap("ship mode: the battery is low enough");
  check(drew("%: good") && drew("takes about 1 min"), "at 25 % or less there is nothing to drain");
  sayYes();
  lift();
  check(runUntil([] { return shipDrain::phase == shipDrain::ENDING; }, 4000), "so it goes straight to the end");
  bool slept = false;
  try {
    run(20000);
  } catch (Sleep& s) {
    slept = !s.motionWakes;
  }
  check(slept && shipMode::state == shipMode::ASLEEP, "and to sleep");
}

SCENARIO(ship_cancel) {
  loadNvs(CALIBRATED);
  somebodysDevice();
  place(21);
  boot();
  run(500);
  useCell(80, 5);
  lift();
  run(20000);
  std::string before = everythingSaved();
  auto sameAsBefore = [&] {
    std::string now = everythingSaved();
    size_t ship = now.find("ship/");
    if (ship != std::string::npos) now.erase(ship, now.find("\nsync/") + 1 - ship);
    return now == before;
  };
  openShipMode();
  sayYes();
  lift();
  runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000);
  run(60000);
  world::usb = true;
  check(runUntil([] { return isOpen(MESSAGE); }, 500) && drew("SHIP MODE CANCELED"), "plugging in USB cancels it");
  run(500);
  snap("ship mode: canceled");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000) && shipMode::state == shipMode::OFF && sameAsBefore(),
        "a normal device again, and nothing is erased");
  world::usb = false;
  run(1000);
  check(strip.getBrightness() == allowedBrightness(160) && strip.rearMode() == LedStrips::REAR_OFF,
        "with its own brightness and rear strip");
  // the ball: touching it is not enough
  openShipMode();
  sayYes();
  lift();
  runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000);
  run(30000);
  place(12);
  run(1500);
  snap("ship mode: cancel?");
  lift();
  run(3000);
  check(isOpen(SHIP_DRAIN) && shipDrain::phase == shipDrain::DRAIN, "a ball that is on for a moment doesn't cancel");
  useCell(26, 0.5);
  check(runUntil([] { return shipDrain::phase == shipDrain::REST; }, 1800000), "resting");
  run(5000);
  place(12);
  level();
  run(3500);
  check(shipMode::state == shipMode::OFF && sameAsBefore(), "holding it for 3 seconds does, also during the rest");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000) && world::busLive, "with the lights back on");
  loadNvs(CALIBRATED);
  shipMode::load();
  check(shipMode::state == shipMode::OFF, "");
}

SCENARIO(ship_restart) {
  loadNvs(CALIBRATED);
  somebodysDevice();
  place(21);
  boot();
  run(500);
  useCell(80, 5);
  lift();
  run(20000);
  openShipMode();
  sayYes();
  lift();
  runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000);
  run(60000);
  for (int k = 1; k <= 3; k++) {
    boot();
    run(3000);
    check(isOpen(SHIP_DRAIN) && shipDrain::phase == shipDrain::DRAIN && battery::stripAmps() > 0.6,
          "after a restart the drain goes on, time " + std::to_string(k));
  }
  check(staysAsleep(ESP_SLEEP_WAKEUP_UNDEFINED) && shipMode::state == shipMode::NOT_FINISHED,
        "after the fourth it goes dark");
  check(staysAsleep(ESP_SLEEP_WAKEUP_EXT0), "and stays dark");
  check(everythingSaved().find("ZIPPY-OTTER") != std::string::npos, "nothing is erased");
  world::usb = true;
  boot(ESP_SLEEP_WAKEUP_EXT1);
  run(1000);
  snap("ship mode: drain not finished");
  check(drew("DRAIN NOT FINISHED"), "the next USB power tells");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 8000) && shipMode::state == shipMode::OFF,
        "and it's a normal device again");
  world::usb = false;
  boot();
  run(500);
  check(isOpen(MAIN_MENU), "after a restart, too");
  // a battery that can't be emptied, because a strip has come off, say
  openShipMode();
  sayYes();
  lift();
  runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000);
  world::cell.ampHours = 0;
  world::vbat = 3.9;
  bool slept = false;
  try {
    run(7 * 3600000);
  } catch (Sleep& s) {
    slept = !s.motionWakes;
  }
  check(slept && shipMode::state == shipMode::NOT_FINISHED, "after 6 hours it gives up");
}

// The same in a fresh program, where nothing is left in memory: the battery hasn't been measured yet when
// the drain goes on.
SCENARIO(ship_resume) {
  loadNvs(CALIBRATED);
  somebodysDevice();
  world::nvs["ship"]["state"] = std::to_string(shipMode::DRAINING);
  world::nvs["ship"]["restarts"] = "1";
  useCell(70, 0.5);
  boot();
  run(3000);
  snap("ship mode: after a restart");
  check(isOpen(SHIP_DRAIN) && shipDrain::phase == shipDrain::DRAIN && shipMode::restarts == 2, "the drain goes on");
  check(std::abs(shipDrain::level() - 70) <= 3 && shipDrain::progress() < 0.05f, "from the level the battery has now");
  run(10 * 60000);
  snap("ship mode: ten minutes later");
  check(shipDrain::progress() > 0.3f, "and the progress bar moves");
  world::usb = true;
  boot();
  run(500);
  check(drew("SHIP MODE CANCELED") && shipMode::state == shipMode::OFF, "a start with USB plugged in cancels it");
}

SCENARIO(ship_parcel) {
  loadNvs(CALIBRATED);
  somebodysDevice();
  boot();
  run(500);  // as at the end of the drain
  shipMode::erasePersonalData();
  shipMode::save(shipMode::ASLEEP);
  world::vbat = 3.53;
  for (auto cause : {ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_EXT1})
    check(staysAsleep(cause), "a reset, a movement, a power dip: it stays asleep, and nothing lights up");
  place(21);
  check(staysAsleep(ESP_SLEEP_WAKEUP_UNDEFINED), "also with the ball on the rails");
  lift();
  // an inspection on the way: USB in and out again
  world::usb = world::chg = true;
  boot(ESP_SLEEP_WAKEUP_EXT1);
  run(1500);
  snap("welcome");
  check(isOpen(WELCOME) && drew("put the ball on the rails") && drew("charging"), "USB: WELCOME");
  run(10 * 60000);
  snap("welcome: after a while");
  check(isOpen(WELCOME) && world::oledContrast < 100, "it waits for the ball, with a dim display");
  bool slept = false;
  world::usb = world::chg = false;
  try {
    run(2000);
  } catch (Sleep& s) {
    slept = !s.motionWakes;
  }
  check(slept && !world::busLive && !world::oledOn, "USB out without the ball: asleep again");
  check(staysAsleep(ESP_SLEEP_WAKEUP_EXT0), "and it stays asleep");
  // the real thing
  world::usb = world::chg = true;
  boot(ESP_SLEEP_WAKEUP_EXT1);
  run(3000);
  place(30);
  run(1800);
  snap("welcome: the rainbow");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 5000) && shipMode::state == shipMode::OFF,
        "USB and the ball: the main menu");
  world::usb = world::chg = false;
  check(!strcmp(settings.name, "TILTRAIL-1") && !settings.wifiName[0] && settings.brightness == 60 &&
            settings.volume == 3 && !settings.rearStripOff,
        "like new");
  check(lumenChase::best() == 0 && bestScore("lava2", 0) == 0 && !scoreSync::on && !scoreSync::tag[0] &&
            !scoreSync::hasKey,
        "no scores, no tag, no key");
  check(rails::state == rails::READY && positionError() < 0.35, "and the calibration is still right");
  check(openGame(RAINBOW_PLAY), "a game opens");
  lift();
  runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  // it is a normal device again: idle, then asleep until somebody moves it
  world::ext0Armed = false;
  slept = false;
  try {
    run(7 * 60000);
  } catch (Sleep& s) {
    slept = s.motionWakes;
  }
  check(slept && world::ext0Armed, "it sleeps as usual, and a movement wakes it");
  boot(ESP_SLEEP_WAKEUP_EXT0);
  run(500);
  check(isOpen(MAIN_MENU), "as usual");
}
