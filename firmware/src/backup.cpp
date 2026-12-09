#include "backup.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "globals.h"

static ESP8266WebServer* srv = nullptr;
static const char TEXT_UTF8[] = "text/plain; charset=utf-8";   // the replies below are Russian
static uint32_t restartAt = 0;
static uint32_t passHash = 0;        // hash of the UI password as the web app sends it, 0 = none
static const char* const NAMESPACES[] = {"wifi", "weather", "display", "mqtt"};
static const char* const SECRET_KEYS[] = {"wifi/pass", "weather/api_key", "wifi/ui_pass", "mqtt/pass"};

// Same hash as the Settings web app (and StringUtils' Text::hash()).
static uint32_t webHash(const String& s) {
  uint32_t h = 0;
  for (size_t i = 0; i < s.length(); i++) h = h + (h << 5) + (uint8_t)s[i];
  return h;
}

bool webAuthorized(ESP8266WebServer& server) {
  if (!passHash) return true;
  if (server.hasArg("pass")) return webHash(server.arg("pass")) == passHash;
  return strtoul(server.arg("auth").c_str(), nullptr, 16) == passHash;
}

static bool authorized() {
  return webAuthorized(*srv);
}

static bool isSecret(const String& name) {
  for (const char* k : SECRET_KEYS)
    if (name == k) return true;
  return false;
}

static bool knownNamespace(const String& ns) {
  for (const char* n : NAMESPACES)
    if (ns == n) return true;
  return false;
}

static void handleBackup() {
  if (!authorized()) {
    srv->send(401, TEXT_UTF8, "нужен пароль");
    return;
  }
  bool secrets = srv->arg("secrets") == "1";
  srv->sendHeader("Content-Disposition", "attachment; filename=\"vfd-clock-settings.json\"");
  srv->setContentLength(CONTENT_LENGTH_UNKNOWN);
  srv->send(200, "application/json", "");
  srv->sendContent(String("{\"vfd_clock_backup\":1,\"fw\":\"" FW_VERSION "\",\"secrets\":") +
                   (secrets ? "true" : "false") + ",\"files\":{");
  static const char hex[] = "0123456789abcdef";
  bool first = true;
  for (const char* ns : NAMESPACES) {
    Dir dir = LittleFS.openDir(String("/nvs/") + ns);
    while (dir.next()) {
      if (dir.isDirectory()) continue;
      String name = String(ns) + "/" + dir.fileName();
      if (!secrets && isSecret(name)) continue;
      File f = dir.openFile("r");
      if (!f) continue;
      String part = first ? "\"" : ",\"";
      first = false;
      part += name + "\":\"";
      while (f.available()) {
        uint8_t b = f.read();
        part += hex[b >> 4];
        part += hex[b & 15];
        if (part.length() > 512) {
          srv->sendContent(part);
          part = "";
        }
      }
      f.close();
      part += '"';
      srv->sendContent(part);
    }
  }
  srv->sendContent("}}");
  srv->sendContent("");   // end of the chunked response
}

static void handleRestore() {
  if (!authorized()) {
    srv->send(401, TEXT_UTF8, "нужен пароль");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, srv->arg("plain")) || doc["vfd_clock_backup"] != 1) {
    srv->send(400, TEXT_UTF8, "это не файл настроек часов");
    return;
  }
  JsonObject files = doc["files"];
  // validate everything before writing anything
  int count = 0;
  for (JsonPair kv : files) {
    String name = kv.key().c_str();
    int slash = name.indexOf('/');
    String hexv = kv.value().as<String>();
    bool ok = slash > 0 && knownNamespace(name.substring(0, slash)) && name.length() - slash - 1 <= 15 &&
              name.indexOf('/', slash + 1) < 0 && hexv.length() % 2 == 0 && hexv.length() <= 4096;
    for (size_t i = 0; ok && i < hexv.length(); i++) ok = isxdigit(hexv[i]);
    if (!ok) {
      srv->send(400, TEXT_UTF8, "неверная запись: " + name);
      return;
    }
    count++;
  }
  for (JsonPair kv : files) {
    String name = kv.key().c_str();
    String ns = name.substring(0, name.indexOf('/'));
    LittleFS.mkdir("/nvs");
    LittleFS.mkdir("/nvs/" + ns);
    File f = LittleFS.open("/nvs/" + name, "w");
    if (!f) continue;
    String hexv = kv.value().as<String>();
    for (size_t i = 0; i + 1 < hexv.length(); i += 2) f.write((uint8_t)strtoul(hexv.substring(i, i + 2).c_str(), nullptr, 16));
    f.close();
  }
  Serial.printf("Restored %d settings, restarting\n", count);
  srv->send(200, "text/plain", String(count));
  restartAt = millis() + 800;   // let the response go out first
}

void backupBegin(ESP8266WebServer& server) {
  srv = &server;
  server.on("/backup", HTTP_GET, handleBackup);
  server.on("/restore", HTTP_POST, handleRestore);
}

void backupRestartSoon() {
  restartAt = millis() + 800;
}

void backupTick() {
  if (restartAt && (int32_t)(millis() - restartAt) >= 0) ESP.restart();
}

void uiPassLoad() {
  String p = preferences.getString("ui_pass", "");
  passHash = p.length() ? webHash(p) : 0;
  settings.setPass(p);
}

void uiPassSet(const String& pass) {
  if (pass.length()) preferences.putString("ui_pass", pass);
  else preferences.remove("ui_pass");
  uiPassLoad();
}

bool uiPassIsSet() {
  return passHash != 0;
}
