// Small HTTP API for home automation (Home Assistant, scripts, phone shortcuts).
//   /api/show?text=ПРИВЕТ&sec=5[&center=0][&quiet=1][&flash=N][&repeat=N]  show a message
//                                    (GET or POST, POST body = text); quiet=1: not at night;
//                                    flash/repeat override the notification settings
//   /api/timer?cmd=start|pause|reset|skip[&mode=timer|stopwatch|pomodoro][&dur=SECONDS]
//   /api/status                       JSON: time, brightness, timer, weather, version
// With a UI password set, add &pass=<password> (or the web app's &auth=<hash>).
#ifndef API_H
#define API_H

#include <ESP8266WebServer.h>

void apiBegin(ESP8266WebServer& server);

#endif
