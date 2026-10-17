# NoWire

[![CI](https://github.com/Cvaniak/NoWire/actions/workflows/ci.yml/badge.svg)](https://github.com/Cvaniak/NoWire/actions)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)

**NoWire** is a clean, modern C++17 wireless management, telemetry, and control library for **ESP32** (ESP32, S2, S3, C3, C6) and **ESP8266**. It replaces monolithic `#ifdef` spaghetti with modular, single-responsibility components and provides modern quality gates (`clang-format`, `clang-tidy`, native host unit tests).

> 📖 **Full Reference:** See [docs/API.md](docs/API.md) for the complete API reference, data structures, wire protocols, and REST API specification.

---

## Key Features

* 📶 **Non-Blocking Wi-Fi Management:** Connects using NVS credentials; non-blocking reconnect state machine falls back to captive portal (`WiFiManager`) if unreachable.
* ⚙️ **Captive Portal Controls:** Configure Hostname, OTA password, Wi-Fi logging on boot toggle, and reboot/reset routes in the AP setup portal.
* 🌐 **Dual-Tier Web Dashboards:**
  * **Minimal Flash UI (`http://<ip>/`):** Stored 100% in flash `PROGMEM` (0 RAM usage). Provides live stats, reboot, Wi-Fi logging toggle, and browser `.bin` updater.
  * **Rich SPA Dashboard (`web/index.html`):** Hosted on GitHub Pages (or opened locally). Auto-connects via URL params (`?ip=...`), subnet scanner (`192.168.100.x`), live log filters, real-time `<canvas>` telemetry plotter, dynamic command buttons, and drag-and-drop OTA.
* 📡 **Zero-Heap Structured Logging & Real-Time Plotting:**
  * Drop-in `Print` subclass (`Log.print`, `Log.println`, `Log.printf`).
  * Log levels: `Log.debug()`, `Log.info()`, `Log.warn()`, `Log.error()`.
  * Real-time plotting: `Log.plot("speed", 45.2f)` emits `@plot` telemetry automatically graphed on the web dashboard.
* 📟 **Dual Network Consoles:**
  * **Telnet (Port 23):** Built-in `<WiFiServer.h>` streaming. Connect via `nc <ip> 23` or `telnet <ip> 23`.
  * **WebSockets (Port 81):** Bidirectional streaming for browser and `websocat ws://<ip>:81`.
* ⚡ **Unified Command Dispatcher:** Register commands once (`nowire::NoWire.commands().onCommand(...)`); execute them across Telnet, WebSockets, and HTTP `POST /api/cmd`.
* 🔄 **Dual OTA Update Channels:** CLI flashing via `ArduinoOTA` on port 3232 + browser drag-and-drop `.bin` upload via `<Update.h>`.

---

## Quickstart

Add `NoWire` to your `platformio.ini`:

```ini
[env:esp32]
platform = espressif32
framework = arduino
board = esp32dev
lib_deps =
    https://github.com/Cvaniak/NoWire.git
```

In your `src/main.cpp`:

```cpp
#include <Arduino.h>
#include <NoWire.h>

void setup() {
    Serial.begin(115200);

    // 1. (Optional) Custom settings
    nowire::StaticConfig config;
    config.default_hostname = "my-esp-device";

    // 2. Register custom commands
    nowire::NoWire.commands().onCommand("PING", "Replies PONG",
        [](const char* cmd, const char* args) {
            return nowire::CommandResponse::success("PONG");
        });

    // 3. Start NoWire
    nowire::NoWire.begin(config);
}

void loop() {
    // Keep background services running
    nowire::NoWire.loop();

    // Stream live telemetry to the web plotter
    static uint32_t last_plot = 0;
    if (millis() - last_plot >= 100) {
        last_plot = millis();
        Log.plot("temperature", 24.5f);
    }
}
```

---

## Basic Functions Summary

### Lifecycle & Management (`nowire::NoWire`)
| Function | Description |
| :--- | :--- |
| `nowire::NoWire.begin(config)` | Initializes storage, Wi-Fi, portals, REST API, Telnet, WebSockets, and OTA. |
| `nowire::NoWire.loop()` | Handles background reconnects, client connections, and service events. Call in `loop()`. |
| `nowire::NoWire.scheduleReboot(ms)` | Asynchronously reboots the chip after `ms` milliseconds. |
| `nowire::NoWire.factoryResetWifi()` | Clears saved Wi-Fi credentials in NVS and restarts into setup AP mode. |
| `nowire::NoWire.startConfigPortal()`| Manually starts the setup captive portal. |
| `nowire::NoWire.isWifiConnected()` | Returns `true` if connected to Wi-Fi. |
| `nowire::NoWire.ipAddress()` | Returns the local IP address as a string (e.g. `"192.168.100.36"`). |

### Logging & Plotting (`Log`)
| Function | Description |
| :--- | :--- |
| `Log.print(...)` / `Log.println(...)` / `Log.printf(...)` | Standard Arduino `Print` drop-in replacement for `Serial`. |
| `Log.debug(...)` / `Log.info(...)` / `Log.warn(...)` / `Log.error(...)` | Tagged log lines with uptime timestamp: `[I] [12345] Message`. |
| `Log.plot("series", value)` | Real-time structured telemetry graphed on the web dashboard canvas. |
| `Log.setLevel(level)` | Sets log verbosity filter (`kNone`, `kError`, `kWarn`, `kInfo`, `kDebug`). |
| `Log.setWifiLoggingEnabled(bool)` | Enables/disables Telnet & WebSocket network logging on the fly. |

### Commands (`nowire::NoWire.commands()`)
| Function | Description |
| :--- | :--- |
| `commands().onCommand(name, desc, handler)` | Registers a named command with argument string and execution callback. |
| `commands().onFallback(handler)` | Registers a fallback callback for unmatched commands (e.g. raw G-Code). |

---

## Development & Quality Checks

Run local tasks using the included `Makefile`:

```bash
# Format C++ code using Google Style (4-space indent)
make fmt

# Run native host unit tests (Unity) without needing hardware
make test

# Run static analysis (clang-tidy and cppcheck)
make lint

# Compile default ESP32 target
make build

# Compile across all targets (ESP32, ESP32-S3, ESP32-C3, and ESP8266)
make build-all
```

---

## Documentation

For full details, see the dedicated documentation:
* 📘 [**Complete API & Protocol Reference (docs/API.md)**](docs/API.md): Full data structures, method signatures, REST endpoints with `curl` examples, and transport wire formats.

---

## License

MIT © [Cvaniak](https://github.com/Cvaniak)
