// Ship Mode (Settings > Device): gets the device ready for a parcel.
//
// Couriers want the battery at about 25 %, and a device that can't switch itself on. So Ship Mode uses
// up the extra charge with a light show, erases everything personal, and then sleeps until USB power
// comes. A bump, the ball or a reset doesn't wake it. Whoever opens the parcel plugs in USB, puts the
// ball on the rails, and has a device like new.
//
// The drain takes about 4 hours from a full battery. Plugging in USB or holding the ball on the rails
// cancels it, and then nothing is erased.
//
//   SHIP_MODE    the menu item: what is going to happen, and "are you sure?"
//   SHIP_DRAIN   the drain, the erasing and the good-bye
//   WELCOME      out of the parcel: USB power, then the ball
#pragma once
#include <WiFi.h>
#include <nvs_flash.h>
#include "auto_sleep.h"
#include "confirm.h"
#include "ship_lights.h"
#include "tool_calibrate.h"

extern const Screen SHIP_DRAIN, WELCOME;

namespace shipMode {
  const int TARGET = 25;                      // percent on the display
  const int NEEDED = 15;                      // with less, the battery could run flat on the way
  const int MAX_RESTARTS = 3;

  // ---- the saved state. A reset or a power cut doesn't end Ship Mode ----
  enum State : uint8_t { OFF, DRAINING, ASLEEP, NOT_FINISHED };
  State state = OFF;
  int restarts;                               // since the drain began

  void load() {
    prefs.begin("ship", true);
    state = (State)prefs.getUChar("state", OFF);
    restarts = prefs.getUChar("restarts", 0);
    prefs.end();
  }
  void save(State newState) {
    JobNote note(JOB_SAVING);
    state = newState;
    prefs.begin("ship", false);
    prefs.putUChar("state", state);
    prefs.putUChar("restarts", restarts);
    prefs.end();
  }

  // setup() calls this before anything lights up. Without USB power the device goes straight back to sleep.
  void stayAsleep() {
    load();
    if (state == OFF || usbConnected()) return;
    if (state == DRAINING) {                  // it goes on after a restart, but not for ever
      restarts++;
      save(restarts <= MAX_RESTARTS ? DRAINING : NOT_FINISHED);
      if (state == DRAINING) return;
    }
    Wire.begin(PIN_SDA, PIN_SCL);
    oled.initDisplay();                       // leaves the display dark
    motionSensor::begin();                    // finds the chip, so that deepSleep() can switch it off
    deepSleep(false);
  }

  void backToNormal(const char* title, const char* text) {
    save(OFF);
    showMessage(title, text, 4000, MAIN_MENU);
    ballMayBeOffUntil = FOREVER;
    cue(CUE_CANCEL);
  }

  // setup() calls this last, when the device has started in the middle of Ship Mode.
  void resume() {
    if (state == ASLEEP) goScreen(WELCOME);
    else if (state == NOT_FINISHED) backToNormal("DRAIN NOT FINISHED", "nothing was erased. try Ship Mode again");
    else if (usbConnected()) backToNormal("SHIP MODE CANCELED", "nothing was erased");
    else goScreen(SHIP_DRAIN);
  }

  // Erases everything that is saved, and writes back what belongs to the device and not to a person:
  // the calibration of the rails and the battery. (Deleting the values one by one isn't enough. They
  // could still be read from the chip, and one of them is the WiFi password.)
  void erasePersonalData() {
    JobNote note(JOB_SAVING);
    WiFi.mode(WIFI_OFF);                      // (it has a copy of the password in the same memory)
    nvs_flash_erase();
    nvs_flash_init();
    save(ASLEEP);                             // first, in case the power is cut now
    resetSettings();
    rails::saveAll();
  }

  // "2 h 10" or "55 min", rounded up to 5 minutes. A percent takes about 3 minutes, and the rest 10.
  String timeNeeded(int percent) {
    int minutes = percent > TARGET ? ((percent - TARGET) * 3 + 14) / 5 * 5 : 1;
    char text[16];
    if (minutes >= 60) snprintf(text, sizeof text, "%d h %02d", minutes / 60, minutes % 60);
    else snprintf(text, sizeof text, "%d min", minutes);
    return text;
  }
}

// ---- the menu item ----
namespace shipPlan {
  using namespace shipMode;

  const uint32_t READ_MS = 9000;
  uint32_t opened, lastText;

  void enter() {
    opened = millis();
    lastText = 0;
  }

  void drawPlan() {
    char text[32];
    oled.clearBuffer();
    drawTitle("SHIP MODE", 13);
    snprintf(text, sizeof text, "battery %d%% to %d%%", battery::percent, TARGET);
    if (battery::percent <= TARGET) snprintf(text, sizeof text, "battery %d%%: good", battery::percent);
    drawCentered(text, 27, FONT_TEXT);
    snprintf(text, sizeof text, "takes about %s", timeNeeded(battery::percent).c_str());
    drawCentered(text, 38);
    drawCentered("then it erases scores,", 51, FONT_SMALL);
    drawCentered("names, WiFi and settings", 61);
    oled.sendBuffer();
  }

  void tick(uint32_t now) {
    bool usb = usbConnected();
    if (usb) opened = now;
    if (!usb && battery::percent < NEEDED) {
      char text[40];
      snprintf(text, sizeof text, "the battery is at %d%%. it needs %d%%", max(battery::percent, 0), NEEDED);
      showMessage("CHARGE FIRST", text, 4000, DEVICE_MENU);
      cue(CUE_ERROR);
      return;
    }
    if (now - opened >= READ_MS) {
      askToConfirm("SHIP MODE?", "erases your data", true, [] { goScreen(SHIP_DRAIN); }, DEVICE_MENU);
      return;
    }
    if (!every(500, lastText, now)) return;
    if (usb) showMessage("UNPLUG USB FIRST", "lift the ball to exit");
    else drawPlan();
  }
}
const Screen SHIP_MODE = {"Ship Mode", shipPlan::enter, shipPlan::tick};

// ---- the drain ----
namespace shipDrain {
  using namespace shipMode;

  const uint32_t REST_MS = 10 * 60 * 1000;    // after so long without load, the voltage tells the true level
  const uint32_t LONGEST_MS = 6 * 60 * 60 * 1000;
  const uint32_t CANCEL_MS = 3000;
  const uint32_t ENDING_MS = 6000, GOODBYE_MS = 10000;

  enum Phase : uint8_t { TAKE_BALL_OFF, DRAIN, REST, ENDING, GOODBYE };
  Phase phase;
  uint32_t phaseStart, drainStart, lastFrame, lastText;
  uint32_t ballSince, ballGoneSince;          // 0: the ball is off, or on
  int startPercent;                           // the highest level so far: it doesn't survive a restart
  bool soundPlayed;
  // While the lights are on, the battery's voltage without load is only calculated. The first rest
  // shows how far off that was.
  float calculatedVolts, correction;

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
    lastFrame = lastText = 0;
  }
  int level() { return battery::percentAt(battery::volts + (phase == DRAIN ? correction : 0)); }
  float progress() { return constrain((float)(startPercent - level()) / max(startPercent - TARGET, 1), 0.0f, 1.0f); }

  void startDrain(uint32_t now) {
    save(DRAINING);
    drainStart = now;
    startPercent = 0;
    correction = 0;
    shipLights::start(now);
    setPhase(DRAIN, now);
  }

  void enter() {
    uint32_t now = millis();
    ballMayBeOffUntil = FOREVER;
    strip.setRearMode(LedStrips::REAR_OWN);
    ballSince = ballGoneSince = 0;
    if (state == DRAINING) startDrain(now);   // it goes on after a restart
    else setPhase(TAKE_BALL_OFF, now);
  }
  void leave() {
    switchOn5V();
    applyBrightness();
  }

  // ---- what the display shows ----
  void drawPage(const char* text) {           // up to six lines
    char lines[6][LINE_SIZE];
    oled.clearBuffer();
    oled.setFont(FONT_TEXT);
    int count = wrapText(text, lines, 6, 126), step = min(64 / count, 12);
    for (int i = 0; i < count; i++) drawCentered(lines[i], 32 - count * step / 2 + 8 + i * step);
    oled.sendBuffer();
  }

  void drawStatus() {
    char text[32];
    int percent = max(level(), TARGET);
    oled.clearBuffer();
    drawCentered("SHIP MODE: DRAINING", 9, FONT_TEXT);
    oled.setFont(FONT_NUMBER);
    snprintf(text, sizeof text, "%d%%", percent);
    oled.drawStr(52 - oled.getStrWidth(text), 31, text);
    oled.drawHLine(58, 24, 12);
    oled.drawTriangle(69, 20, 69, 29, 74, 24);
    snprintf(text, sizeof text, "%d%%", TARGET);
    oled.drawStr(80, 31, text);
    drawProgressBar(38, progress());
    snprintf(text, sizeof text, "about %s left", timeNeeded(percent).c_str());
    drawCentered(text, 59, FONT_TEXT);
    oled.sendBuffer();
  }

  void drawCancel(uint32_t heldMs) {
    oled.clearBuffer();
    drawTitle("CANCEL?", 22);
    drawCentered("keep the ball on", 40, FONT_TEXT);
    drawProgressBar(50, (float)heldMs / CANCEL_MS);
    oled.sendBuffer();
  }

  // ---- the steps ----
  void tickTakeBallOff(uint32_t now) {
    if (present) ballGoneSince = 0;
    else if (!ballGoneSince) ballGoneSince = now;
    if (ballGoneSince && now - ballGoneSince >= 1500) {
      cue(CUE_SUCCESS);
      restarts = 0;
      if (battery::percent > TARGET) startDrain(now);
      else setPhase(ENDING, now);
      return;
    }
    if (now - phaseStart >= 60000) {
      backToNormal("SHIP MODE CANCELED", "nothing was erased");
      return;
    }
    if (every(500, lastText, now)) showMessage("TAKE THE BALL OFF", "then set it down");
  }

  void tickDrain(uint32_t now) {
    startPercent = max(startPercent, level());
    if (level() <= TARGET) {
      calculatedVolts = battery::volts;
      switchOff5V();
      setPhase(REST, now);
      return;
    }
    if (now - drainStart >= LONGEST_MS) {     // something is wrong. The display says so at the next USB power
      save(NOT_FINISHED);
      deepSleep(false);
    }
    if (every(33, lastFrame, now)) shipLights::draw(now, progress());
    if (!every(500, lastText, now)) return;
    switch ((now - drainStart) / 8000 % 3) {  // three pages take turns. That also spares the display's dots
      case 0: drawStatus(); break;
      case 1: drawPage("Air shipping asks for a battery at 25%. The lights use up the extra charge."); break;
      case 2: drawPage("Then it erases your data and sleeps. Only USB wakes it. To cancel: plug in USB, "
                       "or hold the ball on the rails."); break;
    }
  }

  void tickRest(uint32_t now) {
    uint32_t rested = now - phaseStart;
    if (rested >= REST_MS) {
      correction = battery::volts - calculatedVolts;
      switchOn5V();
      setPhase(battery::percent > TARGET ? DRAIN : ENDING, now);
      return;
    }
    if (!every(500, lastText, now)) return;
    char text[40];
    int seconds = (REST_MS - rested) / 1000;
    snprintf(text, sizeof text, "for a true reading. %d:%02d", seconds / 60, seconds % 60);
    showMessage("RESTING", text);
  }

  void tickEnding(uint32_t now) {
    float share = (float)(now - phaseStart) / ENDING_MS;
    if (every(25, lastFrame, now)) shipLights::drawEnding(min(share, 1.0f));
    if (every(500, lastText, now)) showMessage("READY TO SHIP", "");
    if (share < 1) return;
    erasePersonalData();
    showMessage("SHIP MODE", "Only USB wakes it.");
    soundPlayed = false;
    setPhase(GOODBYE, millis());
  }

  void tickGoodbye(uint32_t now) {
    if (!soundPlayed && now - phaseStart >= GOODBYE_MS - 1500) {
      cue(CUE_SLEEP);
      soundPlayed = true;
    }
    if (now - phaseStart < GOODBYE_MS) return;
    if (usbConnected()) ESP.restart();        // somebody has just plugged it in
    deepSleep(false);
  }

  void tick(uint32_t now) {
    if (!present || phase == TAKE_BALL_OFF) ballSince = 0;
    else if (!ballSince) ballSince = now;
    uint32_t heldMs = ballSince ? now - ballSince : 0;
    if (phase != GOODBYE) {                   // until then it can be canceled
      if (heldMs >= CANCEL_MS || usbConnected()) {
        backToNormal("SHIP MODE CANCELED", "nothing was erased");
        return;
      }
      if (heldMs >= 300) {
        if (every(100, lastText, now)) drawCancel(heldMs);
        return;
      }
    }
    switch (phase) {
      case TAKE_BALL_OFF: tickTakeBallOff(now); break;
      case DRAIN: tickDrain(now); break;
      case REST: tickRest(now); break;
      case ENDING: tickEnding(now); break;
      case GOODBYE: tickGoodbye(now); break;
    }
  }
}
const Screen SHIP_DRAIN = {"Ship Mode drain", shipDrain::enter, shipDrain::tick, shipDrain::leave, true};

// ---- out of the parcel: USB power, then the ball ----
namespace welcome {
  const uint32_t RAINBOW_MS = 2500;
  const uint32_t BRIGHT_MS = 3 * 60 * 1000;   // then the display dims: it may lie here charging for hours
  uint32_t opened, ballSince, lastFrame, lastText;
  uint32_t rainbowStart;                      // 0: not yet

  void enter() {
    ballMayBeOffUntil = FOREVER;
    opened = millis();
    ballSince = rainbowStart = lastFrame = lastText = 0;
    cue(CUE_WAKE);
  }
  void leave() { oled.setContrast(NORMAL_CONTRAST); }

  void drawText(const char* request) {
    char text[32];
    oled.clearBuffer();
    drawCentered("WELCOME", 22, FONT_BIG);
    snprintf(text, sizeof text, charging() ? "battery %d%%, charging" : "battery %d%%", battery::shownPercent());
    drawCentered(text, 40, FONT_TEXT);
    drawCentered(request, 59, FONT_SMALL);
    oled.sendBuffer();
  }

  void drawRainbow(uint32_t ms) {             // it spreads out from the ball
    strip.clear();
    for (int i = 0; i < NUM_LEDS; i++) {
      if (fabsf(i - ballPos) <= ms / 15.0f) strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(rainbowHue(i) - ms * 25)));
    }
    strip.show();
  }

  void tick(uint32_t now) {
    if (rainbowStart) {
      if (every(20, lastFrame, now)) drawRainbow(now - rainbowStart);
      if (now - rainbowStart < RAINBOW_MS) return;
      if (rails::state == rails::NEED_CALIBRATION) openCalibrate(true, MAIN_MENU);
      else goScreen(MAIN_MENU);
      return;
    }
    if (!usbConnected()) deepSleep(false);    // an inspection on the way, perhaps. Ship Mode goes on

    if (!present) ballSince = 0;
    else if (!ballSince) ballSince = now;
    else if (now - ballSince >= 1000) {
      shipMode::save(shipMode::OFF);
      rainbowStart = now;
      drawText("have fun!");
      cue(CUE_SUCCESS);
      return;
    }
    bool bright = now - opened < BRIGHT_MS;
    if (every(500, lastText, now)) {
      oled.setContrast(bright ? NORMAL_CONTRAST : 40);
      drawText("put the ball on the rails");
    }
    if (every(30, lastFrame, now)) {
      strip.clear();
      float breath = 0.5f + 0.5f * sinf(now * 0.002f);
      if (bright) glowAt(CENTER_LED, dimColor(0x90C0FF, 0.3f + 0.5f * breath), 2.5f);
      strip.show();
    }
  }
}
const Screen WELCOME = {"Welcome", welcome::enter, welcome::tick, welcome::leave, true};
