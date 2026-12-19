#pragma once
#include "Game.h"

class SpaceGame : public Game {
public:
  const char* name() const override { return "SPACE"; }
  void begin(uint32_t now) override;
  void update(uint32_t now) override;
  void draw(U8G2& d) override;
  void onButton(Button b, ButtonEvent e) override;
  uint16_t score() const override { return score_; }
  bool over() const override { return dead_; }
  void restart(uint32_t now) override { begin(now); }

private:
  static constexpr uint8_t kEnemies = 6;
  static constexpr int kTop = 14;
  static constexpr int kFloor = 60;

  int16_t shipX = 58;
  int16_t bulletX = -1, bulletY = -1;
  int16_t enemyX[kEnemies];
  int16_t enemyY[kEnemies];
  bool enemyAlive[kEnemies];
  uint16_t score_ = 0;
  bool dead_ = false;
  uint32_t last = 0;
};
