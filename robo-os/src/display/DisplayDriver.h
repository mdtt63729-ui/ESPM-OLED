#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

class DisplayDriver {
public:
  void begin(uint8_t contrast = 180);
  void setContrast(uint8_t value);

  U8G2& raw() { return oled; }
  void clear() { oled.clearBuffer(); }
  void present() { oled.sendBuffer(); }

  // Shared chrome used by every screen.
  void header(const char* title, bool showClock);
  void footerHint(const char* text);
  void centered(const char* text, int y);
  void listRow(int index, int y, const char* label, bool selected);

private:
  U8G2_SH1106_128X64_NONAME_F_HW_I2C oled{U8G2_R0, U8X8_PIN_NONE};
};
