#pragma once

// ============================================================================
// SOUND, speaker builds (v9.0.0) - a small synthesizer and a sample player
// ============================================================================
// The E2 and the bench board play through the MAX98357 amp and a speaker. A task on
// core 0 mixes four kinds of voice, 22,050 times a second, and streams them over I2S:
//   - SAMPLES: the interface sounds (hover, select, back, error, ...). They are the
//     "Zen" set of UI SFX (uisfx.com; public domain, CC0), kept in src/zen_sounds.h.
//     cue() plays one. Two can overlap, so a quick second sound never cuts the first.
//   - MALLETS: a struck-bar voice for notes with a pitch that matters (Music, Recall,
//     the games' short tunes). Three can ring at once. noteHz() strikes one.
//   - LEAD: one sustained, sliding voice for tones that follow the ball or the game
//     (Rainbow Play, countdown blips). buzz() drives it, as it always has.
//   - NOISE: short filtered bursts (Lava's sizzle). hiss() fires one.
// Game code still calls buzz(), buzzOff(), noteHz() and cue(); a G2 plays the same
// calls on its buzzer (see the G2 section below).
//
// VOICING. The games were written for a buzzer, so their blips ask for 500-1400 Hz. A
// speaker sounds better lower: a timed buzz() and the games' short tunes play one octave
// down here (SPEAKER_DROP). A sustained buzz() (Rainbow Play's slide, which on a speaker
// build runs from 165 to 1320 Hz) and noteHz() (Music and Recall give real note pitches)
// play as asked.
//
// LEVELS. AMP_LEVELS is the volume setting, as before. One voice peaks near a third of
// full scale at Loud, about the loudness the old square wave had, and the mix is
// limited softly above half of full scale, so several voices together can not clip.
I2SClass I2S;
uint32_t beepUntil = 0;
// v7.5.0: halved again - the board amp's gain is 15 dB (R20 to GND); the old bench floated it at 9 dB
// v8.0.0: "Whisper" added below Quiet, at half its level (tally #3)
const float AMP_LEVELS[VOLUME_STEPS] = {0.0f, 0.006f, 0.0125f, 0.08f, 0.25f};  // Mute/Whisper/Quiet/Normal/Loud

namespace synth {
  const int SR = 22050;
  const float LEAD_LEVEL = 0.30f, MALLET_LEVEL = 0.36f, SAMPLE_LEVEL = 0.36f, NOISE_LEVEL = 0.16f;
  const int NMAL = 3, NSMP = 2;
  // what the main loop asks for (the audio task reads these)
  volatile float master = 0.0f;                       // the volume setting: Loud = 1
  volatile float leadHz = 440.0f; volatile bool leadGate = false;
  struct MalletAsk { volatile float hz, level; volatile uint32_t hold, seq; };
  MalletAsk mal[NMAL]; uint8_t malNext = 0;
  volatile uint32_t malLetGo = 0;                     // counts up: every ringing mallet is damped
  struct SampleAsk { const uint8_t* volatile data; volatile uint32_t len, step; volatile float level; volatile uint32_t seq; };
  SampleAsk smp[NSMP]; uint8_t smpNext = 0;
  volatile float noiseLevel = 0, noiseColor = 0.3f; volatile uint32_t noiseLen = 0, noiseSeq = 0;
  volatile uint32_t kicks = 0;                        // counts every request (the simulator watches it)
  int16_t ulaw[256];
  // one cycle of a sine in 1,024 steps (+1 so the reader can interpolate): a table read is
  // many times quicker than sinf(), and the mixer needs up to a dozen of them per sample
  float sinTab[1025];
  inline float fsin(float turns) {                    // the sine of `turns` cycles (any value 0 or above)
    float t = (turns - (float)(int)turns) * 1024.0f;
    int i = (int)t;
    return sinTab[i] + (sinTab[i + 1] - sinTab[i]) * (t - (float)i);
  }

  void begin() {
    for (int i = 0; i <= 1024; i++) sinTab[i] = sinf(i * (6.2831853f / 1024.0f));
    for (int i = 0; i < 256; i++) {                   // 8-bit mu-law -> 16-bit
      float m = (i & 0x7F) / 127.0f;
      float v = (powf(256.0f, m) - 1.0f) / 255.0f;
      ulaw[i] = (int16_t)((i & 0x80) ? -v * 32767.0f : v * 32767.0f);
    }
  }
  void setMaster() { master = AMP_LEVELS[volumeStep()] * 4.0f; }

  // Fill out[0..n) with the next n samples. Returns true while anything is still sounding.
  bool render(int16_t* out, int n) {
    static float lPh = 0, lF = 440.0f, lAmp = 0, mst = 0;
    static struct { float ph, amp, brightness, hz, k; uint32_t left, seq, age; bool damp; } m[NMAL];
    static struct { const uint8_t* data; uint32_t len, pos, step, seq; float level; } s[NSMP];
    static struct { float lp, level, color; uint32_t left, len, seq; } nz;
    static uint32_t rnd = 0x2545F491UL, letGoSeen = 0;
    bool any = false;
    uint32_t lg = malLetGo;
    if (lg != letGoSeen) { letGoSeen = lg; for (int k = 0; k < NMAL; k++) m[k].damp = true; }
    for (int k = 0; k < NMAL; k++) {
      uint32_t q = mal[k].seq;
      if (q != m[k].seq) {                            // struck
        m[k].seq = q; m[k].hz = mal[k].hz; m[k].amp = mal[k].level; m[k].brightness = 1.0f; m[k].ph = 0;
        m[k].left = mal[k].hold; m[k].age = 0; m[k].damp = false;
        float tau = 0.40f * powf(440.0f / (m[k].hz < 60.0f ? 60.0f : m[k].hz), 0.35f);   // high bars ring shorter
        if (tau > 0.9f) tau = 0.9f;
        m[k].k = expf(-1.0f / (tau * SR));
      }
    }
    for (int k = 0; k < NSMP; k++) {
      uint32_t q = smp[k].seq;
      if (q != s[k].seq) { s[k].seq = q; s[k].data = smp[k].data; s[k].len = smp[k].len; s[k].step = smp[k].step; s[k].level = smp[k].level; s[k].pos = 0; }
    }
    { uint32_t q = noiseSeq; if (q != nz.seq) { nz.seq = q; nz.len = nz.left = noiseLen; nz.level = noiseLevel; nz.color = noiseColor; } }
    float tHz = leadHz, tA = leadGate ? LEAD_LEVEL : 0.0f, tM = master;
    for (int i = 0; i < n; i++) {
      mst += (tM - mst) * 0.003f;
      float mix = 0;
      // lead: a warm, round tone (a sine with some of its 2nd and a little of its 3rd harmonic)
      lF += (tHz - lF) * 0.006f;                             // ~8 ms glide between pitches
      lAmp += (tA - lAmp) * (tA > lAmp ? 0.012f : 0.003f);   // 4 ms attack, 15 ms release: no click
      if (lAmp > 0.0002f) {
        lPh += lF / SR; if (lPh >= 1.0f) lPh -= 1.0f;
        float v = fsin(lPh);
        if (lF < 5000.0f) v += 0.32f * fsin(2.0f * lPh);
        if (lF < 3300.0f) v += 0.12f * fsin(3.0f * lPh);
        mix += lAmp * v * 0.74f;
        any = true;
      }
      // mallets: a struck bar - the note, and a bright overtone that dies in 40 ms
      for (int k = 0; k < NMAL; k++) {
        if (m[k].amp < 0.0004f) continue;
        m[k].ph += m[k].hz / SR; if (m[k].ph >= 1.0f) m[k].ph -= 1.0f;
        float v = fsin(m[k].ph) + 0.16f * fsin(2.0f * m[k].ph);                   // the bar, and a little of its octave for warmth
        if (m[k].hz < 2500.0f) v += 0.45f * m[k].brightness * fsin(4.0f * m[k].ph);
        float att = m[k].age < 33 ? m[k].age / 33.0f : 1.0f;  // 1.5 ms, so the strike doesn't click
        mix += m[k].amp * att * v * 0.64f;
        m[k].age++;
        m[k].brightness *= 0.9989f;
        if (m[k].left) m[k].left--; else m[k].damp = true;
        m[k].amp *= m[k].damp ? 0.9985f : m[k].k;             // damped: gone in about 100 ms
        any = true;
      }
      // samples: mu-law, read at `step` (16.16 fixed point), with linear interpolation
      for (int k = 0; k < NSMP; k++) {
        if (!s[k].data) continue;
        uint32_t ix = s[k].pos >> 16;
        if (ix + 1 >= s[k].len) { s[k].data = nullptr; continue; }
        float f = (s[k].pos & 0xFFFF) / 65536.0f;
        float a = ulaw[s[k].data[ix]], b = ulaw[s[k].data[ix + 1]];
        mix += s[k].level * (a + (b - a) * f) / 32768.0f;
        s[k].pos += s[k].step;
        any = true;
      }
      // noise: white noise through a one-pole low-pass, fading over its length
      if (nz.left) {
        rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5;
        float w = (int32_t)rnd / 2147483648.0f;
        nz.lp += (w - nz.lp) * nz.color;
        uint32_t done = nz.len - nz.left;
        float env = (done < 44 ? done / 44.0f : 1.0f) * ((float)nz.left / (float)nz.len);
        mix += nz.level * env * nz.lp;
        nz.left--;
        any = true;
      }
      mix *= mst;
      float am = fabsf(mix);                                 // soft limit above half of full scale
      if (am > 0.5f) { am = 0.5f + (am - 0.5f) / (1.0f + (am - 0.5f) * 4.0f); mix = mix < 0 ? -am : am; }
      out[i] = (int16_t)(mix * 32767.0f);
    }
    return any;
  }
}

void audioTask(void*) {
  const int N = 128;                                         // 5.8 ms of sound per block
  static int16_t abuf[N];
  for (;;) {
    synth::render(abuf, N);
    I2S.write((uint8_t*)abuf, sizeof(abuf));                 // paced by I2S DMA
  }
}

void startSound() {
  synth::begin();
  I2S.setPins(PIN_I2S_CLOCK, PIN_I2S_FRAME, PIN_I2S_DATA, -1, -1);
  if (!I2S.begin(I2S_MODE_STD, synth::SR, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("I2S init failed - no audio");
    return;
  }
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 2, nullptr, 0);
}

// the lead voice: a pitch, for `ms` (0 = until buzzOff or the next buzz)
const float SPEAKER_DROP = 0.5f;          // timed blips and short tunes: one octave below the buzzer-era pitch
void beep(uint16_t fq, uint16_t ms = 0) {
  if (settings.volume == 0 || fq == 0) { synth::leadGate = false; return; }
  synth::setMaster();
  synth::leadHz = (ms && fq >= 400) ? fq * SPEAKER_DROP : (float)fq;
  synth::leadGate = true; synth::kicks = synth::kicks + 1;
  beepUntil = ms ? millis() + ms : 0;
}
void toneEnd() { synth::leadGate = false; beepUntil = 0; }      // a timed buzz() has run its length
// silence: the lead stops, ringing mallets are damped, noise ends. (A short interface
// sample that has started plays out: it is over in a fraction of a second.)
void buzzOff() { toneEnd(); synth::malLetGo = synth::malLetGo + 1; synth::noiseLen = 0; synth::noiseSeq = synth::noiseSeq + 1; }
// a struck note at an exact pitch, held for `ms`, at a share of the volume setting
void playNote(float hz, uint16_t ms, float gain) {
  if (settings.volume == 0 || hz < 20.0f) return;
  if (gain > 1.0f) gain = 1.0f;
  if (hz > 6000.0f) hz = 6000.0f;
  synth::setMaster();
  synth::MalletAsk& a = synth::mal[synth::malNext];
  synth::malNext = (uint8_t)((synth::malNext + 1) % synth::NMAL);
  a.hz = hz; a.level = synth::MALLET_LEVEL * gain;
  a.hold = (uint32_t)(ms ? ms : 60000) * synth::SR / 1000;
  a.seq = a.seq + 1; synth::kicks = synth::kicks + 1;
}
// a burst of noise: `color` 0.05 (a dull rumble) .. 1 (a bright hiss)
void hiss(uint16_t ms, float gain, float color) {
  if (settings.volume == 0) return;
  synth::setMaster();
  synth::noiseLevel = synth::NOISE_LEVEL * gain; synth::noiseColor = color;
  synth::noiseLen = (uint32_t)ms * synth::SR / 1000;
  synth::noiseSeq = synth::noiseSeq + 1; synth::kicks = synth::kicks + 1;
}
// one of the interface sounds, by its place in ZEN_SOUNDS. rate 1 = as recorded.
void samplePlay(uint8_t which, float rate, float gain) {
  if (settings.volume == 0 || which >= ZEN_COUNT) return;
  synth::setMaster();
  synth::SampleAsk& a = synth::smp[synth::smpNext];
  synth::smpNext = (uint8_t)((synth::smpNext + 1) % synth::NSMP);
  a.data = ZEN_SOUNDS[which].data; a.len = ZEN_SOUNDS[which].len;
  a.step = (uint32_t)(65536.0f * rate * ZEN_RATE / synth::SR);
  a.level = synth::SAMPLE_LEVEL * gain;
  a.seq = a.seq + 1; synth::kicks = synth::kicks + 1;
}
// The MAX98357's SD pin: INPUT lets the breakout's pull-up switch it on; LOW shuts it down.
// It runs from the 5 V bus, so it's only ever on while the bus is.
void ampEnable(bool on) {
  if (on) pinMode(PIN_AMP, INPUT);
  else { pinMode(PIN_AMP, OUTPUT); digitalWrite(PIN_AMP, LOW); }
}
