#ifndef SETTINGS_UI_H
#define SETTINGS_UI_H

#include <SettingsESP.h>

void buildSettings(sets::Builder& b);
void updateSettings(sets::Updater& u);
void markDisplayPrefsDirty();
void saveDisplayPrefs();
bool loadDisplayCfg();               // false if no new-format record yet
extern const char* const ANIM_KEY_F[];
extern const char* const ANIM_KEY_MS[];

#endif // SETTINGS_UI_H
