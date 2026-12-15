// Host stand-in for the Arduino-ESP32 core, for the TiltRail OS simulator. Time is virtual:
// nothing here sleeps; the clock moves when the firmware waits or "does" something slow.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <algorithm>
#include <string>
#include <map>
#include <vector>
#include <stdexcept>

#define ARDUINO 10800
#define ESP32 1
typedef bool boolean;
typedef uint8_t byte;

// As in the real core: both values of a min() or max() have to be of the same type.
using std::abs;
using std::max;
using std::min;
using std::round;
#define PI 3.1415926535897932384626433832795
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))

// ---- the simulator's side (sim_main.cpp) ----
namespace simw {
  void advanceUs(uint64_t us);            // move the clock, running the rail sampler and the world model
  uint64_t nowUs();
  int  analogMv(int pin);
  int  digitalIn(int pin);
  void digitalOut(int pin, int v);
  void pinModeSet(int pin, int mode);
  void serialOut(const char* s);
  void ledc(int pin, uint32_t hz, int duty);   // hz 0 = unchanged, duty < 0 = unchanged
  void note(const char* tag, const char* text);
  extern std::string serialIn;
  struct Sleep { bool motionWake; };       // thrown by esp_deep_sleep_start()
  struct Restart {};
}
namespace simw {                         // v9.0.0: the pretend GitHub release and the pretend flash
  extern bool fwTrial, fwConfirmed;
}
#define TILTRAIL_SIM 1
#define SIM_NOTE(tag, text) simw::note(tag, text)

// ---- time ----
inline uint32_t millis() { return (uint32_t)(simw::nowUs() / 1000); }
inline uint32_t micros() { simw::advanceUs(4); return (uint32_t)simw::nowUs(); }
inline void delay(uint32_t ms) { simw::advanceUs((uint64_t)ms * 1000); }
inline void delayMicroseconds(uint32_t us) { simw::advanceUs(us); }

// ---- pins ----
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
enum { ADC_11db = 3 };
inline void pinMode(int pin, int mode) { simw::pinModeSet(pin, mode); }
inline void digitalWrite(int pin, int v) { simw::digitalOut(pin, v); }
inline int digitalRead(int pin) { return simw::digitalIn(pin); }
inline void analogReadResolution(int) {}
inline void analogSetPinAttenuation(int, int) {}
inline uint32_t analogReadMilliVolts(int pin) { return (uint32_t)simw::analogMv(pin); }
inline bool ledcAttach(int pin, uint32_t hz, int) { simw::ledc(pin, hz, 0); return true; }
inline bool ledcWrite(int pin, uint32_t duty) { simw::ledc(pin, 0, (int)duty); return true; }
inline uint32_t ledcChangeFrequency(int pin, uint32_t hz, int) { simw::ledc(pin, hz, -1); return hz; }

// ---- random ----
uint32_t esp_random();
long random(long lo, long hi);
inline long random(long hi) { return random(0, hi); }
inline void randomSeed(unsigned long) {}

// ---- String (the little of it TiltRail OS uses) ----
class String {
public:
  std::string s;
  String() {}
  String(const char* c) : s(c ? c : "") {}
  String(const std::string& c) : s(c) {}
  unsigned length() const { return (unsigned)s.size(); }
  const char* c_str() const { return s.c_str(); }
  int lastIndexOf(char c) const { size_t p = s.rfind(c); return p == std::string::npos ? -1 : (int)p; }
  bool operator==(const char* c) const { return s == (c ? c : ""); }
  bool equals(const char* c) const { return *this == c; }
  String substring(int from) const { return String(from < (int)s.size() ? s.substr(from) : std::string()); }
  String substring(int from, int to) const { if (from < 0) from = 0; if (to > (int)s.size()) to = (int)s.size(); return String(from < to ? s.substr(from, to - from) : std::string()); }
  int indexOf(char c, int from = 0) const { size_t p = s.find(c, from < 0 ? 0 : (size_t)from); return p == std::string::npos ? -1 : (int)p; }
  int indexOf(const String& t, int from = 0) const { size_t p = s.find(t.s, from < 0 ? 0 : (size_t)from); return p == std::string::npos ? -1 : (int)p; }
  char operator[](int i) const { return (i >= 0 && i < (int)s.size()) ? s[i] : 0; }
  String operator+(const String& o) const { return String(s + o.s); }
  String operator+(const char* o) const { return String(s + (o ? o : "")); }
  long toInt() const { return atol(s.c_str()); }
  // v9.1.0 (Score Sync)
  String& operator+=(const char* o) { if (o) s += o; return *this; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  bool operator==(const String& o) const { return s == o.s; }
  bool startsWith(const char* c) const { return c && s.compare(0, strlen(c), c) == 0; }
};

namespace simw { int httpsGet(const char* url, String& out); const char* installFirmware(const char* url, uint32_t size, const char* sha, const char* sig);
  int httpsPost(const char* url, const String& body, String& out);                     // v9.1.0
  bool syncKeyMake(uint8_t* priv, uint8_t* pub); bool syncSign(const char* msg, uint8_t* sig); extern std::string syncDev; }

// ---- Serial ----
class SimSerial {
public:
  void begin(unsigned long) {}
  void setTimeout(unsigned long) {}
  void flush() {}
  int available() { return (int)simw::serialIn.size(); }
  int read() { if (simw::serialIn.empty()) return -1; char c = simw::serialIn[0]; simw::serialIn.erase(0, 1); return (unsigned char)c; }
  float parseFloat() {
    size_t n = 0; float v = 0;
    try { v = std::stof(simw::serialIn, &n); } catch (...) { return 0; }
    simw::serialIn.erase(0, n); return v;
  }
  void print(const char* s) { simw::serialOut(s); }
  void println(const char* s = "") { simw::serialOut(s); simw::serialOut("\n"); }
  void printf(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[1024]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); simw::serialOut(b);
  }
};
extern SimSerial Serial;

// ---- FreeRTOS and ESP-IDF odds and ends ----
typedef uint32_t TickType_t;
typedef int BaseType_t;
#define configTICK_RATE_HZ 1000
#define pdMS_TO_TICKS(ms) (ms)
inline TickType_t xTaskGetTickCount() { return millis(); }
inline void xTaskDelayUntil(TickType_t*, TickType_t) {}
inline void vTaskDelay(TickType_t t) { delay(t); }
namespace simw { void taskCreated(const char* name); }
inline BaseType_t xTaskCreatePinnedToCore(void (*)(void*), const char* name, uint32_t, void*, int, void*, int) { simw::taskCreated(name); return 1; }   // tasks never run by themselves here
#define RTC_NOINIT_ATTR
#define RTC_DATA_ATTR
typedef int esp_err_t;
#define ESP_OK 0
typedef enum { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT,
               ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SDIO, ESP_RST_USB, ESP_RST_JTAG, ESP_RST_EFUSE,
               ESP_RST_PWR_GLITCH, ESP_RST_CPU_LOCKUP } esp_reset_reason_t;
esp_reset_reason_t esp_reset_reason();
[[noreturn]] inline void esp_restart() { throw simw::Restart(); }
struct EspClass { [[noreturn]] void restart() { throw simw::Restart(); } };
extern EspClass ESP;
typedef int gpio_num_t;
