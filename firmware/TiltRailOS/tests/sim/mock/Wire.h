#pragma once
#include "Arduino.h"
// One I2C device can be present: an LSM6DS3 at 0x6A (when simw::imuFitted). The OLED's own
// traffic doesn't come through here in the simulator.
namespace simw { extern bool imuFitted; extern int16_t accel[3]; extern uint8_t imuReg[128]; }
class TwoWire {
  uint8_t addr = 0, reg = 0; int nwr = 0; uint8_t rd[8]; int rdN = 0, rdI = 0;
public:
  void begin(int, int) {}
  void beginTransmission(uint8_t a) { addr = a; nwr = 0; }
  size_t write(uint8_t v) { if (nwr == 0) reg = v; else if (addr == 0x6A && simw::imuFitted) simw::imuReg[(reg + nwr - 1) & 127] = v; nwr++; return 1; }
  uint8_t endTransmission(bool = true) { return (addr == 0x6A && simw::imuFitted) ? 0 : 2; }
  uint8_t requestFrom(int a, int n) {
    if (!(a == 0x6A && simw::imuFitted)) return 0;
    rdN = n; rdI = 0;
    for (int i = 0; i < n && i < 8; i++) {
      uint8_t r = (reg + i) & 127, v = simw::imuReg[r];
      if (r == 0x0F) v = 0x6A;                                   // WHO_AM_I
      if (r >= 0x28 && r <= 0x2D) { int k = (r - 0x28) / 2; v = ((r - 0x28) & 1) ? (uint8_t)(simw::accel[k] >> 8) : (uint8_t)(simw::accel[k] & 0xFF); }
      rd[i] = v;
    }
    return (uint8_t)n;
  }
  int read() { return rdI < rdN ? rd[rdI++] : -1; }
};
extern TwoWire Wire;
