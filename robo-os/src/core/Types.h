#pragma once
#include <Arduino.h>

enum class Screen : uint8_t {
  BOOT, ROBOT_FACE, HOME, LAUNCHER, BLUETOOTH, BLE_DETAILS,
  WIFI, WIFI_DETAILS, GAMES, GAME, GAME_PAUSED, SETTINGS, SYSTEM_INFO
};

enum class Button : uint8_t { LEFT, RIGHT, UP, DOWN, OK };
enum class ButtonEvent : uint8_t { PRESSED, RELEASED, CLICK, LONG_PRESS, REPEAT };

enum class Emotion : uint8_t {
  NEUTRAL, HAPPY, LOVE, ANGRY, SAD, SLEEPY, SLEEPING, SURPRISED,
  CURIOUS, SHY, EXCITED, CONFUSED, BORED, CRYING, LAUGHING
};

enum class GameId : uint8_t { SNAKE, PONG, TETRIS, FLAPPY, SPACE };

struct Personality {
  uint8_t happiness = 60;
  uint8_t anger = 0;
  uint8_t curiosity = 50;
  uint8_t energy = 100;
  uint8_t affection = 40;
};
