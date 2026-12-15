// more scenarios: the games, the confirm guard, power states, settings
#pragma once

// was this text drawn on the OLED at any time in this scenario?
static bool drew(const char* text) { for (auto& s : simw::strings) if (s.find(text) != std::string::npos) return true; return false; }

static void bootCalibrated(double ballAt = 21, bool withBall = true) {
  nvsLoad(NVS_CAL);
  if (withBall) place(ballAt);
  boot();
  check(scr == SCR_MENU && rails::state == rails::ST_OK, "boots to the menu, calibrated");
  if (withBall) run(400);
}
// v9.2.0: two pages, Games (6 items) and More Games (5). A game is found by its screen (`item` is its old place and is not used)
static bool gameOnPage2(int screen) { return screen == SCR_MUSIC || screen == SCR_TRACER || screen == SCR_DRAW || screen == SCR_RAINBOW; }
static int gameItem(int screen) {
  switch (screen) { case SCR_CHASE: return 0; case SCR_LAVA: return 1; case SCR_RECALL: return 2; case SCR_SUMMIT: return 3;
                    case SCR_MUSIC: return 0; case SCR_TRACER: return 1; case SCR_DRAW: return 2; case SCR_RAINBOW: return 3; default: return N_GAMES - 1; }
}
static bool openGame(int item, int screen) {
  (void)item;
  if (!pick(0, 4, [] { return scr == SCR_GAMES; })) return false;
  if (!gameOnPage2(screen)) return pick(gameItem(screen), N_GAMES, [screen] { return scr == screen; });
  if (!pick(4, N_GAMES, [] { return gamesPage == 1; })) return false;          // More Games
  run(1300);
  return pick(gameItem(screen), N_GAMES2, [screen] { return scr == screen; });
}
// v9.2.0: typing a letter of a name or a tag: the page, the group of up to 5 letters, the letter
static bool nameWord(const char* w) { return !strcmp(w, "DONE") || !strcmp(w, "More") || !strcmp(w, "DELETE") || !strcmp(w, "< Back"); }
static bool nameType(char c) {
  bool tag = textEntry::forTag;
  const char* const* P1 = tag ? textEntry::TAG_P1 : textEntry::NAME_P1;
  const char* const* P2 = tag ? textEntry::TAG_P2 : textEntry::NAME_P2;
  int n2 = tag ? 4 : 6;
  for (int pg = 0; pg < 2; pg++) for (int i = 0; i < (pg ? n2 : 6); i++) {
    const char* w = (pg ? P2 : P1)[i];
    if (nameWord(w)) continue;
    const char* cs = textEntry::groupChars(w); const char* at = strchr(cs, c);
    if (!at) continue;
    if (pg == 1) { if (!pick(4, 6, [] { return textEntry::page == 1; })) return false; run(1300); }
    if (strlen(cs) > 1) {
      if (!pick(i, pg ? n2 : 6, [] { return textEntry::grp != nullptr; })) return false;
      run(1300);
      if (!pick((int)(at - cs), (int)strlen(cs) + 1, [] { return textEntry::grp == nullptr; })) return false;
    } else if (!pick(i, pg ? n2 : 6, [] { return textEntry::page == 0; })) return false;
    run(1300);
    return true;
  }
  return false;
}
static bool nameDone(const std::function<bool()>& after) { return textEntry::page == 0 && !textEntry::grp && pick(5, 6, after); }
// v9.0.0: WiFi Setup and Check Update live in Settings > Online
static bool openOnline(int item, const std::function<bool()>& after) {
  if (scr == SCR_SETTINGS && !pick(SET_ONLINE, SET_N, [] { return scr == SCR_ONLINE; })) return false;
  return pick(item, 5, after);
}
enum { ONL_WIFI = 0, ONL_STATUS = 1, ONL_UPDATE = 2, ONL_SYNC = 3 };   // v9.0.1: WiFi Status joined Online. v9.1.0: Score Sync
// a manifest.json for the pretend release
static std::string manifestFor(const char* ver, const char* minVer = "v8.0.0", bool withDevice = true) {
  std::string m = std::string("{\n \"version\": \"") + ver + "\",\n \"min\": \"" + minVer + "\",\n \"notes\": \"test release\",\n";
  const char* devs[3] = {"g2", "e2", "s3"};
  for (int i = 0; i < 3; i++) {
    if (!withDevice && !strcmp(devs[i], FW_DEVICE)) continue;
    m += std::string(" \"") + devs[i] + "\": { \"file\": \"tiltrail-" + devs[i] + ".bin\", \"size\": 1300000, \"sha256\": \"" + std::string(64, 'a') + "\", \"sig\": \"MEUCIQDabc=\" },\n";
  }
  m += " \"end\": 0\n}\n";
  return m;
}

// ================================================================= LAVA
struct LavaWatch {
  bool safe[43]; uint32_t warnSince[43]; bool init = false; uint8_t lastSh = 0, lastEr = 0;
  float maxFlow = 0, maxJump = 0, maxShift = 0, minPiece = 99, maxBand = 0; int shifts = 0, leaps = 0, erupts = 0, erUnderBall = 0;
  float lastFA = 0, lastFB = 0; uint32_t lastT = 0; int sameDirRun = 0, lastDir = 0, maxSameDir = 0;
  void reset() { init = false; lastSh = lastEr = 0; lastT = 0; }
  void tick() {
    using namespace lava;
    if (st != PLAY) { init = false; return; }
    uint32_t now = millis();
    Wave w = waveSpec(wave);
    if (!init) {
      sameDirRun = 0; lastDir = 0;                       // v8.1.0: the firmware starts each round's count afresh, so the watch does too
      check(present && safeAt(ballPos), "Lava: the round starts with the ball on safe ground");
      check(heat < 1.0f, "Lava: no heat at the start");
    }
    // a shift's warning has just started: where is it going?
    if (sh == S_WARN && lastSh != S_WARN) {
      shifts++; if (leap) leaps++;
      float d = std::fabs((nA + nB) / 2 - (gA + gB) / 2); if (d > maxShift) maxShift = d;
      check(nA >= -0.01f && nB <= 42.01f, "Lava: the new ground is on the strip");
      check(d <= 28.01f + (leap ? 4 : 0), "Lava: a shift moves at most 28 LEDs");
      if (leap) { float band = dir > 0 ? nA - gB : gA - nB; if (band > maxBand) maxBand = band; check(band <= 3.01f && band >= 1.99f, "Lava: a leap's band is 2-3 LEDs"); }
      sameDirRun = (dir == lastDir) ? sameDirRun + 1 : 1; lastDir = dir; if (sameDirRun > maxSameDir) maxSameDir = sameDirRun;
    }
    if (er == E_WARN && lastEr != E_WARN) {
      erupts++;
      float left = eA - gA, right = gB - eB, piece = std::max(left, right); if (piece < minPiece) minPiece = piece;
      check(piece >= 5.99f, "Lava: an eruption leaves 6 LEDs in one piece");
      check(eB - eA <= 3.01f, "Lava: an eruption is 2-3 LEDs");
      if (present && ballPos >= eA && ballPos <= eB) erUnderBall++;
    }
    if (sh == S_FLOW && lastSh == S_FLOW && lastT && lava::lastTick > lastT) {     // on the game's own clock
      float dtS = (lava::lastTick - lastT) / 1000.0f, v = std::max(std::fabs(fA - lastFA), std::fabs(fB - lastFB)) / dtS;
      if (v > maxFlow) maxFlow = v;
      if (std::max(std::fabs(fA - lastFA), std::fabs(fB - lastFB)) > maxJump) maxJump = std::max(std::fabs(fA - lastFA), std::fabs(fB - lastFB));
    }
    for (int i = 0; i < 43; i++) {
      bool s = safeAt((float)i), wn = warnAt(i);
      if (wn && !warnSince[i]) warnSince[i] = now;
      if (init && safe[i] && !s) {                        // LED i has just turned to lava
        uint32_t warned = warnSince[i] ? now - warnSince[i] : 0;
        bool viaErupt = er == E_HOT && i >= eA - 0.01f && i <= eB + 0.01f;
        bool viaFlow = (sh == S_FLOW || lastSh == S_FLOW) && (std::fabs(i - fA) <= 1.6f || std::fabs(i - fB) <= 1.6f || std::fabs(i - lastFA) <= 1.6f || std::fabs(i - lastFB) <= 1.6f);
        bool viaCreep = (sh == S_IDLE || lastSh == S_IDLE) && (std::fabs(i - gA) <= 1.05f || std::fabs(i - gB) <= 1.05f);
        if (viaErupt) check(warned + 80 >= (uint32_t)(w.warnS * 1000) && warned >= 1150, "Lava: an eruption is warned for the wave's full warning time");
        else if (!viaFlow && !viaCreep) { char b[120]; snprintf(b, sizeof b, "Lava: LED %d turned to lava with no warning (sh %d er %d wave %d)", i, sh, er, wave); fail(b); }
        warnSince[i] = 0;
      }
      if (!wn && s) warnSince[i] = 0;
      safe[i] = s;
    }
    init = true; lastSh = sh; lastEr = er; lastFA = fA; lastFB = fB; lastT = lava::lastTick;
  }
};
static LavaWatch lavaWatch;

// A person-like player. Each new warning is answered after a reaction time drawn for that
// event (now and then a long one: a lapse); the aim is off by up to `aimErr` LEDs; and the
// hands are the PD controller in sim_core.h with this player's gains.
struct Skill { const char* name; double react, lapseP, aimErr, kp, kd, amax, jitter; bool embers; };
static const Skill SK_GOOD  = {"practised player", 0.33, 0.03, 1.0, 7.0, 4.2, 160, 4, true};
static const Skill SK_MID   = {"casual player",    0.50, 0.07, 1.6, 5.5, 3.3, 140, 6, true};
static const Skill SK_BEGIN = {"first-time player", 0.75, 0.14, 2.2, 4.0, 2.4, 120, 9, false};
struct LavaHands {
  Skill k; uint32_t shSeen = 0, erSeen = 0; double shDelay = 0, erDelay = 0, aim = 0, erAim = 0;
  double quickDraw() {
    double r = k.react * std::exp(simw::nrand(0.30));
    if (simw::frand() < k.lapseP) r += 0.8 + simw::frand() * 1.2;
    return r * 1000;
  }
  void tick() {
    using namespace lava;
    if (st != PLAY) return;
    uint32_t now = millis();
    if (sh == S_WARN && shSeen != shT0) { shSeen = shT0; shDelay = quickDraw(); aim = (simw::frand() * 2 - 1) * k.aimErr; }
    if (er == E_WARN && erSeen != erT0) { erSeen = erT0; erDelay = quickDraw(); erAim = (simw::frand() * 2 - 1) * k.aimErr; }
    double target = (gA + gB) / 2;
    bool going = (sh == S_WARN || sh == S_FLOW) && now - shT0 >= shDelay;
    if (going) {
      target = (nA + nB) / 2 + aim;
      // before the path opens, wait at the near edge of the old ground (a leap: go when it flows)
      if (sh == S_WARN) target = dir > 0 ? gB - 1.5 : gA + 1.5;
    } else if (sh == S_FLOW) target = ball.x;             // has not noticed yet: stays put
    if (er != E_IDLE && now - erT0 >= erDelay && target >= eA - 2.5 && target <= eB + 2.5 && sh != S_FLOW) {
      double left = eA - gA, right = gB - eB;
      target = (left > right ? (gA + eA) / 2 : (eB + gB) / 2) + erAim * 0.5;
    }
    if (k.embers && emberOn && sh == S_IDLE && er == E_IDLE && safeAt(emberP)) target = emberP;
    goTo(target);
  }
};

static void lavaGames(const Skill& k, int games, bool snaps) {
  bootCalibrated(8);
  player.kp = k.kp; player.kd = k.kd; player.amax = k.amax; player.jitter = k.jitter;
  check(openGame(1, SCR_LAVA), "Lava opens");
  run(600); if (snaps) snap("lava: intro card + start pad");
  std::vector<int> secs, waves, scores;
  static LavaHands hands; hands = LavaHands(); hands.k = k;
  for (int g = 0; g < games; g++) {
    level();
    check(runUntil([] { return lava::st == lava::COUNT; }, 6000), "Lava: holding still starts the countdown");
    if (snaps && g == 0) { run(900); snap("lava: countdown, lava fading in"); }
    check(runUntil([] { return lava::st == lava::PLAY; }, 5000), "Lava: play starts");
    lavaWatch.reset();
    perLoop = [] { lavaWatch.tick(); hands.tick(); };
    uint32_t t0 = millis(); int lastSh = 0, shots = 0;
    while (lava::st == lava::PLAY && millis() - t0 < 1200000) {
      oneLoop();
      if (snaps && g == 0) {
        using namespace lava;
        if (sh == S_WARN && lastSh != S_WARN && shots < 2) { run(500); snap(leap ? "lava: leap warning" : "lava: shift warning (green = next ground)"); shots++; }
        else if (sh == S_FLOW && lastSh != S_FLOW && shots < 4) { run(250); snap("lava: flow, the path is open"); shots++; }
        else if (er == E_WARN && shots >= 2 && shots < 6 && (millis() - erT0) > 900 && (millis() - erT0) < 960) { snap("lava: eruption bubbling"); shots++; }
        lastSh = sh;
      }
    }
    perLoop = nullptr;
    check(lava::st != lava::PLAY, "Lava: the round ends within 20 minutes");
    int s = (millis() - t0) / 1000;
    secs.push_back(s); waves.push_back(lava::wave);
    check(runUntil([] { return lava::st == lava::OVER; }, 4000), "Lava: results follow");
    scores.push_back(lava::score);
    if (snaps && g == 0) { run(300); snap("lava: results + again pad"); }
    // a ball left where it burned must not restart the game
    level(); run(4000);
    check(lava::st == lava::OVER, "Lava: a ball left alone does not restart the round");
    goTo(againPad.c);
    check(runUntil([] { return lava::st == lava::COUNT; }, 8000), "Lava: rolling onto the green pad starts again");
  }
  std::sort(secs.begin(), secs.end()); std::sort(waves.begin(), waves.end());
  int n = secs.size();
  printf("    Lava, %s (%d games): survived min %d s, lower quarter %d s, median %d s, upper quarter %d s, max %d s | wave median %d, max %d | best score %d\n",
         k.name, n, secs[0], secs[n / 4], secs[n / 2], secs[(3 * n) / 4], secs[n - 1], waves[n / 2], waves[n - 1], *std::max_element(scores.begin(), scores.end()));
  printf("    shifts %d (leaps %d, longest run one way %d), eruptions %d (%d under the ball), fastest flow %.1f LED/s (biggest step %.2f LED), longest shift %.1f LEDs, smallest piece %.1f, widest band %.1f\n",
         lavaWatch.shifts, lavaWatch.leaps, lavaWatch.maxSameDir, lavaWatch.erupts, lavaWatch.erUnderBall, lavaWatch.maxFlow, lavaWatch.maxJump, lavaWatch.maxShift, lavaWatch.minPiece, lavaWatch.maxBand);
  check(lavaWatch.maxFlow <= 25.5f, "Lava: flow never above 25 LEDs/s");
  check(lavaWatch.maxSameDir <= 3, "Lava: no long run of shifts one way");
}
static void sc_lava_good()     { lavaGames(SK_GOOD, 24, true); }
static void sc_lava_casual()   { lavaGames(SK_MID, 24, false); }
static void sc_lava_beginner() { lavaGames(SK_BEGIN, 24, false); }
static void sc_lava_idle() {
  // somebody who never moves the ball: no instant death, and no restart loop
  bootCalibrated(8);
  check(openGame(1, SCR_LAVA), "Lava opens");
  level();
  check(runUntil([] { return lava::st == lava::PLAY; }, 9000), "starts");
  lavaWatch.reset(); perLoop = [] { lavaWatch.tick(); };
  uint32_t t0 = millis();
  runUntil([] { return lava::st != lava::PLAY; }, 120000);
  perLoop = nullptr;
  printf("    a ball nobody moves lasts %.1f s\n", (millis() - t0) / 1000.0);
  check(millis() - t0 >= 6000, "an unmoved ball still lasts 6 s or more (7.5.3: about 4.5 s, all in lava)");
}

// ================================================================= MUSIC
static double laneCenter(int k) { int a, b; itemLeds(k, music::nLane, a, b); if (k < music::nLane - 1) b--; return (a + b) / 2.0; }
static bool openMusic(int mode, int song) {
  if (!openGame(2, SCR_MUSIC)) return false;
  if (!pick(mode, 4, [] { return music::st == music::M_SONG; })) return false;
  if (song < 4) return pick(song, 6, [] { return music::st == music::M_INTRO; });
  if (!pick(4, 6, [] { return music::songPage == 1; })) return false;         // More Songs
  run(1300);
  return pick(song - 4, 3, [] { return music::st == music::M_INTRO; });
}
static void sc_music_along() {
  bootCalibrated(21);
  for (int song = 0; song < music::NSONG; song++) {
    if (song) { place(21); runUntil([] { return scr == SCR_MENU && present; }, 3000); }
    check(openMusic(0, song), "Play Along opens");
    run(400); if (song == 2) snap("music: mode card, keys lighting up");
    check(runUntil([] { return music::st == music::M_ALONG; }, 6000), "starts");
    if (song == 2) { run(300); snap("music: Play Along, waiting on the bright key"); }
    perLoop = [] { if (music::st == music::M_ALONG && music::idx < music::SONGS[music::songI].len) goTo(laneCenter(music::laneOf(music::SONGS[music::songI].n[music::idx].s))); };
    int shot = 0;
    bool done = runUntil([&] { if (song == 2 && music::idx == 9 && !shot) { shot = 1; snap("music: Play Along mid-song"); } return music::st == music::M_ENCORE; }, 240000);
    perLoop = nullptr;
    check(done, "the song can be finished");
    printf("    Play Along %-15s %2d lanes, %2d notes: time %5.1f s, par %5.1f s, %d star(s)\n", music::SONGS[song].name, music::nLane, music::SONGS[song].len, music::timeT / 10.0, music::parT / 10.0, music::stars);
    check(music::stars >= 2, "a steady player earns 2 stars or more");
    if (song == 2) { run(1500); snap("music: result during the encore"); }
    check(runUntil([] { return music::st == music::M_RESULT; }, 60000), "the encore ends in the result screen");
    if (song == 2) { run(300); snap("music: result + again pad"); }
    check(music::bestGet(0, song) == music::timeT, "the best time is saved for this song");
    lift(); check(runUntil([] { return scr == SCR_MENU; }, 6000), "lifting the ball leaves");
  }
}
static void sc_music_echo() {
  bootCalibrated(21);
  check(openMusic(1, 1), "Echo opens (Mary's Lamb)");
  check(runUntil([] { return music::st == music::M_ECHO_DEMO; }, 6000), "the demo plays");
  run(900); snap("music: Echo, watch");
  int shot = 0;
  perLoop = [] { if (music::st == music::M_ECHO_IN) goTo(laneCenter(music::laneOf(music::SONGS[music::songI].n[music::ePos].s))); };
  bool done = runUntil([&] { if (music::st == music::M_ECHO_IN && music::eLen == 4 && !shot) { shot = 1; run(200); snap("music: Echo, your turn"); } return music::st == music::M_RESULT; }, 400000);
  perLoop = nullptr;
  check(done, "Echo can be played to the end");
  printf("    Echo: copied %d of %d, strikes %d\n", music::eDone, music::eN, music::strikes);
  check(music::eDone == music::eN && music::strikes == 0, "a player with a perfect memory copies all 16 notes with no strike");
  run(300); snap("music: Echo result");
  // now get it wrong on purpose
  goTo(againPad.c);
  check(runUntil([] { return music::st == music::M_ECHO_DEMO; }, 8000), "again");
  check(runUntil([] { return music::st == music::M_ECHO_IN; }, 8000), "your turn");
  int wrong = (music::laneOf(music::SONGS[1].n[0].s) + 2) % music::nLane;
  goTo(laneCenter(wrong));
  check(runUntil([] { return music::st == music::M_ECHO_MISS; }, 8000), "settling on a wrong key is a strike");
  run(700); snap("music: Echo, not quite");
  check(music::strikes == 1, "one strike");
  // staying still is never wrong
  check(runUntil([] { return music::st == music::M_ECHO_IN; }, 8000), "your turn again");
  level(); int before = music::strikes; run(6000);
  check(music::strikes == before, "resting where you are is not a strike");
}
static void sc_music_rhythm() {
  bootCalibrated(21);
  check(openMusic(2, 0), "Rhythm opens (Hot Cross Buns)");
  check(runUntil([] { return music::st == music::M_RHYTHM_COUNT; }, 6000), "count-in");
  run(600); snap("music: Rhythm count-in");
  int shot = 0;
  perLoop = [] {
    using namespace music;
    if (st == M_RHYTHM && rI >= 0) {                      // head for the next key once this one has sounded for a moment
      const Song& S = SONGS[songI]; int k = rI;
      if (hit && rI + 1 < S.len && millis() - noteStart > (noteEnd - noteStart) / 2) k = rI + 1;
      goTo(laneCenter(laneOf(S.n[k].s)));
    } else if (st == M_RHYTHM_COUNT) goTo(laneCenter(laneOf(SONGS[songI].n[0].s)));
  };
  bool done = runUntil([&] { if (music::st == music::M_RHYTHM && music::rI == 5 && !shot) { shot = 1; snap("music: Rhythm playing"); } return music::st == music::M_RESULT; }, 120000);
  perLoop = nullptr;
  check(done, "Rhythm finishes");
  int pct = 100 * music::hits / music::SONGS[0].len;
  printf("    Rhythm (slowest speed): in tune %d%% (%d of %d)\n", pct, music::hits, music::SONGS[0].len);
  check(pct >= 70, "a steady player is in tune for 70 % or more at the starting speed");
  run(300); snap("music: Rhythm result");
  // a player who never moves still hears the whole song and gets a result
  goTo(againPad.c);
  check(runUntil([] { return music::st == music::M_RHYTHM; }, 12000), "again, one speed up");
  level();
  check(runUntil([] { return music::st == music::M_RESULT; }, 120000), "the song plays through with nobody playing");
}

// ================================================================= CONFIRM / RESET SCORES
static void confirmReader() {                             // somebody who reads the screen
  using namespace confirm;
  if (scr != SCR_CONFIRM) return;
  if (st == ASK) goTo(yesC);
  else if (st == READ) { for (int i = 0; i < 4; i++) if (lightOn[i] && lightCol[i] == order[step]) goTo(lightC[i]); }
}
static void sc_reset_scores() {
  bootCalibrated(30);
  saveBestScore("lava2", 77); saveBestScore("summit", 20); music::bestPut(0, 2, 411);
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return scr == SCR_TOOLS; }), "Tools");
  check(pick(4, 6, [] { return scr == SCR_RESET; }), "Reset Scores");
  run(1400); snap("reset: which game");
  check(pick(1, 6, [] { return scr == SCR_CONFIRM; }), "Lava -> the guard");
  run(500); snap("reset: are you sure (YES is the red zone)");
  perLoop = confirmReader;
  check(runUntil([] { return confirm::st == confirm::READ; }, 12000), "holding on red goes on to the reading check");
  run(500); snap("reset: the reading check");
  runUntil([] { return confirm::step == 1; }, 9000); run(300); snap("reset: first color done (struck through)");
  check(runUntil([] { return confirm::st == confirm::RESULT; }, 25000), "three right holds finish it");
  perLoop = nullptr;
  snap("reset: done");
  check(confirm::didIt && bestScore("lava2", 0) == 0, "Lava's best is gone");
  check(bestScore("summit", 99) == 20 && music::bestGet(0, 2) == 411, "the other games' scores are untouched");
  check(runUntil([] { return scr == SCR_TOOLS; }, 4000), "back in Tools");
  // "no": roll to an end
  check(pick(4, 6, [] { return scr == SCR_RESET; }), "Reset Scores again");
  check((pick(4, 6, [] { return resetPage == 1; }) && (run(1300), pick(0, 4, [] { return scr == SCR_CONFIRM; }))), "Music (on the second page) -> the guard");
  tilt(80);
  check(runUntil([] { return confirm::st == confirm::RESULT; }, 9000) && !confirm::didIt, "rolling to an end cancels");
  snap("reset: cancelled");
  check(music::bestGet(0, 2) == 411, "nothing was reset");
  // a wrong colour cancels
  runUntil([] { return scr == SCR_TOOLS; }, 4000);
  check(pick(4, 6, [] { return scr == SCR_RESET; }), "Reset Scores a third time");
  check(pick(3, 6, [] { return scr == SCR_CONFIRM; }), "Summit Putt -> the guard");
  run(200); goTo(confirm::yesC);
  check(runUntil([] { return confirm::st == confirm::READ; }, 12000), "to the reading check");
  { using namespace confirm; for (int i = 0; i < 4; i++) if (lightCol[i] != order[0]) { goTo(lightC[i]); break; } }
  check(runUntil([] { return confirm::st == confirm::RESULT; }, 9000) && !confirm::didIt, "holding on a wrong color cancels");
  check(bestScore("summit", 99) == 20, "and nothing was reset");
}
// A child who can't read, tilting the rig about: how often does the guard give way?
static void sc_reset_kid() {
  bootCalibrated(21);
  int trials = 400, passedAsk = 0, resets = 0, cancels = 0;
  for (int t = 0; t < trials; t++) {
    saveBestScore("lava2", 50);
    place(2 + simw::frand() * 38);
    confirm::ask(confirm::A_RESET, 1, "RESET SCORES?", "Lava", true, SCR_TOOLS);
    uint64_t next = 0; bool sawRead = false;
    uint64_t end = simw::us + 70ull * 1000000;
    while (scr == SCR_CONFIRM && simw::us < end) {
      if (simw::us >= next) {                             // a new random tilt every 0.3-1.6 s; sometimes level
        double r = simw::frand();
        tilt(r < 0.25 ? 0 : (simw::frand() * 240 - 120));
        next = simw::us + (uint64_t)((0.3 + simw::frand() * 1.3) * 1e6);
      }
      oneLoop();
      if (confirm::st == confirm::READ) sawRead = true;
    }
    if (sawRead) passedAsk++;
    if (bestScore("lava2", 0) == 0) resets++; else cancels++;
    run(50);
  }
  printf("    random tilting, %d tries: got past 'are you sure' %d times, reset the score %d times\n", trials, passedAsk, resets);
  check(resets == 0, "random tilting never resets a score");
  // the rig left lying still: times out, nothing reset
  saveBestScore("lava2", 50); place(20); level();
  confirm::ask(confirm::A_RESET, 1, "RESET SCORES?", "Lava", true, SCR_TOOLS);
  runUntil([] { return scr != SCR_CONFIRM; }, 30000);
  check(bestScore("lava2", 0) == 50, "left alone, the guard times out and nothing is reset");
}

// ================================================================= POWER
static int litNow() { uint8_t* px = strip.getPixels(); int n = 0; for (int i = 0; i < 43; i++) if (px[i*3] | px[i*3+1] | px[i*3+2]) n++; return n; }
static void sc_charge_screen() {
  simw::usb = true; simw::chg = true; simw::vbat = 3.92;
  bootCalibrated(21, false);
  // v9.0.0: on USB with a battery and no ball, the charge screen comes up within a few seconds
  bool slept = false;
  try { check(runUntil([] { return scr == SCR_CHARGE; }, 5000), "on USB with no ball the charge screen shows within 5 s"); }
  catch (simw::Sleep&) { slept = true; }
  check(!slept, "it does not go to sleep on USB");
  run(1500); snap("charging (live)");
  check(chargeScreen::live && simw::busLive && simw::oledContrast == OLED_CONTRAST, "live: bus on, OLED at full contrast");
  check(drew("CHARGING") && drew("place the ball to play"), "it says CHARGING and how to play");
  { int lit = litNow(); printf("    live gauge: %d LEDs lit at about %d%%, %.2f A\n", lit, battery::pctShown(), battery::iLed);
    check(lit >= 10 && lit <= 43, "the strips show the level as a gauge"); check(battery::iLed < 0.35f, "the gauge draws little current"); }
  run(700); snap("charging (live), a moment later");
  printf("    shown while charging at %.2f V: about %d%% (plain reading %d%%)\n", simw::vbat, battery::pctShown(), battery::pct);
  check(battery::pctShown() < battery::pct, "the level shown while charging is below the raw reading");
  // the ball brings the normal OS straight back; lifting it brings the charge screen back
  place(12);
  check(runUntil([] { return scr == SCR_MENU; }, 1500), "placing the ball leaves the charge screen");
  run(500); snap("menu after the ball is placed");
  lift();
  check(runUntil([] { return scr == SCR_CHARGE; }, 4000), "lifting the ball brings it back");
  // after 3 minutes: the dim screen, bus off
  check(runUntil([] { return !chargeScreen::live; }, 4 * 60 * 1000), "after 3 minutes it goes to rest");
  run(1500); snap("charging (rest)");
  check(!simw::busLive, "rest: the 5 V bus is off");
  check(simw::oledOn && simw::oledContrast < 100, "rest: the OLED is on, dimmed");
  simw::vbat = 4.19; run(60000); snap("charging, nearly full");
  check(battery::pctShown() <= 99, "never 100 % while the charger is still working");
  simw::chg = false; run(8000); snap("charged");
  simw::chgFault = true; run(9000); snap("charger fault");
  check(chargeScreen::fault, "a blinking CHG line is shown as a fault");
  simw::chgFault = false; simw::chg = true;
  // picking it up shows the live screen again
  simw::accel[0] = 5000;
  check(runUntil([] { return chargeScreen::live; }, 3000) && scr == SCR_CHARGE, "picking the device up shows the live screen again");
  check(simw::busLive && simw::oledContrast == OLED_CONTRAST, "bus on, OLED back to normal");
  simw::accel[0] = 0;
  // unplugged while live: somebody is here, so the menu (not sleep)
  simw::usb = false; simw::chg = false;
  bool s1 = false;
  try { check(runUntil([] { return scr == SCR_MENU; }, 3000), "unplugging USB while live returns to the menu"); } catch (simw::Sleep&) { s1 = true; }
  check(!s1, "and does not sleep at once");
  // plugged in again, left alone until rest, then unplugged: the normal sleep
  simw::usb = true; simw::chg = true;
  check(runUntil([] { return scr == SCR_CHARGE; }, 5000), "plugged in again: charge screen again");
  check(runUntil([] { return !chargeScreen::live; }, 4 * 60 * 1000), "rest again");
  simw::usb = false; simw::chg = false;
  bool s2 = false;
  try { run(3000); } catch (simw::Sleep& s) { s2 = s.motionWake; }
  check(s2, "unplugging USB from the resting charge screen goes to the normal (motion-wake) sleep");
}
static void sc_charge_full_sleep() {
  simw::usb = true; simw::chg = false; simw::vbat = 4.19;
  bootCalibrated(21, false);
  check(runUntil([] { return scr == SCR_CHARGE; }, 6 * 60 * 1000), "charge screen");
  bool slept = false; uint32_t t0 = millis();
  try { run(40 * 60 * 1000); } catch (simw::Sleep&) { slept = true; }
  printf("    fully charged: screen stayed on %.0f minutes, then slept\n", (millis() - t0) / 60000.0);
  check(slept && millis() - t0 >= 29 * 60 * 1000, "30 minutes after the charge finishes the screen goes off (sleep)");
}
static void sc_usb_wake() {
  simw::usb = true; simw::chg = true; simw::vbat = 3.6;
  nvsLoad(NVS_CAL);
  boot(ESP_SLEEP_WAKEUP_EXT1);
  run(1500);
  check(scr == SCR_CHARGE, "woken by USB being plugged in: straight to the charge screen");
  snap("charge screen after USB wake");
}
static void sc_idle_sleep() {
  bootCalibrated(21, false);
  bool slept = false; uint32_t t0 = millis();
  try { run(6 * 60 * 1000); } catch (simw::Sleep& s) { slept = s.motionWake; }
  printf("    on battery, no ball: slept after %.1f minutes\n", (millis() - t0) / 60000.0);
  check(slept && millis() - t0 >= 299000 && millis() - t0 <= 305000, "on battery the 5-minute idle sleep is unchanged");
}
static void sc_no_imu() {
  simw::imuFitted = false; simw::usb = true; simw::chg = true;
  bootCalibrated(21, false);
  check(runUntil([] { return scr == SCR_CHARGE; }, 6 * 60 * 1000), "no IMU, on USB: the charge screen still comes");
  simw::usb = false; simw::chg = false;
  bool slept = false; try { run(4000); } catch (simw::Sleep&) { slept = true; }
  check(!slept && scr == SCR_MENU, "no IMU: unplugging returns to the menu (it could never wake from sleep)");
}

// ================================================================= THE OTHER GAMES
static void sc_chase() {
  bootCalibrated(21);
  lumenChase::high = 14;
  check(openGame(0, SCR_CHASE), "Lumen Chase opens");
  run(500); snap("chase: title");
  uint32_t t0 = millis();
  check(runUntil([] { return lumenChase::st == lumenChase::COUNTDOWN; }, 5000), "hold starts it");
  check(millis() - t0 >= 1400, "the title is on screen at least 1.5 s before the countdown");
  perLoop = [] { if (lumenChase::st == lumenChase::PLAY) goTo(lumenChase::zoneC); };
  check(runUntil([] { return lumenChase::st == lumenChase::PLAY; }, 5000), "play");
  run(9000); snap("chase: playing");
  check(runUntil([] { return lumenChase::st == lumenChase::GAMEOVER; }, 80000), "70 s game ends");
  perLoop = nullptr;
  run(500); snap("chase: game over");
  printf("    Lumen Chase: scored %d\n", lumenChase::score);
  check(lumenChase::score >= 15, "a steady player scores");
}
static void sc_summit() {
  bootCalibrated(28);
  check(openGame(3, SCR_SUMMIT), "Summit Putt opens");
  run(600); snap("summit: card");
  check(runUntil([] { return summitPutt::st == summitPutt::HOLE; }, 5000), "first hole");
  check(std::fabs(summitPutt::pin - ballPos) >= 7.5f, "the first green is not under the ball");
  run(300);
  perLoop = [] { if (summitPutt::st == summitPutt::HOLE) goTo(summitPutt::pin); };
  run(2500); snap("summit: playing");
  check(runUntil([] { return summitPutt::st == summitPutt::DONE; }, 120000), "nine holes can be finished");
  perLoop = nullptr;
  snap("summit: round done");
  printf("    Summit Putt: %d strokes (par 18), smallest green +/-%.2f LED\n", summitPutt::totalStrokes, summitPutt::tol);
  check(summitPutt::tol >= 1.49f, "the green never shrinks below 3 LEDs");
}
static void sc_tracer() {
  bootCalibrated(21);
  check(openGame(4, SCR_TRACER), "Tracer opens");
  run(1300); snap("tracer: mode");
  check(pick(0, 3, [] { return tracer::st == tracer::INTRO; }), "Co-op");
  run(500); snap("tracer: card");
  check(runUntil([] { return tracer::st == tracer::RECORD; }, 9000), "recording");
  static double wp = 30; static uint64_t nextWp = 0;
  perLoop = [] { if (tracer::st == tracer::RECORD && simw::us >= nextWp) { wp = 4 + simw::frand() * 34; nextWp = simw::us + 1800000; goTo(wp); } };
  run(5000); snap("tracer: leader recording");
  check(runUntil([] { return tracer::st == tracer::HANDOFF; }, 25000), "hand-over");
  perLoop = nullptr;
  run(300); snap("tracer: pass the rig");
  // the hand-over takes a while with the ball lifted: the game must wait
  lift(); run(9000);
  check(scr == SCR_TRACER && tracer::st == tracer::HANDOFF, "9 s with the ball off during the hand-over does not end the game");
  place(35); goTo(tracer::ghostAt(0));
  check(runUntil([] { return tracer::st == tracer::FOLLOWIN; }, 9000), "the follower's ball on the blue light starts the chase");
  check(std::fabs(ballPos - tracer::ghostAt(0)) <= 2.6f, "the chase starts with the ball at the ghost");
  perLoop = [] { if (tracer::st == tracer::PLAYBACK) { int i = (millis() - tracer::t0) / 50 + 6; if (i > 399) i = 399; goTo(tracer::ghostAt(i)); } };
  check(runUntil([] { return tracer::st == tracer::PLAYBACK; }, 6000), "playback");
  run(6000); snap("tracer: following");
  check(runUntil([] { return tracer::st == tracer::RESULT; }, 25000), "result");
  perLoop = nullptr;
  snap("tracer: co-op result");
  printf("    Tracer co-op: team %d, in sync %d%%\n", (int)tracer::teamPts, tracer::nErr ? 100 * tracer::nLock / tracer::nErr : 0);
  check(runUntil([] { return scr == SCR_GAMES; }, 9000), "back to Games");
}
static void sc_tracer_versus() {
  bootCalibrated(21);
  check(openGame(4, SCR_TRACER), "Tracer opens");
  check(pick(1, 3, [] { return tracer::st == tracer::INTRO; }), "Versus");
  run(600); snap("tracer versus: card");
  check(runUntil([] { return tracer::st == tracer::RECORD; }, 9000), "recording");
  static double wp = 30; static uint64_t nextWp = 0;
  perLoop = [] { if (tracer::st == tracer::RECORD && simw::us >= nextWp) { wp = 4 + simw::frand() * 34; nextWp = simw::us + 900000; goTo(wp); } };   // a leader trying to shake the follower
  check(runUntil([] { return tracer::st == tracer::HANDOFF; }, 25000), "hand-over");
  perLoop = nullptr;
  goTo(tracer::ghostAt(0));
  check(runUntil([] { return tracer::st == tracer::PLAYBACK; }, 12000), "the chase starts");
  perLoop = [] { if (tracer::st == tracer::PLAYBACK) { int i = (millis() - tracer::t0) / 50; if (i > 399) i = 399; goTo(tracer::ghostAt(i)); } };
  run(5000); snap("tracer versus: following");
  check(runUntil([] { return tracer::st == tracer::RESULT; }, 25000), "result");
  perLoop = nullptr;
  snap("tracer versus: result");
  check(runUntil([] { return scr == SCR_GAMES; }, 9000), "back to Games");
  // a leader who does not move at all
  goTo(segCenter(1, N_GAMES2)); check(gamesPage == 1 && runUntil([] { return scr == SCR_TRACER; }, 9000), "Tracer again (the game came back to More Games)");
  check(pick(1, 3, [] { return tracer::st == tracer::INTRO; }), "Versus");
  level();
  runUntil([] { return tracer::st == tracer::HANDOFF || scr != SCR_TRACER; }, 40000);
  run(1500); snap("tracer versus: leader never moved");
}
static void sc_quickdraw() {
  bootCalibrated(21);
  check(openGame(5, SCR_DRAW), "Quick Draw opens");
  run(600); snap("quick draw: card");
  perLoop = [] {
    using namespace quickDraw;
    if (st == PROMPT || st == ARM) goTo(21); else if (st == FIRE) goTo(target);
  };
  check(runUntil([] { return quickDraw::st == quickDraw::PROMPT; }, 5000), "prompt");
  run(400); snap("quick draw: player 1 prompt");
  check(runUntil([] { return quickDraw::st == quickDraw::ARM; }, 6000), "armed"); snap("quick draw: steady");
  check(runUntil([] { return quickDraw::st == quickDraw::FIRE; }, 6000), "fire"); run(150); snap("quick draw: fire");
  check(runUntil([] { return quickDraw::st == quickDraw::RESULT; }, 7000), "result"); snap("quick draw: hit");
  check(runUntil([] { return quickDraw::st == quickDraw::OVER; }, 120000), "ten shots finish");
  perLoop = nullptr;
  snap("quick draw: final");
  check(runUntil([] { return scr == SCR_GAMES; }, 9000), "back to Games");
}
static void sc_rainbow_railcheck() {
  bootCalibrated(21);
  check((pick(0, 4, [] { return scr == SCR_GAMES; }) && pick(4, N_GAMES, [] { return gamesPage == 1; }) && (run(1300), pick(3, N_GAMES2, [] { return scr == SCR_RAINBOW; }))), "Rainbow Play opens");
  run(800); snap("rainbow play");
  goTo(10); run(1500);
  { uint8_t* px = strip.getPixels(); int best = 0, bi = -1; for (int i = 0; i < 43; i++) { int v = px[i*3] + px[i*3+1] + px[i*3+2]; if (v > best) { best = v; bi = i; } }
    printf("    Rainbow Play: ball at %.2f, brightest LED %d\n", ball.x, bi);
    check(std::abs(bi - (int)std::lround(ball.x)) <= 0, "the glow is centred on the ball (tally #4)"); }
  lift(); check(runUntil([] { return scr == SCR_MENU; }, 6000), "lift to leave");
  // Rail Check from Tools
  place(30); runUntil([] { return present && scr == SCR_MENU; }, 2000);
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return scr == SCR_TOOLS; }), "Tools");
  check(pick(1, 6, [] { return scr == SCR_RAILCHECK; }), "Rail Check");
  run(800); snap("rail check: intro");
  perLoop = [] {
    using namespace railCheck;
    if (st == ALIGN || st == COUNT) goTo(startP()); else if (st == PASS) goTo(pacer + (fwd ? 2.0 : -2.0));
  };
  check(runUntil([] { return railCheck::st == railCheck::PASS; }, 9000), "first pass");
  run(2500); snap("rail check: following the pacer");
  check(runUntil([] { return railCheck::st == railCheck::RESULT; }, 90000), "four passes finish");
  perLoop = nullptr;
  snap("rail check: result");
  check(runUntil([] { return scr == SCR_TOOLS; }, 17000), "Rail Check returns to Tools");
}

// ================================================================= SETTINGS
static int litPixels() { uint8_t* px = strip.getPixels(); int n = 0; for (int i = 0; i < 43; i++) if (px[i*3] | px[i*3+1] | px[i*3+2]) n++; return n; }
static void sc_settings() {
  bootCalibrated(30);
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings");
  check(pick(SET_BRIGHT, SET_N, [] { return scr == SCR_BRIGHT; }), "Brightness");
  for (int i = 0; i < 6; i++) {
    goTo(segCenter(i, 6)); run(1500);
    uint8_t* px = strip.getPixels(); int a, b; itemLeds(i, 6, a, b);
    int hov = 0, oth = 0;                                  // the brightest channel on the hovered item, and on the others
    for (int k = 0; k < 43; k++) for (int ch = 0; ch < 3; ch++) { int v = px[k * 3 + ch]; if (k >= a && k <= b) { if (v > hov) hov = v; } else if (v > oth) oth = v; }
    printf("    brightness %-8s (%3d): %2d of 43 LEDs lit; hovered item level %d, other items level %d (of 255)\n", BR_ITEMS[i], strip.getBrightness(), litPixels(), hov, oth);
    check(litPixels() == 43, "every menu segment is visible at this brightness");
    check(hov >= 2 * oth && hov >= oth + 2, "the hovered item stands out from the others");
    if (i == 0) snap("brightness: Night");
    goTo(segCenter(i, 6) + 1.3); run(200);
  }
  check(pick(0, 6, [] { return scr == SCR_SETTINGS; }), "pick Night");
  check(settings.brightness == 10, "Night = 10 is saved");
  run(1300); snap("settings at Night brightness");
  check(litPixels() == 43, "the menu is still fully drawn at Night");
  check(pick(SET_VOLUME, SET_N, [] { return scr == SCR_VOLUME; }), "Volume");
#if !HAS_SPEAKER
  for (int i = 0; i < 5; i++) {
    goTo(segCenter(i, 5)); run(900);
    simw::buzzer.duty = -1; goTo(segCenter(i, 5) + 0.3);
    // hover again from a neighbour to hear the preview
    goTo(segCenter(i == 0 ? 1 : i - 1, 5)); run(1100); int dOther = 0; (void)dOther;
    uint32_t seenDuty = 0; goTo(segCenter(i, 5));
    runUntil([&] { if (simw::buzzer.duty > (int)seenDuty) seenDuty = simw::buzzer.duty; return ls.hover == i && ls.dwellT0 && millis() - ls.dwellT0 > 400; }, 4000);
    printf("    volume %-8s: buzzer pulse width %u / 1024\n", VOL_ITEMS[i], seenDuty);
    check(seenDuty == BUZZ_DUTY[i], "hovering a volume step plays it at that step");
    goTo(segCenter(i, 5) + 1.5); run(150);
  }
#endif
  check(pick(1, 5, [] { return scr == SCR_SETTINGS; }), "pick Whisper");
  check(settings.volume == 1, "Whisper is saved");
  // name entry: type A, 7, then DONE
  check((pick(SET_DEVICE, SET_N, [] { return scr == SCR_DEVICE; }) && (run(1300), pick(0, 3, [] { return scr == SCR_NAME; }))), "Device Name");
  run(1300); snap("device name menu");
  check(pick(1, 4, [] { return scr == SCR_NAMETYPE; }), "Type Custom");
  run(1500); snap("name entry: groups");
  check(nameType('A') && !strcmp(textEntry::buf, "A"), "A");
  snap("name entry: after A");
  check(nameType('7') && !strcmp(textEntry::buf, "A7"), "7 (on the second page)");
  check(nameType(' ') && !strcmp(textEntry::buf, "A7 "), "space");
  check(nameType('N') && !strcmp(textEntry::buf, "A7 N"), "N");
  check(pick(4, 6, [] { return textEntry::page == 1; }), "More: the second page"); run(1300);
  snap("name entry: second page");
  check(pick(4, 6, [] { return strlen(textEntry::buf) == 3; }), "DELETE removes one"); run(1300);
  check(pick(5, 6, [] { return textEntry::page == 0; }), "< Back: the first page"); run(1300);
  snap("name entry: A7 + space");
  check(nameDone([] { return scr == SCR_DEVICE; }), "DONE goes back to Device");
  check(!strcmp(settings.name, "A7 "), "the typed name is saved");
  run(1300); check(pick(2, 3, [] { return scr == SCR_SETTINGS; }), "< Back to Settings");
  // update check with a newer release that fails to download
  simw::wifiUp = true; simw::manifest = manifestFor("v99.9.0");      // a release newer than this firmware
  simw::fwResult = "not a TiltRail file";                          // ...whose file fails its signature check
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE && upd::phase == 1; }), "Check Update finds a newer release");
  check(simw::lastUrl.find("/releases/latest/download/manifest.json") != std::string::npos, "it read the manifest of the latest release");
  run(1300); snap("update: found, install?");
  check(pick(0, 2, [] { return upd::phase == 9; }), "Install (the file is refused)");
  snap("update failed message");
  check(drew("UPDATE FAILED") && drew("not a TiltRail file"), "a file with a bad signature is refused, and the screen says why");
  check(simw::lastFwUrl.find(std::string("/releases/download/v99.9.0/tiltrail-") + FW_DEVICE + ".bin") != std::string::npos, "it asked for this device's own file, from that release");
  check(runUntil([] { return scr == SCR_ONLINE; }, 5000), "returns to Online by itself");
  simw::manifest = manifestFor(std::string(FW_VERSION).substr(0, std::string(FW_VERSION).find(' ')).c_str());   // the same version as this firmware
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE; }), "Check Update again"); run(300); snap("update: up to date");
  check(drew("UP TO DATE"), "the same version is reported as up to date");
  runUntil([] { return scr == SCR_ONLINE; }, 5000);
  simw::manifest = manifestFor("v8.0.0");                 // an older release is never offered
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE; }), "Check Update a third time"); run(300);
  check(upd::phase != 1, "an older release is not offered");
  runUntil([] { return scr == SCR_ONLINE; }, 5000);
  simw::manifest = "404";                                 // a repository with no release yet
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE; }), "Check Update with nothing published"); run(300); snap("update: nothing published");
  check(drew("NO UPDATE YET") && upd::phase == 9, "no release is reported as NO UPDATE YET, not as a failure");
  runUntil([] { return scr == SCR_ONLINE; }, 5000);
  simw::manifest = manifestFor("v99.9.0", "v8.0.0", false);           // a release with no file for this device
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE; }), "Check Update, release without this device"); run(300);
  check(drew("NOT FOR THIS RIG") && upd::phase == 9, "a release with no file for this device is not offered");
  runUntil([] { return scr == SCR_ONLINE; }, 5000);
  simw::manifest = manifestFor("v99.9.0", "v99.0.0");                 // a release that needs a newer version first
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE; }), "Check Update, release with a minimum version"); run(300);
  check(drew("UPDATE BY USB") && upd::phase == 9, "a release that needs a newer starting version asks for USB");
  runUntil([] { return scr == SCR_ONLINE; }, 5000);
  simw::manifest = "{ \"version\": \"v99.9.0\", \"" + std::string(FW_DEVICE) + "\": { \"file\": \"../x.bin\", \"size\": 5, \"sha256\": \"zz\", \"sig\": \"\" } }";
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE; }), "Check Update, damaged manifest"); run(300);
  check(drew("CHECK FAILED") && upd::phase == 9, "a manifest that is not right is refused");
  runUntil([] { return scr == SCR_ONLINE; }, 5000);
  // a good release on a nearly flat battery, off USB: not started
  simw::manifest = manifestFor("v99.9.0"); simw::fwResult = nullptr; simw::vbat = 3.42; battery::vFilt = 0; run(1200);   // (vFilt 0: the battery filter starts again from the new reading)
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE && upd::phase == 1; }), "a good release is offered");
  check(pick(0, 2, [] { return upd::phase == 9; }), "Install on a low battery");
  check(drew("PLUG IN USB"), "a low battery off USB does not start an update");
  simw::vbat = 3.95; battery::vFilt = 0;
  runUntil([] { return scr == SCR_ONLINE; }, 5000);
  // the same release with power to spare: installed, and the device restarts
  check(openOnline(ONL_UPDATE, [] { return scr == SCR_UPDATE && upd::phase == 1; }), "offered again");
  { bool restarted = false; goTo(segCenter(0, 2));
    try { runUntil([] { return false; }, 9000); } catch (simw::Restart&) { restarted = true; }
    check(restarted && drew("UPDATED"), "a good, signed file is installed and the device restarts"); }
  // the new firmware runs on trial and is confirmed once it has run a while
  simw::fwTrial = true; simw::fwConfirmed = false; nvsLoad(NVS_CAL); place(21); boot();
  check(!simw::fwConfirmed, "a new firmware is not confirmed at once");
  lift();                                                 // (so the menu picks nothing while we wait)
  runUntil([] { return simw::fwConfirmed; }, 20000);
  check(simw::fwConfirmed && !simw::fwTrial && millis() - bootMs >= UPDATE_TRIAL_MS, "it is confirmed after its trial run");
  place(21); runUntil([] { return scr == SCR_MENU && present && !idleScenes::on; }, 3000);
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings after the update");
  // WiFi setup screen
  check(openOnline(ONL_WIFI, [] { return scr == SCR_WIFI; }), "WiFi Setup"); run(300); snap("wifi setup");
  lift(); check(runUntil([] { return scr == SCR_MENU; }, 6000), "lift to cancel");
}

// ================================================================= MENU BEHAVIOUR
// Wherever the ball rests, the item shown is the one whose LEDs are under the ball's centre
// (within the hysteresis band at a boundary).
static void sc_menu_agree() {
  bootCalibrated(21);
  check(pick(0, 4, [] { return scr == SCR_GAMES; }), "Games");
  int bad = 0, n = 0; double worst = 0;
  for (int wifiPassword = 0; wifiPassword < 2; wifiPassword++)
    for (double x = (wifiPassword ? 41.5 : 0.5); x >= 0.4 && x <= 41.6; x += (wifiPassword ? -0.7 : 0.7)) {
      place(x); menuDwellMs = 600000; run(700);            // (no picking while we look)
      int a, b, under = -1;
      for (int it = 0; it < N_GAMES; it++) { itemLeds(it, N_GAMES, a, b); if (std::lround(ball.x) >= a && std::lround(ball.x) <= b) under = it; }
      n++;
      if (ls.hover != under) {
        itemLeds(under, N_GAMES, a, b);
        double edge = std::min(std::fabs(ball.x - (a - 0.5)), std::fabs(ball.x - (b + 0.5)));   // how far inside its own segment
        if (edge > worst) worst = edge;
        if (edge > 1.45) bad++;
      }
    }
  printf("    %d resting places in the games menu: the item shown differs from the lit segment only within %.2f LED of a boundary\n", n, worst);
  check(bad == 0, "the item shown is the one lit under the ball, except within 1.5 LEDs of a boundary (hysteresis + one LED of rounding)");
}
static void sc_menu_grace() {
  bootCalibrated(21);
  // a menu that opens under a resting ball must not pick that item at the old 2.5 s
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings (the ball now rests over an item)");
  level(); uint32_t t0 = millis();
  runUntil([] { return scr != SCR_SETTINGS; }, 10000);
  printf("    unmoved ball: the item under it was picked after %.1f s (7.5.3: 2.5 s)\n", (millis() - t0) / 1000.0);
  check(millis() - t0 >= MENU_GRACE_MS + MENU_DWELL_MS - 100, "a ball nobody moved waits the extra grace before its dwell");
  // moving the ball first gives the normal dwell
  lift(); runUntil([] { return scr == SCR_MENU; }, 6000); place(21); run(300);
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings again");
  goTo(segCenter(1, SET_N)); runUntil([] { return ls.hover == 1; }, 3000); t0 = millis();
  runUntil([] { return scr == SCR_VOLUME; }, 6000);
  printf("    after moving to an item: picked in %.1f s\n", (millis() - t0) / 1000.0);
  check(millis() - t0 <= MENU_DWELL_MS + 400, "a deliberate move keeps the normal dwell");
}
static void sc_drift() {
  bootCalibrated(21);
  // the rails now read about 3 LEDs further left than the calibration says
  leftEnd -= 250;
  check((pick(0, 4, [] { return scr == SCR_GAMES; }) && pick(4, N_GAMES, [] { return gamesPage == 1; }) && (run(1300), pick(3, N_GAMES2, [] { return scr == SCR_RAINBOW; }))), "Rainbow Play");
  for (int k = 0; k < 3; k++) { tilt(-70); run(2500); goTo(20); run(2500); }
  printf("    ball at the left stop reads %.1f LEDs; counted %d times\n", countsToLeds(3987), offEndCount);
  check(offEndCount >= 3, "readings beyond the end stop are counted");
  lift(); check(runUntil([] { return scr == SCR_MENU; }, 6000), "back to the menu");
  place(21);
  check(runUntil([] { return scr == SCR_CONFIRM; }, 4000), "the main menu asks once whether to recalibrate");
  run(500); snap("recalibrate? prompt");
  tilt(70);
  check(runUntil([] { return scr == SCR_MENU; }, 9000), "no: back to the menu");
  goTo(21); run(600);
  check((pick(0, 4, [] { return scr == SCR_GAMES; }) && pick(4, N_GAMES, [] { return gamesPage == 1; }) && (run(1300), pick(3, N_GAMES2, [] { return scr == SCR_RAINBOW; }))), "Rainbow Play again");
  for (int k = 0; k < 3; k++) { tilt(-70); run(2500); goTo(20); run(2500); }
  lift(); runUntil([] { return scr == SCR_MENU; }, 6000);
  place(21); run(1500);
  check(scr == SCR_MENU, "and it does not ask again this session");
  // saying yes goes to Calibrate
  lift(); run(1500); askedToRecalibrate = false; place(21);
  check(runUntil([] { return scr == SCR_CONFIRM; }, 4000), "asked again (new session)");
  run(200); goTo(confirm::yesC);
  check(runUntil([] { return scr == SCR_CAL; }, 12000), "yes: Calibrate opens");
  check(!calibrate::forced, "as the optional kind");
  rails::apply();                                         // (the test moved calA by hand; put the saved one back)
  check(doCalibration(false), "saved");
  check(offEndCount == 0 && !askedToRecalibrate, "a saved calibration starts the drift watch again");
}
static void sc_text_stress() {
  // the longest name, the biggest numbers
  nvsLoad(NVS_CAL);
  simw::nvs["cfg"]["name"] = "PLASMA-WOMBAT-9";
  simw::nvs["lumen"]["high"] = "999";
  simw::nvs["scores"]["lava2"] = "9999"; simw::nvs["scores"]["tracer"] = "9999"; simw::nvs["scores"]["summit"] = "9";
  simw::usb = true; simw::chg = true; simw::vbat = 4.25; simw::wifiUp = true;
  place(40); boot();
  check(pick(3, 4, [] { return scr == SCR_ABOUT; }), "About"); run(1500); snap("about, long name");
  run(8000);
  lift(); runUntil([] { return scr == SCR_MENU; }, 6000); place(21); run(300);
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings");
  check((pick(SET_DEVICE, SET_N, [] { return scr == SCR_DEVICE; }) && (run(1300), pick(0, 3, [] { return scr == SCR_NAME; }))), "Device Name"); run(1500); snap("device name, long name");
  check(pick(1, 4, [] { return scr == SCR_NAMETYPE; }), "Type Custom");
  run(200); strcpy(textEntry::buf, "PLASMA-WOMBAT-9"); textEntry::len = 15; run(1500); snap("name entry, full buffer");
  check(nameType('K'), "a group and a letter can be picked with the name full");
  check(strlen(textEntry::buf) == 15, "a 16th letter is not added");
  run(1300); snap("name entry, after trying a 16th letter");
  lift(); runUntil([] { return scr == SCR_MENU; }, 6000);
  // result screens with big numbers
  lava::score = 12345; lava::best = 12345; lava::wave = 23; lava::newBest = false; lava::st = lava::BURN; lava::t0 = millis() - 1300; scr = SCR_LAVA; scrEntered = true;
  place(10); run(400); snap("lava result, big numbers");
  lava::st = lava::PLAY; lava::playT0 = millis() - 9999000; lava::embers = 99; lava::heat = 100; lava::wave = 23; lava::bannerUntil = 0; lava::lastOled = 0;
  lava::drawPlay(millis()); snap("lava play, big numbers");
  lava::bannerUntil = millis() + 1000; lava::drawPlay(millis()); snap("lava wave banner");
  showMessage("ROUND DONE", "123 strokes, par 18 (+105). best 99");
  showMessage("TEAM SCORE 9999", "together 100% of the time. best 9999");
  showMessage("LEADER WINS", "average gap 8.0 LEDs. under 3.0: follower wins");
  showMessage("PLAYER 2 WINS", "P1 25.0 s   P2 24.9 s. lowest time wins"); snap("quick draw result, long");
  showMessage("CHECK JUMPERS", "rail top reads 3150 mV (2800 max). see README R8/R9 table"); snap("jumper warning, long");
  showMessage("CHECK JUMPERS", "low end reads 149 mV (150 min). see README R8/R9 table");
  showMessage("SLEEPING", "battery empty - charge me"); snap("sleep message");
  showMessage("CAN'T SLEEP", "no IMU found to wake it");
  showMessage("UP TO DATE", "v8.0.0 G2 is current");
  showMessage("CHECK TRACK", "worst near LED 41. 39 LEDs flagged");
  showMessage("FOLLOW THE PACER", "pass 4 of 4: nice and steady"); snap("rail check pass text");
}

// ================================================================= CONSOLE, RESCUE, FUZZ
static void sc_console() {
  bootCalibrated(21);
  auto send = [](const char* s) { simw::serialLog.clear(); simw::serialIn += s; run(300); return simw::serialLog; };
  std::string h = send("h");
  check(h.find("C calibrate") != std::string::npos && h.find("X erase") != std::string::npos, "help lists the new commands");
  std::string c = send("c");
  check(c.find("slot 0") != std::string::npos && c.find("in use") != std::string::npos, "c prints the saved rails");
  printf("%s", c.c_str());
  send("C");
  check(scr == SCR_CAL && !calibrate::forced, "C starts Calibrate (optional kind)");
  lift(); check(runUntil([] { return scr == SCR_MENU; }, 7000), "lifting the ball leaves an optional Calibrate");
  check(rails::state == rails::ST_OK, "and the saved calibration is still in use");
  uint32_t tones = simw::toneChanges;
  std::string y = send("y"); run(4000);
  #if HAS_SPEAKER
  tones = 0; simw::toneChanges = 9;                       // the Pro plays through I2S, which the simulator does not count
#endif
  check(y.find("Music test scale") != std::string::npos && simw::toneChanges > tones + 3 && scr == SCR_MENU, "y plays the music scale and returns");
  check(send("U").find("update key self-test: PASS") != std::string::npos, "U runs the update key self-test");
  send("m3.90"); check(std::fabs(settings.batteryDivider * battery::vPin - 3.90f) < 0.02f, "m sets the VBAT calibration");
  send("k85");  check(std::fabs(settings.packMilliohms - 85) < 0.5f, "k sets the pack resistance");
  send("X");
  check(rails::used() == 0, "X erases every saved calibration");
  check(runUntil([] { return scr == SCR_CAL && calibrate::forced; }, 3000), "and Calibrate is then required");
  place(21);
  check(doCalibration(true), "calibrated again");
  bool slept = false;
  simw::serialIn += "S";
  try { run(3000); } catch (simw::Sleep&) { slept = true; }
  check(slept, "S goes to sleep");
}

static void sc_tap_rescue() {
  bootCalibrated(21);
  // ordinary handling at the main menu must not start Calibrate
  for (int k = 0; k < 3; k++) { lift(); run(700); place(10 + 8 * k); run(900); }
  check(scr != SCR_CAL, "three taps do nothing");
  lift(); run(9000); place(21); run(400);
  // five quick taps do
  for (int k = 0; k < 5 && scr != SCR_CAL; k++) { lift(); run(450); place(21); run(450); }
  check(scr == SCR_CAL && !calibrate::forced, "five taps in 8 s at the main menu open Calibrate");
  check(doCalibration(false), "and it can be finished from there");
  // a wildly wrong calibration can be escaped the same way (the menu itself may be unusable)
  leftEnd = 2300; rightEnd = 1900;                               // the whole rail now reads as a few LEDs
  lift(); run(1500); place(21); run(300);
  for (int k = 0; k < 5 && scr != SCR_CAL; k++) { lift(); run(450); place(21); run(450); }
  check(scr == SCR_CAL, "the taps work whatever the position reads");
}

// Random handling for hours: tilting, lifting, dropping, plugging USB in and out.
// Nothing may crash, draw text off the screen, or get stuck.
static void fuzz(int hours) {
  nvsLoad(NVS_CAL);
  place(21); boot();
  std::map<std::string, double> timeIn; int sleeps = 0, actions = 0; uint64_t stuckT0 = 0; double worstStuck = 0;
  uint64_t end = simw::us + (uint64_t)hours * 3600ull * 1000000ull, next = 0, lastUs = simw::us;
  while (simw::us < end) {
    if (simw::us >= next) {
      actions++;
      double r = simw::frand();
      double wait = simw::frand() < 0.08 ? 4 + simw::frand() * 70 : 0.15 + simw::frand() * 3.0;
      if (!ball.on) { if (r < 0.75) place(simw::frand() * 42); }
      else if (r < 0.20) tilt(simw::frand() * 320 - 160);
      else if (r < 0.30) level();
      else if (r < 0.45) goTo(simw::frand() * 42);
      else if (r < 0.90) { int n = 2 + (int)(simw::frand() * 7); goTo(segCenter((int)(simw::frand() * n), n)); wait = 3.0 + simw::frand() * 1.8; }   // like somebody using a menu
      else if (r < 0.98) lift();
      if (simw::frand() < 0.006) { level(); wait = 330; }                 // put down and left alone
      if (simw::frand() < 0.004) { lift(); wait = 400; }
      if (simw::frand() < 0.006) { simw::usb = !simw::usb; simw::chg = simw::usb && simw::frand() < 0.7; }
      if (simw::frand() < 0.01) simw::accel[0] = simw::frand() < 0.5 ? 4000 : 0;
      next = simw::us + (uint64_t)(wait * 1e6);
    }
    try { oneLoop(); }
    catch (simw::Sleep&) { sleeps++; simw::us += 2000000; simw::usb = simw::frand() < 0.3; simw::chg = simw::usb; place(simw::frand() * 42); boot(ESP_SLEEP_WAKEUP_EXT0); next = 0; }
    timeIn[scrName((uint8_t)scr)] += (simw::us - lastUs) / 1e6; lastUs = simw::us;
    // never stuck: with the ball off for 70 s the device is at the menu, charging, or asleep
    if (!ball.on) {
      if (!stuckT0) stuckT0 = simw::us;
      bool home = scr == SCR_MENU || scr == SCR_CHARGE || (scr == SCR_CAL && calibrate::forced);
      if (home) stuckT0 = simw::us;
      double s = (simw::us - stuckT0) / 1e6; if (s > worstStuck) worstStuck = s;
    } else stuckT0 = 0;
  }
  printf("    %d h of random handling: %d actions, %d sleeps, longest time away from the menu with the ball off %.0f s\n", hours, actions, sleeps, worstStuck);
  printf("    time per screen (s):");
  for (auto& t : timeIn) printf(" %s %.0f,", t.first.c_str(), t.second);
  printf("\n");
  printf("    flash writes by key:"); for (auto& kv : simw::nvsKeyWrites) printf(" %s %d,", kv.first.c_str(), kv.second); printf("\n");
  check(worstStuck <= 66, "with the ball off, every screen gives way to the menu within about a minute");
  check(timeIn.size() >= 16, "the random handling reached most screens");
}
static void sc_fuzz() { fuzz(8); }      // v8.1.0: 8 h (was 4): there are 24 screens now, and 4 h did not always reach 16 of them

// ================================================================= THE NEW NAME (v8.0.1)
static void sc_new_name() {
  // 1. a unit updated from LumenOS v8.0.0: everything saved carries over, the default name follows the brand
  nvsLoad(NVS_CAL);
  simw::nvs["cfg"]["name"] = "LUMEN-1";
  simw::nvs["lumen"]["high"] = "41"; simw::nvs["scores"]["lava2"] = "77"; simw::nvs["cfg"]["ssid"] = "home";
  place(21); boot(); snap("boot screen");
  check(drew("TiltRail OS"), "the boot screen says TiltRail OS");
  check(drew(FW_VERSION), "with the version number");
  check(!strcmp(settings.name, "TILTRAIL-1") && simw::nvs["cfg"]["name"] == "TILTRAIL-1", "a unit still called LUMEN-1 becomes TILTRAIL-1, and that is saved");
  check(scr == SCR_MENU && rails::state == rails::ST_OK, "the v8.0.0 calibration is still in use (no new calibration asked)");
  check(lumenChase::high == 41 && bestScore("lava2", 0) == 77, "saved bests carry over");
  check(simw::hostName == "TILTRAIL-1", "the network name follows");
  check(simw::serialLog.find(std::string("TiltRail OS ") + FW_VERSION) != std::string::npos && simw::serialLog.find("TiltRail OS console") != std::string::npos, "the console says TiltRail OS");
  check(simw::serialLog.find("Lumen") == std::string::npos && simw::serialLog.find("LUMEN") == std::string::npos, "and never the old name");
  run(1500); snap("main menu: title");
  lift(); run(2000);
  // 2. the logo scene spells the new name
  check(runUntil([] { return idleScenes::on; }, 4000), "attract starts");
  idleScenes::scene = 4; idleScenes::sceneT0 = millis();
  for (int k = 0; k < 6; k++) { static const int at[6] = {700, 1500, 2300, 3300, 5100, 5500}; runUntil([&] { return millis() - idleScenes::sceneT0 >= (uint32_t)at[k] || idleScenes::scene != 4; }, 7000); if (idleScenes::scene == 4) snap(k < 3 ? "logo: letters landing" : k == 3 ? "logo: TiltRail" : "logo: letters fall away"); }
  check(drew("\tT") && drew("\tR") && drew("\ta"), "the logo scene draws the letters of TiltRail");
  // 3. About and WiFi setup
  place(38); check(runUntil([] { return scr == SCR_MENU && present; }, 3000), "ball back");
  check(pick(3, 4, [] { return scr == SCR_ABOUT; }), "About");
  run(1500); snap("about");
  check(drew((std::string("TiltRail OS ") + FW_VERSION).c_str()), "About shows the OS name with the version");
  run(9000); check(drew("github.com/Andy-Hale") && drew("repo: TiltRail"), "About points at the TiltRail repository");
  lift(); runUntil([] { return scr == SCR_MENU; }, 6000); place(21); run(300);
  check(pick(2, 4, [] { return scr == SCR_SETTINGS; }), "Settings");
  check(openOnline(ONL_WIFI, [] { return scr == SCR_WIFI; }), "WiFi Setup");
  run(400); snap("wifi setup");
  check(simw::apName == "TILTRAIL-SETUP" && drew("join: TILTRAIL-SETUP"), "the setup access point is TILTRAIL-SETUP, and the screen says so");
  check(!strcmp(FW_DEVICE, DEVICE == DEV_G2 ? "g2" : DEVICE == DEV_E2 ? "e2" : "s3"), "the update entry is this device's own");
  check(strstr(GH_MANIFEST, "github.com/Andy-Hale/TiltRail/releases/latest/download/manifest.json") && strstr(GH_FILE_FMT, "github.com/Andy-Hale/TiltRail/releases/download/"), "Check Update asks the TiltRail repository");
  lift(); runUntil([] { return scr == SCR_MENU; }, 6000);
  // 4. a name somebody chose is left alone; a brand-new unit starts as TILTRAIL-1
  simw::nvs["cfg"]["name"] = "ZIPPY-OTTER"; place(21); boot();
  check(!strcmp(settings.name, "ZIPPY-OTTER"), "a chosen name is not changed");
  simw::nvs.clear(); boot();
  check(!strcmp(settings.name, "TILTRAIL-1"), "a new unit is TILTRAIL-1");
  // 5. waking from sleep
  nvsLoad(NVS_CAL); place(21); boot(ESP_SLEEP_WAKEUP_EXT0); snap("boot screen after sleep");
  check(drew("GOOD MORNING"), "waking from sleep still says GOOD MORNING");
}
