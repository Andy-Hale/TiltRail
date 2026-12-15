#pragma once

// ============================================================================
// RAILS - which rail module is fitted, and its calibration (v8.0.0)
// ============================================================================
// A G2's rail module can be swapped, and every printed rail has its own resistance, so a
// calibration belongs to one module. The firmware can tell modules apart with no ball on
// the rails: rail A sits between R8 (to 3.3 V) and R9 (to ground), so the voltage at its
// top, which the sampler already reads on IO2, depends on the rail's resistance
// (4.96 k reads about 2.60 V and 6.61 k about 2.73 V on the factory R8 / R9). That reading
// is the module's "fingerprint".
//
//   - Up to 4 modules keep a calibration each (plus the one before it, for Undo).
//   - At boot the fingerprint picks the matching module. No match -> Calibrate runs
//     before anything else. So does a first boot.
//   - The top voltage also follows the 3.3 V rail, which sags when the cell is nearly
//     flat. Below 3.55 V on battery the fingerprint isn't trusted: the module used last
//     is kept.
//   - Position itself stays ratiometric (wiper / top), so a wrong match costs little:
//     30 % more rail resistance moves the low end by under 1 LED.
//   - With nothing saved, an estimate made from the fingerprint stands in, so the ball's
//     light is roughly right even before the first calibration.
namespace rails {
  const int SLOTS = 4;
  const uint16_t FP_TOL_MV   = 45;      // a module matches within this (about 9 % of rail resistance)
  const uint16_t TOP_OPEN_MV = 2950;    // top above this: no rail fitted, or R8 / R9 far too small for it
  const float    FP_TRUST_V  = 3.55f;   // on battery, the fingerprint is believed above this
  const float    EST_HI = 0.965f;       // wiper / top with the ball at the head (R8) end stop
  const float    EST_R9_OVER_R8 = 0.33f;  // every row of the README's jumper table keeps about this ratio

  struct Slot {
    uint16_t fp;                         // top of rail A in mV when calibrated; 0 = empty
    float a, b;                          // counts with the ball resting at the left / right end stop
    float pa, pb;                        // the calibration before this one (equal = none)
    uint16_t lowMv;                      // the wiper in mV at the weaker end, for the presence threshold
    uint32_t stamp;                      // boot count when last used: the oldest slot is reused first
  };
  Slot slot[SLOTS];
  int active = -1, lastActive = -1;
  uint32_t boots = 0;
  enum : uint8_t { ST_UNKNOWN, ST_OK, ST_NEED_CAL, ST_OPEN, ST_SENSOR_OFF, ST_ESTIMATE };
  uint8_t state = ST_UNKNOWN;
  bool firstEver = false;                // NEED_CAL because nothing was ever saved (not a new module)
  uint16_t topNow = 0;                   // the latest steady reading of rail A's top, mV
  uint32_t oddT0 = 0;                    // runtime watch: since when the top has disagreed with `state`

  void key(char* k, const char* base, int i) { snprintf(k, 8, "%s%d", base, i); }

  void load() {
    char k[8];
    prefs.begin("rails", false);
    boots = prefs.getUInt("boots", 0) + 1;
    prefs.putUInt("boots", boots);
    lastActive = prefs.getChar("act", -1);
    for (int i = 0; i < SLOTS; i++) {
      key(k, "fp", i); slot[i].fp = prefs.getUShort(k, 0);
      key(k, "a", i);  slot[i].a  = prefs.getFloat(k, 0);
      key(k, "b", i);  slot[i].b  = prefs.getFloat(k, 0);
      key(k, "pa", i); slot[i].pa = prefs.getFloat(k, 0);
      key(k, "pb", i); slot[i].pb = prefs.getFloat(k, 0);
      key(k, "mv", i); slot[i].lowMv = prefs.getUShort(k, 0);
      key(k, "st", i); slot[i].stamp = prefs.getUInt(k, 0);
      if (fabsf(slot[i].a - slot[i].b) < 400.0f) slot[i].fp = 0;      // not a usable calibration
    }
    prefs.end();
    if (lastActive >= SLOTS || (lastActive >= 0 && !slot[lastActive].fp)) lastActive = -1;
  }
  void saveSlot(int i) {
    char k[8];
    uint8_t keep = currentJob; currentJob = JOB_SAVING;
    prefs.begin("rails", false);
    key(k, "fp", i); prefs.putUShort(k, slot[i].fp);
    key(k, "a", i);  prefs.putFloat(k, slot[i].a);
    key(k, "b", i);  prefs.putFloat(k, slot[i].b);
    key(k, "pa", i); prefs.putFloat(k, slot[i].pa);
    key(k, "pb", i); prefs.putFloat(k, slot[i].pb);
    key(k, "mv", i); prefs.putUShort(k, slot[i].lowMv);
    key(k, "st", i); prefs.putUInt(k, slot[i].stamp);
    prefs.putChar("act", (int8_t)active);
    prefs.end();
    currentJob = keep;
  }
  void saveActive() {
    if (active == lastActive) return;
    lastActive = active;
    prefs.begin("rails", false); prefs.putChar("act", (int8_t)active); prefs.end();
  }
  int used() { int n = 0; for (int i = 0; i < SLOTS; i++) if (slot[i].fp) n++; return n; }
  void eraseAll() {
    prefs.begin("rails", false); prefs.clear(); prefs.putUInt("boots", boots); prefs.end();
    memset(slot, 0, sizeof slot);
    active = lastActive = -1;
  }

  // the saved module closest to this top voltage; -1 when none is within `tol`
  int match(uint16_t top, uint16_t tol) {
    int best = -1; uint16_t bestD = 65535;
    for (int i = 0; i < SLOTS; i++) {
      if (!slot[i].fp) continue;
      uint16_t d = slot[i].fp > top ? slot[i].fp - top : top - slot[i].fp;
      if (d <= tol && d < bestD) { bestD = d; best = i; }
    }
    return best;
  }

  // Where the two end stops should read, worked out from the fingerprint alone.
  // top / 3.3 V = (rail + R9) / (R8 + rail + R9), and the low end reads R9 / (rail + R9).
  void estimate(uint16_t top, float& a, float& b) {
    float t = top / 3300.0f;
    if (t < 0.55f) t = 0.55f;
    if (t > 0.88f) t = 0.88f;
    float lo = EST_R9_OVER_R8 * (1.0f - t) / t + 0.012f;      // + the bit of rail beyond the end stop
    a = EST_HI * 4095.0f;                                     // left = head = R8 end: the high reading
    b = lo * 4095.0f;
  }

  // The presence threshold: 140 mV, lowered only for a rail whose weak end sits close to it.
  uint16_t presenceFor(uint16_t lowMv) {
    if (!lowMv || lowMv >= 210) return TOUCH_MV;
    uint16_t t = (uint16_t)(lowMv * 0.67f);
    return t < 90 ? 90 : t;
  }

  // Hand the sense core the calibration that goes with the current state.
  void apply() {
    if (active >= 0) { leftEnd = slot[active].a; rightEnd = slot[active].b; touchMv = presenceFor(slot[active].lowMv); return; }
    estimate((topNow >= RAIL_TOP_MIN_MV && topNow <= TOP_OPEN_MV) ? topNow : 2560, leftEnd, rightEnd);
    touchMv = TOUCH_MV;
  }

  bool fpTrusted() {
    if (digitalRead(PIN_USB_POWER) == LOW) return true;            // on USB the 3.3 V rail is solid
    float v = batteryPinMv / 1000.0f * settings.batteryDivider;
    return v < 2.5f || v >= FP_TRUST_V;                        // under 2.5 V: no cell reading at all
  }

  // Decide the state from a steady top reading.
  void evaluate(uint16_t top) {
    topNow = top; oddT0 = 0; firstEver = false;
    if (top < RAIL_TOP_MIN_MV)  { state = ST_SENSOR_OFF; active = -1; apply(); return; }
    if (top > TOP_OPEN_MV) { state = ST_OPEN; active = -1; apply(); return; }
    int m;
    if (fpTrusted()) m = match(top, FP_TOL_MV);
    else m = lastActive >= 0 ? lastActive : match(top, 400);
    if (m >= 0) {
      active = m; state = ST_OK;
      bool dirty = false;
      if (slot[m].stamp != boots) { slot[m].stamp = boots; dirty = (boots % 8 == 0); }
      if (fpTrusted()) {                                       // follow slow drift (temperature, wear)
        uint16_t f = (uint16_t)((slot[m].fp * 3UL + top + 2) / 4);
        if (abs((int)f - (int)slot[m].fp) >= 4) { slot[m].fp = f; dirty = true; }
      }
      if (dirty) saveSlot(m); else saveActive();
    } else {
      active = -1; state = ST_NEED_CAL; firstEver = (used() == 0);
    }
    apply();
  }

  // Read the top for 0.2 s and evaluate. setup() calls this once the sampler is running.
  void bootCheck() {
    uint32_t sum = 0, n = 0, t0 = millis();
    while (millis() - t0 < 200) { if (updateBall()) { sum += railTopMv; n++; } delay(2); }
    evaluate(n ? (uint16_t)(sum / n) : 0);
  }

  // Keep a new calibration: in the module's own slot if it has one, else in a free slot,
  // else over the one used longest ago.
  void store(uint16_t top, float a, float b, uint16_t lowMv) {
    int m = match(top, FP_TOL_MV);
    if (m < 0 && !fpTrusted() && lastActive >= 0) m = lastActive;
    if (m >= 0) { slot[m].pa = slot[m].a; slot[m].pb = slot[m].b; if (fpTrusted()) slot[m].fp = top; }
    else {
      for (int i = 0; i < SLOTS && m < 0; i++) if (!slot[i].fp) m = i;
      if (m < 0) { m = 0; for (int i = 1; i < SLOTS; i++) if (slot[i].stamp < slot[m].stamp) m = i; }
      slot[m].fp = top; slot[m].pa = slot[m].pb = 0;
    }
    slot[m].a = a; slot[m].b = b; slot[m].lowMv = lowMv; slot[m].stamp = boots;
    active = m; state = ST_OK; lastActive = m;
    saveSlot(m);
    apply();
  }
  bool canUndo() { return active >= 0 && fabsf(slot[active].pa - slot[active].pb) >= 400.0f; }
  bool undo() {
    if (!canUndo()) return false;
    Slot& s = slot[active];
    float ta = s.a, tb = s.b; s.a = s.pa; s.b = s.pb; s.pa = ta; s.pb = tb;
    saveSlot(active); apply();
    return true;
  }

  // While the main menu is up: notice a module being unplugged or plugged in.
  void watch(uint32_t now) {
    static uint32_t lastT = 0;
    if (now - lastT < 500) return;
    lastT = now;
    topNow = railTopMv;
    bool open = railTopMv > TOP_OPEN_MV, off = railTopMv < RAIL_TOP_MIN_MV;
    bool agrees = (state == ST_OPEN) ? open : (state == ST_SENSOR_OFF) ? off : (!open && !off);
    if (agrees) { oddT0 = 0; return; }
    if (!oddT0) { oddT0 = now; return; }
    if (now - oddT0 >= 1500) evaluate(railTopMv);
  }

  void print() {
    Serial.printf("\nrails: state %u, active slot %d, top now %u mV, boot %lu\n",
                  state, active, topNow, (unsigned long)boots);
    for (int i = 0; i < SLOTS; i++)
      if (slot[i].fp) Serial.printf("  slot %d: top %u mV  left %.0f  right %.0f  low end %u mV  (before: %.0f / %.0f)\n",
                                    i, slot[i].fp, slot[i].a, slot[i].b, slot[i].lowMv, slot[i].pa, slot[i].pb);
    Serial.printf("  in use: left %.0f  right %.0f  presence above %u mV\n", leftEnd, rightEnd, touchMv);
  }
}
