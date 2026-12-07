// Time zone presets: label for the web UI + POSIX TZ string.
// DST rules are handled by the libc (configTime), so no manual offsets.
#ifndef TIMEZONES_H
#define TIMEZONES_H

struct TzPreset {
  const char* label;
  const char* posix;
};

static const TzPreset TZ_PRESETS[] = {
  {"Калининград (UTC+2)", "EET-2"},
  {"Москва (UTC+3)", "MSK-3"},
  {"Минск (UTC+3)", "<+03>-3"},
  {"Самара (UTC+4)", "<+04>-4"},
  {"Екатеринбург (UTC+5)", "<+05>-5"},
  {"Омск (UTC+6)", "<+06>-6"},
  {"Новосибирск (UTC+7)", "<+07>-7"},
  {"Иркутск (UTC+8)", "<+08>-8"},
  {"Якутск (UTC+9)", "<+09>-9"},
  {"Владивосток (UTC+10)", "<+10>-10"},
  {"Магадан (UTC+11)", "<+11>-11"},
  {"Камчатка (UTC+12)", "<+12>-12"},
  {"Киев (EET/EEST)", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"Берлин (CET/CEST)", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Лондон (GMT/BST)", "GMT0BST,M3.5.0/1,M10.5.0"},
  {"Нью-Йорк (EST/EDT)", "EST5EDT,M3.2.0,M11.1.0"},
  {"Индия (UTC+5:30)", "IST-5:30"},
  {"UTC", "UTC0"},
};
static const uint8_t TZ_PRESET_COUNT = sizeof(TZ_PRESETS) / sizeof(TZ_PRESETS[0]);
static const uint8_t TZ_CUSTOM = TZ_PRESET_COUNT;  // "Своя (POSIX)"

#endif
