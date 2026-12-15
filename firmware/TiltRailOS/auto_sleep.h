// Sleep. When the ball hasn't moved for 5 minutes the device goes to sleep, and picking it up wakes
// it. (On USB power it opens the charge screen instead.) An empty battery puts it to sleep too.
// Then only USB power wakes it.
#pragma once
#include <WiFi.h>
#include "esp_sleep.h"
#include "motion_sensor.h"
#include "power.h"
#include "screens.h"

// Switches everything off. Waking up is a fresh start, with setup().
[[noreturn]] void deepSleep(bool motionWakes) {
  switchOff5V();
  digitalWrite(PIN_SENSOR_OFF, HIGH);
  oled.setPowerSave(1);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  if (motionWakes) {
    motionSensor::signalMotion();
    esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_MOTION, 1);
  } else {
    motionSensor::powerDown();
  }
  // USB that is plugged in already would end the sleep at once.
  if (!motionWakes || !usbConnected()) {
    esp_sleep_enable_ext1_wakeup(1ULL << PIN_USB_POWER, ESP_EXT1_WAKEUP_ANY_LOW);
  }
  Serial.println(motionWakes ? "Deep sleep - move the device to wake it" : "Deep sleep - plug in USB to wake it");
  Serial.flush();
  delay(50);
  esp_deep_sleep_start();
}

namespace autoSleep {
  const uint32_t IDLE_MS = 5 * 60 * 1000;
  const uint32_t BUMP_MS = 30 * 1000;         // woken by a movement, and still no ball: it may be in a bag
  uint32_t limit = IDLE_MS;
  uint32_t lastActivity = 0;                  // when the ball was last moved, placed or lifted
  RTC_DATA_ATTR bool bumped = false;          // (kept in sleep) a movement woke it, and no ball came since

  // setup() calls this after a movement woke the device. True when it should say hello: only the
  // first time, or it would chime at every bump of a car ride.
  bool wokenByMotion() {
    bool hello = !bumped;
    bumped = true;
    limit = BUMP_MS;
    return hello;
  }

  void sleepNow(const char* why, bool motionWakes) {
    if (motionWakes && !motionSensor::address) {
      showMessage("CAN'T SLEEP", "no IMU found to wake it", 1500, MAIN_MENU);
      Serial.println("Sleep refused: no IMU answered at boot (check the I2C scan)");
      return;
    }
    startLongJob();
    oled.setContrast(NORMAL_CONTRAST);
    showMessage("SLEEPING", why);
    if (motionWakes) cue(CUE_SLEEP);
    delay(1200);
    deepSleep(motionWakes);
  }

  void update(uint32_t now) {
    static float lastPos = 0;
    static bool wasPresent = false;
    bool moved = present && fabsf(ballPos - lastPos) > 1.0f;
    if (moved || present != wasPresent || !lastActivity) {
      lastActivity = now;
      if (present) lastPos = ballPos;
    }
    wasPresent = present;
    if (present) {
      limit = IDLE_MS;
      bumped = false;
    }

    if (now - lastActivity >= limit && !screen->staysAwake) {
      if (usbConnected()) goScreen(CHARGE_SCREEN);
      else if (motionSensor::address) sleepNow("idle - tilt to wake", true);
    }
    if (battery::emptySince && now - battery::emptySince >= 10000 && !usbConnected()) {
      sleepNow("battery empty - charge me", false);
    }
  }
}
