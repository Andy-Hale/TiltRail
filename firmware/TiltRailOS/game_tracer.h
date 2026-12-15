#pragma once

// ============================================================================
// APP: TRACER — leader records a 20s run; follower chases the ghost.
// Versus: leader wants max tracking error. Coop: shared score = lead
// difficulty x time-in-lock.
// v8.0.0: after the hand-over the follower first holds the ball on the ghost's starting
// light, so the chase starts fair (it used to start on a timer, wherever the ball was);
// the universal exit waits while the rig changes hands; the result says what it means.
// ============================================================================
namespace tracer {
  enum TS : uint8_t { MODE, INTRO, LEADIN, RECORD, HANDOFF, FOLLOWIN, PLAYBACK, RESULT };
  TS st; bool coop;
  const int NSAMP = 400;                    // 20s @ 20Hz
  uint8_t rec[NSAMP];                       // position * 4 (fixed point)
  int recN; uint32_t t0, lastSamp, lastFrame, lastOled, holdT0;
  float lastLeadP, sumErr, teamPts; int nErr, nLock;

  void enter() { st = MODE; restartList(); }
  const char* modeTop(int i) {
    static const char* const T[3] = {"stay close: team score", "leader shakes follower", ""};
    return T[i < 3 ? i : 2];
  }
  float ghostAt(int idx) { return (rec[idx] - 2.0f) / 4.0f; }

  void tick(uint32_t now) {
    switch (st) {
    case MODE: {
      static const char* m[] = {"Co-op", "Versus", "< Back"};
      menuTop = modeTop;
      int pick = listMenu(now, "TRACER", m, 3);
      if (pick == 2) { goScreen(SCR_GAMES); break; }
      if (pick >= 0) {
        coop = (pick == 0);
        st = INTRO; t0 = now;
        strip.clear(); strip.show();
        introCard("TRACER", "leader rolls a path. follower chases it", PS_TURNS);
      }
      break; }

    case INTRO:
      if (now - t0 >= 2600) { st = LEADIN; t0 = now; showMessage("LEADER: READY", "recording in 3 s"); cue(CUE_READY, 523, 100); }
      break;

    case LEADIN:
      if (now - t0 >= 3000) {
        st = RECORD; t0 = now; lastSamp = 0; recN = 0; lastLeadP = present ? ballPos : 21;
        cue(CUE_GO, 1046, 200);
      }
      break;

    case RECORD: {
      if (now - lastSamp >= 50 && recN < NSAMP) {
        lastSamp = now;
        float p = present ? ballPos : lastLeadP;
        lastLeadP = p;
        rec[recN++] = (uint8_t)(fminf(fmaxf(p, 0), 42.0f) * 4.0f + 2.0f);
      }
      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        int prog = (int)((float)recN / NSAMP * NUM_LEDS);
        for (int i = 0; i < prog; i++) strip.setPixelColor(i, strip.Color(0, 30, 0));
        ballGlow(0x00FFFF, 2.2f);              // leader records in cyan
        strip.show();
      }
      if (now - lastOled >= 500) {
        lastOled = now;
        char b[40]; snprintf(b, sizeof b, "recording: %d s left", (NSAMP - recN) / 20);
        showMessage("LEADER", b);
      }
      if (recN >= NSAMP) {
        st = HANDOFF; t0 = now; holdT0 = 0;
        ballMayBeOffUntil = now + 25000;         // the rig is changing hands
        showMessage("PASS THE RIG", "follower: hold the ball on the blue light");
        jingleUp();
      }
      break; }

    case HANDOFF:                              // wait for the follower at the ghost's first position
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        float blink = 0.5f + 0.5f * sinf(now * 0.010f);
        glowAt(ghostAt(0), strip.Color(0, (uint8_t)(255 * blink), (uint8_t)(255 * blink)), 2.2f);
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (ballStableNear(ghostAt(0), 2.5f, 800, now, holdT0) || now - t0 >= 25000) {
        st = FOLLOWIN; t0 = now; ballMayBeOffUntil = 0;
        showMessage("FOLLOW THE GHOST", "starting in 3 s"); cue(CUE_READY, 523, 100);
      }
      break;

    case FOLLOWIN:
      if (now - lastFrame >= 25) {
        lastFrame = now; strip.clear();
        glowAt(ghostAt(0), 0x00FFFF, 2.2f); ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (now - t0 >= 3000) {
        st = PLAYBACK; t0 = now; sumErr = 0; nErr = 0; nLock = 0; teamPts = 0; lastSamp = 0;
        cue(CUE_GO, 1046, 200);
      }
      break;

    case PLAYBACK: {
      int idx = (now - t0) / 50;
      if (idx >= NSAMP) {                      // done — score it
        float avgErr = nErr ? sumErr / nErr : 8;
        int sync = nErr ? 100 * nLock / nErr : 0;
        st = RESULT; t0 = now;
        char a[22], b[64];
        if (coop) {
          int sc = (int)teamPts;
          int best = bestScore("tracer", 0);
          if (sc > best) { saveBestScore("tracer", sc); best = sc; }
          snprintf(a, sizeof a, "TEAM SCORE %d", sc);
          snprintf(b, sizeof b, "together %d%% of the time. best %d", sync, best);
          showMessage(a, b);
        } else {
          snprintf(b, sizeof b, "average gap %.1f LEDs. under 3.0: follower wins", avgErr);
          showMessage(avgErr > 3.0f ? "LEADER WINS" : "FOLLOWER WINS", b);
        }
        jingleUp();
        break;
      }
      float pg = ghostAt(idx);
      if (now - lastSamp >= 50) {
        lastSamp = now;
        float e = present ? fabsf(pg - ballPos) : 8.0f;
        if (e > 8) e = 8;
        sumErr += e; nErr++;
        if (e < 2.5f) nLock++;
        if (coop && e < 2.5f && idx > 0)
          teamPts += fabsf((rec[idx] - rec[idx - 1]) / 4.0f);   // lead difficulty while locked
      }
      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        glowAt(pg, 0x00FFFF, 2.2f);            // the ghost
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (now - lastOled >= 500) {
        lastOled = now;
        float e = present ? fabsf(pg - ballPos) : 8.0f;
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        drawCentered(coop ? "STAY LOCKED!" : "DON'T LOSE IT!", 12);
        oled.drawFrame(14, 26, 100, 10);
        int w = (int)fminf(e / 8.0f * 100, 100);
        if (w < 100) oled.drawBox(14, 26, 100 - w, 10);      // fuller bar = better tracking
        char b[20]; snprintf(b, sizeof b, "%d s left", (NSAMP - idx) / 20);
        drawCentered(b, 56);
        oled.sendBuffer();
      }
      break; }

    case RESULT:
      if (now - t0 >= 6500) goScreen(SCR_GAMES);
      break;
    }
  }
}
