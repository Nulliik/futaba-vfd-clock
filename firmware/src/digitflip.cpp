#include "digitflip.h"
#include "vfd.h"
#include "glyphs.h"

// ROM glyphs of the characters a clock face uses (decoded from the
// 8-MD-06INKM character table, same as the web previews), bit 0 = top row.
static const char FLIP_CHARS[] = " -0123456789:";
static const uint8_t FLIP_GLYPHS[][5] PROGMEM = {
  {0x00, 0x00, 0x00, 0x00, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08}, {0x3E, 0x51, 0x49, 0x45, 0x3E},
  {0x00, 0x42, 0x7F, 0x40, 0x00}, {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
  {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39}, {0x3C, 0x4A, 0x49, 0x49, 0x30},
  {0x01, 0x01, 0x71, 0x09, 0x07}, {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E},
  {0x00, 0x00, 0x36, 0x00, 0x00},
};
static const uint8_t STEPS = 7;          // one dot row per step
static const uint16_t STEP_MS = 35;      // whole change ~250 ms

static bool active = false;
static uint8_t mode = FLIP_NONE, step = 0, count = 0;
static uint32_t lastStep = 0;
static char finalText[DIGITS + 1];
static uint8_t pos[6];                   // animated columns
static uint8_t oldG[6][5], newG[6][5];

static bool glyphOf(char c, uint8_t out[5]) {
  const char* p = strchr(FLIP_CHARS, c);
  if (!p || !c) return false;
  memcpy_P(out, FLIP_GLYPHS[p - FLIP_CHARS], 5);
  return true;
}

static void render() {
  for (uint8_t k = 0; k < count; k++) {
    uint8_t g[5];
    for (uint8_t x = 0; x < 5; x++) {
      if (mode == FLIP_DOWN)   // old moves down and out, new comes in from above
        g[x] = ((oldG[k][x] << step) | (newG[k][x] >> (STEPS - step))) & 0x7F;
      else                     // old moves up and out, new comes in from below
        g[x] = ((oldG[k][x] >> step) | (newG[k][x] << (STEPS - step))) & 0x7F;
    }
    VFD_setGlyph(k + 1, g);
  }
}

static void finish() {
  active = false;
  VFD_writeRaw(finalText);   // plain ROM codes again
  glyphsUpload();            // give the user characters their slots back
}

bool flipStart(const char* old, const char* next, uint8_t m) {
  if (active) finish();
  if (m != FLIP_DOWN && m != FLIP_UP) return false;
  memcpy(finalText, next, DIGITS);
  finalText[DIGITS] = 0;
  count = 0;
  char shown[DIGITS + 1];
  memcpy(shown, next, DIGITS);
  shown[DIGITS] = 0;
  for (uint8_t i = 0; i < DIGITS; i++) {
    if (old[i] == next[i]) continue;
    if (count == 6 || !glyphOf(old[i], oldG[count]) || !glyphOf(next[i], newG[count])) return false;
    pos[count] = i;
    shown[i] = (char)(count + 1);   // this column shows CGRAM slot count+1
    count++;
  }
  if (!count) return false;
  mode = m;
  step = 1;
  active = true;
  render();
  VFD_writeRaw(shown);
  lastStep = millis();
  return true;
}

void flipTick() {
  if (!active || millis() - lastStep < STEP_MS) return;
  lastStep = millis();
  if (++step >= STEPS) {
    finish();
    return;
  }
  render();
}

bool flipActive() {
  return active;
}

void flipAbort() {
  if (active) finish();
}
