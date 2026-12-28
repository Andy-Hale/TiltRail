// Score Sync: sends this device's best scores to the public leaderboard.
//
// They go to a small server (a Cloudflare Worker). It checks them and writes them to the file
// docs/scores.json on github.com/Andy-Hale/TiltRail-scores, where the source of the server is
// too, in relay/src/index.js. Both sides have to agree on three things: the ids and limits in
// BOARDS, the text that is signed (signedText), and the layout of scores.json (leaderboard.h).
//
// It is off until the owner turns it on and chooses a tag of three letters. The device makes a
// key pair of its own and signs what it sends, so nobody else can change its scores.
#pragma once
#include "games.h"
#include "internet.h"
#include "text_entry.h"
#include "wifi_setup.h"

#define SCORE_SERVER "https://tiltrail-scores.tiltrail.workers.dev/v1/score"

// Only rails of the same length share a leaderboard.
#define RAILS_NAME    (HANDHELD ? "g2" : "bench")
#define HARDWARE_NAME (DEVICE == DEV_G2 ? "G2" : DEVICE == DEV_E2 ? "E2" : "BENCH")

namespace scoreSync {
  struct Board {
    const char* id;                           // the server's name for it
    const char* title;
    int (*best)();                            // this device's best score, 0 = none yet
    int lowest, highest;                      // scores outside of these are refused
    bool lowerIsBetter;
    bool isTime;                              // in tenths of a second
    int rules = 1;                            // goes up, here and on the server, when old scores don't compare any more
  };
  const Board BOARDS[] = {
    {"chase",  "LUMEN CHASE", lumenChase::best, 1, 99999, false, false},
    {"lava",   "LAVA",        lava::best,       1, 99999, false, false},
    {"recall", "RECALL",      recall::best,     1, 999,   false, false},
    {"summit", "SUMMIT PUTT", summitPutt::best, 9, 98,    true,  false},
    {"tracer", "TRACER",      tracer::best,     1, 99999, false, false},
    {"along0", "ALONG: Hot Cross Buns", [] { return music::bestTime(0); }, 20, 9999, true, true},
    {"along1", "ALONG: Mary's Lamb",    [] { return music::bestTime(1); }, 20, 9999, true, true},
    {"along2", "ALONG: Twinkle",        [] { return music::bestTime(2); }, 20, 9999, true, true},
    {"along3", "ALONG: Ode to Joy",     [] { return music::bestTime(3); }, 20, 9999, true, true},
    {"along4", "ALONG: London Bridge",  [] { return music::bestTime(4); }, 20, 9999, true, true},
    {"along5", "ALONG: Jingle Bells",   [] { return music::bestTime(5); }, 20, 9999, true, true}
  };
  const int BOARD_COUNT = sizeof BOARDS / sizeof BOARDS[0];

  // ---- what is saved ----
  bool on = false;
  char tag[4] = "";
  bool tagIsNew = false;                      // the server doesn't know the tag yet
  bool hasKey = false;
  uint8_t privateKey[32], publicKey[65];
  char deviceId[13] = "";                     // this device on the leaderboard
  int sent[BOARD_COUNT];                      // the score that the server has, 0 = none

  void load() {
    char privateHex[65] = "", publicHex[131] = "";
    prefs.begin("sync", false);
    on = prefs.getUChar("on", 0);
    tagIsNew = prefs.getUChar("tagd", 0);
    prefs.getString("tag", tag, sizeof tag);
    prefs.getString("priv", privateHex, sizeof privateHex);
    prefs.getString("pub", publicHex, sizeof publicHex);
    for (int i = 0; i < BOARD_COUNT; i++) sent[i] = prefs.getInt(BOARDS[i].id, 0);
    prefs.end();
    hasKey = hexToBytes(privateHex, privateKey, 32) && hexToBytes(publicHex, publicKey, 65) && publicKey[0] == 4;
    if (hasKey) syncDevId(publicKey, deviceId);
    if (strlen(tag) != 3) {
      tag[0] = 0;
      on = false;
    }
  }

  void save() {
    prefs.begin("sync", false);
    prefs.putUChar("on", on);
    prefs.putUChar("tagd", tagIsNew);
    prefs.putString("tag", tag);
    prefs.end();
  }

  // The key pair is made once, when Score Sync is turned on for the first time.
  bool makeKey() {
    if (hasKey) return true;
    startLongJob();
    hasKey = syncKeyMake(privateKey, publicKey) && publicKey[0] == 4;
    endLongJob();
    if (!hasKey) return false;
    char privateHex[65], publicHex[131];
    bytesToHex(privateKey, 32, privateHex);
    bytesToHex(publicKey, 65, publicHex);
    prefs.begin("sync", false);
    prefs.putString("priv", privateHex);
    prefs.putString("pub", publicHex);
    prefs.end();
    syncDevId(publicKey, deviceId);
    return true;
  }

  // ---- what is there to send? ----
  bool isWaiting(int i) {
    const Board& board = BOARDS[i];
    int best = board.best();
    if (best < board.lowest || best > board.highest) return false;
    if (!sent[i] || tagIsNew) return true;    // (a new tag goes out with every score)
    return board.lowerIsBetter ? best < sent[i] : best > sent[i];
  }
  bool anyWaiting() {
    for (int i = 0; i < BOARD_COUNT; i++) if (isWaiting(i)) return true;
    return false;
  }

  // ---- sending ----
  enum Result : uint8_t { SENT, NOTHING_NEW, NO_WIFI, NO_ANSWER, REFUSED, CANT_SIGN };
  char refusal[40];                           // the server's reason

  // The last time, for each board:
  struct {
    bool included;
    int score;
    int rank, entries;                        // rank 0: not among the best 20
  } last[BOARD_COUNT];
  int lastCount;                              // how many scores went out

  // `list` is "id:rules:score,id:rules:score..."
  String signedText(const String& list) {
    return String("tiltrail-score-v1|") + tag + "|" + HARDWARE_NAME + "|" FW_NUMBER "|" + RAILS_NAME + "|" + list;
  }

  String base64(const uint8_t* bytes, int count) {
    static const char LETTERS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    String text;
    for (int i = 0; i < count; i += 3) {      // 3 bytes make 4 letters
      int have = min(count - i, 3);
      uint32_t bits = bytes[i] << 16 | (have > 1 ? bytes[i + 1] << 8 : 0) | (have > 2 ? bytes[i + 2] : 0);
      char four[5] = {LETTERS[bits >> 18 & 63], LETTERS[bits >> 12 & 63],
                      have > 1 ? LETTERS[bits >> 6 & 63] : '=', have > 2 ? LETTERS[bits & 63] : '=', 0};
      text += four;
    }
    return text;
  }

  // The answer is "ok", and then a line for each game: "chase 3 12 1840 AJH" (this device's rank,
  // the number of entries, the top score and its tag), or "chase old" if the rules have changed.
  void readAnswer(const String& answer) {
    int lineEnd = answer.indexOf('\n');
    while (lineEnd >= 0) {
      int start = lineEnd + 1;
      lineEnd = answer.indexOf('\n', start);
      String line = lineEnd < 0 ? answer.substring(start) : answer.substring(start, lineEnd);
      for (int i = 0; i < BOARD_COUNT; i++) {
        String id = String(BOARDS[i].id) + " ";
        if (!last[i].included || !line.startsWith(id.c_str())) continue;
        sscanf(line.c_str() + id.length(), "%d %d", &last[i].rank, &last[i].entries);
        sent[i] = last[i].score;
      }
    }
    tagIsNew = false;
    prefs.begin("sync", false);
    for (int i = 0; i < BOARD_COUNT; i++) {
      if (last[i].included && sent[i] == last[i].score) prefs.putInt(BOARDS[i].id, sent[i]);
    }
    prefs.putUChar("tagd", 0);
    prefs.end();
  }

  Result send() {
    if (!wifiConnected()) return NO_WIFI;
    if (!makeKey()) return CANT_SIGN;

    String list, json;
    lastCount = 0;
    for (int i = 0; i < BOARD_COUNT; i++) {
      last[i] = {isWaiting(i), BOARDS[i].best(), 0, 0};
      if (!last[i].included) continue;
      const char* comma = lastCount++ ? "," : "";
      char text[40];
      snprintf(text, sizeof text, "%s%s:%d:%d", comma, BOARDS[i].id, BOARDS[i].rules, last[i].score);
      list += text;
      snprintf(text, sizeof text, "%s[\"%s\",%d,%d]", comma, BOARDS[i].id, BOARDS[i].rules, last[i].score);
      json += text;
    }
    if (!lastCount) return NOTHING_NEW;

    uint8_t signature[64];
    startLongJob();
    bool ok = syncSign(privateKey, signedText(list).c_str(), signature);
    endLongJob();
    if (!ok) return CANT_SIGN;

    json = String("{\"v\":1,\"tag\":\"") + tag + "\",\"hw\":\"" + HARDWARE_NAME + "\",\"fw\":\"" FW_NUMBER
         + "\",\"geom\":\"" + RAILS_NAME + "\",\"scores\":[" + json
         + "],\"pub\":\"" + base64(publicKey, 65) + "\",\"sig\":\"" + base64(signature, 64) + "\"}";
    String answer;
    startLongJob();
    int code = httpsPost(SCORE_SERVER, json, answer);
    endLongJob();
    if (code == 200 && answer.startsWith("ok")) {
      readAnswer(answer);
      return SENT;
    }
    if (code < 400 || !answer.startsWith("err ")) return NO_ANSWER;
    int space = answer.indexOf(' ', 4);       // "err <code> <reason>"
    String reason = space > 0 ? answer.substring(space + 1) : String("refused");
    snprintf(refusal, sizeof refusal, "%.*s", (int)strcspn(reason.c_str(), "\n"), reason.c_str());
    return REFUSED;
  }

  // ---- the screen ----
  enum Phase : uint8_t { MENU, SENDING, DONE };
  Phase phase;
  uint32_t phaseStart;
  bool afterGame = false;                     // it opened by itself, after a game with a new best score
  const Screen* back;                         // ...and goes back there
  uint32_t quietUntil = 0;                    // when it may open by itself again

  void done(const char* title, const char* text) {
    phase = DONE;
    phaseStart = millis();
    ballMayBeOffUntil = phaseStart + 4000;    // sending takes a while, and the ball may have been off since then
    showMessage(title, text);
  }
  void backToMenu() {
    if (afterGame) {
      goScreen(*back);
    } else {
      phase = MENU;
      restartList();
    }
  }

  void showRank() {
    int best = -1;                            // the board with the best rank
    for (int i = 0; i < BOARD_COUNT; i++) {
      if (last[i].included && last[i].rank > 0 && (best < 0 || last[i].rank < last[best].rank)) best = i;
    }
    char count[24] = "", text[80];
    if (lastCount > 1) snprintf(count, sizeof count, "%d scores. ", lastCount);
    if (best >= 0) {
      snprintf(text, sizeof text, "%s%s: rank %d of %d", count, BOARDS[best].title, last[best].rank, last[best].entries);
    } else {
      snprintf(text, sizeof text, "%s%s in the top 20 yet", count, lastCount > 1 ? "none" : "not");
    }
    cue(CUE_SUCCESS);
    done("SCORES SENT", text);
  }

  void startSending() {
    phase = SENDING;
    strip.clear();
    strip.show();
    showMessage("SCORE SYNC", "sending your best scores");
  }

  void sendNow() {
    Result result = send();
    uint32_t minutes = result == REFUSED ? 60 : result != SENT || anyWaiting() ? 15 : 0;
    quietUntil = millis() + minutes * 60000;  // if that didn't work, it doesn't try again at once
    switch (result) {
      case SENT:        showRank(); break;
      case NOTHING_NEW: done("NOTHING NEW", "your best scores are already sent"); break;
      case NO_WIFI:     done("NO WIFI", "run WiFi Setup first"); break;
      case CANT_SIGN:   done("SYNC ERROR", "could not sign the scores"); break;
      case REFUSED:
        cue(CUE_ERROR);
        done("NOT ACCEPTED", refusal);
        break;
      case NO_ANSWER:
        if (afterGame) backToMenu();          // without a word
        else done("NOT SENT", "no answer. try again later");
        break;
    }
  }

  // After a tag was typed. Anything but three letters changes nothing.
  void useTag(const char* text) {
    goScreen(SCORE_SYNC);
    if (strlen(text) != 3) return;
    if (strcmp(text, tag)) {
      strcpy(tag, text);
      tagIsNew = true;
    }
    save();
  }
  void useTagAndTurnOn(const char* text) {
    on = strlen(text) == 3 && makeKey();
    useTag(text);
  }

  void switchOnOrOff() {
    if (!on && !tag[0]) {                     // a tag first
      askForText("tag", 3, true, useTagAndTurnOn);
      return;
    }
    if (!on && !makeKey()) {
      done("SYNC ERROR", "could not make this device's key");
      return;
    }
    on = !on;
    save();
  }

  void tickMenu(uint32_t now) {
    char syncText[20], tagText[20];
    snprintf(syncText, sizeof syncText, "Sync: %s", on ? "On" : "Off");
    snprintf(tagText, sizeof tagText, "Tag: %s", tag[0] ? tag : "(none)");
    const char* const ITEMS[] = {"Send Now", tagText, syncText, "< Back"};
    switch (listMenu(now, "SCORE SYNC", ITEMS)) {
      case 0:
        if (!on) done("SYNC IS OFF", "turn it on first");
        else if (!wifiConnected()) done("NO WIFI", "run WiFi Setup first");
        else if (!anyWaiting()) done("NOTHING NEW", "your best scores are already sent");
        else startSending();
        break;
      case 1: askForText("tag", 3, true, useTag); break;
      case 2: switchOnOrOff(); break;
      case 3: goScreen(ONLINE_MENU); break;
    }
  }

  void enter() {
    if (afterGame) startSending();
    else phase = MENU;
  }
  void leave() { afterGame = false; }

  void tick(uint32_t now) {
    switch (phase) {
      case MENU:    tickMenu(now); break;
      case SENDING: if (!tunePlaying()) sendNow(); break;
      case DONE:    if (now - phaseStart >= 3500) backToMenu(); break;
    }
  }
}

const Screen SCORE_SYNC = {"Score Sync", scoreSync::enter, scoreSync::tick, scoreSync::leave};

// The menus call this when they open. If there is a new best score, it is sent first.
// True: the Score Sync screen has opened, and it will come back to `back`.
bool sendNewScores(const Screen& back) {
  bool quiet = (int32_t)(millis() - scoreSync::quietUntil) < 0;
  if (!scoreSync::on || quiet || !wifiConnected() || !scoreSync::anyWaiting()) return false;
  scoreSync::afterGame = true;
  scoreSync::back = &back;
  goScreen(SCORE_SYNC);
  return true;
}
