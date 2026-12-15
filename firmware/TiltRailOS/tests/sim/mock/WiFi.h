#pragma once
#include "Arduino.h"
enum { WL_IDLE_STATUS = 0, WL_CONNECTED = 3, WL_DISCONNECTED = 6 };
enum { WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2 };
struct IPAddress { String toString() const { return String("192.168.1.50"); } };
namespace simw { extern bool wifiUp, netUp; extern int rssi; extern std::string apName, hostName; extern int phones; }
struct WiFiClass {
  int status() { return simw::wifiUp ? WL_CONNECTED : WL_DISCONNECTED; }
  void mode(int) {} void setHostname(const char* h) { simw::hostName = h; } void begin(const char*, const char*) {}
  void disconnect(bool = false) {} void softAP(const char* n) { simw::apName = n; } void softAPdisconnect(bool = false) { simw::phones = 0; }
  int softAPgetStationNum() { return simw::phones; }    // phones that have joined TILTRAIL-SETUP
  IPAddress localIP() { return IPAddress(); }
  int RSSI() { return simw::rssi; }                 // v9.0.1
};
extern WiFiClass WiFi;
