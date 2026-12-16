// The serial console, for building and repairing a device. Open the Arduino IDE's Serial Monitor
// (115200 baud) and type a letter. h lists them all.
#pragma once
#include "measurements.h"
#include "menus.h"

namespace console {
  const char HELP[] = R"(
TiltRail OS console
  h       this list
  d       statistics every second: how steady is the position, how good is the contact?
  q       roll test: a line for each roll of the ball
  L       record 6 s of raw samples, and print them as CSV
  p       values for the Arduino IDE's Serial Plotter
  t       LED test: do the strips disturb the position? (20 s)
  v       the battery, every second
  m3.531  trim the battery level: the voltage your meter shows at the battery, strips dark
  k70     trim the battery level: the battery's resistance with wires and plug, in milliohms
  c       the saved calibrations
  C       calibrate
  X       erase every rail calibration
  y       play the scale of the song that was open last in Music
  U       self-test: would this firmware accept a signed update?
  K       self-test: can it sign scores for the leaderboard?
  S       sleep
)";

  bool batteryLog = false, plotter = false;
  uint32_t lastLog, lastPlot;

  void trimBatteryVolts() {
    float volts = Serial.parseFloat();
    if (volts <= 2.5f || volts >= 4.5f || battery::pinVolts <= 0.5f) {
      Serial.println("\n>> usage: m3.531 - what a voltmeter shows at the battery, with the LEDs dark");
      return;
    }
    settings.batteryDivider = volts / battery::pinVolts;
    saveSettings();
    Serial.printf("\n>> battery divider = %.4f  (meter %.3f V / pin %.3f V)\n", settings.batteryDivider, volts, battery::pinVolts);
  }

  void trimBatteryResistance() {
    float milliohms = Serial.parseFloat();
    if (milliohms < 10 || milliohms > 300) {
      Serial.println("\n>> usage: k70 - milliohms, 10 to 300");
      return;
    }
    settings.packMilliohms = milliohms;
    saveSettings();
    Serial.printf("\n>> battery resistance = %.0f milliohms\n", milliohms);
  }

  void printBattery() {
    Serial.printf("battery: pin %.3f V, under load %.3f V, LEDs %.2f A, in all %.2f A, loss %.3f V, "
                  "without load %.3f V, %3d%%%s%s%s\n",
                  battery::pinVolts, battery::loadedVolts, battery::ledAmps, battery::cellAmps,
                  battery::cellAmps * settings.packMilliohms / 1000, battery::volts, battery::percent,
                  usbConnected() ? "  USB" : "", charging() ? "  CHARGING" : "", batteryLow ? "  LOW" : "");
  }

  void printPlotterLine() {
    Serial.printf("wiper:%u,wiper_min:%u,wiper_max:%u,top:%u,position_x50:%d,smoothed_x50:%d,present:%d\n",
                  wiperMv, wiperMinMv, wiperMaxMv, railTopMv, (int)(rawPos * 50), (int)(ballPos * 50), present ? 2600 : 0);
  }

  void run(char command, uint32_t now) {
    switch (command) {
      case 'h':
      case '?': Serial.print(HELP); break;
      case 'd':
        statistics::on = !statistics::on;
        statistics::restart();
        lastLog = now;
        Serial.println(statistics::on ? "\n>> stats ON  (hold the ball still, or roll it)" : "\n>> stats OFF");
        break;
      case 'q':
        if (rollTest::phase == rollTest::OFF) rollTest::start();
        else rollTest::phase = rollTest::OFF;
        Serial.println(rollTest::phase ? "\n>> roll test ON: roll the ball, then let it rest 3 s. One line per roll"
                                       : "\n>> roll test OFF");
        break;
      case 'L': rawRecording::start(); break;
      case 'p':
        plotter = !plotter;
        lastPlot = now;
        if (!plotter) Serial.println("\n>> plot OFF");
        break;
      case 't': ledTest::start(now); break;
      case 'v':
        batteryLog = !batteryLog;
        lastLog = now;
        Serial.println(batteryLog ? "\n>> battery log ON" : "\n>> battery log OFF");
        break;
      case 'm': trimBatteryVolts(); break;
      case 'k': trimBatteryResistance(); break;
      case 'c':
        rails::print();
        Serial.printf("  battery divider %.4f, battery resistance %.0f milliohms\n",
                      settings.batteryDivider, settings.packMilliohms);
        break;
      case 'C':
        Serial.println("\n>> starting Calibrate");
        openCalibrate(false, MAIN_MENU);
        break;
      case 'X':
        rails::eraseAll();
        rails::identify(railTopMv);
        Serial.println("\n>> every rail calibration erased");
        break;
      case 'y': music::playScale(); break;
      case 'U':
        Serial.printf("\n>> update key self-test: %s\n", updateKeyWorks()
                      ? "PASS - updates signed with the TiltRail key will be accepted"
                      : "FAIL - they will be refused (right, if this firmware has a key of your own)");
        break;
      case 'K':
        Serial.printf("\n>> score sync signing self-test: %s\n",
                      syncSelfTest() ? "PASS" : "FAIL - Score Sync can not sign on this board");
        break;
      case 'S':
        Serial.println("\n>> going to sleep - move the device to wake it");
        autoSleep::sleepNow("tilt or lift to wake", true);
        break;
    }
  }

  // loop() calls this on every pass.
  void update(uint32_t now, bool newSamples) {
    if (newSamples) {
      rollTest::tick(now);
      statistics::add();
    }
    while (Serial.available()) run(Serial.read(), now);
    rawRecording::printWhenFull();
    if (plotter && every(10, lastPlot, now)) printPlotterLine();
    if ((batteryLog || statistics::on) && every(1000, lastLog, now)) {
      if (batteryLog) printBattery();
      if (statistics::on) statistics::print();
      statistics::restart();
    }
  }
}
