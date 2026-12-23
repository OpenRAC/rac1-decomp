/* Level 14 (Oltanis), the first part of its own code. What the player sees of it: docs/game/oltanis.md.
   The list of classes says which function runs each frame for which moby (docs/game/mobys.md):

     class  update function                    what it is
     8      blarg_heavy_interceptor_update     flying searchlight, which wakes a group of turrets
     30     machinegun_turret_update           machine-gun turret; its bolt is moby 681 (wind_lightning_and_taxi.c)
     31     hovertank_update                  hovertank, which throws bombs (moby 1193, bolt_thief_and_path_cameras.c)
     81     hovertank_piece_update               burning piece of a hovertank
     211    rail_racer_update               robot that chases the hero on the grind rails
     309    tilting_platform_update            platform that leans towards the hero
     386    rail_electricity_update          electricity across the grind rails (moves in ribbon_effects.c)
     903    path_platform_update_l14             platform between the ends of a path

   The two cameras of the race (bolt_thief_and_path_cameras.c) send the rail robots off and let them
   shoot.

   Times are in ticks of 1/60 second; scale_ticks makes frames of them. The numbers after the declarations are the
   values in the PAL game.

   In this file, in order:
     Platform that goes along a path (moby 903): path_platform_update_l14
     Heavy interceptor: a flying searchlight that calls turrets (moby 8): blarg_heavy_interceptor_update
     Machine-gun turret (moby 30): machinegun_turret_update
     Hovertank that throws bombs (moby 31): hovertank_update
     Burning piece of a hovertank (moby 81): hovertank_piece_update
     Robots that chase the hero on the grind rails (moby 211): rail_racer_update
     Platform that leans towards the hero (moby 309): tilting_platform_update
     Electricity across the grind rails (moby 386): rail_electricity_update */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "data/level_14.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "asm_functions/level_14.h"
#include "overlays/shared/plasmabot.h"
#include "overlays/l14_oltanis/wind_lightning_and_taxi.h"
#include "overlays/l14_oltanis/bolt_thief_and_path_cameras.h"
#include "overlays/l14_oltanis/ribbon_effects.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/hero_state.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/moby_ride.h"
#include "structs/manipulator.h"
#include "structs/color_fade.h"
#include "structs/voice.h"
#include "structs/path.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/world_quad.h"
#include "structs/cuboid.h"
#include "structs/point_light.h"
#include "structs/camera.h"
#include "structs/level_rail.h"
#include "pvars/rail_electricity.h"
#include "enums/ground_type.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/draw_lists.h"

extern Hero g_hero;
extern Vec4 hero_pos; /* Hero.motion.pos */

#define VOICE_ROW_SIZE 112 /* of voice_pool, structs/voice.h */
/* Stops a voice if it still plays a sound of this moby. */
#define STOP_VOICE_OF(moby, voice)                                                                   \
    if ((voice) != -1) {                                                                             \
        VoicePoolRow *row = (VoicePoolRow *)((u8 *)VIA_BASE(voice_pool) + (voice) * VOICE_ROW_SIZE); \
        if (row->owner == (moby) && row->state != VOICE_FREE) {                                      \
            Sound_StopSlot(voice);                                                                   \
        }                                                                                            \
    }

/* The last point of a path */
#define LAST_POINT(path) ((path)->points[(path)->count - 1])

/* ---- Platform that goes along a path (moby 903) ---- */

/* Rides between the ends of its path: when the hero steps on it, or to the end that is nearer to the hero. */
typedef struct PathMoverVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s8 starts_at_first; /* 0xA0 the PLATFORM_WAITS_* it starts with; 1 in both */
    u8 pad_A1[3];
    f32 t; /* 0xA4 how far along the path it is, 0 to 1 */
    f32 speed; /* 0xA8 of t, per frame */
    f32 target_speed; /* 0xAC */
    f32 travel_time; /* 0xB0 seconds */
    s32 path; /* 0xB4 */
    s16 may_go; /* 0xB8 the hero was away from it since it stopped, so stepping on it starts it */
    s16 wait; /* 0xBA frames before may_go can be set, or while it does not move */
    f32 rise; /* 0xBC how far it went up in the last frame */
    s32 power_cuboid; /* 0xC0 it stands still until the hero was in there; -1 none, or done */
    s32 voice; /* 0xC4 */
    s32 lets_jump; /* 0xC8 0: the hero on it cannot jump while it moves; 1 in both */
    s32 show_cuboid; /* 0xCC hidden until the hero is in there; -1 none, or done */
    Vec3f velocity; /* 0xD0 of the spring that moves it */
} PathMoverVars;

/* Moby.command */
enum PlatformCommand { PLATFORM_WAITS_AT_LAST = 0, PLATFORM_WAITS_AT_FIRST = 1, PLATFORM_MOVES = 2 };

extern char hero_globals_base[];
extern LevelPath *oltanis_paths[];
extern LevelState oltanis_checkpoint_level_state;

extern int g_current_level_index MACRO_ADDR;

extern float g_frame_time MACRO_ADDR;

extern int truncate_float_to_s32(float);

void ease_path_mover_to_endpoint(struct Moby *moby);

extern s32 level_moby_killed[][64]; /* a bit for each save id */

/* Platform. It waits at one end of its path until the hero steps on it, or is nearer to the other end; then it goes
   there. With a power cuboid it does so only once the hero was in there: that is remembered in the killed bit of the
   moby, for good. Between the points it goes in straight lines, and a spring rounds that off. */
void path_platform_update_l14(struct Moby *m) {
    PathMoverVars *vars = (PathMoverVars *)m->pvars;
    LevelPath *path;
    Vec4 old_pos;
    Vec4 moved;
    Vec4 step;
    Vec4 goal;
    s32 has_power = 0;

    if (vars->path == -1) {
        return;
    }
    path = oltanis_paths[vars->path];
    if (vars->show_cuboid != -1) {
        if (is_point_in_cuboid(&g_hero.motion.pos, vars->show_cuboid) == 0) {
            m->update_dist = 255;
            m->collision = 0;
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            return;
        }
        if (vars->show_cuboid != -1 && is_point_in_cuboid(&g_hero.motion.pos, vars->show_cuboid)) {
            m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            m->collision = m->pclass->collision;
            vars->show_cuboid = -1;
        }
    }
    {
        u16 id;

        if (vars->power_cuboid == -1 || is_point_in_cuboid(&g_hero.motion.pos, vars->power_cuboid) ||
            oltanis_checkpoint_level_state.collected[(s16)(id = m->save_id)] != 0 ||
            (level_moby_killed[g_current_level_index][(s16)id >> 5] >> (id & 0x1F)) & 1) {
            if (vars->power_cuboid != -1) {
                level_moby_killed[g_current_level_index][(s16)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
                oltanis_moby_killed[(s16)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
                vars->power_cuboid = -1;
            }
            has_power = 1;
        }
    }
    qcopy(&old_pos, &m->pos);
    FastDecTimer(&vars->wait);
    if (m->state == MOBY_STARTS) {
        f32 t;
        Vec4A *points;

        vars->info.weight = 4;
        vars->info.flags = MOBY_INFO_LEDGE | 4;
        *(s32 *)&vars->info.health = 0; /* KEPT: 0.0f gives other code */
        vars->info.max_health = 0;
        t = 0.0f;
        if ((m->command = vars->starts_at_first) == PLATFORM_WAITS_AT_LAST) {
            t = 1.0f;
        }
        vars->t = t;
        points = path->points;
        /* KEPT: the unsigned index keeps retail's (count - 1) << 4; a signed one folds the -1 into the pointer */
        qcopy(&m->pos, truncate_float_to_s32(t) ? &points[(u32)(path->count - 1)] : points);
        vars->wait = 0;
        vars->speed = 0.0f;
        vars->rise = 0.0f;
        m->state = MOBY_RUNS;
        m->update_dist = 255;
        m->draw_dist = 255;
        vars->voice = -1;
    }
    switch (m->command) {
        case PLATFORM_WAITS_AT_LAST:
            if (has_power) {
                f32 far;

                if ((vars->may_go != 0 && is_hero_on_moby(m)) ||
                    (far = fast_vec_dist(&g_hero.motion.pos, &path->points[path->count - 1]),
                     fast_vec_dist(&g_hero.motion.pos, &path->points[0]) < far)) {
                    m->command = PLATFORM_MOVES;
                    vars->target_speed = -1.0f / scale_frames(vars->travel_time * 60.0f);
                    vars->may_go = 0;
                }
            }
            break;
        case PLATFORM_WAITS_AT_FIRST:
            if (has_power) {
                f32 near;

                if ((vars->may_go != 0 && is_hero_on_moby(m)) ||
                    (near = fast_vec_dist(&g_hero.motion.pos, &path->points[0]),
                     fast_vec_dist(&g_hero.motion.pos, &path->points[path->count - 1]) < near)) {
                    m->command = PLATFORM_MOVES;
                    vars->target_speed = 1.0f / scale_frames(vars->travel_time * 60.0f);
                    vars->may_go = 0;
                }
            }
            break;
        case PLATFORM_MOVES:
            if (vars->lets_jump == 0 && is_hero_on_moby(m)) {
                g_hero.jump_lock_timer = 4;
                g_hero.carried_timer = 4;
            }
            /* It stands still for half a second when it goes down onto the hero. */
            if (vars->wait != 0 || (vars->rise < 0.0f && vec_distance_xy(&m->pos, &g_hero.motion.pos) < 2.0f &&
                                    absolute_float(g_hero.motion.pos.f[2] - m->pos.z) < 4.0f &&
                                    m->pos.z - g_hero.motion.pos.f[2] > 1.0f)) {
                s32 voice;

                if (vars->wait == 0) {
                    vars->wait = scale_ticks(30);
                }
                voice = vars->voice;
                vars->speed = 0.0f;
                STOP_VOICE_OF(m, voice)
                vars->voice = -1;
            } else {
                s32 i;
                f32 frac;
                f32 fi;
                Vec4A *from;

                if (!voice_is_playing(m, vars->voice)) {
                    vars->voice = Moby_PlaySound(0, VOICE_LOOPS, m);
                }
                vars->speed += vars->target_speed * g_frame_time;
                if (absolute_float(vars->speed) > absolute_float(vars->target_speed)) {
                    vars->speed = vars->target_speed;
                }
                vars->t = vars->t + vars->speed;
                if (0.5f < absolute_float(vars->t - 0.5f)) {
                    s32 voice;

                    if (0.0f < vars->target_speed) {
                        m->command = PLATFORM_WAITS_AT_LAST;
                        vars->t = 1.0f;
                    } else {
                        m->command = PLATFORM_WAITS_AT_FIRST;
                        vars->t = 0.0f;
                    }
                    vars->speed = 0.0f;
                    vars->wait = scale_ticks(15);
                    voice = vars->voice;
                    STOP_VOICE_OF(m, voice)
                    vars->voice = -1;
                }
                frac = IntToFloat(path->count - 1);
                i = truncate_float_to_s32(frac * vars->t);
                frac = IntToFloat(path->count - 1);
                fi = IntToFloat(i);
                frac *= vars->t;
                frac -= fi;
                if (i == path->count - 1) {
                    qcopy(&goal, &path->points[i]);
                } else {
                    from = &path->points[i];
                    FastVecSub(step.f, &path->points[i + 1], from);
                    FastVecScale(step.f, step.f, frac);
                    FastVecAdd(goal.f, step.f, from);
                }
                Spring(&m->pos.x, goal.f[0], &vars->velocity.x, 0.005f, 0.2f, 0.0f);
                Spring(&m->pos.y, goal.f[1], &vars->velocity.y, 0.005f, 0.2f, 0.0f);
                Spring(&m->pos.z, goal.f[2], &vars->velocity.z, 0.005f, 0.2f, 0.0f);
                vars->rise = m->pos.z - old_pos.f[2];
            }
            break;
    }
    if (m->command != PLATFORM_MOVES) {
        ease_path_mover_to_endpoint(m);
    }
    FastVecSub(moved.f, &m->pos.x, old_pos.f);
    get_moby_ride_from_poses(&vars->ride, moved.f, &m->rot.x, &m->rot.x);
    /* The hero has to leave it before stepping on it starts it again. */
    if (!is_hero_on_moby(m)) {
        if (2.0f < vec_distance_xy(&m->pos, &g_hero.motion.pos)) {
            if (vars->wait == 0) {
                vars->may_go = 1;
            }
        }
    }
}

/* While it waits: springs to the end of the path where it is. */
void ease_path_mover_to_endpoint(struct Moby *moby) {
    PathMoverVars *vars = (PathMoverVars *)moby->pvars;
    float goal[4];
    LevelPath *path = oltanis_paths[vars->path];

    if (vars->t > 0.5f) {
        qcopy(goal, &LAST_POINT(path));
    } else {
        qcopy(goal, &path->points[0]);
    }
    Spring(&moby->pos.x, goal[0], &vars->velocity.x, 0.005f, 0.2f, 0.0f);
    Spring(&moby->pos.y, goal[1], &vars->velocity.y, 0.005f, 0.2f, 0.0f);
    Spring(&moby->pos.z, goal[2], &vars->velocity.z, 0.005f, 0.2f, 0.0f);
}

/* ---- Heavy interceptor: a flying searchlight that calls turrets (moby 8) ---- */

/* It flies round its patrol path while the light runs along its aim path, both in step. */
typedef struct HeavyInterceptorVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    s32 turret_group; /* 0x70 the turrets it calls */
    s32 patrol_path; /* 0x74 that the body flies */
    s32 aim_path; /* 0x78 of the light on the ground */
    u8 pad_7C[4];
    s32 flee_seg; /* 0x80 where it is on flee_path: the point behind it */
    s32 aim_seg; /* 0x84 the same on aim_path */
    s16 unk_88; /* 0x88 only set to 1 */
    s16 path_loops; /* 0x8A the paths go round; 0: it turns back at their ends */
    f32 flee_along; /* 0x8C metres from flee_seg */
    Vec4A light_pos; /* 0x90 the spot of light */
    Vec4A lamp[3]; /* 0xA0 the axes of the lamp; [0] is where it shines */
    Vec4A lamp_pos; /* 0xD0 */
    Manip yaw_manip; /* 0xE0 of joint 0 */
    Manip pitch_manip; /* 0x120 of joint 1 */
    f32 siren_angle; /* 0x160 */
    f32 beam_fade_step; /* 0x164 0, or 0.5 when half of the next step of the beam's light is done */
    f32 aim_speed; /* 0x168 per frame; the sign changes at the ends of the path */
    f32 aim_path_len; /* 0x16C */
    Vec4A aim_point; /* 0x170 where the light goes */
    Vec3f aim_vel; /* 0x180 */
    struct Moby *target; /* 0x18C what the light found */
    f32 patrol_path_len; /* 0x190 */
    Vec3f pos_vel; /* 0x194 */
    f32 bob_phase; /* 0x1A0 it bobs up and down */
    f32 bob_offset; /* 0x1A4 */
    f32 wobble_a; /* 0x1A8 and rolls: the two angles of that */
    f32 wobble_b; /* 0x1AC */
    f32 heading; /* 0x1B0 */
    s16 heading_timer; /* 0x1B4 until it picks another heading */
    s16 draws_group; /* 0x1B6 1: no interceptor, but what draws the lights of all in its group */
    f32 heading_vel; /* 0x1B8 */
    f32 yaw; /* 0x1BC of the lamp */
    f32 pitch; /* 0x1C0 */
    f32 yaw_vel; /* 0x1C4 */
    f32 pitch_vel; /* 0x1C8 */
    f32 aim_along; /* 0x1CC metres from aim_seg */
    s32 voice; /* 0x1D0 */
    Vec3f siren_pos; /* 0x1D4 */
    Vec4A fall_vel; /* 0x1E0 per frame */
    s16 fall_timer; /* 0x1F0 */
    s16 track_timer; /* 0x1F2 */
    Vec3f spin; /* 0x1F4 per frame, as it falls */
    s16 aiming; /* 0x200 only written */
    s16 locked_on; /* 0x202 the light is on someone: it is red */
    s32 flee_path; /* 0x204 */
    s16 flee_done; /* 0x208 it is at the end of it */
    s16 group_count; /* 0x20A */
    s32 draw_flags; /* 0x20C INTERCEPTOR_DRAWS_* */
    f32 path_start; /* 0x210 how far along its paths it starts, 0 to 1 */
    f32 light_size; /* 0x214 */
    f32 light_pull; /* 0x218 how far the spot is drawn towards the camera */
    f32 unk_21C; /* 0x21C only set to -1 */
} HeavyInterceptorVars;
typedef char heavy_interceptor_vars_size[(0x220 == sizeof(HeavyInterceptorVars)) ? 1 : -1];

/* HeavyInterceptorVars.draw_flags */
#define INTERCEPTOR_DRAWS_BEAM 2
#define INTERCEPTOR_DRAWS_SIREN 8

enum HeavyInterceptorState {
    INTERCEPTOR_STARTS = 0,
    INTERCEPTOR_PATROLS = 1,
    INTERCEPTOR_FINDS = 2, /* one frame: it wakes the turrets */
    INTERCEPTOR_FOLLOWS = 3, /* its light stays on what it found */
    INTERCEPTOR_FLEES = 4, /* along flee_path, until the turrets go down again */
    INTERCEPTOR_COMES_BACK = 5,
    INTERCEPTOR_JOINS_PATROL = 6,
    INTERCEPTOR_DIES = 7,
    INTERCEPTOR_DRAWS_GROUP = 8,
    INTERCEPTOR_FALLS = 9
};

/* Moby.command of the interceptor after a hit of fire: flames come from it */
#define INTERCEPTOR_BURNS 1

/* MobyTargetInfo.morph: 1 lets the Morph-o-Ray change the moby; it sets 2 then and leaves the rest to the moby. */
#define MORPH_ALLOWED 1
#define MORPH_DONE 2

#define INTERCEPTOR_RED 0x7F40407F

/* What the last collision test hit. */
extern struct {
    u8 pad0[24];
    struct Moby *moby; /* 0x18 */
} oltanis_coll_hit;
extern Vec4 oltanis_coll_hit_point; /* and where */

extern struct Moby *g_hero_moby;
extern float oltanis_zero_vector[] MACRO_ADDR;
extern f32 frame_scale MACRO_ADDR;
extern f32 g_frame_scale_sq MACRO_ADDR;
extern VoicePoolRow voice_pool;

/* KEPT: with the declaration of the headers the float goes as a double. Does nothing in this game. */
extern void Profile_Mark_v(void *, float) __asm__("func_001E9768");

void activate_waiting_turrets_in_group(s32 group);
int try_retract_turret_group(int group);
int is_turret_group_activated_or_empty(int group);
void process_blarg_heavy_interceptor_hit_reactions(struct Moby *moby);
void initialize_blarg_heavy_interceptor_paths(struct Moby *moby);
void update_blarg_heavy_interceptor_patrol_aim_point(struct Moby *moby);
void update_blarg_heavy_interceptor_patrol_path_position(struct Moby *moby);
extern void move_heavy_interceptor_on_flee_path(struct Moby *moby, float stiffness, float speed, float direction);
void update_blarg_heavy_interceptor_oscillation_and_patrol_heading(struct Moby *moby);
void flicker_falling_interceptor_beam(struct Moby *moby);
int update_blarg_heavy_interceptor_aim_transforms(struct Moby *moby, int lights);
void scroll_heavy_interceptor_beam_colors(struct Moby *moby);
void draw_heavy_interceptor_group_lights(struct Moby *moby);
int count_moby_group_members(struct Moby *moby);
void draw_heavy_interceptor_lamp_glow(struct Moby *moby);
void draw_heavy_interceptor_light_spot(struct Moby *moby);

/* How it flies */
extern f32 interceptor_cull_radius SDATA(interceptor_cull_radius); /* 4 */
extern s32 blarg_heavy_interceptor_target_tracking_duration_frames_gp
    SDATA(blarg_heavy_interceptor_target_tracking_duration_frames_gp); /* 120 */
extern s32 blarg_heavy_interceptor_death_fall_duration_frames_gp
    SDATA(blarg_heavy_interceptor_death_fall_duration_frames_gp);
extern f32 blarg_heavy_interceptor_death_launch_vector_magnitude_range_start_gp
    SDATA(blarg_heavy_interceptor_death_launch_vector_magnitude_range_start_gp);
extern f32 blarg_heavy_interceptor_death_launch_vector_magnitude_range_end_gp
    SDATA(blarg_heavy_interceptor_death_launch_vector_magnitude_range_end_gp);
extern f32 blarg_heavy_interceptor_death_launch_vertical_velocity_range_start_gp
    SDATA(blarg_heavy_interceptor_death_launch_vertical_velocity_range_start_gp);
extern f32 blarg_heavy_interceptor_death_launch_vertical_velocity_range_end_gp
    SDATA(blarg_heavy_interceptor_death_launch_vertical_velocity_range_end_gp);
extern f32 blarg_heavy_interceptor_death_fall_gravity_gp SDATA(blarg_heavy_interceptor_death_fall_gravity_gp);
extern f32 blarg_heavy_interceptor_death_fall_velocity_retention_factor_gp
    SDATA(blarg_heavy_interceptor_death_fall_velocity_retention_factor_gp);
extern f32 blarg_heavy_interceptor_death_fall_horizontal_drag_speed_threshold_gp
    SDATA(blarg_heavy_interceptor_death_fall_horizontal_drag_speed_threshold_gp);
extern f32 blarg_heavy_interceptor_group_wait_return_path_traversal_speed_gp
    SDATA(blarg_heavy_interceptor_group_wait_return_path_traversal_speed_gp);
extern f32 blarg_heavy_interceptor_group_wait_return_path_position_easing_factor_gp
    SDATA(blarg_heavy_interceptor_group_wait_return_path_position_easing_factor_gp);
extern s32 blarg_heavy_interceptor_patrol_glow_red_gp SDATA(blarg_heavy_interceptor_patrol_glow_red_gp);
extern s32 blarg_heavy_interceptor_patrol_glow_green_gp SDATA(blarg_heavy_interceptor_patrol_glow_green_gp);
extern s32 blarg_heavy_interceptor_patrol_glow_blue_gp SDATA(blarg_heavy_interceptor_patrol_glow_blue_gp);
extern s32 blarg_heavy_interceptor_tracking_and_group_wait_glow_red_gp
    SDATA(blarg_heavy_interceptor_tracking_and_group_wait_glow_red_gp);
extern s32 blarg_heavy_interceptor_tracking_and_group_wait_glow_green_gp
    SDATA(blarg_heavy_interceptor_tracking_and_group_wait_glow_green_gp);
extern s32 blarg_heavy_interceptor_tracking_and_group_wait_glow_blue_gp
    SDATA(blarg_heavy_interceptor_tracking_and_group_wait_glow_blue_gp);
extern f32 l14_blarg_heavy_interceptor_path_easing_error_gain SDATA(l14_blarg_heavy_interceptor_path_easing_error_gain);
extern f32 l14_blarg_heavy_interceptor_path_easing_damping_coefficient
    SDATA(l14_blarg_heavy_interceptor_path_easing_damping_coefficient);

/* Heavy interceptor. One with draws_group set only draws the light of all of them. The others go through these states:
   it flies its patrol path while its light runs along the aim path; when the light touches the hero, a decoy or a
   chicken, it wakes its turrets (INTERCEPTOR_FINDS) and follows that target with the light for 2 seconds, still on the
   patrol path; then it flees along the flee path until it can send its turrets down (try_retract_turret_group), and
   comes back the same way. When its turrets are awake already, or gone, it goes from the patrol to following too;
   without a target it flees at once. The siren and the swaying are the same for following and fleeing.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002ac618. */
void blarg_heavy_interceptor_update(struct Moby *m) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)m->pvars;
    float v[4];
    float w[4];
    int near_seg;
    float near_t;
    int path_seg;
    float path_t;

    /* A chicken now. */
    if (vars->info.morph == MORPH_DONE) {
        vars->draw_flags = 0;
        DeleteMoby(m);
        return;
    }
    if (m->state == INTERCEPTOR_DRAWS_GROUP) {
        scroll_heavy_interceptor_beam_colors(m);
        add_late_draw_callback(draw_heavy_interceptor_group_lights, m);
        return;
    }
    vars->draw_flags = 0;
    if (m->anim_flags & MOBY_ANIM_LOOPED) {
        if (m->seq == m->next_seq) {
            if (m->seq == 2) {
                MobyBlendAnimation(m, 3, 0, 3);
            }
            if (m->seq == 1) {
                MobyBlendAnimation(m, 2, 0, 10);
            }
        }
    }
    process_blarg_heavy_interceptor_hit_reactions(m);
    if (m->state > INTERCEPTOR_STARTS && m->state < INTERCEPTOR_DIES) {
        if (fast_vec_dist(&m->pos, oltanis_camera_pos) < 40.0f) {
            set_ground_height_band(m);
        }
        vars->aiming = 0;
    }
    switch (m->state) {
        /* Once: its values. One without all of its paths and turrets is deleted. */
        case INTERCEPTOR_STARTS:
            ((MobyTargetInfo *)get_moby_target_info_lvl(m))->morph = MORPH_ALLOWED;
            if (vars->draws_group == 1) {
                m->flags = (m->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (u16)~MOBY_IS_TARGET;
                m->collision = 0;
                m->update_dist = 255;
                m->state = INTERCEPTOR_DRAWS_GROUP;
                vars->info.look_range = truncate_float_to_s32(17.0f);
                vars->info.look_height = truncate_float_to_s32(6.0f);
                vars->group_count = count_moby_group_members(m);
                return;
            }
            if (vars->patrol_path == -1 || oltanis_paths[vars->patrol_path]->count == 0 || vars->aim_path == -1 ||
                oltanis_paths[vars->aim_path]->count == 0 || vars->turret_group < 0 || vars->flee_path == -1 ||
                oltanis_paths[vars->flee_path]->count == 0) {
                DeleteMoby(m);
                return;
            }
            m->shadow_range = 32;
            vars->info.health = 4.0f;
            vars->info.max_health = 4;
            vars->info.weight = 3;
            qcopy(&m->pos, &oltanis_paths[vars->patrol_path]->points[0]);
            qcopy(&vars->aim_point, &oltanis_paths[vars->aim_path]->points[0]);
            initialize_blarg_heavy_interceptor_paths(m);
            vars->unk_88 = 1;
            vars->unk_21C = -1.0f;
            vars->aim_vel.x = vars->aim_vel.y = vars->aim_vel.z = 0.0f;
            vars->pos_vel.x = vars->pos_vel.y = vars->pos_vel.z = 0.0f;
            vars->siren_angle = 0.0f;
            vars->draw_flags = 0;
            vars->beam_fade_step = 0.0f;
            vars->bob_phase = 0.0f;
            vars->bob_offset = 0.0f;
            vars->wobble_a = 0.0f;
            vars->wobble_b = 0.0f;
            vars->heading = m->rot.z;
            vars->heading_timer = 0;
            vars->heading_vel = 0.0f;
            FastMemSet(&vars->yaw_manip, 0, 64);
            FastMemSet(&vars->pitch_manip, 0, 64);
            AttachManipulator(m, 0, &vars->yaw_manip);
            AttachManipulator(m, 1, &vars->pitch_manip);
            vars->pitch_vel = vars->yaw_vel = 0.0f;
            vars->target = 0;
            m->state = INTERCEPTOR_PATROLS;
            m->command = 0; /* it does not burn */
            break;
        /* Flies along the patrol path while its light goes along the aim path. The light finds what it touches with
           two spheres. */
        case INTERCEPTOR_PATROLS: {
            int found;
            int hit;

            m->glow_color = 0xFF000000 | (blarg_heavy_interceptor_patrol_glow_blue_gp << 16) |
                            (blarg_heavy_interceptor_patrol_glow_green_gp << 8) |
                            blarg_heavy_interceptor_patrol_glow_red_gp;
            if (is_turret_group_activated_or_empty(vars->turret_group)) {
                m->state = INTERCEPTOR_FOLLOWS;
                vars->track_timer = scale_ticks(blarg_heavy_interceptor_target_tracking_duration_frames_gp);
            }
            vars->locked_on = 0;
            vars->aiming = 1;
            found = 0;
            hit = update_blarg_heavy_interceptor_aim_transforms(m, 1);
            update_blarg_heavy_interceptor_patrol_aim_point(m);
            update_blarg_heavy_interceptor_patrol_path_position(m);
            update_blarg_heavy_interceptor_oscillation_and_patrol_heading(m);
            if (hit) {
                lerp_vector(v, &vars->light_pos, &vars->lamp_pos, 0.5f);
                qcopy(w, &vars->light_pos);
                Profile_Mark_v(w, vars->light_size * 0.8f);
                Profile_Mark_v(v, vars->light_size * 0.48f);
                if (coll_sphere_mobys(v, vars->light_size * 0.48f, 0, 0, 0) ||
                    coll_sphere_mobys(w, vars->light_size * 0.9f, 0, 0, 0)) {
                    struct Moby *t = oltanis_coll_hit.moby;

                    if (t == g_hero_moby ||
                        (t != 0 && (t->oclass == MOBY_CLASS_DECOY || t->oclass == MOBY_CLASS_MORPHORAY_CHICKEN))) {
                        found = 1;
                        vars->target = oltanis_coll_hit.moby;
                    }
                }
            }
            if (!found) {
                break;
            }
        }
            /* fall through */
        /* One frame: wakes the turrets. */
        case INTERCEPTOR_FINDS: {
            s32 voice = vars->voice;

            STOP_VOICE_OF(m, voice)
            vars->voice = -1;
            activate_waiting_turrets_in_group(vars->turret_group);
            m->state = INTERCEPTOR_FOLLOWS;
            vars->track_timer = scale_ticks(blarg_heavy_interceptor_target_tracking_duration_frames_gp);
            break;
        }
        /* The light follows the target for a while and it stays on the patrol path. Then, or without a target, it
           flees. */
        case INTERCEPTOR_FOLLOWS:
            m->glow_color = 0xFF000000 | (blarg_heavy_interceptor_tracking_and_group_wait_glow_blue_gp << 16) |
                            (blarg_heavy_interceptor_tracking_and_group_wait_glow_green_gp << 8) |
                            blarg_heavy_interceptor_tracking_and_group_wait_glow_red_gp;
            if (vars->target != 0) {
                vars->aiming = 1;
                vars->locked_on = 1;
                update_blarg_heavy_interceptor_aim_transforms(m, 1);
                qcopy(v, &vars->target->pos);
                v[2] += 0.5f;
                qcopy(w, v);
                w[2] -= 4.0f;
                if (coll_line(v, w, COLL_NO_SHAPES | COLL_BOTH_SIDES, 0, 0)) {
                    qcopy(v, &oltanis_coll_hit_point);
                } else {
                    v[2] -= 0.5f;
                }
                Spring(&vars->aim_point.x, v[0], &vars->aim_vel.x, 0.003f, 0.2f, 0.0f);
                Spring(&vars->aim_point.y, v[1], &vars->aim_vel.y, 0.003f, 0.2f, 0.0f);
                Spring(&vars->aim_point.z, v[2], &vars->aim_vel.z, 0.003f, 0.2f, 0.0f);
                update_blarg_heavy_interceptor_patrol_path_position(m);
                if ((s8)vars->target->state < 0 || FastDecTimer(&vars->track_timer)) {
                    vars->flee_along = 0.0f;
                    vars->flee_seg = 0;
                    vars->flee_done = 0;
                    m->state = INTERCEPTOR_FLEES;
                }
            } else {
                vars->flee_seg = 0;
                vars->flee_along = 0.0f;
                vars->flee_done = 0;
                m->state = INTERCEPTOR_FLEES;
            }
            /* fall through */
        /* The siren and the swaying are for the state before too. Fleeing: along the flee path until the turrets can
           go down. */
        case INTERCEPTOR_FLEES:
            m->glow_color = 0xFF000000 | (blarg_heavy_interceptor_tracking_and_group_wait_glow_blue_gp << 16) |
                            (blarg_heavy_interceptor_tracking_and_group_wait_glow_green_gp << 8) |
                            blarg_heavy_interceptor_tracking_and_group_wait_glow_red_gp;
            qcopy(v, &m->pos);
            v[3] = interceptor_cull_radius;
            if (FastBSphereCheck((u8 *)v, IntToFloat(m->draw_dist)) >= 0) {
                float *p;

                moby_point_position(m, 2, w);
                p = &vars->siren_pos.x;
                p[0] = w[0];
                p[1] = w[1];
                p[2] = w[2];
                vars->draw_flags |= INTERCEPTOR_DRAWS_SIREN;
                update_blarg_heavy_interceptor_oscillation_and_patrol_heading(m);
            }
            if (m->state == INTERCEPTOR_FLEES) {
                if (m->next_seq == 0) {
                    MobyBlendAnimation(m, 2, 0, 5);
                }
                move_heavy_interceptor_on_flee_path(
                    m, blarg_heavy_interceptor_group_wait_return_path_position_easing_factor_gp,
                    blarg_heavy_interceptor_group_wait_return_path_traversal_speed_gp, 1.0f);
                if (vars->pitch != 0.0f || vars->yaw != 0.0f) {
                    Spring(&vars->pitch, 0.0f, &vars->pitch_vel, 0.004f, 0.2f, 0.0f);
                    Spring(&vars->yaw, 0.0f, &vars->yaw_vel, 0.004f, 0.2f, 0.0f);
                    if (absolute_float(vars->pitch) < 0.0001f) {
                        vars->pitch = 0.0f;
                    }
                    if (absolute_float(vars->yaw) < 0.0001f) {
                        vars->yaw = 0.0f;
                    }
                    build_axis_rotation_quaternion(&vars->yaw_manip.quat, 2, vars->yaw);
                    build_axis_rotation_quaternion(&vars->pitch_manip.quat, 1, vars->pitch);
                }
                if (try_retract_turret_group(vars->turret_group)) {
                    LevelPath *p = oltanis_paths[vars->flee_path];

                    m->state = INTERCEPTOR_COMES_BACK;
                    vars->flee_seg = p->count - 2;
                    vars->flee_along = p->points[vars->flee_seg].w;
                    vars->flee_done = 0;
                    move_heavy_interceptor_on_flee_path(m, 0.01f, 5.0f, -1.0f);
                    MobyBlendAnimation(m, 0, 0, scale_ticks(10));
                }
            }
            break;
        /* Along the flee path to its start. Then it takes the nearest place on the aim path. */
        case INTERCEPTOR_COMES_BACK:
            update_blarg_heavy_interceptor_oscillation_and_patrol_heading(m);
            move_heavy_interceptor_on_flee_path(m, 0.01f, 5.0f, -1.0f);
            if (vars->flee_done != 0) {
                LevelPath *path = oltanis_paths[vars->aim_path];

                near_seg = 0;
                near_t = 0.0f;
                find_nearest_path_point(path, &m->pos, v, &near_seg, &near_t, 0, 40.0f, 5.0f, 0.0f);
                vars->aim_seg = near_seg;
                vars->aim_along = near_t;
                vars->aiming = 0;
                m->state = INTERCEPTOR_JOINS_PATROL;
            }
            break;
        /* Flies to the place on the patrol path that belongs to that. There it patrols again. */
        case INTERCEPTOR_JOINS_PATROL: {
            int i;
            int n;
            float dist;
            LevelPath *aim;
            LevelPath *patrol;
            float along;
            int loops;

            update_blarg_heavy_interceptor_oscillation_and_patrol_heading(m);
            n = vars->aim_seg;
            aim = oltanis_paths[vars->aim_path];
            dist = 0.0f;
            for (i = 0; i < n; i++) {
                dist += aim->points[i].w;
            }
            dist += vars->aim_along;
            patrol = oltanis_paths[vars->patrol_path];
            along = dist / vars->aim_path_len * vars->patrol_path_len;
            loops = vars->path_loops;
            path_seg = 0;
            path_t = 0.0f;
            sample_path(patrol, v, &path_seg, &path_t, loops, along);
            Spring(&m->pos.x, v[0], &vars->pos_vel.x, 0.005f,
                   l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
            Spring(&m->pos.y, v[1], &vars->pos_vel.y, 0.005f,
                   l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
            Spring(&m->pos.z, v[2], &vars->pos_vel.z, 0.005f,
                   l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
            update_blarg_heavy_interceptor_aim_transforms(m, 0);
            if (fast_vec_dist(&m->pos, v) < 0.5f) {
                m->state = INTERCEPTOR_PATROLS;
            }
            sample_path(oltanis_paths[vars->aim_path], v, &vars->aim_seg, &vars->aim_along, vars->path_loops, 0.0f);
            Spring(&vars->aim_point.x, v[0], &vars->aim_vel.x, l14_blarg_heavy_interceptor_path_easing_error_gain,
                   l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
            Spring(&vars->aim_point.y, v[1], &vars->aim_vel.y, l14_blarg_heavy_interceptor_path_easing_error_gain,
                   l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
            Spring(&vars->aim_point.z, v[2], &vars->aim_vel.z, l14_blarg_heavy_interceptor_path_easing_error_gain,
                   l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
            break;
        }
        /* Once: wakes the turrets, explodes, and is thrown away from the hero with a spin. */
        case INTERCEPTOR_DIES: {
            s32 voice;
            float ang;

            vars->fall_timer = scale_ticks(blarg_heavy_interceptor_death_fall_duration_frames_gp);
            activate_waiting_turrets_in_group(vars->turret_group);
            voice = vars->voice;
            STOP_VOICE_OF(m, voice)
            vars->voice = -1;
            spawn_explosion(m, &vars->info.velocity, &m->pos, 0.0f, 0.0f, 5, 2, 4, 4.0f, 2.0f, 9.0f, 1.0f, 1, 15.0f, 1,
                            5, -1, 0);
            FastVecSub(v, &m->pos, &g_hero.motion.pos);
            v[2] = 0.0f;
            vec_scale_to_length(
                v, v,
                random_float_between(blarg_heavy_interceptor_death_launch_vector_magnitude_range_start_gp * frame_scale,
                                     blarg_heavy_interceptor_death_launch_vector_magnitude_range_end_gp * frame_scale));
            FastVecCross(w, &g_hero.gravity_dir, v);
            ang = randf_sym(DEG(40), DEG(70));
            rotate_vector_around_axis(&vars->fall_vel, v, &g_hero.gravity_dir, ang);
            vars->fall_vel.z = random_float_between(
                blarg_heavy_interceptor_death_launch_vertical_velocity_range_start_gp * frame_scale,
                blarg_heavy_interceptor_death_launch_vertical_velocity_range_end_gp * frame_scale);
            m->scale *= 0.1f;
            vars->pitch_manip.scale.f[0] = 10.0f;
            vars->pitch_manip.scale.f[1] = 10.0f;
            vars->pitch_manip.scale.f[2] = 10.0f;
            vars->spin.x = randf_sym(0.0f, DEG(5));
            vars->spin.y = randf_sym(0.0f, DEG(5));
            vars->spin.z = randf_sym(0.0f, DEG(5));
            m->rot.x = FastAddRots(m->rot.x, randf_sym(0.0f, DEG(45)));
            m->rot.y = FastAddRots(m->rot.y, randf_sym(0.0f, DEG(45)));
            m->state = INTERCEPTOR_FALLS;
            flicker_falling_interceptor_beam(m);
            return;
        }
        /* Falls until it hits something, its time is over or it is out of the level. It explodes a second time, with
           smoke on the way. */
        case INTERCEPTOR_FALLS: {
            int i;

            FastVecAdd(&m->pos, &m->pos, &vars->fall_vel);
            if (absolute_float(vars->fall_vel.x) >
                blarg_heavy_interceptor_death_fall_horizontal_drag_speed_threshold_gp * frame_scale) {
                vars->fall_vel.x *=
                    (blarg_heavy_interceptor_death_fall_velocity_retention_factor_gp - 1.0f) * frame_scale + 1.0f;
            }
            if (absolute_float(vars->fall_vel.y) >
                blarg_heavy_interceptor_death_fall_horizontal_drag_speed_threshold_gp * frame_scale) {
                vars->fall_vel.y *=
                    (blarg_heavy_interceptor_death_fall_velocity_retention_factor_gp - 1.0f) * frame_scale + 1.0f;
            }
            if (vars->fall_vel.z > 0.0f) {
                vars->fall_vel.z *=
                    (blarg_heavy_interceptor_death_fall_velocity_retention_factor_gp - 1.0f) * frame_scale + 1.0f;
            }
            vars->fall_vel.z -= blarg_heavy_interceptor_death_fall_gravity_gp * g_frame_scale_sq;
            m->rot.z = FastAddRots(m->rot.z, vars->spin.z);
            vars->pitch_manip.scale.f[0] = 10.0f;
            vars->pitch_manip.scale.f[1] = 10.0f;
            vars->pitch_manip.scale.f[2] = 10.0f;
            if (m->pos.x < 2.0f || m->pos.x > 1021.0f || m->pos.y < 2.0f || m->pos.y > 1021.0f || m->pos.z < 2.0f ||
                m->pos.z > 1021.0f) {
                DeleteMoby(m);
                return;
            }
            if (FastDecTimer(&vars->fall_timer) || coll_sphere(&m->pos, 0.5f, 0, m)) {
                spawn_explosion(m, &vars->info.velocity, &m->pos, 2.0f, 1.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 1, 15.0f,
                                1, 5, -1, 0);
                DeleteMoby(m);
                return;
            }
            spawn_spark_particle(&m->pos, oltanis_zero_vector, 0x4F007FFF, 0x1FFFFFFF,
                                 random_int_between(scale_ticks(10), scale_ticks(20)), 1, 60000.0f);
            for (i = 0; i < 2; i++) {
                int a = random_integer_below(6);
                float size;
                int c;
                unsigned char *p;

                if (random_integer_below(2)) {
                    a = -a;
                }
                size = random_float_between(40000.0f, 100000.0f);
                c = random_int_between(48, 255);
                p = spawn_drifting_glow_particle(&m->pos, 0.025f, 1.0f, 1.0f, a, oltanis_zero_vector, size,
                                                 c | (0x60000000 | (c << 16) | (c << 8)));
                if (p != 0) {
                    unsigned char *q;

                    p[3] = 68;
                    q = p + 32;
                    *(s16 *)(p + 10) = scale_ticks(60);
                    *(int *)(q + 4) = 2;
                    q[10] = 96;
                    q[11] = p[10];
                }
            }
            flicker_falling_interceptor_beam(m);
            return;
        }
    }
    /* Flames, when it burns. */
    if ((s8)m->state >= 0 && m->next_seq == 1) {
        if (m->command == INTERCEPTOR_BURNS) {
            spawn_burning_moby_flames(m, oltanis_zero_vector, 65535);
        }
    } else {
        m->command = 0;
    }
    /* One sound for the patrol, another one for following and fleeing. */
    if (m->state == INTERCEPTOR_PATROLS && !voice_is_playing(m, vars->voice)) {
        vars->voice = Moby_PlaySound(0, VOICE_LOOPS, m);
    }
    if ((m->state == INTERCEPTOR_FOLLOWS || m->state == INTERCEPTOR_FLEES) && !voice_is_playing(m, vars->voice)) {
        vars->voice = Moby_PlaySound(2, VOICE_LOOPS, m);
    }
}

/* Takes the hits of this frame. One that hurts it makes it flash and shake. On its patrol it wakes its turrets then,
   and flees at once when it never had a target;
   with no health left it dies, for good. */
void process_blarg_heavy_interceptor_hit_reactions(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    int result;
    float damage;
    int response;

    damage = 0.0f;
    response = ComputeHitResponse(moby, MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0), &vars->info, 0, &result, &damage,
                                  0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state < INTERCEPTOR_DIES) {
        float health = vars->info.health - damage;

        vars->info.health = health;
        if (health <= 0.0f) {
            response = HIT_KILLS;
        }
        if (moby->state == INTERCEPTOR_PATROLS) {
            moby->state = INTERCEPTOR_FINDS;
        }
        if (result == HIT_RESULT_FIRE) {
            moby->command = INTERCEPTOR_BURNS;
        }
        switch (response) {
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->fade.color[0] = 100;
                MobyBlendAnimation(moby, 1, 0, 5);
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                vars->fade.color[0] = 200;
                MobyBlendAnimation(moby, 1, 0, 5);
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                moby->state = INTERCEPTOR_DIES;
                moby->flags &= ~MOBY_IS_TARGET;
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
}

#define BEAM_VERTICES 82
extern s32 interceptor_ring_vertex_count SDATA(interceptor_ring_vertex_count); /* 82 */
extern float blarg_heavy_interceptor_light_ring_vertex_positions[][3];
extern s32 blarg_heavy_interceptor_light_ring_vertex_colors[];
extern char blarg_heavy_interceptor_light_ring_texture_coordinates[];

/* Draws the beam of its searchlight, red when it is on someone: a flat fan of light, 4 m long, that lies along the
   beam and turns around it to face the camera. The mesh is one half of it, so it is drawn twice.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002ada18. */
void draw_heavy_interceptor_beam(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    struct {
        float mat[4][4];
        float verts[BEAM_VERTICES][3];
    } f;
    u32 red[84];
    float v[4];
    int i;
    int j;

    draw_heavy_interceptor_lamp_glow(moby);
    qcopy(f.mat[0], &vars->lamp[0]);
    FastVecSub(f.mat[2], &vars->lamp_pos, oltanis_camera_pos);
    FastVecCross(f.mat[1], f.mat[0], f.mat[2]);
    vec_scale_to_length(f.mat[1], f.mat[1], 1.0f);
    FastVecCross(f.mat[2], f.mat[1], f.mat[0]);
    qcopy(f.mat[3], &vars->lamp_pos);
    f.mat[3][3] = 1.0f;
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(22));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_FBA, 0);
    queue_strip_vu_state();
    for (i = 0; i < interceptor_ring_vertex_count; i++) {
        float *from = blarg_heavy_interceptor_light_ring_vertex_positions[i];
        float *to = f.verts[i];
        v[0] = from[0];
        v[1] = from[1];
        v[2] = from[2];
        v[3] = 1.0f;
        transform_vector(v, v, f.mat);
        to[0] = v[0];
        to[1] = v[1];
        to[2] = v[2];
        if (vars->locked_on != 0) {
            red[i] = blarg_heavy_interceptor_light_ring_vertex_colors[i] & 0xFF0000FF;
        }
    }
    if (vars->locked_on != 0) {
        draw_env_overlay_mesh(interceptor_ring_vertex_count, f.verts, red,
                              blarg_heavy_interceptor_light_ring_texture_coordinates, 1);
    } else {
        draw_env_overlay_mesh(interceptor_ring_vertex_count, f.verts, blarg_heavy_interceptor_light_ring_vertex_colors,
                              blarg_heavy_interceptor_light_ring_texture_coordinates, 1);
    }
    /* The other half */
    FastVecScale(f.mat[1], f.mat[1], -1.0f);
    FastVecScale(f.mat[2], f.mat[2], -1.0f);
    for (j = 0; j < interceptor_ring_vertex_count; j++) {
        float *to = f.verts[j];
        float *from = blarg_heavy_interceptor_light_ring_vertex_positions[j];
        v[0] = from[0];
        v[1] = from[1];
        v[2] = from[2];
        v[3] = 1.0f;
        transform_vector(v, v, f.mat);
        to[0] = v[0];
        to[1] = v[1];
        to[2] = v[2];
    }
    if (vars->locked_on != 0) {
        draw_env_overlay_mesh(interceptor_ring_vertex_count, f.verts, red,
                              blarg_heavy_interceptor_light_ring_texture_coordinates, 1);
    } else {
        draw_env_overlay_mesh(interceptor_ring_vertex_count, f.verts, blarg_heavy_interceptor_light_ring_vertex_colors,
                              blarg_heavy_interceptor_light_ring_texture_coordinates, 1);
    }
}

/* The siren: its first quad is 0.025 m from the middle and 0.1 m wide; each next one is 0.25 m further out and 0.2 m
   wider. The colour goes from orange to red and fades. */
extern float interceptor_beam_offset SDATA(interceptor_beam_offset);
extern float interceptor_beam_offset_step SDATA(interceptor_beam_offset_step);
extern float interceptor_beam_quad_size SDATA(interceptor_beam_quad_size);
extern float interceptor_beam_quad_size_step SDATA(interceptor_beam_quad_size_step);
extern int interceptor_beam_r SDATA(interceptor_beam_r);
extern int interceptor_beam_g SDATA(interceptor_beam_g);
extern int interceptor_beam_b SDATA(interceptor_beam_b);
extern int interceptor_beam_a SDATA(interceptor_beam_a);
extern int interceptor_beam_r_fade SDATA(interceptor_beam_r_fade);
extern int interceptor_beam_g_fade SDATA(interceptor_beam_g_fade);
extern int interceptor_beam_b_fade SDATA(interceptor_beam_b_fade);
extern int interceptor_beam_a_fade SDATA(interceptor_beam_a_fade);
extern float interceptor_quad_corners[4][4]; /* a square that looks along x */

/* Draws the siren of an interceptor that follows a target or flees: two beams, opposite each other, that turn 4 degrees
   each time. Each is a row of 16 quads that face the camera.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002add48. */
void draw_heavy_interceptor_siren(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    float siren[4][4]; /* [0] where it shines, [3] its place */
    WorldQuad quad;
    float mat[4][4];
    float step[4];
    float dir[4];
    float to_camera[4];
    float rot[4];
    float basis[3][4];
    float size;
    float distance;
    int r, g, b, a;
    u32 color;
    int i, j;
    float *pos;

    pos = &vars->siren_pos.x;
    siren[3][0] = pos[0];
    siren[3][1] = pos[1];
    siren[3][2] = pos[2] + 0.125f;
    siren[3][3] = 1.0f;
    siren[0][0] = FastCos(vars->siren_angle);
    siren[0][1] = FastSin(vars->siren_angle);
    siren[0][2] = 0.0f;
    vars->siren_angle = FastAddRots(vars->siren_angle, -DEG(4));
    quad.tex0 = GetEffectTex(11);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.clamp = GS_CLAMP_REPEAT;
    qcopy(dir, siren[0]);
    qcopy(mat[3], siren[3]);
    mat[3][3] = 1.0f;
    FastVecSub(to_camera, oltanis_camera_pos, mat[3]);
    rot[2] = fast_atan2(to_camera[0], to_camera[1]);
    rot[1] = -fast_atan2(vector_length_xy(to_camera), to_camera[2]);
    rot[0] = 0.0f;
    euler_rotation_basis(basis, rot);
    qcopy(mat[0], basis[0]);
    qcopy(mat[1], basis[1]);
    qcopy(mat[2], basis[2]);
    quad.uv[0][0] = 1.0f;
    quad.uv[0][1] = 1.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 0.0f;
    quad.uv[3][1] = 0.0f;
    size = interceptor_beam_quad_size;
    distance = interceptor_beam_offset;
    r = interceptor_beam_r;
    g = interceptor_beam_g;
    b = interceptor_beam_b;
    a = interceptor_beam_a;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    for (i = 0; i < 16; i++) {
        color = (a << 24) | (b << 16) | (g << 8) | r;
        quad.color[3] = color;
        quad.color[2] = color;
        quad.color[1] = color;
        quad.color[0] = color;
        FastVecScale(step, dir, distance);
        for (j = 0; j < 4; j++) {
            FastVecScale(quad.corner[j], interceptor_quad_corners[j], size);
            transform_vector(quad.corner[j], quad.corner[j], mat);
            FastVecAdd(quad.corner[j], quad.corner[j], step);
        }
        draw_world_quad(&quad, 0, 0);
        /* The same on the other side */
        FastVecScale(step, dir, distance * -2.0f);
        for (j = 0; j < 4; j++) {
            FastVecAdd(quad.corner[j], quad.corner[j], step);
        }
        draw_world_quad(&quad, 0, 0);
        r -= interceptor_beam_r_fade;
        g -= interceptor_beam_g_fade;
        b -= interceptor_beam_b_fade;
        a -= interceptor_beam_a_fade;
        size += interceptor_beam_quad_size_step;
        distance += interceptor_beam_offset_step;
        if (r < 0) {
            r = 0;
        }
        if (g < 0) {
            g = 0;
        }
        if (b < 0) {
            b = 0;
        }
        if (a < 0) {
            a = 0;
        }
    }
}

extern float interceptor_glow_forward_offset SDATA(interceptor_glow_forward_offset); /* 0.5 m */
extern float interceptor_glow_size SDATA(interceptor_glow_size); /* 0.75 */

/* Draws the glow at the lamp itself, white, or red when the light is on someone. */
void draw_heavy_interceptor_lamp_glow(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    float mat[4][4];
    float forward[4];
    WorldQuad quad;
    float to_camera[4];
    float rot[4];
    float angle;
    int i;

    qcopy(mat[3], &vars->lamp_pos);
    mat[3][3] = 1.0f;
    FastVecScale(forward, &vars->lamp[0], interceptor_glow_forward_offset);
    FastVecAdd(mat[3], mat[3], forward);
    quad.tex0 = GetEffectTex(11);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    FastVecSub(to_camera, oltanis_camera_pos, mat[3]);
    angle = fast_atan2(to_camera[0], to_camera[1]);
    rot[2] = angle;
    angle = fast_atan2(vector_length_xy(to_camera), to_camera[2]);
    rot[1] = -angle;
    rot[0] = 0.0f;
    euler_rotation_basis(mat, rot);
    quad.uv[0][0] = 1.0f;
    quad.uv[0][1] = 1.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 0.0f;
    quad.uv[3][1] = 0.0f;
    quad.uv[2][0] = 1.0f;
    if (vars->locked_on != 0) {
        quad.color[3] = INTERCEPTOR_RED;
        quad.color[2] = INTERCEPTOR_RED;
        quad.color[1] = INTERCEPTOR_RED;
        quad.color[0] = INTERCEPTOR_RED;
    } else {
        quad.color[3] = 0x7F7F7F7F;
        quad.color[2] = 0x7F7F7F7F;
        quad.color[1] = 0x7F7F7F7F;
        quad.color[0] = 0x7F7F7F7F;
    }
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], interceptor_quad_corners[i], interceptor_glow_size);
        transform_vector(quad.corner[i], quad.corner[i], mat);
    }
    draw_world_quad(&quad, 0, 0);
}

extern float oltanis_glow_quad_corners[4][4]; /* a square that lies on the ground */
extern float blarg_heavy_interceptor_glow_minimum_camera_separation_gp
    SDATA(blarg_heavy_interceptor_glow_minimum_camera_separation_gp); /* 2 m */
extern u32 blarg_heavy_interceptor_camera_pulled_glow_default_color_gp
    SDATA(blarg_heavy_interceptor_camera_pulled_glow_default_color_gp); /* yellow */

/* Draws the spot of light on the ground, yellow, or red when it is on someone. It is drawn up to light_pull metres
   nearer to the camera, so that the ground does not hide it. */
void draw_heavy_interceptor_light_spot(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    float pos[4];
    WorldQuad quad;
    float to_camera[4];
    float step[4];
    float length;
    u32 color;
    int j;

    qcopy(pos, &vars->light_pos);
    pos[2] += 0.01f;
    pos[3] = 1.0f;
    quad.tex0 = GetEffectTex(11);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    FastVecSub(to_camera, oltanis_camera_pos, pos);
    length = FastVecLength(to_camera);
    if (0.0f < length) {
        float pull = vars->light_pull;
        float most = length - blarg_heavy_interceptor_glow_minimum_camera_separation_gp;

        if (most < pull) {
            pull = most;
            if (most < 0.0f) {
                pull = 0.0f;
            }
        }
        vec_scale_to_length(step, to_camera, pull);
        FastVecAdd(pos, pos, step);
    }
    quad.uv[1][0] = 0.0f;
    quad.uv[0][0] = 1.0f;
    quad.uv[0][1] = 1.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 0.0f;
    quad.uv[3][1] = 0.0f;
    if (vars->locked_on != 0) {
        color = INTERCEPTOR_RED;
        quad.color[3] = color;
        quad.color[2] = color;
        quad.color[1] = color;
        quad.color[0] = color;
    } else {
        color = blarg_heavy_interceptor_camera_pulled_glow_default_color_gp;
        quad.color[3] = color;
        quad.color[2] = color;
        quad.color[1] = color;
        quad.color[0] = color;
    }
    for (j = 0; j < 4; j++) {
        FastVecScale(quad.corner[j], oltanis_glow_quad_corners[j], vars->light_size);
        FastVecAdd(quad.corner[j], quad.corner[j], pos);
    }
    draw_world_quad(&quad, 0, 0);
}

/* Works out how long the pieces of its paths are, and where it starts: path_start of the way along the paths.
   BUG: the second sample_path goes along the aim path again, not along the patrol path. So it starts at a wrong place;
   it springs to the right one, and flee_seg, which that call sets, is set anew before anything reads it. */
void initialize_blarg_heavy_interceptor_paths(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    LevelPath *path;
    int i;
    float length;

    path = oltanis_paths[vars->aim_path];
    vars->aim_path_len = 0.0f;
    for (i = 0; i < path->count; i++) {
        length = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
        path->points[i].w = length;
        if (i != path->count - 1) {
            vars->aim_path_len += length;
        }
    }
    path = oltanis_paths[vars->patrol_path];
    vars->patrol_path_len = 0.0f;
    for (i = 0; i < path->count; i++) {
        length = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
        path->points[i].w = length;
        if (i != path->count - 1) {
            vars->patrol_path_len += length;
        }
    }
    path = oltanis_paths[vars->flee_path];
    for (i = 0; i < path->count; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
    }
    if (vars->path_start != 0.0f) {
        LevelPath *aim = oltanis_paths[vars->aim_path];

        vars->aim_seg = 0;
        vars->aim_along = 0.0f;
        sample_path(aim, &moby->pos, &vars->aim_seg, &vars->aim_along, vars->path_loops,
                    vars->path_start * vars->aim_path_len);
        vars->flee_along = 0.0f;
        vars->flee_seg = 0;
        sample_path(aim, &moby->pos, &vars->flee_seg, &vars->flee_along, vars->path_loops,
                    vars->path_start * vars->patrol_path_len);
    } else {
        vars->flee_seg = 0;
        vars->aim_seg = 0;
        vars->flee_along = 0.0f;
        vars->aim_along = 0.0f;
    }
}

/* Moves the light along its path. If the path does not go round, it turns back at the ends. */
void update_blarg_heavy_interceptor_patrol_aim_point(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    float goal[4];
    float old_along = vars->aim_along;
    int old_seg = vars->aim_seg;
    int at_end = sample_path(oltanis_paths[vars->aim_path], goal, &vars->aim_seg, &vars->aim_along, vars->path_loops,
                             vars->aim_speed);

    Spring(&vars->aim_point.x, goal[0], &vars->aim_vel.x, l14_blarg_heavy_interceptor_path_easing_error_gain,
           l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
    Spring(&vars->aim_point.y, goal[1], &vars->aim_vel.y, l14_blarg_heavy_interceptor_path_easing_error_gain,
           l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
    Spring(&vars->aim_point.z, goal[2], &vars->aim_vel.z, l14_blarg_heavy_interceptor_path_easing_error_gain,
           l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
    if (vars->path_loops == 0) {
        if (at_end != 0) {
            vars->aim_along = old_along;
            vars->aim_seg = old_seg;
            vars->aim_speed = -vars->aim_speed;
        }
    }
}

/* Moves it along its patrol path: as far as the light is along the aim path, in parts of the whole.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002ae7d8. */
void update_blarg_heavy_interceptor_patrol_path_position(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    LevelPath *aim = oltanis_paths[vars->aim_path];
    int n = vars->aim_seg;
    float distance = 0.0f;
    float goal[4];
    int seg;
    float along;
    int i;
    LevelPath *patrol;
    int loops;
    float step;

    for (i = 0; i < n; i++) {
        distance += aim->points[i].w;
    }
    distance += vars->aim_along;
    patrol = oltanis_paths[vars->patrol_path];
    step = distance / vars->aim_path_len * vars->patrol_path_len;
    loops = vars->path_loops;
    seg = 0;
    along = 0.0f;
    sample_path(patrol, goal, &seg, &along, loops, step);
    Spring(&moby->pos.x, goal[0], &vars->pos_vel.x, l14_blarg_heavy_interceptor_path_easing_error_gain,
           l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
    Spring(&moby->pos.y, goal[1], &vars->pos_vel.y, l14_blarg_heavy_interceptor_path_easing_error_gain,
           l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
    Spring(&moby->pos.z, goal[2], &vars->pos_vel.z, l14_blarg_heavy_interceptor_path_easing_error_gain,
           l14_blarg_heavy_interceptor_path_easing_damping_coefficient, 0.0f);
}

extern float blarg_heavy_interceptor_return_path_position_damping_coefficient_gp
    SDATA(blarg_heavy_interceptor_return_path_position_damping_coefficient_gp); /* 0.2 */

/* Moves it along its flee path: `speed` metres a second, `direction` 1 or -1 for the way back. flee_done is set when
   it gets to the end; from then on it stays at the last point. */
void move_heavy_interceptor_on_flee_path(struct Moby *moby, float stiffness, float speed, float direction) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    LevelPath *path = oltanis_paths[vars->flee_path];
    float goal[4];

    if (vars->flee_done != 0) {
        qcopy(goal, &LAST_POINT(path));
    } else {
        if (sample_path(path, goal, &vars->flee_seg, &vars->flee_along, 0, speed * g_frame_time * direction) != 0) {
            vars->flee_done = 1;
        }
    }
    Spring(&moby->pos.x, goal[0], &vars->pos_vel.x, stiffness,
           blarg_heavy_interceptor_return_path_position_damping_coefficient_gp, 0.0f);
    Spring(&moby->pos.y, goal[1], &vars->pos_vel.y, stiffness,
           blarg_heavy_interceptor_return_path_position_damping_coefficient_gp, 0.0f);
    Spring(&moby->pos.z, goal[2], &vars->pos_vel.z, stiffness,
           blarg_heavy_interceptor_return_path_position_damping_coefficient_gp, 0.0f);
}

extern float interceptor_bob_height SDATA(interceptor_bob_height); /* 0.25 m */
extern float interceptor_bob_rate SDATA(interceptor_bob_rate); /* 0.06 per frame */
extern float interceptor_wobble_amount SDATA(interceptor_wobble_amount); /* 0.15 */
extern float interceptor_wobble_rate_a SDATA(interceptor_wobble_rate_a);
extern float interceptor_wobble_rate_b SDATA(interceptor_wobble_rate_b);
extern int interceptor_heading_change_interval SDATA(interceptor_heading_change_interval); /* 260 ticks */
extern float interceptor_heading_change_angle SDATA(interceptor_heading_change_angle); /* 120 degrees */
extern float interceptor_heading_stiffness SDATA(interceptor_heading_stiffness);
extern float interceptor_heading_damping SDATA(interceptor_heading_damping);
extern float interceptor_heading_max_rate SDATA(interceptor_heading_max_rate);

/* It bobs and rolls in the air. On its patrol it also turns by 120 degrees, one way or the other, every 260 ticks. */
void update_blarg_heavy_interceptor_oscillation_and_patrol_heading(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    float turn;

    bob_moby(interceptor_bob_height, interceptor_bob_rate, moby, &vars->bob_phase, &vars->bob_offset);
    wobble_moby(moby, &vars->wobble_a, &vars->wobble_b, interceptor_wobble_amount, interceptor_wobble_rate_a,
                interceptor_wobble_rate_b);
    if (moby->state == INTERCEPTOR_PATROLS) {
        if (FastDecTimer(&vars->heading_timer)) {
            vars->heading_timer = scale_ticks(interceptor_heading_change_interval);
            turn = interceptor_heading_change_angle;
            if (random_integer_below(2)) {
                turn = -turn;
            }
            vars->heading = FastAddRots(moby->rot.z, turn);
        }
        Spring(&moby->rot.z, vars->heading, &vars->heading_vel, interceptor_heading_stiffness,
               interceptor_heading_damping, interceptor_heading_max_rate);
    }
}

/* While it falls: lets its beam be drawn, but not in one frame of five, so that it flickers. */
void flicker_falling_interceptor_beam(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    Vec4A *lamp;
    float sphere[4];

    if (random_integer_below(5)) {
        qcopy(sphere, &moby->pos);
        sphere[3] = interceptor_cull_radius;
        if (FastBSphereCheck(sphere, IntToFloat(moby->draw_dist)) >= 0) {
            lamp = vars->lamp;
            get_moby_joint_matrix_in_level(moby, 1, lamp);
            vec_scale_to_length(lamp, lamp, 1.0f);
            vec_scale_to_length(&vars->lamp[1], &vars->lamp[1], 1.0f);
            vec_scale_to_length(&vars->lamp[2], &vars->lamp[2], 1.0f);
            vars->draw_flags = INTERCEPTOR_DRAWS_BEAM;
        }
    }
}

/* KEPT: the header declares it with a result, which gives other registers */
#define add_draw_callback_before_mobys_v AddDrawCallback_void /* see draw_lists.h */

/* Turns the lamp to aim_point and puts the spot of light there, if the camera can see the beam; returns whether it can.
   `lights` 0: without the light. BUG: it uses the vector from the lamp to the middle of the beam, not to its end. The
   angles are the same. */
int update_blarg_heavy_interceptor_aim_transforms(struct Moby *moby, int lights) {
    int visible = 0;
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    float sphere[4]; /* around the beam */
    float half[4];
    float angle;

    FastVecSub(half, &vars->aim_point, &vars->lamp_pos);
    FastVecScale(half, half, 0.5f);
    FastVecAdd(sphere, &vars->lamp_pos, half);
    sphere[3] = FastVecLength(half) + 2.0f;
    if (FastBSphereCheck(sphere, IntToFloat(moby->draw_dist)) >= 0) {
        get_moby_joint_matrix_in_level(moby, 1, vars->lamp);
        visible = 1;
        vec_scale_to_length(vars->lamp, vars->lamp, 1.0f);
        vec_scale_to_length(&vars->lamp[1], &vars->lamp[1], 1.0f);
        vec_scale_to_length(&vars->lamp[2], &vars->lamp[2], 1.0f);
        angle = FastSubRots(fast_atan2(half[0], half[1]), moby->rot.z);
        build_axis_rotation_quaternion(&vars->yaw_manip.quat, 2, angle);
        vars->yaw = angle;
        angle = -fast_atan2(vector_length_xy(half), half[2]);
        build_axis_rotation_quaternion(&vars->pitch_manip.quat, 1, angle);
        vars->pitch = angle;
        qcopy(&vars->light_pos, &vars->aim_point);
        if (lights != 0) {
            add_draw_callback_before_mobys_v(draw_heavy_interceptor_light_spot, moby);
            vars->draw_flags |= INTERCEPTOR_DRAWS_BEAM;
        }
    }
    return visible;
}

extern int blarg_heavy_interceptor_light_ring_fade_values[]; /* 0: this corner stays as it is */

/* Lets light run along the beam: the alpha of its corners goes from 16 up to 80 and down again. It goes one step in two
   frames, for all interceptors together, as there is one table. */
void scroll_heavy_interceptor_beam_colors(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    int step;
    int i;
    float f = vars->beam_fade_step + 0.5f;

    vars->beam_fade_step = f;
    step = truncate_float_to_s32(f);
    if (vars->beam_fade_step >= 1.0f) {
        vars->beam_fade_step = 0.0f;
    }
    for (i = 0; i < interceptor_ring_vertex_count; i++) {
        int value = blarg_heavy_interceptor_light_ring_fade_values[i];

        if (value != 0) {
            value += step;
            if (value > 144) {
                value -= 128;
            }
            blarg_heavy_interceptor_light_ring_fade_values[i] = value;
            if (value > 80) {
                value = 160 - value;
            }
            blarg_heavy_interceptor_light_ring_vertex_colors[i] =
                (blarg_heavy_interceptor_light_ring_vertex_colors[i] & PART_RGB) | (value << 24);
        }
    }
}

#define GROUP_DRAWN_MAX 20
extern int interceptor_drawn_save_ids[]; /* Moby.save_id of those that are drawn already */
/* KEPT: the same; with one name for both uses the address is worked out only once */
extern int interceptor_drawn_save_ids_r[] __asm__("D_L14_001D8980");
struct Moby *find_farthest_undrawn_interceptor(int group, int *drawn);

/* Draws the lights of all interceptors in the group of this moby, the farthest from the camera first.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002aee28. */
void draw_heavy_interceptor_group_lights(struct Moby *moby) {
    HeavyInterceptorVars *vars = (HeavyInterceptorVars *)moby->pvars;
    int i;
    int *out;
    {
        int none = -1;

        for (i = GROUP_DRAWN_MAX - 1; i >= 0; i--) {
            interceptor_drawn_save_ids_r[i] = none;
        }
    }
    i = 0;
    if (vars->group_count > 0) {
        int *drawn = interceptor_drawn_save_ids;

        out = drawn;
        do {
            struct Moby *m = find_farthest_undrawn_interceptor(moby->group, drawn);
            HeavyInterceptorVars *its_vars;

            *out++ = (short)m->save_id;
            its_vars = (HeavyInterceptorVars *)m->pvars;
            if (its_vars->draw_flags & INTERCEPTOR_DRAWS_SIREN) {
                draw_heavy_interceptor_siren(m);
            }
            if (its_vars->draw_flags & INTERCEPTOR_DRAWS_BEAM) {
                draw_heavy_interceptor_beam(m);
            }
            i++;
        } while (i < vars->group_count);
    }
}

extern short *oltanis_moby_groups[]; /* the numbers of the mobys; the last one has its highest bit set */
extern struct Moby *oltanis_mobys MACRO_ADDR;

/* The moby of the group that is farthest from the camera, without those in the table of drawn ones. It
   uses the table itself, not its argument. */
struct Moby *find_farthest_undrawn_interceptor(int group, int *drawn_ones) {
    short *member = oltanis_moby_groups[group];
    struct Moby *best = 0;
    float best_distance = 0.0f;

    if (member == 0) {
        return 0;
    }
    do {
        struct Moby *moby = &oltanis_mobys[*(unsigned short *)member & 0x7FFF];
        int drawn = 0;
        int i;

        for (i = 0; i < GROUP_DRAWN_MAX; i++) {
            if ((short)moby->save_id == interceptor_drawn_save_ids[i]) {
                drawn = 1;
                break;
            }
        }
        if (!drawn) {
            float distance = vec_distance_xy(oltanis_camera_pos, &moby->pos);

            if (best_distance < distance) {
                best_distance = distance;
                best = moby;
            }
        }
    } while (*member++ >= 0);
    return best;
}

/* How many mobys are in the group of this one. */
int count_moby_group_members(struct Moby *moby) {
    short *member = oltanis_moby_groups[moby->group];
    int count = 0;

    if (member == 0) {
        return 0;
    }
    do {
        count++;
    } while (*member++ >= 0);
    return count;
}

/* The end of count_moby_group_members: in the game the two are one function (config/overlays/joined.tsv). */
INCLUDE_ASM("asm/overlays", func_L14_002B02B0);

/* ---- Machine-gun turret (moby 30) ---- */

/* Waits under the floor until something activates it, comes up, and shoots while it turns from side to side. It turns
   as if it aimed at a point that swings along the sweep cuboid. */
typedef struct TurretVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    f32 top_z; /* 0x70 its height when it is up */
    s16 timer; /* 0x74 */
    s16 idle_timer; /* 0x76 it stays up this long without a target */
    f32 inv_move_time; /* 0x78 1 / frames for the way up or down */
    u8 pad_7C[4];
    s32 sweep_cuboid; /* 0x80 "aiming cuboid" in its error text */
    f32 start_yaw; /* 0x84 */
    s16 activated; /* 0x88 1 from the start: it is up all the time */
    u8 starts_up; /* 0x8A */
    u8 may_retract; /* 0x8B */
    f32 sweep_angle; /* 0x8C where in the swing it is; on its way down the yaw it had */
    s32 wake_cuboid; /* 0x90 it shoots at a target in there ("waking cuboid") */
    s32 rise_delay; /* 0x94 ticks */
    s32 rise_timer; /* 0x98 */
    s16 fire_timer; /* 0x9C */
    s16 sweeps_back; /* 0x9E 1: it starts to the other side */
} TurretVars;
typedef char turret_vars_size[(0xA0 == sizeof(TurretVars)) ? 1 : -1];

enum TurretState {
    TURRET_STARTS = 0,
    TURRET_HIDES = 1,
    TURRET_RISES = 2,
    TURRET_WATCHES = 3,
    TURRET_SHOOTS = 4,
    TURRET_GOES_DOWN = 5,
    TURRET_DIES = 6
};

#define TURRET_RANGE 34.0f

extern char machinegun_turret_no_aiming_cuboid_msg[]; /* "Turret with no aiming cuboid. UID: %d" */
extern char machinegun_turret_no_waking_cuboid_msg[]; /* "Turret with no waking cuboid. UID: %d" */
extern int oltanis_frame_count MACRO_ADDR;
extern LevelCuboid *l14_cuboids MACRO_ADDR;
extern float machinegun_turret_retraction_depth_gp SDATA(machinegun_turret_retraction_depth_gp); /* 0.7 m */
extern int machinegun_turret_rise_time SDATA(machinegun_turret_rise_time); /* 60 ticks */
extern float machinegun_turret_rise_anim_scale SDATA(machinegun_turret_rise_anim_scale); /* 1/12 */
extern float machinegun_turret_aiming_phase_increment_gp
    SDATA(machinegun_turret_aiming_phase_increment_gp); /* 1 degree per frame */
extern float machinegun_turret_bolt_launch_vector_magnitude_gp
    SDATA(machinegun_turret_bolt_launch_vector_magnitude_gp); /* 40 m/s */
/* The three barrels: the middle one is 0.55 m up; the others 0.525 m, and 0.1 m to the side. All 2 m forward. */
extern float machinegun_turret_center_bolt_spawn_base_offset_magnitude_gp
    SDATA(machinegun_turret_center_bolt_spawn_base_offset_magnitude_gp);
extern float machinegun_turret_off_center_bolt_spawn_base_offset_magnitude_gp
    SDATA(machinegun_turret_off_center_bolt_spawn_base_offset_magnitude_gp);
extern float machinegun_turret_bolt_spawn_launch_axis_offset_magnitude_gp
    SDATA(machinegun_turret_bolt_spawn_launch_axis_offset_magnitude_gp);
extern float machinegun_turret_bolt_spawn_symmetric_offset_magnitude_gp
    SDATA(machinegun_turret_bolt_spawn_symmetric_offset_magnitude_gp);
extern int machinegun_turret_firing_cadence_divisor_gp
    SDATA(machinegun_turret_firing_cadence_divisor_gp); /* a shot in every 4th frame */
extern int machinegun_turret_target_wait_timeout_frames_gp
    SDATA(machinegun_turret_target_wait_timeout_frames_gp); /* 300 ticks */

void process_machinegun_turret_hit_reactions(struct Moby *moby);

/* Animations (Moby.seq). */
#define TURRET_ANIM_HIDDEN 0
#define TURRET_ANIM_RISES 1
#define TURRET_ANIM_WATCHES 2
#define TURRET_ANIM_SHOOTS 3
#define TURRET_ANIM_GOES_DOWN 4

/* Turret. A turret of a heavy interceptor waits until that finds the hero; the others are up from the start. It shoots
   as long as a target is within 34 m and in its wake cuboid, and two seconds more. Five seconds without a target let
   it go down again, but only when its interceptor asks for that (try_retract_turret_group).
   The shots come in every 4th frame, so a PAL turret shoots 12.5 times a second and an NTSC one 15 times. */
void machinegun_turret_update(struct Moby *moby) {
    TurretVars *vars;
    /* KEPT: TURRET_WATCHES puts a TargetLock into goal, which goes on over the next four */
    float goal[4]; /* the point it aims at */
    float pos[4]; /* of the barrel */
    float step[4];
    float side[4];
    float rest_of_lock[4];
    TargetLock lock;
    int target;

    vars = (TurretVars *)moby->pvars;
    process_machinegun_turret_hit_reactions(moby);
    switch (moby->state) {
        case TURRET_STARTS:
            vars->top_z = moby->pos.z;
            vars->start_yaw = moby->rot.z;
            vars->sweep_angle = 0.0f;
            vars->timer = 0;
            if (vars->sweep_cuboid == -1) {
                STUB_printf(machinegun_turret_no_aiming_cuboid_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (vars->wake_cuboid == -1) {
                STUB_printf(machinegun_turret_no_waking_cuboid_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            vars->idle_timer = scale_ticks(machinegun_turret_target_wait_timeout_frames_gp);
            vars->may_retract = 0;
            if (vars->activated != 0) {
                moby->state = TURRET_WATCHES;
                vars->starts_up = 1;
            } else {
                moby->state = TURRET_HIDES;
                moby->pos.z = moby->pos.z - machinegun_turret_retraction_depth_gp;
                moby->collision = 0;
                vars->starts_up = 0;
                moby->flags = moby->flags & ~MOBY_IS_TARGET;
            }
            vars->rise_timer = scale_ticks(vars->rise_delay);
            return;
        case TURRET_HIDES:
            if (vars->activated == 0) {
                return;
            }
            if (fast_dec_timer(&vars->rise_timer) == 0) {
                return;
            }
            moby->state = TURRET_RISES;
            vars->timer = scale_ticks(machinegun_turret_rise_time);
            vars->inv_move_time = 1.0f / IntToFloat(vars->timer);
            MobySetAnimation(moby, TURRET_ANIM_RISES, 0);
            moby->anim_speed = 1.0f / (IntToFloat(vars->timer) * machinegun_turret_rise_anim_scale);
            return;
        case TURRET_RISES: {
            float left = (float)vars->timer * vars->inv_move_time;

            moby->pos.z = vars->top_z - (0.0f + (machinegun_turret_retraction_depth_gp - 0.0f) * left);
        }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->seq == TURRET_ANIM_RISES) {
                    MobySetAnimation(moby, TURRET_ANIM_WATCHES, 0);
                    moby->anim_speed = 1.0f;
                }
            }
            if (vars->timer < scale_ticks(machinegun_turret_rise_time >> 1)) {
                moby->collision = moby->pclass->collision;
                moby->flags = moby->flags | MOBY_IS_TARGET;
            }
            if (FastDecTimer(&vars->timer) == 0) {
                return;
            }
            vars->idle_timer = scale_ticks(machinegun_turret_target_wait_timeout_frames_gp);
            moby->state = TURRET_WATCHES;
            vars->timer = scale_ticks(60);
            moby->pos.z = vars->top_z;
            vars->sweep_angle = 0.0f;
            return;
        case TURRET_WATCHES:
            target = FindNearestTargetMoby(moby, TURRET_RANGE, goal);
            if (target != LOCK_NONE) {
                if (is_point_in_cuboid(goal, vars->wake_cuboid) != 0) {
                    moby->state = TURRET_SHOOTS;
                    MobySetAnimation(moby, TURRET_ANIM_SHOOTS, 0);
                    vars->timer = scale_ticks(120);
                    vars->fire_timer = scale_ticks(20);
                    return;
                }
            }
            if (vars->starts_up != 0) {
                return;
            }
            if (FastDecTimer(&vars->idle_timer) == 0) {
                return;
            }
            vars->may_retract = 1;
            return;
        case TURRET_SHOOTS: {
            float turn, phase, swing;
            int no_target;

            if (vars->sweeps_back != 0) {
                turn = -machinegun_turret_aiming_phase_increment_gp;
            } else {
                turn = machinegun_turret_aiming_phase_increment_gp;
            }
            phase = FastAddRots(vars->sweep_angle, turn);
            vars->sweep_angle = phase;
            /* BUG: the yaw is in radians already; so each turret only starts at another place in its swing */
            phase = FastAddRots(phase, vars->start_yaw * DEG_TO_RAD);
            {
                Vec4 *axis = &l14_cuboids[vars->sweep_cuboid].axis[1];

                swing = FastSin(phase);
                FastVecScale(goal, axis, swing);
                FastVecAdd(goal, goal, &l14_cuboids[vars->sweep_cuboid].pos);
            }
            moby->rot.z = fast_atan2(goal[0] - moby->pos.x, goal[1] - moby->pos.y);
            FastDecTimer(&vars->fire_timer);
            if (oltanis_frame_count % machinegun_turret_firing_cadence_divisor_gp == 0) {
                switch (random_integer_below(3)) {
                    case 0:
                        vec_scale_to_length(pos, &moby->rot_row2,
                                            machinegun_turret_center_bolt_spawn_base_offset_magnitude_gp);
                        break;
                    case 1:
                        vec_scale_to_length(pos, &moby->rot_row2,
                                            machinegun_turret_off_center_bolt_spawn_base_offset_magnitude_gp);
                        vec_scale_to_length(side, &moby->rot_row1,
                                            machinegun_turret_bolt_spawn_symmetric_offset_magnitude_gp);
                        FastVecAdd(pos, pos, side);
                        break;
                    default:
                        vec_scale_to_length(pos, &moby->rot_row2,
                                            machinegun_turret_off_center_bolt_spawn_base_offset_magnitude_gp);
                        vec_scale_to_length(side, &moby->rot_row1,
                                            -machinegun_turret_bolt_spawn_symmetric_offset_magnitude_gp);
                        FastVecAdd(pos, pos, side);
                        break;
                }
                vec_scale_to_length(step, &moby->rot_row0,
                                    machinegun_turret_bolt_spawn_launch_axis_offset_magnitude_gp);
                FastVecAdd(pos, pos, step);
                FastVecAdd(pos, pos, &moby->pos);
                vec_scale_to_length(step, &moby->rot_row0,
                                    machinegun_turret_bolt_launch_vector_magnitude_gp * g_frame_time);
                if (vars->fire_timer == 0) {
                    set_moby_color(spawn_flying_bolt(pos, step, (int)moby, 1), 224, 224, 224);
                }
            }
            target = FindNearestTargetMoby(moby, TURRET_RANGE, &lock);
            no_target = target == LOCK_NONE || is_point_in_cuboid(&lock, vars->wake_cuboid) == 0;
            if (no_target == 0) {
                return;
            }
            if (FastDecTimer(&vars->timer) == 0) {
                return;
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) == 0) {
                return;
            }
            target = moby->seq;
            if (target != 3) {
                return;
            }
            vars->idle_timer = scale_ticks(machinegun_turret_target_wait_timeout_frames_gp);
            moby->state = TURRET_WATCHES;
            MobySetAnimation(moby, TURRET_ANIM_WATCHES, 0);
            moby->anim_speed = 1.0f;
            return;
        }
        case TURRET_GOES_DOWN: {
            float left = (float)vars->timer * vars->inv_move_time;

            moby->pos.z = vars->top_z - (machinegun_turret_retraction_depth_gp +
                                         (0.0f - machinegun_turret_retraction_depth_gp) * left);
            moby->rot.z = vars->start_yaw + (vars->sweep_angle - vars->start_yaw) * left;
        }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->seq == TURRET_ANIM_GOES_DOWN) {
                    MobySetAnimation(moby, TURRET_ANIM_HIDDEN, 0);
                    moby->anim_speed = 1.0f;
                }
            }
            if (vars->timer < scale_ticks(machinegun_turret_rise_time >> 1)) {
                moby->collision = 0;
            }
            if (FastDecTimer(&vars->timer) == 0) {
                return;
            }
            moby->rot.z = vars->start_yaw;
            moby->state = TURRET_HIDES;
            vars->timer = scale_ticks(60);
            vars->activated = 0;
            vars->rise_timer = scale_ticks(vars->rise_delay);
            moby->pos.z = vars->top_z - machinegun_turret_retraction_depth_gp;
            moby->flags = moby->flags & ~MOBY_IS_TARGET;
            return;
        case TURRET_DIES:
            spawn_explosion(moby, &vars->info.velocity, &moby->pos, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 0,
                            15.0f, 1, 1, -1, 0);
            DeleteMoby(moby);
            return;
        default:
            return;
    }
}

/* Takes the hits of this frame, but not those of turrets and of their bolts. A turret with no health left dies, for
   good. */
void process_machinegun_turret_hit_reactions(struct Moby *moby) {
    TurretVars *vars = (TurretVars *)moby->pvars;
    int result;
    float damage = 0.0f;
    HitMessage *hit;
    int response;
    float health;

    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit != 0) {
        if (hit->source != 0) {
            int source_class = ((struct Moby *)hit->source)->oclass;

            if (source_class == moby->oclass || source_class == MOBY_CLASS_TURRET_BOLT) {
                hit = 0;
            }
        }
    }
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != TURRET_DIES) {
        health = vars->info.health - damage;
        vars->info.health = health;
        if (health <= 0.0f) {
            response = HIT_KILLS;
        }
        switch (response) {
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->fade.color[0] = 100;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                vars->fade.color[0] = 200;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                moby->state = TURRET_DIES;
                moby->flags &= ~MOBY_IS_TARGET;
                vars->fade.color[0] = 240;
                SetDeathBits(moby, 0, -1);
                break;
        }
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
}

/* Lets all turrets of the group that hide come up. */
void activate_waiting_turrets_in_group(s32 group) {
    short *member = oltanis_moby_groups[group];

    if (member != 0) {
        struct Moby *mobys = oltanis_mobys;

        do {
            struct Moby *moby = &mobys[*member & 0x7FFF];
            int state = moby->state;

            if (state == TURRET_HIDES) {
                ((TurretVars *)moby->pvars)->activated = 1;
            }
        } while (*member++ >= 0);
    }
}

/* Sends the turrets of the group down again if all of them are ready for it: they had no target for a while
   (may_retract, which stays set when one shoots again), or go down or are down already. Returns whether it did that (0
   for an empty group).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002b4500. */
int try_retract_turret_group(int group) {
    short *member = oltanis_moby_groups[group];
    struct Moby *mobys;
    struct Moby *turret;
    struct Moby *moby;
    TurretVars *vars;
    int state;
    int number;
    float inv_move_time;
    float anim_speed;

    if (member == 0) {
        return 0;
    }
    mobys = oltanis_mobys;
    do {
        state = *(unsigned short *)member & 0x7FFF; /* its number */
        turret = &mobys[state];
        if (((TurretVars *)turret->pvars)->may_retract == 0) {
            state = turret->state;
            if (state != TURRET_GOES_DOWN && state != TURRET_HIDES) {
                return 0;
            }
        }
    } while (*member++ >= 0);
    member = oltanis_moby_groups[group];
    do {
        number = *(unsigned short *)member & 0x7FFF;
        moby = &oltanis_mobys[number];
        if (moby->state == TURRET_WATCHES) {
            vars = (TurretVars *)moby->pvars;
            MobySetAnimation(moby, TURRET_ANIM_GOES_DOWN, 0);
            moby->state = TURRET_GOES_DOWN;
            number = scale_ticks(machinegun_turret_rise_time);
            vars->timer = number;
            inv_move_time = 1.0f / IntToFloat((short)number);
            anim_speed = 1.0f / (vars->timer * machinegun_turret_rise_anim_scale);
            vars->inv_move_time = inv_move_time;
            moby->anim_speed = anim_speed;
            vars->sweep_angle = moby->rot.z;
            vars->activated = 0;
            vars->may_retract = 0;
        }
    } while (*member++ >= 0);
    return 1;
}

/* Whether a turret of the group is activated, or all of them are gone (also: there is no group). */
int is_turret_group_activated_or_empty(int group) {
    unsigned short *member = (unsigned short *)oltanis_moby_groups[group];
    int alive = 0;
    struct Moby *mobys;

    /* KEPT: the jumps; a plain loop gives other code */
    if (member) {
        goto scan;
    }
yes:
    return 1;
scan:
    mobys = oltanis_mobys;
    do {
        unsigned short number = *member;
        struct Moby *moby = &mobys[number & 0x7FFF];
        int state = (signed char)moby->state;
        TurretVars *vars = (TurretVars *)moby->pvars;

        if (state >= 0) {
            alive++;
        }
        if (state >= 0 && vars->activated) {
            goto yes;
        }
        member++;
        if ((short)number < 0) {
            return alive == 0;
        }
    } while (1);
}

/* The loop of is_turret_group_activated_or_empty: in the game the two are one function (config/overlays/joined.tsv). */
INCLUDE_ASM("asm/overlays", func_L14_002B58E4);

/* ---- Hovertank that throws bombs (moby 31) ---- */

/* The error texts call it a hovertank. It has one path in, one path out, and one between them: it hovers at one end of
   that, throws its bombs at the places of the bomb path, and crosses to the other end when its target comes near. */
typedef struct HovertankVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 */
    TargetLock
        lock; /* 0x70 up to 0xC0: its target, the hero if there is none; LOCK_NONE: nobody is inside bound_path */
    f32 bob_phase; /* 0xC0 */
    f32 bob_offset; /* 0xC4 */
    f32 wobble_a; /* 0xC8 */
    f32 wobble_b; /* 0xCC */
    s32 intro_path; /* 0xD0 it comes along this one the first time */
    s32 bound_path; /* 0xD4 the shape that a target has to be in */
    s32 bomb_path; /* 0xD8 a bomb for each point */
    s32 cross_path; /* 0xDC from the end of the intro path to the end of the exit path */
    u8 pad_E0[4];
    f32 turn_vel; /* 0xE4 */
    s32 seg; /* 0xE8 where it is on its path: the point behind it */
    f32 along; /* 0xEC metres from there */
    Vec4A velocity; /* 0xF0 */
    s16 next_bomb; /* 0x100 */
    s16 aim_timer; /* 0x102 */
    f32 aim_from; /* 0x104 the angle of the gun when it began to turn */
    s32 voice; /* 0x108 */
    s32 at_exit; /* 0x10C 1: it is at the side of the exit path, and leaves and comes back along that */
    Manip gun; /* 0x110 of joint 0 */
    s32 exit_path; /* 0x150 */
    f32 turn_stiffness; /* 0x154 of the spring that turns it to goal_yaw */
    f32 turn_damping; /* 0x158 */
    f32 turn_limit; /* 0x15C */
    f32 tilt; /* 0x160 how much it rolls */
    f32 tilt_vel; /* 0x164 */
    f32 bob_rate; /* 0x168 how fast it bobs */
    f32 bob_rate_vel; /* 0x16C */
    f32 stiffness; /* 0x170 of the spring that pulls it to goal while it hovers */
    f32 damping; /* 0x174 */
    f32 limit; /* 0x178 */
    f32 goal_yaw; /* 0x17C */
    f32 goal[4]; /* 0x180 */
} HovertankVars;
typedef char hovertank_vars_size[(0x190 == sizeof(HovertankVars)) ? 1 : -1];

enum HovertankState {
    HOVERTANK_STARTS = 0,
    HOVERTANK_WAITS = 1, /* hidden, until a target is inside bound_path */
    HOVERTANK_COMES = 2,
    HOVERTANK_LEAVES = 3, /* the target is gone: back along the path of its side (at_exit) */
    HOVERTANK_HOVERS = 4,
    HOVERTANK_AIMS = 5,
    HOVERTANK_THROWS = 6,
    HOVERTANK_CROSSES = 7,
    HOVERTANK_STATE_8 = 8, /* nothing sets it */
    HOVERTANK_DIES = 9
};

extern char hovertank_no_intro_path_msg[]; /* "Hovertank with no introPath. UID: %d" */
extern char hovertank_empty_intro_path_msg[]; /* "Hovertank with a intro path that has no points. UID: %d" */
extern char hovertank_no_bound_path_msg[]; /* the same for the boundPath, bombPath and exit Path */
extern char hovertank_empty_bound_path_msg[];
extern char hovertank_no_bomb_path_msg[];
extern char hovertank_empty_bomb_path_msg[];
extern char hovertank_no_exit_path_msg[];
extern char hovertank_empty_exit_path_msg[];
extern float g_frame_time_sq MACRO_ADDR;
extern float hovertank_tilt_amount SDATA(hovertank_tilt_amount); /* 0.1 */
/* How far it goes per frame at 60 Hz: 0.15 m each */
extern float hovertank_intro_exit_path_step_distance SDATA(hovertank_intro_exit_path_step_distance);
extern float hovertank_traversal_path_step_distance SDATA(hovertank_traversal_path_step_distance);
extern float hovertank_retrace_path_step_distance SDATA(hovertank_retrace_path_step_distance);
extern int hovertank_bomb_aim_duration_frames SDATA(hovertank_bomb_aim_duration_frames); /* 30 ticks */
extern int hovertank_aim_return_duration_frames SDATA(hovertank_aim_return_duration_frames); /* 180 ticks */
extern int hovertank_bomb_flight_duration_frames SDATA(hovertank_bomb_flight_duration_frames); /* 45 ticks */
extern float hovertank_bomb_gravity SDATA(hovertank_bomb_gravity); /* 25 m/s2 */
extern int hovertank_bomb_fuse_frames SDATA(hovertank_bomb_fuse_frames); /* 120 ticks */
extern float hovertank_path_traversal_trigger_distance SDATA(hovertank_path_traversal_trigger_distance); /* 10 m */
/* The springs for its place and its yaw: stiffness, damping, limit (0 for none) */
extern float hovertank_intro_exit_position_stiffness SDATA(hovertank_intro_exit_position_stiffness);
extern float hovertank_position_velocity_damping SDATA(hovertank_position_velocity_damping);
extern float hovertank_position_velocity_limit SDATA(hovertank_position_velocity_limit);
extern float hovertank_intro_exit_heading_stiffness SDATA(hovertank_intro_exit_heading_stiffness);
extern float hovertank_heading_velocity_damping SDATA(hovertank_heading_velocity_damping);
extern float hovertank_heading_velocity_limit SDATA(hovertank_heading_velocity_limit);
extern float hovertank_retrace_and_traversal_position_stiffness
    SDATA(hovertank_retrace_and_traversal_position_stiffness);
extern float hovertank_retrace_and_traversal_heading_stiffness SDATA(hovertank_retrace_and_traversal_heading_stiffness);

void process_hovertank_hit_reactions(struct Moby *moby);
void update_hovertank_target(struct Moby *moby);
extern void ease_hovertank_position_and_heading(struct Moby *moby, float *goal, float goal_yaw, float stiffness,
                                                float damping, float limit, float turn_stiffness, float turn_damping,
                                                float turn_limit);
void update_hovertank_oscillation(struct Moby *moby);
void initialize_hovertank_path_segment_lengths(struct Moby *moby);
void hide_hovertank_and_release_voice(struct Moby *moby);
void initialize_hovertank_path_retrace(struct Moby *moby);
void initialize_hovertank_path_following(struct Moby *moby);
void emit_hovertank_exhaust_puffs(struct Moby *moby);
extern int advance_hovertank_along_path(struct Moby *moby, LevelPath *path, s32 *seg, float *along, float *velocity,
                                        float *turn_vel, float step, float stiffness, float damping, float limit,
                                        float turn_stiffness, float turn_damping, float turn_limit);
void emit_hovertank_bomb_release_effects(struct Moby *moby, float *muzzle, float angle);
struct Moby *spawn_hovertank_piece(struct Moby *owner, float angle, void *pos);

/* Animations (Moby.seq). */
#define HOVERTANK_ANIM_HOVERS 0
#define HOVERTANK_ANIM_THROWS 1
#define HOVERTANK_ANIM_HIT 2

/* Hovertank. While a target is inside its bound path it comes in, hovers, and throws a row of bombs; it goes on with
   the next row three seconds later. A target within 10 m makes it cross to its other place. Without a target it goes
   away and hides. */
void hovertank_update(struct Moby *moby) {
    HovertankVars *vars = (HovertankVars *)moby->pvars;
    float v[12]; /* three vectors */
    float *goal;
    Manip *gun;
    float gun_goal;
    float angle;
    float frames;
    float gravity;
    float step;

    if (moby->anim_flags & MOBY_ANIM_LOOPED) {
        if (moby->seq == moby->next_seq && moby->seq != HOVERTANK_ANIM_HOVERS) {
            if (moby->seq == HOVERTANK_ANIM_HIT) {
                MobyBlendAnimation(moby, HOVERTANK_ANIM_HOVERS, 0, 10);
            } else {
                MobySetAnimation(moby, HOVERTANK_ANIM_HOVERS, 0);
            }
        }
    }
    goal = vars->goal;
    process_hovertank_hit_reactions(moby);
    update_hovertank_target(moby);
    ease_hovertank_position_and_heading(moby, goal, vars->goal_yaw, vars->stiffness, vars->damping, vars->limit,
                                        vars->turn_stiffness, vars->turn_damping, vars->turn_limit);
    update_hovertank_oscillation(moby);
    emit_hovertank_exhaust_puffs(moby);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, oltanis_camera_pos) < 40.0f && moby->state != HOVERTANK_STARTS &&
            moby->state != HOVERTANK_WAITS && moby->state != HOVERTANK_DIES) {
            set_ground_height_band(moby);
        }
    }
    switch (moby->state) {
        case HOVERTANK_STARTS: {
            LevelPath *path;
            if (vars->intro_path == -1) {
                STUB_printf(hovertank_no_intro_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            path = oltanis_paths[vars->intro_path];
            if (path->count == 0) {
                STUB_printf(hovertank_empty_intro_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (vars->bound_path == -1) {
                STUB_printf(hovertank_no_bound_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (oltanis_paths[vars->bound_path]->count == 0) {
                STUB_printf(hovertank_empty_bound_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (vars->bomb_path == -1) {
                STUB_printf(hovertank_no_bomb_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (oltanis_paths[vars->bomb_path]->count == 0) {
                STUB_printf(hovertank_empty_bomb_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (vars->exit_path == -1) {
                STUB_printf(hovertank_no_exit_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (oltanis_paths[vars->exit_path]->count == 0) {
                STUB_printf(hovertank_empty_exit_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            qcopy(&moby->pos, &path->points[0]);
            FastVecSub(v, &path->points[1], &moby->pos);
            gun = &vars->gun;
            moby->rot.z = fast_atan2(v[0], v[1]);
            vars->tilt = hovertank_tilt_amount;
            vars->tilt_vel = 0.0f;
            vars->bob_rate = 0.0f;
            vars->bob_rate_vel = 0.0f;
            initialize_hovertank_path_segment_lengths(moby);
            vars->voice = -1;
            moby->update_dist = 128;
            moby->state = HOVERTANK_WAITS;
            hide_hovertank_and_release_voice(moby);
            FastMemSet(gun, 0, 64);
            AttachManipulator(moby, 0, gun);
            moby->shadow_range = 32;
            break;
        }
        case HOVERTANK_WAITS:
            if (vars->lock.result != LOCK_NONE) {
                moby->state = HOVERTANK_COMES;
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->collision = moby->pclass->collision;
                initialize_hovertank_path_following(moby);
            }
            break;
        case HOVERTANK_COMES: {
            LevelPath *path;
            if (vars->at_exit == 0) {
                path = oltanis_paths[vars->intro_path];
            } else {
                path = oltanis_paths[vars->exit_path];
            }
            if (vars->lock.result == LOCK_NONE) {
                moby->state = HOVERTANK_LEAVES;
            } else if (advance_hovertank_along_path(
                           moby, path, &vars->seg, &vars->along, &vars->velocity, &vars->turn_vel,
                           hovertank_intro_exit_path_step_distance * frame_scale,
                           hovertank_intro_exit_position_stiffness, hovertank_position_velocity_damping,
                           hovertank_position_velocity_limit, hovertank_intro_exit_heading_stiffness,
                           hovertank_heading_velocity_damping, hovertank_heading_velocity_limit) != 0) {
                qcopy(vars->goal, &LAST_POINT(path));
                path = oltanis_paths[vars->cross_path];
                if (vars->at_exit == 0) {
                    qcopy(v, &path->points[0]);
                    qcopy(&v[4], &LAST_POINT(path));
                } else {
                    qcopy(v, &LAST_POINT(path));
                    qcopy(&v[4], &path->points[0]);
                }
                FastVecSub(&v[8], &v[4], v);
                vars->goal_yaw = fast_atan2(v[8], v[9]);
                vars->stiffness = hovertank_intro_exit_position_stiffness;
                vars->damping = hovertank_position_velocity_damping;
                vars->limit = hovertank_position_velocity_limit;
                vars->turn_stiffness = hovertank_intro_exit_heading_stiffness;
                vars->turn_damping = hovertank_heading_velocity_damping;
                vars->turn_limit = hovertank_heading_velocity_limit;
                moby->state = HOVERTANK_HOVERS;
                vars->aim_from = 0.0f;
                vars->aim_timer = 0;
            }
            break;
        }
        case HOVERTANK_LEAVES: {
            LevelPath *path;
            if (vars->at_exit == 0) {
                path = oltanis_paths[vars->intro_path];
            } else {
                path = oltanis_paths[vars->exit_path];
            }
            if (vars->lock.result != LOCK_NONE) {
                moby->state = HOVERTANK_COMES;
            } else if (advance_hovertank_along_path(
                           moby, path, &vars->seg, &vars->along, &vars->velocity, &vars->turn_vel,
                           -(hovertank_retrace_path_step_distance * frame_scale),
                           hovertank_retrace_and_traversal_position_stiffness, hovertank_position_velocity_damping,
                           hovertank_position_velocity_limit, hovertank_retrace_and_traversal_heading_stiffness,
                           hovertank_heading_velocity_damping, hovertank_heading_velocity_limit) != 0) {
                moby->state = HOVERTANK_WAITS;
                hide_hovertank_and_release_voice(moby);
            }
            break;
        }
        case HOVERTANK_HOVERS:
            gun_goal = 0.0f;
            angle = cosine_interpolate(gun_goal, vars->aim_from,
                                       (float)vars->aim_timer /
                                           IntToFloat(scale_ticks(hovertank_aim_return_duration_frames)));
            build_axis_rotation_quaternion(&vars->gun.quat, 2, angle);
            if (vec_distance_xy(&moby->pos, &vars->lock.moby->pos) < hovertank_path_traversal_trigger_distance) {
                if (vars->at_exit == 0) {
                    vars->seg = 0;
                    vars->along = 0.0f;
                } else {
                    vars->seg = oltanis_paths[vars->cross_path]->count - 2;
                    vars->along = oltanis_paths[vars->cross_path]->points[vars->seg].w;
                }
                moby->state = HOVERTANK_CROSSES;
                vars->turn_vel = 0.0f;
                clear_vector(&vars->velocity);
            } else if (vars->lock.result == LOCK_NONE) {
                moby->state = HOVERTANK_LEAVES;
                initialize_hovertank_path_retrace(moby);
            } else if (FastDecTimer(&vars->aim_timer) != 0) {
                if (moby->next_seq != HOVERTANK_ANIM_HIT) {
                    moby->state = HOVERTANK_AIMS;
                    vars->aim_timer = scale_ticks(hovertank_bomb_aim_duration_frames);
                    vars->aim_from = 0.0f;
                    vars->next_bomb = 0;
                }
            }
            break;
        case HOVERTANK_CROSSES:
            step = hovertank_traversal_path_step_distance * frame_scale;
            if (vars->at_exit == 1) {
                step = -step;
            }
            if (advance_hovertank_along_path(
                    moby, oltanis_paths[vars->cross_path], &vars->seg, &vars->along, &vars->velocity, &vars->turn_vel,
                    step, hovertank_retrace_and_traversal_position_stiffness, hovertank_position_velocity_damping,
                    hovertank_position_velocity_limit, hovertank_retrace_and_traversal_heading_stiffness,
                    hovertank_heading_velocity_damping, hovertank_heading_velocity_limit) != 0) {
                LevelPath *path;
                moby->state = HOVERTANK_HOVERS;
                if (vars->at_exit == 0) {
                    vars->at_exit = 1;
                } else {
                    vars->at_exit = 0;
                }
                path = oltanis_paths[vars->cross_path];
                if (vars->at_exit == 0) {
                    qcopy(v, &path->points[0]);
                    qcopy(&v[4], &LAST_POINT(path));
                } else {
                    qcopy(v, &LAST_POINT(path));
                    qcopy(&v[4], &path->points[0]);
                }
                vars->stiffness = hovertank_retrace_and_traversal_position_stiffness;
                vars->damping = hovertank_position_velocity_damping;
                vars->limit = hovertank_position_velocity_limit;
                vars->turn_stiffness = hovertank_retrace_and_traversal_heading_stiffness;
                vars->turn_damping = hovertank_heading_velocity_damping;
                vars->turn_limit = hovertank_heading_velocity_limit;
                FastVecSub(&v[8], &v[4], v);
                vars->goal_yaw = fast_atan2(v[8], v[9]);
                qcopy(vars->goal, v);
            }
            break;
        case HOVERTANK_AIMS: {
            LevelPath *bombs = oltanis_paths[vars->bomb_path];

            gun_goal = FastSubRots(fast_atan2(bombs->points[vars->next_bomb].x - moby->pos.x,
                                              bombs->points[vars->next_bomb].y - moby->pos.y),
                                   moby->rot.z);
            angle = cosine_interpolate(gun_goal, vars->aim_from,
                                       (float)vars->aim_timer /
                                           IntToFloat(scale_ticks(hovertank_bomb_aim_duration_frames)));
            build_axis_rotation_quaternion(&vars->gun.quat, 2, angle);
            if (moby->next_seq == HOVERTANK_ANIM_HIT) { /* it was hit */
                moby->state = HOVERTANK_HOVERS;
                vars->aim_timer = scale_ticks(hovertank_aim_return_duration_frames);
            } else if (FastDecTimer(&vars->aim_timer) != 0) {
                vars->aim_from = angle;
                moby->state = HOVERTANK_THROWS;
                MobySetAnimation(moby, HOVERTANK_ANIM_THROWS, 0);
            }
            break;
        }
        case HOVERTANK_THROWS:
            if (moby_anim_passes_frame(moby, 3.0f) != 0) {
                frames = (float)scale_ticks(hovertank_bomb_flight_duration_frames);
                build_axis_rotation_quaternion(&vars->gun.quat, 2, vars->aim_from);
                moby_point_position(moby, 1, v);
                FastVecSub(&v[4], &oltanis_paths[vars->bomb_path]->points[vars->next_bomb], v);
                v[6] = 0.0f;
                FastVecScale(&v[4], &v[4], 1.0f / frames);
                gravity = hovertank_bomb_gravity * g_frame_time_sq;
                /* BUG: this goes into the info block, not into v[6], so the bomb only falls */
                vars->info.velocity.z = -((v[2] - oltanis_paths[vars->bomb_path]->points[vars->next_bomb].z) +
                                          -gravity * (frames * frames) * 0.5f) /
                                        frames;
                create_tank_bomb((int)moby, v, &v[4], gravity, scale_ticks(hovertank_bomb_fuse_frames));
                emit_hovertank_bomb_release_effects(moby, v, vars->aim_from);
                vars->next_bomb++;
                if (vars->next_bomb >= oltanis_paths[vars->bomb_path]->count) {
                    moby->state = HOVERTANK_HOVERS;
                    vars->aim_timer = scale_ticks(hovertank_aim_return_duration_frames);
                } else {
                    vars->aim_timer = scale_ticks(hovertank_bomb_aim_duration_frames);
                    moby->state = HOVERTANK_AIMS;
                }
            }
            break;
        case HOVERTANK_DIES: {
            int voice;
            moby_point_position(moby, 2, v);
            spawn_hovertank_piece(moby, moby->rot.z, v);
            moby_point_position(moby, 3, v);
            spawn_hovertank_piece(moby, FastAddRots(moby->rot.z, DEG(180)), v);
            spawn_explosion(moby, &vars->info.velocity, &moby->pos, 0.0f, 0.0f, 5, 2, 6, 4.0f, 1.0f, 9.0f, 1.0f, 1,
                            15.0f, 1, 1, -1, 0);
            voice = vars->voice;
            STOP_VOICE_OF(moby, voice)
            vars->voice = -1;
            DeleteMoby(moby);
            return;
        }
    }
    if (moby->state > HOVERTANK_WAITS && moby->state != HOVERTANK_DIES) {
        if (voice_is_playing(moby, vars->voice) == 0) {
            vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
        }
    }
}

#define TURRET_SHOT_CLASS 880 /* of the machine-gun turret on Umbris */

/* Takes the hits of this frame, but not those of hovertanks. A stronger one shakes it, and it stops aiming.
   BUG (assumed): it also leaves out the shots of the machine-gun turret of Umbris, but its own bombs are moby 1193. */
void process_hovertank_hit_reactions(struct Moby *moby) {
    HovertankVars *vars = (HovertankVars *)moby->pvars;
    int result;
    float damage;
    HitMessage *hit;
    int response;
    float health;

    if (moby->state == HOVERTANK_STARTS || moby->state == HOVERTANK_DIES) {
        return;
    }
    moby->scale = moby->pclass->scale;
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit != 0) {
        if (hit->source != 0) {
            int source_class = ((struct Moby *)hit->source)->oclass;

            if (source_class == moby->oclass || source_class == TURRET_SHOT_CLASS) {
                hit = 0;
            }
        }
    }
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != HOVERTANK_DIES) {
        health = vars->info.health - damage;
        vars->info.health = health;
        if (health <= 0.0f) {
            response = HIT_KILLS;
        }
        switch (response) {
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                MobyBlendAnimation(moby, HOVERTANK_ANIM_HIT, 0, 5);
                moby->anim_speed = 1.75f;
                /* fall through */
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->fade.color[0] = 250;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                moby->state = HOVERTANK_DIES;
                moby->flags &= ~MOBY_IS_TARGET;
                vars->fade.color[0] = 250;
                SetDeathBits(moby, 0, -1);
                break;
        }
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->fade);
}

extern float hovertank_vertical_oscillation_amplitude SDATA(hovertank_vertical_oscillation_amplitude); /* 0.25 */
extern float hovertank_vertical_oscillation_phase_increment_target
    SDATA(hovertank_vertical_oscillation_phase_increment_target); /* 0.035 */
extern float hovertank_rotation_oscillation_first_phase_increment
    SDATA(hovertank_rotation_oscillation_first_phase_increment); /* 0.05 */
extern float hovertank_rotation_oscillation_second_phase_increment
    SDATA(hovertank_rotation_oscillation_second_phase_increment); /* 0.025 */

/* It rolls, and more so while it flies along a path; only when it hovers it also bobs up and down. */
void update_hovertank_oscillation(struct Moby *moby) {
    int whole_state = moby->state; /* KEPT: with one variable the code is 4 bytes shorter */
    unsigned char state = whole_state;
    HovertankVars *vars = (HovertankVars *)moby->pvars;
    float tilt;

    if (state == HOVERTANK_STARTS || state == HOVERTANK_DIES || state == HOVERTANK_WAITS) {
        return;
    }
    tilt = hovertank_tilt_amount;
    if ((whole_state >= HOVERTANK_COMES && whole_state <= HOVERTANK_LEAVES) || state == HOVERTANK_CROSSES) {
        tilt = tilt * 1.5f;
    } else {
        Spring(&vars->bob_rate, hovertank_vertical_oscillation_phase_increment_target, &vars->bob_rate_vel, 0.002f,
               0.2f, 0.0f);
        bob_moby(hovertank_vertical_oscillation_amplitude, vars->bob_rate, moby, &vars->bob_phase, &vars->bob_offset);
    }
    Spring(&vars->tilt, tilt, &vars->tilt_vel, 0.003f, 0.2f, 0.0f);
    wobble_moby(moby, &vars->wobble_a, &vars->wobble_b, vars->tilt,
                hovertank_rotation_oscillation_first_phase_increment,
                hovertank_rotation_oscillation_second_phase_increment);
}

/* Looks for a target inside the bound path. Without one lock.moby is the hero, so that the distance is known. */
void update_hovertank_target(struct Moby *moby) {
    HovertankVars *vars = (HovertankVars *)moby->pvars;

    if (moby->state != HOVERTANK_STARTS && moby->state != HOVERTANK_DIES) {
        LevelPath *bound = oltanis_paths[vars->bound_path];

        FindNearestEligibleMoby(255.0f, moby, &vars->lock, 0, 0, bound->points, bound->count);
        if (vars->lock.moby == 0) {
            vars->lock.moby = g_hero.moby;
        }
    }
}

/* Works out how long the pieces of three of its paths are. */
void initialize_hovertank_path_segment_lengths(struct Moby *moby) {
    HovertankVars *vars = (HovertankVars *)moby->pvars;
    LevelPath *path;
    int i;

    path = oltanis_paths[vars->intro_path];
    for (i = 0; i < path->count - 1; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
    }
    path = oltanis_paths[vars->exit_path];
    for (i = 0; i < path->count - 1; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
    }
    path = oltanis_paths[vars->cross_path];
    for (i = 0; i < path->count - 1; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
    }
    vars->at_exit = 0;
}

/* Moves it `step` metres along a path, with a spring, and turns it to where it goes; returns whether it is at the end
   of the path. */
int advance_hovertank_along_path(struct Moby *moby, LevelPath *path, s32 *seg, float *along, float *velocity,
                                 float *turn_vel, float step, float stiffness, float damping, float limit,
                                 float turn_stiffness, float turn_damping, float turn_limit) {
    float goal[4];
    int at_end = sample_path(path, goal, seg, along, 0, step);

    Spring(&moby->pos.x, goal[0], velocity, stiffness, damping, limit);
    Spring(&moby->pos.y, goal[1], velocity + 1, stiffness, damping, limit);
    Spring(&moby->pos.z, goal[2], velocity + 2, stiffness, damping, limit);
    MobySpringTurn(moby, fast_atan2(velocity[0], velocity[1]), turn_vel, turn_stiffness, turn_damping, turn_limit);
    return at_end != 0;
}

/* While it hovers: springs to its place and its yaw. */
void ease_hovertank_position_and_heading(struct Moby *moby, float *goal, float goal_yaw, float stiffness, float damping,
                                         float limit, float turn_stiffness, float turn_damping, float turn_limit) {
    HovertankVars *vars;
    int state = moby->state;

    if ((state >= HOVERTANK_HOVERS && state <= HOVERTANK_THROWS) || state == HOVERTANK_STATE_8) {
        vars = (HovertankVars *)moby->pvars;
        Spring(&moby->pos.x, goal[0], &vars->velocity.x, stiffness, damping, limit);
        Spring(&moby->pos.y, goal[1], &vars->velocity.y, stiffness, damping, limit);
        Spring(&moby->pos.z, goal[2], &vars->velocity.z, stiffness, damping, limit);
        MobySpringTurn(moby, goal_yaw, &vars->turn_vel, turn_stiffness, turn_damping, turn_limit);
    }
}

extern char hovertank_bomb_release_flash[]; /* the light of the flash, for spawn_flash_light */

/* When it throws a bomb: six puffs of smoke in front of the gun, and 16 streaks that fly forwards in a cone.
   `angle` is that of the gun, seen from the tank. */
void emit_hovertank_bomb_release_effects(struct Moby *moby, float *muzzle, float angle) {
    float step[4], pos[4], axis[4], out[4], middle[4];
    float a = FastAddRots(angle, moby->rot.z);
    int i;

    step[0] = FastCos(a) * 0.8f;
    step[1] = FastSin(a) * 0.8f;
    step[2] = 0.0f;
    FastVecAdd(pos, muzzle, step);
    for (i = 5; i >= 0; i--) {
        int spin = random_integer_below(2);
        float size;
        int color;
        Particle *puff;

        if (random_integer_below(2)) {
            spin = -spin;
        }
        size = random_float_between(40000.0f, 150000.0f);
        color = random_int_between(10, 127);
        {
            int green = (color << 8) | 0x7F000000;

            color = color | ((color << 16) | green); /* a grey */
        }
        puff = spawn_drifting_glow_particle(pos, 0.2f, 1.0f, 1.01f, spin, oltanis_zero_vector, size, color);
        if (puff) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;

            puff->timer = scale_ticks(120);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
    }
    qcopy(axis, step);
    FastVecScale(step, step, 0.0625f);
    step[2] = random_float_between(0.025f, 0.06f);
    qcopy(middle, pos);
    {
        int n;
        float turn = 0.6283f; /* BUG: 36 degrees, so 16 of them go round 1.6 times */

        for (n = 0; n < 16; n++) {
            a = randf_sym(0.0f, 0.5f);
            rotate_vector_around_axis(out, step, axis, (float)n * turn + a);
            pos[0] = middle[0] + randf_sym(0.0f, 0.2f);
            pos[1] = middle[1] + randf_sym(0.0f, 0.2f);
            pos[2] = middle[2] + randf_sym(0.0f, 0.2f);
            spawn_streak_particle(pos, out);
        }
    }
    spawn_flash_light(hovertank_bomb_release_flash, middle, 0, 0);
}

/* The target is gone: puts it on the last piece of the path of its side (at_exit), for the way back.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002b5c30. */
void initialize_hovertank_path_retrace(struct Moby *moby) {
    HovertankVars *vars = (HovertankVars *)moby->pvars;
    LevelPath *path;
    int seg;

    if (vars->at_exit == 0) {
        path = oltanis_paths[vars->intro_path];
    } else {
        path = oltanis_paths[vars->exit_path];
    }
    seg = path->count - 2;
    vars->seg = seg;
    vars->along = path->points[seg].w;
    vars->turn_vel = 0.0f;
    clear_vector(&vars->velocity);
}

/* Hides it and stops its sound. */
void hide_hovertank_and_release_voice(struct Moby *moby) {
    HovertankVars *vars = (HovertankVars *)moby->pvars;
    int voice;

    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    moby->collision = 0;
    voice = vars->voice;
    STOP_VOICE_OF(moby, voice)
    vars->voice = -1;
}

/* Puts it at the start of the path it comes on, and looks along that.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002b5d18. */
void initialize_hovertank_path_following(struct Moby *moby) {
    float tilt = hovertank_tilt_amount * 1.5f;
    HovertankVars *vars = (HovertankVars *)moby->pvars;
    LevelPath *path;
    float ahead[4] __attribute__((aligned(16)));

    vars->seg = 0;
    vars->tilt = tilt;
    vars->along = 0.0f;
    vars->tilt_vel = 0.0f;
    vars->bob_rate = 0.0f;
    vars->bob_rate_vel = 0.0f;
    vars->bob_phase = 0.0f;
    vars->bob_offset = 0.0f;
    if (vars->at_exit == 0) {
        path = oltanis_paths[vars->intro_path];
    } else {
        path = oltanis_paths[vars->exit_path];
    }
    qcopy(&moby->pos, &path->points[0]);
    FastVecSub(ahead, &path->points[1], &moby->pos);
    moby->rot.z = fast_atan2(ahead[0], ahead[1]);
    vars->turn_vel = 0.0f;
    clear_vector(&vars->velocity);
}

/* The flame of its engine, each frame that it is there: two red puffs 1.25 m behind it, and three white ones, each
   smaller than the one before but with twice its life.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002b5dd8. */
void emit_hovertank_exhaust_puffs(struct Moby *m) {
    float back[4];
    float pos[4];
    int i;
    int j;
    int spin;
    int life;
    float size;

    if (m->state < HOVERTANK_COMES || m->state == HOVERTANK_DIES) {
        return;
    }
    FastVecScale(back, &m->rot_row0, -1.25f);
    FastVecAdd(pos, &m->pos, back);
    for (i = 0; i < 2; i++) {
        Particle *puff;
        DriftingGlowData *glow;

        spin = random_integer_below(16);
        puff = spawn_drifting_glow_particle(pos, 0.2f, 1.0f, 0.75f, random_integer_below(2) == 0 ? spin : -spin,
                                            oltanis_zero_vector, 160000.0f, 0x7F3030FF);
        if (puff) {
            glow = (DriftingGlowData *)puff->data;
            puff->timer = scale_ticks(6);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
    }
    FastVecScale(back, &m->rot_row0, -1.0f);
    FastVecAdd(pos, &m->pos, back);
    spin = 16;
    life = scale_ticks(2);
    size = 100000.0f;
    for (j = 0; j < 3; j++) {
        Particle *puff;
        DriftingGlowData *glow;

        puff = spawn_drifting_glow_particle(pos, 0.05f, 1.0f, 1.0f, spin, oltanis_zero_vector, size, 0x7FFFFFFF);
        if (puff) {
            glow = (DriftingGlowData *)puff->data;
            puff->timer = life;
            puff->spin = random_integer_below(255);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
        spin = -spin;
        life *= 2;
        size -= 20000.0f;
    }
}

/* ---- Burning piece of a hovertank (moby 81) ---- */

typedef struct FlyingDebrisVars {
    Vec3f vel; /* 0x00 per frame */
    u8 pad_0C[4];
    s16 life_timer; /* 0x10 */
    s16 light; /* 0x12 its point light, -1 none */
    Vec3f spin; /* 0x14 per frame */
    struct Moby *owner; /* 0x20 whose sound it makes */
} FlyingDebrisVars;

extern float hovertank_piece_gravity SDATA(hovertank_piece_gravity); /* 0.003 m per frame, each frame */
extern float hovertank_piece_drag SDATA(hovertank_piece_drag); /* 0.97 of its speed is left after a frame */
extern float hovertank_piece_min_speed SDATA(hovertank_piece_min_speed); /* no drag below 0.05 m per frame */
extern PointLight oltanis_point_lights[];

void remove_hovertank_piece(struct Moby *moby);

/* Burning piece: flies, falls and spins, with sparks, smoke and a light. It explodes when it hits something, or when
   it is within 10 m of the hero in x and in y. After 200 ticks it is gone without that. */
void hovertank_piece_update(struct Moby *m) {
    FlyingDebrisVars *vars = (FlyingDebrisVars *)m->pvars;
    float joint[4];
    float offset[4];
    float at[4];
    float back[4];
    float light_offset[4];
    int i;
    int spin;
    int grey;
    float size;
    float red;
    Particle *puff;
    DriftingGlowData *glow;
    PointLight *light;
    float range = 3.0f;
    float green = 0.8f;
    float blue = 0.2f;

    if (FastDecTimer(&vars->life_timer) != 0) {
        remove_hovertank_piece(m);
        return;
    }
    FastVecAdd(&m->pos, &m->pos, &vars->vel);
    if (absolute_float(vars->vel.x) > hovertank_piece_min_speed * frame_scale) {
        vars->vel.x *= (hovertank_piece_drag - 1.0f) * frame_scale + 1.0f;
    }
    if (absolute_float(vars->vel.y) > hovertank_piece_min_speed * frame_scale) {
        vars->vel.y *= (hovertank_piece_drag - 1.0f) * frame_scale + 1.0f;
    }
    if (vars->vel.z > 0.0f) {
        vars->vel.z *= (hovertank_piece_drag - 1.0f) * frame_scale + 1.0f;
    }
    vars->vel.z -= hovertank_piece_gravity * g_frame_scale_sq;
    if (m->pos.x < 2.0f || m->pos.x > 1021.0f || m->pos.y < 2.0f || m->pos.y > 1021.0f || m->pos.z < 2.0f ||
        m->pos.z > 1021.0f) {
        remove_hovertank_piece(m);
        return;
    }
    if (coll_sphere(&m->pos, 0.75f, 0, 0) != 0 || (absolute_float(m->pos.x - g_hero.motion.pos.f[0]) < 10.0f &&
                                                   absolute_float(m->pos.y - g_hero.motion.pos.f[1]) < 10.0f)) {
        clear_vector(joint);
        Sound_PlayClassSound(1, 0, m, vars->owner->oclass);
        spawn_explosion(m, joint, &m->pos, 2.0f, 4.0f, 5, 2, 4, 1.0f, 0.5f, 9.0f, 1.0f, -1, 5.0f, 0, 2, -1, 0);
        remove_hovertank_piece(m);
        return;
    }
    m->rot.x = FastAddRots(m->rot.x, vars->spin.x);
    m->rot.y = FastAddRots(m->rot.y, vars->spin.y);
    m->rot.z = FastAddRots(m->rot.z, vars->spin.z);
    moby_point_position(m, 0, joint);
    size = randf_sym(0.01f, 0.5f);
    FastVecScale(offset, &m->rot_row0, size);
    FastVecAdd(at, joint, offset);
    FastVecSub(back, joint, &m->pos);
    vec_scale_to_length(back, back, 0.05f);
    spawn_spark_particle(at, back, 0x4F007FFF, 0x1FFFFFFF, random_int_between(scale_ticks(10), scale_ticks(20)), 1,
                         40000.0f);
    for (i = 0; i < 3; i++) {
        if (i != 2) {
            /* (BUG: the second place overwrites the first one; meant was their sum, assumed) */
            FastVecScale(offset, &m->rot_row0, randf_sym(0.01f, 0.5f));
            FastVecAdd(at, &m->pos, offset);
            FastVecScale(offset, &m->rot_row1, randf_sym(0.01f, 0.5f));
            FastVecAdd(at, &m->pos, offset);
        }
        spin = random_integer_below(6);
        if (random_integer_below(2) != 0) {
            spin = -spin;
        }
        size = random_float_between(20000.0f, 100000.0f);
        grey = random_int_between(16, 255);
        puff = spawn_drifting_glow_particle(at, 0.025f, 1.0f, 1.0f, spin, oltanis_zero_vector, size,
                                            grey | (0x60000000 | (grey << 16) | (grey << 8)));
        if (puff != 0) {
            puff->blend = PART_BLENDS;
            glow = (DriftingGlowData *)puff->data;
            puff->timer = scale_ticks(60);
            glow->max_alpha = 96;
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_timer = puff->timer;
        }
    }
    red = 1.0f;
    FastVecSub(light_offset, joint, &m->pos);
    FastVecScale(light_offset, light_offset, 2.5f);
    FastVecAdd(at, &m->pos, light_offset);
    if (random_integer_below(2) != 0) {
        FastVecScale(light_offset, &m->rot_row2, -1.0f);
    } else
        qcopy(light_offset, &m->rot_row2);
    FastVecAdd(at, at, light_offset);
    if (vars->light == -1) {
        vars->light = allocate_float_color_point_light_slot(at, range, 0.0f, red, green, blue);
    } else {
        light = &oltanis_point_lights[vars->light];
        qcopy(&light->pos, at);
        light->pos.w = range;
        light->red = red;
        light->green = green;
        light->blue = blue;
    }
}

/* Throws a burning piece off a hovertank, away from its middle, turned by up to 45 degrees. */
struct Moby *spawn_hovertank_piece(struct Moby *owner, float angle, void *pos) {
    Vec4 vec[3]; /* where it starts; away from the tank; to its side */
    struct Moby *m;
    FlyingDebrisVars *vars;
    char *down;
    Vec4 *start = vec;
    Vec4 *away;

    start->q = ((Vec4 *)pos)->q;
    m = CreateMoby(81);
    if (m != 0) {
        vars = (FlyingDebrisVars *)m->pvars;
        qcopy(&m->pos, start);
        away = &vec[1];
        m->rot.z = angle;
        m->state = 0;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        FastVecSub(away, start, &owner->pos);
        vec[1].f[2] = 0.0f;
        vec_scale_to_length(away, away, random_float_between(frame_scale * 0.075f, frame_scale * 0.2f));
        down = &g_hero.gravity_dir;
        FastVecCross(&vec[2], down, away);
        rotate_vector_around_axis(&vars->vel, away, down, randf_sym(0.0f, DEG(45)));
        vars->vel.z = random_float_between(frame_scale * 0.05f, frame_scale * 0.32f);
        vars->spin.x = randf_sym(0.0f, DEG(2));
        vars->spin.y = randf_sym(0.0f, DEG(2));
        vars->spin.z = randf_sym(0.0f, DEG(2));
        vars->life_timer = scale_ticks(200);
        vars->owner = owner;
        vars->light = -1;
        moby_build_matrix(m);
    }
    return m;
}

/* Deletes the piece, and its light. */
void remove_hovertank_piece(struct Moby *moby) {
    FlyingDebrisVars *vars = (FlyingDebrisVars *)moby->pvars;
    int light = vars->light;

    if (light != -1) {
        release_point_light_slot(light);
        vars->light = -1;
    }
    DeleteMoby(moby);
}

/* ---- Robots that chase the hero on the grind rails (moby 211) ---- */

/* It comes to its rail when the race starts, and then keeps itself a few metres behind the hero. */
typedef struct RacerVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 rail; /* 0x60 row of oltanis_rails */
    s32 seg; /* 0x64 where it is on the rail: the point behind it */
    f32 along; /* 0x68 metres from there */
    s32 timer; /* 0x6C */
    f32 inv_time; /* 0x70 1 / frames for the way to the rail */
    f32 behind; /* 0x74 metres behind the hero */
    f32 closing_len; /* 0x78 metres in which it catches up, from closing_from to closing_to */
    u8 pad_7C[4];
    s32 delay; /* 0x80 ticks after the start of the race */
    s32 start_path; /* 0x84 its first point: where it comes from */
    s32 marks_path; /* 0x88 three points: where the hero starts again, and closing_from and closing_to */
    s16 closing_to; /* 0x8C points of the rail */
    s16 closing_from; /* 0x8E */
    Vec3f velocity; /* 0x90 */
    u8 pad_9C[4];
    Vec4A muzzle[4]; /* 0xA0 matrix of the gun; [3] is its place */
    Vec4A exhaust_glow; /* 0xE0 */
    s32 light; /* 0xF0 its point light, -1 none */
    s32 unk_F4; /* 0xF4 only set to -1 */
    s32 unk_F8; /* 0xF8 0, 2, 4 for the three of them; nothing here reads it */
    s32 unk_FC; /* 0xFC 1, 3, 5; the same */
    Manip head; /* 0x100 of joint 2: looks at the hero */
    Manip arm; /* 0x140 of joint 3: turns the gun */
    Manip gun; /* 0x180 of joint 4: holds the gun level */
    s32 beam_timer; /* 0x1C0 ticks left with the gun up */
    s32 beam_frames; /* 0x1C4 since the gun began to go up or down */
    s32 fire_delay; /* 0x1C8 */
    s32 leave_cuboid; /* 0x1CC it blows itself up in there */
    Vec4A gun_from; /* 0x1D0 how the gun was turned before it went up */
    Vec4A beam_end; /* 0x1E0 */
    u8 pad_1F0[16];
    Vec4A eye; /* 0x200 */
} RacerVars;
typedef char racer_vars_size[(0x210 == sizeof(RacerVars)) ? 1 : -1];

enum RacerState {
    RACER_STARTS = 0,
    RACER_WAITS_FOR_RACE = 1,
    RACER_WAITS = 2,
    RACER_WAKES = 3,
    RACER_FLIES_TO_RAIL = 4,
    RACER_GOES_ALONG_RAIL = 5,
    RACER_CHASES = 6
};

/* Moby.command of a racer: its gun */
enum RacerGun {
    GUN_DOWN = 0,
    GUN_STARTS = 1,
    GUN_GOES_UP = 2,
    GUN_FIRES = 3,
    GUN_GOES_DOWN = 4,
    GUN_WAITS = 5 /* fire_delay */
};

extern LevelRail *oltanis_rails MACRO_ADDR;
extern Camera *oltanis_current_camera; /* the camera that shows the game */
extern s32 racer_wake_ticks SDATA(racer_wake_ticks); /* 60 */
extern s32 level14_racer_path_follow_initial_timer_frames_gp
    SDATA(level14_racer_path_follow_initial_timer_frames_gp); /* 120 */
extern float racer_burning_debris_speed SDATA(racer_burning_debris_speed); /* 13 */
extern float racer_start_distance_behind_hero_gp SDATA(racer_start_distance_behind_hero_gp); /* 9 m behind the hero */

void initialize_racer_path_tracking(struct Moby *moby);
int move_rail_racer_to_rail_start(struct Moby *moby);
void update_rail_racer_chase(struct Moby *moby);
void move_rail_racer_along_rail(struct Moby *moby);
void draw_rail_racer_engine_effects(struct Moby *moby);

/* Animations (Moby.seq). */
#define RACER_ANIM_FLIES 0
#define RACER_ANIM_WAKES 2

/* Robot on a rail. It waits hidden until the race has its first camera, comes out of its start place, flies to the
   start of its rail and goes along that. start_rail_race makes it chase the hero. In its leave
   cuboid, at the end of the ride, it blows up.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002460f8.c, FUN_L14_002d5f40. */
void rail_racer_update(struct Moby *m) {
    RacerVars *vars = (RacerVars *)m->pvars;
    u8 pos[16];
    f32 step[3];
    struct Moby *debris;
    f32 *velocity;

    switch (m->state) {
        case RACER_STARTS:
            if (vars->rail == -1 || oltanis_rails[vars->rail].spline->count == 0 || vars->marks_path == -1 ||
                oltanis_paths[vars->marks_path]->count != 3 || vars->leave_cuboid == -1) {
                DeleteMoby(m);
                return;
            }
            initialize_racer_path_tracking(m);
            m->state = RACER_WAITS_FOR_RACE;
            m->flags = (m->flags & ~MOBY_IS_TARGET) | (MOBY_HIDDEN | MOBY_NO_ANIM);
            m->collision = 0;
            vars->unk_F4 = -1;
            vars->light = -1;
            FastMemSet(&vars->head, 0, sizeof(Manip));
            AttachManipulator(m, 2, &vars->head);
            FastMemSet(&vars->arm, 0, sizeof(Manip));
            AttachManipulator(m, 3, &vars->arm);
            FastMemSet(&vars->gun, 0, sizeof(Manip));
            AttachManipulator(m, 4, &vars->gun);
            return;
        case RACER_WAITS_FOR_RACE:
            if (oltanis_current_camera->id == CAMERA_ID_RACE_INTRO) {
                vars->timer = scale_ticks(vars->delay);
                m->state = RACER_WAITS;
            }
            return;
        case RACER_WAITS:
            if (!fast_dec_timer(&vars->timer)) {
                return;
            }
            m->flags = (m->flags | MOBY_IS_TARGET) & (u16) ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            m->collision = m->pclass->collision;
            m->state = RACER_WAKES;
            MobySetAnimation(m, RACER_ANIM_WAKES, 0);
            m->anim_speed = 0.5f;
            vars->timer = scale_ticks(racer_wake_ticks);
            vars->inv_time = 1.0f / IntToFloat(vars->timer);
            qcopy(&m->pos, &oltanis_paths[vars->start_path]->points[0]);
            /* fall through */
        case RACER_WAKES:
            if (get_moby_anim_frame(m) >= 3.0f) {
                move_rail_racer_to_rail_start(m);
            }
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->seq == m->next_seq) {
                m->state = RACER_FLIES_TO_RAIL;
                MobyBlendAnimation(m, RACER_ANIM_FLIES, 0, 10);
                m->anim_speed = 1.0f;
            }
            break;
        case RACER_FLIES_TO_RAIL:
            if (move_rail_racer_to_rail_start(m)) {
                m->state = RACER_GOES_ALONG_RAIL;
                vars->timer = scale_ticks(level14_racer_path_follow_initial_timer_frames_gp);
            }
            break;
        case RACER_GOES_ALONG_RAIL:
            move_rail_racer_along_rail(m);
            break;
        case RACER_CHASES:
            update_rail_racer_chase(m);
            if (is_point_in_cuboid(&m->pos, vars->leave_cuboid)) {
                moby_point_position(m, 2, pos);
                debris = spawn_plasmabot_death_debris(m, pos);
                if (debris) {
                    velocity = (f32 *)debris->pvars;
                    step[0] = FastCos(m->rot.z) * (frame_scale * 0.4f);
                    step[1] = FastSin(m->rot.z) * (frame_scale * 0.4f);
                    step[2] = 0.0f;
                    velocity[0] = step[0];
                    velocity[1] = step[1];
                }
                spawn_burning_debris(m, &racer_burning_debris_speed, 0);
                spawn_explosion(m, &vars->info.velocity, &m->pos, 0.0f, 0.0f, 5, 2, 4, 4.0f, 2.0f, 9.0f, 1.0f, 1, 15.0f,
                                1, 5, -1, 0);
                DeleteMoby(m);
                return;
            }
            break;
    }
    draw_rail_racer_engine_effects(m);
}

/* A place on a path */
typedef struct PathPlace {
    float pos[4];
    int seg;
    float along;
} PathPlace;

/* Finds the points of its rail that are nearest to its two marks, and how far it is between them. */
void initialize_racer_path_tracking(struct Moby *moby) {
    RacerVars *vars = (RacerVars *)moby->pvars;
    LevelPath *rail = (LevelPath *)oltanis_rails[vars->rail].spline;
    Vec4 *mark;
    PathPlace place;
    int k;
    float zero;
    unsigned short from;

    vars->behind = racer_start_distance_behind_hero_gp;
    vars->along = 0.0f;
    vars->seg = 0;
    zero = vars->along;
    mark = &oltanis_paths[vars->marks_path]->points[2];
    place.along = zero;
    place.seg = 0;
    find_nearest_path_point(rail, mark, place.pos, &place.seg, &place.along, 0, 20.0f, 5.0f, zero);
    vars->closing_to = place.seg;
    place.along = zero;
    place.seg = 0;
    find_nearest_path_point(rail, &oltanis_paths[vars->marks_path]->points[1], place.pos, &place.seg, &place.along, 0,
                            20.0f, 5.0f, zero);
    from = place.seg;
    vars->closing_from = from;
    vars->closing_len = zero;
    for (k = (short)from; k < vars->closing_to; k++) {
        vars->closing_len += rail->points[k].w;
    }
}

/* Moves it in a straight line from its start place to the start of its rail; returns whether it is there. */
int move_rail_racer_to_rail_start(struct Moby *moby) {
    RacerVars *vars = (RacerVars *)moby->pvars;
    LevelPath *rail =
        (LevelPath *)(vars->rail + oltanis_rails)->spline; /* KEPT: oltanis_rails[vars->rail] gives other code */
    int there;
    float left;

    there = fast_dec_timer(&vars->timer) != 0;
    left = IntToFloat(vars->timer);
    lerp_vector(&moby->pos, &rail->points[0], &oltanis_paths[vars->start_path]->points[0], left * vars->inv_time);
    return there;
}

/* Starts the chase: puts the hero on their rail, at the first mark of the racer on the same one, and the three racers
   of this group on their rails, 9 m behind that point. The camera before the race calls it
   (bolt_thief_and_path_cameras.c).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002d6358.c, FUN_L14_002d6570. */
void start_rail_race(struct Moby *m) {
    struct Moby *racers[4];
    float place[4];
    float ahead[4];
    float rot[4];
    int seg;
    float along;
    unsigned short *member = (unsigned short *)oltanis_moby_groups[m->group];
    struct Moby **out;
    int i;
    float step;

    if (member == 0) {
        return;
    }
    out = racers;
    do {
        struct Moby *racer = &oltanis_mobys[*member & 0x7FFF];
        RacerVars *vars = (RacerVars *)racer->pvars;
        LevelPath *rail = (LevelPath *)g_hero.rail_spline;

        if (rail == (LevelPath *)oltanis_rails[vars->rail].spline) {
            LevelPath *marks = oltanis_paths[vars->marks_path];

            along = 0.0f;
            find_nearest_path_point(rail, &marks->points[0], place, &seg, &along, 0, 20.0f, 5.0f, 0.0f);
            /* BUG (assumed): from the nearest point to the third one after it, where the next one would do */
            FastVecSub(ahead, &rail->points[seg + 3], &rail->points[seg]);
            rot[0] = 0.0f;
            rot[1] = 0.0f;
            rot[2] = FastAddRots(fast_atan2(ahead[0], ahead[1]), -DEG(90));
            rot[3] = 0.0f;
            g_hero.rail_segment = seg;
            g_hero.rail_seg_frac = 0.0f;
            place_hero(&rail->points[seg], rot, HERO_STATE_GRIND, 0);
        }
        *out++ = racer;
    } while ((short)*member++ >= 0);
    for (i = 0; i < 3; i++) {
        struct Moby *racer = racers[i];
        RacerVars *vars = (RacerVars *)racer->pvars;
        LevelPath *rail = (LevelPath *)oltanis_rails[vars->rail].spline;

        racer->state = RACER_CHASES;
        racer->rot.z = fast_atan2(g_hero.motion.pos.f[0] - m->pos.x, g_hero.motion.pos.f[1] - m->pos.y);
        step = -racer_start_distance_behind_hero_gp;
        vars->seg = g_hero.rail_segment;
        vars->along = g_hero.rail_seg_frac;
        sample_path(rail, &racer->pos, &vars->seg, &vars->along, 0, step);
        clear_vector(&vars->velocity);
        vars->unk_F8 = i * 2;
        vars->unk_FC = i * 2 + 1;
        if (vars->light != -1) {
            release_point_light_slot(vars->light);
            vars->light = -1;
        }
    }
}

extern int l14_racer_weapon_aim_duration_frames SDATA(l14_racer_weapon_aim_duration_frames); /* 140 ticks */
extern float rail_racer_final_aim_step SDATA(rail_racer_final_aim_step); /* 14 m */
extern float rail_racer_muzzle_flash_joint_axis_offset SDATA(rail_racer_muzzle_flash_joint_axis_offset); /* 0.3 m */
extern float rail_racer_muzzle_flash_full_size SDATA(rail_racer_muzzle_flash_full_size); /* 120000 */
extern float rail_racer_muzzle_light_full_range SDATA(rail_racer_muzzle_light_full_range); /* shines 5 m far */
extern float rail_racer_muzzle_light_red SDATA(rail_racer_muzzle_light_red); /* 1, 1, 2: a blue white */
extern float rail_racer_muzzle_light_green SDATA(rail_racer_muzzle_light_green);
extern float rail_racer_muzzle_light_blue SDATA(rail_racer_muzzle_light_blue);

/* The chase, each frame. The racer springs to a point on its rail that is `behind` metres back from the hero. Between
   its two marks that goes from 9 to -3, so it passes the hero there.
   When its gun is up, the racer turns it to a point further on the rail, 1 m ahead at first and 14 m at the end. The
   gun goes up for 30 ticks while light gathers at its muzzle; then a beam comes out of it (GUN_FIRES), which hurts the
   hero; 140 ticks after the start the gun goes down again. The race camera
   starts that: with command GUN_STARTS at once, or with GUN_WAITS after fire_delay (update_race_camera,
   bolt_thief_and_path_cameras.c). */
void update_rail_racer_chase(struct Moby *m) {
    RacerVars *vars = (RacerVars *)m->pvars;
    LevelPath *rail = (LevelPath *)oltanis_rails[vars->rail].spline;
    Vec4 near;
    Vec4 v[4];
    Vec4 ma[4];
    Vec4 mb[4];
    Vec4 mc[4];
    Vec4 md[4];
    Vec4 scl;
    Vec4 rot;
    Vec4 one;
    union {
        HitInfo hit;
        struct {
            Vec4 flash;
            Vec4 light;
        } pos;
    } u;
    int ti;
    float tf;
    float zero;
    float yaw;
    float blend;
    float a;

    if (vars->seg >= vars->closing_from) {
        float sum = 0.0f;
        int k;
        for (k = vars->closing_from; k < vars->seg; k++) {
            sum += rail->points[k].w;
        }
        sum += vars->along;
        sum /= vars->closing_len;
        if (sum > 1.0f) {
            sum = 1.0f;
        }
        vars->behind = racer_start_distance_behind_hero_gp + (-3.0f - racer_start_distance_behind_hero_gp) * sum;
    }
    vars->along = 0.0f;
    vars->seg = 0;
    zero = vars->along;
    find_nearest_path_point(rail, &hero_pos, &near.f[0], &vars->seg, &vars->along, 0, 20.0f, 5.0f, zero);
    sample_path(rail, &near, &vars->seg, &vars->along, 0, -vars->behind);
    Spring(&m->pos.x, near.f[0], &vars->velocity, 0.01f, 0.2f, zero);
    Spring(&m->pos.y, near.f[1], &vars->velocity.y, 0.01f, 0.2f, zero);
    Spring(&m->pos.z, near.f[2], &vars->velocity.z, 0.01f, 0.2f, zero);
    {
        int i = vars->seg;

        m->rot.z = fast_atan2(rail->points[i + 5].x - rail->points[i].x, rail->points[i + 5].y - rail->points[i].y);
    }
    if (m->command == GUN_WAITS && fast_dec_timer(&vars->fire_delay) != 0) {
        m->command = GUN_STARTS;
    }
    if (m->command == GUN_STARTS) {
        vars->beam_timer = scale_ticks(l14_racer_weapon_aim_duration_frames);
        vars->beam_frames = 0;
        m->command = GUN_GOES_UP;
        get_moby_joint_matrix_in_level(m, 4, v);
        get_moby_joint_matrix_in_level(m, 5, ma);
        vec_scale_to_length(&ma[0], &ma[0], 1.0f);
        vec_scale_to_length(&ma[1], &ma[1], 1.0f);
        vec_scale_to_length(&ma[2], &ma[2], 1.0f);
        matrix_from_basis_rows(mb, ma);
        mb[3].f[3] = 1.0f;
        mb[3].f[0] = mb[3].f[1] = mb[3].f[2] = 0.0f;
        multiply_matrix(mc, mb, v);
        matrix_to_quaternion(&vars->gun_from, mc);
    }
    yaw = m->rot.z;
    if (m->command >= GUN_GOES_UP && m->command <= GUN_GOES_DOWN) {
        float turn;
        float t;
        float k;
        get_moby_joint_matrix_in_level(m, 0, vars->muzzle);
        blend = 1.0f;
        t = IntToFloat(vars->beam_timer) / IntToFloat(scale_ticks(l14_racer_weapon_aim_duration_frames));
        k = rail_racer_final_aim_step;
        ti = vars->seg;
        tf = vars->along;
        sample_path(rail, &v[0], &ti, &tf, 0, k + (1.0f - k) * t);
        qcopy(&vars->beam_end, &v[0]);
        FastVecSub(&v[1], &v[0], &m->pos);
        yaw = fast_atan2(v[1].f[0], v[1].f[1]);
        turn = FastSubRots(yaw, m->rot.z);
        if (turn > DEG(70)) {
            turn = DEG(70);
        } else if (turn < -DEG(70)) {
            turn = -DEG(70);
        }
        (vars->beam_frames)++;
        if (scale_ticks(30) < vars->beam_frames) {
            if (m->command == GUN_GOES_DOWN) {
                m->command = GUN_DOWN;
            } else {
                unsigned char s = 3;
                register_beam_slot(m, s, 1);
                m->command = s;
            }
            vars->beam_frames = scale_ticks(30);
        }
        if (m->command == GUN_GOES_UP || m->command == GUN_GOES_DOWN) {
            blend = IntToFloat(vars->beam_frames) / IntToFloat(scale_ticks(30));
            if (m->command == GUN_GOES_DOWN) {
                blend = 1.0f - blend;
            }
            turn = (turn - 0.0f) * blend + 0.0f;
        }
        build_axis_rotation_quaternion(&vars->arm.quat, 2, turn);
        moby_point_position(m, 4, &v[2]);
        v[3].q = 0;
        v[3].f[2] = 1.0f;
        v[3].f[3] = 1.0f;
        vec_scale_to_length(&ma[1], &v[1], 1.0f);
        FastVecCross(&ma[2], &ma[1], &v[3]);
        vec_scale_to_length(&ma[2], &ma[2], 1.0f);
        FastVecCross(&ma[0], &ma[2], &ma[1]);
        ma[3].f[0] = ma[3].f[1] = ma[3].f[2] = 0.0f;
        ma[3].f[3] = 1.0f;
        get_moby_joint_matrix_in_level(m, 5, mb);
        vec_scale_to_length(&mb[0], &mb[0], 1.0f);
        vec_scale_to_length(&mb[1], &mb[1], 1.0f);
        vec_scale_to_length(&mb[2], &mb[2], 1.0f);
        matrix_from_basis_rows(mc, mb);
        mc[3].f[0] = mc[3].f[1] = mc[3].f[2] = 0.0f;
        mc[3].f[3] = 1.0f;
        multiply_matrix(md, mc, ma);
        scl.q = 0;
        scl.f[3] = 1.0f;
        scl.f[1] = 512.0f / m->scale;
        matrix_to_quaternion(&rot, md);
        if (m->command == GUN_GOES_UP || m->command == GUN_GOES_DOWN) {
            quaternion_nlerp(&vars->gun.quat, &vars->gun_from, &rot, blend);
        } else {
            qcopy(&vars->gun.quat, &rot);
        }
        vars->gun.absolute = 1;
        vars->gun.blend = 1.0f;
        one.q = 0;
        one.f[0] = 1.0f;
        one.f[1] = 1.0f;
        one.f[2] = 1.0f;
        one.f[3] = 1.0f;
        qcopy(&vars->gun.scale, &one);
        qcopy(&vars->gun.translation, &scl);
        if (fast_dec_timer(&vars->beam_timer) != 0) {
            m->command = GUN_GOES_DOWN;
            vars->beam_frames = 0;
        }
        if (m->command == GUN_FIRES) {
            if (set_beam_origin_transform_and_endpoint(m, vars->muzzle, &vars->beam_end) == 0) {
                register_beam_slot(m, 3, 1);
            }
            u.hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
            u.hit.source = m;
            u.hit.has_push = 1;
            u.hit.damage = 1.0f;
            u.hit.push.f[0] = FastCos(m->rot.z);
            u.hit.push.f[1] = FastSin(m->rot.z);
            u.hit.push.f[2] = 1.0f;
            u.hit.push.f[3] = HIT_PUSH_MARK;
            u.hit.strength = 1;
            u.hit.source_class = m->oclass;
            u.hit.kind = HIT_KIND_WRENCH;
            coll_line(&vars->muzzle[3], &vars->beam_end, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, m, &u.hit);
        } else if (m->command == GUN_GOES_UP || m->command == GUN_GOES_DOWN) {
            Particle *part;
            float range;
            Vec4 *muzzle = &vars->muzzle[3];

            FastVecScale(&u.pos.flash, vars->muzzle, rail_racer_muzzle_flash_joint_axis_offset);
            FastVecAdd(&u.pos.flash, &u.pos.flash, muzzle);
            part = (Particle *)spawn_flicker_particle(&u.pos.flash, oltanis_zero_vector, 127, m);
            if (part != 0) {
                FlickerData *flicker = (FlickerData *)part->data;
                int life;

                part->size = (rail_racer_muzzle_flash_full_size - 1000.0f) * blend + 1000.0f;
                flicker->alpha = truncate_float_to_s32(blend * 111.0f + 16.0f);
                flicker->mode = FLICKER_AT_PVARS_D0;
                life = scale_ticks(4);
                part->timer = life;
                flicker->inv_life = 1.0f / IntToFloat((short)life);
                flicker->color = 0x7F7F7F;
            }
            qcopy(&u.pos.light, muzzle);
            u.pos.light.f[2] -= 0.5f;
            range = (rail_racer_muzzle_light_full_range - 0.1f) * blend + 0.1f;
            if (vars->light == -1) {
                vars->light =
                    allocate_float_color_point_light_slot(&u.pos.light, range, 0.0f, rail_racer_muzzle_light_red,
                                                          rail_racer_muzzle_light_green, rail_racer_muzzle_light_blue);
            }
            if (vars->light >= 0) {
                PointLight *light = &oltanis_point_lights[vars->light];

                qcopy(&light->pos, &u.pos.light);
                light->pos.w = range;
                light->red = rail_racer_muzzle_light_red;
                light->green = rail_racer_muzzle_light_green;
                light->blue = rail_racer_muzzle_light_blue;
            }
        } else if (vars->light != -1) {
            release_point_light_slot(vars->light);
            vars->light = -1;
        }
    } else if (vars->light != -1) {
        release_point_light_slot(vars->light);
        vars->light = -1;
    }
    FastVecSub(&v[0], &hero_pos, &m->pos);
    a = FastSubRots(fast_atan2(v[0].f[0], v[0].f[1]), yaw);
    if (a > DEG(70)) {
        a = DEG(70);
    } else if (a < -DEG(70)) {
        a = -DEG(70);
    }
    build_axis_rotation_quaternion(&vars->head.quat, 2, a);
}

extern float l14_racer_path_follow_speed SDATA(l14_racer_path_follow_speed); /* 12 m/s */

/* Before the chase: straight along its rail. */
void move_rail_racer_along_rail(struct Moby *moby) {
    RacerVars *vars = (RacerVars *)moby->pvars;

    sample_path(oltanis_rails[vars->rail].spline, &moby->pos, &vars->seg, &vars->along, 0,
                l14_racer_path_follow_speed * g_frame_time);
}

extern float racer_glow_quad_corners[4][4]; /* a square that looks along x */

/* Draws two glows that face the camera: a white one at its engine, and a small red one at its eye.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l14/gameplay/entities/002d6358.c, FUN_L14_002d71f0. */
void draw_racer_glow_quads(struct Moby *m) {
    RacerVars *vars = (RacerVars *)m->pvars;
    WorldQuad quad;
    float mat[4][4];
    int i;
    int j;

    qcopy(mat[3], &vars->exhaust_glow);
    mat[3][3] = 1.0f;
    FastVecSub(mat[0], oltanis_camera_pos, mat[3]);
    vec_scale_to_length(mat[0], mat[0], 1.0f);
    FastVecCross(mat[1], mat[0], &g_hero.gravity_dir);
    vec_scale_to_length(mat[1], mat[1], -1.0f);
    FastVecCross(mat[2], mat[1], mat[0]);
    quad.tex0 = GetEffectTex(11);
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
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
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], racer_glow_quad_corners[i], 0.4f);
        transform_vector(quad.corner[i], quad.corner[i], mat);
    }
    draw_world_quad(&quad, 0, 0);
    qcopy(mat[3], &vars->eye);
    FastVecSub(mat[0], oltanis_camera_pos, mat[3]);
    vec_scale_to_length(mat[0], mat[0], 1.0f);
    FastVecCross(mat[1], mat[0], &g_hero.gravity_dir);
    vec_scale_to_length(mat[1], mat[1], -1.0f);
    FastVecCross(mat[2], mat[1], mat[0]);
    quad.color[3] = 0x202020FF;
    quad.color[2] = 0x202020FF;
    quad.color[1] = 0x202020FF;
    quad.color[0] = 0x202020FF;
    for (j = 0; j < 4; j++) {
        FastVecScale(quad.corner[j], racer_glow_quad_corners[j], 0.2f);
        transform_vector(quad.corner[j], quad.corner[j], mat);
    }
    draw_world_quad(&quad, 0, 0);
}

extern float rail_racer_engine_light_range SDATA(rail_racer_engine_light_range); /* 6 m */

/* The flame of its engine, each frame: a spark, and up to three flickering glows; before the chase also a light a
   metre above it. The glows are drawn a little nearer to the camera, so that the robot does not hide them. */
void draw_rail_racer_engine_effects(struct Moby *moby) {
    RacerVars *vars = (RacerVars *)moby->pvars;
    float pos[4];
    float to_camera[4];
    float velocity[4];
    Particle *part;
    int i;

    moby_point_position(moby, 1, pos);
    FastVecSub(to_camera, pos, oltanis_camera_pos);
    vec_scale_to_length(to_camera, to_camera, -0.5f);
    FastVecAdd(&vars->exhaust_glow, pos, to_camera);
    if (moby->state >= RACER_WAKES && moby->state <= RACER_GOES_ALONG_RAIL) {
        pos[2] += 1.0f;
        if (vars->light == -1) {
            vars->light =
                allocate_float_color_point_light_slot(pos, rail_racer_engine_light_range, 0.0f, 0.5f, 0.5f, 1.0f);
        }
        if (vars->light >= 0) {
            PointLight *light = &oltanis_point_lights[vars->light];

            qcopy(&light->pos, pos);
            light->pos.w = rail_racer_engine_light_range;
        }
        pos[2] -= 1.0f;
    }
    random_spherical_offset(velocity, 0.005f, 0.03f);
    part = (Particle *)spawn_flicker_particle(pos, velocity, 127, moby);
    if (part != 0) {
        part->size = random_float_between(6000.0f, 32000.0f);
    }
    for (i = 0; i < 3; i++) {
        FlickerData *flicker;
        int life;

        part = (Particle *)spawn_flicker_particle(pos, oltanis_zero_vector, 127, moby);
        if (part == 0) {
            continue;
        }
        flicker = (FlickerData *)part->data;
        if (i == 2 && random_integer_below(8) == 0) {
            part->size = 180000.0f;
        } else {
            part->size = random_float_between(80000.0f, 120000.0f);
        }
        life = scale_ticks(2);
        part->timer = life;
        flicker->inv_life = 1.0f / IntToFloat((short)life);
        flicker->color = 0x7F7F7F;
        flicker->mode = FLICKER_AT_PVARS_E0;
    }
    moby_point_position(moby, 6, &vars->eye);
    add_late_draw_callback(draw_racer_glow_quads, moby);
}

/* ---- Platform that leans towards the hero (moby 309) ---- */

typedef struct TiltingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    Vec4A tilt_vel; /* 0x60 */
    s32 creak_timer; /* 0x70 ticks until it may creak again */
} TiltingPlatformVars;

extern float unused_platform_tilt_argument SDATA(unused_platform_tilt_argument);
extern float platform_tilt_direction_z_offset SDATA(platform_tilt_direction_z_offset); /* 2 m */
extern float platform_max_tilt_degrees SDATA(platform_max_tilt_degrees); /* 10 */

void update_platform_tilt_basis(struct Moby *moby, float unused_a, float unused_b);

/* Platform that leans towards the side where the hero stands or hangs. It sets its matrix itself, so moby->rot stays 0;
   BUG (assumed): the ride block is worked out from rot, so the hero gets no turn from it.
   Adapted from Lombyte's project (the US decompilation): FUN_L14_002de1f8. */
void tilting_platform_update(struct Moby *moby) {
    TiltingPlatformVars *vars = (TiltingPlatformVars *)moby->pvars;
    void *rot;
    Vec4 old_rot;

    qcopy(&old_rot, &moby->rot);
    if (moby->state == MOBY_STARTS) {
        moby->state = MOBY_RUNS;
        moby->command = 0;
        moby->flags |= MOBY_OWN_MATRIX;
        moby->pos.z += 0.35f;
        vars->ride.flags = MOBY_RIDE_LEDGE;
        vars->creak_timer = 0;
        qzero(&vars->tilt_vel);
        qzero(&moby->rot);
        rot = &moby->rot;
    } else {
        rot = &moby->rot;
    }
    update_platform_tilt_basis(moby, unused_platform_tilt_argument, 8.0f);
    get_moby_ride_from_poses(&vars->ride, oltanis_zero_vector, &old_rot, rot);
}

/* Springs the up axis of the platform to its goal, which is up, or up to 10 degrees towards the hero who is on it, and
   makes the other two axes fit to that. Moby.command is 1 while the hero is on it. It creaks when it has far to go. */
void update_platform_tilt_basis(struct Moby *moby, float unused_a, float unused_b) {
    TiltingPlatformVars *vars = (TiltingPlatformVars *)moby->pvars;
    Hero *hero = (Hero *)VIA_BASE(g_hero);
    Vec4 goal;
    Vec4 up;
    Vec4 v; /* from the platform to the hero; then the x axis of the level */
    Vec4 axis;
    float length;
    float dot;
    float angle;
    float most;

    up.q = 0;
    up.f[2] = 1.0f;
    up.f[3] = 1.0f;
    if ((hero->ground_moby == moby && hero->air_frames.s == 0) ||
        ((struct Moby *)hero->ledge_moby == moby && hero->state.control_mode == HERO_MODE_LEDGE)) {
        Hero *rider = (Hero *)VIA_BASE(g_hero);

        moby->command = 1;
        if (absolute_float(rider->motion.pos.f[0] - moby->pos.x) < 0.1f &&
            absolute_float(rider->motion.pos.f[1] - moby->pos.y) < 0.1f) {
            qcopy(&goal, &up);
        } else {
            FastVecSub(&v, &g_hero.motion.pos, &moby->pos);
            v.f[2] = v.f[2] + platform_tilt_direction_z_offset;
            length = FastVecLength(&v);
            if (length == 0.0f) {
                qcopy(&goal, &up);
            } else {
                dot = FastVecDot(&up, &v);
                angle = DEG(90) - FastArcSin(dot / length);
                most = platform_max_tilt_degrees * DEG_TO_RAD;
                if (most < angle) {
                    angle = most;
                }
                FastVecCross(&axis, &v, &up);
                rotate_vector_around_axis(&goal, &up, &axis, angle);
                vec_scale_to_length(&goal, &goal, 1.0f);
            }
        }
    } else {
        qcopy(&goal, &up);
        moby->command = 0;
    }
    if (fast_dec_timer(&vars->creak_timer)) {
        if (0.1f < absolute_float(moby->rot_row2.x - goal.f[0]) ||
            0.1f < absolute_float(moby->rot_row2.y - goal.f[1]) ||
            0.1f < absolute_float(moby->rot_row2.z - goal.f[2])) {
            vars->creak_timer = scale_ticks(60);
            moby->pos.z = moby->pos.z + 2.0f; /* the sound comes from 2 m higher */
            allocate_voice_slot(moby->pclass->sounds, VOICE_STAYS, moby, &moby->pos, VOICE_MAX_VOLUME);
            moby->pos.z = moby->pos.z - 2.0f;
        }
    }
    Spring(&moby->rot_row2.x, goal.f[0], &vars->tilt_vel.x, 0.005f, 0.2f, 0.0f);
    Spring(&moby->rot_row2.y, goal.f[1], &vars->tilt_vel.y, 0.005f, 0.2f, 0.0f);
    Spring(&moby->rot_row2.z, goal.f[2], &vars->tilt_vel.z, 0.005f, 0.2f, 0.0f);
    vec_scale_to_length(&moby->rot_row2, &moby->rot_row2, 1.0f);
    v.q = 0;
    v.f[0] = 1.0f;
    v.f[3] = 1.0f;
    FastVecCross(&moby->rot_row1, &v, &moby->rot_row2);
    vec_scale_to_length(&moby->rot_row1, &moby->rot_row1, 1.0f);
    FastVecCross(&moby->rot_row0, &moby->rot_row2, &moby->rot_row1);
    moby->rot_row0.w = 0.0f;
    moby->rot_row1.w = 0.0f;
    moby->rot_row2.w = 0.0f;
}

/* ---- Electricity across the grind rails (moby 386) ---- */

enum RailElectricityState { ELECTRICITY_STARTS = 0, ELECTRICITY_RUNS = 1 };

void init_rail_electricity(struct Moby *moby);

/* Electricity across the rails. It works while the hero grinds on one of its rails, or is within 16 m of it in x and in
   y: then it hums, kills the hero who is in its cuboid, and moves and draws itself where the camera can see it. The
   middle of the sphere for that is 3.125 m to the side, the middle of the band. */
void rail_electricity_update(struct Moby *m) {
    RailElectricityVars *vars = (RailElectricityVars *)m->pvars;
    Hero *hero;
    float middle[4];
    float sphere[4];
    int voice;

    switch (m->state) {
        case ELECTRICITY_STARTS:
            if (vars->rail[0] == -1 || vars->rail[1] == -1 || vars->rail[2] == -1 || vars->kill_cuboid < 0) {
                DeleteMoby(m);
                return;
            }
            init_rail_electricity(m);
            m->state = ELECTRICITY_RUNS;
            vars->voice = -1;
            break;
        case ELECTRICITY_RUNS:
            hero = &g_hero;
            if (hero->state.control_mode != HERO_MODE_GRIND ||
                ((struct Spline *)hero->rail_spline != oltanis_rails[vars->rail[0]].spline &&
                 (struct Spline *)hero->rail_spline != oltanis_rails[vars->rail[1]].spline &&
                 (struct Spline *)hero->rail_spline != oltanis_rails[vars->rail[2]].spline)) {
                if (16.0f < absolute_float(hero->motion.pos.f[0] - m->pos.x)) {
                    goto silent;
                }
                if (16.0f < absolute_float(hero->motion.pos.f[1] - m->pos.y)) {
                    goto silent;
                }
            }
            if (voice_is_playing(m, vars->voice) == 0) {
                vars->voice = Sound_PlayClassSound(6, VOICE_LOOPS, m, MOBY_CLASS_RAIL_RACER);
            }
            kill_hero_in_rail_electricity(m);
            middle[0] = FastCos(m->rot.z) * 3.125f;
            middle[1] = FastSin(m->rot.z) * 3.125f;
            middle[2] = 0.0f;
            FastVecAdd(middle, &m->pos, middle);
            qcopy(sphere, middle);
            sphere[3] = 4.5f;
            if (FastBSphereCheck(sphere, 64.0f) >= 0) {
                move_rail_electricity(m);
            }
            return;
    }
silent:
    voice = vars->voice;
    if (voice >= 0) {
        STOP_VOICE_OF(m, voice)
        vars->voice = -1;
    }
}

/* Puts the points of its two bands in a row. */
void init_rail_electricity(struct Moby *moby) {
    RailElectricityVars *vars = (RailElectricityVars *)moby->pvars;
    RailElectricityVars *at = vars; /* KEPT: goes on by one point each time; indexes give other code */
    int i;

    for (i = 0; i < RAIL_ELECTRICITY_ARC_POINTS; i++) {
        at->arc[0].x = vars->arc_spacing * (float)i;
        at->arc[0].y = at->arc[0].z = 0.0f;
        at->arc[0].w = 1.0f;
        at = (RailElectricityVars *)&at->arc[1];
    }
    i = 0;
    at = vars;
    for (; i < RAIL_ELECTRICITY_COIL_POINTS; i++) {
        at->coil[0].x = (float)i * 0.39f;
        at->coil[0].y = at->coil[0].z = 0.0f;
        at->coil[0].w = 1.0f;
        at = (RailElectricityVars *)&at->arc[1];
    }
    vars->arc_phase = 0.0f;
    vars->coil_phase = 0.0f;
    vars->coil_width_phase = 0.0f;
    vars->scroll = 0.0f;
}
