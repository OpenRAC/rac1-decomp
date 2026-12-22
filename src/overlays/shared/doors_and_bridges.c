/*
 * Pads to step on, doors and bridges. Starts at 0x002F9438. Umbris and Gemlik have the doors and the bridges, Umbris
 * and Hoven the pads. A door looks at the state of another moby: at one of the pads, for example.
 */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "data/level_07.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "game/audio/music.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_frame_packet.h"
#include "enums/hero_state.h"
#include "structs/checkpoint.h"
#include "structs/moby_ride.h"
#include "structs/target_info.h"
#include "structs/vector.h"
extern Hero g_hero;

extern Moby *level_mobys MACRO_ADDR;
extern f32 g_frame_time MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern unsigned char saved_mission_state[];

/* ---- Textured plane ---- */

extern void setup_textured_grid(void *, int, float);

/* A TexturedGrid (structs/textured_grid.h). The name is a wrong guess. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1) || defined(VERSION_JP)
extern char umbris_ocean_grid[];
#define PLANE_GRID umbris_ocean_grid /* there the plane has no grid of its own */
#else
extern char umbris_textured_grid[];
#define PLANE_GRID umbris_textured_grid
#endif

enum TexturedPlaneState { PLANE_STARTS = 0, PLANE_IS_DRAWN = 1 };

/* Sets up a plane of 14 by 14 squares with a moving texture, and has it drawn in every frame: class 460 of Umbris, 317
   of Eudora. */
void textured_grid_update(Moby *moby) {
    switch (moby->state) {
        case PLANE_STARTS:
            moby->state = PLANE_IS_DRAWN;
            moby->update_dist = 255;
            setup_textured_grid(PLANE_GRID, 128, 1.0f);
            break;
        case PLANE_IS_DRAWN:
            /* The name is wrong here. Retail has a function of its own right before this one, which draws the grid that
               was set up above; it is one with the same bytes but for the addresses. */
            AddDrawCallback(register_audio_stream_callback, moby);
            break;
    }
}

/* ---- Timed pads ---- */

extern int g_current_level_index_gp SDATA(D_0015EE84);
extern unsigned char saved_mission_state_r[] __asm__("D_0014C150");


/* Moby.state of a pad. The three of a group always go on together. */
enum PadState {
    PAD_STARTS = 0,
    PAD_WAITS = 1,
    PAD_FIRST_PRESSED = 2,
    PAD_WAITS_FOR_SECOND = 3,
    PAD_SECOND_PRESSED = 4,
    PAD_WAITS_FOR_THIRD = 5,
    PAD_ALL_PRESSED = 6,
    PAD_IS_DONE = 7, /* it blinks; doors wait for this state */
    PAD_TIME_IS_OVER = 8,
    PAD_IS_OFF = 9 /* nothing found sets it */
};

/* Moby.command of the pad that was pressed first: it counts the time for the group. */
#define PAD_COUNTS 1

/* Sounds of its class */
#define PAD_SOUND_TICK 0
#define PAD_SOUND_DONE 1
#define PAD_SOUND_TIME_IS_OVER 2
#define PAD_SOUND_PRESSED 3

#define PAD_GREY 128, 128, 128
#define PAD_GREEN 0, 255, 0
#define PAD_LIGHT_GREEN 128, 255, 128
#define PAD_WHITE 255, 255, 255

typedef struct PadVars {
    s32 timer; /* 0x00 ticks left */
    s32 sound_timer; /* 0x04 until the next tick is heard */
    s32 is_pressed; /* 0x08 */
    s16 blink_timer; /* 0x0C */
    s16 is_green; /* 0x0E */
    s32 seconds; /* 0x10 for all three; 0 is 15, and all pads have 15 */
    u8 pad_14[12];
} PadVars;
typedef char pad_vars_size[(sizeof(PadVars) == 32) ? 1 : -1];

/* A pad (TIMED_ACTIVATION_PADS), one of a group of three. The hero has to step on all of them, in any order, within
   some seconds from the first one. Some are on walls: there a wall jump does it. The ticks come faster and faster, and
   when the time is over all three are as before. When all are pressed they blink, and their mission is done. If that
   was so before, they are done at once.
   The time to the next tick is a MIN() with calls in it, so retail makes the calls twice. */
void timed_activation_pads_update(Moby *moby) {
    PadVars *vars;
    Hero *hero;
    float way[4];
    float to_pad[16];
    int is_stepped_on;
    int one;
    int state;

    if (moby == 0)
        return;
    vars = (PadVars *)moby->pvars;
    if (vars == 0)
        return;

    is_stepped_on = 0;
    if (moby->state < PAD_ALL_PRESSED) {
        if (moby->mission != MISSION_NONE) {
            if (saved_mission_state_r[moby->mission + (g_current_level_index_gp << 4)] == MISSION_DONE)
                set_moby_list_state(moby->group, PAD_ALL_PRESSED);
        }
    }

    if (vars->is_pressed == 0) {
        hero = &g_hero;
        if (hero->air_frames.s == 0)
            is_stepped_on = (unsigned char *)hero->ground_moby == moby;
        if (DEG(45) < absolute_float(moby->rot.y)) {
            if (vec_distance_xy(&moby->pos, &hero->motion.pos) < 2.0f) {
                if (hero->state.current == HERO_STATE_WALL_JUMP) {
                    if (hero->anim_frame < 7.0f) {
                        FastVecSub(way, &moby->pos, &hero->motion.pos);
                        set_identity_matrix(to_pad);
                        matrix_from_basis_rows(to_pad, &moby->rot_row0);
                        transform_vector(way, way, to_pad);
                        if (absolute_float(way[0]) < 0.6f) {
                            if (absolute_float(way[1]) < 0.6f) {
                                if (absolute_float(way[2]) < 0.957f)
                                    is_stepped_on = 1;
                            }
                        }
                    }
                }
            }
        }
    }

    state = moby->state;
    if ((unsigned int)(state - PAD_FIRST_PRESSED) < 4) {
        if (moby->command == PAD_COUNTS) {
            if (fast_dec_timer(&vars->timer)) {
                Moby_PlaySound(PAD_SOUND_TIME_IS_OVER, 0, (int)moby);
                set_moby_list_state(moby->group, PAD_TIME_IS_OVER);
            } else if (fast_dec_timer(&vars->sound_timer)) {
                Moby_PlaySound(PAD_SOUND_TICK, 0, (int)moby);
                vars->sound_timer = scale_ticks(45) < scale_ticks(5) + vars->timer / scale_ticks(40)
                                        ? scale_ticks(45)
                                        : scale_ticks(5) + vars->timer / scale_ticks(40);
            }
        }
    }

    switch (moby->state) {
        case PAD_STARTS:
            set_moby_color(moby, PAD_GREY);
            set_group_command(moby->group, 0);
            set_moby_list_state(moby->group, PAD_WAITS);
            break;
        case PAD_WAITS:
            vars->is_pressed = 0;
            set_moby_color(moby, PAD_GREY);
            if (is_stepped_on) {
                if (vars->seconds > 0)
                    vars->timer = scale_ticks(vars->seconds * 60);
                else
                    vars->timer = scale_ticks(900);
                one = 1;
                set_moby_color(moby, PAD_GREEN);
                vars->is_pressed = one;
                set_group_command(moby->group, 0);
                moby->command = one;
                Moby_PlaySound(PAD_SOUND_PRESSED, 0, (int)moby);
                set_moby_list_state(moby->group, PAD_FIRST_PRESSED);
            }
            break;
        case PAD_FIRST_PRESSED:
            moby->state = PAD_WAITS_FOR_SECOND;
            break;
        case PAD_WAITS_FOR_SECOND:
            if (is_stepped_on) {
                vars->is_pressed = 1;
                set_moby_color(moby, PAD_GREEN);
                Moby_PlaySound(PAD_SOUND_PRESSED, 0, (int)moby);
                set_moby_list_state(moby->group, PAD_SECOND_PRESSED);
            }
            break;
        case PAD_SECOND_PRESSED:
            moby->state = PAD_WAITS_FOR_THIRD;
            break;
        case PAD_WAITS_FOR_THIRD:
            if (is_stepped_on) {
                vars->is_pressed = 1;
                set_moby_color(moby, PAD_GREEN);
                set_moby_list_state(moby->group, PAD_ALL_PRESSED);
                Moby_PlaySound(PAD_SOUND_DONE, 0, (int)moby);
            }
            break;
        case PAD_ALL_PRESSED:
            vars->blink_timer = scale_ticks(20);
            vars->is_green = 0;
            set_moby_color(moby, PAD_LIGHT_GREEN);
            moby->state = PAD_IS_DONE;
            break;
        case PAD_IS_DONE:
            if (moby->mission != MISSION_NONE) {
                if (saved_mission_state_r[moby->mission + (g_current_level_index_gp << 4)] != MISSION_DONE)
                    mission_set_done(moby->mission);
            }
            if (FastDecTimer(&vars->blink_timer)) {
                vars->blink_timer = scale_ticks(20);
                switch (vars->is_green) {
                    case 0:
                        set_moby_color(moby, PAD_GREEN);
                        vars->is_green = 1;
                        break;
                    case 1:
                        set_moby_color(moby, PAD_WHITE);
                        vars->is_green = 0;
                        break;
                    case 2 ... 5: /* never */
                        vars->is_green = 0;
                        break;
                }
            }
            break;
        case PAD_TIME_IS_OVER:
            set_moby_color(moby, PAD_GREY);
            moby->command = 0;
            moby->state = PAD_WAITS;
            break;
        case PAD_IS_OFF:
            break;
    }
}

/* ---- Doors and bridges ---- */

/* Moby.state of a door or a bridge */
enum SlideState {
    SLIDE_STARTS = 0,
    SLIDE_IS_HOME = 1, /* a door is shut */
    SLIDE_GOES = 2,
    SLIDE_IS_AWAY = 3, /* a door is open */
    SLIDE_RETURNS = 4,
    SLIDE_IS_OFF = 5 /* nothing found sets it */
};

/* The vars of a door, and the second part of those of a bridge. RiserVars in l07_umbris/scene_mobys_and_trails.c is the
   same with one more number. */
typedef struct SlideVars {
    f32 home[3]; /* 0x00 */
    f32 way; /* 0x0C how far it is from the other end; only set from SLIDE_GOES on */
    s32 trigger; /* 0x10 the moby in level_mobys that it looks at, -1 none */
    u32 go_state; /* 0x14 Moby.state of that when it goes */
    u32 return_state; /* 0x18 and when it comes back */
    f32 offset[3]; /* 0x1C to the other end, in its own directions */
    f32 go_speed; /* 0x28 per second */
    f32 return_speed; /* 0x2C */
    s32 move_sound; /* 0x30 of its own class, -1 none */
    s32 stop_sound; /* 0x34 */
    s32 indicator; /* 0x38 in umbris_indicator_states: 1 for a door that opens, 1 for a bridge that is there; -1 none */
} SlideVars;

typedef struct BridgeVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 how it moved in this frame, for who stands on it */
    SlideVars slide; /* 0xA0 */
} BridgeVars;
typedef char bridge_vars_size[(sizeof(BridgeVars) == 224) ? 1 : -1];

/* A wing of a door: slides open when its trigger is in go_state, is gone or never was, and shut when that is in
   return_state. It can turn round on the way. When its mission is done it stays open.
   BUG: both ends mix up the sounds: the open one asks for stop_sound and plays move_sound, the shut one asks for
   move_sound and plays stop_sound. bridge_update does the same. */
void door_update(Moby *moby) {
    SlideVars *vars = (SlideVars *)moby->pvars;
    Moby *trigger;
    Vec4 way;
    Vec4 step;
    f32 whole_way;
    u8 state;

    if (moby->mission != MISSION_NONE &&
        saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE)
        vars->trigger = -1;

    state = moby->state;
    switch (state) {
        case SLIDE_STARTS:
            qcopy(vars->home, &moby->pos);
            if (vars->indicator != -1)
                umbris_indicator_states[vars->indicator] = 0;
            moby->state = SLIDE_IS_HOME;
            vars->way = 0;
            return;
        case SLIDE_IS_HOME:
            if (vars->indicator != -1)
                umbris_indicator_states[vars->indicator] = 0;
            if (vars->trigger != -1) {
                trigger = &level_mobys[vars->trigger];
                if (trigger != 0 && trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED &&
                    trigger->state != vars->go_state)
                    return;
            }
            step.q = 0;
            step.f[0] = vars->offset[0];
            step.f[1] = vars->offset[1];
            step.f[2] = vars->offset[2];
            way.q = step.q;
            vars->way = FastVecLength(&way);
            if (vars->move_sound != -1)
                Moby_PlaySound(vars->move_sound, 0, (int)moby);
            moby->state = SLIDE_GOES;
            return;
        case SLIDE_GOES:
            if (vars->indicator != -1)
                umbris_indicator_states[vars->indicator] = 1;
            if (vars->trigger != -1) {
                trigger = &level_mobys[vars->trigger];
                if (trigger != 0 && trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED &&
                    trigger->state == vars->return_state) {
                    if (vars->move_sound != -1)
                        Moby_PlaySound(vars->move_sound, 0, (int)moby);
                    moby->state = SLIDE_RETURNS;
                    return;
                }
            }
            step.q = 0;
            step.f[0] = vars->offset[0];
            step.f[1] = vars->offset[1];
            step.f[2] = vars->offset[2];
            way.q = step.q;
            transform_vector_by_basis(&way, &way, &moby->rot_row0);
            vec_scale_to_length(&step, &way, vars->go_speed * g_frame_time);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            vars->way -= vars->go_speed * g_frame_time;
            if (!(vars->way < 0.0f))
                return;
            FastVecAdd(&moby->pos, vars->home, &way);
            vars->way = 0.0f;
            moby->state = SLIDE_IS_AWAY;
            if (vars->stop_sound != -1)
                Moby_PlaySound(vars->move_sound, 0, (int)moby);
            return;
        case SLIDE_IS_AWAY:
            if (vars->indicator != -1)
                umbris_indicator_states[vars->indicator] = 1;
            if (vars->trigger == -1)
                return;
            trigger = &level_mobys[vars->trigger];
            if (trigger == 0 || trigger->state == MOBY_FREE || trigger->state == MOBY_DELETED ||
                trigger->state != vars->return_state)
                return;
            vars->way = 0;
            if (vars->move_sound != -1)
                Moby_PlaySound(vars->move_sound, 0, (int)moby);
            moby->state = SLIDE_RETURNS;
            return;
        case SLIDE_RETURNS:
            if (vars->indicator != -1)
                umbris_indicator_states[vars->indicator] = 0;
            if (vars->trigger == -1 || (trigger = &level_mobys[vars->trigger]) == 0 || trigger->state == MOBY_FREE ||
                trigger->state == MOBY_DELETED || trigger->state == vars->go_state) {
                if (vars->move_sound != -1)
                    Moby_PlaySound(vars->move_sound, 0, (int)moby);
                moby->state = SLIDE_GOES;
            } else {
                step.q = 0;
                step.f[0] = vars->offset[0];
                step.f[1] = vars->offset[1];
                step.f[2] = vars->offset[2];
                way.q = step.q;
                whole_way = FastVecLength(&way);
                vec_scale_to_length(&way, &way, -(vars->return_speed * g_frame_time));
                transform_vector_by_basis(&step, &way, &moby->rot_row0);
                FastVecAdd(&moby->pos, &moby->pos, &step);
                vars->way += vars->return_speed * g_frame_time;
                if (!(whole_way < vars->way))
                    return;
                qcopy(&moby->pos, vars->home);
                if (vars->move_sound != -1)
                    Moby_PlaySound(vars->stop_sound, 0, (int)moby);
                if (vars->indicator != -1)
                    umbris_indicator_states[vars->indicator] = 0;
                moby->state = SLIDE_IS_HOME;
            }
            break;
        case SLIDE_IS_OFF:
        default:
            return;
    }
}

/* A piece of a bridge: like the doors, but it also takes along who stands on it, and its indicator only changes at the
   ends.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b1e48.c, FUN_L07_0031aee0. */
void bridge_update(Moby *moby) {
    BridgeVars *vars = (BridgeVars *)moby->pvars;
    Moby *trigger;
    f32 moved[4];
    f32 old_rot[4];
    Vec4 way;
    Vec4 step;
    f32 whole_way;
    u8 state;

    FastVecScale(moved, &moby->pos, -1.0f);
    qcopy(old_rot, &moby->rot);

    if (moby->mission != MISSION_NONE &&
        saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE)
        vars->slide.trigger = -1;

    state = moby->state;
    switch (state) {
        case SLIDE_STARTS:
            qcopy(vars->slide.home, &moby->pos);
            if (vars->slide.indicator != -1)
                umbris_indicator_states[vars->slide.indicator] = 0;
            moby->state = SLIDE_IS_HOME;
            vars->slide.way = 0;
            break;
        case SLIDE_IS_HOME:
            if (vars->slide.trigger != -1) {
                trigger = &level_mobys[vars->slide.trigger];
                if (trigger != 0 && trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED &&
                    trigger->state != vars->slide.go_state)
                    break;
            }
            step.q = 0;
            step.f[0] = vars->slide.offset[0];
            step.f[1] = vars->slide.offset[1];
            step.f[2] = vars->slide.offset[2];
            way.q = step.q;
            vars->slide.way = FastVecLength(&way);
            if (vars->slide.move_sound != -1)
                Moby_PlaySound(vars->slide.move_sound, 0, (int)moby);
            moby->state = SLIDE_GOES;
            break;
        case SLIDE_GOES:
            if (vars->slide.trigger != -1) {
                trigger = &level_mobys[vars->slide.trigger];
                if (trigger != 0 && trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED &&
                    trigger->state == vars->slide.return_state) {
                    if (vars->slide.move_sound != -1)
                        Moby_PlaySound(vars->slide.move_sound, 0, (int)moby);
                    moby->state = SLIDE_RETURNS;
                    break;
                }
            }
            step.q = 0;
            step.f[0] = vars->slide.offset[0];
            step.f[1] = vars->slide.offset[1];
            step.f[2] = vars->slide.offset[2];
            way.q = step.q;
            transform_vector_by_basis(&way, &way, &moby->rot_row0);
            vec_scale_to_length(&step, &way, vars->slide.go_speed * g_frame_time);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            vars->slide.way -= vars->slide.go_speed * g_frame_time;
            if (vars->slide.way < 0.0f) {
                FastVecAdd(&moby->pos, vars->slide.home, &way);
                vars->slide.way = 0.0f;
                if (vars->slide.indicator != -1)
                    umbris_indicator_states[vars->slide.indicator] = 1;
                moby->state = SLIDE_IS_AWAY;
                if (vars->slide.stop_sound != -1)
                    Moby_PlaySound(vars->slide.move_sound, 0, (int)moby);
            }
            break;
        case SLIDE_IS_AWAY:
            if (vars->slide.trigger != -1) {
                trigger = &level_mobys[vars->slide.trigger];
                if (trigger != 0 && trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED &&
                    trigger->state == vars->slide.return_state) {
                    vars->slide.way = 0;
                    if (vars->slide.move_sound != -1)
                        Moby_PlaySound(vars->slide.move_sound, 0, (int)moby);
                    moby->state = SLIDE_RETURNS;
                }
            }
            break;
        case SLIDE_RETURNS:
            if (vars->slide.trigger == -1 || (trigger = &level_mobys[vars->slide.trigger]) == 0 ||
                trigger->state == MOBY_FREE || trigger->state == MOBY_DELETED ||
                trigger->state == vars->slide.go_state) {
                if (vars->slide.move_sound != -1)
                    Moby_PlaySound(vars->slide.move_sound, 0, (int)moby);
                moby->state = SLIDE_GOES;
            } else {
                step.q = 0;
                step.f[0] = vars->slide.offset[0];
                step.f[1] = vars->slide.offset[1];
                step.f[2] = vars->slide.offset[2];
                way.q = step.q;
                whole_way = FastVecLength(&way);
                vec_scale_to_length(&way, &way, -(vars->slide.return_speed * g_frame_time));
                transform_vector_by_basis(&step, &way, &moby->rot_row0);
                FastVecAdd(&moby->pos, &moby->pos, &step);
                vars->slide.way += vars->slide.return_speed * g_frame_time;
                if (whole_way < vars->slide.way) {
                    qcopy(&moby->pos, vars->slide.home);
                    if (vars->slide.move_sound != -1)
                        Moby_PlaySound(vars->slide.stop_sound, 0, (int)moby);
                    if (vars->slide.indicator != -1)
                        umbris_indicator_states[vars->slide.indicator] = 0;
                    moby->state = SLIDE_IS_HOME;
                }
            }
            break;
        case SLIDE_IS_OFF:
            break;
    }
    FastVecAdd(moved, moved, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, moved, old_rot, &moby->rot);
}
