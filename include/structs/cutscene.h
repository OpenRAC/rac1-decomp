#ifndef STRUCTS_CUTSCENE_H
#define STRUCTS_CUTSCENE_H

#include "common.h"

struct Moby;

/* The cutscene that plays (cutscene_state). */
typedef struct CutsceneState {
    u8 pad00[0x30];
    s32 scene; /* 0x30 number of the scene in this level */
    s32 frame; /* 0x34 frames since its start */
    u8 pad38[0xC];
    s16 moby_count; /* 0x44 */
    u8 pad46[0x132];
    struct Moby *mobys[1]; /* 0x178 moby_count of them: the actors */
} CutsceneState;
typedef char cutscene_state_mobys_offset[((s32) & ((CutsceneState *)0)->mobys == 0x178) ? 1 : -1];

#endif /* STRUCTS_CUTSCENE_H */
