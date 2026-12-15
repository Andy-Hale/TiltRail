// The flash, where settings and scores are saved: here it's world::nvs, in memory and as text.
#pragma once
#include "Arduino.h"

namespace world {
  extern std::map<std::string, std::map<std::string, std::string>> nvs;
  extern int nvsWrites;
  extern std::map<std::string, int> nvsKeyWrites;
}

class Preferences {
  std::string space;
  const char* find(const char* key) {
    auto& values = world::nvs[space];
    auto found = values.find(key);
    return found == values.end() ? nullptr : found->second.c_str();
  }
  double number(const char* key, double ifNone) {
    const char* value = find(key);
    return value ? atof(value) : ifNone;
  }
  void put(const char* key, const std::string& value) {
    world::nvs[space][key] = value;
    world::nvsWrites++;
    world::nvsKeyWrites[space + "/" + key]++;
    world::advanceUs(1500);
  }

public:
  bool begin(const char* name, bool = false) { space = name; return true; }
  void end() {}
  bool clear() { world::nvs[space].clear(); world::nvsWrites++; return true; }
  bool remove(const char* key) { world::nvs[space].erase(key); world::nvsWrites++; return true; }

  uint8_t getUChar(const char* key, uint8_t ifNone = 0) { return (uint8_t)number(key, ifNone); }
  int8_t getChar(const char* key, int8_t ifNone = 0) { return (int8_t)number(key, ifNone); }
  uint16_t getUShort(const char* key, uint16_t ifNone = 0) { return (uint16_t)number(key, ifNone); }
  int32_t getInt(const char* key, int32_t ifNone = 0) { return (int32_t)number(key, ifNone); }
  uint32_t getUInt(const char* key, uint32_t ifNone = 0) { return (uint32_t)number(key, ifNone); }
  float getFloat(const char* key, float ifNone = 0) { return (float)number(key, ifNone); }
  size_t getString(const char* key, char* text, size_t size) {
    const char* value = find(key);
    snprintf(text, size, "%s", value ? value : "");
    return value ? strlen(value) : 0;
  }

  size_t putUChar(const char* key, uint8_t value) { put(key, std::to_string(value)); return 1; }
  size_t putChar(const char* key, int8_t value) { put(key, std::to_string(value)); return 1; }
  size_t putUShort(const char* key, uint16_t value) { put(key, std::to_string(value)); return 2; }
  size_t putInt(const char* key, int32_t value) { put(key, std::to_string(value)); return 4; }
  size_t putUInt(const char* key, uint32_t value) { put(key, std::to_string(value)); return 4; }
  size_t putFloat(const char* key, float value) {
    char text[40];
    snprintf(text, sizeof text, "%.9g", value);
    put(key, text);
    return 4;
  }
  size_t putString(const char* key, const char* text) { put(key, text); return strlen(text); }
};
