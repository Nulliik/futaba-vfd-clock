// Non-blocking display sequencer: queues text frames (with optional
// brightness changes) and plays them from loop(). The clock is drawn
// only while the sequencer is idle.
#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>

#define DISP_KEEP_BRIGHTNESS -1
#define DISP_INSTANT 1          // fadeMs value: set the brightness at once (no fade)

void Display_tick();
bool Display_busy();
void Display_stop();

// Add a frame of display codes (already translated, may contain 0 = Ь).
void Display_rawFrame(const String& raw, uint16_t ms,
                      int16_t brightness = DISP_KEEP_BRIGHTNESS, uint16_t fadeMs = 0);
// Add a raw frame (UTF-8 text, cut to the display width).
void Display_frame(const String& text, uint16_t ms,
                   int16_t brightness = DISP_KEEP_BRIGHTNESS, uint16_t fadeMs = 0);
// Add text: short text is centred/left aligned and held for holdMs,
// long text scrolls from right to left.
void Display_text(const String& text, uint16_t holdMs, bool center = false);
// Blank pause.
void Display_pause(uint16_t ms);
// CGRAM bank (glyphs.h) for the frames added from now on; GB_USER unless a
// holiday theme queues its own frames. Set it back to GB_USER afterwards.
void Display_setBank(uint8_t bank);

#endif
