#include <PicoDVI.h>

#include "Pong.h"
#include "Audio.h"
#include "GamesMenu.h"
#include "SettingsMenu.h"

// ==================================================
// Kleurenpalet
// ==================================================

#define COLOR_BLACK     0
#define COLOR_WHITE     1
#define COLOR_CYAN      2
#define COLOR_GREEN     3
#define COLOR_YELLOW    4
#define COLOR_RED       5
#define COLOR_DARK_GRAY 6

// 8-bit kleur en één framebuffer.
// Dit gebruikt veel minder RAM dan DVIGFX16.
DVIGFX8 display(
    DVI_RES_320x240p60,
    false,
    pico_sock_cfg
);

// ==================================================
// Controllerpinnen
// ==================================================

#define BUTTON_UP_PIN     0
#define BUTTON_LEFT_PIN   1
#define BUTTON_DOWN_PIN   2
#define BUTTON_RIGHT_PIN  3
#define BUTTON_B_PIN      4
#define BUTTON_A_PIN      5

// ==================================================
// Consoleschermen
// ==================================================

enum ConsoleScreen
{
    SCREEN_STARTUP,
    SCREEN_CONTROLLER_SEARCH,
    SCREEN_HOME,
    SCREEN_GAMES,
    SCREEN_SETTINGS,
    SCREEN_GAME_PLACEHOLDER,
    SCREEN_PONG
};

ConsoleScreen currentScreen = SCREEN_STARTUP;

// ==================================================
// Controllerstatus
// ==================================================

bool wiredControllerActive = false;

bool previousUpState = HIGH;
bool previousDownState = HIGH;
bool previousBState = HIGH;
bool previousAState = HIGH;

// ==================================================
// Laatste text variabelen
// ==================================================

int lastTextWidth = 1;
int lastTextHeight = 1;
int lastTextColor = COLOR_WHITE;

// ==================================================
// Texts
// ==================================================

const char* versionText = "V0.0.2";
const char* consoleName = "MarinosConsole";

// ==================================================
// RAM/heap-monitor Debug
// ==================================================

unsigned long previousRamUpdateTime = 0;
const unsigned long ramUpdateInterval = 500;

// ==================================================
// Menu
// ==================================================

const char* homeMenuItems[] =
{
    "Games",
    "Settings"
};

const int menuItemCount = 2;

int selectedMenuItem = 0;

// ==================================================
// Zoekanimatie
// ==================================================

unsigned long previousDotTime = 0;
const unsigned long dotInterval = 500;

int dotAmount = 0;

// ==================================================
// Functieprototypes
// ==================================================

void configureButtons();

void showStartupScreen();
void showControllerSearchScreen();
void updateControllerSearchScreen();

void showHomeScreen();
void updateHomeScreen();

void showGamePlaceholder();

void updateRamMonitor();

void drawCenteredText(
    const char* text,
    int y,
    int width = -1,
    int height = -1,
    int color = -1
);

void drawText(
    const char* text,
    int x,
    int y,
    int width = -1,
    int height = -1,
    int color = -1
);

bool buttonWasPressed(
    uint8_t pin,
    bool& previousState
);

// ==================================================
// Setup
// ==================================================

void setup()
{
    configureButtons();

    initializeAudio();

    display.begin();

    // Palette-indexen aan echte RGB565-kleuren koppelen.
    display.setColor(COLOR_BLACK, 0x0000);
    display.setColor(COLOR_WHITE, 0xFFFF);
    display.setColor(COLOR_CYAN, 0x07FF);
    display.setColor(COLOR_GREEN, 0x07E0);
    display.setColor(COLOR_YELLOW, 0xFFE0);
    display.setColor(COLOR_RED, 0xF800);
    display.setColor(COLOR_DARK_GRAY, 0x4208);

    showStartupScreen();

    waitWhileUpdatingAudio(7000);

    currentScreen = SCREEN_CONTROLLER_SEARCH;
    showControllerSearchScreen();
}

// ==================================================
// Loop
// ==================================================

void loop()
{
    updateAudio();

    switch (currentScreen)
    {
        case SCREEN_STARTUP:
        {
            // Het opstartscherm wordt in setup afgehandeld.
            break;
        }

        case SCREEN_CONTROLLER_SEARCH:
        {
            updateControllerSearchScreen();
            break;
        }

        case SCREEN_HOME:
        {
            updateHomeScreen();
            break;
        }

        case SCREEN_GAMES:
        {
            GamesMenuResult result =
                updateGamesMenu();

            if (result == GAMES_MENU_BACK)
            {
                currentScreen = SCREEN_HOME;
                showHomeScreen();
            }
            else if (
                result == GAMES_MENU_START_PONG)
            {
                currentScreen = SCREEN_PONG;
                startPong();
            }
            else if (
                result == GAMES_MENU_PLACEHOLDER)
            {
                currentScreen =
                    SCREEN_GAME_PLACEHOLDER;

                showGamePlaceholder();
            }

            break;
        }

        case SCREEN_SETTINGS:
        {
            SettingsMenuResult result =
                updateSettingsMenu();

            if (result == SETTINGS_MENU_BACK)
            {
                currentScreen = SCREEN_HOME;
                showHomeScreen();
            }

            break;
        }

        case SCREEN_GAME_PLACEHOLDER:
        {
            if (buttonWasPressed(
                    BUTTON_B_PIN,
                    previousBState))
            {
                playBackSound();

                currentScreen = SCREEN_GAMES;
                showGamesMenu();
            }

            break;
        }

        case SCREEN_PONG:
        {
            updatePong();

            if (buttonWasPressed(
                    BUTTON_B_PIN,
                    previousBState))
            {
                stopPong();

                playBackSound();

                currentScreen = SCREEN_GAMES;
                showGamesMenu();
            }

            break;
        }
    }
    updateRamMonitor();
}

// ==================================================
// Knoppen configureren
// ==================================================

void configureButtons()
{
    pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
    pinMode(BUTTON_LEFT_PIN, INPUT_PULLUP);
    pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
    pinMode(BUTTON_RIGHT_PIN, INPUT_PULLUP);
    pinMode(BUTTON_B_PIN, INPUT_PULLUP);
    pinMode(BUTTON_A_PIN, INPUT_PULLUP);
}

// ==================================================
// Opstartscherm
// ==================================================

void showStartupScreen()
{
    display.fillScreen(COLOR_BLACK);

    drawCenteredText(
        consoleName,
        55,
        3,
        3,
        COLOR_WHITE
    );

    drawCenteredText(
        versionText,
        125,
        2,
        2,
        COLOR_WHITE
    );

    playStartupSound();
}

// ==================================================
// Controllerzoekscherm
// ==================================================

void showControllerSearchScreen()
{
    display.fillScreen(COLOR_BLACK);

    drawCenteredText(
        consoleName,
        35
    );

    drawCenteredText(
        "Searching for Bluetooth controller",
        115,
        1,
        1,
        COLOR_CYAN
    );

    drawCenteredText(
        "Press A if using",
        165,
        1,
        1,
        COLOR_WHITE
    );

    drawCenteredText(
        "a wired controller",
        180
    );

    dotAmount = 0;
    previousDotTime = millis();
}

void updateControllerSearchScreen()
{
    // Zoekanimatie bijwerken.
    if (
        millis() - previousDotTime
        >= dotInterval
    )
    {
        previousDotTime = millis();

        dotAmount++;

        if (dotAmount > 3)
        {
            dotAmount = 0;
        }

        // Alleen het puntengedeelte wissen.
        display.fillRect(
            270,
            105,
            40,
            25,
            COLOR_BLACK
        );

        display.setCursor(270, 115);
        display.setTextColor(COLOR_CYAN);
        display.setTextSize(1);

        for (int i = 0; i < dotAmount; i++)
        {
            display.print(".");
        }
    }

    // A activeert de bedrade controller.
    if (buttonWasPressed(
            BUTTON_A_PIN,
            previousAState))
    {
        wiredControllerActive = true;

        playSelectSound();

        currentScreen = SCREEN_HOME;
        showHomeScreen();
    }
}

// ==================================================
// Homescreen
// ==================================================

void showHomeScreen()
{
    display.fillScreen(COLOR_BLACK);

    drawCenteredText(
        "Home",
        25,
        2,
        2,
        COLOR_WHITE
    );

    drawText(
        consoleName, 
        1, 
        3, 
        1, 
        1, 
        COLOR_WHITE
    );

    drawText(
        versionText, 
        1, 
        12, 
        1, 
        1, 
        COLOR_WHITE
    );

    drawCenteredText(
        "Wired controller connected",
        55,
        1,
        1,
        COLOR_GREEN
    );

    int currentColor;

    // Menu-items tekenen.
    for (int i = 0; i < menuItemCount; i++)
    {
        int y = 100 + (i * 30);

        if (i == selectedMenuItem)
        {
            display.fillRect(
                55,
                y - 5,
                210,
                20,
                COLOR_WHITE
            );

            currentColor = COLOR_BLACK;
        }
        else
        {
            currentColor = COLOR_WHITE;
        }

        drawCenteredText(
            homeMenuItems[i],
            y,
            1,
            1,
            currentColor
        );
    }

    drawCenteredText(
        "Up/Down: Navigate  A: Select",
        220,
        1,
        1,
        COLOR_DARK_GRAY
    );
}

void updateHomeScreen()
{
    bool menuChanged = false;

    if (buttonWasPressed(
            BUTTON_UP_PIN,
            previousUpState))
    {
        selectedMenuItem--;

        playMenuMoveSound();

        if (selectedMenuItem < 0)
        {
            selectedMenuItem =
                menuItemCount - 1;
        }

        menuChanged = true;
    }

    if (buttonWasPressed(
            BUTTON_DOWN_PIN,
            previousDownState))
    {
        selectedMenuItem++;

        playMenuMoveSound();

        if (selectedMenuItem >= menuItemCount)
        {
            selectedMenuItem = 0;
        }

        menuChanged = true;
    }

    if (menuChanged)
    {
        showHomeScreen();
    }

    if (buttonWasPressed(
            BUTTON_A_PIN,
            previousAState))
    {
        playSelectSound();

        if (selectedMenuItem == 0)
        {
            currentScreen = SCREEN_GAMES;
            showGamesMenu();
        }
        else if (selectedMenuItem == 1)
        {
            currentScreen = SCREEN_SETTINGS;
            showSettingsMenu();
        }
    }
}

// ==================================================
// Tijdelijk gamescherm
// ==================================================

void showGamePlaceholder()
{
    display.fillScreen(COLOR_BLACK);

    drawCenteredText(
        getSelectedGameName(),
        80,
        2,
        2,
        COLOR_YELLOW
    );

    drawCenteredText(
        "Game will be added later",
        130,
        1,
        1,
        COLOR_WHITE
    );

    drawCenteredText(
        "Press B to return",
        180
    );
}

// ==================================================
// Knopdetectie
// ==================================================

bool buttonWasPressed(
    uint8_t pin,
    bool& previousState
)
{
    bool currentState =
        digitalRead(pin);

    // Detecteer alleen de overgang:
    // HIGH -> LOW
    bool pressed =
        previousState == HIGH &&
        currentState == LOW;

    if (pressed)
    {
        delay(15);

        currentState =
            digitalRead(pin);

        pressed =
            currentState == LOW;
    }

    previousState = currentState;

    return pressed;
}

// ==================================================
// Tekst centreren
// ==================================================

void drawCenteredText(
    const char* text,
    int y,
    int width,
    int height,
    int color
)
{
    if (width != -1)
    {
        lastTextWidth = width;
    }

    if (height != -1)
    {
        lastTextHeight = height;
    }

    if (color != -1)
    {
        lastTextColor = color;
    }

    display.setTextSize(
        lastTextWidth,
        lastTextHeight
    );

    display.setTextColor(
        lastTextColor
    );

    int16_t boundsX;
    int16_t boundsY;
    uint16_t boundsWidth;
    uint16_t boundsHeight;

    display.getTextBounds(
        text,
        0,
        y,
        &boundsX,
        &boundsY,
        &boundsWidth,
        &boundsHeight
    );

    int cursorX =
        (display.width() - boundsWidth) / 2;

    display.setCursor(cursorX, y);
    display.print(text);
}

// ==================================================
// normal Text show
// ==================================================

void drawText(
    const char* text,
    int x,
    int y,
    int width,
    int height,
    int color
)
{
    if (width != -1)
    {
        lastTextWidth = width;
    }

    if (height != -1)
    {
        lastTextHeight = height;
    }

    if (color != -1)
    {
        lastTextColor = color;
    }

    display.setCursor(x, y);

    display.setTextSize(
        lastTextWidth,
        lastTextHeight
    );

    display.setTextColor(
        lastTextColor
    );

    display.print(text);
}

void updateRamMonitor()
{
    unsigned long currentTime = millis();

    if (
        currentTime - previousRamUpdateTime
        < ramUpdateInterval
    )
    {
        return;
    }

    previousRamUpdateTime = currentTime;

    uint32_t totalHeap =
        rp2040.getTotalHeap();

    uint32_t usedHeap =
        rp2040.getUsedHeap();

    uint32_t usedPercentage = 0;

    if (totalHeap > 0)
    {
        usedPercentage =
            (usedHeap * 100UL) / totalHeap;
    }

    char ramText[16];

    snprintf(
        ramText,
        sizeof(ramText),
        "RAM %lu%%",
        static_cast<unsigned long>(
            usedPercentage
        )
    );

    int savedWidth = lastTextWidth;
    int savedHeight = lastTextHeight;
    int savedColor = lastTextColor;

    display.setTextSize(1, 1);

    int16_t boundsX;
    int16_t boundsY;

    uint16_t textWidth;
    uint16_t textHeight;

    display.getTextBounds(
        ramText,
        0,
        0,
        &boundsX,
        &boundsY,
        &textWidth,
        &textHeight
    );

    int textX =
        display.width() - textWidth - 3;

    display.fillRect(
        245,
        0,
        75,
        12,
        COLOR_BLACK
    );

    drawText(
        ramText,
        textX,
        2,
        1,
        1,
        COLOR_GREEN
    );

    lastTextWidth = savedWidth;
    lastTextHeight = savedHeight;
    lastTextColor = savedColor;

    display.setTextSize(
        lastTextWidth,
        lastTextHeight
    );

    display.setTextColor(
        lastTextColor
    );
}

void waitWhileUpdatingAudio(
    unsigned long duration
)
{
    unsigned long startTime = millis();

    while (millis() - startTime < duration)
    {
        updateAudio();
    }
}
