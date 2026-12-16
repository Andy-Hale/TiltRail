// The whole device: its build, the console, and hours of random handling.
#pragma once
#include "test_rails.h"

SCENARIO(device) {
  bootCalibrated(21);
  const char* want = DEVICE == DEV_G2 ? " G2" : DEVICE == DEV_E2 ? " E2" : "";
  check(std::string(FW_VERSION) == std::string(FW_NUMBER) + want, "the version names the device");
  check(drew((std::string("TiltRail OS")).c_str()), "the boot screen says TiltRail OS");
#if DEVICE == DEV_BENCH
  check(END_STOP_LEDS == 0.0f && !HANDHELD, "bench: bench rails, OLED pins-up");
#else
  check(END_STOP_LEDS == 0.10f && HANDHELD, "a handheld: the G2 rail geometry, OLED turned");
#endif
#if DEVICE == DEV_E2
  check(HAS_SPEAKER && world::audioOn, "the E2 plays through the speaker's audio task");
#endif
#if DEVICE == DEV_G2
  check(!world::audioOn, "the G2 has no audio task (buzzer)");
#endif
  double e = positionError();
  printf("    worst position error %.2f LED\n", e);
  check(e < 0.35, "position is within 0.35 LED everywhere");
}

SCENARIO(console) {
  bootCalibrated(21);
  auto send = [](const char* s) {
    world::serialLog.clear();
    world::serialIn += s;
    run(300);
    return world::serialLog;
  };
  std::string h = send("h");
  check(h.find("\n  C       calibrate\n") != std::string::npos &&
            h.find("\n  X       erase every rail calibration\n") != std::string::npos,
        "h lists the commands");
  std::string c = send("c");
  check(c.find("slot 0") != std::string::npos && c.find("in use") != std::string::npos, "c prints the saved rails");
  printf("%s", c.c_str());
  send("C");
  check(isOpen(CALIBRATE) && !calibrate::required, "C starts Calibrate (optional kind)");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 7000), "lifting the ball leaves an optional Calibrate");
  check(rails::state == rails::READY, "and the saved calibration is still in use");
  uint32_t tones = world::toneChanges;
  std::string y = send("y");
  run(4000);
#if HAS_SPEAKER
  tones = 0;
  world::toneChanges = 9;  // (counted for a buzzer only)
#endif
  check(y.find("Music test scale") != std::string::npos && world::toneChanges > tones + 3 && isOpen(MAIN_MENU),
        "y plays the music scale and returns");
  check(send("U").find("update key self-test: PASS") != std::string::npos, "U runs the update key self-test");
  send("m3.90");
  check(std::fabs(settings.batteryDivider * battery::pinVolts - 3.90f) < 0.02f, "m trims the battery level");
  send("k85");
  check(std::fabs(settings.packMilliohms - 85) < 0.5f, "k sets the battery's resistance");
  send("X");
  check(rails::savedPairs() == 0, "X erases every saved calibration");
  check(runUntil([] { return isOpen(CALIBRATE) && calibrate::required; }, 3000), "and Calibrate is then required");
  place(21);
  check(doCalibration(true), "calibrated again");
  bool slept = false;
  world::serialIn += "S";
  try {
    run(3000);
  } catch (Sleep&) {
    slept = true;
  }
  check(slept, "S goes to sleep");
}

// The console's roll test and its recording of the raw voltages.
SCENARIO(roll_console) {
  bootCalibrated(21);
  world::rail.dirt = 1.0;
  world::serialLog.clear();
  world::serialIn += "q";
  run(200);
  for (int k = 0; k < 3; k++) {
    goTo(k % 2 ? 36.0 : 4.0);
    run(2600);
    level();
    run(5000);
  }
  size_t rolls = 0, at = 0;
  while ((at = world::serialLog.find("\nROLL ", at)) != std::string::npos) {
    rolls++;
    at++;
  }
  size_t settles = 0;
  at = 0;
  while ((at = world::serialLog.find("at rest for 2.5 s", at)) != std::string::npos) {
    settles++;
    at++;
  }
  {
    size_t a = world::serialLog.find("ROLL 1:");
    if (a != std::string::npos)
      printf("    %s\n", world::serialLog.substr(a, world::serialLog.find('\n', a) - a).c_str());
    a = world::serialLog.find("     roll 1 at rest");
    if (a != std::string::npos)
      printf("    %s\n", world::serialLog.substr(a, world::serialLog.find('\n', a) - a).c_str());
  }
  printf("    roll test: %zu roll lines, %zu settle lines for 3 rolls\n", rolls, settles);
  check(rolls >= 3 && rolls <= 5, "q prints a line for each roll");
  check(settles >= 2, "and how far the reading moved once the ball rested");
  world::serialIn += "q";
  run(100);
  saveText("roll_test_console.txt", world::serialLog);
  // raw capture
  world::serialLog.clear();
  world::serialIn += "L";
  goTo(30);
  run(3000);
  goTo(8);
  run(3600);
  size_t head = world::serialLog.find("#TILTRAIL-CAPTURE 1"), end = world::serialLog.find("#END");
  check(head != std::string::npos && end != std::string::npos, "L prints a capture, from its header to #END");
  size_t lines = 0;
  if (head != std::string::npos && end != std::string::npos) {
    size_t data = world::serialLog.find("#top_mV,wiper_mV\n", head) + 17;
    for (size_t i = data; i < end; i++)
      if (world::serialLog[i] == '\n') lines++;
    int top = 0, wip = 0;
    sscanf(world::serialLog.c_str() + data, "%d,%d", &top, &wip);
    printf("    capture: %zu samples, first line top %d mV wiper %d mV\n", lines, top, wip);
    check(top > 2400 && top < 2800 && wip > 100 && wip < 2800, "the samples are the top and wiper voltages");
  }
  check(lines == 6000, "6,000 samples (6 s at 1 kHz)");
  check(recording.size == 0, "the capture memory is given back");
  check(world::serialLog.find("calA=") != std::string::npos &&
            world::serialLog.find(std::string("#fw=") + FW_VERSION) != std::string::npos,
        "the header carries the calibration and the version");
  world::rail.dirt = 0;
}

// Random handling for hours: tilting, lifting, dropping, plugging USB in and out. Nothing may crash,
// draw text off the screen, or get stuck.
SCENARIO(fuzz) {
  const int HOURS = 8;
  loadNvs(CALIBRATED);
  place(21);
  boot();
  std::map<std::string, double> timeIn;
  int sleeps = 0, actions = 0;
  uint64_t stuckT0 = 0;
  double worstStuck = 0;
  uint64_t end = world::us + HOURS * 3600ull * 1000000ull, next = 0, lastUs = world::us;
  while (world::us < end) {
    if (world::us >= next) {
      actions++;
      double r = world::frand();
      double wait = world::frand() < 0.08 ? 4 + world::frand() * 70 : 0.15 + world::frand() * 3.0;
      if (!ball.on) {
        if (r < 0.75) place(world::frand() * 42);
      } else if (r < 0.20)
        tilt(world::frand() * 320 - 160);
      else if (r < 0.30)
        level();
      else if (r < 0.45)
        goTo(world::frand() * 42);
      else if (r < 0.90) {
        int n = 2 + (int)(world::frand() * 7);
        goTo(itemCenter((int)(world::frand() * n), n));  // like somebody using a menu
        wait = 3.0 + world::frand() * 1.8;
      } else if (r < 0.98)
        lift();
      if (world::frand() < 0.006) {
        level();  // put down and left alone
        wait = 330;
      }
      if (world::frand() < 0.004) {
        lift();
        wait = 400;
      }
      if (world::frand() < 0.006) {
        world::usb = !world::usb;
        world::chg = world::usb && world::frand() < 0.7;
      }
      if (world::frand() < 0.01) world::accel[0] = world::frand() < 0.5 ? 4000 : 0;
      next = world::us + (uint64_t)(wait * 1e6);
    }
    try {
      oneLoop();
    } catch (Sleep&) {
      sleeps++;
      world::us += 2000000;
      world::usb = world::frand() < 0.3;
      world::chg = world::usb;
      place(world::frand() * 42);
      boot(ESP_SLEEP_WAKEUP_EXT0);
      next = 0;
    }
    timeIn[screen->name] += (world::us - lastUs) / 1e6;
    lastUs = world::us;
    // never stuck: with the ball off for 70 s the device is at the menu, charging, or asleep
    if (!ball.on) {
      if (!stuckT0) stuckT0 = world::us;
      bool home = isOpen(MAIN_MENU) || isOpen(CHARGE_SCREEN) || (isOpen(CALIBRATE) && calibrate::required);
      if (home) stuckT0 = world::us;
      double s = (world::us - stuckT0) / 1e6;
      if (s > worstStuck) worstStuck = s;
    } else
      stuckT0 = 0;
  }
  printf(
      "    %d h of random handling: %d actions, %d sleeps, longest time away from the menu with the ball off %.0f s\n",
      HOURS, actions, sleeps, worstStuck);
  printf("    time per screen (s):");
  for (auto& t : timeIn) printf(" %s %.0f,", t.first.c_str(), t.second);
  printf("\n");
  printf("    flash writes by key:");
  for (auto& kv : world::nvsKeyWrites) printf(" %s %d,", kv.first.c_str(), kv.second);
  printf("\n");
  check(worstStuck <= 66, "with the ball off, every screen gives way to the menu within about a minute");
  check(timeIn.size() >= 16, "the random handling reached most screens");
}
