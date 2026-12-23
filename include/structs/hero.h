#ifndef HERO_H
/* Hero.ship_flags */
#define SHIP_IS_LEFT 1 /* the player chose to stop the flight, in the question of FREEZE_LEAVE_FLIGHT */
#define SHIP_IS_STEERED 2 /* it is too near to the edge of its space and turns back */

#define HERO_H

/*
 * The hero (g_hero, D_0013F450) and the records inside it: motion, state,
 * item slots, timers, health, the eased manipulator records, and the moby
 * trail. One definition for every source file, in place of the private
 * copies candidates carried to land without clashing with their files.
 *
 * Adapted from Lombyte's project (GPL-3.0), the US decompilation:
 * include/rnc/gameplay/hero.h at 42adb529, refreshed from the NTSC decomp
 * (the same project, GPL-3.0) at 4e1f255e; state IDs in enums/hero_state.h. Its
 * layout and field names come from the matched code it cites; the PAL code
 * is the same structure.
 * Function and data names in the comments are Lombyte's, from the US build.
 * See THIRD_PARTY_NOTICES.md.
 */

#include "common.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/vector.h"
#include "enums/hero_state.h"
#include "structs/spline.h"

#define RACE_LAPS 3 /* of a hoverboard race */

struct Moby;
struct MobyAnimSlot;

/*
 * A trail of moby copies following a source moby (shared/gameplay/state/00261968.c):
 * start_moby_trail sets the source, add_moby_trail_copy adds a copy,
 * update_moby_trail records the source's last 8 positions and places each copy
 * `delay` - 1 frames behind, end_moby_trail removes the copies.
 */
struct MobyTrail {
    Vec4 pos[8];                   /* 0x00: ring of source positions */
    Vec4 rot[8];                   /* 0x80: ring of source rotations */
    s32 copy_fade[4];              /* 0x100: the alpha each copy began with; nothing reads it */
    s32 delay[4];                  /* 0x110: 1: where the source is now, 8: where it was 7 frames ago */
    struct Moby *copies[4];        /* 0x120 */
    s16 head;                      /* 0x130: next ring slot */
    s16 count;                     /* 0x132: ring entries filled (max 8) */
    struct Moby *source;           /* 0x134 */
    s32 copy_count;                /* 0x138: copies in use (max 4) */
    s32 active;                    /* 0x13C */
};

/*
 * One of the hero's seven item slots (hero.items[i], 0x1090 + i * 0x50); slot 0
 * holds the equipped gadget (load_hand_gadget). clear_hero_item_slot(i, v) releases
 * slot i: stores v at +0x14, sets state 3 (calling the moby's +0x74 callback
 * once), clears state and item and removes both mobys (slot 3 keeps moby2).
 * hero_slot_moby / hero_slot_item_id return a ready slot's moby / item id.
 * A slot change clears +0x1A, sets +0x20 to 3 and blends the moby (2, 0, 2).
 */
/* A 0xB0-byte record update_hero_easing_record eases toward its targets; the
   hero_joint_eases table that update_hero_easing_records walks has the same layout. */
/* What the records of hero_joint_eases are for, as far as known. The names come from how the code moves them. */
enum HeroJoint {
    HERO_JOINT_BASE = 0,
    HERO_JOINT_NECK = 1,
    HERO_JOINT_HEAD_BASE = 2,
    HERO_JOINT_HEAD = 3,
    HERO_JOINT_FOOT_1 = 4,
    HERO_JOINT_FOOT_2 = 5,
    HERO_JOINT_LEG_1 = 6,
    HERO_JOINT_LEG_2 = 7,
    HERO_JOINT_ARM_1 = 8,
    HERO_JOINT_ARM_2 = 9,
    HERO_JOINT_BODY = 12,
    HERO_JOINT_TAIL_1 = 13, /* the tail is (assumed): four joints that trail behind a turn */
    HERO_JOINT_TAIL_2 = 14,
    HERO_JOINT_TAIL_3 = 15,
    HERO_JOINT_TAIL_4 = 16,
    HERO_JOINT_BIG_HEAD = 17,
    HERO_JOINT_PACK = 18, /* the pack, or Clank, on Ratchet's back */
    CLANK_JOINT_NECK = 24,
    CLANK_JOINT_HEAD = 25,
    CLANK_JOINT_BASE = 26,
    CLANK_JOINT_BIG_HEAD = 28,
    HOLOGUISE_JOINT_HEAD = 30
};

/* A manipulator record eased by update_hero_easing_record: it moves rot and pos toward
   their targets, then rebuilds quat, scale3 and translation (the part
   AttachManipulator hands to the moby) from them. */
struct HeroEase {
    u8 joint; /* 0x00 */
    u8 attached; /* 0x01: attached to its moby (attach_manipulator / detach_manipulator) */
    u8 pad_2[14];
    Vec4 quat; /* 0x10: rotation built from rot */
    Vec4 scale3; /* 0x20: x/y/z = scale */
    Vec4 translation; /* 0x30: copy of pos */
    Vec4 rot; /* 0x40: eased toward rot_target */
    Vec4 rot_vel; /* 0x50 */
    Vec4 rot_target; /* 0x60: cleared every frame */
    Vec4 pos; /* 0x70: eased toward pos_target */
    Vec4 pos_vel; /* 0x80 */
    Vec4 pos_target; /* 0x90: cleared every frame */
    s16 attach_joint; /* 0xA0: -1 = unused */
    s16 kind; /* 0xA2: picks the moby (lookup_help_id_pair) */
    f32 accel; /* 0xA4 */
    f32 max_speed; /* 0xA8 */
    f32 scale; /* 0xAC: reset to 1 every frame */
};

/* A sound the hero makes after some frames (queue_hero_sound). */
struct HeroDelayedSound {
    s16 used;
    s16 sound;
    s16 delay;
    s16 flags; /* for Moby_PlaySound */
};

/* Values of Hero.vehicle_mode. */
enum HeroForm {
    HERO_AS_RATCHET = 0,
    HERO_AS_CLANK = 1,
    HERO_AS_GIANT_CLANK = 2,
    HERO_AS_HOLOGUISE = 3 /* Ratchet dressed as a robot */
};

/* Values of HeroItemSlot.state. Nothing found sets or reads 1. */
enum HeroItemState {
    HERO_ITEM_EMPTY = 0,
    HERO_ITEM_READY = 2,
    HERO_ITEM_RELEASED = 3 /* being put away */
};

/* Values of HeroItemSlot.switch_lock. */
enum HeroSwitchLock {
    HERO_SWITCH_FREE = 0,
    HERO_SWITCH_WAITS = 1, /* no other item until `timer` is over, which starts again; nothing found sets it */
    HERO_SWITCH_LOCKED = 2 /* no other item */
};

struct HeroItemSlot {
    struct Moby *moby; /* 0x00: item moby */
    struct Moby *moby2; /* 0x04: second item moby */
    u8 pad_08[4];
    struct Moby *glow_moby; /* 0x0C: items[3]: the glow of the pack */
    s32 button_mask; /* 0x10: the button that uses it: Square for the Wrench, Circle for all else */
    s32 respawn_frame; /* 0x14: set on release: no new item in the hand before this frame */
    s16 timer; /* 0x18: counts down; a slot change waits for 0 */
    u8 thrown; /* 0x1A: 1 while the Wrench is thrown; cleared on a slot change */
    u8 released_frames; /* 0x1B: counts releases (hero_update_items, state 3) */
    u8 switch_lock; /* 0x1C: enum HeroSwitchLock */
    u8 timer_reload; /* 0x1D: what timer is set to; nothing sets it */
    u8 pad_1E[2];
    s32 ready_frames; /* 0x20: frames in HERO_ITEM_READY; set to 3 when another item is chosen */
    s32 state; /* 0x24: enum HeroItemState */
    s32 item_id; /* 0x28: item in the slot */
    f32 glow_phase; /* 0x2C: phase of the item moby's colour pulse */
    f32 dust_size; /* 0x30: items[6]: dust at the hero's feet (configure_hero_point_effect_emission) */
    f32 dust_size_range; /* 0x34: so much more or less */
    s32 dust_frames; /* 0x38: frames left */
    s16 dust_count; /* 0x3C: puffs a frame at each foot */
    u16 dust_flags; /* 0x3E: 1 flies the way the hero faces, 0x80 off */
    s32 locked_on; /* 0x40: items[6]: aim lock (devastator_update) */
    u8 pad_44[4];
    struct Moby
        *lock_target; /* 0x48: items[6]: the moby the weapons lock on to while locked_on is set (devastator_update) */
    f32 lock_yaw; /* 0x4C: items[6]: aim yaw (ryno_update) */
};

/*
 * One key of the hero's per-state vertical velocity curve (hero.velocity_keys[i]),
 * run by hero_integrate_velocity between state frames velocity_keys_start_frame and velocity_keys_end_frame. Entering a
 * key sets hero.key_velocity to value * g_frame_time_sq (-1000000 keeps it); each later
 * frame adds delta * g_frame_time_sq. A key lasts scale_ticks(frames).
 */
struct HeroVelocityKey {
    f32 value;
    f32 delta;
    s32 frames;
};

/* The fields of a keyed velocity together (hero + 0x3D0), for code that takes their address. */
struct HeroKeyedVelocity {
    s32 start_frame; /* 0x3D0 */
    s32 end_frame; /* 0x3D4 */
    f32 pad_08[3];
    struct HeroVelocityKey *keys; /* 0x3E4 */
    s32 key; /* 0x3E8 */
    s32 frames; /* 0x3EC */
    f32 velocity; /* 0x3F0 */
};

/* Position, rotation and velocities (hero + 0x80) */
struct HeroMotion {
    Vec4 pos; /* 0x80: world position */
    Vec4 rot; /* 0x90: rotation; z is the yaw */
    Vec4 rot_spring_vel; /* 0xA0 */
    Vec4 gravity_point; /* 0xB0 */
    Vec4 near_ground_point; /* 0xC0 */
    Vec4 body_center; /* 0xD0 */
    Vec4 velocity; /* 0xE0: per-frame velocity */
    Vec4 platform_delta; /* 0xF0: platform movement this frame */
    Vec4 displacement; /* 0x100: total displacement this frame */
    Vec4 resolved_velocity; /* 0x110 */
    Vec4 resolved_velocity_z; /* 0x120 */
    Vec4 resolved_velocity_xy; /* 0x130 */
    Vec4 platform_carry; /* 0x140 */
    Vec4 momentum; /* 0x150: copied from resolved_velocity/displacement by HeroEnterMoveState */
    f32 full_speed; /* 0x160: length of resolved_velocity, up and down too; at most 52 a second */
    f32 flat_speed; /* 0x164: the horizontal part of it */
    f32 forward_speed; /* 0x168 */
    f32 move_slope; /* 0x16C */
    Vec4 move_dir; /* 0x170 */
    f32 move_yaw; /* 0x180: angle, compared with rot.z */
    f32 yaw_rate; /* 0x184 */
    f32 yaw_error; /* 0x188 */
    u8 pad_18C[4];
};

/* How long until the next blink: 20 frames and two random numbers below this. Not scaled for 50 frames per second. */
#define HERO_BLINK_RANGE 104

/* Random-interval timer run by update_hero_random_timer (hero + 0xFF0) */
struct HeroRandTimer {
    s32 fired; /* 0xFF0: 1 once the deadline passed */
    s32 deadline; /* 0xFF4: frame count to wait for */
    s32 range; /* 0xFF8: random span; 0 holds the timer off */
};

/* State machine bookkeeping (hero + 0x2084) */
struct HeroState {
    s32 current; /* 0x2084: state id; HeroEnterMoveState sets it */
    s32 step; /* 0x2088: sub-step, 0 on state change */
    s32 control_mode; /* 0x208C */
    s32 prev; /* 0x2090: state before the last change */
    s32 prev_control_mode; /* 0x2094: control_mode before the last change */
    s32 prev_timer; /* 0x2098: state_timer before the last change */
    s32 prev2; /* 0x209C: state before prev */
    s32 prev2_control_mode; /* 0x20A0: control mode before prev_control_mode */
};

/* Hit points (hero + 0x22A8) */
struct HeroHealth {
    s32 hp; /* 0x22A8: hit points; 0 = dead */
    s32 vehicle_mode_hp; /* 0x22AC: that of Clank, while the player is Ratchet; 4 at first */
    s16 saved_hp; /* 0x22B0: that of Ratchet, while the player is Clank */
    s16 fall_voice_slot; /* 0x22B2: the cry of a deadly fall */
};

/*
 * The player character, g_hero (docs/game/hero.md explains the states). Only fields that matched
 * code in src/ or src/overlays uses are listed; unk_XX = meaning not known yet,
 * pad_XXX = no named access. Some level overlays read the item-slot mobys and
 * 0x2080 as raw bytes, and one view reads 0x560 as an int *.
 *
 * Units, where a comment says nothing else: lengths in world units, angles in radians, speeds per
 * frame (the code writes them as g_frame_time * a speed per second), gravities and decelerations per
 * frame per frame (g_frame_time_sq * ...). *_frames count up. *_timer, *_lockout and *_cooldown count
 * down to 0, most of them in update_hero_timers_and_reach_state. A *_vel or *_velocity named after
 * another field is the speed of the spring that eases that field.
 * Item switching (hero_switch_item): a nonzero pending_item[i] that differs
 * moves into selected_item[i] and changes slot i; saved_item[i] keeps the
 * slot's item while 0x1C, 0x1D, 6 or 4 is forced in (0x26 when it was empty).
 * HeroEnterMoveState copies state.current/control_mode/state_timer into the prev
 * fields, zeroes state.step and state_timer and clears trail.
 */
struct Hero {
    f32 rot_matrix[16]; /* 0x00: made from motion.rot */
    f32 inv_rot_matrix[16]; /* 0x40 */
    struct HeroMotion motion; /* 0x80 */
    f32 target_speed; /* 0x190: ground_speed goes to it; made from the stick (0 with the stick centred) */
    f32 ground_speed; /* 0x194: the speed forwards on foot (0.095 running, i.e. 5.7 u/s at 60 fps; 0 idle) */
    s32 state_timer; /* 0x198: frames in the current state */
    s32 control_mode_timer; /* 0x19C: frames in the current control mode */
    s32 step_frames; /* 0x1A0: frames in the current state.step */
    s32 anim_seq_frames; /* 0x1A4: frames since another animation began */
    s32 stick_held_frames; /* 0x1A8 */
    s32 stick_idle_frames; /* 0x1AC */
    s16 ledge_probe_cooldown; /* 0x1B0: no ledge is looked for until it is 0 */
    s16 item_select_unlock_timer; /* 0x1B2: the item wheel opens even if it is blocked (never set here) */
    s32 wall_jump_window; /* 0x1B4: a wall jump is possible while it runs */
    s32 long_jump_lockout; /* 0x1B8: no PACK_LONG_JUMP until it is 0, but nothing sets it */
    s32 item_anim_frames; /* 0x1BC: frames that item_anim_active was set */
    s32 invulnerable_frames; /* 0x1C0: counts down; no hit counts until it is 0 */
    s32 move_lock_timer; /* 0x1C4: the stick does not start a move until it is 0 */
    s16 rail_grab_lockout; /* 0x1C8: no new rail until it is 0 */
    s16 rail_catch_grace; /* 0x1CA: while it runs, a grind rail is caught from farther away, and on the way up too */
    s32 collision_off_frames; /* 0x1CC: counts down; no collision until it is 0 */
    s32 item_release_timer; /* 0x1D0: stands still at least this long after an item */
    s32 jump_buffer_lockout; /* 0x1D4: an earlier press of Cross does not jump until it is 0 */
    s16 jump_lockout_timer; /* 0x1D8 */
    s16 item_hold_up_timer; /* 0x1DA: set when the hero switches to an item they hold up; nothing reads it */
    s16 condition_anim_timer; /* 0x1DC: runs while condition_anim shows */
    s16 dive_lockout; /* 0x1DE: no dive until it is 0; the shark water of Rilgar sets it */
    s16 slide_timer; /* 0x1E0: runs while a path in the level carries the hero (HERO_MODE_SLIDE) */
    s16 still_frames; /* 0x1E2: frames that a falling hero has not moved (over the last 8) */
    s16 rail_grab_cooldown; /* 0x1E4: no rail to hang from is looked for until it is 0 */
    s16 grapple_lockout_timer; /* 0x1E6: no Swingshot until it is 0 */
    s16 fidget_cooldown; /* 0x1E8: no idle animation until it is 0 */
    s16 wall_push_timer; /* 0x1EA: frames the wall still pushes the hero away */
    s16 unk_1EC; /* 0x1EC: only zeroed, while L1 and L2 are up */
    s16 hurt_glow_timer; /* 0x1EE: Clank glows red after a hit while it runs */
    s16 ledge_ahead_timer; /* 0x1F0: a jump will reach a ledge; nothing reads it */
    s16 jump_lock_timer; /* 0x1F2: HeroEnterMoveState refuses every jump until it is 0 */
    s16 carried_timer; /* 0x1F4: a moving platform carries the hero */
    s16 path_push_timer; /* 0x1F6: runs after the hero was pushed back inside a path */
    s16 ground_tilt_timer; /* 0x1F8: the hero tilts with the ground while it runs */
    u8 pad_1FA[6];
    Vec4 wall_contact_normal; /* 0x200: of the wall that stopped the hero */
    Vec4 wall_contact_point; /* 0x210: where they touched it */
    f32 capsule_top; /* 0x220: height above pos of the middle of the collision capsule's upper ball */
    f32 capsule_bottom; /* 0x224: and of its lower ball; capsule_radius comes on top of both */
    f32 capsule_top_target; /* 0x228 */
    f32 capsule_bottom_target; /* 0x22C */
    f32 capsule_radius_target; /* 0x230 */
    f32 capsule_radius; /* 0x234 */
    f32 capsule_radius_velocity; /* 0x238 */
    u8 *coll_hit_moby; /* 0x23C: moby of the last push-out collision hit */
    s32 moby_ahead; /* 0x240: the moby that a probe ahead of the hero hit */
    f32 wall_push_speed; /* 0x244: while wall_push_timer runs */
    f32 wall_probe_distance; /* 0x248: to the wall ahead, 4 when there is none; looked up every third frame */
    u8 pad_24C[4];
    f32 wall_normal_pitch; /* 0x250: slope of that wall */
    u8 wall_is_crate; /* 0x254: that wall is a crate */
    u8 wall_is_moby; /* 0x255: that wall is a moby */
    u8 pad_256[1];
    u8 wall_hit; /* 0x257: a wall stops the hero */
    f32 edge_drop_depth; /* 0x258: how deep it goes down behind the edge, from 1 above the feet; 20: no ground */
    f32 edge_probe_offset; /* 0x25C: distance to the edge */
    s32 edge_ahead; /* 0x260: an edge is just ahead; looked up every fifth frame */
    u8 pad_264[12];
    Vec4 ground_normal; /* 0x270 */
    Vec4 water_surface_normal; /* 0x280 */
    Vec4 gravity_dir; /* 0x290: gravity direction (0, 0, -1) */
    Vec4 ground_point; /* 0x2A0: ground probe hit point under the hero */
    Vec4 last_ground_point; /* 0x2B0 */
    union {
        f32 f[2];
        s32 i[2];
    } foot_height; /* 0x2C0: written as floats and zeroed as ints */
    union {
        f32 f[2];
        s32 i[2];
    } foot_pitch; /* 0x2C8: written as floats and zeroed as ints */
    union {
        f32 f[2];
        s32 i[2];
    } foot_roll; /* 0x2D0: written as floats and zeroed as ints */
    union {
        f32 f;
        s32 i;
    } ground_z; /* 0x2D8: ground_point.z; zeroed as an int */
    f32 ground_distance; /* 0x2DC: distance from motion.pos to ground_point */
    union {
        f32 f;
        s32 i;
    } ground_slope; /* 0x2E0: written as a float and zeroed as an int */
    union {
        f32 f;
        s32 i;
    } ground_pitch; /* 0x2E4: written as a float and zeroed as an int */
    union {
        f32 f;
        s32 i;
    } ground_roll; /* 0x2E8: written as a float and zeroed as an int */
    f32 downhill_yaw; /* 0x2EC: the way down the slope */
    f32 water_surface_z; /* 0x2F0: also the surface of GROUND_ICE_WATER */
    f32 sink_surface_z; /* 0x2F4: surface of quicksand or deadly ground */
    s32 in_water_frames; /* 0x2F8: frames since they came below the surface; at 1 a jump makes a splash */
    struct Moby *ground_moby; /* 0x2FC: moby the ground probe hit (0 = level ground) */
    s32 grounded_frames; /* 0x300: frames on the ground */
    f32 ground_spring_velocity; /* 0x304 */
    s16 magnet_mode; /* 0x308: 1 while the Magneboots hold the hero on magnetic ground; 2 is tested, never set */
    s16 on_no_walk_moby; /* 0x30A: stands on a crate, or a moby with MOBY_INFO_NO_WALK_GROUND */
    union {
        s16 s;
        u16 u;
    } frames_off_ground; /* 0x30C: 0 on any ground, steep or not; read signed, incremented unsigned */
    union {
        s16 s;
        u16 u;
    } air_frames; /* 0x30E: 0 only on ground that is not steeper than 50 degrees */
    Vec4 platform_local_pos; /* 0x310: attach anchor position */
    Vec4 attach_anchor_rot; /* 0x320: attach anchor rotation */
    Vec4 attach_anchor_alt_pos; /* 0x330: attach anchor second position */
    u8 pad_340[16];
    Vec4 attached_moby_move; /* 0x350: per-frame move of the moby the hero is attached to (update_hero_attachment) */
    void *platform_moby; /* 0x360: attached moby (update_hero_attachment) */
    s32 attach_flags; /* 0x364: attach flags, bits 0 and 1 */
    u8 pad_368[72];
    f32 slide_control; /* 0x3B0: how much of the way the stick asks for a sliding hero goes, 1 for all */
    union {
        f32 f;
        s32 i;
    } ice_ground_pitch; /* 0x3B4: written as a float and zeroed as an int */
    s16 run_turning; /* 0x3B8: starts to run from standing: goes along move_yaw until they face it */
    u8 pad_3BA[2];
    s16 run_start_blending; /* 0x3BC: the first steps still blend in: step does not change yet */
    s16 run_quick_turn; /* 0x3BE: turns faster after a fresh push of the stick */
    u8 pad_3C0[16];
    s32 velocity_keys_start_frame; /* 0x3D0: state_timer at which velocity_keys begin */
    s32 velocity_keys_end_frame; /* 0x3D4: and end */
    f32 keyed_move_target_frame; /* 0x3D8: frame of the animation to reach when they begin */
    f32 keyed_apex_anim_frame; /* 0x3DC: always the same as apex_anim_frame; nothing reads it */
    s32 keyed_anim_target_frame; /* 0x3E0: state_timer at which apex_anim_frame is reached */
    struct HeroVelocityKey
        *velocity_keys; /* 0x3E4: keys run by hero_integrate_velocity while velocity_keys_active is set */
    s32 velocity_key; /* 0x3E8: current key in velocity_keys, -1 before the first */
    s32 velocity_key_frames; /* 0x3EC: frames spent in the current key */
    f32 key_velocity; /* 0x3F0: added to motion.velocity, upwards, each frame */
    f32 long_jump_speed; /* 0x3F4: speed of PACK_LONG_JUMP */
    f32 fall_gravity; /* 0x3F8: gravity after the top of a jump; 0: jump_gravity */
    u8 pad_3FC[4];
    Vec4 takeoff_pos; /* 0x400 */
    f32 smoothed_ground_z; /* 0x410: follows the height of the ground during a jump */
    f32 air_turn_rate; /* 0x414: angle per frame */
    s32 frames_since_landing; /* 0x418: since the landing of any jump, 0 in the air */
    s16 velocity_keys_active; /* 0x41C */
    s16 past_jump_apex; /* 0x41E: set to 1 when gravity_z(velocity) < 0.001 */
    s32 takeoff_frame; /* 0x420: state_timer at which a jump leaves the ground; before it the hero crouches */
    f32 air_stick_speed; /* 0x424: top speed the stick gives in the air */
    f32 jump_push; /* 0x428: speed upwards that is added next */
    f32 jump_push_total; /* 0x42C: the sum of it in this jump */
    f32 jump_height; /* 0x430: how high the jump goes; holding Cross raises it */
    f32 jump_capsule_bottom; /* 0x434: capsule_bottom_target on the way up */
    f32 high_jump_drift_yaw; /* 0x438: where the stick pointed at the start */
    f32 takeoff_yaw; /* 0x43C: where the hero faced 10 frames before the start */
    f32 apex_anim_frame; /* 0x440: frame of the animation for the top */
    f32 target_anim_frame; /* 0x444: frame of the animation for the landing */
    f32 jump_land_anim_frame; /* 0x448: a fall too short for the animation skips to this frame */
    s32 frames_to_land; /* 0x44C: predicted */
    s32 high_jump_dir; /* 0x450: stick_direction_vs_facing() at the start */
    f32 air_target_speed; /* 0x454: flat_speed at the start of a high jump */
    f32 high_jump_drift_speed; /* 0x458: eased in */
    f32 ledge_jump_speed; /* 0x45C: eased in */
    Vec4 wall_plane; /* 0x460: the wall at hand; f[3] is its yaw */
    Vec4 wall_jump_plane; /* 0x470: the wall they last jumped off */
    f32 air_speed_step_up; /* 0x480: how fast the hero gets faster in the air (speed_step) */
    f32 jump_decel; /* 0x484: how fast they get slower in the air (speed_step) */
    f32 jump_height_start; /* 0x488: jump_height when Cross is only tapped */
    f32 jump_height_max; /* 0x48C: jump_height when Cross is held */
    f32 fall_start_distance; /* 0x490: a jump past its top turns into a fall when so far above the ground */
    f32 jump_anim_retime_scale; /* 0x494 */
    s16 jump_rise_frames; /* 0x498: holding Cross raises jump_height by the whole range / this each frame */
    s16 jump_max_frames; /* 0x49A: a longer jump is ended */
    s16 foot_smoke_timer; /* 0x49C */
    s16 foot_spark_timer; /* 0x49E */
    f32 jump_gravity; /* 0x4A0 */
    s16 jump_blocked_ahead; /* 0x4A4: a wall ahead: at most 2.1 per second */
    s16 glide_min_frames; /* 0x4A6: a jump turns into a glide only after this many frames */
    s16 jump_from_ice; /* 0x4A8: the jump began on ice */
    s16 fall_delay_frames; /* 0x4AA: a jump does not turn into a fall before this frame */
    s16 jump_allows_items; /* 0x4AC: the gloves can throw during this jump */
    u8 can_chain_high_jump; /* 0x4AE: a high jump can follow out of this one */
    u8 can_double_jump; /* 0x4AF */
    f32 slam_gravity; /* 0x4B0: this and the next four: HERO_MODE_THRUSTER_SLAM */
    u8 pad_4B4[4];
    f32 slam_past_apex; /* 0x4B8: 1.0 on the way down */
    s32 slam_frames_to_land; /* 0x4BC: as frames_to_land */
    f32 slam_target_anim_frame; /* 0x4C0: as target_anim_frame */
    s32 slam_land_frames; /* 0x4C4 */
    u8 pad_4C8[8];
    Vec4 ledge_hang_pos; /* 0x4D0 */
    f32 ledge_top_z; /* 0x4E0: ledge height; nothing reads it */
    f32 ledge_normal_yaw; /* 0x4E4 */
    s32 ledge_found; /* 0x4E8: a ledge can be grabbed now */
    f32 ledge_pull_gravity; /* 0x4EC: while the hero is drawn to the ledge */
    f32 ledge_smoothed_z; /* 0x4F0 */
    u32 ledge_flags; /* 0x4F4: bit 0: no headroom above the ledge; nothing in C reads it */
    s32 ledge_moby; /* 0x4F8: address of the moby that the ledge is on, 0: the level */
    u8 pad_4FC[4];
    Vec4 rail_point; /* 0x500 */
    Vec4 joint9_world_pos; /* 0x510 */
    Vec4 joint14_world_pos; /* 0x520 */
    Vec4 root_joint_pos; /* 0x530 */
    Vec4 prev_rail_point; /* 0x540 */
    Vec4 jump_target_pos; /* 0x550 */
    struct Spline *rail_spline; /* 0x560 */
    s32 rail_segment; /* 0x564 */
    f32 rail_seg_frac; /* 0x568: distance from the start of rail_segment */
    s32 grind_rail; /* 0x56C */
    s32 rail_off_frames; /* 0x570: frames off the rail, 0 on it */
    f32 grind_speed; /* 0x574 */
    s32 grind_direction; /* 0x578: 1: forwards along the path; HeroEnterMoveState always sets that */
    f32 rail_dir_yaw; /* 0x57C */
    f32 rail_pitch; /* 0x580 */
    s32 rail_spline_loops; /* 0x584 */
    f32 grind_yaw_offset; /* 0x588: 90 degrees to one side: the hero stands across the rail */
    s32 grind_anim_variant; /* 0x58C: 1 for the other side: HERO_ANIM_GRIND + this */
    s32 rail_switching; /* 0x590: on the way to another rail */
    struct Spline *transfer_from_spline; /* 0x594 */
    s32 prev_rail_segment; /* 0x598 */
    f32 prev_rail_seg_frac; /* 0x59C */
    s32 transfer_from_loops; /* 0x5A0: rail_spline_loops of transfer_from_spline */
    s32 rail_transfer_frames; /* 0x5A4 */
    s32 grind_pose; /* 0x5A8: -1 none, else HERO_ANIM_GRIND_POSE + this */
    union {
        f32 f;
        s32 i;
    } grind_slope_speed; /* 0x5AC: written as a float and zeroed as an int */
    f32 grind_base_speed; /* 0x5B0 */
    s32 grind_hook_flying; /* 0x5B4: the Swingshot hook is on its way from a rail */
    s32 rail_gap_ahead; /* 0x5B8: a jump now waits for the end of the rail; nothing sets it */
    s16 rail_gap_reached; /* 0x5BC: that jump starts; nothing sets it */
    s16 grind_hit; /* 0x5BE: the hero was hurt on a rail */
    s32 rail_jump_queued; /* 0x5C0 */
    s32 rail_gap_jump; /* 0x5C4: 1 only after rail_gap_reached, so never */
    f32 rail_jump_gravity; /* 0x5C8: jump_gravity of that jump; nothing sets it */
    f32 grind_recoil_speed; /* 0x5CC */
    f32 rail_lean; /* 0x5D0 */
    f32 grind_lean_vel; /* 0x5D4 */
    struct Moby *grind_look_moby; /* 0x5D8: the side of the rail is chosen to face it */
    f32 rail_pull_speed; /* 0x5DC: speed toward the rail, a spring; at most the distance */
    Vec4 grab_rail_point; /* 0x5E0: the nearest rail to hang from; this and the next eight are for ZIPLINE */
    struct Spline *zipline_spline; /* 0x5F0 */
    s32 zipline_segment; /* 0x5F4 */
    f32 zipline_seg_frac; /* 0x5F8: as rail_seg_frac */
    s32 grab_rail_found; /* 0x5FC: a rail is in reach of the hands */
    s32 zipline_end_frames; /* 0x600 */
    f32 zipline_speed; /* 0x604 */
    u8 pad_608[4];
    s32 zipline_loops; /* 0x60C: as rail_spline_loops */
    f32 grab_rail_yaw; /* 0x610 */
    f32 zipline_pitch; /* 0x614 */
    union {
        f32 f;
        s32 i;
    } zipline_pull_speed; /* 0x618: speed toward the rail, as rail_pull_speed; zeroed as an int */
    u8 pad_61C[36];
    Vec4 basis[3]; /* 0x640: rotation rows (transform_vector_by_basis) */
    f32 facing_x; /* 0x670 */
    f32 facing_y; /* 0x674 */
    u8 pad_678[8];
    Vec4 held_pose_rot; /* 0x680: the angles of the pose that the held items go by */
    f32 surface_bob; /* 0x690: height above the resting height in the water */
    f32 surface_bob_vel; /* 0x694 */
    s32 surface_still_timer; /* 0x698: no paddling yet while it runs */
    f32 surface_z; /* 0x69C: the water surface, followed with a spring */
    s32 surface_z_vel; /* 0x6A0 */
    struct Moby *freeze_moby; /* 0x6A4 */
    f32 bob_phase; /* 0x6A8: an angle; the hero goes up and down in freezing water and on the hoverboard */
    f32 bob_offset; /* 0x6AC: how far up they are now */
    f32 rock_phase_a; /* 0x6B0 */
    f32 rock_phase_b; /* 0x6B4 */
    u8 pad_6B8[8];
    Vec4 smoothed_spin_stick; /* 0x6C0: 0x60 bytes cleared by FillTransferWords */
    f32 trick_rot[3]; /* 0x6D0: turned in this jump, around each axis */
    u8 pad_6DC[4];
    s32 tricks_landed[4]; /* 0x6E0: one flag per trick of this jump (air_pose_index) */
    s32 trick_count; /* 0x6F0: how many of those are set */
    f32 trick_multiplier; /* 0x6F4: points factor for trick_count */
    s32 trick_frames; /* 0x6F8: frames that the tricks were held */
    s32 trick_points; /* 0x6FC: points for the tricks */
    s32 trick_turns[3]; /* 0x700: full turns around each axis */
    s32 trick_most_turns; /* 0x70C: the most of them */
    s32 trick_turn_points; /* 0x710: points for the turns */
    s32 trick_score; /* 0x714: points of this jump, with everything */
    u8 pad_718[8];
    Vec4 smoothed_steer_stick; /* 0x720 */
    u8 pad_730[16];
    Vec4 board_ground_normal; /* 0x740: ground normal at the last time on the ground with the hoverboard */
    Vec4 landing_displacement; /* 0x750 */
    Vec4 board_ground_pos; /* 0x760 */
    Vec4 board_forward; /* 0x770: Kalebo hoverboard: where it points, flat on the ground */
    Vec4 tilt_up_dir; /* 0x780 */
    Vec4 ground_move_dir; /* 0x790 */
    s16 racer_laps[8]; /* 0x7A0 */
    s16 racer_path_point[8]; /* 0x7B0 */
    s16 race_rank[8]; /* 0x7C0 */
    f32 ground_distance_history[32]; /* 0x7D0: for the highest point of the last half second */
    u8 pad_850[4];
    f32 board_vertical_speed; /* 0x854 */
    f32 board_fov_rate; /* 0x858: how fast board_fov changes */
    f32 hoverboard_speed; /* 0x85C: without the boost; goes to 15 per second; OLD_HOVERBOARD: to 20, 11 to 27 */
    f32 board_gravity; /* 0x860 */
    s32 boost_frames; /* 0x864: counts down while boosting: the boost that is left */
    f32 boost_speed; /* 0x868: added to hoverboard_speed; goes up to 11 per second */
    struct Moby *hoverboard_moby; /* 0x86C */
    s32 unk_870; /* 0x870: only zeroed, at HOVERBOARD_JUMP */
    f32 board_air_yaw; /* 0x874: the way a board in the air flies, while the hero may turn */
    f32 air_yaw_spring_vel; /* 0x878 */
    f32 board_fov; /* 0x87C: a field of view (assumed): starts at 70 degrees and is eased to 70; nothing reads it */
    s32 trick_hud_handle; /* 0x880 */
    s16 board_boost_active; /* 0x884 */
    s16 landing_turn_delay; /* 0x886 */
    s16 board_jump_land_frames; /* 0x888: as frames_to_land */
    s16 prev_air_frames; /* 0x88A */
    u8 steep_jump; /* 0x88C */
    u8 trick_input; /* 0x88D: in a jump with a shoulder button held */
    u8 vert_ramp_launch; /* 0x88E */
    u8 air_pose_index; /* 0x88F: which trick */
    struct Moby *race_prize_giver; /* 0x890: moby that gives the prize after the race */
    s32 race_time_frames; /* 0x894: frame counter shown as m:ss.hh on the HUD (draw_hud_timer) */
    s16 race_path_node; /* 0x898 */
    s16 race_lap; /* 0x89A: laps done, up to RACE_LAPS; the HUD shows one more */
    s16 board_jump_frames; /* 0x89C: frames since the jump, 0 on the ground */
    s16 board_jump_cooldown; /* 0x89E */
    f32 board_floor_z; /* 0x8A0 */
    f32 wall_hit_yaw; /* 0x8A4: yaw away from the wall the hoverboard hit */
    s32 race_score; /* 0x8A8: count shown on the HUD (draw_hud_timer) */
    s16 high_jump_window; /* 0x8AC: runs after a jump pad: Cross jumps high */
    u8 off_course_frames; /* 0x8AE */
    u8 off_course_reset_pending; /* 0x8AF */
    s16 height_ring_count; /* 0x8B0 */
    s16 ground_distance_history_index; /* 0x8B2 */
    struct LevelPath *race_path; /* 0x8B4 */
    union {
        f32 f;
        s32 i;
    } board_last_ground_z; /* 0x8B8: ground height of the last frame; read as a float, zeroed as an int */
    s16 hoverboard_airborne; /* 0x8BC: the board has left the ground */
    s16 board_respawn_delay; /* 0x8BE: state_timer at which the hero is put back on the track after a splash */
    s32 race_position; /* 0x8C0: 1..3 picks the HUD rank string */
    s32 boost_pad_timer; /* 0x8C4 */
    s16 wrong_way_path_point; /* 0x8C8 */
    s16 help_hint_frames; /* 0x8CA */
    s16 boost_min_frames; /* 0x8CC */
    u8 race_ammo; /* 0x8CE: rockets */
    u8 shot_cooldown; /* 0x8CF */
    Vec4 old_board_stick; /* 0x8D0: Kalebo III only: the smoothed stick of OLD_HOVERBOARD */
    s32 swim_enter_frames; /* 0x8E0 */
    f32 swim_lean_vel; /* 0x8E4 */
    f32 swim_pitch_vel; /* 0x8E8: speed of the spring of motion.rot.f[1], which is the pitch */
    f32 swim_yaw_rate; /* 0x8EC */
    s32 puff_timer; /* 0x8F0 */
    s32 swim_enter_timer; /* 0x8F4: nothing reads it */
    s16 pack_particle_timer; /* 0x8F8 */
    u8 pad_8FA[2];
    f32 water_spring_vel; /* 0x8FC: also the spring speed of surface_bob */
    s16 swim_cross_hold_frames; /* 0x900: frames that Cross was held while swimming, on a pad without pressure */
    s16 swim_square_hold_frames; /* 0x902 */
    s16 puff_count; /* 0x904 */
    s16 spray_count; /* 0x906 */
    s16 wake_count; /* 0x908 */
    s16 splash_effect_timer; /* 0x90A */
    s16 swim_hard_press_frames; /* 0x90C */
    s16 jump_button_frames; /* 0x90E: frames that Cross was held under water */
    s32 swim_cross_tap_count; /* 0x910: taps of Cross in a row */
    s32 last_cross_press_frame; /* 0x914 */
    u8 pad_918[8];
    Vec4 move_impulse; /* 0x920: a step for this frame only: the hero update adds it to motion.pos and clears it */
    f32 impulse_speed; /* 0x930: a push: move_impulse is made from these three; nothing sets them */
    f32 impulse_pitch; /* 0x934 */
    f32 impulse_yaw; /* 0x938 */
    u8 pad_93C[4];
    f32 fall_state_gravity; /* 0x940: of FALL; jumps have jump_gravity */
    f32 stickless_decel; /* 0x944: how fast a fall loses speed with the stick centred */
    f32 fatal_fall_roll_rate; /* 0x948: this and the next three tumble the hero in FATAL_FALL; angles per frame */
    f32 fixed_pivot_rot_y; /* 0x94C */
    f32 pivot_rot_x_target; /* 0x950 */
    f32 fatal_fall_tumble_target_y; /* 0x954 */
    u8 pad_958[8];
    f32 grapple_pull_speed; /* 0x960 */
    struct Moby *grapple_target; /* 0x964 */
    s32 grapple_target_in_sight; /* 0x968 */
    f32 target_arrival_frames; /* 0x96C: frames until the hero is there */
    f32 grapple_distance; /* 0x970 */
    s32 grapple_pull_ending; /* 0x974 */
    s32 grapple_hangs; /* 0x978: SwingTargetVars.hangs_after of the target: the hero hangs from it after the pull */
    f32 tether_radius; /* 0x97C: length of the line while hanging from the target */
    f32 grapple_target_radius; /* 0x980 */
    f32 grapple_target_dist; /* 0x984: score of grapple_target, as swing_target_dist */
    s32 swingshot_released; /* 0x988: the button was let go early */
    u8 pad_98C[4];
    struct Moby *swing_target; /* 0x990 */
    struct Moby *swing_target_moby; /* 0x994 */
    f32 swing_target_dist; /* 0x998 */
    s16 swing_hooked; /* 0x99C: the Swingshot hook holds */
    s16 swing_target_in_sight; /* 0x99E */
    f32 swing_rest_length; /* 0x9A0: the length that swing_length goes to */
    f32 swing_length; /* 0x9A4 */
    f32 swing_length_vel; /* 0x9A8 */
    f32 swing_yaw; /* 0x9AC */
    f32 swing_gravity; /* 0x9B0: that of the jump or the fall before the swing */
    f32 swing_push_speed; /* 0x9B4 */
    f32 swing_yaw_vel; /* 0x9B8 */
    s16 swing_anim_dir; /* 0x9BC: while the animation turns: 1 to forwards, 2 to back; else 0 */
    s16 swing_entry_push; /* 0x9BE */
    u8 pad_9C0[4];
    f32 swing_rope_spring_k; /* 0x9C4: the line is a spring; the target can bring its own three values */
    f32 swing_rope_damping; /* 0x9C8 */
    f32 swing_rope_max_speed; /* 0x9CC */
    f32 slide_yaw; /* 0x9D0: along the path that carries the hero (slide_path_update) */
    f32 slide_pitch; /* 0x9D4 */
    u8 pad_9D8[4];
    f32 slide_speed; /* 0x9DC: eased toward the speed of the path */
    f32 slide_pull_speed; /* 0x9E0: speed toward the path; at most the distance */
    f32 roll_spring_velocity; /* 0x9E4 */
    f32 slide_pitch_vel; /* 0x9E8 */
    u8 pad_9EC[4];
    Vec4 wrench_handle; /* 0x9F0: the ends of the wrench during a swing (wrench_update) */
    Vec4 wrench_tip; /* 0xA00 */
    Vec4 last_wrench_handle; /* 0xA10: the same in the last frame */
    Vec4 last_wrench_tip; /* 0xA20 */
    u8 pad_A30[32];
    struct Moby *throw_target; /* 0xA50 */
    struct Moby *melee_target; /* 0xA54 */
    s32 heading_locked; /* 0xA58 */
    f32 attack_target_yaw; /* 0xA5C */
    s32 attack_record; /* 0xA60: row of attack_records (enum HeroAttackId) */
    s32 wrench_hit_latch; /* 0xA64: a swing has hit a moby and played its sound; each melee state clears it */
    f32 pushback_yaw; /* 0xA68: the way they are thrown back */
    f32 speed_scale; /* 0xA6C: factor on the speed of an attack; 1.0 normally */
    f32 slam_descending; /* 0xA70: 1.0 when WRENCH_SLAM comes down */
    f32 aim_yaw; /* 0xA74: gadget aim yaw (launch_hero_wrench) */
    f32 aim_pitch; /* 0xA78: gadget aim pitch */
    s32 wrench_throw_flip; /* 0xA7C: 0 or 1, the other one at each throw; the hits of the wrench carry it */
    s32 last_landed_moby; /* 0xA80 */
    u8 *vehicle_moby; /* 0xA84 */
    struct Moby *own_moby; /* 0xA88: Ratchet's moby, while moby is the one the player plays as */
    void *hologuise_moby; /* 0xA8C: the moby of the Hologuise */
    f32 anim_speed; /* 0xA90: 1 is normal */
    f32 anim_frame_rate; /* 0xA94: frames of the animation per frame, before anim_speed */
    s32 anim_flags; /* 0xA98: 1: came to a new frame; 2 (MOBY_ANIM_LOOPED): came to the end and began again */
    s32 anim_changing; /* 0xA9C: the old animation still blends into the new one */
    s32 anim_blend_curve; /* 0xAA0: row of hero_anim_blend_curves, -1 none */
    s32 anim_blend_step; /* 0xAA4 */
    f32 anim_frame; /* 0xAA8: frame of the animation, with a fraction */
    f32 anim_frame_delta; /* 0xAAC */
    s32 anim_loop_frame; /* 0xAB0: hero_queue_sequence repeats from here to queued_anim_frame; -1 off */
    s32 queued_anim_frame; /* 0xAB4 */
    s32 queued_frame_request; /* 0xAB8: not 0: goes to queued_anim_frame next */
    u8 pad_ABC[580];
    struct MobyAnimSlot *hand_anim_slot[2]; /* 0xD00: hold the item in slot 0, one for each hand */
    struct MobyAnimSlot *held_item_anim_blend[2]; /* 0xD08: animation of using the item, one for each hand */
    struct MobyAnimSlot *condition_anim_slot; /* 0xD10: animation of being tired, short of air or hurt */
    s32 item_anim_fade; /* 0xD14: 1 fades held_item_anim_blend out, 2 does it fast */
    u8 pad_D18[8];
    f32 height_probe_pitch; /* 0xD20: angle the shadow probe goes down at */
    u8 pad_D24[12];
    struct Manip manipulators
        [7]; /* 0xD30: attached by update_hero_rotation_targets_and_random_manipulators while rand_timer runs */
    struct Manip clank_manipulators[4]; /* 0xEF0: the same for Clank on the back */
    struct HeroRandTimer rand_timer; /* 0xFF0 */
    s16 clank_blink_delay; /* 0xFFC: frames to the next time clank_manipulators run */
    s16 clank_blink_phase; /* 0xFFE: 0 off, else how far it is */
    u8 pad_1000[4];
    f32 idle_look_pitch; /* 0x1004: where the hero looks while standing still */
    f32 idle_look_yaw; /* 0x1008 */
    u8 pad_100C[4];
    s32 idle_look_timer; /* 0x1010: frames to the next look */
    f32 idle_look_ease_rate; /* 0x1014 */
    f32 idle_look_damping; /* 0x1018 */
    u8 pad_101C[4];
    Vec4 idle_joint_rot[4]; /* 0x1020: random turns of four joints while the hero stands still (records 13 to 16) */
    s32 idle_joint_timers[4]; /* 0x1060: frames to the next turn of each */
    u8 pad_1070[32];
    struct HeroItemSlot items[7]; /* 0x1090: item slots; slot 0 is the equipped gadget */
    u8 pad_12C0[32];
    s16 ground_type; /* 0x12E0: enum GroundType */
    u8 on_ice_ground; /* 0x12E2: this and the next ones follow from ground_type, every frame */
    u8 on_slide_ground; /* 0x12E3 */
    u8 in_water; /* 0x12E4: the ground is water of any depth */
    u8 on_burning_ground; /* 0x12E5 */
    u8 on_quicksand; /* 0x12E6 */
    u8 on_magnet_ground; /* 0x12E7 */
    u8 on_jump_boost_ground; /* 0x12E8: GROUND_JUMP_BOOST: jumps from a rail and on the hoverboard go higher */
    u8 on_ground_type_6; /* 0x12E9: ground type 6; nothing in C reads it */
    u8 on_slip_ground; /* 0x12EA */
    u8 on_deadly_ground; /* 0x12EB */
    u8 on_ice_water; /* 0x12EC */
    u8 ground_sound_class; /* 0x12ED: what the steps sound like */
    u8 on_no_ledge_ground; /* 0x12EE */
    u8 pad_12EF;
    f32 item_history[16][3][4]; /* 0x12F0: rotations of the item in the hand, in the last frames */
    struct Moby *ship_moby; /* 0x15F0: the ship the hero is flying (l17 fighter_jet_update) */
    s16 ship_oclass; /* 0x15F4: its oclass, -1 when none */
    u8 ship_ammo; /* 0x15F6: shots left in the space levels; firing needs one and takes it */
    u8 ship_ammo_max; /* 0x15F7: at most so many shots; the HUD draws a pip for each, lit for those left */
    u8 unk_15F8; /* 0x15F8: only set, to the same as ship_ammo_max */
    u8 unk_15F9; /* 0x15F9: only set to 3, as the next two */
    u8 unk_15FA; /* 0x15FA */
    u8 unk_15FB; /* 0x15FB */
    f32 ship_hp; /* 0x15FC: ship health; l17 subtracts collision damage and explodes the ship below 0 */
    f32 ship_hp_max; /* 0x1600: full ship_hp; the HUD bar shows ship_hp over it */
    f32 unk_1604; /* 0x1604: only set to 100 */
    s32 ship_hp_percent; /* 0x1608: ship_hp in parts of 200 (not 100) of the full one; nothing reads it */
    s16 ship_hud_element; /* 0x160C: the HUD element that goes away after the flight; nothing found sets it */
    u8 unk_160E; /* 0x160E: only set to 1 */
    u8 ship_flags; /* 0x160F: SHIP_IS_LEFT, SHIP_IS_STEERED */
    u8 pad_1610[4];
    s32 fidget_moby; /* 0x1614: the prop of an idle move */
    u8 pad_1618[8];
    struct Moby *clank_pack_moby; /* 0x1620: Clank's own pack, when you play as Clank */
    struct Moby *antenna_moby; /* 0x1624: glow of Clank's antenna, when you play as Clank */
    f32 glow_phase; /* 0x1628: phase of the hero moby's colour pulse (update_hero_and_equipped_item_glows) */
    f32 antenna_glow_size; /* 0x162C */
    s32 vehicle_hp; /* 0x1630: health of Giant Clank, 200 at the start */
    s16 vehicle_hud_element; /* 0x1634: the HUD element with the health of giant Clank, -1 none */
    s16 vehicle_triangle_cooldown; /* 0x1636: Giant Clank: no Triangle attack until it is 0 */
    u8 pad_1638[8];
    Vec4 target_pose; /* 0x1640: where APPROACH_TARGET_POSE walks to; f[3] is the yaw to stand with */
    s32 target_pose_quick; /* 0x1650: do not wait for the end of the stop animation */
    u8 pad_1654[12];
    s32 sink_jump_count; /* 0x1660: jumps in a row out of quicksand or off burning ground */
    u8 pad_1664[12];
    struct MobyTrail trail; /* 0x1670: trail of moby copies following hero.moby */
    struct MobyTrail wrench_trail; /* 0x17B0: behind the thrown wrench (thrown_wrench_transform_history) */
    struct HeroEase
        item_eases[3]; /* 0x18F0: eased records, kind 5 set when an item slot is ready (hero_update_items) */
    Vec4 pos_history[32]; /* 0x1B00: ring of 32 quads indexed by pos_history_index */
    u8 saved_pos_rot[32]; /* 0x1D00 */
    f32 stick_x; /* 0x1D20: stick vector (d-pad when the stick is idle) */
    f32 stick_y; /* 0x1D24 */
    u8 pad_1D28[40];
    Vec4 glow_pos[4]; /* 0x1D50: three points of the Hologuise; [3] the pack or the antenna */
    struct Manip slot5_spin; /* 0x1D90: manipulator record (animate_hero_slot4_and_slot5_visuals) */
    Vec4 draw_queue_vec[8]; /* 0x1DD0: quad positions */
    s32 draw_queue_val[8]; /* 0x1E50: colors/values */
    f32 draw_queue_f0[8]; /* 0x1E70: size/param0 */
    f32 draw_queue_f1[8]; /* 0x1E90: size/param1 */
    s16 draw_queue_count; /* 0x1EB0: queued quad count */
    s16 glow_draw_queued; /* 0x1EB2: 1: draw_hero_glow_quads is asked for in this frame */
    u8 pad_1EB4[12];
    MobyWalk bot_walk; /* 0x1EC0: of the Doom Bot that gets its turn */
    MobyHop bot_hop; /* 0x1F10 */
    u8 pad_1F50[16];
    struct Manip visibomb_fins[2]; /* 0x1F60: the manipulators that turn the fins of the missile */
    u8 *visibomb_missile; /* 0x1FE0: the missile that the player steers */
    u8 pad_1FE4[16];
    u8 drones_updated; /* 0x1FF4: how many had their turn this frame */
    u8 refill_drones; /* 0x1FF5: the Drone Device was used: make new ones */
    u8 drone_count; /* 0x1FF6 */
    u8 drones_ready; /* 0x1FF7: not fading out */
    f32 drone_phase; /* 0x1FF8: the circle of drones turns */
    struct Moby *drone_targets[9]; /* 0x1FFC: what they attack already */
    struct Moby *drones[6]; /* 0x2020 */
    u8 pad_2038[8];
    struct Moby *metal_detector_target; /* 0x2040: nearest oclass 0x25D moby (metal_detector_update) */
    f32 detector_target_dist; /* 0x2044: distance to metal_detector_target; 100000 when none */
    s32 metal_detector_near; /* 0x2048: the Metal Detector is within 20 of its target: shows the exclamation mark */
    u8 pad_204C[4];
    struct Moby *suction_mobys[10]; /* 0x2050: the mobies on their way into the Suck Cannon */
    s32 sucked_moby_count; /* 0x2078 */
    s32 suck_cannon_incoming; /* 0x207C */
    struct Moby *moby; /* 0x2080: the hero's moby */
    struct HeroState state; /* 0x2084 */
    u8 vehicle_mode; /* 0x20A4: HERO_AS_*: who the player is */
    u8 hide_hero; /* 0x20A5: also hides the items */
    u8 force_wrench; /* 0x20A6: takes the Wrench in hand (hero_switch_item) */
    u8 item_select_blocked; /* 0x20A7: no item can be taken in hand */
    u8 item_anim_active; /* 0x20A8: an item is in use */
    u8 wading; /* 0x20A9: in water 0.25 to 0.85 deep */
    u8 item_anim_held; /* 0x20AA: ItemDef.anim_held of the item in use */
    u8 item_hands; /* 0x20AB: ItemDef.hands of the item in slot 0 */
    u8 item_use_locked; /* 0x20AC: items do nothing */
    u8 tilt_disabled; /* 0x20AD: the hero neither tilts nor moves by themselves */
    u8 hide_wrench; /* 0x20AE: hides the item in hand when it is the Wrench */
    u8 hide_item; /* 0x20AF: hides the item in hand */
    u8 hydro_tank_full; /* 0x20B0: a 0/1 flag; read unsigned by hydrodisplacer_update (Lombyte's project: s8) */
    u8 fall_fade_pending; /* 0x20B1: the screen is black and the level starts again, after any death */
    u8 quick_drops; /* 0x20B2: on a hoverboard: bolts fly to the hero at once (SetDeathBits) */
    u8 gravity_mode; /* 0x20B3: enum HeroGravityMode */
    u8 short_flames; /* 0x20B4: how often the Pyrocitor was only used for a moment; three times gives a help text */
    u8 short_beams; /* 0x20B5: the same for the Tesla Claw */
    u8 pad_20B6[2];
    s32 pending_item[7]; /* 0x20B8: per slot: item to switch to */
    s32 selected_item[7]; /* 0x20D4: per slot: item after a switch */
    s32 saved_item[7]; /* 0x20F0: per slot: item kept while another is forced in */
    s32 restore_item[7]; /* 0x210C: per slot: 1 puts saved_item back */
    f32 yaw_history[32]; /* 0x2128: ring of 32 yaws (motion.rot.z) indexed by yaw_history_index */
    s32 yaw_history_index; /* 0x21A8: yaw_history ring index */
    s32 yaw_ring_count; /* 0x21AC: yaw_history ring count */
    s32 pos_history_index; /* 0x21B0: pos_history ring index */
    s32 pos_history_count; /* 0x21B4: pos_history ring count */
    s32 item_history_index; /* 0x21B8: next row of item_history */
    s32 item_history_count; /* 0x21BC */
    s32 item_history_delay; /* 0x21C0: how many of the last rows count */
    u8 cheat_moves[16]; /* 0x21C4: ring of the last moves, to find the cheat codes in */
    s32 cheat_moves_index; /* 0x21D4 */
    struct HeroDelayedSound delayed_sounds[8]; /* 0x21D8 */
    union {
        struct {
            s32 grind_voice; /* 0x2218: voice of sound slot 0, -1 = none (slots 0-7 run to 0x2234) */
            s32 wrench_voice; /* 0x221C: voice of sound slot 1: the wrench in the air */
            s32 voice_slot2; /* 0x2220 */
            s32 voice_slot3; /* 0x2224 */
            s32 voice_slot4; /* 0x2228 */
            s32 pack_swim_voice; /* 0x222C */
            s32 voice_slot6; /* 0x2230 */
            s32 board_boost_voice; /* 0x2234 */
        };
        s32 sound_slots[8];
    };
    /* 0x2238: for each of sound_slots the moby that the sound plays on, 0 = hero.moby */
    struct Moby *sound_slot_mobys[8];
    u8 pad_2258[24];
    s32 fidget_index; /* 0x2270: row of idle_fidgets; nothing reads it */
    s32 look_target; /* 0x2274: moby the hero looks at (update_hero_target_tracking) */
    struct Moby *linked_moby; /* 0x2278: its animation follows the hero's: the hoverboard */
    s16 *linked_anims; /* 0x227C: pairs of hero animation and its own one, ends with -1 */
    struct Moby *damage_source_moby; /* 0x2280 */
    s32 camera_id; /* 0x2284: the camera this state asks for (Camera.id); 0: the follow camera */
    f32 reach_distance; /* 0x2288 */
    f32 reach_height; /* 0x228C */
    f32 stop_decel; /* 0x2290: how fast STOP brakes; nothing reads it */
    s32 item_hold_anim; /* 0x2294 */
    s32 item_anim_item_id; /* 0x2298 */
    f32 stick_magnitude; /* 0x229C: 0 to 1 */
    s32 underwater_air; /* 0x22A0: 10000 is full and lasts 15 seconds */
    f32 water_depth; /* 0x22A4: from the ground to the surface */
    struct HeroHealth health; /* 0x22A8 */
    s32 wall_jump_used; /* 0x22B4: the next wall must face the other way */
    f32 current_path_dist; /* 0x22B8: distance to the nearest path that carries, this frame (water_current_update) */
    u8 pad_22BC[4];
    void *antenna_flash_request; /* 0x22C0: flash to start: 1 to 4, also picks the sound */
    s32 slot3_anim_timer; /* 0x22C4 */
    s16 item_near_wall; /* 0x22C8: 1 when a wall ahead makes the hero lift the item */
    u8 hover_active; /* 0x22CA: THRUSTER_HOVER, and after it until another move ends it */
    u8 vent_updraft; /* 0x22CB: a gas vent blows the hero up */
    s16 vehicle_start_state; /* 0x22CC: the state that enter_hero_vehicle_mode began with */
    s16 condition_anim; /* 0x22CE: which one (select_hero_condition_animation_id) */
    u8 pad_22D0[2];
    s16 item_selector_timer; /* 0x22D2: set on a pad bit-0x10 press; no C code reads it */
    s16 quick_swap_tap_timer; /* 0x22D4: countdown set on pad bit 0x10 press */
    s16 quick_swap_tap_window; /* 0x22D6: countdown; nonzero with quick_swap_tap_timer switches pending_item[0] */
    s16 pack_disabled; /* 0x22D8 */
    s16 path_constrain_pending; /* 0x22DA: not 0: a path keeps the hero inside in this frame */
    s16 scale_sequence_step; /* 0x22DC: step in hero_scale_sequence_table, 0 off */
    s16 vehicle_toggle_timer; /* 0x22DE: puts the Hologuise on or off when it comes to 0 */
    s16 glow_pulse_level; /* 0x22E0 */
    s16 pad22E2; /* 0x22E2 */
    s32 hologuise_glow_color; /* 0x22E4: colour of the Hologuise glow */
    f32 slot4_glow_phase; /* 0x22E8: of items[4].moby */
    f32 slot4_glow_phase2; /* 0x22EC: of items[4].moby2 */
    f32 slot5_glow_phase; /* 0x22F0: of items[5].moby, and the turn of its joint */
    s32 color_fade_active; /* 0x22F4: tint_color gets darker each frame, down to black */
    s32 tint_color; /* 0x22F8 */
    s16 antenna_flash_timer; /* 0x22FC: frames left of the flash of Clank's antenna */
    s16 antenna_flash_kind; /* 0x22FE: its colour: 1 to 4 */
    s32 antenna_glow_color; /* 0x2300: colour of the antenna */
};

typedef struct Hero Hero;
typedef struct HeroState HeroState;
typedef struct HeroMotion HeroMotion;
typedef struct HeroItemSlot HeroItemSlot;
typedef struct HeroRandTimer HeroRandTimer;
typedef struct HeroHealth HeroHealth;
typedef struct HeroEase HeroEase;
typedef struct HeroVelocityKey HeroVelocityKey;
typedef struct MobyTrail MobyTrail;

/* The hero again from &hero->motion.pos (0x80), for code that keeps only that address */
#define HERO_OF_POS(pos) ((Hero *)((char *)(pos) - 128))

#endif /* HERO_H */
