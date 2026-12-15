#pragma once

// ============================================================================
// IMU + SLEEP (v7.5.0) - wake on motion
// ============================================================================

namespace motionSensor {
  uint8_t addr = 0; bool isLsm = false;
  bool wr(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(addr); Wire.write(reg); Wire.write(val);
    return Wire.endTransmission() == 0;
  }
  int rd(uint8_t reg) {
    Wire.beginTransmission(addr); Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return -1;
    if (Wire.requestFrom((int)addr, 1) != 1) return -1;
    return Wire.read();
  }
  int whoAt(uint8_t a, uint8_t reg) { uint8_t keep = addr; addr = a; int w = rd(reg); addr = keep; return w; }

  // Prefer the 4503's LSM6DS3TR-C (the PCB's part: 0x6A, WHO_AM_I 0x6A at 0x0F), else the
  // GY-521's MPU-6050 (0x68, WHO_AM_I 0x68 at 0x75). Either drives IO8.
  void begin() {
    const uint8_t lsmA[] = {0x6A, 0x6B}, mpuA[] = {0x68, 0x69};
    for (uint8_t a : lsmA) if (!addr && whoAt(a, 0x0F) == 0x6A) { addr = a; isLsm = true; }
    for (uint8_t a : mpuA) if (!addr && whoAt(a, 0x75) == 0x68) { addr = a; isLsm = false; }
    if (!addr) { Serial.println("IMU: none found - auto-sleep is off (nothing could wake it)"); return; }
    if (isLsm) {
      rd(0x1B);                         // WAKE_UP_SRC: clear a latched wake-up
      wr(0x5E, 0x00);                   // MD1_CFG: nothing routed to INT1 while awake
      wr(0x12, 0x44);                   // CTRL3_C: block data update, auto-increment
      wr(0x15, 0x00);                   // CTRL6_C: high-performance accelerometer
      wr(0x10, 0x40);                   // CTRL1_XL: 104 Hz, +/-2 g
    } else {
      wr(0x6B, 0x00);                   // PWR_MGMT_1: awake, cycle mode off
      wr(0x6C, 0x00);                   // PWR_MGMT_2: every axis on
      wr(0x38, 0x00);                   // INT_ENABLE: nothing while awake
      rd(0x3A);                         // INT_STATUS: clear the latched wake
      wr(0x1C, 0x00);                   // ACCEL_CONFIG: +/-2 g, no high-pass
    }
    Serial.printf("IMU: %s at 0x%02X\n", isLsm ? "LSM6DS3TR-C (Adafruit 4503)" : "MPU-6050 (GY-521)", addr);
  }

  // Arm the motion interrupt and drop to low power, ready for deep sleep. IO8 goes HIGH on
  // motion and stays there (latched) until the next begin() reads it clear.
  void armWake() {
    if (!addr) return;
    if (isLsm) {
      wr(0x10, 0x20);                   // CTRL1_XL: 26 Hz, +/-2 g
      wr(0x11, 0x00);                   // CTRL2_G: gyro off
      wr(0x15, 0x10);                   // CTRL6_C: XL_HM_MODE - low-power accelerometer
      wr(0x5B, 0x02);                   // WAKE_UP_THS: 2 x 31 mg, about 62 mg
      wr(0x5C, 0x00);                   // WAKE_UP_DUR: one sample
      wr(0x58, 0x81);                   // TAP_CFG: interrupts on, latched (LIR)
      wr(0x5E, 0x20);                   // MD1_CFG: wake-up -> INT1
    } else {
      wr(0x6B, 0x00);                   // awake while configuring
      wr(0x1C, 0x01);                   // ACCEL_CONFIG: +/-2 g, 5 Hz high-pass for motion detection
      wr(0x1F, 20);                     // MOT_THR: about 40 mg
      wr(0x20, 1);                      // MOT_DUR: one sample
      wr(0x37, 0x20);                   // INT_PIN_CFG: active high, push-pull, latched until read
      wr(0x38, 0x40);                   // INT_ENABLE: motion
      delay(50);                        // let the high-pass filter settle
      wr(0x6C, 0x47);                   // PWR_MGMT_2: wake 5 times a second, gyros in standby
      wr(0x6B, 0x28);                   // PWR_MGMT_1: CYCLE, temperature sensor off
    }
    // Clear anything latched while arming. IO8 must be LOW going into sleep, or the chip
    // wakes at once; if the device is still being moved after a second, that's correct anyway.
    for (int k = 0; k < 4; k++) {
      delay(250);
      rd(isLsm ? 0x1B : 0x3A);          // reading the source register releases the latch
      if (digitalRead(PIN_MOTION) == LOW) break;
    }
  }

  // Off until the next begin(): about 0.15 mA less in sleep.
  void powerDown() {
    if (!addr) return;
    if (isLsm) { wr(0x10, 0x00); wr(0x11, 0x00); }    // CTRL1_XL, CTRL2_G: accelerometer and gyro off
    else wr(0x6B, 0x40);                              // PWR_MGMT_1: SLEEP
  }

  // v8.0.0: the three accelerometer axes while awake, about 16,384 counts per g on either
  // part. The charge screen uses it to notice the device being picked up.
  bool readAccel(int16_t a[3]) {
    if (!addr) return false;
    uint8_t raw[6];
    Wire.beginTransmission(addr); Wire.write(isLsm ? 0x28 : 0x3B);     // OUTX_L_XL / ACCEL_XOUT_H
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)addr, 6) != 6) return false;
    for (int i = 0; i < 6; i++) raw[i] = (uint8_t)Wire.read();
    for (int k = 0; k < 3; k++)                                         // LSM: low byte first; MPU: high byte first
      a[k] = isLsm ? (int16_t)(raw[2 * k] | (raw[2 * k + 1] << 8)) : (int16_t)((raw[2 * k] << 8) | raw[2 * k + 1]);
    return true;
  }
}
