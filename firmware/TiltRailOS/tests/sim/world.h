// A TiltRail that exists only in the computer: the rails, the ball, the hands that tilt them, the
// battery, the speaker, the network. The firmware runs on it unchanged. The stand-ins for the Arduino
// libraries, in mock/, talk to this file.
//
// Its clock is pretend as well. It stands still while the firmware computes, and moves on when the
// firmware waits or sends something. So a test gives the same result every time, and hours pass in
// minutes.
//
// Include it after the firmware. The tests use it (main.cpp), and so does the playable version for the
// web (web/web.cpp).
#pragma once
#include <algorithm>
#include <functional>
#include <random>
#include <sstream>

namespace world {
  std::mt19937 rng(12345);
  double frand() { return std::uniform_real_distribution<double>(0, 1)(rng); }
  double nrand(double spread) { return std::normal_distribution<double>(0, spread)(rng); }

  // ---- the clock ----
  uint64_t us = 0;
  uint64_t nowUs() { return us; }
  std::function<void()> everyMs;                         // runs even while the firmware waits in a delay()
  bool longJob = false;                                  // the firmware said "this will take a while" (a download, say)

  // ---- the ball, and the hands that tilt the rails ----
  // Places are in LEDs: 0 is the left end of the strip, 42 the right. A tilt is the acceleration it
  // gives the ball, in LEDs per second squared. 13 is about one degree.
  const double LEFT_STOP = -0.096, RIGHT_STOP = 42.096;
  struct Ball {
    bool on = false;
    double x = 21, v = 0;
  } ball;

  // The hands hold a tilt, or they steer the ball to a goal the way a person does: they see where it
  // was 130 ms ago, and tilt up to about 12 degrees.
  struct Hands {
    bool seek = false;
    double goal = 21, tilt = 0;
    double most = 160, kp = 7, kd = 4.2, jitter = 4;
  } hands;
  double tiltNow = 0;
  double rollingResistance = 2, drag = 0;                // the drag grows with the speed

  // ---- the rails ----
  // Current runs through R8, the printed top rail and R9 (see hardware/pcb). The ball picks up the
  // voltage where it is. R11 bleeds the pickup rail to 0 V, R10 and C8 smooth its signal. When ball and
  // rails are dirty they touch badly (`dirt` 1 is the first G2 before its first cleaning). The contact
  // then works against R11, and the position reads too far to the right while the ball rolls.
  struct Rail {
    double ohms = 5200, R8 = 1470, R9 = 480;
    double topAt = 0.03, endAt = 0.955;                  // where the strip's two ends are along the printed rail
    bool fitted = true;
    double dirt = 0;
    double R11 = 1.0e6, R10 = 1.0e4, C8 = 1.0e-9, strayC = 1.0e-10;
  } rail;
  bool sensorPower = false;
  bool gapsOn = true;                                    // a rolling ball loses contact for a few ms now and then
  uint64_t gapFrom = 0, gapUntil = 0;
  double pickupMv = 3;
  double contactWalk = 0, seated = 1;                    // how well the ball touches: random, and better when it rests

  // ---- power ----
  bool busLive = false;                                  // the 5 V supply
  double vbat = 3.95;
  bool usb = false, chg = false, chgFault = false;       // chgFault: the charger's light blinks

  // A battery that empties and charges. Without one, vbat just stays as it is.
  struct Cell {
    double ampHours = 0, percent = 80;                   // 0 Ah: none
    double ohms = 0.07, slowOhms = 0.03;                 // a load costs some voltage at once, and some over minutes
    double amps = 0, slowVolts = 0;

    double restVolts() const {                           // the firmware's own curve, the other way round
      const auto& curve = battery::CURVE;
      for (int i = 1; i < 11; i++) {
        if (percent > curve[i].percent) continue;
        double share = (percent - curve[i - 1].percent) / (curve[i].percent - curve[i - 1].percent);
        return curve[i - 1].volts + (curve[i].volts - curve[i - 1].volts) * share;
      }
      return 4.2;
    }
    void step(double seconds) {
      double ledAmps = busLive ? battery::stripAmps() + 2 * NUM_LEDS * 0.0009 : 0;
      amps = ledAmps * 5 / (std::max(vbat, 2.8) * 0.92) + 0.08;                // 80 mA for everything else
      if (usb) amps = chg ? -0.9 : 0;
      percent = std::min(100.0, std::max(0.0, percent - amps * seconds / 36 / ampHours));
      slowVolts += (amps * slowOhms - slowVolts) * seconds / 240;
      vbat = restVolts() - amps * ohms - slowVolts;
    }
  } cell;

  // ---- sound ----
  bool audioOn = false, ringing = false;
  uint32_t requestsSeen = 0;
  double samplesDue = 0;
  bool recordSound = false;
  std::vector<int16_t> sound;                            // what the speaker played, 22,050 samples a second
  int loudest = 0;
  struct Tone { uint32_t hz; int duty; } buzzer = {0, 0};
  uint32_t toneChanges = 0;

  // ---- the display and the strips ----
  uint8_t oledDots[64][128];
  bool oledOn = false;
  int oledContrast = 0xCF;
  uint32_t oledFrames = 0, stripFrames = 0;

  // ---- sleep ----
  esp_sleep_wakeup_cause_t wakeCause = ESP_SLEEP_WAKEUP_UNDEFINED;
  bool ext0Armed = false, ext1Armed = false;
  bool imuFitted = true;
  int16_t accel[3] = {0, 0, 16384};
  uint8_t imuReg[128];

  // ---- the serial console, and what is saved in the flash ----
  std::string serialIn, serialLog;
  std::map<std::string, std::map<std::string, std::string>> nvs;
  int nvsWrites = 0;
  std::map<std::string, int> nvsKeyWrites;

  // All that is saved, as lines of space, key and value.
  std::string savedText() {
    std::string text;
    for (auto& space : nvs) {
      for (auto& value : space.second) text += space.first + "\t" + value.first + "\t" + value.second + "\n";
    }
    return text;
  }
  void loadText(const std::string& text) {
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
      size_t a = line.find('\t'), b = line.find('\t', a + 1);
      if (a == std::string::npos || b == std::string::npos) continue;
      nvs[line.substr(0, a)][line.substr(a + 1, b - a - 1)] = line.substr(b + 1);
    }
  }

  // ---- WiFi and the internet: the answers it gives are set by the tests ----
  bool wifiUp = false, netUp = true;
  int wifiProblem = WL_DISCONNECTED, rssi = -58;
  std::string apName, hostName;
  int phones = 0;                                        // that have joined the WiFi of WiFi Setup
  uint32_t phoneMs = 0;                                  // how long a phone keeps the web server waiting
  std::vector<WebPage> webPages;
  std::map<std::string, std::string> webArgs;
  std::string webAnswer;
  bool webUp = false;
  std::string webRequest(const char* path, std::map<std::string, std::string> args = {}) {   // the phone asks for a page
    webArgs = args;
    webAnswer = "";
    for (auto& page : webPages) {
      if (strcmp(page.path, path)) continue;
      page.handler();
      break;
    }
    return webAnswer;
  }

  std::string manifest;                                  // the newest release. "": no connection, "404": there is none
  std::string boardsText;                                // the leaderboard's scores.json. "": no connection
  std::string lastUrl, lastFwUrl;
  int httpsGet(const char* url, String& text) {
    lastUrl = url;
    if (strstr(url, "scores.json")) {
      text = String(boardsText);
      return boardsText.empty() ? -1 : 200;
    }
    if (manifest.empty()) return -1;
    if (manifest == "404") return 404;
    text = String(manifest);
    return 200;
  }
  const char* fwResult = nullptr;                        // what installing it answers. nullptr: it works
  bool fwTrial = false, fwConfirmed = false;
  const char* installFirmware(const char* url, uint32_t, const char*, const char*) {
    lastFwUrl = url;
    return fwResult;
  }

  int postCode = -1, posts = 0;                          // Score Sync's server: what it answers, and what it was sent
  uint32_t postMs = 0;                                   // how long that takes
  std::string postAnswer, lastPostUrl, lastPostBody;
  int httpsPost(const char* url, const String& body, String& answer) {
    lastPostUrl = url;
    lastPostBody = body.c_str();
    posts++;
    advanceUs(postMs * 1000);
    if (postCode >= 0) answer = String(postAnswer);
    return postCode;
  }
  std::string syncDev = "5150abcdef01", lastSigned;      // its signatures (tests/crypto checks the real ones)
  int syncKeysMade = 0;
  bool signOk = true;
  bool syncKeyMake(uint8_t* priv, uint8_t* pub) {
    for (int i = 0; i < 32; i++) priv[i] = (uint8_t)(0x11 + i);
    pub[0] = 4;
    for (int i = 1; i < 65; i++) pub[i] = (uint8_t)(i * 3);
    syncKeysMade++;
    return true;
  }
  bool syncSign(const char* message, uint8_t* signature) {
    lastSigned = message;
    for (int i = 0; i < 64; i++) signature[i] = (uint8_t)(200 - i);
    return signOk;
  }

  // ---- one millisecond ----
  double supplyMv() { return !usb && vbat < 3.40 ? 3300 - (3.40 - vbat) * 1000 : 3300; }

  void rollBall() {
    const double dt = 0.001;
    const int REACTION_MS = 130;
    static Ball seen[256];
    static uint32_t ms = 0;
    seen[ms++ % 256] = ball;
    if (!ball.on) return;

    double want = hands.tilt;
    if (hands.seek) {
      Ball then = ms > REACTION_MS ? seen[(ms + 256 - REACTION_MS) % 256] : ball;
      want = hands.kp * (hands.goal - then.x) - hands.kd * then.v;
    }
    want = std::max(-hands.most, std::min(hands.most, want));
    double step = 900 * dt;                              // hands take a moment to change the tilt
    tiltNow += std::max(-step, std::min(step, want - tiltNow));

    double a = tiltNow + nrand(hands.jitter);
    if (std::fabs(ball.v) < 0.3 && std::fabs(a) < 3.0) {
      ball.v = 0;                                        // it stays where it is when the rails are nearly level
      a = 0;
    } else {
      a -= rollingResistance * (ball.v > 0 ? 1 : -1) + drag * ball.v;
    }
    ball.v += a * dt;
    ball.x += ball.v * dt;
    double stop = std::max(LEFT_STOP, std::min(RIGHT_STOP, ball.x));
    if (ball.x != stop) {
      ball.x = stop;
      ball.v = std::fabs(ball.v) * 0.15 < 1.5 ? 0 : -ball.v * 0.15;
    }
    if (gapsOn && std::fabs(ball.v) > 2.0 && us >= gapUntil
        && frand() < std::fabs(ball.v) * dt * 0.08 * (1.0 + 20.0 * rail.dirt)) {
      gapFrom = us;
      gapUntil = us + 1000 + (uint64_t)(frand() * 3500);
    }
  }

  // The voltage on the pickup rail, in steps of 100 us. While the ball touches, C8 charges through the
  // contact; in a gap R11 drains it.
  void stepPickup() {
    const double dt = 1.0e-4;
    bool rolling = std::fabs(ball.v) > 0.05;
    double restOhms = 7000.0 * (1.0 + rail.dirt), rollOhms = 9000.0 * (1.0 + 19.0 * rail.dirt);
    if (rolling) seated = 0;
    else seated += (1.0 - seated) * 0.001;
    contactWalk = 0.7 * contactWalk + 0.714 * nrand(0.6);
    double contact = rolling ? rollOhms * std::exp(contactWalk) : restOhms + (rollOhms - restOhms) * (1.0 - seated);
    double ohms = contact + 2000.0;                      // and the rails themselves

    double along = rail.topAt + (ball.x / 42.0) * (rail.endAt - rail.topAt);
    double atBall = supplyMv() * (rail.R9 + rail.ohms * (1 - along)) / (rail.R8 + rail.ohms + rail.R9);
    for (int k = 0; k < 10; k++) {
      uint64_t t = us - 1000 + (uint64_t)k * 100;
      double target = 3.0, tau = (rail.R11 + rail.R10) * (rail.C8 + rail.strayC);
      if (sensorPower && ball.on && rail.fitted && !(t >= gapFrom && t < gapUntil)) {
        target = atBall * rail.R11 / (rail.R11 + ohms);
        tau = (ohms * rail.R11 / (ohms + rail.R11) + rail.R10) * rail.C8;
      }
      pickupMv += (target - pickupMv) * (1.0 - std::exp(-dt / tau));
    }
  }

  void playSound() {                                     // only a speaker has a mixer, and only while something sounds
#if HAS_SPEAKER
    if (!audioOn) return;
    uint32_t requests = mixer::requests;
    bool silent = requests == requestsSeen && !ringing;
    if (silent && !recordSound) return;
    samplesDue += 22.05;
    int count = (int)samplesDue;
    samplesDue -= count;
    int16_t samples[32] = {0};
    if (!silent) {
      requestsSeen = requests;
      mixer::render(samples, count);
      ringing = mixer::playing();
      for (int i = 0; i < count; i++) loudest = std::max(loudest, std::abs((int)samples[i]));
    }
    if (recordSound) sound.insert(sound.end(), samples, samples + count);
#endif
  }

  bool samplerOn = false;                                // the firmware's task that reads the rails 1000 times a second
  void taskCreated(const char* name) {
    if (!strcmp(name, "rail")) samplerOn = true;
    if (!strcmp(name, "audio")) audioOn = true;
  }

  void advanceUs(uint64_t n) {
    static bool inSampler = false;
    uint64_t end = us + n;
    for (;;) {
      uint64_t nextMs = (us / 1000 + 1) * 1000;
      if (nextMs > end) break;
      us = nextMs;
      if (guardPaused) longJob = true;
      if (everyMs) everyMs();
      if (cell.ampHours > 0 && us % 100000 == 0) cell.step(0.1);
      rollBall();
      stepPickup();
      if (samplerOn && !inSampler) {
        inSampler = true;
        takeSample();
        inSampler = false;
      }
      playSound();
    }
    us = end;
  }

  // ---- the ESP32's pins ----
  int analogMv(int pin) {
    double mv = 0;
    if (pin == PIN_RAIL_TOP && sensorPower) {
      mv = 3120;                                         // without rails R8 pulls it up
      if (rail.fitted) mv = supplyMv() * (rail.ohms + rail.R9) / (rail.R8 + rail.ohms + rail.R9) + nrand(2.5);
    } else if (pin == PIN_WIPER && sensorPower) {
      if (ball.on && rail.fitted) mv = pickupMv + nrand(3.0);
      else mv = (pickupMv > 6 ? pickupMv : 3) + std::fabs(nrand(2.0));
    } else if (pin == PIN_BATTERY) {
      mv = vbat * 500 + nrand(2.0);
    }
    return (int)(std::max(0.0, std::min(3150.0, mv)) + 0.5);
  }
  int digitalIn(int pin) {
    if (pin == PIN_USB_POWER) return usb ? LOW : HIGH;
    if (pin != PIN_CHARGING) return LOW;
    if (chgFault) return (us / 250000) & 1 ? LOW : HIGH;
    return usb && chg ? LOW : HIGH;
  }
  void digitalOut(int pin, int level) {
    if (pin == PIN_5V_ON) busLive = level == HIGH;
    if (pin == PIN_SENSOR_OFF) sensorPower = level == LOW;
  }
  void serialOut(const char* text) { serialLog += text; }
  void ledc(int, uint32_t hz, int duty) {
    if (hz) buzzer.hz = hz;
    if (duty >= 0) buzzer.duty = duty;
    toneChanges++;
  }

  // At a start no pin is driven, and the board's resistors switch everything off.
  void releasePins() { busLive = sensorPower = false; }
}

SimSerial Serial;
TwoWire Wire;
WiFiClass WiFi;
EspClass ESP;
uint32_t esp_random() { return (uint32_t)world::rng(); }
long random(long low, long high) { return high <= low ? low : low + (long)(world::rng() % (unsigned long)(high - low)); }
esp_reset_reason_t esp_reset_reason() {
  return world::wakeCause == ESP_SLEEP_WAKEUP_UNDEFINED ? ESP_RST_POWERON : ESP_RST_DEEPSLEEP;
}
