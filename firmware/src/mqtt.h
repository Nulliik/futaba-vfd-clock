// MQTT client with Home Assistant discovery. The clock shows up in HA as the
// device "VFD Clock" with: display light (on/off, brightness), night mode switch,
// message text, timer buttons and Wi-Fi / uptime / temperature sensors.
// Topics: vfdclock/<chip id>/...; discovery under homeassistant/.
#ifndef MQTT_H
#define MQTT_H

#include <Arduino.h>

extern bool mqttEnabled;
extern String mqttHost;
extern uint16_t mqttPort;
extern String mqttUser;

void mqttLoad();                     // settings from Preferences ("mqtt")
void mqttSave();                     // write settings (from the web UI)
void mqttSetPass(const String& p);   // empty keeps the stored password
bool mqttHasPass();
void mqttApply();                    // drop the connection; reconnect with new settings
void mqttTick();                     // from loop(); may block up to ~3 s while connecting
String mqttStatusText();

#endif
