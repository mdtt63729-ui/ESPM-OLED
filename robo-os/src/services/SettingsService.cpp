#include "SettingsService.h"

void SettingsService::begin() {
  prefs.begin("robo", false);
  settings.brightness = prefs.getUChar("bright", 180);
  settings.animationSpeed = prefs.getUChar("anim", 1);
  settings.clockFormat = prefs.getUChar("clock", 0);
  settings.idleTimeoutSec = prefs.getUShort("idle", 60);
  settings.sleepTimeoutSec = prefs.getUShort("sleep", 120);
  settings.orientation = prefs.getUChar("orient", 0);
}

void SettingsService::save() {
  prefs.putUChar("bright", settings.brightness);
  prefs.putUChar("anim", settings.animationSpeed);
  prefs.putUChar("clock", settings.clockFormat);
  prefs.putUShort("idle", settings.idleTimeoutSec);
  prefs.putUShort("sleep", settings.sleepTimeoutSec);
  prefs.putUChar("orient", settings.orientation);
}

void SettingsService::resetToDefaults() {
  settings = RoboSettings();
  save();
}
