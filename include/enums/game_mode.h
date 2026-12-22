#ifndef ENUMS_GAME_MODE_H
#define ENUMS_GAME_MODE_H

/* What the game does now: g_game_mode in the main program, level_game_mode in the levels. */
enum GameMode {
    GAME_MODE_DEBUG_MENU = -1,
    GAME_MODE_PLAY = 0,
    GAME_MODE_MOVIE = 1,
    GAME_MODE_CUTSCENE = 2,
    GAME_MODE_MENU = 3,
    GAME_MODE_MESSAGE = 4, /* stopped, with a message or a question on the screen */
    GAME_MODE_VENDOR = 5,
    GAME_MODE_SPACE = 6, /* the flight between two planets */
    GAME_MODE_SLIDESHOW = 7
};

#endif /* ENUMS_GAME_MODE_H */
