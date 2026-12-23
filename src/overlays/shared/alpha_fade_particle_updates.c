/* More particles, types 44 to 80: as effect_particle_updates.c. At the end, the loading of the miscellaneous
   animations. Starts at 0x00272158.

   In this file, in order:
     Types 44 to 52: clouds, smoke and rings on water: spawn_cloud_particle
     Types 53 to 62: flares, burning ground and glows: spawn_flare_particle
     Types 64 to 72: embers, splats and footprints: spawn_ember_particle
     Types 73 to 80: rain, snow, dust and trails of ships: update_weather_particle
     Miscellaneous animations: load_misc_animations_into_stash */
#include "common.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/system/stash.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "enums/level.h"
#include "enums/part_type.h"
#include "structs/collision.h"
#include "structs/hit_message.h"
#include "structs/target_info.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "core/libc/printf_rand.h"
#include "enums/ground_type.h"
#define PART_ALPHA 0xFF000000
/* A map goes from 0 to 1024; what comes this near to its border is taken away. */
#define MAP_MIN 2.0f
#define MAP_MAX 1021.0f

extern unsigned char *part_type_textures[]; /* for each PartType the ids of its textures */
extern char hero_pos[];
extern Hero g_hero;
extern char g_hero_body_center[];
extern char g_hero_platform_carry[];
extern char hero_gravity_dir[];

extern int truncate_float_to_s32(float);

extern float frame_scale MACRO_ADDR;

typedef struct CloudData {
    Vec3f vel; /* 0x00 */
    f32 carry_vel; /* 0x0C */
    u8 spin_speed; /* 0x10 */
    u8 red; /* 0x11 */
    u8 green; /* 0x12 */
    u8 blue; /* 0x13 */
    f32 size_rate; /* 0x14 */
    f32 vel_scale; /* 0x18 */
    s16 max_timer; /* 0x1C */
    s16 max_alpha; /* 0x1E */
} CloudData;

/* ---- Types 44 to 52: clouds, smoke and rings on water ---- */

/* Type 44: a piece of smoke or fire that flies at vel, changes its size, slows down and fades out. `carry`: how much
   of the speed of the platform the hero is on it takes along in its place. `carry_vel` pulls it along the gravity of
   the hero, more in each frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/rendering_002712b8.c, FUN_L00_002712b8. */
unsigned char *spawn_cloud_particle(void *pos, float *vec, int life, int alpha, int color, int spin, float size,
                                    float size_rate, float vel_factor, float carry_vel, float carry) {
    Particle *part = (Particle *)create_part(PART_TYPE_CLOUD);
    if (part) {
        CloudData *data;
        float time;
        float turn;
        qcopy(&part->pos, pos);
        part->color = (alpha << 24) | color;
        part->pos.f[3] = carry;
        data = (CloudData *)part->data;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->size = size;
        part->shape = 0;
        part->blend = PART_ADDS;
        part->spin = random_integer_below(255);
        part->texture = *part_type_textures[PART_TYPE_CLOUD];
        part->timer = life;
        turn = (float)spin * frame_scale;
        data->vel.x = vec[0];
        data->vel.y = vec[1];
        data->vel.z = vec[2];
        data->spin_speed = truncate_float_to_s32(turn);
        time = frame_scale;
        data->carry_vel = carry_vel;
        data->green = color >> 8;
        data->size_rate = size_rate * time;
        data->red = color;
        data->blue = color >> 16;
        data->max_timer = life;
        data->max_alpha = alpha;
        data->vel_scale = (vel_factor - 1.0f) * time + 1.0f;
    }
    return (unsigned char *)part;
}

/* Type 44, a cloud: it drifts and slows down, goes along with the platform of the hero, and gets clearer until its
   time is over.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/rendering_002712b8.c, FUN_L00_00271450. */
void update_cloud_particle(Particle *part) {
    float vel[4];
    Vec4A platform[1];
    Vec4A carried[1];
    CloudData *data;
    unsigned char *pos;
    float max_alpha;
    int color;

    if (FastDecTimer(&part->timer)) {
        KillPart(part);
    } else {
        data = (CloudData *)part->data;
        pos = (unsigned char *)&part->pos;
        max_alpha = IntToFloat(data->max_alpha);
        color = truncate_float_to_s32(max_alpha * ((float)part->timer / IntToFloat(data->max_timer)));
        color = (color << 24) | (data->blue << 16);
        color |= data->green << 8;
        color |= data->red;
        part->color = color;
        vel[0] = data->vel.x;
        vel[1] = data->vel.y;
        vel[2] = data->vel.z;
        *(int *)&vel[3] = 0;
        FastVecAdd(pos, pos, vel);
        platform[0] = *(Vec4A *)g_hero_platform_carry;
        scale_vector_xyz_in_place(carried, platform, part->pos.f[3]);
        add_vectors(carried, pos, platform);
        FastVecScale(carried, g_hero_platform_carry + 336 /* KEPT: Hero.gravity_dir */, data->carry_vel);
        FastVecAdd(vel, vel, carried);
        FastVecScale(vel, vel, data->vel_scale);
        data->vel.x = vel[0];
        data->vel.y = vel[1];
        data->vel.z = vel[2];
        part->spin += data->spin_speed;
        part->size += data->size_rate;
    }
}

extern int truncate_float_to_s32(float);

typedef struct RippleData {
    f32 vel[3]; /* 0x00 */
    f32 pad0C;
    f32 size_rate; /* 0x10 */
    f32 *surface_z; /* 0x14: it goes to this height when it is near; or 0 */
} RippleData;

/* Type 45: a ring on water that grows by size_rate and drifts slowly. Color -1: a faint gray. */
unsigned char *spawn_ripple_particle(void *pos, int surface_z, int color, float size, float size_rate) {
    Particle *part = (Particle *)create_part(PART_TYPE_RIPPLE);
    if (part != 0) {
        RippleData *data;
        float angle, speed, vel_y;
        int value;
        qcopy(&part->pos, pos);
        if (color == -1) {
            value = ((random_integer_below(6) + 20) << 24) | 0x808080;
        } else {
            value = color;
        }
        data = (RippleData *)part->data;
        part->color = value;
        part->draw_range = truncate_float_to_s32(2.0f) + 32;
        part->blend = PART_ADDS;
        part->shape = 1;
        part->texture = *part_type_textures[PART_TYPE_RIPPLE];
        part->spin = rand();
        part->timer = 4;
        part->size = size * PART_SIZE_ONE;
        angle = random_angle_radians();
        speed = random_float_between(0.0015f, 0.0025f);
        data->vel[0] = FastCos(angle) * speed;
        vel_y = FastSin(angle) * speed;
        data->surface_z = (f32 *)surface_z;
        data->size_rate = size_rate;
        *(int *)&data->vel[2] = 0;
        data->vel[1] = vel_y;
    }
    return (unsigned char *)part;
}

/* Type 45: loses 1 of 255 alpha every 4 frames. */
void update_ripple_particle(Particle *part) {
    RippleData *data = (RippleData *)part->data;
    int timer;
    FastVecAdd(&part->pos, &part->pos, data);
    if (part->pos.f[0] < MAP_MIN || part->pos.f[0] > MAP_MAX || part->pos.f[1] < MAP_MIN || part->pos.f[1] > MAP_MAX ||
        part->pos.f[2] < MAP_MIN || part->pos.f[2] > MAP_MAX) {
        KillPart(part);
        return;
    }
    part->size += data->size_rate;
    (*(char *)&part->spin)++;
    if (data->surface_z != 0) {
        if (absolute_float(part->pos.f[2] - *data->surface_z) < 0.2f) {
            part->pos.f[2] = *data->surface_z + 0.02f;
        }
    }
    timer = *(unsigned short *)&part->timer - 1;
    part->timer = timer;
    if ((timer << 16) == 0) {
        part->timer = 4;
        part->color += 0xFF000000; /* 1 less alpha */
    }
    if ((part->color & PART_ALPHA) == 0) {
        KillPart(part);
    }
}

extern int truncate_float_to_s32(float);

typedef struct SplashData {
    Vec4f vel; /* 0x00 */
    f32 turn; /* 0x10: the spin as a float */
    f32 turn_speed; /* 0x14: 2% less each frame */
    f32 *surface_z; /* 0x18: it goes to this height when it is near; or 0 */
} SplashData;

/* Type 46: a bigger ring on water, which turns and moves at `vel`. */
unsigned char *spawn_splash_particle(void *pos, void *vel, int surface_z, float size, float turn_speed) {
    Particle *part = (Particle *)create_part(PART_TYPE_SPLASH);
    if (part != 0) {
        SplashData *data;
        qcopy(&part->pos, pos);
        data = (SplashData *)part->data;
        part->color = ((random_integer_below(10) + 38) << 24) | 0x808080;
        part->draw_range = truncate_float_to_s32(2.0f) + 32;
        part->blend = PART_ADDS;
        part->shape = 1;
        part->texture = *part_type_textures[PART_TYPE_SPLASH];
        part->timer = 5;
        part->size = size * PART_SIZE_ONE;
        qcopy(data, vel);
        data->turn = random_float_between(0.0f, 256.0f);
        part->spin = truncate_float_to_s32(data->turn);
        data->turn_speed = turn_speed;
        data->surface_z = (f32 *)surface_z;
    }
    return (unsigned char *)part;
}

/* Type 46: loses 1 of 255 alpha each frame. */
void update_splash_particle(Particle *part) {
    SplashData *data = (SplashData *)part->data;
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    part->size += 5880.0f;
    data->turn_speed *= 0.98f;
    data->turn += data->turn_speed;
    part->spin = truncate_float_to_s32(data->turn);
    if (data->surface_z != 0) {
        if (absolute_float(part->pos.f[2] - *data->surface_z) < 0.2f) {
            part->pos.f[2] = *data->surface_z + 0.02f;
        }
    }
    part->timer -= 1;
    if (part->timer == 0) {
        part->color += 0xFF000000; /* 1 less alpha */
        part->timer = 1;
    }
    if ((part->color & PART_ALPHA) == 0)
        KillPart(part);
}

typedef struct GraySmokeData {
    Vec4f vel; /* 0x00 */
    s8 spin_speed; /* 0x10 */
} GraySmokeData;

extern int truncate_float_to_s32(float);

/* Type 47: gray smoke that flies and grows. */
unsigned char *spawn_gray_smoke_particle(void *pos, void *vel, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_GRAY_SMOKE);
    if (part != 0) {
        qcopy(&part->pos, pos);
        part->color = ((random_integer_below(8) + 40) << 24) | 0x808080;
        part->draw_range = truncate_float_to_s32(2.0f) + 32;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->texture = *part_type_textures[PART_TYPE_GRAY_SMOKE];
        part->size = size;
        qcopy(part->data, vel);
        part->spin = random_integer_below(256);
    }
    return (unsigned char *)part;
}

/* Type 47: slows down and loses 2 of 255 alpha each frame, until that goes below 0. */
void update_gray_smoke_particle(Particle *part) {
    GraySmokeData *data = (GraySmokeData *)part->data;
    int color;
    FastVecScale(&data->vel, &data->vel, 0.975f);
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    part->size += 14700.0f;
    *(char *)&part->spin += data->spin_speed;
    color = part->color + 0xFE000000;
    part->color = color;
    if (color < 0) {
        KillPart(part);
    }
}

/* Type 48: turns, fades in until the half of its life and out again. */
void update_tumbling_particle(Particle *part) {
    TumblingData *data = (TumblingData *)part->data;
    *(char *)&part->spin += data->spin_speed;
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    part->color = FastTweenColor(data->color_middle, data->color_start,
                                 absolute_float(IntToFloat(part->timer) * data->inv_half_life - 1.0f));
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
    }
}

/* Type 49 as a whole: its struct is not only of the data. */
typedef struct BeamShotParticle {
    u8 pad[10];
    s16 timer; /* 0x0A */
    u8 pad_0C[4];
    Vec4 front; /* 0x10 */
    Vec4 back; /* 0x20 */
    Vec4 vel; /* 0x30; w: the moby it does not hit */
} BeamShotParticle;

extern Vec4 level_coll_hit_point;

/* Type 49: a line that flies; in the frame where it hits something it ends there, and it is gone in the next.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_002712b8.c, FUN_L00_00271d20. */
void update_beam_shot_particle(BeamShotParticle *part) {
    Vec4 step;
    Vec4 *vel = &part->vel;
    Vec4 *front = &part->front;
    Vec4 *back = &part->back;
    step.f[0] = vel->f[0];
    step.f[1] = vel->f[1];
    step.f[2] = vel->f[2];
    step.f[3] = 0.0f;
    FastVecAdd(front, front, &step);
    FastVecAdd(back, back, &step);
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
    } else if (coll_line(back, front, COLL_BOTH_SIDES, vel->i[3], 0)) {
        part->front.q = level_coll_hit_point.q;
        part->timer = 0;
    }
}

extern float chip_particle_growth SDATA(chip_particle_growth);
extern float g_frame_time MACRO_ADDR;

/* Type 50: a piece that flies and turns, and falls when its timer is over, until it is below its floor. The first of
   its pictures grows. */
void update_chip_particle(Particle *part) {
    ChipData *data = (ChipData *)part->data;
    if (FastDecTimer(&part->timer)) {
        data->vel.z -= data->gravity;
    }
    FastVecAdd(&part->pos, &part->pos, data);
    part->spin += *(u8 *)&data->spin_speed;
    if (part->texture == *part_type_textures[PART_TYPE_CHIP]) {
        part->size += chip_particle_growth * g_frame_time * PART_SIZE_ONE;
    }
    if (part->pos.f[2] < data->floor_z) {
        KillPart(part);
    }
}

extern float g_frame_time_sq MACRO_ADDR;

/* Type 51: its speed to the sides runs out and it comes to rise at 1.7 a second (at 60 Hz); it grows to 1 and loses 2
   of 255 alpha each frame. */
void update_puff_particle(char *m) {
    Particle *part = (Particle *)m;
    Vec4 unused;
    Vec4 *vel = (Vec4 *)part->data;
    u32 color;
    f32 size;
    scale_vector_xyz_in_place(&unused, vel, 0.95f);
    vel->f[2] += g_frame_time_sq * 5.0f;
    add_vectors(&unused, &part->pos, vel);
    color = part->color + 0xFE000000;
    part->color = color;
    /* gone at 0, or above the 0x5E (94) it starts with: it went below 0 */
    if ((color & PART_ALPHA) - 1 > 0x5EFFFFFF || FastDecTimer(&part->timer)) {
        KillPart(m);
    } else {
        size = part->size;
        part->size = size + (PART_SIZE_ONE - size) * 0.07f;
        part->spin += 1;
    }
}

/* Type 52: goes from a colour and size to another. */
void update_tween_particle(Particle *part) {
    TweenData *data;
    float left;
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
    } else {
        data = (TweenData *)part->data;
        left = IntToFloat(part->timer) * data->inv_life;
        part->color = FastTweenColor(data->color_end, data->color_start, left);
        part->size = ((data->size_start - data->size_end) * left + data->size_end) * PART_SIZE_ONE;
    }
}

/* ---- Types 53 to 62: flares, burning ground and glows ---- */

/* Type 53. MobyGlowData of type 78 begins in the same way. */
typedef struct FlareData {
    f32 end_size; /* 0x00 */
    f32 start_size; /* 0x04 */
    s16 max_timer; /* 0x08 */
    s8 spin_speed; /* 0x0A */
    u8 max_alpha; /* 0x0B */
    f32 vel[3]; /* 0x0C */
    f32 gravity; /* 0x18: of type 53 */
} FlareData;

/* `mode` of the spawn functions of types 53 and 78: how it is turned */
#define FLARE_UPRIGHT 0
#define FLARE_TURNED_45 1 /* else in a random way */

#define FLARE_START 6 /* frames of its first part: the first one and 5 steps */

/* Type 53: a light that flies at vel with a gravity, and goes from start_size to end_size. */
unsigned char *spawn_flare_particle(float *pos, int life, int color, int mode, int spin_speed, float *vel,
                                    float end_size, float start_size, float gravity) {
    Particle *part = (Particle *)create_part(PART_TYPE_FLARE);
    FlareData *data;
    float *to;
    if (part != 0) {
        data = (FlareData *)part->data;
        qcopy(&part->pos, pos);
        part->pos.f[2] += 0.05f;
        part->color = color;
        part->blend = PART_ADDS;
        part->draw_range = truncate_float_to_s32(0.4f) + 32;
        part->shape = 0;
        part->texture = *part_type_textures[PART_TYPE_FLARE];
        part->timer = life;
        part->size = end_size * PART_SIZE_ONE;
        if (mode == FLARE_UPRIGHT) {
            part->spin = 0;
        } else if (mode == FLARE_TURNED_45) {
            part->spin = 32;
        } else {
            part->spin = random_integer_below(255);
        }
        data->end_size = part->size;
        data->max_timer = life;
        data->spin_speed = spin_speed;
        data->start_size = start_size * PART_SIZE_ONE;
        data->max_alpha = color >> 24;
        data->gravity = gravity;
        to = data->vel;
        to[0] = vel[0];
        to[1] = vel[1];
        to[2] = vel[2];
    }
    return (unsigned char *)part;
}

/* Copies x, y and z, and sets w to 0. */
static __inline__ void copy_xyz(float *to, float *from) {
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    *(int *)&to[3] = 0;
}

/* Type 53. In its first 5 frames it goes from start_size to the middle of both sizes and loses half of its alpha;
   then to end_size and clear. */
void update_flare_particle(Particle *part) {
    FlareData *data = (FlareData *)part->data;
    float progress;
    float vel[4] __attribute__((aligned(16)));
    int alpha;
    *(char *)&part->spin += data->spin_speed;
    if (data->max_timer - part->timer < FLARE_START) {
        int max_alpha;
        int half_alpha;
        progress = (float)(data->max_timer - part->timer) / 5.0f;
        part->size = data->start_size + ((data->end_size + data->start_size) * 0.5f - data->start_size) * progress;
        half_alpha = (unsigned char)data->max_alpha >> 1;
        max_alpha = (unsigned char)data->max_alpha;
        alpha = truncate_float_to_s32((float)max_alpha + (float)(half_alpha - max_alpha) * progress);
    } else {
        progress = (float)part->timer / IntToFloat(data->max_timer - FLARE_START);
        part->size = data->end_size + ((data->end_size + data->start_size) * 0.5f - data->end_size) * progress;
        alpha = truncate_float_to_s32((float)((unsigned char)data->max_alpha >> 1) * progress + 0.0f);
    }
    part->color = (alpha << 24) | (part->color & PART_RGB);
    copy_xyz(vel, data->vel);
    FastVecAdd(&part->pos, &part->pos, vel);
    data->vel[2] -= data->gravity;
    if (part->pos.f[0] < MAP_MIN || part->pos.f[0] > MAP_MAX || part->pos.f[1] < MAP_MIN || part->pos.f[1] > MAP_MAX ||
        part->pos.f[2] < MAP_MIN || part->pos.f[2] > MAP_MAX) {
        KillPart(part);
    } else if (FastDecTimer(&part->timer)) {
        KillPart(part);
    }
}

typedef struct PathFireData {
    int path; /* 0x00 */
    float distance; /* 0x04: along the path */
    float speed; /* 0x08 */
    float spacing; /* 0x0C: of the points of the path */
    u8 pad_10[4];
    void *owner; /* 0x14: the moby that breathes it */
} PathFireData;

extern int *coll_sphere_moby_hits[];

/* Type 54: fire that goes along a path, fades out in the last 7 ticks and hits what is near.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_002712b8.c, FUN_L00_00272438. */
void update_path_fire_particle(Particle *part) {
    Vec4 *pos = (Vec4 *)&part->pos;
    PathFireData *data = (PathFireData *)part->data;
    Vec4 unused;
    Vec4 place;
    int point;
    float along;
    int count;
    unused = *pos;
    data->distance += data->speed;
    path_sample_at_distance(data->distance, data->spacing, (void *)data->path, &point, &along, pos);
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    if ((float)part->timer < (float)scale_ticks(30) * 0.25f) {
        float timer = IntToFloat(part->timer);
        part->color = PackColorRGBA(0.7f, 0.7f, 0.7f, timer * 0.08f / ((float)scale_ticks(30) * 0.25f));
    }
    count = coll_sphere_mobys(pos, 0.15f, COLL_BOTH_SIDES, data->owner, 0);
    place = *pos;
    SendRadialMessageToMobys(data->owner, (void *)&place, coll_sphere_moby_hits, count, 0,
                             HIT_FROM_BLAST | HIT_HURTS_HERO, 2, 1, 2.0f, 1.0f, 1.0f);
}

typedef struct JointTailData {
    Moby *moby; /* 0x00 */
    s32 joint; /* 0x04 */
    s32 oclass; /* 0x08: of the moby; the tail is gone when there is another one in its place */
    f32 width; /* 0x0C */
} JointTailData;

/* Type 55 as a whole: its struct is not only of the data. */
typedef struct JointTailParticle {
    u8 type; /* 0x00 PART_TYPE_... */
    u8 shape; /* 0x01 as in PartBase; 3: a line between two places */
    u8 texture; /* 0x02 */
    u8 blend;
    s32 color; /* 0x04 */
    u8 spin;
    u8 draw_range; /* 0x09 as in PartBase */
    s16 timer;
    s32 end_color; /* 0x0C */
    Vec4 pos; /* 0x10; w: the width of the line */
    Vec4 end; /* 0x20 */
    JointTailData data; /* 0x30 */
} JointTailParticle;

#define TAIL_LENGTH 0.0625f

/* Type 55: a short line that a joint of a moby drags behind it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_002712b8.c, FUN_L00_002725d8. */
JointTailParticle *spawn_joint_tail_particle(Moby *moby, u8 *joint, s32 color, s32 end_color, f32 width,
                                             f32 end_width) {
    JointTailParticle *part = create_part(PART_TYPE_JOINT_TAIL);
    end_color++;
    end_color--;
    if (part) {
        JointTailData *data;
        part->color = color;
        part->end_color = end_color;
        part->draw_range = truncate_float_to_s32(0.4f) + 32;
        part->blend = PART_ADDS;
        part->shape = 3;
        part->texture = *part_type_textures[PART_TYPE_JOINT_TAIL];
        moby_point_position(moby, joint, &part->pos);
        qcopy(&part->end, &part->pos);
        part->end.f[3] = end_width;
        part->pos.f[3] = width;
        data = &part->data;
        part->data.moby = moby;
        data->oclass = moby->oclass;
        data->joint = (s32)joint;
        data->width = width;
    }
    return part;
}

/* Type 55, a tail at a joint of a moby: it points to where the joint was a frame ago, is at least about TAIL_LENGTH
   long and longer when the joint is faster, and its width flickers. It goes when the moby is gone.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_002712b8.c, FUN_L00_002726d8. */
void update_joint_tail_particle(JointTailParticle *part) {
    JointTailData *data = &part->data;
    VecQuad way;
    f32 end_width, width, random, length;
    if (part->data.moby == 0 || part->data.moby->oclass != data->oclass || part->data.moby->state == MOBY_FREE ||
        part->data.moby->state == MOBY_DELETED) {
        KillPart(part);
        return;
    }
    width = data->width * random_float_between(0.5f, 1.0f);
    end_width = part->end.f[3];
    qcopy(&way, &part->pos);
    moby_point_position(part->data.moby, data->joint, &part->pos);
    FastVecSub(&way, &way, &part->pos);
    random = random_float_between(-0.021f, 0.021f);
    if (FastVecLength(&way) < TAIL_LENGTH) {
        length = random + TAIL_LENGTH;
    } else {
        length = FastVecLength(&way) + random;
    }
    vec_scale_to_length(&way, &way, length);
    FastVecAdd(&part->end, &part->pos, &way);
    part->pos.f[3] = width;
    part->end.f[3] = end_width;
}

/* Type 56: flies, slows down, grows, and gets darker by 4 of 255 until it is black. */
void update_pool_bubble_particle(Particle *part) {
    char *vel = (char *)part->data;
    int gray;
    FastVecScale(vel, vel, 0.975f);
    FastVecAdd(&part->pos, &part->pos, vel);
    part->size += 6300.0f;
    gray = *(unsigned char *)&part->color - 4;
    if (gray <= 0) {
        KillPart(part);
    } else {
        {
            int green_alpha = (gray << 8) | 0x60000000;
            int blue = gray << 16;
            part->color = (blue | green_alpha) | gray;
        }
    }
}

/* Type 57: a ring that grows, turns and fades in and out in 128 frames. */
void update_pool_bubbles_particle(char *m) {
    Particle *part = (Particle *)m;
    PoolBubblesData *data = (PoolBubblesData *)part->data;
    int timer;
    FastVecAdd(&part->pos, &part->pos, data);
    part->size += 5880.0f;
    data->turn_speed *= 0.98f;
    data->turn += data->turn_speed;
    part->spin = truncate_float_to_s32(data->turn);
    if (--part->timer <= 0) {
        KillPart(m);
    }
    timer = part->timer;
    if (timer > 64) {
        part->color = ((128 - timer) << 24) | 0x808080;
    } else {
        part->color = (timer << 24) | 0x808080;
    }
}

typedef struct GroundFireData {
    Vec4 vel; /* 0x00: of a flame */
    u8 kind; /* 0x10 FIRE_* */
    u8 warn_life; /* 0x11: how long it glows before it burns */
    u8 burn_life; /* 0x12 */
    u8 flames; /* 0x13: how many it makes in a frame */
    u8 state; /* 0x14 GROUND_FIRE_* */
    u8 flame_life; /* 0x15 */
    u8 alpha; /* 0x16: of a flame at its start */
    u8 pad17;
    s32 owner; /* 0x18: the moby that hits the hero with it */
    f32 damage; /* 0x1C */
} GroundFireData;

/* GroundFireData.kind */
#define FIRE_BURNS 0
#define FIRE_ONLY_GLOWS 1
#define FIRE_FLAME 2

/* GroundFireData.state */
#define GROUND_FIRE_GLOWS 0
#define GROUND_FIRE_BURNS 1
#define GROUND_FIRE_FLAME 2

#define FIRE_PICTURES 8

/* Type 58: a place on the ground that glows and then burns: it makes flames, which are of the same type. `speed` is of
   a flame, as a part of the normal one. */
unsigned char *spawn_ground_fire_particle(float *pos, unsigned char kind, unsigned char warn_life,
                                          unsigned char burn_life, unsigned char flames, unsigned char flame_life,
                                          int owner, float damage, float speed) {
    Particle *part = (Particle *)create_part(PART_TYPE_GROUND_FIRE);
    GroundFireData *data;
    int value;
    if (part != 0) {
        qcopy(&part->pos, pos);
        data = (GroundFireData *)part->data;
        part->draw_range = truncate_float_to_s32(0.0f) + 112;
        part->shape = 0;
        part->blend = PART_BLENDS;
        part->texture = part_type_textures[PART_TYPE_GROUND_FIRE][rand() & (FIRE_PICTURES - 1)];
        part->size = 21000.0f;
        part->spin = rand();
        data->kind = kind;
        data->burn_life = burn_life;
        data->flames = flames;
        data->owner = owner;
        data->damage = damage;
        data->warn_life = warn_life;
        value = data->kind;
        data->flame_life = flame_life;
        switch (value) {
            case FIRE_BURNS:
            case FIRE_ONLY_GLOWS:
                part->timer = warn_life;
                part->color = 0xFF808080;
                data->state = GROUND_FIRE_GLOWS;
                break;
            case FIRE_FLAME: {
                float way = random_float_between(3.0f, 9.0f) * speed;
                float yaw, pitch;
                way = way * g_frame_time;
                yaw = random_angle_radians();
                pitch = random_float_between(DEG(77), DEG(103));
                BuildSphericalOffset(data, way, yaw, pitch);
                part->size = 42000.0f;
                data->alpha = (rand() & 31) + 16;
                part->color = (data->alpha << 24) | 0x808080;
                part->timer = flame_life;
                data->state = value;
                break;
            }
        }
    }
    return (unsigned char *)part;
}

extern unsigned char *particle_pool MACRO_ADDR;

/* Type 58. While it burns it hits a hero who is nearer than 0.3 in x and y and less than 1.2 above it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_002712b8.c, FUN_L00_00272bc0. */
void update_ground_fire_particle(Particle *part) {
    float place[4] __attribute__((aligned(16)));
    GroundFireData *data;
    unsigned char *hero;
    struct Hero *hero_struct;
    int i;
    float life;
    float done;

    data = (GroundFireData *)part->data;
    switch (data->state) {
        case GROUND_FIRE_GLOWS: {
            float life = IntToFloat(data->warn_life);
            part->color = FastTweenColor(0xFF4080FF, 0, (life - IntToFloat(part->timer)) / life);
        }
            if (FastDecTimer(&part->timer)) {
                if (data->kind == FIRE_ONLY_GLOWS) {
                    KillPart(part);
                } else {
                    data->state = GROUND_FIRE_BURNS;
                    part->timer = data->burn_life;
                }
            }
            break;
        case GROUND_FIRE_BURNS: {
            float speed;
            for (i = 0; i < data->flames; i++) {
                qcopy(place, &part->pos);
                speed = 1.0f;
                add_random_offset_to_vector_xyz(place, 0.05f);
                if (part->timer < scale_ticks(10)) {
                    speed = IntToFloat(part->timer) / (float)scale_ticks(10);
                }
                spawn_ground_fire_particle(place, FIRE_FLAME, data->warn_life, data->burn_life, data->flames,
                                           data->flame_life, data->owner, data->damage, speed);
            }
        }
            if (FastDecTimer(&part->timer)) {
                KillPart(part);
            }
            hero = hero_pos;
            if (vec_distance_xy(&part->pos, hero) < 0.3f) {
                hero_struct = (struct Hero *)(hero - 128);
                if (hero_struct->motion.pos.f[2] < part->pos.f[2] + 1.2f) {
                    FastVecSub(place, hero, &part->pos);
                    vec_scale_to_length(place, place, 1.0f);
                    place[2] = 1.0f;
                    PostHitMessage((int)hero_struct->moby, data->owner, HIT_HURTS_HERO, &part->pos, place,
                                   data->damage);
                }
            }
            break;
        case GROUND_FIRE_FLAME:
            FastVecAdd(&part->pos, &part->pos, data);
            life = IntToFloat(data->flame_life);
            done = life - IntToFloat(part->timer);
            done = done / life;
            part->color = FastTweenColor((data->alpha << 24) | 0x4060, 0x8FAFFF, done);
            if (done < 0.6f) {
                part->size += frame_scale * 0.043f * PART_SIZE_ONE;
            } else {
                part->size -= frame_scale * 0.08f * PART_SIZE_ONE;
            }
            part->texture = part_type_textures[PART_TYPE_GROUND_FIRE][rand() & (FIRE_PICTURES - 1)];
            if ((((unsigned char *)part - particle_pool) >> 6) & 1) {
                part->spin++;
            } else {
                part->spin--;
            }
            if (FastDecTimer(&part->timer)) {
                KillPart(part);
            }
            break;
    }
}

typedef struct TimedSpriteData {
    f32 offset[4]; /* 0x00: from the hero */
    s32 follows_hero; /* 0x10 */
} TimedSpriteData;

/* Type 59: a picture (the first one of another type) that stays for a time, and goes with the hero if it has to. */
unsigned char *spawn_timed_sprite_particle(float size, void *pos, int color, unsigned char spin, int type, int blends,
                                           int life, int follows_hero) {
    Particle *part = (Particle *)create_part(PART_TYPE_TIMED_SPRITE);
    if (part != 0) {
        TimedSpriteData *data = (TimedSpriteData *)part->data;
        data->follows_hero = follows_hero;
        if (follows_hero == 1) {
            FastVecSub(data, pos, hero_pos);
        }
        qcopy(&part->pos, pos);
        part->color = color;
        part->draw_range = truncate_float_to_s32(1.0f) + 32;
        if (blends != 0) {
            part->blend = PART_BLENDS;
        } else {
            part->blend = PART_ADDS;
        }
        part->spin = spin;
        part->shape = 0;
        part->size = size * PART_SIZE_ONE;
        part->texture = *part_type_textures[type];
        part->timer = life;
    }
    return (unsigned char *)part;
}

/* Type 59, a picture that stays for a while, at the hero if `follows_hero` is set. */
void update_timed_sprite_particle(Particle *part) {
    TimedSpriteData *data = (TimedSpriteData *)part->data;
    if (data->follows_hero == 1) {
        FastVecAdd(&part->pos, hero_pos, data);
    }
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
    }
}

typedef struct FadingGlowData {
    Vec4f vel; /* 0x00 */
    Vec3f hero_offset; /* 0x10 */
    s32 follows_hero; /* 0x1C */
} FadingGlowData;

/* Type 60: a light that flies, with the hero if it has to, and fades out.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_002712b8.c, FUN_L00_002730e0. */
unsigned char *spawn_fading_glow_particle(float *pos, char *vel, int color, unsigned char life, unsigned char spin,
                                          int follows_hero, float size) {
    Particle *part;
    FadingGlowData *data;
    if (pos[0] < MAP_MIN || MAP_MAX < pos[0] || pos[1] < MAP_MIN || MAP_MAX < pos[1] || pos[2] < MAP_MIN ||
        MAP_MAX < pos[2])
        return 0;
    part = (Particle *)create_part(PART_TYPE_FADING_GLOW);
    if (part) {
        data = (FadingGlowData *)part->data;
        qcopy(&part->pos, pos);
        qcopy(data, vel);
        data->follows_hero = follows_hero;
        if (follows_hero == 1) {
            struct Hero *hero = &g_hero;
            data->hero_offset.x = part->pos.f[0] - hero->motion.pos.f[0];
            data->hero_offset.y = part->pos.f[1] - hero->motion.pos.f[1];
            data->hero_offset.z = part->pos.f[2] - hero->motion.pos.f[2];
        }
        part->color = color;
        part->draw_range = truncate_float_to_s32(1.0f) + 32;
        part->blend = PART_ADDS;
        part->spin = spin;
        part->shape = 0;
        part->size = size * PART_SIZE_ONE;
        part->texture = *part_type_textures[PART_TYPE_FLARE];
        part->timer = life;
    }
    return (unsigned char *)part;
}

/* Type 60, a glow that moves in a straight line, with the hero if `follows_hero` is set, and fades out. It also goes
   at the edge of the map. */
void update_fading_glow_particle(Particle *part) {
    FadingGlowData *data = (FadingGlowData *)part->data;
    int clear_color;
    float left;
    if (data->follows_hero == 1) {
        struct Hero *hero = &g_hero;
        part->pos.f[0] = hero->motion.pos.f[0] + data->hero_offset.x;
        part->pos.f[1] = hero->motion.pos.f[1] + data->hero_offset.y;
        part->pos.f[2] = hero->motion.pos.f[2] + data->hero_offset.z;
        FastVecAdd(&part->pos, &part->pos, &data->vel);
        data->hero_offset.x = part->pos.f[0] - hero->motion.pos.f[0];
        data->hero_offset.y = part->pos.f[1] - hero->motion.pos.f[1];
        data->hero_offset.z = part->pos.f[2] - hero->motion.pos.f[2];
    } else {
        FastVecAdd(&part->pos, &part->pos, &data->vel);
    }
    if (part->pos.f[0] < MAP_MIN || part->pos.f[0] > MAP_MAX || part->pos.f[1] < MAP_MIN || part->pos.f[1] > MAP_MAX ||
        part->pos.f[2] < MAP_MIN || part->pos.f[2] > MAP_MAX || FastDecTimer(&part->timer) != 0) {
        KillPart(part);
        return;
    }
    clear_color = part->color & 0xFFFFFF;
    left = IntToFloat(part->timer - 1);
    part->color = FastTweenColor(clear_color, part->color, left / IntToFloat(part->timer));
}

extern float level_camera_pos[];

#define GLOW_SIZE 159600.0f /* Particle.size that it goes to */

/* Type 61: the same as type 29 (update_animated_glow_on_moby_particle), but always on a joint.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/rendering_002712b8.c, FUN_L00_00273448. */
void update_animated_glow_on_joint_particle(Particle *part) {
    AnimatedGlowData *data;
    float max;
    float place[4] __attribute__((aligned(16)));
    float to_camera[4] __attribute__((aligned(16)));
    if (part == 0) {
        return;
    }
    data = (AnimatedGlowData *)part->data;
    if (FastDecTimer(&part->timer) || data->moby == 0 || (s8)data->moby->state < 0) {
        goto kill;
    }
    data->picture = (data->picture + 1) & 15;
    if (part->size < GLOW_SIZE) {
        part->size += frame_scale * 3989.99976f;
        if (GLOW_SIZE < part->size) {
            part->size = GLOW_SIZE;
        }
    } else if (GLOW_SIZE < part->size) {
        part->size -= frame_scale * 15959.999f;
        if (part->size < GLOW_SIZE) {
            part->size = GLOW_SIZE;
        }
    }
    data->turn += frame_scale * 0.001f;
    part->spin = truncate_float_to_s32(data->turn * 255.0f);
    part->texture = part_type_textures[PART_TYPE_ANIMATED_GLOW_ON_JOINT][data->picture];
    if (part->size <= GLOW_SIZE || 0.0f < data->alpha_step) {
        float *alpha = &data->alpha;
        *alpha += alpha[3]; /* KEPT: alpha_step through a pointer */
    }
    {
        float alpha_now;
        if (part->size <= GLOW_SIZE) {
            alpha_now = data->alpha;
            max = 0.3f;
        } else {
            alpha_now = data->alpha;
            max = 0.15f;
        }
        if (!(max < alpha_now)) {
            if (alpha_now < 0.0f) {
            kill:
                KillPart(part);
                return;
            }
        } else {
            data->alpha_step = -data->alpha_step;
            data->alpha = alpha_now + data->alpha_step;
        }
    }
    part->color = (part->color & PART_RGB) + (truncate_float_to_s32(data->alpha * 256.0f) << 24);
    data->to_camera += (1.0f - data->to_camera) * (frame_scale * 0.175f);
    moby_point_position(data->moby, data->joint, place);
    FastVecSub(to_camera, level_camera_pos, place);
    vec_scale_to_length(to_camera, to_camera, data->to_camera);
    FastVecAdd(&part->pos, place, to_camera);
}

typedef struct DotData {
    s16 alpha_step; /* 0x00 */
    s16 mode; /* 0x02 DOT_* */
    Moby *owner; /* 0x04 */
    u8 pad_08[8]; /* 0x08 */
    Vec3f offset; /* 0x10 */
} DotData;

/* DotData.mode */
#define DOT_FADES 0
#define DOT_STAYS 1 /* something else moves it and takes it away */
#define DOT_ON_MOBY 2 /* it fades on a moby */

/* Type 62: a blue dot. Its mode is also which picture it has; DOT_ON_MOBY has that of DOT_FADES. */
unsigned char *spawn_dot_particle(void *pos, int life, int mode) {
    Particle *part = (Particle *)create_part(PART_TYPE_DOT);
    if (part != 0) {
        DotData *data = (DotData *)part->data;
        qcopy(&part->pos, pos);
        part->color = 0x7F7F4040;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->shape = 0;
        part->blend = PART_ADDS;
        part->size = 30000.0f;
        part->spin = random_integer_below(255);
        data->mode = mode;
        if (mode >= 2)
            mode = 0;
        part->texture = part_type_textures[PART_TYPE_DOT][mode];
        data->alpha_step = truncate_float_to_s32(127.0f / IntToFloat(life));
        part->timer = life;
    }
    return (unsigned char *)part;
}

/* Type 62, a dot that fades out by the same step each frame, on a moby if it belongs to one. DOT_STAYS keeps it as
   it is. */
void update_dot_particle(Particle *part) {
    DotData *data = (DotData *)part->data;
    int color;
    int alpha;
    if (data->mode == DOT_STAYS) {
        return;
    }
    if (data->mode == DOT_ON_MOBY) {
        part->pos.f[0] = data->owner->pos.x + data->offset.x;
        part->pos.f[1] = data->owner->pos.y + data->offset.y;
        part->pos.f[2] = data->owner->pos.z + data->offset.z;
    }
    color = part->color;
    alpha = color >> 24;
    alpha -= data->alpha_step;
    if (alpha <= 0) {
        KillPart(part);
    } else {
        part->color = (color & PART_RGB) | (alpha << 24);
    }
}

/* ---- Types 64 to 72: embers, splats and footprints ---- */

typedef struct EmberData {
    Vec4 vel; /* 0x00 */
    f32 floor_z; /* 0x10 */
    f32 gravity; /* 0x14 */
    s32 end_color; /* 0x18: of the spark it becomes */
} EmberData;

/* Type 64: a piece that flies, falls, and jumps off a floor as a spark of type 15. */
unsigned char *spawn_ember_particle(void *pos, void *vel, float size, int life, float floor_z, int color, float gravity,
                                    int end_color, int adds) {
    Particle *part = (Particle *)create_part(PART_TYPE_EMBER);
    EmberData *data;
    if (part != 0) {
        data = (EmberData *)part->data;
        qcopy(&part->pos, pos);
        if (vec_distance_xy(hero_pos, pos) < 80.0f) {
            part->draw_range = truncate_float_to_s32(1.0f) + 48;
        } else {
            part->draw_range = truncate_float_to_s32(1.0f) + 32;
        }
        part->blend = adds ? PART_ADDS : PART_BLENDS;
        part->shape = 0;
        part->texture = part_type_textures[PART_TYPE_EMBER][1];
        part->color = color;
        part->size = size * PART_SIZE_ONE;
        part->spin = (int)random_float_between(0.0f, 255.0f);
        part->timer = life;
        qcopy(&data->vel, vel);
        data->floor_z = floor_z;
        data->gravity = gravity;
        data->end_color = end_color;
    }
    return (unsigned char *)part;
}

extern unsigned char *spawn_ripple_particle(void *pos, int x, int color, float size, float w);

/* tween_color with its arguments in another order. */
extern int blend_color(int end, int start, float start_part) __asm__("func_L00_00237B70");
extern u32 ember_bounce_chance SDATA(ember_bounce_chance);
extern f32 g_frame_time MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;

/* Type 64. It falls faster from the end of its timer on. On the floor it becomes a spark. On Orxon it also leaves a
   ring there (one in 19) and green smoke (one in 9).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/002712b8.c, FUN_L00_00273a68. */
void update_ember_particle(Particle *part) {
    EmberData *data = (EmberData *)part->data;
    Vec4 place;
    s32 red, green, blue;
    s32 life, smoke_color, smoke_end_color;
    f32 size;

    if (FastDecTimer(&part->timer))
        data->vel.f[2] -= data->gravity;
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    part->spin += 2;
    if (!(part->pos.f[2] < data->floor_z))
        return;
    red = part->color & 0xFF;
    green = (part->color & 0xFF00) >> 8;
    blue = ((u32)part->color >> 16) & 0xFF;
    if (!random_integer_below((ember_bounce_chance)-1)) {
        part->pos.f[2] = data->floor_z;
        data->vel.f[0] *= random_float_between(1.0f, 3.5f);
        data->vel.f[1] *= random_float_between(1.0f, 3.5f);
        data->vel.f[2] *= random_float_between(-1.0f, -1.5f);
        size = part->size;
        size *= 0.5f;
        life = random_int_between(scale_ticks(60), scale_ticks(120));
        spawn_falling_spark_particle(&part->pos, &data->vel, part->color, data->end_color, size, life, 0, part->texture,
                                     part->blend);
    } else {
        part->pos.f[2] = data->floor_z;
        data->vel.f[0] += random_float_between(-5.0f, 5.0f) * g_frame_time;
        data->vel.f[1] += random_float_between(-5.0f, 5.0f) * g_frame_time;
        data->vel.f[2] *= random_float_between(-0.5f, -1.0f);
        size = part->size;
        size *= 0.25f;
        life = random_int_between(scale_ticks(30), scale_ticks(60));
        spawn_falling_spark_particle(&part->pos, &data->vel, part->color, data->end_color, size, life, 0, part->texture,
                                     part->blend);
    }
    if (g_current_level_index == LEVEL_ORXON) {
        if (!random_integer_below(19)) {
            place.q = part->pos.q;
            place.f[2] += 0.1f;
            spawn_ripple_particle(&place, 0, ((random_integer_below(6) + 52) << 24) | (blue << 16) | (green << 8) | red,
                                  0.05f, 10500.0f);
        }
        if (!random_integer_below(9)) {
            smoke_color = blend_color(0x7F000000, 0x7F000000 | (blue << 16) | (green << 8) | red,
                                      random_float_between(0.25f, 1.0f));
            smoke_end_color = blend_color(0, 0x5F00, random_float_between(0.5f, 1.0f));
            data->vel.f[0] = random_float_between(-1.0f, 1.0f);
            data->vel.f[1] = random_float_between(-1.0f, 1.0f);
            data->vel.f[2] = 0.0f;
            vec_scale_to_length(&data->vel, &data->vel, random_float_between(1.5f, 3.0f) * g_frame_time);
            data->vel.f[2] = g_frame_time * 3.0f;
            place.q = part->pos.q;
            place.f[2] -= 1.5f;
            size = random_float_between(420000.0f, 630000.0f);
            life = random_int_between(scale_ticks(90), scale_ticks(150));
            spawn_debris_particle(&place, &data->vel, smoke_color, smoke_end_color, size, life, 3 /* DEBRIS_SMOKE */);
        }
    }
    KillPart(part);
}

extern float g_frame_scale_sq MACRO_ADDR;

/* Type 65: the same as type 25 (update_sticking_spark_particle), but only from white to red: it flies and stays, twice
   as big, where it hits something.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_002712b8.c, FUN_L00_00273ee0. */
void update_white_spark_particle(Particle *part) {
    Vec4 next;
    WhiteSparkData *data;
    unsigned char *pos;
    float time;
    if (!part)
        return;
    data = (WhiteSparkData *)part->data;
    pos = (unsigned char *)&part->pos;
    time = frame_scale;
    data->a += time * 0.0f;
    part->size += time * -100.0f;
    FastVecAdd(&next, pos, data);
    if (data->vel[0] != 0.0f || data->vel[1] != 0.0f || data->vel[2] != 0.0f) {
        if (coll_line(&part->pos, &next, COLL_NO_SHAPES, part, 0)) {
            part->pos = level_coll_hit_point;
            clear_vector(data);
            part->size += part->size;
        } else {
            part->pos = next;
            if (data->vel[3] != 0.0f) {
                data->vel[2] += data->vel[3];
            } else {
                data->vel[2] += g_frame_scale_sq * -0.0063f;
            }
        }
    }
    if (data->a <= 0.0f || FastDecTimer(&part->timer) || part->size < 0.0f || next.f[0] < 0.01f || next.f[1] < 0.01f ||
        next.f[2] < 0.01f) {
        KillPart(part);
        return;
    }
    data->r += frame_scale * -0.01f;
    if (data->r < 0.0f)
        data->r = 0.0f;
    data->g += frame_scale * -0.03001f;
    if (data->g < 0.0f)
        data->g = 0.0f;
    data->b += frame_scale * -0.05f;
    if (data->b < 0.0f)
        data->b = 0.0f;
    data->a += frame_scale * 0.0f;
    if (data->a < 0.0f)
        data->a = 0.0f;
    part->color = PackColorRGBA(data->r, data->g, data->b, data->a);
    part->spin--;
}

typedef struct SplatData {
    f32 vel[3]; /* 0x00 */
    f32 pad0C;
    f32 size_rate; /* 0x10 */
} SplatData;

/* Type 66: what a drop leaves on the ground: one of two pictures, it grows by size_rate and drifts slowly. Color -1: a
   faint gray. */
unsigned char *spawn_splat_particle(void *pos, int color, float size, float size_rate) {
    Particle *part = (Particle *)create_part(PART_TYPE_SPLAT);
    if (part != 0) {
        float angle, speed;
        int value;
        SplatData *data;
        qcopy(&part->pos, pos);
        if (color == -1) {
            value = ((random_integer_below(6) + 20) << 24) | 0x808080;
        } else {
            value = color;
        }
        part->color = value;
        part->draw_range = truncate_float_to_s32(2.0f) + 32;
        part->blend = PART_ADDS;
        part->shape = 1;
        if (random_integer_below(256) & 1) {
            part->texture = part_type_textures[PART_TYPE_SPLAT][0];
        } else {
            part->texture = part_type_textures[PART_TYPE_SPLAT][1];
        }
        part->spin = rand();
        data = (SplatData *)part->data;
        part->size = size * PART_SIZE_ONE;
        part->timer = 4;
        angle = random_angle_radians();
        speed = random_float_between(0.0015f, 0.0025f);
        data->vel[0] = FastCos(angle) * speed;
        data->vel[1] = FastSin(angle) * speed;
        data->size_rate = size_rate;
        *(int *)&data->vel[2] = 0;
    }
    return (unsigned char *)part;
}

/* Type 66: loses 1 of 255 alpha every 2 frames. */
void update_splat_particle(Particle *part) {
    SplatData *data = (SplatData *)part->data;
    int timer;
    FastVecAdd(&part->pos, &part->pos, data);
    part->size += data->size_rate;
    *(char *)&part->spin += 1;
    timer = *(unsigned short *)&part->timer - 1;
    part->timer = timer;
    if ((short)timer == 0) {
        part->color += 0xFF000000; /* 1 less alpha */
        part->timer = 2;
    }
    if ((part->color & PART_ALPHA) == 0) {
        KillPart(part);
    }
}

typedef struct OrbitTrailData {
    f32 offset[3]; /* 0x00: of a tail piece: times its number, its place from the moby */
    Moby *moby; /* 0x0C */
    f32 yaw; /* 0x10: of the orbit, around the x axis of the moby */
    f32 angle; /* 0x14: in the small circle around its place there */
    s16 number; /* 0x18 */
    s16 alpha_step; /* 0x1A */
    s16 kind; /* 0x1C ORBIT_* */
    u8 pad1E[2];
} OrbitTrailData;

/* OrbitTrailData.kind */
#define ORBIT_TAIL 0 /* a piece of the tail: it only fades */
#define ORBIT_HEAD 1 /* it goes around the moby and leaves a tail */
/* another: leaves a tail, but does not move */

typedef struct OrbitTrailParticle {
    u8 type; /* 0x00 PART_TYPE_... */
    u8 shape; /* 0x01 as in PartBase */
    u8 texture;
    u8 blend;
    u8 color[3]; /* 0x04 */
    s8 alpha;
    u8 spin;
    u8 draw_range; /* 0x09 as in PartBase */
    s16 timer; /* 0x0A */
    u8 size[4];
    u8 pos[16]; /* 0x10 */
    OrbitTrailData data; /* 0x20 */
} OrbitTrailParticle;

/* Type 67: a light that goes around a moby, or a piece of its tail. */
unsigned char *spawn_orbit_trail_particle(float yaw, float angle, int moby, void *pos, int life, int kind, int color,
                                          float *offset) {
    Particle *part = (Particle *)create_part(PART_TYPE_ORBIT_TRAIL);
    if (part != 0) {
        OrbitTrailData *data = (OrbitTrailData *)part->data;
        qcopy(&part->pos, pos);
        data->moby = (Moby *)moby;
        data->yaw = yaw;
        data->angle = angle;
        part->color = color | 0x409B9B00;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->shape = 0;
        part->blend = PART_ADDS;
        part->size = 52500.0f;
        part->spin = random_integer_below(255);
        data->kind = kind;
        data->number = 0;
        part->texture = kind == ORBIT_TAIL ? part_type_textures[PART_TYPE_ORBIT_TRAIL][0]
                                           : part_type_textures[PART_TYPE_ORBIT_TRAIL][1];
        if (kind == ORBIT_TAIL) {
            data->alpha_step = truncate_float_to_s32(127.0f / IntToFloat(life));
        }
        if (offset != 0) {
            data->offset[0] = offset[0];
            data->offset[1] = offset[1];
            data->offset[2] = offset[2];
        }
        part->timer = life;
    }
    return (unsigned char *)part;
}

/* KEPT: other argument types. */
extern char *spawn_orbit_trail_particle_r(float, void *, void *, float, int, int, int,
                                          void *) __asm__("func_L00_00275248");

/* Type 67. The head goes around the x axis of the moby at 2.25 from its middle, and around that in a circle of 0.28; a
   piece of the tail stays where it is, or, when it has a moby, at its offset from that. */
void update_orbit_trail_particle(char *m) {
    OrbitTrailParticle *part = (OrbitTrailParticle *)m;
    OrbitTrailData *data = &part->data;
    float work[28];
    u8 *pos;
    OrbitTrailParticle *tail;
    float zero;
    float yaw, turn, angle;
    if (data->kind == ORBIT_TAIL) {
        if (count_down_top_byte(part->color, data->alpha_step)) {
            KillPart(m);
            return;
        }
        if (data->moby == 0)
            return;
        work[0] = data->offset[0];
        work[1] = data->offset[1];
        work[2] = data->offset[2];
        FastVecScale(work, work, IntToFloat(data->number));
        FastVecAdd(part->pos, &data->moby->pos, work);
        return;
    }
    if (FastDecTimer(&part->timer) || (part->timer < scale_ticks(10) && count_down_top_byte(part->color, 16))) {
        KillPart(m);
        return;
    }
    if (data->kind == ORBIT_HEAD) {
        zero = 0.0f;
        spawn_orbit_trail_particle_r(zero, 0, part->pos, zero, scale_ticks(10), 0, part->alpha, 0);
        pos = part->pos;
    } else {
        work[0] = data->offset[0];
        work[1] = data->offset[1];
        work[2] = data->offset[2];
        zero = 0.0f;
        tail = spawn_orbit_trail_particle_r(zero, data->moby, part->pos, zero, scale_ticks(10), 0, part->alpha, work);
        pos = part->pos;
        if (tail != 0)
            tail->data.number = *(u16 *)&data->number;
    }
    if (data->kind != ORBIT_HEAD)
        return;
    qcopy(pos, &data->moby->pos);
    work[0] = FastCos(data->yaw) * 2.25f;
    work[1] = FastSin(data->yaw) * 2.25f;
    work[2] = work[0];
    *(int *)&work[0] = 0;
    work[4] = FastCos(data->angle) * 0.28f;
    work[5] = FastSin(data->angle) * 0.28f;
    work[6] = work[4];
    *(int *)&work[4] = 0;
    clear_vector((work + 8));
    work[9] = data->yaw;
    euler_to_matrix((work + 12), (work + 8));
    transform_vector((work + 4), (work + 4), (work + 12));
    FastVecAdd(work, work, (work + 4));
    transform_vector_by_basis(work, work, &data->moby->rot_row0);
    FastVecAdd(pos, pos, work);
    yaw = FastAddRots(data->yaw, g_frame_time * DEG(55));
    turn = g_frame_time * DEG(250);
    angle = data->angle;
    data->yaw = yaw;
    data->angle = FastAddRots(angle, turn);
}

/* Type 68: a line from a joint of a moby against the x axis of that joint, whose length and width flicker. */
void update_joint_ray_particle(char *m) {
    float matrix[16];
    float way[4];
    JointRayParticle *part = (JointRayParticle *)m;
    JointRayData *data = &part->ray;
    Moby *moby = part->ray.moby;
    float width, end_width, jitter;
    if (moby == 0 || moby->oclass != data->oclass || moby->state == MOBY_FREE || moby->state == MOBY_DELETED) {
        KillPart(m);
        return;
    }
    width = data->width * random_float_between(0.05f, 1.0f);
    end_width = part->end.f[3];
    moby_point_position(part->ray.moby, data->joint, &part->pos);
    get_moby_joint_matrix_in_level(part->ray.moby, data->joint, matrix);
    jitter = IntToFloat(data->jitter);
    jitter = (random_float_between(-jitter, jitter) / 100.0f - 1.0f) * data->length;
    vec_scale_to_length(way, matrix, jitter);
    FastVecAdd(&part->end, &part->pos, way);
    part->pos.f[3] = width;
    part->end.f[3] = end_width;
}

/* Type 69: a light that turns at random and fades out, at a place of a moby or by itself. */
unsigned char *spawn_flicker_particle(void *pos, void *vel, int alpha, int moby) {
    Particle *part = (Particle *)create_part(PART_TYPE_FLICKER);
    FlickerData *data;
    int life;
    float life_f;
    if (part != 0) {
        qcopy(&part->pos, pos);
        data = (FlickerData *)part->data;
        part->draw_range = truncate_float_to_s32(4.0f) + 112;
        part->shape = 0;
        part->blend = PART_ADDS;
        part->size = random_float_between(8000.0f, 50000.0f);
        part->spin = random_integer_below(256);
        part->texture = *part_type_textures[PART_TYPE_FLICKER];
        life = scale_ticks(random_int_between(10, 30));
        part->timer = life;
        life_f = IntToFloat((short)life);
        data->moby = (Moby *)moby;
        data->alpha = alpha;
        data->color = 0x7F7F7F;
        data->mode = FLICKER_FLIES;
        data->inv_life = 1.0f / life_f;
        qcopy(&data->vel, vel);
        part->color = (alpha << 24) | 0x7F7F7F;
    }
    return (unsigned char *)part;
}

/* Type 69. With FLICKER_AT_MOBY it stays above the moby, but rises by 0.2 in each frame. */
void update_flicker_particle(Particle *part) {
    FlickerData *data = (FlickerData *)part->data;
    float z;
    int mode;
    int spin;

    if (part->pos.f[0] < MAP_MIN || part->pos.f[0] > MAP_MAX || part->pos.f[1] < MAP_MIN || part->pos.f[1] > MAP_MAX ||
        (z = part->pos.f[2]) < MAP_MIN || z > MAP_MAX) {
        KillPart(part);
        return;
    }
    mode = data->mode;
    if (mode == FLICKER_AT_PVARS_D0) {
        qcopy(&part->pos, data->moby->pvars + 208);
    } else if (mode == FLICKER_AT_PVARS_E0) {
        qcopy(&part->pos, data->moby->pvars + 224);
    } else if (mode == FLICKER_AT_PVARS_1F0) {
        qcopy(&part->pos, data->moby->pvars + 496);
    } else if (mode == FLICKER_AT_MOBY) {
        qcopy(&part->pos, &data->moby->pos);
        part->pos.f[2] = z + 0.2f;
    } else {
        FastVecAdd(&part->pos, &part->pos, &data->vel);
    }
    if (part->pos.f[0] < MAP_MIN || part->pos.f[0] > MAP_MAX || part->pos.f[1] < MAP_MIN || part->pos.f[1] > MAP_MAX ||
        part->pos.f[2] < MAP_MIN || part->pos.f[2] > MAP_MAX) {
        KillPart(part);
        return;
    }
    spin = part->spin;
    spin += truncate_float_to_s32(randf_sym(0.0f, 64.0f));
    if (spin >= 256) {
        spin -= 255;
    }
    part->spin = spin;
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    part->color =
        (truncate_float_to_s32(IntToFloat(part->timer) * data->inv_life * IntToFloat(data->alpha)) << 24) | data->color;
}

/* Type 70: a footprint, one of some pictures, turned as the hero is. */
unsigned char *spawn_footprint_particle(void *pos, int picture, float yaw) {
    Particle *part = (Particle *)create_part(PART_TYPE_FOOTPRINT);
    if (part != 0) {
        qcopy(&part->pos, pos);
        part->color = 0x80404040;
        part->draw_range = truncate_float_to_s32(2.0f) + 32;
        part->blend = PART_BLENDS;
        part->shape = 1;
        part->texture = part_type_textures[PART_TYPE_FOOTPRINT][picture];
        part->spin = truncate_float_to_s32(yaw * 128.0f / DEG(180)) - 32;
        part->size = 147000.0f;
        part->timer = scale_ticks(120);
    }
    return (unsigned char *)part;
}

/* Type 70: after its time it loses 1 of 255 alpha every 2 frames. */
void update_footprint_particle(Particle *part) {
    int timer = *(unsigned short *)&part->timer - 1;
    part->timer = timer;
    if ((short)timer == 0) {
        part->color += 0xFF000000; /* 1 less alpha */
        part->timer = 2;
    }
    if ((part->color & PART_ALPHA) == 0)
        KillPart(part);
}

extern int level_frame_count MACRO_ADDR;

/* Type 71: as type 2 (update_three_phase_particle), but it keeps its size, its colour depends on how near the hero is,
   and within 5 of them it is pulled to a place, if it has one. */
void update_three_phase_pulled_particle(Particle *part) {
    float step[4] __attribute__((aligned(16)));
    float from[4] __attribute__((aligned(16)));
    float to[4] __attribute__((aligned(16)));
    PulledData *data = (PulledData *)part->data;
    float value;
    if (level_frame_count & 1)
        (*(char *)&part->spin)++;
    value = fast_vec_dist(&part->pos, g_hero_body_center);
    if (value < 5.0f) {
        float *place = data->place;
        if (0.0f < place[2]) {
            FastVecSub(from, place, &part->pos);
            if (0.5f < FastVecLength(from)) {
                vec_scale_to_length(from, from, 0.1f / value);
                FastVecAdd(&part->pos, &part->pos, from);
            } else {
                vec_scale_to_length(from, from, 0.005f);
                pack_vector_xyz_with_shared_scale(from, (int *)((char *)part + 36)); /* data->vel_end */
            }
        }
    }
    value = (2.5f - (value - 0.5f)) / 2.5f;
    if (1.0f < value)
        value = 1.0f;
    else if (value < 0.0f)
        value = 0.0f;
    part->color = FastTweenColor(data->color_far, data->color_near, value);
    if (data->in_ticks != 0) {
        *(volatile int *)0x10000000 = 0; /* KEPT: sets timer 0 of the machine to 0; nothing reads it for this */
        unpack_vector_xyz_with_shared_scale(step, &data->vel_start);
        FastVecAdd(&part->pos, &part->pos, step);
        value = IntToFloat(part->timer);
        value = value / IntToFloat(data->in_ticks);
        {
            int color = part->color;
            part->color = FastTweenColor(color & PART_RGB, color, 1.0f - value);
        }
        if (FastDecTimer(&part->timer)) {
            data->in_ticks = 0;
            part->timer = *(unsigned short *)&data->mid_ticks;
        }
    } else if (data->mid_ticks != 0) {
        unpack_vector_xyz_with_shared_scale(from, &data->vel_start);
        unpack_vector_xyz_with_shared_scale(to, &data->vel_end);
        value = IntToFloat(part->timer);
        lerp_vector(step, to, from, value / IntToFloat(data->mid_ticks));
        FastVecAdd(&part->pos, &part->pos, step);
        if (FastDecTimer(&part->timer)) {
            data->mid_ticks = 0;
            part->timer = *(unsigned short *)&data->out_ticks;
        }
    } else {
        int color;
        unpack_vector_xyz_with_shared_scale(step, &data->vel_end);
        FastVecAdd(&part->pos, &part->pos, step);
        color = part->color & PART_RGB;
        value = IntToFloat(part->timer);
        value = value / IntToFloat(data->out_ticks);
        part->color = FastTweenColor(color, part->color, value);
        if (FastDecTimer(&part->timer))
            KillPart(part);
    }
}

typedef struct MorphSparkData {
    f32 vel[3]; /* 0x00: nothing here reads this, or what follows, but spin_speed */
    f32 unk_0C; /* 0x0C an argument of its spawn function: 0; not read */
    s32 kind; /* 0x10: below 0 they are twice as big */
    s32 state; /* 0x14: -40, -1 or 0, chosen at random */
    s32 spin_speed; /* 0x18 */
    f32 size_step; /* 0x1C: a tenth or a twentieth of its size */
} MorphSparkData;

/* Type 72: a white spark of the Morph-o-Ray. */
unsigned char *spawn_morph_spark_particle(char *pos, char *vel, int kind, float unkC) {
    Particle *part = (Particle *)create_part(PART_TYPE_MORPH_SPARK);
    MorphSparkData *data;
    if (part) {
        qcopy(&part->pos, pos);
        part->color = 0x7FFFFFFF;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->blend = PART_ADDS;
        part->shape = 0;
        if (kind >= 0) {
            part->size = random_float_between(20000.0f, 40000.0f);
        } else {
            part->size = random_float_between(40000.0f, 80000.0f);
        }
        data = (MorphSparkData *)part->data;
        part->spin = random_integer_below(8) + 28;
        part->texture = *part_type_textures[PART_TYPE_MORPH_SPARK];
        data->kind = kind;
        qcopy(data, vel);
        data->state = 0;
        data->spin_speed = random_integer_below(12) - 6;
        data->unk_0C = unkC;
        data->size_step = part->size * 0.1f;
        if (kind >= 0) {
            data->size_step = part->size * 0.05f;
            if (random_integer_below(30) == 0) {
                data->state = -40;
            } else if (random_integer_below(30) == 0) {
                data->state = -1;
            }
        }
    }
    return (unsigned char *)part;
}

/* Type 72: turns, until something makes its size 0. */
void update_morph_spark_particle(Particle *part) {
    part->spin = part->spin + (u8)((MorphSparkData *)part->data)->spin_speed;
    if (part->size <= 0.0f) {
        part->size = 0.0f;
        KillPart(part);
    }
}

/* ---- Types 73 to 80: rain, snow, dust and trails of ships ---- */

extern float particle_drift[];
extern float particle_clearance MACRO_ADDR;
extern float particle_min_ground MACRO_ADDR;

/* Type 73: rain or snow in the first 512 x 512 of the map. It falls with the wind and makes a splash on the ground,
   whose height it looks up when it comes over another square. vel.w is the height where it lands.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/002712b8.c, FUN_L00_00275320. */
void update_weather_particle(Particle *part) {
    Vec4 step;
    Vec4 place;
    Vec4 place2;
    Vec4 *vel = (Vec4 *)part->data;
    float ground;
    int cell_x;
    int cell_y;
    Vec4 *p;

    ground = vel->f[3];
    if (part->pos.f[0] < 0.0f || part->pos.f[1] < 0.0f || 512.0f < part->pos.f[0] || 512.0f < part->pos.f[1]) {
        KillPart(part);
        return;
    }
    if (part->pos.f[2] < ground) {
        step.q = part->pos.q;
        spawn_rain_splash(&step);
        KillPart(part);
        return;
    }
    step.q = vel->q;
    cell_x = part->pos.f[0];
    cell_y = part->pos.f[1];
    step.f[3] = 0.0f;
    FastVecAdd(&part->pos, &part->pos, &step);
    FastVecAdd(&part->pos, &part->pos, particle_drift);
    if (cell_x != (int)part->pos.f[0] || cell_y != (int)part->pos.f[1]) {
        place.q = part->pos.q;
        ground = ground_height_at(&place);
        if (ground < particle_min_ground) {
            ground = particle_min_ground;
        } else {
            place2.q = part->pos.q;
            ground = ground_height_at(&place2);
        }
        if (part->pos.f[2] < ground) {
            place.q = part->pos.q;
            spawn_rain_splash(&place);
            KillPart(part);
            return;
        }
    }
    step.f[0] = 0.0f;
    step.f[1] = 0.0f;
    step.f[3] = 0.0f;
    step.f[2] = -(g_frame_time_sq * 0.5f);
    FastVecAdd(vel, &step, vel);
    vel->f[3] = ground + particle_clearance;
}

/* Type 74: as type 4 (update_growing_spark_particle), but it moves along with a moby. */
void update_spark_on_moby_particle(Particle *part) {
    MobySparkData *data = (MobySparkData *)part->data;
    MobySparkDef *def = data->def;
    float vel[3];
    float offset[3];
    float way[3];
    Moby *moby;
    float slow;
    float size;
    int age;
    age = def->life - part->timer;
    size = IntToFloat(def->size_gain * age / def->life + def->size_start);
    slow = frame_scale * -0.01999998f + 1.0f;
    part->size = size * 1000.0f;
    vel[0] = data->vel[0];
    vel[1] = data->vel[1];
    vel[2] = data->vel[2];
    FastVecScale(vel, vel, slow);
    data->vel[0] = vel[0];
    data->vel[1] = vel[1];
    data->vel[2] = vel[2];
    moby = data->moby;
    if (moby != 0 && moby->state != MOBY_FREE && moby->state != MOBY_DELETED) {
        offset[0] = data->offset[0];
        offset[1] = data->offset[1];
        offset[2] = data->offset[2];
        FastVecAdd(offset, offset, vel);
        data->offset[0] = offset[0];
        data->offset[1] = offset[1];
        data->offset[2] = offset[2];
        transform_vector_by_basis(way, offset, &data->moby->rot_row0);
        FastVecAdd(&part->pos, &data->moby->pos, way);
    } else {
        KillPart(part);
        return;
    }
    part->spin = *(char *)&part->spin + 1;
    part->color = tween_color((float)part->timer / IntToFloat(def->life), def->color_end, def->color_start);
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
    }
}

typedef struct DustData {
    f32 vel[3]; /* 0x00 */
    u8 pad_0C[6];
    s8 spin_speed; /* 0x12 */
    u8 pad_13;
    f32 size_rate; /* 0x14 */
    u8 pad_18[4];
    s32 alpha_step; /* 0x1C */
} DustData;

/* Type 75: flies, falls, slows down and changes its size for its time, and then fades out.
   BUG: the way it slows down is only right at 60 Hz. At 50 Hz, with less than 0.17 per frame, it turns back. */
void update_dust_particle(Particle *part) {
    DustData *data = (DustData *)part->data;
    float slow;
    float speed;
    *(char *)&part->spin += data->spin_speed;
    FastVecAdd(&part->pos, &part->pos, data);
    data->vel[2] -= g_frame_scale_sq * 0.003f;
    speed = vector_length_xy(data);
    slow = ((speed * 0.97f - 1.0f) * frame_scale + 1.0f) / speed;
    data->vel[0] *= slow;
    data->vel[1] *= slow;
    if (FastDecTimer(&part->timer) == 0) {
        part->size += data->size_rate * 2.0f;
        if (part->size < 15000.0f) {
            part->size = 15000.0f;
        }
    } else {
        if (count_down_top_byte(&part->color, data->alpha_step) != 0) {
            *(int *)&part->size = 0;
            KillPart(part);
        }
    }
}

extern void *timed_fading_particle_alpha_step SDATA(timed_fading_particle_alpha_step);
/* Type 76: loses a fixed alpha each frame of its time. */
void update_timed_fading_particle(Particle *part) {
    count_down_top_byte(&part->color, (int)timed_fading_particle_alpha_step);
    if (FastDecTimer(&part->timer) != 0) {
        KillPart(part);
    }
}

extern int truncate_float_to_s32(float);

/* Type 77: flies while it fades out and turns back to upright. The w of its velocity is its life. */
void update_faint_smoke_particle(char *m) {
    Particle *part = (Particle *)m;
    Vec4 vel;
    f32 life, left;
    vel.q = ((Vec4 *)part->data)->q;
    life = vel.f[3];
    vel.f[3] = 0.0f;
    left = IntToFloat(part->timer) / life;
    part->color = (truncate_float_to_s32(left * 38.0f) << 24) | 0x808080;
    part->spin = truncate_float_to_s32(left * 33.0f);
    FastVecAdd(&part->pos, &part->pos, &vel);
    if (FastDecTimer(&part->timer)) {
        KillPart(m);
    }
}

typedef struct MobyGlowData {
    f32 end_size; /* 0x00 */
    f32 start_size; /* 0x04 */
    s16 max_timer; /* 0x08 */
    s8 spin_speed; /* 0x0A */
    u8 max_alpha; /* 0x0B */
    f32 vel[3]; /* 0x0C */
    s32 moby; /* 0x18: the moby it goes around, or 0 */
    f32 aim_height; /* 0x1C: of that moby; nothing here reads it */
} MobyGlowData;

/* Type 78: as type 53 (spawn_flare_particle) with no gravity, but it goes around a moby when it comes near.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_002712b8.c, FUN_L00_00275910. */
unsigned char *spawn_glow_around_moby_particle(void *pos, int life, int color, int mode, int spin_speed, float *vel,
                                               int moby, float end_size, float start_size) {
    Particle *part = (Particle *)create_part(PART_TYPE_GLOW_AROUND_MOBY);
    if (part) {
        float *to;
        MobyGlowData *data = (MobyGlowData *)part->data;
        qcopy(&part->pos, pos);
        part->color = color;
        part->blend = PART_ADDS;
        part->draw_range = truncate_float_to_s32(4.0f) + 32;
        part->shape = 0;
        part->texture = *part_type_textures[PART_TYPE_GLOW_AROUND_MOBY];
        part->timer = life;
        part->size = end_size * PART_SIZE_ONE;
        if (mode == FLARE_UPRIGHT) {
            part->spin = 0;
        } else if (mode == FLARE_TURNED_45) {
            part->spin = 32;
        } else {
            part->spin = random_integer_below(255);
        }
        data->end_size = part->size;
        data->start_size = start_size * PART_SIZE_ONE;
        data->max_timer = life;
        data->spin_speed = spin_speed;
        data->max_alpha = color >> 24;
        data->moby = moby;
        data->aim_height = 0;
        if (moby) {
            MobyTargetInfo *info = get_moby_target_info_lvl(moby);
            if (info)
                data->aim_height = info->aim_height;
        }
        to = data->vel;
        to[0] = vel[0];
        to[1] = vel[1];
        to[2] = vel[2];
    }
    return (unsigned char *)part;
}

extern float glow_around_moby_circling_step SDATA(glow_around_moby_circling_step);

/* Type 78: its size and alpha as in update_flare_particle.
   BUG: "near" is tested without the sign: a moby far away towards lower x and y also counts. */
void update_glow_around_moby_particle(char *m) {
    Particle *part = (Particle *)m;
    MobyGlowData *data = (MobyGlowData *)part->data;
    char *pos;
    float progress;
    float vel[4] __attribute__((aligned(16)));
    float to_moby[4] __attribute__((aligned(16)));
    float around[4] __attribute__((aligned(16)));
    float *to;
    int alpha;
    *(char *)&part->spin += data->spin_speed;
    if (data->max_timer - part->timer < FLARE_START) {
        int max_alpha;
        int half_alpha;
        progress = (float)(data->max_timer - part->timer) / 5.0f;
        part->size = data->start_size + ((data->end_size + data->start_size) * 0.5f - data->start_size) * progress;
        half_alpha = data->max_alpha >> 1;
        max_alpha = data->max_alpha;
        alpha = truncate_float_to_s32((float)max_alpha + (float)(half_alpha - max_alpha) * progress);
    } else {
        progress = (float)part->timer / IntToFloat(data->max_timer - FLARE_START);
        part->size = data->end_size + ((data->end_size + data->start_size) * 0.5f - data->end_size) * progress;
        alpha = truncate_float_to_s32((float)(data->max_alpha >> 1) * progress + 0.0f);
    }
    pos = (char *)&part->pos;
    part->color = (alpha << 24) | (part->color & PART_RGB);
    copy_xyz(vel, data->vel);
    FastVecAdd(pos, pos, vel);
    if (data->moby != 0) {
        FastVecSub(to_moby, &((Moby *)data->moby)->pos, pos);
        if (to_moby[0] <= 2.0f && to_moby[1] <= 2.0f) {
            FastVecCross(around, to_moby, hero_gravity_dir);
            vec_scale_to_length(around, around, glow_around_moby_circling_step);
            FastVecAdd(pos, pos, around);
            if (to_moby[0] <= 0.5f && to_moby[1] <= 0.5f) {
                vec_scale_to_length(vel, to_moby, 0.03f);
            } else {
                vec_scale_to_length(vel, to_moby, FastVecLength(vel));
            }
            to = data->vel;
            data->vel[0] = vel[0];
            to[1] = vel[1];
            vel[2] = vel[2] + 0.02f;
            to[2] = vel[2];
        }
    }
    if (FastDecTimer(&part->timer)) {
        KillPart(m);
    }
}

/* Type 79: flies, with its moby if it has one, and fades out. */
void update_beam_glow_particle(Particle *part) {
    BeamGlowData *data = (BeamGlowData *)part->data;
    int clear;
    if (data->moby != 0) {
        data->offset[0] += data->vel[0];
        data->offset[1] += data->vel[1];
        data->offset[2] += data->vel[2];
        FastVecAdd(&part->pos, &data->moby->pos, data);
    } else {
        part->pos.f[0] += data->vel[0];
        part->pos.f[1] += data->vel[1];
        part->pos.f[2] += data->vel[2];
    }
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    if (data->moby != 0) {
        clear = part->color & PART_RGB;
        part->color = FastTweenColor(clear, part->color, IntToFloat(part->timer - 1) / IntToFloat(part->timer));
    } else {
        part->color = FastTweenColor(0, part->color, IntToFloat(part->timer - 1) / IntToFloat(part->timer));
    }
}

/* Type 80: the trail of a ship: stays in its place, gets smaller and goes to its last colour. One kind is thin and
   light, the other fiery. */
void update_jet_trail_particle(char *m) {
    Particle *part = (Particle *)m;
    if (part->pos.f[0] < MAP_MIN || MAP_MAX < part->pos.f[0] || part->pos.f[1] < MAP_MIN || MAP_MAX < part->pos.f[1] ||
        part->pos.f[2] < MAP_MIN || MAP_MAX < part->pos.f[2] || FastDecTimer(&part->timer) != 0) {
        KillPart(m);
        return;
    }
    if (*(int *)part->data != 0) {
        float left;
        part->size = part->size * 0.99f;
        left = IntToFloat(part->timer - 1);
        part->color = FastTweenColor(JET_LIGHT_END, part->color, left / IntToFloat(part->timer));
    } else {
        float left;
        part->size = part->size * 0.95f;
        left = IntToFloat(part->timer - 1);
        part->color = FastTweenColor(JET_FIRE_END, part->color, left / IntToFloat(part->timer));
    }
}

LINKER_REMNANT("asm/overlays", func_L00_00276EB0);

/* ---- Miscellaneous animations ---- */

#define MISC_ANIMATIONS 20

typedef struct {
    int sector;
    int sectors;
} DiscPlace;
/* disc_table (structs/disc.h). KEPT: the last 20 of its animation_streams as an array of their own. */
typedef struct {
    char pad[248];
    DiscPlace misc_animations[MISC_ANIMATIONS]; /* 0xF8 */
} DiscMiscAnimations;
typedef struct {
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
    char pad[328];
#else
    char pad[344]; /* 16 bytes more than in the US and PAL v1.00 versions */
#endif
    int misc_animations[MISC_ANIMATIONS]; /* 0x158: addresses in the stash, 0 for none */
} LevelMenuSystem;
extern DiscMiscAnimations disc_table;
extern LevelMenuSystem level_menu_system;
extern int misc_animation_stash_tag;
extern int lvl_load_scratch_buffer;
extern int Load(int, int, int);

/* Loads the 20 animations of misc from the disc, each into the stash (the memory of the IOP). */
void load_misc_animations_into_stash(void) {
    int buffer = lvl_load_scratch_buffer;
    int i;
    for (i = 0; i < MISC_ANIMATIONS; i++) {
        int size = disc_table.misc_animations[i].sectors * 128;
        if (size) {
            Load(buffer, disc_table.misc_animations[i].sector, disc_table.misc_animations[i].sectors);
            level_menu_system.misc_animations[i] = Stash_SendData(buffer, size, size, (int)&misc_animation_stash_tag);
        }
    }
}
