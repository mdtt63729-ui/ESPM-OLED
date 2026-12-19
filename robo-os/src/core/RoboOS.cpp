#include "RoboOS.h"
#include "../../Config.h"
#include "../../Pins.h"
#include "../apps/SnakeGame.h"
#include "../apps/PongGame.h"
#include "../apps/TetrisGame.h"
#include "../apps/FlappyGame.h"
#include "../apps/SpaceGame.h"
#include <time.h>
#include <math.h>

RoboOS* RoboOS::instance = nullptr;

namespace {
SnakeGame snake;
PongGame pong;
TetrisGame tetris;
FlappyGame flappy;
SpaceGame space;
const char* const kAppNames[6] = {"Bluetooth", "Wi-Fi", "Games", "Settings", "System", "Face"};
const char* const kSettingsNames[6] = {"Brightness", "Anim speed", "Clock", "Idle timeout",
                                       "Orientation", "Reset"};
}

void RoboOS::buttonThunk(Button b, ButtonEvent e) {
  if (instance) instance->onButton(b, e);
}

void RoboOS::begin() {
  instance = this;
  randomSeed(esp_random());
  settings.begin();
  display.begin(settings.get().brightness);
  face.setAnimationSpeed(settings.get().animationSpeed);
  face.setSleepTimeout(static_cast<uint32_t>(settings.get().sleepTimeoutSec) * 1000UL);
  face.begin();
  buttons.begin(buttonThunk);
  wifi.begin();
  ble.begin();
  configTime(19800, 0, "pool.ntp.org", "time.google.com");

  bootStartedAt = millis();
  lastInput = bootStartedAt;
  screen = Screen::BOOT;
  dirty = true;
}

Game* RoboOS::gameAt(uint8_t index) {
  switch (index) {
    case 0: return &snake;
    case 1: return &pong;
    case 2: return &tetris;
    case 3: return &flappy;
    default: return &space;
  }
}

void RoboOS::goTo(Screen next) {
  if (next == screen) return;
  previousScreen = screen;
  screen = next;
  dirty = true;
}

void RoboOS::navigateBack() {
  switch (screen) {
    case Screen::HOME: goTo(Screen::ROBOT_FACE); break;
    case Screen::BLUETOOTH:
    case Screen::WIFI:
    case Screen::GAMES:
    case Screen::SETTINGS:
    case Screen::SYSTEM_INFO: goTo(Screen::HOME); break;
    case Screen::BLE_DETAILS: goTo(Screen::BLUETOOTH); break;
    case Screen::WIFI_DETAILS: goTo(Screen::WIFI); break;
    case Screen::GAME:
    case Screen::GAME_PAUSED:
      if (activeGame) activeGame = nullptr;
      goTo(Screen::GAMES);
      break;
    default: goTo(Screen::HOME); break;
  }
}

void RoboOS::handleGlobal(Button b, ButtonEvent e, bool& consumed) {
  consumed = false;
  if (e == ButtonEvent::LONG_PRESS && b == Button::OK) {
    if (screen == Screen::GAME || screen == Screen::GAME_PAUSED) {
      ble.stopScan();
      wifi.stopScan();
      navigateBack();
      consumed = true;
      return;
    }
    if (screen != Screen::ROBOT_FACE && screen != Screen::BOOT) {
      navigateBack();
      consumed = true;
      return;
    }
  }
  if (e == ButtonEvent::CLICK || e == ButtonEvent::REPEAT) {
    face.onNavigation();
  }
}

void RoboOS::onButton(Button b, ButtonEvent e) {
  lastInput = millis();
  face.onRapidInput();
  if (e == ButtonEvent::CLICK) face.react();

  bool consumed = false;
  handleGlobal(b, e, consumed);
  if (consumed) {
    dirty = true;
    return;
  }
  if (e != ButtonEvent::CLICK && e != ButtonEvent::REPEAT) {
    dirty = true;
    return;
  }
  const bool nav = (e == ButtonEvent::REPEAT);

  switch (screen) {
    case Screen::BOOT:
      if (b == Button::OK) goTo(Screen::ROBOT_FACE);
      break;

    case Screen::ROBOT_FACE:
      if (b == Button::OK) goTo(Screen::HOME);
      break;

    case Screen::HOME: {
      if (b == Button::LEFT) {
        if (homeSelection > 0) homeSelection--;
        else if (homePage > 0) { homePage--; homeSelection = 1; }
      } else if (b == Button::RIGHT) {
        if (homeSelection < 1) homeSelection++;
        else if (homePage < 2) { homePage++; homeSelection = 0; }
      } else if (b == Button::UP) {
        homePage = 0; homeSelection = 0;
      } else if (b == Button::DOWN) {
        goTo(Screen::ROBOT_FACE);
      } else if (b == Button::OK) {
        const uint8_t app = homePage * 2 + homeSelection;
        switch (app) {
          case 0: bleSelection = 0; goTo(Screen::BLUETOOTH); break;
          case 1: wifiSelection = 0; goTo(Screen::WIFI); break;
          case 2: goTo(Screen::GAMES); break;
          case 3: settingsSelection = 0; goTo(Screen::SETTINGS); break;
          default: goTo(Screen::SYSTEM_INFO); break;
        }
      }
      break;
    }

    case Screen::BLUETOOTH: {
      const int n = ble.count();
      if (b == Button::UP && bleSelection > 0) bleSelection--;
      else if (b == Button::DOWN && bleSelection + 1 < n) bleSelection++;
      else if (b == Button::OK) {
        if (ble.scanning()) { ble.stopScan(); }
        else if (n == 0) { ble.startScan(); bleSelection = 0; }
        else goTo(Screen::BLE_DETAILS);
      }
      (void)nav;
      break;
    }

    case Screen::WIFI: {
      const int n = wifi.count();
      if (b == Button::UP && wifiSelection > 0) wifiSelection--;
      else if (b == Button::DOWN && wifiSelection + 1 < n) wifiSelection++;
      else if (b == Button::OK) {
        if (wifi.scanning()) { wifi.stopScan(); }
        else if (n == 0) { wifi.startScan(); wifiSelection = 0; }
        else goTo(Screen::WIFI_DETAILS);
      }
      break;
    }

    case Screen::BLE_DETAILS:
    case Screen::WIFI_DETAILS:
      if (b == Button::OK) navigateBack();
      break;

    case Screen::GAMES:
      if (b == Button::UP && gameSelection > 0) gameSelection--;
      else if (b == Button::DOWN && gameSelection < 4) gameSelection++;
      else if (b == Button::OK) {
        activeGame = gameAt(gameSelection);
        if (activeGame) {
          activeGame->begin(millis());
          paused = false;
          goTo(Screen::GAME);
        }
      }
      break;

    case Screen::GAME:
      if (b == Button::OK && e == ButtonEvent::CLICK) {
        paused = true;
        goTo(Screen::GAME_PAUSED);
      } else if (activeGame) {
        activeGame->onButton(b, e);
      }
      break;

    case Screen::GAME_PAUSED:
      if (b == Button::OK) {
        paused = false;
        goTo(Screen::GAME);
      }
      break;

    case Screen::SETTINGS:
      if (b == Button::UP && settingsSelection > 0) settingsSelection--;
      else if (b == Button::DOWN && settingsSelection < 5) settingsSelection++;
      else if (b == Button::LEFT || b == Button::RIGHT) {
        const int8_t delta = (b == Button::RIGHT) ? 1 : -1;
        RoboSettings& s = settings.get();
        switch (settingsSelection) {
          case 0:
            s.brightness = static_cast<uint8_t>(constrain(s.brightness + delta * 20, 0, 255));
            display.setContrast(s.brightness);
            break;
          case 1:
            s.animationSpeed = static_cast<uint8_t>(constrain(s.animationSpeed + delta, 0, 2));
            face.setAnimationSpeed(s.animationSpeed);
            break;
          case 2:
            s.clockFormat = (s.clockFormat == 0) ? 1 : 0;
            break;
          case 3:
            s.idleTimeoutSec = static_cast<uint16_t>(constrain(s.idleTimeoutSec + delta * 15, 15, 300));
            break;
          case 4:
            s.orientation = (s.orientation == 0) ? 1 : 0;
            break;
          default:
            settings.resetToDefaults();
            display.setContrast(settings.get().brightness);
            break;
        }
        settings.save();
      }
      break;

    case Screen::SYSTEM_INFO:
      if (b == Button::OK) navigateBack();
      break;

    default:
      break;
  }
  dirty = true;
}

void RoboOS::update() {
  const uint32_t now = millis();
  buttons.update();
  wifi.update();
  ble.update();

  if (screen == Screen::BOOT && now - bootStartedAt > ROBO_BOOT_LOGO_MS + ROBO_BOOT_OPEN_MS) {
    goTo(Screen::ROBOT_FACE);
  }

  face.update(now, now - lastInput < 150);

  const uint32_t idleMs = static_cast<uint32_t>(settings.get().idleTimeoutSec) * 1000UL;
  if (screen == Screen::HOME && now - lastInput > idleMs) {
    goTo(Screen::ROBOT_FACE);
  }

  if (screen == Screen::GAME && activeGame && !paused) {
    activeGame->update(now);
    if (now - lastFrame >= ROBO_GAME_FRAME_MS) {
      lastFrame = now;
      display.clear();
      display.header(activeGame->name(), false);
      activeGame->draw(display.raw());
      display.present();
    }
    return;
  }

  const uint32_t interval = (screen == Screen::ROBOT_FACE) ? 50 : ROBO_FRAME_MS;
  if (dirty || now - lastRender >= interval) {
    render();
    lastRender = now;
    dirty = false;
  }
}

void RoboOS::drawSignalBars(int x, int y, int rssi) {
  U8G2& d = display.raw();
  int bars = 0;
  if (rssi > -55) bars = 4;
  else if (rssi > -67) bars = 3;
  else if (rssi > -78) bars = 2;
  else if (rssi > -90) bars = 1;
  for (int i = 0; i < 4; ++i) {
    const int h = 2 + i * 2;
    if (i < bars) d.drawBox(x + i * 3, y - h, 2, h);
    else d.drawFrame(x + i * 3, y - h, 2, h);
  }
}

void RoboOS::drawAppIcon(int x, int y, uint8_t id, bool selected) {
  U8G2& d = display.raw();
  if (selected) d.drawRFrame(x - 3, y - 3, 54, 42, 4);
  const int cx = x + 24;
  const int cy = y + 13;
  switch (id) {
    case 0:  // bluetooth
      d.drawLine(cx, cy - 10, cx, cy + 10);
      d.drawLine(cx, cy - 10, cx + 7, cy - 4);
      d.drawLine(cx + 7, cy - 4, cx - 6, cy + 6);
      d.drawLine(cx, cy + 10, cx + 7, cy + 4);
      d.drawLine(cx + 7, cy + 4, cx - 6, cy - 6);
      break;
    case 1:  // wifi
      d.drawCircle(cx, cy + 8, 16);
      d.drawCircle(cx, cy + 8, 10);
      d.drawDisc(cx, cy + 6, 2);
      break;
    case 2:  // gamepad
      d.drawRFrame(cx - 12, cy - 6, 24, 14, 4);
      d.drawLine(cx - 7, cy, cx - 3, cy);
      d.drawLine(cx - 5, cy - 2, cx - 5, cy + 2);
      d.drawDisc(cx + 6, cy - 1, 2);
      break;
    case 3:  // gear
      d.drawCircle(cx, cy, 9);
      d.drawCircle(cx, cy, 3);
      for (int a = 0; a < 8; ++a) {
        const float an = a * 0.785f;
        d.drawLine(cx + 9 * cos(an), cy + 9 * sin(an), cx + 12 * cos(an), cy + 12 * sin(an));
      }
      break;
    case 4:  // chip
      d.drawFrame(cx - 8, cy - 8, 16, 16);
      d.drawFrame(cx - 4, cy - 4, 8, 8);
      break;
    default:  // face
      d.drawCircle(cx - 5, cy - 2, 4);
      d.drawCircle(cx + 5, cy - 2, 4);
      d.drawLine(cx - 6, cy + 6, cx, cy + 9);
      d.drawLine(cx, cy + 9, cx + 6, cy + 6);
      break;
  }
}

void RoboOS::renderBoot() {
  U8G2& d = display.raw();
  const uint32_t elapsed = millis() - bootStartedAt;
  d.setFont(u8g2_font_7x14B_tf);
  display.centered("ROBO OS", 26);
  d.setFont(u8g2_font_5x8_tf);
  char buf[24];
  snprintf(buf, sizeof(buf), "v%s", ROBO_OS_VERSION);
  display.centered(buf, 40);

  if (elapsed > ROBO_BOOT_LOGO_MS) {
    const uint32_t t = elapsed - ROBO_BOOT_LOGO_MS;
    uint32_t openCalc = t * 30 / ROBO_BOOT_OPEN_MS;
    if (openCalc > 30) openCalc = 30;
    const int open = static_cast<int>(openCalc);
    d.drawRBox(24, 50 - open / 2, 30, open, 4);
    d.drawRBox(74, 50 - open / 2, 30, open, 4);
  }
  d.setFont(u8g2_font_6x10_tf);
}

void RoboOS::renderHome() {
  U8G2& d = display.raw();
  display.header("ROBO", true);
  const uint8_t first = homePage * 2;
  drawAppIcon(8, 18, first, homeSelection == 0);
  drawAppIcon(70, 18, first + 1, homeSelection == 1);
  d.setFont(u8g2_font_5x8_tf);
  d.drawStr(10, 60, kAppNames[first]);
  d.drawStr(72, 60, kAppNames[first + 1]);
  char page[8];
  snprintf(page, sizeof(page), "%u/3", homePage + 1);
  d.drawStr(110, 12, page);
  d.setFont(u8g2_font_6x10_tf);
}

void RoboOS::renderBluetooth() {
  U8G2& d = display.raw();
  display.header("BLUETOOTH", true);
  if (ble.scanning()) {
    d.drawStr(4, 26, "Scanning...");
  } else if (ble.count() == 0) {
    d.drawStr(4, 26, "OK: scan devices");
  } else {
    const int n = ble.count();
    const int visible = 4;
    int start = (bleSelection >= visible) ? bleSelection - visible + 1 : 0;
    for (int i = 0; i < visible && start + i < n; ++i) {
      const BleEntry* e = ble.at(start + i);
      if (!e) break;
      String name = e->name;
      if (name.length() > 13) name = name.substring(0, 13);
      char line[32];
      snprintf(line, sizeof(line), "%-13s %4d", name.c_str(), (int)e->rssi);
      display.listRow(start + i, 24 + i * 10, line, start + i == bleSelection);
    }
  }
  char foot[24];
  snprintf(foot, sizeof(foot), "%02d DEVICES", ble.count());
  display.footerHint(foot);
}

void RoboOS::renderBleDetails() {
  U8G2& d = display.raw();
  const BleEntry* e = ble.at(bleSelection);
  display.header("DEVICE", false);
  if (!e) { d.drawStr(4, 28, "No device"); return; }
  d.setFont(u8g2_font_5x8_tf);
  String name = e->name;
  if (name.length() > 20) name = name.substring(0, 20);
  d.drawStr(3, 24, name.c_str());
  d.drawStr(3, 36, e->address.c_str());
  char line[24];
  snprintf(line, sizeof(line), "RSSI %d dBm", (int)e->rssi);
  d.drawStr(3, 46, line);
  drawSignalBars(96, 46, e->rssi);
  d.setFont(u8g2_font_6x10_tf);
}

void RoboOS::renderWifi() {
  U8G2& d = display.raw();
  display.header("WI-FI", true);
  if (wifi.scanning()) {
    d.drawStr(4, 26, "Scanning...");
  } else if (wifi.count() == 0) {
    d.drawStr(4, 26, "OK: scan networks");
  } else {
    const int n = wifi.count();
    const int visible = 4;
    int start = (wifiSelection >= visible) ? wifiSelection - visible + 1 : 0;
    for (int i = 0; i < visible && start + i < n; ++i) {
      const WifiEntry* e = wifi.at(start + i);
      if (!e) break;
      String ssid = e->ssid;
      if (ssid.length() > 13) ssid = ssid.substring(0, 13);
      char line[32];
      snprintf(line, sizeof(line), "%-13s %4d", ssid.c_str(), (int)e->rssi);
      display.listRow(start + i, 24 + i * 10, line, start + i == wifiSelection);
    }
  }
  char foot[24];
  snprintf(foot, sizeof(foot), "%02d NETWORKS", wifi.count());
  display.footerHint(foot);
}

void RoboOS::renderWifiDetails() {
  U8G2& d = display.raw();
  const WifiEntry* e = wifi.at(wifiSelection);
  display.header("NETWORK", false);
  if (!e) { d.drawStr(4, 28, "No network"); return; }
  d.setFont(u8g2_font_5x8_tf);
  String ssid = e->ssid;
  if (ssid.length() > 20) ssid = ssid.substring(0, 20);
  d.drawStr(3, 24, ssid.c_str());
  char line[32];
  snprintf(line, sizeof(line), "%02X:%02X:%02X:%02X:%02X:%02X", e->bssid[0], e->bssid[1],
           e->bssid[2], e->bssid[3], e->bssid[4], e->bssid[5]);
  d.drawStr(3, 34, line);
  snprintf(line, sizeof(line), "CH %u  %s", e->channel, WiFiService::securityName(e->security));
  d.drawStr(3, 44, line);
  snprintf(line, sizeof(line), "RSSI %d", (int)e->rssi);
  d.drawStr(3, 54, line);
  drawSignalBars(96, 54, e->rssi);
  d.setFont(u8g2_font_6x10_tf);
}

void RoboOS::renderGames() {
  U8G2& d = display.raw();
  display.header("GAMES", true);
  const char* names[5] = {"Snake", "Pong", "Tetris", "Flappy", "Space"};
  for (int i = 0; i < 5; ++i) {
    display.listRow(i, 22 + i * 9, names[i], i == gameSelection);
  }
}

void RoboOS::renderGame() {
  U8G2& d = display.raw();
  display.header("GAME", false);
  if (!activeGame) { d.drawStr(4, 30, "No game"); return; }
  d.setFont(u8g2_font_7x14B_tf);
  display.centered(activeGame->name(), 34);
  d.setFont(u8g2_font_5x8_tf);
  display.centered("OK: pause   Hold OK: exit", 50);
  d.setFont(u8g2_font_6x10_tf);
}

void RoboOS::renderSettings() {
  U8G2& d = display.raw();
  display.header("SETTINGS", true);
  const RoboSettings& s = settings.get();
  char values[6][12];
  snprintf(values[0], sizeof(values[0]), "%u", s.brightness);
  snprintf(values[1], sizeof(values[1]), "%s", s.animationSpeed == 0 ? "Slow" : (s.animationSpeed == 1 ? "Normal" : "Fast"));
  snprintf(values[2], sizeof(values[2]), "%s", s.clockFormat == 0 ? "24h" : "12h");
  snprintf(values[3], sizeof(values[3]), "%us", s.idleTimeoutSec);
  snprintf(values[4], sizeof(values[4]), "%s", s.orientation == 0 ? "Normal" : "Flip");
  snprintf(values[5], sizeof(values[5]), "%s", "Hold");

  for (int i = 0; i < 6; ++i) {
    const int y = 21 + i * 8;
    char line[30];
    snprintf(line, sizeof(line), "%-13s %s", kSettingsNames[i], values[i]);
    if (i == settingsSelection) {
      d.drawBox(0, y - 7, 128, 9);
      d.setDrawColor(0);
      d.drawStr(2, y, line);
      d.setDrawColor(1);
    } else {
      d.drawStr(2, y, line);
    }
  }
}

void RoboOS::renderSystem() {
  U8G2& d = display.raw();
  display.header("ROBO SYSTEM", false);
  d.setFont(u8g2_font_5x8_tf);
  char line[32];
  const uint32_t up = millis() / 1000UL;
  snprintf(line, sizeof(line), "CPU: ESP32 %uMHz", (unsigned)getCpuFrequencyMhz());
  d.drawStr(3, 22, line);
  snprintf(line, sizeof(line), "RAM: %u KB FREE", (unsigned)(ESP.getFreeHeap() / 1024));
  d.drawStr(3, 31, line);
  snprintf(line, sizeof(line), "FLASH: %u MB", (unsigned)(ESP.getFlashChipSize() / 1048576));
  d.drawStr(3, 40, line);
  snprintf(line, sizeof(line), "UP: %02lu:%02lu:%02lu", (unsigned long)(up / 3600),
           (unsigned long)((up / 60) % 60), (unsigned long)(up % 60));
  d.drawStr(3, 49, line);
  d.drawStr(3, 58, "OLED: SH1106");
  d.drawStr(96, 58, "OK");
  d.setFont(u8g2_font_6x10_tf);
}

void RoboOS::render() {
  if (screen == Screen::ROBOT_FACE) {
    face.draw(display);
    return;
  }
  display.clear();
  switch (screen) {
    case Screen::BOOT: renderBoot(); break;
    case Screen::HOME: renderHome(); break;
    case Screen::BLUETOOTH: renderBluetooth(); break;
    case Screen::BLE_DETAILS: renderBleDetails(); break;
    case Screen::WIFI: renderWifi(); break;
    case Screen::WIFI_DETAILS: renderWifiDetails(); break;
    case Screen::GAMES: renderGames(); break;
    case Screen::GAME:
    case Screen::GAME_PAUSED: renderGame(); break;
    case Screen::SETTINGS: renderSettings(); break;
    case Screen::SYSTEM_INFO: renderSystem(); break;
    default: renderHome(); break;
  }
  display.present();
}
