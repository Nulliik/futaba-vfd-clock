#ifndef WEATHER_H
#define WEATHER_H

#include <Arduino.h>

// Blocking HTTPS request (bounded by a 4 s timeout). Call from loop() only,
// never from a web UI callback: set weatherFetchRequested instead.
void fetchWeather();
// Temperature as the display shows it (format and "+" from the settings).
String weatherTempText(int tempC);
// English description as the display shows it (OWM group, at most 8 letters).
String weatherShortEn(const String& main);
// Queues the weather on the display using the current display settings
// (tempC may be a preview value; the other items use the last fetched data).
void queueWeather(int tempC);

#endif // WEATHER_H
