# Third-party code and licenses

The project's own code is under `LICENSE`. These parts keep their own licenses;
the full texts are in `licenses/`.

## In this repository
| What | Where | License |
|---|---|---|
| Original project: FutabaVFD by 3KU_Delta (Marc Staehli), 2022, https://github.com/3KUdelta/FutabaVFD. Firmware 1.x was forked from it | display driver code (`firmware/src/vfd.cpp`, `vfd.h`) and the sketch it grew from; the idea of the animated digit change (`firmware/src/digitflip.cpp`, own implementation of its `flip()`), `docs/images/original-*`, `docs/8-MD-06INKM_manual_cn.pdf` | MIT, `licenses/FutabaVFD-MIT.txt` |
| ESP8266WebServer from the ESP8266 Arduino core, a modified copy (see `VFD_CLOCK_CHANGES.md` there) | `firmware/lib/ESP8266WebServer/` | LGPL-2.1, `licenses/LGPL-2.1.txt` |
| Adafruit GFX glcdfont 5x7 font data | `firmware/src/anim_editor_js.h` | BSD, `licenses/Adafruit-GFX-BSD.txt` |
| Display manual (8-MD-06INKM), from the manufacturer via the original project | `docs/8-MD-06INKM_manual_cn.pdf` | rights belong to the manufacturer |

## Fetched at build time (not in this repository)
| Library | License |
|---|---|
| GyverLibs Settings 1.4.3 | GPL-3.0, `licenses/GPL-3.0.txt` |
| GyverLibs GTL, GyverHTTP, StringUtils, Stamp, StreamIO, BSON, Table, FOR_MACRO, GyverDB (dependencies of Settings) | MIT |
| ArduinoJson (Benoit Blanchon) | MIT |
| Preferences (Volodymyr Shymanskyy) | MIT |
| PubSubClient (Nicholas O'Leary) | MIT |
| ESP8266 Arduino core | LGPL-2.1 |

Because the firmware links GyverLibs Settings (GPL-3.0), a compiled
`firmware.bin` is a combined work under GPL-3.0: whoever distributes the binary
must also offer its source, including this repository.
