#pragma once

const int NUM_LEDS = 43;    // per strip
// v8.0.0: PIXEL_OFFSET (-1 LED) is gone. It lined up the August rig, which had no calibration;
// with a calibration it pushed every reading one LED toward the head end (tally #4).
// Where the ball's center rests at an end stop, in LEDs beyond the end LED:
#if HANDHELD
const float END_STOP_LEDS = 0.10f;       // G2 CAD (lib.py): center at +-146.5 mm, end LEDs at +-145.8 mm (E2: same wings and module)
#else
const float END_STOP_LEDS = 0.0f;        // the bench rig: the ball's travel is mapped onto the whole strip
#endif

// LED current ceiling. The boost delivers 3 A on the 5 V bus; 2.7 A of it goes to the
// LEDs, leaving room for the amp, the level shifter and the pixels' own idle draw.
// (DEVICE_G2: the amp is shut down and the buzzer, 0.1 A at most, uses part of that room.)
// A WS2812B at full white is 60 mA, so bright_max = 255 * 2700 / (43 * 2 * 60) = 133.
const uint8_t NUM_STRIPS = 2;            // front + rear, showing the same picture
const uint32_t RAIL_BUDGET_MA = 2700;
const uint32_t _bmax = 255UL * RAIL_BUDGET_MA / ((uint32_t)NUM_LEDS * NUM_STRIPS * 60UL);
const uint8_t MAX_BRIGHTNESS = _bmax > 255 ? 255 : (uint8_t)_bmax;
const uint8_t BRIGHT_LOWBATT = 100;      // below 3.30 V: about 2 A at full white
bool batteryLow = false;                    // set by batt::tick()
bool bus5V = false;                      // the 5 V bus (boost) is on
volatile bool sleepRequest = false;      // console 'S'
volatile bool calRequest = false, eraseRequest = false;   // v8.0.0: console 'C' and 'X'
volatile bool keyTestRequest = false;                     // v9.0.0: console 'U'
volatile bool syncTestRequest = false;                    // v9.1.0: console 'K'
volatile uint16_t batteryPinMv = 0;         // v7.5.1: IO4 in mV, read by the rail sampler task
uint8_t allowedBrightness(uint8_t b) {
  uint8_t cap = (batteryLow && BRIGHT_LOWBATT < MAX_BRIGHTNESS) ? BRIGHT_LOWBATT : MAX_BRIGHTNESS;
  return b > cap ? cap : b;
}

// ============================================================================
// LEDS - two WS2812B strips, one RMT channel each (v7.5.0; v7.5.2 driver)
// ============================================================================
// Stands in for the parts of Adafruit_NeoPixel the apps use. Each data pin keeps its own
// RMT channel, so between frames both lines idle LOW instead of floating. Brightness is
// applied when a pixel is set, as Adafruit's library does, so the buffer always holds
// what the strips will draw - batt::stripAmps() relies on that.
//
// v7.5.2: the channels are driven through the ESP-IDF RMT driver, not the Arduino
// rmtWrite() layer. A "bytes encoder" turns each pixel byte into WS2812B bit timings as
// the hardware needs them, and every wait has a time limit, so show() always returns.
class LedStrips {
public:
  bool begin() {
    for (int i = 0; i < 256; i++) gammaTab[i] = (uint8_t)(powf(i / 255.0f, 2.6f) * 255.0f + 0.5f);
    ok = makeChannel(0, PIN_FRONT_STRIP) && makeChannel(1, PIN_REAR_STRIP);
    clear();
    return ok;
  }
  bool isOk() const { return ok; }
  uint16_t bufSymbols(int k) const { return memSyms[k]; }
  uint32_t stalls = 0;       // frames that didn't finish in time (each one recovered)
  void setBrightness(uint8_t b) { brightness = b; }
  uint8_t getBrightness() const { return brightness; }
  void clear() { memset(px, 0, sizeof px); if (rear == REAR_OWN) memset(px2, 0, sizeof px2); }
  uint8_t* getPixels() { return px; }
  // ---- v9.0.0: the rear strip ----
  // REAR_MIRROR: the rear strip shows the front picture (how every version before worked).
  // REAR_OFF:    the rear strip stays dark (a setting: it saves battery in solo play).
  // REAR_OWN:    a game draws the rear strip itself with setRear() / setRearFacing(), for
  //              somebody sitting across from the player. goScreen() ends this mode.
  enum : uint8_t { REAR_MIRROR, REAR_OFF, REAR_OWN };
  void setRearMode(uint8_t m) { rear = m; if (m != REAR_MIRROR) memset(px2, 0, sizeof px2); }
  uint8_t rearMode() const { return rear; }
  // what the rear strip will draw (for the battery's current estimate, and the simulator)
  const uint8_t* rearPixels() const { return rear == REAR_MIRROR ? px : px2; }
  // rear LED n, numbered like the front strip: LED n of both strips is at the same place on the rail
  void setRear(uint16_t n, uint32_t c) {
    if (n >= NUM_LEDS || rear != REAR_OWN) return;
    uint16_t k = (uint16_t)brightness + 1;
    px2[n * 3 + 0] = scaled((c >> 8) & 0xFF, k);
    px2[n * 3 + 1] = scaled((c >> 16) & 0xFF, k);
    px2[n * 3 + 2] = scaled(c & 0xFF, k);
  }
  // rear LED n as the person facing the rear strip counts them: their left is the player's
  // right, so their LED 0 is the player's last LED
  void setRearFacing(uint16_t n, uint32_t c) { if (n < NUM_LEDS) setRear(NUM_LEDS - 1 - n, c); }
  uint16_t numPixels() const { return NUM_LEDS; }
  void setPixelColor(uint16_t n, uint32_t c) {
    if (n >= NUM_LEDS) return;
    uint16_t k = (uint16_t)brightness + 1;
    px[n * 3 + 0] = scaled((c >> 8) & 0xFF, k);     // G
    px[n * 3 + 1] = scaled((c >> 16) & 0xFF, k);    // R
    px[n * 3 + 2] = scaled(c & 0xFF, k);            // B
  }
  // v8.0.0: a channel that is lit never rounds down to off. At "Night" brightness (10)
  // anything under 24 would otherwise vanish - and at every brightness the menus' dim
  // segments (level 1 after gamma) did.
  static uint8_t scaled(uint8_t v, uint16_t k) {
    uint8_t s = (uint8_t)((v * k) >> 8);
    return (v && !s) ? 1 : s;
  }
  void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b) { setPixelColor(n, Color(r, g, b)); }
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  }
  // HSV with hue 0..65535 once round the wheel: 0 red, 21845 green, 43690 blue
  static uint32_t ColorHSV(uint16_t hue, uint8_t sat = 255, uint8_t val = 255) {
    uint32_t h6 = (uint32_t)hue * 6;
    uint8_t sector = (h6 >> 16) % 6;
    uint16_t f = (h6 >> 8) & 0xFF;                       // position inside the sector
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
  uint32_t gamma32(uint32_t c) const {                   // gamma 2.6, per channel
    return ((uint32_t)gammaTab[(c >> 16) & 0xFF] << 16) |
           ((uint32_t)gammaTab[(c >> 8) & 0xFF] << 8) | gammaTab[c & 0xFF];
  }
  void show() {
    if (!ok) return;
    uint8_t keep = currentJob; currentJob = JOB_LEDS;
    while ((uint32_t)(micros() - lastEnd) < 300) {}       // WS2812B latch: >= 280 us LOW
    rmt_transmit_config_t tc = {};
    tc.loop_count = 0;
    tc.flags.eot_level = 0;                               // lines idle LOW after the frame
    tc.flags.queue_nonblocking = 1;                       // never wait for a free slot
    bool good = true;
    for (int k = 0; k < 2; k++)                           // both strips at once, ~1.3 ms
      if (rmt_transmit(ch[k], enc[k], (k == 1 && rear != REAR_MIRROR) ? px2 : px, sizeof px, &tc) != ESP_OK) good = false;
    // The frame needs 1.3 ms. 50 ms covers a flash write holding off the refill interrupt;
    // past that, the frame is lost and the channels are restarted, rather than waiting forever.
    for (int k = 0; k < 2; k++)
      if (rmt_tx_wait_all_done(ch[k], 50) != ESP_OK) good = false;
    if (!good) recover();
    lastEnd = micros();
    currentJob = keep;
  }
private:
  uint8_t px[NUM_LEDS * 3];
  uint8_t px2[NUM_LEDS * 3] = {0};      // v9.0.0: the rear strip's own picture (REAR_OFF: all dark)
  uint8_t rear = REAR_MIRROR;
  uint8_t gammaTab[256];
  uint8_t brightness = 255;
  bool ok = false;
  uint32_t lastEnd = 0, lastStallMsg = 0;
  rmt_channel_handle_t ch[2] = {nullptr, nullptr};
  rmt_encoder_handle_t enc[2] = {nullptr, nullptr};
  uint16_t memSyms[2] = {0, 0};

  // One TX channel at 10 MHz (0.1 us ticks). 96 symbols uses two of the S3's 48-symbol
  // blocks; if they're taken, fall back to one.
  bool makeChannel(int k, int pin) {
    rmt_tx_channel_config_t c = {};
    c.gpio_num = (gpio_num_t)pin;
    c.clk_src = RMT_CLK_SRC_DEFAULT;
    c.resolution_hz = 10000000;
    c.trans_queue_depth = 2;
    c.intr_priority = 0;
    c.flags.init_level = 0;                               // LOW before the first frame
    const uint16_t sizes[2] = {96, 48};
    for (uint16_t n : sizes) {
      c.mem_block_symbols = n;
      if (rmt_new_tx_channel(&c, &ch[k]) == ESP_OK) { memSyms[k] = n; break; }
      ch[k] = nullptr;
    }
    if (!ch[k]) return false;
    rmt_bytes_encoder_config_t e = {};
    e.bit0.level0 = 1; e.bit0.duration0 = 4;              // a 0: high 0.4 us,
    e.bit0.level1 = 0; e.bit0.duration1 = 8;              //      then low 0.8 us
    e.bit1.level0 = 1; e.bit1.duration0 = 8;              // a 1: high 0.8 us,
    e.bit1.level1 = 0; e.bit1.duration1 = 4;              //      then low 0.4 us
    e.flags.msb_first = 1;                                // WS2812B: G, R, B, each MSB first
    if (rmt_new_bytes_encoder(&e, &enc[k]) != ESP_OK) return false;
    return rmt_enable(ch[k]) == ESP_OK;
  }

  // A frame didn't finish (or couldn't start): stop both channels, which hands back the
  // stuck frame, and start them again. If a channel won't restart, rebuild it.
  void recover() {
    stalls++;
    for (int k = 0; k < 2; k++) {
      rmt_disable(ch[k]);
      if (enc[k]) rmt_encoder_reset(enc[k]);
      if (rmt_enable(ch[k]) == ESP_OK) continue;
      if (enc[k]) { rmt_del_encoder(enc[k]); enc[k] = nullptr; }
      if (ch[k])  { rmt_del_channel(ch[k]);  ch[k] = nullptr; }
      if (!makeChannel(k, k ? PIN_REAR_STRIP : PIN_FRONT_STRIP)) ok = false;
    }
    uint32_t now = millis();
    if (!ok) Serial.println("LED driver: a channel won't restart - the strips are off until a reset");
    else if (now - lastStallMsg >= 1000) {
      lastStallMsg = now;
      Serial.printf("LED driver: a frame didn't finish in 50 ms - channels restarted (%lu so far)\n",
                    (unsigned long)stalls);
    }
  }
};

LedStrips strip;

// ============================================================================
// LED helpers
// ============================================================================
void glowAt(float p, uint32_t color, float halfw) {
  int base = (int)floorf(p);
  for (int i = base - 2; i <= base + 3; i++) {
    if (i < 0 || i >= NUM_LEDS) continue;
    float w = 1.0f - fabsf((float)i - p) / halfw;
    if (w <= 0) continue;
    uint8_t r = (uint8_t)(((color >> 16) & 0xFF) * w);
    uint8_t g = (uint8_t)(((color >> 8) & 0xFF) * w);
    uint8_t b = (uint8_t)((color & 0xFF) * w);
    strip.setPixelColor(i, strip.gamma32(strip.Color(r, g, b)));
  }
}

// light LEDs lo..hi (clipped to the strip) in one color
void fillLeds(int lo, int hi, uint32_t color) {
  if (lo < 0) lo = 0;
  if (hi > NUM_LEDS - 1) hi = NUM_LEDS - 1;
  for (int i = lo; i <= hi; i++) strip.setPixelColor(i, color);
}
uint32_t dimColor(uint32_t c, float k) {
  if (k < 0) k = 0;
  if (k > 1) k = 1;
  return strip.Color((uint8_t)(((c >> 16) & 0xFF) * k), (uint8_t)(((c >> 8) & 0xFF) * k), (uint8_t)((c & 0xFF) * k));
}
// a cheap, repeatable 0..1 noise value for flicker effects
float flicker(uint32_t a, uint32_t b) {
  uint32_t h = a * 374761393UL + b * 668265263UL;
  h = (h ^ (h >> 13)) * 1274126177UL;
  return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}
