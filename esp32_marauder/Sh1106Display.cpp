#include "Sh1106Display.h"

#include "PoomFont.h"

namespace {
// SH1106 init, following the Adafruit SH110x sequence.
// 0xAD 0x8B is the DC-DC control command on the SH1106 (it is the internal
// IREF command on an SSD1306, which is why the same bytes appear in both
// drivers). 0xD9/0xDB values below are the SH1106 ones.
const uint8_t kInitSequence[] = {
    0xAE,              // display off
    0xD5, 0x80,        // clock divide / oscillator
    0xA8, 0x3F,        // multiplex ratio 1/64
    0xD3, 0x00,        // display offset 0
    0x40,              // start line 0
    0xAD, 0x8B,        // DC-DC on
    0xA1,              // segment remap (X mirror)
    0xC8,              // COM scan direction remapped
    0xDA, 0x12,        // COM pins configuration
    0x81, 0xCF,        // contrast
    0xD9, 0xF1,        // pre-charge period (SH1106 value)
    0xDB, 0x40,        // VCOMH deselect (SH1106 value)
    0xA4,              // output follows RAM
    0xA6,              // normal (not inverted)
    0xAF               // display on
};
}  // namespace

Sh1106Display::Sh1106Display() { memset(framebuffer_, 0, sizeof(framebuffer_)); }

bool Sh1106Display::probe(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool Sh1106Display::sendCommand(uint8_t value) {
  Wire.beginTransmission(address_);
  Wire.write(static_cast<uint8_t>(0x00));  // control byte: command stream
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool Sh1106Display::sendCommands(const uint8_t *values, size_t count) {
  Wire.beginTransmission(address_);
  Wire.write(static_cast<uint8_t>(0x00));
  for (size_t i = 0; i < count; ++i) Wire.write(values[i]);
  return Wire.endTransmission() == 0;
}

bool Sh1106Display::init() {
  Wire.begin(21, 22, 400000);  // SDA = GPIO21, SCL = GPIO22
  delay(20);

  address_ = 0x3C;
  present_ = probe(address_);
  if (!present_) {
    address_ = 0x3D;
    present_ = probe(address_);
  }
  if (!present_) {
    // Some modules only tolerate the 100 kHz standard-mode clock.
    Wire.setClock(100000);
    address_ = 0x3C;
    present_ = probe(address_);
    if (!present_) {
      address_ = 0x3D;
      present_ = probe(address_);
    }
  }
  if (!present_) {
    Serial.println("[SH1106] No panel answered on 0x3C or 0x3D");
    return false;
  }

  sendCommands(kInitSequence, sizeof(kInitSequence));
  applyOrientation();
  fillScreen(TFT_BLACK);
  display(true);
  return true;
}

void Sh1106Display::applyOrientation() {
  const bool mirror_x = !flipped_;
  sendCommand(mirror_x ? 0xA1 : 0xA0);
  sendCommand(mirror_x ? 0xC8 : 0xC0);
}

void Sh1106Display::setContrast(uint8_t value) {
  const uint8_t seq[] = {0x81, value};
  sendCommands(seq, sizeof(seq));
}

void Sh1106Display::setInverted(bool inverted) {
  inverted_ = inverted;
  sendCommand(inverted ? 0xA7 : 0xA6);
}

void Sh1106Display::setFlip(bool flipped) {
  flipped_ = flipped;
  applyOrientation();
}

void Sh1106Display::display(bool force) {
  if (!present_) return;
  if (!dirty_ && !force) return;
  const uint32_t now = millis();
  if (!force && now - last_flush_ms_ < 33) return;

  const uint8_t pages = force ? 0xFF : page_dirty_;
  for (uint8_t page = 0; page < kPages; ++page) {
    if (!(pages & (1U << page))) continue;
    sendCommand(static_cast<uint8_t>(0xB0 | page));
    const uint8_t column = kColumnOffset;
    sendCommand(static_cast<uint8_t>(0x00 | (column & 0x0F)));
    sendCommand(static_cast<uint8_t>(0x10 | (column >> 4)));
    const uint8_t *row = framebuffer_ + page * kWidth;
    for (uint8_t chunk = 0; chunk < 8; ++chunk) {
      Wire.beginTransmission(address_);
      Wire.write(static_cast<uint8_t>(0x40));  // control byte: data stream
      Wire.write(row + chunk * 16, 16);
      Wire.endTransmission();
    }
  }

  page_dirty_ = 0;
  dirty_ = false;
  last_flush_ms_ = now;
}

void Sh1106Display::fillScreen(uint16_t color) {
  memset(framebuffer_, white(color) ? 0xFF : 0x00, sizeof(framebuffer_));
  page_dirty_ = 0xFF;
  dirty_ = true;
}

void Sh1106Display::drawPixel(int32_t x, int32_t y, uint16_t color) {
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return;
  const uint8_t page = static_cast<uint8_t>(y >> 3);
  uint8_t &cell = framebuffer_[x + page * kWidth];
  const uint8_t mask = static_cast<uint8_t>(1U << (y & 7));
  if (white(color)) cell |= mask; else cell &= static_cast<uint8_t>(~mask);
  page_dirty_ |= static_cast<uint8_t>(1U << page);
  dirty_ = true;
}

void Sh1106Display::drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t color) {
  for (int32_t i = 0; i < w; ++i) drawPixel(x + i, y, color);
}

void Sh1106Display::drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t color) {
  for (int32_t i = 0; i < h; ++i) drawPixel(x, y + i, color);
}

void Sh1106Display::drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color) {
  int32_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy;
  while (true) {
    drawPixel(x0, y0, color);
    if (x0 == x1 && y0 == y1) break;
    const int32_t e2 = err * 2;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void Sh1106Display::drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
  if (w <= 0 || h <= 0) return;
  drawFastHLine(x, y, w, color);
  drawFastHLine(x, y + h - 1, w, color);
  drawFastVLine(x, y, h, color);
  drawFastVLine(x + w - 1, y, h, color);
}

void Sh1106Display::fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
  for (int32_t row = 0; row < h; ++row) drawFastHLine(x, y + row, w, color);
}

void Sh1106Display::drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t, uint16_t color) {
  drawRect(x, y, w, h, color);
}

void Sh1106Display::fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t, uint16_t color) {
  fillRect(x, y, w, h, color);
}

void Sh1106Display::fillCircle(int32_t x0, int32_t y0, int32_t r, uint16_t color) {
  for (int32_t y = -r; y <= r; ++y) {
    for (int32_t x = -r; x <= r; ++x) {
      if (x * x + y * y <= r * r) drawPixel(x0 + x, y0 + y, color);
    }
  }
}

void Sh1106Display::drawXBitmap(int32_t x, int32_t y, const uint8_t *bitmap, int32_t w, int32_t h, uint16_t color) {
  const int32_t stride = (w + 7) / 8;
  for (int32_t row = 0; row < h; ++row) {
    for (int32_t col = 0; col < w; ++col) {
      if (pgm_read_byte(bitmap + row * stride + col / 8) & (1U << (col & 7))) {
        drawPixel(x + col, y + row, color);
      }
    }
  }
}

void Sh1106Display::drawXBitmap(int32_t x, int32_t y, const uint8_t *bitmap, int32_t w, int32_t h, uint16_t fg, uint16_t bg) {
  fillRect(x, y, w, h, bg);
  drawXBitmap(x, y, bitmap, w, h, fg);
}

void Sh1106Display::setCursor(int32_t x, int32_t y) {
  cursor_x_ = static_cast<int16_t>(x);
  cursor_y_ = static_cast<int16_t>(y);
}

void Sh1106Display::setTextColor(uint16_t fg, uint16_t bg) {
  text_fg_ = fg;
  text_bg_ = bg;
}

void Sh1106Display::setTextSize(uint8_t size) { text_size_ = size ? size : 1; }

void Sh1106Display::setTextWrap(bool x, bool y) {
  wrap_x_ = x;
  wrap_y_ = y;
}

void Sh1106Display::setRotation(uint8_t rotation) {
  rotation_ = rotation & 3;
  setFlip(rotation_ == 2 || rotation_ == 3);
}

int16_t Sh1106Display::textWidth(const String &text, uint8_t) const {
  return static_cast<int16_t>(text.length() * 6 * text_size_);
}

int16_t Sh1106Display::textWidth(const char *text, uint8_t) const {
  return static_cast<int16_t>(strlen(text) * 6 * text_size_);
}

void Sh1106Display::drawChar(int16_t x, int16_t y, uint8_t c, uint16_t fg, uint16_t bg, uint8_t size) {
  for (uint8_t col = 0; col < 6; ++col) {
    uint8_t line = (col == 5) ? 0 : pgm_read_byte(font + c * 5 + col);
    for (uint8_t row = 0; row < 8; ++row) {
      const uint16_t color = (line & 1) ? fg : bg;
      if (size == 1) drawPixel(x + col, y + row, color);
      else fillRect(x + col * size, y + row * size, size, size, color);
      line >>= 1;
    }
  }
}

size_t Sh1106Display::write(uint8_t value) {
  if (value == '\n') {
    cursor_x_ = 0;
    cursor_y_ = static_cast<int16_t>(cursor_y_ + 8 * text_size_);
    return 1;
  }
  if (value == '\r') return 1;
  if (wrap_x_ && cursor_x_ + 6 * text_size_ > kWidth) {
    cursor_x_ = 0;
    cursor_y_ = static_cast<int16_t>(cursor_y_ + 8 * text_size_);
  }
  if (wrap_y_ && cursor_y_ + 8 * text_size_ > kHeight) cursor_y_ = 0;
  drawChar(cursor_x_, cursor_y_, value, text_fg_, text_bg_, text_size_);
  cursor_x_ = static_cast<int16_t>(cursor_x_ + 6 * text_size_);
  return 1;
}

int16_t Sh1106Display::drawString(const String &text, int32_t x, int32_t y, uint8_t) {
  setCursor(x, y);
  print(text);
  return textWidth(text);
}

int16_t Sh1106Display::drawString(const char *text, int32_t x, int32_t y, uint8_t font_size) {
  return drawString(String(text), x, y, font_size);
}

int16_t Sh1106Display::drawCentreString(const String &text, int32_t x, int32_t y, uint8_t font_size) {
  return drawString(text, x - textWidth(text, font_size) / 2, y, font_size);
}

int16_t Sh1106Display::drawCentreString(const char *text, int32_t x, int32_t y, uint8_t font_size) {
  return drawCentreString(String(text), x, y, font_size);
}

int16_t Sh1106Display::drawRightString(const String &text, int32_t x, int32_t y, uint8_t font_size) {
  return drawString(text, x - textWidth(text, font_size), y, font_size);
}

int16_t Sh1106Display::drawRightString(const char *text, int32_t x, int32_t y, uint8_t font_size) {
  return drawRightString(String(text), x, y, font_size);
}

// ---------------------------------------------------------------- buttons

void Sh1106Button::initButton(Sh1106Display *gfx, int16_t x, int16_t y, uint16_t w, uint16_t h,
                              uint16_t outline, uint16_t fill, uint16_t textcolor,
                              char *label, uint8_t textsize) {
  gfx_ = gfx;
  x_ = x;
  y_ = y;
  w_ = w;
  h_ = h;
  outline_ = outline;
  fill_ = fill;
  text_ = textcolor;
  text_size_ = textsize;
  label_ = label ? label : "";
}

void Sh1106Button::setLabelDatum(int16_t x, int16_t y, uint8_t) {
  label_dx_ = x;
  label_dy_ = y;
}

void Sh1106Button::drawButton(bool inverted, String long_name) {
  if (!gfx_) return;
  const uint16_t fill = inverted ? text_ : fill_;
  const uint16_t text = inverted ? fill_ : text_;
  gfx_->fillRect(x_ - w_ / 2, y_ - h_ / 2, w_, h_, fill);
  gfx_->drawRect(x_ - w_ / 2, y_ - h_ / 2, w_, h_, outline_);
  gfx_->setTextColor(text, fill);
  gfx_->setTextSize(text_size_);
  gfx_->drawCentreString(long_name.length() ? long_name : label_, x_ + label_dx_, y_ - 4 + label_dy_);
}

bool Sh1106Button::contains(int16_t x, int16_t y) const {
  return x >= x_ - w_ / 2 && x < x_ + w_ / 2 && y >= y_ - h_ / 2 && y < y_ + h_ / 2;
}

void Sh1106Button::press(bool pressed) {
  laststate_ = currstate_;
  currstate_ = pressed;
}
