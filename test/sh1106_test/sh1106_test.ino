// Standalone SH1106 diagnostic for a classic ESP32.
// Flashes on its own (no Marauder code). Draws a border, a title and the I2C
// address it found, and prints an I2C scan to the serial port at 115200.

#include <Wire.h>
#include <cstring>
#include "PoomFont.h"

static uint8_t addr = 0x3C;
static uint8_t fb[8 * 128];

static void cmd(uint8_t v) {
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)0x00);
  Wire.write(v);
  Wire.endTransmission();
}

static bool probe(uint8_t a) {
  Wire.beginTransmission(a);
  return Wire.endTransmission() == 0;
}

static void clearFb() { memset(fb, 0, sizeof(fb)); }

static void px(int x, int y, bool on = true) {
  if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
  uint8_t &cell = fb[x + (y >> 3) * 128];
  const uint8_t mask = (uint8_t)(1U << (y & 7));
  if (on) cell |= mask; else cell &= (uint8_t)~mask;
}

static void rect(int x, int y, int w, int h) {
  for (int i = 0; i < w; i++) { px(x + i, y); px(x + i, y + h - 1); }
  for (int j = 0; j < h; j++) { px(x, y + j); px(x + w - 1, y + j); }
}

static void text(const char *s, int x, int y) {
  for (; *s; ++s) {
    const uint8_t c = (uint8_t)*s;
    for (int col = 0; col < 5; col++) {
      const uint8_t line = pgm_read_byte(font + c * 5 + col);
      for (int row = 0; row < 7; row++) {
        if (line & (1U << row)) px(x + col, y + row);
      }
    }
    x += 6;
  }
}

static void flush() {
  for (uint8_t page = 0; page < 8; page++) {
    cmd((uint8_t)(0xB0 | page));
    cmd(0x02);   // SH1106 visible window starts at column 2
    cmd(0x10);
    for (uint8_t chunk = 0; chunk < 8; chunk++) {
      Wire.beginTransmission(addr);
      Wire.write((uint8_t)0x40);
      Wire.write(fb + page * 128 + chunk * 16, 16);
      Wire.endTransmission();
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println();
  Serial.println("=== SH1106 diagnostic ===");

  Wire.begin(21, 22, 100000);
  Serial.println("I2C scan (SDA=21, SCL=22):");

  bool found = false;
  for (uint8_t a = 1; a < 127; a++) {
    if (probe(a)) {
      Serial.printf("  device at 0x%02X\n", a);
      if (a == 0x3C || a == 0x3D) { addr = a; found = true; }
    }
  }
  if (!found) Serial.println("  no device at 0x3C or 0x3D");
  Serial.printf("using address 0x%02X\n", addr);

  const uint8_t init[] = {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
                          0xAD, 0x8B, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0xCF,
                          0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF};
  for (uint8_t v : init) cmd(v);

  clearFb();
  rect(0, 0, 128, 64);
  text("SH1106 OK", 6, 6);
  char buf[12];
  snprintf(buf, sizeof(buf), "ADDR 0x%02X", addr);
  text(buf, 6, 18);
  text("IF YOU SEE THIS", 6, 32);
  text("PANEL IS FINE", 6, 44);
  flush();

  Serial.println("frame written");
  Serial.println("if the panel is still blank, the fault is wiring or contrast");
}

void loop() {
  // Slow blink of the bottom two pixels: proves the sketch is alive.
  static bool on = false;
  static uint32_t last = 0;
  if (millis() - last > 700) {
    last = millis();
    on = !on;
    for (int x = 40; x < 88; x++) { px(x, 58, on); px(x, 60, on); }
    flush();
  }
}
