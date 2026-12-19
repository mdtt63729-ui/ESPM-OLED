#pragma once
#include "Game.h"

class FlappyGame : public Game {
public:
  const char* name() const override { return "FLAPPY"; }
  void begin(uint32_t now) override;
  void update(uint32_t now) override;
  void draw(U8G2& d) override;
  void onButton(Button b, ButtonEvent e) override;
  uint16_t score() const override { return score_; }
  bool over() const override { return dead_; }
  void restart(uint32_t now) override { begin(now); }

private:
  static constexpr int kTop = 14;
  static constexpr int kFloor = 62;
  float birdY = 34, velocity = 0;
  int16_t pipeX = 120;
  int16_t gapY = 30;
  uint16_t score_ = 0;
  bool dead_ = false;
  uint32_t last = 0;
};
