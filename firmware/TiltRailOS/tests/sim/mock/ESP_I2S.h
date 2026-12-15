// The speaker's amplifier. world.h asks the firmware's mixer for the sound itself.
#pragma once
#include "Arduino.h"
enum { I2S_MODE_STD = 0, I2S_DATA_BIT_WIDTH_16BIT = 16, I2S_SLOT_MODE_MONO = 1 };
struct I2SClass {
  void setPins(int, int, int, int, int) {}
  bool begin(int, int, int, int) { return true; }
  size_t write(const uint8_t*, size_t size) { return size; }
};
