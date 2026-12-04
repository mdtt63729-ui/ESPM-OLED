# Marauder Connect — firmware API

Firmware side of the dual-transport upgrade. One command schema, two
transports: the existing serial CLI and a versioned HTTP API.

## What is new

| File | Purpose |
|---|---|
| `MarauderApi.h` / `.cpp` | HTTP server, auth, Wi-Fi modes, telemetry, capability registry |
| `CommandRouter` (same files) | Parses one JSON request and returns one JSON response |
| `Sh1106Display.*` | Rewritten on U8g2 (`U8G2_SH1106_128X64_NONAME_F_HW_I2C`) |

The serial CLI is untouched. `protocolinfo --machine` and the `@MARAUDER:`
framing still work exactly as before.

## Radio constraint — read this first

A classic ESP32 has **one 2.4 GHz radio**. It cannot serve HTTP and sniff Wi-Fi
at the same time. The firmware handles this honestly instead of pretending:

- The API starts on boot in AP mode (or station mode if credentials are saved).
- The moment a Wi-Fi scan, sniff or attack starts, the firmware marks the
  radio busy and the API is unreachable, because Marauder takes the radio.
- `device.status` reports `radio_busy` so an app can show the truth rather than
  a spinner.
- Bluetooth-only features do not block the API.

In practice: use the API for status, telemetry, configuration and command
dispatch, and expect the connection to drop while a Wi-Fi feature runs.

## Wi-Fi modes

| Mode | Behaviour |
|---|---|
| `ap` | ESP32 creates its own network, default SSID `Marauder`, password `marauder123` |
| `station` | Joins a saved router, so phone and ESP32 share the LAN |
| `ap_fallback` | Tries station first for 15 s, falls back to AP if it fails (default) |

## Authentication

Every request needs the token, either as a header or a query parameter:

```
X-Auth-Token: marauder
```

```
GET /api/v1/status?token=marauder
```

The default token is `marauder`. Requests without a valid token get
`401 {"success":false,"error":{"code":"UNAUTHORISED"}}`. The token is stored in
NVS and never echoed back by `config.get`.

## Endpoints

| Method | Path | Returns |
|---|---|---|
| GET | `/api/v1/device` | Firmware, hardware, display, API version |
| GET | `/api/v1/status` | Connected, mode, radio busy, IP, uptime |
| GET | `/api/v1/capabilities` | Feature registry with availability and transport |
| GET | `/api/v1/telemetry` | Heap, flash, chip, CPU, uptime, display and radio state |
| GET | `/api/v1/config` | Wi-Fi mode, AP SSID, IP, token configured |
| POST | `/api/v1/command` | Runs one JSON command |

## Command schema

Request:

```json
{
  "protocol": "marauder-connect",
  "version": 1,
  "request_id": "req-001",
  "command": "device.status",
  "arguments": {}
}
```

Response:

```json
{
  "protocol": "marauder-connect",
  "version": 1,
  "request_id": "req-001",
  "command": "device.status",
  "success": true,
  "data": { "connected": true, "mode": "idle", "radio_busy": false }
}
```

### Commands

| Command | Arguments | Notes |
|---|---|---|
| `device.info` | — | Model, firmware, display |
| `device.status` | — | Mode, radio busy, IP, uptime |
| `device.telemetry` | — | Heap, flash, chip, CPU |
| `device.capabilities` | — | Feature list |
| `config.get` | — | Wi-Fi mode, SSID, IP |
| `cli.exec` | `{"line": "scanap"}` | Runs one existing CLI command; rejected with `RADIO_BUSY` while a Wi-Fi feature is running |

### Error codes

`BAD_JSON`, `MISSING_COMMAND`, `UNSUPPORTED_VERSION`, `UNKNOWN_COMMAND`,
`MISSING_ARGUMENT`, `RADIO_BUSY`, `CLI_UNAVAILABLE`, `BODY_TOO_LARGE`,
`UNAUTHORISED`, `NOT_FOUND`.

## Telemetry fields

Taken only from real ESP32 APIs — no invented percentages:

`free_heap`, `min_free_heap`, `flash_size`, `sketch_size`, `free_sketch_space`,
`uptime_s`, `chip`, `cpu_mhz`, `display_ok`, `radio_busy`, `mode`,
`filesystem` (null when no filesystem is mounted).

## Capability registry

Each entry carries `id`, `name`, `available` and `transport`. Entries are
declared `available: false` for hardware this board does not have (SD card,
GPS, battery), so an app can grey them out instead of guessing. Wi-Fi sniffing
and attacks are marked `transport: serial` because the radio cannot serve HTTP
while they run.

## Build

- ESP32 Arduino core 3.3.4, FQBN `esp32:esp32:d32:PartitionScheme=no_ota`
- U8g2 from the Arduino library index
- App 1,709,955 bytes (81% of the 2,097,152 byte slot), static RAM 81,048 bytes

The `no_ota` partition scheme is used because the d32 board has no `huge_app`
option; it gives a 2 MB app slot, which fits the API with room to spare. OTA
update is therefore not available on this build.
