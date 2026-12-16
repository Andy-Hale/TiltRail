// The server behind WiFi Setup's web page. world::webRequest() plays the phone.
#pragma once
#include <functional>
#include "Arduino.h"
enum { HTTP_GET, HTTP_POST };

namespace world {
  struct WebPage { const char* path; std::function<void()> handler; };
  extern std::vector<WebPage> webPages;
  extern std::map<std::string, std::string> webArgs;
  extern std::string webAnswer;
  extern bool webUp;
  extern uint32_t phoneMs;
}

struct WebServer {
  WebServer(int) {}
  void on(const char* path, std::function<void()> handler) { world::webPages.push_back({path, handler}); }
  void on(const char* path, int, std::function<void()> handler) { on(path, handler); }
  void begin() { world::webUp = true; }
  void stop() { world::webUp = false; }
  void handleClient() { world::advanceUs(world::phoneMs * 1000); }
  String arg(const char* name) { return world::webArgs[name]; }
  void send(int, const char*, const String& text) { world::webAnswer = text.c_str(); }
};
