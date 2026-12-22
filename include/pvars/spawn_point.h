#ifndef PVARS_SPAWN_POINT_H
#define PVARS_SPAWN_POINT_H

#include "common.h"

/* SpawnPointVars.flags */
#define SPAWN_POINT_AS_CLANK 0x2 /* only for Clank alone */
#define SPAWN_POINT_AS_RATCHET 0x4 /* only for Ratchet, also as Hologuise */
#define SPAWN_POINT_OFF 0x8
#define SPAWN_POINT_ON_FOOT 0x10 /* only in the control modes 0, 1 and 9 */

enum SpawnPointState { SPAWN_POINT_NEW = 0, SPAWN_POINT_MISSION_DONE = 1 };

/* Vars of MOBY_CLASS_CHECKPOINT */
typedef struct SpawnPointVars {
    s32 volume; /* 0x00 the hero sets the checkpoint when they come into this box */
    u8 pad4[4];
    s32 flags; /* 0x08 SPAWN_POINT_*; signed: Orxon does not match otherwise */
    s32 used; /* 0x0C */
    s32 every_time; /* 0x10 not 0: also when it is used */
    s32 hero_inside; /* 0x14 */
    s32 needs_mission; /* 0x18 it does nothing before this mission is done, -1 none */
} SpawnPointVars;

#endif /* PVARS_SPAWN_POINT_H */
