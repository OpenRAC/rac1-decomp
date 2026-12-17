#ifndef PVARS_SWING_TARGET_H
#define PVARS_SWING_TARGET_H

#include "common.h"

/* Variables of a Swingshot target, the kind that pulls and the kind the hero swings from. 0 takes the normal value. */
typedef struct {
    s32 toggled;        /* 0x00: not 0 turns a target that pulls off, and one to swing from on */
    f32 length;         /* 0x04: of the rope; for a pull, where it ends */
    s32 is_swing;       /* 0x08: swing on it; else it pulls the hero to it */
    f32 max_speed;      /* 0x0C */
    f32 first_max_speed; /* 0x10: instead of max_speed, for unk_14 */
    f32 unk_14;         /* 0x14: set when the hero starts to swing */
    u8 pad_18[4];
    s32 clip_volume;    /* 0x1C: no target while the hero is in it; < 0 for none */
    f32 max_range;      /* 0x20 */
    f32 rope_spring;    /* 0x24 */
    f32 rope_damping;   /* 0x28 */
    f32 rope_max_speed; /* 0x2C */
    u8 pad_30[4];
    s32 fixed_direction; /* 0x34: they swing only along the target's own direction */
} SwingTargetVars;

#endif /* PVARS_SWING_TARGET_H */
