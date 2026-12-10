// Russian display texts (see lang.h). The display ROM has capitals only, so
// lowercase Cyrillic is shown as capitals anyway.
#ifndef LANG_RU_H
#define LANG_RU_H

// random "cute" messages (animations.cpp)
#define TXT_NICE_DAY     "ХОРОШЕГО ДНЯ"
#define TXT_HELLO_FRIEND "ПРИВЕТ, ДРУГ"
#define TXT_HELLO_PULSE  " ПРИВЕТ"          // one 8-character frame, spaces position it

// date on the clock face (face.cpp)
#define TXT_WEEKDAYS "ВС", "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ"
#define TXT_MONTHS   "ЯНВ", "ФЕВ", "МАР", "АПР", "МАЙ", "ИЮН", \
                     "ИЮЛ", "АВГ", "СЕН", "ОКТ", "НОЯ", "ДЕК"

// timer (timer.cpp)
#define TXT_TIMER_DONE  "ВРЕМЯ!"
#define TXT_TIMER_WORK  "РАБОТА"
#define TXT_TIMER_BREAK "ПЕРЕРЫВ"
#define TXT_POMO_WORK   "Р"                 // before the round number: Р1 12:34
#define TXT_POMO_BREAK  "П"

// weather items (weather.cpp)
#define TXT_WX_FEELS "ОЩ "
#define TXT_WX_HUM   "ВЛ "
#define TXT_WX_WIND  "ВЕТ "
#define TXT_WX_MS    "М/С"
#define TXT_WX_PRESS "Д "
#define TXT_WX_MM    "ММ"

// Short weather descriptions by OpenWeatherMap condition id, at most 8
// characters so they fit the display without scrolling (OWM's own Russian
// texts such as "облачно с прояснениями" are up to 22). Rows: first id, last id,
// text. An id not listed here shows OWM's full description (scrolling).
// https://openweathermap.org/weather-conditions
#define TXT_WX_CONDITIONS \
  {200, 232, "гроза"},    /* any thunderstorm, with or without rain */ \
  {300, 321, "морось"},   \
  {500, 500, "дождик"},   /* light rain */ \
  {501, 501, "дождь"},    \
  {502, 504, "ливень"},   /* heavy .. extreme rain */ \
  {511, 511, "гололёд"},  /* freezing rain */ \
  {520, 520, "дождь"},    /* light shower rain */ \
  {521, 531, "ливень"},   \
  {600, 600, "снежок"},   /* light snow */ \
  {601, 601, "снег"},     \
  {602, 602, "снегопад"}, \
  {611, 616, "слякоть"},  /* sleet, rain and snow */ \
  {620, 620, "снежок"},   \
  {621, 622, "снегопад"}, \
  {701, 701, "дымка"},    \
  {711, 711, "дым"},      \
  {721, 721, "мгла"},     \
  {731, 731, "пыль"},     /* sand/dust whirls */ \
  {741, 741, "туман"},    \
  {751, 751, "песок"},    \
  {761, 761, "пыль"},     \
  {762, 762, "пепел"},    \
  {771, 771, "шквал"},    \
  {781, 781, "торнадо"},  \
  {800, 800, "ясно"},     \
  {801, 801, "малообл."}, /* few clouds */ \
  {802, 803, "облачно"},  /* scattered and broken clouds */ \
  {804, 804, "пасмурно"}

#endif
