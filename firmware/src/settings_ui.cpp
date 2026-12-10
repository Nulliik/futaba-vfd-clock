#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <time.h>
#include "settings_ui.h"
#include "globals.h"
#include "animations.h"
#include "display.h"
#include "timezones.h"
#include "wifi_setup.h"
#include "weather.h"
#include "vfd.h"
#include "face.h"
#include "backup.h"
#include "timer.h"
#include "glyphs.h"
#include "mqtt.h"
#include "notify.h"
#include "holiday.h"
#include <sys/time.h>

void markDisplayPrefsDirty() {
  displayPrefsDirty = true;
  displayPrefsChanged = millis();
}

// All display settings are stored as ONE binary record ("cfg") plus the custom
// animation string. The old firmware wrote ~45 separate keys (one LittleFS file
// each), which stalled the loop for seconds after every slider move.
struct __attribute__((packed)) DisplayCfg {
  uint8_t ver;
  uint8_t mode, day, night, start, end;
  uint8_t curve[24];
  uint32_t cuteInt, animInt;
  uint8_t breathMin, breathMax, blinkMin, blinkMax;
  uint8_t flags;
};
static DisplayCfg lastSavedCfg;
static bool lastSavedValid = false;
// slot 2 keeps the 2.0 key names so a saved custom animation survives
const char* const ANIM_KEY_F[ANIM_SLOTS] = {"anim_f0", "anim_f1", "custom_anim"};
const char* const ANIM_KEY_MS[ANIM_SLOTS] = {"anim_ms0", "anim_ms1", "custom_ms"};
static bool animDirty[ANIM_SLOTS];
static uint8_t editSlot = 0;   // which animation the web editor shows

static DisplayCfg currentCfg() {
  DisplayCfg c;
  memset(&c, 0, sizeof(c));
  c.ver = 1;
  c.mode = brightnessMode;
  c.day = dayBrightness;
  c.night = nightBrightness;
  c.start = dayStartHour;
  c.end = dayEndHour;
  memcpy(c.curve, brightnessCurve, 24);
  c.cuteInt = cuteIntervalMs;
  c.animInt = animationsIntervalMs;
  c.breathMin = breathMin;
  c.breathMax = breathMax;
  c.blinkMin = blinkMin;
  c.blinkMax = blinkMax;
  c.flags = (cuteEnabled << 0) | (cuteAnimations << 1) | (animHearts << 2) | (animArrow << 3) |
            (animCustom << 4) | (animBreathing << 5) | (animBlinking << 6) | (animationsConstant << 7);
  return c;
}

bool loadDisplayCfg() {
  DisplayCfg c;
  if (displayPrefs.getBytesLength("cfg") != sizeof(c)) return false;
  displayPrefs.getBytes("cfg", &c, sizeof(c));
  if (c.ver != 1) return false;
  brightnessMode = c.mode;
  dayBrightness = c.day;
  nightBrightness = c.night;
  dayStartHour = c.start;
  dayEndHour = c.end;
  memcpy(brightnessCurve, c.curve, 24);
  cuteIntervalMs = c.cuteInt;
  animationsIntervalMs = c.animInt;
  breathMin = c.breathMin;
  breathMax = c.breathMax;
  blinkMin = c.blinkMin;
  blinkMax = c.blinkMax;
  cuteEnabled = c.flags & (1 << 0);
  cuteAnimations = c.flags & (1 << 1);
  animHearts = c.flags & (1 << 2);
  animArrow = c.flags & (1 << 3);
  animCustom = c.flags & (1 << 4);
  animBreathing = c.flags & (1 << 5);
  animBlinking = c.flags & (1 << 6);
  animationsConstant = c.flags & (1 << 7);
  lastSavedCfg = c;
  lastSavedValid = true;
  return true;
}

void saveDisplayPrefs() {
  uint32_t t0 = millis();
  DisplayCfg c = currentCfg();
  if (!lastSavedValid || memcmp(&c, &lastSavedCfg, sizeof(c)) != 0) {
    displayPrefs.putBytes("cfg", &c, sizeof(c));
    lastSavedCfg = c;
    lastSavedValid = true;
  }
  faceSaveIfChanged();
  timerSaveIfChanged();
  glyphsSaveIfChanged();
  holidaySaveIfChanged();
  // weather display options: only the changed keys (each key is a file in LittleFS)
  if (weatherPrefs.getUChar("show_freq", 1) != weatherShowEvery) weatherPrefs.putUChar("show_freq", weatherShowEvery);
  if (weatherPrefs.getUShort("hold_ms", 2500) != weatherHoldMs) weatherPrefs.putUShort("hold_ms", weatherHoldMs);
  if (weatherPrefs.getUChar("fmt", 0) != weatherFmt) weatherPrefs.putUChar("fmt", weatherFmt);
  if (weatherPrefs.getBool("plus", false) != weatherPlus) weatherPrefs.putBool("plus", weatherPlus);
  if (weatherPrefs.getBool("desc", true) != weatherShowDesc) weatherPrefs.putBool("desc", weatherShowDesc);
  if (weatherPrefs.getUChar("layout", 0) != weatherLayout) weatherPrefs.putUChar("layout", weatherLayout);
  if (weatherPrefs.getUChar("items", 0) != weatherItems) weatherPrefs.putUChar("items", weatherItems);
  if (weatherPrefs.getUChar("lang", 0) != weatherLang) weatherPrefs.putUChar("lang", weatherLang);
  if (weatherPrefs.getBool("desc_full", false) != weatherDescFull) weatherPrefs.putBool("desc_full", weatherDescFull);
  for (uint8_t i = 0; i < ANIM_SLOTS; i++) {
    if (!animDirty[i]) continue;
    animDirty[i] = false;
    displayPrefs.putString(ANIM_KEY_F[i], animFrames[i]);
    displayPrefs.putUShort(ANIM_KEY_MS[i], animMs[i]);
  }
  Serial.printf("Display prefs saved in %lu ms\n", (unsigned long)(millis() - t0));
}

// ---------------------------------------------------------------------------

static String clockText() {
  if (!timeSynced) return "нет синхронизации";
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[32];
  strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &t);
  return String(buf);
}

static String syncText() {
  if (!timeSynced) return "ожидание NTP";
  // the ESP8266 syncs once an hour; show when that was as a clock time
  time_t at = time(nullptr) - (millis() - lastSyncMs) / 1000;
  struct tm t;
  localtime_r(&at, &t);
  char buf[32];
  snprintf(buf, sizeof(buf), "в %02d:%02d (раз в час)", t.tm_hour, t.tm_min);
  return String(buf);
}

static String uptimeText() {
  uint32_t s = millis() / 1000;   // wraps after 49 days, fine for a status line
  char buf[24];
  snprintf(buf, sizeof(buf), "%lud %02lu:%02lu", (unsigned long)(s / 86400),
           (unsigned long)(s / 3600 % 24), (unsigned long)(s / 60 % 60));
  return String(buf);
}

static String tzOptions() {
  String s;
  for (uint8_t i = 0; i < TZ_PRESET_COUNT; i++) {
    s += TZ_PRESETS[i].label;
    s += ';';
  }
  s += "Своя (POSIX)";
  return s;
}

// Display mirror: "<0 text|1 clock|2 off>,<brightness>,<local seconds of day with ms>,<codes hex>,
// <face: seconds,blink,h12,lead,anim>,<CGRAM codes 1..7 hex if a holiday theme lends them>,
// <face overlay: 8 codes hex, ff = keep> (holiday decorations on the clock face)".
// While the clock face is shown the page runs the seconds itself between updates.
static String mirrorValue() {
  char shown[DIGITS];
  VFD_shown(shown);
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  struct tm t;
  time_t now = tv.tv_sec;
  localtime_r(&now, &t);
  char head[40];
  snprintf(head, sizeof(head), "%d,%u,%ld.%03ld,", displayIsOff() ? 2 : (!Display_busy() && timeSynced && !timerShowing() && !holidayCountdownNow()) ? 1 : 0,
           VFD_currentBrightness(), (long)(t.tm_hour * 3600L + t.tm_min * 60 + t.tm_sec),
           (long)(tv.tv_usec / 1000));
  String s = head;
  static const char hex[] = "0123456789abcdef";
  for (int i = 0; i < DIGITS; i++) {
    s += hex[(uint8_t)shown[i] >> 4];
    s += hex[(uint8_t)shown[i] & 15];
  }
  s += ',' + String(face.seconds) + ',' + face.blink + ',' + face.h12 + ',' + face.lead + ',' + face.anim;
  s += ',';
  if (glyphsBank() != GB_USER) {
    uint8_t g[USER_GLYPHS][5];
    glyphsCurrent(g);
    for (uint8_t k = 0; k < USER_GLYPHS; k++)
      for (uint8_t c = 0; c < 5; c++) {
        s += hex[g[k][c] >> 4];
        s += hex[g[k][c] & 15];
      }
  }
  s += ',';
  char plain[9], deco[9];
  faceFormat(t, plain);
  memcpy(deco, plain, sizeof(deco));
  if (timeSynced && !holidayCountdownNow() && holidayFace(t, deco) != GB_USER) {
    for (int i = 0; i < DIGITS; i++) {
      uint8_t c = deco[i] != plain[i] ? (uint8_t)deco[i] : 0xff;
      s += hex[c >> 4];
      s += hex[c & 15];
    }
  }
  return s;
}

void updateSettings(sets::Updater& u) {
  u.update(H(mirror), mirrorValue());
  u.update(H(mq_status), mqttStatusText());
  u.update(H(timer_ed), timerStateText());
  u.update(H(st_time), clockText());
  u.update(H(st_sync), syncText());
  u.update(H(st_wifi), wifiStatusText());
  u.update(H(st_drops), wifiDropsText());
  u.update(H(st_dropwhy), wifiDropReason());
  u.update(H(st_weather), weatherStatus);
  u.update(H(w_status), weatherStatus);
  u.update(H(st_heap), (String)(String(ESP.getFreeHeap()) + " Б"));
  u.update(H(st_uptime), uptimeText());
  u.update(H(hol_now), holidayStatusText());
}

// Editor value: 'S' (save) or 'P' (play on the clock) + ms, newline, frames joined by '|'
static void handleAnimEditor(uint8_t slot, const String& v) {
  if (v.length() < 2 || slot >= ANIM_SLOTS) return;
  char cmd = v[0];
  int nl = v.indexOf('\n');
  if (nl < 0) return;
  uint16_t ms = constrain(v.substring(1, nl).toInt(), 50, 1000);
  String frames = v.substring(nl + 1);
  if (cmd == 'S') {
    animFrames[slot] = frames;
    animMs[slot] = ms;
    animDirty[slot] = true;
    markDisplayPrefsDirty();
  } else if (cmd == 'P') {
    playPreview(splitFrames(frames), ms);
  }
}

// Brightness effect widget: 'S'/'P' + "mode,continuous,intervalS,breathMin,breathMax,blinkMin,blinkMax"
static void handleFxEditor(const String& v) {
  if (v.length() < 2) return;
  int x[7] = {0, 0, 30, 40, 255, 0, 255};
  int start = 1;
  for (int i = 0; i < 7; i++) {
    int c = v.indexOf(',', start);
    x[i] = v.substring(start, c < 0 ? v.length() : c).toInt();
    if (c < 0) break;
    start = c + 1;
  }
  uint8_t mode = constrain(x[0], 0, 2);
  uint8_t lv[4];
  for (int i = 0; i < 4; i++) lv[i] = constrain(x[3 + i], 0, 255);
  if (v[0] == 'S') {
    animBreathing = mode == 1;
    animBlinking = mode == 2;
    animationsConstant = x[1] != 0;
    animationsIntervalMs = constrain(x[2], 1, 3600) * 1000UL;
    breathMin = lv[0];
    breathMax = lv[1];
    blinkMin = lv[2];
    blinkMax = lv[3];
    lastAnimation = millis();
    markDisplayPrefsDirty();
  } else if (v[0] == 'P' && mode) {
    Display_stop();
    previewBrightnessFx(mode, mode == 1 ? lv[0] : lv[2], mode == 1 ? lv[1] : lv[3]);
  }
}

// Weather widget: 'S'/'P' + lines "every, holdMs, fmt, plus, desc, layout, previewTemp, items, lang, descFull"
static void handleWxEditor(const String& v) {
  if (v.length() < 2) return;
  long x[10] = {1, 2500, 0, 0, 1, 0, -4, 0, 0, 0};
  int start = 1;
  for (int i = 0; i < 10; i++) {
    int c = v.indexOf('\n', start);
    x[i] = v.substring(start, c < 0 ? v.length() : c).toInt();
    if (c < 0) break;
    start = c + 1;
  }
  uint8_t every = constrain(x[0], 1, 60);
  uint16_t hold = constrain(x[1], 1000, 8000);
  uint8_t fmt = constrain(x[2], 0, 2);
  bool plus = x[3] != 0, desc = x[4] != 0;
  uint8_t layout = constrain(x[5], 0, 1);
  uint8_t items = x[7] & 0x3E, lang = constrain(x[8], 0, 1);
  bool full = x[9] != 0;
  if (v[0] == 'S') {
    if (items & WX_FORECAST && !(weatherItems & WX_FORECAST)) weatherFetchRequested = true;
    weatherItems = items;
    weatherLang = lang;
    weatherDescFull = full;
    weatherShowEvery = every;
    weatherHoldMs = hold;
    weatherFmt = fmt;
    weatherPlus = plus;
    weatherShowDesc = desc;
    weatherLayout = layout;
    markDisplayPrefsDirty();   // written from loop() a few seconds later
  } else if (v[0] == 'P') {
    // play with the edited settings without keeping them
    uint16_t h0 = weatherHoldMs;
    uint8_t f0 = weatherFmt, l0 = weatherLayout, i0 = weatherItems, g0 = weatherLang;
    weatherItems = items;
    weatherLang = lang;
    bool p0 = weatherPlus, d0 = weatherShowDesc, u0 = weatherDescFull;
    weatherDescFull = full;
    weatherHoldMs = hold;
    weatherFmt = fmt;
    weatherPlus = plus;
    weatherShowDesc = desc;
    weatherLayout = layout;
    Display_stop();
    queueWeather(constrain(x[6], -99, 99));
    weatherHoldMs = h0;
    weatherFmt = f0;
    weatherPlus = p0;
    weatherShowDesc = d0;
    weatherLayout = l0;
    weatherItems = i0;
    weatherLang = g0;
    weatherDescFull = u0;
  }
}

static String faceValue() {
  String v;
  const uint8_t* f = &face.seconds;
  for (int i = 0; i < 10; i++) {
    if (i) v += ',';
    v += f[i];
  }
  v += ',';
  v += holidayFaceGlyphs();   // holiday decorations for the preview ("" = none)
  return v;
}

// Clock face widget: 'S' + "seconds,blink,h12,lead,dateEvery,dateFmt,night,nStart,nEnd,anim"
// (saved), 'P' + same: show the date in the edited format now.
static void handleFaceEditor(const String& v) {
  if (v.length() < 2) return;
  int x[10] = {1, 0, 0, 1, 0, 1, 0, 1, 7, 0};
  int start = 1;
  for (int i = 0; i < 10; i++) {
    int c = v.indexOf(',', start);
    x[i] = v.substring(start, c < 0 ? v.length() : c).toInt();
    if (c < 0) break;
    start = c + 1;
  }
  if (v[0] == 'S') {
    face.seconds = x[0] != 0;
    face.blink = x[1] != 0;
    face.h12 = x[2] != 0;
    face.lead = x[3] != 0;
    face.dateEvery = constrain(x[4], 0, 60);
    face.dateFmt = constrain(x[5], 0, 2);
    face.night = x[6] != 0;
    face.nStart = constrain(x[7], 0, 23);
    face.nEnd = constrain(x[8], 0, 23);
    face.anim = constrain(x[9], 0, 2);
    markDisplayPrefsDirty();
  } else if (v[0] == 'P') {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    Display_stop();
    Display_text(faceDate(t, constrain(x[5], 0, 2)), 3000, true);
  }
}

static String notifyText = "ПРИВЕТ!";

void buildSettings(sets::Builder& b) {
  // ----- status (home page) -----
  holidayBanner(b);   // holiday theme: banner and the page's look (hidden otherwise)
  if (b.beginGroup("Сейчас на дисплее")) {
    String mv = mirrorValue();
    BSON p;
    p["label"] = "";
    b.Custom("VfdMirror", H(mirror), p, &mv);
    if (b.Button(H(font_test), "Тест: русские буквы")) {
      Display_stop();
      static const char* const lines[] = {"АБВГДЕЖЗ", "ИЙКЛМНОП", "РСТУФХЦЧ", "ШЩЪЫЬЭЮЯ", "ПРИВЕТ!"};
      for (const char* l : lines) Display_text(l, 2500, true);
    }
    b.endGroup();
  }
  if (b.beginGroup("Состояние")) {
    b.Label(H(st_time), "Время", clockText());
    b.Label(H(st_sync), "Время синхр.", syncText());
    b.Label(H(st_wifi), "Wi-Fi", wifiStatusText());
    String dropsText = wifiDropsText();
    if (dropsText.length()) {
      b.Label(H(st_drops), "Обрывы", dropsText);
      b.Label(H(st_dropwhy), "Причина", wifiDropReason());
    }
    if (weatherEnabled) b.Label(H(st_weather), "Погода", weatherStatus);
    b.Label(H(st_heap), "Свободно RAM", String(ESP.getFreeHeap()) + " Б");
    b.Label(H(st_uptime), "Аптайм", uptimeText());
    b.endGroup();
  }

  // ----- Wi-Fi -----
  {
    sets::Menu m(b, "Wi-Fi");
    if (b.beginGroup("Домашняя сеть")) {
      b.Input(H(wifi_ssid), "Имя сети (SSID)", &wifiSsid);
      // the stored password is never sent to the browser; an empty field keeps it
      if (b.Pass(H(wifi_pass), wifiPass.length() ? "Пароль (задан)" : "Пароль")) {
        String v = b.build.value.toString();
        if (v.length()) wifiPass = v;   // empty input keeps the stored password
      }
      if (b.Button(H(wifi_apply), "Сохранить и подключиться")) {
        wifiSsid.trim();
        preferences.putString("ssid", wifiSsid);
        preferences.putString("pass", wifiPass);
        wifiReconnect();
      }
      b.endGroup();
    }
    b.Paragraph("", "Если сеть недоступна 30 с, часы поднимают точку доступа VFD_Config (192.168.4.1) и продолжают пытаться подключиться.");
  }

  // ----- Time -----
  {
    sets::Menu m(b, "Время");
    if (b.beginGroup("Часовой пояс и NTP")) {
      if (b.Select(H(tz_sel), "Часовой пояс", tzOptions(), &tzIndex)) {
        if (tzIndex < TZ_PRESET_COUNT) tzPosix = TZ_PRESETS[tzIndex].posix;
        preferences.putUChar("tz_idx", tzIndex);
        preferences.putString("tz", tzPosix);
        applyTimeConfig();
        b.reload();
      }
      if (tzIndex >= TZ_PRESET_COUNT) {
        if (b.Input(H(tz_posix), "POSIX TZ", &tzPosix)) {
          tzPosix.trim();
          preferences.putUChar("tz_idx", tzIndex);
          preferences.putString("tz", tzPosix);
          applyTimeConfig();
        }
      }
      if (b.Input(H(ntp), "NTP сервер", &ntpServer)) {
        applyTimeConfig();
        preferences.putString("ntp_server", ntpServer);
      }
      b.endGroup();
    }
    b.Paragraph("", "Летнее время учитывается автоматически. Свой пояс задаётся строкой POSIX, например <+04>-4 или CET-1CEST,M3.5.0,M10.5.0/3.");
  }

  // ----- Brightness -----
  {
    sets::Menu m(b, "Яркость");
    if (b.beginGroup("Режим")) {
      if (b.Select(H(br_mode), "Режим", "Постоянная;День/ночь;По часам", &brightnessMode)) {
        markDisplayPrefsDirty();
        b.reload();
      }
      if (brightnessMode == 0) {
        if (b.Slider(H(br_day), "Яркость", 0, 255, 1, "", &dayBrightness)) markDisplayPrefsDirty();
      } else if (brightnessMode == 1) {
        if (b.Slider(H(br_day), "День", 0, 255, 1, "", &dayBrightness)) markDisplayPrefsDirty();
        if (b.Slider(H(br_night), "Ночь", 0, 255, 1, "", &nightBrightness)) markDisplayPrefsDirty();
        if (b.Number(H(br_start), "Начало дня, ч", &dayStartHour, 0, 23)) markDisplayPrefsDirty();
        if (b.Number(H(br_end), "Конец дня, ч", &dayEndHour, 0, 23)) markDisplayPrefsDirty();
      }
      b.endGroup();
    }
    if (brightnessMode == 2 && b.beginGroup("Яркость по часам")) {
      for (int i = 0; i < 24; i++) {
        char label[6];
        snprintf(label, sizeof(label), "%02d:00", i);
        if (b.Slider(H(br_curve) + i, label, 0, 255, 1, "", &brightnessCurve[i])) markDisplayPrefsDirty();
      }
      b.endGroup();
    }
  }

  // ----- Timers -----
  {
    sets::Menu m(b, "Таймеры");
    if (b.beginGroup("Таймер, секундомер, помодоро")) {
      String tv = timerStateText();
      BSON p;
      p["label"] = "";
      b.Custom("VfdTimer", H(timer_ed), p, &tv);
      if (b.build.granted && b.build.isAction() && b.build.id == H(timer_ed)) timerCommand(b.build.value.toString());
      b.endGroup();
    }
  }

  // ----- Clock face -----
  {
    sets::Menu m(b, "Циферблат");
    if (b.beginGroup("Циферблат, дата, ночь")) {
      String fv = faceValue();
      BSON p;
      p["label"] = "Предпросмотр";
      b.Custom("VfdFace", H(face_ed), p, &fv);
      if (b.build.granted && b.build.isAction() && b.build.id == H(face_ed)) handleFaceEditor(b.build.value.toString());
      b.endGroup();
    }
  }

  // ----- Messages & animations -----
  {
    sets::Menu m(b, "Анимации");
    if (b.beginGroup("Сообщения")) {
      if (b.Switch(H(cute_en), "Включены", &cuteEnabled)) markDisplayPrefsDirty();
      int ci = cuteIntervalMs / 60000;
      if (b.Number(H(cute_int), "Интервал, мин", &ci, 1, 1440)) {
        cuteIntervalMs = constrain(ci, 1, 1440) * 60000UL;
        lastCuteMsg = millis();
        markDisplayPrefsDirty();
      }
      if (b.Switch(H(cute_anim), "Анимации в сообщениях", &cuteAnimations)) markDisplayPrefsDirty();
      if (b.Switch(H(an_hearts), "Сердечко", &animHearts)) markDisplayPrefsDirty();
      if (b.Switch(H(an_arrow), "Стрелка", &animArrow)) markDisplayPrefsDirty();
      if (b.Switch(H(an_custom), "Своя анимация", &animCustom)) markDisplayPrefsDirty();
      if (b.Button(H(cute_test), "Показать сейчас")) {
        Display_stop();
        bool was = cuteEnabled;
        cuteEnabled = true;
        showRandomCute();
        cuteEnabled = was;
      }
      b.endGroup();
    }
    if (b.beginGroup("Свои символы")) {
      String gv = glyphsHex();
      BSON p;
      p["label"] = "";
      b.Custom("VfdGlyphs", H(glyph_ed), p, &gv);
      if (b.build.granted && b.build.isAction() && b.build.id == H(glyph_ed)) {
        String v = b.build.value.toString();
        if (v.length() > 1 && v[0] == 'S' && glyphsFromHex(v.substring(1))) {
          glyphsUpload();
          markDisplayPrefsDirty();
        }
      }
      b.Paragraph("", "В тексте кадров, сообщений и API символы пишутся как ① ② ③ ④ ⑤ ⑥ ⑦ "
                      "(в редакторе анимаций есть кнопки для вставки).");
      b.endGroup();
    }
    if (b.beginGroup("Редактор анимаций")) {
      if (b.Select(H(anim_slot), "Анимация", "Сердечко;Стрелка;Своя", &editSlot)) b.reload();
      if (editSlot >= ANIM_SLOTS) editSlot = 0;
      String ev = String(animMs[editSlot]) + "\n" + animFrames[editSlot];
      BSON p;
      p["label"] = "Кадры";
      size_t edId = H(anim_ed) + editSlot;
      b.Custom("VfdAnim", edId, p, &ev);
      if (b.build.granted && b.build.isAction() && b.build.id == edId) handleAnimEditor(editSlot, b.build.value.toString());
      if (editSlot < 2 && b.Button(H(anim_reset), "Вернуть стандартную")) {
        animFrames[editSlot] = ANIM_DEFAULT_FRAMES[editSlot];
        animMs[editSlot] = 150;
        animDirty[editSlot] = true;
        markDisplayPrefsDirty();
        b.reload();
      }
      b.endGroup();
    }
    if (b.beginGroup("Яркостные эффекты")) {
      String fv = String(animBreathing ? 1 : animBlinking ? 2 : 0) + ',' + (animationsConstant ? 1 : 0) + ',' +
                  String(animationsIntervalMs / 1000) + ',' + breathMin + ',' + breathMax + ',' + blinkMin + ',' +
                  blinkMax + ',' + baseBrightness();
      BSON p;
      p["label"] = "Предпросмотр";
      b.Custom("VfdFx", H(fx_ed), p, &fv);
      if (b.build.granted && b.build.isAction() && b.build.id == H(fx_ed)) handleFxEditor(b.build.value.toString());
      b.endGroup();
    }
  }

  // ----- Holiday themes -----
  {
    sets::Menu m(b, "Праздники");
    holidayBuild(b);
  }

  // ----- Notifications / API -----
  {
    sets::Menu m(b, "Уведомления");
    if (b.beginGroup("Как показывать")) {
      int fl = notifyFlashes, rp = notifyRepeats;
      if (b.Number(H(nt_flash), "Вспышек перед текстом", &fl, 0, 10)) {
        notifyFlashes = constrain(fl, 0, 10);
        notifySave();
      }
      if (b.Number(H(nt_rep), "Повторить текст, раз", &rp, 1, 5)) {
        notifyRepeats = constrain(rp, 1, 5);
        notifySave();
      }
      if (b.Switch(H(nt_pulse), "Короткий текст пульсирует", &notifyPulse)) notifySave();
      b.Paragraph("", "Так показываются сообщения из Home Assistant и HTTP API: сначала текст мигает на полной "
                      "яркости, потом короткий текст пульсирует, а длинный прокручивается; всё повторяется.");
      b.endGroup();
    }
    if (b.beginGroup("Проверить")) {
      b.Input(H(nt_text), "Текст", &notifyText);
      if (b.Button(H(nt_show), "Показать на часах")) showNotification(notifyText, 4000);
      b.endGroup();
    }
    if (b.beginGroup("HTTP API")) {
      String ip = WiFi.localIP().toString();
      String pass = uiPassIsSet() ? "&pass=ПАРОЛЬ" : "";
      b.Paragraph("", String("Сообщение (русские буквы тоже, длинное прокручивается):\n"
                             "http://") + ip + "/api/show?text=ПРИВЕТ&sec=5" + pass +
                      "\n\nТаймер: http://" + ip + "/api/timer?mode=timer&dur=300&cmd=start" + pass +
                      "\n\nСостояние (JSON): http://" + ip + "/api/status" + (uiPassIsSet() ? "?pass=ПАРОЛЬ" : "") +
                      "\n\nquiet=1: не показывать ночью. center=0: не по центру.");
      b.Paragraph("", String("Home Assistant: в configuration.yaml в раздел rest_command добавьте команду "
                             "vfd_clock с таким url:\n") + "http://" + ip + "/api/show?sec=5" + pass +
                      "&text={{ text | urlencode }}\n\nВызов: действие rest_command.vfd_clock с данными text: \"Стиралка готова\"");
      b.endGroup();
    }
  }

  // ----- Home Assistant (MQTT) -----
  {
    sets::Menu m(b, "Home Assistant");
    if (b.beginGroup("MQTT")) {
      if (b.Switch(H(mq_en), "Подключаться к MQTT", &mqttEnabled)) {
        mqttSave();
        mqttApply();
      }
      if (b.Input(H(mq_host), "Брокер (IP или имя)", &mqttHost)) {
        mqttHost.trim();
        mqttSave();
        mqttApply();
      }
      int port = mqttPort;
      if (b.Number(H(mq_port), "Порт", &port, 1, 65535)) {
        mqttPort = constrain(port, 1, 65535);
        mqttSave();
        mqttApply();
      }
      if (b.Input(H(mq_user), "Пользователь", &mqttUser)) {
        mqttUser.trim();
        mqttSave();
        mqttApply();
      }
      // the stored password is never sent to the browser; an empty field keeps it
      if (b.Pass(H(mq_pass), mqttHasPass() ? "Пароль (задан)" : "Пароль")) {
        mqttSetPass(b.build.value.toString());
        mqttApply();
      }
      b.Label(H(mq_status), "Состояние", mqttStatusText());
      b.endGroup();
    }
    b.Paragraph("", "Брокер: например, дополнение Mosquitto в Home Assistant (порт 1883, логин и пароль "
                    "пользователя Home Assistant). Часы появятся сами: Настройки → Устройства и службы → MQTT → "
                    "«VFD Clock». Там: дисплей (вкл/выкл и яркость), ночной режим, сообщение на часы, "
                    "кнопки таймера, Wi-Fi, время работы и температура на улице.");
  }

  // ----- System -----
  {
    sets::Menu m(b, "Система");
    if (b.beginGroup("Прошивка")) {
      b.Label(H(sys_ver), "Версия", FW_VERSION);
      b.Paragraph("", "Обновление по Wi-Fi: меню ☰ вверху справа → значок облака → выбрать firmware.bin "
                      "(в проекте: firmware/.pio/build/nodemcuv2/firmware.bin). Настройки при обновлении сохраняются.");
      if (b.Button(H(sys_reboot), "Перезагрузить часы")) backupRestartSoon();
      b.endGroup();
    }
    if (b.beginGroup("Резервная копия настроек")) {
      String bv = "";
      BSON p;
      p["label"] = "";
      b.Custom("VfdBackup", H(backup_ed), p, &bv);
      b.endGroup();
    }
    if (b.beginGroup("Доступ")) {
      if (b.Pass(H(ui_pass), uiPassIsSet() ? "Пароль настроек (задан)" : "Пароль настроек (нет)")) {
        uiPassSet(b.build.value.toString());
        b.reload();
      }
      b.Paragraph("", "Пустое поле убирает пароль. Забыли пароль: подключите часы по USB, "
                      "откройте монитор порта (115200) и отправьте команду pass-reset.");
      b.endGroup();
    }
  }

  // ----- Weather -----
  {
    sets::Menu m(b, "Погода");
    if (b.beginGroup("OpenWeatherMap")) {
      if (b.Switch(H(w_en), "Показывать погоду", &weatherEnabled)) {
        weatherPrefs.putBool("enabled", weatherEnabled);
        if (weatherEnabled) {
          weatherFetchRequested = true;   // fetched from loop(), not inside the HTTP handler
          weatherStatus = "обновление...";
        } else {
          weatherTemp = "";
          weatherDesc = "";
          weatherStatus = "выключено";
        }
        b.reload();
      }
      if (weatherEnabled) {
        if (b.Input(H(w_city), "Город", &weatherCity)) {
          weatherCity.trim();
          weatherPrefs.putString("city", weatherCity);
          weatherFetchRequested = true;
        }
        String keyHint = weatherApiKey.length() >= 4 ? String(String("API-ключ (задан, ****") + weatherApiKey.substring(weatherApiKey.length() - 4) + ")") : String("API-ключ");
        if (b.Pass(H(w_key), keyHint)) {
          weatherApiKey = b.build.value.toString();
          weatherApiKey.trim();
          weatherPrefs.putString("api_key", weatherApiKey);
          weatherFetchRequested = true;
        }
        int wi = weatherIntervalMs / 60000;
        if (b.Number(H(w_int), "Обновлять, мин", &wi, 1, 1440)) {
          weatherIntervalMs = constrain(wi, 1, 1440) * 60000UL;
          weatherPrefs.putULong("interval", weatherIntervalMs);
        }
        b.Link("Получить API-ключ на openweathermap.org", "https://home.openweathermap.org/api_keys");
        b.Label(H(w_status), "Статус", weatherStatus);
        if (b.Button(H(w_now), "Обновить сейчас")) {
          weatherFetchRequested = true;
          weatherStatus = "обновление...";
        }
      }
      b.endGroup();
    }
    if (weatherEnabled && b.beginGroup("Как показывать")) {
      String wv = String(weatherShowEvery) + "\n" + weatherHoldMs + "\n" + weatherFmt + "\n" + (weatherPlus ? 1 : 0) + "\n" +
                  (weatherShowDesc ? 1 : 0) + "\n" + weatherLayout + "\n" + (weatherTemp.length() ? 1 : 0) + "\n" +
                  weatherTempC + "\n" + weatherShortEn(weatherDesc) + "\n" + weatherItems + "\n" + weatherLang + "\n" +
                  weatherDescRu + "\n" + weatherFeelsC + "\n" + (int)weatherHum + "\n" + lroundf(weatherWind) + "\n" +
                  weatherPressMm + "\n" + (weatherFcValid ? 1 : 0) + "\n" + weatherFcMin + "\n" + weatherFcMax + "\n" +
                  (weatherDescFull ? 1 : 0) + "\n" + weatherDescRuFull + "\n" + weatherDesc;
      BSON p;
      p["label"] = "Предпросмотр";
      b.Custom("VfdWx", H(wx_ed), p, &wv);
      if (b.build.granted && b.build.isAction() && b.build.id == H(wx_ed)) handleWxEditor(b.build.value.toString());
      b.endGroup();
    }
  }
}
