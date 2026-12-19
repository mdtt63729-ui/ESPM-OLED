#include "DisplayDriver.h"
#include <Wire.h>
#include "../../Pins.h"
#include "../../Config.h"
#include <time.h>

void DisplayDriver::begin(uint8_t contrast) {
  Wire.begin(RoboPins::OLED_SDA, RoboPins::OLED_SCL);
  Wire.setClock(400000);
  oled.setI2CAddress(ROBO_I2C_ADDRESS << 1);
  oled.begin();
  oled.setContrast(contrast);
  oled.setFont(u8g2_font_6x10_tf);
  oled.clearBuffer();
  oled.sendBuffer();
}

void DisplayDriver::setContrast(uint8_t value) {
  oled.setContrast(value);
}

void DisplayDriver::header(const char* title, bool showClock) {
  oled.setFont(u8g2_font_5x8_tf);
  oled.drawStr(2, 8, title);
  if (showClock) {
    struct tm ti;
    char buf[12];
    if (getLocalTime(&ti, 1)) {
      snprintf(buf, sizeof(buf), "%02d:%02d", ti.tm_hour, ti.tm_min);
    } else {
      snprintf(buf, sizeof(buf), "--:--");
    }
    oled.drawStr(126 - (int)strlen(buf) * 5, 8, buf);
  }
  oled.drawHLine(0, 11, ROBO_OLED_WIDTH);
  oled.setFont(u8g2_font_6x10_tf);
}

void DisplayDriver::footerHint(const char* text) {
  oled.setFont(u8g2_font_5x8_tf);
  oled.drawHLine(0, 52, ROBO_OLED_WIDTH);
  oled.drawStr(2, 62, text);
  oled.setFont(u8g2_font_6x10_tf);
}

void DisplayDriver::centered(const char* text, int y) {
  const int w = oled.getStrWidth(text);
  oled.drawStr((ROBO_OLED_WIDTH - w) / 2, y, text);
}

void DisplayDriver::listRow(int index, int y, const char* label, bool selected) {
  (void)index;
  if (selected) {
    oled.drawBox(0, y - 9, ROBO_OLED_WIDTH, 11);
    oled.setDrawColor(0);
    oled.drawStr(3, y, label);
    oled.setDrawColor(1);
  } else {
    oled.drawStr(3, y, label);
  }
}
