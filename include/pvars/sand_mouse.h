#ifndef PVARS_SAND_MOUSE_H
#define PVARS_SAND_MOUSE_H

#include "structs/moby.h"
#include "structs/moby_motion.h"

/* How the sand mouse of the Sonic Summoner moves (sand_mouse_move_ctl). There is one at a time. */
typedef struct SandMouseWalk {
    MobyWalk walk; /* 0x00 */
    Moby *moby; /* 0x50 the one that comes to the hero */
} SandMouseWalk;

/* Moby.state of the Sonic Summoner in the hand, set by the mouse. Nothing found reads it. */
enum SonicSummonerState { SUMMONER_MOUSE_COMES = 1, SUMMONER_MOUSE_FOLLOWS = 2 };

/* The house of the sand mouse, class 604 (sandmouse_house_update). */

/* State of the house of the sand mouse; its animations have the numbers of these comments. */
enum SandMouseHouseState {
    HOUSE_STARTS = 0,
    HOUSE_CLOSED = 1, /* 0 */
    HOUSE_WINDOW_OPENS = 2, /* 1 */
    HOUSE_WINDOW_OPEN = 3, /* 2 */
    HOUSE_DOOR_OPENS = 4, /* 3 */
    HOUSE_DOOR_OPEN = 5, /* 4 */
    HOUSE_DOOR_CLOSES = 6, /* 5 */
    HOUSE_WINDOW_CLOSES = 7, /* 6 */
    HOUSE_OFF = 8
};

/* Moby.command of the house (assumed: what it shows; the mouse gives 1, 3 and 5) */
enum SandMouseHouseCommand {
    HOUSE_CLOSE = 1,
    HOUSE_LOOK_OUT = 3,
    HOUSE_OPEN_4 = 4,
    HOUSE_OPEN = 5,
    HOUSE_CLOSE_DOOR = 6,
    HOUSE_CLOSE_7 = 7
};

typedef struct SandMouseHouseVars {
    f32 yaw; /* 0x00 it turns to this: to the hero, or to the mouse */
    f32 turn_velocity; /* 0x04 */
} SandMouseHouseVars;

#endif /* PVARS_SAND_MOUSE_H */
