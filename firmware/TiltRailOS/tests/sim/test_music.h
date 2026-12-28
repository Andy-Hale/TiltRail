// Music, and the sounds of the speaker and the buzzer.
#pragma once
#include "player.h"

double keyCenter(int k) {
  LedRange leds = itemLeds(k, music::keys);
  if (k < music::keys - 1) leds.last--;
  return (leds.first + leds.last) / 2.0;
}

// Where the note is that the song is at.
double noteCenter() { return keyCenter(music::keyOf(music::song->notes[music::note].semitone)); }

bool openMusic(int mode, int song) {
  if (!openGame(MUSIC)) return false;
  if (!pick(modePlace(mode), 4, [] { return music::phase == music::CHOOSE_SONG; })) return false;
  if (song < 4) return pick(song, 6, [] { return music::phase == music::INTRO; });
  if (!pick(4, 6, [] { return music::songList.page == 1; })) return false;  // More Songs
  run(1300);
  return pick(song - 4, itemsOnPage(music::songList), [] { return music::phase == music::INTRO; });
}

SCENARIO(music_along) {
  bootCalibrated(21);
  for (int song = 0; song < music::SONGS; song++) {
    if (song) {
      place(21);
      runUntil([] { return isOpen(MAIN_MENU) && present; }, 3000);
    }
    check(openMusic(0, song), "Play Along opens");
    run(400);
    if (song == 2) snap("music: mode card, keys lighting up");
    check(runUntil([] { return music::phase == music::ALONG; }, 6000), "starts");
    if (song == 2) {
      run(300);
      snap("music: Play Along, waiting on the bright key");
    }
    perLoop = [] {
      if (music::phase == music::ALONG && music::note < music::song->length) goTo(noteCenter());
    };
    int shot = 0;
    bool done = runUntil(
        [&] {
          if (song == 2 && music::note == 9 && !shot) {
            shot = 1;
            snap("music: Play Along mid-song");
          }
          return music::phase == music::ENCORE;
        },
        240000);
    perLoop = nullptr;
    check(done, "the song can be finished");
    int best = music::bestTime(song), par = music::parTime();
    printf("    Play Along %-15s %2d lanes, %2d notes: time %5.1f s, par %5.1f s\n", music::SONG_NAMES[song],
           music::keys, music::song->length, best / 10.0, par / 10.0);
    check(best > 0, "the time is saved for this song");
    check(best <= par * 3 / 2, "a steady player earns 2 stars or more");
    if (song == 2) {
      run(1500);
      snap("music: result during the encore");
    }
    check(runUntil([] { return music::phase == music::RESULT; }, 60000), "the encore ends in the result screen");
    if (song == 2) {
      run(300);
      snap("music: result + again pad");
    }
    lift();
    check(runUntil([] { return isOpen(MAIN_MENU); }, 6000), "lifting the ball leaves");
  }
}

SCENARIO(music_echo) {
  bootCalibrated(21);
  check(openMusic(1, 1), "Echo opens (Mary's Lamb)");
  check(runUntil([] { return music::phase == music::ECHO_LISTEN; }, 6000), "the demo plays");
  run(900);
  snap("music: Echo, watch");
  int shot = 0;
  perLoop = [] {
    if (music::phase == music::ECHO_REPEAT) goTo(noteCenter());
  };
  bool done = runUntil(
      [&] {
        if (music::phase == music::ECHO_REPEAT && music::echoLength == 4 && !shot) {
          shot = 1;
          run(200);
          snap("music: Echo, your turn");
        }
        return music::phase == music::RESULT;
      },
      400000);
  perLoop = nullptr;
  check(done, "Echo can be played to the end");
  printf("    Echo: copied %d of %d, strikes %d\n", music::echoDone, music::echoTotal(), music::strikes);
  check(music::echoDone == music::echoTotal() && music::strikes == 0,
        "a player with a perfect memory copies all 16 notes with no strike");
  run(300);
  snap("music: Echo result");
  // now get it wrong on purpose
  goTo(againPad.place);
  check(runUntil([] { return music::phase == music::ECHO_LISTEN; }, 8000), "again");
  check(runUntil([] { return music::phase == music::ECHO_REPEAT; }, 8000), "your turn");
  int wrong = (music::wantedKey(0) + 2) % music::keys;
  goTo(keyCenter(wrong));
  check(runUntil([] { return music::phase == music::ECHO_MISTAKE; }, 8000), "settling on a wrong key is a strike");
  run(700);
  snap("music: Echo, not quite");
  check(music::strikes == 1, "one strike");
  // staying still is never wrong
  check(runUntil([] { return music::phase == music::ECHO_REPEAT; }, 8000), "your turn again");
  level();
  int before = music::strikes;
  run(6000);
  check(music::strikes == before, "resting where you are is not a strike");
}

SCENARIO(echo_timeout) {
  bootCalibrated(21);
  check(openGame(MUSIC), "Music opens");
  check(pick(modePlace(music::ECHO), 4, [] { return music::phase == music::CHOOSE_SONG; }), "Echo");
  check(pick(0, 6, [] { return music::phase == music::INTRO; }), "Hot Cross Buns");
  perLoop = [] {
    if (music::phase != music::ECHO_REPEAT) return;
    goTo(noteCenter());
    if (music::note == 1) perLoop = nullptr;
  };
  check(runUntil([] { return music::phase == music::ECHO_REPEAT && music::note == 1; }, 30000),
        "the first note is copied");
  perLoop = nullptr;
  level();  // the ball stays on that note, and the next one is another
  check(runUntil([] { return music::strikes == 1; }, 20000),
        "Echo doesn't wait for ever: 15 s without the next note is a strike");
}

SCENARIO(music_rhythm) {
  bootCalibrated(21);
  check(openMusic(2, 0), "Rhythm opens (Hot Cross Buns)");
  check(runUntil([] { return music::phase == music::COUNT_IN; }, 6000), "count-in");
  run(600);
  snap("music: Rhythm count-in");
  int shot = 0;
  perLoop = [] {
    using namespace music;
    if (phase == IN_TIME && note >= 0) {  // head for the next key once this one has sounded for a moment
      bool next = hit && note + 1 < song->length && millis() - noteStart > (nextNoteAt - noteStart) / 2;
      goTo(keyCenter(wantedKey(note + (next ? 1 : 0))));
    } else if (phase == COUNT_IN)
      goTo(keyCenter(wantedKey(0)));
  };
  bool done = runUntil(
      [&] {
        if (music::phase == music::IN_TIME && music::note == 5 && !shot) {
          shot = 1;
          snap("music: Rhythm playing");
        }
        return music::phase == music::RESULT;
      },
      120000);
  perLoop = nullptr;
  check(done, "Rhythm finishes");
  int pct = 100 * music::hits / music::song->length;
  printf("    Rhythm (slowest speed): in tune %d%% (%d of %d)\n", pct, music::hits, music::song->length);
  check(pct >= 70, "a steady player is in tune for 70 % or more at the starting speed");
  run(300);
  snap("music: Rhythm result");
  // a player who never moves still hears the whole song and gets a result
  goTo(againPad.place);
  check(runUntil([] { return music::phase == music::IN_TIME; }, 12000), "again, one speed up");
  level();
  check(runUntil([] { return music::phase == music::RESULT; }, 120000), "the song plays through with nobody playing");
  check(music::level == 1, "the speed stays");
  check(runUntil([] { return music::phase == music::CHOOSE_SONG; }, 40000), "left alone, it goes back to the songs");
  run(1300);
  check(pick(1, 6, [] { return music::phase == music::INTRO; }) && music::level == 0,
        "another song starts at the slowest speed again");
}

// Plays every sound of a speaker device into a WAV file in the output folder, and checks the mix.
SCENARIO(sounds) {
  bootCalibrated(21);
  lift();
  run(2500);  // no ball: the menu picks nothing, and attract mode is silent
#if !HAS_SPEAKER
  cue(CUE_STEP);
  run(30);
  check(world::buzzer.duty > 0, "G2: a cue is a beep");
  run(200);
  check(world::buzzer.duty == 0, "and it ends");
  cue(CUE_WAKE);
  run(30);
  check(world::buzzer.duty == 0, "G2: a cue it leaves out is silent");
#else
  static const char* const NAMES[CUE_COUNT] = {
      "hover", "select", "back", "place", "error", "cancel", "success", "tick", "go",  "ready",  "step",  "point",
      "best",  "over",   "warn", "wake",  "sleep", "plug",   "unplug",  "on",   "off", "volume", "level", "open"};
  auto capture = [](const std::string& name, const std::function<void()>& make, uint32_t forMs) {
    run(400);
    world::sound.clear();
    world::recordSound = true;
    make();
    run(forMs);
    world::recordSound = false;
    int pk = 0;
    double e = 0;
    for (int16_t v : world::sound) {
      int a = v < 0 ? -v : v;
      if (a > pk) pk = a;
      e += (double)v * v;
    }
    saveSound("sound_" + name, world::sound);
    return std::make_pair(pk, std::sqrt(e / std::max<size_t>(1, world::sound.size())));
  };
  settings.volume = 4;  // Loud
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
  auto rn = capture(
      "note_recall_pads",
      [] {
        for (int k = 0; k < 4; k++) {
          recall::playPad(k, 400);
          run(480);
        }
      },
      600);
  check(rn.first > 3000 && rn.first < 17000, "Recall's four pad notes sound, below half of full scale");
  auto rl = capture(
      "lead_blips_and_slide",
      [] {
        beep(523, 120);
        run(250);
        beep(1046, 200);
        run(350);
        for (int i = 0; i < 100; i++) {
          beep((uint16_t)(120 * pow(2.0, i / 25.0)));
          run(20);
        }
        silence();
      },
      400);
  check(rl.first > 2000 && rl.first < 17000, "the lead voice sounds");
  capture("tune_win", [] { playTune(TUNE_WIN); }, 1200);
  capture(
      "jingles_select_back_best_over",
      [] {
        cue(CUE_SELECT);
        run(300);
        cue(CUE_BACK);
        run(300);
        cue(CUE_BEST);
        run(300);
        cue(CUE_OVER);
      },
      500);
  auto rz = capture(
      "lava_sizzle",
      [] {
        for (int i = 0; i < 12; i++) {
          sizzle();
          run(45);
        }
      },
      300);
  check(rz.first > 300, "Lava's sizzle sounds");
  music::song = &music::SONG[3];
  music::buildKeys();
  capture(
      "music_ode_to_joy_phrase",
      [] {
        static const int8_t n[15] = {4, 4, 5, 7, 7, 5, 4, 2, 0, 0, 2, 4, 4, 2, 2};
        for (int i = 0; i < 15; i++) {
          music::play(n[i], 300, 1.0f);
          run(330);
        }
      },
      700);
  // many voices at once stay inside the limit
  world::loudest = 0;
  capture(
      "stress_all_voices",
      [] {
        for (int i = 0; i < 6; i++) {
          cue(CUE_BEST);
          playNote(262, 500, 1);
          playNote(330, 500, 1);
          playNote(392, 500, 1);
          beep(300);
          sizzle();
          run(60);
        }
        silence();
      },
      900);
  printf("    all voices at once: peak %d of 32767\n", world::loudest);
  check(world::loudest < 27000, "the mix is limited: several voices at once do not clip");
  // volume: each step is quieter than the one above, and Mute is silent
  int last = 99999;
  bool falling = true;
  for (int v = 4; v >= 1; v--) {
    settings.volume = (uint8_t)v;
    auto r = capture(std::string("volume_") + volumeMenu::ITEMS[v], [] { cue(CUE_SELECT); }, 500);
    if (r.first >= last) falling = false;
    last = r.first;
  }
  check(falling && last > 20, "each volume step is quieter than the one above, and Whisper still sounds");
  settings.volume = 0;
  auto rm = capture(
      "volume_Mute",
      [] {
        cue(CUE_SELECT);
        playNote(440, 200, 1);
        beep(440, 100);
      },
      400);
  check(rm.first == 0, "Mute is silent");
  settings.volume = 3;
#endif
}
