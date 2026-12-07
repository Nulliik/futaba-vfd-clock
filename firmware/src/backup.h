// Settings backup / restore and the web UI password.
//   GET  /backup?secrets=0|1   JSON with every Preferences key (hex values);
//                              Wi-Fi password, API key and UI password only with secrets=1
//   POST /restore              the same JSON; keys are written back, then the clock restarts
// Both honour the UI password (the web app's ?auth=<hash hex>).
#ifndef BACKUP_H
#define BACKUP_H

#include <ESP8266WebServer.h>

void backupBegin(ESP8266WebServer& server);
void backupTick();                    // restart after a restore, from loop()
void backupRestartSoon();             // restart in ~1 s (after the HTTP reply went out)

// Web UI password (empty = no password). Stored in the "wifi" namespace.
void uiPassLoad();
void uiPassSet(const String& pass);
bool uiPassIsSet();
// Request carries the UI password: ?auth=<web app hash hex> or ?pass=<password>.
bool webAuthorized(ESP8266WebServer& server);

#endif
