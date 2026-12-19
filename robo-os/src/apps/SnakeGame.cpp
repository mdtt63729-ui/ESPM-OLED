#include "SnakeGame.h"

void SnakeGame::begin(uint32_t now) {
  length = 3;
  dirX = 1; dirY = 0;
  score_ = 0;
  dead_ = false;
  stepMs = 220;
  lastStep = now;
  for (uint8_t i = 0; i < length; ++i) {
    bodyX[i] = 4 - i;
    bodyY[i] = 4;
  }
  placeFood();
}

bool SnakeGame::occupied(uint8_t x, uint8_t y) const {
  for (uint8_t i = 0; i < length; ++i) {
    if (bodyX[i] == x && bodyY[i] == y) return true;
  }
  return false;
}

void SnakeGame::placeFood() {
  for (uint8_t tries = 0; tries < 100; ++tries) {
    const uint8_t x = random(0, kCols);
    const uint8_t y = random(0, kRows);
    if (!occupied(x, y)) {
      foodX = x;
      foodY = y;
      return;
    }
  }
}

void SnakeGame::onButton(Button b, ButtonEvent e) {
  if (e != ButtonEvent::CLICK && e != ButtonEvent::REPEAT) return;
  switch (b) {
    case Button::LEFT: if (dirX != 1) { dirX = -1; dirY = 0; } break;
    case Button::RIGHT: if (dirX != -1) { dirX = 1; dirY = 0; } break;
    case Button::UP: if (dirY != 1) { dirX = 0; dirY = -1; } break;
    case Button::DOWN: if (dirY != -1) { dirX = 0; dirY = 1; } break;
    default: break;
  }
}

void SnakeGame::update(uint32_t now) {
  if (dead_ || now - lastStep < stepMs) return;
  lastStep = now;

  int16_t nx = bodyX[0] + dirX;
  int16_t ny = bodyY[0] + dirY;
  if (nx < 0) nx = kCols - 1;
  if (nx >= kCols) nx = 0;
  if (ny < 0) ny = kRows - 1;
  if (ny >= kRows) ny = 0;

  for (uint8_t i = 1; i < length; ++i) {
    if (bodyX[i] == nx && bodyY[i] == ny) {
      dead_ = true;
      return;
    }
  }

  const bool ate = (nx == foodX && ny == foodY);
  const uint8_t newLen = ate && length < kMaxLen ? length + 1 : length;
  for (uint8_t i = newLen - 1; i > 0; --i) {
    bodyX[i] = bodyX[i - 1];
    bodyY[i] = bodyY[i - 1];
  }
  bodyX[0] = static_cast<uint8_t>(nx);
  bodyY[0] = static_cast<uint8_t>(ny);
  length = newLen;

  if (ate) {
    score_++;
    if (stepMs > 90) stepMs -= 6;
    placeFood();
  }
}

void SnakeGame::draw(U8G2& d) {
  d.drawFrame(0, kTop - 2, kCols * kCellW, kRows * kCellH + 2);
  for (uint8_t i = 0; i < length; ++i) {
    d.drawBox(bodyX[i] * kCellW + 1, kTop + bodyY[i] * kCellH + 1,
              kCellW - 2, kCellH - 2);
  }
  d.drawDisc(foodX * kCellW + kCellW / 2, kTop + foodY * kCellH + kCellH / 2, 2);
  d.setFont(u8g2_font_5x8_tf);
  char buf[16];
  snprintf(buf, sizeof(buf), "%u", score_);
  d.drawStr(112, 9, buf);
  if (dead_) {
    d.drawBox(24, 26, 80, 16);
    d.setDrawColor(0);
    d.drawStr(34, 37, "GAME OVER");
    d.setDrawColor(1);
  }
}
