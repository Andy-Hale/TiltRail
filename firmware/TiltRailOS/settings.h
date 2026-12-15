#pragma once

Preferences prefs;

// ---- persisted config ----
// v8.0.0: the calibration moved to the rail-module slots (see RAILS). Volume has 5 steps
// (key "vol2"; the old 4-step "vol" is not read) and brightness starts at 10.
const uint8_t VOLUME_STEPS = 5;       // Mute / Whisper / Quiet / Normal / Loud
struct Settings {
  float batteryDivider = 2.00f;           // divider ratio (220k/220k on the board); trim with console m<volts>
  float packMilliohms   = 70.0f;           // v7.5.0: cell + leads + XT30, measured 29 Oct (Power-up step 33)
  uint8_t brightness = 60;             // 10..160
  uint8_t volume = 3;              // 0..4
  char name[16] = "TILTRAIL-1";
  char wifiName[33] = "", wifiPassword[65] = "";
  uint8_t rearStripOff = 0;             // v9.0.0: 1 = the rear strip stays dark (Settings > Rear Strip)
} settings;
uint8_t volumeStep() { return settings.volume < VOLUME_STEPS ? settings.volume : VOLUME_STEPS - 1; }
// The strips get the chosen brightness, or the most the battery and the 5 V supply allow right now.
void applyBrightness() { strip.setBrightness(allowedBrightness(settings.brightness)); }

void loadSettings() {
  prefs.begin("cfg", false);
  settings.batteryDivider = prefs.getFloat("vcal", 2.00f);
  settings.packMilliohms   = prefs.getFloat("rpk", 70.0f);
  settings.brightness = prefs.getUChar("br", 60);
  settings.volume = prefs.getUChar("vol2", 3);
  if (settings.volume >= VOLUME_STEPS) settings.volume = VOLUME_STEPS - 1;
  prefs.getString("name", settings.name, sizeof(settings.name));
  if (!settings.name[0]) strcpy(settings.name, "TILTRAIL-1");
  if (!strcmp(settings.name, "LUMEN-1")) {             // v8.0.1: the old default name follows the new brand,
    strcpy(settings.name, "TILTRAIL-1");               // once; a name somebody chose is left alone
    prefs.putString("name", settings.name);
  }
  prefs.getString("ssid", settings.wifiName, sizeof(settings.wifiName));
  prefs.getString("pass", settings.wifiPassword, sizeof(settings.wifiPassword));
  settings.rearStripOff = prefs.getUChar("rear", 0) ? 1 : 0;
  prefs.end();
}
void saveSettings() {
  uint8_t keep = currentJob; currentJob = JOB_SAVING;
  prefs.begin("cfg", false);
  prefs.putFloat("vcal", settings.batteryDivider); prefs.putFloat("rpk", settings.packMilliohms);
  prefs.putUChar("br", settings.brightness); prefs.putUChar("vol2", settings.volume);
  prefs.putString("name", settings.name);
  prefs.putString("ssid", settings.wifiName); prefs.putString("pass", settings.wifiPassword);
  prefs.putUChar("rear", settings.rearStripOff);
  prefs.end();
  currentJob = keep;
}

// per-game best scores
int bestScore(const char* key, int def) { prefs.begin("scores", true); int v = prefs.getInt(key, def); prefs.end(); return v; }
void saveBestScore(const char* key, int v)  {
  uint8_t keep = currentJob; currentJob = JOB_SAVING;
  prefs.begin("scores", false); prefs.putInt(key, v); prefs.end();
  currentJob = keep;
}
void eraseBestScore(const char* key) {
  uint8_t keep = currentJob; currentJob = JOB_SAVING;
  prefs.begin("scores", false); prefs.remove(key); prefs.end();
  currentJob = keep;
}
