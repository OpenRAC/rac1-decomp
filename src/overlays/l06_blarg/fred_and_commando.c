/*
 * Blarg Station (level 6), the second file after the vendor. Starts at 0x002FE5D0 (was vendor_002FE5D0.c).
 *
 * The way through the level from the dock to the scientist. The shuttle brings the hero to the warship. Once its guards
 * are dead countdown_sequence_update opens the cover of the red button; when that was pressed, red_button_update shows
 * the explosions outside and arms the shuttle, and the countdown gives the hero 45 seconds to get back to it.
 * ShuttleUpdate then flies the escape, with the warship breaking apart, to the infobot at the dock. The scientist is
 * Fred, who sells the Grindboots. The shuttle offers the flight to him once the warship is done and the hero has
 * talked to him before.
 *
 * Also here: frog spawners, containment tubes, electric fences, spark emitters, help hints and breakable props. The
 * commandos of the file name are in overlays/shared/space_commando_and_door_lock.c. Times in seconds are for 60
 * frames a second. More in docs/game/blarg_station.md.
 */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "overlays/l06_blarg/hangar_door_and_gas_vents.h"
#include "overlays/shared/gadgebot_containers_and_frog.h"
#include "overlays/shared/help_message_removal.h"
#include "overlays/shared/hero_update_ledge_grab.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "asm_functions/shared_levels.h"
#include "data/level_06.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "structs/small_records.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "game/system/memcard.h"
#include "game/audio/music.h"
#include "pvars/blarg.h"
#include "structs/map.h"
#include "structs/music.h"
#include "game/render/partupd.h"
#include "overlays/shared/music_track_requests.h"
#include "asm_functions/level_06.h"
#include "overlays/shared/space_commando_and_door_lock.h"
#include "overlays/l06_blarg/hero_idle_and_items.h"
#include "overlays/shared/helicopter_gunship_and_spawners.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/effect_particle_updates.h"
#include "structs/pad.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/camera.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/help.h"
#include "structs/joint_turn.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/path.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "enums/game_mode.h"
#include "enums/level.h"
#include "via_base.h"
#include "structs/moby_anim.h"
#include "enums/moby_class.h"
#include "enums/help_record.h"

extern Hero g_hero;
extern u8 gSpecialItems[];
extern int pad0_pressed;
extern int queued_dialogue_id;
extern char voice_pool[];
extern Moby *level_mobys_q MACRO_ADDR;
extern float blarg_camera_pos[];
extern unsigned char saved_mission_state[];
extern s32 g_current_level_index MACRO_ADDR;
extern int level_game_mode_q MACRO_ADDR;
extern int blarg_frame_count MACRO_ADDR;

extern int truncate_float_to_s32(float);
extern void hide_moby_group(int group);
extern void queue_moby_dialogue_line(Moby *moby, int which);
extern void shuttle_set_too_late(Moby *shuttle);
extern void red_button_open_cover(Moby *button);
/* What get_red_button_sequence_status returns: the button is not pressed, it is pressed, its scene is over */
enum RedButtonStatus { BUTTON_SEQUENCE_WAITS = 0, BUTTON_SEQUENCE_RUNS = 1, BUTTON_SEQUENCE_IS_OVER = 2 };
extern s32 get_red_button_sequence_status(const Moby *button);
extern void emit_red_button_particle_burst(int unused, void *pos);
extern void activate_listed_spark_emitters(int group);

/*
 * ---- Meshes with two textures ----
 *
 * Glass (assumed) of the station, drawn by dual_texture_mesh_update of hangar_door_and_gas_vents.c. Where they are
 * (measured): 50 quads are a half circle of windows by the dock, 58 are a round bay there and one window in the room of
 * the red button, 864 are the tube around the grind rail from Fred back to the dock.
 */

extern CameraSystem l06_camera;
extern int dual_texture_mesh_blend_color_a_selector_gp SDATA(dual_texture_mesh_blend_color_a_selector_gp);
extern int dual_texture_mesh_blend_color_b_selector_gp SDATA(dual_texture_mesh_blend_color_b_selector_gp);
extern int dual_texture_mesh_blend_alpha_c_selector_gp SDATA(dual_texture_mesh_blend_alpha_c_selector_gp);
extern int dual_texture_mesh_blend_color_d_selector_gp SDATA(dual_texture_mesh_blend_color_d_selector_gp);
extern int dual_texture_mesh_blend_fixed_alpha_gp SDATA(dual_texture_mesh_blend_fixed_alpha_gp);
extern int dual_texture_mesh_first_pass_texture_index_gp SDATA(dual_texture_mesh_first_pass_texture_index_gp);
extern unsigned int l06_dual_texture_mesh_first_pass_vertex_color SDATA(l06_dual_texture_mesh_first_pass_vertex_color);
extern int dual_texture_mesh_second_pass_vertex_color_gp SDATA(dual_texture_mesh_second_pass_vertex_color_gp);
extern float dual_texture_mesh_position_scale_gp SDATA(dual_texture_mesh_position_scale_gp);
extern float dual_texture_mesh_first_pass_u_offset_multiplier_gp
    SDATA(dual_texture_mesh_first_pass_u_offset_multiplier_gp);
extern float dual_texture_mesh_first_pass_v_offset_multiplier_gp
    SDATA(dual_texture_mesh_first_pass_v_offset_multiplier_gp);
extern float dual_mesh50_uvs[][2];
extern short dual_mesh50_corner_indices[][4][2];
extern float dual_mesh50_verts[][4];
extern char dual_mesh50_centers[][16];
extern char dual_mesh50_normals[][16];

/*
 * Draws a mesh of 50 quads twice, with two textures. The first one slides as the camera turns.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002fd1a0.c, FUN_L06_002fd1a0.
 */
void draw_dual_texture_50_quad_mesh(void) {
    CornerQuad first, second;
    float matrix[4][4] __attribute__((aligned(16)));
    float to_quad[4] __attribute__((aligned(16)));
    float center[4] __attribute__((aligned(16)));
    float slide_u = dual_texture_mesh_first_pass_u_offset_multiplier_gp * l06_camera.rot.f[2];
    float slide_v = dual_texture_mesh_first_pass_v_offset_multiplier_gp * l06_camera.rot.f[1];
    void *matrix_ptr;
    long flags;
    int i, j;

    long tex = GetEffectTex(dual_texture_mesh_first_pass_texture_index_gp);
    first.tex0 = tex;
    second.tex0 = GetEffectTex(42);
    second.tex1 = GS_TEX1_SMOOTH;
    first.tex1 = GS_TEX1_SMOOTH;
    flags = (long)dual_texture_mesh_blend_color_a_selector_gp;
    flags |= (long)dual_texture_mesh_blend_color_b_selector_gp << 2;
    flags |= (long)dual_texture_mesh_blend_alpha_c_selector_gp << 4;
    flags |= (long)dual_texture_mesh_blend_color_d_selector_gp << 6;
    flags |= (long)dual_texture_mesh_blend_fixed_alpha_gp << 32;
    second.alpha = flags;
    first.alpha = flags;
    second.clamp = GS_CLAMP_REPEAT;
    first.clamp = GS_CLAMP_REPEAT;
    matrix_ptr = matrix;
    set_identity_matrix(matrix);
    first.color[0] = first.color[1] = first.color[2] = first.color[3] = l06_dual_texture_mesh_first_pass_vertex_color;
    second.color[0] = second.color[1] = second.color[2] = second.color[3] =
        dual_texture_mesh_second_pass_vertex_color_gp;
    i = 0;
    do {
        FastVecScale(center, dual_mesh50_centers[i], dual_texture_mesh_position_scale_gp);
        transform_vector(center, center, matrix);
        FastVecSub(to_quad, center, blarg_camera_pos);
        vec_scale_to_length(to_quad, to_quad, 1.0f);
        transform_vector_by_basis(center, dual_mesh50_normals[i], matrix_ptr);
        /* The result is not used, so quads that face away are drawn too. */
        FastVecDot(to_quad, center);
        j = 0;
        do {
            int vert = dual_mesh50_corner_indices[i][j][0];
            int corner_uv = dual_mesh50_corner_indices[i][j][1];
            float u, v;
            qcopy(&first.corner[j], dual_mesh50_verts[vert]);
            qcopy(&second.corner[j], &first.corner[j]);
            u = dual_mesh50_uvs[corner_uv][0];
            v = dual_mesh50_uvs[corner_uv][1];
            first.uv[j][0] = u + slide_u;
            first.uv[j][1] = v + slide_v;
            second.uv[j][0] = u;
            second.uv[j][1] = v;
            j++;
        } while (j < 4);
        draw_world_quad(&first, matrix, 0);
        draw_world_quad(&second, matrix, 0);
        i++;
    } while (i < 50);
}

extern short dual_mesh58_corner_indices[][4][2];
extern float dual_mesh58_uvs[][2];
extern float dual_mesh58_verts[][4];
extern char dual_mesh58_centers[][16];
extern char dual_mesh58_normals[][16];

/*
 * As draw_dual_texture_50_quad_mesh, for a mesh of 58 quads. Quads that face away from the camera are left out.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002fd1a0.c, FUN_L06_002fd460.
 */
void draw_dual_texture_58_quad_mesh(void) {
    CornerQuad first, second;
    float matrix[4][4] __attribute__((aligned(16)));
    float to_quad[4] __attribute__((aligned(16)));
    float center[4] __attribute__((aligned(16)));
    void *matrix_ptr;
    float slide_u = dual_texture_mesh_first_pass_u_offset_multiplier_gp * l06_camera.rot.f[2];
    float slide_v = dual_texture_mesh_first_pass_v_offset_multiplier_gp * l06_camera.rot.f[1];
    long flags;
    int i, j;
    float facing;

    first.tex0 = GetEffectTex(dual_texture_mesh_first_pass_texture_index_gp);
    second.tex0 = GetEffectTex(42);
    matrix_ptr = matrix;
    flags = (long)dual_texture_mesh_blend_color_a_selector_gp | (long)dual_texture_mesh_blend_color_b_selector_gp << 2 |
            (long)dual_texture_mesh_blend_alpha_c_selector_gp << 4 |
            (long)dual_texture_mesh_blend_color_d_selector_gp << 6 | (long)dual_texture_mesh_blend_fixed_alpha_gp << 32;
    second.alpha = flags;
    first.alpha = flags;
    second.tex1 = GS_TEX1_SMOOTH;
    first.tex1 = GS_TEX1_SMOOTH;
    second.clamp = GS_CLAMP_REPEAT;
    first.clamp = GS_CLAMP_REPEAT;
    set_identity_matrix(matrix_ptr);
    first.color[3] = l06_dual_texture_mesh_first_pass_vertex_color;
    first.color[2] = l06_dual_texture_mesh_first_pass_vertex_color;
    first.color[1] = l06_dual_texture_mesh_first_pass_vertex_color;
    first.color[0] = l06_dual_texture_mesh_first_pass_vertex_color;
    second.color[3] = dual_texture_mesh_second_pass_vertex_color_gp;
    second.color[2] = dual_texture_mesh_second_pass_vertex_color_gp;
    second.color[1] = dual_texture_mesh_second_pass_vertex_color_gp;
    second.color[0] = dual_texture_mesh_second_pass_vertex_color_gp;
    i = 0;
    do {
        FastVecScale(center, dual_mesh58_centers[i], dual_texture_mesh_position_scale_gp);
        transform_vector(center, center, matrix);
        FastVecSub(to_quad, center, blarg_camera_pos);
        vec_scale_to_length(to_quad, to_quad, 1.0f);
        transform_vector_by_basis(center, dual_mesh58_normals[i], matrix_ptr);
        facing = FastVecDot(to_quad, center);
        if (facing > 0.0f)
            goto next;
        {
            j = 0;
            do {
                int vert = dual_mesh58_corner_indices[i][j][0];
                int corner_uv = dual_mesh58_corner_indices[i][j][1];
                float u, v;
                FastVecScale(&first.corner[j], dual_mesh58_verts[vert], dual_texture_mesh_position_scale_gp);
                qcopy(&second.corner[j], &first.corner[j]);
                u = dual_mesh58_uvs[corner_uv][0];
                v = dual_mesh58_uvs[corner_uv][1];
                first.uv[j][0] = u + slide_u;
                first.uv[j][1] = v + slide_v;
                second.uv[j][0] = u;
                second.uv[j][1] = v;
                j++;
            } while (j < 4);
            draw_world_quad(&first, matrix, 0);
            draw_world_quad(&second, matrix, 0);
        }
    next:
        i++;
    } while (i < 58);
}

extern short dual_mesh864_corner_indices[][4][2];
extern float dual_mesh864_uvs[][2];
extern float dual_mesh864_verts[][4];
extern char dual_mesh864_centers[][16];
extern char dual_mesh864_normals[][16];

/*
 * As draw_dual_texture_50_quad_mesh, for a mesh of 864 quads.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002fd1a0.c, FUN_L06_002fd748.
 */
void draw_dual_texture_864_quad_mesh(void) {
    CornerQuad first, second;
    float matrix[4][4] __attribute__((aligned(16)));
    float to_quad[4] __attribute__((aligned(16)));
    float center[4] __attribute__((aligned(16)));
    void *matrix_ptr;
    float slide_u = dual_texture_mesh_first_pass_u_offset_multiplier_gp * l06_camera.rot.f[2];
    float slide_v = dual_texture_mesh_first_pass_v_offset_multiplier_gp * l06_camera.rot.f[1];
    long flags;
    int i, j;
    float facing;

    first.tex0 = GetEffectTex(dual_texture_mesh_first_pass_texture_index_gp);
    second.tex0 = GetEffectTex(42);
    matrix_ptr = matrix;
    flags = (long)dual_texture_mesh_blend_color_a_selector_gp | (long)dual_texture_mesh_blend_color_b_selector_gp << 2 |
            (long)dual_texture_mesh_blend_alpha_c_selector_gp << 4 |
            (long)dual_texture_mesh_blend_color_d_selector_gp << 6 | (long)dual_texture_mesh_blend_fixed_alpha_gp << 32;
    second.alpha = flags;
    first.alpha = flags;
    second.tex1 = GS_TEX1_SMOOTH;
    first.tex1 = GS_TEX1_SMOOTH;
    second.clamp = GS_CLAMP_REPEAT;
    first.clamp = GS_CLAMP_REPEAT;
    set_identity_matrix(matrix_ptr);
    first.color[3] = l06_dual_texture_mesh_first_pass_vertex_color;
    first.color[2] = l06_dual_texture_mesh_first_pass_vertex_color;
    first.color[1] = l06_dual_texture_mesh_first_pass_vertex_color;
    first.color[0] = l06_dual_texture_mesh_first_pass_vertex_color;
    second.color[3] = dual_texture_mesh_second_pass_vertex_color_gp;
    second.color[2] = dual_texture_mesh_second_pass_vertex_color_gp;
    second.color[1] = dual_texture_mesh_second_pass_vertex_color_gp;
    second.color[0] = dual_texture_mesh_second_pass_vertex_color_gp;
    i = 0;
    do {
        FastVecScale(center, dual_mesh864_centers[i], dual_texture_mesh_position_scale_gp);
        transform_vector(center, center, matrix);
        FastVecSub(to_quad, center, blarg_camera_pos);
        vec_scale_to_length(to_quad, to_quad, 1.0f);
        transform_vector_by_basis(center, dual_mesh864_normals[i], matrix_ptr);
        facing = FastVecDot(to_quad, center);
        if (!(facing > 0.0f)) {
            j = 0;
            do {
                int vert = dual_mesh864_corner_indices[i][j][0];
                int corner_uv = dual_mesh864_corner_indices[i][j][1];
                float u, v;
                FastVecScale(&first.corner[j], dual_mesh864_verts[vert], dual_texture_mesh_position_scale_gp);
                qcopy(&second.corner[j], &first.corner[j]);
                u = dual_mesh864_uvs[corner_uv][0];
                v = dual_mesh864_uvs[corner_uv][1];
                first.uv[j][0] = u + slide_u;
                first.uv[j][1] = v + slide_v;
                second.uv[j][0] = u;
                second.uv[j][1] = v;
                j++;
            } while (j < 4);
            draw_world_quad(&first, matrix, 0);
            draw_world_quad(&second, matrix, 0);
        }
        i++;
    } while (i < 864);
}

/* ---- Frog spawner ---- */

struct FrogSpawnerVars {
    s32 group; /* 0x00: the frogs, -1 none */
    s32 cuboid; /* 0x04: opens when the hero is in it */
    s32 timer; /* 0x08: until the next frog */
};

/* Moby.state of a frog spawner. */
enum { FROG_SPAWNER_WAITS = 0, FROG_SPAWNER_OPENS = 1, FROG_SPAWNER_RELEASES = 2, FROG_SPAWNER_EMPTY = 3 };

/* Opens when the hero enters its cuboid, then wakes the waiting frogs of its group, one every 20 ticks. */
void frog_spawner_update(Moby *m) {
    struct FrogSpawnerVars *vars = (struct FrogSpawnerVars *)m->pvars;
    switch (m->state) {
        case FROG_SPAWNER_WAITS:
            if (vars->cuboid >= 0 && is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid)) {
                m->state = FROG_SPAWNER_OPENS;
                if (m->next_seq != 1) {
                    MobyBlendAnimation(m, 1, 0, 5);
                }
            }
            break;
        case FROG_SPAWNER_OPENS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->group >= 0) {
                    m->state = FROG_SPAWNER_RELEASES;
                } else {
                    m->state = FROG_SPAWNER_EMPTY;
                }
                if (m->next_seq != 2) {
                    MobyBlendAnimation(m, 2, 0, 5);
                }
            }
            break;
        case FROG_SPAWNER_RELEASES:
            if (fast_dec_timer(&vars->timer)) {
                float found = 0.0f;
                /* A group ends with a negative entry, which is a moby too: here and in the loops below. */
                short *list = blarg_moby_groups[vars->group];
                if (list != 0) {
                    short *p = list;
                    void *pos = &m->pos;
                    do {
                        if (frog_drop_at(&level_mobys_q[*(u16 *)p & 0x7FFF], pos)) {
                            found = 1.0f;
                            break;
                        }
                    } while (*p++ >= 0);
                }
                if (found != 0.0f) {
                    vars->timer = scale_ticks(20);
                } else {
                    m->state = FROG_SPAWNER_EMPTY;
                }
            }
            break;
    }
}

/* Moby.state of the commandos in hide_moby_group: they have no code for it */
#define COMMANDO_IS_HIDDEN 17

/* Hides every living moby of a group and turns off its collision, so nothing can hit or target it. */
void hide_moby_group(int group) {
    short *p = blarg_moby_groups[group];
    if (p != 0) {
        do {
            Moby *moby = &level_mobys_q[*p & 0x7FFF];
            if (moby->state < MOBY_GONE - 1) {
                unsigned short flags = moby->flags;
                moby->state = COMMANDO_IS_HIDDEN;
                flags |= MOBY_HIDDEN;
                moby->collision = 0;
                flags &= ~MOBY_IS_TARGET;
                moby->flags = flags;
            }
        } while (*p++ >= 0);
    }
}

/* ---- Containment tube ---- */

struct ContainmentTubeVars {
    s32 variant; /* 0x00: which of the two meshes the glass has */
    s32 is_whole; /* 0x04 */
    s32 energy_sphere; /* 0x08: a holder; its command is 1 once its sphere is destroyed. -1 none */
    s32 hero_cuboid; /* 0x0C: moved to the hero once, then -1; the snapper wakes when the hero is in it */
    s32 stand_cuboid; /* 0x10: where the hero stands while the camera shows the tube */
    s32 camera_cuboid; /* 0x14 */
    f32 camera_blend; /* 0x18: 0 at the tube, 1 behind the hero */
    f32 camera_blend_velocity; /* 0x1C */
    s32 contents; /* 0x20: the snapper, -1 none; both tubes of the level have one (measured) */
    s32 timer; /* 0x24 */
};

/* Moby.state of a containment tube. */
enum { TUBE_SETUP = 0, TUBE_WAITS = 1, TUBE_FADES = 2, TUBE_IS_WATCHED = 3, TUBE_BROKE_FAR_AWAY = 4, TUBE_DONE = 5 };

/*
 * A cuboid by its address. KEPT: containment_tube_update and ShuttleUpdate add the address up in whole numbers, because
 * an index reads the table again after each call.
 */
#define CUBOID_AT(address) ((LevelCuboid *)(address))

#define TUBE_SHARDS 50

extern LevelCuboid *blarg_cuboids MACRO_ADDR;
extern float blarg_fade_level MACRO_ADDR;

extern void containment_tube_break(Moby *tube, int burst);

extern void draw_tube_glass(void);
extern void draw_broken_tube_glass(void);

extern int scripted_camera_sequence_active MACRO_ADDR;
extern int scripted_camera_sequence_mode MACRO_ADDR;
extern float blarg_tube_scale SDATA(blarg_tube_scale);
extern int blarg_tube_fade_ticks SDATA(blarg_tube_fade_ticks);
extern float blarg_tube_camera_pitch_deg SDATA(blarg_tube_camera_pitch_deg);
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern char hero_globals_base[];
/*
 * A glass tube with an alien snapper in it, which breaks when its energy sphere is hit. With the hero within 32 units a
 * camera shows how the snapper breaks out, and goes back to the hero.
 */
void containment_tube_update(Moby *moby) {
    struct ContainmentTubeVars *vars = (struct ContainmentTubeVars *)moby->pvars;
    float pos[4], rot[4], tube_rot[4], hero_rot[4], offset[4];

    moby->scale = moby->pclass->scale * blarg_tube_scale;
    switch (moby->state) {
        case TUBE_SETUP:
            vars->is_whole = 1;
            moby->state = TUBE_WAITS;
            break;
        case TUBE_WAITS:
            /* A tube with a snapper waits for the sphere, an empty one does not. */
            if ((vars->energy_sphere < 0 || level_mobys_q[vars->energy_sphere].command == 0) && vars->contents != -1) {
                break;
            }
            if (vec_distance_xy(&moby->pos, VIA_BASE(hero_pos)) < 32.0f) {
                moby->state = TUBE_FADES;
                vars->timer = scale_ticks(30);
            } else {
                containment_tube_break(moby, vars->contents != -1);
                moby->state = TUBE_BROKE_FAR_AWAY;
            }
            break;
        case TUBE_FADES:
            if (fast_dec_timer(&vars->timer)) {
                moby->state = TUBE_IS_WATCHED;
                scripted_camera_sequence_active = 1;
                scripted_camera_sequence_mode = 18;
                {
                    int cuboid;
                    int base;
                    cuboid = vars->camera_cuboid;
                    cuboid <<= 7;
                    base = (int)blarg_cuboids;
                    qcopy(pos, &CUBOID_AT(cuboid + base)->pos);
                    qcopy(rot, &CUBOID_AT(cuboid + base)->rot);
                }
                pose_camera_start(pos, rot, POSE_CAMERA_SNAP, scale_ticks(300), 0);
                pose_camera_set_springs(0.001f, 1.0f, 1.0f, 0.001f, 1.0f, 1.0f);
                set_camera_position(pos);
                set_camera_rotation(rot);
                vars->camera_blend = 0.0f;
                /* The hero stands with his face to the tube. */
                blarg_cuboids[vars->stand_cuboid].rot.f[2] =
                    fast_atan2(moby->pos.x - blarg_cuboids[vars->stand_cuboid].pos.f[0],
                               moby->pos.y - blarg_cuboids[vars->stand_cuboid].pos.f[1]);
                place_hero(&blarg_cuboids[vars->stand_cuboid].pos, &blarg_cuboids[vars->stand_cuboid].rot,
                           HERO_STATE_STAND_STILL, 0);
            }
            if (vars->timer < blarg_tube_fade_ticks) {
                blarg_fade_level = 1.0f - IntToFloat(vars->timer) / (float)blarg_tube_fade_ticks;
            }
            break;
        case TUBE_IS_WATCHED:
            if (vars->timer < blarg_tube_fade_ticks) {
                vars->timer++;
                blarg_fade_level = 1.0f - IntToFloat(vars->timer) / (float)blarg_tube_fade_ticks;
            }
            if (vars->camera_blend >= 0.99999f) {
                moby->state = TUBE_DONE;
                HeroL06_TrySetMoveState(HERO_STATE_IDLE, 0);
                pose_camera_end(2);
                scripted_camera_sequence_active = 0;
            } else {
                /* This wakes the snapper. */
                if (vars->camera_blend >= 0.05f && vars->hero_cuboid >= 0) {
                    {
                        int cuboid;
                        int base;
                        cuboid = vars->hero_cuboid;
                        cuboid <<= 7;
                        base = (int)blarg_cuboids;
                        qcopy(&CUBOID_AT(cuboid + base)->pos, VIA_BASE(hero_pos));
                        CUBOID_AT(cuboid + base)->pos.f[2] -= 0.5f;
                    }
                    vars->hero_cuboid = -1;
                }
                /*
                 * The snapper has moved: it breaks the glass.
                 * BUG: an empty tube gets here too when the hero is near, and then reads the moby before the first one.
                 */
                if (vars->is_whole == 1 && vec_distance_xy(&moby->pos, &level_mobys_q[vars->contents].pos) > 0.1f) {
                    Moby_PlaySound(0, 0, (int)moby);
                    containment_tube_break(moby, 1);
                }
                ApproachWithVelocity(&vars->camera_blend, &vars->camera_blend_velocity, 1.0f, g_frame_time_sq,
                                     g_frame_time_sq, g_frame_time * 1.5f);
                /* The camera goes from the tube to 2 units behind the hero. rot is that place, hero_rot its angles. */
                {
                    int cuboid;
                    int base;
                    cuboid = vars->camera_cuboid;
                    cuboid <<= 7;
                    base = (int)blarg_cuboids;
                    qcopy(pos, &CUBOID_AT(cuboid + base)->pos);
                    qcopy(tube_rot, &CUBOID_AT(cuboid + base)->rot);
                }
                tube_rot[0] = blarg_tube_camera_pitch_deg * DEG_TO_RAD;
                qcopy(rot, VIA_BASE(hero_pos));
                qcopy(hero_rot, VIA_BASE(hero_motion_rotation_for_local_pivot));
                hero_rot[1] = tube_rot[1];
                vec_scale_to_length(offset, VIA_BASE(g_hero), -2.0f); /* the first row of his matrix: where he looks */
                FastVecAdd(rot, rot, offset);
                rot[2] += 0.85f;
                lerp_vector(pos, pos, rot, vars->camera_blend);
                lerp_vector(tube_rot, tube_rot, hero_rot, vars->camera_blend);
                set_camera_position(pos);
                set_camera_rotation(tube_rot);
            }
            break;
        case TUBE_BROKE_FAR_AWAY:
            if (vec_distance_xy(&moby->pos, VIA_BASE(hero_pos)) < 16.0f) {
                {
                    int cuboid;
                    int base;
                    cuboid = vars->hero_cuboid;
                    cuboid <<= 7;
                    base = (int)blarg_cuboids;
                    qcopy(&CUBOID_AT(cuboid + base)->pos, VIA_BASE(hero_pos));
                    CUBOID_AT(cuboid + base)->pos.f[2] -= 0.5f;
                }
                vars->hero_cuboid = -1;
                moby->state = TUBE_DONE;
            }
            break;
    }
    if (vars->is_whole != 0) {
        if (vars->variant != 0) {
            AddDrawCallback(draw_tube_glass, moby);
        } else {
            AddDrawCallback(draw_tube_glass_twin, moby);
        }
    } else {
        if (vars->variant != 0) {
            AddDrawCallback(draw_broken_tube_glass, moby);
        } else {
            AddDrawCallback(draw_broken_tube_glass_twin, moby);
        }
    }
}

extern float blarg_tube_base_z SDATA(blarg_tube_base_z);

/* Hides the tube and puts a broken one in its place. With burst it also throws glass shards. */
void containment_tube_break(Moby *tube, int burst) {
    Moby *broken;
    float pos[4];
    float velocity[4];
    int i;
    ((struct ContainmentTubeVars *)tube->pvars)->is_whole = 0;
    broken = CreateMoby(MOBY_CLASS_CONTAINMENT_TUBE_BROKEN);
    broken->draw_dist = 64;
    broken->visible = 1;
    broken->spawn_frame = tube->spawn_frame;
    broken->flags = tube->flags;
    qcopy(&broken->pos, &tube->pos);
    qcopy(&broken->rot, &tube->rot);
    broken->scale = tube->scale;
    moby_build_matrix(broken);
    tube->flags |= MOBY_HIDDEN;
    if (burst != 0) {
        for (i = 0; i < TUBE_SHARDS; i++) {
            float speed = random_float_between(1.0f, 6.0f) * g_frame_time;
            float angle = random_angle_radians();
            float x = FastCos(angle);
            float y;
            velocity[0] = x + x;
            y = FastSin(angle);
            velocity[1] = y + y;
            velocity[2] = 0.0f;
            FastVecAdd(pos, &tube->pos, velocity);
            pos[2] += random_float_between(blarg_tube_base_z + 0.5f, blarg_tube_base_z + 4.5f);
            vec_scale_to_length(velocity, velocity, speed);
            spawn_spinning_moby_fragment(tube, pos, velocity);
        }
    }
}

/* A corner of a quad of a tube: rows of the vertex table and of the texture table. */
typedef struct TubeCorner {
    s16 vert;
    s16 uv;
} TubeCorner;

extern int blarg_tube_alpha_a SDATA(blarg_tube_alpha_a);
extern int blarg_tube_alpha_b SDATA(blarg_tube_alpha_b);
extern int blarg_tube_alpha_c SDATA(blarg_tube_alpha_c);
extern int blarg_tube_alpha_d SDATA(blarg_tube_alpha_d);
extern int blarg_tube_texture SDATA(blarg_tube_texture);
extern int blarg_tube_alpha_fix SDATA(blarg_tube_alpha_fix);
extern unsigned int blarg_tube_color SDATA(blarg_tube_color);
extern float blarg_tube_mesh_scale SDATA(blarg_tube_mesh_scale);
extern QuadCorner blarg_tube_mesh64_verts[];
extern TubeCorner blarg_tube_mesh64_corner_indices[];
extern float blarg_tube_mesh64_uvs[][2];

/*
 * Draws the glass that is left of a broken tube: 64 quads.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002fd1a0.c, FUN_L06_003003f0.
 */
void draw_broken_tube_glass(void) {
    CornerQuad quad;
    float matrix[4][4];
    unsigned int color;
    int i, j, uv_row;
    TubeCorner *corner;

    quad.tex0 = GetEffectTex(blarg_tube_texture);
    quad.alpha = (long)blarg_tube_alpha_a | ((long)blarg_tube_alpha_b << 2) | ((long)blarg_tube_alpha_c << 4) |
                 ((long)blarg_tube_alpha_d << 6) | ((long)blarg_tube_alpha_fix << 32);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    set_identity_matrix(matrix);
    color = blarg_tube_color;
    matrix[3][2] = blarg_tube_base_z;
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    for (i = 0; i < 64; i++) {
        corner = &blarg_tube_mesh64_corner_indices[i * 4];
        for (j = 0; j < 4; j++) {
            uv_row = corner->uv;
            FastVecScale(&quad.corner[j], &blarg_tube_mesh64_verts[corner->vert], blarg_tube_mesh_scale);
            corner++;
            quad.uv[j][0] = blarg_tube_mesh64_uvs[uv_row][0];
            quad.uv[j][1] = blarg_tube_mesh64_uvs[uv_row][1];
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

extern QuadCorner blarg_tube_mesh96_centers[];
extern QuadCorner blarg_tube_mesh96_normals[];
extern QuadCorner blarg_tube_mesh96_verts[];
extern float blarg_tube_mesh96_uvs[][2];
extern short blarg_tube_mesh96_corner_indices[][4][2];

/*
 * Draws the glass of a whole tube: 96 quads, without those that face away from the camera.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002fd1a0.c, FUN_L06_00300720.
 */
void draw_tube_glass(void) {
    CornerQuad quad;
    float matrix[4][4];
    float to_quad[4] __attribute__((aligned(16)));
    float center[4] __attribute__((aligned(16)));
    float *matrix_ptr;
    int i;
    int j;

    quad.tex0 = GetEffectTex(blarg_tube_texture);
    matrix_ptr = matrix[0];
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = blarg_tube_alpha_a | (long)blarg_tube_alpha_b << 2;
    quad.alpha |= (long)blarg_tube_alpha_c << 4;
    quad.alpha |= (long)blarg_tube_alpha_d << 6;
    quad.alpha |= (long)blarg_tube_alpha_fix << 32;
    quad.clamp = GS_CLAMP_REPEAT;
    set_identity_matrix(matrix_ptr);
    matrix[3][2] = blarg_tube_base_z;
    quad.color[3] = blarg_tube_color;
    quad.color[2] = blarg_tube_color;
    quad.color[1] = blarg_tube_color;
    quad.color[0] = blarg_tube_color;
    for (i = 0; i < 96; i++) {
        FastVecScale(center, &blarg_tube_mesh96_centers[i], blarg_tube_mesh_scale);
        transform_vector(center, center, matrix);
        FastVecSub(to_quad, center, blarg_camera_pos);
        vec_scale_to_length(to_quad, to_quad, 1.0f);
        transform_vector_by_basis(center, &blarg_tube_mesh96_normals[i], matrix_ptr);
        if (FastVecDot(to_quad, center) > 0.0f)
            continue;
        for (j = 0; j < 4; j++) {
            int vert = blarg_tube_mesh96_corner_indices[i][j][0];
            int uv_row = blarg_tube_mesh96_corner_indices[i][j][1];
            FastVecScale(&quad.corner[j], &blarg_tube_mesh96_verts[vert], blarg_tube_mesh_scale);
            quad.uv[j][0] = blarg_tube_mesh96_uvs[uv_row][0];
            quad.uv[j][1] = blarg_tube_mesh96_uvs[uv_row][1];
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

extern float warship_bob_height SDATA(warship_bob_height);

/* ---- Warship pieces ---- */

#define WARSHIP_BOB_FRAMES 600

struct WarshipPieceVars {
    Vec4A vel; /* 0x00: w is the height it bobs around; while it drifts, above 1 the piece slows down */
    Vec4A spin; /* 0x10 */
};

/* Moby.state of a warship piece. */
enum { WARSHIP_PIECE_SETUP = 0, WARSHIP_PIECE_BOBS = 1, WARSHIP_PIECE_DRIFTS = 2 };

/* A part of the Blarg warship seen from outside. They bob together, and drift apart once the shuttle has left. */
void warship_piece_update(Moby *moby) {
    struct WarshipPieceVars *vars = (struct WarshipPieceVars *)moby->pvars;
    int state;
    if (vars == 0) {
        DeleteMoby(moby);
        return;
    }
    state = moby->state;
    switch (state) {
        case WARSHIP_PIECE_SETUP:
            moby->draw_dist = 512;
            moby->update_dist = 255;
            vars->vel.w = moby->pos.z;
            moby->state = WARSHIP_PIECE_BOBS;
            break;
        case WARSHIP_PIECE_BOBS:
            if (g_hero.state.current == HERO_STATE_STAND_STILL) {
                moby->pos.z = vars->vel.w;
            } else {
                float turn = IntToFloat(blarg_frame_count % WARSHIP_BOB_FRAMES) / (float)WARSHIP_BOB_FRAMES;
                float height = FastSin(turn * 6.28318f);
                moby->pos.z = vars->vel.w + warship_bob_height * height;
            }
            break;
        case WARSHIP_PIECE_DRIFTS:
            if (vars->vel.w > 1.0f)
                FastVecScale(&vars->vel, &vars->vel, 0.985f);
            FastVecAdd(&moby->pos, &moby->pos, &vars->vel);
            FastVecAdd(&moby->rot, &moby->rot, &vars->spin);
            /* The hero moves again: the scene is over. */
            if (g_hero.state.current != HERO_STATE_STAND_STILL)
                DeleteMoby(moby);
            break;
    }
}

/* Sends a warship piece off with a velocity and a spin. w of the velocity is no speed: above 1 the piece slows down. */
void warship_piece_start_drift(Moby *piece, void *vel, void *spin) {
    struct WarshipPieceVars *vars = (struct WarshipPieceVars *)piece->pvars;
    piece->state = WARSHIP_PIECE_DRIFTS;
    qcopy(&vars->vel, vel);
    qcopy(&vars->spin, spin);
}

/* ---- Fred, the scientist ---- */

struct FredVars {
    DialogState dialog; /* 0x000 */
    JointTurn head; /* 0x040 */
    JointTurn body; /* 0x0C0 */
    f32 idle_target[4]; /* 0x140: the place he looks at when the hero is not near */
    u8 pad_150[8];
    s32 look_at_hero_timer; /* 0x158: goes on after the hero stands still */
    s32 idle_look_timer; /* 0x15C: until he looks at another place */
    s32 rail_door; /* 0x160: to the grind rail, the way out that the camera shows */
    s32 dock_door; /* 0x164: to the shuttle */
    s32 talk_cuboid; /* 0x168: he calls the hero from farther away in it */
    s32 unk_16C; /* 0x16C: -1 in the level; nothing reads it */
    s32 frog_group; /* 0x170: he talks once they are dead */
    s16 start_delay; /* 0x174 */
    s16 stands_back; /* 0x176: 1 until he has talked: he stands 2 units behind his place */
    f32 camera_blend; /* 0x178 */
    f32 camera_blend_velocity; /* 0x17C */
};

/* A vector that is moved with one lq and sq. */
typedef float FredVec[4] __attribute__((aligned(16)));

/* Moby.state of Fred. */
enum {
    FRED_SETUP = 0,
    FRED_WAITS = 1,
    FRED_TALKS = 2,
    FRED_SHOWS_THE_WAY = 3, /* he is hidden from here on; ends with a fade to black */
    FRED_PICTURE_RETURNS = 4, /* from black */
    FRED_HIDDEN = 5 /* until the hero grinds */
};

/* The steps of his talk (DialogState.last_step). */
enum {
    FRED_STEP_HELLO = 0, /* always the first; it asks for nothing */
    FRED_STEP_TOO_POOR = 1, /* asks for the price of the Grindboots */
    FRED_STEP_SELLS_BOOTS = 2
};

extern char fred_dialogue_name[];
extern float g_frame_scale_sq MACRO_ADDR;
extern Camera *blarg_camera;
extern HelpState blarg_help_popup_state;
extern unsigned char gCheats[] MACRO_ADDR;
extern unsigned char race_gates_base[];
extern int fred_place_state;

/*
 * The scientist who sells the Grindboots to the hero. He waits until the frogs around him are dead and talks. Once the
 * boots are sold he is hidden, while the camera shows the way out, and deleted when the hero grinds away.
 */
void fred_update(Moby *moby) {
    struct FredVars *vars = (struct FredVars *)moby->pvars;
    float rate, head_rate;
    int tracking;
    attach_shared_manipulator_to_matching_class_moby(moby);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, blarg_camera_pos) < 24.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 19;
    }
    switch (moby->state) {
        case FRED_SETUP:
            /* He is gone once the hero has the Grindboots (items_acquired). */
            if (*(race_gates_base + 8) != 0)
                goto del;
            /*
             * The state of his place on the map: 0 until the hero has talked to him. A door that got one of the door
             * calls here and below, to open or to close, no longer opens when the hero comes near: it stays as it is
             * until the next call.
             */
            if (fred_place_state == MAP_POINT_NOTHING_YET) {
                if (moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(10));
                }
                vars->stands_back = 1;
                iris_door_close(&level_mobys_q[vars->dock_door]);
            } else {
                {
                    FredVec t;
                    vec_scale_to_length(t, &moby->rot_row0, 2.0f);
                    FastVecAdd(&moby->pos, &moby->pos, t);
                    moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
                    vars->stands_back = 0;
                }
            }
            vars->start_delay = scale_ticks(45);
            iris_door_close(&level_mobys_q[vars->rail_door]);
            vars->dialog.name = fred_dialogue_name;
            moby->state = FRED_WAITS;
            DialogRequest_Init(moby, &vars->dialog);
            break;
        case FRED_WAITS:
            if (vars->dialog.starts_itself == 1 && is_point_in_cuboid(&g_hero.motion.pos, vars->talk_cuboid) != 0) {
                vars->dialog.range = 16.0f;
            } else {
                vars->dialog.range = 3.7f;
            }
            if (frog_group_is_gone(vars->frog_group) != 0) {
                if (FastDecTimer(&vars->start_delay) != 0 && Npc_TryStartDialog(moby, &vars->dialog) != 0) {
                    moby->state = FRED_TALKS;
                    if (vars->stands_back != 0) {
                        FredVec t;
                        vec_scale_to_length(t, &moby->rot_row0, 2.0f);
                        FastVecAdd(&moby->pos, &moby->pos, t);
                        moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
                        vars->stands_back = 0;
                    }
                    set_hero_in_front_of_moby_after_scene(2.2f, moby);
                }
            }
            /* Lets out a hero who grinds here. He has no Grindboots yet, so it does not happen in play (assumed). */
            if (g_hero.state.control_mode == HERO_MODE_GRIND) {
                iris_door_open(&level_mobys_q[vars->rail_door]);
            }
            break;
        case FRED_TALKS:
            if (level_game_mode_q != GAME_MODE_CUTSCENE) {
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, scale_ticks(10));
                }
                /*
                 * The mission is only to find him. His first talk always ends at FRED_STEP_HELLO, so this comes before
                 * any sale. The hero may have to go for more bolts, so the dock opens.
                 */
                if (vars->dialog.last_step < FRED_STEP_SELLS_BOOTS) {
                    mission_set_done(moby->mission);
                    iris_door_open(&level_mobys_q[vars->dock_door]);
                    moby->state = FRED_WAITS;
                }
                if (vars->dialog.last_step == FRED_STEP_SELLS_BOOTS) {
                    grant_inventory_item(ITEM_GRINDBOOTS, 1);
                    memcard_Save(0, -1);
                    help_request(HELP_GOT_GRINDBOOTS, HELP_RECORD_GOT_GRINDBOOTS);
                    blarg_fade_level = 1.0f;
                    vars->camera_blend = 0.0f;
                    {
                        FredVec pos = {178.47f, 319.76f, 146.31f};
                        FredVec rot = {0.07f, 0.18f, -1.77f};
                        pose_camera_start(pos, rot, POSE_CAMERA_SNAP, 0, 0);
                    }
                    place_hero(&g_hero.motion.pos, &g_hero.motion.rot, HERO_STATE_STAND_STILL, 1);
                    iris_door_close(&level_mobys_q[vars->dock_door]);
                    moby->state = FRED_SHOWS_THE_WAY;
                    moby->visible = 0;
                    moby->flags |= MOBY_HIDDEN;
                    moby->collision = 0;
                }
            }
            break;
        case FRED_SHOWS_THE_WAY: {
            {
                FredVec camera_start_position = {178.47f, 319.76f, 146.31f};
                FredVec camera_end_position = {172.55f, 316.01f, 145.27f};
                FredVec camera_start_rotation = {0.07f, 0.18f, -1.77f};
                FredVec camera_end_rotation = {0.07f, 0.13f, -1.21f};
                FredVec pos;
                FredVec rot;
                ApproachWithVelocity(&vars->camera_blend, &vars->camera_blend_velocity, 1.0f, g_frame_time_sq * 0.1f,
                                     g_frame_time_sq * 0.1f, g_frame_time * 0.1f);
                if (vars->camera_blend > 0.1f) {
                    iris_door_open(&level_mobys_q[vars->rail_door]);
                }
                lerp_vector(pos, camera_start_position, camera_end_position, vars->camera_blend);
                rot[2] = FastAddRots(FastSubRots(camera_end_rotation[2], camera_start_rotation[2]) * vars->camera_blend,
                                     camera_start_rotation[2]);
                rot[1] = FastAddRots(FastSubRots(camera_end_rotation[1], camera_start_rotation[1]) * vars->camera_blend,
                                     camera_start_rotation[1]);
                rot[0] = FastAddRots(FastSubRots(camera_end_rotation[0], camera_start_rotation[0]) * vars->camera_blend,
                                     camera_start_rotation[0]);
                if (blarg_camera != 0 && blarg_camera->id != CAMERA_ID_POSE) {
                    pose_camera_start(camera_start_position, camera_start_rotation, POSE_CAMERA_SNAP, 0, 0);
                }
                set_camera_position(pos);
                set_camera_rotation(rot);
                if (vars->camera_blend >= 1.0f || (blarg_help_popup_state.state == HELP_CLOSED &&
                                                   blarg_help_popup_state.pending == -1 && vars->camera_blend > 0.2f)) {
                    ApproachValue(&blarg_fade_level, 1.0f, g_frame_time * 4.0f);
                } else {
                    ApproachValue(&blarg_fade_level, 0.0f, g_frame_time * 4.0f);
                }
                if (blarg_fade_level == 1.0f) {
                    place_hero(&g_hero.motion.pos, &g_hero.motion.rot, HERO_STATE_IDLE, 0);
                    pose_camera_end(0);
                    moby->state = FRED_PICTURE_RETURNS;
                }
            }
            break;
        }
        case FRED_PICTURE_RETURNS:
            ApproachValue(&blarg_fade_level, 0.0f, g_frame_time * 4.0f);
            if (blarg_fade_level == 0.0f) {
                moby->state = FRED_HIDDEN;
            }
            break;
        case FRED_HIDDEN:
            if (g_hero.state.control_mode == HERO_MODE_GRIND) {
                iris_door_open(&level_mobys_q[vars->dock_door]);
            del:
                DeleteMoby(moby);
                return;
            }
            break;
    }
    rate = 0.02f;
    head_rate = 0.3f;
    tracking = 0;
    {
        FredVec target;
        FredVec eye;
        FredVec delta;
        if (moby->next_seq == 0) {
            void *hero_pos = &g_hero.motion.pos;
            tracking = 1;
            if (vec_distance_xy(&moby->pos, hero_pos) < 8.0f &&
                FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - moby->pos.x,
                                                     g_hero.motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
                if (FastVecLength(&g_hero.motion.displacement) > 0.01f)
                    vars->look_at_hero_timer = scale_ticks(120);
                else
                    fast_dec_timer(&vars->look_at_hero_timer);
            } else if (vars->look_at_hero_timer) {
                vars->look_at_hero_timer = 0;
                qcopy(vars->idle_target, &g_hero.motion.body_center);
            }
            if (fast_dec_timer(&vars->idle_look_timer)) {
                float heading;
                /* 3 to 5 seconds. scale_by_frame_scale_sq(x) is x at 60 frames a second, like scale_ticks. */
                vars->idle_look_timer =
                    truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(180.0f, 300.0f)));
                heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                BuildSphericalOffset(vars->idle_target, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
                FastVecAdd(vars->idle_target, vars->idle_target, &moby->pos);
            }
            if (vars->look_at_hero_timer) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                head_rate = 0.3f;
            } else {
                qcopy(target, vars->idle_target);
            }
        }
        if (tracking) {
            float yaw;
            float pitch;
            qcopy(eye, &moby->pos);
            eye[2] += 1.0f;
            FastVecSub(delta, target, eye);
            yaw = FastSubRots(fast_atan2(delta[0], delta[1]), moby->rot.z);
            pitch = -fast_atan2(vector_length_xy(delta), delta[2]);
            if (yaw > DEG(90))
                yaw = DEG(90);
            else if (yaw < -DEG(90))
                yaw = -DEG(90);
            if (pitch > DEG(30))
                pitch = DEG(30);
            else if (pitch < -DEG(30))
                pitch = -DEG(30);
            vars->head.pitch = pitch;
            vars->head.yaw = yaw * 0.6f;
            vars->body.yaw = yaw * 0.4f;
        }
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS])
        vars->head.scale = 2.75f;
    update_joint_turn(moby, &vars->head, 0, rate * g_frame_scale_sq, head_rate * g_frame_scale_sq);
    update_joint_turn(moby, &vars->body, 2, rate * g_frame_scale_sq, head_rate * g_frame_scale_sq);
}

/* ---- Escape countdown ---- */

extern short dialogue_playback_phase NOT_SDA;
extern LevelPath *blarg_paths[];
extern float blarg_linked_sequence_camera_param_1 SDATA(blarg_linked_sequence_camera_param_1);
extern float blarg_linked_sequence_camera_param_2 SDATA(blarg_linked_sequence_camera_param_2);
extern float blarg_linked_sequence_camera_param_3 SDATA(blarg_linked_sequence_camera_param_3);
extern float blarg_linked_sequence_camera_param_4 SDATA(blarg_linked_sequence_camera_param_4);
extern float blarg_linked_sequence_camera_param_5 SDATA(blarg_linked_sequence_camera_param_5);
extern float blarg_linked_sequence_camera_param_6 SDATA(blarg_linked_sequence_camera_param_6);
extern float l06_linked_sequence_post_path_countdown_duration SDATA(l06_linked_sequence_post_path_countdown_duration);
extern float linked_sequence_exit_ramp_progress MACRO_ADDR;

/* The moby that runs the escape from the warship. */
struct CountdownVars {
    s32 vent_group; /* 0x00: gas vents, off until the escape */
    s32 snapper_group_1; /* 0x04: hidden until the escape */
    s32 snapper_group_2; /* 0x08: the same */
    s32 raised_cuboid; /* 0x0C: goes up by 10 when the escape starts; what it is for is not known */
    s32 commando_group; /* 0x10: gone when the escape starts */
    s32 frog_group_1; /* 0x14: wait to be let out */
    s32 frog_group_2; /* 0x18 */
    s32 guard_group; /* 0x1C: the button opens once they are dead */
    s32 split_door; /* 0x20 */
    s32 camera_path; /* 0x24: the way back to the shuttle */
    s32 hero_cuboid; /* 0x28: where the hero stands meanwhile */
    s32 red_button; /* 0x2C */
    s32 shuttle; /* 0x30 */
    s32 spark_group; /* 0x34: spark emitters on the way */
    s32 start_line[6]; /* 0x38: a voice line for each language, see queue_moby_dialogue_line */
    s32 hurry_line[6]; /* 0x50: when 15 of the 45 seconds are left */
    s32 random_line[3][6]; /* 0x68: one of three, when the time starts */
    s32 path_index; /* 0xB0 */
    s32 timer; /* 0xB4: frames that are left */
    f32 fade; /* 0xB8: 0 to 1 when the time is up */
    s32 fade_delay; /* 0xBC */
    s32 shake_timer; /* 0xC0: until the ship shakes again */
};

/* Moby.state of the escape countdown. */
enum {
    COUNTDOWN_SETUP = 0,
    COUNTDOWN_WAITS_FOR_BUTTON = 1,
    COUNTDOWN_BUTTON_SCENE = 2,
    COUNTDOWN_SHOWS_THE_WAY = 3,
    COUNTDOWN_COUNTS = 4,
    COUNTDOWN_TOO_LATE = 5,
    COUNTDOWN_ESCAPED = 6 /* the hero is aboard */
};

/* What queue_moby_dialogue_line says. */
enum { COUNTDOWN_LINE_START = 0, COUNTDOWN_LINE_RANDOM = 1, COUNTDOWN_LINE_HURRY = 2 };

/*
 * The escape from the warship: brings in other enemies, shows the way back in a camera flight, then counts down.
 * KEPT: three vectors for the whole function, qcopy_nc, the path read again, and fade and fade_delay as fields.
 */
void countdown_sequence_update(Moby *m) {
    struct CountdownVars *vars = (struct CountdownVars *)m->pvars;
    float point_a[4];
    float rot[4];
    float point_b[4];

    switch (m->state) {
        case COUNTDOWN_SETUP:
            if (saved_mission_state[m->mission + (g_current_level_index << 4)] != 0) {
                DeleteMoby(m);
                return;
            }
            /* State 4 turns the vents off, state 18 hides the snappers: neither state has code. */
            gas_vents_turn_off(vars->vent_group);
            moby_group_sleep(vars->snapper_group_1);
            moby_group_sleep(vars->snapper_group_2);
            m->state = COUNTDOWN_WAITS_FOR_BUTTON;
            m->update_dist = 255;
            return;
        case COUNTDOWN_WAITS_FOR_BUTTON:
            if (count_active_moby_group_members(vars->guard_group, -1) != 0)
                return;
            red_button_open_cover(&level_mobys_q[vars->red_button]);
            if (get_red_button_sequence_status(&level_mobys_q[vars->red_button]) != BUTTON_SEQUENCE_RUNS)
                return;
            m->state = COUNTDOWN_BUTTON_SCENE;
            queue_moby_dialogue_line(m, COUNTDOWN_LINE_START);
            return;
        case COUNTDOWN_BUTTON_SCENE:
            if (get_red_button_sequence_status(&level_mobys_q[vars->red_button]) != BUTTON_SEQUENCE_IS_OVER)
                return;
            m->state = COUNTDOWN_SHOWS_THE_WAY;
            vars->path_index = 1;
            request_music_track(6, 9);
            if (dialogue_playback_phase == STREAM_READY)
                continue_audio_stream_if_ready();
            /* The frogs hide until a spawner lets them out (state 15); vents and snappers start; the door opens (3). */
            hide_moby_group(vars->commando_group);
            frogs_wait_for_spawner(vars->frog_group_1);
            frogs_wait_for_spawner(vars->frog_group_2);
            gas_vents_turn_on(vars->vent_group);
            moby_group_wake(vars->snapper_group_1);
            moby_group_wake(vars->snapper_group_2);
            split_door_open(&level_mobys_q[vars->split_door]);
            blarg_cuboids[vars->raised_cuboid].pos.f[2] = blarg_cuboids[vars->raised_cuboid].pos.f[2] + 10.0f;
            {
                LevelPath *path = blarg_paths[vars->camera_path];
                float r2;
                qcopy(point_a, &path->points[1]);
                qcopy(point_b, &path->points[0]);
                clear_u64_value(rot);
                rot[2] = fast_atan2(point_b[0] - point_a[0], point_b[1] - point_a[1]);
                r2 = vec_distance_xy(point_a, point_b);
                rot[1] = -fast_atan2(r2, point_b[2] - point_a[2]);
                pose_camera_start(point_a, rot, POSE_CAMERA_EASE, scale_ticks(300), 0);
                pose_camera_set_springs(blarg_linked_sequence_camera_param_1, blarg_linked_sequence_camera_param_2,
                                        blarg_linked_sequence_camera_param_3, blarg_linked_sequence_camera_param_4,
                                        blarg_linked_sequence_camera_param_5, blarg_linked_sequence_camera_param_6);
                set_camera_position(point_a);
                set_camera_rotation(rot);
                {
                    LevelCuboid *place = &blarg_cuboids[vars->hero_cuboid];
                    place_hero(&place->pos, &place->rot, HERO_STATE_STAND_STILL, 0);
                }
            }
            return;
        case COUNTDOWN_SHOWS_THE_WAY: {
            int behind;
            int index;
            int next;
            float r;
            index = vars->path_index;
            qcopy_nc(point_b, &blarg_paths[vars->camera_path]->points[index]);
            next = index + 1;
            vars->path_index = next;
            if (next == blarg_paths[vars->camera_path]->count - 1) {
                m->state = COUNTDOWN_COUNTS;
                queue_moby_dialogue_line(m, COUNTDOWN_LINE_RANDOM);
                vars->timer =
                    truncate_float_to_s32(scale_by_frame_scale_sq(l06_linked_sequence_post_path_countdown_duration));
                pose_camera_end(2);
                HeroL06_TrySetMoveState(HERO_STATE_IDLE, 1);
                scripted_camera_sequence_active = 0;
                return;
            }
            activate_listed_spark_emitters(vars->spark_group);
            /* The camera flies backwards: it looks at the point that it passed 30 frames ago. */
            behind = vars->path_index - 30;
            if (behind < 0)
                behind = 0;
            qcopy(point_a, &blarg_paths[vars->camera_path]->points[behind]);
            clear_u64_value(rot);
            rot[2] = fast_atan2(point_a[0] - point_b[0], point_a[1] - point_b[1]);
            r = vec_distance_xy(point_b, point_a);
            rot[1] = -fast_atan2(r, point_a[2] - point_b[2]);
            set_camera_position(point_b);
            set_camera_rotation(rot);
            return;
        }
        case COUNTDOWN_COUNTS: {
            /* With 30 and with 5 seconds left a speech that waits goes on; with 15 left there is a new one. */
            int v = scale_ticks(1800);
            if (vars->timer == v) {
                if (dialogue_playback_phase == STREAM_READY)
                    continue_audio_stream_if_ready();
            } else {
                v = scale_ticks(900);
                if (vars->timer == v) {
                    queue_moby_dialogue_line(m, COUNTDOWN_LINE_HURRY);
                } else {
                    v = scale_ticks(300);
                    if (vars->timer == v && dialogue_playback_phase == STREAM_READY)
                        continue_audio_stream_if_ready();
                }
            }
            if (fast_dec_timer(&vars->shake_timer) != 0) {
                allocate_voice_for_group_entry(0, 0, (int)g_hero.moby);
                vars->shake_timer =
                    truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(480.0f, 600.0f)));
                l06_camera.shake[0].amplitude = 0.4f;
                l06_camera.shake[0].frames = scale_ticks(60);
            }
            if (level_game_mode_q == GAME_MODE_PLAY)
                AddDrawCallback(draw_pulsing_timer_display, m);
            /* The shuttle puts the hero in this state when it leaves: he is aboard. */
            if (g_hero.state.current == HERO_STATE_STAND_STILL) {
                m->state = COUNTDOWN_ESCAPED;
                return;
            }
            if (level_game_mode_q != GAME_MODE_PLAY)
                return;
            if (fast_dec_timer(&vars->timer) == 0)
                return;
            m->state = COUNTDOWN_TOO_LATE;
            vars->fade_delay = scale_ticks(15);
            vars->fade = 0.0f;
            shuttle_set_too_late(&level_mobys_q[vars->shuttle]);
            allocate_voice_for_group_entry(1, 0, (int)g_hero.moby);
            return;
        }
        case COUNTDOWN_TOO_LATE:
            if (vars->fade == 1.0f) {
                /*
                 * This makes the main loop load the level again. All mobys are new then, so the shuttle, the button and
                 * the countdown start over; the mission is not done yet.
                 */
                count_hero_death();
                linked_sequence_exit_ramp_progress = 0.0f;
                return;
            }
            if (fast_dec_timer(&vars->fade_delay) == 0)
                return;
            ApproachValue(&vars->fade, 1.0f, g_frame_time * 6.0f);
            linked_sequence_exit_ramp_progress = vars->fade;
            return;
        default:
            return;
    }
}

extern int g_game_language MACRO_ADDR;

/* Speech has the tracks from here on. */
#define SPEECH_FIRST_TRACK 20000

/* KEPT: three flags in a row, not an array of ints: each is addressed in its own way. */
extern short blarg_random_line_used;
extern int blarg_random_line_used_1 MACRO_ADDR;
extern int blarg_random_line_used_2 MACRO_ADDR;

/* Says a line of the countdown in the language of the game. The random one is a line that was not used yet. */
void queue_moby_dialogue_line(Moby *moby, int which) {
    int language = g_game_language;
    struct CountdownVars *vars;
    int id;
    int line;
    int i;
    /* No language has the number 1, so the lines are for English, French, German, Spanish and Italian. */
    if (language != 0)
        language = language - 1;
    vars = (struct CountdownVars *)moby->pvars;
    id = -1;
    switch (which) {
        case COUNTDOWN_LINE_START:
            id = vars->start_line[language];
            break;
        case COUNTDOWN_LINE_RANDOM:
            line = random_integer_below(3);
            for (i = 0; i < 4; i++) {
                if (((int *)&blarg_random_line_used)[line] == 0) {
                    ((int *)&blarg_random_line_used)[line] = 1;
                    break;
                }
                line = (line + 1) % 3;
                /* All three were used: start over. */
                if (i == 2) {
                    *(int *)&blarg_random_line_used = 0;
                    blarg_random_line_used_1 = 0;
                    blarg_random_line_used_2 = 0;
                }
            }
            id = vars->random_line[line][language];
            break;
        case COUNTDOWN_LINE_HURRY:
            id = vars->hurry_line[language];
            break;
    }
    if (id != -1)
        queued_dialogue_id = id + SPEECH_FIRST_TRACK;
}

/* ---- Shuttle ---- */

/* Where the shuttle stops. */
enum ShuttleStop { SHUTTLE_AT_DOCK = 0, SHUTTLE_AT_WARSHIP = 1, SHUTTLE_AT_SCIENTIST = 2 };

/* The rides, each with its own paths. */
enum ShuttleRoute {
    ROUTE_NONE = -1,
    ROUTE_DOCK_TO_WARSHIP = 0,
    ROUTE_WARSHIP_TO_DOCK = 1,
    ROUTE_ESCAPE = 2, /* from the warship to the dock, while it blows up */
    ROUTE_DOCK_TO_SCIENTIST = 3,
    ROUTE_SCIENTIST_TO_DOCK = 4,
    ROUTE_COUNT = 5
};

struct ShuttleVars {
    u8 pad_000[32];
    MobyRide ride; /* 0x020: for the hero on it */
    s32 camera_path[ROUTE_COUNT]; /* 0x060: w of a point is not a length here, but a mark or -1 */
    s32 look_path[ROUTE_COUNT]; /* 0x074: what the camera looks at */
    s32 ship_path[ROUTE_COUNT]; /* 0x088 */
    s32 offered_route; /* 0x09C: enum ShuttleRoute */
    s32 stop_cuboid[3]; /* 0x0A0: of each ShuttleStop */
    s32 hero_cuboid; /* 0x0AC: where the hero stands during a ride */
    f32 sway; /* 0x0B0: added to its yaw; goes from 0 to 180 degrees when 0.8 of a ride is over */
    f32 sway_velocity; /* 0x0B4 */
    u8 pad_0B8[4];
    s32 stop; /* 0x0BC: enum ShuttleStop; during a ride where it goes */
    s32 route; /* 0x0C0: enum ShuttleRoute of the ride */
    f32 start_scale; /* 0x0C4 */
    f32 end_scale; /* 0x0C8 */
    s32 piece_group; /* 0x0CC: the warship pieces */
    s32 explosion_cuboid[8]; /* 0x0D0 */
    s32 escape_cuboid; /* 0x0F0: the escape starts when the hero is in it */
    f32 progress; /* 0x0F4: of a ride, 0 to 1 */
    s32 warship_mission; /* 0x0F8 */
    s32 scientist_mission; /* 0x0FC */
    s32 call_cuboid[3]; /* 0x100: the shuttle comes to the scientist, the dock and the warship */
    s32 infobot; /* 0x10C */
    s32 leaves; /* 0x110: SHUTTLE_WAITS starts the ride, for SHUTTLE_ARMED in the next update */
    s32 escapes; /* 0x114: this ride is the escape */
};

/* Moby.state of the shuttle. */
enum {
    SHUTTLE_SETUP = 0,
    SHUTTLE_WAITS = 1,
    SHUTTLE_ARMED = 2, /* set by the red button: waits for the hero to start the escape */
    SHUTTLE_FLIES = 3,
    SHUTTLE_ARRIVED = 4,
    SHUTTLE_TOO_LATE = 5,
    SHUTTLE_INFOBOT_WAITS = 6,
    SHUTTLE_AFTER_MOVIE = 7, /* while the movie plays, and then what follows it */
    SHUTTLE_BEFORE_MOVIE = 8, /* while SCENE_TAKES_INFOBOT plays */
    SHUTTLE_AFTER_SCENE = 9 /* while SCENE_AFTER_MOVIE plays, and then the end */
};

/* The marks in w of the camera path: 0 to 7 is an explosion at that explosion_cuboid. */
#define SHUTTLE_MARK_EXPLOSIONS 8
#define SHUTTLE_MARK_WARSHIP_BREAKS 10

/* What follows when the hero takes the infobot. */
#define SCENE_TAKES_INFOBOT 12
#define MOVIE_OF_INFOBOT 5
#define SCENE_AFTER_MOVIE 5 /* only when the hero has the Hoverboard */

/* saved_mission_state: the mission is done. The other value is 0, the game stores nothing between them. */
#define MISSION_STATE_DONE 255

/* The help messages of the shuttle and the button share these places. */
#define SHUTTLE_HELP_SELECTOR 10
#define BUTTON_HELP_SELECTOR 4

/* KEPT: bytes that are declared as words, for the code of the reads. */
extern int gHelpDeskText MACRO_ADDR;
extern int gHelpDeskVoice MACRO_ADDR;
extern void update_shuttle_route_selection_and_prompt(Moby *moby);
extern void delete_warship_pieces(Moby *moby);
extern int update_shuttle_path_ride(Moby *moby, int route);
extern unsigned char menu_item_enabled_19[];
extern unsigned char gHaveMorphORay[];

extern int blarg_shown_help_message MACRO_ADDR;
extern int blarg_shuttle_at_warship MACRO_ADDR;
extern float shuttle_scale_at_warship SDATA(shuttle_scale_at_warship);
extern float shuttle_scale SDATA(shuttle_scale);
extern int shuttle_forced_return_requested_gp SDATA(shuttle_forced_return_requested_gp);
extern int shuttle_flash_requested SDATA(shuttle_flash_requested);
extern int shuttle_flash_ticks SDATA(shuttle_flash_ticks);
extern int l06_shuttle_projected_sprite_start_color SDATA(l06_shuttle_projected_sprite_start_color);
extern int l06_shuttle_projected_sprite_end_color SDATA(l06_shuttle_projected_sprite_end_color);

/*
 * The shuttle between the dock, the warship and the scientist: it offers a ride and flies it. After the escape it waits
 * at the dock until the hero comes to the infobot, and then plays its scene and movie.
 */
void ShuttleUpdate(Moby *moby) {
    struct ShuttleVars *vars = (struct ShuttleVars *)moby->pvars;
    float old_pos[4];
    float old_rot[4];
    float delta[4];
    float pos[4];
    float rot[4];
    float camera_pos[4];
    int route;
    int help_is_open;
    int forced;

    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    /* Its scale at every stop. The ride below sets its own, so shuttle_scale_at_warship counts only in flight. */
    moby->scale = moby->pclass->scale * shuttle_scale;
    /* A flash of light at the hero for 25 ticks. No code of the level asks for it (measured). */
    if (shuttle_flash_requested != 0) {
        shuttle_flash_requested = 0;
        /* KEPT: through a word of it, for the address. */
        *(VecQuad *)pos = *(VecQuad *)&g_hero.motion.body_center.i[0];
        spawn_timed_projected_sprite_effect((char *)pos, scale_ticks(shuttle_flash_ticks),
                                            l06_shuttle_projected_sprite_start_color,
                                            l06_shuttle_projected_sprite_end_color);
    }
    switch (moby->state) {
        case SHUTTLE_SETUP:
            blarg_shuttle_at_warship = 0;
            if (*(u8 *)(vars->warship_mission + (g_current_level_index << 4) + (int)saved_mission_state) ==
                MISSION_STATE_DONE) {
                delete_warship_pieces(moby);
            } else {
                menu_item_enabled_19[5] = 0; /* gSpecialItems[36]: the infobot is at the dock */
            }
            moby->update_dist = 255;
            moby->draw_dist = 128;
            moby->spawn_frame = g_hero.moby->spawn_frame;
            moby->state = SHUTTLE_WAITS;
            if (moby->next_seq != 2) {
                MobyBlendAnimation(moby, 2, 0, 0);
            }
            vars->stop = SHUTTLE_AT_DOCK;
            vars->route = ROUTE_DOCK_TO_WARSHIP;
            break;
        case SHUTTLE_WAITS:
            help_is_open = 0;
            if (*(u8 *)&gHelpDeskText != 0 || *(u8 *)&gHelpDeskVoice != 0) {
                if (blarg_help_popup_state.state != HELP_CLOSED || blarg_help_popup_state.pending != -1) {
                    help_is_open = 1;
                }
            }
            if ((help_is_open == 0 && g_hero.ground_moby == moby && g_hero.air_frames.s == 0) ||
                shuttle_forced_return_requested_gp != 0) {
                update_shuttle_route_selection_and_prompt(moby);
                /*
                 * No code of the level sets this request (measured), so it was for tests (assumed). It does not set
                 * `escapes`, so no infobot comes after it.
                 */
                forced = shuttle_forced_return_requested_gp;
                if (forced != 0 || ((pad0_pressed & PAD_TRIANGLE) &&
                                    blarg_shown_help_message == SHUTTLE_HELP_SELECTOR && vars->offered_route >= 0)) {
                    vars->leaves = 1;
                    blarg_shuttle_at_warship = 0;
                    if (forced != 0) {
                        vars->offered_route = ROUTE_ESCAPE;
                        shuttle_forced_return_requested_gp = 0;
                    }
                    switch (vars->offered_route) {
                        case ROUTE_DOCK_TO_WARSHIP:
                            vars->stop = SHUTTLE_AT_WARSHIP;
                            vars->start_scale = shuttle_scale;
                            vars->end_scale = shuttle_scale_at_warship;
                            vars->route = ROUTE_DOCK_TO_WARSHIP;
                            request_music_track(4, 8);
                            break;
                        case ROUTE_WARSHIP_TO_DOCK:
                            vars->route = ROUTE_WARSHIP_TO_DOCK;
                            vars->start_scale = shuttle_scale_at_warship;
                            vars->end_scale = shuttle_scale;
                            vars->stop = SHUTTLE_AT_DOCK;
                            request_music_track(0, 10);
                            break;
                        case ROUTE_ESCAPE:
                            vars->route = ROUTE_ESCAPE;
                            vars->start_scale = shuttle_scale_at_warship;
                            vars->end_scale = shuttle_scale;
                            vars->stop = SHUTTLE_AT_DOCK;
                            break;
                        case ROUTE_DOCK_TO_SCIENTIST:
                            vars->route = ROUTE_DOCK_TO_SCIENTIST;
                            vars->stop = SHUTTLE_AT_SCIENTIST;
                            vars->start_scale = shuttle_scale;
                            vars->end_scale = shuttle_scale;
                            break;
                        case ROUTE_SCIENTIST_TO_DOCK:
                            vars->route = ROUTE_SCIENTIST_TO_DOCK;
                            vars->stop = SHUTTLE_AT_DOCK;
                            vars->start_scale = shuttle_scale;
                            vars->end_scale = shuttle_scale;
                            break;
                    }
                }
            } else if (vars->leaves == 0) {
                if (vars->stop == SHUTTLE_AT_DOCK &&
                    is_point_in_cuboid(&g_hero.motion.pos, vars->call_cuboid[0]) != 0) {
                    int base = (int)blarg_cuboids;
                    int offset = vars->stop_cuboid[2] << 7;
                    qcopy(&moby->pos, &CUBOID_AT(offset + base)->pos);
                    qcopy(&moby->rot, &CUBOID_AT(offset + base)->rot);
                    vars->stop = SHUTTLE_AT_SCIENTIST;
                    blarg_shuttle_at_warship = 0;
                } else if (vars->stop == SHUTTLE_AT_SCIENTIST &&
                           is_point_in_cuboid(&g_hero.motion.pos, vars->call_cuboid[1]) != 0) {
                    int offset = vars->stop_cuboid[0] << 7;
                    int base = (int)blarg_cuboids;
                    qcopy(&moby->pos, &CUBOID_AT(offset + base)->pos);
                    qcopy(&moby->rot, &CUBOID_AT(offset + base)->rot);
                    vars->stop = SHUTTLE_AT_DOCK;
                    blarg_shuttle_at_warship = 0;
                } else if (vars->stop != SHUTTLE_AT_WARSHIP &&
                           is_point_in_cuboid(&g_hero.motion.pos, vars->call_cuboid[2]) != 0) {
                    int base = (int)blarg_cuboids;
                    int offset = vars->stop_cuboid[1] << 7;
                    qcopy(&moby->pos, &CUBOID_AT(offset + base)->pos);
                    qcopy(&moby->rot, &CUBOID_AT(offset + base)->rot);
                    vars->stop = SHUTTLE_AT_WARSHIP;
                    blarg_shuttle_at_warship = 1;
                    /* 33: the hero has been to the warship. A mission of the level looks at it. */
                    if (gSpecialItems[33] == 0) {
                        gSpecialItems[33] = 1;
                    }
                }
            }
            if (vars->leaves != 0) {
                vars->leaves = 0;
                moby->state = SHUTTLE_FLIES;
                remove_help_message_for_selector(SHUTTLE_HELP_SELECTOR);
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, 0);
                }
                /* The game stands still in this call until the picture is black. The next frame is in full light. */
                FadeToBlack(scale_ticks(10));
                vars->sway = 0.0f;
                route = vars->route;
                qcopy(camera_pos, &blarg_paths[vars->camera_path[route]]->points[0]);
                qcopy(pos, &blarg_paths[vars->look_path[route]]->points[0]);
                clear_u64_value(rot);
                rot[2] = fast_atan2(pos[0] - camera_pos[0], pos[1] - camera_pos[1]);
                rot[1] = -fast_atan2(vec_distance_xy(camera_pos, pos), pos[2] - camera_pos[2]);
                pose_camera_start(camera_pos, rot, POSE_CAMERA_EASE, scale_ticks(300), 0);
                pose_camera_set_springs(0.001f, 1.0f, 1.0f, 0.001f, 1.0f, 1.0f);
                set_camera_position(camera_pos);
                set_camera_rotation(rot);
                place_hero(&blarg_cuboids[vars->hero_cuboid].pos, &blarg_cuboids[vars->hero_cuboid].rot,
                           HERO_STATE_STAND_STILL, 0);
                Moby_PlaySound(2, 0, moby);
            }
            break;
        case SHUTTLE_FLIES:
            if (update_shuttle_path_ride(moby, vars->route) != 0) {
                int offset;
                int base;
                moby->state = SHUTTLE_ARRIVED;
                vars->progress = 0.0f;
                offset = vars->stop_cuboid[vars->stop] << 7;
                base = (int)blarg_cuboids;
                qcopy(&moby->pos, &CUBOID_AT(offset + base)->pos);
                qcopy(&moby->rot, &CUBOID_AT(offset + base)->rot);
                euler_rotation_basis(&moby->rot_row0, &moby->rot);
                moby->scale = moby->pclass->scale;
                if (vars->stop == SHUTTLE_AT_WARSHIP) {
                    blarg_shuttle_at_warship = 1;
                    if (gSpecialItems[33] == 0) {
                        gSpecialItems[33] = 1;
                    }
                } else {
                    blarg_shuttle_at_warship = 0;
                }
                qcopy(pos, &moby->pos);
                vec_scale_to_length(camera_pos, &moby->rot_row0, -2.0f);
                FastVecAdd(camera_pos, camera_pos, &moby->rot_row2);
                FastVecAdd(pos, pos, camera_pos);
                clear_u64_value(rot);
                rot[2] = FastAddRots(moby->rot.z, DEG(180));
                place_hero(pos, rot, HERO_STATE_IDLE, 0);
                if (vars->escapes != 0) {
                    menu_item_enabled_19[5] = 1; /* gSpecialItems[36]: the infobot is at the dock */
                    /* This makes the infobot appear, which was hidden from the start. */
                    infobot_appear(&level_mobys_q[vars->infobot]);
                    vars->escapes = 0;
                    moby->state = SHUTTLE_INFOBOT_WAITS;
                    if (moby->next_seq != 2) {
                        MobyBlendAnimation(moby, 2, 0, scale_ticks(30));
                    }
                }
                pose_camera_end(0);
            }
            break;
        case SHUTTLE_INFOBOT_WAITS:
            if (vec_distance_xy(&g_hero.motion.pos, &level_mobys_q[vars->infobot].pos) < 3.5f) {
                Moby *infobot = &level_mobys_q[vars->infobot];
                qcopy(pos, &infobot->pos);
                qcopy(rot, &infobot->rot);
                rot[2] = FastAddRots(rot[2], 3.14159f);
                place_hero(pos, rot, HERO_STATE_STAND_STILL, 1);
                request_music_track(0, 10);
                start_scene(SCENE_TAKES_INFOBOT);
                DeleteMoby(infobot);
                unlock_planet(LEVEL_RILGAR);
                moby->state = SHUTTLE_BEFORE_MOVIE;
                mission_set_done(vars->warship_mission);
                set_checkpoint(pos, rot);
            }
            break;
        case SHUTTLE_ARMED:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->escape_cuboid) != 0) {
                vars->route = ROUTE_ESCAPE;
                vars->start_scale = shuttle_scale_at_warship;
                vars->end_scale = shuttle_scale;
                vars->stop = SHUTTLE_AT_DOCK;
                vars->leaves = 1;
                vars->escapes = 1;
                moby->state = SHUTTLE_WAITS;
            }
            break;
        case SHUTTLE_ARRIVED:
            moby->state = SHUTTLE_WAITS;
            if (moby->next_seq != 2) {
                MobyBlendAnimation(moby, 2, 0, scale_ticks(30));
            }
            break;
        case SHUTTLE_AFTER_MOVIE:
            if (level_game_mode_q != GAME_MODE_CUTSCENE) {
                if (gHaveMorphORay[9] != 0 /* item_available: the Hoverboard */) {
                    start_scene(SCENE_AFTER_MOVIE);
                    moby->state = SHUTTLE_AFTER_SCENE;
                } else {
                    queue_planet_unlock_message(LEVEL_RILGAR);
                    moby->state = SHUTTLE_WAITS;
                    l06_set_hero_idle_state_for_vehicle_mode();
                    memcard_Save(0, -1);
                }
            }
            break;
        case SHUTTLE_AFTER_SCENE:
            if (level_game_mode_q != GAME_MODE_CUTSCENE) {
                queue_planet_unlock_message(LEVEL_RILGAR);
                memcard_Save(0, -1);
                moby->state = SHUTTLE_WAITS;
            }
            break;
        case SHUTTLE_BEFORE_MOVIE:
            if (level_game_mode_q != GAME_MODE_CUTSCENE) {
                PlayMovieEntryIfIdle(MOVIE_OF_INFOBOT);
                moby->state = SHUTTLE_AFTER_MOVIE;
            }
            break;
    }
    FastVecSub(delta, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, delta, old_rot, &moby->rot);
}

extern unsigned short help_records_83_count NOT_SDA;

/*
 * Picks the ride to offer at this stop and shows its question. A help message comes before the first one to the
 * warship.
 */
void update_shuttle_route_selection_and_prompt(Moby *moby) {
    struct ShuttleVars *vars = (struct ShuttleVars *)moby->pvars;
    switch (vars->stop) {
        case SHUTTLE_AT_DOCK: {
            /* KEPT: whole-number sums for the address, here and in ShuttleUpdate: an index adds in another order. */
            int level_row = g_current_level_index << 4;
            int warship_state = *(u8 *)(vars->warship_mission + level_row + (int)saved_mission_state);
            if (warship_state != MISSION_STATE_DONE) {
                vars->offered_route = ROUTE_DOCK_TO_WARSHIP;
            } else {
                /* This one has to be done too: the hero must have found Fred by another way first. */
                int scientist_state = *(u8 *)(vars->scientist_mission + level_row + (int)saved_mission_state);
                if (scientist_state == warship_state) {
                    vars->offered_route = ROUTE_DOCK_TO_SCIENTIST;
                } else {
                    vars->offered_route = ROUTE_NONE;
                }
            }
            break;
        }
        case SHUTTLE_AT_WARSHIP:
            vars->offered_route = ROUTE_WARSHIP_TO_DOCK;
            break;
        case SHUTTLE_AT_SCIENTIST:
            vars->offered_route = ROUTE_SCIENTIST_TO_DOCK;
            break;
    }
    if (help_records_83_count == 0 && vars->offered_route == ROUTE_DOCK_TO_WARSHIP &&
        (*(u8 *)&gHelpDeskText != 0 || *(u8 *)&gHelpDeskVoice != 0)) {
        help_request(HELP_SHUTTLE_AUTOPILOT, HELP_RECORD_SHUTTLE_AUTOPILOT);
        vars->offered_route = ROUTE_NONE;
        return;
    }
    switch (vars->offered_route) {
        case ROUTE_DOCK_TO_WARSHIP:
            try_set_help_message(SHUTTLE_HELP_SELECTOR, TEXT_ASK_BOARD_WARSHIP);
            break;
        case ROUTE_WARSHIP_TO_DOCK:
        case ROUTE_SCIENTIST_TO_DOCK:
            try_set_help_message(SHUTTLE_HELP_SELECTOR, TEXT_ASK_RETURN_TO_DOCKING_BAY);
            break;
        case ROUTE_ESCAPE: /* never: no stop offers it */
            try_set_help_message(SHUTTLE_HELP_SELECTOR, TEXT_ESCAPE_THE_SHIP);
            break;
        case ROUTE_DOCK_TO_SCIENTIST:
            try_set_help_message(SHUTTLE_HELP_SELECTOR, TEXT_ASK_FLY_TO_INVENTOR);
            break;
    }
}

extern void spawn_shuttle_explosion_effect(float, Moby *, void *, void *, int);
extern void break_apart_warship(Moby *);
/*
 * Flies the shuttle along its path in 1200 ticks, while the camera follows two others. Marks on the camera path set off
 * the explosions of the escape. Returns 1 at the end.
 */
int update_shuttle_path_ride(Moby *moby, int route) {
    float rotation[4], position[4];
    struct ShuttleVars *vars = (struct ShuttleVars *)moby->pvars;
    LevelPath *camera_path = blarg_paths[vars->camera_path[route]];
    LevelPath *look_path = blarg_paths[vars->look_path[route]];
    LevelPath *ship_path = blarg_paths[vars->ship_path[route]];
    float time, camera_index_f, camera_fraction, ship_fraction, angle, rate;
    int camera_index, look_index, ship_index, marker, prev_marker;
    LevelCuboid *place;

    ApproachValue(&vars->progress, 1.0f, 1.0f / (float)scale_ticks(1200));
    time = vars->progress * (float)(camera_path->count - 1);
    camera_index = truncate_float_to_s32(time);
    camera_index_f = (float)camera_index;
    camera_fraction = time - camera_index_f;
    look_index = truncate_float_to_s32(vars->progress * (float)(look_path->count - 1));
    time = vars->progress * (float)(ship_path->count - 1);
    /*
     * BUG: the whole part comes from the camera path, and the look path below uses this too. It is right only while the
     * three paths have as many points, as they do in this level (measured).
     */
    ship_fraction = time - camera_index_f;
    ship_index = truncate_float_to_s32(time);
    lerp_vector(position, &camera_path->points[camera_index], &camera_path->points[camera_index + 1], camera_fraction);
    lerp_vector(&moby->pos, &ship_path->points[ship_index], &ship_path->points[ship_index + 1], ship_fraction);
    set_camera_position(position);
    if (ship_index > 0) {
        angle = fast_atan2(ship_path->points[ship_index].x - ship_path->points[ship_index - 1].x,
                           ship_path->points[ship_index].y - ship_path->points[ship_index - 1].y);
        moby->rot.z =
            FastAddRots(FastSubRots(fast_atan2(ship_path->points[ship_index + 1].x - ship_path->points[ship_index].x,
                                               ship_path->points[ship_index + 1].y - ship_path->points[ship_index].y),
                                    angle) *
                            ship_fraction,
                        angle);
        angle = -fast_atan2(vec_distance_xy(&ship_path->points[ship_index - 1], &ship_path->points[ship_index]),
                            ship_path->points[ship_index].z - ship_path->points[ship_index - 1].z);
        moby->rot.y = FastAddRots(
            FastSubRots(-fast_atan2(vec_distance_xy(&ship_path->points[ship_index], &ship_path->points[ship_index + 1]),
                                    ship_path->points[ship_index + 1].z - ship_path->points[ship_index].z),
                        angle) *
                ship_fraction,
            angle);
        moby->rot.y = moby->rot.y * FastCos(vars->sway);
        moby->rot.z = FastAddRots(moby->rot.z, vars->sway);
    } else {
        moby->rot.y = -fast_atan2(vec_distance_xy(&ship_path->points[0], &ship_path->points[1]),
                                  ship_path->points[1].z - ship_path->points[0].z);
        moby->rot.z = fast_atan2(ship_path->points[1].x - ship_path->points[0].x,
                                 ship_path->points[1].y - ship_path->points[0].y);
    }
    if (camera_index > 0 && look_index > 0) {
        clear_u64_value(rotation);
        angle =
            fast_atan2(look_path->points[look_index].x - position[0], look_path->points[look_index].y - position[1]);
        rotation[2] = FastAddRots(FastSubRots(fast_atan2(look_path->points[look_index + 1].x - position[0],
                                                         look_path->points[look_index + 1].y - position[1]),
                                              angle) *
                                      ship_fraction,
                                  angle);
        angle = -fast_atan2(vec_distance_xy(position, &look_path->points[look_index]),
                            look_path->points[look_index].z - position[2]);
        rotation[1] = FastAddRots(FastSubRots(-fast_atan2(vec_distance_xy(position, &look_path->points[look_index + 1]),
                                                          look_path->points[look_index + 1].z - position[2]),
                                              angle) *
                                      ship_fraction,
                                  angle);
        set_camera_rotation(rotation);
    }
    moby->scale = moby->pclass->scale * (vars->start_scale - (vars->start_scale - vars->end_scale) * vars->progress);
    if (vars->progress > 0.8f) {
        rate = g_frame_time_sq * DEG(720);
        SteerAngleWithVelocity(&vars->sway, &vars->sway_velocity, DEG(180), rate, rate, g_frame_time * DEG(360));
    }
    /* The point before counts too, in case a frame skips one. A mark is used only once. */
    marker = truncate_float_to_s32(camera_path->points[camera_index].w);
    if (camera_index != 0)
        prev_marker = truncate_float_to_s32(camera_path->points[camera_index - 1].w);
    else
        prev_marker = -1;
    if (marker >= 0 || prev_marker >= 0) {
        camera_path->points[camera_index].w = -1.0f;
        /* BUG: at point 0 this writes before the points. The first one has no mark, so it does not happen. */
        camera_path->points[camera_index - 1].w = -1.0f;
        if (marker < SHUTTLE_MARK_EXPLOSIONS && prev_marker < SHUTTLE_MARK_EXPLOSIONS) {
            allocate_voice_for_group_entry(0, 0, moby);
            /*
             * BUG: with only prev_marker set this reads explosion_cuboid[-1], which is piece_group. The ride is too
             * slow to skip a point, so it does not happen.
             */
            place = &blarg_cuboids[vars->explosion_cuboid[marker]];
            spawn_shuttle_explosion_effect(6.0f, moby, &place->pos, place, 6);
        } else if (marker == SHUTTLE_MARK_WARSHIP_BREAKS || prev_marker == SHUTTLE_MARK_WARSHIP_BREAKS) {
            allocate_voice_for_group_entry(1, 0, moby);
            break_apart_warship(moby);
        }
    }
    return vars->progress == 1.0f;
}

extern char scatter_explode_spark_colors_start[];
extern char scatter_explode_spark_colors_end[];
extern float l06_shuttle_explosion_spark_velocity_scale_random_bound_a
    SDATA(l06_shuttle_explosion_spark_velocity_scale_random_bound_a);
extern float l06_shuttle_explosion_spark_velocity_scale_random_bound_b
    SDATA(l06_shuttle_explosion_spark_velocity_scale_random_bound_b);
extern float l06_shuttle_explosion_spark_velocity_w_random_bound_a
    SDATA(l06_shuttle_explosion_spark_velocity_w_random_bound_a);
extern float l06_shuttle_explosion_spark_velocity_w_random_bound_b
    SDATA(l06_shuttle_explosion_spark_velocity_w_random_bound_b);
extern float l06_shuttle_explosion_spark_acceleration_scale_random_bound_a
    SDATA(l06_shuttle_explosion_spark_acceleration_scale_random_bound_a);
extern float l06_shuttle_explosion_spark_acceleration_scale_random_bound_b
    SDATA(l06_shuttle_explosion_spark_acceleration_scale_random_bound_b);
extern float l06_shuttle_explosion_spark_acceleration_w_random_bound_a
    SDATA(l06_shuttle_explosion_spark_acceleration_w_random_bound_a);
extern float l06_shuttle_explosion_spark_acceleration_w_random_bound_b
    SDATA(l06_shuttle_explosion_spark_acceleration_w_random_bound_b);
extern int l06_shuttle_explosion_spark_first_color_blend_a SDATA(l06_shuttle_explosion_spark_first_color_blend_a);
extern int l06_shuttle_explosion_spark_first_color_blend_b SDATA(l06_shuttle_explosion_spark_first_color_blend_b);
extern int l06_shuttle_explosion_spark_second_color_blend_a SDATA(l06_shuttle_explosion_spark_second_color_blend_a);
extern int l06_shuttle_explosion_spark_second_color_blend_b SDATA(l06_shuttle_explosion_spark_second_color_blend_b);
extern int l06_shuttle_explosion_spark_timing_random_min_frames
    SDATA(l06_shuttle_explosion_spark_timing_random_min_frames);
extern int l06_shuttle_explosion_spark_timing_base_a_frames SDATA(l06_shuttle_explosion_spark_timing_base_a_frames);
extern int l06_shuttle_explosion_spark_timing_base_b_frames SDATA(l06_shuttle_explosion_spark_timing_base_b_frames);
extern int scatter_explode_particles_per_piece SDATA(scatter_explode_particles_per_piece);
extern int l06_shuttle_explosion_spark_table_index SDATA(l06_shuttle_explosion_spark_table_index);
extern int l06_shuttle_explosion_spark_alternate_mode_flag SDATA(l06_shuttle_explosion_spark_alternate_mode_flag);

/* Six colors, copied without a known alignment. */
typedef struct {
    char bytes[24];
} __attribute__((packed)) SixColors;

/* An explosion: `count` fire particles at pos, and sparks that fly along dir. */
void spawn_shuttle_explosion_effect(float size, Moby *moby, void *pos, void *dir, int count) {
    float spark_pos[4];
    float gas_size_start[4];
    float velocity[4];
    float accel[4];
    int start_colors[6];
    int end_colors[6];
    int i, c;
    int *start_color;
    int *end_color;
    float fire_size;
    int frames;
    int first_color, second_color, in_ticks, mid_ticks, out_ticks;
    float q3, q5, q7, q8;
    float t1, t2;

    spawn_small_explosion(moby, pos, -1, 2.0f, 13.0f);
    *(SixColors *)start_colors = *(SixColors *)scatter_explode_spark_colors_start;
    *(SixColors *)end_colors = *(SixColors *)scatter_explode_spark_colors_end;

    for (c = 0; c < count; c++) {
        start_color = start_colors + random_integer_below(6);
        end_color = end_colors + random_integer_below(6);
        fire_size = size * 400000.0f;
        frames = random_int_between(scale_ticks(15), scale_ticks(20));
        spawn_fire_particle(pos, dir, *start_color, *end_color, fire_size, frames,
                            random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0, g_frame_time * 10.0f * size);
    }

    {
        for (i = 0; i < count * scatter_explode_particles_per_piece; i++) {
            random_vector(spark_pos, 0.0f, 1.0f);
            FastVecAdd(spark_pos, spark_pos, pos);
            random_vector(gas_size_start, 0.0f, 0.9f);
            FastVecAdd(gas_size_start, gas_size_start, dir);
            FastVecScale(velocity, gas_size_start,
                         random_float_between(l06_shuttle_explosion_spark_velocity_scale_random_bound_a,
                                              l06_shuttle_explosion_spark_velocity_scale_random_bound_b) *
                             g_frame_time);
            random_vector(gas_size_start, 0.0f, 0.9f);
            FastVecAdd(gas_size_start, gas_size_start, dir);
            FastVecScale(accel, gas_size_start,
                         random_float_between(l06_shuttle_explosion_spark_acceleration_scale_random_bound_a,
                                              l06_shuttle_explosion_spark_acceleration_scale_random_bound_b) *
                             g_frame_time);
            t1 = random_float_between(l06_shuttle_explosion_spark_velocity_w_random_bound_a,
                                      l06_shuttle_explosion_spark_velocity_w_random_bound_b) *
                 size;
            /* w is the size of the particle at its start and its end; the ticks are to fade in, stay and fade out. */
            velocity[3] = t1;
            t2 = random_float_between(l06_shuttle_explosion_spark_acceleration_w_random_bound_a,
                                      l06_shuttle_explosion_spark_acceleration_w_random_bound_b) *
                 size;
            accel[3] = t2;
            q3 = random_float_between(0.0f, 1.0f);
            first_color = FastTweenColor(l06_shuttle_explosion_spark_first_color_blend_a,
                                         l06_shuttle_explosion_spark_first_color_blend_b, q3);
            q5 = random_float_between(0.0f, 1.0f);
            second_color = FastTweenColor(l06_shuttle_explosion_spark_second_color_blend_a,
                                          l06_shuttle_explosion_spark_second_color_blend_b, q5);
            q7 = random_float_between((float)l06_shuttle_explosion_spark_timing_random_min_frames,
                                      (float)(l06_shuttle_explosion_spark_timing_random_min_frames * 2));
            in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(q7));
            q8 = random_float_between((float)l06_shuttle_explosion_spark_timing_base_a_frames,
                                      (float)l06_shuttle_explosion_spark_timing_base_a_frames * 1.2f);
            mid_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(q8));
            q3 = random_float_between((float)l06_shuttle_explosion_spark_timing_base_b_frames * 0.8f,
                                      (float)l06_shuttle_explosion_spark_timing_base_b_frames);
            out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(q3));
            PartType02Spawn(spark_pos, velocity, accel, first_color, second_color, in_ticks, mid_ticks, out_ticks,
                            l06_shuttle_explosion_spark_table_index +
                                (l06_shuttle_explosion_spark_alternate_mode_flag << 16));
        }
    }
}

extern float shuttle_breakup_particle_max_speed_gp SDATA(shuttle_breakup_particle_max_speed_gp);
extern int shuttle_breakup_particle_timing_random_span_frames_gp
    SDATA(shuttle_breakup_particle_timing_random_span_frames_gp);
extern int shuttle_breakup_particle_timing_base_a_frames_gp SDATA(shuttle_breakup_particle_timing_base_a_frames_gp);
extern int shuttle_breakup_particle_timing_base_b_frames_gp SDATA(shuttle_breakup_particle_timing_base_b_frames_gp);
extern float shuttle_breakup_particle_timing_variation_fraction_gp
    SDATA(shuttle_breakup_particle_timing_variation_fraction_gp);
extern float shuttle_breakup_particle_velocity_w_random_bound_a_gp
    SDATA(shuttle_breakup_particle_velocity_w_random_bound_a_gp);
extern float shuttle_breakup_particle_velocity_w_random_bound_b_gp
    SDATA(shuttle_breakup_particle_velocity_w_random_bound_b_gp);
extern float shuttle_breakup_particle_acceleration_w_random_bound_a_gp
    SDATA(shuttle_breakup_particle_acceleration_w_random_bound_a_gp);
extern float shuttle_breakup_particle_acceleration_w_random_bound_b_gp
    SDATA(shuttle_breakup_particle_acceleration_w_random_bound_b_gp);
extern int shuttle_breakup_particle_first_color_blend_a_gp SDATA(shuttle_breakup_particle_first_color_blend_a_gp);
extern int shuttle_breakup_particle_first_color_blend_b_gp SDATA(shuttle_breakup_particle_first_color_blend_b_gp);
extern int shuttle_breakup_particle_second_color_blend_a_gp SDATA(shuttle_breakup_particle_second_color_blend_a_gp);
extern int shuttle_breakup_particle_second_color_blend_b_gp SDATA(shuttle_breakup_particle_second_color_blend_b_gp);
extern int shuttle_breakup_particles_per_piece_gp SDATA(shuttle_breakup_particles_per_piece_gp);
extern int shuttle_breakup_particle_table_index_and_flags_gp SDATA(shuttle_breakup_particle_table_index_and_flags_gp);

extern void spawn_shuttle_explosion_effect(float, Moby *, void *, void *, int);

/*
 * Breaks the warship apart: each piece gets a push away from the middle, the small ones a stronger one, a spin and some
 * smoke.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002fd1a0.c, FUN_L06_00303b68.
 */
void break_apart_warship(Moby *moby) {
    struct ShuttleVars *vars = (struct ShuttleVars *)moby->pvars;
    float center[4];
    float middle[4];
    float push[4];
    float spin[4];
    float pos[4];
    float vel[4];
    float accel[4];
    Moby *piece;
    short *list;
    short count;
    int id;
    int i;
    float largest;
    Particle *particle;
    *(VecQuad *)center = 0;
    /* The flash is at a fixed place, near the middle of the warship (assumed). */
    center[0] = 426.0f;
    center[1] = 189.75f;
    center[2] = 173.07f;
    spawn_timed_projected_sprite_effect(center, scale_ticks(shuttle_flash_ticks),
                                        l06_shuttle_projected_sprite_start_color,
                                        l06_shuttle_projected_sprite_end_color);
    largest = 0.0f;
    clear_u64_value(middle);
    list = blarg_moby_groups[vars->piece_group];
    count = 0;
    do {
        id = *list & 0x7FFF;
        random_vector(push, 1.0f, 2.0f);
        spawn_shuttle_explosion_effect(30.0f, moby, &level_mobys_q[id].pos, push, 1);
        FastVecAdd(middle, middle, &level_mobys_q[id].pos);
        count++;
        /* KEPT: whole-number sums for these addresses, for the order of the addition. */
        if (largest < ((Moby *)((id << 8) + (int)level_mobys_q))->bsphere.w) {
            largest = ((Moby *)((id << 8) + (int)level_mobys_q))->bsphere.w;
        }
    } while (*list++ >= 0);
    FastVecScale(middle, middle, 1.0f / IntToFloat(count));
    list = blarg_moby_groups[vars->piece_group];
    do {
        float speed;
        id = *list & 0x7FFF;
        FastVecSub(push, &level_mobys_q[id].pos, middle);
        piece = (Moby *)((id << 8) + (int)level_mobys_q);
        /* 30 units a second for the largest piece, up to twice that for small ones. */
        speed = g_frame_time * 30.0f;
        vec_scale_to_length(push, push, -((piece->bsphere.w - largest) / largest) * speed + speed);
        push[3] = 6.0f; /* above 1: it slows down */
        random_vector(spin, g_frame_time * DEG(15), g_frame_time * DEG(5));
        warship_piece_start_drift(&level_mobys_q[id], push, spin);
        for (i = 0; i < shuttle_breakup_particles_per_piece_gp; i++) {
            piece = (Moby *)((id << 8) + (int)level_mobys_q);
            random_vector(pos, 0.0f, piece->bsphere.w * (0.5f / 1024.0f));
            FastVecAdd(pos, pos, &level_mobys_q[id].pos);
            random_vector(vel, 0.0f, shuttle_breakup_particle_max_speed_gp * g_frame_time);
            clear_u64_value(accel);
            vel[3] = random_float_between(shuttle_breakup_particle_velocity_w_random_bound_a_gp,
                                          shuttle_breakup_particle_velocity_w_random_bound_b_gp);
            accel[3] = random_float_between(shuttle_breakup_particle_acceleration_w_random_bound_a_gp,
                                            shuttle_breakup_particle_acceleration_w_random_bound_b_gp);
            particle = PartType02Spawn(
                pos, vel, accel,
                FastTweenColor(shuttle_breakup_particle_first_color_blend_a_gp,
                               shuttle_breakup_particle_first_color_blend_b_gp, random_float_between(0.0f, 1.0f)),
                FastTweenColor(shuttle_breakup_particle_second_color_blend_a_gp,
                               shuttle_breakup_particle_second_color_blend_b_gp, random_float_between(0.0f, 1.0f)),
                truncate_float_to_s32(scale_by_frame_scale_sq(
                    (float)shuttle_breakup_particle_timing_random_span_frames_gp * random_float_between(0.0f, 1.0f) +
                    1.0f)),
                truncate_float_to_s32(scale_by_frame_scale_sq(
                    (float)shuttle_breakup_particle_timing_base_a_frames_gp *
                    (random_float_between(-shuttle_breakup_particle_timing_variation_fraction_gp,
                                          shuttle_breakup_particle_timing_variation_fraction_gp) +
                     1.0f))),
                truncate_float_to_s32(scale_by_frame_scale_sq(
                    (float)shuttle_breakup_particle_timing_base_b_frames_gp *
                    (random_float_between(-shuttle_breakup_particle_timing_variation_fraction_gp,
                                          shuttle_breakup_particle_timing_variation_fraction_gp) +
                     1.0f))),
                shuttle_breakup_particle_table_index_and_flags_gp);
            if (particle != 0) {
                particle->draw_range = truncate_float_to_s32(4.0f) - 32;
            }
        }
    } while (*list++ >= 0);
    /* Of the last piece. What reads it is not known. */
    ((Moby *)((id << 8) + (int)level_mobys_q))->command = 30;
}

/* Deletes the warship pieces, when the warship is already gone. */
void delete_warship_pieces(Moby *moby) {
    struct ShuttleVars *vars = (struct ShuttleVars *)moby->pvars;
    short *p = blarg_moby_groups[vars->piece_group];
    do {
        DeleteMoby(&level_mobys_q[*p & 0x7FFF]);
    } while (*p++ >= 0);
}

/* Keeps the shuttle from leaving: the time of the escape is up. */
void shuttle_set_too_late(Moby *shuttle) {
    shuttle->state = SHUTTLE_TOO_LATE;
}

/* ---- Red button ---- */

#define RED_BUTTON_EXPLOSIONS 9

struct RedButtonVars {
    s32 camera_cuboid; /* 0x00: high outside the warship */
    s32 hero_cuboid; /* 0x04: in front of the button */
    s32 explosion_cuboid[RED_BUTTON_EXPLOSIONS]; /* 0x08: on the hull; the yaw of each is the time when it goes off */
    f32 time; /* 0x2C: of the cover, and then of the scene */
    f32 time_velocity; /* 0x30 */
    s32 shuttle; /* 0x34 */
    s32 cover_1; /* 0x38 */
    s32 cover_2; /* 0x3C */
    s32 timer; /* 0x40 */
    s32 unk_44; /* 0x44: only set, to a minute, at the end */
    s32 unk_48; /* 0x48: only set to -1 */
};

/* Moby.state of the red button. */
enum {
    RED_BUTTON_SETUP = 0,
    RED_BUTTON_COVERED = 1,
    RED_BUTTON_OPENS = 2,
    RED_BUTTON_WAITS = 3,
    RED_BUTTON_PRESSED = 4,
    RED_BUTTON_OUTSIDE_VIEW = 5,
    RED_BUTTON_HOLDS = 6,
    RED_BUTTON_DONE = 7
};

extern float red_button_camera_param_1 SDATA(red_button_camera_param_1);
extern float red_button_camera_param_2 SDATA(red_button_camera_param_2);
extern float red_button_camera_param_3 SDATA(red_button_camera_param_3);
extern float red_button_camera_param_4 SDATA(red_button_camera_param_4);
extern float red_button_camera_param_5 SDATA(red_button_camera_param_5);
extern float red_button_camera_param_6 SDATA(red_button_camera_param_6);

/*
 * The red button of the warship. Its cover opens once the guards are dead; a press shows the ship from outside with a
 * row of explosions, and lets the shuttle escape.
 */
void red_button_update(Moby *m) {
    struct RedButtonVars *vars = (struct RedButtonVars *)m->pvars;
    Vec4A view_a;
    Vec4A view_b;
    Vec4A hero_view;
    float sweep;
    float sweep_end;
    int i;
    int is_asked;
    int *cuboid;
    int fade_frames;
    int frame;

    switch (m->state) {
        case RED_BUTTON_SETUP:
            m->update_dist = 255;
            m->rot.x = FastSubRots(m->rot.x, DEG(45));
            m->state = RED_BUTTON_COVERED;
            vars->unk_48 = -1;
            break;
        case RED_BUTTON_COVERED:
            break;
        case RED_BUTTON_OPENS: {
            float turn;
            ApproachWithVelocity(&vars->time, &vars->time_velocity, 1.0f, g_frame_time_sq, g_frame_time_sq,
                                 g_frame_time);
            turn = vars->time_velocity * DEG(45);
            m->rot.x = FastAddRots(m->rot.x, turn);
            level_mobys_q[vars->cover_1].rot.x = FastSubRots(level_mobys_q[vars->cover_1].rot.x, turn);
            level_mobys_q[vars->cover_2].rot.x = FastSubRots(level_mobys_q[vars->cover_2].rot.x, turn);
            moby_build_matrix(&level_mobys_q[vars->cover_1]);
            moby_build_matrix(&level_mobys_q[vars->cover_2]);
            if (1.0f <= vars->time) {
                m->state = RED_BUTTON_WAITS;
                Moby_PlaySound(1, 0, m);
                menu_item_enabled_19[3] = 1; /* gSpecialItems[34]: the button can be pressed */
            }
            break;
        }
        case RED_BUTTON_WAITS:
            if (vec_distance_xy(&g_hero.motion.pos, &m->pos) < 3.7f) {
                is_asked = try_set_help_message(BUTTON_HELP_SELECTOR, TEXT_ASK_PRESS_RED_BUTTON) != 0;
                if ((pad0_pressed & PAD_TRIANGLE) && is_asked) {
                    Moby_PlaySound(2, 0, m);
                    remove_help_message_for_selector(BUTTON_HELP_SELECTOR);
                    m->state = RED_BUTTON_PRESSED;
                    vars->timer = scale_ticks(30);
                }
            }
            break;
        case RED_BUTTON_PRESSED:
            if (fast_dec_timer(&vars->timer)) {
                qcopy_nc(&view_a, &blarg_cuboids[vars->camera_cuboid].pos);
                qcopy(&view_b, &blarg_cuboids[vars->camera_cuboid].rot);
                m->state = RED_BUTTON_OUTSIDE_VIEW;
                vars->time = 0.0f;
                vars->time_velocity = 0.0f;
                FadeToBlack(scale_ticks(15));
                pose_camera_start(&view_a, &view_b, POSE_CAMERA_EASE, scale_ticks(300), 0);
                pose_camera_set_springs(red_button_camera_param_1, red_button_camera_param_2, red_button_camera_param_3,
                                        red_button_camera_param_4, red_button_camera_param_5,
                                        red_button_camera_param_6);
                set_camera_position(&view_a);
                set_camera_rotation(&view_b);
                scripted_camera_sequence_active = 1;
            }
            if (vars->timer < scale_ticks(10)) {
                sweep = IntToFloat(vars->timer);
                sweep = sweep / (float)scale_ticks(10);
                blarg_fade_level = 1.0f - sweep;
            }
            break;
        case RED_BUTTON_OUTSIDE_VIEW:
            fade_frames = scale_ticks(10);
            frame = vars->timer;
            if (frame < fade_frames) {
                vars->timer = frame + 1;
                sweep = IntToFloat(frame + 1);
                sweep = sweep / (float)scale_ticks(10);
                blarg_fade_level = 1.0f - sweep;
            }
            sweep = vars->time;
            ApproachWithVelocity(&vars->time, &vars->time_velocity, 2.0f, g_frame_time_sq, g_frame_time_sq,
                                 g_frame_time * 0.5f);
            qcopy(&view_a, &blarg_cuboids[vars->camera_cuboid].pos);
            view_a.z = view_a.z + vars->time * 18.0f;
            set_camera_position(&view_a);
            set_camera_rotation(&blarg_cuboids[vars->camera_cuboid].rot);
            /*
             * Nothing turns: an angle that grows with the time, by at most 50 degrees a second, sets off each explosion
             * when it passes the yaw of its cuboid.
             */
            sweep = sweep * 100.0f;
            sweep_end = vars->time * 100.0f * DEG_TO_RAD;
            sweep = sweep * DEG_TO_RAD;
            cuboid = vars->explosion_cuboid;
            for (i = RED_BUTTON_EXPLOSIONS - 1; i >= 0; i--, cuboid++) {
                if (sweep < blarg_cuboids[*cuboid].rot.f[2] && blarg_cuboids[*cuboid].rot.f[2] < sweep_end) {
                    emit_red_button_particle_burst((int)m, &blarg_cuboids[*cuboid].pos);
                    allocate_voice_for_group_entry(0, 0, m);
                }
            }
            if (1.075f <= vars->time) {
                place_hero(&blarg_cuboids[vars->hero_cuboid].pos, &blarg_cuboids[vars->hero_cuboid].rot,
                           HERO_STATE_STAND_STILL, 0);
                FadeToBlack(scale_ticks(10));
                m->state = RED_BUTTON_HOLDS;
                pose_camera_end(3);
                qcopy(&hero_view, &blarg_cuboids[vars->hero_cuboid].pos);
                hero_view.z = hero_view.z + 1.0f;
                hero_view.y = hero_view.y - 2.5f;
                clear_u64_value(&view_b);
                view_b.y = -DEG(15);
                view_b.z = g_hero.motion.rot.f[2];
                pose_camera_start(&hero_view, &view_b, POSE_CAMERA_EASE, scale_ticks(300), 0);
                l06_camera.shake[0].amplitude = 0.3f;
                l06_camera.shake[0].frames = scale_ticks(45);
                allocate_voice_for_group_entry(0, 0, m);
            }
            break;
        case RED_BUTTON_HOLDS:
            ApproachWithVelocity(&vars->time, &vars->time_velocity, 2.0f, g_frame_time_sq, g_frame_time_sq,
                                 g_frame_time + g_frame_time);
            /* Here view_b is the place of the camera and view_a its angles; before this it is the other way round. */
            qcopy(&view_b, &blarg_cuboids[vars->hero_cuboid].pos);
            view_b.z = view_b.z + 1.0f;
            view_b.y = view_b.y - 2.5f;
            clear_u64_value(&view_a);
            view_a.y = -DEG(15);
            view_a.z = g_hero.motion.rot.f[2];
            set_camera_position(&view_b);
            set_camera_rotation(&view_a);
            if (2.0f <= vars->time) {
                m->state = RED_BUTTON_DONE;
                vars->unk_44 = scale_ticks(3600);
                place_hero(&blarg_cuboids[vars->hero_cuboid].pos, &blarg_cuboids[vars->hero_cuboid].rot,
                           HERO_STATE_IDLE, 0);
                pose_camera_end(3);
                set_moby_state_two(&level_mobys_q[vars->shuttle]); /* SHUTTLE_ARMED */
            }
            break;
    }
}

/* Starts to open the cover of the button. */
void red_button_open_cover(Moby *button) {
    if (button->state == RED_BUTTON_COVERED) {
        button->state = RED_BUTTON_OPENS;
        Moby_PlaySound(0, 0, button);
    }
}

/*
 * How far the button is (RedButtonStatus).
 * Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l06/gameplay/entities/002fd1a0.c, FUN_L06_003047f8.
 */
s32 get_red_button_sequence_status(const Moby *button) {
    u32 state = button->state;

    if (state == RED_BUTTON_DONE) {
        return BUTTON_SEQUENCE_IS_OVER;
    }
    if (state > RED_BUTTON_WAITS) {
        return BUTTON_SEQUENCE_RUNS;
    }
    return BUTTON_SEQUENCE_WAITS;
}

extern IntVec6 l06_red_button_particle_second_color_palette;
extern IntVec6 red_button_burst_colors_start;
extern int red_button_particle_emission_count_gp SDATA(red_button_particle_emission_count_gp);
extern float red_button_burst_scale SDATA(red_button_burst_scale);

/* One explosion on the hull of the warship, seen from outside. */
void emit_red_button_particle_burst(int unused, void *pos) {
    float dir[4];
    IntVec6 start_colors;
    IntVec6 end_colors;
    int i = 0;
    clear_u64_value(dir);
    if (red_button_particle_emission_count_gp > 0) {
        do {
            float speed;
            float size;
            int *start_color;
            int *end_color;
            int frames;
            i++;
            speed = random_float_between(8.0f, 10.0f);
            start_colors = red_button_burst_colors_start;
            end_colors = l06_red_button_particle_second_color_palette;
            speed = speed * g_frame_time;
            start_color = start_colors.v + random_integer_below(6);
            end_color = end_colors.v + random_integer_below(6);
            size = red_button_burst_scale * 400000.0f;
            frames = random_int_between(scale_ticks(15), scale_ticks(20));
            spawn_fire_particle(pos, dir, *start_color, *end_color, size, frames,
                                random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0,
                                speed * red_button_burst_scale);
        } while (i < red_button_particle_emission_count_gp);
    }
}

/* ---- Electric fence ---- */

extern void spawn_fading_glow_particle(void *, void *, int, float, int, int, int);
extern int vector_stream_fade_ticks MACRO_ADDR;
extern int vector_stream_regen_ticks MACRO_ADDR;
extern float vector_stream_uv_scroll SDATA(vector_stream_uv_scroll);
extern float vector_stream_matrix_scale SDATA(vector_stream_matrix_scale);
extern float vector_stream_phase_rate_gp SDATA(vector_stream_phase_rate_gp);
extern float vector_stream_increment_random_scale_bound_gp SDATA(vector_stream_increment_random_scale_bound_gp);
extern float vector_stream_x_extent_gp SDATA(vector_stream_x_extent_gp);
extern float vector_stream_moby_scale_multiplier_gp SDATA(vector_stream_moby_scale_multiplier_gp);
extern int vector_stream_burst_color_blend_a_gp SDATA(vector_stream_burst_color_blend_a_gp);
extern int vector_stream_burst_color_blend_b_gp SDATA(vector_stream_burst_color_blend_b_gp);
extern float vector_stream_burst_min_particle_scale_gp SDATA(vector_stream_burst_min_particle_scale_gp);
extern float vector_stream_burst_max_particle_scale_gp SDATA(vector_stream_burst_max_particle_scale_gp);
extern int vector_stream_burst_min_lifetime_frames_gp SDATA(vector_stream_burst_min_lifetime_frames_gp);
extern int vector_stream_burst_max_lifetime_frames_gp SDATA(vector_stream_burst_max_lifetime_frames_gp);
extern float vector_stream_burst_velocity_random_scale_bound_a_gp
    SDATA(vector_stream_burst_velocity_random_scale_bound_a_gp);
extern float vector_stream_burst_velocity_random_scale_bound_b_gp
    SDATA(vector_stream_burst_velocity_random_scale_bound_b_gp);
extern void electric_fence_draw(Moby *moby);
extern void electric_fence_hit_test(Moby *moby);
extern float l06_vector_stream_copy_rotations[];

#define FENCE_ARCS 4
#define FENCE_ROWS 4 /* the arcs are drawn again at each of these heights */
#define FENCE_ARC_POINTS 30
#define FENCE_SPARKS_PER_ROW 50

struct ElectricFenceVars {
    f32 point[FENCE_ARCS][FENCE_ARC_POINTS][4]; /* 0x000 */
    f32 velocity[FENCE_ARCS][FENCE_ARC_POINTS][4]; /* 0x780 */
    s32 timer[FENCE_ARCS]; /* 0xF00: until an arc is made anew */
    s32 fence_before; /* 0xF10: it waits until that one is off, -1 none */
    s32 energy_sphere; /* 0xF14: the holder that switches it off, -1 none */
    s32 voice; /* 0xF18: -1 none */
};

/* Moby.state of an electric fence. */
enum { FENCE_SETUP = 0, FENCE_WAITS = 1, FENCE_ON = 2, FENCE_BURSTS = 3, FENCE_OFF = 4 };

/*
 * An electric fence across a ledge. It hurts whoever touches it, until a shot energy sphere switches it off and its
 * arcs burst into sparks.
 */
void electric_fence_update(Moby *moby) {
    struct ElectricFenceVars *vars = (struct ElectricFenceVars *)moby->pvars;
    union {
        float jitter[FENCE_ARC_POINTS][4];
        struct {
            float fence[16];
            float arc[16];
            float pos[4];
            float vel[4];
        } m;
    } u;

    switch (moby->state) {
        case FENCE_SETUP:
            moby->scale = moby->pclass->scale * vector_stream_moby_scale_multiplier_gp;
            vector_stream_fade_ticks = 22;
            vector_stream_regen_ticks = 45;
            vars->timer[1] = 11;
            vars->timer[2] = 23;
            vars->timer[3] = 34;
            vars->timer[0] = 0;
            vars->voice = -1;
            if (vars->fence_before != -1) {
                moby->state = FENCE_WAITS;
                moby->collision = 0;
            } else {
                moby->state = FENCE_ON;
            }
            break;
        case FENCE_WAITS: {
            Moby *before = &level_mobys_q[vars->fence_before];
            if (before->oclass == MOBY_CLASS_ELECTRIC_FENCE && before->state < FENCE_BURSTS) {
                return;
            }
            moby->state = FENCE_ON;
            moby->collision = moby->pclass->collision;
            break;
        }
        case FENCE_ON: {
            float x;
            float step;
            float scroll;
            int i;
            int j;
            int k;
            int l;

            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            electric_fence_hit_test(moby);
            scroll = vector_stream_uv_scroll + vector_stream_phase_rate_gp * g_frame_time;
            vector_stream_uv_scroll = scroll;
            if (1.0f < scroll) {
                vector_stream_uv_scroll = scroll - 1.0f;
            }
            step = vector_stream_x_extent_gp / (float)FENCE_ARC_POINTS;
            /* x does not go back for each arc: that is right only because no two timers end in the same frame. */
            x = -(vector_stream_x_extent_gp * 0.5f);
            for (i = 0; i < FENCE_ARCS; i++) {
                if (vars->timer[i] == 0) {
                    for (j = 0; j < FENCE_ARC_POINTS; j++) {
                        set_vec_to_origin_point(vars->point[i][j]);
                        vars->point[i][j][0] = x;
                        random_vector(u.jitter[j], 0.0f, vector_stream_increment_random_scale_bound_gp * g_frame_time);
                        x += step;
                    }
                    for (k = 1; k < FENCE_ARC_POINTS - 1; k++) {
                        FastVecAdd(vars->velocity[i][k], u.jitter[k - 1], u.jitter[k]);
                        FastVecAdd(vars->velocity[i][k], vars->velocity[i][k], u.jitter[k + 1]);
                        FastVecScale(vars->velocity[i][k], vars->velocity[i][k], 0.333f);
                    }
                    vars->timer[i] = vector_stream_regen_ticks;
                } else {
                    for (l = 1; l < FENCE_ARC_POINTS - 1; l++) {
                        FastVecAdd(vars->point[i][l], vars->point[i][l], vars->velocity[i][l]);
                    }
                    vars->timer[i]--;
                }
            }
            if (fast_vec_dist(&moby->pos, blarg_camera_pos) < 48.0f) {
                AddDrawCallback((int)electric_fence_draw, moby);
            }
            if (vars->energy_sphere >= 0 && level_mobys_q[vars->energy_sphere].command != 0) {
                int voice;
                moby->collision = 0;
                moby->state = FENCE_BURSTS;
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
                Moby_PlaySound(1, 0, moby);
            }
            break;
        }
        case FENCE_BURSTS: {
            int i;
            int j;

            euler_to_matrix(u.m.fence, &moby->rot.x);
            set_scale_matrix(u.m.arc, vector_stream_matrix_scale);
            multiply_matrix(u.m.fence, u.m.fence, u.m.arc);
            for (i = 0; i < FENCE_ROWS; i++) {
                euler_to_matrix(u.m.arc, &l06_vector_stream_copy_rotations[i * 4]);
                multiply_matrix(u.m.arc, u.m.fence, u.m.arc);
                FastVecAdd(u.m.arc + 12, u.m.arc + 12, &moby->pos);
                u.m.arc[14] += (float)i * 1.7f + 0.6f;
                u.m.arc[15] = 1.0f;
                for (j = 0; j < FENCE_SPARKS_PER_ROW; j++) {
                    int color;
                    float scale;
                    int s;
                    unsigned char life;
                    vec_scale_to_length(u.m.pos, u.m.arc, randf_sym(0.0f, vector_stream_x_extent_gp * 0.75f));
                    FastVecAdd(u.m.pos, u.m.pos, u.m.arc + 12);
                    color = FastTweenColor(vector_stream_burst_color_blend_a_gp, vector_stream_burst_color_blend_b_gp,
                                           random_float_between(0.0f, 1.0f));
                    scale = random_float_between(vector_stream_burst_min_particle_scale_gp,
                                                 vector_stream_burst_max_particle_scale_gp);
                    s = truncate_float_to_s32(random_float_between((float)vector_stream_burst_min_lifetime_frames_gp,
                                                                   (float)vector_stream_burst_max_lifetime_frames_gp));
                    random_vector(u.m.vel, vector_stream_burst_velocity_random_scale_bound_a_gp * g_frame_time,
                                  vector_stream_burst_velocity_random_scale_bound_b_gp * g_frame_time);
                    life = scale_ticks(s);
                    spawn_fading_glow_particle(u.m.pos, u.m.vel, color, scale, life,
                                               (unsigned char)random_integer_below(255), 0);
                }
            }
            moby->state = FENCE_OFF;
            break;
        }
    }
}

extern float vector_stream_collision_local_x_offset_gp SDATA(vector_stream_collision_local_x_offset_gp);
extern float vector_stream_collision_local_y_offset_gp SDATA(vector_stream_collision_local_y_offset_gp);
extern float vector_stream_collision_local_z_offset_gp SDATA(vector_stream_collision_local_z_offset_gp);

/* Hits what stands in the fence, along two lines, one on each side of it. */
void electric_fence_hit_test(Moby *moby) {
    float from[4];
    float to[4];
    HitInfo hit;
    initialize_hit_descriptor(6.0f, &hit, moby, HIT_FROM_MOBY);
    from[0] = vector_stream_collision_local_x_offset_gp;
    from[1] = vector_stream_collision_local_y_offset_gp;
    from[2] = vector_stream_collision_local_z_offset_gp;
    to[0] = -vector_stream_collision_local_x_offset_gp;
    to[1] = vector_stream_collision_local_y_offset_gp;
    to[2] = vector_stream_collision_local_z_offset_gp;
    transform_vector_by_basis(from, from, &moby->rot_row0);
    FastVecAdd(from, from, &moby->pos);
    transform_vector_by_basis(to, to, &moby->rot_row0);
    FastVecAdd(to, to, &moby->pos);
    coll_line(from, to, 0, (int)moby, (int)&hit);
    from[0] = vector_stream_collision_local_x_offset_gp;
    from[1] = -vector_stream_collision_local_y_offset_gp;
    from[2] = vector_stream_collision_local_z_offset_gp;
    to[0] = -vector_stream_collision_local_x_offset_gp;
    to[1] = -vector_stream_collision_local_y_offset_gp;
    to[2] = vector_stream_collision_local_z_offset_gp;
    transform_vector_by_basis(from, from, &moby->rot_row0);
    FastVecAdd(from, from, &moby->pos);
    transform_vector_by_basis(to, to, &moby->rot_row0);
    FastVecAdd(to, to, &moby->pos);
    coll_line(from, to, 0, (int)moby, (int)&hit);
}

extern float vector_stream_matrix_scale SDATA(vector_stream_matrix_scale);
extern int vector_stream_blend_color_b_selector_gp SDATA(vector_stream_blend_color_b_selector_gp);
extern int vector_stream_blend_color_a_selector_gp SDATA(vector_stream_blend_color_a_selector_gp);
extern int vector_stream_blend_alpha_c_selector_gp SDATA(vector_stream_blend_alpha_c_selector_gp);
extern int vector_stream_blend_color_d_selector_gp SDATA(vector_stream_blend_color_d_selector_gp);
extern int vector_stream_timer_threshold_color_gp SDATA(vector_stream_timer_threshold_color_gp);
extern int vector_stream_cycle_boundary_color_gp SDATA(vector_stream_cycle_boundary_color_gp);
extern float vector_stream_texture_u_step_gp SDATA(vector_stream_texture_u_step_gp);
extern float vector_stream_uv_scroll SDATA(vector_stream_uv_scroll);

/* Draws the arcs of a fence, all four at each of four heights. */
void electric_fence_draw(Moby *moby) {
    float fence[16];
    float scale[16];
    float rows[5][16];
    int params[10];
    struct ElectricFenceVars *vars;
    float *first_row;
    int *params_ptr;
    float *pos;
    float *rotation;
    float *row;
    int i;
    int j;
    vars = (struct ElectricFenceVars *)moby->pvars;
    euler_to_matrix(fence, &moby->rot);
    set_scale_matrix(scale, vector_stream_matrix_scale);
    multiply_matrix(fence, fence, scale);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(14));
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_ALPHA, (long)vector_stream_blend_color_a_selector_gp |
                                        ((long)vector_stream_blend_color_b_selector_gp << 2) |
                                        ((long)vector_stream_blend_alpha_c_selector_gp << 4) |
                                        ((long)vector_stream_blend_color_d_selector_gp << 6) | 0x8000000000L);
    font_queue_vu_state();
    first_row = rows[0];
    params_ptr = params;
    pos = rows[0] + 12;
    rotation = l06_vector_stream_copy_rotations;
    row = first_row;
    for (i = 0; i < FENCE_ROWS; i++) {
        euler_to_matrix(row, rotation);
        rotation += 4;
        multiply_matrix(row, fence, row);
        row += 16;
        FastVecAdd(pos, pos, &moby->pos);
        pos[2] += (float)i * 1.7f + 0.6f;
        pos[3] = 1.0f;
        pos += 16;
    }
    /* Each call of blarg_draw_strand_strip draws all four arcs. params: life, fade, timers, colors, points, texture. */
    params[0] = vector_stream_regen_ticks;
    params[2] = (int)vars->timer;
    params[1] = vector_stream_fade_ticks;
    params[3] = vector_stream_timer_threshold_color_gp;
    params[4] = vector_stream_cycle_boundary_color_gp;
    *(float *)&params[7] = vector_stream_texture_u_step_gp;
    *(float *)&params[8] = vector_stream_uv_scroll;
    params[5] = FENCE_ARC_POINTS;
    params[6] = (int)vars;
    pos = first_row; /* from here on the matrix of a row */
    for (j = 3; j >= 0; j--) {
        blarg_draw_strand_strip(params_ptr, pos);
        pos += 16;
    }
}

/* ---- Help hints ---- */

#define GADGEBOT_COUNT 6

extern MoveUsage help_records[];
extern s32 gameplay_event_frame_count MACRO_ADDR;
extern u8 item_available_taunter[];

struct HelpHintVars {
    s32 gadgebot[GADGEBOT_COUNT]; /* 0x00: -1 none */
    s32 frog_group; /* 0x18: the Gadgebots are of use once they are dead */
    s32 bot_lock; /* 0x1C: a door lock that opens for a Gadgebot; not read here */
    s32 bot_hint_cuboid; /* 0x20 */
    s32 glide_hint_cuboid; /* 0x24 */
    s32 commando; /* 0x28: the Taunter hints come once it is dead */
    s32 trespasser_pad; /* 0x2C */
};


/*
 * Shows the help messages of the level: gliding, the Gadgebots, their device, and the Taunter.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/vendor/003083b0.c, FUN_L06_003083b0.
 */
void Level6_UpdateHelpHints(Moby *moby) {
    struct HelpHintVars *vars = (struct HelpHintVars *)moby->pvars;
    Moby *bot;
    int i;
    int j;
    int elapsed;
    if (help_records[HELP_RECORD_HOLD_JUMP_TO_GLIDE].count == 0 &&
        is_point_in_cuboid(&g_hero.motion.pos, vars->glide_hint_cuboid)) {
        help_request(HELP_HOLD_JUMP_TO_GLIDE, HELP_RECORD_HOLD_JUMP_TO_GLIDE);
    }
    if (help_records[HELP_RECORD_GADGEBOT_COMMANDS].count == 0) {
        for (i = 0; i < GADGEBOT_COUNT; i++) {
            /* KEPT: a sum of bytes, because an index adds in the other order. */
            if (vars->gadgebot[i] != -1 &&
                ((Moby *)((char *)level_mobys_q + (vars->gadgebot[i] << 8)))->state != GADGEBOT_IN_CONTAINER) {
                help_request(HELP_GADGEBOT_COMMANDS, HELP_RECORD_GADGEBOT_COMMANDS);
            }
        }
    }
    if (help_records[HELP_RECORD_USE_TAUNTER].count == 0 || help_records[HELP_RECORD_BUY_TAUNTER].count == 0) {
        Moby *commando = &level_mobys_q[vars->commando];
        if (commando == 0 || commando->state == MOBY_FREE || commando->state == MOBY_DELETED) {
            /* item_available[ITEM_TAUNTER]. The hint not shown counts as used, so only one of the two ever comes. */
            if (item_available_taunter[0]) {
                help_request(HELP_USE_TAUNTER, HELP_RECORD_USE_TAUNTER);
                COUNT_USE(help_records[HELP_RECORD_BUY_TAUNTER])
            } else {
                help_request(HELP_BUY_TAUNTER, HELP_RECORD_BUY_TAUNTER);
                COUNT_USE(help_records[HELP_RECORD_USE_TAUNTER])
            }
        }
    }
    if (is_point_in_cuboid(&g_hero.motion.pos, vars->bot_hint_cuboid) &&
        count_active_moby_group_members(vars->frog_group, -1) == 0) {
        for (j = 0; j < GADGEBOT_COUNT; j++) {
            /* BUG: for -1 (two of the six in this level) the last test below looks at the moby before the first one. */
            bot = &level_mobys_q[vars->gadgebot[j]];
            if (vars->gadgebot[j] != -1 && bot != 0 && bot->state != MOBY_FREE && bot->state != MOBY_DELETED &&
                bot->state != GADGEBOT_IN_CONTAINER) {
                /*
                 * The first visit is only counted. last_time (in 10 seconds) follows the clock while the hero is here,
                 * so the hint comes when he returns later. last_time is rounded down, so 8 to 18 seconds are enough.
                 */
                if (help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE].count != 0) {
                    elapsed = scale_ticks(gameplay_event_frame_count) -
                              help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE].last_time * USAGE_TIME_UNIT;
                    if ((int)(scale_ticks(18) * 60.0f) < elapsed ||
                        help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE].last_time * USAGE_TIME_UNIT == 0) {
                        help_request(HELP_GADGEBOTS_BOT_DEVICE, HELP_RECORD_GADGEBOTS_BOT_DEVICE);
                    } else if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT >
                               help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE].last_time) {
                        help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE].last_time =
                            scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                    }
                } else {
                    COUNT_USE(help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE])
                }
            }
            if (bot == 0 || bot->state == MOBY_FREE || bot->state == MOBY_DELETED) {
                help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE].count =
                    HELP_RECORD_NEVER; /* even when others are left */
            }
        }
    }
    /* 37: the Trespasser pad was used. */
    if (gSpecialItems[37] == 0) {
        Moby *pad = &level_mobys_q[vars->trespasser_pad];
        if (vars->trespasser_pad != -1 && pad->command != 0) {
            gSpecialItems[37] = 1;
        }
    }
}

/* ---- Spark emitter ---- */

struct SparkEmitterVars {
    s32 bursts; /* 0x00: which of the last two states it goes to, 0 for SPRAYS */
    s32 waits_for_start; /* 0x04: for the camera flight of the escape countdown */
    u8 pad_08[24];
    s32 spray_timer; /* 0x20 */
    s32 burst_timer; /* 0x24 */
    s32 start_delay; /* 0x28 */
};

/* Moby.state of a spark emitter. */
enum {
    SPARK_EMITTER_SETUP = 0,
    SPARK_EMITTER_WAITS = 1,
    SPARK_EMITTER_STARTS = 2,
    SPARK_EMITTER_SPRAYS = 3, /* one spark, or now and then 5 to 9, about twice a second */
    SPARK_EMITTER_BURSTS = 4 /* single sparks, and five at once every second or two */
};

extern float spark_burst_rotation_row0_scale SDATA(spark_burst_rotation_row0_scale);
extern float spark_burst_initial_z_scale SDATA(spark_burst_initial_z_scale);
extern float spark_burst_rotation_row1_scale_variation SDATA(spark_burst_rotation_row1_scale_variation);
extern float spark_burst_vector_scale_variation SDATA(spark_burst_vector_scale_variation);
extern int spark_burst_emission_random_span SDATA(spark_burst_emission_random_span);
extern int l06_spark_burst_second_frame_count_base SDATA(l06_spark_burst_second_frame_count_base);
extern int l06_spark_burst_third_frame_count_base SDATA(l06_spark_burst_third_frame_count_base);
extern float spark_burst_emission_scale_variation SDATA(spark_burst_emission_scale_variation);
extern float spark_burst_rotation_vector_w_range_start SDATA(spark_burst_rotation_vector_w_range_start);
extern float spark_burst_rotation_vector_w_range_end SDATA(spark_burst_rotation_vector_w_range_end);
extern float spark_burst_z_adjusted_vector_w_range_start SDATA(spark_burst_z_adjusted_vector_w_range_start);
extern float spark_burst_z_adjusted_vector_w_range_end SDATA(spark_burst_z_adjusted_vector_w_range_end);
extern int spark_burst_start_color_from SDATA(spark_burst_start_color_from);
extern int spark_burst_start_color_to SDATA(spark_burst_start_color_to);
extern int spark_burst_end_color_from SDATA(spark_burst_end_color_from);
extern int spark_burst_end_color_to SDATA(spark_burst_end_color_to);
extern float spark_spray_rotation_row0_scale SDATA(spark_spray_rotation_row0_scale);
extern float spark_spray_second_vector_scale SDATA(spark_spray_second_vector_scale);
extern float spark_spray_z_subtraction_rate SDATA(spark_spray_z_subtraction_rate);
extern float spark_spray_vector_scale_variation SDATA(spark_spray_vector_scale_variation);
extern float spark_spray_offset_random_range_end SDATA(spark_spray_offset_random_range_end);
extern int spark_spray_emission_random_span SDATA(spark_spray_emission_random_span);
extern int l06_spark_spray_second_frame_count_base SDATA(l06_spark_spray_second_frame_count_base);
extern int l06_spark_spray_third_frame_count_base SDATA(l06_spark_spray_third_frame_count_base);
extern float spark_spray_emission_scale_variation SDATA(spark_spray_emission_scale_variation);
extern float spark_spray_rotation_vector_w_range_start SDATA(spark_spray_rotation_vector_w_range_start);
extern float spark_spray_rotation_vector_w_range_end SDATA(spark_spray_rotation_vector_w_range_end);
extern float spark_spray_z_adjusted_vector_w_range_start SDATA(spark_spray_z_adjusted_vector_w_range_start);
extern float spark_spray_z_adjusted_vector_w_range_end SDATA(spark_spray_z_adjusted_vector_w_range_end);
extern int spark_spray_start_color_from SDATA(spark_spray_start_color_from);
extern int spark_spray_start_color_to SDATA(spark_spray_start_color_to);
extern int spark_spray_end_color_from SDATA(spark_spray_end_color_from);
extern int spark_spray_end_color_to SDATA(spark_spray_end_color_to);
extern int spark_spray_timer_range_start SDATA(spark_spray_timer_range_start);
extern int spark_spray_timer_range_end SDATA(spark_spray_timer_range_end);
extern int spark_spray_lookup_index_and_flags SDATA(spark_spray_lookup_index_and_flags);

/*
 * Throws sparks in one of two ways, see its last two states. One that waits is started by the escape countdown, with a
 * small explosion.
 */
void spark_emitter_update(Moby *m) {
    struct SparkEmitterVars *vars = (struct SparkEmitterVars *)m->pvars;
    Vec4A bounds;
    Vec4A velocity;
    Vec4A accel;
    Vec4A spread;

    qcopy(&bounds, &m->pos);
    bounds.w = 3.0f;
    if (FastBSphereCheck(&bounds, 64.0f) == -1) {
        return;
    }
    switch (m->state) {
        case SPARK_EMITTER_SETUP:
            euler_rotation_basis(&m->rot_row0, &m->rot);
            if (vars->waits_for_start != 0) {
                m->state = SPARK_EMITTER_WAITS;
            } else if (vars->bursts != 0) {
                m->state = SPARK_EMITTER_BURSTS;
            } else {
                m->state = SPARK_EMITTER_SPRAYS;
            }
            break;
        case SPARK_EMITTER_STARTS:
            if (fast_dec_timer(&vars->start_delay)) {
                spawn_small_explosion(m, &m->pos, -1, 0.333f, 13.0f);
                if (vars->bursts != 0) {
                    m->state = SPARK_EMITTER_BURSTS;
                } else {
                    m->state = SPARK_EMITTER_SPRAYS;
                }
            }
            break;
        case SPARK_EMITTER_BURSTS: {
            int count = 1;
            int k;
            if (fast_dec_timer(&vars->burst_timer)) {
                count = 5;
                vars->burst_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(60.0f, 120.0f)));
            }
            if (random_integer_below(4) != 0 && count < 2) {
                return;
            }
            for (k = 0; k < count; k++) {
                int start_color, end_color, in_ticks, mid_ticks, out_ticks;
                float z;
                vec_scale_to_length(
                    &velocity, &m->rot_row0,
                    spark_burst_rotation_row0_scale *
                        (random_float_between(-spark_burst_vector_scale_variation, spark_burst_vector_scale_variation) +
                         1.0f) *
                        g_frame_time);
                z = spark_burst_initial_z_scale *
                    (random_float_between(-spark_burst_vector_scale_variation, spark_burst_vector_scale_variation) +
                     1.0f) *
                    g_frame_time;
                clear_u64_value(&accel);
                accel.z = z;
                vec_scale_to_length(&spread, &m->rot_row1,
                                    random_float_between(-spark_burst_rotation_row1_scale_variation,
                                                         spark_burst_rotation_row1_scale_variation) *
                                        g_frame_time);
                FastVecAdd(&accel, &accel, &spread);
                velocity.w = random_float_between(spark_burst_rotation_vector_w_range_start,
                                                  spark_burst_rotation_vector_w_range_end);
                accel.w = random_float_between(spark_burst_z_adjusted_vector_w_range_start,
                                               spark_burst_z_adjusted_vector_w_range_end);
                start_color = FastTweenColor(spark_burst_start_color_from, spark_burst_start_color_to,
                                             random_float_between(0.0f, 1.0f));
                end_color = FastTweenColor(spark_burst_end_color_from, spark_burst_end_color_to,
                                           random_float_between(0.0f, 1.0f));
                in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                    (float)spark_burst_emission_random_span * random_float_between(0.0f, 1.0f) + 1.0f));
                mid_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                    (float)l06_spark_burst_second_frame_count_base *
                    (random_float_between(-spark_burst_emission_scale_variation, spark_burst_emission_scale_variation) +
                     1.0f)));
                out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                    (float)l06_spark_burst_third_frame_count_base *
                    (random_float_between(-spark_burst_emission_scale_variation, spark_burst_emission_scale_variation) +
                     1.0f)));
                PartType02Spawn(&m->pos, &velocity, &accel, start_color, end_color, in_ticks, mid_ticks, out_ticks, -1);
            }
            break;
        }
        case SPARK_EMITTER_SPRAYS:
            if (fast_dec_timer(&vars->spray_timer)) {
                int count;
                int k;
                vars->spray_timer = truncate_float_to_s32(scale_by_frame_scale_sq(
                    random_float_between((float)spark_spray_timer_range_start, (float)spark_spray_timer_range_end)));
                count = random_integer_below(7) ? 1 : random_integer_below(5) + 5;
                for (k = 0; k < count; k++) {
                    int start_color, end_color, in_ticks, mid_ticks, out_ticks;
                    random_vector(&spread, 0.0f, spark_spray_offset_random_range_end * g_frame_time);
                    vec_scale_to_length(&velocity, &m->rot_row0,
                                        spark_spray_rotation_row0_scale *
                                            (random_float_between(-spark_spray_vector_scale_variation,
                                                                  spark_spray_vector_scale_variation) +
                                             1.0f) *
                                            g_frame_time);
                    FastVecAdd(&velocity, &velocity, &spread);
                    vec_scale_to_length(&accel, &velocity,
                                        spark_spray_second_vector_scale *
                                            (random_float_between(-spark_spray_vector_scale_variation,
                                                                  spark_spray_vector_scale_variation) +
                                             1.0f) *
                                            g_frame_time);
                    accel.z = accel.z - spark_spray_z_subtraction_rate * g_frame_time;
                    velocity.w = random_float_between(spark_spray_rotation_vector_w_range_start,
                                                      spark_spray_rotation_vector_w_range_end);
                    accel.w = random_float_between(spark_spray_z_adjusted_vector_w_range_start,
                                                   spark_spray_z_adjusted_vector_w_range_end);
                    start_color = FastTweenColor(spark_spray_start_color_from, spark_spray_start_color_to,
                                                 random_float_between(0.0f, 1.0f));
                    end_color = FastTweenColor(spark_spray_end_color_from, spark_spray_end_color_to,
                                               random_float_between(0.0f, 1.0f));
                    in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                        (float)spark_spray_emission_random_span * random_float_between(0.0f, 1.0f) + 1.0f));
                    mid_ticks = truncate_float_to_s32(
                        scale_by_frame_scale_sq((float)l06_spark_spray_second_frame_count_base *
                                                (random_float_between(-spark_spray_emission_scale_variation,
                                                                      spark_spray_emission_scale_variation) +
                                                 1.0f)));
                    out_ticks = truncate_float_to_s32(
                        scale_by_frame_scale_sq((float)l06_spark_spray_third_frame_count_base *
                                                (random_float_between(-spark_spray_emission_scale_variation,
                                                                      spark_spray_emission_scale_variation) +
                                                 1.0f)));
                    PartType02Spawn(&m->pos, &velocity, &accel, start_color, end_color, in_ticks, mid_ticks, out_ticks,
                                    spark_spray_lookup_index_and_flags);
                }
            }
            break;
    }
}

/*
 * Starts the waiting spark emitters of a group that the camera can see. The countdown calls it in each frame of its
 * camera flight; those that never come into view never start.
 */
void activate_listed_spark_emitters(int group) {
    short *p;
    Moby *m;
    struct SparkEmitterVars *vars;
    float bounds[4];
    if (blarg_moby_groups[group] != 0) {
        p = blarg_moby_groups[group];
        do {
            m = &level_mobys_q[*(u16 *)p & 0x7FFF];
            if (m->oclass == MOBY_CLASS_SPARK_EMITTER && m->state == SPARK_EMITTER_WAITS) {
                qcopy(bounds, &m->pos);
                bounds[3] = 0.25f;
                if (FastBSphereCheck(bounds, 64.0f) >= 0) {
                    vars = (struct SparkEmitterVars *)m->pvars;
                    m->state = SPARK_EMITTER_STARTS;
                    vars->start_delay =
                        truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(30.0f, 60.0f)));
                }
            }
        } while (*p++ >= 0);
    }
}

/* ---- Sparks on the infobot ---- */

extern CutsceneState blarg_cutscene_state;

/*
 * Makes sparks on the infobot in the first 127 ticks of SCENE_AFTER_MOVIE, where it is the third moby. The scene in
 * which the hero takes the infobot is another one.
 */
void infobot_sparks_update_l06(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (level_game_mode_q == GAME_MODE_CUTSCENE) {
                CutsceneState *cutscene = &blarg_cutscene_state;
                if (cutscene->scene == SCENE_AFTER_MOVIE) {
                    if (scale_ticks(127) >= cutscene->frame) {
                        spawn_infobot_glow((int)cutscene->mobys[2]);
                    }
                }
            }
            break;
    }
}

/* ---- Breakable props ---- */

/* Moby.state of a breakable prop. */
enum { PROP_SETUP = 0, PROP_WAITS = 1, PROP_BREAKS = 2 };

/* The classes that a broken prop turns into. */
#define ORANGE_PROP_BROKEN 1661
#define ORANGE_PROP_SHARD 1662
#define BLUE_PROP_BROKEN 1665
#define BLUE_PROP_SHARD 1666

extern float blarg_zero_vec[] MACRO_ADDR;

/*
 * A round orange prop that breaks at one hit: bolts, two shards and a broken copy in its place.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay_vendor_003083b0.c, FUN_L06_00309e08.
 */
void orange_prop_update(Moby *moby) {
    int was_hit = 0;
    struct HitMessage *hit = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case PROP_SETUP:
            moby->state = PROP_WAITS;
            break;
        case PROP_WAITS:
            if (hit != 0 && hit->damage > 0.0f) {
                was_hit = 1;
            }
            if (was_hit) {
                moby->state = PROP_BREAKS;
            }
            break;
        case PROP_BREAKS: {
            Moby *broken;
            Moby_PlaySound(0, 0, (int)moby);
            spawn_proximity_gated_bolts(moby);
            SpawnBreakFragment(moby, ORANGE_PROP_SHARD, &moby->pos, &moby->rot, 0, 0, 0.0f, blarg_zero_vec,
                               blarg_zero_vec, blarg_zero_vec);
            SpawnBreakFragment(moby, ORANGE_PROP_SHARD, &moby->pos, &moby->rot, 0, 0, 0.0f, blarg_zero_vec,
                               blarg_zero_vec, blarg_zero_vec);
            broken = CreateMoby(ORANGE_PROP_BROKEN);
            if (broken != 0) {
                broken->visible = 1;
                broken->draw_dist = 255;
                qcopy(&broken->pos, &moby->pos);
                qcopy(&broken->rot, &moby->rot);
                broken->spawn_frame = moby->spawn_frame;
                moby_build_matrix(broken);
            }
            DeleteMoby(moby);
            break;
        }
    }
}

/* As orange_prop_update, for a blue one. */
void blue_prop_update(Moby *moby) {
    int was_hit = 0;
    struct HitMessage *hit = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case PROP_SETUP:
            moby->state = PROP_WAITS;
            break;
        case PROP_WAITS:
            if (hit != 0 && hit->damage > 0.0f) {
                was_hit = 1;
            }
            if (was_hit) {
                moby->state = PROP_BREAKS;
            }
            break;
        case PROP_BREAKS: {
            Moby *broken;
            Moby_PlaySound(0, 0, (int)moby);
            spawn_proximity_gated_bolts(moby);
            SpawnBreakFragment(moby, BLUE_PROP_SHARD, &moby->pos, &moby->rot, 0, 0, 0.0f, blarg_zero_vec,
                               blarg_zero_vec, blarg_zero_vec);
            SpawnBreakFragment(moby, BLUE_PROP_SHARD, &moby->pos, &moby->rot, 0, 0, 0.0f, blarg_zero_vec,
                               blarg_zero_vec, blarg_zero_vec);
            broken = CreateMoby(BLUE_PROP_BROKEN);
            if (broken != 0) {
                broken->visible = 1;
                broken->draw_dist = 255;
                qcopy(&broken->pos, &moby->pos);
                qcopy(&broken->rot, &moby->rot);
                broken->spawn_frame = moby->spawn_frame;
                moby_build_matrix(broken);
            }
            DeleteMoby(moby);
            break;
        }
    }
}
