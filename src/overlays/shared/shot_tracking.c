/* The flame thrower of the Constructobots of Aridia and the test dummies of Kalebo III: its particles, and what they
   hit. The caller holds a FlameShots, and calls fire_flame and hit_with_flame each frame. And init_moby_height_range,
   which enemies of several levels call when they start. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/flame.h"
#include "structs/moby.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/shot_tracking.h"
#include "overlays/shared/frame_counts.h"
#include "asm_functions/shared_levels.h"
#include "enums/ground_type.h"

/* The shadow of the moby falls only between 0.2 m below and 0.2 m above where it is now. */
void init_moby_height_range(void *moby) {
    float margin = 0.2f;
    float height = ((Moby *)moby)->pos.z;
    ((Moby *)moby)->height_min = height - margin;
    ((Moby *)moby)->height_max = height + margin;
}

LINKER_REMNANT("asm/overlays", func_L02_0025D778);
LINKER_REMNANT("asm/overlays", func_L02_002612C0);
LINKER_REMNANT("asm/overlays", func_L02_00264950);

/* A flame thrower that has no flame. */
void reset_flame_shots(void *shots) {
    FlameShots *flame = (FlameShots *)shots;
    int i;
    for (i = 0; i < FLAME_SHOTS; i++)
        flame->shot[i] = 0;
    flame->spark_timer = 0;
}

extern int aridia_frame_count MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float aridia_coll_hit_point[];
extern float l02_flame_max_speed SDATA(l02_flame_max_speed); /* metres per second */
extern int l02_flame_core_count SDATA(l02_flame_core_count); /* particles per frame in the bright core */
extern int l02_flame_count SDATA(l02_flame_count); /* and in the rest of the flame */
extern float l02_flame_far_spread SDATA(l02_flame_far_spread); /* how wide it gets when nothing stops it */
extern float l02_flame_near_spread SDATA(l02_flame_near_spread); /* and when it is stopped at once */

extern int truncate_float_to_s32(float);

/* Flags of spawn_flame_particle */
#define FLAME_IS_CORE 1

/* A frame of a flame from `position` in `direction`, that reaches `distance` metres or to the first wall. Every fourth
   frame one of its particles is kept, for hit_with_flame. Now and then it throws a spark.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00264e40.c, FUN_L02_00264e70. */
void fire_flame(void *shots, void *position, void *direction, float distance) {
    float origin[4] __attribute__((aligned(16)));
    float end[4] __attribute__((aligned(16)));
    float way[4] __attribute__((aligned(16))); /* of the flame per frame */
    float start[4] __attribute__((aligned(16)));
    float velocity[4] __attribute__((aligned(16)));
    float speed = 0.0f;
    float travelled = 0.0f;
    float reach;
    float acceleration;
    int count;
    int core_count;
    int i;
    int keeps_shot;
    void *shot;
    unsigned long flags;

    {
        int phase = aridia_frame_count & 3;
        keeps_shot = phase == 0;
    }
    qcopy(origin, position);
    /* How far can it go? It ends 0.75 before a wall. */
    vec_scale_to_length(way, direction, distance + 0.75f);
    FastVecAdd(end, way, origin);
    if (coll_line(origin, end, COLL_NO_SHAPES, 0, 0)) {
        reach = fast_vec_dist(origin, aridia_coll_hit_point) - 0.75f;
        if (reach < 0.0f)
            reach = 0.0f;
    } else {
        reach = distance;
    }
    /* the speed with which it can still stop at the end */
    acceleration = g_frame_time_sq;
    ApproachWithVelocity(&travelled, reach, &speed, 1.0f, acceleration * 48.0f, l02_flame_max_speed * g_frame_time);
    ((float (*)(void *, void *, float))vec_scale_to_length)(way, way, speed);
    count = l02_flame_count;
    core_count = l02_flame_core_count;
    if (reach < 4.0f)
        core_count = 1;
    for (i = 0; i < count + core_count; i++) {
        /* Wider when it goes far. A core of bright particles, and the rest around it. */
        random_vector(velocity, 0.0f,
                      ((l02_flame_far_spread - l02_flame_near_spread) * (reach / distance) + l02_flame_near_spread) *
                          g_frame_time);
        FastVecAdd(velocity, velocity, way);
        FastVecScale(start, way, random_float_between(0.0f, 1.0f));
        FastVecAdd(start, start, origin);
        if (i < core_count)
            flags = FLAME_IS_CORE;
        else
            flags = 0;
        shot = spawn_flame_particle(start, velocity, flags, reach);
        /* This one is kept. */
        if (i == 2 && keeps_shot) {
            int j;
            for (j = 0; j < FLAME_SHOTS; j++) {
                if (((FlameShots *)shots)->shot[j] == 0) {
                    ((FlameShots *)shots)->shot[j] = (struct PartBase *)shot;
                    break;
                }
            }
        }
    }
    if (FastDecTimer(&((FlameShots *)shots)->spark_timer)) {
        float wait = random_float_between(10.0f, 30.0f);
        wait = scale_frames(wait);
        ((FlameShots *)shots)->spark_timer = truncate_float_to_s32(wait);
        random_vector(velocity, 0.0f, g_frame_time + g_frame_time);
        FastVecScale(start, way, random_float_between(0.5f, 0.1f));
        FastVecAdd(start, start, velocity);
        start[3] = 0.0f;
        spawn_sticking_spark_particle(position, start, 0);
    }
}

/* Sends `hit` (HitInfo) to the mobys that the kept particles touch, but not to `ignored`. Lets go of those that are
   over. */
void hit_with_flame(void *shots, int ignored, int hit) {
    struct PartBase **shot = (struct PartBase **)shots;
    int i;
    for (i = FLAME_SHOTS - 1; i >= 0; i--, shot++) {
        struct PartBase *part = *shot;
        if (part == 0)
            continue;
        /* another particle took its place */
        if (part->type != PART_TYPE_FLAME) {
            *shot = 0;
            continue;
        }
        if ((signed char)part->shape < 0) {
            *shot = 0;
        } else {
            /* A ball around the particle, as big as it is now. */
            coll_sphere_mobys(&part->pos, part->size / PART_SIZE_ONE * 0.25f, 0, ignored, hit);
            if (part->timer < 5)
                *shot = 0;
        }
    }
}
