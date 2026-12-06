#ifndef SETTINGS_MENU_H
#define SETTINGS_MENU_H

enum SettingsMenuResult
{
    SETTINGS_MENU_STAY,
    SETTINGS_MENU_BACK
};

void showSettingsMenu();
SettingsMenuResult updateSettingsMenu();

#endif