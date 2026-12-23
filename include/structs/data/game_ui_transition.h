#ifndef STRUCTS_DATA_GAME_UI_TRANSITION_H
#define STRUCTS_DATA_GAME_UI_TRANSITION_H

#include "common.h"

typedef struct {
    s32 start;
    s32 end; /* -1: play it once */
    s32 sound;
    s32 voice; /* -1 silent */
} SceneSoundCue;

#endif /* STRUCTS_DATA_GAME_UI_TRANSITION_H */
