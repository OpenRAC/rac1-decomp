#ifndef STRUCTS_HERO_ATTACK_H
#define STRUCTS_HERO_ATTACK_H

#include "common.h"

/* One wrench attack (attack_records; Hero.attack_record is the index). Our names. */
typedef struct {
    s32 kind;           /* 0x00: 0 for the swings that chain into each other */
    s32 swing;          /* 0x04: which swing of the chain */
    s32 chain_frame;    /* 0x08: the chain goes on when the next attack starts before this frame */
    s32 buffer_frame;   /* 0x0C: a press after this frame starts the next attack */
    s32 next_frame;     /* 0x10: the next attack starts at this frame */
    s32 jump_frame;     /* 0x14: a jump can cut the attack off from this frame */
    s32 end_frame;      /* 0x18: the attack is over at this frame */
    s32 hit_start_frame; /* 0x1C: the wrench hits from this frame */
    s32 hit_end_frame;  /* 0x20: to this one */
    u8 pad_24[8];
} HeroAttack;

/* Animation of the wrench moby for attack 0; the others follow in the order of attack_records. */
#define WRENCH_ANIM_ATTACK 12

#endif /* STRUCTS_HERO_ATTACK_H */
