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

#endif
