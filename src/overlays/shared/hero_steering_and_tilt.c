/* Turning, tilting and leaning of the hero, and how they slide. Starts at 0x00214D60.

   - hero_move_state_velocity: what the horizontal speed does in each kind of jump and fall.
   - Lean: the joints of the hero, of Clank and of the pack bend into a turn. They only set targets of
     hero_joint_eases for this frame; hero_idle_and_animation.c eases the joints there.
   - Tilt: update_hero_tilt stands the hero upright, or square on the ground where gravity can change.
   - Sliding: update_hero_planar_movement_velocity is the movement on slippery ground, and
     stop_hero_motion_without_forward_support keeps an attack from carrying the hero over an edge.
   - The hero's sounds, putting the hero somewhere at once, and the throw of the wrench.

   Speeds are per frame: g_frame_time * 5.9f is 5.9 units a second, g_frame_time_sq * 20.0f an acceleration of 20 units
   a second squared. docs/game/hero_motion.md tells how it fits together. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "pvars/wrench.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/moby/mobyutil.h"
#include "game/audio/stream.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/hero_motion.h"
#include "asm_functions/executable.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/moby_ground_collision.h"
#include "structs/hero_speed_step.h"
#include "structs/pad.h"
#include "structs/collision.h"
#include "structs/camera.h"
#include "enums/cheat.h"
#include "enums/ground_type.h"

#define HERO_RUN_SPEED 5.9f /* units a second, while sliding; on firm ground it is 5.7 (hero_speed_steps) */
#define HERO_SOUND_SLOTS 8 /* Hero.sound_slots, delayed_sounds */
#define VOICE_NONE -1

/* yaw_error is how far the hero still has to turn, in radians. The lean grows with it up to here, about 80 degrees. */
#define LEAN_TURN_MAX 1.4f

extern CollisionHit coll_hit_result;
extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern Hero g_hero;
extern struct HeroEase hero_joint_eases[];
extern HeroSpeedStep hero_speed_steps[];

extern void stick_target_v(int, float) __asm__("func_L00_00211F80");

extern int play_hero_sound(int, int);

extern int g_current_level_index MACRO_ADDR;

/* The speed over the ground and the turning, for each kind of jump and fall that has its own.
   l12_hero_move_state_velocity (help_002284A8.c, adapted from Lombyte's project (GPL-3.0), FUN_L12_00235c08)
   instruction for instruction, plus the state 0x4C arm. Lombyte's own version is FUN_L00_00214658. */
void hero_move_state_velocity(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_move_velocity.inc"
#undef HERO_LEVEL
}

/* Picks where a wrench attack goes: at the best target within range of the hero's yaw, or of the stick when it is
   held more than half. Without a target it goes straight that way. So it does when an earlier call of this attack has
   found one and the stick is let go. heading_locked means the stick has already picked the direction of this attack.
   */
void update_hero_target_heading(float range, float max_angle, float max_height) {
    float yaw;
    Moby *target;

    if (g_hero.heading_locked == 0) {
        yaw = g_hero.motion.rot.f[2];
        if (g_hero.stick_magnitude > 0.5f) {
            stick_target_v(0, 1.0f);
            yaw = g_hero.motion.move_yaw;
            g_hero.heading_locked = 1;
            g_hero.melee_target = 0;
        }
        target = find_best_hero_heading_target(range, yaw, max_angle, max_height);
        if (target != 0 && (g_hero.melee_target == 0 || g_hero.heading_locked != 0)) {
            g_hero.attack_target_yaw =
                fast_atan2(target->pos.x - g_hero.motion.pos.f[0], target->pos.y - g_hero.motion.pos.f[1]);
            g_hero.melee_target = target;
        } else {
            g_hero.attack_target_yaw = yaw;
        }
    }
}
extern f32 g_frame_scale_sq MACRO_ADDR;

/* ---- Joints that lean ---- */

/* On a wall with the Magneboots, bends the neck, the head and the tail toward the real down, so that one sees which
   way they would fall. `down` is the real down as the hero sees it: x ahead, y left, z up. The neck bends by up to
   limit, less while the hero is busy, and the head a little the other way; the tail hangs, and stands up along the
   back (70 to 80 degrees) when the hero is upside down.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00214658.c, FUN_L00_00214fe8. */
void bend_hero_to_real_down(void) {
    Vec4 down;
    f32 limit, x, y, pitch, z, lean;
    if (g_hero.magnet_mode == 0)
        return;
    down.q = 0;
    down.f[2] = -1.0f;
    transform_vector(&down, &down, g_hero.inv_rot_matrix);
    set_hero_neck_ease(g_frame_scale_sq * 0.013f, g_frame_scale_sq * 0.3f);
    limit = DEG(25);
    if (g_hero.state.current == HERO_STATE_MAGNET_RUN)
        limit = DEG(17);
    else if (g_hero.state.current == HERO_STATE_MAGNET_ATTACK)
        limit = DEG(5);
    else if (g_hero.state.current == HERO_STATE_MAGNET_JUMP || g_hero.state.current == HERO_STATE_CROUCH)
        limit = DEG(11);
    if (g_hero.ground_moby != 0 && DEG(9) < limit)
        limit = DEG(9);
    x = down.f[0] * DEG(40);
    if (limit < x)
        x = limit;
    else if (x < -limit)
        x = -limit;
    hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = x;
    hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = -x * 0.5f;
    /* Keep the independent scalar reloads used by retail. */
    y = -down.f[1] * DEG(40);
    if (limit < y)
        y = limit;
    else if (y < -limit)
        y = -limit;
    hero_joint_eases[HERO_JOINT_NECK].rot_target.f[0] = y;
    hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[0] = -y * 0.25f;
    x = -down.f[0] * DEG(70);
    if (0.99483764f < x)
        x = 0.99483764f;
    if (x < -DEG(7))
        x = -DEG(7);
    if (0.85f < down.f[2]) {
        if (x < DEG(80))
            x = DEG(80);
    } else if (0.5f < down.f[2]) {
        if (x < DEG(70))
            x = DEG(70);
    }
    pitch = x;
    y = down.f[1] * DEG(70);
    hero_joint_eases[HERO_JOINT_TAIL_1].rot_target.f[1] = pitch * 0.57f;
    hero_joint_eases[HERO_JOINT_TAIL_2].rot_target.f[1] = pitch * 0.5f;
    hero_joint_eases[HERO_JOINT_TAIL_4].rot_target.f[1] = pitch * 0.35f;
    hero_joint_eases[HERO_JOINT_TAIL_3].rot_target.f[1] = pitch * 0.5f;
    if (DEG(70) < y)
        y = DEG(70);
    else if (y < -DEG(70))
        y = -DEG(70);
    z = y;
    hero_joint_eases[HERO_JOINT_TAIL_4].rot_target.f[0] = z;
    lean = z * 0.7f;
    hero_joint_eases[HERO_JOINT_TAIL_1].rot_target.f[0] = lean;
    hero_joint_eases[HERO_JOINT_TAIL_2].rot_target.f[0] = lean;
    hero_joint_eases[HERO_JOINT_TAIL_3].rot_target.f[0] = lean;
}
extern f32 g_frame_time MACRO_ADDR;

/* Bends the neck, the head, the body and the tail into the turn while Ratchet runs, glides or jumps. All follow
   yaw_error, how far they still have to turn: the head looks ahead into the turn, the body leans in (more with
   speed), and the tail swings the other way. The four calls in a row set how fast the first four joints ease. Floating
   on the Thruster-Pack also leans the way they drift.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00215340.c, FUN_L00_00215340. */
void adjust_hero_pose_targets_from_motion(void) {
    f32 run_turn, run_back, speed, walk_bend, drift, drift_yaw;
    f32 walk_turn, walk_back;
    f32 glide_turn, lean, head_turn, nod;
    f32 air_turn;

    if (g_hero.state.current == HERO_STATE_RUN) {
        set_hero_base_ease(0.04f, 0.2f);
        set_hero_neck_ease(0.04f, 0.2f);
        set_hero_head_base_ease(0.04f, 0.2f);
        set_hero_head_ease(0.02f, 0.2f);
        if (g_hero.state.step == STEP_RUNNING) {
            run_turn = g_hero.motion.yaw_error;
            if (LEAN_TURN_MAX < run_turn)
                run_turn = LEAN_TURN_MAX;
            else if (run_turn < -LEAN_TURN_MAX)
                run_turn = -LEAN_TURN_MAX;
            run_back = -run_turn;
            hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = run_back * 0.14f;
            speed = g_hero.motion.flat_speed / (g_frame_time * 5.7f);
            if (1.0f < speed)
                speed = 1.0f;
            if (speed < 0.0f)
                speed = 0.0f;
            hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = run_back * 0.14f * speed;
            hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = run_turn * 0.16f;
            hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[0] = run_turn * -0.12f;
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = run_turn * 0.65f;
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = absolute_float(run_turn) * -0.15f;
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[0] = absolute_float(run_turn) * 0.16f;
            hero_joint_eases[HERO_JOINT_TAIL_1].rot_target.f[2] = run_back * 0.35f;
            hero_joint_eases[HERO_JOINT_TAIL_2].rot_target.f[2] = run_back * 0.3f;
            hero_joint_eases[HERO_JOINT_TAIL_3].rot_target.f[2] = run_back * 0.3f;
            hero_joint_eases[HERO_JOINT_TAIL_4].rot_target.f[2] = run_back * 0.3f;
            hero_joint_eases[HERO_JOINT_TAIL_1].rot_target.f[1] = absolute_float(run_turn) * 0.35f;
            hero_joint_eases[HERO_JOINT_TAIL_2].rot_target.f[1] = absolute_float(run_turn) * 0.2f;
        } else {
            walk_turn = g_hero.motion.yaw_error * 0.5f;
            if (0.8f < walk_turn)
                walk_turn = 0.8f;
            else if (walk_turn < -0.8f)
                walk_turn = -0.8f;
            walk_turn = walk_turn * absolute_float(walk_turn) * 1.25f;
            hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = walk_turn;
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = walk_turn;
            walk_bend = absolute_float(walk_turn);
            walk_back = -walk_turn;
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = walk_bend * 0.25f;
            hero_joint_eases[HERO_JOINT_TAIL_1].rot_target.f[2] = walk_back * 0.35f;
            hero_joint_eases[HERO_JOINT_TAIL_2].rot_target.f[2] = walk_back * 0.3f;
            hero_joint_eases[HERO_JOINT_TAIL_3].rot_target.f[2] = walk_back * 0.3f;
            hero_joint_eases[HERO_JOINT_TAIL_4].rot_target.f[2] = walk_back * 0.3f;
        }
    } else if (g_hero.state.current == HERO_STATE_PACK_GLIDE || g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
        set_hero_base_ease(0.008f, 0.08f);
        set_hero_neck_ease(0.015f, 0.08f);
        set_hero_head_base_ease(0.015f, 0.08f);
        set_hero_head_ease(0.008f, 0.1f);
        glide_turn = g_hero.motion.yaw_error * 1.6f;
        if (1.25f < glide_turn)
            glide_turn = 1.25f;
        else if (glide_turn < -1.25f)
            glide_turn = -1.25f;
        if (g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
            glide_turn = g_hero.motion.yaw_error * 0.8f;
            if (1.1f < glide_turn)
                glide_turn = 1.1f;
            else if (glide_turn < -1.1f)
                glide_turn = -1.1f;
        }
        lean = -glide_turn * 0.52f;
        hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = lean;
        if (0.28f < lean)
            hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = 0.28f;
        else if (lean < -0.28f)
            hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = -0.28f;
        head_turn = glide_turn * 1.2f;
        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = head_turn;
        hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = glide_turn * 0.58f;
        hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[0] = glide_turn * -0.28f;
        if (0.6f < head_turn)
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = 0.6f;
        else if (head_turn < -0.6f)
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = -0.6f;
        nod = absolute_float(glide_turn) * 0.2f;
        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = nod;
        if (0.2f < nod)
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = 0.2f;
        else if (nod < -0.2f)
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = -0.2f;
        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[0] = absolute_float(glide_turn) * 0.16f;
        if (g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
            if (g_frame_time * 0.5f < g_hero.motion.flat_speed) {
                drift_yaw = FastSubRots(fast_atan2(g_hero.motion.displacement.f[0], g_hero.motion.displacement.f[1]),
                                        g_hero.motion.rot.f[2]);
                drift = g_hero.motion.flat_speed * 3.0f;
                hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = -FastSin(drift_yaw) * drift;
                hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] = FastCos(drift_yaw) * drift;
                if (DEG(25) < hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0])
                    hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = DEG(25);
                else if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] < -DEG(25))
                    hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = -DEG(25);
                if (DEG(25) < hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1])
                    hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] = DEG(25);
                else if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] < -DEG(25))
                    hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] = -DEG(25);
            }
            hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] =
                FastAddRots(hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1], -DEG(7));
        }
        hero_joint_eases[HERO_JOINT_TAIL_1].rot_target.f[2] = -glide_turn * 0.35f;
        hero_joint_eases[HERO_JOINT_TAIL_2].rot_target.f[2] = -glide_turn * 0.3f;
        hero_joint_eases[HERO_JOINT_TAIL_3].rot_target.f[2] = -glide_turn * 0.3f;
        hero_joint_eases[HERO_JOINT_TAIL_4].rot_target.f[2] = -glide_turn * 0.3f;
    } else if (g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_JUMP) {
        set_hero_base_ease(0.04f, 0.2f);
        set_hero_neck_ease(0.04f, 0.2f);
        set_hero_head_base_ease(0.04f, 0.2f);
        set_hero_head_ease(0.02f, 0.2f);
        air_turn = g_hero.motion.yaw_error;
        if (LEAN_TURN_MAX < air_turn)
            air_turn = LEAN_TURN_MAX;
        else if (air_turn < -LEAN_TURN_MAX)
            air_turn = -LEAN_TURN_MAX;
        hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = air_turn * 0.29f;
        hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[0] = air_turn * -0.27f;
        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = air_turn * 0.87f;
        hero_joint_eases[HERO_JOINT_TAIL_1].rot_target.f[2] = -air_turn * 0.35f;
        hero_joint_eases[HERO_JOINT_TAIL_2].rot_target.f[2] = -air_turn * 0.3f;
        hero_joint_eases[HERO_JOINT_TAIL_3].rot_target.f[2] = -air_turn * 0.3f;
        hero_joint_eases[HERO_JOINT_TAIL_4].rot_target.f[2] = -air_turn * 0.3f;
    }
}

/* As adjust_hero_pose_targets_from_motion, for Clank as the player: neck, head and body, while he runs, floats down
   (HERO_STATE_CLANK_GLIDE) or is in the air.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00214658.c, FUN_L00_00215b68. */
void update_hero_motion_response_parameters(void) {
    float turn, speed, back, air_turn, lean, head_turn, nod;

    if (g_hero.state.current == HERO_STATE_CLANK_RUN) {
        turn = g_hero.motion.yaw_error * 0.5f;
        if (0.7f < turn)
            turn = 0.7f;
        else if (turn < -0.7f)
            turn = -0.7f;
        turn = turn * absolute_float(turn) * 1.25f;
        speed = g_hero.motion.flat_speed / (g_frame_time * 3.0f);
        back = -turn;
        hero_joint_eases[CLANK_JOINT_BASE].rot_target.f[0] = back * 0.3f;
        if (1.0f < speed)
            speed = 1.0f;
        if (speed < 0.0f)
            speed = 0.0f;
        hero_joint_eases[CLANK_JOINT_NECK].rot_target.f[2] = turn;
        hero_joint_eases[CLANK_JOINT_BASE].rot_target.f[0] *= speed;
        hero_joint_eases[CLANK_JOINT_NECK].rot_target.f[0] = back * 0.35f;
        hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[2] = turn * 1.35f;
        hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[1] = absolute_float(turn) * 0.25f;
    } else if (g_hero.state.current == HERO_STATE_CLANK_GLIDE) {
        turn = g_hero.motion.yaw_error * 1.6f;
        if (1.25f < turn)
            turn = 1.25f;
        else if (turn < -1.25f)
            turn = -1.25f;
        lean = -turn * 0.52f;
        hero_joint_eases[CLANK_JOINT_BASE].rot_target.f[0] = lean;
        if (0.28f < lean)
            hero_joint_eases[CLANK_JOINT_BASE].rot_target.f[0] = 0.28f;
        else if (lean < -0.28f)
            hero_joint_eases[CLANK_JOINT_BASE].rot_target.f[0] = -0.28f;
        head_turn = turn * 1.7f;
        hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[2] = head_turn;
        hero_joint_eases[CLANK_JOINT_NECK].rot_target.f[2] = turn * 0.58f;
        if (0.7f < head_turn)
            hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[2] = 0.7f;
        else if (head_turn < -0.7f)
            hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[2] = -0.7f;
        nod = absolute_float(turn) * 0.2f;
        hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[1] = nod;
        if (0.2f < nod)
            hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[1] = 0.2f;
        else if (nod < -0.2f)
            hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[1] = -0.2f;
        hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[0] = absolute_float(turn) * 0.16f;
    } else if (g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_JUMP) {
        air_turn = g_hero.motion.yaw_error;
        if (LEAN_TURN_MAX < air_turn)
            air_turn = LEAN_TURN_MAX;
        else if (air_turn < -LEAN_TURN_MAX)
            air_turn = -LEAN_TURN_MAX;
        hero_joint_eases[CLANK_JOINT_NECK].rot_target.f[2] = air_turn * 0.29f;
        hero_joint_eases[CLANK_JOINT_HEAD].rot_target.f[2] = air_turn * 0.87f;
    }
}

extern u8 gCheats[] MACRO_ADDR;

/* Lets the pack on Ratchet's back, or Clank, swing to the outside of the turn while Ratchet runs, and lifts it a
   little off the back. unit turns level units into those of the pack's model. The cheat gives Clank his big head.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00214658.c, FUN_L00_00215ef8. */
void update_hero_lean_and_sway_parameters(void) {
    f32 unit;
    f32 turn;
    f32 lean;
    f32 sway;

    if (g_hero.items[3].moby2 == 0)
        return;
    if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0)
        hero_joint_eases[HERO_JOINT_PACK].scale = big_head_clank_scale;
    unit = 1024.0f / g_hero.items[3].moby2->scale;
    if (g_hero.state.current == HERO_STATE_RUN) {
        turn = g_hero.motion.yaw_error;
        hero_joint_eases[HERO_JOINT_PACK].accel = 0.02f;
        hero_joint_eases[HERO_JOINT_PACK].max_speed = 0.35f;
        if (turn > LEAN_TURN_MAX)
            turn = LEAN_TURN_MAX;
        else if (turn < -LEAN_TURN_MAX)
            turn = -LEAN_TURN_MAX;
        lean = -turn * 1.2f;
        if (lean > DEG(75))
            lean = DEG(75);
        else if (lean < -DEG(75))
            lean = -DEG(75);
        hero_joint_eases[HERO_JOINT_PACK].rot_target.f[2] = lean;
        sway = 0.1f; /* so it always ends at the 0.07 below */
        sway = absolute_float(turn) * sway + sway;
        if (sway > 0.07f)
            sway = 0.07f;
        hero_joint_eases[HERO_JOINT_PACK].pos_target.f[2] = sway * unit;
    }
}

/* ---- Tilting the whole hero ---- */

/* The pitch and the roll of `normal` seen from the hero's moby. */
void compute_rotated_vector_angles(Vec4 *normal, float *angles) {
    Vec4 matrix[4];
    Vec4 inverse[4];
    Vec4 local;
    qcopy(&local, normal);
    euler_to_matrix(matrix, &g_hero.moby->rot);
    matrix_from_basis_rows(inverse, matrix);
    transform_vector(&local, &local, inverse);
    angles[0] = fast_atan2(square_root(local.f[0] * local.f[0] + local.f[2] * local.f[2]), local.f[1]);
    angles[1] = -fast_atan2(local.f[2], local.f[0]);
}

extern float spring_angle_v(char *, char *, int, float, float, float, float) __asm__("func_L00_0025CCF0");

typedef struct {
    Vec4 row[4];
} HeroMatrix;

/* Tilts the hero so that their up goes to `up`, over the shortest way: around the axis that stands on both. matrix
   gets the new rotation. It goes there with a spring (stiffness, damping, max_speed) and turns the hero, or at once
   when rot_out is given, which then gets the angles in place of the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui_help_00214658.c, FUN_L00_00216130. */
void compute_hero_reference_tilt_rotation(Vec4 *up, HeroMatrix *matrix, float stiffness, float damping, float max_speed,
                                          void *rot_out) {
    HeroMatrix pitch_turn;
    HeroMatrix turn;
    Vec4 rot;
    Vec4 axis;
    float step;
    float cosine, angle, pitch, yaw;

    step = 0.0f;
    *matrix = *(HeroMatrix *)&g_hero;
    cosine = FastVecDot(up, &matrix->row[2]);
    angle = fast_atan2(cosine, square_root(1.0f - cosine * cosine));
    FastVecCross(&axis, up, &matrix->row[2]);
    /* Turns the axis onto z, turns by the angle, and turns back. */
    if (axis.f[2] < 0.99f) {
        yaw = fast_atan2(axis.f[0], axis.f[1]);
        rot.f[0] = 0.0f;
        rot.f[1] = 0.0f;
        rot.f[2] = -yaw;
        fast_euler_to_matrix(&turn, &rot);
        multiply_matrix(matrix, &turn, matrix);
        transform_vector(&axis, &axis, &turn);
        pitch = fast_atan2(axis.f[2], axis.f[0]);
        rot.f[0] = 0.0f;
        rot.f[2] = 0.0f;
        rot.f[1] = -pitch;
        fast_euler_to_matrix(&pitch_turn, &rot);
        multiply_matrix(matrix, &pitch_turn, matrix);
        transform_vector(&axis, &axis, &pitch_turn);
    } else {
        yaw = 0.0f;
        pitch = yaw;
    }
    if (rot_out) {
        rot.f[2] = angle;
        rot.f[0] = 0.0f;
    } else {
        spring_angle_v((char *)&step, (char *)&g_hero.motion.rot_spring_vel.f[1], 0, angle, stiffness, damping,
                       max_speed);
        rot.f[0] = 0.0f;
        rot.f[2] = step;
    }
    rot.f[1] = 0.0f;
    fast_euler_to_matrix(&turn, &rot);
    multiply_matrix(matrix, &turn, matrix);
    rot.f[1] = pitch;
    rot.f[2] = 0.0f;
    fast_euler_to_matrix(&pitch_turn, &rot);
    multiply_matrix(matrix, &pitch_turn, matrix);
    rot.f[2] = yaw;
    rot.f[1] = 0.0f;
    fast_euler_to_matrix(&turn, &rot);
    multiply_matrix(matrix, &turn, matrix);
    if (rot_out)
        matrix_to_euler(matrix, rot_out);
    else
        matrix_to_euler(matrix, &g_hero.motion.rot);
}

/* Turns the hero's feet to the ground they stand on, or toward the point that pulls them. In the air with Magneboot
   gravity they turn around their middle, 0.8 up, and not their feet; and while ground_tilt_timer runs in the air
   they hardly turn at all.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui_help_00214658.c, FUN_L00_002163f0. */
void apply_hero_reference_tilt(void) {
    HeroMatrix matrix;
    Vec4 up, old_middle, new_middle;
    float stiffness, damping, max_speed;
    float up_length = 1.0f, middle_height = 0.8f;

    stiffness = g_frame_scale_sq * 0.05f;
    damping = g_frame_scale_sq * 0.3f;
    max_speed = g_frame_time * DEG(550);
    up.q = 0;
    old_middle.q = 0;
    new_middle.q = 0;
    up.f[2] = up_length;
    old_middle.f[2] = middle_height;
    new_middle.f[2] = middle_height;
    transform_vector(&old_middle, &old_middle, &g_hero);
    up.q = g_hero.ground_normal.q;
    if (g_hero.gravity_mode == HERO_GRAVITY_TOWARD_REFERENCE_POINT)
        FastVecScale(&up, &g_hero.gravity_dir, -1.0f);
    if (g_hero.gravity_mode == HERO_GRAVITY_OPPOSITE_GROUND_NORMAL) {
        if (g_hero.air_frames.s < scale_ticks(10) || g_hero.ground_distance < up_length)
            up.q = g_hero.ground_normal.q;
    }
    if (g_hero.air_frames.s != 0 && g_hero.ground_tilt_timer != 0) {
        damping = g_frame_scale_sq * 0.001f;
        stiffness = damping;
    }
    compute_hero_reference_tilt_rotation(&up, &matrix, stiffness, damping, max_speed, 0);
    if (g_hero.gravity_mode == HERO_GRAVITY_OPPOSITE_GROUND_NORMAL && g_hero.air_frames.s != 0) {
        transform_vector(&new_middle, &new_middle, &matrix);
        FastVecSub(&g_hero.motion.pos, &g_hero.motion.pos, &new_middle);
        FastVecAdd(&g_hero.motion.pos, &g_hero.motion.pos, &old_middle);
    }
}
extern void apply_hero_reference_tilt(void);

/* Stands the hero upright again, with a spring that turns at most 300 degrees a second, or square on the ground
   where gravity can change. States that set the tilt themselves are left alone: swimming, the hoverboard, the
   Swingshot, a deadly fall. */
void update_hero_tilt(void) {
    int gravity;
    float target[2];

    gravity = g_hero.gravity_mode;
    if (g_hero.ground_tilt_timer != 0) {
        gravity = HERO_GRAVITY_OPPOSITE_GROUND_NORMAL;
    }
    switch (gravity) {
        case HERO_GRAVITY_WORLD_DOWN:
            if (g_hero.state.current == HERO_STATE_GRAPPLE_PULL || g_hero.state.current == HERO_STATE_GRAPPLE_HANG) {
                return;
            }
            if (g_hero.state.control_mode == HERO_MODE_SWIM || g_hero.state.control_mode == HERO_MODE_OLD_HOVERBOARD ||
                g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
                return;
            }
            if (g_hero.state.current == HERO_STATE_FATAL_FALL || g_hero.state.current == HERO_STATE_SLIDE ||
                g_hero.state.current == HERO_STATE_GRAPPLE_SWING_FALL ||
                g_hero.state.current == HERO_STATE_GRAPPLE_SWING) {
                return;
            }
            target[0] = 0.0f;
            target[1] = 0.0f;
            spring_angle_v((char *)&g_hero.motion.rot, (char *)&g_hero.motion.rot_spring_vel, 0, -target[0],
                           g_frame_scale_sq * 0.015f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(300));
            spring_angle_v((char *)&g_hero.motion.rot.f[1], (char *)&g_hero.motion.rot_spring_vel.f[1], 0, -target[1],
                           g_frame_scale_sq * 0.015f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(300));
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            apply_hero_reference_tilt();
            break;
    }
}

/* ---- Sliding, and edges ---- */

/* The hero's momentum (what a jump off something fast, or a push, left them) is added to the velocity, and gets
   shorter by `decel` a frame until nothing is left. */
void reduce_and_apply_hero_planar_velocity_addend(float decel) {
    float speed = gravity_length_xy(g_hero.motion.momentum.f);
    if (speed > 0.001f) {
        float left;
        gravity_set_z(&g_hero.motion.momentum, &g_hero.motion.momentum, 0.0f);
        left = speed - decel;
        if (left < 0.0f)
            left = 0.0f;
        set_gravity_relative_vector_length_xy(g_hero.motion.momentum.f, g_hero.motion.momentum.f, left);
        FastVecAdd(&g_hero.motion.velocity, &g_hero.motion.velocity, &g_hero.motion.momentum);
    } else {
        clear_vector(&g_hero.motion.momentum);
    }
}
extern f32 g_frame_time_sq MACRO_ADDR;
extern PadState g_controller_state;
extern void stick_target_v(s32, f32) __asm__("func_L00_00211F80");

/* Moves the hero over ground they slide on. The stick does not set the speed, it only pulls it: the speed changes by
   accel at most toward the wanted one, more when it goes against the way they slide. Then the slope pushes downhill,
   toward a speed that grows with how steep it is. slide_control tells how much of the way they really go is the way
   the stick wants: 1 is all of it, at running speed. target_speed is a part of the running speed here, 0 to 1, and no
   speed. A push (impulse_speed) counts as part of the wanted speed, and speeds the change up.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00214658.c, FUN_L00_002167d0. */
void update_hero_planar_movement_velocity(void) {
    Vec4 wanted, stick, push, change, slide;
    f32 against, accel, slope_yaw, slope_speed, slope_accel, length, push_length, push_accel, side, frame, zero,
        stick_length;

    stick_target_v(0, 1.0f);
    turn_to(0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(210));
    if (g_hero.state.current == HERO_STATE_WRENCH_COMBO) {
        if (g_hero.stick_magnitude < 0.2f) {
            g_hero.motion.move_yaw = g_hero.motion.rot.f[2];
        }
        g_hero.target_speed = 0.4f;
    } else if (g_hero.state.current == HERO_STATE_WRENCH_THROW) {
        g_hero.target_speed = 0.0f;
    }
    wanted.f[0] = FastCos(g_hero.motion.move_yaw) * g_hero.target_speed * (g_frame_time * HERO_RUN_SPEED);
    side = FastSin(g_hero.motion.move_yaw) * g_hero.target_speed;
    wanted.f[2] = 0.0f;
    frame = g_frame_time;
    wanted.f[1] = side * (frame * HERO_RUN_SPEED);
    qcopy(&stick, &wanted);
    zero = wanted.f[2];
    if (zero < g_hero.impulse_speed) {
        build_scaled_hero_move_impulse(0.7f, frame * zero);
        qcopy(&push, &g_hero.move_impulse);
        FastVecAdd(&wanted, &wanted, &g_hero.move_impulse);
        clear_vector(&g_hero.move_impulse);
    }
    /* 0 when the hero already moves that way, 1 when they move the other way. */
    against = -(g_hero.motion.velocity.f[0] * wanted.f[0] + g_hero.motion.velocity.f[1] * wanted.f[1]);
    if (zero < against) {
        against = against / vector_length_xy(&wanted);
        against = against / vector_length_xy(g_hero.motion.velocity.f);
    }
    if (1.0f < against) {
        against = 1.0f;
    }
    if (against < zero) {
        against = zero;
    }
    accel = g_frame_time_sq * 2.45f * g_hero.target_speed;
    accel = accel + (g_frame_time_sq + g_frame_time_sq) * against;
    if (g_controller_state.no_direction) {
        accel = g_frame_time_sq * 1.1f;
    }
    if (g_hero.state.current == HERO_STATE_WRENCH_COMBO && g_hero.state_timer < scale_ticks(15) &&
        g_hero.motion.full_speed < g_frame_time * 3.0f) {
        accel = g_frame_time_sq * 11.0f;
    }
    if (g_frame_time * HERO_RUN_SPEED < g_hero.motion.full_speed) {
        accel = g_frame_time_sq * 13.0f;
    }
    if (0.0f < g_hero.impulse_speed) {
        against = -FastVecDot(&stick, &push);
        stick_length = FastVecLength(&stick);
        if (0.0f < stick_length) {
            against = against / stick_length;
        }
        push_length = vector_length_xy(&push);
        push_accel = g_frame_time_sq * 3.0f * ((push_length - against) / push_length);
        if (g_hero.stick_magnitude < 0.3f) {
            if (push_accel < g_frame_time_sq * 3.0f) {
                push_accel = g_frame_time_sq * 3.0f;
            }
        }
        if (accel < push_accel) {
            accel = push_accel;
        }
    }
    FastVecSub(&change, &wanted, &g_hero.motion.resolved_velocity_xy);
    change.f[2] = 0.0f;
    if (accel < FastVecLength(&change)) {
        vec_scale_to_length(&change, &change, accel);
    }
    FastVecAdd(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity_xy, &change);
    if (DEG(5) < g_hero.ground_slope.f) {
        slope_yaw = fast_atan2(g_hero.ground_normal.f[0], g_hero.ground_normal.f[1]);
        slope_speed = g_frame_time * 8.0f * g_hero.ground_slope.f / DEG(45);
        slope_accel = g_frame_time_sq * 8.5f * g_hero.ground_slope.f / DEG(45);
        change.f[0] = FastCos(slope_yaw) * slope_speed;
        change.f[1] = FastSin(slope_yaw) * slope_speed;
        change.f[2] = 0.0f;
        FastVecSub(&slide, &change, &g_hero.motion.velocity);
        slide.f[2] = 0.0f;
        if (slope_accel < FastVecLength(&slide)) {
            vec_scale_to_length(&slide, &slide, slope_accel);
        }
        FastVecAdd(&g_hero.motion.velocity, &g_hero.motion.velocity, &slide);
    }
    qcopy(&change, &g_hero.motion.velocity);
    change.f[2] = 0.0f;
    g_hero.slide_control = FastVecDot(&change, &wanted);
    length = FastVecLength(&wanted);
    if (0.0f < length) {
        g_hero.slide_control = g_hero.slide_control / (length * (g_frame_time * HERO_RUN_SPEED));
    }
    clip_hero_velocity_against_probed_surfaces(0);
    /* From level ground onto a slope: the part of the speed that goes along the slope. */
    if (g_hero.ice_ground_pitch.f < DEG(1) && DEG(5) < g_hero.ground_pitch.f) {
        FastVecScale(&g_hero.motion.velocity, &g_hero.motion.velocity, FastCos(g_hero.ground_pitch.f));
    }
    g_hero.ice_ground_pitch.f = g_hero.ground_pitch.f;
    if (absolute_float(g_hero.motion.pos.f[2] - g_hero.ground_z.f) < 0.15f) {
        g_hero.motion.pos.f[2] = g_hero.ground_z.f;
    }
}

/* ---- Sounds of the hero ---- */

/* Plays a sound of the hero. The Hologuise has no sounds of its own, so there it comes from Ratchet's moby, which is
   moved to the hero first. Returns the voice, -1 for none. */
int play_hero_sound(int sound, int flags) {
    if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
        Moby *moby = g_hero.own_moby;
        if (moby != 0) {
            qcopy(&moby->pos, &g_hero.motion.pos);
            return Moby_PlaySound(sound, flags, (int)moby);
        }
    } else {
        return Moby_PlaySound(sound, flags, (int)g_hero.moby);
    }
    return VOICE_NONE;
}

/* Starts a sound in one of the hero's sound slots, when nothing plays there. moby: where it comes from, 0 for the
   hero. */
void start_hero_voice_slot(int slot, int moby, int sound) {
    if (g_hero.sound_slots[slot] == VOICE_NONE) {
        g_hero.sound_slots[slot] = Moby_PlaySound(sound, 4, moby);
    }
    g_hero.sound_slot_mobys[slot] = (struct Moby *)moby;
}

/* Plays a sound of the hero after `delay` frames. When all eight places are taken it is lost. */
void queue_hero_sound(int sound, int delay, int flags) {
    int i;
    for (i = 0; i < HERO_SOUND_SLOTS; i++) {
        if (g_hero.delayed_sounds[i].used == 0) {
            g_hero.delayed_sounds[i].used = 1;
            g_hero.delayed_sounds[i].flags = flags;
            g_hero.delayed_sounds[i].delay = delay;
            g_hero.delayed_sounds[i].sound = sound;
            return;
        }
    }
}
INCLUDE_ASM("asm/overlays", func_L00_00217680);

#define TIMER_RAN_OUT 2 /* FastDecTimer: it got to 0 just now */

/* Plays the sounds of queue_hero_sound whose delay has run out in this frame (FastDecTimer gives 2 then). */
void update_hero_delayed_voice_requests(void) {
    int i;

    for (i = 0; i < HERO_SOUND_SLOTS; i++) {
        if (FastDecTimer(&g_hero.delayed_sounds[i].delay) == TIMER_RAN_OUT) {
            g_hero.delayed_sounds[i].used = 0;
            play_hero_sound(g_hero.delayed_sounds[i].sound, g_hero.delayed_sounds[i].flags);
        }
    }
}
extern int camera_is_underwater_lvl NOT_SDA;

/* Puts the hero somewhere at once: stops them, forgets how they got there and starts `state`, -1 to keep the state.
   reset_camera also puts the camera behind them. */
void place_hero(Vec4 *pos, Vec4 *rot, int state, int reset_camera) {
    qcopy(&g_hero.motion.pos, pos);
    qcopy(&g_hero.moby->pos, pos);
    qcopy(&g_hero.motion.rot, rot);
    euler_to_matrix(&g_hero, &g_hero.motion.rot);
    euler_rotation_basis(&g_hero.moby->rot_row0, &g_hero.motion.rot);
    clear_hero_target_and_ground_speeds();
    end_moby_trail(&g_hero.trail);
    g_hero.attach_flags &= ~ATTACH_PLACE;
    g_hero.air_frames.s = 1; /* as if in the air, until the ground is looked for */
    g_hero.attach_flags &= ~ATTACH_YAW;
    g_hero.platform_moby = 0;
    clear_vector(&g_hero.motion.platform_delta);
    clear_vector(&g_hero.motion.velocity);
    clear_vector(&g_hero.motion.displacement);
    clear_vector(&g_hero.motion.resolved_velocity);
    clear_vector(&g_hero.motion.resolved_velocity_z);
    clear_vector(&g_hero.motion.momentum);
    clear_vector(&g_hero.motion.rot_spring_vel);
    g_hero.motion.yaw_rate = 0.0f;
    g_hero.hover_active = 0;
    g_hero.vehicle_toggle_timer = 0;
    reset_pad_history();
    cancel_hero_item_animation();
    reset_hero_easing_records();
    if (state != -1)
        HeroEnterMoveState(state, 1);
    set_hero_animation_frame(g_hero.moby->next_seq, g_hero.moby->next_frame);
    if (g_hero.state.control_mode == HERO_MODE_SWIM)
        camera_is_underwater_lvl = 1;
    else
        camera_is_underwater_lvl = 0;
    update_hero_ground_contact_and_surface_slopes();
    if (reset_camera)
        init_camera_system();
    apply_nearest_environment_sample(g_hero.moby);
}
/* Stops the hero at an edge: when there is no ground they can stand on where they will be in `frames` frames, or
   min_dist ahead if that is further. It is for attacks and the like: a stick held more than half lets them go over
   the edge, unless they attack, are carried, or walk on magnet ground. The ray goes from 0.3 above to 0.2 below
   their feet, deeper for a blow of the Walloper and for Giant Clank; ground steeper than 50 degrees is no ground.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00214658.c, FUN_L00_00217118. */
void stop_hero_motion_without_forward_support(float frames, float min_dist) {
    Vec4 from;
    Vec4 to;
    float down;
    float edge;

    if (gravity_length_xy(g_hero.motion.velocity.f) == 0.0f)
        return;
    if (0.5f < g_hero.stick_magnitude && g_hero.state.control_mode != HERO_MODE_ATTACK && g_hero.carried_timer == 0 &&
        g_hero.on_magnet_ground == 0)
        return;
    if (g_hero.air_frames.s)
        return;
    if (g_hero.state.current == HERO_STATE_WALLOPER_ATTACK)
        frames = 2.0f;
    FastVecScale(&from, &g_hero.motion.velocity, frames);
    if (0.0f < min_dist && gravity_length_xy(&from) < min_dist) {
        set_gravity_relative_vector_length_xy(&from, &from, 0.0f);
        add_hero_forward_offset(&from, &from, min_dist);
    }
    gravity_set_z(&from, &from, 0.0f);
    FastVecAdd(&from, &from, &g_hero.motion.pos);
    qcopy(&to, &from);
    add_hero_up_offset(&from, &from, 0.3f);
    down = -0.2f;
    if (g_hero.state.current == HERO_STATE_WALLOPER_ATTACK)
        down = -0.35f;
    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK)
        down = -0.7f;
    add_hero_up_offset(&to, &to, down);
    edge = 1.0f;
    if (coll_line(&from, &to, COLL_MOVES, g_hero.moby, 0)) {
        if (coll_hit_result.surface > 0 &&
            compute_gravity_relative_vector_inclination(&coll_hit_result.normal) <= DEG(50))
            edge = 0.0f;
    }
    if (edge != 0.0f)
        scale_hero_motion(0.0f);
}

extern Moby *coll_sphere_moby_hits[];

/* The sound and the sparks of a wrench that hits `count` mobys (coll_sphere_moby_hits). Only creatures (type 5) and
   type 9 make sparks. `sound_moby` is where the sound comes from; it plays once per swing. */
void emit_wrench_hit_sparks(int sound_moby, int count) {
    if (count != 0) {
        int i;
        if (g_hero.wrench_hit_latch == 0) {
            Moby_PlaySound(1, 0, sound_moby);
            g_hero.wrench_hit_latch = 1;
        }
        for (i = 0; i < count; i++) {
            Moby *hit = coll_sphere_moby_hits[i];
            int type = (hit && hit->pclass) ? hit->pclass->type : 0;
            if (type == MOBY_TYPE_CREATURE || type == 9) {
                Vec4 pos;
                qcopy(&pos, &coll_sphere_moby_hits[i]->pos);
                offset_hero_position_against_gravity(&pos, &pos, 0.5f);
                emit_randomized_sparkle_pairs(&pos, 4);
            }
        }
    }
}
extern int truncate_float_to_s32(float);

/* Ten particles that fly up and out around the hero, from the surface they sink in (on Blarg from their feet).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00214658.c, FUN_L00_00217450. */
void spawn_hero_radial_particle_burst(void) {
    Vec4 pos;
    Vec4 velocity;
    int life;
    int i;
    int start_size, end_size;
    float speed, yaw, pitch, radius;

    life = scale_ticks(40);
    i = 9;
    do {
        start_size = truncate_float_to_s32(random_float_between(4200.0f, 7350.0f) / 1000.0f);
        end_size = truncate_float_to_s32(random_float_between(21000.0f, 31500.002f) / 1000.0f);
        speed = random_float_between(g_frame_time * 0.15f, g_frame_time * 0.7f);
        qcopy(&pos, &g_hero.motion.pos);
        if (g_current_level_index != LEVEL_BLARG) {
            pos.f[2] = g_hero.sink_surface_z;
        }
        i--;
        yaw = random_angle_radians();
        pitch = random_float_between(DEG(20), DEG(80));
        radius = random_float_between(0.05f, g_hero.capsule_radius + 0.2f);
        BuildSphericalOffset(&velocity, speed, yaw, pitch);
        pos.f[0] += FastCos(yaw) * radius;
        pos.f[1] += FastSin(yaw) * radius;
        spawn_growing_spark_particle(&pos, &velocity, 0x7000C0F0, 28912, life, start_size, end_size, 1);
    } while (i >= 0);
    /* FAKEMATCH: something stood after the loop that the compiler deletes late: any such code (this empty test, a
       store that is not used, a loop of no turns) puts i-- where retail has it; 8 bytes differ without it. */
    if (!yaw) {
    }
}

extern CameraSystem gCameraLvl;
extern char thrown_wrench_transform_history[];

#define WRENCH_ANIM_THROWN 6
#define SOUND_AIMED_THROW 27 /* of the hero's class */

/* Throws the wrench. While the hero looks around (L1 or L2) for a third of a second or more it is aimed: at its
   target, or where the camera looks, 7 degrees higher. Otherwise it goes straight ahead. A wall right in front is
   noted: the wrench then counts as having hit a wall in its first frame, even when its own test finds none. The trail
   is two faint copies of it, 3 and 5 frames behind, with alpha 48 and 23.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00214658.c, FUN_L00_00217658. */
void launch_hero_wrench(void) {
    Vec4 rot;
    Vec4 delta;
    Vec4 basis[3];
    Vec4 camera_basis[3];
    Vec4 matrix[4];
    Moby *held;
    Moby *wrench;
    WrenchVars *held_vars;
    WrenchVars *vars;
    s32 aimed;
    s32 has_target;

    aimed = (g_hero.state.current == HERO_STATE_LOOK || g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) &&
            scale_ticks(20) < g_hero.state_timer;
    if (aimed) {
        held = g_hero.items[0].moby;
        has_target = 0;
        if (held != 0 && is_wrench_moby(held)) {
            held_vars = (WrenchVars *)held->pvars;
            if (held_vars->has_target) {
                has_target = 1;
                transform_hero_local_offset_to_world(&rot, 0.5f, 0.0f, 0.5f);
                FastVecSub(&delta, &held_vars->target, &rot);
                g_hero.aim_yaw = fast_atan2(delta.f[0], delta.f[1]);
                g_hero.aim_pitch = fast_atan2(vector_length_xy(&delta), delta.f[2]);
            }
        }
        if (!has_target) {
            g_hero.aim_yaw = gCameraLvl.rot.f[2];
            g_hero.aim_pitch = FastAddRots(-gCameraLvl.rot.f[1], DEG(7));
        }
    }
    wrench = g_hero.items[0].moby;
    if (!is_wrench_moby(wrench)) {
        return;
    }
    g_hero.items[0].thrown = 1;
    if (aimed) {
        play_hero_sound(SOUND_AIMED_THROW, 0);
    }
    wrench->state = WRENCH_FLIES;
    vars = (WrenchVars *)wrench->pvars;
    if (g_hero.wall_probe_distance < 1.2f && DEG(38) < g_hero.wall_normal_pitch && !g_hero.wall_is_crate) {
        vars->near_wall = 1;
    }
    clear_vector(&vars->direction);
    if (!aimed) {
        add_hero_forward_offset(&vars->direction, &vars->direction, 1.0f);
    } else {
        BuildSphericalOffset(&vars->direction, 1.0f, g_hero.aim_yaw, g_hero.aim_pitch);
    }
    clear_vector(&rot);
    euler_rotation_basis(basis, &rot);
    if (aimed) {
        rot.f[0] = gCameraLvl.rot.f[0];
        rot.f[1] = gCameraLvl.rot.f[1];
        rot.f[2] = gCameraLvl.rot.f[2];
        euler_rotation_basis(camera_basis, &rot);
        multiply_matrix3x3(basis, camera_basis, basis);
    } else {
        multiply_matrix3x3(basis, &g_hero.moby->rot_row0, basis);
    }
    copy_matrix_rotation(matrix, basis);
    matrix_to_euler(matrix, &wrench->rot);
    vars->acceleration = 0.0f;
    vars->speed = g_frame_time * 23.0f;
    start_moby_trail(wrench, thrown_wrench_transform_history);
    add_moby_trail_copy(thrown_wrench_transform_history, 48, 3);
    add_moby_trail_copy(thrown_wrench_transform_history, 23, 5);
    MobyBlendAnimation(wrench, WRENCH_ANIM_THROWN, 0, scale_ticks(5));
}
