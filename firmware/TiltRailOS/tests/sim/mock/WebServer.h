#pragma once
#include "Arduino.h"
#include <functional>
enum { HTTP_POST = 1 };
struct WebServer {
  WebServer(int) {}
  void on(const char*, std::function<void()>) {} void on(const char*, int, std::function<void()>) {}
  void send(int, const char*, const char*) {} String arg(const char*) { return String(""); }
  void begin() {} void stop() {} void handleClient() {}
};
