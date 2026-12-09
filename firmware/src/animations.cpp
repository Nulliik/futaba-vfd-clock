#include <Arduino.h>
#include "animations.h"
#include "globals.h"
#include "display.h"
#include "vfd.h"
#include "lang.h"

void displayWelcome() {
  for (int i = 0; i < 6; i++) Display_text(i % 2 ? "owo" : "uwu", 300, true);
  Display_pause(100);
}

static void pulse(const char* text, uint8_t lo, uint8_t hi, uint16_t ms) {
  Display_frame(text, ms, hi, ms);
  Display_frame(text, ms, lo, ms);
  Display_frame(text, 100, baseBrightness(), 200);
}

// Split "f1|f2|..." into frames. Spaces are kept: they position the text.
std::vector<String> splitFrames(const String& s) {
  std::vector<String> out;
  int start = 0;
  while (start < (int)s.length() && out.size() < 32) {
    int idx = s.indexOf('|', start);
    if (idx == -1) idx = s.length();
    String frame = s.substring(start, idx);
    if (frame.length()) out.push_back(frame);
    start = idx + 1;
  }
  return out;
}

static void playSlot(uint8_t slot) {
  for (const String& f : splitFrames(animFrames[slot])) Display_frame(f, animMs[slot]);
}

static void cuteAnimationHearts() { playSlot(0); }
static void cuteAnimationArrow() { playSlot(1); }
static void cuteAnimationCustom() { playSlot(2); }

static void sparkle(int times = 6, uint16_t interval = 120) {
  for (int i = 0; i < times; i++) {
    String f;
    int pos = random(DIGITS);
    for (int s = 0; s < pos; s++) f += ' ';
    Display_frame(f + "+", interval);
    Display_pause(interval);
  }
}

// Play frames twice right now (preview from the web editor).
void playPreview(const std::vector<String>& frames, uint16_t ms) {
  Display_stop();
  for (int r = 0; r < 2; r++)
    for (const String& f : frames) Display_frame(f, ms);
  Display_pause(150);
}

static void cuteAnimation() {
  typedef void (*Anim)();
  Anim anims[3];
  uint8_t n = 0;
  if (animHearts) anims[n++] = cuteAnimationHearts;
  if (animArrow) anims[n++] = cuteAnimationArrow;
  if (animCustom && animFrames[2].length()) anims[n++] = cuteAnimationCustom;
  if (n == 0) return;
  anims[random(n)]();
}

static void cuteMessage() {
  static const char* msgs[] = {"<3", "owo", "uwu", TXT_NICE_DAY, TXT_HELLO_FRIEND};
  const char* msg = msgs[random(sizeof(msgs) / sizeof(msgs[0]))];
  Display_text(msg, 2000, true);
}

void showRandomCute() {
  if (!cuteEnabled) return;
  bool hasAnim = cuteAnimations && (animHearts || animArrow || (animCustom && animFrames[2].length()));
  switch (random(hasAnim ? 4 : 3)) {
    case 0: cuteMessage(); break;
    case 1: sparkle(); break;
    case 2: pulse(TXT_HELLO_PULSE, 20, 200, 550); break;
    default: cuteAnimation(); break;
  }
  Display_pause(150);
}

// ----- Non blocking breathing/blinking animations -----
static bool breathActive = false;
static uint8_t breathPhase = 0;
static uint32_t breathTimer = 0;

static bool blinkActive = false;
static uint8_t fxLo = 0, fxHi = 255;   // levels of the running effect
static uint8_t blinkStep = 0;
static uint32_t blinkTimer = 0;

bool brightnessAnimationActive() {
  return breathActive || blinkActive;
}

static void updateBreathing() {
  if (!breathActive) return;
  switch (breathPhase) {
    case 0:
      VFD_brightness(fxLo);
      breathPhase = 1;
      break;
    case 1:
    case 3:
      if (!VFD_fading()) {
        breathTimer = millis();
        breathPhase++;
      }
      break;
    case 2:
      if (millis() - breathTimer >= 100) {
        VFD_brightness(fxHi);
        breathPhase = 3;
      }
      break;
    case 4:
      if (millis() - breathTimer >= 100) {
        VFD_brightness(baseBrightness());
        breathPhase = 5;
      }
      break;
    default:
      if (!VFD_fading()) breathActive = false;
      break;
  }
}

static void updateBlinking() {
  if (!blinkActive) return;
  if (millis() - blinkTimer < 150) return;
  blinkTimer = millis();
  if (blinkStep < 6) {
    VFD_forceBrightness(blinkStep % 2 ? fxHi : fxLo);
    blinkStep++;
  } else {
    VFD_forceBrightness(baseBrightness());
    blinkActive = false;
  }
}

void runAnimations() {
  updateBreathing();
  updateBlinking();
  if (breathActive || blinkActive) return;
  if (!animBreathing && !animBlinking) return;
  if (Display_busy()) return;
  if (!animationsConstant && millis() - lastAnimation < animationsIntervalMs) return;

  if (animBreathing) previewBrightnessFx(1, breathMin, breathMax);
  else previewBrightnessFx(2, blinkMin, blinkMax);
  lastAnimation = millis();
}

void previewBrightnessFx(uint8_t mode, uint8_t lo, uint8_t hi) {
  if (breathActive || blinkActive) return;
  fxLo = lo;
  fxHi = hi;
  if (mode == 1) {
    breathActive = true;
    breathPhase = 0;
  } else if (mode == 2) {
    blinkActive = true;
    blinkStep = 0;
    blinkTimer = millis() - 150;
  }
}
