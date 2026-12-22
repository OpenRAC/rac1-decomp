/* The table of the update functions of the particles, and the two types of rain. */
#include "common.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "enums/part_type.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "asm_functions/shared_levels.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_path_and_manipulators.h"

extern void update_growing_particle();
extern void update_falling_particle_r() __asm__("func_L00_00269BE8");
extern void update_ground_splash_particle_r() __asm__("func_L00_00269E88");
extern void update_three_phase_particle();
extern void update_wind_dust_particle();
extern void update_growing_spark_particle();
extern void update_flash_particle();
extern void update_configured_particle();
extern void update_smoke_particle();
extern void update_rotating_gray_particle();
extern void update_blue_shift_particle();
extern void update_fire_particle();
extern void update_flame_particle();
extern void update_twinkle_particle();
extern void update_attached_particle();
extern void update_falling_spark_particle();
extern void update_debris_particle();
extern void update_sinking_dust_particle();
extern void update_streak_particle();
extern void update_spiraling_particle();
extern void update_spark_particle();
extern void update_drifting_glow_particle();
extern void update_halo_particle();
extern void update_sticking_spark_particle();
extern void update_glow_on_moby_particle();
extern void update_fading_particle();
extern void update_small_cloud_particle();
extern void update_animated_glow_on_moby_particle();
extern void update_string_particle();
extern void update_pulled_streak_particle();
extern void update_moby_heat_particle();
extern void update_timed_particle();
extern void update_bubble_particle();
extern void update_drop_particle();
extern void update_pulsing_particle();
extern void update_pulse_at_place_particle();
extern void update_slowing_particle();
extern void update_animated_particle_on_moby();
extern void update_fire_breath_particle();
extern void update_number_particle();
extern void update_light_fire_breath_particle();
extern void update_rising_cloud_particle();
extern void update_cloud_particle();
extern void update_ripple_particle();
extern void update_splash_particle();
extern void update_gray_smoke_particle();
extern void update_tumbling_particle();
extern void update_beam_shot_particle();
extern void update_chip_particle();
extern void update_puff_particle();
extern void update_tween_particle();
extern void update_flare_particle();
extern void update_path_fire_particle();
extern void update_joint_tail_particle();
extern void update_pool_bubble_particle();
extern void update_pool_bubbles_particle();
extern void update_ground_fire_particle();
extern void update_timed_sprite_particle();
extern void update_fading_glow_particle();
extern void update_animated_glow_on_joint_particle();
extern void update_dot_particle();
extern void update_ember_particle();
extern void update_white_spark_particle();
extern void update_splat_particle();
extern void update_orbit_trail_particle();
extern void update_joint_ray_particle();
extern void update_flicker_particle();
extern void update_footprint_particle();
extern void update_three_phase_pulled_particle();
extern void update_morph_spark_particle();
extern void update_weather_particle();
extern void update_spark_on_moby_particle();
extern void update_dust_particle();
extern void update_timed_fading_particle();
extern void update_faint_smoke_particle();
extern void update_glow_around_moby_particle();
extern void update_beam_glow_particle();
extern void update_jet_trail_particle();
extern void update_growing_fade_out_particle_type7();
extern void update_noop_particle_type17();
extern void update_expire_only_particle_type63();
extern void *effect_handlers[];

/* Types 7, 17 and 63 have functions of their own that are the same as those of 5, of an empty one, and of 33. */
void register_part_types(void) {
    effect_handlers[PART_TYPE_FALLING] = update_falling_particle_r;
    effect_handlers[PART_TYPE_GROUND_SPLASH] = update_ground_splash_particle_r;
    effect_handlers[PART_TYPE_THREE_PHASE] = update_three_phase_particle;
    effect_handlers[PART_TYPE_WIND_DUST] = update_wind_dust_particle;
    effect_handlers[PART_TYPE_GROWING_SPARK] = update_growing_spark_particle;
    effect_handlers[PART_TYPE_FLASH] = update_flash_particle;
    effect_handlers[PART_TYPE_CONFIGURED] = update_configured_particle;
    effect_handlers[PART_TYPE_FLASH_COPY] = update_growing_fade_out_particle_type7;
    effect_handlers[PART_TYPE_SMOKE] = update_smoke_particle;
    effect_handlers[PART_TYPE_ROTATING_GRAY] = update_rotating_gray_particle;
    effect_handlers[PART_TYPE_BLUE_SHIFT] = update_blue_shift_particle;
    effect_handlers[PART_TYPE_FIRE] = update_fire_particle;
    effect_handlers[PART_TYPE_FLAME] = update_flame_particle;
    effect_handlers[PART_TYPE_TWINKLE] = update_twinkle_particle;
    effect_handlers[PART_TYPE_ATTACHED] = update_attached_particle;
    effect_handlers[PART_TYPE_FALLING_SPARK] = update_falling_spark_particle;
    effect_handlers[PART_TYPE_DEBRIS] = update_debris_particle;
    effect_handlers[PART_TYPE_NOTHING] = update_noop_particle_type17;
    effect_handlers[PART_TYPE_SINKING_DUST] = update_sinking_dust_particle;
    effect_handlers[PART_TYPE_STREAK] = update_streak_particle;
    effect_handlers[PART_TYPE_SPIRALING] = update_spiraling_particle;
    effect_handlers[PART_TYPE_SPARK] = update_spark_particle;
    effect_handlers[PART_TYPE_GROWING] = update_growing_particle;
    effect_handlers[PART_TYPE_DRIFTING_GLOW] = update_drifting_glow_particle;
    effect_handlers[PART_TYPE_HALO] = update_halo_particle;
    effect_handlers[PART_TYPE_STICKING_SPARK] = update_sticking_spark_particle;
    effect_handlers[PART_TYPE_GLOW_ON_MOBY] = update_glow_on_moby_particle;
    effect_handlers[PART_TYPE_FADING] = update_fading_particle;
    effect_handlers[PART_TYPE_SMALL_CLOUD] = update_small_cloud_particle;
    effect_handlers[PART_TYPE_ANIMATED_GLOW_ON_MOBY] = update_animated_glow_on_moby_particle;
    effect_handlers[PART_TYPE_STRING] = update_string_particle;
    effect_handlers[PART_TYPE_PULLED_STREAK] = update_pulled_streak_particle;
    effect_handlers[PART_TYPE_MOBY_HEAT] = update_moby_heat_particle;
    effect_handlers[PART_TYPE_TIMED] = update_timed_particle;
    effect_handlers[PART_TYPE_BUBBLE] = update_bubble_particle;
    effect_handlers[PART_TYPE_DROP] = update_drop_particle;
    effect_handlers[PART_TYPE_PULSING] = update_pulsing_particle;
    effect_handlers[PART_TYPE_PULSE_AT_PLACE] = update_pulse_at_place_particle;
    effect_handlers[PART_TYPE_SLOWING] = update_slowing_particle;
    effect_handlers[PART_TYPE_ANIMATED_ON_MOBY] = update_animated_particle_on_moby;
    effect_handlers[PART_TYPE_FIRE_BREATH] = update_fire_breath_particle;
    effect_handlers[PART_TYPE_NUMBER] = update_number_particle;
    effect_handlers[PART_TYPE_LIGHT_FIRE_BREATH] = update_light_fire_breath_particle;
    effect_handlers[PART_TYPE_RISING_CLOUD] = update_rising_cloud_particle;
    effect_handlers[PART_TYPE_CLOUD] = update_cloud_particle;
    effect_handlers[PART_TYPE_RIPPLE] = update_ripple_particle;
    effect_handlers[PART_TYPE_SPLASH] = update_splash_particle;
    effect_handlers[PART_TYPE_GRAY_SMOKE] = update_gray_smoke_particle;
    effect_handlers[PART_TYPE_TUMBLING] = update_tumbling_particle;
    effect_handlers[PART_TYPE_BEAM_SHOT] = update_beam_shot_particle;
    effect_handlers[PART_TYPE_CHIP] = update_chip_particle;
    effect_handlers[PART_TYPE_PUFF] = update_puff_particle;
    effect_handlers[PART_TYPE_TWEEN] = update_tween_particle;
    effect_handlers[PART_TYPE_FLARE] = update_flare_particle;
    effect_handlers[PART_TYPE_PATH_FIRE] = update_path_fire_particle;
    effect_handlers[PART_TYPE_JOINT_TAIL] = update_joint_tail_particle;
    effect_handlers[PART_TYPE_POOL_BUBBLE] = update_pool_bubble_particle;
    effect_handlers[PART_TYPE_POOL_BUBBLES] = update_pool_bubbles_particle;
    effect_handlers[PART_TYPE_GROUND_FIRE] = update_ground_fire_particle;
    effect_handlers[PART_TYPE_TIMED_SPRITE] = update_timed_sprite_particle;
    effect_handlers[PART_TYPE_FADING_GLOW] = update_fading_glow_particle;
    effect_handlers[PART_TYPE_ANIMATED_GLOW_ON_JOINT] = update_animated_glow_on_joint_particle;
    effect_handlers[PART_TYPE_DOT] = update_dot_particle;
    effect_handlers[PART_TYPE_TIMED_COPY] = update_expire_only_particle_type63;
    effect_handlers[PART_TYPE_EMBER] = update_ember_particle;
    effect_handlers[PART_TYPE_WHITE_SPARK] = update_white_spark_particle;
    effect_handlers[PART_TYPE_SPLAT] = update_splat_particle;
    effect_handlers[PART_TYPE_ORBIT_TRAIL] = update_orbit_trail_particle;
    effect_handlers[PART_TYPE_JOINT_RAY] = update_joint_ray_particle;
    effect_handlers[PART_TYPE_FLICKER] = update_flicker_particle;
    effect_handlers[PART_TYPE_FOOTPRINT] = update_footprint_particle;
    effect_handlers[PART_TYPE_THREE_PHASE_PULLED] = update_three_phase_pulled_particle;
    effect_handlers[PART_TYPE_MORPH_SPARK] = update_morph_spark_particle;
    effect_handlers[PART_TYPE_WEATHER] = update_weather_particle;
    effect_handlers[PART_TYPE_SPARK_ON_MOBY] = update_spark_on_moby_particle;
    effect_handlers[PART_TYPE_DUST] = update_dust_particle;
    effect_handlers[PART_TYPE_TIMED_FADING] = update_timed_fading_particle;
    effect_handlers[PART_TYPE_FAINT_SMOKE] = update_faint_smoke_particle;
    effect_handlers[PART_TYPE_GLOW_AROUND_MOBY] = update_glow_around_moby_particle;
    effect_handlers[PART_TYPE_BEAM_GLOW] = update_beam_glow_particle;
    effect_handlers[PART_TYPE_JET_TRAIL] = update_jet_trail_particle;
}
#define RAIN_AREA 512.0f /* rain is only in this part of the map, in x and y */
#define SPLASH_LIFE (scale_ticks(27))
#define SPLASH_PICTURES 9

extern f32 g_frame_time_sq SDATA(g_frame_time_sq);
extern Vec4 particle_drift MACRO_ADDR;
typedef struct {
    f32 value;
} ParticleClearance;
extern ParticleClearance particle_clearance MACRO_ADDR;
extern f32 particle_min_ground MACRO_ADDR;


/* Type 0: a drop of rain that falls with the wind until it is in the ground. Its lower end is tested when that comes
   over another square of the height map, its upper end in every frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/effects/00268900.c, FUN_L00_00268d48. */
void update_falling_particle(FallingParticle *part) {
    Vec4 step;
    Vec4 place;
    Vec4 place2;
    Vec4 *vel = &part->vel;
    f32 ground = vel->f[3];
    s32 cell_x;
    s32 cell_y;

    if (part->pos.f[2] < ground || part->pos.f[0] < 0.0f || part->pos.f[1] < 0.0f || RAIN_AREA < part->pos.f[0] ||
        RAIN_AREA < part->pos.f[1])
        goto die;

    cell_x = part->tip.f[0];
    cell_y = part->tip.f[1];
    FastVecAdd(&step, vel, &particle_drift);
    FastVecAdd(&part->tip, &part->tip, &step);
    FastVecAdd(&part->pos, &part->pos, &step);
    if (part->timer != 2) {
        if (cell_x != (s32)part->tip.f[0] || cell_y != (s32)part->tip.f[1]) {
            place.q = part->tip.q;
            if (ground_height_at(&place) < particle_min_ground) {
                ground = particle_min_ground;
            } else {
                place2.q = part->tip.q;
                ground = ground_height_at(&place2);
            }
            if (part->tip.f[2] < ground) {
                /* KEPT: one call for all the ways to die */
            die:
                KillPart(part);
                return;
            }
        }
    }
    vel->f[2] -= (g_frame_time_sq) * 9.8f;
    vel->f[3] = ground + particle_clearance.value;
}

extern int truncate_float_to_s32(float);

extern unsigned char *part_type_textures[]; /* for each PartType the ids of its textures */

/* Type 1: the splash of a drop of rain. It moves `pos` up by 0.1. */
void spawn_ground_splash_particle(char *pos, int alpha) {
    Particle *part = (Particle *)create_part(PART_TYPE_GROUND_SPLASH);
    if (part != 0) {
        ((float *)pos)[2] = ((float *)pos)[2] + 0.1f;
        qcopy(&part->pos, pos);
        part->color = (alpha << 24) | 0x907070;
        part->draw_range = truncate_float_to_s32(2.0f) + 64;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->texture = part_type_textures[PART_TYPE_GROUND_SPLASH][0];
        part->size = 31500.002f;
        part->spin = 160;
        part->timer = SPLASH_LIFE;
        *(int *)part->data = alpha;
    }
}

/* Type 1: fades out and shows 9 pictures one after the other. */
void update_ground_splash_particle(char *m) {
    Particle *part = (Particle *)m;
    int alpha = part->timer * *(int *)part->data / SPLASH_LIFE;
    int life;
    part->color = (part->color & PART_RGB) | (alpha << 24);
    if (FastDecTimer(&part->timer)) {
        KillPart(m);
    } else {
        life = SPLASH_LIFE;
        part->texture =
            part_type_textures[PART_TYPE_GROUND_SPLASH][(life - part->timer) * SPLASH_PICTURES / SPLASH_LIFE];
    }
}
