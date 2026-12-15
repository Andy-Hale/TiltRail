// The two LED strips, front and rear: 43 WS2812B lights each, side by side with the rails.
//
// Draw into `strip` with setPixelColor() or the helpers at the end of this file, then call
// strip.show(). LED 0 is at the player's left. Both strips show the same picture unless a
// screen asks for its own rear one.
#pragma once
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "esp_log.h"
#include "settings.h"

const int NUM_LEDS = 43;                     // on each strip
const int LAST_LED = NUM_LEDS - 1;
const float CENTER_LED = LAST_LED / 2.0f;

// The 5 V supply can give 3 A. The LEDs may use 2.7 A of it; one at full white takes 60 mA.
const int LED_BUDGET_MA = 2700;
const float AMPS_PER_LEVEL = 0.020f / 255;   // each of an LED's three colors takes 20 mA at level 255
const uint8_t MAX_BRIGHTNESS = min(255, 255 * LED_BUDGET_MA / (2 * NUM_LEDS * 60));
const uint8_t LOW_BATTERY_BRIGHTNESS = 100;  // about 2 A at full white
bool batteryLow = false;                     // set in power.h

uint8_t allowedBrightness(uint8_t wanted) {
  return min(wanted, batteryLow ? min(MAX_BRIGHTNESS, LOW_BATTERY_BRIGHTNESS) : MAX_BRIGHTNESS);
}

// Works like Adafruit's NeoPixel library, for both strips at once. It uses the ESP-IDF's own
// LED driver ("RMT") because that has a time limit on every wait: a frame that doesn't finish
// is dropped and the driver restarted, so the strips can't freeze the device.
class LedStrips {
public:
  bool begin() {
    for (int i = 0; i < 256; i++) gammaTable[i] = (uint8_t)(powf(i / 255.0f, 2.6f) * 255.0f + 0.5f);
    ok = startChannel(0) && startChannel(1);
    if (ok) esp_log_level_set("rmt", ESP_LOG_NONE);      // from here on restartChannels() reports the trouble
    clear();
    return ok;
  }
  bool isOk() const { return ok; }
  uint32_t droppedFrames = 0;

  // ---- colors ----
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  }
  // hue: 0 = red, 21845 = green, 43690 = blue, 65535 = back to red
  static uint32_t ColorHSV(uint16_t hue, uint8_t sat = 255, uint8_t val = 255) {
    uint32_t h6 = (uint32_t)hue * 6;
    uint8_t sector = (h6 >> 16) % 6;
    uint16_t f = (h6 >> 8) & 0xFF;                       // the place inside the sector
    uint8_t p = (uint16_t)val * (255 - sat) / 255;
    uint8_t q = (uint16_t)val * (255 - (uint16_t)sat * f / 255) / 255;
    uint8_t t = (uint16_t)val * (255 - (uint16_t)sat * (255 - f) / 255) / 255;
    switch (sector) {
      case 0:  return Color(val, t, p);
      case 1:  return Color(q, val, p);
      case 2:  return Color(p, val, t);
      case 3:  return Color(p, q, val);
      case 4:  return Color(t, p, val);
      default: return Color(val, p, q);
    }
  }
  // Makes steps in brightness look even to the eye.
  uint32_t gamma32(uint32_t c) const {
    return Color(gammaTable[(c >> 16) & 0xFF], gammaTable[(c >> 8) & 0xFF], gammaTable[c & 0xFF]);
  }

  // ---- drawing ----
  void setBrightness(uint8_t b) { brightness = b; }      // for the pixels set from now on
  uint8_t getBrightness() const { return brightness; }
  void setPixelColor(int n, uint32_t c) { setPixel(front, n, c); }
  void clear() {
    memset(front, 0, sizeof front);
    if (rear == REAR_OWN) memset(rearOwn, 0, sizeof rearOwn);
  }

  // The rear strip shows the front's picture, stays dark, or shows its own picture, drawn
  // with setRearPixelColor(). Opening another screen goes back to the user's setting.
  enum RearMode : uint8_t { REAR_MIRROR, REAR_OFF, REAR_OWN };
  void setRearMode(RearMode mode) {
    rear = mode;
    if (mode != REAR_MIRROR) memset(rearOwn, 0, sizeof rearOwn);
  }
  RearMode rearMode() const { return rear; }
  void setRearPixelColor(int n, uint32_t c) { if (rear == REAR_OWN) setPixel(rearOwn, n, c); }

  // What the strips are sent: green, red, blue for each LED, with the brightness applied.
  const uint8_t* frontPixels() const { return front; }
  const uint8_t* rearPixels() const { return rear == REAR_MIRROR ? front : rearOwn; }

  // ---- sending a frame: about 1.3 ms ----
  void show() {
    if (!ok) return;
    JobNote note(JOB_LEDS);
    while (micros() - lastFrameEnd < 300) {}              // the LEDs take a pause of 280 us as "frame done"
    rmt_transmit_config_t config = {};
    config.loop_count = 0;
    config.flags.eot_level = 0;                           // the data line rests LOW between frames
    config.flags.queue_nonblocking = 1;
    bool sent = true;
    for (int s = 0; s < 2; s++) {
      if (rmt_transmit(channel[s], encoder[s], s ? rearPixels() : front, sizeof front, &config) != ESP_OK) sent = false;
    }
    for (int s = 0; s < 2; s++) {                         // 50 ms leaves room for a write to flash
      if (rmt_tx_wait_all_done(channel[s], 50) != ESP_OK) sent = false;
    }
    if (!sent) restartChannels();
    lastFrameEnd = micros();
  }

private:
  uint8_t front[NUM_LEDS * 3] = {0};
  uint8_t rearOwn[NUM_LEDS * 3] = {0};
  RearMode rear = REAR_MIRROR;
  uint8_t gammaTable[256];
  uint8_t brightness = 255;
  bool ok = false;
  uint32_t lastFrameEnd = 0, lastComplaint = 0;
  rmt_channel_handle_t channel[2] = {nullptr, nullptr};
  rmt_encoder_handle_t encoder[2] = {nullptr, nullptr};

  void setPixel(uint8_t* picture, int n, uint32_t c) {
    if (n < 0 || n >= NUM_LEDS) return;
    picture[n * 3 + 0] = dimmed((c >> 8) & 0xFF);
    picture[n * 3 + 1] = dimmed((c >> 16) & 0xFF);
    picture[n * 3 + 2] = dimmed(c & 0xFF);
  }
  // A light that is on never becomes 0, even at the lowest brightness.
  uint8_t dimmed(uint8_t level) const {
    uint8_t d = (uint8_t)((level * (brightness + 1)) >> 8);
    return (level && !d) ? 1 : d;
  }

  bool startChannel(int s) {
    rmt_tx_channel_config_t config = {};
    config.gpio_num = (gpio_num_t)(s ? PIN_REAR_STRIP : PIN_FRONT_STRIP);
    config.clk_src = RMT_CLK_SRC_DEFAULT;
    config.resolution_hz = 10000000;                      // one tick = 0.1 us
    config.trans_queue_depth = 2;
    config.intr_priority = 0;
    config.flags.init_level = 0;
    channel[s] = nullptr;
    for (size_t size : {96, 48}) {                        // a bigger buffer is steadier; 48 always fits
      config.mem_block_symbols = size;
      if (rmt_new_tx_channel(&config, &channel[s]) == ESP_OK) break;
      channel[s] = nullptr;
    }
    if (!channel[s]) return false;

    rmt_bytes_encoder_config_t bits = {};
    bits.bit0.level0 = 1; bits.bit0.duration0 = 4;        // a 0 is HIGH for 0.4 us, then LOW for 0.8 us
    bits.bit0.level1 = 0; bits.bit0.duration1 = 8;
    bits.bit1.level0 = 1; bits.bit1.duration0 = 8;        // a 1 is HIGH for 0.8 us, then LOW for 0.4 us
    bits.bit1.level1 = 0; bits.bit1.duration1 = 4;
    bits.flags.msb_first = 1;
    if (rmt_new_bytes_encoder(&bits, &encoder[s]) != ESP_OK) return false;
    return rmt_enable(channel[s]) == ESP_OK;
  }

  // Stopping a channel hands back the stuck frame. One that won't start again is made anew.
  void restartChannels() {
    droppedFrames++;
    for (int s = 0; s < 2; s++) {
      rmt_disable(channel[s]);
      if (encoder[s]) rmt_encoder_reset(encoder[s]);
      if (rmt_enable(channel[s]) == ESP_OK) continue;
      if (encoder[s]) { rmt_del_encoder(encoder[s]); encoder[s] = nullptr; }
      if (channel[s]) { rmt_del_channel(channel[s]); channel[s] = nullptr; }
      if (!startChannel(s)) ok = false;
    }
    if (!ok) Serial.println("LED driver: a channel won't restart - the strips are off until a reset");
    else if (millis() - lastComplaint >= 1000) {
      lastComplaint = millis();
      Serial.printf("LED driver: a frame didn't finish in 50 ms - channels restarted (%lu so far)\n",
                    (unsigned long)droppedFrames);
    }
  }
};

LedStrips strip;

void applyBrightness() { strip.setBrightness(allowedBrightness(settings.brightness)); }
void applyRearStrip() { strip.setRearMode(settings.rearStripOff ? LedStrips::REAR_OFF : LedStrips::REAR_MIRROR); }

// ---- drawing helpers ----
// A color as you would mix it on a computer screen. (strip.Color() is the raw level of each LED.)
uint32_t ledColor(uint8_t r, uint8_t g, uint8_t b) { return strip.gamma32(strip.Color(r, g, b)); }

// The same color, darker: share 0 = off, 1 = unchanged.
uint32_t dimColor(uint32_t c, float share) {
  share = constrain(share, 0.0f, 1.0f);
  return strip.Color((uint8_t)(((c >> 16) & 0xFF) * share),
                     (uint8_t)(((c >> 8) & 0xFF) * share),
                     (uint8_t)((c & 0xFF) * share));
}

// Lights the LEDs from..to. Any part beyond the strip is left out.
void fillLeds(int from, int to, uint32_t color) {
  for (int i = max(from, 0); i <= min(to, LAST_LED); i++) strip.setPixelColor(i, color);
}

// A soft light at any place, also between two LEDs. `reach`: how many LEDs it spreads to each side.
void glowAt(float place, uint32_t color, float reach) {
  int near = (int)floorf(place);
  for (int i = near - 2; i <= near + 3; i++) {
    float share = 1.0f - fabsf((float)i - place) / reach;
    if (share > 0) strip.setPixelColor(i, strip.gamma32(dimColor(color, share)));
  }
}

// The hue of an LED when the strip is a rainbow, from red at the left to violet at the right.
uint16_t rainbowHue(int led) { return led * 54613UL / LAST_LED; }

// For flames and sparks: a number from 0 to 1 that looks random, the same each time for the same a and b.
float flicker(uint32_t a, uint32_t b) {
  uint32_t h = a * 374761393UL + b * 668265263UL;
  h = (h ^ (h >> 13)) * 1274126177UL;
  return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}
