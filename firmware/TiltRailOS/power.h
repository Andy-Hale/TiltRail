#pragma once

// ============================================================================
// BATTERY  (v7.4.1; v7.5.0: 220k/220k on IO4, 70 mOhm, low-battery derate + shutdown)
// ============================================================================
// A 220k/220k divider on an ADC1 pin replaces the MAX17048 fuel gauge: $4 and a
// TDFN-8 nobody can hand-solder, gone. The thing a gauge IC buys you is IR
// compensation -- this cell sags ~70 mOhm x I under load, and in the plateau region
// a Li-ion curve is only ~7 mV per 1% SOC, so 4.8 A of LEDs would read ~30% low.
//
// We don't need the IC for that, because unlike a phone THIS firmware knows
// exactly what the strip is about to draw: sum the pixel buffer. So we measure
// the sagged voltage, add back I_est x R_pack, and filter. Poor-man's ModelGauge.
//
// Calibrate both constants from the bench: cfg.vbatCal against a meter,
// cfg.rPack from the sag between a dark strip and a white one.
namespace battery {
  float v = 0, vFilt = 0, iLed = 0, iBat = 0, vPin = 0, vRaw = 0;
  int   pct = -1;
  uint32_t lastT = 0, emptyT0 = 0;
  bool valid = false;                     // a cell is connected (reads above 2.5 V)

  // The strip class applies brightness at setPixelColor time, as Adafruit_NeoPixel does,
  // so the buffer already holds scaled values. Each byte at 255 is one 20 mA channel,
  // and both strips show the same picture.
  float stripAmps() {
    const uint8_t* px = strip.getPixels(); const uint8_t* rp = strip.rearPixels();   // v9.0.0: the rear strip can differ
    uint32_t sum = 0;
    for (uint16_t i = 0; i < (uint16_t)NUM_LEDS * 3; i++) sum += (uint32_t)px[i] + rp[i];
    return sum * (0.020f / 255.0f);
  }

  int socFromV(float vv) {                      // open-circuit Li-ion curve
    static const float V[] = {3.00f, 3.30f, 3.40f, 3.50f, 3.60f, 3.70f,
                              3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int   P[] = {0, 5, 10, 20, 35, 50, 64, 77, 85, 92, 100};
    if (vv <= V[0]) return 0;
    for (uint8_t i = 1; i < 11; i++)
      if (vv < V[i]) return P[i-1] + (int)((vv - V[i-1]) / (V[i] - V[i-1]) * (P[i] - P[i-1]));
    return 100;
  }

  void tick(uint32_t now) {
    if (now - lastT < 500) return;
    lastT = now;
    vPin = batteryPinMv / 1000.0f;                            // v7.5.1: read by the sampler task
    vRaw = vPin * settings.batteryDivider;                             // undo the divider
    // 5 V-side amps: the lit pixels, plus every pixel's ~0.9 mA idle draw while the bus is on
    iLed = bus5V ? stripAmps() + NUM_LEDS * NUM_STRIPS * 0.0009f : 0.0f;       // (a dark rear strip still idles)
    // the boost turns each 5 V amp into more cell amps: I_bat = 5 V x I / (V_cell x 92%)
    iBat = iLed * 5.0f / ((vRaw > 2.8f ? vRaw : 2.8f) * 0.92f);
    v = vRaw + iBat * (settings.packMilliohms / 1000.0f);               // add the IR drop back
    valid = vRaw > 2.5f;
    if (!valid) { vFilt = 0; pct = -1; emptyT0 = 0; return; }
    if (vFilt < 1.0f) vFilt = v; else vFilt += 0.10f * (v - vFilt);
    pct = socFromV(vFilt);

    // v7.5.0 low battery: under 3.30 V cap the brightness, so a sagging cell keeps the
    // boost's input in range (back at 3.40 V). Under 3.00 V for 10 s, loop() shuts down.
    bool lb = batteryLow ? (vFilt < 3.40f) : (vFilt < 3.30f);
    if (lb != batteryLow) { batteryLow = lb; applyBrightness(); }
    if (vFilt < 3.00f) { if (!emptyT0) emptyT0 = now; } else emptyT0 = 0;
  }
}

// ---- v8.0.0: the charger's two status lines, and a level that makes sense while charging ----
bool usbConnected()  { return digitalRead(PIN_USB_POWER) == LOW; }
bool charging() { return digitalRead(PIN_CHARGING) == LOW; }
namespace battery {
  // While charging, the charge current lifts the cell's terminal voltage (about 0.9 A x the
  // pack resistance in the constant-current stage, less and less in the 4.2 V stage), so the
  // plain reading runs high. Take that lift back off, and never show 100 % until the
  // charger itself says it has finished.
  const float CHARGE_A = 0.9f;
  int pctShown() {
    if (pct < 0) return -1;
    if (!usbConnected() || !charging()) return pct;
    float lift = CHARGE_A * (settings.packMilliohms / 1000.0f);
    if (vFilt > 4.15f) lift *= (4.20f - vFilt) / 0.05f;
    if (lift < 0) lift = 0;
    int p = socFromV(vFilt - lift);
    return p > 99 ? 99 : p;
  }
}

// ============================================================================
// POWER - the 5 V bus (v7.5.0)
// ============================================================================
namespace power {
  void busOnNow() {
    if (bus5V) return;
    strip.clear();
    digitalWrite(PIN_5V_ON, HIGH);
    // A WS2812B can power up lit (seen on pixel 20). Send dark frames back to back - one
    // every ~1.6 ms - while the bus charges its ~3,000 uF (~15 ms), so such a pixel is
    // cleared within a couple of ms of it powering up. The 74AHCT125 runs from the same bus,
    // so its output never exceeds the strips' own supply, and its inputs tolerate the ESP32's
    // 3.3 V while its own supply is still rising.
    uint32_t t0 = millis();
    while (millis() - t0 < 100) strip.show();
    bus5V = true;
    applyVolume();
  }
  void busOff() {
    if (!bus5V) { digitalWrite(PIN_5V_ON, LOW); return; }     // v8.0.0: already off (the charge screen)
    strip.clear(); strip.show();          // dark first; the data lines then idle LOW
    ampEnable(false);
#if !HAS_SPEAKER
    buzzOff();                            // v7.5.3: IO7 LOW before the buzzer's supply goes
#endif
    digitalWrite(PIN_5V_ON, LOW);
    bus5V = false;
  }
}
