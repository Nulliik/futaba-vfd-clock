// Futaba 8-MD-06INKM VFD driver (ESP8266, SPI).
// All SPI traffic happens from loop() context only: no interrupts touch the bus.
#ifndef VFD_H
#define VFD_H

#include <Arduino.h>

#define DIGITS 8  // 8 or 16 digit module

// Pins (Wemos D1 mini / NodeMCU): DIN=D7(GPIO13), CLK=D5(GPIO14), CS=D8(GPIO15), RESET=D2(GPIO4)
#define VFD_PIN_CS    15
#define VFD_PIN_RESET 4

void VFD_init();
// Call from loop(): runs the brightness fader (non-blocking, ~100 Hz).
void VFD_tick();

// Smooth fade to level (0..255). durationMs = 0 -> default speed (1 step per 10 ms).
void VFD_brightness(uint8_t level, uint16_t durationMs = 0);
// Set brightness immediately, no fade.
void VFD_forceBrightness(uint8_t level);
uint8_t VFD_currentBrightness();
uint8_t VFD_targetBrightness();
bool VFD_fading();
bool VFD_busy();   // an SPI command is in progress

void VFD_clearScreen();
void VFD_standby(bool on);
void VFD_writeASCII(uint8_t pos, uint8_t chr);
// User character in CGRAM (code 0..7): 5 columns, bit 0 = top row.
void VFD_setGlyph(uint8_t code, const uint8_t cols[5]);
// Send the display setup again (digits, brightness); the manual recommends a
// periodic refresh against noise. Call from loop() only.
void VFD_refreshSetup();
// Writes already translated text (see VFD_translate) at position x, padded with blanks, cut at DIGITS.
// Never blocks; long strings are cut (use Display_* for scrolling).
void VFD_writeStr(uint8_t x, const String& str);
// Writes exactly DIGITS display codes (may contain 0 = Ь).
void VFD_writeRaw(const char* buf);
// UTF-8 -> display code page: umlauts, degree sign and Russian letters (the
// 8-MD-06INKM ROM has Russian capitals; lowercase is shown as capitals).
// Unknown multi-byte chars become '?'.
String VFD_translate(const String& str);
// Copy of the DIGITS character codes currently on the display (for the web mirror).
void VFD_shown(char out[DIGITS]);

#endif
