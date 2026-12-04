#include "Sh1106Display.h"

// U8g2 SH1106 backend.
// Configuration: U8G2_SH1106_128X64_NONAME_F_HW_I2C
//   = u8g2_Setup_sh1106_i2c_128x64_noname_f(), U8G2_R0, Arduino HW I2C.

Sh1106Display::Sh1106Display()
    : u8g2_(U8G2_R0, U8X8_PIN_NONE) {}

bool Sh1106Display::probe(uint8_t address) {
  Wire.beginTransmission(address);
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

  u8g2_.setI2CAddress(address_ << 1);
  u8g2_.begin();
  u8g2_.setPowerSave(0);
  u8g2_.clearBuffer();
  applyOrientation();
  applyFont();
  u8g2_.sendBuffer();
  return true;
}

void Sh1106Display::applyOrientation() {
  if (!present_) return;
  u8g2_.setDisplayRotation(flipped_ ? U8G2_R2 : U8G2_R0);
}

void Sh1106Display::applyFont() {
  u8g2_.setFont(text_size_ >= 2 ? u8g2_font_10x20_tf : u8g2_font_6x10_tf);
}

void Sh1106Display::setContrast(uint8_t value) {
  if (!present_) return;
  u8g2_.setContrast(value);
}

void Sh1106Display::setInverted(bool inverted) {
  inverted_ = inverted;
  if (!present_) return;
  u8g2_.setDrawColor(1);
  u8g2_.sendBuffer();
}

void Sh1106Display::setFlip(bool flipped) {
  flipped_ = flipped;
  applyOrientation();
}

void Sh1106Display::display(bool force) {
  (void)force;
  if (!present_) return;
  u8g2_.sendBuffer();
  dirty_ = false;
}

void Sh1106Display::fillScreen(uint16_t color) {
  if (!present_) return;
  u8g2_.clearBuffer();
  if (white(color)) {
    u8g2_.drawBox(0, 0, kWidth, kHeight);
  }
  dirty_ = true;
}

void Sh1106Display::drawPixel(int32_t x, int32_t y, uint16_t color) {
  if (!present_) return;
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawPixel(x, y);
  dirty_ = true;
}

void Sh1106Display::drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t color) {
  if (!present_ || w <= 0) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawHLine(x, y, w);
  dirty_ = true;
}

void Sh1106Display::drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t color) {
  if (!present_ || h <= 0) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawVLine(x, y, h);
  dirty_ = true;
}

void Sh1106Display::drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color) {
  if (!present_) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawLine(x0, y0, x1, y1);
  dirty_ = true;
}

void Sh1106Display::drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
  if (!present_ || w <= 0 || h <= 0) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawFrame(x, y, w, h);
  dirty_ = true;
}

void Sh1106Display::fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
  if (!present_ || w <= 0 || h <= 0) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawBox(x, y, w, h);
  dirty_ = true;
}

void Sh1106Display::drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t radius, uint16_t color) {
  if (!present_ || w <= 0 || h <= 0) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawRFrame(x, y, w, h, radius > 0 ? radius : 1);
  dirty_ = true;
}

void Sh1106Display::fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t radius, uint16_t color) {
  if (!present_ || w <= 0 || h <= 0) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawRBox(x, y, w, h, radius > 0 ? radius : 1);
  dirty_ = true;
}

void Sh1106Display::fillCircle(int32_t x, int32_t y, int32_t r, uint16_t color) {
  if (!present_ || r <= 0) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawDisc(x, y, r);
  dirty_ = true;
}

void Sh1106Display::drawXBitmap(int32_t x, int32_t y, const uint8_t *bitmap, int32_t w, int32_t h, uint16_t color) {
  if (!present_) return;
  u8g2_.setDrawColor(white(color) ? 1 : 0);
  u8g2_.drawXBM(x, y, w, h, bitmap);
  dirty_ = true;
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
  (void)fg;
  (void)bg;
}

void Sh1106Display::setTextSize(uint8_t size) {
  text_size_ = size ? size : 1;
  applyFont();
}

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

size_t Sh1106Display::write(uint8_t value) {
  if (!present_) return 1;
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

  char glyph[2] = {static_cast<char>(value), '\0'};
  applyFont();
  u8g2_.setDrawColor(1);
  // U8g2 draws from the text baseline; our callers pass the top of the cell.
  u8g2_.drawStr(cursor_x_, static_cast<int16_t>(cursor_y_ + 7), glyph);
  cursor_x_ = static_cast<int16_t>(cursor_x_ + 6 * text_size_);
  dirty_ = true;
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
