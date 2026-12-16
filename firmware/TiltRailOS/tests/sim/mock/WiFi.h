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
  std::string name;

public:
  bool on = false;                                       // (only the simulator can see this)
  int status() { return world::wifiUp ? WL_CONNECTED : world::wifiProblem; }
  int RSSI() { return world::rssi; }
  IPAddress localIP() { return IPAddress(); }
  void setHostname(const char* hostName) { name = hostName; }
  void mode(int mode) {
    if (mode == WIFI_STA) world::hostName = name;        // the real one, too, passes the name on here
    on = on && mode != WIFI_OFF;
  }
  void disconnect(bool = false) {}

  void begin(const char* name, const char* password) {
    on = true;
    world::nvs["nvs.net80211"]["sta.ssid"] = name;       // the real one keeps a copy of the login, too
    world::nvs["nvs.net80211"]["sta.pswd"] = password;
  }

  void softAP(const char* name) { world::apName = name; }
  void softAPdisconnect(bool = false) { world::phones = 0; }
  int softAPgetStationNum() { return world::phones; }
};
extern WiFiClass WiFi;
