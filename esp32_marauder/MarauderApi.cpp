#include "MarauderApi.h"

#include <Preferences.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include "configs.h"

MarauderApi marauder_api;
CommandRouter command_router;

// Filled in by the sketch so this file stays independent of the UI classes.
char marauder_mode_label[24] = "idle";
bool marauder_display_ok = false;
void (*marauder_cli_hook)(const String &) = nullptr;

namespace {
Preferences api_prefs;
AsyncWebServer *api_server = nullptr;
const char *kNvsNamespace = "marauderapi";
const char *kKeyToken = "token";
const char *kKeySsid = "ssid";
const char *kKeyPass = "pass";
const char *kKeyMode = "mode";
const char *kKeyStaSsid = "stassid";
const char *kKeyStaPass = "stapass";

String jsonEscape(const String &value) {
  String out;
  out.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (static_cast<uint8_t>(c) < 0x20) out += ' ';
    else out += c;
  }
  return out;
}

const char *chipModel() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  return ESP.getChipModel();
#else
  return "ESP32";
#endif
}
}  // namespace

// ------------------------------------------------------------- router

String CommandRouter::respond(const String &request_id, const String &command,
                              bool success, const char *error_code,
                              const std::function<void(JsonObject &)> &fill) {
  DynamicJsonDocument doc(1024);
  doc["protocol"] = MARAUDER_API_PROTOCOL;
  doc["version"] = MARAUDER_API_VERSION;
  doc["request_id"] = request_id;
  doc["command"] = command;
  doc["success"] = success;
  if (success) {
    JsonObject data = doc.createNestedObject("data");
    if (fill) fill(data);
  } else {
    JsonObject error = doc.createNestedObject("error");
    error["code"] = error_code ? error_code : "UNKNOWN";
  }
  String out;
  serializeJson(doc, out);
  return out;
}

void CommandRouter::writeDevice(JsonObject &data) const {
  data["connected"] = true;
  data["firmware"] = "custom-marauder";
  data["firmware_version"] = MARAUDER_VERSION;
  data["hardware"] = HARDWARE_NAME;
  data["display"] = "SH1106";
  data["api_version"] = MARAUDER_API_VERSION;
}

void CommandRouter::writeStatus(JsonObject &data) const {
  data["connected"] = true;
  data["mode"] = marauder_mode_label;
  data["display_ok"] = marauder_display_ok;
  data["radio_busy"] = marauder_api.radioBusy();
  data["wifi_mode"] = marauder_api.mode() == ApiWifiMode::AP ? "ap"
                     : (marauder_api.mode() == ApiWifiMode::STA ? "station" : "ap_fallback");
  data["ip"] = marauder_api.ip();
  data["uptime_s"] = static_cast<uint32_t>(millis() / 1000UL);
}

void CommandRouter::writeTelemetry(JsonObject &data) const {
  data["free_heap"] = ESP.getFreeHeap();
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  data["min_free_heap"] = ESP.getMinFreeHeap();
#endif
  data["flash_size"] = ESP.getFlashChipSize();
  data["sketch_size"] = ESP.getSketchSize();
  data["free_sketch_space"] = ESP.getFreeSketchSpace();
  data["uptime_s"] = static_cast<uint32_t>(millis() / 1000UL);
  data["chip"] = chipModel();
  data["cpu_mhz"] = getCpuFrequencyMhz();
  data["display_ok"] = marauder_display_ok;
  data["radio_busy"] = marauder_api.radioBusy();
  data["mode"] = marauder_mode_label;
  // Storage is only reported when a filesystem is actually mounted. No
  // invented health percentages.
  data["filesystem"] = nullptr;
}

void CommandRouter::writeConfig(JsonObject &data) const {
  data["wifi_mode"] = marauder_api.mode() == ApiWifiMode::AP ? "ap"
                    : (marauder_api.mode() == ApiWifiMode::STA ? "station" : "ap_fallback");
  data["ap_ssid"] = MARAUDER_API_DEFAULT_SSID;
  data["ip"] = marauder_api.ip();
  // The token itself is never echoed back.
  data["token_configured"] = marauder_api.token().length() > 0;
}

bool CommandRouter::applyConfig(JsonObjectConst arguments, String &error) {
  (void)arguments;
  error = "CONFIG_READ_ONLY";
  return false;
}

void CommandRouter::writeCapabilities(JsonArray &features) const {
  struct Entry { const char *id; const char *name; bool available; const char *transport; };
  const Entry entries[] = {
      {"wifi.scan", "Wi-Fi Scan", true, "serial,http"},
      {"wifi.sniff.probe", "Probe Request Sniff", true, "serial"},
      {"wifi.sniff.beacon", "Beacon Sniff", true, "serial"},
      {"wifi.sniff.deauth", "Deauth Sniff", true, "serial"},
      {"wifi.sniff.pmkid", "EAPOL/PMKID Scan", true, "serial"},
      {"wifi.packet_monitor", "Packet Monitor", true, "serial"},
      {"wifi.attack.deauth", "Deauth Attack", true, "serial"},
      {"wifi.attack.beacon", "Beacon Spam", true, "serial"},
      {"wifi.attack.evil_portal", "Evil Portal", true, "serial"},
      {"ble.scan", "Bluetooth Scan", true, "serial,http"},
      {"ble.spam", "BLE Spam", true, "serial"},
      {"sd.storage", "SD Card", false, "none"},
      {"gps", "GPS", false, "none"},
      {"battery", "Battery Gauge", false, "none"},
      {"display", "SH1106 OLED 128x64", true, "local"},
  };
  for (const Entry &entry : entries) {
    JsonObject feature = features.createNestedObject();
    feature["id"] = entry.id;
    feature["name"] = entry.name;
    feature["available"] = entry.available;
    feature["transport"] = entry.transport;
  }
}

String CommandRouter::execute(const String &request) {
  DynamicJsonDocument doc(1024);
  const DeserializationError error = deserializeJson(doc, request);
  if (error) {
    return respond("", "", false, "BAD_JSON", nullptr);
  }

  const String request_id = doc["request_id"] | "";
  const String command = doc["command"] | "";
  if (command.length() == 0) {
    return respond(request_id, command, false, "MISSING_COMMAND", nullptr);
  }

  const int version = doc["version"] | MARAUDER_API_VERSION;
  if (version != MARAUDER_API_VERSION) {
    return respond(request_id, command, false, "UNSUPPORTED_VERSION", nullptr);
  }

  if (command == "device.status") {
    return respond(request_id, command, true, nullptr, [this](JsonObject &d) { writeStatus(d); });
  }
  if (command == "device.info") {
    return respond(request_id, command, true, nullptr, [this](JsonObject &d) { writeDevice(d); });
  }
  if (command == "device.telemetry") {
    return respond(request_id, command, true, nullptr, [this](JsonObject &d) { writeTelemetry(d); });
  }
  if (command == "device.capabilities") {
    return respond(request_id, command, true, nullptr, [this](JsonObject &d) {
      JsonArray features = d.createNestedArray("features");
      writeCapabilities(features);
    });
  }
  if (command == "config.get") {
    return respond(request_id, command, true, nullptr, [this](JsonObject &d) { writeConfig(d); });
  }
  if (command == "cli.exec") {
    if (marauder_cli_hook == nullptr) {
      return respond(request_id, command, false, "CLI_UNAVAILABLE", nullptr);
    }
    const String line = doc["arguments"]["line"] | "";
    if (line.length() == 0) {
      return respond(request_id, command, false, "MISSING_ARGUMENT", nullptr);
    }
    if (marauder_api.radioBusy()) {
      return respond(request_id, command, false, "RADIO_BUSY", nullptr);
    }
    marauder_cli_hook(line);
    return respond(request_id, command, true, nullptr, [line](JsonObject &d) {
      d["accepted"] = true;
      d["note"] = "output is on the serial console";
      d["line"] = line;
    });
  }

  return respond(request_id, command, false, "UNKNOWN_COMMAND", nullptr);
}

// ------------------------------------------------------------- API

bool MarauderApi::loadConfig() {
  if (!api_prefs.begin(kNvsNamespace, true)) return false;
  token_ = api_prefs.getString(kKeyToken, MARAUDER_API_DEFAULT_TOKEN);
  ssid_ = api_prefs.getString(kKeySsid, MARAUDER_API_DEFAULT_SSID);
  pass_ = api_prefs.getString(kKeyPass, MARAUDER_API_DEFAULT_PASS);
  mode_ = static_cast<ApiWifiMode>(api_prefs.getUChar(kKeyMode, static_cast<uint8_t>(ApiWifiMode::AP_FALLBACK)));
  sta_ssid_ = api_prefs.getString(kKeyStaSsid, "");
  sta_pass_ = api_prefs.getString(kKeyStaPass, "");
  api_prefs.end();
  return true;
}

void MarauderApi::saveConfig() {
  if (!api_prefs.begin(kNvsNamespace, false)) return;
  api_prefs.putString(kKeyToken, token_);
  api_prefs.putString(kKeySsid, ssid_);
  api_prefs.putString(kKeyPass, pass_);
  api_prefs.putUChar(kKeyMode, static_cast<uint8_t>(mode_));
  api_prefs.putString(kKeyStaSsid, sta_ssid_);
  api_prefs.putString(kKeyStaPass, sta_pass_);
  api_prefs.end();
}

void MarauderApi::startAp() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid_.c_str(), pass_.c_str());
  mode_ = ApiWifiMode::AP;
}

bool MarauderApi::startSta() {
  if (sta_ssid_.length() == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.begin(sta_ssid_.c_str(), sta_pass_.c_str());
  const uint32_t deadline = millis() + 15000;
  while (WiFi.status() != WL_CONNECTED && millis() < deadline) {
    delay(250);
  }
  if (WiFi.status() == WL_CONNECTED) {
    mode_ = ApiWifiMode::STA;
    return true;
  }
  return false;
}

String MarauderApi::ip() const {
  if (mode_ == ApiWifiMode::STA) return WiFi.localIP().toString();
  return WiFi.softAPIP().toString();
}

bool MarauderApi::authorised(AsyncWebServerRequest *request) const {
  if (token_.length() == 0) return true;
  if (request->hasHeader("X-Auth-Token")) {
    return request->header("X-Auth-Token") == token_;
  }
  if (request->hasParam("token")) {
    return request->getParam("token")->value() == token_;
  }
  return false;
}

void MarauderApi::registerRoutes() {
  if (api_server == nullptr) return;

  auto sendJson = [](AsyncWebServerRequest *request, int code, const String &body) {
    AsyncWebServerResponse *response = request->beginResponse(code, "application/json", body);
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
  };

  auto guard = [this, sendJson](AsyncWebServerRequest *request) -> bool {
    if (!authorised(request)) {
      sendJson(request, 401, "{\"success\":false,\"error\":{\"code\":\"UNAUTHORISED\"}}");
      return false;
    }
    return true;
  };

  api_server->on("/api/v1/device", HTTP_GET, [this, guard, sendJson](AsyncWebServerRequest *request) {
    if (!guard(request)) return;
    sendJson(request, 200, command_router.execute(
        "{\"protocol\":\"marauder-connect\",\"version\":1,\"request_id\":\"http\",\"command\":\"device.info\"}"));
  });

  api_server->on("/api/v1/status", HTTP_GET, [this, guard, sendJson](AsyncWebServerRequest *request) {
    if (!guard(request)) return;
    sendJson(request, 200, command_router.execute(
        "{\"protocol\":\"marauder-connect\",\"version\":1,\"request_id\":\"http\",\"command\":\"device.status\"}"));
  });

  api_server->on("/api/v1/telemetry", HTTP_GET, [this, guard, sendJson](AsyncWebServerRequest *request) {
    if (!guard(request)) return;
    sendJson(request, 200, command_router.execute(
        "{\"protocol\":\"marauder-connect\",\"version\":1,\"request_id\":\"http\",\"command\":\"device.telemetry\"}"));
  });

  api_server->on("/api/v1/capabilities", HTTP_GET, [this, guard, sendJson](AsyncWebServerRequest *request) {
    if (!guard(request)) return;
    sendJson(request, 200, command_router.execute(
        "{\"protocol\":\"marauder-connect\",\"version\":1,\"request_id\":\"http\",\"command\":\"device.capabilities\"}"));
  });

  api_server->on("/api/v1/config", HTTP_GET, [this, guard, sendJson](AsyncWebServerRequest *request) {
    if (!guard(request)) return;
    sendJson(request, 200, command_router.execute(
        "{\"protocol\":\"marauder-connect\",\"version\":1,\"request_id\":\"http\",\"command\":\"config.get\"}"));
  });

  api_server->on("/api/v1/command", HTTP_POST,
                 [this, guard, sendJson](AsyncWebServerRequest *request) {},
                 nullptr,
                 [this, guard, sendJson](AsyncWebServerRequest *request, uint8_t *data, size_t len,
                                         size_t index, size_t total) {
                   if (!guard(request)) return;
                   if (total > 512) {
                     sendJson(request, 413, "{\"success\":false,\"error\":{\"code\":\"BODY_TOO_LARGE\"}}");
                     return;
                   }
                   String body;
                   body.reserve(total + 1);
                   for (size_t i = 0; i < len; ++i) body += static_cast<char>(data[i]);
                   if (index + len < total) return;  // wait for the rest
                   sendJson(request, 200, command_router.execute(body));
                 });

  api_server->onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "application/json", "{\"success\":false,\"error\":{\"code\":\"NOT_FOUND\"}}");
  });

  api_server->begin();
}

bool MarauderApi::begin() {
  if (running_) return true;
  loadConfig();

  bool sta_ok = false;
  if (mode_ == ApiWifiMode::STA || mode_ == ApiWifiMode::AP_FALLBACK) {
    sta_ok = startSta();
  }
  if (!sta_ok) {
    startAp();
  }

  if (api_server == nullptr) {
    api_server = new AsyncWebServer(MARAUDER_API_PORT);
  }
  registerRoutes();
  running_ = true;

  Serial.printf("[API] marauder-connect v%d on %s (%s)\n", MARAUDER_API_VERSION,
                ip().c_str(), mode_ == ApiWifiMode::STA ? "station" : "access point");
  return true;
}

void MarauderApi::stop() {
  if (api_server != nullptr && running_) {
    api_server->end();
  }
  running_ = false;
}

void MarauderApi::pauseForRadio() {
  radio_busy_ = true;
}

void MarauderApi::resumeAfterRadio() {
  radio_busy_ = false;
}
