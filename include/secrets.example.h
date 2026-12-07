// Template for include/secrets.h.
// Copy this file to include/secrets.h and fill in your real values.
// secrets.h is listed in .gitignore, so it is never committed.

#ifndef SECRETS_H
#define SECRETS_H

// Your 2.4 GHz Wi-Fi network (the ESP32 cannot use 5 GHz).
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

// Your laptop's local IP address (run ipconfig) and the backend port.
#define BACKEND_URL "http://192.168.x.x:8000/chat"

// Must match ROBOT_TOKEN in server/.env.
#define BACKEND_TOKEN "your-robot-token-here"

#endif
