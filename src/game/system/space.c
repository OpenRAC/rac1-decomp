/*
 * The ship of the hero and its flight from one level to the next. DoSpaceTransition is the whole way: the texts and
 * films of the story, then the flight, which goes on until service_level_archive_load (loaders.c) has the next
 * level and the memory card is done. The scenes in which the hero gets in and out play in the level
 * (update_resident_gameplay_state). Drawing: the trails, the flames, the light on the ground, the planet and its
 * name, and the glass of the ship with the world mirrored in it. See docs/game/system.md.
 *
 * space.cpp in the original source; text 0x22F128-0x233FF8. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/data/game_system_space.h"
#include "structs/voice.h"
#include "structs/menu.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/vector.h"
#include "structs/misc.h"
#include "structs/memcard.h"
#include "core/sound/989snd.h"
#include "core/startup/permcb.h"
#include "game/render/draw.h"
#include "game/render/framebuf.h"
#include "game/system/initonce.h"
#include "game/system/memcard.h"
#include "game/system/pad.h"
#include "game/audio/sound.h"
#include "game/render/vuchain.h"
#include "structs/disc.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "game/system/loaders.h"
#include "game/moby/mobyutil.h"
#include "enums/level.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/system/stub.h"
#include "game/audio/music.h"
#include "game/render/partupd.h"
#include "core/gs/put_draw_env.h"
#include "core/cdvd/callbacks.h"
#include "game/render/skyfunc.h"
#include "game/ui/pause.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/gs/def_load_image.h"
#include "game/ui/menu.h"
#include "core/gs/load_image.h"
#include "core/gs/dma_and_sync_v.h"
#include "game/movie/movie.h"
#include "core/storage/wad.h"
#include "game/render/lights.h"
#include "core/libc/printf_rand.h"
#include "game/gameplay/camera.h"
#include "enums/cheat.h"
#include "structs/draw.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/display.h"
#include "structs/hero.h"
#include "structs/level_memory.h"
#include "structs/music.h"
#include "structs/pad.h"
#include "structs/path.h"
#include "structs/space_flight.h"
#include "structs/view.h"
#include "structs/world_quad.h"
#include "structs/level_file.h"

extern char voice_pool[];

extern int render_sequence NOT_SDA;

extern int current_vu_chain MACRO_ADDR;

extern s32 g_current_level_index SDATA(g_current_level_index);

extern int g_hero_moby NOT_SDA;

extern unsigned char resident_class_slot_by_id[] NOT_SDA;

extern char camera_position[];

extern CutsceneState render_sequence_b __asm__("D_0018CC20");
extern float view_tan_half_fov;
extern unsigned char gCheats[] MACRO_ADDR;

/* Puts the camera where it is in this frame of the flight. Returns 1 when the next frame is another shot.
   KEPT: render_sequence_b is declared so that its address is loaded in two steps, as the game does it here. */
unsigned char update_flight_camera(void) {
    CutsceneState *sequence = &render_sequence_b;
    char *key = (char *)sequence->camera_path + sequence->camera_frame * sizeof(CutsceneCameraKey);
    unsigned char cut = ((CutsceneCameraKey *)key)->cut;
    float *rot = ((CutsceneCameraKey *)key)->rot;
    float *pos;
    CameraSystem *camera;
    float m[16];

    view_tan_half_fov = rot[3];
    UpdateViewContext();
    pos = (float *)camera_position;
    qcopy(pos, key);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixX(m, m, ((CutsceneCameraKey *)key)->rot[0]);
    sceVu0RotMatrixY(m, m, rot[1]);
    sceVu0RotMatrixZ(m, m, rot[2]);
    camera = (CameraSystem *)CAMERA_FROM(pos, pos, to_view);
    camera->matrix[0].f[0] = -m[8];
    camera->matrix[1].f[0] = -m[0];
    camera->matrix[2].f[0] = m[4];
    camera->matrix[0].f[1] = -m[9];
    camera->matrix[1].f[1] = -m[1];
    camera->matrix[2].f[1] = m[5];
    camera->matrix[0].f[2] = -m[10];
    camera->matrix[1].f[2] = -m[2];
    camera->matrix[2].f[2] = m[6];
    if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
        FastVecCross(CAMERA_FROM(pos, pos, matrix[1]), CAMERA_FROM(pos, pos, matrix[2]),
                     CAMERA_FROM(pos, pos, matrix[0]));
    }
    return cut;
}

extern char unit_quad_texture_coordinates[];

extern int g_game_mode MACRO_ADDR;

extern SpaceFlight level_render_state;
extern float light_flare_corner_offsets[][4][4];

/* Draws a patch of light under a ship, when that is on the screen: a flat quad with corners of its own for each ship.
   In the scenes of the ship it lies on the ground below, and it goes dark as the ship flies away. */
void draw_light_flare(Moby *moby) {
    float center[4];
    WorldQuad q;
    float unused_center[4];
    int alpha;
    float z;
    int i;

    alpha = 0;
    scale_vector(center, moby, 1.0f / 1024.0f);
    if (bsphere_check_alpha(center, &alpha, 32.0f) < 0) {
        return;
    }
    if (g_game_mode == GAME_MODE_SPACE && level_render_state.stage == SPACE_FLIGHT_LEAVES &&
        level_render_state.timer > scale_game_frame_count(150)) {
        alpha -= (level_render_state.timer - scale_game_frame_count(150)) * 4;
        if (alpha <= 0) {
            return;
        }
    }
    q.tex0 = GetEffectTex(EFFECT_TEXTURE_LIGHT);
    q.tex1 = GS_TEX1_SMOOTH;
    q.alpha = GS_BLEND_FIXED(128) | GS_BLEND_MIX;
    q.clamp = 0;
    FastMemCopy(q.uv, unit_quad_texture_coordinates, 32);
    FastVecScale(unused_center, moby, 1.0f / 1024.0f);
    z = moby->pos.z + 0.1f;
    if (g_game_mode == GAME_MODE_SPACE) {
        z = probe_ground_height(&moby->pos, 0, 0.5f) + 0.1f;
    }
    for (i = 0; i < 4; i++) {
        float *corner;

        q.color[i] = ((alpha >> 1) << 24) | 0x808080;
        corner = q.corner[i];
        transform_vector_by_basis(corner, light_flare_corner_offsets[level_render_state.ship_model][i],
                                  &moby->rot_row0);
        FastVecAdd(corner, corner, &moby->pos);
        corner[2] = z;
    }
    draw_world_quad_packet(&q, 0, 0);
}

/* KEPT: the original has five more nops after this function. */
__asm__(".section .text\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_0022F498);

extern int space_load_level MACRO_ADDR;
extern int frame_drawing_stops_m __asm__("D_0015F6FC") MACRO_ADDR;
extern int space_load_pending SDATA(space_load_pending);

/* Starts the flight to a level. */
void request_space_load(int level) {
    space_load_level = level;
    space_load_pending = 1;
    frame_drawing_stops_m = 1;
}

LINKER_REMNANT("asm/remnants/text", func_0022F4C0);

extern f32 resident_effect_quad_uvs[4][2] NOT_SDA;
extern QuadCorner resident_effect_quad_offsets[8] NOT_SDA;
extern QuadCorner resident_effect_quad_offsets_variant1[2] NOT_SDA;
extern QuadCorner resident_effect_quad_offsets_variant2[2] NOT_SDA;
extern QuadCorner resident_effect_quad_corners[10] NOT_SDA;
extern int resident_effect_quad_counts[4] SDATA(resident_effect_quad_counts);

void FastVecScale_f(float, void *, void *) __asm__("func_001F9C30");

long GetEffectTex_l(int) __asm__("func_001F4868");

/* What the flames of a ship have in space: how bright they are, and how much they flicker (draw_ship_flames) */
#define FLAMES_BRIGHTNESS 50
#define FLAMES_FLICKER 10

/* Draws the flames of a ship, some quads for each engine. Moby.command is how bright they are, and Moby.save_id how
   much that changes from frame to frame.
   Adapted from Lombyte's project (GPL-3.0): src/gameplay/fun_0022e1b0.c, FUN_0022e1b0. */
void DrawResidentEffectQuads(struct Moby *moby) {
    CornerQuad quad;
    QuadCorner pos;
    QuadCorner *flames;
    int flame, point, corner;

    flames = resident_effect_quad_offsets;
    if (level_render_state.ship_model == 1)
        flames = resident_effect_quad_offsets_variant1;
    else if (level_render_state.ship_model == 2)
        flames = resident_effect_quad_offsets_variant2;
    quad.tex0 = GetEffectTex_l(5);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.clamp = 0;
    for (point = 0; point < 4; point++) {
        quad.uv[point][0] = resident_effect_quad_uvs[point][0];
        quad.uv[point][1] = resident_effect_quad_uvs[point][1];
    }
    FastVecScale_f(1.0f / 1024.0f, &pos, moby);
    for (flame = 0; flame < resident_effect_quad_counts[level_render_state.ship_model]; flame++) {
        int brightness = moby->command;
        unsigned int color;
        float size;
        if (*(short *)&moby->save_id)
            brightness += random_integer_below(*(short *)&moby->save_id);
        size = IntToFloat(brightness) * (flames[flame].f[3] / 40.0f);
        color = (brightness << 24) | 0x2058B0;
        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE)
            color = (brightness << 24) | 0x308000;
        for (corner = 0; corner < 4; corner++) {
            quad.color[corner] = color;
            FastVecScale_f(size, &quad.corner[corner], &resident_effect_quad_corners[corner]);
            FastVecAdd(&quad.corner[corner], &quad.corner[corner], &flames[flame]);
            transform_vector_by_basis(&quad.corner[corner], &quad.corner[corner], &level_render_state.ship->rot_row0);
            FastVecAdd(&quad.corner[corner], &quad.corner[corner], &pos);
        }
        draw_world_quad_packet(&quad, 0, 0);
    }
}

extern float warp_texture_coordinates[4][2];
extern unsigned int trail_color_new[][2] __asm__("D_001D9DC0");
extern unsigned int trail_color_old[][2] __asm__("D_001D9DC4");
extern float warp_trail_widths[4] SDATA(warp_trail_widths);

/* Point n of the trail of an engine. */
static __inline__ Vec4 *trail_point(int engine, int n) {
    return &level_render_state.trail[engine][n];
}

/* Draws the trails of the two engines: for each piece a quad that lies flat and one that stands up. They get darker
   and narrower toward the end. */
void draw_ship_engine_trails(int unused) {
    WorldQuad q;
    struct {
        Vec4 across[4];
        Vec4 side[4];
    } workspace;
    int vertex, uv;
    int ring_index;
    Vec4 *secondary_current;
    Vec4 *primary_current;
    Vec4 *secondary_next;
    Vec4 *primary_next;
    Vec4 *primary_after_next;
    QuadCorner *position_first;
    QuadCorner *position_second;
    Vec4 *normal_second;

    if (g_game_mode == GAME_MODE_SPACE && level_render_state.stage == SPACE_FLIGHT_IN_SPACE) {
        q.tex0 = GetEffectTex_l(0);
    } else {
        q.tex0 = GetEffectTex_l(19);
    }
    q.tex1 = GS_TEX1_SMOOTH;
    q.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    q.clamp = 0;
    {
        float *src;
        float *dst1;
        float *dst;
        src = &warp_texture_coordinates[0][0];
        dst1 = &q.uv[0][1];
        dst = &q.uv[0][0];
        uv = 3;
        do {
            dst[0] = src[0];
            dst1[0] = src[1];
            src += 2;
            dst += 2;
            dst1 += 2;
        } while (--uv >= 0);
    }
    {
        int segment;
        for (segment = 0; segment < level_render_state.trail_count - 1; segment++) {
            ring_index =
                (level_render_state.trail_newest - segment + SPACE_TRAIL_POINTS - 1) & (SPACE_TRAIL_POINTS - 1);
            secondary_current = &level_render_state.trail[1][ring_index];
            primary_current = &level_render_state.trail[0][ring_index];
            secondary_next = &level_render_state.trail[1][(ring_index + 1) & (SPACE_TRAIL_POINTS - 1)];
            {
                int engine;
                primary_next = &level_render_state.trail[0][(ring_index + 1) & (SPACE_TRAIL_POINTS - 1)];
                primary_after_next = &level_render_state.trail[0][(ring_index + 2) & (SPACE_TRAIL_POINTS - 1)];
                for (engine = 0; engine < 2; engine++) {
                    FastVecSub(&workspace.across[0], secondary_current, primary_current);
                    FastVecSub(&workspace.across[1], primary_current, secondary_current);
                    FastVecSub(&workspace.across[2], secondary_next, primary_next);
                    FastVecSub(&workspace.across[3], primary_next, secondary_next);
                    FastVecSub(&workspace.side[1],
                               (Vec4 *)((engine * sizeof(level_render_state.trail[0])) + (u32)primary_next),
                               (Vec4 *)((engine * sizeof(level_render_state.trail[0])) + (u32)primary_current));
                    FastVecSub(&workspace.side[3],
                               (Vec4 *)((engine * sizeof(level_render_state.trail[0])) + (u32)primary_after_next),
                               (Vec4 *)((engine * sizeof(level_render_state.trail[0])) + (u32)primary_next));
                    if (segment == 0)
                        qcopy(&workspace.side[3], &workspace.side[1]);
                    FastVecCross(&workspace.side[0], &workspace.across[0], &workspace.side[1]);
                    FastVecCross(&workspace.side[1], &workspace.across[1], &workspace.side[1]);
                    FastVecCross(&workspace.side[2], &workspace.across[2], &workspace.side[3]);
                    FastVecCross(&workspace.side[3], &workspace.across[3], &workspace.side[3]);
                    {
                        position_first = (QuadCorner *)&q.corner[0];
                        vertex = 0;
                        for (; vertex < 4; vertex++) {
                            int step;
                            int age;
                            float t;
                            step = vertex >> 1;
                            age = step;
                            age--;
                            t = IntToFloat(segment - age) * (1.0f / SPACE_TRAIL_POINTS);
                            q.color[vertex] = FastTweenColor(trail_color_new[level_render_state.ship_model][0],
                                                             trail_color_old[level_render_state.ship_model][0], t);
                            t = 1.0f - t * t;
                            fast_vec_normalize(position_first, &workspace.side[vertex],
                                               t * warp_trail_widths[level_render_state.ship_model]);
                            FastVecAdd(position_first, position_first,
                                       trail_point(engine, (ring_index + step) & (SPACE_TRAIL_POINTS - 1)));
                            position_first++;
                        }
                    }
                    {
                        draw_world_quad_packet(&q, 0, 0);
                        normal_second = &workspace.across[0];
                        vertex = 0;
                        for (position_second = (QuadCorner *)&q.corner[0]; vertex < 4; vertex++) {
                            int step;
                            int age;
                            float t;
                            step = vertex >> 1;
                            age = step;
                            age--;
                            t = IntToFloat(segment - age) * (1.0f / SPACE_TRAIL_POINTS);
                            fast_vec_normalize(position_second, normal_second,
                                               (1.0f - t * t) * warp_trail_widths[level_render_state.ship_model]);
                            FastVecAdd(position_second, position_second,
                                       trail_point(engine, (ring_index + step) & (SPACE_TRAIL_POINTS - 1)));
                            normal_second++;
                            position_second++;
                        }
                    }
                    draw_world_quad_packet(&q, 0, 0);
                }
            }
        }
    }
}

extern long resident_quad_texture MACRO_ADDR;
extern float resident_quad_scale_by_level[];
extern float resident_quad_base_positions[][4];
extern Vec4 resident_quad_pos SDATA(resident_quad_pos);
extern int g_current_level_index_m __asm__("D_0015EE84") MACRO_ADDR;

/* Draws the planet that the ship flies to. */
void draw_resident_textured_quad(void) {
    WorldQuad q;
    float scale;
    int corner;

    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(128) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_ALWAYS);
    scale = 1.0f;
    q.clamp = 0;
    q.tex0 = resident_quad_texture;
    q.tex1 = GS_TEX1_SMOOTH;
    q.alpha = GS_BLEND_FIXED(128) | GS_BLEND_MIX;
    FastMemCopy(q.uv, unit_quad_texture_coordinates, 32);
    if ((unsigned)g_current_level_index_m < LEVEL_COUNT)
        scale = resident_quad_scale_by_level[g_current_level_index_m];
    for (corner = 0; corner < 4; corner++) {
        q.color[corner] = 0x80808080;
        FastVecScale(q.corner[corner], resident_quad_base_positions[corner], scale);
        FastVecAdd(q.corner[corner], q.corner[corner], &resident_quad_pos);
    }
    draw_world_quad_packet(&q, 0, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

extern int frame_size;
extern long resident_banner_texture MACRO_ADDR;

/* Draws the name of the planet at the bottom of the screen. */
void draw_resident_textured_banner(int alpha) {
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(128) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_ALWAYS);
    VU1_addGSregister(GS_REG_ALPHA, ((long)0x8000 << 24) | GS_BLEND_MIX);
    DrawTexturedQuad(32, frame_size - 0x58, 0x100, 32, 0, 0, 0x100, 32, (alpha << 24) | 0x808080,
                     resident_banner_texture);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

/* A part of a scene in the file with the level: where it is after the first 2048 bytes, and how large. */
typedef struct SceneChunk {
    s32 offset;
    s32 size; /* 0 ends the list */
} SceneChunk;

/* The start of the file with everything for the flight. All the s32 are places in it, most from data on. */
typedef struct SpaceArchive {
    s32 textures; /* 0x00 */
    s32 data; /* 0x04 */
    s32 texture_count; /* 0x08 */
    s32 texture_rows; /* 0x0C */
    s32 class_count; /* 0x10 */
    s32 classes; /* 0x14 */
    s32 class_texture_count; /* 0x18 */
    s32 class_textures; /* 0x1C */
    s32 particle_count; /* 0x20 */
    s32 particles; /* 0x24 */
    s32 point_count; /* 0x28 */
    s32 points; /* 0x2C */
    s32 class_texture_data; /* 0x30 */
    s32 particle_data; /* 0x34 */
    s32 material_data; /* 0x38 */
    s32 particle_rows; /* 0x3C */
    s32 special_image; /* 0x40 in the memory of the GS */
    s32 special_palette; /* 0x44 */
    s32 sky; /* 0x48 */
    s32 planet_textures; /* 0x4C a list: a picture for each level, then the names of the levels for each language */
    s32 scenes[5]; /* 0x50 */
    s32 sounds; /* 0x64 */
} SpaceArchive;

/* The colours of the trail for each ship, at the new and at the old end: alpha, blue, green, red. */

#define SCENE_CHUNKS 70
#define SEQUENCE_CLEARED 448 /* the part of a CutsceneState that starts from 0 */
#define SPACE_TAN_HALF_FOV 0.63f

/* KEPT: the plain name is declared as an int for its address. */
#define SEQUENCE (*(CutsceneState *)&render_sequence)
/* The level shows no ship: Ratchet has none yet. */
#define HAS_NO_SHIP(level) \
    ((level) == LEVEL_VELDIN1 || ((level) == LEVEL_NOVALIS && level_available[LEVEL_KERWAN] == 0))
extern u8 voice_pool_voices[] MACRO_ADDR;
extern u32 sound_bank_handle MACRO_ADDR;
extern short level_archive_load_stage_gp SDATA(D_0015EF48); /* level_archive_load_state.stage */
extern LevelArchiveLoad level_archive_load_state MACRO_ADDR;
extern f32 gFade MACRO_ADDR;
extern f32 sky_shell_base_rot_z MACRO_ADDR;
extern u8 sky_shell_translation[] MACRO_ADDR;
extern s32 planet_start_pos_gp SDATA(D_001605E0);
extern s32 planet_pos_gp SDATA(D_001605F0);
extern s32 planet_step_gp SDATA(D_00160600);
extern s32 render_sequence_slots[];
extern ViewParams view_context;
extern LevelMemory level_resource_buffers;
extern TrailColors warp_trail_colors[] NOT_SDA;
extern VecQuad level_render_motion_vectors_by_mode[] NOT_SDA;
extern f32 level_render_depth_by_mode[] NOT_SDA;
extern f32 cam_mode_min_fov[] NOT_SDA;
extern u8 level_available[20] NOT_SDA;

/* Puts a moby on the first frame of an animation, with no blend from the old one. */
static inline void set_moby_sequence(Moby *moby, int seq) {
    moby->seq = seq;
    moby->next_seq = seq;
    moby->frame = 0;
    moby->next_frame = 0;
}

/* One frame of the flight through space. It plays cutscenes, each in parts of 96 frames: four of the way in any order,
   over and over until the files of the level are read, and then the arrival. The sky moves past the ship. */
void update_flight_in_space(void) {
    Vec4 pos;
    Vec4 next_pos;
    Vec4 left_engine[4];
    Vec4 right_engine[4];
    Moby *moby;
    Moby *old_moby;
    s32 more;
    MobyClass *pclass;
    SpaceArchive *archive;
    u8 *data;
    SceneChunk *packed;
    s32 old_index;
    s32 chunk;
    s32 offset;
    u8 *frames;
    s32 *frame_at;
    s32 *next_frame_at;
    s32 half;
    s32 n;
    s32 m;
    s32 newest;
    s32 next_frame_data;
    s32 frame_data;
    s32 camera_frame;
    u8 *places;
    s32 frame;
    s32 next_frame;
    f32 blend;
    f32 slowdown;
    s32 i;

    noop_callback_i();
    gFade -= 0.25f;
    SEQUENCE.camera_frame++;
    SEQUENCE.frame++;
    if (gFade < 0.0f) {
        gFade = 0.0f;
    }
    if (SEQUENCE.frame == 1 && g_current_level_index_m != LEVEL_VELDIN1 &&
        (g_current_level_index_m != LEVEL_NOVALIS || level_available[LEVEL_KERWAN] != 0)) {
        snd_hold_command_batches();
        snd_play_sound_vol_pan_pmpb(sound_bank_handle, level_render_state.scene, 1024, 0, 0, 0, 0, voice_pool_voices);
        snd_release_command_batches();
        snd_FlushSoundCommands();
    }
    if (SEQUENCE.frame >= SEQUENCE.length) {
        for (old_index = 0; old_index < SEQUENCE.moby_count; old_index++) {
            old_moby = SEQUENCE.mobys[old_index];
            if (old_moby != 0) {
                old_moby->pclass->seq_count--;
                old_moby->pclass->seqs[old_moby->pclass->seq_count] = 0;
                DeleteMoby(old_moby);
            }
        }
        if (g_current_level_index_m != LEVEL_VELDIN1 &&
            (g_current_level_index_m != LEVEL_NOVALIS || level_available[LEVEL_KERWAN] != 0) &&
            level_archive_load_stage_gp < 3) {
            level_render_state.scenes_done = 0;
        }
        if (level_render_state.scenes_done < 2) {
            if (level_render_state.scenes_done == 0) {
                more = (rand() >> 16) % 3 + 1;
                level_render_state.scene = (level_render_state.scene + more) & 3;
            } else {
                level_render_state.scene = SPACE_SCENE_ARRIVES;
            }
            level_render_state.trail_newest = 0;
            level_render_state.trail_count = 0;
            level_render_state.scenes_done++;
            qcopy(&planet_pos_gp, &planet_start_pos_gp);
            FastMemSet(&SEQUENCE, 0, SEQUENCE_CLEARED);
            SEQUENCE.memory = level_resource_buffers.draw_lists[0] + current_vu_chain;
            SEQUENCE.memory2 = level_resource_buffers.draw_lists[1] + current_vu_chain;
            archive = (SpaceArchive *)level_resource_buffers.assets;
            data = (u8 *)archive + archive->data;
            packed = (SceneChunk *)(data + archive->scenes[level_render_state.scene]);
            for (chunk = 0; chunk < SCENE_CHUNKS && packed->size != 0; chunk++, packed++) {
                offset = packed->offset + 2048;
                SEQUENCE.packed_chunks[chunk] = (s32)(data + archive->scenes[level_render_state.scene]) + offset;
            }
            parse_space_scene_chunk(0);
        } else {
            if (level_archive_load_state.busy != 0) {
                level_archive_load_state.busy = 0;
            }
            frame_drawing_stops_m = 1;
            return;
        }
    } else if (SEQUENCE.camera_frame >= SCENE_CHUNK_FRAMES) {
        parse_space_scene_chunk(++SEQUENCE.chunk);
    }
    update_flight_camera();
    if (view_context.tan_half_fov < cam_mode_min_fov[level_render_state.scene]) {
        view_context.tan_half_fov = cam_mode_min_fov[level_render_state.scene];
    }
    UpdateViewContext();
    slowdown = 1.0f;
    if (level_render_state.scene == SPACE_SCENE_ARRIVES) {
        slowdown = (f32)(SEQUENCE.length - SEQUENCE.frame) / (f32)SEQUENCE.length;
        FastVecScale(&pos, &planet_step_gp, slowdown);
        FastVecAdd(&planet_pos_gp, &planet_pos_gp, &pos);
    }
    FastVecScale(sky_shell_translation, &level_render_motion_vectors_by_mode[level_render_state.scene],
                 (f32)(SEQUENCE.frame - scale_game_frame_count(120)) * 20.0f * slowdown);
    sky_shell_base_rot_z = level_render_depth_by_mode[level_render_state.scene];
    for (i = 0; i < SEQUENCE.moby_count; i++) {
        moby = (((Moby **)render_sequence_slots))[i];
        for (half = 0; half < 2; half++) {
            camera_frame = SEQUENCE.camera_frame;
            frame = camera_frame >> 1;
            next_frame = frame + 1;
            pclass = moby->pclass;
            frames = (u8 *)pclass->seqs[pclass->seq_count - 1] + 28;
            frame_at = (s32 *)(frames + frame * 4);
            next_frame_at = (s32 *)(frames + next_frame * 4);
            frame_data = *frame_at + 16;
            next_frame_data = *next_frame_at + 16;
            blend = IntToFloat(camera_frame & 1) * 0.5f + (f32)half * 0.25f;
            moby->anim_time = blend;
            places = moby->pvars;
            FastVecScale(&pos, places + frame * 16, 1.0f - blend);
            FastVecScale(&next_pos, places + next_frame * 16, moby->anim_time);
            FastVecAdd(&moby->pos, &pos, &next_pos);
            set_moby_sequence(moby, 2);
            update_moby_animation_state(moby);
            FastMemCopy((char *)moby->cur_frame_data + 16, (void *)frame_data, 32);
            FastMemCopy((char *)moby->next_frame_data + 16, (void *)next_frame_data, 32);
            moby->lod_dist = 255;
            moby->draw_dist = 511;
            moby->bounds_frame = 255;
            refresh_moby_spatial_bounds(moby);
            moby->seq = moby->pclass->seq_count - 1;
            moby->next_seq = moby->pclass->seq_count - 1;
            get_moby_joint_matrix_in_level(moby, 1, &left_engine);
            get_moby_joint_matrix_in_level(moby, 2, &right_engine);
            level_render_state.trail_newest = (level_render_state.trail_newest + 1) & (SPACE_TRAIL_POINTS - 1);
            if (level_render_state.trail_count < SPACE_TRAIL_POINTS) {
                level_render_state.trail_count++;
            }
            newest = level_render_state.trail_newest;
            qcopy(&level_render_state.trail[0][newest], &left_engine[3]);
            qcopy(&level_render_state.trail[1][newest], &right_engine[3]);
            if (level_render_state.scene == SPACE_SCENE_ARRIVES) {
                if (g_current_level_index_m == LEVEL_VELDIN1 ||
                    (g_current_level_index_m == LEVEL_NOVALIS && level_available[LEVEL_KERWAN] == 0)) {
                    moby->flags |= MOBY_HIDDEN;
                    level_render_state.trail_count = 0;
                }
                if (SEQUENCE.frame > SEQUENCE.length - 56) {
                    moby->scale = moby->pclass->scale * ((f32)(SEQUENCE.length - SEQUENCE.frame) * (1.0f / 56.0f));
                    for (n = 0; n < 3; n++) {
                        warp_trail_colors[n].newest = (warp_trail_colors[n].newest & 0xFFFFFF) |
                                                      ((render_sequence_b.length - SEQUENCE.frame) << 24);
                    }
                } else {
                    for (m = 0; m < 3; m++) {
                        warp_trail_colors[m].newest = (warp_trail_colors[m].newest & 0xFFFFFF) | 0x38000000;
                    }
                }
            }
        }
    }
    noop_callback_h();
}

extern s32 g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern MemoryCardState memory_card_state_r __asm__("D_0013D390");
extern u8 level_available_base[];
extern s32 game_frame_counter MACRO_ADDR;
extern s32 loaded_vu1_program_gp SDATA(D_0015F704);
extern s32 render_sequence_time[];

extern s64 GetEffectTex_r(s32) __asm__("func_001F4868");

extern s32 truncate_float_to_s32(f32);

extern void draw_rotated_sprite_v(f32, f32, f32, f32, s32, s32, s64, f32) __asm__("func_00200E38");

extern void draw_ship_engine_trails(s32);
extern void draw_resident_textured_quad();
extern void draw_resident_textured_banner(s32);
extern void render_environment_mapped_object_r(s32) __asm__("func_00233AB8");

extern ScreenExtent g_screen_extent_r __asm__("D_0013E600");

/* Draws one frame of the flight: the sky, the planet, the ship with its trail, and the name of the planet. While
   the memory card is at work there is a sign for it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/textbin/render_level_frame.c,
   render_level_frame. */
void render_level_frame(void) {
    f32 angle;
    f32 screen_y;
    f32 quad_extent;
    s32 banner_alpha;
    f32 tan_half_fov;
    ScreenExtent *screen;
    s64 texture;
    clear_large_picture();
    update_camera_view_matrices();
    free_moby_blend_slots();
    ResetGsRegisters();
    tan_half_fov = view_context.tan_half_fov;
    loaded_vu1_program_gp = VU_PROGRAM_NONE;
    if (tan_half_fov < SPACE_TAN_HALF_FOV) {
        view_context.tan_half_fov = SPACE_TAN_HALF_FOV;
    }
    UpdateViewContext();
    update_camera_view_matrices();
    draw_sky_shells();
    view_context.tan_half_fov = tan_half_fov;
    UpdateViewContext();
    update_camera_view_matrices();
    if (level_render_state.scene == SPACE_SCENE_ARRIVES) {
        SetupGifPaging(1);
        draw_resident_textured_quad();
        DoGifPaging();
    }
    DrawMobys();
    append_dma_tag(CHAIN_PART_DONE(CHAIN_MOBYS));
    SetupGifPaging(1);
    if ((g_current_level_index_r != LEVEL_VELDIN1) &&
        ((g_current_level_index_r != LEVEL_NOVALIS) || (level_available_base[0] != 0))) {
        draw_ship_engine_trails(render_sequence_slots[0]);
    }
    if ((level_render_state.scene == SPACE_SCENE_ARRIVES) && (render_sequence_time[0] >= 61)) {
        banner_alpha = (render_sequence_time[0] - 60) * 2;
        if (banner_alpha >= 129) {
            banner_alpha = 128;
        }
        draw_resident_textured_banner(banner_alpha);
    }
    if ((g_current_level_index_r != LEVEL_VELDIN1) &&
        ((g_current_level_index_r != LEVEL_NOVALIS) || (level_available_base[0] != 0))) {
        render_environment_mapped_object_r(render_sequence_slots[0]);
    }
    if ((memory_card_state_r.state > CARD_IDLE) || (memory_card_state_r.job >= 0)) {
        VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_ALWAYS);
        quad_extent = 272.0f;
        texture = GetEffectTex_r(2);
        screen = &g_screen_extent_r;
        DrawTexturedQuad(44, screen->height - 96, 64, 64, 0, 0, 64, 64, 0x80808080, texture);
        screen_y = (f32)((screen->height - 64) * 16);
        angle = ((game_frame_counter % 55) * (-DEG(360))) / 55.0f;
        draw_rotated_sprite_v(1216.0f, screen_y, quad_extent, 272.0f, 64, 64, GetEffectTex_r(3), angle);
    }
    DoGifPaging();
    if (gFade > 0.0f) {
        if (gFade > 1.0f) {
            gFade = 1.0f;
        }
        emit_rgba_draw_packet(0, 0, 0, truncate_float_to_s32(gFade * 128.0f));
    }
    VU1_syncChain(CHAIN_MOBYS);
    PatchMobyGifs();
}

extern float spark_spawn_points_by_variant[][6][4];
extern float g_frame_time MACRO_ADDR;

/* Leaves six clouds of dust under the engines of a ship. They go up or down with `z`.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/rendering/effects/fun_0022f5b0.c, FUN_0022f5b0. */
void spawn_engine_dust(Moby *moby, float z) {
    float vel[4];
    float vel2[4];
    float pos[4];
    int i;
    int ticks;
    int ticks2;
    int ticks3;

    for (i = 0; i < 6; i++) {
        vel[0] = random_float_between(-g_frame_time, g_frame_time);
        vel[1] = random_float_between(-g_frame_time, g_frame_time);
        vel[2] = z + random_float_between(g_frame_time * -0.25f, g_frame_time * 0.25f);
        vel[3] = 0.4f;
        qcopy(vel2, vel);
        vel2[3] = 0.6f;
        qcopy(pos, spark_spawn_points_by_variant[level_render_state.ship_model][i]);
        transform_vector_by_basis(pos, pos, &moby->rot_row0);
        FastVecAdd(pos, pos, &moby->pos);
        ticks = scale_game_frame_count(4);
        ticks2 = scale_game_frame_count(4);
        ticks3 = scale_game_frame_count(4);
        PartType02Spawn(pos, vel, vel2, 0x24C0C0C0, 0x14C0C0C0, ticks, ticks2,
                        ticks3 + random_integer_below(scale_game_frame_count(4)), -1);
    }
}

extern s32 pad0_pressed_s[] __asm__("D_0013CBE4");
extern u8 item_available_s[] __asm__("D_0013D5C8");
extern Hero g_hero_s __asm__("D_0013F450");
extern u8 hero_hidden_s[] __asm__("D_001414F5");
extern struct MusicStreamState cd_read_state_s __asm__("D_001517D0");
extern f32 frame_scale_s __asm__("D_0015EE60") MACRO_ADDR;
extern f32 g_frame_time_s __asm__("D_0015EE6C") MACRO_ADDR;
extern f32 g_frame_time_sq_s __asm__("D_0015EE70") MACRO_ADDR;
extern s32 pal_mode_s __asm__("D_0015EE80") MACRO_ADDR;
extern f32 gFade_s __asm__("D_0015F53C") MACRO_ADDR;
extern f32 white_fade_level_s __asm__("D_0015F540") MACRO_ADDR;
extern s16 space_load_pending_s __asm__("D_0015F690");
extern s32 g_game_mode_s __asm__("D_0015F6E8") MACRO_ADDR;
extern s32 frame_drawing_stops_s[1] __asm__("D_0015F6FC") MACRO_ADDR;
extern Moby *moby_instance_end_s __asm__("D_0016001C") MACRO_ADDR;
extern LevelCuboid *resident_cuboids_s __asm__("D_00160134") MACRO_ADDR;
extern s16 resident_duration_base SDATA(D_00160610);
extern CameraSystem gCamera_s __asm__("D_00187040");
extern CutsceneState render_sequence_s __asm__("D_0018CC20");
extern f32 view_tan_half_fov_s[4] __asm__("D_0018CEB0");
extern LevelPath *space_flight_paths_s[] __asm__("D_001CC730");
extern s32 menu_system_s __asm__("D_001D5F70") NOT_SDA;
extern Vec4 engine_places_s[][2] __asm__("D_001D9D40");
extern Vec4 space_ship_ratchet_places_s[] __asm__("D_001DA010");
extern Vec4 space_ship_clank_places_s[] __asm__("D_001DA040");
extern u8 resident_effect_entry[] __asm__("func_0022F4C0");

extern void sceVu0UnitMatrix_s(void *) __asm__("func_00125358");
extern void sceVu0RotMatrixX_s(void *, void *, f32) __asm__("func_001254A0");
extern void sceVu0RotMatrixY_s(void *, void *, f32) __asm__("func_00125548");
extern void sceVu0RotMatrixZ_s(void *, void *, f32) __asm__("func_001253F8");

extern void noop_callback_e_s(Moby *) __asm__("func_001E9790");

extern void AddDrawCallback_s(void *, Moby *) __asm__("func_001F49B0");

extern f32 vec_distance_xy_s(void *, void *, void *) __asm__("func_001F9D48");

extern Moby *CreateMoby_s(s32) __asm__("func_0020D348");
extern void DeleteMoby_s(Moby *) __asm__("func_0020D678");
extern void update_moby_animation_state_s(Moby *) __asm__("func_0020D6D0");

extern void refresh_moby_spatial_bounds_s(Moby *) __asm__("func_0020ED48");

extern void update_moby_shadow_range_s(Moby *) __asm__("func_00214550");
extern f32 ApproachWithVelocity_s(f32 *, f32 *, f32, f32, f32, f32) __asm__("func_00214D88");
extern void sample_camera_path_s(LevelPath *, s32, void *, void *, s32, f32) __asm__("func_00215CA8");
extern void continue_audio_stream_if_ready_s(void) __asm__("func_00216960");
extern void update_audio_stream_until_idle(s32);

extern void update_flight_in_space_s(void) __asm__("func_0022FDC0");
extern void spawn_engine_dust_s(Moby *, f32) __asm__("func_002308C8");
extern void draw_light_flare_s() __asm__("func_0022F258");
extern void draw_ship_engine_trails_s() __asm__("func_0022F738");
extern void render_environment_mapped_object_s() __asm__("func_00233AB8");

/* KEPT: draws the flames. The game takes the address of the linker's leftover before it. */
#define DRAW_FLAMES (resident_effect_entry + 8)

#define SKIP_BUTTONS (PAD_TRIANGLE | PAD_CROSS | PAD_CIRCLE) /* 0x70 */
#define FADE_TO_WHITE_STEP 0.025f

/* The colour of a light on the ship: grey. The purple one gets half of the red, or none. */
#define GREY(n) ((n) | ((n) << 8) | ((n) << 16))
#define BLINK(frame) ((s32)(FastCos(IntToFloat(((frame) & 63) - 32) * DEG(5.625f)) * 80.0f) + 120)

/* The ship of the hero, from the moment the hero gets in on one level until it lands on the next. While it leaves, it
   flies along a path with both of them in it. The two scenes can be skipped.
   Adapted from Lombyte's project (GPL-3.0): src/gameplay/update_resident_gameplay_state.c. */
void update_resident_gameplay_state(void) {
    Vec4 vec[4];
    s32 cut;
    s32 chunk_frames;
    s32 skip;
    s32 i;
    s32 m;
    Moby *moby;
    Moby *other;
    Moby *old_moby;
    s32 old_index;
    s32 frames_in_chunk;
    Moby *ship;
    s32 n;
    f32 accel;
    CutsceneCameraKey *key;
    f32 *key_rot;
    u8 *places;
    s32 frame;
    LevelPath *path;
    f32 angle;
    f32 maximum_turn;
    f32 turn_scale;
    f32 blend;

    level_render_state.timer++;
    switch (level_render_state.stage) {
        case SPACE_FLIGHT_BOARDS:
        case SPACE_FLIGHT_LANDS:
            noop_callback_i();
            update_visible_resident_objects();
            run_sound_updaters();
            noop_callback_g();
            UpdateParts();
            gFade_s -= 0.125f;
            render_sequence_s.camera_frame++;
            render_sequence_s.frame++;
            if (gFade_s < 0.0f) {
                gFade_s = 0.0f;
            }
            chunk_frames = pal_mode_s ? 80 : SCENE_CHUNK_FRAMES;
            skip = level_render_state.skip;
            if ((pad0_pressed_s[0] & SKIP_BUTTONS) && scale_game_frame_count(30) < render_sequence_s.frame &&
                gFade_s == 0.0f) {
                if (level_render_state.stage == SPACE_FLIGHT_BOARDS &&
                    render_sequence_s.frame <
                        scale_game_frame_count(((s32 *)&resident_duration_base)[level_render_state.ship_model] - 30)) {
                    skip = 1;
                }
                if (level_render_state.stage == SPACE_FLIGHT_LANDS &&
                    render_sequence_s.frame < render_sequence_s.length - scale_game_frame_count(30)) {
                    skip = 1;
                }
            }
            if (skip) {
                if (cd_read_state_s.secondary.state != STREAM_STOPPING &&
                    cd_read_state_s.secondary.state != STREAM_ENDED) {
                    cd_read_state_s.secondary.state = STREAM_STOP;
                }
                if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                    render_sequence_s.frame =
                        scale_game_frame_count(((s32 *)&resident_duration_base)[level_render_state.ship_model]);
                    render_sequence_s.chunk = render_sequence_s.frame / chunk_frames;
                    parse_space_scene_chunk(render_sequence_s.chunk);
                    render_sequence_s.camera_frame = render_sequence_s.frame % chunk_frames;
                    if (level_render_state.skip) {
                        level_render_state.skip = 0;
                    } else {
                        FadeToBlack(4);
                    }
                    gFade_s = 1.0f;
                } else {
                    render_sequence_s.frame = render_sequence_s.length;
                }
            }
            if (render_sequence_s.frame >= render_sequence_s.length) {
                if (cd_read_state_s.secondary.state != STREAM_STOPPING &&
                    cd_read_state_s.secondary.state != STREAM_ENDED) {
                    cd_read_state_s.secondary.state = STREAM_STOP;
                }
                select_level_vu_chain();
                view_tan_half_fov_s[0] = SPACE_TAN_HALF_FOV;
                UpdateViewContext();
                /* BUG: deletes the O2 Mask once for each actor. */
                for (old_index = 0; old_index < render_sequence_s.moby_count; old_index++) {
                    old_moby = render_sequence_s.mobys[old_index];
                    if (old_moby != 0) {
                        old_moby->pclass->seq_count--;
                        old_moby->pclass->seqs[old_moby->pclass->seq_count] = 0;
                        DeleteMoby_s(old_moby);
                    }
                    if (level_render_state.mask != 0) {
                        DeleteMoby_s(level_render_state.mask);
                    }
                }
                level_render_state.ship->flags &= ~MOBY_HIDDEN;
                for (other = moby_instance_end_s; other->state != MOBY_LIST_END; other++) {
                    if (!(other->state & MOBY_GONE) &&
                        (other->oclass == MOBY_CLASS_MINE_74 || other->oclass == MOBY_CLASS_DECOY)) {
                        other->flags &= ~MOBY_HIDDEN_BY_SCENE;
                    }
                }
                if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                    open_pause_menu(MENU_OPEN);
                    menu_system_s = MENU_OPEN_PLANETS;
                    frame_drawing_stops_s[0] = 1;
                    return;
                }
                g_game_mode_s = GAME_MODE_PLAY;
                music_Unpause();
                frame_drawing_stops_s[0] = 1;
                hero_hidden_s[0] = 0;
                noop_callback_j();
                if (level_render_state.keeps_hero_place != 0) {
                    noop_callback_d();
                    return;
                }
                noop_callback_k(&level_render_state.hero_pos, &level_render_state.hero_rot, 0, 1);
                return;
            }
            frames_in_chunk = pal_mode_s ? 80 : SCENE_CHUNK_FRAMES;
            if (render_sequence_s.camera_frame >= frames_in_chunk) {
                parse_space_scene_chunk(++render_sequence_s.chunk);
            }
            key = &render_sequence_s.camera_path[render_sequence_s.camera_frame];
            key_rot = key->rot;
            cut = key->cut;
            view_tan_half_fov_s[0] = key_rot[3];
            UpdateViewContext();
            qcopy(&gCamera_s.pos, key->pos);
            transform_vector_by_basis(&gCamera_s.pos, &gCamera_s.pos, &level_render_state.ship->rot_row0);
            FastVecAdd(&gCamera_s.pos, &gCamera_s.pos, &level_render_state.ship->pos);
            angle = FastAddRots(key_rot[2], level_render_state.ship->rot.z);
            sceVu0UnitMatrix_s(vec);
            sceVu0RotMatrixX_s(vec, vec, key->rot[0]);
            sceVu0RotMatrixY_s(vec, vec, key_rot[1]);
            sceVu0RotMatrixZ_s(vec, vec, angle);
            gCamera_s.matrix[0].f[0] = -vec[2].f[0];
            gCamera_s.matrix[1].f[0] = -vec[0].f[0];
            gCamera_s.matrix[2].f[0] = vec[1].f[0];
            gCamera_s.matrix[0].f[1] = -vec[2].f[1];
            gCamera_s.matrix[1].f[1] = -vec[0].f[1];
            gCamera_s.matrix[2].f[1] = vec[1].f[1];
            gCamera_s.matrix[0].f[2] = -vec[2].f[2];
            gCamera_s.matrix[1].f[2] = -vec[0].f[2];
            gCamera_s.matrix[2].f[2] = vec[1].f[2];
            if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
                FastVecCross(&gCamera_s.matrix[1], &gCamera_s.matrix[2], &gCamera_s.matrix[0]);
            }
            for (i = 0; i < render_sequence_s.moby_count; i++) {
                moby = render_sequence_s.mobys[i];
                frame = render_sequence_s.camera_frame >> 1;
                moby->frame = frame;
                moby->next_frame = frame + 1;
                update_moby_animation_state_s(moby);
                moby->anim_time = IntToFloat(render_sequence_s.camera_frame & 1) * 0.5f;
                if (cut != 0 && (render_sequence_s.camera_frame & 1)) {
                    moby->anim_time = 1.0f;
                }
                places = moby->pvars;
                FastVecScale(&vec[0], places + moby->frame * 16, 1.0f - moby->anim_time);
                FastVecScale(&vec[1], places + moby->next_frame * 16, moby->anim_time);
                FastVecAdd(&moby->pos, &vec[0], &vec[1]);
                transform_vector_by_basis(&moby->pos, &moby->pos, &level_render_state.ship->rot_row0);
                FastVecAdd(&moby->pos, &moby->pos, &level_render_state.ship->pos);
                moby->rot.z = level_render_state.ship->rot.z;
                moby->bounds_frame = 255;
                refresh_moby_spatial_bounds_s(moby);
                if (moby->oclass == MOBY_CLASS_RATCHET) {
                    if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                        if (g_current_level_index_r == LEVEL_ORXON && item_available_s[ITEM_O2_MASK] == 0) {
                            moby->shadow_range = 0;
                        } else if (render_sequence_s.frame <= scale_game_frame_count(62)) {
                            moby->shadow_range = 24;
                        } else {
                            moby->shadow_range = 0;
                        }
                    } else if (scale_game_frame_count(360) < render_sequence_s.frame) {
                        if (g_current_level_index_r == LEVEL_ORXON && item_available_s[ITEM_O2_MASK] == 0) {
                            moby->shadow_range = 0;
                        } else {
                            moby->shadow_range = 24;
                        }
                    } else {
                        moby->shadow_range = 0;
                    }
                } else if (moby->oclass == MOBY_CLASS_CLANK_10) {
                    if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                        if (render_sequence_s.frame <= scale_game_frame_count(350)) {
                            moby->shadow_range = 24;
                        } else {
                            moby->shadow_range = 0;
                        }
                    } else if (render_sequence_s.frame <= scale_game_frame_count(524)) {
                        moby->shadow_range = 0;
                    } else {
                        moby->shadow_range = 24;
                    }
                }
                if (moby->shadow_range != 0) {
                    update_moby_shadow_range_s(moby);
                }
                if (moby->oclass == MOBY_CLASS_CLANK_10) {
                    noop_callback_f(moby);
                }
                if (moby->oclass == MOBY_CLASS_RATCHET) {
                    noop_callback_e_s(moby);
                    if ((g_current_level_index_r == LEVEL_ORXON && item_available_s[ITEM_O2_MASK] != 0) ||
                        g_current_level_index_r == LEVEL_GEMLIK) {
                        if (level_render_state.mask == 0) {
                            level_render_state.mask = CreateMoby_s(MOBY_CLASS_O2_MASK);
                            level_render_state.mask->draw_dist = 64;
                            level_render_state.mask->flags |= 0x800 | MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                            level_render_state.mask->light = moby->light;
                            if (level_render_state.mask->pclass->metal_part_count != 0) {
                                level_render_state.mask->metal_dist = 24;
                            }
                        }
                        noop_callback_m(moby, level_render_state.mask);
                    }
                }
                if ((u16)moby->oclass - 531U < 3 /* the three ships */) {
                    add_draw_callback_after_particles(render_environment_mapped_object_s, moby);
                    AddDrawCallback_s(draw_light_flare_s, moby);
                    if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                        if (render_sequence_s.frame < scale_game_frame_count(360)) {
                            s32 light = BLINK(render_sequence_s.frame);
                            if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                                moby->glow_color = (light >> 1) | (light << 8) | (light << 16);
                            } else {
                                moby->glow_color = GREY(light);
                            }
                        } else if (render_sequence_s.frame < scale_game_frame_count(504)) {
                            s32 light = (s32)(((f32)render_sequence_s.frame - multiply_global_scale(360.0f)) *
                                              (frame_scale_s * 1.25f));
                            if (light >= 256) {
                                light = 255;
                            }
                            if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                                moby->glow_color = (light << 8) | (light << 16);
                            } else {
                                moby->glow_color = GREY(light);
                            }
                            if (scale_game_frame_count(420) < render_sequence_s.frame) {
                                level_render_state.ship->command =
                                    (s32)(((f32)render_sequence_s.frame - multiply_global_scale(420.0f)) *
                                          (frame_scale_s * 1.2f));
                                level_render_state.ship->save_id = 0;
                                AddDrawCallback_s(DRAW_FLAMES, level_render_state.ship);
                            }
                            if (scale_game_frame_count(464) < render_sequence_s.frame) {
                                white_fade_level_s += 0.025f;
                                if (white_fade_level_s > 1.0f) {
                                    white_fade_level_s = 1.0f;
                                }
                            }
                        } else {
                            moby->glow_color = 0xA0A0A0;
                            white_fade_level_s -= 0.025f;
                            if (white_fade_level_s < 0.0f) {
                                white_fade_level_s = 0.0f;
                            }
                        }
                    } else if (render_sequence_s.frame < scale_game_frame_count(240)) {
                        s32 light;
                        if (render_sequence_s.frame < scale_game_frame_count(200)) {
                            spawn_engine_dust_s(moby, g_frame_time_s * -4.0f);
                            spawn_engine_dust_s(moby, g_frame_time_s * -3.0f);
                        }
                        light = BLINK(render_sequence_s.frame);
                        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                            moby->glow_color = (light >> 1) | (light << 8) | (light << 16);
                        } else {
                            moby->glow_color = GREY(light);
                        }
                        moby->command = FLAMES_BRIGHTNESS;
                        moby->save_id = FLAMES_FLICKER;
                        AddDrawCallback_s(DRAW_FLAMES, moby);
                    } else if (render_sequence_s.frame <= scale_game_frame_count(360)) {
                        s32 light;
                        if (render_sequence_s.frame < scale_game_frame_count(300)) {
                            level_render_state.ship->command =
                                (s32)((multiply_global_scale(300.0f) - (f32)render_sequence_s.frame) *
                                      (frame_scale_s * 1.5f));
                            level_render_state.ship->save_id = 0;
                            AddDrawCallback_s(DRAW_FLAMES, level_render_state.ship);
                        }
                        light = (s32)((multiply_global_scale(360.0f) - (f32)render_sequence_s.frame) *
                                      (frame_scale_s * 1.25f));
                        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                            moby->glow_color = (light << 8) | (light << 16);
                        } else {
                            moby->glow_color = GREY(light);
                        }
                    } else {
                        s32 light = BLINK(render_sequence_s.frame);
                        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                            moby->glow_color = (light >> 1) | (light << 8) | (light << 16);
                        } else {
                            moby->glow_color = GREY(light);
                        }
                    }
                }
            }
            sound_update();
            UpdateAllPointLights();
            update_shadow_direction();
            noop_callback_h();
            break;

        case SPACE_FLIGHT_LEAVES:
            noop_callback_i();
            update_visible_resident_objects();
            run_sound_updaters();
            noop_callback_g();
            UpdateParts();
            if (level_render_state.timer == 0) {
                music_Pause(0);
                update_audio_stream_until_idle(0);
                cd_read_state_s.queued_secondary_track = level_render_state.ship_model + 40015;
                FadeToBlack(scale_game_frame_count(12));
                while ((s16)cd_read_state_s.secondary.state != STREAM_READY) {
                    sound_update();
                    sce_gs_sync_v(0);
                }
                continue_audio_stream_if_ready_s();
                level_render_state.ship->seq = 1;
                level_render_state.ship->next_seq = 2;
                level_render_state.ship->anim_time = 0.0f;
                update_moby_animation_state_s(level_render_state.ship);
                level_render_state.ship->lod_dist = 255;
                level_render_state.ship->collision = 0;
                if (level_render_state.path >= 0) {
                    level_render_state.ratchet = CreateMoby_s(MOBY_CLASS_RATCHET);
                    level_render_state.ratchet->draw_dist = 511;
                    level_render_state.ratchet->lod_dist = 255;
                    level_render_state.ratchet->collision = 0;
                    level_render_state.ratchet->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                    level_render_state.ratchet->light = g_hero_s.moby->light;
                    level_render_state.clank = CreateMoby_s(MOBY_CLASS_CLANK_10);
                    level_render_state.clank->draw_dist = 511;
                    level_render_state.clank->lod_dist = 255;
                    level_render_state.clank->collision = 0;
                    level_render_state.clank->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                    level_render_state.clank->light = g_hero_s.moby->light;
                }
                noop_callback_a(&gCamera_s.pos, &gCamera_s.rot, 1, 0, 0);
                level_render_state.camera_blend = 0.0f;
                level_render_state.camera_blend_velocity = 0.0f;
                if (level_render_state.path >= 0) {
                    path = space_flight_paths_s[level_render_state.path];
                    maximum_turn = level_render_state.camera_blend;
                    path->points[0].w = maximum_turn;
                    for (n = 1; n < path->count - 1; n++) {
                        angle = fast_arc_tan(path->points[n].x - path->points[n - 1].x,
                                             path->points[n].y - path->points[n - 1].y);
                        path->points[n].w = FastSubRots(fast_arc_tan(path->points[n + 1].x - path->points[n].x,
                                                                     path->points[n + 1].y - path->points[n].y),
                                                        angle);
                        if (maximum_turn < absolute_float(path->points[n].w)) {
                            maximum_turn = absolute_float(path->points[n].w);
                        }
                    }
                    angle = fast_arc_tan(path->points[path->count - 1].x - path->points[path->count - 2].x,
                                         path->points[path->count - 1].y - path->points[path->count - 2].y);
                    path->points[path->count - 1].w =
                        FastSubRots(fast_arc_tan(path->points[0].x - path->points[path->count - 1].x,
                                                 path->points[0].y - path->points[path->count - 1].y),
                                    angle);
                    turn_scale = DEG(20) / maximum_turn;
                    for (m = 0; m < path->count; m++) {
                        path->points[m].w *= turn_scale;
                    }
                    level_render_state.first_leg = fast_vec_dist(&path->points[0], &path->points[1]);
                    level_render_state.path_progress = 0.0f;
                    level_render_state.speed = 0.0f;
                    level_render_state.trail_newest = 0;
                    level_render_state.trail_count = 0;
                    ship = level_render_state.ship;
                    qcopy(&level_render_state.start_pos, &ship->pos);
                    qcopy(&level_render_state.path_pos, &path->points[0]);
                    qcopy(&level_render_state.start_rot, &ship->rot);
                    level_render_state.path_rot.y = fast_arc_tan(
                        vec_distance_xy_s(&path->points[1], &path->points[0], &level_render_state.start_pos),
                        path->points[0].z - path->points[1].z);
                    level_render_state.path_rot.z =
                        fast_arc_tan(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
                }
            }
            if (level_render_state.camera_from >= 0 && level_render_state.camera_to >= 0) {
                accel = g_frame_time_sq_s * 0.666f;
                ApproachWithVelocity_s(&level_render_state.camera_blend, &level_render_state.camera_blend_velocity,
                                       1.0f, accel, accel, g_frame_time_s * 0.5f);
                lerp_vector(&vec[0], &resident_cuboids_s[level_render_state.camera_from].pos,
                            &resident_cuboids_s[level_render_state.camera_to].pos, level_render_state.camera_blend);
                clear_vector(&vec[1]);
                vec[1].f[1] = FastSubRots(resident_cuboids_s[level_render_state.camera_to].rot.f[1],
                                          resident_cuboids_s[level_render_state.camera_from].rot.f[1]) *
                              level_render_state.camera_blend;
                vec[1].f[1] = FastAddRots(resident_cuboids_s[level_render_state.camera_from].rot.f[1], vec[1].f[1]);
                vec[1].f[2] = FastSubRots(resident_cuboids_s[level_render_state.camera_to].rot.f[2],
                                          resident_cuboids_s[level_render_state.camera_from].rot.f[2]) *
                              level_render_state.camera_blend;
                vec[1].f[2] = FastAddRots(resident_cuboids_s[level_render_state.camera_from].rot.f[2], vec[1].f[2]);
                noop_callback_b(&vec[0]);
                noop_callback_c(&vec[1]);
            }
            if (level_render_state.path >= 0) {
                if (level_render_state.timer < scale_game_frame_count(150)) {
                    blend = (1.0f - FastCos(IntToFloat(level_render_state.timer) *
                                            (DEG(180) / IntToFloat(scale_game_frame_count(120))))) *
                            0.5f;
                    if (level_render_state.timer >= scale_game_frame_count(120)) {
                        blend = 1.0f;
                    }
                    level_render_state.ship->anim_time = blend;
                    lerp_vector(&level_render_state.ship->pos, &level_render_state.start_pos,
                                &level_render_state.path_pos, blend);
                    level_render_state.ship->rot.x = 0.0f;
                    level_render_state.ship->rot.y = FastAddRots(
                        level_render_state.start_rot.f[1],
                        FastSubRots(level_render_state.path_rot.y, level_render_state.start_rot.f[1]) * blend);
                    level_render_state.ship->rot.z = FastAddRots(
                        level_render_state.start_rot.f[2],
                        FastSubRots(level_render_state.path_rot.z, level_render_state.start_rot.f[2]) * blend);
                    if (gFade_s > 0.0f) {
                        gFade_s -= 0.125f;
                        if (gFade_s < 0.0f) {
                            gFade_s = 0.0f;
                        }
                    }
                    if (blend < 1.0f) {
                        spawn_engine_dust_s(level_render_state.ship, g_frame_time_s * -3.75f);
                    }
                } else {
                    LevelPath *active_path;
                    level_render_state.speed += 0.8f;
                    active_path = space_flight_paths_s[level_render_state.path];
                    if (level_render_state.speed > 100.0f) {
                        level_render_state.speed = 100.0f;
                    }
                    if ((pad0_pressed_s[0] & SKIP_BUTTONS) && gFade_s < 0.0625f) {
                        gFade_s = 0.0625f;
                    }
                    if ((f32)(active_path->count - 6) < level_render_state.path_progress && gFade_s < 0.0625f) {
                        gFade_s = 0.0625f;
                    }
                    if (level_render_state.ship_model < 2) {
                        level_render_state.ship->command = FLAMES_BRIGHTNESS;
                        level_render_state.ship->save_id = FLAMES_FLICKER;
                        AddDrawCallback_s(DRAW_FLAMES, level_render_state.ship);
                    }
                    level_render_state.path_progress +=
                        level_render_state.speed * g_frame_time_s / level_render_state.first_leg;
                    if ((f32)(active_path->count - 1) < level_render_state.path_progress || gFade_s >= 1.0f) {
                        *(s32 *)&space_load_pending_s = 1;
                        frame_drawing_stops_s[0] = 1;
                    } else {
                        sample_camera_path_s(active_path, 1, &level_render_state.ship->pos,
                                             &level_render_state.ship->rot, 0, level_render_state.path_progress);
                        level_render_state.ship->rot.x = level_render_state.ship->rot.w;
                        level_render_state.trail_newest =
                            (level_render_state.trail_newest + 1) & (SPACE_TRAIL_POINTS - 1);
                        if (level_render_state.trail_count < SPACE_TRAIL_POINTS) {
                            level_render_state.trail_count++;
                        }
                        transform_vector_by_basis(&level_render_state.trail[0][level_render_state.trail_newest],
                                                  &engine_places_s[level_render_state.ship_model][0],
                                                  &level_render_state.ship->rot_row0);
                        FastVecAdd(&level_render_state.trail[0][level_render_state.trail_newest],
                                   &level_render_state.trail[0][level_render_state.trail_newest],
                                   &level_render_state.ship->pos);
                        level_render_state.trail[0][level_render_state.trail_newest].f[3] = 1.0f;
                        transform_vector_by_basis(&level_render_state.trail[1][level_render_state.trail_newest],
                                                  &engine_places_s[level_render_state.ship_model][1],
                                                  &level_render_state.ship->rot_row0);
                        FastVecAdd(&level_render_state.trail[1][level_render_state.trail_newest],
                                   &level_render_state.trail[1][level_render_state.trail_newest],
                                   &level_render_state.ship->pos);
                        level_render_state.trail[1][level_render_state.trail_newest].f[3] = 1.0f;
                        AddDrawCallback_s(draw_ship_engine_trails_s, level_render_state.ship);
                        if (gFade_s > 0.0f) {
                            gFade_s += 0.0625f;
                            if (gFade_s > 1.0f) {
                                gFade_s = 1.0f;
                            }
                        }
                    }
                }
                {
                    Moby *ship = level_render_state.ship;
                    Moby *rider = level_render_state.ratchet;
                    qcopy(&rider->rot, &ship->rot);
                    transform_vector_by_basis(&rider->pos, &space_ship_ratchet_places_s[level_render_state.ship_model],
                                              &ship->rot_row0);
                }
                FastVecAdd(&level_render_state.ratchet->pos, &level_render_state.ratchet->pos,
                           &level_render_state.ship->pos);
                refresh_moby_spatial_bounds_s(level_render_state.ratchet);
                {
                    Moby *rider = level_render_state.clank;
                    Moby *ship = level_render_state.ship;
                    qcopy(&rider->rot, &ship->rot);
                    transform_vector_by_basis(&rider->pos, &space_ship_clank_places_s[level_render_state.ship_model],
                                              &ship->rot_row0);
                }
                FastVecAdd(&level_render_state.clank->pos, &level_render_state.clank->pos,
                           &level_render_state.ship->pos);
                refresh_moby_spatial_bounds_s(level_render_state.clank);
            }
            update_camera();
            sound_update();
            UpdateAllPointLights();
            update_shadow_direction();
            noop_callback_h();
            break;

        case SPACE_FLIGHT_IN_SPACE:
            update_flight_in_space_s();
            break;
        case SPACE_FLIGHT_STAGE_1:
        case SPACE_FLIGHT_STAGE_2:
        case SPACE_FLIGHT_STAGE_5:
        case SPACE_FLIGHT_STAGE_6:
        case SPACE_FLIGHT_SHIP_STANDS:
            break;
    }
}

extern int ship_substate;

extern void render_level_frame(void);

/* Draws the frame, the way that fits what the ship does: the game, only the cutscene, or the flight. */
void dispatch_game_state_update(void) {
    if (frame_drawing_stops_m == 0) {
        switch (ship_substate) {
            case SPACE_FLIGHT_BOARDS:
            case SPACE_FLIGHT_LANDS:
                draw_frame_without_hud();
                break;
            case SPACE_FLIGHT_LEAVES:
            case SPACE_FLIGHT_SHIP_STANDS:
                *(int *)&draw_enable_mask = DRAW_GAME_SCENE;
                draw_whole_frame();
                break;
            case SPACE_FLIGHT_IN_SPACE:
                render_level_frame();
                break;
        }
    }
}

extern s32 current_vu_chain MACRO_ADDR;

extern s32 white_fade_level MACRO_ADDR;
extern s32 g_gs_texture_allocation_base MACRO_ADDR;
extern s32 g_gs_texture_allocation_cursor MACRO_ADDR;
extern s32 g_gs_texture_allocation_start MACRO_ADDR;
extern s32 g_game_language MACRO_ADDR;
extern u8 coll_output_aux_buffer[];
extern u8 resident_class_material_maps[3584];

extern struct DiscTable disc_table;
extern u64 special_material_template[3];
extern s32 resident_indexed_texture_count MACRO_ADDR;
extern s32 moby_texture_lookup_table[];
extern s32 resident_moby_class_count MACRO_ADDR;
extern s32 level_texture_payload_address MACRO_ADDR;
extern char resident_indexed_textures[4096];
extern u8 point_lights[];
extern u8 point_light_data[];
extern char dir_lights[];
extern u8 default_directional_light_template[];
extern u8 *moby_instances MACRO_ADDR;
extern u8 *moby_instance_end MACRO_ADDR;
extern u8 *g_moby_vars MACRO_ADDR;
extern u8 *part_instance_pool MACRO_ADDR;
extern s32 part_slot_high_water MACRO_ADDR;
extern u8 *moby_instance_perm_end MACRO_ADDR;
extern s32 part_slot_search_start MACRO_ADDR;
extern s32 part_active_count MACRO_ADDR;
extern u8 part_slot_bitmap[];
extern s32 occl_fog_count MACRO_ADDR;
extern s32 part_clip_dist MACRO_ADDR;
extern Vec4 resident_quad_start_pos SDATA(resident_quad_start_pos);
extern u8 level_init_cleared_block[];
extern u8 level_init_cleared_block2[];

extern s32 submit_audio_stream_io_request(void *buf, u32 lsn, u32 sectors);

extern void store_handle_callback();

#define ARCHIVE_PACKED 0x400000 /* it is read here, and unpacked to the start of the memory */
#define MOBY_LIST_SIZE 16384
#define VARS_SIZE 8192

/* Gets everything for a flight from the disc: its classes, textures, sounds, the sky and the first scene. */
void initialize_level_runtime(void) {
    s64 tex0[4];
    SpaceArchive *archive;
    s32 data;
    s32 class_texture_data;
    LevelTextureRow *class_textures;
    LevelTextureRow *unused_row;
    s32 *output;
    LevelClassRow *class_row;
    s32 *texture_offsets;
    s32 language;
    s32 archive_bytes;
    u8 *memory;
    s32 *scene_offsets;
    s32 *scene_offset;
    SceneChunk *packed;
    s32 n;
    s32 k;
    s32 chunk;
    s32 gs_cursor;
    s32 scene;
    s32 draw_list;

    level_render_state.stage = SPACE_FLIGHT_IN_SPACE;
    level_render_state.timer = -1;
    gFade = 1.0f;
    g_hero_moby = 0;
    current_vu_chain = 1024 * 1024;
    frame_drawing_stops_m = 0;
    white_fade_level = 0;
    InitMemSlots();
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_base;
    g_gs_texture_allocation_start = g_gs_texture_allocation_base;
    FastMemSet(coll_output_aux_buffer, 0x87654321, 16);
    FastMemSet(resident_class_slot_by_id, -1, 2048);
    FastMemSet(resident_class_material_maps, -1, sizeof(resident_class_material_maps));
    FastMemSet(resident_class_file_callbacks, 0, 224);
    InitViewContext();
    UpdateViewContext();
    VU1_initChain();
    submit_audio_stream_io_request(level_resource_buffers.assets + ARCHIVE_PACKED, disc_table.space_flight.sector,
                                   disc_table.space_flight.size);
    FadeToBlack(scale_game_frame_count(12));
    sce_cd_sync(0);
    flush_cache(0);
    archive_bytes = fast_decompress(level_resource_buffers.assets + ARCHIVE_PACKED, level_resource_buffers.assets);
    flush_cache(0);
    archive = (SpaceArchive *)level_resource_buffers.assets;
    upload_texture_images((s32)archive + archive->textures, archive->texture_count,
                          (s32)archive + archive->texture_rows);
    data = (s32)archive + archive->data;
    class_texture_data = data + archive->class_texture_data;
    special_material_template[0] =
        (s32)((g_gs_texture_allocation_base + archive->special_image) >> 8) |
        (s32)(GS_TEX0_BUFFER_WIDTH(128 / 64) | GS_TEX0_PIXELS(GS_PIXELS_8) | GS_TEX0_WIDTH_LOG2(7)) |
        (s64)(GS_TEX0_HEIGHT_LOG2(7) | GS_TEX0_HAS_ALPHA) |
        ((s64)((g_gs_texture_allocation_base + archive->special_palette) >> 8) << 37) | (s64)GS_TEX0_LOAD_PALETTE;
    special_material_template[1] = 0x0000FFA0000000E0LL; /* TEX1: linear filter */
    special_material_template[2] = 0x0040000400004000LL; /* MIPTBP1: no smaller copies */
    class_textures = (LevelTextureRow *)((s32)archive + archive->class_textures);
    resident_indexed_texture_count = archive->class_texture_count;
    for (n = 0; n < resident_indexed_texture_count; n++) {
        moby_texture_lookup_table[n] =
            class_texture_data + class_textures[n].pixels + (log2dim(class_textures[n].width) << 28);
    }
    FastMemCopy(resident_indexed_textures, class_textures, resident_indexed_texture_count * 16);
    relocate_sky_definition(data + archive->sky);
    class_row = (LevelClassRow *)((s32)archive + archive->classes);
    resident_moby_class_count = 0;
    for (k = 0; k < archive->class_count; k++) {
        register_moby_class(class_row->data == 0 ? 0 : data + class_row->data, (s32)archive + archive->class_textures,
                            (s32)class_row->textures, class_row->class_id);
        class_row++;
    }
    level_texture_payload_address = data + archive->material_data;
    unpack_effect_texture_rows((s32)archive + archive->points, archive->point_count);
    {
        s32 particle_data_base = data + archive->particle_data;
        s32 particle_entries = (s32)archive + archive->particles;

        ParseParticleTexs((s32)archive + archive->particle_rows, particle_data_base, particle_entries,
                          archive->particle_count);
    }
    texture_offsets = (s32 *)(data + archive->planet_textures);
    language = g_game_language - 1;
    if (language < 0) {
        language = 0;
    }
    upload_mip_texture((s32)texture_offsets + texture_offsets[g_current_level_index_m + 1], tex0);
    resident_quad_texture = tex0[0];
    upload_mip_texture((s32)texture_offsets +
                           texture_offsets[language * LEVEL_COUNT + g_current_level_index_m + LEVEL_COUNT + 1],
                       tex0);
    gs_cursor = g_gs_texture_allocation_cursor + 8192;
    memory = level_resource_buffers.assets + archive_bytes;
    g_gs_texture_allocation_cursor = gs_cursor;
    level_resource_buffers.assets_end = (s32)memory;
    g_gs_texture_allocation_start = gs_cursor;
    resident_banner_texture = tex0[0];
    FastMemZero16(point_lights, 256);
    FastMemZero16(point_light_data, 384);
    FastMemZero16(dir_lights, 1024);
    FastMemCopy(dir_lights, default_directional_light_template, 64);
    moby_instances = memory;
    FastMemSet(memory, 0, MOBY_LIST_SIZE);
    memory += MOBY_LIST_SIZE;
    moby_instance_end = moby_instances;
    moby_instances[32] = MOBY_LIST_END;
    g_moby_vars = memory;
    memory += VARS_SIZE;
    part_instance_pool = memory;
    part_slot_high_water = -1;
    moby_instance_perm_end = moby_instances + MOBY_LIST_SIZE - sizeof(Moby);
    part_slot_search_start = 0;
    part_active_count = 0;
    FastMemZero16(part_slot_bitmap, 512);
    ResetDrawGlobals();
    occl_fog_count = 500;
    part_clip_dist = 2000 * 1024;
    scene = (rand() >> 16) & 3;
    level_render_state.scenes_done = 0;
    level_render_state.scene = scene;
    level_render_state.trail_newest = 0;
    level_render_state.trail_count = 0;
    qcopy(&resident_quad_pos, &resident_quad_start_pos);
    if (g_current_level_index_m == LEVEL_VELDIN1 ||
        (g_current_level_index_m == LEVEL_NOVALIS && level_available[LEVEL_KERWAN] == 0)) {
        level_render_state.scene = SPACE_SCENE_ARRIVES;
        level_render_state.scenes_done = 2;
    }
    FastMemSet(&SEQUENCE, 0, SEQUENCE_CLEARED);
    FastMemSet(level_init_cleared_block, 0, 64);
    FastMemSet(level_init_cleared_block2, 0, 64);
    scene_offsets = archive->scenes;
    draw_list = current_vu_chain - 0x60000;
    scene_offset = &scene_offsets[level_render_state.scene];
    SEQUENCE.memory = level_resource_buffers.draw_lists[0] + draw_list;
    SEQUENCE.memory2 = level_resource_buffers.draw_lists[1] + draw_list;
    current_vu_chain = draw_list;
    packed = (SceneChunk *)(data + archive->scenes[level_render_state.scene]);
    for (chunk = 0; chunk < SCENE_CHUNKS && packed->size != 0; chunk++) {
        {
            s32 chunk_offset = packed->offset + 2048;
            SEQUENCE.packed_chunks[chunk] = data + *scene_offset + chunk_offset;
        }
        packed++;
    }
    parse_space_scene_chunk(0);
    sound_bank_handle = 0xFFFFFFFF;
    snd_BankLoadFromEE_CB(data + archive->sounds, store_handle_callback, (u32)&sound_bank_handle);
    do {
        flush_cache(0);
        sce_gs_sync_v(0);
        snd_FlushSoundCommands();
    } while (sound_bank_handle == 0xFFFFFFFF);
    snd_ResolveBankXREFS();
}

extern DiscTable disc_table_t __asm__("D_00137C80");
extern int pal_mode MACRO_ADDR;
extern int g_game_language MACRO_ADDR;
extern int level_resource_buffer_base;

/* Plays a film between two levels. There is one for 50 Hz and one for 60 Hz. */
void play_level_transition_movie(int movie) {
    int sector;
    int size;
    int buf;

    if (pal_mode != 0) {
        sector = disc_table_t.movies_alt[movie].sector;
        size = disc_table_t.movies_alt[movie].size;
    } else {
        sector = disc_table_t.movies[movie].sector;
        size = disc_table_t.movies[movie].size;
    }
    ((SoundVoices *)voice_pool)->reverb_commands |= REVERB_OFF;
    buf = level_resource_buffer_base;
    play_mpeg_movie(sector, size, (buf + 0x3F) & ~0x3F, (buf + 0x300000 + 0x3F) & ~0x3F, g_game_language);
    sce_gs_sync_v(0);
    wait_for_graphics_pipeline_idle(0, 0);
    sceGsSyncVCallback(vsync_callback);
    FadeToBlack(4);
    ((SoundVoices *)voice_pool)->reverb_commands |= REVERB_ON;
}

extern int *g_render_packet_cursor MACRO_ADDR;
extern int g_screen_extent[];
extern char loading_quad_packet_header_template[];

/* The place in a texture, 0 to 1, as the GS takes it: an ST value. */
typedef union TexturePoint {
    struct {
        float u;
        float v;
    } f;
    long bits;
} TexturePoint;

#define SCREEN_DEPTH_FRONT ((long)0xFFFFF0 << 32)

/* Draws a picture on the screen that can move inside its frame: u0 to v1 say which part of the texture shows. */
void append_scrolling_textured_quad(int x, int y, int width, int height, unsigned long color, unsigned long tex0,
                                    float u0, float u1, float v0, float v1) {
    int x0 = x * 16 + g_screen_extent[4] - 8;
    int x1 = (x + width) * 16 + g_screen_extent[4] - 8;
    int y0 = y * 16 + g_screen_extent[5] - 8;
    int y1 = (y + height) * 16 + g_screen_extent[5] - 8;
    TexturePoint uv[4];
    long *regs;
    int *base;

    uv[0].f.u = u0;
    uv[0].f.v = v0;
    uv[1].f.u = u1;
    uv[1].f.v = v0;
    uv[2].f.u = u0;
    uv[2].f.v = v1;
    uv[3].f.u = u1;
    uv[3].f.v = v1;

    g_render_packet_cursor[0] = DMA_CNT(7);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(7);
    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    qcopy(base + 4, loading_quad_packet_header_template);
    regs = (long *)(base + 8);
    g_render_packet_cursor = base + 8;
    regs[0] = tex0;
    regs[1] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND;
    regs[2] = (color & 0xFFFFFFFFL) | (0xFE00L << 46);
    regs[3] = uv[0].bits;
    regs[4] = x0 | ((long)y0 << 16) | SCREEN_DEPTH_FRONT;
    regs[5] = uv[1].bits;
    regs[6] = x1 | ((long)y0 << 16) | SCREEN_DEPTH_FRONT;
    regs[7] = uv[2].bits;
    regs[8] = x0 | ((long)y1 << 16) | SCREEN_DEPTH_FRONT;
    regs[9] = uv[3].bits;
    regs[10] = x1 | ((long)y1 << 16) | SCREEN_DEPTH_FRONT;
    regs[11] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 96);
}

/* The file of the pictures is read here, then unpacked to the start of the memory for levels. */
#define SLIDES_PACKED 0x100000

/* The start of the unpacked file: where each picture (PictureFile) is in it. */
typedef struct SlideArchive {
    s32 unk_00; /* 0x00 from the disc; nothing reads it */
    s32 back; /* 0x04 64 x 64 */
    s32 slides[1]; /* 0x08 512 x 64, one for each text */
} SlideArchive;

/* KEPT: archive->slides[n], with the sum in the order of the game. */
#define SLIDE(n) (*(s32 *)((u8 *)archive + (n) * 4 + 8))
#define PALETTE_AT(offset) ((s32)((PictureFile *)((u8 *)archive + (offset)))->palette)
#define PIXELS_AT(offset) ((s32)((PictureFile *)((u8 *)archive + (offset)))->pixels)

extern s32 wait_for_graphics_pipeline_idle_r(s32 a0, s32 a1) __asm__("func_00120858");

extern s32 submit_audio_stream_io_request(void *a0, u32 a1, u32 a2);

/* Gets the pictures of two texts of the story into the memory of the GS, each with its colours, and one more picture
   that moves behind them.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/textbin/fun_00231878.c,
   prepare_loading_slide_textures. */
void prepare_loading_slide_textures(s32 language, s32 first_slide, s32 second_slide, u64 *back_tex0, u64 *first_tex0,
                                    u64 *second_tex0) {
    s32 blocks[6]; /* of the palette and the picture of each texture */
    GsLoadImage load;
    u64 *first_out;
    u64 *second_out;
    s32 n;
    s32 *block_out;
    s32 bytes;
    s32 image;
    SlideArchive *archive;
    LevelMemory *memory;

    first_out = first_tex0;
    second_out = second_tex0;
    memory = &level_resource_buffers;
    submit_audio_stream_io_request((void *)(memory->assets + SLIDES_PACKED), disc_table.loading_slides[language].sector,
                                   disc_table.loading_slides[language].size);
    sce_cd_sync(0);
    flush_cache(0);
    fast_decompress(memory->assets + SLIDES_PACKED, memory->assets);
    flush_cache(0);
    archive = (SlideArchive *)memory->assets;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_base;
    g_gs_texture_allocation_start = g_gs_texture_allocation_base;
    block_out = blocks;
    for (n = 0; n < 6; n++) {
        if (n == 0) {
            sceGsSetDefLoadImage(&load, (g_gs_texture_allocation_cursor << 8) >> 16, 1, GS_PIXELS_32, 0, 0, 16, 16);
            bytes = GS_PALETTE_SIZE;
            image = PALETTE_AT(archive->back);
        } else if (n == 1) {
            sceGsSetDefLoadImage(&load, (g_gs_texture_allocation_cursor << 8) >> 16, 1, GS_PIXELS_8, 0, 0, 64, 64);
            bytes = 64 * 64;
            image = PIXELS_AT(archive->back);
        } else if (n == 2) {
            sceGsSetDefLoadImage(&load, (g_gs_texture_allocation_cursor << 8) >> 16, 1, GS_PIXELS_32, 0, 0, 16, 16);
            bytes = GS_PALETTE_SIZE;
            image = PALETTE_AT(SLIDE(first_slide));
        } else if (n == 3) {
            sceGsSetDefLoadImage(&load, (g_gs_texture_allocation_cursor << 8) >> 16, 512 / 64, GS_PIXELS_8, 0, 0, 512,
                                 64);
            bytes = 512 * 64;
            image = PIXELS_AT(SLIDE(first_slide));
        } else if (n == 4) {
            sceGsSetDefLoadImage(&load, (g_gs_texture_allocation_cursor << 8) >> 16, 1, GS_PIXELS_32, 0, 0, 16, 16);
            bytes = GS_PALETTE_SIZE;
            image = PALETTE_AT(SLIDE(second_slide));
        } else {
            sceGsSetDefLoadImage(&load, (g_gs_texture_allocation_cursor << 8) >> 16, 512 / 64, GS_PIXELS_8, 0, 0, 512,
                                 64);
            bytes = 512 * 64;
            image = PIXELS_AT(SLIDE(second_slide));
        }
        flush_cache(0);
        sceGsExecLoadImage(&load, image);
        wait_for_graphics_pipeline_idle_r(0, 0);
        *block_out = g_gs_texture_allocation_cursor >> 8;
        g_gs_texture_allocation_cursor = g_gs_texture_allocation_cursor + bytes;
        block_out++;
    }
    /* Each TEX0 combines an image base with its paired palette base. */
    {
        u64 palette_bits = GS_TEX0_PALETTE_BLOCK(blocks[0]) | (GS_TEX0_HEIGHT_LOG2(6) | GS_TEX0_HAS_ALPHA);
        u64 image_bits =
            (u64)(blocks[1] | (s32)(GS_TEX0_BUFFER_WIDTH(1) | GS_TEX0_PIXELS(GS_PIXELS_8) | GS_TEX0_WIDTH_LOG2(6)));
        *back_tex0 = (image_bits | palette_bits) | GS_TEX0_LOAD_PALETTE;
    }
    {
        u64 image_bits = (u64)(blocks[3] | (s32)(GS_TEX0_BUFFER_WIDTH(512 / 64) | GS_TEX0_PIXELS(GS_PIXELS_8) |
                                                 GS_TEX0_WIDTH_LOG2(9)));
        u64 palette_bits = GS_TEX0_PALETTE_BLOCK(blocks[2]) | (GS_TEX0_HEIGHT_LOG2(6) | GS_TEX0_HAS_ALPHA);
        *first_out = (image_bits | palette_bits) | GS_TEX0_LOAD_PALETTE;
    }
    {
        u64 image_bits = (u64)(blocks[5] | (s32)(GS_TEX0_BUFFER_WIDTH(512 / 64) | GS_TEX0_PIXELS(GS_PIXELS_8) |
                                                 GS_TEX0_WIDTH_LOG2(9)));
        u64 palette_bits = GS_TEX0_PALETTE_BLOCK(blocks[4]) | (GS_TEX0_HEIGHT_LOG2(6) | GS_TEX0_HAS_ALPHA);
        *second_out = (image_bits | palette_bits) | GS_TEX0_LOAD_PALETTE;
    }
}

extern u8 second_clear_packet[];
extern union PacketCursor g_render_packet_cursor_r __asm__("D_00161000") MACRO_ADDR;
extern ScreenExtent g_screen_extent_r2 __asm__("D_0013E600");
/* KEPT: the parts of level_archive_load_state, declared with no size so that they are not small data. */
extern s16 level_archive_load_state_r[] __asm__("D_0015EF48") MACRO_ADDR;
extern s16 level_archive_load_busy_r[] __asm__("D_0015EF4A") MACRO_ADDR;
extern void load_level_archive_table_r(s32) __asm__("func_0012F4A8");

extern void DrawTexturedQuad_r(s32, s32, s32, s32, s32, s32, s32, s32, u64, u64) __asm__("func_001F5800");

extern void append_scrolling_textured_quad_r(s32, s32, s32, s32, u64, u64, f32, f32, f32, f32) __asm__("func_00232A00");
extern void prepare_loading_slide_textures(s32, s32, s32, u64 *, u64 *, u64 *);

extern void VU1_addGSregister_r2(s32, u64) __asm__("func_00234C98");

/* Shows one or two texts of the story on black for some time, in front of a picture that moves. The second one comes
   after the first. With `loads_level` it loads the level at the same time, and stays until that is done. It
   ends early when the memory card gets a job.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/play_level_loading_slides.c, play_level_loading_slides. */
void show_story_slides(s32 language, s32 first_slide, s32 second_slide, s32 duration, s32 loads_level) {
    u64 back_tex0;
    u64 first_tex0;
    u64 second_tex0;
    s32 frame;
    s32 alpha;
    s32 early_alpha;
    f32 scroll;
    f32 scroll_start;
    f32 scroll_end;

    prepare_loading_slide_textures(language, first_slide, second_slide, &back_tex0, &first_tex0, &second_tex0);
    if (loads_level != 0) {
        load_level_archive_table_r(g_current_level_index);
        level_archive_load_state_r[0] = 0;
        level_archive_load_busy_r[0] = 0;
    }
    sce_gs_sync_v(0);
    VU1_initChain();
    for (frame = 0; frame < duration && memory_card_state_r.state <= CARD_IDLE && memory_card_state_r.job < 0;
         frame++) {
        alpha = 128;
        ResetGsRegisters();
        PutDrawBufferSmall();
        VU1_addGSregister_r2(GS_REG_RGBAQ, (u64)0x8000 << 16);
        VU1_addGSregister_r2(GS_REG_CLAMP, GS_CLAMP_REPEAT);
        g_render_packet_cursor_r.words[0] = DMA_REF(20);
        early_alpha = frame * 4;
        if (frame <= 31) {
            alpha = early_alpha;
        }
        g_render_packet_cursor_r.words[1] = (s32)second_clear_packet;
        g_render_packet_cursor_r.words[2] = 0;
        g_render_packet_cursor_r.words[3] = VIF_DIRECT(20);
        g_render_packet_cursor_r.words += 4;
        if (duration - 16 < frame) {
            alpha = (duration - frame) * 8;
        }
        scroll = IntToFloat(frame % 600) * (1.0f / 600.0f);
        if (first_slide == second_slide) {
            append_scrolling_textured_quad_r(0, g_screen_extent_r2.half_height - 32, 512, 64, (alpha << 24) | 0x808080,
                                             back_tex0, 0.0f, 4.0f, scroll + 0.0f, scroll + 0.4f);
            DrawTexturedQuad_r(0, g_screen_extent_r2.half_height - 32, 512, 64, 0, 0, 512, 64, 0x80808080, first_tex0);
        } else {
            scroll_start = scroll + 0.0f;
            scroll_end = scroll + 0.4f;
            append_scrolling_textured_quad_r(0, g_screen_extent_r2.half_height - 46, 512, 64, (alpha << 24) | 0x808080,
                                             back_tex0, 0.0f, 4.0f, scroll_start, scroll_end);
            DrawTexturedQuad_r(0, g_screen_extent_r2.half_height - 46, 512, 64, 0, 0, 512, 64, 0x80808080, first_tex0);
            if (frame > 64) {
                if (frame < 96) {
                    alpha = (frame - 64) * 4;
                }
                append_scrolling_textured_quad_r(0, g_screen_extent_r2.half_height, 512, 64, (alpha << 24) | 0x808080,
                                                 back_tex0, 0.0f, 4.0f, scroll_start, scroll_end);
                DrawTexturedQuad_r(0, g_screen_extent_r2.half_height, 512, 64, 0, 0, 512, 64, 0x80808080, second_tex0);
            }
        }
        memcard_update_state();
        Menu_RunStateHandler();
        VU1_syncChain(CHAIN_END);
        sce_gs_sync_v(0);
        ResetGsRegistersPr();
        VU1_sendChain();
        VU1_swapChain();
        if (loads_level != 0) {
            if (service_level_archive_load() == 0) {
                if (duration < frame + 20) {
                    duration = frame + 20;
                }
            } else {
                loads_level = 0;
            }
        }
    }
    FadeToBlack(2);
}

extern CollisionHit coll_output;
/* KEPT: level_available and others once more, declared so that their address is loaded the other way. */
extern u8 level_available_b[16] __asm__("D_0013DE48");
/* For each level: 0 never there, LEVEL_FINISHED its story is over. */
extern unsigned char level_visit_state[];
#define LEVEL_FINISHED 2
extern struct MusicStreamState cd_read_state_b __asm__("D_001517D0");
extern ViewParams view_context_b __asm__("D_0018CE00");
extern MemoryCardState memory_card_state_b __asm__("D_0013D390");
extern char *level_sound_defs MACRO_ADDR;
extern int game_frame_counter MACRO_ADDR;
extern int sound_bank_handle_m __asm__("D_0015EE5C") MACRO_ADDR;
extern short level_archive_load_stage_gp SDATA(D_0015EF48); /* level_archive_load_state.stage */
extern int level_archive_load_busy_i __asm__("D_0015EF4A") MACRO_ADDR;
extern char unloaded_sound_bank_format[];

extern void show_story_slides(int, int, int, int, int);
extern void initialize_level_runtime(void);

extern void update_resident_gameplay_state(void);

/* Takes the hero to space_load_level: texts and films of the story the first time, then the flight, until the level
   is loaded and the game is saved. Below 0 it loads another file in place of a level (DiscTable.level_chunk); only the
   Japanese version asks for that, after a save that could not be loaded.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/gameplay/state/do_space_transition.c, do_space_transition. */
void DoSpaceTransition(void) {
    int language;
    int is_finished;
    int is_loaded;

    language = g_game_language - 1;
    if (language < 0) {
        language = 0;
    }
    coll_output.flags |= 0x80000000;
    g_game_mode = GAME_MODE_SPACE;
    level_render_state.ship_model = 0;
    if (level_available_b[LEVEL_BATALIA] != 0 || space_load_level >= LEVEL_BATALIA) {
        level_render_state.ship_model = 1;
    }
    if (level_available_b[LEVEL_OLTANIS] != 0 || space_load_level >= LEVEL_OLTANIS) {
        level_render_state.ship_model = 2;
    }
    flush_cache(0);
    snd_set_reverb_ex(2, 0, 0, 0, 0);
    snd_release_command_batches();
    snd_FlushSoundCommands();
    sound_StopAllSounds();
    music_Stop();
    cd_read_state_b.updates_suspended = 1;
    if (level_sound_defs != 0) {
        snd_UnloadBank(((VoiceDefinition *)level_sound_defs)->bank);
        snd_ResolveBankXREFS();
        STUB_printf(unloaded_sound_bank_format, ((VoiceDefinition *)level_sound_defs)->bank);
    }
    sound_bank_handle_m = 0;
    snd_StreamSafeCdCallback(0);
    snd_StreamSafeCdSync(0);
    view_context_b.fog_color[2] = 16;
    view_context_b.fog_far = 524288.0f;
    view_context_b.fog_near_intensity = 255.0f;
    view_context_b.fog_color[0] = 0;
    view_context_b.fog_color[1] = 0;
    *(s32 *)&view_context_b.fog_near = 0;
    view_context_b.fog_far_intensity = 128.0f;
    SetBackgroundColor(0, 0, 0);
    if (space_load_level < 0) {
        while (memory_card_state_b.state > CARD_IDLE || memory_card_state_b.job >= 0) {
            memcard_update_state();
            Menu_RunStateHandler();
        }
        FadeToBlack(scale_game_frame_count(6));
        g_current_level_index_m = space_load_level;
        load_level_chunk_from_disc();
        sce_cd_sync(0);
        cd_read_state_b.updates_suspended = 0;
        DMAC_VIF1_Disable();
        return;
    }
    if (space_load_level == LEVEL_VELDIN1 && level_visit_state[LEVEL_VELDIN1] == 0) {
        FadeToBlack(scale_game_frame_count(6));
        show_story_slides(language, 0, 1, scale_game_frame_count(240), 0);
        play_level_transition_movie(0);
        show_story_slides(language, 2, 2, scale_game_frame_count(180), 0);
        play_level_transition_movie(1);
        g_current_level_index_m = space_load_level;
        show_story_slides(language, 3, 4, scale_game_frame_count(240), 1);
        play_level_transition_movie(2);
    } else if (g_current_level_index_m == LEVEL_VELDIN1 && space_load_level == LEVEL_NOVALIS &&
               level_visit_state[LEVEL_NOVALIS] == 0) {
        FadeToBlack(scale_game_frame_count(6));
        show_story_slides(language, 5, 6, scale_game_frame_count(240), 0);
        play_level_transition_movie(3);
        play_level_transition_movie(4);
        show_story_slides(language, 7, 7, scale_game_frame_count(180), 0);
        play_level_transition_movie(5);
        level_visit_state[g_current_level_index_m] = LEVEL_FINISHED;
        g_current_level_index_m = space_load_level;
        show_story_slides(language, 8, 8, scale_game_frame_count(240), 1);
    } else {
        if (space_load_level == LEVEL_EUDORA && level_visit_state[LEVEL_EUDORA] == 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 9, 10, scale_game_frame_count(240), 0);
            play_level_transition_movie(6);
        }
        if (g_current_level_index_m == LEVEL_UMBRIS && level_visit_state[LEVEL_UMBRIS] != LEVEL_FINISHED &&
            level_available_b[LEVEL_BATALIA] != 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 11, 11, scale_game_frame_count(240), 0);
            play_level_transition_movie(7);
        }
        if (space_load_level == LEVEL_GEMLIK && level_visit_state[LEVEL_GEMLIK] == 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 12, 13, scale_game_frame_count(240), 0);
            play_level_transition_movie(8);
        }
        if (g_current_level_index_m == LEVEL_OLTANIS && level_visit_state[LEVEL_OLTANIS] != LEVEL_FINISHED &&
            level_available_b[LEVEL_QUARTU] != 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 14, 14, scale_game_frame_count(240), 0);
            play_level_transition_movie(9);
        }
        if (space_load_level == LEVEL_KALEBO3 && level_visit_state[LEVEL_KALEBO3] == 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 15, 16, scale_game_frame_count(240), 0);
            play_level_transition_movie(10);
        }
        if ((unsigned int)g_current_level_index_m < LEVEL_COUNT) {
            is_finished = 1;
            if (g_current_level_index_m == LEVEL_UMBRIS && level_available_b[LEVEL_BATALIA] == 0) {
                is_finished = 0;
            }
            if (g_current_level_index_m == LEVEL_OLTANIS && level_available_b[LEVEL_QUARTU] == 0) {
                is_finished = 0;
            }
            if (is_finished) {
                level_visit_state[g_current_level_index_m] = LEVEL_FINISHED;
            }
        }
        *(short *)&level_archive_load_busy_i = 1;
        is_loaded = 0;
        g_current_level_index_m = space_load_level;
        level_archive_load_stage_gp = 0;
        initialize_level_runtime();
        load_level_archive_table(g_current_level_index_m);
        while (frame_drawing_stops_m == 0) {
            VU1_sendChain();
            VU1_swapChain();
            PutDrawBufferSmall();
            make_small_picture();
            PutDrawBufferLarge();
            UpdatePad();
            update_resident_gameplay_state();
            dispatch_game_state_update();
            memcard_update_state();
            Menu_RunStateHandler();
            VU1_syncChain(CHAIN_END);
            sce_gs_sync_v(0);
            game_frame_counter++;
            count_play_time();
            if (!is_loaded) {
                is_loaded = service_level_archive_load();
            }
        }
        if (!is_loaded) {
            do {
                flush_cache(0);
                sce_gs_sync_v(0);
                memcard_update_state();
                Menu_RunStateHandler();
                count_play_time();
            } while (service_level_archive_load() == 0);
        }
        while (memory_card_state_b.state != CARD_IDLE || memory_card_state_b.job >= 0) {
            flush_cache(0);
            sce_gs_sync_v(0);
            memcard_update_state();
            Menu_RunStateHandler();
            count_play_time();
        }
    }
    sce_cd_sync(0);
    cd_read_state_b.updates_suspended = 0;
    DMAC_VIF1_Disable();
}

typedef float FloatVector4[4] __attribute__((aligned(16)));
/* A quad of the glass: for each corner the number of a point. */
typedef struct IndexedQuad {
    struct {
        s16 vertex;
        s16 pad;
    } corners[4];
} IndexedQuad;

extern s32 ship_substate_r[] __asm__("D_0013E150");
extern s32 g_game_mode MACRO_ADDR;
extern s32 environment_mapping_uv_refresh_state SDATA(environment_mapping_uv_refresh_state);
extern s32 env_map_was_active SDATA(env_map_was_active);
extern s32 env_map_blend_timer SDATA(env_map_blend_timer);
extern s32 environment_mesh_colors SDATA(environment_mesh_colors);
extern s32 environment_mesh_vertex_counts SDATA(environment_mesh_vertex_counts);
extern s32 environment_mesh_quad_counts SDATA(environment_mesh_quad_counts);
extern Vec4 *environment_mesh_normals SDATA(environment_mesh_normals);
extern Vec4 *environment_mesh_positions SDATA(environment_mesh_positions);
extern IndexedQuad *environment_mesh_quads SDATA(environment_mesh_quads);
extern CameraSystem gCamera_r __asm__("D_00187040");
extern FloatVector4 camera_position_r __asm__("D_00187180");
extern Vec4 environment_mapping_transformed_vertex_positions[];
#define env_map_places environment_mapping_transformed_vertex_positions
extern float environment_mapping_vertex_uvs[][2];
extern float environment_mapping_saved_vertex_uvs[][2];
extern u64 GetEffectTex_r2(int) __asm__("func_001F4868");

/* Draws the glass of a ship with the world mirrored in it. Far from the camera the mirror picture stays as it is;
   when the camera comes near again it goes over to the right one in a second.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/rendering/render_environment_mapped_object.c, render_environment_mapped_object. */
void render_environment_mapped_object(Moby *ship) {
    Vec4 corner[4];
    int colors[4];
    float uv[4][2];
    u64 regs[4];
    FloatVector4 matrix[4];
    FloatVector4 normal;
    FloatVector4 reflection;
    FloatVector4 view;
    IndexedQuad *quads;
    Vec4 *positions;
    Vec4 *normals;
    int quad_count;
    int vertex_count;
    int model;
    int color;
    int has_mirror;
    float old_part;
    float size;
    float now;
    int n;
    int i;

    model = ship->oclass - 530;
    positions = (&environment_mesh_positions)[model];
    normals = (&environment_mesh_normals)[model];
    quads = (&environment_mesh_quads)[model];
    quad_count = (&environment_mesh_quad_counts)[model];
    vertex_count = (&environment_mesh_vertex_counts)[model];
    if (g_game_mode == GAME_MODE_SPACE && ship_substate_r[0] == SPACE_FLIGHT_IN_SPACE) {
        regs[1] = GetEffectTex_r2(1);
    } else {
        regs[1] = GetEffectTex_r2(21);
    }
    has_mirror = 0;
    color = (&environment_mesh_colors)[model];
    regs[2] = GS_TEX1_SMOOTH;
    regs[3] = GS_BLEND_FIXED(128) | GS_BLEND_MIX;
    regs[0] = 0;
    colors[3] = color;
    colors[2] = color;
    colors[1] = color;
    colors[0] = color;
    get_moby_joint_matrix_in_level(ship, 0, matrix);
    if (g_game_mode != GAME_MODE_PLAY || (absolute_float(gCamera_r.pos.f[0] - ship->pos.x) < 16.0f &&
                                          absolute_float(gCamera_r.pos.f[1] - ship->pos.y) < 16.0f)) {
        has_mirror = 1;
    }
    if (g_game_mode == GAME_MODE_SPACE && ship_substate_r[0] == SPACE_FLIGHT_IN_SPACE) {
        has_mirror = 0;
    }
    if (has_mirror != 0 || environment_mapping_uv_refresh_state == 1) {
        env_map_was_active = 1;
        fast_dec_timer(&env_map_blend_timer);
        old_part = IntToFloat(env_map_blend_timer) / IntToFloat(scale_game_frame_count(60));
        for (n = 0; n < vertex_count; n++) {
            transform_vector(&env_map_places[n], &positions[n], matrix);
            FastVecSub(view, &env_map_places[n], camera_position_r);
            fast_vec_normalize(view, view, 1.0f);
            transform_vector(normal, &normals[n], matrix);
            fast_vec_normalize(normal, normal, 0.1f);
            FastVecScale(reflection, normal, FastVecDot(normal, view) * 2.0f);
            FastVecSub(reflection, view, reflection);
            fast_vec_normalize(reflection, reflection, 1.0f);
            reflection[2] += 1.0f;
            size = square_root(reflection[2] * 2.0f) * 2.0f;
            if (environment_mapping_uv_refresh_state == 1 || env_map_blend_timer == 0) {
                environment_mapping_vertex_uvs[n][0] = reflection[0] / size + 0.5f;
                environment_mapping_vertex_uvs[n][1] = reflection[1] / size + 0.5f;
            } else {
                now = reflection[0] / size + 0.5f;
                environment_mapping_vertex_uvs[n][0] =
                    now + (environment_mapping_saved_vertex_uvs[n][0] - now) * old_part;
                now = reflection[1] / size + 0.5f;
                environment_mapping_vertex_uvs[n][1] =
                    now + (environment_mapping_saved_vertex_uvs[n][1] - now) * old_part;
            }
        }
        if (environment_mapping_uv_refresh_state == 1) {
            environment_mapping_uv_refresh_state = 2;
        }
    } else {
        if (env_map_was_active == 1) {
            env_map_was_active = 0;
            for (n = 0; n < vertex_count; n++) {
                environment_mapping_saved_vertex_uvs[n][0] = environment_mapping_vertex_uvs[n][0];
                environment_mapping_saved_vertex_uvs[n][1] = environment_mapping_vertex_uvs[n][1];
                transform_vector(&env_map_places[n], &positions[n], matrix);
            }
        } else {
            for (n = 0; n < vertex_count; n++) {
                transform_vector(&env_map_places[n], &positions[n], matrix);
            }
        }
        env_map_blend_timer = scale_game_frame_count(60);
    }
    for (n = 0; n < quad_count; n++) {
        for (i = 0; i < 4; i++) {
            int vertex = quads[n].corners[i].vertex;

            qcopy(&corner[i], &env_map_places[vertex]);
            uv[i][0] = environment_mapping_vertex_uvs[vertex][0];
            uv[i][1] = environment_mapping_vertex_uvs[vertex][1];
        }
        draw_world_quad_packet(corner, 0, 0);
    }
}
