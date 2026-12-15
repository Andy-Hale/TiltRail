#pragma once

// ---- bench console (Serial Monitor, 115200, native USB port) ---------------
//   d  toggle the 1 Hz stats line: raw vs smoothed noise, contact %, LED current
//   p  toggle a 100 Hz stream for Tools > Serial Plotter (wiper, its window min/max,
//      top, position x50, smoothed x50, present) - roll the ball and watch
//   t  LED test: 20 s of dark / white alternating every 2 s, ball held still mid-rail;
//      prints how far the reading moves when the strips light up
//   v  toggle the 1 Hz battery line
//   q  roll test: one line per roll of the ball (v8.1.0)      L  record 6 s of raw samples as CSV (v8.1.0)
//   c  print the rail calibrations (every saved rail module, and the one in use)
//   C  start Calibrate (v8.0.0)      X  erase every saved rail calibration (v8.0.0)
//   y  play the Music test scale, to tune the G2 buzzer's Music constants (v8.0.0)
//   m<volts>  VBAT calibration: meter across the junction nuts at rest, type e.g. m3.531
//   k<mOhm>   pack resistance for the IR correction, e.g. k70
//   U  update key self-test (v9.0.0)
//   K  Score Sync signing self-test (v9.1.0)
//   S  sleep now (move the device to wake it)      h  this list
namespace console {
  bool stats = false, battLog = false, plot = false, scaleRequest = false;
  double sum = 0, sum2 = 0, rsum = 0, rsum2 = 0; uint32_t n = 0;
  float pmin = 1e9f, pmax = -1e9f;
  uint32_t t0 = 0, plotT = 0, gap0 = 0, ring0 = 0, roll0 = 0, rollBad0 = 0;

  void reset() {
    sum = 0; sum2 = 0; rsum = 0; rsum2 = 0; n = 0; pmin = 1e9f; pmax = -1e9f;
    gap0 = gapSamples; ring0 = samplesTaken; roll0 = rollSamples; rollBad0 = rollBad;
  }

  // ---- q: the roll test (v8.1.0). One line for every roll of the ball: how good the
  // contact was while it moved, and how far the reading then moved once the ball rested.
  // A reading that moves after the ball has stopped is the contact bedding in: that
  // distance is how far off the light was while the ball rolled. ----
  bool rollTest = false;
  struct Roll {
    bool on = false; uint32_t startT0 = 0, stopT0 = 0, t0 = 0, n = 0;
    float p0 = 0;
    uint32_t samp0 = 0, bad0 = 0, gapEv0 = 0, sagW0 = 0; float sagSum0 = 0;
    float d1 = 0, d2 = 0; int dn = 0; double noise2 = 0; uint32_t noiseN = 0, decT = 0;
    // after the roll: watching the reading settle
    bool settling = false; uint32_t settleT0 = 0; float pStop = 0; uint32_t num = 0;
    // where the ball was over the last 0.6 s, every 50 ms: a roll starts and stops on how far
    // it has really traveled in that time, so jitter in the reading can't keep a roll "going"
    float hist[12]; int hn = 0; uint32_t histT = 0;
  } roll;
  void rollTick(uint32_t now) {
    if (!rollTest) return;
    if (!present) roll.hn = 0;
    else if (now - roll.histT >= 50) {
      roll.histT = now;
      if (roll.hn < 12) roll.hist[roll.hn++] = ballPos;
      else { memmove(roll.hist, roll.hist + 1, 11 * sizeof(float)); roll.hist[11] = ballPos; }
    }
    float speed = (present && roll.hn >= 6) ? fabsf(ballPos - roll.hist[0]) / (0.05f * (roll.hn - 1)) : 0;   // LEDs per second
    if (roll.settling) {
      // (the reading creeping while the contact beds in is not a new roll: only the ball
      // being lifted, or the reading going 8 LEDs away, ends the wait early)
      if (!present || fabsf(ballPos - roll.pStop) > 8.0f) roll.settling = false;
      else if (now - roll.settleT0 >= 2500) {
        roll.settling = false;
        float mv = roll.pStop - ballPos;                                // + = the reading moved toward LED 0 (the head end)
        Serial.printf("     roll %lu at rest for 2.5 s: the reading moved %+.2f LED (%+.1f mm; + is toward LED 0), now at LED %.1f\n",
                      (unsigned long)roll.num, mv, mv * MM_PER_LED, ballPos);
      }
      if (roll.settling) return;
    }
    if (!roll.on) {
      if (present && speed > 4.0f) { if (!roll.startT0) roll.startT0 = now; } else roll.startT0 = 0;
      if (roll.startT0 && now - roll.startT0 >= 150) {
        roll.on = true; roll.t0 = roll.startT0 - 50 * (roll.hn - 1); roll.startT0 = 0; roll.stopT0 = 0;
        roll.p0 = roll.hist[0];                                          // it began where the ball was 0.6 s ago
        roll.samp0 = rollSamples; roll.bad0 = rollBad; roll.gapEv0 = gapEvents; roll.sagW0 = sagWindows; roll.sagSum0 = sagSum;
        gapLongest = 0; roll.dn = 0; roll.noise2 = 0; roll.noiseN = 0; roll.decT = now;
      }
      return;
    }
    // noise with the motion taken out: the second difference of readings 16 ms apart
    // (a steady or steadily changing speed gives about 0; independent noise gives sqrt(6) x its sd)
    if (present && touching && now - roll.decT >= 16) {
      roll.decT = now;
      if (roll.dn >= 2) { float dd = rawPos - 2.0f * roll.d1 + roll.d2; roll.noise2 += (double)dd * dd; roll.noiseN++; }
      roll.d2 = roll.d1; roll.d1 = rawPos; if (roll.dn < 2) roll.dn++;
    }
    bool slow = !present || speed < MOVING_LPS;
    if (!slow) { roll.stopT0 = 0; return; }
    if (!roll.stopT0) roll.stopT0 = now;
    if (present && now - roll.stopT0 < 300) return;
    roll.on = false;
    uint32_t ms = roll.stopT0 - roll.t0, sm = rollSamples - roll.samp0, bd = rollBad - roll.bad0, sw = sagWindows - roll.sagW0;
    float net = fabsf(ballPos - roll.p0);
    if (ms < 400 || net < 3.0f) return;                              // a twitch, not a roll
    roll.num++;
    float noise = roll.noiseN ? (float)sqrt(roll.noise2 / roll.noiseN) / 2.449f : 0;
    Serial.printf("ROLL %lu: %.1f s, LED %.1f -> %.1f, %.0f LED/s | contact score %.1f %% | gaps of 6 ms+ %lu (longest %lu ms) | "
                  "sag %.1f %% | noise %.2f LED (%.1f mm)\n",
                  (unsigned long)roll.num, ms / 1000.0f, roll.p0, ballPos, ms ? net * 1000.0f / ms : 0.0f,
                  contactScore(sm, bd), (unsigned long)(gapEvents - roll.gapEv0), (unsigned long)gapLongest,
                  sw ? 100.0f * (sagSum - roll.sagSum0) / sw : 0.0f, noise, noise * MM_PER_LED);
    if (present) { roll.settling = true; roll.settleT0 = now; roll.pStop = ballPos; }
  }

  // ---- L: raw capture (v8.1.0). 6 s of top and wiper samples at 1 kHz, then printed as
  // CSV with the numbers needed to work the position out again on a computer. ----
  const uint32_t CAP_SAMPLES = 6000;
  void captureStart() {
    if (capT) { Serial.println("\n>> a capture is already running"); return; }
    uint16_t* a = (uint16_t*)malloc(CAP_SAMPLES * sizeof(uint16_t));
    uint16_t* b = (uint16_t*)malloc(CAP_SAMPLES * sizeof(uint16_t));
    if (!a || !b) { free(a); free(b); Serial.println("\n>> capture: not enough memory"); return; }
    capN = 0; capLen = CAP_SAMPLES; capW = b; capT = a;               // capT last: it switches the capture on
    Serial.println("\n>> capture: recording 6 s now - roll the ball");
  }
  void captureService() {
    if (!capT || capN < capLen) return;
    guardPause(true);                                                // printing 6,000 lines takes a second or two
    Serial.println("#TILTRAIL-CAPTURE 1");
    Serial.printf("#fw=%s,rate_hz=1000,samples=%lu,calA=%.1f,calB=%.1f,present_mV=%u,leds=%d,end_rest_over=%.2f,mm_per_led=%.3f\n",
                  FW_VERSION, (unsigned long)capN, leftEnd, rightEnd, touchMv, NUM_LEDS, END_STOP_LEDS, MM_PER_LED);
    Serial.println("#top_mV,wiper_mV");
    uint32_t dumpT0 = millis(); bool cut = false;
    for (uint32_t i = 0; i < capN; i++) {
      Serial.printf("%u,%u\n", capT[i], capW[i]);
      if ((i & 255) == 255) { Serial.flush(); loopBeatMs = millis(); }
      if (millis() - dumpT0 > 15000) { cut = true; break; }          // nobody is reading the port: give up
    }
    Serial.println(cut ? "#CUT SHORT" : "#END");
    uint16_t* a = capT; capT = nullptr; free(a); free(capW); capW = nullptr; capN = capLen = 0;
    guardPause(false);
  }

  void sample() {                     // once per new window
    rollTick(millis());
    if (!present) return;
    sum += ballPos; sum2 += (double)ballPos * ballPos;
    rsum += rawPos; rsum2 += (double)rawPos * rawPos; n++;
    if (rawPos < pmin) pmin = rawPos;
    if (rawPos > pmax) pmax = rawPos;
  }

  // ---- t: does lighting the strips move the reading? ----
  bool ledTest = false;
  uint32_t ltT0 = 0, ltFrame = 0; int ltPhase = -1;
  double ltSum[2], ltSum2[2]; uint32_t ltN[2];
  void ledTestStart(uint32_t now) {
    ledTest = true; ltT0 = now; ltFrame = 0; ltPhase = -1;
    memset(ltSum, 0, sizeof ltSum); memset(ltSum2, 0, sizeof ltSum2); memset(ltN, 0, sizeof ltN);
    Serial.println("\n>> LED test: hold the ball still mid-rail. 20 s, dark and white alternating every 2 s");
  }
  void ledTestTick(uint32_t now, bool fresh) {
    uint32_t el = now - ltT0;
    int phase = el / 2000;
    if (phase >= 10) {
      ledTest = false;
      applyBrightness(); strip.clear(); strip.show();
      double m0 = ltN[0] ? ltSum[0] / ltN[0] : 0, m1 = ltN[1] ? ltSum[1] / ltN[1] : 0;
      double v0 = ltN[0] ? ltSum2[0] / ltN[0] - m0 * m0 : 0, v1 = ltN[1] ? ltSum2[1] / ltN[1] - m1 * m1 : 0;
      Serial.printf(">> dark   P=%7.3f  sd=%5.3f px  (n=%lu)\n", m0, v0 > 0 ? sqrt(v0) : 0.0, (unsigned long)ltN[0]);
      Serial.printf(">> white  P=%7.3f  sd=%5.3f px  (n=%lu)\n", m1, v1 > 0 ? sqrt(v1) : 0.0, (unsigned long)ltN[1]);
      if (ltN[0] < 100 || ltN[1] < 100) Serial.println(">> not enough readings - was the ball on the rails the whole time?");
      else Serial.printf(">> white minus dark = %+.3f px = %+.2f mm  (under 0.2 px: the LEDs don't disturb the rail)\n",
                         m1 - m0, (m1 - m0) * MM_PER_LED);
      return;
    }
    bool white = phase & 1;
    if (phase != ltPhase) { ltPhase = phase; Serial.printf(">> %s\n", white ? "white" : "dark"); }
    if (now - ltFrame >= 25) {
      ltFrame = now;
      strip.setBrightness(allowedBrightness(255));          // the brightness cap: the worst case
      strip.clear();
      if (white) for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, LedStrips::Color(255, 255, 255));
      strip.show();
    }
    if (fresh && present && el % 2000 >= 1000) {      // the settled second half of each phase
      int k = white ? 1 : 0;
      ltSum[k] += rawPos; ltSum2[k] += (double)rawPos * rawPos; ltN[k]++;
    }
  }

  void help() {
    Serial.println("\nTiltRail OS console: d stats | q roll test | L raw capture (6 s) | p plotter | t LED test | "
                   "v battery | c calibration | C calibrate | X erase calibrations | y music scale | "
                   "m3.531 VBAT cal | k70 pack mOhm | U update key test | K sync signing test | S sleep | h help");
  }

  void service(uint32_t now) {
    while (Serial.available()) {
      char ch = Serial.read();
      if (ch == 'd') {
        stats = !stats; reset(); t0 = now;
        Serial.println(stats ? "\n>> stats ON  (hold the ball still, or roll it)" : "\n>> stats OFF");
      } else if (ch == 'q') {
        rollTest = !rollTest; roll = Roll();
        Serial.println(rollTest ? "\n>> roll test ON: roll the ball, then let it rest 3 s. One line per roll"
                                : "\n>> roll test OFF");
      } else if (ch == 'L') {
        captureStart();
      } else if (ch == 'p') {
        plot = !plot; plotT = now;
        if (!plot) Serial.println("\n>> plot OFF");
      } else if (ch == 't') {
        if (!ledTest) ledTestStart(now);
      } else if (ch == 'v') {
        battLog = !battLog; t0 = now;
        Serial.println(battLog ? "\n>> battery log ON" : "\n>> battery log OFF");
      } else if (ch == 'c') {
        rails::print();
        Serial.printf("  VBAT cal %.4f   pack R %.0f mOhm\n", settings.batteryDivider, settings.packMilliohms);
      } else if (ch == 'C') {
        Serial.println("\n>> starting Calibrate");
        calRequest = true;
      } else if (ch == 'X') {
        eraseRequest = true;
      } else if (ch == 'y') {
        scaleRequest = true;
      } else if (ch == 'm') {
        float volts = Serial.parseFloat();
        if (volts > 2.5f && volts < 4.5f && battery::vPin > 0.5f) {
          settings.batteryDivider = volts / battery::vPin; saveSettings();
          Serial.printf("\n>> VBAT cal = %.4f  (meter %.3f V / pin %.3f V)\n", settings.batteryDivider, volts, battery::vPin);
        } else Serial.println("\n>> usage: m3.531 - your meter across the junction nuts, LEDs dark");
      } else if (ch == 'k') {
        float mo = Serial.parseFloat();
        if (mo >= 10.0f && mo <= 300.0f) { settings.packMilliohms = mo; saveSettings(); Serial.printf("\n>> pack R = %.0f mOhm\n", mo); }
        else Serial.println("\n>> usage: k70 - milliohms, 10 to 300");
      } else if (ch == 'K') {
        syncTestRequest = true;
      } else if (ch == 'U') {
        keyTestRequest = true;
      } else if (ch == 'S') {
        Serial.println("\n>> going to sleep - move the device to wake it");
        sleepRequest = true;
      } else if (ch == 'h' || ch == '?') {
        help();
      }
    }
    captureService();
    // Serial Plotter: label:value pairs, 100 lines a second
    if (plot && now - plotT >= 10) {
      plotT = now;
      Serial.printf("wiper:%u,wiper_min:%u,wiper_max:%u,top:%u,position_x50:%d,smoothed_x50:%d,present:%d\n",
                    wiperMv, wiperMinMv, wiperMaxMv, railTopMv, (int)(rawPos * 50.0f), (int)(ballPos * 50.0f), present ? 2600 : 0);
    }
    if ((!stats && !battLog) || now - t0 < 1000) return;
    t0 = now;
    if (battLog) {
      Serial.printf("BATT pin=%.3f V  cell=%.3f V  Iled=%.2f A  Ibat=%.2f A  ir=+%.3f V  filt=%.3f V  soc=%3d%%%s%s%s",
                    battery::vPin, battery::vRaw, battery::iLed, battery::iBat,
                    battery::iBat * (settings.packMilliohms / 1000.0f), battery::vFilt, battery::pct,
                    digitalRead(PIN_USB_POWER) == LOW ? "  USB" : "",
                    digitalRead(PIN_CHARGING) == LOW ? "  CHARGING" : "",
                    batteryLow ? "  LOW" : "");
      Serial.println();
    }
    if (!stats) { reset(); return; }
    if (n < 10) { Serial.printf("stats: ball absent  (top %u mV, wiper %u mV)\n", railTopMv, wiperMv); reset(); return; }
    double rm = rsum / n, rv = rsum2 / n - rm * rm;
    double fm = sum / n, fv = sum2 / n - fm * fm;
    uint32_t samples = samplesTaken - ring0, gaps = gapSamples - gap0;
    // v8.1.0: "score" is the contact score for the part of this second the ball was rolling
    // ("--" when it was at rest); "contact" is the old figure, kept so runs can be compared
    char sc[12]; uint32_t rs = rollSamples - roll0;
    if (rs >= 100) snprintf(sc, sizeof sc, "%5.1f%%", contactScore(rs, rollBad - rollBad0)); else snprintf(sc, sizeof sc, "   -- ");
    Serial.printf("top=%4u wiper=%4u mV | P=%6.2f | raw sd=%5.3f px (%4.2f mm) p-p=%5.2f px | "
                  "smoothed sd=%5.3f px | contact %5.1f%% | score %s | LEDs %.2f A | LED stalls %lu%s\n",
      railTopMv, wiperMv, rm,
      rv > 0 ? sqrt(rv) : 0.0, (rv > 0 ? sqrt(rv) : 0.0) * MM_PER_LED, pmax - pmin,
      fv > 0 ? sqrt(fv) : 0.0, samples ? 100.0 * (1.0 - (double)gaps / samples) : 0.0, sc, battery::iLed,
      (unsigned long)strip.stalls, !sensorOn ? "  << top under 2,000 mV: sensor off?" : "");
    reset();
  }
}
