// Music: the rails are a xylophone. Every note of a song has a colored key on the strip, with the low
// notes on the left. Three ways to play:
//   Play Along   The song waits for you: roll to the bright key, and its note sounds. The score is
//                your time. Then the device plays you the whole song.
//   Echo         The device plays a few notes. Repeat them by letting the ball rest on each key.
//                Every round is longer, and the third mistake ends the game.
//   Rhythm       The song doesn't wait. Be on each key while its note sounds.
#pragma once
#include "game_kit.h"

namespace music {
  // ---- the songs, all traditional ----
  // To add one, write its notes like these, then add it to SONG and SONG_NAMES, and 1 to SONGS. A
  // song can have 8 different notes, from -12 to 24.
  struct Note { int8_t semitone; uint8_t eighths; };           // 0 = middle C; the length in eighth notes
  const Note HOT_CROSS_BUNS[] = {
    {4,2},{2,2},{0,4}, {4,2},{2,2},{0,4}, {0,1},{0,1},{0,1},{0,1},{2,1},{2,1},{2,1},{2,1}, {4,2},{2,2},{0,4}
  };
  const Note MARYS_LAMB[] = {
    {4,2},{2,2},{0,2},{2,2}, {4,2},{4,2},{4,4}, {2,2},{2,2},{2,4}, {4,2},{7,2},{7,4},
    {4,2},{2,2},{0,2},{2,2}, {4,2},{4,2},{4,2},{4,2}, {2,2},{2,2},{4,2},{2,2}, {0,8}
  };
  const Note TWINKLE[] = {
    {0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4}, {5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,4},
    {7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4}, {7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4},
    {0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4}, {5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,4}
  };
  const Note ODE_TO_JOY[] = {
    {4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {4,3},{2,1},{2,4},
    {4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {2,3},{0,1},{0,4},
    {2,2},{2,2},{4,2},{0,2}, {2,2},{4,1},{5,1},{4,2},{0,2}, {2,2},{4,1},{5,1},{4,2},{2,2}, {0,2},{2,2},{-5,4},
    {4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {2,3},{0,1},{0,4}
  };
  const Note LONDON_BRIDGE[] = {
    {7,3},{9,1},{7,2},{5,2}, {4,2},{5,2},{7,4}, {2,2},{4,2},{5,4}, {4,2},{5,2},{7,4},
    {7,3},{9,1},{7,2},{5,2}, {4,2},{5,2},{7,4}, {2,4},{7,4}, {4,2},{0,6}
  };
  const Note JINGLE_BELLS[] = {
    {4,2},{4,2},{4,4}, {4,2},{4,2},{4,4}, {4,2},{7,2},{0,3},{2,1}, {4,8},
    {5,2},{5,2},{5,3},{5,1}, {5,2},{4,2},{4,2},{4,1},{4,1}, {4,2},{2,2},{2,2},{4,2}, {2,4},{7,4},
    {4,2},{4,2},{4,4}, {4,2},{4,2},{4,4}, {4,2},{7,2},{0,3},{2,1}, {4,8},
    {5,2},{5,2},{5,3},{5,1}, {5,2},{4,2},{4,2},{4,1},{4,1}, {7,2},{7,2},{5,2},{2,2}, {0,8}
  };

  struct Song {
    const Note* notes;
    int length;
    uint16_t eighthMs;                        // how long an eighth note lasts
    template <int N> constexpr Song(const Note (&notes)[N], uint16_t ms) : notes(notes), length(N), eighthMs(ms) {}
  };
  const int SONGS = 6;
  const Song SONG[SONGS] = {
    {HOT_CROSS_BUNS, 250}, {MARYS_LAMB, 215}, {TWINKLE, 230}, {ODE_TO_JOY, 240}, {LONDON_BRIDGE, 220}, {JINGLE_BELLS, 200}
  };
  const char* const SONG_NAMES[SONGS] = {
    "Hot Cross Buns", "Mary's Lamb", "Twinkle", "Ode to Joy", "London Bridge", "Jingle Bells"
  };

  // ---- the state of the game ----
  enum Mode : uint8_t { PLAY_ALONG, ECHO, RHYTHM };
  const Mode MENU_MODES[] = {RHYTHM, PLAY_ALONG, ECHO};        // the menu, from left to right
  const char* const MENU_NAMES[] = {"Rhythm", "Play Along", "Echo", "< Back"};
  const char* const MODE_TITLES[] = {"PLAY ALONG", "ECHO", "RHYTHM"};
  const char MODE_LETTERS[] = {'p', 'e', 'r'};                 // for the names of the saved scores
  const char* const MODE_LINES[] = {"the song waits", "copy it from memory", "keep up with it"};
  const char* const MODE_HOW[] = {
    "roll to the bright key. no hurry",
    "watch, then copy it. 3 strikes = out",
    "be on the bright key while its note plays"
  };

  enum Phase : uint8_t {
    CHOOSE_MODE, CHOOSE_SONG, INTRO, ALONG, ENCORE, ECHO_LISTEN, ECHO_REPEAT, ECHO_MISTAKE, COUNT_IN, IN_TIME, RESULT
  };
  Phase phase;
  uint32_t phaseStart, lastFrame, lastText;
  Mode mode;
  int songNumber;
  const Song* song = &SONG[0];
  int note;                                   // which note of the song it is at
  bool newBest;

  void setPhase(Phase next, uint32_t now) {
    phase = next;
    phaseStart = now;
    lastText = 0;
  }

  // ---- best scores, for each song and mode ----
  int bests[SONGS];                           // in the chosen mode, 0 = not played yet

  struct ScoreKey {                           // Echo with the third song is "me2"
    char text[8];
    ScoreKey(Mode m, int songNumber) { snprintf(text, sizeof text, "m%c%d", MODE_LETTERS[m], songNumber); }
    operator const char*() const { return text; }
  };
  int bestTime(int songNumber) { return bestScore(ScoreKey(PLAY_ALONG, songNumber), 0); }    // in 0.1 s
  void loadBests() {
    for (int i = 0; i < SONGS; i++) bests[i] = bestScore(ScoreKey(mode, i), 0);
  }
  void saveBest(int score) {
    bests[songNumber] = score;
    saveBestScore(ScoreKey(mode, songNumber), score);
  }
  void eraseBests() {
    for (Mode m : {PLAY_ALONG, ECHO, RHYTHM}) {
      for (int i = 0; i < SONGS; i++) eraseBestScore(ScoreKey(m, i));
    }
  }

  struct TimeText {                           // 754 tenths of a second is "1:15"
    char text[16];
    TimeText(int tenths) { snprintf(text, sizeof text, "%d:%02d", tenths / 600, tenths / 10 % 60); }
    operator const char*() const { return text; }
  };

  // ---- the keys: one for each different note of the song ----
  const int MAX_KEYS = 8;
  int8_t keyNotes[MAX_KEYS];
  int keys;
  int ballKey;                                // the key under the ball, -1 = none
  int flashKey;                               // a key lights up white when its note sounds
  uint32_t flashUntil;

  bool songHas(int semitone) {
    for (int i = 0; i < song->length; i++) if (song->notes[i].semitone == semitone) return true;
    return false;
  }
  void buildKeys() {
    keys = 0;
    for (int s = -12; s <= 24 && keys < MAX_KEYS; s++) if (songHas(s)) keyNotes[keys++] = s;
  }
  int keyOf(int semitone) {
    int k = 0;
    while (k < keys - 1 && keyNotes[k] != semitone) k++;
    return k;
  }
  int wantedKey(int n) { return n < song->length ? keyOf(song->notes[n].semitone) : -1; }

  uint32_t keyColor(int k) {                  // the colors of a child's xylophone
    static const uint32_t COLORS[12] = {
      0xFF0000, 0x808080, 0xFF5A00, 0x808080, 0xFFC800, 0x00DC28,     // C  -  D  -  E  F
      0x808080, 0x0050FF, 0x808080, 0x9600FF, 0x808080, 0xFF3C96      // -  G  -  A  -  B
    };
    return COLORS[(keyNotes[k] + 12) % 12];
  }

  // Another key takes over only when the ball is 0.6 LEDs past the border.
  void updateBallKey() {
    if (!present) { ballKey = -1; return; }
    float width = (float)NUM_LEDS / keys;
    float place = (ballPos + 0.5f) / width;   // 1.5 is the middle of the second key
    int k = constrain((int)floorf(place), 0, keys - 1);
    if (ballKey >= 0 && abs(k - ballKey) == 1) {
      float border = max(k, ballKey);
      if (fabsf(place - border) * width < 0.6f) k = ballKey;
    }
    ballKey = k;
  }

  void flash(int k, uint32_t now, uint32_t ms) {
    flashKey = k;
    flashUntil = now + ms;
  }

  // All keys glow faintly. `bright` is the one to roll to, `next` the one after it.
  void drawKeys(uint32_t now, int bright = -1, int next = -1, float nextLevel = 0) {
    strip.clear();
    for (int k = 0; k < keys; k++) {
      uint32_t color = keyColor(k);
      if (k == flashKey && now < flashUntil) color = strip.gamma32(dimColor(0xFFFFFF, 0.9f));
      else if (k == bright) color = strip.gamma32(dimColor(color, 0.80f + 0.20f * sinf(now * 0.010f)));
      else if (k == next) color = strip.gamma32(dimColor(color, nextLevel));
      else color = dimColor(strip.gamma32(color), 0.05f);
      LedRange leds = itemLeds(k, keys);
      fillLeds(leds.first, k < keys - 1 ? leds.last - 1 : leds.last, color);      // a dark LED between two keys
    }
    ballGlow(0xFFFFFF, 1.6f);
    strip.show();
  }

  // ---- playing notes ----
  void play(int semitone, uint32_t ms, float loudness = 1) {
    playMelodyNote(semitone, (keyNotes[0] + keyNotes[keys - 1]) / 2.0f, min(ms, (uint32_t)60000), loudness);
  }
  uint32_t lengthMs(int n, uint16_t eighthMs) { return song->notes[n].eighths * eighthMs; }
  // A note ends a little early, so that two equal ones sound like two.
  uint32_t soundMs(uint32_t lengthMs) { return lengthMs > 100 ? lengthMs - 40 : lengthMs; }

  // The serial console's y command: the keys of the last song, to try out the buzzer.
  void playScale() {
    static TuneStep scale[MAX_KEYS];
    buildKeys();
    for (int k = 0; k < keys; k++) scale[k] = {(uint16_t)(k + 1), 450};
    playTune(scale, keys, [](float step, uint16_t) { play(keyNotes[(int)step - 1], 380); });
    Serial.printf("\n>> Music test scale: %s, %d notes\n", SONG_NAMES[songNumber], keys);
  }

  // ---- the display ----
  void drawText(const char* big, const char* small) {
    oled.clearBuffer();
    drawCentered(SONG_NAMES[songNumber], 10, FONT_TEXT);
    drawTitle(big, 34);
    drawCentered(small, 56, FONT_TEXT);
    oled.sendBuffer();
  }

  void drawStar(int x, int y, bool filled) {
    int px[10], py[10];
    for (int i = 0; i < 10; i++) {
      float angle = i * 0.62832f - 1.5708f, radius = i % 2 ? 3.6f : 9.0f;
      px[i] = x + (int)lroundf(radius * cosf(angle));
      py[i] = y + (int)lroundf(radius * sinf(angle));
    }
    for (int i = 0; i < 10; i++) {
      int j = (i + 1) % 10;
      if (filled) oled.drawTriangle(x, y, px[i], py[i], px[j], py[j]);
      oled.drawLine(px[i], py[i], px[j], py[j]);
    }
  }

  void showResult(uint32_t now) {
    setPhase(RESULT, now);
    flashKey = -1;
    againPad.begin();
  }

  // ---- Play Along ----
  uint32_t started;                           // when the first note was played, 0 = not yet
  uint32_t lastNoteAt, nextNoteAt;            // nextNoteAt: when a ball that stays on a key plays the next note on it
  int keyBefore;

  // A fair time for a practiced player, in tenths of a second: a note on the same key takes as long
  // as in the song. Going to another key takes 0.55 s, and 0.045 s more for each LED.
  int parTime() {
    float seconds = 0;
    for (int i = 1; i < song->length; i++) {
      int distance = abs(wantedKey(i) - wantedKey(i - 1));
      if (distance) seconds += 0.55f + 0.045f * distance * NUM_LEDS / keys;
      else seconds += lengthMs(i - 1, song->eighthMs) / 1000.0f;
    }
    return (int)(seconds * 10 + 0.5f);
  }

  void finishAlong(uint32_t now) {
    int time = (nextNoteAt - started) / 100, par = parTime();
    int stars = time <= par ? 3 : time <= par * 3 / 2 ? 2 : 1;
    newBest = !bests[songNumber] || time < bests[songNumber];
    char text[48];
    oled.clearBuffer();
    for (int i = 0; i < 3; i++) drawStar(40 + i * 24, 11, i < stars);
    snprintf(text, sizeof text, "time %s  par %s", (const char*)TimeText(time), (const char*)TimeText(par));
    drawCentered(text, 34, FONT_TEXT);
    snprintf(text, sizeof text, "best %s", (const char*)TimeText(bests[songNumber]));
    drawCentered(newBest ? "NEW BEST TIME!" : text, 46);
    drawCentered("now listen: your song!", 62, FONT_SMALL);
    oled.sendBuffer();
    if (newBest) saveBest(time);
    setPhase(ENCORE, now);
    note = -1;
    nextNoteAt = now + 700;
    flashKey = -1;
  }

  void startAlong(uint32_t now) {
    setPhase(ALONG, now);
    note = 0;
    started = lastNoteAt = 0;
    nextNoteAt = now + 700;
    keyBefore = -1;
  }

  void tickAlong(uint32_t now) {
    if (note == song->length) {
      if (now >= nextNoteAt) {                // the last note has faded
        finishAlong(now);
        return;
      }
    } else if (ballKey == wantedKey(note)) {
      bool arrived = ballKey != keyBefore && now - lastNoteAt >= 90;
      if (arrived || now >= nextNoteAt) {
        uint32_t ms = lengthMs(note, song->eighthMs);
        play(song->notes[note].semitone, soundMs(ms));
        flash(ballKey, now, 130);
        if (!started) started = now;
        lastNoteAt = now;
        nextNoteAt = now + ms;
        note++;
      }
    }
    keyBefore = ballKey;

    if (every(16, lastFrame, now)) {
      int next = wantedKey(note + 1);
      drawKeys(now, wantedKey(note), next == wantedKey(note) ? -1 : next, 0.22f);
    }
    if (every(300, lastText, now)) {
      char text[24];
      snprintf(text, sizeof text, "note %d of %d", min(note + 1, song->length), song->length);
      drawText(TimeText(started ? (now - started) / 100 : 0), text);
    }
  }

  void tickEncore(uint32_t now) {             // the whole song, as a light show
    if (now >= nextNoteAt) {
      note++;
      if (note == song->length) {
        showResult(now);
        oled.setDrawColor(0);                 // only the last line of the display changes
        oled.drawBox(0, 54, 128, 10);
        oled.setDrawColor(1);
        drawCentered("again: roll onto GREEN", 62, FONT_SMALL);
        oled.sendBuffer();
        return;
      }
      uint32_t ms = lengthMs(note, song->eighthMs);
      play(song->notes[note].semitone, soundMs(ms));
      flash(wantedKey(note), now, soundMs(ms));
      nextNoteAt = now + ms;
    }
    if (every(16, lastFrame, now)) drawKeys(now);
  }

  // ---- Echo ----
  const int ECHO_NOTES = 16;                  // it uses the beginning of the song
  int echoLength, echoDone, strikes;          // the notes of this round; of the last complete one; the mistakes
  int lastKey;                                // the key of the last note. The ball has to leave it, or rest...
  bool leftLastKey;                           // ...on it a little longer, to play it again
  int restKey;
  uint32_t restSince, lastPlayed;

  int echoTotal() { return min(song->length, ECHO_NOTES); }

  void startListen(uint32_t now, uint32_t pause) {
    setPhase(ECHO_LISTEN, now);
    note = 0;
    nextNoteAt = now + pause;
  }
  void startEcho(uint32_t now) {
    echoLength = 2;
    echoDone = strikes = 0;
    startListen(now, 600);
  }

  void finishEcho(uint32_t now) {
    showResult(now);
    newBest = echoDone > bests[songNumber];
    char text[28];
    oled.clearBuffer();
    drawTitle(echoDone == echoTotal() ? "PERFECT ECHO!" : "ECHO", 14);
    snprintf(text, sizeof text, "you copied %d of %d", echoDone, echoTotal());
    drawCentered(text, 32, FONT_TEXT);
    snprintf(text, sizeof text, "best %d notes", bests[songNumber]);
    drawCentered(newBest ? "NEW BEST!" : text, 46);
    drawCentered("again: roll onto GREEN", 62, FONT_SMALL);
    oled.sendBuffer();
    if (newBest) saveBest(echoDone);
  }

  void tickListen(uint32_t now) {
    if (now >= nextNoteAt) {
      if (note == echoLength) {               // your turn
        setPhase(ECHO_REPEAT, now);
        note = 0;
        lastKey = restKey = ballKey;
        leftLastKey = false;
        restSince = lastPlayed = now;
        cue(CUE_READY);
        return;
      }
      uint32_t ms = lengthMs(note, song->eighthMs) * 13 / 10;  // a little slower than the song
      play(song->notes[note].semitone, soundMs(ms));
      flash(wantedKey(note), now, soundMs(ms));
      nextNoteAt = now + ms;
      note++;
    }
    if (every(16, lastFrame, now)) drawKeys(now);
    if (every(400, lastText, now)) {
      char text[24];
      snprintf(text, sizeof text, "%d notes", echoLength);
      drawText("WATCH", text);
    }
  }

  void echoNote(uint32_t now) {
    play(song->notes[note].semitone, 330);
    flash(ballKey, now, 220);
    lastKey = ballKey;
    leftLastKey = false;
    lastPlayed = restSince = now;
    lastText = 0;
    note++;
    if (note < echoLength) return;
    echoDone = echoLength;
    if (echoDone == echoTotal()) {
      finishEcho(now);
      playTune(TUNE_WIN);
    } else {
      echoLength = min(echoLength + (echoLength < 6 ? 1 : 2), echoTotal());
      startListen(now, 900);
    }
  }

  void echoMistake(uint32_t now) {
    setPhase(ECHO_MISTAKE, now);
    strikes++;
    flashKey = -1;
    cue(CUE_ERROR);
  }

  void tickRepeat(uint32_t now) {
    if (ballKey != restKey) {
      restKey = ballKey;
      restSince = now;
    }
    if (ballKey >= 0 && ballKey != lastKey) leftLastKey = true;
    bool rests = ballKey >= 0 && now - restSince >= 450 && fabsf(ballSpeed) < 8;
    bool right = ballKey == wantedKey(note);
    if (rests && leftLastKey) {
      if (right) echoNote(now);
      else echoMistake(now);
    } else if (rests && right && now - lastPlayed >= 650) {
      echoNote(now);
    } else if (now - lastPlayed >= 15000) {
      echoMistake(now);
    }
    if (phase != ECHO_REPEAT) return;
    if (every(16, lastFrame, now)) drawKeys(now);
    if (every(300, lastText, now)) {
      char text[24];
      snprintf(text, sizeof text, "%d of %d  strikes %d/3", note, echoLength, strikes);
      drawText("YOUR TURN", text);
    }
  }

  void tickMistake(uint32_t now) {            // plays the note it should have been
    uint32_t ms = now - phaseStart;
    int wanted = wantedKey(note);
    if (ms >= 350 && flashKey != wanted) {
      play(song->notes[note].semitone, 420);
      flash(wanted, now, 500);
    }
    if (every(16, lastFrame, now)) drawKeys(now);
    if (every(400, lastText, now)) {
      char text[24];
      snprintf(text, sizeof text, "strike %d of 3", strikes);
      drawText("NOT QUITE", text);
    }
    if (ms < 1400) return;
    flashKey = -1;
    if (strikes == 3) finishEcho(now);
    else startListen(now, 300);
  }

  // ---- Rhythm ----
  int level;                                  // how many times it has got faster
  uint16_t eighthMs;                          // the speed now
  int hits, clicks;
  bool hit;                                   // the ball has been on the key of this note
  uint32_t noteStart;

  void startRhythm(uint32_t now) {
    setPhase(COUNT_IN, now);
    uint32_t ms = 450;
    for (int i = 0; i < level; i++) ms = ms * 10 / 11;
    eighthMs = max(ms, (uint32_t)song->eighthMs);              // never faster than the song
    clicks = hits = 0;
  }

  void tickCountIn(uint32_t now) {
    uint32_t beat = eighthMs * 2, ms = now - phaseStart;
    if (clicks < 4 && ms >= clicks * beat) {
      clicks++;
      beep(1300, 35);
      lastText = 0;
    }
    if (ms >= 4 * beat) {
      setPhase(IN_TIME, now);
      note = -1;
      nextNoteAt = now;
      return;
    }
    if (every(16, lastFrame, now)) drawKeys(now, -1, wantedKey(0), 0.30f);
    if (every(400, lastText, now)) {
      char text[24];
      snprintf(text, sizeof text, "%d ...", 5 - clicks);
      drawText("GET READY", text);
    }
  }

  void finishRhythm(uint32_t now) {
    showResult(now);
    int percent = 100 * hits / song->length;
    newBest = percent > bests[songNumber];
    bool faster = percent >= 70 && eighthMs > song->eighthMs;
    if (faster) level++;
    char text[28];
    oled.clearBuffer();
    snprintf(text, sizeof text, "IN TUNE %d%%", percent);
    drawTitle(text, 14);
    snprintf(text, sizeof text, "%d of %d notes", hits, song->length);
    drawCentered(text, 32, FONT_TEXT);
    snprintf(text, sizeof text, "best %d%%", bests[songNumber]);
    drawCentered(newBest ? "NEW BEST!" : text, 46);
    drawCentered(faster ? "again (faster): GREEN" : "again: roll onto GREEN", 62, FONT_SMALL);
    oled.sendBuffer();
    if (newBest) saveBest(percent);
  }

  void tickInTime(uint32_t now) {
    if (now >= nextNoteAt) {
      note++;
      if (note == song->length) {
        finishRhythm(now);
        return;
      }
      uint32_t ms = lengthMs(note, eighthMs);
      noteStart = now;
      nextNoteAt = now + ms;
      hit = ballKey == wantedKey(note);
      play(song->notes[note].semitone, soundMs(ms), hit ? 1 : 0.35f);       // softer when the ball isn't there
      if (hit) {
        hits++;
        flash(ballKey, now, 150);
      }
    } else if (!hit && ballKey == wantedKey(note)) {           // it has come while the note sounds
      hit = true;
      hits++;
      flash(ballKey, now, 150);
      uint32_t left = nextNoteAt - now;
      if (left > 120) play(song->notes[note].semitone, soundMs(left));
    }

    if (every(16, lastFrame, now)) {
      int next = wantedKey(note + 1);
      float share = (float)(now - noteStart) / (nextNoteAt - noteStart);    // the next key brightens as its turn comes
      drawKeys(now, wantedKey(note), next == wantedKey(note) ? -1 : next, 0.12f + 0.38f * min(share, 1.0f));
    }
    if (every(400, lastText, now)) {
      char big[28], small[48];
      snprintf(big, sizeof big, "%d/%d", hits, note + 1);
      snprintf(small, sizeof small, "in tune   note %d/%d", note + 1, song->length);
      drawText(big, small);
    }
  }

  // ---- choosing, and the opening card ----
  LongList songList;

  const char* describeMode(int item) { return item < 3 ? MODE_LINES[MENU_MODES[item]] : ""; }
  const char* describeSong(int place) {
    static char text[26];
    int i = songList.itemAt(place);
    if (i < 0) return "";
    if (!bests[i]) return "not played yet";
    if (mode == PLAY_ALONG) snprintf(text, sizeof text, "best time %s", (const char*)TimeText(bests[i]));
    else snprintf(text, sizeof text, mode == ECHO ? "best: %d notes" : "best: %d%% in tune", bests[i]);
    return text;
  }

  void chooseSong(uint32_t now) {
    setPhase(CHOOSE_SONG, now);
    restartList();
    loadBests();
  }

  void tickChooseMode(uint32_t now) {
    int picked = listMenu(now, "MUSIC", MENU_NAMES, nullptr, describeMode);
    if (picked == 3) goScreen(GAMES_MENU);
    else if (picked >= 0) {
      mode = MENU_MODES[picked];
      songList.page = 0;
      chooseSong(now);
    }
  }

  void tickChooseSong(uint32_t now) {
    int picked = songList.pick(now, "pick a song", "more songs", "More Songs", SONG_NAMES, SONGS, nullptr, describeSong);
    if (picked == LongList::BACK) {
      setPhase(CHOOSE_MODE, now);
      restartList();
    } else if (picked >= 0) {
      songNumber = picked;
      song = &SONG[picked];
      level = 0;
      buildKeys();
      setPhase(INTRO, now);
      note = flashKey = -1;
      introCard(MODE_TITLES[mode], MODE_HOW[mode], ONE_PLAYER);
    }
  }

  void startGame(uint32_t now) {
    flashKey = -1;
    if (mode == PLAY_ALONG) startAlong(now);
    else if (mode == ECHO) startEcho(now);
    else startRhythm(now);
  }

  void tickIntro(uint32_t now) {              // the keys light up and sound, one after another
    int ms = now - phaseStart, k = ms < 700 ? -1 : (ms - 700) / 240;
    if (k >= 0 && k < keys && k != flashKey) {
      play(keyNotes[k], 200);
      flash(k, now, 200);
    }
    if (every(25, lastFrame, now)) drawKeys(now);
    if (ms >= 700 + keys * 240 + 900) startGame(now);
  }

  void tickResult(uint32_t now) {
    if (every(25, lastFrame, now)) {
      strip.clear();
      bool again = againPad.draw(now);
      ballGlow(0xFFFFFF, 1.8f);
      strip.show();
      if (again) {
        cue(CUE_STEP);
        startGame(now);
        return;
      }
    }
    if (now - phaseStart >= 30000) chooseSong(now);
  }

  void enter() {
    phase = CHOOSE_MODE;
    level = 0;
    ballKey = -1;
  }

  void tick(uint32_t now) {
    if (phase > CHOOSE_SONG) updateBallKey();
    switch (phase) {
      case CHOOSE_MODE:  tickChooseMode(now); break;
      case CHOOSE_SONG:  tickChooseSong(now); break;
      case INTRO:        tickIntro(now); break;
      case ALONG:        tickAlong(now); break;
      case ENCORE:       tickEncore(now); break;
      case ECHO_LISTEN:  tickListen(now); break;
      case ECHO_REPEAT:  tickRepeat(now); break;
      case ECHO_MISTAKE: tickMistake(now); break;
      case COUNT_IN:     tickCountIn(now); break;
      case IN_TIME:      tickInTime(now); break;
      case RESULT:       tickResult(now); break;
    }
  }
}

const Screen MUSIC = {"Music", music::enter, music::tick};
