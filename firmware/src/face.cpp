#include "face.h"
#include "globals.h"

FaceCfg face = {1, 1, 0, 0, 1, 0, 1, 0, 1, 7, 0};
static FaceCfg savedFace;

void faceLoad() {
  // the record grew by fields at the end (2.1: anim); shorter ones keep the defaults
  FaceCfg c = face;
  size_t len = displayPrefs.getBytesLength("face");
  if (len >= 10 && len <= sizeof(c)) {
    displayPrefs.getBytes("face", &c, len);
    if (c.ver == 1) face = c;
  }
  face.anim = min<uint8_t>(face.anim, 2);
  face.nStart %= 24;
  face.nEnd %= 24;
  face.dateFmt = min<uint8_t>(face.dateFmt, 2);
  savedFace = face;
}

void faceSaveIfChanged() {
  if (memcmp(&face, &savedFace, sizeof(face)) == 0) return;
  displayPrefs.putBytes("face", &face, sizeof(face));
  savedFace = face;
}

void faceFormat(const struct tm& t, char out[9]) {
  int h = t.tm_hour;
  if (face.h12) {
    h %= 12;
    if (h == 0) h = 12;
  }
  char hh[3];
  snprintf(hh, sizeof(hh), (face.lead || h >= 10) ? "%02d" : "%2d", h);
  char c = (face.blink && (t.tm_sec & 1)) ? ' ' : ':';
  if (face.seconds) snprintf(out, 9, "%s%c%02d%c%02d", hh, c, t.tm_min, c, t.tm_sec);
  else snprintf(out, 9, " %s%c%02d  ", hh, c, t.tm_min);
}

String faceDate(const struct tm& t, uint8_t fmt) {
  static const char* const days[] = {"ВС", "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ"};
  static const char* const months[] = {"ЯНВ", "ФЕВ", "МАР", "АПР", "МАЙ", "ИЮН",
                                       "ИЮЛ", "АВГ", "СЕН", "ОКТ", "НОЯ", "ДЕК"};
  char buf[24];
  if (fmt == 1) snprintf(buf, sizeof(buf), "%s %02d.%02d", days[t.tm_wday], t.tm_mday, t.tm_mon + 1);
  else if (fmt == 2) snprintf(buf, sizeof(buf), "%d %s", t.tm_mday, months[t.tm_mon]);
  else snprintf(buf, sizeof(buf), "%02d.%02d.%02d", t.tm_mday, t.tm_mon + 1, t.tm_year % 100);
  return String(buf);
}

bool faceNightHour(int hour) {
  if (!face.night || face.nStart == face.nEnd) return false;
  if (face.nStart < face.nEnd) return hour >= face.nStart && hour < face.nEnd;
  return hour >= face.nStart || hour < face.nEnd;   // e.g. 23..07
}
