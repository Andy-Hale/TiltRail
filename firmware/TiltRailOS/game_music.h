#pragma once

// ============================================================================
// APP: MUSIC (v8.0.0 rebuild, tally #13) — the rail is a xylophone
// ============================================================================
// Each note of the song has a colored lane, low notes on the left. Only the notes the
// song uses get a lane, so a lane is 7 LEDs or more: wider than the ball. The lanes
// always glow faintly, so the "keys" can be seen.
//   Play Along  the song waits: roll to the bright lane and its note plays as the ball
//               arrives. Notes on the same lane in a row play by staying put. The score
//               is the time against a par; then the rig plays the song back at tempo.
//   Echo        the rig plays a phrase, you copy it; each round adds to it. A lane counts
//               when the ball settles in it, so rolling through lanes on the way is free,
//               and staying where you are is never wrong. 3 strikes.
//   Rhythm      the song always plays, slowly at first. Be in each note's lane at any time
//               while it sounds. The score is the share of notes you were in tune for.
// Bests are kept per song and per mode (keys "mp0".."mp5", "me..", "mr..").
// The tunes are traditional (public domain), written as semitones above middle C and
// lengths in eighth notes.
#if !HAS_SPEAKER
// LS1 is loud only near 2.73 kHz. Sound effects squeeze every pitch toward it (see SOUND),
// which flattens a melody into one note. Music keeps true intervals instead: the song's
// range is centered on MUSIC_CENTER_HZ, and a note further from the center gets a wider
// pulse to make up for the buzzer being quieter there. Both numbers are first estimates:
// set them by ear on a G2 (console 'y' plays the test scale).
const float MUSIC_CENTER_HZ = 2730.0f;
const float MUSIC_TRIM = 0.30f;          // extra pulse width per semitone away from the center
#endif
namespace music {
  struct Nt { int8_t s; uint8_t d; };
  const Nt HCB[] = {{4,2},{2,2},{0,4}, {4,2},{2,2},{0,4}, {0,1},{0,1},{0,1},{0,1},{2,1},{2,1},{2,1},{2,1}, {4,2},{2,2},{0,4}};
  const Nt MRY[] = {{4,2},{2,2},{0,2},{2,2}, {4,2},{4,2},{4,4}, {2,2},{2,2},{2,4}, {4,2},{7,2},{7,4},
                    {4,2},{2,2},{0,2},{2,2}, {4,2},{4,2},{4,2},{4,2}, {2,2},{2,2},{4,2},{2,2}, {0,8}};
  const Nt TWK[] = {{0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4}, {5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,4},
                    {7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4}, {7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4},
                    {0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4}, {5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,4}};
  const Nt ODE[] = {{4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {4,3},{2,1},{2,4},
                    {4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {2,3},{0,1},{0,4},
                    {2,2},{2,2},{4,2},{0,2}, {2,2},{4,1},{5,1},{4,2},{0,2}, {2,2},{4,1},{5,1},{4,2},{2,2}, {0,2},{2,2},{-5,4},
                    {4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {2,3},{0,1},{0,4}};
  const Nt LBR[] = {{7,3},{9,1},{7,2},{5,2}, {4,2},{5,2},{7,4}, {2,2},{4,2},{5,4}, {4,2},{5,2},{7,4},
                    {7,3},{9,1},{7,2},{5,2}, {4,2},{5,2},{7,4}, {2,4},{7,4}, {4,2},{0,6}};
  const Nt JNG[] = {{4,2},{4,2},{4,4}, {4,2},{4,2},{4,4}, {4,2},{7,2},{0,3},{2,1}, {4,8},
                    {5,2},{5,2},{5,3},{5,1}, {5,2},{4,2},{4,2},{4,1},{4,1}, {4,2},{2,2},{2,2},{4,2}, {2,4},{7,4},
                    {4,2},{4,2},{4,4}, {4,2},{4,2},{4,4}, {4,2},{7,2},{0,3},{2,1}, {4,8},
                    {5,2},{5,2},{5,3},{5,1}, {5,2},{4,2},{4,2},{4,1},{4,1}, {7,2},{7,2},{5,2},{2,2}, {0,8}};
  struct Song { const char* name; const Nt* n; uint8_t len; uint16_t eighthMs; };
  const int NSONG = 6;
  const Song SONGS[NSONG] = {
    {"Hot Cross Buns", HCB, sizeof(HCB) / sizeof(Nt), 250}, {"Mary's Lamb", MRY, sizeof(MRY) / sizeof(Nt), 215},
    {"Twinkle", TWK, sizeof(TWK) / sizeof(Nt), 230},        {"Ode to Joy", ODE, sizeof(ODE) / sizeof(Nt), 240},
    {"London Bridge", LBR, sizeof(LBR) / sizeof(Nt), 220},  {"Jingle Bells", JNG, sizeof(JNG) / sizeof(Nt), 200}};
  // v9.2.0: two pages, so that no list has more than 6 items
  const char* const SONG_ITEMS1[6] = {"Hot Cross Buns", "Mary's Lamb", "Twinkle", "Ode to Joy", "More Songs", "< Back"};
  const char* const SONG_ITEMS2[3] = {"London Bridge", "Jingle Bells", "< Back"};
  static_assert(NSONG == 6, "the two song pages hold 4 + 2 songs");
  uint8_t songPage = 0;
  const char* const MODE_ITEMS[4] = {"Play Along", "Echo", "Rhythm", "< Back"};
  const char* const MODE_HOW[3] = {"roll to the bright key. no hurry",
                                   "watch, then copy it. 3 strikes = out",
                                   "be on the bright key while its note plays"};
  enum : uint8_t { MD_ALONG, MD_ECHO, MD_RHYTHM };
  const int ECHO_MAX = 16;              // Echo uses the song's first 16 notes
  const uint32_t NOTE_GAP_MS = 40;      // silence between notes, so repeats sound apart

  enum MS : uint8_t { M_MODE, M_SONG, M_INTRO, M_ALONG, M_ENCORE, M_ECHO_DEMO, M_ECHO_IN, M_ECHO_MISS,
                      M_RHYTHM_COUNT, M_RHYTHM, M_RESULT };
  MS st; uint8_t mode; int songI;
  uint32_t t0, lastFrame, lastOled, flashUntil; int flashLane;
  int8_t laneS[8]; int nLane; float laneW; int8_t loS, hiS;
  int curLane, lastCl; float vel, velP; uint32_t velT;
  int bestOf[NSONG]; char topBuf[26];
  // Play Along
  int idx; uint32_t tStart, repeatAt, lastNoteAt, endAt; int timeT, parT, stars; bool newBest;
  // Echo
  int eLen, eN, ePos, eDone, strikes, lastReg, inLaneK; bool away; uint32_t eNext, inLaneT0, lastAcceptT;
  // Rhythm
  int rI, hits, rLevel; uint32_t noteStart, noteEnd; bool hit, leveled; uint16_t rEighth; int clicks;

  // ---- lanes ----
  void buildLanes() {
    const Song& S = SONGS[songI];
    nLane = 0;
    for (int i = 0; i < S.len; i++) {
      int8_t s = S.n[i].s; bool have = false;
      for (int k = 0; k < nLane; k++) if (laneS[k] == s) have = true;
      if (!have && nLane < 8) laneS[nLane++] = s;
    }
    for (int i = 1; i < nLane; i++) {                     // low notes on the left
      int8_t v = laneS[i]; int j = i - 1;
      while (j >= 0 && laneS[j] > v) { laneS[j + 1] = laneS[j]; j--; }
      laneS[j + 1] = v;
    }
    laneW = (float)NUM_LEDS / nLane; loS = laneS[0]; hiS = laneS[nLane - 1];
  }
  int laneOf(int8_t s) { for (int k = 0; k < nLane; k++) if (laneS[k] == s) return k; return 0; }
  // one color per note name, as on a child's xylophone: C red, D orange, E yellow,
  // F green, G blue, A purple, B pink, and the C above white
  uint32_t noteColor(int8_t s) {
    if (s == 12) return 0xFFFFFF;
    switch (((s % 12) + 12) % 12) {
      case 0: return 0xFF0000; case 2: return 0xFF5A00; case 4: return 0xFFC800; case 5: return 0x00DC28;
      case 7: return 0x0050FF; case 9: return 0x9600FF; case 11: return 0xFF3C96; default: return 0x808080;
    }
  }
  // the lane the ball is in (0.6 LED of hysteresis at a lane edge), or -1
  int laneNow() {
    if (!present) { curLane = -1; return -1; }
    float f = (ballPos + 0.5f) / laneW; int raw = (int)floorf(f);
    if (raw < 0) raw = 0;
    if (raw >= nLane) raw = nLane - 1;
    if (curLane >= 0 && abs(raw - curLane) == 1) {
      float edge = (raw > curLane) ? (float)(curLane + 1) : (float)curLane;
      if (fabsf(f - edge) * laneW < 0.6f) raw = curLane;
    }
    curLane = raw; return raw;
  }
  void play(int8_t s, uint32_t ms, float gain) {
    if (ms > 60000) ms = 60000;
#if !HAS_SPEAKER
    float off = s - (loS + hiS) / 2.0f;
    playNote(MUSIC_CENTER_HZ * powf(2.0f, off / 12.0f), (uint16_t)ms, gain * (1.0f + MUSIC_TRIM * fabsf(off)));
#else
    playNote(261.63f * powf(2.0f, s / 12.0f), (uint16_t)ms, gain);
#endif
  }
  uint32_t durMs(const Nt& n, uint16_t eighth) { return (uint32_t)n.d * eighth; }
  uint32_t soundMs(uint32_t d) { return d > NOTE_GAP_MS + 60 ? d - NOTE_GAP_MS : d; }
  void flash(int lane, uint32_t now, uint32_t ms) { flashLane = lane; flashUntil = now + ms; }

  // Draw the keyboard: every lane faint, `bright` pulsing, `medium` steady, a lane that has
  // just sounded in white. A dark LED separates neighboring lanes.
  void drawLanes(uint32_t now, int brightness, int medium, float mediumLevel) {
    strip.clear();
    for (int k = 0; k < nLane; k++) {
      int a, b; itemLeds(k, nLane, a, b);
      if (k < nLane - 1) b--;
      uint32_t c = noteColor(laneS[k]), out;
      if (k == flashLane && now < flashUntil) out = strip.gamma32(dimColor(0xFFFFFF, 0.9f));
      else if (k == brightness) out = strip.gamma32(dimColor(c, 0.60f + 0.40f * (0.5f + 0.5f * sinf(now * 0.010f))));
      else if (k == medium) out = strip.gamma32(dimColor(c, mediumLevel));
      else out = dimColor(strip.gamma32(c), 0.05f);
      fillLeds(a, b, out);
    }
    if (present) glowAt(ballPos, 0xFFFFFF, 1.6f);
  }

  // ---- bests ----
  void bestKey(char* k, uint8_t md, int song) { snprintf(k, 8, "m%c%d", "per"[md], song); }
  int bestGet(uint8_t md, int song) { char k[8]; bestKey(k, md, song); return bestScore(k, 0); }
  void bestPut(uint8_t md, int song, int v) { char k[8]; bestKey(k, md, song); saveBestScore(k, v); }
  void resetBests() { char k[8]; for (uint8_t m = 0; m < 3; m++) for (int s = 0; s < NSONG; s++) { bestKey(k, m, s); eraseBestScore(k); } }
  void fmtTime(char* b, int n, int tenths) { snprintf(b, n, "%d:%02d", tenths / 600, (tenths / 10) % 60); }
  const char* modeTop(int i) {
    static const char* const T[4] = {"the song waits", "copy it from memory", "keep up with it", ""};
    return T[i < 4 ? i : 3];
  }
  const char* songTop(int item) {
    int i = songPage ? (item < 2 ? 4 + item : NSONG) : (item < 4 ? item : NSONG);   // the item's song
    if (i >= NSONG) return "";
    if (!bestOf[i]) return "not played yet";
    if (mode == MD_ALONG) { char t[8]; fmtTime(t, sizeof t, bestOf[i]); snprintf(topBuf, sizeof topBuf, "best time %s", t); }
    else if (mode == MD_ECHO) snprintf(topBuf, sizeof topBuf, "best: %d notes", bestOf[i]);
    else snprintf(topBuf, sizeof topBuf, "best: %d%% in tune", bestOf[i]);
    return topBuf;
  }

  // a 5-point star, center (cx, cy), filled or outline
  void drawStar(int cx, int cy, bool filled) {
    int px[10], py[10];
    for (int k = 0; k < 10; k++) {
      float a = -1.5708f + k * 0.62832f, r = (k & 1) ? 3.6f : 9.0f;
      px[k] = cx + (int)lroundf(r * cosf(a)); py[k] = cy + (int)lroundf(r * sinf(a));
    }
    for (int k = 0; k < 10; k++) {
      int j = (k + 1) % 10;
      if (filled) oled.drawTriangle(cx, cy, px[k], py[k], px[j], py[j]);
      oled.drawLine(px[k], py[k], px[j], py[j]);
    }
  }

  // The par for Play Along: a fair time for a practiced player. A note on the same lane
  // as the one before costs its own length; a lane change costs 0.55 s plus 0.045 s per LED.
  int parTenths() {
    const Song& S = SONGS[songI]; float t = 0;
    for (int i = 1; i < S.len; i++) {
      int a = laneOf(S.n[i - 1].s), b = laneOf(S.n[i].s);
      if (a == b) t += durMs(S.n[i - 1], S.eighthMs) / 1000.0f;
      else t += 0.55f + 0.045f * abs(a - b) * laneW;
    }
    return (int)(t * 10.0f + 0.5f);
  }

  void drawResult(const char* foot) {
    char b[28], t1[8], t2[8];
    oled.clearBuffer();
    if (mode == MD_ALONG) {
      for (int k = 0; k < 3; k++) drawStar(40 + k * 24, 11, k < stars);
      oled.setFont(u8g2_font_6x10_tr);
      fmtTime(t1, sizeof t1, timeT); fmtTime(t2, sizeof t2, parT);
      snprintf(b, sizeof b, "time %s  par %s", t1, t2); drawCentered(b, 34);
      if (newBest) drawCentered("NEW BEST TIME!", 46);
      else { fmtTime(t1, sizeof t1, bestOf[songI]); snprintf(b, sizeof b, "best %s", t1); drawCentered(b, 46); }
    } else if (mode == MD_ECHO) {
      drawTitle(eDone >= eN ? "PERFECT ECHO!" : "ECHO", 14);
      oled.setFont(u8g2_font_6x10_tr);
      snprintf(b, sizeof b, "you copied %d of %d", eDone, eN); drawCentered(b, 32);
      if (newBest) drawCentered("NEW BEST!", 46);
      else { snprintf(b, sizeof b, "best %d notes", bestOf[songI]); drawCentered(b, 46); }
    } else {
      int pct = 100 * hits / SONGS[songI].len;
      snprintf(b, sizeof b, "IN TUNE %d%%", pct); drawTitle(b, 14);
      oled.setFont(u8g2_font_6x10_tr);
      snprintf(b, sizeof b, "%d of %d notes", hits, SONGS[songI].len); drawCentered(b, 32);
      if (newBest) drawCentered("NEW BEST!", 46);
      else { snprintf(b, sizeof b, "best %d%%", bestOf[songI]); drawCentered(b, 46); }
    }
    oled.setFont(u8g2_font_5x7_tr);
    drawCentered(foot, 62);
    oled.sendBuffer();
  }

  void drawStatus(const char* big, const char* small) {
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr); drawCentered(SONGS[songI].name, 10);
    drawTitle(big, 34);
    oled.setFont(u8g2_font_6x10_tr); drawCentered(small, 56);
    oled.sendBuffer();
  }

  void toResult(uint32_t now, const char* foot) {
    st = M_RESULT; t0 = now; againPlace(); flashLane = -1;
    drawResult(foot);
  }

  // ---- starting each mode ----
  void startMode(uint32_t now) {
    curLane = lastCl = -1; flashLane = -1; lastOled = 0; vel = 0; velP = present ? ballPos : 0; velT = now;
    if (mode == MD_ALONG) {
      st = M_ALONG; idx = 0; tStart = 0; repeatAt = now + 700; lastNoteAt = 0; endAt = 0; parT = parTenths();
    } else if (mode == MD_ECHO) {
      eN = SONGS[songI].len < ECHO_MAX ? SONGS[songI].len : ECHO_MAX;
      eLen = 2; eDone = 0; strikes = 0; ePos = 0; eNext = now + 600; st = M_ECHO_DEMO;
    } else {
      uint32_t e = 450; for (int k = 0; k < rLevel; k++) e = e * 10 / 11;      // 10 % faster each level
      if (e < SONGS[songI].eighthMs) e = SONGS[songI].eighthMs;                // never faster than the real tempo
      rEighth = (uint16_t)e; st = M_RHYTHM_COUNT; t0 = now; clicks = 0; hits = 0; rI = -1; leveled = false;
    }
  }
  void startSong(int s, uint32_t now) {
    songI = s; buildLanes();
    st = M_INTRO; t0 = now; flashLane = -1; idx = -1;
    static const char* const TITLE[3] = {"PLAY ALONG", "ECHO", "RHYTHM"};
    introCard(TITLE[mode], MODE_HOW[mode], PS_SOLO);
  }

  void enter() { st = M_MODE; rLevel = 0; restartList(); }

  // ---- Echo helpers ----
  void echoAccept(uint32_t now) {
    const Song& S = SONGS[songI];
    play(S.n[ePos].s, 330, 1.0f); flash(laneOf(S.n[ePos].s), now, 220);
    lastReg = curLane; away = false; lastAcceptT = now; inLaneT0 = now;
    ePos++; lastOled = 0;
    if (ePos >= eLen) {                                   // the round is done
      eDone = eLen;
      if (eLen >= eN) {
        newBest = eDone > bestOf[songI];
        if (newBest) { bestOf[songI] = eDone; bestPut(MD_ECHO, songI, eDone); }
        tune::play(SFX_WIN, 4); toResult(now, "again: roll onto GREEN");
        return;
      }
      eLen += (eLen < 6) ? 1 : 2;
      if (eLen > eN) eLen = eN;
      ePos = 0; eNext = now + 900; st = M_ECHO_DEMO;
    }
  }
  void echoStrike(uint32_t now) {
    strikes++; cue(CUE_ERROR, 170, 260); flashLane = -1;
    st = M_ECHO_MISS; t0 = now; lastOled = 0;
  }

  void tick(uint32_t now) {
    if (now - velT >= 40) {                               // the ball's speed, LEDs per second
      float dt = (now - velT) / 1000.0f;
      if (present) { vel += 0.5f * ((ballPos - velP) / dt - vel); velP = ballPos; } else vel = 0;
      velT = now;
    }
    const Song& S = SONGS[songI];

    switch (st) {
    case M_MODE: {
      menuTop = modeTop;
      int pick = listMenu(now, "MUSIC", MODE_ITEMS, 4);
      if (pick == 3) { goScreen(SCR_GAMES); break; }
      if (pick >= 0) {
        mode = (uint8_t)pick; st = M_SONG; songPage = 0; restartList();
        for (int i = 0; i < NSONG; i++) bestOf[i] = bestGet(mode, i);
      }
      break; }

    case M_SONG: {
      menuTop = songTop;
      if (!songPage) {
        int pick = listMenu(now, "pick a song", SONG_ITEMS1, 6);
        if (pick == 5) { st = M_MODE; restartList(); }
        else if (pick == 4) { songPage = 1; restartList(); }
        else if (pick >= 0) startSong(pick, now);
      } else {
        int pick = listMenu(now, "more songs", SONG_ITEMS2, 3);
        if (pick == 2) { songPage = 0; restartList(); }
        else if (pick >= 0) startSong(4 + pick, now);
      }
      break; }

    case M_INTRO: {                                       // the how-to card, while the keys light up one by one
      uint32_t el = now - t0;
      int k = el < 700 ? -1 : (int)((el - 700) / 240);
      if (k >= 0 && k < nLane && k != idx) { idx = k; play(laneS[k], 200, 1.0f); flash(k, now, 200); }
      if (now - lastFrame >= 25) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (el >= 700 + (uint32_t)nLane * 240 + 900) startMode(now);
      break; }

    case M_ALONG: {
      int cl = laneNow();
      if (idx < S.len) {
        int L = laneOf(S.n[idx].s);
        bool trigger = false;
        if (cl == L) {
          if (lastCl != L && now - lastNoteAt >= 90) trigger = true;          // the ball has just arrived
          else if (now >= repeatAt) trigger = true;                           // it stayed: the next note on this lane
        }
        if (trigger) {
          uint32_t d = durMs(S.n[idx], S.eighthMs);
          play(S.n[idx].s, soundMs(d), 1.0f); flash(L, now, 130);
          if (!tStart) tStart = now;
          lastNoteAt = now; repeatAt = now + d; idx++;
          if (idx >= S.len) endAt = now + d;
        }
      } else if (now >= endAt) {                          // the last note has rung out: score it
        timeT = (int)((endAt - tStart) / 100);
        stars = timeT <= parT ? 3 : (timeT <= parT * 3 / 2 ? 2 : 1);
        newBest = !bestOf[songI] || timeT < bestOf[songI];
        if (newBest) { bestOf[songI] = timeT; bestPut(MD_ALONG, songI, timeT); }
        st = M_ENCORE; t0 = now + 700; idx = -1; noteEnd = t0; flashLane = -1;
        drawResult("now listen: your song!");
        break;
      }
      lastCl = cl;
      if (now - lastFrame >= 16) {
        lastFrame = now;
        int L = idx < S.len ? laneOf(S.n[idx].s) : -1;
        int L2 = idx + 1 < S.len ? laneOf(S.n[idx + 1].s) : -1;
        drawLanes(now, L, L2 == L ? -1 : L2, 0.22f);
        strip.show();
      }
      if (now - lastOled >= 300) {
        lastOled = now;
        char big[12], sm[24];
        if (tStart) fmtTime(big, sizeof big, (int)((now - tStart) / 100)); else snprintf(big, sizeof big, "0:00");
        snprintf(sm, sizeof sm, "note %d of %d", idx < S.len ? idx + 1 : S.len, S.len);
        drawStatus(big, sm);
      }
      break; }

    case M_ENCORE: {                                      // the whole song at its real tempo, as a light show
      if (now >= noteEnd && now >= t0) {
        idx++;
        if (idx >= S.len) { toResult(now, "again: roll onto GREEN"); break; }
        uint32_t d = durMs(S.n[idx], S.eighthMs);
        play(S.n[idx].s, soundMs(d), 1.0f); flash(laneOf(S.n[idx].s), now, soundMs(d));
        noteEnd = now + d;
      }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      break; }

    case M_ECHO_DEMO: {
      if (now >= eNext) {
        if (ePos < eLen) {
          uint32_t d = durMs(S.n[ePos], S.eighthMs) * 13 / 10;    // a little slower than the real tempo
          play(S.n[ePos].s, soundMs(d), 1.0f); flash(laneOf(S.n[ePos].s), now, soundMs(d));
          eNext = now + d; ePos++;
        } else {                                          // your turn
          st = M_ECHO_IN; ePos = 0; lastOled = 0; t0 = now;
          lastReg = laneNow(); away = false; inLaneK = lastReg; inLaneT0 = now; lastAcceptT = now;
          cue(CUE_READY, 1200, 40);
          break;                                          // "YOUR TURN" is drawn on the very next pass
        }
      }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char sm[24]; snprintf(sm, sizeof sm, "%d notes", eLen); drawStatus("WATCH", sm); }
      break; }

    case M_ECHO_IN: {
      int cl = laneNow();
      if (cl != inLaneK) { inLaneK = cl; inLaneT0 = now; }
      if (cl >= 0 && cl != lastReg) away = true;
      int E = laneOf(S.n[ePos].s);
      bool settled = cl >= 0 && now - inLaneT0 >= 450 && fabsf(vel) < 8.0f;
      if (settled && (cl != lastReg || away)) { if (cl == E) echoAccept(now); else echoStrike(now); }
      else if (settled && cl == E && now - lastAcceptT >= 650) echoAccept(now);       // staying put repeats the note
      else if (now - lastAcceptT >= 15000) echoStrike(now);
      if (st != M_ECHO_IN) break;
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (now - lastOled >= 300) {
        lastOled = now;
        char sm[24]; snprintf(sm, sizeof sm, "%d of %d  strikes %d/3", ePos, eLen, strikes);
        drawStatus("YOUR TURN", sm);
      }
      break; }

    case M_ECHO_MISS: {                                   // show and play the note it should have been
      uint32_t el = now - t0;
      int E = laneOf(S.n[ePos].s);
      if (el >= 350 && flashLane != E) { play(S.n[ePos].s, 420, 1.0f); flash(E, now, 500); }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char sm[24]; snprintf(sm, sizeof sm, "strike %d of 3", strikes); drawStatus("NOT QUITE", sm); }
      if (el >= 1400) {
        if (strikes >= 3) {
          newBest = eDone > bestOf[songI];
          if (newBest) { bestOf[songI] = eDone; bestPut(MD_ECHO, songI, eDone); }
          toResult(now, "again: roll onto GREEN");
        } else { ePos = 0; eNext = now + 300; st = M_ECHO_DEMO; flashLane = -1; lastOled = 0; }
      }
      break; }

    case M_RHYTHM_COUNT: {                                // four clicks, then the song starts
      uint32_t beat = (uint32_t)rEighth * 2;
      if (clicks < 4 && now - t0 >= (uint32_t)clicks * beat) { clicks++; beep(1300, 35); lastOled = 0; }
      if (now - t0 >= 4 * beat) { st = M_RHYTHM; rI = -1; noteEnd = now; lastOled = 0; break; }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, laneOf(S.n[0].s), 0.30f); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char sm[24]; snprintf(sm, sizeof sm, "%d ...", 5 - (clicks ? clicks : 1)); drawStatus("GET READY", sm); }
      break; }

    case M_RHYTHM: {
      int cl = laneNow();
      if (now >= noteEnd) {
        rI++;
        if (rI >= S.len) {
          int pct = 100 * hits / S.len;
          newBest = pct > bestOf[songI];
          if (newBest) { bestOf[songI] = pct; bestPut(MD_RHYTHM, songI, pct); }
          leveled = pct >= 70 && rEighth > S.eighthMs;
          if (leveled) rLevel++;
          toResult(now, leveled ? "again (faster): GREEN" : "again: roll onto GREEN");
          break;
        }
        uint32_t d = durMs(S.n[rI], rEighth);
        noteStart = now; noteEnd = now + d;
        hit = (cl == laneOf(S.n[rI].s));
        if (hit) { hits++; flash(cl, now, 150); }
        play(S.n[rI].s, soundMs(d), hit ? 1.0f : 0.35f);  // out of its lane the note still plays, softly
      } else if (!hit && cl == laneOf(S.n[rI].s)) {       // arrived while it sounds: it rings out in full
        hit = true; hits++; flash(cl, now, 150);
        if (noteEnd - now > 120) play(S.n[rI].s, soundMs(noteEnd - now), 1.0f);
      }
      if (now - lastFrame >= 16) {
        lastFrame = now;
        int L = laneOf(S.n[rI].s), L2 = rI + 1 < S.len ? laneOf(S.n[rI + 1].s) : -1;
        float near = (float)(now - noteStart) / (float)(noteEnd - noteStart);     // the next lane brightens as its turn nears
        drawLanes(now, L, L2 == L ? -1 : L2, 0.12f + 0.38f * (near > 1 ? 1 : near));
        strip.show();
      }
      if (now - lastOled >= 400) {
        lastOled = now;
        char big[28], sm[48];
        snprintf(big, sizeof big, "%d/%d", hits, rI + 1);
        snprintf(sm, sizeof sm, "in tune   note %d/%d", rI + 1, S.len);
        drawStatus(big, sm);
      }
      break; }

    case M_RESULT:
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        bool again = againTick(now, 1200);
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
        if (again) { cue(CUE_STEP, 880, 80); startMode(now); break; }
      }
      if (now - t0 >= 30000) {                            // nobody came back: the song list
        st = M_SONG; restartList();
        for (int i = 0; i < NSONG; i++) bestOf[i] = bestGet(mode, i);
      }
      break;
    }
  }
}
