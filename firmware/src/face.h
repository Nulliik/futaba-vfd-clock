// Clock face, date display and night mode settings.
#ifndef FACE_H
#define FACE_H

#include <Arduino.h>
#include <time.h>

struct __attribute__((packed)) FaceCfg {
  uint8_t ver;
  uint8_t seconds;     // show seconds (HH:MM:SS), else " HH:MM"
  uint8_t blink;       // colon blinks every second
  uint8_t h12;         // 12-hour clock
  uint8_t lead;        // leading zero in the hour
  uint8_t dateEvery;   // show the date every N minutes (0 = never), at second 30
  uint8_t dateFmt;     // 0 "06.12.26", 1 "СБ 06.12", 2 "6 ДЕК"
  uint8_t night;       // turn the display off at night
  uint8_t nStart;      // night from this hour ...
  uint8_t nEnd;        // ... until this hour
  uint8_t anim;        // digit change: 0 instant, 1 slide down, 2 slide up (digitflip.h)
};
extern FaceCfg face;

void faceLoad();                  // from displayPrefs (key "face")
void faceSaveIfChanged();         // called from saveDisplayPrefs()
void faceFormat(const struct tm& t, char out[9]);
String faceDate(const struct tm& t, uint8_t fmt);   // UTF-8, for Display_text()
bool faceNightHour(int hour);     // night mode is on and the hour is inside the window

#endif
