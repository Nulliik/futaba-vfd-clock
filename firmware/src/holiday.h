// Holiday themes: by the calendar (or forced from the settings) the clock face
// gets decorations, the display plays the theme's animations and greetings now
// and then, and the web UI switches to the theme's look. New Year adds a
// countdown in the last hour of 31.12 and a celebration at midnight.
//
// The themes are a table in PROGMEM (holiday.cpp); a new holiday is one more
// entry there plus, optionally, its CSS in the VfdHoliday widget.
//
// CGRAM: the theme's symbols never replace the user characters for good. They
// are lent per display frame through glyph banks (glyphs.h): every frame of the
// display queue, every clock face and the timer pick their bank before drawing,
// and the periodic CGRAM refresh rewrites whatever bank is current.
#ifndef HOLIDAY_H
#define HOLIDAY_H

#include <Arduino.h>
#include <time.h>
#include <SettingsESP.h>

void holidayLoad();               // from displayPrefs (key "hol")
void holidaySaveIfChanged();      // called from saveDisplayPrefs()

// From loop(), before the clock is drawn: periodic animations, the midnight celebration.
void holidayTick();
int8_t holidayActive();           // index of the active theme, -1 = none

// Clock face: decorates (or, during the countdown, replaces) the face text and
// returns the glyph bank it needs. GB_THEME means "no digit flip".
uint8_t holidayFace(const struct tm& t, char buf[9]);
bool holidayCountdownNow();       // the countdown is on the display instead of the clock
bool holidayQuiet();              // countdown running: no messages, date or weather on top

bool holidayGlyph(uint8_t bank, uint8_t code, uint8_t out[5]);   // for glyphs.cpp
// Face decorations for the "Циферблат" preview: 30 hex chars (decoration,
// separator, separator "colon off"), "" if the face is not decorated now.
String holidayFaceGlyphs();

// Settings page ("Праздники") and the home page banner / web theme.
void holidayBuild(sets::Builder& b);
void holidayBanner(sets::Builder& b);
String holidayStatusText();       // for the status label (update)
const char* holidayKey();         // active theme's key for /api/status, "" = none

#endif
