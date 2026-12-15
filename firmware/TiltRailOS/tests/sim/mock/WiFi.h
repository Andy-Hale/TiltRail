// WiFi, as far as the firmware can tell. world.h says what is in reach.
#pragma once
#include "Arduino.h"
#include "Preferences.h"

enum {
  WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL = 1, WL_CONNECTED = 3, WL_CONNECT_FAILED = 4, WL_CONNECTION_LOST = 5,
  WL_DISCONNECTED = 6
};
enum { WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2 };

namespace world {
  extern bool wifiUp, netUp;
  extern int rssi, wifiProblem, phones;
  extern std::string apName, hostName;
}

struct IPAddress {
  String toString() const { return "192.168.1.50"; }
};

class WiFiClass {
  bool on = false;

public:
  int status() { return world::wifiUp ? WL_CONNECTED : world::wifiProblem; }
  int RSSI() { return world::rssi; }
  IPAddress localIP() { return IPAddress(); }
  void setHostname(const char* name) { world::hostName = name; }
  void mode(int mode) { on = on && mode != WIFI_OFF; }
  void disconnect(bool = false) {}

  // The real one keeps its own copy of the login in the flash. It can only erase that while it's on.
  void begin(const char* name, const char* password) {
    on = true;
    world::nvs["nvs.net80211"]["sta.ssid"] = name;
    world::nvs["nvs.net80211"]["sta.pswd"] = password;
  }
  bool eraseAP() {
    if (on) world::nvs["nvs.net80211"].clear();
    return on;
  }
  struct Station {
    WiFiClass& wifi;
    bool begin() { return wifi.on = true; }
  } STA{*this};

  void softAP(const char* name) { world::apName = name; }
  void softAPdisconnect(bool = false) { world::phones = 0; }
  int softAPgetStationNum() { return world::phones; }
};
extern WiFiClass WiFi;
