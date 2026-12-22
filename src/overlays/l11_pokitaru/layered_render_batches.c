/* The green water on the island of Pokitaru (level 11): pools on terraces, where Puffoids live, and the falls from one
   to the next. It is not the sea and not the water of the sewers below. Two mobys that nobody sees draw it:
   MOBY_CLASS_LAYERED_SCROLL_EFFECT_1903 one pool, MOBY_CLASS_DISTANCE_FADED_EFFECT_1919 the pools and falls beside it.

   Each is a mesh of triangle strips, drawn two to six times over itself with a texture that moves: the colour of the
   water, two pictures that move against each other (one makes it brighter, one darker; only near the camera), and
   three more that shine. A strip has rows in four tables: number of vertices, places, texture coordinates and colours.
   How far each texture has moved is a pair of numbers for x and y, in textures.

   The functions that they use are in other files: emit_level11_layered_effect_batches_with_pair_offset in
   ship_flight_and_oil_tanker.c, the others in src/overlays/shared/scoutbot_and_paratrooper.c, which Batalia (level 8)
   uses for its own effect.
   Starts at 0x0031EFC0 (was vendor_0031EFC0.c). */
#include "common.h"
#include "structs/moby.h"
#include "include_asm.h"
#include "game/render/draw.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/scoutbot_and_paratrooper.h"
#include "asm_functions/level_08.h"
#include "data/level_11.h"
#include "structs/camera.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/render/vuchain.h"
#include "overlays/l11_pokitaru/ship_flight_and_oil_tanker.h"
#include "structs/gs_packet.h"

/* Effect textures of the water */
enum PoolTexture {
    WATER_TEXTURE_RIPPLES = 41,
    WATER_TEXTURE_SHINE_1 = 42,
    WATER_TEXTURE_SHINE_2 = 43,
    WATER_TEXTURE_COLOUR = 44
};

/* How strong each picture is, 128 is 1 */
extern int layered_effect_texture_2c_fixed_alpha SDATA(layered_effect_texture_2c_fixed_alpha);
extern int layered_effect_texture_2a_pair_zero_fixed_alpha SDATA(layered_effect_texture_2a_pair_zero_fixed_alpha);
extern int layered_effect_texture_2b_fixed_alpha SDATA(layered_effect_texture_2b_fixed_alpha);
extern int layered_effect_texture_29_fixed_alpha_scale MACRO_ADDR;
extern int layered_effect_texture_2a_pair_one_fixed_alpha MACRO_ADDR;
extern int l11_layered_effect_texture_29_distance_fade_alpha MACRO_ADDR;

/* Draws the one pool: a draw callback of green_pool_update. */
void draw_level11_layered_effect_batches(void) {
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    font_queue_vu_state();
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_COLOUR));
    VU1_addGSregister(GS_REG_ALPHA, (long)layered_effect_texture_2c_fixed_alpha << 32 | GS_BLEND_MIX);
    emit_level11_layered_effect_batches_with_pair_offset(0);
    if (*(unsigned char *)&l11_layered_effect_texture_29_distance_fade_alpha != 0) {
        VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_RIPPLES));
        VU1_addGSregister(GS_REG_ALPHA, (long)((layered_effect_texture_29_fixed_alpha_scale *
                                                *(unsigned char *)&l11_layered_effect_texture_29_distance_fade_alpha) >>
                                               8)
                                                << 32 |
                                            GS_BLEND_ADD_FIXED);
        emit_level11_layered_effect_batches_with_pair_offset(1);
        VU1_addGSregister(GS_REG_ALPHA, (long)((layered_effect_texture_29_fixed_alpha_scale *
                                                *(unsigned char *)&l11_layered_effect_texture_29_distance_fade_alpha) >>
                                               8)
                                                << 32 |
                                            GS_BLEND_SUBTRACT_FIXED);
        emit_level11_layered_effect_batches_with_pair_offset(2);
    }
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_SHINE_1));
    VU1_addGSregister(GS_REG_ALPHA, (long)layered_effect_texture_2a_pair_zero_fixed_alpha << 32 | GS_BLEND_ADD);
    draw_eight_entry_scrolled_texture_batch(0);
    VU1_addGSregister(GS_REG_ALPHA, (long)layered_effect_texture_2a_pair_one_fixed_alpha << 32 | GS_BLEND_ADD);
    draw_eight_entry_scrolled_texture_batch(1);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_SHINE_2));
    VU1_addGSregister(GS_REG_ALPHA, (long)layered_effect_texture_2b_fixed_alpha << 32 | GS_BLEND_ADD);
    draw_eleven_entry_scrolled_texture_batch(0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

/* How far a texture has moved */
typedef struct TextureScroll {
    f32 x;
    f32 y;
} TextureScroll;

#define SCROLLS 3 /* 0 the colour, 1 and 2 the ripples: 1 swings, 2 moves */
#define SHINE_SCROLLS 2 /* of the texture SHINE_1; SHINE_2 has one */

/* Metres: nothing moves or is drawn while the camera is lower, that is, in the sewers. */
#define SEWERS_TOP_Z 170.0f
#define ABOVE_SEWERS_Z 180.0f

extern int truncate_float_to_s32(float);

extern int layered_effect_half_gray_rgba_tables[];
extern int layered_effect_half_gray_table_entry_counts[];
extern int layered_effect_quarter_gray_rgba_tables[];
extern int layered_effect_quarter_gray_table_entry_counts[];
extern TextureScroll pokitaru_layered_scroll_entries[] MACRO_ADDR;
extern char l11_camera[];
extern TextureScroll pokitaru_layered_uv_scroll[];
extern TextureScroll pokitaru_layered_wobble_phase[] MACRO_ADDR;
extern float pokitaru_layered_scroll_entries_b[] MACRO_ADDR;
extern TextureScroll pokitaru_layered_2b_scroll[] MACRO_ADDR;
extern float layered_effect_pos_y MACRO_ADDR;
extern float layered_effect_position_z MACRO_ADDR;
extern float layered_effect_bounds_radius MACRO_ADDR;
extern int layered_effect_sine_output_pair[];
extern int layered_effect_color_tables_initialized SDATA(layered_effect_color_tables_initialized);
extern float layered_effect_position_x SDATA(layered_effect_position_x);

enum PoolState { WATER_STARTS = 0, WATER_MOVES = 1 };

#define POOL_RIPPLES_FULL 15.0f /* metres from the camera to the middle of the pool: nearer, all of the ripples */
#define POOL_RIPPLES_END 35.0f /* further, they do not change any more, so after a cut of the camera some can stay */

/* The one pool (MOBY_CLASS_LAYERED_SCROLL_EFFECT_1903): colours its meshes once, moves the textures and has the pool
   drawn while the camera can see it. The first time it writes the colour of each vertex, a light green, and halves its
   alpha; this must not be done twice, so a flag remembers it. */
void green_pool_update(Moby *moby) {
    int i;
    float bounds[4];
    float to_camera[4];
    float distance;
    CameraSystem *camera;

    switch (moby->state) {
        case WATER_STARTS:
            if (layered_effect_color_tables_initialized == 0) {
                scale_rgba_tables(&pokitaru_layered_mesh_colors, 4, &pokitaru_layered_mesh_vertex_counts, 0.7f, 1.0f,
                                  0.9f, 0.5f, 1);
                scale_rgba_tables(layered_effect_half_gray_rgba_tables, 11, layered_effect_half_gray_table_entry_counts,
                                  0.5f, 0.5f, 0.5f, 1.0f, 1);
                scale_rgba_tables(layered_effect_quarter_gray_rgba_tables, 8,
                                  layered_effect_quarter_gray_table_entry_counts, 0.25f, 0.25f, 0.25f, 0.7f, 1);
                layered_effect_color_tables_initialized = 1;
            }
            moby->state = WATER_MOVES;
            for (i = 0; i < SCROLLS; i++) {
                pokitaru_layered_uv_scroll[i].x = 0.0f;
                pokitaru_layered_uv_scroll[i].y = 0.0f;
                pokitaru_layered_wobble_phase[0].x = 0.0f;
                pokitaru_layered_wobble_phase[0].y = 0.0f;
            }
            for (i = 0; i < SHINE_SCROLLS; i++) {
                pokitaru_layered_scroll_entries[i].x = 0.0f;
                pokitaru_layered_scroll_entries_b[i * 2] = i * 0.4f;
            }
            for (i = 0; i < 1; i++) {
                pokitaru_layered_2b_scroll[i].x = 0.0f;
                pokitaru_layered_2b_scroll[i].y = i * 0.4f;
            }
            break;
        case WATER_MOVES:
            camera = (CameraSystem *)l11_camera;
            if (camera->pos.f[2] < SEWERS_TOP_Z)
                break;
            bounds[0] = layered_effect_position_x;
            bounds[1] = layered_effect_pos_y;
            bounds[2] = layered_effect_position_z;
            bounds[3] = layered_effect_bounds_radius;
            if (FastBSphereCheck((char *)bounds, 1000.0f) < 0)
                break;
            if (!(camera->pos.f[2] > ABOVE_SEWERS_Z))
                break;
            to_camera[0] = layered_effect_position_x;
            to_camera[1] = layered_effect_pos_y;
            to_camera[2] = layered_effect_position_z;
            to_camera[3] = 1.0f;
            FastVecSub(to_camera, &camera->pos, to_camera);
            distance = FastVecLength(to_camera);
            if (distance <= POOL_RIPPLES_END) {
                advance_scroll_offsets(0);
                advance_wrapped_sine_pair(layered_effect_sine_output_pair, 0.52f, 0.62f, 0.06f,
                                          pokitaru_layered_wobble_phase);
                advance_scroll_offsets(2);
                if (distance < POOL_RIPPLES_FULL) {
                    *(unsigned char *)&l11_layered_effect_texture_29_distance_fade_alpha = 255;
                } else if (distance < POOL_RIPPLES_END) {
                    *(char *)&l11_layered_effect_texture_29_distance_fade_alpha = truncate_float_to_s32(
                        (1.0f - (distance - POOL_RIPPLES_FULL) / (POOL_RIPPLES_END - POOL_RIPPLES_FULL)) * 255.0f);
                } else {
                    *(char *)&l11_layered_effect_texture_29_distance_fade_alpha = 0;
                }
            }
            /* Twice, so scroll 0 moves twice as fast as its rate says; scroll 1 moves once. */
            advance_scroll_entry(0);
            advance_scroll_entry(0);
            advance_scroll_entry(1);
            AddDrawCallback(draw_level11_layered_effect_batches, moby);
            break;
    }
}

extern char l11_distance_faded_effect_uv_offsets[];
extern int render_batch_pair_sources[];
extern int distance_faded_effect_batch_vertex_counts[];
extern int render_batch_triplet_sources[];
extern int distance_faded_effect_batch_color_tables[];

/* Draws all strips of the pools and falls, with the texture that is set moved by scroll `scroll`. */
void emit_render_batches_with_pair_offset(int scroll) {
    int i;
    for (i = 0; i < 17; i++) {
        add_uv_scroll_offset(pokitaru_faded_scrolled_uvs, render_batch_pair_sources[i],
                             distance_faded_effect_batch_vertex_counts[i],
                             l11_distance_faded_effect_uv_offsets + scroll * 8);
        draw_env_overlay_mesh(distance_faded_effect_batch_vertex_counts[i], render_batch_triplet_sources[i],
                              distance_faded_effect_batch_color_tables[i], pokitaru_faded_scrolled_uvs, 1);
    }
}

extern int oil_tanker_render_batch_pair_sources[];
extern int oil_tanker_render_batch_vertex_counts[];
extern int oil_tanker_render_batch_triplet_sources[];
extern int oil_tanker_render_batch_color_tables[];
extern TextureScroll pokitaru_faded_scroll_entries[] MACRO_ADDR;

/* As emit_render_batches_with_pair_offset, with the meshes for the first shining picture (these tables have nothing to
   do with the oil tankers). */
void emit_oil_tanker_render_batches_with_pair_offset(int scroll) {
    int i;
    for (i = 0; i < 9; i++) {
        add_uv_scroll_offset(pokitaru_faded_scrolled_uvs, oil_tanker_render_batch_pair_sources[i],
                             oil_tanker_render_batch_vertex_counts[i], &pokitaru_faded_scroll_entries[scroll]);
        draw_env_overlay_mesh(oil_tanker_render_batch_vertex_counts[i], oil_tanker_render_batch_triplet_sources[i],
                              oil_tanker_render_batch_color_tables[i], pokitaru_faded_scrolled_uvs, 1);
    }
}

extern int distance_faded_effect_fade_alpha MACRO_ADDR;
extern int distance_faded_effect_texture_29_fixed_alpha_scale MACRO_ADDR;
extern int distance_faded_effect_texture_2a_pair_one_fixed_alpha MACRO_ADDR;
extern int distance_faded_effect_texture_2c_fixed_alpha_gp SDATA(distance_faded_effect_texture_2c_fixed_alpha_gp);
extern int distance_faded_effect_texture_2a_pair_zero_fixed_alpha_gp
    SDATA(distance_faded_effect_texture_2a_pair_zero_fixed_alpha_gp);
extern int distance_faded_effect_texture_2b_fixed_alpha_gp SDATA(distance_faded_effect_texture_2b_fixed_alpha_gp);

/* Of MOBY_CLASS_DISTANCE_FADED_EFFECT_1919 */
typedef struct PoolFallsVars {
    s32 cuboids[3]; /* 0x00 where the camera sees the colour of the water: 46 to 48, round the terraces */
} PoolFallsVars;

/* Draws the other pools and the falls. Only the first shining picture is always drawn; the others are left out when the
   camera is outside of the three cuboids and not higher than 255, where it cannot see the water well (assumed). */
void draw_level11_distance_faded_effect_batches(Moby *m) {
    PoolFallsVars *vars = (PoolFallsVars *)m->pvars;
    int inside = 0;
    char *camera;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    font_queue_vu_state();
    camera = l11_camera;
    if (((CameraSystem *)camera)->pos.f[2] > 255.0f ||
        is_point_in_cuboid(&((CameraSystem *)camera)->pos, vars->cuboids[0]) ||
        is_point_in_cuboid(&((CameraSystem *)camera)->pos, vars->cuboids[1]) ||
        is_point_in_cuboid(&((CameraSystem *)camera)->pos, vars->cuboids[2])) {
        inside = 1;
    }
    if (inside) {
        VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_COLOUR));
        VU1_addGSregister(GS_REG_ALPHA, ((long)distance_faded_effect_texture_2c_fixed_alpha_gp << 32) | GS_BLEND_MIX);
        emit_render_batches_with_pair_offset(0);
    }
    if (*(unsigned char *)&distance_faded_effect_fade_alpha != 0 && inside) {
        VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_RIPPLES));
        VU1_addGSregister(GS_REG_ALPHA, ((long)((distance_faded_effect_texture_29_fixed_alpha_scale *
                                                 *(unsigned char *)&distance_faded_effect_fade_alpha) >>
                                                8)
                                         << 32) |
                                            GS_BLEND_ADD_FIXED);
        emit_render_batches_with_pair_offset(1);
        VU1_addGSregister(GS_REG_ALPHA, ((long)((distance_faded_effect_texture_29_fixed_alpha_scale *
                                                 *(unsigned char *)&distance_faded_effect_fade_alpha) >>
                                                8)
                                         << 32) |
                                            GS_BLEND_SUBTRACT_FIXED);
        emit_render_batches_with_pair_offset(2);
    }
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_SHINE_1));
    VU1_addGSregister(GS_REG_ALPHA,
                      ((long)distance_faded_effect_texture_2a_pair_zero_fixed_alpha_gp << 32) | GS_BLEND_ADD);
    emit_oil_tanker_render_batches_with_pair_offset(0);
    VU1_addGSregister(GS_REG_ALPHA, ((long)distance_faded_effect_texture_2a_pair_one_fixed_alpha << 32) | GS_BLEND_ADD);
    emit_oil_tanker_render_batches_with_pair_offset(1);
    if (inside) {
        VU1_addGSregister(GS_REG_TEX0, GetEffectTex(WATER_TEXTURE_SHINE_2));
        VU1_addGSregister(GS_REG_ALPHA, ((long)distance_faded_effect_texture_2b_fixed_alpha_gp << 32) | GS_BLEND_ADD);
        queue_oil_tanker_front_texture_2b_batches(0);
    }
}
extern TextureScroll distance_faded_effect_sine_phases[] MACRO_ADDR;
extern float pokitaru_faded_scroll_entries_b[] MACRO_ADDR;
extern TextureScroll pokitaru_faded_2b_scroll[] MACRO_ADDR;
extern float distance_faded_effect_position_y MACRO_ADDR;
extern float distance_faded_effect_position_z MACRO_ADDR;
extern float distance_faded_effect_bounds_radius MACRO_ADDR;
extern int distance_faded_effect_sine_output_pair[];
extern int distance_faded_effect_color_tables_initialized SDATA(distance_faded_effect_color_tables_initialized);
extern float distance_faded_effect_position_x SDATA(distance_faded_effect_position_x);

#define FALLS_RIPPLES_FULL 80.0f
#define FALLS_RIPPLES_END 100.0f

/* The other pools and the falls (MOBY_CLASS_DISTANCE_FADED_EFFECT_1919): the same as green_pool_update with
   its own meshes and place, but the ripples reach further. */
void green_falls_update(Moby *moby) {
    int i;
    float bounds[4];
    float to_camera[4];
    float distance;
    CameraSystem *camera;

    switch (moby->state) {
        case WATER_STARTS:
            if (distance_faded_effect_color_tables_initialized == 0) {
                scale_rgba_tables(distance_faded_effect_batch_color_tables, 17,
                                  distance_faded_effect_batch_vertex_counts, 0.7f, 1.0f, 0.9f, 0.5f, 1);
                scale_rgba_tables(oil_tanker_front_texture_2b_batch_color_tables, 5,
                                  oil_tanker_front_texture_2b_batch_vertex_counts, 0.5f, 0.5f, 0.5f, 1.0f, 1);
                scale_rgba_tables(oil_tanker_render_batch_color_tables, 9, oil_tanker_render_batch_vertex_counts, 0.25f,
                                  0.25f, 0.25f, 0.7f, 1);
                distance_faded_effect_color_tables_initialized = 1;
            }
            moby->state = WATER_MOVES;
            for (i = 0; i < SCROLLS; i++) {
                ((TextureScroll *)l11_distance_faded_effect_uv_offsets)[i].x = 0.0f;
                ((TextureScroll *)l11_distance_faded_effect_uv_offsets)[i].y = 0.0f;
                distance_faded_effect_sine_phases[0].x = 0.0f;
                distance_faded_effect_sine_phases[0].y = 0.0f;
            }
            for (i = 0; i < SHINE_SCROLLS; i++) {
                pokitaru_faded_scroll_entries[i].x = 0.0f;
                pokitaru_faded_scroll_entries_b[i * 2] = i * 0.4f;
            }
            for (i = 0; i < 1; i++) {
                pokitaru_faded_2b_scroll[i].x = 0.0f;
                pokitaru_faded_2b_scroll[i].y = i * 0.4f;
            }
            break;
        case WATER_MOVES:
            camera = (CameraSystem *)l11_camera;
            if (!(camera->pos.f[2] < SEWERS_TOP_Z)) {
                bounds[0] = distance_faded_effect_position_x;
                bounds[1] = distance_faded_effect_position_y;
                bounds[2] = distance_faded_effect_position_z;
                bounds[3] = distance_faded_effect_bounds_radius;
                if (FastBSphereCheck((char *)bounds, 1000.0f) >= 0) {
                    if (camera->pos.f[2] > ABOVE_SEWERS_Z) {
                        to_camera[0] = distance_faded_effect_position_x;
                        to_camera[1] = distance_faded_effect_position_y;
                        to_camera[2] = distance_faded_effect_position_z;
                        to_camera[3] = 1.0f;
                        FastVecSub(to_camera, &camera->pos, to_camera);
                        distance = FastVecLength(to_camera);
                        if (distance <= FALLS_RIPPLES_END) {
                            advance_scroll_offsets(0);
                            advance_wrapped_sine_pair(distance_faded_effect_sine_output_pair, 0.52f, 0.62f, 0.06f,
                                                      distance_faded_effect_sine_phases);
                            advance_scroll_offsets(2);
                            if (distance < FALLS_RIPPLES_FULL) {
                                *(unsigned char *)&distance_faded_effect_fade_alpha = 255;
                            } else if (distance < FALLS_RIPPLES_END) {
                                *(char *)&distance_faded_effect_fade_alpha =
                                    truncate_float_to_s32((1.0f - (distance - FALLS_RIPPLES_FULL) /
                                                                      (FALLS_RIPPLES_END - FALLS_RIPPLES_FULL)) *
                                                          255.0f);
                            } else {
                                *(char *)&distance_faded_effect_fade_alpha = 0;
                            }
                        }
                        advance_scroll_entry(0);
                        advance_scroll_entry(0);
                        advance_scroll_entry(1);
                        AddDrawCallback((void (*)(void))draw_level11_distance_faded_effect_batches, moby);
                    }
                }
            }
            break;
    }
}
