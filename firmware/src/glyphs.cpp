#include "glyphs.h"
#include "globals.h"
#include "vfd.h"

// heart, smile, note, star, drop, sun, cat
uint8_t userGlyphs[USER_GLYPHS][5] = {
  {0x0C, 0x1E, 0x3C, 0x1E, 0x0C}, {0x10, 0x26, 0x20, 0x26, 0x10}, {0x30, 0x30, 0x3F, 0x01, 0x03},
  {0x24, 0x1C, 0x0F, 0x1C, 0x24}, {0x18, 0x3C, 0x3F, 0x3C, 0x18}, {0x14, 0x2A, 0x1C, 0x2A, 0x14},
  {0x1F, 0x3A, 0x16, 0x3A, 0x1F},
};
static uint8_t saved[USER_GLYPHS][5];

void glyphsUpload() {
  for (uint8_t k = 0; k < USER_GLYPHS; k++) VFD_setGlyph(k + 1, userGlyphs[k]);
}

void glyphsLoad() {
  if (displayPrefs.getBytesLength("glyphs") == sizeof(userGlyphs))
    displayPrefs.getBytes("glyphs", userGlyphs, sizeof(userGlyphs));
  memcpy(saved, userGlyphs, sizeof(saved));
  glyphsUpload();
}

void glyphsSaveIfChanged() {
  if (memcmp(saved, userGlyphs, sizeof(saved)) == 0) return;
  displayPrefs.putBytes("glyphs", userGlyphs, sizeof(userGlyphs));
  memcpy(saved, userGlyphs, sizeof(saved));
}

String glyphsHex() {
  static const char hex[] = "0123456789abcdef";
  String s;
  s.reserve(sizeof(userGlyphs) * 2);
  for (uint8_t k = 0; k < USER_GLYPHS; k++)
    for (uint8_t c = 0; c < 5; c++) {
      s += hex[userGlyphs[k][c] >> 4];
      s += hex[userGlyphs[k][c] & 15];
    }
  return s;
}

bool glyphsFromHex(const String& h) {
  if (h.length() != sizeof(userGlyphs) * 2) return false;
  uint8_t g[USER_GLYPHS][5];
  for (size_t i = 0; i < sizeof(g); i++) {
    char a = h[i * 2], b = h[i * 2 + 1];
    if (!isxdigit(a) || !isxdigit(b)) return false;
    ((uint8_t*)g)[i] = strtoul(h.substring(i * 2, i * 2 + 2).c_str(), nullptr, 16) & 0x7F;
  }
  memcpy(userGlyphs, g, sizeof(g));
  return true;
}
