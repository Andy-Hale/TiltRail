// TiltRail OS simulator: scenarios for v9.0.0 - the E2, Recall, the rear strip, sound.

// ================================================================= THE DEVICE
static void sc_device() {
  bootCalibrated(21);
  const char* want = DEVICE == DEV_G2 ? " G2" : DEVICE == DEV_E2 ? " E2" : "";
  check(std::string(FW_VERSION) == std::string(FW_NUMBER) + want, "the version names the device");
  check(drew((std::string("TiltRail OS")).c_str()), "the boot screen says TiltRail OS");
#if DEVICE == DEV_BENCH
  check(END_STOP_LEDS == 0.0f && !HANDHELD, "bench: bench rails, OLED pins-up");
#else
  check(END_STOP_LEDS == 0.10f && HANDHELD, "a handheld: the G2 rail geometry, OLED turned");
#endif
#if DEVICE == DEV_E2
  check(HAS_SPEAKER && simw::audioOn, "the E2 plays through the speaker's audio task");
#endif
#if DEVICE == DEV_G2
  check(!simw::audioOn, "the G2 has no audio task (buzzer)");
#endif
  double e = positionError(); printf("    worst position error %.2f LED\n", e);
  check(e < 0.35, "position is within 0.35 LED everywhere");
}

// ================================================================= RECALL
static std::vector<int> recallForce;                     // when set, the sequence the next games will use
static void recallPlayer() {
  using namespace recall;
  if (!isOpen(RECALL)) return;
  if (!recallForce.empty() && phase == WATCH && step == 0 && length <= (int)recallForce.size()) sequence[length - 1] = (uint8_t)recallForce[length - 1];
  if (phase != REPEAT) return;
  int want = sequence[step];
  if (mustLeave == want) {                         // roll out of the pad first, toward a neighbour
    int nb = want > 0 ? want - 1 : want + 1;
    goTo(want > nb ? padLeds(want).first - 2.2 : padLeds(want).last + 2.2);
  } else goTo(padLeds(want).first + 4.5);
}
static void sc_recall() {
  bootCalibrated(21);
  check(openGame(RECALL), "Recall opens");
  run(900); snap("recall: how to play");
  recallForce = {2, 2, 2, 0, 3, 3, 1, 1, 0};             // repeats on purpose: the same pad two and three times running
  perLoop = recallPlayer;
  check(runUntil([] { return recall::phase == recall::WATCH; }, 5000), "the first sequence plays");
  run(900); snap("recall: watch");
  check(runUntil([] { return recall::phase == recall::REPEAT; }, 5000), "then it is the player's turn");
  run(500); snap("recall: your turn");
  bool failed = false; int worst = 0;
  uint64_t end = simw::us + 400ull * 1000000;
  while (simw::us < end && recall::score < 9) {
    oneLoop();
    if (recall::phase == recall::MISTAKE) { failed = true; break; }
    if (recall::length > worst) { worst = recall::length; if (worst == 4 || worst == 8) { run(1500); char b[40]; snprintf(b, sizeof b, "recall: round %d", worst); snap(b); } }
  }
  printf("    the simulated player copied %d steps (with pads repeated 2 and 3 times in a row)\n", recall::score);
  check(!failed && recall::score >= 9, "a careful player copies a 9-step sequence with repeated colours");
  check(bestScore("recall", 0) >= 9, "the best is saved as it grows");
  // now a mistake: settle on a wrong pad
  recallForce.clear(); perLoop = nullptr;
  goTo(21.0);                                             // wait on the dark LED between two pads: from there any pad can be rolled into
  check(runUntil([] { return recall::phase == recall::REPEAT; }, 20000), "the next turn");
  { int wrong = (recall::sequence[0] + 2) % 4; goTo(recall::padLeds(wrong).first + 4.5); }
  check(runUntil([] { return recall::phase == recall::MISTAKE; }, 9000) && !recall::tooSlow, "settling on a wrong pad ends the game (the first mistake)");
  run(900); snap("recall: not quite");
  check(runUntil([] { return recall::phase == recall::RESULT; }, 4000), "the result screen");
  run(700); snap("recall: result");
  check(recall::score >= 9 && recall::bestLength == recall::score, "the score is the longest sequence copied");
  // again: a new, different sequence each game
  std::vector<std::string> seqs;
  for (int g = 0; g < 6; g++) {
    goTo(againPad.place);
    check(runUntil([] { return recall::phase == recall::WATCH && recall::length == 1; }, 9000), "rolling onto the green pad starts a new game");
    perLoop = recallPlayer;
    uint64_t e2 = simw::us + 120ull * 1000000;
    while (simw::us < e2 && recall::length < 7 && recall::phase != recall::MISTAKE) oneLoop();
    std::string q; for (int i = 0; i < 6; i++) q += (char)('0' + recall::sequence[i]);
    seqs.push_back(q);
    perLoop = nullptr;
    { int k = recall::length; runUntil([k] { return recall::phase == recall::REPEAT && recall::length == k; }, 15000); }
    level(); check(runUntil([] { return recall::phase == recall::MISTAKE; }, 12000) && recall::tooSlow, "doing nothing for too long ends the game too");
    check(runUntil([] { return recall::phase == recall::RESULT; }, 4000), "result");
  }
  std::set<std::string> uniq(seqs.begin(), seqs.end());
  printf("    six games' first six steps: %s %s %s %s %s %s\n", seqs[0].c_str(), seqs[1].c_str(), seqs[2].c_str(), seqs[3].c_str(), seqs[4].c_str(), seqs[5].c_str());
  check(uniq.size() >= 5, "every game has a new random sequence");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
  // Reset Scores lists Recall
  place(21); run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  check(pick(4, 6, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores");
  check(pick(2, 6, [] { return isOpen(CONFIRM); }), "Recall -> the guard");
  perLoop = confirmReader;
  check(runUntil([] { return !isOpen(CONFIRM); }, 40000), "confirmed");
  perLoop = nullptr;
  check(bestScore("recall", 0) == 0, "Recall's best is reset");
}
// the rules that keep one-mistake play fair
static void sc_recall_rules() {
  bootCalibrated(5);
  check(openGame(RECALL), "Recall opens");
  // 1. a ball already resting on the right pad does not count: it has to roll in
  check(runUntil([] { return recall::phase == recall::WATCH; }, 5000), "watch");
  goTo(recall::padLeds(1).first + 4.5);
  recall::sequence[0] = 1;
  check(runUntil([] { return recall::phase == recall::REPEAT; }, 6000), "your turn, with the ball resting on the pad that is wanted");
  run(3500);
  check(recall::phase == recall::REPEAT && recall::step == 0, "a resting ball is not counted");
  run(300); snap("recall: roll out, then in");
  check(drew("roll out, then in"), "the screen says to roll out and back in");
  recallForce = {1, 3}; perLoop = recallPlayer;
  check(runUntil([] { return recall::score >= 1; }, 9000), "rolling out and back in counts");
  // 2. rolling through other pads on the way is free: pad 1 -> pad 3 crosses pad 2
  check(runUntil([] { return recall::score >= 2; }, 30000), "pad 1, then pad 3: crossing pad 2 on the way is not a mistake");
  // 3. a wobble at a pad's edge is not a settle: rest on the dark LED between two pads
  perLoop = nullptr;
  check(runUntil([] { return recall::phase == recall::REPEAT && recall::length == 3; }, 15000), "round 3");
  goTo(recall::padLeds(recall::sequence[0] == 3 ? 2 : recall::sequence[0]).last + 1.0); run(5000);
  check(recall::phase == recall::REPEAT && recall::step == 0, "a ball resting between two pads counts as neither");
  // 4. every text fits the screen even with a long sequence and a 2-digit best
  recall::bestLength = 64; recall::length = 24; recall::step = 0; run(800); snap("recall: 24 steps");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "leave");
  recallForce.clear();
}

// ================================================================= THE REAR STRIP
static double rearSum() { const uint8_t* p = strip.rearPixels(); double s = 0; for (int i = 0; i < 43 * 3; i++) s += p[i]; return s; }
static void sc_rear_strip() {
  bootCalibrated(21);
  run(1200);
  check(strip.rearMode() == LedStrips::REAR_MIRROR && rearSum() > 0 && strip.rearPixels() == strip.frontPixels(), "by default the rear strip shows the front picture");
  float both = battery::stripAmps();
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) && (run(1300), pick(1, 3, [] { return isOpen(REAR_STRIP_MENU); }))), "Rear Strip");
  run(1300); snap("rear strip setting");
  goTo(segCenter(1, 2)); run(1200); snap("rear strip: Off hovered");
  check(strip.rearMode() == LedStrips::REAR_OFF && rearSum() == 0, "hovering Off shows it at once: the rear strip is dark");
  check(runUntil([] { return isOpen(DEVICE_MENU); }, 6000) && settings.rearStripOff == 1, "Off is saved (and the Device list comes back)");
  run(1200);
  check(rearSum() == 0 && litPixels() == 43, "the rear strip stays dark; the front still shows the menu");
  float one = battery::stripAmps();
  printf("    LED current in the Settings menu: %.3f A with both strips, %.3f A with the rear strip off\n", both, one);
  check(one < both, "and the strips draw less");
  // it survives a restart
  nvsSave(nvsPath("nvs_rear.txt")); simw::nvs.clear(); nvsLoad(nvsPath("nvs_rear.txt")); place(21); boot(); run(800);
  check(settings.rearStripOff == 1 && strip.rearMode() == LedStrips::REAR_OFF && rearSum() == 0, "the setting is kept over a restart");
  // a game can draw the rear strip itself, for somebody facing it
  strip.setRearMode(LedStrips::REAR_OWN);
  strip.setRearPixelColor(5, 0xFF0000);
  { const uint8_t* p = strip.rearPixels(); check(p != strip.frontPixels() && p[5 * 3 + 1] > 0 && p[5 * 3] == 0 && p[0] + p[1] + p[2] == 0, "a game can draw its own picture on the rear strip"); }
  goScreen(MAIN_MENU); run(300);
  check(strip.rearMode() == LedStrips::REAR_OFF, "changing screen ends a game's own rear picture");
  // back to Mirror
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check((pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }) && (run(1300), pick(1, 3, [] { return isOpen(REAR_STRIP_MENU); }))), "Rear Strip");
  check(pick(0, 2, [] { return isOpen(DEVICE_MENU); }) && settings.rearStripOff == 0, "Mirror is saved");
  run(800); check(rearSum() > 0, "the rear strip shows the front picture again");
}

// ================================================================= SOUND
// Speaker builds: every cue and voice is rendered to a WAV file in the output folder, and
// the mix is checked. (A G2 has the buzzer; its sounds are checked by the other scenarios.)
static void sc_sounds() {
  bootCalibrated(21);
  lift(); run(2500);                                      // no ball: the menu picks nothing, and attract mode is silent
#if !HAS_SPEAKER
  cue(CUE_STEP); run(30);
  check(simw::buzzer.duty > 0, "G2: a cue is a beep");
  run(200); check(simw::buzzer.duty == 0, "and it ends");
  cue(CUE_WAKE); run(30); check(simw::buzzer.duty == 0, "G2: a cue it leaves out is silent");
#else
  static const char* const NAMES[CUE_COUNT] = {"hover", "select", "back", "place", "error", "cancel", "success", "tick", "go", "ready",
    "step", "point", "best", "over", "warn", "wake", "sleep", "plug", "unplug", "on", "off", "volume", "level", "open"};
  auto capture = [](const std::string& name, const std::function<void()>& make, uint32_t forMs) {
    run(400); simw::audioCap.clear(); simw::audioCapOn = true;
    make(); run(forMs);
    simw::audioCapOn = false;
    int pk = 0; double e = 0; for (int16_t v : simw::audioCap) { int a = v < 0 ? -v : v; if (a > pk) pk = a; e += (double)v * v; }
    simw::wavWrite(outDir + "/sound_" + name + ".wav", simw::audioCap);
    return std::make_pair(pk, std::sqrt(e / std::max<size_t>(1, simw::audioCap.size())));
  };
  settings.volume = 4;                                         // Loud
  int quietest = 99999, loudest = 0;
  for (int c = 0; c < CUE_COUNT; c++) {
    auto r = capture(std::string("cue_") + NAMES[c], [c] { cue((Cue)c); }, 1100);
    if (r.first < quietest) quietest = r.first;
    if (r.first > loudest) loudest = r.first;
    if (r.first < 1500) printf("    cue %s is quiet: peak %d\n", NAMES[c], r.first);
  }
  printf("    24 cues at Loud: peaks from %d to %d of 32767\n", quietest, loudest);
  check(quietest > 1500, "every cue can be heard");
  check(loudest < 17000, "no cue is louder than about half of full scale");
  auto rn = capture("note_recall_pads", [] { for (int k = 0; k < 4; k++) { recall::playPad(k, 400); run(480); } }, 600);
  check(rn.first > 3000 && rn.first < 17000, "Recall's four pad notes sound, below half of full scale");
  auto rl = capture("lead_blips_and_slide", [] { beep(523, 120); run(250); beep(1046, 200); run(350); for (int i = 0; i < 100; i++) { beep((uint16_t)(120 * pow(2.0, i / 25.0))); run(20); } silence(); }, 400);
  check(rl.first > 2000 && rl.first < 17000, "the lead voice sounds");
  capture("tune_win", [] { playTune(TUNE_WIN); }, 1200);
  capture("jingles_select_back_best_over", [] { cue(CUE_SELECT); run(300); cue(CUE_BACK); run(300); cue(CUE_BEST); run(300); cue(CUE_OVER); }, 500);
  auto rz = capture("lava_sizzle", [] { for (int i = 0; i < 12; i++) { sizzle(); run(45); } }, 300);
  check(rz.first > 300, "Lava's sizzle sounds");
  music::song = &music::SONG[3]; music::buildKeys();
  capture("music_ode_to_joy_phrase", [] { static const int8_t n[15] = {4, 4, 5, 7, 7, 5, 4, 2, 0, 0, 2, 4, 4, 2, 2}; for (int i = 0; i < 15; i++) { music::play(n[i], 300, 1.0f); run(330); } }, 700);
  // many voices at once stay inside the limit
  simw::audioPeak = 0;
  capture("stress_all_voices", [] { for (int i = 0; i < 6; i++) { cue(CUE_BEST); playNote(262, 500, 1); playNote(330, 500, 1); playNote(392, 500, 1); beep(300); sizzle(); run(60); } silence(); }, 900);
  printf("    all voices at once: peak %d of 32767\n", simw::audioPeak);
  check(simw::audioPeak < 27000, "the mix is limited: several voices at once do not clip");
  // volume: each step is quieter than the one above, and Mute is silent
  int last = 99999; bool falling = true;
  for (int v = 4; v >= 1; v--) { settings.volume = (uint8_t)v; auto r = capture(std::string("volume_") + volumeMenu::ITEMS[v], [] { cue(CUE_SELECT); }, 500); if (r.first >= last) falling = false; last = r.first; }
  check(falling && last > 20, "each volume step is quieter than the one above, and Whisper still sounds");
  settings.volume = 0; auto rm = capture("volume_Mute", [] { cue(CUE_SELECT); playNote(440, 200, 1); beep(440, 100); }, 400);
  check(rm.first == 0, "Mute is silent");
  settings.volume = 3;
  printf("    %llu samples rendered in this scenario\n", (unsigned long long)simw::audioSamples);
#endif
}

// ============================================================================
// v9.0.1: the WiFi Setup page for a phone, and Settings > Online > WiFi Status
// ============================================================================
// forget what the WiFi Status screen drew so far, so drew() tells what it shows now
static void forgetStatusText() {
  for (auto it = simw::strings.begin(); it != simw::strings.end();)
    if (it->rfind("WiFi Status\t", 0) == 0) it = simw::strings.erase(it); else ++it;
}
static int greenPixels() {      // LEDs that are mostly green (the signal bar when the internet answers); bytes are G, R, B
  const uint8_t* px = strip.frontPixels(); int n = 0;
  for (int i = 0; i < 43; i++) if (px[i*3] > 2 * px[i*3+1] && px[i*3] > 2 * px[i*3+2] && px[i*3]) n++;
  return n;
}
static void sc_wifi_status() {
  bootCalibrated(21);
  // the setup page
  std::string page = std::string(wifiSetup::PAGE_TOP) + wifiSetup::FORM;
  auto has = [&](const char* text) { return page.find(text) != std::string::npos; };
  check(has("name='viewport'") && has("width=device-width"), "the setup page tells a phone to use its own width");
  check(has("font: 38px"), "its text is large");
  check(has("name='s'") && has("name='p'") && has("action='/save'"), "it sends the name and the password to /save");
  check(has("autocapitalize='none'"), "the phone does not change capital letters in the name");

  // no network saved
  settings.wifiName[0] = 0; simw::wifiUp = false;
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(openOnline(ONL_STATUS, [] { return isOpen(WIFI_STATUS); }), "Online > WiFi Status");
  run(1500); snap("wifi status: no network saved");
  check(drew("WIFI STATUS") && drew("no network saved") && drew("use WiFi Setup") && drew("internet: no"), "with no network saved it says so");
  check(greenPixels() == 0, "no green signal bar without WiFi");

  // a saved network that is out of reach
  strcpy(settings.wifiName, "Maple Street 5G"); forgetStatusText(); run(1500);
  check(drew("connecting..."), "at first it says that it is connecting");
  run(12000); snap("wifi status: not connected");
  check(drew("Maple Street 5G") && drew("not connected") && drew("internet: no"), "a saved network that is not in reach");

  // connected, and the internet answers
  simw::wifiUp = true; simw::netUp = true; simw::rssi = -58; forgetStatusText(); run(7000); snap("wifi status: connected");
  check(drew("signal: strong (-58)") && drew("internet: yes"), "connected: the signal and the internet");
  check(drew("192.168.1.50") && drew("lift the ball to leave"), "the last line shows the address and how to leave, in turn");
  int strong = greenPixels();
  check(strong >= 24 && strong <= 32, "the strips show the signal as a green bar (about 28 LEDs at -58 dBm)");

  // a weak signal, and the internet stops answering
  simw::rssi = -85; simw::netUp = false;
  run(wifiStatus::CHECK_AGAIN_MS + 3000); forgetStatusText(); run(1200); snap("wifi status: weak, no internet");
  check(drew("signal: poor (-85)") && drew("internet: no") && !drew("internet: yes"), "the next check finds that the internet is gone");
  check(greenPixels() == 0 && litPixels() >= 3, "the bar is short and no longer green");

  // a long name, and one with letters the screen can not draw
  strcpy(settings.wifiName, "A very long network name 2.4GHz"); forgetStatusText(); run(1200);
  check(drew("A very long network.."), "a long name is cut to fit the screen");
  strcpy(settings.wifiName, "Caf\xC3\xA9 WiFi"); forgetStatusText(); run(1200);
  check(drew("Caf?? WiFi"), "letters outside plain ASCII show as ?");

  // WiFi drops while the screen is open
  simw::wifiUp = false; forgetStatusText(); run(1500);
  check(drew("not connected") && drew("internet: no"), "it follows the WiFi going away");

  // leaving, as on About
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
  simw::wifiUp = true; simw::netUp = true; simw::rssi = -58;
}
