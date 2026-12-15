// The motion sensor. It wakes the sleeping device when somebody picks it up.
//
// The TiltRail board takes an LSM6DS3TR-C (Adafruit 4503); an MPU-6050 (GY-521) works too.
// Both are set up by writing to numbered registers. Their names are in the chips' data sheets.
#pragma once
#include <Wire.h>
#include "board.h"

namespace motionSensor {
  uint8_t address = 0;                        // on the I2C bus, 0 = there is no sensor
  bool isLsm = false;                         // which of the two it is

  bool write(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
  }
  bool read(uint8_t reg, uint8_t* bytes, int count) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)address, count) != count) return false;
    for (int i = 0; i < count; i++) bytes[i] = (uint8_t)Wire.read();
    return true;
  }
  // Reading this register also ends the signal at PIN_MOTION.
  void clearSignal() {
    uint8_t ignored;
    read(isLsm ? 0x1B : 0x3A, &ignored, 1);   // WAKE_UP_SRC, INT_STATUS
  }

  // Each chip answers with its type from one of two addresses.
  bool findAt(uint8_t where, uint8_t typeReg, uint8_t type) {
    uint8_t answer = 0;
    address = where;
    if (read(typeReg, &answer, 1) && answer == type) return true;
    address = 0;
    return false;
  }

  void begin() {
    isLsm = findAt(0x6A, 0x0F, 0x6A) || findAt(0x6B, 0x0F, 0x6A);
    if (!isLsm && !findAt(0x68, 0x75, 0x68) && !findAt(0x69, 0x75, 0x68)) {
      Serial.println("IMU: none found - auto-sleep is off (nothing could wake it)");
      return;
    }
    if (isLsm) {
      clearSignal();
      write(0x5E, 0x00);                      // MD1_CFG: no signal while awake
      write(0x12, 0x44);                      // CTRL3_C: whole readings only, count registers up
      write(0x15, 0x00);                      // CTRL6_C: full performance
      write(0x10, 0x40);                      // CTRL1_XL: 104 readings a second, up to 2 g
    } else {
      write(0x6B, 0x00);                      // PWR_MGMT_1: awake
      write(0x6C, 0x00);                      // PWR_MGMT_2: every axis on
      write(0x38, 0x00);                      // INT_ENABLE: no signal while awake
      clearSignal();
      write(0x1C, 0x00);                      // ACCEL_CONFIG: up to 2 g
    }
    Serial.printf("IMU: %s at 0x%02X\n", isLsm ? "LSM6DS3TR-C (Adafruit 4503)" : "MPU-6050 (GY-521)", address);
  }

  // Before a sleep: from now on a movement sets PIN_MOTION HIGH, until the next begin().
  void signalMotion() {
    if (!address) return;
    if (isLsm) {
      write(0x10, 0x20);                      // CTRL1_XL: 26 readings a second
      write(0x11, 0x00);                      // CTRL2_G: gyroscope off
      write(0x15, 0x10);                      // CTRL6_C: low power
      write(0x5B, 0x02);                      // WAKE_UP_THS: a movement of 0.06 g
      write(0x5C, 0x00);                      // WAKE_UP_DUR: one reading is enough
      write(0x58, 0x81);                      // TAP_CFG: signal on, and it stays on
      write(0x5E, 0x20);                      // MD1_CFG: to the pin INT1
    } else {
      write(0x6B, 0x00);
      write(0x1C, 0x01);                      // ACCEL_CONFIG: look at changes only
      write(0x1F, 20);                        // MOT_THR: a movement of 0.04 g
      write(0x20, 1);                         // MOT_DUR: one reading is enough
      write(0x37, 0x20);                      // INT_PIN_CFG: the signal stays on
      write(0x38, 0x40);                      // INT_ENABLE: movement
      delay(50);
      write(0x6C, 0x47);                      // PWR_MGMT_2: 5 readings a second, gyroscope off
      write(0x6B, 0x28);                      // PWR_MGMT_1: asleep between readings
    }
    // The pin has to be LOW before the ESP32 sleeps, or it wakes at once. So wait up to a
    // second for the device to be put down.
    for (int i = 0; i < 4; i++) {
      delay(250);
      clearSignal();
      if (digitalRead(PIN_MOTION) == LOW) break;
    }
  }

  // Off until the next begin(). Saves 0.15 mA in a sleep that only USB ends.
  void powerDown() {
    if (!address) return;
    if (isLsm) {
      write(0x10, 0x00);                      // CTRL1_XL, CTRL2_G: both halves off
      write(0x11, 0x00);
    } else {
      write(0x6B, 0x40);                      // PWR_MGMT_1: sleep
    }
  }

  // The pull in the three directions; 16,384 is the pull of the earth.
  bool readAcceleration(int16_t a[3]) {
    uint8_t raw[6];
    if (!address || !read(isLsm ? 0x28 : 0x3B, raw, 6)) return false;
    for (int i = 0; i < 3; i++) {             // the two chips send the two bytes in a different order
      uint8_t first = raw[2 * i], second = raw[2 * i + 1];
      a[i] = (int16_t)(isLsm ? first | second << 8 : first << 8 | second);
    }
    return true;
  }
}
