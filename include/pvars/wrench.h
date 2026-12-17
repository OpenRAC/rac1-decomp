#ifndef PVARS_WRENCH_H
#define PVARS_WRENCH_H

#include "structs/vector.h"

/* Moby.state of the wrench. */
enum WrenchState {
    WRENCH_IN_HAND = 0,
    WRENCH_FLIES = 10, /* away from the hero */
    WRENCH_RETURNS = 11
};

/* OmniWrench (item) */
typedef struct WrenchVars {
    Vec4 trail_matrix[4]; /* 0x00 place of the trail of a swing */
    Vec4 direction; /* 0x40 the way it was thrown */
    Vec4 target; /* 0x50 what the hero aims at, if has_target */
    f32 speed; /* 0x60 per frame */
    f32 acceleration; /* 0x64 */
    u8 pad68[4];
    s32 hit_timer; /* 0x6C frames until it can hit again in the air */
    f32 trail_frame; /* 0x70 0: no trail, 1: it starts */
    s16 swing_count; /* 0x74 goes up with each new swing */
    s16 near_wall; /* 0x76 thrown right in front of a wall */
    s16 trail_anim; /* 0x78 the swing that the trail belongs to: HERO_ANIM_... */
    u8 pad7A[2];
    s16 trail_count; /* 0x7C swing_count when the last trail began */
    s16 has_target; /* 0x7E */
} WrenchVars;

#endif /* PVARS_WRENCH_H */
