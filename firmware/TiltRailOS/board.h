#pragma once

// what follows from the device (use these below, not DEVICE itself)
#define HAS_SPEAKER (DEVICE != DEV_G2)
#define HANDHELD  (DEVICE != DEV_BENCH)   // the G2 rail module and wings (the E2 uses the same parts)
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
#if HAS_SPEAKER
#include <ESP_I2S.h>               // the speaker amp's I2S link; a G2 has no speaker
#include "src/zen_sounds.h"        // v9.0.0: the interface sounds (UI SFX "Zen", public domain)
#endif

// ---- v8.0.0: simulator hooks. The host test harness defines TILTRAIL_SIM and these; in the
// firmware they compile to nothing.
#ifndef TILTRAIL_SIM
#define SIM_NOTE(tag, text)
#endif

struct TuneStep { uint16_t fq, ms; };   // one step of a sound effect: a game pitch (0 = rest) and its length

// ---- pins: the TiltRail board (the bench build and the G2 use the same PCB) ----
const int PIN_WIPER     = 1;    // MCP6002 OUT A - the wiper (rail B, through the ball)
const int PIN_RAIL_TOP = 2;    // MCP6002 OUT B - the top of rail A
const int PIN_BATTERY      = 4;    // 220k / 220k divider from the battery junction
const int PIN_5V_ON  = 5;    // TPS61236 EN: HIGH = the whole 5 V bus is live (R38 holds it LOW)
const int PIN_FRONT_STRIP   = 6;    // strip 1 (front) data, through the 74AHCT125
const int PIN_REAR_STRIP  = 10;   // strip 2 (rear) data
const int PIN_BUZZER      = 7;    // buzzer transistor - the speaker build holds it LOW (DEVICE_G2: it beeps)
const int PIN_MOTION   = 8;    // IMU interrupt (GY-521 INT, later the 4503's INT1): the wake pin
const int PIN_CHARGING   = 9;    // charger CHG, open drain: LOW = charging
const int PIN_USB_POWER = 13;   // charger PGOOD, open drain: LOW = USB power present
const int PIN_SENSOR_OFF  = 14;   // Q4's gate: LOW = rail sensor powered (R37 holds it off)
const int PIN_SDA   = 15, PIN_SCL = 16;
const int PIN_I2S_CLOCK  = 11, PIN_I2S_FRAME = 12, PIN_I2S_DATA = 17;  // MAX98357
const int PIN_AMP    = 18;   // MAX98357 SD: LOW = shut down, INPUT = play. Never drive it HIGH.
// Every analog input is on ADC1 (IO1-10): ADC2 (IO11-20) is unusable while WiFi runs.
