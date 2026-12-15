#pragma once

// what follows from the device (use these below, not DEVICE itself)
#define DEVICE_G2      (DEVICE == DEV_G2)      // sound on the buzzer; no speaker fitted
#define OLED_PINS_DOWN (DEVICE != DEV_BENCH)   // the display sits pins-down: turn the picture 180 degrees
#define RAILS_G2_GEOM  (DEVICE != DEV_BENCH)   // the G2 rail module and wings (the E2 uses the same parts)
#if DEVICE != DEV_BENCH && DEVICE != DEV_G2 && DEVICE != DEV_E2
#error "DEVICE must be DEV_BENCH, DEV_G2 or DEV_E2"
#endif

#include <Preferences.h>
#include <Wire.h>
#include "esp_sleep.h"
#include "esp_log.h"
#include "driver/rmt_tx.h"         // v7.5.2: the strips talk to the IDF RMT driver directly
#include "driver/rmt_encoder.h"

#include <U8g2lib.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <HTTPClient.h>
#if !DEVICE_G2
#include <ESP_I2S.h>               // the speaker amp's I2S link; a G2 has no speaker
#include "src/zen_sounds.h"        // v9.0.0: the interface sounds (UI SFX "Zen", public domain)
#endif

// ---- v8.0.0: simulator hooks. The host test harness defines TILTRAIL_SIM and these; in the
// firmware they compile to nothing.
#ifndef TILTRAIL_SIM
#define SIM_NOTE(tag, text)
#endif

struct SfxStep { uint16_t fq, ms; };   // one step of a sound effect: a game pitch (0 = rest) and its length

// ---- pins: the TiltRail board (the bench build and the G2 use the same PCB) ----
const int SENSE     = 1;    // MCP6002 OUT A - the wiper (rail B, through the ball)
const int SENSE_TOP = 2;    // MCP6002 OUT B - the top of rail A
const int VBAT      = 4;    // 220k / 220k divider from the battery junction
const int BOOST_EN  = 5;    // TPS61236 EN: HIGH = the whole 5 V bus is live (R38 holds it LOW)
const int LED_PIN   = 6;    // strip 1 (front) data, through the 74AHCT125
const int LED_PIN2  = 10;   // strip 2 (rear) data
const int BUZZ      = 7;    // buzzer transistor - the speaker build holds it LOW (DEVICE_G2: it beeps)
const int IMU_INT   = 8;    // IMU interrupt (GY-521 INT, later the 4503's INT1): the wake pin
const int CHG_PIN   = 9;    // charger CHG, open drain: LOW = charging
const int PGOOD_PIN = 13;   // charger PGOOD, open drain: LOW = USB power present
const int SENSE_EN  = 14;   // Q4's gate: LOW = rail sensor powered (R37 holds it off)
const int PIN_SDA   = 15, PIN_SCL = 16;
const int I2S_BCLK  = 11, I2S_LRC = 12, I2S_DOUT = 17;  // MAX98357
const int AMP_SD    = 18;   // MAX98357 SD: LOW = shut down, INPUT = play. Never drive it HIGH.
// Every analog input is on ADC1 (IO1-10): ADC2 (IO11-20) is unusable while WiFi runs.
