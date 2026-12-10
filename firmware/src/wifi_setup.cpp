#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <DNSServer.h>
#include "wifi_setup.h"
#include "globals.h"
#include "animations.h"
#include "display.h"
#include "timezones.h"
#include "settings_ui.h"
#include "face.h"
#include "timer.h"
#include "glyphs.h"
#include "holiday.h"
#include "notify.h"

static const char* AP_SSID = "VFD_Config";
static const uint32_t AP_START_DELAY = 30000;   // no link for 30 s -> open config AP
static const uint32_t AP_STOP_DELAY = 60000;    // link is back and AP idle for 1 min -> close AP
// After a drop the SDK reconnects by itself (setAutoReconnect). WiFi.begin() is
// called again only if that has not worked for a while, with a growing pause:
// calling it while an association is in progress (or already up) restarts the
// association, and done every few seconds it kept the clock half-connected.
static const uint32_t STA_RETRY_FIRST = 15000;
static const uint32_t STA_RETRY_MAX = 300000;

static DNSServer dns;
static bool apActive = false;
static uint32_t lostSince = 0;     // when the STA link went down (or boot)
static uint32_t apIdleSince = 0;
static bool wasConnected = false;
static uint32_t lastBegin = 0;     // last WiFi.begin()
static uint32_t retryWait = STA_RETRY_FIRST;
// station state from the SDK events (more reliable than polling WiFi.status())
static volatile bool staUp = false;
static volatile uint8_t lastReason = 0;      // WiFiDisconnectReason of the last drop
static volatile uint32_t disconnects = 0;
static WiFiEventHandler onGotIp, onDisc, onAssoc;
static volatile uint32_t assocAt = 0;      // association done (DHCP may still be pending)
static volatile bool staAssoc = false;     // associated with the router (with or without an IP)
static uint32_t outageUntil = 0;             // "wifi-outage" test: router pretends to be gone

// the last few real drops (connected -> disconnected), for the status page
struct DropEvent {
  time_t at;          // wall clock, 0 if the time was not synced yet
  uint32_t atMs;      // millis() at the drop
  uint8_t reason;     // WiFiDisconnectReason
  uint16_t secs;      // how long the clock was offline (0 = still offline)
};
static const uint8_t DROP_LOG = 5;
static DropEvent drops[DROP_LOG];
static uint32_t dropCount = 0;

static const char* reasonText(uint8_t r) {
  switch (r) {
    case 0: return "";
    case WIFI_DISCONNECT_REASON_NO_AP_FOUND: return "сеть не найдена";
    case WIFI_DISCONNECT_REASON_AUTH_FAIL:
    case WIFI_DISCONNECT_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_DISCONNECT_REASON_HANDSHAKE_TIMEOUT: return "неверный пароль?";
    case WIFI_DISCONNECT_REASON_BEACON_TIMEOUT: return "роутер пропал";
    case WIFI_DISCONNECT_REASON_ASSOC_FAIL:
    case WIFI_DISCONNECT_REASON_AUTH_EXPIRE: return "роутер не пустил";
    case WIFI_DISCONNECT_REASON_ASSOC_LEAVE: return "отключено";
    default: return "сбой связи";
  }
}

// hard: the station sometimes hangs in "connecting" without any event, and a
// plain begin() does not always help; switching the radio off and on does.
static void staBegin(const char* why, bool hard = false) {
  bool test = outageUntil && (int32_t)(millis() - outageUntil) < 0;
  if (hard) {
    WiFi.mode(WIFI_OFF);
    delay(20);
    WiFi.mode(apActive ? WIFI_AP_STA : WIFI_STA);
    if (apActive) WiFi.softAP(AP_SSID);
  }
  // during the outage test the clock looks for a network that does not exist
  WiFi.begin(test ? "vfd-clock-outage-test" : wifiSsid.c_str(), test ? "x" : wifiPass.c_str());
  lastBegin = millis();
  Serial.printf("Wi-Fi: begin (%s), next retry in %lu s if still offline\n", why, (unsigned long)(retryWait / 1000));
}

static void startAP() {
  if (apActive) return;
  WiFi.mode(wifiSsid.length() ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(AP_SSID);
  dns.start(53, "*", WiFi.softAPIP());   // captive portal
  apActive = true;
  apIdleSince = millis();
  Serial.printf("AP \"%s\" started, IP %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
  Display_text(String("AP ") + WiFi.softAPIP().toString(), 1500);
}

static void stopAP() {
  if (!apActive) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apActive = false;
  Serial.println("Config AP stopped");
}

void loadPreferences() {
  preferences.begin("wifi", false);
  wifiSsid = preferences.getString("ssid", "");
  wifiPass = preferences.getString("pass", "");
  ntpServer = preferences.getString("ntp_server", "pool.ntp.org");
  if (preferences.isKey("tz")) {
    tzPosix = preferences.getString("tz", "MSK-3");
    tzIndex = preferences.getUChar("tz_idx", TZ_CUSTOM);
  } else {
    // migrate the old integer offset (hours, UTC+N) to a POSIX string
    int off = preferences.getInt("tz_offset", 3);
    tzIndex = TZ_CUSTOM;
    tzPosix = String("<") + (off >= 0 ? "+" : "-") + (abs(off) < 10 ? "0" : "") + String(abs(off)) +
              ">" + String(-off);
    for (uint8_t i = 0; i < TZ_PRESET_COUNT; i++) {
      if (tzPosix == TZ_PRESETS[i].posix) tzIndex = i;
    }
    if (off == 3) {
      tzIndex = 1;  // Moscow
      tzPosix = TZ_PRESETS[1].posix;
    }
  }

  displayPrefs.begin("display", false);
  bool migrate = !loadDisplayCfg();
  if (migrate) {
    // first boot after 1.x: read the old per-key settings
    brightnessMode = displayPrefs.getUChar("mode", 1);
    dayBrightness = displayPrefs.getUChar("day", 255);
    nightBrightness = displayPrefs.getUChar("night", 60);
    dayStartHour = displayPrefs.getUChar("day_start", 7);
    dayEndHour = displayPrefs.getUChar("day_end", 22);
    for (int i = 0; i < 24; i++) {
      char key[4];
      snprintf(key, sizeof(key), "b%02d", i);
      uint8_t def = (i >= dayStartHour && i < dayEndHour) ? dayBrightness : nightBrightness;
      brightnessCurve[i] = displayPrefs.getUChar(key, def);
    }
    cuteIntervalMs = displayPrefs.getULong("cute_interval", 180000);
    cuteEnabled = displayPrefs.getBool("cute_enabled", true);
    cuteAnimations = displayPrefs.getBool("cute_anim", true);
    animHearts = displayPrefs.getBool("anim_hearts", true);
    animArrow = displayPrefs.getBool("anim_arrow", true);
    animCustom = displayPrefs.getBool("anim_custom", false);
    animBreathing = displayPrefs.getBool("anim_breath", false);
    animBlinking = displayPrefs.getBool("anim_blink", false);
    animationsConstant = displayPrefs.getBool("anim_const", false);
    animationsIntervalMs = displayPrefs.getULong("anim_int", 30000);
    breathMin = displayPrefs.getUChar("breath_min", 40);
    breathMax = displayPrefs.getUChar("breath_max", 255);
    blinkMin = displayPrefs.getUChar("blink_min", 0);
    blinkMax = displayPrefs.getUChar("blink_max", 255);
  }
  for (uint8_t i = 0; i < ANIM_SLOTS; i++) {
    animFrames[i] = displayPrefs.getString(ANIM_KEY_F[i], ANIM_DEFAULT_FRAMES[i]);
    animMs[i] = constrain(displayPrefs.getUShort(ANIM_KEY_MS[i], 150), 50, 1000);
  }
  if (migrate) saveDisplayPrefs();   // write the single record once
  faceLoad();
  timerLoad();
  glyphsLoad();
  holidayLoad();
  notifyLoad();
  if (cuteIntervalMs < 60000) cuteIntervalMs = 60000;
  if (animationsIntervalMs < 1000) animationsIntervalMs = 1000;

  weatherPrefs.begin("weather", false);
  weatherApiKey = weatherPrefs.getString("api_key", "");
  weatherCity = weatherPrefs.getString("city", "Moscow");
  weatherEnabled = weatherPrefs.getBool("enabled", false);
  weatherIntervalMs = weatherPrefs.getULong("interval", 600000);
  weatherShowEvery = weatherPrefs.getUChar("show_freq", 1);
  if (weatherIntervalMs < 60000) weatherIntervalMs = 60000;
  if (weatherShowEvery == 0) weatherShowEvery = 1;
  weatherHoldMs = constrain(weatherPrefs.getUShort("hold_ms", 2500), 1000, 8000);
  weatherFmt = min<uint8_t>(weatherPrefs.getUChar("fmt", 0), 2);
  weatherPlus = weatherPrefs.getBool("plus", false);
  weatherShowDesc = weatherPrefs.getBool("desc", true);
  weatherLayout = min<uint8_t>(weatherPrefs.getUChar("layout", 0), 1);
  weatherItems = weatherPrefs.getUChar("items", 0);
  weatherLang = min<uint8_t>(weatherPrefs.getUChar("lang", 0), 1);
  weatherDescFull = weatherPrefs.getBool("desc_full", false);
  // the old firmware stored a placeholder key as default
  if (weatherApiKey == "YOUR_OPENWEATHERMAP_API_KEY") weatherApiKey = "";
}

void wifiSetup() {
  WiFi.persistent(false);       // credentials live in Preferences, avoid extra flash writes
  WiFi.setAutoReconnect(true);
  // mains powered: no modem sleep (it makes some routers drop or ignore the clock)
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.hostname("vfd-clock");
  onGotIp = WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP&) { staUp = true; });
  onAssoc = WiFi.onStationModeConnected([](const WiFiEventStationModeConnected&) {
    assocAt = millis();
    staAssoc = true;
  });
  onDisc = WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected& e) {
    staUp = false;
    staAssoc = false;
    lastReason = e.reason;
    disconnects++;
  });
  lostSince = millis();
  if (wifiSsid.length() == 0) {
    Serial.println("No Wi-Fi credentials, starting config AP");
    startAP();
    return;
  }
  // Start from a clean radio: the SDK may already be auto-connecting with a
  // configuration stored in flash by older firmware, and that first association
  // then never got an IP from the router.
  WiFi.setAutoConnect(false);
  WiFi.disconnect(false);
  WiFi.mode(WIFI_OFF);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  lastBegin = millis();
  retryWait = STA_RETRY_FIRST;
  Serial.printf("Connecting to %s\n", wifiSsid.c_str());
}

void wifiReconnect() {
  WiFi.disconnect();
  wasConnected = false;
  lostSince = millis();
  if (wifiSsid.length() == 0) {
    startAP();
    return;
  }
  WiFi.mode(apActive ? WIFI_AP_STA : WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  lastBegin = millis();
  retryWait = STA_RETRY_FIRST;
  Serial.printf("Reconnecting to %s\n", wifiSsid.c_str());
}

void wifiTick() {
  if (apActive) dns.processNextRequest();

  bool connected = staUp && WiFi.localIP().isSet();
  if (connected && !wasConnected) {
    Serial.printf("Wi-Fi connected, IP %s, channel %d\n", WiFi.localIP().toString().c_str(), WiFi.channel());
    Display_text(String("IP ") + WiFi.localIP().toString(), 1500);
    apIdleSince = millis();
    retryWait = STA_RETRY_FIRST;
  }
  if (connected && !wasConnected && dropCount) {
    DropEvent& d = drops[(dropCount - 1) % DROP_LOG];
    if (!d.secs) d.secs = max<uint32_t>(1, (millis() - d.atMs) / 1000);
  }
  if (!connected && wasConnected) {
    DropEvent& d = drops[dropCount % DROP_LOG];
    d.atMs = millis();
    d.at = timeSynced ? time(nullptr) : 0;
    d.reason = lastReason;
    d.secs = 0;
    dropCount++;
    Serial.printf("Wi-Fi link lost (reason %u: %s)\n", lastReason, reasonText(lastReason));
    lostSince = millis();
    lastBegin = millis();   // give the SDK's own reconnect a chance first
    retryWait = STA_RETRY_FIRST;
  }
  wasConnected = connected;

  static uint32_t loggedAssoc = 0;
  if (assocAt != loggedAssoc) {
    loggedAssoc = assocAt;
    Serial.printf("Wi-Fi: associated with the router, waiting for DHCP (%lu ms after begin)\n",
                  (unsigned long)(assocAt - lastBegin));
  }

  // log every failed attempt with its reason (at most one line every 2 s)
  static uint32_t loggedDisc = 0, lastDiscLog = 0;
  if (disconnects != loggedDisc && millis() - lastDiscLog >= 2000) {
    Serial.printf("Wi-Fi: disconnected x%lu (reason %u: %s), status %d, mode %d\n",
                  (unsigned long)(disconnects - loggedDisc), lastReason, reasonText(lastReason),
                  (int)WiFi.status(), (int)WiFi.getMode());
    loggedDisc = disconnects;
    lastDiscLog = millis();
  }

  // outage test over: the "router" is back
  if (outageUntil && (int32_t)(millis() - outageUntil) >= 0) {
    outageUntil = 0;
    retryWait = STA_RETRY_FIRST;
    staBegin("outage test over");
  }

  // Associated but no IP for 15 s: such an association never got an address in
  // tests (re-asking DHCP did not help); a clean radio restart does.
  if (!connected && staAssoc) {
    if (millis() - assocAt >= 15000 && millis() - lastBegin >= 15000) {
      Serial.println("Wi-Fi: associated but no IP for 15 s, restarting the radio");
      staAssoc = false;
      staBegin("no IP, radio restart", true);
    }
  }
  // Not even associated: begin again with a growing pause, and leave the radio
  // alone while someone uses the config AP.
  else if (!connected && wifiSsid.length() && millis() - lastBegin >= retryWait &&
           !(apActive && WiFi.softAPgetStationNum() > 0)) {
    retryWait = min<uint32_t>(retryWait * 2, STA_RETRY_MAX);
    staBegin("still offline, radio restart", true);
  }

  if (!connected && !apActive && millis() - lostSince >= AP_START_DELAY) {
    startAP();   // keep the clock reachable; the station keeps trying in AP+STA mode
  }

  if (apActive && connected) {
    if (WiFi.softAPgetStationNum() > 0) {
      apIdleSince = millis();
    } else if (millis() - apIdleSince >= AP_STOP_DELAY) {
      stopAP();
    }
  }
}

void wifiDebugDrop() {
  Serial.println("Wi-Fi test: dropping the link (settings kept)");
  wifi_station_disconnect();
}

void wifiDebugScan() {
  int n = WiFi.scanNetworks(false, true);
  Serial.printf("Wi-Fi scan: %d networks\n", n);
  for (int i = 0; i < n; i++) {
    Serial.printf("  %-24s ch %2d  %4d dBm  enc %d  %s%s\n", WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i),
                  WiFi.encryptionType(i), WiFi.BSSIDstr(i).c_str(), WiFi.SSID(i) == wifiSsid ? "  <- ours" : "");
  }
  WiFi.scanDelete();
}

void wifiDebugOutage(uint32_t seconds) {
  Serial.printf("Wi-Fi test: router 'gone' for %lu s (RAM only, settings kept)\n", (unsigned long)seconds);
  outageUntil = millis() + seconds * 1000;
  staBegin("outage test");
}

bool wifiApActive() {
  return apActive;
}

static const char* signalWord(int rssi) {
  if (rssi >= -55) return "отлично";
  if (rssi >= -67) return "хорошо";
  if (rssi >= -75) return "средне";
  return "слабо";
}

// Short enough for a phone screen; drops have their own row (wifiDropsText).
String wifiStatusText() {
  String s;
  if (staUp && WiFi.localIP().isSet()) {
    int rssi = WiFi.RSSI();
    s = WiFi.SSID() + " · " + String(rssi) + " dBm · " + signalWord(rssi);
  } else if (wifiSsid.length()) {
    s = String("нет связи с ") + wifiSsid;
    const char* why = reasonText(lastReason);
    if (*why) s += String(" (") + why + ")";
  } else {
    s = "сеть не задана";
  }
  if (apActive) s += String(" · точка доступа ") + WiFi.softAPIP().toString();
  return s;
}

// Short values for a phone screen: "2 за сутки · 21:12 · 8 с"; "" if none in 24 h
String wifiDropsText() {
  uint8_t recent = 0;
  for (uint8_t i = 0; i < min<uint32_t>(dropCount, DROP_LOG); i++)
    if (millis() - drops[i].atMs < 86400000UL) recent++;
  if (!recent) return "";
  const DropEvent& d = drops[(dropCount - 1) % DROP_LOG];
  String s = String(recent) + (recent >= DROP_LOG ? "+" : "") + " за сутки · ";
  if (d.at) {
    struct tm t;
    localtime_r(&d.at, &t);
    char hm[8];
    snprintf(hm, sizeof(hm), "%02d:%02d", t.tm_hour, t.tm_min);
    s += hm;
  } else {
    s += String((millis() - d.atMs) / 60000) + " мин назад";
  }
  s += d.secs ? String(" · ") + d.secs + " с" : String(" · сейчас");
  return s;
}

// reason of the last drop in plain words, "" if no drop in 24 h
String wifiDropReason() {
  if (!dropCount || millis() - drops[(dropCount - 1) % DROP_LOG].atMs >= 86400000UL) return "";
  const char* why = reasonText(drops[(dropCount - 1) % DROP_LOG].reason);
  return *why ? String(why) : String("неизвестно");
}
