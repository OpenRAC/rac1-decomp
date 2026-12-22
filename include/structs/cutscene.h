#ifndef STRUCTS_CUTSCENE_H
#define STRUCTS_CUTSCENE_H

#include "common.h"

#include "structs/vector.h"

struct Moby;

/* Frames in one part of a scene; 80 in a level at 50 Hz. */
#define SCENE_CHUNK_FRAMES 96

/* The camera of a cutscene in one frame. */
typedef struct CutsceneCameraKey {
    f32 pos[3];
    u8 cut; /* 0x0C the next frame is another shot */
    u8 pad0D[3];
    f32 rot[3]; /* 0x10 */
    f32 tan_half_fov; /* 0x1C */
} CutsceneCameraKey;

/* A text of a cutscene, in all languages. `start` is below 0 at the end of the list. */
typedef struct Subtitle {
    s16 start; /* 0x00 the first frame */
    s16 end;
    s16 text[6]; /* 0x04 for each language, how far from the start of the list */
} Subtitle;

/* The cutscene that plays (cutscene_state). In the main program it is a flight through space: the title screen or the
   way to the next planet (render_sequence). Every part has 96 frames there. */
typedef struct CutsceneState {
    u8 pad00[16];
    Vec4 hero_pos; /* 0x10 where the hero stands after the scene, with moves_hero */
    Vec4 hero_rot; /* 0x20 */
    s32 scene; /* 0x30 number of the scene in this level */
    s32 frame; /* 0x34 frames since its start */
    s32 camera_frame; /* 0x38 index in camera_path */
    s32 chunk; /* 0x3C the part of the scene that plays; the next one is read ahead */
    s16 length; /* 0x40 in frames */
    u8 pad42[2];
    s16 moby_count; /* 0x44 */
#if !defined(VERSION_PAL_V1) && !defined(VERSION_US)
    s16 sound_start; /* 0x46 the frame in which the speech starts */
    u8 pad48[2];
    u8 moves_hero; /* 0x4A */
    u8 was_underwater; /* 0x4B CameraSystem.underwater from before the scene */
#else
    s16 moves_hero; /* 0x46 */
    s16 sound_start; /* 0x48 */
    u8 pad4A[2];
#endif
    struct Subtitle *subtitles; /* 0x4C */
    u8 pad50[4];
    CutsceneCameraKey *camera_path; /* 0x54 */
    s32 memory; /* 0x58 the two buffers of the VU1 chain, each with room for a part of the scene */
    s32 memory2; /* 0x5C */
    s32 packed_chunks[70]; /* 0x60 where each part of the scene is, still packed */
    struct Moby *mobys[1]; /* 0x178 moby_count of them: the actors */
} CutsceneState;
typedef char cutscene_state_mobys_offset[((s32) & ((CutsceneState *)0)->mobys == 0x178) ? 1 : -1];

#endif /* STRUCTS_CUTSCENE_H */
