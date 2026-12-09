#include "holiday.h"
#include "globals.h"
#include "glyphs.h"
#include "display.h"
#include "face.h"
#include "timer.h"
#include "settings_ui.h"
#include "vfd.h"

// ---------------------------------------------------------------------------
// Theme table (PROGMEM). Glyphs: 5 columns, bit 0 = top row.

enum : uint8_t { HF_MIDNIGHT = 1 };   // countdown in the last hour before the day, celebration at 00:00

struct HolidayDef {
  char key[10];            // CSS class suffix (VfdHoliday widget), /api/status
  char name[24];           // UTF-8, settings page
  uint8_t fromD, fromM, toD, toM;   // default window
  uint8_t dayD, dayM;      // the holiday itself: greetings switch, countdown
  uint8_t flags;
  uint8_t deco;            // symbol code (1..7) at the free ends of the face without seconds
  uint8_t sym[7][5];       // GB_THEME: codes 1..7
  uint8_t sep[2][5];       // in place of the colons, phase 0 / 1 ("colon off")
  uint8_t fall[7][5];      // GB_FALL: particles, shifted down one row per frame
  const char* before[2];   // display greetings before the day (PROGMEM, ①..⑦ = sym, %Y year, %D days)
  const char* after[2];    // from the day on
  const char* webBefore;   // web banner text
  const char* webAfter;
};

static const char NY_B0[] PROGMEM = "①С НАСТУПАЮЩИМ НОВЫМ ГОДОМ!①";
static const char NY_B1[] PROGMEM = "④ДО НОВОГО ГОДА %D ДН.④";
static const char NY_A0[] PROGMEM = "①С НОВЫМ %Y ГОДОМ!①";
static const char NY_A1[] PROGMEM = "⑥С ПРАЗДНИКАМИ!⑥";
static const char NY_WB[] PROGMEM = "С наступающим %Y! До Нового года %D дн.";
static const char NY_WA[] PROGMEM = "С Новым %Y годом!";

static const HolidayDef THEMES[] PROGMEM = {
  {
    "newyear", "Новый год", 20, 12, 10, 1, 1, 1, HF_MIDNIGHT, 1,
    // tree, snowflake, star, gift, bell, snowman, bauble
    {{0x24, 0x36, 0x7F, 0x36, 0x24}, {0x22, 0x14, 0x7F, 0x14, 0x22}, {0x24, 0x1C, 0x0F, 0x1C, 0x24},
     {0x7C, 0x45, 0x7E, 0x45, 0x7C}, {0x10, 0x1E, 0x5F, 0x1E, 0x10}, {0x30, 0x4A, 0x4D, 0x4A, 0x30},
     {0x1C, 0x3A, 0x3F, 0x3E, 0x1C}},
    // small snowflake / its centre
    {{0x14, 0x08, 0x3E, 0x08, 0x14}, {0x00, 0x08, 0x1C, 0x08, 0x00}},
    // snow: three flakes per character, different in each
    {{0x09, 0x00, 0x40, 0x00, 0x00}, {0x00, 0x08, 0x00, 0x20, 0x02}, {0x04, 0x00, 0x04, 0x00, 0x01},
     {0x00, 0x20, 0x08, 0x00, 0x02}, {0x00, 0x00, 0x42, 0x08, 0x00}, {0x40, 0x00, 0x10, 0x02, 0x00},
     {0x04, 0x40, 0x00, 0x04, 0x00}},
    {NY_B0, NY_B1}, {NY_A0, NY_A1}, NY_WB, NY_WA,
  },
};
static const uint8_t THEME_COUNT = sizeof(THEMES) / sizeof(THEMES[0]);
#define HOL_MAX 8   // date windows the settings record keeps (room for more themes)

static_assert(THEME_COUNT <= HOL_MAX, "more themes than date windows in HolidayCfg");

// ---------------------------------------------------------------------------
// Settings: one record "hol" in displayPrefs.

struct __attribute__((packed)) HolidayCfg {
  uint8_t ver;
  uint8_t mode;              // 0 off, 1 by the calendar, 2 + i = always theme i
  uint8_t deco;              // decorate the clock face
  uint8_t every;             // theme animation every N minutes, 0 = never
  uint8_t midnight;          // countdown and celebration
  uint8_t web;               // web UI look and banner
  uint8_t win[HOL_MAX][4];   // from day, month, to day, month; 0 = the theme's default
};
static HolidayCfg cfg = {1, 1, 1, 20, 1, 1, {}};
static HolidayCfg savedCfg;

void holidayLoad() {
  HolidayCfg c = cfg;
  size_t len = displayPrefs.getBytesLength("hol");
  if (len >= 6 && len <= sizeof(c)) {
    displayPrefs.getBytes("hol", &c, len);
    if (c.ver == 1) cfg = c;
  }
  if (cfg.mode > 1 + THEME_COUNT) cfg.mode = 1;
  savedCfg = cfg;
}

void holidaySaveIfChanged() {
  if (memcmp(&cfg, &savedCfg, sizeof(cfg)) == 0) return;
  displayPrefs.putBytes("hol", &cfg, sizeof(cfg));
  savedCfg = cfg;
}

// ---------------------------------------------------------------------------
// Calendar

static uint8_t rd(const uint8_t* p) { return pgm_read_byte(p); }

static void windowOf(uint8_t i, uint8_t w[4]) {
  const HolidayDef* d = &THEMES[i];
  bool own = cfg.win[i][0] && cfg.win[i][1] && cfg.win[i][2] && cfg.win[i][3];
  w[0] = own ? cfg.win[i][0] : rd(&d->fromD);
  w[1] = own ? cfg.win[i][1] : rd(&d->fromM);
  w[2] = own ? cfg.win[i][2] : rd(&d->toD);
  w[3] = own ? cfg.win[i][3] : rd(&d->toM);
}

static bool inWindow(uint8_t i, const struct tm& t) {
  uint8_t w[4];
  windowOf(i, w);
  int from = w[1] * 32 + w[0], to = w[3] * 32 + w[2], now = (t.tm_mon + 1) * 32 + t.tm_mday;
  return from <= to ? (now >= from && now <= to) : (now >= from || now <= to);   // over New Year
}

// Days from t's date to the next day/month (0 = today); *year = that date's year.
static int daysUntil(const struct tm& t, uint8_t d, uint8_t m, int* year = nullptr) {
  struct tm a = t;
  a.tm_hour = 12;
  a.tm_min = a.tm_sec = 0;
  a.tm_isdst = -1;
  time_t ta = mktime(&a);
  int y = t.tm_year;
  if (m - 1 < t.tm_mon || (m - 1 == t.tm_mon && d < t.tm_mday)) y++;
  struct tm b = a;
  b.tm_year = y;
  b.tm_mon = m - 1;
  b.tm_mday = d;
  b.tm_isdst = -1;
  time_t tb = mktime(&b);
  if (year) *year = y + 1900;
  return (int)((tb - ta + 43200) / 86400);
}

static int8_t activeIdx = -1;
static time_t activeAt = 0;
static uint8_t activeMode = 255;

int8_t holidayActive() {
  if (!timeSynced || cfg.mode == 0) return -1;
  if (cfg.mode >= 2) return cfg.mode - 2 < THEME_COUNT ? cfg.mode - 2 : -1;
  time_t now = time(nullptr);
  if (now == activeAt && activeMode == cfg.mode) return activeIdx;   // once a second is enough
  struct tm t;
  localtime_r(&now, &t);
  activeIdx = -1;
  for (uint8_t i = 0; i < THEME_COUNT; i++)
    if (inWindow(i, t)) {
      activeIdx = i;
      break;
    }
  activeAt = now;
  activeMode = cfg.mode;
  return activeIdx;
}

const char* holidayKey() {
  static char key[10];
  int8_t a = holidayActive();
  if (a < 0) return "";
  memcpy_P(key, THEMES[a].key, sizeof(key));
  return key;
}

// Before the holiday (greetings "С наступающим") or on/after it.
static bool beforeDay(uint8_t i, const struct tm& t, int* days, int* year) {
  const HolidayDef* d = &THEMES[i];
  uint8_t w[4];
  windowOf(i, w);
  int dd = daysUntil(t, rd(&d->dayD), rd(&d->dayM), year);
  if (days) *days = dd;
  bool before = dd > 0 && dd <= daysUntil(t, w[2], w[3]);
  if (!before && year && dd > 0) *year -= 1;   // after the day: the year that has begun
  return before;
}

// %Y -> year, %D -> days left
static String expand(PGM_P p, int year, int days) {
  String s = FPSTR(p);
  s.replace("%Y", String(year));
  s.replace("%D", String(days));
  return s;
}

// ---------------------------------------------------------------------------
// CGRAM

static int8_t glyphTheme = 0;   // theme whose symbols the banks lend

bool holidayGlyph(uint8_t bank, uint8_t code, uint8_t out[5]) {
  if (glyphTheme < 0 || glyphTheme >= THEME_COUNT || code < 1 || code > 7) return false;
  const HolidayDef* d = &THEMES[glyphTheme];
  if (bank == GB_THEME) {
    memcpy_P(out, d->sym[code - 1], 5);
    return true;
  }
  if (bank == GB_FACE0 || bank == GB_FACE1) {
    if (code == 7) {
      memcpy_P(out, d->sep[bank == GB_FACE1], 5);
      return true;
    }
    if (code == 5) {
      memcpy_P(out, d->sym[constrain(rd(&d->deco), 1, 7) - 1], 5);
      return true;
    }
    return false;   // 1..4 and 6 stay the user's (a digit flip borrows them)
  }
  if (bank >= GB_FALL && bank < GB_FALL + 7) {
    uint8_t k = bank - GB_FALL, g[5];
    memcpy_P(g, d->fall[code - 1], 5);
    for (uint8_t x = 0; x < 5; x++) out[x] = ((g[x] << k) | (g[x] >> (7 - k))) & 0x7F;
    return true;
  }
  return false;
}

String holidayFaceGlyphs() {
  int8_t a = holidayActive();
  if (a < 0 || !cfg.deco) return "";
  static const char hex[] = "0123456789abcdef";
  const HolidayDef* d = &THEMES[a];
  uint8_t g[15];
  memcpy_P(g, d->sym[constrain(rd(&d->deco), 1, 7) - 1], 5);
  memcpy_P(g + 5, d->sep, 10);
  String s;
  for (uint8_t i = 0; i < 15; i++) {
    s += hex[g[i] >> 4];
    s += hex[g[i] & 15];
  }
  return s;
}

// ---------------------------------------------------------------------------
// Countdown

static time_t testEnd = 0;   // "check the countdown" from the settings
static int8_t testTheme = 0;

static bool isEve(uint8_t i, const struct tm& t) {
  const HolidayDef* d = &THEMES[i];
  return daysUntil(t, rd(&d->dayD), rd(&d->dayM)) == 1;
}

static bool countdownLeft(const struct tm& t, long& left, int8_t& theme) {
  if (testEnd) {
    left = (long)(testEnd - time(nullptr));
    theme = testTheme;
    return left > 0;
  }
  if (t.tm_hour != 23 || !cfg.midnight) return false;
  int8_t a = holidayActive();
  if (a < 0 || !(rd(&THEMES[a].flags) & HF_MIDNIGHT) || !isEve(a, t)) return false;
  left = 3600L - t.tm_min * 60L - t.tm_sec;
  theme = a;
  return true;
}

bool holidayCountdownNow() {
  if (!timeSynced) return false;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  long left;
  int8_t th;
  return countdownLeft(t, left, th);
}

bool holidayQuiet() {
  return holidayCountdownNow();
}

uint8_t holidayFace(const struct tm& t, char buf[9]) {
  long left;
  int8_t th;
  if (countdownLeft(t, left, th)) {
    glyphTheme = th;
    int m = (int)(left / 60) % 100, sec = (int)(left % 60);
    if (left > 10) {   // "①-59:59①", tree and star take turns at the ends
      char c = (t.tm_sec & 1) ? 3 : 1;
      const char f[9] = {c, '-', char('0' + m / 10), char('0' + m % 10), ':',
                         char('0' + sec / 10), char('0' + sec % 10), c, 0};
      memcpy(buf, f, 9);
    } else {           // the last seconds, big and in the middle: "③  10  ③"
      const char f[9] = {3, ' ', ' ', char(sec >= 10 ? '1' : ' '), char('0' + sec % 10), ' ', ' ', 3, 0};
      memcpy(buf, f, 9);
    }
    return GB_THEME;
  }
  int8_t a = holidayActive();
  if (a < 0 || !cfg.deco) return GB_USER;
  glyphTheme = a;
  // colons become the theme's separator (code 7); "colon off" is a glyph phase,
  // not a text change, so the digit flip still sees the same text there
  if (face.seconds) {
    buf[2] = buf[5] = 7;
  } else {   // " HH:MM  ": decorations left and right of the time
    buf[3] = 7;
    if (buf[0] == ' ') buf[0] = 5;
    if (buf[6] == ' ') buf[6] = 5;
  }
  return (face.blink && (t.tm_sec & 1)) ? GB_FACE1 : GB_FACE0;
}

// ---------------------------------------------------------------------------
// Animations (display queue). Every frame carries its bank.

struct BankScope {   // frames added inside use `bank`; afterwards GB_USER again
  explicit BankScope(uint8_t bank) { Display_setBank(bank); }
  ~BankScope() { Display_setBank(GB_USER); }
};

static void snowfall(uint8_t frames, uint16_t ms) {
  static const char cols[DIGITS + 1] = {3, 1, 6, 2, 7, 4, 1, 5, 0};
  for (uint8_t f = 0; f < frames; f++) {
    Display_setBank(GB_FALL + f % 7);
    Display_rawFrame(String(cols), ms);
  }
  Display_setBank(GB_USER);
}

static void sparkle(uint8_t times, uint16_t ms, const char* codes) {
  BankScope s(GB_THEME);
  uint8_t n = strlen(codes);
  for (uint8_t i = 0; i < times; i++) {
    char f[DIGITS + 1];
    memset(f, ' ', DIGITS);
    f[DIGITS] = 0;
    f[random(DIGITS)] = codes[random(n)];
    if (random(2)) f[random(DIGITS)] = codes[random(n)];
    Display_rawFrame(String(f), ms);
    Display_pause(ms / 2);
  }
}

static void treeRow() {
  BankScope s(GB_THEME);
  char f[DIGITS + 1];
  memset(f, ' ', DIGITS);
  f[DIGITS] = 0;
  for (uint8_t i = 0; i < DIGITS; i++) {   // the trees grow from the left
    f[i] = 1;
    Display_rawFrame(String(f), 120);
  }
  for (uint8_t k = 0; k < 6; k++) {        // and the stars on top twinkle
    for (uint8_t i = 0; i < DIGITS; i++) f[i] = ((i + k) % 3 == 0) ? 3 : 1;
    Display_rawFrame(String(f), 250);
  }
}

static void greeting(uint8_t i, const struct tm& t, bool forceAfter, uint8_t which) {
  int days = 0, year = t.tm_year + 1900;
  bool before = beforeDay(i, t, &days, &year) && !forceAfter;
  if (forceAfter && t.tm_mon == 11) year = t.tm_year + 1901;   // test in December: the coming year
  const HolidayDef* d = &THEMES[i];
  PGM_P p = (PGM_P)pgm_read_ptr(before ? &d->before[which & 1] : &d->after[which & 1]);
  if (!p) p = (PGM_P)pgm_read_ptr(before ? &d->before[0] : &d->after[0]);
  if (!p) return;
  BankScope s(GB_THEME);
  Display_text(expand(p, year, days), 2200, true);
}

static void themeShow(uint8_t i, const struct tm& t) {
  glyphTheme = i;
  switch (random(4)) {
    case 0:
      snowfall(21, 140);
      greeting(i, t, false, 0);
      break;
    case 1:
      sparkle(6, 160, "\2\3");
      greeting(i, t, false, 1);
      break;
    case 2:
      treeRow();
      greeting(i, t, false, 0);
      break;
    default: {
      BankScope s(GB_THEME);
      Display_text(String(" \1\2\3\4\5\6\7"), 2500, false);   // all symbols in a row
      snowfall(14, 140);
      break;
    }
  }
  Display_pause(150);
}

static void celebrate(uint8_t i, const struct tm& t, bool test) {
  glyphTheme = i;
  Display_stop();
  sparkle(10, 110, "\2\3\3");
  {
    BankScope s(GB_THEME);
    int year = (test && t.tm_mon == 11) ? t.tm_year + 1901 : t.tm_year + 1900;
    char y[16];   // "③ 2027 ③"
    snprintf(y, sizeof(y), "%c %04d %c", 3, year % 10000, 3);
    for (uint8_t k = 0; k < 4; k++) {
      Display_rawFrame(String(y), 350, 255, DISP_INSTANT);
      Display_rawFrame(String(y), 350, 50, 250);
    }
    Display_rawFrame(String(y), 400, baseBrightness(), 300);
  }
  greeting(i, t, true, 0);
  snowfall(21, 140);
  greeting(i, t, true, 1);
  Display_pause(150);
}

static uint32_t lastShow = 0;
static int lastCelebration = -1;   // tm_year of the last one

void holidayTick() {
  if (!timeSynced) return;
  time_t now = time(nullptr);
  static time_t lastSec = 0;
  if (now == lastSec) return;
  lastSec = now;
  struct tm t;
  localtime_r(&now, &t);
  if (lastShow == 0) lastShow = millis();

  if (testEnd && now >= testEnd) {   // the test countdown has run out
    testEnd = 0;
    celebrate(testTheme, t, true);
    return;
  }
  int8_t a = holidayActive();
  if (a < 0) return;
  const HolidayDef* d = &THEMES[a];
  // 00:00 of the holiday: celebration (also wakes the display at night, like any message)
  if (cfg.midnight && (rd(&d->flags) & HF_MIDNIGHT) && t.tm_hour == 0 && t.tm_min == 0 &&
      t.tm_mday == rd(&d->dayD) && t.tm_mon + 1 == rd(&d->dayM) && lastCelebration != t.tm_year) {
    lastCelebration = t.tm_year;
    celebrate(a, t, false);
    return;
  }
  if (!cfg.every || millis() - lastShow < cfg.every * 60000UL) return;
  if (Display_busy() || timerShowing() || displayIsOff() || faceNightHour(t.tm_hour) || holidayQuiet()) return;
  lastShow = millis();
  themeShow(a, t);
}

// ---------------------------------------------------------------------------
// Web UI

static String themeName(uint8_t i) {
  char n[24];
  memcpy_P(n, THEMES[i].name, sizeof(n));
  return String(n);
}

static String dm(uint8_t d, uint8_t m) {
  char b[8];
  snprintf(b, sizeof(b), "%02u.%02u", d, m);
  return String(b);
}

String holidayStatusText() {
  if (cfg.mode == 0) return F("выключены");
  if (!timeSynced) return F("ждём синхронизации времени");
  int8_t a = holidayActive();
  if (a < 0) {
    // the next one by the calendar
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    int best = 400, bi = -1;
    for (uint8_t i = 0; i < THEME_COUNT; i++) {
      uint8_t w[4];
      windowOf(i, w);
      int dd = daysUntil(t, w[0], w[1]);
      if (dd < best) best = dd, bi = i;
    }
    if (bi < 0) return F("нет праздника");
    return String(F("нет праздника; ")) + themeName(bi) + F(" через ") + best + F(" дн.");
  }
  uint8_t w[4];
  windowOf(a, w);
  String s = themeName(a);
  if (cfg.mode == 1) s += " (" + dm(w[0], w[1]) + F("–") + dm(w[2], w[3]) + ")";
  else s += F(" (включена всегда)");
  if (holidayCountdownNow()) s += F(", идёт отсчёт");
  return s;
}

static bool parseDM(const String& s, uint8_t& d, uint8_t& m) {
  int dot = s.indexOf('.');
  if (dot < 1) return false;
  int dd = s.substring(0, dot).toInt(), mm = s.substring(dot + 1).toInt();
  static const uint8_t mdays[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (mm < 1 || mm > 12 || dd < 1 || dd > mdays[mm - 1]) return false;
  d = dd;
  m = mm;
  return true;
}

void holidayBanner(sets::Builder& b) {
  // always present (hidden when empty), so the page drops the theme as soon as it ends
  String v;
  int8_t a = holidayActive();
  if (a >= 0 && cfg.web) {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    int days = 0, year = t.tm_year + 1900;
    bool before = beforeDay(a, t, &days, &year);
    const HolidayDef* d = &THEMES[a];
    v = String(holidayKey()) + '\n' + themeName(a) + '\n' +
        expand((PGM_P)pgm_read_ptr(before ? &d->webBefore : &d->webAfter), year, days);
  }
  BSON p;
  p["label"] = "";
  b.Custom("VfdHoliday", H(hol_banner), p, &v);
}

void holidayBuild(sets::Builder& b) {
  if (b.beginGroup(F("Праздничные темы"))) {
    String opts = F("Выключены;По календарю");
    for (uint8_t i = 0; i < THEME_COUNT; i++) { opts += F(";Всегда: "); opts += themeName(i); }
    uint8_t mode = cfg.mode;
    if (b.Select(H(hol_mode), F("Темы"), opts, &mode)) {
      cfg.mode = min<uint8_t>(mode, 1 + THEME_COUNT);
      markDisplayPrefsDirty();
      b.reload();
    }
    b.Label(H(hol_now), F("Сейчас"), holidayStatusText());
    if (cfg.mode) {
      bool deco = cfg.deco, mid = cfg.midnight, web = cfg.web;
      if (b.Switch(H(hol_deco), F("Украшать циферблат"), &deco)) {
        cfg.deco = deco;
        markDisplayPrefsDirty();
        b.reload();   // the "Циферблат" preview follows
      }
      int every = cfg.every;
      if (b.Number(H(hol_every), F("Анимация раз в N мин (0 = нет)"), &every, 0, 240)) {
        cfg.every = constrain(every, 0, 240);
        lastShow = millis();
        markDisplayPrefsDirty();
      }
      if (b.Switch(H(hol_mid), F("Отсчёт и поздравление в полночь"), &mid)) {
        cfg.midnight = mid;
        markDisplayPrefsDirty();
      }
      if (b.Switch(H(hol_web), F("Праздничное оформление сайта"), &web)) {
        cfg.web = web;
        markDisplayPrefsDirty();
        b.reload();
      }
    }
    b.endGroup();
  }
  if (b.beginGroup(F("Проверить"))) {
    int8_t a = holidayActive();
    uint8_t th = a >= 0 ? a : (cfg.mode >= 2 ? cfg.mode - 2 : 0);
    if (b.Button(H(hol_show), F("Показать анимацию"))) {
      time_t now = time(nullptr);
      struct tm t;
      localtime_r(&now, &t);
      Display_stop();
      themeShow(th, t);
    }
    if (b.Button(H(hol_test), F("Отсчёт и поздравление (15 с)"))) {
      Display_stop();
      testTheme = th;
      testEnd = time(nullptr) + 15;
    }
    b.endGroup();
  }
  for (uint8_t i = 0; i < THEME_COUNT; i++) {
    if (!b.beginGroup(themeName(i))) continue;
    uint8_t w[4];
    windowOf(i, w);
    String from = dm(w[0], w[1]), to = dm(w[2], w[3]);
    bool ch = false;   // a value that is not a date leaves the window as it was
    if (b.Input(H(hol_from) + i, F("Начало (ДД.ММ)"), &from)) ch = true, parseDM(from, w[0], w[1]);
    if (b.Input(H(hol_to) + i, F("Конец (ДД.ММ)"), &to)) ch = true, parseDM(to, w[2], w[3]);
    if (ch) {
      memcpy(cfg.win[i], w, 4);
      activeAt = 0;
      markDisplayPrefsDirty();
      b.reload();   // shows the stored value again if the input was not a date
    }
    if (b.Button(H(hol_def) + i, F("Даты по умолчанию"))) {
      memset(cfg.win[i], 0, 4);
      activeAt = 0;
      markDisplayPrefsDirty();
      b.reload();
    }
    b.endGroup();
  }
  b.Paragraph("", F("По календарю тема включается сама в свои даты. На циферблате двоеточия становятся снежинками, "
                  "а без секунд по краям стоят ёлки. Своих символов ①–⑦ это не трогает: праздничные знаки "
                  "занимают их ячейки только пока видны. Отсчёт идёт с 23:00 31 декабря, в полночь часы "
                  "поздравляют (и включают дисплей, даже если ночью он выключен)."));
}
