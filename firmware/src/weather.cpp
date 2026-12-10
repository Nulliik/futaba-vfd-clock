#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "weather.h"
#include "globals.h"
#include "display.h"
#include "lang.h"
#include "vfd.h"

struct WxText {
  uint16_t from, to;
  const char* text;
};
static const WxText WX_TEXTS[] = {TXT_WX_CONDITIONS};

// Short display text for an OpenWeatherMap condition id, "" if not in the table.
static const char* shortDesc(int id) {
  for (const WxText& w : WX_TEXTS)
    if (id >= w.from && id <= w.to) return w.text;
  return "";
}

String weatherShortEn(const String& main) {
  return main == "Thunderstorm" ? String("Storm") : main;   // the only OWM group over 8 letters
}

// Characters on the display (UTF-8 continuation bytes do not count).
static size_t dispLen(const String& s) {
  size_t n = 0;
  for (size_t i = 0; i < s.length(); i++)
    if (((uint8_t)s[i] & 0xC0) != 0x80) n++;
  return n;
}

// "ВЕТ 12М/С" is 9 characters: drop the space after the label when it is too long.
static String labelled(const char* label, const String& value) {
  String s = String(label) + value;
  if (dispLen(s) > DIGITS && s.length() && label[0] && label[strlen(label) - 1] == ' ')
    s = String(label).substring(0, strlen(label) - 1) + value;
  return s;
}

static const char* OWM_HOST = "api.openweathermap.org";

static String urlEncode(const String& s) {
  static const char hex[] = "0123456789ABCDEF";
  String out;
  out.reserve(s.length() * 3);
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      out += (char)c;
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}

void fetchWeather() {
  if (!weatherEnabled) return;
  if (weatherApiKey.length() == 0) {
    weatherStatus = "нет API-ключа";
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    weatherStatus = "нет Wi-Fi";
    return;
  }

  // TLS keeps the API key off the LAN/ISP in clear text. The certificate is not
  // pinned (OpenWeatherMap rotates it), so this protects against passive sniffing.
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(4000);
  // Ask for small TLS records if the server supports it: saves ~12 KB of heap.
  static int8_t mfln = -1;
  if (mfln < 0) mfln = client.probeMaxFragmentLength(OWM_HOST, 443, 1024) ? 1 : 0;
  if (mfln == 1) client.setBufferSizes(1024, 1024);

  HTTPClient http;
  http.setTimeout(4000);
  http.useHTTP10(true);   // no chunked encoding -> parse straight from the stream
  String url = String("https://") + OWM_HOST + "/data/2.5/weather?q=" + urlEncode(weatherCity) +
               "&units=metric&lang=ru&appid=" + weatherApiKey;
  if (!http.begin(client, url)) {
    weatherStatus = "ошибка соединения";
    return;
  }
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    JsonDocument filter;
    filter["main"]["temp"] = true;
    filter["main"]["feels_like"] = true;
    filter["main"]["humidity"] = true;
    filter["main"]["pressure"] = true;
    filter["wind"]["speed"] = true;
    filter["weather"][0]["id"] = true;
    filter["weather"][0]["main"] = true;
    filter["weather"][0]["description"] = true;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    if (!err && doc["main"]["temp"].is<float>()) {
      long t = lroundf(doc["main"]["temp"].as<float>());
      weatherTempC = t;
      weatherTemp = String(t) + "\xC2\xB0" "C";   // °C
      weatherDesc = doc["weather"][0]["main"] | "";
      weatherDescRuFull = doc["weather"][0]["description"] | "";
      weatherDescRu = shortDesc(doc["weather"][0]["id"] | 0);
      if (!weatherDescRu.length()) weatherDescRu = weatherDescRuFull;
      weatherFeelsC = lroundf(doc["main"]["feels_like"] | (float)t);
      weatherHum = doc["main"]["humidity"] | 0;
      weatherWind = doc["wind"]["speed"] | 0.0f;
      weatherPressMm = lroundf((doc["main"]["pressure"] | 0.0f) * 0.750062f);   // hPa -> mmHg
      weatherStatus = weatherTemp + " " + (weatherDescRuFull.length() ? weatherDescRuFull : weatherDesc) + ", " +
                      String((int)weatherHum) + "%, " + String(weatherWind, 1) + " м/с";
      Serial.printf("Weather: %s\n", weatherStatus.c_str());
    } else {
      weatherStatus = String("ошибка JSON: ") + err.c_str();
    }
  } else if (code == HTTP_CODE_UNAUTHORIZED) {
    weatherStatus = "неверный API-ключ";
  } else if (code == HTTP_CODE_NOT_FOUND) {
    weatherStatus = "город не найден";
  } else {
    weatherStatus = String("ошибка HTTP ") + String(code) + " " + http.errorToString(code);
  }
  http.end();

  // 12-hour forecast (next four 3-hour steps), only when it is shown
  if ((weatherItems & WX_FORECAST) && weatherTemp.length()) {
    String furl = String("https://") + OWM_HOST + "/data/2.5/forecast?q=" + urlEncode(weatherCity) +
                  "&units=metric&cnt=4&appid=" + weatherApiKey;
    if (http.begin(client, furl) && http.GET() == HTTP_CODE_OK) {
      JsonDocument filter;
      filter["list"][0]["main"]["temp"] = true;
      JsonDocument doc;
      if (!deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter))) {
        float lo = 1000, hi = -1000;
        for (JsonObject it : doc["list"].as<JsonArray>()) {
          float v = it["main"]["temp"] | 1000.0f;
          if (v > 999) continue;
          lo = min(lo, v);
          hi = max(hi, v);
        }
        weatherFcValid = hi > -999;
        weatherFcMin = lroundf(lo);
        weatherFcMax = lroundf(hi);
      }
    }
    http.end();
  }
}

String weatherTempText(int tempC) {
  String s = (weatherPlus && tempC > 0) ? "+" : "";
  s += String(tempC);
  switch (weatherFmt) {
    case 1: s += "\xC2\xB0"; break;        // °
    case 2: s += "C"; break;
    default: s += "\xC2\xB0" "C"; break;   // °C
  }
  return s;
}

static String signedNum(int v) {
  return (weatherPlus && v > 0 ? "+" : "") + String(v);
}

void queueWeather(int tempC) {
  // same order as the web preview (VfdWx.items())
  String items[7];
  uint8_t n = 0;
  items[n++] = weatherTempText(tempC);
  String desc;   // short fits 8 characters, full is OWM's own text and may scroll
  if (weatherLang == 1) desc = weatherDescFull ? weatherDesc : weatherShortEn(weatherDesc);
  else desc = weatherDescFull ? weatherDescRuFull : weatherDescRu;
  if (weatherShowDesc && desc.length()) items[n++] = desc;
  if (weatherItems & WX_FEELS) items[n++] = labelled(TXT_WX_FEELS, weatherTempText(weatherFeelsC));
  if (weatherItems & WX_HUM) items[n++] = labelled(TXT_WX_HUM, String((int)weatherHum) + "%");
  if (weatherItems & WX_WIND) items[n++] = labelled(TXT_WX_WIND, String(lroundf(weatherWind)) + TXT_WX_MS);
  if (weatherItems & WX_PRESS) items[n++] = labelled(TXT_WX_PRESS, String(weatherPressMm) + TXT_WX_MM);
  if ((weatherItems & WX_FORECAST) && weatherFcValid) {
    String fc = signedNum(weatherFcMin) + ".." + signedNum(weatherFcMax);
    if (dispLen(fc) < DIGITS) fc += "\xC2\xB0";   // "+12..+18" without the degree sign
    items[n++] = fc;
  }
  if (weatherLayout == 1) {
    String line;
    for (uint8_t i = 0; i < n; i++) {
      if (i) line += "  ";
      line += items[i];
    }
    Display_text(line, weatherHoldMs, true);
  } else {
    for (uint8_t i = 0; i < n; i++) Display_text(items[i], weatherHoldMs, true);
  }
}
