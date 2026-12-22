/* Gaspar (level 9): the flight of the shuttle (MOBY_CLASS_SHUTTLE_1766, whose update is in
   asteroids_airship_debris.c) and the lamps that can be broken (MOBY_CLASS_LAMP_1849).
   Starts at 0x0030B5E8 (was vendor_0030B5E8.c). */
#include "common.h"
#include "structs/hit_message.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "asm_functions/shared_levels.h"
#include "data/level_09.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/moby_class.h"
#include "pvars/shuttle.h"
#include "structs/path.h"

/* Writes to dst the angle that lies `scale` of the way from a to b, the shorter way round. */
void interpolate_rotation_angle(float *dst, float a, float b, float scale) {
    float v = FastSubRots(b, a) * scale;
    *dst = v;
    *dst = FastAddRots(v, a);
}

extern float g_frame_time MACRO_ADDR;

/* How much higher it flies for each unit of speed */
extern f32 gaspar_shuttle_climb_scale SDATA(gaspar_shuttle_climb_scale);
extern f32 g_frame_time_sq MACRO_ADDR;

#define SHUTTLE_MAX_SPEED 10.0f /* per second */
#define SHUTTLE_ACCELERATION 3.0f
#define SHUTTLE_TURNS_ROUND 42.0f /* w of the point of the path where it turns round */

extern float ApproachWithVelocity_v(float, float, float, float, float *, float *) __asm__("func_00214D88");

/* One frame of flight: moves the shuttle toward the next point of its path, turns it, and slows it down near the end.
   The faster it is, the higher it flies. It starts backward (yaw_offset is 180 degrees) and turns round at a point
   whose w is 42. Now and then it leaves a ripple on the liquid below, whose surface is at height 25. Returns 1 at the
   end of the path.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/vendor/003033a0.c, FUN_L09_0030a298. */
int advance_shuttle_along_path(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    LevelPath *path;
    f32 to_end;
    Vec4 target;
    Vec4 step;
    Vec4 ripple;
    int is_at_end = 0;

    path = (LevelPath *)gaspar_paths[vars->path];
    /* The turn is slower while the shuttle still sways from the start. */
    vars->sway += (0.0f - vars->sway) * 0.005f;
    qcopy(&target, &path->points[vars->point]);
    target.f[2] += vars->speed * gaspar_shuttle_climb_scale;
    FastVecSub(&step, &target, &moby->pos);
    vec_scale_to_length(&step, &step, vars->speed);
    FastVecAdd(&moby->pos, &moby->pos, &step);
    interpolate_rotation_angle(
        &moby->rot.z, moby->rot.z,
        FastAddRots(fast_atan2(path->points[vars->point].x - moby->pos.x, path->points[vars->point].y - moby->pos.y),
                    vars->yaw_offset),
        (1.0f - vars->sway) * 0.02f);
    interpolate_rotation_angle(&moby->rot.x, moby->rot.x, 0.0f, 0.02f);
    interpolate_rotation_angle(&moby->rot.y, moby->rot.y, 0.0f, 0.02f);
    if (vars->direction > 0) {
        f32 speed_there;
        if (fast_vec_dist(&target, &moby->pos) < vars->speed + vars->speed) {
            vars->point++;
            if (vars->point == path->count) {
                is_at_end = 1;
            }
        }
        to_end = fast_vec_dist(&moby->pos, &path->points[path->count - 1]);
        speed_there = 0.0f;
        ApproachWithVelocity_v(to_end, g_frame_time_sq * SHUTTLE_ACCELERATION, g_frame_time_sq * SHUTTLE_ACCELERATION,
                               g_frame_time * SHUTTLE_MAX_SPEED, &speed_there, &vars->speed);
    } else {
        f32 speed_there;
        if (fast_vec_dist(&target, &moby->pos) < vars->speed + vars->speed) {
            vars->point--;
            if (vars->point == -1) {
                is_at_end = 1;
            }
        }
        to_end = fast_vec_dist(&moby->pos, &path->points[0]);
        speed_there = 0.0f;
        ApproachWithVelocity_v(to_end, g_frame_time_sq * SHUTTLE_ACCELERATION, g_frame_time_sq * SHUTTLE_ACCELERATION,
                               g_frame_time * SHUTTLE_MAX_SPEED, &speed_there, &vars->speed);
    }
    if (path->points[vars->point].w == SHUTTLE_TURNS_ROUND) {
        vars->yaw_offset = 0.0f;
    }
    vars->spin = FastAddRots(vars->spin, vars->speed);
    build_axis_rotation_quaternion(&vars->rotor.quat, 0, vars->spin);
    if (vec_distance_xy(&moby->pos, &path->points[path->count - 1]) > 8.0f &&
        vec_distance_xy(&moby->pos, &path->points[0]) > 8.0f && !random_integer_below(7)) {
        qcopy(&ripple, &moby->pos);
        add_random_offset_to_vector_xyz(&ripple, 0.5f);
        ripple.f[2] = 25.01f; /* just above the liquid */
        spawn_ripple_particle(&ripple, 0, 0x40103080, vars->speed * 3.0f / (g_frame_time * SHUTTLE_MAX_SPEED),
                              12600.0f);
    }
    return is_at_end;
}

/* Moby.state of a lamp */
enum LampState { LAMP_STARTS = 0, LAMP_WHOLE = 1, LAMP_BREAKS = 2 };

#define CLASS_LAMP_PIECE 1851

/* A lamp. Any damage breaks it: a sound, four to seven bolts, eight pieces, and the broken lamp
   (MOBY_CLASS_LAMP_DAMAGED_1850) in its place. */
void BreakableL09_Update(Moby *m) {
    int is_hit = 0;
    HitMessage *hit = MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
    switch (m->state) {
        case LAMP_STARTS:
            m->state = LAMP_WHOLE;
            break;
        case LAMP_WHOLE:
            if (hit != 0 && hit->damage > 0.0f) {
                is_hit = 1;
            }
            if (is_hit) {
                m->state = LAMP_BREAKS;
            }
            break;
        case LAMP_BREAKS:
            Moby_PlaySound(0, 0, (int)m);
            spawn_proximity_gated_bolts(m);
            spawn_moby_break_fragments(m, CLASS_LAMP_PIECE, 1, CLASS_LAMP_PIECE, 1, 7, 2);
            spawn_moby_from_placement(m, MOBY_CLASS_LAMP_DAMAGED_1850);
            DeleteMoby(m);
            break;
    }
}
