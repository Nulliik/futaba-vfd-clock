// Notifications (Home Assistant, HTTP API): made to be noticed. The text first
// flashes at full brightness, then a short text pulses while it is held and a
// long one scrolls; the whole thing can repeat.
#ifndef NOTIFY_H
#define NOTIFY_H

#include <Arduino.h>

extern uint8_t notifyFlashes;   // flashes before the text (0 = none)
extern uint8_t notifyRepeats;   // how many times the text is shown
extern bool notifyPulse;        // short text pulses in brightness while held

void notifyLoad();
void notifySave();
// flashes/repeats < 0: use the settings
void showNotification(const String& text, uint16_t holdMs, bool center = true, int flashes = -1, int repeats = -1);

#endif
