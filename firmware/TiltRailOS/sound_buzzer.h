// Sound on the board's buzzer (G2, which has no speaker): one tone at a time.
//
// The buzzer is loud only near 2,730 Hz, and the games ask for pitches from 120 to 1,920 Hz.
// So every pitch is squeezed toward 2,730 Hz: higher still sounds higher, but a tune keeps
// its rhythm and shape rather than its true notes. Only playNote() plays true pitches.
// The volume is the width of the pulses: half on, half off is the loudest.
#pragma once

const float BUZZER_HZ     = 2730.0f;          // where the buzzer is loudest...
const float BUZZER_PITCH  = 760.0f;           // ...and the game pitch that plays there
const float BUZZER_OCTAVE = 0.25f;            // how far an octave in a game moves the buzzer, in octaves
const uint16_t PULSE_WIDTH[VOLUME_STEPS] = {0, 20, 41, 123, 512};   // of 1024: Mute to Loud

bool buzzerReady = false;
uint32_t buzzerHz = 0;                        // what it plays now, 0 = nothing
uint16_t buzzerWidth = 0;

void startSound() {
  // The amplifier has no speaker: it stays off, and its inputs don't float.
  for (int pin : {PIN_I2S_CLOCK, PIN_I2S_FRAME, PIN_I2S_DATA}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  buzzerReady = ledcAttach(PIN_BUZZER, (uint32_t)BUZZER_HZ, 10);
  if (buzzerReady) {
    ledcWrite(PIN_BUZZER, 0);
  } else {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
    Serial.println("Buzzer PWM init failed - no sound");
  }
}
void switchAmp(bool) {
  pinMode(PIN_AMP, OUTPUT);
  digitalWrite(PIN_AMP, LOW);
}

void stopVoices() {
  if (buzzerReady && buzzerHz) ledcWrite(PIN_BUZZER, 0);   // width 0 is a steady LOW: no current in the coil
  buzzerHz = 0;
  beepUntil = 0;
}
void endBeep() { stopVoices(); }

void playBuzzer(float hz, uint16_t width, uint16_t ms) {
  if (settings.volume == 0 || !bus5V || !buzzerReady) { stopVoices(); return; }
  uint32_t newHz = (uint32_t)(constrain(hz, 300.0f, 6000.0f) + 0.5f);
  // Each change restarts the tone, so one too small to hear (0.3 %) is left out.
  uint32_t change = newHz > buzzerHz ? newHz - buzzerHz : buzzerHz - newHz;
  if (!buzzerHz || change * 300 >= buzzerHz || width != buzzerWidth) {
    ledcChangeFrequency(PIN_BUZZER, newHz, 10);
    ledcWrite(PIN_BUZZER, width);
    buzzerHz = newHz;
    buzzerWidth = width;
  }
  beepUntil = ms ? millis() + ms : 0;
}

void beep(float pitch, uint16_t ms) {
  playBuzzer(BUZZER_HZ * powf(pitch / BUZZER_PITCH, BUZZER_OCTAVE), PULSE_WIDTH[settings.volume], ms);
}
void tuneNote(float pitch, uint16_t ms) { beep(pitch, ms); }

void playNote(float hz, uint16_t ms, float loudness) {
  if (hz < 20.0f) return;
  playBuzzer(hz, (uint16_t)constrain(PULSE_WIDTH[settings.volume] * loudness, 1.0f, 512.0f), ms);
}

// The notes further from 2,730 Hz get wider pulses, because the buzzer plays them quieter.
void playMelodyNote(float semitone, float middle, uint16_t ms, float loudness) {
  float off = semitone - middle;
  playNote(BUZZER_HZ * powf(2.0f, off / 12.0f), ms, loudness * (1.0f + 0.30f * fabsf(off)));
}

void sizzle() { beep(700 + random(0, 800), 30); }

// Each interface sound is one beep or a short tune. {0, 0}: a G2 leaves this one out.
const TuneStep CUE_BEEP[] = {
  {709, 18},    // CUE_HOVER
  {0, 0},       // CUE_SELECT: a tune, see cue()
  {0, 0},       // CUE_BACK: a tune
  {880, 60},    // CUE_PLACE
  {200, 200},   // CUE_ERROR
  {300, 150},   // CUE_CANCEL
  {990, 150},   // CUE_SUCCESS
  {523, 120},   // CUE_TICK
  {1046, 300},  // CUE_GO
  {880, 80},    // CUE_READY
  {880, 90},    // CUE_STEP
  {990, 150},   // CUE_POINT
  {0, 0},       // CUE_BEST: a tune
  {0, 0},       // CUE_OVER: a tune
  {300, 150},   // CUE_WARN
  {0, 0},       // CUE_WAKE
  {0, 0},       // CUE_SLEEP
  {0, 0},       // CUE_PLUG
  {0, 0},       // CUE_UNPLUG
  {0, 0},       // CUE_ON
  {0, 0},       // CUE_OFF
  {880, 160},   // CUE_VOLUME
  {0, 0},       // CUE_LEVEL
  {0, 0}        // CUE_OPEN
};
static_assert(sizeof CUE_BEEP / sizeof CUE_BEEP[0] == CUE_COUNT, "one line for each cue");

const TuneStep TUNE_SELECT[] = {{660, 80}, {990, 95}};
const TuneStep TUNE_BACK[]   = {{660, 80}, {440, 95}};
const TuneStep TUNE_BEST[]   = {{523, 100}, {659, 100}, {784, 100}, {1046, 100},
                                {659, 100}, {784, 100}, {1046, 100}, {1318, 100}};
const TuneStep TUNE_OVER[]   = {{392, 220}, {262, 350}};

void cue(Cue which, float rate) {
  switch (which) {
    case CUE_SELECT: playTune(TUNE_SELECT); return;
    case CUE_BACK:   playTune(TUNE_BACK); return;
    case CUE_BEST:   playTune(TUNE_BEST); return;
    case CUE_OVER:   playTune(TUNE_OVER); return;
    case CUE_HOVER:
      if (tunePlaying()) return;              // the tick doesn't cut a tune short
      break;
    default: break;
  }
  // (rate counts twice: the buzzer's squeezed pitches need bigger steps to be told apart)
  if (CUE_BEEP[which].ms) beep(CUE_BEEP[which].pitch * rate * rate, CUE_BEEP[which].ms);
}
