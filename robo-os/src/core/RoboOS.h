#pragma once
#include <Arduino.h>
#include "../core/Types.h"
#include "../display/DisplayDriver.h"
#include "../input/ButtonManager.h"
#include "../robot/RobotFace.h"
#include "../services/SettingsService.h"
#include "../services/WiFiService.h"
#include "../services/BLEService.h"
#include "../apps/Game.h"

class RoboOS {
public:
  void begin();
  void update();

private:
  DisplayDriver display;
  ButtonManager buttons;
  RobotFace face;
  SettingsService settings;
  WiFiService wifi;
  BLEService ble;

  Screen screen = Screen::BOOT;
  Screen previousScreen = Screen::ROBOT_FACE;

  uint32_t bootStartedAt = 0;
  uint32_t lastInput = 0;
  uint32_t lastRender = 0;
  uint32_t lastFrame = 0;

  uint8_t homePage = 0;
  uint8_t homeSelection = 0;
  uint8_t bleSelection = 0;
  uint8_t wifiSelection = 0;
  uint8_t gameSelection = 0;
  uint8_t settingsSelection = 0;

  Game* activeGame = nullptr;
  bool paused = false;
  bool dirty = true;

  static RoboOS* instance;
  static void buttonThunk(Button b, ButtonEvent e);

  void onButton(Button b, ButtonEvent e);
  void handleGlobal(Button b, ButtonEvent e, bool& consumed);
  void navigateBack();
  void goTo(Screen next);

  void render();
  void renderBoot();
  void renderHome();
  void renderBluetooth();
  void renderBleDetails();
  void renderWifi();
  void renderWifiDetails();
  void renderGames();
  void renderGame();
  void renderSettings();
  void renderSystem();

  void drawAppIcon(int x, int y, uint8_t id, bool selected);
  void drawSignalBars(int x, int y, int rssi);
  Game* gameAt(uint8_t index);
};
