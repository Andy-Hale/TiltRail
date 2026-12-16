// Hang guard: if the program ever stops, restart it and say where it stopped.
//
// A small task on the ESP32's other core checks four times a second that the main loop and
// the ball sampler still run. If one has stopped, the guard notes that in memory that survives
// a restart, and restarts the device. The next start shows "RECOVERED" and what the loop was
// doing, so a freeze costs a few seconds and leaves a clue.
#pragma once
#include "board.h"

// What the main loop is doing. loop() and the slower functions keep `currentJob` up to date.
enum Job : uint8_t {
  JOB_STARTUP, JOB_IDLE, JOB_SENSING, JOB_BATTERY, JOB_CONSOLE, JOB_SLEEP, JOB_SOUND,
  JOB_SCREEN, JOB_LEDS, JOB_DISPLAY, JOB_SAVING, JOB_COUNT
};
const char* const JOB_NAMES[JOB_COUNT] = {
  "startup", "loop idle", "rail sensing", "battery", "console", "sleep", "sound",
  "app logic", "LED strips", "OLED", "flash save"
};

// RTC_NOINIT memory keeps its contents through a restart and a crash, but not without power:
// then it holds noise, so each note comes with a flag that has to read VALID.
const uint32_t VALID = 0x4C554D32;                // any unlikely number
RTC_NOINIT_ATTR volatile Job currentJob;
RTC_NOINIT_ATTR char currentScreen[16];
RTC_NOINIT_ATTR uint32_t jobNoted;                // VALID: the two above are from a real run
RTC_NOINIT_ATTR uint32_t freezeNoted;             // VALID: the guard restarted the device
RTC_NOINIT_ATTR uint32_t freezeSeconds;           // how long the device had been on
RTC_NOINIT_ATTR bool samplerFroze;                // the sampler stopped, not the main loop

// Notes a job until the end of the { block } this stands in.
struct JobNote {
  Job before = currentJob;
  JobNote(Job job) { currentJob = job; }
  ~JobNote() { currentJob = before; }
};

// ---- the watch itself ----
const int32_t LOOP_LIMIT_MS = 8000, SAMPLER_LIMIT_MS = 3000;
const int32_t PAUSED_LIMIT_MS = 2 * 60 * 1000;    // for the loop while the guard is paused: a server can be slow
volatile uint32_t loopBeatMs = 0;                 // when the main loop last came round
volatile uint32_t samplerBeatMs = 0;              // when the ball sampler last took a sample
volatile bool guardPaused = false;

void loopIsAlive() { loopBeatMs = millis(); }

void pauseGuard() { guardPaused = true; }
void resumeGuard() {
  loopBeatMs = millis();
  samplerBeatMs = millis();
  guardPaused = false;
}

// Around anything that keeps the main loop waiting on purpose, like a download. A sound can't
// be ended while the loop waits, so it is ended here.
void silence();                                   // in sound.h
void startLongJob() { silence(); pauseGuard(); }
void endLongJob() { resumeGuard(); }

void guardTask(void*) {
  for (;;) {
    delay(250);
    bool paused = guardPaused;                    // read before the beats: resumeGuard() writes them first
    uint32_t loopBeat = loopBeatMs, samplerBeat = samplerBeatMs;
    uint32_t now = millis();
    // (signed, because the other core can write a beat a moment newer than `now`)
    bool loopStopped = (int32_t)(now - loopBeat) > (paused ? PAUSED_LIMIT_MS : LOOP_LIMIT_MS);
    bool samplerStopped = (int32_t)(now - samplerBeat) > SAMPLER_LIMIT_MS && !paused;
    if (!loopStopped && !samplerStopped) continue;

    samplerFroze = !loopStopped;
    freezeSeconds = now / 1000;
    freezeNoted = VALID;
    Serial.printf("\n!! %s stopped (in: %s, screen: %s) - restarting\n",
                  samplerFroze ? "The rail sampler" : "The main loop", JOB_NAMES[currentJob], currentScreen);
    Serial.flush();
    delay(50);
    esp_restart();
  }
}

void startHangGuard() {
  loopBeatMs = millis();
  samplerBeatMs = millis();
  xTaskCreatePinnedToCore(guardTask, "guard", 4096, nullptr, 5, nullptr, 0);
}

// ---- how did the last run end? ----
struct LastRun {
  char title[12] = "";                            // "" = it ended as it should
  char what[28] = "", where[28] = "";             // two lines for the display
  char note[28] = "";                             // the same in a few words, for the About screen
} lastRun;

const char* resetReason(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON:    return "power-on";
    case ESP_RST_EXT:        return "reset pin";
    case ESP_RST_SW:         return "software restart";
    case ESP_RST_PANIC:      return "crash (panic)";
    case ESP_RST_INT_WDT:    return "interrupt watchdog";
    case ESP_RST_TASK_WDT:   return "task watchdog";
    case ESP_RST_WDT:        return "other watchdog";
    case ESP_RST_DEEPSLEEP:  return "wake from deep sleep";
    case ESP_RST_BROWNOUT:   return "brownout (supply dipped)";
    case ESP_RST_USB:        return "USB (upload)";
    case ESP_RST_PWR_GLITCH: return "power glitch";
    case ESP_RST_CPU_LOCKUP: return "crash (CPU lock-up)";
    default:                 return "other";
  }
}

// Fills in `lastRun` and prints it. setup() calls this before it starts this run's notes.
void readLastRun() {
  esp_reset_reason_t reason = esp_reset_reason();
  Serial.printf("\n%s %s - reset reason: %s\n", OS_NAME, FW_VERSION, resetReason(reason));

  bool froze = reason == ESP_RST_SW && freezeNoted == VALID;
  bool supply = reason == ESP_RST_BROWNOUT || reason == ESP_RST_PWR_GLITCH;
  bool crash = reason == ESP_RST_PANIC || reason == ESP_RST_CPU_LOCKUP;
  bool watchdog = reason == ESP_RST_INT_WDT || reason == ESP_RST_TASK_WDT || reason == ESP_RST_WDT;
  bool noted = jobNoted == VALID && currentJob < JOB_COUNT;
  const char* job = noted ? JOB_NAMES[currentJob] : "?";
  if (!noted) strcpy(currentScreen, "?");
  currentScreen[sizeof currentScreen - 1] = 0;

  if (froze) {
    strcpy(lastRun.title, "RECOVERED");
    if (samplerFroze) {
      strcpy(lastRun.what, "rail sampler stopped");
      strcpy(lastRun.note, "sampler stopped");
    } else {
      snprintf(lastRun.what, sizeof lastRun.what, "froze in: %s", job);
      snprintf(lastRun.note, sizeof lastRun.note, "froze in %s", job);
    }
    snprintf(lastRun.where, sizeof lastRun.where, "%s @ %lus", currentScreen, (unsigned long)freezeSeconds);
    Serial.printf("!! The last run froze (%s) in %s on the %s screen, %lu s after boot.\n"
                  "!! The hang guard restarted it. Please report this line.\n",
                  samplerFroze ? "rail sampler" : "main loop", job, currentScreen, (unsigned long)freezeSeconds);
  } else if (supply || crash || watchdog) {
    strcpy(lastRun.title, "RESTARTED");
    strcpy(lastRun.what, supply ? "the supply dipped" : crash ? "after a crash" : "by a watchdog");
    if (supply) strcpy(lastRun.note, "supply dipped");
    else {
      snprintf(lastRun.where, sizeof lastRun.where, "in: %s", job);
      snprintf(lastRun.note, sizeof lastRun.note, "%s in %s", crash ? "crashed" : "watchdog", job);
    }
    Serial.printf("!! The last run ended: %s while in: %s (screen: %s). Please report this line.\n",
                  resetReason(reason), job, currentScreen);
  }
  freezeNoted = 0;
  currentJob = JOB_STARTUP;
  strcpy(currentScreen, "start");
  jobNoted = VALID;
}
