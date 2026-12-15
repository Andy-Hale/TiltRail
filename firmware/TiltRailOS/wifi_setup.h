#pragma once

// ============================================================================
// WIFI SETUP - Settings > Online > WiFi Setup
// ============================================================================
// Join the saved network, if there is one. Connecting goes on in the background.
void wifiTryConnect() {
  if (!settings.wifiName[0]) return;
  char host[sizeof settings.name];                      // a network allows letters, digits and hyphens: "MY RAIL" joins as MY-RAIL
  snprintf(host, sizeof host, "%s", settings.name);
  for (char* c = host; *c; c++) if (!isalnum((unsigned char)*c)) *c = '-';
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(host);
  WiFi.begin(settings.wifiName, settings.wifiPassword);
}
// ---- v9.0.1: the WiFi Setup page, made for a phone ----
// "viewport" tells the phone that the page is as wide as its screen. Without that line a
// phone lays the page out about 980 pixels wide and shrinks it to fit, so plain text
// comes out at about 40 % of its size. WIFI_PAGE_PX is the text size in CSS pixels on
// top of that: 38 is about six times what the v9.0.0 page showed on a phone.
#define WIFI_PAGE_PX "38"
#define WIFI_PAGE_HEAD \
  "<!DOCTYPE html><html><head><meta charset='utf-8'>" \
  "<meta name='viewport' content='width=device-width,initial-scale=1'>" \
  "<title>TiltRail WiFi Setup</title><style>" \
  "body{font:" WIFI_PAGE_PX "px/1.25 -apple-system,Roboto,Arial,sans-serif;margin:18px;background:#fff;color:#111}" \
  "h1{font-size:1.15em;margin:0 0 .6em}" \
  "label{display:block;margin:.7em 0 .15em}" \
  "input{font:inherit;width:100%;box-sizing:border-box;padding:.3em;border:3px solid #777;border-radius:10px}" \
  "input[type=checkbox]{width:1em;height:1em;margin:0 .35em 0 0;vertical-align:-.12em}" \
  "input[type=submit]{margin-top:1em;padding:.5em;border:0;background:#1a7f4b;color:#fff;font-weight:bold}" \
  "</style></head><body>"
const char WIFI_PAGE[] = WIFI_PAGE_HEAD
  "<h1>TiltRail WiFi Setup</h1><form method='POST' action='/save'>"
  "<label for='s'>WiFi name</label>"
  "<input id='s' name='s' required maxlength='32' autocapitalize='none' autocorrect='off' autocomplete='off' spellcheck='false'>"
  "<label for='p'>Password</label>"
  "<input id='p' name='p' type='password' minlength='8' maxlength='64' autocapitalize='none' autocorrect='off' autocomplete='off' spellcheck='false'>"
  "<label><input type='checkbox' onclick=\"document.getElementById('p').type=this.checked?'text':'password'\">Show password</label>"
  "<input type='submit' value='Save and restart'></form></body></html>";
const char WIFI_SAVED_PAGE[] = WIFI_PAGE_HEAD
  "<h1>Saved</h1><p>TiltRail is restarting. Its screen then shows whether it could join your WiFi.</p><p>You can close this page.</p></body></html>";

// TiltRail opens a network of its own, TILTRAIL-SETUP. A phone joins it, opens 192.168.4.1
// and fills in the page above. After the restart WiFi Status says whether the login works.
namespace wifiSetup {
  const uint32_t OPEN_MS = 10UL * 60UL * 1000UL;     // anyone nearby can join TILTRAIL-SETUP, so it closes by itself
  const uint32_t SHOW_STATUS = 0x57494649;           // "WIFI"
  RTC_NOINIT_ATTR uint32_t afterRestart;             // (a restart leaves it alone) SHOW_STATUS: open WiFi Status
  WebServer server(80);
  bool open = false;
  uint32_t openT0, savedT0, lastDraw;

  void sendForm() { server.send(200, "text/html", WIFI_PAGE); }
  void save() {
    String name = server.arg("s"), password = server.arg("p");
    bool tooShort = password.length() > 0 && password.length() < 8;       // (an open network has no password)
    if (!name.length() || tooShort) { sendForm(); return; }               // the page refuses these too
    snprintf(settings.wifiName, sizeof settings.wifiName, "%s", name.c_str());
    snprintf(settings.wifiPassword, sizeof settings.wifiPassword, "%s", password.c_str());
    saveSettings();
    server.send(200, "text/html", WIFI_SAVED_PAGE);
    savedT0 = millis();
    showMessage("SAVED", "restarting to join your WiFi");
  }
  void close() {
    server.stop();
    WiFi.softAPdisconnect(true);
    open = false;
    wifiTryConnect();
  }
  void enter() {
    static bool pagesReady = false;
    if (!pagesReady) { server.on("/", sendForm); server.on("/save", HTTP_POST, save); pagesReady = true; }
    open = true; openT0 = millis(); savedT0 = lastDraw = 0;
    onLeave = close;
    WiFi.mode(WIFI_AP);
    WiFi.softAP("TILTRAIL-SETUP");
    server.begin();
  }
  void tick(uint32_t now) {
    server.handleClient();
    if (savedT0) {
      if (millis() - savedT0 >= 800) { afterRestart = SHOW_STATUS; ESP.restart(); }       // (the phone has its page by now)
      return;
    }
    if (now - openT0 >= OPEN_MS) { goScreen(SCR_ONLINE); return; }
    bool phone = WiFi.softAPgetStationNum() > 0;
    if (phone) ballMayBeOffUntil = now + 2000;         // somebody is typing: TiltRail can be put down without its ball
    if (lastDraw && now - lastDraw < 500) return;
    lastDraw = now;
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr);
    drawCentered("WIFI SETUP", 12);
    drawCentered(phone ? "phone connected" : "join: TILTRAIL-SETUP", 30);
    drawCentered("open: 192.168.4.1", 46);
    oled.setFont(u8g2_font_5x7_tr);
    drawCentered(phone ? "you can put TiltRail down" : "lift the ball to cancel", 62);
    oled.sendBuffer();
    strip.show();
  }
  // setup() asks this once: did WiFi Setup restart the device?
  bool justSaved() { bool yes = afterRestart == SHOW_STATUS; afterRestart = 0; return yes; }
}
