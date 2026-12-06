#include "GamesMenu.h"
#include "Audio.h"

#include <Arduino.h>
#include <PicoDVI.h>

// ==================================================
// Gedeelde onderdelen uit het main-script
// ==================================================

extern DVIGFX8 display;

extern void drawCenteredText(
    const char* text,
    int y,
    int width,
    int height,
    int color
);

extern void drawText(
    const char* text,
    int x,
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
// Zelfde kleurindexen als in main
// ==================================================

#define COLOR_BLACK     0
#define COLOR_WHITE     1
#define COLOR_CYAN      2
#define COLOR_GREEN     3
#define COLOR_YELLOW    4
#define COLOR_RED       5
#define COLOR_DARK_GRAY 6

// ==================================================
// Controllerpinnen
// ==================================================

#define BUTTON_UP_PIN     0
#define BUTTON_LEFT_PIN   1
#define BUTTON_DOWN_PIN   2
#define BUTTON_RIGHT_PIN  3
#define BUTTON_B_PIN      4
#define BUTTON_A_PIN      5

// Deze knopstatussen zijn alleen van het Games-menu.
bool previousGamesUpState = HIGH;
bool previousGamesLeftState = HIGH;
bool previousGamesDownState = HIGH;
bool previousGamesRightState = HIGH;
bool previousGamesBState = HIGH;
bool previousGamesAState = HIGH;

// ==================================================
// Games
// ==================================================

const char* gameNames[] =
{
    "Pong",
    "Game 2",
    "Game 3",
    "Game 4",
    "Game 5",
    "Game 6",
    "Game 7",
    "Game 8",
    "Game 9"
};

const int gameCount =
    sizeof(gameNames) / sizeof(gameNames[0]);

int selectedGame = 0;

// ==================================================
// Interne functies
// ==================================================

void drawGameCard(
    int gameIndex,
    int column,
    int row
);

void resetGamesButtonStates()
{
    previousGamesUpState =
        digitalRead(BUTTON_UP_PIN);

    previousGamesLeftState =
        digitalRead(BUTTON_LEFT_PIN);

    previousGamesDownState =
        digitalRead(BUTTON_DOWN_PIN);

    previousGamesRightState =
        digitalRead(BUTTON_RIGHT_PIN);

    previousGamesAState =
        digitalRead(BUTTON_A_PIN);

    previousGamesBState =
        digitalRead(BUTTON_B_PIN);
}

// ==================================================
// Games-menu tekenen
// ==================================================

void showGamesMenu()
{
    resetGamesButtonStates();

    display.fillScreen(COLOR_BLACK);

    drawCenteredText(
        "Games",
        12,
        2,
        2,
        COLOR_WHITE
    );

    for (int i = 0; i < gameCount; i++)
    {
        int column = i % 3;
        int row = i / 3;

        drawGameCard(
            i,
            column,
            row
        );
    }

    drawCenteredText(
        "D-pad: Move  A: Start  B: Back",
        228,
        1,
        1,
        COLOR_DARK_GRAY
    );
}

// ==================================================
// Een gamekaart tekenen
// ==================================================

void drawGameCard(
    int gameIndex,
    int column,
    int row
)
{
    const int cardWidth = 88;
    const int cardHeight = 55;

    const int gapX = 10;
    const int gapY = 8;

    const int startX = 18;
    const int startY = 42;

    int x =
        startX +
        column * (cardWidth + gapX);

    int y =
        startY +
        row * (cardHeight + gapY);

    bool selected =
        gameIndex == selectedGame;

    int borderColor =
        selected
            ? COLOR_YELLOW
            : COLOR_DARK_GRAY;

    display.drawRect(
        x,
        y,
        cardWidth,
        cardHeight,
        borderColor
    );

    display.fillRect(
        x + 4,
        y + 4,
        cardWidth - 8,
        31,
        COLOR_DARK_GRAY
    );

    if (gameIndex == 0)
    {
        // Pong-thumbnail
        display.fillRect(
            x + 12,
            y + 10,
            3,
            19,
            COLOR_WHITE
        );

        display.fillRect(
            x + cardWidth - 15,
            y + 10,
            3,
            19,
            COLOR_WHITE
        );

        display.fillRect(
            x + cardWidth / 2,
            y + 18,
            3,
            3,
            COLOR_WHITE
        );
    }
    else
    {
        display.drawRect(
            x + 28,
            y + 10,
            32,
            18,
            COLOR_WHITE
        );
    }

    display.setTextSize(1, 1);

    int16_t boundsX;
    int16_t boundsY;
    uint16_t nameWidth;
    uint16_t nameHeight;

    display.getTextBounds(
        gameNames[gameIndex],
        0,
        0,
        &boundsX,
        &boundsY,
        &nameWidth,
        &nameHeight
    );

    int nameX =
        x + (cardWidth - nameWidth) / 2;

    drawText(
        gameNames[gameIndex],
        nameX,
        y + 42,
        1,
        1,
        selected
            ? COLOR_YELLOW
            : COLOR_WHITE
    );
}

// ==================================================
// Games-menu bijwerken
// ==================================================

GamesMenuResult updateGamesMenu()
{
    int previousSelection = selectedGame;

    if (buttonWasPressed(
            BUTTON_LEFT_PIN,
            previousGamesLeftState))
    {
        if (selectedGame % 3 > 0)
        {
            selectedGame--;
        }
    }

    if (buttonWasPressed(
            BUTTON_RIGHT_PIN,
            previousGamesRightState))
    {
        if (
            selectedGame % 3 < 2 &&
            selectedGame + 1 < gameCount
        )
        {
            selectedGame++;
        }
    }

    if (buttonWasPressed(
            BUTTON_UP_PIN,
            previousGamesUpState))
    {
        if (selectedGame >= 3)
        {
            selectedGame -= 3;
        }
    }

    if (buttonWasPressed(
            BUTTON_DOWN_PIN,
            previousGamesDownState))
    {
        if (selectedGame + 3 < gameCount)
        {
            selectedGame += 3;
        }
    }

    if (selectedGame != previousSelection)
    {
        playMenuMoveSound();
        showGamesMenu();
    }

    if (buttonWasPressed(
            BUTTON_A_PIN,
            previousGamesAState))
    {
        playSelectSound();

        if (selectedGame == 0)
        {
            return GAMES_MENU_START_PONG;
        }

        return GAMES_MENU_PLACEHOLDER;
    }

    if (buttonWasPressed(
            BUTTON_B_PIN,
            previousGamesBState))
    {
        playBackSound();

        return GAMES_MENU_BACK;
    }

    return GAMES_MENU_STAY;
}

const char* getSelectedGameName()
{
    return gameNames[selectedGame];
}