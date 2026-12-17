/* The flame thrower of some enemies: its particles, and what they hit. */
#include "common.h"
#include "structs/flame.h"
#include "structs/moby.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/shot_tracking.h"
#include "asm_functions/shared_levels.h"

/* The ground under the moby counts from 0.2 m below to 0.2 m above where it is now. */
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

extern int frame_counter_ref MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float aridia_coll_hit_point[];
extern float l02_flame_max_speed SDATA(l02_flame_max_speed); /* metres per second */
extern int l02_flame_core_count SDATA(l02_flame_core_count); /* particles per frame in the bright core */
extern int l02_flame_count SDATA(l02_flame_count); /* and in the rest of the flame */
extern float l02_flame_far_spread SDATA(l02_flame_far_spread); /* how wide it gets when nothing stops it */
extern float l02_flame_near_spread SDATA(l02_flame_near_spread); /* and when it is stopped at once */

extern int truncate_float_to_s32(float);

/* Flags of spawn_spinning_and_fading_effect_particle */
#define FLAME_IS_CORE 1

/* A frame of a flame from `position` in `direction`, that reaches `distance` metres or to the first wall. Every fourth
   frame one of its particles is kept, for hit_with_flame. Now and then it throws a spark.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/00264e40.c, FUN_L02_00264e70. */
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
        int phase = frame_counter_ref & 3;
        keeps_shot = phase == 0;
    }
    qcopy(origin, position);
    vec_scale_to_length(way, direction, distance + 0.75f);
    FastVecAdd(end, way, origin);
    if (coll_line(origin, end, 2, 0, 0)) {
        reach = fast_vec_dist(origin, aridia_coll_hit_point) - 0.75f;
        if (reach < 0.0f)
            reach = 0.0f;
    } else {
        reach = distance;
    }
    /* the speed with which it can still stop at the end */
    acceleration = g_frame_time_sq;
    ApproachWithVelocity(&travelled, &speed, reach, 1.0f, acceleration * 48.0f, l02_flame_max_speed * g_frame_time);
    ((float (*)(void *, void *, float))vec_scale_to_length)(way, way, speed);
    count = l02_flame_count;
    core_count = l02_flame_core_count;
    if (reach < 4.0f)
        core_count = 1;
    for (i = 0; i < count + core_count; i++) {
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
        shot = spawn_spinning_and_fading_effect_particle(start, velocity, flags, reach);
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
        wait = multiply_global_factor(wait);
        ((FlameShots *)shots)->spark_timer = truncate_float_to_s32(wait);
        random_vector(velocity, 0.0f, g_frame_time + g_frame_time);
        FastVecScale(start, way, random_float_between(0.5f, 0.1f));
        FastVecAdd(start, start, velocity);
        start[3] = 0.0f;
        spawn_color_decaying_effect_particle(position, start, 0);
    }
}

#define PART_TYPE_FLAME 12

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
        if (part->unk_00 != PART_TYPE_FLAME) {
            *shot = 0;
            continue;
        }
        if ((signed char)part->unk_01 < 0) {
            *shot = 0;
        } else {
            coll_sphere_mobys(part->size / 210000.0f * 0.25f, &part->pos, 0, ignored, hit);
            if (part->timer < 5)
                *shot = 0;
        }
    }
}
