#pragma once

// ============================================================================
// APP: QUICK DRAW — turn-based reaction duel. 5 rounds each; lowest total wins.
// ============================================================================
namespace quickDraw {
  enum DS : uint8_t { INTRO, PROMPT, ARM, FALSE_START, FIRE, RESULT, OVER };
  DS st; int player, round; uint32_t totals[2];
  float target; uint32_t t0, fireAt, lastOled, holdT0v, lastFrame;

  void enter() {
    player = 0; round = 0; totals[0] = totals[1] = 0; st = INTRO; holdT0v = 0; t0 = millis(); lastOled = 0;
    introCard("QUICK DRAW", "wait for the flash, then race to it", PS_TURNS);
  }
  void toPrompt(uint32_t now) { st = PROMPT; holdT0v = 0; lastOled = 0; ballMayBeOffUntil = now + 15000; }
  void falseStart(uint32_t now) {
    totals[player] += 1500; cue(CUE_ERROR, 150, 300);
    strip.clear(); strip.show();
    showMessage("FALSE START", "+1.5 s penalty");
    st = FALSE_START; t0 = now;
  }

  void tick(uint32_t now) {
    switch (st) {
    case INTRO:
      if (now - t0 >= 2600) toPrompt(now);
      break;

    case PROMPT: {
      if (now - lastOled >= 1000 || !lastOled) {
        lastOled = now;
        char a[24], b[72];
        snprintf(a, sizeof a, "PLAYER %d", player + 1);
        snprintf(b, sizeof b, "round %d of 5: hold the ball at the center light", round + 1);
        showMessage(a, b);
      }
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        strip.setPixelColor(21, strip.Color(60, 60, 60));
        ballGlow(0xFFFF00, 1.5f);
        strip.show();
      }
      if (ballStableNear(21, 2.5f, 900, now, holdT0v)) {
        st = ARM; t0 = now; fireAt = now + random(1200, 3500); ballMayBeOffUntil = 0;
        showMessage("STEADY...", "wait for the flash");
      }
      break; }

    case ARM:
      if (now - lastFrame >= 25) { lastFrame = now; strip.clear(); strip.show(); }
      if (!present || fabsf(ballPos - 21) > 3.0f) { falseStart(now); break; }     // rolled off or lifted too early
      if (now >= fireAt) {
        target = (random(0, 2) ? 21 + random(9, 17) : 21 - random(9, 15));
        if (target < 2) target = 2;
        st = FIRE; t0 = now; beep(1400, 120);
      }
      break;

    case FALSE_START:
      if (now - t0 >= 900) toPrompt(now);
      break;

    case FIRE: {
      // "no ball" shows LEAVE_MS after the lift, so a lift seen this soon came before the flash
      if (!present && now - t0 < LEAVE_MS) { falseStart(now); break; }
      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        for (int i = (int)target - 1; i <= (int)target + 1; i++)
          if (i >= 0 && i < NUM_LEDS) strip.setPixelColor(i, strip.Color(255, 255, 255));
        ballGlow(0xFFFF00, 1.8f);
        strip.show();
      }
      uint32_t ms = now - t0;
      bool got = present && fabsf(ballPos - target) <= 1.7f;
      if (got || ms >= 5000) {
        uint32_t score = got ? ms : 5000;
        totals[player] += score;
        char b[24]; snprintf(b, sizeof b, "%lu ms", (unsigned long)score);
        showMessage(got ? "HIT!" : "TIMEOUT", b);
        if (got) cue(CUE_POINT, 990, 150); else cue(CUE_ERROR, 200, 150);
        st = RESULT; t0 = now;
      }
      break; }

    case RESULT:
      if (now - t0 >= 1400) {
        player = 1 - player;
        if (player == 0) round++;
        if (round >= 5) {
          st = OVER; t0 = now;
          char b[48];
          snprintf(b, sizeof b, "P1 %.1f s   P2 %.1f s. lowest time wins", totals[0] / 1000.0f, totals[1] / 1000.0f);
          showMessage(totals[0] < totals[1] ? "PLAYER 1 WINS" : (totals[1] < totals[0] ? "PLAYER 2 WINS" : "DEAD HEAT"), b);
          jingleHigh();
        } else toPrompt(now);
      }
      break;

    case OVER:
      if (now - t0 >= 6500) goScreen(SCR_GAMES);
      break;
    }
  }
}
