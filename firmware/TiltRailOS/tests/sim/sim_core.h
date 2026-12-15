// TiltRail OS host simulator: the world (rails, ball, a player's hands, battery, charger),
// the virtual clock, the checks, and the frame dumps. Included after the sketch itself,
// so everything in the firmware is visible to the tests.
#pragma once
#include <functional>
#include <set>
#include <random>
#include <fstream>
#include <sstream>
#include <algorithm>

namespace simw {
  // ---------------------------------------------------------------- clock
  uint64_t us = 0;
  bool samplerOn = false, inSampler = false;
  uint64_t nowUs() { return us; }
  extern bool audioOn;
  void taskCreated(const char* name) { if (!strcmp(name, "rail")) samplerOn = true; if (!strcmp(name, "audio")) audioOn = true; }

  // ---------------------------------------------------------------- world
  std::mt19937 rng(12345);
  double frand() { return std::uniform_real_distribution<double>(0, 1)(rng); }
  double nrand(double sd) { return std::normal_distribution<double>(0, sd)(rng); }

  // v8.1.0: the rail model now includes what the G2 showed on 2 Dec 2026 - the ball's contact
  // resistance works against R11, the 1 M bleed on the pickup rail, so a dirty rail reads low
  // (toward the tail end) while the ball rolls. `dirt` 0 = clean rails, 1 = the G2 before its
  // alcohol wipe (about 180 k in the contact while rolling, 50 mm of shift at the head end).
  struct Rail { double R8 = 1470, R9 = 480, Rr = 5200, fTop = 0.03, fBot = 0.955; bool fitted = true;
                double dirt = 0, R11 = 1.0e6, R10 = 1.0e4, C8 = 1.0e-9, Cstray = 1.0e-10; } rail;
  bool sensePower = false, busLive = false;
  const double XMIN = -0.096, XMAX = 42.096;          // the end stops, in LEDs (G2 CAD)
  struct Ball { bool on = false; double x = 21, v = 0; } ball;
  uint64_t gapUntil = 0, gapFrom = 0; bool gapsOn = true;
  double vPick = 3;                                    // mV at the wiper buffer's input (across C8)
  double rcLog = 0, seat = 1, rcNow = 7000;           // the contact: its random walk, how settled it is, ohms now
  double vbat = 3.95; bool usb = false, chg = false, chgFault = false;
  bool imuFitted = true; int16_t accel[3] = {0, 0, 16384}; uint8_t imuReg[128];
  bool wifiUp = false; int wifiProblem = WL_DISCONNECTED; std::string apName, hostName; std::string latestTag;
  int phones = 0; std::vector<WebPage> webPages; std::map<std::string, std::string> webArgs; std::string webAnswer; bool webUp = false;
  // the phone asks for a page of WiFi Setup; returns what it is sent ("" = no such page)
  std::string webRequest(const char* path, std::map<std::string, std::string> args = {}) {
    webArgs = args; webAnswer = "";
    for (auto& page : webPages) if (!strcmp(page.path, path)) { page.handler(); break; }
    return webAnswer;
  }
  bool netUp = true; int rssi = -58;                   // v9.0.1: does the internet answer, and the WiFi signal in dBm
  // v9.0.0: the pretend GitHub release. `manifest` is the text of manifest.json ("" = the
  // network fails, "404" = nothing published); fwResult is what installing it answers
  // (nullptr = it works, and the firmware then restarts on trial).
  std::string manifest, lastUrl, lastFwUrl; const char* fwResult = nullptr; bool fwTrial = false, fwConfirmed = false;
  // v9.1.0: Score Sync. `boardsText` is the pretend scores.json ("" = the download fails).
  // A POST to the relay is kept in lastPostBody and answered with postCode and postAnswer.
  std::string boardsText, lastPostUrl, lastPostBody, lastSigned, postAnswer, syncDev = "5150abcdef01";
  int postCode = -1, posts = 0, syncKeysMade = 0; bool signOk = true;
  int httpsPost(const char* url, const String& body, String& out) {
    lastPostUrl = url; lastPostBody = body.c_str(); posts++;
    if (postCode < 0) return -1;
    out = String(postAnswer.c_str()); return postCode;
  }
  bool syncKeyMake(uint8_t* priv, uint8_t* pub) {
    for (int i = 0; i < 32; i++) priv[i] = (uint8_t)(0x11 + i);
    pub[0] = 4; for (int i = 1; i < 65; i++) pub[i] = (uint8_t)(i * 3);
    syncKeysMade++; return true;
  }
  bool syncSign(const char* msg, uint8_t* sig) { lastSigned = msg; for (int i = 0; i < 64; i++) sig[i] = (uint8_t)(200 - i); return signOk; }
  int httpsGet(const char* url, String& out) {
    lastUrl = url;
    if (strstr(url, "scores.json")) { if (boardsText.empty()) return -1; out = String(boardsText.c_str()); return 200; }
    if (manifest.empty()) return -1;
    if (manifest == "404") return 404;
    out = String(manifest.c_str()); return 200;
  }
  const char* installFirmware(const char* url, uint32_t, const char*, const char*) { lastFwUrl = url; return fwResult; }
  // v9.0.0: sound. The speaker builds' mixer runs here whenever something is sounding, so
  // every scenario exercises it; `audioCap` keeps the samples (for WAV files and checks).
  std::vector<int16_t> audioCap; bool audioCapOn = false, audioOn = false, audioRinging = false;
  uint32_t audioKicksSeen = 0; double audioFrac = 0; int audioPeak = 0; uint64_t audioSamples = 0;
  esp_sleep_wakeup_cause_t wakeCause = ESP_SLEEP_WAKEUP_UNDEFINED; bool ext0Armed = false, ext1Armed = false;
  std::string serialIn, serialLog;
  std::map<std::string, std::map<std::string, std::string>> nvs; int nvsWrites = 0; std::map<std::string, int> nvsKeyWrites;
  uint32_t stripFrames = 0, oledFrames = 0; bool oledOn = false; int oledContrast = 0xCF;
  uint8_t oledDots[64][128];
  struct Tone { uint32_t hz; int duty; } buzzer = {0, 0}; uint32_t toneChanges = 0;

  // a player's hands: either a fixed tilt, or steering the ball to a goal the way a person
  // does - seeing where the ball was 150 ms ago, tilting up to about 12 degrees
  struct Player { bool seek = false; double goal = 21, tilt = 0, amax = 160, kp = 7, kd = 4.2, jitter = 4; } player;
  struct Past { double x, v; }; Past hist[256]; uint32_t histN = 0;
  double tiltNow = 0;

  void worldStepMs() {
    const double dt = 0.001;
    hist[histN % 256] = {ball.x, ball.v}; histN++;
    if (!ball.on) return;
    double want = player.tilt;
    if (player.seek) {
      Past p = hist[(histN + 256 - 130) % 256];
      if (histN < 131) p = {ball.x, ball.v};
      want = player.kp * (player.goal - p.x) - player.kd * p.v;
    }
    want = std::max(-player.amax, std::min(player.amax, want));
    double slew = 900 * dt;                              // hands don't change tilt instantly
    tiltNow += std::max(-slew, std::min(slew, want - tiltNow));
    double a = tiltNow + nrand(player.jitter);
    if (std::fabs(ball.v) < 0.3 && std::fabs(a) < 3.0) { ball.v = 0; a = 0; }      // it stays put on a near-level rail
    else a -= 2.0 * (ball.v > 0 ? 1 : -1);                                          // rolling resistance
    ball.v += a * dt; ball.x += ball.v * dt;
    if (ball.x < XMIN) { ball.x = XMIN; ball.v = -ball.v * 0.15; if (std::fabs(ball.v) < 1.5) ball.v = 0; }
    if (ball.x > XMAX) { ball.x = XMAX; ball.v = -ball.v * 0.15; if (std::fabs(ball.v) < 1.5) ball.v = 0; }
    // a rolling ball loses contact now and then for 1-4.5 ms (the August roll tests)
    // (dirt makes them far more frequent: 87-98 % contact on the dirty G2, 99.2-100 % after cleaning)
    if (gapsOn && std::fabs(ball.v) > 2.0 && us >= gapUntil && frand() < std::fabs(ball.v) * dt * 0.08 * (1.0 + 20.0 * rail.dirt)) {
      gapFrom = us; gapUntil = us + 1000 + (uint64_t)(frand() * 3500);
    }
  }

  double supplyMv();
  // The pickup node over the last millisecond, in 100 us steps: while the ball touches, C8
  // charges through the contact toward the rail voltage divided by (contact + R11); in a
  // contact gap R11 drains it toward 0 with a time constant near 1 ms.
  void elecStepMs() {
    const double dtS = 1.0e-4;
    double sup = supplyMv(), sum = rail.R8 + rail.Rr + rail.R9;
    bool can = sensePower && ball.on && rail.fitted;
    bool rolling = std::fabs(ball.v) > 0.05;
    double restR = 7000.0 * (1.0 + rail.dirt), rollMed = 9000.0 * (1.0 + 19.0 * rail.dirt);
    if (rolling) seat = 0; else seat += (1.0 - seat) * 0.001;        // a resting ball beds in over about a second
    rcLog = 0.7 * rcLog + 0.714 * nrand(0.6);
    rcNow = rolling ? rollMed * std::exp(rcLog) : restR + (rollMed - restR) * (1.0 - seat);
    double f = rail.fTop + (ball.x / 42.0) * (rail.fBot - rail.fTop);
    double vt = sup * (rail.R9 + rail.Rr * (1 - f)) / sum;
    double rs = rcNow + 2000.0;                                        // + the rails' own source resistance
    for (int k = 0; k < 10; k++) {
      uint64_t t = us - 1000 + (uint64_t)k * 100;
      bool touch = can && !(t >= gapFrom && t < gapUntil);
      double target, tau;
      if (touch) { target = vt * rail.R11 / (rail.R11 + rs); tau = (rs * rail.R11 / (rs + rail.R11) + rail.R10) * rail.C8; }
      else       { target = 3.0; tau = (rail.R11 + rail.R10) * (rail.C8 + rail.Cstray); }
      vPick += (target - vPick) * (1.0 - std::exp(-dtS / tau));
    }
  }

  // one millisecond of sound (22.05 samples), rendered only while something is sounding
  void audioStepMs() {
#if HAS_SPEAKER
    if (!audioOn) return;
    uint32_t k = mixer::requests;
    if (k == audioKicksSeen && !audioRinging) { if (audioCapOn) { audioFrac += 22.05; int n = (int)audioFrac; audioFrac -= n; audioCap.insert(audioCap.end(), n, 0); } return; }
    audioKicksSeen = k;
    audioFrac += 22.05; int n = (int)audioFrac; audioFrac -= n;
    int16_t buf[32];
    mixer::render(buf, n);
    audioRinging = mixer::playing();
    for (int i = 0; i < n; i++) { int a = buf[i] < 0 ? -buf[i] : buf[i]; if (a > audioPeak) audioPeak = a; }
    audioSamples += n;
    if (audioCapOn) audioCap.insert(audioCap.end(), buf, buf + n);
#endif
  }
  void wavWrite(const std::string& path, const std::vector<int16_t>& a) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
    uint32_t n = (uint32_t)a.size() * 2, sr = 22050, u; uint16_t h;
    fwrite("RIFF", 1, 4, f); u = 36 + n; fwrite(&u, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    u = 16; fwrite(&u, 4, 1, f); h = 1; fwrite(&h, 2, 1, f); h = 1; fwrite(&h, 2, 1, f);
    fwrite(&sr, 4, 1, f); u = sr * 2; fwrite(&u, 4, 1, f); h = 2; fwrite(&h, 2, 1, f); h = 16; fwrite(&h, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&n, 4, 1, f); fwrite(a.data(), 2, a.size(), f); fclose(f);
  }

  std::function<void()> everyMs;                        // a scenario's own clock: runs even while the firmware waits in a delay()
  bool longJob = false;                                 // the firmware said "this will take a while" (a download, say)
  void advanceUs(uint64_t n) {
    uint64_t end = us + n;
    for (;;) {
      uint64_t nextMs = (us / 1000 + 1) * 1000;
      if (nextMs > end) break;
      us = nextMs;
      if (guardPaused) longJob = true;
      if (everyMs) everyMs();
      worldStepMs();
      elecStepMs();
      if (samplerOn && !inSampler) { inSampler = true; takeSample(); inSampler = false; }
      audioStepMs();
    }
    us = end;
  }

  double supplyMv() { return (!usb && vbat < 3.40) ? 3300 - (3.40 - vbat) * 1000 : 3300; }
  int analogMv(int pin) {
    double sum = rail.R8 + rail.Rr + rail.R9, sup = supplyMv(), v = 0;
    if (pin == PIN_RAIL_TOP) {
      if (!sensePower) v = 0;
      else if (!rail.fitted) v = 3120;                                  // open rail: R8 pulls it to the ADC's ceiling
      else v = sup * (rail.Rr + rail.R9) / sum + nrand(2.5);
    } else if (pin == PIN_WIPER) {
      if (!sensePower) v = 0;
      else if (ball.on && rail.fitted) v = vPick + nrand(3.0);
      else v = (vPick > 6 ? vPick : 3) + std::fabs(nrand(2.0));
    } else if (pin == PIN_BATTERY) v = vbat * 500 + nrand(2.0);
    if (v < 0) v = 0;
    if (v > 3150) v = 3150;
    return (int)(v + 0.5);
  }
  int digitalIn(int pin) {
    if (pin == PIN_USB_POWER) return usb ? LOW : HIGH;
    if (pin == PIN_CHARGING) { if (chgFault) return ((us / 250000) & 1) ? LOW : HIGH; return (usb && chg) ? LOW : HIGH; }
    return LOW;
  }
  void digitalOut(int pin, int v) {
    if (pin == PIN_5V_ON) busLive = v;
    if (pin == PIN_SENSOR_OFF) sensePower = (v == LOW);
  }
  void pinModeSet(int, int) {}
  void serialOut(const char* s) { serialLog += s; }
  void ledc(int, uint32_t hz, int duty) {
    if (hz) buzzer.hz = hz;
    if (duty >= 0) buzzer.duty = duty;
    toneChanges++;
  }
  uint8_t u8cb(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }

  // ---------------------------------------------------------------- findings
  struct Finding { std::string tag, text, where; uint64_t ms; };
  std::vector<Finding> findings;
  std::map<std::string, int> noteCount;
  void note(const char* tag, const char* text) {
    std::string key = std::string(tag) + "|" + text;
    if (noteCount[key]++ > 0) return;                    // each distinct finding once
    findings.push_back({tag, text, screen->name, us / 1000});
  }
  std::set<std::string> strings;
  void textCheck(const char* s, int x, int y, int w, bool clipped) {
    strings.insert(std::string(screen->name) + "\t" + s);
    // v8.0.1: the OS's old name must not be drawn anywhere ("LUMEN" alone is the game Lumen Chase's title)
    if (strstr(s, "LUMEN OS") || strstr(s, "LumenOS") || strstr(s, "Lumen OS") || strstr(s, "LUMEN-")) note("old OS name on screen", s);
    for (const char* p = s; *p; p++) if ((unsigned char)*p < 32 || (unsigned char)*p > 126) { note("non-ASCII text", s); break; }
    if (clipped) return;
    if (x < 0 || x + w > 128) { char b[160]; snprintf(b, sizeof b, "%s  [x=%d w=%d]", s, x, w); note("text off screen", b); }
    if (idleScenes::on && idleScenes::scene == 4 && y > 64 && y < 82) return;   // the logo letters fall off the screen on purpose
    if (y < 6 || y > 64) { char b[160]; snprintf(b, sizeof b, "%s  [y=%d]", s, y); note("text off screen (y)", b); }
  }
}
SimSerial Serial; TwoWire Wire; WiFiClass WiFi; EspClass ESP;
uint32_t esp_random() { return (uint32_t)simw::rng(); }
long random(long lo, long hi) { if (hi <= lo) return lo; return lo + (long)(simw::rng() % (unsigned long)(hi - lo)); }
esp_reset_reason_t esp_reset_reason() { return simw::wakeCause == ESP_SLEEP_WAKEUP_UNDEFINED ? ESP_RST_POWERON : ESP_RST_DEEPSLEEP; }

namespace sim {
  using simw::ball; using simw::player;
  std::string outDir = "out"; std::string scenario = "x"; int snapN = 0;
  std::vector<std::string> fails; int checks = 0;
  uint64_t maxLoopUs = 0; uint32_t loops = 0; double maxAmps = 0; std::string maxLoopWhere;
  std::function<void()> perLoop;                         // a scenario's own per-loop check

  void fail(const std::string& m) { fails.push_back(m); printf("    FAIL: %s\n", m.c_str()); }
  void check(bool ok, const std::string& m) { checks++; if (!ok) fail(m); }
  uint32_t ms() { return (uint32_t)(simw::us / 1000); }

  // ---- frames: the OLED (x2) with the strip drawn under it and a mark where the ball is ----
  void snap(const std::string& label) {
    const int W = 262, H = 158; static uint8_t img[H][W][3];
    memset(img, 18, sizeof img);
    for (int y = 0; y < 64; y++) for (int x = 0; x < 128; x++) {
      uint8_t on = simw::oledOn && simw::oledDots[y][x];
      for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) {
        uint8_t* p = img[2 + y * 2 + dy][3 + x * 2 + dx];
        p[0] = on ? 120 : 0; p[1] = on ? 215 : 0; p[2] = on ? 255 : 0;
      }
    }
    const uint8_t* px = strip.frontPixels();
    for (int i = 0; i < NUM_LEDS; i++) {
      double g = px[i * 3] / 255.0, r = px[i * 3 + 1] / 255.0, b = px[i * 3 + 2] / 255.0;
      if (!simw::busLive) r = g = b = 0;
      auto lift = [](double v) { return (uint8_t)(v <= 0 ? 0 : std::min(255.0, 255.0 * std::pow(v, 0.38))); };   // so level 1 can be seen
      for (int y = 136; y < 148; y++) for (int x = 2 + i * 6; x < 7 + i * 6; x++) { img[y][x][0] = lift(r); img[y][x][1] = lift(g); img[y][x][2] = lift(b); }
    }
    if (ball.on) {
      int cx = 2 + (int)(ball.x * 6 + 2.5);
      for (int y = 150; y < 156; y++) for (int x = cx - 5; x <= cx + 5; x++)
        if (x >= 0 && x < W && (x - cx) * (x - cx) + (y - 153) * (y - 153) * 3 <= 30) { img[y][x][0] = img[y][x][1] = img[y][x][2] = 230; }
    }
    char name[300]; snprintf(name, sizeof name, "%s/%s_%03d.ppm", outDir.c_str(), scenario.c_str(), snapN++);
    FILE* f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H); fwrite(img, 1, sizeof img, f); fclose(f);
    FILE* ix = fopen((outDir + "/index.txt").c_str(), "a"); fprintf(ix, "%s\t%s\n", name, label.c_str()); fclose(ix);
  }

  // ---- running the firmware ----
  // loop() has to come round quickly: while it waits, the ball, the lights and the game stand still
  const uint32_t FREEZE_MS = 130;                      // (switching on the strips takes 100, drawing a message 25)
  void oneLoop() {
    uint64_t t0 = simw::us; auto before = screen;
    simw::longJob = false;
    loop();
    if (simw::us - t0 > FREEZE_MS * 1000 && !simw::longJob) {
      char b[60]; snprintf(b, sizeof b, "%s -> %s: %d ms", before->name, screen->name, (int)((simw::us - t0) / 1000));
      simw::note("everything stood still", b);
    }
    uint64_t d = simw::us - t0; if (d > maxLoopUs) { maxLoopUs = d; maxLoopWhere = std::string(before->name) + " -> " + screen->name; }
    loops++;
    if (simw::busLive && battery::ledAmps > maxAmps) maxAmps = battery::ledAmps;
    if (perLoop) perLoop();
  }
  void run(uint32_t forMs) { uint64_t end = simw::us + (uint64_t)forMs * 1000; while (simw::us < end) oneLoop(); }
  bool runUntil(const std::function<bool()>& pred, uint32_t timeoutMs) {
    uint64_t end = simw::us + (uint64_t)timeoutMs * 1000;
    while (simw::us < end) { oneLoop(); if (pred()) return true; }
    return false;
  }
  void boot(esp_sleep_wakeup_cause_t cause = ESP_SLEEP_WAKEUP_UNDEFINED) {
    simw::wakeCause = cause; ballOffSince = 0;
    simw::busLive = simw::sensePower = bus5V = false;      // at a start no pin is driven, and the board's resistors keep everything off
    setup();
  }

  // ---- the player ----
  void place(double x) { ball.on = true; ball.x = x; ball.v = 0; simw::tiltNow = 0; player.seek = false; player.tilt = 0; }
  void lift() { ball.on = false; }
  void goTo(double x) { player.seek = true; player.goal = x; }
  void tilt(double a) { player.seek = false; player.tilt = a; }
  void level() { player.seek = false; player.tilt = 0; }
  double segCenter(int item, int count) { LedRange leds = itemLeds(item, count); return (leds.first + leds.last) / 2.0; }
  // roll to a menu item and wait for it to be picked; true if the screen then satisfies `after`
  // v9.2.0: where things are in Settings (6 items)
  const int SET_IN_MAIN = 2;                           // Settings is the main menu's third item
  enum { SET_BRIGHT = 0, SET_VOLUME = 1, SET_ONLINE = 2, SET_DEVICE = 3, SET_TOOLS = 4, SET_BACK = 5, SET_N = 6 };
  bool pick(int item, int count, const std::function<bool()>& after, uint32_t timeoutMs = 9000) {
    goTo(segCenter(item, count));
    bool picked = runUntil(after, timeoutMs);
    while (picked && !entered) oneLoop();             // the new screen opens a moment later
    return picked;
  }

  // ---- NVS on disk, so a later scenario can "reboot" with what an earlier one saved ----
  void nvsSave(const std::string& path) {
    std::ofstream f(path);
    for (auto& ns : simw::nvs) for (auto& kv : ns.second) f << ns.first << "\t" << kv.first << "\t" << kv.second << "\n";
  }
  void nvsLoad(const std::string& path) {
    std::ifstream f(path); std::string line;
    while (std::getline(f, line)) {
      size_t a = line.find('\t'), b = line.find('\t', a + 1);
      if (a == std::string::npos || b == std::string::npos) continue;
      simw::nvs[line.substr(0, a)][line.substr(a + 1, b - a - 1)] = line.substr(b + 1);
    }
  }

  int report() {
    printf("  %s: %d checks, %zu failed, %zu findings | %u loops, longest %.1f ms (%s), %u OLED frames, %u strip frames, peak LEDs %.2f A, %d flash writes\n",
           scenario.c_str(), checks, fails.size(), simw::findings.size(), loops, maxLoopUs / 1000.0, maxLoopWhere.c_str(), simw::oledFrames, simw::stripFrames / 2, maxAmps, simw::nvsWrites);
    for (auto& f : simw::findings) printf("    FINDING [%s] \"%s\" (screen: %s, t=%llu ms)\n", f.tag.c_str(), f.text.c_str(), f.where.c_str(), (unsigned long long)f.ms);
    { FILE* t = fopen((outDir + "/" + scenario + "_strings.txt").c_str(), "w"); for (auto& x : simw::strings) fprintf(t, "%s\n", x.c_str()); fclose(t); }
    FILE* s = fopen((outDir + "/" + scenario + "_serial.log").c_str(), "w"); fputs(simw::serialLog.c_str(), s); fclose(s);
    return (fails.empty() && simw::findings.empty()) ? 0 : 1;
  }
}
