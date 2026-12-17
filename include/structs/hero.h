#ifndef HERO_H
#define HERO_H

/*
 * The hero (Ratchet, D_0013F450) and the records inside it: motion, state,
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
#include "structs/vector.h"
#include "enums/hero_state.h"
#include "structs/spline.h"

struct Moby;
struct MobyAnimSlot;

/*
 * A trail of moby copies following a source moby (shared/gameplay/state/00261968.c):
 * FUN_L00_00262500 sets the source, FUN_L00_00262528 adds a copy,
 * update_moby_transform_history records the source's last 8 positions and places each copy
 * `delay` frames behind, FUN_L00_00262840 removes the copies.
 */
struct MobyTrail {
    Vec4 pos[8];                   /* 0x00: ring of source positions */
    Vec4 rot[8];                   /* 0x80: ring of source rotations */
    s32 copy_fade[4];              /* 0x100: start of copy moby byte 0x23; all 0 ends the trail */
    s32 delay[4];                  /* 0x110: frames each copy lags behind */
    struct Moby *copies[4];        /* 0x120 */
    s16 head;                      /* 0x130: next ring slot */
    s16 count;                     /* 0x132: ring entries filled (max 8) */
    struct Moby *source;           /* 0x134 */
    s32 copy_count;                /* 0x138: copies in use (max 4) */
    s32 active;                    /* 0x13C */
};

/*
 * One of the hero's four item slots (hero.items[i], 0x1090 + i * 0x50); slot 0
 * holds the equipped gadget (load_hand_gadget). FUN_L00_0020fca8(i, v) releases
 * slot i: stores v at +0x14, sets state 3 (calling the moby's +0x74 callback
 * once), clears state and item and removes both mobys (slot 3 keeps moby2).
 * hero_slot_moby / hero_slot_item_id return a ready slot's moby / item id.
 * A slot change clears +0x1A, sets +0x20 to 3 and blends the moby (2, 0, 2).
 */
/* A 0xB0-byte record FUN_L00_00205168 eases toward its targets; the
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

/* A manipulator record eased by FUN_L00_00205168: it moves rot and pos toward
   their targets, then rebuilds quat, scale3 and translation (the part
   attach_manipulator, FUN_0020cb10, hands to the moby) from them. */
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

/* A manipulator record: an eased transform attached to one of the hero's
   joints while rand_timer runs (update_hero_rotation_targets_and_random_manipulators). */
/* A sound the hero makes after some frames (queue_hero_sound). */
struct HeroDelayedSound {
    s16 used;
    s16 sound;
    s16 delay;
    s16 flags; /* for Moby_PlaySound */
};

struct HeroManipulator {
    u8 anim_joint; /* 0x00 */
    u8 attached; /* 0x01 */
    u8 unk2; /* 0x02 */
    u8 absolute; /* 0x03 */
    u8 pad_4[8];
    f32 blend; /* 0x0C */
    Vec4 quat; /* 0x10 */
    Vec4 scale3; /* 0x20 */
    Vec4 translation; /* 0x30 */
};

/* Values of Hero.vehicle_mode. */
enum HeroForm {
    HERO_AS_RATCHET = 0,
    HERO_AS_CLANK = 1,
    HERO_AS_GIANT_CLANK = 2,
    HERO_AS_HOLOGUISE = 3 /* Ratchet dressed as a robot */
};

/* Values of HeroItemSlot.state. */
enum HeroItemState {
    HERO_ITEM_EMPTY = 0,
    HERO_ITEM_READY = 2,
    HERO_ITEM_RELEASED = 3 /* being put away */
};

struct HeroItemSlot {
    struct Moby *moby; /* 0x00: item moby */
    struct Moby *moby2; /* 0x04: second item moby */
    u8 pad_08[4];
    struct Moby *glow_moby; /* 0x0C: items[3]: the glow of the pack */
    s32 button_mask; /* 0x10: pad buttons that hold the gadget states */
    s32 respawn_frame; /* 0x14: set on release */
    s16 timer; /* 0x18: counts down; a slot change waits for 0 */
    u8 thrown; /* 0x1A: cleared on a slot change */
    u8 released_frames; /* 0x1B: counts releases (hero_update_items, state 3) */
    u8 switch_lock; /* 0x1C: 2 blocks a slot change, 1 reloads timer */
    u8 timer_reload; /* 0x1D: timer reload value */
    u8 pad_1E[2];
    s32 ready_frames; /* 0x20 */
    s32 state; /* 0x24: 0 empty, 2 ready, 3 released */
    s32 item_id; /* 0x28: item in the slot */
    f32 glow_phase; /* 0x2C: phase of the item moby's colour pulse */
    f32 dust_size; /* 0x30: items[6]: dust at the hero's feet (configure_hero_point_effect_emission) */
    f32 dust_size_range; /* 0x34: so much more or less */
    s32 dust_frames; /* 0x38: frames left */
    s16 dust_count; /* 0x3C: puffs a frame at each foot */
    u16 dust_flags; /* 0x3E: 1 flies the way the hero faces, 0x80 off */
    s32 locked_on; /* 0x40: items[6]: aim lock (func_L00_002B33E8) */
    u8 pad_44[4];
    struct Moby
        *lock_target; /* 0x48: items[6]: the moby the weapons lock on to while unk40 is set (func_L00_002B33E8) */
    f32 lock_yaw; /* 0x4C: items[6]: aim yaw (func_L00_002CDAB8) */
};

/*
 * One key of the hero's per-state vertical velocity curve (hero.velocity_keys[i]),
 * run by hero_integrate_velocity between state frames velocity_keys_start_frame and velocity_keys_end_frame. Entering a
 * key sets hero.key_velocity to value * D_0015ED70 (-1000000 keeps it); each later
 * frame adds delta * D_0015ED70. A key lasts scale_game_frames(frames).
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
    Vec4 momentum; /* 0x150: copied from resolved_velocity/displacement on hero_set_state */
    f32 speed_xy; /* 0x160: current horizontal speed per frame; eases toward ground_speed, capped at frame_time * 52 */
    f32 flat_speed; /* 0x164 */
    f32 forward_speed; /* 0x168 */
    f32 move_slope; /* 0x16C */
    Vec4 move_dir; /* 0x170 */
    f32 move_yaw; /* 0x180: angle, compared with rot.z */
    f32 yaw_rate; /* 0x184 */
    f32 yaw_error; /* 0x188 */
    u8 pad_18C[4];
};

/* Random-interval timer run by FUN_L00_00205600 (hero + 0xFF0) */
struct HeroRandTimer {
    s32 fired; /* 0xFF0: 1 once the deadline passed */
    s32 deadline; /* 0xFF4: frame count to wait for */
    s32 range; /* 0xFF8: random span; 0 holds the timer off */
};

/* State machine bookkeeping (hero + 0x2084) */
struct HeroState {
    s32 current; /* 0x2084: state id; hero_set_state sets it */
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
    s32 vehicle_mode_hp; /* 0x22AC: swapped with health.hp */
    s16 saved_hp; /* 0x22B0: s16 copy of health.hp */
    s16 fall_voice_slot; /* 0x22B2: the cry of a deadly fall */
};

/*
 * The player character at D_0013F350 (sizeof 0x2300). Only fields that matched
 * code in src/ or src/overlays uses are listed; unkXXX = meaning not known yet,
 * pad_XXX = no named access. Some level overlays read the item-slot mobys and
 * 0x2080 as raw bytes, and one view reads 0x560 as an int *.
 * Notes on unknown fields:
 *   wall_contact_normal / wall_contact_point - copied from the collision hit
 *   high_jump_drift_speed / ledge_jump_speed - speeds eased in and scaled into velocity
 *   item_selector_timer         - set on a pad bit-0x10 press (no C reader yet)
 *   path_constrain_pending         - nonzero makes FUN_L00_002133a8 call FUN_L00_002347c0
 * Item switching (hero_switch_item): a nonzero pending_item[i] that differs
 * moves into selected_item[i] and changes slot i; saved_item[i] keeps the
 * slot's item while 0x1C, 0x1D, 6 or 4 is forced in (0x26 when it was empty).
 * hero_set_state copies state.current/control_mode/state_timer into the prev
 * fields, zeroes state.step and state_timer and clears trail.
 */
struct Hero {
    f32 rot_matrix[16]; /* 0x00: matrix */
    f32 inv_rot_matrix[16]; /* 0x40 */
    struct HeroMotion motion; /* 0x80 */
    f32 target_speed; /* 0x190: horizontal speed ground_speed eases toward; the stick handler writes it (0 with the stick centred) */
    f32 ground_speed; /* 0x194: horizontal speed target this frame (0.095 running, i.e. 5.7 u/s at 60 fps; 0 idle) */
    s32 state_timer; /* 0x198: frames in the current state */
    s32 control_mode_timer; /* 0x19C */
    s32 step_frames; /* 0x1A0 */
    s32 anim_seq_frames; /* 0x1A4 */
    s32 stick_held_frames; /* 0x1A8 */
    s32 stick_idle_frames; /* 0x1AC */
    s16 ledge_probe_cooldown; /* 0x1B0 */
    s16 item_select_unlock_timer; /* 0x1B2: the item wheel opens even if it is blocked (never set here) */
    s32 wall_jump_window; /* 0x1B4 */
    s32 long_jump_lockout; /* 0x1B8 */
    s32 item_anim_frames; /* 0x1BC */
    s32 invulnerable_frames; /* 0x1C0 */
    s32 move_lock_timer; /* 0x1C4 */
    s16 rail_grab_lockout; /* 0x1C8: no new rail until it is 0 */
    s16 rail_catch_grace; /* 0x1CA */
    s32 collision_off_frames; /* 0x1CC */
    s32 item_release_timer; /* 0x1D0: stands still at least this long after an item */
    s32 jump_buffer_lockout; /* 0x1D4 */
    s16 jump_lockout_timer; /* 0x1D8 */
    s16 item_hold_up_timer; /* 0x1DA: set when the hero switches to an item they hold up */
    s16 condition_anim_timer; /* 0x1DC: runs while condition_anim shows */
    s16 dive_lockout; /* 0x1DE: no dive until it is 0 (never set here) */
    s16 rail_ride_timer; /* 0x1E0: runs while a rail in the level carries the hero */
    s16 still_frames; /* 0x1E2 */
    s16 rail_grab_cooldown; /* 0x1E4 */
    s16 grapple_lockout_timer; /* 0x1E6 */
    s16 fidget_cooldown; /* 0x1E8 */
    s16 wall_push_timer; /* 0x1EA: frames the wall still pushes the hero away */
    s16 unk1EC; /* 0x1EC */
    s16 hurt_glow_timer; /* 0x1EE */
    s16 ledge_ahead_timer; /* 0x1F0: a jump will reach a ledge */
    s16 jump_lock_timer; /* 0x1F2 */
    s16 carried_timer; /* 0x1F4: a moving platform carries the hero */
    s16 path_push_timer; /* 0x1F6: runs after the hero was pushed back inside a path */
    s16 ground_tilt_timer; /* 0x1F8: the hero tilts with the ground while it runs */
    u8 pad_1FA[6];
    Vec4 wall_contact_normal; /* 0x200 */
    Vec4 wall_contact_point; /* 0x210 */
    f32 capsule_top; /* 0x220 */
    f32 capsule_bottom; /* 0x224 */
    f32 capsule_top_target; /* 0x228 */
    f32 capsule_bottom_target; /* 0x22C */
    f32 capsule_radius_target; /* 0x230 */
    f32 capsule_radius; /* 0x234 */
    f32 capsule_radius_velocity; /* 0x238: velocity of the capsule_radius spring (update_hero_collision_capsule_dimensions) */
    u8 *coll_hit_moby; /* 0x23C: moby of the last push-out collision hit */
    s32 moby_ahead; /* 0x240: the moby that a probe ahead of the hero hit */
    f32 wall_push_speed; /* 0x244 */
    f32 wall_probe_distance; /* 0x248 */
    u8 pad_24C[4];
    f32 wall_normal_pitch; /* 0x250 */
    u8 wall_probe_moby_in_class_range; /* 0x254 */
    u8 wall_probe_hit_moby; /* 0x255 */
    u8 pad_256[1];
    u8 wall_hit; /* 0x257 */
    f32 edge_drop_depth; /* 0x258 */
    f32 edge_probe_offset; /* 0x25C */
    s32 edge_ahead; /* 0x260 */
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
    f32 downhill_yaw; /* 0x2EC */
    f32 water_surface_z; /* 0x2F0 */
    f32 sink_surface_z; /* 0x2F4 */
    s32 in_water_frames; /* 0x2F8 */
    struct Moby *ground_moby; /* 0x2FC: moby the ground probe hit (0 = level ground) */
    s32 grounded_frames; /* 0x300: frames on the ground */
    f32 ground_spring_velocity; /* 0x304 */
    s16 magnet_mode; /* 0x308: 1 while the Magneboots hold the hero on magnetic ground; 2 is tested, never set */
    s16 on_flagged_ground_moby; /* 0x30A */
    union {
        s16 s;
        u16 u;
    } frames_off_ground; /* 0x30C: read signed, incremented unsigned */
    union {
        s16 s;
        u16 u;
    } air_frames; /* 0x30E: frames off the ground, 0 on landing */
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
    s16 run_start_blending; /* 0x3BC */
    s16 run_quick_turn; /* 0x3BE: turns faster after a fresh push of the stick */
    u8 pad_3C0[16];
    s32 velocity_keys_start_frame; /* 0x3D0 */
    s32 velocity_keys_end_frame; /* 0x3D4 */
    f32 keyed_move_target_frame; /* 0x3D8 */
    f32 keyed_apex_anim_frame; /* 0x3DC: always the same as apex_anim_frame; nothing reads it */
    s32 keyed_anim_target_frame; /* 0x3E0 */
    struct HeroVelocityKey
        *velocity_keys; /* 0x3E4: keys run by hero_integrate_velocity while velocity_keys_active is set */
    s32 velocity_key; /* 0x3E8: current key in velocity_keys, -1 before the first */
    s32 velocity_key_frames; /* 0x3EC: frames spent in the current key */
    f32 key_velocity; /* 0x3F0: value added to velocity.z each frame */
    f32 long_jump_speed; /* 0x3F4 */
    f32 fall_gravity; /* 0x3F8 */
    u8 pad_3FC[4];
    Vec4 takeoff_pos; /* 0x400 */
    f32 smoothed_ground_z; /* 0x410 */
    f32 air_turn_rate; /* 0x414 */
    s32 rail_land_frames; /* 0x418: set when velocity.z clamps to rail_point.z, counts up */
    s16 velocity_keys_active; /* 0x41C */
    s16 past_jump_apex; /* 0x41E: set to 1 when gravity_z(velocity) < 0.001 */
    s32 takeoff_frame; /* 0x420: per-state scale_game_frames(N), compared with state_timer */
    f32 air_stick_speed; /* 0x424 */
    f32 jump_push; /* 0x428 */
    f32 jump_push_total; /* 0x42C */
    f32 jump_height; /* 0x430 */
    f32 jump_capsule_bottom; /* 0x434 */
    f32 high_jump_drift_yaw; /* 0x438 */
    f32 takeoff_yaw; /* 0x43C */
    f32 apex_anim_frame; /* 0x440 */
    f32 target_anim_frame; /* 0x444 */
    f32 jump_land_anim_frame; /* 0x448 */
    s32 frames_to_land; /* 0x44C */
    s32 high_jump_dir; /* 0x450: stick_direction_vs_facing() at the start */
    f32 air_target_speed; /* 0x454 */
    f32 high_jump_drift_speed; /* 0x458 */
    f32 ledge_jump_speed; /* 0x45C */
    Vec4 wall_plane; /* 0x460: the wall at hand; f[3] is its yaw */
    Vec4 wall_jump_plane; /* 0x470: the wall they last jumped off */
    f32 air_speed_step_up; /* 0x480 */
    f32 jump_decel; /* 0x484 */
    f32 jump_height_start; /* 0x488 */
    f32 jump_height_max; /* 0x48C */
    f32 fall_start_distance; /* 0x490 */
    f32 jump_anim_retime_scale; /* 0x494 */
    s16 jump_rise_frames; /* 0x498 */
    s16 jump_max_frames; /* 0x49A */
    s16 foot_smoke_timer; /* 0x49C */
    s16 foot_spark_timer; /* 0x49E */
    f32 jump_gravity; /* 0x4A0 */
    s16 jump_blocked_ahead; /* 0x4A4 */
    s16 glide_min_frames; /* 0x4A6: a jump turns into a glide only after this many frames */
    s16 jump_from_ice; /* 0x4A8 */
    s16 fall_delay_frames; /* 0x4AA */
    s16 jump_allows_items; /* 0x4AC */
    u8 can_chain_high_jump; /* 0x4AE */
    u8 can_double_jump; /* 0x4AF */
    f32 rise_fall_gravity; /* 0x4B0 */
    u8 pad_4B4[4];
    f32 past_apex; /* 0x4B8 */
    s32 predicted_land_frames; /* 0x4BC */
    f32 rise_fall_target_frame; /* 0x4C0 */
    s32 rise_fall_land_frames; /* 0x4C4 */
    u8 pad_4C8[8];
    Vec4 ledge_hang_pos; /* 0x4D0 */
    f32 ledge_top_z; /* 0x4E0: ledge height */
    f32 ledge_normal_yaw; /* 0x4E4 */
    s32 ledge_found; /* 0x4E8 */
    f32 ledge_pull_gravity; /* 0x4EC */
    f32 ledge_smoothed_z; /* 0x4F0 */
    u32 ledge_flags; /* 0x4F4: ledge flags, bit 0: no headroom above the ledge */
    s32 ledge_moby; /* 0x4F8: first argument of update_hero_attachment */
    u8 pad_4FC[4];
    Vec4 rail_point; /* 0x500 */
    Vec4 joint9_world_pos; /* 0x510 */
    Vec4 joint14_world_pos; /* 0x520 */
    Vec4 root_joint_pos; /* 0x530 */
    Vec4 prev_rail_point; /* 0x540 */
    Vec4 jump_target_pos; /* 0x550 */
    struct Spline *rail_spline; /* 0x560 */
    s32 rail_segment; /* 0x564 */
    f32 rail_seg_frac; /* 0x568 */
    s32 grind_rail; /* 0x56C */
    s32 rail_off_frames; /* 0x570 */
    f32 grind_speed; /* 0x574 */
    s32 grind_direction; /* 0x578 */
    f32 rail_dir_yaw; /* 0x57C */
    f32 rail_pitch; /* 0x580 */
    s32 rail_spline_loops; /* 0x584 */
    f32 grind_yaw_offset; /* 0x588 */
    s32 grind_anim_variant; /* 0x58C */
    s32 rail_switching; /* 0x590 */
    struct Spline *transfer_from_spline; /* 0x594 */
    s32 prev_rail_segment; /* 0x598 */
    f32 prev_rail_seg_frac; /* 0x59C */
    s32 transfer_from_loops; /* 0x5A0: rail_spline_loops of transfer_from_spline */
    s32 rail_transfer_frames; /* 0x5A4 */
    s32 grind_pose; /* 0x5A8 */
    union {
        f32 f;
        s32 i;
    } grind_slope_speed; /* 0x5AC: written as a float and zeroed as an int */
    f32 grind_base_speed; /* 0x5B0 */
    s32 grind_hook_flying; /* 0x5B4: the Swingshot hook is on its way from a rail */
    s32 rail_gap_ahead; /* 0x5B8: a jump now waits for the end of the rail (assumed) */
    s16 rail_gap_reached; /* 0x5BC: (assumed) */
    s16 grind_hit; /* 0x5BE: the hero was hurt on a rail */
    s32 rail_jump_queued; /* 0x5C0 */
    s32 rail_gap_jump; /* 0x5C4 */
    f32 rail_jump_gravity; /* 0x5C8 */
    f32 grind_recoil_speed; /* 0x5CC */
    f32 rail_lean; /* 0x5D0 */
    f32 grind_lean_vel; /* 0x5D4 */
    struct Moby *grind_look_moby; /* 0x5D8 */
    f32 rail_snap_dist; /* 0x5DC */
    Vec4 grab_rail_point; /* 0x5E0 */
    struct Spline *follow_path_spline; /* 0x5F0 */
    s32 follow_path_segment; /* 0x5F4 */
    f32 rail_candidate_frac; /* 0x5F8 */
    s32 grab_rail_found; /* 0x5FC */
    s32 follow_path_end_frames; /* 0x600 */
    f32 follow_path_speed; /* 0x604 */
    u8 pad_608[4];
    s32 rail_candidate_kind; /* 0x60C */
    f32 grab_rail_yaw; /* 0x610 */
    f32 follow_path_pitch; /* 0x614 */
    union {
        f32 f;
        s32 i;
    } follow_path_offset; /* 0x618: how far off the path they may still be; a float, zeroed as an int */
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
    struct Moby *sink_effect_moby; /* 0x6A4 */
    f32 bob_phase; /* 0x6A8: an angle; the hero goes up and down while sinking and on the hoverboard */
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
    f32 ground_distance_history[32]; /* 0x7D0 */
    u8 pad_850[4];
    f32 board_vertical_speed; /* 0x854 */
    f32 board_fov_rate; /* 0x858: (assumed) how fast board_fov changes */
    f32 hoverboard_speed; /* 0x85C */
    f32 board_gravity; /* 0x860 */
    s32 boost_frames; /* 0x864 */
    f32 boost_speed; /* 0x868 */
    struct Moby *hoverboard_moby; /* 0x86C */
    s32 unk870; /* 0x870 */
    f32 board_air_yaw; /* 0x874 */
    f32 air_yaw_spring_vel; /* 0x878 */
    f32 board_fov; /* 0x87C: (assumed) field of view in a race, eased to 70 degrees */
    s32 trick_hud_handle; /* 0x880 */
    s16 board_boost_active; /* 0x884 */
    s16 landing_turn_delay; /* 0x886 */
    s16 board_jump_land_frames; /* 0x888 */
    s16 prev_air_frames; /* 0x88A */
    u8 steep_jump; /* 0x88C */
    u8 trick_input; /* 0x88D */
    u8 vert_ramp_launch; /* 0x88E */
    u8 air_pose_index; /* 0x88F */
    struct Moby *race_prize_giver; /* 0x890: moby that gives the prize after the race */
    s32 race_time_frames; /* 0x894: frame counter shown as m:ss.hh on the HUD (draw_hud_timer) */
    s16 race_path_node; /* 0x898 */
    s16 race_lap; /* 0x89A: shown + 1 (capped at 3) on the HUD */
    s16 board_jump_frames; /* 0x89C */
    s16 board_jump_cooldown; /* 0x89E */
    f32 board_floor_z; /* 0x8A0 */
    f32 wall_hit_yaw; /* 0x8A4: yaw away from the wall the hoverboard hit */
    s32 race_score; /* 0x8A8: count shown on the HUD (draw_hud_timer) */
    s16 high_jump_window; /* 0x8AC */
    u8 off_course_frames; /* 0x8AE */
    u8 off_course_reset_pending; /* 0x8AF */
    s16 height_ring_count; /* 0x8B0 */
    s16 ground_distance_history_index; /* 0x8B2 */
    struct LevelPath *race_path; /* 0x8B4 */
    union {
        f32 f;
        s32 i;
    } board_last_ground_z; /* 0x8B8: ground height of the last frame; read as a float, zeroed as an int */
    s16 hoverboard_airborne; /* 0x8BC */
    s16 board_respawn_delay; /* 0x8BE */
    s32 race_position; /* 0x8C0: 1..3 picks the HUD rank string */
    s32 boost_pad_timer; /* 0x8C4 */
    s16 wrong_way_path_point; /* 0x8C8 */
    s16 help_hint_frames; /* 0x8CA */
    s16 boost_min_frames; /* 0x8CC */
    u8 race_ammo; /* 0x8CE */
    u8 shot_cooldown; /* 0x8CF */
    Vec4 unk8D0; /* 0x8D0 */
    s32 swim_enter_frames; /* 0x8E0 */
    f32 swim_lean_vel; /* 0x8E4 */
    f32 swim_roll_velocity; /* 0x8E8 */
    f32 swim_yaw_rate; /* 0x8EC */
    s32 puff_timer; /* 0x8F0 */
    s32 swim_enter_timer; /* 0x8F4: nothing reads it */
    s16 pack_particle_timer; /* 0x8F8 */
    u8 pad_8FA[2];
    f32 drown_sink_speed; /* 0x8FC */
    s16 cw_turn_frames; /* 0x900 */
    s16 swim_square_hold_frames; /* 0x902 */
    s16 puff_count; /* 0x904 */
    s16 spray_count; /* 0x906 */
    s16 wake_count; /* 0x908 */
    s16 splash_effect_timer; /* 0x90A */
    s16 swim_hard_press_frames; /* 0x90C */
    s16 jump_button_frames; /* 0x90E */
    s32 swim_cross_tap_count; /* 0x910 */
    s32 last_cross_press_frame; /* 0x914 */
    u8 pad_918[8];
    Vec4
        move_impulse; /* 0x920: one-frame displacement; the hero update adds it to motion.pos and clears it (some states; zero while running) */
    f32 impulse_speed; /* 0x930: build_scaled_hero_move_impulse makes move_impulse from these three */
    f32 impulse_pitch; /* 0x934 */
    f32 impulse_yaw; /* 0x938 */
    u8 pad_93C[4];
    f32 fall_state_gravity; /* 0x940 */
    f32 stickless_decel; /* 0x944 */
    f32 fatal_fall_roll_rate; /* 0x948 */
    f32 fixed_pivot_rot_y; /* 0x94C */
    f32 pivot_rot_x_target; /* 0x950 */
    f32 fatal_fall_tumble_target_y; /* 0x954 */
    u8 pad_958[8];
    f32 grapple_pull_speed; /* 0x960 */
    struct Moby *grapple_target; /* 0x964 */
    s32 grapple_target_in_sight; /* 0x968 */
    f32 target_arrival_frames; /* 0x96C */
    f32 grapple_distance; /* 0x970 */
    s32 grapple_pull_ending; /* 0x974 */
    s32 grapple_swings; /* 0x978: the target is one to swing on, not one that pulls */
    f32 tether_radius; /* 0x97C */
    f32 grapple_target_radius; /* 0x980 */
    f32 grapple_target_dist; /* 0x984: score of grapple_target, as swing_target_dist */
    s32 swingshot_released; /* 0x988: the button was let go early */
    u8 pad_98C[4];
    struct Moby *swing_target; /* 0x990 */
    struct Moby *swing_target_moby; /* 0x994 */
    f32 swing_target_dist; /* 0x998 */
    s16 swing_hooked; /* 0x99C: the Swingshot hook holds */
    s16 swing_target_in_sight; /* 0x99E */
    f32 swing_rest_length; /* 0x9A0 */
    f32 swing_length; /* 0x9A4 */
    f32 swing_length_vel; /* 0x9A8 */
    f32 swing_yaw; /* 0x9AC */
    f32 swing_gravity; /* 0x9B0 */
    f32 swing_push_speed; /* 0x9B4 */
    f32 swing_yaw_vel; /* 0x9B8 */
    s16 swing_anim_dir; /* 0x9BC */
    s16 swing_entry_push; /* 0x9BE */
    u8 pad_9C0[4];
    f32 swing_rope_spring_k; /* 0x9C4 */
    f32 swing_rope_damping; /* 0x9C8 */
    f32 swing_rope_max_speed; /* 0x9CC */
    f32 rail_yaw; /* 0x9D0: rail yaw (rail_hero_motion_update) */
    f32 rail_ride_pitch; /* 0x9D4 */
    u8 pad_9D8[4];
    f32 rail_speed; /* 0x9DC: rail speed, eased toward the rail's speed */
    f32 rail_pull_step; /* 0x9E0: pull toward the rail, capped at the distance */
    f32 roll_spring_velocity; /* 0x9E4 */
    f32 rail_ride_pitch_vel; /* 0x9E8 */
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
    s32 attack_record; /* 0xA60 */
    s32 wrench_hit_latch; /* 0xA64: a swing has hit a moby and played its sound; each melee state clears it */
    f32 pushback_yaw; /* 0xA68 */
    f32 speed_scale; /* 0xA6C: multiplier on the run target in some states (target = frame_time * 5.7 * speed_scale); 1.0 normally */
    f32 slam_descending; /* 0xA70 */
    f32 aim_yaw; /* 0xA74: gadget aim yaw (launch_hero_wrench) */
    f32 aim_pitch; /* 0xA78: gadget aim pitch */
    s32 crouch_swing_flip; /* 0xA7C: flips on every crouch swing; its lower half counts the throws */
    s32 last_landed_moby; /* 0xA80 */
    u8 *vehicle_moby; /* 0xA84 */
    struct Moby *own_moby; /* 0xA88: Ratchet's moby, while moby is the one the player plays as */
    void *vehicle_mode3_moby; /* 0xA8C */
    f32 anim_speed; /* 0xA90 */
    f32 anim_frame_rate; /* 0xA94 */
    s32 anim_flags; /* 0xA98 */
    s32 anim_changing; /* 0xA9C */
    s32 anim_blend_curve; /* 0xAA0 */
    s32 anim_blend_step; /* 0xAA4 */
    f32 anim_frame; /* 0xAA8 */
    f32 anim_frame_delta; /* 0xAAC */
    s32 anim_loop_frame; /* 0xAB0 */
    s32 queued_anim_frame; /* 0xAB4 */
    s32 queued_frame_request; /* 0xAB8 */
    u8 pad_ABC[580];
    struct MobyAnimSlot *hand_anim_slot[2]; /* 0xD00: hold the item in slot 0, one for each hand */
    struct MobyAnimSlot *held_item_anim_blend[2]; /* 0xD08: animation of using the item, one for each hand */
    struct MobyAnimSlot *condition_anim_slot; /* 0xD10: animation of being tired, short of air or hurt */
    s32 item_anim_fade; /* 0xD14: 1 fades held_item_anim_blend out, 2 does it fast */
    u8 pad_D18[8];
    f32 height_probe_pitch; /* 0xD20: angle the shadow probe goes down at */
    u8 pad_D24[12];
    struct HeroManipulator manipulators
        [7]; /* 0xD30: attached by update_hero_rotation_targets_and_random_manipulators while rand_timer runs */
    struct HeroManipulator clank_manipulators[4]; /* 0xEF0: the same for Clank on the back */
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
    u8 on_ice_ground; /* 0x12E2 */
    u8 on_slide_ground; /* 0x12E3 */
    u8 base_condition; /* 0x12E4 */
    u8 on_burning_ground; /* 0x12E5 */
    u8 on_quicksand; /* 0x12E6 */
    u8 on_magnet_ground; /* 0x12E7 */
    u8 selector_5; /* 0x12E8 */
    u8 selector_6; /* 0x12E9 */
    u8 on_slip_ground; /* 0x12EA */
    u8 on_deadly_ground; /* 0x12EB */
    u8 on_sink_ground; /* 0x12EC */
    u8 ground_sound_class; /* 0x12ED */
    u8 on_no_ledge_ground; /* 0x12EE */
    u8 pad_12EF;
    f32 item_history[16][3][4]; /* 0x12F0: rotations of the item in the hand, in the last frames */
    struct Moby *ship_moby; /* 0x15F0: the ship the hero is flying (l17 fighter_jet_update) */
    s16 ship_oclass; /* 0x15F4: its oclass, -1 when none */
    u8 ship_ammo; /* 0x15F6: shots left in the space levels; firing needs one and takes it */
    u8 ship_ammo_max; /* 0x15F7: ammo pips the ship HUD draws, lit while below ship_ammo */
    u8 unk15F8; /* 0x15F8 */
    u8 unk15F9; /* 0x15F9 */
    u8 unk15FA; /* 0x15FA */
    u8 unk15FB; /* 0x15FB */
    f32 ship_hp; /* 0x15FC: ship health; l17 subtracts collision damage and explodes the ship below 0 */
    f32 ship_hp_max; /* 0x1600: full ship_hp; the HUD bar shows ship_hp over it */
    f32 unk1604; /* 0x1604 */
    s32 ship_hp_percent; /* 0x1608: ship_hp as a percentage for the HUD */
    s16 unk160C; /* 0x160C */
    u8 unk160E; /* 0x160E */
    u8 ship_flags; /* 0x160F: 2 = being steered back from the edge or height limit of the space arena */
    u8 pad_1610[4];
    s32 fidget_moby; /* 0x1614: the prop of an idle move */
    u8 pad_1618[8];
    struct Moby *clank_pack_moby; /* 0x1620: Clank's own pack, when you play as Clank (assumed) */
    struct Moby *antenna_moby; /* 0x1624: glow of Clank's antenna, when you play as Clank */
    f32 glow_phase; /* 0x1628: phase of the hero moby's colour pulse (func_L00_002086C8) */
    f32 antenna_glow_size; /* 0x162C */
    s32 vehicle_hp; /* 0x1630 */
    s16 vehicle_anim_param; /* 0x1634 */
    s16 vehicle_triangle_cooldown; /* 0x1636 */
    u8 pad_1638[8];
    Vec4 target_pose; /* 0x1640 */
    s32 target_pose_quick; /* 0x1650: do not wait for the end of the stop animation */
    u8 pad_1654[12];
    s32 sink_jump_count; /* 0x1660 */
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
    struct HeroManipulator slot5_spin; /* 0x1D90: manipulator record (animate_hero_slot4_and_slot5_visuals) */
    Vec4 draw_queue_vec[8]; /* 0x1DD0: quad positions */
    s32 draw_queue_val[8]; /* 0x1E50: colors/values */
    f32 draw_queue_f0[8]; /* 0x1E70: size/param0 */
    f32 draw_queue_f1[8]; /* 0x1E90: size/param1 */
    s16 draw_queue_count; /* 0x1EB0: queued quad count */
    s16 glow_draw_queued; /* 0x1EB2: once flag for queueing FUN_L00_00207d40 */
    u8 pad_1EB4[28];
    f32 unk1ED0; /* 0x1ED0 */
    f32 unk1ED4; /* 0x1ED4 */
    f32 unk1ED8; /* 0x1ED8 */
    u8 pad_1EDC[8];
    f32 unk1EE4; /* 0x1EE4 */
    u8 pad_1EE8[32];
    s32 unk1F08; /* 0x1F08 */
    u8 pad_1F0C[4];
    Vec4 unk1F10; /* 0x1F10 */
    f32 unk1F20; /* 0x1F20 */
    f32 unk1F24; /* 0x1F24 */
    f32 unk1F28; /* 0x1F28 */
    u8 pad_1F2C[19];
    s8 unk1F3F; /* 0x1F3F */
    f32 unk1F40; /* 0x1F40 */
    u8 pad_1F44[28];
    struct HeroManipulator visibomb_fins[2]; /* 0x1F60: the manipulators that turn the fins of the missile (assumed) */
    u8 *visibomb_missile; /* 0x1FE0: the missile that the player steers */
    u8 pad_1FE4[17];
    u8 refill_drones; /* 0x1FF5 */
    u8 ammo_used; /* 0x1FF6 */
    u8 ammo_capacity; /* 0x1FF7 */
    u8 pad_1FF8[40];
    u8 *unk2020[6]; /* 0x2020: six moby slots, filled at the index a moby carries at +0x54 */
    u8 pad_2038[8];
    struct Moby *metal_detector_target; /* 0x2040: nearest oclass 0x25D moby (metal_detector_update) */
    f32 detector_target_dist; /* 0x2044: distance to metal_detector_target; 100000 when none */
    s32 nearby_moby_close; /* 0x2048 */
    u8 pad_204C[4];
    struct Moby *suction_mobys[10]; /* 0x2050: the mobies on their way into the Suck Cannon */
    s32 sucked_moby_count; /* 0x2078 */
    s32 suck_cannon_incoming; /* 0x207C */
    struct Moby *moby; /* 0x2080: the hero's moby */
    struct HeroState state; /* 0x2084 */
    u8 vehicle_mode; /* 0x20A4: HERO_AS_*: who the player is */
    u8 hide_hero; /* 0x20A5: also hides the items */
    u8 force_slot0_item8; /* 0x20A6: forces slot 0 to item 8 */
    u8 item_select_blocked; /* 0x20A7 */
    u8 item_anim_active; /* 0x20A8 */
    u8 wading; /* 0x20A9 */
    u8 item_anim_held; /* 0x20AA: ItemDef.anim_held of the item in use */
    u8 item_hands; /* 0x20AB: ItemDef.hands of the item in slot 0 */
    u8 item_use_locked; /* 0x20AC */
    u8 tilt_disabled; /* 0x20AD */
    u8 hide_wrench; /* 0x20AE: hides the item in hand when it is the Wrench */
    u8 hide_item; /* 0x20AF: hides the item in hand */
    u8 hydro_tank_full; /* 0x20B0: a 0/1 flag; read unsigned by func_L00_002E0E50 (Lombyte's project: s8) */
    u8 fall_fade_pending; /* 0x20B1 */
    u8 quick_drops; /* 0x20B2: on a hoverboard: what breaks drops its bolts in another way (assumed) */
    u8 gravity_mode; /* 0x20B3 */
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
            s32 grind_voice; /* 0x2218: voice of sound slot 0, -1 = none (slots 0-7 run to 0x2234, FUN_L00_00206c08) */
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
    union {
        struct Moby
            *unk2238[8]; /* 0x2238: per sound slot (grind_voice + i * 4): moby the sound plays on, 0 = hero.moby */
        struct Moby *sound_slot_mobys[8];
    };
    u8 pad_2258[24];
    s32 fidget_index; /* 0x2270 */
    s32 look_target; /* 0x2274: moby the hero looks at (update_hero_target_tracking) */
    struct Moby *linked_moby; /* 0x2278: its animation follows the hero's: the hoverboard */
    s16 *linked_anims; /* 0x227C: pairs of hero animation and its own one, ends with -1 */
    struct Moby *damage_source_moby; /* 0x2280 */
    s32 camera_id; /* 0x2284: the camera this state asks for (Camera.id); 0: the follow camera */
    f32 reach_distance; /* 0x2288 */
    f32 reach_height; /* 0x228C */
    f32 stop_decel; /* 0x2290 */
    s32 item_hold_anim; /* 0x2294 */
    s32 item_anim_item_id; /* 0x2298 */
    f32 stick_magnitude; /* 0x229C */
    s32 underwater_air; /* 0x22A0 */
    f32 water_depth; /* 0x22A4 */
    struct HeroHealth health; /* 0x22A8 */
    s32 wall_jump_used; /* 0x22B4: the next wall must face the other way */
    f32 current_path_dist; /* 0x22B8: distance to the nearest carrying path this frame (water_current_update keeps the minimum) */
    u8 pad_22BC[4];
    void *antenna_flash_request; /* 0x22C0: flash to start: 1 to 4, also picks the sound */
    s32 slot3_anim_timer; /* 0x22C4 */
    s16 item_near_wall; /* 0x22C8: 1 when a wall ahead makes the hero lift the item */
    u8 hover_active; /* 0x22CA */
    u8 vent_updraft; /* 0x22CB */
    s16 vehicle_start_state; /* 0x22CC */
    s16 condition_anim; /* 0x22CE: which one (select_hero_condition_animation_id) */
    u8 pad_22D0[2];
    s16 item_selector_timer; /* 0x22D2 */
    s16 quick_swap_tap_timer; /* 0x22D4: countdown set on pad bit 0x10 press */
    s16 quick_swap_tap_window; /* 0x22D6: countdown; nonzero with quick_swap_tap_timer switches pending_item[0] */
    s16 pack_disabled; /* 0x22D8 */
    s16 path_constrain_pending; /* 0x22DA */
    s16 scale_sequence_step; /* 0x22DC: step in hero_scale_sequence_table, 0 off */
    s16 vehicle_toggle_timer; /* 0x22DE */
    s16 glow_pulse_level; /* 0x22E0 */
    s16 pad22E2; /* 0x22E2 */
    s32 hologuise_glow_color; /* 0x22E4: colour of the Hologuise glow */
    f32 slot4_glow_phase; /* 0x22E8: of items[4].moby */
    f32 slot4_glow_phase2; /* 0x22EC: of items[4].moby2 */
    f32 slot5_glow_phase; /* 0x22F0: of items[5].moby, and the turn of its joint */
    s32 color_fade_active; /* 0x22F4 */
    s32 tint_color; /* 0x22F8 */
    s16 antenna_flash_timer; /* 0x22FC: frames left of the flash of Clank's antenna */
    s16 antenna_flash_kind; /* 0x22FE: its colour: 1 to 4 */
    s32 antenna_glow_color; /* 0x2300: colour of the antenna */
};

typedef struct Hero Hero;
typedef struct HeroState HeroState;
typedef struct HeroMotion HeroMotion;
typedef struct HeroItemSlot HeroItemSlot;
typedef struct HeroManipulator HeroManipulator;
typedef struct HeroRandTimer HeroRandTimer;
typedef struct HeroHealth HeroHealth;
typedef struct HeroEase HeroEase;
typedef struct HeroVelocityKey HeroVelocityKey;
typedef struct MobyTrail MobyTrail;

#endif /* HERO_H */
