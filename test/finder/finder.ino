// SH1106 / OLED wiring finder for a classic ESP32.
//
// The screen may be blank because the panel is not on the pins we assumed.
// This sketch tries a list of common I2C pin pairs, and if it finds an OLED it
// draws the pins and address it used ON the screen.
//
// No serial needed: the onboard LED (GPIO2) is steady ON when a panel answered
// and blinks slowly when nothing was found on any pair.

#include <Wire.h>
#include <cstring>
#include "PoomFont.h"

static const int LED_PIN = 2;

struct Pair { int sda; int scl; };
static const Pair kPairs[] = {
  {21, 22}, {22, 21},
  {4, 5},   {5, 4},
  {16, 17}, {17, 16},
  {25, 26}, {26, 25},
  {18, 19}, {19, 18},
  {32, 33}, {33, 32},
  {13, 14}, {14, 13},
};
static const uint8_t kPairCount = sizeof(kPairs) / sizeof(kPairs[0]);

static uint8_t addr = 0x3C;
static uint8_t fb[8 * 128];

static bool probe(uint8_t a) {
  Wire.beginTransmission(a);
  return Wire.endTransmission() == 0;
}

static void cmd(uint8_t v) {
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)0x00);
  Wire.write(v);
  Wire.endTransmission();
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
    cmd(0x02);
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
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  delay(500);
  Serial.println();
  Serial.println("=== OLED wiring finder ===");

  int foundPair = -1;
  for (uint8_t i = 0; i < kPairCount; i++) {
    Wire.end();
    Wire.begin(kPairs[i].sda, kPairs[i].scl, 100000);
    delay(30);
    Serial.printf("pair %d: SDA=%d SCL=%d -> ", i, kPairs[i].sda, kPairs[i].scl);
    bool hit = false;
    for (uint8_t a = 1; a < 127; a++) {
      if (probe(a)) {
        Serial.printf("0x%02X ", a);
        hit = true;
        if (a == 0x3C || a == 0x3D) { addr = a; foundPair = i; }
      }
    }
    Serial.println(hit ? "" : "nothing");
    if (foundPair >= 0) break;
  }

  if (foundPair < 0) {
    Serial.println("no OLED found on any pin pair");
    return;   // loop() blinks the LED slowly
  }

  Serial.printf("using SDA=%d SCL=%d address=0x%02X\n",
                kPairs[foundPair].sda, kPairs[foundPair].scl, addr);

  const uint8_t init[] = {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
                          0xAD, 0x8B, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0xCF,
                          0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF};
  for (uint8_t v : init) cmd(v);

  clearFb();
  rect(0, 0, 128, 64);
  text("OLED FOUND", 6, 6);
  char buf[24];
  snprintf(buf, sizeof(buf), "SDA %d SCL %d", kPairs[foundPair].sda, kPairs[foundPair].scl);
  text(buf, 6, 18);
  snprintf(buf, sizeof(buf), "ADDR 0x%02X", addr);
  text(buf, 6, 30);
  text("TELL ME THIS", 6, 46);
  flush();

  digitalWrite(LED_PIN, HIGH);   // steady on: panel answered
}

void loop() {
  static uint32_t last = 0;
  static bool on = false;
  if (millis() - last > 500) {
    last = millis();
    on = !on;
    digitalWrite(LED_PIN, on ? HIGH : LOW);   // slow blink: nothing found
  }
}
