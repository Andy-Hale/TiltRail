// Sound on a speaker (E2, bench board): a small mixer.
//
// A task on the ESP32's other core calls mixer::render() for 22,050 samples a second and
// sends them to the amplifier. It mixes four kinds of voices:
//   lead      one gliding tone: beep()
//   mallets   three struck bars that ring and fade: playNote() and tunes
//   samples   two recorded sounds at a time: cue()
//   noise     one burst of noise: sizzle()
//
// The main loop never touches a voice that is playing. It fills in what it asks for, the
// `ask...` fields, and counts `asked` up. The audio task sees the new count and starts it.
#pragma once
#include <ESP_I2S.h>
#include "src/zen_sounds.h"

namespace mixer {
  const int SAMPLE_RATE = 22050;
  const float VOLUME_LEVEL[VOLUME_STEPS] = {0.0f, 0.024f, 0.05f, 0.32f, 1.0f};   // Mute to Loud
  const float LEAD_LEVEL = 0.30f, MALLET_LEVEL = 0.36f, SAMPLE_LEVEL = 0.36f, NOISE_LEVEL = 0.16f;

  float sineTable[1025];                      // one wave: reading it is many times quicker than sinf()
  inline float sine(float turns) {
    float t = (turns - (float)(int)turns) * 1024.0f;
    int i = (int)t;
    return sineTable[i] + (sineTable[i + 1] - sineTable[i]) * (t - (float)i);
  }

  struct Lead {
    volatile float askHz = 440.0f;
    volatile bool askOn = false;
    float hz = 440.0f, level = 0, phase = 0;

    bool playing() const { return level > 0.0002f; }
    float next() {
      float target = askOn ? LEAD_LEVEL : 0.0f;
      hz += (askHz - hz) * 0.006f;                                     // glides for about 8 ms
      level += (target - level) * (target > level ? 0.012f : 0.003f);  // soft edges, so it doesn't click
      if (!playing()) return 0;
      phase += hz / SAMPLE_RATE;
      if (phase >= 1.0f) phase -= 1.0f;
      float v = sine(phase);                                           // two overtones make it warmer
      if (hz < 5000.0f) v += 0.32f * sine(2.0f * phase);
      if (hz < 3300.0f) v += 0.12f * sine(3.0f * phase);
      return level * v * 0.74f;
    }
  } lead;

  struct Mallet {
    volatile float askHz, askLevel;
    volatile uint32_t askSamples, asked = 0;
    uint32_t started = 0, left = 0, age = 0;
    float hz, level = 0, phase, bright, fade;
    bool damped = false;

    void check() {
      if (asked == started) return;
      started = asked;
      hz = askHz;
      level = askLevel;
      left = askSamples;
      bright = 1.0f;
      phase = 0;
      age = 0;
      damped = false;
      float seconds = 0.40f * powf(440.0f / max(hz, 60.0f), 0.35f);    // high bars ring shorter
      fade = expf(-1.0f / (min(seconds, 0.9f) * SAMPLE_RATE));
    }
    bool playing() const { return level >= 0.0004f; }
    float next() {
      if (!playing()) return 0;
      phase += hz / SAMPLE_RATE;
      if (phase >= 1.0f) phase -= 1.0f;
      float v = sine(phase) + 0.16f * sine(2.0f * phase);
      if (hz < 2500.0f) v += 0.45f * bright * sine(4.0f * phase);      // the bright "tock" of the strike
      float attack = age < 33 ? age / 33.0f : 1.0f;                    // 1.5 ms, so it doesn't click
      float out = level * attack * v * 0.64f;
      age++;
      bright *= 0.9989f;
      if (left) left--;
      else damped = true;
      level *= damped ? 0.9985f : fade;                                // damped: gone in 0.1 s
      return out;
    }
  } mallets[3];

  int16_t unpacked[256];                      // the samples are stored in 8 bits ("mu-law"); this is the key
  struct Sample {
    const uint8_t* volatile askData;
    volatile uint32_t askLength, askStep, asked = 0;
    volatile float askLevel;
    const uint8_t* data = nullptr;            // nullptr: not playing
    uint32_t started = 0, length, step, place;                         // step and place: in 1/65536 of a sample
    float level;

    void check() {
      if (asked == started) return;
      started = asked;
      data = askData;
      length = askLength;
      step = askStep;
      level = askLevel;
      place = 0;
    }
    bool playing() const { return data != nullptr; }
    float next() {
      if (!data) return 0;
      uint32_t i = place >> 16;
      if (i + 1 >= length) { data = nullptr; return 0; }
      float share = (place & 0xFFFF) / 65536.0f;
      float a = unpacked[data[i]], b = unpacked[data[i + 1]];
      place += step;
      return level * (a + (b - a) * share) / 32768.0f;
    }
  } samples[2];

  struct Noise {
    volatile float askLevel = 0, askColor = 0;
    volatile uint32_t askSamples = 0, asked = 0;
    uint32_t started = 0, length = 0, left = 0, seed = 0x2545F491UL;
    float level, color, smooth = 0;

    void check() {
      if (asked == started) return;
      started = asked;
      length = left = askSamples;
      level = askLevel;
      color = askColor;
    }
    bool playing() const { return left > 0; }
    float next() {
      if (!left) return 0;
      seed ^= seed << 13;                                              // a quick random number
      seed ^= seed >> 17;
      seed ^= seed << 5;
      smooth += ((int32_t)seed / 2147483648.0f - smooth) * color;      // low color: a rumble, 1: a hiss
      uint32_t age = length - left;
      float envelope = (age < 44 ? age / 44.0f : 1.0f) * ((float)left / (float)length);
      left--;
      return level * envelope * smooth;
    }
  } noise;

  volatile float askVolume = 0;
  volatile uint32_t askDamp = 0;              // counts up: every ringing mallet is damped
  volatile uint32_t requests = 0;             // counts up with every sound

  void begin() {
    for (int i = 0; i <= 1024; i++) sineTable[i] = sinf(i * (6.2831853f / 1024.0f));
    for (int i = 0; i < 256; i++) {
      float v = (powf(256.0f, (i & 0x7F) / 127.0f) - 1.0f) / 255.0f;
      unpacked[i] = (int16_t)((i & 0x80) ? -v * 32767.0f : v * 32767.0f);
    }
  }

  void render(int16_t* out, int count) {
    static float volume = 0;
    static uint32_t dampSeen = 0;
    if (askDamp != dampSeen) {
      dampSeen = askDamp;
      for (Mallet& m : mallets) m.damped = true;
    }
    for (Mallet& m : mallets) m.check();
    for (Sample& s : samples) s.check();
    noise.check();

    for (int i = 0; i < count; i++) {
      float mix = lead.next();
      for (Mallet& m : mallets) mix += m.next();
      for (Sample& s : samples) mix += s.next();
      mix += noise.next();

      volume += (askVolume - volume) * 0.003f;
      mix *= volume;
      float loud = fabsf(mix);                // above half of full scale it is squeezed, so it can't distort
      if (loud > 0.5f) {
        loud = 0.5f + (loud - 0.5f) / (1.0f + (loud - 0.5f) * 4.0f);
        mix = mix < 0 ? -loud : loud;
      }
      out[i] = (int16_t)(mix * 32767.0f);
    }
  }

  bool playing() {                            // (for the simulator, which skips silence)
    for (Mallet& m : mallets) if (m.playing()) return true;
    for (Sample& s : samples) if (s.playing()) return true;
    return lead.playing() || noise.playing();
  }
}

I2SClass speaker;

void audioTask(void*) {
  static int16_t block[128];                  // 5.8 ms of sound
  for (;;) {
    mixer::render(block, 128);
    speaker.write((uint8_t*)block, sizeof block);   // waits until the amplifier has room for it
  }
}

void startSound() {
  mixer::begin();
  speaker.setPins(PIN_I2S_CLOCK, PIN_I2S_FRAME, PIN_I2S_DATA, -1, -1);
  if (!speaker.begin(I2S_MODE_STD, mixer::SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("I2S init failed - no audio");
    return;
  }
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 2, nullptr, 0);
}

void switchAmp(bool on) {
  if (on) {
    pinMode(PIN_AMP, INPUT);                  // a resistor on the amplifier's board pulls it up
  } else {
    pinMode(PIN_AMP, OUTPUT);
    digitalWrite(PIN_AMP, LOW);
  }
}

// Every sound starts with this. False: the volume is at Mute.
bool soundOn() {
  if (settings.volume == 0) return false;
  mixer::askVolume = mixer::VOLUME_LEVEL[settings.volume];
  mixer::requests = mixer::requests + 1;
  return true;
}

// The games' pitches were chosen for the G2's buzzer. A speaker sounds better an octave lower, so a
// beep from 400 Hz up is halved. A lower one, and a tone without an end, keep their pitch.
const float SPEAKER_PITCH = 0.5f;

void beep(float pitch, uint16_t ms) {
  if (!soundOn()) return;
  mixer::lead.askHz = (ms && pitch >= 400) ? pitch * SPEAKER_PITCH : pitch;
  mixer::lead.askOn = true;
  beepUntil = ms ? millis() + ms : 0;
}
void endBeep() {
  mixer::lead.askOn = false;
  beepUntil = 0;
}

void playNote(float hz, uint16_t ms, float loudness) {
  if (hz < 20.0f || !soundOn()) return;
  static int turn = 0;
  mixer::Mallet& m = mixer::mallets[turn];
  turn = (turn + 1) % 3;
  m.askHz = min(hz, 6000.0f);
  m.askLevel = mixer::MALLET_LEVEL * min(loudness, 1.0f);
  m.askSamples = (uint32_t)(ms ? ms : 60000) * mixer::SAMPLE_RATE / 1000;
  m.asked = m.asked + 1;
}
void tuneNote(float pitch, uint16_t ms) { playNote(pitch * SPEAKER_PITCH, ms + 120, 0.9f); }

void playMelodyNote(float semitone, float, uint16_t ms, float loudness) {
  playNote(261.63f * powf(2.0f, semitone / 12.0f), ms, loudness);
}

// How loud each interface sound plays beside the others. The hover tick is heard most often.
const float CUE_LOUDNESS[] = {
  0.55f, 0.9f, 0.9f, 0.8f, 1.0f, 0.9f, 1.0f, 0.7f,
  1.0f,  0.8f, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f, 0.9f,
  0.8f,  0.9f, 0.9f, 0.8f, 0.8f, 1.0f, 1.0f, 0.8f
};
static_assert(sizeof CUE_LOUDNESS / sizeof CUE_LOUDNESS[0] == CUE_COUNT, "one loudness for each cue");
static_assert(sizeof ZEN_SOUNDS / sizeof ZEN_SOUNDS[0] == CUE_COUNT, "one recorded sound for each cue");

void cue(Cue which, float rate) {
  if (!soundOn()) return;
  static int turn = 0;
  mixer::Sample& s = mixer::samples[turn];
  turn = (turn + 1) % 2;
  s.askData = ZEN_SOUNDS[which].data;
  s.askLength = ZEN_SOUNDS[which].len;
  s.askStep = (uint32_t)(65536.0f * rate * ZEN_RATE / mixer::SAMPLE_RATE);
  s.askLevel = mixer::SAMPLE_LEVEL * CUE_LOUDNESS[which];
  s.asked = s.asked + 1;
}

void sizzle() {
  if (!soundOn()) return;
  mixer::Noise& n = mixer::noise;
  n.askLevel = mixer::NOISE_LEVEL * (0.6f + random(0, 40) / 100.0f);
  n.askColor = 0.25f + random(0, 50) / 100.0f;
  n.askSamples = 60 * mixer::SAMPLE_RATE / 1000;
  n.asked = n.asked + 1;
}

// A recorded sound that has started plays to its end: that is only a moment.
void stopVoices() {
  endBeep();
  mixer::askDamp = mixer::askDamp + 1;
  mixer::noise.askSamples = 0;
  mixer::noise.asked = mixer::noise.asked + 1;
}
