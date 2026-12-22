#pragma once

#if defined(ARDUINO)
#include <pgmspace.h>
#else
#define PROGMEM
#endif

namespace nowire {

// Ultra-minimal fallback control page stored in flash PROGMEM
static const char kMinimalHtmlTemplate[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>%HOSTNAME% - NoWire</title>
<style>
:root{--bg-base:#0b0d11;--bg-surface:#12151c;--bg-elevated:#191d26;--border-subtle:#242936;--text-primary:#eef1f6;--text-muted:#7b8499;--accent:#3b82f6;--accent-hover:#2563eb;--success:#22c55e;--warning:#eab308;--error:#ef4444}
*{box-sizing:border-box}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;max-width:560px;margin:28px auto;padding:0 16px;background:var(--bg-base);color:var(--text-primary);font-size:14px;line-height:1.5}
.card{background:var(--bg-surface);border:1px solid var(--border-subtle);border-radius:10px;padding:20px;margin-bottom:16px}
h1{margin:0 0 12px;font-size:18px;font-weight:600;letter-spacing:-0.01em}
h2{margin:0 0 12px;font-size:13px;font-weight:600;text-transform:uppercase;letter-spacing:0.05em;color:var(--text-muted)}
table{width:100%;border-collapse:collapse}
td{padding:8px 0;border-bottom:1px solid var(--border-subtle);font-size:13px}
tr:last-child td{border-bottom:none}
td:first-child{color:var(--text-muted)}
td:last-child{text-align:right;font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
.btn{display:inline-block;padding:8px 14px;margin:4px 6px 4px 0;background:var(--accent);color:#fff;border:1px solid transparent;border-radius:6px;font-size:13px;font-weight:500;cursor:pointer;text-decoration:none;text-align:center}
.btn:hover{background:var(--accent-hover)}
.btn-dashboard{display:block;width:100%;padding:10px 14px;margin:0 0 16px}
.btn-warn{background:rgba(234,179,8,.12);border-color:rgba(234,179,8,.34);color:var(--warning)}
.btn-danger{background:rgba(239,68,68,.12);border-color:rgba(239,68,68,.34);color:var(--error)}
.btn-success{background:rgba(34,197,94,.12);border-color:rgba(34,197,94,.34);color:var(--success)}
input[type=file]{display:block;width:100%;margin:8px 0 12px;padding:10px;background:var(--bg-elevated);border:1px dashed var(--border-subtle);border-radius:6px;color:var(--text-muted);font-size:13px}
</style>
</head>
<body>
<div class="card">
  <h1>%HOSTNAME%</h1>
  <a class="btn btn-dashboard" href="%DASHBOARD_URL%?ip=%IP%&host=%HOSTNAME%&ws=%WS_PORT%" target="_blank">Open Full Web Dashboard</a>
  <h2>Device Status</h2>
  <table>
    <tr><td>Chip / Model</td><td>%CHIP%</td></tr>
    <tr><td>IP Address</td><td>%IP%</td></tr>
    <tr><td>Uptime</td><td>%UPTIME%</td></tr>
    <tr><td>Free Heap</td><td>%HEAP% B</td></tr>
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
    <button type="submit" class="btn btn-success" onclick="this.innerHTML='Flashing...';">Upload &amp; Flash</button>
  </form>
</div>
</body>
</html>)rawliteral";

}  // namespace nowire
