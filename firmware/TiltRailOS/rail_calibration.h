// Which rails are fitted, and their calibration.
//
// The rails of a TiltRail can be swapped, and every printed pair has its own resistance, so each
// pair needs its own calibration. The program recognizes a pair by the voltage at the top of its
// powered rail, which depends on that resistance: 2.60 V at 4.96 k, 2.73 V at 6.61 k.
//
// Four pairs are remembered, each with the calibration before the present one, for Undo
// Calibrate. An unknown pair has to be calibrated before anything else. Until then an estimate
// is used, so the light follows the ball roughly from the start.
#pragma once
#include "ball_sensing.h"

namespace rails {
  const int SLOTS = 4;
  const uint16_t SAME_PAIR_MV = 45;           // about 9 % of the resistance
  const uint16_t NO_RAILS_MV = 2950;          // a higher top voltage: no rails are fitted
  const float MIN_SPAN = 400.0f;              // two end readings closer than this are no calibration

  struct Slot {
    uint16_t topMv;                           // the pair's top voltage, 0 = the slot is free
    float left, right;                        // the calibration
    float oldLeft, oldRight;                  // the one before it
    uint16_t lowMv;                           // the wiper at the far end
    uint32_t lastUsed;                        // which start of the device; the oldest slot is reused first
  } slot[SLOTS];
  int active = -1;                            // the fitted pair's slot, -1 = none
  int lastActive = -1;                        // the same, as it is saved
  uint32_t starts = 0;

  enum State : uint8_t { UNKNOWN, READY, NEED_CALIBRATION, NO_RAILS, NO_POWER, ESTIMATED };
  State state = UNKNOWN;
  bool firstEver = false;                     // nothing was ever calibrated
  uint16_t topNow = 0;

  // ---- saving ----
  // Every value is saved under a short name and the number of its slot: fp0, a0, b0...
  struct Key {
    char text[8];
    Key(const char* name, int i) { snprintf(text, sizeof text, "%s%d", name, i); }
    operator const char*() const { return text; }
  };

  void load() {
    prefs.begin("rails", false);
    starts = prefs.getUInt("boots", 0) + 1;
    prefs.putUInt("boots", starts);
    lastActive = prefs.getChar("act", -1);
    for (int i = 0; i < SLOTS; i++) {
      Slot& s = slot[i];
      s.topMv = prefs.getUShort(Key("fp", i), 0);
      s.left = prefs.getFloat(Key("a", i), 0);
      s.right = prefs.getFloat(Key("b", i), 0);
      s.oldLeft = prefs.getFloat(Key("pa", i), 0);
      s.oldRight = prefs.getFloat(Key("pb", i), 0);
      s.lowMv = prefs.getUShort(Key("mv", i), 0);
      s.lastUsed = prefs.getUInt(Key("st", i), 0);
      if (fabsf(s.left - s.right) < MIN_SPAN) s.topMv = 0;
    }
    prefs.end();
    if (lastActive >= SLOTS || (lastActive >= 0 && !slot[lastActive].topMv)) lastActive = -1;
  }

  void saveSlot(int i) {
    JobNote note(JOB_SAVING);
    const Slot& s = slot[i];
    prefs.begin("rails", false);
    prefs.putUShort(Key("fp", i), s.topMv);
    prefs.putFloat(Key("a", i), s.left);
    prefs.putFloat(Key("b", i), s.right);
    prefs.putFloat(Key("pa", i), s.oldLeft);
    prefs.putFloat(Key("pb", i), s.oldRight);
    prefs.putUShort(Key("mv", i), s.lowMv);
    prefs.putUInt(Key("st", i), s.lastUsed);
    prefs.putChar("act", (int8_t)active);
    prefs.end();
    lastActive = active;
  }
  void saveActive() {
    if (active == lastActive) return;
    lastActive = active;
    prefs.begin("rails", false);
    prefs.putChar("act", (int8_t)active);
    prefs.end();
  }
  void saveAll() {
    for (int i = 0; i < SLOTS; i++) if (slot[i].topMv) saveSlot(i);
    prefs.begin("rails", false);
    prefs.putUInt("boots", starts);
    prefs.end();
  }
  void eraseAll() {
    prefs.begin("rails", false);
    prefs.clear();
    prefs.putUInt("boots", starts);
    prefs.end();
    memset(slot, 0, sizeof slot);
    active = lastActive = -1;
  }

  int savedPairs() {
    int n = 0;
    for (const Slot& s : slot) if (s.topMv) n++;
    return n;
  }

  // ---- recognizing a pair ----
  // The slot whose top voltage is closest, at most `tolerance` away. -1 = none.
  int findSlot(uint16_t top, int tolerance) {
    int best = -1, bestOff = tolerance + 1;
    for (int i = 0; i < SLOTS; i++) {
      int off = abs((int)slot[i].topMv - top);
      if (slot[i].topMv && off < bestOff) { best = i; bestOff = off; }
    }
    return best;
  }

  // With a nearly empty battery the 3.3 V supply sags, and the top voltage with it. Then it says
  // nothing about the rails.
  bool topIsTrusted() {
    if (usbConnected()) return true;
    float v = batteryPinMv / 1000.0f * settings.batteryDivider;
    return v >= 3.55f || v < 2.5f;            // (below 2.5 V: there is no battery)
  }

  // ---- what ball_sensing.h is given ----
  // The voltage that means "the ball touches" has to be well below the far end's.
  uint16_t touchLimit(uint16_t lowMv) {
    if (!lowMv || lowMv >= 210) return TOUCH_MV;
    return max((uint16_t)(lowMv * 0.67f), (uint16_t)90);
  }

  // What the end stops should read. The rail sits between two resistors, R8 to 3.3 V and R9 to
  // ground. For every setting of their jumpers R9 is about a third of R8.
  Calibration estimate(uint16_t top) {
    float t = constrain(top / 3300.0f, 0.55f, 0.88f);
    Calibration c;
    c.leftEnd = 0.965f * 4095.0f;
    c.rightEnd = (0.33f * (1.0f - t) / t + 0.012f) * 4095.0f;
    return c;
  }

  void apply() {
    if (active >= 0) {
      const Slot& s = slot[active];
      calibration = {s.left, s.right, touchLimit(s.lowMv)};
    } else {
      bool usable = topNow >= TOP_ON_MV && topNow <= NO_RAILS_MV;
      calibration = estimate(usable ? topNow : 2560);
    }
  }

  // Decides which rails are fitted, from their top voltage.
  void identify(uint16_t top) {
    topNow = top;
    firstEver = false;
    active = -1;
    if (top < TOP_ON_MV) state = NO_POWER;
    else if (top > NO_RAILS_MV) state = NO_RAILS;
    else {
      bool trusted = topIsTrusted();
      if (trusted) active = findSlot(top, SAME_PAIR_MV);
      else active = lastActive >= 0 ? lastActive : findSlot(top, 400);
      if (active < 0) {
        state = NEED_CALIBRATION;
        firstEver = savedPairs() == 0;
      } else {
        state = READY;
        Slot& s = slot[active];
        bool save = s.lastUsed != starts && starts % 8 == 0;      // not every time: that wears the flash memory
        s.lastUsed = starts;
        if (trusted) {                                            // follow slow changes: warmth, wear
          uint16_t average = (s.topMv * 3UL + top + 2) / 4;
          if (abs((int)average - (int)s.topMv) >= 4) { s.topMv = average; save = true; }
        }
        if (save) saveSlot(active);
        else saveActive();
      }
    }
    apply();
  }

  // setup() calls this: measures for 0.2 s, then decides.
  void identifyAtStart() {
    uint32_t sum = 0, n = 0, start = millis();
    while (millis() - start < 200) {
      if (updateBall()) { sum += railTopMv; n++; }
      delay(2);
    }
    identify(n ? sum / n : 0);
  }

  // The main menu calls this, to notice when the rails are taken off or put on.
  void watchForSwap(uint32_t now) {
    static uint32_t lastLook = 0, changedSince = 0;
    if (now - lastLook < 500) return;
    lastLook = now;
    topNow = railTopMv;
    bool none = railTopMv > NO_RAILS_MV, off = railTopMv < TOP_ON_MV;
    bool same = state == NO_RAILS ? none : state == NO_POWER ? off : !none && !off;
    if (same) changedSince = 0;
    else if (!changedSince) changedSince = now;
    else if (now - changedSince >= 1500) { changedSince = 0; identify(railTopMv); }
  }

  // ---- a new calibration ----
  // A free slot, or else the one used longest ago.
  int slotForNewPair() {
    int oldest = 0;
    for (int i = 0; i < SLOTS; i++) {
      if (!slot[i].topMv) return i;
      if (slot[i].lastUsed < slot[oldest].lastUsed) oldest = i;
    }
    return oldest;
  }

  void store(uint16_t top, const Calibration& c, uint16_t lowMv) {
    bool trusted = topIsTrusted();
    int i = findSlot(top, SAME_PAIR_MV);
    if (i < 0 && !trusted) i = lastActive;
    bool known = i >= 0;
    if (!known) i = slotForNewPair();
    Slot& s = slot[i];
    s.oldLeft = known ? s.left : 0;
    s.oldRight = known ? s.right : 0;
    if (!known || trusted) s.topMv = top;
    s.left = c.leftEnd;
    s.right = c.rightEnd;
    s.lowMv = lowMv;
    s.lastUsed = starts;
    active = i;
    state = READY;
    saveSlot(i);
    apply();
  }

  bool canUndo() { return active >= 0 && fabsf(slot[active].oldLeft - slot[active].oldRight) >= MIN_SPAN; }
  bool undo() {                               // (a second undo brings the newer one back)
    if (!canUndo()) return false;
    std::swap(slot[active].left, slot[active].oldLeft);
    std::swap(slot[active].right, slot[active].oldRight);
    saveSlot(active);
    apply();
    return true;
  }

  // ---- has the calibration gone off? ----
  // The ball can't go past the end stops. If it often seems to, the calibration no longer fits,
  // and the main menu asks once whether to recalibrate.
  uint8_t pastEndCount = 0;
  bool askedToRecalibrate = false;

  void watchForDrift(uint32_t now) {
    static uint32_t since = 0;
    static bool counted = false;
    if (!present || (ballPos >= -1.2f && ballPos <= LAST_LED + 1.2f)) {
      since = 0;
      counted = false;
    } else if (!since) since = now;
    else if (!counted && now - since >= 1000) {
      counted = true;
      if (pastEndCount < 250) pastEndCount++;
    }
  }

  void print() {
    Serial.printf("\nrails: state %u, active slot %d, top now %u mV, boot %lu\n",
                  state, active, topNow, (unsigned long)starts);
    for (int i = 0; i < SLOTS; i++) {
      const Slot& s = slot[i];
      if (s.topMv) Serial.printf("  slot %d: top %u mV  left %.0f  right %.0f  low end %u mV  (before: %.0f / %.0f)\n",
                                 i, s.topMv, s.left, s.right, s.lowMv, s.oldLeft, s.oldRight);
    }
    Serial.printf("  in use: left %.0f  right %.0f  presence above %u mV\n",
                  calibration.leftEnd, calibration.rightEnd, calibration.touchMv);
  }
}
