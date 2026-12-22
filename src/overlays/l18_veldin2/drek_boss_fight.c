/* Veldin (return), level 18: the robot of Chairman Drek, the final boss, and the things round it. What it shoots with,
   its locks, its platforms and the camera between the arenas are in rockets_and_platforms.c; its Gadgebots are in
   deplanetizer_and_gadgebots.c. docs/game/veldin2_drek.md tells the fight from start to end.

   The mobys here, by class. Their updates run from the class table of the level:
   1381 a quarter of the first or second arena            arena_piece_update
   1392 the barrier behind a Trespasser pad               trespasser_barrier_update
   1402 a pool of the Hydrodisplacer                      water_pool_update_l18
   1422 the robot (MOBY_CLASS_DREK_FINAL_BOSS_ROBOT)      drek_final_boss_robot_update
   1432 hidden mobys that go up and down with a pool      inert_moby_update
   Two mobys have no update of their own and go with the robot: 1423, the seat on it, and 1249, Drek in that seat. */
#include "common.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "enums/hero_state.h"
#include "enums/hud_icon.h"
#include "enums/item_id.h"
#include "enums/moby_class.h"
#include "structs/camera.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/hud.h"
#include "structs/joint_turn.h"
#include "structs/level_geometry.h"
#include "structs/menu.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"
#include "structs/voice.h"
#include "structs/water_pool.h"
#include "structs/world_quad.h"
#include "pvars/boss_rocket.h"
#include "pvars/camera_transition.h"
#include "pvars/hydro_faucet.h"
#include "asm_functions/executable.h"
#include "asm_functions/level_06.h"
#include "asm_functions/level_18.h"
#include "asm_functions/shared_levels.h"
#include "data/level_18.h"
#include "game/audio/sound.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/render/draw.h"
#include "game/ui/hud.h"
#include "game/ui/pause.h"
#include "overlays/l18_veldin2/deplanetizer_and_gadgebots.h"
#include "overlays/l18_veldin2/flagged_pvar_word.h"
#include "overlays/l18_veldin2/rockets_and_platforms.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_update_bone_attachment.h"
#include "overlays/shared/linked_moby_transforms.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/space_commando_and_door_lock.h"
#include "overlays/shared/weapon_hud_and_counters.h"

extern Hero g_hero;
extern char voice_pool[];
extern Moby *veldin2_moby_table MACRO_ADDR; /* all mobys of the level */
extern s16 *veldin2_moby_groups[]; /* lists of numbers in it; the last one of a list has GROUP_END */
extern LevelCuboid *veldin2_cuboids MACRO_ADDR; /* the cuboids of the level */
extern LevelPath *veldin2_paths[];
extern float g_frame_time MACRO_ADDR; /* seconds in a frame */
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern int veldin2_frame_count MACRO_ADDR;
extern float veldin2_zero_vec[] MACRO_ADDR;
extern float veldin2_camera_pos[];
extern int truncate_float_to_s32(float);

/* KEPT: ApproachWithVelocity with its arguments in another order. As in the header, other code comes out. */
extern float ApproachWithVelocity_v(float goal, float accel, float brake, float max_speed, float *value,
                                    float *speed) __asm__("func_00214D88");

/* The entries of veldin2_moby_groups[] */
#define GROUP_MOBY(entry) ((entry) & 0x7FFF)
/* KEPT: the moby of an entry; &veldin2_moby_table[number] adds the two numbers the other way round. */
#define GROUP_ENTRY_MOBY(entry) ((Moby *)((GROUP_MOBY((u16)(entry)) << 8) + (int)veldin2_moby_table))

/* Classes that enums/moby_class.h does not have. The names say what they do in the code. */
#define LINK_CLASS MOBY_CLASS_ARENA_LINK /* carries a moby that lies on an arena piece */
#define LINK_CHILD_CLASS MOBY_CLASS_BROKEN_ARENA_LINK /* what such a carrier makes to be stood on (assumed) */
#define DEBRIS_CLASS MOBY_CLASS_ROCK_PIECE_696

/* Stops a sound if it is still the one of that moby. */
#define STOP_VOICE_OF(moby, voice)                                                   \
    if ((voice) != -1) {                                                             \
        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + (voice) * VOICE_ROW_SIZE); \
        if (row->owner == (moby) && row->state != VOICE_FREE) {                      \
            Sound_StopSlot(voice);                                                   \
        }                                                                            \
    }
#define VOICE_ROW_SIZE 112

/* ---- The pieces of the first two arenas (moby 1381) ---- */

/* Moby.state of a piece */
enum PieceState { PIECE_STARTS = 0, PIECE_IS_WHOLE = 1, PIECE_TIPS = 2, PIECE_FALLS = 4 };

/* A moby that keeps its place on the piece (capture_linked_moby_relative_transforms). */
typedef struct LinkedMoby {
    Vec4 pos; /* 0x00 seen from the piece */
    Vec4 rot; /* 0x10 */
    s32 moby; /* 0x20 -1 none */
    s32 pad_24[3];
} LinkedMoby;

#define PIECE_LINKS 16

/* A quarter of the first or second arena. The robot breaks the arena with its electric ball: then each quarter tips
   over to its place in a cuboid, and falls when the hero has stood on it long enough. */
typedef struct ArenaPieceVars {
    s32 number; /* 0x00 0 to 7; not read */
    s32 tipped_cuboid; /* 0x04 where it lies at the end */
    s32 falls_at_once; /* 0x08 1: falls when it has tipped halfway */
    s32 hide_cuboid; /* 0x0C ties below the arena that go away with it, -1 none */
    Vec4 start_pos; /* 0x10 */
    Vec4 start_rot; /* 0x20 */
    LinkedMoby links[PIECE_LINKS]; /* 0x30 the mobys 1584 of its group */
    f32 tipped; /* 0x330 0 to 2: 2 is in the cuboid */
    f32 tip_speed; /* 0x334 */
    s32 link_count; /* 0x338 */
    u8 pad_33C[4];
    f32 fall_speed; /* 0x340 metres per frame, below 0 is down */
    f32 debris_every; /* 0x344 a stone falls in one of so many frames; it grows. 0: not yet */
    s32 hero_was_on_it; /* 0x348 for more than half a second */
    s32 fall_timer; /* 0x34C ticks until it falls when the hero has left it */
    s32 stood_ticks; /* 0x350 how long the hero stood on it */
} ArenaPieceVars;

extern int arena_piece_can_tip SDATA(arena_piece_can_tip); /* 1 */
/* How a piece tips: first fast, from `tipped` 1.5 on slowly. */
extern float arena_piece_tip_accel SDATA(arena_piece_tip_accel); /* 3 */
extern float arena_piece_tip_decel SDATA(arena_piece_tip_decel); /* 3 */
extern float arena_piece_tip_max_speed SDATA(arena_piece_tip_max_speed); /* 2 */
extern float arena_piece_tip_late_accel SDATA(arena_piece_tip_late_accel); /* 0.1 */
extern float arena_piece_tip_late_decel SDATA(arena_piece_tip_late_decel); /* 0.1 */
extern float arena_piece_tip_late_max_speed SDATA(arena_piece_tip_late_max_speed); /* 0.2 */
extern float arena_piece_fall_progress SDATA(arena_piece_fall_progress); /* 1 */
extern float arena_piece_debris_progress SDATA(arena_piece_debris_progress); /* 0.1525 */
extern int arena_piece_debris_start_rate SDATA(arena_piece_debris_start_rate); /* 10 */
extern float arena_piece_debris_scale SDATA(arena_piece_debris_scale); /* 0.1 */

extern void spawn_debris_moby(void *pos, void *velocity, unsigned int oclass, int life, float scale, float f1, float f2,
                              float f3, int unk);

/* A frame of a piece. When the robot wakes it (tip_arena_piece) it tips over, with all that lies on
   it; stones come down round the hero. A piece with falls_at_once falls halfway through. Any other falls as soon as
   the hero has stood on it for half a second and is on the ground somewhere else; below z = 20 it is gone. In the
   first versions (US and PAL v1.00) a moment on it is enough, but then it takes 30 ticks until it falls, not 5. */
void arena_piece_update(Moby *moby) {
    ArenaPieceVars *vars = (ArenaPieceVars *)moby->pvars;
    if (vars) {
        float accel = arena_piece_tip_accel * g_frame_time_sq;
        float decel = arena_piece_tip_decel * g_frame_time_sq;
        float max_speed = arena_piece_tip_max_speed * g_frame_time;
        float late_accel = arena_piece_tip_late_accel * g_frame_time_sq;
        float late_decel = arena_piece_tip_late_decel * g_frame_time_sq;
        float late_max_speed = arena_piece_tip_late_max_speed * g_frame_time;
        switch (moby->state) {
            case PIECE_STARTS: {
                s16 *entry;
                int count;
                qcopy(&vars->start_pos, &moby->pos);
                qcopy(&vars->start_rot, &moby->rot);
                count = 0;
                entry = veldin2_moby_groups[moby->group];
                if (entry == 0)
                    return;
                while (count < PIECE_LINKS) {
                    int number = GROUP_MOBY((u16)*entry);
                    if (veldin2_moby_table[number].oclass == LINK_CLASS) {
                        vars->links[count].moby = number;
                        count++;
                    }
                    if (*entry++ < 0)
                        break;
                }
                vars->hero_was_on_it = 0;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                vars->stood_ticks = 0;
                vars->fall_timer = scale_ticks(5);
#else
                vars->fall_timer = scale_ticks(30);
#endif
                vars->link_count = count;
                capture_linked_moby_relative_transforms((char *)moby, vars->links, count);
                moby->state = PIECE_IS_WHOLE;
                break;
            }
            case PIECE_TIPS: {
                int hero_is_on_it;
                int i;
                Moby *ground;
                if (arena_piece_can_tip != 0) {
                    if (vars->tipped < 1.5f) {
                        ApproachWithVelocity_v(1.5f, accel, decel, max_speed, &vars->tipped, &vars->tip_speed);
                    } else {
                        ApproachWithVelocity_v(2.0f, late_accel, late_decel, late_max_speed, &vars->tipped,
                                               &vars->tip_speed);
                    }
                }
                if (vars->tipped > arena_piece_debris_progress && vars->debris_every == 0.0f) {
                    vars->debris_every = arena_piece_debris_start_rate;
                }
                if (vars->tipped > arena_piece_fall_progress && vars->falls_at_once != 0) {
                    moby->state = PIECE_FALLS;
                }
                hero_is_on_it = 0;
                for (i = 0; i < vars->link_count; i++) {
                    Moby *link = &veldin2_moby_table[vars->links[i].moby];
                    if (g_hero.ground_moby == link) {
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                        vars->stood_ticks++;
                        if (scale_ticks(30) < vars->stood_ticks)
                            vars->hero_was_on_it = 1;
#else
                        vars->hero_was_on_it = 1;
#endif
                        hero_is_on_it = 1;
                        break;
                    }
                }
                ground = g_hero.ground_moby;
                if (ground != 0) {
                    s16 oclass = ground->oclass;
                    if (oclass == LINK_CHILD_CLASS)
                        hero_is_on_it = 1;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                    /* another piece that falls already: this one waits */
                    if (oclass == moby->oclass) {
                        if (ground->state == PIECE_FALLS)
                            hero_is_on_it = 1;
                    }
#endif
                }
                if (vars->hero_was_on_it != 0 && hero_is_on_it == 0 && g_hero.air_frames.s == 0) {
                    if (fast_dec_timer(&vars->fall_timer))
                        moby->state = PIECE_FALLS;
                }
                break;
            }
            case PIECE_FALLS: {
                float gravity = g_frame_time_sq * 5.0f;
                moby->pos.z += vars->fall_speed;
                vars->fall_speed = vars->fall_speed - gravity;
                if (moby->pos.z < 20.0f) {
                    int i;
                    for (i = 0; i < vars->link_count; i++) {
                        remove_arena_link(&veldin2_moby_table[vars->links[i].moby]);
                    }
                    DeleteMoby(moby);
                    return;
                }
                break;
            }
        }
        if (moby->state == PIECE_IS_WHOLE || moby->state == PIECE_TIPS) {
            lerp_vector(&moby->pos, &vars->start_pos, &veldin2_cuboids[vars->tipped_cuboid].pos, vars->tipped * 0.5f);
            lerp_vector(&moby->rot, &vars->start_rot, &veldin2_cuboids[vars->tipped_cuboid].rot, vars->tipped * 0.5f);
        }
        apply_linked_moby_relative_transforms(moby, vars->links, vars->link_count);
        if (vars->debris_every != 0.0f) {
            if (moby->state != PIECE_FALLS) {
                float pos[4];
                float turn, distance, yaw;
                int life;
                vars->debris_every = vars->debris_every + 0.25f;
                if (random_integer_below(truncate_float_to_s32(vars->debris_every)) == 0) {
                    turn = random_float_between(-DEG(60), DEG(60));
                    yaw = FastAddRots(turn, veldin2_camera_yaw);
                    distance = random_float_between(0.0f, 20.0f);
                    pos[0] = FastCos(yaw) * distance;
                    pos[1] = FastSin(yaw) * distance;
                    pos[2] = 15.0f;
                    FastVecAdd(pos, pos, &g_hero.motion.pos);
                    life = scale_ticks(240);
                    spawn_debris_moby(pos, veldin2_zero_vec, DEBRIS_CLASS, life, arena_piece_debris_scale, 2.0f, 1.0f,
                                      0.75f, 0);
                }
            }
        }
    }
}

/* The ties (parts of the level that never move) that go away with an arena piece. */
#define TIE_2050 2050
#define TIE_2312 2312
#define TIE_2388 2388

extern void hide_ties_in_cuboid(int class_number, int cuboid);

/* The robot has broken the arena: a whole piece starts to tip, and the ties below it are hidden. */
void tip_arena_piece(Moby *moby) {
    ArenaPieceVars *vars = (ArenaPieceVars *)moby->pvars;
    if (moby->oclass == MOBY_CLASS_ARENA_PIECE && moby->state == PIECE_IS_WHOLE) {
        if (vars->hide_cuboid != -1) {
            hide_ties_in_cuboid(TIE_2050, vars->hide_cuboid);
            hide_ties_in_cuboid(TIE_2312, vars->hide_cuboid);
            hide_ties_in_cuboid(TIE_2388, vars->hide_cuboid);
        }
        moby->state = PIECE_TIPS;
        tell_arena_links_piece_is_broken(moby->group, 1);
    }
}

/* Puts a piece back as it was before it tipped. The robot would call it to start the fight anew, but nothing sets
   drek_boss_arena_phase_reset_requested_gp. */
void reset_arena_piece(Moby *moby) {
    ArenaPieceVars *vars = (ArenaPieceVars *)moby->pvars;
    if (moby->oclass == MOBY_CLASS_ARENA_PIECE) {
        moby->state = PIECE_IS_WHOLE;
        vars->tipped = 0.0f;
        vars->debris_every = 0.0f;
    }
    apply_linked_moby_relative_transforms(moby, vars->links, vars->link_count);
}

extern u8 l18_block_indices_by_lookup_index[]; /* row in veldin2_tie_classes for each class of ties */
/* A row of the table of tie classes, as far as this file needs it */
typedef struct TieClassInstances {
    u8 pad_00[38];
    s16 instance_count; /* 0x26 */
    TieInstance *instances; /* 0x28 */
} TieClassInstances;
extern TieClassInstances *veldin2_tie_classes[];

#define TIE_CLASS(class_number) veldin2_tie_classes[l18_block_indices_by_lookup_index[class_number]]

/* Hides every tie of a class that stands in a cuboid; how high it is does not count. A tie with no radius that shows
   only within a metre is never drawn. */
void hide_ties_in_cuboid(int class_number, int cuboid) {
    int i = 0;
    if (TIE_CLASS(class_number)->instance_count > i)
        do {
            float v[4];
            FastVecSub(v, &TIE_CLASS(class_number)->instances[i], &veldin2_cuboids[cuboid].pos);
            transform_vector_by_basis(v, v, veldin2_cuboids[cuboid].inverse);
            if (absolute_float(v[0]) < 1.0f && absolute_float(v[1]) < 1.0f) {
                TIE_CLASS(class_number)->instances[i].radius = 0;
                TIE_CLASS(class_number)->instances[i].draw_distance = 1.0f;
            }
        } while (++i < TIE_CLASS(class_number)->instance_count);
}

/* ---- The barrier of a Trespasser pad (moby 1392) ---- */

/* Moby.state of a barrier */
enum BarrierState { BARRIER_STARTS = 0, BARRIER_IS_CLOSED = 1, BARRIER_FADES = 2 };

#define PAD_IS_SOLVED 3 /* Moby.state of the Trespasser pad from here on (assumed) */

typedef struct BarrierVars {
    s32 pad; /* 0x00 number of the Trespasser pad that opens it, -1 none */
    s32 voice; /* 0x04 its hum */
    f32 scroll; /* 0x08 0 to 1: how far its stripes are */
    f32 max_alpha; /* 0x0C */
} BarrierVars;

extern void draw_trespasser_barrier_quads(Moby *);

/* A frame of a barrier: it hums and is drawn until its pad is solved, then nothing holds the hero any more.
   (BUG: it should fade away from there on, but it is drawn only while it is closed; so it is gone at once.) */
void trespasser_barrier_update(Moby *moby) {
    BarrierVars *vars = (BarrierVars *)moby->pvars;
    switch (moby->state) {
        case BARRIER_STARTS:
            moby->state = BARRIER_IS_CLOSED;
            vars->max_alpha = 1.0f;
            break;
        case BARRIER_IS_CLOSED:
            AddDrawCallback(draw_trespasser_barrier_quads, moby);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, (int)moby);
            }
            if (vars->pad != -1) {
                Moby *pad = &veldin2_moby_table[vars->pad];
                if (pad->oclass == MOBY_CLASS_TRESSPASSER_PAD && pad->state >= PAD_IS_SOLVED) {
                    moby->collision = 0;
                    moby->state = BARRIER_FADES;
                    if (voice_is_playing(moby, vars->voice) != 0) {
                        int voice = vars->voice;
                        STOP_VOICE_OF(moby, voice);
                        vars->voice = -1;
                    }
                }
            }
            break;
        case BARRIER_FADES:
            ApproachValue(&vars->max_alpha, 0.0f, g_frame_time + g_frame_time);
            break;
    }
}

#define BARRIER_LAYERS 4
#define BARRIER_ROWS 3
#define BARRIER_TEXTURE 14
#define BARRIER_SEEN_FROM 48.0f /* metres; from 44 m on it shows fully */

extern int trespasser_barrier_color_start SDATA(trespasser_barrier_color_start); /* green */
extern int trespasser_barrier_color_end SDATA(trespasser_barrier_color_end); /* yellow, with alpha 0 */
extern float trespasser_barrier_layer_spacing SDATA(trespasser_barrier_layer_spacing); /* 2.035 */
extern float trespasser_barrier_height_spread SDATA(trespasser_barrier_height_spread); /* 1 */
extern float trespasser_barrier_scroll_speed SDATA(trespasser_barrier_scroll_speed); /* 2 per second */
extern int trespasser_barrier_blend_minuend_selector SDATA(trespasser_barrier_blend_minuend_selector);
extern int trespasser_barrier_blend_subtrahend_selector SDATA(trespasser_barrier_blend_subtrahend_selector);
extern int trespasser_barrier_blend_factor_selector SDATA(trespasser_barrier_blend_factor_selector);
extern int trespasser_barrier_blend_addend_selector SDATA(trespasser_barrier_blend_addend_selector);
extern float trespasser_barrier_quad_uvs[4][2];
extern VecQuad trespasser_barrier_quad_base_positions[4];

/* Draws a barrier: three rows, one over the other, of four stripes that spread up and down and turn from green to
   yellow while they fade. */
void draw_trespasser_barrier_quads(Moby *moby) {
    CornerQuad quads[BARRIER_LAYERS];
    float matrix[4][4] __attribute__((aligned(16)));
    BarrierVars *vars;
    float alpha;
    float step;
    float phase;
    int color;
    int i;
    int j;
    int row;

    vars = (BarrierVars *)moby->pvars;
    copy_matrix_rotation(matrix, &moby->rot_row0);
    qcopy(matrix[3], &moby->pos);
    matrix[3][3] = 1.0f;
    vars->scroll += trespasser_barrier_scroll_speed * g_frame_time;
    if (1.0f < vars->scroll) {
        vars->scroll -= 1.0f;
    }
    alpha = (BARRIER_SEEN_FROM - fast_vec_dist(&moby->pos, veldin2_camera_pos)) * 0.25f;
    if (vars->max_alpha < alpha) {
        alpha = vars->max_alpha;
    } else if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    step = 1.0f / BARRIER_LAYERS;
    for (i = 0; i < BARRIER_LAYERS; i++) {
        quads[i].tex0 = GetEffectTex(BARRIER_TEXTURE);
        quads[i].clamp = 0;
        quads[i].tex1 = 0xFF9000000260ULL;
        quads[i].alpha = (u64)trespasser_barrier_blend_minuend_selector |
                         ((u64)trespasser_barrier_blend_subtrahend_selector << 2) |
                         ((u64)trespasser_barrier_blend_factor_selector << 4) |
                         ((u64)trespasser_barrier_blend_addend_selector << 6) | 0x8000000000ULL;
        phase = vars->scroll + i * step;
        phase = phase - (float)truncate_float_to_s32(phase);
        color = FastTweenColor(trespasser_barrier_color_start, trespasser_barrier_color_end, phase);
        color = FastTweenColor(color & 0xFFFFFF, color, alpha);
        for (j = 0; j < 4; j++) {
            quads[i].uv[j][0] = trespasser_barrier_quad_uvs[j][0] + i * step;
            quads[i].uv[j][1] = trespasser_barrier_quad_uvs[j][1];
            quads[i].color[j] = color;
            qcopy_nc(&quads[i].corner[j], &trespasser_barrier_quad_base_positions[j]);
            if (j & 1) {
                quads[i].corner[j].f[2] += phase * trespasser_barrier_height_spread;
            } else {
                quads[i].corner[j].f[2] -= phase * trespasser_barrier_height_spread;
            }
        }
    }
    for (row = BARRIER_ROWS - 1; row >= 0; row--) {
        matrix[3][2] += trespasser_barrier_layer_spacing;
        draw_world_quad(&quads[0], matrix, 0);
        draw_world_quad(&quads[1], matrix, 0);
        draw_world_quad(&quads[2], matrix, 0);
        draw_world_quad(&quads[3], matrix, 0);
    }
}

/* ---- The pools of the Hydrodisplacer (moby 1402) ---- */

/* Moby.state of a pool */
enum PoolState {
    POOL_STARTS = 0,
    POOL_CHOOSES_HEIGHT = 1,
    POOL_RISES = 2, /* or is full */
    POOL_SINKS = 3 /* or is empty */
};

/* Moby.command: what the Hydrodisplacer asks for */
#define POOL_SHOULD_RISE 4
#define POOL_SHOULD_SINK 8

/* PoolVars.mesh */
enum PoolMesh {
    POOL_MESH_22 = 0, /* pool #874, whose two heights are the same */
    POOL_MESH_25 = 1, /* pool #872 */
    POOL_MESH_38 = 2 /* pool #873 */
};

typedef struct PoolVars {
    f32 full_z; /* 0x00 */
    f32 empty_z; /* 0x04 */
    s32 starts_full; /* 0x08 */
    s32 unk_0C; /* 0x0C 2 in the data; not read */
    s32 unk_10; /* 0x10 3 in the data; not read */
    s32 mesh; /* 0x14 enum PoolMesh */
    f32 speed; /* 0x18 */
    s32 number; /* 0x1C row in veldin2_pool_tiles */
} PoolVars;

extern int veldin2_pool_count SDATA(veldin2_pool_count); /* numbers the pools while they start */
/* If the hero had water in the Hydrodisplacer: kept here, to be put back when the level starts again (assumed). */
extern int veldin2_hydro_tank_full SDATA(veldin2_hydro_tank_full);
extern float pool_mesh_u_offset SDATA(pool_mesh_u_offset);
extern float pool_mesh_scroll_speed SDATA(pool_mesh_scroll_speed); /* 0.05 per second */
/* Saved: the water went from the full pool to the other one, so both start the other way round. Behind the menu's own
   bytes. */
extern u8 menu_item_enabled_105[] NOT_SDA;
#define WATER_WAS_MOVED menu_item_enabled_105[9]

extern void set_pool_group_height(void *);
extern void draw_pool_mesh_25(Moby *);
extern void draw_pool_mesh_38(Moby *);
extern void draw_pool_mesh_22(Moby *);

/* A frame of a pool: its water goes up or down when the Hydrodisplacer lets water out or takes it in, at 4 m/s at
   most. All mobys of its group go with it. In PAL v2.00 and in Japan a swimming hero is lifted by it. The shape of the
   water is drawn here. */
void water_pool_update_l18(Moby *moby) {
    PoolVars *vars = (PoolVars *)moby->pvars;
    switch (moby->state) {
        case POOL_STARTS:
            if (veldin2_hydro_tank_full != 0) {
                g_hero.hydro_tank_full = veldin2_hydro_tank_full;
            }
            {
                int number = veldin2_pool_count;
                u16 flags;
                vars->number = number;
                flags = moby->flags;
                veldin2_pool_count = number + 1;
                moby->update_dist = 255;
                moby->state = POOL_CHOOSES_HEIGHT;
                moby->flags = flags | MOBY_HIDDEN;
            }
            moby->draw_dist = 0;
            moby->collision = 0;
            break;
        case POOL_CHOOSES_HEIGHT:
            if (WATER_WAS_MOVED != 0) {
                vars->starts_full = (vars->starts_full + 1) & 1;
            }
            {
                int starts_full = vars->starts_full;
                veldin2_pool_count = 0;
                if (starts_full != 0 && g_hero.hydro_tank_full == 0) {
                    moby->state = POOL_RISES;
                    moby->pos.z = vars->full_z;
                } else {
                    moby->state = POOL_SINKS;
                    moby->pos.z = vars->empty_z;
                }
            }
            break;
        case POOL_SINKS:
            if (moby->command & POOL_SHOULD_RISE) {
                veldin2_hydro_tank_full = 0;
                moby->state = POOL_RISES;
                if (vars->starts_full == 0) {
                    WATER_WAS_MOVED = 1;
                }
            }
            ApproachWithVelocity_v(vars->empty_z, g_frame_time_sq * 4.0f, g_frame_time_sq * 4.0f, g_frame_time * 4.0f,
                                   &moby->pos.z, &vars->speed);
            set_pool_group_height(moby);
            moby->command = POOL_IS_LOW;
            break;
        case POOL_RISES:
            if (moby->command & POOL_SHOULD_SINK) {
                moby->state = POOL_SINKS;
                veldin2_hydro_tank_full = 1;
            }
            moby->command = POOL_IS_HIGH;
            set_pool_group_height(moby);
            ApproachWithVelocity_v(vars->full_z, g_frame_time_sq * 4.0f, g_frame_time_sq * 4.0f, g_frame_time * 4.0f,
                                   &moby->pos.z, &vars->speed);
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
            if (absolute_float(moby->pos.z - vars->full_z) > 0.1f) {
                if (g_hero.state.control_mode == HERO_MODE_SWIM ||
                    g_hero.state.control_mode == HERO_MODE_WATER_SURFACE) {
                    float z = moby->pos.z;
                    if (g_hero.water_surface_z < z) {
                        g_hero.water_surface_z = z;
                    }
                }
            }
#endif
            break;
    }
    switch (vars->mesh) {
        case POOL_MESH_25: {
            float offset = pool_mesh_u_offset + pool_mesh_scroll_speed * g_frame_time;
            pool_mesh_u_offset = offset;
            if (offset > 1.0f) {
                pool_mesh_u_offset = offset - 1.0f;
            }
            AddDrawCallback(draw_pool_mesh_25, moby);
            break;
        }
        case POOL_MESH_38:
            AddDrawCallback(draw_pool_mesh_38, moby);
            break;
        case POOL_MESH_22:
            AddDrawCallback(draw_pool_mesh_22, moby);
            break;
    }
}

extern PoolTile veldin2_pool_tiles[]; /* the tiles with waves, one for each pool */

/* Gives every moby in the group of a pool the height of the pool; for a pool also to its tile with waves. */
void set_pool_group_height(void *pool_) {
    Moby *pool = pool_;
    s16 *entry = veldin2_moby_groups[pool->group];
    PoolTile *tiles = veldin2_pool_tiles;
    do {
        Moby *moby = GROUP_ENTRY_MOBY(*entry);
        moby->pos.z = pool->pos.z;
        if (moby->oclass == MOBY_CLASS_WATER_POOL) {
            tiles[((PoolVars *)moby->pvars)->number].z = pool->pos.z;
        }
    } while (*entry++ >= 0);
}

extern int pool_mesh_blend_minuend_selector SDATA(pool_mesh_blend_minuend_selector);
extern int pool_mesh_blend_subtrahend_selector SDATA(pool_mesh_blend_subtrahend_selector);
extern int pool_mesh_blend_factor_selector SDATA(pool_mesh_blend_factor_selector);
extern int pool_mesh_blend_addend_selector SDATA(pool_mesh_blend_addend_selector);
extern int pool_mesh_blend_upper_word SDATA(pool_mesh_blend_upper_word);
extern int pool_mesh_texture SDATA(pool_mesh_texture); /* 43 */
extern int pool_mesh_color SDATA(pool_mesh_color);

/* A corner of a quad of these shapes: which place, and which part of the texture */
typedef s16 MeshCorner[2];
#define CORNER_VERTEX 0
#define CORNER_UV 1

extern float pool_mesh_25_uvs[][2];
extern QuadCorner pool_mesh_25_vertices[]; /* in the level, with the pool full */
extern MeshCorner pool_mesh_25_quads[][4];

/* Draws the water of pool #872: 25 quads, as many metres lower as the pool is. */
void draw_pool_mesh_25(Moby *moby) {
    WorldQuad quad;
    float matrix[4][4];
    PoolVars *vars = (PoolVars *)moby->pvars;
    int i;
    int j;

    quad.tex0 = GetEffectTex(pool_mesh_texture);
    quad.alpha = pool_mesh_blend_minuend_selector | (long)pool_mesh_blend_subtrahend_selector << 2 |
                 (long)pool_mesh_blend_factor_selector << 4 | (long)pool_mesh_blend_addend_selector << 6 |
                 (long)pool_mesh_blend_upper_word << 32;
    quad.tex1 = 0xFF9000000260;
    quad.clamp = 0;
    set_identity_matrix(matrix);
    matrix[3][2] = moby->pos.z - vars->full_z;
    quad.color[3] = pool_mesh_color;
    quad.color[2] = pool_mesh_color;
    quad.color[1] = pool_mesh_color;
    quad.color[0] = pool_mesh_color;
    for (i = 0; i < 25; i++) {
        float scroll = pool_mesh_u_offset;
        for (j = 0; j < 4; j++) {
            int vertex = pool_mesh_25_quads[i][j][CORNER_VERTEX];
            int uv = pool_mesh_25_quads[i][j][CORNER_UV];
            qcopy(&quad.corner[j], &pool_mesh_25_vertices[vertex]);
            quad.uv[j][0] = pool_mesh_25_uvs[uv][0] + scroll;
            quad.uv[j][1] = pool_mesh_25_uvs[uv][1];
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

extern float pool_mesh_38_uvs[][2];
extern QuadCorner pool_mesh_38_vertices[];
extern MeshCorner pool_mesh_38_quads[][4];

/* Draws the water of pool #873: 38 quads. */
void draw_pool_mesh_38(Moby *moby) {
    WorldQuad quad;
    float matrix[4][4];
    PoolVars *vars = (PoolVars *)moby->pvars;
    int i;
    int j;

    quad.tex0 = GetEffectTex(pool_mesh_texture);
    quad.alpha = pool_mesh_blend_minuend_selector | (long)pool_mesh_blend_subtrahend_selector << 2 |
                 (long)pool_mesh_blend_factor_selector << 4 | (long)pool_mesh_blend_addend_selector << 6 |
                 (long)pool_mesh_blend_upper_word << 32;
    quad.tex1 = 0xFF9000000260;
    quad.clamp = 0;
    set_identity_matrix(matrix);
    matrix[3][2] = moby->pos.z - vars->full_z;
    quad.color[3] = pool_mesh_color;
    quad.color[2] = pool_mesh_color;
    quad.color[1] = pool_mesh_color;
    quad.color[0] = pool_mesh_color;
    for (i = 0; i < 38; i++) {
        float scroll = pool_mesh_u_offset;
        for (j = 0; j < 4; j++) {
            int vertex = pool_mesh_38_quads[i][j][CORNER_VERTEX];
            int uv = pool_mesh_38_quads[i][j][CORNER_UV];
            qcopy(&quad.corner[j], &pool_mesh_38_vertices[vertex]);
            quad.uv[j][0] = pool_mesh_38_uvs[uv][0] + scroll;
            quad.uv[j][1] = pool_mesh_38_uvs[uv][1];
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

extern float pool_mesh_22_uvs[][2];
extern QuadCorner pool_mesh_22_vertices[];
extern MeshCorner pool_mesh_22_quads[][4];

/* Draws the water of pool #874: 22 quads. */
void draw_pool_mesh_22(Moby *moby) {
    WorldQuad quad;
    float matrix[4][4];
    PoolVars *vars = (PoolVars *)moby->pvars;
    int i;
    int j;

    quad.tex0 = GetEffectTex(pool_mesh_texture);
    quad.alpha = pool_mesh_blend_minuend_selector | (long)pool_mesh_blend_subtrahend_selector << 2 |
                 (long)pool_mesh_blend_factor_selector << 4 | (long)pool_mesh_blend_addend_selector << 6 |
                 (long)pool_mesh_blend_upper_word << 32;
    quad.tex1 = 0xFF9000000260;
    quad.clamp = 0;
    set_identity_matrix(matrix);
    matrix[3][2] = moby->pos.z - vars->full_z;
    quad.color[3] = pool_mesh_color;
    quad.color[2] = pool_mesh_color;
    quad.color[1] = pool_mesh_color;
    quad.color[0] = pool_mesh_color;
    for (i = 0; i < 22; i++) {
        float scroll = pool_mesh_u_offset;
        for (j = 0; j < 4; j++) {
            int vertex = pool_mesh_22_quads[i][j][CORNER_VERTEX];
            int uv = pool_mesh_22_quads[i][j][CORNER_UV];
            qcopy(&quad.corner[j], &pool_mesh_22_vertices[vertex]);
            quad.uv[j][0] = pool_mesh_22_uvs[uv][0] + scroll;
            quad.uv[j][1] = pool_mesh_22_uvs[uv][1];
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

/* ---- The robot (moby 1422) ---- */

extern int veldin2_game_mode MACRO_ADDR; /* GAME_MODE_CUTSCENE while a scene plays */
extern u8 gCheats[] MACRO_ADDR;
extern CutsceneState veldin2_cutscene_state;
extern Manip l18_drek_boss_big_head_manipulator;
extern float drek_boss_big_head_manipulator_scale_gp SDATA(drek_boss_big_head_manipulator_scale_gp); /* 2.5 */

/* With the cheat for big heads: makes the head of Drek big while a scene plays. */
void apply_big_head_cheat_to_drek(void *boss) {
    if (veldin2_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        int i;
        for (i = 0; i < veldin2_cutscene_state.moby_count; i++) {
            Moby *actor = veldin2_cutscene_state.mobys[i];
            if (actor->oclass == MOBY_CLASS_DREK) {
                Manip *head = &l18_drek_boss_big_head_manipulator;
                if (head->attached == 0) {
                    float scale;
                    AttachManipulator(actor, 0, head);
                    scale = drek_boss_big_head_manipulator_scale_gp;
                    head->scale.f[0] = scale;
                    head->scale.f[1] = scale;
                    head->scale.f[2] = scale;
                }
            }
        }
    }
}

/* Moby.state of the robot */
enum BossState {
    BOSS_STARTS = 0,
    BOSS_WAITS_FOR_HERO = 1,
    BOSS_FIGHTS_GIANT_CLANK = 2,
    BOSS_LEAVES_ARENA = 3, /* until the screen is dark */
    BOSS_WAITS_FOR_LANDING = 4, /* of the hero in the third arena */
    BOSS_STARTS_TIME = 5, /* the camera flies to the red lock */
    BOSS_UNUSED_6 = 6, /* only the camera asks for it */
    BOSS_IS_IN_SCENE = 7,
    BOSS_WAITS_FOR_CAMERA = 8,
    BOSS_BREAKS_ARENA = 9,
    BOSS_FLIES_AWAY = 10, /* over the platforms to the next arena */
    BOSS_WAITS_IN_ARENA = 11,
    BOSS_CHOOSES = 12, /* the next attack */
    BOSS_SHOOTS_RINGS = 13,
    BOSS_THROWS_BALLS = 14,
    BOSS_FIRES_ROCKETS = 15,
    BOSS_LAYS_MINES = 16,
    BOSS_SENDS_GADGEBOTS = 17,
    BOSS_GOES_TO_THROW = 18, /* to the place from where it throws the balls */
    BOSS_CHASES_HERO = 19, /* with the damage ring round it */
    BOSS_SENDS_MISSILES = 20,
    BOSS_OPENS_GREEN_LOCK = 21,
    BOSS_HERO_HAS_LOST = 25,
    BOSS_DIES = 26,
    BOSS_IS_GONE = 27
};

/* BossVars.phase: how much of the fight is over. The first six are also rows of drek_boss_attacks_by_phase;
   each ends when the health is down to PHASE_END_HEALTH. */
enum BossPhase {
    PHASE_FIRST_ARENA = 0,
    PHASE_SECOND_ARENA = 1,
    PHASE_THIRD_ARENA = 2, /* from here on all are in the third arena */
    PHASE_THIRD_ARENA_3 = 3,
    PHASE_THIRD_ARENA_4 = 4, /* the next one starts with the missiles */
    PHASE_THIRD_ARENA_5 = 5,
    PHASE_IS_BEATEN = 7, /* the hero has to slam a green lock once more */
    PHASE_SCENE_4 = 8,
    PHASE_SCENE_5 = 9,
    PHASE_SLIDESHOW = 10,
    PHASE_MOVIE = 11
};
#define BOSS_HEALTH 350.0f
#define PHASE_END_HEALTH(phase) ((7.0f - (float)(phase) - 2.0f) / 7.0f * BOSS_HEALTH)

/* Animations of the robot */
enum BossAnim {
    BOSS_ANIM_IDLE = 0,
    BOSS_ANIM_CHASE = 1,
    BOSS_ANIM_RING_STARTS = 2,
    BOSS_ANIM_RING_WAITS = 3,
    BOSS_ANIM_RING_SHOT = 4,
    BOSS_ANIM_RING_ENDS = 5,
    BOSS_ANIM_MINES = 6,
    BOSS_ANIM_BALL_STARTS = 7,
    BOSS_ANIM_BALL_GROWS = 8,
    BOSS_ANIM_BALL_THROW = 9,
    BOSS_ANIM_ROCKETS = 10,
    BOSS_ANIM_GADGEBOTS_START = 11,
    BOSS_ANIM_GADGEBOTS = 12,
    BOSS_ANIM_GADGEBOTS_END = 13,
    BOSS_ANIM_HURT = 14
};

/* It fires a rocket in these frames of BOSS_ANIM_ROCKETS, one from each side. */
#define ROCKET_FRAME_1 1.0f
#define ROCKET_FRAME_2 16.0f

/* Joints of the robot (moby_point_position) */
enum BossJoint {
    BOSS_JOINT_RING = 0,
    BOSS_JOINT_BALL = 1,
    BOSS_JOINT_ROCKETS_1 = 2,
    BOSS_JOINT_ROCKETS_2 = 3,
    BOSS_JOINT_SEAT = 4,
    BOSS_JOINT_GADGEBOTS_1 = 5,
    BOSS_JOINT_GADGEBOTS_2 = 6,
    BOSS_JOINT_BODY = 7, /* turns by itself (BossVars.body) */
    BOSS_JOINT_TRAIL = 8,
    BOSS_JOINT_TRAIL_END = 9,
    BOSS_JOINT_LAMPS = 11, /* eight of them */
    BOSS_JOINT_HEAD = 19 /* turns by itself (BossVars.head) (assumed: the part that aims the balls) */
};

/* The sound that goes on while it chases the hero */
#define BOSS_SOUND_CHASE 14

/* Scenes of the level that the robot starts */
enum BossScene {
    SCENE_GIANT_CLANK = 0, /* before the fight with Giant Clank */
    SCENE_AFTER_GIANT_CLANK = 1,
    SCENE_THIRD_ARENA = 2,
    SCENE_BEATEN = 3,
    SCENE_LAST_SLAM = 4,
    SCENE_END = 5,
    SCENE_TIME_IS_OVER = 7
};
#define MOVIE_END 11

/* Row of BossVars.arenas */
#define THIRD_ARENA 2
#define GIANT_CLANK_ARENA 3

#define DAMAGE_RING_RADIUS 5.8f


/* Every group and place it needs comes from the data of the level (0x200 to 0x2B0). */
typedef struct BossVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 its health is not used; see `health` */
    ColorFade color_fade; /* 0x60 */
    TargetLock target; /* 0x70 the hero, or a decoy inside arena_path */
    JointTurn body; /* 0xC0 */
    JointTurn head; /* 0x140 */
    Manip big_head; /* 0x1C0 of Drek, for the cheat */
    s32 green_locks; /* 0x200 group */
    s32 platforms[3]; /* 0x204 groups: the way to each arena */
    s32 gadgebots; /* 0x210 group */
    s32 missiles; /* 0x214 group */
    s32 arena_path; /* 0x218 path round the third arena */
    s32 red_lock; /* 0x21C moby */
    s32 camera_moby; /* 0x220 moby: the camera between the arenas */
    s32 camera_index; /* 0x224 row in the cameras of the level: the one of the fight */
    s32 leave_places[2]; /* 0x228 cuboids: the first platform behind each arena, where the hero is put */
    s32 first_arena_pieces[4]; /* 0x230 mobys */
    s32 second_arena_pieces[4]; /* 0x240 mobys */
    s32 arenas[4]; /* 0x250 cuboids: the middle of the three arenas and of the one of Giant Clank */
    s32 arena_paths[4]; /* 0x260 paths: how it flies to each arena; the last is -1 */
    s32 start_path; /* 0x270 path round the place where the hero is after the fight with Giant Clank */
    s32 giant_clank_cuboid; /* 0x274 the fight starts when Giant Clank is in it */
    u8 pad_278[8];
    s32 throw_places[3]; /* 0x280 cuboids outside the third arena, from where it throws the balls */
    u8 pad_28C[8];
    s32 checkpoint; /* 0x294 cuboid */
    s32 red_lock_place; /* 0x298 cuboid: where the hero is put to see the red lock */
    s32 mines; /* 0x29C group */
    s32 after_giant_clank; /* 0x2A0 cuboid: where Ratchet is put */
    u8 pad_2A4[12];
    s32 mission; /* 0x2B0 done when Giant Clank has won */
    u8 pad_2B4[76];
    Vec4 leave_pos; /* 0x300 where it stands to break an arena */
    Vec4 leave_rot; /* 0x310 */
    Vec4 aim; /* 0x320 where the next ball goes */
    Moby *green_lock; /* 0x330 the one it opens */
    Moby *camera_mover; /* 0x334 camera_moby */
    Moby *damage_ring; /* 0x338 */
    Moby *ball; /* 0x33C the electric ball it holds, 0 none */
    LevelPath *flight; /* 0x340 the path it is on */
    s32 arena; /* 0x344 cuboid of the arena it fights in */
    s32 flight_point; /* 0x348 */
    s32 phase; /* 0x34C enum BossPhase */
    s32 last_attack; /* 0x350 a state: never the same twice in a row */
    s32 timer; /* 0x354 ticks to the next shot, or until the attack starts */
    s32 attack_timer; /* 0x358 ticks until the attack ends; when it dies, the ticks since then */
    s32 extra_timer; /* 0x35C more ticks for some attacks */
    s32 ring_timer; /* 0x360 ticks after a ring shot in which the camera stays behind */
    s32 lock_is_open; /* 0x364 the red lock is up: it does not choose the chase */
    s32 hud_meter; /* 0x368 -1 none */
    s32 hud_health; /* 0x36C what the meter shows */
    f32 turn_speed; /* 0x370 */
    f32 speed; /* 0x374 metres per frame */
    f32 camera_distance_speed; /* 0x378 */
    f32 camera_height_speed; /* 0x37C */
    u8 pad_380[12];
    f32 health; /* 0x38C from BOSS_HEALTH */
    f32 grind_damage; /* 0x390 what the hero did to it from the rail, in this phase */
    f32 ground_damage; /* 0x394 the same from elsewhere; not read */
    s32 platform_group; /* 0x398 the way it flies along */
    s32 next_state; /* 0x39C after a scene; read as a byte */
    Moby *seat; /* 0x3A0 moby 1423 */
    Moby *drek; /* 0x3A4 */
    s32 throw_place; /* 0x3A8 cuboid */
    s32 slam_ticks; /* 0x3AC ticks since the last slam, 0 not yet */
    s32 voice; /* 0x3B0 */
    f32 glow_phase; /* 0x3B4 an angle */
    s32 lamp_color; /* 0x3B8 */
    f32 ring_side; /* 0x3BC how far a ring shot goes to the side, for 1 m forwards */
    Vec4 pos; /* 0x3C0 where it is, without the bobbing */
    f32 bob_height; /* 0x3D0 */
    f32 bob_phase; /* 0x3D4 an angle */
    f32 lift; /* 0x3D8 added to its height in this frame */
    f32 bob; /* 0x3DC */
    f32 bob_speed; /* 0x3E0 */
    s32 fall_is_counted; /* 0x3E4 */
    Moby *last_ground; /* 0x3E8 what the hero stood on last */
    s32 was_on_platform; /* 0x3EC the hero stood on a floating platform */
} BossVars;
typedef char boss_vars_health_at[(0x38C == (unsigned long)&((BossVars *)0)->health) ? 1 : -1];
typedef char boss_vars_last_ground_at[(0x3E8 == (unsigned long)&((BossVars *)0)->last_ground) ? 1 : -1];

#define LAST_POINT(path) ((path)->points[(path)->count - 1])
#define PLAY_ANIM(anim, ticks)                      \
    if (moby->next_seq != (anim)) {                 \
        MobyBlendAnimation(moby, (anim), 0, ticks); \
    }
/* Turns it to a place, one full turn in a second at most. */
#define TURN_TO(x_, y_)                                                                                         \
    rot_z = &moby->rot.z;                                                                                       \
    yaw = fast_atan2((x_) - moby->pos.x, (y_) - moby->pos.y);                                                   \
    SteerAngleWithVelocity(rot_z, &vars->turn_speed, yaw, g_frame_time_sq *DEG(360), g_frame_time_sq *DEG(360), \
                           g_frame_time *DEG(360));

extern CameraDef *veldin2_camera_descriptors MACRO_ADDR; /* the cameras of the level */
extern float veldin2_screen_fade MACRO_ADDR; /* 1: the screen is black */
extern int drek_boss_is_beaten SDATA(drek_boss_is_beaten); /* the robot is beaten: checkpoint set */
extern int drek_boss_third_arena_scene_shown
    SDATA(drek_boss_third_arena_scene_shown); /* the scene of the third arena was shown */
/* How far from the middle of the third arena the robot may go while it chases the hero */
extern float l18_drek_boss_hero_follow_default_radius SDATA(l18_drek_boss_hero_follow_default_radius); /* 30 */
extern int drek_boss_camera_move_ticks SDATA(drek_boss_camera_move_ticks); /* 420 */
extern int drek_boss_camera_move_hold_ticks SDATA(drek_boss_camera_move_hold_ticks); /* 10 */
extern int drek_boss_electric_ball_ticks SDATA(drek_boss_electric_ball_ticks); /* 85 */

extern void count_fall_from_platform(Moby *boss);
extern void update_drek_boss_damage_and_phase(Moby *boss);
extern int move_drek_boss_towards(Moby *boss, float max_speed, void *goal);
extern void move_drek_boss_after_hero(Moby *boss);
extern Moby *find_platform_for_drek_boss(Moby *boss);
extern void hide_platform_group(Moby *boss, int group);
extern void show_platform_group(Moby *boss, int group);
extern int choose_drek_boss_attack(Moby *boss);
extern void update_drek_boss_camera_and_meter(Moby *boss);
extern void spawn_drek_boss_firing_effects(Moby *boss, void *pos);
extern void render_drek_boss_joint_glows(Moby *boss);
union PosBits;
extern void aim_drek_boss_joint(Moby *boss, JointTurn *joint, union PosBits *from, union PosBits *to);

/* A frame of the robot: what its state does, then its bobbing, its trail and its lights. Each arena is a phase or
   more; update_drek_boss_damage_and_phase, which runs first, starts a new one. */
void drek_final_boss_robot_update(Moby *moby) {
    BossVars *vars = (BossVars *)moby->pvars;
    Moby *target;
    float v0[4];
    float v1[4];
    float v2[4];
    float v3[4];
    float v4[4];
    float slow;
    float yaw;
    float *rot_z;
    float fast;

    count_fall_from_platform(moby);
    update_drek_boss_damage_and_phase(moby);
    target = vars->target.moby;
    apply_big_head_cheat_to_drek(moby);
    {
        Moby *drek = vars->drek;
        if (drek != 0 && (s8)drek->state >= 0) {
            apply_big_head_cheat(drek_boss_big_head_manipulator_scale_gp, (int)drek, 0, &vars->big_head);
        }
    }
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, veldin2_camera_pos) < 32.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 26;
    }
    switch (moby->state) {
        case BOSS_STARTS: {
            int i;

            qcopy(vars->pos.f, &moby->pos);
            moby->state = BOSS_WAITS_FOR_HERO;
            moby->update_dist = 255;
            moby->draw_dist = 512;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            moby->collision = 0;
            vars->info.weight = 3;
            vars->info.health = 500.0f;
            vars->info.aim_height = 4.0f;
            vars->info.max_health = 500;
            vars->flight = veldin2_paths[vars->arena_paths[3]];
            vars->platform_group = vars->platforms[0];
            vars->flight_point = 1;
            vars->hud_meter = -1;
            vars->health = BOSS_HEALTH;
            vars->camera_mover = &veldin2_moby_table[vars->camera_moby];
            vars->bob_height = 0.75f;
            vars->speed = 0.0f;
            for (i = 0; i < 3; i++) {
                hide_platform_group(moby, vars->platforms[i]);
            }
            break;
        }
        /* While a scene plays. Two of them need help at certain frames; then it goes on with next_state. */
        case BOSS_IS_IN_SCENE:
            if (veldin2_game_mode != GAME_MODE_CUTSCENE) {
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->collision = moby->pclass->collision;
                moby->state = vars->next_state;
                if (moby->state == BOSS_STARTS_TIME) {
                    veldin2_screen_fade = 1.0f;
                }
                if (moby->state == BOSS_HERO_HAS_LOST) {
                    count_hero_death();
                }
                break;
            }
            if (veldin2_cutscene_state.scene == SCENE_THIRD_ARENA) {
                if (scale_ticks(2600) <= veldin2_cutscene_state.frame &&
                    veldin2_cutscene_state.frame <= scale_ticks(2870)) {
                    keep_green_lock_open(vars->green_lock);
                }
            } else if (veldin2_cutscene_state.scene == SCENE_BEATEN) {
                if (scale_ticks(950) < veldin2_cutscene_state.frame &&
                    veldin2_cutscene_state.frame < scale_ticks(960)) {
                    open_green_locks(vars->green_locks);
                }
                if (drek_boss_is_beaten == 0) {
                    LevelCuboid *place = &veldin2_cuboids[vars->checkpoint];
                    set_checkpoint(&place->pos, &place->rot);
                    drek_boss_is_beaten = 1;
                }
            }
            break;
        /* Where the hero is tells how far the player was, for the level may have started again from a checkpoint:
           Giant Clank before the fight, Ratchet just after it, or one of the three arenas. */
        case BOSS_WAITS_FOR_HERO:
            if (is_point_in_cuboid(g_hero.motion.pos.f, vars->giant_clank_cuboid) != 0 &&
                g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
                moby->state = BOSS_IS_IN_SCENE;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                start_scene(SCENE_GIANT_CLANK);
                vars->next_state = BOSS_FIGHTS_GIANT_CLANK;
                vars->attack_timer = scale_ticks(600);
                vars->arena = vars->arenas[GIANT_CLANK_ARENA];
                PLAY_ANIM(BOSS_ANIM_ROCKETS, scale_ticks(10));
            } else {
                LevelPath *path = veldin2_paths[vars->start_path];
                if (point_in_path_xy(&g_hero.motion.pos, path->points, path->count) != 0) {
                    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    moby->collision = moby->pclass->collision;
                    moby->state = BOSS_FLIES_AWAY;
                    {
                        LevelPath *path = veldin2_paths[vars->arena_paths[0]];
                        vars->flight = path;
                        qcopy(&vars->pos, &path->points[0]);
                    }
                    moby->rot.z =
                        fast_atan2(g_hero.motion.pos.f[0] - vars->pos.f[0], g_hero.motion.pos.f[1] - vars->pos.f[1]);
                    show_platform_group(moby, vars->platforms[0]);
                    vars->health = vars->health * 0.85714287f;
                } else if (fast_vec_dist(g_hero.motion.pos.f, &veldin2_cuboids[vars->arenas[0]].pos) < 50.0f) {
                    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    moby->collision = moby->pclass->collision;
                    moby->state = BOSS_CHOOSES;
                    {
                        LevelPath *path = veldin2_paths[vars->arena_paths[0]];
                        vars->flight = path;
                        qcopy(vars->pos.f, &LAST_POINT(path));
                    }
                    vars->arena = vars->arenas[0];
                    vars->health = vars->health * 0.85714287f;
                } else if (fast_vec_dist(g_hero.motion.pos.f, &veldin2_cuboids[vars->arenas[1]].pos) < 50.0f) {
                    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    moby->collision = moby->pclass->collision;
                    vars->phase = PHASE_SECOND_ARENA;
                    vars->health = vars->health * 0.71428573f;
                    moby->state = BOSS_CHOOSES;
                    {
                        LevelPath *path = veldin2_paths[vars->arena_paths[1]];
                        vars->flight = path;
                        qcopy(vars->pos.f, &LAST_POINT(path));
                    }
                    vars->arena = vars->arenas[1];
                } else if (fast_vec_dist(g_hero.motion.pos.f, &veldin2_cuboids[vars->arenas[2]].pos) < 50.0f) {
                    if (drek_boss_is_beaten != 0) {
                        open_green_locks(vars->green_locks);
                        if (voice_is_playing(moby, vars->voice) != 0) {
                            int voice = vars->voice;
                            STOP_VOICE_OF(moby, voice);
                            vars->voice = -1;
                        }
                        moby->state = BOSS_IS_GONE;
                        moby->collision = 0;
                        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                        vars->phase = PHASE_IS_BEATEN;
                    } else {
                        moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                        moby->collision = moby->pclass->collision;
                        vars->phase = PHASE_THIRD_ARENA;
                        vars->health = vars->health * 0.5714286f;
                        moby->state = BOSS_CHOOSES;
                        {
                            LevelPath *path = veldin2_paths[vars->arena_paths[2]];
                            vars->flight = path;
                            qcopy(vars->pos.f, &LAST_POINT(path));
                        }
                        vars->arena = vars->arenas[2];
                        vars->attack_timer = scale_ticks(360);
                    }
                }
            }
            break;
        /* Circles and fires rockets until a seventh of its health is gone; then the player is Ratchet again. */
        case BOSS_FIGHTS_GIANT_CLANK:
            TURN_TO(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
            update_drek_boss_arena_circling_movement(moby);
            if (vars->health <= 301.0f) {
                if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
                    g_hero.moby->collision = 0;
                    g_hero.moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                }
                l15_exit_hero_vehicle_mode();
                {
                    LevelCuboid *place = &veldin2_cuboids[vars->after_giant_clank];
                    place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                }
                mission_set_done(vars->mission);
                set_checkpoint(g_hero.motion.pos.f, g_hero.motion.rot.f);
                show_platform_group(moby, vars->platforms[0]);
                start_scene(SCENE_AFTER_GIANT_CLANK);
                moby->state = BOSS_IS_IN_SCENE;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                PLAY_ANIM(BOSS_ANIM_ROCKETS, scale_ticks(20));
                vars->next_state = BOSS_FLIES_AWAY;
                vars->flight_point = 0;
                vars->speed = 0.0f;
                {
                    LevelPath *path = veldin2_paths[vars->arena_paths[0]];
                    vars->flight = path;
                    qcopy(&vars->pos, &path->points[0]);
                }
                moby->rot.z =
                    fast_atan2(g_hero.motion.pos.f[0] - vars->pos.f[0], g_hero.motion.pos.f[1] - vars->pos.f[1]);
                vars->hud_meter = -1;
                break;
            }
            if (moby->next_seq == BOSS_ANIM_ROCKETS && (moby_anim_passes_frame(moby, ROCKET_FRAME_1) != 0 ||
                                                        moby_anim_passes_frame(moby, ROCKET_FRAME_2) != 0)) {
                qcopy(v0, g_hero.motion.near_ground_point.f);
                if (absolute_float(v0[2] - vars->pos.f[2]) < 5.0f) {
                    if ((float)moby->frame < 15.0f) {
                        moby_point_position(moby, BOSS_JOINT_ROCKETS_1, v1);
                    } else {
                        moby_point_position(moby, BOSS_JOINT_ROCKETS_2, v1);
                    }
                    vec_scale_to_length(v2, &moby->rot_row0, g_frame_time * 20.0f);
                    {
                        float swing_yaw = randf_sym(DEG(5), DEG(30));
                        float swing_pitch = -random_float_between(DEG(5), DEG(10));
                        float ticks = vec_distance_xy(&moby->pos, g_hero.motion.pos.f) * 3.0f;
                        if (ticks > 120.0f) {
                            ticks = 120.0f;
                        } else if (ticks < 60.0f) {
                            ticks = 60.0f;
                        }
                        create_rocket_moby(v1, v2, v0, swing_yaw, swing_pitch,
                                           truncate_float_to_s32(scale_by_frame_scale_sq(ticks)), 0);
                    }
                }
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) != 0 && moby->next_seq != BOSS_ANIM_ROCKETS) {
                MobyBlendAnimation(moby, BOSS_ANIM_ROCKETS, 0, scale_ticks(20));
            }
            break;
        /* The camera flies to the next platforms and shows it (camera_mover). Halfway it throws the ball into the
           arena, and at 0.729 the pieces tip and it flies on. */
        case BOSS_BREAKS_ARENA: {
            float progress;
            int arrived;

            TURN_TO(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
            qcopy(v0, &vars->flight->points[0]);
            /* BUG: 20 metres per frame, not per second */
            arrived = move_drek_boss_towards(moby, 20.0f, v0);
            progress = get_camera_transition_progress(vars->camera_mover);
            if (moby->next_seq == BOSS_ANIM_BALL_STARTS) {
                if ((moby->anim_flags & MOBY_ANIM_LOOPED) != 0) {
                    MobyBlendAnimation(moby, BOSS_ANIM_BALL_GROWS, 0, scale_ticks(10));
                }
            } else {
                FastVecSub(v1, &vars->flight->points[0], vars->pos.f);
                vec_scale_to_length(v1, v1, g_frame_time * 5.0f);
                FastVecAdd(vars->pos.f, vars->pos.f, v1);
            }
            if (progress > 0.5f && progress < 0.7f) {
                PLAY_ANIM(BOSS_ANIM_BALL_THROW, 0);
                if (vars->ball == 0) {
                    break;
                }
                moby_point_position(moby, BOSS_JOINT_BALL, v1);
                /* where the ground is below the middle: worked out, but the ball goes to the cuboid itself */
                qcopy(v2, &veldin2_cuboids[vars->arena].pos);
                v2[2] = v2[2] + 10.0f;
                v2[2] = probe_ground_height(v2, 0, 0.5f);
                hold_or_throw_electric_ball(vars->ball, v1, &veldin2_cuboids[vars->arena].pos, 1, 1.0f);
                vars->ball = 0;
            } else if (progress >= 0.729f) {
                int i;

                PLAY_ANIM(BOSS_ANIM_IDLE, scale_ticks(20));
                if (arrived != 0) {
                    moby->state = BOSS_FLIES_AWAY;
                }
                for (i = 0; i < 4; i++) {
                    int piece =
                        vars->phase == PHASE_SECOND_ARENA ? vars->first_arena_pieces[i] : vars->second_arena_pieces[i];

                    tip_arena_piece(&veldin2_moby_table[piece]);
                }
            }
            if (vars->ball != 0) {
                float size;

                moby_point_position(moby, BOSS_JOINT_BALL, v1);
                size = progress + progress;
                if (size > 1.0f) {
                    size = 1.0f;
                }
                hold_or_throw_electric_ball(vars->ball, v1, veldin2_zero_vec, 0, size);
            }
            break;
        }
        /* Along its path at 12 m/s; it shoots at the platforms that it passes. */
        case BOSS_FLIES_AWAY: {
            Moby *platform;

            TURN_TO(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
            ApproachValue(&vars->speed, g_frame_time * 12.0f, g_frame_time_sq * 20.0f);
            if (vars->speed != 0.0f) {
                FastVecSub(v0, &vars->flight->points[vars->flight_point], vars->pos.f);
                if (FastVecLength(v0) <= vars->speed) {
                    vars->flight_point = vars->flight_point + 1;
                } else {
                    vec_scale_to_length(v0, v0, vars->speed);
                }
                FastVecAdd(vars->pos.f, vars->pos.f, v0);
            }
            platform = find_platform_for_drek_boss(moby);
            if (platform != 0 && (moby_anim_passes_frame(moby, ROCKET_FRAME_1) != 0 ||
                                  moby_anim_passes_frame(moby, ROCKET_FRAME_2) != 0)) {
                qcopy(v2, &platform->pos);
                qcopy(v0, vars->pos.f);
                FastVecAdd(v0, v0, &moby->rot_row0);
                v0[2] = v0[2] + 6.0f;
                vec_scale_to_length(v1, &moby->rot_row0, g_frame_time * 10.0f);
                {
                    float swing_yaw = randf_sym(DEG(30), DEG(45));
                    float swing_pitch = -random_float_between(DEG(20), DEG(30));
                    create_rocket_moby(v0, v1, v2, swing_yaw, swing_pitch, scale_ticks(60),
                                       ROCKET_IS_BIG | ROCKET_IS_HARMLESS);
                }
            }
            if (vars->flight_point == vars->flight->count - 2) {
                PLAY_ANIM(BOSS_ANIM_IDLE, scale_ticks(20));
                moby->state = BOSS_WAITS_IN_ARENA;
            }
            break;
        }
        /* Flies the last bit, then waits until the hero is within 50 m and on the arena. */
        case BOSS_WAITS_IN_ARENA:
            if (vars->flight_point != vars->flight->count) {
                ApproachValue(&vars->speed, g_frame_time * 10.0f, g_frame_time_sq * 20.0f);
                FastVecSub(v0, &vars->flight->points[vars->flight_point], vars->pos.f);
                if (FastVecLength(v0) <= vars->speed) {
                    vars->flight_point = vars->flight_point + 1;
                } else {
                    vec_scale_to_length(v0, v0, vars->speed);
                }
                FastVecAdd(vars->pos.f, vars->pos.f, v0);
                break;
            }
            if (vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < 50.0f && g_hero.air_frames.s == 0 &&
                (g_hero.ground_moby == 0 || g_hero.ground_moby->oclass != MOBY_CLASS_FLOATING_PLATFORM_587)) {
                LevelPath *path = vars->flight;

                vars->speed = 0.0f;
                qcopy(vars->pos.f, &LAST_POINT(path));
                vars->arena = vars->arenas[vars->phase];
                if (vars->phase == PHASE_THIRD_ARENA) {
                    if (drek_boss_third_arena_scene_shown == 0) {
                        moby->state = BOSS_WAITS_FOR_LANDING;
                    } else {
                        moby->state = BOSS_OPENS_GREEN_LOCK;
                        vars->green_lock = find_thruster_pack_lock_green_moby_with_largest_xy_angle_in_list(
                            vars->pos.f, g_hero.motion.pos.f, vars->green_locks);
                    }
                    break;
                }
                moby->state = BOSS_CHOOSES;
            }
            break;
        /* The first time in the third arena: the scene of the red lock starts when the hero stands there. */
        case BOSS_WAITS_FOR_LANDING:
            if (g_hero.air_frames.s == 0 &&
                (g_hero.ground_moby == 0 || g_hero.ground_moby->oclass != MOBY_CLASS_FLOATING_PLATFORM_587)) {
                int i;

                drek_boss_third_arena_scene_shown = 1;
                moby->state = BOSS_IS_IN_SCENE;
                vars->next_state = BOSS_STARTS_TIME;
                vars->green_lock =
                    (Moby *)find_nearest_thruster_pack_lock_green_moby_in_list(g_hero.motion.pos.f, vars->green_locks);
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                start_scene(SCENE_THIRD_ARENA);
                for (i = 0; i < 3; i++) {
                    hide_platform_group(moby, vars->platforms[i]);
                }
            }
            break;
        /* Shows the red lock from near by, while the hero is put at a place of its own, and starts the time. */
        case BOSS_STARTS_TIME: {
            Moby *lock = &veldin2_moby_table[vars->red_lock];

            drek_boss_camera_move_request = 0;
            v0[0] = FastCos(0.0f) * 6.0f;
            v0[1] = FastSin(0.0f) * 6.0f;
            v0[2] = 0.0f;
            v1[0] = FastCos(DEG(45)) * 6.0f;
            v1[1] = FastSin(DEG(45)) * 6.0f;
            v1[2] = 0.0f;
            FastVecAdd(v0, v0, &lock->pos);
            FastVecAdd(v1, v1, &lock->pos);
            v0[2] = v0[2] + 5.0f;
            v1[2] = v1[2] + 7.0f;
            clear_u64_value(v2);
            v2[2] = DEG(180);
            clear_u64_value(v3);
            v3[2] = DEG(225);
            v2[1] = DEG(10);
            v3[1] = DEG(30);
            {
                /* KEPT: in locals; the address of the cuboids is loaded once. */
                LevelCuboid *cuboids = veldin2_cuboids;
                int number = vars->red_lock_place;

                qcopy(v4, &cuboids[number].pos);
                v4[3] = cuboids[number].rot.f[2];
            }
            start_camera_transition(vars->camera_mover, v0, v1, v2, v3, v4, drek_boss_camera_move_ticks,
                                    drek_boss_camera_move_hold_ticks, TRANSITION_WITH_HELP);
            g_hero.pending_item[3] = ITEM_THRUSTER_PACK;
            moby->state = BOSS_WAITS_FOR_CAMERA;
            raise_red_lock(&veldin2_moby_table[vars->red_lock], scale_ticks(1800));
            break;
        }
        /* Until the screen is dark; then it stands at the edge and makes a ball. */
        case BOSS_LEAVES_ARENA:
            if (get_camera_transition_phase(vars->camera_mover) == TRANSITION_PHASE_FLIES) {
                qcopy(vars->pos.f, vars->leave_pos.f);
                qcopy(&moby->rot, vars->leave_rot.f);
                moby->state = BOSS_BREAKS_ARENA;
                PLAY_ANIM(BOSS_ANIM_BALL_STARTS, scale_ticks(20));
                show_platform_group(moby, vars->platform_group);
                hide_platform_group(moby, vars->platforms[vars->phase - 1]);
                moby_point_position(moby, BOSS_JOINT_BALL, v0);
                vars->ball = spawn_drek_boss_electric_ball(moby, v0, 300);
            }
            break;
        case BOSS_WAITS_FOR_CAMERA:
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            if (get_camera_transition_progress(vars->camera_mover) >= 1.0f) {
                moby->state = BOSS_CHOOSES;
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                PLAY_ANIM(BOSS_ANIM_IDLE, scale_ticks(10));
            }
            break;
        /* The first attack of the last phase: lets out all missiles at once. 20 ticks later it finds none left
           and goes on. */
        case BOSS_SENDS_MISSILES:
            if (fast_dec_timer(&vars->timer) != 0) {
                vars->timer = scale_ticks(20);
                qcopy(v0, vars->pos.f);
                v0[2] = v0[2] + 4.0f;
                if (activate_drek_fight_missiles_in_group(moby, vars->missiles, v0) != 0) {
                    moby->state = BOSS_CHOOSES;
                }
            }
            break;
        /* Between two attacks. It chooses the next one when its animation starts again. */
        case BOSS_CHOOSES:
            TURN_TO(target->pos.x, target->pos.y);
            update_drek_boss_arena_circling_movement(moby);
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) == 0) {
                break;
            }
            switch (choose_drek_boss_attack(moby)) {
                case BOSS_FIRES_ROCKETS:
                    moby->state = BOSS_FIRES_ROCKETS;
                    PLAY_ANIM(BOSS_ANIM_ROCKETS, scale_ticks(20));
                    vars->timer = 0;
                    vars->attack_timer = scale_ticks(600);
                    vars->extra_timer = scale_ticks(360);
                    break;
                case BOSS_SHOOTS_RINGS:
                    moby->state = BOSS_SHOOTS_RINGS;
                    PLAY_ANIM(BOSS_ANIM_RING_STARTS, scale_ticks(20));
                    vars->timer = 0;
                    vars->attack_timer = scale_ticks(random_integer_below(3) * 90 + 330);
                    vars->extra_timer = scale_ticks((6 - vars->phase) * 30);
                    vars->ring_side = random_float_between(-0.333f, 0.333f);
                    break;
                case BOSS_SENDS_GADGEBOTS:
                    moby->state = BOSS_SENDS_GADGEBOTS;
                    PLAY_ANIM(BOSS_ANIM_GADGEBOTS_START, scale_ticks(20));
                    vars->timer = scale_ticks(10);
                    vars->attack_timer = scale_ticks(600);
                    break;
                default:
                    moby->state = BOSS_LAYS_MINES;
                    PLAY_ANIM(BOSS_ANIM_MINES, scale_ticks(20));
                    vars->timer = scale_ticks(15);
                    vars->attack_timer = scale_ticks(360);
                    break;
                case BOSS_THROWS_BALLS:
                    moby->state = BOSS_GOES_TO_THROW;
                    PLAY_ANIM(BOSS_ANIM_IDLE, scale_ticks(20));
                    {
                        float best = 0.0f;
                        int i;

                        for (i = 0; i < 3; i++) {
                            float angle; /* between the ways to the hero and to the place */

                            qcopy(v0, &veldin2_cuboids[vars->throw_places[i]].pos);
                            angle = FastDiffRots(fast_atan2(vars->pos.f[0] - g_hero.motion.pos.f[0],
                                                            vars->pos.f[1] - g_hero.motion.pos.f[1]),
                                                 fast_atan2(vars->pos.f[0] - v0[0], vars->pos.f[1] - v0[1]));
                            if (best < angle) {
                                vars->throw_place = vars->throw_places[i];
                                best = angle;
                            }
                        }
                    }
                    vars->attack_timer = scale_ticks(900);
                    vars->timer = scale_ticks(180);
                    break;
                case BOSS_CHASES_HERO:
                    moby->state = BOSS_CHASES_HERO;
                    PLAY_ANIM(BOSS_ANIM_CHASE, scale_ticks(20));
                    if (vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < 16.0f) {
                        vars->timer = scale_ticks(90);
                    } else {
                        vars->timer = 0;
                    }
                    vars->attack_timer = scale_ticks(600);
                    vars->extra_timer = scale_ticks(600);
                    vars->damage_ring = create_damage_ring(moby, vars->pos.f, DAMAGE_RING_RADIUS);
                    break;
            }
            break;
        /* Stands outside of the arena and throws an electric ball every two seconds. */
        case BOSS_THROWS_BALLS:
            TURN_TO(vars->aim.f[0], vars->aim.f[1]);
            moby_point_position(moby, BOSS_JOINT_HEAD, v0);
            *(QuadCorner *)v1 = *(QuadCorner *)&vars->aim;
            aim_drek_boss_joint(moby, &vars->head, (union PosBits *)v0, (union PosBits *)v1);
            vars->lift = -3.0f;
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) != 0 && moby->next_seq != BOSS_ANIM_BALL_GROWS) {
                MobyBlendAnimation(moby, BOSS_ANIM_BALL_GROWS, 0, scale_ticks(20));
            }
            if (vars->timer != 0) {
                if (vars->ball == 0) {
                    moby_point_position(moby, BOSS_JOINT_BALL, v1);
                    vars->ball = spawn_drek_boss_electric_ball(moby, v1, scale_ticks(drek_boss_electric_ball_ticks));
                } else if (fast_dec_timer(&vars->timer) != 0) {
                    PLAY_ANIM(BOSS_ANIM_BALL_THROW, 0);
                    vars->timer = scale_ticks(120);
                    moby_point_position(moby, BOSS_JOINT_BALL, v1);
                    FastVecSub(v2, vars->aim.f, v1);
                    v2[2] = 2.0f;
                    vec_set_length_xy(v2, v2, 180.0f);
                    FastVecAdd(v2, v2, v1);
                    hold_or_throw_electric_ball(vars->ball, v1, v2, 1, 1.0f);
                    vars->ball = 0;
                    if (vars->attack_timer == 0) {
                        vars->last_attack = BOSS_THROWS_BALLS;
                        moby->state = BOSS_CHOOSES;
                    }
                } else {
                    float size = 1.0f - IntToFloat(vars->timer) / scale_by_frame_scale_sq(90.0f);

                    if (size > 1.0f) {
                        size = 1.0f;
                    } else if (size < 0.0f) {
                        size = 0.0f;
                    }
                    moby_point_position(moby, BOSS_JOINT_BALL, v1);
                    hold_or_throw_electric_ball(vars->ball, v1, vars->aim.f, 0, size);
                    if (scale_ticks(15) < vars->timer) {
                        qcopy(vars->aim.f, &target->pos);
                    }
                }
            }
            fast_dec_timer(&vars->attack_timer);
            break;
        /* Two rockets in each round of its animation. One of five goes straight at its target, the others fall 1 to
           10 m from it. It stops early when a hero on the rail has done enough damage. */
        case BOSS_FIRES_ROCKETS:
            TURN_TO(target->pos.x, target->pos.y);
            update_drek_boss_arena_circling_movement(moby);
            if (moby_anim_passes_frame(moby, ROCKET_FRAME_1) != 0 ||
                moby_anim_passes_frame(moby, ROCKET_FRAME_2) != 0) {
                if (random_integer_below(5) != 0 || vars->target.result == LOCK_NONE) {
                    float angle;
                    float distance;

                    if (vars->target.result != LOCK_NONE) {
                        qcopy(v1, vars->target.pos.f);
                    } else {
                        qcopy(v1, g_hero.motion.pos.f);
                    }
                    angle = random_angle_radians();
                    distance = random_float_between(1.0f, 10.0f);
                    v0[0] = FastCos(angle) * distance;
                    v0[1] = FastSin(angle) * distance;
                    v0[2] = 0.0f;
                    FastVecAdd(v0, v0, v1);
                } else {
                    qcopy(v0, vars->target.pos.f);
                }
                if (g_hero.state.control_mode == HERO_MODE_GRIND) {
                    qcopy(v1, &veldin2_cuboids[vars->arena].pos);
                    FastVecSub(v0, v0, v1);
                    if (vector_length_xy(v0) > 29.0f) {
                        vec_set_length_xy(v0, v0, 29.0f);
                    }
                    FastVecAdd(v0, v0, v1);
                }
                v0[2] = probe_ground_height(v0, 0, 0.5f);
                if (absolute_float(v0[2] - vars->pos.f[2]) < 5.0f) {
                    float swing_yaw;
                    float swing_pitch;
                    float ticks;

                    if (moby_anim_passes_frame(moby, ROCKET_FRAME_1) != 0) {
                        moby_point_position(moby, BOSS_JOINT_ROCKETS_1, v1);
                    } else {
                        moby_point_position(moby, BOSS_JOINT_ROCKETS_2, v1);
                    }
                    vec_scale_to_length(v2, &moby->rot_row0, g_frame_time * 20.0f);
                    swing_yaw = randf_sym(DEG(5), DEG(30));
                    swing_pitch = -random_float_between(DEG(5), DEG(10));
                    ticks = vec_distance_xy(&moby->pos, g_hero.motion.pos.f) * 3.0f;
                    if (ticks > 120.0f) {
                        ticks = 120.0f;
                    } else if (ticks < 60.0f) {
                        ticks = 60.0f;
                    }
                    create_rocket_moby(v1, v2, v0, swing_yaw, swing_pitch,
                                       truncate_float_to_s32(scale_by_frame_scale_sq(ticks)), ROCKET_SHOWS_TARGET);
                    spawn_drek_boss_firing_effects(moby, v1);
                }
            }
            if (fast_dec_timer(&vars->attack_timer) != 0 || (vars->grind_damage > 25.0f && (float)vars->phase < 4.0f)) {
                vars->last_attack = BOSS_FIRES_ROCKETS;
                moby->state = BOSS_CHOOSES;
            }
            break;
        /* A ring shot every second and a half (drek_boss_ring_projectile_update), a little to one side of its target.
           The more phases are over, the shorter it takes. */
        case BOSS_SHOOTS_RINGS:
            TURN_TO(target->pos.x, target->pos.y);
            update_drek_boss_arena_circling_movement(moby);
            if (vars->timer < vars->attack_timer + vars->extra_timer) {
                vars->body.yaw = fast_atan2(1.0f, vars->ring_side);
            }
            if (moby->next_seq == BOSS_ANIM_RING_STARTS) {
                if ((moby->anim_flags & MOBY_ANIM_LOOPED) != 0) {
                    MobyBlendAnimation(moby, BOSS_ANIM_RING_SHOT, 0, scale_ticks(20));
                }
            } else if (fast_dec_timer(&vars->timer) != 0 && vars->attack_timer != 0 &&
                       moby->next_seq != BOSS_ANIM_RING_SHOT) {
                MobyBlendAnimation(moby, BOSS_ANIM_RING_SHOT, 0, scale_ticks(20));
            }
            if (moby->next_seq == BOSS_ANIM_RING_SHOT) {
                if (moby_anim_passes_frame(moby, 1.0f) != 0) {
                    float speed;

                    vars->timer = scale_ticks(90);
                    vars->ring_timer = scale_ticks(300);
                    moby_point_position(moby, BOSS_JOINT_RING, v0);
                    qcopy(v1, &moby->rot_row0);
                    vec_scale_to_length(v2, &moby->rot_row1, vars->ring_side);
                    FastVecAdd(v1, v1, v2);
                    speed = vec_distance_xy(v0, &target->pos) * 0.5f;
                    if (speed > 30.0f) {
                        speed = 30.0f;
                    } else if (speed < 0.0f) {
                        speed = 0.0f;
                    }
                    vec_scale_to_length(v1, v1, speed * g_frame_time);
                    spawn_drek_boss_ring_projectile(v0, v1, moby, 64.0f, g_frame_time * 18.0f);
                    spawn_drek_boss_firing_effects(moby, v0);
                    vars->ring_side = randf_sym(0.133f, 0.333f);
                } else if ((moby->anim_flags & MOBY_ANIM_LOOPED) != 0 && moby->next_seq != BOSS_ANIM_RING_WAITS) {
                    MobyBlendAnimation(moby, BOSS_ANIM_RING_WAITS, 0, scale_ticks(20));
                }
            }
            if (fast_dec_timer(&vars->attack_timer) != 0 && fast_dec_timer(&vars->extra_timer) != 0) {
                vars->last_attack = BOSS_SHOOTS_RINGS;
                moby->state = BOSS_CHOOSES;
                PLAY_ANIM(BOSS_ANIM_RING_ENDS, scale_ticks(20));
            }
            break;
        /* A mine every quarter of a second to a random place of the arena. */
        case BOSS_LAYS_MINES:
            TURN_TO(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
            update_drek_boss_arena_circling_movement(moby);
            if (fast_dec_timer(&vars->timer) != 0) {
                float angle;
                float distance;

                qcopy(v0, &veldin2_cuboids[vars->arena].pos);
                vec_scale_to_length(v1, &moby->rot_row0, 3.0f);
                FastVecAdd(v1, v1, &moby->pos);
                v1[2] = v1[2] + 3.0f;
                angle = random_angle_radians();
                distance = random_float_between(3.0f, 29.0f);
                v2[0] = FastCos(angle) * distance;
                v2[1] = FastSin(angle) * distance;
                v2[2] = 0.0f;
                FastVecAdd(v2, v2, v0);
                v2[2] = v2[2] + 5.0f;
                v2[2] = probe_ground_height(v2, 0, 0.5f);
                if (absolute_float(v2[2] - vars->pos.f[2]) < 5.0f) {
                    float speed = vec_distance_xy(v2, v1) / (float)scale_ticks(60);
                    float seconds = random_float_between(18.0f, 20.0f);

                    launch_mine_568_moby_from_list(moby, vars->mines, v1, v2, speed,
                                                   truncate_float_to_s32(scale_by_frame_scale_sq(seconds * 60.0f)));
                }
                vars->timer = scale_ticks(15);
            }
            if (fast_dec_timer(&vars->attack_timer) != 0) {
                vars->last_attack = BOSS_LAYS_MINES;
                moby->state = BOSS_CHOOSES;
            }
            break;
        /* Lets out Gadgebots, one to each side, while there are fewer than 11 of them. */
        case BOSS_SENDS_GADGEBOTS: {
            int out;

            TURN_TO(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
            update_drek_boss_arena_circling_movement(moby);
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) != 0 && moby->next_seq != BOSS_ANIM_GADGEBOTS) {
                MobyBlendAnimation(moby, BOSS_ANIM_GADGEBOTS, 0, scale_ticks(20));
            }
            if ((moby->next_seq == BOSS_ANIM_GADGEBOTS && fast_dec_timer(&vars->timer) != 0) ||
                vars->timer == scale_ticks(30)) {
                float side = vars->timer != 0 ? 4.3f : -4.3f;

                vec_scale_to_length(v0, &moby->rot_row1, side);
                FastVecAdd(v0, v0, vars->pos.f);
                v0[2] = probe_ground_height(v0, 0, 0.5f);
                if (absolute_float(v0[2] - vars->pos.f[2]) < 1.0f) {
                    /* BUG: v1 has no value in this state, so the speed is a random one; the place of the robot was
                       meant (assumed). */
                    float speed = vec_distance_xy(v0, v1) / (float)scale_ticks(60);

                    if (throw_gadgebot(vars->gadgebots, v0, v0, speed) != 0 && vars->timer == 0) {
                        vars->timer = scale_ticks(60);
                    }
                }
            }
            out = count_gadgebots_out(vars->gadgebots);
            if (out >= 11 && scale_ticks(60) > vars->timer) {
                vars->timer = scale_ticks(1000);
            } else if (out < 3 && scale_ticks(60) < vars->timer) {
                vars->attack_timer = 0;
            }
            if (fast_dec_timer(&vars->attack_timer) != 0) {
                vars->last_attack = BOSS_SENDS_GADGEBOTS;
                moby->state = BOSS_CHOOSES;
                PLAY_ANIM(BOSS_ANIM_GADGEBOTS_END, scale_ticks(20));
            }
            break;
        }
        /* Flies after the hero with the damage ring round it, for 10 seconds; while the hero is on the rail also for
           what is left in extra_timer. (BUG, assumed: the chase after a slam does not set that.) It
           stops when it has hurt the hero, at the end of the rail, or when the hero leaves the arena. */
        case BOSS_CHASES_HERO: {
            int is_over;

            TURN_TO(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
            if (fast_dec_timer(&vars->timer) != 0) {
                move_drek_boss_after_hero(moby);
            }
            refresh_damage_ring(vars->damage_ring, vars->pos.f, DAMAGE_RING_RADIUS);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(BOSS_SOUND_CHASE, VOICE_LOOPS, moby);
            }
            is_over = 0;
            if (fast_dec_timer(&vars->attack_timer) != 0 &&
                (g_hero.state.control_mode != HERO_MODE_GRIND || fast_dec_timer(&vars->extra_timer) != 0)) {
                is_over = 1;
            }
            if (g_hero.state.control_mode == HERO_MODE_GRIND) {
                LevelPath *rail = g_hero.rail_spline;

                if (vec_distance_xy(g_hero.motion.pos.f, &LAST_POINT(rail)) < 3.0f) {
                    is_over = 1;
                }
            }
            if (g_hero.state.current == HERO_STATE_HURT && vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < 12.0f) {
                is_over = 1;
            }
            if (vec_distance_xy(g_hero.motion.pos.f, &veldin2_cuboids[vars->arenas[2]].pos) >
                l18_drek_boss_hero_follow_default_radius + DAMAGE_RING_RADIUS) {
                is_over = 1;
            }
            if (is_over) {
                int voice = vars->voice;
                STOP_VOICE_OF(moby, voice);
                vars->voice = -1;
                moby->state = BOSS_CHOOSES;
                PLAY_ANIM(BOSS_ANIM_IDLE, scale_ticks(20));
                vars->last_attack = BOSS_CHASES_HERO;
            }
            break;
        }
        /* To the place from where it throws the balls. */
        case BOSS_GOES_TO_THROW:
            TURN_TO(vars->target.pos.f[0], vars->target.pos.f[1]);
            {
                /* KEPT: in a local; the number is scaled before the call is set up. */
                LevelCuboid *place = &veldin2_cuboids[vars->throw_place];

                if (move_drek_boss_towards(moby, g_frame_time * 12.0f, &place->pos) != 0) {
                    moby->state = BOSS_THROWS_BALLS;
                    PLAY_ANIM(BOSS_ANIM_BALL_STARTS, scale_ticks(20));
                    qcopy(vars->aim.f, &target->pos);
                }
            }
            break;
        /* A phase is over. Flies to the green lock on the other side of the arena, which opens, and raises the red
           lock: the hero has the ticks below to slam the red one. That is the start of the next phase. */
        case BOSS_OPENS_GREEN_LOCK:
            TURN_TO(vars->green_lock->pos.x, vars->green_lock->pos.y);
            keep_green_lock_open(vars->green_lock);
            if (move_drek_boss_towards(moby, g_frame_time * 12.0f, &vars->green_lock->pos) != 0) {
                int ticks;

                switch (vars->phase) {
                    /* (The robot is here from PHASE_THIRD_ARENA on only.) */
                    case PHASE_FIRST_ARENA:
                        ticks = scale_ticks(3600);
                        break;
                    case PHASE_SECOND_ARENA:
                        ticks = scale_ticks(2700);
                        break;
                    case PHASE_THIRD_ARENA:
                        ticks = scale_ticks(1800);
                        break;
                    case PHASE_THIRD_ARENA_3:
                        ticks = scale_ticks(1200);
                        break;
                    case PHASE_THIRD_ARENA_4:
                        ticks = scale_ticks(900);
                        break;
                    case PHASE_THIRD_ARENA_5:
                    default:
                        ticks = scale_ticks(600);
                        break;
                }
                /* BUG: scaled twice; on PAL the time is a sixth shorter than on NTSC. */
                raise_red_lock(&veldin2_moby_table[vars->red_lock], scale_ticks(ticks));
                vars->timer = 0;
                if (vars->phase == PHASE_THIRD_ARENA_4) {
                    moby->state = BOSS_SENDS_MISSILES;
                } else {
                    moby->state = BOSS_CHOOSES;
                }
                vars->lock_is_open = 1;
                vars->phase = vars->phase + 1;
            }
            /* the time of the red lock was over in the phase before (assumed): shows it, and starts it again */
            if (drek_boss_camera_move_request != 0) {
                moby->state = BOSS_STARTS_TIME;
            }
            break;
        /* Two seconds of explosions round it, then it falls. */
        case BOSS_DIES: {
            int every;

            TURN_TO(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
            update_drek_boss_arena_circling_movement(moby);
            vars->attack_timer = vars->attack_timer + 1;
            every = scale_ticks(20);
            if (vars->attack_timer % every == 0) {
                float angle = FastAddRots(moby->rot.z, random_float_between(-30.0f, 30.0f) * DEG_TO_RAD);

                v0[0] = FastCos(angle) * 6.0f;
                v0[1] = FastSin(angle) * 6.0f;
                v0[2] = 0.0f;
                v0[2] = random_float_between(3.0f, 8.0f);
                FastVecAdd(v0, v0, vars->pos.f);
                spawn_explosion(moby, veldin2_zero_vec, v0, 0.0f, 0.0f, 20, 6, 32, 1.0f, 2.5f, 9.0f, 1.0f, -1, 0.0f, 0,
                                0, -1, 0);
            }
            if (vars->attack_timer == scale_ticks(120)) {
                if (moby->next_seq != BOSS_ANIM_HURT) {
                    MobyBlendAnimation(moby, BOSS_ANIM_HURT, 5, 1);
                }
                v0[0] = FastCos(moby->rot.z) * 3.0f;
                v0[1] = FastSin(moby->rot.z) * 3.0f;
                v0[2] = 6.0f;
                FastVecAdd(v0, v0, vars->pos.f);
                spawn_explosion(moby, veldin2_zero_vec, v0, 0.0f, 0.0f, 40, 10, 32, 2.5f, 5.0f, 9.0f, 2.0f, -1, 10.0f,
                                0, 0, -1, 0);
            }
            if (moby->seq == moby->next_seq && moby->seq == BOSS_ANIM_HURT &&
                moby_anim_passes_frame(moby, 30.0f) != 0) {
                moby->state = BOSS_IS_GONE;
                lower_red_lock(&veldin2_moby_table[vars->red_lock]);
            }
            break;
        }
        /* The end of the game: the scene of its fall; the hero slams one more green lock, that is the trigger of the
           last scenes; the slideshow; the film with the credits (assumed); the menu of the won game. */
        case BOSS_IS_GONE:
            moby->collision = 0;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            moby->flags &= ~MOBY_IS_TARGET;
            if (vars->phase < PHASE_IS_BEATEN) {
                start_scene(SCENE_BEATEN);
                vars->phase = PHASE_IS_BEATEN;
                veldin2_cutscene_state.moves_hero = 1;
                {
                    /* KEPT: in locals, as above. */
                    LevelCuboid *cuboids = veldin2_cuboids;
                    int number = vars->checkpoint;

                    qcopy(&veldin2_cutscene_state.hero_pos, &cuboids[number].pos);
                    qcopy(&veldin2_cutscene_state.hero_rot, &cuboids[number].rot);
                }
                moby->state = BOSS_IS_IN_SCENE;
                vars->next_state = BOSS_IS_GONE;
            } else if (vars->phase == PHASE_IS_BEATEN) {
                if (g_hero.ground_moby != 0 && g_hero.air_frames.s == 0 &&
                    g_hero.ground_moby->oclass == MOBY_CLASS_THRUSTER_PACK_LOCK_GREEN &&
                    g_hero.state.current == HERO_STATE_THRUSTER_SLAM) {
                    if (vars->slam_ticks == 0) {
                        vars->slam_ticks = 1;
                    }
                } else if (vars->slam_ticks == 0) {
                    open_green_locks(vars->green_locks);
                }
                if (vars->slam_ticks != 0) {
                    int ticks = vars->slam_ticks++;

                    if (scale_ticks(40) < ticks) {
                        start_scene(SCENE_LAST_SLAM);
                        vars->phase = PHASE_SCENE_4;
                        moby->state = BOSS_IS_IN_SCENE;
                        vars->next_state = BOSS_IS_GONE;
                    }
                }
            } else if (vars->phase == PHASE_SCENE_4) {
                *(VecQuad *)v0 = 0;
                *(VecQuad *)v1 = 0;
                v0[0] = 660.6f;
                v0[1] = 481.4f;
                v0[2] = 112.6f;
                v1[1] = -0.12f;
                v1[2] = -2.76f;
                pose_camera_start(v0, v1, 1, 0, 0);
                start_scene(SCENE_END);
                vars->phase = PHASE_SCENE_5;
            } else if (vars->phase == PHASE_SCENE_5 && veldin2_game_mode == GAME_MODE_PLAY) {
                start_slideshow();
                vars->phase = PHASE_SLIDESHOW;
            } else {
                if (vars->phase == PHASE_SLIDESHOW && veldin2_game_mode == GAME_MODE_PLAY) {
                    queue_movie_with_game_language(MOVIE_END);
                    vars->phase = PHASE_MOVIE;
                } else if (vars->phase == PHASE_MOVIE && veldin2_game_mode == GAME_MODE_PLAY) {
                    drek_boss_third_arena_scene_shown = 0;
                    drek_boss_is_beaten = 0;
                    open_pause_menu(MENU_OPEN_GAME_WON);
                    DeleteMoby(vars->seat);
                    if (vars->drek != 0) {
                        DeleteMoby(vars->drek);
                    }
                    DeleteMoby(moby);
                    return;
                }
            }
            break;
    }
    update_drek_boss_camera_and_meter(moby);
    if (moby->visible != 0) {
        moby_point_position(moby, BOSS_JOINT_TRAIL, v0);
        moby_point_position(moby, BOSS_JOINT_TRAIL_END, v1);
        FastVecSub(v2, v0, v1);
        vec_scale_to_length(v2, v2, 0.1f);
        spawn_engine_flame(v0, v0, v2, 600000.0f, 0.0f);
    }
    if (vars->phase >= PHASE_THIRD_ARENA) {
        g_hero.grind_look_moby = moby;
    }
    qcopy(&moby->pos, vars->pos.f);
    slow = 0.3f;
    fast = 0.03f;
    vars->bob_phase = FastAddRots(vars->bob_phase, g_frame_time * DEG(180));
    ApproachWithVelocity_v(vars->bob_height * FastSin(vars->bob_phase) + vars->lift, g_frame_time_sq * 4.0f,
                           g_frame_time_sq * 4.0f, g_frame_time * 4.0f, &vars->bob, &vars->bob_speed);
    moby->pos.z = moby->pos.z + vars->bob;
    vars->lift = 0.0f;
    update_joint_turn(moby, &vars->body, BOSS_JOINT_BODY, g_frame_scale_sq * fast, g_frame_scale_sq * slow);
    update_joint_turn(moby, &vars->head, BOSS_JOINT_HEAD, g_frame_scale_sq * fast, g_frame_scale_sq * slow);
    vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(200));
    {
        int color = FastTweenColor(0x30C8C8C8, 0x1C393939, FastSin(vars->glow_phase) * 0.5f + 0.5f);
        int red = color & 0xFF;
        int green = (color >> 8) & 0xFF;
        int blue = (color >> 16) & 0xFF;
        int alpha = (unsigned int)color >> 24;

        moby->glow_color = color;
        vars->lamp_color = (alpha << 24) | ((blue / 3) << 16) | (green << 8) | (red / 3);
    }
    if (moby->visible != 0) {
        AddDrawCallback(render_drek_boss_joint_glows, moby);
    }
}

/* Counts how often the hero falls to death from the platforms, once for each life: they tilt and sink slower then
   (sinking_platform_fall_count). */
void count_fall_from_platform(Moby *boss) {
    BossVars *vars = (BossVars *)boss->pvars;
    if (vars->fall_is_counted == 0) {
        if (g_hero.grounded_frames != 0) {
            vars->last_ground = g_hero.ground_moby;
        }
        if (g_hero.state.current == HERO_STATE_FATAL_FALL) {
            Moby *ground = vars->last_ground;
            vars->fall_is_counted = 1;
            if (ground != 0) {
                if (ground->oclass == MOBY_CLASS_FLOATING_PLATFORM_587) {
                    sinking_platform_fall_count = sinking_platform_fall_count + 1;
                }
            }
        }
    }
}

extern float l18_drek_boss_class_scale_multiplier_gp SDATA(l18_drek_boss_class_scale_multiplier_gp); /* 1 */
extern int drek_boss_phase_camera_ticks SDATA(drek_boss_phase_camera_ticks); /* 180 */
extern int drek_boss_arena_transition_frame_count_gp SDATA(drek_boss_arena_transition_frame_count_gp); /* 60 */
/* 1 would put the first arena together again; nothing sets it (assumed: for tests). */
extern int drek_boss_arena_phase_reset_requested_gp SDATA(drek_boss_arena_phase_reset_requested_gp);

/* The states of the fight with Ratchet, without the missiles. The robot can be hurt in these and in
   BOSS_FIGHTS_GIANT_CLANK. */
#define BOSS_ATTACKS(state) ((state) >= BOSS_CHOOSES && (state) <= BOSS_CHASES_HERO)

/* Takes the hits and starts the next phase when the health is down to the end of this one. Also puts Drek in his seat
   on the robot, chooses its target and looks if the hero has slammed the red lock in time. */
void update_drek_boss_damage_and_phase(Moby *moby) {
    BossVars *vars = (BossVars *)moby->pvars;
    int result;
    float damage;
    HitMessage *hit;
    int phase_is_over = 0;
    float end_health;
    Moby *made;
    float matrix[16];
    float from[4];
    float to[4];
    float from_rot[4];
    float to_rot[4];
    float hero_place[4];
    float away[4];

    moby->scale = moby->pclass->scale * l18_drek_boss_class_scale_multiplier_gp;
    set_weapon_radius_from_hero_distance(moby, 0.5f);
    end_health = PHASE_END_HEALTH(vars->phase);
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    /* its own rings, rockets and mines do nothing to it; a mine that the Suck Cannon shot does */
    if (hit != 0) {
        Moby *source = hit->source;
        if (source != 0) {
            s16 oclass = source->oclass;
            if (oclass == MOBY_CLASS_DREK_BOSS_RING_SHOT || oclass == MOBY_CLASS_ROCKET_564 ||
                (oclass == MOBY_CLASS_MINE_568 && source->command == 0)) {
                hit = 0;
            }
        }
    }
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, 4);
    if (result != HIT_RESULT_NONE) {
        int state = moby->state;
        if (BOSS_ATTACKS(state) || state == BOSS_FIGHTS_GIANT_CLANK) {
            Moby *source = hit->source;
            if (source != 0) {
                s16 oclass = source->oclass;
                if (oclass != MOBY_CLASS_TESLA_CLAW) {
                    if (oclass == MOBY_CLASS_BLASTER_SHOT) {
                        damage = damage * 0.666f;
                    }
                } else {
                    damage = damage * 3.0f;
                }
            }
            if (g_hero.state.control_mode == HERO_MODE_GRIND) {
                vars->grind_damage = vars->grind_damage + damage;
            } else {
                vars->ground_damage = vars->ground_damage + damage;
            }
            if (damage != 0.0f) {
                float health;
                if (moby->state == BOSS_FIGHTS_GIANT_CLANK) {
                    if (hit != 0 && (hit->flags & HIT_FROM_GIANT_CLANK) && moby->next_seq != BOSS_ANIM_HURT) {
                        MobyBlendAnimation(moby, BOSS_ANIM_HURT, 5, 1);
                    }
                }
                if (end_health <= vars->health && vars->health - damage < end_health) {
                    phase_is_over = 1;
                }
                health = vars->health - damage;
                vars->health = health;
                if (health < end_health) {
                    vars->health = end_health;
                }
                vars->color_fade.color[0] = 240;
                StartColorFade(moby, &vars->color_fade);
                if (vars->health == 0.0f) {
                    if (vars->hud_meter != -1) {
                        set_hud_element_flags(vars->hud_meter, 0);
                        vars->hud_meter = -1;
                    }
                    moby->state = BOSS_DIES;
                    PLAY_ANIM(BOSS_ANIM_IDLE, scale_ticks(20));
                    if (voice_is_playing(moby, vars->voice) != 0) {
                        int voice = vars->voice;
                        STOP_VOICE_OF(moby, voice);
                        vars->voice = -1;
                    }
                    vars->attack_timer = 0;
                    phase_is_over = 0;
                }
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    vars->hud_health = truncate_float_to_s32(vars->health);
    StepColorFade(moby, &vars->color_fade);
    if (vars->seat == 0) {
        made = CreateMoby(MOBY_CLASS_DREK_SEAT);
        vars->seat = made;
        made->update_dist = 255;
        vars->seat->visible = 1;
        MobyBlendAnimation(vars->seat, 1, 0, 0);
    }
    vars->seat->draw_dist = moby->draw_dist;
    vars->seat->flags = moby->flags | MOBY_OWN_MATRIX;
    get_moby_joint_matrix_in_level(moby, BOSS_JOINT_SEAT, matrix);
    copy_matrix3x4(&vars->seat->rot_row0, matrix);
    moby_point_position(moby, BOSS_JOINT_SEAT, &vars->seat->pos);
    moby_build_matrix(vars->seat);
    if (vars->drek == 0) {
        made = CreateMoby(MOBY_CLASS_DREK);
        vars->drek = made;
        made->update_dist = 255;
        vars->drek->visible = 1;
        MobyBlendAnimation(vars->drek, 1, 0, 0);
    }
    vars->drek->draw_dist = moby->draw_dist;
    vars->drek->flags = moby->flags | MOBY_OWN_MATRIX;
    get_moby_joint_matrix_in_level(vars->seat, 0, matrix);
    copy_matrix3x4(&vars->drek->rot_row0, matrix);
    moby_point_position(vars->seat, 0, &vars->drek->pos);
    moby_build_matrix(vars->drek);
    {
        LevelPath *area = veldin2_paths[vars->arena_path];
        FindNearestEligibleMoby(512.0f, moby, &vars->target, 0, 0, area->points, area->count);
    }
    if (vars->target.moby == 0) {
        vars->target.moby = g_hero.moby;
    }
    {
        int state = moby->state;
        if (BOSS_ATTACKS(state)) {
            int lock_result = poll_red_lock(&veldin2_moby_table[vars->red_lock]);
            if (lock_result == 1) {
                /* slammed in time: chases the hero at once */
                moby->state = BOSS_CHASES_HERO;
                PLAY_ANIM(BOSS_ANIM_CHASE, scale_ticks(20));
                vars->attack_timer = scale_ticks(600);
                vars->timer = scale_ticks(20);
                vars->lock_is_open = 0;
                vars->damage_ring = create_damage_ring(moby, vars->pos.f, DAMAGE_RING_RADIUS);
            } else if (lock_result == -1) {
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                moby->state = BOSS_IS_IN_SCENE;
                start_scene(SCENE_TIME_IS_OVER);
                vars->next_state = BOSS_HERO_HAS_LOST;
            }
        }
    }
    if (phase_is_over != 0 || drek_boss_arena_phase_reset_requested_gp != 0) {
        if (g_hero.health.hp != 0) {
            if (drek_boss_arena_phase_reset_requested_gp != 0) {
                int i;
                vars->phase = PHASE_FIRST_ARENA;
                for (i = 0; i < 4; i++) {
                    reset_arena_piece(&veldin2_moby_table[vars->first_arena_pieces[i]]);
                }
                drek_boss_arena_phase_reset_requested_gp = 0;
            }
            if (vars->phase < PHASE_THIRD_ARENA) {
                /* Leaves this arena: goes to its edge, 25 m from the middle on the side of the next flight, and the
                   camera flies from in front of it to above the first platform, where the hero is put. From here on
                   phase - 1 is the arena it leaves. */
                int old_phase;
                int phase;
                LevelPath *path;
                float yaw;
                moby->state = BOSS_LEAVES_ARENA;
                old_phase = vars->phase;
                phase = old_phase + 1;
                vars->phase = phase;
                path = veldin2_paths[vars->arena_paths[phase]];
                vars->flight = path;
                vars->platform_group = vars->platforms[phase];
                vars->flight_point = 1;
                vars->speed = 0.0f;
                qcopy(vars->leave_pos.f, &path->points[0]);
                FastVecSub(vars->leave_pos.f, vars->leave_pos.f, &veldin2_cuboids[vars->arenas[old_phase]].pos);
                vec_set_length_xy(vars->leave_pos.f, vars->leave_pos.f, 25.0f);
                vars->leave_pos.f[2] = 0;
                FastVecAdd(vars->leave_pos.f, vars->leave_pos.f, &veldin2_cuboids[vars->arenas[vars->phase - 1]].pos);
                clear_u64_value(vars->leave_rot.f);
                yaw = fast_atan2(veldin2_cuboids[vars->arenas[vars->phase - 1]].pos.f[0] - vars->leave_pos.f[0],
                                 veldin2_cuboids[vars->arenas[vars->phase - 1]].pos.f[1] - vars->leave_pos.f[1]);
                vars->leave_rot.f[2] = yaw;
                qcopy(from, vars->leave_pos.f);
                end_health = 20.0f; /* KEPT: a number in the variable from above */
                from[0] += FastCos(yaw) * end_health;
                from[1] += FastSin(vars->leave_rot.f[2]) * end_health;
                from[2] += 3.0f;
                qcopy(hero_place, &veldin2_cuboids[vars->leave_places[vars->phase - 1]].pos);
                hero_place[2] += end_health;
                hero_place[2] = probe_ground_height(hero_place, 0, 0.5f);
                qcopy(to, hero_place);
                FastVecSub(away, &veldin2_cuboids[vars->arenas[vars->phase - 1]].pos, to);
                away[2] = 0;
                vec_scale_to_length(away, away, -15.0f);
                FastVecAdd(to, to, away);
                to[2] += 15.0f;
                hero_place[3] = fast_atan2(hero_place[0] - to[0], hero_place[1] - to[1]);
                clear_u64_value(from_rot);
                from_rot[2] = fast_atan2(vars->leave_pos.f[0] - from[0], vars->leave_pos.f[1] - from[1]);
                from_rot[1] = -DEG(10);
                clear_u64_value(to_rot);
                {
                    LevelPath *flight = vars->flight;
                    to_rot[2] = fast_atan2(flight->points[0].x - to[0], flight->points[0].y - to[1]);
                }
                to_rot[1] = DEG(20);
                start_camera_transition(vars->camera_mover, from, to, from_rot, to_rot, hero_place,
                                        drek_boss_phase_camera_ticks, drek_boss_arena_transition_frame_count_gp,
                                        TRANSITION_PLAIN);
            } else {
                moby->state = BOSS_OPENS_GREEN_LOCK;
                if (voice_is_playing(moby, vars->voice) != 0) {
                    int voice = vars->voice;
                    STOP_VOICE_OF(moby, voice);
                    vars->voice = -1;
                }
                PLAY_ANIM(BOSS_ANIM_IDLE, scale_ticks(20));
                vars->green_lock = find_thruster_pack_lock_green_moby_with_largest_xy_angle_in_list(
                    vars->pos.f, &g_hero.motion.pos, vars->green_locks);
                vars->grind_damage = 0.0f;
                vars->ground_damage = 0.0f;
            }
        }
    }
}

/* Moves the robot towards a place, but not up or down, at `max_speed` metres per frame at most; it speeds up and
   brakes at 10 m/s^2. Returns 1 when it stands there. */
int move_drek_boss_towards(Moby *boss, float max_speed, void *goal) {
    BossVars *vars = (BossVars *)boss->pvars;
    float *pos = vars->pos.f;
    float step[4];
    float moved[4];
    float zero = 0.0f;
    float distance;
    float accel;
    moved[0] = zero;
    FastVecSub(step, goal, pos);
    step[2] = zero;
    distance = FastVecLength(step);
    accel = g_frame_time_sq * 10.0f;
    ApproachWithVelocity_v(distance, accel, accel, max_speed, moved, &vars->speed);
    vec_scale_to_length(step, step, vars->speed);
    FastVecAdd(pos, pos, step);
    if (distance < 0.1f) {
        if (vars->speed < 0.1f) {
            return 1;
        }
        return 0;
    }
    return 0;
}

extern float drek_boss_hero_follow_mode_0f_radius_gp SDATA(drek_boss_hero_follow_mode_0f_radius_gp); /* 24 */
extern float l18_drek_boss_hero_follow_target_distance SDATA(l18_drek_boss_hero_follow_target_distance); /* 12 */

/* Chases the hero, but not further than 30 m from the middle of the arena, or 24 m while the hero is on the rail. It is
   as fast as the hero at a distance of 12 m, faster when it is further away and slower when it is nearer; always
   between 4.75 and 20 m/s. */
void move_drek_boss_after_hero(Moby *boss) {
    float goal[4];
    BossVars *vars = (BossVars *)boss->pvars;
    float speed;
    float slowest, fastest;
    FastVecSub(goal, &g_hero.motion.pos, &veldin2_cuboids[vars->arena].pos);
    goal[2] = 0.0f;
    if (g_hero.state.control_mode == HERO_MODE_GRIND) {
        ClampVectorLength(goal, drek_boss_hero_follow_mode_0f_radius_gp);
    } else {
        ClampVectorLength(goal, l18_drek_boss_hero_follow_default_radius);
    }
    FastVecAdd(goal, goal, &veldin2_cuboids[vars->arena].pos);
    speed = g_hero.motion.full_speed;
    speed += (vec_distance_xy(&boss->pos, goal) - l18_drek_boss_hero_follow_target_distance) /
             l18_drek_boss_hero_follow_target_distance * (g_frame_time * 4.75f);
    fastest = g_frame_time * 20.0f;
    slowest = g_frame_time * 4.75f;
    if (speed > fastest) {
        speed = fastest;
    } else if (speed < slowest) {
        speed = slowest;
    }
    move_drek_boss_towards(boss, speed, goal);
}

extern char hero_pos[]; /* Hero.motion.pos */
/* How it circles: these speeds near the hero and far from them, in m/s, and what counts as far and near, in metres */
extern f32 circling_near_speed SDATA(D_L18_001623E0); /* 12 */
extern f32 circling_far_speed SDATA(D_L18_001623E4); /* 4 */
extern f32 circling_far_distance SDATA(D_L18_001623E8); /* 16 */
extern f32 circling_near_distance SDATA(D_L18_001623EC); /* 8 */
extern f32 circling_giant_clank_radius SDATA(D_L18_00162400); /* 15 */
extern f32 circling_radius SDATA(D_L18_00162404); /* 26 */

void func_L18_002F7F00_r(Moby *moby) __asm__("func_L18_002F7F00");
/* Flies round the middle of its arena to keep away from the hero: its place is 135 degrees further round than the
 * hero, on the side where it is already, and it goes there in steps of 10 degrees at most, so that it stays on the
 * circle. The nearer the hero is, the faster it goes; 20 m/s while the hero is on the rail. Outside of the
 * circle it goes 10 m/s, whatever the hero does.
 * Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l18/gameplay/vendor/002efb88.c, FUN_L18_002f6aa0. */
void func_L18_002F7F00_r(Moby *moby) {
    BossVars *vars = (BossVars *)moby->pvars;
    Vec4 goal;
    f32 yaw;
    f32 own_yaw;
    f32 near, far, slow, fast;
    f32 speed;
    f32 distance;

    yaw = fast_atan2(g_hero.motion.pos.f[0] - veldin2_cuboids[vars->arena].pos.f[0],
                     g_hero.motion.pos.f[1] - veldin2_cuboids[vars->arena].pos.f[1]);
    own_yaw = fast_atan2(vars->pos.f[0] - veldin2_cuboids[vars->arena].pos.f[0],
                         vars->pos.f[1] - veldin2_cuboids[vars->arena].pos.f[1]);
    if (FastSubRots(own_yaw, yaw) < 0.0f)
        yaw = FastAddRots(yaw, -DEG(135));
    else
        yaw = FastAddRots(yaw, DEG(135));
    yaw = FastSubRots(yaw, own_yaw);
    if (yaw > DEG(10))
        yaw = DEG(10);
    else if (yaw < -DEG(10))
        yaw = -DEG(10);
    yaw = FastAddRots(yaw, own_yaw);
    if (moby->state == BOSS_FIGHTS_GIANT_CLANK) {
        goal.f[0] = FastCos(yaw) * circling_giant_clank_radius;
        goal.f[1] = FastSin(yaw) * circling_giant_clank_radius;
        goal.f[2] = 0.0f;
    } else {
        goal.f[0] = FastCos(yaw) * circling_radius;
        goal.f[1] = FastSin(yaw) * circling_radius;
        goal.f[2] = 0.0f;
    }
    FastVecAdd(&goal, &goal, &veldin2_cuboids[vars->arena].pos);
    if (vec_distance_xy(&vars->pos, &veldin2_cuboids[vars->arena].pos) > circling_radius + 1.0f) {
        speed = 10.0f;
    } else if (g_hero.state.control_mode != HERO_MODE_GRIND) {
        near = circling_near_distance;
        far = circling_far_distance;
        slow = circling_far_speed;
        fast = circling_near_speed;
        if (moby->state == BOSS_SHOOTS_RINGS) {
            slow = 2.0f;
            fast = 5.5f;
            near *= 0.5f;
            far *= 0.5f;
        } else if (moby->state == BOSS_FIRES_ROCKETS) {
            slow = 6.0f;
            near *= 1.5f;
            fast = 10.0f;
            far *= 1.5f;
        }
        distance = vec_distance_xy(&moby->pos, hero_pos);
        if (far < distance)
            distance = far;
        else if (distance < near)
            distance = near;
        speed = 1.0f - (distance - near) / (far - near);
        speed = (fast - slow) * speed + slow;
    } else {
        speed = 20.0f;
    }
    move_drek_boss_towards(moby, speed * g_frame_time, &goal);
    ApproachValue(&vars->pos.f[2], veldin2_cuboids[vars->arena].pos.f[2], g_frame_time * 4.0f);
}

extern float drek_boss_platform_target_range_gp SDATA(drek_boss_platform_target_range_gp); /* 24 */
extern int drek_boss_platform_tilt_frame_count_gp SDATA(drek_boss_platform_tilt_frame_count_gp); /* 240 */

/* On its way over the floating platforms: lets every platform of the group that only waits for it sink, however far
   away; tells those within 24 m that a rocket comes; and returns the nearest of these in front of it, to fire at; 0 for
   none. */
Moby *find_platform_for_drek_boss(Moby *boss) {
    BossVars *vars = (BossVars *)boss->pvars;
    s16 *entry = veldin2_moby_groups[vars->platform_group];
    Moby *best = 0;
    float best_distance = 1024.0f;
    float way[4];
    if (entry == 0) {
        return 0;
    }
    /* KEPT: a jump into the loop; so the compiler does not keep constants in registers from before it. */
    goto first;
    for (;;) {
        int number;
        Moby *moby;
    first:
        number = GROUP_MOBY((u16)*entry);
        moby = GROUP_ENTRY_MOBY(*entry);
        if (moby->oclass == MOBY_CLASS_FLOATING_PLATFORM_587) {
            float *pos = vars->pos.f;
            Moby *platform;
            sink_waiting_platform(moby);
            platform = &veldin2_moby_table[number];
            if (vec_distance_xy(&platform->pos, pos) < drek_boss_platform_target_range_gp) {
                Moby *target;
                int ticks, tilt_ticks;
                float in_front;

                FastVecSub(way, &platform->pos, pos);
                target = &veldin2_moby_table[number];
                ticks = scale_ticks(60);
                tilt_ticks = scale_ticks(drek_boss_platform_tilt_frame_count_gp);
                loosen_platform(target, ticks, tilt_ticks);
                in_front = FastVecDot(way, &boss->rot_row0);
                if (0.333f < in_front) {
                    float distance = FastVecLength(way);
                    if (distance < best_distance) {
                        best_distance = distance;
                        best = platform;
                    }
                }
            }
        }
        if (*entry++ < 0) {
            break;
        }
    }
    return best;
}

/* These two values of Moby.state mark a moby that is gone.
   KEPT: with the test for 0 in one row; in brackets of their own the two tests become one. */
#define MOBY_IS_THERE(moby) (moby) != 0 && (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED

/* Hides a group of platforms, so that nobody can stand on them. */
void hide_platform_group(Moby *boss, int group) {
    s16 *entry = veldin2_moby_groups[group];
    if (entry != 0) {
        do {
            Moby *moby = &veldin2_moby_table[GROUP_MOBY((u16)*entry)];
            if (MOBY_IS_THERE(moby)) {
                u16 flags = moby->flags;
                moby->collision = 0;
                flags |= MOBY_HIDDEN;
                moby->visible = 0;
                moby->flags = flags;
            }
        } while (*entry++ >= 0);
    }
}

/* Shows a group of platforms again. */
void show_platform_group(Moby *boss, int group) {
    s16 *entry = veldin2_moby_groups[group];
    if (entry != 0) {
        do {
            Moby *moby = &veldin2_moby_table[GROUP_MOBY((u16)*entry)];
            if (MOBY_IS_THERE(moby)) {
                moby->visible = 1;
                moby->flags &= ~MOBY_HIDDEN;
                moby->collision = moby->pclass->collision;
            }
        } while (*entry++ >= 0);
    }
}

/* The columns of drek_boss_attacks_by_phase */
enum BossAttack {
    ATTACK_RINGS = 0,
    ATTACK_BALLS = 1,
    ATTACK_ROCKETS = 2,
    ATTACK_MINES = 3,
    ATTACK_GADGEBOTS = 4,
    ATTACK_CHASE = 5,
    ATTACK_COUNT = 6
};
/* 1: this attack is used in this phase. First rings and rockets; then also mines; Gadgebots; the chase; then all; and
   in the last phase all but the mines. */
extern s16 drek_boss_attacks_by_phase[][ATTACK_COUNT];

/* Returns the next attack, as a state: a random one of those that this phase has. It is never the last one again; no
   chase while the time at the red lock runs or when the hero is not near the arena; no Gadgebots just after the balls.
   After 100 bad tries it takes any.
   (BUG: the distance is to the arena of Giant Clank, which is 210 m away, so it never chases the hero this way: only
   after a slam on the red lock.) */
int choose_drek_boss_attack(Moby *boss) {
    BossVars *vars = (BossVars *)boss->pvars;
    int state = vars->last_attack;
    int tries = 0;
    int attack;
    int is_allowed;
    do {
        attack = random_integer_below(ATTACK_COUNT);
        switch (attack) {
            case ATTACK_RINGS:
                state = BOSS_SHOOTS_RINGS;
                break;
            case ATTACK_BALLS:
                state = BOSS_THROWS_BALLS;
                break;
            case ATTACK_ROCKETS:
                state = BOSS_FIRES_ROCKETS;
                break;
            case ATTACK_MINES:
                state = BOSS_LAYS_MINES;
                break;
            case ATTACK_GADGEBOTS:
                state = BOSS_SENDS_GADGEBOTS;
                break;
            case ATTACK_CHASE:
                state = BOSS_CHASES_HERO;
                break;
        }
        is_allowed = drek_boss_attacks_by_phase[vars->phase][attack];
        if (state == vars->last_attack)
            is_allowed = 0;
        if (state == BOSS_CHASES_HERO) {
            if (vars->lock_is_open != 0) {
                is_allowed = 0;
            } else {
                float distance =
                    vec_distance_xy(&g_hero.motion.pos, &veldin2_cuboids[vars->arenas[GIANT_CLANK_ARENA]].pos);
                if (l18_drek_boss_hero_follow_default_radius + 2.0f < distance)
                    is_allowed = 0;
            }
        }
        if (state == BOSS_SENDS_GADGEBOTS) {
            if (vars->last_attack == BOSS_THROWS_BALLS)
                is_allowed = 0;
        }
        if (is_allowed != 0)
            break;
        tries++;
    } while (tries < 100);
    return state;
}

/* KEPT: a place whose first two numbers are copied as one of 64 bits. */
typedef union PosBits {
    long long xy;
    float f[4];
} PosBits;

/* Turns a joint of the robot so that it looks from one place at another. */
void aim_drek_boss_joint(Moby *boss, JointTurn *joint, PosBits *from_, PosBits *to_) {
    PosBits from, to;
    from.xy = from_->xy;
    to.xy = to_->xy;
    joint->yaw = FastSubRots(fast_atan2(to.f[0] - from.f[0], to.f[1] - from.f[1]), boss->rot.z);
}

/* KEPT: ApproachWithVelocity with its arguments in a third order. */
extern float ApproachWithVelocity_p(float *value, float goal, float *speed, float accel, float brake,
                                    float max_speed) __asm__("func_00214D88");

/* CameraDef.info of the camera of the fight (id 18), as far as this file needs it */
typedef struct BossCameraInfo {
    u8 pad_00[52];
    f32 distance; /* 0x34 from the hero */
    f32 height; /* 0x38 */
} BossCameraInfo;

#define CAMERA_ID_BOSS 18
#define CAMERA_COUNT 48

extern int veldin2_camera_is_used[]; /* not 0: the camera of that number is there */
extern Camera veldin2_cameras[];
extern CameraSystem l18_camera;
extern float drek_boss_camera_max_speed SDATA(drek_boss_camera_max_speed); /* 8 */
extern float drek_boss_camera_acceleration SDATA(drek_boss_camera_acceleration); /* 8 */
/* The camera is further back the nearer the robot is to the hero: from 6 m to 16 m between them. */
extern float drek_boss_camera_near_hero_distance SDATA(drek_boss_camera_near_hero_distance); /* 6 */
extern float drek_boss_camera_far_hero_distance SDATA(drek_boss_camera_far_hero_distance); /* 16 */
extern float drek_boss_camera_distance_far SDATA(drek_boss_camera_distance_far); /* 9 */
extern float drek_boss_camera_height_far SDATA(drek_boss_camera_height_far); /* 3 */
extern float drek_boss_camera_distance_near SDATA(drek_boss_camera_distance_near); /* 16 */
extern float drek_boss_camera_height_near SDATA(drek_boss_camera_height_near); /* 5 */
/* While it chases a hero on the rail */
extern float drek_boss_camera_distance_on_rail SDATA(drek_boss_camera_distance_on_rail); /* 10 */
extern float drek_boss_camera_height_on_rail SDATA(drek_boss_camera_height_on_rail); /* 1 */
/* While it chases a hero in the arena */
extern float drek_boss_camera_distance_in_arena SDATA(drek_boss_camera_distance_in_arena); /* 14 */
extern float drek_boss_camera_height_in_arena SDATA(drek_boss_camera_height_in_arena); /* 4 */
/* Between the arenas, also for the normal camera */
extern float drek_boss_follow_camera_distance_target_gp SDATA(drek_boss_follow_camera_distance_target_gp); /* 10 */
extern float drek_boss_follow_camera_height_target_gp SDATA(drek_boss_follow_camera_height_target_gp); /* 5 */

/* Sets how far the camera of the fight is from the hero and how high, for what the robot does. Between the arenas it
   gives the view back to the normal camera and takes the health meter away; in the fight it shows the meter. */
void update_drek_boss_camera_and_meter(Moby *moby) {
    BossVars *vars = (BossVars *)moby->pvars;
    BossCameraInfo *camera = (BossCameraInfo *)veldin2_camera_descriptors[vars->camera_index].info;
    float t;
    float distance;
    float height;
    float *distance_now;
    float *height_now;
    float *distance_speed;
    float *height_speed;
    unsigned char state;

    fast_dec_timer(&vars->ring_timer);
    t = vec_distance_xy(&g_hero.motion.pos, vars->pos.f);
    if (t > drek_boss_camera_far_hero_distance) {
        t = drek_boss_camera_far_hero_distance;
    } else if (t < drek_boss_camera_near_hero_distance) {
        t = drek_boss_camera_near_hero_distance;
    }
    t = t - drek_boss_camera_near_hero_distance;
    t = t / (drek_boss_camera_far_hero_distance - drek_boss_camera_near_hero_distance);
    distance = (drek_boss_camera_distance_far - drek_boss_camera_distance_near) * t + drek_boss_camera_distance_near;
    height = (drek_boss_camera_height_far - drek_boss_camera_height_near) * t + drek_boss_camera_height_near;
    state = moby->state;
    if (state == BOSS_CHASES_HERO) {
        if ((g_hero.state.control_mode == HERO_MODE_GRIND || g_hero.state.current == HERO_STATE_GRIND_HURT) &&
            vars->lock_is_open == 0 && vars->grind_damage <= 25.0f && vars->ring_timer == 0) {
            distance = drek_boss_camera_distance_on_rail;
            height = drek_boss_camera_height_on_rail;
            distance_now = &camera->distance;
            height_now = &camera->height;
            distance_speed = &vars->camera_distance_speed;
            height_speed = &vars->camera_height_speed;
        } else {
            distance_now = &camera->distance;
            height_now = &camera->height;
            height_speed = &vars->camera_height_speed;
            distance_speed = &vars->camera_distance_speed;
            if (vec_distance_xy(&g_hero.motion.pos, &veldin2_cuboids[vars->arena].pos) < 28.0f) {
                distance = drek_boss_camera_distance_in_arena;
                height = drek_boss_camera_height_in_arena;
            }
        }
    } else if (state == BOSS_BREAKS_ARENA || state == BOSS_UNUSED_6) {
        distance = drek_boss_follow_camera_distance_target_gp;
        height = drek_boss_follow_camera_height_target_gp;
        distance_now = &camera->distance;
        height_now = &camera->height;
        distance_speed = &vars->camera_distance_speed;
        height_speed = &vars->camera_height_speed;
    } else if (state == BOSS_STARTS || state == BOSS_FLIES_AWAY || state == BOSS_WAITS_IN_ARENA ||
               state == BOSS_WAITS_FOR_HERO || state == BOSS_IS_GONE) {
        int i;
        distance_now = &camera->distance;
        height_now = &camera->height;
        for (i = 0, distance_speed = &vars->camera_distance_speed, height_speed = &vars->camera_height_speed;
             i < CAMERA_COUNT; i++) {
            Camera *slot;
            if (vars->was_on_platform == 0) {
                Moby *ground;
                ground = g_hero.ground_moby;
                if (ground != 0 && ground->oclass == MOBY_CLASS_FLOATING_PLATFORM_587) {
                    vars->was_on_platform = 1;
                }
            }
            if (veldin2_camera_is_used[i] != 0) {
                slot = &veldin2_cameras[i];
                if (slot->id == CAMERA_ID_BOSS) {
                    release_moby_camera_control(slot);
                    if (vars->hud_meter != -1) {
                        set_hud_element_flags(vars->hud_meter, 0);
                        vars->hud_meter = -1;
                    }
                    if (moby->state >= BOSS_FIGHTS_GIANT_CLANK) {
                        if (vars->was_on_platform != 0 || drek_boss_is_beaten != 0) {
                            Camera *current;
                            current = l18_camera.current;
                            if (current != 0 && current->id == CAMERA_ID_BEHIND_HERO) {
                                follow_camera_set_distance(drek_boss_follow_camera_distance_target_gp, 0.003f, 0);
                                follow_camera_set_height(drek_boss_follow_camera_height_target_gp, 0.003f);
                            }
                        }
                    }
                    break;
                }
            }
        }
    } else {
        distance_now = &camera->distance;
        height_now = &camera->height;
        distance_speed = &vars->camera_distance_speed;
        height_speed = &vars->camera_height_speed;
        if (vars->health > 0.0f) {
            /* base + 32 is draw_hud_segment_meter */
            vars->hud_meter = show_hud_element(HUD_SLOT_METER | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)init_hud_counter,
                                               (int)Hud_UpdateCounter, (int)draw_segmented_hud_meter_base + 32,
                                               (int)&vars->hud_health, 350);
        }
    }
    ApproachWithVelocity_p(distance_now, distance, distance_speed, drek_boss_camera_acceleration * g_frame_time_sq,
                           drek_boss_camera_acceleration * g_frame_time_sq, drek_boss_camera_max_speed * g_frame_time);
    ApproachWithVelocity_p(height_now, height, height_speed, drek_boss_camera_acceleration * g_frame_time_sq,
                           drek_boss_camera_acceleration * g_frame_time_sq, drek_boss_camera_max_speed * g_frame_time);
}

/* The smoke of a shot (drek_boss_firing_particle_*) and its spark (drek_boss_firing_secondary_effect_*): how many,
   how fast in metres per frame, and how long in ticks. */
extern int drek_boss_firing_secondary_effect_initial_color_gp SDATA(drek_boss_firing_secondary_effect_initial_color_gp);
extern int drek_boss_firing_secondary_effect_final_color_gp SDATA(drek_boss_firing_secondary_effect_final_color_gp);
extern int drek_boss_firing_particle_count_gp SDATA(drek_boss_firing_particle_count_gp); /* 4 */
extern float drek_boss_firing_particle_speed_range_start_gp
    SDATA(drek_boss_firing_particle_speed_range_start_gp); /* 0.06 */
extern float drek_boss_firing_particle_speed_range_end_gp
    SDATA(drek_boss_firing_particle_speed_range_end_gp); /* 0.12 */
extern float drek_boss_firing_particle_initial_size_gp SDATA(drek_boss_firing_particle_initial_size_gp);
extern float drek_boss_firing_particle_size_increment_gp SDATA(drek_boss_firing_particle_size_increment_gp);
extern float drek_boss_firing_particle_gravity_direction_scale_gp
    SDATA(drek_boss_firing_particle_gravity_direction_scale_gp); /* 0 */
extern int drek_boss_firing_particle_increment_range_start_gp SDATA(drek_boss_firing_particle_increment_range_start_gp);
extern int drek_boss_firing_particle_increment_range_end_gp SDATA(drek_boss_firing_particle_increment_range_end_gp);
extern int drek_boss_firing_particle_lifetime_range_start_frames_gp
    SDATA(drek_boss_firing_particle_lifetime_range_start_frames_gp); /* 20 */
extern int drek_boss_firing_particle_lifetime_range_end_frames_gp
    SDATA(drek_boss_firing_particle_lifetime_range_end_frames_gp); /* 40 */
extern float drek_boss_firing_particle_velocity_multiplier_gp
    SDATA(drek_boss_firing_particle_velocity_multiplier_gp); /* 0.98 */
extern int drek_boss_firing_secondary_effect_count_gp SDATA(drek_boss_firing_secondary_effect_count_gp); /* 1 */
extern float drek_boss_firing_secondary_effect_emission_length_range_start_gp
    SDATA(drek_boss_firing_secondary_effect_emission_length_range_start_gp); /* 0.2 */
extern float drek_boss_firing_secondary_effect_emission_length_range_end_gp
    SDATA(drek_boss_firing_secondary_effect_emission_length_range_end_gp); /* 0.3 */
extern int drek_boss_firing_secondary_effect_lifetime_range_start_frames_gp
    SDATA(drek_boss_firing_secondary_effect_lifetime_range_start_frames_gp); /* 20 */
extern int drek_boss_firing_secondary_effect_lifetime_range_end_frames_gp
    SDATA(drek_boss_firing_secondary_effect_lifetime_range_end_frames_gp); /* 40 */
extern float drek_boss_firing_secondary_effect_initial_size_gp SDATA(drek_boss_firing_secondary_effect_initial_size_gp);

/* Smoke and a spark at `pos`, the place where a shot leaves the robot. They fly forwards. */
void spawn_drek_boss_firing_effects(Moby *boss, void *pos) {
    QuadCorner forward = {{0.0f, 0.0f, 0.0f, 0.0f}};
    QuadCorner place = {{0.0f, 0.0f, 0.0f, 0.0f}};
    float unused_pos[4];
    float velocity[4];
    forward.f[0] = 1.0f;
    forward.f[3] = 1.0f;
    place.f[0] = 0.23f;
    place.f[3] = 1.0f;
    fast_dec_byte_timer(&boss->command);
    /* a place 0.23 m in front of the robot; the particles are made at `pos` */
    transform_vector_by_basis(&place, &place, &boss->rot_row0);
    FastVecAdd(unused_pos, &boss->pos, &place);
    transform_vector_by_basis(&forward, &forward, &boss->rot_row0);
    {
        int i;
        for (i = 0; i < drek_boss_firing_particle_count_gp; i++) {
            int turn;
            vec_scale_to_length(velocity, &forward,
                                random_float_between(drek_boss_firing_particle_speed_range_start_gp,
                                                     drek_boss_firing_particle_speed_range_end_gp));
            turn = truncate_float_to_s32(randf_sym((float)drek_boss_firing_particle_increment_range_start_gp,
                                                   (float)drek_boss_firing_particle_increment_range_end_gp));
            spawn_cloud_particle(
                pos, velocity,
                scale_ticks(random_int_between(drek_boss_firing_particle_lifetime_range_start_frames_gp,
                                               drek_boss_firing_particle_lifetime_range_end_frames_gp)),
                127, 0xFFFFFF, turn, drek_boss_firing_particle_initial_size_gp,
                drek_boss_firing_particle_size_increment_gp, drek_boss_firing_particle_velocity_multiplier_gp,
                drek_boss_firing_particle_gravity_direction_scale_gp, 0.85f);
        }
    }
    {
        int j;
        for (j = 0; j < drek_boss_firing_secondary_effect_count_gp; j++) {
            vec_scale_to_length(velocity, &forward,
                                random_float_between(drek_boss_firing_secondary_effect_emission_length_range_start_gp,
                                                     drek_boss_firing_secondary_effect_emission_length_range_end_gp));
            spawn_spark_particle(
                pos, velocity, drek_boss_firing_secondary_effect_initial_color_gp,
                drek_boss_firing_secondary_effect_final_color_gp,
                scale_ticks(random_int_between(drek_boss_firing_secondary_effect_lifetime_range_start_frames_gp,
                                               drek_boss_firing_secondary_effect_lifetime_range_end_frames_gp)),
                1, drek_boss_firing_secondary_effect_initial_size_gp);
        }
    }
}

/* The lamps on the seat of Drek */
extern int drek_boss_rider_glow_period SDATA(drek_boss_rider_glow_period); /* 60 ticks */
extern int drek_boss_rider_glow_color_a SDATA(drek_boss_rider_glow_color_a);
extern int drek_boss_rider_glow_color_b SDATA(drek_boss_rider_glow_color_b);
extern float drek_boss_rider_glow_size SDATA(drek_boss_rider_glow_size); /* 0.25 */
extern float drek_boss_rider_glow_offset SDATA(drek_boss_rider_glow_offset); /* towards the camera: -0.15 */
/* The lights where the Gadgebots come out */
extern int drek_boss_animation_glow_blend_start_color_gp SDATA(drek_boss_animation_glow_blend_start_color_gp);
extern int drek_boss_animation_glow_blend_end_color_gp SDATA(drek_boss_animation_glow_blend_end_color_gp);
extern int drek_boss_animation_glow_cycle_period_frames_gp
    SDATA(drek_boss_animation_glow_cycle_period_frames_gp); /* 30 */
extern float drek_boss_animation_glow_quad_scale_gp SDATA(drek_boss_animation_glow_quad_scale_gp); /* 1 */
extern float drek_boss_animation_glow_position_offset_scale_gp SDATA(drek_boss_animation_glow_position_offset_scale_gp);

/* A full turn, as this game writes it here; exact is 6.28318. */
#define GLOW_TURN 6.18318f

/* Draws the lights on the robot: two lamps on the seat, two more while it lets out Gadgebots, and eight on its body. */
void render_drek_boss_joint_glows(Moby *moby) {
    float pos[4];
    float gate_pos[4];
    BossVars *vars = (BossVars *)moby->pvars;
    int period = scale_ticks(drek_boss_rider_glow_period);
    float wave = IntToFloat(veldin2_frame_count % period);
    int color;
    int i;
    wave = wave / IntToFloat(period);
    wave = wave * GLOW_TURN;
    wave = FastSin(wave - 3.14159f);
    color = FastTweenColor(drek_boss_rider_glow_color_a, drek_boss_rider_glow_color_b, wave * 0.5f + 0.5f);
    moby_point_position(vars->seat, 1, pos);
    draw_glow_facing_camera(pos, color, drek_boss_rider_glow_size, drek_boss_rider_glow_offset);
    moby_point_position(vars->seat, 2, pos);
    draw_glow_facing_camera(pos, color, drek_boss_rider_glow_size, drek_boss_rider_glow_offset);
    if (moby->next_seq == BOSS_ANIM_GADGEBOTS_START || moby->next_seq == BOSS_ANIM_GADGEBOTS ||
        moby->next_seq == BOSS_ANIM_GADGEBOTS_END) {
        int gate_period = scale_ticks(drek_boss_animation_glow_cycle_period_frames_gp);
        float gate_wave = IntToFloat(veldin2_frame_count % gate_period);
        int gate_color;
        gate_wave = gate_wave / IntToFloat(gate_period);
        gate_wave = gate_wave * GLOW_TURN;
        gate_wave = FastSin(gate_wave - 3.14159f);
        gate_color = FastTweenColor(drek_boss_animation_glow_blend_start_color_gp,
                                    drek_boss_animation_glow_blend_end_color_gp, gate_wave * 0.5f + 0.5f);
        moby_point_position(moby, BOSS_JOINT_GADGEBOTS_1, gate_pos);
        draw_glow_facing_camera(gate_pos, gate_color, drek_boss_animation_glow_quad_scale_gp,
                                drek_boss_animation_glow_position_offset_scale_gp);
        moby_point_position(moby, BOSS_JOINT_GADGEBOTS_2, gate_pos);
        draw_glow_facing_camera(gate_pos, gate_color, drek_boss_animation_glow_quad_scale_gp,
                                drek_boss_animation_glow_position_offset_scale_gp);
    }
    for (i = 0; i < 8; i++) {
        moby_point_position(moby, BOSS_JOINT_LAMPS + i, pos);
        draw_glow_facing_camera(pos, vars->lamp_color, 0.7f, 0.5f);
    }
}

/* Moby 1432: does nothing. It is hidden and has no more updates; set_pool_group_height gives it the height of a
   pool. What it is for is not known. */
void inert_moby_update(Moby *moby) {
    if (moby->state == MOBY_STARTS) {
        moby->state = MOBY_RUNS;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_UPDATE;
        moby->visible = 0;
    }
}
