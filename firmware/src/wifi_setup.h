#ifndef WIFI_SETUP_H
#define WIFI_SETUP_H

#include <Arduino.h>

void loadPreferences();   // read all settings from flash
void wifiSetup();         // start Wi-Fi (non-blocking)
void wifiTick();          // call from loop()
void wifiReconnect();     // apply new SSID/password
bool wifiApActive();
String wifiStatusText();
String wifiDropsText();   // drops in the last 24 h, "" if none
String wifiDropReason();  // reason of the last of them in plain words
// serial test commands
void wifiDebugDrop();
void wifiDebugScan();
void wifiDebugOutage(uint32_t seconds);

#endif // WIFI_SETUP_H
