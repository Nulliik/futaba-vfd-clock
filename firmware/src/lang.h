// Texts the display shows, chosen at build time. Only Russian exists now.
// To add a language: copy lang_ru.h to lang_xx.h, translate the strings and
// build with -DFW_LANG_XX in platformio.ini (see the #if below).
// Not covered here: the web UI (settings_ui.cpp, anim_editor_js.h; its weather
// preview repeats the TXT_WX_* labels), holiday greetings (THEMES in holiday.cpp)
// and owo/uwu/<3, which stay the same in every language.
#ifndef LANG_H
#define LANG_H

#if defined(FW_LANG_EN)
#include "lang_en.h"
#else
#include "lang_ru.h"
#endif

#endif
