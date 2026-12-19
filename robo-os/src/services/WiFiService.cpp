#include "WiFiService.h"

void WiFiService::begin() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, false);
}

void WiFiService::startScan() {
  if (scanRunning) return;
  WiFi.scanDelete();
  WiFi.scanNetworks(true, true);
  scanRunning = true;
  resultCount = 0;
}

void WiFiService::stopScan() {
  if (!scanRunning) return;
  WiFi.scanDelete();
  scanRunning = false;
}

void WiFiService::update() {
  if (!scanRunning) return;
  const int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  if (n < 0) {
    scanRunning = false;
    resultCount = 0;
    return;
  }
  resultCount = n > 12 ? 12 : n;
  for (int i = 0; i < resultCount; ++i) {
    entries[i].ssid = WiFi.SSID(i);
    if (entries[i].ssid.length() == 0) entries[i].ssid = "(hidden)";
    const uint8_t* bssid = WiFi.BSSID(i);
    for (int b = 0; b < 6; ++b) entries[i].bssid[b] = bssid ? bssid[b] : 0;
    entries[i].rssi = WiFi.RSSI(i);
    entries[i].channel = static_cast<uint8_t>(WiFi.channel(i));
    entries[i].security = static_cast<uint8_t>(WiFi.encryptionType(i));
  }
  scanRunning = false;
}

const WifiEntry* WiFiService::at(int i) const {
  if (i < 0 || i >= resultCount) return nullptr;
  return &entries[i];
}

const char* WiFiService::securityName(uint8_t security) {
  switch (security) {
    case WIFI_AUTH_OPEN: return "OPEN";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2E";
    case WIFI_AUTH_WPA3_PSK: return "WPA3";
    default: return "SEC";
  }
}
