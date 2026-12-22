/* What the hero does next when a move is over or a button is pressed on the ground: small moves while standing still,
   the end of a jump or a rail, Cross while crouched. Starts at 0x002297E0.

   The Hologuise, Clank and Giant Clank do not come here. docs/game/hero_motion.md tells how it fits together. */
#include "common.h"
#include "enums/item_id.h"
#include "structs/vector.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyutil.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/hero_motion.h"
#include "asm_functions/executable.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/frame_counts.h"
#include "structs/pad.h"
#include "structs/collision.h"
#include "structs/moby_anim.h"
#include "enums/hero_anim.h"
#include "structs/item_def.h"
#include "structs/hero_views.h"
#include "enums/ground_type.h"

extern ItemDef item_defs[] NOT_SDA;
extern CollisionHit coll_hit_result;
extern Hero g_hero;
extern int pad_held;

extern HeroIdleFidget idle_fidgets[] NOT_SDA;
extern int g_current_level_index MACRO_ADDR;

/* Rows of idle_fidgets that have rules of their own. Rows 0 and 1 are HERO_ANIM 1 and 2; row 2 never comes (data). */
#define FIDGET_COUNT 5
#define FIDGET_HOVEN 3 /* HERO_ANIM 83, in the open on Hoven */
#define FIDGET_HURT 4 /* HERO_ANIM 90, with one health left */

/* Picks what the hero does while standing still, now and then: 1 with its row in index, or 0 for nothing this frame.
   Each row comes once in `interval` seconds on average, and not again for `wait` seconds.
   With one health left it is always the hurt one, at one in three each time their animation starts over. The one for
   Hoven needs open sky, 8 units up, and not the RYNO in the hand. */
int pick_idle_fidget(int *index) {
    int choices[20];
    Vec4 sky;
    Vec4 body;
    HeroIdleFidget *row;
    Vec4 *body_p, *sky_p;
    int i, held, allowed, k;
    int *next;
    HeroIdleFidget *rows;
    float chance, roll;

    allowed = 0;
    if (g_hero.fidget_cooldown != 0)
        return 0;
    if (g_hero.health.hp == 1) {
        *index = FIDGET_HURT;
        if (idle_fidgets[FIDGET_HURT].wait_timer != 0)
            return 0;
        if (!(g_hero.anim_flags & MOBY_ANIM_LOOPED))
            return 0;
        return random_float_between(0.0f, 1.0f) < 0.33f;
    }
    i = 0;
    body_p = &body;
    sky_p = &sky;
    next = choices;
    for (; i < FIDGET_COUNT; i++) {
        rows = idle_fidgets;
        row = &rows[i];
        if (row->wait_timer != 0)
            continue;
        if (row->interval == 0.0f)
            continue;
        held = hero_slot_item_id(0);
        if (row->item_id != -1 && row->item_id != held)
            continue;
        if (row->is_state != 0 && ((int)g_hero.ground_moby) != 0)
            continue;
        if (i == FIDGET_HOVEN) {
            if (g_current_level_index != LEVEL_HOVEN)
                continue;
            if (hero_slot_item_id(0) == ITEM_RYNO)
                continue;
            qcopy(body_p, &g_hero.motion.body_center);
            qcopy(sky_p, body_p);
            sky.f[2] += 8.0f;
            if (coll_line(body_p, sky_p, COLL_NO_SHAPES, (int)g_hero.moby, 0))
                continue;
        }
        if (i == FIDGET_HURT) {
            if (g_hero.state.prev_control_mode != HERO_MODE_RUN)
                continue;
            if (scale_ticks(50) < g_hero.state_timer)
                continue;
            if (g_hero.health.hp >= 2)
                continue;
        }
        *next = i;
        allowed++;
        next++;
    }
    if (allowed == 0)
        return 0;
    chance = 0.0f;
    for (i = 0; i < allowed; i++) {
        HeroIdleFidget *choice = &idle_fidgets[choices[i]];
        chance += 1.0f / (float)(int)(scale_frames(choice->interval) * 60.0f);
    }
    roll = random_float_between(0.0f, 1.0f);
    if (roll < chance) {
        for (k = 0; k < allowed; k++) {
            int picked = choices[k];
            HeroIdleFidget *choice;
            *index = picked;
            choice = &idle_fidgets[picked];
            chance -= 1.0f / (float)(int)(scale_frames(choice->interval) * 60.0f);
            if (chance < roll)
                break;
        }
        return 1;
    }
    return 0;
}

extern void stick_target_v(int, float) __asm__("func_L00_00211F80");

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_s SDATA(g_frame_time); /* KEPT: read through the gp here */
extern int hero_run_step_start_frames_1 MACRO_ADDR;

/* What the hero does when a move ends on the ground: slide on ice, crouch while R1 or R2 is held, run when the stick
   is pushed, stop when they are still fast, or stand still once they have been on the ground for a while. Run and
   stop start with their own blend, so that the end of the move flows into them.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00229010.c, FUN_L00_002293a8. */
void update_hero_locomotion_state(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_stand_or_run.inc"
#undef HERO_LEVEL
}

extern unsigned char gHaveHeliPack NOT_SDA;

extern int HeroEnterMoveState_b(int, int) __asm__("func_L00_00222B80");

/* Cross while crouched. With R1 or R2 still held and the stick just pushed: the high jump. Else what the pack on the
   back does: with the stick pushed forward and no wall near, the Heli-Pack jumps far (HERO_STATE_PACK_JUMP) and the
   Thruster-Pack makes its long jump; without the stick they go up. Without a pack, or without the use of it, a plain
   jump. Returns 1 when it took the press.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00229010.c, FUN_L00_00229660. */
int hero_handle_jump_press(void) {
    int flick_window, buffer, cross_buffer;
    int state;
    if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP) {
        return 0;
    }
    flick_window = get_hero_high_jump_input_window_frames();
    buffer = scale_ticks(5);
    if ((pad_held & (PAD_R2 | PAD_R1)) != 0 && flick_window > 0 &&
        check_pad_press_separation(PAD_CROSS, PAD_MOVE, buffer + flick_window, flick_window) != 0) {
        state = HERO_STATE_HIGH_JUMP;
    found:
        HeroEnterMoveState(state, 1);
        return 1;
    }
    cross_buffer = scale_ticks(9);
    if (scale_ticks(6) < g_hero.state_timer) {
        if (pad_pressed_within(PAD_CROSS, cross_buffer, 0) == 0) {
            return 0;
        }
        if (hero_slot_item_id(3) == ITEM_HELI_PACK && gHaveHeliPack != 0 && g_hero.pack_disabled == 0 &&
            (2.5f < g_hero.wall_probe_distance || g_hero.wall_normal_pitch < DEG(45)) &&
            0.7f < g_hero.stick_magnitude && g_frame_time * 0.9f < g_hero.motion.forward_speed) {
            state = HERO_STATE_PACK_JUMP;
            goto found;
        }
        if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
            if (g_hero.pack_disabled == 0 && 0.7f < g_hero.stick_magnitude &&
                (2.5f < g_hero.wall_probe_distance || g_hero.wall_is_crate != 0) &&
                g_frame_time * 0.9f < g_hero.motion.forward_speed) {
                if (g_hero.long_jump_lockout != 0) {
                    return 1;
                }
                state = HERO_STATE_PACK_LONG_JUMP;
                goto found;
            }
        }
        if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
            if (g_hero.pack_disabled == 0) {
                state = HERO_STATE_THRUSTER_JUMP;
                goto found;
            }
        }
        if (hero_slot_item_id(3) == ITEM_HELI_PACK) {
            if (g_hero.pack_disabled == 0 && gHaveHeliPack != 0) {
                state = HERO_STATE_HELI_JUMP;
                goto found;
            }
        }
        HeroEnterMoveState_b(HERO_STATE_JUMP, 1);
        return 1;
    }
    return 0;
}

/* Whether the ground goes on a little ahead of the moving hero: from one unit lower to 0.37 higher, three quarters
   of their radius in front. Only while they move, and forward within 30 degrees. */
int hero_has_ground_ahead(void) {
    Vec4A above, below;
    float off_course, rise;
    if (g_hero.motion.flat_speed < g_hero.capsule_radius / (float)scale_ticks(20))
        return 0;
    off_course = FastDiffRots(fast_atan2(g_hero.motion.displacement.f[0], g_hero.motion.displacement.f[1]),
                              g_hero.motion.rot.f[2]);
    if (DEG(30) < off_course)
        return 0;
    qcopy(&above, &g_hero.motion.pos);
    above.x += FastCos(g_hero.motion.rot.f[2]) * g_hero.capsule_radius * 0.75f;
    above.y += FastSin(g_hero.motion.rot.f[2]) * g_hero.capsule_radius * 0.75f;
    qcopy(&below, &above);
    above.z += 0.47f;
    below.z -= 1.0f;
    if (coll_line(&above, &below, COLL_NO_SHAPES, *(int *)&g_hero.moby, 0)) {
        rise = coll_hit_result.point.f[2] - g_hero.motion.pos.f[2];
        if (rise < 0.37f && -1.0f < rise)
            return 1;
        return 0;
    }
    return 0;
}

/* Lets the hero stand holding the item that they have just used, in its own pose (ItemDef.idle_anim). Returns 0 when
   there is no such item, when they changed it, or when they cannot stand still now. */
int try_start_hero_item_idle_animation(void) {
    if (g_hero.item_anim_active != 0 && g_hero.item_anim_held != 0 && g_hero.item_near_wall == 0) {
        int item = hero_slot_item_id(0);
        int pose;
        if (item != g_hero.item_anim_item_id) {
            cancel_hero_item_animation();
            return 0;
        }
        pose = item_defs[item].idle_anim;
        if (HeroEnterMoveState(HERO_STATE_IDLE, 0) == 0)
            return 0;
        set_hero_animation(pose, 0, (float)scale_ticks(11));
        if (*(int *)&g_hero.held_item_anim_blend[0] != 0)
            g_hero.item_anim_fade = 1;
        g_hero.item_hold_anim = pose;
        return 1;
    }
    return 0;
}
