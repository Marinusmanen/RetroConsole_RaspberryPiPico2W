#ifndef GAMES_MENU_H
#define GAMES_MENU_H

enum GamesMenuResult
{
    GAMES_MENU_STAY,
    GAMES_MENU_BACK,
    GAMES_MENU_START_PONG,
    GAMES_MENU_PLACEHOLDER
};

void showGamesMenu();
GamesMenuResult updateGamesMenu();

const char* getSelectedGameName();

#endif