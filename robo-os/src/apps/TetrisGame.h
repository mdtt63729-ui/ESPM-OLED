#pragma once
#include "Game.h"

class TetrisGame : public Game {
public:
  const char* name() const override { return "TETRIS"; }
  void begin(uint32_t now) override;
  void update(uint32_t now) override;
  void draw(U8G2& d) override;
  void onButton(Button b, ButtonEvent e) override;
  uint16_t score() const override { return score_; }
  void restart(uint32_t now) override { begin(now); }

private:
  static constexpr uint8_t kCols = 8;
  static constexpr uint8_t kRows = 12;
  static constexpr uint8_t kCell = 7;
  static constexpr int kX = 4;
  static constexpr int kY = 14;

  uint8_t board[kRows][kCols];
  int8_t pieceX = 0, pieceY = 0, rotation = 0;
  uint8_t piece = 0;
  uint16_t score_ = 0;
  uint32_t lastDrop = 0;
  uint16_t dropMs = 600;

  void spawn();
  bool collides(int8_t x, int8_t y, int8_t rot) const;
  void lock();
  void clearLines();
  static bool shapeAt(uint8_t piece, int8_t rot, uint8_t dx, uint8_t dy);
};
