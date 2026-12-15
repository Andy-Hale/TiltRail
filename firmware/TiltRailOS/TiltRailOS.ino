// TiltRail OS: the firmware of TiltRail, a handheld game with a steel ball on two rails.
// The rails measure where the ball is, two LED strips light up along them, and a small display
// says what to do. https://github.com/Andy-Hale/TiltRail
//
// In the Arduino IDE's Tools menu:
//   Board             ESP32S3 Dev Module (from "esp32 by Espressif Systems", 3.3)
//   USB CDC On Boot   Enabled
//   Flash Size        16MB (128Mb)
//   Partition Scheme  16M Flash (3MB APP/9.9MB FATFS)
//   PSRAM             OPI PSRAM
// In its library manager: U8g2 by oliver.
//
// This file starts everything (setup) and keeps it going (loop). The rest is in the .h files
// beside it. Each begins with a few words about itself, and README.md lists them all.

// ---- Which TiltRail is yours? ----
#define DEV_BENCH 0                           // the bare board on a workbench, with a speaker
#define DEV_G2    1                           // the G2 handheld, with a buzzer
#define DEV_E2    2                           // the E2 handheld, with a speaker
#ifndef DEVICE
#define DEVICE DEV_E2
#endif

#define OS_NAME "TiltRail OS"
#define FW_NUMBER "v9.3.0"                    // Check Update compares it with the newest release
#if DEVICE == DEV_E2
#define FW_VERSION FW_NUMBER " E2"
#define FW_DEVICE "e2"                        // and takes this device's file from it
#elif DEVICE == DEV_G2
#define FW_VERSION FW_NUMBER " G2"
#define FW_DEVICE "g2"
#else
#define FW_VERSION FW_NUMBER
#define FW_DEVICE "s3"
#endif

// The parts of the device
#include "board.h"
#include "hang_guard.h"
#include "settings.h"
#include "leds.h"
#include "display.h"
#include "sound.h"
#include "power.h"
#include "ball_sensing.h"
#include "rail_calibration.h"
#include "motion_sensor.h"

// What the screens are made of
#include "screens.h"
#include "list_menu.h"
#include "game_kit.h"
#include "confirm.h"
#include "text_entry.h"

// The screens
#include "idle_scenes.h"
#include "auto_sleep.h"
#include "charge_screen.h"
#include "games.h"
#include "tool_calibrate.h"
#include "tool_rail_check.h"
#include "tool_contact_meter.h"
#include "ship_mode.h"
#include "internet.h"
#include "wifi_setup.h"
#include "wifi_status.h"
#include "updates.h"
#include "score_sync.h"
#include "leaderboard.h"
#include "menus.h"
#include "console.h"

void setup() {
  // Everything off first. (LOW on PIN_SENSOR_OFF switches the rails on.)
  for (int pin : {PIN_5V_ON, PIN_AMP, PIN_BUZZER, PIN_SENSOR_OFF}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  for (int pin : {PIN_CHARGING, PIN_USB_POWER, PIN_MOTION}) pinMode(pin, INPUT);
  Serial.begin(115200);
  Serial.setTimeout(100);
  shipMode::stayAsleep();                     // a device in a parcel doesn't get past this line
  strip.begin();

  readLastRun();
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool wokenByMotion = cause == ESP_SLEEP_WAKEUP_EXT0, wokenByUsb = cause == ESP_SLEEP_WAKEUP_EXT1;

  analogReadResolution(12);
  for (int pin : {PIN_RAIL_TOP, PIN_WIPER, PIN_BATTERY}) analogSetPinAttenuation(pin, ADC_11db);
  startSampler();
  startHangGuard();
  randomSeed(esp_random());

  loadSettings();
  scoreSync::load();
  rails::load();
  applyBrightness();
  applyRearStrip();

  Wire.begin(PIN_SDA, PIN_SCL);
  oled.begin();
  oled.setBusClock(400000);
  if (lastRun.title[0]) {                     // the last run froze or crashed
    oled.clearBuffer();
    drawCentered(lastRun.title, 16, FONT_TITLE);
    drawCentered(lastRun.what, 38, FONT_TEXT);
    drawCentered(lastRun.where, 56, FONT_SMALL);
    oled.sendBuffer();
    delay(3000);
    loopIsAlive();
  }
  if (!strip.isOk()) Serial.println("LEDs: the driver didn't start - the strips stay dark");
  motionSensor::begin();

  showMessage(wokenByMotion ? "GOOD MORNING" : OS_NAME, FW_VERSION);
  startSound();
  switchOn5V();
  bool hello = wokenByMotion ? autoSleep::wokenByMotion() : !wokenByUsb;
  if (hello && shipMode::state == shipMode::OFF) cue(CUE_WAKE);
  joinWifi();
  delay(900);                                 // time to read the display, and for the rails to settle

  rails::identifyAtStart();
  rails::print();
  restartList();
  updates::startTrial();
  autoSleep::lastActivity = millis();
  Serial.println("Type h for a list of commands.");

  bool newWifi = wifiSetup::justSaved();
  if (shipMode::state != shipMode::OFF) {
    shipMode::resume();
  } else if (rails::state == rails::NEED_CALIBRATION) {
    openCalibrate(true, MAIN_MENU);
  } else if (newWifi) {                       // show whether it works, while the ball is still off
    goScreen(WIFI_STATUS);
    ballMayBeOffUntil = millis() + 60000;
  } else if (wokenByUsb && !present) {
    goScreen(CHARGE_SCREEN);
  }
  loopIsAlive();
}

void loop() {
  // 500 passes a second. Nothing in here may wait: the ball, the lights and the sound would stand still.
  static uint32_t nextPass = 0;
  int32_t wait = (int32_t)(nextPass - micros());
  if (wait > 0) {
    if (wait > 1100) delay(1);
    return;
  }
  nextPass = micros() + 2000;

  currentJob = JOB_SENSING;
  bool newSamples = updateBall();
  uint32_t now = millis();

  currentJob = JOB_BATTERY;
  battery::update(now);
  watchUsb();

  currentJob = JOB_CONSOLE;
  console::update(now, newSamples);

  currentJob = JOB_SLEEP;
  autoSleep::update(now);

  currentJob = JOB_SOUND;
  updateSound(now);

  currentJob = JOB_SCREEN;
  updates::watchTrial(now);
  if (!isOpen(CALIBRATE)) rails::watchForDrift(now);
  if (ledTest::running) ledTest::tick(now, newSamples);
  else runScreen(now);

  currentJob = JOB_IDLE;
  loopIsAlive();
  delayMicroseconds(500);
}
