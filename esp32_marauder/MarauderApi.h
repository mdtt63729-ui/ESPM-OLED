#pragma once

// Marauder Connect: versioned Wi-Fi API and the unified command router.
//
// One command schema serves both transports. The serial CLI keeps working as
// before; this layer adds a JSON request/response form of the same commands
// and serves it over HTTP when the radio is free.
//
// Radio note: a classic ESP32 has one 2.4 GHz radio. While a Wi-Fi scan,
// sniff or attack is running the radio is busy, so the API is paused and the
// server reports the device as radio-busy instead of pretending to work.

#include <Arduino.h>
#include <ArduinoJson.h>

#define MARAUDER_API_VERSION 1
#define MARAUDER_API_PORT 80
#define MARAUDER_API_PROTOCOL "marauder-connect"

// Default credentials. Both are changeable over POST /api/v1/config and are
// persisted in NVS. Nothing is exposed until begin() is called.
#define MARAUDER_API_DEFAULT_TOKEN "marauder"
#define MARAUDER_API_DEFAULT_SSID "Marauder"
#define MARAUDER_API_DEFAULT_PASS "marauder123"

enum class ApiWifiMode : uint8_t { AP = 0, STA = 1, AP_FALLBACK = 2 };

class CommandRouter {
 public:
  // Executes one JSON command document and returns a JSON response string.
  String execute(const String &request);

  // Builds the capability registry shared by every transport.
  void writeCapabilities(JsonArray &features) const;

 private:
  void writeDevice(JsonObject &data) const;
  void writeStatus(JsonObject &data) const;
  void writeTelemetry(JsonObject &data) const;
  void writeConfig(JsonObject &data) const;
  bool applyConfig(JsonObjectConst arguments, String &error);

  String respond(const String &request_id, const String &command,
                 bool success, const char *error_code,
                 const std::function<void(JsonObject &)> &fill);
};

class MarauderApi {
 public:
  bool begin();
  void stop();
  bool running() const { return running_; }
  const String &token() const { return token_; }

  // Call before starting a radio-heavy feature and after stopping it, so the
  // API never claims to be reachable while the radio is occupied.
  void pauseForRadio();
  void resumeAfterRadio();
  bool radioBusy() const { return radio_busy_; }

  ApiWifiMode mode() const { return mode_; }
  String ip() const;

 private:
  bool loadConfig();
  void saveConfig();
  void startAp();
  bool startSta();
  void registerRoutes();
  bool authorised(class AsyncWebServerRequest *request) const;

  bool running_ = false;
  bool radio_busy_ = false;
  ApiWifiMode mode_ = ApiWifiMode::AP_FALLBACK;
  String token_ = MARAUDER_API_DEFAULT_TOKEN;
  String ssid_ = MARAUDER_API_DEFAULT_SSID;
  String pass_ = MARAUDER_API_DEFAULT_PASS;
  String sta_ssid_;
  String sta_pass_;
  void *server_ = nullptr;  // AsyncWebServer*, allocated on first begin()
};

extern MarauderApi marauder_api;
extern CommandRouter command_router;

// Set by the sketch: current operating mode label, whether the OLED came up,
// and a hook into the existing serial CLI so both transports share one parser.
extern char marauder_mode_label[24];
extern bool marauder_display_ok;
extern void (*marauder_cli_hook)(const String &);
