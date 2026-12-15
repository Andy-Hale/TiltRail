#pragma once

namespace autoSleep {
  const uint32_t IDLE_MS = 5UL * 60UL * 1000UL;     // 5 minutes without the ball moving
  const uint32_t BUMP_MS = 30000;                   // woken by a movement and still no ball: perhaps it's in a bag
  uint32_t idleLimit = IDLE_MS;
  RTC_DATA_ATTR bool bumpWake = false;              // (kept through sleep) a movement woke it, and no ball was placed since
  uint32_t lastAct = 0; float lastP = -99.0f; bool lastPresent = false;

  // setup() calls this after a movement woke the device. True when it should say hello:
  // only the first time, or it would chime at every bump of a car ride.
  bool wokenByMotion() {
    bool hello = !bumpWake;
    bumpWake = true; idleLimit = BUMP_MS;
    return hello;
  }

  void touch(uint32_t now) { lastAct = now; }

  // motionWake: the IMU wakes it. Otherwise (battery empty) only USB power returning does.
  void sleepNow(const char* why, bool motionWake) {
    if (motionWake && !motionSensor::addr) {        // nothing could wake it but the reset button
      note::show("CAN'T SLEEP", "no IMU found to wake it", 1500, SCR_MENU);
      Serial.println("Sleep refused: no IMU answered at boot (check the I2C scan)");
      return;
    }
    guardPause(true);                      // v7.5.2: the next wake is a fresh boot
    oled.setContrast(OLED_CONTRAST);
    showMessage("SLEEPING", why);
    if (motionWake) cue(CUE_SLEEP);        // v9.0.0 (speaker builds)
    delay(1200);
    power::busOff();                       // LEDs dark, amp off, then the 5 V bus off
    digitalWrite(PIN_SENSOR_OFF, HIGH);          // rail sensor off (R37 keeps it off in sleep)
    oled.setPowerSave(1);
    WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
    if (motionWake) {
      motionSensor::armWake();
      esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_MOTION, 1);
    } else motionSensor::powerDown();
    // USB power wakes it. With USB plugged in already that would wake it at once, so a normal
    // sleep leaves it out. An empty battery never does: USB is then the only way back.
    if (!motionWake || !usbConnected())
      esp_sleep_enable_ext1_wakeup(1ULL << PIN_USB_POWER, ESP_EXT1_WAKEUP_ANY_LOW);
    Serial.println(motionWake ? "Deep sleep - move the device to wake it" : "Deep sleep - plug in USB to wake it");
    Serial.flush(); delay(50);
    esp_deep_sleep_start();
  }

  void service(uint32_t now) {
    bool moved = present && (lastP < -50.0f || fabsf(ballPos - lastP) > 1.0f);
    if (moved || present != lastPresent || lastAct == 0) { lastAct = now; if (present) lastP = ballPos; }
    lastPresent = present;
    if (present) { idleLimit = IDLE_MS; bumpWake = false; }
    if (sleepRequest) { sleepRequest = false; sleepNow("tilt or lift to wake", true); }
    // v8.0.0 (tally #1): idle on USB power shows the charge screen instead of sleeping
    if (scr != SCR_WIFI && scr != SCR_UPDATE && scr != SCR_CHARGE && now - lastAct >= idleLimit) {
      if (usbConnected()) goScreen(SCR_CHARGE);
      else if (motionSensor::addr) sleepNow("idle - tilt to wake", true);
    }
    // battery empty: under 3.00 V for 10 s and not on USB - protect the cell
    if (battery::emptyT0 && now - battery::emptyT0 >= 10000 && digitalRead(PIN_USB_POWER) == HIGH)
      sleepNow("battery empty - charge me", false);
  }
}
