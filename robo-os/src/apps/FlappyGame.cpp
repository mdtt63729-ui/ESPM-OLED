#include "FlappyGame.h"

void FlappyGame::begin(uint32_t now) {
  birdY = 34;
  velocity = 0;
  pipeX = 120;
  gapY = 26;
  score_ = 0;
  dead_ = false;
  last = now;
}

void FlappyGame::onButton(Button b, ButtonEvent e) {
  if (dead_) {
    if (e == ButtonEvent::CLICK && b == Button::OK) begin(millis());
    return;
  }
  if (e == ButtonEvent::CLICK && b == Button::OK) velocity = -2.6f;
}

void FlappyGame::update(uint32_t now) {
  if (dead_ || now - last < 33) return;
  last = now;

  velocity += 0.32f;
  if (velocity > 3.2f) velocity = 3.2f;
  birdY += velocity;

  if (birdY < kTop) { birdY = kTop; velocity = 0; }
  if (birdY > kFloor - 4) { dead_ = true; return; }

  pipeX -= 3;
  if (pipeX < -12) {
    pipeX = 128;
    gapY = static_cast<int16_t>(random(20, 46));
    score_++;
  }

  if (pipeX < 28 && pipeX + 12 > 20) {
    if (birdY < gapY || birdY > gapY + 18) dead_ = true;
  }
}

void FlappyGame::draw(U8G2& d) {
  d.drawHLine(0, kFloor, 128);
  d.drawBox(pipeX, kTop, 12, gapY - kTop);
  d.drawBox(pipeX, gapY + 18, 12, kFloor - gapY - 18);
  d.drawDisc(24, static_cast<int>(birdY), 3);
  d.setFont(u8g2_font_5x8_tf);
  char buf[12];
  snprintf(buf, sizeof(buf), "%u", score_);
  d.drawStr(112, 10, buf);
  if (dead_) {
    d.drawBox(24, 26, 80, 16);
    d.setDrawColor(0);
    d.drawStr(30, 37, "OK TO RETRY");
    d.setDrawColor(1);
  }
}
