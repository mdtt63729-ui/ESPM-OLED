#pragma once
#include <Arduino.h>
#include "../core/Types.h"
#include "../display/DisplayDriver.h"

/**
 * Animated robot face: 15 emotions, symmetric and asymmetric blinks, pupil
 * saccades, idle micro-movement, sleep and wake transitions, and a light
 * personality model that drifts with use.
 */
class RobotFace {
public:
  void begin();
  void update(uint32_t now, bool userActive);
  void draw(DisplayDriver& display);

  void react();
  void onNavigation();
  void onRapidInput();
  void setEmotion(Emotion e, uint32_t durationMs = 1800);
  Emotion emotion() const { return current; }
  const Personality& personality() const { return traits; }

  void setAnimationSpeed(uint8_t speed);   // 0 slow, 1 normal, 2 fast
  void setSleepTimeout(uint32_t ms) { sleepAfterMs = ms; }

private:
  Emotion current = Emotion::NEUTRAL;
  Emotion previous = Emotion::NEUTRAL;
  Personality traits;

  uint32_t emotionUntil = 0;
  uint32_t transitionUntil = 0;
  uint32_t lastBlink = 0;
  uint32_t nextBlink = 2500;
  uint32_t lastSaccade = 0;
  uint32_t lastActivity = 0;
  uint32_t lastPress = 0;
  uint32_t sleepAfterMs = 120000UL;
  uint32_t wakeUntil = 0;

  bool sleeping = false;
  bool asymmetricBlink = false;
  int8_t pupilX = 0;
  int8_t pupilY = 0;
  uint8_t blinkPhase = 0;      // 0 open, 1 closing, 2 closed, 3 opening
  uint8_t blinkTicks = 0;
  uint8_t rapidPresses = 0;
  uint8_t speed = 1;

  void drawEyes(U8G2& d, bool leftClosed, bool rightClosed);
  void drawMouth(U8G2& d);
  void drawTears(U8G2& d, uint32_t now);
  int eyeHeight() const;
  void drift();
};
