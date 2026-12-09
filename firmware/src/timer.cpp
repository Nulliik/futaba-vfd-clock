#include "timer.h"
#include "globals.h"
#include "display.h"
#include "vfd.h"
#include "settings_ui.h"
#include "lang.h"

struct __attribute__((packed)) TimerCfg {
  uint8_t ver;
  uint8_t mode;
  uint32_t durSec;    // countdown length
  uint8_t work;       // pomodoro minutes
  uint8_t brk;
  uint8_t lng;        // long break every 4th round
};
static TimerCfg cfg = {1, TM_TIMER, 300, 25, 5, 15};
static TimerCfg savedCfg;

static TimerState state = TS_IDLE;
static uint32_t startedAt = 0;    // millis() when the current run (re)started
static uint32_t accumMs = 0;      // time counted before the last pause
static uint8_t round_ = 1;        // pomodoro round
static bool onBreak = false;      // pomodoro phase
static String lastText;

static uint32_t elapsedMs() {
  return accumMs + (state == TS_RUNNING ? millis() - startedAt : 0);
}

static uint32_t phaseMs() {
  if (cfg.mode == TM_TIMER) return cfg.durSec * 1000UL;
  if (!onBreak) return cfg.work * 60000UL;
  return (round_ % 4 == 0 ? cfg.lng : cfg.brk) * 60000UL;
}

static uint32_t remainingMs() {
  uint32_t e = elapsedMs(), p = phaseMs();
  return e >= p ? 0 : p - e;
}

void timerLoad() {
  TimerCfg c;
  if (displayPrefs.getBytesLength("timer") == sizeof(c)) {
    displayPrefs.getBytes("timer", &c, sizeof(c));
    if (c.ver == 1) cfg = c;
  }
  cfg.mode = min<uint8_t>(cfg.mode, 2);
  cfg.durSec = constrain(cfg.durSec, 1UL, 99UL * 3600);
  savedCfg = cfg;
}

void timerSaveIfChanged() {
  if (memcmp(&cfg, &savedCfg, sizeof(cfg)) == 0) return;
  displayPrefs.putBytes("timer", &cfg, sizeof(cfg));
  savedCfg = cfg;
}

bool timerRunning() {
  return state == TS_RUNNING;
}

bool timerShowing() {
  return state != TS_IDLE;
}

static void resetRun() {
  state = TS_IDLE;
  accumMs = 0;
  round_ = 1;
  onBreak = false;
  lastText = "";
}

static void flash(const char* text, uint8_t times) {
  for (uint8_t i = 0; i < times; i++) {
    Display_text(text, 350, true);
    Display_pause(250);
  }
}

void timerTick() {
  if (state != TS_RUNNING || cfg.mode == TM_STOPWATCH) return;
  if (remainingMs() > 0) return;
  if (cfg.mode == TM_TIMER) {
    resetRun();
    Display_stop();
    flash(TXT_TIMER_DONE, 16);   // ~10 s, then the clock is back
    return;
  }
  // pomodoro: next phase starts right away
  if (onBreak) round_++;
  onBreak = !onBreak;
  accumMs = 0;
  startedAt = millis();
  lastText = "";
  Display_stop();
  flash(onBreak ? TXT_TIMER_BREAK : TXT_TIMER_WORK, 5);
}

static String two(uint32_t v) {
  return v < 10 ? "0" + String(v) : String(v);
}

static String hms(uint32_t ms, bool centi) {
  uint32_t s = ms / 1000;
  if (s >= 3600) return String(s / 3600) + ":" + two(s / 60 % 60) + ":" + two(s % 60);
  String t = two(s / 60) + ":" + two(s % 60);
  if (centi) t += "." + two(ms / 10 % 100);
  return t;
}

void timerDraw() {
  String t;
  if (cfg.mode == TM_STOPWATCH) {
    t = hms(elapsedMs(), true);
  } else {
    uint32_t r = remainingMs();
    t = hms(r + 999, false);   // 4.2 s left shows 00:05, as kitchen timers do
    if (cfg.mode == TM_POMODORO) t = String(onBreak ? TXT_POMO_BREAK : TXT_POMO_WORK) + round_ + " " + t;
  }
  // paused: blink once a second
  if (state == TS_PAUSED && (millis() / 500) % 2) t = "";
  String raw = VFD_translate(t);
  String pad;
  for (int i = 0; i < (int)(DIGITS - raw.length()) / 2; i++) pad += ' ';
  raw = pad + raw;
  if (raw == lastText) return;
  lastText = raw;
  VFD_writeStr(0, raw);
}

void timerCommand(const String& cmd) {
  if (cmd == "start") {
    if (state != TS_RUNNING) {
      startedAt = millis();
      state = TS_RUNNING;
      Display_stop();   // the timer takes the display right away
    }
  } else if (cmd == "pause") {
    if (state == TS_RUNNING) {
      accumMs = elapsedMs();
      state = TS_PAUSED;
    }
  } else if (cmd == "reset") {
    resetRun();
  } else if (cmd == "skip") {
    if (cfg.mode == TM_POMODORO && state != TS_IDLE) {
      accumMs = phaseMs();   // ends the phase on the next tick
      startedAt = millis();
      if (state == TS_PAUSED) state = TS_RUNNING;
    }
  } else if (cmd.startsWith("mode:")) {
    uint8_t m = constrain(cmd.substring(5).toInt(), 0, 2);
    if (m != cfg.mode) {
      resetRun();
      cfg.mode = m;
      markDisplayPrefsDirty();
    }
  } else if (cmd.startsWith("dur:")) {
    cfg.durSec = constrain(cmd.substring(4).toInt(), 1L, 99L * 3600);
    if (cfg.mode == TM_TIMER && state != TS_IDLE) resetRun();
    markDisplayPrefsDirty();
  } else if (cmd.startsWith("pomo:")) {
    int a = cmd.indexOf(',', 5), b = cmd.indexOf(',', a + 1);
    if (a < 0 || b < 0) return;
    cfg.work = constrain(cmd.substring(5, a).toInt(), 1, 99);
    cfg.brk = constrain(cmd.substring(a + 1, b).toInt(), 1, 99);
    cfg.lng = constrain(cmd.substring(b + 1).toInt(), 1, 99);
    markDisplayPrefsDirty();
  }
}

String timerStateText() {
  uint32_t ms = cfg.mode == TM_STOPWATCH ? elapsedMs() : remainingMs();
  if (state == TS_IDLE) ms = cfg.mode == TM_STOPWATCH ? 0 : phaseMs();
  char buf[64];
  snprintf(buf, sizeof(buf), "%u,%u,%lu,%lu,%u,%u,%u,%u,%u", cfg.mode, state, (unsigned long)ms,
           (unsigned long)cfg.durSec, cfg.work, cfg.brk, cfg.lng, round_, onBreak ? 1 : 0);
  return buf;
}
