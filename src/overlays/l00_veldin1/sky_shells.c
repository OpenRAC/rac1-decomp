/* The sky of the levels and what single levels add to their cutscenes. Every level has a copy of this code: both
   functions ask for the level number and then do the part of that level.
   Starts at 0x0023E300 (was initonce_0023E300.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/shared/sky_particles.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "game/render/draw.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "game/system/space.h"
#include "overlays/l00_veldin1/sky_particles.h"
#include "structs/cutscene.h"
#include "structs/gs_packet.h"

extern int g_current_level_index MACRO_ADDR;
extern int depth_buffer_address MACRO_ADDR;

/* KEPT: one function under two names, or the compiler joins the cases of Hoven and Kalebo III. */
extern void hoven_draw_sky(void) __asm__("func_L00_0028B8F8");
extern void kalebo3_draw_sky(void) __asm__("func_L00_0028B8F8");

/* Draws the sky: each level has its own function for its shells, stars and clouds. Then it sets the depth and alpha
   tests for what is drawn after the sky. */
void draw_level_sky(void) {
    SetupSkyGifPaging();
    switch (g_current_level_index) {
        case LEVEL_VELDIN1:
            draw_sky_shells_with_particles_and_rotating_shell();
            break;
        case LEVEL_NOVALIS:
            update_sky_shells_animated();
            break;
        case LEVEL_ARIDIA:
            draw_four_sky_shells_with_animated_particles();
            break;
        case LEVEL_KERWAN:
            sky_shells_rotate_two();
            break;
        case LEVEL_EUDORA:
            draw_sky_shells_with_fast_and_slow_rotation();
            break;
        case LEVEL_RILGAR:
            draw_sky_shells_with_particles_and_modulo_50000_rotation();
            break;
        case LEVEL_BLARG:
            draw_three_sky_shells_with_three_particle_types();
            break;
        case LEVEL_UMBRIS:
            draw_three_sky_shells_with_particles_and_modulo_50000_rotation();
            break;
        case LEVEL_BATALIA:
            draw_sky_shells_with_modulo_40000_rotation();
            break;
        case LEVEL_GASPAR:
            draw_sky_shells_with_modulo_25000_rotation();
            break;
        case LEVEL_ORXON:
            draw_sky_shells_with_scaled_phase_rotation();
            break;
        case LEVEL_POKITARU:
            draw_sky_shells_with_slow_medium_and_fast_rotation();
            break;
        case LEVEL_HOVEN:
            hoven_draw_sky();
            break;
        case LEVEL_GEMLIK:
            draw_three_sky_shells_with_particles();
            break;
        case LEVEL_OLTANIS:
            SkyShellsRotatePair();
            break;
        case LEVEL_QUARTU:
            draw_two_sky_shells_with_particles();
            break;
        case LEVEL_KALEBO3:
            kalebo3_draw_sky();
            break;
        case LEVEL_FLEET:
            render_three_shell_particle_sky();
            break;
        case LEVEL_VELDIN2:
            draw_seven_sky_shells_with_modulo_40000_and_60000_rotation();
            break;
        case 19: /* no level of the game has this number */
            SkyShellsEntryUpdate();
            break;
        default:
            update_sky_shells_static();
            break;
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}

extern void spawn_growing_particle(void *, void *, int, int, int, float);

extern float g_frame_time MACRO_ADDR;
extern CutsceneState cutscene_state;

/* Adds effects to the actors of a cutscene, by level: mirror shine for the ships of Veldin and Umbris, smoke from two
   points of a Kerwan actor, sparks and glow on Oltanis, zone light on Quartu. For the Sonic Summoner of Aridia it sets
   moby flag 0x800, whose use is not known here.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l00/unclassified_0023d968.c, FUN_L00_0023e268. */
void apply_level_specific_cutscene_moby_effects(void) {
    Moby *sparkler;
    Moby *summoner;
    Moby *smoker;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    f32 yaw;
    f32 pitch;
    s32 life_min;
    f32 pos[4];
    f32 velocity[4];

    if (g_current_level_index == LEVEL_VELDIN1) {
        for (i = 0; i < cutscene_state.moby_count; i++) {
            if (cutscene_state.mobys[i]->oclass == MOBY_CLASS_VELDIN_SHIP) {
                AddDrawCallback((void *)render_environment_mapped_object, (void *)cutscene_state.mobys[i]);
            }
        }
    }
    if (g_current_level_index == LEVEL_ARIDIA) {
        for (j = 0; j < cutscene_state.moby_count; j++) {
            summoner = cutscene_state.mobys[j];
            if (summoner->oclass == MOBY_CLASS_SONIC_SUMMONER) {
                summoner->flags |= 0x800;
            }
        }
    }
    if (g_current_level_index == LEVEL_KERWAN && cutscene_state.scene == 5 && scale_ticks(900) < cutscene_state.frame &&
        cutscene_state.frame < scale_ticks(1100)) {
        smoker = cutscene_state.mobys[3];
        if (smoker != 0) {
            for (n = 0; n < 4; n++) {
                clear_u64_value(velocity);
                moby_point_position(smoker, n % 2, pos);
                yaw = random_angle_radians();
                pitch = random_angle_radians();
                BuildSphericalOffset(velocity, random_float_between(g_frame_time * 0.7f, g_frame_time * 2.2f), yaw,
                                     pitch);
                life_min = scale_ticks(12);
                spawn_growing_particle(pos, velocity, 0x80808080, 0x808080,
                                       random_int_between(life_min, scale_ticks(35)), 147000.0f);
            }
        }
    }
    if (g_current_level_index == LEVEL_UMBRIS && cutscene_state.scene == 4 && cutscene_state.mobys[4] != 0 &&
        cutscene_state.mobys[4]->oclass == MOBY_CLASS_HERO_SHIP_RED) {
        AddDrawCallback((void *)render_environment_mapped_object, (void *)cutscene_state.mobys[4]);
    }
    if (g_current_level_index == LEVEL_OLTANIS && cutscene_state.scene == 0) {
        sparkler = cutscene_state.mobys[1];
        if (sparkler != 0 && (u32)(cutscene_state.frame - 28) < 6) {
            emit_moby_particle_pairs(sparkler);
            AddDrawCallback((void *)glow_quads_draw, (void *)sparkler);
        }
    }
    if (g_current_level_index == LEVEL_QUARTU && (u32)(cutscene_state.scene - 3) < 2) {
        for (k = 0; k < cutscene_state.moby_count; k++) {
            apply_env_zone_lighting(cutscene_state.mobys[k]);
        }
    }
}
