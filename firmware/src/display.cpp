#include "display.h"
#include <vector>
#include "vfd.h"
#include "glyphs.h"

struct Frame {
  char text[DIGITS + 1];
  uint16_t ms;
  int16_t bright;
  uint16_t fadeMs;
  uint8_t bank;   // CGRAM bank the frame needs (glyphs.h)
};

static const size_t MAX_FRAMES = 96;   // keeps RAM bounded (~1.5 KB)
static const uint16_t SCROLL_STEP_MS = 180;
static const uint16_t SCROLL_EDGE_MS = 700;

static std::vector<Frame> frames;
static size_t idx = 0;
static bool started = false;
static uint32_t frameStart = 0;
static uint8_t pushBank = GB_USER;

void Display_setBank(uint8_t bank) {
  pushBank = bank;
}

static void pushRaw(const String& raw, uint16_t ms, int16_t bright, uint16_t fadeMs) {
  if (frames.size() >= MAX_FRAMES) return;
  Frame f;
  memset(f.text, ' ', DIGITS);
  f.text[DIGITS] = 0;
  for (size_t i = 0; i < raw.length() && i < DIGITS; i++) f.text[i] = raw[i];
  f.ms = ms;
  f.bright = bright;
  f.fadeMs = fadeMs;
  f.bank = pushBank;
  frames.push_back(f);
}

void Display_frame(const String& text, uint16_t ms, int16_t brightness, uint16_t fadeMs) {
  pushRaw(VFD_translate(text), ms, brightness, fadeMs);
}

void Display_rawFrame(const String& raw, uint16_t ms, int16_t brightness, uint16_t fadeMs) {
  pushRaw(raw, ms, brightness, fadeMs);
}

void Display_text(const String& text, uint16_t holdMs, bool center) {
  String raw = VFD_translate(text);
  if (raw.length() <= DIGITS) {
    if (center) {
      String pad;
      for (size_t i = 0; i < (DIGITS - raw.length()) / 2; i++) pad += ' ';
      raw = pad + raw;
    }
    pushRaw(raw, holdMs, DISP_KEEP_BRIGHTNESS, 0);
    return;
  }
  // scroll: show the beginning, slide left, hold the end
  size_t steps = raw.length() - DIGITS;
  for (size_t i = 0; i <= steps; i++) {
    uint16_t ms = (i == 0 || i == steps) ? SCROLL_EDGE_MS : SCROLL_STEP_MS;
    pushRaw(raw.substring(i, i + DIGITS), ms, DISP_KEEP_BRIGHTNESS, 0);
  }
}

void Display_pause(uint16_t ms) {
  pushRaw("", ms, DISP_KEEP_BRIGHTNESS, 0);
}

bool Display_busy() {
  return !frames.empty();
}

void Display_stop() {
  frames.clear();
  idx = 0;
  started = false;
}

void Display_tick() {
  if (frames.empty()) return;
  if (!started) {
    const Frame& f = frames[idx];
    glyphsUse(f.bank);      // codes 1..7 as this frame needs them, before the text
    VFD_writeRaw(f.text);   // not via String(): Ь is code 0
    if (f.bright >= 0) {
      if (f.fadeMs == DISP_INSTANT) VFD_forceBrightness((uint8_t)f.bright);
      else VFD_brightness((uint8_t)f.bright, f.fadeMs);
    }
    frameStart = millis();
    started = true;
    return;
  }
  if (millis() - frameStart >= frames[idx].ms) {
    started = false;
    if (++idx >= frames.size()) {
      Display_stop();
      std::vector<Frame>().swap(frames);  // release memory
    }
  }
}
