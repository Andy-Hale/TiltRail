#pragma once

Preferences prefs;

// ---- persisted config ----
// v8.0.0: the calibration moved to the rail-module slots (see RAILS). Volume has 5 steps
// (key "vol2"; the old 4-step "vol" is not read) and brightness starts at 10.
const uint8_t VOL_STEPS = 5;       // Mute / Whisper / Quiet / Normal / Loud
struct Cfg {
  float vbatCal = 2.00f;           // divider ratio (220k/220k on the board); trim with console m<volts>
  float rPack   = 70.0f;           // v7.5.0: cell + leads + XT30, measured 29 Oct (Power-up step 33)
  uint8_t bright = 60;             // 10..160
  uint8_t volume = 3;              // 0..4
  char name[16] = "TILTRAIL-1";
  char ssid[33] = "", pass[65] = "";
  uint8_t rearOff = 0;             // v9.0.0: 1 = the rear strip stays dark (Settings > Rear Strip)
} cfg;
uint8_t volIdx() { return cfg.volume < VOL_STEPS ? cfg.volume : VOL_STEPS - 1; }
// The strips get the chosen brightness, or the most the battery and the 5 V supply allow right now.
void applyBrightness() { strip.setBrightness(clampBright(cfg.bright)); }

void cfgLoad() {
  prefs.begin("cfg", false);
  cfg.vbatCal = prefs.getFloat("vcal", 2.00f);
  cfg.rPack   = prefs.getFloat("rpk", 70.0f);
  cfg.bright = prefs.getUChar("br", 60);
  cfg.volume = prefs.getUChar("vol2", 3);
  if (cfg.volume >= VOL_STEPS) cfg.volume = VOL_STEPS - 1;
  prefs.getString("name", cfg.name, sizeof(cfg.name));
  if (!cfg.name[0]) strcpy(cfg.name, "TILTRAIL-1");
  if (!strcmp(cfg.name, "LUMEN-1")) {             // v8.0.1: the old default name follows the new brand,
    strcpy(cfg.name, "TILTRAIL-1");               // once; a name somebody chose is left alone
    prefs.putString("name", cfg.name);
  }
  prefs.getString("ssid", cfg.ssid, sizeof(cfg.ssid));
  prefs.getString("pass", cfg.pass, sizeof(cfg.pass));
  cfg.rearOff = prefs.getUChar("rear", 0) ? 1 : 0;
  prefs.end();
}
void cfgSave() {
  uint8_t keep = crumb; crumb = CR_SAVE;
  prefs.begin("cfg", false);
  prefs.putFloat("vcal", cfg.vbatCal); prefs.putFloat("rpk", cfg.rPack);
  prefs.putUChar("br", cfg.bright); prefs.putUChar("vol2", cfg.volume);
  prefs.putString("name", cfg.name);
  prefs.putString("ssid", cfg.ssid); prefs.putString("pass", cfg.pass);
  prefs.putUChar("rear", cfg.rearOff);
  prefs.end();
  crumb = keep;
}

// per-game best scores
int scoreGet(const char* key, int def) { prefs.begin("scores", true); int v = prefs.getInt(key, def); prefs.end(); return v; }
void scorePut(const char* key, int v)  {
  uint8_t keep = crumb; crumb = CR_SAVE;
  prefs.begin("scores", false); prefs.putInt(key, v); prefs.end();
  crumb = keep;
}
void scoreDel(const char* key) {
  uint8_t keep = crumb; crumb = CR_SAVE;
  prefs.begin("scores", false); prefs.remove(key); prefs.end();
  crumb = keep;
}
