// The real U8g2 drawing code and fonts, with the I2C link replaced by "copy the buffer to
// the simulator's screen". Every drawStr is checked against the 128-pixel width.
#pragma once
#include "Arduino.h"
#include "u8g2.h"
#define U8X8_PIN_NONE 255
namespace simw {
  extern uint8_t oledDots[64][128];          // what was last sent, as the player sees it (upright)
  extern uint32_t oledFrames; extern bool oledOn; extern int oledContrast;
  void textCheck(const char* s, int x, int y, int w, bool clipped);
  uint8_t u8cb(u8x8_t*, uint8_t, uint8_t, void*);
}
class U8G2_SH1106_128X64_NONAME_F_HW_I2C {
protected:
  u8g2_t u8g2; bool flipped; bool clipped = false;
public:
  U8G2_SH1106_128X64_NONAME_F_HW_I2C(const u8g2_cb_t* rot, uint8_t = 255, uint8_t = 255, uint8_t = 255) {
    flipped = (rot == U8G2_R2);
    u8g2_Setup_sh1106_i2c_128x64_noname_f(&u8g2, rot, simw::u8cb, simw::u8cb);
  }
  void initDisplay() { simw::oledOn = false; }           // leaves the display off
  void begin() { u8g2_InitDisplay(&u8g2); u8g2_SetPowerSave(&u8g2, 0); u8g2_ClearBuffer(&u8g2); simw::oledOn = true; }
  void setBusClock(uint32_t) {}
  void clearBuffer() { u8g2_ClearBuffer(&u8g2); }
  void sendBuffer() {
    const uint8_t* b = u8g2_GetBufferPtr(&u8g2);
    for (int y = 0; y < 64; y++) for (int x = 0; x < 128; x++) {
      int v = (b[(y / 8) * 128 + x] >> (y & 7)) & 1;
      if (flipped) simw::oledDots[63 - y][127 - x] = (uint8_t)v; else simw::oledDots[y][x] = (uint8_t)v;
    }
    simw::oledFrames++;
    simw::advanceUs(22000);                // a full frame over 400 kHz I2C
  }
  void setPowerSave(uint8_t s) { simw::oledOn = !s; }
  void setContrast(uint8_t c) { simw::oledContrast = c; }
  void setFont(const uint8_t* f) { u8g2_SetFont(&u8g2, f); }
  void setDrawColor(uint8_t c) { u8g2_SetDrawColor(&u8g2, c); }
  int getStrWidth(const char* s) { return u8g2_GetStrWidth(&u8g2, s); }
  int drawStr(int x, int y, const char* s) {
    simw::textCheck(s, x, y, u8g2_GetStrWidth(&u8g2, s), clipped);
    return u8g2_DrawStr(&u8g2, (u8g2_uint_t)x, (u8g2_uint_t)y, s);
  }
  void setClipWindow(int x0, int y0, int x1, int y1) { clipped = true; u8g2_SetClipWindow(&u8g2, x0, y0, x1, y1); }
  void setMaxClipWindow() { clipped = false; u8g2_SetMaxClipWindow(&u8g2); }
  void drawBox(int x, int y, int w, int h) { if (w <= 0 || h <= 0) { simw::note("zero-size box", ""); return; } u8g2_DrawBox(&u8g2, x, y, w, h); }
  void drawFrame(int x, int y, int w, int h) { u8g2_DrawFrame(&u8g2, x, y, w, h); }
  void drawDisc(int x, int y, int r, uint8_t opt = U8G2_DRAW_ALL) { u8g2_DrawDisc(&u8g2, x, y, r, opt); }
  void drawCircle(int x, int y, int r, uint8_t opt = U8G2_DRAW_ALL) { u8g2_DrawCircle(&u8g2, x, y, r, opt); }
  void drawEllipse(int x, int y, int rx, int ry, uint8_t opt = U8G2_DRAW_ALL) { u8g2_DrawEllipse(&u8g2, x, y, rx, ry, opt); }
  void drawFilledEllipse(int x, int y, int rx, int ry, uint8_t opt = U8G2_DRAW_ALL) { u8g2_DrawFilledEllipse(&u8g2, x, y, rx, ry, opt); }
  void drawLine(int x0, int y0, int x1, int y1) { u8g2_DrawLine(&u8g2, x0, y0, x1, y1); }
  void drawHLine(int x, int y, int w) { if (w <= 0) { simw::note("zero-size line", ""); return; } u8g2_DrawHLine(&u8g2, x, y, w); }
  void drawVLine(int x, int y, int h) { if (h <= 0) { simw::note("zero-size line", ""); return; } u8g2_DrawVLine(&u8g2, x, y, h); }
  void drawPixel(int x, int y) { u8g2_DrawPixel(&u8g2, x, y); }
  void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2) { u8g2_DrawTriangle(&u8g2, x0, y0, x1, y1, x2, y2); }
};
