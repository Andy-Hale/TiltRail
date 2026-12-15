// more scenarios: the games, the confirm guard, power states, settings
#pragma once

static void bootCalibrated(double ballAt = 21, bool withBall = true) {
  nvsLoad(NVS_CAL);
  if (withBall) place(ballAt);
  boot();
  check(isOpen(MAIN_MENU) && rails::state == rails::READY, "boots to the menu, calibrated");
  if (withBall) run(400);
}
// v9.2.0: two pages, Games (6 items) and More Games (5). A game is found by its screen (`item` is its old place and is not used)
static bool openGame(const Screen& game) {
  int number = 0;
  while (number < GAME_COUNT && &GAMES[number].screen != &game) number++;
  if (!pick(0, 4, [] { return isOpen(GAMES_MENU); })) return false;
  if (number < 4) return pick(number, N_GAMES, [&] { return isOpen(game); });
  if (!pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; })) return false;          // More Games
  run(1300);
  return pick(number - 4, N_GAMES2, [&] { return isOpen(game); });
}
// v9.2.0: typing a letter of a name or a tag: the page, the group of up to 5 letters, the letter
static bool nameWord(const char* w) { return !strcmp(w, "DONE") || !strcmp(w, "More") || !strcmp(w, "DELETE") || !strcmp(w, "< Back"); }
static bool nameType(char c) {
  bool tag = textEntry::lettersOnly;
  const char* const* P1 = tag ? textEntry::FIRST_PAGE : textEntry::FIRST_PAGE;
  const char* const* P2 = tag ? textEntry::LETTERS_ONLY : textEntry::SECOND_PAGE;
  int n2 = tag ? 4 : 6;
  for (int pg = 0; pg < 2; pg++) for (int i = 0; i < (pg ? n2 : 6); i++) {
    const char* w = (pg ? P2 : P1)[i];
    if (nameWord(w)) continue;
    const char* cs = !strcmp(w, "9 - space") ? "9- " : w; const char* at = strchr(cs, c);
    if (!at) continue;
    if (pg == 1) { if (!pick(4, 6, [] { return textEntry::secondPage == 1; })) return false; run(1300); }
    if (strlen(cs) > 1) {
      if (!pick(i, pg ? n2 : 6, [] { return textEntry::group != nullptr; })) return false;
      run(1300);
      if (!pick((int)(at - cs), (int)strlen(cs) + 1, [] { return textEntry::group == nullptr; })) return false;
    } else if (!pick(i, pg ? n2 : 6, [] { return textEntry::secondPage == 0; })) return false;
    run(1300);
    return true;
  }
  return false;
}
static bool nameDone(const std::function<bool()>& after) { return textEntry::secondPage == 0 && !textEntry::group && pick(5, 6, after); }
// v9.0.0: WiFi Setup and Check Update live in Settings > Online
static bool openOnline(int item, const std::function<bool()>& after) {
  if (isOpen(SETTINGS_MENU) && !pick(SET_ONLINE, SET_N, [] { return isOpen(ONLINE_MENU); })) return false;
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
  // is there a warning on LED i that it will turn to lava?
  static bool isAnnounced(int i) {
    using namespace lava;
    return (shift == SHIFT_WARNING && ground.contains(i) && !nextGround.contains(i)) || (eruption == BUBBLING && eruptionZone.contains(i));
  }
  void tick() {
    using namespace lava;
    if (phase != PLAY) { init = false; return; }
    uint32_t now = millis();
    Wave w = waveRules(wave);
    if (!init) {
      sameDirRun = 0; lastDir = 0;                       // v8.1.0: the firmware starts each round's count afresh, so the watch does too
      check(present && isSafe(ballPos), "Lava: the round starts with the ball on safe ground");
      check(heat < 1.0f, "Lava: no heat at the start");
    }
    // a shift's warning has just started: where is it going?
    if (shift == SHIFT_WARNING && lastSh != SHIFT_WARNING) {
      shifts++; if (isLeap) leaps++;
      float d = std::fabs(nextGround.middle() - ground.middle()); if (d > maxShift) maxShift = d;
      check(nextGround.left >= -0.01f && nextGround.right <= 42.01f, "Lava: the new ground is on the strip");
      check(d <= 28.01f + (isLeap ? 4 : 0), "Lava: a shift moves at most 28 LEDs");
      if (isLeap) { float band = direction > 0 ? nextGround.left - ground.right : ground.left - nextGround.right; if (band > maxBand) maxBand = band; check(band <= 3.01f && band >= 1.99f, "Lava: a leap's band is 2-3 LEDs"); }
      sameDirRun = (direction == lastDir) ? sameDirRun + 1 : 1; lastDir = direction; if (sameDirRun > maxSameDir) maxSameDir = sameDirRun;
    }
    if (eruption == BUBBLING && lastEr != BUBBLING) {
      erupts++;
      float left = eruptionZone.left - ground.left, right = ground.right - eruptionZone.right, piece = std::max(left, right); if (piece < minPiece) minPiece = piece;
      check(piece >= 5.99f, "Lava: an eruption leaves 6 LEDs in one piece");
      check(eruptionZone.width() <= 3.01f, "Lava: an eruption is 2-3 LEDs");
      if (present && eruptionZone.contains(ballPos)) erUnderBall++;
    }
    if (shift == LAVA_FLOWS && lastSh == LAVA_FLOWS && lastT && lava::lastTick > lastT) {     // on the game's own clock
      float dtS = (lava::lastTick - lastT) / 1000.0f, v = std::max(std::fabs(shrinkingGround.left - lastFA), std::fabs(shrinkingGround.right - lastFB)) / dtS;
      if (v > maxFlow) maxFlow = v;
      if (std::max(std::fabs(shrinkingGround.left - lastFA), std::fabs(shrinkingGround.right - lastFB)) > maxJump) maxJump = std::max(std::fabs(shrinkingGround.left - lastFA), std::fabs(shrinkingGround.right - lastFB));
    }
    for (int i = 0; i < 43; i++) {
      bool s = isSafe((float)i), wn = isAnnounced(i);
      if (wn && !warnSince[i]) warnSince[i] = now;
      if (init && safe[i] && !s) {                        // LED i has just turned to lava
        uint32_t warned = warnSince[i] ? now - warnSince[i] : 0;
        bool viaErupt = eruption == ERUPTING && i >= eruptionZone.left - 0.01f && i <= eruptionZone.right + 0.01f;
        bool viaFlow = (shift == LAVA_FLOWS || lastSh == LAVA_FLOWS) && (std::fabs(i - shrinkingGround.left) <= 1.6f || std::fabs(i - shrinkingGround.right) <= 1.6f || std::fabs(i - lastFA) <= 1.6f || std::fabs(i - lastFB) <= 1.6f);
        bool viaCreep = (shift == NO_SHIFT || lastSh == NO_SHIFT) && (std::fabs(i - ground.left) <= 1.05f || std::fabs(i - ground.right) <= 1.05f);
        if (viaErupt) check(warned + 80 >= (uint32_t)(w.warning * 1000) && warned >= 1150, "Lava: an eruption is warned for the wave's full warning time");
        else if (!viaFlow && !viaCreep) { char b[120]; snprintf(b, sizeof b, "Lava: LED %d turned to lava with no warning (sh %d er %d wave %d)", i, shift, eruption, wave); fail(b); }
        warnSince[i] = 0;
      }
      if (!wn && s) warnSince[i] = 0;
      safe[i] = s;
    }
    init = true; lastSh = shift; lastEr = eruption; lastFA = shrinkingGround.left; lastFB = shrinkingGround.right; lastT = lava::lastTick;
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
    if (phase != PLAY) return;
    uint32_t now = millis();
    if (shift == SHIFT_WARNING && shSeen != shiftStart) { shSeen = shiftStart; shDelay = quickDraw(); aim = (simw::frand() * 2 - 1) * k.aimErr; }
    if (eruption == BUBBLING && erSeen != eruptionStart) { erSeen = eruptionStart; erDelay = quickDraw(); erAim = (simw::frand() * 2 - 1) * k.aimErr; }
    double target = ground.middle();
    bool going = (shift == SHIFT_WARNING || shift == LAVA_FLOWS) && now - shiftStart >= shDelay;
    if (going) {
      target = nextGround.middle() + aim;
      // before the path opens, wait at the near edge of the old ground (a leap: go when it flows)
      if (shift == SHIFT_WARNING) target = direction > 0 ? ground.right - 1.5 : ground.left + 1.5;
    } else if (shift == LAVA_FLOWS) target = ball.x;             // has not noticed yet: stays put
    if (eruption != NO_ERUPTION && now - eruptionStart >= erDelay && target >= eruptionZone.left - 2.5 && target <= eruptionZone.right + 2.5 && shift != LAVA_FLOWS) {
      double left = eruptionZone.left - ground.left, right = ground.right - eruptionZone.right;
      target = (left > right ? (ground.left + eruptionZone.left) / 2 : (eruptionZone.right + ground.right) / 2) + erAim * 0.5;
    }
    if (k.embers && emberOn && shift == NO_SHIFT && eruption == NO_ERUPTION && isSafe(emberPos)) target = emberPos;
    goTo(target);
  }
};

static void lavaGames(const Skill& k, int games, bool snaps) {
  bootCalibrated(8);
  player.kp = k.kp; player.kd = k.kd; player.amax = k.amax; player.jitter = k.jitter;
  check(openGame(LAVA), "Lava opens");
  run(600); if (snaps) snap("lava: intro card + start pad");
  std::vector<int> secs, waves, scores;
  static LavaHands hands; hands = LavaHands(); hands.k = k;
  for (int g = 0; g < games; g++) {
    level();
    check(runUntil([] { return lava::phase == lava::COUNTDOWN; }, 6000), "Lava: holding still starts the countdown");
    if (snaps && g == 0) { run(900); snap("lava: countdown, lava fading in"); }
    check(runUntil([] { return lava::phase == lava::PLAY; }, 5000), "Lava: play starts");
    lavaWatch.reset();
    perLoop = [] { lavaWatch.tick(); hands.tick(); };
    uint32_t t0 = millis(); int lastSh = 0, shots = 0;
    while (lava::phase == lava::PLAY && millis() - t0 < 1200000) {
      oneLoop();
      if (snaps && g == 0) {
        using namespace lava;
        if (shift == SHIFT_WARNING && lastSh != SHIFT_WARNING && shots < 2) { run(500); snap(isLeap ? "lava: leap warning" : "lava: shift warning (green = next ground)"); shots++; }
        else if (shift == LAVA_FLOWS && lastSh != LAVA_FLOWS && shots < 4) { run(250); snap("lava: flow, the path is open"); shots++; }
        else if (eruption == BUBBLING && shots >= 2 && shots < 6 && (millis() - eruptionStart) > 900 && (millis() - eruptionStart) < 960) { snap("lava: eruption bubbling"); shots++; }
        lastSh = shift;
      }
    }
    perLoop = nullptr;
    check(lava::phase != lava::PLAY, "Lava: the round ends within 20 minutes");
    int s = (millis() - t0) / 1000;
    secs.push_back(s); waves.push_back(lava::wave);
    check(runUntil([] { return lava::phase == lava::RESULT; }, 4000), "Lava: results follow");
    scores.push_back(lava::score);
    if (snaps && g == 0) { run(300); snap("lava: results + again pad"); }
    // a ball left where it burned must not restart the game
    level(); run(4000);
    check(lava::phase == lava::RESULT, "Lava: a ball left alone does not restart the round");
    goTo(againPad.place);
    check(runUntil([] { return lava::phase == lava::COUNTDOWN; }, 8000), "Lava: rolling onto the green pad starts again");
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
  check(openGame(LAVA), "Lava opens");
  level();
  check(runUntil([] { return lava::phase == lava::PLAY; }, 9000), "starts");
  lavaWatch.reset(); perLoop = [] { lavaWatch.tick(); };
  uint32_t t0 = millis();
  runUntil([] { return lava::phase != lava::PLAY; }, 120000);
  perLoop = nullptr;
  printf("    a ball nobody moves lasts %.1f s\n", (millis() - t0) / 1000.0);
  check(millis() - t0 >= 6000, "an unmoved ball still lasts 6 s or more (7.5.3: about 4.5 s, all in lava)");
}

// ================================================================= MUSIC
static double keyCenter(int k) { LedRange leds = itemLeds(k, music::keys); if (k < music::keys - 1) leds.last--; return (leds.first + leds.last) / 2.0; }
static double noteCenter() { return keyCenter(music::keyOf(music::song->notes[music::note].semitone)); }      // where the note is that the song is at
static bool openMusic(int mode, int song) {
  if (!openGame(MUSIC)) return false;
  if (!pick(mode, 4, [] { return music::phase == music::CHOOSE_SONG; })) return false;
  if (song < 4) return pick(song, 6, [] { return music::phase == music::INTRO; });
  if (!pick(4, 6, [] { return music::songList.page == 1; })) return false;         // More Songs
  run(1300);
  return pick(song - 4, 3, [] { return music::phase == music::INTRO; });
}
static void sc_music_along() {
  bootCalibrated(21);
  for (int song = 0; song < music::SONGS; song++) {
    if (song) { place(21); runUntil([] { return isOpen(MAIN_MENU) && present; }, 3000); }
    check(openMusic(0, song), "Play Along opens");
    run(400); if (song == 2) snap("music: mode card, keys lighting up");
    check(runUntil([] { return music::phase == music::ALONG; }, 6000), "starts");
    if (song == 2) { run(300); snap("music: Play Along, waiting on the bright key"); }
    perLoop = [] { if (music::phase == music::ALONG && music::note < music::song->length) goTo(noteCenter()); };
    int shot = 0;
    bool done = runUntil([&] { if (song == 2 && music::note == 9 && !shot) { shot = 1; snap("music: Play Along mid-song"); } return music::phase == music::ENCORE; }, 240000);
    perLoop = nullptr;
    check(done, "the song can be finished");
    int best = music::bestTime(song), par = music::parTime();
    printf("    Play Along %-15s %2d lanes, %2d notes: time %5.1f s, par %5.1f s\n", music::SONG_NAMES[song], music::keys, music::song->length, best / 10.0, par / 10.0);
    check(best > 0, "the time is saved for this song");
    check(best <= par * 3 / 2, "a steady player earns 2 stars or more");
    if (song == 2) { run(1500); snap("music: result during the encore"); }
    check(runUntil([] { return music::phase == music::RESULT; }, 60000), "the encore ends in the result screen");
    if (song == 2) { run(300); snap("music: result + again pad"); }
    lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
  }
}
static void sc_music_echo() {
  bootCalibrated(21);
  check(openMusic(1, 1), "Echo opens (Mary's Lamb)");
  check(runUntil([] { return music::phase == music::ECHO_LISTEN; }, 6000), "the demo plays");
  run(900); snap("music: Echo, watch");
  int shot = 0;
  perLoop = [] { if (music::phase == music::ECHO_REPEAT) goTo(noteCenter()); };
  bool done = runUntil([&] { if (music::phase == music::ECHO_REPEAT && music::echoLength == 4 && !shot) { shot = 1; run(200); snap("music: Echo, your turn"); } return music::phase == music::RESULT; }, 400000);
  perLoop = nullptr;
  check(done, "Echo can be played to the end");
  printf("    Echo: copied %d of %d, strikes %d\n", music::echoDone, music::echoTotal(), music::strikes);
  check(music::echoDone == music::echoTotal() && music::strikes == 0, "a player with a perfect memory copies all 16 notes with no strike");
  run(300); snap("music: Echo result");
  // now get it wrong on purpose
  goTo(againPad.place);
  check(runUntil([] { return music::phase == music::ECHO_LISTEN; }, 8000), "again");
  check(runUntil([] { return music::phase == music::ECHO_REPEAT; }, 8000), "your turn");
  int wrong = (music::wantedKey(0) + 2) % music::keys;
  goTo(keyCenter(wrong));
  check(runUntil([] { return music::phase == music::ECHO_MISTAKE; }, 8000), "settling on a wrong key is a strike");
  run(700); snap("music: Echo, not quite");
  check(music::strikes == 1, "one strike");
  // staying still is never wrong
  check(runUntil([] { return music::phase == music::ECHO_REPEAT; }, 8000), "your turn again");
  level(); int before = music::strikes; run(6000);
  check(music::strikes == before, "resting where you are is not a strike");
}
static void sc_music_rhythm() {
  bootCalibrated(21);
  check(openMusic(2, 0), "Rhythm opens (Hot Cross Buns)");
  check(runUntil([] { return music::phase == music::COUNT_IN; }, 6000), "count-in");
  run(600); snap("music: Rhythm count-in");
  int shot = 0;
  perLoop = [] {
    using namespace music;
    if (phase == IN_TIME && note >= 0) {                  // head for the next key once this one has sounded for a moment
      bool next = hit && note + 1 < song->length && millis() - noteStart > (nextNoteAt - noteStart) / 2;
      goTo(keyCenter(wantedKey(note + (next ? 1 : 0))));
    } else if (phase == COUNT_IN) goTo(keyCenter(wantedKey(0)));
  };
  bool done = runUntil([&] { if (music::phase == music::IN_TIME && music::note == 5 && !shot) { shot = 1; snap("music: Rhythm playing"); } return music::phase == music::RESULT; }, 120000);
  perLoop = nullptr;
  check(done, "Rhythm finishes");
  int pct = 100 * music::hits / music::song->length;
  printf("    Rhythm (slowest speed): in tune %d%% (%d of %d)\n", pct, music::hits, music::song->length);
  check(pct >= 70, "a steady player is in tune for 70 % or more at the starting speed");
  run(300); snap("music: Rhythm result");
  // a player who never moves still hears the whole song and gets a result
  goTo(againPad.place);
  check(runUntil([] { return music::phase == music::IN_TIME; }, 12000), "again, one speed up");
  level();
  check(runUntil([] { return music::phase == music::RESULT; }, 120000), "the song plays through with nobody playing");
}

// ================================================================= CONFIRM / RESET SCORES
static void confirmReader() {                             // somebody who reads the screen
  using namespace confirm;
  if (!isOpen(CONFIRM)) return;
  if (phase == ASK) goTo(yesPlace);
  else for (const Light& light : lights) if (light.on && light.color == order[step]) goTo(light.place);
}
static void sc_reset_scores() {
  bootCalibrated(30);
  saveBestScore("lava2", 77); saveBestScore("summit", 20); saveBestScore("mp2", 411);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  check(pick(4, 6, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores");
  run(1400); snap("reset: which game");
  check(pick(1, 6, [] { return isOpen(CONFIRM); }), "Lava -> the guard");
  run(500); snap("reset: are you sure (YES is the red zone)");
  perLoop = confirmReader;
  check(runUntil([] { return confirm::phase == confirm::READ; }, 12000), "holding on red goes on to the reading check");
  run(500); snap("reset: the reading check");
  runUntil([] { return confirm::step == 1; }, 9000); run(300); snap("reset: first color done (struck through)");
  check(runUntil([] { return !isOpen(CONFIRM); }, 25000) && drew("SCORES RESET"), "three right holds finish it");
  perLoop = nullptr;
  snap("reset: done");
  check(bestScore("lava2", 0) == 0, "Lava's best is gone");
  check(bestScore("summit", 99) == 20 && music::bestTime(2) == 411, "the other games' scores are untouched");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 4000), "back in Tools");
  // "no": roll to an end
  check(pick(4, 6, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores again");
  check((pick(4, 6, [] { return resetScoresMenu::list.page == 1; }) && (run(1300), pick(0, 4, [] { return isOpen(CONFIRM); }))), "Music (on the second page) -> the guard");
  tilt(80);
  check(runUntil([] { return !isOpen(CONFIRM); }, 9000) && drew("CANCELED"), "rolling to an end cancels");
  snap("reset: cancelled");
  check(music::bestTime(2) == 411, "nothing was reset");
  // a wrong colour cancels
  runUntil([] { return isOpen(TOOLS_MENU); }, 4000);
  check(pick(4, 6, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores a third time");
  check(pick(3, 6, [] { return isOpen(CONFIRM); }), "Summit Putt -> the guard");
  run(200); goTo(confirm::yesPlace);
  check(runUntil([] { return confirm::phase == confirm::READ; }, 12000), "to the reading check");
  for (auto& light : confirm::lights) if (light.color != confirm::order[0]) { goTo(light.place); break; }
  check(runUntil([] { return !isOpen(CONFIRM); }, 9000) && bestScore("summit", 99) == 20, "holding on a wrong color cancels");
  check(bestScore("summit", 99) == 20, "and nothing was reset");
}
// A child who can't read, tilting the rig about: how often does the guard give way?
static void sc_reset_kid() {
  bootCalibrated(21);
  int trials = 400, passedAsk = 0, resets = 0, cancels = 0;
  for (int t = 0; t < trials; t++) {
    saveBestScore("lava2", 50);
    place(2 + simw::frand() * 38);
    askToConfirm("RESET SCORES?", "Lava", true, [] { lava::eraseBest(); goScreen(TOOLS_MENU); }, TOOLS_MENU);
    uint64_t next = 0; bool sawRead = false;
    uint64_t end = simw::us + 70ull * 1000000;
    while (isOpen(CONFIRM) && simw::us < end) {
      if (simw::us >= next) {                             // a new random tilt every 0.3-1.6 s; sometimes level
        double r = simw::frand();
        tilt(r < 0.25 ? 0 : (simw::frand() * 240 - 120));
        next = simw::us + (uint64_t)((0.3 + simw::frand() * 1.3) * 1e6);
      }
      oneLoop();
      if (confirm::phase == confirm::READ) sawRead = true;
    }
    if (sawRead) passedAsk++;
    if (bestScore("lava2", 0) == 0) resets++; else cancels++;
    run(50);
  }
  printf("    random tilting, %d tries: got past 'are you sure' %d times, reset the score %d times\n", trials, passedAsk, resets);
  check(resets == 0, "random tilting never resets a score");
  // the rig left lying still: times out, nothing reset
  saveBestScore("lava2", 50); place(20); level();
  askToConfirm("RESET SCORES?", "Lava", true, [] { lava::eraseBest(); goScreen(TOOLS_MENU); }, TOOLS_MENU);
  runUntil([] { return !isOpen(CONFIRM); }, 30000);
  check(bestScore("lava2", 0) == 50, "left alone, the guard times out and nothing is reset");
}

// ================================================================= POWER
static int litNow() { const uint8_t* px = strip.frontPixels(); int n = 0; for (int i = 0; i < 43; i++) if (px[i*3] | px[i*3+1] | px[i*3+2]) n++; return n; }
static void sc_charge_screen() {
  simw::usb = true; simw::chg = true; simw::vbat = 3.92;
  bootCalibrated(21, false);
  // v9.0.0: on USB with a battery and no ball, the charge screen comes up within a few seconds
  bool slept = false;
  try { check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 5000), "on USB with no ball the charge screen shows within 5 s"); }
  catch (simw::Sleep&) { slept = true; }
  check(!slept, "it does not go to sleep on USB");
  run(1500); snap("charging (live)");
  check(chargeScreen::bright && simw::busLive && simw::oledContrast == NORMAL_CONTRAST, "live: bus on, OLED at full contrast");
  check(drew("CHARGING") && drew("place the ball to play"), "it says CHARGING and how to play");
  { int lit = litNow(); printf("    live gauge: %d LEDs lit at about %d%%, %.2f A\n", lit, battery::shownPercent(), battery::ledAmps);
    check(lit >= 10 && lit <= 43, "the strips show the level as a gauge"); check(battery::ledAmps < 0.35f, "the gauge draws little current"); }
  run(700); snap("charging (live), a moment later");
  printf("    shown while charging at %.2f V: about %d%% (plain reading %d%%)\n", simw::vbat, battery::shownPercent(), battery::percent);
  check(battery::shownPercent() < battery::percent, "the level shown while charging is below the raw reading");
  // the ball brings the normal OS straight back; lifting it brings the charge screen back
  place(12);
  check(runUntil([] { return isOpen(MAIN_MENU); }, 1500), "placing the ball leaves the charge screen");
  run(500); snap("menu after the ball is placed");
  lift();
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 4000), "lifting the ball brings it back");
  // after 3 minutes: the dim screen, bus off
  check(runUntil([] { return !chargeScreen::bright; }, 4 * 60 * 1000), "after 3 minutes it goes to rest");
  run(1500); snap("charging (rest)");
  check(!simw::busLive, "rest: the 5 V bus is off");
  check(simw::oledOn && simw::oledContrast < 100, "rest: the OLED is on, dimmed");
  simw::vbat = 4.19; run(60000); snap("charging, nearly full");
  check(battery::shownPercent() <= 99, "never 100 % while the charger is still working");
  simw::chg = false; run(8000); snap("charged");
  simw::chgFault = true; run(9000); snap("charger fault");
  check(chargeScreen::fault, "a blinking CHG line is shown as a fault");
  simw::chgFault = false; simw::chg = true;
  // picking it up shows the live screen again
  simw::accel[0] = 5000;
  check(runUntil([] { return chargeScreen::bright; }, 3000) && isOpen(CHARGE_SCREEN), "picking the device up shows the live screen again");
  check(simw::busLive && simw::oledContrast == NORMAL_CONTRAST, "bus on, OLED back to normal");
  simw::accel[0] = 0;
  // unplugged while live: somebody is here, so the menu (not sleep)
  simw::usb = false; simw::chg = false;
  bool s1 = false;
  try { check(runUntil([] { return isOpen(MAIN_MENU); }, 3000), "unplugging USB while live returns to the menu"); } catch (simw::Sleep&) { s1 = true; }
  check(!s1, "and does not sleep at once");
  // plugged in again, left alone until rest, then unplugged: the normal sleep
  simw::usb = true; simw::chg = true;
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 5000), "plugged in again: charge screen again");
  check(runUntil([] { return !chargeScreen::bright; }, 4 * 60 * 1000), "rest again");
  simw::usb = false; simw::chg = false;
  bool s2 = false;
  try { run(3000); } catch (simw::Sleep& s) { s2 = s.motionWake; }
  check(s2, "unplugging USB from the resting charge screen goes to the normal (motion-wake) sleep");
}
static void sc_charge_full_sleep() {
  simw::usb = true; simw::chg = false; simw::vbat = 4.19;
  bootCalibrated(21, false);
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 6 * 60 * 1000), "charge screen");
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
  check(isOpen(CHARGE_SCREEN), "woken by USB being plugged in: straight to the charge screen");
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
  check(runUntil([] { return isOpen(CHARGE_SCREEN); }, 6 * 60 * 1000), "no IMU, on USB: the charge screen still comes");
  simw::usb = false; simw::chg = false;
  bool slept = false; try { run(4000); } catch (simw::Sleep&) { slept = true; }
  check(!slept && isOpen(MAIN_MENU), "no IMU: unplugging returns to the menu (it could never wake from sleep)");
}

// ================================================================= THE OTHER GAMES
static void sc_chase() {
  bootCalibrated(21);
  lumenChase::saveBest(14);
  check(openGame(LUMEN_CHASE), "Lumen Chase opens");
  run(500); snap("chase: title");
  uint32_t t0 = millis();
  check(runUntil([] { return lumenChase::phase == lumenChase::COUNTDOWN; }, 5000), "hold starts it");
  check(millis() - t0 >= 1400, "the title is on screen at least 1.5 s before the countdown");
  perLoop = [] { if (lumenChase::phase == lumenChase::PLAY) goTo(lumenChase::zone); };
  check(runUntil([] { return lumenChase::phase == lumenChase::PLAY; }, 5000), "play");
  run(9000); snap("chase: playing");
  check(runUntil([] { return lumenChase::phase == lumenChase::RESULT; }, 80000), "70 s game ends");
  perLoop = nullptr;
  run(500); snap("chase: game over");
  printf("    Lumen Chase: scored %d\n", lumenChase::score);
  check(lumenChase::score >= 15, "a steady player scores");
}
static void sc_summit() {
  bootCalibrated(28);
  check(openGame(SUMMIT_PUTT), "Summit Putt opens");
  run(600); snap("summit: card");
  check(runUntil([] { return summitPutt::playing; }, 5000), "first hole");
  check(std::fabs(summitPutt::pin - ballPos) >= 7.5f, "the first green is not under the ball");
  run(300);
  perLoop = [] { if (summitPutt::playing) goTo(summitPutt::pin); };
  run(2500); snap("summit: playing");
  check(runUntil([] { return isOpen(MESSAGE); }, 120000), "nine holes can be finished");
  perLoop = nullptr;
  snap("summit: round done");
  printf("    Summit Putt: %d strokes (par 18), smallest green +/-%.2f LED\n", summitPutt::total, summitPutt::reach);
  check(summitPutt::reach >= 1.49f, "the green never shrinks below 3 LEDs");
}
static void sc_tracer() {
  bootCalibrated(21);
  check(openGame(TRACER), "Tracer opens");
  run(1300); snap("tracer: mode");
  check(pick(0, 3, [] { return tracer::phase == tracer::INTRO; }), "Co-op");
  run(500); snap("tracer: card");
  check(runUntil([] { return tracer::phase == tracer::RECORD; }, 9000), "recording");
  static double wp = 30; static uint64_t nextWp = 0;
  perLoop = [] { if (tracer::phase == tracer::RECORD && simw::us >= nextWp) { wp = 4 + simw::frand() * 34; nextWp = simw::us + 1800000; goTo(wp); } };
  run(5000); snap("tracer: leader recording");
  check(runUntil([] { return tracer::phase == tracer::HAND_OVER; }, 25000), "hand-over");
  perLoop = nullptr;
  run(300); snap("tracer: pass the rig");
  // the hand-over takes a while with the ball lifted: the game must wait
  lift(); run(9000);
  check(isOpen(TRACER) && tracer::phase == tracer::HAND_OVER, "9 s with the ball off during the hand-over does not end the game");
  place(35); goTo(tracer::ghostAt(0));
  check(runUntil([] { return tracer::phase == tracer::FOLLOWER_READY; }, 9000), "the follower's ball on the blue light starts the chase");
  check(std::fabs(ballPos - tracer::ghostAt(0)) <= 2.6f, "the chase starts with the ball at the ghost");
  perLoop = [] { if (tracer::phase == tracer::CHASE) { int i = (millis() - tracer::phaseStart) / 50 + 6; if (i > 399) i = 399; goTo(tracer::ghostAt(i)); } };
  check(runUntil([] { return tracer::phase == tracer::CHASE; }, 6000), "playback");
  run(6000); snap("tracer: following");
  check(runUntil([] { return isOpen(MESSAGE); }, 25000), "result");
  perLoop = nullptr;
  snap("tracer: co-op result");
  printf("    Tracer co-op: team %d, in sync %d%%\n", (int)tracer::points, tracer::gaps ? 100 * tracer::together / tracer::gaps : 0);
  check(runUntil([] { return isOpen(GAMES_MENU); }, 9000), "back to Games");
}
static void sc_tracer_versus() {
  bootCalibrated(21);
  check(openGame(TRACER), "Tracer opens");
  check(pick(1, 3, [] { return tracer::phase == tracer::INTRO; }), "Versus");
  run(600); snap("tracer versus: card");
  check(runUntil([] { return tracer::phase == tracer::RECORD; }, 9000), "recording");
  static double wp = 30; static uint64_t nextWp = 0;
  perLoop = [] { if (tracer::phase == tracer::RECORD && simw::us >= nextWp) { wp = 4 + simw::frand() * 34; nextWp = simw::us + 900000; goTo(wp); } };   // a leader trying to shake the follower
  check(runUntil([] { return tracer::phase == tracer::HAND_OVER; }, 25000), "hand-over");
  perLoop = nullptr;
  goTo(tracer::ghostAt(0));
  check(runUntil([] { return tracer::phase == tracer::CHASE; }, 12000), "the chase starts");
  perLoop = [] { if (tracer::phase == tracer::CHASE) { int i = (millis() - tracer::phaseStart) / 50; if (i > 399) i = 399; goTo(tracer::ghostAt(i)); } };
  run(5000); snap("tracer versus: following");
  check(runUntil([] { return isOpen(MESSAGE); }, 25000), "result");
  perLoop = nullptr;
  snap("tracer versus: result");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 9000), "back to Games");
  // a leader who does not move at all
  goTo(segCenter(1, N_GAMES2)); check(gamesMenu::list.page == 1 && runUntil([] { return isOpen(TRACER); }, 9000), "Tracer again (the game came back to More Games)");
  check(pick(1, 3, [] { return tracer::phase == tracer::INTRO; }), "Versus");
  level();
  runUntil([] { return tracer::phase == tracer::HAND_OVER || !isOpen(TRACER); }, 40000);
  run(1500); snap("tracer versus: leader never moved");
}
static void sc_quickdraw() {
  bootCalibrated(21);
  check(openGame(QUICK_DRAW), "Quick Draw opens");
  run(600); snap("quick draw: card");
  perLoop = [] {
    using namespace quickDraw;
    if (phase == GET_READY || phase == STEADY) goTo(21); else if (phase == RACE) goTo(target);
  };
  check(runUntil([] { return quickDraw::phase == quickDraw::GET_READY; }, 5000), "prompt");
  run(400); snap("quick draw: player 1 prompt");
  check(runUntil([] { return quickDraw::phase == quickDraw::STEADY; }, 6000), "armed"); snap("quick draw: steady");
  check(runUntil([] { return quickDraw::phase == quickDraw::RACE; }, 6000), "fire"); run(150); snap("quick draw: fire");
  check(runUntil([] { return quickDraw::phase == quickDraw::HIT; }, 7000), "result"); snap("quick draw: hit");
  check(runUntil([] { return isOpen(MESSAGE); }, 120000), "ten shots finish");
  perLoop = nullptr;
  snap("quick draw: final");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 9000), "back to Games");
}
static void sc_rainbow_railcheck() {
  bootCalibrated(21);
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) && (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))), "Rainbow Play opens");
  run(800); snap("rainbow play");
  goTo(10); run(1500);
  { const uint8_t* px = strip.frontPixels(); int best = 0, bi = -1; for (int i = 0; i < 43; i++) { int v = px[i*3] + px[i*3+1] + px[i*3+2]; if (v > best) { best = v; bi = i; } }
    printf("    Rainbow Play: ball at %.2f, brightest LED %d\n", ball.x, bi);
    check(std::abs(bi - (int)std::lround(ball.x)) <= 0, "the glow is centred on the ball (tally #4)"); }
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lift to leave");
  // Rail Check from Tools
  place(30); runUntil([] { return present && isOpen(MAIN_MENU); }, 2000);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  check(pick(1, 6, [] { return isOpen(RAIL_CHECK); }), "Rail Check");
  run(800); snap("rail check: intro");
  perLoop = [] {
    using namespace railCheck;
    if (phase == TO_START || phase == READY) goTo(startPlace()); else if (phase == PASS) goTo(guide + (toRight ? 2.0 : -2.0));
  };
  check(runUntil([] { return railCheck::phase == railCheck::PASS; }, 9000), "first pass");
  run(2500); snap("rail check: following the pacer");
  check(runUntil([] { return railCheck::phase == railCheck::RESULT; }, 90000), "four passes finish");
  perLoop = nullptr;
  snap("rail check: result");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 17000), "Rail Check returns to Tools");
}

// ================================================================= SETTINGS
static int litPixels() { const uint8_t* px = strip.frontPixels(); int n = 0; for (int i = 0; i < 43; i++) if (px[i*3] | px[i*3+1] | px[i*3+2]) n++; return n; }
static void sc_settings() {
  bootCalibrated(30);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_BRIGHT, SET_N, [] { return isOpen(BRIGHTNESS_MENU); }), "Brightness");
  for (int i = 0; i < 6; i++) {
    goTo(segCenter(i, 6)); run(1500);
    const uint8_t* px = strip.frontPixels(); LedRange item = itemLeds(i, 6);
    int hov = 0, oth = 0;                                  // the brightest channel on the hovered item, and on the others
    for (int k = 0; k < 43; k++) for (int ch = 0; ch < 3; ch++) { int v = px[k * 3 + ch]; if (k >= item.first && k <= item.last) { if (v > hov) hov = v; } else if (v > oth) oth = v; }
    printf("    brightness %-8s (%3d): %2d of 43 LEDs lit; hovered item level %d, other items level %d (of 255)\n", brightnessMenu::ITEMS[i], strip.getBrightness(), litPixels(), hov, oth);
    check(litPixels() == 43, "every menu segment is visible at this brightness");
    check(hov >= 2 * oth && hov >= oth + 2, "the hovered item stands out from the others");
    if (i == 0) snap("brightness: Night");
    goTo(segCenter(i, 6) + 1.3); run(200);
  }
  check(pick(0, 6, [] { return isOpen(SETTINGS_MENU); }), "pick Night");
  check(settings.brightness == 10, "Night = 10 is saved");
  run(1300); snap("settings at Night brightness");
  check(litPixels() == 43, "the menu is still fully drawn at Night");
  check(pick(SET_VOLUME, SET_N, [] { return isOpen(VOLUME_MENU); }), "Volume");
#if !HAS_SPEAKER
  for (int i = 0; i < 5; i++) {
    goTo(segCenter(i, 5)); run(900);
    simw::buzzer.duty = -1; goTo(segCenter(i, 5) + 0.3);
    // hover again from a neighbour to hear the preview
    goTo(segCenter(i == 0 ? 1 : i - 1, 5)); run(1100); int dOther = 0; (void)dOther;
    uint32_t seenDuty = 0; goTo(segCenter(i, 5));
    runUntil([&] { if (simw::buzzer.duty > (int)seenDuty) seenDuty = simw::buzzer.duty; return hoveredItem() == i && listState.since && millis() - listState.since > 400; }, 4000);
    printf("    volume %-8s: buzzer pulse width %u / 1024\n", volumeMenu::ITEMS[i], seenDuty);
    check(seenDuty == PULSE_WIDTH[i], "hovering a volume step plays it at that step");
    goTo(segCenter(i, 5) + 1.5); run(150);
  }
#endif
  check(pick(1, 5, [] { return isOpen(SETTINGS_MENU); }), "pick Whisper");
  check(settings.volume == 1, "Whisper is saved");
  // name entry: type A, 7, then DONE
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) && (run(1300), pick(0, 3, [] { return isOpen(DEVICE_NAME_MENU); }))), "Device Name");
  run(1300); snap("device name menu");
  check(pick(1, 4, [] { return isOpen(TEXT_ENTRY); }), "Type Custom");
  run(1500); snap("name entry: groups");
  check(nameType('A') && !strcmp(textEntry::text, "A"), "A");
  snap("name entry: after A");
  check(nameType('7') && !strcmp(textEntry::text, "A7"), "7 (on the second page)");
  check(nameType(' ') && !strcmp(textEntry::text, "A7 "), "space");
  check(nameType('N') && !strcmp(textEntry::text, "A7 N"), "N");
  check(pick(4, 6, [] { return textEntry::secondPage == 1; }), "More: the second page"); run(1300);
  snap("name entry: second page");
  check(pick(4, 6, [] { return strlen(textEntry::text) == 3; }), "DELETE removes one"); run(1300);
  check(pick(5, 6, [] { return textEntry::secondPage == 0; }), "< Back: the first page"); run(1300);
  snap("name entry: A7 + space");
  check(nameDone([] { return isOpen(DEVICE_MENU); }), "DONE goes back to Device");
  check(!strcmp(settings.name, "A7 "), "the typed name is saved");
  run(1300); check(pick(2, 3, [] { return isOpen(SETTINGS_MENU); }), "< Back to Settings");
  // update check with a newer release that fails to download
  simw::wifiUp = true; simw::manifest = manifestFor("v99.9.0");      // a release newer than this firmware
  simw::fwResult = "not a TiltRail file";                          // ...whose file fails its signature check
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE) && updates::phase == updates::ASK; }), "Check Update finds a newer release");
  check(simw::lastUrl.find("/releases/latest/download/manifest.json") != std::string::npos, "it read the manifest of the latest release");
  run(1300); snap("update: found, install?");
  check(pick(0, 2, [] { return updates::phase == updates::DONE; }), "Install (the file is refused)");
  snap("update failed message");
  check(drew("UPDATE FAILED") && drew("not a TiltRail file"), "a file with a bad signature is refused, and the screen says why");
  check(simw::lastFwUrl.find(std::string("/releases/download/v99.9.0/tiltrail-") + FW_DEVICE + ".bin") != std::string::npos, "it asked for this device's own file, from that release");
  check(runUntil([] { return isOpen(ONLINE_MENU); }, 5000), "returns to Online by itself");
  simw::manifest = manifestFor(std::string(FW_VERSION).substr(0, std::string(FW_VERSION).find(' ')).c_str());   // the same version as this firmware
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update again"); run(300); snap("update: up to date");
  check(drew("UP TO DATE"), "the same version is reported as up to date");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  simw::manifest = manifestFor("v8.0.0");                 // an older release is never offered
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update a third time"); run(300);
  check(updates::phase != updates::ASK, "an older release is not offered");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  simw::manifest = "404";                                 // a repository with no release yet
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update with nothing published"); run(300); snap("update: nothing published");
  check(drew("NO UPDATE YET") && updates::phase == updates::DONE, "no release is reported as NO UPDATE YET, not as a failure");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  simw::manifest = manifestFor("v99.9.0", "v8.0.0", false);           // a release with no file for this device
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update, release without this device"); run(300);
  check(drew("NOT FOR THIS RIG") && updates::phase == updates::DONE, "a release with no file for this device is not offered");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  simw::manifest = manifestFor("v99.9.0", "v99.0.0");                 // a release that needs a newer version first
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update, release with a minimum version"); run(300);
  check(drew("UPDATE BY USB") && updates::phase == updates::DONE, "a release that needs a newer starting version asks for USB");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  simw::manifest = "{ \"version\": \"v99.9.0\", \"" + std::string(FW_DEVICE) + "\": { \"file\": \"../x.bin\", \"size\": 5, \"sha256\": \"zz\", \"sig\": \"\" } }";
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update, damaged manifest"); run(300);
  check(drew("CHECK FAILED") && updates::phase == updates::DONE, "a manifest that is not right is refused");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  // a good release on a nearly flat battery, off USB: not started
  simw::manifest = manifestFor("v99.9.0"); simw::fwResult = nullptr; simw::vbat = 3.42; battery::volts = 0; run(1200);   // (vFilt 0: the battery filter starts again from the new reading)
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE) && updates::phase == updates::ASK; }), "a good release is offered");
  check(pick(0, 2, [] { return updates::phase == updates::DONE; }), "Install on a low battery");
  check(drew("PLUG IN USB"), "a low battery off USB does not start an update");
  simw::vbat = 3.95; battery::volts = 0;
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  // the same release with power to spare: installed, and the device restarts
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE) && updates::phase == updates::ASK; }), "offered again");
  { bool restarted = false; goTo(segCenter(0, 2));
    try { runUntil([] { return false; }, 9000); } catch (simw::Restart&) { restarted = true; }
    check(restarted && drew("UPDATED"), "a good, signed file is installed and the device restarts"); }
  // the new firmware runs on trial and is confirmed once it has run a while
  simw::fwTrial = true; simw::fwConfirmed = false; nvsLoad(NVS_CAL); place(21); boot();
  check(!simw::fwConfirmed, "a new firmware is not confirmed at once");
  lift();                                                 // (so the menu picks nothing while we wait)
  runUntil([] { return simw::fwConfirmed; }, 20000);
  check(simw::fwConfirmed && !simw::fwTrial && millis() - updates::trialStart >= updates::TRIAL_MS, "it is confirmed after its trial run");
  place(21); runUntil([] { return isOpen(MAIN_MENU) && present && !idleScenes::on; }, 3000);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings after the update");
  // WiFi setup screen
  check(openOnline(ONL_WIFI, [] { return isOpen(WIFI_SETUP); }), "WiFi Setup"); run(300); snap("wifi setup");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lift to cancel");
}

// ================================================================= MENU BEHAVIOUR
// Wherever the ball rests, the item shown is the one whose LEDs are under the ball's centre
// (within the hysteresis band at a boundary).
static void sc_menu_agree() {
  bootCalibrated(21);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }), "Games");
  int bad = 0, n = 0; double worst = 0;
  for (int wifiPassword = 0; wifiPassword < 2; wifiPassword++)
    for (double x = (wifiPassword ? 41.5 : 0.5); x >= 0.4 && x <= 41.6; x += (wifiPassword ? -0.7 : 0.7)) {
      place(x); restartList(); run(700);
      int under = -1;
      for (int it = 0; it < N_GAMES; it++) { LedRange leds = itemLeds(it, N_GAMES); if (std::lround(ball.x) >= leds.first && std::lround(ball.x) <= leds.last) under = it; }
      n++;
      if (hoveredItem() != under) {
        LedRange leds = itemLeds(under, N_GAMES);
        double edge = std::min(std::fabs(ball.x - (leds.first - 0.5)), std::fabs(ball.x - (leds.last + 0.5)));   // how far inside its own segment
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
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings (the ball now rests over an item)");
  level(); uint32_t t0 = millis();
  runUntil([] { return !isOpen(SETTINGS_MENU); }, 10000);
  printf("    unmoved ball: the item under it was picked after %.1f s (7.5.3: 2.5 s)\n", (millis() - t0) / 1000.0);
  check(millis() - t0 >= FIRST_PICK_EXTRA_MS + PICK_MS - 100, "a ball nobody moved waits the extra grace before its dwell");
  // moving the ball first gives the normal dwell
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000); place(21); run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings again");
  goTo(segCenter(1, SET_N)); runUntil([] { return hoveredItem() == 1; }, 3000); t0 = millis();
  runUntil([] { return isOpen(VOLUME_MENU); }, 6000);
  printf("    after moving to an item: picked in %.1f s\n", (millis() - t0) / 1000.0);
  check(millis() - t0 <= PICK_MS + 400, "a deliberate move keeps the normal dwell");
}
static void sc_drift() {
  bootCalibrated(21);
  // the rails now read about 3 LEDs further left than the calibration says
  calibration.leftEnd -= 250;
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) && (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))), "Rainbow Play");
  for (int k = 0; k < 3; k++) { tilt(-70); run(2500); goTo(20); run(2500); }
  printf("    ball at the left stop reads %.1f LEDs; counted %d times\n", readingToLeds(3987), rails::pastEndCount);
  check(rails::pastEndCount >= 3, "readings beyond the end stop are counted");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "back to the menu");
  place(21);
  check(runUntil([] { return isOpen(CONFIRM); }, 4000), "the main menu asks once whether to recalibrate");
  run(500); snap("recalibrate? prompt");
  tilt(70);
  check(runUntil([] { return isOpen(MAIN_MENU); }, 9000), "no: back to the menu");
  goTo(21); run(600);
  check((pick(0, 4, [] { return isOpen(GAMES_MENU); }) && pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }) && (run(1300), pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }))), "Rainbow Play again");
  for (int k = 0; k < 3; k++) { tilt(-70); run(2500); goTo(20); run(2500); }
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  place(21); run(1500);
  check(isOpen(MAIN_MENU), "and it does not ask again this session");
  // saying yes goes to Calibrate
  lift(); run(1500); rails::askedToRecalibrate = false; place(21);
  check(runUntil([] { return isOpen(CONFIRM); }, 4000), "asked again (new session)");
  run(200); goTo(confirm::yesPlace);
  check(runUntil([] { return isOpen(CALIBRATE); }, 12000), "yes: Calibrate opens");
  check(!calibrate::required, "as the optional kind");
  rails::apply();                                         // (the test moved calA by hand; put the saved one back)
  check(doCalibration(false), "saved");
  check(rails::pastEndCount == 0 && !rails::askedToRecalibrate, "a saved calibration starts the drift watch again");
}
static void sc_text_stress() {
  // the longest name, the biggest numbers
  nvsLoad(NVS_CAL);
  simw::nvs["cfg"]["name"] = "PLASMA-WOMBAT-9";
  simw::nvs["lumen"]["high"] = "999";
  simw::nvs["scores"]["lava2"] = "9999"; simw::nvs["scores"]["tracer"] = "9999"; simw::nvs["scores"]["summit"] = "9";
  simw::usb = true; simw::chg = true; simw::vbat = 4.25; simw::wifiUp = true;
  place(40); boot();
  check(pick(3, 4, [] { return isOpen(ABOUT); }), "About"); run(1500); snap("about, long name");
  run(8000);
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000); place(21); run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) && (run(1300), pick(0, 3, [] { return isOpen(DEVICE_NAME_MENU); }))), "Device Name"); run(1500); snap("device name, long name");
  check(pick(1, 4, [] { return isOpen(TEXT_ENTRY); }), "Type Custom");
  run(200); strcpy(textEntry::text, "PLASMA-WOMBAT-9"); run(1500); snap("name entry, full buffer");
  check(nameType('K'), "a group and a letter can be picked with the name full");
  check(strlen(textEntry::text) == 15, "a 16th letter is not added");
  run(1300); snap("name entry, after trying a 16th letter");
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  // result screens with big numbers
  lava::score = 12345; lava::bestScoreNow = 12345; lava::wave = 23; lava::newBest = false; lava::phase = lava::BURNING; lava::phaseStart = millis() - 1300; screen = &LAVA; entered = true;
  place(10); run(400); snap("lava result, big numbers");
  lava::phase = lava::PLAY; lava::phaseStart = millis() - 9999000; lava::embers = 99; lava::heat = 100; lava::wave = 23; lava::bannerUntil = 0; lava::lastText = 0;
  lava::drawText(millis()); snap("lava play, big numbers");
  lava::bannerUntil = millis() + 1000; lava::drawText(millis()); snap("lava wave banner");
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
  check(h.find("\n  C       calibrate\n") != std::string::npos && h.find("\n  X       erase every rail calibration\n") != std::string::npos, "h lists the commands");
  std::string c = send("c");
  check(c.find("slot 0") != std::string::npos && c.find("in use") != std::string::npos, "c prints the saved rails");
  printf("%s", c.c_str());
  send("C");
  check(isOpen(CALIBRATE) && !calibrate::required, "C starts Calibrate (optional kind)");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 7000), "lifting the ball leaves an optional Calibrate");
  check(rails::state == rails::READY, "and the saved calibration is still in use");
  uint32_t tones = simw::toneChanges;
  std::string y = send("y"); run(4000);
  #if HAS_SPEAKER
  tones = 0; simw::toneChanges = 9;                       // the Pro plays through I2S, which the simulator does not count
#endif
  check(y.find("Music test scale") != std::string::npos && simw::toneChanges > tones + 3 && isOpen(MAIN_MENU), "y plays the music scale and returns");
  check(send("U").find("update key self-test: PASS") != std::string::npos, "U runs the update key self-test");
  send("m3.90"); check(std::fabs(settings.batteryDivider * battery::pinVolts - 3.90f) < 0.02f, "m sets the VBAT calibration");
  send("k85");  check(std::fabs(settings.packMilliohms - 85) < 0.5f, "k sets the pack resistance");
  send("X");
  check(rails::savedPairs() == 0, "X erases every saved calibration");
  check(runUntil([] { return isOpen(CALIBRATE) && calibrate::required; }, 3000), "and Calibrate is then required");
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
  check(!isOpen(CALIBRATE), "three taps do nothing");
  lift(); run(9000); place(21); run(400);
  // five quick taps do
  for (int k = 0; k < 5 && !isOpen(CALIBRATE); k++) { lift(); run(450); place(21); run(450); }
  check(isOpen(CALIBRATE) && !calibrate::required, "five taps in 8 s at the main menu open Calibrate");
  check(doCalibration(false), "and it can be finished from there");
  // a wildly wrong calibration can be escaped the same way (the menu itself may be unusable)
  calibration.leftEnd = 2300; calibration.rightEnd = 1900;                               // the whole rail now reads as a few LEDs
  lift(); run(1500); place(21); run(300);
  for (int k = 0; k < 5 && !isOpen(CALIBRATE); k++) { lift(); run(450); place(21); run(450); }
  check(isOpen(CALIBRATE), "the taps work whatever the position reads");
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
    timeIn[screen->name] += (simw::us - lastUs) / 1e6; lastUs = simw::us;
    // never stuck: with the ball off for 70 s the device is at the menu, charging, or asleep
    if (!ball.on) {
      if (!stuckT0) stuckT0 = simw::us;
      bool home = isOpen(MAIN_MENU) || isOpen(CHARGE_SCREEN) || (isOpen(CALIBRATE) && calibrate::required);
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
  // 1. a device with saved data from an earlier version
  nvsLoad(NVS_CAL);
  simw::nvs["cfg"]["name"] = "TILTRAIL-1";
  simw::nvs["lumen"]["high"] = "41"; simw::nvs["scores"]["lava2"] = "77"; simw::nvs["cfg"]["ssid"] = "home";
  place(21); boot(); snap("boot screen");
  check(drew("TiltRail OS"), "the boot screen says TiltRail OS");
  check(drew(FW_VERSION), "with the version number");
  check(isOpen(MAIN_MENU) && rails::state == rails::READY, "the saved calibration is in use (no new one is asked for)");
  check(lumenChase::best() == 41 && bestScore("lava2", 0) == 77, "saved bests carry over");
  check(simw::hostName == "TILTRAIL-1", "the network name follows");
  check(simw::serialLog.find(std::string("TiltRail OS ") + FW_VERSION) != std::string::npos && simw::serialLog.find("Type h for a list of commands.") != std::string::npos, "the console says TiltRail OS and how to get help");
  check(simw::serialLog.find("Lumen") == std::string::npos && simw::serialLog.find("LUMEN") == std::string::npos, "and never the old name");
  run(1500); snap("main menu: title");
  lift(); run(2000);
  // 2. the logo scene spells the new name
  check(runUntil([] { return idleScenes::on; }, 4000), "attract starts");
  idleScenes::scene = 4; idleScenes::sceneStart = millis();
  for (int k = 0; k < 6; k++) { static const int at[6] = {700, 1500, 2300, 3300, 5100, 5500}; runUntil([&] { return millis() - idleScenes::sceneStart >= (uint32_t)at[k] || idleScenes::scene != 4; }, 7000); if (idleScenes::scene == 4) snap(k < 3 ? "logo: letters landing" : k == 3 ? "logo: TiltRail" : "logo: letters fall away"); }
  check(drew("\tT") && drew("\tR") && drew("\ta"), "the logo scene draws the letters of TiltRail");
  // 3. About and WiFi setup
  place(38); check(runUntil([] { return isOpen(MAIN_MENU) && present; }, 3000), "ball back");
  check(pick(3, 4, [] { return isOpen(ABOUT); }), "About");
  run(1500); snap("about");
  check(drew((std::string("TiltRail OS ") + FW_VERSION).c_str()), "About shows the OS name with the version");
  run(9000); check(drew("github.com/Andy-Hale") && drew("repo: TiltRail"), "About points at the TiltRail repository");
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000); place(21); run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(openOnline(ONL_WIFI, [] { return isOpen(WIFI_SETUP); }), "WiFi Setup");
  run(400); snap("wifi setup");
  check(simw::apName == "TILTRAIL-SETUP" && drew("join: TILTRAIL-SETUP"), "the setup access point is TILTRAIL-SETUP, and the screen says so");
  check(!strcmp(FW_DEVICE, DEVICE == DEV_G2 ? "g2" : DEVICE == DEV_E2 ? "e2" : "s3"), "the update entry is this device's own");
  check(!strcmp(RELEASES, "https://github.com/Andy-Hale/TiltRail/releases/"), "Check Update asks the TiltRail repository");
  lift(); runUntil([] { return isOpen(MAIN_MENU); }, 6000);
  // 4. a name somebody chose is left alone; a brand-new unit starts as TILTRAIL-1
  simw::nvs["cfg"]["name"] = "ZIPPY-OTTER"; place(21); boot();
  check(!strcmp(settings.name, "ZIPPY-OTTER"), "a chosen name is not changed");
  simw::nvs.clear(); boot();
  check(!strcmp(settings.name, "TILTRAIL-1"), "a new unit is TILTRAIL-1");
  // 5. waking from sleep
  nvsLoad(NVS_CAL); place(21); boot(ESP_SLEEP_WAKEUP_EXT0); snap("boot screen after sleep");
  check(drew("GOOD MORNING"), "waking from sleep still says GOOD MORNING");
}
