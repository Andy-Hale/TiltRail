#pragma once

#if DEVICE_G2
#include "sound_buzzer.h"
#else
#include "sound_speaker.h"
#endif

void applyVolume() { ampEnable(busOn && cfg.volume > 0); }

// ---- v9.0.0: CUES - the interface sounds, by what they mean ----
// A speaker build plays the cue's sample (UI SFX "Zen"). A G2 has only its buzzer, so
// there a cue is the beep the caller passes along (fq, ms): exactly the sound that
// call made before v9.0.0. The order here is the order of ZEN_SOUNDS in zen_sounds.h.
enum : uint8_t { CUE_HOVER, CUE_SELECT, CUE_BACK, CUE_PLACE, CUE_ERROR, CUE_CANCEL, CUE_SUCCESS, CUE_TICK,
                 CUE_GO, CUE_READY, CUE_STEP, CUE_POINT, CUE_BEST, CUE_OVER, CUE_WARN, CUE_WAKE,
                 CUE_SLEEP, CUE_PLUG, CUE_UNPLUG, CUE_ON, CUE_OFF, CUE_VOLUME, CUE_LEVEL, CUE_OPEN, CUE_COUNT };
#if DEVICE_G2
void toneEnd() { buzzOff(); }
namespace sfx { bool busy(); }
void cue(uint8_t, uint16_t fq = 0, uint16_t ms = 0) { if (fq) buzz(fq, ms); }
void cueRate(uint8_t, float, uint16_t fq, uint16_t ms) { if (fq && !sfx::busy()) buzz(fq, ms); }   // (a tick doesn't cut a tune short: there is one buzzer)
void sfxNote(uint16_t fq, uint16_t ms) { buzz(fq, ms); }
void sizzle() { buzz(700 + random(0, 800), 30); }
#else
static_assert(CUE_COUNT == sizeof(ZEN_SOUNDS) / sizeof(ZEN_SOUNDS[0]), "one sample per cue");
// how loud each cue plays beside the others (the hover tick is the one heard most often)
const float CUE_GAIN[CUE_COUNT] = {0.55f, 0.9f, 0.9f, 0.8f, 1.0f, 0.9f, 1.0f, 0.7f,
                                   1.0f, 0.8f, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f, 0.9f,
                                   0.8f, 0.9f, 0.9f, 0.8f, 0.8f, 1.0f, 1.0f, 0.8f};
void cue(uint8_t c, uint16_t = 0, uint16_t = 0) { if (c < CUE_COUNT) samplePlay(c, 1.0f, CUE_GAIN[c]); }
// the same cue a little higher or lower (rate 1.06 is one semitone up)
void cueRate(uint8_t c, float rate, uint16_t, uint16_t) { if (c < CUE_COUNT) samplePlay(c, rate, CUE_GAIN[c]); }
void sfxNote(uint16_t fq, uint16_t ms) { noteHz(fq * SPEAKER_DROP, (uint16_t)(ms + 120), 0.9f); }   // the games' short tunes: struck notes, an octave down
void sizzle() { hiss(60, 0.6f + random(0, 40) / 100.0f, 0.25f + random(0, 50) / 100.0f); }
#endif

// ---- tunes: sfx::play() starts one, and buzzService() plays it step by step from loop() ----
// Nothing waits for a sound: a delay() in loop() would stop the game, the lights and the
// ball's position for as long as it lasts.
namespace sfx {
  typedef void (*Voice)(uint16_t fq, uint16_t ms);    // what plays a step: sfxNote (struck notes) or buzz (plain beeps)
  const SfxStep* seq = nullptr; uint8_t len = 0, pos = 0; uint32_t nextAt = 0; Voice voice = sfxNote;
  void play(const SfxStep* s, uint8_t n, Voice v = sfxNote) { seq = s; len = n; voice = v; pos = 0; nextAt = millis(); }
  void stop() { seq = nullptr; }
  bool busy() { return seq != nullptr; }
}
const SfxStep SFX_WIN[] = {{523, 90}, {659, 90}, {784, 90}, {1046, 170}};
void buzzService(uint32_t now) {
  if (sfx::seq && now >= sfx::nextAt) {
    if (sfx::pos >= sfx::len) sfx::seq = nullptr;
    else {
      const SfxStep& s = sfx::seq[sfx::pos++];
      if (s.fq) sfx::voice(s.fq, s.ms > 20 ? s.ms - 10 : s.ms);
      sfx::nextAt = now + s.ms;
    }
  }
  if (buzzOffAt && now >= buzzOffAt) toneEnd();
}
void silence() { sfx::stop(); buzzOff(); }

// ---- jingles: picked, left, a new best, game over ----
#if DEVICE_G2
const SfxStep SFX_UP[]   = {{660, 80}, {990, 95}};
const SfxStep SFX_DOWN[] = {{660, 80}, {440, 95}};
const SfxStep SFX_HIGH[] = {{523, 100}, {659, 100}, {784, 100}, {1046, 100}, {659, 100}, {784, 100}, {1046, 100}, {1318, 100}};
const SfxStep SFX_OVER[] = {{392, 220}, {262, 350}};
void jingleUp()   { sfx::play(SFX_UP, 2); }
void jingleDown() { sfx::play(SFX_DOWN, 2); }
void jingleHigh() { sfx::play(SFX_HIGH, 8); }
void jingleOver() { sfx::play(SFX_OVER, 2); }
#else
void jingleUp()   { cue(CUE_SELECT); }
void jingleDown() { cue(CUE_BACK); }
void jingleHigh() { cue(CUE_BEST); }
void jingleOver() { cue(CUE_OVER); }
#endif
