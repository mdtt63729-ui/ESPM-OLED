#pragma once
#include <Arduino.h>
#include "../core/Types.h"

/**
 * Debounced 5-button input with click, long-press and auto-repeat.
 * Everything is polled from update(); nothing blocks.
 */
class ButtonManager {
public:
  using Callback = void (*)(Button, ButtonEvent);

  void begin(Callback callback);
  void update();

  bool isDown(Button b) const;

private:
  struct Key {
    uint8_t pin;
    bool rawHigh = true;
    bool stableHigh = true;
    bool longSent = false;
    bool repeatActive = false;
    uint32_t changedAt = 0;
    uint32_t pressedAt = 0;
    uint32_t nextRepeat = 0;
  };

  static constexpr uint8_t kCount = 5;
  Key keys[kCount];
  Callback callback_ = nullptr;

  void emit(Button b, ButtonEvent e);
};
