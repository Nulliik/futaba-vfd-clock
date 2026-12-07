#include "vfd.h"
#include <SPI.h>

static const uint32_t SPI_CLK = 100000;  // 0.1 MHz
#define VFD_SPI SPISettings(SPI_CLK, LSBFIRST, SPI_MODE3)

static uint8_t curBright = 255;
static char shownBuf[DIGITS];   // what the display shows now

// Russian capitals А..Я in the 8-MD-06INKM character ROM (manual, table 2.9).
// Letters shaped like Latin ones use the Latin code. The ROM has no Ь (its 'b' sits a
// row too high), so Ь is drawn into CGRAM code 0 (see VFD_init); translated text
// may therefore contain 0 bytes, which String and the raw writers keep.
static const uint8_t SOFT_SIGN[5] = {0x7F, 0x48, 0x48, 0x48, 0x30};   // Ь, same baseline as Б
static const uint8_t CYR_CODES[32] PROGMEM = {
  'A', 0xDA, 'B', 0xDB, 0xDC, 'E', 0xDD, 0xDE, 0xDF, 0xE0, 'K', 0xE1, 'M', 'H', 'O', 0xE2,
  'P', 'C', 'T', 0xE3, 0xE4, 'X', 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0x00, 0xEB, 0xEC, 0xED,
};
static uint8_t tgtBright = 255;
static uint8_t fadeStep = 1;
static uint32_t fadeTmr = 0;

static volatile bool spiBusy = false;
bool VFD_busy() { return spiBusy; }

static void cmdBegin() {
  spiBusy = true;
  SPI.beginTransaction(VFD_SPI);
  digitalWrite(VFD_PIN_CS, LOW);
}
static void cmdEnd() {
  digitalWrite(VFD_PIN_CS, HIGH);
  SPI.endTransaction();
  spiBusy = false;
}
static void sendBrightness(uint8_t level) {
  cmdBegin();
  SPI.transfer(0xe4);
  SPI.transfer(level);
  cmdEnd();
}
static void show() {
  cmdBegin();
  SPI.transfer(0xe8);
  cmdEnd();
}

void VFD_init() {
  SPI.begin();
  pinMode(VFD_PIN_CS, OUTPUT);
  digitalWrite(VFD_PIN_CS, HIGH);
  pinMode(VFD_PIN_RESET, OUTPUT);
  digitalWrite(VFD_PIN_RESET, LOW);   // short reset pulse
  delay(2);
  digitalWrite(VFD_PIN_RESET, HIGH);
  delay(5);

  cmdBegin();
  SPI.transfer(0xe0);                 // number of digits
  SPI.transfer(DIGITS == 16 ? 0x0f : 0x07);
  cmdEnd();

  VFD_setGlyph(0, SOFT_SIGN);
  curBright = tgtBright = 255;
  sendBrightness(255);
  VFD_standby(false);
  VFD_clearScreen();
}

void VFD_tick() {
  if (curBright == tgtBright) return;
  if (millis() - fadeTmr < 10) return;
  fadeTmr = millis();
  int diff = (int)tgtBright - (int)curBright;
  int step = min<int>(abs(diff), fadeStep);
  curBright += (diff > 0) ? step : -step;
  sendBrightness(curBright);
  show();
}

void VFD_brightness(uint8_t level, uint16_t durationMs) {
  if (level == tgtBright) return;
  tgtBright = level;
  int diff = abs((int)tgtBright - (int)curBright);
  if (durationMs < 10 || diff == 0) {
    fadeStep = 1;
  } else {
    int ticks = max(1, durationMs / 10);
    fadeStep = constrain((diff + ticks - 1) / ticks, 1, 255);
  }
}

void VFD_forceBrightness(uint8_t level) {
  curBright = tgtBright = level;
  sendBrightness(level);
  show();
}

uint8_t VFD_currentBrightness() { return curBright; }
uint8_t VFD_targetBrightness() { return tgtBright; }
bool VFD_fading() { return curBright != tgtBright; }

void VFD_clearScreen() {
  cmdBegin();
  SPI.transfer(0x20);
  for (int i = 0; i < DIGITS; i++) SPI.transfer(' ');
  cmdEnd();
  show();
  memset(shownBuf, ' ', DIGITS);
}

void VFD_standby(bool on) {
  cmdBegin();
  SPI.transfer(on ? 0xed : 0xec);
  cmdEnd();
}

void VFD_setGlyph(uint8_t code, const uint8_t cols[5]) {
  if (code > 7) return;
  cmdBegin();
  SPI.transfer(0x40 + code);
  for (int i = 0; i < 5; i++) SPI.transfer(cols[i] & 0x7f);
  cmdEnd();
}

void VFD_writeRaw(const char* buf) {
  cmdBegin();
  SPI.transfer(0x20);
  for (int i = 0; i < DIGITS; i++) SPI.transfer((uint8_t)buf[i]);
  cmdEnd();
  show();
  memcpy(shownBuf, buf, DIGITS);
}

void VFD_refreshSetup() {
  VFD_setGlyph(0, SOFT_SIGN);
  cmdBegin();
  SPI.transfer(0xe0);                 // number of digits
  SPI.transfer(DIGITS == 16 ? 0x0f : 0x07);
  cmdEnd();
  sendBrightness(curBright);
  show();
}

void VFD_writeASCII(uint8_t pos, uint8_t chr) {
  if (pos >= DIGITS) return;
  cmdBegin();
  SPI.transfer(0x20 + pos);
  SPI.transfer(chr);
  cmdEnd();
  show();
  shownBuf[pos] = chr;
}

String VFD_translate(const String& in) {
  String out;
  out.reserve(in.length());
  const uint8_t* s = (const uint8_t*)in.c_str();
  size_t n = in.length();
  for (size_t i = 0; i < n; i++) {
    uint8_t c = s[i];
    if (c < 0x80) {
      out += (char)c;
      continue;
    }
    uint8_t c2 = (i + 1 < n) ? s[i + 1] : 0;
    char mapped = '?';
    if (c == 0xC2 && c2 == 0xB0) {                 // degree sign
      mapped = (DIGITS == 16) ? (char)176 : (char)239;
    } else if (c == 0xE2 && c2 == 0x91 && i + 2 < n && s[i + 2] >= 0xA0 && s[i + 2] <= 0xA6) {
      mapped = (char)(s[i + 2] - 0xA0 + 1);   // ① .. ⑦ -> user characters 1..7 (CGRAM)
    } else if (DIGITS == 8 && (c == 0xD0 || c == 0xD1)) {   // Cyrillic
      uint16_t cp = ((c & 0x1F) << 6) | (c2 & 0x3F);
      if (cp >= 0x410 && cp <= 0x42F) mapped = (char)pgm_read_byte(&CYR_CODES[cp - 0x410]);
      else if (cp >= 0x430 && cp <= 0x44F) mapped = (char)pgm_read_byte(&CYR_CODES[cp - 0x430]);
      else if (cp == 0x401 || cp == 0x451) mapped = 'E';   // Ё
    } else if (c == 0xC3) {
      switch (c2) {
        case 0x84: mapped = (DIGITS == 16) ? (char)196 : (char)142; break;  // Ä
        case 0xA4: mapped = (DIGITS == 16) ? (char)228 : (char)132; break;  // ä
        case 0x96: mapped = (DIGITS == 16) ? (char)214 : (char)153; break;  // Ö
        case 0xB6: mapped = (DIGITS == 16) ? (char)246 : (char)148; break;  // ö
        case 0x9C: mapped = (DIGITS == 16) ? (char)220 : (char)154; break;  // Ü
        case 0xBC: mapped = (DIGITS == 16) ? (char)252 : (char)129; break;  // ü
      }
    }
    out += mapped;
    // skip UTF-8 continuation bytes of this character
    while (i + 1 < n && (s[i + 1] & 0xC0) == 0x80) i++;
  }
  return out;
}

void VFD_writeStr(uint8_t x, const String& str) {
  char buf[DIGITS];
  memset(buf, ' ', DIGITS);
  for (size_t i = 0; i < str.length() && x + i < DIGITS; i++) buf[x + i] = str[i];
  cmdBegin();
  SPI.transfer(0x20);
  for (int i = 0; i < DIGITS; i++) SPI.transfer((uint8_t)buf[i]);
  cmdEnd();
  show();
  memcpy(shownBuf, buf, DIGITS);
}

void VFD_shown(char out[DIGITS]) {
  memcpy(out, shownBuf, DIGITS);
}
