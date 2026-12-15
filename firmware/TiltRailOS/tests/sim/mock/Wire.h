// The I2C bus, with a motion sensor on it (an LSM6DS3 at address 0x6A). The display has its own way: U8g2lib.h.
#pragma once
#include "Arduino.h"

namespace world {
  extern bool imuFitted;
  extern int16_t accel[3];
  extern uint8_t imuReg[128];
}

class TwoWire {
  uint8_t address = 0, reg = 0;
  int written = 0;
  uint8_t answer[8];
  int answerSize = 0, answerRead = 0;

  static bool isThere(int address) { return address == 0x6A && world::imuFitted; }
  static uint8_t valueOf(uint8_t reg) {
    if (reg == 0x0F) return 0x6A;             // "who am I"
    if (reg < 0x28 || reg > 0x2D) return world::imuReg[reg];
    int16_t accel = world::accel[(reg - 0x28) / 2];
    return (uint8_t)(reg & 1 ? accel >> 8 : accel & 0xFF);
  }

public:
  void begin(int, int) {}
  void beginTransmission(uint8_t to) { address = to; written = 0; }
  size_t write(uint8_t value) {
    if (written == 0) reg = value;
    else if (isThere(address)) world::imuReg[(reg + written - 1) & 127] = value;
    written++;
    return 1;
  }
  uint8_t endTransmission(bool = true) { return isThere(address) ? 0 : 2; }
  uint8_t requestFrom(int from, int count) {
    if (!isThere(from)) return 0;
    answerSize = min(count, (int)sizeof answer);
    answerRead = 0;
    for (int i = 0; i < answerSize; i++) answer[i] = valueOf((reg + i) & 127);
    return (uint8_t)count;
  }
  int read() { return answerRead < answerSize ? answer[answerRead++] : -1; }
};
extern TwoWire Wire;
