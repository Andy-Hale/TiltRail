// WiFi Setup. The device opens a WiFi network of its own, TILTRAIL-SETUP. A phone joins it, opens
// 192.168.4.1, and sends the name and the password of the home network. Then the device restarts
// and shows WiFi Status, which says whether that worked.
#pragma once
#include <WebServer.h>
#include <WiFi.h>
#include "screens.h"

bool wifiConnected() { return WiFi.status() == WL_CONNECTED; }

// Joins the saved network, if there is one. This takes a few seconds, but nothing waits for it.
void joinWifi() {
  if (!settings.wifiName[0]) return;
  char host[sizeof settings.name];            // a network allows letters, digits and hyphens: "MY RAIL" is MY-RAIL
  strcpy(host, settings.name);
  for (char* c = host; *c; c++) if (!isalnum((unsigned char)*c)) *c = '-';
  WiFi.setHostname(host);                     // (before mode(), or the router doesn't get to know it)
  WiFi.mode(WIFI_STA);
  WiFi.begin(settings.wifiName, settings.wifiPassword);
}

namespace wifiSetup {
  // ---- the page for the phone ----
  // The "viewport" line makes a phone show the page in its full size.
  const char PAGE_TOP[] = R"(<!DOCTYPE html><html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'>
<title>TiltRail WiFi Setup</title>
<style>
body { font: 38px/1.25 -apple-system, Roboto, Arial, sans-serif; margin: 18px; background: #fff; color: #111 }
h1 { font-size: 1.15em; margin: 0 0 .6em }
label { display: block; margin: .7em 0 .15em }
input { font: inherit; width: 100%; box-sizing: border-box; padding: .3em; border: 3px solid #777; border-radius: 10px }
input[type=checkbox] { width: 1em; height: 1em; margin: 0 .35em 0 0; vertical-align: -.12em }
input[type=submit] { margin-top: 1em; padding: .5em; border: 0; background: #1a7f4b; color: #fff; font-weight: bold }
</style></head><body>
)";

  const char FORM[] = R"(<h1>TiltRail WiFi Setup</h1>
<form method='POST' action='/save'>
<label for='s'>WiFi name</label>
<input id='s' name='s' required maxlength='32'
  autocapitalize='none' autocorrect='off' autocomplete='off' spellcheck='false'>
<label for='p'>Password</label>
<input id='p' name='p' type='password' minlength='8' maxlength='64'
  autocapitalize='none' autocorrect='off' autocomplete='off' spellcheck='false'>
<label><input type='checkbox' onclick="document.getElementById('p').type = this.checked ? 'text' : 'password'">
Show password</label>
<input type='submit' value='Save and restart'>
</form>
)";

  const char SAVED[] = R"(<h1>Saved</h1>
<p>TiltRail is restarting. Its screen then shows whether it could join your WiFi.</p>
<p>You can close this page.</p>
)";

  // ---- the network ----
  const uint32_t OPEN_MS = 10 * 60 * 1000;    // anyone nearby can join it, so it closes by itself
  WebServer server(80);
  uint32_t opened, lastText;
  uint32_t savedAt;                           // 0: nothing was sent yet
  RTC_NOINIT_ATTR uint32_t restartNoted;      // VALID (see hang_guard.h): this screen restarted the device

  void sendPage(const char* body) {
    server.send(200, "text/html", String(PAGE_TOP) + body + "</body></html>");
  }
  void sendForm() { sendPage(FORM); }

  void save() {
    String name = server.arg("s"), password = server.arg("p");
    bool tooShort = password.length() > 0 && password.length() < 8;      // (an open network has no password)
    if (!name.length() || tooShort) {         // the phone's browser refuses these too
      sendForm();
      return;
    }
    snprintf(settings.wifiName, sizeof settings.wifiName, "%s", name.c_str());
    snprintf(settings.wifiPassword, sizeof settings.wifiPassword, "%s", password.c_str());
    saveSettings();
    sendPage(SAVED);
    savedAt = millis();
    showMessage("SAVED", "restarting to join your WiFi");
  }

  void enter() {
    static bool pagesReady = false;
    if (!pagesReady) {
      server.on("/", sendForm);
      server.on("/save", HTTP_POST, save);
      pagesReady = true;
    }
    opened = millis();
    savedAt = lastText = 0;
    WiFi.mode(WIFI_AP);
    WiFi.softAP("TILTRAIL-SETUP");
    server.begin();
  }
  void leave() {
    server.stop();
    WiFi.softAPdisconnect(true);
    joinWifi();
  }

  void tick(uint32_t now) {
    pauseGuard();                             // with a bad connection to the phone this can take a while
    server.handleClient();
    resumeGuard();
    now = millis();
    if (savedAt) {
      if (now - savedAt < 800) return;        // until the phone has its page
      restartNoted = VALID;
      ESP.restart();
    }
    if (now - opened >= OPEN_MS) {
      goScreen(ONLINE_MENU);
      return;
    }
    bool phone = WiFi.softAPgetStationNum() > 0;
    if (phone) ballMayBeOffUntil = now + 2000;                 // somebody is typing, with the device put down
    if (!every(500, lastText, now)) return;
    oled.clearBuffer();
    drawCentered("WIFI SETUP", 12, FONT_TEXT);
    drawCentered(phone ? "phone connected" : "join: TILTRAIL-SETUP", 30);
    drawCentered("open: 192.168.4.1", 46);
    drawCentered(phone ? "you can put TiltRail down" : "lift the ball to cancel", 62, FONT_SMALL);
    oled.sendBuffer();
    strip.show();
  }

  // setup() asks this once.
  bool justSaved() {
    bool yes = restartNoted == VALID;
    restartNoted = 0;
    return yes;
  }
}

const Screen WIFI_SETUP = {"WiFi setup", wifiSetup::enter, wifiSetup::tick, wifiSetup::leave, true};
