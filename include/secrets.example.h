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

// Must match ROBOT_TOKEN in server/.env.
#define BACKEND_TOKEN "your-robot-token-here"

#endif
