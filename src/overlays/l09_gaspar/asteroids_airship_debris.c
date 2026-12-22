/* Most objects of Gaspar (level 9), the Blarg depot: the airships and the chains and refueling stations that hold
   them (classes 1172, 1181-1189), the asteroids (263-267), displays and barriers that break in steps (276, 1285), the
   turret the hero can use (1201), the lifts (1150, 1151), floating platforms (664, 1293, 1320), the shuttle (1766)
   and the Helpdesk hint (1000). The page docs/game/gaspar.md tells how they work together.
   Starts at 0x002C2B08 (was vendor_002C2B08.c). */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/records.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/vuchain.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "data/level_09.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/helicopter_gunship_and_spawners.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "game/render/partupd.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/scoutbot_and_paratrooper.h"
#include "overlays/shared/moby_path_advance.h"
#include "asm_functions/level_09.h"
#include "overlays/shared/spawner_and_chase_enemies.h"
#include "overlays/l09_gaspar/sky_shells.h"
#include "overlays/l09_gaspar/shuttle_and_breakables.h"
#include "overlays/shared/pivot_reorientation.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/pad.h"
#include "enums/ground_type.h"
#include "structs/moby_anim.h"
#include "structs/voice.h"
#include "structs/path.h"
#include "structs/checkpoint.h"
#include "enums/special_item.h"
#include "enums/skill_point.h"
#include "pvars/elevator.h"
#include "pvars/shuttle.h"
#include "structs/usage_stats.h"
#include "structs/gs_packet.h"
#include "structs/textured_grid.h"
#include "structs/view.h"
#include "enums/item_id.h"
#include "structs/camera.h"
#include "structs/manipulator.h"
#include "structs/point_light.h"
#include "structs/collision.h"
#include "structs/moby_ride.h"
#include "structs/target_info.h"
#include "structs/color_fade.h"
#include "structs/hit_response.h"
#include "enums/help_record.h"
#include "overlays/shared/frame_counts.h"
extern u8 gSpecialItems[];
extern Hero g_hero;
extern u8 saved_mission_state[];
extern char voice_pool[];
extern char hero_pos[];
extern u8 gSkillPoints[];
extern char g_controller_state[];

extern char level_moby_killed[];
extern u32 pad0_pressed;
extern char sound_probe_ignore[];

#define LIQUID_HEIGHT 25.0f /* the surface of what covers the ground of the level */

extern CameraSystem gaspar_camera; /* the camera of the level */

/* Vars of a refueling station. */
struct RefuelingStationVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    s32 next_moby; /* 0x70 the first link of its chain: place in gaspar_mobys, -1 none */
    s16 timer; /* 0x74 frames from the command to the explosion */
    s16 airship; /* 0x76 number of its airship, -1 none */
    s32 linked_moby; /* 0x78 another moby that gets the command: place in gaspar_mobys, -1 none */
    s32 voice; /* 0x7C -1 none */
};

/* Vars of the platforms that float: MOBY_CLASS_PLATFORM_664 and the wrecks of the airships. */
struct FloatingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    Vec4 tilt; /* 0x60 x and y: how it leans to the hero, without the wobble */
    Vec4 tilt_velocity; /* 0x70 */
    s32 is_set_up; /* 0x80 */
    f32 rest_z; /* 0x84 its height with nobody on it */
    s32 timer; /* 0x88 frames until it rises again, after the hero left it */
    s32 airship; /* 0x8C of a wreck: the airship part it waits for, in gaspar_mobys; -1 none */
    f32 wobble_phase; /* 0x90 angles of the wobble */
    f32 wobble_direction; /* 0x94 */
    f32 bob_phase; /* 0x98 */
    f32 bob_height; /* 0x9C what is in pos.z from the bobbing */
};

/* ---- The liquid */

extern int *l09_packet MACRO_ADDR;
/* KEPT: some of the code reads the cursor again where the compiler would keep it. */
#define PACKET_AGAIN (*(int **)&l09_packet)
#define PACKET_VOLATILE (*(int *volatile *)&l09_packet)

extern int gaspar_visibomb_missile_cam_flag MACRO_ADDR;
extern u64 gaspar_textured_grid_tex0 MACRO_ADDR;
extern unsigned short strip_vu_program_rows[];
extern int strip_vu_program[];
extern int scaled_entries_gs_setup_packet[];
extern float gaspar_camera_pos[];
extern ViewParams gaspar_view_params;
extern float gaspar_textured_grid_saved_fog_near_distance MACRO_ADDR;
extern float gaspar_textured_grid_saved_fog_far_distance MACRO_ADDR;
extern float gaspar_textured_grid_saved_fog_near_intensity MACRO_ADDR;
extern float gaspar_textured_grid_saved_fog_far_intensity MACRO_ADDR; /* the last of the four: fog_far_intensity */

/* The matrices before gaspar_camera_pos, for places taken from the camera and times 1024. */
#define VIEW_TO_SCREEN (gaspar_camera_pos - 64)
#define VIEW_TO_FAR_CLIP (gaspar_camera_pos - 32)

/* One of the surfaces */
typedef struct OverlaySurface {
    Vec4f bounds; /* 0x00 a sphere about it */
    s32 vertices; /* 0x10 address */
    f32 *texture_places; /* 0x14 two for each vertex */
    s32 pad_18;
    s32 vertex_count; /* 0x1C */
} OverlaySurface;

/* Draws `count` surfaces with an environment texture over them, at half the texture scale. `grid` has the fog that is
   used meanwhile and how strong the layer is. The old fog comes back at the end.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/entities/0021e538.c, FUN_L09_002c1978. */
void build_packet_and_draw_scaled_entries(void *grid_ptr, void *surfaces, int count) {
    TexturedGrid *grid = grid_ptr;
    int i;
    int j;
    int *packet;
    u64 *regs;
    float matrix[12];
    float offset[4];
    u64 fog_color;
    int *vertex_colors;
    int vertex_color;
    ViewParams *view = &gaspar_view_params;
    float old_near = view->fog_near;
    float old_far = view->fog_far;
    float old_near_intensity = view->fog_near_intensity;
    float old_far_intensity = view->fog_far_intensity;
    gaspar_textured_grid_saved_fog_near_distance = old_near;
    gaspar_textured_grid_saved_fog_far_distance = old_far;
    gaspar_textured_grid_saved_fog_near_intensity = old_near_intensity;
    gaspar_textured_grid_saved_fog_far_intensity = old_far_intensity;
    if (gaspar_visibomb_missile_cam_flag != GRID_FOG_OF_LEVEL) {
        view->fog_near = grid->fog_near;
        view->fog_far = grid->fog_far;
        view->fog_near_intensity = grid->fog_near_intensity;
        view->fog_far_intensity = grid->fog_far_intensity;
    }
    UpdateViewContext();
    update_camera_view_matrices();
    set_scale_matrix(matrix, 1024.0f);
    FastVecScale(offset, gaspar_camera_pos, -1024.0f); /* KEPT: nothing uses it */
    offset[3] = 1.0f;
    /* The VU program that draws text and flat shapes, with the matrices of this view */
    VU1_addDataRef(strip_vu_program, strip_vu_program_rows[0]);
    {
        int *setup;
        int *setup_end;
        PACKET_VOLATILE[0] = DMA_CNT(0); /* its length comes below */
        PACKET_AGAIN[1] = 0;
        PACKET_VOLATILE[2] = VIF_FLUSH;
        PACKET_AGAIN[3] = VIF_STCYCL(4, 4);
        setup = PACKET_AGAIN;
        setup[4] = 0;
        setup[5] = 0;
        setup[6] = 0;
        setup[7] = VIF_UNPACK_V4_32(12, 0x3A4);
        multiply_matrix(setup + 8, VIEW_TO_SCREEN, matrix);
        multiply_matrix(setup + 24, VIEW_TO_FAR_CLIP, matrix);
        /* GIF tag: a strip of textured triangles with fog: ST, RGBAQ and XYZF2 for each vertex */
        setup[40] = 0x8000;
        setup[41] = 0x303EC000;
        setup[42] = 0x412;
        *(float *)(setup + 43) = view->fog_scale;
        setup_end = setup + 44;
        qcopy(setup_end, view->scale);
        setup_end = setup + 48;
        qcopy(setup_end, view->offset);
        *(float *)(setup + 52) = view->fog_far_intensity;
        {
            float near_intensity = view->fog_near_intensity;
            setup[56] = VIF_BASE(0);
            setup[57] = VIF_OFFSET(0x1D2);
            *(float *)(setup + 53) = near_intensity;
        }
        setup[58] = VIF_MSCALF(0);
        setup[54] = 0;
        setup[55] = 0;
        setup[59] = 0;
        setup_end = setup + 60;
        {
            int *tag = PACKET_AGAIN;
            *tag |= (((int)setup_end - (int)tag) >> 4) - 1;
        }
        l09_packet = setup_end;
        setup[60] = DMA_REF(3);
    }
    PACKET_AGAIN[1] = (int)scaled_entries_gs_setup_packet;
    PACKET_AGAIN[2] = 0;
    PACKET_AGAIN[3] = VIF_DIRECT(3);
    {
        int *tag = PACKET_AGAIN + 4;
        l09_packet = tag;
        tag[0] = DMA_CNT(8);
    }
    PACKET_AGAIN[1] = 0;
    PACKET_AGAIN[2] = 0;
    PACKET_AGAIN[3] = VIF_DIRECT(8);
    packet = PACKET_AGAIN;
    regs = (u64 *)(packet + 4);
    l09_packet = packet + 4;
    fog_color = grid->fog_color[0] | grid->fog_color[1] << 8 | grid->fog_color[2] << 16;
    /* KEPT: read as a cast, so that it comes after the stores of the cursor. */
    if (*(int *)&gaspar_visibomb_missile_cam_flag == GRID_FOG_OF_LEVEL) {
        fog_color = (long)(view->fog_color[0] | (view->fog_color[1] << 8) | (view->fog_color[2] << 16));
    }
    {
        u64 test = grid->alpha;
        u64 value;
        regs[0] = 0x7000000000008001ULL; /* GIF tag: 7 registers, each with its number */
        regs[1] = 0xEEEEEEEEULL;
        value = grid->alpha;
        regs[3] = GS_REG_ALPHA;
        *(u64 *)&regs[2] = (value << 32) | GS_BLEND_MIX_FIXED; /* KEPT: the cast stores it before the next read */
        test = test <= 96U ? GS_DEPTH_CLOSER | GS_FAIL_COLOUR | 0x70B : GS_DEPTH_CLOSER | GS_FAIL_COLOUR | 0x60A;
        value = test;
        regs[4] = *(u64 *)&gaspar_textured_grid_tex0;
        vertex_color = 0x757C8E;
        regs[5] = GS_REG_TEX0;
        regs[6] = (long)fog_color;
        regs[7] = GS_REG_FOGCOL;
        regs[8] = GS_CLAMP_REPEAT;
        regs[9] = GS_REG_CLAMP;
        regs[10] = GS_DEPTH_CLOSER;
        regs[11] = GS_REG_TEST;
        regs[12] = GS_TEX1_SMOOTH;
        regs[13] = GS_REG_TEX1;
        regs[14] = value;
        regs[15] = GS_REG_TEST;
        l09_packet = (int *)(regs + 16);
    }
    /* In the scratchpad: one colour for every vertex, and at 4096 the places on the texture. */
    vertex_colors = (int *)SCRATCHPAD;
    for (i = 255; i >= 0; i--) {
        vertex_colors[i] = vertex_color;
    }
    for (i = 0; i < count; i++) {
        OverlaySurface *surface = (OverlaySurface *)surfaces + i;
        int visible = FastBSphereCheck(surface, 256.0f);
        if (visible != -1) {
            int vertex_count = surface->vertex_count;
            float *source = surface->texture_places;
            float *destination = (float *)(SCRATCHPAD + 4096);
            if (vertex_count > 0) {
                j = vertex_count;
                do {
                    *destination++ = *source++ * 0.5f;
                    *destination++ = *source++ * 0.5f;
                } while (--j != 0);
            }
            draw_env_overlay_mesh(vertex_count, ((OverlaySurface *)surfaces)[i].vertices, SCRATCHPAD,
                                  (void *)(SCRATCHPAD + 4096), visible == 0);
        }
    }
    restore_view_after_textured_grid(grid);
}

/* ---- The airships */

#define AIRSHIP_FIRST_PART MOBY_CLASS_AIRSHIP_PART_1182
#define AIRSHIP_LAST_PART MOBY_CLASS_AIRSHIP_PART_1189

/* Vars of a part of an airship */
typedef struct AirshipPartVars {
    Vec4 velocity; /* 0x00 while it falls, per frame */
    Vec4 place; /* 0x10 where spawn_airship_part put it */
    f32 spin_x; /* 0x20 while it falls, per frame */
    f32 spin_y; /* 0x24 */
    s16 makes_parts; /* 0x28 of the leader: 1: it makes the other parts, 0: the level has them */
    s16 timer; /* 0x2A frames */
    Moby *leader; /* 0x2C 0 for the leader itself */
    Vec4 offset; /* 0x30 from the leader */
    f32 bob_phase; /* 0x40 of the leader: up and down */
    f32 bob_height; /* 0x44 what is in pos.z from it */
    f32 bob_size; /* 0x48 */
    f32 bob_speed; /* 0x4C degrees per second */
    f32 sway_phase; /* 0x50 of the leader: how much it leans, and to which side */
    f32 sway_direction; /* 0x54 */
    f32 sway_size; /* 0x58 degrees */
    f32 sway_speed; /* 0x5C degrees per second */
    f32 sway_turn_speed; /* 0x60 */
    f32 gravity; /* 0x64 per frame */
    s32 airship; /* 0x68 its number, for gSpecialItems; -1 none */
    Moby *parts[9]; /* 0x6C of the leader: by class, from 1182 */
} AirshipPartVars;

/* Moby.state of a part */
enum AirshipPartState {
    AIRSHIP_STARTS = 0,
    AIRSHIP_HANGS = 1,
    AIRSHIP_BURNS = 2, /* until its part of the time is over */
    AIRSHIP_EXPLODES = 3,
    AIRSHIP_FALLS = 4,
    AIRSHIP_SINKS = 5
};

/* Moby.command of a station, a link of a chain or an airship: 1 blows it up. The mobys pass it on to each other. */
#define BLOW_UP 1

/* Makes one more part of an airship from the part `leader`, turned like it, so that point 0 of its model lies at
   pos. */
Moby *spawn_airship_part(Moby *leader, Vec4 *pos, int cls) {
    Moby *m = CreateMoby(cls);
    if (m) {
        Vec4 point;
        Vec4 to_middle;
        Vec4f *place = &m->pos;
        AirshipPartVars *vars;
        m->update_dist = 255;
        m->draw_dist = 255;
        vars = (AirshipPartVars *)m->pvars;
        m->visible = 1;
        m->state = AIRSHIP_HANGS;
        qcopy(place, pos);
        qcopy(&vars->place, pos);
        vars->leader = leader;
        moby_build_matrix(m);
        moby_point_position(m, 0, &point);
        FastVecSub(&to_middle, pos, &point);
        transform_vector_by_basis(&to_middle, &to_middle, &leader->rot_row0);
        FastVecAdd(place, pos, &to_middle);
        qcopy(&m->rot, &leader->rot);
        *(VecQuad *)&m->rot_row0 = *(VecQuad *)&leader->rot_row0;
        *(VecQuad *)&m->rot_row1 = *(VecQuad *)&leader->rot_row1;
        *(VecQuad *)&m->rot_row2 = *(VecQuad *)&leader->rot_row2;
        moby_build_matrix(m);
    }
    return m;
}

extern Moby *gaspar_updated_mobys MACRO_ADDR;

/* The moby of a class that is nearest to pos, or 0. Its distance goes to *dist if given. */
Moby *find_nearest_moby_by_class(void *pos, int wanted_class, float *dist) {
    Moby *best = 0;
    float best_dist = 100000.0f;
    Moby *m;
    for (m = gaspar_updated_mobys; m != 0; m = m->next) {
        if (m->oclass == wanted_class) {
            float d = fast_vec_dist(pos, &m->pos);
            if (d < best_dist) {
                best_dist = d;
                best = m;
            }
        }
    }
    if (dist != 0) {
        *dist = best_dist;
    }
    return best;
}

typedef struct ColorPair {
    s32 color[2];
} ColorPair;

/* KEPT: one place on the stack for the matrices of a joint, two vectors, and the colours of the smoke. */
typedef union AirshipScratch {
    float matrix[4][4];
    Vec4 v[4];
    ColorPair smoke;
} AirshipScratch;

/* KEPT: the header has other types for it, and those give other code. */
extern void spawn_fire_particle_v(void *, void *, int, int, int, int, int, int, float,
                                  float) __asm__("func_L00_0026B890");

extern int truncate_float_to_s32(float);
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;

extern char airship_part_missing_parent_format[];
extern ColorPair airship_part_smoke_colors;

/* The splash where a part meets the liquid: how many particles, their colours, their velocity at the start and at the
   end (up, and out), how long they take for each of their three phases, and their size. */
extern int splash_count SDATA(airship_part_splash_count);
extern int splash_start_color SDATA(airship_part_splash_start_color);
extern int splash_end_color SDATA(airship_part_splash_end_color);
extern float splash_start_rise SDATA(airship_part_splash_start_rise);
extern float splash_end_rise SDATA(airship_part_splash_end_rise);
extern float splash_start_spread SDATA(airship_part_splash_start_spread);
extern float splash_end_spread SDATA(airship_part_splash_end_spread);
extern int splash_in_time SDATA(airship_part_splash_in_ticks);
extern int splash_mid_time SDATA(airship_part_splash_mid_ticks);
extern int splash_out_time SDATA(airship_part_splash_out_ticks);
extern float splash_start_size SDATA(airship_part_splash_start_size);
extern float splash_end_size SDATA(airship_part_splash_end_size);
/* How a part falls. Classes 1185 and 1186 have numbers of their own. Angles are in degrees. */
extern float part_min_gravity SDATA(airship_part_initial_downward_acceleration_range_start_gp);
extern float part_max_gravity SDATA(airship_part_initial_downward_acceleration_range_end_gp);
extern float part_1185_min_gravity SDATA(airship_part_downward_acceleration_override_range_start_gp);
extern float part_1185_max_gravity SDATA(airship_part_downward_acceleration_override_range_end_gp);
extern float part_speed_from_middle SDATA(airship_part_breakup_offset_velocity_scale_gp);
extern float part_speed_from_hero SDATA(airship_part_breakup_away_from_hero_speed_gp);
extern float part_1185_speed_from_hero SDATA(airship_part_breakup_away_from_hero_speed_override_gp);
extern float part_max_spin_x SDATA(airship_part_tumble_x_max);
extern float part_max_spin_y SDATA(airship_part_tumble_y_max);
extern float burning_airship_spin SDATA(airship_hull_wait_spin_rate);
/* Frames from the command to the explosion */
extern int part_min_burn_time SDATA(airship_part_breakup_delay_range_start_gp);
extern int part_max_burn_time SDATA(airship_part_breakup_delay_range_end_gp);

extern int airship_parts_this_frame SDATA(airship_parts_alive_count);

/* A part of an airship (classes 1182 to 1189). Class 1184 is the leader: the other seven find it within 20, keep
   their place on it, and copy its command. The leader bobs and sways. The command comes from the chain that holds
   the airship: then each part waits 10 to 50 frames, explodes, flies off with smoke, splashes in the liquid and
   sinks. The airship counts as down from then on, and is not there on a later visit. Each part also counts itself every
   frame, for the skill point in help_hints_update_l09. */
void airship_part_update(Moby *moby) {
    Vec4 vec;
    AirshipScratch scratch;
    float leader_matrix[4][4];
    float dist;
    int joint;
    AirshipPartVars *vars = (AirshipPartVars *)moby->pvars;

    airship_parts_this_frame++;
    switch (moby->state) {
        case AIRSHIP_STARTS: {
            float scale;

            moby_point_position(moby, 0, &vec);
            if (vars->airship != -1 && gSpecialItems[SPECIAL_ITEM_GASPAR_AIRSHIP_DOWN + vars->airship] != 0) {
                DeleteMoby(moby);
                return;
            }
            moby->draw_dist = 1023;
            if (moby->oclass == MOBY_CLASS_AIRSHIP_PART_1184) {
                if (vars->makes_parts != 0) {
                    int cls;
                    moby->draw_dist = 255;
                    vars->leader = 0;
                    for (cls = AIRSHIP_FIRST_PART; cls < AIRSHIP_LAST_PART + 1; cls++) {
                        if (cls != MOBY_CLASS_AIRSHIP_PART_1184) {
                            spawn_airship_part(moby, &vec, cls);
                        }
                    }
                }
            } else {
                Moby *leader;
                dist = 100000.0f;
                leader = find_nearest_moby_by_class(&moby->pos, MOBY_CLASS_AIRSHIP_PART_1184, &dist);
                if (dist < 20.0f) {
                    vars->leader = leader;
                    ((AirshipPartVars *)leader->pvars)->parts[moby->oclass - AIRSHIP_FIRST_PART] = moby;
                } else {
                    STUB_printf(airship_part_missing_parent_format, *(s16 *)&moby->save_id, moby->oclass, (double)dist);
                }
            }
            /* Where joint 0 is in the model, in units of the level */
            joint = 0;
            scale = moby->scale * (1.0f / 1024.0f);
            get_moby_joint_matrices(moby, 1, &joint, scratch.matrix);
            FastVecScale(&vars->offset, &scratch.v[3], scale);
            moby->state = AIRSHIP_HANGS;
            break;
        }
        case AIRSHIP_HANGS:
        case AIRSHIP_BURNS: {
            if (moby->oclass == MOBY_CLASS_AIRSHIP_PART_1184) {
                bob_moby(vars->bob_size, vars->bob_speed * DEG_TO_RAD * g_frame_time, moby, &vars->bob_phase,
                         &vars->bob_height);
                wobble_moby(moby, &vars->sway_phase, &vars->sway_direction, vars->sway_size * DEG_TO_RAD,
                            vars->sway_speed * DEG_TO_RAD * g_frame_time,
                            vars->sway_turn_speed * DEG_TO_RAD * g_frame_time);
            }
            if (moby->oclass != MOBY_CLASS_AIRSHIP_PART_1184 && vars->leader != 0 &&
                vars->leader->state != AIRSHIP_EXPLODES) {
                /* The place on the leader, turned as the leader is */
                Moby *leader = vars->leader;
                qcopy(&moby->rot, &leader->rot);
                euler_to_matrix(leader_matrix, &leader->rot);
                transform_vector(&vec, &vars->offset, leader_matrix);
                moby_point_position(vars->leader, 0, &scratch.v[0]);
                FastVecSub(&moby->pos, &scratch.v[0], &vec);
            }
            if (vars->leader != 0) {
                moby->flags &= ~MOBY_HIDDEN;
                moby->flags |= vars->leader->flags & MOBY_HIDDEN;
                moby->command = vars->leader->command;
            }
            if (moby->state == AIRSHIP_BURNS) {
                if (moby->oclass == MOBY_CLASS_AIRSHIP_PART_1184) {
                    moby->rot.x = FastAddRots(moby->rot.x, burning_airship_spin * DEG_TO_RAD * g_frame_time);
                }
                if (FastDecTimer(&vars->timer) != 0) {
                    moby->state = AIRSHIP_EXPLODES;
                }
            } else if (moby->command == BLOW_UP) {
                int i;
                moby->update_dist = 255;
                vars->timer = random_int_between(scale_ticks(part_min_burn_time), scale_ticks(part_max_burn_time));
                for (i = 0; i < 9; i++) {
                    if (vars->parts[i] != 0) {
                        vars->parts[i]->update_dist = 255;
                    }
                }
                moby->state = AIRSHIP_BURNS;
            }
            break;
        }
        case AIRSHIP_EXPLODES: {
            FastDecTimer(&vars->timer);
            gSpecialItems[SPECIAL_ITEM_GASPAR_ANY_AIRSHIP_DOWN] = 1;
            if (vars->airship != -1) {
                gSpecialItems[SPECIAL_ITEM_GASPAR_AIRSHIP_DOWN + vars->airship] = 1;
            }
            SetDeathBits(moby, 512, -1);
            spawn_small_explosion(moby, &moby->pos, -1, 4.0f, 13.0f);
            if (moby->oclass == MOBY_CLASS_AIRSHIP_PART_1184) {
                Moby_PlaySound(2, 0, (int)moby);
            }
            /* It flies away from the middle of the airship and from the hero, but level. */
            moby_point_position(moby, 0, &vec);
            FastVecSub(&vars->velocity, &moby->pos, &vec);
            FastVecScale(&vars->velocity, &vars->velocity, part_speed_from_middle * g_frame_time / 20.0f);
            FastVecSub(&scratch.v[0], &vec, &g_hero.motion.pos);
            if (moby->oclass >= MOBY_CLASS_AIRSHIP_PART_1185 && moby->oclass <= MOBY_CLASS_AIRSHIP_PART_1186) {
                vec_scale_to_length(&scratch.v[0], &scratch.v[0], part_1185_speed_from_hero * g_frame_time);
            } else {
                vec_scale_to_length(&scratch.v[0], &scratch.v[0], part_speed_from_hero * g_frame_time);
            }
            FastVecAdd(&vars->velocity, &vars->velocity, &scratch.v[0]);
            vars->velocity.f[2] = 0.0f;
            vars->spin_x = random_float_between(-(part_max_spin_x * DEG_TO_RAD * g_frame_time),
                                                part_max_spin_x * DEG_TO_RAD * g_frame_time);
            vars->spin_y = random_float_between(-(part_max_spin_y * DEG_TO_RAD * g_frame_time),
                                                part_max_spin_y * DEG_TO_RAD * g_frame_time);
            vars->timer = random_float_between(scale_ticks(90), scale_ticks(150));
            vars->gravity =
                random_float_between(part_min_gravity * g_frame_time_sq, part_max_gravity * g_frame_time_sq);
            if (moby->oclass >= MOBY_CLASS_AIRSHIP_PART_1185 && moby->oclass <= MOBY_CLASS_AIRSHIP_PART_1186) {
                /* A quarter of a turn in the time. BUG: spin_x / spin_x is always 1; the sign of the random spin was
                   meant (assumed). */
                vars->spin_x = vars->spin_x / vars->spin_x * (DEG(90) / vars->timer);
                vars->gravity = random_float_between(part_1185_min_gravity * g_frame_time_sq,
                                                     part_1185_max_gravity * g_frame_time_sq);
            }
            moby->collision = 0;
            moby->state = AIRSHIP_FALLS;
            break;
        }
        case AIRSHIP_FALLS:
            vars->velocity.f[2] -= vars->gravity;
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            moby->rot.x = FastAddRots(moby->rot.x, vars->spin_x);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin_y);
            if (moby->pos.x < 12.0f || moby->pos.x > 1011.0f || moby->pos.y < 12.0f || moby->pos.y > 1011.0f ||
                moby->pos.z < 12.0f || moby->pos.z > 1011.0f) {
                DeleteMoby(moby);
                return;
            }
            if (random_integer_below(3) == 0) {
                clear_vector(&vec);
                scratch.smoke = airship_part_smoke_colors;
                spawn_fire_particle_v(&moby->pos, &vec, 0x2F3F3F7F, scratch.smoke.color[random_integer_below(2)],
                                      random_int_between(scale_ticks(15), scale_ticks(20)),
                                      random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0, 400000.0f,
                                      random_float_between(8.0f, 16.0f) * g_frame_time);
            }
            if (moby->pos.z < LIQUID_HEIGHT) {
                int i;
                /* BUG: nothing sets x and y of the two velocities before the first particle (only the smoke above
                   clears the first one, in one frame of three), and each particle adds to those of the last one. */
                for (i = 0; i < splash_count; i++) {
                    float angle = random_angle_radians();
                    qcopy(&scratch.v[1], &moby->pos);
                    scratch.v[1].f[0] += random_float_between(-3.0f, 3.0f);
                    scratch.v[1].f[1] += random_float_between(-3.0f, 3.0f);
                    vec.f[2] = splash_start_rise * g_frame_time;
                    vec.f[0] += FastCos(angle) * splash_start_spread;
                    vec.f[1] += FastSin(angle) * splash_start_spread;
                    scratch.v[0].f[2] = splash_end_rise * g_frame_time;
                    scratch.v[0].f[0] += FastCos(angle) * splash_end_spread;
                    scratch.v[0].f[1] += FastSin(angle) * splash_end_spread;
                    vec.f[3] = splash_start_size;
                    scratch.v[0].f[3] = splash_end_size;
                    PartType02Spawn(
                        &scratch.v[1], &vec, &scratch.v[0], splash_start_color, splash_end_color,
                        truncate_float_to_s32(scale_frames(random_float_between(splash_in_time, splash_in_time * 2))),
                        truncate_float_to_s32(scale_frames(random_float_between(splash_mid_time, splash_mid_time * 2))),
                        truncate_float_to_s32(scale_frames(random_float_between(splash_out_time, splash_out_time * 2))),
                        -1);
                }
                FastVecScale(&vars->velocity, &vars->velocity, 0.45f);
                vars->spin_x *= 0.9f;
                vars->spin_y *= 0.9f;
                Moby_PlaySound(0, 0, (int)moby);
                moby->state = AIRSHIP_SINKS;
            }
            break;
        case AIRSHIP_SINKS:
            vars->velocity.f[2] -= g_frame_time_sq * 10.8f / 3.0f;
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            moby->rot.x = FastAddRots(moby->rot.x, vars->spin_x);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin_y);
            if (moby->pos.x < 12.0f || moby->pos.x > 1011.0f || moby->pos.y < 12.0f || moby->pos.y > 1011.0f ||
                moby->pos.z < 12.0f || moby->pos.z > 1011.0f) {
                DeleteMoby(moby);
            }
            break;
    }
}
/* ---- The asteroids */

/* AsteroidVars.mode: what an asteroid (classes 263 to 267) is */
enum AsteroidMode {
    ASTEROID_ON_BELT = 0, /* and the belt itself, which has Moby.command 0; the others have 1 */
    ASTEROID_FALLS = 1,
    ASTEROID_IS_FRAGMENT = 2
};

/* Its vars have three forms. The mode is at the same place in all of them. */
typedef struct FallingAsteroidVars {
    Vec4 place; /* 0x00 where it is; Moby.pos may be nearer to the camera */
    u8 pad_10[16];
    Vec4 target; /* 0x20 */
    u8 pad_30[16];
    f32 spin_x; /* 0x40 per frame */
    f32 spin_y; /* 0x44 */
    u8 pad_48[4];
    s32 mode; /* 0x4C AsteroidMode */
    f32 base_scale; /* 0x50 of a moby drawn at its place */
    f32 speed; /* 0x54 per frame */
    s32 voice; /* 0x58 */
} FallingAsteroidVars;

typedef struct AsteroidFragmentVars {
    Vec4 velocity; /* 0x00 */
    u8 pad_10[16];
    Vec4 place; /* 0x20 */
    u8 pad_30[16];
    f32 spin_x; /* 0x40 */
    f32 spin_y; /* 0x44 */
    u8 pad_48[4];
    s32 mode; /* 0x4C */
    f32 base_scale; /* 0x50 */
} AsteroidFragmentVars;

typedef struct BeltAsteroidVars {
    f32 beside[3]; /* 0x00 how far it is from the path */
    f32 speed; /* 0x0C per frame */
    s32 path; /* 0x10 the level gives it to the belt, -1 none */
    s32 point; /* 0x14 the point of the path it comes from */
    s32 count; /* 0x18 of the belt: how many are on the path */
    s32 timer; /* 0x1C of the belt: frames until the next one */
    Vec4 place; /* 0x20 on the path */
    Vec4 center; /* 0x30 of the path, but 10 below it; the belt has its center at the camera */
    f32 spin_x; /* 0x40 */
    f32 spin_y; /* 0x44 */
    s32 is_set_up; /* 0x48 */
    s32 mode; /* 0x4C */
    Moby *belt; /* 0x50 */
} BeltAsteroidVars;

#define FIRST_ASTEROID_CLASS MOBY_CLASS_ASTEROID_263 /* the first of four */
#define BELT_SIZE 50

/* What is further from the camera than this is drawn at this distance, and smaller by as much. */
#define ASTEROID_DRAW_DIST 100.0f

extern float frame_scale MACRO_ADDR;

/* Makes a fragment of an asteroid that hit something: an eighth to a quarter of its size, with some of its
   velocity. */
Moby *spawn_fading_asteroid_debris(Moby *owner, float *owner_velocity) {
    Moby *moby = CreateMoby(random_integer_below(4) + FIRST_ASTEROID_CLASS);
    if (moby != 0) {
        AsteroidFragmentVars *vars = (AsteroidFragmentVars *)moby->pvars;
        FallingAsteroidVars *owner_vars = (FallingAsteroidVars *)owner->pvars;
        Vec4 *place;
        float len;
        float scale;
        vars->velocity.f[0] = random_float_between(-2.0f, 2.0f);
        vars->velocity.f[1] = random_float_between(-2.0f, 2.0f);
        vars->velocity.f[2] = random_float_between(-2.0f, 2.0f);
        place = &vars->place;
        FastVecAdd(place, &vars->velocity, &owner_vars->place);
        vec_scale_to_length(&vars->velocity, &vars->velocity, g_frame_time * 50.0f);
        FastVecAdd(&vars->velocity, &vars->velocity, owner_velocity);
        FastVecScale(&vars->velocity, &vars->velocity, frame_scale * -0.7f + 1.0f);
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        vars->mode = ASTEROID_IS_FRAGMENT;
        moby->alpha = 127;
        scale = owner->scale * random_float_between(0.125f, 0.25f);
        moby->scale = scale;
        vars->base_scale = scale;
        vars->spin_x = random_float_between(-DEG(3), DEG(3));
        vars->spin_y = random_float_between(-DEG(3), DEG(3));
        FastVecSub(&moby->pos, place, gaspar_camera_pos);
        len = FastVecLength(&moby->pos);
        if (ASTEROID_DRAW_DIST < len) {
            vec_scale_to_length(&moby->pos, &moby->pos, ASTEROID_DRAW_DIST);
            FastVecAdd(&moby->pos, &moby->pos, gaspar_camera_pos);
            moby->scale = vars->base_scale * (ASTEROID_DRAW_DIST / len);
        } else {
            qcopy(&moby->pos, place);
            moby->scale = vars->base_scale;
        }
    }
    return moby;
}

/* Makes an asteroid that falls out of the sky at a point within 250 of (256, 256). It starts from far beside the
   level, at speed 110 to 130, and stops at the ground, or at the liquid. */
Moby *spawn_falling_asteroid(void) {
    Vec4 target;
    Moby *moby = CreateMoby(random_integer_below(4) + FIRST_ASTEROID_CLASS);
    if (moby != 0) {
        Vec4f *pos = &moby->pos;
        FallingAsteroidVars *vars = (FallingAsteroidVars *)moby->pvars;
        float radius = random_float_between(0.0f, 250.0f);
        float angle = random_float_between(-DEG(180), DEG(180));
        float len;
        target.f[0] = FastCos(angle) * radius;
        target.f[1] = FastSin(angle) * radius;
        target.f[0] += 256.0f;
        target.f[1] += 256.0f;
        target.f[2] = 100.0f;
        moby->pos.x = 1000.0f;
        moby->pos.y = 500.0f;
        moby->pos.z = random_float_between(200.0f, 250.0f);
        FastVecAdd(pos, pos, &target);
        qcopy(&vars->place, pos);
        moby->scale *= random_float_between(0.5f, 1.0f);
        vars->spin_x = random_float_between(-DEG(0.9), DEG(0.9));
        vars->spin_y = random_float_between(-DEG(0.9), DEG(0.9));
        target.f[2] = probe_ground_height(&target, 0, 0.5f);
        if (target.f[2] < LIQUID_HEIGHT) {
            target.f[2] = LIQUID_HEIGHT;
        }
        qcopy(&vars->target, &target);
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        vars->mode = ASTEROID_FALLS;
        vars->speed = random_float_between(110.0f, 130.0f) * g_frame_time;
        vars->base_scale = moby->scale;
        vars->place.f[0] += random_float_between(-100.0f, 100.0f);
        vars->place.f[1] += random_float_between(-100.0f, 100.0f);
        FastVecSub(pos, &vars->place, gaspar_camera_pos);
        len = FastVecLength(pos);
        if (ASTEROID_DRAW_DIST < len) {
            vec_scale_to_length(pos, pos, ASTEROID_DRAW_DIST);
            FastVecAdd(pos, pos, gaspar_camera_pos);
            moby->scale = vars->base_scale * (ASTEROID_DRAW_DIST / len);
        } else {
            qcopy(pos, &vars->place);
            moby->scale = vars->base_scale;
        }
        vars->voice = -1;
        moby_build_matrix(moby);
    }
    return moby;
}

/* Moby.command: the belt itself, which the level places, or an asteroid on its path */
#define BELT_ITSELF 0
#define BELT_ASTEROID 1

/* Makes one of the small asteroids of the belt: it goes along the belt's path, up to 30 to the side of it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/entities/0021e538.c, FUN_L09_002eaa50. */
Moby *spawn_path_following_asteroid(Moby *belt) {
    Moby *m;
    BeltAsteroidVars *belt_vars;
    BeltAsteroidVars *vars;
    LevelPath *path;
    f32 to_side;
    Vec4 way;
    Vec4 side;

    m = CreateMoby(random_integer_below(4) + FIRST_ASTEROID_CLASS);
    if (m != 0) {
        belt_vars = (BeltAsteroidVars *)belt->pvars;
        vars = (BeltAsteroidVars *)m->pvars;
        qcopy(&m->pos, &belt->pos);
        belt_vars->count++;
        vars->belt = belt;
        vars->path = belt_vars->path;
        vars->is_set_up = 1;
        vars->point = 0;
        m->command = BELT_ASTEROID;
        m->visible = 1;
        m->update_dist = 255;
        m->draw_dist = 255;
        set_moby_color(m, 128, 128, 128);
        m->alpha = 0;
        m->scale *= random_float_between(0.4f, 0.85f);
        vars->spin_x = random_float_between(-DEG(0.3), DEG(0.3));
        vars->spin_y = random_float_between(-DEG(0.3), DEG(0.3));
        if (vars->path >= 0) {
            path = (LevelPath *)gaspar_paths[vars->path];
            to_side = random_float_between(-30.0f, 30.0f);
            /* Out of the plane of the first and the last piece of the path, but level */
            FastVecSub(&way, &path->points[path->count - 1], &path->points[path->count - 2]);
            FastVecSub(&side, &path->points[1], &path->points[0]);
            FastVecCross(&side, &side, &way);
            side.f[2] = 0.0f;
            vec_scale_to_length(vars->beside, &side, to_side);
            FastVecSub(&way, &path->points[path->count - 1], &path->points[0]);
            FastVecCross(&side, &side, &way);
            vec_scale_to_length(&side, &side, random_float_between(0.0f, 5.0f));
            FastVecAdd(vars->beside, vars->beside, &side);
            qcopy(&vars->place, &path->points[0]);
            qcopy(&vars->center, &belt_vars->center);
            FastVecAdd(&m->pos, &path->points[0], vars->beside);
            FastVecAdd(&m->pos, &m->pos, gaspar_camera_pos);
            FastVecSub(&m->pos, &m->pos, &vars->center);
            vars->speed = to_side / 20.0f + 10.0f;
            m->scale *= to_side / 100.0f + 1.0f;
            vars->speed *= g_frame_time;
        }
        moby_build_matrix(m);
    }
    return m;
}

/* A fragment: it slows down, falls, spins, and is gone after about a second as its alpha runs out. */
void update_fading_asteroid_debris(Moby *m) {
    AsteroidFragmentVars *vars;
    float len;
    float angle;
    if (m->alpha < 3) {
        DeleteMoby(m);
        return;
    }
    m->alpha -= 2;
    vars = (AsteroidFragmentVars *)m->pvars;
    FastVecScale(&vars->velocity, &vars->velocity, frame_scale * (0.98f - 1.0f) + 1.0f);
    vars->velocity.f[2] -= g_frame_time_sq * 20.0f;
    FastVecAdd(&vars->place, &vars->place, &vars->velocity);
    FastVecSub(&m->pos, &vars->place, gaspar_camera_pos);
    len = FastVecLength(&m->pos);
    if (len > ASTEROID_DRAW_DIST) {
        vec_scale_to_length(&m->pos, &m->pos, ASTEROID_DRAW_DIST);
        FastVecAdd(&m->pos, &m->pos, gaspar_camera_pos);
        m->scale = vars->base_scale * (ASTEROID_DRAW_DIST / len);
    } else {
        qcopy(&m->pos, &vars->place);
        m->scale = vars->base_scale;
    }
    angle = FastAddRots(m->rot.x, vars->spin_x);
    m->rot.x = angle;
    m->rot.y = FastAddRots(angle, vars->spin_y); /* BUG: adds to rot.x, not to rot.y */
}

/* The colours that the fire of an impact starts and ends with */
typedef struct ImpactColors {
    s32 color[6];
} ImpactColors;

extern ImpactColors asteroid_impact_start_colors;
extern ImpactColors asteroid_impact_end_colors;
extern CollisionHit gaspar_coll_hit;
extern float gaspar_coll_hit_point_z; /* gaspar_coll_hit.point.f[2] */

extern Moby *spawn_radially_scattered_moby(void *unused, Vec4 *origin, Vec4 *direction, float lower_radius,
                                           float upper_radius);

/* KEPT: the camera of the level, found from its position; its own name gives other code here. */
#define GASPAR_CAMERA ((CameraSystem *)((char *)gaspar_camera_pos - 0x140))

#define IMPACT_SOUND_CLASS \
    MOBY_CLASS_CHOMPER_193 /* the class whose sound 6 an impact uses, with its pitch bent by 2048 */

/* A falling asteroid. When it hits ground above the liquid, it bursts into fire and ten fragments, with a sound,
   and shakes the camera if that is within 15 and the hero does not ride. In the liquid it makes a splash and slows
   down. A few frames later it is deleted. Moby.state counts the frames since the impact. */
void update_falling_asteroid(Moby *m) {
    Vec4 velocity;
    Vec4 ahead;
    Vec4 from; /* and the way of the fire, and the place of a splash */
    Vec4 to; /* and the place of the fire */
    FallingAsteroidVars *vars = (FallingAsteroidVars *)m->pvars;
    float len;
    float angle;

    FastVecSub(&velocity, &vars->target, &vars->place);
    vec_scale_to_length(&ahead, &velocity, 25.0f);
    vec_scale_to_length(&velocity, &velocity, vars->speed);
    FastVecAdd(&vars->place, &vars->place, &velocity);
    FastVecSub(&m->pos, &vars->place, gaspar_camera_pos);
    len = FastVecLength(&m->pos);
    if (len > ASTEROID_DRAW_DIST && vars->place.f[2] > LIQUID_HEIGHT + 2.0f) {
        vec_scale_to_length(&m->pos, &m->pos, ASTEROID_DRAW_DIST);
        FastVecAdd(&m->pos, &m->pos, gaspar_camera_pos);
        m->scale = vars->base_scale * (ASTEROID_DRAW_DIST / len);
    } else {
        qcopy(&m->pos, &vars->place);
        m->scale = vars->base_scale;
    }
    angle = FastAddRots(m->rot.x, vars->spin_x);
    m->rot.x = angle;
    m->rot.y = FastAddRots(angle, vars->spin_y); /* BUG: as in update_fading_asteroid_debris */
    if (m->state == 0) {
        /* Over the level: does a line near it meet something in the next 25 units? */
        if (vars->place.f[2] < 100.0f && vars->place.f[0] < 500.0f && vars->place.f[1] < 500.0f) {
            from.f[0] = random_float_between(-5.0f, 5.0f);
            from.f[1] = random_float_between(-5.0f, 5.0f);
            from.f[2] = random_float_between(-5.0f, 5.0f);
            FastVecAdd(&from, &from, &vars->place);
            FastVecAdd(&to, &from, &ahead);
            if (coll_line(&from, &to, COLL_MOVES, (int)m, 0) != 0 && gaspar_coll_hit_point_z > LIQUID_HEIGHT + 1.5f) {
                Vec4 way;
                ImpactColors start_colors;
                ImpactColors end_colors;
                float too_near; /* the fire is smaller when it is close to the camera */
                int i;
                int voice;
                too_near = 0.0f;
                if (len < 7.0f) {
                    too_near = 7.0f - len;
                }
                FastVecScale(&way, &velocity, 0.1f);
                for (i = 7; i >= 0; i--) {
                    float size;
                    float size_per_frame;
                    int *start_color;
                    int *end_color;
                    int start_time;
                    int end_time;
                    size = random_float_between(8.0f, 10.0f);
                    start_colors = asteroid_impact_start_colors;
                    end_colors = asteroid_impact_end_colors;
                    size_per_frame = size * g_frame_time - too_near * g_frame_time;
                    start_color = &start_colors.color[random_integer_below(6)];
                    end_color = &end_colors.color[random_integer_below(6)];
                    start_time = random_int_between(scale_ticks(15), scale_ticks(20));
                    end_time = random_int_between(scale_ticks(25), scale_ticks(30));
                    spawn_fire_particle_v(&vars->place, &way, *start_color, *end_color, start_time, end_time, 0, 0,
                                          400000.0f, size_per_frame);
                }
                for (i = 9; i >= 0; i--) {
                    spawn_fading_asteroid_debris(m, velocity.f);
                }
                vars->voice = voice = Sound_PlayClassSound(6, 0, (int)m, IMPACT_SOUND_CLASS);
                if (voice != 0) {
                    Sound_SetVolume(voice, 2 * VOICE_MAX_VOLUME);
                }
                if (g_hero.state.current != HERO_STATE_RIDE) {
                    float dist = fast_vec_dist(&vars->place, gaspar_camera_pos);
                    if (dist < 15.0f) {
                        CameraSystem *camera = GASPAR_CAMERA;
                        camera->shake[0].amplitude = (64.0f - dist) * 0.01f;
                        camera->shake[0].frames = scale_ticks(10);
                    }
                }
                m->state++;
                return;
            }
        }
        if (vars->target.f[2] == LIQUID_HEIGHT) {
            if (vars->place.f[2] < LIQUID_HEIGHT + 2.0f) {
                int j;
                qcopy(&from, &vars->place);
                from.f[2] = LIQUID_HEIGHT;
                for (j = 4; j >= 0; j--) {
                    spawn_radially_scattered_moby(m, &from, &velocity, vars->base_scale * 4.0f,
                                                  vars->base_scale * 12.0f);
                }
                vars->speed = vars->speed * (frame_scale * (0.9f - 1.0f) + 1.0f);
                if (vars->voice <= 0) {
                    vars->voice = Sound_PlayClassSound(0, 0, (int)m, FIRST_ASTEROID_CLASS);
                }
            }
        }
        if (vars->place.f[2] < vars->target.f[2]) {
            if (vars->target.f[2] > LIQUID_HEIGHT + 1.5f) {
                /* The same impact, for ground that the line did not find: larger fire about the place. */
                ImpactColors start_colors;
                ImpactColors end_colors;
                float too_near;
                int i;
                int voice;
                too_near = 0.0f;
                if (len < 7.0f) {
                    too_near = 7.0f - len;
                }
                FastVecScale(&from, &velocity, 0.5f);
                for (i = 0; i < 8; i++) {
                    float size;
                    float size_per_frame;
                    int *start_color;
                    int *end_color;
                    int start_time;
                    int end_time;
                    size = random_float_between(8.0f, 10.0f);
                    start_colors = asteroid_impact_start_colors;
                    end_colors = asteroid_impact_end_colors;
                    size_per_frame = size * g_frame_time - too_near * g_frame_time;
                    to.f[0] = random_float_between(-3.0f, 3.0f);
                    to.f[1] = random_float_between(-3.0f, 3.0f);
                    to.f[2] = random_float_between(-3.0f, 3.0f);
                    FastVecAdd(&to, &to, &vars->place);
                    start_color = &start_colors.color[random_integer_below(6)];
                    end_color = &end_colors.color[random_integer_below(6)];
                    start_time = random_int_between(scale_ticks(15), scale_ticks(20));
                    end_time = random_int_between(scale_ticks(25), scale_ticks(30));
                    spawn_fire_particle_v(&to, &from, *start_color, *end_color, start_time, end_time, 0, 0, 1200000.0f,
                                          size_per_frame);
                }
                for (i = 9; i >= 0; i--) {
                    spawn_fading_asteroid_debris(m, velocity.f);
                }
                vars->voice = voice = Sound_PlayClassSound(6, 0, (int)m, IMPACT_SOUND_CLASS);
                if (voice != 0) {
                    Sound_SetVolume(voice, 2 * VOICE_MAX_VOLUME);
                }
                if (g_hero.state.current != HERO_STATE_RIDE) {
                    float dist = fast_vec_dist(&vars->place, gaspar_camera_pos);
                    if (dist < 15.0f) {
                        CameraSystem *camera = GASPAR_CAMERA;
                        camera->shake[0].amplitude = (64.0f - dist) * 0.01f;
                        camera->shake[0].frames = scale_ticks(10);
                    }
                }
            }
            m->state++;
        }
    } else {
        m->state++;
        if (vars->target.f[2] == LIQUID_HEIGHT) {
            /* Below the surface: only the splash goes on. */
            int j;
            m->draw_dist = 0;
            m->visible = 0;
            qcopy(&from, &vars->place);
            from.f[2] = LIQUID_HEIGHT;
            for (j = 1; j >= 0; j--) {
                spawn_radially_scattered_moby(m, &from, &velocity, vars->base_scale * 4.0f, vars->base_scale * 12.0f);
            }
            if (m->state > scale_ticks(10)) {
                DeleteMoby(m);
            }
        } else {
            /* On ground: more fire for two frames. */
            ImpactColors start_colors;
            ImpactColors end_colors;
            float too_near;
            int i;
            too_near = 0.0f;
            if (len < 7.0f) {
                too_near = 7.0f - len;
            }
            FastVecScale(&from, &velocity, 0.25f);
            for (i = 0; i < 3; i++) {
                float size;
                float size_per_frame;
                int *start_color;
                int *end_color;
                int start_time;
                int end_time;
                size = random_float_between(8.0f, 10.0f);
                start_colors = asteroid_impact_start_colors;
                end_colors = asteroid_impact_end_colors;
                size_per_frame = size * g_frame_time - too_near * g_frame_time;
                to.f[0] = random_float_between(-1.0f, 1.0f);
                to.f[1] = random_float_between(-1.0f, 1.0f);
                to.f[2] = random_float_between(-1.0f, 1.0f);
                FastVecAdd(&to, &to, &vars->place);
                start_color = &start_colors.color[random_integer_below(6)];
                end_color = &end_colors.color[random_integer_below(6)];
                start_time = random_int_between(scale_ticks(15), scale_ticks(20));
                end_time = random_int_between(scale_ticks(25), scale_ticks(30));
                spawn_fire_particle_v(&to, &from, *start_color, *end_color, start_time, end_time, 0, 0, 1200000.0f,
                                      size_per_frame);
            }
            if (m->state >= 3) {
                DeleteMoby(m);
            }
        }
    }
}

/* The asteroids. Falling ones and fragments go to their own functions. The one that the level places is the belt: at
   first it makes 23 falling asteroids, already on their way, and 50 on its path; then it keeps the path at 50 and
   drops one more every 40 frames on average. Those on the path follow the camera, so nobody can reach them, and fade in
   and out at its ends. */
void AsteroidBeltUpdate(Moby *m) {
    BeltAsteroidVars *vars = (BeltAsteroidVars *)m->pvars;
    LevelPath *path;
    Vec4 way;
    Vec4 from_end;
    float len;
    float along;
    int i;

    if (vars->mode == ASTEROID_IS_FRAGMENT) {
        update_fading_asteroid_debris(m);
        return;
    }
    if (vars->mode == ASTEROID_FALLS) {
        update_falling_asteroid(m);
        return;
    }
    if (m->command == BELT_ITSELF && vars->is_set_up == 0) {
        vars->speed = g_frame_time * 10.0f;
        vars->center.f[0] = vars->center.f[1] = vars->center.f[2] = 0.0f;
        if (vars->path >= 0) {
            LevelPath *ring = (LevelPath *)gaspar_paths[vars->path];
            for (i = 0; i < ring->count; i++) {
                FastVecAdd(&vars->center, &vars->center, &ring->points[i]);
            }
            FastVecScale(&vars->center, &vars->center, 1.0f / (float)ring->count);
            vars->center.f[2] = ((Vec4 *)ring->points)[0].f[2] - 10.0f;
            for (i = 0; i < 23; i++) {
                Moby *asteroid = spawn_falling_asteroid();
                if (asteroid != 0) {
                    FallingAsteroidVars *new_vars = (FallingAsteroidVars *)asteroid->pvars;
                    FastVecSub(&way, &new_vars->target, &new_vars->place);
                    vec_scale_to_length(&way, &way, random_float_between(0.0f, FastVecLength(&way) - 32.0f));
                    FastVecAdd(&new_vars->place, &new_vars->place, &way);
                }
            }
            for (i = 0; i < BELT_SIZE; i++) {
                Moby *asteroid = spawn_path_following_asteroid(m);
                if (asteroid != 0) {
                    BeltAsteroidVars *new_vars = (BeltAsteroidVars *)asteroid->pvars;
                    int point = random_integer_below(ring->count - 2);
                    float part = random_float_between(0.0f, 1.0f);
                    new_vars->point = point;
                    FastVecSub(&way, &ring->points[point + 1], &ring->points[point]);
                    FastVecScale(&way, &way, part);
                    FastVecAdd(&new_vars->place, &way, &ring->points[point]);
                    /* Its own update puts it in the right place later in this frame or in the next. */
                    qcopy(&asteroid->pos, &new_vars->place);
                    FastVecAdd(&asteroid->pos, &ring->points[0], new_vars->beside);
                    FastVecAdd(&asteroid->pos, &asteroid->pos, gaspar_camera_pos);
                    FastVecSub(&asteroid->pos, &asteroid->pos, &new_vars->center);
                }
            }
        }
        vars->is_set_up = 1;
    }
    if (m->command == BELT_ITSELF) {
        if (random_integer_below(scale_ticks(40)) == 0) {
            spawn_falling_asteroid();
        }
    }
    m->update_dist = 255;
    m->draw_dist = 255;
    if (vars->path < 0) {
        return;
    }
    qcopy_nc(&m->pos, &vars->place);
    path = (LevelPath *)gaspar_paths[vars->path];
    if (m->command == BELT_ITSELF && vars->count < BELT_SIZE && fast_dec_timer(&vars->timer)) {
        vars->timer = scale_ticks(15) + random_integer_below(scale_ticks(30));
        spawn_path_following_asteroid(m);
    }
    m->rot.x = FastAddRots(m->rot.x, vars->spin_x);
    m->rot.y = FastAddRots(m->rot.y, vars->spin_y);
    vars->point = compute_advanced_moby_path_position(m, path, &m->pos, vars->point, 1, vars->speed);
    if (vars->point == path->count - 1) {
        /* At the end: gone, but the belt goes round. */
        if (m->command != BELT_ITSELF) {
            ((BeltAsteroidVars *)((BeltAsteroidVars *)m->pvars)->belt->pvars)->count--;
            DeleteMoby(m);
        } else {
            vars->point = 0;
            qcopy(&m->pos, &path->points[0]);
        }
    }
    if (vars->point == 0) {
        FastVecSub(&way, &path->points[1], &path->points[0]);
        len = FastVecLength(&way);
        vec_scale_to_length(&way, &way, 1.0f);
        FastVecSub(&from_end, &m->pos, &path->points[0]);
        along = FastVecDot(&from_end, &way);
        if (along < 0.0f) {
            along = 0.0f;
        }
        m->alpha = (int)(along * 128.0f / len);
        if (m->alpha > 128) {
            m->alpha = 128;
        }
    } else if (vars->point == path->count - 2) {
        FastVecSub(&way, &path->points[path->count - 2], &path->points[path->count - 1]);
        len = FastVecLength(&way);
        vec_scale_to_length(&way, &way, 1.0f);
        FastVecSub(&from_end, &m->pos, &path->points[path->count - 1]);
        along = FastVecDot(&from_end, &way);
        if (along < 0.0f) {
            along = 0.0f;
        }
        m->alpha = (int)(along * 128.0f / len);
        if (m->alpha > 128) {
            m->alpha = 128;
        }
    } else {
        m->alpha = 128;
    }
    qcopy(&vars->place, &m->pos);
    FastVecAdd(&m->pos, &m->pos, vars->beside);
    FastVecAdd(&m->pos, &m->pos, gaspar_camera_pos);
    FastVecSub(&m->pos, &m->pos, &vars->center);
}
extern Moby *spawn_tumbling_debris(Moby *owner, Vec4 *pos, Vec4 *velocity, int model, float size);

/* ---- The displays, the prop and debris */

/* Classes with no name in enums/moby_class.h: the level places none of them. */
enum GasparClass {
    CLASS_PROP_WRECK = 284,
    CLASS_DEBRIS_320 = 320, /* and 321 */
    CLASS_TURRET_BASE = 324,
    CLASS_SPLASH_PIECE = 417
};

/* Puts the next, more damaged class in the place of a display. It cannot be hit for 10 frames. */
Moby *spawn_damaged_display(Moby *owner, int cls) {
    Moby *moby = CreateMoby(cls);
    if (moby != 0) {
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = MOBY_STARTS;
        qcopy(&moby->pos, &owner->pos);
        qcopy(&moby->rot, &owner->rot);
        moby->command = scale_ticks(10);
        moby_build_matrix(moby);
        copy_hero_light(moby);
        moby->flags = owner->flags;
        if (cls == MOBY_CLASS_DISPLAY_DAMAGED_1300) {
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
        }
    }
    return moby;
}

extern int g_current_level_index MACRO_ADDR;

/* A display that breaks in three steps, one for each hit: MOBY_CLASS_DISPLAY, 1298, 1299, and at last 1300, the
   remains, which have no update. Each hit throws out sparks and small explosions. BUG: SetDeathBits gets the third
   moby, which was made here and has save_id 0, and not the display that the level placed. So that one is whole again
   on a later visit (assumed). Moby.command counts down the time in which it cannot be hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/entities/0021e538.c, FUN_L09_002edc30. */
void display_update(Moby *moby) {
    Vec4 center;
    Vec4 middle;
    Vec4 to_camera;
    Vec4 place;
    Vec4 velocity;
    Vec4 push;
    HitMessage *hit;
    int is_replaced;
    int next;
    int i;
    float height;
    float nearness;
    if (moby->mission != MISSION_NONE &&
        saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE) {
        DeleteMoby(moby);
        return;
    }
    is_replaced = 0;
    hit = MobyGetHitMessage(moby, HIT_FROM_GUN, 0);
    if (moby->state == MOBY_STARTS) {
        moby->state = MOBY_RUNS;
    }
    if (fast_dec_byte_timer(&moby->command) == 0 || hit == 0) {
        return;
    }
    if (moby->oclass < MOBY_CLASS_DISPLAY_DAMAGED_1300) {
        next = MOBY_CLASS_DISPLAY_DAMAGED_1298;
        switch (moby->oclass) {
            case MOBY_CLASS_DISPLAY_DAMAGED_1298:
                next = MOBY_CLASS_DISPLAY_DAMAGED_1299;
                break;
            case MOBY_CLASS_DISPLAY_DAMAGED_1299:
                /* What it leaves for the hero comes from 4 above it. */
                qcopy(&center, &moby->pos);
                moby->pos.z += 4.0f;
                SetDeathBits(moby, 0, -1);
                qcopy(&moby->pos, &center);
                next = MOBY_CLASS_DISPLAY_DAMAGED_1300;
                break;
        }
        is_replaced = spawn_damaged_display(moby, next) != 0;
    }
    moby->command = scale_ticks(10);
    qcopy(&middle, &moby->pos);
    middle.f[2] += 1.25f;
    qcopy(&center, &middle);
    add_random_offset_to_vector_xyz(&center, 0.4f);
    /* KEPT: both sounds are the same in the game too. */
    if (moby->oclass < MOBY_CLASS_DISPLAY_DAMAGED_1299) {
        Moby_PlaySound(0, 0, (int)moby);
    } else {
        Moby_PlaySound(0, 0, (int)moby);
    }
    moby->hit_slot = MOBY_NO_HIT;
    FastVecSub(&to_camera, gaspar_camera_pos, &center);
    vec_scale_to_length(&to_camera, &to_camera, 2.0f);
    height = 4.0f;
    if (moby->oclass != MOBY_CLASS_DISPLAY) {
        height = 2.0f;
    }
    for (i = 0; i < 20; i++) {
        velocity.q = 0;
        velocity.f[0] = random_float_between(-0.5f, 0.5f);
        velocity.f[1] = random_float_between(-2.0f, 2.0f);
        velocity.f[2] = random_float_between(-height, height);
        place.q = velocity.q;
        transform_vector_by_basis(&place, &place, &moby->rot_row0);
        FastVecAdd(&place, &place, &middle);
        /* Away from the middle and the way of the hit, faster the nearer it is to the middle. */
        FastVecSub(&velocity, &place, &center);
        nearness = absolute_float(3.0f - FastVecLength(&velocity)) / 3.0f;
        vec_scale_to_length(&push, &hit->push, nearness * nearness * 8.0f);
        FastVecAdd(&velocity, &velocity, &push);
        vec_scale_to_length(&velocity, &velocity, nearness * (random_float_between(6.0f, 10.0f) * g_frame_time));
        FastVecAdd(&place, &place, &to_camera);
        if (moby->oclass == MOBY_CLASS_DISPLAY_DAMAGED_1300 || random_integer_below(4) == 0) {
            spawn_tumbling_debris(moby, &place, &velocity, i & 1, random_float_between(1.0f, 2.0f));
        }
        if (i % 3 == 0) {
            spawn_small_explosion(moby, &place, -1, random_float_between(1.0f, 1.6f), 0.0f);
        }
    }
    FastVecScale(&place, &hit->push, 0.5f);
    FastVecAdd(&center, &center, &to_camera);
    spawn_explosion(moby, &hit->push, &center, 0.0f, 0.0f, 10, 3, 16, 3.0f, 2.0f, 1.0f, 1.0f, -1, 15.0f, 1, 1, -1, 0);
    if (moby->oclass == MOBY_CLASS_DISPLAY_DAMAGED_1300 || is_replaced) {
        DeleteMoby(moby);
    }
}

/* Vars of the prop */
typedef struct PropVars {
    f32 health; /* 0x00 */
    u8 pad_04[60];
    ColorFade fade; /* 0x40 */
} PropVars;

extern Moby *spawn_destructible_prop_wreck(Moby *owner, void *position, float angle);

/* Something with health that leaves a wreck (class 279; the level places none). A hit takes its damage off; at 0 it
   bursts into 25 sparks and spawns the wreck. */
void destructible_prop_update(Moby *m) {
    Moby *moby = m;
    PropVars *vars = (PropVars *)moby->pvars;
    HitMessage *hit = MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
    Vec4 way;
    Vec4 velocity; /* and the place of the wreck */
    int i;
    if (hit != 0) {
        vars->health = vars->health - hit->damage;
        if (0.0f < vars->health) {
            vars->fade.color[0] = 70;
            StartColorFade(m, &vars->fade);
        } else {
            Vec4f *pos = &moby->pos;
            way.f[0] = FastCos(moby->rot.z) * (g_frame_time * 20.0f);
            way.f[1] = FastSin(moby->rot.z) * (g_frame_time * 20.0f);
            way.f[2] = 0.0f;
            for (i = 24; i >= 0; i--) {
                int life;
                Vec4 random = {0};
                random.f[0] = random_float_between(-1.0f, 1.0f);
                random.f[1] = random_float_between(-1.0f, 1.0f);
                random.f[2] = random_float_between(-1.0f, 1.0f);
                velocity = random;
                vec_scale_to_length(&velocity, &velocity, FastVecLength(&way) * (frame_scale * (0.65f - 1.0f) + 1.0f));
                FastVecAdd(&velocity, &way, &velocity);
                vec_scale_to_length(&velocity, &velocity,
                                    random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                life = random_int_between(scale_ticks(5), scale_ticks(10));
                spawn_fading_particle(pos, &velocity, 0x5F7F4F2F, life, random_float_between(20000.0f, 50000.0f));
            }
            velocity.q = *(VecQuad *)&moby->pos;
            spawn_destructible_prop_wreck(m, &velocity, moby->rot.z);
            DeleteMoby(m);
            return;
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
}

/* Puts the wreck in its place, turned by `angle`. */
Moby *spawn_destructible_prop_wreck(Moby *owner, void *position, float angle) {
    VecQuad pos;
    void *copy = &pos;
    Moby *moby;
    pos = *(VecQuad *)position;
    moby = CreateMoby(CLASS_PROP_WRECK);
    if (moby != 0) {
        u8 dist;
        moby->update_dist = owner->update_dist;
        dist = owner->update_dist;
        moby->visible = 1;
        moby->draw_dist = dist;
        qcopy(&moby->pos, copy);
        qcopy(&moby->rot, &owner->rot);
        moby->rot.z = angle;
        moby->light = owner->light;
        moby_build_matrix(moby);
    }
    return moby;
}

/* Vars of the debris */
typedef struct DebrisVars {
    Vec4 velocity; /* 0x00 */
    f32 spin; /* 0x10 about z, per frame */
    f32 roll; /* 0x14 about y */
    Moby *owner; /* 0x18 */
    s32 timer; /* 0x1C frames until it is gone */
} DebrisVars;

/* A small piece of debris: it falls, spins and bounces. When its time is over it ends in two sparks; more than 64
   from the camera it is deleted at once.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/entities/0021e538.c, FUN_L09_002ef430. */
void tumbling_debris_update(Moby *moby) {
    Vec4 old;
    Vec4 velocity;
    Vec4 random;
    DebrisVars *vars = (DebrisVars *)moby->pvars;
    Vec4f *pos = &moby->pos;
    int i;

    qcopy(&old, pos);
    FastVecAdd(pos, pos, &vars->velocity);
    if (moby->pos.x < 0.0f || moby->pos.y < 0.0f || moby->pos.z < 0.0f ||
        vec_distance_xy(pos, gaspar_camera_pos) > 64.0f) {
        DeleteMoby(moby);
        return;
    }
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin);
    moby->rot.y = FastAddRots(moby->rot.y, vars->roll);
    vars->velocity.f[2] -= g_frame_time_sq * 9.8f;
    if (fast_dec_timer(&vars->timer)) {
        for (i = 0; i < 2; i++) {
            random.q = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            velocity.q = random.q;
            vec_scale_to_length(&velocity, &velocity, FastVecLength(&random) * 0.5f);
            FastVecAdd(&velocity, &random, &velocity);
            vec_scale_to_length(&velocity, &velocity, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
            spawn_fading_particle(&moby->pos, &velocity, 0x7F2F4F6F,
                                  random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
        }
        DeleteMoby(moby);
        return;
    }
    if (coll_line(&old, pos, COLL_NO_SHAPES, (int)moby, 0)) {
        reflect_vector(&vars->velocity, &vars->velocity, &gaspar_coll_hit.normal);
        FastVecScale(&vars->velocity, &vars->velocity, random_float_between(0.45f, 0.75f));
        if (FastVecLength(&vars->velocity) < g_frame_time_sq * 10.0f) {
            clear_vector(&vars->velocity);
        }
        vec_scale_to_length(&gaspar_coll_hit.normal, &gaspar_coll_hit.normal, 0.05f);
        FastVecAdd(pos, &gaspar_coll_hit.point, &gaspar_coll_hit.normal);
    }
}

extern void build_packet_and_draw_scaled_entries(void *, void *, int);
extern int gaspar_frame_count MACRO_ADDR;
extern char level09_scrolling_strip_entries[];
extern char level09_textured_surface_draw_settings[]; /* TexturedGrid */
extern char level09_scaled_surface_entries[]; /* OverlaySurface */

#define LIQUID_FRAME_TIME 20 /* game frames for each of the 16 pictures */
#define LIQUID_FIRST_TEXTURE 44

/* Draws the liquid of the level: its surface, whose texture has 16 frames of 20 game frames each and is mixed between
   them, and the two layers over it. */
void draw_level09_textured_surfaces(void) {
    int time = gaspar_frame_count;
    int picture = time / LIQUID_FRAME_TIME;
    float exact = (float)time / 20.0f;
    float whole = (float)picture;
    draw_level09_scrolling_textured_strips(level09_scrolling_strip_entries, exact - whole, 108,
                                           (picture & 15) + LIQUID_FIRST_TEXTURE,
                                           ((picture + 1) & 15) + LIQUID_FIRST_TEXTURE);
    draw_textured_grid(level09_textured_surface_draw_settings);
    build_packet_and_draw_scaled_entries(level09_textured_surface_draw_settings, level09_scaled_surface_entries, 10);
}

/* Makes a larger piece of debris, one of two models, with a random turn and spin, for 90 to 110 frames. */
Moby *spawn_tumbling_debris(Moby *owner, Vec4 *pos, Vec4 *velocity, int model, float size) {
    VecQuad pos_copy = pos->q;
    VecQuad velocity_copy = velocity->q;
    void *pos_ptr = &pos_copy;
    void *velocity_ptr = &velocity_copy;
    Moby *m = CreateMoby(model + CLASS_DEBRIS_320);
    if (m != 0) {
        DebrisVars *vars = (DebrisVars *)m->pvars;
        float max_spin;
        float max_roll;
        vars->owner = owner;
        m->update_dist = 127;
        m->draw_dist = 127;
        m->visible = 1;
        m->light = owner->light;
        m->rot.x = random_angle_radians();
        m->rot.y = random_angle_radians();
        m->rot.z = random_angle_radians();
        qcopy(&m->pos, pos_ptr);
        qcopy(&vars->velocity, velocity_ptr);
        m->scale = m->pclass->scale * size;
        max_spin = g_frame_time * DEG(520);
        vars->spin = random_float_between(-max_spin, max_spin);
        max_roll = g_frame_time * DEG(360);
        vars->roll = random_float_between(-max_roll, max_roll);
        vars->timer = scale_ticks(random_int_between(90, 110));
        moby_build_matrix(m);
    }
    return m;
}

/* A larger piece of debris (320 and 321): as tumbling_debris_update, but it falls faster and ends in eight
   sparks. Each bounce makes it smaller; on burning ground it sticks and slows down.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/entities/0021e538.c, FUN_L09_002ef9b0. */
void shrinking_tumbling_debris_update(Moby *moby) {
    Vec4 old;
    Vec4 velocity;
    Vec4 random;
    DebrisVars *vars = (DebrisVars *)moby->pvars;
    Vec4f *pos = &moby->pos;
    int i;

    qcopy(&old, pos);
    FastVecAdd(pos, pos, &vars->velocity);
    if (moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f ||
        moby->pos.z < 2.0f || moby->pos.z > 1021.0f || vec_distance_xy(pos, gaspar_camera_pos) > 64.0f) {
        DeleteMoby(moby);
        return;
    }
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin);
    moby->rot.y = FastAddRots(moby->rot.y, vars->roll);
    vars->velocity.f[2] -= g_frame_time_sq * 12.74f;
    if (fast_dec_timer(&vars->timer)) {
        for (i = 0; i < 8; i++) {
            random.q = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            velocity.q = random.q;
            vec_scale_to_length(&velocity, &velocity, FastVecLength(&random) * 0.5f);
            FastVecAdd(&velocity, &random, &velocity);
            vec_scale_to_length(&velocity, &velocity, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
            spawn_fading_particle(&moby->pos, &velocity, 0x7F2F4F6F,
                                  random_int_between(scale_ticks(10), scale_ticks(15)), 100000.0f);
        }
        DeleteMoby(moby);
        return;
    }
    if (coll_line(&old, pos, COLL_NO_SHAPES, (int)moby, 0)) {
        if (CollType() == GROUND_BURNING) {
            FastVecScale(&vars->velocity, &vars->velocity, 0.4f);
            vars->spin *= 0.25f;
            vars->roll *= 0.25f;
        } else {
            moby->scale *= 0.8f;
            reflect_vector(&vars->velocity, &vars->velocity, &gaspar_coll_hit.normal);
            FastVecScale(&vars->velocity, &vars->velocity, random_float_between(0.3f, 0.1f));
            if (FastVecLength(&vars->velocity) < g_frame_time * 5.0f) {
                vars->timer = 0;
            }
            vars->spin = random_float_between(0.0f, -vars->spin);
            vars->roll = random_float_between(0.0f, -vars->roll);
            vec_scale_to_length(&gaspar_coll_hit.normal, &gaspar_coll_hit.normal, 0.05f);
            FastVecAdd(pos, &gaspar_coll_hit.point, &gaspar_coll_hit.normal);
        }
    }
}

/* Puts the foot of a turret where the turret stands. `angle` is not used.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l09/unclassified_0021e538.c, FUN_L09_002efda8. */
Moby *spawn_turret_base(Moby *turret, Vec4 *position, float angle) {
    VecQuad position_copy;
    void *copy = &position_copy;
    Moby *moby;

    position_copy = position->q;
    moby = CreateMoby(CLASS_TURRET_BASE);
    if (moby != 0) {
        u8 dist;
        Moby *spawned; /* KEPT: two more names for the two mobys, for the registers */
        Moby *owner;

        spawned = moby;
        owner = turret;
        spawned->update_dist = owner->update_dist;
        dist = owner->update_dist;
        spawned->visible = 1;
        spawned->draw_dist = dist;
        qcopy(&spawned->pos, copy);
        qcopy(&spawned->rot, &owner->rot);
        spawned->light = owner->light;
        moby_build_matrix(moby);
    }
    return moby;
}

/* Vars of a piece of a splash */
typedef struct SplashPieceVars {
    Vec4 velocity; /* 0x00 */
} SplashPieceVars;

/* Makes one piece of the splash of an asteroid: on a ring around `origin`, moving outward, larger and further on the
   side the asteroid flies to.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l09/gameplay/entities/0021e538.c, FUN_L09_002efe48. */
Moby *spawn_radially_scattered_moby(void *unused, Vec4 *origin, Vec4 *direction, float lower_radius,
                                    float upper_radius) {
    Vec4 extra;
    Moby *moby = CreateMoby(CLASS_SPLASH_PIECE);
    if (moby != 0) {
        float forward = DEG(180); /* 180 degrees on the side it flies to, 0 on the other one */
        SplashPieceVars *vars = (SplashPieceVars *)moby->pvars;
        float angle = random_float_between(-DEG(180), DEG(180));
        float radius = random_float_between(lower_radius, upper_radius);
        float heading = fast_atan2(direction->f[0], direction->f[1]);
        float off_way = FastDiffRots(heading, angle);
        float gap;
        float sine;
        float speed;

        moby->pos.x = FastCos(angle) * radius;
        sine = FastSin(angle);
        speed = g_frame_time;
        moby->pos.y = sine * radius;
        moby->pos.z = 0.0f;
        vec_scale_to_length(&vars->velocity, &moby->pos, off_way * speed);
        gap = forward - off_way;
        vec_scale_to_length(&extra, direction, gap * gap * 0.25f * g_frame_time);
        FastVecAdd(&vars->velocity, &vars->velocity, &extra);
        *(int *)&vars->velocity.f[2] = 0;
        FastVecAdd(&moby->pos, &moby->pos, origin);
        FastVecAdd(&moby->pos, &moby->pos, direction);
        FastVecScale(&vars->velocity, &vars->velocity, 0.35f);
        moby->anim_speed *= 0.5f;
        moby->rot.z = fast_atan2(vars->velocity.f[0], vars->velocity.f[1]);
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        forward -= off_way;
        moby->scale *= (DEG(180) - off_way) + (DEG(180) - off_way) + 1.0f;
        moby_build_matrix(moby);
    }
    return moby;
}

/* A piece of a splash: it drifts, slows down, and is gone at the end of its animation. */
void drifting_moby_update(Moby *moby) {
    SplashPieceVars *vars = (SplashPieceVars *)moby->pvars;
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    FastVecScale(&vars->velocity, &vars->velocity, 1.0f + frame_scale * (0.98f - 1.0f));
    if (moby->anim_flags & MOBY_ANIM_LOOPED) {
        DeleteMoby(moby);
    }
}
extern float g_frame_scale_sq MACRO_ADDR;
extern unsigned char hero_globals_base[];
/* How the platform moves. Angles are in degrees, times in seconds. */
extern float platform_tilt_per_unit
    SDATA(platform_hero_offset_tilt_gain_gp); /* the tilt for a hero one unit from the middle */
extern float platform_sink_speed SDATA(platform_sink_speed_gp);
extern float platform_rise_rate SDATA(platform_height_return_gain_gp); /* the part of the way back in a second */
extern float platform_loaded_tilt_accel SDATA(platform_active_tilt_error_gain_gp);
extern float platform_loaded_tilt_damping SDATA(platform_active_tilt_velocity_damping_gp);
extern float platform_loaded_tilt_speed SDATA(platform_active_tilt_velocity_limit_gp);
extern float platform_free_tilt_accel SDATA(platform_return_tilt_error_gain_gp);
extern float platform_free_tilt_damping SDATA(platform_return_tilt_velocity_damping_gp);
extern float platform_free_tilt_speed SDATA(platform_return_tilt_velocity_limit_gp);

/* A floating platform (MOBY_CLASS_PLATFORM_664). It bobs, sinks while the hero stands on it, and tilts to the side
   they stand on. It carries the hero along. Half a second after they left it rises again. */
void platform_664_update(Moby *moby) {
    struct FloatingPlatformVars *vars = (struct FloatingPlatformVars *)moby->pvars;
    Vec4 step;
    Vec4 old_rot;
    Vec4 to_hero;
    Vec4 old_tilt;
    Vec4 old_pos;
    Vec4 carried;
    float low_z;
    float old_z;

    /* The way it goes in this frame: minus the old place, and at the end plus the new one. */
    FastVecScale(&step, &moby->pos, -1.0f);
    qcopy(&old_rot, &moby->rot);
    low_z = vars->rest_z - 0.25f;
    old_z = moby->pos.z;
    if (vars->is_set_up == 0) {
        qcopy(&vars->tilt, &moby->rot);
        qzero(&vars->tilt_velocity);
        moby->pos.z = moby->pos.z - 0.3f;
        vars->is_set_up = 1;
        vars->rest_z = moby->pos.z;
    }
    if (((Hero *)VIA_BASE(g_hero))->air_frames.s == 0 && ((Hero *)VIA_BASE(g_hero))->ground_moby == moby) {
        if (vars->timer == 0) {
            Moby_PlaySound(0, 0, moby);
        }
        if (vars->timer < scale_ticks(30)) {
            vars->timer = scale_ticks(30);
        }
    }
    if (vars->timer != 0) {
        float to_x, to_y;
        float per_unit;
        float goal_y;
        fast_dec_timer(&vars->timer);
        FastVecSub(&to_hero, VIA_BASE(hero_pos), &moby->pos);
        to_x = FastVecDot(&to_hero, &moby->rot_row0);
        to_y = FastVecDot(&to_hero, &moby->rot_row1);
        per_unit = platform_tilt_per_unit;
        goal_y = per_unit * to_x;
        old_tilt.q = vars->tilt.q;
        old_pos.q = *(VecQuad *)&moby->pos;
        spring_angle(&vars->tilt.f[0], -per_unit * to_y, &vars->tilt_velocity.f[0], 0,
                     platform_loaded_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                     platform_loaded_tilt_damping * g_frame_scale_sq,
                     platform_loaded_tilt_speed * DEG_TO_RAD * g_frame_time);
        spring_angle(&vars->tilt.f[1], goal_y, &vars->tilt_velocity.f[1], 0,
                     platform_loaded_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                     platform_loaded_tilt_damping * g_frame_scale_sq,
                     platform_loaded_tilt_speed * DEG_TO_RAD * g_frame_time);
        moby->pos.z = moby->pos.z - platform_sink_speed * g_frame_time;
        if (low_z < old_z && moby->pos.z <= low_z) {
            Moby_PlaySound(1, 0, moby);
        }
        /* It takes the hero along, round its middle and down. */
        reorient_position_about_pivot(VIA_BASE(hero_pos), &carried, &moby->pos, &old_tilt, &vars->tilt);
        FastVecSub(VIA_BASE(hero_pos) + 112, &carried, VIA_BASE(hero_pos));
        ((Hero *)VIA_BASE(g_hero))->motion.platform_delta.f[2] =
            ((Hero *)VIA_BASE(g_hero))->motion.platform_delta.f[2] + (moby->pos.z - old_pos.f[2]);
    } else {
        spring_angle(&vars->tilt.f[0], 0.0f, &vars->tilt_velocity.f[0], 0,
                     platform_free_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                     platform_free_tilt_damping * g_frame_scale_sq,
                     platform_free_tilt_speed * DEG_TO_RAD * g_frame_time);
        spring_angle(&vars->tilt.f[1], 0.0f, &vars->tilt_velocity.f[1], 0,
                     platform_free_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                     platform_free_tilt_damping * g_frame_scale_sq,
                     platform_free_tilt_speed * DEG_TO_RAD * g_frame_time);
        moby->pos.z = moby->pos.z + platform_rise_rate * g_frame_time * (vars->rest_z - moby->pos.z);
        if (vars->rest_z < moby->pos.z) {
            moby->pos.z = vars->rest_z;
        }
        if (old_z < low_z && low_z <= moby->pos.z) {
            Moby_PlaySound(2, 0, moby);
        }
    }
    bob_moby(0.14f, g_frame_time * DEG(30), moby, &vars->bob_phase, &vars->bob_height);
    wobble_moby(moby, &vars->wobble_phase, &vars->wobble_direction, DEG(5), g_frame_time * DEG(18),
                g_frame_time * DEG(28));
    moby->rot.x = FastAddRots(vars->tilt.f[0], moby->rot.x);
    moby->rot.y = FastAddRots(vars->tilt.f[1], moby->rot.y);
    FastVecAdd(&step, &step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
}
extern unsigned char gHaveHeliPack[]; /* item_available[ITEM_HELI_PACK] */
extern MoveUsage help_records[];

extern int airship_parts_alive_count MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;


/* Vars of the moby with the hint */
typedef struct GasparHintVars {
    s32 cuboid; /* 0x00 the hint is for a hero in here */
} GasparHintVars;

/* The hint of Gaspar, and a skill point. When not one airship part was updated in the last frame, all airships are gone
   and the hero gets the skill point for them. The hint tells about the Devastator against the Blarg paratroopers when
   the hero enters its cuboid; one who has the Devastator gets it marked as shown instead. */
void help_hints_update_l09(Moby *moby) {
    GasparHintVars *vars = (GasparHintVars *)moby->pvars;
    unsigned char *skill_points;
    MoveUsage *records;
    int now;
    if (gaspar_frame_count > 0) {
        if (airship_parts_alive_count == 0) {
            skill_points = gSkillPoints;
            if (skill_points[SKILL_POINT_GASPAR_AIRSHIPS] == 0) {
                skill_points[SKILL_POINT_GASPAR_AIRSHIPS] = 1;
                Moby_PlayCommonSound(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        airship_parts_alive_count = 0;
    }
    records = help_records;
    if (records[HELP_RECORD_DEVASTATOR_FOR_PARATROOPERS].count == 0) {
        if (gHaveHeliPack[ITEM_DEVASTATOR - ITEM_HELI_PACK] != 0) {
            records[HELP_RECORD_DEVASTATOR_FOR_PARATROOPERS].count++;
        }
        /* As COUNT_USE, without the count. */
        now = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
        if (records[HELP_RECORD_DEVASTATOR_FOR_PARATROOPERS].last_time < now) {
            records[HELP_RECORD_DEVASTATOR_FOR_PARATROOPERS].last_time =
                scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
        }
        records[HELP_RECORD_DEVASTATOR_FOR_PARATROOPERS].level_mask =
            records[HELP_RECORD_DEVASTATOR_FOR_PARATROOPERS].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid) != 0) {
            help_request(HELP_DEVASTATOR_FOR_PARATROOPERS, HELP_RECORD_DEVASTATOR_FOR_PARATROOPERS);
        }
    }
}
extern CheckpointState gaspar_checkpoint_level_state;
extern int gaspar_moby_killed[];

/* The word with the bit of a moby among those that are gone for good. */
#define KILLED_WORD(id) (*(int *)(level_moby_killed + (g_current_level_index << 8) + (((short)(id) >> 5) << 2)))

/* A lift (MOBY_CLASS_ELEVATOR_1150 and MOBY_CLASS_ELEVATOR_1151) between the two ends of a path. It goes when the
   hero steps on, or when they are nearer to the other end: so it comes to them. One with a cuboid works only after
   the hero was in there once; that it does is kept as if the lift were killed. It stops for half a second when the
   hero stands below it on its way down. novalis_elevator_update is nearly the same.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l09/gameplay_vendor_003033a0.c, FUN_L09_003033a0. */
void PathPlatformL09_Update(Moby *moby) {
    Moby *m = moby; /* KEPT: the game has it in two registers */
    ElevatorVars *vars = (ElevatorVars *)m->pvars;
    LevelPath *path;
    float old_pos[4], delta[4], tmp[4];
    int works = 0;
    if (vars->path == -1) {
        return;
    }
    path = (LevelPath *)gaspar_paths[vars->path];
    if (vars->start_volume != -1) {
        unsigned short id;
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->start_volume) ||
            gaspar_checkpoint_level_state.mobys.killed[(short)(id = m->save_id)] != 0 ||
            (KILLED_WORD(id) >> (id & 0x1F)) & 1) {
            if (vars->start_volume != -1) {
                KILLED_WORD(m->save_id) |= 1 << (m->save_id & 0x1F);
                gaspar_moby_killed[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
                vars->start_volume = -1;
            }
            works = 1;
        }
    } else {
        works = 1;
    }
    qcopy(old_pos, &m->pos);
    FastDecTimer(&vars->wait_timer);
    if (m->state == MOBY_STARTS) {
        float at_end;
        Vec4A *first;
        vars->info.weight = 4;
        vars->info.flags = MOBY_INFO_LEDGE | 4;
        *(int *)&vars->info.health = 0;
        vars->info.max_health = 0;
        at_end = 0.0f;
        if ((m->command = vars->start_command) == ELEVATOR_AT_END) {
            at_end = 1.0f;
        }
        vars->progress = at_end;
        first = path->points;
        qcopy(&m->pos,
              truncate_float_to_s32(at_end) ? (char *)first + (path->count - 1) * sizeof(path->points[0]) : first);
        vars->wait_timer = 0;
        vars->step.i = 0;
        vars->rise.i = 0;
        m->state = MOBY_RUNS;
        m->update_dist = 255;
        m->draw_dist = 255;
        vars->sound = -1;
    }
    switch (m->command) {
        case ELEVATOR_AT_END:
            if (works) {
                float to_end;
                if ((vars->hero_left != 0 && is_hero_on_moby(moby)) ||
                    (to_end = fast_vec_dist(&g_hero.motion.pos, &path->points[path->count - 1]),
                     fast_vec_dist(&g_hero.motion.pos, path->points) < to_end)) {
                    if (vars->hero_can_jump == 0 && is_hero_on_moby(moby)) {
                        HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
                    }
                    m->command = ELEVATOR_MOVES;
                    vars->max_step = -1.0f / scale_frames(vars->travel_time * 60.0f);
                    vars->hero_left = 0;
                }
            }
            break;
        case ELEVATOR_AT_START:
            if (works) {
                float to_start;
                if ((vars->hero_left != 0 && is_hero_on_moby(moby)) ||
                    (to_start = fast_vec_dist(&g_hero.motion.pos, path->points),
                     fast_vec_dist(&g_hero.motion.pos, &path->points[path->count - 1]) < to_start)) {
                    if (vars->hero_can_jump == 0 && is_hero_on_moby(moby)) {
                        HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
                    }
                    Moby_PlaySound(1, 0, (int)moby);
                    m->command = ELEVATOR_MOVES;
                    vars->max_step = 1.0f / scale_frames(vars->travel_time * 60.0f);
                    vars->hero_left = 0;
                }
            }
            break;
        case ELEVATOR_MOVES:
            if (vars->wait_timer != 0 || (vars->rise.f < 0.0f && vec_distance_xy(&m->pos, &g_hero.motion.pos) < 2.0f &&
                                          absolute_float(g_hero.motion.pos.f[2] - m->pos.z) < 4.0f &&
                                          m->pos.z - g_hero.motion.pos.f[2] > 1.0f)) {
                int voice;
                if (vars->wait_timer == 0) {
                    vars->wait_timer = scale_ticks(30);
                }
                voice = vars->sound;
                vars->step.i = 0;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->sound = -1;
            } else {
                int point;
                float along, whole;
                Vec4A *from;
                if (!voice_is_playing(moby, vars->sound)) {
                    vars->sound = Moby_PlaySound(0, 4, (int)moby);
                }
                vars->step.f += vars->max_step * g_frame_time;
                if (absolute_float(vars->step.f) > absolute_float(vars->max_step)) {
                    vars->step.f = vars->max_step;
                }
                vars->progress = vars->progress + vars->step.f;
                /* Past one of the ends */
                if (0.5f < absolute_float(vars->progress - 0.5f)) {
                    int voice;
                    if (vars->hero_can_jump == 0 && is_hero_on_moby(moby)) {
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                    }
                    if (0.0f < vars->max_step) {
                        m->command = ELEVATOR_AT_END;
                        vars->progress = 1.0f;
                    } else {
                        m->command = ELEVATOR_AT_START;
                        vars->progress = 0.0f;
                    }
                    Moby_PlaySound(2, 0, (int)moby);
                    vars->step.i = 0;
                    vars->wait_timer = scale_ticks(15);
                    voice = vars->sound;
                    if (voice != -1) {
                        VoicePoolRow *row = VOICE_ROW(voice);
                        if (row->owner == moby && row->state != VOICE_FREE) {
                            Sound_StopSlot(voice);
                        }
                    }
                    vars->sound = -1;
                }
                along = IntToFloat(path->count - 1);
                point = truncate_float_to_s32(along * vars->progress);
                along = IntToFloat(path->count - 1);
                whole = IntToFloat(point);
                along *= vars->progress;
                along -= whole;
                if (point == path->count - 1) {
                    qcopy(&m->pos, &path->points[point]);
                } else {
                    from = &path->points[point];
                    FastVecSub(tmp, &path->points[point + 1], from);
                    FastVecScale(tmp, tmp, along);
                    FastVecAdd(&m->pos, tmp, from);
                }
                vars->rise.f = m->pos.z - old_pos[2];
            }
            break;
    }
    FastVecSub(delta, &m->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, delta, &m->rot, &m->rot);
    if (!is_hero_on_moby(moby)) {
        if (2.0f < vec_distance_xy(&m->pos, &g_hero.motion.pos)) {
            if (vars->wait_timer == 0) {
                vars->hero_left = 1;
            }
        }
    }
}
/* ---- The refueling stations and the chains that hold the airships */

#define IS_PRESENT(moby) ((moby) != 0 && (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED)
/* A station, a link of a chain, or the part that leads an airship: the mobys that a chain can hang on. */
#define IS_OF_CHAIN(moby)                                                                                \
    ((moby)->oclass == MOBY_CLASS_REFUELING_STATION || (moby)->oclass == MOBY_CLASS_AIRSHIP_PART_1181 || \
     (moby)->oclass == MOBY_CLASS_AIRSHIP_PART_1184)

extern Moby *gaspar_mobys_gp SDATA(gaspar_mobys);
extern Moby *gaspar_mobys MACRO_ADDR;
extern char refueling_station_hit_fmt[];

/* Moby.state of what `linked_moby` can be, while it is whole: STATION_WORKS, LINK_HANGS and AIRSHIP_HANGS */
#define LINKED_MOBY_IS_WHOLE 1

/* Moby.state of a station */
enum RefuelingStationState { STATION_STARTS = 0, STATION_WORKS = 1, STATION_BURNS = 2, STATION_EXPLODES = 3 };

/* Takes the hits on a refueling station. When its health is gone, the first link of its chain gets the command, and
   the station explodes in the same update.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/vendor/003033a0.c, FUN_L09_00303b30. */
void handle_refueling_station_damage(Moby *moby, struct RefuelingStationVars *vars, MobyTargetInfo *info) {
    HitMessage *hit;
    Moby *link;
    s32 result;

    if (moby->state != STATION_EXPLODES) {
        hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        if (hit != 0) {
            STUB_printf(refueling_station_hit_fmt, moby->oclass, (double)hit->damage);
        }
        switch (ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, 4)) {
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                info->health = 0.0f;
                break;
            case HIT_NOTHING:
            case HIT_THROWS ... HIT_IGNORED:
                break;
        }
        if (result >= HIT_RESULT_HIT) {
            if (info->health <= hit->damage) {
                info->health = 0.0f;
                moby->flags &= ~MOBY_IS_TARGET;
                if (vars->next_moby != -1) {
                    link = &gaspar_mobys_gp[vars->next_moby];
                    if (IS_PRESENT(link) && IS_OF_CHAIN(link)) {
                        link->command = BLOW_UP;
                    }
                }
                SetDeathBits(moby, 0, -1);
                vars->fade.color[0] = 120;
                StartColorFade(moby, &vars->fade);
                moby->state = STATION_EXPLODES;
            } else {
                info->health -= hit->damage;
                vars->fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->fade);
            }
        }
        moby->hit_slot = MOBY_NO_HIT;
    }
    StepColorFade(moby, &vars->fade);
}

/* A refueling station (MOBY_CLASS_REFUELING_STATION), which holds an airship by a chain. It hums. When it is shot
   down, or when the command reaches it from the chain, it explodes and passes the command on, up the chain to the
   airship. It is gone from the start when its airship is down. */
void refueling_station_update(Moby *m) {
    struct RefuelingStationVars *vars = (struct RefuelingStationVars *)m->pvars;
    float to_camera[4];
    u8 *item;
    handle_refueling_station_damage(m, vars, &vars->info);
    switch (m->state) {
        case STATION_STARTS:
            if (vars->airship != -1 && (item = gSpecialItems + vars->airship)[SPECIAL_ITEM_GASPAR_AIRSHIP_DOWN] != 0) {
                DeleteMoby(m);
                return;
            }
            vars->voice = -1;
            m->state = STATION_WORKS;
            break;
        case STATION_WORKS:
            /* Not every moby looks for its voice in the same frame. */
            if ((gaspar_frame_count & 7) == (((int)m >> 8) & 7)) {
                /* BUG: a sound that has stopped starts again only if the slot is -1 too. */
                if (vars->voice == -1 || (voice_is_playing(m, vars->voice) == 0 && vars->voice == -1)) {
                    vars->voice = Moby_PlaySound(1, 4, (int)m);
                }
            }
            if (m->command == BLOW_UP) {
                if (vars->linked_moby != -1) {
                    Moby *other = &gaspar_mobys[vars->linked_moby];
                    if (other->state == LINKED_MOBY_IS_WHOLE) {
                        other->command = other->state; /* KEPT: BLOW_UP; the code takes the 1 from the state */
                    }
                }
                vars->timer = scale_ticks(10);
                if (vars->voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(vars->voice);
                    if (row->owner == m && row->state != VOICE_FREE) {
                        Sound_StopSlot(vars->voice);
                    }
                }
                vars->voice = -1;
                m->update_dist = 255;
                m->state = STATION_BURNS;
            }
            break;
        case STATION_BURNS:
            if (FastDecTimer(&vars->timer)) {
                if (vars->next_moby != -1) {
                    Moby *link = &gaspar_mobys[vars->next_moby];
                    if (IS_PRESENT(link) && IS_OF_CHAIN(link)) {
                        link->update_dist = 255;
                        link->command = BLOW_UP;
                    }
                }
                m->state = STATION_EXPLODES;
            }
            break;
        case STATION_EXPLODES:
            FastVecSub(to_camera, gaspar_camera_pos, &m->pos);
            spawn_explosion(m, to_camera, 0, 0.0f, 0.0f, 20, 9, 32, 10.0f, 7.0f, 20.0f, 2.0f, 0, 40.0f, 0, 1, -1, 0);
            DeleteMoby(m);
            break;
    }
}

/* Vars of a link. The two neighbours are places in gaspar_mobys; -1: it looks for the nearest. */
typedef struct ChainLinkVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 above; /* 0x60 */
    s32 below; /* 0x64 */
    u8 is_still; /* 0x68 1: it does not move: a neighbour is gone, or the one below is no link (the station) */
    s8 airship; /* 0x69 number of its airship, -1 none */
    s16 timer; /* 0x6A frames until it explodes */
    s32 linked_moby; /* 0x6C another moby that gets the command, -1 none */
} ChainLinkVars;

/* Moby.state of a link */
enum ChainLinkState { LINK_STARTS = 0, LINK_HANGS = 1, LINK_BURNS = 2, LINK_EXPLODES = 3 };

#define CHAIN_LINK_LENGTH 1.3f

extern char chain_link_hit_fmt[];

/* As handle_refueling_station_damage, for a link of a chain, which passes the command to both sides. Nothing in the C
   code calls it: the links cannot be shot.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l09/gameplay/vendor/003033a0.c, FUN_L09_00303fc8. */
void damage_chain_link(Moby *moby, ChainLinkVars *vars, MobyTargetInfo *info) {
    HitMessage *hit;
    Moby *link;
    s32 result;

    if (moby->state != LINK_EXPLODES) {
        hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        if (hit != 0) {
            STUB_printf(chain_link_hit_fmt, moby->oclass, (double)hit->damage);
        }
        switch (ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, 4)) {
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                info->health = 0.0f;
                break;
            case HIT_NOTHING:
            case HIT_THROWS ... HIT_IGNORED:
                break;
        }
        if (result >= HIT_RESULT_HIT) {
            if (info->health <= hit->damage) {
                info->health = 0.0f;
                moby->flags &= ~MOBY_IS_TARGET;
                if (vars->above != -1) {
                    link = &gaspar_mobys_gp[vars->above];
                    if (IS_PRESENT(link) && IS_OF_CHAIN(link)) {
                        link->command = BLOW_UP;
                    }
                }
                if (vars->below != -1) {
                    link = &gaspar_mobys_gp[vars->above]; /* BUG: the one above again */
                    if (IS_PRESENT(link) && IS_OF_CHAIN(link)) {
                        link->command = BLOW_UP;
                    }
                }
                SetDeathBits(moby, 0, -1);
                moby->state = LINK_EXPLODES;
            } else {
                info->health -= hit->damage;
                vars->info.hurt_timer = scale_ticks(60);
            }
        }
        moby->hit_slot = MOBY_NO_HIT;
    }
}

/* What a chain link hangs on: the nearest link, station or airship leader. It must be within 0.5 of pos, an airship
   within 10. With `point` it measures to that point of the model, with -1 to its middle. */
Moby *find_nearby_chain_attachment(Moby *self, Vec4 *pos, int point) {
    Moby *best = 0;
    float best_dist = 1000000000.0f;
    Vec4 from;
    Vec4 place;
    Moby *m;
    Vec4 *from_ptr = &from; /* KEPT: a pointer to it, for the register */
    from.q = pos->q;
    for (m = gaspar_updated_mobys; m != 0; m = m->next) {
        if (m == self) {
            continue;
        }
        if (IS_PRESENT(m)) {
            if (m->oclass == MOBY_CLASS_AIRSHIP_PART_1181 || m->oclass == MOBY_CLASS_REFUELING_STATION ||
                m->oclass == MOBY_CLASS_AIRSHIP_PART_1184) {
                float dist;
                if (point != -1) {
                    moby_point_position(m, point, &place);
                    dist = fast_vec_dist(from_ptr, &place);
                } else {
                    dist = fast_vec_dist(from_ptr, &m->pos);
                }
                if (dist < best_dist) {
                    best_dist = dist;
                    best = m;
                }
            }
        }
    }
    if (best == 0) {
        return 0;
    }
    if (best_dist < 0.5f) {
        return best;
    }
    if (best->oclass == MOBY_CLASS_AIRSHIP_PART_1184 && best_dist < 10.0f) {
        return best;
    }
    return 0;
}

extern char chain_link_no_hull_msg[];
extern char chain_link_no_next_msg[];

/* A link of the chain between a station and an airship (MOBY_CLASS_AIRSHIP_PART_1181). It finds the two it hangs
   between and stays 1.3 from them. It stands still when one of them is gone. The link on the station never moves, and
   the one above that only turns. The command from either side makes it drop, and 10
   frames later it passes the command to both and explodes: the chain burns up link by link. */
void airship_chain_link_update(Moby *m) {
    ChainLinkVars *vars = (ChainLinkVars *)m->pvars;
    Vec4 pull;
    Vec4 pull_below;
    Vec4 step;
    Moby *above;
    Moby *below;
    Moby *found;
    float dist;
    int whole_time;
    int time_left;

    switch (m->state) {
        case LINK_STARTS:
            if (vars->airship != -1 && gSpecialItems[SPECIAL_ITEM_GASPAR_AIRSHIP_DOWN + vars->airship] != 0) {
                DeleteMoby(m);
                return;
            }
            if (vars->above == -1) {
                /* The one above has its middle at this end of the link. */
                moby_point_position(m, 0, &pull);
                found = find_nearby_chain_attachment(m, &pull, -1);
                if (found != 0) {
                    vars->above = found - gaspar_mobys;
                } else {
                    STUB_printf(chain_link_no_hull_msg, *(s16 *)&m->save_id);
                }
            }
            if (vars->below == -1) {
                /* The one below has its end at the middle of the link. */
                pull.q = *(VecQuad *)&m->pos;
                found = find_nearby_chain_attachment(m, &pull, 0);
                if (found != 0) {
                    vars->below = found - gaspar_mobys;
                } else {
                    STUB_printf(chain_link_no_next_msg, *(s16 *)&m->save_id);
                }
            }
            m->state = LINK_HANGS;
            break;
        case LINK_HANGS:
            /* When nobody sees it, or from afar, it only moves in every eighth frame. */
            if (m->visible == 0 || fast_vec_dist(&m->pos, gaspar_camera_pos) > 32.0f) {
                if (gaspar_frame_count % 8 != (short)(*(s16 *)&m->save_id % 8)) {
                    return;
                }
            }
            above = 0;
            below = 0;
            if (vars->above != -1) {
                above = &gaspar_mobys[vars->above];
                if (!IS_PRESENT(above)) {
                    above = 0;
                }
            }
            if (vars->below != -1) {
                below = &gaspar_mobys[vars->below];
                if (!IS_PRESENT(below)) {
                    vars->is_still = 0;
                    below = 0;
                } else if (((ChainLinkVars *)below->pvars)->is_still == 0) {
                    vars->is_still = 0;
                }
            }
            if (vars->is_still == 0 && above != 0 && below != 0 && below->oclass == MOBY_CLASS_AIRSHIP_PART_1181) {
                if (((ChainLinkVars *)below->pvars)->is_still != 0) {
                    /* It only turns to the one above. */
                    dist = vec_distance_xy(&m->pos, &above->pos);
                    m->rot.y =
                        FastAddRots(m->rot.y, FastSubRots(-fast_atan2(dist, above->pos.z - m->pos.z), m->rot.y) * 0.1f);
                    m->rot.z = FastAddRots(
                        m->rot.z,
                        FastSubRots(fast_atan2(above->pos.x - m->pos.x, above->pos.y - m->pos.y), m->rot.z) * 0.1f);
                } else {
                    /* Both neighbours pull it to one length from them, and it falls a little. */
                    FastVecSub(&pull, &above->pos, &m->pos);
                    vec_scale_to_length(&pull, &pull, (FastVecLength(&pull) - CHAIN_LINK_LENGTH) * 0.7f);
                    if (below->oclass == MOBY_CLASS_AIRSHIP_PART_1181 && below->state != MOBY_FREE &&
                        below->state != MOBY_DELETED) {
                        FastVecSub(&pull_below, &below->pos, &m->pos);
                        vec_scale_to_length(&pull_below, &pull_below,
                                            (FastVecLength(&pull_below) - CHAIN_LINK_LENGTH) * 0.7f);
                        FastVecAdd(&step, &pull, &pull_below);
                    } else {
                        qcopy(&step, &pull);
                    }
                    step.f[2] -= g_frame_time_sq * 9.8f;
                    FastVecAdd(&m->pos, &m->pos, &step);
                    dist = vec_distance_xy(&m->pos, &above->pos);
                    m->rot.y =
                        FastAddRots(m->rot.y, FastSubRots(-fast_atan2(dist, above->pos.z - m->pos.z), m->rot.y) * 0.1f);
                    m->rot.z = FastAddRots(
                        m->rot.z,
                        FastSubRots(fast_atan2(above->pos.x - m->pos.x, above->pos.y - m->pos.y), m->rot.z) * 0.1f);
                }
            } else {
                vars->is_still = 1;
            }
            if (m->command == BLOW_UP) {
                if (vars->linked_moby != -1) {
                    Moby *other = &gaspar_mobys[vars->linked_moby];
                    if (other->state == LINKED_MOBY_IS_WHOLE) {
                        other->command = other->state; /* KEPT: as in refueling_station_update */
                    }
                }
                vars->timer = scale_ticks(10);
                m->update_dist = 255;
                m->state = LINK_BURNS;
            }
            break;
        case LINK_BURNS:
            m->update_dist = 255;
            above = 0;
            if (vars->above != -1) {
                above = &gaspar_mobys[vars->above];
                if (!IS_PRESENT(above)) {
                    above = 0;
                }
            }
            if (above != 0) {
                /* It drops, faster in each frame. */
                FastVecSub(&pull, &above->pos, &m->pos);
                vec_scale_to_length(&pull, &pull, FastVecLength(&pull) - CHAIN_LINK_LENGTH);
                qcopy(&pull_below, &pull);
                whole_time = scale_ticks(10);
                time_left = vars->timer - 3;
                pull_below.f[2] -= g_frame_time_sq * 9.8f * 2.0f * IntToFloat(whole_time - time_left);
                FastVecAdd(&m->pos, &m->pos, &pull_below);
                dist = vec_distance_xy(&m->pos, &above->pos);
                m->rot.y =
                    FastAddRots(m->rot.y, FastSubRots(-fast_atan2(dist, above->pos.z - m->pos.z), m->rot.y) * 0.5f);
                m->rot.z = FastAddRots(
                    m->rot.z,
                    FastSubRots(fast_atan2(above->pos.x - m->pos.x, above->pos.y - m->pos.y), m->rot.z) * 0.5f);
            }
            if (FastDecTimer(&vars->timer)) {
                if (vars->above != -1) {
                    Moby *link = &gaspar_mobys[vars->above];
                    if (IS_PRESENT(link) && IS_OF_CHAIN(link)) {
                        link->update_dist = 255;
                        link->command = BLOW_UP;
                    }
                }
                if (vars->below != -1) {
                    Moby *link = &gaspar_mobys[vars->below];
                    if (IS_PRESENT(link) && IS_OF_CHAIN(link)) {
                        link->update_dist = 255;
                        link->command = BLOW_UP;
                    }
                }
                m->state = LINK_EXPLODES;
            }
            break;
        case LINK_EXPLODES:
            FastVecSub(&pull, gaspar_camera_pos, &m->pos);
            spawn_explosion(m, &pull, 0, 0.0f, 0.0f, 10, 5, 8, 2.0f, 1.0f, 10.0f, 1.0f, 0, 10.0f, 0, 1, -1, 0);
            DeleteMoby(m);
            break;
    }
}
extern s32 aim_is_inverted MACRO_ADDR;
/* Where the camera is: this far from the middle of the turret, the way the barrels point, and this much higher. */
extern float turret_camera_offset_length_gp SDATA(turret_camera_offset_length_gp);
extern float turret_camera_z_offset_gp SDATA(turret_camera_z_offset_gp);
extern short turret_lamp_local_offset_gp; /* KEPT: a Vec4; the short is for its address from $gp */

/* Moby.state of the turret */
enum TurretState { TURRET_STARTS = 0, TURRET_WAITS = 4, TURRET_IS_USED = 5 };

/* Moby.command of the turret: who sits in it */
enum TurretCommand {
    TURRET_IS_EMPTY = 0,
    TURRET_HAS_HERO = 1,
    TURRET_HERO_GOT_OFF = 2 /* until they are away from it */
};

/* Moby.seq of the turret */
enum TurretAnim { TURRET_ANIM_CLOSED = 0, TURRET_ANIM_FIRE_1 = 3, TURRET_ANIM_FIRE_2 = 4, TURRET_ANIM_READY = 5 };

/* Points of its model, for moby_point_position */
enum TurretPoint {
    TURRET_POINT_MIDDLE = 0,
    TURRET_POINT_MUZZLE_1 = 1,
    TURRET_POINT_MUZZLE_2 = 2,
    TURRET_POINT_SEAT = 3
};

#define TURRET_MAX_PITCH DEG(30)
#define TURRET_SEAT_RANGE 1.2f
#define TURRET_SHOT_SPEED 60.0f /* per second */
#define RETICLE_TURRET 13 /* which picture (assumed) */

typedef struct TurretVars {
    Manip barrels; /* 0x00 turns joint 0 by pitch */
    s16 unk_40; /* 0x40 only set to 0 */
    s16 mount_delay; /* 0x42 frames before the hero can get on again */
    f32 pitch; /* 0x44 */
    s32 unk_48; /* 0x48 only set to 0, as the next one */
    s32 unk_4C; /* 0x4C only set to 0 */
    u8 pad50[2];
    s16 camera_delay; /* 0x52 frames from getting on until the camera follows the barrels */
    s16 last_barrel; /* 0x54 0: the first one fired last, 1: the second */
    u8 pad56[6];
    f32 rest_z; /* 0x5C */
    f32 yaw_speed; /* 0x60 per frame */
    f32 pitch_speed; /* 0x64 */
    s32 lamp; /* 0x68 number of its point light, -1 none */
    s32 lamp_frames; /* 0x6C since it went on */
} TurretVars;

extern PointLight gaspar_point_lights[]; /* the point lights of the level */

/* KEPT: the arguments in another order than in the definition; that gives other code. */
extern void queue_sprite_v(void *, int, int, int, int, int, float, float, float) __asm__("func_L00_001EE2E0");

/* A turret the hero can use (MOBY_CLASS_TURRET). When they come near, it lowers itself, turns its seat to them and
   lights a lamp. Standing at the seat puts them in; Triangle lets them out. The left stick turns it all the way
   round and tilts it by up to 30 degrees, Circle fires the two barrels in turn, and the camera goes with it. */
void turret_update(Moby *moby) {
    Vec4 seat;
    Vec4 offset;
    Vec4 tmp;
    Vec4 shot;
    Vec4 muzzle;
    Vec4 dir;
    Vec4 rnd;
    TurretVars *vars;
    PointLight *lamp;
    float len;
    float stick_y;
    int n;
    int i;

    vars = (TurretVars *)moby->pvars;
    moby->flags &= ~MOBY_NO_BOUNDS;
    moby_point_position(moby, TURRET_POINT_SEAT, &seat);
    seat.f[2] += 0.4f;
    if (moby->state >= TURRET_WAITS) {
        if (FastDecTimer(&vars->mount_delay) != 0 && moby->command == TURRET_HAS_HERO &&
            g_hero.state.control_mode != HERO_MODE_DYING && g_hero.state.control_mode != HERO_MODE_HURT &&
            g_hero.state.current != HERO_STATE_DYING) {
            /* The hero sits at the seat, behind the barrels. */
            qcopy(&g_hero.motion.pos, &seat);
            qcopy(&g_hero.motion.rot, &moby->rot);
            g_hero.motion.rot.f[2] = FastAddRots(DEG(90), g_hero.motion.rot.f[2]);
            offset.f[0] = FastCos(g_hero.motion.rot.f[2]) * -0.7f;
            offset.f[1] = FastSin(g_hero.motion.rot.f[2]) * -0.7f;
            offset.f[2] = 0.0f;
            FastVecAdd(&g_hero.motion.pos, &g_hero.motion.pos, &offset);
            FastMemZero16(&g_hero.motion.velocity, 144); /* all speeds of HeroMotion */
            if (pad0_pressed & PAD_TRIANGLE) {
                pose_camera_end(0);
                HeroEnterMoveState(HERO_STATE_IDLE, 1);
                moby->command = TURRET_HERO_GOT_OFF;
                moby->state = TURRET_WAITS;
                MobyBlendAnimation(moby, TURRET_ANIM_CLOSED, 0, 1);
            } else {
                if (moby->state != TURRET_IS_USED) {
                    vars->camera_delay = 2;
                    pose_camera_start(&moby->pos, &moby->rot, 0, 0, 0);
                    if (moby->next_seq != TURRET_ANIM_READY) {
                        MobyBlendAnimation(moby, TURRET_ANIM_READY, 0, scale_ticks(5));
                    }
                }
                moby->state = TURRET_IS_USED;
            }
        } else if (moby->command == TURRET_HERO_GOT_OFF) {
            if (fast_vec_dist(&seat, &g_hero.moby->pos) > TURRET_SEAT_RANGE || g_hero.ground_moby != moby) {
                moby->command = TURRET_IS_EMPTY;
                vars->mount_delay = scale_ticks(60);
            }
        } else if (g_hero.state.control_mode != HERO_MODE_DYING && g_hero.state.control_mode != HERO_MODE_HURT &&
                   g_hero.state.current != HERO_STATE_DYING && g_hero.ground_moby == moby &&
                   fast_vec_dist(&seat, &g_hero.moby->pos) < TURRET_SEAT_RANGE && vars->mount_delay == 0) {
            moby->command = TURRET_HAS_HERO;
            HeroEnterMoveState(HERO_STATE_RIDE, 1);
        }
    }
    switch (moby->state) {
        case TURRET_STARTS:
            AttachManipulator(moby, 0, &vars->barrels);
            tmp.q = *(VecQuad *)&moby->pos;
            /* KEPT: called without the angle, which it does not use. */
            ((char *(*)(Moby *, Vec4 *))spawn_turret_base)(moby, &tmp);
            moby->state = TURRET_WAITS;
            vars->rest_z = moby->pos.z;
            vars->pitch = 0.0f;
            moby->rot.z = 0.0f;
            vars->lamp = -1;
            vars->mount_delay = 0;
            vars->unk_48 = 0;
            vars->unk_4C = 0;
            vars->unk_40 = 0;
            *(Moby **)sound_probe_ignore = moby;
            return;
        case TURRET_WAITS:
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 4.0f || g_hero.ground_moby == moby) {
                /* Down by 1, and the seat, which is opposite the barrels, to the hero. */
                moby->pos.z += ((vars->rest_z - 1.0f) - moby->pos.z) * 0.11f;
                vars->yaw_speed = FastAddRots(vars->yaw_speed,
                                              FastAddRots(FastSubRots(fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x,
                                                                                 g_hero.motion.pos.f[1] - moby->pos.y),
                                                                      moby->rot.z),
                                                          DEG(90)) *
                                                  0.01f) *
                                  0.9f;
                moby->rot.z = FastAddRots(moby->rot.z, vars->yaw_speed);
                transform_vector_by_basis(&tmp, &turret_lamp_local_offset_gp, &moby->rot_row0);
                FastVecAdd(&tmp, &tmp, &seat);
                if (vars->lamp == -1) {
                    vars->lamp_frames = 0;
                    vars->lamp = allocate_float_color_point_light_slot(&tmp, 0.4f, 0.0f, 4.0f, 4.0f, 4.0f);
                    Moby_PlaySound(1, 0, moby);
                } else {
                    lamp = &gaspar_point_lights[vars->lamp];
                    lamp->pos.x = tmp.f[0];
                    lamp->pos.y = tmp.f[1];
                    lamp->pos.z = tmp.f[2];
                    /* It flickers in the first 40 frames. */
                    n = ++vars->lamp_frames;
                    if (n > 40 || !(n & 4)) {
                        lamp->red = 4.0f;
                        lamp->pos.w = 0.4f;
                    } else if (n >= 25 && (n & 10) == 10) {
                        lamp->red = 4.0f;
                        lamp->pos.w = 0.4f;
                    } else {
                        lamp->pos.w = 0.0f;
                    }
                }
            } else {
                if (moby->pos.z < vars->rest_z) {
                    moby->pos.z += g_frame_time;
                } else {
                    moby->pos.z = vars->rest_z;
                }
                if (g_hero.ground_moby != moby && vars->lamp != -1) {
                    Moby_PlaySound(2, 0, moby);
                    release_point_light_slot(vars->lamp);
                    vars->lamp = -1;
                }
            }
            break;
        case TURRET_IS_USED:
            *(Moby **)sound_probe_ignore = moby;
            if (moby->pos.z < vars->rest_z) {
                moby->pos.z += g_frame_time;
            } else {
                moby->pos.z = vars->rest_z;
            }
            tmp.f[0] = g_hero.stick_x;
            stick_y = -g_hero.stick_y;
            if (!aim_is_inverted) {
                stick_y = g_hero.stick_y;
            }
            tmp.f[1] = stick_y;
            len = vector_length_xy(&tmp);
            if (len > 1.0f) {
                divide_vector_xyz(&tmp, &tmp, len);
            }
            vars->yaw_speed += g_frame_time_sq * DEG(180) * -tmp.f[0];
            vars->pitch_speed += g_frame_time_sq * DEG(45) * -tmp.f[1];
            moby->rot.z = FastAddRots(moby->rot.z, vars->yaw_speed);
            vars->pitch = FastAddRots(vars->pitch, vars->pitch_speed);
            if (vars->pitch < -TURRET_MAX_PITCH) {
                vars->pitch = -TURRET_MAX_PITCH;
                vars->pitch_speed = 0.0f;
            } else if (vars->pitch > TURRET_MAX_PITCH) {
                vars->pitch = TURRET_MAX_PITCH;
                vars->pitch_speed = 0.0f;
            }
            vars->yaw_speed *= 0.97f;
            vars->pitch_speed *= 0.97f;
            build_axis_rotation_quaternion(&vars->barrels.quat, 1, -vars->pitch);
            if (((PadState *)g_controller_state)->held & PAD_CIRCLE) {
                /* Each barrel has an animation. It shoots at its frame 1, and at its end the other one goes on. */
                if (((PadState *)g_controller_state)->pressed & PAD_CIRCLE) {
                    MobyBlendAnimation(moby, vars->last_barrel == 0 ? TURRET_ANIM_FIRE_2 : TURRET_ANIM_FIRE_1, 0, 1);
                } else if (moby->seq == TURRET_ANIM_FIRE_1) {
                    if (absolute_float(get_moby_anim_frame(moby) - 1.0f) <= 0.25f) {
                        BuildSphericalOffset(&shot, g_frame_time * TURRET_SHOT_SPEED, FastAddRots(DEG(90), moby->rot.z),
                                             vars->pitch);
                        moby_point_position(moby, TURRET_POINT_MUZZLE_1, &muzzle);
                        spawn_turret_shot(moby, &muzzle, &shot, scale_ticks(90));
                        Moby_PlaySound(0, 0, moby);
                        gaspar_camera.shake[0].amplitude = 0.03f;
                        gaspar_camera.shake[0].frames = scale_ticks(10);
                        gaspar_camera.shake[1].amplitude = 0.03f;
                        gaspar_camera.shake[1].frames = scale_ticks(7);
                        vars->last_barrel = 0;
                        /* Five small sparks about the way of the shot, and a large slow flash. */
                        for (i = 0; i < 5; i++) {
                            rnd.q = 0;
                            rnd.f[0] = random_float_between(-1.0f, 1.0f);
                            rnd.f[1] = random_float_between(-1.0f, 1.0f);
                            rnd.f[2] = random_float_between(-1.0f, 1.0f);
                            dir.q = rnd.q;
                            vec_scale_to_length(&dir, &dir,
                                                FastVecLength(&shot) * (frame_scale * (0.65f - 1.0f) + 1.0f));
                            FastVecAdd(&dir, &shot, &dir);
                            vec_scale_to_length(&dir, &dir,
                                                random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                            spawn_fading_particle(&muzzle, &dir, 0x5F2F4F6F,
                                                  random_int_between(scale_ticks(5), scale_ticks(10)), 50000.0f);
                        }
                        vec_scale_to_length(&shot, &shot, g_frame_time * 0.5f);
                        spawn_fading_particle(&muzzle, &shot, 0x2F4F7F7F,
                                              random_int_between(scale_ticks(4), scale_ticks(7)), 500000.0f);
                    } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                        MobyBlendAnimation(moby, TURRET_ANIM_FIRE_2, 0, 1);
                    }
                } else if (moby->seq == TURRET_ANIM_FIRE_2) {
                    /* The same for the second barrel. */
                    if (absolute_float(get_moby_anim_frame(moby) - 1.0f) <= 0.25f) {
                        BuildSphericalOffset(&shot, g_frame_time * TURRET_SHOT_SPEED, FastAddRots(DEG(90), moby->rot.z),
                                             vars->pitch);
                        moby_point_position(moby, TURRET_POINT_MUZZLE_2, &muzzle);
                        spawn_turret_shot(moby, &muzzle, &shot, scale_ticks(90));
                        Moby_PlaySound(0, 0, moby);
                        gaspar_camera.shake[0].amplitude = 0.03f;
                        gaspar_camera.shake[0].frames = scale_ticks(10);
                        gaspar_camera.shake[1].amplitude = 0.03f;
                        gaspar_camera.shake[1].frames = scale_ticks(7);
                        vars->last_barrel = 1;
                        for (i = 0; i < 5; i++) {
                            rnd.q = 0;
                            rnd.f[0] = random_float_between(-1.0f, 1.0f);
                            rnd.f[1] = random_float_between(-1.0f, 1.0f);
                            rnd.f[2] = random_float_between(-1.0f, 1.0f);
                            dir.q = rnd.q;
                            vec_scale_to_length(&dir, &dir,
                                                FastVecLength(&shot) * (frame_scale * (0.65f - 1.0f) + 1.0f));
                            FastVecAdd(&dir, &shot, &dir);
                            vec_scale_to_length(&dir, &dir,
                                                random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                            spawn_fading_particle(&muzzle, &dir, 0x5F2F4F6F,
                                                  random_int_between(scale_ticks(5), scale_ticks(10)), 50000.0f);
                        }
                        vec_scale_to_length(&shot, &shot, g_frame_time * 0.5f);
                        spawn_fading_particle(&muzzle, &shot, 0x2F4F7F7F,
                                              random_int_between(scale_ticks(4), scale_ticks(7)), 500000.0f);
                    } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                        MobyBlendAnimation(moby, TURRET_ANIM_FIRE_1, 0, 1);
                    }
                }
            } else if (moby->next_seq != TURRET_ANIM_READY && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, TURRET_ANIM_READY, 0, 1);
            }
            if (FastDecTimer(&vars->camera_delay) != 0) {
                moby_build_matrix(moby);
                moby->flags |= MOBY_NO_BOUNDS;
                snap_scripted_camera_to_pose();
                moby_point_position(moby, TURRET_POINT_MIDDLE, &tmp);
                BuildSphericalOffset(&shot, turret_camera_offset_length_gp, FastAddRots(DEG(90), moby->rot.z),
                                     vars->pitch);
                shot.f[2] += turret_camera_z_offset_gp;
                FastVecAdd(&muzzle, &tmp, &shot);
                set_camera_position(&muzzle);
                dir.f[0] = 0.0f;
                dir.f[1] = -vars->pitch;
                dir.f[2] = FastAddRots(DEG(90), moby->rot.z);
                set_camera_rotation(&dir);
            }
            queue_sprite_v(moby, 0xFF0F0FFF, 0, RETICLE_TURRET, -1, 4, 1.0f, 0.0f, 90.0f);
            break;
    }
}
/* Vars of an area that hurts. The level gives the first five. */
typedef struct DamageCauserVars {
    f32 radius; /* 0x00 of its spheres */
    f32 length; /* 0x04 of the whole row */
    s32 count; /* 0x08 how many spheres */
    f32 damage; /* 0x0C */
    s32 hit_flags; /* 0x10 HitInfo.flags: whom it hurts */
    s32 voice; /* 0x14 -1 none */
} DamageCauserVars;

extern char damage_causer_contact_log_format[];
/* KEPT: the arguments in the order of the definition; the header has another one, which gives other code here. */
extern void initialize_hit_descriptor_v(void *, void *, int, float) __asm__("func_L00_0025A890");

/* Hurts whoever is in it: a row of spheres along the z axis of the moby. It hums. */
void damage_causer_update(Moby *moby) {
    DamageCauserVars *vars = (DamageCauserVars *)moby->pvars;
    Vec4 step;
    Vec4 pos;
    Vec4 to_middle;
    HitInfo hit;
    int i;
    float spacing;
    if (moby->state == MOBY_STARTS) {
        moby->state = MOBY_RUNS;
        vars->voice = -1;
    }
    /* Not every moby looks for its voice in the same frame. */
    if ((gaspar_frame_count & 7) == (((int)moby >> 8) & 7)) {
        /* BUG: a sound that has stopped starts again only if the slot is -1 too. */
        if (vars->voice == -1 || (voice_is_playing(moby, vars->voice) == 0 && vars->voice == -1)) {
            vars->voice = Moby_PlaySound(0, 4, (int)moby);
        }
    }
    spacing = (vars->length - (vars->radius + vars->radius)) / IntToFloat(vars->count);
    step.q = 0;
    step.f[2] = spacing;
    qcopy(&pos, &moby->pos);
    transform_vector_by_basis(&step, &step, &moby->rot_row0);
    vec_scale_to_length(&to_middle, &step, vars->radius);
    FastVecAdd(&pos, &pos, &to_middle);
    initialize_hit_descriptor_v(&hit, moby, vars->hit_flags, vars->damage);
    for (i = 0; i < vars->count; i++) {
        if (coll_sphere_mobys(vars->radius, &pos, COLL_NO_LEVEL, moby, &hit) != 0) {
            Moby *victim = (Moby *)gaspar_coll_hit.moby;
            int victim_class = victim->oclass;
            int victim_id = (short)victim->save_id;
            int own_id = (short)moby->save_id;
            STUB_printf(damage_causer_contact_log_format, own_id, victim_class, victim_id, (double)vars->damage);
        }
        FastVecAdd(&pos, &pos, &step);
    }
}

/* Vars of a barrier */
typedef struct BarrierVars {
    s32 number; /* 0x00 0 to 2, for gSpecialItems; -1 none */
} BarrierVars;

/* Puts the next, more damaged class in the place of a barrier. It cannot be hit for 10 frames. */
char *spawn_barrier_replacement(Moby *owner, int cls) {
    Moby *moby = CreateMoby(cls);
    if (moby != 0) {
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = MOBY_STARTS;
        qcopy(&moby->pos, &owner->pos);
        qcopy(&moby->rot, &owner->rot);
        moby->command = scale_ticks(10);
        moby_build_matrix(moby);
        copy_hero_light(moby);
        moby->scale = owner->scale;
        moby->flags = owner->flags;
        ((BarrierVars *)moby->pvars)->number = ((BarrierVars *)owner->pvars)->number;
    }
    return moby;
}

/* The CPU's and the GS's part of a frame that the last one took. */
extern float gaspar_cpu_frame_load MACRO_ADDR;
extern float gaspar_draw_frame_load MACRO_ADDR;

/* A barrier that breaks in four steps, one for each hit: classes 1285 to 1288. Each hit throws out a ring of small
   explosions, the last one debris too, and then the barrier is gone. gSpecialItems says which of the three barriers
   is broken; nothing here reads that, and at each start of the level it becomes 0. Moby.command counts down the time
   in which it cannot be hit. */
void barrier_update(Moby *m) {
    BarrierVars *vars = (BarrierVars *)m->pvars;
    Vec4 center;
    Vec4 origin;
    Vec4 place;
    Vec4 velocity;
    Vec4 push;
    HitMessage *hit;
    int is_replaced;
    int count;
    int i;
    float angle;
    float radius;
    float nearness;

    if (m->state == MOBY_STARTS) {
        if (vars->number != -1) {
            gSpecialItems[SPECIAL_ITEM_GASPAR_BARRIER_BROKEN + vars->number] = 0;
        }
        m->state = MOBY_RUNS;
    }
    if (m->mission != MISSION_NONE) {
        if (saved_mission_state[m->mission + g_current_level_index * 16] == MISSION_DONE) {
            if (vars->number != -1) {
                gSpecialItems[SPECIAL_ITEM_GASPAR_BARRIER_BROKEN + vars->number] = 1;
            }
            DeleteMoby(m);
            return;
        }
    }
    is_replaced = 0;
    hit = MobyGetHitMessage(m, HIT_FROM_GUN, 0);
    if (fast_dec_byte_timer(&m->command) == 0) {
        return;
    }
    if (hit == 0) {
        return;
    }
    if (m->oclass < MOBY_CLASS_BARRIER_1288) {
        is_replaced = spawn_barrier_replacement(m, m->oclass + 1) != 0;
    }
    m->command = scale_ticks(10);
    qcopy(&center, &m->pos);
    qcopy(&origin, &m->pos);
    /* KEPT: both sounds are the same in the game too. */
    if (m->oclass < MOBY_CLASS_BARRIER_1288) {
        Moby_PlaySound(0, 0, m);
    } else {
        Moby_PlaySound(0, 0, m);
    }
    m->hit_slot = MOBY_NO_HIT;
    count = 40;
    if (0.85f < gaspar_cpu_frame_load || 0.85f < gaspar_draw_frame_load) {
        count = 30;
    }
    angle = -DEG(180);
    for (i = 0; i < count; i++) {
        velocity.q = 0;
        velocity.f[0] = random_float_between(-0.4f, 0.4f);
        velocity.f[1] = random_float_between(-0.6f, 0.6f);
        velocity.f[2] = random_float_between(-0.4f, 0.4f);
        place.q = velocity.q;
        radius = random_float_between(0.3f, 2.6f);
        place.f[0] = place.f[0] + radius * FastCos(angle);
        place.f[2] = place.f[2] + radius * FastSin(angle);
        transform_vector_by_basis(&place, &place, &m->rot_row0);
        FastVecAdd(&place, &place, &origin);
        /* Away from the middle and the way of the hit, faster the nearer it is to the middle. */
        FastVecSub(&velocity, &place, &center);
        nearness = absolute_float(6.0f - FastVecLength(&velocity)) / 6.0f;
        vec_scale_to_length(&push, &hit->push, nearness * nearness * 8.0f);
        FastVecAdd(&velocity, &velocity, &push);
        vec_scale_to_length(&velocity, &velocity, nearness * (random_float_between(5.0f, 8.0f) * g_frame_time));
        if (m->oclass == MOBY_CLASS_BARRIER_1288) {
            spawn_tumbling_debris(m, &place, &velocity, i & 1, random_float_between(1.0f, 1.3f));
        }
        if (i % 3 == 0) {
            spawn_small_explosion(m, &place, -1, random_float_between(0.3f, 0.6f), 0.0f);
        }
        angle = angle + DEG(360) / IntToFloat(count);
    }
    FastVecScale(&place, &hit->push, 0.5f);
    spawn_explosion(m, &hit->push, &center, 0.0f, 0.0f, 10, 3, 16, 3.0f, 2.0f, 1.0f, 1.0f, -1, 15.0f, 1, 1, -1, 0);
    if (m->oclass == MOBY_CLASS_BARRIER_1288) {
        if (vars->number != -1) {
            gSpecialItems[SPECIAL_ITEM_GASPAR_BARRIER_BROKEN + vars->number] = 1;
        }
    }
    if (m->oclass == MOBY_CLASS_BARRIER_1288 || is_replaced) {
        DeleteMoby(m);
    }
}
extern char floating_ship_piece_no_link_fmt[];
/* How a wreck moves. Angles are in degrees, times in seconds. */
extern float wreck_tilt_per_unit
    SDATA(floating_ship_piece_hero_offset_tilt_gain_gp); /* the tilt for a hero one unit from the middle */
extern float wreck_sink_speed SDATA(floating_ship_piece_sink_speed_gp);
extern float wreck_rise_rate
    SDATA(floating_ship_piece_height_return_rate_gp); /* the part of the way back in a second */
extern float wreck_loaded_tilt_accel SDATA(floating_ship_piece_loaded_tilt_stiffness_gp);
extern float wreck_loaded_tilt_damping SDATA(floating_ship_piece_loaded_tilt_damping_gp);
extern float wreck_loaded_tilt_speed SDATA(floating_ship_piece_loaded_tilt_max_speed_gp);
extern float wreck_free_tilt_accel SDATA(floating_ship_piece_return_tilt_stiffness_gp);
extern float wreck_free_tilt_damping SDATA(floating_ship_piece_return_tilt_damping_gp);
extern float wreck_free_tilt_speed SDATA(floating_ship_piece_return_tilt_max_speed_gp);

/* Moby.state of a wreck of an airship */
enum WreckState {
    WRECK_STARTS = 0,
    WRECK_IS_BELOW = 1, /* until its airship is down */
    WRECK_FLOATS = 2
};

#define WRECK_DEPTH 5.0f /* how far below its place it waits */

/* A piece of an airship that floats on the liquid (1293 and 1320). It is 5 below its place until the airship in its
   vars is gone, and then rises. From then on it is a platform as MOBY_CLASS_PLATFORM_664 is: it bobs, sinks and tilts
   under the hero and carries them. */
void floating_ship_piece_update(Moby *moby) {
    struct FloatingPlatformVars *vars = (struct FloatingPlatformVars *)moby->pvars;
    Vec4 step;
    Vec4 old_rot;
    Vec4 to_hero;
    Vec4 old_tilt;
    Vec4 old_pos;
    Vec4 carried;
    float old_z, low_z;
    Moby *airship;

    /* The way it goes in this frame: minus the old place, and at the end plus the new one. */
    FastVecScale(&step, &moby->pos, -1.0f);
    qcopy(&old_rot, &moby->rot);
    old_z = moby->pos.z;
    low_z = vars->rest_z - 0.3f;
    switch (moby->state) {
        case WRECK_STARTS:
            vars->is_set_up = 1;
            qcopy(&vars->tilt, &moby->rot);
            qzero(&vars->tilt_velocity);
            vars->rest_z = moby->pos.z;
            if (vars->airship != -1) {
                moby->pos.z = vars->rest_z - WRECK_DEPTH;
                moby->rot.x = random_float_between(-DEG(90), DEG(90));
                moby->rot.y = random_float_between(-DEG(90), DEG(90));
                moby->state = WRECK_IS_BELOW;
            } else {
                STUB_printf(floating_ship_piece_no_link_fmt, (short)moby->save_id, moby->oclass);
                moby->state = WRECK_FLOATS;
            }
            break;
        case WRECK_IS_BELOW:
            airship = &gaspar_mobys[vars->airship];
            if (airship == 0 || airship->state == MOBY_FREE || airship->state == MOBY_DELETED) {
                moby->state = WRECK_FLOATS;
            }
            break;
        case WRECK_FLOATS:
            if (((Hero *)VIA_BASE(g_hero))->air_frames.s == 0 && ((Hero *)VIA_BASE(g_hero))->ground_moby == moby) {
                if (vars->timer == 0) {
                    Moby_PlaySound(0, 0, moby);
                }
                if (vars->timer < scale_ticks(30)) {
                    vars->timer = scale_ticks(30);
                }
            }
            if (vars->timer != 0) {
                float to_x, to_y;
                float per_unit;
                float goal_y;
                fast_dec_timer(&vars->timer);
                FastVecSub(&to_hero, VIA_BASE(hero_pos), &moby->pos);
                to_x = FastVecDot(&to_hero, &moby->rot_row0);
                to_y = FastVecDot(&to_hero, &moby->rot_row1);
                per_unit = wreck_tilt_per_unit;
                goal_y = per_unit * to_x;
                old_tilt.q = vars->tilt.q;
                old_pos.q = *(VecQuad *)&moby->pos;
                spring_angle(&vars->tilt.f[0], -per_unit * to_y, &vars->tilt_velocity.f[0], 0,
                             wreck_loaded_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                             wreck_loaded_tilt_damping * g_frame_scale_sq,
                             wreck_loaded_tilt_speed * DEG_TO_RAD * g_frame_time);
                spring_angle(&vars->tilt.f[1], goal_y, &vars->tilt_velocity.f[1], 0,
                             wreck_loaded_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                             wreck_loaded_tilt_damping * g_frame_scale_sq,
                             wreck_loaded_tilt_speed * DEG_TO_RAD * g_frame_time);
                moby->pos.z = moby->pos.z - wreck_sink_speed * g_frame_time;
                if (low_z < old_z && moby->pos.z <= low_z) {
                    Moby_PlaySound(1, 0, moby);
                }
                /* It takes the hero along, round its middle and down. */
                reorient_position_about_pivot(VIA_BASE(hero_pos), &carried, &moby->pos, &old_tilt, &vars->tilt);
                FastVecSub(VIA_BASE(hero_pos) + 112, &carried, VIA_BASE(hero_pos));
                ((Hero *)VIA_BASE(g_hero))->motion.platform_delta.f[2] =
                    ((Hero *)VIA_BASE(g_hero))->motion.platform_delta.f[2] + (moby->pos.z - old_pos.f[2]);
            } else {
                float rate = wreck_rise_rate * g_frame_time;
                moby->pos.z = moby->pos.z + rate * (vars->rest_z - moby->pos.z);
                if (moby->pos.z < vars->rest_z - 2.0f) {
                    /* Still on its way up from the deep: faster, and it turns upright faster too. */
                    moby->pos.z = moby->pos.z + rate;
                    spring_angle(&vars->tilt.f[0], 0.0f, &vars->tilt_velocity.f[0], 0,
                                 wreck_free_tilt_accel * DEG_TO_RAD * g_frame_time_sq * 3.0f,
                                 wreck_free_tilt_damping * g_frame_scale_sq, g_frame_time * DEG(90));
                    spring_angle(&vars->tilt.f[1], 0.0f, &vars->tilt_velocity.f[1], 0,
                                 wreck_free_tilt_accel * DEG_TO_RAD * g_frame_time_sq * 3.0f,
                                 wreck_free_tilt_damping * g_frame_scale_sq, g_frame_time * DEG(90));
                } else {
                    spring_angle(&vars->tilt.f[0], 0.0f, &vars->tilt_velocity.f[0], 0,
                                 wreck_free_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                                 wreck_free_tilt_damping * g_frame_scale_sq,
                                 wreck_free_tilt_speed * DEG_TO_RAD * g_frame_time);
                    spring_angle(&vars->tilt.f[1], 0.0f, &vars->tilt_velocity.f[1], 0,
                                 wreck_free_tilt_accel * DEG_TO_RAD * g_frame_time_sq,
                                 wreck_free_tilt_damping * g_frame_scale_sq,
                                 wreck_free_tilt_speed * DEG_TO_RAD * g_frame_time);
                }
                if (moby->pos.z > vars->rest_z) {
                    moby->pos.z = vars->rest_z;
                }
                if (old_z < low_z && low_z <= moby->pos.z) {
                    Moby_PlaySound(2, 0, moby);
                }
            }
            bob_moby(0.14f, g_frame_time * DEG(30), moby, &vars->bob_phase, &vars->bob_height);
            wobble_moby(moby, &vars->wobble_phase, &vars->wobble_direction, DEG(5), g_frame_time * DEG(25),
                        g_frame_time * DEG(31));
            moby->rot.x = FastAddRots(vars->tilt.f[0], moby->rot.x);
            moby->rot.y = FastAddRots(vars->tilt.f[1], moby->rot.y);
            FastVecAdd(&step, &step, &moby->pos);
            get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
            break;
    }
}

/* The shuttle (MOBY_CLASS_SHUTTLE_1766), a small platform that carries the hero over the liquid. Stepping on starts
   it. After its first ride it also comes to the hero when they enter the cuboid at the other end, and turns round on
   the way when they changed their mind. advance_shuttle_along_path does the flight. On a visit after its mission is
   done it starts at the far end. */
void shuttle_1766_update(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    LevelPath *path = (LevelPath *)gaspar_paths[vars->path];
    Vec4 *position = (Vec4 *)&moby->pos;
    Vec4 step;
    Vec4 old_rot;
    s16 direction;
    s32 voice;

    /* The way it goes in this frame: minus the old place, and at the end plus the new one. */
    FastVecScale(&step, position, -1.0f);
    qcopy(&old_rot, &moby->rot);
    if (vars == 0) {
        return;
    }

    switch (moby->state) {
        case SHUTTLE_SETS_UP:
            moby->update_dist = 255;
            vars->yaw_offset = DEG(180);
            vars->voice = -1;
            vars->was_used = 0;
            vars->sway = 0.0f;
            if (vars->flies != 0) {
                LevelPath *path;
                AttachManipulator(moby, 0, &vars->rotor);
                path = (LevelPath *)gaspar_paths[vars->path];
                moby->state = SHUTTLE_WAITS;
                if (saved_mission_state[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                    vars->direction = SHUTTLE_BACK;
                    vars->point = path->count - 2;
                    qcopy(position, &path->points[path->count - 1]);
                } else {
                    vars->direction = SHUTTLE_FORWARD;
                    vars->point = 1;
                    qcopy(position, &path->points[0]);
                }
                moby->rot.z =
                    fast_atan2(path->points[vars->point].x - moby->pos.x, path->points[vars->point].y - moby->pos.y);
            }
            moby->rot.z = FastAddRots(moby->rot.z, DEG(180));
            break;
        case SHUTTLE_ARRIVED:
            vars->sway += (1.0f - vars->sway) * 0.01f;
            bob_moby(vars->sway * 0.14f, g_frame_time * DEG(30), moby, &vars->bob_phase, &vars->bob_height);
            wobble_moby(moby, &vars->tilt_phase, &vars->tilt_direction, vars->sway * DEG(5), g_frame_time * DEG(18),
                        g_frame_time * DEG(28));
            if (g_hero.ground_moby != moby) {
                moby->state = SHUTTLE_WAITS;
            }
            break;
        case SHUTTLE_WAITS:
            vars->sway += (1.0f - vars->sway) * 0.01f;
            bob_moby(vars->sway * 0.14f, g_frame_time * DEG(30), moby, &vars->bob_phase, &vars->bob_height);
            wobble_moby(moby, &vars->tilt_phase, &vars->tilt_direction, vars->sway * DEG(5), g_frame_time * DEG(18),
                        g_frame_time * DEG(28));
            /* The hero is at the end that it would fly to: it comes to them. */
            if (vars->was_used != 0) {
                if ((vars->direction > 0 && vars->end_cuboid != -1 &&
                     is_point_in_cuboid(&g_hero.motion.pos, vars->end_cuboid)) ||
                    (vars->direction < 0 && vars->start_cuboid != -1 &&
                     is_point_in_cuboid(&g_hero.motion.pos, vars->start_cuboid))) {
                    moby->state = SHUTTLE_FLIES;
                }
            }
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0) {
                vars->was_used = 1;
                moby->state = SHUTTLE_FLIES;
            }
            break;
        case SHUTTLE_FLIES:
            /* Not every moby looks for its voice in the same frame. */
            if ((gaspar_frame_count & 7) == (((s32)moby >> 8) & 7)) {
                /* BUG: an engine sound that has stopped starts again only if the slot is -1 too. */
                if (vars->voice == -1 || (!voice_is_playing(moby, vars->voice) && vars->voice == -1)) {
                    vars->voice = Moby_PlaySound(0, 4, moby);
                }
            }
            /* It turns round when the hero is at the end that it comes from, but not within 8 of an end. */
            if (vars->yaw_offset == 0.0f) {
                if (vars->direction < 0 && vars->end_cuboid != -1 &&
                    is_point_in_cuboid(&g_hero.motion.pos, vars->end_cuboid)) {
                    if (vec_distance_xy(&moby->pos, &path->points[path->count - 1]) > 8.0f &&
                        vec_distance_xy(&moby->pos, &path->points[0]) > 8.0f) {
                        vars->direction = SHUTTLE_FORWARD;
                        vars->yaw_offset = DEG(180);
                    }
                } else if (vars->direction > 0 && vars->start_cuboid != -1 &&
                           is_point_in_cuboid(&g_hero.motion.pos, vars->start_cuboid) &&
                           vec_distance_xy(&moby->pos, &path->points[path->count - 1]) > 8.0f &&
                           vec_distance_xy(&moby->pos, &path->points[0]) > 8.0f) {
                    vars->direction = SHUTTLE_BACK;
                    vars->yaw_offset = DEG(180);
                }
            }
            if (advance_shuttle_along_path(moby)) {
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
                vars->sway = 0.0f;
                vars->bob_height = 0.0f;
                moby->state = SHUTTLE_ARRIVED;
                vars->yaw_offset = DEG(180);
                direction = vars->direction;
                vars->direction = -direction;
                if ((s16)-direction > 0) {
                    vars->point = 0;
                } else {
                    vars->point = path->count - 1;
                }
            }
            break;
    }
    FastVecAdd(&step, &step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
}
