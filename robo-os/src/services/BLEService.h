#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

struct BleEntry {
  String name;
  String address;
  int32_t rssi;
};

class BleScanner {
public:
  void begin();
  void startScan();
  void stopScan();
  void update();

  bool scanning() const { return scanRunning; }
  int count() const { return foundCount; }
  const BleEntry* at(int i) const;

  void ingest(const String& name, const String& address, int rssi);

private:
  BLEScan* scanner = nullptr;
  bool scanRunning = false;
  int foundCount = 0;
  BleEntry entries[12];
  uint32_t scanStartedAt = 0;
};
