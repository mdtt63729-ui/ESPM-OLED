#include "ButtonManager.h"
#include "../../Pins.h"
#include "../../Config.h"

namespace {
const uint8_t kPins[5] = {RoboPins::BUTTON_LEFT, RoboPins::BUTTON_RIGHT,
                          RoboPins::BUTTON_UP, RoboPins::BUTTON_DOWN,
                          RoboPins::BUTTON_OK};
}

void ButtonManager::begin(Callback callback) {
  callback_ = callback;
  const uint32_t now = millis();
  for (uint8_t i = 0; i < kCount; ++i) {
    pinMode(kPins[i], INPUT_PULLUP);
    const bool v = digitalRead(kPins[i]);
    keys[i].pin = kPins[i];
    keys[i].rawHigh = v;
    keys[i].stableHigh = v;
    keys[i].changedAt = now;
    keys[i].pressedAt = 0;
    keys[i].nextRepeat = 0;
    keys[i].longSent = false;
    keys[i].repeatActive = false;
  }
}

void ButtonManager::emit(Button b, ButtonEvent e) {
  if (callback_) callback_(b, e);
}

bool ButtonManager::isDown(Button b) const {
  const uint8_t i = static_cast<uint8_t>(b);
  return i < kCount && !keys[i].stableHigh;
}

void ButtonManager::update() {
  const uint32_t now = millis();
  for (uint8_t i = 0; i < kCount; ++i) {
    Key &k = keys[i];
    const bool raw = digitalRead(k.pin);

    if (raw != k.rawHigh) {
      k.rawHigh = raw;
      k.changedAt = now;
    }

    if (now - k.changedAt >= ROBO_BUTTON_DEBOUNCE_MS && raw != k.stableHigh) {
      k.stableHigh = raw;
      if (!raw) {
        // pressed
        k.pressedAt = now;
        k.longSent = false;
        k.repeatActive = false;
        k.nextRepeat = now + ROBO_REPEAT_DELAY_MS;
        emit(static_cast<Button>(i), ButtonEvent::PRESSED);
      } else {
        // released
        emit(static_cast<Button>(i), ButtonEvent::RELEASED);
        if (!k.longSent) {
          emit(static_cast<Button>(i), ButtonEvent::CLICK);
        }
        k.repeatActive = false;
      }
    }

    if (!k.stableHigh) {
      // long press on OK only
      if (i == static_cast<uint8_t>(Button::OK) && !k.longSent &&
          now - k.pressedAt >= ROBO_OK_LONG_PRESS_MS) {
        k.longSent = true;
        emit(Button::OK, ButtonEvent::LONG_PRESS);
      }
      // auto repeat for navigation keys
      if (i != static_cast<uint8_t>(Button::OK) && !k.longSent &&
          now >= k.nextRepeat) {
        k.repeatActive = true;
        k.nextRepeat = now + ROBO_REPEAT_INTERVAL_MS;
        emit(static_cast<Button>(i), ButtonEvent::REPEAT);
      }
    }
  }
}
