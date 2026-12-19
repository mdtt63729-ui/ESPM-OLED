#include "BLEService.h"

namespace {
class RoboAdvertisedCallbacks : public BLEAdvertisedDeviceCallbacks {
public:
  explicit RoboAdvertisedCallbacks(BLEService* owner) : owner_(owner) {}
  void onResult(BLEAdvertisedDevice device) override {
    String name = device.haveName() ? String(device.getName().c_str()) : String("(unknown)");
    String addr = String(device.getAddress().toString().c_str());
    owner_->ingest(name, addr, device.getRSSI());
  }

private:
  BLEService* owner_;
};

RoboAdvertisedCallbacks* callbacks = nullptr;
}

void BLEService::begin() {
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

void BLEService::ingest(const String& name, const String& address, int rssi) {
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

void BLEService::startScan() {
  if (scanRunning) return;
  foundCount = 0;
  scanRunning = true;
  scanStartedAt = millis();
  scanner->start(0, nullptr, false);
}

void BLEService::stopScan() {
  if (!scanRunning) return;
  scanner->stop();
  scanRunning = false;
}

void BLEService::update() {
  if (scanRunning && millis() - scanStartedAt > 10000UL) {
    stopScan();
  }
}

const BleEntry* BLEService::at(int i) const {
  if (i < 0 || i >= foundCount) return nullptr;
  return &entries[i];
}
