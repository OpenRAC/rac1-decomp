#ifndef PVARS_ARIDIA_H
#define PVARS_ARIDIA_H

/* Mobys of Aridia (level 2) that sand_shark.c and background_ship_and_skid.c share. */

#include "structs/dialog.h"
#include "structs/joint_turn.h"
#include "structs/vector.h"


/* SkidVars.hunt: the hero has to kill the sand sharks that count themselves, and all nests, before Skid comes out. */
enum SharkHunt {
    HUNT_IS_OFF = 0, /* the hero is not in hunt_cuboid */
    HUNT_IS_ON = 1, /* the counters are on the HUD */
    HUNT_IS_DONE = 2
};

/* Skid McMarx (MOBY_CLASS_SKID_MCMARX_788, SkidMcMarxAridiaUpdate). The sand sharks and the nests count themselves in
   his vars: SandSharkVars.counter and SandSharkNestVars.counter say which moby he is. */
typedef struct SkidVars {
    DialogState dialog; /* 0x00 */
    JointTurn head; /* 0x40 joint 0 */
    JointTurn body; /* 0xC0 joint 1 */
    u8 pad_140[4];
    s32 checkpoint_cuboid; /* 0x144 no code reads it (assumed: as in SkidsAgentVars) */
    s32 hunt_cuboid; /* 0x148 */
    s32 sharks; /* 0x14C that are out now */
    s32 nests; /* 0x150 */
    s32 meeting_cuboid; /* 0x154 where he stands after the hunt */
    s32 doors[2]; /* 0x158 of the rocket, in aridia_mobys: they open after the hunt */
    s32 nests_element; /* 0x160 the counters on the HUD, -1 none */
    s32 sharks_element; /* 0x164 */
    s16 hunt_end_timer; /* 0x168 from the last kill to the fade to black */
    s16 fidget_timer; /* 0x16A */
    s32 talk_cuboid; /* 0x16C in there he can be spoken to from any distance, for the first step of the talk */
    Vec4A look_target; /* 0x170 a place he looks at when nothing goes on */
    s32 hunt; /* 0x180 enum SharkHunt */
    u8 pad_184[4];
    s32 notice_timer; /* 0x188 while it runs he looks at the hero */
    s32 look_timer; /* 0x18C ticks until a new look_target */
} SkidVars;

/* Moby.command of a door of the rocket (735, 736), 0 until Skid sets it (rocket_door1_update) */
#define ROCKET_DOOR_MUST_OPEN 1

#endif /* PVARS_ARIDIA_H */
