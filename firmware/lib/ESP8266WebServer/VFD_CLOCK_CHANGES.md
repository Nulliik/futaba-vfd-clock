Copy of the ESP8266 Arduino core's ESP8266WebServer (LGPL-2.1, see the source
headers), taken from framework-arduinoespressif8266 (platform espressif8266 4.2.1).
PlatformIO uses this copy instead of the core one because it is in the project's lib/.

Changes for the VFD clock (search for "VFD clock"):
- HTTP_MAX_DATA_WAIT, HTTP_MAX_POST_WAIT, HTTP_MAX_SEND_WAIT: 5000 -> 1500 ms
- the accepted client gets HTTP_MAX_DATA_WAIT as its read timeout (was 5000 ms)

A browser that opens a connection and stalls (seen with some extensions) used
to block loop() for 5 s at a time.
