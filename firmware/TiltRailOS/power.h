// Power: the battery, the charger, and the 5 V supply of the LED strips and the sound.
#pragma once
#include "leds.h"
#include "sound.h"

bool usbConnected() { return digitalRead(PIN_USB_POWER) == LOW; }
bool charging()     { return digitalRead(PIN_CHARGING) == LOW; }

volatile uint16_t batteryPinMv = 0;           // measured by the sampler task in ball_sensing.h

// The battery's level comes from its voltage. Under load that voltage dips, and a dip of 7 mV
// already looks like 1 %. But nearly all the current goes into the LEDs, and the program knows
// what it sent to them: so the dip is calculated and added back. No fuel gauge chip needed.
namespace battery {
  const float LOW_VOLTS = 3.30f, OK_VOLTS = 3.40f;   // below LOW the strips are dimmed, until OK
  const float EMPTY_VOLTS = 3.00f;                   // the device switches itself off (auto_sleep.h)

  bool found = false;
  float volts = 0;                            // without load, smoothed
  int percent = -1;                           // -1: no battery
  uint32_t emptySince = 0;                    // 0: it isn't empty
  float pinVolts = 0, loadedVolts = 0;        // at the ESP32's pin; at the battery, as measured
  float ledAmps = 0, cellAmps = 0;            // from the 5 V supply; from the battery

  // A lithium-ion battery at rest.
  const struct { float volts; int percent; } CURVE[] = {
    {3.00f, 0},  {3.30f, 5},  {3.40f, 10}, {3.50f, 20}, {3.60f, 35}, {3.70f, 50},
    {3.80f, 64}, {3.90f, 77}, {4.00f, 85}, {4.10f, 92}, {4.20f, 100}
  };
  int percentAt(float v) {
    if (v <= CURVE[0].volts) return 0;
    for (int i = 1; i < 11; i++) {
      auto &a = CURVE[i - 1], &b = CURVE[i];
      if (v < b.volts) return a.percent + (int)((v - a.volts) / (b.volts - a.volts) * (b.percent - a.percent));
    }
    return 100;
  }

  // Each of a pixel's three colors takes 20 mA at full level.
  float stripAmps() {
    uint32_t levels = 0;
    for (int i = 0; i < NUM_LEDS * 3; i++) levels += strip.frontPixels()[i] + strip.rearPixels()[i];
    return levels * (0.020f / 255.0f);
  }

  void update(uint32_t now) {
    static uint32_t lastUpdate = 0;
    if (now - lastUpdate < 500) return;
    lastUpdate = now;

    pinVolts = batteryPinMv / 1000.0f;
    loadedVolts = pinVolts * settings.batteryDivider;
    found = loadedVolts > 2.5f;
    ledAmps = bus5V ? stripAmps() + 2 * NUM_LEDS * 0.0009f : 0;        // a dark pixel still takes 0.9 mA
    cellAmps = ledAmps * 5.0f / (max(loadedVolts, 2.8f) * 0.92f);      // the 5 V supply is 92 % efficient
    if (!found) {
      volts = 0;
      percent = -1;
      emptySince = 0;
      return;
    }
    float restVolts = loadedVolts + cellAmps * (settings.packMilliohms / 1000.0f);
    if (volts < 1.0f) volts = restVolts;
    else volts += 0.10f * (restVolts - volts);
    percent = percentAt(volts);

    bool low = volts < (batteryLow ? OK_VOLTS : LOW_VOLTS);
    if (low != batteryLow) {
      batteryLow = low;
      applyBrightness();
    }
    if (volts >= EMPTY_VOLTS) emptySince = 0;
    else if (!emptySince) emptySince = now;
  }

  // For the screen. Charging lifts the voltage, so the lift is taken off again, and 100 % waits
  // until the charger says it has finished.
  int shownPercent() {
    const float CHARGE_AMPS = 0.9f;
    if (percent < 0 || !usbConnected() || !charging()) return percent;
    float lift = CHARGE_AMPS * (settings.packMilliohms / 1000.0f);
    if (volts > 4.15f) lift *= (4.20f - volts) / 0.05f;                // the current tapers off at the end
    return min(percentAt(volts - max(lift, 0.0f)), 99);
  }
}

bool bus5V = false;

void switchOn5V() {
  if (bus5V) return;
  strip.clear();
  digitalWrite(PIN_5V_ON, HIGH);
  // An LED can come up lit. Dark frames, one after another while the supply rises, put it out at once.
  uint32_t start = millis();
  while (millis() - start < 100) strip.show();
  bus5V = true;
  applyVolume();
}

void switchOff5V() {
  if (bus5V) {
    strip.clear();
    strip.show();
    switchAmp(false);
    silence();                                // the buzzer's pin has to be LOW before its supply goes
  }
  digitalWrite(PIN_5V_ON, LOW);
  bus5V = false;
}

// A sound when the USB cable is plugged in. loop() calls this.
void watchUsb() {
  static bool before = true;                  // (no sound if it is there from the start)
  bool connected = usbConnected();
  if (connected && !before) cue(CUE_PLUG);
  before = connected;
}
