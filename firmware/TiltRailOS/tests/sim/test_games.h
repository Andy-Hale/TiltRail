// The games, except for Lava (test_lava.h) and Music (test_music.h).
#pragma once
#include "player.h"

SCENARIO(chase) {
  bootCalibrated(21);
  lumenChase::saveBest(14);
  check(openGame(LUMEN_CHASE), "Lumen Chase opens");
  run(500);
  snap("chase: title");
  uint32_t t0 = millis();
  check(runUntil([] { return lumenChase::phase == lumenChase::COUNTDOWN; }, 5000), "hold starts it");
  check(millis() - t0 >= 1400, "the title is on screen at least 1.5 s before the countdown");
  static int mostLit[lumenChase::WIDEST + 1], lastWidth;
  static uint32_t widthSince;
  std::fill(std::begin(mostLit), std::end(mostLit), 0);
  perLoop = [] {
    using namespace lumenChase;
    if (phase != PLAY) return;
    goTo(zoneMiddle());
    if (width != lastWidth) widthSince = millis();
    lastWidth = width;
    if (millis() - widthSince < 50) return;
    int lit = 0;                                         // the zone is yellow or green: no blue. (The ball's light is white)
    const uint8_t* leds = strip.frontPixels();           // green, red and blue
    for (int i = 0; i < NUM_LEDS; i++) if ((leds[3 * i] || leds[3 * i + 1]) && !leds[3 * i + 2]) lit++;
    mostLit[width] = std::max(mostLit[width], lit);
  };
  check(runUntil([] { return lumenChase::phase == lumenChase::PLAY; }, 5000), "play");
  run(9000);
  snap("chase: playing");
  check(runUntil([] { return lumenChase::phase == lumenChase::RESULT; }, 80000), "70 s game ends");
  perLoop = nullptr;
  run(500);
  snap("chase: game over");
  printf("    Lumen Chase: scored %d\n", lumenChase::score);
  check(lumenChase::score >= 15, "a steady player scores");
  for (int width = lumenChase::NARROWEST; width <= lumenChase::WIDEST; width++) {
    check(mostLit[width] == width, "a zone of " + std::to_string(width) + " lights as many LEDs, not " +
                                       std::to_string(mostLit[width]));
  }
}

int playChase(bool lifts) {
  static uint32_t liftedAt;
  static int aim;
  static bool lifting;
  liftedAt = 0;
  aim = -1;
  lifting = lifts;
  place(21);
  check(openGame(LUMEN_CHASE), "Lumen Chase opens");
  runUntil([] { return lumenChase::phase == lumenChase::PLAY; }, 12000);
  uint32_t t0 = millis();
  perLoop = [] {
    if (lumenChase::phase != lumenChase::PLAY) return;
    if (!lifting) {
      goTo(lumenChase::zoneMiddle());
      return;
    }
    // lift the ball, take a moment to aim, and drop it into the zone
    if (lumenChase::zoneStart != aim) {
      aim = lumenChase::zoneStart;
      lift();
      liftedAt = millis();
    } else if (!ball.on && millis() - liftedAt >= 700)
      place(lumenChase::zoneMiddle());
  };
  runUntil([] { return lumenChase::phase == lumenChase::RESULT; }, 400000);
  perLoop = nullptr;
  printf("    Lumen Chase, %s: %d points in %.0f s\n",
         lifts ? "lifting the ball and dropping it in" : "rolling the ball", lumenChase::score,
         (millis() - t0) / 1000.0);
  check(millis() - t0 < 75000, "the round takes 70 s, however the ball is moved");
  return lumenChase::score;
}

SCENARIO(chase_lift) {
  bootCalibrated(21);
  int rolling = playChase(false);
  if (!isOpen(MAIN_MENU)) {
    lift();
    runUntil([] { return isOpen(MAIN_MENU); }, 12000);
  }
  int lifting = playChase(true);
  check(lifting <= rolling * 1.15, "lifting the ball and aiming is worth about as much as rolling it");
}

SCENARIO(chase_again) {
  bootCalibrated(21);
  check(openGame(LUMEN_CHASE), "Lumen Chase opens");
  runUntil([] { return lumenChase::phase == lumenChase::PLAY; }, 12000);
  check(runUntil([] { return lumenChase::phase == lumenChase::RESULT; }, 80000), "the round ends");
  run(1000);
  snap("chase: game over");
  level();
  run(6000);
  snap("chase: again?");
  check(lumenChase::phase == lumenChase::RESULT && litPixels() > 0,
        "a ball left where it is doesn't start a new round");
  goTo(againPad.place);
  check(runUntil([] { return lumenChase::phase == lumenChase::COUNTDOWN; }, 8000), "holding it on the green pad does");
  runUntil([] { return lumenChase::phase == lumenChase::RESULT; }, 90000);
  level();
  check(runUntil([] { return isOpen(GAMES_MENU); }, 65000), "after a minute alone it goes back to the list of games");
}

SCENARIO(summit) {
  bootCalibrated(28);
  check(openGame(SUMMIT_PUTT), "Summit Putt opens");
  run(600);
  snap("summit: card");
  check(runUntil([] { return summitPutt::playing; }, 5000), "first hole");
  check(std::fabs(summitPutt::pin - ballPos) >= 7.5f, "the first green is not under the ball");
  run(300);
  perLoop = [] {
    if (summitPutt::playing) goTo(summitPutt::pin);
  };
  run(2500);
  snap("summit: playing");
  check(runUntil([] { return isOpen(MESSAGE); }, 120000), "nine holes can be finished");
  perLoop = nullptr;
  snap("summit: round done");
  printf("    Summit Putt: %d strokes (par 18), smallest green +/-%.2f LED\n", summitPutt::total, summitPutt::reach);
  check(summitPutt::reach >= 1.49f, "the green never shrinks below 3 LEDs");
}

int summitStrokes() { return summitPutt::total + (isOpen(SUMMIT_PUTT) ? summitPutt::strokes : 0); }

SCENARIO(summit_edge) {
  bootCalibrated(28);
  check(openGame(SUMMIT_PUTT), "Summit Putt opens");
  runUntil([] { return summitPutt::playing; }, 5000);
  // a ball held by hand on the edge of the green: it trembles by a third of an LED
  int worst = 0, tried = 0;
  for (double off = 0.6; off >= -0.61 && isOpen(SUMMIT_PUTT); off -= 0.05) {
    static double edge;
    edge = summitPutt::pin + summitPutt::reach + off;
    if (edge > 41) edge = summitPutt::pin - summitPutt::reach - off;
    lift();
    run(600);
    int before = summitStrokes();
    place(edge);
    perLoop = [] {
      if (ball.on) ball.x = edge + 0.3 * std::sin(millis() * 0.02);
    };
    run(4000);
    perLoop = nullptr;
    worst = std::max(worst, summitStrokes() - before);
    tried++;
  }
  printf("    Summit Putt: a ball trembling on the green's edge costs up to %d stroke(s), %d places tried\n", worst,
         tried);
  check(tried >= 10 && worst == 1, "a ball that trembles on the edge of the green counts as one stroke");
}

SCENARIO(quickdraw) {
  bootCalibrated(21);
  check(openGame(QUICK_DRAW), "Quick Draw opens");
  run(600);
  snap("quick draw: card");
  perLoop = [] {
    using namespace quickDraw;
    if (phase == GET_READY || phase == STEADY)
      goTo(21);
    else if (phase == RACE)
      goTo(target);
  };
  check(runUntil([] { return quickDraw::phase == quickDraw::GET_READY; }, 5000), "prompt");
  run(400);
  snap("quick draw: player 1 prompt");
  check(runUntil([] { return quickDraw::phase == quickDraw::STEADY; }, 6000), "armed");
  snap("quick draw: steady");
  check(runUntil([] { return quickDraw::phase == quickDraw::RACE; }, 6000), "fire");
  run(150);
  snap("quick draw: fire");
  check(runUntil([] { return quickDraw::phase == quickDraw::HIT; }, 7000), "result");
  snap("quick draw: hit");
  check(runUntil([] { return isOpen(MESSAGE); }, 120000), "ten shots finish");
  perLoop = nullptr;
  snap("quick draw: final");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 9000), "back to Games");
}

SCENARIO(quickdraw_lift) {
  bootCalibrated(21);
  check(openGame(QUICK_DRAW), "Quick Draw opens");
  perLoop = [] {
    if (quickDraw::phase == quickDraw::GET_READY) {
      if (!ball.on) place(21);
      goTo(21);
    }
  };
  check(runUntil([] { return quickDraw::phase == quickDraw::STEADY; }, 20000), "armed");
  perLoop = nullptr;
  lift();  // before the flash, to drop it on the light afterwards
  runUntil([] { return quickDraw::totalMs[0] > 0; }, 6000);
  check(quickDraw::phase != quickDraw::RACE && quickDraw::totalMs[0] == 1500,
        "lifting the ball early is a false start");
}

SCENARIO(tracer) {
  bootCalibrated(21);
  check(openGame(TRACER), "Tracer opens");
  run(1300);
  snap("tracer: mode");
  check(pick(0, 3, [] { return tracer::phase == tracer::INTRO; }), "Co-op");
  run(500);
  snap("tracer: card");
  check(runUntil([] { return tracer::phase == tracer::RECORD; }, 9000), "recording");
  static double wp = 30;
  static uint64_t nextWp = 0;
  perLoop = [] {
    if (tracer::phase == tracer::RECORD && world::us >= nextWp) {
      wp = 4 + world::frand() * 34;
      nextWp = world::us + 1800000;
      goTo(wp);
    }
  };
  run(5000);
  snap("tracer: leader recording");
  check(runUntil([] { return tracer::phase == tracer::HAND_OVER; }, 25000), "hand-over");
  perLoop = nullptr;
  run(300);
  snap("tracer: pass the rig");
  // the hand-over takes a while with the ball lifted: the game must wait
  lift();
  run(9000);
  check(isOpen(TRACER) && tracer::phase == tracer::HAND_OVER,
        "9 s with the ball off during the hand-over does not end the game");
  place(35);
  goTo(tracer::ghostAt(0));
  check(runUntil([] { return tracer::phase == tracer::FOLLOWER_READY; }, 9000),
        "the follower's ball on the blue light starts the chase");
  check(std::fabs(ballPos - tracer::ghostAt(0)) <= 2.6f, "the chase starts with the ball at the ghost");
  perLoop = [] {
    if (tracer::phase == tracer::CHASE) {
      int i = (millis() - tracer::phaseStart) / 50 + 6;
      if (i > 399) i = 399;
      goTo(tracer::ghostAt(i));
    }
  };
  check(runUntil([] { return tracer::phase == tracer::CHASE; }, 6000), "playback");
  run(6000);
  snap("tracer: following");
  check(runUntil([] { return isOpen(MESSAGE); }, 25000), "result");
  perLoop = nullptr;
  snap("tracer: co-op result");
  printf("    Tracer co-op: team %d, in sync %d%%\n", (int)tracer::points,
         tracer::gaps ? 100 * tracer::together / tracer::gaps : 0);
  check(runUntil([] { return isOpen(GAMES_MENU); }, 9000), "back to Games");
}

SCENARIO(tracer_versus) {
  bootCalibrated(21);
  check(openGame(TRACER), "Tracer opens");
  check(pick(1, 3, [] { return tracer::phase == tracer::INTRO; }), "Versus");
  run(600);
  snap("tracer versus: card");
  check(runUntil([] { return tracer::phase == tracer::RECORD; }, 9000), "recording");
  static double wp = 30;
  static uint64_t nextWp = 0;
  perLoop = [] {
    if (tracer::phase == tracer::RECORD && world::us >= nextWp) {
      wp = 4 + world::frand() * 34;
      nextWp = world::us + 900000;
      goTo(wp);
    }
  };
  check(runUntil([] { return tracer::phase == tracer::HAND_OVER; }, 25000), "hand-over");
  perLoop = nullptr;
  goTo(tracer::ghostAt(0));
  check(runUntil([] { return tracer::phase == tracer::CHASE; }, 12000), "the chase starts");
  perLoop = [] {
    if (tracer::phase == tracer::CHASE) {
      int i = (millis() - tracer::phaseStart) / 50;
      if (i > 399) i = 399;
      goTo(tracer::ghostAt(i));
    }
  };
  run(5000);
  snap("tracer versus: following");
  check(runUntil([] { return isOpen(MESSAGE); }, 25000), "result");
  perLoop = nullptr;
  snap("tracer versus: result");
  check(runUntil([] { return isOpen(GAMES_MENU); }, 9000), "back to Games");
  // a leader who does not move at all
  goTo(itemCenter(1, itemsOnPage(gamesMenu::list)));
  check(gamesMenu::list.page == 1 && runUntil([] { return isOpen(TRACER); }, 9000),
        "Tracer again (the game came back to More Games)");
  check(pick(1, 3, [] { return tracer::phase == tracer::INTRO; }), "Versus");
  level();
  runUntil([] { return tracer::phase == tracer::HAND_OVER || !isOpen(TRACER); }, 40000);
  run(1500);
  snap("tracer versus: leader never moved");
  run(1000);
  check(tracer::phase == tracer::HAND_OVER, "the leader's own ball at the start doesn't end the hand-over at once");
  check(runUntil([] { return tracer::phase == tracer::FOLLOWER_READY; }, 3000), "but the follower's does");
}

bool toneSounds() {
#if HAS_SPEAKER
  return mixer::lead.askOn;
#else
  return world::buzzer.duty > 0;
#endif
}

SCENARIO(rainbow_play) {
  bootCalibrated(21);
  check(openGame(RAINBOW_PLAY), "Rainbow Play opens");
  run(2500);
  check(toneSounds(), "the ball plays a tone");
  world::serialIn += "C";
  check(runUntil([] { return isOpen(CALIBRATE); }, 500), "another screen opens, with the ball still on the rails");
  run(800);
  check(!toneSounds(), "the tone ends with the game");
}

SCENARIO(tracer_dark) {
  bootCalibrated(21);
  check(openGame(TRACER), "Tracer opens");
  check(pick(0, 3, [] { return tracer::phase == tracer::INTRO; }), "Co-op");
  run(300);
  check(litPixels() == 0, "the menu's lights are off while Tracer explains itself");
}

std::vector<int> recallForce;  // when set, the sequence the next games will use

void recallPlayer() {
  using namespace recall;
  if (!isOpen(RECALL)) return;
  if (!recallForce.empty() && phase == WATCH && step == 0 && length <= (int)recallForce.size())
    sequence[length - 1] = (uint8_t)recallForce[length - 1];
  if (phase != REPEAT) return;
  int want = sequence[step];
  if (mustLeave == want) {  // roll out of the pad first, toward a neighbor
    int nb = want > 0 ? want - 1 : want + 1;
    goTo(want > nb ? padLeds(want).first - 2.2 : padLeds(want).last + 2.2);
  } else
    goTo(padLeds(want).first + 4.5);
}

SCENARIO(recall) {
  bootCalibrated(21);
  check(openGame(RECALL), "Recall opens");
  run(900);
  snap("recall: how to play");
  recallForce = {2, 2, 2, 0, 3, 3, 1, 1, 0};  // repeats on purpose: the same pad two and three times running
  perLoop = recallPlayer;
  check(runUntil([] { return recall::phase == recall::WATCH; }, 5000), "the first sequence plays");
  run(900);
  snap("recall: watch");
  check(runUntil([] { return recall::phase == recall::REPEAT; }, 5000), "then it is the player's turn");
  run(500);
  snap("recall: your turn");
  bool failed = false;
  int worst = 0;
  uint64_t end = world::us + 400ull * 1000000;
  while (world::us < end && recall::score < 9) {
    oneLoop();
    if (recall::phase == recall::MISTAKE) {
      failed = true;
      break;
    }
    if (recall::length > worst) {
      worst = recall::length;
      if (worst == 4 || worst == 8) {
        run(1500);
        char b[40];
        snprintf(b, sizeof b, "recall: round %d", worst);
        snap(b);
      }
    }
  }
  printf("    the simulated player copied %d steps (with pads repeated 2 and 3 times in a row)\n", recall::score);
  check(!failed && recall::score >= 9, "a careful player copies a 9-step sequence with repeated colors");
  check(bestScore("recall", 0) >= 9, "the best is saved as it grows");
  // now a mistake: settle on a wrong pad
  recallForce.clear();
  perLoop = nullptr;
  goTo(21.0);  // wait on the dark LED between two pads: from there any pad can be rolled into
  check(runUntil([] { return recall::phase == recall::REPEAT; }, 20000), "the next turn");
  {
    int wrong = (recall::sequence[0] + 2) % 4;
    goTo(recall::padLeds(wrong).first + 4.5);
  }
  check(runUntil([] { return recall::phase == recall::MISTAKE; }, 9000) && !recall::tooSlow,
        "settling on a wrong pad ends the game (the first mistake)");
  run(900);
  snap("recall: not quite");
  check(runUntil([] { return recall::phase == recall::RESULT; }, 4000), "the result screen");
  run(700);
  snap("recall: result");
  check(recall::score >= 9 && recall::bestLength == recall::score, "the score is the longest sequence copied");
  // again: a new, different sequence each game
  std::vector<std::string> seqs;
  for (int g = 0; g < 6; g++) {
    goTo(againPad.place);
    check(runUntil([] { return recall::phase == recall::WATCH && recall::length == 1; }, 9000),
          "rolling onto the green pad starts a new game");
    perLoop = recallPlayer;
    uint64_t e2 = world::us + 120ull * 1000000;
    while (world::us < e2 && recall::length < 7 && recall::phase != recall::MISTAKE) oneLoop();
    std::string q;
    for (int i = 0; i < 6; i++) q += (char)('0' + recall::sequence[i]);
    seqs.push_back(q);
    perLoop = nullptr;
    {
      int k = recall::length;
      runUntil([k] { return recall::phase == recall::REPEAT && recall::length == k; }, 15000);
    }
    level();
    check(runUntil([] { return recall::phase == recall::MISTAKE; }, 12000) && recall::tooSlow,
          "doing nothing for too long ends the game too");
    check(runUntil([] { return recall::phase == recall::RESULT; }, 4000), "result");
  }
  std::set<std::string> uniq(seqs.begin(), seqs.end());
  printf("    six games' first six steps: %s %s %s %s %s %s\n", seqs[0].c_str(), seqs[1].c_str(), seqs[2].c_str(),
         seqs[3].c_str(), seqs[4].c_str(), seqs[5].c_str());
  check(uniq.size() >= 5, "every game has a new random sequence");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
  // Reset Scores lists Recall
  place(21);
  run(300);
  check(pick(2, 4, [] { return isOpen(SETTINGS_MENU); }), "Settings");
  check(pick(SET_TOOLS, SET_N, [] { return isOpen(TOOLS_MENU); }), "Tools");
  check(pick(TOOL_RESET, TOOL_N, [] { return isOpen(RESET_SCORES_MENU); }), "Reset Scores");
  check(pick(2, 6, [] { return isOpen(CONFIRM); }), "Recall -> the guard");
  perLoop = confirmReader;
  check(runUntil([] { return !isOpen(CONFIRM); }, 40000), "confirmed");
  perLoop = nullptr;
  check(bestScore("recall", 0) == 0, "Recall's best is reset");
}

// The rules that keep it fair when the first mistake ends the game.
SCENARIO(recall_rules) {
  bootCalibrated(5);
  check(openGame(RECALL), "Recall opens");
  // 1. a ball already resting on the right pad does not count: it has to roll in
  check(runUntil([] { return recall::phase == recall::WATCH; }, 5000), "watch");
  goTo(recall::padLeds(1).first + 4.5);
  recall::sequence[0] = 1;
  check(runUntil([] { return recall::phase == recall::REPEAT; }, 6000),
        "your turn, with the ball resting on the pad that is wanted");
  run(3500);
  check(recall::phase == recall::REPEAT && recall::step == 0, "a resting ball is not counted");
  run(300);
  snap("recall: roll out, then in");
  check(drew("roll out, then in"), "the screen says to roll out and back in");
  recallForce = {1, 3};
  perLoop = recallPlayer;
  check(runUntil([] { return recall::score >= 1; }, 9000), "rolling out and back in counts");
  // 2. rolling through other pads on the way is free: pad 1 -> pad 3 crosses pad 2
  check(runUntil([] { return recall::score >= 2; }, 30000),
        "pad 1, then pad 3: crossing pad 2 on the way is not a mistake");
  // 3. a wobble at a pad's edge is not a settle: rest on the dark LED between two pads
  perLoop = nullptr;
  check(runUntil([] { return recall::phase == recall::REPEAT && recall::length == 3; }, 15000), "round 3");
  goTo(recall::padLeds(recall::sequence[0] == 3 ? 2 : recall::sequence[0]).last + 1.0);
  run(5000);
  check(recall::phase == recall::REPEAT && recall::step == 0, "a ball resting between two pads counts as neither");
  // 4. every text fits the screen even with a long sequence and a 2-digit best
  recall::bestLength = 64;
  recall::length = 24;
  recall::step = 0;
  run(800);
  snap("recall: 24 steps");
  lift();
  check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "leave");
  recallForce.clear();
}
