#pragma once
#include <Arduino.h>
#include <WiFi.h>

struct WifiEntry {
  String ssid;
  uint8_t bssid[6];
  int32_t rssi;
  uint8_t channel;
  uint8_t security;
};

class WiFiService {
public:
  void begin();
  void startScan();
  void stopScan();
  void update();

  bool scanning() const { return scanRunning; }
  int count() const { return resultCount; }
  const WifiEntry* at(int i) const;

  static const char* securityName(uint8_t security);

private:
  bool scanRunning = false;
  int resultCount = 0;
  WifiEntry entries[12];
};
