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
void glyphsUpload();             // (re)write all of them into the CGRAM
String glyphsHex();              // 70 hex chars for the web UI
bool glyphsFromHex(const String& hex);   // false if malformed

#endif
