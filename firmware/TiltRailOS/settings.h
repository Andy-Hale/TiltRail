// What stays after power off: the settings and the best scores, in the ESP32's flash memory.
// Change a key's name here and the saved value under the old name is no longer found.
#pragma once
#include <Preferences.h>
#include "hang_guard.h"

Preferences prefs;

const int VOLUME_STEPS = 5;                  // Mute, Whisper, Quiet, Normal, Loud

struct Settings {
  uint8_t brightness = 60;                   // 10 to 160. allowedBrightness() can lower it
  uint8_t volume = 3;                        // 0 = Mute to 4 = Loud
  bool rearStripOff = false;
  char name[16] = "TILTRAIL-1";
  char wifiName[33] = "";
  char wifiPassword[65] = "";
  // Two values for the battery level, measured on the first boards. Trim them with the
  // serial console's m and k commands.
  float batteryDivider = 2.00f;              // battery voltage / voltage at the pin
  float packMilliohms = 70.0f;               // the battery with its wires and plug
} settings;

void loadSettings() {
  prefs.begin("cfg", false);
  settings.batteryDivider = prefs.getFloat("vcal", 2.00f);
  settings.packMilliohms = prefs.getFloat("rpk", 70.0f);
  settings.brightness = prefs.getUChar("br", 60);
  settings.volume = prefs.getUChar("vol2", 3);
  if (settings.volume >= VOLUME_STEPS) settings.volume = VOLUME_STEPS - 1;
  settings.rearStripOff = prefs.getUChar("rear", 0);
  prefs.getString("name", settings.name, sizeof settings.name);
  if (!settings.name[0]) strcpy(settings.name, "TILTRAIL-1");
  prefs.getString("ssid", settings.wifiName, sizeof settings.wifiName);
  prefs.getString("pass", settings.wifiPassword, sizeof settings.wifiPassword);
  prefs.end();
}

void saveSettings() {
  JobNote note(JOB_SAVING);
  prefs.begin("cfg", false);
  prefs.putFloat("vcal", settings.batteryDivider);
  prefs.putFloat("rpk", settings.packMilliohms);
  prefs.putUChar("br", settings.brightness);
  prefs.putUChar("vol2", settings.volume);
  prefs.putUChar("rear", settings.rearStripOff);
  prefs.putString("name", settings.name);
  prefs.putString("ssid", settings.wifiName);
  prefs.putString("pass", settings.wifiPassword);
  prefs.end();
}

// Like new. The battery's two values stay: they belong to the device, not to its owner.
void resetSettings() {
  Settings fresh;
  fresh.batteryDivider = settings.batteryDivider;
  fresh.packMilliohms = settings.packMilliohms;
  settings = fresh;
  saveSettings();
}

// ---- best scores, one number under each key ----
int bestScore(const char* key, int ifNone) {
  prefs.begin("scores", true);
  int score = prefs.getInt(key, ifNone);
  prefs.end();
  return score;
}

void saveBestScore(const char* key, int score) {
  JobNote note(JOB_SAVING);
  prefs.begin("scores", false);
  prefs.putInt(key, score);
  prefs.end();
}

void eraseBestScore(const char* key) {
  JobNote note(JOB_SAVING);
  prefs.begin("scores", false);
  prefs.remove(key);
  prefs.end();
}
