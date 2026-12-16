// Stands in for the Arduino core of the ESP32 when the firmware runs on a computer.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#define SIMULATOR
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

namespace world {                             // see world.h
  uint64_t nowUs();
  void advanceUs(uint64_t us);
  int analogMv(int pin);
  int digitalIn(int pin);
  void digitalOut(int pin, int level);
  void ledc(int pin, uint32_t hz, int duty);              // 0 Hz, or a duty below 0: unchanged
  void taskCreated(const char* name);
  void serialOut(const char* text);
  extern std::string serialIn;
  [[noreturn]] void fallAsleep(bool motionWakes);
  [[noreturn]] void restart();
  // The tests look for drawing mistakes here: each text that is drawn, and each shape without a size.
  void textDrawn(const char* text, int x, int y, int width, bool clipped);
  void problem(const char* kind, const char* detail);
}

// ---- time ----
inline uint32_t millis() { return (uint32_t)(world::nowUs() / 1000); }
inline uint32_t micros() { world::advanceUs(4); return (uint32_t)world::nowUs(); }
inline void delay(uint32_t ms) { world::advanceUs((uint64_t)ms * 1000); }
inline void delayMicroseconds(uint32_t us) { world::advanceUs(us); }

// ---- pins ----
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
enum { ADC_11db = 3 };
inline void pinMode(int, int) {}
inline void digitalWrite(int pin, int level) { world::digitalOut(pin, level); }
inline int digitalRead(int pin) { return world::digitalIn(pin); }
inline void analogReadResolution(int) {}
inline void analogSetPinAttenuation(int, int) {}
inline uint32_t analogReadMilliVolts(int pin) { return (uint32_t)world::analogMv(pin); }
inline bool ledcAttach(int pin, uint32_t hz, int) { world::ledc(pin, hz, 0); return true; }
inline bool ledcWrite(int pin, uint32_t duty) { world::ledc(pin, 0, (int)duty); return true; }
inline uint32_t ledcChangeFrequency(int pin, uint32_t hz, int) { world::ledc(pin, hz, -1); return hz; }

// ---- random numbers ----
uint32_t esp_random();
long random(long low, long high);
inline long random(long high) { return random(0, high); }
inline void randomSeed(unsigned long) {}

// ---- String: the little of it that the firmware uses ----
class String {
  std::string s;

public:
  String() {}
  String(const char* text) : s(text ? text : "") {}
  String(const std::string& text) : s(text) {}
  const char* c_str() const { return s.c_str(); }
  unsigned length() const { return (unsigned)s.size(); }
  char operator[](int i) const { return i >= 0 && i < (int)s.size() ? s[i] : 0; }
  long toInt() const { return atol(s.c_str()); }

  bool operator==(const String& other) const { return s == other.s; }
  bool equals(const char* text) const { return s == text; }
  bool startsWith(const char* text) const { return s.compare(0, strlen(text), text) == 0; }
  int indexOf(const String& text, int from = 0) const { return place(s.find(text.s, (size_t)from)); }
  int indexOf(char c, int from = 0) const { return place(s.find(c, (size_t)from)); }
  int lastIndexOf(char c) const { return place(s.rfind(c)); }
  String substring(int from) const { return substring(from, (int)s.size()); }
  String substring(int from, int to) const {
    from = std::max(from, 0);
    to = std::min(to, (int)s.size());
    return from < to ? String(s.substr(from, to - from)) : String();
  }
  String operator+(const String& other) const { return String(s + other.s); }
  String& operator+=(const String& other) { s += other.s; return *this; }

private:
  static int place(size_t found) { return found == std::string::npos ? -1 : (int)found; }
};

// ---- Serial ----
class SimSerial {
public:
  void begin(unsigned long) {}
  void setTimeout(unsigned long) {}
  void flush() {}
  int available() { return (int)world::serialIn.size(); }
  int read() {
    if (world::serialIn.empty()) return -1;
    char c = world::serialIn[0];
    world::serialIn.erase(0, 1);
    return (unsigned char)c;
  }
  float parseFloat() {
    const char* start = world::serialIn.c_str();
    char* end;
    float value = strtof(start, &end);
    world::serialIn.erase(0, end - start);
    return value;
  }
  void print(const char* text) { world::serialOut(text); }
  void println(const char* text = "") { world::serialOut(text); world::serialOut("\n"); }
  void printf(const char* format, ...) __attribute__((format(printf, 2, 3))) {
    char text[1024];
    va_list values;
    va_start(values, format);
    vsnprintf(text, sizeof text, format, values);
    va_end(values);
    world::serialOut(text);
  }
};
extern SimSerial Serial;

// ---- FreeRTOS and the ESP-IDF. Tasks never run by themselves here: world.h calls what they would do ----
typedef uint32_t TickType_t;
typedef int BaseType_t;
#define configTICK_RATE_HZ 1000
#define pdMS_TO_TICKS(ms) (ms)
inline TickType_t xTaskGetTickCount() { return millis(); }
inline void xTaskDelayUntil(TickType_t*, TickType_t) {}
inline void vTaskDelay(TickType_t ticks) { delay(ticks); }
inline BaseType_t xTaskCreatePinnedToCore(void (*)(void*), const char* name, uint32_t, void*, int, void*, int) {
  world::taskCreated(name);
  return 1;
}

#define RTC_NOINIT_ATTR
#define RTC_DATA_ATTR
typedef int esp_err_t;
#define ESP_OK 0
typedef int gpio_num_t;
typedef enum {
  ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT,
  ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SDIO, ESP_RST_USB, ESP_RST_JTAG, ESP_RST_EFUSE,
  ESP_RST_PWR_GLITCH, ESP_RST_CPU_LOCKUP
} esp_reset_reason_t;
esp_reset_reason_t esp_reset_reason();
[[noreturn]] inline void esp_restart() { world::restart(); }
struct EspClass {
  [[noreturn]] void restart() { world::restart(); }
};
extern EspClass ESP;
