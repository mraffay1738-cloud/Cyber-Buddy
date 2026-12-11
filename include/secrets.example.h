// Template for include/secrets.h.
// Copy this file to include/secrets.h and fill in your real values.
// secrets.h is listed in .gitignore, so it is never committed.

#ifndef SECRETS_H
#define SECRETS_H

// Your 2.4 GHz Wi-Fi network (the ESP32 cannot use 5 GHz).
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

// The laptop is found by its computer name on the network ("<name>.local"),
// so a new IP from the hotspot doesn't need a re-upload.
// Find the name with:  echo $env:COMPUTERNAME  (in PowerShell)
#define BACKEND_HOSTNAME "YOUR-COMPUTER-NAME"
#define BACKEND_PORT 8000

// Fallback if the name lookup fails: your laptop's IP (run ipconfig).
#define BACKEND_URL "http://192.168.x.x:8000/chat"

// Local mode: must match ROBOT_TOKEN in server/.env.
#define BACKEND_TOKEN "your-robot-token-here"

// ---------- Cloud mode (set CONNECTION_MODE to CONNECTION_CLOUD in config.h) ----------
// The online server's address, without https:// or a slash, e.g. "cyber-buddy.onrender.com".
// To test against the web server on your laptop: its IP, port 8000 and CLOUD_USE_TLS 0.
#define CLOUD_HOST "your-app.onrender.com"
#define CLOUD_PORT 443
#define CLOUD_USE_TLS 1
// The server's certificate is checked against include/server_ca.h (on by default).
// Only for debugging a certificate problem: #define CLOUD_VERIFY_CERT 0
// Must match DEVICE_ID and DEVICE_TOKEN on the server.
#define CLOUD_DEVICE_ID "cyber-buddy-01"
#define CLOUD_DEVICE_TOKEN "same-value-as-DEVICE_TOKEN-on-the-server"

#endif
