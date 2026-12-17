#ifndef PVARS_SAND_MOUSE_H
#define PVARS_SAND_MOUSE_H

#include "structs/moby.h"
#include "structs/moby_motion.h"

/* How the sand mouse of the Sonic Summoner moves (sand_mouse_move_ctl). There is one at a time. */
typedef struct SandMouseWalk {
    MobyWalk walk; /* 0x00 */
    Moby *moby; /* 0x50 the one that comes to the hero */
} SandMouseWalk;

#endif /* PVARS_SAND_MOUSE_H */
