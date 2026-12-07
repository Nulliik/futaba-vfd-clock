#ifndef ANIMATIONS_H
#define ANIMATIONS_H

#include <Arduino.h>
#include <vector>

std::vector<String> splitFrames(const String& s);
void playPreview(const std::vector<String>& frames, uint16_t ms);
void displayWelcome();
void showRandomCute();      // queues a random message/animation (non-blocking)
void runAnimations();       // breathing / blinking, call from loop()
bool brightnessAnimationActive();
// Runs one breathing (mode 1) or blinking (mode 2) cycle now with the given levels.
void previewBrightnessFx(uint8_t mode, uint8_t lo, uint8_t hi);

#endif // ANIMATIONS_H
