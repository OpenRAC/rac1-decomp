/*
 * Blarg Station (level 6), the first file after the vendor. Starts at 0x002B5990 (was vendor_002B5990.c).
 *
 * The things that open and close the way through the level, and its two big enemies: the hangar door, the vents that
 * blow toxic gas, the iris doors, the split doors, the extending bridge, the force fields with their energy sphere
 * holders, the lift outside, the alien snappers and the Alien Queen with the bridges to her arena. The functions that
 * work on a whole group of mobys are called by fred_and_commando.c, mostly by its escape countdown.
 *
 * Between them lies code that several levels share, in files of overlays/shared. Times in seconds are for 60 frames a
 * second. More in docs/game/blarg_station.md and docs/game/blarg_alien_queen.md.
 *
 * KEPT marks code that is odd on purpose: written another way it does not compile to the bytes of the game.
 * Moby.command means something else for each object: whether an iris door waits for orders, whether the sphere of an
 * energy sphere holder is gone, the sound of the extending bridge, the phase of a jammed split door, and the state that
 * the Alien Queen goes to after a bite or a roar.
 *
 * In this file, in order:
 *   Hangar door: hangar_door_update
 *   Bridge panels at the arena of the Alien Queen: bridge_panel_update
 *   Groups of frogs: frog_drop_at
 *   Toxic gas vent: toxic_gas_vent_update
 *   Iris doors: iris_door_open
 *   Extending bridge: drawbridge_update
 *   Force field: beam_barrier_update
 *   Alien snapper: alien_snapper_update
 *   Alien Queen: alien_queen_update
 *   Split door: split_door_update
 *   Lift: CallableLiftUpdate
 *   Mesh outside: dual_texture_mesh_update
 */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/hero_state.h"
#include "enums/hud_icon.h"
#include "enums/item_id.h"
#include "enums/moby_class.h"
#include "enums/text_id.h"
#include "pvars/blarg.h"
#include "structs/camera.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/gs_packet.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/hud.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/pad.h"
#include "structs/path.h"
#include "structs/records.h"
#include "structs/space_flight.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/vector.h"
#include "structs/voice.h"
#include "callees.h"
#include "include_asm.h"
#include "asm_functions/executable.h"
#include "asm_functions/level_06.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "data/level_06.h"
#include "game/audio/sound.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/render/draw.h"
#include "game/render/partupd.h"
#include "game/render/vuchain.h"
#include "game/system/memcard.h"
#include "game/ui/hud.h"
#include "overlays/l06_blarg/fred_and_commando.h"
#include "overlays/l06_blarg/hangar_door_and_gas_vents.h"
#include "overlays/l06_blarg/hero_idle_and_items.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_update_ground_material.h"
#include "overlays/shared/hero_update_ledge_grab.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/space_commando_and_door_lock.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "enums/help_record.h"

extern Hero g_hero;
extern Moby *blarg_mobys MACRO_ADDR;
extern LevelCuboid *blarg_cuboids MACRO_ADDR;
extern LevelPath *blarg_paths[];
extern float blarg_camera_pos[];
extern int blarg_game_mode MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float blarg_fade_level MACRO_ADDR; /* 0 the picture as it is, 1 black */
extern unsigned char gSpecialItems[];
extern unsigned char gHaveHeliPack[];
extern unsigned char gHaveMorphORay[];
extern unsigned char special_item_eudora_crank_2_done[];
extern unsigned char items_acquired_from_21[];
extern char voice_pool[];
extern MoveUsage help_records[];
extern int pad0_pressed;

extern int truncate_float_to_s32(float);

/*
 * KEPT: rows of the item tables through the symbol that retail addresses them with. item_available is 1 for what the
 * hero has now, items_acquired for what they ever got. gSpecialItems holds the progress in the level, see the docs
 * page.
 */
#define HAS_O2_MASK (gHaveHeliPack[ITEM_O2_MASK - ITEM_HELI_PACK] != 0)
#define HAS_HYDRODISPLACER (gHaveMorphORay[ITEM_HYDRODISPLACER - ITEM_MORPH_O_RAY] != 0)
#define GOT_GRINDBOOTS (items_acquired_from_21[8] != 0) /* items_acquired[ITEM_GRINDBOOTS] */
#define LIFT_REACHED_ITEM 32
#define LIFT_REACHED special_item_eudora_crank_2_done[LIFT_REACHED_ITEM - 31]
#define QUEEN_IS_DEAD special_item_eudora_crank_2_done[35 - 31]

/* saved_mission_state of a mission that is done. */
#define MISSION_STATE_DONE 255

/* Moby.group of a moby that is in no group. */
#define NO_GROUP 255

/*
 * An entry of a moby group is the number of a moby. The last entry of the group has bit 0x8000 too.
 * KEPT: the second form adds the address of the mobys to the offset, which some functions need.
 */
#define GROUP_MOBY(p) (&blarg_mobys[*(p) & 0x7FFF])
#define GROUP_MOBY_SUM(p) ((Moby *)((*(p) & 0x7FFF) * sizeof(Moby) + (int)blarg_mobys))

/*
 * Moby.state of the mobys of a group that moby_group_sleep hid. No update of the level has code for it. A snapper that
 * lies there and sleeps (SNAPPER_SLEEPS) is another thing.
 */
#define MOBY_STATE_ASLEEP 18

/* ---- Hangar door ---- */

/* The pvars of a leaf of the hangar door (MOBY_CLASS_HANGAR_DOOR_55). */
struct HangarDoorVars {
    s32 hinge_cuboid; /* 0x00: the leaf turns around it */
    f32 shut_yaw; /* 0x04 */
    f32 angle_velocity; /* 0x08 */
    f32 radius; /* 0x0C: how far the leaf is from the hinge */
    s32 moves; /* 0x10: set with the angles below, until the ship scene is over */
    f32 goal_angle; /* 0x14 */
    f32 angle; /* 0x18: 0 shut */
};

/* Moby.state of a leaf. */
enum { HANGAR_DOOR_SETUP = 0, HANGAR_DOOR_LEFT = 1, HANGAR_DOOR_RIGHT = 2 };

/* How far a leaf opens. */
#define HANGAR_DOOR_OPEN DEG(20)

extern int ship_substate[]; /* SpaceFlight.stage */

/*
 * One of the two leaves of the door that the hero's ship flies through. They stand open when the ship comes to land and
 * shut behind it, and they open when it flies away to another level.
 */
void hangar_door_update(Moby *moby) {
    struct HangarDoorVars *vars = (struct HangarDoorVars *)moby->pvars;
    float height;
    float direction;
    float y;
    LevelCuboid *hinge;

    if (blarg_game_mode == GAME_MODE_SPACE) {
        if (vars->moves == 0) {
            int flight;
            vars->moves = 0;
            flight = ship_substate[0];
            if (flight == SPACE_FLIGHT_LANDS) { /* the ship lands (prepare_level_entry_transition) */
                vars->moves = 1;
                vars->angle = HANGAR_DOOR_OPEN;
                vars->goal_angle = 0.0f;
            } else if (flight == SPACE_FLIGHT_LEAVES) {
                vars->moves = 1;
                vars->goal_angle = HANGAR_DOOR_OPEN;
                vars->angle = 0.0f;
            }
        }
    } else {
        vars->moves = 0;
    }
    if (vars->angle != vars->goal_angle) {
        SteerAngleWithVelocity(&vars->angle, vars->goal_angle, &vars->angle_velocity, g_frame_time_sq * DEG(90),
                               g_frame_time_sq * DEG(90), g_frame_time * DEG(90));
    }
    switch (moby->state) {
        case HANGAR_DOOR_SETUP:
            vars->radius = vec_distance_xy(&moby->pos, &blarg_cuboids[vars->hinge_cuboid].pos);
            vars->shut_yaw = moby->rot.z;
            /* Both leaves are the same model. One stands on its head. */
            if (moby->rot.y != 0.0f) {
                moby->state = HANGAR_DOOR_LEFT;
            } else {
                moby->state = HANGAR_DOOR_RIGHT;
            }
            break;
        case HANGAR_DOOR_LEFT:
            height = moby->pos.z;
            direction = FastAddRots(vars->angle, -1.5707950592041016f);
            moby->pos.x = FastCos(direction) * vars->radius;
            y = FastSin(direction) * vars->radius;
            hinge = blarg_cuboids;
            moby->pos.y = y;
            moby->pos.z = 0.0f;
            hinge += vars->hinge_cuboid;
            FastVecAdd(&moby->pos, &moby->pos, &hinge->pos);
            moby->pos.z = height;
            moby->rot.z = FastAddRots(vars->shut_yaw, vars->angle);
            break;
        case HANGAR_DOOR_RIGHT:
            height = moby->pos.z;
            direction = FastSubRots(-1.5707950592041016f, vars->angle);
            moby->pos.x = FastCos(direction) * vars->radius;
            y = FastSin(direction) * vars->radius;
            hinge = blarg_cuboids;
            moby->pos.y = y;
            moby->pos.z = 0.0f;
            hinge += vars->hinge_cuboid;
            FastVecAdd(&moby->pos, &moby->pos, &hinge->pos);
            moby->pos.z = height;
            moby->rot.z = FastSubRots(vars->shut_yaw, vars->angle);
            break;
    }
}

/* ---- Bridge panels at the arena of the Alien Queen ---- */

/* The pvars of a bridge panel (MOBY_CLASS_BRIDGE_PANEL). */
struct BridgePanelVars {
    Vec4A in_place; /* 0x00: where it was placed */
    Vec4A pulled_away; /* 0x10 */
    f32 progress; /* 0x20: 0 in place, 1 pulled away */
    f32 progress_velocity; /* 0x24 */
    f32 goal; /* 0x28 */
};

/* Moby.state of a bridge panel. */
enum { BRIDGE_PANEL_SETUP = 0, BRIDGE_PANEL_RESTS = 1, BRIDGE_PANEL_SLIDES = 2 };

/*
 * A floor panel of the two bridges between the doors and the arena of the Alien Queen. It slides 11 units along its
 * own y axis, away from its place or back.
 */
void bridge_panel_update(Moby *moby) {
    struct BridgePanelVars *vars;
    vars = (struct BridgePanelVars *)moby->pvars;
    switch (moby->state) {
        case BRIDGE_PANEL_SETUP: {
            Vec4f *pos = &moby->pos;
            Vec4A *pulled_away;
            qcopy(&vars->in_place, pos);
            pulled_away = &vars->pulled_away;
            vec_scale_to_length(pulled_away, &moby->rot_row1, 11.0f);
            FastVecAdd(pulled_away, pulled_away, pos);
            moby->state = BRIDGE_PANEL_RESTS;
            break;
        }
        case BRIDGE_PANEL_SLIDES: {
            float acceleration = g_frame_time_sq * 10.0f;
            ApproachWithVelocity(&vars->progress, vars->goal, &vars->progress_velocity, acceleration, acceleration,
                                 g_frame_time * 20.0f);
            lerp_vector(&moby->pos, &vars->in_place, &vars->pulled_away, vars->progress);
            if (vars->progress == vars->goal)
                moby->state = BRIDGE_PANEL_RESTS;
            break;
        }
    }
}

/* Pulls the bridge panels of a group away: nobody leaves or enters the arena. */
void bridge_panels_pull_away(int group) {
    short *p = blarg_moby_groups[group];
    if (p != 0) {
        do {
            Moby *moby = GROUP_MOBY_SUM((unsigned short *)p);
            if (moby->oclass == MOBY_CLASS_BRIDGE_PANEL) {
                moby->state = BRIDGE_PANEL_SLIDES;
                ((struct BridgePanelVars *)moby->pvars)->goal = 1.0f;
            }
        } while (*p++ >= 0);
    }
}

/* Lets the bridge panels of a group slide back into their places. */
void bridge_panels_put_back(int group) {
    short *p = blarg_moby_groups[group];
    if (p != 0) {
        do {
            Moby *moby = GROUP_MOBY_SUM(p);
            if (moby->oclass == MOBY_CLASS_BRIDGE_PANEL) {
                struct BridgePanelVars *vars = (struct BridgePanelVars *)moby->pvars;
                moby->state = BRIDGE_PANEL_SLIDES;
                vars->goal = 0.0f;
            }
        } while (*p++ >= 0);
    }
}

/* ---- Groups of frogs ---- */

/* Lets a hidden frog fall from a place, in any direction. Returns 1, or 0 for a frog that is not hidden. */
int frog_drop_at(Moby *moby, void *pos) {
    FrogVars *vars = (FrogVars *)moby->pvars;
    float speed, gravity;
    if (moby->state == FROG_WAITS_HIDDEN) {
        qcopy(&moby->pos, pos);
        moby->collision = moby->pclass->collision;
        moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
        moby->state = FROG_FALLS;
        clear_vector(&moby->rot);
        moby->rot.z = random_angle_radians();
        euler_rotation_basis(&moby->rot_row0, &moby->rot);
        gravity = g_frame_time_sq * 20.0f;
        speed = g_frame_time + g_frame_time;
        vars->knock.gravity = gravity;
        vars->knock.drag = 0.0f;
        vars->knock.speed = speed;
        vars->knock.rise_speed = speed;
        vars->knock.unk_3D = 3;
        vars->knock.flags = KNOCK_NO_TURN | 1; /* no reader of 1 is known */
        InitKnockback(moby, &vars->knock, random_angle_radians(), 2, 1, 0);
        /* It starts downwards. */
        vars->knock.velocity.f[2] = -vars->knock.velocity.f[2];
        return 1;
    }
    return 0;
}
LINKER_REMNANT("asm/overlays", func_L06_002EB258);

/* Hides the frogs of a group until frog_spawner_update lets them out. */
void frogs_wait_for_spawner(int group) {
    short *p = blarg_moby_groups[group];
    do {
        Moby *moby = GROUP_MOBY((unsigned short *)p);
        if (moby->state < MOBY_GONE - 1) {
            unsigned short flags = moby->flags;
            moby->state = FROG_WAITS_HIDDEN;
            flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            moby->collision = 0;
            flags &= 0xFFFF & ~MOBY_IS_TARGET;
            moby->flags = flags;
        }
    } while (*p++ >= 0);
}

/* Returns 1 when no frog of a group is left. One that the hero has in their Suck Cannon does not count. */
int frog_group_is_gone(int group) {
    unsigned short *p = (unsigned short *)blarg_moby_groups[group];
    Moby *mobys;
    Moby *moby;
    if (p == 0)
        return 1;
    mobys = blarg_mobys;
    for (;;) {
        moby = &mobys[*p & 0x7FFF];
        if (moby != 0 && moby->oclass == MOBY_CLASS_FROG) {
            unsigned char state = moby->state;
            if (state != MOBY_FREE) {
                if (state != MOBY_DELETED) {
                    if (state != FROG_IN_SUCK_CANNON)
                        return 0;
                }
            }
        }
        if ((short)*p++ < 0)
            return 1;
    }
}
INCLUDE_ASM("asm/overlays", func_L06_002EB2F8);
INCLUDE_ASM("asm/overlays", func_L06_002EB348);

/* ---- Toxic gas vent ---- */

/* The pvars of a toxic gas vent (MOBY_CLASS_TOXIC_GAS_VENT). */
struct GasVentVars {
    u8 pad_00[32];
    MobyTargetInfo info; /* 0x20 */
    s32 swings; /* 0x60: 0: it stands still, and blows and pauses; else it blows all the time and swings */
    f32 swing_angle; /* 0x64: to each side, in degrees */
    f32 swing_time; /* 0x68: seconds for once there and back */
    f32 start_phase; /* 0x6C: of the swing, in degrees */
    f32 blow_time; /* 0x70: seconds */
    f32 pause_time; /* 0x74: seconds */
    f32 start_delay; /* 0x78: seconds, so that the vents of a group take turns */
    f32 phase; /* 0x7C: of the swing, an angle */
    f32 phase_speed; /* 0x80 */
    f32 middle_yaw; /* 0x84 */
    s32 timer; /* 0x88: until it blows or pauses */
    u8 pad_8C[4];
    s32 near_cuboid; /* 0x90: see toxic_gas_vent_update, -1 none */
    s32 voice; /* 0x94: its looping sound, -1 none */
};

/* Moby.state of a gas vent. */
enum {
    GAS_VENT_SETUP = 0,
    GAS_VENT_SWINGS = 1,
    GAS_VENT_BLOWS = 2,
    GAS_VENT_PAUSES = 3,
    GAS_VENT_OFF = 4 /* no code: until gas_vents_turn_on */
};

extern float toxic_gas_vent_near_info_30 SDATA(toxic_gas_vent_near_info_30);
extern float toxic_gas_vent_near_info_34 SDATA(toxic_gas_vent_near_info_34);

extern void emit_toxic_gas_vent_sparks(Moby *moby);
extern void check_oscillating_toxic_gas_vent_collisions(Moby *moby);
extern void check_timed_toxic_gas_vent_collisions(Moby *moby);

/*
 * A vent that blows toxic gas, which hurts the hero when they do not wear the O2 Mask. It either swings and blows all
 * the time, or stands still and blows in turns.
 */
void toxic_gas_vent_update(Moby *moby) {
    struct GasVentVars *vars = (struct GasVentVars *)moby->pvars;
    float turn;
    if (vars->near_cuboid >= 0) {
        /* The other code that reads these two fields of the info is not known. */
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->near_cuboid) != 0) {
            float x = toxic_gas_vent_near_info_30;
            float y = toxic_gas_vent_near_info_34;
            vars->info.unk_30 = x;
            vars->info.unk_34 = y;
        } else {
            vars->info.unk_30 = 0.0f;
            vars->info.unk_34 = 0.0f;
        }
    }
    switch (moby->state) {
        case GAS_VENT_SETUP:
            if (vars->swings != 0) {
                moby->state = GAS_VENT_SWINGS;
                vars->phase_speed = 360.0f / vars->swing_time * DEG_TO_RAD * g_frame_time;
                vars->phase = vars->start_phase * DEG_TO_RAD;
                vars->middle_yaw = moby->rot.z;
            } else {
                moby->state = GAS_VENT_PAUSES;
                /* BUG: pause_time is in seconds here too, but is not multiplied by 60. The first pause is too short. */
                vars->timer = scale_ticks(truncate_float_to_s32(vars->pause_time + vars->start_delay * 60.0f));
            }
            vars->voice = -1;
            break;
        case GAS_VENT_SWINGS:
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            }
            emit_toxic_gas_vent_sparks(moby);
            check_oscillating_toxic_gas_vent_collisions(moby);
            turn = vars->swing_angle * DEG_TO_RAD * FastSin(vars->phase);
            vars->phase = FastAddRots(vars->phase, vars->phase_speed);
            moby->rot.z = FastAddRots(vars->middle_yaw, turn);
            break;
        case GAS_VENT_BLOWS:
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            }
            emit_toxic_gas_vent_sparks(moby);
            check_timed_toxic_gas_vent_collisions(moby);
            if (fast_dec_timer(&vars->timer) != 0) {
                moby->state = GAS_VENT_PAUSES;
                vars->timer = scale_ticks(truncate_float_to_s32(vars->pause_time * 60.0f));
                if (vars->voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(vars->voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(vars->voice);
                    }
                }
                vars->voice = -1;
            }
            break;
        case GAS_VENT_PAUSES:
            if (fast_dec_timer(&vars->timer) != 0) {
                moby->state = GAS_VENT_BLOWS;
                vars->timer = scale_ticks(truncate_float_to_s32(vars->blow_time * 60.0f));
            }
            break;
    }
}

/* The gas is made of particles. Speeds are per second, times in ticks. */
extern float toxic_gas_puff_speed SDATA(toxic_gas_puff_speed);
extern float toxic_gas_puff_start_size SDATA(toxic_gas_puff_start_size); /* size at the start */
extern float toxic_gas_puff_end_size SDATA(toxic_gas_puff_end_size); /* size at the end */
extern int toxic_gas_puff_start_color SDATA(toxic_gas_puff_start_color); /* color at the start */
extern int toxic_gas_puff_end_color SDATA(toxic_gas_puff_end_color); /* color at the end */
extern int toxic_gas_puff_in_ticks_min SDATA(toxic_gas_puff_in_ticks_min); /* ticks to come in */
extern int toxic_gas_puff_in_ticks_max SDATA(toxic_gas_puff_in_ticks_max);
extern int toxic_gas_puff_mid_ticks_min SDATA(toxic_gas_puff_mid_ticks_min); /* ticks to go to the values at the end */
extern int toxic_gas_puff_mid_ticks_max SDATA(toxic_gas_puff_mid_ticks_max);
extern int toxic_gas_puff_out_ticks SDATA(toxic_gas_puff_out_ticks); /* ticks to go out */
extern float toxic_gas_puff_drift SDATA(toxic_gas_puff_drift); /* speed upwards at the end */
extern float toxic_gas_puff_drift_scale
    SDATA(toxic_gas_puff_drift_scale); /* part of the first speed that is left at the end */
extern float toxic_gas_puff_spread SDATA(toxic_gas_puff_spread); /* random speed added at the end */

/* Two gas particles a frame, when the hero is near enough to see them. */
void emit_toxic_gas_vent_sparks(Moby *moby) {
    float matrix[4][4];
    float place[4];
    float velocity[4];
    float drift[4];
    float ahead[4];
    float end_velocity[4];
    float bounds[4];
    Vec4f *pos;
    int in_ticks;
    int mid_ticks;
    int out_ticks;
    int n;
    int ticks;

    pos = &moby->pos;
    qcopy(bounds, pos);
    bounds[3] = 4.0f;
    if (10.0f < fast_vec_dist(&g_hero.motion.pos, pos)) {
        if (FastBSphereCheck(bounds, 24.0f) == -1)
            return;
    }
    if (24.0f < fast_vec_dist(&g_hero.motion.pos, pos))
        return;
    qcopy(place, pos);
    euler_to_matrix(matrix, &moby->rot);
    clear_vector(velocity);
    velocity[0] = toxic_gas_puff_speed * g_frame_time;
    transform_vector(velocity, velocity, matrix);
    velocity[3] = toxic_gas_puff_start_size;
    FastVecScale(drift, velocity, toxic_gas_puff_drift_scale);
    drift[2] = toxic_gas_puff_drift * g_frame_time;
    end_velocity[3] = toxic_gas_puff_end_size;
    /* The longer of two random times. */
    in_ticks = truncate_float_to_s32(
        scale_frames(random_float_between((float)toxic_gas_puff_in_ticks_min, (float)toxic_gas_puff_in_ticks_max)));
    mid_ticks = truncate_float_to_s32(
        scale_frames(random_float_between((float)toxic_gas_puff_mid_ticks_min, (float)toxic_gas_puff_mid_ticks_max)));
    n = truncate_float_to_s32(
        scale_frames(random_float_between((float)toxic_gas_puff_in_ticks_min, (float)toxic_gas_puff_in_ticks_max)));
    if (in_ticks < n)
        in_ticks = n;
    /* BUG: toxic_gas_puff_mid_ticks_max is meant (assumed). With these numbers the second time is never the longer
       one. */
    n = truncate_float_to_s32(
        scale_frames(random_float_between((float)toxic_gas_puff_mid_ticks_min, (float)toxic_gas_puff_in_ticks_max)));
    if (mid_ticks < n)
        mid_ticks = n;
    ticks = scale_ticks(toxic_gas_puff_out_ticks);
    out_ticks = truncate_float_to_s32((float)ticks);
    /* It starts somewhere on the way of its first frame, so that the stream has no steps. */
    FastVecScale(ahead, velocity, random_float_between(0.0f, 1.0f));
    FastVecAdd(place, pos, ahead);
    random_vector(end_velocity, 0.0f, toxic_gas_puff_spread * g_frame_time);
    FastVecAdd(end_velocity, end_velocity, drift);
    PartType02Spawn(place, velocity, end_velocity, toxic_gas_puff_start_color, toxic_gas_puff_end_color, in_ticks,
                    mid_ticks, out_ticks, 48);

    in_ticks = truncate_float_to_s32(
        scale_frames(random_float_between((float)toxic_gas_puff_in_ticks_min, (float)toxic_gas_puff_in_ticks_max)));
    mid_ticks = truncate_float_to_s32(
        scale_frames(random_float_between((float)toxic_gas_puff_mid_ticks_min, (float)toxic_gas_puff_mid_ticks_max)));
    FastVecScale(ahead, velocity, random_float_between(0.0f, 1.0f));
    FastVecAdd(place, pos, ahead);
    random_vector(end_velocity, 0.0f, toxic_gas_puff_spread * g_frame_time);
    FastVecAdd(end_velocity, end_velocity, drift);
    PartType02Spawn(place, velocity, end_velocity, toxic_gas_puff_start_color, toxic_gas_puff_end_color, in_ticks,
                    mid_ticks, out_ticks, 48);
}

extern float toxic_gas_vent_max_collision_range_gp SDATA(toxic_gas_vent_max_collision_range_gp);

/* The hero's third item slot, where the O2 Mask is worn. */
#define MASK_SLOT 2

/*
 * HitInfo.flags: the hits that the hero looks for (MobyGetHitMessage with this mask). HIT_FROM_MOBY alone does nothing
 * to them, but it is one of HIT_HURTS_ENEMIES: a snapper in the gas is hurt, whether they wear the mask or not.
 */

/*
 * The hits of a vent that swings. The gas that is farther out left the vent earlier, so its cloud is bent: four lines
 * follow it from the outer end to the vent, each one end at the angle that the vent had when that gas left it.
 */
void check_oscillating_toxic_gas_vent_collisions(Moby *moby) {
    HitInfo hit;
    Vec4A from;
    Vec4A to;
    int i;
    Vec4f *pos = &moby->pos;
    int one = 1;
    struct GasVentVars *vars;
    int frames; /* that the gas takes for a quarter of the way */
    float phase_step, range_step, range, old_range, phase, from_yaw, to_yaw;
    vars = (struct GasVentVars *)moby->pvars;
    frames =
        truncate_float_to_s32(toxic_gas_vent_max_collision_range_gp / (toxic_gas_puff_speed * g_frame_time) * 0.25f);
    phase_step = vars->phase_speed * (float)frames;
    range_step = toxic_gas_vent_max_collision_range_gp * 0.25f;
    range = toxic_gas_vent_max_collision_range_gp;
    phase = FastSubRots(vars->phase, phase_step * 4.0f);
    hit.source = moby;
    hit.damage = 1.0f;
    hit.flags = g_hero.items[MASK_SLOT].item_id != ITEM_O2_MASK ? HIT_FROM_MOBY | HIT_HURTS_HERO : HIT_FROM_MOBY;
    hit.has_push = one;
    clear_vector(&hit.push);
    hit.push.f[2] = 1.0f;
    hit.push.f[3] = HIT_PUSH_MARK;
    hit.kind = HIT_KIND_BLAST;
    hit.strength = one;
    hit.source_class = moby->oclass;
    for (i = 3; i >= 0; i--) {
        old_range = range;
        from_yaw = FastAddRots(vars->middle_yaw, vars->swing_angle * DEG_TO_RAD * FastSin(phase));
        range -= range_step;
        phase = FastAddRots(phase, phase_step);
        to_yaw = FastAddRots(vars->middle_yaw, vars->swing_angle * DEG_TO_RAD * FastSin(phase));
        from.x = FastCos(from_yaw) * old_range;
        from.y = FastSin(from_yaw) * old_range;
        from.z = 0.0f;
        to.x = FastCos(to_yaw) * range;
        to.y = FastSin(to_yaw) * range;
        to.z = 0.0f;
        FastVecAdd(&from, &from, pos);
        FastVecAdd(&to, &to, pos);
        coll_line(&from, &to, 0, moby, &hit);
    }
}

/*
 * The hits of a vent that stands still: two lines, a little to its left and right. They grow with the gas while it
 * starts to blow.
 */
void check_timed_toxic_gas_vent_collisions(Moby *moby) {
    HitInfo hit;
    float from[4];
    float to[4];
    struct GasVentVars *vars;
    float range;
    int flags;

    flags = HIT_FROM_MOBY;
    if (g_hero.items[MASK_SLOT].item_id != ITEM_O2_MASK)
        flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
    hit.flags = flags;
    vars = (struct GasVentVars *)moby->pvars;
    hit.source = moby;
    hit.damage = 1.0f;
    hit.has_push = 1;
    clear_vector(&hit.push);
    hit.push.f[2] = 1.0f;
    hit.push.f[3] = HIT_PUSH_MARK;
    hit.kind = HIT_KIND_BLAST;
    hit.strength = 1;
    hit.source_class = moby->oclass;
    range = (vars->blow_time * 60.0f - (float)vars->timer) * (toxic_gas_puff_speed * g_frame_time);
    if (toxic_gas_vent_max_collision_range_gp < range)
        range = toxic_gas_vent_max_collision_range_gp;
    vec_scale_to_length(from, &moby->rot_row1, 0.125f);
    FastVecAdd(from, from, &moby->pos);
    from[2] = from[2] + 0.125f;
    to[0] = FastCos(moby->rot.z) * range;
    to[1] = FastSin(moby->rot.z) * range;
    to[2] = 0;
    FastVecAdd(to, to, from);
    coll_line(from, to, 0, moby, &hit);
    vec_scale_to_length(from, &moby->rot_row1, -0.125f);
    FastVecAdd(from, from, &moby->pos);
    from[2] = from[2] + 0.125f;
    to[0] = FastCos(moby->rot.z) * range;
    to[1] = FastSin(moby->rot.z) * range;
    to[2] = 0;
    FastVecAdd(to, to, from);
    coll_line(from, to, 0, moby, &hit);
}

/* Turns the gas vents of a group that are off on again. */
void gas_vents_turn_on(int group) {
    short *p = blarg_moby_groups[group];
    do {
        Moby *moby = GROUP_MOBY_SUM(p);
        if (moby->state == GAS_VENT_OFF) {
            moby->state = GAS_VENT_SETUP;
        }
    } while (*p++ >= 0);
}

/*
 * Turns the gas vents of a group off. A sound that plays is not stopped. The countdown calls this when it is set up,
 * before they have blown (assumed), so they do not hiss while they are off.
 */
void gas_vents_turn_off(int group) {
    short *p = blarg_moby_groups[group];
    do {
        Moby *moby = GROUP_MOBY_SUM(p);
        moby->state = GAS_VENT_OFF;
    } while (*p++ >= 0);
}

/* ---- Iris doors ---- */

/* iris_door_update is in overlays/shared/gadgebot_containers_and_frog.c. */

/*
 * Opens a shut iris door. Here and in the two calls below, IRIS_DOOR_OBEYS stops the door from opening by itself: from
 * then on it does only what it is told.
 */
void iris_door_open(Moby *moby) {
    struct IrisDoorVars *vars = (struct IrisDoorVars *)moby->pvars;
    Moby **blade;
    int i;
    moby->command = IRIS_DOOR_OBEYS;
    if (moby->state == IRIS_DOOR_SHUT) {
        Moby_PlaySound(0, 0, moby);
        moby->state = IRIS_DOOR_OPENS;
        blade = &vars->blades[0];
        vars->turn = 0.0f;
        vars->unk_18 = 0.0f;
        for (i = IRIS_BLADES - 1; i >= 0; i--) {
            (*blade++)->state = IRIS_BLADE_OPENS;
        }
    }
}

/* Shuts an open iris door. An open one is hidden, so all parts are shown again. */
void iris_door_close(Moby *moby) {
    struct IrisDoorVars *vars = (struct IrisDoorVars *)moby->pvars;
    int i;
    Moby **blade;
    moby->command = IRIS_DOOR_OBEYS;
    if (moby->state == IRIS_DOOR_OPEN) {
        unsigned short flags;
        Moby_PlaySound(0, 0, moby);
        flags = moby->flags;
        moby->visible = 1;
        flags &= 0xFFFF & ~MOBY_HIDDEN;
        moby->state = IRIS_DOOR_SHUTS;
        moby->flags = flags;
        vars->unk_18 = 0.0f;
        blade = &vars->blades[0];
        for (i = IRIS_BLADES - 1; i >= 0; i--) {
            Moby *moving = *blade;
            moving->state = IRIS_BLADE_SHUTS;
            (*blade)->flags &= 0xFFFF & ~MOBY_HIDDEN;
            (*blade)->visible = 1;
            blade++;
        }
    }
}

/* Shuts an open iris door in one step, for a moment when the picture is black. */
void iris_door_shut_at_once(Moby *moby) {
    struct IrisDoorVars *vars = (struct IrisDoorVars *)moby->pvars;
    Moby **blades;
    int i;
    moby->command = IRIS_DOOR_OBEYS;
    if (moby->state == IRIS_DOOR_OPEN) {
        moby->state = IRIS_DOOR_SHUT;
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
        vars->turn = 0.0f;
        moby->rot.x = FastSubRots(vars->shut_roll, vars->turn);
        moby_build_matrix(moby);
        blades = &vars->blades[0];
        for (i = 0; i < IRIS_BLADES; i++) {
            Moby *blade = blades[i];
            struct IrisDoorVars *blade_vars;
            blade->state = IRIS_BLADE_SHUT;
            blade_vars = (struct IrisDoorVars *)blade->pvars;
            blades[i]->flags &= 0xFFFF & ~MOBY_HIDDEN;
            blades[i]->visible = 1;
            blade_vars->turn = 0.0f;
            blades[i]->rot.x = FastSubRots(blade_vars->shut_roll, blade_vars->turn);
            moby_build_matrix(blades[i]);
        }
    }
}

/* ---- Extending bridge ---- */

/* It has two rows of plates, one for each side, and two rows of posts, one for every second plate. */
#define DRAWBRIDGE_PLATES 20
#define DRAWBRIDGE_POSTS 10

/* The pvars of the extending bridge. */
struct DrawbridgeVars {
    u8 pad_00[32];
    MobyTargetInfo info; /* 0x20 */
    s32 camera_cuboid[3]; /* 0x60: the camera goes from the first to the second and to the third */
    f32 fade; /* 0x6C: -1 to 1; the picture is black at 0 */
    Moby *plates[DRAWBRIDGE_PLATES]; /* 0x70 */
    Moby *plates_2[DRAWBRIDGE_PLATES]; /* 0xC0 */
    Moby *posts[DRAWBRIDGE_POSTS]; /* 0x110 */
    Moby *posts_2[DRAWBRIDGE_POSTS]; /* 0x138 */
};

/* Moby.state of the bridge. */
enum {
    DRAWBRIDGE_SETUP = 0,
    DRAWBRIDGE_WAITS = 1, /* until Clank has the Hydrodisplacer */
    DRAWBRIDGE_STATE_2 = 2, /* a bot door lock sets it (activate_bot_door_lock_target); the bridge then does nothing */
    DRAWBRIDGE_FADES_OUT = 3, /* black at once, then the picture comes back with the camera on the bridge */
    DRAWBRIDGE_EXTENDS = 4,
    DRAWBRIDGE_FADES_BACK = 5, /* fades to black, and in again with the camera on Clank */
    DRAWBRIDGE_DONE = 6
};

/* The bridge extends in three stages, each starts during the one before it. */
extern float drawbridge_slide SDATA(drawbridge_slide); /* how many plates are out */
extern float drawbridge_fold_angle SDATA(drawbridge_fold_angle); /* degrees: the plates and posts fold down */
extern float drawbridge_upper_fold_angle SDATA(drawbridge_upper_fold_angle); /* degrees: the posts turn once more */
extern float drawbridge_extension_speed SDATA(drawbridge_extension_speed);
extern float drawbridge_fold_speed SDATA(drawbridge_fold_speed);
extern float drawbridge_upper_fold_speed SDATA(drawbridge_upper_fold_speed);
extern float drawbridge_extension_max_speed_gp SDATA(drawbridge_extension_max_speed_gp);
extern float drawbridge_fold_max_speed SDATA(drawbridge_fold_max_speed);
extern float drawbridge_upper_fold_max_speed SDATA(drawbridge_upper_fold_max_speed);
extern float drawbridge_extension_acceleration_gp SDATA(drawbridge_extension_acceleration_gp);
extern float drawbridge_fold_acceleration SDATA(drawbridge_fold_acceleration);
extern float drawbridge_upper_fold_acceleration SDATA(drawbridge_upper_fold_acceleration);
extern float drawbridge_fold_start_slide SDATA(drawbridge_fold_start_slide);
extern float drawbridge_upper_fold_start_angle SDATA(drawbridge_upper_fold_start_angle);

/* The value of the first stage and of the other two at the end. Each plate starts to fold 45 degrees after the one
   before it and turns by 90, so 1000 is enough for the last one. */
#define DRAWBRIDGE_OUT 20.0f
#define DRAWBRIDGE_FOLDED 1000.0f

extern unsigned char hero_globals_base[];
extern unsigned char saved_mission_state[];

extern void update_drawbridge_segment_transforms(Moby *moby);

/*
 * The bridge outside that Clank makes by finding the Hydrodisplacer. A short scene shows how it extends; that Clank
 * has found the Hydrodisplacer is a mission, and it is saved here. On a later visit the bridge is out from the start.
 */
void drawbridge_update(Moby *moby) {
    Vec4A camera_pos, camera_rot, from_pos, from_rot, to_pos, to_rot;
    struct DrawbridgeVars *vars = (struct DrawbridgeVars *)moby->pvars;
    float old_fade, t;
    int i, j, voice;

    switch (moby->state) {
        case DRAWBRIDGE_SETUP: {
            int mission_state = saved_mission_state[moby->mission + (g_current_level_index << 4)];
            if (mission_state == MISSION_STATE_DONE) {
                moby->state = DRAWBRIDGE_DONE;
                drawbridge_slide = DRAWBRIDGE_OUT;
                drawbridge_fold_angle = DRAWBRIDGE_FOLDED;
                drawbridge_upper_fold_angle = DRAWBRIDGE_FOLDED;
            } else {
                moby->state = DRAWBRIDGE_WAITS;
            }
            for (i = 0; i < DRAWBRIDGE_PLATES; i++) {
                vars->plates[i] = CreateMoby(MOBY_CLASS_DRAWBRIDGE_PLATE);
                vars->plates[i]->draw_dist = 64;
                vars->plates[i]->visible = 1;
                vars->plates[i]->light = g_hero.moby->light;
                vars->plates[i]->flags = moby->flags;
                qcopy_nc(&vars->plates[i]->pos, &moby->pos);
                qcopy_nc(&vars->plates[i]->rot, &moby->rot);
                vars->plates_2[i] = CreateMoby(MOBY_CLASS_DRAWBRIDGE_PLATE);
                vars->plates_2[i]->draw_dist = 64;
                vars->plates_2[i]->visible = 1;
                vars->plates_2[i]->light = moby->light;
                vars->plates_2[i]->flags = moby->flags;
                qcopy_nc(&vars->plates_2[i]->pos, &moby->pos);
                qcopy_nc(&vars->plates_2[i]->rot, &moby->rot);
            }
            for (j = 0; j < DRAWBRIDGE_POSTS; j++) {
                vars->posts[j] = CreateMoby(MOBY_CLASS_DRAWBRIDGE_POST);
                vars->posts[j]->draw_dist = 64;
                vars->posts[j]->visible = 1;
                vars->posts[j]->light = g_hero.moby->light;
                vars->posts[j]->flags = moby->flags;
                qcopy_nc(&vars->posts[j]->pos, &moby->pos);
                qcopy_nc(&vars->posts[j]->rot, &moby->rot);
                vars->posts_2[j] = CreateMoby(MOBY_CLASS_DRAWBRIDGE_POST);
                vars->posts_2[j]->draw_dist = 64;
                vars->posts_2[j]->visible = 1;
                vars->posts_2[j]->light = moby->light;
                vars->posts_2[j]->flags = moby->flags;
                qcopy_nc(&vars->posts_2[j]->pos, &moby->pos);
                qcopy_nc(&vars->posts_2[j]->rot, &moby->rot);
            }
            update_drawbridge_segment_transforms(moby);
            break;
        }
        case DRAWBRIDGE_WAITS:
            if (((Hero *)VIA_BASE(g_hero))->vehicle_mode == HERO_AS_CLANK && HAS_HYDRODISPLACER &&
                blarg_game_mode == GAME_MODE_PLAY) {
                blarg_fade_level = 1.0f;
                moby->state = DRAWBRIDGE_FADES_OUT;
                vars->fade = -0.01f; /* black in a frame: blarg_fade_level is 1 already */
            }
            break;
        case DRAWBRIDGE_STATE_2:
            break;
        case DRAWBRIDGE_FADES_OUT:
            old_fade = vars->fade;
            ApproachValue(&vars->fade, 1.0f, 1.0f / scale_ticks(20));
            blarg_fade_level = 1.0f - absolute_float(vars->fade);
            if (old_fade < 0.0f && 0.0f <= vars->fade) {
                place_hero(&g_hero.motion.pos, &g_hero.motion.rot, HERO_STATE_STAND_STILL, 1);
                pose_camera_start(&blarg_cuboids[vars->camera_cuboid[0]].pos,
                                  &blarg_cuboids[vars->camera_cuboid[0]].rot, POSE_CAMERA_SNAP, 0, 0);
            } else if (1.0f <= vars->fade) {
                moby->state = DRAWBRIDGE_EXTENDS;
                moby->command = Moby_PlaySound(0, VOICE_LOOPS, vars->posts[DRAWBRIDGE_POSTS - 1]);
            }
            break;
        case DRAWBRIDGE_EXTENDS:
            mission_set_done(moby->mission);
            if (drawbridge_slide < DRAWBRIDGE_OUT) {
                ApproachWithVelocity(&drawbridge_slide, DRAWBRIDGE_OUT, &drawbridge_extension_speed,
                                     drawbridge_extension_acceleration_gp * g_frame_time_sq,
                                     drawbridge_extension_acceleration_gp * g_frame_time_sq,
                                     drawbridge_extension_max_speed_gp * g_frame_time);
            }
            if (drawbridge_slide > drawbridge_fold_start_slide && drawbridge_fold_angle < DRAWBRIDGE_FOLDED) {
                ApproachWithVelocity(&drawbridge_fold_angle, DRAWBRIDGE_FOLDED, &drawbridge_fold_speed,
                                     drawbridge_fold_acceleration * g_frame_time_sq,
                                     drawbridge_fold_acceleration * g_frame_time_sq,
                                     drawbridge_fold_max_speed * g_frame_time);
            }
            if (drawbridge_fold_angle > drawbridge_upper_fold_start_angle &&
                drawbridge_upper_fold_angle < DRAWBRIDGE_FOLDED) {
                ApproachWithVelocity(&drawbridge_upper_fold_angle, DRAWBRIDGE_FOLDED, &drawbridge_upper_fold_speed,
                                     drawbridge_upper_fold_acceleration * g_frame_time_sq,
                                     drawbridge_upper_fold_acceleration * g_frame_time_sq,
                                     drawbridge_upper_fold_max_speed * g_frame_time);
            }
            if (DRAWBRIDGE_FOLDED <= drawbridge_upper_fold_angle) {
                moby->state = DRAWBRIDGE_FADES_BACK;
                vars->fade = -1.0f;
            }
            /* BUG: Moby.command holds the voice, but it is a byte: -1 comes back as 255. */
            voice = moby->command;
            if (DRAWBRIDGE_OUT <= drawbridge_slide) { /* the sound is only for the first stage */
                if (voice_is_playing(vars->posts[DRAWBRIDGE_POSTS - 1], voice) != 0) {
                    if (voice != -1 && VOICE_ROW(voice)->owner == vars->posts[DRAWBRIDGE_POSTS - 1] &&
                        VOICE_ROW(voice)->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                    voice = -1;
                    moby->command = voice;
                }
            }
            update_drawbridge_segment_transforms(moby);
            if (drawbridge_slide < DRAWBRIDGE_OUT) {
                t = drawbridge_slide / DRAWBRIDGE_OUT;
                qcopy_nc(&from_pos, &blarg_cuboids[vars->camera_cuboid[0]].pos);
                qcopy_nc(&to_pos, &blarg_cuboids[vars->camera_cuboid[1]].pos);
                qcopy_nc(&from_rot, &blarg_cuboids[vars->camera_cuboid[0]].rot);
                qcopy_nc(&to_rot, &blarg_cuboids[vars->camera_cuboid[1]].rot);
            } else {
                t = drawbridge_upper_fold_angle / DRAWBRIDGE_FOLDED;
                qcopy_nc(&from_pos, &blarg_cuboids[vars->camera_cuboid[1]].pos);
                qcopy_nc(&to_pos, &blarg_cuboids[vars->camera_cuboid[2]].pos);
                qcopy_nc(&from_rot, &blarg_cuboids[vars->camera_cuboid[1]].rot);
                qcopy_nc(&to_rot, &blarg_cuboids[vars->camera_cuboid[2]].rot);
            }
            lerp_vector(&camera_pos, &from_pos, &to_pos, t);
            camera_rot.x = FastSubRots(to_rot.x, from_rot.x) * t;
            camera_rot.x = FastAddRots(from_rot.x, camera_rot.x);
            camera_rot.y = FastSubRots(to_rot.y, from_rot.y) * t;
            camera_rot.y = FastAddRots(from_rot.y, camera_rot.y);
            camera_rot.z = FastSubRots(to_rot.z, from_rot.z) * t;
            camera_rot.z = FastAddRots(from_rot.z, camera_rot.z);
            set_camera_position(&camera_pos);
            set_camera_rotation(&camera_rot);
            break;
        case DRAWBRIDGE_FADES_BACK:
            old_fade = vars->fade;
            ApproachValue(&vars->fade, 1.0f, 1.0f / scale_ticks(20));
            blarg_fade_level = 1.0f - absolute_float(vars->fade);
            if (old_fade < 0.0f && 0.0f <= vars->fade) {
                l06_set_hero_idle_state_for_vehicle_mode();
                pose_camera_end(3); /* 3 is none of its modes: nothing is set for how the next camera takes over */
            } else if (1.0f <= vars->fade) {
                moby->state = DRAWBRIDGE_DONE;
                help_request(HELP_NEED_HYDRODISPLACER, HELP_RECORD_NEED_HYDRODISPLACER);
                queue_dialogue_message(TEXT_FOUND_HYDRODISPLACER, -1);
                memcard_Save(0, -1);
            }
            break;
        case DRAWBRIDGE_DONE:
            break;
    }
}

extern float drawbridge_min_segment_distance_base_gp SDATA(drawbridge_min_segment_distance_base_gp);
extern float drawbridge_min_segment_distance_step_gp SDATA(drawbridge_min_segment_distance_step_gp);
extern Vec4A drawbridge_first_row_local_offset_gp SDATA(drawbridge_first_row_local_offset_gp);
extern Vec4A drawbridge_second_row_local_offset_gp SDATA(drawbridge_second_row_local_offset_gp);

/*
 * Puts the plates and posts of the extending bridge where the three stages have them now. A post makes a sound in the
 * frame in which it starts to turn.
 */
void update_drawbridge_segment_transforms(Moby *moby) {
    Vec4A place, along, along_2;
    struct DrawbridgeVars *vars = (struct DrawbridgeVars *)moby->pvars;
    int i, j;
    float distance, plate_angle, angle, nearest, angle_2, old_angle;

    for (i = 0; i < DRAWBRIDGE_PLATES; i++) {
        distance = drawbridge_slide - (float)i;
        if (distance < 0.0f)
            distance = 0.0f;
        vec_scale_to_length(&along, &moby->rot_row0, distance);
        transform_vector_by_basis(&place, &drawbridge_first_row_local_offset_gp, &moby->rot_row0);
        FastVecAdd(&place, &place, &moby->pos);
        FastVecAdd(&place, &place, &along);
        qcopy(&vars->plates[i]->pos, &place);
        transform_vector_by_basis(&place, &drawbridge_second_row_local_offset_gp, &moby->rot_row0);
        FastVecAdd(&place, &place, &moby->pos);
        FastVecAdd(&place, &place, &along);
        qcopy(&vars->plates_2[i]->pos, &place);
        plate_angle = drawbridge_fold_angle * DEG_TO_RAD - (float)(i * 45) * DEG_TO_RAD;
        if (plate_angle > DEG(90))
            plate_angle = DEG(90);
        else if (plate_angle < 0.0f)
            plate_angle = 0.0f;
        vars->plates[i]->rot.x = -plate_angle;
        vars->plates_2[i]->rot.x = plate_angle;
        moby_build_matrix(vars->plates[i]);
        moby_build_matrix(vars->plates_2[i]);
    }

    for (j = 0; j < DRAWBRIDGE_POSTS; j++) {
        nearest = drawbridge_min_segment_distance_base_gp + (float)(4 - j) * drawbridge_min_segment_distance_step_gp;
        distance = drawbridge_slide - j * 2.0f;
        angle_2 = distance - 1.0f; /* here the distance of the post in the second row */
        if (distance < nearest)
            distance = nearest;
        if (angle_2 < nearest)
            angle_2 = nearest;
        vec_scale_to_length(&along, &moby->rot_row0, distance);
        vec_scale_to_length(&along_2, &moby->rot_row0, angle_2);
        transform_vector_by_basis(&place, &drawbridge_first_row_local_offset_gp, &moby->rot_row0);
        FastVecAdd(&place, &place, &moby->pos);
        FastVecAdd(&place, &place, &along);
        qcopy(&vars->posts[j]->pos, &place);
        transform_vector_by_basis(&place, &drawbridge_second_row_local_offset_gp, &moby->rot_row0);
        FastVecAdd(&place, &place, &moby->pos);
        FastVecAdd(&place, &place, &along_2);
        qcopy(&vars->posts_2[j]->pos, &place);

        angle = drawbridge_fold_angle * DEG_TO_RAD - (float)(j * 2) * DEG(45);
        old_angle = angle - drawbridge_fold_speed * DEG_TO_RAD;
        if (angle > DEG(90))
            angle = DEG(90);
        else if (angle < 0.0f)
            angle = 0.0f;
        if (old_angle > DEG(90))
            old_angle = DEG(90);
        else if (old_angle < 0.0f)
            old_angle = 0.0f;
        if (angle != 0.0f && old_angle == 0.0f)
            Moby_PlaySound(1, 0, vars->posts[j]);

        angle_2 = drawbridge_fold_angle * DEG_TO_RAD - (float)(j * 2) * DEG(45) - DEG(45);
        old_angle = angle_2 - drawbridge_fold_speed * DEG_TO_RAD;
        if (angle_2 > DEG(90))
            angle_2 = DEG(90);
        else if (angle_2 < 0.0f)
            angle_2 = 0.0f;
        if (old_angle > DEG(90))
            old_angle = DEG(90);
        else if (old_angle < 0.0f)
            old_angle = 0.0f;
        if (angle_2 != 0.0f && old_angle == 0.0f)
            Moby_PlaySound(1, 0, vars->posts_2[j]);

        vars->posts[j]->rot.x = -angle;
        vars->posts_2[j]->rot.x = angle_2;

        angle = drawbridge_upper_fold_angle * DEG_TO_RAD - (float)(j * 2) * DEG(45);
        old_angle = angle - drawbridge_upper_fold_speed * DEG_TO_RAD;
        if (angle > DEG(90))
            angle = DEG(90);
        else if (angle < 0.0f)
            angle = 0.0f;
        if (old_angle > DEG(90))
            old_angle = DEG(90);
        else if (old_angle < 0.0f)
            old_angle = 0.0f;
        if (angle != 0.0f && old_angle == 0.0f)
            Moby_PlaySound(2, 0, vars->posts[j]);

        angle_2 = drawbridge_upper_fold_angle * DEG_TO_RAD - (float)(j * 2) * DEG(45) - DEG(45);
        /* BUG: angle_2 is meant. The sound of this post goes by the angle of the other row. */
        old_angle = angle - drawbridge_upper_fold_speed * DEG_TO_RAD;
        if (angle_2 > DEG(90))
            angle_2 = DEG(90);
        else if (angle_2 < 0.0f)
            angle_2 = 0.0f;
        if (old_angle > DEG(90))
            old_angle = DEG(90);
        else if (old_angle < 0.0f)
            old_angle = 0.0f;
        if (angle_2 != 0.0f && old_angle == 0.0f)
            Moby_PlaySound(2, 0, vars->posts_2[j]);

        vars->posts[j]->rot.y = -angle;
        vars->posts_2[j]->rot.y = -angle_2;
        moby_build_matrix(vars->posts[j]);
        moby_build_matrix(vars->posts_2[j]);
    }
}

/* ---- Force field ---- */

/* What can hold the force field on: energy sphere holders and one bot door lock. */
#define FORCE_FIELD_SOURCES 4

/* The pvars of a force field. */
struct ForceFieldVars {
    s32 sources[FORCE_FIELD_SOURCES]; /* 0x00: moby numbers, -1 none */
    s32 voice; /* 0x10: of its looping sound */
    s16 touches; /* 0x14: how often the hero or their weapon touched it */
    s16 cooldown; /* 0x16: ticks until the next touch counts */
    f32 brightness; /* 0x18: 0 when the camera is far away, else 1 */
};

/* Moby.state of a force field. */
enum { FORCE_FIELD_SETUP = 0, FORCE_FIELD_ON = 1, FORCE_FIELD_BURSTS = 2, FORCE_FIELD_GONE = 3 };

/* Moby.state of a bot door lock with the bot in it (gadgebot_absorption_target_update). */
#define BOT_LOCK_FILLED 2

/*
 * The field is drawn as four strands, each one a row of points that drift apart. The same strands stand at nine places
 * around the ring.
 */
#define FIELD_STRANDS 4
#define FIELD_POINTS 30
#define FIELD_SEGMENTS 9

extern int beam_barrier_strand_timers[FIELD_STRANDS] MACRO_ADDR; /* frames until the strand gets a new shape */
extern int beam_barrier_strand_life MACRO_ADDR; /* where these timers start */
extern int beam_barrier_strand_fade_ticks MACRO_ADDR; /* the timer at which a strand has its full colour */
extern Vec4 l06_beam_barrier_strand_local_points[FIELD_STRANDS][FIELD_POINTS];
extern Vec4 l06_beam_barrier_strand_point_drifts[FIELD_STRANDS][FIELD_POINTS]; /* per frame */
extern float l06_beam_barrier_segment_euler_rotations[FIELD_SEGMENTS][4];
extern float l06_beam_barrier_segment_local_offsets[FIELD_SEGMENTS][4];
extern float l06_beam_barrier_strand_length SDATA(l06_beam_barrier_strand_length);
extern float l06_beam_barrier_transform_scale SDATA(l06_beam_barrier_transform_scale);
extern float beam_barrier_collision_z_offset_gp SDATA(beam_barrier_collision_z_offset_gp);
extern int beam_barrier_burst_color_from_gp SDATA(beam_barrier_burst_color_from_gp);
extern int beam_barrier_burst_color_to_gp SDATA(beam_barrier_burst_color_to_gp);
extern float beam_barrier_burst_scale_min_gp SDATA(beam_barrier_burst_scale_min_gp);
extern float beam_barrier_burst_scale_max_gp SDATA(beam_barrier_burst_scale_max_gp);
extern int beam_barrier_burst_lifetime_min_frames_gp SDATA(beam_barrier_burst_lifetime_min_frames_gp);
extern int beam_barrier_burst_lifetime_max_frames_gp SDATA(beam_barrier_burst_lifetime_max_frames_gp);
extern float beam_barrier_burst_drift_min_speed_gp SDATA(beam_barrier_burst_drift_min_speed_gp);
extern float beam_barrier_burst_drift_max_speed_gp SDATA(beam_barrier_burst_drift_max_speed_gp);

extern Moby *blarg_coll_hit_moby; /* the moby that the last coll_line found */

/* KEPT: the size is the fourth argument here, before the whole numbers; other files have it last. */
extern void spawn_fading_glow_particle(void *, void *, int, float, int, int, int);
extern void animate_beam_barrier_strands(Moby *moby);
extern void draw_beam_barrier_segments(Moby *moby);

/* A touch of the force field counts once in half a second, and not any more when the hero has switched one off. */
#define COUNT_FIELD_TOUCH(vars)              \
    {                                        \
        short touches = (vars)->touches + 1; \
        (vars)->touches = touches;           \
        (vars)->cooldown = scale_ticks(30);  \
    }

/*
 * A force field in a ring that closes a passage. It hurts and pushes back who touches it, until the sphere of each
 * energy sphere holder that it is linked to is destroyed and the lock has its bot. After three touches the player gets
 * help.
 */
void beam_barrier_update(Moby *moby) {
    struct ForceFieldVars *vars = (struct ForceFieldVars *)moby->pvars;
    unsigned char state = moby->state;
    /* KEPT: one block for the vectors of all states, which gives them the places on the stack that they have. */
    struct {
        union {
            struct {
                float from[4], to[4], ahead[4], side[4]; /* a line across the ring, in front of the field or behind */
            } line;
            float matrix[4][4];
        } a;
        union {
            HitInfo hit;
            float segment[4][4];
            struct {
                float push[4], unused[2][4];
                float to_hero[4];
            } touch;
        } b;
        float center[4], place[4], drift[4];
    } work;
    float frame_time;
    float camera_distance;
    int i;
    float *along;
    int next;
    float *pos;
    float *p; /* KEPT: two uses of one pointer */
    float yaw, yaw_2, yaw_3, yaw_4, yaw_5, yaw_6, hero_side;
    float distance, mix, size, ticks, time;
    int color, n;
    unsigned char life, fade;

    switch (state) {
        case FORCE_FIELD_SETUP: {
            beam_barrier_strand_fade_ticks = 22;
            beam_barrier_strand_life = 45;
            beam_barrier_strand_timers[1] = 11;
            beam_barrier_strand_timers[2] = 23;
            beam_barrier_strand_timers[3] = 34;
            beam_barrier_strand_timers[0] = 0;
            vars->voice = -1;
            moby->state = FORCE_FIELD_ON;
            moby->flags = moby->flags | MOBY_TAKES_HITS;
            return;
        }
        case FORCE_FIELD_ON: {
            FastDecTimer(&vars->cooldown);
            if (voice_is_playing(moby, vars->voice) == 0)
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            p = (float *)&moby->pos;
            animate_beam_barrier_strands(moby);
            camera_distance = fast_vec_dist(p, blarg_camera_pos);
            pos = p;
            if (camera_distance < 48.0f) {
                frame_time = g_frame_time;
                p = &vars->brightness;
                ApproachValue(p, 1.0f, frame_time + frame_time);
                work.a.line.ahead[0] = FastCos(moby->rot.z) * 0.5f;
                work.a.line.ahead[1] = FastSin(moby->rot.z) * 0.5f;
                work.a.line.ahead[2] = 0.0f;
                yaw = FastAddRots(moby->rot.z, DEG(90));
                work.a.line.side[0] = FastCos(yaw) * 3.0f;
                yaw_2 = FastAddRots(moby->rot.z, DEG(90));
                work.a.line.side[1] = FastSin(yaw_2) * 3.0f;
                work.a.line.side[2] = 0.0f;
                qcopy(work.a.line.from, pos);
                work.a.line.from[2] = work.a.line.from[2] - beam_barrier_collision_z_offset_gp;
                qcopy(work.a.line.to, work.a.line.from);
                FastVecAdd(work.a.line.from, work.a.line.from, work.a.line.ahead);
                FastVecAdd(work.a.line.to, work.a.line.to, work.a.line.ahead);
                FastVecAdd(work.a.line.from, work.a.line.from, work.a.line.side);
                FastVecSub(work.a.line.to, work.a.line.to, work.a.line.side);
                /* 5 is more than a snapper has. The hero loses 1: hero_change_health never takes more. */
                make_hit_descriptor(&work.b.hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 5.0f, work.a.line.ahead);
                coll_line(work.a.line.from, work.a.line.to, 0, moby, &work.b.hit);
                if (help_records[HELP_RECORD_FORCEFIELD_GENERATOR].count == 0 && vars->cooldown == 0 &&
                    blarg_coll_hit_moby == g_hero.moby)
                    COUNT_FIELD_TOUCH(vars)
                /* The same on the other side. */
                yaw_3 = FastAddRots(moby->rot.z, DEG(180));
                work.a.line.ahead[0] = FastCos(yaw_3) * 0.5f;
                yaw_4 = FastAddRots(moby->rot.z, DEG(180));
                work.a.line.ahead[1] = FastSin(yaw_4) * 0.5f;
                work.a.line.ahead[2] = 0.0f;
                yaw_5 = FastAddRots(moby->rot.z, DEG(90));
                work.a.line.side[0] = FastCos(yaw_5) * 3.0f;
                yaw_6 = FastAddRots(moby->rot.z, DEG(90));
                work.a.line.side[1] = FastSin(yaw_6) * 3.0f;
                work.a.line.side[2] = 0.0f;
                qcopy(work.a.line.from, pos);
                work.a.line.from[2] = work.a.line.from[2] - beam_barrier_collision_z_offset_gp;
                qcopy(work.a.line.to, work.a.line.from);
                FastVecAdd(work.a.line.from, work.a.line.from, work.a.line.ahead);
                FastVecAdd(work.a.line.to, work.a.line.to, work.a.line.ahead);
                FastVecAdd(work.a.line.from, work.a.line.from, work.a.line.side);
                FastVecSub(work.a.line.to, work.a.line.to, work.a.line.side);
                make_hit_descriptor(&work.b.hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 5.0f, work.a.line.ahead);
                coll_line(work.a.line.from, work.a.line.to, 0, moby, &work.b.hit);
                if (help_records[HELP_RECORD_FORCEFIELD_GENERATOR].count == 0 && vars->cooldown == 0 &&
                    blarg_coll_hit_moby == g_hero.moby)
                    COUNT_FIELD_TOUCH(vars)
                if (g_hero.coll_hit_moby == (void *)moby) {
                    FastVecSub(work.b.touch.to_hero, &g_hero.motion.pos, pos);
                    hero_side = FastVecDot(work.b.touch.to_hero, &moby->rot_row0);
                    if (0.0f < hero_side)
                        vec_scale_to_length(work.b.touch.push, &moby->rot_row0, 1.0f);
                    else
                        vec_scale_to_length(work.b.touch.push, &moby->rot_row0, -1.0f);
                    record_moby_hit(g_hero.moby, work.b.touch.push);
                    if (help_records[HELP_RECORD_FORCEFIELD_GENERATOR].count == 0 && vars->cooldown == 0)
                        COUNT_FIELD_TOUCH(vars)
                }
            } else {
                ApproachValue(&vars->brightness, 0.0f, (frame_time = g_frame_time) + frame_time);
            }
            if (vars->brightness != 0.0f)
                AddDrawCallback(draw_beam_barrier_segments, moby);
            if (help_records[HELP_RECORD_FORCEFIELD_GENERATOR].count == 0) {
                if (vars->cooldown == 0) {
                    HitMessage *hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
                    if (hit != 0) {
                        COUNT_FIELD_TOUCH(vars)
                    }
                }
                moby->hit_slot = MOBY_NO_HIT;
                if (vars->touches >= 3)
                    help_request(HELP_FORCEFIELD_GENERATOR, HELP_RECORD_FORCEFIELD_GENERATOR);
            }
            {
                int is_off = 1;
                int no_bot = 1;
                Moby *mobys = blarg_mobys;
                int source_index;
                for (source_index = 0; source_index < FORCE_FIELD_SOURCES; source_index++) {
                    int number = vars->sources[source_index];
                    if (number >= 0) {
                        Moby *source = &mobys[number];
                        if (source->oclass == MOBY_CLASS_BOT_DEVICE) {
                            if (source->state != BOT_LOCK_FILLED)
                                is_off = 0;
                            else
                                no_bot = 0;
                        } else if (source->command == 0) { /* the holder still has its sphere */
                            is_off = 0;
                        }
                    }
                }
                if (!is_off)
                    return;
                moby->collision = 0;
                moby->state = FORCE_FIELD_BURSTS;
                {
                    int voice = vars->voice;
                    if (voice != -1) {
                        VoicePoolRow *row = VOICE_ROW(voice);
                        if (row->owner == moby && row->state != VOICE_FREE)
                            Sound_StopSlot(voice);
                    }
                    vars->voice = -1;
                }
                Moby_PlaySound(1, 0, moby);
                /* The player knows now how it is done, but not when a bot did it. Only the count depends on that. */
                if (no_bot)
                    COUNT_USE(help_records[HELP_RECORD_FORCEFIELD_GENERATOR])
            }
            return;
        }
        case FORCE_FIELD_BURSTS: {
            int spark;

            euler_to_matrix(work.a.matrix, &moby->rot);
            set_scale_matrix(work.b.segment, l06_beam_barrier_transform_scale);
            i = 0;
            pos = (float *)(&moby->pos);
            multiply_matrix(work.a.matrix, work.a.matrix, work.b.segment);
            along = work.b.segment[1];
            do {
                spark = 20 - 1;
                euler_to_matrix(work.b.segment, l06_beam_barrier_segment_euler_rotations[i]);
                next = i + 1;
                multiply_matrix(work.b.segment, work.a.matrix, work.b.segment);
                transform_vector(work.center, l06_beam_barrier_segment_local_offsets[i], work.a.matrix);
                FastVecAdd(work.b.segment[3], work.center, pos);
                work.b.segment[3][3] = 1.0f;
                do {
                    distance = randf_sym(0.0f, l06_beam_barrier_strand_length * 0.5f);
                    vec_scale_to_length(work.place, along, distance);
                    FastVecAdd(work.place, work.place, work.b.segment[3]);
                    mix = random_float_between(0.0f, 1.0f);
                    color = FastTweenColor(beam_barrier_burst_color_from_gp, beam_barrier_burst_color_to_gp, mix);
                    size = random_float_between(beam_barrier_burst_scale_min_gp, beam_barrier_burst_scale_max_gp);
                    ticks = random_float_between((float)beam_barrier_burst_lifetime_min_frames_gp,
                                                 (float)beam_barrier_burst_lifetime_max_frames_gp);
                    n = truncate_float_to_s32(ticks);
                    time = g_frame_time;
                    random_vector(work.drift, beam_barrier_burst_drift_min_speed_gp * time,
                                  beam_barrier_burst_drift_max_speed_gp * time);
                    life = (unsigned char)scale_ticks(n);
                    fade = (unsigned char)random_integer_below(255);
                    spawn_fading_glow_particle(work.place, work.drift, color, size, life, fade, 0);
                    spark = spark - 1;
                } while (spark >= 0);
                i = next;
            } while (i < FIELD_SEGMENTS);
            moby->state = FORCE_FIELD_GONE;
            return;
        }
        case FORCE_FIELD_GONE:
            DeleteMoby(moby);
            return;
    }
}

/* The four fields of the GS register ALPHA. */
extern int l06_beam_barrier_gs_alpha_a_selector SDATA(l06_beam_barrier_gs_alpha_a_selector);
extern int l06_beam_barrier_gs_alpha_b_selector SDATA(l06_beam_barrier_gs_alpha_b_selector);
extern int l06_beam_barrier_gs_alpha_c_selector SDATA(l06_beam_barrier_gs_alpha_c_selector);
extern int l06_beam_barrier_gs_alpha_d_selector SDATA(l06_beam_barrier_gs_alpha_d_selector);
extern int beam_barrier_strand_color SDATA(beam_barrier_strand_color);
extern int l06_beam_barrier_strand_color_at_ends SDATA(l06_beam_barrier_strand_color_at_ends);
extern float beam_barrier_texture_u_step_gp SDATA(beam_barrier_texture_u_step_gp);
extern float l06_beam_barrier_texture_u_phase SDATA(l06_beam_barrier_texture_u_phase);

/* What blarg_draw_strand_strip needs to draw the four strands. */
struct StrandStrip {
    s32 life; /* 0x00 */
    s32 fade_ticks; /* 0x04 */
    s32 *timers; /* 0x08 */
    s32 color; /* 0x0C: when the timer is at fade_ticks */
    s32 color_at_ends; /* 0x10: when the timer is at life and at 0 */
    s32 point_count; /* 0x14: of a strand */
    Vec4 *points; /* 0x18 */
    f32 u_step; /* 0x1C: of the texture, from point to point */
    f32 u_start; /* 0x20 */
};

/*
 * Draws a force field: the four strands at each of the nine places, with a texture that runs along them.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002b4770.c, FUN_L06_002f6dd0.
 */
void draw_beam_barrier_segments(Moby *moby) {
    float ring_matrix[4][4];
    float scale_matrix[4][4];
    float segment_matrix[FIELD_SEGMENTS][4][4];
    float offset[4];
    struct StrandStrip strip;
    struct ForceFieldVars *vars = (struct ForceFieldVars *)moby->pvars;
    float (*matrix)[4];
    float *rotation;
    float *place;
    float *translation;
    float (*first_matrix)[4];
    struct StrandStrip *strip_p;
    unsigned int color;
    int life, fade_ticks, color_2;
    Vec4 *points;
    int *timers;
    float u_step, u_start;
    int i;
    int j;

    euler_to_matrix(ring_matrix, &moby->rot);
    set_scale_matrix(scale_matrix, l06_beam_barrier_transform_scale);
    multiply_matrix(ring_matrix, ring_matrix, scale_matrix);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(14));
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_ALPHA, (long)l06_beam_barrier_gs_alpha_a_selector |
                                        ((long)l06_beam_barrier_gs_alpha_b_selector << 2) |
                                        ((long)l06_beam_barrier_gs_alpha_c_selector << 4) |
                                        ((long)l06_beam_barrier_gs_alpha_d_selector << 6) | 0x8000000000L);
    queue_strip_vu_state();
    first_matrix = segment_matrix[0];
    strip_p = &strip;
    rotation = l06_beam_barrier_segment_euler_rotations[0];
    place = l06_beam_barrier_segment_local_offsets[0];
    translation = segment_matrix[0][3];
    matrix = first_matrix;
    for (i = FIELD_SEGMENTS - 1; i >= 0; i--) {
        euler_to_matrix(matrix, rotation);
        rotation += 4;
        multiply_matrix(matrix, ring_matrix, matrix);
        transform_vector(offset, place, ring_matrix);
        place += 4;
        FastVecAdd(translation, offset, &moby->pos);
        matrix[3][3] = 1.0f;
        matrix += 4;
        translation += 16;
    }
    /* The strands come and go through their alpha. */
    color = FastTweenColor(beam_barrier_strand_color & 0xFFFFFF, beam_barrier_strand_color, vars->brightness);
    life = beam_barrier_strand_life;
    points = l06_beam_barrier_strand_local_points[0];
    fade_ticks = beam_barrier_strand_fade_ticks;
    color_2 = l06_beam_barrier_strand_color_at_ends;
    u_step = beam_barrier_texture_u_step_gp;
    u_start = l06_beam_barrier_texture_u_phase;
    timers = beam_barrier_strand_timers;
    strip.life = life;
    strip.timers = timers;
    strip.fade_ticks = fade_ticks;
    strip.color = color;
    strip.color_at_ends = color_2;
    strip.u_step = u_step;
    strip.u_start = u_start;
    strip.point_count = FIELD_POINTS;
    strip.points = points;
    matrix = first_matrix;
    for (j = FIELD_SEGMENTS - 1; j >= 0; j--) {
        blarg_draw_strand_strip(strip_p, matrix);
        matrix += 4;
    }
}

extern float beam_barrier_rotation_x_speed_degrees_gp SDATA(beam_barrier_rotation_x_speed_degrees_gp);
extern float beam_barrier_render_phase_speed_gp SDATA(beam_barrier_render_phase_speed_gp);
extern float beam_barrier_class_scale_multiplier_gp SDATA(beam_barrier_class_scale_multiplier_gp);
extern float beam_barrier_strand_jitter_max_speed_gp SDATA(beam_barrier_strand_jitter_max_speed_gp);

/*
 * Turns the ring and moves the strands. A new strand is straight, and each of its points drifts another way, which is
 * the average of three random ones so that neighbours stay near each other. The two ends do not move.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002b4770.c, FUN_L06_002f7000.
 */
void animate_beam_barrier_strands(Moby *moby) {
    Vec4 jitter[30];
    float along;
    float step;
    float phase;
    int i;
    int j;
    int k;

    moby->rot.x = FastAddRots(moby->rot.x, beam_barrier_rotation_x_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
    phase = l06_beam_barrier_texture_u_phase + beam_barrier_render_phase_speed_gp * g_frame_time;
    moby->scale = moby->pclass->scale * beam_barrier_class_scale_multiplier_gp;
    l06_beam_barrier_texture_u_phase = phase;
    if (phase > 1.0f) {
        l06_beam_barrier_texture_u_phase = phase - 1.0f;
    }
    step = l06_beam_barrier_strand_length / FIELD_POINTS;
    along = -(l06_beam_barrier_strand_length * 0.5f);
    for (i = 0; i < FIELD_STRANDS; i++) {
        if (beam_barrier_strand_timers[i] == 0) {
            for (k = 0; k < FIELD_POINTS; k++) {
                set_vec_to_origin_point(&l06_beam_barrier_strand_local_points[i][k]);
                l06_beam_barrier_strand_local_points[i][k].f[1] = along;
                random_vector(&jitter[k], 0.0f, beam_barrier_strand_jitter_max_speed_gp * g_frame_time);
                along += step;
            }
            for (k = 1; k < FIELD_POINTS - 1; k++) {
                FastVecAdd(&l06_beam_barrier_strand_point_drifts[i][k], &jitter[k - 1], &jitter[k]);
                FastVecAdd(&l06_beam_barrier_strand_point_drifts[i][k], &l06_beam_barrier_strand_point_drifts[i][k],
                           &jitter[k + 1]);
                FastVecScale(&l06_beam_barrier_strand_point_drifts[i][k], &l06_beam_barrier_strand_point_drifts[i][k],
                             0.333f);
            }
            beam_barrier_strand_timers[i] = beam_barrier_strand_life;
        } else {
            for (j = 1; j < FIELD_POINTS - 1; j++) {
                FastVecAdd(&l06_beam_barrier_strand_local_points[i][j], &l06_beam_barrier_strand_local_points[i][j],
                           &l06_beam_barrier_strand_point_drifts[i][j]);
            }
            beam_barrier_strand_timers[i]--;
        }
    }
}

/* ---- Alien snapper ---- */

/* The pvars of an alien snapper (MOBY_CLASS_ALIEN_SNAPPER). */
struct SnapperVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade color; /* 0x060 */
    Knockback knock; /* 0x070 */
    MobyWalk walk; /* 0x0D0 */
    TargetLock lock; /* 0x120 */
    Vec4f home; /* 0x170: where it goes when it has no target */
    u8 pad_180[16];
    f32 turn_velocity; /* 0x190 */
    f32 chase_offset; /* 0x194: a random angle up to the next field; nothing reads it */
    f32 max_chase_offset; /* 0x198: degrees */
    u8 pad_19C[4];
    f32 search_range; /* 0x1A0: a target must be this near to its home */
    f32 walk_speed; /* 0x1A4: per second */
    s32 timer; /* 0x1A8 */
    s32 taunted_timer; /* 0x1AC: ticks for which it still goes to the Taunter */
    s32 path; /* 0x1B0: the border that it does not leave */
    s32 starts_awake; /* 0x1B4: does not go through SNAPPER_SLEEPS; all of the retail level are so */
    s32 max_wait; /* 0x1B8: frames before it goes after a target that it sees */
    s32 jump_cuboid; /* 0x1BC: where it lands when it comes out of its hiding place */
    s32 hero_cuboid; /* 0x1C0: it hides until the hero is in here, -1: it does not hide */
    f32 border_distance; /* 0x1C4: how near to the border it goes to the Taunter, random */
    f32 glow_phase; /* 0x1C8: an angle */
    s32 guards; /* 0x1CC: it stands still, bites who comes near and no hit throws it */
    u8 pad_1D0[16];
    Manip manip; /* 0x1E0: makes its joint 1 bigger */
};

/* Moby.state of an alien snapper; MOBY_STATE_ASLEEP is one more. */
enum {
    SNAPPER_SETUP = 0,
    SNAPPER_SLEEPS = 1, /* until the hero stands before it or touches it, or another of its group wakes or is hurt */
    SNAPPER_WAKES = 2, /* the first of a group in the next frame, the others after a random time up to 20 */
    SNAPPER_HIDES = 3, /* cannot be hurt, until the hero is in its cuboid */
    SNAPPER_LEAVES_HIDING = 4,
    SNAPPER_JUMPS = 5,
    SNAPPER_AT_HOME = 6,
    SNAPPER_SEES_TARGET = 7,
    SNAPPER_CHASES = 8,
    SNAPPER_FOLLOWS_TAUNTER = 9,
    SNAPPER_AT_BORDER = 10, /* as near to the Taunter as it can get */
    SNAPPER_BITES = 11,
    SNAPPER_GOES_HOME = 12,
    SNAPPER_BACKS_OFF = 13, /* after a hit */
    SNAPPER_THROWN = 14, /* by a hit; when it lands outside its border it is deleted */
    SNAPPER_GUARDS = 15,
    SNAPPER_GUARD_BITES = 16,
    SNAPPER_DIES = 17
};

/* Animations of an alien snapper. */
enum {
    SNAPPER_ANIM_SLEEP = 0,
    SNAPPER_ANIM_WALK = 1,
    SNAPPER_ANIM_STAND = 2,
    SNAPPER_ANIM_WAKE = 3,
    SNAPPER_ANIM_BITE = 4,
    SNAPPER_ANIM_TAUNTED = 5,
    SNAPPER_ANIM_LEAP = 6, /* before it jumps */
    SNAPPER_ANIM_JUMP = 7,
    SNAPPER_ANIM_THROWN = 9,
    SNAPPER_ANIM_DIE = 10
};

/* The classes of the pieces that are left of it: one each of PIECE_A and the class after it, up to five of PIECE_B. */
#define SNAPPER_PIECE_A 1696
#define SNAPPER_PIECE_B 1695

/* MobyBlendAnimation, unless it plays that animation already. */
#define BLEND_TO_ANIM(moby, anim, frame, frames)               \
    if ((moby)->next_seq != (anim)) {                          \
        MobyBlendAnimation((moby), (anim), (frame), (frames)); \
    }

extern float alien_snapper_scale SDATA(alien_snapper_scale);
extern float l06_alien_snapper_gravity SDATA(l06_alien_snapper_gravity); /* per second, per second */
extern float l06_alien_snapper_bite_approach_radius SDATA(l06_alien_snapper_bite_approach_radius);
extern float l06_alien_snapper_max_home_distance SDATA(l06_alien_snapper_max_home_distance);
extern float l06_alien_snapper_base_targeting_radius SDATA(l06_alien_snapper_base_targeting_radius);
extern float l06_alien_snapper_retreat_distance_limit SDATA(l06_alien_snapper_retreat_distance_limit);
extern int l06_alien_snapper_retreat_bite_override_enabled SDATA(l06_alien_snapper_retreat_bite_override_enabled);
extern int l06_alien_snapper_retreat_bite_start_frame SDATA(l06_alien_snapper_retreat_bite_start_frame);

extern void update_alien_snapper_hit_response_and_targeting(Moby *moby);
extern void alien_snapper_wake_group(Moby *moby);
extern float compute_alien_snapper_target_gap_angle(Moby *moby);

/*
 * An alien snapper: a crab that chases the hero and bites, but stays inside the border of its path. It can sleep until
 * they stand before it or touch it; those of the retail level are all awake from the start or hide (measured). The
 * snappers of a group wake together, and attack from different sides.
 */
void alien_snapper_update(Moby *moby) {
    struct SnapperVars *vars = (struct SnapperVars *)moby->pvars;
    Moby *target;
    float distance;
    float side;
    float old_yaw;
    int start_frame;
    union {
        struct {
            HitInfo hit; /* kind, strength and source_class are never set: they are what was on the stack */
            float unused[4]; /* a weaker push, which nothing reads */
        } bite;
        struct {
            float way[4]; /* also the place of the explosion */
            float step[4];
            float goal[4];
            float border_point[4];
        } walk;
    } u;
    float mouth[4];

    update_alien_snapper_hit_response_and_targeting(moby);
    apply_big_head_cheat(moby, 1, &vars->manip, 2.3f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, blarg_camera_pos) < 27.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 21;
    }
    target = vars->lock.moby;
    moby->scale = moby->pclass->scale * alien_snapper_scale;
    switch (moby->state) {
        /* Once: its values. Its data say whether it guards, hides, is awake or sleeps. */
        case SNAPPER_SETUP:
            vars->info.weight = 3;
            vars->info.wrench_sound = 1;
            vars->info.health = 4.0f;
            vars->info.max_health = 4;
            vars->info.look_range = truncate_float_to_s32(10.0f);
            vars->info.look_height = truncate_float_to_s32(1.75f * 8.0f);
            moby->flags |= MOBY_TAKES_HITS | MOBY_IS_TARGET;
            qcopy(&vars->home, &moby->pos);
            vars->border_distance = random_float_between(0.0f, 1.0f);
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->walk.radius = truncate_float_to_s32(alien_snapper_scale * 1024.0f);
            vars->walk.height = alien_snapper_scale;
            vars->walk.max_speed = vars->walk_speed * g_frame_time;
            vars->knock.radius = truncate_float_to_s32(0.75f * 1024.0f);
            vars->knock.height = 0.75f;
            vars->knock.gravity = l06_alien_snapper_gravity * g_frame_time_sq;
            vars->knock.unk_3D = 0;
            vars->knock.drag = 0.0005f;
            vars->knock.flags = 9; /* KNOCK_* 1 and 8, of which no reader is known */
            vars->glow_phase = random_angle_radians();
            if (vars->guards != 0) {
                moby->state = SNAPPER_GUARDS;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_STAND, 0, 0)
            } else if (vars->hero_cuboid >= 0) {
                moby->state = SNAPPER_HIDES;
            } else if (vars->starts_awake != 0) {
                moby->state = SNAPPER_WAKES;
                vars->timer = scale_ticks(1);
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_SLEEP, 0, 0)
                if (moby->group != NO_GROUP) {
                    alien_snapper_wake_group(moby);
                }
            } else {
                moby->state = SNAPPER_SLEEPS;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_SLEEP, 0, 0)
                vars->search_range = l06_alien_snapper_base_targeting_radius;
            }
            break;
        /* Sleeps until it has a target. */
        case SNAPPER_SLEEPS:
            if (vars->lock.result != LOCK_NONE) {
                moby->state = SNAPPER_WAKES;
                vars->timer = scale_ticks(1);
                if (moby->group != NO_GROUP) {
                    alien_snapper_wake_group(moby);
                }
            }
            break;
        /* Wakes, and chases a hero that is near, else it stands. */
        case SNAPPER_WAKES:
            if (moby->next_seq == SNAPPER_ANIM_SLEEP) {
                if (vars->timer == 0) { /* another one of the group woke it */
                    vars->timer = truncate_float_to_s32(scale_frames(random_float_between(0.0f, 20.0f)));
                } else if (fast_dec_timer(&vars->timer) != 0) {
                    BLEND_TO_ANIM(moby, SNAPPER_ANIM_WAKE, 0, scale_ticks(10))
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < l06_alien_snapper_base_targeting_radius) {
                    moby->state = SNAPPER_CHASES;
                    vars->chase_offset = random_float_between(vars->max_chase_offset * DEG_TO_RAD,
                                                              -(vars->max_chase_offset * DEG_TO_RAD));
                    BLEND_TO_ANIM(moby, SNAPPER_ANIM_WALK, 0, scale_ticks(10))
                } else {
                    int frame_count = moby->pclass->seqs[SNAPPER_ANIM_STAND]->nframes;

                    moby->state = SNAPPER_AT_HOME;
                    if (moby->next_seq != SNAPPER_ANIM_STAND) {
                        start_frame = random_float_between(0.0f, (float)frame_count - 1.0f);
                        MobyBlendAnimation(moby, SNAPPER_ANIM_STAND, start_frame, scale_ticks(30));
                    }
                }
            }
            break;
        /* Hides until the hero is in its cuboid. */
        case SNAPPER_HIDES:
            if (vars->hero_cuboid >= 0) {
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->hero_cuboid) != 0) {
                    moby->state = SNAPPER_LEAVES_HIDING;
                    BLEND_TO_ANIM(moby, SNAPPER_ANIM_WAKE, 0, scale_ticks(5))
                }
            }
            break;
        /* Comes out, then jumps to its jump_cuboid, which is its home from now on. */
        case SNAPPER_LEAVES_HIDING:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                switch (moby->next_seq) {
                    case SNAPPER_ANIM_WAKE:
                        MobyBlendAnimation(moby, SNAPPER_ANIM_LEAP, 0, scale_ticks(5));
                        break;
                    case SNAPPER_ANIM_LEAP:
                        moby->state = SNAPPER_JUMPS;
                        qcopy(&vars->home, &blarg_cuboids[vars->jump_cuboid].pos);
                        vars->knock.speed = vec_distance_xy(&moby->pos, &vars->home) / (float)scale_ticks(60);
                        vars->knock.rise_speed =
                            get_jump_rise_speed(&moby->pos, &vars->home, 0, vars->knock.speed, -vars->knock.gravity);
                        vars->knock.flags = KNOCK_NO_TURN | 1;
                        vars->knock.unk_3D = 3;
                        InitKnockback(moby, &vars->knock,
                                      fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y), 7, 1, 0);
                        BLEND_TO_ANIM(moby, SNAPPER_ANIM_JUMP, 0, 5)
                        break;
                }
            }
            break;
        /* In the air until it lands. */
        case SNAPPER_JUMPS:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                moby->state = SNAPPER_AT_HOME;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_STAND, 0, 5)
            }
            break;
        /* Stands and turns to the hero. Reacts to a target after a while, to the Taunter at once. */
        case SNAPPER_AT_HOME:
            MobySpringTurn(moby, fast_atan2(vars->lock.pos.f[0] - moby->pos.x, vars->lock.pos.f[1] - moby->pos.y),
                           &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            if (vars->lock.result != LOCK_NONE) {
                moby->state = SNAPPER_SEES_TARGET;
                vars->timer = truncate_float_to_s32(random_float_between(0.0f, (float)vars->max_wait));
            } else if (vars->taunted_timer != 0) {
                moby->state = SNAPPER_FOLLOWS_TAUNTER;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_WALK, 0, scale_ticks(10))
            }
            break;
        /* Runs to the Taunter and bites when it is near. Its border stops it. */
        case SNAPPER_FOLLOWS_TAUNTER: {
            int at_border;

            ApproachValue(&vars->walk.max_speed, vars->walk_speed * g_frame_time, g_frame_time_sq * 6.0f);
            MobySpringTurn(moby, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                           &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            distance = vec_distance_xy(&moby->pos, &target->pos);
            if (l06_alien_snapper_bite_approach_radius < distance) {
                distance = l06_alien_snapper_bite_approach_radius;
            }
            side = compute_alien_snapper_target_gap_angle(moby);
            at_border = 0;
            u.walk.goal[0] = FastCos(side) * distance;
            u.walk.goal[1] = FastSin(side) * distance;
            u.walk.goal[2] = 0.0f;
            FastVecAdd(u.walk.goal, u.walk.goal, &target->pos);
            old_yaw = moby->rot.z;
            moby->rot.z = fast_atan2(u.walk.goal[0] - moby->pos.x, u.walk.goal[1] - moby->pos.y);
            u.walk.way[0] = FastCos(moby->rot.z) * 2.0f;
            u.walk.way[1] = FastSin(moby->rot.z) * 2.0f;
            u.walk.way[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, u.walk.way, u.walk.step, 1.0f);
            moby->rot.z = old_yaw;
            push_point_out_of_path(vars->path, 0.5f, &moby->pos, &moby->pos);
            if (find_path_crossing(vars->path, &moby->pos, &target->pos, u.walk.border_point) != 0 &&
                fast_vec_dist(&moby->pos, u.walk.border_point) < vars->border_distance) {
                at_border = 1;
            }
            if (vars->taunted_timer == 0) {
                moby->state = SNAPPER_GOES_HOME;
            } else if (at_border) {
                moby->state = SNAPPER_AT_BORDER;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_TAUNTED, 0, scale_ticks(10))
            } else if (vec_distance_xy(&moby->pos, &target->pos) < l06_alien_snapper_bite_approach_radius) {
                moby->state = SNAPPER_BITES;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_BITE, 0, scale_ticks(10))
            }
            break;
        }
        /* One round of an animation, then it tries again. */
        case SNAPPER_AT_BORDER:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = SNAPPER_FOLLOWS_TAUNTER;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_WALK, 0, scale_ticks(20))
            }
            break;
        /* A moment before it chases. */
        case SNAPPER_SEES_TARGET:
            if (fast_dec_timer(&vars->timer) != 0) {
                moby->state = SNAPPER_CHASES;
                vars->chase_offset =
                    random_float_between(vars->max_chase_offset * DEG_TO_RAD, -(vars->max_chase_offset * DEG_TO_RAD));
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_WALK, 0, scale_ticks(10))
            }
            break;
        /* Runs to the target, each of a group from another side. Bites within reach, but not a hero who was just
           hurt. Goes home when it is too far from there or has no target. */
        case SNAPPER_CHASES: {
            if (l06_alien_snapper_bite_approach_radius < vec_distance_xy(&moby->pos, &target->pos)) {
                ApproachValue(&vars->walk.max_speed, vars->walk_speed * g_frame_time, g_frame_time_sq * 6.0f);
            } else {
                ApproachValue(&vars->walk.max_speed, 0.0f, g_frame_time_sq * 20.0f);
            }
            MobySpringTurn(moby, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                           &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            distance = vec_distance_xy(&moby->pos, &target->pos);
            if (l06_alien_snapper_bite_approach_radius < distance) {
                distance = l06_alien_snapper_bite_approach_radius;
            }
            side = compute_alien_snapper_target_gap_angle(moby);
            u.walk.goal[0] = FastCos(side) * distance;
            u.walk.goal[1] = FastSin(side) * distance;
            u.walk.goal[2] = 0.0f;
            FastVecAdd(u.walk.goal, u.walk.goal, &target->pos);
            old_yaw = moby->rot.z;
            moby->rot.z = fast_atan2(u.walk.goal[0] - moby->pos.x, u.walk.goal[1] - moby->pos.y);
            u.walk.way[0] = FastCos(moby->rot.z) * 2.0f;
            u.walk.way[1] = FastSin(moby->rot.z) * 2.0f;
            u.walk.way[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, u.walk.way, u.walk.step, 1.0f);
            moby->rot.z = old_yaw;
            push_point_out_of_path(vars->path, 0.5f, &moby->pos, &moby->pos);
            if (l06_alien_snapper_max_home_distance < fast_vec_dist(&moby->pos, &vars->home) ||
                vars->lock.result == LOCK_NONE) {
                moby->state = SNAPPER_GOES_HOME;
            } else if (vec_distance_xy(&moby->pos, &target->pos) < l06_alien_snapper_bite_approach_radius) {
                if (absolute_float(target->pos.z - moby->pos.z) < 1.0f) {
                    struct Hero *hero = &g_hero;

                    if (hero->invulnerable_frames < scale_ticks(10)) {
                        moby->state = SNAPPER_BITES;
                        BLEND_TO_ANIM(moby, SNAPPER_ANIM_BITE, 0, scale_ticks(10))
                    }
                }
            }
            break;
        }
        /* Its mouth hurts from frame 1 to 8. Then it chases. */
        case SNAPPER_BITES:
            MobySpringTurn(moby, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                           &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            if (1.0f < get_moby_anim_frame(moby) && get_moby_anim_frame(moby) < 8.0f) {
                u.bite.unused[0] = FastCos(moby->rot.z) * 0.2f;
                u.bite.unused[1] = FastSin(moby->rot.z) * 0.2f;
                u.bite.unused[2] = 0.0f;
                moby_point_position(moby, 0, mouth);
                u.bite.hit.source = moby;
                u.bite.hit.flags = HIT_HURTS_HERO;
                u.bite.hit.has_push = 1;
                u.bite.hit.damage = 1.0f;
                u.bite.hit.push.f[0] = FastCos(moby->rot.z);
                u.bite.hit.push.f[1] = FastSin(moby->rot.z);
                u.bite.hit.push.f[2] = 0.0f;
                coll_sphere_mobys(mouth, 0.5f, 0, moby, &u.bite.hit);
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = SNAPPER_CHASES;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_WALK, 0, scale_ticks(20))
            }
            break;
        /* Runs backwards from the target for 30 ticks or until it is far enough, then bites. */
        case SNAPPER_BACKS_OFF: {
            ApproachValue(&vars->walk.max_speed, vars->walk_speed * 3.0f * g_frame_time, g_frame_time_sq * 20.0f);
            MobySpringTurn(moby, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                           &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            old_yaw = moby->rot.z;
            /* KEPT: 3.14159f is not DEG(180). */
            moby->rot.z = FastAddRots(fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y), 3.14159f);
            u.walk.way[0] = FastCos(moby->rot.z) * 2.0f;
            u.walk.way[1] = FastSin(moby->rot.z) * 2.0f;
            u.walk.way[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, u.walk.way, u.walk.step, 1.0f);
            moby->rot.z = old_yaw;
            push_point_out_of_path(vars->path, 0.5f, &moby->pos, &moby->pos);
            if (fast_dec_timer(&vars->timer) != 0 ||
                l06_alien_snapper_retreat_distance_limit < fast_vec_dist(&moby->pos, &target->pos)) {
                moby->state = SNAPPER_BITES;
                vars->walk.max_speed = g_frame_time * 5.0f;
                if (l06_alien_snapper_retreat_bite_override_enabled != 0) {
                    BLEND_TO_ANIM(moby, SNAPPER_ANIM_BITE, l06_alien_snapper_retreat_bite_start_frame, scale_ticks(5))
                } else {
                    BLEND_TO_ANIM(moby, SNAPPER_ANIM_BITE, 10, scale_ticks(10))
                }
            }
            break;
        }
        /* Goes home. Chases when it sees a target on the way. */
        case SNAPPER_GOES_HOME: {
            ApproachValue(&vars->walk.max_speed, vars->walk_speed * g_frame_time, g_frame_time_sq * 6.0f);
            MobySpringTurn(moby, fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y),
                           &vars->turn_velocity, 0.05f, 0.3f, g_frame_time * DEG(360));
            u.walk.way[0] = FastCos(moby->rot.z) * 2.0f;
            u.walk.way[1] = FastSin(moby->rot.z) * 2.0f;
            u.walk.way[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, u.walk.way, u.walk.step, 1.0f);
            push_point_out_of_path(vars->path, 0.5f, &moby->pos, &moby->pos);
            if (fast_vec_dist(&moby->pos, &vars->home) < 1.0f) {
                moby->state = SNAPPER_AT_HOME;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_STAND, 0, scale_ticks(20))
            } else if (vars->lock.result != LOCK_NONE) {
                moby->state = SNAPPER_CHASES;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_WALK, 0, scale_ticks(20))
            }
            break;
        }
        /* Stands in one place and turns to the hero. Bites within 4. */
        case SNAPPER_GUARDS: {
            struct Hero *hero = &g_hero;

            SteerAngleWithVelocity(
                &moby->rot.z, fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y),
                &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360), g_frame_time * DEG(720));
            if (vec_distance_xy(&moby->pos, &hero->motion.pos) < 4.0f) {
                moby->state = SNAPPER_GUARD_BITES;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_BITE, 0, scale_ticks(20))
            }
            break;
        }
        /* As SNAPPER_BITES, but on its place, and also along the line from its mouth to its body. */
        case SNAPPER_GUARD_BITES: {
            struct Hero *hero = &g_hero;

            SteerAngleWithVelocity(
                &moby->rot.z, fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y),
                &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360), g_frame_time * DEG(720));
            if (1.0f < get_moby_anim_frame(moby) && get_moby_anim_frame(moby) < 8.0f) {
                u.bite.unused[0] = FastCos(moby->rot.z) * 0.2f;
                u.bite.unused[1] = FastSin(moby->rot.z) * 0.2f;
                u.bite.unused[2] = 0.0f;
                moby_point_position(moby, 0, mouth);
                u.bite.hit.source = moby;
                u.bite.hit.flags = HIT_HURTS_HERO;
                u.bite.hit.has_push = 1;
                u.bite.hit.damage = 1.0f;
                u.bite.hit.push.f[0] = FastCos(moby->rot.z);
                u.bite.hit.push.f[1] = FastSin(moby->rot.z);
                u.bite.hit.push.f[2] = 0.0f;
                coll_sphere_mobys(mouth, 0.5f, 0, moby, &u.bite.hit);
                coll_line(mouth, &moby->pos, 0, moby, &u.bite.hit);
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = SNAPPER_GUARDS;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_STAND, 0, scale_ticks(20))
            }
            break;
        }
        /* Thrown by a hit. Then it backs off. */
        case SNAPPER_THROWN:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_HIT_GROUND)) {
                LevelPath *border = blarg_paths[vars->path];

                if (point_in_path_xy(&moby->pos, border->points, border->count) == 0) {
                    /* It counts as dead for the Alien Queen, but without SetDeathBits it gives no bolts and is there
                       again on the next visit. */
                    DeleteMoby(moby);
                    break;
                }
                moby->state = SNAPPER_BACKS_OFF;
                moby->anim_speed = 1.0f;
                BLEND_TO_ANIM(moby, SNAPPER_ANIM_WALK, 0, scale_ticks(20))
                vars->timer = scale_ticks(30);
            }
            push_point_out_of_path(vars->path, 0.5f, &moby->pos, &moby->pos);
            break;
        /* Thrown by the last hit. Then it bursts. */
        case SNAPPER_DIES:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_ANIM_ENDED) {
                qcopy(u.walk.way, &moby->pos);
                spawn_small_gold_explosion(moby, u.walk.way, -1, 1.5f, 10.0f);
                spawn_moby_break_fragments(moby, SNAPPER_PIECE_A, 2, SNAPPER_PIECE_B, 1, 5, 2);
                DeleteMoby(moby);
            } else if (moby->pos.z < 2.0f) {
                DeleteMoby(moby);
            }
            break;
    }
}

extern int blarg_frame_count SDATA(blarg_frame_count);
extern float alien_snapper_glow_phase_speed_degrees_gp SDATA(alien_snapper_glow_phase_speed_degrees_gp);
extern int l06_alien_snapper_glow_gray_color SDATA(l06_alien_snapper_glow_gray_color);
extern int l06_alien_snapper_glow_tinted_color SDATA(l06_alien_snapper_glow_tinted_color);

/*
 * What a snapper does in each state: it takes hits, glows and looks for a target. Another snapper cannot hurt it. It
 * also hurts mobys, but not the hero, that stand in its way while it walks.
 */
void update_alien_snapper_hit_response_and_targeting(Moby *moby) {
    struct SnapperVars *vars = (struct SnapperVars *)moby->pvars;
    int result;
    float damage;
    HitMessage *hit;
    int response;

    if (vars->info.taunter != 0) {
        vars->taunted_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    fast_dec_timer(&vars->taunted_timer);
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit != 0 && hit->source != 0 && ((Moby *)hit->source)->oclass == MOBY_CLASS_ALIEN_SNAPPER) {
        hit = 0;
    }
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);

    if (result != HIT_RESULT_NONE && moby->state != SNAPPER_DIES && moby->state != SNAPPER_HIDES) {
        vars->info.health = vars->info.health - damage;
        if (moby->group != NO_GROUP) {
            alien_snapper_wake_group(moby);
        }
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        } else if (vars->guards != 0) {
            response = HIT_IGNORED;
            vars->color.color[0] = 250;
        }

        switch (response) {
            case HIT_NOTHING:
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                moby->state = SNAPPER_THROWN;
                vars->knock.speed = g_frame_time + g_frame_time;
                vars->knock.rise_speed = g_frame_time;
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 8.5f;
                InitKnockback(moby, &vars->knock, fast_atan2(hit->push.f[0], hit->push.f[1]), SNAPPER_ANIM_THROWN, 1,
                              0);
                vars->color.color[0] = 250;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                moby->state = SNAPPER_DIES;
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knock.speed = g_frame_time * 8.0f;
                vars->knock.rise_speed = g_frame_time * 5.0f;
                vars->knock.top_anim_time = 7.5f;
                vars->knock.land_anim_time = 14.5f;
                InitKnockback(moby, &vars->knock, fast_atan2(hit->push.f[0], hit->push.f[1]), SNAPPER_ANIM_DIE, 1, 0);
                vars->color.color[0] = 250;
                SetDeathBits(moby, 0, -1);
                break;
            case HIT_IGNORED:
                break;
        }
        StartColorFade(moby, &vars->color);
    }

    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color);
    switch (moby->state) {
        case SNAPPER_CHASES:
        case SNAPPER_FOLLOWS_TAUNTER:
        case SNAPPER_GOES_HOME:
        case SNAPPER_BACKS_OFF:
            if (blarg_frame_count % 4 == (((int)moby >> 8) & 3)) {
                MobySphereHitDirectional((int)moby, 0.7f, &moby->pos, HIT_FROM_MOBY, 0.9f, 1.0f, HIT_KIND_WRENCH, 1, 0);
            }
            break;
    }
    vars->glow_phase =
        FastAddRots(vars->glow_phase, alien_snapper_glow_phase_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
    moby->glow_color = FastTweenColor(l06_alien_snapper_glow_gray_color, l06_alien_snapper_glow_tinted_color,
                                      (FastSin(vars->glow_phase) + 1.0f) * 0.5f);

    if (vars->taunted_timer != 0) {
        vars->search_range = l06_alien_snapper_base_targeting_radius + 6.0f;
    } else if (moby->state == SNAPPER_SLEEPS) {
        if (moby == (Moby *)g_hero.moby_ahead || moby == (Moby *)g_hero.coll_hit_moby) {
            vars->search_range = 6.0f;
        } else {
            vars->search_range = 0.0f;
        }
    } else {
        vars->search_range = l06_alien_snapper_base_targeting_radius;
    }

    if (FindNearestEligibleMoby(vars->search_range, moby, &vars->lock, 0, 0, blarg_paths[vars->path]->points,
                                blarg_paths[vars->path]->count) != LOCK_NONE) {
        if (vars->search_range < vec_distance_xy(&vars->home, &vars->lock) ||
            3.0f < absolute_float(moby->pos.z - vars->lock.pos.f[2])) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
}
/* A snapper woke up or was hurt: the others of its group wake too. */
void alien_snapper_wake_group(Moby *moby) {
    short *group = blarg_moby_groups[moby->group];
    if (group != 0) {
        short *p = group;
        do {
            Moby *member = GROUP_MOBY_SUM(p);
            if (member->state == SNAPPER_SLEEPS) {
                member->state = SNAPPER_WAKES;
            }
        } while (*p++ >= 0);
    }
}

extern float alien_snapper_gap_angle_limit_degrees_gp SDATA(alien_snapper_gap_angle_limit_degrees_gp);

/*
 * From which side of its target a snapper attacks, as an angle around the target. It is in the middle between its two
 * neighbours: the others of the group that chase too, or are nearer to the target.
 */
float compute_alien_snapper_target_gap_angle(Moby *moby) {
    Moby *target = ((struct SnapperVars *)moby->pvars)->lock.moby;
    float left, right, own, distance, unused[3];
    short *p;
    if (moby->group == NO_GROUP) {
        return fast_atan2(moby->pos.x - target->pos.x, moby->pos.y - target->pos.y);
    }
    right = -(alien_snapper_gap_angle_limit_degrees_gp * DEG_TO_RAD);
    left = alien_snapper_gap_angle_limit_degrees_gp * DEG_TO_RAD;
    own = fast_atan2(moby->pos.x - target->pos.x, moby->pos.y - target->pos.y);
    distance = fast_vec_dist(&target->pos, &moby->pos);
    unused[0] = FastCos(own) * 2.0f;
    unused[1] = FastSin(own) * 2.0f;
    unused[2] = 0.0f;
    FastVecAdd(unused, unused, &g_hero.motion.pos);
    p = blarg_moby_groups[moby->group];
    if (p == 0) {
        return 0.0f;
    }
    do {
        int number = *(unsigned short *)p & 0x7FFF;
        Moby *other = (Moby *)(number * sizeof(Moby) + (int)blarg_mobys);
        if (other->state == SNAPPER_CHASES || fast_vec_dist(&other->pos, &target->pos) < distance) {
            float angle =
                fast_atan2(blarg_mobys[number].pos.x - target->pos.x, blarg_mobys[number].pos.y - target->pos.y);
            float from_own = FastSubRots(angle, own);
            if (from_own > 0.0f && from_own < left) {
                left = from_own;
            } else if (from_own < 0.0f && from_own > right) {
                right = from_own;
            }
        }
    } while (*p++ >= 0);
    return FastAddRots(FastAddRots(right, FastDiffRots(left, right) * 0.5f), own);
}

/* Takes the mobys of a group out of the level until moby_group_wake: hidden, without collision and not a target. */
void moby_group_sleep(int group) {
    short *p = blarg_moby_groups[group];
    if (p != 0) {
        do {
            Moby *moby = GROUP_MOBY(p);
            unsigned short flags = moby->flags;
            moby->state = MOBY_STATE_ASLEEP;
            flags |= MOBY_HIDDEN;
            moby->collision = 0;
            flags &= 0xFFFF & ~MOBY_IS_TARGET;
            moby->flags = flags;
        } while (*p++ >= 0);
    }
}

/* Lets the mobys of a group that moby_group_sleep took out start from their first state. */
void moby_group_wake(int group) {
    short *p = blarg_moby_groups[group];
    if (p != 0) {
        do {
            Moby *moby = GROUP_MOBY_SUM((unsigned short *)p);
            if (moby->state == MOBY_STATE_ASLEEP) {
                unsigned short flags = moby->flags;
                moby->state = 0;
                flags &= 0xFFFF & ~MOBY_HIDDEN;
                flags |= MOBY_IS_TARGET;
                moby->collision = moby->pclass->collision;
                moby->flags = flags;
            }
        } while (*p++ >= 0);
    }
}

/* ---- Alien Queen ---- */

/* The pvars of the Alien Queen (MOBY_CLASS_ALIEN_QUEEN). */
struct AlienQueenVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020: velocity.z is how she falls in */
    ColorFade color; /* 0x060 */
    TargetLock lock; /* 0x070 */
    Vec4f home; /* 0x0C0 */
    Vec3f middle; /* 0x0D0: of the arena */
    f32 radius; /* 0x0DC: at which she circles around it */
    f32 turn_velocity; /* 0x0E0 */
    u8 pad_0E4[4];
    f32 speed; /* 0x0E8: per frame */
    s32 path; /* 0x0EC: the border of the arena */
    s32 frog_group; /* 0x0F0 */
    s32 snapper_group; /* 0x0F4 */
    s32 hero_cuboid; /* 0x0F8: where the hero stands in the scenes, and starts again after she is dead */
    s32 entry_door; /* 0x0FC: iris doors */
    s32 exit_door; /* 0x100: to Fred */
    s32 panel_group; /* 0x104: the bridge panels */
    s32 hero_path; /* 0x108: the hero cannot leave it in the fight, -1 none */
    s32 hud_element; /* 0x10C: her health, -1 not shown */
    s32 hud_value; /* 0x110 */
    s32 path_count; /* 0x114: of the border; its own count is 0 in the scenes, so that it holds nobody */
    f32 camera_blend; /* 0x118: 0 before her, 1 behind the hero */
    f32 camera_velocity; /* 0x11C */
    s32 timer; /* 0x120 */
    u8 pad_124[4];
    f32 glow_phase; /* 0x128: an angle */
    /* 0x12C: with fades_out the ticks until the picture is black and the scene starts; without it, it counts up to 10
       while the picture comes back, and stays there or higher when there is nothing to fade. */
    s32 fade_timer;
    Manip manip; /* 0x130 */
    s32 fades_out; /* 0x170: the picture goes black before a scene */
    f32 health_floor; /* 0x174: her health cannot fall below it while fades_out */
    s32 used_item; /* 0x178: the hero used another item than the wrench: no skill point */
};

/* Moby.state of the Alien Queen. */
enum {
    QUEEN_SETUP = 0,
    QUEEN_WAITS = 1, /* above the arena, for Ratchet */
    QUEEN_FALLS_IN = 2, /* the scene at the start */
    QUEEN_CALLS_FROGS = 3, /* the scene at 20 health */
    QUEEN_FROG_STAGE = 4, /* circles until all frogs are dead */
    QUEEN_CALLS_SNAPPERS = 5, /* the scene at 10 health */
    QUEEN_SNAPPER_STAGE = 6, /* circles until all snappers are dead */
    QUEEN_STANDS = 7, /* until there is a target */
    QUEEN_CHASES = 8,
    QUEEN_WINDS_UP = 9,
    QUEEN_BITES = 10,
    QUEEN_ROARS = 11,
    QUEEN_CIRCLES = 12, /* keeps away from the hero for a while */
    QUEEN_GOES_HOME = 13,
    QUEEN_DIES = 14,
    QUEEN_DEAD = 15 /* hidden: releases camera 18 if there is one, and is deleted in the next scene */
};

/* Animations of the Alien Queen. */
enum {
    QUEEN_ANIM_CIRCLE = 0,
    QUEEN_ANIM_STAND = 1,
    QUEEN_ANIM_WALK = 3,
    QUEEN_ANIM_WIND_UP = 4,
    QUEEN_ANIM_BITE = 5,
    QUEEN_ANIM_ROAR = 6,
    QUEEN_ANIM_FALL = 8,
    QUEEN_ANIM_LAND = 9,
    QUEEN_ANIM_DIE = 10
};

#define QUEEN_HEALTH 30.0f
/* The classes of the pieces that are left of her: one, and six of three classes from here on. */
#define QUEEN_PIECE_A 1698
#define QUEEN_PIECES_B 1699
#define QUEEN_FROGS_AT 20.0f /* health at which the frogs come */
#define QUEEN_SNAPPERS_AT 10.0f
#define QUEEN_HUD_SCALE 16.0f /* of the HUD meter for one health */
#define QUEEN_HUD_MAX 495 /* 30 * 16, and 15 so that it rounds up (assumed) */
#define QUEEN_HUD_ELEMENT (HUD_SLOT_METER | HUD_KEEP_VISIBLE)
#define QUEEN_FALL_HEIGHT 17.5f
#define QUEEN_CHASE_TICKS 1200 /* she chases for this long, then circles */

/* MobyTargetInfo.morph: 1 lets the Morph-o-Ray change the moby, which sets it to 2 and leaves the rest to the moby. */
#define MORPH_ALLOWED 1
#define MORPH_DONE 2

/* The skill point for killing her with the wrench only. */
#define QUEEN_SKILL_POINT 10

/* The cameras of the level (camera_selection_records); blarg_camera_present_flags is 0 for a row that is not used. */
#define CAMERA_SLOTS 48
#define CAMERA_ID_BOSS 18 /* the camera of the boss fight, as on Veldin at the end */

extern int blarg_camera_present_flags[];
extern Camera blarg_cameras[];
extern unsigned char gSkillPoints[];
extern int alien_queen_head_joint SDATA(alien_queen_head_joint); /* the joint that is made bigger */
/* Speeds are per second. */
extern float alien_queen_walk_speed SDATA(alien_queen_walk_speed);
extern float alien_queen_movement_acceleration_gp SDATA(alien_queen_movement_acceleration_gp);
extern float alien_queen_attack_range SDATA(alien_queen_attack_range);
extern float alien_queen_back_off_range SDATA(alien_queen_back_off_range);
extern float alien_queen_attack_arc SDATA(alien_queen_attack_arc); /* degrees */

extern void update_alien_queen_hit_response_and_recovery(Moby *moby);
extern void alien_queen_drop_frogs(Moby *moby);
extern void start_alien_queen_intro(Moby *moby);
extern int update_alien_queen_intro_camera(Moby *moby);
extern void finish_alien_queen_intro(Moby *moby);
extern int update_alien_queen_first_recovery_camera(Moby *moby);
extern void update_alien_queen_orbit_movement(Moby *moby);

/*
 * The boss of the level, in the arena before Fred's room. She falls in when Ratchet comes. When she has 20 health left
 * she calls frogs, and at 10 snappers; each time she keeps away from the hero until they are dead. In between she
 * chases them, winds up and bites.
 */
void alien_queen_update(Moby *moby) {
    struct AlienQueenVars *vars = (struct AlienQueenVars *)moby->pvars;
    Moby *target;
    float step[4]; /* also the place of the explosion */

    update_alien_queen_hit_response_and_recovery(moby);
    target = vars->lock.moby;
    apply_big_head_cheat(moby, alien_queen_head_joint, &vars->manip, 1.9f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, blarg_camera_pos) < 45.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 36;
    }
    /* The bar of her health. */
    if (moby->state >= QUEEN_CALLS_FROGS && moby->state <= QUEEN_GOES_HOME) {
        vars->hud_element =
            show_hud_element(QUEEN_HUD_ELEMENT, HUD_NO_ICON, (int)init_hud_counter, (int)Hud_UpdateCounter,
                             (int)draw_segmented_hud_meter_base + 32, (int)&vars->hud_value, QUEEN_HUD_MAX);
    }
    switch (moby->state) {
        /* Once: her values. She hangs above the arena, unseen, and her snappers sleep. */
        case QUEEN_SETUP: {
            LevelPath *path;
            vars->info.health = QUEEN_HEALTH;
            vars->info.max_health = (int)QUEEN_HEALTH;
            vars->info.wrench_sound = 1;
            vars->info.weight = 3;
            vars->info.morph = MORPH_ALLOWED;
            vars->info.look_range = truncate_float_to_s32(14.0f);
            vars->info.look_height = truncate_float_to_s32(2.3f * 8.0f);
            vars->timer = scale_ticks(QUEEN_CHASE_TICKS);
            vars->used_item = 0;
            qcopy(&vars->home, &moby->pos);
            vars->hud_element = -1;
            vars->path_count = blarg_paths[vars->path]->count;
            path = blarg_paths[vars->path];
            lerp_vector(&vars->middle, &path->points[0], &path->points[path->count / 2], 0.5f);
            vars->radius = vec_distance_xy(&vars->home, &vars->middle);
            vars->glow_phase = random_angle_radians();
            vars->fade_timer = scale_ticks(30);
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_TAKES_HITS | MOBY_HIDDEN)) & (0xFFFF & ~MOBY_IS_TARGET);
            moby->pos.z = moby->pos.z + QUEEN_FALL_HEIGHT;
            moby_group_sleep(vars->snapper_group);
            /* Why she is there again for a hero with the Grindboots is not known. */
            if (QUEEN_IS_DEAD != 0 && !GOT_GRINDBOOTS) {
                DeleteMoby(moby);
                return;
            }
            moby->state = QUEEN_WAITS;
            break;
        }
        /* Until Ratchet comes. The picture gets dark, the doors close, and the scene at the start begins. */
        case QUEEN_WAITS:
            if (vars->fades_out == 0) {
                if (vars->lock.result == LOCK_NONE)
                    return;
                if (target->oclass != MOBY_CLASS_RATCHET)
                    return;
                vars->fades_out = 1;
                vars->fade_timer = scale_ticks(10);
                break;
            }
            if (vars->fade_timer != 0)
                return;
            iris_door_close(&blarg_mobys[vars->entry_door]);
            iris_door_close(&blarg_mobys[vars->exit_door]);
            bridge_panels_pull_away(vars->panel_group);
            vars->fades_out = 0;
            moby->state = QUEEN_FALLS_IN;
            moby->collision = moby->pclass->collision;
            moby->flags = (moby->flags | MOBY_IS_TARGET) & (0xFFFF & ~MOBY_HIDDEN);
            BLEND_TO_ANIM(moby, QUEEN_ANIM_FALL, 0, scale_ticks(1))
            start_alien_queen_intro(moby);
            return;
        /* Falls, lands and roars. When the camera of the scene is done she stands. */
        case QUEEN_FALLS_IN: {
            float gravity = g_frame_time_sq * 30.0f;
            moby->pos.z = moby->pos.z + vars->info.velocity.z;
            vars->info.velocity.z = vars->info.velocity.z - gravity;
            if (moby->next_seq == QUEEN_ANIM_FALL) {
                if (absolute_float((moby->pos.z - vars->home.z) / vars->info.velocity.z) <= 6.0f &&
                    moby->next_seq != QUEEN_ANIM_LAND) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_LAND, 0, scale_ticks(5));
                }
            } else {
                if (moby->pos.z < vars->home.z) {
                    moby->pos.z = vars->home.z;
                }
                if (moby->anim_time == 0.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                    if (moby->next_seq == QUEEN_ANIM_LAND) {
                        MobyBlendAnimation(moby, QUEEN_ANIM_ROAR, 0, scale_ticks(30));
                    } else {
                        BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(30))
                    }
                }
            }
            if (update_alien_queen_intro_camera(moby) != 0) {
                moby->state = QUEEN_STANDS;
                finish_alien_queen_intro(moby);
            }
            break;
        }
        /* Roars, and the frogs drop. When the camera is done she circles. */
        case QUEEN_CALLS_FROGS:
            if (moby->next_seq == QUEEN_ANIM_ROAR && moby->anim_time == 0.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                alien_queen_drop_frogs(moby);
            }
            if (update_alien_queen_first_recovery_camera(moby) != 0) {
                moby->state = QUEEN_FROG_STAGE;
                finish_alien_queen_first_recovery(moby);
                return;
            }
            break;
        /* The same with the snappers. */
        case QUEEN_CALLS_SNAPPERS:
            if (moby->next_seq == QUEEN_ANIM_ROAR && moby->anim_time == 0.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                moby_group_wake(vars->snapper_group);
            }
            if (update_alien_queen_second_recovery_camera(moby) != 0) {
                moby->state = QUEEN_SNAPPER_STAGE;
                finish_alien_queen_second_recovery(moby);
            }
            break;
        case QUEEN_FROG_STAGE:
            alien_queen_drop_frogs(moby);
            /* fall through */
        /* Circles until all of them are dead, then chases. */
        case QUEEN_SNAPPER_STAGE:
            update_alien_queen_orbit_movement(moby);
            if ((moby->state == QUEEN_FROG_STAGE && frog_group_is_gone(vars->frog_group) != 0) ||
                (moby->state == QUEEN_SNAPPER_STAGE && count_active_moby_group_members(vars->snapper_group, -1) == 0)) {
                moby->state = QUEEN_CHASES;
                vars->timer = scale_ticks(QUEEN_CHASE_TICKS);
                BLEND_TO_ANIM(moby, QUEEN_ANIM_WALK, 0, scale_ticks(20))
            }
            return;
        /* Until she has a target. */
        case QUEEN_STANDS:
            if (vars->lock.result == LOCK_NONE)
                break;
            moby->state = QUEEN_CHASES;
            if (moby->next_seq == QUEEN_ANIM_WALK)
                break;
            MobyBlendAnimation(moby, QUEEN_ANIM_WALK, 0, scale_ticks(20));
            return;
        /* Walks to the target, or back when it is too near. Winds up when it is in reach and before her. After a
           time she circles. */
        case QUEEN_CHASES: {
            float distance = vec_distance_xy(&moby->pos, &target->pos);
            float turn =
                FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y));
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(180));
            if (turn < DEG(45) && alien_queen_attack_range < distance) {
                ApproachValue(&vars->speed, alien_queen_walk_speed * g_frame_time,
                              alien_queen_movement_acceleration_gp * g_frame_time_sq);
            } else if (distance < alien_queen_back_off_range) {
                ApproachValue(&vars->speed, -(alien_queen_walk_speed * g_frame_time),
                              alien_queen_movement_acceleration_gp * g_frame_time_sq);
            } else {
                ApproachValue(&vars->speed, 0.0f, g_frame_time_sq * 8.0f);
            }
            FastVecSub(step, &target->pos, &moby->pos);
            step[2] = 0.0f;
            vec_scale_to_length(step, step, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, step);
            push_point_out_of_path(vars->path, 1.0f, &moby->pos, &moby->pos);
            if (vars->lock.result == LOCK_NONE) {
                moby->state = QUEEN_GOES_HOME;
                break;
            }
            if (fast_dec_timer(&vars->timer) != 0) {
                vars->timer = scale_ticks(360);
                moby->state = QUEEN_CIRCLES;
                break;
            }
            if (distance < alien_queen_attack_range && turn < alien_queen_attack_arc * DEG_TO_RAD) {
                moby->state = QUEEN_WINDS_UP;
                moby->command = QUEEN_STANDS; /* the state after the bite */
                if (moby->next_seq != QUEEN_ANIM_WIND_UP) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_WIND_UP, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        }
        /* Keeps away for 6 seconds, then roars. */
        case QUEEN_CIRCLES:
            update_alien_queen_orbit_movement(moby);
            if (fast_dec_timer(&vars->timer) != 0) {
                vars->timer = scale_ticks(QUEEN_CHASE_TICKS);
                moby->state = QUEEN_ROARS;
                moby->command = QUEEN_STANDS; /* the state after the roar */
                BLEND_TO_ANIM(moby, QUEEN_ANIM_ROAR, 0, scale_ticks(20))
            }
            return;
        /* One round of the animation, then she bites. */
        case QUEEN_WINDS_UP:
            fast_dec_timer(&vars->timer);
            SteerAngleWithVelocity(&moby->rot.z, moby->rot.z, &vars->turn_velocity, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(360), g_frame_time * DEG(180));
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = QUEEN_BITES;
                if (moby->next_seq != QUEEN_ANIM_BITE) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_BITE, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        /* Seven of her joints hurt from frame 1 to 8. */
        case QUEEN_BITES: {
            HitInfo hit; /* kind, strength and source_class are never set: they are what was on the stack */
            float joint[4];
            fast_dec_timer(&vars->timer);
            if (1.0f < get_moby_anim_frame(moby) && get_moby_anim_frame(moby) < 8.0f) {
                step[0] = FastCos(moby->rot.z) * 0.45f; /* not used here */
                step[1] = FastSin(moby->rot.z) * 0.45f;
                step[2] = 0.0f;
                hit.source = moby;
                hit.flags = HIT_HURTS_HERO;
                hit.damage = 1.0f;
                hit.has_push = 1;
                hit.push.f[0] = FastCos(moby->rot.z);
                hit.push.f[1] = FastSin(moby->rot.z);
                hit.push.f[2] = 0.0f;
                moby_point_position(moby, 0, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 1, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 2, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 3, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 4, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 5, joint);
                coll_sphere_mobys(joint, 1.1f, 0, moby, &hit);
                moby_point_position(moby, 6, joint);
                coll_sphere_mobys(joint, 1.1f, 0, moby, &hit);
                return;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20))
            }
            return;
        }
        /* Then she goes on with the state in Moby.command. */
        case QUEEN_ROARS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20))
            }
            return;
        /* Walks home and stands there, or stands as soon as there is a target. */
        case QUEEN_GOES_HOME: {
            Vec4f *pos = &moby->pos;
            Vec4f *home = &vars->home;
            float distance = vec_distance_xy(pos, home);
            float turn = FastDiffRots(moby->rot.z, fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y));
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(180));
            if (turn < DEG(45)) {
                FastVecSub(step, home, pos);
                step[2] = 0.0f;
                vec_scale_to_length(step, step, alien_queen_walk_speed * g_frame_time);
                FastVecAdd(pos, pos, step);
                push_point_out_of_path(vars->path, 1.0f, pos, pos);
            }
            if (vars->lock.result != LOCK_NONE) {
                moby->state = QUEEN_STANDS;
                break;
            }
            if (distance < 1.0f) {
                moby->state = QUEEN_STANDS;
                if (moby->next_seq != QUEEN_ANIM_STAND) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        }
        /* When the animation is over she explodes and the way out opens. A skill point when used_item was never set. */
        case QUEEN_DIES: {
            unsigned char *skill_points;
            QUEEN_IS_DEAD = 1;
            vars->hud_value = 0;
            moby->update_dist = 255;
            if (vars->info.morph == MORPH_DONE) {
                iris_door_open(&blarg_mobys[vars->exit_door]);
                bridge_panels_put_back(vars->panel_group);
                moby->flags |= MOBY_HIDDEN;
                moby->state = QUEEN_DEAD;
                moby->visible = 0;
                moby->collision = 0;
                if (moby->next_seq != QUEEN_ANIM_STAND) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                    return;
                }
                break;
            }
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED))
                break;
            qcopy(step, &moby->pos);
            step[2] = step[2] + 1.0f;
            spawn_small_gold_explosion(moby, step, -1, 2.0f, 20.0f);
            spawn_moby_break_fragments(moby, QUEEN_PIECE_A, 1, QUEEN_PIECES_B, 3, 6, 2);
            iris_door_open(&blarg_mobys[vars->exit_door]);
            bridge_panels_put_back(vars->panel_group);
            moby->state = QUEEN_DEAD;
            BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20))
            moby->collision = 0;
            moby->visible = 0;
            moby->flags |= MOBY_HIDDEN;
            if (vars->used_item != 0)
                return;
            skill_points = gSkillPoints;
            if (skill_points[QUEEN_SKILL_POINT] != 0)
                return;
            skill_points[QUEEN_SKILL_POINT] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            return;
        }
        /* Gives the camera of the fight back. She is deleted in the next scene, and the way in opens. */
        case QUEEN_DEAD: {
            int i;
            Camera *camera = 0;
            for (i = 0; i < CAMERA_SLOTS; i++) {
                if (blarg_camera_present_flags[i] != 0) {
                    camera = &blarg_cameras[i];
                    if (camera->id == CAMERA_ID_BOSS) {
                        release_moby_camera_control(camera);
                        break;
                    }
                }
            }
            if (blarg_game_mode == GAME_MODE_CUTSCENE) {
                iris_door_open(&blarg_mobys[vars->entry_door]);
                DeleteMoby(moby);
            }
            break;
        }
    }
}

extern short hero_path_constrain_pending NOT_SDA;
extern int pad_held;
extern float alien_queen_glow_phase_speed_degrees_gp SDATA(alien_queen_glow_phase_speed_degrees_gp);
extern int l06_alien_queen_glow_tween_start_color SDATA(l06_alien_queen_glow_tween_start_color);
extern int l06_alien_queen_glow_tween_end_color SDATA(l06_alien_queen_glow_tween_end_color);

/*
 * What the Alien Queen does in each state but the first: she takes hits, starts the next stage of the fight or dies,
 * the picture goes black before a scene and comes back after it, and she looks for a target.
 */
void update_alien_queen_hit_response_and_recovery(Moby *moby) {
    struct AlienQueenVars *vars;
    HitMessage *hit;
    int result;
    float damage;
    int response;
    int timer;
    float health;
    float stage_health;
    LevelPath *path;
    vars = (struct AlienQueenVars *)moby->pvars;
    if (moby->state == QUEEN_SETUP)
        return;
    if ((unsigned int)(moby->state - QUEEN_FROG_STAGE) < QUEEN_DIES - QUEEN_FROG_STAGE && vars->hero_path != -1)
        hero_path_constrain_pending = vars->hero_path;
    vars->hud_value = truncate_float_to_s32(vars->info.health * QUEEN_HUD_SCALE);
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != QUEEN_DIES && moby->state != QUEEN_CALLS_FROGS &&
        moby->state != QUEEN_CALLS_SNAPPERS) {
        if (hit->source != 0) {
            int oclass = ((Moby *)hit->source)->oclass;
            switch (oclass) {
                case MOBY_CLASS_BLASTER_SHOT:
                    damage *= 0.666f;
                    break;
                case MOBY_CLASS_PYROCITOR:
                case MOBY_CLASS_BOMB_121:
                case MOBY_CLASS_FROG:
                    damage *= 1.5f;
                    break;
            }
        }
        vars->info.health -= damage;
        if (vars->fades_out == 0) {
            if (scale_ticks(10) <= vars->fade_timer) {
                health = vars->info.health;
                stage_health = QUEEN_FROGS_AT;
                if (health <= stage_health && health + damage > stage_health)
                    goto start_recovery;
            }
            if (scale_ticks(10) <= vars->fade_timer) {
                health = vars->info.health;
                stage_health = QUEEN_SNAPPERS_AT;
                if (health <= stage_health && health + damage > stage_health) {
                start_recovery:
                    vars->info.health = stage_health;
                    vars->fades_out = 1;
                    vars->health_floor = stage_health;
                    vars->fade_timer = scale_ticks(30);
                }
            }
        } else if (vars->info.health < vars->health_floor) {
            vars->info.health = vars->health_floor;
        }
        /* She only dies when her health is gone. Everything else that a hit can do makes her flash.
           HIT_KILLS_AND_THROWS is not changed here, but only a light target can get it, and she is a heavy one. */
        if (vars->info.health <= 0.0f)
            response = HIT_KILLS;
        else if (response == HIT_KILLS)
            response = HIT_THROWS_FAR;
        switch (response) {
            case HIT_NOTHING:
            case HIT_IGNORED:
            default:
                goto hit_response_done;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->color.color[0] = 200;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS: {
                LevelCuboid *cuboid;
                if (vars->hud_element != -1) {
                    set_hud_element_flags(vars->hud_element, 0);
                    vars->hud_element = -1;
                }
                moby->state = QUEEN_DIES;
                SetDeathBits(moby, 0, -1);
                cuboid = &blarg_cuboids[vars->hero_cuboid];
                set_checkpoint(&cuboid->pos, &cuboid->rot);
                moby->flags &= ~MOBY_IS_TARGET;
                BLEND_TO_ANIM(moby, QUEEN_ANIM_DIE, 0, scale_ticks(10))
                vars->color.color[0] = 250;
                break;
            }
        }
    hit_response_done:
        StartColorFade(moby, &vars->color);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color);
    if ((vars->info.morph & MORPH_DONE) && moby->state != QUEEN_DEAD) {
        if (vars->hud_element != -1) {
            set_hud_element_flags(vars->hud_element, 0);
            vars->hud_element = -1;
        }
        moby->state = QUEEN_DIES;
        return;
    }
    if (moby->state >= QUEEN_FALLS_IN && g_hero.items[0].item_id != ITEM_WRENCH && (pad_held & PAD_CIRCLE))
        vars->used_item = 1;
    timer = vars->fade_timer;
    if (timer != 0 && vars->fades_out != 0) {
        --vars->fade_timer;
        if (vars->fade_timer < scale_ticks(10))
            blarg_fade_level = 1.0f - IntToFloat(vars->fade_timer) / scale_frames(10.0f);
        if (vars->fade_timer == 0 && moby->state != QUEEN_WAITS) {
            if (vars->info.health > QUEEN_SNAPPERS_AT) {
                /* A little less, so that rounding cannot start the same stage again (assumed); below too. */
                vars->info.health = QUEEN_FROGS_AT - 0.1f;
                moby->state = QUEEN_CALLS_FROGS;
                vars->fades_out = 0;
                qcopy(&moby->pos, &vars->home);
                moby->rot.z = fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y);
                euler_rotation_basis(&moby->rot_row0, &moby->rot);
                BLEND_TO_ANIM(moby, QUEEN_ANIM_ROAR, 0, scale_ticks(5))
                start_alien_queen_first_recovery(moby);
            } else {
                LevelCuboid *cuboid;
                vars->info.health = QUEEN_SNAPPERS_AT - 0.1f;
                moby->state = QUEEN_CALLS_SNAPPERS;
                vars->fades_out = 0;
                cuboid = &blarg_cuboids[vars->hero_cuboid];
                place_hero(&cuboid->pos, &cuboid->rot, HERO_STATE_STAND_STILL, 1);
                qcopy(&moby->pos, &vars->home);
                moby->rot.z = fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y);
                euler_rotation_basis(&moby->rot_row0, &moby->rot);
                BLEND_TO_ANIM(moby, QUEEN_ANIM_ROAR, 0, scale_ticks(5))
                start_alien_queen_second_recovery(moby);
            }
        }
    } else if (vars->fades_out == 0) {
        if (vars->fade_timer < scale_ticks(10)) {
            /* BUG: 10.0f is not scaled as the timer is. scale_ticks(10) is 8 at 50 frames a second, so the level
               ends at 0.2 there. */
            blarg_fade_level = 1.0f - IntToFloat(++vars->fade_timer) / 10.0f;
        }
    }
    vars->glow_phase =
        FastAddRots(vars->glow_phase, alien_queen_glow_phase_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
    moby->glow_color = FastTweenColor(l06_alien_queen_glow_tween_start_color, l06_alien_queen_glow_tween_end_color,
                                      (FastSin(vars->glow_phase) + 1.0f) * 0.5f);
    path = blarg_paths[vars->path];
    FindNearestEligibleMoby(255.0f, moby, &vars->lock, 0, 0, path->points, path->count);
    if (vars->lock.moby == 0)
        vars->lock.moby = g_hero.moby;
}

/* Lets the hidden frogs of her group fall from high above their places. */
void alien_queen_drop_frogs(Moby *moby) {
    struct AlienQueenVars *vars = (struct AlienQueenVars *)moby->pvars;
    short *group = blarg_moby_groups[vars->frog_group];
    short *p;
    if (group != 0) {
        p = group;
        do {
            int offset = (*(unsigned short *)p & 0x7FFF) * sizeof(Moby);
            float place[4];
            qcopy(place, &((Moby *)(offset + (int)blarg_mobys))->pos);
            place[2] = place[2] + random_float_between(15.0f, 20.0f);
            frog_drop_at((Moby *)((int)blarg_mobys + offset), place);
        } while (*p++ >= 0);
    }
}

/* Units between the camera and her, and behind the hero, in the scenes. */
#define QUEEN_CAMERA_DISTANCE 8.0f
#define QUEEN_CAMERA_BEHIND_HERO 7.0f

/* Starts the scene in which she falls in: the hero stands in their place, and the camera is before her. */
void start_alien_queen_intro(Moby *moby) {
    float camera_pos[4], camera_rot[4], ahead[4];
    struct AlienQueenVars *vars = (struct AlienQueenVars *)moby->pvars;
    LevelCuboid *cuboid = &blarg_cuboids[vars->hero_cuboid];
    vars->camera_blend = 0.0f;
    place_hero(&cuboid->pos, &cuboid->rot, HERO_STATE_STAND_STILL, 0);
    qcopy(camera_pos, &moby->pos);
    camera_pos[2] = g_hero.motion.pos.f[2] + 2.0f;
    vec_scale_to_length(ahead, &moby->rot_row0, QUEEN_CAMERA_DISTANCE);
    FastVecAdd(camera_pos, camera_pos, ahead);
    clear_vector(camera_rot);
    camera_rot[2] = fast_atan2(moby->pos.x - camera_pos[0], moby->pos.y - camera_pos[1]);
    camera_rot[1] = -fast_atan2(vec_distance_xy(camera_pos, &moby->pos), moby->pos.z - camera_pos[2]) - DEG(30);
    pose_camera_start(camera_pos, camera_rot, POSE_CAMERA_SNAP, 0, 0);
    set_camera_position(camera_pos);
    set_camera_rotation(camera_rot);
    blarg_paths[vars->path]->count = 0;
}

/* The camera of that scene. When she has landed it goes from before her to behind the hero. Returns 1 at the end. */
int update_alien_queen_intro_camera(Moby *moby) {
    float camera_pos[4], camera_rot[4], from[4], to[4];
    struct AlienQueenVars *vars;
    Vec4f *pos;
    Hero *hero;
    float acceleration;
    vars = (struct AlienQueenVars *)moby->pvars;
    clear_vector(camera_rot);
    if (moby->next_seq == QUEEN_ANIM_FALL) {
        qcopy(camera_pos, blarg_camera_pos);
        pos = &moby->pos;
    } else {
        acceleration = g_frame_time_sq * 3.0f;
        ApproachWithVelocity(&vars->camera_blend, 1.0f, &vars->camera_velocity, acceleration, acceleration,
                             g_frame_time + g_frame_time);
        vec_scale_to_length(from, &moby->rot_row0, QUEEN_CAMERA_DISTANCE);
        FastVecAdd(from, from, &moby->pos);
        hero = &g_hero;
        from[2] = hero->motion.pos.f[2] + 2.0f;
        vec_scale_to_length(to, hero, -QUEEN_CAMERA_BEHIND_HERO);
        FastVecAdd(to, to, &hero->motion.pos);
        to[2] += 4.0f;
        pos = &moby->pos;
        lerp_vector(camera_pos, from, to, vars->camera_blend);
    }
    camera_rot[2] = fast_atan2(moby->pos.x - camera_pos[0], moby->pos.y - camera_pos[1]);
    camera_rot[1] = -fast_atan2(vec_distance_xy(camera_pos, pos), moby->pos.z - camera_pos[2]) -
                    (1.0f - vars->camera_blend) * 30.0f * DEG_TO_RAD;
    set_camera_position(camera_pos);
    set_camera_rotation(camera_rot);
    if (vars->camera_blend >= 1.0f && moby->next_seq == QUEEN_ANIM_STAND)
        return 1;
    return 0;
}

/* Ends the scene in which she falls in. */
void finish_alien_queen_intro(Moby *moby) {
    struct AlienQueenVars *vars = (struct AlienQueenVars *)moby->pvars;
    l06_HeroEnterMoveState(HERO_STATE_IDLE, 0);
    blarg_paths[vars->path]->count = vars->path_count;
    pose_camera_end(POSE_CAMERA_EASE);
}

/* The camera while she calls the frogs, the same but slower. The assembly function for the snappers is like it. */
int update_alien_queen_first_recovery_camera(Moby *moby) {
    float camera_pos[4], camera_rot[4], from[4], to[4];
    struct AlienQueenVars *vars;
    Vec4f *pos;
    Hero *hero;
    float acceleration;
    vars = (struct AlienQueenVars *)moby->pvars;
    clear_vector(camera_rot);
    if (moby->next_seq == QUEEN_ANIM_ROAR) {
        qcopy(camera_pos, blarg_camera_pos);
        pos = &moby->pos;
    } else {
        acceleration = g_frame_time_sq * 0.5f;
        ApproachWithVelocity(&vars->camera_blend, 1.0f, &vars->camera_velocity, acceleration, acceleration,
                             g_frame_time * 0.5f);
        vec_scale_to_length(from, &moby->rot_row0, QUEEN_CAMERA_DISTANCE);
        FastVecAdd(from, from, &moby->pos);
        hero = &g_hero;
        from[2] = hero->motion.pos.f[2] + 2.0f;
        vec_scale_to_length(to, hero, -QUEEN_CAMERA_BEHIND_HERO);
        FastVecAdd(to, to, &hero->motion.pos);
        to[2] += 4.0f;
        pos = &moby->pos;
        lerp_vector(camera_pos, from, to, vars->camera_blend);
    }
    camera_rot[2] = fast_atan2(moby->pos.x - camera_pos[0], moby->pos.y - camera_pos[1]);
    camera_rot[1] = -fast_atan2(vec_distance_xy(camera_pos, pos), moby->pos.z - camera_pos[2]) -
                    (1.0f - vars->camera_blend) * 30.0f * DEG_TO_RAD;
    set_camera_position(camera_pos);
    set_camera_rotation(camera_rot);
    if (vars->camera_blend >= 1.0f && moby->next_seq == QUEEN_ANIM_STAND)
        return 1;
    return 0;
}

extern f32 alien_queen_orbit_speed_gp SDATA(alien_queen_orbit_speed_gp);

/*
 * She goes around the middle of the arena to the side across from the hero, faces her target, and moves only while the
 * hero is near.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002b4770.c, FUN_L06_002fbc88.
 */
void update_alien_queen_orbit_movement(Moby *moby) {
    struct AlienQueenVars *vars = (struct AlienQueenVars *)moby->pvars;
    Moby *target = vars->lock.moby;
    Vec4f goal, step;
    f32 hero_angle;
    f32 own_angle;
    f32 angle;

    hero_angle = fast_atan2(g_hero.motion.pos.f[0] - vars->middle.x, g_hero.motion.pos.f[1] - vars->middle.y);
    own_angle = fast_atan2(moby->pos.x - vars->middle.x, moby->pos.y - vars->middle.y);
    /* KEPT: 3.14159f is not DEG(180). */
    angle = FastSubRots(FastAddRots(hero_angle, 3.14159f), own_angle);
    if (angle > DEG(45))
        angle = DEG(45);
    else if (angle < -DEG(45))
        angle = -DEG(45);
    angle = FastAddRots(angle, own_angle);
    goal.x = FastCos(angle) * vars->radius;
    goal.y = FastSin(angle) * vars->radius;
    goal.z = 0.0f;
    FastVecAdd(&goal, &goal, &vars->middle);
    SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                           &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                           g_frame_time * DEG(180));
    if (fast_vec_dist(&moby->pos, &goal) > 1.0f && vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 16.0f)
        ApproachValue(&vars->speed, alien_queen_orbit_speed_gp * g_frame_time,
                      alien_queen_movement_acceleration_gp * g_frame_time_sq);
    else
        ApproachValue(&vars->speed, 0.0f, alien_queen_movement_acceleration_gp * g_frame_time_sq);
    if (vars->speed == 0.0f) {
        BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20))
    } else if (moby->next_seq != QUEEN_ANIM_CIRCLE) {
        MobyBlendAnimation(moby, QUEEN_ANIM_CIRCLE, 0, scale_ticks(20));
    }
    FastVecSub(&step, &goal, &moby->pos);
    step.z = 0.0f;
    vec_scale_to_length(&step, &step, vars->speed);
    FastVecAdd(&moby->pos, &moby->pos, &step);
    push_point_out_of_path(vars->path, 1.0f, &moby->pos, &moby->pos);
}

/* ---- Split door ---- */

/* The pvars of a split door. The moby is the upper half. */
struct SplitDoorVars {
    s32 hero_cuboid; /* 0x00: it opens when the hero is in here; -1: it is locked, or open from the start */
    s32 mode; /* 0x04: SPLIT_DOOR_MODE_* */
    /* KEPT: the four velocities are volatile, for the order in which they are cleared. */
    volatile f32 slide_velocity; /* 0x08 */
    volatile f32 tilt_velocity; /* 0x0C */
    Vec4A shut_pos; /* 0x10 */
    Vec4A rot; /* 0x20 */
    Vec4A axis; /* 0x30: along it the halves slide */
    Moby *lower; /* 0x40: the lower half */
    volatile f32 lower_slide_velocity; /* 0x44 */
    volatile f32 lower_tilt_velocity; /* 0x48 */
    s32 timer; /* 0x4C: until the next JAM_ phase */
};

/* SplitDoorVars.mode */
enum {
    SPLIT_DOOR_MODE_OPENS = 0,
    SPLIT_DOOR_MODE_JAMMED = 1, /* no door of the retail level */
    SPLIT_DOOR_MODE_LOCKED = 2 /* only without a cuboid: until split_door_open, or a door of its group opens */
};

/* Moby.state of a split door. */
enum {
    SPLIT_DOOR_SETUP = 0,
    SPLIT_DOOR_WAITS = 1,
    SPLIT_DOOR_LOCKED = 2,
    SPLIT_DOOR_OPENS = 3,
    SPLIT_DOOR_JAMMED = 4,
    SPLIT_DOOR_DONE = 5
};

/* Moby.command of a jammed door. */
enum {
    JAM_FIRST_OPENS = 0, /* too short to get to the goal */
    JAM_RESTS = 1,
    JAM_JERKS = 2 /* farther to the same goal, and tilts; the door is done when a phase ends there */
};

/* The upper half, which the symbols call the parent, and the lower one, the child. */
extern float split_door_open_distance SDATA(split_door_open_distance);
extern float split_door_lower_open_distance SDATA(split_door_lower_open_distance);
extern float split_door_jam_distance SDATA(split_door_jam_distance);
extern float split_door_lower_jam_distance SDATA(split_door_lower_jam_distance);
extern float split_door_jam_tilt SDATA(split_door_jam_tilt);
extern float split_door_lower_jam_tilt SDATA(split_door_lower_jam_tilt);
extern float split_door_jam_accel SDATA(split_door_jam_accel);
extern float split_door_jam_decel SDATA(split_door_jam_decel);
extern float split_door_jam_max_speed SDATA(split_door_jam_max_speed);
extern float split_door_jam_tilt_accel SDATA(split_door_jam_tilt_accel);
extern float split_door_jam_tilt_decel SDATA(split_door_jam_tilt_decel);
extern float split_door_jam_tilt_max_speed SDATA(split_door_jam_tilt_max_speed);
extern int split_door_rest_ticks_min SDATA(split_door_rest_ticks_min);
extern int split_door_rest_ticks_max SDATA(split_door_rest_ticks_max);
extern int split_door_jerk_ticks_min SDATA(split_door_jerk_ticks_min);
extern int split_door_jerk_ticks_max SDATA(split_door_jerk_ticks_max);
extern float split_door_jam_repeats SDATA(split_door_jam_repeats); /* 0: a door that is done stays so */

/*
 * A door in two halves, one above the other, that slide apart when the hero is in its cuboid. It opens the other
 * doors of its group too, unless it is jammed. A jammed one jerks open, with rests, until it stands a little open and
 * tilted.
 * Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
 * src/overlays/l06/gameplay/entities/002b4770.c, FUN_L06_002fbfb0.
 */
void split_door_update(Moby *moby) {
    struct SplitDoorVars *vars = (struct SplitDoorVars *)moby->pvars;
    Moby *lower;
    Vec4f *place; /* KEPT: Moby.pos; three vectors on is Moby.rot */
    float step[4];
    float slide, lower_slide;
    float upper_dist, lower_dist;
    float distance;
    float goal, lower_goal, tilt_goal, lower_tilt_goal;
    float accel, decel, max_speed, tilt_accel, tilt_decel, max_tilt_speed;
    int next_timer;
    unsigned char next_phase;
    int phase;

    switch (moby->state) {
        case SPLIT_DOOR_SETUP:
            qcopy(&vars->shut_pos, &moby->pos);
            qcopy(&vars->rot, &moby->rot);
            qcopy(&vars->axis, &moby->rot_row2);
            vars->lower = CreateMoby(MOBY_CLASS_SPLIT_DOOR_LOWER_HALF);
            vars->lower->draw_dist = 64;
            vars->lower->visible = 1;
            vars->lower->light = moby->light;
            vars->lower->flags = moby->flags;
            place = &vars->lower->pos;
            qcopy(place, &moby->pos);
            qcopy(place + 3, &moby->rot);
            if (vars->hero_cuboid >= 0) {
                moby->state = SPLIT_DOOR_WAITS;
                return;
            }
            if (vars->mode == SPLIT_DOOR_MODE_LOCKED) {
                moby->state = SPLIT_DOOR_LOCKED;
                return;
            }
            vec_scale_to_length(step, &vars->axis, split_door_open_distance);
            FastVecAdd(&moby->pos, &vars->shut_pos, step);
            vec_scale_to_length(step, &vars->axis, -split_door_lower_open_distance);
            FastVecAdd(&vars->lower->pos, &vars->shut_pos, step);
            moby_build_matrix(vars->lower);
            moby->state = SPLIT_DOOR_DONE;
            return;
        case SPLIT_DOOR_WAITS:
            if (!is_point_in_cuboid(&g_hero.motion.pos, vars->hero_cuboid))
                return;
            if (vars->mode == SPLIT_DOOR_MODE_JAMMED) {
                moby->state = SPLIT_DOOR_JAMMED;
                vars->timer = scale_ticks(20);
            } else if (moby->group != NO_GROUP) {
                set_moby_list_state(moby->group, SPLIT_DOOR_OPENS);
            } else {
                moby->state = SPLIT_DOOR_OPENS;
            }
            Moby_PlaySound(0, 0, vars->lower);
            return;
        case SPLIT_DOOR_OPENS:
            distance = fast_vec_dist(&moby->pos, &vars->shut_pos);
            lower = vars->lower;
            slide = distance;
            lower_slide = fast_vec_dist(&lower->pos, &vars->shut_pos);
            ApproachWithVelocity(&slide, split_door_open_distance, &vars->slide_velocity, g_frame_time_sq * 10.0f,
                                 g_frame_time_sq * 20.0f, g_frame_time * 5.0f);
            ApproachWithVelocity(&lower_slide, split_door_lower_open_distance, &vars->lower_slide_velocity,
                                 g_frame_time_sq * 10.0f, g_frame_time_sq * 20.0f, g_frame_time * 5.0f);
            vec_scale_to_length(step, &vars->axis, slide);
            FastVecAdd(&moby->pos, &vars->shut_pos, step);
            vec_scale_to_length(step, &vars->axis, -lower_slide);
            FastVecAdd(&vars->lower->pos, &vars->shut_pos, step);
            moby_build_matrix(vars->lower);
            if (absolute_float(slide - split_door_open_distance) < 0.01f &&
                absolute_float(lower_slide - split_door_lower_open_distance) < 0.01f)
                moby->state = SPLIT_DOOR_DONE;
            return;
        case SPLIT_DOOR_JAMMED:
            distance = fast_vec_dist(&moby->pos, &vars->shut_pos);
            lower = vars->lower;
            upper_dist = distance;
            lower_dist = fast_vec_dist(&lower->pos, &vars->shut_pos);
            phase = moby->command;
            if (phase == JAM_RESTS)
                goto rests;
            if (phase < JAM_JERKS)
                goto first_opens;
            if (phase == JAM_JERKS)
                goto jerks;

        first_opens:
            goal = split_door_jam_distance;
            tilt_goal = moby->rot.y;
            lower_tilt_goal = tilt_goal;
            lower_goal = split_door_lower_jam_distance;
            accel = 10.0f;
            decel = 20.0f;
            max_speed = 5.0f;
            tilt_accel = 10.0f;
            tilt_decel = 10.0f;
            max_tilt_speed = 5.0f;
            next_phase = JAM_RESTS;
            next_timer = 30;
            goto move;
        rests:
            tilt_goal = moby->rot.y;
            lower_tilt_goal = vars->lower->rot.y;
            goal = upper_dist;
            lower_goal = lower_dist;
            accel = split_door_jam_accel;
            decel = split_door_jam_decel;
            max_speed = split_door_jam_max_speed;
            tilt_accel = split_door_jam_tilt_accel;
            tilt_decel = split_door_jam_tilt_decel;
            max_tilt_speed = split_door_jam_tilt_max_speed;
            next_phase = JAM_JERKS;
            next_timer = truncate_float_to_s32(
                random_float_between((float)split_door_jerk_ticks_min, (float)split_door_jerk_ticks_max));
            goto move;
        jerks:
            goal = split_door_jam_distance;
            lower_goal = split_door_lower_jam_distance;
            /* BUG: the goals are degrees (20 and -20), but the tilt is in radians. A phase is too short to get
               there. */
            tilt_goal = split_door_jam_tilt;
            lower_tilt_goal = split_door_lower_jam_tilt;
            accel = split_door_jam_accel;
            decel = split_door_jam_decel;
            max_speed = split_door_jam_max_speed;
            tilt_accel = split_door_jam_tilt_accel;
            tilt_decel = split_door_jam_tilt_decel;
            max_tilt_speed = split_door_jam_tilt_max_speed;
            next_phase = JAM_RESTS;
            next_timer = truncate_float_to_s32(
                random_float_between((float)split_door_rest_ticks_min, (float)split_door_rest_ticks_max));
        move:
            ApproachWithVelocity(&upper_dist, goal, &vars->slide_velocity, accel * g_frame_time_sq,
                                 decel * g_frame_time_sq, max_speed * g_frame_time);
            ApproachWithVelocity(&lower_dist, lower_goal, &vars->lower_slide_velocity, accel * g_frame_time_sq,
                                 decel * g_frame_time_sq, max_speed * g_frame_time);
            ApproachWithVelocity(&moby->rot.y, tilt_goal, &vars->tilt_velocity,
                                 tilt_accel * DEG_TO_RAD * g_frame_time_sq, tilt_decel * DEG_TO_RAD * g_frame_time_sq,
                                 max_tilt_speed * DEG_TO_RAD * g_frame_time);
            ApproachWithVelocity(&vars->lower->rot.y, lower_tilt_goal, &vars->lower_tilt_velocity,
                                 tilt_accel * DEG_TO_RAD * g_frame_time_sq, tilt_decel * DEG_TO_RAD * g_frame_time_sq,
                                 max_tilt_speed * DEG_TO_RAD * g_frame_time);
            vec_scale_to_length(step, &vars->axis, upper_dist);
            FastVecAdd(&moby->pos, &vars->shut_pos, step);
            vec_scale_to_length(step, &vars->axis, -lower_dist);
            FastVecAdd(&vars->lower->pos, &vars->shut_pos, step);
            moby_build_matrix(vars->lower);
            if (!fast_dec_timer(&vars->timer))
                return;
            moby->command = next_phase;
            vars->timer = scale_ticks(next_timer);
            distance = split_door_jam_distance;
            if (absolute_float(upper_dist - distance) < 0.01f) {
                if (absolute_float(lower_dist - split_door_lower_jam_distance) < 0.01f)
                    moby->state = SPLIT_DOOR_DONE;
            }
            return;
        case SPLIT_DOOR_DONE:
            if (split_door_jam_repeats == 0.0f)
                return;
            moby->command = JAM_FIRST_OPENS;
            moby->state = SPLIT_DOOR_WAITS;
            qcopy(&moby->pos, &vars->shut_pos);
            qcopy(&moby->rot, &vars->rot);
            place = &vars->lower->pos;
            qcopy(place, &moby->pos);
            qcopy(place + 3, &moby->rot);
            vars->lower_tilt_velocity = 0.0f;
            vars->slide_velocity = 0.0f;
            vars->tilt_velocity = 0.0f;
            vars->lower_slide_velocity = 0.0f;
            return;
    }
}

/* Opens a split door, also a locked one. */
void split_door_open(Moby *moby) {
    moby->state = SPLIT_DOOR_OPENS;
}

/* ---- Lift ---- */

/* The pvars of the lift. */
struct LiftVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    s32 station_door; /* 0x60: iris doors: between the station and the small room before the lift */
    s32 upper_door; /* 0x64: between that room and the upper end of the lift */
    s32 lower_door; /* 0x68: at the lower end */
    s32 clank; /* 0x6C: the moby that the player becomes as Clank */
    s32 question_cuboid; /* 0x70: that whole room: here they are asked, on their way out and on their way in */
    s32 unk_74; /* 0x74: 25 in the level, the same cuboid as question_cuboid; nothing reads it */
    s32 height_cuboid; /* 0x78: its middle is the lower place, its upper face the upper one */
    s32 inside_cuboid; /* 0x7C: their place in the room when they are back in, at the station door */
    s32 outside_cuboid; /* 0x80: the same when they go out, at the upper door */
    s32 is_outside; /* 0x84 */
    s32 unk_88; /* 0x88: only set, to -1 */
    f32 velocity; /* 0x8C */
    s32 timer; /* 0x90 */
    s32 wears_mask; /* 0x94: Ratchet puts his O2 Mask on. Set for Clank too when the lift comes down to him */
    s32 pad_98;
    f32 glow_phase; /* 0x9C: an angle */
};

/* Moby.state of the lift. */
enum {
    LIFT_SETUP = 0,
    LIFT_NEW = 1, /* the hero has not been here yet */
    LIFT_AFTER_SCENE = 2,
    LIFT_AT_TOP = 3,
    LIFT_AT_BOTTOM = 4,
    LIFT_GOES_DOWN = 5,
    LIFT_GOES_UP = 6,
    LIFT_ARRIVED_AT_TOP = 7, /* until the hero steps off */
    LIFT_ARRIVED_AT_BOTTOM = 8
};

/* Who shows a help message (try_set_help_message). */
#define HELP_OWNER_LIFT 9

/* The scene when Clank comes back in with the Hydrodisplacer. */
#define SCENE_GOT_HYDRODISPLACER 3

extern float blarg_lift_scale SDATA(blarg_lift_scale);
extern float blarg_lift_max_speed SDATA(blarg_lift_max_speed);
extern float blarg_lift_acceleration SDATA(blarg_lift_acceleration);
extern int blarg_lift_pulse_dim_color SDATA(blarg_lift_pulse_dim_color);
extern int blarg_lift_pulse_bright_color SDATA(blarg_lift_pulse_bright_color);
extern int blarg_lift_moving_color SDATA(blarg_lift_moving_color);
/* The scene about the Hydrodisplacer: 0 still to come, 1 seen or not needed, -1 not set up yet. */
extern int blarg_lift_hydrodisplacer_scene_seen SDATA(blarg_lift_hydrodisplacer_scene_seen);

/*
 * The lift outside, where nobody can breathe, and the small room between it and the station, which works as a lock. In
 * the room the player is asked whether to go out or in. On Triangle the picture goes black, the hero is put to the
 * other door and that one opens. Until they have the O2 Mask, Clank goes out instead of them. The lift itself asks
 * nothing:
 * it goes when they step on it, and comes by itself when they wait at the other end.
 */
void CallableLiftUpdate(Moby *moby) {
    Vec4A step;
    Vec4A old_rot;
    struct LiftVars *vars = (struct LiftVars *)moby->pvars;

    FastVecScale(&step, &moby->pos, -1.0f);
    qcopy(&old_rot, &moby->rot);
    moby->scale = moby->pclass->scale * blarg_lift_scale;
    switch (moby->state) {
        case LIFT_SETUP:
            if (blarg_lift_hydrodisplacer_scene_seen == -1) {
                if (HAS_HYDRODISPLACER) {
                    blarg_lift_hydrodisplacer_scene_seen = 1;
                } else {
                    blarg_lift_hydrodisplacer_scene_seen = 0;
                }
            }
            vars->wears_mask = 0;
            vars->unk_88 = -1;
            if (LIFT_REACHED == 0) {
                moby->state = LIFT_NEW;
            } else {
                moby->state = LIFT_AT_TOP;
            }
            moby->pos.z = blarg_cuboids[vars->height_cuboid].pos.f[2] + blarg_cuboids[vars->height_cuboid].axis[2].f[2];
            if (g_hero.vehicle_mode == HERO_AS_RATCHET) {
                blarg_mobys[vars->clank].flags |= MOBY_HIDDEN;
                blarg_mobys[vars->clank].flags |= MOBY_NO_UPDATE;
                blarg_mobys[vars->clank].collision = 0;
            } else if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                iris_door_close(&blarg_mobys[vars->station_door]);
            }
            iris_door_close(&blarg_mobys[vars->upper_door]);
            iris_door_close(&blarg_mobys[vars->lower_door]);
            break;
        case LIFT_NEW:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->question_cuboid) != 0) {
                if (gSpecialItems[LIFT_REACHED_ITEM] == 0) {
                    gSpecialItems[LIFT_REACHED_ITEM] = 1;
                }
                moby->state = LIFT_AT_TOP;
                vars->timer = 0;
            } else if (g_hero.moby->oclass == MOBY_CLASS_CLANK) {
                moby->state = LIFT_AT_TOP;
                vars->is_outside = 1;
            }
            break;
        case LIFT_AFTER_SCENE:
            if (blarg_game_mode == GAME_MODE_PLAY) {
                moby->state = LIFT_AT_TOP;
            }
            break;
        case LIFT_AT_TOP:
        case LIFT_AT_BOTTOM:
            if (fast_dec_timer(&vars->timer) != 0 &&
                is_point_in_cuboid(&g_hero.motion.pos, vars->question_cuboid) != 0) {
                int is_asked;
                if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                    is_asked = try_set_help_message(HELP_OWNER_LIFT, TEXT_ASK_RETURN_TO_RATCHET) != 0;
                } else if (!HAS_O2_MASK) {
                    is_asked = try_set_help_message(HELP_OWNER_LIFT, TEXT_ASK_SEND_CLANK_OUTSIDE) != 0;
                } else if (vars->is_outside != 0) {
                    is_asked = try_set_help_message(HELP_OWNER_LIFT, TEXT_ASK_RETURN_TO_DOCKING_BAY) != 0;
                } else {
                    is_asked = try_set_help_message(HELP_OWNER_LIFT, TEXT_ASK_EXPLORE_OUTSIDE) != 0;
                }
                if ((pad0_pressed & PAD_TRIANGLE) && g_hero.state.current != HERO_STATE_CUTSCENE && is_asked) {
                    g_hero.jump_lock_timer = scale_ticks(60);
                    vars->timer = scale_ticks(120);
                    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                        FadeToBlack(scale_ticks(16));
                        iris_door_shut_at_once(&blarg_mobys[vars->upper_door]);
                        iris_door_shut_at_once(&blarg_mobys[vars->lower_door]);
                        iris_door_open(&blarg_mobys[vars->station_door]);
                        vars->is_outside = 0;
                        blarg_mobys[vars->clank].collision = 0;
                        l06_exit_hero_vehicle_mode();
                        {
                            LevelCuboid *place = &blarg_cuboids[vars->inside_cuboid];
                            place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                        }
                        request_music_track(0, 10); /* the music of the station */
                        blarg_mobys[vars->clank].flags |= MOBY_HIDDEN;
                        blarg_mobys[vars->clank].flags |= MOBY_NO_UPDATE;
                        if (HAS_HYDRODISPLACER && blarg_lift_hydrodisplacer_scene_seen == 0) {
                            blarg_lift_hydrodisplacer_scene_seen = 1;
                            start_scene(SCENE_GOT_HYDRODISPLACER);
                            moby->state = LIFT_AFTER_SCENE;
                            break;
                        }
                    } else if (!HAS_O2_MASK) {
                        FadeToBlack(scale_ticks(16));
                        iris_door_open(&blarg_mobys[vars->upper_door]);
                        iris_door_close(&blarg_mobys[vars->lower_door]);
                        iris_door_shut_at_once(&blarg_mobys[vars->station_door]);
                        vars->is_outside = 1;
                        blarg_mobys[vars->clank].collision = blarg_mobys[vars->clank].pclass->collision;
                        blarg_mobys[vars->clank].flags &= 0xFFFF & ~MOBY_HIDDEN;
                        {
                            LevelCuboid *place = &blarg_cuboids[vars->outside_cuboid];
                            place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                        }
                        l01_enter_hero_vehicle_mode(HERO_AS_CLANK, HERO_STATE_CLANK_IDLE,
                                                    (char *)&blarg_mobys[vars->clank]);
                        request_music_track(2, 7); /* of the outside */
                    } else if (vars->is_outside == 0) {
                        FadeToBlack(scale_ticks(16));
                        iris_door_open(&blarg_mobys[vars->upper_door]);
                        iris_door_close(&blarg_mobys[vars->lower_door]);
                        iris_door_shut_at_once(&blarg_mobys[vars->station_door]);
                        vars->is_outside = 1;
                        vars->wears_mask = 1;
                        {
                            LevelCuboid *place = &blarg_cuboids[vars->outside_cuboid];
                            place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                        }
                    } else {
                        FadeToBlack(scale_ticks(16));
                        iris_door_shut_at_once(&blarg_mobys[vars->upper_door]);
                        iris_door_close(&blarg_mobys[vars->lower_door]);
                        iris_door_open(&blarg_mobys[vars->station_door]);
                        vars->is_outside = 0;
                        vars->wears_mask = 0;
                        {
                            LevelCuboid *place = &blarg_cuboids[vars->inside_cuboid];
                            place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                        }
                    }
                }
            }
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0 && fast_dec_timer(&vars->timer) != 0 &&
                moby->pos.z + 0.29f < g_hero.motion.pos.f[2] &&
                vec_distance_xy(&g_hero.motion.pos, &moby->pos) < 1.0f) {
                Moby_PlaySound(0, 0, moby);
                if (moby->state == LIFT_AT_TOP) {
                    moby->state = LIFT_GOES_DOWN;
                    iris_door_close(&blarg_mobys[vars->upper_door]);
                    vars->timer = scale_ticks(120);
                } else {
                    moby->state = LIFT_GOES_UP;
                    iris_door_close(&blarg_mobys[vars->lower_door]);
                    vars->timer = scale_ticks(120);
                }
            } else if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 24.0f && moby->state == LIFT_AT_TOP &&
                       g_hero.motion.pos.f[2] + 5.0f < moby->pos.z) {
                vars->is_outside = 1;
                vars->wears_mask = 1;
                moby->state = LIFT_GOES_DOWN;
                iris_door_close(&blarg_mobys[vars->upper_door]);
                iris_door_close(&blarg_mobys[vars->station_door]);
                vars->timer = scale_ticks(120);
            } else if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 24.0f && moby->state == LIFT_AT_BOTTOM &&
                       moby->pos.z < g_hero.motion.pos.f[2] - 5.0f) {
                moby->state = LIFT_GOES_UP;
                iris_door_close(&blarg_mobys[vars->lower_door]);
                vars->timer = scale_ticks(120);
            }
            break;
        case LIFT_GOES_DOWN:
        case LIFT_GOES_UP: {
            float goal;
            float accel;
            goal = blarg_cuboids[vars->height_cuboid].pos.f[2];
            if (moby->state == LIFT_GOES_UP) {
                goal += blarg_cuboids[vars->height_cuboid].axis[2].f[2];
            }
            accel = blarg_lift_acceleration * g_frame_time_sq;
            ApproachWithVelocity(&moby->pos.z, goal, &vars->velocity, accel, accel,
                                 blarg_lift_max_speed * g_frame_time);
            if (absolute_float(moby->pos.z - goal) < 0.01f) {
                if (moby->state == LIFT_GOES_UP) {
                    moby->state = LIFT_ARRIVED_AT_TOP;
                    iris_door_open(&blarg_mobys[vars->upper_door]);
                } else {
                    iris_door_open(&blarg_mobys[vars->lower_door]);
                    moby->state = LIFT_ARRIVED_AT_BOTTOM;
                }
            }
            break;
        }
        case LIFT_ARRIVED_AT_TOP:
        case LIFT_ARRIVED_AT_BOTTOM:
            if (vec_distance_xy(&g_hero.motion.pos, &moby->pos) >= 1.0f) {
                if (moby->state == LIFT_ARRIVED_AT_TOP) {
                    moby->state = LIFT_AT_TOP;
                } else {
                    moby->state = LIFT_AT_BOTTOM;
                }
            }
            break;
    }
    /* Named after what else sets it. Here it makes Ratchet put on the O2 Mask (l05_hero_switch_item). */
    if (vars->wears_mask != 0) {
        g_hero.vent_updraft = 1;
    } else {
        g_hero.vent_updraft = 0;
    }
    if (moby->state >= LIFT_GOES_DOWN && moby->state <= LIFT_ARRIVED_AT_BOTTOM) {
        vars->glow_phase = 0.0f;
        moby->glow_color = blarg_lift_moving_color;
    } else {
        float brightness;
        vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(300));
        brightness = FastSin(vars->glow_phase) * 4.0f - 3.0f;
        if (brightness > 1.0f) {
            brightness = 1.0f;
        } else if (brightness < 0.0f) {
            brightness = 0.0f;
        }
        moby->glow_color = FastTweenColor(blarg_lift_pulse_dim_color, blarg_lift_pulse_bright_color, brightness);
    }
    FastVecAdd(&step, &step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
}

/* ---- Mesh outside ---- */

#define MESH_CUBOIDS 4

/* The pvars of the mesh with two textures. */
struct DualTextureMeshVars {
    s32 near_cuboids[MESH_CUBOIDS]; /* 0x00: with the camera in one of them its part of 50 quads is drawn, -1 none */
    u8 pad_10[48]; /* three more cuboids, which nothing reads */
    s32 far_cuboids[MESH_CUBOIDS]; /* 0x40: the same for the part of 864 quads */
};

/*
 * Draws glass in three parts: 50 quads are a half circle of windows by the dock and 864 the tube around the
 * grind rail, both only with the camera in one of their cuboids, the tube also while the hero grinds. The 58 quads of
 * the round bay near the dock and of a window in the room of the red button are always drawn.
 */
void dual_texture_mesh_update(Moby *moby) {
    s32 *cuboids = (s32 *)moby->pvars;
    s32 *p;
    int i;
    AddDrawCallback((void *)draw_dual_texture_58_quad_mesh, moby);
    p = cuboids;
    for (i = 0; i < MESH_CUBOIDS; p++, i++) {
        if (*p < 0)
            continue;
        if (is_point_in_cuboid(blarg_camera_pos, *p)) {
            AddDrawCallback((void *)draw_dual_texture_50_quad_mesh, moby);
            break;
        }
    }
    p = ((struct DualTextureMeshVars *)cuboids)->far_cuboids;
    for (i = 0; i < MESH_CUBOIDS; p++, i++) {
        Hero *hero = &g_hero;
        if (hero->state.control_mode == HERO_MODE_GRIND || (*p >= 0 && is_point_in_cuboid(blarg_camera_pos, *p))) {
            AddDrawCallback((void *)draw_dual_texture_864_quad_mesh, moby);
            return;
        }
    }
}
