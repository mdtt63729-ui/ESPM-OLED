#pragma once
#include "Game.h"

class PongGame : public Game {
public:
  const char* name() const override { return "PONG"; }
  void begin(uint32_t now) override;
  void update(uint32_t now) override;
  void draw(U8G2& d) override;
  void onButton(Button b, ButtonEvent e) override;
  uint16_t score() const override { return score_; }
  void restart(uint32_t now) override { begin(now); }

private:
  static constexpr int kTop = 16;
  static constexpr int kBottom = 62;
  float ballX = 64, ballY = 40, velX = 2.0f, velY = 1.4f;
  int16_t paddleX = 52;
  uint8_t score_ = 0;
  uint8_t misses = 0;
  uint32_t last = 0;
};
