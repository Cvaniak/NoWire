#pragma once

#if defined(ARDUINO)
#include <pgmspace.h>
#else
#define PROGMEM
#endif

namespace nowire {

// Ultra-minimal fallback control page stored in flash PROGMEM
static const char kMinimalHtmlTemplate[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>%HOSTNAME% - NoWire</title>
<style>
body{font-family:-apple-system,BlinkMacSystemFont,Segoe UI,Roboto,sans-serif;max-width:540px;margin:30px auto;padding:0 15px;background:#121212;color:#e0e0e0;line-height:1.5}
.card{background:#1e1e1e;border-radius:10px;padding:20px;margin-bottom:20px;box-shadow:0 4px 10px rgba(0,0,0,0.5)}
h1{margin-top:0;font-size:22px;color:#fff}
h2{font-size:16px;color:#90caf9;margin-top:0}
table{width:100%;border-collapse:collapse;margin:10px 0}
td{padding:6px 0;border-bottom:1px solid #2d2d2d;font-size:14px}
td:first-child{color:#aaa}
.btn{display:inline-block;padding:10px 16px;margin:5px 4px 5px 0;background:#1976d2;color:#fff;border:none;border-radius:6px;font-size:14px;cursor:pointer;text-decoration:none;text-align:center}
.btn-warn{background:#f57c00}
.btn-danger{background:#d32f2f}
.btn-success{background:#388e3c}
.btn-dashboard{display:block;background:#7b1fa2;font-weight:bold;font-size:16px;margin:15px 0;padding:12px}
input[type=file]{margin:10px 0;display:block;color:#ccc}
</style>
</head>
<body>
<div class="card">
  <h1>%HOSTNAME%</h1>
  <a class="btn btn-dashboard" href="%DASHBOARD_URL%?ip=%IP%&host=%HOSTNAME%&ws=%WS_PORT%" target="_blank">🚀 Open Full Web Dashboard</a>
  <h2>Device Status</h2>
  <table>
    <tr><td>Chip / Model</td><td>%CHIP%</td></tr>
    <tr><td>IP Address</td><td>%IP%</td></tr>
    <tr><td>Uptime</td><td>%UPTIME%</td></tr>
    <tr><td>Free Heap</td><td>%HEAP% bytes</td></tr>
    <tr><td>Wi-Fi RSSI</td><td>%RSSI% dBm</td></tr>
    <tr><td>Wi-Fi Logging</td><td><strong>%WIFI_LOG%</strong></td></tr>
  </table>
</div>

<div class="card">
  <h2>Quick Actions</h2>
  <form action="/api/settings" method="POST" style="display:inline">
    <input type="hidden" name="wifi_logging" value="%TOGGLE_LOG_VAL%">
    <button type="submit" class="btn btn-warn">%TOGGLE_LOG_TXT%</button>
  </form>
  <form action="/api/reboot" method="POST" style="display:inline" onsubmit="return confirm('Reboot device now?')">
    <button type="submit" class="btn btn-danger">Reboot Device</button>
  </form>
  <form action="/api/reset-wifi" method="POST" style="display:inline" onsubmit="return confirm('Forget Wi-Fi and restart setup portal?')">
    <button type="submit" class="btn btn-danger">Forget Wi-Fi</button>
  </form>
</div>

<div class="card">
  <h2>Browser Firmware Update (.bin)</h2>
  <form method="POST" action="/api/update" enctype="multipart/form-data">
    <input type="file" name="firmware" accept=".bin" required>
    <button type="submit" class="btn btn-success" onclick="this.innerHTML='Flashing...';">Upload & Flash</button>
  </form>
</div>
</body>
</html>)rawliteral";

}  // namespace nowire
