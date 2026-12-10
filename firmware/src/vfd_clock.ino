// VFD desk clock: Futaba 8-MD-06INKM + Wemos D1 mini (ESP8266).
// The file name is historical; the target board is ESP8266.
#if !defined(ESP8266)
#error "This firmware targets ESP8266 (Wemos D1 mini / nodemcuv2)"
#endif

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <coredecls.h>   // settimeofday_cb
#include <time.h>
#include <Ticker.h>
#include "globals.h"
#include "vfd.h"
#include "display.h"
#include "wifi_setup.h"
#include "weather.h"
#include "animations.h"
#include "settings_ui.h"
#include "anim_editor_js.h"
#include "face.h"
#include "digitflip.h"
#include "backup.h"
#include "timer.h"
#include "api.h"
#include "glyphs.h"
#include "mqtt.h"
#include "holiday.h"

Preferences preferences;
Preferences weatherPrefs;
Preferences displayPrefs;
SettingsESP settings("VFD Clock");

String wifiSsid = "";
String wifiPass = "";
String tzPosix = "MSK-3";
uint8_t tzIndex = 1;
String ntpServer = "pool.ntp.org";
bool timeSynced = false;
uint32_t lastSyncMs = 0;

uint8_t brightnessMode = 1;
uint8_t dayBrightness = 255;
uint8_t nightBrightness = 60;
uint8_t dayStartHour = 7;
uint8_t dayEndHour = 22;
uint8_t brightnessCurve[24];

uint32_t lastCuteMsg = 0;
uint32_t cuteIntervalMs = 180000;
bool cuteEnabled = true;
bool cuteAnimations = true;
bool animHearts = true;
bool animArrow = true;
bool animCustom = false;
bool animBreathing = false;
bool animBlinking = false;
bool animationsConstant = false;
uint32_t animationsIntervalMs = 30000;
uint8_t breathMin = 40;
uint8_t breathMax = 255;
uint8_t blinkMin = 0;
uint8_t blinkMax = 255;
uint32_t lastAnimation = 0;
String animFrames[ANIM_SLOTS];
uint16_t animMs[ANIM_SLOTS] = {150, 150, 150};
const char* const ANIM_DEFAULT_FRAMES[ANIM_SLOTS] = {
  "<3| <3|  <3|   <3|    <3|     <3|      <3|     <3|    <3|   <3|  <3| <3",
  "->| ->|  ->|   ->|    ->|     ->|      ->",
  "",
};

String weatherTemp = "";
String weatherDesc = "";
String weatherStatus = "выключено";
String weatherApiKey = "";
String weatherCity = "";
bool weatherEnabled = false;
uint32_t weatherIntervalMs = 600000;
uint8_t weatherShowEvery = 1;
int16_t weatherTempC = 0;
uint16_t weatherHoldMs = 2500;
uint8_t weatherFmt = 0;
bool weatherPlus = false;
bool weatherShowDesc = true;
uint8_t weatherLayout = 0;
uint8_t weatherItems = 0;
uint8_t weatherLang = 0;
bool weatherDescFull = false;
String weatherDescRu = "";
String weatherDescRuFull = "";
int16_t weatherFeelsC = 0;
int8_t weatherHum = 0;
float weatherWind = 0;
int16_t weatherPressMm = 0;
bool weatherFcValid = false;
int16_t weatherFcMin = 0, weatherFcMax = 0;
bool weatherFetchRequested = false;

bool displayPrefsDirty = false;
uint32_t displayPrefsChanged = 0;
const uint32_t PREFS_SAVE_DELAY = 3000;   // save once the user stopped moving sliders

static uint32_t lastWeatherUpdate = 0;
static int lastWeatherMinute = -1;
static time_t lastShownTime = 0;
static int lastDateMinute = -1;
static bool nightNow = false;      // night mode window is active
static bool displayOff = false;    // display is in standby
bool displayUserOff = false;
static char ntpBuf[64];   // lwIP SNTP keeps the pointer, so it must stay valid

// Some calls can block loop() for seconds (a stuck browser connection in the
// web server waits up to 5 s for an ACK, the HTTPS weather request, flash
// writes). While loop() is inside one of them, a timer keeps the seconds
// running. The timer callback only runs while loop() yields inside the
// blocking call, never in the middle of an SPI command.
static Ticker clockKeeper;
static volatile bool loopBlocked = false;

// ---------------------------------------------------------------------------

static bool localNow(struct tm& t) {
  if (!timeSynced) return false;
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return true;
}

bool displayIsOff() {
  return displayOff;
}

uint8_t baseBrightness() {
  struct tm t;
  if (brightnessMode == 0 || !localNow(t)) return dayBrightness;
  int h = t.tm_hour;
  if (brightnessMode == 1) {
    bool day = (dayStartHour <= dayEndHour)
                   ? (h >= dayStartHour && h < dayEndHour)
                   : (h >= dayStartHour || h < dayEndHour);   // e.g. 20..06
    return day ? dayBrightness : nightBrightness;
  }
  return brightnessCurve[h];
}

void applyTimeConfig() {
  ntpServer.trim();
  if (ntpServer.length() == 0) ntpServer = "pool.ntp.org";
  strlcpy(ntpBuf, ntpServer.c_str(), sizeof(ntpBuf));
  const char* fallback = strcmp(ntpBuf, "pool.ntp.org") ? "pool.ntp.org" : "time.google.com";
  configTime(tzPosix.c_str(), ntpBuf, fallback);
  Serial.printf("TZ=%s NTP=%s\n", tzPosix.c_str(), ntpBuf);
}

// Draws the time if the second changed. Safe to call from the clock keeper.
static bool drawTime(struct tm& t, bool animate = true) {
  time_t now = time(nullptr);
  if (now == lastShownTime) return false;
  bool faceWasShown = lastShownTime != 0;   // 0: something else was on the display
  lastShownTime = now;
  if (!localNow(t)) {
    // blink dashes until the first NTP sync instead of showing a fake 00:00
    VFD_writeStr(0, (now & 1) ? "--:--:--" : "--------");
    return false;
  }
  char buf[9];
  faceFormat(t, buf);
  flipAbort();
  // holiday theme: decorations, or the countdown instead of the face; the
  // CGRAM codes it needs are in place before the text goes out
  uint8_t bank = holidayFace(t, buf);
  glyphsUse(bank);
  char old[DIGITS];
  VFD_shown(old);
  // animated digit change, only from one clock face to the next
  if (!(animate && faceWasShown && !nightNow && bank != GB_THEME && flipStart(old, buf, face.anim)))
    VFD_writeStr(0, buf);
  return true;
}

static void keepClock() {
  if (loopBlocked && !Display_busy() && !VFD_busy() && !timerShowing()) {
    struct tm t;
    drawTime(t, false);   // no animation from the timer callback
  }
}

static void drawClock() {
  struct tm t;
  if (!drawTime(t)) return;
  if (nightNow) return;   // nothing is shown at night
  if (holidayQuiet()) return;   // the New Year countdown keeps the display
  // the date every N minutes, at second 30 (the weather uses second 0)
  if (face.dateEvery && t.tm_sec >= 30 && t.tm_sec < 33 && t.tm_min % face.dateEvery == 0 &&
      t.tm_min != lastDateMinute) {
    lastDateMinute = t.tm_min;
    Display_text(faceDate(t, face.dateFmt), 3000, true);
    return;
  }
  // weather every N minutes, at second 0..2
  if (weatherEnabled && weatherTemp.length() && t.tm_sec < 3 &&
      t.tm_min % weatherShowEvery == 0 && t.tm_min != lastWeatherMinute) {
    lastWeatherMinute = t.tm_min;
    queueWeather(weatherTempC);
  }
}

// ---------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("Starting VFD clock " FW_VERSION);

  VFD_init();
  randomSeed(RANDOM_REG32);

  loadPreferences();
  VFD_forceBrightness(baseBrightness());

  settimeofday_cb([](bool fromSntp) {
    if (fromSntp) {
      timeSynced = true;
      lastSyncMs = millis();
    }
  });
  applyTimeConfig();

  wifiSetup();

  settings.setVersion(FW_VERSION);
  settings.setProjectInfo("VFD Clock");
  settings.onBuild(buildSettings);
  settings.onUpdate(updateSettings);
  settings.setCustom(ANIM_EDITOR_JS, strlen_P(ANIM_EDITOR_JS));
  uiPassLoad();
  mqttLoad();
  settings.begin(false, "vfd-clock");   // http://vfd-clock.local
  backupBegin(settings.server);         // /backup, /restore
  apiBegin(settings.server);            // /api/show, /api/timer, /api/status

  displayWelcome();
  clockKeeper.attach_ms(100, keepClock);
  lastCuteMsg = millis();
  lastAnimation = millis();
  weatherFetchRequested = weatherEnabled;
}

// USB serial commands (115200): "pass-reset" removes the web UI password;
// "wifi-drop" and "wifi-outage <s>" test the Wi-Fi recovery.
static void serialCommands() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      line.trim();
      if (line == "pass-reset") {
        uiPassSet("");
        Serial.println("Web UI password removed");
      } else if (line == "wifi-scan") {
        wifiDebugScan();
      } else if (line == "wifi-drop") {
        wifiDebugDrop();
      } else if (line.startsWith("wifi-outage")) {
        wifiDebugOutage(constrain(line.substring(11).toInt(), 5L, 600L));
      } else if (line.length()) {
        Serial.println("Commands: pass-reset, wifi-scan, wifi-drop, wifi-outage <seconds>");
      }
      line = "";
    } else if (line.length() < 32) {
      line += c;
    }
  }
}

void loop() {
  uint32_t t0 = millis();
  serialCommands();
  backupTick();
  // the manual recommends refreshing the display setup now and then (noise)
  static uint32_t lastRefresh = 0;
  if (millis() - lastRefresh >= 600000UL && !VFD_fading()) {
    lastRefresh = millis();
    VFD_refreshSetup();
    glyphsUpload();
  }
  loopBlocked = true;
  settings.tick();
  loopBlocked = false;
  uint32_t tWeb = millis() - t0;
  wifiTick();
  VFD_tick();
  // a message or the timer takes the display: finish a digit flip first, so
  // the user characters are back in CGRAM before anything else is drawn
  if (flipActive() && (Display_busy() || timerShowing())) flipAbort();
  flipTick();
  Display_tick();
  timerTick();

  // night mode: the display sleeps, but wakes for anything queued on it
  {
    struct tm nt;
    nightNow = localNow(nt) && faceNightHour(nt.tm_hour);
    bool off = (nightNow || displayUserOff) && !Display_busy() && !timerShowing();
    if (off != displayOff) {
      displayOff = off;
      VFD_standby(off);
      if (!off) lastShownTime = 0;
      Serial.printf("Display %s\n", off ? "off" : "on");
    }
  }
  if (!nightNow) runAnimations();

  // brightness follows the schedule whenever nothing else controls it
  if (!Display_busy() && !brightnessAnimationActive()) {
    uint8_t b = baseBrightness();
    if (b != VFD_targetBrightness()) VFD_brightness(b);
  }

  // The HTTPS request blocks for 1-3 s, so do not run the periodic update
  // while the web UI is open (an explicit "update now" still runs).
  uint32_t tW = millis();
  if (weatherEnabled && WiFi.status() == WL_CONNECTED &&
      (weatherFetchRequested ||
       (millis() - lastWeatherUpdate >= weatherIntervalMs && !settings.focused()))) {
    weatherFetchRequested = false;
    lastWeatherUpdate = millis();
    loopBlocked = true;
    fetchWeather();
    loopBlocked = false;
  }
  tW = millis() - tW;

  // MQTT (Home Assistant); a connection attempt blocks for at most a few seconds
  loopBlocked = true;
  mqttTick();
  loopBlocked = false;

  holidayTick();   // theme animations, the midnight celebration

  if (cuteEnabled && timeSynced && !nightNow && !timerShowing() && !Display_busy() && !holidayQuiet() &&
      millis() - lastCuteMsg >= cuteIntervalMs) {
    lastCuteMsg = millis();
    showRandomCute();
  }

  uint32_t tSave = millis();
  if (displayPrefsDirty && millis() - displayPrefsChanged >= PREFS_SAVE_DELAY) {
    displayPrefsDirty = false;
    loopBlocked = true;
    saveDisplayPrefs();
    loopBlocked = false;
  }
  tSave = millis() - tSave;

  if (!Display_busy()) {
    if (timerShowing()) {
      glyphsUse(GB_USER);
      timerDraw();
      lastShownTime = 0;   // redraw the clock right after the timer stops
    } else {
      drawClock();
    }
  } else {
    lastShownTime = 0;   // redraw right after the sequence ends
  }

  uint32_t total = millis() - t0;
  if (total > 150) {
    Serial.printf("[stall] loop %lu ms (web %lu, weather %lu, save %lu), heap %u\n",
                  (unsigned long)total, (unsigned long)tWeb, (unsigned long)tW,
                  (unsigned long)tSave, ESP.getFreeHeap());
  }
}
