/* A vector that turns towards another one, the start of a flight after a hit, and the smoke of a shot of some enemies.
   Starts at 0x00249488 (was mobyutil_00249488.c). */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/executable.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/effect_particle_updates.h"
#include "structs/knockback.h"
#include "structs/moby.h"

LINKER_REMNANT("asm/overlays", func_L03_00249488);

/* Turns `from` towards `to` by `part` of the angle between them (0 to 1). With `are_unit` both have the length
   1 already. */
void rotate_vector_by_scaled_angle_between_vectors(float part, float *result, float *from, float *to, int are_unit) {
    float quaternion[4];
    float dot, lengths, half_angle;
    FastVecCross(quaternion, to, from);
    vec_scale_to_length(quaternion, quaternion, 1.0f);
    dot = FastVecDot(from, to);
    if (are_unit == 0) {
        lengths = FastVecLength(from);
        lengths = lengths * FastVecLength(to);
        if (lengths == 0.0f) {
            qcopy(result, from);
            return;
        }
        dot = dot / lengths;
    }
    half_angle = (DEG(90) - FastArcSin(dot)) * 0.5f * part;
    FastVecScale(quaternion, quaternion, FastSin(half_angle));
    quaternion[3] = FastCos(half_angle);
    rotate_vector_by_quaternion(result, from, quaternion);
}
LINKER_REMNANT("asm/overlays", func_L03_0024FA90);

/* Sets the speeds of a flight that goes `distance` far and `height` high and lands on the same height again, with the
   gravity that is in `knock`. The speed over the ground is 0 when it lands. */
void set_knockback_arc(Knockback *knock, float distance, float height) {
    float rise_speed = square_root((height + height) * knock->gravity);
    float frames = (rise_speed + rise_speed) / knock->gravity;
    knock->rise_speed = rise_speed;
    knock->speed = (distance + distance) / frames;
    knock->drag = (distance + distance) / (frames * frames);
}

extern int truncate_float_to_s32(float);

typedef int U128 __attribute__((mode(TI)));
/* KEPT: small functions of their own, for the same bytes. */
static inline int game_frames(int ticks) {
    return scale_ticks(ticks);
}
/* A random time between two numbers of ticks, in frames. */
static inline int rand_ticks(int lo, int hi) {
    int a = game_frames(lo);
    int b = game_frames(hi);
    return random_int_between(a, b);
}
/* A random number up to `spread`, or minus it. */
static inline float rand_jitter(float spread) {
    float r = randf_sym(0.0f, spread);
    return r;
}
/* A random speed of a cloud. */
static inline float rand_speed(void) {
    float s = random_float_between(0.05f, 0.1f);
    return s;
}
/* A random spin of a cloud, 0 to 3. */
static inline int rand_spin(void) {
    int s = random_int_between(0, 3);
    return s;
}
/* 0 or 1. */
static inline int coin_flip(void) {
    int r = random_integer_below(2);
    return r;
}

/* The smoke at the mouth of a gun when it fires: a ring of 24 clouds and one of 6 orange sparks. They fly away from
   the line in which the moby looks, to all sides, and with `extra_vel` too if it is not 0. */
void spawn_gun_smoke(Moby *moby, float *position, void *extra_vel) {
    float place[4], vel[4], unused[4];
    float *place_ptr = place;
    int i, j;
    *(U128 *)place = *(U128 *)position;
    for (i = 0; i < truncate_float_to_s32(24.0f); i++) {
        float angle;
        int spin, life;
        angle = rand_jitter(DEG(7.5));
        rotate_vector_around_axis(vel, &moby->rot_row2, &moby->rot_row0, (float)i * DEG(15) + angle);
        vec_scale_to_length(vel, vel, rand_speed());
        spin = rand_spin();
        if (coin_flip())
            spin = -spin;
        life = rand_ticks(30, 90);
        if (extra_vel)
            add_vectors(unused, vel, extra_vel); /* adds to `vel`; its first argument does nothing */
        spawn_cloud_particle(place_ptr, vel, life, 30, 0xFFFFFF, spin, 60000.0f, 3000.0f, 0.85f, -0.001f, 0.85f);
    }
    for (j = 0; j < truncate_float_to_s32(6.0f); j++) {
        int life;
        float angle = random_float_between(0.0f, DEG(45));
        rotate_vector_around_axis(vel, &moby->rot_row2, &moby->rot_row0, (float)j * DEG(60) + angle);
        vec_scale_to_length(vel, vel, rand_speed());
        life = rand_ticks(20, 60);
        if (extra_vel)
            add_vectors(unused, vel, extra_vel);
        spawn_spark_particle(place_ptr, vel, 0x4F007FFF, 0x1FFFFFFF, life, 1, 10000.0f);
    }
}
