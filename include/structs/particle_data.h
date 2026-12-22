#ifndef STRUCTS_PARTICLE_DATA_H
#define STRUCTS_PARTICLE_DATA_H

/* PartBase.data of the types that are made in another file than the one that updates them. */

#include "structs/moby.h"
#include "structs/vector.h"

/* PART_TYPE_CONFIGURED: what many of them share */
typedef struct ParticleConfig {
    Vec4 accel; /* 0x00 */
    Vec4 min_bounds; /* 0x10 */
    Vec4 max_bounds; /* 0x20 */
    f32 size_rate; /* 0x30 */
    f32 spin_rate; /* 0x34 */
    f32 alpha_rate; /* 0x38 */
    f32 bounce_scale; /* 0x3C */
    f32 max_speed; /* 0x40 */
    f32 min_alpha; /* 0x44 */
    f32 max_alpha; /* 0x48 */
    f32 color_rate[3]; /* 0x4C: R, G, B */
    f32 min_color[3]; /* 0x58: min R, G, B */
    f32 max_color[3]; /* 0x64: max R, G, B */
    s32 flags; /* 0x70 CONF_* */
    f32 min_size; /* 0x74 */
    f32 max_size; /* 0x78 */
    Moby *moby; /* 0x7C */
} ParticleConfig;

/* PART_TYPE_CONFIGURED */
typedef struct ConfiguredData {
    Vec3f vel; /* 0x00 */
    ParticleConfig *def; /* 0x0C */
    f32 alpha; /* 0x10 */
    f32 spin; /* 0x14 */
    u8 color_frac[3]; /* 0x18 */
    u8 flags; /* 0x1B CONF_GOES_DOWN */
} ConfiguredData;

/* ParticleConfig.flags */
#define CONF_HITS 0x1 /* it bounces off what it hits */
#define CONF_COLOR 0x2 /* its colour changes */
#define CONF_ALPHA 0x4
#define CONF_ACCEL 0x8 /* its velocity changes */
#define CONF_TURNS_AT_MIN(part) (0x10 << (part)) /* this part of its colour goes back up from its minimum; 3 is alpha */
#define CONF_TURNS_AT_MAX(part) (0x100 << (part)) /* and back down from its maximum */
#define CONF_MOBY_ACCEL 0x8000 /* `accel` turns with the moby */

/* ConfiguredData.flags: this part of its colour goes down now */
#define CONF_GOES_DOWN(part) (0x10 << (part))

/* PART_TYPE_BLUE_SHIFT */
typedef struct BlueShiftData {
    Vec4 vel; /* 0x00 */
    f32 red, green; /* 0x10: only its spawn function uses them */
    f32 blue; /* 0x18: rises to 0.225, but starts there */
    f32 alpha; /* 0x1C: fades out, kills the particle at 0 */
} BlueShiftData;

/* PART_TYPE_ATTACHED */
typedef struct AttachedData {
    s8 spin_speed; /* 0x00 */
    u8 pad[3]; /* 0x01 */
    s32 state; /* 0x04: 0 on its moby; else it stays and fades out. It always starts with 1 */
    Moby *target; /* 0x08 */
} AttachedData;

/* PART_TYPE_PULLED_STREAK, as a whole: its struct is not only of the data */
typedef struct PulledStreakParticle {
    u8 type; /* 0x00 */
    u8 shape; /* 0x01 */
    u8 texture;
    u8 blend;
    s32 color; /* 0x04 */
    u8 spin;
    u8 draw_range; /* 0x09 */
    s16 timer; /* 0x0A */
    s32 end_color; /* 0x0C */
    Vec4 pos; /* 0x10 */
    Vec4 end; /* 0x20 */
    Moby *moby; /* 0x30 */
} PulledStreakParticle;

/* PART_TYPE_ANIMATED_ON_MOBY */
typedef struct AnimatedOnMobyData {
    s32 unk_00; /* 0x00 only set, to 255.0 */
    Moby *target; /* 0x04 */
    s32 frame_counter; /* 0x08: 0 to 30 */
} AnimatedOnMobyData;

/* PART_TYPE_RISING_CLOUD */
typedef struct RisingCloudData {
    Vec3f vel; /* 0x00 */
    float pad_0C; /* 0x0C */
    s32 owner; /* 0x10: nothing reads it */
    u8 red, green, blue, alpha; /* 0x14 */
    short max_timer; /* 0x18 */
} RisingCloudData;

/* PART_TYPE_FALLING, as a whole: its struct is not only of the data */
typedef struct FallingParticle {
    u8 type; /* 0x00 PART_TYPE_FALLING */
    u8 is_streak; /* 0x01: PartBase.shape, always 3: a line between two places */
    u8 texture; /* 0x02 */
    u8 blend; /* 0x03 PART_BLENDS */
    s32 color; /* 0x04 at pos */
    u8 spin; /* 0x08 */
    u8 draw_range; /* 0x09 */
    s16 timer; /* 0x0A: the kind (spawn_rain_drop); 2 does not look up the height of the ground */
    s32 tip_color; /* 0x0C */
    Vec4 pos; /* 0x10: w: the width there */
    Vec4 tip; /* 0x20: its lower end; w: always 1 */
    Vec4 vel; /* 0x30: w: the height of the ground, and a little more */
} FallingParticle;

/* PART_TYPE_POOL_BUBBLES */
typedef struct PoolBubblesData {
    f32 vel[4]; /* 0x00 */
    f32 turn; /* 0x10: the spin as a float */
    f32 turn_speed; /* 0x14 */
} PoolBubblesData;

/* PART_TYPE_TUMBLING */
typedef struct TumblingData {
    Vec4f vel; /* 0x00 */
    f32 inv_half_life; /* 0x10: 2 / its life */
    s32 color_start; /* 0x14: also at the end: without alpha */
    s32 color_middle; /* 0x18 */
    s8 spin_speed; /* 0x1C */
} TumblingData;

/* PART_TYPE_CHIP */
typedef struct ChipData {
    Vec4f vel; /* 0x00 */
    f32 floor_z; /* 0x10: it is gone below this */
    s32 spin_speed; /* 0x14 */
    f32 gravity; /* 0x18: in each frame, after its timer */
} ChipData;

/* PART_TYPE_TWEEN */
typedef struct TweenData {
    f32 size_start; /* 0x00 */
    f32 size_end; /* 0x04 */
    s32 color_start; /* 0x08 */
    s32 color_end; /* 0x0C */
    f32 inv_life; /* 0x10 */
} TweenData;

/* PART_TYPE_THREE_PHASE: it fades in, changes, and fades out */
typedef struct ThreePhaseData {
    s32 vel_start; /* 0x00: packed velocity (unpack_vector_xyz_with_shared_scale) */
    s32 vel_end; /* 0x04: packed velocity of the last phase */
    s32 color_start; /* 0x08 */
    s32 color_end; /* 0x0C */
    s16 in_ticks; /* 0x10: phase 1 length; 0 once done */
    s16 mid_ticks; /* 0x12: phase 2 length; 0 once done */
    s16 out_ticks; /* 0x14: phase 3 length */
    s16 size_start; /* 0x16: size / 1000 */
    s16 size_end; /* 0x18 */
} ThreePhaseData;

/* PART_TYPE_THREE_PHASE_PULLED: ThreePhaseData and a place that pulls */
typedef struct PulledData {
    s32 vel_start; /* 0x00: packed (unpack_vector_xyz_with_shared_scale) */
    s32 vel_end; /* 0x04 */
    s32 color_far; /* 0x08: its colour depends on how near the hero is */
    s32 color_near; /* 0x0C */
    s16 in_ticks; /* 0x10: length of the first phase; 0 when it is over */
    s16 mid_ticks; /* 0x12 */
    s16 out_ticks; /* 0x14 */
    s16 pad16;
    f32 *place; /* 0x18: pvars of its moby: a place; its z is 0 when it does not pull */
} PulledData;

/* PART_TYPE_WHITE_SPARK */
typedef struct WhiteSparkData {
    f32 vel[4]; /* 0x00; w: gravity, 0 for the normal one */
    f32 r, g, b, a; /* 0x10 */
} WhiteSparkData;

/* PART_TYPE_JOINT_RAY, as a whole: its struct is not only of the data */
typedef struct JointRayData {
    Moby *moby; /* 0x00 */
    u8 joint; /* 0x04 */
    u8 jitter; /* 0x05: percent of the length */
    s16 oclass; /* 0x06: of the moby; the ray is gone when there is another one in its place */
    f32 width; /* 0x08 */
    f32 length; /* 0x0C */
} JointRayData;

typedef struct JointRayParticle {
    u8 type; /* 0x00 */
    u8 shape; /* 0x01 */
    u8 texture;
    u8 blend;
    s32 color; /* 0x04 */
    u8 spin;
    u8 draw_range; /* 0x09 */
    s16 timer;
    s32 end_color; /* 0x0C */
    Vec4 pos; /* 0x10; w: the width there */
    Vec4 end; /* 0x20 */
    JointRayData ray; /* 0x30 */
} JointRayParticle;

/* PART_TYPE_FLICKER */
typedef struct FlickerData {
    Vec4f vel; /* 0x00 */
    f32 inv_life; /* 0x10 */
    s16 alpha; /* 0x14 */
    s16 mode; /* 0x16 FLICKER_* */
    s32 color; /* 0x18: without alpha */
    Moby *moby; /* 0x1C */
} FlickerData;

/* FlickerData.mode: 1 to 3 stay at a place in the pvars of the moby, at 0xD0, 0x1F0 and 0xE0 */
#define FLICKER_FLIES 0
#define FLICKER_AT_PVARS_D0 1
#define FLICKER_AT_PVARS_1F0 2
#define FLICKER_AT_PVARS_E0 3
#define FLICKER_AT_MOBY 4

/* PART_TYPE_SPARK_ON_MOBY: what many of them share */
typedef struct MobySparkDef {
    s32 color_start; /* 0x00 */
    s32 color_end; /* 0x04 */
    s16 size_gain; /* 0x08: in its whole life, in thousands */
    s16 size_start; /* 0x0A */
    s32 life; /* 0x0C */
} MobySparkDef;

typedef struct MobySparkData {
    f32 vel[3]; /* 0x00 */
    Moby *moby; /* 0x0C */
    f32 offset[3]; /* 0x10: from the moby, turned with it */
    MobySparkDef *def; /* 0x1C */
} MobySparkData;

/* PART_TYPE_BEAM_GLOW */
typedef struct BeamGlowData {
    f32 offset[4]; /* 0x00: from the moby */
    f32 vel[3]; /* 0x10 */
    Moby *moby; /* 0x1C: or 0 */
} BeamGlowData;

/* PART_TYPE_JET_TRAIL: PartBase.data is an s32, 1 for a light trail, 0 for a fiery one. The colours they end with. */
#define JET_LIGHT_END 0x30FFFFFF
#define JET_FIRE_END 0x603F1008

/* A glow at a joint of a moby, with 16 pictures in turn: two types share it. */
typedef struct AnimatedGlowData {
    Moby *moby; /* 0x00 */
    f32 alpha; /* 0x04 */
    f32 turn; /* 0x08: 1 is a whole turn */
    s16 picture; /* 0x0C: 0 to 15 */
    s16 joint; /* 0x0E: -1 stays where it was made */
    f32 alpha_step; /* 0x10 */
    f32 to_camera; /* 0x14: goes to 1 */
} AnimatedGlowData;

/* PART_TYPE_DRIFTING_GLOW. spawn_drifting_glow_particle sets GLOW_FADES_IN; what makes one may change that. */
typedef struct DriftingGlowData {
    s32 color; /* 0x00 */
    s32 state; /* 0x04 GLOW_* */
    s8 spin_speed; /* 0x08 */
    s8 pad_09; /* 0x09 */
    u8 max_alpha; /* 0x0A */
    u8 max_timer; /* 0x0B */
    f32 size_factor; /* 0x0C each frame */
    Vec4 vel; /* 0x10 */
} DriftingGlowData;

/* DriftingGlowData.state */
#define GLOW_FADES_IN 0 /* and then out */
#define GLOW_FADES_OUT 1
#define GLOW_FADES_OUT_FROM_MAX 2
#define GLOW_FADES_IN_TO_MAX 3 /* then 2 */

#endif /* STRUCTS_PARTICLE_DATA_H */
