/* What only Veldin has (level 0, Kyzil Plateau): Clank, who takes the hero to Novalis
   (MOBY_CLASS_CLANK_CUTSCENE_TRIGGER), the Helpdesk hints, the robots with a beam (MOBY_CLASS_VELDIN_ROBOT_ENEMY),
   the drawing of their beams and effects of its cutscenes. The vendor orb is not here. The page docs/game/veldin1.md
   tells it in order.
   Starts at 0x002DB278 (was vendor_002DB278.c). */
#include "common.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "asm_functions/shared_levels.h"
#include "game/system/space.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/cheat.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "enums/game_mode.h"
#include "enums/level.h"
#include "enums/moby_class.h"
#include "enums/special_item.h"
#include "pvars/morphoray.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/gs_packet.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/world_quad.h"
#include "enums/help_record.h"

extern Hero g_hero;
extern MoveUsage usage_stats[];
extern unsigned char gSpecialItems[];
extern MoveUsage help_records[];
extern int level_game_mode MACRO_ADDR; /* enum GameMode */
extern Moby *moby_array_start MACRO_ADDR;

#define BLEND_TO(moby, anim, frame, ticks)                \
    if ((moby)->next_seq != (anim)) {                     \
        MobyBlendAnimation((moby), (anim), frame, ticks); \
    }

/* ---- Clank */

/* Vars of Clank */
typedef struct ClankTriggerVars {
    u8 pad_00[32];
    DialogState talk; /* 0x20 */
    s32 cuboid; /* 0x60 he can be talked to from everywhere in here, once he was met */
} ClankTriggerVars;

/* Moby.state of Clank */
enum ClankTriggerState { CLANK_STARTS = 0, CLANK_WAITS = 1, CLANK_TALKS = 2 };

#define TALK_IS_OVER 4 /* DialogState.last_step */
#define CLANK_STEP_MET_BEFORE 1 /* DialogState.step, when the game starts with this set */

extern char help_stats_base[]; /* KEPT: the s16 13 after it is only reached from here. Its use is not known. */

/* Clank, who waits beside the ship. In a cutscene the moby is hidden, as the scene has its own Clank. At the first
   visit the talk starts from anywhere (range 255). After that (gSpecialItems remembers that the level was seen, before
   any talk) the hero must be within 6 of him, or 32 inside his cuboid: twice DialogState.range. After step 4 of the
   talk the ship flies to level 1, Novalis. */
void clank_cutscene_trigger_update(Moby *moby) {
    unsigned char *items;
    unsigned char *items_again; /* KEPT: the address is worked out twice */
    ClankTriggerVars *vars = (ClankTriggerVars *)moby->pvars;
    if (level_game_mode == GAME_MODE_CUTSCENE) {
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
    } else {
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
    }
    switch (moby->state) {
        case CLANK_STARTS:
            *(short *)(help_stats_base + 13) = 1;
            DialogRequest_Init(moby, &vars->talk);
            items = gSpecialItems;
            if (items[SPECIAL_ITEM_MET_CLANK_ON_VELDIN]) {
                vars->talk.step = CLANK_STEP_MET_BEFORE;
                vars->talk.range = 3.0f;
                vars->talk.last_step = 0;
            } else {
                vars->talk.range = 255.0f;
            }
            items_again = gSpecialItems;
            items_again[SPECIAL_ITEM_MET_CLANK_ON_VELDIN] = 1;
            moby->update_dist = 255;
            moby->state = CLANK_WAITS;
            break;
        case CLANK_WAITS:
            if (vars->talk.step) {
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid)) {
                    vars->talk.range = 16.0f;
                } else {
                    vars->talk.range = 3.0f;
                }
            }
            if (Npc_TryStartDialog(moby, &vars->talk)) {
                moby->state = CLANK_TALKS;
                vars->talk.range = 3.0f;
            }
            if (vars->talk.last_step >= TALK_IS_OVER && level_game_mode != GAME_MODE_SPACE) {
                request_space_load(LEVEL_NOVALIS);
            }
            break;
        case CLANK_TALKS:
            if (level_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = CLANK_WAITS;
            }
            break;
    }
}

/* ---- Hints */

/* Vars of the moby with the hints. Cuboids are places in the cuboids of the level. */
typedef struct VeldinHintVars {
    s32 comet_strike_cuboid; /* 0x00 */
    s32 hyper_strike_cuboid; /* 0x04 */
    s32 bomb_glove_cuboid; /* 0x08 */
    u8 pad_0C[4];
    s32 interrupt_cuboid; /* 0x10 */
    s32 nanotech_crates[4]; /* 0x14 places in moby_array_start, -1 none */
} VeldinHintVars;


/* The Helpdesk hints of Veldin. Each is asked for until its row of help_records shows that it was played: the
   welcome at once, and in cuboids of their own how to stop a message, the Comet-Strike and the Hyper-Strike (only if
   the player has not done them yet), and the Bomb Glove. When one of the Nanotech crates is gone, the hint about
   Nanotech comes: one text for a hero with less than 4 health, another for one with 4 or more. */
void help_hints_update_l00(Moby *moby) {
    VeldinHintVars *vars;
    MoveUsage *records;
    s32 *crate;
    s32 i;
    s32 none;
    s32 is_free;
    s32 is_deleted;
    Moby *moby_or_none;
    Hero *hero;

    vars = (VeldinHintVars *)moby->pvars;
    if (moby->state == MOBY_STARTS) {
        moby->state = MOBY_RUNS;
        moby->update_dist = 255;
    }
    /* KEPT: `records` is loaded again for each group of hints. */
    records = help_records;
    if (records[HELP_RECORD_WELCOME].count == 0) {
        help_request(HELP_WELCOME, HELP_RECORD_WELCOME);
    }
    if (records[HELP_RECORD_INTERRUPT_HELPDESK].count == 0) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->interrupt_cuboid)) {
            help_request(HELP_INTERRUPT_HELPDESK, HELP_RECORD_INTERRUPT_HELPDESK);
        }
    }
    {
        MoveUsage *records = help_records;
        if (records[HELP_RECORD_COMET_STRIKE].count == 0) {
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->comet_strike_cuboid)) {
                if (usage_stats[USAGE_WRENCH_THROW].count == 0) {
                    help_request(HELP_COMET_STRIKE, HELP_RECORD_COMET_STRIKE);
                }
            }
        }
    }
    {
        MoveUsage *records = help_records;
        if (records[HELP_RECORD_HYPER_STRIKE].count == 0 && usage_stats[USAGE_WRENCH_SLAM].count == 0) {
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->hyper_strike_cuboid)) {
                help_request(HELP_HYPER_STRIKE, HELP_RECORD_HYPER_STRIKE);
            }
        }
    }
    if (help_records[HELP_RECORD_BOMB_GLOVE].count == 0) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->bomb_glove_cuboid)) {
            help_request(HELP_BOMB_GLOVE, HELP_RECORD_BOMB_GLOVE);
        }
    }
    {
        MoveUsage *records = help_records;
        if (records[HELP_RECORD_NANOTECH_HURT].count != 0) {
            return;
        }
        if (records[HELP_RECORD_NANOTECH].count != 0) {
            return;
        }
    }
    hero = &g_hero;
    crate = vars->nanotech_crates;
    none = -1;
    is_free = MOBY_FREE;
    is_deleted = MOBY_DELETED;
    i = 3;
    do {
        s32 place = *crate;
        if (place != none) {
            moby_or_none = (Moby *)((unsigned char *)moby_array_start + (place << 8));
            if (moby_or_none == 0 || moby_or_none->state == is_free || moby_or_none->state == is_deleted) {
                if (hero->health.hp < 4) {
                    help_request(HELP_NANOTECH_HURT, HELP_RECORD_NANOTECH_HURT);
                } else {
                    help_request(HELP_NANOTECH, HELP_RECORD_NANOTECH);
                }
            }
        }
        crate++;
    } while (--i >= 0);
}

/* ---- Robots */

/* Vars of a robot */
typedef struct VeldinRobotVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade color_fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    TargetLock lock; /* 0x0D0 */
    Manip head; /* 0x120 larger with the cheat */
    u8 pad_160[64];
    Vec4 spawn_pos; /* 0x1A0 nothing here reads it */
    u8 pad_1B0[4];
    s32 area_path; /* 0x1B4 it comes when its target is in here, place in level_paths */
    s32 walk_path; /* 0x1B8 its way in, -1 none */
    s32 toad; /* 0x1BC it shoots at this moby too: place in moby_array_start, -1 none */
    Vec4A flame_pos; /* 0x1C0 */
    f32 turn_velocity; /* 0x1D0 */
    f32 speed; /* 0x1D4 per frame */
    s16 loops; /* 0x1D8 of the beam animation, so far */
    s16 angry_timer; /* 0x1DA frames for which it sees farther, after a Taunter */
    s32 point; /* 0x1DC of the walk path that it goes to */
} VeldinRobotVars;

/* Moby.state of a robot */
enum VeldinRobotState {
    ROBOT_STARTS = 0,
    ROBOT_HIDES = 1,
    ROBOT_WALKS_IN = 2,
    ROBOT_LOOKS = 3, /* turns to the target */
    ROBOT_AIMS = 4,
    ROBOT_FIRES = 5,
    ROBOT_RESTS = 6,
    ROBOT_WAS_HIT = 7,
    ROBOT_DIES = 8
};

/* Its animations */
enum VeldinRobotAnim {
    ROBOT_ANIM_STAND = 1,
    ROBOT_ANIM_STAND_B = 2,
    ROBOT_ANIM_SEES = 4, /* the hero is near */
    ROBOT_ANIM_AIM = 5,
    ROBOT_ANIM_FIRE = 6,
    ROBOT_ANIM_CHEER = 7, /* its beam hit the hero: it hops with both arms up */
    ROBOT_ANIM_HIT = 8,
    ROBOT_ANIM_WALK = 9,
    ROBOT_ANIM_DIE = 11,
    ROBOT_ANIM_GIVE_UP = 12 /* it did not */
};

#define ROBOT_TURN_SPEED DEG(720) /* per second */
#define ROBOT_ANGRY_SIGHT 37.0f
#define ROBOT_PIECE_CLASS 1963
#define ROBOT_PIECE_1935 1935
/* Sends the robot back to work after the beam */
#define ROBOT_STOPS_BEAM(moby, anim) \
    release_beam_slot_by_id(moby);   \
    (moby)->state = ROBOT_RESTS;     \
    BLEND_TO(moby, anim, 0, scale_ticks(10))
#define ROBOT_LOSES(moby, piece)                                                                                \
    SpawnBreakFragment(moby, piece, &(moby)->pos, &(moby)->rot, 0, 0, 0.0f, veldin1_zero_vec, veldin1_zero_vec, \
                       veldin1_zero_vec)

extern unsigned char gCheats[] MACRO_ADDR;
extern float frame_scale_sq SDATA(g_frame_scale_sq);
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float robot_beam_length SDATA(veldin1_robot_beam_length);
extern int robot_beam_loops SDATA(veldin1_robot_beam_loops); /* of the animation, then it gives up */
extern float veldin1_robot_beam_sweep_angle SDATA(veldin1_robot_beam_sweep_angle);
extern float level_camera_pos[]; /* the place of the camera */
extern CollisionHit coll_hit_result;
extern LevelPath *level_paths[];
extern float veldin1_zero_vec[] MACRO_ADDR;

extern void update_veldin_robot_damage_and_targeting(void *);

extern int truncate_float_to_s32(float);

/* KEPT: these two have another order of arguments than the shared prototypes; it shows in the code. */
extern float SteerAngleWithVelocity_v(void *, float, void *, float, float, float) __asm__("func_L00_0025CE58");

extern float ApproachWithVelocity_v(float, float, float, float, float *, float *) __asm__("func_00214D88");

extern void update_veldin_robot_effects(Moby *);

/* The robot of Veldin. It may first walk a path into the arena, and wait there until its target is in reach. Then it
   turns to the target, takes one of the three beam slots, and turns a beam 5 long
   from about the target to 8.6 degrees beside it. After a hit,
   or when the animation has looped a few times, it lets the slot go and starts again. A hit throws it back, and at its
   death it falls apart.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l00/gameplay_vendor_002e0988.c, FUN_L00_002e0b88. */
void veldin_robot_enemy_update(Moby *moby) {
    VeldinRobotVars *vars;
    Moby *target;
    LevelPath *path;
    Vec4 delta;
    Vec4 end; /* of the beam; before that a step of its walk */
    Vec4 joint[4]; /* the place of the beam is in the last row */
    HitInfo hit;
    Vec4 middle;
    f32 step; /* how far it walks in this frame; not used */
    s32 is_on;

    vars = (VeldinRobotVars *)moby->pvars;
    update_veldin_robot_damage_and_targeting(moby);
    target = vars->lock.moby;
    set_joint_turn_cheat_scale(&vars->head, 2.5f);
    if (gCheats[CHEAT_BIG_HEAD_ENEMIES] != 0) {
        update_joint_turn(moby, &vars->head, 2, frame_scale_sq * 0.03f, frame_scale_sq * 0.3f);
    }
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, level_camera_pos) < 27.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 21;
    }
    switch (moby->state) {
        case ROBOT_STARTS:
            qcopy(&vars->spawn_pos, &moby->pos);
            vars->info.wrench_sound = 0;
            vars->info.health = 2.0f;
            vars->info.weight = 1;
            vars->info.max_health = 2;
            vars->info.look_range = truncate_float_to_s32(14.0f);
            vars->info.look_height = truncate_float_to_s32(8.0f);
            vars->point = 1;
            if (random_integer_below(2) != 0) {
                moby->flags |= MOBY_MIRRORED;
            }
            if (vars->walk_path >= 0) {
                if (vars->area_path == -1) {
                    DeleteMoby(moby);
                    return;
                }
                qcopy(&moby->pos, &level_paths[vars->walk_path]->points[0]);
                moby->state = ROBOT_HIDES;
                BLEND_TO(moby, ROBOT_ANIM_STAND, 0, 5);
            } else {
                moby->state = ROBOT_LOOKS;
                BLEND_TO(moby, ROBOT_ANIM_STAND, 0, 5);
            }
            break;
        case ROBOT_HIDES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq == ROBOT_ANIM_STAND && random_integer_below(4) == 0) {
                    BLEND_TO(moby, ROBOT_ANIM_STAND_B, 0, scale_ticks(20));
                } else {
                    BLEND_TO(moby, ROBOT_ANIM_STAND, 0, scale_ticks(20));
                }
            }
            if (vars->lock.result != LOCK_NONE) {
                moby->state = ROBOT_WALKS_IN;
                BLEND_TO(moby, ROBOT_ANIM_WALK, 0, scale_ticks(10));
            }
            break;
        case ROBOT_WALKS_IN:
            step = 0.0f;
            path = level_paths[vars->walk_path];
            qcopy(&delta, &path->points[vars->point]);
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(delta.f[0] - moby->pos.x, delta.f[1] - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * ROBOT_TURN_SPEED,
                                     g_frame_time_sq * ROBOT_TURN_SPEED, g_frame_time * ROBOT_TURN_SPEED);
            FastVecSub(&end, &delta, &moby->pos);
            ApproachWithVelocity_v(fast_vec_dist(&moby->pos, &path->points[path->count - 1]), g_frame_time_sq * 8.0f,
                                   g_frame_time_sq * 16.0f, g_frame_time * 12.0f, &step, &vars->speed);
            if (FastVecLength(&end) < vars->speed + vars->speed) {
                vars->point++;
                if (vars->point == path->count) {
                    moby->state = ROBOT_LOOKS;
                    BLEND_TO(moby, ROBOT_ANIM_STAND, 0, scale_ticks(10));
                }
            }
            vec_scale_to_length(&end, &end, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, &end);
            break;
        case ROBOT_LOOKS:
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * ROBOT_TURN_SPEED,
                                     g_frame_time_sq * ROBOT_TURN_SPEED, g_frame_time * ROBOT_TURN_SPEED);
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 20.0f) {
                BLEND_TO(moby, ROBOT_ANIM_SEES, 0, scale_ticks(20));
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(moby, (random_integer_below(2) + ROBOT_ANIM_STAND), 0, scale_ticks(20));
            }
            if (vars->lock.result != LOCK_NONE && register_beam_slot(moby, 0, 0) != 0) {
                moby->state = ROBOT_AIMS;
                BLEND_TO(moby, ROBOT_ANIM_AIM, 0, scale_ticks(10));
            }
            break;
        case ROBOT_AIMS:
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * ROBOT_TURN_SPEED,
                                     g_frame_time_sq * ROBOT_TURN_SPEED, g_frame_time * ROBOT_TURN_SPEED);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                vars->loops = 0;
                moby->state = ROBOT_FIRES;
                BLEND_TO(moby, ROBOT_ANIM_FIRE, 0, scale_ticks(10));
            }
            break;
        case ROBOT_FIRES: {
            f32 yaw;
            s32 last;

            yaw = fast_atan2(vars->lock.pos.f[0] - moby->pos.x, vars->lock.pos.f[1] - moby->pos.y);
            if (moby->flags & MOBY_MIRRORED) {
                yaw = FastAddRots(yaw, veldin1_robot_beam_sweep_angle);
            } else {
                yaw = FastSubRots(yaw, veldin1_robot_beam_sweep_angle);
            }
            SteerAngleWithVelocity_v(&moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(90),
                                     g_frame_time_sq * DEG(90), g_frame_time * ROBOT_TURN_SPEED);
            get_moby_joint_matrix_in_level(moby, 0, joint);
            qcopy(&delta, &moby->rot_row0);
            delta.f[2] = 0.0f;
            vec_scale_to_length(&delta, &delta, robot_beam_length);
            FastVecAdd(&end, &joint[3], &delta);
            is_on = 0;
            hit.flags = HIT_FROM_MOBY;
            hit.source = moby;
            hit.has_push = 1;
            hit.damage = 1.0f;
            hit.push.f[0] = FastCos(moby->rot.z);
            hit.push.f[1] = FastSin(moby->rot.z);
            hit.push.f[3] = HIT_PUSH_MARK;
            hit.strength = 1;
            hit.source_class = *(u16 *)&moby->oclass;
            hit.push.f[2] = 1.0f;
            hit.kind = HIT_KIND_WRENCH;
            if (moby->seq == moby->next_seq && get_moby_anim_frame(moby) > 1.0f) {
                is_on = 1;
                hit.flags |= HIT_HURTS_HERO;
            }
            qcopy(&middle, &moby->pos);
            middle.f[2] += 0.5f;
            if (coll_line(&joint[3], &middle, 0, (int)moby, (int)&hit) != 0 && is_on != 0 &&
                coll_hit_result.moby == (s32)g_hero.moby) {
                ROBOT_STOPS_BEAM(moby, ROBOT_ANIM_CHEER);
            }
            if (coll_line(&joint[3], &end, 0, (int)moby, (int)&hit) != 0) {
                qcopy(&end, &coll_hit_result.point);
                if (is_on != 0 && coll_hit_result.moby == (s32)g_hero.moby) {
                    ROBOT_STOPS_BEAM(moby, ROBOT_ANIM_CHEER);
                }
            }
            set_beam_origin_transform_and_endpoint(moby, joint, &end);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                last = robot_beam_loops;
                if (vars->loops++ == last) {
                    ROBOT_STOPS_BEAM(moby, ROBOT_ANIM_GIVE_UP);
                }
            }
            break;
        }
        case ROBOT_RESTS:
            SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &vars->turn_velocity, g_frame_time_sq * ROBOT_TURN_SPEED,
                                     g_frame_time_sq * ROBOT_TURN_SPEED, g_frame_time * ROBOT_TURN_SPEED);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = ROBOT_LOOKS;
                BLEND_TO(moby, ROBOT_ANIM_STAND, 0, scale_ticks(10));
            }
            break;
        case ROBOT_WAS_HIT:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_LOST)) {
                moby->state = ROBOT_LOOKS;
                BLEND_TO(moby, ROBOT_ANIM_STAND, 0, scale_ticks(10));
            }
            break;
        case ROBOT_DIES:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_LOST)) {
                spawn_small_explosion(moby, &moby->pos, -1, 0.75f, 13.0f);
                spawn_moby_break_fragments(moby, ROBOT_PIECE_CLASS, 1, ROBOT_PIECE_CLASS, 1, 4, 0);
                ROBOT_LOSES(moby, MOBY_CLASS_ROBOT_ARM_1933);
                ROBOT_LOSES(moby, MOBY_CLASS_ROBOT_ARM_1934);
                ROBOT_LOSES(moby, ROBOT_PIECE_1935);
                DeleteMoby(moby);
                return;
            }
            break;
    }
    update_veldin_robot_effects(moby);
}

/* KEPT: the order of the arguments, as above. */
extern int FindNearestTargetMoby_v(void *, float, void *) __asm__("func_L00_00260D30");
extern float veldin1_robot_target_range SDATA(veldin1_robot_target_range);
extern float veldin_robot_knockback_gravity_gp SDATA(veldin_robot_knockback_gravity_gp);
extern float veldin_robot_knockback_xy_speed_step_gp SDATA(veldin_robot_knockback_xy_speed_step_gp);
extern float veldin1_robot_hit_knock_speed SDATA(veldin1_robot_hit_knock_speed);
extern float veldin1_robot_hit_knock_lift SDATA(veldin1_robot_hit_knock_lift);

/* Takes the hits on the robot and picks its target. Its reach is 24, and 37 for three to five seconds after a
   Taunter called it. The target is the hero, a Decoy or a chicken of the Morph-o-Ray; a robot with a
   toad in its vars goes for that one while it is nearer.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l00/gameplay_vendor_002e0988.c, FUN_L00_002e1678. */
void update_veldin_robot_damage_and_targeting(void *robot) {
    Moby *m = robot;
    VeldinRobotVars *vars;
    ColorFade *fade;
    HitMessage *hit;
    LevelPath *path;
    Moby *toad;
    Vec4 push;
    Hero *hero;
    s32 result;
    f32 damage;
    f32 yaw;
    f32 unused;
    f32 range;
    Knockback *knock;

    vars = (VeldinRobotVars *)m->pvars;
    if (m->state == ROBOT_STARTS) {
        return;
    }
    if (vars->info.taunter != 0) {
        vars->info.taunter = 0;
        vars->angry_timer = scale_ticks(random_int_between(180, 300));
    }
    FastDecTimer(&vars->angry_timer);
    fade = &vars->color_fade;
    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(m, hit, &vars->info, 0, &result, &damage, 0, HIT_AGAIN_STRONG_FIRE_MOVES);
    if (result != HIT_RESULT_NONE && m->state != ROBOT_DIES && damage != 0.0f) {
        vars->info.health -= damage;
        vars->knock.radius = 512;
        vars->knock.gravity = veldin_robot_knockback_gravity_gp * g_frame_time_sq;
        vars->knock.drag = veldin_robot_knockback_xy_speed_step_gp * g_frame_time_sq;
        vars->knock.speed = veldin1_robot_hit_knock_speed * g_frame_time;
        vars->knock.rise_speed = veldin1_robot_hit_knock_lift * g_frame_time;
        vars->knock.unk_3D = 0;
        vars->knock.flags = 9;
        vars->knock.end_speed = g_frame_time + g_frame_time;
        vars->knock.height = 0.5f;
        if (vars->info.health <= 0.0f) {
            vars->knock.flags = KNOCK_DEAD | 9;
            m->flags &= ~MOBY_IS_TARGET;
            push.q = hit->push.q;
            split_hit_push(&push, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
            InitKnockback(m, &vars->knock, yaw, ROBOT_ANIM_DIE, 1, 0);
            vars->knock.top_anim_time = 7.0f;
            vars->knock.land_anim_time = 16.0f;
            m->state = ROBOT_DIES;
            m->collision = 0;
            vars->color_fade.color[0] = 120;
            StartColorFade(m, fade);
            SetDeathBits(m, 0, -1);
        } else {
            knock = &vars->knock;
            vars->knock.speed = veldin1_robot_hit_knock_speed * g_frame_time * 0.35f;
            vars->knock.rise_speed = veldin1_robot_hit_knock_lift * g_frame_time * 0.5f;
            push.q = hit->push.q;
            split_hit_push(&push, &unused, &vars->knock.speed, &vars->knock.rise_speed);
            InitKnockback(m, knock, fast_atan2(hit->push.f[0], hit->push.f[1]), ROBOT_ANIM_HIT, 1, 0);
            vars->knock.land_anim_time = vars->knock.top_anim_time = -1.0f;
            m->state = ROBOT_WAS_HIT;
            vars->color_fade.color[0] = 250;
            vars->info.hurt_timer = scale_ticks(60);
            StartColorFade(m, fade);
        }
        release_beam_slot_by_id(m);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, fade);
    if (m->state == ROBOT_HIDES) {
        path = level_paths[vars->area_path];
        FindNearestEligibleMoby(64.0f, (char *)m, &vars->lock, 0, 0, path->points, path->count);
    } else if (m->state != ROBOT_FIRES) {
        range = veldin1_robot_target_range;
        if (vars->angry_timer != 0) {
            range = ROBOT_ANGRY_SIGHT;
        }
        if (FindNearestTargetMoby_v(m, range, &vars->lock) != LOCK_NONE &&
            range < vec_distance_xy(&m->pos, &vars->lock)) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        hero = &g_hero;
        vars->lock.moby = hero->moby;
        qcopy(&vars->lock, &hero->motion.pos);
    }
    if (vars->toad >= 0) {
        toad = (Moby *)((char *)moby_array_start + (vars->toad << 8));
        if (toad == 0 || toad->state == MOBY_FREE || toad->state == MOBY_DELETED) {
            vars->toad = -1;
        } else {
            range = vec_distance_xy(&m->pos, &toad->pos);
            if (range < vec_distance_xy(&m->pos, &vars->lock.moby->pos)) {
                vars->lock.moby = toad;
                qcopy(&vars->lock, &toad->pos);
                vars->lock.result = LOCK_DECOY;
            }
        }
    }
}

extern void draw_veldin_robot_effect_quad_r(void) __asm__("func_L00_002E3128");

/* The flame below the robot: each frame one spark in a random direction and three that stay, at point 1 of the model.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l00/gameplay_vendor_002e0988.c, FUN_L00_002e1aa8. */
void update_veldin_robot_effects(Moby *m) {
    VeldinRobotVars *vars;
    Particle *part;
    FlickerData *data;
    f32 *pos; /* KEPT: a float pointer, and .z of flame_pos through its x */
    f32 velocity[4];
    int i;
    int life;

    vars = (VeldinRobotVars *)m->pvars;
    pos = &vars->flame_pos.x;
    moby_point_position(m, 1, pos);
    (&vars->flame_pos.x)[2] -= 0.333f;
    random_spherical_offset(velocity, 0.005f, 0.03f);
    part = (Particle *)spawn_flicker_particle(pos, velocity, 127, m);
    if (part != 0) {
        part->size = random_float_between(6000.0f, 32000.0f);
    }
    for (i = 0; i < 3; i++) {
        part = (Particle *)spawn_flicker_particle(&vars->flame_pos.x, veldin1_zero_vec, 127, m);
        if (part != 0) {
            data = (FlickerData *)part->data;
            if (i == 2 && random_integer_below(8) == 0) {
                part->size = 180000.0f;
            } else {
                part->size = random_float_between(80000.0f, 120000.0f);
            }
            life = scale_ticks(2);
            part->timer = life;
            data->inv_life = 1.0f / IntToFloat((short)life);
            data->color = 0x7F7F7F;
            /* BUG: made for the vars of the Sentrybot. Here the rotation of the target is at 0xE0. As a place
               that is outside of the map, so the particle is gone at its first update. */
            data->mode = FLICKER_AT_PVARS_E0;
        }
    }
    add_late_draw_callback(draw_veldin_robot_effect_quad_r, m);
}
extern float l00_veldin_robot_effect_quad_template_corners[][4];

#define FLAME_GLOW_TEXTURE 11
#define FLAME_GLOW_SIZE 0.2f

/* Draws the glow of that flame: a square, 0.2 from the middle to the edge, that faces the camera. */
void draw_veldin_robot_effect_quad(Moby *m) {
    WorldQuad quad;
    /* The rows of its matrix: to the camera, to the side, up, and the place. draw_world_quad gets the first one and
       reads all four, so their order counts. */
    f32 forward[4] __attribute__((aligned(16)));
    f32 side[4] __attribute__((aligned(16)));
    f32 up[4] __attribute__((aligned(16)));
    f32 pos[4] __attribute__((aligned(16)));
    float (*template_corner)[4];
    float *corner;
    int i;

    qcopy(pos, &((VeldinRobotVars *)m->pvars)->flame_pos);
    pos[3] = 1.0f;
    FastVecSub(forward, level_camera_pos, pos);
    vec_scale_to_length(forward, forward, 1.0f);
    FastVecCross(side, forward, &g_hero.gravity_dir);
    vec_scale_to_length(side, side, -1.0f);
    FastVecCross(up, side, forward);
    quad.tex0 = GetEffectTex(FLAME_GLOW_TEXTURE);
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.color[3] = 0x80FFFFFF;
    quad.color[2] = 0x80FFFFFF;
    quad.color[1] = 0x80FFFFFF;
    quad.color[0] = 0x80FFFFFF;
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    template_corner = l00_veldin_robot_effect_quad_template_corners;
    corner = quad.corner[0];
    for (i = 3; i >= 0; i--) {
        FastVecScale(corner, template_corner, FLAME_GLOW_SIZE);
        template_corner++;
        corner += 4;
    }
    draw_world_quad(&quad, forward, 0);
}

/* ---- The beams of the robots */

#define BEAM_SLOT_COUNT 3

/* beam_slot_state. set_beam_origin_transform_and_endpoint (shared/follow_camera.c) goes from 1 to 2 and from 4 to 3. */
enum BeamSlotState {
    BEAM_IS_FREE = 0,
    BEAM_IS_TAKEN = 1, /* but it has no place yet */
    BEAM_IS_NEW = 2, /* its first frame */
    BEAM_IS_RENEWED = 3,
    BEAM_IS_DRAWN = 4 /* it must be renewed in the next frame */
};

extern int beam_slot_id[] MACRO_ADDR;
extern int beam_slot_state[] MACRO_ADDR;

/* Draws the beams of the robots. A robot that shoots renews its slot every frame; a slot that was not renewed since the
   last frame (state 4) is let go. The arrays are MACRO_ADDR (retail loads their addresses unsplit), as the NTSC decomp
   declares them. */
void beam_slot_controller_update(Moby *moby) {
    int i;
    int j;
    int beam_count;
    int state;

    switch (moby->state) {
        case MOBY_STARTS:
            for (j = 0; j < BEAM_SLOT_COUNT; j++) {
                beam_slot_state[j] = BEAM_IS_FREE;
                beam_slot_id[j] = 0;
            }
            moby->state = MOBY_RUNS;
            moby->update_dist = 255;
            break;
        case MOBY_RUNS:
            beam_count = 0;
            for (i = 0; i < BEAM_SLOT_COUNT; i++) {
                state = beam_slot_state[i];
                if (state == BEAM_IS_TAKEN) {
                    /* nothing to draw yet */
                } else if (state == BEAM_IS_DRAWN) {
                    release_beam_slot(i);
                } else if (state != BEAM_IS_FREE) {
                    beam_count++;
                    update_beam_slot(beam_slot_id[i], i);
                    beam_slot_state[i] = BEAM_IS_DRAWN;
                }
            }
            if (beam_count != 0) {
                add_late_draw_callback(draw_active_beam_slots, moby);
            }
            break;
    }
}

/* ---- Cutscenes */

extern Particle *spawn_drifting_glow_particle(void *, int, void *, int, float, float, float, float);
extern CutsceneState cutscene_state;


/* Effects of the Veldin cutscenes: sparks around the Infobot at the end of scene 2 and in scene 3, and a trail of fire
   and smoke behind an actor in scene 4, for a little more than a second. */
void phase_effect_controller_update(Moby *moby) {
    f32 pos[4];
    int infobot; /* which actor it is */
    int i, color, spin;
    Moby *actor;
    Particle *part;
    DriftingGlowData *data;

    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (level_game_mode == GAME_MODE_CUTSCENE) {
                if ((cutscene_state.scene == 2 && cutscene_state.frame >= scale_ticks(1560)) ||
                    (level_game_mode == GAME_MODE_CUTSCENE && cutscene_state.scene == 3)) {
                    infobot = -1;
                    if (cutscene_state.scene == 2) {
                        infobot = 3;
                    } else if (cutscene_state.scene == 3) {
                        infobot = 2;
                    }
                    spawn_infobot_glow(cutscene_state.mobys[infobot]);
                }
                if (level_game_mode == GAME_MODE_CUTSCENE) {
                    if (cutscene_state.scene == 4) {
                        actor = cutscene_state.mobys[3];
                        if (actor == 0) {
                            return;
                        }
                        if (cutscene_state.frame < scale_ticks(150)) {
                            return;
                        }
                        if (scale_ticks(220) < cutscene_state.frame) {
                            return;
                        }
                        moby_point_position(actor, 0, pos);
                        spawn_engine_flame(pos, pos, veldin1_zero_vec, 120000.0f, 50000.0f);
                        for (i = 0; i < 10; i++) {
                            color = (random_int_between(64, 128) << 24) | 0x787878;
                            spin = random_int_between(0, 4);
                            if (random_integer_below(2)) {
                                spin = -spin;
                            }
                            part = spawn_drifting_glow_particle(pos, spin, veldin1_zero_vec, color, 0.75f, 1.0f, 1.03f,
                                                                120000.0f);
                            if (part) {
                                part->blend = PART_BLENDS;
                                data = (DriftingGlowData *)part->data;
                                part->spin = random_int_between(0, 255);
                                part->timer = scale_ticks(60);
                                data->state = GLOW_FADES_OUT_FROM_MAX;
                                data->max_alpha = color >> 24;
                                data->max_timer = part->timer;
                            }
                        }
                    }
                }
            }
    }
}
