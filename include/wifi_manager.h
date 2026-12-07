#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

// Starts Wi-Fi and waits up to WIFI_CONNECT_TIMEOUT_MS for a connection.
// Returns true if connected. If not, updateWifi() keeps retrying.
bool initWifi();

// Call every loop(): reconnects in the background if Wi-Fi drops.
void updateWifi();

bool isWifiConnected();

#endif
