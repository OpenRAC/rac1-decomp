#ifndef STRUCTS_ITEM_DEF_H
#define STRUCTS_ITEM_DEF_H

#include "common.h"

/* What the game knows of an item: item_defs[ITEM_...]. */
typedef struct ItemDef {
    s32 name_id; /* 0x00 text */
    s32 gold_name_id; /* 0x04 text: the name of the gold version, 0 none; not read here */
    s32 slot;        /* 0x08 the hero slot it goes in: 0 hand, 1 feet, 2 head, 3 back, 4 and 5 always on; -1 none */
    s32 joint;       /* 0x0C the hero's joint it hangs on */
    s32 oclass;      /* 0x10 class of its moby */
    s32 oclass2;     /* 0x14 and of the second one (the other boot), -1 none */
    s32 hands;       /* 0x18 how it is held: 0 loose, 1 one hand, 2 both hands */
    s32 unk_1C; /* 0x1C 1 for all that goes on the head or the back and for the Suck Cannon; not read */
    s32 unk_20; /* 0x20 only set: 32 when the hero takes the item in the hand */
    s32 idle_anim;   /* 0x24 animation of the hero who uses it; -1 none */
    s32 move_anim;   /* 0x28 the same while the hero moves */
    s32 crouch_anim; /* 0x2C */
    s32 anim_held;   /* 0x30 1: the animation goes on until the player lets go */
    s16 pickup_text; /* 0x34 message "got some ammo" (text) */
    s16 pickup_text_one; /* 0x36 the same for one piece */
    u16 icon;        /* 0x38 HUD_ICON_... */
    s16 ammo_class; /* 0x3A class of its ammo that lies around, 0 or below: none */
    s16 min_ammo_drop; /* 0x3C the Snagglebeast shakes at least so much out of the hero at once */
    s16 max_gold;    /* 0x3E the most gold versions; only the debug menu limits the number with it */
    u8 pad40[6];
    s16 ring_text;   /* 0x46 its name in the weapon ring */
    s16 gold_ring_text; /* 0x48 the same for the gold version */
    u8 pad4A[2];
} ItemDef;
typedef char item_def_size[(sizeof(ItemDef) == 0x4C) ? 1 : -1];

#endif /* STRUCTS_ITEM_DEF_H */
