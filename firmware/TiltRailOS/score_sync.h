#pragma once

// ============================================================================
// SCORE SYNC (v9.1.0) - Settings > Online > Score Sync
// ============================================================================
// Sends this device's best scores to the public leaderboard, and shows the leaderboard.
//
//   device --POST SYNC_RELAY--> the relay (a Cloudflare Worker) --> docs/scores.json in the
//   GitHub repo Andy-Hale/TiltRail-scores  <--GET SYNC_BOARDS-- device, and the web page
//
// The relay's source is in that repo (relay/src/index.js). The two sides must agree on:
//   - the game ids, rules numbers and limits (GAMES below = GAMES in the relay);
//   - the text that is signed (message(), = messageOf in the relay);
//   - the layout of scores.json, one entry on each line (readBoards() = serialize in the relay).
// OFF by default. Nothing is sent before the owner turns it on and picks a tag.
// A score is sent once: `sent` remembers what the relay has for each game.
#define SYNC_RELAY  "https://tiltrail-scores.tiltrail.workers.dev/v1/score"
#define SYNC_BOARDS "https://raw.githubusercontent.com/Andy-Hale/TiltRail-scores/main/docs/scores.json"
#if HANDHELD
#define SYNC_GEOM "g2"             // rails of one length share a board: the G2 and the E2
#else
#define SYNC_GEOM "bench"
#endif
#if DEVICE == DEV_G2
#define SYNC_HW "G2"
#elif DEVICE == DEV_E2
#define SYNC_HW "E2"
#else
#define SYNC_HW "BENCH"
#endif
namespace scoreSync {
  struct Game { const char* id; const char* title; uint8_t rules; bool lower; int lo, hi; bool tenths; };
  const int NG = 11;
  const Game GAMES[NG] = {
    {"chase",  "LUMEN CHASE", 1, false, 1, 99999, false},
    {"lava",   "LAVA",        1, false, 1, 99999, false},
    {"recall", "RECALL",      1, false, 1, 999,   false},
    {"summit", "SUMMIT PUTT", 1, true,  9, 98,    false},
    {"tracer", "TRACER",      1, false, 1, 99999, false},
    {"along0", "ALONG: Hot Cross Buns", 1, true, 20, 9999, true},
    {"along1", "ALONG: Mary's Lamb",    1, true, 20, 9999, true},
    {"along2", "ALONG: Twinkle",        1, true, 20, 9999, true},
    {"along3", "ALONG: Ode to Joy",     1, true, 20, 9999, true},
    {"along4", "ALONG: London Bridge",  1, true, 20, 9999, true},
    {"along5", "ALONG: Jingle Bells",   1, true, 20, 9999, true}};
  // this device's best in game g, or 0 when there is none
  int localBest(int g) {
    switch (g) {
      case 0: return lumenChase::high;
      case 1: return bestScore("lava2", 0);
      case 2: return bestScore("recall", 0);
      case 3: { int v = bestScore("summit", 99); return v >= 99 ? 0 : v; }
      case 4: return bestScore("tracer", 0);
      default: return music::bestGet(music::MD_ALONG, g - 5);
    }
  }
  void fmtScore(char* out, size_t n, int g, int v) {
    if (GAMES[g].tenths) snprintf(out, n, "%d.%d s", v / 10, v % 10); else snprintf(out, n, "%d", v);
  }

  // ---- what is kept (NVS "sync") ----
  bool on = false, haveKey = false, tagDirty = false, tagEntry = false, wantOn = false;
  char tag[4] = "", dev[13] = "";
  uint8_t priv[32], pub[65];
  int sent[NG];                       // what the relay has for each game (0 = nothing yet)
  static bool unhex(const char* h, uint8_t* out, int n) {
    if ((int)strlen(h) != 2 * n) return false;
    for (int i = 0; i < n; i++) { unsigned v; if (sscanf(h + 2 * i, "%2x", &v) != 1) return false; out[i] = (uint8_t)v; }
    return true;
  }
  void load() {
    char hp[65 * 2 + 2] = "", hs[32 * 2 + 2] = "";
    prefs.begin("sync", false);
    on = prefs.getUChar("on", 0) != 0; tagDirty = prefs.getUChar("tagd", 0) != 0;
    prefs.getString("tag", tag, sizeof tag);
    prefs.getString("priv", hs, sizeof hs); prefs.getString("pub", hp, sizeof hp);
    for (int g = 0; g < NG; g++) sent[g] = prefs.getInt(GAMES[g].id, 0);
    prefs.end();
    haveKey = unhex(hs, priv, 32) && unhex(hp, pub, 65) && pub[0] == 4;
    if (haveKey) fw::syncDevId(pub, dev);
    if (strlen(tag) != 3) { tag[0] = 0; on = false; }
  }
  void saveState() {
    prefs.begin("sync", false);
    prefs.putUChar("on", on ? 1 : 0); prefs.putUChar("tagd", tagDirty ? 1 : 0); prefs.putString("tag", tag);
    prefs.end();
  }
  // the key pair is made once, the first time Score Sync is turned on
  bool ensureKey() {
    if (haveKey) return true;
    guardPause(true); bool ok = fw::syncKeyMake(priv, pub); guardPause(false);
    if (!ok || pub[0] != 4) return false;
    char hp[65 * 2 + 1], hs[32 * 2 + 1];
    for (int i = 0; i < 32; i++) snprintf(hs + 2 * i, 3, "%02x", priv[i]);
    for (int i = 0; i < 65; i++) snprintf(hp + 2 * i, 3, "%02x", pub[i]);
    prefs.begin("sync", false); prefs.putString("priv", hs); prefs.putString("pub", hp); prefs.end();
    fw::syncDevId(pub, dev); haveKey = true;
    return true;
  }
  void setTag(const char* t) {                       // from the tag entry screen: three letters
    if (strlen(t) != 3) return;
    if (strcmp(t, tag)) { memcpy(tag, t, 4); tagDirty = true; }
    if (wantOn && ensureKey()) on = true;
    wantOn = false;
    saveState();
  }

  // ---- what is waiting to be sent ----
  bool pending(int g) {
    int b = localBest(g);
    if (b < GAMES[g].lo || b > GAMES[g].hi) return false;
    if (tagDirty || !sent[g]) return true;           // a new tag is sent with every score, so the boards show it
    return GAMES[g].lower ? b < sent[g] : b > sent[g];
  }
  bool anyPending() { for (int g = 0; g < NG; g++) if (pending(g)) return true; return false; }

  void b64(const uint8_t* in, int n, char* out) {    // base64, with padding
    static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int o = 0;
    for (int i = 0; i < n; i += 3) {
      uint32_t v = in[i] << 16 | (i + 1 < n ? in[i + 1] << 8 : 0) | (i + 2 < n ? in[i + 2] : 0);
      out[o++] = T[v >> 18 & 63]; out[o++] = T[v >> 12 & 63];
      out[o++] = i + 1 < n ? T[v >> 6 & 63] : '='; out[o++] = i + 2 < n ? T[v & 63] : '=';
    }
    out[o] = 0;
  }

  // ---- sending ----
  enum : uint8_t { SR_OK, SR_NOTHING, SR_NO_WIFI, SR_NO_NET, SR_REFUSED, SR_KEY };
  char refusal[40];                   // the relay's reason, when it refuses
  int rank[NG], boardN[NG]; bool wasSent[NG], oldRules[NG]; int nSent = 0;   // the last answer
  int value[NG];                      // the scores that went out

  // The text that is signed, and the request. `list` is "id:rules:score,id:rules:score".
  String message(const String& list) { return String("tiltrail-score-v1|") + tag + "|" SYNC_HW "|" FW_NUMBER "|" SYNC_GEOM "|" + list; }
  uint8_t send() {
    if (WiFi.status() != WL_CONNECTED) return SR_NO_WIFI;
    if (!ensureKey()) return SR_KEY;
    String list, arr; nSent = 0;
    for (int g = 0; g < NG; g++) {
      wasSent[g] = oldRules[g] = false; rank[g] = boardN[g] = 0;
      if (!pending(g)) continue;
      value[g] = localBest(g); wasSent[g] = true;
      char one[40];
      snprintf(one, sizeof one, "%s%s:%d:%d", nSent ? "," : "", GAMES[g].id, GAMES[g].rules, value[g]); list += one;
      snprintf(one, sizeof one, "%s[\"%s\",%d,%d]", nSent ? "," : "", GAMES[g].id, GAMES[g].rules, value[g]); arr += one;
      nSent++;
    }
    if (!nSent) return SR_NOTHING;
    uint8_t sig[64]; char sig64[92], pub64[92];
    guardPause(true); bool ok = fw::syncSign(priv, message(list).c_str(), sig); guardPause(false);
    if (!ok) return SR_KEY;
    b64(sig, 64, sig64); b64(pub, 65, pub64);
    String body = String("{\"v\":1,\"tag\":\"") + tag + "\",\"hw\":\"" SYNC_HW "\",\"fw\":\"" FW_NUMBER "\",\"geom\":\"" SYNC_GEOM "\",\"scores\":[" + arr +
                  "],\"pub\":\"" + pub64 + "\",\"sig\":\"" + sig64 + "\"}";
    String out;
    guardPause(true); int code = fw::httpPostText(SYNC_RELAY, body, out); guardPause(false);
    if (code == 200 && out.startsWith("ok")) {
      // the answer: "ok", then one line for each game: "<id> <rank> <entries> <top score> <top tag>" or "<id> old"
      int at = out.indexOf('\n');
      while (at >= 0 && at + 1 < (int)out.length()) {
        int end = out.indexOf('\n', at + 1); if (end < 0) end = out.length();
        String line = out.substring(at + 1, end); at = end;
        int sp = line.indexOf(' '); if (sp < 0) continue;
        String id = line.substring(0, sp), rest = line.substring(sp + 1);
        for (int g = 0; g < NG; g++) if (wasSent[g] && id == GAMES[g].id) {
          if (rest.startsWith("old")) oldRules[g] = true;
          else { int r = 0, n = 0; sscanf(rest.c_str(), "%d %d", &r, &n); rank[g] = r; boardN[g] = n; }
          sent[g] = value[g];                        // the relay has seen this score: do not send it again
        }
      }
      tagDirty = false;
      prefs.begin("sync", false);
      for (int g = 0; g < NG; g++) if (wasSent[g] && sent[g] == value[g]) prefs.putInt(GAMES[g].id, sent[g]);
      prefs.putUChar("tagd", 0);
      prefs.end();
      return SR_OK;
    }
    if (code >= 400 && out.startsWith("err ")) {     // "err <code> <reason>"
      int sp = out.indexOf(' ', 4), end = out.indexOf('\n');
      String why = sp > 0 ? out.substring(sp + 1, end < 0 ? out.length() : end) : String("refused");
      snprintf(refusal, sizeof refusal, "%s", why.c_str());
      return SR_REFUSED;
    }
    return SR_NO_NET;
  }

  // ---- the leaderboard, read from SYNC_BOARDS ----
  const int ROWS = 4;
  struct Row { char tag[4]; int score; };
  Row top[NG][ROWS]; uint8_t entries[NG]; uint8_t myRank[NG]; int myScore[NG];
  // scores.json has one entry on each line:
  //   "chase.g2":[
  //   {"tag":"AJH","score":1840,"dev":"0123456789ab","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
  //   ],
  // Only the boards of this device's rails are kept. Returns the number of boards found.
  int readBoards(const String& text) {
    for (int g = 0; g < NG; g++) entries[g] = myRank[g] = 0;
    int cur = -1, found = 0, at = 0, len = text.length();
    while (at < len) {
      int end = text.indexOf('\n', at); if (end < 0) end = len;
      const char* L = text.c_str() + at; int n = end - at; at = end + 1;
      if (n > 3 && L[0] == '"' && L[n - 1] == '[') {                // a board's first line
        cur = -1;
        for (int g = 0; g < NG; g++) {
          char key[32]; int k = snprintf(key, sizeof key, "\"%s." SYNC_GEOM "\":[", GAMES[g].id);
          if (k == n && !strncmp(L, key, n)) { cur = g; found++; }
        }
      } else if (cur >= 0 && n > 30 && !strncmp(L, "{\"tag\":\"", 8)) {
        const char* sc = (const char*)memmem(L, n, "\"score\":", 8);
        const char* dv = (const char*)memmem(L, n, "\"dev\":\"", 7);
        if (!sc || entries[cur] >= 250) continue;
        int e = entries[cur]++, v = atoi(sc + 8);
        if (e < ROWS) {
          for (int i = 0; i < 3; i++) { char ch = L[8 + i]; top[cur][e].tag[i] = (ch >= 'A' && ch <= 'Z') ? ch : '?'; }
          top[cur][e].tag[3] = 0; top[cur][e].score = v;
        }
        if (dv && dev[0] && dv + 7 + 12 <= L + n && !strncmp(dv + 7, dev, 12)) { myRank[cur] = e + 1; myScore[cur] = v; }
      } else if (n >= 1 && L[0] == ']') cur = -1;
    }
    return found;
  }

  // ---- the Score Sync screen ----
  enum : uint8_t { PH_MENU, PH_SEND, PH_DONE };
  uint8_t phase = PH_MENU; uint32_t doneT0 = 0, autoAfter = 0;
  bool autoMode = false, runAuto = false; int backTo = SCR_MENU;   // autoMode: the main loop asks for a send. runAuto: this visit is that send
  char itemBuf[2][20]; const char* items[4];
  void done(const char* a, const char* b) { showMessage(a, b); phase = PH_DONE; doneT0 = millis(); }
  // a game ended with a new best: send it when the menu comes back (the main loop asks this)
  bool autoDue() {
    return on && tag[0] && WiFi.status() == WL_CONNECTED && (int32_t)(millis() - autoAfter) >= 0 && anyPending();
  }
  void startSend() { showMessage("SCORE SYNC", "sending your best scores"); strip.clear(); strip.show(); phase = PH_SEND; }
  void enter() {
    runAuto = autoMode; autoMode = false;
    if (runAuto) startSend(); else phase = PH_MENU;
  }
  void leave() { if (runAuto) { runAuto = false; goScreen(backTo); } else { phase = PH_MENU; restartList(); } }
  void report(uint8_t r) {
    // never send in a loop: after a refusal wait an hour, after no answer (or an answer that left something waiting) 15 minutes
    autoAfter = millis() + (r == SR_REFUSED ? 3600000UL : (r == SR_OK && !anyPending()) ? 0UL : 900000UL);
    if (r == SR_OK) {
      int best = -1;                                // the game with the best rank
      for (int g = 0; g < NG; g++) if (wasSent[g] && rank[g] > 0 && (best < 0 || rank[g] < rank[best])) best = g;
      char b[70];
      if (best >= 0 && nSent == 1) snprintf(b, sizeof b, "%s: rank %d of %d", GAMES[best].title, rank[best], boardN[best]);
      else if (best >= 0)          snprintf(b, sizeof b, "%d scores. %s: rank %d of %d", nSent, GAMES[best].title, rank[best], boardN[best]);
      else if (nSent == 1)         snprintf(b, sizeof b, "not in the top 20 yet");
      else                         snprintf(b, sizeof b, "%d scores. none in the top 20 yet", nSent);
      cue(CUE_SUCCESS, 990, 150);
      done("SCORES SENT", b);
    }
    else if (r == SR_NOTHING) done("NOTHING NEW", "your best scores are already sent");
    else if (r == SR_NO_WIFI) done("NO WIFI", "run WiFi Setup first");
    else if (r == SR_REFUSED) { cue(CUE_ERROR, 200, 200); done("NOT ACCEPTED", refusal); }
    else if (r == SR_KEY)     done("SYNC ERROR", "could not sign the scores");
    else if (runAuto)        leave();               // no answer after a game: say nothing, try again later
    else                     done("NOT SENT", "no answer. try again later");
  }
  void tick(uint32_t now) {
    if (phase == PH_SEND) { if (!tune::busy()) report(send()); return; }
    if (phase == PH_DONE) { if (now - doneT0 >= 3500) leave(); return; }
    snprintf(itemBuf[0], sizeof itemBuf[0], "Sync: %s", on ? "On" : "Off");
    snprintf(itemBuf[1], sizeof itemBuf[1], "Tag: %s", tag[0] ? tag : "(none)");
    items[0] = itemBuf[0]; items[1] = itemBuf[1]; items[2] = "Send Now"; items[3] = "< Back";   // v9.2.0: Leaderboard is on the main menu
    int pick = listMenu(now, "SCORE SYNC", items, 4);
    if (pick == 0) {
      if (on) { on = false; saveState(); }
      else if (!tag[0]) { wantOn = true; tagEntry = true; goScreen(SCR_NAMETYPE); }   // a tag first
      else if (ensureKey()) { on = true; saveState(); }
      else done("SYNC ERROR", "could not make this device's key");
    }
    else if (pick == 1) { wantOn = false; tagEntry = true; goScreen(SCR_NAMETYPE); }
    else if (pick == 2) {
      if (!on) done("SYNC IS OFF", "turn it on first");
      else if (WiFi.status() != WL_CONNECTED) done("NO WIFI", "run WiFi Setup first");
      else if (!anyPending()) done("NOTHING NEW", "your best scores are already sent");
      else startSend();
    }
    else if (pick == 3) goScreen(SCR_ONLINE);
  }

  // ---- the Leaderboard screen: roll to change the game, lift the ball to leave ----
  namespace board {
    bool loaded = false, failed = false, shown = false; int game = -1, drawn = -2; uint32_t failT0 = 0, lastFrame = 0;
    void enter() { loaded = failed = shown = false; game = -1; drawn = -2; lastFrame = 0; }
    void quickDraw(int g) {
      char line[26], sc[14];
      oled.clearBuffer();
      oled.setFont(u8g2_font_6x10_tr); drawCentered(GAMES[g].title, 9);
      oled.drawHLine(0, 11, 128);
      int n = entries[g] < ROWS ? entries[g] : ROWS;
      if (!n) drawCentered("no scores yet", 34);
      for (int i = 0; i < n; i++) {
        bool mineBelow = i == ROWS - 1 && myRank[g] > ROWS;        // this device is further down: show it in the last row
        int r = mineBelow ? myRank[g] : i + 1;
        fmtScore(sc, sizeof sc, g, mineBelow ? myScore[g] : top[g][i].score);
        snprintf(line, sizeof line, "%c%2d %s %12s", r == myRank[g] ? '>' : ' ', r, mineBelow ? tag : top[g][i].tag, sc);
        oled.drawStr(4, 22 + 10 * i, line);
      }
      oled.setFont(u8g2_font_5x7_tr); drawCentered("roll: games   lift: leave", 63);
      oled.sendBuffer();
    }
    void tick(uint32_t now) {
      if (failed) { if (now - failT0 >= 3500) goScreen(SCR_MENU); return; }
      if (!shown) {                                  // show "loading" before the download holds the loop
        shown = true;
        if (WiFi.status() != WL_CONNECTED) { showMessage("NO WIFI", "run WiFi Setup first"); failed = true; failT0 = now; return; }
        showMessage("LEADERBOARD", "loading the scores");
        return;
      }
      if (!loaded) {
        if (tune::busy()) return;
        String text;
        guardPause(true); int code = fw::httpGetText(SYNC_BOARDS, text, 60000); guardPause(false);
        if (code != 200 || text.indexOf("\"boards\"") < 0) { showMessage("NOT LOADED", "no answer. try again later"); failed = true; failT0 = millis(); return; }
        readBoards(text);
        loaded = true;
      }
      int g = present ? hoverWithHyst(game, (float)NUM_LEDS / NG, NG) : game;
      if (g < 0) g = 0;
      game = g;
      if (game != drawn) { if (drawn >= 0) cue(CUE_HOVER, 1568, 10); drawn = game; quickDraw(game); }
      if (now - lastFrame >= 25) {
        lastFrame = now; strip.clear();
        for (int i = 0; i < NG; i++) {
          int a, b; itemLeds(i, NG, a, b); if (i < NG - 1) b--;
          fillLeds(a, b, strip.gamma32(i == game ? 0x00C8C8 : entries[i] ? 0x004878 : 0x3A3A3A));   // this game, a board with scores, an empty board
        }
        ballGlow(0xFFFFFF, 1.2f);
        strip.show();
      }
    }
  }
}
