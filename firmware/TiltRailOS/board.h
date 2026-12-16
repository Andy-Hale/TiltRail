// The TiltRail board: what is wired to which pin of the ESP32-S3, and how the devices differ.
// The circuit itself is in hardware/pcb.
#pragma once
#include <Arduino.h>

// DEVICE is chosen in TiltRailOS.ino. The rest of the code asks these two questions instead.
#define HAS_SPEAKER (DEVICE != DEV_G2)      // without one, sounds play on the board's buzzer
#define HANDHELD    (DEVICE != DEV_BENCH)   // display upside down, rails exactly as long as the LED strips

// Analog inputs. (Only pins 1 to 10 can measure while WiFi is on.)
const int PIN_WIPER       = 1;    // the pickup rail: the voltage at the place where the ball is
const int PIN_RAIL_TOP    = 2;    // the upper end of the powered rail
const int PIN_BATTERY     = 4;    // half the battery's voltage, from two equal resistors

// Switches
const int PIN_5V_ON       = 5;    // HIGH: the 5 V supply for the LED strips, speaker and buzzer is on
const int PIN_SENSOR_OFF  = 14;   // LOW: the rails have power
const int PIN_AMP         = 18;   // speaker amplifier: LOW = off, INPUT = on. Never drive it HIGH.

// Lights and sound
const int PIN_FRONT_STRIP = 6;
const int PIN_REAR_STRIP  = 10;
const int PIN_BUZZER      = 7;    // never leave it HIGH: the buzzer's coil would overheat
const int PIN_I2S_CLOCK   = 11;   // the sound data for the speaker amplifier
const int PIN_I2S_FRAME   = 12;
const int PIN_I2S_DATA    = 17;

// Signals from other chips
const int PIN_MOTION      = 8;    // HIGH: the motion sensor has felt a movement
const int PIN_CHARGING    = 9;    // LOW: the battery is charging
const int PIN_USB_POWER   = 13;   // LOW: USB power is plugged in
const int PIN_SDA         = 15;   // display and motion sensor (I2C)
const int PIN_SCL         = 16;
