// v9.1.0: Score Sync (Settings > Online > Score Sync) and the Leaderboard screen.
// The relay and the real signing code are not in the simulator: a POST is kept in
// simw::lastPostBody and answered with simw::postCode / postAnswer, and "signing" keeps the
// text in simw::lastSigned. tests/crypto checks the real signing code against the relay.
// scores_fixture.h was written by the relay's own serialize(), with sample boards.
#include "scores_fixture.h"

static void forgetText(const char* screenName) {          // so drew() tells what a screen shows now
  std::string pre = std::string(screenName) + "\t";
  for (auto it = simw::strings.begin(); it != simw::strings.end();)
    if (it->rfind(pre, 0) == 0) it = simw::strings.erase(it); else ++it;
}
static std::string stdB64(const uint8_t* p, int n) {      // a second base64, to check the firmware's own
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o;
  for (int i = 0; i < n; i += 3) {
    int b0 = p[i], b1 = i + 1 < n ? p[i + 1] : 0, b2 = i + 2 < n ? p[i + 2] : 0;
    o += T[b0 >> 2]; o += T[(b0 & 3) << 4 | b1 >> 4];
    o += i + 1 < n ? T[(b1 & 15) << 2 | b2 >> 6] : '='; o += i + 2 < n ? T[b2 & 63] : '=';
  }
  return o;
}
static bool openSync() {
  return pick(2, 4, [] { return isOpen(SETTINGS_MENU); }) && openOnline(ONL_SYNC, [] { return isOpen(SCORE_SYNC); });
}
static bool sendNow() { return pick(2, 4, [] { return scoreSync::phase == scoreSync::DONE; }); }
static bool backToList() { return runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::MENU; }, 6000); }
#if DEVICE == DEV_BENCH
#define SYNC_GEOM "bench"
#define SYNC_HW "BENCH"
#else
#define SYNC_GEOM "g2"
#define SYNC_HW (DEVICE == DEV_E2 ? "E2" : "G2")
#endif
static std::string signedText(const char* tag, const char* scores) { return std::string("tiltrail-score-v1|") + tag + "|" + SYNC_HW + "|" FW_NUMBER "|" SYNC_GEOM "|" + scores; }
// does the list show this text when the ball is on that item?
static bool itemSays(int item, const char* text) { goTo(segCenter(item, 4)); run(900); return drew(text); }

static void sc_score_sync() {
  bootCalibrated(21);
  simw::wifiUp = true; simw::postCode = 200; simw::postAnswer = "ok\nrecall 3 12 14 BOB\n";
  check(!scoreSync::on && !scoreSync::tag[0] && !scoreSync::hasKey, "a new device: Score Sync is off, with no tag and no key");

  // ---- off: nothing leaves the device
  saveBestScore("recall", 7); goScreen(MAIN_MENU); run(1500);
  check(simw::posts == 0 && isOpen(MAIN_MENU), "off: a new best is not sent");
  check(openSync(), "Settings > Online > Score Sync");
  run(1300); snap("score sync: off");
  check(drew("SCORE SYNC") && itemSays(0, "Sync: Off") && itemSays(1, "Tag: (none)") && itemSays(3, "< Back") && itemSays(2, "Send Now"), "the screen's items");
  check(sendNow(), "Send Now while off");
  check(drew("SYNC IS OFF") && simw::posts == 0, "says it is off, and sends nothing");
  check(backToList(), "and goes back to the list");

  // ---- turning it on asks for a tag first
  check(pick(0, 4, [] { return isOpen(TEXT_ENTRY); }), "Sync, with no tag yet, opens the tag entry");
  run(1300); snap("tag entry");
  check(drew("tag: _") && textEntry::lettersOnly, "the entry screen asks for a tag");
  check(nameType('A'), "A");
  check(nameDone([] { return isOpen(SCORE_SYNC); }), "DONE with one letter goes back");
  check(!scoreSync::on && !scoreSync::tag[0] && simw::syncKeysMade == 0, "and nothing is turned on");
  run(1300);
  check(pick(0, 4, [] { return isOpen(TEXT_ENTRY); }), "Sync again");
  run(1300);
  check(nameType('A'), "A");
  check(nameType('J'), "J");
  check(nameType('Z') && !strcmp(textEntry::text, "AJZ"), "Z (alone on the second page)");
  check(pick(4, 6, [] { return textEntry::secondPage == 1; }), "More"); run(1300); snap("tag entry: second page");
  check(pick(2, 4, [] { return (int)strlen(textEntry::text) == 2; }), "DELETE removes the Z"); run(1300);
  check(pick(3, 4, [] { return textEntry::secondPage == 0; }), "< Back"); run(1300);
  check(nameType('H'), "H");
  check(nameType('Y') && !strcmp(textEntry::text, "AJH"), "a fourth letter is not taken");
  snap("tag entry: AJH");
  check(nameDone([] { return isOpen(SCORE_SYNC); }), "DONE");
  check(scoreSync::on && !strcmp(scoreSync::tag, "AJH") && scoreSync::hasKey && simw::syncKeysMade == 1, "the tag is kept, Sync is on, the key pair is made once");
  check(!strcmp(scoreSync::deviceId, "5150abcdef01"), "the device knows its public id");
  check(simw::nvs["sync"]["tag"] == "AJH" && simw::nvs["sync"]["on"] == "1" && simw::nvs["sync"]["priv"].size() == 64 && simw::nvs["sync"]["pub"].size() == 130, "all of it is saved");
  check(simw::posts == 0, "nothing is sent until the menu comes back or Send Now is picked");
  run(1300); snap("score sync: on");
  check(itemSays(0, "Sync: On") && itemSays(1, "Tag: AJH"), "the list shows On and the tag");

  // ---- Send Now: one waiting score
  check(sendNow(), "Send Now");
  check(simw::posts == 1 && simw::lastPostUrl == SCORE_SERVER, "one request, to the relay");
  check(simw::lastSigned == signedText("AJH", "recall:1:7"), "the signed text is what the relay expects");
  uint8_t fpriv[32], fpub[65], fsig[64]; simw::syncKeyMake(fpriv, fpub); simw::syncKeysMade--; simw::syncSign("", fsig); simw::lastSigned = signedText("AJH", "recall:1:7");
  std::string want = std::string("{\"v\":1,\"tag\":\"AJH\",\"hw\":\"") + SYNC_HW + "\",\"fw\":\"" FW_NUMBER "\",\"geom\":\"" SYNC_GEOM "\",\"scores\":[[\"recall\",1,7]],\"pub\":\"" +
                     stdB64(fpub, 65) + "\",\"sig\":\"" + stdB64(fsig, 64) + "\"}";
  if (simw::lastPostBody != want) printf("    body: %s\n    want: %s\n", simw::lastPostBody.c_str(), want.c_str());
  check(simw::lastPostBody == want, "the request's text, byte for byte (and the firmware's base64)");
  snap("score sync: sent");
  check(drew("SCORES SENT") && drew("RECALL: rank 3 of 12"), "the answer is shown: rank 3 of 12");
  check(scoreSync::sent[2] == 7 && simw::nvs["sync"]["recall"] == "7", "the device remembers what the relay has");
  check(backToList(), "back to the list after the message");
  check(sendNow() && drew("NOTHING NEW") && simw::posts == 1, "Send Now again: nothing new, no request");
  check(backToList(), "back to the list");

  // ---- after a game with new bests: sent when the menu comes back
  lumenChase::saveBest(120); saveBestScore("lava2", 300); saveBestScore("summit", 21); saveBestScore("mp3", 251);
  saveBestScore("tracer", 0); saveBestScore("mp0", 5);                                 // nothing, and a time below the limit: not sent
  simw::postAnswer = "ok\nchase 2 5 1500 BOB\nlava 1 3 300 AJH\nsummit 0 20 19 KIM\nalong3 old\n";
  check(pick(3, 4, [] { return isOpen(ONLINE_MENU); }), "Back"); run(1300);
  check(pick(4, 5, [] { return isOpen(SETTINGS_MENU); }), "Back from Online"); run(1300);
  forgetText("Score Sync");
  check(pick(SET_BACK, SET_N, [] { return !isOpen(SETTINGS_MENU); }), "Back from Settings");
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000), "at the menu, the waiting scores are sent first");
  check(simw::posts == 2 && simw::lastSigned == signedText("AJH", "chase:1:120,lava:1:300,summit:1:21,along3:1:251"), "four scores in one request, in the games' order");
  { FILE* f = fopen((outDir + "/sync_post_body.json").c_str(), "w"); fputs(simw::lastPostBody.c_str(), f); fclose(f);
    f = fopen((outDir + "/sync_post_signed.txt").c_str(), "w"); fputs(simw::lastSigned.c_str(), f); fclose(f); }
  snap("score sync: after a game");
  check(drew("SCORES SENT") && drew("4 scores. LAVA: rank") && drew("1 of 3"), "the best rank is shown");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "then the main menu");
  check(scoreSync::sent[0] == 120 && scoreSync::sent[1] == 300 && scoreSync::sent[3] == 21 && scoreSync::sent[8] == 251, "all four are marked as sent, also the one with old rules and the one off the board");
  run(6000);
  goScreen(GAMES_MENU); run(1500); goScreen(MAIN_MENU); run(1500);
  check(simw::posts == 2, "nothing is sent twice");

  // ---- the relay refuses
  saveBestScore("recall", 9); simw::postCode = 400; simw::postAnswer = "err tag tag not allowed\n";
  scoreSync::quietUntil = millis(); forgetText("Score Sync");
  goScreen(GAMES_MENU);
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000), "a new best: sent when the games list comes back");
  snap("score sync: refused");
  check(simw::posts == 3 && drew("NOT ACCEPTED") && drew("tag not allowed"), "a refusal shows the relay's reason");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 6000), "then back to the games list");
  // the ball is lifted while the message shows: the menu comes back, and Score Sync opened by hand later is the list
  saveBestScore("recall", 10); scoreSync::quietUntil = millis(); simw::postCode = 200; simw::postAnswer = "ok\nrecall 2 12 14 BOB\n";
  goScreen(MAIN_MENU);
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000) && simw::posts == 4, "another new best is sent at the menu");
  goScreen(MAIN_MENU); run(800);
  goScreen(SCORE_SYNC); run(800);
  check(isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::MENU && simw::posts == 4, "leaving in the middle of the message does no harm");
  goScreen(GAMES_MENU); run(800);
  saveBestScore("recall", 11); simw::postCode = 400; simw::postAnswer = "err tag tag not allowed\n"; scoreSync::quietUntil = millis();
  goScreen(GAMES_MENU);
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000) && simw::posts == 5, "and a refusal again");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 6000), "back to the games list");
  check(scoreSync::sent[2] == 10 && scoreSync::isWaiting(2), "the refused score still waits");
  goScreen(MAIN_MENU); run(2000); goScreen(GAMES_MENU); run(2000);
  check(simw::posts == 5, "but it is not tried again at once");

  // ---- no answer: after a game it says nothing; Send Now says so
  simw::postCode = -1; scoreSync::quietUntil = millis();
  goScreen(MAIN_MENU); run(2500);
  check(simw::posts == 6 && isOpen(MAIN_MENU) && !drew("NOT SENT"), "no answer after a game: no message, the menu comes back");
  goScreen(MAIN_MENU); run(2000);
  check(simw::posts == 6, "and no second try for a while");
  check(openSync(), "Score Sync again"); run(1300);
  check(sendNow() && simw::posts == 7 && drew("NOT SENT"), "Send Now with no answer says so");
  check(backToList(), "back to the list");
  simw::wifiUp = false;
  check(sendNow() && simw::posts == 7 && drew("NO WIFI"), "Send Now without WiFi");
  check(backToList(), "back to the list");
  check(!sendNewScores(MAIN_MENU), "and nothing is tried by itself without WiFi");
  simw::wifiUp = true;

  // ---- a failed signature sends nothing
  simw::signOk = false; simw::postCode = 200;
  check(sendNow() && simw::posts == 7 && drew("SYNC ERROR"), "if signing fails, nothing is sent");
  check(backToList(), "back to the list");
  simw::signOk = true;

  // ---- a new tag is sent with every score
  scoreSync::useTag("ZED");
  check(scoreSync::tagIsNew && scoreSync::isWaiting(0) && scoreSync::isWaiting(1), "a new tag makes every score wait again");
  simw::postAnswer = "ok\nchase 2 5 1500 BOB\nlava 1 3 300 ZED\nrecall 2 12 14 BOB\nsummit 0 20 19 KIM\nalong3 old\n";
  forgetText("Score Sync");
  check(sendNow() && simw::posts == 8, "Send Now");
  check(simw::lastSigned == signedText("ZED", "chase:1:120,lava:1:300,recall:1:11,summit:1:21,along3:1:251"), "all five scores, with the new tag");
  check(drew("5 scores. LAVA: rank") && drew("1 of 3"), "the answer");
  check(!scoreSync::tagIsNew && !scoreSync::anyWaiting() && simw::nvs["sync"]["tagd"] == "0", "then nothing waits");
  check(backToList(), "back to the list");
  run(1300); check(itemSays(1, "Tag: ZED"), "the list shows the new tag");

  // ---- restart: everything is still there, and no second key is made
  scoreSync::on = false; scoreSync::tag[0] = 0; scoreSync::hasKey = false; scoreSync::deviceId[0] = 0; for (int& v : scoreSync::sent) v = 0;
  scoreSync::load();
  check(scoreSync::on && !strcmp(scoreSync::tag, "ZED") && scoreSync::hasKey && scoreSync::sent[0] == 120 && scoreSync::sent[2] == 11 && !strcmp(scoreSync::deviceId, "5150abcdef01"), "after a restart the setting, tag, key and sent scores are back");
  check(scoreSync::makeKey() && simw::syncKeysMade == 1, "the key pair is made only once");

  // ---- off again
  check(pick(0, 4, [] { return !scoreSync::on; }), "Sync turns it off");
  check(simw::nvs["sync"]["on"] == "0", "saved");
  saveBestScore("recall", 12); goScreen(MAIN_MENU); run(2000);
  check(simw::posts == 8, "off: nothing is sent");
}

static int wantGame = 0;
static bool rollToGame(int g) {                            // roll there and let the ball settle
  wantGame = g; goTo(segCenter(g, 11));
  bool ok = runUntil([] { return leaderboard::board == wantGame; }, 6000);
  run(700); return ok && leaderboard::board == g;
}
static void sc_leaderboard() {
  bootCalibrated(21);
  std::string fx = SCORES_FIXTURE;
  auto swap = [&](const char* a, const char* b) { for (size_t p; (p = fx.find(a)) != std::string::npos;) fx.replace(p, strlen(a), b); };
  swap("@MINE@", SYNC_GEOM); swap("@OTHER@", !strcmp(SYNC_GEOM, "g2") ? "bench" : "g2");
  strcpy(scoreSync::tag, "AJH"); scoreSync::makeKey();                         // this device is 5150abcdef01 on the boards

  // the reader alone
  check(leaderboard::readFile(String(fx.c_str())) == 3, "three boards for these rails are found (the other rails' board is left out)");
  check(leaderboard::boards[0].entries == 6 && leaderboard::boards[2].entries == 2 && leaderboard::boards[8].entries == 1 && leaderboard::boards[1].entries == 0, "the number of entries on each board");
  check(!strcmp(leaderboard::boards[0].top[0].tag, "BOB") && leaderboard::boards[0].top[0].score == 1840 && !strcmp(leaderboard::boards[0].top[3].tag, "MAX"), "the top rows");
  check(leaderboard::boards[0].myRank == 6 && leaderboard::boards[0].myScore == 320 && leaderboard::boards[2].myRank == 1 && leaderboard::boards[8].myRank == 0, "this device's own ranks");
  check(leaderboard::readFile(String("")) == 0 && leaderboard::readFile(String("{\"boards\":{\n\"chase." SYNC_GEOM "\":[\n{\"tag\":\"A\n]\n}}")) == 1 && leaderboard::boards[0].entries == 0, "broken text does no harm");

  // the screen: the second item of the main menu
  simw::wifiUp = false; goScreen(MAIN_MENU); run(1300);
  check(pick(1, 4, [] { return isOpen(LEADERBOARD); }), "Leaderboard, on the main menu");
  run(600); check(drew("NO WIFI"), "without WiFi it says so");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "and goes back to the main menu");
  simw::wifiUp = true; simw::boardsText = ""; run(1300);
  check(pick(1, 4, [] { return isOpen(LEADERBOARD); }), "Leaderboard");
  run(900); check(drew("NOT LOADED"), "a failed download says so");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "and goes back");
  simw::boardsText = fx; run(1300);
  check(pick(1, 4, [] { return isOpen(LEADERBOARD); }), "Leaderboard");
  check(runUntil([] { return leaderboard::phase == leaderboard::SHOWING; }, 3000) && strstr(simw::lastUrl.c_str(), "TiltRail-scores/main/docs/scores.json"), "it reads scores.json from the scores repo");
  forgetText("Leaderboard"); check(rollToGame(0), "roll to game 0"); snap("leaderboard: Lumen Chase");
  check(leaderboard::board == 0 && drew("LUMEN CHASE") && drew(" 1 BOB") && drew("1840") && drew(" 3 ZED"), "Lumen Chase: the top rows");
  check(drew("> 6 AJH") && drew("320") && !drew("MAX") && !drew("XXX"), "this device is further down: it takes the last row, marked");
  check(drew("roll: games   lift: leave"), "the hint");
  forgetText("Leaderboard"); check(rollToGame(2), "roll to game 2"); snap("leaderboard: Recall");
  check(leaderboard::board == 2 && drew("RECALL") && drew("> 1 AJH") && drew(" 2 BOB"), "roll to Recall: this device leads");
  forgetText("Leaderboard"); check(rollToGame(8), "roll to game 8"); snap("leaderboard: Play Along");
  check(drew("ALONG: Ode to Joy") && drew(" 1 KIM") && drew("25.1 s"), "a Play Along board shows a time");
  forgetText("Leaderboard"); check(rollToGame(1), "roll to game 1"); snap("leaderboard: empty board");
  check(drew("LAVA") && drew("no scores yet"), "an empty board");
  forgetText("Leaderboard"); check(rollToGame(10), "roll to game 10");
  check(leaderboard::board == 10 && drew("ALONG: Jingle Bells"), "the last game");
  check(litPixels() >= 30, "the strips show the games as segments");
  int gets = 0; { std::string u = simw::lastUrl; simw::lastUrl = ""; run(3000); gets = simw::lastUrl.empty() ? 0 : 1; simw::lastUrl = u; }
  check(gets == 0, "the file is read once, not again and again");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
}

// v9.2.0: the menus after the reorganization. No list has more than 6 items; long lists have two pages.
static void sc_menus_v92() {
  bootCalibrated(21);
  check(PICK_MS == 3000, "a menu picks after 3.0 s on an item");
  // Games and More Games
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }) && gamesMenu::list.page == 0, "Games"); run(1300);
  check(!drew("MORE GAMES") && drew("Lumen Chase"), "the first page");
  check(pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }), "More Games"); run(1300); snap("more games");
  check(isOpen(GAMES_MENU) && drew("MORE GAMES"), "the second page");
  check(pick(4, N_GAMES2, [] { return gamesMenu::list.page == 0; }) && isOpen(GAMES_MENU), "< Back goes to the first page"); run(1300);
  check(pick(4, N_GAMES, [] { return gamesMenu::list.page == 1; }), "More Games again"); run(1300);
  check(pick(3, N_GAMES2, [] { return isOpen(RAINBOW_PLAY); }), "Rainbow Play opens from More Games");
  lift(); check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball: the main menu"); place(21); run(300);
  check(pick(0, 4, [] { return isOpen(GAMES_MENU); }) && gamesMenu::list.page == 0, "Games from the main menu starts on the first page"); run(1300);
  check(pick(5, N_GAMES, [] { return isOpen(MAIN_MENU); }), "< Back"); run(1300);
  // Settings > Device
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings"); run(1300);
  check(pick(SET_DEVICE, SET_N, [] { return isOpen(DEVICE_MENU); }), "Device"); run(1300); snap("device");
  check(drew("DEVICE"), "the Device list");
  check(pick(2, 3, [] { return isOpen(SETTINGS_MENU); }), "< Back"); run(1300);
  // Tools > Reset Scores, two pages
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools"); run(1300);
  check(pick(4, 6, [] { return isOpen(RESET_SCORES_MENU); }) && resetScoresMenu::list.page == 0, "Reset Scores"); run(1300);
  check(pick(4, 6, [] { return resetScoresMenu::list.page == 1; }), "More"); run(1300);
  check(pick(3, 4, [] { return resetScoresMenu::list.page == 0; }), "< Back to the first page"); run(1300);
  check(pick(2, 6, [] { return isOpen(CONFIRM); }) && !strcmp(confirm::subject, "Recall"), "Recall asks about Recall");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 20000), "not answered: back to Tools"); run(1300);
  check(pick(4, 6, [] { return isOpen(RESET_SCORES_MENU); }) && resetScoresMenu::list.page == 0, "Reset Scores starts on its first page"); run(1300);
  check(pick(4, 6, [] { return resetScoresMenu::list.page == 1; }), "More"); run(1300);
  check(pick(1, 4, [] { return isOpen(CONFIRM); }) && !strcmp(confirm::subject, "Tracer"), "Tracer (second page) asks about Tracer");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 20000), "back to Tools"); run(1300);
  check(pick(4, 6, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores"); run(1300);
  check(pick(4, 6, [] { return resetScoresMenu::list.page == 1; }), "More"); run(1300);
  check(pick(2, 4, [] { return isOpen(CONFIRM); }) && !strcmp(confirm::subject, "All games"), "All games asks about all games");
  check(runUntil([] { return isOpen(TOOLS_MENU); }, 20000), "back to Tools");
  // Music: the songs in two pages
  goScreen(MAIN_MENU); run(300);
  check(openGame(MUSIC), "Music"); run(1300);
  check(pick(0, 4, [] { return music::phase == music::CHOOSE_SONG; }) && music::songList.page == 0, "Play Along: the first song page"); run(1300);
  check(pick(4, 6, [] { return music::songList.page == 1; }), "More Songs"); run(1300); snap("more songs");
  check(pick(2, 3, [] { return music::songList.page == 0; }), "< Back to the first page"); run(1300);
  check(pick(4, 6, [] { return music::songList.page == 1; }), "More Songs"); run(1300);
  check(pick(1, 3, [] { return music::phase == music::INTRO; }) && music::songNumber == 5, "Jingle Bells is the sixth song");
}
