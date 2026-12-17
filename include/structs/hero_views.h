#ifndef STRUCTS_HERO_VIEWS_H
#define STRUCTS_HERO_VIEWS_H

#include "common.h"

/* Something the hero does after standing still for a while (idle_fidgets). Our names. */
typedef struct {
    u8 unk00[68];
    s32 is_state;   /* 0x44: 1: a hero state of its own, 0: only an animation */
    s32 anim;       /* 0x48 */
    u8 unk4C[4];
    s32 item_id;    /* 0x50: only with this item in hand; -1 any */
    u8 unk54[4];
    f32 interval;   /* 0x58: seconds between two of them, on average; 0 never */
    f32 wait;       /* 0x5C: seconds before it can come again */
    s32 wait_timer; /* 0x60: the same, counted down in frames */
    u8 unk64[12];
} HeroIdleFidget;

typedef struct {
    char p0[344];
    float f158;
    char p15C[4];
    float f160;
    char p164[4];
    int f168;
    char p16C[484];
    float f350[4];
} HeroPlayerCameraView;

typedef struct {
    char p0[4];
    int f4;
    char p8[4];
    int fC;
    int f10;
    int f14;
    int f18;
    int f1C;
    int f20;
    char p24[8];
} HeroAttackRecord;

typedef struct {
    char p0[24];
    int f18;
    char p1C[4];
    int f20;
    int f24;
    char p28[36];
} HeroItemDefView;

#endif /* STRUCTS_HERO_VIEWS_H */
