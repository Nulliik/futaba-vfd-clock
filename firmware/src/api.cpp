#include "api.h"
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include "globals.h"
#include "display.h"
#include "vfd.h"
#include "holiday.h"
#include "timer.h"
#include "backup.h"
#include "notify.h"

static ESP8266WebServer* srv = nullptr;

static void reply(int code, const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  srv->sendHeader("Access-Control-Allow-Origin", "*");
  srv->send(code, "application/json", out);
}

static void error(int code, const char* msg) {
  JsonDocument d;
  d["ok"] = false;
  d["error"] = msg;
  reply(code, d);
}

static bool guard() {
  if (webAuthorized(*srv)) return true;
  error(401, "нужен пароль: добавьте pass=...");
  return false;
}

static void handleShow() {
  if (!guard()) return;
  String text = srv->hasArg("text") ? srv->arg("text") : srv->arg("plain");
  text.trim();
  if (!text.length()) return error(400, "пустой текст");
  if (text.length() > 400) text = text.substring(0, 400);
  if (srv->arg("quiet") == "1" && displayIsOff()) {
    JsonDocument d;
    d["ok"] = true;
    d["shown"] = false;
    return reply(200, d);
  }
  long sec = srv->hasArg("sec") ? srv->arg("sec").toInt() : 5;
  bool center = srv->arg("center") != "0";
  int flashes = srv->hasArg("flash") ? constrain(srv->arg("flash").toInt(), 0L, 10L) : -1;
  int repeats = srv->hasArg("repeat") ? constrain(srv->arg("repeat").toInt(), 1L, 5L) : -1;
  showNotification(text, constrain(sec, 1L, 60L) * 1000, center, flashes, repeats);
  JsonDocument d;
  d["ok"] = true;
  d["shown"] = true;
  reply(200, d);
}

static void handleTimer() {
  if (!guard()) return;
  String mode = srv->arg("mode");
  if (mode == "timer") timerCommand("mode:0");
  else if (mode == "stopwatch") timerCommand("mode:1");
  else if (mode == "pomodoro") timerCommand("mode:2");
  if (srv->hasArg("dur")) timerCommand("dur:" + srv->arg("dur"));
  String cmd = srv->arg("cmd");
  if (cmd.length() && cmd != "start" && cmd != "pause" && cmd != "reset" && cmd != "skip")
    return error(400, "cmd: start, pause, reset или skip");
  if (cmd.length()) timerCommand(cmd);
  JsonDocument d;
  d["ok"] = true;
  d["timer"] = timerStateText();
  reply(200, d);
}

static void handleStatus() {
  if (!guard()) return;
  JsonDocument d;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[24];
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &t);
  d["ok"] = true;
  d["version"] = FW_VERSION;
  d["time"] = buf;
  d["time_synced"] = timeSynced;
  d["brightness"] = VFD_currentBrightness();
  d["display_off"] = displayIsOff();
  d["busy"] = Display_busy();
  d["holiday"] = holidayKey();     // active holiday theme, "" = none
  d["timer"] = timerStateText();   // mode,state,ms,durSec,work,break,long,round,phase
  if (weatherTemp.length()) {
    d["weather"]["temp"] = weatherTempC;
    d["weather"]["desc"] = weatherDesc;
  }
  d["rssi"] = WiFi.RSSI();
  d["uptime_s"] = millis() / 1000;
  d["heap"] = ESP.getFreeHeap();
  reply(200, d);
}

void apiBegin(ESP8266WebServer& server) {
  srv = &server;
  server.on("/api/show", handleShow);
  server.on("/api/timer", handleTimer);
  server.on("/api/status", handleStatus);
}
