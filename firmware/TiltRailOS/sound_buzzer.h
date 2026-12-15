#pragma once

// ============================================================================
// SOUND, G2 build (v7.5.3) — the board's buzzer LS1 on IO7. A G2 has no speaker.
// Game code calls buzz()/buzzOff() exactly as before. Here they switch a square wave
// on IO7 (the ESP32's LEDC PWM hardware), which drives LS1 through Q1. There is no I2S
// and no audio task, and the amp stays shut down.
//
// PITCH. LS1 is a small magnetic buzzer, loud only near 2.73 kHz, and the games ask
// for 120-1920 Hz. So every pitch is squeezed toward 2.73 kHz: a game pitch of 760 Hz
// (the middle of the jingles) plays at 2.73 kHz, and each octave above or below that
// moves the buzzer a quarter of an octave (3 semitones). Higher still sounds higher,
// so jingles rise and fall as before and Rainbow Play still slides, but every sound
// lands where the buzzer is loud: the 440-1320 Hz notes come out at 2.4-3.1 kHz, and
// the whole 120-1920 Hz range at 1.7-3.4 kHz. The cost: tunes keep their rhythm and
// their up-and-down shape, not their true notes (the Music game most of all).
// BUZZ_SQUEEZE 1.0 plays the true notes, about two octaves up, but then some notes
// are far quieter than others.
//
// VOLUME is the pulse width. Loud is 50 % duty, the README's rule for the loudest
// beep; Normal, Quiet and Whisper use narrower pulses, which also draw less current.
// The lower numbers are a first estimate: set them by ear on a real board.
// v8.0.0: Whisper (2 %) added below Quiet (tally #3). A 2 % pulse at 2.73 kHz is 7 us
// wide, far longer than Q1 needs to switch.
//
// POWER. LS1 hangs from the switched 5 V bus, so it can only sound while BOOST_EN is
// HIGH: buzz() does nothing with the bus off, and power::busOff() silences it first.
// At 50 % duty it draws about 80 mA (5 V across the 31 ohm coil, half the time). The
// LED cap (RAIL_BUDGET_MA) already leaves 0.3 A of the 3 A rail free, and the amp that
// shared it is shut down here, so the cap stays as it is. IO7 must never rest HIGH:
// that is 160 mA through the coil for as long as it lasts, and the coil is rated for
// 100 mA on average. Every tone ends at duty 0, which is a steady LOW.
// ============================================================================
uint32_t beepUntil = 0;
const float BUZZ_PEAK_HZ = 2730.0f;      // where LS1 is loudest (README, "The buzzer")
const float BUZZ_MID_HZ  = 760.0f;       // the game pitch that plays at BUZZ_PEAK_HZ
const float BUZZ_SQUEEZE = 0.25f;        // buzzer octaves per game octave; 1.0 = true notes
const uint16_t BUZZ_DUTY[VOLUME_STEPS] = {0, 20, 41, 123, 512};   // of 1024: Mute / Whisper 2 % / Quiet 4 % / Normal 12 % / Loud 50 %
bool buzzReady = false;                  // the PWM channel is attached to IO7
uint32_t buzzHz = 0;                     // what LS1 is playing now (0 = silent)
uint16_t buzzDuty = 0;

// A game pitch -> the frequency LS1 plays for it
uint32_t buzzPitch(uint16_t fq) {
  float hz = BUZZ_PEAK_HZ * powf((float)fq / BUZZ_MID_HZ, BUZZ_SQUEEZE);
  if (hz < 300.0f) hz = 300.0f;          // these two limits only matter if BUZZ_SQUEEZE is raised
  if (hz > 6000.0f) hz = 6000.0f;
  return (uint32_t)(hz + 0.5f);
}

void startSound() {
  // The amp is fitted but has nothing to drive: setup() left its SD pin LOW (shut down),
  // and its three I2S inputs are held LOW here instead of floating.
  pinMode(PIN_I2S_CLOCK, OUTPUT); digitalWrite(PIN_I2S_CLOCK, LOW);
  pinMode(PIN_I2S_FRAME, OUTPUT);  digitalWrite(PIN_I2S_FRAME, LOW);
  pinMode(PIN_I2S_DATA, OUTPUT); digitalWrite(PIN_I2S_DATA, LOW);
  // setup() calls this while the 5 V bus is still off, so LS1 has no supply whatever
  // IO7 does in the instant between these two lines.
  buzzReady = ledcAttach(PIN_BUZZER, (uint32_t)BUZZ_PEAK_HZ, 10);   // 10-bit PWM on IO7
  if (buzzReady) ledcWrite(PIN_BUZZER, 0);                          // duty 0: IO7 stays LOW until a tone
  else {
    pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
    Serial.println("Buzzer PWM init failed - no sound");
  }
}

void buzzOff() {
  beepUntil = 0;
  if (buzzReady && buzzHz) ledcWrite(PIN_BUZZER, 0);   // duty 0: IO7 LOW, Q1 off, no coil current
  buzzHz = 0;
}
void beep(uint16_t fq, uint16_t ms = 0) {
  if (settings.volume == 0 || fq == 0 || !bus5V || !buzzReady) { buzzOff(); return; }
  uint32_t hz = buzzPitch(fq);
  uint16_t duty = BUZZ_DUTY[volumeStep()];
  // Retune only for a step of 0.3 % or more, about the smallest the ear can tell: each
  // retune restarts the PWM timer, and Rainbow Play calls this 50 times a second.
  uint32_t step = hz > buzzHz ? hz - buzzHz : buzzHz - hz;
  if (!buzzHz || step * 300 >= buzzHz || duty != buzzDuty) {
    ledcChangeFrequency(PIN_BUZZER, hz, 10);
    ledcWrite(PIN_BUZZER, duty);
    buzzHz = hz; buzzDuty = duty;
  }
  beepUntil = ms ? millis() + ms : 0;
}
// v8.0.0: an exact frequency, with the pulse width scaled by `gain` (Music: true notes,
// and wider pulses for the notes LS1 plays more quietly). Never wider than 50 %.
void playNote(float hz, uint16_t ms, float gain) {
  if (settings.volume == 0 || hz < 20.0f || !bus5V || !buzzReady) { buzzOff(); return; }
  if (hz < 300.0f) hz = 300.0f;
  if (hz > 6000.0f) hz = 6000.0f;
  uint32_t f = (uint32_t)(hz + 0.5f);
  float d = BUZZ_DUTY[volumeStep()] * gain;
  uint16_t duty = d > 512.0f ? 512 : d < 1.0f ? 1 : (uint16_t)d;
  ledcChangeFrequency(PIN_BUZZER, f, 10);
  ledcWrite(PIN_BUZZER, duty);
  buzzHz = f; buzzDuty = duty;
  beepUntil = ms ? millis() + ms : 0;
}
// No speaker on a G2: whatever is asked, the amp stays shut down (README: IO18 LOW
// whenever audio is silent, and whenever the 5 V bus is off).
void ampEnable(bool) { pinMode(PIN_AMP, OUTPUT); digitalWrite(PIN_AMP, LOW); }
