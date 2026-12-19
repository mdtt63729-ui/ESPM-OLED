#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include "../core/Types.h"

/**
 * Every game runs its own non-blocking update loop. The OS calls update()
 * and draw() at the frame rate; no game may call delay().
 */
class Game {
public:
  virtual ~Game() {}
  virtual const char* name() const = 0;
  virtual void begin(uint32_t now) = 0;
  virtual void update(uint32_t now) = 0;
  virtual void draw(U8G2& d) = 0;
  virtual void onButton(Button b, ButtonEvent e) = 0;
  virtual uint16_t score() const { return 0; }
  virtual bool over() const { return false; }
  virtual void restart(uint32_t now) = 0;
};
