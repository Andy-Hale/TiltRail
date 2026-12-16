// Charging, sleeping and waking up, and an empty battery.
#pragma once
#include "player.h"

SCENARIO(charge_screen) {
  world::usb = true;
  world::chg = true;
  world::vbat = 3.92;
  bootCalibrated(21, false);
  bool slept = false;
  try {
    check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 5000),
          "on USB with no ball the charge screen shows within 5 s");
  } catch (Sleep&) {
    slept = true;
  }
  check(!slept, "it does not go to sleep on USB");
  run(1500);
  snap("charging (live)");
  check(chargeScreen::bright && world::busLive && world::oledContrast == NORMAL_CONTRAST,
        "live: bus on, OLED at full contrast");
  check(drew("CHARGING") && drew("place the ball to play"), "it says CHARGING and how to play");
  {
    int lit = litPixels();
    printf("    live gauge: %d LEDs lit at about %d%%, %.2f A\n", lit, battery::shownPercent(), battery::ledAmps);
    check(lit >= 10 && lit <= 43, "the strips show the level as a gauge");
    check(battery::ledAmps < 0.35f, "the gauge draws little current");
  }
  run(700);
  snap("charging (live), a moment later");
  printf("    shown while charging at %.2f V: about %d%% (plain reading %d%%)\n", world::vbat, battery::shownPercent(),
         battery::percent);
  check(battery::shownPercent() < battery::percent, "the level shown while charging is below the raw reading");
  // the ball brings the normal OS straight back; lifting it brings the charge screen back
  place(12);
  check(runUntil([] { return isOpen(MAIN_MENU); }, 1500), "placing the ball leaves the charge screen");
  run(500);
  snap("menu after the ball is placed");
  lift();
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 4000), "lifting the ball brings it back");
  // after 3 minutes: the dim screen, bus off
  check(runUntil([] { return !chargeScreen::bright; }, 4 * 60 * 1000), "after 3 minutes it goes to rest");
  run(1500);
  snap("charging (rest)");
  check(!world::busLive, "rest: the 5 V bus is off");
  check(world::oledOn && world::oledContrast < 100, "rest: the OLED is on, dimmed");
  world::vbat = 4.19;
  run(60000);
  snap("charging, nearly full");
  check(battery::shownPercent() <= 99, "never 100 % while the charger is still working");
  world::chg = false;
  run(8000);
  snap("charged");
  world::chgFault = true;
  run(9000);
  snap("charger fault");
  check(chargeScreen::fault, "a blinking CHG line is shown as a fault");
  world::chgFault = false;
  world::chg = true;
  // picking it up shows the live screen again
  world::accel[0] = 5000;
  check(runUntil([] { return chargeScreen::bright; }, 3000) && isOpen(CHARGE_SCREEN),
        "picking the device up shows the live screen again");
  check(world::busLive && world::oledContrast == NORMAL_CONTRAST, "bus on, OLED back to normal");
  world::accel[0] = 0;
  // unplugged while live: somebody is here, so the menu (not sleep)
  world::usb = false;
  world::chg = false;
  bool s1 = false;
  try {
    check(runUntil([] { return isOpen(MAIN_MENU); }, 3000), "unplugging USB while live returns to the menu");
  } catch (Sleep&) {
    s1 = true;
  }
  check(!s1, "and does not sleep at once");
  // plugged in again, left alone until rest, then unplugged: the normal sleep
  run(6000);
  static int opened;
  static const Screen* before;
  opened = 0;
  before = screen;
  perLoop = [] {
    if (screen != before && isOpen(CHARGE_SCREEN)) opened++;
    before = screen;
  };
  world::usb = true;
  world::chg = true;
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 5000), "plugged in again: charge screen again");
  run(3000);
  perLoop = nullptr;
  check(isOpen(CHARGE_SCREEN) && opened == 1, "it opens once, and stays");
  check(runUntil([] { return !chargeScreen::bright; }, 4 * 60 * 1000), "rest again");
  world::usb = false;
  world::chg = false;
  bool s2 = false;
  try {
    run(3000);
  } catch (Sleep& s) {
    s2 = s.motionWakes;
  }
  check(s2, "unplugging USB from the resting charge screen goes to the normal (motion-wake) sleep");
}

SCENARIO(charge_full_sleep) {
  world::usb = true;
  world::chg = false;
  world::vbat = 4.19;
  bootCalibrated(21, false);
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 6 * 60 * 1000), "charge screen");
  bool slept = false;
  uint32_t t0 = millis();
  try {
    run(40 * 60 * 1000);
  } catch (Sleep&) {
    slept = true;
  }
  printf("    fully charged: screen stayed on %.0f minutes, then slept\n", (millis() - t0) / 60000.0);
  check(slept && millis() - t0 >= 29 * 60 * 1000, "30 minutes after the charge finishes the screen goes off (sleep)");
}

SCENARIO(usb_wake) {
  world::usb = true;
  world::chg = true;
  world::vbat = 3.6;
  loadNvs(CALIBRATED);
  boot(ESP_SLEEP_WAKEUP_EXT1);
  run(1500);
  check(isOpen(CHARGE_SCREEN), "woken by USB being plugged in: straight to the charge screen");
  snap("charge screen after USB wake");
}

SCENARIO(idle_sleep) {
  bootCalibrated(21, false);
  bool slept = false;
  uint32_t t0 = millis();
  try {
    run(6 * 60 * 1000);
  } catch (Sleep& s) {
    slept = s.motionWakes;
  }
  printf("    on battery, no ball: slept after %.1f minutes\n", (millis() - t0) / 60000.0);
  check(slept && millis() - t0 >= 299000 && millis() - t0 <= 305000, "on battery the 5-minute idle sleep is unchanged");
}

SCENARIO(no_imu) {
  world::imuFitted = false;
  world::usb = true;
  world::chg = true;
  bootCalibrated(21, false);
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 6 * 60 * 1000), "no IMU, on USB: the charge screen still comes");
  world::usb = false;
  world::chg = false;
  bool slept = false;
  try {
    run(4000);
  } catch (Sleep&) {
    slept = true;
  }
  check(!slept && isOpen(MAIN_MENU), "no IMU: unplugging returns to the menu (it could never wake from sleep)");
}

void emptyBattery(bool plugIn) {
  bootCalibrated(21);
  run(1000);
  world::vbat = 2.85;
  // the cable goes in while "charge me" is still on the screen
  static uint64_t shownAt;
  shownAt = 0;
  world::everyMs = [plugIn] {
    if (!shownAt && drew("charge me")) shownAt = world::us;
    if (plugIn && shownAt && world::us - shownAt > 600000) world::usb = true;
  };
  bool slept = false;
  try {
    run(120000);
  } catch (Sleep&) {
    slept = true;
  }
  world::everyMs = nullptr;
  check(slept, "an empty battery puts the device to sleep");
  check(!world::ext0Armed, "a movement does not wake it: that would empty the cell further");
  check(world::ext1Armed, "plugging in USB wakes it");
}

SCENARIO(empty_battery) { emptyBattery(false); }

SCENARIO(empty_battery_plug) { emptyBattery(true); }

// A bump in a bag wakes it. It may not chime at every one.
SCENARIO(bump_wake) {
  loadNvs(CALIBRATED);
  // in a bag: a movement wakes it, and nobody places a ball
  boot(ESP_SLEEP_WAKEUP_EXT0);
  uint32_t t0 = millis();
  bool slept = false;
  try {
    run(8 * 60 * 1000);
  } catch (Sleep& s) {
    slept = s.motionWakes;
  }
  printf("    woken by a bump, no ball: awake for %.0f s\n", (millis() - t0) / 1000.0);
  check(slept && millis() - t0 < 45000, "woken by a bump, it goes back to sleep within 45 s");
#if HAS_SPEAKER
  uint32_t sounds = mixer::requests;
  boot(ESP_SLEEP_WAKEUP_EXT0);
  check(mixer::requests == sounds, "the next bump wakes it quietly");
#else
  boot(ESP_SLEEP_WAKEUP_EXT0);
#endif
  // somebody has picked it up: with a ball on the rails it stays awake as usual
  run(5000);
  place(21);
  run(1000);
  lift();
  t0 = millis();
  slept = false;
  try {
    run(8 * 60 * 1000);
  } catch (Sleep&) {
    slept = true;
  }
  check(slept && millis() - t0 >= 290000, "once a ball has been placed, the idle time is 5 minutes again");
}

SCENARIO(brightness_low_battery) {
  bootCalibrated(21);
  lift();
  world::vbat = 3.25;
  runUntil([] { return batteryLow; }, 30000);
  check(batteryLow, "the battery is low: the strips are dimmed");
  place(21);
  run(300);
  check(pick(SET_IN_MAIN, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_BRIGHT, SET_N, [] { return isOpen(BRIGHTNESS_MENU); }), "Brightness");
  check(pick(5, 6, [] { return isOpen(SETTINGS_MENU); }), "the brightest setting");
  check(strip.getBrightness() == LOW_BATTERY_BRIGHTNESS, "a low battery still limits it");
  lift();
  world::vbat = 3.95;
  runUntil([] { return !batteryLow; }, 60000);
  check(strip.getBrightness() == MAX_BRIGHTNESS, "charged again, the strips get the brightness that was chosen");
  boot();
  check(strip.getBrightness() == MAX_BRIGHTNESS, "also after a restart");
}
