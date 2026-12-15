#pragma once

// ---- v7.5.2 hang guard: where the main loop is right now ----
// Kept in RTC memory, which a restart or a crash leaves alone (a power cycle doesn't),
// so the next boot can say where the loop was when it stopped.
enum : uint8_t { JOB_STARTUP, JOB_IDLE, JOB_SENSING, JOB_BATTERY, JOB_CONSOLE, JOB_SLEEP, JOB_SOUND,
                 JOB_SCREEN, JOB_LEDS, JOB_DISPLAY, JOB_SAVING, JOB_COUNT };
const char* const JOB_NAMES[JOB_COUNT] = {"startup", "loop idle", "rail sensing", "battery",
  "console", "sleep", "sound", "app logic", "LED strips", "OLED", "flash save"};
const uint32_t HANG_MAGIC = 0x4C554D32;           // "LUM2"
RTC_NOINIT_ATTR volatile uint8_t currentJob;           // what the loop is doing (CR_...)
RTC_NOINIT_ATTR volatile uint8_t crumbScr;        // on which screen
RTC_NOINIT_ATTR uint32_t crumbMagic;              // crumb is valid (set once per boot)
RTC_NOINIT_ATTR uint32_t hangMagic, hangInfo, hangUptimeS;   // written by the guard
volatile uint32_t loopBeatMs = 0;                 // millis() at the end of the last loop pass
volatile bool guardPaused = false;                // long jobs that block on purpose set this
void silence();
void guardPause(bool p) {
  if (p) silence();                               // the loop can't end a tone while the job runs
  loopBeatMs = millis(); guardPaused = p;
}
