#include "SpaceGame.h"

void SpaceGame::begin(uint32_t now) {
  shipX = 58;
  bulletX = -1; bulletY = -1;
  score_ = 0;
  dead_ = false;
  last = now;
  for (uint8_t i = 0; i < kEnemies; ++i) {
    enemyX[i] = 8 + (i % 4) * 30;
    enemyY[i] = kTop + 2 + (i / 4) * 12;
    enemyAlive[i] = true;
  }
}

void SpaceGame::onButton(Button b, ButtonEvent e) {
  if (e != ButtonEvent::CLICK && e != ButtonEvent::REPEAT) return;
  if (b == Button::LEFT) shipX -= 8;
  if (b == Button::RIGHT) shipX += 8;
  if (shipX < 2) shipX = 2;
  if (shipX > 114) shipX = 114;
  if (b == Button::OK && bulletY < 0) {
    bulletX = shipX + 5;
    bulletY = kFloor - 8;
  }
}

void SpaceGame::update(uint32_t now) {
  if (dead_ || now - last < 40) return;
  last = now;

  if (bulletY >= 0) {
    bulletY -= 5;
    if (bulletY < kTop) bulletY = -1;
  }

  static uint8_t tick = 0;
  tick++;
  const int16_t step = (tick % 6 == 0) ? 1 : 0;
  for (uint8_t i = 0; i < kEnemies; ++i) {
    if (!enemyAlive[i]) continue;
    enemyY[i] += step;
    if (enemyY[i] > kFloor - 2) {
      dead_ = true;
      return;
    }
    if (bulletY >= 0 && bulletX >= enemyX[i] && bulletX <= enemyX[i] + 10 &&
        bulletY <= enemyY[i] + 4 && bulletY >= enemyY[i]) {
      enemyAlive[i] = false;
      bulletY = -1;
      score_ += 5;
    }
  }

  bool anyAlive = false;
  for (uint8_t i = 0; i < kEnemies; ++i) anyAlive |= enemyAlive[i];
  if (!anyAlive) {
    for (uint8_t i = 0; i < kEnemies; ++i) {
      enemyX[i] = 8 + (i % 4) * 30;
      enemyY[i] = kTop + 2;
      enemyAlive[i] = true;
    }
  }
}

void SpaceGame::draw(U8G2& d) {
  d.drawHLine(0, kFloor + 2, 128);
  d.drawTriangle(shipX, kFloor - 6, shipX + 5, kFloor, shipX + 10, kFloor - 6);
  if (bulletY >= 0) d.drawVLine(bulletX, bulletY, 4);
  for (uint8_t i = 0; i < kEnemies; ++i) {
    if (!enemyAlive[i]) continue;
    d.drawFrame(enemyX[i], enemyY[i], 10, 5);
  }
  d.setFont(u8g2_font_5x8_tf);
  char buf[12];
  snprintf(buf, sizeof(buf), "%u", score_);
  d.drawStr(112, 10, buf);
  if (dead_) {
    d.drawBox(24, 26, 80, 16);
    d.setDrawColor(0);
    d.drawStr(38, 37, "GAME OVER");
    d.setDrawColor(1);
  }
}
