#ifndef PVARS_NOVALIS_H
#define PVARS_NOVALIS_H

/* Types that both files of Novalis (level 1) use. */

#include "common.h"
#include "structs/vector.h"

/* One corner of a layer. */
typedef struct ScrollLayerVertex {
    f32 x, y;
    f32 z[2]; /* 0x08 two heights; ScrollLayer.height_mix tells how much of each */
} ScrollLayerVertex;

/* One layer of water: a mesh that stays in its place, with two textures that slide over each other. */
typedef struct ScrollLayer {
    ScrollLayerVertex *verts; /* 0x00 */
    f32 (*uvs)[2]; /* 0x04 the place of each corner in the textures */
    void *bounds; /* 0x08 the ball around it, to see if it is in view */
    s32 count; /* 0x0C of vertices */
    f32 rate0; /* 0x10 how much of its speed the first texture moves each frame */
    f32 rate1; /* 0x14 */
    f32 wave; /* 0x18 how far the waves move the textures */
    s32 frame_step; /* 0x1C how fast the waves go */
    f32 du0; /* 0x20 the way the first texture moves */
    f32 dv0; /* 0x24 */
    f32 du1; /* 0x28 */
    f32 dv1; /* 0x2C */
    s32 color; /* 0x30 of all corners */
    s32 tex0; /* 0x34 numbers for GetEffectTex */
    s32 tex1; /* 0x38 */
    u8 alpha0; /* 0x3C 128 is all of it */
    u8 alpha1; /* 0x3D */
    u8 pad_3E[2];
    f32 u0; /* 0x40 how far it has moved, -1 to 1 */
    f32 v0; /* 0x44 */
    f32 u1; /* 0x48 */
    f32 v1; /* 0x4C */
    s32 frame; /* 0x50 the time of the waves */
    u8 pad_54[8];
    f32 height_mix; /* 0x5C 0 to 1: how much of the first height of each corner; the rest is the second */
} ScrollLayer;

/* Variables of a camera trigger (737), as camera_scene_trigger_update in shared/gold_bolts_and_teleporters.c has them.
   The ships set `duration`, also to show the bridge, and start it with CAMERA_TRIGGER_STARTS (pvars/camera_trigger.h);
   it then holds the camera at camera_pos. */
typedef struct CameraTriggerVars {
    Vec4 camera_pos; /* 0x00 */
    Vec4 camera_rot; /* 0x10 */
    s32 cuboid; /* 0x20 */
    s32 camera_cuboid; /* 0x24 where the camera stands */
    s32 hero_cuboid; /* 0x28 where the hero is put, -1 stays */
    s32 duration; /* 0x2C frames; in the level data ticks */
} CameraTriggerVars;


/* Variables of a shot of the jet or of the ships in the scenes (686). spawn_explosive_shot makes it, and
   explosive_projectile_update in shared/gold_bolts_and_teleporters.c moves it. */
typedef struct ExplosiveShotVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 target; /* 0x10 it explodes there */
    s32 emitters[4]; /* 0x20 numbers of debris emitters that the explosion starts */
    struct Moby *owner; /* 0x30 */
    s32 near_hero; /* 0x34 1: the hero is in near_cuboid of the jet; only a size that nothing uses needs it */
    f32 speed; /* 0x38 */
} ExplosiveShotVars;

#endif /* PVARS_NOVALIS_H */
