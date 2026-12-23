/* Objects of level 05 (Rilgar): the electric gate, doors, the rising bridge, drain covers, lifts, taxis, the sea, the
   hoverboard race girl, Qwark's bouncer, the RYNO salesman and the Helpdesk hints. See docs/game/rilgar.md.
   Starts at 0x0030EB68 (was vendor_0030EB68.c).

   In this file, in order:
     Water tiles: find_rilgar_water_tile_neighbors
     Electric gate: electric_gate_update
     Fog zone: fog_zone_update
     Sliding door: sliding_door_update
     Drain cover: drain_cover_update
     Grating on a pipe: pipe_mounted_grating_update
     Rising bridge: rising_bridge_update
     Spray pipe: spray_pipe_update
     Lift with a button in its floor: elevator_with_button_update
     Sea: draw_ocean_grid_outside_clip_volumes
     Latched door: latched_door_update
     Hoverboard race girl: update_hoverboard_girl_boobs_animation
     Qwark's bouncer: qwarks_bouncer_update
     Shady salesman: shady_salesman_update
     Shark water: shark_water_update
     Television: television_update
     Taxi: taxi_update_l05
     Qwark's trailer: qwarks_trailer_update
     Helpdesk hints: help_hints_update_l05
     Sparks of the Infobot: infobot_sparks_update_l05 */
#include "common.h"
#include "callees.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/level.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "pvars/floor_button.h"
#include "pvars/flying_piece.h"
#include "pvars/taxi.h"
#include "pvars/hoverboard.h"
#include "structs/checkpoint.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/trigger_switches_and_hoverboard.h"
#include "asm_functions/shared_levels.h"
#include "data/level_05.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/helicopter_gunship_and_spawners.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "game/system/memcard.h"
#include "game/render/partupd.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/shot_tracking.h"
#include "overlays/shared/moby_context_table.h"
#include "overlays/l05_rilgar/velocity_particles.h"
#include "structs/pad.h"
#include "enums/cheat.h"
#include "structs/hit_message.h"
#include "structs/moby_anim.h"
#include "structs/map.h"
#include "structs/joint_turn.h"
#include "structs/dialog.h"
#include "structs/cutscene.h"
#include "structs/path.h"
#include "structs/moby_ride.h"
#include "structs/cuboid.h"
#include "structs/world_quad.h"
#include "structs/water_pool.h"
#include "structs/usage_stats.h"
#include "enums/special_item.h"
#include "enums/help_record.h"
extern Hero g_hero;
extern char pad0_pressed[];
extern char global_map_points[];
extern unsigned char saved_mission_state[][16];

/* KEPT: sizeof(VoicePoolRow) as an int; with the unsigned sizeof the code is different. */
#define VOICE_ROW_SIZE 112

/* Vars of the electric gate. All gates share one humming voice. */
struct ElectricGateVars {
    s32 trigger; /* 0x00: number of the floor button that turns it off, -1 none */
    int *voice_slot; /* 0x04: shared by the gates; -1 until the first hum */
};

/* Fog zone: the level fog setting inside and outside the zone and the tint colours. */
struct FogZoneVars {
    f32 out_near; /* 0x00: fog set when leaving */
    f32 out_near_intensity; /* 0x04 */
    f32 out_far; /* 0x08 */
    f32 out_far_intensity; /* 0x0C */
    f32 in_near; /* 0x10: fog set when entering (stored as int 0) */
    f32 in_near_intensity; /* 0x14 */
    f32 in_far; /* 0x18 */
    f32 in_far_intensity; /* 0x1C */
    u8 out_red; /* 0x20 */
    u8 out_green; /* 0x21 */
    u8 out_blue; /* 0x22 */
    u8 in_red; /* 0x23 */
    u8 in_green; /* 0x24 */
    u8 in_blue; /* 0x25 */
    u8 pad_26[2];
    s32 volume_out; /* 0x28: volume that brings the outside fog back */
    s32 volume_in; /* 0x2C: volume that sets the inside fog */
    s32 tint_a; /* 0x30: tint of the level, at one side of tint_volume */
    s32 tint_b; /* 0x34: tint at the other side */
    s32 tint_volume; /* 0x38: volume (cuboid) that blends the tint */
};

/* Vars of one leaf of a sliding door. */
struct SlidingDoorVars {
    Vec4A velocity; /* 0x00: z is also the speed it sinks with */
    s32 cuboid; /* 0x10: cuboid in the middle of the door */
    s32 trigger; /* 0x14: number of the floor button that opens it */
    f32 distance; /* 0x18: from the middle of the door to that of the shut leaf */
    s32 mirrored; /* 0x1C: the leaf on the other side */
};

/* Vars of the drain cover. */
struct DrainCoverVars {
    u8 pad_00[32];
    MobyRide ride; /* 0x20 */
    f32 velocity[4]; /* 0x60 */
    f32 home[4]; /* 0x70: where it rests; the last one is how far above it now hovers */
    f32 rise_height; /* 0x80 */
    f32 hover_height; /* 0x84 */
    f32 hover_frames; /* 0x88: at 60 in a second */
    s32 timer; /* 0x8C */
    f32 tilt_x_vel; /* 0x90 */
    f32 tilt_y_vel; /* 0x94 */
    f32 wobble_x; /* 0x98: angles of the two wobbles */
    f32 wobble_y; /* 0x9C */
    f32 wobble_x_step; /* 0xA0: in each frame */
    f32 wobble_y_step; /* 0xA4 */
    s32 sound; /* 0xA8: its voice */
    Moby *marker; /* 0xAC: a hidden moby that goes with it; its use is not known */
};

extern PoolTile l05_water_grids[];

/* ---- Water tiles ---- */

/* Finds the neighbours of water `tile` among the 48 tiles, which are 16 apart. */
void find_rilgar_water_tile_neighbors(int tile) {
    int i;
    PoolTile *tiles = l05_water_grids;
    for (i = 0; i < 48; i++) {
        if (tile != i) {
            PoolTile *self = &tiles[tile];
            float x = self->x - tiles[i].x;
            float y = self->y - tiles[i].y;
            if (absolute_float(x) < 0.1f) {
                if (absolute_float(y - 16.0f) < 0.1f) {
                    self->neighbor[POOL_ROW_BEFORE] = i;
                }
                if (absolute_float(y + 16.0f) < 0.1f) {
                    self->neighbor[POOL_ROW_AFTER] = i;
                }
            } else if (absolute_float(y) < 0.1f) {
                if (absolute_float(x - 16.0f) < 0.1f) {
                    self->neighbor[POOL_COLUMN_BEFORE] = i;
                }
                if (absolute_float(x + 16.0f) < 0.1f) {
                    self->neighbor[POOL_COLUMN_AFTER] = i;
                }
            } else {
                /* BUG: the inner tests look at x again where y is meant, and the signs of the two outer ones are
                   swapped (the copies of levels 7, 11, 12 and 13 have it right). So every tile of the column before
                   is taken for POOL_CORNER_ROW_BEFORE, every one of the column after for POOL_CORNER_COLUMN_BEFORE,
                   and the two others are never set. */
                if (absolute_float(x - 16.0f) < 0.1f) {
                    if (absolute_float(x - 16.0f) < 0.1f) {
                        self->neighbor[POOL_CORNER_ROW_BEFORE] = i;
                    }
                    if (absolute_float(x + 16.0f) < 0.1f) {
                        self->neighbor[POOL_CORNER_AFTER] = i;
                    }
                } else if (absolute_float(x + 16.0f) < 0.1f) {
                    if (absolute_float(x - 16.0f) < 0.1f) {
                        self->neighbor[POOL_CORNER_BEFORE] = i;
                    }
                    if (absolute_float(x + 16.0f) < 0.1f) {
                        self->neighbor[POOL_CORNER_COLUMN_BEFORE] = i;
                    }
                }
            }
        }
    }
}

/* ---- Electric gate ---- */

extern void draw_electric_gate_beams(Moby *);

extern char hero_globals_base[];
extern int electric_gate_beam_callback_frame_gp SDATA(electric_gate_beam_callback_frame_gp);
extern int rilgar_frame_count MACRO_ADDR;
/* KEPT: as another type here. */
extern unsigned char *rilgar_mobys_r __asm__("D_L05_00160098") MACRO_ADDR;

enum ElectricGateState { ELECTRIC_GATE_SETS_UP = 0, ELECTRIC_GATE_ON = 1, ELECTRIC_GATE_OFF = 2 };

/* Electric gate: hums and draws its beams until its floor button is pressed, then lets the hero through. */
void electric_gate_update(Moby *m) {
    struct ElectricGateVars *data = (struct ElectricGateVars *)m->pvars;
    int state = m->state;
    char *base;
    char *tab;
    char *pos;
    char *q;
    Moby *owner;
    float d;
    int idx;
    switch (state) {
        case ELECTRIC_GATE_SETS_UP:
            m->flags |= MOBY_HIDDEN;
            m->state = ELECTRIC_GATE_ON;
            m->visible = 0;
            *data->voice_slot = -1;
            break;
        case ELECTRIC_GATE_ON:
            /* The first gate of a frame draws for its group. All gates of the level are in one (measured). */
            if (electric_gate_beam_callback_frame_gp != rilgar_frame_count) {
                electric_gate_beam_callback_frame_gp = rilgar_frame_count;
                AddDrawCallback(draw_electric_gate_beams, m);
            }
            /* The gate nearest to the camera takes over the hum. */
            pos = &m->pos;
            tab = rilgar_camera_pos;
            if (fast_vec_dist(pos, tab) < 64.0f) {
                idx = *data->voice_slot;
                if (idx >= 0) {
                    base = VIA_BASE(voice_pool);
                    owner = ((VoicePoolRow *)(base + idx * VOICE_ROW_SIZE))->owner;
                    if (owner != 0) {
                        if (owner->oclass == MOBY_CLASS_ELECTRIC_GATE) {
                            if (owner != m) {
                                if (owner->state == state) {
                                    d = fast_vec_dist(pos, tab);
                                    if (!(d < fast_vec_dist(&owner->pos, tab))) {
                                        goto after;
                                    }
                                }
                                q = &((VoicePoolRow *)base)->position;
                                ((VoicePoolRow *)(base + *data->voice_slot * VOICE_ROW_SIZE))->owner = m;
                                qcopy(*data->voice_slot * VOICE_ROW_SIZE + q, pos);
                            }
                            goto after;
                        }
                    }
                }
                *data->voice_slot = Moby_PlaySound(0, 4, m);
            }
        after:
            if (data->trigger >= 0) {
                if (((Moby *)rilgar_mobys_r)[data->trigger].command != 0) {
                    Moby_PlaySound(1, 0, m);
                    m->collision = 0;
                    m->state = ELECTRIC_GATE_OFF;
                }
            }
            break;
        case ELECTRIC_GATE_OFF:
            if ((int)m->collision != 0) {
                m->collision = 0;
            }
            break;
    }
}
typedef int qw128 __attribute__((mode(TI)));
extern short *rilgar_moby_groups[];
extern char l05_electric_gate_inner_beam_base_positions[];
extern char l05_electric_gate_outer_beam_base_positions[];
extern char electric_gate_quad_uvs[];
extern int l05_electric_gate_outer_color_blend_start SDATA(l05_electric_gate_outer_color_blend_start);
extern int l05_electric_gate_outer_color_blend_end SDATA(l05_electric_gate_outer_color_blend_end);
extern int l05_electric_gate_inner_color_blend_start SDATA(l05_electric_gate_inner_color_blend_start);
extern int l05_electric_gate_inner_color_blend_end SDATA(l05_electric_gate_inner_color_blend_end);
extern int l05_electric_gate_blend_minuend_selector SDATA(l05_electric_gate_blend_minuend_selector);
extern int l05_electric_gate_blend_subtrahend_selector SDATA(l05_electric_gate_blend_subtrahend_selector);
extern int l05_electric_gate_blend_alpha_factor_selector SDATA(l05_electric_gate_blend_alpha_factor_selector);
extern int l05_electric_gate_blend_addend_selector SDATA(l05_electric_gate_blend_addend_selector);
extern int l05_electric_gate_beam_effect_texture_index SDATA(l05_electric_gate_beam_effect_texture_index);

/* Draws the beams of every gate of the group that is on: five, one above the other, each in two layers, with a colour
   that pulses 72 degrees apart. */
void draw_electric_gate_beams(Moby *gate) {
    CornerQuad quads[2][5];
    f32 matrix[4][4];
    int tex, i, j, k, n, nx, nj, r1, r2, off;
    float ang, t;
    unsigned short *p;
    unsigned short *nxt;
    short cur;

    ang = IntToFloat(rilgar_frame_count & 0x3F) / 63.0f * 6.28318f;
    i = 0;
    do {
        nx = i + 1;
        t = (FastSin(ang) + 1.0f) * 0.5f;
        r1 = FastTweenColor(l05_electric_gate_outer_color_blend_start, l05_electric_gate_outer_color_blend_end, t);
        r2 = FastTweenColor(l05_electric_gate_inner_color_blend_start, l05_electric_gate_inner_color_blend_end, t);
        ang = FastAddRots(ang, DEG(72));
        j = 0;
        do {
            tex = GetEffectTex(l05_electric_gate_beam_effect_texture_index);
            nj = j + 1;
            quads[j][i].alpha = (s64)l05_electric_gate_blend_minuend_selector |
                                ((s64)l05_electric_gate_blend_subtrahend_selector << 2) |
                                ((s64)l05_electric_gate_blend_alpha_factor_selector << 4) |
                                ((s64)l05_electric_gate_blend_addend_selector << 6) | 0x8000000000LL;
            quads[j][i].tex0 = tex;
            quads[j][i].tex1 = 0xFF9000000260LL;
            quads[j][i].clamp = 0;
            for (n = 0; n < 4; n++) {
                quads[j][i].uv[n][0] = ((float (*)[2])electric_gate_quad_uvs)[n][0];
                quads[j][i].uv[n][1] = ((float (*)[2])electric_gate_quad_uvs)[n][1];
                if (j != 0) {
                    quads[j][i].color[n] = r1;
                    {
                        QuadCorner *src = &((QuadCorner *)l05_electric_gate_outer_beam_base_positions)[n];
                        qcopy(&quads[j][i].corner[n], src);
                    }
                    quads[j][i].corner[n].f[2] += (float)(i + 1);
                } else {
                    quads[0][i].color[n] = r2;
                    {
                        QuadCorner *src = &((QuadCorner *)l05_electric_gate_inner_beam_base_positions)[n];
                        qcopy(&quads[0][i].corner[n], src);
                    }
                    quads[0][i].corner[n].f[2] += (float)(i + 1);
                }
            }
            j = nj;
        } while (j < 2);
        i = nx;
    } while (i < 5);

    p = (unsigned short *)rilgar_moby_groups[gate->group];
    do {
        Moby *other;
        off = (*p & 0x7FFF) << 8;
        other = (Moby *)(off + (int)rilgar_mobys_r);
        nxt = p + 1;
        if (other->oclass == MOBY_CLASS_ELECTRIC_GATE && other->state == ELECTRIC_GATE_ON) {
            copy_matrix_rotation(matrix, &other->rot_row0);
            qcopy(matrix[3], &((Moby *)(off + (int)rilgar_mobys_r))->pos);
            matrix[3][3] = 1.0f;
            for (k = 0; k < 5; k++) {
                draw_world_quad(&quads[0][k], matrix, 0);
                draw_world_quad(&quads[1][k], matrix, 0);
            }
        }
        cur = *(short *)p;
        p = nxt;
    } while (cur >= 0);
}

/* ---- Fog zone ---- */

extern unsigned char rilgar_fog_color_red[] MACRO_ADDR;
extern unsigned char rilgar_fog_color_green[] MACRO_ADDR;
extern unsigned char rilgar_fog_color_blue[] MACRO_ADDR;
extern float rilgar_fog_near_distance MACRO_ADDR;
extern float rilgar_fog_far_distance MACRO_ADDR;
extern float rilgar_fog_near_intensity MACRO_ADDR;
extern float rilgar_fog_far_intensity MACRO_ADDR;
extern unsigned char rilgar_underwater_screen_tint_r[] MACRO_ADDR;
extern unsigned char rilgar_underwater_screen_tint_g[] MACRO_ADDR;
extern unsigned char rilgar_underwater_screen_tint_b[] MACRO_ADDR;
extern unsigned char rilgar_underwater_screen_tint_a[] MACRO_ADDR;
extern LevelCuboid *rilgar_cuboids MACRO_ADDR;

enum FogZoneState { FOG_ZONE_SETS_UP = 0, FOG_ZONE_HERO_OUTSIDE = 1, FOG_ZONE_HERO_INSIDE = 2 };

/* Fog zone: gives the sewer its own fog, and blends the tint across a third volume. */
void fog_zone_update(Moby *m) {
    struct FogZoneVars *d = (struct FogZoneVars *)m->pvars;
    float v[4];
    float w[4];
    char *hero_pos = &g_hero.motion.pos;
    if (is_point_in_cuboid(hero_pos, d->volume_out)) {
        g_hero.water_surface_z = 500.0f; /* far above them; why is not known */
    }
    switch (m->state) {
        case FOG_ZONE_SETS_UP:
            d->out_red = rilgar_fog_color_red[0];
            d->out_green = rilgar_fog_color_green[0];
            d->out_blue = rilgar_fog_color_blue[0];
            {
                float f0 = rilgar_fog_near_distance;
                float f1 = rilgar_fog_far_distance;
                float f2 = rilgar_fog_near_intensity;
                float f3 = rilgar_fog_far_intensity;
                d->out_near = f0;
                d->out_far = f1;
                d->out_near_intensity = f2;
                d->out_far_intensity = f3;
            }
            d->in_red = 73;
            d->in_green = 83;
            d->in_blue = 12;
            d->in_far = 33792.0f;
            d->in_near_intensity = 255.0f;
            *(int *)&d->in_near = 0;
            *(int *)&d->in_far_intensity = 0;
            {
                int c = rilgar_underwater_screen_tint_r[0] + (rilgar_underwater_screen_tint_g[0] << 8) +
                        (rilgar_underwater_screen_tint_b[0] << 16) + (rilgar_underwater_screen_tint_a[0] << 24);
                d->tint_b = 0x40408070; /* alpha, blue, green, red */
                d->tint_a = c;
            }
            m->state = FOG_ZONE_HERO_OUTSIDE;
            break;
        case FOG_ZONE_HERO_OUTSIDE:
            if (is_point_in_cuboid(&g_hero.motion.pos, d->volume_in)) {
                rilgar_fog_color_red[0] = *(char *)&d->in_red;
                rilgar_fog_color_green[0] = *(char *)&d->in_green;
                rilgar_fog_color_blue[0] = *(char *)&d->in_blue;
                {
                    float f0 = d->in_near;
                    float f1 = d->in_far;
                    float f2 = d->in_near_intensity;
                    float f3 = d->in_far_intensity;
                    rilgar_fog_near_distance = f0;
                    rilgar_fog_far_distance = f1;
                    rilgar_fog_near_intensity = f2;
                    rilgar_fog_far_intensity = f3;
                }
                m->state = FOG_ZONE_HERO_INSIDE;
            }
            break;
        case FOG_ZONE_HERO_INSIDE:
            if (is_point_in_cuboid(&g_hero.motion.pos, d->volume_out)) {
                rilgar_fog_color_red[0] = *(char *)&d->out_red;
                rilgar_fog_color_green[0] = *(char *)&d->out_green;
                rilgar_fog_color_blue[0] = *(char *)&d->out_blue;
                {
                    float f0 = d->out_near;
                    float f1 = d->out_far;
                    float f2 = d->out_near_intensity;
                    float f3 = d->out_far_intensity;
                    rilgar_fog_near_distance = f0;
                    rilgar_fog_far_distance = f1;
                    rilgar_fog_near_intensity = f2;
                    rilgar_fog_far_intensity = f3;
                }
                m->state = FOG_ZONE_HERO_OUTSIDE;
            }
            break;
    }
    hero_pos = &g_hero.motion.pos;
    if (is_point_in_cuboid(hero_pos, d->tint_volume)) {
        int c;
        FastVecSub(v, hero_pos, &((LevelCuboid *)rilgar_cuboids)[d->tint_volume].pos);
        v[3] = 0.0f;
        transform_vector_by_basis(w, v, ((LevelCuboid *)rilgar_cuboids)[d->tint_volume].inverse);
        c = FastTweenColor(d->tint_a, d->tint_b, (w[0] + 1.0f) * 0.5f);
        rilgar_underwater_screen_tint_g[0] = c >> 8;
        rilgar_underwater_screen_tint_b[0] = c >> 16;
        rilgar_underwater_screen_tint_r[0] = c;
        rilgar_underwater_screen_tint_a[0] = c >> 24;
    }
}

/* ---- Sliding door ---- */

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;

/* KEPT: the arguments in another order. */
extern float ApproachWithVelocity_v(float, float, float, float, float *, float *) __asm__("func_00214D88");

enum SlidingDoorState {
    SLIDING_DOOR_SETS_UP = 0,
    SLIDING_DOOR_SHUT = 1,
    SLIDING_DOOR_SLIDES = 2,
    SLIDING_DOOR_SINKS = 3,
    SLIDING_DOOR_OPEN = 4
};

/* Leaf of a sliding door: waits for its floor button, slides aside, then sinks into the ground.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l05/gameplay/entities/0030d6a0.c, FUN_L05_0030e508. */
void sliding_door_update(Moby *moby) {
    struct SlidingDoorVars *data = (struct SlidingDoorVars *)moby->pvars;
    float v[4];
    float pos;
    float speed;
    LevelCuboid *door;
    float len;
    float reach;

    switch (moby->state) {
        case SLIDING_DOOR_SETS_UP: {
            LevelCuboid *middle;

            middle = (LevelCuboid *)((int)rilgar_cuboids + (data->cuboid << 7));
            qcopy(&moby->pos, &middle->pos);
            moby->rot.z = middle->rot.f[2];
            vec_scale_to_length(v, &middle->axis[1], data->distance);
            if (data->mirrored != 0) {
                FastVecScale(v, v, -1.0f);
                moby->flags |= MOBY_MIRRORED;
            }
            FastVecAdd(&moby->pos, &moby->pos, v);
            moby->state = SLIDING_DOOR_SHUT;
            break;
        }
        case SLIDING_DOOR_SHUT:
            if (((Moby *)rilgar_mobys_r)[data->trigger].command != 0) {
                Moby_PlaySound(0, 0, moby);
                moby->state = SLIDING_DOOR_SLIDES;
                clear_vector(&data->velocity);
            }
            break;
        case SLIDING_DOOR_SLIDES:
            door = (LevelCuboid *)((int)rilgar_cuboids + (data->cuboid << 7));
            reach = data->distance * 3.0f;
            pos = 0.0f;
            vec_scale_to_length(v, &door->axis[1], reach);
            if (data->mirrored != 0) {
                FastVecScale(v, v, -1.0f);
            }
            FastVecAdd(v, &door->pos, v);
            FastVecSub(v, v, &moby->pos);
            len = FastVecLength(v);
            speed = FastVecLength(&data->velocity);
            ApproachWithVelocity_v(len, g_frame_time_sq * 20.0f, g_frame_time_sq * 30.0f, g_frame_time * 10.0f, &pos,
                                   &speed);
            vec_scale_to_length(&data->velocity, v, speed);
            FastVecAdd(&moby->pos, &moby->pos, &data->velocity);
            if (FastVecLength(v) < 0.01f) {
                moby->state = SLIDING_DOOR_SINKS;
            }
            break;
        case SLIDING_DOOR_SINKS:
            door = (LevelCuboid *)(int)rilgar_cuboids;
            door += data->cuboid;
            ApproachWithVelocity_v(door->pos.f[2] - 5.9f, g_frame_time_sq * 20.0f, g_frame_time_sq * 40.0f,
                                   g_frame_time * 10.0f, &moby->pos.z, &data->velocity.z);
            if (moby->pos.z < door->pos.f[2] - 5.9f) {
                moby->state = SLIDING_DOOR_OPEN;
            }
            break;
    }
}

/* ---- Drain cover ---- */

extern void update_drain_cover_tilt(char *moby, float turn_scale, float speed_scale);
extern void emit_drain_cover_particles(char *cover, float bottom, float top);

extern int truncate_float_to_s32(float);

extern int rilgar_game_mode MACRO_ADDR;
extern float l05_drain_cover_gravity SDATA(l05_drain_cover_gravity);
extern float l05_drain_cover_hover_acceleration SDATA(l05_drain_cover_hover_acceleration);
extern int drain_cover_spray_life SDATA(drain_cover_spray_life);
extern float drain_cover_air_wobble SDATA(drain_cover_air_wobble);
extern float l05_drain_cover_pre_rise_particle_height_span SDATA(l05_drain_cover_pre_rise_particle_height_span);
extern float l05_drain_cover_pre_rise_particle_radial_speed_lower_bound
    SDATA(l05_drain_cover_pre_rise_particle_radial_speed_lower_bound);
extern float l05_drain_cover_pre_rise_particle_radial_speed_upper_bound
    SDATA(l05_drain_cover_pre_rise_particle_radial_speed_upper_bound);
extern int drain_cover_burst_start_color SDATA(drain_cover_burst_start_color);
extern int drain_cover_burst_end_color SDATA(drain_cover_burst_end_color);
extern float l05_drain_cover_pre_rise_particle_vertical_speed_upper_bound
    SDATA(l05_drain_cover_pre_rise_particle_vertical_speed_upper_bound);
extern float drain_cover_hit_radius SDATA(drain_cover_hit_radius);

enum DrainCoverState {
    DRAIN_COVER_SETS_UP = 0,
    DRAIN_COVER_RESTS = 1,
    DRAIN_COVER_RISES = 2,
    DRAIN_COVER_HOVERS = 3,
    DRAIN_COVER_FALLS = 4
};

/* Drain cover: when the hero is near, water throws it up. It hovers as a platform for a while and falls back. */
void drain_cover_update(Moby *moby) {
    struct DrainCoverVars *d = (struct DrainCoverVars *)moby->pvars;
    float old_pos[4];
    float old_rot[4];
    float step[4];
    float push[4];
    float second[4];
    float place[4];
    int in_ticks, mid_ticks, out_ticks, color_a, color_b;
    int i;
    int slot;
    VoicePoolRow *voice;
    Hero *hero;
    Moby *marker;
    float least;
    float angle;

    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    if (moby->state >= DRAIN_COVER_RISES) {
        if (voice_is_playing(moby, d->sound) == 0) {
            d->sound = Moby_PlaySound(0, 4, moby);
        }
    } else if (voice_is_playing(moby, d->sound) != 0) {
        slot = d->sound;
        if (slot != -1) {
            voice = (VoicePoolRow *)(VIA_BASE(voice_pool) + slot * VOICE_ROW_SIZE);
            if (voice->owner == moby && voice->state != VOICE_FREE) {
                Sound_StopSlot(slot);
            }
        }
        d->sound = -1;
    }
    switch (moby->state) {
        case DRAIN_COVER_SETS_UP:
            moby->state = DRAIN_COVER_RESTS;
            d->timer = scale_ticks(120);
            d->sound = 255;
            qcopy(d->home, &moby->pos);
            d->wobble_x = random_angle_radians();
            d->wobble_y = random_angle_radians();
            d->wobble_x_step = randf_sym(70.0f, 120.0f) * DEG_TO_RAD * g_frame_time;
            d->wobble_y_step = randf_sym(70.0f, 120.0f) * DEG_TO_RAD * g_frame_time;
            least = d->hover_height + 1.0f;
            if (d->rise_height <= least) {
                d->rise_height = least;
            }
            break;
        case DRAIN_COVER_RESTS:
            update_drain_cover_tilt((char *)moby, 0.0f, 8.0f);
            if (rilgar_game_mode == GAME_MODE_PLAY && vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 24.0f &&
                fast_dec_timer(&d->timer) != 0) {
                moby->state = DRAIN_COVER_RISES;
                clear_vector(d->velocity);
                d->velocity[2] = square_root(d->rise_height * 2.0f * (l05_drain_cover_gravity * g_frame_time_sq));
            } else if ((float)d->timer < (float)scale_ticks(drain_cover_spray_life) * 0.5f) {
                emit_drain_cover_particles((char *)moby, d->home[2],
                                           l05_drain_cover_pre_rise_particle_height_span + d->home[2]);
                emit_drain_cover_particles((char *)moby, d->home[2],
                                           l05_drain_cover_pre_rise_particle_height_span + d->home[2]);
                if ((float)d->timer < (float)scale_ticks(drain_cover_spray_life) * 0.2f) {
                    color_a = drain_cover_burst_start_color;
                    color_b = drain_cover_burst_end_color;
                    in_ticks = truncate_float_to_s32(scale_frames(random_float_between(10.0f, 20.0f)));
                    mid_ticks = truncate_float_to_s32(scale_frames(random_float_between(10.0f, 20.0f)));
                    out_ticks = truncate_float_to_s32(scale_frames(random_float_between(10.0f, 40.0f)));
                    for (i = 0; i < 20; i++) {
                        angle = random_angle_radians();
                        place[0] = FastCos(angle) * 0.75f;
                        place[1] = FastSin(angle) * 0.75f;
                        place[2] = 0.0f;
                        vec_scale_to_length(
                            push, place,
                            random_float_between(l05_drain_cover_pre_rise_particle_radial_speed_lower_bound,
                                                 l05_drain_cover_pre_rise_particle_radial_speed_upper_bound) *
                                g_frame_time);
                        push[2] =
                            random_float_between(0.0f, l05_drain_cover_pre_rise_particle_vertical_speed_upper_bound) *
                            g_frame_time;
                        vec_set_length_xy(second, push, 0.0f);
                        FastVecAdd(place, &moby->pos, place);
                        place[2] = random_float_between(moby->pos.z - 0.25f, moby->pos.z + 0.5f);
                        push[3] = second[3] = random_float_between(0.5f, 1.0f);
                        PartType02Spawn(place, push, second, color_a, color_b, in_ticks, mid_ticks, out_ticks, 48);
                    }
                }
            }
            break;
        case DRAIN_COVER_RISES:
            if ((rilgar_frame_count & 3) == 0) {
                MobySphereHitDirectional((int)moby, 1.0f, &moby->pos, HIT_FROM_MOBY, 2.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
            }
            emit_drain_cover_particles((char *)moby, d->home[2],
                                       d->velocity[2] * (float)scale_ticks(drain_cover_spray_life) * 0.5f +
                                           moby->pos.z);
            update_drain_cover_tilt((char *)moby, drain_cover_air_wobble, 1.0f);
            FastVecAdd(&moby->pos, &moby->pos, d->velocity);
            d->velocity[2] = d->velocity[2] - l05_drain_cover_gravity * g_frame_time_sq;
            if (d->velocity[2] <= 0.0f) {
                moby->state = DRAIN_COVER_HOVERS;
                d->home[3] = d->hover_height - 0.5f;
                d->timer = truncate_float_to_s32(scale_frames(d->hover_frames));
            }
            break;
        case DRAIN_COVER_HOVERS:
            emit_drain_cover_particles((char *)moby, d->home[2], moby->pos.z);
            update_drain_cover_tilt((char *)moby, drain_cover_air_wobble, 1.0f);
            ApproachWithVelocity_v(d->home[2] + d->home[3], l05_drain_cover_hover_acceleration * g_frame_time_sq,
                                   l05_drain_cover_hover_acceleration * g_frame_time_sq, g_frame_time * 20.0f,
                                   &moby->pos.z, &d->velocity[2]);
            if (d->velocity[2] == 0.0f) {
                if (d->home[3] > d->hover_height) {
                    d->home[3] = d->hover_height - 0.5f;
                } else {
                    d->home[3] = d->hover_height + 0.5f;
                }
            }
            if (fast_dec_timer(&d->timer) != 0) {
                moby->state = DRAIN_COVER_FALLS;
            }
            break;
        case DRAIN_COVER_FALLS:
            emit_drain_cover_particles((char *)moby, d->home[2],
                                       d->velocity[2] * (float)scale_ticks(drain_cover_spray_life) + moby->pos.z);
            update_drain_cover_tilt((char *)moby, d->home[2] + 1.0f < moby->pos.z ? drain_cover_air_wobble : 0.0f,
                                    d->home[2] + 1.0f < moby->pos.z ? 1.0f : 10.0f);
            FastVecAdd(&moby->pos, &moby->pos, d->velocity);
            d->velocity[2] = d->velocity[2] - l05_drain_cover_gravity * g_frame_time_sq;
            if (moby->pos.z < d->home[2]) {
                Moby_PlaySound(1, 0, moby);
                moby->state = DRAIN_COVER_RESTS;
                d->timer = scale_ticks(120);
                qcopy(&moby->pos, d->home);
                d->wobble_x = random_angle_radians();
                d->wobble_y = random_angle_radians();
                d->wobble_x_step = randf_sym(70.0f, 120.0f) * DEG_TO_RAD * g_frame_time;
                d->wobble_y_step = randf_sym(70.0f, 120.0f) * DEG_TO_RAD * g_frame_time;
            }
            break;
    }
    /* It hits a hero who stands under it. */
    hero = &g_hero;
    if (moby->pos.z - 2.0f > hero->motion.pos.f[2] &&
        vec_distance_xy(&moby->pos, hero->motion.pos.f) < drain_cover_hit_radius) {
        push[0] = FastCos(fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y)) * 0.2f;
        push[1] = FastSin(fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y)) * 0.2f;
        push[2] = 0.0f;
        qcopy(second, hero->motion.pos.f);
        second[2] += 0.75f;
        PostHitMessage(hero->moby, (int)moby, HIT_HURTS_HERO, second, push, push[2]);
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&d->ride, step, old_rot, &moby->rot);
    if (d->marker == 0) {
        d->marker = CreateMoby(904); /* what it is, is not known */
        if (d->marker != 0) {
            d->marker->update_dist = 0;
            d->marker->flags |= MOBY_HIDDEN;
            d->marker->draw_dist = 0;
            d->marker->visible = 0;
            marker = d->marker;
            qcopy(&marker->pos, &moby->pos);
            moby_build_matrix(marker);
        }
    } else {
        marker = d->marker;
        qcopy(&marker->pos, &moby->pos);
        moby_build_matrix(marker);
    }
}

extern float drain_cover_particle_height_span_per_particle_gp SDATA(drain_cover_particle_height_span_per_particle_gp);
extern float drain_cover_spray_size_min_gp SDATA(drain_cover_spray_size_min_gp);
extern float drain_cover_spray_size_max_gp SDATA(drain_cover_spray_size_max_gp);
extern int drain_cover_spray_spin_range_gp SDATA(drain_cover_spray_spin_range_gp);
extern float drain_cover_particle_vertical_speed_gp SDATA(drain_cover_particle_vertical_speed_gp);
extern int drain_cover_particle_color_gp SDATA(drain_cover_particle_color_gp);
extern float drain_cover_particle_spawn_radius_upper_bound_gp SDATA(drain_cover_particle_spawn_radius_upper_bound_gp);

/* Sprays water in a column between the heights bottom and top. */
void emit_drain_cover_particles(char *cover, float bottom, float top) {
    float velocity[4];
    float place[4];
    float ground, radius, angle, other_z, size;
    int i, j, life, spin, color;
    clear_vector(velocity);
    velocity[2] = drain_cover_particle_vertical_speed_gp * g_frame_time;
    ground = velocity[2] * 0.75f * IntToFloat(drain_cover_spray_life);
    j = 0;
    for (i = j; (float)i < (top - bottom) / drain_cover_particle_height_span_per_particle_gp; i++) {
        float fi = (float)j;
        radius = random_float_between(fi, drain_cover_particle_spawn_radius_upper_bound_gp);
        angle = random_angle_radians();
        place[0] = FastCos(angle) * radius;
        place[1] = FastSin(angle) * radius;
        place[2] = fi;
        FastVecAdd(place, cover + 16, place);
        place[2] = random_float_between(bottom, top) - ground;
        other_z = random_float_between((bottom + top) * 0.5f, top) - ground;
        if (other_z < place[2]) {
            place[2] = other_z;
        }
        size = random_float_between(drain_cover_spray_size_min_gp, drain_cover_spray_size_max_gp);
        life = scale_ticks(drain_cover_spray_life);
        spin = truncate_float_to_s32(randf_sym(fi, (float)drain_cover_spray_spin_range_gp));
        color = drain_cover_particle_color_gp;
        spawn_tumbling_particle(size, place, velocity, life, spin, color);
    }
}

extern float drain_cover_wobble_amount SDATA(drain_cover_wobble_amount);
extern float drain_cover_tilt_accel SDATA(drain_cover_tilt_accel);
extern float drain_cover_tilt_decel SDATA(drain_cover_tilt_decel);
extern float drain_cover_tilt_max_speed SDATA(drain_cover_tilt_max_speed);

/* Tilts the cover towards the hero who stands on it, and makes it wobble. */
void update_drain_cover_tilt(char *moby, float turn_scale, float speed_scale) {
    Moby *m = (Moby *)moby;
    struct DrainCoverVars *data = (struct DrainCoverVars *)m->pvars;
    Hero *game = &g_hero;
    float offset[4];
    float vertical;
    float horizontal;
    float target0;
    float target1;
    float deg_to_rad;
    float dot0;

    if (game->ground_moby == m && game->air_frames.s == 0) {
        FastVecSub(offset, &game->motion.pos, &m->pos);
        dot0 = FastVecDot(offset, &m->rot_row0);
        vertical = -turn_scale * FastVecDot(offset, &m->rot_row1);
        horizontal = turn_scale * dot0;
    } else {
        horizontal = 0.0f;
        vertical = horizontal;
    }

    deg_to_rad = DEG(1);
    data->wobble_x = FastAddRots(data->wobble_x, data->wobble_x_step);
    data->wobble_y = FastAddRots(data->wobble_y, data->wobble_y_step);
    target0 = FastAddRots(vertical, FastSin(data->wobble_x) * turn_scale * drain_cover_wobble_amount);
    target1 = FastAddRots(horizontal, FastSin(data->wobble_y) * turn_scale * drain_cover_wobble_amount);

    SteerAngleWithVelocity(&m->rot.x, target0, &data->tilt_x_vel,
                           drain_cover_tilt_accel * speed_scale * deg_to_rad * g_frame_time_sq,
                           drain_cover_tilt_decel * speed_scale * deg_to_rad * g_frame_time_sq,
                           drain_cover_tilt_max_speed * deg_to_rad * g_frame_time);
    SteerAngleWithVelocity(&m->rot.y, target1, &data->tilt_y_vel,
                           drain_cover_tilt_accel * speed_scale * deg_to_rad * g_frame_time_sq,
                           drain_cover_tilt_decel * speed_scale * deg_to_rad * g_frame_time_sq,
                           drain_cover_tilt_max_speed * deg_to_rad * g_frame_time);
}

/* ---- Grating on a pipe ---- */

typedef u32 u128_align16 __attribute__((mode(TI), aligned(16)));

extern u8 *spawn_flare_particle(void *pos, s32 life, f32 size0, f32 size1, s32 color, s32 mode, s32 spin, void *vel,
                                f32 f2);
extern char rilgar_current_moby_states[];

/* Grating on a pipe: a hit breaks it into a hub and six pieces. Moby.command 1 is saved: it stays broken.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l05/gameplay/entities/0030d6a0.c, FUN_L05_0030f5c8. */
void pipe_mounted_grating_update(struct Moby *moby) {
    float vel[4];
    float spin_vel[4];
    float dir[4];
    float drift[4];
    float pos[4];
    struct Moby *piece;
    float angle;
    float life;
    float speed;
    int j, spin;
    if (MobyGetHitMessage(moby, HIT_FROM_HERO | HIT_HURTS_ENEMIES, 0) != 0) {
        piece = CreateMoby(MOBY_CLASS_PIPE_GRATING_HUB);
        if (piece != 0) {
            FlyingPieceVars *vars;
            piece->light = moby->light;
            piece->visible = 1;
            vars = (FlyingPieceVars *)piece->pvars;
            piece->draw_dist = 64;
            piece->update_dist = 64;
            qcopy(&piece->pos, &moby->pos);
            qcopy(&piece->rot, &moby->rot);
            speed = random_float_between(5.0f, 12.0f);
            FastVecScale(vel, &moby->rot_row0, -(speed * g_frame_time));
            clear_vector(spin_vel);
            launch_flying_piece(piece, moby, vel, spin_vel, scale_ticks(60));
            vars->radius = 512;
        }
        Moby_PlaySound(0, 0, piece);
        angle = 0.0f;
        {
            int i;
            for (i = 0; i < 6; i++) {
                angle = FastAddRots(angle, DEG(60));
                piece = CreateMoby(MOBY_CLASS_PIPE_GRATING_PIECE);
                if (piece != 0) {
                    FlyingPieceVars *vars = (FlyingPieceVars *)piece->pvars;
                    *(u128_align16 *)spin_vel = 0;
                    *(u128_align16 *)drift = 0;
                    spin_vel[2] = 0.75f;
                    drift[1] = FastSin(angle) * 1.4f;
                    drift[2] = FastCos(angle) * 1.4f;
                    *(u128_align16 *)dir = *(u128_align16 *)drift;
                    transform_vector_by_basis(dir, dir, &moby->rot_row0);
                    for (j = 0; j < 10; j++) {
                        float size;
                        random_vector(drift, g_frame_time * 1.5f, g_frame_time * 2.0f);
                        FastVecScale(pos, drift, 5.0f);
                        FastVecAdd(pos, pos, dir);
                        FastVecAdd(pos, pos, &moby->pos);
                        spin = random_integer_below(2);
                        if (spin == 0) {
                            spin--;
                        }
                        size = random_float_between(0.4f, 0.5f);
                        spawn_flare_particle(pos, scale_ticks(25), size * 0.2f, size, 0x7F207F7F, 0, spin, drift, 0.0f);
                        spin = -spin;
                        spawn_flare_particle(pos, scale_ticks(25), size * 0.14f, size * 0.7f, 0x7F7F7F7F, 1, spin,
                                             drift, 0.0f);
                    }
                    piece->light = moby->light;
                    piece->draw_dist = 64;
                    piece->visible = 1;
                    piece->update_dist = 64;
                    qcopy(&piece->pos, &moby->pos);
                    qcopy(&piece->rot, &moby->rot);
                    speed = random_float_between(0.0f, 24.0f);
                    life = random_float_between(60.0f, 120.0f);
                    FastVecScale(vel, &moby->rot_row0, -(speed * g_frame_time));
                    clear_vector(spin_vel);
                    launch_flying_piece(piece, moby, vel, spin_vel, truncate_float_to_s32(scale_frames(life)));
                    vars->radius = 512;
                    piece->rot.x = angle;
                    moby_build_matrix(piece);
                }
            }
        }
        moby->command = 1;
        save_moby_bytes(&moby->command, 1, moby, 1, rilgar_current_moby_states);
        DeleteMoby(moby);
    } else if (moby->command) {
        DeleteMoby(moby);
    }
}

/* ---- Rising bridge ---- */

/* Vars of a post or a leaf of the rising bridge. */
struct RisingBridgeVars {
    s32 trigger; /* 0x00: number of its floor button */
    s32 rise_timer; /* 0x04: frames until it rises */
    s32 swing_timer; /* 0x08: frames until the leaves swing */
    f32 top_z; /* 0x0C */
    f32 rise_speed; /* 0x10 */
    f32 swing_speed; /* 0x14 */
};
extern float rising_bridge_rise_accel SDATA(rising_bridge_rise_accel);
extern float rising_bridge_rise_decel SDATA(rising_bridge_rise_decel);
extern float rising_bridge_rise_max_speed SDATA(rising_bridge_rise_max_speed);
extern float rising_bridge_swing_accel SDATA(rising_bridge_swing_accel);
extern float rising_bridge_swing_decel SDATA(rising_bridge_swing_decel);
extern float rising_bridge_swing_max_speed SDATA(rising_bridge_swing_max_speed);
/* KEPT: as another type here. */
extern int moby_pool_4f60_r2 __asm__("D_L05_00160098") MACRO_ADDR;

enum RisingBridgeState {
    RISING_BRIDGE_SETS_UP = 0,
    RISING_BRIDGE_DOWN = 1,
    RISING_BRIDGE_RISES = 2,
    RISING_BRIDGE_UP = 3
};

/* Rising bridge: the posts come up out of the ground, section by section, and their two leaves swing down flat.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l05/gameplay/entities/0030d6a0.c, FUN_L05_00314eb0. */
void rising_bridge_update(struct Moby *m) {
    struct RisingBridgeVars *d = (struct RisingBridgeVars *)m->pvars;
    struct Moby *t;

    switch (m->state) {
        case RISING_BRIDGE_SETS_UP:
            d->top_z = m->pos.z + 1.0f; /* the level places it 1 too low */
            m->state = RISING_BRIDGE_DOWN;
            m->pos.z -= 8.0f;
            break;
        case RISING_BRIDGE_DOWN:
            /* KEPT: the sum by hand; indexing the pool swaps the registers. */
            t = (struct Moby *)((d->trigger << 8) + moby_pool_4f60_r2);
            if (t->command == BUTTON_PRESSED) {
                m->state = RISING_BRIDGE_RISES;
                break;
            }
            if (t->command == BUTTON_PRESSED_BEFORE) {
                m->pos.z = d->top_z;
                m->state = RISING_BRIDGE_UP;
                m->rot.y = 0.0f;
            }
            break;
        case RISING_BRIDGE_RISES:
            if (fast_dec_timer(&d->rise_timer)) {
                ApproachWithVelocity_v(d->top_z, (rising_bridge_rise_accel)*g_frame_time_sq,
                                       (rising_bridge_rise_decel)*g_frame_time_sq,
                                       (rising_bridge_rise_max_speed)*g_frame_time, &m->pos.z, &d->rise_speed);
                if (m->oclass == MOBY_CLASS_BRIDGE_POST && absolute_float(m->pos.z - d->top_z) < 3.0f &&
                    3.0f < absolute_float(d->top_z - m->pos.z + d->rise_speed)) {
                    Moby_PlaySound(0, 0, m);
                }
            }
            if (fast_dec_timer(&d->swing_timer)) {
                SteerAngleWithVelocity(&m->rot.y, 0.0f, &d->swing_speed,
                                       (rising_bridge_swing_accel)*DEG_TO_RAD * g_frame_time_sq,
                                       (rising_bridge_swing_decel)*DEG_TO_RAD * g_frame_time_sq,
                                       (rising_bridge_swing_max_speed)*DEG_TO_RAD * g_frame_time);
                /* A post never swings: its angle is 0, so it is done once swing_timer is over. */
                if (m->rot.y == 0.0f) {
                    m->state = RISING_BRIDGE_UP;
                }
            } else if (d->swing_timer == 1 && m->oclass == MOBY_CLASS_BRIDGE_LEAF) {
                Moby_PlaySound(0, 0, m);
            }
            break;
    }
}

/* ---- Spray pipe ---- */

/* KEPT: as another type here. */
extern char voice_pool_r[] __asm__("D_0013E650");

/* Vars of a spray pipe. The pipes share one voice. */
struct SprayPipeVars {
    f32 unk_00; /* 0x00: 4 in the level, 0 in one of them; nothing reads it */
    s32 water_patch; /* 0x04: the tile of rilgar_pool_draw_tiles it sprays on */
    s32 trigger; /* 0x08: number of its floor button, -1 none */
    s32 *voice; /* 0x0C: its number, -1 until the first sound */
    s32 age; /* 0x10: frames since it started to spray */
};

extern void spawn_splash_particle(float, float, void *, void *, void *);
extern short g_current_level_index_r SDATA(D_0015EE84);
extern short moby_pool_4f60_r3 SDATA(D_L05_00160098);
extern PoolTile *rilgar_pool_draw_tiles MACRO_ADDR;
extern char rilgar_zero_vec[] MACRO_ADDR;
extern short spray_big_particle_kind_r SDATA(D_L05_00161F58);
extern short spray_small_particle_kind_r SDATA(D_L05_00161F5C);
extern short spray_big_particle_base_scale_r SDATA(D_L05_00161F60);
extern short spray_small_particle_base_scale_r SDATA(D_L05_00161F64);
extern short spray_particle_speed_upper_bound_r SDATA(D_L05_00161F68);
extern short spray_big_particle_speed_lower_bound_r SDATA(D_L05_00161F6C);
extern short spray_small_particle_speed_lower_bound_r SDATA(D_L05_00161F70);
extern short spray_particle_spread_r SDATA(D_L05_00161F74);
extern short spray_particle_count_limit_r SDATA(D_L05_00161F78);
extern short spray_big_particle_threshold_r SDATA(D_L05_00161F7C);

enum SprayPipeState { SPRAY_PIPE_SETS_UP = 0, SPRAY_PIPE_DRY = 1, SPRAY_PIPE_SPRAYS = 2, SPRAY_PIPE_OVER = 3 };

/* Spray pipe: sprays water after its floor button, until the water stands above it. The nearest pipe has the sound.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l05/gameplay/entities/0030d6a0.c, FUN_L05_003150f0. */
void spray_pipe_update(struct Moby *m) {
    float v[4];
    float velocity[4];
    float u[4];
    struct SprayPipeVars *d = (struct SprayPipeVars *)m->pvars;
    float floor;
    float lim;
    float a, b, c;
    float scale;
    int kind;
    int big;
    int i;
    unsigned char state;

    if (d == 0) {
        return;
    }
    switch (state = m->state) {
        case SPRAY_PIPE_SETS_UP:
            if (saved_mission_state[(*(int *)&g_current_level_index_r)][m->mission] != MISSION_DONE) {
                m->state = SPRAY_PIPE_DRY;
            } else {
                m->state = SPRAY_PIPE_OVER;
            }
            break;
        case SPRAY_PIPE_DRY:
            if (d->trigger >= 0 && (*(struct Moby **)&moby_pool_4f60_r3)[d->trigger].command != 0) {
                set_moby_list_state(m->group, SPRAY_PIPE_SPRAYS);
            }
            break;
        case SPRAY_PIPE_SPRAYS:
            d->age++;
            if (fast_vec_dist(&m->pos, rilgar_camera_pos) < 64.0f) {
                struct Moby *o;
                if (*d->voice >= 0 && (o = ((VoicePoolRow *)(voice_pool_r + *d->voice * VOICE_ROW_SIZE))->owner) != 0 &&
                    o->oclass == MOBY_CLASS_SPRAY_PIPE) {
                    if (o != m && (o->state != state || fast_vec_dist(&m->pos, rilgar_camera_pos) <
                                                            fast_vec_dist(&o->pos, rilgar_camera_pos))) {
                        vec_scale_to_length(v, &m->rot_row0, 2.5f);
                        FastVecAdd(&((VoicePoolRow *)(voice_pool_r + *d->voice * VOICE_ROW_SIZE))->position, v,
                                   &m->pos);
                        ((VoicePoolRow *)(voice_pool_r + *d->voice * VOICE_ROW_SIZE))->owner = m;
                    }
                } else {
                    *d->voice = Moby_PlaySound(0, 13, m);
                    if (*d->voice >= 0) {
                        vec_scale_to_length(v, &m->rot_row0, 2.5f);
                        FastVecAdd(&((VoicePoolRow *)(voice_pool_r + *d->voice * VOICE_ROW_SIZE))->position, v,
                                   &m->pos);
                    }
                }
            }
            floor = rilgar_pool_draw_tiles[d->water_patch].z;
            if (m->pos.z < floor) {
                m->state = SPRAY_PIPE_OVER;
            }
            for (i = 0; (float)i < (*(float *)&spray_particle_count_limit_r); i++) {
                big = 1;
                if ((*(float *)&spray_big_particle_threshold_r) < random_float_between(0.0f, 100.0f)) {
                    big = 0;
                }
                lim = (*(float *)&spray_big_particle_speed_lower_bound_r);
                if (!big) {
                    lim = (*(float *)&spray_small_particle_speed_lower_bound_r);
                }
                qcopy(v, &m->pos);
                vec_scale_to_length(
                    u, &m->rot_row1,
                    random_float_between(-(*(float *)&spray_particle_spread_r), (*(float *)&spray_particle_spread_r)));
                FastVecAdd(v, v, u);
                a = random_float_between(lim, (*(float *)&spray_particle_speed_upper_bound_r));
                b = random_float_between(lim, (*(float *)&spray_particle_speed_upper_bound_r));
                c = random_float_between(lim, (*(float *)&spray_particle_speed_upper_bound_r));
                if (a < b) {
                    a = b;
                }
                if (a < c) {
                    a = c;
                }
                vec_scale_to_length(velocity, &m->rot_row0, a * g_frame_time);
                if (big) {
                    scale = (*(float *)&spray_big_particle_base_scale_r);
                    kind = (*(int *)&spray_big_particle_kind_r);
                    v[2] += (*(float *)&spray_particle_spread_r) - scale + random_float_between(-0.4f, 0.4f);
                } else {
                    scale = (*(float *)&spray_small_particle_base_scale_r);
                    kind = (*(int *)&spray_small_particle_kind_r);
                    v[2] += (*(float *)&spray_particle_spread_r) - scale + 0.4f;
                }
                spawn_chip_particle(scale * random_float_between(0.8f, 1.2f), floor, g_frame_time_sq * 10.0f, v,
                                    velocity, kind, big);
                if (random_integer_below(2)) {
                    /* fall time from the emitter to the floor */
                    float t = square_root(2.0f * (m->pos.z - floor) / (g_frame_time_sq * 10.0f));
                    if (t < (float)d->age) {
                        float s = t * (g_frame_time * 4.0f);
                        float ang = random_angle_radians();
                        float r = random_float_between(0.0f, 1.25f);
                        FastVecScale(v, &m->rot_row0, s);
                        FastVecAdd(v, v, &m->pos);
                        v[0] += FastCos(ang) * r;
                        v[1] += FastSin(ang) * r;
                        v[2] = floor + 0.05f;
                        spawn_splash_particle(random_float_between(1.0f, 1.5f), random_integer_below(2) ? 2.0f : -2.0f,
                                              v, rilgar_zero_vec, &rilgar_pool_draw_tiles[d->water_patch].z);
                    }
                }
            }
            break;
    }
}

/* ---- Lift with a button in its floor ---- */

typedef u32 u128 __attribute__((mode(TI), aligned(16)));

typedef struct {
    u8 pad0[32];
    MobyRide ride; /* 0x20 */
    f32 top; /* 0x60 */
    f32 bottom; /* 0x64 */
    s32 barrier_path; /* 0x68: ring round the lift that the hero cannot leave during a ride, -1 none */
    s32 top_pose; /* 0x6C: cuboid with the angle it has at the top */
    f32 progress; /* 0x70: 0 at the bottom, 1 at the top */
    s32 sound; /* 0x74: voice slot, -1: none */
    f32 fade; /* 0x78 */
    s32 timer; /* 0x7C */
    f32 phase; /* 0x80: glow pulse angle */
    f32 base_yaw; /* 0x84 */
    f32 speed; /* 0x88 */
} LiftVars;

extern SoundVoices voice_pool;
extern u16 hero_path_constrain_pending NOT_SDA;
extern f32 rilgar_fade_level MACRO_ADDR;

/* KEPT: the arguments in another order. */
extern f32 ApproachWithVelocity_r(f32 *, f32 *, f32, f32, f32, f32) __asm__("func_00214D88");

extern void lay_lift_barrier_path(Moby *moby);
extern void compute_lift_camera_view_l05(Moby *lift, Vec4 *eye, Vec4 *rot);
enum LiftState {
    LIFT_SETS_UP = 0,
    LIFT_TAKES_CAMERA = 1,
    LIFT_GOES_UP = 2,
    LIFT_GOES_DOWN = 3,
    LIFT_WAITS_AT_TOP = 4,
    LIFT_WAITS_AT_BOTTOM = 5,
    LIFT_ARRIVED_AT_TOP = 6,
    LIFT_ARRIVED_AT_BOTTOM = 7
};

/* Moby.command of the lift: while it takes the camera, the state that comes next; then one of these. */
#define LIFT_WITHOUT_HERO 0
#define LIFT_WITH_HERO 1

/* Lift with a button in its floor. It takes the hero with a camera of its own, and comes by itself when they wait on
   the other floor.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l05/gameplay/entities/0030d6a0.c, FUN_L05_003156d0. */
void elevator_with_button_update(struct Moby *moby) {
    LiftVars *vars = (LiftVars *)moby->pvars;
    Vec4 delta;
    Vec4 rot;
    Vec4 eye;
    Vec4 look;
    f32 scale;
    f32 max_speed;
    f32 accel;
    f32 target;
    s32 level;

    FastVecScale(&delta, &moby->pos, -1.0f);
    qcopy(&rot, &moby->rot);
    switch (moby->state) {
        case LIFT_SETS_UP:
            vars->phase = random_angle_radians();
            vars->sound = -1;
            vars->base_yaw = moby->rot.z;
            moby->state = LIFT_GOES_DOWN;
            break;
        case LIFT_TAKES_CAMERA:
            hero_path_constrain_pending = vars->barrier_path;
            ApproachValue(&vars->fade, 1.0f, 0.133f);
            rilgar_fade_level = vars->fade;
            if (vars->fade == 1.0f) {
                compute_lift_camera_view_l05(moby, &eye, &look);
                pose_camera_start(&eye, &look, 1, 0, 0);
                moby->state = moby->command;
                moby->command = LIFT_WITH_HERO;
            }
            break;
        case LIFT_GOES_UP:
        case LIFT_GOES_DOWN:
            if (!voice_is_playing(moby, vars->sound)) {
                vars->sound = Moby_PlaySound(0, 4, moby);
            }
            if (moby->command) {
                hero_path_constrain_pending = vars->barrier_path;
                ApproachValue(&vars->fade, 0.0f, 0.133f);
                rilgar_fade_level = vars->fade;
                compute_lift_camera_view_l05(moby, &eye, &look);
                set_camera_position(&eye);
                set_camera_rotation(&look);
                scale = 1.0f / (vars->top - vars->bottom);
                /* Always 6: the 16 for a ride without the hero is never used. */
                max_speed = g_frame_time * (moby->command ? 6.0f : 16.0f) * scale;
                accel = g_frame_time_sq * (moby->command ? 6.0f : 16.0f) * scale;
            } else {
                max_speed = g_frame_time;
                accel = g_frame_time_sq;
            }
            target = moby->state == LIFT_GOES_UP ? 1.0f : 0.0f;
            ApproachWithVelocity_r(&vars->progress, &vars->speed, target, accel, accel, max_speed);
            moby->pos.z = (vars->top - vars->bottom) * vars->progress + vars->bottom;
            moby->rot.z = FastSubRots(rilgar_cuboids[vars->top_pose].rot.f[2], vars->base_yaw) * vars->progress;
            moby->rot.z = FastAddRots(moby->rot.z, vars->base_yaw);
            if (absolute_float(vars->progress - target) < 0.01f) {
                vars->timer = scale_ticks(120);
                if (vars->sound != -1) {
                    VoicePoolRow *voice = VOICE_ROW(vars->sound);
                    if (voice->owner == moby && voice->state != VOICE_FREE) {
                        Sound_StopSlot(vars->sound);
                    }
                }
                vars->sound = -1;
                if (vars->speed > 0.00125f) {
                    vars->speed = 0.00125f;
                } else if (vars->speed < -0.00125f) {
                    vars->speed = -0.00125f;
                }
                if (moby->command) {
                    if (moby->state == LIFT_GOES_UP) {
                        moby->state = LIFT_ARRIVED_AT_TOP;
                    } else {
                        moby->state = LIFT_ARRIVED_AT_BOTTOM;
                    }
                } else {
                    if (moby->state == LIFT_GOES_UP) {
                        moby->state = LIFT_WAITS_AT_TOP;
                    } else {
                        moby->state = LIFT_WAITS_AT_BOTTOM;
                    }
                }
            }
            break;
        case LIFT_ARRIVED_AT_TOP:
        case LIFT_ARRIVED_AT_BOTTOM:
            if (voice_is_playing(moby, vars->sound)) {
                Sound_StopSlot(vars->sound);
                vars->sound = -1;
            }
            /* The last half second runs only when they have stepped off the button. Then they can press it again. */
            if (vars->timer > scale_ticks(30) || vec_distance_xy(&g_hero.motion.pos, &moby->pos) > 0.5f) {
                fast_dec_timer(&vars->timer);
            }
            if (g_hero.ground_moby != moby) {
                pose_camera_end(1);
                if (moby->state == LIFT_ARRIVED_AT_BOTTOM) {
                    moby->state = LIFT_WAITS_AT_BOTTOM;
                } else {
                    moby->state = LIFT_WAITS_AT_TOP;
                }
                break;
            }
            if (vars->timer != 0) {
                break;
            }
            vars->phase = FastAddRots(vars->phase, g_frame_time * DEG(360));
            level = truncate_float_to_s32((FastSin(vars->phase) * 4.0f - 3.0f) * 128.0f);
            if (level > 128) {
                level = 128;
            } else if (level < 32) {
                level = 32;
            }
            moby->glow_color = 0x80000000 | (level << 16) | (level << 8) | level;
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0 &&
                vec_distance_xy(&g_hero.motion.pos, &moby->pos) < 0.5f) {
                Moby_PlaySound(1, 0, moby);
                moby->glow_color = 0x80208020; /* green: pressed */
                if (moby->state == LIFT_ARRIVED_AT_BOTTOM) {
                    moby->state = LIFT_GOES_UP;
                } else {
                    moby->state = LIFT_GOES_DOWN;
                }
            }
            break;
        case LIFT_WAITS_AT_TOP:
        case LIFT_WAITS_AT_BOTTOM:
            vars->phase = FastAddRots(vars->phase, g_frame_time * DEG(360));
            level = truncate_float_to_s32((FastSin(vars->phase) * 4.0f - 3.0f) * 128.0f);
            if (level > 128) {
                level = 128;
            } else if (level < 32) {
                level = 32;
            }
            moby->glow_color = 0x80000000 | (level << 16) | (level << 8) | level;
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0 &&
                vec_distance_xy(&g_hero.motion.pos, &moby->pos) < 0.5f) {
                Moby_PlaySound(1, 0, moby);
                if (vars->barrier_path != -1) {
                    lay_lift_barrier_path(moby);
                }
                moby->glow_color = 0x80208020; /* green: pressed */
                if (moby->state == LIFT_WAITS_AT_BOTTOM) {
                    moby->command = LIFT_GOES_UP;
                } else {
                    moby->command = LIFT_GOES_DOWN;
                }
                moby->state = LIFT_TAKES_CAMERA;
                vars->fade = 0.0f;
            } else if (moby->state == LIFT_WAITS_AT_TOP) {
                f32 dist = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                if (absolute_float(g_hero.ground_z.f - vars->bottom) < 2.0f && dist < 32.0f && dist > 5.0f) {
                    moby->command = LIFT_WITHOUT_HERO;
                    moby->state = LIFT_GOES_DOWN;
                }
            } else if (moby->state == LIFT_WAITS_AT_BOTTOM) {
                f32 dist = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                if (absolute_float(g_hero.ground_z.f - vars->top) < 2.0f && dist < 32.0f && dist > 5.0f) {
                    moby->command = LIFT_WITHOUT_HERO;
                    moby->state = LIFT_GOES_UP;
                }
            }
            break;
    }
    FastVecAdd(&delta, &delta, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, &delta, &rot, &moby->rot);
}

extern float lift_camera_distance_along_facing_gp SDATA(lift_camera_distance_along_facing_gp);
extern float lift_camera_height_offset_gp SDATA(lift_camera_height_offset_gp);
extern float lift_camera_pitch_degrees_gp SDATA(lift_camera_pitch_degrees_gp);

/* The camera of the ride: behind the lift and above it. */
void compute_lift_camera_view_l05(Moby *lift, Vec4 *eye, Vec4 *rot) {
    float t;
    vec_scale_to_length(eye, &lift->rot_row0, lift_camera_distance_along_facing_gp);
    FastVecAdd(eye, eye, &lift->pos);
    eye->f[2] = eye->f[2] + lift_camera_height_offset_gp;
    clear_vector(rot);
    t = lift_camera_pitch_degrees_gp;
    rot->f[2] = lift->rot.z;
    rot->f[1] = t * DEG_TO_RAD;
}

/* Lays the barrier path in a ring of 3.5 round the lift. */
void lay_lift_barrier_path(Moby *moby) {
    int i = 0;
    LiftVars *data = (LiftVars *)moby->pvars;
    LevelPath *path = (LevelPath *)rilgar_paths[data->barrier_path];
    float ang = 0.0f;
    float step = 6.28318f / (float)(path->count - 1);
    for (; i < path->count; i++) {
        Vec4A *v = &path->points[i];
        v->x = FastCos(ang) * 3.5f;
        v->y = FastSin(ang) * 3.5f;
        *(int *)&v->z = 0;
        FastVecAdd(v, v, &moby->pos);
        ang = FastAddRots(ang, step);
    }
}

/* ---- Sea ---- */

extern float rilgar_ocean_grid[];

/* Draws the sea, unless the camera is in one of up to eight volumes where it cannot be seen. */
void draw_ocean_grid_outside_clip_volumes(Moby *moby) {
    int *p = ((int *)moby->pvars);
    int i;
    int none = 1;
    for (i = 0; i < 8; p++, i++) {
        if (*p == -1) {
            continue;
        }
        if (is_point_in_cuboid(rilgar_camera_pos, *p) != 0) {
            none = 0;
            break;
        }
    }
    if (none) {
        draw_textured_grid(rilgar_ocean_grid);
    }
}

/* The sea: moves its height up and down in 360 frames (0.017444444 is about one degree).
   It stands 2 higher while the hero is on the hoverboard. */
void ocean_rilgar_update(Moby *moby) {
    enum { OCEAN_RILGAR_INITIALIZE = 0, OCEAN_RILGAR_UPDATE_BOBBING = 1 };
    switch (moby->state) {
        case OCEAN_RILGAR_INITIALIZE:
            prepare_scaled_table_with_byte_128(rilgar_ocean_grid, 1.0f);
            moby->state = OCEAN_RILGAR_UPDATE_BOBBING;
            moby->update_dist = 255;
            break;
        case OCEAN_RILGAR_UPDATE_BOBBING:
            if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
                rilgar_ocean_grid[2] =
                    FastSin((float)(*(int *)&rilgar_frame_count % 360) * 0.017444444f - 3.14f) * 0.25f + 61.5f;
            } else {
                rilgar_ocean_grid[2] =
                    FastSin((float)(*(int *)&rilgar_frame_count % 360) * 0.017444444f - 3.14f) * 0.25f + 59.5f;
            }
            add_draw_callback_before_shrubs(draw_ocean_grid_outside_clip_volumes, moby);
            break;
    }
}

/* ---- Latched door ---- */

extern short rilgar_mobys MACRO_ADDR;

extern char *g_hero_moby;

/* Vars of one leaf of a latched door. */
struct LatchedDoorVars {
    Vec4 shut_pos; /* 0x00 */
    Manip latch; /* 0x10: turns the bar on the door */
    s32 upside_down; /* 0x50: the leaf on the other side */
    s32 starts_open; /* 0x54 */
    s32 trigger; /* 0x58: number of its floor button */
    f32 slide_speed; /* 0x5C */
    f32 latch_angle; /* 0x60: 0 open, 34 degrees shut */
    f32 latch_speed; /* 0x64 */
};

enum LatchedDoorState {
    LATCHED_DOOR_SETS_UP = 0,
    LATCHED_DOOR_SHUT = 1,
    LATCHED_DOOR_OPEN = 2,
    LATCHED_DOOR_OPENS = 3,
    LATCHED_DOOR_CLOSES = 4,
    LATCHED_DOOR_LATCHES = 5,
    LATCHED_DOOR_UNLATCHES = 6,
    LATCHED_DOOR_DONE = 7
};

/* Leaf of a latched door. One kind opens at the floor button; the other starts open and closes. When the button was
   pressed before, the open one stays open and the shut one opens as usual. Moby.command: 1 once the latch bounced.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l05/gameplay/entities/0030d6a0.c, FUN_L05_00316258. */
void latched_door_update(Moby *moby) {
    Moby *m = moby;
    struct LatchedDoorVars *data = (struct LatchedDoorVars *)m->pvars;
    float target[4];
    float delta[4];
    float stopped;

    switch (m->state) {
        case LATCHED_DOOR_SETS_UP:
            if (data->upside_down != 0) {
                m->rot.x = DEG(180);
                m->pos.z += 4.0f;
            }
            qcopy(&data->shut_pos, &m->pos);
            AttachManipulator(moby, 0, &data->latch);
            if (data->starts_open != 0) {
                data->latch_angle = 0.0f;
                m->state = LATCHED_DOOR_OPEN;
                /* The matrix is not turned over yet, so the sign is set by hand. */
                if (data->upside_down != 0) {
                    FastVecScale(target, &m->rot_row1, 2.0f);
                } else {
                    FastVecScale(target, &m->rot_row1, -2.0f);
                }
                FastVecAdd(&m->pos, &m->pos, target);
            } else {
                m->state = LATCHED_DOOR_SHUT;
                data->latch_angle = DEG(34);
                build_axis_rotation_quaternion(&data->latch.quat, 0, DEG(34));
            }
            /* Takes over the light of the hero. */
            *(long *)&m->light = *(long *)(g_hero_moby + 56);
            break;
        case LATCHED_DOOR_SHUT:
        case LATCHED_DOOR_OPEN: {
            u8 trigger = (*(Moby **)&rilgar_mobys)[data->trigger].command;
            if (trigger == 0) {
                return;
            }
            if (m->state == LATCHED_DOOR_OPEN && trigger != BUTTON_PRESSED_BEFORE) {
                m->state = LATCHED_DOOR_CLOSES;
                break;
            }
            if (m->state != LATCHED_DOOR_SHUT) {
                return;
            }
            Moby_PlaySound(0, 0, moby);
            m->state = LATCHED_DOOR_UNLATCHES;
            return;
        }
        case LATCHED_DOOR_LATCHES:
        case LATCHED_DOOR_UNLATCHES: {
            float end;
            float approach;
            if (m->state == LATCHED_DOOR_LATCHES) {
                end = DEG(34);
                approach = DEG(68);
            } else {
                end = 0.0f;
                approach = -DEG(34);
            }
            SteerAngleWithVelocity(&data->latch_angle, approach, &data->latch_speed, g_frame_time_sq * DEG(240),
                                   g_frame_time_sq * DEG(240), g_frame_time * DEG(720));
            if (data->latch_angle > DEG(34) || data->latch_angle < 0.0f) {
                if (data->latch_angle > DEG(34)) {
                    data->latch_angle = DEG(34);
                } else if (data->latch_angle < 0.0f) {
                    data->latch_angle = 0.0f;
                }
                if (m->command == 0) { /* it bounces once */
                    m->command = 1;
                    data->latch_speed *= -0.33f;
                } else if (data->latch_angle == end) {
                    if (m->state == LATCHED_DOOR_LATCHES) {
                        m->state = LATCHED_DOOR_DONE;
                    } else {
                        m->state = LATCHED_DOOR_OPENS;
                    }
                }
            }
            build_axis_rotation_quaternion(&data->latch.quat, 0, data->latch_angle);
        } break;
        case LATCHED_DOOR_OPENS:
        case LATCHED_DOOR_CLOSES:
            if (m->state == LATCHED_DOOR_OPENS) {
                FastVecScale(target, &m->rot_row1, -1.9f);
                FastVecAdd(target, &data->shut_pos, target);
            } else {
                qcopy(target, &data->shut_pos);
            }
            FastVecSub(delta, target, &m->pos);
            stopped = 0.0f;
            ApproachWithVelocity_v(FastVecLength(delta), g_frame_time_sq * 6.0f, g_frame_time_sq * 12.0f,
                                   g_frame_time * 10.0f, &stopped, &data->slide_speed);
            FastVecSub(delta, target, &m->pos);
            vec_scale_to_length(delta, delta, data->slide_speed);
            FastVecAdd(&m->pos, &m->pos, delta);
            if (!(fast_vec_dist(&m->pos, target) < 0.0001f)) {
                return;
            }
            if (m->state == LATCHED_DOOR_OPENS) {
                Moby_PlaySound(1, 0, moby);
                m->state = LATCHED_DOOR_DONE;
                return;
            }
            m->state = LATCHED_DOOR_LATCHES;
            break;
    }
}

/* ---- Hoverboard race girl ---- */

extern float g_frame_scale_sq MACRO_ADDR;
extern int g_breast_growth_count SDATA(g_breast_growth_count);

/* Vars of the hoverboard race girl. */
typedef struct HoverboardGirlVars {
    DialogState dialog; /* 0x000 */
    JointTurn joints[4]; /* 0x040: 0 head, 1 waist, 2 and 3 grow */
    s32 unk_240; /* 0x240: 6 in the level; nothing reads it */
    s32 idle_timer; /* 0x244: frames until she fidgets */
    s32 hero_look_timer; /* 0x248: she looks at the hero until it is 0 */
    s32 random_look_timer; /* 0x24C: frames until she looks elsewhere */
    Vec4 look_target; /* 0x250 */
    s32 growth_count; /* 0x260: 0 to 20 */
} HoverboardGirlVars;

/* Scales and turns joints 2 and 3 by the growth count, with a slow pulse. */
void update_hoverboard_girl_boobs_animation(char *moby, int data_addr) {
    char *t = (char *)data_addr;
    int i;
    for (i = 0; i < 2; i++) {
        /* From here joints[2] is joint 2 or 3. */
        HoverboardGirlVars *from = (HoverboardGirlVars *)(t + i * sizeof(JointTurn));
        if (g_breast_growth_count != 0) {
            float value = g_breast_growth_count * 0.15f + 1.0f;
            int frame;
            if (3.7f < value) {
                value = 3.7f;
            }
            frame = rilgar_frame_count;
            from->joints[2].scale = value;
            value = (float)(frame & 0x7F);
            value *= 0.0078125f;
            value = FastSin(value * DEG(180));
            from->joints[2].pitch = value * DEG(35);
        }
        update_joint_turn(moby, &from->joints[2], i + 2, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.3f);
    }
}

extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState rilgar_cutscene_state;

extern void update_hoverboard_girl_boobs_animation(char *, int);

/* Gives the girl's actors in a scene the big head cheat and the growth of the girl in the level. */
void update_hoverboard_girl_cutscene_instances(Moby *arg) {
    if (rilgar_game_mode == GAME_MODE_CUTSCENE && (gCheats[CHEAT_BIG_HEAD_NPCS] != 0 || g_breast_growth_count != 0)) {
        int i;
        for (i = 0; i < rilgar_cutscene_state.moby_count; i++) {
            Moby *moby = rilgar_cutscene_state.mobys[i];
            if (moby->oclass == arg->oclass) {
                if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
                    Manip *head = (Manip *)rilgar_big_head_manipulator;
                    if (head->attached == 0) {
                        AttachManipulator(moby, 0, head);
                        head->scale.f[0] = 2.75f;
                        head->scale.f[1] = 2.75f;
                        head->scale.f[2] = 2.75f;
                    }
                }
                if (g_breast_growth_count != 0) {
                    update_hoverboard_girl_boobs_animation(moby, *(int *)&arg->pvars);
                }
            }
        }
    }
}

/* Rows of global_map_points that the race girl looks at.
   KEPT: a struct, since the NTSC-J copy adds up the address in another order with an array. */
typedef struct {
    MapPoint before[16];
    MapPoint aridia_talk; /* 16 */
    MapPoint aridia_zoomerator_talk; /* 17 */
} AridiaTalks;

/* These three are for the PAL v1.00 and NTSC-J copies of hoverboard_girl_update. */
extern char special_items_base[];
extern unsigned char special_item_veldin2_red_lock_down[];
extern unsigned char items_acquired_from_21[];
extern unsigned char items_acquired[];
extern DialogStep *rilgar_dialogue_step_lists[];
extern char race_girl_dialogue_name[];
extern Vec4 rilgar_race_places[];
extern unsigned char gCheats[];

/* Nothing found sets state 2. */
enum RaceGirlState { RACE_GIRL_SETS_UP = 0, RACE_GIRL_WAITS = 1, RACE_GIRL_TALKS = 3 };

#define SKILL_POINT_RILGAR_RACE 9 /* the race in at most 96 seconds, 95 at 60 Hz */

/* Steps of her talk. */
enum RaceGirlStep {
    RACE_GIRL_GREETS = 0,
    RACE_GIRL_WANTS_HOVERBOARD = 1,
    RACE_GIRL_OFFERS_RACE = 2,
    RACE_GIRL_STARTS_RACE = 3,
    RACE_GIRL_GIVES_PRIZE = 4
};

/* rilgar_race_places: place and angles of the hero at the start, then the same beside the girl. */

/* Animations (Moby.seq). */
#define RACE_GIRL_ANIM_STANDS 0
#define RACE_GIRL_ANIM_FIDGETS 1

/* Hoverboard race girl: offers the race, puts the hero at the start, and gives the Zoomerator to the winner. */
void hoverboard_girl_update(Moby *moby) {
    HoverboardGirlVars *vars = (HoverboardGirlVars *)moby->pvars;
    Vec4 target_position;
    Vec4 head_position;
    Vec4 direction;
    int animation;
    int look_enabled;
    float rotation_step;
    float rotation_limit;
    float heading;
    float yaw;
    float pitch;
    float delta;

    update_hoverboard_girl_cutscene_instances(moby);
    switch (moby->state) {
        case RACE_GIRL_SETS_UP:
            if (moby->next_seq != RACE_GIRL_ANIM_STANDS) {
                MobyBlendAnimation(moby, RACE_GIRL_ANIM_STANDS, 0, scale_ticks(20));
            }
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
            if ((*(AridiaTalks *)global_map_points).aridia_talk.state == MAP_POINT_NOTHING_YET ||
                (*(AridiaTalks *)global_map_points).aridia_zoomerator_talk.state == MAP_POINT_NOTHING_YET) {
                DialogStep **entries = rilgar_dialogue_step_lists;
                int entry = ((int (*)(Moby *))get_moby_map_point)(moby);
                entries[entry]->scene = 13; /* another first scene */
            }
            vars->dialog.name = race_girl_dialogue_name;
            moby->state = RACE_GIRL_WAITS;
            DialogRequest_Init(moby, &vars->dialog);
            init_moby_height_range(moby);
            break;
        case RACE_GIRL_WAITS:
            if (g_hero.state.current != HERO_STATE_VISIBOMB) {
                if (Npc_TryStartDialog(moby, &vars->dialog) != 0) {
                    set_hero_in_front_of_moby_after_scene(2.0f, moby);
                    moby->state = RACE_GIRL_TALKS;
                }
                if (vars->dialog.step == RACE_GIRL_STARTS_RACE) {
                    vars->dialog.last_step = vars->dialog.step;
                    vars->dialog.step = RACE_GIRL_OFFERS_RACE;
                    vars->dialog.step_since = rilgar_frame_count;
                    moby->command = 0;
                    place_hero(&rilgar_race_places[0], &rilgar_race_places[1], HERO_STATE_IDLE, 1);
                    qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[0], &rilgar_race_places[2]);
                    qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[1], &rilgar_race_places[3]);
                    g_hero.item_use_locked = 1;
                    request_music_track(2, 6); /* of the race */
                }
            }
            if (moby->command == RACE_WON) {
                place_hero(&rilgar_race_places[2], &rilgar_race_places[3], HERO_STATE_IDLE, 1);
                request_music_track(0, 8);
                if (((unsigned char *)VIA_BASE(gSpecialItems))[SPECIAL_ITEM_ZOOMERATOR] == 0) {
                    vars->dialog.last_step = vars->dialog.step;
                    vars->dialog.step = RACE_GIRL_GIVES_PRIZE;
                    vars->dialog.step_since = rilgar_frame_count;
                    vars->dialog.starts_itself = 1;
                }
                moby->command = 0;
            }
            if (moby->command == RACE_ENDED) {
                request_music_track(0, 8);
                place_hero(&rilgar_race_places[2], &rilgar_race_places[3], HERO_STATE_IDLE, 1);
                moby->command = 0;
            }
            if (moby->command == RACE_AGAIN) {
                /* BUG (assumed): this is the music of the level. The first race has (2, 6). */
                request_music_track(0, 8);
                moby->command = 0;
                place_hero(&rilgar_race_places[0], &rilgar_race_places[1], HERO_STATE_IDLE, 1);
                qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[0], &rilgar_race_places[2]);
                qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[1], &rilgar_race_places[3]);
            }
            if ((moby->next_seq == RACE_GIRL_ANIM_STANDS || moby->next_seq == 2) && fast_dec_timer(&vars->idle_timer)) {
                vars->idle_timer = truncate_float_to_s32(scale_frames(random_float_between(1200.0f, 2400.0f)));
                if (moby->next_seq != RACE_GIRL_ANIM_FIDGETS) {
                    MobyBlendAnimation(moby, RACE_GIRL_ANIM_FIDGETS, 0, scale_ticks(10));
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                animation = random_integer_below(2) != 0 ? 0 : 2;
                if (moby->next_seq != animation) {
                    MobyBlendAnimation(moby, animation, 0, scale_ticks(10));
                }
            }
            break;
        case RACE_GIRL_TALKS:
            if (rilgar_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = RACE_GIRL_WAITS;
                if (vars->dialog.last_step == RACE_GIRL_GIVES_PRIZE) {
                    ((unsigned char *)VIA_BASE(gSpecialItems))[SPECIAL_ITEM_ZOOMERATOR] = 1;
                    queue_dialogue_message(TEXT_WON_ZOOMERATOR, scale_ticks(300));
                    if (((unsigned char *)VIA_BASE(gSkillPoints))[SKILL_POINT_RILGAR_RACE] != 0) {
                        Moby_PlayCommonSound(1, 0, 0);
                        queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                    }
                    memcard_Save(0, -1);
                }
            }
            break;
        default:
            if (moby->command != 0) {
                place_hero(&rilgar_race_places[2], &rilgar_race_places[3], HERO_STATE_IDLE, 1);
                moby->command = 0;
            }
            break;
    }

    rotation_step = 0.02f;
    rotation_limit = 0.3f;
    look_enabled = 0;
    if (moby->next_seq == RACE_GIRL_ANIM_STANDS || moby->next_seq == 2) {
        look_enabled = 1;
        if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - moby->pos.x,
                                                 g_hero.motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f) {
                vars->hero_look_timer = scale_ticks(120);
            } else {
                fast_dec_timer(&vars->hero_look_timer);
            }
        } else if (vars->hero_look_timer != 0) {
            vars->hero_look_timer = 0;
            qcopy(&vars->look_target, &g_hero.motion.body_center);
        }
        if (fast_dec_timer(&vars->random_look_timer)) {
            vars->random_look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
            BuildSphericalOffset(&vars->look_target, 6.0f, heading, pitch);
            FastVecAdd(&vars->look_target, &vars->look_target, &moby->pos);
        }
        if (vars->hero_look_timer != 0) {
            qcopy(&target_position, &g_hero.motion.body_center);
            rotation_step = 0.03f;
            rotation_limit = 0.3f;
        } else {
            qcopy(&target_position, &vars->look_target);
        }
    }
    if (look_enabled) {
        qcopy(&head_position, &moby->pos);
        head_position.f[2] += 1.0f;
        FastVecSub(&direction, &target_position, &head_position);
        yaw = FastSubRots(fast_atan2(direction.f[0], direction.f[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(&direction), direction.f[2]);
        if (yaw > DEG(90)) {
            yaw = DEG(90);
        } else if (yaw < -DEG(90)) {
            yaw = -DEG(90);
        }
        if (pitch > DEG(30)) {
            pitch = DEG(30);
        } else if (pitch < -DEG(30)) {
            pitch = -DEG(30);
        }
        vars->joints[0].pitch = pitch;
        vars->joints[0].yaw = yaw * 0.6f;
        vars->joints[1].yaw = yaw * 0.4f;
    }

    /* A high jump in front of her adds one, crouching takes one away every 10 frames. */
    if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 15.0f &&
        FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x,
                                             g_hero.motion.pos.f[1] - moby->pos.y)) < DEG(70)) {
        if (g_hero.state.current == HERO_STATE_HIGH_JUMP && g_hero.state_timer == 15) {
            vars->growth_count++;
            if (vars->growth_count > 20) {
                vars->growth_count = 20;
            }
            g_breast_growth_count = vars->growth_count;
        }
        if (g_hero.state.current == HERO_STATE_CROUCH && scale_ticks(20) < g_hero.state_timer &&
            rilgar_frame_count % 10 == 0) {
            vars->growth_count--;
            if (vars->growth_count < 0) {
                vars->growth_count = 0;
            }
            g_breast_growth_count = vars->growth_count;
        }
    }
    if (rilgar_game_mode != GAME_MODE_CUTSCENE) {
        update_hoverboard_girl_boobs_animation(moby, vars);
        if ((gCheats[CHEAT_BIG_HEAD_NPCS]) != 0) {
            vars->joints[0].scale = 2.75f;
        }
        update_joint_turn(moby, &vars->joints[0], 0, rotation_step * g_frame_scale_sq,
                          rotation_limit * g_frame_scale_sq);
        {
            float fs = g_frame_scale_sq;
            update_joint_turn(moby, &vars->joints[1], 1, rotation_step * fs, rotation_limit * fs);
        }
    }
}

/* ---- Qwark's bouncer ---- */

extern char qwarks_bouncer_dialogue_name[];
extern unsigned char level_available[];

/* Of the bouncer and the salesman. */
enum SellerState { SELLER_SETS_UP = 0, SELLER_WAITS = 1 };

/* Steps of the bouncer's talk: the hero has paid. */
enum BouncerStep { BOUNCER_SOLD = 5 };

/* Vars of Qwark's bouncer. */
typedef struct QwarksBouncerVars {
    DialogState dialog; /* 0x00 */
    JointTurn head; /* 0x40: joint 0 */
    JointTurn waist; /* 0xC0: joint 1 */
    s32 unk_140; /* 0x140: 7 in the level; nothing reads it */
    s32 idle_timer; /* 0x144: frames until he fidgets */
    s32 moving_timer; /* 0x148: he looks at the hero until it is 0 */
    s32 target_timer; /* 0x14C: frames until he looks elsewhere */
    f32 target[4]; /* 0x150: the place he looks at */
} QwarksBouncerVars;

/* Animations (Moby.seq). */
#define SELLER_ANIM_STANDS 0
#define SELLER_ANIM_FIDGETS 1

/* Qwark's bouncer: sells the way in, opens Umbris after the last scene, and is gone once Umbris is open. */
void qwarks_bouncer_update(char *m) {
    struct Moby *moby;
    QwarksBouncerVars *vars;
    char *p;
    Hero *hero;
    float rate;
    float damping;
    int tracking;
    float s_target[4];
    float s_eye[4];
    float s_delta[4];

    moby = (struct Moby *)m;
    vars = (QwarksBouncerVars *)moby->pvars;
    attach_big_head_cheat_manipulator(m);
    if (!vars) {
        return;
    }
    switch (moby->state) {
        case SELLER_SETS_UP:
            if (level_available[LEVEL_UMBRIS] != 0) {
                DeleteMoby(m);
                return;
            }
            vars->dialog.name = qwarks_bouncer_dialogue_name;
            moby->state = SELLER_WAITS;
            DialogRequest_Init(m, &vars->dialog);
            vars->dialog.range = 3.7f;
            init_moby_height_range(m);
            break;
        case SELLER_WAITS:
            if (Npc_TryStartDialog(m, &vars->dialog)) {
                set_hero_in_front_of_moby_after_scene(2.5f, m);
            }
            if (vars->dialog.last_step == BOUNCER_SOLD) {
                unlock_planet(LEVEL_UMBRIS);
                memcard_Save(0, -1);
                DeleteMoby(m);
                return;
            }
            if (moby->next_seq == SELLER_ANIM_STANDS && fast_dec_timer(&vars->idle_timer)) {
                int idle_animation;
                vars->idle_timer = truncate_float_to_s32(scale_frames(random_float_between(1200.0f, 2400.0f)));
                idle_animation = 2;
                if (random_integer_below(2)) {
                    idle_animation = 1;
                }
                if (moby->next_seq != idle_animation) {
                    MobyBlendAnimation(m, idle_animation, 0, scale_ticks(10));
                }
            } else if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != SELLER_ANIM_STANDS) {
                MobyBlendAnimation(m, SELLER_ANIM_STANDS, 0, scale_ticks(10));
            }
            break;
    }
    /* Looks at the hero while they move, else at a random place in front. */
    rate = 0.02f;
    damping = 0.3f;
    tracking = 0;
    if (moby->next_seq == SELLER_ANIM_STANDS) {
        p = &g_hero.motion.pos;
        tracking = 1;
        if (vec_distance_xy(&moby->pos, p) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2((hero = (Hero *)(p - 128))->motion.body_center.f[0] - moby->pos.x,
                                                 hero->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f) {
                vars->moving_timer = scale_ticks(120);
            } else {
                fast_dec_timer(&vars->moving_timer);
            }
        } else if (vars->moving_timer != 0) {
            vars->moving_timer = 0;
            qcopy(vars->target, &g_hero.motion.body_center);
        }
        if (fast_dec_timer(&vars->target_timer)) {
            float heading;
            vars->target_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(vars->target, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(vars->target, vars->target, &moby->pos);
        }
        if (vars->moving_timer != 0) {
            qcopy(s_target, &g_hero.motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(s_target, vars->target);
        }
    }
    if (tracking) {
        float yaw;
        float pitch;
        qcopy(s_eye, &moby->pos);
        s_eye[2] += 1.0f;
        FastVecSub(s_delta, s_target, s_eye);
        yaw = FastSubRots(fast_atan2(s_delta[0], s_delta[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(s_delta), s_delta[2]);
        if (yaw > DEG(90)) {
            yaw = DEG(90);
        } else if (yaw < -DEG(90)) {
            yaw = -DEG(90);
        }
        if (pitch > DEG(30)) {
            pitch = DEG(30);
        } else if (pitch < -DEG(30)) {
            pitch = -DEG(30);
        }
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.5f;
        vars->waist.yaw = yaw * 0.5f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        vars->head.scale = 2.75f;
    }
    update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &vars->waist, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

/* ---- Shady salesman ---- */

extern char shady_salesman_dialogue_name[];

/* Steps of the salesman's talk: the hero has paid. */
enum SalesmanStep { SALESMAN_SOLD = 3, SALESMAN_SOLD_2 = 4 };

/* Vars of the shady salesman. */
typedef struct ShadySalesmanVars {
    DialogState dialog; /* 0x00 */
    JointTurn head; /* 0x40: joint 0 */
    JointTurn waist; /* 0xC0: joint 1 */
    f32 target[4]; /* 0x140: the place he looks at */
    s32 unk_150; /* 0x150: 0 in the level, at the place where the two above have a number; nothing reads it */
    s32 idle_timer; /* 0x154: frames until he fidgets */
    s32 moving_timer; /* 0x158: he looks at the hero until it is 0 */
    s32 target_timer; /* 0x15C: frames until he looks elsewhere */
} ShadySalesmanVars;

/* Shady salesman: sells the RYNO, and is gone once the hero has it. */
void shady_salesman_update(Moby *m) {
    Moby *moby = m;
    ShadySalesmanVars *vars;
    Hero *hero;
    char *p;
    float rate;
    float damping;
    int tracking;
    float s_target[4];
    float s_eye[4];
    float s_delta[4];

    vars = (ShadySalesmanVars *)moby->pvars;
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, rilgar_camera_pos) < 40.0f) {
            set_ground_height_band(m);
            moby->shadow_range = 32;
        }
    }
    switch (moby->state) {
        case SELLER_SETS_UP:
            if (items_acquired[ITEM_RYNO] != 0) {
                DeleteMoby(m);
                return;
            }
            moby->pos.z += 0.5f;
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
            vars->dialog.name = shady_salesman_dialogue_name;
            moby->state = SELLER_WAITS;
            DialogRequest_Init(m, &vars->dialog);
            break;
        case SELLER_WAITS:
            if (Npc_TryStartDialog(m, &vars->dialog)) {
                set_hero_in_front_of_moby_after_scene(2.0f, m);
            }
            if (vars->dialog.last_step >= SALESMAN_SOLD && vars->dialog.last_step <= SALESMAN_SOLD_2) {
                grant_inventory_item(ITEM_RYNO, 1);
                queue_dialogue_message(TEXT_BOUGHT_RYNO, -1);
                memcard_Save(0, -1);
                DeleteMoby(m);
                return;
            }
            if (moby->next_seq == SELLER_ANIM_STANDS && fast_dec_timer(&vars->idle_timer)) {
                vars->idle_timer = truncate_float_to_s32(scale_frames(random_float_between(1200.0f, 2400.0f)));
                if (moby->next_seq != SELLER_ANIM_FIDGETS) {
                    MobyBlendAnimation(m, SELLER_ANIM_FIDGETS, 0, scale_ticks(10));
                }
            } else if (moby->next_seq == SELLER_ANIM_FIDGETS && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(m, SELLER_ANIM_STANDS, 0, scale_ticks(10));
            }
            break;
    }
    /* Looks at the hero while they move, else at a random place in front. */
    rate = 0.02f;
    damping = 0.3f;
    tracking = 0;
    if (moby->next_seq == SELLER_ANIM_STANDS) {
        p = &g_hero.motion.pos;
        tracking = 1;
        if (vec_distance_xy(&moby->pos, p) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2((hero = (Hero *)(p - 128))->motion.body_center.f[0] - moby->pos.x,
                                                 hero->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f) {
                vars->moving_timer = scale_ticks(120);
            } else {
                fast_dec_timer(&vars->moving_timer);
            }
        } else if (vars->moving_timer != 0) {
            vars->moving_timer = 0;
            qcopy(vars->target, &g_hero.motion.body_center);
        }
        if (fast_dec_timer(&vars->target_timer)) {
            float heading;
            vars->target_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(vars->target, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(vars->target, vars->target, &moby->pos);
        }
        if (vars->moving_timer != 0) {
            qcopy(s_target, &g_hero.motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(s_target, vars->target);
        }
    }
    if (tracking) {
        float yaw;
        float pitch;
        qcopy(s_eye, &moby->pos);
        s_eye[2] += 1.0f;
        FastVecSub(s_delta, s_target, s_eye);
        yaw = FastSubRots(fast_atan2(s_delta[0], s_delta[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(s_delta), s_delta[2]);
        if (yaw > DEG(90)) {
            yaw = DEG(90);
        } else if (yaw < -DEG(90)) {
            yaw = -DEG(90);
        }
        if (pitch > DEG(30)) {
            pitch = DEG(30);
        } else if (pitch < -DEG(30)) {
            pitch = -DEG(30);
        }
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.6f;
        vars->waist.yaw = yaw * 0.4f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        vars->head.scale = 2.75f;
    }
    update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &vars->waist, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

/* ---- Shark water ---- */

extern int hero_in_shark_water MACRO_ADDR;
extern float shark_water_place[4] MACRO_ADDR;

enum SharkWaterState { SHARK_WATER_SETS_UP = 0, SHARK_WATER_ACTIVE = 1 };

/* Shark water: while the hero is in the volume they cannot dive, and the sharkigator gets their place at the height of
   the sea.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l05/gameplay/entities/0030d6a0.c, FUN_L05_00318a68. */
void shark_water_update(Moby *m) {
    int state = m->state;
    int *cuboid = ((int *)m->pvars);
    char *hero_place;

    switch (state) {
        case SHARK_WATER_SETS_UP:
            m->state = SHARK_WATER_ACTIVE;
            m->flags |= MOBY_HIDDEN;
            m->update_dist = 255;
            m->collision = 0;
            break;
        case SHARK_WATER_ACTIVE:
            hero_place = &g_hero.motion.pos;
            if (is_point_in_cuboid(hero_place, *cuboid) != 0) {
                hero_in_shark_water = state;
                qcopy(shark_water_place, hero_place);
                g_hero.dive_lockout = 5;
                shark_water_place[3] = 48.0f; /* radius (assumed) */
                shark_water_place[2] =
                    FastSin((float)(rilgar_frame_count % 360) * 0.017444444f - 3.14f) * 0.25f + 59.5f;
            } else {
                hero_in_shark_water = 0;
            }
            break;
    }
}

/* ---- Television ---- */

extern int rilgar_game_mode;
extern float television_scale_multiplier_gp SDATA(television_scale_multiplier_gp);

typedef struct TelevisionVars {
    f32 phase; /* 0x00: angle of the bobbing */
    f32 base_z; /* 0x04 */
} TelevisionVars;

/* Television: floats up and down by 1. Hidden in scenes. */
void television_update(unsigned char *moby) {
    enum { TELEVISION_SETS_UP = 0, TELEVISION_FLOATS = 1 };
    struct Moby *m = (struct Moby *)moby;
    float bobbing_phase;
    TelevisionVars *vars = (TelevisionVars *)m->pvars;
    int g;
    m->scale = m->pclass->scale * television_scale_multiplier_gp;
    switch (m->state) {
        case TELEVISION_SETS_UP:
            m->state = TELEVISION_FLOATS;
            vars->phase = random_angle_radians();
            vars->base_z = m->pos.z;
            break;
        case TELEVISION_FLOATS:
            g = rilgar_game_mode;
            if (g == GAME_MODE_CUTSCENE) {
                m->visible = 0;
                m->flags |= MOBY_HIDDEN;
            } else {
                m->visible = 1;
                m->flags &= (u16)~MOBY_HIDDEN;
            }
            bobbing_phase = FastAddRots(vars->phase, g_frame_time * DEG(50));
            vars->phase = bobbing_phase;
            m->pos.z = vars->base_z + FastSin(bobbing_phase);
            break;
    }
}

/* ---- Taxi ---- */

extern void initialize_taxi_stop_state_l05(Moby *);
extern void select_taxi_route(Moby *);

extern int g_current_level_index MACRO_ADDR;

enum TaxiState {
    TAXI_SETS_UP = 0,
    TAXI_WAITS = 1,
    TAXI_HIDES = 2, /* has no code: move_hidden_taxi_to_free_stop ends it */
    TAXI_STARTS = 3,
    TAXI_FOLLOWS_PATH = 4,
    TAXI_LANDS = 5,
    TAXI_NOT_THERE_YET = 6
};

/* Taxi: waits for Triangle, flies along its path and lands at the next stop. The taxi that stands there hides;
   when this one has landed, it moves that one to the stop it came from. */
void taxi_update_l05(Moby *moby) {
    TaxiVars *taxi_data = (TaxiVars *)moby->pvars;
    float old_position[4], old_rotation[4], position_delta[4], from_pos[4], to_pos[4], from_rot[4], to_rot[4],
        hero_offset[4];
    struct Hero *pickup_hero;
    struct Hero *travel_hero;
    float z;
    struct Moby *destination_stop_moby;
    VoicePoolRow *voice_row;
    LevelCuboid *tab;
    float *qa;
    unsigned char *t;
    int k;
    int voice_slot_index;
    int s;
    qcopy(old_position, &moby->pos);
    qcopy(old_rotation, &moby->rot);
    set_moby_map_point_state(moby, (moby->flags ^ 1) & 1);
    switch (moby->state) {
        case TAXI_SETS_UP:
            taxi_data->unk_B0 = -1;
            taxi_data->voice = -1;
            initialize_taxi_stop_state_l05(moby);
            break;
        case TAXI_WAITS:
            pickup_hero = &g_hero;
            if (((char *)pickup_hero->ground_moby) == moby && pickup_hero->air_frames.s == 0) {
                /* A whole matrix: it goes on into the three arrays after from_pos. */
                matrix_from_basis_rows(from_pos, &moby->rot_row0);
                FastVecSub(hero_offset, &pickup_hero->motion.pos, &moby->pos);
                hero_offset[3] = 0;
                transform_vector(hero_offset, hero_offset, from_pos);
                if (absolute_float(hero_offset[1]) < 1.2f && hero_offset[0] < 1.0f && -0.75f < hero_offset[0]) {
                    select_taxi_route(moby);
                    ask_taxi_destination(moby);
                    if (*(int *)pad0_pressed & PAD_TRIANGLE) {
                        moby->state = TAXI_STARTS;
                        destination_stop_moby = find_taxi_at_stop(moby, taxi_data->end_stop);
                        if (destination_stop_moby != 0) {
                            destination_stop_moby->state = TAXI_HIDES;
                            destination_stop_moby->flags |= MOBY_HIDDEN;
                            destination_stop_moby->visible = 0;
                            destination_stop_moby->collision = 0;
                        }
                    }
                }
            }
            break;
        case TAXI_STARTS:
            ApproachWithVelocity_v(1.0f, g_frame_time_sq, g_frame_time_sq, g_frame_time * 0.5f, &taxi_data->blend,
                                   &taxi_data->blend_vel);
            qa = from_pos;
            s = taxi_data->stop[taxi_data->start_stop];
            tab = rilgar_cuboids;
            qcopy(qa, &tab[s].pos);
            qcopy(from_rot, &tab[s].rot);
            z = 0.0f;
            sample_camera_path(z, (int *)taxi_data->path, 0, to_pos, to_rot, 0);
            lerp_vector(&taxi_data->base_pos, from_pos, to_pos, taxi_data->blend);
            taxi_data->base_rot.y = FastAddRots(FastSubRots(to_rot[1], from_rot[1]) * taxi_data->blend, from_rot[1]);
            taxi_data->base_rot.z = FastAddRots(FastSubRots(to_rot[2], from_rot[2]) * taxi_data->blend, from_rot[2]);
            if (1.0f <= taxi_data->blend) {
                taxi_data->blend = z;
                taxi_data->blend_vel = z;
                moby->state = TAXI_FOLLOWS_PATH;
            }
            break;
        case TAXI_FOLLOWS_PATH:
            if (advance_taxi_on_route(moby)) {
                *(int *)&taxi_data->blend = 0;
                *(int *)&taxi_data->blend_vel = 0;
                moby->state = TAXI_LANDS;
            }
            break;
        case TAXI_LANDS:
            ApproachWithVelocity_v(1.0f, g_frame_time_sq, g_frame_time_sq, g_frame_time * 0.5f, &taxi_data->blend,
                                   &taxi_data->blend_vel);
            qa = to_pos;
            s = taxi_data->stop[taxi_data->end_stop];
            tab = rilgar_cuboids;
            qcopy(qa, &tab[s].pos);
            qcopy(to_rot, &tab[s].rot);
            sample_camera_path((float)taxi_data->path->count, (int *)taxi_data->path, 0, from_pos, from_rot, 0);
            lerp_vector(&taxi_data->base_pos, from_pos, to_pos, taxi_data->blend);
            taxi_data->base_rot.y = FastAddRots(FastSubRots(to_rot[1], from_rot[1]) * taxi_data->blend, from_rot[1]);
            taxi_data->base_rot.z = FastAddRots(FastSubRots(to_rot[2], from_rot[2]) * taxi_data->blend, from_rot[2]);
            if (1.0f <= taxi_data->blend) {
                *(int *)&taxi_data->blend = 0;
                *(int *)&taxi_data->blend_vel = 0;
                moby->state = TAXI_WAITS;
                move_hidden_taxi_to_free_stop(moby);
            }
            break;
        case TAXI_NOT_THERE_YET:
            t = saved_mission_state;
            k = g_current_level_index * 16;
            if (t[taxi_data->mission_a + k] == MISSION_DONE || t[taxi_data->mission_b + k] == MISSION_DONE) {
                struct MobyClass *model = moby->pclass;
                unsigned short flags = moby->flags;
                int value = model->collision;
                moby->visible = 1;
                moby->collision = value;
                moby->flags = flags & (u16)~MOBY_HIDDEN;
                moby->state = TAXI_WAITS;
            }
            break;
    }
    sway_taxi(moby);
    if (moby->state >= TAXI_STARTS && moby->state <= TAXI_LANDS) {
        travel_hero = &g_hero;
        travel_hero->jump_lock_timer = 2; /* they cannot jump off */
        travel_hero->carried_timer = 2;
        lay_taxi_barrier_path(moby);
        if (voice_is_playing(moby, taxi_data->voice) == 0) {
            taxi_data->voice = Moby_PlaySound(0, 4, moby);
        }
    } else if (voice_is_playing(moby, taxi_data->voice) != 0) {
        voice_slot_index = taxi_data->voice;
        if (voice_slot_index != -1) {
            voice_row = (VoicePoolRow *)(VIA_BASE(voice_pool) + voice_slot_index * VOICE_ROW_SIZE);
            if (voice_row->owner == moby && voice_row->state != VOICE_FREE) {
                Sound_StopSlot(voice_slot_index);
            }
        }
        taxi_data->voice = -1;
    }
    FastVecSub(position_delta, &moby->pos, old_position);
    get_moby_ride_from_poses(&taxi_data->ride, position_delta, old_rotation, &moby->rot);
}

/* Finds the stop the taxi stands at and shows it. The taxi at the ship comes only after a mission.
   BUG: with no stop near, start_stop stays -1, and the end reads the word before stop[]. Each of the five taxis is
   placed at a stop (measured). */
void initialize_taxi_stop_state_l05(Moby *moby) {
    TaxiVars *data = (TaxiVars *)moby->pvars;
    int *list = &data->stop[0];
    int i;
    int idx;
    char *g;
    data->start_stop = -1;
    for (i = 0; i < 5; i++) {
        if (fast_vec_dist(&moby->pos, &((LevelCuboid *)rilgar_cuboids)[list[i]].pos) < 1.0f) {
            data->start_stop = i;
        }
    }
    switch (data->start_stop) {
        case TAXI_STOP_SHIP:
            if (saved_mission_state[g_current_level_index][data->mission_a] == MISSION_DONE ||
                saved_mission_state[g_current_level_index][data->mission_b] == MISSION_DONE) {
                int v = moby->pclass->collision;
                moby->visible = 1;
                moby->collision = v;
                moby->flags = moby->flags & ~MOBY_HIDDEN;
                moby->state = TAXI_WAITS;
            } else {
                moby->state = TAXI_NOT_THERE_YET;
                moby->visible = 0;
                moby->flags = moby->flags | MOBY_HIDDEN;
                moby->collision = 0;
            }
            break;
        case TAXI_STOP_DOCKS:
        case TAXI_STOP_DOWNTOWN:
        case TAXI_STOP_QWARK:
        case TAXI_STOP_RACEWAY: {
            int v = moby->pclass->collision;
            moby->visible = 1;
            moby->collision = v;
            moby->flags = moby->flags & ~MOBY_HIDDEN;
            moby->state = TAXI_WAITS;
        } break;
    }
    {
        int *selected = list;
        selected += data->start_stop;
        idx = *selected << 7;
    }
    g = (char *)rilgar_cuboids;
    qcopy(&data->base_pos, &((LevelCuboid *)(idx + (int)g))->pos);
    qcopy(&data->base_rot, &((LevelCuboid *)(idx + (int)g))->rot);
}

/* Picks the path and the end stop for the stop the taxi stands at.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l05/unclassified_0030d6a0.c, FUN_L05_003193a8. */
void select_taxi_route(Moby *moby) {
    TaxiVars *d = (TaxiVars *)moby->pvars;
    LevelPath *path;
    float inv, a, b, r;
    switch (d->start_stop) {
        case TAXI_STOP_DOCKS:
            d->path = (LevelPath *)rilgar_paths[d->route[0]];
            d->end_stop = TAXI_STOP_DOWNTOWN;
            break;
        case TAXI_STOP_DOWNTOWN:
            d->path = (LevelPath *)rilgar_paths[d->route[1]];
            d->end_stop = TAXI_STOP_DOCKS;
            break;
        case TAXI_STOP_SHIP:
            if (saved_mission_state[g_current_level_index][d->mission_a] != MISSION_DONE) {
                d->path = (LevelPath *)rilgar_paths[d->route[2]];
                d->end_stop = TAXI_STOP_QWARK;
            } else {
                d->path = (LevelPath *)rilgar_paths[d->route[4]];
                d->end_stop = TAXI_STOP_RACEWAY;
            }
            break;
        case TAXI_STOP_QWARK:
            d->path = (LevelPath *)rilgar_paths[d->route[3]];
            d->end_stop = TAXI_STOP_SHIP;
            break;
        case TAXI_STOP_RACEWAY:
            d->path = (LevelPath *)rilgar_paths[d->route[5]];
            d->end_stop = TAXI_STOP_SHIP;
            break;
    }
    path = d->path;
    r = fast_vec_dist(&path->points[0], &path->points[1]);
    a = g_frame_time * 20.0f;
    b = g_frame_time_sq * 5.0f;
    inv = 1.0f / (r * (float)((LevelPath *)d->path)->count);
    *(int *)&d->blend_vel = 0;
    *(int *)&d->blend = 0;
    d->path_speed = a * inv;
    d->path_accel = b * inv;
}

/* ---- Qwark's trailer ---- */

/* Qwark's trailer: hidden in scenes. */
void qwarks_trailer_update(Moby *moby) {
    if (rilgar_game_mode == GAME_MODE_CUTSCENE) {
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
    } else {
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
    }
}
/* The else branch of qwarks_trailer_update: that jumps here in the game, so the split took it for a function. */
INCLUDE_ASM("asm/overlays", func_L05_0031B15C);

/* ---- Helpdesk hints ---- */

extern int gameplay_event_frame_count MACRO_ADDR;
extern char hero_pos[];
extern int hero_control_mode[];
extern int weapon_ammo_counts_15[];
extern int mission_death_counts[];
extern MoveUsage help_records[];
extern MoveUsage usage_stats[];
extern MoveUsage item_usage_entry20_base[]; /* 20 rows into item_usage */
extern unsigned char gSpecialItems[];
extern unsigned char item_available[];

/* Vars of the Helpdesk hints. The volumes are cuboids of the level. */
typedef struct HelpHintsVars {
    f32 last_pos[4]; /* 0x00: of the hero, in the last frame */
    f32 last_ground_pos[4]; /* 0x10: where they last stood on something */
    s32 mission; /* 0x20: BUY_WEAPONS is about it */
    s32 faucet_volume; /* 0x24: with the Insta-Faucets */
    s32 unk_28; /* 0x28: 41 in the level; nothing reads it, nor the other unknown ones */
    s32 mission_volume; /* 0x2C */
    s32 unk_30; /* 0x30: 23 in the level, as mission_volume; not read here */
    s32 gap_volume[2]; /* 0x34: at the gap for the stretch jump */
    s32 unk_3C; /* 0x3C: 56 in the level; not read here */
    s32 map_volume; /* 0x40 */
    s32 unk_44; /* 0x44: 54 in the level; not read here */
    s32 blaster_volume; /* 0x48 */
    s32 unk_4C; /* 0x4C: 59 in the level; not read here */
    s32 water_volume; /* 0x50 */
    s32 button; /* 0x54: number of a floor button that it presses for the hero, -1 once done */
    s32 button_mission; /* 0x58 */
    u8 pad_5C[4];
    s32 falls; /* 0x60: into the water at the gap */
    u8 pad_64[4];
    s32 surface_frames; /* 0x68: at the surface in water_volume */
} HelpHintsVars;

/* Helpdesk hints of the level: each asks for its text when the hero is in its place and has not done the thing yet.
   KEPT: 8204, 636 and 0x28E from hero_pos are g_hero.state.control_mode, ground_moby and air_frames.s; with g_hero the
   compiler forms the address anew. */
void help_hints_update_l05(Moby *moby) {
    HelpHintsVars *data = (HelpHintsVars *)moby->pvars;
    int value, elapsed, limit;
    char *pp;
    moby->update_dist = 255;

    /* Dive: 6 seconds at the surface, and not told on this level. No more once they have dived. */
    if (is_point_in_cuboid(hero_pos, data->water_volume)) {
        if (*(int *)(hero_pos + 8204) == HERO_MODE_WATER_SURFACE && data->surface_frames++ > scale_ticks(360)) {
            if ((unsigned int)(help_records[HELP_RECORD_DIVE_AND_RISE].level_mask & (1 << g_current_level_index)) < 1) {
                help_request(HELP_DIVE_AND_RISE, HELP_RECORD_DIVE_AND_RISE);
            }
        } else if (hero_control_mode[0] == HERO_MODE_SWIM ||
                   gSpecialItems[SPECIAL_ITEM_NOVALIS_CRANK_DONE + 1] /* the second bolt crank of Novalis is done */) {
            help_records[HELP_RECORD_DIVE_AND_RISE].count = HELP_RECORD_NEVER;
        }
    }
    /* Map: an hour of play since the last frame in a level that has its map (USAGE_MAP), and not told on this
       level. */
    if (is_point_in_cuboid(hero_pos, data->map_volume)) {
        elapsed = scale_ticks(gameplay_event_frame_count) - usage_stats[USAGE_MAP].last_time * USAGE_TIME_UNIT;
        limit = (int)((float)scale_ticks(3600) * 60.0f);
        if (limit < elapsed &&
            (unsigned int)(help_records[HELP_RECORD_MAP_WHEN_LOST].level_mask & (1 << g_current_level_index)) < 1) {
            help_request(HELP_MAP_WHEN_LOST, HELP_RECORD_MAP_WHEN_LOST);
        }
    }
    /* Rise: in the first second of the level, when they have drowned and never held Cross hard. */
    if (rilgar_frame_count < scale_ticks(60) && usage_stats[USAGE_DROWN].count &&
        !usage_stats[USAGE_SWIM_HARD_PRESS].count && help_records[HELP_RECORD_RISE_QUICKLY].level_mask >= 0) {
        help_request(HELP_RISE_QUICKLY, HELP_RECORD_RISE_QUICKLY);
    }
    /* Hold to rise: the same, when they drowned while they tapped Cross. */
    if (rilgar_frame_count < scale_ticks(60) && usage_stats[USAGE_DROWN_TAPPING_CROSS].count) {
        if (help_records[HELP_RECORD_HOLD_TO_RISE].level_mask >= 0) {
            help_request(HELP_HOLD_TO_RISE, HELP_RECORD_HOLD_TO_RISE);
        }
        usage_stats[USAGE_DROWN_TAPPING_CROSS].count = 0;
    }
    /* Needs the Hydrodisplacer: at the faucets, at once, and again when they were away for 8 to 18 seconds at 60 Hz:
       last_time counts in 10 seconds. */
    if (!item_available[ITEM_HYDRODISPLACER]) {
        pp = hero_pos;
        if (is_point_in_cuboid(pp, data->faucet_volume) && !*(int *)(pp + 636)) {
            elapsed = scale_ticks(gameplay_event_frame_count) -
                      help_records[HELP_RECORD_NEED_HYDRODISPLACER_RILGAR].last_time * USAGE_TIME_UNIT;
            limit = (int)((float)scale_ticks(18) * 60.0f);
            if (limit < elapsed ||
                help_records[HELP_RECORD_NEED_HYDRODISPLACER_RILGAR].last_time * USAGE_TIME_UNIT == 0) {
                help_request(HELP_NEED_HYDRODISPLACER_RILGAR, HELP_RECORD_NEED_HYDRODISPLACER_RILGAR);
            } else {
                value = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                if (help_records[HELP_RECORD_NEED_HYDRODISPLACER_RILGAR].last_time < value) {
                    help_records[HELP_RECORD_NEED_HYDRODISPLACER_RILGAR].last_time =
                        scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                }
            }
        }
    }
    /* Use the Hydrodisplacer: the same, but the first visit is only noted. No more once they have used it. */
    if (item_available[ITEM_HYDRODISPLACER]) {
        pp = hero_pos;
        if (is_point_in_cuboid(pp, data->faucet_volume) && !*(int *)(pp + 636)) {
            if (help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].count != 0) {
                elapsed = scale_ticks(gameplay_event_frame_count) -
                          help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].last_time * USAGE_TIME_UNIT;
                limit = (int)((float)scale_ticks(18) * 60.0f);
                if (limit < elapsed ||
                    help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].last_time * USAGE_TIME_UNIT == 0) {
                    help_request(HELP_HYDRODISPLACER_FAUCETS, HELP_RECORD_HYDRODISPLACER_FAUCETS);
                } else {
                    value = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                    if (help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].last_time < value) {
                        help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].last_time =
                            scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                    }
                }
            } else {
                help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].count++;
                value = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                if (help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].last_time < value) {
                    help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].last_time =
                        scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                }
                help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].level_mask =
                    help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].level_mask | (1 << g_current_level_index) |
                    USAGE_ANYWHERE;
            }
        }
        if (hero_control_mode[0] == HERO_MODE_HYDRODISPLACER) {
            help_records[HELP_RECORD_HYDRODISPLACER_FAUCETS].count = -1;
        }
    }
    /* Buy weapons: at most twice, after three deaths in the mission. */
    if (help_records[HELP_RECORD_BUY_WEAPONS].count < 2) {
        if (saved_mission_state[g_current_level_index][data->mission] == MISSION_DONE) {
            if (help_records[HELP_RECORD_RILGAR_MISSION_DONE].count < HELP_RECORD_NEVER) {
                help_records[HELP_RECORD_RILGAR_MISSION_DONE].count =
                    help_records[HELP_RECORD_RILGAR_MISSION_DONE].count + 1;
            }
            value = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            if (help_records[HELP_RECORD_RILGAR_MISSION_DONE].last_time < value) {
                help_records[HELP_RECORD_RILGAR_MISSION_DONE].last_time =
                    scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            }
            help_records[HELP_RECORD_RILGAR_MISSION_DONE].level_mask =
                help_records[HELP_RECORD_RILGAR_MISSION_DONE].level_mask | (1 << g_current_level_index) |
                USAGE_ANYWHERE;
        } else if (mission_death_counts[data->mission] > 2 && is_point_in_cuboid(hero_pos, data->mission_volume)) {
            /* BUG: uses of the weapons are counted in item_usage, 20 rows before this. So using one does not hold the
               hint back. */
            elapsed = scale_ticks(gameplay_event_frame_count) -
                      item_usage_entry20_base[ITEM_PYROCITOR].last_time * USAGE_TIME_UNIT;
            if (scale_ticks(18000) < elapsed) {
                elapsed = scale_ticks(gameplay_event_frame_count) -
                          item_usage_entry20_base[ITEM_BLASTER].last_time * USAGE_TIME_UNIT;
                if (scale_ticks(18000) < elapsed) {
                    elapsed = scale_ticks(gameplay_event_frame_count) -
                              item_usage_entry20_base[ITEM_GLOVE_OF_DOOM].last_time * USAGE_TIME_UNIT;
                    if (scale_ticks(18000) < elapsed) {
                        elapsed = scale_ticks(gameplay_event_frame_count) -
                                  item_usage_entry20_base[ITEM_BOMB_GLOVE].last_time * USAGE_TIME_UNIT;
                        if (scale_ticks(18000) < elapsed) {
                            elapsed = scale_ticks(gameplay_event_frame_count) -
                                      item_usage_entry20_base[ITEM_MINE_GLOVE].last_time * USAGE_TIME_UNIT;
                            if (scale_ticks(18000) < elapsed && help_records[HELP_RECORD_BUY_WEAPONS].level_mask >= 0) {
                                help_request(HELP_BUY_WEAPONS, HELP_RECORD_BUY_WEAPONS);
                            }
                        }
                    }
                }
            }
        }
    }
    /* Turbo: once, on the hoverboard with the Zoomerator. */
    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] && help_records[HELP_RECORD_ZOOMERATOR_TURBO].count == 0 &&
        hero_control_mode[0] == HERO_MODE_HOVERBOARD) {
        help_request(HELP_ZOOMERATOR_TURBO, HELP_RECORD_ZOOMERATOR_TURBO);
    }
    /* Stretch jump: they fell into the water at the gap twice. No more once they have done the jump there. */
    if (help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].count == 0) {
        if (g_hero.state.current == HERO_STATE_PACK_JUMP &&
            (is_point_in_cuboid(&g_hero.motion.pos, data->gap_volume[0]) ||
             is_point_in_cuboid(&g_hero.motion.pos, data->gap_volume[1]))) {
            if (help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].count < HELP_RECORD_NEVER) {
                help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].count =
                    help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].count + 1;
            }
            value = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            if (help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].last_time < value) {
                help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].last_time =
                    scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            }
            help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].level_mask =
                help_records[HELP_RECORD_STRETCH_JUMP_RILGAR].level_mask | (1 << g_current_level_index) |
                USAGE_ANYWHERE;
        }
        if (g_hero.state.control_mode == HERO_MODE_WATER_SURFACE) {
            if (is_point_in_cuboid(data->last_ground_pos, data->gap_volume[0]) ||
                is_point_in_cuboid(data->last_ground_pos, data->gap_volume[1])) {
                clear_vector(data->last_ground_pos);
                data->falls++;
            }
        } else if (data->falls > 1 && (is_point_in_cuboid(&g_hero.motion.pos, data->gap_volume[0]) ||
                                       is_point_in_cuboid(&g_hero.motion.pos, data->gap_volume[1]))) {
            help_request(HELP_STRETCH_JUMP_RILGAR, HELP_RECORD_STRETCH_JUMP_RILGAR);
        }
    }
    /* Aim the Blaster: once, with 20 shots, when they never looked around. */
    if (!usage_stats[USAGE_LOOK].count && !help_records[HELP_RECORD_AIM_BLASTER].count &&
        item_available[ITEM_BLASTER] && is_point_in_cuboid(hero_pos, data->blaster_volume) &&
        weapon_ammo_counts_15[0] >= 20) {
        help_request(HELP_AIM_BLASTER, HELP_RECORD_AIM_BLASTER);
    }
    /* Presses the button when both missions are done and they come back, by loading or on a taxi or a button. */
    value = data->button;
    if (value != -1 && saved_mission_state[g_current_level_index][data->button_mission] == MISSION_DONE &&
        saved_mission_state[g_current_level_index][data->mission] == MISSION_DONE &&
        (rilgar_frame_count < 5 ||
         (g_hero.ground_moby && (((struct Moby *)g_hero.ground_moby)->oclass == MOBY_CLASS_TAXI_998 ||
                                 ((struct Moby *)g_hero.ground_moby)->oclass == MOBY_CLASS_FLOOR_BUTTON)))) {
        press_floor_button(&((Moby *)rilgar_mobys_r)[value]);
        data->button = -1;
    }
    qcopy(data->last_pos, hero_pos);
    if (!HERO_OF_POS(hero_pos)->air_frames.s) {
        qcopy(data->last_ground_pos, hero_pos);
    }
}

/* ---- Sparks of the Infobot ---- */

enum InfobotSparksState { INFOBOT_SPARKS_SETS_UP = 0, INFOBOT_SPARKS_WAITS = 1 };

/* Sparks of the Infobot (actor 3) in scenes 10 and 11.
   KEPT: `s < t ? 0 : 3`, which always gives 3 since t is below 2, and the order of the stores in state 0: the code is
   different without them. */
void infobot_sparks_update_l05(Moby *m) {
    unsigned int s = m->state;
    unsigned int t;
    CutsceneState *scene;
    switch (s) {
        case INFOBOT_SPARKS_SETS_UP:
            m->update_dist = 255;
            m->state = INFOBOT_SPARKS_WAITS;
            break;
        case INFOBOT_SPARKS_WAITS:
            if (rilgar_game_mode == GAME_MODE_CUTSCENE) {
                scene = &rilgar_cutscene_state;
                t = scene->scene - 10;
                if (t < 2) {
                    int k = 3;
                    if (s < t) {
                        k = 0;
                    }
                    spawn_infobot_glow((int)scene->mobys[k]);
                }
            }
            break;
    }
}
