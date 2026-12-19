#pragma once
#include <Arduino.h>
#include <Preferences.h>

struct RoboSettings {
  uint8_t brightness = 180;
  uint8_t animationSpeed = 1;   // 0 slow, 1 normal, 2 fast
  uint8_t clockFormat = 0;      // 0 = 24h, 1 = 12h
  uint16_t idleTimeoutSec = 60;
  uint16_t sleepTimeoutSec = 120;
  uint8_t orientation = 0;      // 0 normal, 1 flipped
};

class SettingsService {
public:
  void begin();
  RoboSettings& get() { return settings; }
  void save();
  void resetToDefaults();

private:
  Preferences prefs;
  RoboSettings settings;
};
