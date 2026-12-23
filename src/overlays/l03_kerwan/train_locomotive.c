/* Objects of level 3 (Kerwan), first part: the train to the Robo Shack and its carriages, the moving platforms, the
   ships and blimps in the air with their trails, and two enemies: the robot dogs, and the robots with a rocket gun
   that walk on paths. See docs/game/kerwan.md. Starts at 0x00293720 (was vendor_00293720.c).

   In this file, in order:
     Train: place_train
     Moving platforms: moving_platform_update
     Carriages of the train: train_carriage_update
     Ships and blimps: add_ship_offsets
     Robot dogs: is_robot_dog_coming_in
     Robots with a rocket gun: does_robot_let_dogs_go */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/radial_particle_burst.h"
#include "asm_functions/shared_levels.h"
#include "data/level_03.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/twin_names.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/helicopter_gunship_and_spawners.h"
#include "asm_functions/level_03.h"
#include "overlays/l03_kerwan/taxi_and_mine_layer.h"
#include "overlays/l03_kerwan/rotate_point_about_axis.h"
#include "callees.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/game_mode.h"
#include "enums/ground_type.h"
#include "enums/hero_state.h"
#include "pvars/camera_trigger.h"
#include "pvars/path_follower.h"
#include "pvars/train.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_anim.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
extern Hero g_hero;
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern Moby *kerwan_mobys MACRO_ADDR;
extern LevelCuboid *kerwan_cuboids MACRO_ADDR;
extern CameraSystem l03_camera;
extern char voice_pool[];
typedef int Quad __attribute__((mode(TI)));

/* A moby of the level by its number. KEPT: added up in bytes; as `kerwan_mobys[number]` the code differs. */
#define LEVEL_MOBY(number) ((Moby *)((char *)kerwan_mobys + ((number) << 8)))

/* Stops the sound of a voice if the moby still has it. */
#define STOP_VOICE(moby, voice)                                         \
    if ((voice) != -1) {                                                \
        VoicePoolRow *row = VOICE_ROW(voice);                           \
        if (row->owner == (Moby *)(moby) && row->state != VOICE_FREE) { \
            Sound_StopSlot(voice);                                      \
        }                                                               \
    }                                                                   \
    voice = -1;

/* ---- Train ---- */

/* The guide of the train (845) flies ahead of it along the path (follow_smooth_path). The engine is pulled towards the
   guide, and each carriage towards the one before it. They all point backwards: their yaw is that of the path plus
   half a turn. */

/* Vars of the engine. Only the first of the two in the level runs; the second has no numbers, and does nothing. */
typedef struct TrainVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s32 first_carriage; /* 0xA0 */
    s32 ride_path; /* 0xA4 where it goes with the hero: round and round */
    s32 station_path; /* 0xA8 its first two points say where it waits for them */
    s32 end_path; /* 0xAC the last piece, to the station at the other end */
    s32 again_volume; /* 0xB0 it goes back to the start when the hero comes here */
    s32 start_volume; /* 0xB4 it leaves when the hero comes here */
    s32 number; /* 0xB8 of this moby, for messages */
    f32 rear; /* 0xBC from its middle to where the first carriage hangs */
    f32 top_speed; /* 0xC0 */
    s32 guide; /* 0xC4 */
    f32 speed; /* 0xC8 per frame */
    f32 yaw_velocity; /* 0xCC */
    f32 pitch_velocity; /* 0xD0 */
    s32 stop_point; /* 0xD4 the point of end_path with a 1: here it brakes; -1 none */
    s32 end_scene; /* 0xD8 the moby (737) with the camera for the last piece */
    f32 guide_distance; /* 0xDC how far ahead the guide is */
    s32 enemies[8]; /* 0xE0 the robots on the train, -1 none */
    s32 start_scene; /* 0x100 the moby (737) with the camera for the start */
    s32 horn_timer; /* 0x104 */
    s32 voice; /* 0x108 of its engine */
    s32 air_timer; /* 0x10C frames that the hero is in the air */
} TrainVars;

/* Vars of a carriage */
typedef struct CarriageVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    MobyTargetInfo info; /* 0x60 */
    Vec4 old_pos; /* 0xA0 in the last frame */
    Vec4 old_rot; /* 0xB0 */
    s32 next; /* 0xC0 the next carriage, -1 for the last */
    f32 front; /* 0xC4 from its middle to where it hangs on the one before */
} CarriageVars;

/* What others see of the engine and of a carriage: the hero can hang from its edge, and it is no ground to walk on
   like the others. */
#define SET_TRAIN_INFO(vars)          \
    *(s32 *)&(vars)->info.health = 0; \
    (vars)->info.max_health = 0;      \
    (vars)->info.weight = 4;          \
    (vars)->info.flags = MOBY_INFO_LEDGE | 4 | MOBY_INFO_NO_WALK_GROUND;

extern float train_coupling_length SDATA(train_coupling_length);

/* Puts the whole train in place at once: the guide at `guide_pos`, and behind it the engine and the carriages in a
   straight line, for a train that goes towards `heading`. */
void place_train(Moby *moby, float *guide_pos, float heading) {
    float start[4];
    float offset[4]; /* in the loop: where the next carriage hangs */
    float moved[4];
    float old_pos[4];
    float old_rot[4];
    float hitch[4];
    float to_middle[4];
    TrainVars *vars;
    Moby *guide;
    int next;
    *(Quad *)start = *(Quad *)guide_pos;
    vars = (TrainVars *)moby->pvars;
    guide = LEVEL_MOBY(vars->guide);
    next = vars->first_carriage;
    *(Quad *)old_pos = *(Quad *)&moby->pos;
    *(Quad *)old_rot = *(Quad *)&moby->rot;
    qcopy(&guide->pos, start);
    offset[0] = FastCos(heading) * -vars->guide_distance;
    offset[1] = FastSin(heading) * -vars->guide_distance;
    offset[2] = 0.0f;
    FastVecAdd(&moby->pos, start, offset);
    moby->rot.z = FastAddRots(heading, DEG(180));
    moby->rot.y = 0.0f;
    FastVecSub(moved, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, moved, old_rot, &moby->rot);
    *(int *)&vars->yaw_velocity = 0;
    *(int *)&vars->pitch_velocity = 0;
    offset[0] = FastCos(heading) * -vars->rear;
    offset[1] = FastSin(heading) * -vars->rear;
    offset[2] = 0.0f;
    FastVecAdd(offset, offset, &moby->pos);
    while (next != -1) {
        Moby *carriage = LEVEL_MOBY(next);
        CarriageVars *carriage_vars = (CarriageVars *)carriage->pvars;
        qcopy(&carriage_vars->old_pos, &carriage->pos);
        qcopy(&carriage_vars->old_rot, &carriage->rot);
        hitch[0] = FastCos(heading) * -train_coupling_length;
        hitch[1] = FastSin(heading) * -train_coupling_length;
        hitch[2] = 0.0f;
        FastVecAdd(hitch, hitch, offset);
        to_middle[0] = FastCos(heading) * -carriage_vars->front;
        to_middle[1] = FastSin(heading) * -carriage_vars->front;
        to_middle[2] = 0.0f;
        FastVecAdd(&carriage->pos, to_middle, hitch);
        carriage->pos.z = moby->pos.z;
        carriage->rot.z = FastAddRots(fast_atan2(hitch[0] - carriage->pos.x, hitch[1] - carriage->pos.y), 0.0f);
        carriage->rot.y = 0.0f;
        MobyAnimAdvance(carriage);
        moby_build_matrix(carriage);
        carriage->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
        moby_point_position(carriage, 1, offset);
        FastVecSub(moved, &carriage->pos, &carriage_vars->old_pos);
        get_moby_ride_from_poses(&carriage_vars->ride, moved, &carriage_vars->old_rot, &carriage->rot);
        qcopy(&carriage_vars->old_pos, &carriage->pos);
        qcopy(&carriage_vars->old_rot, &carriage->rot);
        next = carriage_vars->next;
    }
    guide->state = PATH_FOLLOWER_STARTS;
    guide->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
}

extern char l03_train_engine_no_cars_warning_format[];

/* Turning of the engine towards the guide: up to speed * 60 / top_speed, so slower when the train is slow. */
#define TRAIN_TURNS(velocity, angle, goal)                                                        \
    {                                                                                             \
        float rate = vars->speed * 60.0f / vars->top_speed;                                       \
        angle = SpringTurn(angle, goal, &(velocity), rate * 0.25f * DEG_TO_RAD * g_frame_time_sq, \
                           rate * 0.5f * DEG_TO_RAD * g_frame_time_sq, rate * g_frame_time);      \
    }

/* A frame of the train while it moves: the guide goes on along its path, so fast that it stays guide_distance ahead;
   the engine turns to it and goes on by its speed; and each carriage is pulled along by what is in front of it. */
void update_metropolis_train_motion(Moby *moby) {
    Moby *m = moby;
    TrainVars *vars;
    Moby *guide;
    PathFollowerVars *guide_vars;
    float old_pos[4];
    float old_rot[4];
    float moved[4];
    float before[4]; /* where the next carriage hangs */
    float hitch[4];
    float pull[4];
    float front[4];
    int number;
    Moby *carriage;
    CarriageVars *carriage_vars;
    float goal;
    float distance;
    float length;
    float too_near;

    vars = (TrainVars *)m->pvars;
    guide = LEVEL_MOBY(vars->guide);
    guide_vars = (PathFollowerVars *)guide->pvars;

    m->lod_dist = 255;
    qcopy(old_pos, &m->pos);
    qcopy(old_rot, &m->rot);
    if (vars->first_carriage != -1) {
        number = vars->first_carriage;
        distance = vec_distance_xy(&m->pos, &guide->pos);
        too_near = vars->guide_distance - distance;
        guide_vars->speed = too_near;
        if (too_near < 0.0f) {
            guide_vars->speed = 0.0f;
        }
        follow_smooth_path(guide);
        BuildSphericalOffset(moved, vars->speed, FastAddRots(m->rot.z, DEG(180)), m->rot.y);
        vec_scale_to_length(moved, moved, vars->speed);
        FastVecAdd(&m->pos, &m->pos, moved);
        goal = FastAddRots(fast_atan2(guide->pos.x - m->pos.x, guide->pos.y - m->pos.y), DEG(180));
        TRAIN_TURNS(vars->yaw_velocity, m->rot.z, goal)
        distance = vec_distance_xy(&m->pos, &guide->pos);
        goal = fast_atan2(distance, guide->pos.z - m->pos.z);
        TRAIN_TURNS(vars->pitch_velocity, m->rot.y, goal)
        moby_point_position(m, 0, before);

        do {
            carriage = LEVEL_MOBY(number);
            carriage->lod_dist = 255;
            carriage_vars = (CarriageVars *)carriage->pvars;
            moby_point_position(carriage, 0, front);
            FastVecSub(hitch, front, before);
            vec_set_length_xy(hitch, hitch, train_coupling_length);
            FastVecAdd(hitch, hitch, before);
            hitch[2] = before[2];
            FastVecSub(pull, hitch, &carriage->pos);
            length = FastVecLength(pull);
            vec_scale_to_length(pull, pull, length - carriage_vars->front);
            FastVecAdd(&carriage->pos, pull, &carriage->pos);
            carriage->rot.z = FastAddRots(fast_atan2(hitch[0] - carriage->pos.x, hitch[1] - carriage->pos.y), 0.0f);
            distance = vec_distance_xy(&carriage->pos, before);
            carriage->rot.y = -fast_atan2(distance, before[2] - carriage->pos.z);
            MobyAnimAdvance(carriage);
            moby_build_matrix(carriage);
            carriage->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
            moby_point_position(carriage, 1, before);
            FastVecSub(moved, &carriage->pos, &carriage_vars->old_pos);
            get_moby_ride_from_poses(&carriage_vars->ride, moved, &carriage_vars->old_rot, &carriage->rot);
            qcopy(&carriage_vars->old_pos, &carriage->pos);
            qcopy(&carriage_vars->old_rot, &carriage->rot);
            number = carriage_vars->next;
        } while (number != -1);

        FastVecSub(moved, &m->pos, old_pos);
        get_moby_ride_from_poses(&vars->ride, moved, old_rot, &m->rot);
    } else {
        STUB_printf(l03_train_engine_no_cars_warning_format, vars->number);
        DeleteMoby(moby);
        return;
    }
    guide->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
}

/* A frame of the train while it stands: only says to what stands on it how it moved, which is not at all.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/00292578.c, FUN_L03_00292d10. */
void update_metropolis_train_idle_motion(struct Moby *moby) {
    float old_pos[4];
    float old_rot[4];
    float moved[4];
    TrainVars *vars;
    Moby *carriage;
    CarriageVars *carriage_vars;
    char *pos;
    char *rot;
    int first;
    int number;
    float *engine_moved;
    char *ride;

    vars = (TrainVars *)moby->pvars;
    moby->lod_dist = 64;
    pos = (char *)&moby->pos;
    qcopy(old_pos, pos);
    rot = (char *)&moby->rot;
    qcopy(old_rot, rot);
    first = vars->first_carriage;
    if (first != -1) {
        number = first;
        engine_moved = moved;
        ride = (char *)&vars->ride;
        do {
            carriage = LEVEL_MOBY(number);
            carriage_vars = (CarriageVars *)carriage->pvars;
            carriage->lod_dist = 64;
            FastVecSub(moved, &carriage->pos, &carriage_vars->old_pos);
            get_moby_ride_from_poses(&carriage_vars->ride, moved, &carriage_vars->old_rot, &carriage->rot);
            qcopy(&carriage_vars->old_pos, &carriage->pos);
            qcopy(&carriage_vars->old_rot, &carriage->rot);
            number = carriage_vars->next;
        } while (number != -1);
        FastVecSub(engine_moved, &moby->pos, old_pos);
        get_moby_ride_from_poses(ride, engine_moved, old_rot, &moby->rot);
    } else {
        STUB_printf(l03_train_engine_no_cars_warning_format, vars->number);
        DeleteMoby(moby);
        return;
    }
    LEVEL_MOBY(vars->guide)->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
}

/* What the train uses of the vars of its two camera mobys (camera_scene_trigger_update in src/overlays/shared/
   gold_bolts_and_teleporters.c). Moby.command of them: 1 starts it, 0 ends it, and it is 0 when it is over. */
typedef struct SceneCameraVars {
    u8 pad_00[16];
    f32 rot[4]; /* 0x10 of the camera */
    s32 volume; /* 0x20 */
    s32 place; /* 0x24 */
    s32 place_cuboid; /* 0x28 */
    s32 frames; /* 0x2C */
} SceneCameraVars;

extern int kerwan_train_in_motion MACRO_ADDR; /* the helicopters read it */
extern char train_missing_master_warning_format[];
extern char train_end_path_missing_stop_node_warning[];

#define RIDE_PATH kerwan_paths[vars->ride_path]
#define STATION_PATH kerwan_paths[vars->station_path]
#define END_PATH kerwan_paths[vars->end_path]
/* The way a path starts. */
#define PATH_YAW(path) fast_atan2((path)->points[1].x - (path)->points[0].x, (path)->points[1].y - (path)->points[0].y)

/* Turns the camera of a scene to the hero, from where the camera is now. */
#define CAMERA_LOOKS_AT_HERO(scene)                                                                             \
    (scene)->rot[2] =                                                                                           \
        fast_atan2(g_hero.motion.pos.f[0] - l03_camera.pos.f[0], g_hero.motion.pos.f[1] - l03_camera.pos.f[1]); \
    (scene)->rot[1] = -fast_atan2(vec_distance_xy(&l03_camera.pos, &g_hero.motion.pos),                         \
                                  g_hero.motion.pos.f[2] - l03_camera.pos.f[2]);

/* The sound of the engine, and its horn every 400 to 900 ticks. */
#define TRAIN_SOUNDS()                                                             \
    if (voice_is_playing(moby, vars->voice) == 0) {                                \
        vars->voice = Moby_PlaySound(1, 4, moby);                                  \
    }                                                                              \
    if (fast_dec_timer(&vars->horn_timer) != 0) {                                  \
        Moby_PlaySound(0, 0, moby);                                                \
        vars->horn_timer = random_int_between(scale_ticks(900), scale_ticks(400)); \
    }

/* Train engine: waits at the station until the hero gets on, and goes round its path with them. When they have come
   to the engine it is put on the last piece of the way, and stops at its end. A hero who comes back to
   the start later finds it there again. */
void metropolis_train_locomotive_update(Moby *moby) {
    float pos[4];
    int point;
    float part;
    TrainVars *vars = (TrainVars *)moby->pvars;
    Moby *guide;
    PathFollowerVars *guide_vars;
    SceneCameraVars *scene;

    vars->number = *(unsigned short *)&moby->pose_key;
    if (vars->ride_path == -1) {
        SET_TRAIN_INFO(vars)
        return;
    }
    if (vars->guide == -1) {
        STUB_printf(train_missing_master_warning_format, vars->number);
        DeleteMoby(moby);
    }
    guide = &kerwan_mobys[vars->guide];
    guide_vars = (PathFollowerVars *)guide->pvars;
    kerwan_train_in_motion = 0;
    switch (moby->command) {
        case TRAIN_SETS_UP:
            SET_TRAIN_INFO(vars)
            moby_point_position(moby, 0, pos);
            vars->rear = vec_distance_xy(pos, &moby->pos);
            vars->guide_distance = 20.0f;
            vars->top_speed = vars->top_speed * g_frame_time;
            vars->speed = vars->top_speed;
            if (vars->end_path != -1) {
                LevelPath *path = END_PATH;
                int i;
                vars->stop_point = -1;
                for (i = 0; i < path->count; i++) {
                    if (path->points[i].w == 1.0f) {
                        vars->stop_point = i;
                        break;
                    }
                }
            }
            moby->command = TRAIN_GETS_READY;
            vars->ride.flags = MOBY_RIDE_LEDGE | MOBY_RIDE_KEEP_SPEED;
            guide->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
            break;
        case TRAIN_GETS_READY:
            *(Quad *)pos = *(Quad *)&RIDE_PATH->points[0];
            place_train(moby, pos, 0.0f);
            guide_vars->walk.path_number = vars->ride_path;
            guide_vars->speed = vars->top_speed;
            follow_smooth_path(guide);
            moby->command = TRAIN_GOES_TO_STATION;
            break;
        case TRAIN_GOES_TO_STATION:
            *(Quad *)pos = *(Quad *)&STATION_PATH->points[0];
            place_train(moby, pos, PATH_YAW(STATION_PATH));
            moby->command = TRAIN_WAITS;
            guide_vars->walk.path_number = vars->ride_path;
            guide_vars->walk.path = kerwan_paths[guide_vars->walk.path_number];
            guide_vars->walk.point = 1;
            vars->speed = 0.0f;
            break;
        case TRAIN_WAITS:
            update_metropolis_train_idle_motion(moby);
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->start_volume) != 0) {
                if (vars->start_scene == -1) {
                    return;
                }
                if (g_hero.state.control_mode == HERO_MODE_IDLE || g_hero.state.control_mode == HERO_MODE_RUN ||
                    g_hero.state.control_mode == HERO_MODE_NO_CONTROL ||
                    g_hero.state.control_mode == HERO_MODE_CROUCH) {
                    moby->command = TRAIN_RIDES;
                    kerwan_train_in_motion = 1;
                    request_music_track(4, 7);
                    set_moby_map_point_state(moby, 1);
                    kerwan_mobys[vars->start_scene].command = CAMERA_TRIGGER_STARTS;
                    scene = (SceneCameraVars *)kerwan_mobys[vars->start_scene].pvars;
                    CAMERA_LOOKS_AT_HERO(scene)
                    scene->frames = scale_ticks(860);
                    vars->horn_timer = scale_ticks(30);
                    vars->voice = -1;
                }
            }
            break;
        case TRAIN_RIDES:
            /* It needs five seconds to its top speed. */
            vars->speed = vars->speed + vars->top_speed / 5.0f * g_frame_time;
            if (vars->top_speed < vars->speed) {
                vars->speed = vars->top_speed;
            }
            kerwan_train_in_motion = 1;
            update_metropolis_train_motion(moby);
            TRAIN_SOUNDS()
            /* The hero fell off: for a second in the air, and more than 10 below the path. */
            if (g_hero.air_frames.s != 0 && g_hero.state.control_mode != HERO_MODE_LEDGE) {
                find_nearest_path_point(guide_vars->walk.path, &g_hero.motion.pos, pos, &point, &part, 0, 999.0f, 5.0f,
                                        0.0f);
                vars->air_timer++;
                if (scale_ticks(60) < vars->air_timer && g_hero.motion.pos.f[2] < pos[2] - 10.0f) {
                    STOP_VOICE(moby, vars->voice)
                    FadeToBlack(scale_ticks(16));
                    g_hero.fall_fade_pending = 1;
                    break;
                }
            } else {
                vars->air_timer = 0;
            }
            if (kerwan_mobys[vars->start_scene].command != CAMERA_TRIGGER_OFF) {
                scene = (SceneCameraVars *)kerwan_mobys[vars->start_scene].pvars;
                CAMERA_LOOKS_AT_HERO(scene)
            }
            if (g_hero.ground_moby != 0) {
                if (g_hero.ground_moby->oclass == MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE ||
                    g_hero.ground_moby->oclass == MOBY_CLASS_METROPOLIS_TRAIN_CARRIAGE) {
                    set_moby_map_point_state(g_hero.ground_moby, 3);
                }
            }
            if (is_hero_on_moby(moby) != 0) {
                int i;
                SceneCameraVars *end;
                if (vars->end_path == -1) {
                    return;
                }
                if (vars->end_scene == -1) {
                    return;
                }
                if (kerwan_mobys[vars->start_scene].command != CAMERA_TRIGGER_OFF) {
                    return;
                }
                /* BUG (assumed): the loop ends with the first robot that is left on the train, so the others stay. */
                for (i = 0; i < 8; i++) {
                    Moby *enemy = &kerwan_mobys[vars->enemies[i]];
                    if (vars->enemies[i] != -1 && enemy != 0 && enemy->state != MOBY_FREE &&
                        enemy->state != MOBY_DELETED) {
                        if (is_rocket_robot_hidden(enemy) == 0) {
                            hide_rocket_robot(enemy);
                            break;
                        }
                    }
                }
                if (vars->stop_point == -1) {
                    STUB_printf(train_end_path_missing_stop_node_warning);
                    return;
                }
                /* The camera stands behind the start of the last piece, and looks along it. */
                kerwan_mobys[vars->end_scene].command = CAMERA_TRIGGER_STARTS;
                end = (SceneCameraVars *)kerwan_mobys[vars->end_scene].pvars;
                end->rot[2] = fast_atan2(END_PATH->points[0].x - l03_camera.pos.f[0],
                                         END_PATH->points[0].y - l03_camera.pos.f[1]);
                end->rot[1] = -fast_atan2(vec_distance_xy(&l03_camera.pos, &END_PATH->points[0]),
                                          END_PATH->points[0].z - l03_camera.pos.f[2]);
                kerwan_cuboids[end->place_cuboid].pos.f[0] =
                    FastCos(PATH_YAW(END_PATH)) * -(vars->guide_distance + 4.0f);
                kerwan_cuboids[end->place_cuboid].pos.f[1] =
                    FastSin(PATH_YAW(END_PATH)) * -(vars->guide_distance + 4.0f);
                kerwan_cuboids[end->place_cuboid].pos.f[2] = 0.0f;
                FastVecAdd(&kerwan_cuboids[end->place_cuboid].pos, &kerwan_cuboids[end->place_cuboid].pos,
                           &END_PATH->points[0]);
                kerwan_cuboids[end->place_cuboid].pos.f[2] = kerwan_cuboids[end->place_cuboid].pos.f[2] + 2.7f;
                clear_vector(&kerwan_cuboids[end->place_cuboid].rot);
                kerwan_cuboids[end->place_cuboid].rot.f[2] = PATH_YAW(END_PATH);
                end->frames = scale_ticks(10000);
                *(Quad *)pos = *(Quad *)&END_PATH->points[0];
                place_train(moby, pos, PATH_YAW(END_PATH));
                guide_vars->walk.path_number = vars->end_path;
                guide_vars->walk.point = 1;
                guide_vars->progress = 1.0f;
                /* BUG (assumed): the top speed is doubled, but nothing raises vars->speed after this. So the train does
                   not go faster; it only brakes twice as hard and turns half as fast. */
                vars->top_speed = vars->top_speed * 2.0f;
                guide_vars->speed = vars->top_speed;
                follow_smooth_path(guide);
                moby->command = TRAIN_ARRIVES;
                request_music_track(0, 8);
                return;
            }
            break;
        case TRAIN_ARRIVES:
            scene = (SceneCameraVars *)kerwan_mobys[vars->end_scene].pvars;
            update_metropolis_train_motion(moby);
            kerwan_train_in_motion = 1;
            TRAIN_SOUNDS()
            if (guide_vars->walk.point >= vars->stop_point) {
                float stands;
                vars->guide_distance = 0.0f;
                stands = vars->guide_distance;
                vars->speed = vars->speed - vars->top_speed / 1.9f * g_frame_time;
                if (vars->speed < stands) {
                    vars->speed = stands;
                }
                if (vars->speed == stands) {
                    kerwan_mobys[vars->end_scene].command = CAMERA_TRIGGER_OFF;
                    moby->command = TRAIN_HAS_ARRIVED;
                    vars->top_speed = vars->top_speed * 0.5f;
                    STOP_VOICE(moby, vars->voice)
                }
            }
            CAMERA_LOOKS_AT_HERO(scene)
            break;
        case TRAIN_HAS_ARRIVED:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->again_volume) != 0) {
                int i;
                /* BUG: the robots have no states 16 and 17, so this does nothing. */
                for (i = 0; i < 8; i++) {
                    Moby *enemy = &kerwan_mobys[vars->enemies[i]];
                    if (vars->enemies[i] != -1 && enemy != 0 && enemy->state != MOBY_FREE &&
                        enemy->state != MOBY_DELETED && enemy->oclass == MOBY_CLASS_ROCKET_ROBOT &&
                        enemy->state == 16) {
                        enemy->state = 17;
                    }
                }
                vars->speed = vars->top_speed;
                vars->guide_distance = 20.0f;
                moby->command = TRAIN_GETS_READY;
            } else {
                update_metropolis_train_idle_motion(moby);
            }
            break;
        case TRAIN_STANDS:
            break;
    }
}

/* ---- Moving platforms ---- */

/* Vars of a platform. The level gives the path, the times and the way it starts. */
typedef struct PlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    Vec4 step; /* 0xA0 */
    PathWalk walk; /* 0xB0 state: 1 to the last point, -1 to the first */
    u8 pad_D0[16];
    s32 path_number; /* 0xE0 */
    f32 speed; /* 0xE4 per frame, only for PLATFORM_FOLLOWS */
    s32 timer; /* 0xE8 */
    f32 top_speed; /* 0xEC per second, the same */
    s32 wait; /* 0xF0 ticks at each end */
    f32 brake_distance; /* 0xF4 */
    s32 starts_back; /* 0xF8 1: its first ride goes to the first point */
    f32 scale; /* 0xFC */
    s32 start_timer; /* 0x100 */
    s32 voice; /* 0x104 */
    s32 stops_at_points; /* 0x108 at every one, only for PLATFORM_FOLLOWS */
    s32 frames; /* 0x10C of this ride */
    f32 length; /* 0x110 of the way */
    f32 acceleration; /* 0x114 */
} PlatformVars;

enum PlatformState {
    PLATFORM_STARTS = 0,
    PLATFORM_MOVES = 1,
    PLATFORM_WAITS = 2,
    PLATFORM_FOLLOWS = 3, /* from point to point; nothing sets it but the next one */
    PLATFORM_STANDS = 4
};

#define PLATFORM_RIDE_TICKS 240

/* A platform that goes to and fro between the first and the last point of its path in four seconds: half of the time
   faster and faster, then slower and slower. PLATFORM_FOLLOWS would go along every point, but no platform does.
   KEPT: there the next index and the end index read the count of the path from memory (no local for it): the ternary
   then stays a branch through global CSE, which is what lets the compiler share n * 16 with the later blocks. */
void moving_platform_update(Moby *moby) {
    PlatformVars *vars = (PlatformVars *)moby->pvars;
    float moved[4];
    float old_rot[4];
    float way[4];
    float pos[4];

    FastVecScale(moved, &moby->pos, -1.0f);
    qcopy(old_rot, &moby->rot);
    empty_function(moby);
    switch (moby->state) {
        case PLATFORM_STARTS: {
            PathWalk *walk = &vars->walk;
            char *start;
            int direction;
            vars->walk.path = kerwan_paths[vars->path_number];
            if (vars->starts_back != 0) {
                walk->state = -1;
            } else {
                walk->state = 1;
            }
            /* It is put where its first ride will end, and jumps to the other end when that starts. */
            start = (char *)vars->walk.path->points;
            direction = walk->state;
            if (direction >= 0) {
                start += (walk->path->count - 1) * sizeof(Vec4A);
            }
            qcopy(&moby->pos, start);
            walk->point = direction < 0 ? 0 : walk->path->count - 1;
            moby->scale = moby->pclass->scale * vars->scale;
            vars->voice = -1;
            if (fast_dec_timer(&vars->start_timer) == 0) {
                break;
            }
            vars->length = fast_vec_dist(walk->path->points, &walk->path->points[walk->path->count - 1]);
            {
                int ticks = scale_ticks(PLATFORM_RIDE_TICKS);
                float squared = IntToFloat(ticks * scale_ticks(PLATFORM_RIDE_TICKS));
                vars->frames = 0;
                vars->acceleration = vars->length * 4.0f / squared;
            }
            moby->state = PLATFORM_MOVES;
            break;
        }
        case PLATFORM_MOVES: {
            PathWalk *walk = &vars->walk;
            float acceleration = vars->acceleration;
            float done = 0.0f;
            int frames;
            short oclass = moby->oclass;
            if (oclass == MOBY_CLASS_MOVING_PLATFORM_MEDIUM || oclass == MOBY_CLASS_MOVING_PLATFORM_SMALL) {
                if (voice_is_playing(moby, vars->voice) == 0) {
                    vars->voice = Sound_PlayClassSound(0, 4, moby, MOBY_CLASS_MOVING_PLATFORM_MEDIUM);
                }
            }
            frames = ++vars->frames;
            /* The second half is the first one from the other end. */
            if (scale_ticks(PLATFORM_RIDE_TICKS) / 2 < vars->frames) {
                acceleration = -acceleration;
                frames = scale_ticks(PLATFORM_RIDE_TICKS) - vars->frames;
                done = vars->length;
            }
            done = done + acceleration * 0.5f * IntToFloat(frames * frames);
            if (walk->state < 0) {
                done = vars->length - done;
            }
            FastVecSub(pos, &walk->path->points[walk->path->count - 1], walk->path->points);
            *(Quad *)way = *(Quad *)pos;
            vec_scale_to_length(way, way, done);
            FastVecAdd(pos, walk->path->points, way);
            *(Quad *)&moby->pos = *(Quad *)pos;
            if (vars->frames < scale_ticks(PLATFORM_RIDE_TICKS)) {
                break;
            }
            walk->state *= -1;
            STOP_VOICE(moby, vars->voice)
            moby->state = PLATFORM_WAITS;
            vars->timer = scale_ticks(vars->wait);
            break;
        }
        case PLATFORM_WAITS:
            if (fast_dec_timer(&vars->timer) == 0) {
                break;
            }
            vars->frames = 0;
            moby->state = PLATFORM_MOVES;
            break;
        case PLATFORM_FOLLOWS: {
            PathWalk *walk = &vars->walk;
            char *at = (char *)&moby->pos;
            int next = (vars->walk.point + walk->path->count + walk->state) % walk->path->count;
            int end = walk->state < 0 ? 0 : walk->path->count - 1;
            Vec4A *stop;
            FastVecSub(&vars->step, &walk->path->points[next], at);
            stop = walk->path->points;
            if (vars->stops_at_points != 0) {
                stop += next;
            } else {
                stop += end;
            }
            if (fast_vec_dist(at, stop) < vars->brake_distance) {
                ApproachValue(&vars->speed, g_frame_time * 0.5f,
                              vars->top_speed * vars->top_speed / vars->brake_distance * g_frame_time_sq * 0.5f);
            } else {
                ApproachValue(&vars->speed, vars->top_speed * g_frame_time,
                              vars->top_speed * vars->top_speed / vars->brake_distance * g_frame_time_sq * 0.5f);
            }
            ClampVectorLength(&vars->step, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, &vars->step);
            if (!(fast_vec_dist(&moby->pos, &walk->path->points[next]) < vars->speed + vars->speed)) {
                break;
            }
            walk->point = next;
            if (next != end && vars->stops_at_points == 0) {
                break;
            }
            if (vars->wait <= 0) {
                break;
            }
            STOP_VOICE(moby, vars->voice)
            moby->state = PLATFORM_STANDS;
            vars->timer = scale_ticks(vars->wait);
            break;
        }
        case PLATFORM_STANDS:
            if (fast_dec_timer(&vars->timer) != 0) {
                moby->state = PLATFORM_FOLLOWS;
            }
            break;
    }
    FastVecAdd(moved, moved, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, moved, old_rot, &moby->rot);
}

/* ---- Carriages of the train ---- */

/* Carriage: the engine moves it, and sets MOBY_NO_UPDATE when it does. Without that it only sets itself up, and says to
   what stands on it how it moved. */
void train_carriage_update(Moby *moby) {
    float moved[4];
    float hitch[4];
    Moby *m;
    CarriageVars *vars;
    char *pos;
    char *rot;
    char *old_rot;
    char *old_pos;
    m = moby;
    vars = (CarriageVars *)m->pvars;
    if ((m->flags & MOBY_NO_UPDATE) == 0) {
        pos = (char *)&m->pos;
        old_pos = (char *)&vars->old_pos;
        old_rot = (char *)&vars->old_rot;
        rot = (char *)&m->rot;
        if (m->state == MOBY_STARTS) {
            SET_TRAIN_INFO(vars)
            moby_point_position(moby, 0, hitch);
            vars->front = fast_vec_dist(pos, hitch);
            qcopy(old_pos, pos);
            qcopy(old_rot, rot);
            vars->ride.flags = MOBY_RIDE_LEDGE | MOBY_RIDE_KEEP_SPEED;
            m->update_dist = m->draw_dist = 255;
        }
        FastVecSub(moved, pos, old_pos);
        get_moby_ride_from_poses(&vars->ride, moved, old_rot, rot);
        qcopy(old_pos, pos);
        qcopy(old_rot, rot);
    }
}

/* ---- Ships and blimps ---- */

/* The ships by the names of their models. The names in enums/moby_class.h say what comes out of their engines. */

/* Vars of a ship or a blimp. All of them fly along a smooth path: this is an older form of PathFollowerVars
   (include/pvars/path_follower.h), and the functions here are an older form of follow_smooth_path (src/overlays/shared/
   water_pool_and_sand_mouse.c), written out in pieces. */
typedef struct ShipVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    PathWalk walk; /* 0x60 */
    Vec4 unk_80; /* 0x80 0.02, 0.01, 0.035, 0 in all, as behind the PathWalk of other mobys; nothing reads it */
    Vec4 from_tangent; /* 0x90 */
    Vec4 to_tangent; /* 0xA0 */
    Vec4 from; /* 0xB0 the point it comes from; w is the length of the piece */
    Vec4 to; /* 0xC0 */
    Vec4 next_pos; /* 0xD0 in the next frame */
    Vec4 pos; /* 0xE0 without the offsets */
    Vec4 trail_pos; /* 0xF0 where its trail starts; the rings of the trail read it too */
    f32 progress; /* 0x100 from one point to the next, 0 to 1 */
    f32 tension; /* 0x104 of the curve */
    f32 bias; /* 0x108 */
    f32 speed; /* 0x10C per frame */
    f32 roll_rate; /* 0x110 the most it rolls, degrees per second */
    f32 roll_velocity; /* 0x114 */
    f32 pitch_rate; /* 0x118 */
    f32 pitch_velocity; /* 0x11C */
    f32 turn_frames; /* 0x120 the larger, the later it turns with the path */
    f32 bank; /* 0x124 how much it rolls in a turn */
    f32 roll_back; /* 0x128 how much of its roll it keeps: below 1 it gets level again */
    s16 start_timer; /* 0x12C */
    u8 puff_timer; /* 0x12E until the next puffs, or the next ring of a trail */
    u8 trail_timer; /* 0x12F a trail is there */
    u8 pad_130;
    u8 unk_131; /* 0x131 0 to 6, then 7; not read here */
    s16 yaw_offset; /* 0x132 degrees from the way it moves to the way it looks */
    f32 speed_wave; /* 0x134 its speed goes up and down by this */
    f32 speed_wave_rate; /* 0x138 degrees per frame */
    f32 speed_wave_angle; /* 0x13C -1: a random one */
    f32 side_offset; /* 0x140 how far beside the path it stays; above 500 a random part of a thousandth of it */
    f32 up_offset; /* 0x144 the same above the path */
    s16 horn_timer; /* 0x148 -1: not set yet */
    s16 gone_timer; /* 0x14A after it was shot down */
    s16 horn_wait; /* 0x14C ticks */
    s16 horn_random_wait; /* 0x14E up to so many more */
    s32 voice; /* 0x150 of its engine, -1 none */
} ShipVars;

/* Moves `pos` to the side and up by the offsets of the ship, so that not all ships of a path fly in one line. */
void add_ship_offsets(Moby *moby, float *pos) {
    float x_axis[4];
    float forward[4];
    float side[4];
    float up[4];
    float lower[4];
    float matrix[16];
    ShipVars *vars;
    *(Quad *)x_axis = 0;
    x_axis[0] = 1.0f;
    vars = (ShipVars *)moby->pvars;
    if (vars->side_offset != 0.0f || vars->up_offset != 0.0f) {
        euler_to_matrix(matrix, (float *)(&moby->rot));
        transform_vector(forward, x_axis, matrix);
        *(Quad *)lower = *(Quad *)forward;
        lower[2] = lower[2] - 1.0f;
        FastVecCross(side, forward, lower);
        FastVecCross(up, forward, side);
        FastVecScale(side, side, vars->side_offset);
        FastVecScale(up, up, vars->up_offset);
        FastVecAdd(pos, pos, side);
        FastVecAdd(pos, pos, up);
    }
}
extern int kerwan_frame_count MACRO_ADDR;

/* Starts the sound of the engine again when it has ended; looks every eighth frame, and not while the ship is gone. */
void keep_ship_engine_sound(Moby *moby) {
    Moby *m = moby;
    ShipVars *vars = (ShipVars *)m->pvars;
    if (m->state == PATH_FOLLOWER_STARTS) {
        vars->voice = -1;
        return;
    }
    if ((kerwan_frame_count & 7) != (((int)moby >> 8) & 7)) {
        return;
    }
    if (vars->gone_timer != 0) {
        return;
    }
    if (vars->voice >= 0) {
        if (voice_is_playing(moby, vars->voice) != 0) {
            return;
        }
    }
    switch (m->oclass) {
        case MOBY_CLASS_YELLOW_SHIP:
        case MOBY_CLASS_BEIGE_SHIP:
            vars->voice = Moby_PlaySound(0, 4, moby);
            break;
        case MOBY_CLASS_RED_SHIP_75:
        case MOBY_CLASS_WHITE_SHIP:
        case MOBY_CLASS_RED_SHIP_116:
        case MOBY_CLASS_TRUCK_SHIP:
        case MOBY_CLASS_GREEN_SHIP:
            vars->voice = Moby_PlaySound(1, 4, moby);
            break;
    }
}

extern Moby *spawn_ship_trail_ring(Moby *, int, int, int, int, float, float);

/* What comes out of the engine of a ship, by its kind: two small puffs every frame; ten or fifteen puffs now and then;
   or a trail of rings (235). Nothing when the ship is out of sight; the puffs now and then and the trail also
   not when the camera is further away than 75 or 90. */
void update_ship_engine_effects(Moby *moby, float *moved, int out_of_sight) {
    float along[4];
    float pos[4];
    float velocity[4];
    ShipVars *vars;
    float *drift;
    int i, count, count2, frames, most;
    float yaw, pitch;
    drift = along;
    *(Quad *)along = *(Quad *)moved;
    vars = (ShipVars *)moby->pvars;
    if (moby->flags & MOBY_HIDDEN) {
        return;
    }
    switch ((short)*(unsigned short *)&moby->oclass) {
        case MOBY_CLASS_RED_SHIP_116:
            if (out_of_sight != 0) {
                return;
            }
            FastVecScale(drift, drift, 0.35f);
            for (i = 0; i < 2; i++) {
                moby_point_position(moby, i, pos);
                yaw = random_angle_radians();
                pitch = random_angle_radians();
                BuildSphericalOffset(velocity, g_frame_time * 0.15f, yaw, pitch);
                FastVecAdd(velocity, velocity, drift);
                frames = scale_ticks(20);
                spawn_growing_particle(pos, velocity, 0x8040C0F0, 0x808080, 84000.0f, frames);
            }
            return;
        case MOBY_CLASS_WHITE_SHIP:
        case MOBY_CLASS_YELLOW_SHIP:
        case MOBY_CLASS_BEIGE_SHIP:
        case MOBY_CLASS_PURPLE_SHIP_132:
            if (out_of_sight != 0) {
                return;
            }
            if (!fast_dec_byte_timer(&vars->puff_timer)) {
                return;
            }
            if (FastVecLength(drift) < g_frame_time * 40.0f && fast_vec_dist(&moby->pos, kerwan_camera_pos) < 75.0f) {
                FastVecScale(drift, drift, 0.7f);
                count = 9;
                do {
                    moby_point_position(moby, 0, pos);
                    yaw = random_angle_radians();
                    pitch = random_angle_radians();
                    BuildSphericalOffset(velocity, g_frame_time * 0.6f, yaw, pitch);
                    FastVecAdd(velocity, velocity, drift);
                    frames = scale_ticks(35);
                    spawn_growing_particle(pos, velocity, 0x80808080, 0x808080, 105000.0f, frames);
                    count--;
                } while (count >= 0);
            }
            frames = scale_ticks(7);
            most = scale_ticks(20);
            vars->puff_timer = random_int_between(frames, most);
            return;
        case MOBY_CLASS_TRUCK_SHIP:
            if (out_of_sight != 0) {
                return;
            }
            if (!fast_dec_byte_timer(&vars->puff_timer)) {
                return;
            }
            if (FastVecLength(drift) < g_frame_time * 40.0f && fast_vec_dist(&moby->pos, kerwan_camera_pos) < 90.0f) {
                FastVecScale(drift, drift, 0.5f);
                count2 = 14;
                do {
                    moby_point_position(moby, 0, pos);
                    yaw = random_angle_radians();
                    pitch = random_angle_radians();
                    BuildSphericalOffset(velocity, g_frame_time * 1.2f, yaw, pitch);
                    FastVecAdd(velocity, velocity, drift);
                    frames = scale_ticks(45);
                    spawn_growing_particle(pos, velocity, 0x80808080, 0x808080, 168000.0f, frames);
                    count2--;
                } while (count2 >= 0);
            }
            frames = scale_ticks(7);
            most = scale_ticks(20);
            vars->puff_timer = random_int_between(frames, most);
            return;
        case MOBY_CLASS_RED_SHIP_75:
        case MOBY_CLASS_GREEN_SHIP:
            /* The place goes on as long as there are rings, also when the ship is out of sight. */
            fast_dec_byte_timer(&vars->trail_timer);
            if (out_of_sight != 0 && vars->trail_timer == 0) {
                return;
            }
            fast_dec_byte_timer(&vars->puff_timer);
            if (vars->puff_timer == 0 || vars->trail_timer != 0) {
                moby_point_position(moby, 0, &vars->trail_pos);
            }
            if (vars->puff_timer != 0) {
                return;
            }
            if (FastVecLength(drift) < g_frame_time * 40.0f && fast_vec_dist(&moby->pos, kerwan_camera_pos) < 90.0f) {
                unsigned char *from;
                int color = 0xA040;
                int end_color = 0xA080;
                if (moby->oclass == MOBY_CLASS_RED_SHIP_75) {
                    color = 0x30A0;
                    end_color = 0x90A0;
                }
                from = (unsigned char *)&vars->trail_pos;
                frames = scale_ticks(50);
                spawn_ship_trail_ring(moby, (int)from, color, end_color, frames, g_frame_time * 2.5f, 0.15f);
                vars->trail_timer = scale_ticks(50);
            }
            vars->puff_timer = scale_ticks(13);
            return;
    }
}

extern float frame_scale MACRO_ADDR;

/* Turns a ship the way it goes. It rolls by how much it turns, and goes back from there with a spring. */
void turn_ship(Moby *m) {
    Moby *moby = m;
    ShipVars *vars = (ShipVars *)moby->pvars;
    float moved[4];
    float yaw_offset = (float)vars->yaw_offset * DEG_TO_RAD;
    float turn, angle, difference, pitch, roll;
    FastSubRots(moby->rot.z, yaw_offset);
    angle = fast_atan2(vars->next_pos.f[0] - vars->pos.f[0], vars->next_pos.f[1] - vars->pos.f[1]);
    angle = FastAddRots(angle, yaw_offset);
    difference = FastSubRots(angle, moby->rot.z);
    turn = difference * (1.0f / vars->turn_frames * frame_scale);
    moby->rot.z = FastAddRots(turn, moby->rot.z);
    FastVecSub(moved, &vars->next_pos, &vars->pos);
    pitch = fast_atan2(vector_length_xy(moved), moved[2]);
    moby->rot.y = SpringTurn(
        moby->rot.y, -pitch, &vars->pitch_velocity, vars->pitch_rate * 10.0f * DEG_TO_RAD * g_frame_time_sq,
        vars->pitch_rate * 5.0f * DEG_TO_RAD * g_frame_time_sq, vars->pitch_rate * DEG_TO_RAD * g_frame_time);
    roll = normalize_angle(turn * vars->bank);
    roll = FastSubRots(moby->rot.x, roll);
    roll = normalize_angle(roll * vars->roll_back);
    moby->rot.x =
        SpringTurn(moby->rot.x, roll, &vars->roll_velocity, vars->roll_rate * 10.0f * DEG_TO_RAD * g_frame_time_sq,
                   vars->roll_rate * 5.0f * DEG_TO_RAD * g_frame_time_sq, vars->roll_rate * DEG_TO_RAD * g_frame_time);
}

/* The horn of a ship: the first time after the wait from the level, then every 2200 to 3200 ticks, 15 to 90 from the
   camera. The yellow, beige and purple ships have none; (51) and (64) are not in this level.
   BUG: these waits are scaled twice, so at 50 Hz they are shorter. */
void update_ship_horn(Moby *moby) {
    Moby *m = moby;
    ShipVars *vars = (ShipVars *)m->pvars;
    int unused_local;
    float distance;
    switch (m->oclass) {
        case 51:
        case 64:
        case MOBY_CLASS_RED_SHIP_75:
        case MOBY_CLASS_WHITE_SHIP:
        case MOBY_CLASS_RED_SHIP_116:
        case MOBY_CLASS_TRUCK_SHIP:
        case MOBY_CLASS_GREEN_SHIP:
            if (vars->horn_timer == -1) {
                int wait = vars->horn_wait;
                vars->horn_timer = scale_ticks(random_int_between(wait, wait + vars->horn_random_wait));
            } else {
                int least, most;
                if (!FastDecTimer(&vars->horn_timer)) {
                    break;
                }
                distance = fast_vec_dist((char *)&m->pos, kerwan_camera_pos);
                if (distance > 15.0f && distance < 90.0f) {
                    Moby_PlaySound(0, 0, m);
                }
                least = scale_ticks(2200);
                most = scale_ticks(2200);
                vars->horn_timer = scale_ticks(random_int_between(least, most + scale_ticks(1000)));
            }
            break;
    }
}
extern unsigned char gSkillPoints[];
extern float kerwan_zero_vec[] MACRO_ADDR;
extern void *kerwan_bomb_hit_skip_update_fn MACRO_ADDR; /* a bomb flies through the mobys with this update */

void kerwan_ship_update(Moby *moby);

#define HIT_HURTS_SHIPS \
    (HIT_FROM_HERO | HIT_ELECTRIC) /* a mask: nearly every hit, as HIT_FROM_MOBY is in HIT_FROM_HERO */
#define HIT_WEAK_BOMB (HIT_KIND_BOMB | 1 << 8) /* HitMessage.kind and strength together */
#define SKILL_POINT_BLIMP 4 /* shoot a blimp of Kerwan down */

/* A ship breaks into three pieces. */
#define SHIP_PIECE(piece)                                                                                        \
    SpawnBreakFragment(moby, piece, &moby->pos.x, &moby->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, push, \
                       kerwan_zero_vec, kerwan_zero_vec);
#define SHIP_BREAKS(piece1, piece2, piece3) \
    SHIP_PIECE(piece1)                      \
    SHIP_PIECE(piece2)                      \
    SHIP_PIECE(piece3)

/* A hit breaks a ship: an explosion, its pieces (none for the red ship 75 and the blimp), 10 to 20 bolts for a hit of
   the hero and 3 to 5 for another, and a skill point for a blimp. Then it is hidden for 600 ticks, and flies on so.
   BUG (assumed): it comes back only when the camera does not see its place in the very frame in which that time ends;
   else it stays hidden for good.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l03/gameplay/entities/00292578.c, FUN_L03_0029d2e0. */
void update_ship_hit(Moby *moby, void *moved, int out_of_sight) {
    float pos[4];
    float velocity[4];
    float push[4];
    ShipVars *vars;
    struct HitMessage *hit;
    int voice;
    VoicePoolRow *row;

    vars = (ShipVars *)moby->pvars;
    hit = (struct HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_SHIPS, 0);
    if (hit != 0 && *(unsigned short *)&hit->kind != HIT_WEAK_BOMB) {
        clear_vector(pos);
        if (moby->oclass == MOBY_CLASS_RED_SHIP_75) {
            pos[0] = FastCos(moby->rot.z) * -2.747f;
            pos[1] = FastSin(moby->rot.z) * -2.747f;
            pos[2] = 0.0f;
        }
        *(Quad *)velocity = *(Quad *)moved;
        FastVecScale(velocity, velocity, 0.5f);
        FastVecAdd(pos, pos, &moby->pos);
        if (hit->flags & HIT_STRONG) {
            spawn_randomized_bolt_drop(moby, 10, 20, 2, -1);
        } else {
            spawn_randomized_bolt_drop(moby, 3, 5, 2, -1);
        }
        vars->gone_timer = scale_ticks(600);
        spawn_explosion(moby, velocity, pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, -1, 15.0f, 1, 1, -1, 0);
        FastVecScale(push, &moby->rot_row0, frame_scale * 0.075f);
        push[2] += frame_scale * 0.08f;
        switch (moby->oclass) {
            case MOBY_CLASS_WHITE_SHIP:
                SHIP_BREAKS(1705, 1706, 1707)
                break;
            case MOBY_CLASS_RED_SHIP_116:
                SHIP_BREAKS(1708, 1709, 1710)
                break;
            case MOBY_CLASS_YELLOW_SHIP:
                SHIP_BREAKS(1711, 1712, 1713)
                break;
            case MOBY_CLASS_TRUCK_SHIP:
                SHIP_BREAKS(1714, 1715, 1716)
                break;
            case MOBY_CLASS_GREEN_SHIP:
                SHIP_BREAKS(1717, 1718, 1719)
                break;
            case MOBY_CLASS_BEIGE_SHIP:
                SHIP_BREAKS(1720, 1721, 1722)
                break;
            case MOBY_CLASS_PURPLE_SHIP_132:
                SHIP_BREAKS(1724, 1726, 1727)
                break;
        }
        if (moby->oclass == MOBY_CLASS_BLIMP && gSkillPoints[SKILL_POINT_BLIMP] == 0) {
            gSkillPoints[SKILL_POINT_BLIMP] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        Moby_PlayLevelSound(0, 0, moby);
    }
    kerwan_bomb_hit_skip_update_fn = (void *)kerwan_ship_update;
    moby->hit_slot = MOBY_NO_HIT;
    if (vars->gone_timer != 0) {
        if (FastDecTimer(&vars->gone_timer) && out_of_sight) {
            moby->collision = moby->pclass->collision;
            moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
        } else {
            *(int *)&moby->collision = 0;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            voice = vars->voice;
            if (voice != -1) {
                row = (VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice));
                if (row->owner == moby && row->state) {
                    Sound_StopSlot(voice);
                }
            }
            vars->voice = -1;
            moby->flags &= ~MOBY_IS_TARGET;
        }
    }
}

extern char spline_moby_missing_path_warning_format[];

extern int truncate_float_to_s32(float);

/* Update of all ships and blimps of Kerwan. A group flies on only while the camera sees at least one of it; else all of
   it wait. The states are those of follow_smooth_path (enum PathFollowerState).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/00292578.c, FUN_L03_0029dba8. */
void kerwan_ship_update(Moby *moby) {
    float zero[4];
    float old_rot[4];
    float old_pos[4];
    float moved[4];
    float way[4];
    Moby *other;
    ShipVars *vars;
    PathWalk *walk;
    char *tangent;
    char *start_tangent;
    char *pos;
    ShipVars *other_vars;
    int out_of_sight;
    int is_seen;
    int number;
    float angle;
    float step;

    *(Quad *)zero = 0;
    out_of_sight = 0;
    vars = (ShipVars *)moby->pvars;
    if (moby->visible == 0) {
        *(Quad *)moved = *(Quad *)&moby->pos;
        moved[3] = 7.0f;
        out_of_sight = FastBSphereCheck(moved, moby->draw_dist) == -1;
    }
    if (vars == 0) {
        return;
    }
    walk = &vars->walk;
    if (moby->group != MOBY_NO_GROUP && moby->state != PATH_FOLLOWER_STARTS && moby->state != PATH_FOLLOWER_WAITS) {
        is_seen = 0;
        get_first_moby_in_group((int *)&other, moby->group, 0, 0);
        /* The first of the group looks for all of them. */
        if (other == moby) {
            goto test;
            for (;;) {
                get_next_moby_in_group((int *)&other, other, 0, 0);
            test:
                if (other == 0) {
                    break;
                }
                if (check_scaled_vector_bsphere(other, IntToFloat(other->draw_dist)) != -1) {
                    is_seen = 1;
                    break;
                }
            }
            if (!is_seen) {
                get_first_moby_in_group((int *)&other, moby->group, 0, 0);
                while (other != 0) {
                    other_vars = (ShipVars *)other->pvars;
                    other->state = PATH_FOLLOWER_WAITS;
                    other_vars->start_timer = scale_ticks(5);
                    get_next_moby_in_group((int *)&other, other, 0, 0);
                }
            }
        }
    }
    keep_ship_engine_sound(moby);
    update_ship_horn(moby);
    switch (moby->state) {
        case PATH_FOLLOWER_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            if (walk->path_number != -1) {
                /* A path that ends where it starts: without the last point it goes round. */
                LevelPath *path = kerwan_paths[walk->path_number];
                if (fast_vec_dist(&path->points[0], (char *)path + path->count * sizeof(Vec4A)) < 0.5f) {
                    path->count -= 1;
                }
            } else {
                STUB_printf(spline_moby_missing_path_warning_format, moby->oclass,
                            truncate_float_to_s32(moby - kerwan_mobys));
            }
            moby->update_dist = 255;
            vars->info.no_aim_ahead = 1;
            vars->info.missile_speed = 37;
            if (vars->side_offset > 500.0f) {
                vars->side_offset = random_float_between(-1.0f, 1.0f) * vars->side_offset / 1000.0f;
            }
            if (vars->up_offset > 500.0f) {
                vars->up_offset = random_float_between(-1.0f, 1.0f) * vars->up_offset / 1000.0f;
            }
            if (walk->path_number == -1) {
                moby->state = PATH_FOLLOWER_HAS_NO_PATH;
                break;
            }
            pos = (char *)&moby->pos;
            vars->unk_131 = (moby - kerwan_mobys) / 2 % 7;
            initialize_path_descriptor(walk);
            if (walk->started == 0) {
                if (walk->point <= 0) {
                    int nearest = select_point_index_by_distance(pos, walk->path, 0.0f);
                    walk->point = nearest;
                    if (walk->state >= 0 ? nearest == walk->path->count - 1 : nearest == 0) {
                        walk->point = 0;
                    }
                }
                walk->distance = fast_vec_dist(pos, &walk->path->points[walk->point]);
                walk->yaw = fast_atan2(walk->path->points[walk->point].x - moby->pos.x,
                                       walk->path->points[walk->point].y - moby->pos.y);
                walk->started = 2;
                walk->unk_08 = 0;
                walk->unk_1C = 0;
            }
            start_tangent = (char *)&vars->to_tangent;
            vars->pos.q = *(Quad *)&walk->path->points[walk->point];
            vars->progress = 1.0f;
            compute_path_node_tangent(start_tangent, walk, 0, vars->tension, vars->bias);
            vars->from.q = vars->to.q = *(Quad *)&walk->path->points[walk->point];
            moby->rot.x = 0.0f;
            moby->rot.y = -fast_atan2(vector_length_xy(start_tangent), vars->to_tangent.f[2]);
            moby->rot.z = fast_atan2(vars->to_tangent.f[0] - zero[0], vars->to_tangent.f[1] - zero[1]);
            vars->roll_velocity = 0.0f;
            vars->pitch_velocity = 0.0f;
            *(Quad *)&moby->pos = vars->pos.q;
            add_ship_offsets(moby, (float *)pos);
            vars->unk_131 = 7;
            angle = vars->speed_wave_angle;
            if (angle > DEG(360)) {
                vars->speed_wave_angle = angle * DEG_TO_RAD;
            } else if (vars->speed_wave != 0.0f && angle == -1.0f) {
                vars->speed_wave_angle = random_angle_radians();
            }
            vars->next_pos.q = vars->to.q;
            compute_sampled_spline_path_lengths(vars->tension, vars->bias, walk, 0, moby);
            if (vars->start_timer > 0) {
                moby->state = PATH_FOLLOWER_WAITS;
            } else {
                vars->gone_timer = 0;
                moby->state = PATH_FOLLOWER_MOVES;
            }
            break;
        case PATH_FOLLOWER_HAS_NO_PATH:
            if (walk->path_number != -1) {
                moby->state = PATH_FOLLOWER_STARTS;
            }
            STOP_VOICE(moby, vars->voice)
            break;
        case PATH_FOLLOWER_WAITS:
            if (FastDecTimer(&vars->start_timer)) {
                moby->state = PATH_FOLLOWER_MOVES;
            }
            break;
        case PATH_FOLLOWER_MOVES:
            *(Quad *)old_rot = *(Quad *)&moby->rot;
            *(Quad *)old_pos = *(Quad *)&moby->pos;
            tangent = (char *)&vars->to_tangent;
            if (vars->progress >= 1.0f) {
                vars->progress -= 1.0f;
                number = advance_path_node_index(walk);
                vars->from_tangent.q = vars->to_tangent.q;
                compute_path_node_tangent(tangent, walk, 1, vars->tension, vars->bias);
                vars->from.q = vars->to.q;
                vars->to.q = *(Quad *)&walk->path->points[resolve_path_node_index(walk, number + 1)];
            }
            step = (vars->speed + vars->speed_wave * FastSin(vars->speed_wave_angle)) / vars->from.f[3];
            vars->speed_wave_angle = FastAddRots(vars->speed_wave_angle, vars->speed_wave_rate * DEG_TO_RAD);
            vars->pos.q = vars->next_pos.q;
            evaluate_cubic_hermite_segment(vars->progress + step, &vars->next_pos, &vars->from, &vars->to,
                                           &vars->from_tangent, tangent);
            if (!out_of_sight) {
                turn_ship(moby);
            } else {
                clear_vector(&moby->rot);
                moby->rot.z = fast_atan2(vars->next_pos.f[0] - vars->pos.f[0], vars->next_pos.f[1] - vars->pos.f[1]);
            }
            tangent = (char *)&moby->pos; /* KEPT: the variable of the tangent again */
            vars->progress += step;
            *(Quad *)&moby->pos = vars->pos.q;
            if (!out_of_sight) {
                add_ship_offsets(moby, (float *)tangent);
            }
            FastVecSub(way, tangent, old_pos);
            *(Quad *)moved = *(Quad *)way;
            update_ship_engine_effects(moby, moved, out_of_sight);
            update_ship_hit(moby, moved, out_of_sight);
            break;
    }
}

/* Vars of a ring of a trail (235): it stays with its ship, goes backwards from it, grows and fades. What it does each
   frame is parent_following_effect_update in src/overlays/shared/helicopter_gunship_and_spawners.c. */
typedef struct TrailRingVars {
    Moby *ship; /* 0x00 */
    s32 color; /* 0x04 */
    s32 end_color; /* 0x08 */
    s16 timer; /* 0x0C */
    s16 frames; /* 0x0E */
    f32 distance; /* 0x10 behind the ship */
    f32 speed; /* 0x14 */
} TrailRingVars;

/* Makes one ring of the trail of a ship.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/00292578.c, FUN_L03_002bad40. */
Moby *spawn_ship_trail_ring(Moby *ship, int unused, int color, int end_color, int frames, float speed, float scale) {
    Moby *m = CreateMoby(MOBY_CLASS_SHIP_TRAIL_RING);
    if (m) {
        TrailRingVars *vars = (TrailRingVars *)m->pvars;
        int r, g, b;
        m->update_dist = 255;
        m->draw_dist = 127;
        m->visible = 1;
        m->scale *= scale;
        vars->ship = ship;
        qcopy(&m->pos, &((ShipVars *)ship->pvars)->trail_pos);
        *(Quad *)(&m->rot) = *(Quad *)&ship->rot;
        m->rot.x = random_angle_radians();
        vars->timer = frames;
        b = (color >> 16) & 0xFF;
        g = (color >> 8) & 0xFF;
        r = color & 0xFF;
        vars->frames = frames;
        vars->speed = speed;
        vars->color = color;
        vars->end_color = end_color;
        set_moby_color(m, r, g, b);
        moby_build_matrix(m);
    }
    return m;
}

/* ---- Robot dogs ---- */

/* It is at the place, or has gone past it. */
#define WALK_IS_THERE (WALK_ARRIVED | WALK_FACES_AWAY)
#define KNOCK_IS_OVER (KNOCK_ANIM_ENDED | KNOCK_NEVER)

/* Starts an animation if it is not the one that comes next already. */
#define PLAYS(moby, anim, ticks)                  \
    if ((moby)->next_seq != (anim)) {             \
        MobyBlendAnimation(moby, anim, 0, ticks); \
    }

/* Vars of a robot dog. Some of them belong to a robot (574), and wait beside it until it lets them go. */
typedef struct RobotDogVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    SuckRecord suck; /* 0x060 for the Suck Cannon, which cannot take it on this level (DOG_IN_SUCK_CANNON) */
    ColorFade fade; /* 0x110 */
    Knockback knock; /* 0x120 */
    MobyWalk walk; /* 0x180 */
    u8 pad_1D0[48];
    Vec4 home; /* 0x200 */
    u8 pad_210[16];
    f32 turn_velocity; /* 0x220 */
    u8 pad_224[8];
    f32 sight; /* 0x22C from the level */
    f32 sight_now; /* 0x230 twice as far while alarm_timer runs */
    f32 speed; /* 0x234 per second */
    u8 pad_238[4];
    s32 chase_timer; /* 0x23C starts again and again; nothing else reads it */
    s32 alarm_timer; /* 0x240 */
    s32 rest_timer; /* 0x244 after a bite: on the way home it does not bite again so soon */
    s32 owner; /* 0x248 the robot it belongs to, -1 none */
    u8 pad_24C[20];
    s32 unk_260; /* 0x260 only set to 0 */
    f32 unk_264; /* 0x264 only set to 1 */
    u8 pad_268[4];
    s32 unk_26C; /* 0x26C only set to 0 */
    s32 entry_path; /* 0x270 it comes in along it; -1 none, or it has come in */
    f32 entry_sight; /* 0x274 it comes in when someone is this near */
    s32 entry_point; /* 0x278 */
    s32 entry_volume; /* 0x27C or when they are in this cuboid */
    Manip big_head; /* 0x280 for the cheat */
} RobotDogVars;

/* Moby.state */
enum RobotDogState {
    DOG_STARTS = 0,
    DOG_WAITS = 1,
    DOG_WITH_OWNER = 2,
    DOG_WAKES = 3,
    DOG_CHASES = 4,
    DOG_COMES_IN = 5,
    DOG_BITES = 6,
    DOG_GOES_HOME = 7,
    DOG_IS_THROWN = 8, /* nothing found sets it: every hit is deadly */
    DOG_IN_SUCK_CANNON = 9, /* nothing sets it on this level: the class has the empty SuckHooks here */
    DOG_DIES = 21
};

enum RobotDogAnim { DOG_ANIM_SITS = 0, DOG_ANIM_STANDS = 1, DOG_ANIM_WAKES = 2, DOG_ANIM_RUNS = 3, DOG_ANIM_BITES = 5 };

/* 1 when it is a robot dog on its way in. */
int is_robot_dog_coming_in(unsigned char *moby) {
    if (moby && ((Moby *)moby)->state != MOBY_FREE && ((Moby *)moby)->state != MOBY_DELETED &&
        ((Moby *)moby)->oclass == MOBY_CLASS_ROBOT_DOG_573 && ((Moby *)moby)->state == DOG_COMES_IN) {
        return 1;
    }
    return 0;
}

extern u8 robot_dog_suck_anims; /* its animations for the Suck Cannon */
extern int is_group_coming_in(int id);
extern int does_robot_let_dogs_go(Moby *);
/* KEPT: called with 2 arguments here. */
extern void MoveCtl_Init_r(char *, void *) __asm__("func_L01_0026E8E0");
extern void update_robot_dog_hit_reaction(Moby *moby);

#define YAW_TO(moby, to_x, to_y) fast_atan2((to_x) - (moby)->pos.x, (to_y) - (moby)->pos.y)
#define YAW_TO_TARGET(moby, target) YAW_TO(moby, (target).pos.f[0], (target).pos.f[1])
/* How far above or below the moby the target is. */
#define HEIGHT_TO_TARGET(moby, target) absolute_float((target).pos.f[2] - (moby)->pos.z)

/* From this far away it starts to bite: it runs on for 10 ticks, and in the next 40 it slows down to nothing. */
#define BITE_DISTANCE(vars)                                                                                           \
    ((vars)->speed * g_frame_time * 0.5f * scale_frames(40.0f) + (vars)->speed * g_frame_time * scale_frames(10.0f) + \
     1.5f)

/* Runs straight on, the way it faces. `step` gets what it moved by.
   BUG: MobySteerToward wants a place, but this is 2 in front of the dog without the position of the dog. Only its
   speed depends on that place. */
#define DOG_RUNS_ON(moby, vars, ahead, step)  \
    ahead[0] = 2.0f * FastCos((moby)->rot.z); \
    ahead[1] = 2.0f * FastSin((moby)->rot.z); \
    ahead[2] = 0.0f;                          \
    MobySteerToward(moby, &(vars)->walk, ahead, step, 1.0f);

#define DOG_STARTS_CHASE(moby, vars)                                            \
    (vars)->chase_timer = scale_ticks((int)random_float_between(30.0f, 90.0f)); \
    (moby)->state = DOG_CHASES;                                                 \
    PLAYS(moby, DOG_ANIM_RUNS, scale_ticks(10))

#define OWNER_LETS_GO(vars, owner_moby)                                                                        \
    ((vars)->owner == -1 || (owner_moby = LEVEL_MOBY((vars)->owner)) == 0 || owner_moby->state == MOBY_FREE || \
     owner_moby->state == MOBY_DELETED || does_robot_let_dogs_go(owner_moby))

/* Robot dog: waits at its home, wakes when it sees someone, runs after them and bites, and goes home again. A dog with
   an owner waits until that robot lets it go or is dead, and one with an entry path comes in along that first.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/00292578.c, FUN_L03_002c5bb8. */
void robot_dog_573_update(Moby *moby) {
    TargetLock target;
    float ahead[4];
    float push[4];
    float at[4];
    int nearest;
    float part;
    RobotDogVars *vars;
    LevelPath *path;
    Moby *owner;
    float distance;
    float number;

    vars = (RobotDogVars *)moby->pvars;
    FindNearestTargetMoby(moby, vars->sight_now, &target);
    apply_big_head_cheat(moby, 0, &vars->big_head, 2.1f);
    update_robot_dog_hit_reaction(moby);
    fast_dec_timer(&vars->rest_timer);
    switch (moby->state) {
        case DOG_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            qcopy(&vars->home, &moby->pos);
            moby->state = DOG_WAITS;
            moby->shadow_range = 24;
            vars->info.health = 1.0f;
            vars->info.wrench_sound = 0;
            vars->alarm_timer = 0;
            vars->info.max_health = 1;
            MoveCtl_Init_r((char *)&vars->walk, &vars->home);
            vars->walk.turn_accel = g_frame_time_sq * DEG(360);
            vars->walk.turn_damping = g_frame_time_sq * DEG(720);
            vars->walk.turn_max = g_frame_time * DEG(180);
            vars->walk.max_step_down = vars->walk.max_step_up = 2.0f;
            vars->walk.radius = 909;
            vars->walk.max_speed = vars->speed * g_frame_time;
            vars->walk.flags |= WALK_NOT_ON_MOBYS;
            vars->walk.walk_angle = 2.0954423f; /* 120 degrees */
            number = scale_frames(6.0f);
            vars->unk_264 = 1.0f;
            vars->rest_timer = 0;
            vars->unk_26C = 0;
            vars->unk_260 = 0;
            vars->walk.arrive_distance = vars->walk.max_speed * number;
            vars->info.look_range = 8;
            vars->info.look_height = 7;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            vars->suck.anims = &robot_dog_suck_anims;
            if (vars->owner != -1 && vars->entry_path == -1) {
                PLAYS(moby, DOG_ANIM_SITS, 0)
                moby->state = DOG_WITH_OWNER;
            } else {
                PLAYS(moby, DOG_ANIM_STANDS, 0)
            }
            break;
        case DOG_WAITS:
            if (vars->entry_path != -1) {
                LevelPath *entry = kerwan_paths[vars->entry_path];
                *(Quad *)&moby->pos = *(Quad *)entry->points;
                moby->rot.z = PATH_YAW(entry);
                if ((random_integer_below(14) == 0 && is_group_coming_in(moby->group)) ||
                    is_point_in_cuboid(&target, vars->entry_volume) ||
                    (fast_vec_dist(&target, &moby->pos) < vars->entry_sight && HEIGHT_TO_TARGET(moby, target) < 4.0f)) {
                    vars->entry_point = 0;
                    moby->state = DOG_COMES_IN;
                    PLAYS(moby, DOG_ANIM_RUNS, scale_ticks(10))
                }
            } else if (random_integer_below(14) == 0 && fast_vec_dist(&target, &vars->home) < vars->sight_now &&
                       HEIGHT_TO_TARGET(moby, target) < 3.0f) {
                moby->state = DOG_WAKES;
                PLAYS(moby, DOG_ANIM_WAKES, scale_ticks(10))
                moby->anim_speed = 0.8780488f;
            }
            break;
        case DOG_WITH_OWNER:
            if (random_integer_below(14) == 0) {
                if (OWNER_LETS_GO(vars, owner)) {
                    DOG_STARTS_CHASE(moby, vars)
                }
            }
            break;
        case DOG_WAKES:
            number = YAW_TO_TARGET(moby, target);
            MobySpringTurn(moby, number, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                DOG_STARTS_CHASE(moby, vars)
            }
            break;
        case DOG_CHASES:
            number = YAW_TO_TARGET(moby, target);
            MobySpringTurn(moby, number, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            DOG_RUNS_ON(moby, vars, ahead, push)
            if (fast_dec_timer(&vars->chase_timer)) {
                vars->chase_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
            }
            distance = vec_distance_xy(&moby->pos, &target);
            if (distance < BITE_DISTANCE(vars)) {
                moby->state = DOG_BITES;
                PLAYS(moby, DOG_ANIM_BITES, truncate_float_to_s32(scale_frames(10.0f)))
            } else if (vars->sight_now < fast_vec_dist(&target, &vars->home) || HEIGHT_TO_TARGET(moby, target) > 3.0f) {
                moby->state = DOG_GOES_HOME;
            }
            break;
        case DOG_COMES_IN:
            path = kerwan_paths[vars->entry_path];
            find_nearest_path_point(path, &moby->pos, ahead, &nearest, &part, 0, 999.0f, 5.0f, 0.0f);
            if (vars->entry_point < nearest) {
                vars->entry_point = nearest;
            }
            if (walk_moby_to_place(moby, &vars->walk, &path->points[vars->entry_point], &vars->info.velocity) &
                WALK_IS_THERE) {
                if (vars->entry_point < path->count - 1) {
                    vars->entry_point++;
                } else {
                    vars->entry_path = -1;
                    moby->state = DOG_WAITS;
                    PLAYS(moby, DOG_ANIM_STANDS, scale_ticks(10))
                    if (vars->owner != -1) {
                        PLAYS(moby, DOG_ANIM_SITS, scale_ticks(10))
                        moby->state = DOG_WITH_OWNER;
                    }
                }
            }
            /* BUG (assumed): a dog without an owner gets here too (OWNER_LETS_GO is 1 with owner -1), and so leaves
               its path early. */
            if (random_integer_below(14) == 0) {
                if (OWNER_LETS_GO(vars, owner)) {
                    vars->entry_path = -1;
                    DOG_STARTS_CHASE(moby, vars)
                }
            }
            break;
        case DOG_BITES:
            number = YAW_TO_TARGET(moby, target);
            MobySpringTurn(moby, number, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            DOG_RUNS_ON(moby, vars, ahead, &vars->info.velocity)
            if (moby->seq == DOG_ANIM_BITES) {
                ApproachValue(&vars->walk.max_speed, 0.0f, vars->speed * g_frame_time / scale_frames(40.0f));
            }
            if (absolute_float(get_moby_anim_frame(moby) - 25.0f) <= 0.25f && HEIGHT_TO_TARGET(moby, target) < 1.0f &&
                FastDiffRots(YAW_TO_TARGET(moby, target), moby->rot.z) < DEG(15) && target.moby != 0 &&
                vec_distance_xy(&moby->pos, &target) < 2.0f) {
                push[0] = FastCos(moby->rot.z) * 0.2f;
                push[1] = FastSin(moby->rot.z) * 0.2f;
                push[2] = 0.0f;
                qcopy(at, &target);
                at[2] += 0.75f;
                PostHitMessage(target.moby, moby, HIT_HURTS_HERO, at, push, 1.0f);
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                vars->walk.max_speed = vars->speed * g_frame_time;
                moby->state = DOG_GOES_HOME;
                PLAYS(moby, DOG_ANIM_RUNS, scale_ticks(3))
                vars->rest_timer = scale_ticks(120);
            }
            break;
        case DOG_GOES_HOME:
            number = YAW_TO(moby, vars->home.f[0], vars->home.f[1]);
            MobySpringTurn(moby, number, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            DOG_RUNS_ON(moby, vars, ahead, push)
            if (vec_distance_xy(&moby->pos, &vars->home) < 1.0f) {
                moby->state = DOG_WAITS;
                PLAYS(moby, DOG_ANIM_STANDS, scale_ticks(3))
            } else if (vars->rest_timer == 0) {
                distance = vec_distance_xy(&moby->pos, &target);
                if (distance < BITE_DISTANCE(vars)) {
                    moby->state = DOG_BITES;
                    PLAYS(moby, DOG_ANIM_BITES, truncate_float_to_s32(scale_frames(10.0f)))
                }
            }
            break;
        case DOG_IS_THROWN:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_IS_OVER) {
                moby->state = DOG_CHASES;
                PLAYS(moby, DOG_ANIM_RUNS, scale_ticks(10))
                break;
            }
            goto falls;
        case DOG_IN_SUCK_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knock)) {
                moby->state = DOG_STARTS;
                vars->suck.state = SUCK_FREE;
            }
            break;
        case DOG_DIES:
            moby->flags &= ~MOBY_IS_TARGET;
            if (step_moby_motion(moby, &vars->knock) & KNOCK_IS_OVER) {
                clear_vector(ahead);
                spawn_small_explosion(moby, &moby->pos, -1, 0.5f, 13.0f);
                SpawnBreakFragment((char *)moby, 1742, &moby->pos.x, &moby->rot, 0, 0, 0.0f, kerwan_zero_vec,
                                   kerwan_zero_vec, kerwan_zero_vec);
                SpawnBreakFragment((char *)moby, 1743, &moby->pos.x, &moby->rot, 0, 0, 0.0f, kerwan_zero_vec,
                                   kerwan_zero_vec, kerwan_zero_vec);
                spawn_moby_break_fragments(moby, 1917, 1, 1917, 1, 3, 2);
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
        falls:
            /* Down between the houses, it is gone without an explosion. */
            if (moby->pos.z < 2.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
    }
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, kerwan_camera_pos) < 32.0f) {
        set_ground_height_band(moby);
    }
    StepColorFade(moby, &vars->fade);
    moby->command = 0;
}

/* A hit on a robot dog: it always dies of it, and flies away from where it came. Also keeps its sight: twice as far
   while a Taunter calls it or its owner has let it go, and for 240 ticks after that. */
void update_robot_dog_hit_reaction(Moby *moby) {
    float push[4];
    int result;
    float damage;
    float yaw;
    RobotDogVars *vars = (RobotDogVars *)moby->pvars;
    struct HitMessage *hit;
    if (vars->info.taunter != 0 || (vars->owner != -1 && does_robot_let_dogs_go(LEVEL_MOBY(vars->owner)))) {
        vars->alarm_timer = scale_ticks(240);
    }
    if (fast_dec_timer(&vars->alarm_timer)) {
        vars->sight_now = vars->sight;
    } else {
        vars->sight_now = vars->sight * 2.0f;
    }
    damage = 0.0f;
    hit = (struct HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != DOG_DIES) {
        Moby *source;
        if (moby->group != MOBY_NO_GROUP) {
            set_group_command(
                moby->group,
                1); /* the command of all in the group; a robot that is turning forgets where it was going */
        }
        {
            float health = vars->info.health - damage;
            float gravity = g_frame_time_sq * 50.0f;
            vars->knock.flags = 9;
            vars->knock.unk_3D = 0;
            vars->knock.gravity = gravity;
            vars->info.health = health;
        }
        source = (Moby *)hit->source;
        yaw = fast_atan2(moby->pos.x - source->pos.x, moby->pos.y - source->pos.y);
        {
            float rise_speed = g_frame_time * 10.0f;
            moby->flags &= ~MOBY_IS_TARGET;
            vars->knock.rise_speed = rise_speed;
        }
        set_knockback_arc((float *)&vars->knock, 4.5f, 2.0f);
        vars->knock.top_anim_time = 5.0f;
        vars->knock.land_anim_time = 12.0f;
        *(Quad *)push = hit->push.q;
        split_hit_push(push, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
        InitKnockback(moby, &vars->knock, yaw, 4, 1, 0);
        moby->state = DOG_DIES;
        vars->fade.color[0] = 240;
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
}
LINKER_REMNANT("asm/overlays", func_L03_002C8000);

/* ---- Robots with a rocket gun ---- */

/* Vars of a robot */
typedef struct RobotVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    MobyWalk walk; /* 0x0D0 */
    PathWalk path; /* 0x120 the points between which it walks; state: the step from one to the next */
    u8 pad_140[16];
    JointTurn head; /* 0x150 joint 2 */
    JointTurn waist; /* 0x1D0 joint 3 */
    s16 shoot_timer; /* 0x250 */
    s16 alarm_timer; /* 0x252 */
    u8 shots; /* 0x254 of this time */
    u8 air_frames; /* 0x255 while it falls dead; not read here */
    s16 runs_path; /* 0x256 1: it has seen someone near, and runs along its path */
    f32 turn_velocity; /* 0x258 */
    u8 pad_25C[4];
    s16 unk_260; /* 0x260 7 in the level; not read here */
    u8 is_statue; /* 0x262 1: it does nothing at all, and goes when its mission is done */
    u8 turn_timer; /* 0x263 after a turn: no turn of less than a quarter */
    s32 train; /* 0x264 the engine of the train it rides on; it is hidden and not deleted when it dies. -1 none */
    u8 pad_268[4];
    f32 sight; /* 0x26C from the level */
    f32 sight_now; /* 0x270 5 further while it is alarmed */
    s32 in_order; /* 0x274 it goes from point to point; 0: PickNextPathNode chooses */
    f32 flee_distance; /* 0x278 it walks on when someone is this near */
    f32 run_distance; /* 0x27C it runs along its path when someone comes this near; once, then it is 0 */
    s32 ground; /* 0x280 the moby it stands on, -1 none */
    s32 dog; /* 0x284 one of its dogs, -1 when it has let them go */
    s16 draw_dist; /* 0x288 */
    s16 slot; /* 0x28A in which of 8 frames it looks if it fell from its path */
    f32 goal_yaw; /* 0x28C of ROBOT_TURNS */
    s32 entry_path; /* 0x290 as for the dogs */
    f32 entry_sight; /* 0x294 */
    s32 entry_point; /* 0x298 */
    s32 entry_volume; /* 0x29C */
} RobotVars;

/* Moby.state */
enum RobotState {
    ROBOT_STARTS = 0,
    ROBOT_STANDS = 1,
    ROBOT_HOLDS_DOG = 2,
    ROBOT_AIMS = 4,
    ROBOT_SHOOTS = 5,
    ROBOT_STRIKES = 6,
    ROBOT_WALKS = 7, /* to one point of its path */
    ROBOT_RUNS_PATH = 8, /* to the end of it */
    ROBOT_COMES_IN = 9,
    ROBOT_IS_THROWN = 10,
    ROBOT_FALLS = 11,
    ROBOT_TURNS = 12, /* Moby.command is the state it goes back to */
    ROBOT_DIES = 13,
    ROBOT_IS_HIDDEN = 14,
    ROBOT_COMES_BACK = 15 /* nothing found sets it */
};

/* Moby.command in ROBOT_DIES: it called out on its way down */
#define ROBOT_HAS_CALLED 11

enum RobotAnim {
    ROBOT_ANIM_STANDS = 0,
    ROBOT_ANIM_WALKS = 1, /* and turns far */
    ROBOT_ANIM_STRIKES = 2,
    ROBOT_ANIM_AIMS = 3,
    ROBOT_ANIM_SHOOTS = 4,
    ROBOT_ANIM_DROPS = 5,
    ROBOT_ANIM_THROWN_UP = 6,
    ROBOT_ANIM_DIES = 7,
    ROBOT_ANIM_TURNS = 9,
    ROBOT_ANIM_LETS_GO = 10,
    ROBOT_ANIM_FALLS = 11
};

/* For a dog: 1 when its robot lets it go, which is from frame 10 of that animation on, or when it is hit. */
int does_robot_let_dogs_go(Moby *moby) {
    unsigned char state;
    RobotVars *vars;
    vars = (RobotVars *)moby->pvars;
    if (!moby) {
        return 0;
    }
    state = moby->state;
    if (state == MOBY_FREE) {
        return 0;
    }
    if (state == MOBY_DELETED) {
        return 0;
    }
    if (moby->oclass != MOBY_CLASS_ROCKET_ROBOT) {
        return 0;
    }
    if (moby->seq == ROBOT_ANIM_LETS_GO && get_moby_anim_frame(moby) >= 10.0f) {
        return 1;
    }
    if (moby->state == ROBOT_IS_THROWN || moby->state == ROBOT_DIES || vars->dog == -1) {
        return 1;
    }
    return 0;
}

/* 1 when it is a robot on its way in. */
int is_rocket_robot_coming_in(unsigned char *moby) {
    if (moby && ((Moby *)moby)->state != MOBY_FREE && ((Moby *)moby)->state != MOBY_DELETED &&
        ((Moby *)moby)->oclass == MOBY_CLASS_ROCKET_ROBOT && ((Moby *)moby)->state == ROBOT_COMES_IN) {
        return 1;
    }
    return 0;
}

/* 1 when a robot or a dog of the group is on its way in: then the others of it come in too. */
int is_group_coming_in(int group) {
    unsigned char *moby;
    if (group == MISSION_DONE) {
        goto none;
    }
    get_first_moby_in_group((int *)&moby, group, 0, 0);
    while (moby != 0) {
        if (is_rocket_robot_coming_in(moby)) {
            return 1;
        }
        if (is_robot_dog_coming_in(moby)) {
            return 1;
        }
        get_next_moby_in_group((int *)&moby, moby, 0, 0);
    }
none:
    return 0;
}

/* Lets a robot turn on the spot to `yaw` if someone is within 20 and it looks more than 90 degrees away from there, or
   more than 45 when it has not just turned and does not walk. Returns 1 if it does. Robots on the train only turn
   while that rides with the hero. */
int try_start_rocket_robot_turn(float yaw, Moby *moby, TargetLock *target) {
    RobotVars *vars = (RobotVars *)moby->pvars;
    int number;
    float turn;
    unsigned char state;
    if (target->moby != 0) {
        number = vars->train;
        if (number != -1) {
            /* KEPT: LEVEL_MOBY with the number first. */
            Moby *train = (Moby *)((number << 8) + (int)kerwan_mobys);
            if (train->oclass == MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE) {
                if (train->command != TRAIN_RIDES) {
                    return 0;
                }
            }
        }
        turn = FastSubRots(yaw, moby->rot.z);
        if (absolute_float(turn) >= DEG(45) && vars->turn_timer == 0 && moby->next_seq != ROBOT_ANIM_WALKS) {
            goto turns;
        }
        if (absolute_float(turn) > DEG(90)) {
        turns:
            if (vec_distance_xy(&moby->pos, target) < 20.0f) {
                if (absolute_float(turn) > DEG(67.5)) {
                    MobyBlendAnimation(moby, ROBOT_ANIM_WALKS, 0, scale_ticks(10));
                    moby->anim_speed = 1.0f;
                } else {
                    MobyBlendAnimation(moby, ROBOT_ANIM_TURNS, 0, scale_ticks(10));
                }
                vars->goal_yaw = yaw;
                state = moby->state;
                moby->state = ROBOT_TURNS;
                moby->command = state;
                return 1;
            }
        }
    }
    return 0;
}

extern int g_current_level_index MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern unsigned char help_stats_base[];
extern char hero_globals_base[];
extern CollisionHit kerwan_coll_hit;
extern char kerwan_coll_resolved_pos[];
extern char kerwan_coll_hit_normal[];
extern int kerwan_game_mode MACRO_ADDR;
extern short rocket_robot_counter;
/* KEPT: read as a short and written as an int: the address is made in two ways. */
extern int rocket_robot_counter_i __asm__("D_L03_00161974") MACRO_ADDR;

#define MISSION_OF_ROBOT(m) (VIA_BASE(saved_mission_state))[(m)->mission + (g_current_level_index << 4)]
#define HIDE_ROBOT(m)                       \
    m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM; \
    m->collision = 0;

extern void PickNextPathNode(Moby *);

#define ROBOT_TURNS_TO_TARGET() try_start_rocket_robot_turn(YAW_TO_TARGET(m, target), m, &target)

#define ROBOT_STANDS_STILL() \
    m->state = ROBOT_STANDS; \
    PLAYS(m, ROBOT_ANIM_STANDS, scale_ticks(10))

#define ROBOT_GOES_ON()     \
    m->state = ROBOT_WALKS; \
    PLAYS(m, ROBOT_ANIM_WALKS, scale_ticks(10))

#define ROBOT_STARTS_STRIKE() \
    m->state = ROBOT_STRIKES; \
    PLAYS(m, ROBOT_ANIM_STRIKES, scale_ticks(10))

/* It walks to the next point of its path. `at_end` is what it does when there is none. */
#define ROBOT_WALKS_TO_NEXT_POINT(at_end)                        \
    if (vars->in_order != 0) {                                   \
        RobotVars *walker = (RobotVars *)m->pvars;               \
        if (walker->path.point < walker->path.path->count - 1) { \
            walker->path.point++;                                \
            ROBOT_GOES_ON()                                      \
        }                                                        \
        at_end                                                   \
    } else {                                                     \
        PickNextPathNode(m);                                     \
        ROBOT_GOES_ON()                                          \
    }
#define ELSE_STANDS_STILL        \
    else {                       \
        ROBOT_STANDS_STILL()     \
        ROBOT_TURNS_TO_TARGET(); \
    }

/* It is dead. One of the train is hidden at the start of its path, any other one is deleted.
   `death_bits` goes to SetDeathBits. */
#define ROBOT_IS_GONE(death_bits, first_point, leaves) \
    SetDeathBits(m, death_bits, -1);                   \
    if (vars->train == -1) {                           \
        DeleteMoby(m);                                 \
        return;                                        \
    }                                                  \
    *(Quad *)&m->pos = *(Quad *)first_point;           \
    clear_vector(&vars->info.velocity);                \
    vars->walk.fall_speed = 0.0f;                      \
    m->state = ROBOT_IS_HIDDEN;                        \
    HIDE_ROBOT(m)                                      \
    leaves

#define ROBOT_PIECE(piece)                                                                                 \
    SpawnBreakFragment((char *)m, piece, &m->pos.x, &m->rot, 0, 0, 0.0f, kerwan_zero_vec, kerwan_zero_vec, \
                       kerwan_zero_vec);

/* It explodes and breaks into three pieces, and is gone. */
#define ROBOT_BURSTS(death_bits, first_point, leaves)                                                                 \
    {                                                                                                                 \
        float middle[4];                                                                                              \
        qcopy(middle, &m->pos);                                                                                       \
        middle[2] += 1.0f;                                                                                            \
        spawn_explosion(m, &vars->info.velocity, middle, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 6, 15.0f, 1, 1, \
                        -1, 0);                                                                                       \
        ROBOT_PIECE(1744)                                                                                             \
        ROBOT_PIECE(1745)                                                                                             \
        ROBOT_PIECE(1746)                                                                                             \
        ROBOT_IS_GONE(death_bits, first_point, leaves)                                                                \
    }

#define ROBOT_IS_NEAR(distance_now, distance_max, height) \
    (distance_now < (distance_max) && HEIGHT_TO_TARGET(m, target) < (height))

/* Turns the joints of the robot no more than 45 degrees to each side. */
#define LIMIT_JOINT(joint)               \
    if ((joint).yaw > DEG(45)) {         \
        (joint).yaw = DEG(45);           \
    } else if ((joint).yaw < -DEG(45)) { \
        (joint).yaw = -DEG(45);          \
    }

/* The end of a turn: back to the state before it if it walked, else it stands and shoots soon. */
#define ROBOT_ENDS_TURN(walks_on)                                         \
    if (FastDiffRots(m->rot.z, vars->goal_yaw) < DEG(2)) {                \
        vars->turn_timer = scale_ticks(60);                               \
        if (m->command >= ROBOT_WALKS && m->command <= ROBOT_RUNS_PATH) { \
            if (m->command == ROBOT_WALKS) {                              \
                PickNextPathNode(m);                                      \
            }                                                             \
            m->state = m->command;                                        \
            PLAYS(m, ROBOT_ANIM_WALKS, scale_ticks(10))                   \
            walks_on                                                      \
        } else {                                                          \
            ROBOT_STANDS_STILL()                                          \
            vars->shoot_timer = scale_ticks(10);                          \
        }                                                                 \
    }

/* Robot with a rocket gun: stands on its path, turns to who comes near, and shoots homing rockets at them from afar. It
   strikes when they are within 3.5, and walks on to another point of its path when they come near. Some hold dogs, some
   come in along a path of their own like the dogs, and four ride on the carriages of the train. */
void rocket_robot_update(Moby *m) {
    TargetLock target;
    RobotVars *vars = (RobotVars *)m->pvars;
    float distance;

    extern void update_rocket_robot_hit_reaction(Moby *);

    FindNearestTargetMoby(m, vars->sight_now, &target);
    distance = vec_distance_xy(&m->pos, &target);
    set_joint_turn_cheat_scale(&vars->head, 2.5f);
    /* A statue does nothing, and is hidden after the mission. */
    if (vars->is_statue == 1) {
        if (MISSION_OF_ROBOT(m) == MISSION_DONE) {
            HIDE_ROBOT(m)
        }
        return;
    }
    if (kerwan_game_mode == GAME_MODE_CUTSCENE) {
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    } else if (m->state != ROBOT_IS_HIDDEN) {
        m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
    if (m->pos.x < 2.0f || 1021.0f < m->pos.x || m->pos.y < 2.0f || 1021.0f < m->pos.y || m->pos.z < 2.0f ||
        1021.0f < m->pos.z || (vars->path.path_number == -1 && m->state != ROBOT_DIES)) {
        DeleteMoby(m);
        return;
    }
    update_rocket_robot_hit_reaction(m);
    fast_dec_byte_timer(&vars->turn_timer);
    if (m->visible != 0 || distance < 24.0f) {
        /* The waist and the head turn first. */
        if (m->state == ROBOT_TURNS) {
            vars->head.yaw = FastSubRots(vars->goal_yaw, m->rot.z) * 0.25f;
            vars->waist.yaw = FastSubRots(vars->goal_yaw, m->rot.z) * 0.75f;
        } else if (m->state < ROBOT_WALKS && distance < vars->sight_now) {
            vars->waist.yaw = FastSubRots(YAW_TO_TARGET(m, target), m->rot.z);
        }
        LIMIT_JOINT(vars->head)
        LIMIT_JOINT(vars->waist)
        update_joint_turn(m, &vars->head, 2, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f);
        update_joint_turn(m, &vars->waist, 3, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f);
    }
    switch (m->state) {
        case ROBOT_STARTS:
            /* The same light as on the hero. */
            *(long *)&m->light = *(long *)&((Hero *)VIA_BASE(g_hero))->moby->light;
            m->shadow_range = 28;
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 3.0f;
            vars->walk.fall_speed = 0.0f;
            vars->walk.turn_accel = g_frame_time_sq * DEG(360);
            vars->walk.turn_damping = g_frame_time_sq * DEG(720);
            vars->walk.turn_max = g_frame_time * DEG(180);
            vars->walk.max_speed = g_frame_time * 6.0f;
            vars->walk.max_step_down = 2.0f;
            vars->walk.walk_angle = DEG(180);
            vars->walk.arrive_distance = vars->walk.max_speed * scale_frames(15.0f);
            vars->walk.flags = WALK_NO_FALL | WALK_OVER_EDGES;
            vars->info.health = 3.0f;
            vars->info.max_health = truncate_float_to_s32(3.0f);
            vars->info.wrench_sound = 1;
            vars->info.weight = 2;
            vars->info.aim_height = 1.75f;
            vars->knock.height = 0.7f;
            vars->knock.radius = truncate_float_to_s32(716.8f);
            vars->knock.end_speed = 0.0f;
            vars->info.look_range = 10;
            vars->info.look_height = 12;
            clear_vector(&vars->info.velocity);
            m->flags |= MOBY_IS_TARGET;
            vars->shoot_timer = 0;
            {
                LevelPath *path = kerwan_paths[vars->path.path_number];
                vars->path.point = 0;
                vars->path.path = path;
                qcopy(&m->pos, &path->points[0]);
            }
            m->state = ROBOT_STANDS;
            vars->draw_dist = m->draw_dist;
            vars->slot = rocket_robot_counter & 7;
            rocket_robot_counter_i++;
            vars->turn_timer = 0;
            {
                /* Each point gets the way to the next one, for find_nearest_path_point. */
                LevelPath *path = vars->path.path;
                if (path != 0) {
                    int i;
                    for (i = 0; i < path->count - 2; i++) {
                        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
                    }
                }
            }
            if (vars->dog != -1 && vars->entry_path == -1) {
                MobyBlendAnimation(m, ROBOT_ANIM_STANDS, 0, scale_ticks(10));
                m->state = ROBOT_HOLDS_DOG;
            }
            break;
        /* Turns to a near target, strikes or aims at it, or runs along its path. With an entry path it waits at the
           start of that until its group comes in, the target is near or the mission is done. */
        case ROBOT_STANDS:
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq != ROBOT_ANIM_STANDS) {
                MobyBlendAnimation(m, ROBOT_ANIM_STANDS, 0, scale_ticks(10));
            }
            if (vars->entry_path != -1) {
                LevelPath *entry = kerwan_paths[vars->entry_path];
                *(Quad *)&m->pos = *(Quad *)&entry->points[0];
                m->rot.z = PATH_YAW(entry);
                if (is_group_coming_in(m->group) || is_point_in_cuboid(&target, vars->entry_volume) ||
                    MISSION_OF_ROBOT(m) == MISSION_DONE || ROBOT_IS_NEAR(distance, vars->entry_sight, 4.0f)) {
                    vars->entry_point = 0;
                    m->state = ROBOT_COMES_IN;
                    PLAYS(m, ROBOT_ANIM_WALKS, scale_ticks(10))
                }
            } else if (vars->dog != -1) {
                MobyBlendAnimation(m, ROBOT_ANIM_STANDS, 0, scale_ticks(10));
                m->state = ROBOT_HOLDS_DOG;
            } else {
                if (distance < vars->sight_now || distance < vars->run_distance) {
                    if (ROBOT_TURNS_TO_TARGET()) {
                        break;
                    }
                }
                if (ROBOT_IS_NEAR(distance, vars->run_distance, 4.0f)) {
                    vars->run_distance = 0.0f;
                    vars->runs_path = 1;
                    m->state = ROBOT_RUNS_PATH;
                    PLAYS(m, ROBOT_ANIM_WALKS, scale_ticks(10))
                }
                if (ROBOT_IS_NEAR(distance, 3.5f, 3.0f)) {
                    ROBOT_STARTS_STRIKE()
                } else if (ROBOT_IS_NEAR(distance, vars->sight_now, 10.0f) && FastDecTimer(&vars->shoot_timer)) {
                    if (FastDiffRots(m->rot.z, YAW_TO_TARGET(m, target)) < DEG(45)) {
                        if (m->visible != 0) {
                            m->state = ROBOT_AIMS;
                            PLAYS(m, ROBOT_ANIM_AIMS, scale_ticks(10))
                        }
                    }
                }
            }
            break;
        /* Holds its dog until a target is near, then lets it go. It stands when that animation ends or the dog is
           gone. */
        case ROBOT_HOLDS_DOG:
            if (ROBOT_IS_NEAR(distance, vars->sight_now, 4.0f) && m->next_seq != ROBOT_ANIM_LETS_GO) {
                MobyBlendAnimation(m, ROBOT_ANIM_LETS_GO, 0, scale_ticks(10));
                break;
            }
            {
                Moby *dog = &kerwan_mobys[vars->dog];
                if (dog == 0 || dog->state == MOBY_FREE || dog->state == MOBY_DELETED ||
                    (m->seq == ROBOT_ANIM_LETS_GO && (m->anim_flags & MOBY_ANIM_LOOPED))) {
                    m->state = ROBOT_STANDS;
                    MobyBlendAnimation(m, ROBOT_ANIM_STANDS, 0, scale_ticks(10));
                    vars->shoot_timer = scale_ticks(60);
                    vars->dog = -1;
                } else {
                    ROBOT_TURNS_TO_TARGET();
                }
            }
            break;
        /* Raises the gun, then shoots. A target that comes near makes it strike or walk away. */
        case ROBOT_AIMS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = ROBOT_SHOOTS;
                vars->shots = 0;
                PLAYS(m, ROBOT_ANIM_SHOOTS, 0)
            } else if (ROBOT_IS_NEAR(distance, 3.5f, 3.0f)) {
                ROBOT_STARTS_STRIKE()
            } else if (ROBOT_IS_NEAR(distance, vars->flee_distance, 10.0f)) {
                ROBOT_WALKS_TO_NEXT_POINT(;)
            }
            break;
        case ROBOT_SHOOTS: {
            /* The rocket goes no more than 30 degrees to a side of where it looks. */
            if (moby_anim_passes_frame(m, 8.0f)) {
                float muzzle[4];
                float velocity[4];
                float ahead[4];
                float unused[4];
                float yaw;
                float turn;
                vars->shots++;
                moby_point_position(m, 0, muzzle);
                FastVecSub(velocity, &target.ground_point, muzzle);
                vec_scale_to_length(velocity, velocity, g_frame_time * 6.0f);
                velocity[2] *= 0.5f;
                yaw = fast_atan2(velocity[0], velocity[1]);
                turn = FastSubRots(yaw, m->rot.z);
                if (turn > DEG(30)) {
                    yaw = FastAddRots(m->rot.z, DEG(30));
                    velocity[0] = FastCos(yaw) * (g_frame_time * 6.0f);
                    velocity[1] = FastSin(yaw) * (g_frame_time * 6.0f);
                    velocity[2] = 0.0f;
                } else if (turn < -DEG(30)) {
                    yaw = FastAddRots(m->rot.z, -DEG(30));
                    velocity[0] = FastCos(yaw) * (g_frame_time * 6.0f);
                    velocity[1] = FastSin(yaw) * (g_frame_time * 6.0f);
                    velocity[2] = 0.0f;
                }
                FastVecScale(ahead, velocity, scale_frames(10.0f));
                add_vectors(unused, ahead, muzzle); /* adds to `ahead`; its first argument does nothing */
                spawn_gun_smoke(m, ahead, 0);
                spawn_homing_rocket(velocity, muzzle, m, scale_ticks(130), yaw, g_frame_time * 6.0f, 0.75f);
            }
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->shots == 0) {
                    break;
                }
                if (ROBOT_IS_NEAR(distance, vars->run_distance, 4.0f)) {
                    vars->run_distance = 0.0f;
                    m->state = ROBOT_RUNS_PATH;
                    PLAYS(m, ROBOT_ANIM_WALKS, scale_ticks(10))
                }
                if (ROBOT_TURNS_TO_TARGET()) {
                    break;
                }
                /* It goes on to shoot. BUG (assumed): it does in the other case too, as nothing changes the state. */
                if (ROBOT_IS_NEAR(distance, vars->sight_now, 10.0f) && FastDecTimer(&vars->shoot_timer) &&
                    FastDiffRots(m->rot.z, YAW_TO_TARGET(m, target)) < DEG(5) && m->visible != 0) {
                    break;
                }
                if (ROBOT_IS_NEAR(distance, 3.5f, 3.0f)) {
                    ROBOT_STARTS_STRIKE()
                }
            } else if (ROBOT_IS_NEAR(distance, 3.5f, 3.0f)) {
                if (ROBOT_TURNS_TO_TARGET()) {
                    break;
                }
                ROBOT_STARTS_STRIKE()
            } else if (ROBOT_IS_NEAR(distance, vars->flee_distance, 10.0f)) {
                ROBOT_WALKS_TO_NEXT_POINT(;)
            }
            break;
        }
        /* Hits in the frames 25 to 31. Then it walks to another point. */
        case ROBOT_STRIKES: {
            {
                float hand[4];
                HitInfo hit;
                float frame;
                float yaw;
                frame = get_moby_anim_frame(m);
                yaw = YAW_TO_TARGET(m, target);
                MobySpringTurn(m, yaw, &vars->turn_velocity, 0.03f, 0.3f, 0.3f);
                moby_point_position(m, 0, hand);
                if (25.0f <= frame && frame <= 31.0f && absolute_float(m->pos.z - target.pos.f[2]) < 2.0f &&
                    vec_distance_xy(&m->pos, &target) < 3.5f &&
                    FastDiffRots(YAW_TO_TARGET(m, target), m->rot.z) < DEG(15)) {
                    hit.source = m;
                    hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
                    hit.damage = 1.0f;
                    hit.push.f[0] = FastCos(m->rot.z) * 0.2f;
                    hit.push.f[1] = FastSin(m->rot.z) * 0.2f;
                    hit.push.f[2] = 0.0f;
                    vec_set_length_xy(&hit.push, &hit.push, 1.0f);
                    hit.push.f[2] = 1.0f;
                    hit.push.f[3] = HIT_PUSH_MARK;
                    hit.kind = HIT_KIND_WRENCH;
                    hit.strength = 1;
                    hit.source_class = *(unsigned short *)&m->oclass;
                    if (target.moby != 0) {
                        record_moby_hit(target.moby, &hit);
                    }
                } else if (m->anim_flags & MOBY_ANIM_LOOPED) {
                    ROBOT_WALKS_TO_NEXT_POINT(ELSE_STANDS_STILL)
                }
            }
            break;
        }
        /* Walks to its point. There it walks on when the target is near, else it stands. */
        case ROBOT_WALKS: {
            PathWalk *path = &vars->path;
            if (vars->runs_path != 0) {
                m->state = ROBOT_RUNS_PATH;
                break;
            }
            if (try_start_rocket_robot_turn(
                    YAW_TO(m, path->path->points[path->point].x, path->path->points[path->point].y), m, &target)) {
                break;
            }
            if (!(walk_moby_to_place(m, &vars->walk, &path->path->points[path->point], &vars->info.velocity) &
                  WALK_IS_THERE)) {
                break;
            }
            if (ROBOT_IS_NEAR(distance, vars->flee_distance, 10.0f)) {
                ROBOT_WALKS_TO_NEXT_POINT(ELSE_STANDS_STILL)
            } else {
                ROBOT_STANDS_STILL()
                ROBOT_TURNS_TO_TARGET();
            }
            break;
        }
        /* Walks from point to point, and stands at the end. */
        case ROBOT_RUNS_PATH: {
            {
                PathWalk *path = &vars->path;
                float near[4];
                int nearest;
                float part;
                find_nearest_path_point(path->path, &m->pos, near, &nearest, &part, 0, 999.0f, 5.0f, 0.0f);
                if (path->point < nearest) {
                    path->point = nearest;
                }
                if (!(walk_moby_to_place(m, &vars->walk, &path->path->points[path->point], &vars->info.velocity) &
                      WALK_IS_THERE)) {
                    break;
                }
                if (path->point < path->path->count - 1) {
                    path->point++;
                } else {
                    ROBOT_STANDS_STILL()
                    ROBOT_TURNS_TO_TARGET();
                }
            }
            break;
        }
        /* Comes in along its entry path. At the end it holds its dog, or stands. */
        case ROBOT_COMES_IN: {
            {
                LevelPath *path = kerwan_paths[vars->entry_path];
                float near[4];
                int nearest;
                float part;
                find_nearest_path_point(path, &m->pos, near, &nearest, &part, 0, 999.0f, 5.0f, 0.0f);
                if (vars->entry_point < nearest) {
                    vars->entry_point = nearest;
                }
                if (!(walk_moby_to_place(m, &vars->walk, &path->points[vars->entry_point], &vars->info.velocity) &
                      WALK_IS_THERE)) {
                    break;
                }
                if (vars->entry_point < path->count - 1) {
                    vars->entry_point++;
                } else {
                    vars->entry_path = -1;
                    ROBOT_STANDS_STILL()
                    if (vars->dog != -1) {
                        MobyBlendAnimation(m, ROBOT_ANIM_STANDS, 0, scale_ticks(10));
                        m->state = ROBOT_HOLDS_DOG;
                    } else {
                        ROBOT_TURNS_TO_TARGET();
                    }
                }
            }
            break;
        }
        /* Thrown by a hit that did not kill. When that is over it walks to another point. It falls when it is more
           than 5 above the ground, and bursts when it is lost. */
        case ROBOT_IS_THROWN: {
            int flags;
            float ground;
            if (vars->knock.phase != KNOCK_ON_GROUND) {
                flags = step_moby_motion(m, &vars->knock);
            } else {
                m->anim_speed = 1.0f;
                flags = (m->anim_flags << 5) & KNOCK_ANIM_ENDED; /* MOBY_ANIM_LOOPED moved to that bit */
            }
            vars->entry_path = -1;
            if (flags & KNOCK_ANIM_ENDED) {
                ROBOT_WALKS_TO_NEXT_POINT(ELSE_STANDS_STILL)
            } else if (m->pos.z < 5.0f || (flags & KNOCK_NEVER)) {
                ROBOT_BURSTS(0, vars->path.path->points, return;)
            }
            m->pos.z = m->pos.z + 2.0f;
            ground = probe_ground_height_under_water(&m->pos);
            m->pos.z = m->pos.z - 2.0f;
            if (ground + 5.0f < m->pos.z) {
                Moby_PlaySound(10, 33, m);
                MobyBlendAnimation(m, ROBOT_ANIM_FALLS, 0, scale_ticks(10));
                m->state = ROBOT_FALLS;
            }
            break;
        }
        /* Falls without an end, and bursts below 5. */
        case ROBOT_FALLS: {
            {
                Knockback *knock = &vars->knock;
                float from[4];
                float to[4];
                float speed;
                float goal;
                knock->velocity.f[2] = knock->velocity.f[2] - knock->gravity;
                speed = vector_length_xy(knock);
                goal = 0.0f;
                if (knock->phase != KNOCK_ON_GROUND) {
                    goal = knock->end_speed;
                }
                ApproachValue(&speed, goal, knock->drag);
                vec_set_length_xy(knock, knock, speed);
                qcopy(from, &m->pos);
                from[2] += knock->height;
                FastVecAdd(&m->pos, &m->pos, knock);
                qcopy(to, &m->pos);
                to[2] += knock->height;
                /* BUG: a length against a radius in 1024ths, so this line test never happens. */
                if (FastVecLength(knock) > (float)knock->radius) {
                    coll_line(from, to, COLL_SOLID, m, 0);
                    qcopy(to, kerwan_coll_hit_point);
                }
                if (coll_sphere(to, IntToFloat(knock->radius) * 0.0009765625f, COLL_SOLID, m)) {
                    qcopy(&m->pos, kerwan_coll_resolved_pos);
                    m->pos.z = from[2] + knock->velocity.f[2] - knock->height;
                }
                if (m->pos.z < 5.0f) {
                    ROBOT_BURSTS(512, vars->path.path->points, return;)
                }
            }
        }
            /* fall through: its animation is none of these two, so nothing happens there */
        case ROBOT_TURNS:
            switch (m->next_seq) {
                case ROBOT_ANIM_WALKS:
                    MobySpringTurn(m, vars->goal_yaw, &vars->turn_velocity, 0.09f, 0.27f, 0.15f);
                    ROBOT_ENDS_TURN(m->anim_speed = 1.0f;)
                    break;
                case ROBOT_ANIM_TURNS:
                    MobySpringTurn(m, vars->goal_yaw, &vars->turn_velocity, 0.01f, 0.3f, 0.2f);
                    ROBOT_ENDS_TURN(;)
                    break;
            }
            break;
        /* Thrown by the last hit. It bursts when that is over. */
        case ROBOT_DIES: {
            int flags = step_moby_motion(m, &vars->knock);
            float ground;
            vars->air_frames++;
            ground = probe_ground_height_under_water(&m->pos);
            /* Still high up: it calls out once. */
            if ((flags & KNOCK_IS_OVER) && ground + 5.0f < m->pos.z && m->command != ROBOT_HAS_CALLED) {
                Moby_PlaySound(10, 0, m);
                m->command = ROBOT_HAS_CALLED;
            }
            m->flags &= ~MOBY_IS_TARGET;
            if (flags & KNOCK_HIT_GROUND) {
                vars->air_frames = 0;
            }
            if (flags & KNOCK_IS_OVER) {
                ROBOT_BURSTS(0, vars->path.path->points, return;)
            }
            if (m->pos.z < 5.0f) {
                ROBOT_IS_GONE(0, vars->path.path->points, return;)
            }
            break;
        }
        /* Out of sight at the start of its path. */
        case ROBOT_IS_HIDDEN: {
            PathWalk *path = &vars->path;
            PLAYS(m, ROBOT_ANIM_STANDS, scale_ticks(10))
            m->flags &= ~MOBY_IS_TARGET;
            *(Quad *)&m->pos = *(Quad *)path->path->points;
            HIDE_ROBOT(m)
            break;
        }
        /* Back at the start of its path with full health, but not after the mission. */
        case ROBOT_COMES_BACK:
            if (MISSION_OF_ROBOT(m) == MISSION_DONE) {
                DeleteMoby(m);
                return;
            }
            m->collision = m->pclass->collision;
            m->flags = (m->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
            vars->info.health = IntToFloat(vars->info.max_health);
            qcopy(&m->pos, vars->path.path->points);
            m->state = ROBOT_STANDS;
            break;
    }
    if (m->visible != 0) {
        if (fast_vec_dist(&m->pos, kerwan_camera_pos) < 36.0f) {
            set_ground_height_band(m);
        }
    }
    {
        int number = vars->ground;
        Moby *ground;
        if (number == -1 || (ground = &kerwan_mobys[number]) == 0 || ground->state == MOBY_FREE ||
            ground->state == MOBY_DELETED) {
            vars->ground = -1;
        }
    }
    /* What it stands on takes it along. When that is a carriage, so does it with every point of its path. (821) is not
       in this level. */
    if (vars->ground != -1) {
        {
            float turned[4];
            Moby *mobys;
            Moby *ground;
            PathWalk *path;
            int i;
            *(Quad *)turned = 0;
            mobys = kerwan_mobys;
            ground = &mobys[vars->ground];
            path = &vars->path;
            /* 821: no level has it. */
            if (ground->oclass == 821 || ground->oclass == MOBY_CLASS_METROPOLIS_TRAIN_CARRIAGE) {
                for (i = 0; i < path->path->count; i++) {
                    float point_rot[4];
                    *(Quad *)point_rot = 0;
                    RotateWithMoby(m, ground, &path->path->points[i], point_rot, &path->path->points[i], point_rot);
                }
            }
            RotateWithMoby(m, ground, &m->pos, &m->rot, &m->pos, turned);
            m->rot.z = turned[2];
        }
    }
    /* Down to the ground, faster and faster; and it falls when that is more than 5 below. */
    if (!(m->state >= ROBOT_FALLS && m->state <= ROBOT_IS_HIDDEN)) {
        float ground;
        if (m->state == ROBOT_IS_THROWN) {
            vars->walk.fall_speed = 0.0f;
        } else {
            vars->walk.fall_speed = vars->walk.fall_speed + g_frame_time_sq * 9.8f;
        }
        m->pos.z = m->pos.z - (vars->walk.fall_speed - 2.0f);
        ground = probe_ground_height(&m->pos, 0, 0.5f);
        m->pos.z = m->pos.z - 2.0f;
        if (m->pos.z < ground) {
            CollisionHit *hit = &kerwan_coll_hit;
            if (hit->moby != 0 && get_moby_ride((void *)hit->moby) != 0) {
                vars->ground = (Moby *)hit->moby - kerwan_mobys;
            } else if (vars->ground != -1) {
                short oclass = kerwan_mobys[vars->ground].oclass;
                if (oclass != 821 && oclass != MOBY_CLASS_METROPOLIS_TRAIN_CARRIAGE) {
                    vars->ground = -1;
                }
            }
            m->pos.z = ground;
            vars->walk.fall_speed = 0.0f;
            /* Nothing uses the result: it does not lean with what it stands on. */
            if (vars->ground != -1) {
                float normal[4];
                float rot[4];
                *(Quad *)normal = *(Quad *)kerwan_coll_hit_normal;
                *(Quad *)rot = *(Quad *)&m->rot;
                axis_angle_rotation_to_euler(normal, rot, m->rot.z);
            }
        } else if (ground + 5.0f < m->pos.z) {
            MobyBlendAnimation(m, ROBOT_ANIM_FALLS, 0, scale_ticks(10));
            m->state = ROBOT_FALLS;
            clear_vector(&vars->knock);
            vars->knock.velocity.f[2] = -vars->walk.fall_speed;
            vars->knock.gravity = g_frame_time_sq * 19.6f;
        }
    }
    /* More than 10 below its path, it is lost. */
    if (vars->is_statue == 0) {
        if (vec_distance_xy(&m->pos, kerwan_camera_pos) < 70.0f && (kerwan_frame_count & 7) == vars->slot) {
            PathWalk *path = &vars->path;
            float near[4];
            int nearest;
            float part;
            find_nearest_path_point(path->path, &m->pos, near, &nearest, &part, 0, 999.0f, 5.0f, 0.0f);
            if (m->pos.z < 5.0f || m->pos.z < near[2] - 10.0f) {
                ROBOT_BURSTS(512, path->path->points, ;)
            }
        }
    }
}

extern f32 rocket_robot_hit_height SDATA(rocket_robot_hit_height);
extern f32 rocket_robot_hit_distance SDATA(rocket_robot_hit_distance);
extern f32 rocket_robot_hit_drag SDATA(rocket_robot_hit_drag);

#define THROW_DISTANCE rocket_robot_hit_distance
#define THROW_DRAG rocket_robot_hit_drag
#define THROW_HEIGHT rocket_robot_hit_height

/* The numbers of a throw of a robot that goes `far` and `high`: `fall` is its gravity, per second. The time in the air
   is twice the speed up divided by the gravity; the speed over the ground is the distance by that time, and half of
   what the drag takes from it. */
#define THROW_RISE_SPEED(high, fall) square_root(2.0f * (high) * (g_frame_time_sq * (fall)))
#define THROW_SPEED(far, high, fall)                                                            \
    (far / (2.0f * square_root(2.0f * high * vars->knock.gravity) / (g_frame_time_sq * fall)) + \
     THROW_DRAG * g_frame_time_sq * 0.5f * (2.0f * THROW_RISE_SPEED(high, fall) / (g_frame_time_sq * fall)))

/* Throws it with one animation, which is at `top` at the highest point and at `land` when it lands. */
#define THROW_ROBOT(anim, flags, top, land)              \
    InitKnockback(m, &vars->knock, yaw, anim, 5, flags); \
    vars->knock.top_anim_time = top;                     \
    vars->knock.land_anim_time = land;
#define THROW_ROBOT_GETS_PUSH(high, fall)                  \
    vars->knock.rise_speed = THROW_RISE_SPEED(high, fall); \
    vars->knock.flags = 9;                                 \
    vars->knock.unk_3D = 0;                                \
    *(Quad *)push = hit->push.q;                           \
    split_hit_push(push, &yaw, &vars->knock.speed, &vars->knock.rise_speed);

/* A hit on a robot: it loses health and flies away from where the hit came from, or from the hero when that is what
   they have in the hand. Also keeps its sight: 5 further for 240 ticks after a Taunter called it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/00292578.c, FUN_L03_002c95a8. */
void update_rocket_robot_hit_reaction(Moby *m) {
    float push[4];
    int result;
    float damage;
    float yaw;
    RobotVars *vars;
    struct HitMessage *hit;
    Moby *source;
    int response;

    damage = 0.0f;
    vars = (RobotVars *)m->pvars;
    if (vars->info.taunter != 0) {
        vars->info.taunter = 0;
        vars->alarm_timer = scale_ticks(240);
    }
    if (FastDecTimer(&vars->alarm_timer)) {
        vars->sight_now = vars->sight;
    } else {
        vars->sight_now = vars->sight + 5.0f;
    }
    hit = (struct HitMessage *)MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (hit != 0 && result != HIT_RESULT_NONE && m->state != ROBOT_DIES) {
        source = (Moby *)hit->source;
        if (source != 0) {
            if (source != g_hero.items[0].moby) {
                yaw = fast_atan2(m->pos.x - source->pos.x, m->pos.y - source->pos.y);
            } else {
                yaw = fast_atan2(m->pos.x - g_hero.motion.pos.f[0], m->pos.y - g_hero.motion.pos.f[1]);
            }
        } else {
            yaw = fast_atan2(m->pos.x - g_hero.motion.pos.f[0], m->pos.y - g_hero.motion.pos.f[1]);
        }
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        switch (response) {
            case HIT_AGAIN_WEAK_SHOT:
            case HIT_AGAIN:
                vars->fade.color[0] = 120;
                break;
            case HIT_DROPS:
                vars->fade.color[0] = 120;
                vars->knock.gravity = g_frame_time_sq * 80.0f;
                vars->knock.speed = THROW_SPEED(THROW_DISTANCE, THROW_HEIGHT, 80.0f) * 0.5f;
                THROW_ROBOT_GETS_PUSH(THROW_HEIGHT, 80.0f)
                /* It turns its back to where it flies if it does not look away from there already. */
                if (FastDiffRots(m->rot.z, yaw) < DEG(60)) {
                    m->rot.z = FastAddRots(yaw, DEG(180));
                }
                InitKnockback(m, &vars->knock, yaw, ROBOT_ANIM_DROPS, 5, 0);
                MobySetAnimation(m, ROBOT_ANIM_DROPS, 5);
                vars->knock.top_anim_time = 14.0f;
                vars->knock.land_anim_time = 28.0f;
                m->state = ROBOT_IS_THROWN;
                Moby_PlaySound(1, 0, m);
                break;
            case HIT_THROWS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                vars->fade.color[0] = 120;
                vars->knock.gravity = g_frame_time_sq * 80.0f;
                vars->knock.drag = THROW_DRAG * g_frame_time_sq;
                vars->knock.speed = THROW_SPEED(THROW_DISTANCE, THROW_HEIGHT, 80.0f);
                THROW_ROBOT_GETS_PUSH(THROW_HEIGHT, 80.0f)
                THROW_ROBOT(ROBOT_ANIM_DROPS, 0, 6.0f, 13.0f)
                m->state = ROBOT_IS_THROWN;
                Moby_PlaySound(1, 0, m);
                break;
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
                vars->fade.color[0] = 120;
                vars->knock.gravity = g_frame_time_sq * 80.0f;
                vars->knock.drag = THROW_DRAG * g_frame_time_sq;
                vars->knock.speed = THROW_SPEED(THROW_DISTANCE, THROW_HEIGHT, 80.0f);
                THROW_ROBOT_GETS_PUSH(THROW_HEIGHT, 80.0f)
                THROW_ROBOT(ROBOT_ANIM_THROWN_UP, KNOCK_BLEND_SLOTS, 5.0f, 10.0f)
                m->state = ROBOT_IS_THROWN;
                Moby_PlaySound(1, 0, m);
                break;
            case HIT_KILLS:
                vars->knock.gravity = g_frame_time_sq * 40.0f;
                vars->knock.drag = THROW_DRAG * g_frame_time_sq;
                vars->knock.speed = THROW_SPEED(3.0f, 2.0f, 40.0f);
                THROW_ROBOT_GETS_PUSH(2.0f, 40.0f)
                THROW_ROBOT(ROBOT_ANIM_DIES, KNOCK_BLEND_SLOTS, 10.0f, 20.0f)
                vars->knock.end_speed = 2.0f * g_frame_time;
                vars->air_frames = 0;
                m->flags &= ~MOBY_IS_TARGET;
                vars->fade.color[0] = 250;
                m->state = ROBOT_DIES;
                Moby_PlaySound(3, 0, m);
                PLAYS(m, ROBOT_ANIM_DIES, scale_ticks(6))
                break;
        }
        StartColorFade(m, &vars->fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->fade);
}

/* Chooses the point of its path that a robot flees to: of the points less than 90 degrees from the way to the target,
   the one furthest to the side; of the others, one that is at least 16 from the target, the nearer the better, or else
   the furthest one. It looks at them in the order of the path, and takes what is better than the last choice.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/00292578.c, FUN_L03_002c9ca0. */
void PickNextPathNode(Moby *m) {
    TargetLock target;
    float near[4];
    float point[4];
    int nearest;
    float distance;
    RobotVars *vars;
    PathWalk *path;
    int best;
    float best_angle;
    float best_distance;
    float angle;

    vars = (RobotVars *)m->pvars;
    best = 0;
    best_angle = 0.0f;
    path = &vars->path;
    best_distance = best_angle;
    FindNearestTargetMoby(m, vars->sight_now, &target);
    nearest = path->point;
    find_nearest_path_point(path->path, &m->pos, near, &nearest, &distance, 0, 999.0f, 5.0f, 0.0f);
    path->point = 0;
    do {
        if (path->point != nearest) {
            qcopy(point, &path->path->points[path->point]);
            angle = YAW_TO(m, point[0], point[1]);
            angle = FastDiffRots(angle, YAW_TO_TARGET(m, target));
            distance = fast_vec_dist(&target, point);
            if (angle < DEG(90)) {
                if (best_angle < angle) {
                    best = path->point;
                    best_distance = distance;
                    best_angle = angle;
                }
            } else if ((distance >= 16.0f && (distance < best_distance || best_distance < 16.0f)) ||
                       (distance < 16.0f && best_distance < distance)) {
                best = path->point;
                best_distance = distance;
                best_angle = angle;
            }
        }
    } while ((path->point = (path->point + path->path->count + path->state) % path->path->count) != 0);
    path->point = best;
}
