#pragma once
#include "Arduino.h"
#include <functional>
// The WiFi Setup page's server. A scenario plays the phone with simw::webRequest().
enum { HTTP_GET = 0, HTTP_POST = 1 };
namespace simw {
  struct WebPage { const char* path; std::function<void()> handler; };
  extern std::vector<WebPage> webPages;
  extern std::map<std::string, std::string> webArgs;
  extern std::string webAnswer;
  extern bool webUp;
}
struct WebServer {
  WebServer(int) {}
  void on(const char* path, std::function<void()> f) { simw::webPages.push_back({path, f}); }
  void on(const char* path, int, std::function<void()> f) { on(path, f); }
  void send(int, const char*, const char* text) { simw::webAnswer = text; }
  void send(int, const char*, const String& text) { simw::webAnswer = text.c_str(); }
  String arg(const char* name) { return String(simw::webArgs[name]); }
  void begin() { simw::webUp = true; }
  void stop() { simw::webUp = false; }
  void handleClient() {}
};
