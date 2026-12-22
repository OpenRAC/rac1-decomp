/* The last objects of level 07 (Umbris): what rises when the Snagglebeast dies, a gate that swings, the ammo for the
   arena, the mushrooms, robot heads and shells that break, and the sparks and trails of the scenes. See
   docs/game/umbris.md. Starts at 0x0031BDB8 (was vendor_0031BDB8.c). */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "structs/checkpoint.h"
#include "structs/cutscene.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/moby.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/path.h"
#include "structs/records.h"
#include "structs/usage_stats.h"
#include "structs/vector.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/audio/sound.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/system/stub.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"

extern Hero g_hero;
extern int weapon_ammo_counts[];
extern s32 g_current_level_index MACRO_ADDR;
extern f32 g_frame_time MACRO_ADDR;
extern u8 saved_mission_state[];
extern u8 umbris_mission_state_at_load[];
extern s32 umbris_map_filter_unlocked_flags[];
extern Moby *umbris_mobys MACRO_ADDR;

/* Classes that enums/moby_class.h does not have. The names say what they do in the code. */
#define MUSHROOM_PIECE_CLASS MOBY_CLASS_MUSHROOM_PIECE_1652 /* and the two after it */
#define ROBOT_HEAD_PIECE_CLASS MOBY_CLASS_ROBOT_HEAD_PIECE_1678 /* and the two after it */
#define SEASHELL_PIECE_CLASS MOBY_CLASS_SEASHELL_PIECE_1688 /* and the two after it */

/* ---- What rises after the boss ---- */

/* Moby.state of the riser */
enum RiserState {
    RISER_STARTS = 0,
    RISER_IS_HOME = 1,
    RISER_GOES = 2,
    RISER_IS_AWAY = 3,
    RISER_RETURNS = 4,
    RISER_IS_OFF = 5 /* nothing found sets it */
};

/* Vars of the riser (MOBY_CLASS_UMBRIS_RISER), one in the level: it goes up by 9 when the Snagglebeast dies (data). It
   works as the sliding doors of shared/doors_and_bridges.c. */
typedef struct RiserVars {
    f32 home[3]; /* 0x00 */
    f32 way; /* 0x0C how far it is from the other end; only set from RISER_GOES on */
    s32 trigger; /* 0x10 the moby in umbris_mobys that it looks at, -1 none: the boss */
    s32 go_state; /* 0x14 Moby.state of that when it goes: SNAGGLEBEAST_DIES */
    s32 return_state; /* 0x18 and when it comes back: 0, which the boss never has again */
    f32 offset[3]; /* 0x1C to the other end, in its own directions */
    f32 go_speed; /* 0x28 per second */
    f32 return_speed; /* 0x2C */
    s32 move_sound; /* 0x30 of its own class, -1 none */
    s32 stop_sound; /* 0x34 */
    s32 indicator; /* 0x38 in umbris_map_filter_unlocked_flags: 1 while it is away; -1 none */
    s32 goes_when_done; /* 0x3C where it is when its mission was done before the level was loaded: 1 away, 0 home */
} RiserVars;

/* The riser: goes when its trigger is in go_state, is gone or never was, and returns when that is in return_state. It
   can turn round on the way.
   BUG: with mission 255 (none) it reads umbris_mission_state_at_load behind its end.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/0030cd20.c, FUN_L07_0031a9e8. */
void boss_riser_update(Moby *moby) {
    RiserVars *vars = (RiserVars *)moby->pvars;
    Moby *trigger;
    Vec4 way;
    Vec4 step;
    float whole_way;
    float left;
    int must_go;
    int must_stay;
    u8 mission;
    int is_done;

    if (moby->mission != MISSION_NONE &&
        saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE)
        vars->trigger = -1;
    mission = moby->mission;
    must_go = 0;
    /* KEPT: the number is loaded before the byte, which a local does. */
    is_done = MISSION_DONE;
    must_stay = 0;
    if (umbris_mission_state_at_load[mission] == is_done) {
        if (vars->goes_when_done != 0)
            must_go = 1;
        else
            must_stay = 1;
    }

    switch (moby->state) {
        case RISER_STARTS:
            qcopy(vars->home, &moby->pos);
            if (vars->indicator != -1)
                umbris_map_filter_unlocked_flags[vars->indicator] = 0;
            moby->state = RISER_IS_HOME;
            vars->way = 0;
            return;
        case RISER_IS_HOME:
            if (must_stay)
                return;
            if (!must_go && vars->trigger != -1 && (trigger = &umbris_mobys[vars->trigger]) != 0 &&
                trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED && trigger->state != vars->go_state)
                return;
            step.q = 0;
            step.f[0] = vars->offset[0];
            step.f[1] = vars->offset[1];
            step.f[2] = vars->offset[2];
            way.q = step.q;
            vars->way = FastVecLength(&way);
            if (vars->move_sound != -1)
                Moby_PlaySound(vars->move_sound, 0, (int)moby);
            moby->state = RISER_GOES;
            break;
        case RISER_GOES:
            if (must_stay || (!must_go && vars->trigger != -1 && (trigger = &umbris_mobys[vars->trigger]) != 0 &&
                              trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED &&
                              trigger->state == vars->return_state)) {
                if (vars->move_sound != -1)
                    Moby_PlaySound(vars->move_sound, 0, (int)moby);
                moby->state = RISER_RETURNS;
                break;
            }
            step.q = 0;
            step.f[0] = vars->offset[0];
            step.f[1] = vars->offset[1];
            step.f[2] = vars->offset[2];
            way.q = step.q;
            transform_vector_by_basis(&way, &way, &moby->rot_row0);
            vec_scale_to_length(&step, &way, vars->go_speed * g_frame_time);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            left = vars->way - vars->go_speed * g_frame_time;
            vars->way = left;
            if (!(left < 0.0f))
                return;
            FastVecAdd(&moby->pos, vars->home, &way);
            vars->way = 0;
            if (vars->indicator != -1)
                umbris_map_filter_unlocked_flags[vars->indicator] = 1;
            moby->state = RISER_IS_AWAY;
            /* BUG: it asks for stop_sound and plays move_sound. */
            if (vars->stop_sound != -1)
                Moby_PlaySound(vars->move_sound, 0, (int)moby);
            return;
        case RISER_IS_AWAY:
            if (!must_stay &&
                (must_go || vars->trigger == -1 || (trigger = &umbris_mobys[vars->trigger]) == 0 ||
                 trigger->state == MOBY_FREE || trigger->state == MOBY_DELETED || trigger->state != vars->return_state))
                return;
            vars->way = 0;
            if (vars->move_sound != -1)
                Moby_PlaySound(vars->move_sound, 0, (int)moby);
            moby->state = RISER_RETURNS;
            break;
        case RISER_RETURNS:
            if (!must_stay &&
                (must_go || vars->trigger == -1 || (trigger = &umbris_mobys[vars->trigger]) == 0 ||
                 trigger->state == MOBY_FREE || trigger->state == MOBY_DELETED || trigger->state == vars->go_state)) {
                if (vars->move_sound != -1)
                    Moby_PlaySound(vars->move_sound, 0, (int)moby);
                moby->state = RISER_GOES;
                break;
            }
            step.q = 0;
            step.f[0] = vars->offset[0];
            step.f[1] = vars->offset[1];
            step.f[2] = vars->offset[2];
            way.q = step.q;
            whole_way = FastVecLength(&way);
            vec_scale_to_length(&way, &way, -(vars->return_speed * g_frame_time));
            transform_vector_by_basis(&step, &way, &moby->rot_row0);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            left = vars->way + vars->return_speed * g_frame_time;
            vars->way = left;
            if (!(whole_way < left))
                return;
            qcopy(&moby->pos, vars->home);
            /* BUG: tests the other sound */
            if (vars->move_sound != -1)
                Moby_PlaySound(vars->stop_sound, 0, (int)moby);
            if (vars->indicator != -1)
                umbris_map_filter_unlocked_flags[vars->indicator] = 0;
            moby->state = RISER_IS_HOME;
            break;
        case RISER_IS_OFF:
            break;
    }
}

/* ---- Swinging gate ---- */

/* Moby.state of the gate */
enum SwingGateState {
    GATE_STARTS = 0,
    GATE_IS_HELD = 1, /* its rot.y is 0 */
    GATE_IS_STUCK = 2, /* nothing leaves it */
    GATE_SWINGS = 3,
    GATE_IS_PULLED = 4, /* back to 0 */
    GATE_IS_OFF = 5 /* nothing found sets it */
};

/* Vars of the gate (MOBY_CLASS_UMBRIS_SWING_GATE), one in the level */
typedef struct SwingGateVars {
    s32 trigger; /* 0x00 a moby in umbris_mobys, -1 none: the one with the scenes (data) */
    s32 fall_state; /* 0x04 Moby.state of that when it lets the gate go: SCENES_FIGHT_STARTS */
    s32 pull_state; /* 0x08 and when it pulls it back: 0, which that never has again */
    f32 gravity; /* 0x0C 4.2 */
    f32 damping; /* 0x10 part of the speed that is left after a frame, 0.85 */
    f32 pull_step; /* 0x14 each frame. BUG: 30 (data), most likely meant as degrees; the code takes it as radians */
    f32 speed; /* 0x18 of rot.y, per frame */
} SwingGateVars;

/* The round hatch above the arena: the hero stands on it, and it falls when the fight starts. It swings like a
   pendulum until it hangs down, at rot.y of 90 degrees. Without a trigger it falls at once.
   BUG: GATE_SWINGS looks at the trigger without a check for -1. */
void swing_gate_update_l07(Moby *moby) {
    SwingGateVars *vars = (SwingGateVars *)moby->pvars;
    Moby *trigger;
    float speed, angle;
    if (vars) {
        switch (moby->state) {
            case GATE_STARTS:
                moby->rot.y = 0;
                moby->state = GATE_IS_HELD;
                vars->speed = 0;
                break;
            case GATE_IS_HELD:
                if (vars->trigger != -1 && (trigger = umbris_mobys + vars->trigger) != 0 &&
                    trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED &&
                    trigger->state != vars->fall_state) {
                    return;
                }
                {
                    float dt = g_frame_time;
                    speed = vars->gravity * dt;
                }
                vars->speed = speed;
                moby->rot.y = speed;
                Moby_PlaySound(0, 0, (int)moby);
                moby->state = GATE_SWINGS;
                break;
            case GATE_SWINGS:
                vars->speed = FastAddRots(vars->speed, FastCos(moby->rot.y) * (vars->gravity * g_frame_time));
                moby->rot.y = FastAddRots(moby->rot.y, vars->speed);
                trigger = umbris_mobys + vars->trigger;
                vars->speed = vars->speed * vars->damping;
                if (trigger != 0 && trigger->state != MOBY_FREE && trigger->state != MOBY_DELETED) {
                    if (trigger->state != vars->pull_state) {
                        return;
                    }
                    moby->state = GATE_IS_PULLED;
                }
                break;
            case GATE_IS_PULLED:
                if (vars->trigger == -1 || (trigger = umbris_mobys + vars->trigger) == 0 ||
                    trigger->state == MOBY_FREE || trigger->state == MOBY_DELETED ||
                    trigger->state == vars->fall_state) {
                    Moby_PlaySound(0, 0, (int)moby);
                    /* BUG: most likely it should swing again; from this state it does not move any more. */
                    moby->state = GATE_IS_STUCK;
                } else {
                    angle = FastSubRots(moby->rot.y, vars->pull_step);
                    moby->rot.y = angle;
                    /* BUG: the angle is above 0 as long as the gate is not there yet. */
                    if (0.0f < angle) {
                        moby->rot.y = 0.0f;
                        vars->speed = 0.0f;
                        moby->state = GATE_IS_HELD;
                    }
                }
                break;
            case GATE_IS_STUCK:
            case GATE_IS_OFF:
                break;
        }
    }
}

/* ---- Ammo for the arena ---- */

/* Moby.state of the ammo spawner */
enum AmmoSpawnerState { AMMO_SPAWNER_STARTS = 0, AMMO_SPAWNER_WAITS = 1, AMMO_SPAWNER_IS_DONE = 2 };

/* Vars of the ammo spawner (MOBY_CLASS_EQUALIZER_AMMO_SPAWNER; the game's own text calls it "Equilizer Ammo Spawner"),
   one in the level */
typedef struct AmmoSpawnerVars {
    s32 cuboid; /* 0x00 it waits until the hero is in it */
    s32 path; /* 0x04 the ammo lies on it: goes round the arena (data) */
    f32 ratio_min; /* 0x08 percent: a weapon gets some when it is this full, */
    f32 ratio_max; /* 0x0C and less than this; 0 and 100 (data) */
    f32 fill_to; /* 0x10 percent of the most ammo: this much is what they should have, 100 (data) */
    f32 amount; /* 0x14 percent: how much they get, 25 (data) */
    s32 takes_more; /* 0x18 of `amount` and what is missing to fill_to: 0 the smaller, 1 the larger (data) */
    s32 pieces; /* 0x1C in so many pieces, 3 (data) */
    f32 path_length; /* 0x20 */
    s32 keep_away; /* 0x24 a moby that no ammo lies near to, -1 none: the boss (data) */
} AmmoSpawnerVars;

extern int truncate_float_to_s32(float);

extern int sample_path_v(void *, void *, int *, float *, float, int) __asm__("func_L00_0025E860");

/* The messages of the game's own debug builds */
extern char equalizer_ammo_spawner_missing_trigger_message[], ammo_spawner_deleted_fmt[], ammo_spawner_place_fmt[];
extern char equalizer_ammo_spawn_counts_format[], equalizer_ammo_batch_reduced_format[];
extern LevelPath *umbris_paths[];
extern VendorItemPrice umbris_item_prices[];
extern int umbris_ammo_items SDATA(umbris_arena_ammo_items); /* Bomb Glove, Blaster, Glove of Doom, and -1 */
extern Moby *umbris_mobys_r __asm__("D_L07_00160058") MACRO_ADDR;

/* The ammo spawner: once, when the hero comes in, it puts ammo for three weapons on a path round the arena, not within
   12 of the boss. Whoever has less than the full ammo gets what is missing, and at least a quarter of the most.
   Each weapon starts at a random distance along the path. The next piece lies that same distance farther than the last
   one, and between 2 and a tenth of the path more: sample_path goes on from the last place, and `distance` is not set
   back (most likely not meant). */
void equalizer_ammo_spawner_update(Moby *moby) {
    AmmoSpawnerVars *vars = (AmmoSpawnerVars *)moby->pvars;
    float pos[3];
    int point;
    int point_distance;
    int state;

    state = moby->state;
    if (state != AMMO_SPAWNER_WAITS) {
        int bad;
        int j;
        if (state >= AMMO_SPAWNER_IS_DONE) {
            return;
        }
        if (state != AMMO_SPAWNER_STARTS) {
            return;
        }
        bad = 0;
        if (vars->cuboid == -1) {
            STUB_printf(equalizer_ammo_spawner_missing_trigger_message);
            bad = 1;
        }
        if (vars->path == -1) {
            STUB_printf(equalizer_ammo_spawner_missing_trigger_message);
            bad = 1;
        }
        if (bad) {
            STUB_printf(ammo_spawner_deleted_fmt, *(s16 *)&moby->save_id);
            DeleteMoby(moby);
            return;
        }
        vars->path_length = 0.0f;
        for (j = 0; j < umbris_paths[vars->path]->count; j++) {
            int next = (j + 1) % umbris_paths[vars->path]->count;
            umbris_paths[vars->path]->points[j].w =
                fast_vec_dist(&umbris_paths[vars->path]->points[j], &umbris_paths[vars->path]->points[next]);
            vars->path_length = vars->path_length + umbris_paths[vars->path]->points[j].w;
        }
        moby->state = AMMO_SPAWNER_WAITS;
    } else {
        int found;
        int i, item, piece, amount, rest;
        float have, max, ratio, distance, wanted, share, spawned, missing, clear_distance, step;
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid) == 0) {
            return;
        }
        for (i = 0; (&umbris_ammo_items)[i] != -1; i++) {
            item = (&umbris_ammo_items)[i];
            have = IntToFloat(weapon_ammo_counts[item]);
            max = IntToFloat(umbris_item_prices[item].max_ammo);
            ratio = have / max;
            distance = random_float_between(0.0f, vars->path_length);
            if (vars->ratio_min / 100.0f <= ratio && ratio < vars->ratio_max / 100.0f) {
                LevelPath *path;
                int each;
                wanted = max * (vars->fill_to / 100.0f);
                share = max * (vars->amount / 100.0f);
                missing = wanted - have;
                spawned =
                    vars->takes_more == 0 ? (missing < share ? missing : share) : (share < missing ? missing : share);
                amount = truncate_float_to_s32(spawned + 0.5f);
                each = amount / vars->pieces;
                piece = amount;
                point_distance = 0;
                point = 0;
                path = umbris_paths[vars->path];
                if (each != 0) {
                    piece = each;
                }
                STUB_printf(equalizer_ammo_spawn_counts_format, amount, piece);
                if (amount > 0) {
                    clear_distance = 12.0f;
                    step = 10.0f;
                    do {
                        rest = amount - piece;
                        found = 0;
                        do {
                            sample_path_v(path, pos, &point, (float *)&point_distance, distance, 1);
                            if (vars->keep_away == -1) {
                                found = 1;
                            } else if (clear_distance <
                                       vec_distance_xy((float *)&umbris_mobys_r[vars->keep_away].pos, pos)) {
                                found = 1;
                            } else {
                                distance = distance + step;
                            }
                        } while (found == 0);
                        amount = rest;
                        STUB_printf(ammo_spawner_place_fmt, item, piece, float_to_double(pos[0]),
                                    float_to_double(pos[1]), float_to_double(pos[2]), float_to_double(distance));
                        spawn_ammo_pickup(pos, item, piece, 0);
                        distance = distance + random_float_between(vars->path_length / step, 2.0f);
                        if (rest < piece) {
                            piece = rest;
                            STUB_printf(equalizer_ammo_batch_reduced_format, rest);
                        }
                    } while (rest > 0);
                }
            }
        }
        moby->state = AMMO_SPAWNER_IS_DONE;
    }
}

/* ---- Sparks of the scenes ---- */

#define GAME_MODE_CUTSCENE 2

/* CutsceneState.scene; umbris_scene_progression_update in taxi_platform.c starts them. */
enum UmbrisScene { SCENE_ARRIVAL = 0, SCENE_BOSS = 1, SCENE_SECOND_BOSS = 2, SCENE_INFOBOT = 3, SCENE_LAST = 4 };

/* Its actors (CutsceneState.mobys) that these functions use; who they are is not known but for the Infobot */
enum UmbrisActor {
    ACTOR_INFOBOT = 2, /* in SCENE_INFOBOT and SCENE_LAST */
    ACTOR_TRAILS_1 = 3, /* in SCENE_BOSS */
    ACTOR_TRAILS_2 = 4, /* in SCENE_SECOND_BOSS */
    ACTOR_SPARKS_2 = 6, /* in SCENE_SECOND_BOSS */
    ACTOR_SPARKS_1 = 7
};

extern char *spawn_drifting_glow_particle(void *, int, void *, int, float, float, float, float);
extern int umbris_game_mode MACRO_ADDR;
extern CutsceneState umbris_cutscene_state;
extern float umbris_zero_vec[] MACRO_ADDR;

/* Moby.state of the two mobys for the scenes */
enum SceneEffectState { SCENE_EFFECT_STARTS = 0, SCENE_EFFECT_RUNS = 1 };

/* Sparks in the scenes (MOBY_CLASS_UMBRIS_SCENE_SPARKS): around the Infobot in the last two, and in the second scene of
   the boss a burst from the first four joints of an actor, one at frame 2698 and another at 2766. */
void cutscene_effects_update(Moby *moby) {
    int state = moby->state;
    int mode;
    int actor;
    int infobot_scene;
    int joint;
    int i;
    Moby *source;
    CutsceneState *scene;
    float pos[4];
    switch (state) {
        case SCENE_EFFECT_STARTS:
            moby->update_dist = 255;
            moby->state = SCENE_EFFECT_RUNS;
            break;
        case SCENE_EFFECT_RUNS:
            mode = umbris_game_mode;
            if (mode != GAME_MODE_CUTSCENE)
                return;
            scene = &umbris_cutscene_state;
            infobot_scene = scene->scene - SCENE_INFOBOT;
            if ((unsigned)infobot_scene < 2) {
                int infobot = (unsigned)infobot_scene > 1 ? 0 : ACTOR_INFOBOT;
                spawn_infobot_glow(scene->mobys[infobot]);
            }
            /* KEPT: the mode, which is 2 here, stands for SCENE_SECOND_BOSS. */
            if (scene->scene != mode)
                return;
            actor = ACTOR_SPARKS_1;
            if (scene->frame != scale_ticks(2698))
                actor = 0;
            if (scene->frame == scale_ticks(2766))
                actor = ACTOR_SPARKS_2;
            if (actor != 0) {
                source = scene->mobys[actor];
                for (joint = 0; joint < 4; joint++) {
                    moby_point_position(source, joint, pos);
                    for (i = 9; i >= 0; i--) {
                        float size = random_float_between(20000.0f, 200000.0f);
                        int color = (random_int_between(32, 128) << 24) | 0x7F7F7F;
                        int spin = random_int_between(0, 4);
                        Particle *part;
                        DriftingGlowData *data;
                        if (random_integer_below(2) != 0)
                            spin = -spin;
                        part = (Particle *)spawn_drifting_glow_particle(pos, spin, umbris_zero_vec, color, 0.6f, 1.0f,
                                                                        1.01f, size);
                        if (part != 0) {
                            data = (DriftingGlowData *)part->data;
                            part->timer = scale_ticks(random_int_between(60, 90));
                            data->state = GLOW_FADES_OUT_FROM_MAX;
                            data->max_alpha = color >> 24;
                            data->max_timer = *(u8 *)&part->timer;
                        }
                    }
                }
            }
            break;
    }
}

/* ---- Things that break ---- */

/* Moby.state of a mushroom, a robot head and a shell */
enum BreakableState { BREAKABLE_STARTS = 0, BREAKABLE_WAITS = 1, BREAKABLE_BREAKS = 2 };

/* A mushroom: any hit with damage breaks it. It leaves three pieces, some bolts and its stump. */
void mushroom_update(char *self) {
    int hit = 0;
    HitMessage *message = (HitMessage *)MobyGetHitMessage(self, HIT_FROM_MOBY, 0);
    Moby *stump;
    char *still;
    char *pos;
    char *rot;
    switch (((Moby *)self)->state) {
        case BREAKABLE_STARTS:
            ((Moby *)self)->state = BREAKABLE_WAITS;
            break;
        case BREAKABLE_WAITS:
            if (message != 0 && message->damage > 0.0f)
                hit = 1;
            if (hit)
                ((Moby *)self)->state = BREAKABLE_BREAKS;
            break;
        case BREAKABLE_BREAKS:
            Moby_PlaySound(0, 0, (int)self);
            still = umbris_zero_vec;
            spawn_proximity_gated_bolts(self);
            pos = (char *)&((Moby *)self)->pos;
            rot = (char *)&((Moby *)self)->rot;
            SpawnBreakFragment(self, MUSHROOM_PIECE_CLASS, pos, rot, 0, 0, 0.0f, still, still, still);
            SpawnBreakFragment(self, MUSHROOM_PIECE_CLASS + 1, pos, rot, 0, 0, 0.0f, still, still, still);
            SpawnBreakFragment(self, MUSHROOM_PIECE_CLASS + 2, pos, rot, 0, 0, 0.0f, still, still, still);
            stump = (Moby *)CreateMoby(MOBY_CLASS_MUSHROOM_STUMP);
            if (stump != 0) {
                stump->visible = 1;
                stump->draw_dist = 255;
                qcopy(&stump->pos, pos);
                qcopy(&stump->rot, rot);
                *(long *)&stump->light = *(long *)&((Moby *)self)->light;
                moby_build_matrix(stump);
            }
            DeleteMoby(self);
            break;
    }
}

/* A robot head: the same. What it leaves (MOBY_CLASS_ROBOT_HEAD_REST) has this function too, so a hit on that makes
   bolts and a new rest, again and again (assumed: if it can be hit at all). */
void robot_head_update(char *self) {
    int hit = 0;
    HitMessage *message = (HitMessage *)MobyGetHitMessage(self, HIT_FROM_MOBY, 0);
    switch (((Moby *)self)->state) {
        case BREAKABLE_STARTS:
            ((Moby *)self)->state = BREAKABLE_WAITS;
            break;
        case BREAKABLE_WAITS:
            if (message != 0 && message->damage > 0.0f) {
                hit = 1;
            }
            if (hit) {
                ((Moby *)self)->state = BREAKABLE_BREAKS;
            }
            break;
        case BREAKABLE_BREAKS: {
            Moby *rest;
            Moby_PlaySound(0, 0, (int)self);
            spawn_proximity_gated_bolts(self);
            SpawnBreakFragment(self, ROBOT_HEAD_PIECE_CLASS, &((Moby *)self)->pos, &((Moby *)self)->rot, 0, 0, 0.0f,
                               umbris_zero_vec, umbris_zero_vec, umbris_zero_vec);
            SpawnBreakFragment(self, ROBOT_HEAD_PIECE_CLASS + 1, &((Moby *)self)->pos, &((Moby *)self)->rot, 0, 0, 0.0f,
                               umbris_zero_vec, umbris_zero_vec, umbris_zero_vec);
            SpawnBreakFragment(self, ROBOT_HEAD_PIECE_CLASS + 2, &((Moby *)self)->pos, &((Moby *)self)->rot, 0, 0, 0.0f,
                               umbris_zero_vec, umbris_zero_vec, umbris_zero_vec);
            rest = (Moby *)CreateMoby(MOBY_CLASS_ROBOT_HEAD_REST);
            if (rest != 0) {
                rest->visible = 1;
                rest->draw_dist = 255;
                qcopy(&rest->pos, &((Moby *)self)->pos);
                qcopy(&rest->rot, &((Moby *)self)->rot);
                *(long *)&rest->light = *(long *)&((Moby *)self)->light;
                moby_build_matrix(rest);
            }
            DeleteMoby(self);
            break;
        }
    }
}

/* A shell: the same, but nothing stays. */
void seashell_update(unsigned char *self) {
    int hit = 0;
    float zero;
    char *still, *pos, *rot;
    HitMessage *message = (HitMessage *)MobyGetHitMessage(self, HIT_FROM_MOBY, 0);
    switch (((Moby *)self)->state) {
        case BREAKABLE_STARTS:
            ((Moby *)self)->state = BREAKABLE_WAITS;
            break;
        case BREAKABLE_WAITS:
            if (message != 0) {
                if (message->damage > 0.0f)
                    hit = 1;
            }
            if (hit)
                ((Moby *)self)->state = BREAKABLE_BREAKS;
            break;
        case BREAKABLE_BREAKS:
            Moby_PlaySound(0, 0, (int)self);
            zero = 0.0f;
            still = umbris_zero_vec;
            pos = (char *)&((Moby *)self)->pos;
            spawn_proximity_gated_bolts(self);
            rot = (char *)&((Moby *)self)->rot;
            SpawnBreakFragment(self, SEASHELL_PIECE_CLASS, pos, rot, 0, 0, zero, still, still, still);
            SpawnBreakFragment(self, SEASHELL_PIECE_CLASS + 1, pos, rot, 0, 0, zero, still, still, still);
            SpawnBreakFragment(self, SEASHELL_PIECE_CLASS + 2, pos, rot, 0, 0, zero, still, still, still);
            DeleteMoby(self);
            break;
    }
}

/* ---- Trails of the scenes ---- */

extern float scene_trail_velocity_length SDATA(scene_trail_velocity_length); /* 0.1 per frame */
/* The sizes of the orange and the white flames: 150000 and 0, so there are no white ones to see */
extern float umbris_scene_flame_orange_size SDATA(umbris_scene_flame_orange_size);
extern float umbris_scene_flame_white_size SDATA(umbris_scene_flame_white_size);

/* Engine flames in the two scenes of the boss (MOBY_CLASS_UMBRIS_SCENE_TRAILS): at three joints of an actor, away
   from three other joints: the engines of the round platform on which Qwark flies. */
void cutscene_joint_trails_update_l07(Moby *moby) {
    switch (moby->state) {
        case SCENE_EFFECT_STARTS:
            moby->update_dist = 255;
            moby->state = SCENE_EFFECT_RUNS;
            break;
        case SCENE_EFFECT_RUNS:
            if (umbris_game_mode == GAME_MODE_CUTSCENE) {
                CutsceneState *scene = &umbris_cutscene_state;
                int number = scene->scene;
                if (number == SCENE_BOSS || number == SCENE_SECOND_BOSS) {
                    float nozzle_0[4], nozzle_1[4], nozzle_2[4], back_0[4], back_1[4], back_2[4];
                    float velocity_0[4], velocity_1[4], velocity_2[4];
                    int actor = 0;
                    Moby *source;
                    if (number == SCENE_BOSS)
                        actor = ACTOR_TRAILS_1;
                    if (number == SCENE_SECOND_BOSS)
                        actor = ACTOR_TRAILS_2;
                    source = scene->mobys[actor];
                    moby_point_position(source, 0, nozzle_0);
                    moby_point_position(source, 3, back_0);
                    FastVecSub(velocity_0, nozzle_0, back_0);
                    vec_scale_to_length(velocity_0, velocity_0, scene_trail_velocity_length);
                    spawn_engine_flame(nozzle_0, nozzle_0, velocity_0, umbris_scene_flame_orange_size,
                                       umbris_scene_flame_white_size);
                    moby_point_position(source, 1, nozzle_1);
                    moby_point_position(source, 4, back_1);
                    FastVecSub(velocity_1, nozzle_1, back_1);
                    vec_scale_to_length(velocity_1, velocity_1, scene_trail_velocity_length);
                    spawn_engine_flame(nozzle_1, nozzle_1, velocity_1, umbris_scene_flame_orange_size,
                                       umbris_scene_flame_white_size);
                    moby_point_position(source, 2, nozzle_2);
                    moby_point_position(source, 5, back_2);
                    FastVecSub(velocity_2, nozzle_2, back_2);
                    vec_scale_to_length(velocity_2, velocity_2, scene_trail_velocity_length);
                    spawn_engine_flame(nozzle_2, nozzle_2, velocity_2, umbris_scene_flame_orange_size,
                                       umbris_scene_flame_white_size);
                }
            }
            break;
    }
}
