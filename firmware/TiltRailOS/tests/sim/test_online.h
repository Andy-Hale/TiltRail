// WiFi Setup, WiFi Status, Check Update, Score Sync and the Leaderboard.
//
// GitHub and the score server are pretend: the scenarios set their answers (world::manifest,
// world::boardsText, world::postAnswer). The real signatures are checked in tests/crypto.
#pragma once
#include "test_menus.h"
#include "sample_scores.h"

void openWifiSetup() {
  if (!present) {
    place(21);
    runUntil([] { return present; }, 2000);
    run(300);
  }
  if (isOpen(MAIN_MENU)) check(pick(SET_IN_MAIN, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(openOnline(ONL_WIFI, [] { return isOpen(WIFI_SETUP); }), "WiFi Setup");
  run(300);
}

SCENARIO(wifi_setup) {
  bootCalibrated(21);
  strcpy(settings.wifiName, "old network");
  strcpy(settings.wifiPassword, "old password");
  saveSettings();
  // nobody joins: lifting the ball cancels, and the saved network stays
  openWifiSetup();
  check(world::webUp && world::webRequest("/").find("<form") != std::string::npos, "a phone gets the form");
  size_t pages = world::webPages.size();
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "with no phone connected, lifting the ball cancels");
  check(!world::webUp && !strcmp(settings.wifiName, "old network"),
        "the setup network closes, and the saved one stays");
  // somebody puts the TiltRail down to type on the phone
  openWifiSetup();
  check(world::webPages.size() == pages, "the second visit doesn't register the pages again");
  world::phones = 1;
  run(1000);
  snap("wifi setup: phone connected");
  lift();
  run(30000);
  check(isOpen(WIFI_SETUP) && drew("phone connected"), "with a phone connected, WiFi Setup waits for it");
  world::phoneMs = 5000;
  run(20000);
  world::phoneMs = 0;
  check(isOpen(WIFI_SETUP), "also if every request of the phone takes 5 seconds");
  world::webRequest("/save", {{"s", ""}, {"p", ""}});
  run(2000);
  check(world::webAnswer.find("<form") != std::string::npos && !strcmp(settings.wifiName, "old network"),
        "an empty form doesn't erase the saved network");
  world::webRequest("/save", {{"s", "home"}, {"p", "short"}});
  run(2000);
  check(!strcmp(settings.wifiName, "old network"), "a password of fewer than 8 letters is refused");
  world::webRequest("/save", {{"s", "home"}, {"p", "correct horse"}});
  check(world::webAnswer.find("Saved") != std::string::npos, "the phone is told that it worked");
  bool restarted = false;
  try {
    run(3000);
  } catch (Restart&) {
    restarted = true;
  }
  check(restarted, "the device restarts");
  // after the restart: is the password right? The ball is still off.
  world::wifiUp = false;
  world::wifiProblem = WL_DISCONNECTED;
  boot();
  run(1500);
  snap("after the restart: connecting");
  check(!strcmp(settings.wifiName, "home") && !strcmp(settings.wifiPassword, "correct horse"),
        "the new login is saved");
  check(isOpen(WIFI_STATUS) && drew("connecting..."), "WiFi Status opens by itself");
  world::wifiProblem = WL_CONNECT_FAILED;
  run(6000);
  snap("after the restart: wrong password");
  check(isOpen(WIFI_STATUS) && drew("wrong password?"), "and says when the password is refused");
  world::wifiProblem = WL_NO_SSID_AVAIL;
  run(1000);
  check(drew("network not found"), "or when the network isn't there");
  world::wifiUp = true;
  run(1500);
  check(drew("internet: yes"), "or that all is well");
  place(21);
  run(1000);
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves as usual");
  world::phones = 0;
  boot();
  check(isOpen(MAIN_MENU), "the next start is a normal one");
  // an open network shouldn't stay up all night
  openWifiSetup();
  level();
  check(runUntil([] { return !isOpen(WIFI_SETUP); }, 11 * 60 * 1000) && !world::webUp,
        "WiFi Setup closes by itself after 10 minutes");
  // a name with spaces can't be a network name
  strcpy(settings.name, "MY RAIL 2");
  joinWifi();
  check(world::hostName == "MY-RAIL-2", "a device name with spaces joins the network with hyphens");
}

// LEDs that are mostly green: the signal bar when the internet answers. (The bytes are green, red, blue.)
int greenPixels() {
  const uint8_t* px = strip.frontPixels();
  int n = 0;
  for (int i = 0; i < 43; i++)
    if (px[i * 3] > 2 * px[i * 3 + 1] && px[i * 3] > 2 * px[i * 3 + 2] && px[i * 3]) n++;
  return n;
}

SCENARIO(wifi_status) {
  bootCalibrated(21);
  // the setup page
  std::string page = std::string(wifiSetup::PAGE_TOP) + wifiSetup::FORM;
  auto has = [&](const char* text) { return page.find(text) != std::string::npos; };
  check(has("name='viewport'") && has("width=device-width"), "the setup page tells a phone to use its own width");
  check(has("font: 38px"), "its text is large");
  check(has("name='s'") && has("name='p'") && has("action='/save'"), "it sends the name and the password to /save");
  check(has("autocapitalize='none'"), "the phone does not change capital letters in the name");

  // no network saved
  settings.wifiName[0] = 0;
  world::wifiUp = false;
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(openOnline(ONL_STATUS, [] { return isOpen(WIFI_STATUS); }), "Online > WiFi Status");
  run(1500);
  snap("wifi status: no network saved");
  check(drew("WIFI STATUS") && drew("no network saved") && drew("use WiFi Setup") && drew("internet: no"),
        "with no network saved it says so");
  check(greenPixels() == 0, "no green signal bar without WiFi");

  // a saved network that is out of reach
  strcpy(settings.wifiName, "Maple Street 5G");
  forgetTexts("WiFi Status");
  run(1500);
  check(drew("connecting..."), "at first it says that it is connecting");
  run(12000);
  snap("wifi status: not connected");
  check(drew("Maple Street 5G") && drew("not connected") && drew("internet: no"),
        "a saved network that is not in reach");

  // connected, and the internet answers
  world::wifiUp = true;
  world::netUp = true;
  world::rssi = -58;
  forgetTexts("WiFi Status");
  run(7000);
  snap("wifi status: connected");
  check(drew("signal: strong (-58)") && drew("internet: yes"), "connected: the signal and the internet");
  check(drew("192.168.1.50") && drew("lift the ball to leave"),
        "the last line shows the address and how to leave, in turn");
  int strong = greenPixels();
  check(strong >= 24 && strong <= 32, "the strips show the signal as a green bar (about 28 LEDs at -58 dBm)");

  // a weak signal, and the internet stops answering
  world::rssi = -85;
  world::netUp = false;
  run(wifiStatus::CHECK_AGAIN_MS + 3000);
  forgetTexts("WiFi Status");
  run(1200);
  snap("wifi status: weak, no internet");
  check(drew("signal: poor (-85)") && drew("internet: no") && !drew("internet: yes"),
        "the next check finds that the internet is gone");
  check(greenPixels() == 0 && litPixels() >= 3, "the bar is short and no longer green");

  // a long name, and one with letters the display can't draw
  strcpy(settings.wifiName, "A very long network name 2.4GHz");
  forgetTexts("WiFi Status");
  run(1200);
  check(drew("A very long network.."), "a long name is cut to fit the screen");
  strcpy(settings.wifiName, "Caf\xC3\xA9 WiFi");
  forgetTexts("WiFi Status");
  run(1200);
  check(drew("Caf?? WiFi"), "letters outside plain ASCII show as ?");

  // WiFi drops while the screen is open
  world::wifiUp = false;
  forgetTexts("WiFi Status");
  run(1500);
  check(drew("not connected") && drew("internet: no"), "it follows the WiFi going away");

  // leaving, as on About
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
  world::wifiUp = true;
  world::netUp = true;
  world::rssi = -58;
}

// The manifest.json of a release.
std::string manifestFor(const char* ver, const char* minVer = "v8.0.0", bool withDevice = true) {
  std::string m =
      std::string("{\n \"version\": \"") + ver + "\",\n \"min\": \"" + minVer + "\",\n \"notes\": \"test release\",\n";
  const char* devs[3] = {"g2", "e2", "s3"};
  for (int i = 0; i < 3; i++) {
    if (!withDevice && !strcmp(devs[i], FW_DEVICE)) continue;
    m += std::string(" \"") + devs[i] + "\": { \"file\": \"tiltrail-" + devs[i] +
         ".bin\", \"size\": 1300000, \"sha256\": \"" + std::string(64, 'a') + "\", \"sig\": \"MEUCIQDabc=\" },\n";
  }
  m += " \"end\": 0\n}\n";
  return m;
}

SCENARIO(check_update) {
  bootCalibrated(30);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  // update check with a newer release that fails to download
  world::wifiUp = true;
  world::manifest = manifestFor("v99.9.0");  // a release newer than this firmware
  world::fwResult = "not a TiltRail file";  // ...whose file fails its signature check
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE) && updates::phase == updates::ASK; }),
        "Check Update finds a newer release");
  check(world::lastUrl.find("/releases/latest/download/manifest.json") != std::string::npos,
        "it read the manifest of the latest release");
  run(1300);
  snap("update: found, install?");
  check(pick(0, 2, [] { return updates::phase == updates::DONE; }), "Install (the file is refused)");
  snap("update failed message");
  check(drew("UPDATE FAILED") && drew("not a TiltRail file"),
        "a file with a bad signature is refused, and the screen says why");
  check(world::lastFwUrl.find(std::string("/releases/download/v99.9.0/tiltrail-") + FW_DEVICE + ".bin") !=
            std::string::npos,
        "it asked for this device's own file, from that release");
  check(runUntil([] { return isOpen(ONLINE_MENU); }, 5000), "returns to Online by itself");
  world::manifest = manifestFor(std::string(FW_VERSION)
                                    .substr(0, std::string(FW_VERSION).find(' '))
                                    .c_str());  // the same version as this firmware
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update again");
  run(300);
  snap("update: up to date");
  check(drew("UP TO DATE"), "the same version is reported as up to date");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  world::manifest = manifestFor("v8.0.0");  // an older release is never offered
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update a third time");
  run(300);
  check(updates::phase != updates::ASK, "an older release is not offered");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  world::manifest = "404";  // a repository with no release yet
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update with nothing published");
  run(300);
  snap("update: nothing published");
  check(drew("NO UPDATE YET") && updates::phase == updates::DONE,
        "no release is reported as NO UPDATE YET, not as a failure");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  world::manifest = manifestFor("v99.9.0", "v8.0.0", false);  // a release with no file for this device
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update, release without this device");
  run(300);
  check(drew("NOT FOR THIS RIG") && updates::phase == updates::DONE,
        "a release with no file for this device is not offered");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  world::manifest = manifestFor("v99.9.0", "v99.0.0");  // a release that needs a newer version first
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update, release with a minimum version");
  run(300);
  check(drew("UPDATE BY USB") && updates::phase == updates::DONE,
        "a release that needs a newer starting version asks for USB");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  world::manifest = "{ \"version\": \"v99.9.0\", \"" + std::string(FW_DEVICE) +
                    "\": { \"file\": \"../x.bin\", \"size\": 5, \"sha256\": \"zz\", \"sig\": \"\" } }";
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE); }), "Check Update, damaged manifest");
  run(300);
  check(drew("CHECK FAILED") && updates::phase == updates::DONE, "a manifest that is not right is refused");
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  // a good release on a nearly flat battery, off USB: not started
  world::manifest = manifestFor("v99.9.0");
  world::fwResult = nullptr;
  world::vbat = 3.42;
  battery::volts = 0;
  run(1200);  // (0: the smoothing starts again)
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE) && updates::phase == updates::ASK; }),
        "a good release is offered");
  check(pick(0, 2, [] { return updates::phase == updates::DONE; }), "Install on a low battery");
  check(drew("PLUG IN USB"), "a low battery off USB does not start an update");
  world::vbat = 3.95;
  battery::volts = 0;
  runUntil([] { return isOpen(ONLINE_MENU); }, 5000);
  // the same release with power to spare: installed, and the device restarts
  check(openOnline(ONL_UPDATE, [] { return isOpen(CHECK_UPDATE) && updates::phase == updates::ASK; }), "offered again");
  {
    bool restarted = false;
    goTo(itemCenter(0, 2));
    try {
      runUntil([] { return false; }, 9000);
    } catch (Restart&) {
      restarted = true;
    }
    check(restarted && drew("UPDATED"), "a good, signed file is installed and the device restarts");
  }
  // the new firmware runs on trial and is confirmed once it has run a while
  world::fwTrial = true;
  world::fwConfirmed = false;
  loadNvs(CALIBRATED);
  place(21);
  boot();
  check(!world::fwConfirmed, "a new firmware is not confirmed at once");
  lift();  // (so the menu picks nothing while we wait)
  runUntil([] { return world::fwConfirmed; }, 20000);
  check(world::fwConfirmed && !world::fwTrial && millis() - updates::trialStart >= updates::TRIAL_MS,
        "it is confirmed after its trial run");
}

// A second base64 encoder, to check the firmware's own.
std::string stdB64(const uint8_t* p, int n) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o;
  for (int i = 0; i < n; i += 3) {
    int b0 = p[i], b1 = i + 1 < n ? p[i + 1] : 0, b2 = i + 2 < n ? p[i + 2] : 0;
    o += T[b0 >> 2];
    o += T[(b0 & 3) << 4 | b1 >> 4];
    o += i + 1 < n ? T[(b1 & 15) << 2 | b2 >> 6] : '=';
    o += i + 2 < n ? T[b2 & 63] : '=';
  }
  return o;
}

bool openSync() {
  return pick(2, 4, [] { return isOpen(SETTINGS_MENU); }) && openOnline(ONL_SYNC, [] { return isOpen(SCORE_SYNC); });
}

bool sendNow() {
  return pick(SYN_SEND, SYN_N, [] { return scoreSync::phase == scoreSync::DONE; });
}

bool backToList() {
  return runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::MENU; }, 6000);
}

#if DEVICE == DEV_BENCH
#define SYNC_GEOM "bench"
#define SYNC_HW "BENCH"
#else
#define SYNC_GEOM "g2"
#define SYNC_HW (DEVICE == DEV_E2 ? "E2" : "G2")
#endif
std::string signedText(const char* tag, const char* scores) {
  return std::string("tiltrail-score-v1|") + tag + "|" + SYNC_HW + "|" FW_NUMBER "|" SYNC_GEOM "|" + scores;
}

// does the list show this text when the ball is on that item?
bool itemSays(int item, const char* text) {
  goTo(itemCenter(item, SYN_N));
  run(900);
  return drew(text);
}

SCENARIO(score_sync) {
  bootCalibrated(21);
  world::wifiUp = true;
  world::postCode = 200;
  world::postAnswer = "ok\nrecall 3 12 14 BOB\n";
  check(!scoreSync::on && !scoreSync::tag[0] && !scoreSync::hasKey,
        "a new device: Score Sync is off, with no tag and no key");

  // ---- off: nothing leaves the device
  saveBestScore("recall", 7);
  goScreen(MAIN_MENU);
  run(1500);
  check(world::posts == 0 && isOpen(MAIN_MENU), "off: a new best is not sent");
  check(openSync(), "Settings > Online > Score Sync");
  run(1300);
  snap("score sync: off");
  check(drew("SCORE SYNC") && itemSays(SYN_SWITCH, "Sync: Off") && itemSays(SYN_TAG, "Tag: (none)") &&
            itemSays(SYN_BACK, "< Back") && itemSays(SYN_SEND, "Send Now"),
        "the screen's items");
  check(sendNow(), "Send Now while off");
  check(drew("SYNC IS OFF") && world::posts == 0, "says it is off, and sends nothing");
  check(backToList(), "and goes back to the list");

  // ---- turning it on asks for a tag first
  check(pick(SYN_SWITCH, SYN_N, [] { return isOpen(TEXT_ENTRY); }), "Sync, with no tag yet, opens the tag entry");
  run(1300);
  snap("tag entry");
  check(drew("tag: _") && textEntry::lettersOnly, "the entry screen asks for a tag");
  check(nameType('A'), "A");
  check(nameDone([] { return isOpen(SCORE_SYNC); }), "DONE with one letter goes back");
  check(!scoreSync::on && !scoreSync::tag[0] && world::syncKeysMade == 0, "and nothing is turned on");
  run(1300);
  check(pick(SYN_SWITCH, SYN_N, [] { return isOpen(TEXT_ENTRY); }), "Sync again");
  run(1300);
  check(nameType('A'), "A");
  check(nameType('J'), "J");
  check(nameType('Z') && !strcmp(textEntry::text, "AJZ"), "Z (alone on the second page)");
  check(pick(4, 6, [] { return textEntry::secondPage == 1; }), "More");
  run(1300);
  snap("tag entry: second page");
  check(pick(2, 4, [] { return (int)strlen(textEntry::text) == 2; }), "DELETE removes the Z");
  run(1300);
  check(pick(3, 4, [] { return textEntry::secondPage == 0; }), "< Back");
  run(1300);
  check(nameType('H'), "H");
  check(nameType('Y') && !strcmp(textEntry::text, "AJH"), "a fourth letter is not taken");
  snap("tag entry: AJH");
  check(nameDone([] { return isOpen(SCORE_SYNC); }), "DONE");
  check(scoreSync::on && !strcmp(scoreSync::tag, "AJH") && scoreSync::hasKey && world::syncKeysMade == 1,
        "the tag is kept, Sync is on, the key pair is made once");
  check(!strcmp(scoreSync::deviceId, "5150abcdef01"), "the device knows its public id");
  check(world::nvs["sync"]["tag"] == "AJH" && world::nvs["sync"]["on"] == "1" &&
            world::nvs["sync"]["priv"].size() == 64 && world::nvs["sync"]["pub"].size() == 130,
        "all of it is saved");
  check(world::posts == 0, "nothing is sent until the menu comes back or Send Now is picked");
  run(1300);
  snap("score sync: on");
  check(itemSays(SYN_SWITCH, "Sync: On") && itemSays(SYN_TAG, "Tag: AJH"), "the list shows On and the tag");

  // ---- Send Now: one waiting score
  check(sendNow(), "Send Now");
  check(world::posts == 1 && world::lastPostUrl == SCORE_SERVER, "one request, to the relay");
  check(world::lastSigned == signedText("AJH", "recall:1:7"), "the signed text is what the relay expects");
  uint8_t fpriv[32], fpub[65], fsig[64];
  world::syncKeyMake(fpriv, fpub);
  world::syncKeysMade--;
  world::syncSign("", fsig);
  world::lastSigned = signedText("AJH", "recall:1:7");
  std::string want = std::string("{\"v\":1,\"tag\":\"AJH\",\"hw\":\"") + SYNC_HW +
                     "\",\"fw\":\"" FW_NUMBER "\",\"geom\":\"" SYNC_GEOM "\",\"scores\":[[\"recall\",1,7]],\"pub\":\"" +
                     stdB64(fpub, 65) + "\",\"sig\":\"" + stdB64(fsig, 64) + "\"}";
  if (world::lastPostBody != want) printf("    body: %s\n    want: %s\n", world::lastPostBody.c_str(), want.c_str());
  check(world::lastPostBody == want, "the request's text, byte for byte (and the firmware's base64)");
  snap("score sync: sent");
  check(drew("SCORES SENT") && drew("RECALL: rank 3 of 12"), "the answer is shown: rank 3 of 12");
  check(scoreSync::sent[2] == 7 && world::nvs["sync"]["recall"] == "7", "the device remembers what the relay has");
  check(backToList(), "back to the list after the message");
  check(sendNow() && drew("NOTHING NEW") && world::posts == 1, "Send Now again: nothing new, no request");
  check(backToList(), "back to the list");

  // ---- after a game with new bests: sent when the menu comes back
  lumenChase::saveBest(120);
  saveBestScore("lava2", 300);
  saveBestScore("summit", 21);
  saveBestScore("mp3", 251);
  saveBestScore("tracer", 0);
  saveBestScore("mp0", 5);  // nothing, and a time below the limit: not sent
  world::postAnswer = "ok\nchase 2 5 1500 BOB\nlava 1 3 300 AJH\nsummit 0 20 19 KIM\nalong3 old\n";
  check(pick(3, 4, [] { return isOpen(ONLINE_MENU); }), "Back");
  run(1300);
  check(pick(4, 5, [] { return isOpen(SETTINGS_MENU); }), "Back from Online");
  run(1300);
  forgetTexts("Score Sync");
  check(pick(SET_BACK, SET_N, [] { return !isOpen(SETTINGS_MENU); }), "Back from Settings");
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000),
        "at the menu, the waiting scores are sent first");
  check(world::posts == 2 && world::lastSigned == signedText("AJH", "chase:1:120,lava:1:300,summit:1:21,along3:1:251"),
        "four scores in one request, in the games' order");
  saveText("sync_post_body.json", world::lastPostBody);  // for tests/crypto
  saveText("sync_post_signed.txt", world::lastSigned);
  snap("score sync: after a game");
  check(drew("SCORES SENT") && drew("4 scores. LAVA: rank") && drew("1 of 3"), "the best rank is shown");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "then the main menu");
  check(scoreSync::sent[0] == 120 && scoreSync::sent[1] == 300 && scoreSync::sent[3] == 21 && scoreSync::sent[8] == 251,
        "all four are marked as sent, also the one with old rules and the one off the board");
  run(6000);
  goScreen(GAMES_MENU);
  run(1500);
  goScreen(MAIN_MENU);
  run(1500);
  check(world::posts == 2, "nothing is sent twice");

  // ---- the relay refuses
  saveBestScore("recall", 9);
  world::postCode = 400;
  world::postAnswer = "err tag tag not allowed\n";
  scoreSync::quietUntil = millis();
  forgetTexts("Score Sync");
  goScreen(GAMES_MENU);
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000),
        "a new best: sent when the games list comes back");
  snap("score sync: refused");
  check(world::posts == 3 && drew("NOT ACCEPTED") && drew("tag not allowed"), "a refusal shows the relay's reason");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 6000), "then back to the games list");
  // the ball is lifted while the message shows: the menu comes back, and Score Sync opened by hand later is the list
  saveBestScore("recall", 10);
  scoreSync::quietUntil = millis();
  world::postCode = 200;
  world::postAnswer = "ok\nrecall 2 12 14 BOB\n";
  goScreen(MAIN_MENU);
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000) && world::posts == 4,
        "another new best is sent at the menu");
  goScreen(MAIN_MENU);
  run(800);
  goScreen(SCORE_SYNC);
  run(800);
  check(isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::MENU && world::posts == 4,
        "leaving in the middle of the message does no harm");
  goScreen(GAMES_MENU);
  run(800);
  saveBestScore("recall", 11);
  world::postCode = 400;
  world::postAnswer = "err tag tag not allowed\n";
  scoreSync::quietUntil = millis();
  goScreen(GAMES_MENU);
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 4000) && world::posts == 5,
        "and a refusal again");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 6000), "back to the games list");
  check(scoreSync::sent[2] == 10 && scoreSync::isWaiting(2), "the refused score still waits");
  goScreen(MAIN_MENU);
  run(2000);
  goScreen(GAMES_MENU);
  run(2000);
  check(world::posts == 5, "but it is not tried again at once");

  // ---- no answer: after a game it says nothing; Send Now says so
  world::postCode = -1;
  scoreSync::quietUntil = millis();
  goScreen(MAIN_MENU);
  run(2500);
  check(world::posts == 6 && isOpen(MAIN_MENU) && !drew("NOT SENT"),
        "no answer after a game: no message, the menu comes back");
  goScreen(MAIN_MENU);
  run(2000);
  check(world::posts == 6, "and no second try for a while");
  check(openSync(), "Score Sync again");
  run(1300);
  check(sendNow() && world::posts == 7 && drew("NOT SENT"), "Send Now with no answer says so");
  check(backToList(), "back to the list");
  world::wifiUp = false;
  check(sendNow() && world::posts == 7 && drew("NO WIFI"), "Send Now without WiFi");
  check(backToList(), "back to the list");
  check(!sendNewScores(MAIN_MENU), "and nothing is tried by itself without WiFi");
  world::wifiUp = true;

  // ---- a failed signature sends nothing
  world::signOk = false;
  world::postCode = 200;
  check(sendNow() && world::posts == 7 && drew("SYNC ERROR"), "if signing fails, nothing is sent");
  check(backToList(), "back to the list");
  world::signOk = true;

  // ---- a new tag is sent with every score
  scoreSync::useTag("ZED");
  check(scoreSync::tagIsNew && scoreSync::isWaiting(0) && scoreSync::isWaiting(1),
        "a new tag makes every score wait again");
  world::postAnswer = "ok\nchase 2 5 1500 BOB\nlava 1 3 300 ZED\nrecall 2 12 14 BOB\nsummit 0 20 19 KIM\nalong3 old\n";
  forgetTexts("Score Sync");
  check(sendNow() && world::posts == 8, "Send Now");
  check(world::lastSigned == signedText("ZED", "chase:1:120,lava:1:300,recall:1:11,summit:1:21,along3:1:251"),
        "all five scores, with the new tag");
  check(drew("5 scores. LAVA: rank") && drew("1 of 3"), "the answer");
  check(!scoreSync::tagIsNew && !scoreSync::anyWaiting() && world::nvs["sync"]["tagd"] == "0", "then nothing waits");
  check(backToList(), "back to the list");
  run(1300);
  check(itemSays(SYN_TAG, "Tag: ZED"), "the list shows the new tag");

  // ---- restart: everything is still there, and no second key is made
  scoreSync::on = false;
  scoreSync::tag[0] = 0;
  scoreSync::hasKey = false;
  scoreSync::deviceId[0] = 0;
  for (int& v : scoreSync::sent) v = 0;
  scoreSync::load();
  check(scoreSync::on && !strcmp(scoreSync::tag, "ZED") && scoreSync::hasKey && scoreSync::sent[0] == 120 &&
            scoreSync::sent[2] == 11 && !strcmp(scoreSync::deviceId, "5150abcdef01"),
        "after a restart the setting, tag, key and sent scores are back");
  check(scoreSync::makeKey() && world::syncKeysMade == 1, "the key pair is made only once");

  // ---- off again
  check(pick(SYN_SWITCH, SYN_N, [] { return !scoreSync::on; }), "Sync turns it off");
  check(world::nvs["sync"]["on"] == "0", "saved");
  saveBestScore("recall", 12);
  goScreen(MAIN_MENU);
  run(2000);
  check(world::posts == 8, "off: nothing is sent");

  // ---- sending takes 5 seconds, and the ball was lifted after the game
  scoreSync::on = true;
  scoreSync::quietUntil = millis();
  world::postMs = 5000;
  lift();
  run(1000);
  goScreen(MAIN_MENU);
  check(runUntil([] { return isOpen(SCORE_SYNC) && scoreSync::phase == scoreSync::DONE; }, 9000) && world::posts == 9,
        "the score is sent with the ball off");
  run(3000);
  check(isOpen(SCORE_SYNC), "and there is time to read the answer");
}

int wantGame = 0;

bool rollToGame(int g) {  // roll there and let the ball settle
  wantGame = g;
  goTo(itemCenter(leaderboard::placeOf(g), 11));
  bool ok = runUntil([] { return leaderboard::board == wantGame; }, 6000);
  run(700);
  return ok && leaderboard::board == g;
}

SCENARIO(leaderboard) {
  bootCalibrated(21);
  std::string fx = SAMPLE_SCORES;
  auto swap = [&](const char* a, const char* b) {
    for (size_t p; (p = fx.find(a)) != std::string::npos;) fx.replace(p, strlen(a), b);
  };
  swap("@MINE@", SYNC_GEOM);
  swap("@OTHER@", !strcmp(SYNC_GEOM, "g2") ? "bench" : "g2");
  strcpy(scoreSync::tag, "AJH");
  scoreSync::makeKey();  // this device is 5150abcdef01 on the boards

  // the reader alone
  check(leaderboard::readFile(String(fx.c_str())) == 3,
        "three boards for these rails are found (the other rails' board is left out)");
  check(leaderboard::boards[0].entries == 6 && leaderboard::boards[2].entries == 2 &&
            leaderboard::boards[8].entries == 1 && leaderboard::boards[1].entries == 0,
        "the number of entries on each board");
  check(!strcmp(leaderboard::boards[0].top[0].tag, "BOB") && leaderboard::boards[0].top[0].score == 1840 &&
            !strcmp(leaderboard::boards[0].top[3].tag, "MAX"),
        "the top rows");
  check(leaderboard::boards[0].myRank == 6 && leaderboard::boards[0].myScore == 320 &&
            leaderboard::boards[2].myRank == 1 && leaderboard::boards[8].myRank == 0,
        "this device's own ranks");
  check(leaderboard::readFile(String("")) == 0 &&
            leaderboard::readFile(String("{\"boards\":{\n\"chase." SYNC_GEOM "\":[\n{\"tag\":\"A\n]\n}}")) == 1 &&
            leaderboard::boards[0].entries == 0,
        "broken text does no harm");

  // the screen: the second item of the main menu
  world::wifiUp = false;
  goScreen(MAIN_MENU);
  run(1300);
  check(pick(1, 4, [] { return isOpen(LEADERBOARD); }), "Leaderboard, on the main menu");
  run(600);
  check(drew("NO WIFI"), "without WiFi it says so");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "and goes back to the main menu");
  world::wifiUp = true;
  world::boardsText = "";
  run(1300);
  check(pick(1, 4, [] { return isOpen(LEADERBOARD); }), "Leaderboard");
  run(900);
  check(drew("NOT LOADED"), "a failed download says so");
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "and goes back");
  world::boardsText = fx;
  run(1300);
  check(pick(1, 4, [] { return isOpen(LEADERBOARD); }), "Leaderboard");
  check(runUntil([] { return leaderboard::phase == leaderboard::SHOWING; }, 3000) &&
            strstr(world::lastUrl.c_str(), "TiltRail-scores/main/docs/scores.json"),
        "it reads scores.json from the scores repo");
  run(400);
  check(leaderboard::board == 0 || leaderboard::board == 1,
        "it opens on Lumen Chase or Lava: the ball rests where \"Leaderboard\" was in the main menu");
  check(rollToGame(4), "roll to game 4, at the left end");
  forgetTexts("Leaderboard");
  check(rollToGame(0), "roll to game 0");
  snap("leaderboard: Lumen Chase");
  check(leaderboard::board == 0 && drew("LUMEN CHASE") && drew(" 1 BOB") && drew("1840") && drew(" 3 ZED"),
        "Lumen Chase: the top rows");
  check(drew("> 6 AJH") && drew("320") && !drew("MAX") && !drew("XXX"),
        "this device is further down: it takes the last row, marked");
  check(drew("roll: games   lift: leave"), "the hint");
  forgetTexts("Leaderboard");
  check(rollToGame(2), "roll to game 2");
  snap("leaderboard: Recall");
  check(leaderboard::board == 2 && drew("RECALL") && drew("> 1 AJH") && drew(" 2 BOB"),
        "roll to Recall: this device leads");
  forgetTexts("Leaderboard");
  check(rollToGame(8), "roll to game 8");
  snap("leaderboard: Play Along");
  check(drew("ALONG: Ode to Joy") && drew(" 1 KIM") && drew("25.1 s"), "a Play Along board shows a time");
  forgetTexts("Leaderboard");
  check(rollToGame(1), "roll to game 1");
  snap("leaderboard: empty board");
  check(drew("LAVA") && drew("no scores yet"), "an empty board");
  forgetTexts("Leaderboard");
  check(rollToGame(10), "roll to game 10");
  check(leaderboard::board == 10 && drew("ALONG: Jingle Bells"), "the last game");
  check(litPixels() >= 30, "the strips show the games as segments");
  int gets = 0;
  {
    std::string u = world::lastUrl;
    world::lastUrl = "";
    run(3000);
    gets = world::lastUrl.empty() ? 0 : 1;
    world::lastUrl = u;
  }
  check(gets == 0, "the file is read once, not again and again");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
}
