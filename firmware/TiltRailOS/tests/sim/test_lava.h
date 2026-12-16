// Lava: thousands of rounds by three kinds of players. Is every warning fair, and how long does a game last?
#pragma once
#include "player.h"

struct LavaWatch {
  bool safe[43];
  uint32_t warnSince[43];
  bool init = false;
  uint8_t lastSh = 0, lastEr = 0;
  float maxFlow = 0, maxJump = 0, maxShift = 0, minPiece = 99, maxBand = 0;
  int shifts = 0, leaps = 0, erupts = 0, erUnderBall = 0;
  float lastFA = 0, lastFB = 0;
  uint32_t lastT = 0;
  int sameDirRun = 0, lastDir = 0, maxSameDir = 0;
  void reset() {
    init = false;
    lastSh = lastEr = 0;
    lastT = 0;
  }
  // is there a warning on LED i that it will turn to lava?
  static bool isAnnounced(int i) {
    using namespace lava;
    return (shift == SHIFT_WARNING && ground.contains(i) && !nextGround.contains(i)) ||
           (eruption == BUBBLING && eruptionZone.contains(i));
  }
  void tick() {
    using namespace lava;
    if (phase != PLAY) {
      init = false;
      return;
    }
    uint32_t now = millis();
    Wave w = waveRules(wave);
    if (!init) {
      sameDirRun = 0;
      lastDir = 0;  // each round counts afresh
      check(present && isSafe(ballPos), "Lava: the round starts with the ball on safe ground");
      check(heat < 1.0f, "Lava: no heat at the start");
    }
    // a shift's warning has just started: where is it going?
    if (shift == SHIFT_WARNING && lastSh != SHIFT_WARNING) {
      shifts++;
      if (isLeap) leaps++;
      float d = std::fabs(nextGround.middle() - ground.middle());
      if (d > maxShift) maxShift = d;
      check(nextGround.left >= -0.01f && nextGround.right <= 42.01f, "Lava: the new ground is on the strip");
      check(d <= 28.01f + (isLeap ? 4 : 0), "Lava: a shift moves at most 28 LEDs");
      if (isLeap) {
        float band = direction > 0 ? nextGround.left - ground.right : ground.left - nextGround.right;
        if (band > maxBand) maxBand = band;
        check(band <= 3.01f && band >= 1.99f, "Lava: a leap's band is 2-3 LEDs");
      }
      sameDirRun = (direction == lastDir) ? sameDirRun + 1 : 1;
      lastDir = direction;
      if (sameDirRun > maxSameDir) maxSameDir = sameDirRun;
    }
    if (eruption == BUBBLING && lastEr != BUBBLING) {
      erupts++;
      float left = eruptionZone.left - ground.left, right = ground.right - eruptionZone.right,
            piece = std::max(left, right);
      if (piece < minPiece) minPiece = piece;
      check(piece >= 5.99f, "Lava: an eruption leaves 6 LEDs in one piece");
      check(eruptionZone.width() <= 3.01f, "Lava: an eruption is 2-3 LEDs");
      if (present && eruptionZone.contains(ballPos)) erUnderBall++;
    }
    if (shift == LAVA_FLOWS && lastSh == LAVA_FLOWS && lastT && lava::lastTick > lastT) {  // on the game's own clock
      float dtS = (lava::lastTick - lastT) / 1000.0f,
            v = std::max(std::fabs(shrinkingGround.left - lastFA), std::fabs(shrinkingGround.right - lastFB)) / dtS;
      if (v > maxFlow) maxFlow = v;
      if (std::max(std::fabs(shrinkingGround.left - lastFA), std::fabs(shrinkingGround.right - lastFB)) > maxJump)
        maxJump = std::max(std::fabs(shrinkingGround.left - lastFA), std::fabs(shrinkingGround.right - lastFB));
    }
    for (int i = 0; i < 43; i++) {
      bool s = isSafe((float)i), wn = isAnnounced(i);
      if (wn && !warnSince[i]) warnSince[i] = now;
      if (init && safe[i] && !s) {  // LED i has just turned to lava
        uint32_t warned = warnSince[i] ? now - warnSince[i] : 0;
        bool viaErupt = eruption == ERUPTING && i >= eruptionZone.left - 0.01f && i <= eruptionZone.right + 0.01f;
        bool viaFlow = (shift == LAVA_FLOWS || lastSh == LAVA_FLOWS) &&
                       (std::fabs(i - shrinkingGround.left) <= 1.6f || std::fabs(i - shrinkingGround.right) <= 1.6f ||
                        std::fabs(i - lastFA) <= 1.6f || std::fabs(i - lastFB) <= 1.6f);
        bool viaCreep = (shift == NO_SHIFT || lastSh == NO_SHIFT) &&
                        (std::fabs(i - ground.left) <= 1.05f || std::fabs(i - ground.right) <= 1.05f);
        if (viaErupt)
          check(warned + 80 >= (uint32_t)(w.warning * 1000) && warned >= 1150,
                "Lava: an eruption is warned for the wave's full warning time");
        else if (!viaFlow && !viaCreep) {
          char b[120];
          snprintf(b, sizeof b, "Lava: LED %d turned to lava with no warning (sh %d er %d wave %d)", i, shift, eruption,
                   wave);
          fail(b);
        }
        warnSince[i] = 0;
      }
      if (!wn && s) warnSince[i] = 0;
      safe[i] = s;
    }
    init = true;
    lastSh = shift;
    lastEr = eruption;
    lastFA = shrinkingGround.left;
    lastFB = shrinkingGround.right;
    lastT = lava::lastTick;
  }
};

LavaWatch lavaWatch;

// A player answers each warning after a reaction time that is drawn for it, now and then a long one.
// The aim is off by up to `aimErr` LEDs. How the hands move the ball is in world.h, with this player's gains.
struct Skill {
  const char* name;
  double react, lapseP, aimErr, kp, kd, most, jitter;
  bool embers;
};

const Skill SK_GOOD = {"practiced player", 0.33, 0.03, 1.0, 7.0, 4.2, 160, 4, true};

const Skill SK_MID = {"casual player", 0.50, 0.07, 1.6, 5.5, 3.3, 140, 6, true};

const Skill SK_BEGIN = {"first-time player", 0.75, 0.14, 2.2, 4.0, 2.4, 120, 9, false};

struct LavaHands {
  Skill k;
  uint32_t shSeen = 0, erSeen = 0;
  double shDelay = 0, erDelay = 0, aim = 0, erAim = 0;
  double reactionMs() {
    double r = k.react * std::exp(world::nrand(0.30));
    if (world::frand() < k.lapseP) r += 0.8 + world::frand() * 1.2;
    return r * 1000;
  }
  void tick() {
    using namespace lava;
    if (phase != PLAY) return;
    uint32_t now = millis();
    if (shift == SHIFT_WARNING && shSeen != shiftStart) {
      shSeen = shiftStart;
      shDelay = reactionMs();
      aim = (world::frand() * 2 - 1) * k.aimErr;
    }
    if (eruption == BUBBLING && erSeen != eruptionStart) {
      erSeen = eruptionStart;
      erDelay = reactionMs();
      erAim = (world::frand() * 2 - 1) * k.aimErr;
    }
    double target = ground.middle();
    bool going = (shift == SHIFT_WARNING || shift == LAVA_FLOWS) && now - shiftStart >= shDelay;
    if (going) {
      target = nextGround.middle() + aim;
      // before the path opens, wait at the near edge of the old ground (a leap: go when it flows)
      if (shift == SHIFT_WARNING) target = direction > 0 ? ground.right - 1.5 : ground.left + 1.5;
    } else if (shift == LAVA_FLOWS)
      target = ball.x;  // has not noticed yet: stays put
    if (eruption != NO_ERUPTION && now - eruptionStart >= erDelay && target >= eruptionZone.left - 2.5 &&
        target <= eruptionZone.right + 2.5 && shift != LAVA_FLOWS) {
      double left = eruptionZone.left - ground.left, right = ground.right - eruptionZone.right;
      target = (left > right ? (ground.left + eruptionZone.left) / 2 : (eruptionZone.right + ground.right) / 2) +
               erAim * 0.5;
    }
    if (k.embers && emberOn && shift == NO_SHIFT && eruption == NO_ERUPTION && isSafe(emberPos)) target = emberPos;
    goTo(target);
  }
};

void lavaGames(const Skill& k, int games, bool snaps) {
  bootCalibrated(8);
  hands.kp = k.kp;
  hands.kd = k.kd;
  hands.most = k.most;
  hands.jitter = k.jitter;
  check(openGame(LAVA), "Lava opens");
  run(600);
  if (snaps) snap("lava: intro card + start pad");
  std::vector<int> secs, waves, scores;
  static LavaHands hands;
  hands = LavaHands();
  hands.k = k;
  for (int g = 0; g < games; g++) {
    level();
    check(runUntil([] { return lava::phase == lava::COUNTDOWN; }, 6000), "Lava: holding still starts the countdown");
    if (snaps && g == 0) {
      run(900);
      snap("lava: countdown, lava fading in");
    }
    check(runUntil([] { return lava::phase == lava::PLAY; }, 5000), "Lava: play starts");
    lavaWatch.reset();
    perLoop = [] {
      lavaWatch.tick();
      hands.tick();
    };
    uint32_t t0 = millis();
    int lastSh = 0, shots = 0;
    while (lava::phase == lava::PLAY && millis() - t0 < 1200000) {
      oneLoop();
      if (snaps && g == 0) {
        using namespace lava;
        if (shift == SHIFT_WARNING && lastSh != SHIFT_WARNING && shots < 2) {
          run(500);
          snap(isLeap ? "lava: leap warning" : "lava: shift warning (green = next ground)");
          shots++;
        } else if (shift == LAVA_FLOWS && lastSh != LAVA_FLOWS && shots < 4) {
          run(250);
          snap("lava: flow, the path is open");
          shots++;
        } else if (eruption == BUBBLING && shots >= 2 && shots < 6 && (millis() - eruptionStart) > 900 &&
                   (millis() - eruptionStart) < 960) {
          snap("lava: eruption bubbling");
          shots++;
        }
        lastSh = shift;
      }
    }
    perLoop = nullptr;
    check(lava::phase != lava::PLAY, "Lava: the round ends within 20 minutes");
    int s = (millis() - t0) / 1000;
    secs.push_back(s);
    waves.push_back(lava::wave);
    check(runUntil([] { return lava::phase == lava::RESULT; }, 4000), "Lava: results follow");
    scores.push_back(lava::score);
    if (snaps && g == 0) {
      run(300);
      snap("lava: results + again pad");
    }
    // a ball left where it burned must not restart the game
    level();
    run(4000);
    check(lava::phase == lava::RESULT, "Lava: a ball left alone does not restart the round");
    goTo(againPad.place);
    check(runUntil([] { return lava::phase == lava::COUNTDOWN; }, 8000),
          "Lava: rolling onto the green pad starts again");
  }
  std::sort(secs.begin(), secs.end());
  std::sort(waves.begin(), waves.end());
  int n = secs.size();
  printf(
      "    Lava, %s (%d games): survived min %d s, lower quarter %d s, median %d s, upper quarter %d s, max %d s | "
      "wave median %d, max %d | best score %d\n",
      k.name, n, secs[0], secs[n / 4], secs[n / 2], secs[(3 * n) / 4], secs[n - 1], waves[n / 2], waves[n - 1],
      *std::max_element(scores.begin(), scores.end()));
  printf(
      "    shifts %d (leaps %d, longest run one way %d), eruptions %d (%d under the ball), "
      "fastest flow %.1f LED/s (biggest step %.2f LED), longest shift %.1f LEDs, smallest piece %.1f, widest band %.1f\n",
      lavaWatch.shifts, lavaWatch.leaps, lavaWatch.maxSameDir, lavaWatch.erupts, lavaWatch.erUnderBall,
      lavaWatch.maxFlow, lavaWatch.maxJump, lavaWatch.maxShift, lavaWatch.minPiece, lavaWatch.maxBand);
  check(lavaWatch.maxFlow <= 25.5f, "Lava: flow never above 25 LEDs/s");
  check(lavaWatch.maxSameDir <= 3, "Lava: no long run of shifts one way");
}

SCENARIO(lava_good) { lavaGames(SK_GOOD, 24, true); }

SCENARIO(lava_casual) { lavaGames(SK_MID, 24, false); }

SCENARIO(lava_beginner) { lavaGames(SK_BEGIN, 24, false); }

SCENARIO(lava_idle) {
  // somebody who never moves the ball: no instant death, and no restart loop
  bootCalibrated(8);
  check(openGame(LAVA), "Lava opens");
  level();
  check(runUntil([] { return lava::phase == lava::PLAY; }, 9000), "starts");
  lavaWatch.reset();
  perLoop = [] { lavaWatch.tick(); };
  uint32_t t0 = millis();
  runUntil([] { return lava::phase != lava::PLAY; }, 120000);
  perLoop = nullptr;
  printf("    a ball nobody moves lasts %.1f s\n", (millis() - t0) / 1000.0);
  check(millis() - t0 >= 6000, "an unmoved ball still lasts 6 s or more (7.5.3: about 4.5 s, all in lava)");
}
