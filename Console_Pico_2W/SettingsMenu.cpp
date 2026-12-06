#include "SettingsMenu.h"
#include "Audio.h"

#include <Arduino.h>
#include <PicoDVI.h>

// ==================================================
// Gedeelde onderdelen uit main
// ==================================================

extern DVIGFX8 display;

extern void drawCenteredText(
    const char* text,
    int y,
    int width,
    int height,
    int color
);

extern bool buttonWasPressed(
    uint8_t pin,
    bool& previousState
);

// ==================================================
// Kleuren
// ==================================================

#define COLOR_BLACK     0
#define COLOR_WHITE     1
#define COLOR_CYAN      2
#define COLOR_GREEN     3
#define COLOR_YELLOW    4
#define COLOR_RED       5
#define COLOR_DARK_GRAY 6

// ==================================================
// Knoppen
// ==================================================

#define BUTTON_UP_PIN   0
#define BUTTON_DOWN_PIN 2
#define BUTTON_B_PIN    4
#define BUTTON_A_PIN    5

bool previousSettingsUpState = HIGH;
bool previousSettingsDownState = HIGH;
bool previousSettingsBState = HIGH;
bool previousSettingsAState = HIGH;

// ==================================================
// Instellingen
// ==================================================

const char* settingNames[] =
{
    "Sound",
    "RAM Debug"
};

const int settingCount =
    sizeof(settingNames) /
    sizeof(settingNames[0]);

int selectedSetting = 0;

bool soundEnabled = true;
bool ramDebugEnabled = true;

// ==================================================
// Interne functies
// ==================================================

void resetSettingsButtonStates()
{
    previousSettingsUpState =
        digitalRead(BUTTON_UP_PIN);

    previousSettingsDownState =
        digitalRead(BUTTON_DOWN_PIN);

    previousSettingsAState =
        digitalRead(BUTTON_A_PIN);

    previousSettingsBState =
        digitalRead(BUTTON_B_PIN);
}

void drawSettingValue(
    int settingIndex,
    int y
)
{
    const char* valueText = "";

    if (settingIndex == 0)
    {
        valueText =
            soundEnabled ? "ON" : "OFF";
    }
    else if (settingIndex == 1)
    {
        valueText =
            ramDebugEnabled ? "ON" : "OFF";
    }

    drawCenteredText(
        valueText,
        y + 12,
        1,
        1,
        settingIndex == selectedSetting
            ? COLOR_YELLOW
            : COLOR_DARK_GRAY
    );
}

// ==================================================
// Settings tekenen
// ==================================================

void showSettingsMenu()
{
    resetSettingsButtonStates();

    display.fillScreen(COLOR_BLACK);

    drawCenteredText(
        "Settings",
        20,
        2,
        2,
        COLOR_WHITE
    );

    for (int i = 0; i < settingCount; i++)
    {
        int y = 85 + i * 50;

        if (i == selectedSetting)
        {
            display.drawRect(
                60,
                y - 8,
                200,
                36,
                COLOR_YELLOW
            );
        }

        drawCenteredText(
            settingNames[i],
            y,
            1,
            1,
            i == selectedSetting
                ? COLOR_YELLOW
                : COLOR_WHITE
        );

        drawSettingValue(i, y);
    }

    drawCenteredText(
        "Up/Down: Move  A: Change  B: Back",
        220,
        1,
        1,
        COLOR_DARK_GRAY
    );
}

// ==================================================
// Settings verwerken
// ==================================================

SettingsMenuResult updateSettingsMenu()
{
    int previousSelection =
        selectedSetting;

    if (buttonWasPressed(
            BUTTON_UP_PIN,
            previousSettingsUpState))
    {
        selectedSetting--;

        if (selectedSetting < 0)
        {
            selectedSetting =
                settingCount - 1;
        }
    }

    if (buttonWasPressed(
            BUTTON_DOWN_PIN,
            previousSettingsDownState))
    {
        selectedSetting++;

        if (selectedSetting >= settingCount)
        {
            selectedSetting = 0;
        }
    }

    if (selectedSetting != previousSelection)
    {
        playMenuMoveSound();
        showSettingsMenu();
    }

    if (buttonWasPressed(
            BUTTON_A_PIN,
            previousSettingsAState))
    {
        playSelectSound();

        if (selectedSetting == 0)
        {
            soundEnabled =
                !soundEnabled;
        }
        else if (selectedSetting == 1)
        {
            ramDebugEnabled =
                !ramDebugEnabled;
        }

        showSettingsMenu();
    }

    if (buttonWasPressed(
            BUTTON_B_PIN,
            previousSettingsBState))
    {
        playBackSound();

        return SETTINGS_MENU_BACK;
    }

    return SETTINGS_MENU_STAY;
}