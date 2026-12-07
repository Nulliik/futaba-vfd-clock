// Animated digit change for the clock face (idea from 3KUdelta/FutabaVFD's
// flip(), MIT; own implementation): every digit that changes slides out while
// the new one slides in, drawn frame by frame into a CGRAM slot of its own.
// The slots (codes 1..6, normally the user characters) are only borrowed while
// the plain clock face is on the display and are restored right after.
#ifndef DIGITFLIP_H
#define DIGITFLIP_H

#include <Arduino.h>

enum FlipMode : uint8_t { FLIP_NONE = 0, FLIP_DOWN = 1, FLIP_UP = 2 };

// old/next: DIGITS display codes. Returns false if nothing could be animated
// (caller then writes `next` directly).
bool flipStart(const char* old, const char* next, uint8_t mode);
void flipTick();      // from loop(): next frame when due
bool flipActive();
void flipAbort();     // stop now: final text on the display, user characters back

#endif
