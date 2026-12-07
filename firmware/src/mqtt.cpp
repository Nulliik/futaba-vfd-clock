#include "mqtt.h"
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "globals.h"
#include "display.h"
#include "vfd.h"
#include "face.h"
#include "timer.h"
#include "settings_ui.h"
#include "notify.h"

bool mqttEnabled = false;
String mqttHost = "";
uint16_t mqttPort = 1883;
String mqttUser = "";
static String mqttPass = "";

static Preferences prefs;
static WiFiClient net;
static PubSubClient mq(net);
static String nodeId, base;
static String status = "выключено";
static uint32_t nextTry = 0, backoff = 5000, lastSensors = 0;
static int lastBright = -1;
static int8_t lastOn = -1, lastNight = -1;
static String lastMessage = "";

void mqttLoad() {
  prefs.begin("mqtt", false);
  mqttEnabled = prefs.getBool("en", false);
  mqttHost = prefs.getString("host", "");
  mqttPort = prefs.getUShort("port", 1883);
  mqttUser = prefs.getString("user", "");
  mqttPass = prefs.getString("pass", "");
  char id[16];
  snprintf(id, sizeof(id), "vfdclock_%06x", ESP.getChipId());
  nodeId = id;
  base = String("vfdclock/") + (id + 9);
}

void mqttSave() {
  prefs.putBool("en", mqttEnabled);
  prefs.putString("host", mqttHost);
  prefs.putUShort("port", mqttPort);
  prefs.putString("user", mqttUser);
}

void mqttSetPass(const String& p) {
  if (!p.length()) return;
  mqttPass = p;
  prefs.putString("pass", p);
}

bool mqttHasPass() {
  return mqttPass.length() > 0;
}

void mqttApply() {
  if (mq.connected()) {
    mq.publish((base + "/status").c_str(), "offline", true);
    mq.disconnect();
  }
  backoff = 5000;
  nextTry = 0;
  lastOn = lastNight = -1;
  lastBright = -1;
  status = mqttEnabled ? "подключение..." : "выключено";
}

String mqttStatusText() {
  return status;
}

// ---------------------------------------------------------------------------

static void addDevice(JsonDocument& d) {
  JsonObject dev = d["device"].to<JsonObject>();
  dev["identifiers"].add(nodeId);
  dev["name"] = "VFD Clock";
  dev["manufacturer"] = "futaba-vfd-clock";
  dev["model"] = "Futaba 8-MD-06INKM + Wemos D1 mini";
  dev["sw_version"] = FW_VERSION;
  dev["configuration_url"] = "http://" + WiFi.localIP().toString() + "/";
  d["availability_topic"] = base + "/status";
}

static void announce(const char* component, const char* object, JsonDocument& d) {
  d["unique_id"] = nodeId + "_" + object;
  d["object_id"] = nodeId + "_" + object;
  addDevice(d);
  String topic = String("homeassistant/") + component + "/" + nodeId + "/" + object + "/config";
  String payload;
  serializeJson(d, payload);
  mq.publish(topic.c_str(), payload.c_str(), true);
}

static void publishDiscovery() {
  {
    JsonDocument d;
    d["name"] = "Дисплей";
    d["schema"] = "json";
    d["command_topic"] = base + "/light/set";
    d["state_topic"] = base + "/light/state";
    d["brightness"] = true;
    d["brightness_scale"] = 255;
    announce("light", "display", d);
  }
  {
    JsonDocument d;
    d["name"] = "Ночной режим";
    d["icon"] = "mdi:weather-night";
    d["command_topic"] = base + "/night/set";
    d["state_topic"] = base + "/night/state";
    announce("switch", "night", d);
  }
  {
    JsonDocument d;
    d["name"] = "Сообщение";
    d["icon"] = "mdi:message-text";
    d["command_topic"] = base + "/message/set";
    d["state_topic"] = base + "/message/state";
    d["max"] = 200;
    announce("text", "message", d);
  }
  {
    JsonDocument d;
    d["name"] = "Таймер старт/пауза";
    d["icon"] = "mdi:timer-play";
    d["command_topic"] = base + "/timer/toggle";
    announce("button", "timer_toggle", d);
  }
  {
    JsonDocument d;
    d["name"] = "Таймер сброс";
    d["icon"] = "mdi:timer-off";
    d["command_topic"] = base + "/timer/reset";
    announce("button", "timer_reset", d);
  }
  {
    JsonDocument d;
    d["name"] = "Wi-Fi";
    d["device_class"] = "signal_strength";
    d["unit_of_measurement"] = "dBm";
    d["state_class"] = "measurement";
    d["entity_category"] = "diagnostic";
    d["state_topic"] = base + "/sensors";
    d["value_template"] = "{{ value_json.rssi }}";
    announce("sensor", "rssi", d);
  }
  {
    JsonDocument d;
    d["name"] = "Время работы";
    d["device_class"] = "duration";
    d["unit_of_measurement"] = "s";
    d["entity_category"] = "diagnostic";
    d["state_topic"] = base + "/sensors";
    d["value_template"] = "{{ value_json.uptime }}";
    announce("sensor", "uptime", d);
  }
  {
    JsonDocument d;
    d["name"] = "Температура на улице";
    d["device_class"] = "temperature";
    d["unit_of_measurement"] = "°C";
    d["state_class"] = "measurement";
    d["state_topic"] = base + "/sensors";
    d["value_template"] = "{{ value_json.temp if value_json.temp is defined else none }}";
    announce("sensor", "temp", d);
  }
}

static void publishSensors() {
  JsonDocument d;
  d["rssi"] = WiFi.RSSI();
  d["uptime"] = millis() / 1000;
  if (weatherTemp.length()) d["temp"] = weatherTempC;
  String p;
  serializeJson(d, p);
  mq.publish((base + "/sensors").c_str(), p.c_str(), true);
  lastSensors = millis();
}

// light / night state, published only when it changed
static void publishStates(bool force) {
  int bright = baseBrightness();
  int8_t on = displayUserOff ? 0 : 1;
  if (force || on != lastOn || bright != lastBright) {
    JsonDocument d;
    d["state"] = on ? "ON" : "OFF";
    d["brightness"] = bright;
    String p;
    serializeJson(d, p);
    mq.publish((base + "/light/state").c_str(), p.c_str(), true);
    lastOn = on;
    lastBright = bright;
  }
  int8_t night = face.night ? 1 : 0;
  if (force || night != lastNight) {
    mq.publish((base + "/night/state").c_str(), night ? "ON" : "OFF", true);
    lastNight = night;
  }
  if (force) mq.publish((base + "/message/state").c_str(), lastMessage.c_str(), true);
}

static void onMessage(char* topicC, uint8_t* payload, unsigned int len) {
  String topic = topicC;
  String msg;
  msg.reserve(len);
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  if (!topic.startsWith(base)) return;
  topic = topic.substring(base.length());
  if (topic == "/light/set") {
    JsonDocument d;
    if (deserializeJson(d, msg)) return;
    if (d["state"].is<const char*>()) displayUserOff = String((const char*)d["state"]) == "OFF";
    if (d["brightness"].is<int>()) {
      // a brightness from HA switches the clock to manual brightness
      brightnessMode = 0;
      dayBrightness = constrain((int)d["brightness"], 0, 255);
      markDisplayPrefsDirty();
    }
  } else if (topic == "/night/set") {
    face.night = msg == "ON";
    markDisplayPrefsDirty();
  } else if (topic == "/message/set") {
    lastMessage = msg.substring(0, 200);
    if (lastMessage.length()) {
      showNotification(lastMessage, 4000);
    }
    mq.publish((base + "/message/state").c_str(), lastMessage.c_str(), true);
  } else if (topic == "/timer/toggle") {
    timerCommand(timerRunning() ? "pause" : "start");
  } else if (topic == "/timer/reset") {
    timerCommand("reset");
  }
}

void mqttTick() {
  if (!mqttEnabled || !mqttHost.length() || WiFi.status() != WL_CONNECTED) {
    if (mq.connected()) mq.disconnect();
    return;
  }
  if (mq.connected()) {
    mq.loop();
    publishStates(false);
    if (millis() - lastSensors >= 60000) publishSensors();
    return;
  }
  if ((int32_t)(millis() - nextTry) < 0) return;
  // connecting blocks; keep each attempt short and back off when it fails
  nextTry = millis() + backoff;
  backoff = min<uint32_t>(backoff * 2, 300000);
  IPAddress ip;
  if (!ip.fromString(mqttHost) && !WiFi.hostByName(mqttHost.c_str(), ip, 1500)) {
    status = "брокер не найден: " + mqttHost;
    return;
  }
  net.setTimeout(1500);
  mq.setServer(ip, mqttPort);
  mq.setSocketTimeout(2);
  mq.setKeepAlive(30);
  mq.setBufferSize(1024);
  mq.setCallback(onMessage);
  String will = base + "/status";
  bool ok = mqttUser.length()
                ? mq.connect(nodeId.c_str(), mqttUser.c_str(), mqttPass.c_str(), will.c_str(), 0, true, "offline")
                : mq.connect(nodeId.c_str(), will.c_str(), 0, true, "offline");
  if (!ok) {
    int st = mq.state();
    status = st == 4 || st == 5 ? "неверный логин или пароль" : "нет связи с брокером (" + String(st) + ")";
    Serial.printf("MQTT: connect to %s failed (%d), next try in %lu s\n", mqttHost.c_str(), st,
                  (unsigned long)((nextTry - millis()) / 1000));
    return;
  }
  backoff = 5000;
  status = "подключено к " + mqttHost;
  Serial.printf("MQTT: connected to %s as %s\n", mqttHost.c_str(), nodeId.c_str());
  mq.publish(will.c_str(), "online", true);
  mq.subscribe((base + "/+/set").c_str());
  mq.subscribe((base + "/timer/+").c_str());
  publishDiscovery();
  publishStates(true);
  publishSensors();
}
