/* Mobys of Pokitaru (level 11): the resort owner and the two boats, Bob, the inventor Fred, the teleporters, the
   bridges and doors that open by themselves, the water of the sewers, the tilting platforms, the Psytcopus, and the
   crates that the hero collects in the jet. docs/game/pokitaru.md tells how they belong together.
   Starts at 0x002CC828 (was vendor_002CC828.c).

   In this file, in order:
     The O2 Mask, and the curved door by Bob's shop: pokitaru_pickup_update
     Bob: bob_update
     The resort owner: resort_owner_update
     Fred, the inventor in the sewers: fred_pokitaru_update
     Teleporters: teleporter_318_update
     The path the hero may not leave: hero_path_constraint_trigger_update
     The rocket of the jet: spawn_ship_rocket
     The two boats: pokitaru_boat_update
     The bridge that builds itself: self_building_bridge_update
     The fan bridge: fan_bridge_update
     The water of the sewers: water_tile_update
     The doors of the sewers: sewer_door_update
     Tilting platforms: seesaw_platform_update
     The curved gate: curved_gate_update
     Crates for the jet: spawn_ship_crate
     Psytcopus: psytcopus_update */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/gold_bolts_and_teleporters.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "asm_functions/shared_levels.h"
#include "data/level_11.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/candidate_adjacency_masks.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/ripple_patches.h"
#include "enums/moby_class.h"
#include "structs/pad.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/system/memcard.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/trigger_switches_and_hoverboard.h"
#include "overlays/l11_pokitaru/ship_flight_and_oil_tanker.h"
#include "overlays/l11_pokitaru/hero_idle_animation.h"
#include "asm_functions/level_11.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/cheat.h"
#include "enums/special_item.h"
#include "pvars/floor_button.h"
#include "pvars/hydro_faucet.h"
#include "pvars/pokitaru.h"
#include "structs/moby_anim.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/gs_packet.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/water_look.h"
#include "structs/water_pool.h"
#include "structs/world_quad.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
#include "pvars/ship_rocket.h"
#include "overlays/shared/frame_counts.h"
extern char gSpecialItems[];
extern Hero g_hero;
extern char help_records[];
extern int pad0_pressed;

/* What the hero has or ever got. KEPT: the game reaches these entries through the ones of other items. */
#define HAS_THRUSTER_PACK gHaveHeliPack[ITEM_THRUSTER_PACK - ITEM_HELI_PACK]
#define HAS_O2_MASK gHaveHeliPack[ITEM_O2_MASK - ITEM_HELI_PACK]
#define GOT_O2_MASK gHavePersuader[11] /* items_acquired[ITEM_O2_MASK] */

#define MISSION_STATE(n) saved_mission_state[(n) + (g_current_level_index << 4)]

extern Moby *pokitaru_mobys MACRO_ADDR;
extern LevelPath *pokitaru_paths[];
extern LevelCuboid *pokitaru_cuboids MACRO_ADDR;
extern unsigned char saved_mission_state[];
extern int g_current_level_index MACRO_ADDR;
extern int pokitaru_game_mode MACRO_ADDR; /* the game mode */
extern unsigned char gCheats[] MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern unsigned char gHaveHeliPack[];
extern unsigned char gHavePersuader[];

/* The same as &pokitaru_mobys[n]. KEPT: with the number first, for the same code. */
#define POKITARU_MOBY(n) ((Moby *)((n) * sizeof(Moby) + (int)pokitaru_mobys))

/* ---- The O2 Mask, and the curved door by Bob's shop ---- */

/* Moby.state of the O2 Mask that lies in the level */
enum MaskPickupState {
    MASK_STARTS = 0,
    MASK_IS_HIDDEN = 1,
    MASK_CAN_BE_TAKEN = 2 /* nothing in this level sets it: the resort owner gives the mask (assumed: a leftover) */
};

/* The O2 Mask next to where the resort owner ends. It stays hidden in the finished game. */
void pokitaru_pickup_update(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    switch (m->state) {
        case MASK_STARTS:
            if (HAS_O2_MASK != 0) {
                DeleteMoby(m);
            } else {
                m->pos.z += 0.75f;
                m->flags |= MOBY_HIDDEN;
                m->state = MASK_IS_HIDDEN;
            }
            break;
        case MASK_IS_HIDDEN:
            break;
        case MASK_CAN_BE_TAKEN:
            /* BUG: the turned angle is thrown away, so the mask does not turn. */
            FastAddRots(m->rot.z, g_frame_time * DEG(270));
            if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < 2.0f) {
                HAS_O2_MASK = 1;
                GOT_O2_MASK = 1;
                memcard_Save(0, -1);
                help_request(HELP_O2_MASK, HELP_RECORD_O2_MASK);
                DeleteMoby(m);
            }
            break;
    }
}

/* One leaf of the curved door (MOBY_CLASS_CURVED_DOOR). The level has one; that one makes the other, mirrored. */
#define CURVED_DOOR_ANGLE 0.20769417f /* how far a leaf turns: 11.9 degrees. KEPT: DEG(11.9) is a bit more */

struct CurvedDoorVars {
    f32 turn_velocity; /* 0x00 */
    f32 shut_yaw; /* 0x04 */
    struct Moby *other_leaf; /* 0x08 0 for the mirrored one */
};

enum CurvedDoorState { CURVED_DOOR_STARTS = 0, CURVED_DOOR_SHUT = 1, CURVED_DOOR_OPENS = 2, CURVED_DOOR_OPEN = 3 };

/* The curved door: its leaves turn aside along the round wall. The resort owner opens it when they are safe. */
void curved_door_update(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    struct CurvedDoorVars *vars = (struct CurvedDoorVars *)m->pvars;
    int state = (unsigned char)m->state;
    switch (state) {
        case CURVED_DOOR_STARTS:
            m->state = CURVED_DOOR_SHUT;
            vars->shut_yaw = m->rot.z;
            if ((m->flags & MOBY_MIRRORED) == 0) {
                struct Moby *other = (struct Moby *)CreateMoby(MOBY_CLASS_CURVED_DOOR);
                other->draw_dist = m->draw_dist;
                other->update_dist = m->update_dist;
                other->flags = m->flags | MOBY_MIRRORED;
                qcopy(&other->pos, &m->pos);
                qcopy(&other->rot, &m->rot);
                vars->other_leaf = other;
                ((struct CurvedDoorVars *)other->pvars)->shut_yaw = m->rot.z;
            }
            break;
        case CURVED_DOOR_SHUT:
            break;
        case CURVED_DOOR_OPENS: {
            float open_yaw;
            if ((m->flags & MOBY_MIRRORED) == 0)
                open_yaw = FastAddRots(vars->shut_yaw, CURVED_DOOR_ANGLE);
            else
                open_yaw = FastSubRots(vars->shut_yaw, CURVED_DOOR_ANGLE);
            if (SteerAngleWithVelocity(&m->rot.z, open_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(20),
                                       g_frame_time_sq * DEG(20), g_frame_time * DEG(45)) == 0.0f)
                m->state = CURVED_DOOR_OPEN;
            break;
        }
    }
}

/* KEPT: gSpecialItems[POKITARU_CURVED_DOOR_IS_OPEN] through its own name, as a struct, for the same code. */
extern struct {
    unsigned char value;
    char pad[3];
} special_item_pokitaru_curved_door_open;

/* Opens both leaves of the curved door, and shows what is behind it on the map. */
void open_curved_door(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    struct CurvedDoorVars *vars = (struct CurvedDoorVars *)m->pvars;
    if (m->oclass == MOBY_CLASS_CURVED_DOOR && m->state == CURVED_DOOR_SHUT) {
        struct Moby *other;
        special_item_pokitaru_curved_door_open.value = m->state; /* 1 */
        m->state = CURVED_DOOR_OPENS;
        other = vars->other_leaf;
        if (other)
            other->state = CURVED_DOOR_OPENS;
    }
}

/* ---- Bob ---- */

extern int truncate_float_to_s32(float);

/* Vars of Bob. Which joint a JointTurn moves: 0 has the scale of the big head cheat, so it is the head. */
typedef struct BobVars {
    DialogState dialog; /* 0x000 */
    s32 talk_cuboid; /* 0x040 the hero has to be in it: right in front of Bob */
    u8 pad_044[44];
    JointTurn head; /* 0x070 */
    JointTurn body; /* 0x0F0 */
    f32 idle_target[4]; /* 0x170 what he looks at when nothing else is there */
    u8 pad_180[4];
    s32 look_at_hero_timer; /* 0x184 goes on after the hero stands still */
    s32 idle_look_timer; /* 0x188 until he looks at another place */
} BobVars;

enum BobState {
    BOB_STARTS = 0,
    BOB_WAITS = 1,
    BOB_TALKS = 2,
    BOB_IS_DONE = 3 /* the hero has the Thruster-Pack */
};

#define BOB_STEP_SELLS_PACK 2 /* DialogState.last_step */

/* Bob, who sells the Thruster-Pack at the Roboshack. While they stand still they look at the hero, or around. */
void bob_update(char *m) {
    struct Moby *moby = (struct Moby *)m;
    BobVars *vars = (BobVars *)moby->pvars;
    attach_big_head_cheat_manipulator(m);
    switch (moby->state) {
        case BOB_STARTS:
            if (HAS_THRUSTER_PACK != 0) {
                moby->state = BOB_IS_DONE;
            } else {
                moby->state = BOB_WAITS;
            }
            DialogRequest_Init(m, &vars->dialog);
            vars->dialog.range = 3.7f;
            break;
        case BOB_WAITS:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->talk_cuboid) != 0) {
                if (Npc_TryStartDialog(m, &vars->dialog) != 0) {
                    set_hero_in_front_of_moby_after_scene(2.7f, m);
                    moby->state = BOB_TALKS;
                }
            }
            break;
        case BOB_TALKS:
            if (pokitaru_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = BOB_WAITS;
                if (vars->dialog.last_step == BOB_STEP_SELLS_PACK) {
                    grant_inventory_item(ITEM_THRUSTER_PACK, 1);
                    set_checkpoint(&g_hero.motion.pos, &g_hero.motion.rot);
                    memcard_Save(0, -1);
                    clear_active_help_record();
                    help_request(HELP_POWER_SLAM, HELP_RECORD_POWER_SLAM);
                }
            }
            break;
    }
    {
        float target[4];
        float rate = 0.02f;
        float damping = 0.3f;
        int tracking = 0;
        if (moby->next_seq == 0) {
            char *hero_pos = &g_hero.motion.pos;
            tracking = 1;
            if (vec_distance_xy(&moby->pos, hero_pos) < 8.0f &&
                FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - moby->pos.x,
                                                     g_hero.motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(&g_hero.motion.displacement)) {
                    vars->look_at_hero_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->look_at_hero_timer);
                }
            } else if (vars->look_at_hero_timer != 0) {
                vars->look_at_hero_timer = 0;
                qcopy(vars->idle_target, &g_hero.motion.body_center);
            }
            /* A new place in front of them, every 3 to 5 seconds. */
            if (fast_dec_timer(&vars->idle_look_timer) != 0) {
                float yaw;
                float pitch;
                float ticks = random_float_between(180.0f, 300.0f);
                vars->idle_look_timer = truncate_float_to_s32(scale_frames(ticks));
                yaw = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(vars->idle_target, 6.0f, yaw, pitch);
                FastVecAdd(vars->idle_target, vars->idle_target, &moby->pos);
            }
            if (vars->look_at_hero_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                damping = 0.3f;
            } else {
                qcopy(target, vars->idle_target);
            }
        }
        if (tracking != 0) {
            float eye[4];
            float delta[4];
            float yaw;
            float pitch;
            qcopy(eye, &moby->pos);
            eye[2] = eye[2] + 1.0f;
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
            vars->head.scale = 2.75f;
        update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
        update_joint_turn(m, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    }
}

/* ---- The resort owner ---- */

/* The hero brings them from the shore by the ship to the round island, over four pieces of land (ResortOwnerVars.area).
   They follow the hero as soon as no enemy of that piece is near, and go on by themselves when all are dead. */

#define OWNER_AREAS 4

/* Moby.state of the resort owner */
enum ResortOwnerState {
    OWNER_STARTS = 0,
    OWNER_WAITS = 1, /* where the hero finds them */
    OWNER_TALKS = 2, /* the first scene */
    OWNER_STANDS = 3,
    OWNER_WALKS = 4, /* to the hero */
    OWNER_RUNS = 5, /* the same, from farther away */
    OWNER_GOES_ON = 6, /* the enemies are dead: runs to the end of this piece of land */
    OWNER_JUMPS = 7, /* then goes to next_state */
    OWNER_BOARDS_BOAT = 8, /* runs to their place on it */
    OWNER_RIDES_BOAT = 9,
    OWNER_LEAVES_BOAT = 10, /* runs to its edge, and jumps */
    OWNER_WAITS_FOR_BRIDGE = 11,
    OWNER_IS_SAFE = 12, /* waits for the hero to talk */
    OWNER_THANKS = 13,
    OWNER_WAITS_FOR_SHIPS = 14, /* until the hero has shot down the oil tankers */
    OWNER_GIVES_MASK = 15,
    OWNER_STATE_16 = 16 /* only stands; nothing starts it */
};

/* What set_resort_owner_state plays */
enum ResortOwnerAnim {
    OWNER_ANIM_STAND = 0,
    OWNER_ANIM_WALK = 2,
    OWNER_ANIM_RUN = 3,
    OWNER_ANIM_JUMP = 4,
    OWNER_ANIM_BOAT_STARTS = 5 /* when the boat starts to move */
};

/* What classify_resort_owner_target_proximity returns: enemies in this piece of land */
enum ResortOwnerDanger { OWNER_ENEMIES_DEAD = 0, OWNER_ENEMIES_FAR = 1, OWNER_ENEMIES_NEAR = 2 };

/* DialogState.step of the owner */
#define OWNER_STEP_FIRST_TALK 0
#define OWNER_STEP_GIVES_MASK 2 /* set in OWNER_WAITS_FOR_SHIPS: the talk after the tankers are shot down */

/* A group of enemies. The game reads only the first half of the number. */
struct EnemyGroup {
    s16 group; /* in pokitaru_moby_groups, -1 none */
    s16 pad_02;
};

/* Vars of the resort owner. The numbers come from the level. */
typedef struct ResortOwnerVars {
    u8 pad_000[32];
    DialogState dialog; /* 0x020 */
    s32 land_paths[OWNER_AREAS]; /* 0x060 in pokitaru_paths: round each piece of land; the owner stays inside */
    s32 way_paths[OWNER_AREAS]; /* 0x070 the points between which they walk there */
    s32 hole_paths[4]; /* 0x080 paths that they do not cross: the first three in area 2, the first two in area 3 */
    struct EnemyGroup enemies[OWNER_AREAS][4]; /* 0x090 */
    s32 landing_cuboids[OWNER_AREAS]; /* 0x0D0 where a jump from the boat ends, by the next area */
    s32 end_cuboids[OWNER_AREAS]; /* 0x0E0 the end of each area; they wait in areas 2 and 3 */
    s32 boats[2]; /* 0x0F0 the boats to area 1 and area 2 */
    s32 jump_cuboids[2]; /* 0x0F8 only here do they jump over a step on their way */
    s32 bridge; /* 0x100 the fan bridge to area 3 */
    s32 door; /* 0x104 the curved door that they open at the end */
    s32 boat_mission; /* 0x108 POKITARU_MISSION_FIRST_BOAT */
    s32 mission; /* 0x10C POKITARU_MISSION_OWNER */
    s32 second_checkpoint; /* 0x110 cuboids of two checkpoints: it works when they go on the second boat */
    s32 third_checkpoint; /* 0x114 and this one when they are safe */
    s32 ship_mission; /* 0x118 POKITARU_MISSION_SHIPS */
    u8 pad_11C[4];
    f32 target[4]; /* 0x120 where they go now */
    f32 velocity[4]; /* 0x130 per frame */
    f32 last_step[4]; /* 0x140 how far they came in this frame */
    f32 turn_velocity; /* 0x150 */
    f32 speed; /* 0x154 per frame */
    s32 area; /* 0x158 0 to 3 */
    s32 next_state; /* 0x15C after a jump */
    JointTurn head; /* 0x160 */
    JointTurn body; /* 0x1E0 */
    u8 pad_260[128];
} ResortOwnerVars;
typedef char resort_owner_vars_size[(sizeof(ResortOwnerVars) == 736) ? 1 : -1];

/* Two checkpoints lie this far under the level, where the hero cannot touch them, until the owner has come that far. */
#define CHECKPOINT_DEPTH 500.0f

extern void update_resort_owner_state_actions(char *);
extern void apply_resort_owner_movement(void *);
extern void update_resort_owner_state_transitions(void *);

extern void update_resort_owner_look_tracking(Moby *);

/* The resort owner: their shadow, how they move in their state, the step itself, then the next state and the head. */
void resort_owner_update(unsigned char *moby) {
    attach_big_head_cheat_manipulator_to_matching_moby(moby);
    if (((Moby *)moby)->visible && fast_vec_dist(&((Moby *)moby)->pos, pokitaru_camera_pos) < 38.0f) {
        set_ground_height_band(moby);
        ((Moby *)moby)->shadow_range = 30;
    }
    update_resort_owner_state_actions(moby);
    apply_resort_owner_movement(moby);
    update_resort_owner_state_transitions(moby);
    update_resort_owner_look_tracking(moby);
}

extern CutsceneState pokitaru_cutscene_state; /* the scene that plays now */
extern Vec4 l11_resort_owner_boat_seat_offset
    SDATA(l11_resort_owner_boat_seat_offset); /* a vector: their place on the boat */
extern Vec4 l11_resort_owner_boat_seat_rotation SDATA(l11_resort_owner_boat_seat_rotation);
extern int try_start_pokitaru_boat(unsigned char *moby);
extern void open_curved_door(char *moby);

#define OWNER_JUMP_GRAVITY 10.8f /* per second twice */

/* Works out the velocity for this frame: turns and walks to the target, jumps in an arc, or stands on the boat. */
void update_resort_owner_state_actions(char *m) {
    Moby *owner = (Moby *)m;
    ResortOwnerVars *vars = (ResortOwnerVars *)((char *)owner->pvars);
    switch (owner->state) {
        case OWNER_STARTS:
        case OWNER_WAITS:
        case OWNER_TALKS:
        case OWNER_STANDS:
        case OWNER_WAITS_FOR_BRIDGE:
        case OWNER_IS_SAFE:
            break;
        case OWNER_WALKS:
        case OWNER_RUNS:
        case OWNER_GOES_ON:
        case OWNER_BOARDS_BOAT:
        case OWNER_LEAVES_BOAT: {
            float *yaw = &owner->rot.z;
            float goal = fast_atan2(vars->target[0] - owner->pos.x, vars->target[1] - owner->pos.y);
            SteerAngleWithVelocity(yaw, goal, &vars->turn_velocity, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(1440), g_frame_time * DEG(720));
            vars->velocity[0] = FastCos(owner->rot.z) * vars->speed;
            {
                float y = FastSin(owner->rot.z);
                /* What they rose or fell in the last step, and gravity; never up, so slopes do not throw them. */
                vars->velocity[2] = vars->last_step[2];
                vars->velocity[2] = vars->velocity[2] - g_frame_time_sq * 20.0f;
                vars->velocity[1] = y * vars->speed;
            }
            if (0.0f < vars->velocity[2])
                vars->velocity[2] = 0.0f;
            break;
        }
        case OWNER_JUMPS: {
            int leaves_ground = moby_anim_passes_frame(m, 9.0f);
            float *velocity = vars->velocity;
            float *target;
            if (leaves_ground) {
                /* There in one second */
                target = vars->target;
                FastVecSub(velocity, target, &owner->pos);
                FastVecScale(velocity, velocity, 1.0f / (float)scale_ticks(60));
                vars->velocity[2] = get_jump_rise_speed(&owner->pos, (float *)target, 0, vector_length_xy(velocity),
                                                        -(g_frame_time_sq * OWNER_JUMP_GRAVITY));
                owner->anim_speed = 0.6666667f;
            }
            if (0.0f < FastVecLength(velocity))
                vars->velocity[2] -= g_frame_time_sq * OWNER_JUMP_GRAVITY;
            /* The frame in which they land */
            if (moby_anim_passes_frame(m, 29.0f)) {
                clear_vector(velocity);
                owner->anim_speed = 1.0f;
            }
            break;
        }
        case OWNER_RIDES_BOAT: {
            int k = (unsigned int)vars->area > 0;
            Moby *boat = &pokitaru_mobys[vars->boats[k]];
            pose_from_moby_space(m, boat, &l11_resort_owner_boat_seat_offset, &l11_resort_owner_boat_seat_rotation,
                                 &owner->pos, &owner->rot);
            if (try_start_pokitaru_boat((unsigned char *)boat) && owner->next_seq != OWNER_ANIM_BOAT_STARTS) {
                MobyBlendAnimation(m, OWNER_ANIM_BOAT_STARTS, 0, scale_ticks(20));
            }
            break;
        }
        case OWNER_THANKS: {
            /* In frame 2000 of scene 1 the door opens in the picture. */
            CutsceneState *scene = &pokitaru_cutscene_state;
            if (scene->scene == 1 && scene->frame == scale_ticks(2000)) {
                open_curved_door(&pokitaru_mobys[vars->door]);
            }
            break;
        }
    }
}

/* Moves the owner by the velocity, and keeps them on their piece of land and out of its holes. */
void apply_resort_owner_movement(void *mp) {
    Moby *moby = mp;
    ResortOwnerVars *vars = (ResortOwnerVars *)moby->pvars;
    float old_pos[4];
    float step[4];
    qcopy(old_pos, &moby->pos);
    qcopy(step, &vars->velocity);
    MoveMobyWithCollision((int)moby, (int)step, 0.5f, 0.3f, 0.0f, 16);
    if ((moby->state >= OWNER_WALKS && moby->state <= OWNER_GOES_ON) ||
        (moby->state == OWNER_JUMPS && vars->next_state == OWNER_STANDS)) {
        push_point_out_of_path(vars->land_paths[vars->area], 0.3f, &moby->pos, &moby->pos);
        switch (vars->area) {
            case 2:
                push_point_out_of_path(vars->hole_paths[0], 0.3f, &moby->pos, &moby->pos);
                push_point_out_of_path(vars->hole_paths[1], 0.3f, &moby->pos, &moby->pos);
                push_point_out_of_path(vars->hole_paths[2], 0.3f, &moby->pos, &moby->pos);
                break;
            case 3:
                push_point_out_of_path(vars->hole_paths[0], 0.3f, &moby->pos, &moby->pos);
                push_point_out_of_path(vars->hole_paths[1], 0.3f, &moby->pos, &moby->pos);
                break;
        }
    }
    FastVecSub(&vars->last_step, &moby->pos, old_pos);
}

extern void send_boat_to_end(Moby *arg);
/* KEPT: other argument types. */
extern void set_resort_owner_state_r(void *, int) __asm__("func_L11_002D3248");

extern unsigned char special_item_81[]; /* gSpecialItems + 81 */
/* Where to jump to on a boat, from its middle: ahead, to the side (the other side on the second boat) and up */
extern float resort_owner_approach_offset_forward SDATA(resort_owner_approach_offset_forward);
extern float resort_owner_approach_offset_side SDATA(resort_owner_approach_offset_side);
extern float resort_owner_approach_offset_up SDATA(resort_owner_approach_offset_up);

/* Chooses the next state of the owner. The states say what they wait for. */
void update_resort_owner_state_transitions(void *mp) {
    Moby *moby = mp;
    ResortOwnerVars *vars = (ResortOwnerVars *)moby->pvars;
    float v[4];
    float hero_rot[4];
    int danger = classify_resort_owner_target_proximity(moby);

    if (moby->state >= OWNER_STANDS && moby->state <= OWNER_RUNS && danger == OWNER_ENEMIES_DEAD) {
        set_resort_owner_state_r(moby, OWNER_GOES_ON);
        return;
    }
    /* A step in the way, within 3 ahead: over it with a jump. */
    if (moby->state >= OWNER_WALKS && moby->state <= OWNER_GOES_ON) {
        vec_scale_to_length(v, &moby->rot_row0, 3.0f);
        FastVecAdd(v, v, &moby->pos);
        if (try_find_resort_owner_jump_target(moby, v)) {
            qcopy(vars->target, v);
            vars->target[2] = probe_ground_height_under_water(vars->target);
            vars->next_state = OWNER_STANDS;
            set_resort_owner_state_r(moby, OWNER_JUMPS);
        }
    }
    switch (moby->state) {
        case OWNER_STARTS:
            DialogRequest_Init(moby, &vars->dialog);
            moby->update_dist = 255;
            /* Not the last pair: its paths are those of area 2 (measured). */
            find_straight_ways_between_path_points(&vars->land_paths[0], 1, vars->way_paths[0]);
            find_straight_ways_between_path_points(&vars->land_paths[1], 1, vars->way_paths[1]);
            find_straight_ways_between_path_points(&vars->land_paths[2], 1, vars->way_paths[2]);
            clear_vector(vars->velocity);
            clear_vector(vars->last_step);
            if (GOT_O2_MASK != 0) {
                /* All done on an earlier visit: the boats are on the other side, and the owner is gone. */
                if (MISSION_STATE(vars->mission) == MISSION_DONE) {
                    send_boat_to_end(&pokitaru_mobys[vars->boats[0]]);
                    send_boat_to_end(&pokitaru_mobys[vars->boats[1]]);
                    open_curved_door(&pokitaru_mobys[vars->door]);
                    DeleteMoby(moby);
                    return;
                }
            } else if (MISSION_STATE(vars->mission) == MISSION_DONE) {
                /* Safe already, and still has the mask. */
                int place;
                int cuboids;
                vars->area = 3;
                place = vars->end_cuboids[3] * sizeof(LevelCuboid);
                cuboids = (int)pokitaru_cuboids;
                qcopy(&moby->pos, &((LevelCuboid *)(place + cuboids))->pos);
                qcopy(&moby->rot, &((LevelCuboid *)(place + cuboids))->rot);
                open_curved_door(&pokitaru_mobys[vars->door]);
                set_resort_owner_state_r(moby, OWNER_WAITS_FOR_SHIPS);
                vars->dialog.range = 10.0f;
                send_boat_to_end(&pokitaru_mobys[vars->boats[0]]);
                send_boat_to_end(&pokitaru_mobys[vars->boats[1]]);
                return;
            }
            if (MISSION_STATE(vars->boat_mission) == MISSION_DONE &&
                fast_vec_dist(&g_hero.motion.pos, &pokitaru_cuboids[vars->end_cuboids[1]].pos) < 12.0f) {
                /* The hero starts at the checkpoint of the second boat, so the owner is there too. Area 1 raises the
                   second checkpoint again at its end; whether the level puts it down before that is not known. */
                int place;
                int cuboids;
                vars->area = 1;
                place = vars->end_cuboids[1] * sizeof(LevelCuboid);
                cuboids = (int)pokitaru_cuboids;
                qcopy(&moby->pos, &((LevelCuboid *)(place + cuboids))->pos);
                qcopy(&moby->rot, &((LevelCuboid *)(place + cuboids))->rot);
                set_resort_owner_state_r(moby, OWNER_GOES_ON);
                pokitaru_cuboids[vars->third_checkpoint].pos.f[2] -= CHECKPOINT_DEPTH;
                send_boat_to_end(&pokitaru_mobys[vars->boats[0]]);
            } else {
                pokitaru_cuboids[vars->second_checkpoint].pos.f[2] -= CHECKPOINT_DEPTH;
                pokitaru_cuboids[vars->third_checkpoint].pos.f[2] -= CHECKPOINT_DEPTH;
                vars->area = 0;
                vars->dialog.range = 5.0f;
                set_resort_owner_state_r(moby, OWNER_WAITS);
            }
            break;
        case OWNER_WAITS:
            if (vars->dialog.step == OWNER_STEP_FIRST_TALK) {
                if (g_hero.air_frames.s == 0 && Npc_TryStartDialog(moby, &vars->dialog)) {
                    set_hero_in_front_of_moby_after_scene(2.5f, moby);
                    set_resort_owner_state_r(moby, OWNER_TALKS);
                }
            } else if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 6.0f) {
                /* They had their talk before. */
                set_resort_owner_state_r(moby, OWNER_STANDS);
            }
            break;
        case OWNER_TALKS:
            if (pokitaru_game_mode != GAME_MODE_CUTSCENE) {
                set_resort_owner_state_r(moby, OWNER_STANDS);
            }
            break;
        case OWNER_STANDS:
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) > 6.0f &&
                try_update_resort_owner_path_target(moby, &g_hero.motion.pos) && danger == OWNER_ENEMIES_FAR) {
                set_resort_owner_state_r(moby, OWNER_WALKS);
            }
            break;
        case OWNER_WALKS:
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 3.0f ||
                !try_update_resort_owner_path_target(moby, &g_hero.motion.pos) || danger == OWNER_ENEMIES_NEAR) {
                set_resort_owner_state_r(moby, OWNER_STANDS);
            } else if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) > 8.0f) {
                set_resort_owner_state_r(moby, OWNER_RUNS);
            }
            break;
        case OWNER_RUNS:
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 3.0f ||
                !try_update_resort_owner_path_target(moby, &g_hero.motion.pos) || danger == OWNER_ENEMIES_NEAR) {
                set_resort_owner_state_r(moby, OWNER_STANDS);
            } else if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 4.0f) {
                set_resort_owner_state_r(moby, OWNER_WALKS);
            }
            break;
        case OWNER_GOES_ON:
            try_update_resort_owner_path_target(moby, &pokitaru_cuboids[vars->end_cuboids[vars->area]].pos);
            if (vec_distance_xy(&moby->pos, vars->target) < 1.0f) {
                switch (vars->area) {
                    case 0: {
                        Moby *boat = &pokitaru_mobys[vars->boats[0]];
                        qcopy(vars->target, &boat->pos);
                        vec_scale_to_length(v, &boat->rot_row0, resort_owner_approach_offset_forward);
                        FastVecAdd(vars->target, vars->target, v);
                        vec_scale_to_length(v, &boat->rot_row1, resort_owner_approach_offset_side);
                        FastVecAdd(vars->target, vars->target, v);
                        vec_scale_to_length(v, &boat->rot_row2, resort_owner_approach_offset_up);
                        FastVecAdd(vars->target, vars->target, v);
                        vars->next_state = OWNER_BOARDS_BOAT;
                        set_resort_owner_state_r(moby, OWNER_JUMPS);
                        break;
                    }
                    case 1: {
                        Moby *boat = &pokitaru_mobys[vars->boats[1]];
                        qcopy(vars->target, &boat->pos);
                        vec_scale_to_length(v, &boat->rot_row0, resort_owner_approach_offset_forward);
                        FastVecAdd(vars->target, vars->target, v);
                        vec_scale_to_length(v, &boat->rot_row1, -resort_owner_approach_offset_side);
                        FastVecAdd(vars->target, vars->target, v);
                        vec_scale_to_length(v, &boat->rot_row2, resort_owner_approach_offset_up);
                        FastVecAdd(vars->target, vars->target, v);
                        pokitaru_cuboids[vars->second_checkpoint].pos.f[2] += CHECKPOINT_DEPTH;
                        vars->next_state = OWNER_BOARDS_BOAT;
                        set_resort_owner_state_r(moby, OWNER_JUMPS);
                        break;
                    }
                    case 2:
                        set_resort_owner_state_r(moby, OWNER_WAITS_FOR_BRIDGE);
                        break;
                    case 3:
                        pokitaru_cuboids[vars->third_checkpoint].pos.f[2] += CHECKPOINT_DEPTH;
                        set_resort_owner_state_r(moby, OWNER_IS_SAFE);
                        break;
                }
            }
            break;
        case OWNER_IS_SAFE:
            vars->dialog.range = 255.0f; /* the scene starts from anywhere */
            if (Npc_TryStartDialog(moby, &vars->dialog)) {
                int place;
                int cuboids;
                mission_set_done(vars->mission);
                special_item_81[POKITARU_OWNER_IS_SAFE - 81] = 1;
                set_moby_map_point_state(moby, 2);
                place = vars->end_cuboids[vars->area] * sizeof(LevelCuboid);
                cuboids = (int)pokitaru_cuboids;
                qcopy(&moby->pos, &((LevelCuboid *)(place + cuboids))->pos);
                qcopy(&moby->rot, &((LevelCuboid *)(place + cuboids))->rot);
                euler_rotation_basis(&moby->rot_row0, &moby->rot);
                /* After the scene the hero stands 2 in front of them, face to face. */
                vec_scale_to_length(v, &moby->rot_row0, 2.0f);
                FastVecAdd(v, v, &moby->pos);
                qcopy(hero_rot, &moby->rot);
                hero_rot[2] = FastAddRots(hero_rot[2], 3.14159f);
                qcopy(&pokitaru_cutscene_state.hero_pos, v);
                qcopy(&pokitaru_cutscene_state.hero_rot, hero_rot);
                pokitaru_cutscene_state.moves_hero = 1;
                set_hero_in_front_of_moby_after_scene(2.5f, moby);
                set_resort_owner_state_r(moby, OWNER_THANKS);
            }
            break;
        case OWNER_THANKS:
            if (pokitaru_game_mode != GAME_MODE_CUTSCENE) {
                open_curved_door(&pokitaru_mobys[vars->door]);
                set_resort_owner_state_r(moby, OWNER_WAITS_FOR_SHIPS);
            }
            break;
        case OWNER_JUMPS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                set_resort_owner_state_r(moby, vars->next_state);
            }
            break;
        case OWNER_BOARDS_BOAT:
            if (vec_distance_xy(&moby->pos, vars->target) < 0.5f) {
                set_resort_owner_state_r(moby, OWNER_RIDES_BOAT);
            }
            break;
        case OWNER_RIDES_BOAT: {
            int k = vars->area != 0;
            if (is_boat_at_end(&pokitaru_mobys[vars->boats[k]])) {
                set_resort_owner_state_r(moby, OWNER_LEAVES_BOAT);
            }
            break;
        }
        case OWNER_LEAVES_BOAT:
            if (vec_distance_xy(&moby->pos, vars->target) < 0.5f) {
                vars->area++;
                qcopy(vars->target, &pokitaru_cuboids[vars->landing_cuboids[vars->area]].pos);
                vars->next_state = OWNER_WALKS;
                set_resort_owner_state_r(moby, OWNER_JUMPS);
            }
            break;
        case OWNER_WAITS_FOR_BRIDGE:
            /* Its state 5 is FAN_BRIDGE_IS_OUT: the same number as BOAT_AT_END. */
            if (is_boat_at_end(&pokitaru_mobys[vars->bridge])) {
                vars->area++;
                set_resort_owner_state_r(moby, OWNER_STANDS);
            }
            break;
        case OWNER_WAITS_FOR_SHIPS:
            if (MISSION_STATE(vars->ship_mission) == MISSION_DONE && g_hero.state.current != HERO_STATE_RIDE &&
                Npc_TryStartDialog(moby, &vars->dialog)) {
                set_hero_in_front_of_moby_after_scene(2.5f, moby);
                set_resort_owner_state_r(moby, OWNER_GIVES_MASK);
            }
            break;
        case OWNER_GIVES_MASK:
            if (pokitaru_game_mode != GAME_MODE_CUTSCENE) {
                grant_inventory_item(ITEM_O2_MASK, 1);
                memcard_Save(0, -1);
                help_request(HELP_O2_MASK, HELP_RECORD_O2_MASK);
                DeleteMoby(moby);
            }
            break;
    }
}

extern float resort_owner_walk_speed SDATA(resort_owner_walk_speed); /* per second */
extern float resort_owner_run_speed SDATA(resort_owner_run_speed);
extern float l11_resort_owner_boat_exit_offset /* a vector: where they leave the boat */
    SDATA(l11_resort_owner_boat_exit_offset);

/* Starts a state of the resort owner: its animation, speed, and for the boat the place to walk to.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l11/gameplay/entities/002cb668.c, FUN_L11_002d2088. */
void set_resort_owner_state(struct Moby *moby, unsigned char state) {
    ResortOwnerVars *vars = (ResortOwnerVars *)moby->pvars;
    float offset[4];

    moby->state = state;
    switch (moby->state) {
        case OWNER_WAITS:
        case OWNER_STANDS:
        case OWNER_WAITS_FOR_BRIDGE:
        case OWNER_IS_SAFE:
        case OWNER_WAITS_FOR_SHIPS:
            if (moby->next_seq != OWNER_ANIM_STAND)
                MobyBlendAnimation(moby, OWNER_ANIM_STAND, 0, scale_ticks(20));
            if (moby->state == OWNER_WAITS_FOR_SHIPS)
                vars->dialog.range = 10.0f;
            clear_vector(&vars->velocity);
            if (moby->state == OWNER_WAITS_FOR_SHIPS)
                vars->dialog.step = OWNER_STEP_GIVES_MASK;
            break;
        case OWNER_WALKS:
            if (moby->next_seq != OWNER_ANIM_WALK)
                MobyBlendAnimation(moby, OWNER_ANIM_WALK, 0, scale_ticks(20));
            vars->speed = (resort_owner_walk_speed)*g_frame_time;
            break;
        case OWNER_RUNS:
        case OWNER_GOES_ON:
            if (moby->next_seq != OWNER_ANIM_RUN)
                MobyBlendAnimation(moby, OWNER_ANIM_RUN, 0, scale_ticks(20));
            vars->speed = (resort_owner_run_speed)*g_frame_time;
            break;
        case OWNER_JUMPS:
            if (moby->next_seq != OWNER_ANIM_JUMP)
                MobyBlendAnimation(moby, OWNER_ANIM_JUMP, 0, scale_ticks(20));
            clear_vector(&vars->velocity);
            break;
        case OWNER_BOARDS_BOAT:
            if (moby->next_seq != OWNER_ANIM_RUN)
                MobyBlendAnimation(moby, OWNER_ANIM_RUN, 0, scale_ticks(20));
            {
                int *number = &vars->boats[0];
                unsigned int k = 0U < vars->area;
                Moby *boat;
                number += k;
                boat = &pokitaru_mobys[*number];
                qcopy(&vars->target, &boat->pos);
                transform_vector_by_basis(offset, &l11_resort_owner_boat_seat_offset, &boat->rot_row0);
                FastVecAdd(&vars->target, &vars->target, offset);
            }
            break;
        case OWNER_RIDES_BOAT:
        case OWNER_STATE_16:
            if (moby->next_seq != OWNER_ANIM_STAND)
                MobyBlendAnimation(moby, OWNER_ANIM_STAND, 0, scale_ticks(20));
            clear_vector(&vars->velocity);
            break;
        case OWNER_LEAVES_BOAT:
            if (moby->next_seq != OWNER_ANIM_RUN)
                MobyBlendAnimation(moby, OWNER_ANIM_RUN, 0, scale_ticks(20));
            {
                int *number = &vars->boats[0];
                unsigned int k = 0U < vars->area;
                Moby *boat;
                number += k;
                boat = &pokitaru_mobys[*number];
                qcopy(&vars->target, &boat->pos);
                transform_vector_by_basis(offset, &l11_resort_owner_boat_exit_offset, &boat->rot_row0);
                FastVecAdd(&vars->target, &vars->target, offset);
            }
            break;
        default:
            break;
    }
}

/* Sets the target to the next point on the way to a place, round the edge of the land and its holes. Returns 0 when
   the place is not on this piece of land, or there is no way. */
int try_update_resort_owner_path_target(Moby *moby, char *place) {
    ResortOwnerVars *vars = (ResortOwnerVars *)moby->pvars;
    int *land_paths = vars->land_paths;
    /* KEPT: land_paths[vars->area], written so for the same code, here and below */
    LevelPath *land = pokitaru_paths[*(int *)((char *)land_paths - -(vars->area * 4))];
    int barriers[8];
    int barrier_count;
    if (point_in_path_xy(place, land->points, land->count) == 0)
        return 0;
    barriers[0] = *(int *)((char *)land_paths - -(vars->area * 4));
    barrier_count = 1;
    switch (vars->area) {
        case 2:
            barrier_count = 4;
            barriers[1] = vars->hole_paths[0];
            barriers[2] = vars->hole_paths[1];
            barriers[3] = vars->hole_paths[2];
            break;
        case 3:
            barrier_count = 3;
            barriers[1] = vars->hole_paths[0];
            barriers[2] = vars->hole_paths[1];
            break;
        default:
            break;
    }
    return follow_path(barriers, barrier_count, vars->way_paths[vars->area], &moby->pos, place, vars->target, 0.2f) !=
           0;
}

extern int pokitaru_moby_group_count SDATA(pokitaru_moby_group_count);
/* KEPT: its address is made in another way here. */
extern int pokitaru_moby_group_count_m __asm__("D_L11_00160074") MACRO_ADDR;

/* Whether enemies of this piece of land are left, and one of them is within 10 of the owner. Of the Puffoids only those
   that can still fight count. */
int classify_resort_owner_target_proximity(Moby *moby) {
    ResortOwnerVars *vars = (ResortOwnerVars *)moby->pvars;
    int danger = OWNER_ENEMIES_DEAD;
    int i = 0;
    s16 *entry;
    int group;

    group = vars->enemies[vars->area][0].group;
    if (group >= 0 && pokitaru_moby_group_count_m >= group) {
        do {
            entry = pokitaru_moby_groups[group];
            if (entry) {
                do {
                    /* The top bit marks the last moby of the group. */
                    unsigned int offset = (*(unsigned short *)entry & 0x7FFF) * sizeof(Moby);
                    struct Moby *other = (struct Moby *)(offset + (int)pokitaru_mobys);
                    if ((signed char)other->state >= 0 &&
                        (other->oclass != MOBY_CLASS_PUFFOID || !is_puffoid_unable_to_fight((char *)other))) {
                        danger = OWNER_ENEMIES_FAR;
                        if (fast_vec_dist(&moby->pos, &((struct Moby *)((int)pokitaru_mobys + offset))->pos) < 10.0f)
                            return OWNER_ENEMIES_NEAR;
                    }
                } while (*entry++ >= 0);
            }
        } while (++i < 4 && (group = vars->enemies[vars->area][i].group) >= 0 && pokitaru_moby_group_count_m >= group);
    }
    return danger;
}

/* Whether there is a step up or down at `out`, more than half a unit high, that the owner can jump. Then `out` becomes
   the place on the ground there, at most 4 away. Works only in their two jump cuboids. */
int try_find_resort_owner_jump_target(char *m, float *out) {
    struct Moby *moby = (struct Moby *)m;
    char *pvars = (char *)moby->pvars;
    int *cuboid = &((ResortOwnerVars *)pvars)->jump_cuboids[0];
    int i;
    int is_there = 0;
    float landing[4];
    float start[4];
    float ground_z;
    for (i = 0; i < 2; i++) {
        if (is_point_in_cuboid(&moby->pos, *cuboid)) {
            is_there = 1;
            break;
        }
        cuboid++;
    }
    if (is_there) {
        float *pos = &moby->pos.x;
        FastVecSub(landing, out, pos);
        if (FastVecLength(landing) > 4.0f)
            vec_scale_to_length(landing, landing, 4.0f);
        FastVecAdd(landing, landing, pos);
        {
            LevelPath *land = pokitaru_paths[((ResortOwnerVars *)pvars)->land_paths[((ResortOwnerVars *)pvars)->area]];
            if (point_in_path_xy(landing, land->points, land->count)) {
                landing[2] += 5.0f;
                ground_z = probe_ground_height_under_water(landing);
                if (absolute_float(ground_z - moby->pos.z) > 0.5f) {
                    qcopy(start, pos);
                    start[2] += 0.15f;
                    landing[2] = ground_z + 0.15f;
                    /* The step itself has to be in the way: without a hit they can walk. */
                    if (coll_line(start, landing, COLL_NO_SHAPES, m, 0)) {
                        landing[2] = ground_z;
                        qcopy(out, landing);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

typedef struct LookScratch {
    float target[4];
    float eye[4];
    float delta[4];
} LookScratch;

extern char hero_pos[];

/* Turns the head and body of the resort owner to the hero, but not on the way to the end of an area or on a boat.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l11/gameplay/entities/002cb668.c, FUN_L11_002d27b0. */
void update_resort_owner_look_tracking(Moby *m) {
    LookScratch scratch;
    ResortOwnerVars *vars = (ResortOwnerVars *)m->pvars;
    float rate;
    float damping;
    int tracking;
    rate = 0.02f;
    damping = 0.3f;
    switch (m->state) {
        case OWNER_STARTS:
        case OWNER_WAITS:
        case OWNER_TALKS:
        case OWNER_STANDS:
        case OWNER_WALKS:
        case OWNER_RUNS:
        case OWNER_WAITS_FOR_BRIDGE:
        case OWNER_IS_SAFE:
        case OWNER_WAITS_FOR_SHIPS:
        case OWNER_STATE_16:
            tracking = 1;
            qcopy(scratch.target, hero_pos);
            break;
        default:
            tracking = 0;
            break;
    }
    if (tracking) {
        float yaw;
        float pitch;
        qcopy(scratch.eye, &m->pos);
        scratch.eye[2] += 1.0f;
        FastVecSub(scratch.delta, scratch.target, scratch.eye);
        yaw = FastSubRots(fast_atan2(scratch.delta[0], scratch.delta[1]), m->rot.z);
        pitch = -fast_atan2(vector_length_xy(scratch.delta), scratch.delta[2]);
        if (yaw > DEG(70))
            yaw = DEG(70);
        else if (yaw < -DEG(70))
            yaw = -DEG(70);
        if (pitch > DEG(15))
            pitch = DEG(15);
        else if (pitch < -DEG(30))
            pitch = -DEG(30);
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.7f;
        vars->body.yaw = yaw * 0.3f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS])
        vars->head.scale = 2.75f;
    update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

/* ---- Fred, the inventor in the sewers ---- */

extern int gameplay_event_frame_count MACRO_ADDR;

/* KEPT: the game reaches these two through bases that are not theirs. */
#define HAS_RARITANIUM special_items_base[316] /* gSpecialItems[1] */
#define HAS_PERSUADER gHavePersuader[0]
#define GOT_PERSUADER items_acquired_from_21[14] /* items_acquired[ITEM_PERSUADER] */
extern unsigned char items_acquired_from_21[];
extern unsigned char special_items_base[];

/* Vars of Fred here. The Fred of the Blarg station has others (fred_and_commando.c). */
typedef struct FredVars {
    DialogState dialog; /* 0x000 */
    u8 pad_040[8];
    s32 checkpoint_cuboid; /* 0x048 the level gives -1 (measured) */
    u8 pad_04C[4];
    JointTurn head; /* 0x050 */
    JointTurn body; /* 0x0D0 */
    f32 idle_target[4]; /* 0x150 what he looks at when nothing else is there */
    s32 look_at_hero_timer; /* 0x160 goes on after the hero stands still */
    s32 idle_look_timer; /* 0x164 until he looks at another place */
} FredVars;

enum FredState { FRED_STARTS = 0, FRED_WAITS = 1, FRED_TALKS = 2 };

#define FRED_STEP_TRADES 2 /* DialogState.last_step */

/* Fred, who gives the Persuader for the Raritanium of Hoven. The mission of the sewers is to find them. They are gone
   on later visits, and look at the hero as Bob does. */
void fred_pokitaru_update(char *m) {
    FredVars *vars;
    struct Moby *moby;
    float rate;
    float damping;
    int tracking;
    float target[4];
    float eye[4];
    float delta[4];

    moby = (struct Moby *)m;
    vars = (FredVars *)moby->pvars;
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    if (moby->visible != 0) {
        if (fast_vec_dist((char *)&moby->pos, pokitaru_camera_pos) < 30.0f) {
            set_ground_height_band(m);
            moby->shadow_range = 24;
        }
    }
    switch (moby->state) {
        case FRED_STARTS:
            moby->state = FRED_WAITS;
            if (moby->next_seq != 1)
                MobyBlendAnimation(m, 1, 0, scale_ticks(20));
            if (GOT_PERSUADER != 0) {
                DeleteMoby(m);
                return;
            }
            DialogRequest_Init(m, &vars->dialog);
            vars->dialog.range = 4.0f;
            break;
        case FRED_WAITS:
            if (Npc_TryStartDialog(m, &vars->dialog)) {
                set_hero_in_front_of_moby_after_scene(3.0f, m);
                moby->state = FRED_TALKS;
            }
            /* Says where Raritanium is, but only when the hero has not been here for 8 to 18 seconds at 60 Hz. The
               record counts in tens of seconds; 0 is never. */
            if (HAS_RARITANIUM == 0 && HAS_PERSUADER == 0 &&
                fast_vec_dist((char *)&moby->pos, &g_hero.motion.pos) < 4.0f) {
                struct MoveUsage *hint;
                int elapsed, period;
                elapsed = scale_ticks(gameplay_event_frame_count);
                period = 600;
                hint = (struct MoveUsage *)help_records; /* KEPT: all rows, one of them would give other code */
                elapsed -= hint[HELP_RECORD_NEED_RARITANIUM].last_time * period;
                if (elapsed > (int)((float)scale_ticks(18) * 60.0f) ||
                    hint[HELP_RECORD_NEED_RARITANIUM].last_time * period == 0) {
                    help_request(HELP_NEED_RARITANIUM, HELP_RECORD_NEED_RARITANIUM);
                } else if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT >
                           hint[HELP_RECORD_NEED_RARITANIUM].last_time) {
                    hint[HELP_RECORD_NEED_RARITANIUM].last_time =
                        scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                }
            }
            if (MISSION_STATE(moby->mission) != MISSION_DONE) {
                char *h = &g_hero.motion.pos;
                if (fast_vec_dist(h, (char *)&moby->pos) < 4.0f &&
                    absolute_float(((Vec4f *)h)->z - moby->pos.z) < 4.0f) {
                    LevelCuboid *place;
                    mission_set_done(moby->mission);
                    /* BUG: checkpoint_cuboid is -1 (measured), so place and turn come from the memory before the first
                       cuboid. */
                    place = &pokitaru_cuboids[vars->checkpoint_cuboid];
                    set_checkpoint(&place->pos, &place->rot);
                }
            }
            break;
        case FRED_TALKS:
            if (pokitaru_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = FRED_WAITS;
                if (vars->dialog.last_step == FRED_STEP_TRADES) {
                    HAS_RARITANIUM = 0;
                    HAS_PERSUADER = 1;
                    GOT_PERSUADER = 1;
                    queue_dialogue_message(TEXT_GOT_PERSUADER, scale_ticks(300));
                    memcard_Save(0, -1);
                    help_request(HELP_GOT_PERSUADER, HELP_RECORD_GOT_PERSUADER);
                }
            }
            break;
    }
    rate = 0.02f;
    damping = 0.3f;
    tracking = 0;
    if (moby->next_seq == 1) {
        char *hero_pos = &g_hero.motion.pos;
        tracking = 1;
        if (vec_distance_xy((char *)&moby->pos, hero_pos) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - moby->pos.x,
                                                 g_hero.motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f)
                vars->look_at_hero_timer = scale_ticks(120);
            else
                fast_dec_timer(&vars->look_at_hero_timer);
        } else if (vars->look_at_hero_timer != 0) {
            vars->look_at_hero_timer = 0;
            qcopy(vars->idle_target, &g_hero.motion.body_center);
        }
        if (fast_dec_timer(&vars->idle_look_timer)) {
            float yaw;
            vars->idle_look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            yaw = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(vars->idle_target, 6.0f, yaw, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(vars->idle_target, vars->idle_target, (char *)&moby->pos);
        }
        if (vars->look_at_hero_timer != 0) {
            qcopy(target, &g_hero.motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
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
        vars->head.yaw = yaw * 0.5f;
        vars->body.yaw = yaw * 0.5f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
        vars->head.scale = 2.75f;
    update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

/* ---- Teleporters ---- */

/* What a teleporter asks, by where it leads */
enum TeleporterKind {
    TELEPORTER_TO_SEWERS = 0,
    TELEPORTER_FROM_SEWERS = 1,
    TELEPORTER_FROM_FRED = 2,
    TELEPORTER_TO_BOB = 3,
    TELEPORTER_FROM_BOB = 4
};

/* Vars of a teleporter of Pokitaru. The ones of other levels have more (gold_bolts_and_teleporters.c). */
struct TeleporterVars {
    s32 target; /* 0x00 the teleporter that it leads to, -1 none */
    s32 later_target; /* 0x04 the one once later_mission is done, -1 none: past the sewers, to Fred */
    s32 mission; /* 0x08 it appears when this one is done, -1 always there */
    s32 later_mission; /* 0x0C */
    s32 kind; /* 0x10 TELEPORTER_* */
    struct Moby *arms[3]; /* 0x14 MOBY_CLASS_TELEPORTER_PART */
    f32 arms_out; /* 0x20 0 to 1: first the arms move out */
    f32 arms_up; /* 0x24 0 to 1: then they fold up */
    f32 arms_out_velocity; /* 0x28 */
    f32 arms_up_velocity; /* 0x2C */
    s32 music_track; /* 0x30 for the place it leads to, -1 no change */
    s32 music_slot; /* 0x34 */
    u8 pad_38[4];
    f32 ring_radius; /* 0x3C of the ring of light: it closes over a hero that goes, and opens round one that comes */
};

enum TeleporterState {
    TELEPORTER_STARTS = 0,
    TELEPORTER_WAITS = 1,
    TELEPORTER_ARMS_OPEN = 2, /* while the hero steps to the middle */
    TELEPORTER_SENDS = 3,
    TELEPORTER_RECEIVES = 4 /* also: closes again when the hero does not go */
};

#define TELEPORTER_RING_RADIUS 1.95f
#define TELEPORTER_PROMPT 11 /* its number for try_set_help_message */
#define SEWER_TOP_Z 138.0f /* the sewers are lower than this */

extern float g_hero_pos_z;
extern int pokitaru_help_message_owner MACRO_ADDR;
extern unsigned char hero_hidden NOT_SDA; /* Hero.hide_hero */
extern unsigned char special_item_pokitaru_was_in_sewers NOT_SDA; /* gSpecialItems[POKITARU_WAS_IN_SEWERS] */
extern float pokitaru_teleporter_accel SDATA(pokitaru_teleporter_accel);
extern float pokitaru_teleporter_decel SDATA(pokitaru_teleporter_decel);
extern float pokitaru_teleporter_max_speed SDATA(pokitaru_teleporter_max_speed);
extern void restore_teleporter_visibility_and_collision(char *);
extern void request_teleporter_help_message(char *);
extern void draw_teleporter_ring(char *);

/* A teleporter: when the hero stands on it and presses the triangle button, its arms open, the ring closes over them,
   and they are at the other one, where the same goes backwards.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l11/gameplay/entities/002cb668.c, FUN_L11_002f2518. */
void teleporter_318_update(struct Moby *moby) {
    struct TeleporterVars *vars = (struct TeleporterVars *)moby->pvars;

    switch (moby->state) {
        case TELEPORTER_STARTS: {
            struct Moby **arms = &vars->arms[0];
            int i;
            int j;
            moby->state = TELEPORTER_WAITS;
            for (i = 0; i < 3; i++) {
                struct Hero *hero = &g_hero;
                struct Moby *arm;
                arms[i] = CreateMoby(MOBY_CLASS_TELEPORTER_PART);
                arms[i]->draw_dist = 64;
                arms[i]->visible = 1;
                arms[i]->light = hero->moby->light;
                arms[i]->flags = moby->flags;
                arm = arms[i];
                qcopy(&arm->pos, &moby->pos);
                qcopy(&arm->rot, &moby->rot);
                arms[i]->rot.z = FastAddRots(arm->rot.z, (float)i * DEG(120));
            }
            if (vars->mission >= 0 && MISSION_STATE(vars->mission) != MISSION_DONE) {
                moby->visible = 0;
                moby->flags |= MOBY_HIDDEN;
                moby->collision = 0;
                for (j = 0; j < 3; j++) {
                    arms[j]->flags |= MOBY_HIDDEN;
                    arms[j]->visible = 0;
                    arms[j]->collision = 0;
                }
            }
            place_teleporter_parts(moby);
            break;
        }
        case TELEPORTER_WAITS: {
            struct Hero *hero;
            if (vars->target == -1)
                break;
            if ((moby->flags & MOBY_HIDDEN) && vars->mission >= 0 && MISSION_STATE(vars->mission) == MISSION_DONE)
                restore_teleporter_visibility_and_collision(moby);
            hero = &g_hero;
            if (hero->ground_moby != moby)
                break;
            if (hero->air_frames.s != 0)
                break;
            request_teleporter_help_message(moby);
            if (!(pad0_pressed & PAD_TRIANGLE))
                break;
            /* A more important question was on the screen: the button was for that one. */
            if (pokitaru_help_message_owner != TELEPORTER_PROMPT)
                break;
            Moby_PlaySound(0, 0, (void *)moby);
            moby->state = TELEPORTER_ARMS_OPEN;
            *(int *)&vars->arms_out_velocity = 0;
            *(int *)&vars->arms_up_velocity = 0;
            request_hero_target_pose(&moby->pos.x, 0, moby->rot.z);
            /* Hits what else stands on it. */
            MobySphereHitDirectional((int)moby, 1.5f, &moby->pos, HIT_FROM_MOBY, 20.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
            break;
        }
        case TELEPORTER_ARMS_OPEN: {
            int pose = get_hero_target_pose_status();
            if (vars->arms_out < 1.0f) {
                ApproachWithVelocity(
                    &vars->arms_out, 1.0f, &vars->arms_out_velocity, (pokitaru_teleporter_accel)*g_frame_time_sq,
                    (pokitaru_teleporter_decel)*g_frame_time_sq, (pokitaru_teleporter_max_speed)*g_frame_time);
            } else if (vars->arms_up < 1.0f) {
                ApproachWithVelocity(
                    &vars->arms_up, 1.0f, &vars->arms_up_velocity, (pokitaru_teleporter_accel)*g_frame_time_sq,
                    (pokitaru_teleporter_decel)*g_frame_time_sq, (pokitaru_teleporter_max_speed)*g_frame_time);
            } else if (pokitaru_help_message_owner != TELEPORTER_PROMPT || !(vars->arms_out > 0.25f)) {
                /* 2: the hero stands in the middle; 0: they no longer walk there */
                if (pose == 2) {
                    vars->ring_radius = TELEPORTER_RING_RADIUS;
                    moby->state = TELEPORTER_SENDS;
                } else if (pose == 0) {
                    moby->state = TELEPORTER_RECEIVES;
                }
            }
            place_teleporter_parts(moby);
            break;
        }
        case TELEPORTER_SENDS:
            if (vars->ring_radius != 0.0f) {
                AddDrawCallback(draw_teleporter_ring, moby);
                ApproachValue(&vars->ring_radius, 0.0f, g_frame_time * 4.0f);
            } else {
                Moby *goal = &pokitaru_mobys[vars->target];
                struct TeleporterVars *goal_vars;
                float place[4];
                if (vars->later_target != -1 && MISSION_STATE(vars->later_mission) == MISSION_DONE)
                    goal = &pokitaru_mobys[vars->later_target];
                goal_vars = (struct TeleporterVars *)goal->pvars;
                qcopy(place, &goal->pos);
                place[2] += 0.2f;
                place_hero(place, &goal->rot, HERO_STATE_IDLE, 1);
                hero_hidden = 1;
                if (vars->music_track != -1 && vars->music_slot != -1) {
                    request_music_track(vars->music_track, vars->music_slot);
                }
                restore_teleporter_visibility_and_collision(goal);
                goal->state = TELEPORTER_RECEIVES;
                goal_vars->ring_radius = 0.0f;
                goal_vars->arms_out_velocity = 0.0f;
                goal_vars->arms_up_velocity = 0.0f;
                goal_vars->arms_out = 1.0f;
                goal_vars->arms_up = 1.0f;
                Moby_PlaySound(1, 0, (void *)goal);
                moby->state = TELEPORTER_WAITS;
                vars->arms_out = 0.0f;
                vars->arms_up = 0.0f;
                vars->arms_out_velocity = 0.0f;
                vars->arms_up_velocity = 0.0f;
                vars->ring_radius = TELEPORTER_RING_RADIUS;
                place_teleporter_parts(moby);
            }
            break;
        case TELEPORTER_RECEIVES:
            if (g_hero_pos_z < SEWER_TOP_Z)
                special_item_pokitaru_was_in_sewers = 1;
            /* BUG: on the way back each part uses the velocity of the other one. It does no harm: after a journey both
               start at 0 here, and they are set to 0 again before the arms open. */
            if (vars->ring_radius < TELEPORTER_RING_RADIUS) {
                AddDrawCallback(draw_teleporter_ring, moby);
                ApproachValue(&vars->ring_radius, TELEPORTER_RING_RADIUS, g_frame_time * 4.0f);
            } else if (0.0f < vars->arms_up) {
                ApproachWithVelocity(
                    &vars->arms_up, 0.0f, &vars->arms_out_velocity, (pokitaru_teleporter_accel)*g_frame_time_sq,
                    (pokitaru_teleporter_decel)*g_frame_time_sq, (pokitaru_teleporter_max_speed)*g_frame_time);
            } else if (0.0f < vars->arms_out) {
                ApproachWithVelocity(
                    &vars->arms_out, 0.0f, &vars->arms_up_velocity, (pokitaru_teleporter_accel)*g_frame_time_sq,
                    (pokitaru_teleporter_decel)*g_frame_time_sq, (pokitaru_teleporter_max_speed)*g_frame_time);
            } else {
                moby->state = TELEPORTER_WAITS;
            }
            place_teleporter_parts(moby);
            break;
    }
}

/* Asks the hero on the teleporter whether to go. */
void request_teleporter_help_message(char *moby) {
    struct TeleporterVars *vars = (struct TeleporterVars *)((Moby *)moby)->pvars;
    switch (vars->kind) {
        case TELEPORTER_TO_SEWERS:
            try_set_help_message(TELEPORTER_PROMPT, TEXT_ASK_VISIT_SEWERS);
            break;
        case TELEPORTER_TO_BOB:
            try_set_help_message(TELEPORTER_PROMPT, TEXT_ASK_GO_TO_BOB);
            break;
        case TELEPORTER_FROM_SEWERS:
        case TELEPORTER_FROM_FRED:
        case TELEPORTER_FROM_BOB:
            try_set_help_message(TELEPORTER_PROMPT, TEXT_ASK_RETURN_TO_SHIP_POKITARU);
            break;
        default:
            try_set_help_message(TELEPORTER_PROMPT, 0);
            break;
    }
}

/* The four fields of GS_REG_ALPHA for the ring, its texture and colour. KEPT: ints declared as shorts, for the same
   code. */
extern short l11_teleporter_ring_blend_a_selector, l11_teleporter_ring_blend_b_selector,
    l11_teleporter_ring_blend_c_selector, l11_teleporter_ring_blend_d_selector,
    l11_teleporter_ring_effect_texture_index, l11_teleporter_ring_vertex_color;
extern float pokitaru_teleporter_ring_height SDATA(pokitaru_teleporter_ring_height);
extern float teleporter_ring_quad_uvs[];

#define TELEPORTER_RING_SIDES 32

/* Draws the ring of light. It gets higher as it closes, and hides the hero while it is smaller than 0.65. */
void draw_teleporter_ring(char *moby) {
    WorldQuad quad;
    float matrix[12]; /* its last row is pos: draw_world_quad takes both as one */
    float pos[4];
    struct TeleporterVars *vars;
    float half_height;
    int i, side, next_side;
    vars = (struct TeleporterVars *)((Moby *)moby)->pvars;
    copy_matrix_rotation(matrix, &((Moby *)moby)->rot_row0);
    qcopy(pos, &((Moby *)moby)->pos);
    quad.tex0 = GetEffectTex(*(int *)&l11_teleporter_ring_effect_texture_index);
    quad.alpha = (long)*(int *)&l11_teleporter_ring_blend_a_selector |
                 ((long)*(int *)&l11_teleporter_ring_blend_b_selector << 2) |
                 ((long)*(int *)&l11_teleporter_ring_blend_c_selector << 4) |
                 ((long)*(int *)&l11_teleporter_ring_blend_d_selector << 6) | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    for (i = 0; i < 4; i++) {
        quad.uv[i][0] = teleporter_ring_quad_uvs[i * 2];
        quad.uv[i][1] = teleporter_ring_quad_uvs[i * 2 + 1];
        quad.color[i] = *(int *)&l11_teleporter_ring_vertex_color;
    }
    half_height = 0.1f;
    if (vars->ring_radius < 1.15f) {
        float closed = (1.15f - vars->ring_radius) * 2.0f;
        if (1.0f < closed) {
            closed = 1.0f;
        } else if (closed < 0.0f) {
            closed = 0.0f;
        }
        half_height = closed + 0.1f;
        if (vars->ring_radius < 0.65f) {
            hero_hidden = 1;
        } else {
            hero_hidden = 0;
        }
    }
    for (side = 0; side < TELEPORTER_RING_SIDES; side = next_side) {
        int k;
        float *corner;
        k = 0;
        next_side = side + 1;
        corner = &quad.corner[0][0];
        for (; k < 4;) {
            float angle = (float)(side + k / 2) * 6.28318f * (1.0f / TELEPORTER_RING_SIDES) - 3.14159f;
            corner[0] = FastCos(angle) * vars->ring_radius;
            corner[1] = FastSin(angle) * vars->ring_radius;
            corner[2] = 0.0f;
            if (k++ & 1) {
                corner[2] = pokitaru_teleporter_ring_height + half_height + corner[2];
            } else {
                corner[2] = pokitaru_teleporter_ring_height - half_height + corner[2];
            }
            corner[3] = 1.0f;
            corner += 4;
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

/* Shows the teleporter and its arms, and makes them solid again. */
void restore_teleporter_visibility_and_collision(char *moby) {
    struct TeleporterVars *vars = (struct TeleporterVars *)((Moby *)moby)->pvars;
    struct Moby **arm = &vars->arms[0];
    int count;
    int on;
    ((struct Moby *)moby)->visible = 1;
    ((Moby *)moby)->flags &= ~MOBY_HIDDEN;
    ((Moby *)moby)->collision = ((struct Moby *)moby)->pclass->collision;
    on = 1;
    count = 2;
    do {
        if (*arm) {
            (*arm)->flags &= ~MOBY_HIDDEN;
            (*arm)->visible = on;
            (*arm)->collision = (*arm)->pclass->collision;
        }
        arm++;
        count--;
    } while (count >= 0);
}

/* ---- The path the hero may not leave ---- */

/* Vars of the moby that watches it. The level has one, without a model. */
struct HeroPathVars {
    s32 path; /* 0x00 in pokitaru_paths, -1 none */
};

enum HeroPathState { HERO_PATH_STARTS = 0, HERO_PATH_WORKS = 1 };

/* Keeps the hero inside of a path round the whole level (57) while they are above the sewers and not in the jet. */
void hero_path_constraint_trigger_update(Moby *moby) {
    struct HeroPathVars *vars = (struct HeroPathVars *)moby->pvars;
    switch (moby->state) {
        case HERO_PATH_STARTS:
            moby->update_dist = 255;
            moby->state = HERO_PATH_WORKS;
            if (vars->path == -1)
                DeleteMoby(moby);
            break;
        case HERO_PATH_WORKS:
            if (g_hero.motion.pos.f[2] > 194.0f && g_hero.state.current != HERO_STATE_RIDE) {
                g_hero.path_constrain_pending = *(unsigned short *)&vars->path;
            }
            break;
    }
}

/* ---- The rocket of the jet ---- */

/* Fires a rocket from `pos` along `rot`, and warns its target that a missile comes. It starts one step ahead. */
unsigned char *spawn_ship_rocket(char *owner, char *pos, char *target, char *rot, int ticks, float speed) {
    Moby *moby = CreateMoby(MOBY_CLASS_ROCKET_1034);
    if (moby != 0) {
        ShipRocketVars *vars = (ShipRocketVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        vars->owner = (Moby *)owner;
        vars->target = (Moby *)target;
        qcopy(&moby->pos, pos);
        qcopy(&moby->rot, rot);
        if (target != 0) {
            MobyTargetInfo *info;
            info = get_moby_target_info_lvl(target);
            if (info != 0) {
                info->flags |= MOBY_INFO_MISSILE_COMES;
            }
        }
        vars->life = ticks;
        vars->speed = speed;
        vars->yaw_velocity = 0;
        vars->pitch_velocity = 0;
        BuildSphericalOffset(&vars->velocity, speed, ((Vec4f *)rot)->z, -((Vec4f *)rot)->y);
        if (moby->next_seq != 1) {
            MobyBlendAnimation(moby, 1, 0, 10);
        }
        FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
        if (vars->target != 0) {
            qcopy(&vars->target_pos, &vars->target->pos);
        }
        /* As much larger or smaller than normal as the one that fires it. */
        moby->scale = moby->pclass->scale * (((Moby *)owner)->scale / ((Moby *)owner)->pclass->scale);
        moby_build_matrix(moby);
    }
    return moby;
}

extern void update_pokitaru_boat_rotors_and_bubbles(Moby *moby);

/* ---- The two boats ---- */

extern char voice_pool[];
extern float boat_top_speed SDATA(boat_top_speed); /* 6: the speed, per second */
extern float boat_turn_accel SDATA(D_L11_00161E68); /* 30: how fast it starts and stops to turn, degrees */
extern float boat_turn_speed SDATA(boat_turn_speed); /* 180: the most it turns in a second */
extern float boat_camera_distance SDATA(boat_camera_distance); /* the camera on a boat: distance */
extern float boat_camera_height SDATA(boat_camera_height); /* and height */

#define BOAT_ANIM_LIES 1 /* until the hero gets on; then 0 */
#define BOAT_POINT_CAMERA 37.0f /* w of the route point from which on the camera is farther away */

/* A boat. It waits until the owner is on it and then the hero, drives along its route while they stand on it (it stops
   when they do not), and at the end waits until the Puffoids of the landing are dead. The first boat then rises to the
   shore above it. The path round its deck moves with it. */
void pokitaru_boat_update(Moby *m) {
    Vec4 old_pos;
    Vec4 old_rot;
    Vec4 moved;
    union {
        float to_boat[4][4];
        struct {
            Vec4f goal;
            Vec4f step;
        } v;
    } w;
    Vec4 offset;
    PokitaruBoatVars *vars = (PokitaruBoatVars *)m->pvars;

    qcopy(&old_pos, &m->pos);
    qcopy(&old_rot, &m->rot);
    if (m->state != BOAT_STARTS)
        m->pos.z = vars->base_z;
    update_pokitaru_boat_rotors_and_bubbles(m);
    switch (m->state) {
        case BOAT_STARTS: {
            LevelPath *deck;
            LevelPath *shape;
            int i;
            m->draw_dist = 255;
            if (m->next_seq != BOAT_ANIM_LIES)
                MobyBlendAnimation(m, BOAT_ANIM_LIES, 0, 1);
            deck = pokitaru_paths[vars->deck_path];
            shape = pokitaru_paths[vars->deck_shape];
            matrix_from_basis_rows(w.to_boat, &m->rot_row0);
            for (i = 0; i < deck->count; i++) {
                FastVecSub(&offset, &deck->points[i], &m->pos);
                transform_vector(&shape->points[i], &offset, w.to_boat);
            }
            vars->path = pokitaru_paths[vars->route];
            qcopy(&m->pos, &vars->path->points[0]);
            vars->next_point = 1;
            m->state = BOAT_WAITS;
            {
                int j;
                for (j = 0; j < 4; j++)
                    vars->rotor_angle[j] = random_angle_radians();
            }
            vars->ride.flags |= MOBY_RIDE_LEDGE;
            vars->idle_voice = -1;
            vars->engine_voice = -1;
            break;
        }
        case BOAT_WAITS: {
            LevelPath *path;
            int n;
            if (vars->goes_to_end == 0)
                break;
            path = pokitaru_paths[vars->route];
            vars->path = path;
            n = path->count;
            qcopy(&m->pos, &path->points[n - 2]);
            m->rot.z = fast_atan2(path->points[n - 1].x - m->pos.x, path->points[n - 1].y - m->pos.y);
            m->state = BOAT_AT_END;
            break;
        }
        case BOAT_DRIVES: {
            LevelPath *deck;
            LevelPath *shape;
            int i;
            qcopy(&w.v.goal, &vars->path->points[vars->next_point]);
            if (g_hero.ground_moby == m) {
                if (!voice_is_playing(m, vars->engine_voice))
                    vars->engine_voice = Moby_PlaySound(1, 4, m);
                if (voice_is_playing(m, vars->idle_voice)) {
                    if (vars->idle_voice != -1) {
                        VoicePoolRow *voice = VOICE_ROW(vars->idle_voice);
                        if (voice->owner == m) {
                            if (voice->state != VOICE_FREE)
                                Sound_StopSlot(vars->idle_voice);
                        }
                    }
                    vars->idle_voice = -1;
                }
                ApproachValue(&vars->speed, boat_top_speed * g_frame_time, g_frame_time_sq * 6.0f);
            } else {
                if (!voice_is_playing(m, vars->idle_voice))
                    vars->idle_voice = Moby_PlaySound(0, 4, m);
                if (voice_is_playing(m, vars->engine_voice)) {
                    if (vars->engine_voice != -1) {
                        VoicePoolRow *voice = VOICE_ROW(vars->engine_voice);
                        if (voice->owner == m) {
                            if (voice->state != VOICE_FREE)
                                Sound_StopSlot(vars->engine_voice);
                        }
                    }
                    vars->engine_voice = -1;
                }
                ApproachValue(&vars->speed, 0.0f, g_frame_time_sq * 6.0f);
            }
            FastVecSub(&w.v.step, &w.v.goal, &m->pos);
            ClampVectorLength(&w.v.step, vars->speed);
            FastVecAdd(&m->pos, &m->pos, &w.v.step);
            if (vars->next_point < vars->path->count - 1) {
                if (fast_vec_dist(&m->pos, &w.v.goal) < boat_top_speed * g_frame_time) {
                    vars->next_point++;
                    if (vars->path->points[vars->next_point].w == BOAT_POINT_CAMERA)
                        vars->camera_is_far = 1;
                }
            } else if (vector_length_xy(&w.v.step) < 0.001f) {
                if (voice_is_playing(m, vars->engine_voice)) {
                    if (vars->engine_voice != -1) {
                        VoicePoolRow *voice = VOICE_ROW(vars->engine_voice);
                        if (voice->owner == m) {
                            if (voice->state != VOICE_FREE)
                                Sound_StopSlot(vars->engine_voice);
                        }
                    }
                    vars->engine_voice = -1;
                }
                if (voice_is_playing(m, vars->idle_voice)) {
                    if (vars->idle_voice != -1) {
                        VoicePoolRow *voice = VOICE_ROW(vars->idle_voice);
                        if (voice->owner == m) {
                            if (voice->state != VOICE_FREE)
                                Sound_StopSlot(vars->idle_voice);
                        }
                    }
                    vars->idle_voice = -1;
                }
                m->state = BOAT_WAITS_FOR_PUFFOIDS;
            }
            SteerAngleWithVelocity(&m->rot.z, fast_atan2(w.v.goal.x - m->pos.x, w.v.goal.y - m->pos.y),
                                   &vars->turn_velocity, boat_turn_accel * DEG_TO_RAD * g_frame_time_sq,
                                   boat_turn_accel * DEG_TO_RAD * g_frame_time_sq,
                                   boat_turn_speed * DEG_TO_RAD * g_frame_time);
            if (vars->camera_is_far != 0) {
                follow_camera_set_distance(boat_camera_distance, 0.003f, 0);
                follow_camera_set_height(boat_camera_height, 0.003f);
            }
            shape = pokitaru_paths[vars->deck_shape];
            deck = pokitaru_paths[vars->deck_path];
            for (i = 0; i < deck->count; i++) {
                transform_vector_by_basis(&deck->points[i], &shape->points[i], &m->rot_row0);
                FastVecAdd(&deck->points[i], &deck->points[i], &m->pos);
            }
            break;
        }
        case BOAT_WAITS_FOR_PUFFOIDS:
            if (is_pokitaru_boat_target_group_clear(m)) {
                if (vars->rises != 0) {
                    vars->speed = 0.0f;
                    m->state = BOAT_RISES;
                } else {
                    m->state = BOAT_AT_END;
                }
            }
            break;
        case BOAT_RISES:
            qcopy(&w.v.goal, &vars->path->points[vars->next_point]);
            ApproachWithVelocity(&m->pos.z, w.v.goal.z + 6.0f, &vars->speed, g_frame_time_sq, g_frame_time_sq,
                                 g_frame_time);
            if (w.v.goal.z + 5.9000001f <= m->pos.z)
                m->state = BOAT_AT_END;
            break;
        case BOAT_AT_END:
            /* The lift goes down for a hero who is below it, and up again with them. */
            qcopy(&w.v.goal, &vars->path->points[vars->next_point]);
            if (vars->rises != 0) {
                if (g_hero.motion.pos.f[2] < m->pos.z) {
                    ApproachWithVelocity(&m->pos.z, w.v.goal.z + 1.0f, &vars->speed, g_frame_time_sq, g_frame_time_sq,
                                         g_frame_time);
                } else {
                    ApproachWithVelocity(&m->pos.z, w.v.goal.z + 8.0f, &vars->speed, g_frame_time_sq, g_frame_time_sq,
                                         g_frame_time);
                }
            }
            break;
    }
    {
        float frame_time = g_frame_time;
        float rock_x = frame_time * DEG(25);
        float rock_y = frame_time * DEG(35);
        float bob;
        vars->base_z = m->pos.z;
        vars->bob_angle = FastAddRots(vars->bob_angle, frame_time * DEG(90));
        bob = 0.13f;
        m->pos.z = m->pos.z + FastSin(vars->bob_angle) * bob;
        wobble_moby(m, &vars->rock_angles[0], &vars->rock_angles[1], DEG(2.4), rock_x, rock_y);
    }
    FastVecSub(&moved, &m->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &moved, &old_rot, &m->rot);
}

/* The boat starts when it waits and the hero stands on it. The resort owner asks in every frame of the ride; returns 1
   in the one when it starts. */
int try_start_pokitaru_boat(unsigned char *moby) {
    Moby *ground;
    if (((Moby *)moby)->state != BOAT_WAITS)
        return 0;
    ground = g_hero.ground_moby;
    if (ground != (Moby *)moby || g_hero.air_frames.s)
        return 0;
    ground->state = BOAT_DRIVES;
    if (ground->next_seq) {
        int ticks = scale_ticks(20);
        MobyBlendAnimation(ground, 0, 0, ticks);
    }
    return 1;
}

/* KEPT: its address is made in another way here. */
extern int pokitaru_frame_count_r __asm__("D_L11_0015F6B0") MACRO_ADDR;

/* Turns the four rotors of the boat (joints 0 to 3), and blows bubbles out behind them while it is in the water.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l11/gameplay/entities/002cb668.c, FUN_L11_0030a500. */
void update_pokitaru_boat_rotors_and_bubbles(struct Moby *moby) {
    PokitaruBoatVars *vars = (PokitaruBoatVars *)moby->pvars;
    float rotor_pos[4];
    float pos[4];
    float velocity[4];
    float speed;
    float turn;
    float heading;
    int i;
    int bubbles;
    int j;
    int k;
    float size;

    for (i = 0; i < 4; i++) {
        if (!vars->rotor[i].attached)
            AttachManipulator(moby, i, &vars->rotor[i]);
        turn = g_frame_time * 12.217304f /* 700 degrees. KEPT: DEG(700) is a bit more */;
        if (moby->state == BOAT_WAITS)
            turn = g_frame_time * DEG(150);
        if (vars->rotor[i].attached) {
            vars->rotor_angle[i] = FastAddRots(vars->rotor_angle[i], turn);
            build_axis_rotation_quaternion(&vars->rotor[i].quat, 0, vars->rotor_angle[i]);
        }
    }
    if (vec_distance_xy(&moby->pos, pokitaru_camera_pos) > 38.0f)
        return;
    if (moby->state == BOAT_WAITS && (pokitaru_frame_count_r & 1))
        return;
    if (!(moby->pos.z < 224.5f))
        return;
    for (j = 0; j < 4; j++) {
        moby_point_position(moby, j, rotor_pos);
        bubbles = moby->state == BOAT_WAITS ? 1 : 2;
        for (k = 0; k < bubbles; k++) {
            pos[0] = rotor_pos[0] + randf_sym(0.0f, 0.3f);
            pos[1] = rotor_pos[1] + randf_sym(0.0f, 0.3f);
            pos[2] = rotor_pos[2] + randf_sym(0.0f, 0.3f);
            heading = FastAddRots(moby->rot.z, randf_sym(0.0f, DEG(7)) + DEG(180));
            speed = random_float_between(2.0f, 5.0f) * g_frame_time;
            if (moby->state == BOAT_WAITS)
                speed *= 0.4f;
            velocity[0] = FastCos(heading) * speed;
            velocity[1] = FastSin(heading) * speed;
            velocity[2] = 0.0f;
            velocity[2] = random_float_between(-2.0f, 2.0f) * g_frame_time;
            size = random_float_between(6300.0f, 14700.0f);
            spawn_bubble_particle(pos, velocity, size, 222.5f); /* up to the sea */
        }
    }
}

/* Whether a boat is there (BOAT_AT_END), or the fan bridge is out (FAN_BRIDGE_IS_OUT). */
int is_boat_at_end(unsigned char *arg) {
    return ((Moby *)arg)->state == BOAT_AT_END;
}

/* Puts a boat to the last point but one of its route, turned to the last one, where a ride ends: for a hero who was
   there before. */
void send_boat_to_end(Moby *arg) {
    ((PokitaruBoatVars *)arg->pvars)->goes_to_end = 1;
}

/* Returns 1 when no Puffoid of the landing can fight any more, or the boat has no group. */
int is_pokitaru_boat_target_group_clear(Moby *m) {
    int group = ((PokitaruBoatVars *)m->pvars)->puffoid_group;
    short *entry;
    if (group < 0 || pokitaru_moby_group_count < group)
        return 1;
    entry = pokitaru_moby_groups[group];
    if (entry == 0)
        return 1;
    do {
        Moby *other = POKITARU_MOBY(*entry & 0x7FFF);
        if ((signed char)other->state >= 0 && other->oclass == MOBY_CLASS_PUFFOID) {
            if (is_puffoid_unable_to_fight(other) == 0)
                return 0;
        }
    } while (*entry++ >= 0);
    return 1;
}

/* ---- The bridge that builds itself ---- */

/* It stands from the thruster pack lock on: three arches at each of its two sides turn up out of the ground, struts
   lie down between them, hangers fold down from those, and the four plates of the road slide out. */

enum BridgePartClass {
    BRIDGE_CLASS = 1156,
    BRIDGE_ARCH_CLASS = 1152,
    BRIDGE_STRUT_CLASS = 1153,
    BRIDGE_HANGER_CLASS = 1154,
    BRIDGE_PLATE_CLASS = 1155,
    FAN_BRIDGE_CLASS = 1157,
    FAN_BRIDGE_PLATE_CLASS = 1207
};

/* Vars of the moby in its middle (BRIDGE_CLASS) */
typedef struct BridgeVars {
    s32 lock; /* 0x00 the thruster pack lock, -1 none */
    s32 first_camera; /* 0x04 the camera moves from this cuboid */
    s32 last_camera; /* 0x08 to this one */
    f32 fade; /* 0x0C of the screen, 1 is black */
} BridgeVars;

/* Vars of a plate */
typedef struct BridgePlateVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
} BridgePlateVars;

enum BridgeState {
    BRIDGE_STARTS = 0,
    BRIDGE_WAITS = 1,
    BRIDGE_SCREEN_DARKENS = 2,
    BRIDGE_IS_BUILT = 3, /* the scene. Moby.command: 1 when the player skips it */
    BRIDGE_SCREEN_LIGHTENS = 4,
    BRIDGE_STANDS = 5
};

/* KEPT: gSpecialItems[POKITARU_BRIDGE_IS_BUILT] as a field of a struct, for the same code. */
typedef struct BridgeProgress {
    char pad[POKITARU_BRIDGE_IS_BUILT];
    unsigned char is_built;
} BridgeProgress;

extern void update_child_set_poses(void *);

extern Moby *building_bridge_arch_mobys[6]; /* the arches */
extern Moby *building_bridge_second_mobys[4] MACRO_ADDR; /* the struts */
extern Moby *building_bridge_third_mobys[4] MACRO_ADDR; /* the hangers */
extern Moby *building_bridge_fourth_mobys[4] MACRO_ADDR; /* the plates */
extern float pokitaru_fade_level MACRO_ADDR; /* how dark the screen is, 0 to 1 */

/* How far each part is, 0 to 1: the arches, the struts (odd and even ones), the hangers (odd and even), the plates and
   the camera. The ones below are how fast. */
extern float building_bridge_fold_rotation_x_progress SDATA(building_bridge_fold_rotation_x_progress);
extern float building_bridge_left_swing_progress SDATA(building_bridge_left_swing_progress);
extern float building_bridge_even_source_child_rotation_x_progress
    SDATA(building_bridge_even_source_child_rotation_x_progress);
extern float building_bridge_odd_turn_progress SDATA(building_bridge_odd_turn_progress);
extern float building_bridge_even_attached_child_rotation_y_progress
    SDATA(building_bridge_even_attached_child_rotation_y_progress);
extern float building_bridge_final_child_axis0_spacing_progress
    SDATA(building_bridge_final_child_axis0_spacing_progress);
extern float building_bridge_camera_pose_blend_progress SDATA(building_bridge_camera_pose_blend_progress);
extern float building_bridge_fold_rotation_x_progress_step SDATA(building_bridge_fold_rotation_x_progress_step);
extern float building_bridge_odd_source_child_rotation_x_progress_step
    SDATA(building_bridge_odd_source_child_rotation_x_progress_step);
extern float building_bridge_even_source_child_rotation_x_progress_step
    SDATA(building_bridge_even_source_child_rotation_x_progress_step);
extern float building_bridge_odd_attached_child_rotation_y_progress_step
    SDATA(building_bridge_odd_attached_child_rotation_y_progress_step);
extern float building_bridge_even_attached_child_rotation_y_progress_step
    SDATA(building_bridge_even_attached_child_rotation_y_progress_step);
extern float building_bridge_final_child_axis0_spacing_progress_step
    SDATA(building_bridge_final_child_axis0_spacing_progress_step);
extern float building_bridge_camera_pose_blend_progress_step SDATA(building_bridge_camera_pose_blend_progress_step);

/* The bridge: waits for its lock, then shows in a scene how the parts come one after another. A player who saw it
   once can skip it with any button. */
void self_building_bridge_update(Moby *moby) {
    BridgeVars *vars = (void *)moby->pvars;
    float place[4];
    float rot[4];
    int i, j, k, l;
    int m, n, o, p;

    switch (moby->state) {
        case BRIDGE_STARTS:
            moby->flags |= MOBY_HIDDEN;
            moby->visible = 0;
            moby->collision = 0;
            building_bridge_fold_rotation_x_progress = 0.0f;
            building_bridge_left_swing_progress = 0.0f;
            building_bridge_even_source_child_rotation_x_progress = 0.0f;
            building_bridge_odd_turn_progress = 0.0f;
            building_bridge_even_attached_child_rotation_y_progress = 0.0f;
            building_bridge_final_child_axis0_spacing_progress = 0.0f;
            building_bridge_camera_pose_blend_progress = 0.0f;
            moby->command = 0;
            for (i = 0; i < 6; i++) {
                Moby *part;
                building_bridge_arch_mobys[i] = CreateMoby(BRIDGE_ARCH_CLASS);
                building_bridge_arch_mobys[i]->draw_dist = 64;
                building_bridge_arch_mobys[i]->visible = 1;
                building_bridge_arch_mobys[i]->light = g_hero.moby->light;
                part = building_bridge_arch_mobys[i];
                qcopy(&part->pos, &moby->pos);
                qcopy(&part->rot, &moby->rot);
                part->flags |= MOBY_HIDDEN;
                building_bridge_arch_mobys[i]->visible = 0;
                building_bridge_arch_mobys[i]->collision = 0;
            }
            for (j = 0; j < 4; j++) {
                Moby *part;
                building_bridge_second_mobys[j] = CreateMoby(BRIDGE_STRUT_CLASS);
                building_bridge_second_mobys[j]->draw_dist = 64;
                building_bridge_second_mobys[j]->visible = 1;
                building_bridge_second_mobys[j]->light = g_hero.moby->light;
                part = building_bridge_second_mobys[j];
                qcopy(&part->pos, &moby->pos);
                qcopy(&part->rot, &moby->rot);
                part->flags |= MOBY_HIDDEN;
                building_bridge_second_mobys[j]->visible = 0;
                building_bridge_second_mobys[j]->collision = 0;
            }
            for (k = 0; k < 4; k++) {
                Moby *part;
                building_bridge_third_mobys[k] = CreateMoby(BRIDGE_HANGER_CLASS);
                building_bridge_third_mobys[k]->draw_dist = 64;
                building_bridge_third_mobys[k]->visible = 1;
                building_bridge_third_mobys[k]->light = g_hero.moby->light;
                part = building_bridge_third_mobys[k];
                qcopy(&part->pos, &moby->pos);
                qcopy(&part->rot, &moby->rot);
                part->flags |= MOBY_HIDDEN;
                building_bridge_third_mobys[k]->visible = 0;
                building_bridge_third_mobys[k]->collision = 0;
            }
            for (l = 0; l < 4; l++) {
                Moby *part;
                BridgePlateVars *plate;
                building_bridge_fourth_mobys[l] = CreateMoby(BRIDGE_PLATE_CLASS);
                building_bridge_fourth_mobys[l]->draw_dist = 64;
                building_bridge_fourth_mobys[l]->visible = 1;
                building_bridge_fourth_mobys[l]->light = g_hero.moby->light;
                part = building_bridge_fourth_mobys[l];
                qcopy(&part->pos, &moby->pos);
                qcopy(&part->rot, &moby->rot);
                part->flags |= MOBY_HAS_BLOCKS;
                plate = (void *)building_bridge_fourth_mobys[l]->pvars;
                plate->blocks.ride = &plate->ride;
                plate->ride.flags |= MOBY_RIDE_LEDGE;
                building_bridge_fourth_mobys[l]->flags |= MOBY_HIDDEN;
                building_bridge_fourth_mobys[l]->visible = 0;
                building_bridge_fourth_mobys[l]->collision = 0;
            }
            update_child_set_poses(moby);
            moby->state = BRIDGE_WAITS;
            break;
        case BRIDGE_WAITS:
            if (vars->lock != -1 && is_pack_lock_pressed((char *)pokitaru_mobys + (vars->lock << 8))) {
                moby->state = BRIDGE_SCREEN_DARKENS;
            }
            break;
        case BRIDGE_SCREEN_DARKENS:
            ApproachValue(&vars->fade, 1.0f, g_frame_time * 4.0f);
            pokitaru_fade_level = vars->fade;
            if (pokitaru_fade_level >= 1.0f) {
                moby->state = BRIDGE_IS_BUILT;
                qcopy(place, &((Moby *)((char *)pokitaru_mobys + (vars->lock << 8)))->pos);
                place[2] += 5.0f;
                place[2] = probe_ground_height(place, 0, 0.5f);
                clear_vector(rot);
                rot[2] = fast_atan2(moby->pos.x - place[0], moby->pos.y - place[1]);
                place_hero(place, rot, HERO_STATE_STAND_STILL, 1);
                pose_camera_start(&pokitaru_cuboids[vars->first_camera].pos, &pokitaru_cuboids[vars->last_camera].rot,
                                  1, 0, 0);
                for (m = 0; m < 6; m++) {
                    building_bridge_arch_mobys[m]->flags &= ~MOBY_HIDDEN;
                    building_bridge_arch_mobys[m]->visible = 1;
                    building_bridge_arch_mobys[m]->collision = building_bridge_arch_mobys[m]->pclass->collision;
                }
                for (n = 0; n < 4; n++) {
                    building_bridge_second_mobys[n]->flags &= ~MOBY_HIDDEN;
                    building_bridge_second_mobys[n]->visible = 1;
                    building_bridge_second_mobys[n]->collision = building_bridge_second_mobys[n]->pclass->collision;
                }
                for (o = 0; o < 4; o++) {
                    building_bridge_third_mobys[o]->flags &= ~MOBY_HIDDEN;
                    building_bridge_third_mobys[o]->visible = 1;
                    building_bridge_third_mobys[o]->collision = building_bridge_third_mobys[o]->pclass->collision;
                }
                for (p = 0; p < 4; p++) {
                    building_bridge_fourth_mobys[p]->flags &= ~MOBY_HIDDEN;
                    building_bridge_fourth_mobys[p]->visible = 1;
                    building_bridge_fourth_mobys[p]->collision = building_bridge_fourth_mobys[p]->pclass->collision;
                }
                Moby_PlaySound(0, 0, moby);
            }
            break;
        case BRIDGE_IS_BUILT:
            if (building_bridge_fold_rotation_x_progress < 1.0f) {
                ApproachWithVelocity(&building_bridge_fold_rotation_x_progress, 1.0f,
                                     &building_bridge_fold_rotation_x_progress_step, g_frame_time_sq, g_frame_time_sq,
                                     g_frame_time);
            }
            if (building_bridge_fold_rotation_x_progress > 0.9f && building_bridge_left_swing_progress == 0.0f) {
                Moby_PlaySound(1, 0, moby);
            }
            if (building_bridge_fold_rotation_x_progress > 0.9f && building_bridge_left_swing_progress < 1.0f) {
                ApproachWithVelocity(&building_bridge_left_swing_progress, 1.0f,
                                     &building_bridge_odd_source_child_rotation_x_progress_step, g_frame_time_sq * 2.0f,
                                     g_frame_time_sq * 2.0f, g_frame_time * 2.0f);
            }
            if (building_bridge_left_swing_progress > 0.5f &&
                building_bridge_even_source_child_rotation_x_progress == 0.0f) {
                Moby_PlaySound(1, 0, moby);
            }
            if (building_bridge_left_swing_progress > 0.5f &&
                building_bridge_even_source_child_rotation_x_progress < 1.0f) {
                ApproachWithVelocity(&building_bridge_even_source_child_rotation_x_progress, 1.0f,
                                     &building_bridge_even_source_child_rotation_x_progress_step,
                                     g_frame_time_sq * 2.0f, g_frame_time_sq * 2.0f, g_frame_time * 2.0f);
            }
            if (building_bridge_left_swing_progress >= 1.0f && building_bridge_odd_turn_progress < 1.0f) {
                ApproachWithVelocity(&building_bridge_odd_turn_progress, 1.0f,
                                     &building_bridge_odd_attached_child_rotation_y_progress_step,
                                     g_frame_time_sq * 2.0f, g_frame_time_sq * 2.0f, g_frame_time * 2.0f);
            }
            if (building_bridge_even_source_child_rotation_x_progress >= 1.0f &&
                building_bridge_even_attached_child_rotation_y_progress < 1.0f) {
                ApproachWithVelocity(&building_bridge_even_attached_child_rotation_y_progress, 1.0f,
                                     &building_bridge_even_attached_child_rotation_y_progress_step,
                                     g_frame_time_sq * 2.0f, g_frame_time_sq * 2.0f, g_frame_time * 2.0f);
            }
            if (building_bridge_even_attached_child_rotation_y_progress > 0.9f &&
                building_bridge_final_child_axis0_spacing_progress < 1.0f) {
                ApproachWithVelocity(&building_bridge_final_child_axis0_spacing_progress, 1.0f,
                                     &building_bridge_final_child_axis0_spacing_progress_step, g_frame_time_sq * 2.0f,
                                     g_frame_time_sq * 4.0f, g_frame_time * 2.0f);
            }
            update_child_set_poses(moby);
            if (((BridgeProgress *)gSpecialItems)->is_built != 0 && pad0_pressed != 0) {
                moby->command = 1;
            }
            if (building_bridge_final_child_axis0_spacing_progress < 1.0f && moby->command == 0) {
                ApproachValue(&vars->fade, 0.0f, g_frame_time * 4.0f);
            } else {
                ApproachValue(&vars->fade, 1.0f, g_frame_time * 4.0f);
            }
            pokitaru_fade_level = vars->fade;
            ApproachWithVelocity(&building_bridge_camera_pose_blend_progress, 1.0f,
                                 &building_bridge_camera_pose_blend_progress_step, g_frame_time_sq * 0.2f,
                                 g_frame_time_sq * 0.2f, g_frame_time * 0.2f);
            lerp_vector(place, &pokitaru_cuboids[vars->first_camera].pos, &pokitaru_cuboids[vars->last_camera].pos,
                        building_bridge_camera_pose_blend_progress);
            lerp_vector(rot, &pokitaru_cuboids[vars->first_camera].rot, &pokitaru_cuboids[vars->last_camera].rot,
                        building_bridge_camera_pose_blend_progress);
            set_camera_position(place);
            set_camera_rotation(rot);
            if (vars->fade >= 1.0f) {
                building_bridge_fold_rotation_x_progress = 1.0f;
                building_bridge_left_swing_progress = 1.0f;
                building_bridge_even_source_child_rotation_x_progress = 1.0f;
                building_bridge_odd_turn_progress = 1.0f;
                building_bridge_even_attached_child_rotation_y_progress = 1.0f;
                building_bridge_final_child_axis0_spacing_progress = 1.0f;
                update_child_set_poses(moby);
                moby->state = BRIDGE_SCREEN_LIGHTENS;
                pose_camera_end(3);
                place_hero(g_hero.motion.pos.f, g_hero.motion.rot.f, HERO_STATE_IDLE, 1);
                ((BridgeProgress *)gSpecialItems)->is_built = 1;
            }
            break;
        case BRIDGE_SCREEN_LIGHTENS:
            ApproachValue(&vars->fade, 0.0f, g_frame_time * 4.0f);
            pokitaru_fade_level = vars->fade;
            if (pokitaru_fade_level == 0.0f) {
                moby->state = BRIDGE_STANDS;
            }
            break;
    }
}
extern float building_bridge_height_offset SDATA(building_bridge_height_offset); /* -14 */
extern float building_bridge_child_axis2_offset_length SDATA(building_bridge_child_axis2_offset_length); /* 22 */
extern float building_bridge_side_offset SDATA(building_bridge_side_offset); /* -6 */
extern float building_bridge_fold_rotation_x_degrees SDATA(building_bridge_fold_rotation_x_degrees); /* 90 */
extern float building_bridge_tilt_deg SDATA(building_bridge_tilt_deg); /* 30 */
extern float building_bridge_attached_child_source_axis2_offset_length
    SDATA(building_bridge_attached_child_source_axis2_offset_length);
extern float building_bridge_attached_child_source_axis1_offset_length
    SDATA(building_bridge_attached_child_source_axis1_offset_length);
extern float building_bridge_attached_child_rotation_y_degrees
    SDATA(building_bridge_attached_child_rotation_y_degrees); /* -240 */
extern float building_bridge_slider_height SDATA(building_bridge_slider_height); /* -0.2 */

/* Places the parts of the bridge for how far each of them is. Arches and struts stand on a circle round a line below
   the bridge; the first half of each is one side, the second half the other. */
void update_child_set_poses(void *mv) {
    struct Moby *m = (struct Moby *)mv;
    Vec4f v;
    Vec4f a;
    Vec4f b;
    int i;
    int j;
    int n;
    int q;

    for (i = 0; i < 6; i++) {
        int side = (i >= 3) ? 1 : -1;
        float angle =
            (float)(i % 3) * DEG(30) -
            (building_bridge_fold_rotation_x_degrees * (1.0f - building_bridge_fold_rotation_x_progress) + 30.0f) *
                DEG_TO_RAD;
        qcopy_nc(&building_bridge_arch_mobys[i]->rot, &m->rot);
        {
            float yaw = FastAddRots(building_bridge_arch_mobys[i]->rot.z, (float)side * DEG(90));
            float tilt = building_bridge_tilt_deg;
            building_bridge_arch_mobys[i]->rot.z = yaw;
            building_bridge_arch_mobys[i]->rot.y = tilt * DEG_TO_RAD;
        }
        building_bridge_arch_mobys[i]->rot.x = angle;
        euler_rotation_basis(&building_bridge_arch_mobys[i]->rot_row0, &building_bridge_arch_mobys[i]->rot);
        clear_vector(&v);
        vec_scale_to_length(&v, &m->rot_row0, 14.0f);
        v.z += building_bridge_height_offset;
        FastVecAdd(&v, &v, &m->pos);
        vec_scale_to_length(&a, &building_bridge_arch_mobys[i]->rot_row2, building_bridge_child_axis2_offset_length);
        vec_scale_to_length(&b, &m->rot_row1, (float)side * building_bridge_side_offset);
        FastVecAdd(&a, &a, &b);
        FastVecAdd(&a, &a, &v);
        qcopy_nc(&building_bridge_arch_mobys[i]->pos, &a);
        moby_build_matrix(building_bridge_arch_mobys[i]);
    }
    /* The struts come up with the arches, 15 degrees between them, and then lie down. */
    for (j = 0; j < 4; j++) {
        int side = (j >= 2) ? 1 : -1;
        int lean = (j & 1) ? -1 : 1;
        float angle =
            (float)(j % 2) * DEG(30) -
            (building_bridge_fold_rotation_x_degrees * (1.0f - building_bridge_fold_rotation_x_progress) + 15.0f) *
                DEG_TO_RAD;
        float turn;
        qcopy_nc(&building_bridge_second_mobys[j]->rot, &m->rot);
        {
            float yaw = FastAddRots(building_bridge_second_mobys[j]->rot.z, (float)side * DEG(90));
            float tilt = building_bridge_tilt_deg;
            building_bridge_second_mobys[j]->rot.z = yaw;
            building_bridge_second_mobys[j]->rot.y = tilt * DEG_TO_RAD;
        }
        building_bridge_second_mobys[j]->rot.x = angle;
        euler_rotation_basis(&building_bridge_second_mobys[j]->rot_row0, &building_bridge_second_mobys[j]->rot);
        clear_vector(&v);
        vec_scale_to_length(&v, &m->rot_row0, 14.0f);
        v.z += building_bridge_height_offset;
        FastVecAdd(&v, &v, &m->pos);
        vec_scale_to_length(&a, &building_bridge_second_mobys[j]->rot_row2, building_bridge_child_axis2_offset_length);
        vec_scale_to_length(&b, &m->rot_row1, (float)side * building_bridge_side_offset);
        FastVecAdd(&a, &a, &b);
        FastVecAdd(&a, &a, &v);
        qcopy(&building_bridge_second_mobys[j]->pos, &a);
        turn = FastSubRots((float)lean * DEG(15), DEG(80));
        turn = turn * ((lean == -1) ? building_bridge_left_swing_progress
                                    : building_bridge_even_source_child_rotation_x_progress);
        turn = FastAddRots(turn, DEG(80));
        building_bridge_second_mobys[j]->rot.x = FastAddRots(building_bridge_second_mobys[j]->rot.x, turn);
        moby_build_matrix(building_bridge_second_mobys[j]);
    }
    /* Each hanger turns at the end of its strut. */
    for (n = 0; n < 4; n++) {
        float progress;
        vec_scale_to_length(&v, &building_bridge_second_mobys[n]->rot_row2,
                            building_bridge_attached_child_source_axis2_offset_length);
        vec_scale_to_length(&a, &building_bridge_second_mobys[n]->rot_row1,
                            building_bridge_attached_child_source_axis1_offset_length);
        FastVecAdd(&v, &v, &a);
        FastVecAdd(&building_bridge_third_mobys[n]->pos, &building_bridge_second_mobys[n]->pos, &v);
        qcopy(&building_bridge_third_mobys[n]->rot, &building_bridge_second_mobys[n]->rot);
        progress =
            (n & 1) ? building_bridge_odd_turn_progress : building_bridge_even_attached_child_rotation_y_progress;
        building_bridge_third_mobys[n]->rot.y =
            FastAddRots(building_bridge_third_mobys[n]->rot.y,
                        -(building_bridge_attached_child_rotation_y_degrees * DEG_TO_RAD) * progress);
        moby_build_matrix(building_bridge_third_mobys[n]);
    }
    /* Two plates from each end meet in the middle, 14 in front of the bridge's moby. */
    for (q = 0; q < 4; q++) {
        float side;
        float distance;
        side = -1.0f;
        if (q >= 2) {
            side = 1.0f;
        }
        distance = (float)(q & 1) * 7.5f + 3.75f + (1.0f - building_bridge_final_child_axis0_spacing_progress) * 13.25f;
        if (20.0f < distance) {
            distance = 20.0f;
        }
        distance *= side;
        vec_scale_to_length(&v, &m->rot_row0, distance + 14.0f);
        v.z = building_bridge_slider_height;
        FastVecAdd(&building_bridge_fourth_mobys[q]->pos, &v, &m->pos);
        qcopy_nc(&building_bridge_fourth_mobys[q]->rot, &m->rot);
        moby_build_matrix(building_bridge_fourth_mobys[q]);
    }
}

/* ---- The fan bridge ---- */

/* The bridge that a floor button opens: four fans of six plates each turn out of the rock. The resort owner waits for
   it (OWNER_WAITS_FOR_BRIDGE). */

#define FANS 4
#define FAN_PLATES 6

/* Vars of the moby in its middle (FAN_BRIDGE_CLASS) */
typedef struct FanBridgeVars {
    struct Moby *plates[FANS][FAN_PLATES]; /* 0x00 */
    s32 button; /* 0x60 the floor button */
    s32 first_camera; /* 0x64 the camera moves from this cuboid */
    s32 last_camera; /* 0x68 to this one */
    f32 progress; /* 0x6C 0 in the rock, 1 out */
    f32 progress_velocity; /* 0x70 */
    f32 last_progress; /* 0x74 only written */
    f32 fade; /* 0x78 -1 to 1: the screen is black at 0 */
} FanBridgeVars;

enum FanBridgeState {
    FAN_BRIDGE_STARTS = 0,
    FAN_BRIDGE_WAITS = 1,
    FAN_BRIDGE_SCENE_STARTS = 2,
    FAN_BRIDGE_TURNS_OUT = 3,
    FAN_BRIDGE_SCENE_ENDS = 4,
    FAN_BRIDGE_IS_OUT = 5
};

extern void update_child_grid_poses(struct Moby *);
extern int fan_bridge_cleared_word SDATA(fan_bridge_cleared_word); /* only written */
extern float fan_bridge_camera_accel SDATA(fan_bridge_camera_accel);
extern float fan_bridge_camera_decel SDATA(fan_bridge_camera_decel);
extern float fan_bridge_camera_max_speed SDATA(fan_bridge_camera_max_speed);

/* The fan bridge: waits for its button and shows in a scene how it comes out. When the button was pressed on an
   earlier visit it is out from the start. */
void fan_bridge_update(char *m) {
    struct Moby *moby = (struct Moby *)m;
    FanBridgeVars *vars = (FanBridgeVars *)moby->pvars;
    struct Moby *button;
    struct Moby *plate;
    struct Moby *placed;
    Hero *hero;
    float old;
    float darkness;
    float distance;
    float accel;
    float decel;
    float max_speed;
    Vec4f pos;
    Vec4f rot;
    int i;
    int k;
    int ticks;

    switch (moby->state) {
        case FAN_BRIDGE_STARTS:
            hero = &g_hero;
            for (i = 0; i < FANS; i++) {
                struct Moby **slot = &vars->plates[i][0];
                for (k = FAN_PLATES - 1; k >= 0; k--) {
                    plate = CreateMoby(FAN_BRIDGE_PLATE_CLASS);
                    *slot = plate;
                    plate->draw_dist = 64;
                    (*slot)->visible = 1;
                    (*slot)->light = hero->moby->light;
                    (*slot)->flags = moby->flags;
                    placed = *slot;
                    qcopy(&placed->pos, &moby->pos);
                    qcopy(&placed->rot, &moby->rot);
                    slot++;
                }
            }
            *(int *)&vars->progress = 0;
            moby->state = FAN_BRIDGE_WAITS;
            break;
        case FAN_BRIDGE_WAITS:
            button = POKITARU_MOBY(vars->button);
            if (button->command == BUTTON_PRESSED) {
                moby->state = FAN_BRIDGE_SCENE_STARTS;
                vars->fade = -1.0f;
                fan_bridge_cleared_word = 0;
                Moby_PlaySound(0, 0, m);
            } else if (button->command == BUTTON_PRESSED_BEFORE) {
                vars->progress = 1.0f;
                moby->state = FAN_BRIDGE_IS_OUT;
            }
            break;
        case FAN_BRIDGE_SCENE_STARTS:
            old = vars->fade;
            ticks = scale_ticks(20);
            darkness = 1.0f;
            ApproachValue(&vars->fade, 1.0f, 1.0f / (float)ticks);
            distance = absolute_float(vars->fade);
            darkness = darkness - distance;
            pokitaru_fade_level = darkness;
            if (old < 0.0f) {
                if (0.0f <= vars->fade) {
                    struct Moby *link = &pokitaru_mobys[vars->button];
                    LevelCuboid *camera;
                    place_hero(&link->pos, &link->rot, HERO_STATE_STAND_STILL, 1);
                    camera = &pokitaru_cuboids[vars->first_camera];
                    pose_camera_start(&camera->pos, &camera->rot, 1, 0, 0);
                    break;
                }
            }
            if (1.0f <= vars->fade) {
                moby->state = FAN_BRIDGE_TURNS_OUT;
            }
            break;
        case FAN_BRIDGE_TURNS_OUT:
            distance = g_frame_time_sq;
            accel = fan_bridge_camera_accel * distance;
            decel = fan_bridge_camera_decel * distance;
            max_speed = fan_bridge_camera_max_speed * g_frame_time;
            vars->last_progress = vars->progress;
            ApproachWithVelocity(&vars->progress, 1.0f, &vars->progress_velocity, accel, decel, max_speed);
            lerp_vector(&pos, &pokitaru_cuboids[vars->first_camera].pos, &pokitaru_cuboids[vars->last_camera].pos,
                        vars->progress);
            clear_vector(&rot);
            rot.x = FastSubRots(pokitaru_cuboids[vars->last_camera].rot.f[0],
                                pokitaru_cuboids[vars->first_camera].rot.f[0]) *
                    vars->progress;
            rot.x = FastAddRots(pokitaru_cuboids[vars->first_camera].rot.f[0], rot.x);
            rot.y = FastSubRots(pokitaru_cuboids[vars->last_camera].rot.f[1],
                                pokitaru_cuboids[vars->first_camera].rot.f[1]) *
                    vars->progress;
            rot.y = FastAddRots(pokitaru_cuboids[vars->first_camera].rot.f[1], rot.y);
            rot.z = FastSubRots(pokitaru_cuboids[vars->last_camera].rot.f[2],
                                pokitaru_cuboids[vars->first_camera].rot.f[2]) *
                    vars->progress;
            rot.z = FastAddRots(pokitaru_cuboids[vars->first_camera].rot.f[2], rot.z);
            set_camera_position(&pos);
            set_camera_rotation(&rot);
            if (1.0f <= vars->progress) {
                moby->state = FAN_BRIDGE_SCENE_ENDS;
                vars->fade = -1.0f;
            }
            break;
        case FAN_BRIDGE_SCENE_ENDS:
            old = vars->fade;
            ticks = scale_ticks(20);
            darkness = 1.0f;
            ApproachValue(&vars->fade, 1.0f, 1.0f / (float)ticks);
            distance = absolute_float(vars->fade);
            darkness = darkness - distance;
            pokitaru_fade_level = darkness;
            if (old < 0.0f) {
                if (0.0f <= vars->fade) {
                    place_hero(&g_hero.motion.pos, &g_hero.motion.rot, HERO_STATE_IDLE, 1);
                    pose_camera_end(3);
                    break;
                }
            }
            if (1.0f <= vars->fade) {
                moby->state = FAN_BRIDGE_IS_OUT;
            }
            break;
        case FAN_BRIDGE_IS_OUT:
        default:
            break;
    }
    update_child_grid_poses(moby);
}

extern float fan_bridge_row_offset SDATA(fan_bridge_row_offset); /* 7: from the middle to the fans, along the bridge */
extern float fan_bridge_side_offset SDATA(fan_bridge_side_offset); /* 7: the same to the side */
extern float fan_bridge_child_offset SDATA(fan_bridge_child_offset); /* 10: from the middle of a fan to a plate */

/* Places the plates for FanBridgeVars.progress. The plates of a fan are 15 degrees apart over a quarter of a circle; a
   fan that is in has all six plates on one place. The first two fans turn by 180 degrees; a plate that is past 45
   degrees is moved by 90, onto the free end. The others turn by 90. The first two fans turn while progress is below 1,
   the others only from 0.5 on.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l11/gameplay/vendor/0030c788.c, FUN_L11_0030dd18. */
void update_child_grid_poses(struct Moby *m) {
    Vec4f along;
    Vec4f across;
    Vec4f v;
    char *vars;
    struct Moby *(*plates)[FAN_PLATES];
    float progress;
    float first_turn;
    float second_turn;
    float turn;
    float angle;
    int row;
    int col;

    vars = m->pvars;
    plates = ((FanBridgeVars *)vars)->plates;
    vec_scale_to_length(&along, &m->rot_row0, (fan_bridge_row_offset));
    vec_scale_to_length(&across, &m->rot_row1, (fan_bridge_side_offset));
    progress = ((FanBridgeVars *)vars)->progress;
    first_turn = 90.0f - progress * 180.0f;
    if (first_turn < -90.0f) {
        first_turn = -90.0f;
    }
    second_turn = 90.0f - (progress - 0.5f) * 180.0f;
    if (90.0f < second_turn) {
        second_turn = 90.0f;
    } else if (second_turn < 0.0f) {
        second_turn = 0.0f;
    }
    for (row = 0; row < FANS; row++) {
        for (col = 0; col < FAN_PLATES; col++) {
            turn = (row < 2) ? first_turn : second_turn;
            if (row < 2) {
                FastVecAdd(&plates[row][col]->pos, &m->pos, &along);
            } else {
                FastVecSub(&plates[row][col]->pos, &m->pos, &along);
            }
            angle = ((float)col - 2.5f) * DEG(15);
            if (row & 1) {
                plates[row][col]->rot.z = FastAddRots(m->rot.z, 0.0f);
                angle = FastAddRots(angle, turn * DEG_TO_RAD);
                if (angle < -DEG(45)) {
                    angle += DEG(90);
                }
            } else {
                plates[row][col]->rot.z = FastAddRots(m->rot.z, DEG(180));
                angle = FastSubRots(angle, turn * DEG_TO_RAD);
                if (DEG(45) < angle) {
                    angle -= DEG(90);
                }
            }
            if (DEG(45) < angle) {
                angle = DEG(45);
            } else if (angle < -DEG(45)) {
                angle = -DEG(45);
            }
            plates[row][col]->rot.z = FastAddRots(plates[row][col]->rot.z, angle);
            euler_rotation_basis(&plates[row][col]->rot_row0, &plates[row][col]->rot);
            vec_scale_to_length(&v, &plates[row][col]->rot_row1, -(fan_bridge_child_offset));
            if (row & 1) {
                FastVecAdd(&v, &v, &across);
            } else {
                FastVecSub(&v, &v, &across);
            }
            FastVecAdd(&plates[row][col]->pos, &plates[row][col]->pos, &v);
            moby_build_matrix(plates[row][col]);
        }
    }
}

/* ---- The water of the sewers ---- */

#define POKITARU_WATER_TILES 20 /* the level has 14 */
#define SEWER_WATER_LOW_Z 132.36f /* of the pool that the Hydrodisplacer empties */
#define SEWER_WATER_HIGH_Z 137.0f

enum WaterTileState { WATER_STARTS = 0, WATER_LOOKS_FOR_NEIGHBORS = 1, WATER_IS_HIGH = 2, WATER_IS_LOW = 3 };

/* Moby.command of the tiles, set by the Hydrodisplacer. In the other direction it is POOL_IS_LOW or POOL_IS_HIGH. */
#define WATER_TURNS_HIGH 4
#define WATER_TURNS_LOW 8

extern WaterLook l11_water_tile_light;
/* While the tiles start: the next number */
extern int pokitaru_pool_tile_count SDATA(pokitaru_pool_tile_count);
#define NEXT_WATER_TILE pokitaru_pool_tile_count
extern char pokitaru_pool_tile_overflow_msg[];
/* The places of the tiles in whole numbers (pool_bind_tile). The first two versions have it at another address. */
#if defined(VERSION_US)
#define water_tile_places D_U_L11_001DA740
#elif defined(VERSION_PAL_V1)
#define water_tile_places D_E1_L11_001DA640
#else
#define water_tile_places pokitaru_pool_tile_places
#endif
extern int water_tile_places[][4];
extern float pokitaru_directional_lights[];
extern PoolTile *pokitaru_pool_draw_tiles MACRO_ADDR;
extern int (*pokitaru_pool_draw_places)[4] MACRO_ADDR;
extern int pokitaru_pool_draw_count MACRO_ADDR;
extern float pokitaru_water_fog_far_dist MACRO_ADDR;
extern float pokitaru_water_fog_near_intensity MACRO_ADDR;
extern float pokitaru_water_fog_far_intensity MACRO_ADDR;
extern int pokitaru_water_fog_near_dist MACRO_ADDR;
/* The colour of what is under water. KEPT: bytes, declared as ints for the same code. */
extern int pokitaru_underwater_screen_tint_r MACRO_ADDR;
extern int pokitaru_underwater_screen_tint_g MACRO_ADDR;
extern int pokitaru_underwater_screen_tint_b MACRO_ADDR;
extern int pokitaru_underwater_screen_tint_a MACRO_ADDR;
extern int pokitaru_water_fog_red MACRO_ADDR;
extern int pokitaru_water_fog_green MACRO_ADDR;
extern int pokitaru_water_fog_blue MACRO_ADDR;
extern float pokitaru_camera_pos_z;

extern void render_level_11_water_grids(void);
extern void populate_water_tile_neighbor_indices(int);
#define WATER_TILES ((PoolTile *)l11_water_grids)

/* One square of water: each takes the next free tile. The one with tile 0 also sets up how the water looks, and moves
   and draws all tiles. With the Hydrodisplacer the pool of a faucet sinks and rises as a group. */
void water_tile_update(struct Moby *m) {
    WaterTileVars *vars = (WaterTileVars *)m->pvars;
    int i;
    int n;
    float is_seen;

#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    /* In the sewers. The sea sets the colour for the rest of the level (pokitaru_ocean_update). */
    if (pokitaru_camera_pos_z <= 180.0f) {
        *(unsigned char *)&pokitaru_underwater_screen_tint_r = 0;
        *(unsigned char *)&pokitaru_underwater_screen_tint_g = 40;
        *(unsigned char *)&pokitaru_underwater_screen_tint_b = 48;
        *(unsigned char *)&pokitaru_underwater_screen_tint_a = 64;
        *(unsigned char *)&pokitaru_water_fog_red = 0;
        *(unsigned char *)&pokitaru_water_fog_green = 40;
        *(unsigned char *)&pokitaru_water_fog_blue = 48;
    }
#endif
    switch (m->state) {
        case WATER_STARTS:
            m->update_dist = 255;
            {
                int tile = NEXT_WATER_TILE;
                vars->tile = tile;
                NEXT_WATER_TILE = tile + 1;
                if (tile + 1 >= 128) {
                    STUB_printf(pokitaru_pool_tile_overflow_msg);
                }
            }
            m->update_dist = 255;
            m->flags |= MOBY_HIDDEN;
            m->scale = m->pclass->scale + m->pclass->scale;
            if (vars->tile == 0) {
                WaterLook *look;
                float angle;
                for (i = POKITARU_WATER_TILES - 1; i >= 0; i--) {
                    WATER_TILES[i].blocks = 0;
                }
                pool_init_tiles(WATER_TILES, POKITARU_WATER_TILES);
                pool_set_scale(1.0f);
                look = &l11_water_tile_light;
                look->tile_width = WATER_TILE_SIZE;
                look->tile_height = WATER_TILE_SIZE;
                look->first_x = -8.0f;
                look->first_y = -8.0f;
                look->step_x = 1.0f;
                look->step_y = 1.0f;
                look->mirror_scale = 0.9f;
                look->wave_rate = 0.1f;
                angle = fast_atan2(pokitaru_directional_lights[4], pokitaru_directional_lights[5]);
                look->light_x = FastCos(angle) * 0.57735f;
                look->light_y = FastSin(angle) * 0.57735f;
                look->light_z = -0.57735f;
                look->texture = 56;
                look->second_texture = 57;
                look->second_alpha = 28;
                look->alpha = 64;
                pokitaru_pool_draw_tiles = WATER_TILES;
                pokitaru_pool_draw_places = water_tile_places;
                pokitaru_pool_draw_count = POKITARU_WATER_TILES;
                pokitaru_water_fog_far_dist = 32768.0f;
                pokitaru_water_fog_near_intensity = 255.0f;
                pokitaru_water_fog_far_intensity = 48.0f;
                pokitaru_water_fog_near_dist = 0;
            }
            WATER_TILES[vars->tile].x = m->pos.x;
            WATER_TILES[vars->tile].y = m->pos.y;
            WATER_TILES[vars->tile].z = m->pos.z;
            WATER_TILES[vars->tile].texture = 56;
            WATER_TILES[vars->tile].second_texture = 57;
            WATER_TILES[vars->tile].second_alpha = 28;
            WATER_TILES[vars->tile].alpha = 68;
            WATER_TILES[vars->tile].blocks = 0xFFFF;
            pool_bind_tile(&WATER_TILES[vars->tile], water_tile_places[vars->tile]);
            m->state = WATER_LOOKS_FOR_NEIGHBORS;
            break;
        case WATER_LOOKS_FOR_NEIGHBORS:
            n = vars->tile;
            NEXT_WATER_TILE = 0;
            populate_water_tile_neighbor_indices(n);
            m->state = WATER_IS_HIGH;
            break;
        case WATER_IS_LOW:
            if (m->command & WATER_TURNS_HIGH) {
                vars->moves = 1;
                set_moby_list_state(m->group, WATER_IS_HIGH);
            }
            m->command = POOL_IS_LOW;
            if (vars->moves != 0) {
                ApproachWithVelocity(&m->pos.z, SEWER_WATER_LOW_Z, &vars->speed, g_frame_time_sq * 4.0f,
                                     g_frame_time_sq * 4.0f, g_frame_time * 4.0f);
                Group_CopyZToTableSlots(m);
            }
            /* a small splash somewhere, now and then */
            if (random_integer_below(200) == 0) {
                float x = WATER_TILES[vars->tile].x + random_float_between(-4.0f, 4.0f);
                float y = random_float_between(-4.0f, 4.0f);
                PoolTile *tile = &WATER_TILES[vars->tile];
                pool_splash(tile, 1, 1, x, tile->y + y, 1.0f, -0.03f);
            }
            break;
        case WATER_IS_HIGH:
            if (m->command & WATER_TURNS_LOW) {
                vars->moves = 1;
                set_moby_list_state(m->group, WATER_IS_LOW);
            }
            m->command = POOL_IS_HIGH;
            if (vars->moves != 0) {
                ApproachWithVelocity(&m->pos.z, SEWER_WATER_HIGH_Z, &vars->speed, g_frame_time_sq * 4.0f,
                                     g_frame_time_sq * 4.0f, g_frame_time * 4.0f);
                Group_CopyZToTableSlots(m);
            }
            if (random_integer_below(200) == 0) {
                float x = WATER_TILES[vars->tile].x + random_float_between(-4.0f, 4.0f);
                float y = random_float_between(-4.0f, 4.0f);
                PoolTile *tile = &WATER_TILES[vars->tile];
                pool_splash(tile, 1, 1, x, tile->y + y, 1.0f, -0.03f);
            }
            break;
    }
    if (vars->tile >= 0) {
        /* A tile that the camera cannot see has no blocks, so nothing is done for it. */
        is_seen = 0.0f;
        if (check_scaled_vector_bsphere(m, 64.0f) != -1) {
            is_seen = 1.0f;
        }
        if (is_seen == 0.0f) {
            WATER_TILES[vars->tile].blocks = 0;
        } else {
            WATER_TILES[vars->tile].blocks = 0xFFFF;
        }
        if (vars->tile == 0) {
            pool_flush(WATER_TILES, POKITARU_WATER_TILES);
            AddDrawCallback((void (*)(char *))render_level_11_water_grids, (char *)m);
        }
    }
}

/* Draws all the water of the sewers. */
void render_level_11_water_grids(void) {
    render_water_grids(l11_water_grids, POKITARU_WATER_TILES);
}

/* Writes into a tile which tiles lie round it, so that the waves go on over the edges. */
void populate_water_tile_neighbor_indices(int number) {
    int i;
    PoolTile *tile = &WATER_TILES[number];
    tile->neighbor[POOL_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_ROW_AFTER] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_COLUMN_AFTER] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    tile->neighbor[POOL_CORNER_AFTER] = POOL_NO_NEIGHBOR;
    for (i = 0; i < POKITARU_WATER_TILES; i++) {
        PoolTile *tiles = WATER_TILES;
        if (number != i) {
            PoolTile *self = &tiles[number];
            float x = self->x - tiles[i].x;
            float y = self->y - tiles[i].y;
            if (absolute_float(x) < 0.1f) {
                if (absolute_float(y - WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_ROW_BEFORE] = i;
                if (absolute_float(y + WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_ROW_AFTER] = i;
            } else if (absolute_float(y) < 0.1f) {
                if (absolute_float(x - WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_COLUMN_BEFORE] = i;
                if (absolute_float(x + WATER_TILE_SIZE) < 0.1f)
                    self->neighbor[POOL_COLUMN_AFTER] = i;
            } else {
                if (absolute_float(x + WATER_TILE_SIZE) < 0.1f) {
                    if (absolute_float(y - WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_ROW_BEFORE] = i;
                    if (absolute_float(y + WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_AFTER] = i;
                } else if (absolute_float(x - WATER_TILE_SIZE) < 0.1f) {
                    if (absolute_float(y - WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_BEFORE] = i;
                    if (absolute_float(y + WATER_TILE_SIZE) < 0.1f)
                        self->neighbor[POOL_CORNER_COLUMN_BEFORE] = i;
                }
            }
        }
    }
}

/* ---- The doors of the sewers ---- */

#define TRESPASSER_PAD_IS_OPEN 4 /* Moby.state of the pad once the hero has solved it */

/* Vars of one half of a sliding door */
struct SewerDoorVars {
    f32 opened; /* 0x00 how far it is open */
    f32 speed; /* 0x04 per frame */
    s32 lock; /* 0x08 the trespasser pad (or floor button) that opens it */
    f32 scale; /* 0x0C of the class's size */
    f32 width; /* 0x10 how far it opens */
    s32 number; /* 0x14 0 to 2: for gSpecialItems[POKITARU_SEWER_DOOR + number] */
};

enum SewerDoorState { SEWER_DOOR_STARTS = 0, SEWER_DOOR_SHUT = 1, SEWER_DOOR_OPENS = 2 };

/* KEPT: the byte of gSpecialItems as a field after the number of the door, for the same code. */
typedef struct SewerDoorProgress {
    char pad[POKITARU_SEWER_DOOR];
    char is_open;
} SewerDoorProgress;

/* A sliding door of the sewers. The level places one half; it makes the other one, upside down, so that the two move
   apart. */
void sewer_door_update(unsigned char *m) {
    struct Moby *moby = (struct Moby *)m;
    struct SewerDoorVars *vars = (struct SewerDoorVars *)moby->pvars;
    float step[4] __attribute__((aligned(16)));
    struct Moby *other;
    struct Moby *lock;
    struct SewerDoorVars *other_vars;
    struct MobyClass *class;
    switch (moby->state) {
        case SEWER_DOOR_STARTS:
            moby->pos.z = moby->pos.z + vars->scale * 1.9f;
            other = (struct Moby *)CreateMoby(MOBY_CLASS_SEWER_DOOR);
            other->visible = 1;
            other->draw_dist = 64;
            other->light = moby->light;
            other->flags = moby->flags;
            qcopy(&other->pos, &moby->pos);
            qcopy(&other->rot, &moby->rot);
            other->rot.x = FastAddRots(other->rot.x, DEG(180));
            moby_build_matrix(other);
            other_vars = (struct SewerDoorVars *)other->pvars;
            other_vars->lock = vars->lock;
            other_vars->width = vars->width;
            other_vars->number = vars->number;
            class = moby->pclass;
            moby->scale = class->scale * vars->scale;
            other->scale = class->scale * vars->scale;
            other->state = SEWER_DOOR_SHUT;
            moby->state = SEWER_DOOR_SHUT;
            break;
        case SEWER_DOOR_SHUT:
            lock = POKITARU_MOBY(vars->lock);
            if (lock->oclass == MOBY_CLASS_TRESPASSER_PAD && lock->state == TRESPASSER_PAD_IS_OPEN) {
                goto open;
            }
            if (lock->oclass == MOBY_CLASS_FLOOR_BUTTON && lock->command != 0) {
            open:
                moby->state = SEWER_DOOR_OPENS;
                ((SewerDoorProgress *)(vars->number + (int)(gSpecialItems)))->is_open = 1;
                Moby_PlaySound(0, 0, moby);
            }
            break;
        case SEWER_DOOR_OPENS:
            ApproachWithVelocity(&vars->opened, vars->width, &vars->speed, g_frame_time_sq, g_frame_time_sq,
                                 g_frame_time + g_frame_time);
            vec_scale_to_length(step, &moby->rot_row1, -vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, step);
            break;
    }
}

/* ---- Tilting platforms ---- */

/* Vars of a platform (MOBY_CLASS_SEESAW_PLATFORM) */
typedef struct SeesawVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    f32 spin; /* 0x60 how much it tilts in this frame */
} SeesawVars;

extern float seesaw_hero_offset_scale SDATA(seesaw_hero_offset_scale); /* 0.125: weight for each unit off the axis */
extern float seesaw_spring_factor SDATA(seesaw_spring_factor); /* -2 / pi */
extern float seesaw_damping_factor SDATA(seesaw_damping_factor); /* -100 */
extern float seesaw_min_push_rate_deg SDATA(seesaw_min_push_rate_deg); /* 5: all of these per second twice */
extern float seesaw_push_rate_deg SDATA(seesaw_push_rate_deg); /* 90 */
extern float seesaw_spring_rate_deg SDATA(seesaw_spring_rate_deg); /* 10 */
extern float seesaw_damping_rate_deg SDATA(seesaw_damping_rate_deg); /* 10 */
extern float seesaw_slip_angle_deg SDATA(seesaw_slip_angle_deg); /* 40 */

/* A platform in the sewers that tilts to the side where the hero stands, faster the farther out, and swings back when
   they leave. The hero slides off when it is steeper than 40 degrees.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l11/gameplay/vendor/0030c788.c, FUN_L11_0030eb90. */
void seesaw_platform_update(struct Moby *m) {
    Vec4f moved;
    Vec4f old_rot;
    float matrix[16] __attribute__((aligned(16)));
    Vec4f hero_offset;
    SeesawVars *vars = (SeesawVars *)m->pvars;
    float spin;
    float change;
    float weight;

    FastVecScale(&moved, &m->pos, -1.0f);
    qcopy(&old_rot, &m->rot);
    vars->ride.flags = MOBY_RIDE_LEDGE;
    spin = vars->spin;
    /* KEPT: two updates, not one sum, for the same code. */
    vars->spin = spin + seesaw_spring_rate_deg * DEG_TO_RAD * g_frame_time_sq * (seesaw_spring_factor * m->rot.y);
    vars->spin = vars->spin + seesaw_damping_rate_deg * DEG_TO_RAD * g_frame_time_sq * (seesaw_damping_factor * spin);
    if (g_hero.ground_moby == m && g_hero.air_frames.s == 0) {
        FastVecSub(&hero_offset, &g_hero.motion.pos, &m->pos);
        matrix_from_basis_rows(matrix, &m->rot_row0);
        transform_vector(&hero_offset, &hero_offset, matrix);
        weight = seesaw_hero_offset_scale * hero_offset.x;
        change = seesaw_push_rate_deg * DEG_TO_RAD * g_frame_time_sq * weight;
        /* Twice as much while it is still on the other side, and turning there. */
        if (vars->spin * change < 0.0f && m->rot.y * change < 0.0f) {
            change += change;
        }
        if (change < 0.0f) {
            change -= seesaw_min_push_rate_deg * DEG_TO_RAD * g_frame_time_sq;
        } else {
            change += seesaw_min_push_rate_deg * DEG_TO_RAD * g_frame_time_sq;
        }
        vars->spin = vars->spin + change;
        if (absolute_float(m->rot.y) > seesaw_slip_angle_deg * DEG_TO_RAD &&
            (u32)g_hero.state.control_mode <= HERO_MODE_RUN) {
            l11_HeroEnterMoveState(HERO_STATE_FALL, 1);
        }
    }
    m->rot.y = FastAddRots(m->rot.y, vars->spin);
    FastVecAdd(&moved, &moved, &m->pos);
    get_moby_ride_from_poses(&vars->ride, &moved, &old_rot, &m->rot);
}

/* ---- The curved gate ---- */

/* Vars of the gate, next to the O2 Mask */
typedef struct CurvedGateVars {
    s32 lock; /* 0x00 the thruster pack lock that opens it */
    f32 turn_velocity; /* 0x04 */
    f32 shut_yaw; /* 0x08 */
} CurvedGateVars;

enum CurvedGateState { CURVED_GATE_STARTS = 0, CURVED_GATE_SHUT = 1, CURVED_GATE_OPENS = 2, CURVED_GATE_OPEN = 3 };

#define CURVED_GATE_ANGLE DEG(60) /* how far it turns */

extern unsigned char special_item_pokitaru_curved_gate_open NOT_SDA; /* gSpecialItems[POKITARU_CURVED_GATE_IS_OPEN] */
extern int pokitaru_frame_count SDATA(pokitaru_frame_count);

/* The gate turns aside when its lock is pressed. When that is so in the first frames of the level, it was opened on an
   earlier visit and stands open at once. */
void curved_gate_update(char *m) {
    struct Moby *moby = (struct Moby *)m;
    CurvedGateVars *vars = (CurvedGateVars *)moby->pvars;
    int state = moby->state;
    switch (state) {
        case CURVED_GATE_STARTS:
            moby->update_dist = 255;
            moby->state = CURVED_GATE_SHUT;
            vars->shut_yaw = moby->rot.z;
            break;
        case CURVED_GATE_SHUT:
            if (is_pack_lock_pressed(&pokitaru_mobys[vars->lock])) {
                if (pokitaru_frame_count > 10) {
                    special_item_pokitaru_curved_gate_open = state; /* 1 */
                    moby->state = CURVED_GATE_OPENS;
                    Moby_PlaySound(0, 0, moby);
                } else {
                    moby->state = CURVED_GATE_OPEN;
                    moby->rot.z = FastAddRots(vars->shut_yaw, CURVED_GATE_ANGLE);
                }
            }
            break;
        case CURVED_GATE_OPENS: {
            float open_yaw = FastAddRots(vars->shut_yaw, CURVED_GATE_ANGLE);
            if (SteerAngleWithVelocity(&moby->rot.z, open_yaw, &vars->turn_velocity, g_frame_time_sq * DEG(20),
                                       g_frame_time_sq * DEG(20), g_frame_time * DEG(45)) == 0.0f)
                moby->state = CURVED_GATE_OPEN;
            break;
        }
    }
}

/* ---- Crates for the jet ---- */

/* The ships of the Blarg leave them behind (FlyingCraftUpdate in ship_flight_and_oil_tanker.c). A crate hangs on a
   parachute, which the player can shoot away. */
/* Vars of a crate */
typedef struct ShipCrateVars {
    Vec4f hang_point; /* 0x00 where the ropes of the parachute meet (its joint 0) */
    Vec4f velocity; /* 0x10 per frame */
    Vec4f hang_offset; /* 0x20 from there to the crate */
    f32 swing_angle; /* 0x30 */
    struct Moby *parachute; /* 0x34 */
} ShipCrateVars;

enum ShipCrateState {
    CRATE_STARTS = 0,
    CRATE_BRAKES = 1, /* while the parachute opens */
    CRATE_HANGS = 2,
    CRATE_FALLS = 3, /* the parachute is lost */
    CRATE_IS_TAKEN = 4,
    CRATE_GOES = 5
};

/* Vars of a parachute */
struct ParachuteVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    struct Moby *crate; /* 0x70 */
};

enum ParachuteState {
    PARACHUTE_STARTS = 0,
    PARACHUTE_OPENS = 1,
    PARACHUTE_IS_OPEN = 2,
    PARACHUTE_FOLDS = 3, /* it was shot */
    PARACHUTE_GOES = 4
};

enum ParachuteAnim { PARACHUTE_ANIM_OPEN = 1, PARACHUTE_ANIM_CLOSED = 2, PARACHUTE_ANIM_HIT = 4 };

#define IS_THERE(moby) \
    ((moby) != 0 && (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED) /* not being deleted */
#define IS_FIGHTER_JET(moby)                                                                    \
    ((moby)->oclass == MOBY_CLASS_JET_FIGHTER || (moby)->oclass == MOBY_CLASS_FIGHTER_JET_69 || \
     (moby)->oclass == MOBY_CLASS_FIGHTER_JET_1379)

/* Makes a crate with a velocity. It leans by 45 degrees to any side. */
char *spawn_ship_crate(void *position, void *velocity, int id) {
    Moby *moby = CreateMoby(id);
    if (moby != 0) {
        ShipCrateVars *vars;
        float yaw;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = CRATE_STARTS;
        moby->command = 0;
        vars = (ShipCrateVars *)moby->pvars;
        qcopy(&moby->pos, position);
        qcopy(&vars->velocity, velocity);
        yaw = random_angle_radians();
        *(int *)&moby->rot.x = 0;
        moby->rot.z = yaw;
        moby->rot.y = DEG(45);
        moby_build_matrix(moby);
        copy_hero_light(moby);
    }
    return moby;
}

extern struct Moby *spawn_ship_pickup_child(struct Moby *);

/* Puts the parachute (a new one, when there is none) over its crate, and works out how the crate hangs on it. Returns
   0 when the parachute is gone: then hang_point is the place of the crate. */
int sync_ship_pickup_child_pose(struct Moby *crate, ShipCrateVars *vars) {
    struct Moby *parachute;
    if (!vars->parachute) {
        vars->parachute = spawn_ship_pickup_child(crate);
        if (!vars->parachute)
            goto missing;
    }
    parachute = vars->parachute;
    if (parachute->state == MOBY_FREE)
        goto missing;
    if (parachute->state == MOBY_DELETED)
        goto missing;
    qcopy(&parachute->pos, &crate->pos);
    qcopy(&parachute->rot, &crate->rot);
    moby_build_matrix(parachute);
    moby_point_position(vars->parachute, 0, &vars->hang_point);
    FastVecSub(&vars->hang_offset, &vars->parachute->pos, &vars->hang_point);
    return 1;
missing:
    qcopy(&vars->hang_point, &crate->pos);
    qzero(&vars->hang_offset);
    return 0;
}

extern struct Moby *pokitaru_coll_hit_moby NOT_SDA;

/* A crate with missiles or health for the jet. It hangs in the air on its parachute, pulled to the jet when that is
   near; without the parachute it falls. The jet takes it by coming within 4 of it; anything else it touches makes it
   explode. */
void ship_crate_update(struct Moby *crate) {
    struct Moby *ship = g_hero.ship_moby;
    ShipCrateVars *vars = (ShipCrateVars *)crate->pvars;
    float distance = 100000.0f;
    float middle_distance = distance; /* to the middle between crate and parachute, seen from above */
    int hits_jet = 0;
    Vec4f v;

    moby_point_position(crate, 0, &v);
    if (coll_sphere(&v, 0.55f, 0, crate)) {
        struct Moby *other = pokitaru_coll_hit_moby;
        if (other != 0 && IS_FIGHTER_JET(other)) {
            hits_jet = 1;
        } else {
            spawn_explosion(crate, &vars->velocity, &v, 0.0f, 0.0f, 3, 2, 5, 0.0f, 0.0f, 9.0f, 1.0f, -1, 0.0f, 0, 1, -1,
                            0);
            crate->state = CRATE_GOES;
        }
    }
    if (crate->state < CRATE_IS_TAKEN) {
        if (g_hero.state.current == HERO_STATE_RIDE && IS_THERE(ship) && IS_FIGHTER_JET(ship)) {
            distance = fast_vec_dist(&ship->pos, &crate->pos);
            middle_distance = vec_distance_xy(&ship->pos, &crate->pos);
            FastVecAdd(&v, &crate->pos, &vars->hang_point);
            FastVecScale(&v, &v, 0.5f);
            /* BUG: only from above, so a jet far over or under the crate takes it too. */
            middle_distance = vec_distance_xy(&ship->pos, &v);
        }
        if (hits_jet || distance < 4.0f || middle_distance < 4.0f) {
            crate->collision = 0;
            if (vars->parachute != 0) {
                vars->parachute->collision = 0;
            }
            switch (crate->oclass) {
                case MOBY_CLASS_SHIP_CRATE_MISSILES:
                    g_hero.ship_ammo += 5;
                    if (IS_THERE(g_hero.ship_moby)) {
                        Moby_PlaySound(4, 0, g_hero.ship_moby);
                    }
                    if (g_hero.ship_ammo_max < g_hero.ship_ammo) {
                        g_hero.ship_ammo = g_hero.ship_ammo_max;
                    }
                    crate->state = CRATE_IS_TAKEN;
                    break;
                case MOBY_CLASS_SHIP_CRATE_HEALTH:
                    g_hero.ship_hp += g_hero.ship_hp_max * 0.25f;
                    if (IS_THERE(g_hero.ship_moby)) {
                        Moby_PlaySound(5, 0, g_hero.ship_moby);
                    }
                    if (g_hero.ship_hp_max < g_hero.ship_hp) {
                        g_hero.ship_hp = g_hero.ship_hp_max;
                    }
                    crate->state = CRATE_IS_TAKEN;
                    break;
                default:
                    crate->state = CRATE_IS_TAKEN;
                    break;
            }
        }
    }
    switch (crate->state) {
        case CRATE_STARTS:
            vars->parachute = 0;
            sync_ship_pickup_child_pose(crate, vars);
            vars->swing_angle = 0.0f;
            crate->state = CRATE_BRAKES;
            break;
        case CRATE_BRAKES:
            FastVecScale(&vars->velocity, &vars->velocity, 0.9f);
            vars->velocity.z -= g_frame_time_sq * 9.8f;
            FastVecAdd(&vars->hang_point, &vars->hang_point, &vars->velocity);
            FastVecAdd(&crate->pos, &vars->hang_point, &vars->hang_offset);
            if (sync_ship_pickup_child_pose(crate, vars)) {
                if (vars->parachute->seq == PARACHUTE_ANIM_OPEN) {
                    FastVecScale(&vars->velocity, &vars->velocity, 0.8f);
                    crate->state = CRATE_HANGS;
                }
            }
            break;
        case CRATE_HANGS: {
            float pull = 0.8f;
            crate->rot.z = FastAddRots(crate->rot.z, g_frame_time * DEG(2));
            vars->swing_angle = FastAddRots(vars->swing_angle, g_frame_time * DEG(90));
            crate->rot.y = FastCos(vars->swing_angle) * DEG(45);
            FastVecScale(&vars->velocity, &vars->velocity, pull);
            vars->velocity.z -= g_frame_time_sq * 9.8f;
            if (distance < 40.0f && crate->visible != 0) {
                pull = pull / square_root(distance);
                FastVecSub(&v, &ship->pos, &crate->pos);
                vec_scale_to_length(&v, &v, pull);
                FastVecAdd(&vars->velocity, &vars->velocity, &v);
            }
            FastVecAdd(&vars->hang_point, &vars->hang_point, &vars->velocity);
            FastVecAdd(&crate->pos, &vars->hang_point, &vars->hang_offset);
            if (sync_ship_pickup_child_pose(crate, vars)) {
                /* Changes nothing: CRATE_HANGS is 2 as well. The parachute itself sets CRATE_FALLS when it is shot. */
                if (vars->parachute->state == PARACHUTE_IS_OPEN) {
                    crate->state = vars->parachute->state;
                }
            }
            break;
        }
        case CRATE_FALLS:
            vars->velocity.z -= g_frame_time_sq * 9.8f;
            FastVecAdd(&crate->pos, &crate->pos, &vars->velocity);
            break;
        case CRATE_IS_TAKEN:
            crate->state = CRATE_GOES;
            break;
        case CRATE_GOES:
            DeleteMoby(crate);
            return;
    }
    if (crate->pos.z < 20.0f) {
        DeleteMoby(crate);
        return;
    }
    /* It stays inside of the level. */
    if (crate->pos.x < 20.0f) {
        crate->pos.x = 20.0f;
    }
    if (1003.0f < crate->pos.x) {
        crate->pos.x = 1003.0f;
    }
    if (crate->pos.y < 20.0f) {
        crate->pos.y = 20.0f;
    }
    if (1003.0f < crate->pos.y) {
        crate->pos.y = 1003.0f;
    }
    if (crate->pos.z < 20.0f) {
        crate->pos.z = 20.0f;
    }
    if (1003.0f < crate->pos.z) {
        crate->pos.z = 1003.0f;
    }
    add_ground_shadow(crate, 0.5f);
}

/* Makes the closed parachute of a crate. */
struct Moby *spawn_ship_pickup_child(struct Moby *crate) {
    Moby *moby = CreateMoby(MOBY_CLASS_SHIP_CRATE_PARACHUTE);
    if (moby != 0) {
        struct ParachuteVars *vars;
        vars = (struct ParachuteVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = PARACHUTE_STARTS;
        moby->command = 0;
        qcopy(&moby->pos, &crate->pos);
        qcopy(&moby->rot, &crate->rot);
        vars->crate = crate;
        if (moby->next_seq != PARACHUTE_ANIM_CLOSED) {
            MobyBlendAnimation(moby, PARACHUTE_ANIM_CLOSED, 13, 0);
        }
        moby_build_matrix(moby);
        copy_hero_light(moby);
    }
    return moby;
}

extern char parachute_hit_fmt[];

/* Hits on a parachute: it flashes, and one that takes the last of its health folds it and lets the crate fall. `vars`
   is its ParachuteVars, `health` its info.health.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l11/gameplay/vendor/0030c788.c, FUN_L11_0030fe50. */
void handle_owner_linked_moby_hits(struct Moby *m, unsigned char *vars, float *health) {
    int result;
    struct HitMessage *hit;
    if (m->state != PARACHUTE_GOES) {
        hit = (struct HitMessage *)MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
        if (hit != 0) {
            STUB_printf(parachute_hit_fmt, m->oclass, float_to_double(hit->damage));
        }
        switch (ComputeHitResponse(m, hit, health, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET)) {
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                *health = 0.0f;
                break;
            case HIT_NOTHING:
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_IGNORED:
                break;
        }
        if (result >= HIT_RESULT_HIT) {
            if (*health <= hit->damage) {
                struct Moby *crate;
                *health = 0.0f;
                m->flags &= ~MOBY_IS_TARGET;
                ((struct ParachuteVars *)vars)->fade.color[0] = 120;
                StartColorFade(m, &((struct ParachuteVars *)vars)->fade);
                if (m->next_seq != PARACHUTE_ANIM_CLOSED) {
                    MobyBlendAnimation(m, PARACHUTE_ANIM_CLOSED, 0, 3);
                }
                crate = ((struct ParachuteVars *)vars)->crate;
                if (IS_THERE(crate)) {
                    crate->state = CRATE_FALLS;
                }
                m->state = PARACHUTE_FOLDS;
            } else {
                *health -= hit->damage;
                ((struct ParachuteVars *)vars)->fade.color[0] = 250;
                ((struct ParachuteVars *)vars)->info.hurt_timer = scale_ticks(60);
                StartColorFade(m, &((struct ParachuteVars *)vars)->fade);
                if (m->next_seq != PARACHUTE_ANIM_HIT) {
                    MobyBlendAnimation(m, PARACHUTE_ANIM_HIT, 0, 3);
                }
            }
        }
        m->hit_slot = MOBY_NO_HIT;
    }
    StepColorFade(m, &((struct ParachuteVars *)vars)->fade);
}

/* A parachute: opens, takes hits, and fades out when it was shot. It goes with its crate. The crate moves it. */
void ship_crate_parachute_update(Moby *moby) {
    char *vars = ((char *)moby->pvars);
    char *info = (char *)&((struct ParachuteVars *)vars)->info;
    struct Moby *crate = ((struct ParachuteVars *)vars)->crate;
    if (crate == 0 || crate->state == MOBY_FREE || crate->state == MOBY_DELETED) {
        if (moby->state < PARACHUTE_FOLDS) {
            moby->state = PARACHUTE_GOES;
        }
    }
    switch (moby->state) {
        case PARACHUTE_STARTS:
            if (moby->next_seq != PARACHUTE_ANIM_OPEN) {
                MobyBlendAnimation(moby, PARACHUTE_ANIM_OPEN, 0, 15);
            }
            moby->state = PARACHUTE_OPENS;
            break;
        case PARACHUTE_OPENS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->hit_slot = MOBY_NO_HIT;
                moby->state = PARACHUTE_IS_OPEN;
            }
            break;
        case PARACHUTE_IS_OPEN:
            handle_owner_linked_moby_hits(moby, vars, info);
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != PARACHUTE_ANIM_OPEN) {
                MobyBlendAnimation(moby, PARACHUTE_ANIM_OPEN, 0, 10);
            }
            break;
        case PARACHUTE_FOLDS:
            if (moby->alpha != 0) {
                moby->alpha--;
            }
            if (get_moby_anim_frame(moby) > 13.5f) {
                moby->state = PARACHUTE_GOES;
            }
            break;
        case PARACHUTE_GOES:
            DeleteMoby(moby);
            break;
    }
}

extern void handle_psytcopus_hits(Moby *moby);

/* ---- Psytcopus ---- */

/* Vars of a Psytcopus (MOBY_CLASS_PSYTCOPUS) */
typedef struct PsytcopusVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    TargetLock lock; /* 0x0D0 */
    u8 pad_120[16];
    s32 follows_path; /* 0x130 0 in all of the level (measured) */
    s32 path; /* 0x134 then this one, in pokitaru_paths */
    s32 unk_138; /* 0x138 a path too (measured); not read here */
    s32 area_path; /* 0x13C it does not aim at what is outside, and dies when a hit throws it out */
    f32 range; /* 0x140 */
    u8 pad_144[8];
    f32 turn_velocity; /* 0x14C */
    u8 pad_150[8];
    s32 hit_timer; /* 0x158 counts down after a hit; nothing here reads it */
    u8 pad_15C[4];
    struct Moby *sphere; /* 0x160 the energy sphere in its hands, 0 none */
    u8 pad_164[124];
    Manip head; /* 0x1E0 for the cheat with big heads */
} PsytcopusVars;

enum PsytcopusState {
    PSYTCOPUS_STARTS = 0,
    PSYTCOPUS_ON_PATH = 1, /* only stands */
    PSYTCOPUS_STATE_2 = 2, /* the same; nothing starts it */
    PSYTCOPUS_WATCHES = 3, /* turns to the hero */
    PSYTCOPUS_MAKES_SPHERE = 4,
    PSYTCOPUS_THROWS = 5,
    PSYTCOPUS_RESTS = 6,
    PSYTCOPUS_IS_HIT = 7,
    PSYTCOPUS_DIES = 8
};

enum PsytcopusAnim {
    PSYTCOPUS_ANIM_STAND = 0,
    PSYTCOPUS_ANIM_MAKE_SPHERE = 2,
    PSYTCOPUS_ANIM_THROW = 3,
    PSYTCOPUS_ANIM_REST = 4,
    PSYTCOPUS_ANIM_HIT = 5,
    PSYTCOPUS_ANIM_DIE = 6
};

/* What step_moby_motion returns: it lies on the ground again, or fell out of the level. */
#define KNOCK_OVER (KNOCK_ANIM_ENDED | KNOCK_HIT_GROUND)

extern float psytcopus_sphere_offset_forward SDATA(psytcopus_sphere_offset_forward); /* 2: to its sphere */
extern float psytcopus_sphere_offset_up SDATA(psytcopus_sphere_offset_up); /* 1 */

/* A Psytcopus: stands at its place, turns to the target, and throws an energy sphere at it while it is within 24 and
   on its piece of land. */
void psytcopus_update(Moby *moby) {
    PsytcopusVars *vars = (PsytcopusVars *)moby->pvars;
    Moby *target;
    float v[4];
    int moved;

    handle_psytcopus_hits(moby);
    target = vars->lock.moby;
    apply_big_head_cheat((void *)moby, 0, &vars->head, 2.5f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, pokitaru_camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    switch (moby->state) {
        case PSYTCOPUS_STARTS:
            vars->info.max_health = 3;
            vars->info.health = 3.0f;
            vars->info.weight = 2;
            vars->info.radius = 6;
            vars->info.look_range = truncate_float_to_s32(8.0f);
            vars->info.look_height = truncate_float_to_s32(8.0f);
            moby->state = PSYTCOPUS_WATCHES;
            if (moby->next_seq != PSYTCOPUS_ANIM_STAND) {
                MobyBlendAnimation(moby, PSYTCOPUS_ANIM_STAND, 0, scale_ticks(10));
            }
            if (vars->follows_path != 0) {
                moby->state = PSYTCOPUS_ON_PATH;
                qcopy(&moby->pos, pokitaru_paths[vars->path]->points);
                break;
            }
            moby->state = PSYTCOPUS_WATCHES;
            if (moby->next_seq != PSYTCOPUS_ANIM_STAND) {
                MobyBlendAnimation(moby, PSYTCOPUS_ANIM_STAND, 0, scale_ticks(10));
            }
            break;
        case PSYTCOPUS_ON_PATH:
        case PSYTCOPUS_STATE_2:
            break;
        case PSYTCOPUS_WATCHES:
            SteerAngleWithVelocity(
                &moby->rot.z, fast_atan2(g_hero.moby->pos.x - moby->pos.x, g_hero.moby->pos.y - moby->pos.y),
                &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
            if (vars->lock.result == LOCK_NONE)
                break;
            moby->state = PSYTCOPUS_MAKES_SPHERE;
            if (moby->next_seq != PSYTCOPUS_ANIM_MAKE_SPHERE) {
                MobyBlendAnimation(moby, PSYTCOPUS_ANIM_MAKE_SPHERE, 0, scale_ticks(10));
            }
            break;
        case PSYTCOPUS_MAKES_SPHERE:
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(360));
            if (moby_anim_passes_frame(moby, 15.0f)) {
                vec_scale_to_length(v, &moby->rot_row0, psytcopus_sphere_offset_forward);
                FastVecAdd(v, v, &moby->pos);
                v[2] = v[2] + psytcopus_sphere_offset_up;
                vars->sphere = spawn_energy_sphere(moby, v, 5);
                break;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = PSYTCOPUS_THROWS;
                if (moby->next_seq != PSYTCOPUS_ANIM_THROW) {
                    MobyBlendAnimation(moby, PSYTCOPUS_ANIM_THROW, 0, scale_ticks(10));
                }
            }
            break;
        case PSYTCOPUS_THROWS:
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(360));
            /* straight ahead, 30 per second */
            if (vars->sphere != 0 && moby_anim_passes_frame(moby, 33.0f)) {
                vec_scale_to_length(v, &moby->rot_row0, g_frame_time * 30.0f);
                throw_energy_sphere(vars->sphere, v);
                vars->sphere = 0;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = PSYTCOPUS_RESTS;
                if (moby->next_seq != PSYTCOPUS_ANIM_REST) {
                    MobyBlendAnimation(moby, PSYTCOPUS_ANIM_REST, 0, scale_ticks(10));
                }
            }
            break;
        case PSYTCOPUS_RESTS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = PSYTCOPUS_WATCHES;
                if (moby->next_seq != PSYTCOPUS_ANIM_STAND) {
                    MobyBlendAnimation(moby, PSYTCOPUS_ANIM_STAND, 0, scale_ticks(10));
                }
            }
            break;
        case PSYTCOPUS_IS_HIT:
            moved = step_moby_motion(moby, &vars->knock);
            if (moved & KNOCK_OVER) {
                LevelPath *area = pokitaru_paths[vars->area_path];
                if (point_in_path_xy(&moby->pos, area->points, area->count)) {
                    moby->state = PSYTCOPUS_WATCHES;
                    if (moby->next_seq != PSYTCOPUS_ANIM_STAND) {
                        MobyBlendAnimation(moby, PSYTCOPUS_ANIM_STAND, 0, scale_ticks(10));
                    }
                    break;
                }
                moved = KNOCK_LOST;
            }
            if (moved & (KNOCK_LOST | KNOCK_NEVER)) {
                SetDeathBits(moby, 0, -1);
                spawn_small_gold_explosion(moby, &moby->pos, -1, 0.5f, 10.0f);
                DeleteMoby(moby);
            }
            break;
        case PSYTCOPUS_DIES:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_LOST | KNOCK_NEVER | KNOCK_ANIM_ENDED)) {
                spawn_small_gold_explosion(moby, &moby->pos, -1, 1.0f, 10.0f);
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
            }
            break;
    }
}

extern float psytcopus_scale_factor SDATA(psytcopus_scale_factor); /* 2 */
extern float psytcopus_knockback_base_gravity_gp SDATA(psytcopus_knockback_base_gravity_gp); /* 20 */
extern float psytcopus_hurt_knockback_base_vertical_speed_gp SDATA(psytcopus_hurt_knockback_base_vertical_speed_gp);
extern float psytcopus_hurt_knockback_base_horizontal_speed_gp SDATA(psytcopus_hurt_knockback_base_horizontal_speed_gp);
extern float psytcopus_death_knockback_base_vertical_speed_gp SDATA(psytcopus_death_knockback_base_vertical_speed_gp);
extern float psytcopus_death_knockback_base_horizontal_speed_gp
    SDATA(psytcopus_death_knockback_base_horizontal_speed_gp);

/* One of the small functions that count as this one (weapon_hud_and_counters.c): it only calls DeleteMoby. */
/* The level has several functions that only call another one, all with one symbol. The one that this file calls is
   for DeleteMoby. */
#define delete_level_moby call_through_wrapper
extern void delete_level_moby(struct Moby *);

/* The part of each frame that is the same in all states of a Psytcopus: keeps the energy sphere in its hands, takes
   hits (it is thrown back, or dies), and looks for the hero or a decoy. */
void handle_psytcopus_hits(Moby *moby) {
    PsytcopusVars *vars = (PsytcopusVars *)moby->pvars;
    Vec4 v;
    int result;
    float damage;
    float hit_yaw;
    float death_yaw;
    HitMessage *hit;
    int response;

    fast_dec_timer(&vars->hit_timer);
    moby->scale = moby->pclass->scale * psytcopus_scale_factor;
    if (vars->sphere != 0) {
        vec_scale_to_length(&v, &moby->rot_row0, psytcopus_sphere_offset_forward);
        FastVecAdd(&v, &v, &moby->pos);
        v.f[2] = v.f[2] + psytcopus_sphere_offset_up;
        hold_energy_sphere(vars->sphere, &v);
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != PSYTCOPUS_DIES) {
        vars->info.health = vars->info.health - damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        vars->knock.radius = truncate_float_to_s32(512.0f);
        vars->knock.height = 0.5f;
        vars->knock.gravity = psytcopus_knockback_base_gravity_gp * g_frame_time_sq;
        vars->knock.drag = 0.0005f;
        vars->knock.flags = 8 | 1; /* what they do is not known */
        vars->knock.unk_3D = 0;
        switch (response) {
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->fade.color[0] = 250;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                vars->knock.top_anim_time = 3.0f;
                vars->knock.speed = psytcopus_hurt_knockback_base_horizontal_speed_gp * g_frame_time;
                vars->knock.rise_speed = psytcopus_hurt_knockback_base_vertical_speed_gp * g_frame_time;
                vars->knock.land_anim_time = 6.0f;
                hit_yaw =
                    fast_atan2(moby->pos.x - ((Moby *)hit->source)->pos.x, moby->pos.y - ((Moby *)hit->source)->pos.y);
                v.q = hit->push.q;
                split_hit_push(&v, &hit_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, hit_yaw, PSYTCOPUS_ANIM_HIT, 1, 0);
                moby->state = PSYTCOPUS_IS_HIT;
                vars->fade.color[0] = 120;
                if (vars->sphere != 0) {
                    delete_level_moby(vars->sphere);
                    vars->sphere = 0;
                }
                vars->hit_timer = vars->hit_timer + scale_ticks(60);
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                moby->flags = moby->flags & ~MOBY_IS_TARGET;
                vars->knock.gravity = psytcopus_knockback_base_gravity_gp * g_frame_time_sq;
                vars->knock.speed = psytcopus_death_knockback_base_horizontal_speed_gp * g_frame_time;
                vars->knock.rise_speed = psytcopus_death_knockback_base_vertical_speed_gp * g_frame_time;
                vars->knock.top_anim_time = 4.0f;
                vars->knock.land_anim_time = 10.0f;
                death_yaw =
                    fast_atan2(moby->pos.x - ((Moby *)hit->source)->pos.x, moby->pos.y - ((Moby *)hit->source)->pos.y);
                v.q = hit->push.q;
                split_hit_push(&v, &death_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, death_yaw, PSYTCOPUS_ANIM_DIE, 1, 0);
                moby->state = PSYTCOPUS_DIES;
                vars->fade.color[0] = 240;
                if (vars->sphere != 0) {
                    delete_level_moby(vars->sphere);
                    vars->sphere = 0;
                }
                SetDeathBits(moby, 0, -1);
                break;
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
        }
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
    vars->range = 24.0f;
    if (FindNearestEligibleMoby(24.0f, moby, &vars->lock, 0, 0, pokitaru_paths[vars->area_path]->points,
                                pokitaru_paths[vars->area_path]->count) != LOCK_NONE) {
        if (vars->range < vec_distance_xy(&moby->pos, &vars->lock.pos) ||
            3.0f < absolute_float(moby->pos.z - vars->lock.pos.f[2])) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
}
