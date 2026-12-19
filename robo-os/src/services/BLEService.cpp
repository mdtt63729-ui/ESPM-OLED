#include "BleScanner.h"

namespace {
class RoboAdvertisedCallbacks : public BLEAdvertisedDeviceCallbacks {
public:
  explicit RoboAdvertisedCallbacks(BleScanner* owner) : owner_(owner) {}
  void onResult(BLEAdvertisedDevice device) override {
    String name = device.haveName() ? String(device.getName().c_str()) : String("(unknown)");
    String addr = String(device.getAddress().toString().c_str());
    owner_->ingest(name, addr, device.getRSSI());
  }

private:
  BleScanner* owner_;
};

RoboAdvertisedCallbacks* callbacks = nullptr;
}

void BleScanner::begin() {
  BLEDevice::init("ROBO-OS");
  scanner = BLEDevice::getScan();
  scanner->setActiveScan(true);
  scanner->setInterval(100);
  scanner->setWindow(80);
  if (callbacks == nullptr) {
    callbacks = new RoboAdvertisedCallbacks(this);
  }
  scanner->setAdvertisedDeviceCallbacks(callbacks, true);
}

void BleScanner::ingest(const String& name, const String& address, int rssi) {
  for (int i = 0; i < foundCount; ++i) {
    if (entries[i].address == address) {
      entries[i].rssi = rssi;
      if (entries[i].name == "(unknown)" && name != "(unknown)") entries[i].name = name;
      return;
    }
  }
  if (foundCount >= 12) return;
  entries[foundCount].name = name;
  entries[foundCount].address = address;
  entries[foundCount].rssi = rssi;
  foundCount++;
}

void BleScanner::startScan() {
  if (scanRunning) return;
  foundCount = 0;
  scanRunning = true;
  scanStartedAt = millis();
  scanner->start(0, nullptr, false);
}

void BleScanner::stopScan() {
  if (!scanRunning) return;
  scanner->stop();
  scanRunning = false;
}

void BleScanner::update() {
  if (scanRunning && millis() - scanStartedAt > 10000UL) {
    stopScan();
  }
}

const BleEntry* BleScanner::at(int i) const {
  if (i < 0 || i >= foundCount) return nullptr;
  return &entries[i];
}
