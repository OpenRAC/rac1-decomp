#ifndef PVARS_GLOVE_H
#define PVARS_GLOVE_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Moby.state of the gloves that throw */
enum GloveState {
    GLOVE_STARTS = 0,
    GLOVE_COMES_OUT = 1, /* its animation plays */
    GLOVE_READY = 2,
    GLOVE_THROWS = 3,
    GLOVE_THROWN = 4, /* until the hero's animation is over */
    GLOVE_GOES = 5,
    GLOVE_GONE = 6
};

/* Bomb Glove, Glove of Doom and Decoy Glove */
typedef struct GloveVars {
    u8 pad_00[64];
    Vec4 grip; /* 0x40 the palm */
    Moby *held; /* 0x50 what it will throw next */
    s32 use_timer; /* 0x54 frames until it can throw again */
    s32 delay; /* 0x58 the Bomb Glove does nothing in its first 3 frames */
} GloveVars;

/* Mine Glove */
typedef struct MineGloveVars {
    u8 pad_00[64];
    Vec4 grip; /* 0x40 */
    Moby *held; /* 0x50 */
    s32 refill_timer; /* 0x54 frames until the next mine is in the hand */
    s32 use_timer; /* 0x58 */
    s32 delay; /* 0x5C */
} MineGloveVars;

/* When the hero's animation lets go of what a glove holds: thrown while walking, in the first person view, or standing
   still. */
#define GLOVE_LETS_GO                                                                                        \
    ((g_hero.item_anim_active && g_hero.item_anim_frames == scale_ticks(17)) ||                              \
     ((pad0_pressed & g_hero.items[0].button_mask) && g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON && \
      get_ammo(-1)) ||                                                                                       \
     (g_hero.state.current == HERO_STATE_GLOVE_THROW && g_hero.state_timer == scale_ticks(16)))

/* Where the throwing hand is, in front of the hero and a little to the right, whatever its animation does. */
#define GLOVE_HAND_POS(pos, hero, height)                                                                        \
    (pos)[0] = FastCos(FastAddRots(-0.361968011f, fast_atan2((hero).facing_x, (hero).facing_y))) * 0.859039009f; \
    (pos)[1] = FastSin(FastAddRots(-0.361968011f, fast_atan2((hero).facing_x, (hero).facing_y))) * 0.859039009f; \
    (pos)[2] = 0.0f;                                                                                             \
    FastVecAdd(pos, pos, &(hero).motion.pos);                                                                    \
    (pos)[2] += (height);

#endif /* PVARS_GLOVE_H */
