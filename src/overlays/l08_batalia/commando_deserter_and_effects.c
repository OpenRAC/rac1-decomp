/* Batalia (level 8): the heavy gunship, the doors that rise and the big gates that a bolt crank turns, the mines on the
   grind rail, the fires, the commando, the deserter and the plumber who talk to the hero, the hints of the level, and
   some moving surfaces. See docs/game/batalia.md. */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "structs/hero.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/scoutbot_and_paratrooper.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "asm_functions/level_08.h"
#include "data/level_08.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "structs/small_records.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "game/system/memcard.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/l08_batalia/cannon_gunship_bolt_thief.h"
#include "overlays/l08_batalia/offset_effects.h"
#include "overlays/l08_batalia/bomb_and_scoutbot.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/joint_turn.h"
#include "structs/moby_anim.h"
#include "structs/path.h"
#include "structs/point_light.h"
#include "structs/usage_stats.h"
#include "structs/world_quad.h"
#include "enums/game_mode.h"
#include "enums/level.h"
#include "pvars/batalia.h"
#include "enums/help_record.h"

extern Hero g_hero NOT_SDA;

extern s32 heavy_gunship_updates_disabled_gp SDATA(heavy_gunship_updates_disabled_gp);
extern f32 heavy_gunship_path_speed_gp SDATA(heavy_gunship_path_speed_gp);
#define HEAVY_GUNSHIP_SPEED heavy_gunship_path_speed_gp
#define PATROL_ROCKET_FRAMES scale_frames(random_float_between(300.0f, 600.0f))
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern s32 g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern u8 saved_mission_state[];
extern LevelPath *batalia_paths[];
extern struct Moby *batalia_mobys_r __asm__("D_L08_00160058") MACRO_ADDR;

extern s32 voice_is_playing_r(struct Moby *, s32) __asm__("func_L00_0028EB98");
extern s32 Moby_PlaySound_r(s32, s32, struct Moby *) __asm__("func_0022ED80");

extern s32 truncate_float_to_s32_r(f32) __asm__("func_001FA898");

extern s32 fast_dec_timer_r(s32 *) __asm__("func_001F9908");

extern void MobySpringTurn_r(struct Moby *, f32, f32 *, f32, f32, f32) __asm__("func_L00_002592B0");

/* Update of the heavy gunship. It patrols the city and fires rockets that turn to a random way, until the cannon calls
   it to attack; then it flies round the cannon and fires at it. The small ones do the same (small_gunship_update,
   cannon_gunship_bolt_thief.c).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l08/gameplay/entities/002e9b70.c, FUN_L08_002e9b70. */
void heavy_gunship_update(Moby *moby) {
    HeavyGunshipVars *vars = (HeavyGunshipVars *)moby->pvars;
    PathWalk *route;
    Moby *cannon;
    Moby *rocket;
    Moby *rocket_ahead;
    BataliaCannonVars *cannon_vars;
    Vec4 point;
    Vec4 step;
    Vec4 muzzle;
    Vec4 velocity;
    s32 to;
    s32 next;
    s32 after;
    s32 i;
    s32 slot;
    f32 distance;
    f32 heading;
    f32 next_heading;
    f32 turn;
    f32 pitch;
    f32 yaw;

    if (heavy_gunship_updates_disabled_gp != 0) {
        return;
    }
    if (!voice_is_playing_r(moby, vars->sound)) {
        vars->sound = Moby_PlaySound_r(3, 4, moby);
    }
    switch (moby->state) {
        case SHIP_STARTS:
            if (saved_mission_state[moby->mission + g_current_level_index_r * 16] == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            vars->attack.walk.path = batalia_paths[vars->attack.walk.path_number];
            vars->patrol.walk.path = batalia_paths[vars->patrol.walk.path_number];
            vars->fire_timer = truncate_float_to_s32_r(PATROL_ROCKET_FRAMES);
            moby->flags |= MOBY_TAKES_HITS;
            qcopy(&moby->pos, &vars->patrol.walk.path->points[0]);
            spawn_heavy_gunship_parts(moby);
            moby->state = SHIP_PATROLS;
            moby->rot.z = fast_atan2(vars->patrol.walk.path->points[1].x - moby->pos.x,
                                     vars->patrol.walk.path->points[1].y - moby->pos.y);
            break;
        case SHIP_ATTACKS:
            to = (vars->attack.walk.point + vars->attack.walk.path->count + vars->attack.walk.state) %
                 vars->attack.walk.path->count;
            cannon = &batalia_mobys_r[vars->cannon];
            MobySpringTurn_r(moby,
                             fast_atan2(vars->attack.walk.path->points[to].x - moby->pos.x,
                                        vars->attack.walk.path->points[to].y - moby->pos.y),
                             &vars->turn_velocity, 0.004f, 0.3f, 0.02f);
            qcopy(&point, &vars->attack.walk.path->points[to]);
            if (fast_vec_dist(&moby->pos, &point) < 0.5f) {
                vars->attack.walk.point = to;
            }
            FastVecSub(&step, &point, &moby->pos);
            if (FastVecLength(&step) > HEAVY_GUNSHIP_SPEED * g_frame_time_r) {
                vec_scale_to_length(&step, &step, HEAVY_GUNSHIP_SPEED * g_frame_time_r);
            }
            FastVecAdd(&moby->pos, &moby->pos, &step);
            process_heavy_gunship_part_hits(moby);
            update_heavy_gunship_parts(moby);
            if (moby->command == 0) {
                break;
            }
            moby->command = 0;
            moby_point_position(vars->parts[4].moby, 1, &muzzle);
            pitch = random_float_between(DEG(10), DEG(30));
            yaw = FastAddRots(fast_atan2(cannon->pos.x - moby->pos.x, cannon->pos.y - moby->pos.y), DEG(180));
            yaw = FastAddRots(yaw, random_float_between(-DEG(15), DEG(45)));
            if (yaw > 0.0f && yaw < 0.34f) {
                yaw = 0.34f;
            } else if (yaw <= 0.0f && yaw > -0.34f) {
                yaw = -0.34f;
            }
            vec_scale_to_length(&velocity, &step, (HEAVY_GUNSHIP_SPEED + HEAVY_GUNSHIP_SPEED) * g_frame_time_r);
            rocket = spawn_rocket_435_projectile(&muzzle, cannon, &velocity, pitch, yaw);
            rocket->scale = rocket->pclass->scale / 5.0f;
            cannon_vars = (BataliaCannonVars *)cannon->pvars;
            for (slot = 0; slot < CANNON_ROCKETS; slot++) {
                if (cannon_vars->rockets[slot] == 0) {
                    cannon_vars->rockets[slot] = rocket;
                    break;
                }
            }
            break;
        case SHIP_PATROLS:
            route = &vars->patrol.walk;
            next = (vars->patrol.walk.point + 1) % route->path->count;
            after = (vars->patrol.walk.point + 2) % route->path->count;
            heading = fast_atan2(route->path->points[next].x - route->path->points[vars->patrol.walk.point].x,
                                 route->path->points[next].y - route->path->points[vars->patrol.walk.point].y);
            next_heading = fast_atan2(route->path->points[after].x - route->path->points[next].x,
                                      route->path->points[after].y - route->path->points[next].y);
            turn = FastSubRots(heading, next_heading);
            distance = fast_vec_dist(&moby->pos, &route->path->points[next]);
            distance /= fast_vec_dist(&route->path->points[vars->patrol.walk.point], &route->path->points[next]);
            moby->rot.z = FastAddRots(turn * distance, next_heading);
            qcopy(&point, &route->path->points[next]);
            if (fast_vec_dist(&moby->pos, &point) < 0.5f) {
                vars->patrol.walk.point = next;
            }
            FastVecSub(&step, &point, &moby->pos);
            if (FastVecLength(&step) > HEAVY_GUNSHIP_SPEED * g_frame_time_r) {
                vec_scale_to_length(&step, &step, HEAVY_GUNSHIP_SPEED * g_frame_time_r);
            }
            FastVecAdd(&moby->pos, &moby->pos, &step);
            update_heavy_gunship_parts(moby);
            if (!fast_dec_timer_r(&vars->fire_timer)) {
                break;
            }
            vars->fire_timer = truncate_float_to_s32_r(PATROL_ROCKET_FRAMES);
            moby_point_position(vars->parts[4].moby, 1, &muzzle);
            pitch = random_float_between(-DEG(30), -DEG(15));
            yaw = random_angle_radians();
            vec_scale_to_length(&velocity, &step, (HEAVY_GUNSHIP_SPEED + HEAVY_GUNSHIP_SPEED) * g_frame_time_r);
            rocket_ahead = spawn_rocket_435_projectile(&muzzle, 0, &velocity, pitch, yaw);
            if (rocket_ahead != 0) {
                rocket_ahead->rot.z = vars->parts[4].moby->rot.z;
                rocket_ahead->state = ROCKET_FLIES_ON;
                rocket_ahead->rot.y = 0.0f;
            }
            break;
        case SHIP_GOES_TO_ATTACK: {
            LevelPath *path;

            moby->state = SHIP_ATTACKS;
            path = vars->attack.walk.path;
            qcopy(&moby->pos, &path->points[0]);
            moby->rot.z = fast_atan2(path->points[1].x - moby->pos.x, path->points[1].y - moby->pos.y);
            update_heavy_gunship_parts(moby);
            break;
        }
        case SHIP_EXPLODES:
            for (i = 1; i < 17; i++) {
                Moby *part = vars->parts[i].moby;
                if (part != 0) {
                    Vec4 *drift = (Vec4 *)part->pvars;
                    spawn_small_explosion(moby, &part->pos, -1, 3.0f, 13.0f);
                    FastVecSub(drift, &part->pos, &moby->pos);
                    vec_scale_to_length(drift, drift, g_frame_time_r * 5.0f);
                    part->state = SHIP_PART_FALLS;
                    vars->parts[i].moby = 0;
                }
            }
            spawn_small_explosion(moby, &moby->pos, -1, 5.0f, 13.0f);
            DeleteMoby(moby);
            break;
    }
}

/* Entries of gSpecialItems that belong to Batalia */
enum BataliaSpecialItem {
    SPECIAL_COMMANDO_MET = 44, /* the first talk; also SPECIAL_ROCKET_HIT of the first rocket (bomb_and_scoutbot.c) */
    SPECIAL_TANK_WALL_DOWN = 46, /* see SPECIAL_TANK_WALL_DOWN in bomb_and_scoutbot.c */
    SPECIAL_GRIND_RAIL_DONE = 47,
    SPECIAL_GATE_OPEN = 48, /* to 52: one for each gate */
    SPECIAL_PAD_DOOR_OPEN = 53
};

/* A door that rises. The level gives the height and the driver. */
typedef struct LiftDoorVars {
    f32 top_z; /* 0x00 */
    f32 base_z; /* 0x04 where the level put it */
    s32 driver; /* 0x08 number of a bolt crank or a Trespasser pad in batalia_mobys, -1 none */
} LiftDoorVars;

/* Moby.state */
enum LiftDoorState { LIFT_DOOR_STARTS = 0, LIFT_DOOR_FOLLOWS = 1, LIFT_DOOR_OPENS = 2 };

#define GROUP_MOBY 0x7FFF
#define CLASS_FLYING_PIECE 588 /* the first of the pieces, see flying_piece_update */
#define FLYING_PIECE_CLASSES 11
#define CLASS_OTHER_PAD 575
#define PAD_SOLVED 4 /* Moby.state of a Trespasser pad: its puzzle is solved, and the hero is free again */

/* Update of a door that rises: with the float at the start of the vars of its bolt crank, or all the way once its
   Trespasser pad is solved. The one without either is the wall that a tank breaks (bomber_tank_update); on a later
   visit it is gone, with its pieces. The US and the first PAL version lack that.
   KEPT: addresses made as numbers. */
void lift_door_update(Moby *moby) {
    extern unsigned char special_items_base[];
    extern char ApproachValue_b[] __asm__("func_00214D28");
    LiftDoorVars *vars = (LiftDoorVars *)moby->pvars;
    Moby *driver;
    int number;
    unsigned char *special_items_2;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    extern unsigned short *batalia_moby_groups[];
    unsigned short *entry;
    int oclass;
    int member;
    unsigned char *special_items = VIA_BASE(gSpecialItems);

    if (special_items[SPECIAL_TANK_WALL_DOWN] != 0 && vars->driver < 0) {
        driver = (char *)&batalia_moby_groups[moby->group];
        entry = *(unsigned short **)driver;
        oclass = MOBY_CLASS_CRANK_LIFT_DOOR;
        if (entry == 0)
            return;
        for (;;) {
            Moby *piece;
            member = *entry & GROUP_MOBY;
            piece = (char *)batalia_mobys_r + (member << 8);
            if (piece->state < MOBY_GONE - 1 && piece != moby) {
                if ((unsigned short)(*(unsigned short *)&piece->oclass - CLASS_FLYING_PIECE) < FLYING_PIECE_CLASSES) {
                    DeleteMoby(piece);
                } else if (piece->oclass == oclass) {
                    DeleteMoby(piece);
                }
            }
            member = *(short *)entry;
            if (member < -1)
                break;
            entry++;
        }
        DeleteMoby(moby);
        return;
    }
#endif
    switch (moby->state) {
        case LIFT_DOOR_STARTS:
            vars->base_z = moby->pos.z;
            moby->state = LIFT_DOOR_FOLLOWS;
            break;
        case LIFT_DOOR_FOLLOWS: {
            extern short batalia_mobys;
            number = vars->driver;
            if (number < 0)
                break;
            driver = (char *)((number << 8) + *(int *)&batalia_mobys);
        }
            if (driver->oclass == MOBY_CLASS_TRESPASSER_PAD || driver->oclass == CLASS_OTHER_PAD) {
                if (driver->state != PAD_SOLVED)
                    break;
                special_items_2 = VIA_BASE(gSpecialItems);
                special_items_2[SPECIAL_PAD_DOOR_OPEN] = 1;
                Moby_PlaySound_r(0, 0, moby);
                moby->state = LIFT_DOOR_OPENS;
            } else {
                ((void (*)(char *, float, float))(void *)ApproachValue_b)(
                    (char *)moby + 24, (vars->top_z - vars->base_z) * *((float *)driver->pvars) + vars->base_z,
                    g_frame_time_r * 10.0f);
            }
            break;
        case LIFT_DOOR_OPENS:
            ((void (*)(char *, float, float))(void *)ApproachValue_b)((char *)moby + 24, vars->top_z,
                                                                      g_frame_time_r * 10.0f);
            break;
    }
}
/* A gate that turns round a point 30 below it. Each is made of two mobys that do the same. */
typedef struct SwingGateVars {
    s32 driver; /* 0x00 number of its bolt crank, whose vars start with how far it is turned, 0 to 1 */
    f32 open_deg; /* 0x04 degrees */
    f32 shut_deg; /* 0x08 */
    s32 number; /* 0x0C 0 to 4, for SPECIAL_GATE_OPEN */
    Vec4 home; /* 0x10 the point it turns round */
    s32 voice; /* 0x20 its sound, -1 none */
} SwingGateVars;

/* Moby.state */
enum SwingGateState { GATE_STARTS = 0, GATE_TURNS = 1, GATE_IS_OPEN = 2 };

#define GATE_RADIUS 30.0f
#define CLASS_GATE MOBY_CLASS_CRANK_GATE_468 /* the one of the two that makes the sound */
#define VOICE(number) ((VoicePoolRow *)(voice_pool + (number) * 112))
extern int batalia_game_mode MACRO_ADDR;
extern char voice_pool[];
extern u8 gSpecialItems[];

/* Update of a gate: turns it as far as its bolt crank is turned. Its sound fades in for a second while it
   moves, and out when it stops, to a quarter; then it ends.
   Once it is all the way open, the half with the sound stays so; the other one still follows the crank.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002e9b70.c, FUN_L08_002ea4c0. */
void crank_gate_update(Moby *moby) {
    SwingGateVars *vars = (SwingGateVars *)moby->pvars;
    f32 part = *(f32 *)batalia_mobys_r[vars->driver].pvars;
    Vec4 matrix[4];
    Vec4 arm;
    f32 yaw;

    arm.q = 0;
    arm.f[2] = GATE_RADIUS;
    if (batalia_game_mode == GAME_MODE_CUTSCENE) {
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
    } else {
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
    }
    if (moby->state == GATE_STARTS) {
        moby->state = GATE_TURNS;
        qcopy(&vars->home, &moby->pos);
        return;
    }
    if (moby->state != GATE_TURNS)
        return;
    yaw = FastSubRots(vars->open_deg * DEG_TO_RAD, vars->shut_deg * DEG_TO_RAD);
    yaw = FastAddRots(yaw * part, vars->shut_deg * DEG_TO_RAD);
    if (FastDiffRots(moby->rot.y, yaw) != 0.0f) {
        moby->rot.y = yaw;
        if (moby->oclass == CLASS_GATE) {
            if (!voice_is_playing(moby, vars->voice)) {
                vars->voice = Moby_PlaySound(0, 4, moby);
                Sound_SetVolume(vars->voice, 1);
            } else if (VOICE(vars->voice)->volume < 1024) {
                Sound_SetVolume(vars->voice, VOICE(vars->voice)->volume + 1024 / scale_ticks(60));
            }
        }
    } else if (moby->oclass == CLASS_GATE && voice_is_playing(moby, vars->voice)) {
        if (VOICE(vars->voice)->volume < 256) {
            Sound_StopSlot(vars->voice);
            vars->voice = -1;
        } else {
            Sound_SetVolume(vars->voice, VOICE(vars->voice)->volume - 1024 / scale_ticks(60));
        }
    }
    euler_to_matrix(matrix, &moby->rot);
    transform_vector(&arm, &arm, matrix);
    FastVecAdd(&moby->pos, &vars->home, &arm);
    if (part == 1.0f && moby->oclass == CLASS_GATE) {
        gSpecialItems[vars->number + SPECIAL_GATE_OPEN] = 1;
        moby->state = GATE_IS_OPEN;
        Moby_PlaySound(1, 0, moby);
        if (moby->oclass == CLASS_GATE && voice_is_playing(moby, vars->voice))
            Sound_StopSlot(vars->voice);
    }
}

extern int batalia_moving_surface_unscaled_fixed_alpha SDATA(batalia_moving_surface_unscaled_fixed_alpha);
extern int batalia_moving_surface_mesh11_first_pass_fixed_alpha
    SDATA(batalia_moving_surface_mesh11_first_pass_fixed_alpha);
extern int batalia_moving_surface_mesh8_fixed_alpha SDATA(batalia_moving_surface_mesh8_fixed_alpha);
extern int batalia_moving_surface_subtractive_base_fixed_alpha MACRO_ADDR;
extern int batalia_moving_surface_additive_base_fixed_alpha MACRO_ADDR;
extern int batalia_moving_surface_mesh11_second_pass_fixed_alpha MACRO_ADDR;
extern int batalia_moving_surface_fade_alpha MACRO_ADDR;
/* Two passes of these surfaces get weaker in this range from the camera. Farther away a part of the textures stands
   still. */
#define MESH_FADE_START 20.0f
#define MESH_FADE_END 84.0f

/* Two factors for one GS_REG_ALPHA: the strength `base` of a pass (128 is full), made weaker by `fade` (255: not) */
#define FADED(base, fade) (long)(((base) * *(unsigned char *)&(fade)) >> 8)

/* Draw callback of the first moving surface: three models over each other, in six passes. Each pass has one of the
   textures 58 to 61, which slides over it, and is mixed with, added to or taken from the picture.
   The other one is below; Pokitaru has the same code (layered_render_batches.c). */
void draw_moving_surface(void) {
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    queue_strip_vu_state();
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(58));
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_moving_surface_unscaled_fixed_alpha << 32 | GS_BLEND_MIX);
    draw_scrolled_mesh_batch(0);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(59));
    VU1_addGSregister(GS_REG_ALPHA,
                      FADED(batalia_moving_surface_subtractive_base_fixed_alpha, batalia_moving_surface_fade_alpha)
                              << 32 |
                          GS_BLEND_SUBTRACT_FIXED);
    draw_scrolled_mesh_batch(1);
    VU1_addGSregister(GS_REG_ALPHA,
                      FADED(batalia_moving_surface_additive_base_fixed_alpha, batalia_moving_surface_fade_alpha) << 32 |
                          GS_BLEND_ADD_FIXED);
    draw_scrolled_mesh_batch(2);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(60));
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_moving_surface_mesh11_first_pass_fixed_alpha << 32 | GS_BLEND_ADD);
    draw_eleven_entry_scrolled_texture_batch(0);
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_moving_surface_mesh11_second_pass_fixed_alpha << 32 | GS_BLEND_ADD);
    draw_eleven_entry_scrolled_texture_batch(1);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(61));
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_moving_surface_mesh8_fixed_alpha << 32 | GS_BLEND_ADD);
    draw_eight_entry_scrolled_texture_batch(0);
}

extern int truncate_float_to_s32_v(float) __asm__("func_001FA898");

extern void draw_moving_surface(void);

/* Each moving surface has its own functions to slide the textures of its meshes. They differ only in the numbers they
   work on, so the project gives them the symbols of advance_scroll_offsets and advance_scroll_entry. Those names are
   used here for the first three layers and the mesh of 11 parts of the first surface. */
#define advance_mesh8_scroll advance_scroll_entry /* batalia_mesh8_scroll_offset */
#define advance_second_mesh8_scroll advance_scroll_offsets /* batalia_textured_mesh8_scroll_offset */
#define advance_second_mesh6_scroll advance_scroll_entry /* batalia_textured_mesh6_scroll_offset */
#define advance_second_mesh2_scroll advance_scroll_entry /* batalia_textured_mesh2_scroll_offset */

extern IntPair batalia_uv_scroll[];
extern IntPair batalia_moving_surface_sine_phase_pair[] MACRO_ADDR;
extern float batalia_mesh11_scroll_offset_y[] MACRO_ADDR;
extern IntPair batalia_mesh11_scroll_offset[] MACRO_ADDR;

extern IntPair batalia_mesh8_scroll_offset[] MACRO_ADDR;
extern float batalia_moving_surface_center_y MACRO_ADDR;
extern float batalia_moving_surface_center_z MACRO_ADDR;
extern float batalia_moving_surface_culling_radius MACRO_ADDR;
extern char batalia_camera_pos[];
extern int batalia_moving_surface_sine_output_pair[];
extern int batalia_moving_surface_rgba_tables_initialized SDATA(batalia_moving_surface_rgba_tables_initialized);
extern float batalia_moving_surface_center_x SDATA(batalia_moving_surface_center_x);

/* Moby.state of the two moving surfaces */
enum MovingSurfaceState { SURFACE_STARTS = 0, SURFACE_MOVES = 1 };

/* Update of the first moving surface. Darkens the colours of its models once, then moves the textures of all passes and
   works out how strong they are from here. The place and the model are fixed; the moby only runs it.
   KEPT: resets inside the first loop that belong after it, with an index of 0. */
void moving_surface_update(Moby *moby) {
    int i;
    float sphere[4];
    float to_camera[4];
    float distance;

    switch (moby->state) {
        case SURFACE_STARTS:
            if (batalia_moving_surface_rgba_tables_initialized == 0) {
                scale_rgba_tables(scrolled_mesh_batch_colour_tables, 13, scrolled_mesh_batch_vertex_counts, 0.5f, 0.5f,
                                  0.65f, 0.5f, 1);
                scale_rgba_tables(pair_offset_batch_colour_tables, 8, pair_offset_batch_vertex_counts, 0.5f, 0.5f, 0.5f,
                                  1.0f, 1);
                scale_rgba_tables(eleven_entry_batch_colour_tables, 11, eleven_entry_batch_vertex_counts, 0.25f, 0.25f,
                                  0.25f, 1.0f, 1);
                batalia_moving_surface_rgba_tables_initialized = 1;
            }
            moby->state = SURFACE_MOVES;
            for (i = 0; i < 3; i++) {
                batalia_uv_scroll[i].a = 0;
                batalia_uv_scroll[i].b = 0;
                batalia_moving_surface_sine_phase_pair[0].a = 0;
                batalia_moving_surface_sine_phase_pair[0].b = 0;
            }
            for (i = 0; i < 2; i++) {
                batalia_mesh11_scroll_offset[i].a = 0;
                batalia_mesh11_scroll_offset_y[i * 2] = i * 0.4f;
            }
            for (i = 0; i < 1; i++) {
                batalia_mesh8_scroll_offset[i].a = 0;
                *(float *)&batalia_mesh8_scroll_offset[i].b = i * 0.4f;
            }
            break;
        case SURFACE_MOVES:
            sphere[0] = batalia_moving_surface_center_x;
            sphere[1] = batalia_moving_surface_center_y;
            sphere[2] = batalia_moving_surface_center_z;
            sphere[3] = batalia_moving_surface_culling_radius;
            if (FastBSphereCheck((char *)sphere, 1000.0f) >= 0) {
                to_camera[0] = batalia_moving_surface_center_x;
                to_camera[1] = batalia_moving_surface_center_y;
                to_camera[2] = batalia_moving_surface_center_z;
                to_camera[3] = 1.0f;
                FastVecSub(to_camera, batalia_camera_pos, to_camera);
                distance = FastVecLength(to_camera);
                if (distance <= MESH_FADE_END) {
                    advance_scroll_offsets(0);
                    advance_wrapped_sine_pair(batalia_moving_surface_sine_output_pair, 0.52f, 0.62f, 0.06f,
                                              batalia_moving_surface_sine_phase_pair);
                    advance_scroll_offsets(2);
                    if (distance < MESH_FADE_START) {
                        *(unsigned char *)&batalia_moving_surface_fade_alpha = 255;
                    } else if (distance < MESH_FADE_END) {
                        *(char *)&batalia_moving_surface_fade_alpha =
                            truncate_float_to_s32_v((1.0f - (distance - MESH_FADE_START) * (1.0f / 64.0f)) * 255.0f);
                    } else {
                        *(char *)&batalia_moving_surface_fade_alpha = 0;
                    }
                }
                advance_mesh8_scroll(0);
                advance_scroll_entry(0);
                advance_scroll_entry(1);
                AddDrawCallback(draw_moving_surface, moby);
            }
            break;
    }
}
extern f32 g_frame_time MACRO_ADDR;

extern char hero_pos[];
extern f32 batalia_zero_vec[] MACRO_ADDR;

extern void MobySpringTurn_v(Moby *, f32, f32 *, f32, f32, f32) __asm__("func_L00_002592B0");

extern f32 landmine_spin_rate_degrees_gp SDATA(landmine_spin_rate_degrees_gp);

/* Vars of a mine */
typedef struct LandmineVars {
    PathWalk route; /* 0x00 path_number -1: none */
    s32 state; /* 0x20 */
    u8 pad24[16];
    f32 turn_velocity; /* 0x34 */
} LandmineVars;

/* Moby.state. In the level all 25 stay in MINE_WAITS; nothing found sets MINE_MOVES. */
enum LandmineState { MINE_STARTS = 0, MINE_WAITS = 1, MINE_MOVES = 2, MINE_FADES = 3 };

#define MINE_HEIGHT 0.4f /* above the place in the level */

/* Fields of g_hero, read from hero_pos for the same code */
#define HERO_STATE (*(s32 *)(hero_pos + 8196)) /* state.current */
#define HERO_HIT_MOBY (*(Moby **)(hero_pos + 444)) /* coll_hit_moby */

/* Update of a mine. It explodes when the hero runs into it, falls against it on a grind rail, or hits it; only the last
   does no harm to them. One that moves follows a path and fades out at its end, or explodes there with the hero near.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002e9b70.c, FUN_L08_002f44c0. */
void landmine_update(Moby *moby) {
    LandmineVars *vars = (LandmineVars *)moby->pvars;
    Vec4 point;
    Vec4 step;
    Vec4 velocity;
    f32 height;
    s32 to;
    f32 distance;

    switch (moby->state) {
        case MINE_STARTS: {
            height = moby->pos.z;
            moby->state = MINE_WAITS;
            moby->pos.z = height + MINE_HEIGHT;
            return;
        }
        case MINE_WAITS: {
            s32 hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
            distance = vec_distance_xy(&moby->pos, hero_pos);
            if ((distance < 2.0f && HERO_STATE == HERO_STATE_GRIND_HURT) || HERO_HIT_MOBY == moby) {
                Moby_PlaySound(0, 0, moby);
                spawn_explosion(moby, batalia_zero_vec, &moby->pos, 3.0f, 1.0f, 10, 20, 60, 3.0f, 5.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, 1, -1, 0);
                DeleteMoby(moby);
                return;
            }
            if (hit != 0) {
                Moby_PlaySound(0, 0, moby);
                spawn_explosion(moby, batalia_zero_vec, &moby->pos, 0.0f, 0.0f, 10, 20, 60, 1.0f, 3.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, 1, -1, 0);
                DeleteMoby(moby);
            }
            return;
        }
        case MINE_MOVES: {
            moby->pos.z -= MINE_HEIGHT;
            if (vars->route.path_number == -1 || vars->route.path->count == 0) {
                DeleteMoby(moby);
                return;
            }
            moby->rot.y = FastAddRots(moby->rot.y, (landmine_spin_rate_degrees_gp)*DEG_TO_RAD * g_frame_time);
            distance = vec_distance_xy(&moby->pos, hero_pos);
            if (distance < 2.0f && HERO_STATE == HERO_STATE_GRIND_HURT) {
                clear_vector(&velocity);
                spawn_explosion(moby, &velocity, &moby->pos, 0.0f, 0.0f, 10, 20, 60, 3.0f, 5.0f, 9.0f, 1.0f, -1, 15.0f,
                                1, 1, -1, 0);
                DeleteMoby(moby);
                return;
            }
            to = (vars->route.point + vars->route.path->count + vars->route.state) % vars->route.path->count;
            MobySpringTurn_v(
                moby,
                fast_atan2(vars->route.path->points[to].x - moby->pos.x, vars->route.path->points[to].y - moby->pos.y),
                &vars->turn_velocity, 0.01f, 0.3f, 0.1f);
            qcopy(&point, &vars->route.path->points[to]);
            if (to != 0) {
                FastVecSub(&step, &point, &moby->pos);
                vec_scale_to_length(&step, &step, g_frame_time * 3.0f);
                FastVecAdd(&moby->pos, &moby->pos, &step);
            } else {
                distance = vec_distance_xy(&moby->pos, hero_pos);
                if (distance < 24.0f) {
                    clear_vector(&velocity);
                    spawn_explosion(moby, &velocity, &moby->pos, 0.0f, 0.0f, 10, 20, 60, 3.0f, 5.0f, 9.0f, 1.0f, -1,
                                    15.0f, 1, 1, -1, 0);
                    Moby_PlaySound(0, 0, moby);
                    DeleteMoby(moby);
                    return;
                }
                moby->state = MINE_FADES;
            }
            if (fast_vec_dist(&moby->pos, &point) < 0.1f) {
                vars->route.point = to;
            }
            moby->pos.z += MINE_HEIGHT;
            return;
        }
        case MINE_FADES: {
            Vec4 alpha;
            alpha.f[0] = (f32)moby->alpha;
            ApproachValue(&alpha, 0.0f, 128.0f / (f32)scale_ticks(30));
            moby->alpha = (u8)(s32)alpha.f[0];
            if (moby->alpha == 0)
                DeleteMoby(moby);
        }
    }
}
extern int truncate_float_to_s32_v(float) __asm__("func_001FA898");

typedef float VecA[4] __attribute__((aligned(16)));

/* FireVars.flags */
enum FireFlag {
    FIRE_LEVEL_TEXTURE = 1, /* `texture` is an effect texture as it is, else it is 40 less */
    FIRE_MAKES_PARTICLES = 2, /* set and cleared again in each frame that it is seen */
    FIRE_HAS_LIGHT = 4
};

/* Vars of a fire: a sheet that stands on the ground, with its upper edge in an arc and all of it in motion. Rows go
   from the top down, columns across. Angles are in radians, a speed is for one frame of
   batalia_rendered_frame_count. */
typedef struct FireVars {
    f32 width, height; /* 0x00 */
    u8 columns, rows; /* 0x08 */
    u16 flags;
    u8 texture; /* 0x0C the first of `frames` */
    u8 frames; /* 0: only one */
    u8 frame_ticks; /* of each texture, less one */
    u8 texture_now;
    u8 red, blue, green, alpha; /* 0x10 */
    f32 speed_top, speed_base; /* 0x14 of the motion */
    f32 sway_top, rise_top, sway_base, rise_base; /* 0x1C how far it moves, across and up */
    f32 sway_across, rise_down, sway_down, rise_across; /* 0x2C how far the wave turns from one edge to the other */
    u8 blend[4]; /* 0x3C the four parts of GS_REG_ALPHA */
    f32 u_speed, u_swing, u_swing_speed; /* 0x40 of the texture */
    f32 v_speed, v_swing, v_swing_speed; /* 0x4C */
    f32 gust, gust_speed; /* 0x58 */
    f32 sway_phase_top, rise_phase_top, sway_phase_base, rise_phase_base; /* 0x60 */
    f32 texture_width, texture_height; /* 0x70 1: it fills the sheet once */
    f32 depth_across, depth_down; /* 0x78 how far it bends out of its plane */
    f32 left_top, right_top; /* 0x80 how high the two upper corners are at rest; the arc is above them */
    f32 noise_range, noise_speed; /* 0x88 */
    f32 noise[8], noise_goal[8]; /* 0x90 values round a ring, each on its way to a goal */
    f32 noise_across, noise_down, noise_all; /* 0xD0 how much the noise turns the wave */
    f32 spark_speed, spark_rise, spark_size_min, spark_size_max; /* 0xDC */
    u8 spark_red, spark_green, spark_blue, spark_alpha; /* 0xEC */
    s16 spark_life; /* 0xF0 ticks */
    u8 spark_count, spark_ticks; /* 0xF2 so many each time, and the ticks between */
    f32 spark_width; /* 0xF4 1: from the whole width */
    s32 spark_timer; /* 0xF8 */
    f32 spark_base, spark_arc; /* 0xFC how high they start, and how much higher in the middle */
    f32 smoke_speed, smoke_rise, smoke_size_min, smoke_size_max; /* 0x104 */
    u8 smoke_colour[4], smoke_colour_end[4]; /* 0x114 red, green, blue, alpha */
    s16 smoke_life_min, smoke_life_max; /* 0x11C */
    u8 smoke_count, smoke_ticks; /* 0x120 */
    s16 smoke_timer;
    f32 smoke_width; /* 0x124 */
    f32 smoke_arc_speed; /* 0x128 0 to 1: how much slower it is away from the middle */
    f32 smoke_base, smoke_arc; /* 0x12C */
    u8 light_red, light_green, light_blue; /* 0x134 percent */
    u8 light_radius;
    u8 light_falloff; /* 0x138 percent; it ends in the word of PointLight that nothing uses */
    u8 light_range_x, light_range_y; /* how far it wanders over the sheet */
    s8 light; /* 0x13B its slot in batalia_point_lights, -1 none */
    f32 light_speed; /* 0x13C */
    VecA light_goal; /* 0x140 */
    f32 fade_range; /* 0x150 it fades over this distance before the draw distance */
    f32 strength; /* 0x154 1, or less when it fades */
    f32 fade_sides, fade_top; /* 0x158 0 to 1: how clear the edges are */
} FireVars;
typedef char fire_vars_size[(sizeof(FireVars) == 0x160) ? 1 : -1];

/* The noise of a fire at x, which goes 0 to 1 round the ring: between the two values next to it. */
float get_fire_noise(float x, FireVars *data) {
    float place = x * 8.0f;
    int index = truncate_float_to_s32_v(place);
    float part = place - IntToFloat(index);
    char *noise;
    int next;
    index = index % 8;
    next = index + 1;
    next = next % 8;
    noise = (char *)data->noise;
    /* KEPT: the minus signs */
    return *(float *)(noise - (-(index * 4))) * (1.0f - part) + *(float *)(noise - (-(next * 4))) * part;
}
extern int batalia_rendered_frame_count MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern PointLight batalia_point_lights[];

extern int truncate_float_to_s32(float);

extern float get_fire_noise(float, FireVars *);

#define POINT(row, column) ((VecA *)(points + (row) * row_bytes) + (column))
/* In pos.w of a point, until its colour is made: 1 where the fire is full, more where it is clear */
#define CLEARNESS(row, column) (*(float *)(points + ((row) * row_bytes + (column) * sizeof(VecA)) + 12))
#define FIRE_COLOUR(row, column)                                                                                \
    ((alpha / truncate_float_to_s32(CLEARNESS(row, column))) << 24) | (data->blue << 16) | (data->green << 8) | \
        data->red

/* Draw callback of a fire: works out where every point of the sheet is now and draws it as quads. Then it makes sparks
   and smoke along the upper edge, and moves the light about.
   KEPT: tests that are never true, and names that are declared again, for the same registers and stack. */
void draw_fire(Moby *moby) {
    VecA corner[4], step, side_step[2], side[2], point, edge, normal;
    float matrix[16];
    WorldQuad quad;
    VecA scratch[5];
    float fraction;
    FireVars *data;
    if (!moby || !(data = (FireVars *)moby->pvars))
        return;
    if (scratch == 0 && data == 0)
        data->texture_now = 0;
    {
        int row_bytes = (data->columns + 1) * sizeof(VecA);
        VecA grid[data->rows + 1][data->columns + 1];
        unsigned char *points = (unsigned char *)grid;
        float inv_x = 1.0f / IntToFloat(data->columns);
        float inv_y = 1.0f / IntToFloat(data->rows);
        float u[data->columns + 1], v[data->rows + 1];
        float speed, speed_step, sway, sway_step, rise, rise_step;
        float sway_phase, rise_phase, sway_phase_step, rise_phase_step, time, left_height, right_height, bias;
        int alpha, frame;
        float row_noise;
        int remaining;
        int i, j;
        float *goal, *noise;
        int index;
        float place;
        float half, across_max, across, size;
        short life;
        int red, green, blue, spark_alpha;
        int colour, colour_end;
        float half_width, smoke_size;
        int smoke_life;
        float smoke_across, arc;
        PointLight *light;
        float light_x, light_y;
        if (!data)
            qzero(&moby->rot);
        goal = data->noise_goal;
        noise = data->noise;
        time = IntToFloat(batalia_rendered_frame_count);
        for (remaining = 0; remaining < 8; goal++, remaining++, noise++) {
            if (*noise < *goal) {
                *noise += data->noise_range * data->noise_speed;
                if (!(*goal <= *noise))
                    continue;
            } else {
                *noise -= data->noise_range * data->noise_speed;
                if (!(*noise <= *goal))
                    continue;
            }
            *goal = random_float_between(1.0f - data->noise_range, 1.0f);
        }
        alpha = truncate_float_to_s32(data->strength * IntToFloat(data->alpha) * IntToFloat(moby->alpha) * 0.0078125f) &
                0xFF;
        if (data->frames) {
            frame = batalia_rendered_frame_count / (data->frame_ticks + 1);
            data->texture_now = data->texture + frame % data->frames;
        } else
            data->texture_now = data->texture;
        if (data->flags & FIRE_LEVEL_TEXTURE)
            quad.tex0 = GetEffectTex(data->texture_now);
        else
            quad.tex0 = GetEffectTex(data->texture_now + 40);
        quad.clamp = GS_CLAMP_REPEAT;
        quad.tex1 = GS_TEX1_SMOOTH;
        quad.alpha = (long)data->blend[0] | ((long)data->blend[1] << 2) | ((long)data->blend[2] << 4) |
                     ((long)data->blend[3] << 6) | ((long)data->alpha << 32);
        quad.color[3] = quad.color[2] = quad.color[1] = quad.color[0] =
            (data->alpha << 24) | (data->blue << 16) | (data->green << 8) | data->red;
        qzero(&corner[0]);
        qzero(&corner[1]);
        qzero(&corner[2]);
        qzero(&corner[3]);
        {
            float half_width = data->width * 0.5f;
            corner[1][0] = corner[3][0] = half_width;
            corner[0][0] = corner[2][0] = -half_width;
        }
        corner[0][2] = data->left_top + 0.01f;
        corner[1][2] = data->right_top + 0.01f;
        euler_to_matrix(matrix, &moby->rot);
        transform_vector(&corner[0], &corner[0], matrix);
        transform_vector(&corner[1], &corner[1], matrix);
        transform_vector(&corner[2], &corner[2], matrix);
        transform_vector(&corner[3], &corner[3], matrix);
        FastVecSub(&side_step[0], &corner[2], &corner[0]);
        FastVecScale(&side_step[0], &side_step[0], inv_y);
        FastVecSub(&side_step[1], &corner[3], &corner[1]);
        FastVecScale(&side_step[1], &side_step[1], inv_y);
        speed_step = (data->speed_base - data->speed_top) * inv_y;
        sway_step = (data->sway_base - data->sway_top) * inv_y;
        rise_step = (data->rise_base - data->rise_top) * inv_y;
        sway_phase_step = (data->sway_phase_base - data->sway_phase_top) * inv_x;
        rise_phase_step = (data->rise_phase_base - data->rise_phase_top) * inv_y;
        left_height = data->height - data->left_top;
        right_height = data->height - data->right_top;
        FastVecSub(&edge, &corner[1], &corner[0]);
        FastVecCross(&normal, &edge, &side_step[0]);
        vec_scale_to_length(&normal, &normal, 1.0f);
        qcopy(&side[0], &corner[0]);
        qcopy(&side[1], &corner[1]);
        bias = data->noise[0];
        speed = data->speed_top;
        sway = data->sway_top;
        rise = data->rise_top;
        sway_phase = data->sway_phase_top;
        rise_phase = data->rise_phase_top;
        {
            float y, x, half_turn, wave, noise, sway_angle, rise_angle, arc, arc_height, down, across_arc, depth_wave0,
                depth_wave1;
            float sway_wave, rise_wave, depth, strength, gust_wave, turn_across, turn_down;
            int j;
            int i;
            for (i = 0; i <= data->rows; speed += speed_step, sway += sway_step, rise += rise_step,
                sway_phase += sway_phase_step, rise_phase += rise_phase_step, i++) {
                y = IntToFloat(i) / IntToFloat(data->rows);
                qcopy_nc(&point, &side[0]);
                j = 0;
                FastVecSub(&step, &side[1], &side[0]);
                FastVecScale(&step, &step, inv_x);
                row_noise = ((float (*)(FireVars *, float))get_fire_noise)(data, y);
                for (; j <= data->columns; j++) {
                    x = IntToFloat(j) / IntToFloat(data->columns);
                    gust_wave = FastSin(normalize_angle(data->gust_speed * time));
                    wave = time * speed + data->gust * gust_wave;
                    noise = get_fire_noise(x, data);
                    /* BUG (assumed): x is 0 at the left side, so the two heights change places. */
                    arc_height = left_height * x + right_height * (1.0f - x);
                    half_turn = x * DEG(180);
                    wave += noise * data->noise_across + row_noise * data->noise_down + bias * data->noise_all;
                    sway_angle = normalize_angle(wave + sway_phase + data->sway_across * x + data->sway_down * y);
                    rise_angle = normalize_angle(wave + rise_phase + data->rise_down * y + data->rise_across * x);
                    arc = FastSin(half_turn);
                    arc = square_root(arc);
                    arc_height *= arc;
                    arc_height *= 1.0f - y;
                    sway_wave = FastCos(sway_angle);
                    vec_scale_to_length(&scratch[0], &step, sway * sway_wave * arc * noise);
                    rise_wave = FastSin(rise_angle);
                    vec_scale_to_length(&scratch[1], &side_step[0], rise * rise_wave * arc * noise);
                    down = FastSin(y * DEG(180));
                    across_arc = FastSin(half_turn);
                    turn_across = normalize_angle(wave + data->sway_across * x);
                    depth_wave0 = FastSin(turn_across);
                    turn_down = normalize_angle(wave + data->sway_down * y);
                    depth_wave1 = FastSin(turn_down);
                    depth = down * across_arc * (data->depth_across * depth_wave0 + data->depth_down * depth_wave1);
                    vec_scale_to_length(&scratch[3], &normal, depth);
                    vec_scale_to_length(&scratch[4], &side_step[0], arc_height);
                    FastVecAdd(&scratch[2], &scratch[0], &scratch[1]);
                    FastVecAdd(&scratch[2], &scratch[2], &scratch[3]);
                    FastVecSub(&scratch[2], &scratch[2], &scratch[4]);
                    FastVecAdd(POINT(i, j), &point, &scratch[2]);
                    strength = (1.0f - data->fade_sides + data->fade_sides * arc * arc * arc) *
                               (1.0f - data->fade_top + data->fade_top * y);
                    CLEARNESS(i, j) = 1.0f / strength;
                    FastVecAdd(&point, &point, &step);
                }
                FastVecAdd(&side[0], &side[0], &side_step[0]);
                FastVecAdd(&side[1], &side[1], &side_step[1]);
            }
        }
        {
            place = split_float_fraction(
                &fraction, time * data->u_speed + data->u_swing * FastSin(normalize_angle(time * data->u_swing_speed)));
            for (index = 0; index <= data->columns; index++) {
                u[index] = place;
                place += inv_x / data->texture_width;
            }
            place = split_float_fraction(
                &fraction, time * data->v_speed + data->v_swing * FastSin(normalize_angle(time * data->v_swing_speed)));
            for (index = 0; index <= data->rows; index++) {
                v[index] = place;
                place += inv_y / data->texture_height;
            }
        }
        {
            int i;
            for (i = 0; i < data->rows; i++) {
                int j;
                for (j = 0; j < data->columns; j++) {
                    int k = j + 1;
                    quad.uv[0][0] = u[j];
                    quad.uv[0][1] = v[i];
                    quad.uv[1][0] = u[k];
                    quad.uv[1][1] = v[i];
                    quad.uv[2][0] = u[j];
                    quad.uv[2][1] = v[i + 1];
                    quad.uv[3][0] = u[k];
                    quad.uv[3][1] = v[i + 1];
                    FastVecAdd(&quad.corner[0], POINT(i, j), &moby->pos);
                    FastVecAdd(&quad.corner[1], POINT(i, j + 1), &moby->pos);
                    FastVecAdd(&quad.corner[2], POINT(i + 1, j), &moby->pos);
                    FastVecAdd(&quad.corner[3], POINT(i + 1, j + 1), &moby->pos);
                    quad.color[0] = FIRE_COLOUR(i, j);
                    quad.color[1] = FIRE_COLOUR(i, k);
                    quad.color[2] = FIRE_COLOUR(i + 1, j);
                    quad.color[3] = FIRE_COLOUR(i + 1, k);
                    draw_world_quad(&quad, 0, 0);
                }
            }
        }
        if (data->flags & FIRE_MAKES_PARTICLES) {
            if (fast_dec_timer(&data->spark_timer)) {
                data->spark_timer = scale_ticks(data->spark_ticks);
                for (i = 0; i < data->spark_count; i++) {
                    half = data->width * 0.5f;
                    across_max = random_float_between(-1.0f, 1.0f) * data->spark_width;
                    across = random_float_between(0.0f, across_max);
                    vec_scale_to_length(
                        &scratch[2], &side_step[0],
                        -(data->spark_base + square_root(FastCos(across * DEG(180))) * data->spark_arc));
                    vec_scale_to_length(&scratch[1], &step, across * half);
                    FastVecAdd(&scratch[1], &scratch[1], &moby->pos);
                    FastVecAdd(&scratch[1], &scratch[1], &scratch[2]);
                    scratch[0][0] = random_float_between(-data->spark_speed, data->spark_speed) * frame_scale;
                    scratch[0][1] = random_float_between(-data->spark_speed, data->spark_speed) * frame_scale;
                    scratch[0][2] = random_float_between(0.0f, data->spark_rise) * frame_scale;
                    size = random_float_between(data->spark_size_min, data->spark_size_max);
                    life = scale_ticks(data->spark_life);
                    red = data->spark_red;
                    green = data->spark_green;
                    blue = data->spark_blue;
                    /* BUG: below 0 on the left half of the fire, so the alpha there is not meant. */
                    spark_alpha = truncate_float_to_s32(IntToFloat(data->spark_alpha) * across);
                    spawn_rising_cloud_particle(moby, size, &scratch[1], &scratch[0], life, red, green, blue,
                                                spark_alpha);
                }
            }
            if (FastDecTimer(&data->smoke_timer)) {
                data->smoke_timer = scale_ticks(data->smoke_ticks);
                for (i = 0; i < data->smoke_count; i++) {
                    float one = 1.0f;
                    colour = (data->smoke_colour[3] << 24) | (data->smoke_colour[2] << 16) |
                             (data->smoke_colour[1] << 8) | data->smoke_colour[0];
                    colour_end = (data->smoke_colour_end[3] << 24) | (data->smoke_colour_end[2] << 16) |
                                 (data->smoke_colour_end[1] << 8) | data->smoke_colour_end[0];
                    half_width = data->width * 0.5f;
                    smoke_size = random_float_between(data->smoke_size_min, data->smoke_size_max);
                    smoke_life = scale_ticks(random_int_between(data->smoke_life_min, data->smoke_life_max));
                    smoke_across = random_float_between(-1.0f, one) * data->smoke_width;
                    smoke_across = random_float_between(-smoke_across, smoke_across);
                    arc = square_root(FastCos(smoke_across * DEG(180)));
                    vec_scale_to_length(&scratch[2], &side_step[0], -(data->smoke_base + arc * data->smoke_arc));
                    vec_scale_to_length(&scratch[1], &step, smoke_across * half_width);
                    FastVecAdd(&scratch[1], &scratch[1], &moby->pos);
                    FastVecAdd(&scratch[1], &scratch[1], &scratch[2]);
                    scratch[0][0] = random_float_between(-data->smoke_speed, data->smoke_speed) * frame_scale;
                    scratch[0][1] = random_float_between(-data->smoke_speed, data->smoke_speed) * frame_scale;
                    scratch[0][2] = random_float_between(0.0f, data->smoke_rise) * frame_scale;
                    if (scratch == 0 && i < 0)
                        data->smoke_timer = 0;
                    FastVecScale(&scratch[0], &scratch[0], one - data->smoke_arc_speed + arc * data->smoke_arc_speed);
                    spawn_growing_particle(&scratch[1], &scratch[0], colour, colour_end, smoke_size, smoke_life);
                }
            }
            if (data->light != -1) {
                light = &batalia_point_lights[data->light];
                if (fast_vec_dist(&data->light_goal, &light->pos) < data->light_speed * frame_scale) {
                    light_x =
                        (random_float_between(-(int)data->light_range_x, data->light_range_x) + data->width) * 0.5f;
                    light_y =
                        (random_float_between(-(int)data->light_range_y, data->light_range_y) + data->height) * 0.5f;
                    vec_scale_to_length(&scratch[0], &step, light_x);
                    vec_scale_to_length(&scratch[1], &side_step[0], -light_y);
                    FastVecAdd(&data->light_goal, &scratch[0], &scratch[1]);
                    FastVecAdd(&data->light_goal, &data->light_goal, &corner[0]);
                    FastVecAdd(&data->light_goal, &data->light_goal, &moby->pos);
                } else {
                    FastVecSub(&scratch[0], &data->light_goal, &light->pos);
                    vec_scale_to_length(&scratch[0], &scratch[0], data->light_speed * frame_scale);
                    FastVecAdd(&light->pos, &light->pos, &scratch[0]);
                    light->pos.w = IntToFloat(data->light_radius);
                }
            }
            data->flags ^= FIRE_MAKES_PARTICLES;
        }
    }
}
typedef int u128_2F8560 __attribute__((mode(TI)));

extern char flickering_mesh_texture_width_zero_message[];
extern char flickering_mesh_texture_height_tile_limit_warning[];
extern char flickering_mesh_texture_height_zero_message[];
extern char flickering_mesh_texture_width_tile_limit_warning[];


extern void AddDrawCallback_r(void *, void *) __asm__("func_001F49B0"); /* KEPT: one that returns nothing */
extern int FastBSphereCheck_r(char *, float) __asm__("func_L00_00200290"); /* KEPT: it takes a char * here */

/* Update of a fire. Checks its vars and fills the noise once; then asks to be drawn when it can be seen, weaker near
   the end of the draw distance, and makes or removes its light.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l08/gameplay/entities/002e9b70.c, FUN_L08_002f70a0. */
void fire_update(Moby *moby) {
    FireVars *data;
    Vec4 pos;
    f32 view, dist, fade;
    s32 hidden;
    PointLight *light;
    Vec4f *at;
    int i;

    if (moby == 0)
        return;
    data = (FireVars *)moby->pvars;
    if (data == 0)
        return;
    hidden = 0;
    at = &moby->pos;
    if (moby->state == MOBY_STARTS) {
        data->light = -1;
        data->spark_timer = data->spark_ticks;
        qcopy(&data->light_goal, at);
        if (data->texture_width == 0.0f) {
            STUB_printf(flickering_mesh_texture_width_zero_message);
            data->texture_width = 1.0f;
        } else if (8.0f < data->texture_height) {
            STUB_printf(flickering_mesh_texture_height_tile_limit_warning, data->texture_height);
        }
        if (data->texture_height == 0.0f) {
            STUB_printf(flickering_mesh_texture_height_zero_message);
            data->texture_height = 1.0f;
        } else if (8.0f < data->texture_width) {
            STUB_printf(flickering_mesh_texture_width_tile_limit_warning, data->texture_width);
        }
        for (i = 0; i < 8; i++) {
            data->noise[i] = random_float_between(data->noise_range, 1.0f);
            data->noise_goal[i] = random_float_between(data->noise_range, 1.0f);
        }
        moby->state = MOBY_RUNS;
    }
    moby->scale = moby->pclass->scale * (data->width > data->height ? data->width : data->height) * 0.25f;
    view = IntToFloat(moby->draw_dist);
    dist = fast_vec_dist(at, batalia_camera_pos);
    fade = view - data->fade_range;
    if (fade < 0.0f)
        fade = 0.0f;
    if (view < dist) {
        data->strength = 0.0f;
        hidden = 1;
    } else {
        if (fade < dist) {
            dist -= fade;
            dist /= data->fade_range;
            fade = 1.0f - dist;
        } else
            fade = 1.0f;
        data->strength = fade;
    }
    pos.q = *(u128_2F8560 *)at;
    pos.f[3] = IntToFloat(data->light_radius);
    if ((moby->visible != 0 || FastBSphereCheck_r((char *)&pos, 255.0f) != -1) && !hidden) {
        AddDrawCallback_r(draw_fire, moby);
        if (data->flags & FIRE_HAS_LIGHT) {
            if (data->light == -1) {
                data->light = allocate_float_color_point_light_slot(
                    data->light_goal, (f32)data->light_radius, IntToFloat(data->light_falloff) / 100.0f,
                    data->strength * IntToFloat(data->light_red) / 100.0f,
                    data->strength * IntToFloat(data->light_green) / 100.0f,
                    data->strength * IntToFloat(data->light_blue) / 100.0f);
            } else {
                light = &batalia_point_lights[data->light];
                light->red = data->strength * IntToFloat(data->light_red) / 100.0f;
                light->green = data->strength * IntToFloat(data->light_green) / 100.0f;
                light->blue = data->strength * IntToFloat(data->light_blue) / 100.0f;
            }
        }
    } else if (data->light != -1) {
        release_point_light_slot(data->light);
        data->light = -1;
    }
    data->flags |= FIRE_MAKES_PARTICLES;
}

#define BIG_HEAD_SCALE 2.75f /* with the cheat for big heads */
#define EYE_HEIGHT 1.0f
#define NPC_NEAR 8.0f /* the hero is near */

/* A place of batalia_cuboids, which is an array of LevelCuboid. KEPT: made as numbers. */
#define PLACE_POS(base, number) ((void *)(((number) << 7) + (base) + 48))
#define PLACE_ROT(base, number) ((void *)(((number) << 7) + (base) + 112))

extern char commando_name_string[];
extern int commando_height_probe_distance_limit_gp SDATA(commando_height_probe_distance_limit_gp);
extern char *batalia_cuboids MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern unsigned char level_available_base[] NOT_SDA;
extern unsigned char special_item_blarg_trespasser_used[] NOT_SDA;
extern unsigned char help_stats_base[] NOT_SDA; /* for VIA_BASE */

#define LEVEL_IS_UNLOCKED(level) level_available_base[(level) - 3]
#define SPECIAL_ITEM_FLAG(n) (special_item_blarg_trespasser_used[(n) - 37]) /* gSpecialItems[n] */

/* Vars of the commando */
typedef struct CommandoVars {
    MobyBlocks blocks; /* 0x00 */
    DialogState dialog; /* 0x20 */
    JointTurn head; /* 0x60 joint 0 */
    JointTurn body; /* 0xE0 joint 1 */
    f32 look_target[4]; /* 0x160 where they look when it is not at the hero */
    u8 pad170[16];
    s32 later_place; /* 0x180 number in batalia_cuboids: where they stand after the first talk */
    u8 pad184[4];
    s32 look_at_hero_timer; /* 0x188 */
    s32 look_timer; /* 0x18C until the next look_target */
} CommandoVars;

/* Moby.state of the commando */
enum CommandoState { COMMANDO_STARTS = 0, COMMANDO_FIRST_TALK = 1, COMMANDO_TALKS = 2, COMMANDO_IN_SCENE = 3 };

#define COMMANDO_TOLD_ALL 3 /* DialogState.last_step */

/* Animations (Moby.seq). */
#define COMMANDO_ANIM_STANDS 1

/* Update of the commando. After the first talk they stand at another place. A later talk gives the hero the coordinates
   of Orxon, and then they are gone for good. They look at the hero while that one moves within 8 and in front of them,
   and else about them. The deserter and the plumber below look in the same way.
   KEPT: the numbers of the place read twice; g_hero found from its pos in one test. */
void commando_update(char *m) {
    struct Moby *moby = (struct Moby *)m;
    CommandoVars *vars = (CommandoVars *)moby->pvars;
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, batalia_camera_pos) < (float)commando_height_probe_distance_limit_gp) {
            set_ground_height_band(m);
            moby->shadow_range = (commando_height_probe_distance_limit_gp * 13) >> 4;
        }
    }
    switch (moby->state) {
        case COMMANDO_STARTS:
            moby->update_dist = 255;
            if (moby->next_seq != COMMANDO_ANIM_STANDS)
                MobyBlendAnimation(m, COMMANDO_ANIM_STANDS, 0, scale_ticks(10));
            if (LEVEL_IS_UNLOCKED(LEVEL_ORXON) != 0 &&
                (VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                DeleteMoby(m);
                return;
            }
            vars->dialog.range = 3.0f;
            vars->dialog.name = commando_name_string;
            if (SPECIAL_ITEM_FLAG(SPECIAL_COMMANDO_MET) == 0) {
                moby->state = COMMANDO_FIRST_TALK;
            } else {
                int place = vars->later_place;
                int base = (int)batalia_cuboids;
                qcopy(&moby->pos, PLACE_POS(base, place));
                qcopy(&moby->rot, PLACE_ROT(base, place));
                moby->state = COMMANDO_TALKS;
            }
            DialogRequest_Init(m, &vars->dialog);
            break;
        case COMMANDO_FIRST_TALK:
            if (Npc_TryStartDialog(m, &vars->dialog) != 0) {
                int place = vars->later_place;
                int base = (int)batalia_cuboids;
                qcopy(&moby->pos, PLACE_POS(base, place));
                qcopy(&moby->rot, PLACE_ROT(base, place));
                moby->state = COMMANDO_TALKS;
                SPECIAL_ITEM_FLAG(SPECIAL_COMMANDO_MET) = 1;
            }
            break;
        case COMMANDO_TALKS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != random_integer_below(2) + 1) {
                    int seq = random_integer_below(2) + 1;
                    MobyBlendAnimation(m, seq, 0, scale_ticks(20));
                }
            }
            if (Npc_TryStartDialog(m, &vars->dialog) != 0) {
                moby->state = COMMANDO_IN_SCENE;
                set_hero_in_front_of_moby_after_scene(2.2f, m);
            }
            break;
        case COMMANDO_IN_SCENE:
            if (batalia_game_mode == GAME_MODE_CUTSCENE)
                break;
            vars->dialog.starts_itself = 1;
            if (vars->dialog.last_step == COMMANDO_TOLD_ALL) {
                char *hero;
                unlock_planet(LEVEL_ORXON);
                queue_planet_unlock_message(LEVEL_ORXON);
                mission_set_done((unsigned char)moby->mission);
                hero = &g_hero.motion.pos;
                set_checkpoint(hero, hero + 16);
                memcard_Save(0, -1);
                DeleteMoby(m);
                return;
            }
            moby->state = COMMANDO_TALKS;
            break;
    }
    {
        float target[4];
        float rate = 0.02f;
        float damping = 0.3f;
        int tracking = 0;
        if (moby->next_seq == COMMANDO_ANIM_STANDS) {
            char *player = &g_hero.motion.pos;
            Hero *hero;
            tracking = 1;
            if (vec_distance_xy(&moby->pos, player) < NPC_NEAR &&
                FastDiffRots(moby->rot.z,
                             fast_atan2((hero = (Hero *)(player - 128))->motion.body_center.f[0] - moby->pos.x,
                                        hero->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(player + 128) /* motion.displacement */) {
                    vars->look_at_hero_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->look_at_hero_timer);
                }
            } else if (vars->look_at_hero_timer != 0) {
                vars->look_at_hero_timer = 0;
                qcopy(vars->look_target, &g_hero.motion.body_center);
            }
            if (fast_dec_timer(&vars->look_timer) != 0) {
                float heading;
                float pitch;
                float frames = random_float_between(180.0f, 300.0f);
                vars->look_timer = truncate_float_to_s32_v(scale_frames(frames));
                heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(vars->look_target, 6.0f, heading, pitch);
                FastVecAdd(vars->look_target, vars->look_target, &moby->pos);
            }
            if (vars->look_at_hero_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                damping = 0.3f;
            } else {
                qcopy(target, vars->look_target);
            }
        }
        if (tracking != 0) {
            float eye[4];
            float delta[4];
            float yaw;
            float pitch;
            qcopy(eye, &moby->pos);
            eye[2] = eye[2] + EYE_HEIGHT;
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
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
            vars->head.scale = BIG_HEAD_SCALE;
        update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
        update_joint_turn(m, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    }
}
extern CutsceneState batalia_cutscene_state;
extern float batalia_big_head_cutscene_fov_scale MACRO_ADDR;
extern float batalia_big_head_cutscene_camera_pullback MACRO_ADDR;
extern Manip batalia_big_head_manipulator NOT_SDA;
#define big_head batalia_big_head_manipulator

/* With the cheat for big heads: gives the deserter one in scenes too, and moves the camera of a shot of scene 3 so that
   it fits into the picture. */
void give_deserter_big_head(Moby *moby) {
    int i;
    if (batalia_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS]) {
        if (batalia_cutscene_state.scene == 3 && batalia_cutscene_state.frame >= 442 &&
            batalia_cutscene_state.frame < 644) {
            batalia_big_head_cutscene_fov_scale = 1.0f;
            batalia_big_head_cutscene_camera_pullback = -0.3f;
        }
        for (i = 0; i < batalia_cutscene_state.moby_count; i++) {
            Moby *actor = batalia_cutscene_state.mobys[i];
            if (actor->oclass == moby->oclass && big_head.attached == 0) {
                AttachManipulator(actor, 0, &big_head);
                big_head.scale.f[0] = BIG_HEAD_SCALE;
                big_head.scale.f[1] = BIG_HEAD_SCALE;
                big_head.scale.f[2] = BIG_HEAD_SCALE;
            }
        }
    }
}
extern char batalia_deserter_name_text[];

/* Vars of the deserter */
typedef struct DeserterVars {
    MobyBlocks blocks; /* 0x00 */
    DialogState dialog; /* 0x20 */
    u8 pad60[4];
    s32 talks; /* 0x64 1 in the level; below 0: no talk */
    u8 pad68[24];
    JointTurn head; /* 0x80 joint 0 */
    JointTurn body; /* 0x100 joint 1 */
    f32 look_target[4]; /* 0x180 */
    u8 pad190[4];
    s32 look_at_hero_timer; /* 0x194 */
    s32 look_timer; /* 0x198 */
} DeserterVars;

/* Moby.state */
enum DeserterState { DESERTER_STARTS = 0, DESERTER_WAITS = 1, DESERTER_TALKS = 2 };

#define DESERTER_SOLD 4 /* DialogState.last_step: the hero paid for the infobot */

/* Update of the deserter, who sells the infobot with the coordinates of Gaspar for 2000 bolts. Their mission is done
   when the hero has come near; once the infobot is sold they are gone. */
void batalia_deserter_update(char *m) {
    Moby *moby = (Moby *)m;
    DeserterVars *vars = (DeserterVars *)moby->pvars;
    give_deserter_big_head(moby);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, batalia_camera_pos) < 30.0f) {
            set_ground_height_band(m);
            moby->shadow_range = 24;
        }
    }
    switch (moby->state) {
        case DESERTER_STARTS:
            if (moby->next_seq != 1)
                MobyBlendAnimation(m, 1, 0, scale_ticks(20));
            if (LEVEL_IS_UNLOCKED(LEVEL_GASPAR) != 0 &&
                (VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                DeleteMoby(m);
                return;
            }
            vars->dialog.range = 4.0f;
            vars->dialog.name = batalia_deserter_name_text;
            moby->state = DESERTER_WAITS;
            if (vars->talks >= 0)
                DialogRequest_Init(m, &vars->dialog);
            break;
        case DESERTER_WAITS:
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < NPC_NEAR) {
                mission_set_done((unsigned char)moby->mission);
                moby->state = DESERTER_TALKS;
            }
            break;
        case DESERTER_TALKS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != random_integer_below(2) + 1) {
                    int seq = random_integer_below(2) + 1;
                    MobyBlendAnimation(m, seq, 0, scale_ticks(20));
                }
            }
            {
                Hero *hero = &g_hero;
                if (*(int *)&hero->ground_moby == 0) {
                    if (scale_ticks(30) < hero->grounded_frames || vars->dialog.step != 0) {
                        Npc_TryStartDialog(m, &vars->dialog);
                        set_hero_in_front_of_moby_after_scene(2.2f, m);
                    }
                }
            }
            if (vars->dialog.last_step == DESERTER_SOLD) {
                unlock_planet(LEVEL_GASPAR);
                memcard_Save(0, -1);
                DeleteMoby(m);
                return;
            }
            break;
    }
    {
        float target[4];
        float rate = 0.02f;
        float damping = 0.3f;
        int tracking = 0;
        if (moby->next_seq == 1) {
            char *player = &g_hero.motion.pos;
            char *hero_base;
            tracking = 1;
            if (vec_distance_xy(&moby->pos, player) < NPC_NEAR &&
                FastDiffRots(moby->rot.z,
                             fast_atan2(((Hero *)(hero_base = player - 128))->motion.body_center.f[0] - moby->pos.x,
                                        ((Hero *)hero_base)->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(player + 128) /* motion.displacement */) {
                    vars->look_at_hero_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->look_at_hero_timer);
                }
            } else if (vars->look_at_hero_timer != 0) {
                vars->look_at_hero_timer = 0;
                qcopy(vars->look_target, &g_hero.motion.body_center);
            }
            if (fast_dec_timer(&vars->look_timer) != 0) {
                float heading;
                float pitch;
                float frames = random_float_between(180.0f, 300.0f);
                vars->look_timer = truncate_float_to_s32_v(scale_frames(frames));
                heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(vars->look_target, 6.0f, heading, pitch);
                FastVecAdd(vars->look_target, vars->look_target, &moby->pos);
            }
            if (vars->look_at_hero_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                damping = 0.3f;
            } else {
                qcopy(target, vars->look_target);
            }
        }
        if (tracking != 0) {
            float eye[4];
            float delta[4];
            float yaw;
            float pitch;
            qcopy(eye, &moby->pos);
            eye[2] = eye[2] + EYE_HEIGHT;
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
            vars->head.yaw = yaw * 0.5f;
            vars->body.yaw = yaw * 0.5f;
        }
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
            vars->head.scale = BIG_HEAD_SCALE;
        update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
        update_joint_turn(m, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    }
}
extern float batalia_deserter_big_head_scale SDATA(batalia_deserter_big_head_scale);

/* As give_deserter_big_head, for the plumber, in three shots of scene 6. */
void give_plumber_big_head(Moby *moby) {
    int i;
    if (batalia_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS]) {
        if (batalia_cutscene_state.scene == 6 && batalia_cutscene_state.frame >= 620 &&
            batalia_cutscene_state.frame < 716) {
            batalia_big_head_cutscene_fov_scale = 1.0f;
            batalia_big_head_cutscene_camera_pullback = -0.2f;
        }
        if (batalia_cutscene_state.scene == 6 && batalia_cutscene_state.frame >= 1150 &&
            batalia_cutscene_state.frame < 1521) {
            batalia_big_head_cutscene_fov_scale = 1.0f;
            batalia_big_head_cutscene_camera_pullback = 0.5f;
        }
        if (batalia_cutscene_state.scene == 6 && batalia_cutscene_state.frame >= 1530 &&
            batalia_cutscene_state.frame < 1710) {
            batalia_big_head_cutscene_fov_scale = 1.0f;
            batalia_big_head_cutscene_camera_pullback = -0.1f;
        }
        for (i = 0; i < batalia_cutscene_state.moby_count; i++) {
            Moby *actor = batalia_cutscene_state.mobys[i];
            if (actor->oclass == moby->oclass || actor->oclass == MOBY_CLASS_THE_PLUMBER) {
                if (big_head.attached == 0) {
                    float scale;
                    AttachManipulator(actor, 0, &big_head);
                    scale = batalia_deserter_big_head_scale;
                    big_head.scale.f[0] = scale;
                    big_head.scale.f[1] = scale;
                    big_head.scale.f[2] = scale;
                }
            }
        }
    }
}
extern char batalia_plumber_name_text[];
/* KEPT: `short` in lift_door_update and MACRO_ADDR here decide how the code makes its address. */
extern char *batalia_mobys MACRO_ADDR;

/* Vars of the plumber */
typedef struct BataliaPlumberVars {
    DialogState dialog; /* 0x00 */
    u8 pad40[8];
    s32 checkpoint; /* 0x48 number in batalia_cuboids: where the hero comes back once the fight can start */
    u8 pad4C[4];
    s32 cannon; /* 0x50 number in batalia_mobys */
    u8 pad54[12];
    JointTurn head; /* 0x60 joint 0 */
    JointTurn body; /* 0xE0 joint 1 */
    f32 look_target[4]; /* 0x160 */
    u8 pad170[4];
    s32 look_at_hero_timer; /* 0x174 */
    s32 look_timer; /* 0x178 */
} BataliaPlumberVars;

/* Moby.state */
enum PlumberState { PLUMBER_STARTS = 0, PLUMBER_TALKS = 1, PLUMBER_HERO_IN_CANNON = 2, PLUMBER_GIVES_REWARD = 5 };

/* DialogState.step and last_step */
enum PlumberStep { PLUMBER_ASKS = 2 /* for help with the cannon */, PLUMBER_WON = 3, PLUMBER_LOST = 4 };

/* Update of the plumber. When they have asked for help the hero gets into the cannon; the cannon tells them how it went
   (tell_plumber_result). Won: thanks, a movie and the metal detector. Lost: the hero comes back at the last
   checkpoint. */
void the_plumber_batalia_update(Moby *moby) {
    BataliaPlumberVars *vars = (BataliaPlumberVars *)moby->pvars;
    give_plumber_big_head(moby);
    switch (moby->state) {
        case PLUMBER_STARTS:
            moby->update_dist = 255;
            if ((VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE)
                goto gone;
            vars->dialog.name = batalia_plumber_name_text;
            moby->state = PLUMBER_TALKS;
            DialogRequest_Init(moby, &vars->dialog);
            break;
        case PLUMBER_TALKS: {
            int step;
            if (Npc_TryStartDialog(moby, &vars->dialog) != 0)
                set_hero_in_front_of_moby_after_scene(2.7f, moby);
            step = vars->dialog.step;
            if (step == PLUMBER_ASKS) {
                LevelCuboid *place = (LevelCuboid *)(batalia_cuboids + (vars->checkpoint << 7));
                set_checkpoint(&place->pos, &place->rot);
                moby->state = step; /* PLUMBER_HERO_IN_CANNON */
                request_batalia_cannon_mount(batalia_mobys + (vars->cannon << 8));
            }
            if (vars->dialog.last_step == PLUMBER_WON) {
                play_extra_movie(1);
                moby->state = PLUMBER_GIVES_REWARD;
            }
            if (vars->dialog.last_step == PLUMBER_LOST) {
                count_hero_death();
                vars->dialog.last_step = -1;
            }
            break;
        }
        case PLUMBER_HERO_IN_CANNON:
            break;
        case PLUMBER_GIVES_REWARD:
            mission_set_done((unsigned char)moby->mission);
            grant_inventory_item(ITEM_METAL_DETECTOR, 1);
            memcard_Save(0, -1);
        gone:
            DeleteMoby(moby);
            return;
    }
    {
        float target[4];
        float rate = 0.02f;
        float damping = 0.3f;
        int tracking = 0;
        if (moby->next_seq == 0) {
            char *player = &g_hero.motion.pos;
            Hero *hero;
            tracking = 1;
            if (vec_distance_xy(&moby->pos, player) < NPC_NEAR &&
                FastDiffRots(moby->rot.z,
                             fast_atan2((hero = (Hero *)(player - 128))->motion.body_center.f[0] - moby->pos.x,
                                        hero->motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(player + 128) /* motion.displacement */) {
                    vars->look_at_hero_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->look_at_hero_timer);
                }
            } else if (vars->look_at_hero_timer != 0) {
                vars->look_at_hero_timer = 0;
                qcopy(vars->look_target, &g_hero.motion.body_center);
            }
            if (fast_dec_timer(&vars->look_timer) != 0) {
                float heading;
                float pitch;
                float frames = random_float_between(180.0f, 300.0f);
                vars->look_timer = truncate_float_to_s32_v(scale_frames(frames));
                heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(vars->look_target, 6.0f, heading, pitch);
                FastVecAdd(vars->look_target, vars->look_target, &moby->pos);
            }
            if (vars->look_at_hero_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.03f;
                damping = 0.3f;
            } else {
                qcopy(target, vars->look_target);
            }
        }
        if (tracking != 0) {
            float eye[4];
            float delta[4];
            float yaw;
            float pitch;
            qcopy(eye, &moby->pos);
            eye[2] = eye[2] + EYE_HEIGHT;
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
            vars->head.yaw = yaw * 0.7f;
            vars->body.yaw = yaw * 0.3f;
        }
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
            vars->head.scale = BIG_HEAD_SCALE;
        update_joint_turn(moby, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
        update_joint_turn(moby, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    }
}

/* The cannon tells the plumber how the fight ended (PLUMBER_HERO_*). They then speak at once. With
   PLUMBER_HERO_COMES_BACK the hero comes back at the last checkpoint. */
void tell_plumber_result(Moby *moby, int mode) {
    BataliaPlumberVars *vars = (BataliaPlumberVars *)moby->pvars;
    moby->state = PLUMBER_TALKS;
    if (mode != PLUMBER_HERO_LOST) {
        if (mode <= PLUMBER_HERO_LOST) {
            if (mode == PLUMBER_HERO_COMES_BACK)
                goto respawn;
            return;
        } else {
            if (mode != PLUMBER_HERO_WON)
                return;
            vars->dialog.starts_itself = mode;
            vars->dialog.step = PLUMBER_WON;
            return;
        }
    } else {
        vars->dialog.starts_itself = 1;
        vars->dialog.step = PLUMBER_LOST;
    }
    return;
respawn:
    count_hero_death();
}
typedef int u128_p __attribute__((mode(TI)));

/* Vars of the hints: numbers of cuboids in the level */
typedef struct HelpHintsVars {
    s32 grind_rail; /* 0x00 at the start of the grind rail */
    s32 shaft; /* 0x04 at the magnetic shaft */
    s32 skill_start; /* 0x08 a little farther on the rail */
    s32 skill_end; /* 0x0C at its end */
    s32 skill_state; /* 0x10 enum GrindSkillState */
} HelpHintsVars;

enum GrindSkillState { SKILL_NOT_ON_RAIL = 0, SKILL_ON_RAIL = 1 };


#define SKILL_POINT_GRIND 11 /* the whole rail without a collision */
#define HINT_NEVER -1

/* A hint comes again when the hero was away from its place for 8 to 18 seconds at 60 Hz, 7 to 22 at 50 Hz,
   where this clock runs slower (last_time counts in 600 ticks): while they stay there its time is set anew. */
#define HINT_AGAIN_FRAMES (int)((float)scale_ticks(18) * 60.0f)
#define HINT_TIME(n) (help_records[n].last_time * USAGE_TIME_UNIT)
#define HINT_NOW_UNITS (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT)

extern unsigned char gSkillPoints[] NOT_SDA;
extern unsigned char item_available[] NOT_SDA;
extern unsigned char gSpecialItems[] NOT_SDA;
extern MoveUsage help_records[] NOT_SDA;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;

/* Update of the Helpdesk hints of the level, and of the skill point for the grind rail. They tell the hero to get the
   Grindboots or the Magneboots where these are needed, or to use them. The hint to use them does not come when they are
   there for the first time, and not once the hero has used them; that for the shaft waits until Orxon is unlocked. */
void help_hints_update_l08(Moby *moby) {
    HelpHintsVars *vars = (HelpHintsVars *)moby->pvars;
    int elapsed;
    int now;
    float down[4];

    switch (vars->skill_state) {
        case SKILL_NOT_ON_RAIL:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->skill_start) &&
                g_hero.state.control_mode == HERO_MODE_GRIND)
                vars->skill_state = SKILL_ON_RAIL;
            break;
        case SKILL_ON_RAIL:
            if (g_hero.state.current == HERO_STATE_GRIND_HURT) {
                vars->skill_state = SKILL_NOT_ON_RAIL;
            } else if (is_point_in_cuboid(&g_hero.motion.pos, vars->skill_end) &&
                       gSkillPoints[SKILL_POINT_GRIND] == 0) {
                gSkillPoints[SKILL_POINT_GRIND] = 1;
                Moby_PlayCommonSound(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
            break;
    }
    if (item_available[ITEM_GRINDBOOTS] == 0) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->grind_rail)) {
            elapsed = scale_ticks(gameplay_event_frame_count) - HINT_TIME(HELP_RECORD_NEED_GRINDBOOTS);
            if (HINT_AGAIN_FRAMES < elapsed || HINT_TIME(HELP_RECORD_NEED_GRINDBOOTS) == 0) {
                help_request(HELP_NEED_GRINDBOOTS, HELP_RECORD_NEED_GRINDBOOTS);
            } else {
                now = HINT_NOW_UNITS;
                if (help_records[HELP_RECORD_NEED_GRINDBOOTS].last_time < now)
                    help_records[HELP_RECORD_NEED_GRINDBOOTS].last_time = HINT_NOW_UNITS;
            }
        }
    }
    if (item_available[ITEM_GRINDBOOTS] != 0) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->grind_rail) && gSpecialItems[SPECIAL_GRIND_RAIL_DONE] == 0) {
            if (help_records[HELP_RECORD_USE_GRINDBOOTS].count != 0) {
                elapsed = scale_ticks(gameplay_event_frame_count) - HINT_TIME(HELP_RECORD_USE_GRINDBOOTS);
                if (HINT_AGAIN_FRAMES < elapsed || HINT_TIME(HELP_RECORD_USE_GRINDBOOTS) == 0) {
                    help_request(HELP_USE_GRINDBOOTS, HELP_RECORD_USE_GRINDBOOTS);
                } else {
                    now = HINT_NOW_UNITS;
                    if (help_records[HELP_RECORD_USE_GRINDBOOTS].last_time < now)
                        help_records[HELP_RECORD_USE_GRINDBOOTS].last_time = HINT_NOW_UNITS;
                }
            } else {
                help_records[HELP_RECORD_USE_GRINDBOOTS].count++;
                now = HINT_NOW_UNITS;
                if (help_records[HELP_RECORD_USE_GRINDBOOTS].last_time < now)
                    help_records[HELP_RECORD_USE_GRINDBOOTS].last_time = HINT_NOW_UNITS;
                help_records[HELP_RECORD_USE_GRINDBOOTS].level_mask =
                    help_records[HELP_RECORD_USE_GRINDBOOTS].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
            }
        }
    }
    if (item_available[ITEM_MAGNEBOOTS] == 0) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->shaft) && LEVEL_IS_UNLOCKED(LEVEL_ORXON) != 0) {
            elapsed = scale_ticks(gameplay_event_frame_count) - HINT_TIME(HELP_RECORD_NEED_MAGNEBOOTS);
            if (HINT_AGAIN_FRAMES < elapsed || HINT_TIME(HELP_RECORD_NEED_MAGNEBOOTS) == 0) {
                help_request(HELP_NEED_MAGNEBOOTS, HELP_RECORD_NEED_MAGNEBOOTS);
            } else {
                now = HINT_NOW_UNITS;
                if (help_records[HELP_RECORD_NEED_MAGNEBOOTS].last_time < now)
                    help_records[HELP_RECORD_NEED_MAGNEBOOTS].last_time = HINT_NOW_UNITS;
            }
            goto check_use;
        }
    }
    if (item_available[ITEM_MAGNEBOOTS] != 0) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->shaft) && LEVEL_IS_UNLOCKED(LEVEL_ORXON) != 0) {
            if (help_records[HELP_RECORD_USE_MAGNEBOOTS].count != 0) {
                elapsed = scale_ticks(gameplay_event_frame_count) - HINT_TIME(HELP_RECORD_USE_MAGNEBOOTS);
                if (HINT_AGAIN_FRAMES < elapsed || HINT_TIME(HELP_RECORD_USE_MAGNEBOOTS) == 0) {
                    help_request(HELP_USE_MAGNEBOOTS, HELP_RECORD_USE_MAGNEBOOTS);
                } else {
                    now = HINT_NOW_UNITS;
                    if (help_records[HELP_RECORD_USE_MAGNEBOOTS].last_time < now)
                        help_records[HELP_RECORD_USE_MAGNEBOOTS].last_time = HINT_NOW_UNITS;
                }
            } else {
                help_records[HELP_RECORD_USE_MAGNEBOOTS].count++;
                now = HINT_NOW_UNITS;
                if (help_records[HELP_RECORD_USE_MAGNEBOOTS].last_time < now)
                    help_records[HELP_RECORD_USE_MAGNEBOOTS].last_time = HINT_NOW_UNITS;
                help_records[HELP_RECORD_USE_MAGNEBOOTS].level_mask =
                    help_records[HELP_RECORD_USE_MAGNEBOOTS].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
            }
        }
    }
check_use:
    /* Gravity does not pull down: the hero is on a magnetic wall. */
    *(u128_p *)down = 0;
    down[2] = -1.0f;
    if (FastVecDot(&g_hero.gravity_dir, down) < 0.1f)
        help_records[HELP_RECORD_USE_MAGNEBOOTS].count = HINT_NEVER;
    if (gSpecialItems[SPECIAL_GRIND_RAIL_DONE] == 0 && g_hero.state.control_mode == HERO_MODE_GRIND)
        gSpecialItems[SPECIAL_GRIND_RAIL_DONE] = 1;
}

/* Moby.state */
enum InfobotSparksState { SPARKS_START = 0, SPARKS_RUN = 1 };

/* Update of a helper that lets the infobot make sparks in the scenes 1, 2, 4 and 5. Its number among the actors is not
   the same in all of them. */
void infobot_sparks_update_l08(Moby *moby) {
    int actor;
    switch (moby->state) {
        case SPARKS_START:
            moby->update_dist = 255;
            moby->state = SPARKS_RUN;
            break;
        case SPARKS_RUN:
            if (batalia_game_mode == GAME_MODE_CUTSCENE) {
                int scene = batalia_cutscene_state.scene;
                if ((scene >= 1 && scene <= 2) || scene == 4 || scene == 5) {
                    if (batalia_cutscene_state.scene != 1 || scale_ticks(2254) < batalia_cutscene_state.frame) {
                        actor = 0;
                        if (batalia_cutscene_state.scene == 1 || batalia_cutscene_state.scene == 4)
                            actor = 3;
                        else if (batalia_cutscene_state.scene == 2 || batalia_cutscene_state.scene == 5)
                            actor = 2;
                        spawn_infobot_glow((int)batalia_cutscene_state.mobys[actor]);
                    }
                }
            }
            break;
    }
}

extern float g_frame_time MACRO_ADDR;

/* Vars of a steam vent. Speeds are for a second. */
typedef struct SteamVentVars {
    f32 unk_00; /* 0x00 0.5 in the level; nothing reads it */
    f32 half_width; /* 0x04 of the line where the steam comes out */
    f32 unk_08; /* 0x08 0.516 in the level; nothing reads it */
    f32 size; /* 0x0C of a cloud */
    s32 life; /* 0x10 ticks */
    s32 count; /* 0x14 clouds in a frame */
    f32 y_speed_min; /* 0x18 */
    f32 y_speed_max; /* 0x1C */
    f32 z_speed_min; /* 0x20 */
    f32 z_speed_max; /* 0x24 */
} SteamVentVars;

/* Update of a steam vent: new clouds along a line 1 behind it, which rise. */
void steam_vent_update(Moby *moby) {
    SteamVentVars *vars = (SteamVentVars *)moby->pvars;
    float pos[4];
    float basis[12];
    float velocity[4];
    int i;
    for (i = 0; i < vars->count; i++) {
        pos[0] = -1.0f;
        pos[1] = random_float_between(-vars->half_width, vars->half_width);
        pos[2] = 0;
        pos[3] = 1.0f;
        euler_rotation_basis(basis, &moby->rot);
        transform_vector_by_basis(pos, pos, basis);
        FastVecAdd(pos, pos, &moby->pos);
        velocity[0] = 0;
        velocity[1] = random_float_between(vars->y_speed_min * g_frame_time, vars->y_speed_max * g_frame_time);
        velocity[2] = random_float_between(vars->z_speed_min * g_frame_time, vars->z_speed_max * g_frame_time);
        velocity[3] = 0;
        spawn_faint_smoke_particle(pos, velocity, vars->life, vars->size);
    }
}

extern int batalia_textured_scrolled_uvs_r[] __asm__("D_L08_001F8820");
extern int batalia_eight_batch_uv_tables[];
extern int batalia_eight_batch_vertex_counts_r[] __asm__("D_L08_001F4F20");
extern int batalia_textured_mesh8_scroll_offset_r[] __asm__("D_L08_001F8808");
extern int batalia_eight_batch_position_tables[];
extern int batalia_eight_batch_colour_tables_r[] __asm__("D_L08_001F87E8");

/* Draws the eight parts of the first model, with its texture moved by scroll offset `pass`. */
void queue_batalia_eight_textured_batches(int pass) {
    int i;
    for (i = 7; i >= 0; i--) {
        add_uv_scroll_offset(batalia_textured_scrolled_uvs_r, batalia_eight_batch_uv_tables[7 - i],
                             batalia_eight_batch_vertex_counts_r[7 - i],
                             (char *)batalia_textured_mesh8_scroll_offset_r + pass * 8);
        draw_env_overlay_mesh(batalia_eight_batch_vertex_counts_r[7 - i], batalia_eight_batch_position_tables[7 - i],
                              batalia_eight_batch_colour_tables_r[7 - i], batalia_textured_scrolled_uvs_r, 1);
    }
}
extern char batalia_textured_scrolled_uvs[];
extern int batalia_six_batch_uv_tables[];
extern int batalia_six_batch_vertex_counts_r[] __asm__("D_L08_001F0488");
extern int batalia_six_batch_position_tables[];
extern int batalia_six_batch_colour_tables_r[] __asm__("D_L08_001F4F08");
extern long batalia_textured_mesh6_scroll_offset_r[] __asm__("D_L08_00162488") MACRO_ADDR;

/* The six parts of the second model */
void queue_batalia_six_textured_batches(int pass) {
    int i;

    for (i = 0; i < 6; i++) {
        add_uv_scroll_offset(batalia_textured_scrolled_uvs, batalia_six_batch_uv_tables[i],
                             batalia_six_batch_vertex_counts_r[i], &batalia_textured_mesh6_scroll_offset_r[pass]);
        draw_env_overlay_mesh(batalia_six_batch_vertex_counts_r[i], batalia_six_batch_position_tables[i],
                              batalia_six_batch_colour_tables_r[i], batalia_textured_scrolled_uvs, 1);
    }
}

extern IntPair batalia_textured_mesh2_scroll_offset[] MACRO_ADDR;
extern short batalia_offset_batch_vertex_counts;
extern int batalia_offset_batch_position_tables SDATA(batalia_offset_batch_position_tables);
extern int batalia_offset_batch_uv_tables SDATA(batalia_offset_batch_uv_tables);
extern short batalia_offset_batch_colour_tables;

/* The two parts of the third model */
void queue_batalia_offset_textured_batches(int pass) {
    int i;
    int *counts = (int *)&batalia_offset_batch_vertex_counts;
    int *uvs = &batalia_offset_batch_uv_tables;
    int *positions = &batalia_offset_batch_position_tables;
    int *colours = (int *)&batalia_offset_batch_colour_tables;

    for (i = 0; i < 2; i++) {
        add_uv_scroll_offset(batalia_textured_scrolled_uvs, uvs[i], counts[i],
                             &batalia_textured_mesh2_scroll_offset[pass]);
        draw_env_overlay_mesh(counts[i], positions[i], colours[i], batalia_textured_scrolled_uvs, 1);
    }
}
extern void queue_batalia_eight_textured_batches(int);
extern void queue_batalia_six_textured_batches(int);
extern void queue_batalia_offset_textured_batches(int);
extern int batalia_texture_3a_blend_factor SDATA(batalia_texture_3a_blend_factor);
extern int batalia_texture_3c_pair_zero_blend_factor SDATA(batalia_texture_3c_pair_zero_blend_factor);
extern int batalia_texture_3d_blend_factor SDATA(batalia_texture_3d_blend_factor);
extern int batalia_texture_3b_pair_one_blend_factor_base MACRO_ADDR;
extern int batalia_texture_3b_pair_two_blend_factor_base MACRO_ADDR;
extern int batalia_texture_3c_pair_one_blend_factor MACRO_ADDR;
extern int batalia_textured_effect_fade_alpha MACRO_ADDR;

/* Draw callback of the second moving surface, as draw_moving_surface. */
void draw_second_moving_surface(void) {
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    queue_strip_vu_state();
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(58));
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_texture_3a_blend_factor << 32 | GS_BLEND_MIX_FIXED);
    queue_batalia_eight_textured_batches(0);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(59));
    VU1_addGSregister(GS_REG_ALPHA,
                      FADED(batalia_texture_3b_pair_one_blend_factor_base, batalia_textured_effect_fade_alpha) << 32 |
                          GS_BLEND_SUBTRACT_FIXED);
    queue_batalia_eight_textured_batches(1);
    VU1_addGSregister(GS_REG_ALPHA,
                      FADED(batalia_texture_3b_pair_two_blend_factor_base, batalia_textured_effect_fade_alpha) << 32 |
                          GS_BLEND_ADD_FIXED);
    queue_batalia_eight_textured_batches(2);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(60));
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_texture_3c_pair_zero_blend_factor << 32 | GS_BLEND_ADD);
    queue_batalia_six_textured_batches(0);
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_texture_3c_pair_one_blend_factor << 32 | GS_BLEND_ADD);
    queue_batalia_six_textured_batches(1);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(61));
    VU1_addGSregister(GS_REG_ALPHA, (long)batalia_texture_3d_blend_factor << 32 | GS_BLEND_ADD);
    queue_batalia_offset_textured_batches(0);
}

extern int truncate_float_to_s32_v(float) __asm__("func_001FA898");

extern void draw_second_moving_surface(void);
extern char batalia_eight_batch_colour_tables[];
extern char batalia_eight_batch_vertex_counts[];
extern char batalia_six_batch_colour_tables[];
extern char batalia_six_batch_vertex_counts[];
extern IntPair batalia_textured_mesh8_scroll_offset[];
extern char batalia_effect_sine_offsets[];
extern IntPair batalia_textured_mesh6_scroll_offset[] MACRO_ADDR;
extern float batalia_effect_reference_position_x SDATA(batalia_effect_reference_position_x);
extern float batalia_effect_reference_position_y MACRO_ADDR;
extern float batalia_effect_reference_position_z MACRO_ADDR;
extern float batalia_effect_culling_radius MACRO_ADDR;
extern int batalia_rgba_tables_initialized SDATA(batalia_rgba_tables_initialized);

/* Update of the second moving surface, as moving_surface_update. */
void second_moving_surface_update(Moby *moby) {
    int i;
    float sphere[4];
    float to_camera[4];
    float distance;

    switch (moby->state) {
        case SURFACE_STARTS:
            if (batalia_rgba_tables_initialized == 0) {
                scale_rgba_tables(batalia_eight_batch_colour_tables, 8, batalia_eight_batch_vertex_counts, 0.5f, 0.5f,
                                  0.65f, 0.5f, 1);
                scale_rgba_tables(&batalia_offset_batch_colour_tables, 2, &batalia_offset_batch_vertex_counts, 0.5f,
                                  0.5f, 0.5f, 1.0f, 1);
                scale_rgba_tables(batalia_six_batch_colour_tables, 6, batalia_six_batch_vertex_counts, 0.25f, 0.25f,
                                  0.25f, 1.0f, 1);
                batalia_rgba_tables_initialized = 1;
            }
            moby->state = SURFACE_MOVES;
            for (i = 0; i < 3; i++) {
                batalia_textured_mesh8_scroll_offset[i].a = 0;
                batalia_textured_mesh8_scroll_offset[i].b = 0;
                batalia_textured_mesh2_scroll_offset[1].a = 0;
                batalia_textured_mesh2_scroll_offset[1].b = 0;
            }
            for (i = 0; i < 2; i++) {
                batalia_textured_mesh6_scroll_offset[i].a = 0;
                *(float *)&batalia_textured_mesh6_scroll_offset[i].b = i * 0.4f;
            }
            for (i = 0; i < 1; i++) {
                batalia_textured_mesh2_scroll_offset[i].a = 0;
                *(float *)&batalia_textured_mesh2_scroll_offset[i].b = i * 0.4f;
            }
            break;
        case SURFACE_MOVES:
            sphere[0] = batalia_effect_reference_position_x;
            sphere[1] = batalia_effect_reference_position_y;
            sphere[2] = batalia_effect_reference_position_z;
            sphere[3] = batalia_effect_culling_radius;
            if (FastBSphereCheck((char *)sphere, 1000.0f) >= 0) {
                to_camera[0] = batalia_effect_reference_position_x;
                to_camera[1] = batalia_effect_reference_position_y;
                to_camera[2] = batalia_effect_reference_position_z;
                to_camera[3] = 1.0f;
                FastVecSub(to_camera, batalia_camera_pos, to_camera);
                distance = FastVecLength(to_camera);
                if (distance <= MESH_FADE_END) {
                    advance_second_mesh8_scroll(0);
                    advance_wrapped_sine_pair(batalia_effect_sine_offsets, 0.52f, 0.62f, 0.06f,
                                              &batalia_textured_mesh2_scroll_offset[1]);
                    advance_second_mesh8_scroll(2);
                    if (distance < MESH_FADE_START) {
                        *(unsigned char *)&batalia_textured_effect_fade_alpha = 255;
                    } else if (distance < MESH_FADE_END) {
                        *(char *)&batalia_textured_effect_fade_alpha =
                            truncate_float_to_s32_v((1.0f - (distance - MESH_FADE_START) * (1.0f / 64.0f)) * 255.0f);
                    } else {
                        *(char *)&batalia_textured_effect_fade_alpha = 0;
                    }
                }
                advance_second_mesh2_scroll(0);
                advance_second_mesh6_scroll(0);
                advance_second_mesh6_scroll(1);
                AddDrawCallback(draw_second_moving_surface, moby);
            }
            break;
    }
}

/* Moby.state */
enum BreakableState { BREAKABLE_STARTS = 0, BREAKABLE_WAITS = 1, BREAKABLE_BREAKS = 2 };

#define CLASS_BROKEN_BASE 1845 /* what stays of it */
#define CLASS_PIECE_A 1846
#define CLASS_PIECE_B 1847

/* Update of an object that breaks when it is hit: gives bolts, throws pieces about and leaves its base. */
void BreakableL08_Update(char *m) {
    Moby *moby = (Moby *)m;
    int hit = 0;
    struct HitMessage *message = (struct HitMessage *)MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case BREAKABLE_STARTS:
            moby->state = BREAKABLE_WAITS;
            break;
        case BREAKABLE_WAITS:
            if (message != 0 && message->damage > 0.0f)
                hit = 1;
            if (hit)
                moby->state = BREAKABLE_BREAKS;
            break;
        case BREAKABLE_BREAKS:
            Moby_PlaySound(0, 0, (int)m);
            spawn_proximity_gated_bolts(m);
            spawn_moby_break_fragments(m, CLASS_PIECE_A, 1, CLASS_PIECE_B, 1, 1, 2);
            spawn_moby_from_placement(m, CLASS_BROKEN_BASE);
            DeleteMoby(m);
            break;
    }
}
