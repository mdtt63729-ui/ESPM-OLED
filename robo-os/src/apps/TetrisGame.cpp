#include "TetrisGame.h"

namespace {
// 7 tetrominoes as 4x4 bitmaps, 4 rotations each.
const uint16_t kShapes[7][4] = {
    {0x0F00, 0x2222, 0x00F0, 0x4444},  // I
    {0x8E00, 0x6440, 0x0E20, 0x44C0},  // J
    {0x2E00, 0x4460, 0x0E80, 0xC440},  // L
    {0x6600, 0x6600, 0x6600, 0x6600},  // O
    {0x6C00, 0x4620, 0x06C0, 0x8C40},  // S
    {0xC600, 0x2640, 0x0C60, 0x4C80},  // Z
    {0x4E00, 0x4640, 0x0E40, 0x4C40},  // T
};
}

bool TetrisGame::shapeAt(uint8_t piece, int8_t rot, uint8_t dx, uint8_t dy) {
  if (piece > 6 || rot < 0 || rot > 3 || dx > 3 || dy > 3) return false;
  const uint16_t bits = kShapes[piece][rot];
  const uint8_t shift = static_cast<uint8_t>(15 - (dy * 4 + dx));
  return (bits >> shift) & 1;
}

void TetrisGame::begin(uint32_t now) {
  for (uint8_t y = 0; y < kRows; ++y)
    for (uint8_t x = 0; x < kCols; ++x) board[y][x] = 0;
  score_ = 0;
  dropMs = 600;
  lastDrop = now;
  spawn();
}

void TetrisGame::spawn() {
  piece = static_cast<uint8_t>(random(0, 7));
  pieceX = 2;
  pieceY = 0;
  rotation = 0;
  if (collides(pieceX, pieceY, rotation)) {
    begin(millis());
  }
}

bool TetrisGame::collides(int8_t x, int8_t y, int8_t rot) const {
  for (uint8_t dy = 0; dy < 4; ++dy) {
    for (uint8_t dx = 0; dx < 4; ++dx) {
      if (!shapeAt(piece, rot, dx, dy)) continue;
      const int16_t bx = x + dx;
      const int16_t by = y + dy;
      if (bx < 0 || bx >= kCols || by >= kRows) return true;
      if (by >= 0 && board[by][bx]) return true;
    }
  }
  return false;
}

void TetrisGame::lock() {
  for (uint8_t dy = 0; dy < 4; ++dy) {
    for (uint8_t dx = 0; dx < 4; ++dx) {
      if (!shapeAt(piece, rotation, dx, dy)) continue;
      const int16_t bx = pieceX + dx;
      const int16_t by = pieceY + dy;
      if (by >= 0 && by < kRows && bx >= 0 && bx < kCols) board[by][bx] = 1;
    }
  }
  clearLines();
  spawn();
}

void TetrisGame::clearLines() {
  for (int8_t y = kRows - 1; y >= 0; --y) {
    bool full = true;
    for (uint8_t x = 0; x < kCols; ++x) {
      if (!board[y][x]) { full = false; break; }
    }
    if (!full) continue;
    for (int8_t yy = y; yy > 0; --yy) {
      for (uint8_t x = 0; x < kCols; ++x) board[yy][x] = board[yy - 1][x];
    }
    for (uint8_t x = 0; x < kCols; ++x) board[0][x] = 0;
    score_ += 10;
    if (dropMs > 180) dropMs -= 20;
    ++y;
  }
}

void TetrisGame::onButton(Button b, ButtonEvent e) {
  if (e != ButtonEvent::CLICK && e != ButtonEvent::REPEAT) return;
  switch (b) {
    case Button::LEFT:
      if (!collides(pieceX - 1, pieceY, rotation)) pieceX--;
      break;
    case Button::RIGHT:
      if (!collides(pieceX + 1, pieceY, rotation)) pieceX++;
      break;
    case Button::UP: {
      const int8_t next = (rotation + 1) & 3;
      if (!collides(pieceX, pieceY, next)) rotation = next;
      break;
    }
    case Button::DOWN:
      if (!collides(pieceX, pieceY + 1, rotation)) pieceY++;
      else lock();
      break;
    default: break;
  }
}

void TetrisGame::update(uint32_t now) {
  if (now - lastDrop < dropMs) return;
  lastDrop = now;
  if (!collides(pieceX, pieceY + 1, rotation)) pieceY++;
  else lock();
}

void TetrisGame::draw(U8G2& d) {
  d.drawFrame(kX - 1, kY - 1, kCols * kCell + 2, kRows * kCell + 2);
  for (uint8_t y = 0; y < kRows; ++y) {
    for (uint8_t x = 0; x < kCols; ++x) {
      if (!board[y][x]) continue;
      d.drawBox(kX + x * kCell, kY + y * kCell, kCell - 1, kCell - 1);
    }
  }
  for (uint8_t dy = 0; dy < 4; ++dy) {
    for (uint8_t dx = 0; dx < 4; ++dx) {
      if (!shapeAt(piece, rotation, dx, dy)) continue;
      const int16_t bx = pieceX + dx;
      const int16_t by = pieceY + dy;
      if (by < 0) continue;
      d.drawBox(kX + bx * kCell, kY + by * kCell, kCell - 1, kCell - 1);
    }
  }
  d.setFont(u8g2_font_5x8_tf);
  char buf[12];
  snprintf(buf, sizeof(buf), "%u", score_);
  d.drawStr(70, 10, buf);
}
