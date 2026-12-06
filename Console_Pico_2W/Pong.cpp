#include "Pong.h"

// Het displayobject bestaat al in je hoofdscript.
// Met extern vertellen we dat dit bestand hetzelfde object gebruikt.
extern DVIGFX8 display;

// Deze functies bestaan ook al in je hoofdscript.
extern void drawCenteredText(
    const char* text,
    int y,
    int width,
    int height,
    int color
);

// Kleurindexen moeten gelijk zijn aan die van je hoofdscript.
#define COLOR_BLACK  0
#define COLOR_WHITE  1
#define COLOR_YELLOW 4

void startPong()
{
    display.fillScreen(COLOR_BLACK);

    drawCenteredText(
        "PONG",
        50,
        3,
        3,
        COLOR_WHITE
    );

    drawCenteredText(
        "Press B to return",
        180,
        1,
        1,
        COLOR_YELLOW
    );
}

void updatePong()
{
    // Hier komt straks:
    // - paddle-input
    // - balbeweging
    // - botsingen
    // - tekenen
}

void stopPong()
{
    // Voor nu hoeft hier nog niets opgeruimd te worden.
}