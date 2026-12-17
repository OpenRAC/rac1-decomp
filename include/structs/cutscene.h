#ifndef STRUCTS_CUTSCENE_H
#define STRUCTS_CUTSCENE_H

#include "common.h"

struct Moby;

/* The camera of a cutscene in one frame. */
typedef struct CutsceneCameraKey {
    f32 pos[3];
    u8 cut; /* 0x0C the next frame is another shot */
    u8 pad0D[3];
    f32 rot[3]; /* 0x10 */
    f32 tan_half_fov; /* 0x1C */
} CutsceneCameraKey;

/* The cutscene that plays (cutscene_state). */
typedef struct CutsceneState {
    u8 pad00[48];
    s32 scene; /* 0x30 number of the scene in this level */
    s32 frame; /* 0x34 frames since its start */
    s32 camera_frame; /* 0x38 index in camera_path */
    s32 chunk; /* 0x3C the next part of the scene to load */
    s16 length; /* 0x40 in frames */
    u8 pad42[2];
    s16 moby_count; /* 0x44 */
    u8 pad46[14];
    CutsceneCameraKey *camera_path; /* 0x54 */
    s32 memory; /* 0x58 */
    s32 memory2; /* 0x5C */
    u8 pad60[280];
    struct Moby *mobys[1]; /* 0x178 moby_count of them: the actors */
} CutsceneState;
typedef char cutscene_state_mobys_offset[((s32) & ((CutsceneState *)0)->mobys == 0x178) ? 1 : -1];

#endif /* STRUCTS_CUTSCENE_H */
