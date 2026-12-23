/* Objects that many levels share: crates, the Decoy Glove, the Metal Detector, the Heli-Pack, lights that flare up, the
   Infobot, smoke and fire that fill a box; and three of Veldin: the crashed ship, the Horny Toads and how they take a
   hit. crate_update itself is in morphoray_chicken_and_drones.c. docs/game/shared_objects.md describes the objects.
   Starts at 0x002D1168 (was vendor_002D1168.c).
   KEPT marks a form that is not the plainest one: the plain one gives other machine code than the game has. */
#include "common.h"
#include "structs/hit_message.h"
#include "structs/vector.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/pause_menu.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/item_id.h"
#include "structs/voice.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/sound_playback.h"
#include "callees.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "game/system/memcard.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/frame_counts.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "game/system/stub.h"
#include "pvars/ammo_pickup.h"
#include "pvars/crate.h"
#include "structs/collision.h"
#include "structs/path.h"
#include "structs/camera.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/checkpoint.h"
#include "structs/flash_light.h"
#include "structs/item_def.h"
#include "structs/knockback.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/point_light.h"
#include "structs/small_records.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/world_quad.h"
#include "enums/part_type.h"
#include "pvars/decoy.h"
#include "pvars/glove.h"
#include "structs/color_fade.h"
#include "structs/wander.h"
#include "structs/hit_response.h"
#include "structs/manipulator.h"
#include "pvars/floor_button.h"
#include "pvars/metal_detector.h"
#include "pvars/infobot.h"
#include "pvars/train.h"
#include "enums/ground_type.h"
#include "enums/game_mode.h"
extern Hero g_hero;
extern char item_usage[];
extern int pad0_pressed;

/* ---- Crates ---- */

extern s32 mission_death_counts[];
extern CollisionHit coll_hit_result;
extern LevelPath *level_paths[];

/* The moby and the point that the last collision test hit. */
#define HIT_MOBY ((Moby *)coll_hit_result.moby)
#define HIT_POINT_Z (coll_hit_result.point.f[2])

/* The first point of a path that keeps drops in has a number where other paths have a length. */
#define PATH_MARK(path, point) (((Vec4 *)(path)->points)[point].i[3])
#define PATH_MARK_CRATES 16 /* and up to 256 more: how many crates of a stack use the path */

/* Puts a crate on what is below it, once, when it starts: a bolt crate is turned by 90 degrees or not, by chance. A
   crate of a group does this for the whole group, and links the crates that stand on each other.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/veldin_ship.c, FUN_L00_002cfcb8. */
void settle_crate_on_ground(Moby *moby) {
    Vec4A probe_top;
    Vec4A probe_bottom;
    Vec4A probe_up;
    Vec4A probe_down;
    Moby *member;
    Moby *other;
    CrateVars *vars;
    CrateVars *below_vars;
    Vec4f *single_pos, *pos, *top_pos, *bottom_pos;
    LevelPath *path;
    s32 group, flags_before, i, member_flags;
    Moby *below;

    vars = (CrateVars *)moby->pvars;
    group = moby->group;
    vars->flags |= CRATE_FALLS;
    if (group == 255) {
        if (moby->oclass == MOBY_CLASS_BOLT_CRATE && random_integer_below(2) != 0 && moby->rot.x == 0.0f &&
            moby->rot.y == 0.0f) {
            moby->rot.z = FastAddRots(moby->rot.z, DEG(90));
        }
        if (moby->oclass == MOBY_CLASS_NANOTECH_CRATE && moby->mission != MISSION_NONE &&
            mission_death_counts[moby->mission] < vars->needs_deaths) {
            DeleteMoby(moby);
            return;
        }
        flags_before = vars->flags;
        vars->start_pose_key = moby->pose_key;
        vars->height = 1.0f;
        vars->flags = flags_before | CRATE_PLACED;
        single_pos = &moby->pos;
        qcopy(&probe_top, single_pos);
        qcopy(&probe_bottom, single_pos);
        probe_top.z += 0.5f;
        probe_bottom.z = 0.1f;
        if (coll_line(&probe_top, &probe_bottom, COLL_NO_SHAPES, 0, 0) == 0) {
            vars->below = 0;
            return;
        }
        if (HIT_MOBY == 0) {
            moby->pos.z = HIT_POINT_Z;
            vars->below = 0;
            return;
        }
        if (is_crate_moby(HIT_MOBY) != 0)
            return;
        vars->below = 0;
        vars->flags |= CRATE_RIDES;
        if (get_moby_ride(HIT_MOBY) != 0) {
            if (moby != 0)
                *(s16 *)&moby->occlusion = 0x7F80;
            /* BUG: `member` is not set yet; it should be `moby`. That does no harm: pose_to_moby_space does
               not use it. */
            pose_to_moby_space(member, HIT_MOBY, &moby->pos, &moby->rot, &vars->attach_pos, &vars->attach_rot);
            vars->attach_lift = 0;
            vars->attach_moby = HIT_MOBY;
        }
        return;
    }

    /* Each crate of the group: what is right below it? */
    get_first_moby_in_group(&moby, group, 0, 0);
    while (moby != 0) {
        vars = (CrateVars *)moby->pvars;
        if (is_crate_moby(moby) != 0) {
            if (moby->oclass == MOBY_CLASS_BOLT_CRATE && random_integer_below(2) != 0 && moby->rot.x == 0.0f &&
                moby->rot.y == 0.0f) {
                moby->rot.z = FastAddRots(moby->rot.z, DEG(90));
            }
            if (moby->oclass == MOBY_CLASS_NANOTECH_CRATE && moby->mission != MISSION_NONE &&
                mission_death_counts[moby->mission] < vars->needs_deaths) {
                DeleteMoby(moby);
            } else {
                member_flags = vars->flags;
                vars->start_pose_key = moby->pose_key;
                vars->height = 1.0f;
                vars->flags = member_flags | CRATE_PLACED;
                pos = &moby->pos;
                qcopy(&probe_top, pos);
                qcopy(&probe_bottom, pos);
                probe_top.z += 0.5f;
                probe_bottom.z = 0.1f;
                if (coll_line(&probe_top, &probe_bottom, COLL_NO_SHAPES, 0, 0) == 0) {
                    vars->below = 0;
                } else {
                    if (HIT_MOBY == 0) {
                        moby->pos.z = HIT_POINT_Z;
                        vars->below = 0;
                    } else if (is_crate_moby(HIT_MOBY) == 0 &&
                               (u16)(HIT_MOBY->oclass - MOBY_CLASS_ESCALATOR_296) >= 2) {
                        vars->below = 0;
                        moby->update_dist = 255;
                        vars->flags |= CRATE_RIDES;
                    } else if (HIT_MOBY->pvars == 0) {
                        vars->below = 0;
                    } else if (HIT_MOBY->group != moby->group) {
                        vars->below = 0;
                    } else if (is_crate_moby(HIT_MOBY) != 0) {
                        /* Exactly on top of the crate below it, 1 up. */
                        vars->below = HIT_MOBY;
                        top_pos = &moby->pos;
                        below = HIT_MOBY;
                        qcopy(top_pos, &below->pos);
                        FastVecAdd(top_pos, top_pos, &below->rot_row2);
                        vars = (CrateVars *)HIT_MOBY->pvars;
                        if (is_crate_moby(moby) != 0) {
                            vars->above = moby;
                        } else {
                            raise_kernel_trap();
                            vars->above = 0;
                        }
                    } else {
                        vars->below = 0;
                        vars->unk_CC = 0;
                        moby->pos.z = HIT_POINT_Z;
                    }
                }
            }
        }
        get_next_moby_in_group(&moby, moby, 0, 0);
    }

    /* Each crate that stands on no other one, and then the stack on top of it. */
    get_first_moby_in_group(&member, group, 0, 0);
    while (member != 0) {
        vars = (CrateVars *)member->pvars;
        if (is_crate_moby(member) != 0 && vars->below == 0) {
            bottom_pos = &member->pos;
            qcopy(&probe_up, bottom_pos);
            qcopy(&probe_down, bottom_pos);
            probe_up.z += vars->height * 0.5f;
            probe_down.z = 0.1f;
            /* BUG: `moby` is always 0 here and in the test below; `member` is meant. */
            if (coll_line(&probe_up, &probe_down, COLL_NO_SHAPES, moby, 0) != 0) {
                if (HIT_MOBY != 0 && get_moby_ride(HIT_MOBY) != 0) {
                    if (moby != 0)
                        *(s16 *)&moby->occlusion = 0x7F80;
                    pose_to_moby_space(member, HIT_MOBY, &member->pos, &member->rot, &vars->attach_pos,
                                       &vars->attach_rot);
                    vars->attach_lift = 0;
                    vars->attach_moby = HIT_MOBY;
                    vars->flags |= CRATE_RIDES;
                }
            }
            for (moby = member; moby != 0; moby = vars->above) {
                vars = (CrateVars *)moby->pvars;
                below_vars = 0;
                if (vars->below != 0)
                    below_vars = (CrateVars *)vars->below->pvars;
                if (below_vars != 0) {
                    vars->unk_CC = below_vars->unk_CC;
                    if (below_vars->attach_moby != 0) {
                        moby->update_dist = 255;
                        vars->flags |= CRATE_RIDES;
                        qcopy(&vars->attach_pos, &below_vars->attach_pos);
                        qcopy(&vars->attach_rot, &below_vars->attach_rot);
                        vars->attach_moby = below_vars->attach_moby;
                        vars->attach_lift = below_vars->attach_lift + 1.0f;
                    }
                }
                /* An ammo or nanotech crate with another one on it loses its path when as many crates use the path as
                   it has points. The first time clears the count again (it is in a point), so it never gets there. */
                if ((vars->ammo_item != 0 || moby->oclass == MOBY_CLASS_NANOTECH_CRATE) && vars->above != 0 &&
                    vars->path != -1) {
                    path = level_paths[vars->path];
                    if (path->count == 0) {
                        vars->path = -1;
                    } else {
                        s32 mark = PATH_MARK(path, 0);
                        if (mark == 1 || mark == 3) {
                            vars->path = -1;
                        } else if (mark == PATH_MARK_CRATES + 257) {
                            vars->path = -1;
                        } else if ((u32)(mark - (PATH_MARK_CRATES + 1)) < 256) {
                            if (mark - PATH_MARK_CRATES >= path->count) {
                                vars->path = -1;
                            } else {
                                PATH_MARK(path, 0) = mark + 1;
                            }
                        } else {
                            PATH_MARK(path, 0) = PATH_MARK_CRATES + 1;
                            for (i = 0; i < level_paths[vars->path]->count; i++) {
                                level_paths[vars->path]->points[i].w = 0.0f;
                            }
                        }
                    }
                }
            }
        }
        get_next_moby_in_group(&member, member, 0, 0);
    }

    /* Works out how far the crates are from each other, and does nothing with it. */
    get_first_moby_in_group(&moby, group, 0, 0);
    while (moby != 0) {
        if (is_crate_moby(moby) != 0) {
            get_next_moby_in_group(&other, moby, 0, 0);
            while (other != 0) {
                if (is_crate_moby(other) != 0) {
                    fast_vec_dist(&moby->pos, &other->pos);
                }
                get_next_moby_in_group(&other, other, 0, 0);
            }
        }
        get_next_moby_in_group(&moby, moby, 0, 0);
    }
}
/* seven words that crate_drop_bolts copies to the stack and never reads */
typedef struct UnusedWords {
    s32 v[7];
} UnusedWords;
extern UnusedWords l00_crate_drop_unused_stack_copy_source;
extern s32 g_current_level_index MACRO_ADDR;
extern s32 current_moby_mission_complete MACRO_ADDR;
/* How fast the ammo of a crate flies apart and up, a second. */
extern f32 crate_drop_horizontal_launch_speed_max_gp SDATA(crate_drop_horizontal_launch_speed_max_gp);
extern f32 crate_drop_vertical_launch_speed_min_gp SDATA(crate_drop_vertical_launch_speed_min_gp);
extern f32 crate_drop_vertical_launch_speed_max_gp SDATA(crate_drop_vertical_launch_speed_max_gp);
extern f32 g_frame_time MACRO_ADDR;
extern f32 g_frame_time_sq MACRO_ADDR;
/* KEPT: through $gp only here. */
extern f32 frame_time_sq_gp SDATA(g_frame_time_sq);

#define DROP_GRAVITY 10.8f /* of what falls out of a crate: a second, in each second */

void func_L00_002D19E8_r(void *) __asm__("func_L00_002D19E8");

/* A crate is broken: lets out what is in it, and counts it as gone. Bolts for most; ammo for an ammo crate, thrown so
   that it lands inside of vars->path. A nanotech crate has its ball already (create_linked_nanotech_ball).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002cfcb8.c, FUN_L00_002d0538. */
void func_L00_002D19E8_r(void *crate) {
    Moby *moby = crate;
    UnusedWords unused;
    Vec4f v20, place, turn;
    s32 item;
    f32 fall_time, other_time;
    s32 count, i;
    CrateVars *vars;
    Moby *ammo;
    AmmoPickupVars *ammo_vars;
    s16 oclass;
    f32 angle, speed, frames;

    vars = (CrateVars *)moby->pvars;
    oclass = moby->oclass;
    unused = l00_crate_drop_unused_stack_copy_source;
    item = vars->ammo_item == 0;
    if (oclass == MOBY_CLASS_NANOTECH_CRATE)
        item = 0;
    if (item) {
        /* BUG: works out how the moby under it moves it, and does nothing with that. */
        clear_vector(&v20);
        if (*(s32 *)&vars->attach_moby) {
            if (moby)
                *(s16 *)&moby->occlusion = 0x7F80;
            RotateWithMoby(moby, vars->attach_moby, &moby->pos, &moby->rot, &place, &turn);
            FastVecSub(&v20, &place, &moby->pos);
        }
        /* The bolts of the crates at one place in Quartu do not count for the total. */
        if (g_current_level_index == LEVEL_QUARTU && absolute_float(moby->pos.x - 166.0f) < 6.0f &&
            absolute_float(moby->pos.y - 193.0f) < 6.0f) {
            s32 mission_complete = current_moby_mission_complete;
            current_moby_mission_complete = 0;
            SetDeathBits(moby, DROP_MOVES_ALONG, -1);
            current_moby_mission_complete = mission_complete;
            return;
        }
        SetDeathBits(moby, DROP_MOVES_ALONG, vars->path);
        return;
    }
    if (oclass != MOBY_CLASS_NANOTECH_CRATE) {
        switch (vars->ammo_kind) {
            case CRATE_AMMO_BOMB_GLOVE:
                item = ITEM_BOMB_GLOVE;
                break;
            case CRATE_AMMO_DEVASTATOR:
                item = ITEM_DEVASTATOR;
                break;
            case CRATE_AMMO_VISIBOMB:
                item = ITEM_VISIBOMB;
                break;
            case CRATE_AMMO_BLASTER:
                item = ITEM_BLASTER;
                break;
            case CRATE_AMMO_PYROCITOR:
                item = ITEM_PYROCITOR;
                break;
            case CRATE_AMMO_MINE_GLOVE:
                item = ITEM_MINE_GLOVE;
                break;
            case CRATE_AMMO_TESLA_CLAW:
                item = ITEM_TESLA_CLAW;
                break;
            case CRATE_AMMO_GLOVE_OF_DOOM:
                item = ITEM_GLOVE_OF_DOOM;
                break;
            case CRATE_AMMO_RYNO:
                item = ITEM_RYNO;
                break;
            case CRATE_AMMO_DRONE_DEVICE:
                item = ITEM_DRONE_DEVICE;
                break;
            case CRATE_AMMO_DECOY_GLOVE:
                item = ITEM_DECOY_GLOVE;
                break;
            case CRATE_AMMO_CHOSEN:
            default:
                item = -1; /* ChooseDropItem takes one */
                break;
        }
        count = ChooseDropItem(moby, &item);
        for (i = 0; i < count; i++) {
            ammo = spawn_ammo_pickup(&moby->pos, item, -1, 0);
            if (!ammo)
                break;
            ammo_vars = (AmmoPickupVars *)ammo->pvars;
            ammo_vars->crate_pose_key = vars->start_pose_key;
            angle = random_angle_radians();
            speed = random_float_between(0.0f, crate_drop_horizontal_launch_speed_max_gp) * g_frame_time;
            ammo_vars->velocity.x = FastCos(angle) * speed;
            {
                f32 side = FastSin(angle) * speed;
                {
                    f32 fastest = crate_drop_vertical_launch_speed_max_gp,
                        slowest = crate_drop_vertical_launch_speed_min_gp;
                    ammo_vars->velocity.z = 0.0f;
                    ammo_vars->velocity.y = side;
                    ammo_vars->velocity.z = random_float_between(slowest, fastest) * g_frame_time;
                }
            }
            if (vars->path >= 0) {
                /* Where will it land? If that is behind the path, fly slower: to a quarter before it. */
                s32 solutions =
                    solve_quadratic_equation(&fall_time, &other_time, frame_time_sq_gp * DROP_GRAVITY * -0.5f,
                                             ammo_vars->velocity.z - frame_time_sq_gp * DROP_GRAVITY * -0.5f,
                                             ammo->pos.z - level_paths[vars->path]->points[0].z);
                frames = 120.0f;
                if ((f32)solutions >= 1.0f && fall_time > 0.0f && fall_time < 120.0f)
                    frames = fall_time;
                FastVecScale(&v20, &ammo_vars->velocity, frames);
                FastVecAdd(&v20, &v20, &moby->pos);
                find_path_crossing(vars->path, &moby->pos, &v20, &place);
                FastVecSub(&v20, &place, &ammo->pos);
                v20.z = 0.0f;
                vec_scale_to_length(&turn, &v20, 0.25f);
                FastVecSub(&v20, &v20, &turn);
                FastVecScale(&v20, &v20, 1.0f / frames);
                ammo_vars->velocity.x = v20.x;
                ammo_vars->velocity.y = v20.y;
            }
        }
    }
    /* Only to count it as gone, without bolts. */
    if (moby->bolts)
        moby->bolts = 0;
    SetDeathBits(moby, DROP_MOVES_ALONG, -1);
}
extern int truncate_float_to_s32(float);

extern int level_frame_count MACRO_ADDR;
extern int crate_break_sound_frame MACRO_ADDR;
extern int crate_break_effect_frame MACRO_ADDR;
extern int free_moby_slot_count MACRO_ADDR;
extern CameraSystem gCameraLvl;
extern Vec4 level_camera_pos; /* gCameraLvl.pos */
extern Vec4A crate_debris_piece_offsets[];
extern Vec4A crate_debris_piece_rotations[];
extern IntVec6 crate_spark_start_colors;
extern IntVec6 crate_spark_end_colors;
extern float cpu_frame_load MACRO_ADDR;

/* Kinds of crates that no level has. */
#define CRATE_CLASS_503 503
#define CRATE_CLASS_504 504
#define CRATE_CLASS_506 506
#define METAL_CRATE_NEW 507 /* and three more, with more dents */

/* The classes of the pieces of each kind: this one is a board, the next number a splinter. */
#define PIECES_OF_503 351
#define PIECES_OF_504 360
#define PIECES_OF_506 366
#define PIECES_OF_METAL 369
#define PIECES_OF_OTHERS 149

/* A crate breaks: sound, sparks, boards and splinters. It leaves its stack, and the two around it look for the ground
   again. blows_up: an Oom-oom box also gets the fire of its blast. There are fewer boards and splinters when few mobys
   are free; when another crate broke in this frame or the last one, there is no second sound and the fire is smaller.
   KEPT: `hit`, the message that broke it, comes as a number. */
void break_crate(void *crate, int blows_up, int hit) {
    Moby *m = crate;
    HitMessage *message = (HitMessage *)hit;
    CrateVars *vars;
    Moby *piece;
    int pieces_class = 0;
    int another_broke = 0;
    int splinters = 0;
    int boards = 0;
    int k;
    int bounces;
    float place[4];
    float push[4];
    float camera_turn[4];
    float camera_basis[3][4];
    float velocity[4];
    float work[4]; /* a place, then the way to the camera */
    float angles[4];
    int start_colors[8];
    int end_colors[8];

    float speed, camera_distance, slower, f, sparks_near;
    int *start_color, *end_color;
    int life, smoke_life, shortest, longest, smoke_shortest, smoke_longest;

    vars = (CrateVars *)m->pvars;
    if (absolute_int(level_frame_count - crate_break_sound_frame) >= 2) {
        if (m->oclass == CRATE_CLASS_506)
            Sound_PlayClassSound(0, 0, m, MOBY_CLASS_BOLT_CRATE);
        else
            Moby_PlaySound(0, 0, m);
        crate_break_sound_frame = level_frame_count;
    }
    if (absolute_int(level_frame_count - crate_break_effect_frame) >= 2)
        crate_break_effect_frame = level_frame_count;
    else
        another_broke = 1;

    if (vars->above) {
        CrateVars *above_vars = (CrateVars *)vars->above->pvars;
        above_vars->below = vars->below;
        ((CrateVars *)vars->above->pvars)->flags |= CRATE_FALLS;
    }
    if (vars->below) {
        if (is_crate_moby(((CrateVars *)vars->below->pvars)->above) == 0)
            raise_kernel_trap();
        ((CrateVars *)vars->below->pvars)->above = vars->above;
        ((CrateVars *)vars->below->pvars)->flags |= CRATE_FALLS;
    }

    qcopy(place, &m->pos);
    place[2] = place[2] + 0.3f;
    spawn_twinkle_particle(place, 1, 0x40808080, 0.3f, 1.01f, 1.075f, 0.05f, 50000.0f);
    for (k = 4; k >= 0; k--)
        spawn_twinkle_particle(place, 1, 0x40808080, 0.3f, 1.01f, 1.07f, 0.05f, 50000.0f);

    /* Which way it is pushed: worked out, but not used. */
    if (message != 0) {
        qcopy(push, &message->push);
    } else {
        FastVecSub(push, &m->pos, &g_hero.moby->pos);
    }

    switch ((short)((unsigned short)m->oclass - MOBY_CLASS_BOLT_CRATE)) {
        case MOBY_CLASS_NANOTECH_CRATE - MOBY_CLASS_BOLT_CRATE:
            pieces_class = MOBY_CLASS_NANOTECH_CRATE_FRAGMENT_348;
            break;
        case CRATE_CLASS_503 - MOBY_CLASS_BOLT_CRATE:
            pieces_class = PIECES_OF_503;
            break;
        case MOBY_CLASS_METAL_CRATE - MOBY_CLASS_BOLT_CRATE:
            pieces_class = MOBY_CLASS_METAL_CRATE_FRAGMENT_354;
            break;
        case MOBY_CLASS_BOLT_CRATE - MOBY_CLASS_BOLT_CRATE:
        case MOBY_CLASS_AMMO_CRATE - MOBY_CLASS_BOLT_CRATE:
            pieces_class = MOBY_CLASS_CRATE_FRAGMENT_357;
            break;
        case CRATE_CLASS_504 - MOBY_CLASS_BOLT_CRATE:
            pieces_class = PIECES_OF_504;
            break;
        case MOBY_CLASS_OOM_OOM_BOX - MOBY_CLASS_BOLT_CRATE:
            pieces_class = MOBY_CLASS_EXPLOSIVE_CRATE_FRAGMENT_363;
            break;
        case CRATE_CLASS_506 - MOBY_CLASS_BOLT_CRATE:
            pieces_class = PIECES_OF_506;
            break;
        case METAL_CRATE_NEW - MOBY_CLASS_BOLT_CRATE:
        case METAL_CRATE_NEW + 1 - MOBY_CLASS_BOLT_CRATE:
        case METAL_CRATE_NEW + 2 - MOBY_CLASS_BOLT_CRATE:
        case METAL_CRATE_NEW + 3 - MOBY_CLASS_BOLT_CRATE:
            pieces_class = PIECES_OF_METAL;
            break;
        default:
            pieces_class = PIECES_OF_OTHERS;
            break;
    }

    if (free_moby_slot_count >= 201) {
        boards = 4;
        splinters = 4;
    } else if (free_moby_slot_count >= 151) {
        boards = 2;
        splinters = 2;
    } else if (free_moby_slot_count >= 101) {
        boards = 2;
        splinters = 1;
    } else if (free_moby_slot_count >= 51) {
        boards = 1;
        splinters = 0;
    } else {
        boards = 1;
        splinters = 0;
    }

    /* The boards come from the side of the crate that the camera sees. */
    f = fast_atan2(gCameraLvl.pos.f[0] - m->pos.x, gCameraLvl.pos.f[1] - m->pos.y);
    f = FastSubRots(f, m->rot.z);
    camera_distance = f + 3.1415925f;
    camera_distance = FastNormalizeAngle((float)truncate_float_to_s32(camera_distance / 1.57f) * 1.57f);
    clear_vector(camera_turn);
    camera_turn[2] = camera_distance;
    euler_rotation_basis(camera_basis, camera_turn);

    {
        for (k = 0; k < boards; k++) {
            transform_vector_by_basis(work, &crate_debris_piece_offsets[k], camera_basis);
            FastVecAdd(work, work, &m->pos);
            qcopy(angles, &crate_debris_piece_rotations[k]);
            angles[2] = FastAddRots(angles[2], camera_turn[2]);
            FastVecSub(velocity, work, &m->pos);
            velocity[2] = 0.0f;
            f = random_float_between(1.0f, 5.0f);
            vec_scale_to_length(velocity, velocity, f * g_frame_time);
            velocity[2] = random_float_between(4.0f, 9.0f) * g_frame_time;
            bounces = random_integer_below(2);
            piece = (Moby *)spawn_crate_debris(m, velocity, work, angles, pieces_class, bounces, 1.0f, 1.0f);
            if (piece) {
                qcopy(&piece->rot, &crate_debris_piece_rotations[k]);
                piece->rot.z = FastAddRots(piece->rot.z, camera_turn[2]);
                moby_build_matrix(piece);
            }
        }
    }

    for (k = 0; k < splinters; k++) {
        work[0] = random_float_between(-0.5f, 0.5f);
        work[1] = random_float_between(-0.5f, 0.5f);
        work[2] = random_float_between(0.0f, 1.0f);
        FastVecAdd(work, work, &m->pos);
        f = random_float_between(6.0f, 12.0f) * g_frame_time;
        random_vector(velocity, f, f);
        if (velocity[2] < 0.0f)
            velocity[2] = -velocity[2];
        f = random_angle_radians();
        bounces = 1;
        angles[0] = f;
        angles[2] = random_angle_radians();
        if (random_integer_below(6) == 0)
            bounces = truncate_float_to_s32(random_float_between(3.0f, 6.0f));
        spawn_crate_debris(m, velocity, work, angles, pieces_class + 1, bounces, 0.25f, 0.5f);
    }

    m->collision = 0;
    m->state = CRATE_BROKEN;
    m->flags = m->flags | MOBY_HIDDEN;
    m->command = scale_ticks(15);

    sparks_near = 8.0f;
    if (blows_up != 0) {
        int sparks;
        if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD)
            vars->blast_frames = scale_ticks(5);
        else
            vars->blast_frames = 1;

        vec_scale_to_length(velocity, &m->rot_row2, 0.5f); /* the middle of the crate */
        FastVecAdd(velocity, velocity, &m->pos);
        FastVecSub(work, &level_camera_pos, &m->pos);
        clear_vector(angles); /* the glow and the sparks do not fly with anything */
        /* Fewer and slower sparks near the camera. */
        camera_distance = FastVecLength(work);
        sparks = 10;
        if (camera_distance < sparks_near)
            sparks = truncate_float_to_s32(camera_distance) + 2;
        slower = 0.0f;
        if (camera_distance < 7.0f)
            slower = 7.0f - camera_distance;
        if (another_broke != 0) {
            if (sparks >= 7)
                sparks = 6;
        }

        {
            int i;
            for (i = 0; i < sparks; i++) {
                f = random_float_between(8.0f, 10.0f);
                *(IntVec6 *)start_colors = crate_spark_start_colors;
                speed = f * g_frame_time;
                *(IntVec6 *)end_colors = crate_spark_end_colors;
                speed = speed - slower * g_frame_time;
                start_color = start_colors + random_integer_below(6);
                end_color = end_colors + random_integer_below(6);
                shortest = scale_ticks(15);
                longest = scale_ticks(20);
                life = random_int_between(shortest, longest);
                smoke_shortest = scale_ticks(25);
                smoke_longest = scale_ticks(30);
                smoke_life = random_int_between(smoke_shortest, smoke_longest);
                spawn_fire_particle(velocity, angles, *start_color, *end_color, 400000.0f, life, smoke_life, 0, 0,
                                    speed);
            }
        }

        /* Balls of light: white, orange and red. */
        if (cpu_frame_load < 0.95f && 9.0f < camera_distance && another_broke == 0) {
            speed = 4.0f;
            shortest = scale_ticks(15);
            spawn_glow_particle(m, velocity, angles, speed, shortest, 127, 127, 127, 32);
            shortest = scale_ticks(24);
            spawn_glow_particle(m, velocity, angles, speed, shortest, 127, 32, 0, 32);
            shortest = scale_ticks(20);
            spawn_glow_particle(m, velocity, angles, speed, shortest, 127, 64, 0, 48);
        }
        shortest = scale_ticks(27);
        spawn_glow_particle(m, velocity, angles, 3.5f, shortest, 96, 16, 0, 64);
        shortest = scale_ticks(29);
        spawn_glow_particle(m, velocity, angles, 3.0f, shortest, 32, 0, 0, 32);
    }
}
extern Vec4 level_coll_hit_point; /* coll_hit_result.point */

/* Moves a crate and the whole stack that it is in, from the bottom up, once a frame. Each falls to the ground, to the
   crate below it or to its place on the moby that carries it, and breaks when it comes down on the hero. */
void update_crate_stack_motion(Moby *crate) {
    float fall_from[4];
    float fall_to[4];
    float landing[4];
    float hero_place[4];
    float carried_place[4];
    float old_pos[4];
    float old_rot[4];
    float step[4];
    CrateVars *vars = (CrateVars *)crate->pvars;
    Moby *next;
    Moby *below;
    Moby *bottom;
    Vec4f *hero_pos;
    char *hero;
    float limit, step_sq, fall, floor_fall, capped, speed, stack_speed, height, left, length;
    int lands, flags;
    if (vars->last_frame == level_frame_count)
        return;
    next = crate;
    do {
        bottom = next;
        next = ((CrateVars *)bottom->pvars)->below;
    } while (next != 0);
    next = bottom;
    do {
        crate = next;
        vars = (CrateVars *)crate->pvars;
        flags = vars->flags;
        next = vars->above;
        if ((flags & CRATE_FALLS) == 0)
            vars->flags = flags & ~CRATE_SETTLED;
        vars->flags = vars->flags & ~CRATE_FALLS;
        if (is_crate_moby(crate) == 0)
            return;
        if (vars->flags & CRATE_FROZEN)
            return;
        vars->last_frame = level_frame_count;
        if (crate->state != CRATE_STARTS) {
            /* It comes down on the hero: it breaks. */
            hero_pos = &g_hero.motion.pos;
            FastVecSub(hero_place, hero_pos, &crate->pos);
            transform_vector_by_basis(hero_place, hero_place, &crate->rot_row0);
            if (absolute_float(hero_place[0]) < 0.55f && absolute_float(hero_place[1]) < 0.55f && hero_place[2] < 0 &&
                (hero = (char *)hero_pos - 128, /* KEPT: g_hero, from its motion.pos */
                 -(((Hero *)hero)->capsule_top + ((Hero *)hero)->capsule_radius) < hero_place[2]) &&
                (crate->state == CRATE_WHOLE || crate->state == CRATE_TICKS)) {
                break_crate(crate, crate->oclass == MOBY_CLASS_OOM_OOM_BOX, 0);
                crate_drop_bolts(crate);
            }
            /* It falls faster, up to 0.3 a frame. */
            step_sq = g_frame_time_sq;
            fall = vars->motion.z - step_sq * 9.8f;
            vars->motion.z = fall;
            floor_fall = !(fall < -0.3f) ? fall : -0.3f;
            vars->motion.z = floor_fall;
            limit = 0.3f;
            capped = limit;
            if (!(limit < floor_fall))
                capped = floor_fall;
            vars->motion.z = capped;
            if (*(int *)&vars->attach_moby != 0) {
                /* Carried by a moby: down to that one, or to the crate below it, and along with it. */
                if (*(int *)&vars->below == 0) {
                    speed = vars->motion.w - step_sq * 10.0f;
                    vars->motion.w = speed;
                    left = ApproachValue(&vars->attach_lift, 0.0f, absolute_float(speed));
                    if (left == 0.0f)
                        vars->motion.w = 0.0f;
                } else {
                    stack_speed = vars->motion.w - step_sq * 10.0f;
                    vars->motion.w = stack_speed;
                    height = ((CrateVars *)vars->below->pvars)->attach_lift + 1.0f;
                    left = ApproachValue(&vars->attach_lift, height, absolute_float(stack_speed));
                    if (left == 0.0f)
                        vars->motion.w = 0;
                }
                qcopy(carried_place, &vars->attach_pos);
                carried_place[2] = carried_place[2] + vars->attach_lift;
                if (crate != 0)
                    *(s16 *)&crate->occlusion = 0x7F80;
                qcopy(old_pos, &crate->pos);
                qcopy(old_rot, &crate->rot);
                pose_from_moby_space((int)crate, vars->attach_moby, carried_place, &vars->attach_rot, &crate->pos,
                                     &crate->rot);
                if (((MobyRide *)get_moby_ride(vars->attach_moby))->flags & MOBY_RIDE_FULL_STEP) {
                    qcopy(&vars->attach_pos, carried_place);
                    vars->attach_pos.z = vars->attach_pos.z - vars->attach_lift;
                }
                FastVecSub(step, &crate->pos, old_pos);
                step[3] = vars->motion.w;
                qcopy(&vars->motion, step);
                get_moby_ride_from_poses(&vars->ride, &vars->motion, old_rot, &crate->rot);
            } else {
                if (*(int *)&vars->below == 0) {
                    qcopy(fall_from, &crate->pos);
                    qcopy(fall_to, &crate->pos);
                    fall_from[2] = fall_from[2] + vars->height * 0.75f;
                    fall_to[2] = fall_to[2] + vars->motion.z;
                    lands = coll_line(fall_from, fall_to, COLL_NO_SHAPES, 0, 0);
                    qcopy(landing, &level_coll_hit_point);
                } else {
                    qcopy(landing, &vars->below->pos);
                    landing[2] = landing[2] + 1.0f;
                    lands = 0;
                    if (crate->pos.z + vars->motion.z < landing[2])
                        lands = 1;
                }
                if (lands != 0) {
                    /* An Oom-oom box that lands hard, or that something lands hard on, starts to tick. */
                    length = FastVecLength(&vars->motion);
                    if (g_frame_time * 0.5f < length) {
                        if (crate->oclass == MOBY_CLASS_OOM_OOM_BOX && crate->state == CRATE_WHOLE) {
                            crate->command = 0;
                            crate->state = CRATE_TICKS;
                        } else {
                            below = vars->below;
                            if (below != 0 && below->oclass == MOBY_CLASS_OOM_OOM_BOX && below->state == CRATE_WHOLE) {
                                below->state = CRATE_TICKS;
                                vars->below->command = 0;
                            }
                        }
                    }
                    crate->pos.z = landing[2];
                    *(int *)&vars->motion.z = 0;
                } else {
                    vars->flags = vars->flags | CRATE_FALLS;
                    FastVecAdd(&crate->pos, &crate->pos, &vars->motion);
                }
            }
        }
    } while (next != 0);
}

/* ---- The crashed ship of Veldin ---- */
/* Moby.state of the ship of Veldin */
enum VeldinShipState {
    SHIP_STARTS = 0,
    SHIP_FIRST_DRAW = 1, /* its reflections have to be worked out, even far away */
    SHIP_DRAWN = 2
};

typedef struct VeldinShipVars {
    f32 matrix[4][4]; /* 0x00 of its joint */
    s32 blend_frames; /* 0x40 the reflections go from the old ones to the new ones for so long */
} VeldinShipVars;

#define SHIP_VERTICES 102
#define SHIP_QUADS 74

extern s32 veldin_ship_glow_alpha_a SDATA(veldin_ship_glow_alpha_a);
extern s32 veldin_ship_glow_alpha_b SDATA(veldin_ship_glow_alpha_b);
extern s32 veldin_ship_glow_alpha_c SDATA(veldin_ship_glow_alpha_c);
extern s32 veldin_ship_glow_alpha_d SDATA(veldin_ship_glow_alpha_d);
extern s32 veldin_ship_glow_alpha_fix SDATA(veldin_ship_glow_alpha_fix);
extern s32 veldin_ship_glow_texture SDATA(veldin_ship_glow_texture);
extern s32 veldin_ship_glow_color SDATA(veldin_ship_glow_color);
extern Vec4A ship_vertices[];
extern s16 ship_quad_indices[][4][3]; /* for each corner: the vertex, and two numbers that nothing reads */
extern Vec4A ship_normals[];
extern Vec4A ship_world_vertices[];
extern f32 ship_reflection_uvs[][2];
extern f32 ship_previous_uvs[][2];
/* KEPT: here the name of a texture comes back as 64 bits. */
extern u64 GetEffectTex_v(s32) __asm__("func_001F4868");

/* Draws the shine of the ship: a picture that is mirrored in it, so it moves with the camera. That is worked out only
   when the camera is within 16 to each side; the first second after that it goes over from the old shine to the new. */
void veldin_ship_draw(Moby *m) {
    CornerQuad quad;
    Vec4A normal, mirrored, view;
    VeldinShipVars *vars = (VeldinShipVars *)m->pvars;
    s32 i, j, index, near = 0;
    f32 blend, len, x, y;

    quad.tex0 = GetEffectTex_v(veldin_ship_glow_texture);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = (u64)(s64)veldin_ship_glow_alpha_a | ((u64)(s64)veldin_ship_glow_alpha_b << 2) |
                 ((u64)(s64)veldin_ship_glow_alpha_c << 4) | ((u64)(s64)veldin_ship_glow_alpha_d << 6) |
                 ((u64)(s64)veldin_ship_glow_alpha_fix << 32);
    quad.clamp = 0;
    quad.color[0] = quad.color[1] = quad.color[2] = quad.color[3] = veldin_ship_glow_color;
    if (absolute_float(gCameraLvl.pos.f[0] - m->pos.x) < 16.0f &&
        absolute_float(gCameraLvl.pos.f[1] - m->pos.y) < 16.0f)
        near = 1;
    if (near || m->state == SHIP_FIRST_DRAW) {
        m->command = 1; /* the shine is new */
        fast_dec_timer(&vars->blend_frames);
        blend = IntToFloat(vars->blend_frames);
        blend /= IntToFloat(scale_ticks(60));
        for (i = 0; i < SHIP_VERTICES; i++) {
            /* The way from the camera to the vertex, mirrored at the surface, chooses the place in the picture. */
            transform_vector(&ship_world_vertices[i], &ship_vertices[i], vars);
            FastVecSub(&view, &ship_world_vertices[i], &level_camera_pos);
            vec_scale_to_length(&view, &view, 1.0f);
            transform_vector(&normal, &ship_normals[i], vars);
            vec_scale_to_length(&normal, &normal, 0.1f);
            len = FastVecDot(&normal, &view);
            FastVecScale(&mirrored, &normal, len + len);
            FastVecSub(&mirrored, &view, &mirrored);
            vec_scale_to_length(&mirrored, &mirrored, 1.0f);
            mirrored.z += 1.0f;
            len = square_root(mirrored.z + mirrored.z);
            len += len;
            if (m->state == SHIP_FIRST_DRAW || vars->blend_frames == 0) {
                ship_reflection_uvs[i][0] = mirrored.x / len + 0.5f;
                ship_reflection_uvs[i][1] = mirrored.y / len + 0.5f;
            } else {
                x = mirrored.x / len + 0.5f;
                y = mirrored.y / len;
                ship_reflection_uvs[i][0] = x + (ship_previous_uvs[i][0] - x) * blend;
                x = y + 0.5f;
                ship_reflection_uvs[i][1] = x + (ship_previous_uvs[i][1] - x) * blend;
            }
        }
        if (m->state == SHIP_FIRST_DRAW)
            m->state = SHIP_DRAWN;
    } else {
        if (m->command == 1) {
            m->command = 0;
            for (i = 0; i < SHIP_VERTICES; i++) {
                ship_previous_uvs[i][0] = ship_reflection_uvs[i][0];
                ship_previous_uvs[i][1] = ship_reflection_uvs[i][1];
                transform_vector(&ship_world_vertices[i], &ship_vertices[i], vars);
            }
        } else {
            for (i = 0; i < SHIP_VERTICES; i++)
                transform_vector(&ship_world_vertices[i], &ship_vertices[i], vars);
        }
        vars->blend_frames = scale_ticks(60);
    }
    for (i = 0; i < SHIP_QUADS; i++) {
        for (j = 0; j < 4; j++) {
            index = ship_quad_indices[i][j][0];
            qcopy(&quad.corner[j], &ship_world_vertices[index]);
            quad.uv[j][0] = ship_reflection_uvs[index][0];
            quad.uv[j][1] = ship_reflection_uvs[index][1];
        }
        draw_world_quad(&quad, 0, 0);
    }
}
extern s32 level_game_mode MACRO_ADDR;
extern s32 level_cutscene_scene[]; /* cutscene_state.scene */


/* The crashed ship of Ratchet. It is not there in the scenes 0, 1, 2 and 4 of the level.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002cfcb8.c, FUN_L00_002d1e80. */
void veldin_ship_update(Moby *m) {
    VeldinShipVars *vars = (VeldinShipVars *)m->pvars;
    if (m->state == SHIP_STARTS) {
        m->state = SHIP_FIRST_DRAW;
        m->command = 1;
        vars->blend_frames = 0;
    }
    if (level_game_mode == GAME_MODE_CUTSCENE && (level_cutscene_scene[0] < 3 || level_cutscene_scene[0] == 4)) {
        m->visible = 0;
        m->flags |= MOBY_HIDDEN;
    } else {
        m->visible = 1;
        m->flags &= ~MOBY_HIDDEN;
    }
    get_moby_joint_matrix_in_level(m, 0, vars);
    if (m->visible)
        add_late_draw_callback(veldin_ship_draw, m);
}

/* ---- The Decoy Glove ---- */

typedef float GloveVec[4] __attribute__((aligned(16)));

extern unsigned char pad_globals_base[];
#define PAD ((PadState *)VIA_BASE(g_controller_state))
#define AIMS (PAD->held & (PAD_L2 | PAD_L1))
#define DECOY_RANGE (AIMS ? 3.5f : 2.5f)
#define DECOY_GRAVITY 9.0f /* a second, in each second */
#define GOLD_DECOY 1900 /* class of the Decoy of the gold glove */

/* Works out the velocity for the Decoy in the hand and puts it in its DecoyVars: straight ahead, or with L1 or L2 to
   where the camera looks. The same as compute_glove_of_doom_throw_velocity, for a Decoy. */
void decoy_glove_aim_throw(int glove, GloveVars *vars, float *grip) {
    GloveVec pos_vec;
    float camera[3][4] __attribute__((aligned(16)));
    float view[4][4] __attribute__((aligned(16)));
    GloveVec ahead, target, aim, unused, end;
    Moby *decoy;
    DecoyVars *decoy_vars;
    float rise, distance, yaw, height, pitch, length, root;
    int hit;
    float range;
    float *pos = pos_vec;

    *(VecQuad *)pos = *(VecQuad *)grip;
    copy_matrix3x4(camera, &gCameraLvl);
    matrix_from_basis_rows(view, camera);
    decoy = vars->held;
    if (decoy == 0)
        return;
    decoy_vars = (DecoyVars *)decoy->pvars;
    /* Straight ahead, as far as the range. */
    *(VecQuad *)ahead = 0;
    ahead[0] = 1.0f;
    transform_vector_by_basis(ahead, ahead, g_hero.basis);
    {
        Hero *hero = &g_hero;
        GLOVE_HAND_POS(pos, *hero, 0.390819997f)
        fast_atan2(ahead[0], ahead[1]);
        range = DECOY_RANGE;
        FastVecScale(target, ahead, range);
        FastVecAdd(target, target, pos);
        if (AIMS && hero->item_use_locked == 0) {
            /* Along the camera, from 80 degrees down to 34 up. The range is shorter upwards. */
            *(VecQuad *)aim = 0;
            aim[2] = 1.0f;
            transform_vector(aim, aim, view);
            hit = 0;
            FastSubRots(hero->moby->rot.z, fast_atan2(aim[0], aim[1]));
            yaw = fast_atan2(aim[0], aim[1]);
            pitch = fast_atan2(vector_length_xy(aim), aim[2]);
            if (DEG(34) < pitch)
                pitch = DEG(34);
            if (pitch < -DEG(80))
                pitch = -DEG(80);
            BuildSphericalOffset(aim, DECOY_RANGE, yaw, pitch);
            qcopy(unused, &gCameraLvl.pos);
            length = vector_length_xy(aim);
            {
                float z = aim[2];
                if (length != 0.0f) {
                    rise = z / length;
                } else {
                    rise = z / 0.01f;
                }
            }
            root = square_root(g_frame_time_sq * DECOY_GRAVITY * DECOY_RANGE * 0.5f);
            distance = (root + root) * root * (1.0f - rise) / (g_frame_time_sq * DECOY_GRAVITY);
            height = rise * distance;
            if (0.0f < distance) {
                aim[0] = FastCos(yaw) * distance;
                aim[1] = FastSin(yaw) * distance;
                aim[2] = height;
                FastVecAdd(end, &level_camera_pos, aim);
                /* To what the camera looks at; if that is nothing in the range, five times as far. */
                if (coll_line(&level_camera_pos, end, COLL_NO_SHAPES, glove, 0) && HIT_MOBY != g_hero.moby) {
                    qcopy(target, &coll_hit_result.point);
                    hit = 1;
                    yaw = fast_atan2(target[0] - pos[0], target[1] - pos[1]);
                }
                if (hit == 0) {
                    rise = 5.0f;
                    target[0] = FastCos(yaw) * distance * rise;
                    target[1] = FastSin(yaw) * distance * rise;
                    target[2] = height * rise;
                    FastVecAdd(target, target, &level_camera_pos);
                }
            }
        } else {
            g_hero.throw_target = 0;
        }
    }
    compute_glove_of_doom_launch_velocity(pos, target, decoy_vars->velocity.f, g_frame_time_sq * DECOY_GRAVITY,
                                          0.00001f, DECOY_RANGE);
}

extern short decoy_list[];
extern int gameplay_event_frame_count MACRO_ADDR;
extern u8 gold_weapon_purchased[];

/* Decoy Glove: one frame. Holds a Decoy, aims it and throws it, as the Glove of Doom does with its ball. When the hero
   just got the gold version, the Decoy in the hand is changed for a gold one.
   Adapted from Lombyte's project (GPL-3.0) for PAL: none. */
void decoy_glove_update(Moby *moby) {
    extern void DeleteMoby_v(void) __asm__("func_0020D678"); /* KEPT: called through a pointer */
    GloveVars *vars;
    Moby *held;
    Hero *hero;
    float joint[4];
    float offset[4];
    float to_palm[4];
    float bone[4]; /* BUG: get_moby_joint_matrix_in_level writes 16 floats; the three unused ones take the rest */
    float pad0[4];
    float pad1[4];
    float pad2[4];
    Vec4 velocity;

    if (moby == 0)
        return;
    vars = (GloveVars *)moby->pvars;
    if (vars == 0)
        return;
    *(VecQuad *)offset = 0;
    offset[1] = -0.19f;
    offset[2] = -0.11f;
    /* Where the Decoy is in the hand. */
    moby_point_position(moby, 0, joint);
    get_moby_joint_matrix_in_level(moby, 0, bone);
    transform_vector(to_palm, offset, bone);
    FastVecAdd(&vars->grip, joint, to_palm);

    held = vars->held;
    if (held) {
        held->collision_disable = 1;
        if (gold_weapon_purchased[ITEM_DECOY_GLOVE] && vars->held->oclass != GOLD_DECOY) {
            qzero(&velocity);
            moby_index_list_remove(vars->held, decoy_list);
            ((void (*)(void *))DeleteMoby_v)(vars->held);
            vars->held = spawn_decoy(moby, &vars->grip, &velocity);
        }
        if (vars->held != 0 && vars->held->state != MOBY_FREE && vars->held->state != MOBY_DELETED)
            goto still_held;
    }
    vars->held = 0;
still_held:
    hero = &g_hero;
    if (hero->state.current == HERO_STATE_LOOK)
        HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
    if (fast_dec_timer(&vars->use_timer)) {
        if (hero->item_use_locked == 0) {
            /* As GLOVE_LETS_GO. */
            if (hero->item_anim_active && hero->item_anim_frames == scale_ticks(17))
                goto throw;
            if (pad0_pressed & hero->items[0].button_mask) {
                if (hero->state.current == HERO_STATE_LOOK_WITH_WEAPON && get_ammo(-1))
                    goto throw;
            }
            hero = &g_hero;
            if (hero->state.current == HERO_STATE_GLOVE_THROW && hero->state_timer == scale_ticks(16))
                goto throw;
        }
    }
    goto aim;
throw:
    play_hero_sound(26, 0);
    use_ammo(-1, 1);
    moby->state = GLOVE_THROWS;
aim:
    velocity = vars->grip;
    decoy_glove_aim_throw((int)moby, vars, velocity.f);

    switch (moby->state) {
        case GLOVE_STARTS:
            vars->held = 0;
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED))
                moby->state = GLOVE_COMES_OUT;
            else
                moby->state = GLOVE_READY;
            /* fall through */
        case GLOVE_COMES_OUT:
            if (moby->anim_flags & MOBY_ANIM_LOOPED)
                moby->state = GLOVE_READY;
            break;
        case GLOVE_READY:
            break;
        case GLOVE_THROWS:
            if (vars->held) {
                COUNT_USE(((UsageTable *)item_usage)->item[ITEM_DECOY_GLOVE])
                throw_decoy(vars->grip.f, vars->held, &((DecoyVars *)vars->held->pvars)->velocity);
                vars->held = 0;
            } else {
                Moby_PlaySound(0, 0, moby);
            }
            moby->state = GLOVE_THROWN;
            vars->use_timer = scale_ticks(20);
            break;
        case GLOVE_THROWN: {
            Hero *thrower = &g_hero;
            if (thrower->state.current != HERO_STATE_GLOVE_THROW && thrower->item_anim_active == 0)
                moby->state = GLOVE_READY;
            break;
        }
        case GLOVE_GOES:
            moby->state = GLOVE_GONE;
            break;
        case GLOVE_GONE:
            return;
        default:
            break;
    }

    if (vars->held) {
        qcopy(&vars->held->pos, &vars->grip);
        return;
    }
    /* The next one; without ammo only for the animation. */
    if (get_ammo(-1)) {
        qzero(&velocity);
        vars->held = spawn_decoy(moby, &vars->grip, &velocity);
    } else {
        Hero *user = &g_hero;
        if (user->item_anim_active) {
            qzero(&velocity);
            vars->held = spawn_decoy(moby, &vars->grip, &velocity);
        }
    }
}

/* ---- The Metal Detector ---- */

typedef union BeamVec {
    VecQuad q;
    float f[4];
} BeamVec;

extern int metal_detector_trail_blend_minuend_selector_gp SDATA(metal_detector_trail_blend_minuend_selector_gp);
extern int metal_detector_trail_blend_subtrahend_selector_gp SDATA(metal_detector_trail_blend_subtrahend_selector_gp);
extern int metal_detector_trail_blend_alpha_factor_selector_gp
    SDATA(metal_detector_trail_blend_alpha_factor_selector_gp);
extern int metal_detector_trail_blend_addend_selector_gp SDATA(metal_detector_trail_blend_addend_selector_gp);
extern int metal_detector_trail_blend_fixed_alpha_gp SDATA(metal_detector_trail_blend_fixed_alpha_gp);
extern int metal_detector_trail_initial_quad_color_gp SDATA(metal_detector_trail_initial_quad_color_gp);
extern int metal_detector_trail_texture_selector_gp SDATA(metal_detector_trail_texture_selector_gp);

/* Draws the beam: ten rings, 0.1 apart, that run out of the detector, get wider and fade. */
void draw_metal_detector_trail(Moby *moby) {
    WorldQuad quad;
    BeamVec axis[6]; /* along the beam, two across it, and then the same three as far as the ring needs */
    MetalDetectorVars *vars = (MetalDetectorVars *)moby->pvars;
    float place, i, half_size;
    int color;
    int texture;

    texture = GetEffectTex(metal_detector_trail_texture_selector_gp);
    quad.color[0] = quad.color[1] = quad.color[2] = quad.color[3] = metal_detector_trail_initial_quad_color_gp;
    quad.tex0 = texture;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = 4;
    quad.alpha = (long)metal_detector_trail_blend_minuend_selector_gp |
                 ((long)metal_detector_trail_blend_subtrahend_selector_gp << 2) |
                 ((long)metal_detector_trail_blend_alpha_factor_selector_gp << 4) |
                 ((long)metal_detector_trail_blend_addend_selector_gp << 6) |
                 ((long)metal_detector_trail_blend_fixed_alpha_gp << 32);
    quad.uv[2][0] = quad.uv[0][0] = 0.0f;
    quad.uv[3][0] = quad.uv[1][0] = 1.0f;
    quad.uv[1][1] = quad.uv[0][1] = 0.0f;
    quad.uv[3][1] = quad.uv[2][1] = 1.0f;
    vars->ring_place = vars->ring_place + g_frame_time;
    if (1.0f < vars->ring_place) {
        vars->ring_place = vars->ring_place - 1.0f;
    }
    if (vars->ring_place > vars->beam_length) {
        vars->beam_length = vars->ring_place;
    }
    place = vars->ring_place;
    axis[1].q = 0;
    axis[1].f[0] = 1.0f;
    vec_scale_to_length(axis[0].f, &vars->aim, 1.0f);
    FastVecCross(axis[2].f, axis[0].f, axis[1].f);
    vec_scale_to_length(axis[2].f, axis[2].f, 1.0f);
    FastVecCross(axis[1].f, axis[0].f, axis[2].f);
    vec_scale_to_length(axis[1].f, axis[1].f, 1.0f);
    for (i = vars->ring_place; vars->ring_place - 1.0f < i; i -= 0.1f) {
        if (place <= vars->beam_length) {
            half_size = place * 0.5f + 0.23f;
            vec_scale_to_length(axis[3].f, axis[0].f, place);
            vec_scale_to_length(axis[4].f, axis[1].f, half_size);
            vec_scale_to_length(axis[5].f, axis[2].f, half_size);
            FastVecSub(quad.corner[0], &vars->pos, axis[3].f);
            qcopy(quad.corner[1], quad.corner[0]);
            qcopy(quad.corner[2], quad.corner[0]);
            qcopy(quad.corner[3], quad.corner[0]);
            FastVecSub(quad.corner[0], quad.corner[0], axis[4].f);
            FastVecAdd(quad.corner[1], quad.corner[1], axis[4].f);
            FastVecSub(quad.corner[2], quad.corner[2], axis[4].f);
            FastVecAdd(quad.corner[3], quad.corner[3], axis[4].f);
            FastVecSub(quad.corner[0], quad.corner[0], axis[5].f);
            FastVecAdd(quad.corner[2], quad.corner[2], axis[5].f);
            FastVecSub(quad.corner[1], quad.corner[1], axis[5].f);
            FastVecAdd(quad.corner[3], quad.corner[3], axis[5].f);
            color = (moby->glow_color & 0xFFFFFF) | (truncate_float_to_s32((1.0f - place) * 255.0f) << 24);
            quad.color[0] = quad.color[1] = quad.color[2] = quad.color[3] = color;
            draw_world_quad(&quad, 0, 1);
        }
        place -= 0.1f;
        if (place < 0.0f) {
            place += 1.0f;
        }
    }
}
extern unsigned char buried_bolt_states[];

/* Five more bolts of a place in the ground are gone: counts them in its 4 bits, up to 15 times. Moby.command of the
   place is its number, from 1. */
void increment_metal_detector_collection_counter(Moby *moby) {
    int level = g_current_level_index;
    if (level < 20) {
        int place = moby->command - 1;
        if (place & 1) {
            unsigned char *counts = buried_bolt_states + (place / 2 + level * 16);
            unsigned int both = *counts;
            int count = (both & 15) + 1;
            if (count >= 16)
                count = 15;
            *counts = (both & 240) | count;
        } else {
            unsigned char *counts = buried_bolt_states + (place / 2 + level * 16);
            unsigned int both = *counts;
            int count = (both >> 4) + 1;
            if (count >= 16)
                count = 15;
            *counts = (both & 15) | (count << 4);
        }
    }
}
/* The end of the function above, from its `else` on: it uses two registers that only that function sets. The C above
   has it already. */
INCLUDE_ASM("asm/overlays", func_L00_002D4348);

typedef f32 DetectorMatrix[4][4] __attribute__((aligned(16)));
typedef f32 DetectorVec[4] __attribute__((aligned(16)));

extern u8 voice_pool[];
extern PadState g_controller_state;
extern Manip metal_detector_manipulator;
extern Vec4 metal_detector_manipulator_rot; /* metal_detector_manipulator.quat */
extern f32 metal_detector_aim_yaw_limit_degrees_gp SDATA(metal_detector_aim_yaw_limit_degrees_gp);
extern f32 metal_detector_aim_pitch_limit_degrees_gp SDATA(metal_detector_aim_pitch_limit_degrees_gp);
/* Which rows of the matrix of the aim are which, and how long two of them are. */
extern s32 metal_detector_aim_perpendicular_cross_direction_row_index_gp
    SDATA(metal_detector_aim_perpendicular_cross_direction_row_index_gp);
extern s32 metal_detector_aim_direction_row_index_gp SDATA(metal_detector_aim_direction_row_index_gp);
extern s32 metal_detector_aim_perpendicular_row_index_gp SDATA(metal_detector_aim_perpendicular_row_index_gp);
extern s32 metal_detector_aim_direction_normalization_length_gp
    SDATA(metal_detector_aim_direction_normalization_length_gp);
extern s32 metal_detector_aim_perpendicular_normalization_length_gp
    SDATA(metal_detector_aim_perpendicular_normalization_length_gp);
extern f32 metal_detector_aim_cross_reference_x_gp SDATA(metal_detector_aim_cross_reference_x_gp); /* a vector */
#define AIM_ROW metal_detector_aim_direction_row_index_gp
#define SIDE_ROW metal_detector_aim_perpendicular_row_index_gp
#define UP_ROW metal_detector_aim_perpendicular_cross_direction_row_index_gp

#define DETECTOR_BEEPS_FROM 10.0f /* the distance over the ground */
#define DETECTOR_PULLS_FROM 1.0f
#define DETECTOR_JOINT 3 /* the one that turns to the bolts */
#define CLASS_BURIED_BOLTS 605

/* Ends the sound of a voice of the detector, if it still has it. */
#define STOP_DETECTOR_VOICE(voice)                                                       \
    if ((voice) != -1) {                                                                 \
        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + (voice) * sizeof(SoundVoice)); \
                                                                                         \
        if (row->owner == moby && row->state != 0) {                                     \
            Sound_StopSlot(voice);                                                       \
        }                                                                                \
    }                                                                                    \
    (voice) = -1;

/* Metal Detector: one frame. Its head turns to the nearest bolts in the ground, which buried_bolts_update found. While
   the player holds Circle it shows a beam and beeps, higher and redder the nearer it is, and from 1 away it pulls all
   the bolts out.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/entities/002cfcb8.c, FUN_L00_002d2ee8. */
void metal_detector_update(Moby *moby) {
    MetalDetectorVars *vars;
    Moby *target;
    BuriedBoltsVars *bolts;
    DetectorVec rotation;
    DetectorVec aim;
    DetectorVec work;
    DetectorMatrix aim_matrix;
    DetectorMatrix head;
    DetectorMatrix from_head;
    DetectorMatrix turn;
    f32 yaw;
    f32 pitch;
    f32 abs_yaw;
    f32 abs_pitch;
    f32 limit;
    f32 zero;
    f32 one;

    if (moby == 0) {
        return;
    }
    vars = (MetalDetectorVars *)moby->pvars;
    if (vars == 0) {
        return;
    }
    moby_point_position(moby, 0, &vars->pos);
    switch (moby->state) {
        case DETECTOR_STARTS:
            g_hero.detector_target_dist = 100000.0f; /* none */
            g_hero.metal_detector_target = 0;
            vars->voice = -1;
            vars->voice2 = -1;
            vars->beep_voice = -1;
            vars->unk_08 = 32767;
            vars->motor = g_controller_state.large_motor;
            *(s32 *)&vars->ring_place = 0;
            *(s32 *)&vars->beam_length = 0;
            qzero(&metal_detector_manipulator);
            AttachManipulator(moby, DETECTOR_JOINT, &metal_detector_manipulator);
            moby->state = DETECTOR_WORKS;
            break;
        case DETECTOR_OFF:
        case DETECTOR_OFF_4:
            break;
        case DETECTOR_WORKS:
        case DETECTOR_WORKS_2:
            one = 1.0f;
            *(VecQuad *)aim = 0;
            aim[2] = one;
            if (g_hero.metal_detector_target != 0 && g_hero.metal_detector_target->oclass == CLASS_BURIED_BOLTS &&
                g_hero.metal_detector_target->state != MOBY_FREE &&
                g_hero.metal_detector_target->state != MOBY_DELETED) {
                /* The head turns to the bolts, but no further from straight ahead and down than the two limits. */
                pitch = vec_distance_xy(&vars->pos, &g_hero.metal_detector_target->pos);
                pitch = fast_atan2(pitch, g_hero.metal_detector_target->pos.z - vars->pos.f[2]);
                yaw = fast_atan2(g_hero.metal_detector_target->pos.x - vars->pos.f[0],
                                 g_hero.metal_detector_target->pos.y - vars->pos.f[1]);
                yaw = FastSubRots(yaw, g_hero.motion.rot.f[2]);
                pitch = FastSubRots(pitch, -DEG(90));
                abs_yaw = absolute_float(yaw);
                abs_pitch = absolute_float(pitch);
                limit = metal_detector_aim_yaw_limit_degrees_gp * DEG_TO_RAD;
                if (limit < abs_yaw) {
                    yaw /= abs_yaw;
                    yaw *= limit;
                }
                limit = metal_detector_aim_pitch_limit_degrees_gp * DEG_TO_RAD;
                if (limit < abs_pitch) {
                    pitch /= abs_pitch;
                    pitch *= limit;
                }
                zero = 0.0f;
                yaw = FastAddRots(yaw, g_hero.motion.rot.f[2]);
                pitch = FastAddRots(pitch, -DEG(90));
                BuildSphericalOffset(aim, -3.0f, yaw, pitch);
                FastVecAdd(work, &vars->pos, aim);
                Profile_Mark(&vars->pos, work); /* does nothing in the game */
                vec_scale_to_length(aim_matrix[AIM_ROW], aim,
                                    (f32)metal_detector_aim_direction_normalization_length_gp);
                FastVecCross(aim_matrix[SIDE_ROW], aim_matrix[AIM_ROW], &metal_detector_aim_cross_reference_x_gp);
                vec_scale_to_length(aim_matrix[SIDE_ROW], aim_matrix[SIDE_ROW],
                                    (f32)metal_detector_aim_perpendicular_normalization_length_gp);
                FastVecCross(aim_matrix[UP_ROW], aim_matrix[SIDE_ROW], aim_matrix[AIM_ROW]);
                aim_matrix[3][2] = zero;
                aim_matrix[3][1] = zero;
                aim_matrix[3][0] = zero;
                aim_matrix[3][3] = one;
                get_moby_joint_matrix_in_level(moby, DETECTOR_JOINT - 1, head);
                vec_scale_to_length(head[0], head[0], one);
                vec_scale_to_length(head[1], head[1], one);
                vec_scale_to_length(head[2], head[2], one);
                matrix_from_basis_rows(from_head, head);
                from_head[3][2] = zero;
                from_head[3][1] = zero;
                from_head[3][0] = zero;
                from_head[3][3] = one;
                multiply_matrix(turn, from_head, aim_matrix);
                matrix_to_quaternion(rotation, turn);
            } else {
                *(VecQuad *)work = 0;
                build_quaternion_from_axis_rotations(rotation, work);
            }
            qcopy(&vars->aim, aim);
            quaternion_nlerp(&metal_detector_manipulator_rot, &metal_detector_manipulator_rot, rotation, 0.1f);
            /* The beam goes along the head as it is now. BUG: the matrix does not fit in work: its last three rows go
               over the first three of aim_matrix, which is not needed any more. */
            get_moby_joint_matrix_in_level(moby, DETECTOR_JOINT, work);
            qcopy(&vars->aim, work);
            if (g_controller_state.pressed & PAD_CIRCLE) {
                *(s32 *)&vars->ring_place = 0;
                *(s32 *)&vars->beam_length = 0;
            }
            if ((g_controller_state.held & PAD_CIRCLE) && g_hero.items[0].ready_frames > scale_ticks(15)) {
                if (g_hero.detector_target_dist < DETECTOR_BEEPS_FROM) {
                    if (voice_is_playing(moby, vars->beep_voice) == 0 && vars->beep_voice == -1) {
                        vars->beep_voice = Moby_PlaySound(1, 4, moby);
                    }
                    if (vars->beep_voice != -1) {
                        Sound_SetPitchBend(vars->beep_voice,
                                           truncate_float_to_s32(
                                               (10.0f - (g_hero.detector_target_dist + g_hero.detector_target_dist)) *
                                               32767.0f / 60.0f) -
                                               8191);
                    }
                    {
                        /* From white, far away, to red. */
                        s32 white = truncate_float_to_s32(g_hero.detector_target_dist * 255.0f / 10.0f);
                        s32 color = (white << 8) | 0xFF000000;

                        moby->glow_color = ((white << 16) | color) | 0xFF;
                    }
                    target = g_hero.metal_detector_target;
                    if (target != 0 && target->oclass == CLASS_BURIED_BOLTS && target->state != MOBY_FREE &&
                        target->state != MOBY_DELETED && g_hero.detector_target_dist < DETECTOR_PULLS_FROM) {
                        bolts = (BuriedBoltsVars *)target->pvars;
                        while (bolts->count > 0) {
                            work[0] = random_float_between(1.0f, 10.0f) * g_frame_time;
                            work[1] = random_float_between(-10.0f, 10.0f) * g_frame_time;
                            work[2] = random_float_between(1.0f, 12.0f) * g_frame_time;
                            transform_vector_by_basis(work, work, &g_hero);
                            {
                                Vec4f *pos = &g_hero.metal_detector_target->pos;

                                qcopy(pos, &vars->pos);
                                add_random_offset_to_vector_xyz(pos, 0.2f);
                            }
                            target = g_hero.metal_detector_target;
                            spawn_bolt_by_value(target, &target->pos, work, 19, BURIED_BOLTS_PER_STEP, 0);
                            target = g_hero.metal_detector_target;
                            qcopy(&target->pos, &vars->pos);
                            if (bolts != 0) {
                                if (bolts->count > 0) {
                                    bolts->count -= BURIED_BOLTS_PER_STEP;
                                    target = g_hero.metal_detector_target;
                                }
                                increment_metal_detector_collection_counter(target);
                            } else {
                                increment_metal_detector_collection_counter(target);
                            }
                        }
                        DeleteMoby(g_hero.metal_detector_target);
                        g_hero.metal_detector_target = 0;
                        g_hero.detector_target_dist = 100000.0f;
                        vars->unk_08 = 32767;
                        Moby_PlaySound(3, 0, moby);
                        STOP_DETECTOR_VOICE(vars->beep_voice)
                    }
                } else {
                    moby->glow_color = 0x80808080;
                    STOP_DETECTOR_VOICE(vars->voice)
                    STOP_DETECTOR_VOICE(vars->voice2)
                    STOP_DETECTOR_VOICE(vars->beep_voice)
                }
                AddDrawCallback(draw_metal_detector_trail, moby);
                return;
            }
            moby->glow_color = 0x80808080;
            STOP_DETECTOR_VOICE(vars->voice)
            STOP_DETECTOR_VOICE(vars->voice2)
            STOP_DETECTOR_VOICE(vars->beep_voice)
            break;
    }
}

/* ---- The Heli-Pack ---- */

/* Heli-Pack: its animation for gliding starts when the hero glides. */
void helipack_update(Moby *a) {
    if (g_hero.state.current == HERO_STATE_PACK_GLIDE) {
        if (a->next_seq != 6) {
            MobyBlendAnimation(a, 6, 0, scale_ticks(10));
        }
    }
}

/* ---- Lights that flare up ---- */
/* Makes a light that flares up at `pos` as `flash` says, and follows `follow` if it is not 0. `offset`: 0, or one to
   take instead of the one of the flash. Returns 0 if no moby is free. */
Moby *spawn_flash_light(FlashLight *flash, void *pos, void *follow, void *offset) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_FLASH_LIGHT);
    if (m != 0) {
        FlashLightVars *vars;
        m->update_dist = 255;
        m->visible = 1;
        m->flags |= MOBY_HIDDEN;
        vars = (FlashLightVars *)m->pvars;
        m->state = 0;
        m->command = 0;
        qcopy(&m->pos, pos);
        if (offset != 0) {
            qcopy(&vars->offset, offset);
        } else {
            qcopy(&vars->offset, &flash->offset);
        }
        vars->follow = follow;
        m->draw_dist = flash->draw_dist;
        vars->strength = flash->strength;
        vars->color[0].start = flash->color[0].start;
        vars->color[0].max = flash->color[0].max;
        vars->color[0].min = flash->color[0].min;
        vars->color[0].rise = flash->color[0].rise;
        vars->color[0].fall = flash->color[0].fall;
        vars->color_hold[0] = flash->color_hold[0];
        vars->color_period[0] = flash->color_period[0];
        vars->color[1].start = flash->color[1].start;
        vars->color[1].max = flash->color[1].max;
        vars->color[1].min = flash->color[1].min;
        vars->color[1].rise = flash->color[1].rise;
        vars->color[1].fall = flash->color[1].fall;
        vars->color_hold[1] = flash->color_hold[1];
        vars->color_period[1] = flash->color_period[1];
        vars->color[2].start = flash->color[2].start;
        vars->color[2].max = flash->color[2].max;
        vars->color[2].min = flash->color[2].min;
        vars->color[2].rise = flash->color[2].rise;
        vars->color[2].fall = flash->color[2].fall;
        vars->color_hold[2] = flash->color_hold[2];
        vars->color_period[2] = flash->color_period[2];
        vars->radius_start = flash->radius_start;
        vars->radius_max = flash->radius_max;
        vars->radius_min = flash->radius_min;
        vars->radius_rise = flash->radius_rise;
        vars->radius_fall = flash->radius_fall;
        vars->radius_hold = flash->radius_hold;
        vars->radius_period = flash->radius_period;
        vars->life = flash->life;
        vars->flags = flash->flags;
        FLASH_DELAY(vars) = flash->delay;
        vars->follow_index = -1;
        moby_build_matrix(m);
        copy_hero_light(m);
    }
    return m;
}

extern Moby *moby_array_start MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern PointLight level_point_lights[];

/* KEPT: the short result here; the other functions of the file take an int. */
extern s16 scale_ticks_r(int) __asm__("func_001F9850");

/* A state that waits at the top without FLASH_WAITS goes on at once. KEPT: life and flags are read together, as 64
   bits. */
#define FLASH_GO_ON(vars, part)                                                   \
    {                                                                             \
        s64 bits = *(s64 *)&(vars)->life;                                         \
        if ((bits & ((long)(FLASH_WAITS | FLASH_IS_WAITING) << (32 + (part)))) == \
            ((long)FLASH_IS_WAITING << (32 + (part))))                            \
            (vars)->flags ^= FLASH_IS_WAITING << (part);                          \
    }

/* One frame of one of the three colours. BUG: after its period it starts again at `min`, but forgets that this is in
   hundredths. */
#define FLASH_COLOR_STEP(vars, i, part, random_flag, jumped)                                                      \
    if ((vars)->color_period[i] != 0) {                                                                           \
        if (FastDecTimer(&(vars)->color_timer[i])) {                                                              \
            (vars)->color_timer[i] = scale_ticks_r((vars)->color_period[i]);                                      \
            (vars)->flags &= ~(u32)(FLASH_FALLS << (part));                                                       \
            (vars)->color_now[i] = (float)(vars)->color[i].min;                                                   \
        }                                                                                                         \
    }                                                                                                             \
    if (!((vars)->flags & (random_flag))) {                                                                       \
        FLASH_GO_ON(vars, part)                                                                                   \
        if (!((vars)->flags & (FLASH_IS_WAITING << (part)))) {                                                    \
            if ((vars)->flags & (FLASH_FALLS << (part))) {                                                        \
                float lowest = IntToFloat((vars)->color[i].min) / 100.0f;                                         \
                float fall = IntToFloat((vars)->color[i].fall) / 100.0f;                                          \
                float now = (vars)->color_now[i] - fall * frame_scale;                                            \
                (vars)->color_now[i] = now;                                                                       \
                if (now <= lowest) {                                                                              \
                    (vars)->color_now[i] = lowest;                                                                \
                    if ((vars)->flags & (FLASH_REPEATS << (part))) {                                              \
                        if ((vars)->color_period[i] == 0)                                                         \
                            (vars)->flags ^= FLASH_FALLS << (part);                                               \
                    }                                                                                             \
                }                                                                                                 \
            } else {                                                                                              \
                float highest = IntToFloat((vars)->color[i].max) / 100.0f;                                        \
                float rise = IntToFloat((vars)->color[i].rise) / 100.0f;                                          \
                float now = (vars)->color_now[i] + rise * frame_scale;                                            \
                (vars)->color_now[i] = now;                                                                       \
                if (highest <= now) {                                                                             \
                    (vars)->color_now[i] = highest;                                                               \
                    if (!((vars)->flags & (FLASH_WAITS << (part)))) {                                             \
                        (vars)->flags ^= FLASH_FALLS << (part);                                                   \
                    } else {                                                                                      \
                        (vars)->color_hold_timer[i] = scale_ticks_r((vars)->color_hold[i]);                       \
                        (vars)->flags = ((vars)->flags | (FLASH_IS_WAITING << (part))) ^ (FLASH_FALLS << (part)); \
                    }                                                                                             \
                }                                                                                                 \
            }                                                                                                     \
        } else {                                                                                                  \
            if ((vars)->color_hold[i] != 0 && fast_dec_byte_timer(&(vars)->color_hold_timer[i]))                  \
                (vars)->flags ^= FLASH_IS_WAITING << (part);                                                      \
        }                                                                                                         \
    } else {                                                                                                      \
        if ((vars)->color_period[i] == 0 || (jumped) == 1) {                                                      \
            float lowest = (float)truncate_float_to_s32((float)(vars)->color[i].min) / 100.0f;                    \
            float highest = (float)truncate_float_to_s32((float)(vars)->color[i].max) / 100.0f;                   \
            (vars)->color_now[i] = random_float_between(lowest, highest);                                         \
        }                                                                                                         \
    }

/* A light that flares up: one frame. It moves the light, and lets its size and its three colours go up and down. It
   has a slot of the eight lights of the level only while the camera could see it.
   KEPT: the *_jumped of the colours stay 0. */
void flash_light_update(Moby *m) {
    FlashLightVars *vars;
    Vec4A ball;
    Vec4A place;
    Vec4A offset;
    Vec4f *pos;
    void *from;
    void *by;
    int radius_jumped;
    int red_jumped = 0;
    int green_jumped = 0;
    int blue_jumped = 0;
    int slot;

    if (m == 0)
        return;
    vars = (FlashLightVars *)m->pvars;
    radius_jumped = 0;
    if (vars == 0)
        return;
    if (m->state == FLASH_LIGHT_STARTS) {
        u8 delay;
        m->update_dist = 255;
        delay = FLASH_DELAY(vars);
        m->command = delay;
        qcopy(&vars->pos, &m->pos);
        vars->light_slot = -1;
        FLASH_DELAY(vars) = delay;
        *(int *)&vars->offset.w = vars->flags;
        vars->color_timer[0] = vars->color_period[0];
        vars->color_timer[1] = vars->color_period[1];
        vars->color_timer[2] = vars->color_period[2];
        vars->radius_timer = vars->radius_period;
        vars->color_now[0] = IntToFloat(vars->color[0].start) / 100.0f;
        vars->color_now[1] = IntToFloat(vars->color[1].start) / 100.0f;
        {
            float blue = IntToFloat(vars->color[2].start) / 100.0f;
            vars->radius = vars->radius_start;
            vars->color_now[2] = blue;
        }
        if (vars->follow_index != -1) {
            vars->follow = moby_array_start + vars->follow_index;
        }
        if (vars->radius_rise < 0.0f)
            vars->radius_rise = -vars->radius_rise;
        if (vars->radius_fall < 0.0f)
            vars->radius_fall = -vars->radius_fall;
        m->state = FLASH_LIGHT_WORKS;
    }
    /* The delay. */
    if (m->command != 0) {
        m->command = m->command - 1;
        return;
    }
    if (vars->life != FLASH_NO_END && fast_dec_timer(&vars->life)) {
        if (vars->light_slot != -1) {
            release_point_light_slot(vars->light_slot);
            vars->light_slot = -1;
        }
        DeleteMoby(m);
        return;
    }
    {
        void *check = &m->pos;
        qcopy(&ball, check);
        ball.w = vars->radius;
        pos = check;
        check = &ball;
        slot = FastBSphereCheck(check, 255.0f);
    }
    if (slot != -1) {
        if (vars->follow != 0) {
            qcopy(&place, &vars->follow->pos);
        } else {
            qcopy(&place, &vars->pos);
        }
        from = &place;
        if (!(vars->flags & FLASH_NO_OFFSET)) {
            if (vars->flags & FLASH_JITTERS) {
                if (vars->flags & FLASH_JITTERS_IN_BOX) {
                    offset.x = random_float_between(-vars->offset.x, vars->offset.x);
                    offset.y = random_float_between(-vars->offset.y, vars->offset.y);
                    offset.z = random_float_between(-vars->offset.z, vars->offset.z);
                    by = &offset;
                } else {
                    int kept = *(int *)&vars->offset.w;
                    void *scaled = &offset;
                    *(int *)&vars->offset.w = 0;
                    FastVecScale(scaled, &vars->offset, random_float_between(vars->offset.w, 1.0f));
                    *(int *)&vars->offset.w = kept;
                    by = scaled;
                }
            } else {
                int kept = *(int *)&vars->offset.w;
                void *copy = &offset;
                *(int *)&vars->offset.w = 0;
                qcopy(copy, &vars->offset);
                *(int *)&vars->offset.w = kept;
                by = copy;
            }
            if (vars->flags & FLASH_TURNS_WITH_MOBY) {
                if (vars->follow != 0) {
                    transform_vector_by_basis(by, by, &vars->follow->rot_row0);
                }
            }
            FastVecAdd(pos, from, by);
        } else {
            qcopy(pos, &place);
        }
        if (vars->radius_period != 0) {
            if (FastDecTimer(&vars->radius_timer)) {
                vars->radius_timer = scale_ticks_r(vars->radius_period);
                if (vars->flags & FLASH_REPEATS) {
                    radius_jumped = 1;
                    vars->radius = vars->radius_min;
                    vars->flags &= ~(u32)FLASH_FALLS;
                }
            }
        }
        if (!(vars->flags & FLASH_RANDOM_RADIUS)) {
            FLASH_GO_ON(vars, FLASH_RADIUS)
            if (!(vars->flags & FLASH_IS_WAITING)) {
                if (vars->flags & FLASH_FALLS) {
                    float now = vars->radius - vars->radius_fall * frame_scale;
                    vars->radius = now;
                    if (now <= vars->radius_min) {
                        vars->radius = vars->radius_min;
                        if (vars->flags & FLASH_REPEATS) {
                            if (scale_ticks_r(vars->radius_period) == 0)
                                vars->flags ^= FLASH_FALLS;
                        }
                    }
                } else {
                    float now = vars->radius + vars->radius_rise * frame_scale;
                    vars->radius = now;
                    if (vars->radius_max <= now) {
                        vars->radius = vars->radius_max;
                        if (!(vars->flags & FLASH_WAITS)) {
                            vars->flags ^= FLASH_FALLS;
                        } else {
                            vars->radius_hold_timer = scale_ticks_r(vars->radius_hold);
                            vars->flags = (vars->flags | FLASH_IS_WAITING) ^ FLASH_FALLS;
                        }
                    }
                }
            } else {
                if (vars->radius_hold != 0 && fast_dec_byte_timer(&vars->radius_hold_timer))
                    vars->flags ^= FLASH_IS_WAITING;
            }
        } else {
            if (vars->radius_period == 0 || radius_jumped == 1) {
                vars->radius = random_float_between(vars->radius_min, vars->radius_max);
            }
        }
        FLASH_COLOR_STEP(vars, 0, FLASH_RED, FLASH_RANDOM_RED, red_jumped)
        FLASH_COLOR_STEP(vars, 1, FLASH_GREEN, FLASH_RANDOM_GREEN, green_jumped)
        FLASH_COLOR_STEP(vars, 2, FLASH_BLUE, FLASH_RANDOM_BLUE, blue_jumped)
        slot = vars->light_slot;
        if (slot == -1) {
            float strength = IntToFloat(vars->strength) / 100.0f;
            vars->light_slot = allocate_float_color_point_light_slot(
                (float *)pos, vars->radius, strength, vars->color_now[0], vars->color_now[1], vars->color_now[2]);
        } else {
            PointLight *light = &level_point_lights[slot];
            qcopy(&light->pos, pos);
            light->pos.w = vars->radius;
            light->red = vars->color_now[0];
            light->green = vars->color_now[1];
            light->blue = vars->color_now[2];
            light->pad0C = IntToFloat(vars->strength) / 100.0f;
        }
    } else {
        if (vars->light_slot != -1) {
            release_point_light_slot(vars->light_slot);
            vars->light_slot = slot;
        }
    }
}

/* ---- The Horny Toads of Veldin ---- */
/* Moby.state of a Horny Toad */
enum HornyToadState {
    TOAD_STARTS = 0,
    TOAD_LOOKS_AT_MOBY = 1, /* the one toad of Veldin 2 with watched_moby; until that one is gone */
    TOAD_GOES_TO_PATH_POINT = 2, /* nothing sets this one, 3, 4 or 11 with the mobys that are placed */
    TOAD_WAITS_ON_PATH = 3,
    TOAD_FOLLOWS_PATH = 4,
    TOAD_WANDERS = 5,
    TOAD_CHASES = 6,
    TOAD_BITES = 7,
    TOAD_GOES_HOME = 8,
    TOAD_IN_SUCK_CANNON = 9,
    TOAD_IS_TAUNTED = 10, /* the Taunter calls it: it comes as far as its path lets it */
    TOAD_IS_KNOCKED = 11,
    TOAD_DIES = 12
};

enum HornyToadAnim {
    TOAD_ANIM_WAITS = 1,
    TOAD_ANIM_LOOKS = 2, /* and 3 */
    TOAD_ANIM_WALKS = 4,
    TOAD_ANIM_BITES = 5,
    TOAD_ANIM_DIES = 6 /* and 7 */
};

typedef struct HornyToadVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade hit_fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    SuckRecord suck; /* 0x0D0 */
    TargetLock target; /* 0x180 */
    Vec4 home; /* 0x1D0 */
    s32 area; /* 0x1E0 number of the path round the place where it lives */
    s32 watched_area; /* 0x1E4 the same of the place that it watches while it waits at the start of `path`; -1 it does
                         not wait: in all that are placed */
    s32 path; /* 0x1E8 number of a path that it follows, -1 none */
    s32 watched_moby; /* 0x1EC place in the array of mobys, -1 none */
    s32 button; /* 0x1F0 the same of a floor button that it presses when it comes near, -1 none */
    f32 turn_velocity; /* 0x1F4 */
    f32 speed; /* 0x1F8 */
    f32 yaw_offset; /* 0x1FC it does not come straight, as long as it is more than 2 away */
    Manip head; /* 0x200 for big heads */
    struct WanderState wander; /* 0x240 */
    f32 rise; /* 0x270 in the last frame */
    s16 path_point; /* 0x274 */
    s16 taunt_timer; /* 0x276 */
    f32 yaw; /* 0x278 */
    u8 pad_27C[4];
} HornyToadVars;
typedef char horny_toad_vars_size[(sizeof(HornyToadVars) == 640) ? 1 : -1];

typedef float ToadVec[4] __attribute__((aligned(16)));

#define LEVEL_PATH(number) level_paths[number]

extern LevelPath *level_paths[]; /* all paths of the level */
extern float horny_toad_scale SDATA(horny_toad_scale);
extern float horny_toad_bite_distance SDATA(horny_toad_bite_distance);
extern float horny_toad_bite_start_frame SDATA(horny_toad_bite_start_frame);
extern u8 horny_toad_suck_anims; /* the animations for SuckRecord.anims */

extern void process_horny_toad_hit_reaction(void *);
extern float move_horny_toad_toward_position(Moby *, float *, float);

/* KEPT: here the number of the path comes first. */
extern void push_point_out_of_path_v(int, float, void *, void *) __asm__("func_L00_00262DF0");
/* KEPT: the steps of these two are read back as a float result that nothing uses. */
extern float ApproachValue_r(float, float, float *) __asm__("func_00214D28");
extern float SteerAngleWithVelocity_r(void *, float, void *, float, float, float) __asm__("func_L00_0025CE58");

#define TOAD_STOPS_AT 0.5f /* so far before the place it goes to */
#define TOAD_WALKS                         \
    if (moby->next_seq != TOAD_ANIM_WALKS) \
        MobyBlendAnimation(moby, TOAD_ANIM_WALKS, 0, scale_ticks(10));
#define TOAD_WAITS                         \
    if (moby->next_seq != TOAD_ANIM_WAITS) \
        MobyBlendAnimation(moby, TOAD_ANIM_WAITS, 0, scale_ticks(10));

/* Turns the toad to a place, two turns a second at most. */
#define TOAD_LOOKS_TO(goal)                                                                                      \
    SteerAngleWithVelocity_r(&moby->rot.z, fast_atan2((goal)->pos.x - moby->pos.x, (goal)->pos.y - moby->pos.y), \
                             &vars->turn_velocity, g_frame_time_sq *DEG(720), g_frame_time_sq *DEG(720),         \
                             g_frame_time *DEG(720));

/* Horny Toad of Veldin: it wanders about its place, chases the hero or a Decoy that comes into its area, bites from
   near, and goes home when there is nobody left. */
void horny_toad_update(Moby *moby) {
    HornyToadVars *vars;
    Moby *target;

    vars = (HornyToadVars *)moby->pvars;
    process_horny_toad_hit_reaction(moby);
    target = vars->target.moby;
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, &level_camera_pos) < 26.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 21;
    }
    apply_big_head_cheat(2.1f, (int)moby, 1, &vars->head);
    switch (moby->state) {
        case TOAD_STARTS: {
            float k;
            moby->scale = ((MobyClass *)moby->pclass)->scale * horny_toad_scale;
            qcopy(&vars->home, &moby->pos);
            if (moby->next_seq != TOAD_ANIM_WAITS)
                MobyBlendAnimation(moby, TOAD_ANIM_WAITS, 0, 0);
            vars->info.wrench_sound = 1;
            vars->suck.anims = &horny_toad_suck_anims;
            qcopy(&vars->wander, &moby->pos);
            k = g_frame_time;
            vars->wander.max_dist = 1.5f;
            vars->wander.speed = k * 2.0f;
            vars->wander.turn_rate = k * DEG(170);
            {
                /* Near this place there is less room. */
                ToadVec narrow = {150.0f, 127.0f};
                if (vec_distance_xy(&moby->pos, narrow) < 5.0f) {
                    vars->wander.max_dist = 0.75f;
                }
            }
            vars->info.look_range = truncate_float_to_s32(12.0f);
            vars->info.look_height = truncate_float_to_s32(2.0f);
            if (vars->path >= 0) {
                if (vars->watched_area >= 0) {
                    LevelPath *path = LEVEL_PATH(vars->path);
                    qcopy(&vars->home, &path->points[path->count - 1]);
                    qcopy(&moby->pos, path->points);
                    moby->state = TOAD_WAITS_ON_PATH;
                } else if (vars->watched_moby >= 0) {
                    qcopy(&vars->home, &moby->pos);
                    moby->state = TOAD_LOOKS_AT_MOBY;
                    if (moby->next_seq != TOAD_ANIM_LOOKS)
                        MobyBlendAnimation(moby, TOAD_ANIM_LOOKS, 0, scale_ticks(10));
                } else {
                    DeleteMoby(moby);
                    return;
                }
            } else {
                moby->state = TOAD_WANDERS;
            }
            break;
        }
        case TOAD_IN_SUCK_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knock) != 0) {
                moby->state = TOAD_WANDERS;
                vars->suck.state = SUCK_FREE;
            }
            break;
        case TOAD_LOOKS_AT_MOBY: {
            Moby *watched = &moby_array_start[vars->watched_moby];
            if (watched != 0 && watched->state != MOBY_FREE && watched->state != MOBY_DELETED) {
                TOAD_LOOKS_TO(watched)
            } else {
                moby->state = TOAD_GOES_HOME;
                TOAD_WALKS
            }
            break;
        }
        case TOAD_GOES_TO_PATH_POINT:
            if (move_horny_toad_toward_position(moby, &LEVEL_PATH(vars->path)->points[vars->path_point].x,
                                                TOAD_STOPS_AT) < 1.0f) {
                moby->state = TOAD_LOOKS_AT_MOBY;
                if (moby->next_seq != TOAD_ANIM_LOOKS)
                    MobyBlendAnimation(moby, TOAD_ANIM_LOOKS, 0, scale_ticks(10));
            }
            break;
        case TOAD_WAITS_ON_PATH:
            if (vars->target.result != LOCK_NONE) {
                moby->state = TOAD_FOLLOWS_PATH;
                TOAD_WALKS
            }
            break;
        case TOAD_FOLLOWS_PATH: {
            LevelPath *path = LEVEL_PATH(vars->path);
            if (move_horny_toad_toward_position(moby, &path->points[vars->path_point].x, TOAD_STOPS_AT) < 1.0f) {
                if (vars->path_point < path->count - 1) {
                    vars->path_point++;
                } else {
                    moby->state = TOAD_WANDERS;
                    TOAD_WAITS
                }
            } else if (vars->target.result != LOCK_NONE) {
                moby->state = TOAD_CHASES;
                TOAD_WALKS
            }
            break;
        }
        case TOAD_WANDERS:
            if (moby->next_seq != TOAD_ANIM_WALKS) {
                int from = random_int_between(0, 5);
                if (moby->next_seq != TOAD_ANIM_WALKS)
                    MobyBlendAnimation(moby, TOAD_ANIM_WALKS, from, scale_ticks(10));
                moby->anim_speed = random_float_between(0.92f, 1.08f);
            }
            update_object_wander_movement((char *)moby, (char *)&vars->wander, 0.5f, 0.5f);
            if (vars->target.result != LOCK_NONE) {
                vars->yaw_offset = random_float_between(-20.0f, 20.0f) * DEG_TO_RAD;
                moby->state = TOAD_CHASES;
                TOAD_WALKS
            }
            break;
        case TOAD_CHASES:
            if (move_horny_toad_toward_position(moby, vars->target.pos.f, TOAD_STOPS_AT) < horny_toad_bite_distance &&
                FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y)) <
                    DEG(10)) {
                moby->state = TOAD_BITES;
                if (moby->next_seq != TOAD_ANIM_BITES)
                    MobyBlendAnimation(moby, TOAD_ANIM_BITES, (int)horny_toad_bite_start_frame, scale_ticks(10));
            } else if (vars->target.result == LOCK_NONE) {
                moby->state = TOAD_GOES_HOME;
                TOAD_WALKS
            }
            break;
        case TOAD_BITES:
            if (moby_anim_passes_frame(moby, 34.0f) != 0) {
                hit_mobys_around_moby_point(moby, 0.333f, 1.0f, 1.0f, 0, 1, 0, 1, 0);
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->target.result == LOCK_NONE) {
                    moby->state = TOAD_GOES_HOME;
                    TOAD_WALKS
                } else if (vec_distance_xy(&moby->pos, &target->pos) > 1.5f ||
                           FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x,
                                                                target->pos.y - moby->pos.y)) > DEG(10)) {
                    moby->state = TOAD_CHASES;
                    TOAD_WALKS
                }
            }
            break;
        case TOAD_GOES_HOME:
            if (move_horny_toad_toward_position(moby, vars->home.f, TOAD_STOPS_AT) < 1.5f) {
                moby->state = TOAD_WANDERS;
                TOAD_WAITS
            } else if (vars->target.result != LOCK_NONE) {
                moby->state = TOAD_CHASES;
                TOAD_WALKS
            }
            break;
        case TOAD_IS_TAUNTED: {
            ToadVec ahead;
            FastVecSub(ahead, &vars->target.pos, &moby->pos);
            ahead[2] = 0.0f;
            vec_scale_to_length(ahead, ahead, 2.5f);
            FastVecAdd(ahead, ahead, &moby->pos);
            if (line_crosses_path(vars->area, &moby->pos, ahead) != 0) {
                /* The edge of its area is in the way: it stops and looks. */
                TOAD_LOOKS_TO(vars->target.moby)
                if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                    if (moby->next_seq != random_integer_below(2) + TOAD_ANIM_LOOKS)
                        MobyBlendAnimation(moby, random_integer_below(2) + TOAD_ANIM_LOOKS, 0, scale_ticks(20));
                }
            } else {
                if (moby->next_seq != TOAD_ANIM_WALKS)
                    MobyBlendAnimation(moby, TOAD_ANIM_WALKS, 0, scale_ticks(20));
                move_horny_toad_toward_position(moby, vars->target.pos.f, TOAD_STOPS_AT);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->target.result != LOCK_NONE) {
                    moby->state = TOAD_CHASES;
                    TOAD_WALKS
                } else if (vars->taunt_timer == 0) {
                    moby->state = TOAD_GOES_HOME;
                    if (moby->next_seq != TOAD_ANIM_WALKS)
                        MobyBlendAnimation(moby, TOAD_ANIM_WALKS, 0, scale_ticks(20));
                }
            }
            break;
        }
        case TOAD_IS_KNOCKED:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_LOST | KNOCK_ANIM_ENDED)) {
                moby->state = TOAD_WANDERS;
                TOAD_WAITS
            }
            break;
        case TOAD_DIES:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_LOST | KNOCK_ANIM_ENDED)) {
                Moby_PlaySound(7, 0, (int)moby);
                spawn_small_gold_explosion(moby, &moby->pos, -1, 0.75f, 10.0f);
                DeleteMoby(moby);
                return;
            }
            break;
    }
    if (moby->state != TOAD_IS_KNOCKED && moby->state != TOAD_DIES && moby->state != TOAD_IN_SUCK_CANNON) {
        ApproachValue_r(probe_ground_height(&moby->pos, 0, 0.5f), g_frame_time * 7.0f, &moby->pos.z);
        if (moby->state != TOAD_FOLLOWS_PATH) {
            /* It stays off the edge of its area. */
            push_point_out_of_path_v(vars->area, 0.25f, &moby->pos, &moby->pos);
        }
    }
    if (vars->button != -1) {
        Moby *button = &moby_array_start[vars->button];
        if (vec_distance_xy(&moby->pos, &button->pos) < 1.0f) {
            if (button->oclass == MOBY_CLASS_FLOOR_BUTTON) {
                press_floor_button(button);
                vars->button = -1;
            }
        }
    }
}

extern float l00_horny_toad_knockback_landing_animation_frame SDATA(l00_horny_toad_knockback_landing_animation_frame);
extern float l00_horny_toad_knockback_apex_animation_frame SDATA(l00_horny_toad_knockback_apex_animation_frame);
extern float l00_horny_toad_knockback_gravity SDATA(l00_horny_toad_knockback_gravity);
extern float l00_horny_toad_knockback_horizontal_deceleration SDATA(l00_horny_toad_knockback_horizontal_deceleration);
extern float l00_horny_toad_knockback_horizontal_speed SDATA(l00_horny_toad_knockback_horizontal_speed);
extern float l00_horny_toad_knockback_vertical_speed SDATA(l00_horny_toad_knockback_vertical_speed);

/* What a Horny Toad does in each state: any hit that hurts kills it, it is not there during scenes, it looks for
   somebody in its area, and the Taunter makes it come. */
void process_horny_toad_hit_reaction(void *object) {
    Moby *moby = object;
    HornyToadVars *vars;
    HitMessage *hit;
    void *place;
    int number;
    Vec4 push;
    int kind;
    float damage;
    float push_yaw;
    float yaw;

    vars = (HornyToadVars *)moby->pvars;
    if (moby->state == TOAD_STARTS)
        return;

    if (level_game_mode == GAME_MODE_CUTSCENE) {
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
    } else {
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
    }

    yaw = 0.0f;
    damage = yaw;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info, 0, &kind, &damage, 0, 4);

    if (kind != 1 && moby->state != TOAD_DIES && damage != 0.0f) {
        int anim;
        Knockback *knock;
        vars->info.health -= damage;
        vars->knock.radius = 512;
        vars->knock.height = 0.75f;
        vars->knock.gravity = l00_horny_toad_knockback_gravity * g_frame_time_sq;
        vars->knock.drag = l00_horny_toad_knockback_horizontal_deceleration * g_frame_time_sq;
        vars->knock.speed = l00_horny_toad_knockback_horizontal_speed * g_frame_time;
        vars->knock.rise_speed = l00_horny_toad_knockback_vertical_speed * g_frame_time;
        vars->knock.unk_3D = 0;
        vars->knock.flags = 9;
        vars->knock.end_speed = 2.0f * g_frame_time;
        vars->knock.flags |= KNOCK_DEAD;
        knock = &vars->knock;
        moby->flags &= ~MOBY_IS_TARGET;

        push = *(Vec4 *)&hit->push;
        split_hit_push(&push, &push_yaw, &vars->knock.speed, &vars->knock.rise_speed);
        yaw = push_yaw;
        anim = random_integer_below(2);
        InitKnockback(moby, knock, yaw, anim + TOAD_ANIM_DIES, 1, 0);
        {
            float top = l00_horny_toad_knockback_apex_animation_frame;
            float land = l00_horny_toad_knockback_landing_animation_frame;
            vars->knock.top_anim_time = top;
            vars->knock.land_anim_time = land;
        }
        moby->state = TOAD_DIES;
        vars->hit_fade.color[0] = 120;
        StartColorFade(moby, &vars->hit_fade);
        SetDeathBits(moby, 0, -1);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->hit_fade);

    /* Who is in its area? On the path it looks further. */
    if (moby->state == TOAD_WAITS_ON_PATH) {
        LevelPath *path;
        place = &vars->target;
        number = vars->watched_area;
        path = LEVEL_PATH(number);
        FindNearestEligibleMoby(64.0f, moby, place, 0, 0, path->points, path->count);
    } else {
        LevelPath *path;
        place = &vars->target;
        number = vars->area;
        path = LEVEL_PATH(number);
        FindNearestEligibleMoby(24.0f, moby, place, 0, 0, path->points, path->count);
    }

    if (vars->target.moby == 0) {
        Hero *hero = &g_hero;
        vars->target.moby = hero->moby;
        qcopy(place, &hero->motion.pos);
    }

    FastDecTimer(&vars->taunt_timer);
    if (vars->info.taunter != 0) {
        vars->taunt_timer = (short)truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
    }
    vars->info.taunter = 0;

    if (moby->state == TOAD_WANDERS || moby->state == TOAD_GOES_HOME) {
        if (vars->taunt_timer != 0) {
            moby->state = TOAD_IS_TAUNTED;
            if (moby->next_seq != TOAD_ANIM_WALKS) {
                MobyBlendAnimation(moby, TOAD_ANIM_WALKS, 0, scale_ticks(20));
            }
        }
    }
}

/* KEPT: the result as a float, which nothing uses. */
extern float ApproachWithVelocity_v(float *, float, float, float, float, float *) __asm__("func_00214D88");

/* Walks a Horny Toad to a place for one frame: it turns to it, and gets slower so that it stops `stop_distance`
   before it. Returns how far away it is; 37 while its steps are not over, so that the caller waits for the end of
   one.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002cfcb8.c, FUN_L00_002d54c8. */
float move_horny_toad_toward_position(Moby *moby, float *place, float stop_distance) {
    float step[4] __attribute__((aligned(16)));
    HornyToadVars *vars;
    float yaw, distance, old_z, rise, highest, now;
    vars = (HornyToadVars *)moby->pvars;
    yaw = fast_atan2(place[0] - moby->pos.x, place[1] - moby->pos.y);
    old_z = moby->pos.z;
    distance = fast_vec_dist(&moby->pos, place);
    if (2.0f < distance)
        yaw = FastAddRots(yaw, vars->yaw_offset);
    if (moby->seq != moby->next_seq)
        return distance;
    SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(720),
                           g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
    ApproachWithVelocity_v(&stop_distance, distance, g_frame_time_sq * 8.0f, g_frame_time_sq * 12.0f,
                           g_frame_time * 4.0f, &vars->speed);
    if (vars->speed < 0.0f)
        vars->speed = 0.0f;
    now = moby->rot.z;
    vars->yaw = now;
    step[0] = FastCos(now) * vars->speed;
    step[1] = FastSin(vars->yaw) * vars->speed;
    step[2] = 0.0f;
    step[2] = vars->rise - g_frame_time_sq * 10.0f;
    MoveMobyWithCollision((int)moby, (int)step, 0.5f, 0.5f, 0.0f, 16);
    rise = moby->pos.z - old_z;
    highest = g_frame_time * 4.0f;
    vars->rise = rise;
    if (highest < rise)
        vars->rise = highest;
    if (moby->anim_flags & MOBY_ANIM_LOOPED)
        return distance;
    return 37.0f;
}

/* ---- How the Suck Cannon takes a Horny Toad (SuckHooks) ---- */

/* `pull`: it lets the beam work on the toad. For a while its state belongs to the cannon; when the beam loses it, it
   wanders again. The toad has two more functions like this one, for `store` (store_moby_in_suck_cannon) and `fire`
   (launch_suck_cannon_projectile). They differ only in what they call, so the project gives them one symbol. The
   arguments go on as they came. */
int process_suck_cannon_suction_and_update_moby_state(Moby *moby, void *place, void *cannon, float height) {
    int result = process_moby_suck_cannon_suction(moby, place, cannon, height);
    if (result == 0) {
        if (moby->state == TOAD_IN_SUCK_CANNON)
            moby->state = TOAD_WANDERS;
    } else {
        moby->state = TOAD_IN_SUCK_CANNON;
    }
    return result;
}
/* `cancel`: the cannon lets it go; CarriedMobyUpdate lets it fall. */
int cancel_suck_cannon_suction_and_set_moby_state_9(Moby *moby) {
    int result = cancel_suck_cannon_suction(moby);
    moby->state = TOAD_IN_SUCK_CANNON;
    return result;
}
/* `get_record`, also of the Gadgebots of class 1906: the SuckRecord at 0xD0 of the variables. */
u8 *get_moby_private_data_d0_address(struct Moby *moby) {
    if (moby != 0) {
        if (moby->pvars != 0)
            return moby->pvars + 0xD0;
        return 0;
    }
    return 0;
}

/* ---- What a floor button does when something else than the hero presses it ---- */

extern CheckpointState current_level_state;
extern CheckpointState checkpoint_level_state;
extern u8 mission_state[] MACRO_ADDR;
extern u8 saved_mission_state[][16];
void func_L00_002D6CE0_r(Moby *) __asm__("func_L00_002D6CE0");

/* Presses a floor button that waits: it stays pressed for this visit, and after the hero died too if its
   mission was done in the saved game but not in this visit, or it has none; and the walls that it holds open up.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002cfcb8.c, FUN_L00_002d5830. */
void func_L00_002D6CE0_r(Moby *button) {
    FloorButtonVars *vars = (FloorButtonVars *)button->pvars;
    s32 i;
    if (button->state != FLOOR_BUTTON_WAITS) {
        return;
    }
    current_level_state.mobys.killed[(s16)button->save_id] = button->mission + 2;
    if (button->mission == MISSION_NONE ||
        (mission_state[button->mission] != MISSION_DONE &&
         saved_mission_state[g_current_level_index][button->mission] == MISSION_DONE)) {
        checkpoint_level_state.mobys.killed[(s16)button->save_id] = button->mission + 2;
    }
    button->state = FLOOR_BUTTON_IS_PRESSED;
    button->command = BUTTON_PRESSED;
    button->glow_color = 0x80208020;
    Moby_PlaySound(0, 0, (int)button);
    if (vars->wall_path == -1) {
        return;
    }
    for (i = 0; i < LEVEL_PATH(vars->wall_path)->count; i++) {
        Vec4A *row = (Vec4A *)LEVEL_PATH(vars->wall_path) + i;
        if (row[1].w == vars->wall_mark) {
            row[1].w = 0;
        }
    }
}

/* ---- The Infobot ---- */

#define SPARKLES 4
#define INFOBOT_STOPS 8

typedef struct InfobotVars {
    s32 shown; /* 0x00 not 0: it is there from the start */
    s32 planet; /* 0x04 that it opens */
    s32 checkpoint; /* 0x08 the hero starts at this place of level_cuboids again, -1 none */
    s8 scene; /* 0x0C when it is taken, -1 none */
    s8 movie; /* 0x0D after that, -1 none */
    s8 last_scene; /* 0x0E and then, -1 none */
    u8 pad0F;
    f32 sparkle_turn[SPARKLES]; /* 0x10 255 is a whole turn */
    f32 sparkle_spin[SPARKLES]; /* 0x20 in each frame */
    s32 sparkle_timer[SPARKLES]; /* 0x30 the light gets weaker and stronger with it */
    f32 sparkle_size[SPARKLES]; /* 0x40 */
    s32 circle_place; /* 0x50 number of the place on the train that it circles over, -1 none */
    s32 train; /* 0x54 place in the array of mobys, -1 none */
    s32 path; /* 0x58 its number, -1 none */
    f32 circle_yaw; /* 0x5C */
    f32 speed; /* 0x60 */
    f32 turn_velocity[3]; /* 0x64 */
    s32 stops[INFOBOT_STOPS]; /* 0x70 the numbers of the paths from stop to stop, -1 none */
    u8 pad90[20];
    f32 circle_radius; /* 0xA4 grows from 0 to 1 */
    s32 stop; /* 0xA8 */
    f32 start_yaw; /* 0xAC */
    s32 hidden_but_taken; /* 0xB0 not 0: it is hidden, but the hero can take it, from further away */
    u8 padB4[12];
    VecQuad start_pos; /* 0xC0 only written */
} InfobotVars;

extern float infobot_lowest_speed SDATA(infobot_lowest_speed);

#define INFOBOT_SPEED 16.0f /* a second, and what it speeds up by in a second */
#define INFOBOT_LOOKS_AHEAD 2.0f /* it flies to the place so far along the path */

/* Flies an Infobot to the next stop for a frame: to a point on the path 2 ahead of it, slower near the end. It leans
   into its way. It looks along the path, and to the hero for the last 8 points. At the end it gets the state
   `end_state`.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002cfcb8.c, FUN_L00_002d5988. */
void fly_infobot_to_stop(Moby *moby, LevelPath *path, s32 end_state) {
    InfobotVars *vars;
    s32 piece;
    f32 fraction;
    Vec4 step;
    Vec4 goal;
    f32 along;
    f32 ahead;
    f32 speed;
    f32 accel;
    f32 distance;
    f32 yaw;

    vars = (InfobotVars *)moby->pvars;
    find_nearest_path_point(path, &moby->pos, &goal, &piece, &fraction, 0, 999.0f, 5.0f, 0.0f);
    along = IntToFloat(piece) * path->points[0].w + fraction;
    ahead = along + INFOBOT_LOOKS_AHEAD;
    distance = fast_vec_dist(&moby->pos, (void *)((char *)path + path->count * 16));
    accel = g_frame_time_sq * INFOBOT_SPEED;
    speed = vars->speed;
    if (distance <= (speed * speed) / (accel + accel)) {
        f32 slower = speed - accel;
        f32 lowest = infobot_lowest_speed * g_frame_time;
        vars->speed = slower;
        if (slower < lowest)
            vars->speed = lowest;
    } else {
        f32 faster = speed + accel;
        f32 highest = g_frame_time * INFOBOT_SPEED;
        vars->speed = faster;
        if (highest < faster)
            vars->speed = highest;
    }
    /* All pieces are as long as the first. */
    piece = truncate_float_to_s32(ahead / path->points[0].w);
    fraction = (ahead - IntToFloat(piece) * path->points[0].w) / path->points[0].w;
    if (piece >= path->count - 1) {
        piece = path->count - 2;
        fraction = 1.0f;
    }
    FastVecSub(&goal, &path->points[piece + 1], &path->points[piece]);
    FastVecScale(&goal, &goal, fraction);
    FastVecAdd(&goal, &goal, &path->points[piece]);
    distance = vec_distance_xy((void *)((char *)path + path->count * 16), &moby->pos);
    if (distance < 1.0f) {
        if (vars->speed <= infobot_lowest_speed * g_frame_time) {
            moby->state = end_state;
        }
    }
    if (piece + 1 < path->count - 8) {
        yaw = fast_atan2(path->points[piece + 1].x - moby->pos.x, path->points[piece + 1].y - moby->pos.y);
        moby->rot.z = SpringTurn(&vars->turn_velocity[2], moby->rot.z, yaw, 0.01f, 0.3f, 0.1f);
    } else {
        Hero *hero = &g_hero;
        yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
        moby->rot.z = SpringTurn(&vars->turn_velocity[2], moby->rot.z, yaw, 0.01f, 0.3f, 0.1f);
    }
    FastVecSub(&step, &goal, &moby->pos);
    distance = FastVecLength(&step);
    if (vars->speed < distance)
        distance = vars->speed;
    vec_scale_to_length(&step, &step, distance);
    FastVecAdd(&moby->pos, &moby->pos, &step);
    yaw = FastSubRots(fast_atan2(step.f[0], step.f[1]), moby->rot.z);
    {
        f32 pitch, roll;
        pitch = vars->speed * DEG(20) * FastCos(yaw) / (g_frame_time * INFOBOT_SPEED);
        roll = vars->speed * -DEG(20) * FastSin(yaw) / (g_frame_time * INFOBOT_SPEED);
        {
            f32 new_pitch, frame_sq;
            new_pitch = SpringTurn(&vars->turn_velocity[1], moby->rot.y, pitch, g_frame_time_sq * DEG(30),
                                   g_frame_time_sq * DEG(60), g_frame_time * DEG(45));
            frame_sq = g_frame_time_sq;
            moby->rot.y = new_pitch;
            moby->rot.x = SpringTurn(&vars->turn_velocity[0], moby->rot.x, roll, frame_sq * DEG(60),
                                     frame_sq * DEG(120), g_frame_time * DEG(90));
        }
    }
}

typedef union InfobotPoint {
    VecQuad q;
    Vec4A v;
} InfobotPoint;

extern LevelCuboid *level_cuboids MACRO_ADDR;
extern void start_infobot_sparkles(void *);
extern void draw_infobot_sparkles(Moby *);
extern void DeleteMoby_v(void) __asm__("func_0020D678"); /* KEPT: called through a pointer */
extern u8 level_available[];

#define DELETE_INFOBOT(moby) ((void (*)(struct Moby *))DeleteMoby_v)(moby)
#define INFOBOT_MOVES_TO(moby, place) (*(VecQuad *)&(moby)->pos = *(VecQuad *)(place))
/* Turns one of its angles to a goal as a spring. */
/* KEPT: here the velocity comes last. */
extern f32 SpringTurn_v(f32, f32, f32, f32, f32, f32 *) __asm__("func_L00_00259148");
#define INFOBOT_TURNS(axis, i, goal, accel, damping, max) \
    moby->rot.axis = SpringTurn_v(moby->rot.axis, goal, accel, damping, max, &infobot->turn_velocity[i]);
/* Pitch and roll. */
#define INFOBOT_LEANS(pitch, roll)                                                                        \
    INFOBOT_TURNS(y, 1, pitch, g_frame_time_sq *DEG(30), g_frame_time_sq *DEG(60), g_frame_time *DEG(45)) \
    INFOBOT_TURNS(x, 0, roll, g_frame_time_sq *DEG(60), g_frame_time_sq *DEG(120), g_frame_time *DEG(90))

/* Stores the length of each piece of a path in the w of the point where it starts, but for the last piece. */
static inline void measure_path(LevelPath *path) {
    s32 j;

    for (j = 0; j < path->count - 2; j++) {
        path->points[j].w = fast_vec_dist(&path->points[j], &path->points[j + 1]);
    }
}

/* Infobot: one frame. The hero takes it by coming near: that opens its planet, ends its mission and plays its scenes
   and its movie, then the game is saved. Before that it waits in its place, leads the hero from stop to stop, or
   circles over the train of Kerwan until that stops. An Infobot of a planet that is open already is not there. */
void infobot_update(struct Moby *moby) {
    InfobotPoint offset;
    InfobotPoint step;
    InfobotPoint point;
    s32 piece;
    f32 fraction;
    InfobotVars *infobot;
    LevelPath *path;
    void *pos;
    struct Moby *train;
    s32 i;
    f32 range;
    f32 distance;
    f32 ahead;
    f32 accel;
    f32 speed;
    f32 yaw;
    f32 pitch;
    f32 roll;
    f32 max_speed;

    offset.q = 0;
    infobot = (InfobotVars *)moby->pvars;
    switch (moby->state) {
        case INFOBOT_STARTS:
            moby->update_dist = 255;
            infobot->start_yaw = moby->rot.z;
            infobot->start_pos = *(VecQuad *)&moby->pos;
            if (infobot->shown != 0) {
                moby->state = INFOBOT_WAITS;
                start_infobot_sparkles(moby);
            } else {
                if (infobot->hidden_but_taken != 0) {
                    moby->state = INFOBOT_WAITS;
                } else {
                    moby->state = INFOBOT_HIDDEN;
                }
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            if (infobot->circle_place != -1) {
                moby->state = INFOBOT_CIRCLES_ON_TRAIN;
                start_infobot_sparkles(moby);
                break;
            }
            if (infobot->stops[0] == -1) {
                break;
            }
            for (i = 0; i < INFOBOT_STOPS; i++) {
                if (infobot->stops[i] == -1) {
                    continue;
                }
                measure_path(LEVEL_PATH(infobot->stops[i]));
            }
            INFOBOT_MOVES_TO(moby, LEVEL_PATH(infobot->stops[0])->points);
            infobot->stop = 0;
            moby->state = INFOBOT_WAITS_AT_STOP;
            break;
        case INFOBOT_HIDDEN:
            break;
        case INFOBOT_WAITS:
            range = 1.0f;
            if (infobot->hidden_but_taken != 0 && (moby->flags & MOBY_HIDDEN)) {
                range = 3.0f;
            }
            if (infobot->planet == LEVEL_HOVEN) {
                range = 3.0f;
            }
            INFOBOT_TURNS(z, 2, infobot->start_yaw, 0.01f, 0.3f, 0.1f)
            INFOBOT_LEANS(0.0f, 0.0f)
            draw_infobot_sparkles(moby);
            if (level_available[infobot->planet] != 0) {
                DELETE_INFOBOT(moby);
                return;
            }
            if (fast_vec_dist(&g_hero.motion.pos, &moby->pos) < range && g_hero.health.hp != 0) {
                moby->state = INFOBOT_TAKEN;
            }
            break;
        case INFOBOT_WAITS_AT_STOP:
            draw_infobot_sparkles(moby);
            if (level_available[infobot->planet] != 0) {
                DELETE_INFOBOT(moby);
                return;
            }
            if (infobot->stops[infobot->stop] == -1) {
                moby->state = INFOBOT_WAITS;
                break;
            }
            yaw = fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y);
            INFOBOT_TURNS(z, 2, yaw, 0.01f, 0.3f, 0.1f)
            INFOBOT_LEANS(0.0f, 0.0f)
            if (fast_vec_dist(&g_hero.motion.pos, &moby->pos) < 8.0f) {
                moby->state = INFOBOT_FLIES_TO_STOP;
                set_moby_map_point_state(moby, 1);
            }
            break;
        case INFOBOT_FLIES_TO_STOP:
            fly_infobot_to_stop(moby, LEVEL_PATH(infobot->stops[infobot->stop]), INFOBOT_WAITS_AT_STOP);
            draw_infobot_sparkles(moby);
            if (moby->state != INFOBOT_FLIES_TO_STOP) {
                infobot->stop++;
            }
            break;
        case INFOBOT_CIRCLES_ON_TRAIN:
            draw_infobot_sparkles(moby);
            if (level_available[infobot->planet] != 0) {
                DELETE_INFOBOT(moby);
                return;
            }
            infobot->circle_yaw = FastAddRots(infobot->circle_yaw, g_frame_time * DEG(180));
            offset.v.x = FastCos(infobot->circle_yaw);
            offset.v.y = FastSin(infobot->circle_yaw);
            offset.v.z = 3.0f;
            moby->rot.z = FastAddRots(infobot->circle_yaw, DEG(90));
            if (infobot->train == -1) {
                break;
            }
            if (moby_array_start[infobot->train].oclass != MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE) {
                break;
            }
            if (moby_array_start[infobot->train].command != TRAIN_HAS_ARRIVED) {
                break;
            }
            if (infobot->path == -1) {
                break;
            }
            moby->state = INFOBOT_LEAVES_TRAIN;
            infobot->circle_place = -1;
            INFOBOT_MOVES_TO(moby, LEVEL_PATH(infobot->path)->points);
            moby->rot.z = fast_atan2(LEVEL_PATH(infobot->path)->points[1].x - LEVEL_PATH(infobot->path)->points[0].x,
                                     LEVEL_PATH(infobot->path)->points[1].y - LEVEL_PATH(infobot->path)->points[0].y);
            measure_path(LEVEL_PATH(infobot->path));
            break;
        case INFOBOT_LEAVES_TRAIN:
            /* As fly_infobot_to_stop, but it stops at the end and looks along the path all the time. */
            path = LEVEL_PATH(infobot->path);
            pos = &moby->pos;
            draw_infobot_sparkles(moby);
            find_nearest_path_point(path, pos, &point, &piece, &fraction, 0, 999.0f, 5.0f, 0.0f);
            ahead = IntToFloat(piece) * path->points[0].w + fraction + INFOBOT_LOOKS_AHEAD;
            distance = fast_vec_dist(pos, &path->points[path->count - 1]);
            accel = g_frame_time_sq * INFOBOT_SPEED;
            speed = infobot->speed;
            if (distance <= speed * speed / (accel + accel)) {
                infobot->speed = speed - accel;
                if (speed - accel < 0.0f) {
                    infobot->speed = 0.0f;
                }
            } else {
                max_speed = g_frame_time * INFOBOT_SPEED;
                infobot->speed = speed + accel;
                if (max_speed < speed + accel) {
                    infobot->speed = max_speed;
                }
            }
            piece = truncate_float_to_s32(ahead / path->points[0].w);
            fraction = (ahead - IntToFloat(piece) * path->points[0].w) / path->points[0].w;
            if (piece >= path->count - 1) {
                if (infobot->speed <= g_frame_time_sq * INFOBOT_SPEED) {
                    INFOBOT_MOVES_TO(moby, (VecQuad *)path + path->count);
                    moby->state = INFOBOT_CIRCLES;
                    break;
                }
                piece = path->count - 2;
                fraction = 1.0f;
            }
            FastVecSub(&point, &path->points[piece + 1], &path->points[piece]);
            FastVecScale(&point, &point, fraction);
            FastVecAdd(&point, &point, &path->points[piece]);
            yaw = fast_atan2(path->points[piece + 1].x - path->points[piece].x,
                             path->points[piece + 1].y - path->points[piece].y);
            INFOBOT_TURNS(z, 2, yaw, 0.01f, 0.3f, 0.1f)
            pos = &step;
            FastVecSub(pos, &point, &moby->pos);
            distance = FastVecLength(pos);
            if (infobot->speed < distance) {
                distance = infobot->speed;
            }
            vec_scale_to_length(pos, pos, distance);
            FastVecAdd(&moby->pos, &moby->pos, pos);
            yaw = FastSubRots(fast_atan2(step.v.x, step.v.y), moby->rot.z);
            pitch = infobot->speed * DEG(20) * FastCos(yaw) / (g_frame_time * INFOBOT_SPEED);
            roll = infobot->speed * -DEG(20) * FastSin(yaw) / (g_frame_time * INFOBOT_SPEED);
            INFOBOT_LEANS(pitch, roll)
            break;
        case INFOBOT_CIRCLES: {
            LevelPath *way = LEVEL_PATH(infobot->path);
            draw_infobot_sparkles(moby);
            infobot->circle_radius = infobot->circle_radius + g_frame_time;
            if (1.0f < infobot->circle_radius) {
                infobot->circle_radius = 1.0f;
            }
            infobot->circle_yaw = FastAddRots(infobot->circle_yaw, g_frame_time * DEG(180));
            offset.v.x = FastCos(infobot->circle_yaw) * infobot->circle_radius;
            offset.v.y = FastSin(infobot->circle_yaw) * infobot->circle_radius;
            offset.v.z = 0.0f;
            yaw = FastAddRots(infobot->circle_yaw, DEG(90));
            INFOBOT_TURNS(z, 2, yaw, g_frame_time * DEG(1440), g_frame_time * DEG(1440), g_frame_time * DEG(720))
            FastVecAdd(&step, &offset, &way->points[way->count - 1]);
            INFOBOT_MOVES_TO(moby, &step);
            if (fast_vec_dist(&g_hero.motion.pos, &way->points[way->count - 1]) < 2.0f && g_hero.health.hp != 0) {
                moby->state = INFOBOT_TAKEN;
            }
            INFOBOT_LEANS(0.0f, 0.0f)
            break;
        }
        case INFOBOT_TAKEN:
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            unlock_planet(infobot->planet);
            mission_set_done(moby->mission);
            if (infobot->checkpoint != -1) {
                set_checkpoint(&level_cuboids[infobot->checkpoint].pos, &level_cuboids[infobot->checkpoint].rot);
            }
            moby->state = INFOBOT_SCENE;
            if (infobot->scene != -1) {
                start_scene(infobot->scene);
            }
            break;
        case INFOBOT_SCENE:
            if (level_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            moby->state = INFOBOT_MOVIE;
            if (infobot->movie != -1) {
                PlayMovieEntryIfIdle(infobot->movie);
            }
            break;
        case INFOBOT_MOVIE:
            if (level_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            if (infobot->last_scene != -1) {
                start_scene(infobot->last_scene);
            }
            moby->state = INFOBOT_LAST_SCENE;
            break;
        case INFOBOT_LAST_SCENE:
            if (level_game_mode == GAME_MODE_CUTSCENE) {
                return;
            }
            memcard_Save(0, -1);
            queue_planet_unlock_message(infobot->planet);
            DELETE_INFOBOT(moby);
            return;
    }
    if (infobot->circle_place != -1 && infobot->train != -1) {
        train = &moby_array_start[infobot->train];
        if (train->oclass == MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE) {
            /* The place rides on the train. */
            step.q = 0;
            RotateWithMoby(moby, train, &level_cuboids[infobot->circle_place].pos, &step,
                           &level_cuboids[infobot->circle_place].pos, &step);
            FastVecAdd(&point, &offset, &level_cuboids[infobot->circle_place].pos);
            INFOBOT_MOVES_TO(moby, &point);
        }
    }
}

/* Gives the four sparkles of an Infobot a start. How fast they turn is not scaled for 50 frames a
   second. */
void start_infobot_sparkles(void *moby) {
    InfobotVars *vars = (InfobotVars *)((Moby *)moby)->pvars;
    char *p = (char *)vars->sparkle_turn;
    int i;
    int ticks;
    for (i = SPARKLES - 1; i >= 0; i--) {
        *(float *)p = random_integer_below(255);
        p += 4;
    }
    p = (char *)vars->sparkle_timer;
    vars->sparkle_spin[0] = -1.0f;
    vars->sparkle_spin[1] = -2.25f;
    vars->sparkle_spin[2] = 1.25f;
    vars->sparkle_spin[3] = 2.5f;
    ticks = 63;
    for (i = SPARKLES - 1; i >= 0; i--) {
        *(int *)p = scale_ticks(ticks);
        ticks += 64;
        p += 4;
    }
    vars->sparkle_size[0] = 2.5f;
    vars->sparkle_size[1] = 3.0f;
    vars->sparkle_size[3] = 2.5f;
    vars->sparkle_size[2] = 3.0f;
}

/* Draws the sparkles of an Infobot that can be seen: four turning stars one behind the other, a bit behind it as the
   camera sees it, that get weaker and stronger.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002cfcb8.c, FUN_L00_002d6cd0. */
void draw_infobot_sparkles(Moby *moby) {
    InfobotVars *vars = (InfobotVars *)moby->pvars;
    Vec4 unused; /* its place, a third of a unit up and down again */
    float place[4] __attribute__((aligned(16)));
    float apart[4] __attribute__((aligned(16)));
    int i, color;
    float phase;

    if (moby->flags & MOBY_HIDDEN) {
        return;
    }
    unused.q = *(VecQuad *)&moby->pos;
    unused.f[2] += 0.333f;
    FastVecSub(place, &level_camera_pos, &moby->pos);
    vec_scale_to_length(place, place, -0.3f);
    vec_scale_to_length(apart, place, 0.1f);
    FastVecAdd(place, place, &moby->pos);
    unused.f[2] -= 0.333f;
    for (i = 0; i < SPARKLES; i++) {
        {
            float turn = vars->sparkle_turn[i] + vars->sparkle_spin[i];
            vars->sparkle_turn[i] = turn;
            if (255.0f <= turn) {
                vars->sparkle_turn[i] = turn - 255.0f;
            } else if (turn <= 0.0f) {
                vars->sparkle_turn[i] = turn + 255.0f;
            }
        }
        if (fast_dec_timer(&vars->sparkle_timer[i])) {
            vars->sparkle_timer[i] = scale_ticks(255);
        }
        phase = IntToFloat(scale_ticks(255) - vars->sparkle_timer[i]);
        phase = phase / (float)scale_ticks(255);
        color = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - phase));
        if (level_game_mode != GAME_MODE_CUTSCENE) {
            spawn_timed_sprite_particle(place, color, truncate_float_to_s32(vars->sparkle_turn[i]) & 0xFF, 53, 1, 2, 0,
                                        vars->sparkle_size[i]);
        }
        FastVecAdd(place, place, apart);
    }
}
/* ---- Places that smoke and burn ---- */

/* Rows of smoke that all the smoking fires of the level share. Those of a spawner with is_mesh 0 are
   single pictures that come and go; its last ones, with is_mesh 1, are broad strips that stay. */
extern Vec4f smoke_particle_unit_positions_v[] __asm__("D_L00_001CBAE0"); /* in the box, -1 to 1 */
extern u8 l00_smoke_fire_particle_facing_flip_flags[];
extern s16 smoke_particle_fade_in_timer[];
extern float smoke_particle_width[]; /* how wide */
extern float smoke_particle_height[]; /* how high */
extern float smoke_particle_scroll[]; /* the picture moves up on it */
extern float smoke_particle_scroll_speed[];
extern s16 smoke_particle_fade_out_timer[]; /* while it fades out */
extern char smoke_particle_is_mesh[];
extern s16 smoke_particle_stay_timer[]; /* until it fades out */

/* What smoke_fire_controller_update works out for them. */
extern float smoke_scroll_offset MACRO_ADDR;
extern float smoke_fade_in_ticks_inv MACRO_ADDR;
extern float smoke_fade_out_ticks_inv MACRO_ADDR;
extern u16 smoke_fade_in_ticks[] MACRO_ADDR; /* a word: how long one fades in */
extern unsigned short smoke_fade_out_ticks SDATA(smoke_fade_out_ticks); /* and out */
extern int smoke_particle_stagger_ticks MACRO_ADDR; /* each one stays so much longer than the one before */

/* The settings of the sparks. */
extern float smoke_spark_spread SDATA(smoke_spark_spread);
extern float smoke_spark_growth SDATA(smoke_spark_growth); /* how they grow */
extern int smoke_sparks_per_frame SDATA(smoke_sparks_per_frame);
extern int smoke_spark_spin_min SDATA(smoke_spark_spin_min); /* how they spin */
extern int smoke_spark_spin_max SDATA(smoke_spark_spin_max);
extern int smoke_fire_emitted_particle_base_color_gp SDATA(smoke_fire_emitted_particle_base_color_gp);
extern float smoke_fire_far_culling_distance_gp SDATA(smoke_fire_far_culling_distance_gp);

typedef struct SmokeFireVars {
    s16 first; /* 0x00 its first row, from take_smoke_particle_places */
    s16 pictures; /* 0x02 how many single pictures */
    s32 volume; /* 0x04 the box where it burns: a number in level_cuboids */
    f32 scroll_speed_min; /* 0x08 */
    f32 scroll_speed_max; /* 0x0C */
    f32 width_min; /* 0x10 */
    f32 width_max; /* 0x14 */
    f32 height_min; /* 0x18 */
    f32 height_max; /* 0x1C */
    f32 spark_speed; /* 0x20 upwards, a second */
    f32 spark_size_min; /* 0x24 */
    f32 spark_size_max; /* 0x28 */
    s16 spark_alpha_min; /* 0x2C */
    s16 spark_alpha_max; /* 0x2E */
    s32 spark_life_min; /* 0x30 */
    s32 spark_life_max; /* 0x34 */
    s32 color; /* 0x38 made from the next three */
    u8 red, green, blue; /* 0x3C */
    u8 pad3F;
    s16 strips; /* 0x40 */
    s16 sparks; /* 0x42 not 0: it gives sparks, and has no smoke at its base */
    f32 strip_width; /* 0x44 the least */
    f32 base_width; /* 0x48 the longer half side of the box */
    f32 height; /* 0x4C of the base, and the least of the strips */
    f32 base_depth; /* 0x50 so far below the middle of the box the base starts */
    s32 texture; /* 0x54 of the pictures and strips, in the effect textures from 40 on */
    s32 base_texture; /* 0x58 */
    u8 strip_alpha; /* 0x5C KEPT: the alpha of a strip is this times 0 or 1 */
    u8 smoke_red, smoke_green, smoke_blue; /* 0x5D of the strips and the base */
} SmokeFireVars;
typedef char smoke_fire_vars_size[(sizeof(SmokeFireVars) == 96) ? 1 : -1];

#define EFFECT_TEXTURES 40
#define SMOKE_IS_SEEN_FROM 128.0f /* its sparks */

extern void initialize_smoke_fire_spawner_mesh_particle(Moby *, int);
/* KEPT: here the size comes after the colour. */
extern Particle *spawn_drifting_glow_particle_v(Vec4f *, int, float, float, Vec4f *, float, int,
                                                float) __asm__("func_L00_0026DEA0");

void draw_smoke_fire_spawner(Moby *);

/* A place that smokes and burns: it makes its rows of smoke once, and gives sparks if it has them.
   smoke_fire_controller (class 809) has to be in the same level.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002cfcb8.c, FUN_L00_002d6f28. */
void particle_spawner_smoke_fire_update(Moby *moby) {
    SmokeFireVars *vars = (SmokeFireVars *)moby->pvars;
    u8 *box;
    Vec4f ball, place, start;
    float side, size;
    int i, j, first, end, color, value;
    Particle *part;
    DriftingGlowData *glow;

    switch (moby->state) {
        case MOBY_STARTS:
            moby->state = MOBY_RUNS;
            moby->update_dist = 255;
            if (vars->volume == -1) {
                DeleteMoby(moby);
                return;
            }
            vars->base_width = FastVecLength(&level_cuboids[vars->volume].axis[1]);
            side = FastVecLength(&level_cuboids[vars->volume].axis[0]);
            if (vars->base_width < side)
                vars->base_width = side;
            if (vars->strips)
                vars->strip_width = vars->base_width;
            else
                vars->strip_width = 3.0f;
            vars->base_depth = FastVecLength(&level_cuboids[vars->volume].axis[2]) * 0.5f;
            first = vars->first = take_smoke_particle_places(vars->pictures + vars->strips);
            end = first + vars->pictures;
            for (i = first; i < end; i++) {
                value = random_integer_below(2);
                smoke_particle_unit_positions_v[i].w = 1.0f;
                l00_smoke_fire_particle_facing_flip_flags[i] = value;
                reset_smoke_fire_spawner_particle(moby, i);
                smoke_particle_fade_in_timer[i] = 0;
            }
            j = end;
            end = end + vars->strips;
            for (i = j; i < end; i++) {
                value = random_integer_below(2);
                smoke_particle_unit_positions_v[i].w = 1.0f;
                l00_smoke_fire_particle_facing_flip_flags[i] = value;
                initialize_smoke_fire_spawner_mesh_particle(moby, i);
            }
            level_cuboids[vars->volume].pos.f[3] = 1.0f;
            vars->color = vars->blue << 16 | vars->green << 8 | vars->red;
            return;
        case MOBY_RUNS:
            box = (u8 *)&level_cuboids[vars->volume];
            qcopy(&ball, &((LevelCuboid *)box)->pos);
            ball.z += 9.0f;
            ball.w = 10.0f;
            if (FastBSphereCheck(&ball, smoke_fire_far_culling_distance_gp) < 0)
                return;
            if (vars->sparks && vec_distance_xy(&level_camera_pos, &moby->pos) < SMOKE_IS_SEEN_FROM) {
                for (end = 0; end < smoke_sparks_per_frame; end++) {
                    /* From somewhere at the top of the box, upwards. */
                    place.x = randf_sym(0.0f, 1.0f);
                    place.y = randf_sym(0.0f, 1.0f);
                    place.z = 1.0f;
                    place.w = 1.0f;
                    transform_vector(&start, &place, box);
                    start.z += 0.5f;
                    place.x = randf_sym(0.0f, g_frame_time * 0.25f);
                    place.y = randf_sym(0.0f, g_frame_time * 0.25f);
                    place.z = vars->spark_speed * g_frame_time;
                    size = random_float_between(vars->spark_size_min, vars->spark_size_max);
                    color = random_int_between(vars->spark_alpha_min, vars->spark_alpha_max) << 24 |
                            smoke_fire_emitted_particle_base_color_gp;
                    value = random_int_between(smoke_spark_spin_min, smoke_spark_spin_max);
                    part = spawn_drifting_glow_particle_v(&start, value, smoke_spark_spread, 1.0f, &place,
                                                          smoke_spark_growth, color, size);
                    if (part) {
                        glow = (DriftingGlowData *)part->data;
                        part->timer = scale_ticks_r(random_int_between(vars->spark_life_min, vars->spark_life_max));
                        glow->state = GLOW_FADES_IN_TO_MAX;
                        glow->max_alpha = color >> 24;
                        glow->max_timer = part->timer;
                        if (random_integer_below(2))
                            part->blend = PART_BLENDS;
                    }
                }
            }
            add_late_draw_callback(draw_smoke_fire_spawner, moby);
            return;
    }
}

extern int smoke_fire_particle_steady_alpha_gp SDATA(smoke_fire_particle_steady_alpha_gp);
extern float k_smoke_alpha_scale SDATA(k_smoke_alpha_scale);
extern u8 smoke_quad_vertex_alpha_mask[4]
    SDATA(smoke_quad_vertex_alpha_mask); /* 0 or 1 for each vertex: the top is not seen */
extern u8 smoke_mesh_vertex_alpha_mask[8] SDATA(smoke_mesh_vertex_alpha_mask);
/* Vertices and places in the picture of the three shapes. x is always 0: they stand up facing the camera. */
extern int smoke_fire_mesh_quad_vertex_indices[][4]; /* six quads; the strips have only the third and fourth */
extern float smoke_fire_mesh_particle_local_positions[][4];
extern float smoke_fire_mesh_particle_v_coordinates[];
extern float smoke_fire_mesh_particle_u_coordinates[];
extern float smoke_fire_particle_quad_local_positions[][4];
extern float smoke_fire_particle_quad_texture_coordinates[];
extern float smoke_fire_base_mesh_local_positions[][4];
extern float smoke_fire_base_mesh_v_coordinates[];
extern float smoke_fire_base_mesh_u_coordinates[];

/* Draws the smoke of a spawner: pictures that fade in, stay and fade out somewhere else each time, strips that stay,
   and at the base a broad shape of six quads. They face the camera, some of them turned round, and the pictures on
   them move up. */
void draw_smoke_fire_spawner(Moby *spawner) {
    Vec4 position, up;
    Vec4 facing[4], flipped[4];
    CornerQuad quad;
    SmokeFireVars *vars = (SmokeFireVars *)spawner->pvars;
    LevelCuboid *volume;
    int strip_alpha, smoke_color, end;
    Vec4 *transform;
    int alpha, i, k, j, index, corner;
    float width, height, scroll, one;
    float *vertex;
    Vec4 *front;
    int (*rows)[4];

    strip_alpha = vars->strip_alpha << 24;
    smoke_color = vars->smoke_blue << 16 | vars->smoke_green << 8 | vars->smoke_red;
    volume = &level_cuboids[vars->volume];
    end = vars->first + vars->pictures + vars->strips;
    qcopy(&position, &spawner->pos);
    up.q = 0;
    position.f[3] = 1.0f;
    up.f[2] = 1.0f;
    FastVecSub(&facing[0], &level_camera_pos, &position);
    vec_scale_to_length(&facing[0], &facing[0], 1.0f);
    FastVecCross(&facing[1], &facing[0], &up);
    vec_scale_to_length(&facing[1], &facing[1], 1.0f);
    FastVecCross(&facing[2], &facing[1], &facing[0]);
    qcopy(&facing[3], &position);
    do {
        FastVecScale(&flipped[0], &facing[0], -1.0f);
        FastVecCross(&flipped[1], &flipped[0], &up);
        vec_scale_to_length(&flipped[1], &flipped[1], 1.0f);
        FastVecCross(&flipped[2], &flipped[1], &flipped[0]);
        qcopy(&flipped[3], &facing[3]);
    } while (0); /* KEPT: the code only matches with this loop */
    quad.tex0 = GetEffectTex(vars->texture + EFFECT_TEXTURES);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_ADD | (0x80L << 32);
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    front = facing;
    for (i = vars->first; i < end; i++) {
        scroll = smoke_particle_scroll[i] - smoke_particle_scroll_speed[i] * frame_scale;
        smoke_particle_scroll[i] = scroll;
        transform = l00_smoke_fire_particle_facing_flip_flags[i] ? flipped : front;
        if (scroll <= -8.0f) {
            smoke_particle_scroll[i] = scroll + 8.0f;
        }
        transform_vector(&transform[3], &smoke_particle_unit_positions_v[i], volume);
        width = smoke_particle_width[i];
        height = smoke_particle_height[i];
        if (((u8 *)smoke_particle_is_mesh)[i]) {
            rows = smoke_fire_mesh_quad_vertex_indices;
            quad.alpha = GS_BLEND_MIX | (0x80L << 32);
            one = 1.0f;
            for (k = 2; k < 4; k++) {
                for (j = 0; j < 4; j++) {
                    index = rows[k][j];
                    vertex = smoke_fire_mesh_particle_local_positions[index];
                    quad.corner[j].f[0] = vertex[0];
                    quad.corner[j].f[1] = vertex[1] * width;
                    quad.corner[j].f[2] = vertex[2] * height;
                    quad.corner[j].f[3] = one;
                    transform_vector(&quad.corner[j], &quad.corner[j], transform);
                    quad.uv[j][0] = smoke_fire_mesh_particle_u_coordinates[index * 2] + smoke_particle_scroll[i];
                    quad.uv[j][1] = smoke_fire_mesh_particle_v_coordinates[index * 2];
                    quad.color[j] = strip_alpha * smoke_mesh_vertex_alpha_mask[index] | smoke_color;
                }
                draw_world_quad(&quad, 0, 0);
            }
        } else {
            if (smoke_particle_fade_in_timer[i]) {
                FastDecTimer(&smoke_particle_fade_in_timer[i]);
                alpha = truncate_float_to_s32(
                    (1.0f - IntToFloat(smoke_particle_fade_in_timer[i]) * smoke_fade_in_ticks_inv) *
                    k_smoke_alpha_scale);
            } else if (smoke_particle_fade_out_timer[i]) {
                if (FastDecTimer(&smoke_particle_fade_out_timer[i])) {
                    reset_smoke_fire_spawner_particle(spawner, i);
                    alpha = 0;
                    l00_smoke_fire_particle_facing_flip_flags[i] = random_integer_below(2);
                } else {
                    alpha = truncate_float_to_s32(IntToFloat(smoke_particle_fade_out_timer[i]) *
                                                  smoke_fade_out_ticks_inv * k_smoke_alpha_scale);
                }
            } else {
                if (FastDecTimer(&smoke_particle_stay_timer[i])) {
                    smoke_particle_fade_out_timer[i] = smoke_fade_out_ticks;
                }
                alpha = smoke_fire_particle_steady_alpha_gp;
            }
            alpha <<= 24;
            quad.alpha = GS_BLEND_ADD | (0x80L << 32);
            one = 1.0f;
            for (corner = 0; corner < 4; corner++) {
                quad.corner[corner].f[0] = smoke_fire_particle_quad_local_positions[corner][0];
                quad.corner[corner].f[1] = smoke_fire_particle_quad_local_positions[corner][1] * width;
                quad.corner[corner].f[2] = smoke_fire_particle_quad_local_positions[corner][2] * height;
                quad.corner[corner].f[3] = one;
                quad.uv[corner][0] =
                    smoke_fire_particle_quad_texture_coordinates[corner * 2] - smoke_particle_scroll[i];
                quad.uv[corner][1] = smoke_fire_particle_quad_texture_coordinates[corner * 2 + 1];
                quad.color[corner] = alpha * smoke_quad_vertex_alpha_mask[corner] | vars->color;
                transform_vector(&quad.corner[corner], &quad.corner[corner], transform);
            }
            draw_world_quad(&quad, 0, 0);
        }
    }
    quad.tex0 = GetEffectTex(vars->base_texture + EFFECT_TEXTURES);
    quad.alpha = GS_BLEND_MIX | (0x80L << 32);
    qcopy(&facing[3], &volume->pos);
    facing[3].f[2] -= vars->base_depth;
    if (vars->sparks == 0) {
        for (k = 0; k < 6; k++) {
            for (j = 0; j < 4; j++) {
                index = smoke_fire_mesh_quad_vertex_indices[k][j];
                vertex = smoke_fire_base_mesh_local_positions[index];
                quad.corner[j].f[0] = vertex[0];
                quad.corner[j].f[1] = vertex[1] * vars->base_width;
                quad.corner[j].f[2] = vertex[2] * vars->height;
                quad.corner[j].f[3] = 1.0f;
                transform_vector(&quad.corner[j], &quad.corner[j], facing);
                quad.uv[j][0] = smoke_fire_base_mesh_u_coordinates[index * 2] + smoke_scroll_offset;
                quad.uv[j][1] = smoke_fire_base_mesh_v_coordinates[index * 2];
                quad.color[j] = smoke_mesh_vertex_alpha_mask[index] * 0xFF000000 | smoke_color;
            }
            draw_world_quad(&quad, 0, 0);
        }
    }
}

void func_L00_002D90A0_r(Moby *, int) __asm__("func_L00_002D90A0");

/* Starts picture i of a spawner again: somewhere else in the box, with another size and speed. Each picture stays a
   while longer than the one before it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002cfcb8.c, FUN_L00_002d7bf0. */
void func_L00_002D90A0_r(Moby *moby, int i) {
    SmokeFireVars *vars = (SmokeFireVars *)moby->pvars;
    Vec4f *place;
    int number;
    float x = randf_sym(0.0f, 1.0f);
    place = &smoke_particle_unit_positions_v[i];
    place->x = x;
    place->y = randf_sym(0.0f, 1.0f);
    place->z = randf_sym(0.0f, 1.0f);
    smoke_particle_width[i] = random_float_between(vars->width_min, vars->width_max);
    smoke_particle_height[i] = random_float_between(vars->height_min, vars->height_max);
    smoke_particle_scroll[i] = 0.0f;
    smoke_particle_scroll_speed[i] = random_float_between(vars->scroll_speed_min, vars->scroll_speed_max);
    smoke_particle_fade_in_timer[i] = *smoke_fade_in_ticks;
    smoke_particle_fade_out_timer[i] = 0;
    number = i - vars->first;
    smoke_particle_stay_timer[i] = (number + 1) * smoke_particle_stagger_ticks;
    smoke_particle_is_mesh[i] = 0;
}

extern float smoke_particle_unit_positions[][4];

/* Makes strip i of a spawner, somewhere in the box; it stays. */
void initialize_smoke_fire_spawner_mesh_particle(Moby *moby, int i) {
    SmokeFireVars *vars = (SmokeFireVars *)moby->pvars;
    float width, height, x;
    float *place;
    x = randf_sym(0.0f, 1.0f);
    place = smoke_particle_unit_positions[i];
    place[0] = x;
    place[1] = randf_sym(0.0f, 1.0f);
    place[2] = randf_sym(0.0f, 1.0f);
    width = vars->strip_width;
    height = vars->height;
    smoke_particle_width[i] = random_float_between(width, width + 2.0f);
    smoke_particle_height[i] = random_float_between(height, height + 4.0f);
    smoke_particle_scroll[i] = 0.0f;
    smoke_particle_scroll_speed[i] = random_float_between(0.003f, 0.005f);
    smoke_particle_is_mesh[i] = 1;
}

/* ---- A burst that grows and fades ---- */


/* Makes one at `place`, `size` times as big as normal. Returns 0 if no moby is free. */
void *spawn_burst_moby(void *place, float size) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_BURST);
    if (moby != 0) {
        copy_hero_light(moby);
        set_moby_color(moby, 40, 40, 70);
        moby->update_dist = 255;
        moby->draw_dist = 64;
        moby->scale *= size;
        qcopy(&moby->pos, place);
        moby->rot.z = random_angle_radians();
        moby_build_matrix(moby);
    }
    return moby;
}
/* The burst: grows by 2.5 % a frame and goes after 42 frames or so; the time is not scaled for 50 frames a second.
   KEPT: DeleteMoby gets the moby because it is still in the register. */
void grow_and_fade_out_update(Moby *moby) {
    moby->scale = moby->scale * 1.025f;
    moby->alpha = *(char *)&moby->alpha - 3;
    if ((unsigned char)*(char *)&moby->alpha < 4)
        DeleteMoby_v();
}
