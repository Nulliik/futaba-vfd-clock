#include "notify.h"
#include "globals.h"
#include "display.h"
#include "vfd.h"

uint8_t notifyFlashes = 4;
uint8_t notifyRepeats = 2;
bool notifyPulse = true;

void notifyLoad() {
  notifyFlashes = min<uint8_t>(displayPrefs.getUChar("nt_flash", 4), 10);
  notifyRepeats = constrain(displayPrefs.getUChar("nt_rep", 2), 1, 5);
  notifyPulse = displayPrefs.getBool("nt_pulse", true);
}

void notifySave() {
  displayPrefs.putUChar("nt_flash", notifyFlashes);
  displayPrefs.putUChar("nt_rep", notifyRepeats);
  displayPrefs.putBool("nt_pulse", notifyPulse);
}

void showNotification(const String& text, uint16_t holdMs, bool center, int flashes, int repeats) {
  if (flashes < 0) flashes = notifyFlashes;
  if (repeats < 0) repeats = notifyRepeats;
  repeats = constrain(repeats, 1, 5);
  String raw = VFD_translate(text);
  bool fits = raw.length() <= DIGITS;
  // what flashes: the text itself if it fits, otherwise its first 8 characters
  String head = raw.substring(0, DIGITS);
  if (fits && center) {
    String pad;
    for (size_t i = 0; i < (DIGITS - raw.length()) / 2; i++) pad += ' ';
    head = pad + raw;
  }
  Display_stop();
  for (int i = 0; i < flashes; i++) {
    Display_rawFrame(head, 160, 255, DISP_INSTANT);
    Display_rawFrame("", 120, 255, DISP_INSTANT);
  }
  for (int r = 0; r < repeats; r++) {
    if (fits && notifyPulse) {
      // hold with a slow pulse: bright, dim, bright ...
      uint16_t left = holdMs;
      bool bright = true;
      while (left > 0) {
        uint16_t step = min<uint16_t>(left, 450);
        Display_rawFrame(head, step, bright ? 255 : 70, 300);
        bright = !bright;
        left -= step;
      }
    } else {
      Display_rawFrame("", 0, 255, DISP_INSTANT);   // full brightness for the text
      Display_text(text, holdMs, center);
    }
    if (r + 1 < repeats) Display_pause(400);
  }
  Display_pause(150);
}
