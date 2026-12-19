#pragma once
#include "Game.h"

class SnakeGame : public Game {
public:
  const char* name() const override { return "SNAKE"; }
  void begin(uint32_t now) override;
  void update(uint32_t now) override;
  void draw(U8G2& d) override;
  void onButton(Button b, ButtonEvent e) override;
  uint16_t score() const override { return score_; }
  bool over() const override { return dead_; }
  void restart(uint32_t now) override { begin(now); }

private:
  static constexpr uint8_t kCols = 16;
  static constexpr uint8_t kRows = 8;
  static constexpr uint8_t kCellW = 8;
  static constexpr uint8_t kCellH = 6;
  static constexpr int kTop = 14;
  static constexpr uint8_t kMaxLen = 48;

  uint8_t bodyX[kMaxLen];
  uint8_t bodyY[kMaxLen];
  uint8_t length = 3;
  int8_t dirX = 1, dirY = 0;
  uint8_t foodX = 0, foodY = 0;
  uint16_t score_ = 0;
  bool dead_ = false;
  uint32_t lastStep = 0;
  uint16_t stepMs = 220;

  void placeFood();
  bool occupied(uint8_t x, uint8_t y) const;
};
