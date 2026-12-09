// User characters in the VFD's CGRAM (8-MD-06INKM manual, section 2.2).
// Codes 1..7 are used (0 cannot appear in a C string). In text they are
// written as ① .. ⑦ (U+2460..U+2466), see VFD_translate().
#ifndef GLYPHS_H
#define GLYPHS_H

#include <Arduino.h>

#define USER_GLYPHS 7
extern uint8_t userGlyphs[USER_GLYPHS][5];   // [k-1] = code k, 5 columns, bit 0 = top row

void glyphsLoad();               // from displayPrefs (key "glyphs") and upload to the display
void glyphsSaveIfChanged();      // from saveDisplayPrefs()
// Which set of characters CGRAM codes 1..7 hold right now (a "bank"). The user
// characters are the default; a holiday theme lends its symbols only while it
// is on the display (holiday.h), and every way back goes through glyphsUse().
enum GlyphBank : uint8_t {
  GB_USER = 0,       // 1..7 = user characters
  GB_FACE0 = 1,      // clock face of a theme: 1..6 user, 5 = decoration, 7 = separator
  GB_FACE1 = 2,      // the same, separator in its "colon off" phase
  GB_THEME = 3,      // 1..7 = the theme's symbols
  GB_FALL = 0x10,    // + 0..6: falling particles shifted down by that many rows
};
void glyphsUse(uint8_t bank);    // switch the bank; sends only the codes that change
uint8_t glyphsBank();
void glyphsUpload();             // (re)write all 7 codes of the current bank into the CGRAM
void glyphsCurrent(uint8_t out[USER_GLYPHS][5]);   // what the CGRAM holds (for the web mirror)
String glyphsHex();              // 70 hex chars for the web UI
bool glyphsFromHex(const String& hex);   // false if malformed

#endif
