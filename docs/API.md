# NoWire — Complete API & Protocol Reference

This document provides the full, in-depth API reference, data structures, transport protocols, and REST endpoint specifications for the **NoWire** library.

---

## Table of Contents

1. [Architecture & Data Structures](#1-architecture--data-structures)
   - [`nowire::StaticConfig`](#nowirestaticconfig)
   - [`nowire::PersistedSettings`](#nowirepersistedsettings)
   - [`nowire::SystemInfo`](#nowiresysteminfo)
   - [`nowire::LogLevel`](#nowireloglevel)
2. [C++ API Reference](#2-c-api-reference)
   - [`nowire::NoWire` (Main Engine Facade)](#nowirenowire-facade)
   - [`Log` / `nowire::Logger` (Extended Logging & Plotting)](#log--nowirelogger)
   - [`nowire::CommandRegistry`](#nowirecommandregistry)
   - [`nowire::hal::Platform`](#nowirehalplatform)
   - [`nowire::hal::Storage`](#nowirehalstorage)
3. [Transport Protocols & CLI Usage](#3-transport-protocols--cli-usage)
   - [Telnet (Port 23)](#telnet-port-23)
   - [WebSockets (Port 81)](#websockets-port-81)
4. [Dual-Tier Web Dashboards](#4-dual-tier-web-dashboards)
   - [Minimal Flash UI (`http://<ip>/`)](#minimal-flash-ui)
   - [Rich SPA Dashboard (`web/index.html`)](#rich-spa-dashboard)
5. [OTA Firmware Update Channels](#5-ota-firmware-update-channels)
6. [REST API Reference (`/api/*`)](#6-rest-api-reference)

---

## 1. Architecture & Data Structures

### `nowire::StaticConfig`
Defined in `nowire/config.hpp`. Developer-supplied defaults passed to `NoWire.begin(config)`.

```cpp
struct TransportFlags {
    bool serial = true;     // Hardware Serial
    bool telnet = true;     // Port 23 built-in TCP server
    bool websocket = true;  // Port 81 WebSocketsServer
};

struct StaticConfig {
    const char* default_hostname = "esp-device";
    const char* firmware_version = "0.1.0";
    const char* dashboard_url = "https://cvaniak.github.io/NoWire/";
    uint16_t http_port = 80;
    uint16_t telnet_port = 23;
    uint16_t websocket_port = 81;
    uint16_t ota_port = 3232;
    uint16_t portal_timeout_sec = 180;
    uint32_t reconnect_interval_ms = 10000;
    uint8_t max_reconnect_attempts = 6;
    TransportFlags transports{};
    LogLevel default_log_level = LogLevel::kInfo;
};
```

---

### `nowire::PersistedSettings`
Defined in `nowire/config.hpp`. Stored in Non-Volatile Storage (NVS / `Preferences`) and preserved across power cycles:

```cpp
struct PersistedSettings {
    char ssid[33] = {0};               // Active Wi-Fi SSID
    char password[65] = {0};           // Wi-Fi password
    char hostname[33] = "esp-device";  // Device hostname
    char ota_password[33] = {0};       // Optional authentication password (empty = open)
    bool wifi_logging_enabled = true;  // Enables network logging on boot
    LogLevel log_level = LogLevel::kInfo;
};
```

---

### `nowire::SystemInfo`
Populated by `nowire::hal::Platform::fillSystemInfo(info)` and returned by `GET /api/info`:

```cpp
struct SystemInfo {
    const char* chip_model;         // e.g. "ESP32", "ESP32-S3", "ESP8266"
    const char* sdk_version;        // IDF version or ESP8266 core version
    const char* firmware_version;   // From StaticConfig
    const char* hostname;           // From PersistedSettings
    uint32_t cpu_freq_mhz;          // e.g. 240
    uint32_t free_heap_bytes;       // Available RAM in bytes
    uint32_t flash_size_bytes;      // Physical flash size in bytes
    uint64_t uptime_ms;             // Milliseconds since boot
    int8_t wifi_rssi_dbm;           // Wi-Fi signal strength
    char ip_address[16];            // e.g. "192.168.100.36"
    char mac_address[18];           // e.g. "AA:BB:CC:DD:EE:FF"
    bool wifi_logging_enabled;
    bool ota_password_set;
};
```

---

### `nowire::LogLevel`
```cpp
enum class LogLevel : uint8_t {
    kNone  = 0,  // Silence all logs
    kError = 1,  // Only Log.error()
    kWarn  = 2,  // error + warn
    kInfo  = 3,  // error + warn + info (Default)
    kDebug = 4   // All logs including debug
};

// String conversion utilities:
const char* logLevelToString(LogLevel level);
LogLevel logLevelFromString(const char* str);
```

---

## 2. C++ API Reference

### `nowire::NoWire` (Facade)

The global `nowire::NoWire` instance (`include/NoWire.h`) controls the library lifecycle.

```cpp
#include <NoWire.h>

// Initialize library, NVS storage, Wi-Fi, services, and sinks
void NoWire.begin(const StaticConfig& config = StaticConfig{});

// Service background tasks (network reconnect, Telnet, WebSockets, HTTP, OTA)
void NoWire.loop();

// Access the logger
Logger& NoWire.log();

// Access command registry
CommandRegistry& NoWire.commands();

// Access read-only persisted settings
const PersistedSettings& NoWire.settings();

// Schedule an asynchronous restart after delay_ms milliseconds
void NoWire.scheduleReboot(uint32_t delay_ms = 500);

// Erase saved Wi-Fi credentials from NVS and restart into Setup AP portal
void NoWire.factoryResetWifi();

// Manually trigger the captive portal AP
void NoWire.startConfigPortal();

// Check if currently connected to a Wi-Fi network
bool NoWire.isWifiConnected() const;

// Get the local IP address string (e.g. "192.168.100.36")
const char* NoWire.ipAddress() const;
```

---

### `Log` / `nowire::Logger`

Accessed via `nowire::NoWire.log()` or the shorthand macro `Log`. Inherits from Arduino's `Print`.

```cpp
// 1. Standard Arduino Print interface (drop-in replacement for Serial)
size_t Log.print(const char* str);
size_t Log.println(const char* str);
size_t Log.printf(const char* fmt, ...);

// 2. Level-tagged logging (formatted as: "[<LEVEL>] [<UPTIME_MS>] Message\n")
void Log.debug(const char* fmt, ...);
void Log.info(const char* fmt, ...);
void Log.warn(const char* fmt, ...);
void Log.error(const char* fmt, ...);

// 3. Structured real-time plotting (formatted as: "@plot:{"t":1234,"k":"name","v":42.5}\n")
void Log.plot(const char* series_name, float value);
void Log.plot(const char* series_name, int32_t value);

// 4. Runtime filter level
void Log.setLevel(LogLevel level);
LogLevel Log.level() const;

// 5. Network logging toggle (suppresses Telnet & WebSocket sinks; keeps Serial active)
void Log.setWifiLoggingEnabled(bool enabled);
bool Log.isWifiLoggingEnabled() const;

// 6. Serial toggle
void Log.setSerialEnabled(bool enabled);
bool Log.isSerialEnabled() const;
```

---

### `nowire::CommandRegistry`

Allows registering custom text commands accessible across HTTP REST API, WebSocket frames, and Telnet lines.

```cpp
struct CommandResponse {
    bool ok = true;
    char message[128] = "OK";

    static CommandResponse success(const char* msg = "OK");
    static CommandResponse error(const char* msg);
};

using CommandHandler = std::function<CommandResponse(const char* cmd, const char* args)>;
```

#### Registration Methods:
```cpp
// Register a named command (case-insensitive name, human description, and callback)
bool NoWire.commands().onCommand(const char* name, const char* description, CommandHandler handler);

// Register a command with typed parameter schema (and optional category for UI grouping)
bool NoWire.commands().onCommand(const char* name, const char* description,
                                 std::initializer_list<CommandParam> params,
                                 CommandHandler handler);
bool NoWire.commands().onCommand(const char* name, const char* description, const char* category,
                                 std::initializer_list<CommandParam> params,
                                 CommandHandler handler);

// Parameter helpers (CommandParam::string, integer, number, boolean, choice)
// Chainable modifiers: .withDefault("..."), .optional(), .withMin(v), .withMax(v), .withRange(min, max)
NoWire.commands().onCommand(
    "SPEED", "Set target motor speed", "Motion",
    {CommandParam::number("speed", "Target RPM").withDefault("50").withRange(-500.0f, 500.0f)},
    [](const char*, const char* args) { return CommandResponse::success(args); });

// Register a fallback handler for unrecognized commands (e.g. raw G-Code)
void NoWire.commands().onFallback(CommandHandler fallback_handler);

// Dispatch a command line manually
CommandResponse NoWire.commands().dispatchLine(const char* raw_line);

// Inspect registered commands
const CommandEntry* NoWire.commands().entries() const;
size_t NoWire.commands().count() const;
```

---

### `nowire::hal::Platform`

Direct access to hardware attributes abstracted across ESP32 families and ESP8266:

```cpp
#include "nowire/hal/platform.hpp"

// Chip and runtime info
static const char* hal::Platform::getChipModel();      // "ESP32", "ESP32-S3", "ESP32-C3", "ESP8266"
static const char* hal::Platform::getSdkVersion();      // IDF or Arduino core version
static uint32_t    hal::Platform::getCpuFreqMhz();     // CPU frequency in MHz (e.g. 240, 160, 80)
static uint32_t    hal::Platform::getFreeHeapBytes();   // Free RAM in bytes
static uint32_t    hal::Platform::getFlashSizeBytes();  // Physical flash size in bytes
static uint64_t    hal::Platform::getUptimeMs();        // Milliseconds since boot
static void        hal::Platform::getMacAddress(char* buf, size_t max_len);
static void        hal::Platform::restartChip();        // Immediate hardware restart
static void        hal::Platform::fillSystemInfo(SystemInfo& info);
```

---

### `nowire::hal::Storage`

Underlying NVS interface:

```cpp
#include "nowire/hal/storage.hpp"

static bool hal::Storage::init();
static bool hal::Storage::loadSettings(const StaticConfig& defaults, PersistedSettings& out);
static bool hal::Storage::saveSettings(const PersistedSettings& in);
static bool hal::Storage::clearWifiCredentials();
static bool hal::Storage::clearAll();
```

---

## 3. Transport Protocols & CLI Usage

### Telnet (Port 23)
* Implemented via built-in `<WiFiServer.h>`.
* Connect with standard tools:
  ```bash
  nc 192.168.100.36 23
  # or
  telnet 192.168.100.36 23
  ```
* **Interactive CLI:** Type any registered command (`STATUS`, `PING`, `REBOOT`) and receive immediate line-based replies:
  ```text
  === Connected to NoWire Telnet Console ===
  > STATUS
  [OK] Heap: 224512 B, RSSI: -52 dBm, IP: 192.168.100.36
  >
  ```

### WebSockets (Port 81)
* High-speed bidirectional streaming.
* Connect via CLI using `websocat`:
  ```bash
  websocat ws://192.168.100.36:81
  ```
* Send command text frames (e.g. `PING`) to receive JSON responses:
  ```json
  {"ok": true, "message": "PONG"}
  ```
* Plotter lines are streamed as:
  ```text
  @plot:{"t":1234,"k":"speed","v":42.50}
  ```

---

## 4. Dual-Tier Web Dashboards

### Minimal Flash UI
Served directly on `http://<device-ip>/`.
* Embedded in `PROGMEM` (consumes 0 bytes of RAM).
* Provides chip telemetry, action buttons (reboot, forget Wi-Fi, toggle logging), and a standalone `.bin` firmware upload form.
* Redirects to the rich dashboard with query parameters:
  `https://cvaniak.github.io/NoWire/?ip=192.168.100.36&host=my-device&ws=81`

### Rich SPA Dashboard (`web/index.html`)
Can be deployed to GitHub Pages or opened locally in any browser.
* **Auto-Discovery:** Automatically connects if URL parameters (`?ip=...`) are present.
* **Subnet Scanner:** Scans `/24` subnet (`192.168.100.1-254`) via background fetch probes to find NoWire devices.
* **Live Log Viewer:** Color-coded logs with filter dropdown (All, Debug, Info, Warn, Error).
* **Canvas Plotter:** Real-time multi-series graphing for `@plot` telemetry.
* **Method Browser, Parameters & Favorites:** Searchable, categorized browser for registered commands with `localStorage`-persisted pinned favorites, dynamically generated parameter forms (with defaults and validation), and per-method execution feedback.
* **Drag-and-Drop OTA:** Drag any compiled `.bin` file into the window to flash with a live progress bar.

---

## 5. OTA Firmware Update Channels

1. **PlatformIO CLI (`ArduinoOTA` on port 3232):**
   ```bash
   pio run -e ota -t upload --upload-port 192.168.100.36
   ```
2. **Browser Drag-and-Drop (`POST /api/update` via `<Update.h>`):**
   Select or drop `.bin` file in the web dashboard. Uploads directly into the inactive flash OTA partition.

---

## 6. REST API Reference

All endpoints return `Access-Control-Allow-Origin: *` headers for CORS compatibility.

### `GET /api/info`
Returns device status, hardware stats, and registered commands list.

**Example Request:**
```bash
curl http://192.168.100.36/api/info
```

**Response Payload:**
```json
{
  "chip_model": "ESP32",
  "sdk_version": "v4.4.7",
  "firmware_version": "0.1.0",
  "hostname": "firebeetle-plotter",
  "cpu_freq_mhz": 240,
  "free_heap": 224512,
  "flash_size": 4194304,
  "uptime_ms": 145020,
  "rssi": -52,
  "ip": "192.168.100.36",
  "mac": "CC:DB:A7:XX:XX:XX",
  "wifi_logging": true,
  "ota_auth": false,
  "commands": [
    { "name": "REBOOT", "desc": "Reboots the device", "category": "System", "params": [] },
    { "name": "STATUS", "desc": "Prints system status", "category": "System", "params": [] },
    {
      "name": "LOGLEVEL",
      "desc": "Set or query log verbosity level",
      "category": "System",
      "params": [
        {
          "name": "level",
          "type": "enum",
          "required": false,
          "default": "INFO",
          "desc": "Log verbosity (leave empty to query)",
          "options": ["NONE", "ERROR", "WARN", "INFO", "DEBUG"]
        }
      ]
    }
  ]
}
```

---

### `POST /api/settings`
Updates persistent settings in NVS.

| Parameter | Type | Description |
| :--- | :--- | :--- |
| `hostname` | `string` | New persistent device hostname |
| `wifi_logging` | `string` | `"1"` / `"true"` to enable; `"0"` / `"false"` to disable |
| `ota_password` | `string` | New OTA & API password (empty string removes password) |

**Example Request:**
```bash
curl -X POST http://192.168.100.36/api/settings \
  -H "Accept: application/json" \
  -d "hostname=firebeetle-plotter&wifi_logging=1&ota_password="
```

---

### `POST /api/cmd`
Dispatches a command line to the `CommandRegistry`.

| Parameter | Type | Description |
| :--- | :--- | :--- |
| `cmd` (or raw body) | `string` | Command and optional arguments |

**Example Request:**
```bash
curl -X POST http://192.168.100.36/api/cmd -d "cmd=STATUS"
```

**Response:**
```json
{ "ok": true, "message": "Heap: 224512 B, RSSI: -52 dBm, IP: 192.168.100.36" }
```

---

### `POST /api/reboot`
Schedules an immediate restart of the chip (in 500 ms).

```bash
curl -X POST http://192.168.100.36/api/reboot
```

---

### `POST /api/reset-wifi`
Erases saved Wi-Fi credentials from NVS and reboots into Setup AP mode.

```bash
curl -X POST http://192.168.100.36/api/reset-wifi
```

---

### `POST /api/update`
Multipart file upload of firmware binary (`.bin`).

```bash
curl -F "firmware=@.pio/build/esp32/firmware.bin" http://192.168.100.36/api/update
```
