/* More of Eudora (level 4), in this order: the ships that carry logs and saws through the air, the floating platforms,
   the woodcut bot, the axe of the Big Axebot, the platform and the Swingshot targets that a bolt crank moves, a leaf on
   the wind, the doors of the Trespasser locks, the Suck Cannon that lies in the level, the lieutenant at the end, the
   help hints, wood chips, the sparks of the infobot scenes, and a pipe that breaks. The other robots are in
   big_axebot.c. See docs/game/eudora.md. Starts at 0x002CB800 (was vendor_002CB800.c).

   In this file, in order:
     Ships of the wood works: cargo_ship_update
     Floating platform: FloatingPlatformUpdate
     Woodcut bot: initialize_woodcut_bot_movement_data
     What a bolt crank moves: riding_platform_update
     Leaf: leaf_update
     Doors: get_door_half_speed
     The Suck Cannon that lies in the level: suck_cannon_update
     Lieutenant: lieutenant_update
     Help hints: help_hints_update_l04
     Wood chips, infobot sparks, pipe: wood_chip_update */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/level.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/vector.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/records.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/help.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/leg_rig.h"
#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/wind.h"
#include "pvars/eudora.h"
#include "pvars/path_follower.h"
#include "overlays/l04_eudora/walker_rig_gait.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_frame_packet.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "game/system/memcard.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "overlays/shared/draw_buffers_and_walker_gait.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "structs/moby_anim.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"

/* The level has a twin of spawn_crate_debris for the Woodcut Bot. It does the same with numbers of its own, and the
   project gives both one symbol. */
#define spawn_woodcut_debris spawn_crate_debris

extern void *libc_memset(void *, int, int);
extern s32 truncate_float_to_s32(float);

extern Hero g_hero;
extern Moby *eudora_mobys MACRO_ADDR;
extern Moby *eudora_updated_mobys MACRO_ADDR;
extern LevelPath *eudora_paths[];
extern LevelCuboid *eudora_cuboids MACRO_ADDR;
extern CameraSystem eudora_camera;
extern Vec4 eudora_camera_pos;
extern int eudora_game_mode MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float eudora_zero_vector[] MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;

typedef int Quad __attribute__((mode(TI)));

/* ---- Ships of the wood works ---- */

/* CargoShipVars.phase: the ships with saws stop at trees on their way. */
enum CargoShipPhase {
    SHIP_FOLLOWS_PATH = 0,
    SHIP_GOES_TO_TREE = 1,
    SHIP_SAWS = 2,
    SHIP_GOES_BACK = 3 /* to where it left its path */
};

typedef union ShipTree {
    s32 cuboid; /* -1 none */
    u8 low; /* the same number: they are small */
} ShipTree;

/* pvars. They begin with a PathFollowerVars (pvars/path_follower.h), which follow_smooth_path uses. These ships have
   other things in its last fields, from start_timer on. */
typedef struct CargoShipVars {
    u8 pad_000[96];
    union {
        PathWalk path;
        struct {
            u8 pad_00[28];
            f32 turn_velocity; /* 0x07C at the trees */
        } ship;
    } walk; /* 0x060 */
    u8 pad_080[124];
    f32 speed; /* 0x0FC per frame */
    u8 pad_100[28];
    s32 start_timer; /* 0x11C as an s32: 0 for the start_timer and the sound of PathFollowerVars */
    u8 pad_120[24];
    f32 full_speed; /* 0x138 the speed it was placed with */
    u8 pad_13C[4];
    f32 rotor_angle; /* 0x140 */
    f32 rotor2_angle; /* 0x144 */
    u8 tree; /* 0x148 number of the cuboid that it goes to */
    u8 phase; /* 0x149 CargoShipPhase */
    s16 phase_timer; /* 0x14A */
    f32 path_yaw; /* 0x14C as it looked when it left its path */
    ShipTree trees[4]; /* 0x150 */
    Vec4 path_pos; /* 0x160 where it left its path */
    s32 gone_timer; /* 0x170 */
    s32 is_gone; /* 0x174 it was shot down: it is hidden and flies on */
    s32 alpha; /* 0x178 only written */
    s32 cargo; /* 0x17C number of the moby that hangs below it, -1 none */
    Manip rotor; /* 0x180 joint 0 */
    Manip rotor2; /* 0x1C0 joint 1 */
} CargoShipVars;

extern char cargo_ship_no_path_msg[];
extern s32 eudora_ships_shot_down MACRO_ADDR; /* how many of them were shot down */
extern u8 gSkillPoints[];
#define SKILL_POINT_SHIPS 6 /* 10 ships shot down */
#define SHIP_WORK_SPEED (g_frame_time * 3.0f)

typedef float ShipOffset[4] __attribute__((aligned(16)));

/* A piece of a ship that was shot down. */
#define SHIP_PIECE(piece)                                                                                      \
    SpawnBreakFragment(moby, piece, &moby->pos, &moby->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &way, \
                       eudora_zero_vector, eudora_zero_vector)

/* All the ships that fly over the city; what is different goes by class. They follow a path (follow_smooth_path); the
   ones with a saw go to a cuboid at a tree when they come into it, saw for 5 seconds, and go back to the path. Any hit
   of a weapon breaks one: it is not seen for at least 10 seconds, and comes back when the camera looks away. */
void cargo_ship_update(Moby *moby) {
    Vec4 old_pos;
    Vec4 way; /* and other places and ways */
    CargoShipVars *vars = (CargoShipVars *)moby->pvars;
    u8 state = moby->state;
    PathWalk *walk;
    ShipTree *tree;
    float zero;
    s32 zero_int;
    qcopy(&old_pos, &moby->pos);
    if (!vars) {
        return;
    }
    walk = &vars->walk.path;
    if (state == PATH_FOLLOWER_STARTS) {
        if (walk->path_number != -1) {
            /* The path is a ring: when its last point is the same as its first one, that one goes. */
            LevelPath *path = eudora_paths[walk->path_number];
            if (fast_vec_dist(path->points, (char *)path + (path->count << 4)) < 0.5f) {
                --path->count;
            }
        } else {
            STUB_printf(cargo_ship_no_path_msg, moby->oclass,
                        truncate_float_to_s32((float)((s32)((char *)moby - (char *)eudora_mobys) >> 8)));
        }
        moby->draw_dist = 127;
        moby->update_dist = 255;
        vars->full_speed = vars->speed;
        vars->alpha = moby->draw_dist;
    }
    zero_int = 0;
    zero = *(float *)&zero_int;
    follow_smooth_path(moby);
    if (moby->oclass != MOBY_CLASS_TRANSPORT_SHIP) {
        FastDecTimer(&vars->phase_timer);
        switch (vars->phase) {
            /* Takes up speed again after a tree. When it comes to the cuboid of one of its trees it goes there; the
               path waits. */
            case SHIP_FOLLOWS_PATH: {
                s32 i;
                if (vars->speed < vars->full_speed) {
                    vars->speed += g_frame_time_sq * 20.0f;
                    if (vars->speed > vars->full_speed) {
                        vars->speed = vars->full_speed;
                    }
                }
                for (i = 0, tree = vars->trees; i < 4; i++, tree++) {
                    if (vars->phase_timer == 0 && vars->trees[i].cuboid != -1 &&
                        is_point_in_cuboid(&moby->pos, vars->trees[i].cuboid)) {
                        qcopy(&vars->path_pos, &moby->pos);
                        vars->tree = tree->low;
                        vars->phase = SHIP_GOES_TO_TREE;
                        vars->path_yaw = moby->rot.z;
                        vars->walk.ship.turn_velocity = 0;
                        moby->state = PATH_FOLLOWER_WAITS;
                        vars->start_timer = scale_ticks(36000);
                        break;
                    }
                }
                break;
            }
            /* Flies to the place at the tree, turned the right way. Then it saws for 5 seconds. */
            case SHIP_GOES_TO_TREE:
                MobySpringTurn(moby, eudora_cuboids[vars->tree].rot.f[2], &vars->walk.ship.turn_velocity,
                               g_frame_time_sq * DEG(60), g_frame_time_sq * DEG(180), g_frame_time * DEG(180));
                if (vec_distance_xy(&moby->pos, &eudora_cuboids[vars->tree].pos) < 1.0f &&
                    FastDiffRots(moby->rot.z, eudora_cuboids[vars->tree].rot.f[2]) < DEG(10)) {
                    vars->phase = SHIP_SAWS;
                    vars->phase_timer = scale_ticks(300);
                }
                FastVecSub(&way, &eudora_cuboids[vars->tree].pos, &moby->pos);
                vec_scale_to_length(&way, &way, SHIP_WORK_SPEED);
                FastVecAdd(&moby->pos, &moby->pos, &way);
                break;
            /* Until the time is over. */
            case SHIP_SAWS:
                if (vars->phase_timer == 0) {
                    vars->walk.ship.turn_velocity = zero;
                    vars->phase = SHIP_GOES_BACK;
                }
                break;
            /* Flies back to where it left the path. Then no tree counts for 10 seconds. */
            case SHIP_GOES_BACK: {
                float length;
                MobySpringTurn(moby, vars->path_yaw, &vars->walk.ship.turn_velocity, g_frame_time_sq * DEG(60),
                               g_frame_time_sq * DEG(180), g_frame_time * DEG(180));
                if (vec_distance_xy(&moby->pos, &vars->path_pos) < 1.0f &&
                    FastDiffRots(moby->rot.z, vars->path_yaw) < DEG(2)) {
                    vars->phase = SHIP_FOLLOWS_PATH;
                    vars->phase_timer = scale_ticks(600);
                    vars->speed = zero;
                    vars->walk.ship.turn_velocity = zero;
                    vars->start_timer = 0;
                }
                FastVecSub(&way, &vars->path_pos, &moby->pos);
                length = FastVecLength(&way);
                vec_scale_to_length(&way, &way, SHIP_WORK_SPEED > length ? length : SHIP_WORK_SPEED);
                FastVecAdd(&moby->pos, &moby->pos, &way);
                break;
            }
        }
    }
    /* The rotors and saws: two turns per second. */
    if (state == PATH_FOLLOWER_STARTS) {
        switch (moby->oclass) {
            case MOBY_CLASS_SNOW_PLOW:
            case MOBY_CLASS_GRAB_HELICOPTER:
            case MOBY_CLASS_BALL_SHIP_1:
            case MOBY_CLASS_BALL_SHIP_2:
            case MOBY_CLASS_LOG_SHIP_1:
            case MOBY_CLASS_LOG_SHIP_2:
            case MOBY_CLASS_LOG_SHIP_CARRIER:
            case MOBY_CLASS_LOG_SHIP_END:
                AttachManipulator(moby, 0, &vars->rotor);
                vars->rotor_angle = 0;
                break;
            case MOBY_CLASS_CIRCULAR_SAW_SHIP:
            case MOBY_CLASS_TANK_SHIP:
                AttachManipulator(moby, 0, &vars->rotor);
                vars->rotor_angle = 0;
                AttachManipulator(moby, 1, &vars->rotor2);
                vars->rotor2_angle = 0;
                break;
        }
    } else {
        switch (moby->oclass) {
            case MOBY_CLASS_SNOW_PLOW:
            case MOBY_CLASS_GRAB_HELICOPTER:
                vars->rotor_angle = FastAddRots(vars->rotor_angle, g_frame_time * DEG(720));
                build_axis_rotation_quaternion(&vars->rotor.quat, 0, vars->rotor_angle);
                break;
            case MOBY_CLASS_BALL_SHIP_1:
            case MOBY_CLASS_BALL_SHIP_2:
            case MOBY_CLASS_LOG_SHIP_1:
            case MOBY_CLASS_LOG_SHIP_2:
            case MOBY_CLASS_LOG_SHIP_CARRIER:
            case MOBY_CLASS_LOG_SHIP_END:
                vars->rotor_angle = FastAddRots(vars->rotor_angle, g_frame_time * DEG(720));
                build_axis_rotation_quaternion(&vars->rotor.quat, 2, vars->rotor_angle);
                break;
            case MOBY_CLASS_CIRCULAR_SAW_SHIP:
            case MOBY_CLASS_TANK_SHIP:
                vars->rotor_angle = FastAddRots(vars->rotor_angle, g_frame_time * DEG(720));
                build_axis_rotation_quaternion(&vars->rotor.quat, 2, vars->rotor_angle);
                vars->rotor2_angle = FastAddRots(vars->rotor2_angle, g_frame_time * DEG(720));
                build_axis_rotation_quaternion(&vars->rotor2.quat, 2, vars->rotor2_angle);
                break;
        }
    }
    /* What hangs below it: only these two classes move it along. */
    if (vars->cargo != -1) {
        Moby *cargo = eudora_mobys + vars->cargo;
        cargo->draw_dist = 127;
        switch (moby->oclass) {
            case MOBY_CLASS_GRAB_HELICOPTER:
                way.q = 0;
                way.f[0] = 0.5f;
                way.f[2] = -5.0f;
                transform_vector_by_basis(&way, &way, &moby->rot_row0);
                FastVecAdd(&cargo->pos, &moby->pos, &way);
                qcopy(&cargo->rot, &moby->rot);
                cargo->rot.y = FastAddRots(cargo->rot.y, DEG(90));
                MobyAnimAdvance(cargo);
                moby_build_matrix(cargo);
                refresh_moby_spatial_bounds_from_basis(cargo);
                cargo->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                break;
            case MOBY_CLASS_LOG_SHIP_1:
                way.q = 0;
                way.f[2] = -2.0f;
                transform_vector_by_basis(&way, &way, &moby->rot_row0);
                FastVecAdd(&cargo->pos, &moby->pos, &way);
                qcopy(&cargo->rot, &moby->rot);
                MobyAnimAdvance(cargo);
                moby_build_matrix(cargo);
                refresh_moby_spatial_bounds_from_basis(cargo);
                cargo->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                break;
        }
    }
    /* A hit breaks it. The tenth one gives the skill point. */
    if (MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_ELECTRIC, 0)) {
        if (++eudora_ships_shot_down >= 10 && gSkillPoints[SKILL_POINT_SHIPS] == 0) {
            gSkillPoints[SKILL_POINT_SHIPS] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        switch (moby->oclass) {
            /* The ships with balls hurt what is within 4. */
            case MOBY_CLASS_BALL_SHIP_1:
            case MOBY_CLASS_BALL_SHIP_2: {
                {
                    HitInfo blast;
                    blast.flags = HIT_FROM_BLAST;
                    blast.damage = 1;
                    blast.source = moby;
                    clear_vector(&blast.push);
                    blast.has_push = 0;
                    coll_sphere_mobys(&moby->pos, 4.0f, COLL_BOTH_SIDES, moby, &blast);
                }
            }
                /* fall through */
            case MOBY_CLASS_SNOW_PLOW:
            case MOBY_CLASS_GRAB_HELICOPTER:
            case MOBY_CLASS_CIRCULAR_SAW_SHIP:
            case MOBY_CLASS_CHAINSAW_SHIP:
            case MOBY_CLASS_LOG_SHIP_1:
            case MOBY_CLASS_LOG_SHIP_2:
            case MOBY_CLASS_LOG_SHIP_CARRIER:
            case MOBY_CLASS_LOG_SHIP_END: {
                {
                    float velocity[4] __attribute__((aligned(16)));
                    way.q = 0;
                    way.f[2] = 0.75f;
                    clear_vector(velocity);
                    FastVecAdd(&way, &way, &moby->pos);
                    spawn_explosion(moby, velocity, &way, 0.0f, 0.0f, 10, 3, 4, 2, 1, 100000, 3, -1, 15, 1, 1, -1, 0);
                    if (moby->oclass == MOBY_CLASS_LOG_SHIP_CARRIER || moby->oclass == MOBY_CLASS_LOG_SHIP_END) {
                        Moby_PlaySound(0, 0, moby);
                    } else if (moby->oclass != MOBY_CLASS_BALL_SHIP_2) {
                        Moby_PlaySound(1, 0, moby);
                    }
                    vars->gone_timer = scale_ticks(600);
                    vars->is_gone = 1;
                }
                break;
            }
            case MOBY_CLASS_TANK_SHIP: {
                {
                    /* The tanks blow up: a wider blast with more damage. */
                    ShipOffset up = {0.0f, 0.0f, 0.75f};
                    float velocity[4] __attribute__((aligned(16)));
                    HitInfo blast;
                    clear_vector(velocity);
                    moby_point_position(moby, 0, &way);
                    FastVecAdd(&way, &way, up);
                    spawn_small_explosion(moby, &way, -1, 1.0f, 13.0f);
                    moby_point_position(moby, 1, &way);
                    FastVecAdd(&way, &way, up);
                    spawn_small_explosion(moby, &way, -1, 1.0f, 13.0f);
                    FastVecAdd(&way, up, &moby->pos);
                    spawn_explosion(moby, velocity, &way, 0.0f, 0.0f, 20, 5, 4, 2, 1, 100000, 3, -1, 15, 1, 1, -1, 0);
                    Moby_PlaySound(1, 0, moby);
                    blast.flags = HIT_FROM_BLAST;
                    blast.damage = 2;
                    blast.source = moby;
                    clear_vector(&blast.push);
                    blast.has_push = 0;
                    coll_sphere_mobys(&moby->pos, 6.0f, COLL_BOTH_SIDES, moby, &blast);
                    vars->gone_timer = scale_ticks(600);
                    vars->is_gone = 1;
                }
                break;
            }
        }
        /* The pieces, which differ by class. */
        FastVecScale(&way, &moby->rot_row0, frame_scale * 0.075f);
        way.f[2] += frame_scale * 0.08f;
        if (moby->oclass == MOBY_CLASS_SNOW_PLOW) {
            SHIP_PIECE(1599);
            SHIP_PIECE(1601);
            SHIP_PIECE(1602);
        } else if (moby->oclass == MOBY_CLASS_GRAB_HELICOPTER) {
            SHIP_PIECE(1602);
            SHIP_PIECE(1603);
            SHIP_PIECE(1604);
        } else if (moby->oclass == MOBY_CLASS_BALL_SHIP_2) {
            s32 i;
            SHIP_PIECE(1605);
            for (i = 0; i < 6; i++) {
                SHIP_PIECE(1606);
            }
        } else if (moby->oclass == MOBY_CLASS_CHAINSAW_SHIP) {
            SHIP_PIECE(1607);
            SHIP_PIECE(1608);
            SHIP_PIECE(1609);
        } else if (moby->oclass == MOBY_CLASS_LOG_SHIP_1) {
            SHIP_PIECE(1613);
            SHIP_PIECE(1614);
        } else if (moby->oclass == MOBY_CLASS_LOG_SHIP_2) {
            SHIP_PIECE(1615);
            SHIP_PIECE(1616);
            SHIP_PIECE(1617);
            SHIP_PIECE(1624);
        } else if (moby->oclass == MOBY_CLASS_LOG_SHIP_CARRIER) {
            SHIP_PIECE(1618);
            SHIP_PIECE(1619);
            SHIP_PIECE(1620);
        } else if (moby->oclass == MOBY_CLASS_TANK_SHIP) {
            s32 j, k;
            SHIP_PIECE(1939);
            SHIP_PIECE(1940);
            for (j = 0; j < 3; j++) {
                SHIP_PIECE(1941);
            }
            for (k = 0; k < 3; k++) {
                SHIP_PIECE(1942);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    /* Broken: hidden until its time is over and the camera looks away. */
    if (vars->is_gone) {
        if (fast_dec_timer(&vars->gone_timer) &&
            FastDiffRots(eudora_camera.rot.f[2], fast_atan2(moby->pos.x - eudora_camera.pos.f[0],
                                                            moby->pos.y - eudora_camera.pos.f[1])) > DEG(90)) {
            moby->collision = moby->pclass->collision;
            moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            vars->is_gone = 0;
            if (vars->cargo != -1) {
                Moby *cargo = eudora_mobys + vars->cargo;
                cargo->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            moby->flags |= MOBY_IS_TARGET;
        } else {
            moby->collision = 0;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            if (vars->cargo != -1) {
                Moby *cargo = eudora_mobys + vars->cargo;
                cargo->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            moby->flags &= ~MOBY_IS_TARGET;
        }
    }
}

/* ---- Floating platform ---- */

/* Moby.state of it */
enum FloatingPlatformState { PLATFORM_STARTS = 0, PLATFORM_FLOATS = 1 };

/* pvars */
typedef struct FloatingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    JointTurn rotors[3]; /* 0xA0 joints 0, 1 and 2 */
    f32 top; /* 0x220 where it hangs while the crank is not turned: 15 m above its place */
    f32 rotor_angle[3]; /* 0x224 */
    s32 crank; /* 0x230 number of the bolt crank that lowers it, -1 none */
} FloatingPlatformVars;
#define PLATFORM_DROP 15.0f

/* MobyTargetInfo.flags of the three platforms here. */
#define PLATFORM_INFO_FLAGS (MOBY_INFO_LEDGE | 4 | MOBY_INFO_NO_WALK_GROUND)

extern float floating_platform_ring_rotation_rate_degrees SDATA(floating_platform_ring_rotation_rate_degrees);

/* The part of the pvars of a bolt crank that others read: how far it was turned (BoltCrankVars in
   overlays/shared/water_pool_and_sand_mouse.c). */
typedef struct CrankProgress {
    f32 progress; /* 0x00 0 to 1 */
} CrankProgress;

/* A platform that hangs in the air, goes up and down a little with its animation, and turns its three rotors three
   times per second. It hangs 15 m too high until its bolt crank is turned; without a crank it is at its place. */
void FloatingPlatformUpdate(Moby *moby) {
    float old_pos[4];
    float step[4];
    FloatingPlatformVars *vars = (FloatingPlatformVars *)moby->pvars;
    qcopy(old_pos, &moby->pos);
    if (vars == 0) {
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case PLATFORM_STARTS: {
            int i;
            moby->anim_speed = random_float_between(0.5f, 0.8f);
            moby->state = PLATFORM_FLOATS;
            vars->top = moby->pos.z + PLATFORM_DROP;
            moby->update_dist = 255;
            vars->info.flags = PLATFORM_INFO_FLAGS;
            for (i = 0; i < 3; i++) {
                vars->rotor_angle[i] = random_angle_radians();
            }
            break;
        }
        case PLATFORM_FLOATS: {
            float below = 0.0f;
            float wave = FastCos(FastNormalizeAngle(get_moby_anim_frame(moby) * DEG(360) / 118.0f)) * 0.75f;
            int i;
            for (i = 0; i < 3; i++) {
                float *angle = &vars->rotor_angle[i];
                float turned =
                    FastAddRots(*angle, floating_platform_ring_rotation_rate_degrees * DEG_TO_RAD * g_frame_time);
                float scale = g_frame_scale_sq;
                *angle = turned;
                vars->rotors[i].yaw = turned;
                update_joint_turn(moby, &vars->rotors[i], i, scale * 0.03f, scale * 0.3f);
            }
            if (vars->crank != -1) {
                Moby *crank = &eudora_mobys[vars->crank];
                if (crank->oclass == MOBY_CLASS_BOLT_CRANK) {
                    below = ((CrankProgress *)crank->pvars)->progress * PLATFORM_DROP;
                }
            } else {
                below = PLATFORM_DROP;
            }
            moby->pos.z = vars->top + wave - below;
            break;
        }
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, step, &moby->rot, &moby->rot);
}

/* The transport ships do not stay: they delete themselves at once. */
void transport_ship_update(Moby *moby) {
    char pad[80];
    DeleteMoby(moby);
}

/* ---- Woodcut bot ---- */

/* Moby.state of it */
enum WoodcutBotState {
    WOODCUT_STARTS = 0,
    WOODCUT_STANDS = 1,
    WOODCUT_NOTICES = 2, /* nothing sets it */
    WOODCUT_WORKS = 3, /* saws wood until it sees a target */
    WOODCUT_WAITS = 4, /* at the edge of its area, for a target outside */
    WOODCUT_CHASES = 5,
    WOODCUT_GOES_HOME = 6,
    WOODCUT_STOPS = 7, /* walks out its last step */
    WOODCUT_SAWS = 8, /* swings the saw at its target */
    WOODCUT_STAGGERS = 9, /* after a hit; then it jumps away */
    WOODCUT_TURNS = 10, /* jumps on its place and turns */
    WOODCUT_DIES = 11
};

/* Moby.command of it */
#define WOODCUT_NOTICED 1 /* it has seen a target and jumped once */
#define WOODCUT_DODGES_NEXT 4 /* after the stagger */
#define WOODCUT_RESET_LEGS 8 /* the leg rig begins from the animation that plays */
#define WOODCUT_TURNS_HOME 0x10 /* WOODCUT_TURNS goes to its home, not to the target */

enum WoodcutBotAnim {
    WOODCUT_ANIM_STAND = 0,
    WOODCUT_ANIM_FIDGET = 1,
    WOODCUT_ANIM_NOTICE = 2,
    WOODCUT_ANIM_RUN = 3,
    WOODCUT_ANIM_SAW = 4,
    WOODCUT_ANIM_STAGGER = 5,
    WOODCUT_ANIM_KNOCKED_DOWN = 6,
    WOODCUT_ANIM_DIE = 8,
    WOODCUT_ANIM_WALK = 10,
    WOODCUT_ANIM_WORK_START = 11,
    WOODCUT_ANIM_WORK = 12,
    WOODCUT_ANIM_JUMP = 16
};

/* pvars */
typedef struct WoodcutBotVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    u8 pad_060[80];
    ColorFade color; /* 0x0B0 */
    Knockback knockback; /* 0x0C0 */
    Manip head; /* 0x120 joint 6: leans back after a hit */
    LegRig legs; /* 0x160 */
    Vec4 home; /* 0x3B0 where it was placed */
    u8 starts_working; /* 0x3C0 */
    u8 last_state; /* 0x3C1 only written: the state before WOODCUT_STAGGERS */
    s16 wait; /* 0x3C2 it does not attack or chase */
    s16 steady_timer; /* 0x3C4 a hit does nothing after a hit */
    s16 alert_timer; /* 0x3C6 it sees twice as far after a hit */
    f32 lean; /* 0x3C8 */
    u8 pad_3CC[4];
    f32 turn_velocity; /* 0x3D0 */
    f32 jump_yaw; /* 0x3D4 */
    f32 jump_speed; /* 0x3D8 */
    s32 area_path; /* 0x3DC it stays in the area that this path goes around, -1 none */
    f32 fall_speed; /* 0x3E0 */
    f32 push_speed; /* 0x3E4 away from the hero, after a hit */
    f32 range; /* 0x3E8 it sees a target this close, in metres */
} WoodcutBotVars;

typedef struct WoodcutSawJoints {
    s32 joint[6];
} WoodcutSawJoints;
typedef struct WoodcutJumpAngles {
    f32 angle[5];
} WoodcutJumpAngles;
extern WoodcutSawJoints eudora_woodcut_bot_joints; /* along the saw */
extern WoodcutJumpAngles eudora_woodcut_bot_angles; /* 30, 45, 15, 60 and 0 degrees */

#define WOODCUT_SAW_RANGE 3.0f
#define WOODCUT_SEES(vars, alert, dist) ((alert) ? (dist) < (vars)->range * 2.0f : (dist) < (vars)->range)
#define WOODCUT_CANNOT_SEE(vars, alert, dist) ((alert) ? (vars)->range * 2.0f < (dist) : (vars)->range < (dist))
#define WOODCUT_IN_AREA(vars, point) \
    point_in_path_xy(point, eudora_paths[(vars)->area_path]->points, eudora_paths[(vars)->area_path]->count)
#define WOODCUT_PIECE_CLASS MOBY_CLASS_WOODCUT_BOT_PIECE_1739 /* and the two after it */

/* The data for the leg rig that is stored with an animation of the class. */
#define LEG_RIG_ANIM_OF(moby, seq) ((LegRigAnim *)(moby)->pclass->seqs[seq]->triggers)

/* Gives the bot its leg rig: one walk for all that it does, and a run.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/gameplay/entities/002ca420.c, FUN_L04_002d1418. */
void initialize_woodcut_bot_movement_data(Moby *moby) {
    WoodcutBotVars *vars = (WoodcutBotVars *)moby->pvars;
    LegRig *legs = &vars->legs;
    float gravity;
    float turn_accel;
    float turn_damping;
    float turn_max;
    float acceleration;
    float time_sq;
    float time;
    vars->legs.anims[LEG_RIG_WALK] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_STEP_UP_1] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_STEP_UP_0] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_CLIMB] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_STEP_DOWN_1] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_STEP_DOWN_0] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_DESCEND] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_RUN] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_RUN);
    vars->legs.anims[LEG_RIG_ANIM_8] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_JUMP_1] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_LAND_1] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_JUMP_0] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    vars->legs.anims[LEG_RIG_LAND_0] = LEG_RIG_ANIM_OF(moby, WOODCUT_ANIM_WALK);
    initialize_leg_rig_angle_defaults(moby, legs);
    time_sq = g_frame_time_sq;
    time = g_frame_time;
    turn_damping = time_sq * DEG(360);
    turn_max = time * DEG(360);
    gravity = time_sq * 9.8f;
    turn_accel = time_sq * DEG(180);
    acceleration = time_sq * 10.0f;
    vars->legs.body_joints[0] = 7;
    vars->legs.stand_anim = WOODCUT_ANIM_STAND;
    vars->legs.unk_B1 = 0;
    vars->legs.gravity = gravity;
    vars->legs.turn_accel = turn_accel;
    vars->legs.turn_damping = turn_damping;
    vars->legs.turn_max = turn_max;
    vars->legs.max_acceleration = acceleration;
    vars->legs.unk_B2 = 255;
    vars->legs.fly_anim = WOODCUT_ANIM_JUMP;
    vars->legs.body_joints[1] = 7;
    vars->legs.legs[0].heel_joint = 10;
    vars->legs.legs[0].toe_joint = 8;
    vars->legs.legs[0].upper_joint = 12;
    vars->legs.legs[0].lower_joint = 14;
    vars->legs.legs[1].heel_joint = 11;
    vars->legs.legs[1].toe_joint = 9;
    vars->legs.legs[1].upper_joint = 13;
    vars->legs.legs[1].lower_joint = 15;
    vars->legs.step_height = 0.5f;
    initialize_leg_rig(moby, legs);
}

/* The small explosion when it breaks. */
void emit_woodcut_bot_death_effects(Moby *moby) {
    char pos[16];
    char velocity[16];
    clear_vector(velocity);
    moby_point_position(moby, 12, pos);
    spawn_explosion(moby, velocity, pos, 0.0f, 0.0f, 10, 3, 4, 2.0f, 1.0f, 100000.0f, 1.0f, -1, 15.0f, 1, 1, -1, 0);
}

/* A robot with a large saw. It stands or saws wood at its place; when a target comes close it jumps once, runs after
   it on its leg rig, and swings the saw within 3 m. It does not leave the area of its path. A hit staggers it, and then
   it jumps away from the hero. 2 health. */
void woodcut_bot_update(Moby *moby) {
    int alert = 0;
    WoodcutBotVars *vars = (WoodcutBotVars *)moby->pvars;
    Manip *head;
    s16 *wait;
    Vec4f *pos;
    void *p; /* KEPT: one pointer for the manipulator and the hit; with two, 1600 bytes change */
    TargetLock lock;
    float unused_pos[4];
    float unused_pos2[4];
    float target_angle;
    float dist;
    float frame;

    if (vars->info.taunter != 0 || vars->alert_timer != 0) {
        alert = 1;
    }
    FindNearestTargetMoby(moby, alert ? vars->range * 2.0f : vars->range, &lock);
    p = &vars->head;
    apply_big_head_cheat(moby, 6, p, 2.5f);
    head = p;
    pos = &moby->pos;
    if (moby->visible != 0 && fast_vec_dist(pos, &eudora_camera_pos) < 27.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 21;
    }
    target_angle = FastDiffRots(moby->rot.z, fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y));
    dist = vec_distance_xy(pos, &lock);
    frame = get_moby_anim_frame(moby);
    qcopy(unused_pos, pos);
    qcopy(unused_pos2, pos);
    FastDecTimer(&vars->steady_timer);

    if (moby->state != WOODCUT_DIES && moby->state != WOODCUT_STARTS) {
        int response;
        int result;
        float damage;
        float push_yaw;
        float push_rise;
        Vec4 push;

        damage = 0.0f;
        p = (void *)MobyGetHitMessage(moby, HIT_FROM_BLAST | HIT_ELECTRIC, 0);
        response = ComputeHitResponse(moby, p, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
        vars->knockback.radius = 350;
        vars->knockback.height = 0.35f;
        if (p != 0 && damage != 0.0f && moby->state != WOODCUT_STARTS && vars->steady_timer == 0) {
            Moby *source;
            float gravity;
            float drag;
            float speed;

            source = (Moby *)((HitMessage *)p)->source;
            push_rise = 1.0f;
            if (source != 0) {
                /* What the hero holds in their hand hits from where the hero stands. */
                Hero *hero = &g_hero;
                if (source != hero->items[0].moby) {
                    push_yaw = fast_atan2(moby->pos.x - source->pos.x, moby->pos.y - source->pos.y);
                } else {
                    push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
                }
            } else {
                Hero *hero = &g_hero;
                push_yaw = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
            }
            gravity = g_frame_time_sq * 30.0f;
            drag = g_frame_time_sq * 10.0f;
            speed = g_frame_time * 5.5f;
            vars->knockback.flags = 9;
            vars->knockback.gravity = gravity;
            vars->knockback.unk_3D = 0;
            vars->knockback.drag = drag;
            vars->knockback.speed = speed;
            vars->info.health -= damage;
            if (vars->info.health <= 0.0f) {
                response = HIT_KILLS;
            }
            switch (response) {
                case HIT_NOTHING:
                    break;
                case HIT_KILLS:
                case HIT_KILLS_AND_THROWS:
                    vars->knockback.drag = g_frame_time_sq * 17.0f;
                    vars->knockback.speed = g_frame_time * 7.0f;
                    vars->knockback.rise_speed = g_frame_time * 13.0f;
                    *(Quad *)&push = *(Quad *)&((HitMessage *)p)->push;
                    split_hit_push(&push, &push_yaw, &vars->knockback.speed, &vars->knockback.rise_speed);
                    InitKnockback(moby, &vars->knockback, push_yaw, WOODCUT_ANIM_DIE, 1, 0);
                    vars->knockback.top_anim_time = 14.0f;
                    vars->knockback.land_anim_time = 24.0f;
                    moby->state = WOODCUT_DIES;
                    SetDeathBits(moby, 0, -1);
                    vars->color.color[0] = 120;
                    StartColorFade(moby, &vars->color);
                    vars->push_speed = (2.0f / scale_frames(15.0f)) * 2.0f;
                    break;
                case HIT_THROWS:
                case HIT_DROPS:
                    vars->lean = -DEG(30);
                    /* Such a hit does not stop the saw while it swings. */
                    if (moby->seq != WOODCUT_ANIM_SAW || frame < 16.0f || frame > 27.0f) {
                        s16 source_class;

                        moby->command |= WOODCUT_NOTICED | WOODCUT_DODGES_NEXT;
                        MobyBlendAnimation(moby, WOODCUT_ANIM_STAGGER, 0, scale_ticks(3));
                        reset_walker_leg_turns(&vars->legs);
                        moby->state = WOODCUT_STAGGERS;
                        source_class = ((Moby *)((HitMessage *)p)->source)->oclass;
                        if (source_class == MOBY_CLASS_BLASTER_SHOT || source_class == MOBY_CLASS_PYROCITOR) {
                            vars->push_speed = (2.0f / scale_frames(15.0f)) * 0.5f;
                        } else {
                            vars->push_speed = 2.0f / scale_frames(15.0f);
                        }
                        *(Quad *)&push = *(Quad *)&((HitMessage *)p)->push;
                        split_hit_push(&push, &push_yaw, &vars->push_speed, &push_rise);
                        vars->color.color[0] = 120;
                        StartColorFade(moby, &vars->color);
                        vars->steady_timer = scale_ticks(15);
                        vars->alert_timer = scale_ticks(240);
                    }
                    break;
                case HIT_THROWS_UP:
                case HIT_THROWS_FAR:
                    MobyBlendAnimation(moby, WOODCUT_ANIM_KNOCKED_DOWN, 0, scale_ticks(10));
                    reset_walker_leg_turns(&vars->legs);
                    moby->state = WOODCUT_STANDS;
                    vars->push_speed = 2.0f / scale_frames(15.0f);
                    *(Quad *)&push = *(Quad *)&((HitMessage *)p)->push;
                    split_hit_push(&push, &push_yaw, &vars->push_speed, &push_rise);
                    moby->rot.z = FastAddRots(DEG(180), push_yaw);
                    vars->color.color[0] = 120;
                    StartColorFade(moby, &vars->color);
                    vars->steady_timer = scale_ticks(30);
                    vars->wait = scale_ticks(180);
                    vars->alert_timer = scale_ticks(240);
                    break;
                case HIT_SHAKES:
                case HIT_SHAKES_UP:
                case HIT_FLASHES:
                case HIT_FLASHES_TARGET:
                case HIT_IGNORED:
                    break;
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (vars->info.taunter != 0) {
        vars->alert_timer = scale_ticks(240);
    }
    wait = &vars->wait;
    vars->info.taunter = 0;
    FastDecTimer(&vars->alert_timer);

    if (moby->state == WOODCUT_SAWS) {
        if (moby->seq == WOODCUT_ANIM_SAW && frame > 16.0f && frame < 27.0f) {
            WoodcutSawJoints joints = eudora_woodcut_bot_joints;
            Vec4 places[6];
            HitInfo blow;
            float middle[4];
            int i;

            /* The saw hits what is on the lines from joint to joint, and what is in the ball around them. */
            blow.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
            blow.damage = 1.0f;
            blow.source = moby;
            FastVecSub(&blow, &g_hero.motion.pos, pos);
            vec_scale_to_length(&blow, &blow, g_frame_time * 5.0f);
            blow.has_push = 1;
            get_moby_joint_places(moby, 6, &joints, places);
            for (i = 0; i < 5; i++) {
                coll_line(&places[i], &places[i + 1], COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, moby, &blow);
            }
            FastVecAdd(middle, &places[0], &places[4]);
            FastVecScale(middle, middle, 0.5f);
            coll_sphere_mobys(middle, fast_vec_dist(&places[0], &places[4]) * 0.5f, COLL_BOTH_SIDES, moby, &blow);
            moby_point_position(moby, 17, middle);
            coll_sphere_mobys(middle, 0.5f, COLL_BOTH_SIDES, moby, &blow);
        }
    }
    FastDecTimer(wait);

    switch (moby->state) {
        /* Once: its values and its leg rig. It goes to work, or stands. */
        case WOODCUT_STARTS:
            vars->info.health = 2.0f;
            vars->info.max_health = 2;
            vars->info.aim_height = 1.0f;
            vars->info.weight = 1;
            vars->info.wrench_sound = 0;
            moby->command = 0;
            vars->fall_speed = 0.0f;
            vars->alert_timer = 0;
            vars->info.look_range = 8;
            vars->info.look_height = 8;
            qcopy(&vars->home, pos);
            if (vars->head.attached == 0) {
                AttachManipulator(moby, 6, head);
            }
            initialize_woodcut_bot_movement_data(moby);
            if (vars->starts_working != 0) {
                moby->state = WOODCUT_WORKS;
                MobyBlendAnimation(moby, WOODCUT_ANIM_WORK_START, 0, scale_ticks(10));
            } else {
                moby->state = WOODCUT_STANDS;
            }
            break;
        /* Swings the saw when the target is near and in front. The first time it sees a target it jumps and turns,
           later it chases. It goes home when the target is gone and home is more than 2 away. */
        case WOODCUT_STANDS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (WOODCUT_CANNOT_SEE(vars, alert, dist)) {
                    int anims[6];

                    /* It stands, and moves a little about every sixth time. */
                    libc_memset(anims, 0, sizeof(anims));
                    anims[5] = WOODCUT_ANIM_FIDGET;
                    MobyBlendAnimation(moby, anims[random_integer_below(6)], 0, scale_ticks(20));
                } else {
                    MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(20));
                }
            }
            if (vars->wait == 0) {
                if (dist < WOODCUT_SAW_RANGE && target_angle < DEG(90)) {
                    MobyBlendAnimation(moby, WOODCUT_ANIM_SAW, 0, scale_ticks(10));
                    moby->state = WOODCUT_SAWS;
                } else if (WOODCUT_SEES(vars, alert, dist)) {
                    if (moby->command & WOODCUT_NOTICED) {
                        if (alert || vars->area_path == -1 || WOODCUT_IN_AREA(vars, &lock) != 0) {
                            moby->state = WOODCUT_CHASES;
                            moby->command |= WOODCUT_RESET_LEGS;
                        }
                    } else {
                        vars->turn_velocity = 0.0f;
                        MobyBlendAnimation(moby, WOODCUT_ANIM_JUMP, 0, scale_ticks(10));
                        reset_walker_leg_turns(&vars->legs);
                        moby->state = WOODCUT_TURNS;
                        moby->command |= WOODCUT_NOTICED;
                    }
                }
                if (!alert) {
                    if (vec_distance_xy(pos, &vars->home) > 2.0f) {
                        if (vars->range < dist || (vars->area_path != -1 && WOODCUT_IN_AREA(vars, &lock) == 0)) {
                            moby->state = WOODCUT_GOES_HOME;
                            moby->command |= WOODCUT_RESET_LEGS;
                        }
                    }
                }
            }
            break;
        /* After the animation it chases, or stands when the target is outside of its area. */
        case WOODCUT_NOTICES:
            if (moby->seq == WOODCUT_ANIM_NOTICE && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                if (alert || vars->area_path == -1 || WOODCUT_IN_AREA(vars, &lock) != 0) {
                    moby->state = WOODCUT_CHASES;
                    moby->command |= WOODCUT_RESET_LEGS;
                } else {
                    MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(10));
                    moby->state = WOODCUT_STANDS;
                }
            }
            break;
        /* Chips fly from the saw at frame 36. It leaves its work in the same way as WOODCUT_STANDS. */
        case WOODCUT_WORKS: {
            if (moby->seq != WOODCUT_ANIM_STAND && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, WOODCUT_ANIM_WORK, 0, scale_ticks(10));
                moby->anim_speed = random_float_between(0.8f, 1.2f);
            }
            if (moby_anim_passes_frame(moby, 36.0f) != 0) {
                int i;

                for (i = 0; i < 20; i++) {
                    Vec4 place;
                    Vec4 velocity;
                    Vec4 spread;
                    Vec4 rot;
                    Vec4 unused_sum[4];

                    *(Quad *)&rot = 0;
                    rot.f[0] = random_float_between(-1.0f, 1.0f);
                    rot.f[1] = random_float_between(-1.0f, 1.0f);
                    rot.f[2] = random_float_between(-1.0f, 1.0f);
                    *(Quad *)&spread = *(Quad *)&rot;
                    moby_point_position(moby, 0, &place);
                    velocity.f[0] = FastCos(moby->rot.z) * -(random_float_between(5.0f, 10.0f) * g_frame_time);
                    velocity.f[1] = FastSin(moby->rot.z) * -(random_float_between(5.0f, 10.0f) * g_frame_time);
                    velocity.f[2] = 0.0f;
                    vec_scale_to_length(&spread, &spread, g_frame_time * 3.0f);
                    spread.f[2] += g_frame_time * 3.0f;
                    /* BUG: the sum goes to a place that nothing reads. The chips fly straight back, not in a cloud. */
                    add_vectors(unused_sum, &velocity, &spread);
                    rot.f[0] = random_angle_radians();
                    rot.f[1] = random_angle_radians();
                    rot.f[2] = random_angle_radians();
                    spawn_woodcut_debris(moby, &velocity, &place, &rot, MOBY_CLASS_WOOD_CHIP, 0, 0.35f, 0.7f);
                }
            }
            if (vars->wait == 0) {
                if (dist < WOODCUT_SAW_RANGE && target_angle < DEG(90)) {
                    MobyBlendAnimation(moby, WOODCUT_ANIM_SAW, 0, scale_ticks(10));
                    moby->state = WOODCUT_SAWS;
                } else if (WOODCUT_SEES(vars, alert, dist)) {
                    if (moby->command & WOODCUT_NOTICED) {
                        if (alert || vars->area_path == -1 || WOODCUT_IN_AREA(vars, &lock) != 0) {
                            moby->state = WOODCUT_CHASES;
                            moby->command |= WOODCUT_RESET_LEGS;
                        }
                    } else {
                        vars->turn_velocity = 0.0f;
                        MobyBlendAnimation(moby, WOODCUT_ANIM_JUMP, 0, scale_ticks(10));
                        reset_walker_leg_turns(&vars->legs);
                        moby->state = WOODCUT_TURNS;
                        moby->command |= WOODCUT_NOTICED;
                    }
                }
            }
            break;
        }
        /* While it is alert: saws, chases or turns to the target. Then it stands. */
        case WOODCUT_WAITS:
            if (alert) {
                if (dist < WOODCUT_SAW_RANGE && target_angle < DEG(90)) {
                    MobyBlendAnimation(moby, WOODCUT_ANIM_SAW, 0, scale_ticks(10));
                    reset_walker_leg_turns(&vars->legs);
                    moby->state = WOODCUT_SAWS;
                } else if (vars->area_path == -1 || WOODCUT_IN_AREA(vars, &lock) != 0) {
                    moby->state = WOODCUT_CHASES;
                    moby->command |= WOODCUT_RESET_LEGS;
                } else if (target_angle > DEG(90)) {
                    vars->turn_velocity = 0.0f;
                    MobyBlendAnimation(moby, WOODCUT_ANIM_JUMP, 0, scale_ticks(10));
                    reset_walker_leg_turns(&vars->legs);
                    moby->state = WOODCUT_TURNS;
                }
            } else {
                moby->state = WOODCUT_STANDS;
            }
            break;
        /* Walks to the target at 4 a second and swings the saw when it is near. */
        case WOODCUT_CHASES: {
            if (moby->command & WOODCUT_RESET_LEGS) {
                moby->command &= ~WOODCUT_RESET_LEGS;
                reset_leg_rig_from_animation(moby, &vars->legs);
            }
            leg_walker_update(moby, &vars->legs, g_frame_time * 4.0f,
                              fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y),
                              g_frame_time_sq * 20.0f);
            if (dist < WOODCUT_SAW_RANGE && target_angle < DEG(90)) {
                MobyBlendAnimation(moby, WOODCUT_ANIM_SAW, 0, scale_ticks(10));
                reset_walker_leg_turns(&vars->legs);
                moby->state = WOODCUT_SAWS;
            } else if (vars->area_path != -1) {
                /* Two metres before the edge of its area it stops, or turns when the target is inside. */
                float ahead[4];

                ahead[0] = FastCos(moby->rot.z) * 2.0f;
                ahead[1] = FastSin(moby->rot.z) * 2.0f;
                ahead[2] = 0.0f;
                FastVecAdd(ahead, ahead, pos);
                if (WOODCUT_IN_AREA(vars, ahead) == 0) {
                    if (alert && WOODCUT_IN_AREA(vars, &lock) == 0) {
                        moby->state = WOODCUT_STOPS;
                    } else if (WOODCUT_IN_AREA(vars, &lock) != 0) {
                        vars->turn_velocity = 0.0f;
                        MobyBlendAnimation(moby, WOODCUT_ANIM_JUMP, 0, scale_ticks(10));
                        reset_walker_leg_turns(&vars->legs);
                        moby->state = WOODCUT_TURNS;
                    }
                }
                if (!alert) {
                    if (WOODCUT_IN_AREA(vars, &lock) == 0) {
                        moby->state = WOODCUT_GOES_HOME;
                    }
                }
            }
            break;
        }
        /* Walks home at 4 a second and stops there. It turns when it would leave its area, and stops when the target
           is in it. */
        case WOODCUT_GOES_HOME:
            if (moby->command & WOODCUT_RESET_LEGS) {
                moby->command &= ~WOODCUT_RESET_LEGS;
                reset_leg_rig_from_animation(moby, &vars->legs);
            }
            if (dist < WOODCUT_SAW_RANGE && target_angle < DEG(90)) {
                MobyBlendAnimation(moby, WOODCUT_ANIM_SAW, 0, scale_ticks(10));
                reset_walker_leg_turns(&vars->legs);
                moby->state = WOODCUT_SAWS;
            } else {
                if (moby->command & WOODCUT_RESET_LEGS) {
                    moby->command &= ~WOODCUT_RESET_LEGS;
                    reset_leg_rig_from_animation(moby, &vars->legs);
                }
                if (vec_distance_xy(pos, &vars->home) < 2.0f) {
                    moby->state = WOODCUT_STOPS;
                } else {
                    leg_walker_update(moby, &vars->legs, g_frame_time * 4.0f,
                                      fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y),
                                      g_frame_time_sq * 20.0f);
                    if (vars->area_path != -1) {
                        float ahead[4];

                        ahead[0] = FastCos(moby->rot.z) * 2.0f;
                        ahead[1] = FastSin(moby->rot.z) * 2.0f;
                        ahead[2] = 0.0f;
                        FastVecAdd(ahead, ahead, pos);
                        if (WOODCUT_IN_AREA(vars, ahead) == 0) {
                            vars->turn_velocity = 0.0f;
                            MobyBlendAnimation(moby, WOODCUT_ANIM_JUMP, 0, scale_ticks(10));
                            reset_walker_leg_turns(&vars->legs);
                            moby->state = WOODCUT_TURNS;
                            moby->command |= WOODCUT_TURNS_HOME;
                        } else if (WOODCUT_IN_AREA(vars, &lock) != 0) {
                            moby->state = WOODCUT_STOPS;
                        }
                    }
                }
            }
            break;
        /* Waits until the legs stand still. */
        case WOODCUT_STOPS:
            if (dist < WOODCUT_SAW_RANGE && target_angle < DEG(90)) {
                MobyBlendAnimation(moby, WOODCUT_ANIM_SAW, 0, scale_ticks(10));
                reset_walker_leg_turns(&vars->legs);
                moby->state = WOODCUT_SAWS;
            } else {
                leg_walker_update(moby, &vars->legs, g_frame_time * 0.0f, moby->rot.z, g_frame_time_sq * 20.0f);
                if (vars->legs.gait == GAIT_STANDS) {
                    if (alert) {
                        moby->state = WOODCUT_WAITS;
                    } else {
                        moby->state = WOODCUT_STANDS;
                    }
                }
            }
            break;
        /* One swing, then it stands. */
        case WOODCUT_SAWS:
            if (moby->seq == WOODCUT_ANIM_SAW && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                vars->wait = 0;
                MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(10));
                moby->state = WOODCUT_STANDS;
            }
            break;
        case WOODCUT_STAGGERS:
            if (moby->next_seq != WOODCUT_ANIM_STAGGER ||
                (moby->seq == WOODCUT_ANIM_STAGGER && (moby->anim_flags & MOBY_ANIM_LOOPED))) {
                if (moby->command & WOODCUT_DODGES_NEXT) {
                    moby->command &= ~WOODCUT_DODGES_NEXT;
                    if (vars->area_path == -1) {
                        MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(10));
                        moby->state = WOODCUT_STANDS;
                        vars->wait = 0;
                    } else {
                        /* It jumps away from the hero, a little to one side: the first angle, left or right, whose end
                           6 m away is in its area. */
                        WoodcutJumpAngles angles = eudora_woodcut_bot_angles;
                        float way[4];
                        float side = 1.0f;
                        int found = 0;
                        int i;

                        for (i = 0; i < 9; i++) {
                            Hero *hero = &g_hero;
                            float yaw;

                            if ((i & 1) == 0) {
                                side = 1.0f;
                                if (random_integer_below(100) & 1) {
                                    side = -1.0f;
                                }
                            } else {
                                side = -side;
                            }
                            yaw = FastAddRots(
                                side * angles.angle[i >> 1],
                                fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]));
                            BuildSphericalOffset(way, 6.0f, yaw, moby->rot.y);
                            FastVecAdd(way, way, pos);
                            if (WOODCUT_IN_AREA(vars, way) != 0) {
                                found = 1;
                                MobyBlendAnimation(moby, WOODCUT_ANIM_JUMP, 0, scale_ticks(10));
                                vars->jump_yaw = yaw;
                                vars->jump_speed = 0.0f;
                                break;
                            }
                        }
                        if (!found) {
                            if (moby->seq == WOODCUT_ANIM_STAGGER) {
                                if (dist < WOODCUT_SAW_RANGE && target_angle < DEG(90)) {
                                    MobyBlendAnimation(moby, WOODCUT_ANIM_SAW, 0, scale_ticks(10));
                                    moby->state = WOODCUT_SAWS;
                                } else {
                                    MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(10));
                                    moby->state = WOODCUT_STANDS;
                                }
                            } else {
                                MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(10));
                                moby->state = WOODCUT_STANDS;
                                vars->wait = 0;
                            }
                        }
                    }
                } else {
                    float step[4];

                    /* The jump: up to 6.7 metres per second until frame 28, then it brakes. */
                    if (frame < 28.0f && moby->seq == WOODCUT_ANIM_JUMP) {
                        float max_speed = frame_scale * 0.11111111f;

                        if (vars->jump_speed < max_speed) {
                            vars->jump_speed = vars->jump_speed + g_frame_time_sq * 20.0f;
                        } else {
                            vars->jump_speed = max_speed;
                        }
                        BuildSphericalOffset(step, vars->jump_speed, vars->jump_yaw, moby->rot.y);
                        FastVecAdd(pos, pos, step);
                        moby->rot.z = SpringTurn(moby->rot.z,
                                                 fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y),
                                                 &vars->turn_velocity, g_frame_time_sq * DEG(180),
                                                 g_frame_time_sq * DEG(360), g_frame_time * DEG(240));
                    } else if (vars->jump_speed > 0.0f) {
                        vars->jump_speed -= g_frame_time_sq * 200.0f;
                        BuildSphericalOffset(step, vars->jump_speed, vars->jump_yaw, moby->rot.y);
                        FastVecAdd(pos, pos, step);
                        moby->rot.z = SpringTurn(moby->rot.z,
                                                 fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y),
                                                 &vars->turn_velocity, g_frame_time_sq * DEG(180),
                                                 g_frame_time_sq * DEG(360), g_frame_time * DEG(240));
                    } else {
                        moby->state = WOODCUT_STANDS;
                        vars->wait = 0;
                    }
                }
            }
            break;
        /* Turns while it jumps. After that it chases or goes home. */
        case WOODCUT_TURNS:
            if (moby->seq == WOODCUT_ANIM_JUMP && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                /* BUG: this reads eudora_paths[-1] when it has no area. Every one in the level has an area. */
                if ((moby->command & WOODCUT_TURNS_HOME) || WOODCUT_IN_AREA(vars, &lock) == 0) {
                    moby->state = WOODCUT_GOES_HOME;
                    MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(10));
                } else {
                    moby->state = WOODCUT_CHASES;
                    MobyBlendAnimation(moby, WOODCUT_ANIM_STAND, 0, scale_ticks(10));
                }
                moby->command = (moby->command | WOODCUT_RESET_LEGS) & ~WOODCUT_TURNS_HOME;
            } else if (moby->command & WOODCUT_TURNS_HOME) {
                moby->rot.z =
                    SpringTurn(moby->rot.z, fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y),
                               &vars->turn_velocity, g_frame_time_sq * DEG(180), g_frame_time_sq * DEG(360),
                               g_frame_time * DEG(240));
            } else {
                moby->rot.z =
                    SpringTurn(moby->rot.z, fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y),
                               &vars->turn_velocity, 0.03f, 0.3f, g_frame_time * DEG(370));
            }
            break;
        /* Thrown by the last hit. When that is over it breaks into three pieces. */
        case WOODCUT_DIES:
            if ((step_moby_motion(moby, &vars->knockback) & KNOCK_ANIM_ENDED) || moby->pos.z < 1.0f) {
                emit_woodcut_bot_death_effects(moby);
                SpawnBreakFragment(moby, WOODCUT_PIECE_CLASS, pos, &moby->rot, 0, 0, 0.0f, eudora_zero_vector,
                                   eudora_zero_vector, eudora_zero_vector);
                SpawnBreakFragment(moby, WOODCUT_PIECE_CLASS + 1, pos, &moby->rot, 0, 0, 0.0f, eudora_zero_vector,
                                   eudora_zero_vector, eudora_zero_vector);
                SpawnBreakFragment(moby, WOODCUT_PIECE_CLASS + 2, pos, &moby->rot, 0, 0, 0.0f, eudora_zero_vector,
                                   eudora_zero_vector, eudora_zero_vector);
                DeleteMoby(moby);
                return;
            }
            break;
    }

    {
        float work[16]; /* a place, then a rotation */

        /* The push of a hit and the lean of its body die away. */
        StepColorFade(moby, &vars->color);
        if (vars->push_speed > 0.0f) {
            Hero *hero = &g_hero;

            work[0] = FastCos(fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1])) *
                      vars->push_speed;
            work[1] = FastSin(fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1])) *
                      vars->push_speed;
            work[2] = 0.0f;
            FastVecAdd(work, work, pos);
            vars->push_speed += -2.0f / (scale_frames(15.0f) * scale_frames(15.0f));
            move_moby_xy_with_collision_constraints(moby, pos, work, 0.25f, 1.0f, 0.75f, DEG(50), 1);
        }
        vars->lean *= 0.96f;
        build_axis_rotation_quaternion(work, 1, vars->lean);
        build_axis_rotation_quaternion(&vars->head.quat, 2, 0.0f);
        multiply_quaternions(&vars->head.quat, &vars->head.quat, work);
        if (moby->state != WOODCUT_STAGGERS) {
            vars->last_state = moby->state;
        }
        /* It falls to the ground; while it chases, the leg rig does that.
           BUG: the second test looks at the command, not at the state: Moby.command holds bits here, not a
           WoodcutState. On its way home both act. */
        if (moby->state != WOODCUT_CHASES && moby->command != WOODCUT_GOES_HOME) {
            float ground;

            vars->fall_speed += g_frame_time_sq * 9.8f;
            /* The ground is looked for from 2 m higher. */
            moby->pos.z -= vars->fall_speed - 2.0f;
            ground = probe_ground_height(pos, 0, 0.5f);
            moby->pos.z -= 2.0f;
            if (moby->pos.z < ground) {
                moby->pos.z = ground;
                vars->fall_speed = 0.0f;
            }
            if (moby->pos.z < 2.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
            }
        }
    }
}

/* The axe of the Big Axebot `owner`, at `pos`. big_axebot_update moves it. */
Moby *spawn_axe_moby(Moby *owner, void *pos) {
    Vec4 place;
    Vec4 *place_p = &place; /* KEPT: without the pointer the function is 12 bytes shorter */
    Moby *axe;
    *(Quad *)&place = *(Quad *)pos;
    axe = (Moby *)CreateMoby(MOBY_CLASS_BIG_AXEBOT_AXE);
    if (axe != 0) {
        axe->update_dist = 255;
        axe->draw_dist = owner->draw_dist;
        axe->visible = 1;
        *(int *)&axe->rot.x = 0;
        *(int *)&axe->rot.y = 0;
        axe->rot.z = owner->rot.z;
        axe->light = owner->light;
        qcopy(&axe->pos, place_p);
        moby_build_matrix(axe);
    }
    return axe;
}

/* ---- What a bolt crank moves ---- */

/* pvars of the platform on the platform booster */
typedef struct RidingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    Vec4 last_pos; /* 0xA0 */
} RidingPlatformVars;

/* A platform that the platform booster moves (platform_booster_update in big_axebot.c). Here it tells what stands on
   it how far it went in this frame. */
void riding_platform_update(Moby *moby) {
    RidingPlatformVars *vars = (RidingPlatformVars *)moby->pvars;
    float step[4];
    FastVecSub(step, &moby->pos, &vars->last_pos);
    get_moby_ride_from_poses(&vars->ride, step, &moby->rot, &moby->rot);
    qcopy(&vars->last_pos, &moby->pos);
    if (moby->state == MOBY_STARTS) {
        vars->info.health = 0;
        vars->info.max_health = 0;
        vars->info.weight = 4;
        vars->info.flags = PLATFORM_INFO_FLAGS;
        copy_hero_light(moby);
        moby->state = MOBY_RUNS;
    }
}

/* pvars */
typedef struct CrankPathMoverVars {
    s32 crank; /* 0x0 number of the bolt crank */
    s32 moved; /* 0x4 number of the moby that it moves */
    s32 path; /* 0x8 */
} CrankPathMoverVars;

/* Moves a Swingshot target along a path with a bolt crank. While the crank is not turned the target is at the last
   point; when it is turned all the way it is at the first one. */
void crank_path_mover_update(Moby *moby) {
    CrankPathMoverVars *vars = (CrankPathMoverVars *)moby->pvars;
    LevelPath *path = eudora_paths[vars->path];
    Moby *mobys = eudora_mobys;
    /* KEPT: with mobys[vars->crank] the two parts of the address are added the other way round. */
    int crank_offset = vars->crank * sizeof(Moby);
    CrankProgress *crank = (CrankProgress *)((Moby *)((char *)mobys + crank_offset))->pvars;
    Moby *moved = &mobys[vars->moved];
    float from[4];
    float to[4];
    float part, place;
    int point;
    int next = 1;
    float one = 1.0f;

    part = IntToFloat(path->count - 1);
    place = (one - crank->progress) * part;
    part = fast_fmod(place, one);
    point = truncate_float_to_s32(place);
    if (part == 0.0f) {
        next = 0;
    }
    next += point;
    FastVecScale(from, &path->points[point], one - part);
    FastVecScale(to, &path->points[next], part);
    FastVecAdd(&moby->pos, from, to);
    qcopy(&moved->pos, &moby->pos);
}

/* ---- Leaf ---- */

/* Moby.state of it */
enum LeafState { LEAF_STARTS = 0, LEAF_WAITS = 1, LEAF_FLIES = 2 };

/* pvars */
typedef struct LeafVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 drift; /* 0x10 it is added to the velocity, and changes at random */
    Vec4 spin; /* 0x20 per frame */
    Vec4 home; /* 0x30 it begins here each time */
    s32 life; /* 0x40 the first value of the timer */
    s32 timer; /* 0x44 of LEAF_WAITS and LEAF_FLIES */
    u8 pad_48[4];
    f32 full_scale; /* 0x4C */
} LeafVars;

extern LevelWind eudora_wind_state; /* the wind of the level, level_wind_state in the shared code */
extern CollisionHit eudora_coll_hit; /* what the last collision test found */
#define LEAF_FALL_SPEED (g_frame_time * -0.5f)

/* A leaf that the wind takes from its place now and then. It flies for 12 to 20 seconds, grows and shrinks, bounces off
   the level, and is back at its place, not seen, until the next time. It waits while the camera is far away. */
void leaf_update(Moby *moby) {
    Vec4 change;
    Vec4 old_pos;
    Vec4 work;
    Vec4 way;
    Vec4 random;
    LeafVars *vars = (LeafVars *)moby->pvars;
    float speed;
    float grown;
    int ticks;
    LeafVars *start;

    old_pos.q = 0;
    old_pos.f[0] = random_float_between(-1.0f, 1.0f);
    old_pos.f[1] = random_float_between(-1.0f, 1.0f);
    old_pos.f[2] = random_float_between(-1.0f, 1.0f);
    change.q = old_pos.q;
    speed = vector_length_xy(&vars->velocity);
    qcopy(&old_pos, &moby->pos);
    switch (moby->state) {
        case LEAF_STARTS:
            qcopy(&vars->home, &moby->pos);
            vars->life = vars->timer = random_int_between(120, 2400);
            vars->full_scale = moby->scale * random_float_between(0.8f, 1.2f);
            moby->state = LEAF_WAITS;
            moby->scale = 0.0f;
            break;
        case LEAF_WAITS:
            if (!(vec_distance_xy(&moby->pos, &eudora_camera_pos) < 32.0f)) {
                return;
            }
            if (!fast_dec_timer(&vars->timer)) {
                return;
            }
            random.q = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            moby->update_dist = 255;
            moby->draw_dist = 64;
            moby->scale = 0.0f;
            start = (LeafVars *)moby->pvars;
            way.q = random.q;
            vec_scale_to_length(&way, &way, eudora_wind_state.speed / 5.0f);
            start->velocity.f[0] = eudora_wind_state.speed * FastCos(eudora_wind_state.yaw);
            {
                float sine = FastSin(eudora_wind_state.yaw);
                float wind_speed = eudora_wind_state.speed;
                float time = g_frame_time;
                start->velocity.f[1] = wind_speed * sine;
                start->velocity.f[2] = time * -0.5f;
            }
            vec_scale_to_length(&moby->rot, &way, DEG(180));
            vec_scale_to_length(&start->spin, &way, DEG(5.625));
            vec_scale_to_length(&start->drift, &way, eudora_wind_state.speed * 0.5f);
            start->life = start->timer = random_int_between(720, 1200);
            moby->state = LEAF_FLIES;
            return;
        case LEAF_FLIES:
            fast_dec_timer(&vars->timer);
            vec_scale_to_length(&change, &change, eudora_wind_state.speed / 10.0f);
            FastVecAdd(&vars->drift, &vars->drift, &change);
            /* It turns away from what is 5 m ahead, in one frame of eight. */
            vec_scale_to_length(&work, &vars->drift, 5.0f);
            vec_scale_to_length(&vars->drift, &vars->drift, eudora_wind_state.speed * 0.5f);
            FastVecAdd(&work, &work, &moby->pos);
            if (coll_line(&old_pos, &work, COLL_NO_SHAPES | COLL_MOVES, 0, 0) && !random_integer_below(8)) {
                reflect_vector(&vars->drift, &vars->drift, &eudora_coll_hit.normal);
                vars->drift.f[2] += eudora_wind_state.speed / 10.0f;
            }
            FastVecAdd(&vars->velocity, &vars->velocity, &vars->drift);
            /* Four parts of the wind and six parts of its own way. */
            work.f[0] = eudora_wind_state.speed * FastCos(eudora_wind_state.yaw);
            work.f[1] = eudora_wind_state.speed * FastSin(eudora_wind_state.yaw);
            work.f[2] = LEAF_FALL_SPEED;
            FastVecScale(&work, &work, 0.4f);
            FastVecScale(&vars->velocity, &vars->velocity, 0.6f);
            FastVecAdd(&vars->velocity, &work, &vars->velocity);
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            if (coll_line(&old_pos, &moby->pos, COLL_NO_SHAPES | COLL_MOVES, 0, 0)) {
                qcopy(&moby->pos, &eudora_coll_hit.point);
                reflect_vector(&vars->velocity, &vars->velocity, &eudora_coll_hit.normal);
                FastVecScale(&vars->velocity, &vars->velocity, 0.25f);
                FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
                vars->velocity.f[2] += eudora_wind_state.speed / 5.0f;
            }
            if (eudora_wind_state.speed < speed) {
                vec_scale_to_length(&vars->velocity, &vars->velocity, eudora_wind_state.speed);
            }
            {
                float fall = LEAF_FALL_SPEED;
                if (fall < vars->velocity.f[2]) {
                    vars->velocity.f[2] += fall / 10.0f;
                } else {
                    vars->velocity.f[2] = fall;
                }
            }
            moby->rot.x = FastAddRots(moby->rot.x, vars->spin.f[0]);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin.f[1]);
            moby->rot.z = FastAddRots(moby->rot.z, vars->spin.f[2]);
            if (vars->life - scale_ticks(10) < vars->timer) {
                /* BUG: timer - life goes from 0 to -10, so while it grows its size is below 0. */
                grown = IntToFloat(vars->timer - vars->life);
                moby->scale = (vars->full_scale * grown) / scale_frames(10.0f);
            } else {
                if (vars->timer < scale_ticks(100)) {
                    moby->scale *= 0.99f;
                } else {
                    moby->scale = vars->full_scale;
                }
            }
            if (vars->timer > 0) {
                return;
            }
            qcopy(&moby->pos, &vars->home);
            vars->life = vars->timer = random_int_between(120, 2400);
            moby->state = LEAF_WAITS;
            moby->scale = 0.0f;
            break;
    }
}

/* ---- Doors ---- */

/* How fast this half of a door moves, in metres per second: the upper halves go up, the lower ones down. */
float get_door_half_speed(Moby *moby) {
    switch (moby->oclass) {
        case MOBY_CLASS_UPPER_DOOR_1101:
        case MOBY_CLASS_UPPER_DOOR_1532:
            return 1.3f;
        case MOBY_CLASS_LOWER_DOOR_1531:
            return -2.55f;
    }
    return -2.05f; /* MOBY_CLASS_LOWER_DOOR_1102 */
}
INCLUDE_ASM("asm/overlays", func_L04_002E2B90);
INCLUDE_ASM("asm/overlays", func_L04_002E2BA4);

/* Moby.state of a half of a door */
enum DoorHalfState { DOOR_STARTS = 0, DOOR_CLOSED = 1, DOOR_OPENS = 2, DOOR_OPEN = 3 };

/* pvars */
typedef struct DoorHalfVars {
    s32 opener; /* 0x0 number of the moby that opens it: a Trespasser lock or the lieutenant; -1 none */
    f32 closed_z; /* 0x4 only written */
    s32 timer; /* 0x8 */
} DoorHalfVars;

/* States of the two openers */
#define LOCK_DONE 4 /* PUZZLE_DONE in overlays/shared/trespasser_pad_and_background_ships.c */
#define LIEUTENANT_TALKS_STATE 2 /* LIEUTENANT_TALKS below */

extern int level_moby_killed[][64] NOT_SDA; /* a bit for each save id, for each level */
extern CheckpointState eudora_checkpoint_level_state NOT_SDA; /* checkpoint_level_state in the shared code */
extern int eudora_moby_killed[];
extern Moby *eudora_mobys_sda SDATA(D_L04_00160058);

/* A half of a door. It moves for one second when the lock is solved or the lieutenant talks, and then stays open.
   When it was opened before, it does so at the start of the level. */
void eudora_door_half_update(Moby *moby) {
    DoorHalfVars *vars = (DoorHalfVars *)moby->pvars;
    u16 save_id;
    switch (moby->state) {
        case DOOR_STARTS:
            vars->closed_z = moby->pos.z;
            moby->state = DOOR_CLOSED;
            break;
        case DOOR_CLOSED:
            save_id = moby->save_id;
            if (eudora_checkpoint_level_state.mobys.killed[(s16)save_id] == 0 &&
                ((level_moby_killed[g_current_level_index][(s16)save_id >> 5] >> (save_id & 0x1F)) & 1) == 0) {
                int number = vars->opener;
                Moby *opener;
                if (number == -1) {
                    break;
                }
                opener = (Moby *)((number << 8) + (u32)eudora_mobys_sda);
                if (!((opener->oclass == MOBY_CLASS_TRESPASSER_PAD && opener->state == LOCK_DONE) ||
                      (opener->oclass == MOBY_CLASS_LIEUTENANT && opener->state == LIEUTENANT_TALKS_STATE))) {
                    break;
                }
            }
            if (moby->oclass == MOBY_CLASS_UPPER_DOOR_1101 || moby->oclass == MOBY_CLASS_UPPER_DOOR_1532) {
                Sound_PlayClassSound(0, 0, moby, MOBY_CLASS_UPPER_DOOR_1101);
            }
            moby->state = DOOR_OPENS;
            vars->timer = scale_ticks(60);
            break;
        case DOOR_OPENS: {
            u16 killed_id, completed_id;
            moby->pos.z = moby->pos.z + get_door_half_speed(moby) * g_frame_time;
            if (fast_dec_timer(&vars->timer) != 0) {
                killed_id = moby->save_id;
                level_moby_killed[g_current_level_index][(s16)killed_id >> 5] |= 1 << (killed_id & 0x1F);
                completed_id = moby->save_id;
                eudora_moby_killed[(s16)completed_id >> 5] |= 1 << (completed_id & 0x1F);
                if (moby->oclass == MOBY_CLASS_UPPER_DOOR_1101) {
                    Moby_PlaySound(1, 0, moby);
                }
                moby->state = DOOR_OPEN;
            }
            break;
        }
    }
}

/* ---- The Suck Cannon that lies in the level ---- */

/* Moby.state of it */
enum SuckCannonPickupState { PICKUP_STARTS = 0, PICKUP_WAITS = 1, PICKUP_SHOWS_SCENE = 2, PICKUP_TAKEN = 3 };

/* pvars */
typedef struct SuckCannonPickupVars {
    s32 unk_00; /* 0x00 -1 in the data; not read here */
    s32 spawn_point; /* 0x04 number of the moby where the hero comes back from now on, -1 none */
    u8 pad_08[8];
    f32 glow_angle[4]; /* 0x10 of the four sprites behind it, 0 to 255; start_infobot_sparkles sets them */
    f32 glow_spin[4]; /* 0x20 per frame */
    s32 glow_timer[4]; /* 0x30 */
    f32 glow_size[4]; /* 0x40 */
} SuckCannonPickupVars;

#define SUCK_CANNON_SCENE 2

extern s32 eudora_banner_frames_left MACRO_ADDR;
extern u8 items_acquired[];
extern u8 item_available[];
extern char suck_cannon_no_segment_switch_fmt[];

extern void update_suck_cannon_particles(Moby *moby);

/* The Suck Cannon turns in the air until the hero comes within 3 m. Then a scene plays, the hero gets the weapon and a
   new checkpoint, and the game is saved. It is not there when the hero has it already.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l04/gameplay/entities/002ca420.c, FUN_L04_002e1a10. */
void suck_cannon_update(Moby *moby) {
    SuckCannonPickupVars *vars = (SuckCannonPickupVars *)moby->pvars;
    Moby *spawn_point;

    moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * DEG(90));
    if (eudora_game_mode == GAME_MODE_CUTSCENE) {
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    } else if (moby->flags & MOBY_HIDDEN) {
        moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
    switch (moby->state) {
        case PICKUP_STARTS:
            start_infobot_sparkles(moby);
            if (items_acquired[ITEM_SUCK_CANNON]) {
                DeleteMoby(moby);
                break;
            }
            moby->state = PICKUP_WAITS;
            moby->pos.z += 1.0f;
            break;
        case PICKUP_WAITS:
            update_suck_cannon_particles(moby);
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 3.0f) {
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                start_scene(SUCK_CANNON_SCENE);
                moby->state = PICKUP_SHOWS_SCENE;
            }
            break;
        case PICKUP_SHOWS_SCENE:
            if (eudora_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            if (!item_available[ITEM_SUCK_CANNON]) {
                queue_dialogue_message(TEXT_FOUND_SUCK_CANNON, -1);
            } else {
                queue_dialogue_message(TEXT_GOT_SUCK_CANNON_AGAIN, -1);
            }
            eudora_banner_frames_left = 180;
            grant_inventory_item(ITEM_SUCK_CANNON, 1);
            if (vars->spawn_point != -1) {
                spawn_point = &eudora_mobys[vars->spawn_point];
                set_checkpoint(&spawn_point->pos, &spawn_point->rot);
            } else {
                STUB_printf(suck_cannon_no_segment_switch_fmt, (s16)moby->save_id);
            }
            moby->state = PICKUP_TAKEN;
            memcard_Save(0, -1);
            break;
        case PICKUP_TAKEN:
            DeleteMoby(moby);
            break;
    }
}

/* The glow behind the Suck Cannon: four sprites that turn, each a little farther from the camera than the one before.
   draw_infobot_sparkles in overlays/shared/crates_and_veldin_ship.c does the same.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/unclassified_002ca420.c, FUN_L04_002e1d00. */
void update_suck_cannon_particles(Moby *moby) {
    SuckCannonPickupVars *vars = (SuckCannonPickupVars *)moby->pvars;
    float place[4] __attribute__((aligned(16)));
    float step[4] __attribute__((aligned(16)));
    int i, color;
    float part;

    moby->pos.z += 0.25f;
    FastVecSub(place, &eudora_camera_pos, &moby->pos);
    vec_scale_to_length(place, place, -0.3f);
    vec_scale_to_length(step, place, 0.1f);
    FastVecAdd(place, place, &moby->pos);
    moby->pos.z -= 0.25f;
    for (i = 0; i < 4; i++) {
        float angle = vars->glow_angle[i] + vars->glow_spin[i];
        vars->glow_angle[i] = angle;
        if (255.0f <= angle) {
            vars->glow_angle[i] = angle - 255.0f;
        } else if (angle <= 0.0f) {
            vars->glow_angle[i] = angle + 255.0f;
        }
        if (fast_dec_timer(&vars->glow_timer[i])) {
            vars->glow_timer[i] = scale_ticks(255);
        }
        part = IntToFloat(scale_ticks(255) - vars->glow_timer[i]);
        part = part / (float)scale_ticks(255);
        color = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - part));
        if (eudora_game_mode != GAME_MODE_CUTSCENE) {
            spawn_timed_sprite_particle(place, color, truncate_float_to_s32(vars->glow_angle[i]) & 0xFF, 53, 1, 2, 0,
                                        vars->glow_size[i]);
        }
        FastVecAdd(place, place, step);
    }
}

/* ---- Lieutenant ---- */

#define LIEUTENANT_TOLD_ALL 2 /* DialogState.last_step */

/* Moby.state of it */
enum LieutenantState { LIEUTENANT_STARTS = 0, LIEUTENANT_WAITS = 1, LIEUTENANT_TALKS = 2, LIEUTENANT_GONE = 3 };

/* pvars */
typedef struct LieutenantVars {
    DialogState dialog; /* 0x00 */
    u8 pad_40[256];
    s32 room; /* 0x140 number of the cuboid it talks in, however far away the hero is */
} LieutenantVars;

extern unsigned char saved_mission_state[]; /* 16 missions for each level */
extern CutsceneState eudora_cutscene_state; /* cutscene_state in the shared code */

/* The lieutenant of the Blarg behind the last door. After the talk the way to the Blarg station is open, the mission is
   done and the game is saved. The scene leaves the hero 2 m in front of the lieutenant, who is gone then. */
void lieutenant_update(Moby *moby) {
    LieutenantVars *vars = (LieutenantVars *)moby->pvars;
    float pos[4];
    float rot[4];
    int level;
    int mission;
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, &eudora_camera_pos) < 30.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 24;
        }
    }
    attach_big_head_cheat_manipulator_to_matching_moby(moby);
    switch (moby->state) {
        case LIEUTENANT_STARTS:
            mission = moby->mission;
            level = g_current_level_index;
            if (saved_mission_state[mission + (level << 4)] == MISSION_DONE) {
                goto leaves;
            }
            moby->state = LIEUTENANT_WAITS;
            DialogRequest_Init(moby, vars);
            break;
        case LIEUTENANT_WAITS:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->room) != 0) {
                vars->dialog.range = 255.0f;
            } else {
                vars->dialog.range = 1.0f;
            }
            if (Npc_TryStartDialog(moby, vars) != 0) {
                moby->state = LIEUTENANT_TALKS;
            }
            break;
        case LIEUTENANT_TALKS:
            if (vars->dialog.last_step == LIEUTENANT_TOLD_ALL) {
                unlock_planet(LEVEL_BLARG);
                mission_set_done(moby->mission);
                vec_scale_to_length(pos, &moby->rot_row0, 2.0f);
                FastVecAdd(pos, pos, &moby->pos);
                qcopy(rot, &moby->rot);
                rot[2] = FastAddRots(rot[2], 3.14159f);
                qcopy(&eudora_cutscene_state.hero_pos, pos);
                qcopy(&eudora_cutscene_state.hero_rot, rot);
                eudora_cutscene_state.moves_hero = 1;
                memcard_Save(0, -1);
            leaves:
                moby->state = LIEUTENANT_GONE;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                moby->collision = 0;
            } else if (eudora_game_mode != GAME_MODE_CUTSCENE) {
                Npc_TryStartDialog(moby, vars);
            }
            break;
        case LIEUTENANT_GONE:
            moby->collision = 0;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            break;
    }
}

/* ---- Help hints ---- */

#define USAGE_TIME_NOW (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT)

/* pvars. A place is the number of a cuboid. */
typedef struct EudoraHintsVars {
    s32 mission_place; /* 0x00 */
    s32 lock_place; /* 0x04 at the first Trespasser lock */
    s32 lock_visits; /* 0x08 only counted */
    s32 lock_told; /* 0x0C stops the hint about the Trespasser until the hero leaves; nothing sets it */
    s32 unk_10; /* 0x10 393, a bolt crate, in the data; not read */
    s32 deaths; /* 0x14 how often the hero had died when they came to mission_place, -1: they did not yet */
    s32 pad_18; /* 0x18 */
    s32 lock_frames; /* 0x1C how long the hero stands on the lock */
    s32 crank_failures; /* 0x20 let go of a crank before it was done */
    s32 falls; /* 0x24 in the shaft of the wall kick */
    s32 fall_timer; /* 0x28 not 0: this fall was counted */
    s32 shaft_place; /* 0x2C the shaft */
    s32 shaft_top_place; /* 0x30 above it */
    s32 crank_place; /* 0x34 at two bolt cranks */
    s32 crank2_place; /* 0x38 */
    s32 weapon_place; /* 0x3C for the hint about the quick change of weapons */
    s32 crank; /* 0x40 mobys that set a flag of the map when they are done, -1 none */
    s32 crank2; /* 0x44 */
    s32 lock; /* 0x48 */
    s32 lock2; /* 0x4C */
    s32 map_place; /* 0x50 */
} EudoraHintsVars;

/* States of others that the hints look at. */
#define CRANK_DONE_STATE 5 /* CRANK_DONE in overlays/shared/water_pool_and_sand_mouse.c */

extern MoveUsage usage_stats[];
extern MoveUsage item_usage_entry20_base[]; /* 20 rows into item_usage */
extern MoveUsage help_records[];
extern HelpState eudora_help_popup_state NOT_SDA;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int hero_death_count MACRO_ADDR;
/* Flags that show parts of the map: the map filters in game/ui/menu.c read them. */
extern unsigned char special_item_eudora_lock_1_open NOT_SDA;
extern unsigned char special_item_eudora_lock_2_open NOT_SDA;
extern unsigned char special_item_eudora_crank_1_done NOT_SDA;
extern unsigned char special_item_eudora_crank_2_done NOT_SDA;

/* No help is on the screen and none waits. */
#define HELP_IS_FREE (eudora_help_popup_state.state == HELP_CLOSED && eudora_help_popup_state.pending == -1)
/* The hero walks, stands, or something else moves them: not in a jump or a fall. */
#define HERO_IS_ON_FOOT                                            \
    (((unsigned int)g_hero.state.control_mode) < HERO_MODE_FALL || \
     ((unsigned int)g_hero.state.control_mode) == HERO_MODE_NO_CONTROL)

/* The help hints of the level, each when the hero is at its place and may need it. It also sets the flags for the map
   when two cranks and two locks are done. */
void help_hints_update_l04(Moby *moby) {
    EudoraHintsVars *vars = (EudoraHintsVars *)moby->pvars;

    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            vars->deaths = -1;
            break;
        case MOBY_RUNS:
            /* Glove of Doom: buy it, or use it, from the third try of the mission on. */
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->mission_place) != 0 && HELP_IS_FREE &&
                saved_mission_state[moby->mission + (g_current_level_index << 4)] != MISSION_DONE) {
                if (vars->deaths == -1) {
                    MoveUsage *usage = usage_stats;
                    vars->deaths = hero_death_count;
                    COUNT_USE(usage[USAGE_MISSION_TRIES])
                } else if (usage_stats[USAGE_MISSION_TRIES].count >= 3) {
                    if (item_available[ITEM_GLOVE_OF_DOOM] == 0) {
                        MoveUsage *records = help_records;
                        if (records[HELP_RECORD_BUY_GLOVE_OF_DOOM].count == 0) {
                            help_request(HELP_BUY_GLOVE_OF_DOOM, HELP_RECORD_BUY_GLOVE_OF_DOOM);
                        }
                    } else {
                        /* BUG: uses of the weapons are counted in item_usage, 20 rows before this. So using the glove
                           does not hold the hint back. */
                        int since = scale_ticks(gameplay_event_frame_count) -
                                    item_usage_entry20_base[ITEM_GLOVE_OF_DOOM].last_time * USAGE_TIME_UNIT;
                        if (scale_ticks(18000) < since) {
                            MoveUsage *records = help_records;
                            if (records[HELP_RECORD_USE_GLOVE_OF_DOOM].count == 0) {
                                help_request(HELP_USE_GLOVE_OF_DOOM, HELP_RECORD_USE_GLOVE_OF_DOOM);
                            }
                        }
                    }
                }
            }

            /* Bolt crank: when the hero let go of one too early for the third and the sixth time. */
            {
                MoveUsage *records = help_records;
                if (records[HELP_RECORD_BOLT_CRANK].count < 4) {
                    if (is_point_in_cuboid(&g_hero.motion.pos, vars->crank_place) != 0 ||
                        is_point_in_cuboid(&g_hero.motion.pos, vars->crank2_place) != 0) {
                        Hero *hero = &g_hero;
                        if (hero->state.prev == HERO_STATE_CRANK && hero->state_timer == 0) {
                            Moby *crank;
                            for (crank = eudora_updated_mobys; crank != 0; crank = crank->next) {
                                if (crank->oclass == MOBY_CLASS_BOLT_CRANK &&
                                    fast_vec_dist(&crank->pos, &g_hero.motion.pos) < 3.0f &&
                                    ((CrankProgress *)crank->pvars)->progress != 1.0f) {
                                    vars->crank_failures++;
                                    if (vars->crank_failures == 3 || vars->crank_failures == 6) {
                                        help_request(HELP_BOLT_CRANK, HELP_RECORD_BOLT_CRANK);
                                    }
                                }
                            }
                        }
                    }
                }
            }

            /* Suck Cannon: once, when the hero has it. */
            {
                unsigned char *acquired = items_acquired;
                if (acquired[ITEM_SUCK_CANNON] != 0 && HELP_IS_FREE) {
                    MoveUsage *records = help_records;
                    if (records[HELP_RECORD_SUCK_CANNON].count == 0) {
                        help_request(HELP_SUCK_CANNON, HELP_RECORD_SUCK_CANNON);
                    }
                }
            }

            /* Back to the last weapon with a short press: until it was done once. */
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->weapon_place) != 0 &&
                usage_stats[USAGE_QUICK_SWAP].count == 0 && HELP_IS_FREE) {
                MoveUsage *records = help_records;
                if (records[HELP_RECORD_SWITCH_LAST_WEAPON].count == 0) {
                    help_request(HELP_SWITCH_LAST_WEAPON, HELP_RECORD_SWITCH_LAST_WEAPON);
                }
            }

            if (vars->lock != -1) {
                if (eudora_mobys[vars->lock].oclass == MOBY_CLASS_TRESPASSER_PAD &&
                    eudora_mobys[vars->lock].state == LOCK_DONE) {
                    special_item_eudora_lock_1_open = 1;
                }
            }
            if (vars->lock2 != -1) {
                if (eudora_mobys[vars->lock2].oclass == MOBY_CLASS_TRESPASSER_PAD &&
                    eudora_mobys[vars->lock2].state == LOCK_DONE) {
                    special_item_eudora_lock_2_open = 1;
                }
            }
            if (vars->crank != -1) {
                if (eudora_mobys[vars->crank].oclass == MOBY_CLASS_BOLT_CRANK &&
                    eudora_mobys[vars->crank].state == CRANK_DONE_STATE) {
                    special_item_eudora_crank_1_done = 1;
                }
            }
            if (vars->crank2 != -1) {
                if (eudora_mobys[vars->crank2].oclass == MOBY_CLASS_BOLT_CRANK &&
                    eudora_mobys[vars->crank2].state == CRANK_DONE_STATE) {
                    special_item_eudora_crank_2_done = 1;
                }
            }

            /* Trespasser, at the lock. Without it: at once, and again when the hero was away for 8 to 18 seconds at
               60 Hz: the limit is 18 (scale_ticks(18) * 60), but last_time counts in tens. With it: the first visit is
               only noted, then the same. */
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->lock_place) != 0 && HERO_IS_ON_FOOT && HELP_IS_FREE) {
                if (item_available[ITEM_TRESPASSER] == 0) {
                    MoveUsage *records = help_records;
                    int since = scale_ticks(gameplay_event_frame_count) -
                                records[HELP_RECORD_NEED_TRESPASSER].last_time * USAGE_TIME_UNIT;
                    if ((int)(scale_ticks(18) * 60.0f) < since ||
                        records[HELP_RECORD_NEED_TRESPASSER].last_time * USAGE_TIME_UNIT == 0) {
                        help_request(HELP_NEED_TRESPASSER, HELP_RECORD_NEED_TRESPASSER);
                    } else {
                        int now = USAGE_TIME_NOW;
                        if (records[HELP_RECORD_NEED_TRESPASSER].last_time < now) {
                            records[HELP_RECORD_NEED_TRESPASSER].last_time = USAGE_TIME_NOW;
                        }
                    }
                } else {
                    if (vars->lock != -1 && eudora_mobys[vars->lock].oclass == MOBY_CLASS_TRESPASSER_PAD &&
                        eudora_mobys[vars->lock].state == LOCK_DONE) {
                        MoveUsage *usage = usage_stats;
                        COUNT_USE(usage[USAGE_LOCK_SOLVED])
                    } else if (vars->lock_told == 0) {
                        if (usage_stats[USAGE_LOCK_SOLVED].count == 0) {
                            MoveUsage *records;
                            vars->lock_visits++;
                            records = help_records;
                            if (records[HELP_RECORD_USE_TRESPASSER].count != 0) {
                                int since = scale_ticks(gameplay_event_frame_count) -
                                            records[HELP_RECORD_USE_TRESPASSER].last_time * USAGE_TIME_UNIT;
                                if ((int)(scale_ticks(18) * 60.0f) < since ||
                                    records[HELP_RECORD_USE_TRESPASSER].last_time * USAGE_TIME_UNIT == 0) {
                                    help_request(HELP_USE_TRESPASSER, HELP_RECORD_USE_TRESPASSER);
                                } else {
                                    int now = USAGE_TIME_NOW;
                                    if (records[HELP_RECORD_USE_TRESPASSER].last_time < now) {
                                        records[HELP_RECORD_USE_TRESPASSER].last_time = USAGE_TIME_NOW;
                                    }
                                }
                            } else {
                                int now;
                                records[HELP_RECORD_USE_TRESPASSER].count++;
                                now = USAGE_TIME_NOW;
                                if (records[HELP_RECORD_USE_TRESPASSER].last_time < now) {
                                    records[HELP_RECORD_USE_TRESPASSER].last_time = USAGE_TIME_NOW;
                                }
                                records[HELP_RECORD_USE_TRESPASSER].level_mask =
                                    records[HELP_RECORD_USE_TRESPASSER].level_mask | (1 << g_current_level_index) |
                                    USAGE_ANYWHERE;
                            }
                        }
                    }
                }
            } else if (vars->lock_told != 0) {
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->lock_place) == 0) {
                    vars->lock_told = 0;
                }
            }

            /* Map: an hour of play since the last frame in a level that has its map (USAGE_MAP), and not told on
               this level. */
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->map_place) != 0 && HERO_IS_ON_FOOT && HELP_IS_FREE) {
                int since =
                    scale_ticks(gameplay_event_frame_count) - usage_stats[USAGE_MAP].last_time * USAGE_TIME_UNIT;
                if (scale_ticks(216000) < since) {
                    MoveUsage *records = help_records;
                    if ((unsigned int)(records[HELP_RECORD_OPEN_MAP].level_mask & (1 << g_current_level_index)) < 1) {
                        help_request(HELP_OPEN_MAP, HELP_RECORD_OPEN_MAP);
                    }
                }
            }

            /* The lock itself: what it is, and after half a minute on it how to turn its rings. */
            {
                MoveUsage *records = help_records;
                if (records[HELP_RECORD_INVINCO_LOCK].count == 0 ||
                    records[HELP_RECORD_TRESPASSER_CONTROLS].count == 0) {
                    Hero *hero = &g_hero;
                    Moby *ground;
                    if (hero->state.current == HERO_STATE_STAND_STILL && (ground = hero->ground_moby) != 0 &&
                        ground->oclass == MOBY_CLASS_TRESPASSER_PAD &&
                        is_point_in_cuboid(&hero->motion.pos, vars->lock_place) != 0) {
                        if (records[HELP_RECORD_INVINCO_LOCK].count == 0) {
                            help_request(HELP_INVINCO_LOCK, HELP_RECORD_INVINCO_LOCK);
                        } else if (records[HELP_RECORD_TRESPASSER_CONTROLS].count == 0) {
                            vars->lock_frames++;
                            if (scale_ticks(1800) < vars->lock_frames) {
                                help_request(HELP_TRESPASSER_CONTROLS, HELP_RECORD_TRESPASSER_CONTROLS);
                            }
                        }
                    } else {
                        vars->lock_frames = 0;
                    }
                }
            }

            /* Wall kick: when the hero stands in the shaft after the third jump there and was never on top. */
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->shaft_top_place) != 0) {
                MoveUsage *usage = usage_stats;
                if (usage[USAGE_WALL_CLIMBED].count == 0 && HERO_IS_ON_FOOT) {
                    int now;
                    usage[USAGE_WALL_CLIMBED].count++;
                    now = USAGE_TIME_NOW;
                    if (usage[USAGE_WALL_CLIMBED].last_time < now) {
                        usage[USAGE_WALL_CLIMBED].last_time = USAGE_TIME_NOW;
                    }
                    usage[USAGE_WALL_CLIMBED].level_mask =
                        usage[USAGE_WALL_CLIMBED].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
                }
            }

            if (is_point_in_cuboid(&g_hero.motion.pos, vars->shaft_place) != 0 &&
                usage_stats[USAGE_WALL_CLIMBED].count == 0 &&
                ((unsigned int)g_hero.state.control_mode) >= HERO_MODE_FALL &&
                ((unsigned int)g_hero.state.control_mode) != HERO_MODE_NO_CONTROL && vars->fall_timer == 0) {
                vars->falls++;
                vars->fall_timer = scale_ticks(180);
            } else if (vars->fall_timer != 0) {
                if (HERO_IS_ON_FOOT) {
                    vars->fall_timer = 0;
                }
            }

            if (is_point_in_cuboid(&g_hero.motion.pos, vars->shaft_place) != 0 &&
                usage_stats[USAGE_WALL_CLIMBED].count == 0 && HERO_IS_ON_FOOT && vars->falls >= 3 && HELP_IS_FREE) {
                MoveUsage *records = help_records;
                if (records[HELP_RECORD_WALL_KICK].count == 0) {
                    help_request(HELP_WALL_KICK, HELP_RECORD_WALL_KICK);
                }
            }
            break;
    }
}

/* ---- Wood chips, infobot sparks, pipe ---- */

/* Moby.state of a chip */
enum WoodChipState { CHIP_FLIES = 0, CHIP_FADES = 1 };

/* pvars, set by spawn_woodcut_debris */
typedef struct WoodChipVars {
    u8 pad_00[4];
    f32 floor; /* 0x04 it fades 3 m below this */
    f32 radius; /* 0x08 */
    s16 bounces; /* 0x0C how many are left */
    s16 timer; /* 0x0E it does not bounce until this is 0 */
    Vec4 velocity; /* 0x10 per frame */
    Vec4 spin; /* 0x20 per frame */
} WoodChipVars;

extern float woodcut_debris_bounce_spin_min_degrees_gp SDATA(woodcut_debris_bounce_spin_min_degrees_gp);
extern float woodcut_debris_bounce_spin_max_degrees_gp SDATA(woodcut_debris_bounce_spin_max_degrees_gp);
/* Up to one turn per second, one way or the other. */
#define CHIP_SPIN                                                                                                   \
    (randf_sym(woodcut_debris_bounce_spin_min_degrees_gp, woodcut_debris_bounce_spin_max_degrees_gp) * DEG_TO_RAD * \
     g_frame_time)

/* A chip of the wood that a woodcut bot saws: it falls, turns, bounces a few times, and fades when it is 3 m below its
   floor. */
void wood_chip_update(Moby *moby) {
    WoodChipVars *vars = (WoodChipVars *)moby->pvars;
    float unused_pos[4];
    Vec4f *pos = &moby->pos;
    Vec4 *velocity;
    qcopy(unused_pos, pos);
    velocity = &vars->velocity;
    vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * 20.0f;
    FastVecAdd(pos, pos, velocity);
    moby->rot.x = FastAddRots(moby->rot.x, vars->spin.f[0]);
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin.f[1]);
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin.f[2]);
    switch (moby->state) {
        case CHIP_FLIES:
            if (moby->pos.z < vars->floor - 3.0f) {
                moby->state = CHIP_FADES;
            } else if (FastDecTimer(&vars->timer) != 0 && vars->bounces != 0) {
                if (coll_sphere(pos, vars->radius, COLL_NO_SHAPES, 0) != 0) {
                    Vec4 *normal = &eudora_coll_hit.normal;
                    float zero;
                    if (FastVecDot(velocity, normal) < (zero = 0.0f)) {
                        qcopy(pos, normal - 1); /* CollisionHit.pushed */
                        *(u16 *)&vars->bounces = *(u16 *)&vars->bounces - 1;
                        reflect_vector(velocity, velocity, normal);
                        FastVecScale(velocity, velocity, 0.75f);
                        vars->spin.f[0] = zero;
                        vars->spin.f[1] = CHIP_SPIN;
                        vars->spin.f[2] = CHIP_SPIN;
                    }
                }
            }
            break;
        case CHIP_FADES: {
            u32 alpha;
            moby->scale = moby->scale * 0.9f;
            alpha = moby->alpha;
            if (alpha < 4) {
                DeleteMoby(moby);
            } else {
                moby->alpha = alpha - 4;
            }
            break;
        }
    }
}

/* Sparks on the infobot in the scenes 0 and 1 of the level: it is actor 3 in the first and actor 2 in the other.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/gameplay/vendor/002e3078.c, FUN_L04_002e53a0. */
void SparksTriggerL04_Update(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (eudora_game_mode == GAME_MODE_CUTSCENE) {
                if (eudora_cutscene_state.scene == 0 || eudora_cutscene_state.scene == 1) {
                    int scene = eudora_cutscene_state.scene;
                    int actor;
                    actor = 0;
                    if (scene == 0) {
                        actor = 3;
                    } else if (scene == 1) {
                        actor = 2;
                    }
                    spawn_infobot_glow(eudora_cutscene_state.mobys[actor]);
                }
            }
            break;
    }
}

/* Moby.state of the pipe */
enum PipeState { PIPE_STARTS = 0, PIPE_WHOLE = 1, PIPE_BREAKS = 2 };

/* A pipe that any hit with damage breaks. It gives bolts. */
void pipe_update_l04(Moby *moby) {
    int is_hit = 0;
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case PIPE_STARTS:
            moby->state = PIPE_WHOLE;
            break;
        case PIPE_WHOLE:
            if (hit != 0 && hit->damage > 0.0f) {
                is_hit = 1;
            }
            if (is_hit) {
                moby->state = PIPE_BREAKS;
            }
            break;
        case PIPE_BREAKS:
            Moby_PlaySound(0, 0, moby);
            spawn_proximity_gated_bolts(moby);
            spawn_moby_break_fragments(moby, MOBY_CLASS_PIPE_PIECE, 1, MOBY_CLASS_PIPE_PIECE, 1, 1, 2);
            spawn_moby_from_placement(moby, MOBY_CLASS_PIPE_STUMP);
            DeleteMoby(moby);
            break;
    }
}
