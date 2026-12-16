// Sound: what the menus and games call. An E2 plays it on its speaker (sound_speaker.h), a G2
// on its buzzer (sound_buzzer.h). Nothing here waits: a sound goes on while the loop runs.
#pragma once
#include "settings.h"

extern bool bus5V;                            // in power.h: without the 5 V supply there is no sound

// The interface sounds, in the order of ZEN_SOUNDS in src/zen_sounds.h.
enum Cue : uint8_t {
  CUE_HOVER, CUE_SELECT, CUE_BACK, CUE_PLACE, CUE_ERROR, CUE_CANCEL, CUE_SUCCESS, CUE_TICK,
  CUE_GO, CUE_READY, CUE_STEP, CUE_POINT, CUE_BEST, CUE_OVER, CUE_WARN, CUE_WAKE,
  CUE_SLEEP, CUE_PLUG, CUE_UNPLUG, CUE_ON, CUE_OFF, CUE_VOLUME, CUE_LEVEL, CUE_OPEN, CUE_COUNT
};
void cue(Cue which, float rate = 1.0f);       // rate 1.06 is a half tone higher, 0.94 a half tone lower

void beep(float pitch, uint16_t ms = 0);      // a plain tone. 0 ms: until silence() or the next beep
void playNote(float hz, uint16_t ms, float loudness = 1.0f);   // struck, like a xylophone's

// A note of a melody, in semitones above middle C. A buzzer is loud only in a narrow range, so a
// G2 moves the whole melody there. For that it has to know the middle of the melody's range.
void playMelodyNote(float semitone, float middle, uint16_t ms, float loudness = 1.0f);
void sizzle();                                // a short crackle: lava
void silence();                               // everything ends

// These are for power.h and this file only.
void startSound();
void switchAmp(bool on);
void stopVoices();
void endBeep();
uint32_t beepUntil = 0;                       // when a timed beep ends (0: it has no end)

// The speaker's amplifier is on only while there can be something to hear.
void applyVolume() { switchAmp(bus5V && settings.volume > 0); }

// ---- tunes: a few notes, played one after another by updateSound() ----
struct TuneStep { uint16_t pitch, ms; };      // pitch 0 is a rest
typedef void (*Voice)(float pitch, uint16_t ms);
void tuneNote(float pitch, uint16_t ms);

struct {
  const TuneStep* steps = nullptr;            // nullptr: no tune is playing
  int count, next;
  uint32_t nextAt;
  Voice voice;
} tune;

void playTune(const TuneStep* steps, int count, Voice voice = tuneNote) {
  tune.steps = steps;
  tune.count = count;
  tune.voice = voice;
  tune.next = 0;
  tune.nextAt = millis();
}
template <int N> void playTune(const TuneStep (&steps)[N], Voice voice = tuneNote) { playTune(steps, N, voice); }
bool tunePlaying() { return tune.steps != nullptr; }

const TuneStep TUNE_WIN[] = {{523, 90}, {659, 90}, {784, 90}, {1046, 170}};

void silence() {
  tune.steps = nullptr;
  stopVoices();
}

// loop() calls this on every pass: the next note of a tune, and the end of a timed beep.
void updateSound(uint32_t now) {
  if (tunePlaying() && now >= tune.nextAt) {
    if (tune.next >= tune.count) tune.steps = nullptr;
    else {
      const TuneStep& step = tune.steps[tune.next++];
      if (step.pitch) tune.voice(step.pitch, step.ms > 20 ? step.ms - 10 : step.ms);
      tune.nextAt = now + step.ms;
    }
  }
  if (beepUntil && now >= beepUntil) endBeep();
}

#if HAS_SPEAKER
#include "sound_speaker.h"
#else
#include "sound_buzzer.h"
#endif
