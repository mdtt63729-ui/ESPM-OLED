#include "PongGame.h"

void PongGame::begin(uint32_t now) {
  ballX = 64; ballY = 40;
  velX = 2.0f; velY = 1.4f;
  paddleX = 52;
  score_ = 0;
  misses = 0;
  last = now;
}

void PongGame::onButton(Button b, ButtonEvent e) {
  if (e != ButtonEvent::CLICK && e != ButtonEvent::REPEAT) return;
  if (b == Button::LEFT) paddleX -= 10;
  if (b == Button::RIGHT) paddleX += 10;
  if (paddleX < 0) paddleX = 0;
  if (paddleX > 108) paddleX = 108;
}

void PongGame::update(uint32_t now) {
  if (now - last < 30) return;
  last = now;

  ballX += velX;
  ballY += velY;

  if (ballX < 2) { ballX = 2; velX = -velX; }
  if (ballX > 124) { ballX = 124; velX = -velX; }
  if (ballY < kTop + 2) { ballY = kTop + 2; velY = -velY; }

  if (ballY >= kBottom - 4) {
    if (ballX >= paddleX && ballX <= paddleX + 20) {
      ballY = kBottom - 5;
      velY = -velY;
      score_++;
      if (velY > -2.6f) velY -= 0.15f;
    } else {
      misses++;
      ballX = 64; ballY = 30;
      velX = (random(0, 2) ? 2.0f : -2.0f);
      velY = 1.6f;
      if (misses >= 3) {
        score_ = 0;
        misses = 0;
      }
    }
  }
}

void PongGame::draw(U8G2& d) {
  d.drawFrame(0, kTop - 2, 128, kBottom - kTop + 4);
  d.drawDisc(static_cast<int>(ballX), static_cast<int>(ballY), 2);
  d.drawBox(paddleX, kBottom - 3, 20, 3);
  d.setFont(u8g2_font_5x8_tf);
  char buf[20];
  snprintf(buf, sizeof(buf), "SCORE %u  MISS %u", score_, misses);
  d.drawStr(2, 10, buf);
}
