// The display. The real U8g2 library does the drawing, so the text has its real size and place. Only
// the last step is pretend: the finished picture goes to world::oledDots, not to the display.
#pragma once
#include "Arduino.h"
#include "u8g2.h"
#define U8X8_PIN_NONE 255

namespace world {
  extern uint8_t oledDots[64][128];           // the picture as the player sees it
  extern uint32_t oledFrames;
  extern bool oledOn;
  extern int oledContrast;
}

class U8G2_SH1106_128X64_NONAME_F_HW_I2C {
  u8g2_t u8g2;
  bool turned, clipped = false;
  static uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }
  static bool hasSize(const char* shape, int width, int height) {
    if (width > 0 && height > 0) return true;
    world::problem("shape without a size", shape);
    return false;
  }

public:
  U8G2_SH1106_128X64_NONAME_F_HW_I2C(const u8g2_cb_t* rotation, uint8_t = 255, uint8_t = 255, uint8_t = 255) {
    turned = rotation == U8G2_R2;
    u8g2_Setup_sh1106_i2c_128x64_noname_f(&u8g2, rotation, noHardware, noHardware);
  }
  void initDisplay() { world::oledOn = false; }          // as the real one, it leaves the display off
  void begin() {
    u8g2_InitDisplay(&u8g2);
    u8g2_SetPowerSave(&u8g2, 0);
    u8g2_ClearBuffer(&u8g2);
    world::oledOn = true;
  }
  void setBusClock(uint32_t) {}
  void setPowerSave(uint8_t on) { world::oledOn = !on; }
  void setContrast(uint8_t contrast) { world::oledContrast = contrast; }

  void clearBuffer() { u8g2_ClearBuffer(&u8g2); }
  void sendBuffer() {
    const uint8_t* buffer = u8g2_GetBufferPtr(&u8g2);
    for (int y = 0; y < 64; y++) {
      for (int x = 0; x < 128; x++) {
        uint8_t dot = buffer[y / 8 * 128 + x] >> (y & 7) & 1;
        if (turned) world::oledDots[63 - y][127 - x] = dot;
        else world::oledDots[y][x] = dot;
      }
    }
    world::oledFrames++;
    world::advanceUs(22000);                  // so long it takes on the real bus
  }

  void setFont(const uint8_t* font) { u8g2_SetFont(&u8g2, font); }
  void setDrawColor(uint8_t color) { u8g2_SetDrawColor(&u8g2, color); }
  int getStrWidth(const char* text) { return u8g2_GetStrWidth(&u8g2, text); }
  int drawStr(int x, int y, const char* text) {
    world::textDrawn(text, x, y, getStrWidth(text), clipped);
    return u8g2_DrawStr(&u8g2, (u8g2_uint_t)x, (u8g2_uint_t)y, text);
  }
  void setClipWindow(int x0, int y0, int x1, int y1) { clipped = true; u8g2_SetClipWindow(&u8g2, x0, y0, x1, y1); }
  void setMaxClipWindow() { clipped = false; u8g2_SetMaxClipWindow(&u8g2); }

  void drawPixel(int x, int y) { u8g2_DrawPixel(&u8g2, x, y); }
  void drawLine(int x0, int y0, int x1, int y1) { u8g2_DrawLine(&u8g2, x0, y0, x1, y1); }
  void drawHLine(int x, int y, int w) { if (hasSize("line", w, 1)) u8g2_DrawHLine(&u8g2, x, y, w); }
  void drawVLine(int x, int y, int h) { if (hasSize("line", 1, h)) u8g2_DrawVLine(&u8g2, x, y, h); }
  void drawBox(int x, int y, int w, int h) { if (hasSize("box", w, h)) u8g2_DrawBox(&u8g2, x, y, w, h); }
  void drawFrame(int x, int y, int w, int h) { u8g2_DrawFrame(&u8g2, x, y, w, h); }
  void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2) { u8g2_DrawTriangle(&u8g2, x0, y0, x1, y1, x2, y2); }
  void drawDisc(int x, int y, int r, uint8_t part = U8G2_DRAW_ALL) { u8g2_DrawDisc(&u8g2, x, y, r, part); }
  void drawCircle(int x, int y, int r, uint8_t part = U8G2_DRAW_ALL) { u8g2_DrawCircle(&u8g2, x, y, r, part); }
  void drawEllipse(int x, int y, int rx, int ry, uint8_t part = U8G2_DRAW_ALL) { u8g2_DrawEllipse(&u8g2, x, y, rx, ry, part); }
  void drawFilledEllipse(int x, int y, int rx, int ry, uint8_t part = U8G2_DRAW_ALL) { u8g2_DrawFilledEllipse(&u8g2, x, y, rx, ry, part); }
};
