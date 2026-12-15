// Scenarios for Ship Mode: the drain, what is erased, the sleep that only USB ends, and the way back.
#pragma once

// ---- a battery that really empties ----
// The firmware's own curve for the voltage at rest, less what the load costs: at once (ohms), and
// more slowly over some minutes, as in a real cell.
struct Cell {
  double percent = 62, ampHours = 5, ohms = 0.07, slowOhms = 0.03, slowVolts = 0, cellAmps = 0;
  double restVolts() const {
    const auto& c = battery::CURVE;
    for (int i = 1; i < 11; i++) if (percent <= c[i].percent) return c[i - 1].volts + (c[i].volts - c[i - 1].volts) * (percent - c[i - 1].percent) / (c[i].percent - c[i - 1].percent);
    return 4.2;
  }
  void step(double seconds) {
    double ledAmps = simw::busLive ? battery::stripAmps() + 86 * 0.0009 : 0;
    cellAmps = ledAmps * 5 / (std::max(simw::vbat, 2.8) * 0.92) + 0.08;       // 80 mA for everything else
    percent -= cellAmps * seconds / 36 / ampHours;
    slowVolts += (cellAmps * slowOhms - slowVolts) * seconds / 240;
    simw::vbat = restVolts() - cellAmps * ohms - slowVolts;
  }
} cell;
static void useCell(double percent, double ampHours) {
  cell = Cell(); cell.percent = percent; cell.ampHours = ampHours; cell.step(0);
  static int ms; ms = 0;
  simw::everyMs = [] { if (++ms == 100) { ms = 0; cell.step(0.1); } };
}

// ---- helpers ----
static void openShipMode() {
  if (!present) { place(21); runUntil([] { return present; }, 2000); run(300); }
  check(pick(SET_IN_MAIN, 4, [] { return isOpen(SETTINGS_MENU); }) && pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }), "Settings > Device");
  run(1300);
  check(pick(2, 4, [] { return isOpen(SHIP_MODE); }), "Ship Mode");
}
static void sayYes() {                                     // the guard, as somebody who can read
  check(runUntil([] { return isOpen(CONFIRM); }, 15000), "then it asks");
  perLoop = confirmReader;
  check(runUntil([] { return isOpen(SHIP_DRAIN); }, 40000), "yes, three colors");
  perLoop = nullptr;
}
static std::string everythingSaved() { std::string s; for (auto& space : simw::nvs) for (auto& v : space.second) s += space.first + "/" + v.first + "=" + v.second + "\n"; return s; }
static void somebodysDevice() {                            // scores, a tag, WiFi, a name, and other settings
  simw::nvs["scores"]["lava2"] = "300"; simw::nvs["scores"]["summit"] = "21"; simw::nvs["scores"]["mp3"] = "251"; simw::nvs["lumen"]["high"] = "120";
  simw::nvs["cfg"]["name"] = "ZIPPY-OTTER"; simw::nvs["cfg"]["ssid"] = "Maple Street"; simw::nvs["cfg"]["pass"] = "correct horse";
  simw::nvs["cfg"]["br"] = "160"; simw::nvs["cfg"]["vol2"] = "1"; simw::nvs["cfg"]["rear"] = "1";
  simw::nvs["cfg"]["vcal"] = "2.011"; simw::nvs["cfg"]["rpk"] = "82";
  simw::nvs["sync"]["on"] = "1"; simw::nvs["sync"]["tagd"] = "1"; simw::nvs["sync"]["tag"] = "AJH"; simw::nvs["sync"]["chase"] = "120";
}
// Starts the device and tells whether it goes straight back to sleep, with nothing lit and no way to wake it but USB.
static bool darkLit = false;
static bool staysAsleep(esp_sleep_wakeup_cause_t cause) {
  auto before = simw::everyMs;
  darkLit = false; simw::oledOn = false; simw::ext0Armed = simw::ext1Armed = false; simw::imuReg[0x10] = 0x40;
  simw::everyMs = [] { if (simw::busLive || simw::oledOn || simw::buzzer.duty) darkLit = true; };
  uint32_t strips = simw::stripFrames, t0 = millis();
  bool slept = false;
  try { boot(cause); run(5000); } catch (simw::Sleep& s) { slept = true; }
  simw::everyMs = before;
  return slept && !darkLit && simw::stripFrames == strips && !simw::sensePower && millis() - t0 < 500
      && simw::ext1Armed && !simw::ext0Armed && simw::imuReg[0x10] == 0 && simw::imuReg[0x11] == 0;
}

// ================================================================= THE WHOLE WAY
static double leastAmps, mostAmps; static int brightest;
static void sc_ship_mode() {
  nvsLoad(NVS_CAL); somebodysDevice(); place(21); boot(); run(500);
  check(!strcmp(settings.name, "ZIPPY-OTTER") && settings.brightness == 160 && scoreSync::on, "somebody's device");
  useCell(62, 0.5);                                        // a tenth of the real battery, so this test is ten times shorter
  lift(); run(20000);
  openShipMode(); run(700); snap("ship mode: the plan");
  check(drew("% to 25%"), "it tells the level now and the target");
  check(drew("then it erases scores,") && drew("names, WiFi and settings"), "and what it will erase");
  sayYes(); run(700); snap("ship mode: take the ball off");
  check(simw::nvs["ship"].empty(), "nothing has started while the ball is on the rails");
  std::string before = everythingSaved();
  lift(); check(runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000), "it starts once the ball is off");
  // the load is steady, whatever the lights show, and whatever Brightness and Rear Strip are set to
  leastAmps = 9; mostAmps = 0; brightest = 0;
  perLoop = [] {
    if (shipDrain::phase != shipDrain::DRAIN || millis() - shipDrain::phaseStart < 100) return;
    double amps = battery::stripAmps(); leastAmps = std::min(leastAmps, amps); mostAmps = std::max(mostAmps, amps);
    for (int i = 0; i < NUM_LEDS * 3; i++) brightest = std::max<int>(brightest, strip.frontPixels()[i]);
  };
  run(2000); snap("ship mode: status"); run(8000); snap("ship mode: why"); run(8000); snap("ship mode: next");
  for (int k = 0; k < 8; k++) { run(40000); char b[40]; snprintf(b, sizeof b, "ship mode: lights %d", k); snap(b); }
  check(runUntil([] { return shipDrain::phase == shipDrain::REST; }, 3600000), "at 25 % it rests");
  printf("    the drain: %.0f %% left when the rest began, %d %% on the display; the colors took %.3f to %.3f A, brightest level %d\n", cell.percent, battery::percent, leastAmps, mostAmps, brightest);
  check(leastAmps > 0.60 && mostAmps < 0.64, "every picture takes the same current");
  check(brightest < 250, "and no LED is at its limit");
  run(1500); snap("ship mode: resting");
  check(!simw::busLive && drew("for a true reading."), "with the lights and their supply off");
  int rests = 1; static bool resting; resting = true;
  while (shipDrain::phase != shipDrain::ENDING && rests < 9) { runUntil([] { return shipDrain::phase != (resting ? shipDrain::REST : shipDrain::DRAIN); }, 3600000); resting = shipDrain::phase == shipDrain::REST; if (resting) rests++; }
  printf("    %d rest(s), %.1f %% left at the end, %d %% on the display\n", rests, cell.percent, battery::percent);
  check(shipDrain::phase == shipDrain::ENDING && battery::percent <= 25 && battery::percent >= 22, "it ends at 25 % on its own display, measured at rest");
  perLoop = nullptr;
  check(everythingSaved().find("ZIPPY-OTTER") != std::string::npos, "until then nothing is erased");
  run(2500); snap("ship mode: the ending");
  check(runUntil([] { return shipDrain::phase == shipDrain::GOODBYE; }, 9000), "the light draws in and goes out");
  run(800); snap("ship mode: goodbye");
  check(drew("Only USB wakes it."), "the last screen");
  bool slept = false;
  try { run(15000); } catch (simw::Sleep& s) { slept = !s.motionWake; }
  check(slept && !simw::busLive && !simw::oledOn && !simw::sensePower, "then everything is dark");
  check(simw::ext1Armed && !simw::ext0Armed && simw::imuReg[0x10] == 0, "only USB wakes it, and the motion sensor is off");

  // what is left in the flash
  std::string after = everythingSaved();
  for (const char* gone : {"ZIPPY", "Maple", "correct horse", "AJH", "scores/", "lumen/", "sync/", "nvs.net80211/"}) check(after.find(gone) == std::string::npos, std::string("erased: ") + gone);
  check(after.find("cfg/br=60\n") != std::string::npos && after.find("cfg/vol2=3\n") != std::string::npos && after.find("cfg/rear=0\n") != std::string::npos && after.find("cfg/name=TILTRAIL-1\n") != std::string::npos, "the settings are the defaults");
  check(std::fabs(atof(simw::nvs["cfg"]["vcal"].c_str()) - 2.011) < 0.001 && simw::nvs["cfg"]["rpk"] == "82", "the battery's calibration stays");
  std::string railsBefore, railsAfter;
  for (auto* t : {&before, &after}) { std::stringstream lines(*t); std::string l; while (std::getline(lines, l)) if (l.rfind("rails/", 0) == 0) (t == &before ? railsBefore : railsAfter) += l + "\n"; }
  check(railsBefore == railsAfter && !railsAfter.empty(), "and so does the calibration of the rails");
  nvsSave(nvsPath("nvs_shipped.txt"));
}

// From full, with the real capacity: how long does it take?
static void sc_ship_full() {
  bootCalibrated(21); useCell(100, 5); lift(); run(20000);
  openShipMode(); run(700); snap("ship mode: the plan, full battery"); sayYes();
  lift(); check(runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000), "it starts");
  static double least, most; least = 9; most = 0;
  perLoop = [] { if (shipDrain::phase == shipDrain::DRAIN && millis() - shipDrain::phaseStart > 1000) { least = std::min(least, cell.cellAmps); most = std::max(most, cell.cellAmps); } };
  uint64_t t0 = simw::us; bool slept = false; std::string minutes;
  try { for (int k = 0; k < 60; k++) { run(5 * 60000); if (k % 6 == 0) { char b[60]; snprintf(b, sizeof b, "ship mode: after %d min", (k + 1) * 5); snap(b); snprintf(b, sizeof b, " %d:%.0f%%", (k + 1) * 5, cell.percent); minutes += b; } } }
  catch (simw::Sleep&) { slept = true; }
  perLoop = nullptr;
  double hours = (simw::us - t0) / 3.6e9;
  printf("    from a full battery: %.1f h,%s; %.2f to %.2f A from the cell; %.1f %% left\n", hours, minutes.c_str(), least, most, cell.percent);
  check(slept && hours > 3 && hours < 5, "from a full battery it takes about 4 hours");
  check(cell.percent > 20 && cell.percent < 30, "and leaves 25 % in the battery");
}

// ================================================================= BEFORE IT STARTS
static void sc_ship_checks() {
  bootCalibrated(21);
  openShipMode(); run(300);
  simw::usb = true; run(1200); snap("ship mode: unplug USB");
  check(isOpen(SHIP_MODE) && drew("UNPLUG USB FIRST"), "with USB in, it asks to unplug it");
  run(20000); check(isOpen(SHIP_MODE), "and waits for that");
  simw::usb = false; run(1000); snap("ship mode: the plan");
  check(drew("then it erases scores,"), "then it shows the plan");
  // the guard: rolling to an end is a no
  check(runUntil([] { return isOpen(CONFIRM); }, 15000), "it asks"); tilt(80);
  check(runUntil([] { return isOpen(DEVICE_MENU); }, 9000) && drew("CANCELED") && simw::nvs["ship"].empty(), "no: back to Device");
  // the ball stays on: nothing starts
  level(); lift(); run(5000); openShipMode(); sayYes();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 70000) && shipMode::state == shipMode::OFF, "if nobody takes the ball off, it gives up after a minute");
  // too little in the battery
  simw::vbat = 3.42; run(60000);
  openShipMode(); run(800); snap("ship mode: charge first");
  check(drew("CHARGE FIRST") && runUntil([] { return isOpen(DEVICE_MENU); }, 6000), "with less than 15 % it wants to be charged first");
  // between 15 and 25 %: no drain
  lift(); simw::vbat = 3.50; run(60000);
  openShipMode(); run(800); snap("ship mode: the battery is low enough");
  check(drew("%: good") && drew("takes about 1 min"), "at 25 % or less there is nothing to drain");
  sayYes(); lift();
  check(runUntil([] { return shipDrain::phase == shipDrain::ENDING; }, 4000), "so it goes straight to the end");
  bool slept = false; try { run(20000); } catch (simw::Sleep& s) { slept = !s.motionWake; }
  check(slept && shipMode::state == shipMode::ASLEEP, "and to sleep");
}

// ================================================================= CANCEL, RESTART
static void sc_ship_cancel() {
  nvsLoad(NVS_CAL); somebodysDevice(); place(21); boot(); run(500); useCell(80, 5); lift(); run(20000);
  std::string before = everythingSaved();
  auto sameAsBefore = [&] { std::string now = everythingSaved(); size_t ship = now.find("ship/"); if (ship != std::string::npos) now.erase(ship, now.find("\nsync/") + 1 - ship); return now == before; };
  openShipMode(); sayYes(); lift(); runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000); run(60000);
  simw::usb = true;
  check(runUntil([] { return isOpen(MESSAGE); }, 500) && drew("SHIP MODE CANCELED"), "plugging in USB cancels it"); run(500); snap("ship mode: canceled");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000) && shipMode::state == shipMode::OFF && sameAsBefore(), "a normal device again, and nothing is erased");
  simw::usb = false; run(1000);
  check(strip.getBrightness() == allowedBrightness(160) && strip.rearMode() == LedStrips::REAR_OFF, "with its own brightness and rear strip");
  // the ball: touching it is not enough
  openShipMode(); sayYes(); lift(); runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000); run(30000);
  place(12); run(1500); snap("ship mode: cancel?"); lift(); run(3000);
  check(isOpen(SHIP_DRAIN) && shipDrain::phase == shipDrain::DRAIN, "a ball that is on for a moment doesn't cancel");
  useCell(26, 0.5); check(runUntil([] { return shipDrain::phase == shipDrain::REST; }, 1800000), "resting"); run(5000);
  place(12); level(); run(3500);
  check(shipMode::state == shipMode::OFF && sameAsBefore(), "holding it for 3 seconds does, also during the rest");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000) && simw::busLive, "with the lights back on");
  nvsLoad(NVS_CAL); shipMode::load(); check(shipMode::state == shipMode::OFF, "");
}
static void sc_ship_restart() {
  nvsLoad(NVS_CAL); somebodysDevice(); place(21); boot(); run(500); useCell(80, 5); lift(); run(20000);
  openShipMode(); sayYes(); lift(); runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000); run(60000);
  for (int k = 1; k <= 3; k++) {
    boot(); run(3000);
    check(isOpen(SHIP_DRAIN) && shipDrain::phase == shipDrain::DRAIN && battery::stripAmps() > 0.6, "after a restart the drain goes on, time " + std::to_string(k));
  }
  check(staysAsleep(ESP_SLEEP_WAKEUP_UNDEFINED) && shipMode::state == shipMode::NOT_FINISHED, "after the fourth it goes dark");
  check(staysAsleep(ESP_SLEEP_WAKEUP_EXT0), "and stays dark");
  check(everythingSaved().find("ZIPPY-OTTER") != std::string::npos, "nothing is erased");
  simw::usb = true; boot(ESP_SLEEP_WAKEUP_EXT1); run(1000); snap("ship mode: drain not finished");
  check(drew("DRAIN NOT FINISHED"), "the next USB power tells");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 8000) && shipMode::state == shipMode::OFF, "and it's a normal device again");
  simw::usb = false; boot(); run(500); check(isOpen(MAIN_MENU), "after a restart, too");
  // a battery that can't be emptied, because a strip has come off, say
  openShipMode(); sayYes(); lift(); runUntil([] { return shipDrain::phase == shipDrain::DRAIN; }, 4000);
  simw::everyMs = nullptr; simw::vbat = 3.9;
  bool slept = false; try { run(7 * 3600000); } catch (simw::Sleep& s) { slept = !s.motionWake; }
  check(slept && shipMode::state == shipMode::NOT_FINISHED, "after 6 hours it gives up");
}

// The same in a fresh program, where nothing is left in memory: the battery hasn't been measured yet when the drain goes on.
static void sc_ship_resume() {
  nvsLoad(NVS_CAL); somebodysDevice(); simw::nvs["ship"]["state"] = std::to_string(shipMode::DRAINING); simw::nvs["ship"]["restarts"] = "1";
  useCell(70, 0.5); boot(); run(3000); snap("ship mode: after a restart");
  check(isOpen(SHIP_DRAIN) && shipDrain::phase == shipDrain::DRAIN && shipMode::restarts == 2, "the drain goes on");
  check(std::abs(shipDrain::level() - 70) <= 3 && shipDrain::progress() < 0.05f, "from the level the battery has now");
  run(10 * 60000); snap("ship mode: ten minutes later");
  check(shipDrain::progress() > 0.3f, "and the progress bar moves");
  simw::usb = true; boot(); run(500);
  check(drew("SHIP MODE CANCELED") && shipMode::state == shipMode::OFF, "a start with USB plugged in cancels it");
}

// ================================================================= IN THE PARCEL, AND OUT OF IT
static void sc_ship_parcel() {
  nvsLoad(nvsPath("nvs_shipped.txt")); simw::vbat = 3.53;
  for (auto cause : {ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_EXT1}) check(staysAsleep(cause), "a reset, a movement, a power dip: it stays asleep, and nothing lights up");
  place(21); check(staysAsleep(ESP_SLEEP_WAKEUP_UNDEFINED), "also with the ball on the rails"); lift();
  // an inspection on the way: USB in and out again
  simw::usb = simw::chg = true; boot(ESP_SLEEP_WAKEUP_EXT1); run(1500); snap("welcome");
  check(isOpen(WELCOME) && drew("put the ball on the rails") && drew("charging"), "USB: WELCOME");
  run(10 * 60000); snap("welcome: after a while");
  check(isOpen(WELCOME) && simw::oledContrast < 100, "it waits for the ball, with a dim display");
  bool slept = false; simw::usb = simw::chg = false;
  try { run(2000); } catch (simw::Sleep& s) { slept = !s.motionWake; }
  check(slept && !simw::busLive && !simw::oledOn, "USB out without the ball: asleep again");
  check(staysAsleep(ESP_SLEEP_WAKEUP_EXT0), "and it stays asleep");
  // the real thing
  simw::usb = simw::chg = true; boot(ESP_SLEEP_WAKEUP_EXT1); run(3000);
  place(30); run(1800); snap("welcome: the rainbow");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 5000) && shipMode::state == shipMode::OFF, "USB and the ball: the main menu");
  simw::usb = simw::chg = false;
  check(!strcmp(settings.name, "TILTRAIL-1") && !settings.wifiName[0] && settings.brightness == 60 && settings.volume == 3 && !settings.rearStripOff, "like new");
  check(lumenChase::best() == 0 && bestScore("lava2", 0) == 0 && !scoreSync::on && !scoreSync::tag[0] && !scoreSync::hasKey, "no scores, no tag, no key");
  check(rails::state == rails::READY && positionError() < 0.35, "and the calibration is still right");
  check(openGame(RAINBOW_PLAY), "a game opens"); lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  // it is a normal device again: idle, then asleep until somebody moves it
  simw::ext0Armed = false; slept = false;
  try { run(7 * 60000); } catch (simw::Sleep& s) { slept = s.motionWake; }
  check(slept && simw::ext0Armed, "it sleeps as usual, and a movement wakes it");
  boot(ESP_SLEEP_WAKEUP_EXT0); run(500); check(isOpen(MAIN_MENU), "as usual");
}
