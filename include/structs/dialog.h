#ifndef STRUCTS_DIALOG_H
#define STRUCTS_DIALOG_H

#include "common.h"
#include "structs/moby.h"

/* What the hero must have for a step of a talk. */
enum DialogNeed {
    DIALOG_NEEDS_NOTHING = 0,
    DIALOG_NEEDS_PRICE = 1, /* the price of a gadget in bolts */
    DIALOG_NEEDS_ITEM = 2,
    DIALOG_NEEDS_ITEM_NOT_USED = 3, /* has it, but items_acquired is not set */
    DIALOG_NEEDS_SPECIAL_ITEM = 4, /* an entry of gSpecialItems */
    DIALOG_NEEDS_GOLD_BOLTS = 5,
    DIALOG_NEEDS_GOLDEN_WEAPON = 6 /* the bolts of a golden weapon, and 4 gold bolts */
};

/* DialogStep.flags */
#define DIALOG_STARTS_ITSELF 1 /* without the triangle button */
#define DIALOG_PLAYS_NEXT_SCENE 4 /* when this step is over, the scene of the next one starts */
#define DIALOG_TAKES_NEED 8 /* takes the price in bolts, or the entry of gSpecialItems, when it starts */

#define DIALOG_SCENE_IS_MOVIE 0x4000

/* One step of what a moby says to the hero. */
typedef struct DialogStep {
    s32 text; /* 0x00 the help text while the hero stands there; 0: none */
    s16 scene; /* 0x04 the scene to play; | DIALOG_SCENE_IS_MOVIE; -1: none */
    s16 after; /* 0x06 the step after this one */
    s16 need; /* 0x08 enum DialogNeed */
    s16 need_item; /* 0x0A the item, gadget or number it is about */
    s16 if_met; /* 0x0C the step to go to when the hero has it */
    s16 if_not; /* 0x0E and when not */
    u16 flags; /* 0x10 DIALOG_... */
    u8 pad12[10];
} DialogStep;

/* How far the talk with a moby is. It is part of the vars of the moby. */
typedef struct DialogState {
    u8 pad0[4];
    s16 last_step; /* 0x04 */
    s16 unk_06; /* 0x06; only the plumber reads it, for Batalia; nothing found sets it */
    u8 starts_itself; /* 0x08; 255: never starts */
    u8 is_set_up; /* 0x09 */
    u8 padA[2];
    f32 range; /* 0x0C the hero is near at twice this; also how far the moby may look away from it, in radians */
    u8 pad10[16];
    char *name; /* 0x20 of the one who talks, for debug texts; nothing here reads it (assumed) */
    u8 pad24[18];
    s16 step; /* 0x36 -1: nothing more to say */
    s32 step_since; /* 0x38 the frame when the step began */
    DialogStep *steps; /* 0x3C */
} DialogState;

/* Who started the scene that plays: a moby that the hero talked to. */
typedef struct SceneTrigger {
    u8 pad0[8];
    Moby *moby; /* 0x08 */
    DialogState *dialog; /* 0x0C goes on after the scene */
    s32 wait_until; /* 0x10 no talk starts before this frame of the level */
    s32 text; /* 0x14 of the step now */
} SceneTrigger;

#endif /* STRUCTS_DIALOG_H */
