#pragma once
#include "Arduino.h"
// NVS in memory: namespace -> key -> value (stored as text or double)
namespace simw { extern std::map<std::string, std::map<std::string, std::string>> nvs; extern int nvsWrites; extern std::map<std::string, int> nvsKeyWrites; }
class Preferences {
  std::string ns; bool open = false;
  std::string* find(const char* k) { auto& m = simw::nvs[ns]; auto it = m.find(k); return it == m.end() ? nullptr : &it->second; }
  void put(const char* k, const std::string& v) { simw::nvs[ns][k] = v; simw::nvsWrites++; simw::nvsKeyWrites[ns + "/" + k]++; simw::advanceUs(1500); }
  double num(const char* k, double def) { auto* p = find(k); return p ? atof(p->c_str()) : def; }
public:
  bool begin(const char* name, bool = false) { ns = name; open = true; return true; }
  void end() { open = false; }
  bool clear() { simw::nvs[ns].clear(); simw::nvsWrites++; return true; }
  bool remove(const char* k) { simw::nvs[ns].erase(k); simw::nvsWrites++; return true; }
  float getFloat(const char* k, float d = 0) { return (float)num(k, d); }
  size_t putFloat(const char* k, float v) { char b[40]; snprintf(b, sizeof b, "%.9g", v); put(k, b); return 4; }
  uint8_t getUChar(const char* k, uint8_t d = 0) { return (uint8_t)num(k, d); }
  size_t putUChar(const char* k, uint8_t v) { put(k, std::to_string(v)); return 1; }
  int8_t getChar(const char* k, int8_t d = 0) { return (int8_t)num(k, d); }
  size_t putChar(const char* k, int8_t v) { put(k, std::to_string(v)); return 1; }
  uint16_t getUShort(const char* k, uint16_t d = 0) { return (uint16_t)num(k, d); }
  size_t putUShort(const char* k, uint16_t v) { put(k, std::to_string(v)); return 2; }
  int32_t getInt(const char* k, int32_t d = 0) { return (int32_t)num(k, d); }
  size_t putInt(const char* k, int32_t v) { put(k, std::to_string(v)); return 4; }
  uint32_t getUInt(const char* k, uint32_t d = 0) { return (uint32_t)num(k, d); }
  size_t putUInt(const char* k, uint32_t v) { put(k, std::to_string(v)); return 4; }
  size_t getString(const char* k, char* out, size_t n) { auto* p = find(k); if (!p) { if (n) out[0] = 0; return 0; } snprintf(out, n, "%s", p->c_str()); return p->size(); }
  size_t putString(const char* k, const char* v) { put(k, v); return strlen(v); }
};
