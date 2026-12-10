#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>
#include <Preferences.h>
#include <SettingsESP.h>
#include <vector>

#define FW_VERSION "2.2.2"

extern Preferences preferences;   // namespace "wifi": Wi-Fi + time
extern Preferences weatherPrefs;  // namespace "weather"
extern Preferences displayPrefs;  // namespace "display"
extern SettingsESP settings;

// ---- Wi-Fi / time ----
extern String wifiSsid;
extern String wifiPass;
extern String tzPosix;     // POSIX TZ string, e.g. "MSK-3"
extern uint8_t tzIndex;    // index in the zone list (last = custom)
extern String ntpServer;
extern bool timeSynced;
extern uint32_t lastSyncMs;

// ---- Brightness ----
extern uint8_t brightnessMode;  // 0=Manual, 1=Day/Night, 2=Curve
extern uint8_t dayBrightness;
extern uint8_t nightBrightness;
extern uint8_t dayStartHour;
extern uint8_t dayEndHour;
extern uint8_t brightnessCurve[24];

// ---- Cute messages / animations ----
extern uint32_t lastCuteMsg;
extern uint32_t cuteIntervalMs;
extern bool cuteEnabled;
extern bool cuteAnimations;
extern bool animHearts;
extern bool animArrow;
extern bool animCustom;
extern bool animBreathing;
extern bool animBlinking;
extern bool animationsConstant;
extern uint32_t animationsIntervalMs;
extern uint8_t breathMin;
extern uint8_t breathMax;
extern uint8_t blinkMin;
extern uint8_t blinkMax;
extern uint32_t lastAnimation;
// Editable frame animations: 0 = hearts, 1 = arrow, 2 = custom.
// Frames are joined with '|', leading spaces position the text.
#define ANIM_SLOTS 3
extern String animFrames[ANIM_SLOTS];
extern uint16_t animMs[ANIM_SLOTS];
extern const char* const ANIM_DEFAULT_FRAMES[ANIM_SLOTS];

// ---- Weather ----
extern String weatherTemp;
extern String weatherDesc;
extern String weatherStatus;   // last result for the web UI
extern String weatherApiKey;
extern String weatherCity;
extern bool weatherEnabled;
extern uint32_t weatherIntervalMs;
extern uint8_t weatherShowEvery;
extern int16_t weatherTempC;      // last temperature, valid if weatherTemp is not empty
extern uint16_t weatherHoldMs;    // how long each short item stays on the display
extern uint8_t weatherFmt;        // 0 = "-4°C", 1 = "-4°", 2 = "-4C"
extern bool weatherPlus;          // "+" before warm temperatures
extern bool weatherShowDesc;      // show the description ("Clouds")
extern uint8_t weatherLayout;     // 0 = temperature, then description; 1 = one line
// extra items: bit 1 feels like, 2 humidity, 3 wind, 4 pressure, 5 forecast (12 h min..max)
#define WX_FEELS (1 << 1)
#define WX_HUM (1 << 2)
#define WX_WIND (1 << 3)
#define WX_PRESS (1 << 4)
#define WX_FORECAST (1 << 5)
extern uint8_t weatherItems;
extern uint8_t weatherLang;       // description: 0 = Russian, 1 = English ("Clouds")
extern bool weatherDescFull;      // description: false = short (fits 8 characters), true = OpenWeatherMap's own (may scroll)
extern String weatherDescRu;      // short Russian description for the display (TXT_WX_CONDITIONS)
extern String weatherDescRuFull;  // OpenWeatherMap description with lang=ru
extern int16_t weatherFeelsC;
extern int8_t weatherHum;         // %
extern float weatherWind;         // m/s
extern int16_t weatherPressMm;    // mmHg
extern bool weatherFcValid;
extern int16_t weatherFcMin, weatherFcMax;   // next 12 hours
extern bool weatherFetchRequested;

// ---- Display prefs debounce ----
extern bool displayPrefsDirty;
extern uint32_t displayPrefsChanged;
extern const uint32_t PREFS_SAVE_DELAY;

// ---- Helpers implemented in the main sketch ----
uint8_t baseBrightness();
bool displayIsOff();        // display sleeps (night mode or switched off)
extern bool displayUserOff; // switched off from Home Assistant (not saved)   // brightness the clock should have right now
void applyTimeConfig();     // (re)apply TZ + NTP server

#endif // GLOBALS_H
