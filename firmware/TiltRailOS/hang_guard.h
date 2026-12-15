#pragma once

// ---- v7.5.2 hang guard: where the main loop is right now ----
// Kept in RTC memory, which a restart or a crash leaves alone (a power cycle doesn't),
// so the next boot can say where the loop was when it stopped.
enum : uint8_t { CR_BOOT, CR_IDLE, CR_SENSE, CR_BATT, CR_CONSOLE, CR_SLEEP, CR_SOUND,
                 CR_APP, CR_LEDS, CR_OLED, CR_SAVE, CR_COUNT };
const char* const CR_NAME[CR_COUNT] = {"startup", "loop idle", "rail sensing", "battery",
  "console", "sleep", "sound", "app logic", "LED strips", "OLED", "flash save"};
const uint32_t HANG_MAGIC = 0x4C554D32;           // "LUM2"
RTC_NOINIT_ATTR volatile uint8_t crumb;           // what the loop is doing (CR_...)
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
