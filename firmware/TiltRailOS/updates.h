// Check Update: installs a new firmware from GitHub.
//
// A release on GitHub holds a firmware file for each device, and a manifest.json that describes
// them. tools/make_release.command makes it:
//   { "version": "v9.3.0", "min": "v9.0.0", "notes": "one line about the release",
//     "e2": { "file": "tiltrail-e2.bin", "size": 1400000, "sha256": "64 hex digits", "sig": "base64" },
//     "g2": { ... }, "s3": { ... } }
// "min" is the oldest firmware that can do this update. "sig" proves that the file is genuine
// (see internet.h).
//
// A new firmware runs on trial for 15 seconds. If it crashes or freezes in that time, the next
// start goes back to the old one.
#pragma once
#include "internet.h"
#include "wifi_setup.h"

#define RELEASES "https://github.com/Andy-Hale/TiltRail/releases/"

namespace updates {
  const uint32_t TRIAL_MS = 15000;
  const int MIN_BATTERY = 30;                 // in percent, without USB power

  // "v9.3.0" -> 9003000, so that versions can be compared. 0 = not a version.
  long versionNumber(const String& version) {
    int a = 0, b = 0, c = 0;
    if (sscanf(version.c_str(), "v%d.%d.%d", &a, &b, &c) < 2) return 0;
    return a * 1000000L + b * 1000L + c;
  }

  // ---- the manifest ----
  struct {
    String version, oldest;
    String file, sha256, signature;           // for this device. file "": the release has none for it
    uint32_t size;
  } manifest;

  bool readManifest(const String& json) {     // false: something is wrong with it
    manifest.version = jsonValue(json, "version");
    manifest.oldest = jsonValue(json, "min");
    String entry = jsonValue(json, FW_DEVICE);
    manifest.file = jsonValue(entry, "file");
    manifest.size = jsonValue(entry, "size").toInt();
    manifest.sha256 = jsonValue(entry, "sha256");
    manifest.signature = jsonValue(entry, "sig");
    if (!versionNumber(manifest.version)) return false;
    if (!entry.length()) return true;
    return manifest.file.length() > 0 && manifest.file.length() <= 40 && manifest.file.indexOf('/') < 0
        && manifest.size >= 100000 && manifest.size <= 3000000
        && manifest.sha256.length() == 64 && manifest.signature.length() > 0;
  }

  // ---- the screen ----
  enum Phase : uint8_t { CHECK, ASK, DONE };
  Phase phase;
  uint32_t phaseStart;

  void done(const char* title, const char* text) {
    phase = DONE;
    phaseStart = millis();
    showMessage(title, text);
  }

  void check() {
    String json;
    startLongJob();
    int code = httpsGet(RELEASES "latest/download/manifest.json", json);
    endLongJob();
    if (code == 404) return done("NO UPDATE YET", "nothing is published");
    if (code != 200) return done("CHECK FAILED", "network or repo issue");
    if (!readManifest(json)) return done("CHECK FAILED", "the release's manifest is not right");

    long offered = versionNumber(manifest.version), mine = versionNumber(FW_VERSION);
    if (offered == mine) return done("UP TO DATE", FW_VERSION " is current");
    if (offered < mine) return done("UP TO DATE", FW_VERSION " is newer");
    if (!manifest.file.length()) return done("NOT FOR THIS RIG", "the release has no file for it");
    if (versionNumber(manifest.oldest) > mine) {
      return done("UPDATE BY USB", (manifest.version + " needs a USB update first").c_str());
    }
    phase = ASK;
    restartList();
  }

  void showProgress(float share) {
    oled.clearBuffer();
    drawCentered("downloading update", 20, FONT_TEXT);
    drawProgressBar(30, share, 8);
    drawCentered("do not power off", 54);
    oled.sendBuffer();
  }

  void install() {
    int percent = battery::shownPercent();
    if (!usbConnected() && percent >= 0 && percent < MIN_BATTERY) {
      done("PLUG IN USB", "the battery is too low to update");
      return;
    }
    showMessage("UPDATING", "do not power off");
    strip.clear();
    strip.show();
    String url = String(RELEASES "download/") + manifest.version + "/" + manifest.file;
    startLongJob();
    const char* problem = installFirmware(url.c_str(), manifest.size, manifest.sha256.c_str(),
                                          manifest.signature.c_str(), showProgress);
    endLongJob();
    if (problem) {
      cue(CUE_ERROR);
      done("UPDATE FAILED", problem);
      return;
    }
    showMessage("UPDATED", "restarting");
    cue(CUE_SUCCESS);
    delay(1200);
    switchOff5V();
    ESP.restart();
  }

  void enter() {
    phase = CHECK;
    if (wifiConnected()) showMessage("CHECKING...", "GitHub: latest release");
    else done("NO WIFI", "run WiFi Setup first");
  }

  void tick(uint32_t now) {
    if (phase == CHECK) {
      if (!tunePlaying()) check();
    } else if (phase == DONE) {
      if (now - phaseStart >= 3500) goScreen(ONLINE_MENU);
    } else {
      static const char* const ITEMS[] = {"Install", "Cancel"};
      char title[40];
      snprintf(title, sizeof title, "found %s - install?", manifest.version.c_str());
      int picked = listMenu(now, title, ITEMS);
      if (picked == 0) install();
      else if (picked == 1) goScreen(ONLINE_MENU);
    }
  }

  // ---- the trial of a new firmware ----
  bool onTrial;
  uint32_t trialStart;

  void startTrial() {                         // setup() calls this
    onTrial = firmwareIsOnTrial();
    trialStart = millis();
  }
  void watchTrial(uint32_t now) {             // and loop() this
    if (!onTrial || now - trialStart < TRIAL_MS || !strip.isOk() || samplesTaken <= 1000) return;
    onTrial = false;
    confirmFirmware();
    Serial.println("update: this firmware is confirmed");
  }
}

const Screen CHECK_UPDATE = {"Update", updates::enter, updates::tick, nullptr, true};
