/* Rilgar's sharkigator, scenery ships, small amoeboids, Extermibots, Extermitanks, hoverboard racers, floating
   platforms, boxes and water. docs/game/rilgar.md says how they work.
   KEPT marks code that looks odd because a cleaner form gives other bytes than the game has. The update of the faucet
   itself is in src/overlays/shared/trigger_switches_and_hoverboard.c.
   Starts at 0x002D28D0 (was vendor_002D28D0.c). */
#include "common.h"
#include "enums/item_id.h"
#include "structs/hit_message.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "asm_functions/shared_levels.h"
#include "data/level_05.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/candidate_adjacency_masks.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/ripple_patches.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "callees.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/render/partupd.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/trigger_switches_and_hoverboard.h"
#include "overlays/l05_rilgar/electric_gate.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/cheat.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/gs_packet.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "enums/part_type.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/water_pool.h"
#include "structs/world_quad.h"
#include "enums/game_mode.h"
#include "enums/special_item.h"

extern Hero g_hero;
extern int hero_control_mode;

/* ---- Sharkigator */

enum SharkState {
    SHARK_STARTS = 0,
    SHARK_SWIMS = 1, /* round its path, for show: it does not attack */
    SHARK_LURKS = 2, /* unseen, until the hero has been in its water long enough */
    SHARK_LEAPS = 3 /* and eats the hero */
};

enum SharkAnim { SHARK_ANIM_SWIM = 1, SHARK_ANIM_BITE = 2 };

/* Moby.command of the sharkigator, only for itself: it has fallen back into the water */
#define SHARK_HAS_SPLASHED 1

typedef struct SharkigatorVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 path; /* 0x60 in l05_paths; an ambusher gives the hero more time inside of this shape */
    s32 is_ambusher; /* 0x64 */
    s32 path_point; /* 0x68 it swims to this one */
    s32 point_timer; /* 0x6C and takes another one after this */
    f32 turn_velocity; /* 0x70 also of its pitch in the leap */
    f32 water_z; /* 0x74 where the ambusher was placed: the surface of its water */
    f32 z_velocity; /* 0x78 per frame */
    s32 attack_timer; /* 0x7C */
    f32 swim_z; /* 0x80 only written */
    s32 splash_timer; /* 0x84 */
} SharkigatorVars;

extern void spawn_sharkigator_surface_effects(Moby *moby);
extern void spawn_sharkigator_splash_effects(int unused, char *p);

extern CameraSystem l05_camera;
extern float l05_sharkigator_position_offset_distance SDATA(l05_sharkigator_position_offset_distance);
extern float shark_water_place[4] MACRO_ADDR; /* the hero's place, with z at the surface of the sea */
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int truncate_float_to_s32(float);
/* KEPT: ApproachWithVelocity with its arguments in this order. */
extern float ApproachWithVelocity_v(void *, float, void *, float, float, float) __asm__("func_00214D88");
extern char rilgar_water_surface_z[] MACRO_ADDR; /* z of shark_water_place */
extern float rilgar_water_surface_z_m __asm__("D_L05_001613A8") MACRO_ADDR; /* the same as a float */
extern char rilgar_zero_vec[] MACRO_ADDR;

/* How many frames the hero may swim before the ambusher comes. */
static inline short shark_attack_delay(int hero_is_inside_path) {
    if (hero_is_inside_path) {
        return 600;
    }
    return 180;
}

/* Sharkigators keep the hero out of the sea. Most only swim about; the ambusher eats a hero who stays at the
   surface.
   State 3 follows Lombyte's project (sharkigator_update): repeated join statements and the no-op moby++/moby-- give retail's schedule. */
void rilgar_sharkigator_update(Moby *moby) {
    SharkigatorVars *vars = (SharkigatorVars *)moby->pvars;
    LevelPath *path;
    float *yaw;
    float v[4] __attribute__((aligned(16)));
    float w[4] __attribute__((aligned(16)));
    float moved[4] __attribute__((aligned(16)));
    float goal_z;
    float distance;
    float goal_yaw;
    float height;
    int index;

    switch (moby->state) {
        case SHARK_STARTS:
            if (vars->is_ambusher != 0) {
                moby->state = SHARK_LURKS;
                moby->flags |= MOBY_HIDDEN;
                moby->update_dist = 255;
                vars->water_z = moby->pos.z;
                vars->attack_timer = scale_ticks(30);
                return;
            }
            index = vars->path;
            if (index == -1) {
                DeleteMoby(moby);
                return;
            }
            vars->path_point = random_integer_below(((LevelPath *)l05_paths[index])->count);
            vars->point_timer = scale_ticks(600);
            if (moby->next_seq != SHARK_ANIM_SWIM) {
                MobyBlendAnimation(moby, SHARK_ANIM_SWIM, 0, scale_ticks(10));
            }
            height = ((LevelPath *)l05_paths[vars->path])->points[0].z - l05_sharkigator_position_offset_distance;
            moby->pos.z = height;
            vars->swim_z = height;
            moby->state = SHARK_SWIMS;
            return;
        case SHARK_SWIMS:
            path = (LevelPath *)l05_paths[vars->path];
            qcopy(v, &path->points[vars->path_point]);
            yaw = &moby->rot.z;
            goal_yaw = fast_atan2(v[0] - moby->pos.x, v[1] - moby->pos.y);
            SteerAngleWithVelocity(yaw, &vars->turn_velocity, goal_yaw, g_frame_time_sq * DEG(180),
                                   g_frame_time_sq * DEG(180), g_frame_time * DEG(180));
            vec_scale_to_length(w, &moby->rot_row0, g_frame_time * 3.0f);
            FastVecAdd(&moby->pos, &moby->pos, w);
            distance = fast_vec_dist(&moby->pos, v);
            if (distance < 3.0f || fast_dec_timer(&vars->point_timer) != 0) {
                int step = random_integer_below(((LevelPath *)l05_paths[vars->path])->count);
                vars->path_point = (vars->path_point + step) % ((LevelPath *)l05_paths[vars->path])->count;
                vars->point_timer = scale_ticks(600);
            }
            {
                Hero *hero = &g_hero;
                if ((hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                     hero->state.current == HERO_STATE_WATER_JUMP) &&
                    vec_distance_xy(&moby->pos, &hero->motion.pos) < 8.0f) {
                    /* It dives under a hero who swims close to it. */
                    goal_z = shark_water_place[2] - l05_sharkigator_position_offset_distance - 2.0f;
                } else {
                    goal_z = shark_water_place[2] - l05_sharkigator_position_offset_distance - 0.5f;
                    spawn_sharkigator_surface_effects(moby);
                }
            }
            ApproachWithVelocity_v(&moby->pos.z, goal_z, &vars->z_velocity, g_frame_time_sq + g_frame_time_sq,
                                   g_frame_time_sq + g_frame_time_sq, g_frame_time + g_frame_time);
            return;
        case SHARK_LURKS: {
            fast_dec_timer(&vars->attack_timer);
            {
                Hero *hero = &g_hero;
                height = absolute_float(hero->water_surface_z - vars->water_z);
                if (height < 0.33f && hero->state.control_mode == HERO_MODE_WATER_SURFACE) {
                    CameraSystem *camera;
                    if (vars->attack_timer != 0) {
                        return;
                    }
                    /* Nose up, 2 under the hero, with its side to the camera, which stays where it is. */
                    camera = &l05_camera;
                    moby->rot.y = -DEG(89);
                    moby->rot.z = FastAddRots(camera->rot.f[2], DEG(90));
                    euler_rotation_basis(&moby->rot_row0, &moby->rot);
                    qcopy(&moby->pos, &hero->motion.pos);
                    vec_scale_to_length(v, &moby->rot_row2, l05_sharkigator_position_offset_distance);
                    FastVecSub(&moby->pos, &moby->pos, v);
                    moby->pos.z -= 2.0f;
                    vars->z_velocity = g_frame_time * 10.0f;
                    moby->flags &= ~MOBY_HIDDEN;
                    if (moby->next_seq != SHARK_ANIM_BITE) {
                        MobyBlendAnimation(moby, SHARK_ANIM_BITE, 0, scale_ticks(5));
                    }
                    moby->command = 0;
                    moby->state = SHARK_LEAPS;
                    pose_camera_start(&camera->pos, &camera->rot, 0, 0, 0);
                    return;
                }
            }
            {
                Hero *hero = &g_hero;
                LevelPath *water;
                int delay;
                if (hero->state.current == HERO_STATE_WATER_JUMP) {
                    return;
                }
                water = (LevelPath *)l05_paths[vars->path];
                delay = shark_attack_delay(point_in_path_xy(&hero->motion.pos, water->points, water->count));
                vars->attack_timer = scale_ticks(delay);
            }
            return;
        }
        case SHARK_LEAPS: {
            float speed;
            {
                Hero *hero = &g_hero;
                if (hero->water_surface_z < moby->pos.z || vars->z_velocity < 0.0f) {
                    /* It has the hero: they are hidden, and 20 higher so that nothing else touches them (assumed). */
                    if (hero->state.current != HERO_STATE_STAND_STILL) {
                        qcopy_nc(v, &hero->motion.pos);
                        v[2] = hero->water_surface_z;
                        spawn_sharkigator_splash_effects(moby, v);
                        place_hero(&hero->motion.pos, &hero->motion.rot, HERO_STATE_STAND_STILL, 0);
                        hero->hide_hero = 1;
                        hero->motion.pos.f[2] += 20.0f;
                    } else {
                        qcopy(&hero->motion.pos, &moby->pos);
                        hero->hide_hero = 1;
                        hero->motion.pos.f[2] += 20.0f;
                    }
                    /* no-op: keeps retail's delay-slot fill around the splash call */
                    moby++;
                    moby--;
                    speed = vars->z_velocity;
                } else {
                    speed = vars->z_velocity;
                }
            }
            {
                float gravity = g_frame_time_sq * 10.0f;
                float turn_over_speed = g_frame_time + g_frame_time;
                moby->pos.z = moby->pos.z + speed;
                {
                    float speed = vars->z_velocity - gravity;
                    vars->z_velocity = speed;
                    if (speed < turn_over_speed) {
                        /* Near the top it turns over, nose down, round its middle and not round its feet. */
                        vec_scale_to_length(v, &moby->rot_row2, l05_sharkigator_position_offset_distance);
                        SteerAngleWithVelocity(&moby->rot.y, &vars->turn_velocity, DEG(89), g_frame_time_sq * DEG(720),
                                               g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
                        euler_rotation_basis(&moby->rot_row0, &moby->rot);
                        vec_scale_to_length(w, &moby->rot_row2, l05_sharkigator_position_offset_distance);
                        FastVecSub(moved, w, v);
                        FastVecSub(&moby->pos, &moby->pos, moved);
                    }
                }
            }
            if (vars->z_velocity < 0.0f) {
                Hero *hero = &g_hero;
                if (moby->pos.z < hero->water_surface_z && moby->command == 0) {
                    moby->command = SHARK_HAS_SPLASHED;
                    Moby_PlaySound(0, 0, moby);
                    vec_scale_to_length(v, &moby->rot_row2, l05_sharkigator_position_offset_distance);
                    FastVecAdd(v, v, &moby->pos);
                    v[2] = hero->water_surface_z;
                    spawn_sharkigator_splash_effects(moby, (char *)v);
                }
            }
            if (vars->z_velocity < 0.0f && moby->pos.z < vars->water_z - 8.0f) {
                hero_respawn();
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) != 0 && moby->next_seq != SHARK_ANIM_SWIM) {
                MobyBlendAnimation(moby, SHARK_ANIM_SWIM, 0, scale_ticks(10));
            }
        }
    }
}

/* Rings on the water over a shark that swims at the surface: two, one each way round, every 3 to 5 frames. */
void spawn_sharkigator_surface_effects(Moby *moby) {
    SharkigatorVars *vars = (SharkigatorVars *)moby->pvars;
    int i;
    float v[4];
    Particle *ring;
    char *sideways;
    char *pos;
    char *surface_z;
    float angle;
    if (fast_dec_timer(&vars->splash_timer) != 0) {
        i = 0;
        sideways = &moby->rot_row1;
        pos = &moby->pos;
        surface_z = rilgar_water_surface_z;
        for (; i < 2; i++) {
            /* The game works this angle out and does not use it. */
            angle = FastAddRots(FastAddRots(moby->rot.z, DEG(180)),
                                random_float_between(-0.78539801f, 0.78539801f) /* 45 degrees */);
            FastVecScale(v, sideways, random_float_between(-0.5f, 0.5f));
            FastVecAdd(v, v, pos);
            v[2] = rilgar_water_surface_z_m + 0.05f;
            ring = spawn_splash_particle(v, rilgar_zero_vec, surface_z, random_float_between(0.7f, 1.0f),
                                         i == 0 ? 2.0f : -2.0f);
            if (ring != 0) {
                ring->timer = scale_ticks(15);
            }
            vars->splash_timer = truncate_float_to_s32(random_float_between(3.0f, 5.0f));
        }
    }
}

/* The splash of the leap and of the fall: a burst, 16 drops and 16 rings on the water. */
void spawn_sharkigator_splash_effects(int unused, char *place) {
    float v[4];
    Moby *burst;
    int i;
    char *surface_z;
    int life;
    burst = spawn_burst_moby(place, 3.0f);
    if (burst) {
        burst->alpha = 112;
    }
    surface_z = rilgar_water_surface_z;
    for (i = 15; i >= 0; i--) {
        float angle = random_angle_radians();
        float speed = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
        v[0] = FastCos(angle) * speed;
        v[1] = FastSin(angle) * speed;
        v[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
        life = random_int_between(90, 120);
        /* mode 0 hits nothing, 1 makes a ring where it falls into water */
        spawn_drop_particle(place, v, random_integer_below(2), life);
    }
    for (i = 0; i < 16; i++) {
        Particle *ring;
        random_vector(v, 1.0f, 1.0f);
        FastVecAdd(v, v, place);
        v[2] = rilgar_water_surface_z_m + 0.05f;
        ring = spawn_splash_particle(v, rilgar_zero_vec, surface_z, random_float_between(0.7f, 1.0f),
                                     i == 0 ? 2.0f : -2.0f);
        if (ring) {
            ring->timer = truncate_float_to_s32(multiply_global_factor(random_float_between(30.0f, 60.0f)));
        }
    }
}

/* ---- Scenery ship */

enum SceneryShipState { SHIP_STARTS = 0, SHIP_FLIES = 1, SHIP_BREAKS = 2 };

#define SHIP_TRAILS 3 /* one behind each engine */
#define SHIP_TRAIL_POINTS 16 /* places kept of each trail, one from every fourth frame */
#define SHIP_WRECK_CLASS 1838 /* the hull of the ship without its engines */

/* The traffic in the sky: all ships of a group draw their trails and glows together. */
typedef struct SceneryShipVars {
    s32 path; /* 0x000 */
    f32 path_start; /* 0x004 where on it the ship starts, 0 to 1 */
    f32 path_pos; /* 0x008 where it is: 2.5 is halfway between points 2 and 3 */
    f32 piece_length; /* 0x00C of the first piece of the path; the speed counts on all being as long */
    s32 pad_010[3];
    f32 trail_phase; /* 0x01C of Moby.glow_color */
    Vec4f trail[SHIP_TRAILS][SHIP_TRAIL_POINTS]; /* 0x020 rings; the newest place is at trail_head */
    s16 trail_length; /* 0x320 how many of the points are used */
    s16 trail_head; /* 0x322 */
    s32 *trail_draw_frame; /* 0x324 shared by the group: the last frame one of them asked for the drawing */
    s32 voice; /* 0x328 -1 none */
    s32 pad_32C;
    Vec4A engine[SHIP_TRAILS]; /* 0x330 places of the glows: joints 0 to 2 */
    s32 engine_color; /* 0x360 */
    s32 *glow_draw_frame; /* 0x364 as trail_draw_frame */
    f32 engine_phase; /* 0x368 */
} SceneryShipVars;

extern int rilgar_frame_count MACRO_ADDR;

/* Draw callback: the glows at the engines of every ship in the group. */
void draw_group_moby_glow_quads(Moby *moby) {
    Moby *ship;
    int i;
    SceneryShipVars *vars;
    Vec4A *engine;
    get_first_moby_in_group(&ship, moby->group, 0, 0);
    while (ship != 0) {
        if (ship->visible != 0) {
            vars = (SceneryShipVars *)ship->pvars;
            if (ship->oclass == moby->oclass) {
                engine = vars->engine;
                for (i = 2; i >= 0; i--) {
                    draw_offset_textured_effect_quad(engine, vars->engine_color, 0.45f, 0.4f);
                    engine++;
                }
            }
        }
        get_next_moby_in_group(&ship, ship, 0, 0);
    }
}

/* Lets the engines pulse between two colours, and asks for their drawing, once a frame for the whole group. */
void update_moby_glow_and_queue_draw(Moby *moby) {
    if (moby->group != 255 && moby->visible != 0) { /* 255: no group */
        SceneryShipVars *vars = (SceneryShipVars *)moby->pvars;
        Vec4A *engine = vars->engine;
        int i;
        int color;
        int frame;
        int blue;
        for (i = 0; i < SHIP_TRAILS; i++) {
            moby_point_position(moby, i, engine);
            engine++;
        }
        vars->engine_phase = FastAddRots(vars->engine_phase, g_frame_time * DEG(110));
        color = FastTweenColor(0x1E1EB4, 0x1EB41E, FastSin(vars->engine_phase) * 0.5f + 0.5f);
        frame = rilgar_frame_count;
        moby->glow_color = color;
        blue = (color & 0xFF0000) | 0x30000000; /* and 48 of 128 as alpha */
        vars->engine_color = blue | (color & 0xFF00) | (color & 0xFF);
        if (frame != 0) {
            int *last = vars->glow_draw_frame;
            if (frame != *last) {
                *last = frame;
                AddDrawCallback(draw_group_moby_glow_quads, moby);
            }
        }
    }
}

extern void draw_group_scenery_ship_trails(Moby *moby);
extern void advance_scenery_ship_along_path(Moby *moby, LevelPath *path);
extern float frame_scale MACRO_ADDR;
extern float rilgar_scenery_ship_speed SDATA(rilgar_scenery_ship_speed);
extern float scenery_ship_initialization_scale_multiplier_gp SDATA(scenery_ship_initialization_scale_multiplier_gp);
extern int l05_scenery_ship_glow_pulse_start_color SDATA(l05_scenery_ship_glow_pulse_start_color);
extern int l05_scenery_ship_glow_pulse_end_color SDATA(l05_scenery_ship_glow_pulse_end_color);
extern short l05_scenery_ship_trail_segment_limit;
/* KEPT: the same as a float, for scenery_ship_update. */
extern float l05_scenery_ship_trail_segment_limit_r SDATA(D_L05_001614A0);
/* KEPT: these are declared short and read as what they are, for the registers. */
#define SHIP_TRAIL_LIMIT (*(float *)&l05_scenery_ship_trail_segment_limit) /* how many points of the trails are drawn */
extern int l05_scenery_ship_glow_update_enabled SDATA(l05_scenery_ship_glow_update_enabled);
extern float rilgar_scenery_ship_wreck_push SDATA(rilgar_scenery_ship_wreck_push);
extern float rilgar_scenery_ship_wreck_lift SDATA(rilgar_scenery_ship_wreck_lift);

/* A ship that flies round a path over the city with three trails behind it. A hit breaks it. */
void scenery_ship_update(Moby *moby) {
    SceneryShipVars *vars = (SceneryShipVars *)moby->pvars;
    struct HitMessage *hit;
    LevelPath *path;
    int i;
    int j;
    int life;
    int is_hit; /* KEPT: one `if` for both gives other code */
    Vec4 left;
    Vec4 middle;
    Vec4 right;
    float way_in;
    float way_out;
    float turn;
    float sharpest;
    float scale;

    /* Not while the camera is down in the sewer. */
    if (l05_camera.pos.f[2] < 55.0f) {
        return;
    }
    hit = (struct HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0); /* a bit of the hero's hits too */
    is_hit = 0;
    switch (moby->state) {
        case SHIP_STARTS: {
            moby->update_dist = 255;
            moby->draw_dist = 255;
            moby->scale = moby->pclass->scale * scenery_ship_initialization_scale_multiplier_gp;
            vars->trail_phase = random_angle_radians();
            vars->voice = -1;
            vars->engine_phase = random_angle_radians();
            path = (LevelPath *)l05_paths[vars->path];
            /* The first ship of a path puts into w of each point how far a ship leans there: as much as the path turns,
               scaled to 60 degrees in the sharpest turn. The first and the last point are not looked at for that, so it
               may lean more there. */
            if (path->points[0].w == -1.0f) {
                sharpest = 0.0f;
                way_in = fast_atan2(path->points[0].x - path->points[path->count - 1].x,
                                    path->points[0].y - path->points[path->count - 1].y);
                way_out = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
                path->points[0].w = FastSubRots(way_out, way_in);
                for (i = 1; i < path->count - 1; i++) {
                    way_in = fast_atan2(path->points[i].x - path->points[i - 1].x,
                                        path->points[i].y - path->points[i - 1].y);
                    way_out = fast_atan2(path->points[i + 1].x - path->points[i].x,
                                         path->points[i + 1].y - path->points[i].y);
                    turn = FastSubRots(way_out, way_in);
                    path->points[i].w = turn;
                    if (sharpest < absolute_float(turn)) {
                        sharpest = absolute_float(path->points[i].w);
                    }
                }
                way_in = fast_atan2(path->points[path->count - 1].x - path->points[path->count - 2].x,
                                    path->points[path->count - 1].y - path->points[path->count - 2].y);
                way_out = fast_atan2(path->points[0].x - path->points[path->count - 1].x,
                                     path->points[0].y - path->points[path->count - 1].y);
                path->points[path->count - 1].w = FastSubRots(way_out, way_in);
                scale = DEG(60) / sharpest;
                for (j = 0; j < path->count; j++) {
                    path->points[j].w = path->points[j].w * scale;
                }
            }
            vars->piece_length = fast_vec_dist(&path->points[0], &path->points[1]);
            moby->state = SHIP_FLIES;
            vars->path_pos = (float)path->count * vars->path_start;
            break;
        }
        case SHIP_FLIES: {
            float phase = FastAddRots(vars->trail_phase, g_frame_time * DEG(720));
            float wave;
            vars->trail_phase = phase;
            wave = FastSin(phase);
            moby->glow_color = FastTweenColor(l05_scenery_ship_glow_pulse_start_color,
                                              l05_scenery_ship_glow_pulse_end_color, (wave + 1.0f) * 0.5f);
            advance_scenery_ship_along_path(moby, l05_paths[vars->path]);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(1, 4, (int)moby);
            }
            /* The newest point of each trail goes with its engine; every fourth frame it stays and a new one begins. */
            if ((rilgar_frame_count & 3) == 0) {
                vars->trail_head = (vars->trail_head + 1) & (SHIP_TRAIL_POINTS - 1);
                if ((float)vars->trail_length < l05_scenery_ship_trail_segment_limit_r) {
                    vars->trail_length++;
                }
            }
            left.q = 0;
            left.f[0] = -1.2f;
            left.f[1] = 0.4f;
            left.f[2] = 0.45f;
            transform_vector_by_basis(&left, &left, &moby->rot_row0);
            FastVecAdd(&vars->trail[0][vars->trail_head], &left, &moby->pos);
            vars->trail[0][vars->trail_head].w = 1.0f;
            middle.q = 0;
            middle.f[0] = -1.5f;
            middle.f[2] = -0.3f;
            transform_vector_by_basis(&middle, &middle, &moby->rot_row0);
            FastVecAdd(&vars->trail[1][vars->trail_head], &middle, &moby->pos);
            vars->trail[1][vars->trail_head].w = 1.0f;
            right.q = 0;
            right.f[0] = -1.2f;
            right.f[1] = -0.4f;
            right.f[2] = 0.45f;
            transform_vector_by_basis(&right, &right, &moby->rot_row0);
            FastVecAdd(&vars->trail[2][vars->trail_head], &right, &moby->pos);
            vars->trail[2][vars->trail_head].w = 1.0f;
            if (rilgar_frame_count != *vars->trail_draw_frame) {
                *vars->trail_draw_frame = rilgar_frame_count;
                AddDrawCallback(draw_group_scenery_ship_trails, moby);
            }
            /* No collision with x or y below 8, at two edges of the level; the other two are not tested. */
            if (moby->pos.x < 8.0f) {
                moby->collision = 0;
            } else if (moby->pos.y < 8.0f) {
                moby->collision = 0;
            } else {
                moby->collision = moby->pclass->collision;
            }
            if (hit != 0 && 0.0f < hit->damage) {
                is_hit = 1;
            }
            if (is_hit) {
                moby->state = SHIP_BREAKS;
            }
            break;
        }
        case SHIP_BREAKS: {
            Moby_PlaySound(0, 0, (int)moby);
            FastVecScale(&left, &moby->rot_row0, rilgar_scenery_ship_wreck_push * frame_scale);
            left.f[2] = left.f[2] + rilgar_scenery_ship_wreck_lift * frame_scale;
            life = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_WRECK_CLASS, &moby->pos, &moby->rot, life, 0, g_frame_time_sq * 12.0f, &left,
                               rilgar_zero_vec, rilgar_zero_vec);
            life = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_WRECK_CLASS, &moby->pos, &moby->rot, life, 0, g_frame_time_sq * 12.0f, &left,
                               rilgar_zero_vec, rilgar_zero_vec);
            life = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_WRECK_CLASS, &moby->pos, &moby->rot, life, 0, g_frame_time_sq * 12.0f, &left,
                               rilgar_zero_vec, rilgar_zero_vec);
            DeleteMoby(moby);
            return;
        }
    }
    if (l05_scenery_ship_glow_update_enabled) {
        update_moby_glow_and_queue_draw(moby);
    }
}

/* Flies a ship on along its path, round and round, and leans it over in the turns. */
/* FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
void advance_scenery_ship_along_path(Moby *moby, LevelPath *path) {
    SceneryShipVars *vars = (SceneryShipVars *)moby->pvars;
    vars->path_pos = vars->path_pos + rilgar_scenery_ship_speed * g_frame_time / vars->piece_length;
    if ((float)path->count < vars->path_pos) {
        vars->path_pos = vars->path_pos - (float)path->count;
    }
    sample_camera_path(path, 1, &moby->pos, &moby->rot, 0, vars->path_pos);
    moby->rot.x = moby->rot.w; /* sample_camera_path gives the w of the points there */
}

extern void libc_memset(void *, int, int);

extern unsigned char gCheats[] MACRO_ADDR;
extern int l05_scenery_ship_trail_callback_disabled SDATA(l05_scenery_ship_trail_callback_disabled);
extern int l05_scenery_ship_trail_ribbon_draw_disabled SDATA(l05_scenery_ship_trail_ribbon_draw_disabled);
extern short l05_scenery_ship_trail_blend_a_selector;
extern short l05_scenery_ship_trail_blend_b_selector;
extern short l05_scenery_ship_trail_blend_c_selector;
extern short l05_scenery_ship_trail_blend_d_selector;
extern short l05_scenery_ship_trail_fade_start_color;
extern short l05_scenery_ship_trail_fade_end_color;
extern short *rilgar_moby_groups[]; /* the mobys of each group: their numbers, the last one with the highest bit */
#define MOBY_LIST_INDEX 0x7FFF
extern int moby_pool_4f60 MACRO_ADDR; /* the mobys of the level; a number, for the address arithmetic */
#define SHIP_TRAIL_BLEND_A (*(int *)&l05_scenery_ship_trail_blend_a_selector)
#define SHIP_TRAIL_BLEND_B (*(int *)&l05_scenery_ship_trail_blend_b_selector)
#define SHIP_TRAIL_BLEND_C (*(int *)&l05_scenery_ship_trail_blend_c_selector)
#define SHIP_TRAIL_BLEND_D (*(int *)&l05_scenery_ship_trail_blend_d_selector)
#define SHIP_TRAIL_START_COLOR (*(int *)&l05_scenery_ship_trail_fade_start_color)
#define SHIP_TRAIL_END_COLOR (*(int *)&l05_scenery_ship_trail_fade_end_color)
extern float rilgar_ship_trail_uvs[][2];

/* Draw callback: the trails of every ship in the group. A trail is an upright ribbon, 0.3 high, that fades out
   towards its end. The colours are the same for all, so they are worked out first. */
void draw_group_scenery_ship_trails(Moby *moby) {
    CornerQuad quads[SHIP_TRAIL_POINTS];
    float edge[2][4]; /* from the middle of the ribbon up and down */
    float ball[4];
    int i;
    int j;
    short *list;
    Moby *ship;
    SceneryShipVars *vars;
    float phase;
    float ratio;
    u64 texture;
    CornerQuad *quad;

    if (l05_scenery_ship_trail_callback_disabled != 0) {
        return;
    }
    if (gCheats[CHEAT_LONG_TRAILS] != 0) {
        SHIP_TRAIL_LIMIT = 16.0f;
    } else {
        SHIP_TRAIL_LIMIT = 5.0f;
    }
    for (i = 0; i < SHIP_TRAIL_POINTS; i++) {
        texture = GetEffectTex(19);
        quad = &quads[i];
        quad->tex0 = texture;
        quad->tex1 = GS_TEX1_SMOOTH;
        quad->clamp = 0;
        /* 0x80 is the fixed alpha */
        quad->alpha = (u64)SHIP_TRAIL_BLEND_A | ((u64)SHIP_TRAIL_BLEND_B << 2) | ((u64)SHIP_TRAIL_BLEND_C << 4) |
                      ((u64)SHIP_TRAIL_BLEND_D << 6) | 0x8000000000ULL;
        /* The end fades with the frames until the next point, so that it does not jump. */
        phase = IntToFloat((rilgar_frame_count + 3) & 3) / (SHIP_TRAIL_LIMIT * 4.0f);
        for (j = 0; j < 4; j++) {
            quads[i].uv[j][0] = rilgar_ship_trail_uvs[j][0];
            quads[i].uv[j][1] = rilgar_ship_trail_uvs[j][1];
            ratio = IntToFloat(i + 1 - (j >> 1)) / (SHIP_TRAIL_LIMIT + phase);
            if (ratio > 1.0f) {
                ratio = 1.0f;
            } else if (ratio < 0.0f) {
                ratio = 0.0f;
            }
            quads[i].color[j] = FastTweenColor(SHIP_TRAIL_START_COLOR, SHIP_TRAIL_END_COLOR, ratio);
        }
    }
    libc_memset(edge, 0, 32);
    edge[0][2] = 0.15f;
    edge[1][2] = -0.15f;
    list = rilgar_moby_groups[moby->group];
    do {
        ship = (Moby *)(((*list & MOBY_LIST_INDEX) << 8) + moby_pool_4f60);
        if (ship->oclass == MOBY_CLASS_SCENERY_SHIP && ship->state == SHIP_FLIES) {
            int piece;
            vars = (SceneryShipVars *)ship->pvars;
            qcopy_nc(ball, &ship->pos);
            ball[3] = 20.0f;
            if (FastBSphereCheck(ball, 512.0f) != -1) {
                for (piece = 0; piece < vars->trail_length; piece++) {
                    int older = (vars->trail_head - piece + 15) & 15;
                    int ribbon;
                    for (ribbon = 0; ribbon < SHIP_TRAILS; ribbon++) {
                        if (l05_scenery_ship_trail_ribbon_draw_disabled == 0) {
                            Vec4f *points = vars->trail[ribbon];
                            int k;
                            for (k = 0; k < 4; k++) {
                                int point = (older + (k >> 1)) & 15;
                                FastVecAdd(&quads[piece].corner[k], &points[point], edge[k & 1]);
                            }
                            draw_world_quad(&quads[piece], 0, 0);
                        }
                    }
                }
            }
        }
    } while (*list++ >= 0);
}
/* ---- Amoeboids on the race course */

/* Moby.state of an amoeboid. This one (MOBY_CLASS_AMOEBOID) is small prey on the race course; the enemies are in
   src/overlays/shared/water_pool_and_sand_mouse.c. */
enum AmoeboidState { AMOEBOID_STARTS = 0, AMOEBOID_WANDERS = 1, AMOEBOID_AWAY = 2 /* hidden after a hit */ };

typedef struct AmoeboidVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyWalk walk; /* 0x60 */
    s32 path; /* 0xB0 -1 none; the points it wanders between */
    s32 path_point; /* 0xB4 it walks to this one */
    s32 point_timer; /* 0xB8 and takes another one after this */
    f32 turn_velocity; /* 0xBC */
} AmoeboidVars;

extern char hero_globals_base[];
extern void handle_amoeboid_hits(Moby *moby);
extern void spawn_amoeboid_particles(Moby *moby);
extern void spawn_amoeboid_hit_sparks(Moby *moby, void *push);

/* An amoeboid wanders between the points of its path in no order. After a hit it is gone until the hero is far away. */
void amoeboid_update(Moby *moby) {
    AmoeboidVars *vars = (AmoeboidVars *)moby->pvars;
    float direction[4];
    handle_amoeboid_hits(moby);
    switch (moby->state) {
        case AMOEBOID_STARTS:
            moby->state = AMOEBOID_WANDERS;
            moby->update_dist = 64;
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, 0);
            }
            if (vars->path == -1 || ((LevelPath *)l05_paths[vars->path])->count == 0) {
                DeleteMoby(moby);
                return;
            }
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 1.0f;
            vars->walk.max_step_down = 1.0f;
            vars->walk.radius = truncate_float_to_s32(409.6f); /* 0.4 */
            vars->walk.max_speed = g_frame_time * 4.0f;
            break;
        case AMOEBOID_WANDERS: {
            LevelPath *path = (LevelPath *)l05_paths[vars->path];
            float yaw = fast_atan2(path->points[vars->path_point].x - moby->pos.x,
                                   path->points[vars->path_point].y - moby->pos.y);
            SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(60),
                                   g_frame_time_sq * DEG(60), g_frame_time * DEG(180));
            direction[0] = FastCos(moby->rot.z);
            direction[1] = FastSin(moby->rot.z);
            direction[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, direction, &vars->info.velocity, 1.0f);
            if (fast_dec_timer(&vars->point_timer) != 0 ||
                vec_distance_xy(&moby->pos, &((LevelPath *)l05_paths[vars->path])->points[vars->path_point]) < 1.0f) {
                int step = random_integer_below(((LevelPath *)l05_paths[vars->path])->count);
                vars->path_point = (vars->path_point + step) % ((LevelPath *)l05_paths[vars->path])->count;
                vars->point_timer = scale_ticks(600);
            }
            spawn_amoeboid_particles(moby);
            break;
        }
        case AMOEBOID_AWAY:
            if (48.0f < vec_distance_xy(&moby->pos, &g_hero.motion.pos)) {
                moby->state = AMOEBOID_WANDERS;
                moby->visible = 1;
                moby->flags &= ~MOBY_HIDDEN;
                moby->collision = moby->pclass->collision;
            }
            break;
    }
}

/* Any hit bursts the amoeboid. When the hero himself was what hit it, as when he drives over it, he gets a second of
   the speed of a boost pad. */
void handle_amoeboid_hits(Moby *moby) {
    struct HitMessage *hit = (struct HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit != 0) {
        Vec4 *step = &g_hero.motion.displacement;
        Moby *source;
        moby->state = AMOEBOID_AWAY;
        moby->visible = 0;
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN;
        spawn_amoeboid_hit_sparks(moby, step);
        Moby_PlaySound(0, 0, (int)moby);
        source = (Moby *)hit->source;
        if (source != 0 && source->oclass == MOBY_CLASS_RATCHET) {
            int boost = scale_ticks(60);
            Hero *hero = (Hero *)(step - 16); /* KEPT: from `step`, as g_hero gives other code */
            hero->boost_pad_timer += boost;
        }
        moby->hit_slot = 255; /* none */
    }
}

/* The slime it leaves on its way, two kinds of spots that grow: often big ones, now and then small ones. */
void spawn_amoeboid_particles(Moby *moby) {
    float pos[3];
    if (moby->visible != 0) {
        if (random_integer_below(19) == 0) {
            float angle = random_angle_radians();
            float distance = random_float_between(0.0f, 0.1f);
            float start_size = random_float_between(0.0f, 0.5f);
            float end_size = random_float_between(0.5f, 1.0f);
            int life = truncate_float_to_s32(random_float_between(120.0f, 180.0f));
            pos[0] = FastCos(angle) * distance;
            pos[1] = FastSin(angle) * distance;
            pos[2] = 0.0f;
            FastVecAdd(pos, pos, &moby->pos);
            spawn_tween_particle(pos, start_size, end_size, 0x30002028, 0x2020, scale_ticks(life));
        }
        if (random_integer_below(4) == 0) {
            float angle = random_angle_radians();
            float distance = random_float_between(0.0f, 0.1f);
            float start_size = random_float_between(0.0f, 1.75f);
            float end_size = random_float_between(1.75f, 2.25f);
            int life = truncate_float_to_s32(random_float_between(120.0f, 180.0f));
            pos[0] = FastCos(angle) * distance;
            pos[1] = FastSin(angle) * distance;
            pos[2] = 0.0f;
            FastVecAdd(pos, pos, &moby->pos);
            spawn_tween_particle(pos, start_size, end_size, 0x20002020, 0x2030, scale_ticks(life));
        }
    }
}

/* What flies off a burst amoeboid: 20 groups of 10 sparks. Those of a group begin at one place and fly nearly the same
   way. `push` is the velocity of the hero.
   KEPT: the same as spawn_amoeboid_burst_sparks, with the numbers in the code, as in the game. */
void spawn_amoeboid_hit_sparks(Moby *moby, void *push) {
    float place[4];
    float velocity[4];
    float end_velocity[4];
    Vec4f *pos = &moby->pos;
    int i, j;
    for (i = 0; i < 20; i++) {
        float angle, speed, up_speed;
        qcopy(place, pos);
        add_random_offset_to_vector_xyz(place, 0.25f);
        place[2] += 1.0f;
        angle = random_angle_radians();
        speed = random_float_between(1.0f, 8.0f);
        up_speed = random_float_between(2.0f, 6.0f);
        FastVecScale(velocity, push, random_float_between(0.0f, 1.0f));
        velocity[0] += FastCos(angle) * (speed * g_frame_time);
        velocity[1] += FastSin(angle) * (speed * g_frame_time);
        velocity[2] += up_speed * g_frame_time;
        qcopy(end_velocity, velocity);
        end_velocity[2] -= g_frame_time_sq * 20.0f * (float)scale_ticks(30); /* it falls for half a second */
        for (j = 0; j < 10; j++) {
            float size = random_float_between(0.5f, 1.5f);
            int start_color, end_color, in_ticks, mid_ticks;
            velocity[3] = size * 0.125f; /* w is the size */
            end_velocity[3] = size * 0.065f;
            add_random_offset_to_vector_xyz(place, 0.2f);
            add_random_offset_to_vector_xyz(end_velocity, g_frame_time * 0.5f);
            start_color = FastTweenColor(0x8000EEEE, 0x8000FF90, random_float_between(0.0f, 1.0f));
            end_color = FastTweenColor(0xFFEE, 0xFFEE, random_float_between(0.0f, 1.0f));
            in_ticks = scale_ticks(10);
            mid_ticks = scale_ticks(30);
            PartType02Spawn(place, velocity, end_velocity, start_color, end_color, in_ticks, mid_ticks,
                            truncate_float_to_s32(multiply_global_factor(random_float_between(5.0f, 25.0f))), -1);
        }
    }
}

/* Makes the hoverboard under a racer; 0 when there is no room. */
Moby *spawn_racer_hoverboard(Moby *racer) {
    Moby *board = CreateMoby(MOBY_CLASS_HOVERBOARD_439);
    if (board != 0) {
        board->update_dist = 255;
        board->draw_dist = 255;
        board->visible = 1;
        board->state = 2;
        qcopy(&board->pos, &racer->pos);
        qcopy(&board->rot, &racer->rot);
        board->spawn_frame = racer->spawn_frame; /* its light */
        moby_build_matrix(board);
    }
    return board;
}

/* ---- Extermibot */

enum ExtermibotState {
    BOT_STARTS = 0,
    BOT_STANDS = 1, /* decides what to do */
    BOT_WANDERS = 2, /* near its home; goes back to the state in Moby.command */
    BOT_CHASES = 4, /* by paths, round the edges it may not cross */
    BOT_STOPS_AT_EDGE = 5, /* until the taunt is over, or its target is in reach */
    BOT_ANSWERS_TAUNT = 6, /* walks straight to its target, not to the Taunter */
    BOT_AIMS = 7,
    BOT_STRIKES = 8,
    BOT_RESTS_AFTER_STRIKE = 9,
    BOT_GOES_HOME = 10,
    BOT_THROWN = 11,
    BOT_HIDDEN = 12, /* nothing here ends this state, and none is placed with start_hidden (measured) */
    BOT_13 = 13, /* nothing starts it */
    BOT_DIES = 14,
    BOT_WAITS = 15 /* for its floor button, or for the hero to come into its volume */
};

enum ExtermibotAnim {
    BOT_ANIM_STAND = 0,
    BOT_ANIM_WALK = 1,
    BOT_ANIM_RAISE_GUN = 2,
    BOT_ANIM_STRIKE = 3,
    BOT_ANIM_REST = 4,
    BOT_ANIM_THROWN = 5,
    BOT_ANIM_DIE = 6,
    BOT_ANIM_AIM = 7
};

#define BOT_HELMET_CLASS 1754
#define BOT_GUN_CLASS 1755
#define BOT_TANK_CLASS 1756 /* from its back */

/* The Extermibot: a small robot with a spray gun that only reaches as far as a blow. */
typedef struct ExtermibotVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    MobyWalk walk; /* 0x0D0 */
    TargetLock lock; /* 0x120 */
    JointTurn head; /* 0x170 which joint each of them turns: measured in the model */
    JointTurn waist; /* 0x1F0 */
    Vec4A home; /* 0x270 */
    Vec4A goal; /* 0x280 the next place on its way */
    f32 turn_velocity; /* 0x290 */
    f32 side_angle; /* 0x294 it goes this far beside the straight way while there is room */
    f32 side_angle_deg; /* 0x298 30 or -30; about every second chase changes the side */
    f32 sight; /* 0x29C how far it sees */
    f32 sight_now; /* 0x2A0 20 more after a Taunter called it */
    u8 pad_2A4[8];
    s32 side_timer; /* 0x2AC only written */
    s32 taunt_timer; /* 0x2B0 */
    s32 start_hidden; /* 0x2B4 */
    s32 wake_moby; /* 0x2B8 it waits for the command of this moby, a floor button (measured); -1 none */
    s32 wake_volume; /* 0x2BC or for the hero in this box; -1 none */
    s32 edge_path; /* 0x2C0 it does not cross this one */
    s32 walk_path; /* 0x2C4 the points it goes along when the edge is between it and its target */
    s32 prey_group; /* 0x2C8 a group of amoeboids that it hunts (measured), below 0 none */
    s32 target_path; /* 0x2CC it only sees the hero inside of this one; not for its prey */
    s16 strike_timer; /* 0x2D0 */
    s16 wander_frames; /* 0x2D2 */
    s32 edge_timer; /* 0x2D4 while it runs the edge is not tested, since it was far away */
    f32 glow_angle; /* 0x2D8 */
    s32 hidden_by_scene; /* 0x2DC */
} ExtermibotVars;
typedef char extermibot_vars_size[(sizeof(ExtermibotVars) == 736) ? 1 : -1];

extern void handle_extermibot_hits_and_update_targeting(Moby *moby);
extern void move_extermibot_along_path(Moby *moby, s32 place, f32 side_angle);

/* KEPT: resolve_point_path_segment_xy_clearance with its arguments in this order. */
extern void resolve_point_path_segment_xy_clearance_v(int, void *, void *, float) __asm__("func_L00_00262DF0");

extern int game_mode MACRO_ADDR;

extern float extermibot_scale SDATA(extermibot_scale);
extern int extermibot_aim_ticks SDATA(extermibot_aim_ticks);
extern float extermibot_spray_speed SDATA(extermibot_spray_speed);
extern float extermibot_spray_size_start SDATA(extermibot_spray_size_start);
extern float extermibot_spray_size_end SDATA(extermibot_spray_size_end);
extern float extermibot_spray_end_speed_z SDATA(extermibot_spray_end_speed_z);
extern float extermibot_spray_in_ticks_min SDATA(extermibot_spray_in_ticks_min);
extern float extermibot_spray_mid_ticks_min SDATA(extermibot_spray_mid_ticks_min);
extern float extermibot_spray_out_ticks_min SDATA(extermibot_spray_out_ticks_min);
extern int extermibot_spray_color_start SDATA(extermibot_spray_color_start);
extern int extermibot_spray_color_end SDATA(extermibot_spray_color_end);
extern int extermibot_spray2_color_start SDATA(extermibot_spray2_color_start);
extern int extermibot_spray2_color_end SDATA(extermibot_spray2_color_end);
extern int extermibot_timer0_stamp SDATA(extermibot_timer0_stamp);

#define BOT_SPEED 6.0f /* per second */
#define BOT_REACH 3.0f
#define BOT_RADIUS (extermibot_scale * 0.4f)


/* What step_moby_motion returns when the animation of the fall is over. */
#define KNOCK_LANDED (0x20 | KNOCK_ANIM_ENDED) /* nothing sets 0x20 */

/* An Extermibot stands or wanders at its home until it has a target: the hero, a Decoy or a Morph-o-Ray chicken inside
   of its part of the level (target_path), or an amoeboid of its group, wherever that is. It walks there a bit from the
   side and sprays from close by.
   A Taunter makes it see further. If it has no target even so, it walks to the hero all the same, not to the Taunter,
   until the taunt is over or an edge stops it. */
void extermibot_update(Moby *moby) {
    ExtermibotVars *vars = (ExtermibotVars *)moby->pvars;
    Moby *target;
    float direction[4];
    float step[4];
    float gun[4]; /* also: where the edge is */
    float place[4];
    int i;
    int j;
    float *yaw_now;
    float yaw;
    Vec4f *pos;

    manipulator_set_scale(&vars->head, 2.5f); /* with the cheat for big heads */
    /* KEPT: !(flags & MOBY_HIDDEN) gives other code. */
    if (game_mode == GAME_MODE_CUTSCENE && ((moby->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN)) {
        vars->hidden_by_scene = 1;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    } else if (vars->hidden_by_scene != 0 && game_mode == GAME_MODE_PLAY) {
        vars->hidden_by_scene = 0;
        moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
    if (moby->visible != 0 && fast_vec_dist(&moby->pos.x, rilgar_camera_pos) < 28.0f) {
        set_ground_height_band(moby); /* a shadow only near the camera */
        moby->shadow_range = 22;
    }
    handle_extermibot_hits_and_update_targeting(moby);
    target = vars->lock.moby;
    moby->scale = moby->pclass->scale * extermibot_scale;
    switch (moby->state) {
        case BOT_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            qcopy(&vars->home, &moby->pos);
            vars->info.health = 2.0f;
            vars->info.wrench_sound = 0;
            vars->taunt_timer = 0;
            vars->info.weight = 1;
            vars->info.aim_height = 1.0f;
            vars->info.max_health = 2;
            vars->info.look_range = truncate_float_to_s32(14.0f);
            vars->info.look_height = truncate_float_to_s32(11.2f);
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->walk.radius = truncate_float_to_s32(extermibot_scale * 409.6f);
            vars->walk.max_speed = g_frame_time * BOT_SPEED;
            vars->glow_angle = random_angle_radians();
            if (random_integer_below(2) != 0) {
                moby->flags |= MOBY_MIRRORED;
            } else {
                moby->flags &= ~MOBY_MIRRORED;
            }
            if (vars->start_hidden != 0) {
                moby->state = BOT_HIDDEN;
                moby->visible = 0;
                moby->collision = 0;
                moby->flags &= ~MOBY_IS_TARGET;
                moby->pos.z -= 20.0f;
                moby->draw_dist = 0;
            } else if (*(long *)&vars->wake_moby != -1) { /* wake_moby and wake_volume together */
                moby->flags &= ~MOBY_IS_TARGET;
                moby->state = BOT_WAITS;
                if (moby->next_seq != BOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BOT_ANIM_STAND, 0, 0);
                }
            } else {
                moby->state = BOT_STANDS;
                if (moby->next_seq != BOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BOT_ANIM_STAND, 0, 0);
                }
            }
            /* which points of walk_path see each other, for follow_path */
            build_symmetric_adjacency_masks(&vars->edge_path, 1, vars->walk_path);
            break;
        case BOT_STANDS:
            if (vars->lock.result != LOCK_NONE && random_integer_below(9) == 0) {
                if (follow_path(&vars->edge_path, 1, vars->walk_path, &moby->pos, &target->pos, direction,
                                BOT_RADIUS) != 0) {
                    if (random_integer_below(256) & 1) {
                        vars->side_angle_deg = -vars->side_angle_deg;
                    }
                    vars->side_angle = vars->side_angle_deg * DEG_TO_RAD;
                    vars->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                    moby->state = BOT_CHASES;
                    if (moby->next_seq != BOT_ANIM_WALK) {
                        MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(10));
                    }
                } else {
                    vars->lock.result = LOCK_NONE;
                }
            }
            if (vars->lock.result == LOCK_NONE && vars->taunt_timer != 0) {
                moby->state = BOT_ANSWERS_TAUNT;
                if (moby->next_seq != BOT_ANIM_WALK) {
                    MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(10));
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->visible != 0 && (random_integer_below(255) & 1)) {
                    /* The state may be BOT_CHASES by now: then it walks near its home first, and chases after. */
                    random_vector(&vars->goal.x, 0.0f, 4.0f);
                    vars->goal.z = 0.0f;
                    FastVecAdd(&vars->goal, &vars->goal, &vars->home);
                    vars->wander_frames = 0;
                    moby->command = moby->state;
                    moby->state = BOT_WANDERS;
                    if (moby->next_seq != BOT_ANIM_WALK) {
                        MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(10));
                    }
                } else if (moby->next_seq != BOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BOT_ANIM_STAND, 0, scale_ticks(10));
                }
            }
            break;
        case BOT_WANDERS:
            yaw_now = &moby->rot.z;
            pos = &moby->pos;
            yaw = fast_atan2(vars->goal.x - moby->pos.x, vars->goal.y - moby->pos.y);
            SteerAngleWithVelocity(yaw_now, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
            if (FastDiffRots(moby->rot.z, fast_atan2(vars->goal.x - moby->pos.x, vars->goal.y - moby->pos.y)) <
                DEG(90)) {
                direction[0] = FastCos(moby->rot.z) * 2.0f;
                direction[1] = FastSin(moby->rot.z) * 2.0f;
                direction[2] = 0.0f;
                MobySteerToward(moby, &vars->walk, direction, step, 1.0f);
                resolve_point_path_segment_xy_clearance_v(vars->edge_path, pos, pos, BOT_RADIUS);
            }
            vars->wander_frames++;
            if ((vec_distance_xy(pos, &vars->goal) < 1.0f && vars->wander_frames > scale_ticks(60)) ||
                vars->wander_frames > scale_ticks(180)) {
                moby->state = moby->command;
                if (moby->next_seq != BOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BOT_ANIM_STAND, 0, scale_ticks(20));
                }
            }
            break;
        case BOT_ANSWERS_TAUNT: {
            int near;
            yaw_now = &moby->rot.z;
            pos = &moby->pos;
            ApproachValue(&vars->walk.max_speed, g_frame_time * BOT_SPEED, g_frame_time_sq * 6.0f);
            yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            SteerAngleWithVelocity(yaw_now, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
            if (FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y)) <
                DEG(90)) {
                direction[0] = FastCos(moby->rot.z) * 2.0f;
                direction[1] = FastSin(moby->rot.z) * 2.0f;
                direction[2] = 0.0f;
                MobySteerToward(moby, &vars->walk, direction, step, 1.0f);
                resolve_point_path_segment_xy_clearance_v(vars->edge_path, pos, pos, BOT_RADIUS);
            }
            /* `gun` is the place where the edge crosses its way */
            near = 0; /* KEPT: a flag, for the match */
            if (path_8808(vars->edge_path, pos, &target->pos, gun) != 0 && fast_vec_dist(pos, gun) < 1.5f) {
                near = 1;
            }
            if (near) {
                moby->state = BOT_STOPS_AT_EDGE;
                if (moby->next_seq != BOT_ANIM_REST) {
                    MobyBlendAnimation(moby, BOT_ANIM_REST, 0, scale_ticks(20));
                }
            } else if (vars->taunt_timer != 0) {
                if (vec_distance_xy(pos, &target->pos) < BOT_REACH) {
                    moby->state = BOT_AIMS;
                    vars->strike_timer = scale_ticks(extermibot_aim_ticks);
                    if (moby->next_seq != BOT_ANIM_RAISE_GUN) {
                        MobyBlendAnimation(moby, BOT_ANIM_RAISE_GUN, 0, scale_ticks(10));
                    }
                }
            } else {
                moby->state = BOT_GOES_HOME;
            }
            break;
        }
        case BOT_STOPS_AT_EDGE:
            if (vars->taunt_timer == 0) {
                vars->walk.max_speed = 0.0f;
                moby->state = BOT_GOES_HOME;
                if (moby->next_seq != BOT_ANIM_WALK) {
                    MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(20));
                }
            } else if (vec_distance_xy(&moby->pos, &target->pos) < BOT_REACH) {
                moby->state = BOT_AIMS;
                vars->strike_timer = scale_ticks(extermibot_aim_ticks);
                if (moby->next_seq != BOT_ANIM_RAISE_GUN) {
                    MobyBlendAnimation(moby, BOT_ANIM_RAISE_GUN, 0, scale_ticks(10));
                }
            }
            break;
        case BOT_WAITS:
            if ((vars->wake_moby != -1 && ((Moby *)moby_pool_4f60)[vars->wake_moby].command != 0) ||
                (vars->wake_volume != -1 && is_point_in_cuboid(&g_hero.motion.pos, vars->wake_volume) != 0)) {
                moby->draw_dist = 64;
                moby->flags |= MOBY_IS_TARGET;
                moby->state = BOT_STANDS;
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (random_integer_below(255) & 1) {
                    random_vector(&vars->goal.x, 0.0f, 4.0f);
                    vars->goal.z = 0.0f;
                    FastVecAdd(&vars->goal, &vars->goal, &vars->home);
                    vars->wander_frames = scale_ticks(90); /* a shorter walk than from BOT_STANDS */
                    moby->command = moby->state;
                    moby->state = BOT_WANDERS;
                    if (moby->next_seq != BOT_ANIM_WALK) {
                        MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(10));
                    }
                } else if (moby->next_seq != BOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BOT_ANIM_STAND, 0, scale_ticks(10));
                }
            }
            break;
        case BOT_CHASES: {
            float dist = vec_distance_xy(&moby->pos, &target->pos);
            move_extermibot_along_path(moby, (s32)&target->pos, vars->side_angle);
            if (dist < BOT_REACH && FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x,
                                                                         target->pos.y - moby->pos.y)) < DEG(45)) {
                moby->state = BOT_AIMS;
                vars->strike_timer = scale_ticks(extermibot_aim_ticks);
                if (moby->next_seq != BOT_ANIM_RAISE_GUN) {
                    MobyBlendAnimation(moby, BOT_ANIM_RAISE_GUN, 0, scale_ticks(10));
                }
            }
            if (vars->lock.result == LOCK_NONE) {
                moby->state = BOT_GOES_HOME;
            }
            break;
        }
        case BOT_AIMS:
            yaw_now = &moby->rot.z;
            yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            SteerAngleWithVelocity(yaw_now, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq == BOT_ANIM_RAISE_GUN) {
                MobyBlendAnimation(moby, BOT_ANIM_AIM, 0, scale_ticks(5));
            }
            if (FastDecTimer(&vars->strike_timer) != 0) {
                float spray_yaw;
                moby->state = BOT_STRIKES;
                vars->strike_timer = 0;
                if (moby->next_seq != BOT_ANIM_STRIKE) {
                    MobyBlendAnimation(moby, BOT_ANIM_STRIKE, 0, scale_ticks(1));
                }
                /* Two sprays of 30 particles from the gun. w is their size at the start, and at the end. */
                spray_yaw = FastAddRots(moby->rot.z, 0.0f);
                direction[0] = FastCos(spray_yaw) * (extermibot_spray_speed * g_frame_time);
                direction[1] = FastSin(spray_yaw) * (extermibot_spray_speed * g_frame_time);
                direction[2] = 0.0f;
                direction[3] = extermibot_spray_size_start;
                step[2] = 0.0f;
                step[3] = extermibot_spray_size_end;
                moby_point_position(moby, 0, gun); /* point 0 is at its muzzle (assumed) */
                for (i = 29; i >= 0; i--) {
                    int in_ticks, mid_ticks;
                    qcopy(place, gun);
                    place[0] += random_float_between(-0.065f, 0.065f);
                    place[1] += random_float_between(-0.065f, 0.065f);
                    place[2] += random_float_between(-0.065f, 0.065f);
                    step[0] = random_float_between(-g_frame_time, g_frame_time);
                    step[1] = random_float_between(-g_frame_time, g_frame_time);
                    step[2] = random_float_between(-(extermibot_spray_end_speed_z * g_frame_time),
                                                   extermibot_spray_end_speed_z * g_frame_time);
                    in_ticks = truncate_float_to_s32(multiply_global_factor(
                        random_float_between(extermibot_spray_in_ticks_min, extermibot_spray_in_ticks_min * 2.0f)));
                    mid_ticks = truncate_float_to_s32(multiply_global_factor(
                        random_float_between(extermibot_spray_mid_ticks_min, extermibot_spray_mid_ticks_min * 1.2f)));
                    PartType02Spawn(place, direction, step, extermibot_spray_color_start, extermibot_spray_color_end,
                                    in_ticks, mid_ticks,
                                    truncate_float_to_s32(multiply_global_factor(random_float_between(
                                        extermibot_spray_out_ticks_min, extermibot_spray_out_ticks_min * 1.2f))),
                                    -1);
                }
                direction[3] = extermibot_spray_size_start * 0.1f;
                step[3] = extermibot_spray_size_end * 0.1f;
                for (j = 29; j >= 0; j--) {
                    int in_ticks, mid_ticks;
                    qcopy(place, gun);
                    place[0] += random_float_between(-0.065f, 0.065f);
                    place[1] += random_float_between(-0.065f, 0.065f);
                    place[2] += random_float_between(-0.065f, 0.065f);
                    step[0] = random_float_between(-g_frame_time, g_frame_time);
                    step[1] = random_float_between(-g_frame_time, g_frame_time);
                    step[2] = random_float_between(-(extermibot_spray_end_speed_z * g_frame_time),
                                                   extermibot_spray_end_speed_z * g_frame_time);
                    in_ticks = truncate_float_to_s32(multiply_global_factor(
                        random_float_between(extermibot_spray_in_ticks_min, extermibot_spray_in_ticks_min * 2.0f)));
                    mid_ticks = truncate_float_to_s32(multiply_global_factor(
                        random_float_between(extermibot_spray_mid_ticks_min, extermibot_spray_mid_ticks_min * 1.2f)));
                    PartType02Spawn(place, direction, step, extermibot_spray2_color_start, extermibot_spray2_color_end,
                                    in_ticks, mid_ticks,
                                    truncate_float_to_s32(multiply_global_factor(random_float_between(
                                        extermibot_spray_out_ticks_min, extermibot_spray_out_ticks_min * 1.2f))),
                                    -1);
                }
            }
            break;
        case BOT_STRIKES: {
            float yaw = FastAddRots(moby->rot.z, 0.0f);
            if (get_moby_anim_frame(moby) < 1.5f &&
                FastDiffRots(yaw, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y)) < DEG(15) &&
                vec_distance_xy(&moby->pos, &target->pos) < BOT_REACH &&
                absolute_float(target->pos.z - moby->pos.z) < 2.0f) {
                direction[0] = FastCos(moby->rot.z);
                direction[1] = FastSin(moby->rot.z);
                direction[2] = 0.0f;
                direction[3] = HIT_PUSH_MARK;
                qcopy(step, &target->pos);
                step[2] += 0.75f;
                /* The spray does not hurt a hero with the O2 Mask. items[2]: what he wears on his head (assumed). */
                PostHitMessage(target, (int)moby,
                               g_hero.items[2].item_id != ITEM_O2_MASK ? HIT_FROM_MOBY | HIT_HURTS_HERO : HIT_FROM_MOBY,
                               step, direction, 1.0f);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = BOT_RESTS_AFTER_STRIKE;
                if (moby->next_seq != BOT_ANIM_REST) {
                    MobyBlendAnimation(moby, BOT_ANIM_REST, 0, scale_ticks(10));
                }
            }
            break;
        }
        case BOT_RESTS_AFTER_STRIKE:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vec_distance_xy(&moby->pos, &target->pos) < BOT_REACH &&
                    FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y)) <
                        DEG(15)) {
                    moby->state = BOT_AIMS;
                    vars->strike_timer = scale_ticks(extermibot_aim_ticks);
                    if (moby->next_seq != BOT_ANIM_AIM) {
                        MobyBlendAnimation(moby, BOT_ANIM_AIM, 0, scale_ticks(5));
                    }
                } else {
                    vars->walk.max_speed = 0.0f;
                    moby->state = BOT_CHASES;
                    if (moby->next_seq != BOT_ANIM_WALK) {
                        MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(10));
                    }
                }
            }
            break;
        case BOT_GOES_HOME:
            move_extermibot_along_path(moby, (s32)&vars->home, 0.0f);
            if (vec_distance_xy(&moby->pos, &vars->home) < 1.0f) {
                moby->state = BOT_STANDS;
                if (moby->next_seq != BOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BOT_ANIM_STAND, 0, scale_ticks(3));
                }
            } else if (vars->lock.result != LOCK_NONE) {
                moby->state = BOT_CHASES;
                if (moby->next_seq != BOT_ANIM_WALK) {
                    MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(3));
                }
            } else if (vars->taunt_timer != 0) {
                moby->state = BOT_ANSWERS_TAUNT;
            }
            break;
        case BOT_THROWN:
            /* Back on the ground it chases on, which goes home without a target. With no way home it explodes. */
            if (step_moby_motion(moby, &vars->knock) & KNOCK_LANDED) {
                if (follow_path(&vars->edge_path, 1, vars->walk_path, &moby->pos, (s32)&vars->home, direction,
                                BOT_RADIUS) != 0) {
                    moby->state = BOT_CHASES;
                    if (moby->next_seq != BOT_ANIM_WALK) {
                        MobyBlendAnimation(moby, BOT_ANIM_WALK, 0, scale_ticks(10));
                    }
                    break;
                }
                spawn_small_explosion(moby, &moby->pos, -1, 0.5f, 13.0f);
                DeleteMoby(moby);
                return;
            }
            if (moby->pos.z < 2.0f) {
                DeleteMoby(moby);
                return;
            }
            break;
        case BOT_13:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = BOT_STANDS;
                if (moby->next_seq != BOT_ANIM_STAND) {
                    MobyBlendAnimation(moby, BOT_ANIM_STAND, 0, scale_ticks(10));
                }
            }
            break;
        case BOT_DIES:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_LANDED) {
                spawn_small_explosion(moby, &moby->pos, -1, 0.5f, 13.0f);
                SpawnBreakFragment(moby, BOT_HELMET_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                                   rilgar_zero_vec, rilgar_zero_vec);
                SpawnBreakFragment(moby, BOT_GUN_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                                   rilgar_zero_vec, rilgar_zero_vec);
                SpawnBreakFragment(moby, BOT_TANK_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                                   rilgar_zero_vec, rilgar_zero_vec);
                DeleteMoby(moby);
                return;
            }
            if (moby->pos.z < 0.0f) {
                DeleteMoby(moby);
                return;
            }
            break;
    }
    /* timer 0 of the machine, for a measurement (assumed) */
    extermibot_timer0_stamp = *(volatile int *)0x10000000;
}
extern float extermibot_knockback_gravity_gp SDATA(extermibot_knockback_gravity_gp);
extern float extermibot_death_knockback_gravity_gp SDATA(extermibot_death_knockback_gravity_gp);
extern float extermibot_nonlethal_knockback_xy_scale_gp SDATA(extermibot_nonlethal_knockback_xy_scale_gp);
extern float extermibot_nonlethal_knockback_z_scale_gp SDATA(extermibot_nonlethal_knockback_z_scale_gp);
extern float extermibot_death_knockback_xy_scale_gp SDATA(extermibot_death_knockback_xy_scale_gp);
extern float extermibot_death_knockback_z_scale_gp SDATA(extermibot_death_knockback_z_scale_gp);
extern int l05_extermibot_glow_color_start SDATA(l05_extermibot_glow_color_start);
extern int l05_extermibot_glow_color_end SDATA(l05_extermibot_glow_color_end);
extern float g_frame_scale_sq MACRO_ADDR;

extern Moby *find_nearest_extermibot_group_target(Moby *self, int group);

/* What an Extermibot does each frame in any state: takes hits, looks for the hero or an amoeboid to go for, glows, and
   turns its head and waist to the hero while it is after them. */
void handle_extermibot_hits_and_update_targeting(Moby *moby) {
    Vec4 from;
    Vec4 source_pos;
    int result;
    float damage;
    float yaw;
    float death_yaw;
    ExtermibotVars *vars;
    HitMessage *hit;
    int response;
    int k;

    vars = (ExtermibotVars *)moby->pvars;
    fast_dec_timer(&vars->edge_timer);
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit != 0) {
        /* A hit from close by, with a wall between the two, does not count. */
        qcopy(&from, &moby->pos);
        from.f[2] = from.f[2] + 0.5f;
        if (hit->source != 0) {
            if (((Moby *)hit->source)->oclass == MOBY_CLASS_WRENCH) {
                qcopy(&source_pos, &g_hero.motion.body_center);
            } else if ((((Moby *)hit->source)->pclass != 0 &&
                        ((Moby *)hit->source)->pclass->type == MOBY_TYPE_CREATURE) ||
                       ((Moby *)hit->source)->oclass == MOBY_CLASS_DOOM_BOT) {
                qcopy(&source_pos, &from); /* never a wall */
            } else {
                qcopy(&source_pos, &((Moby *)hit->source)->pos);
            }
        } else {
            qcopy(&source_pos, &hit->place);
        }
        if (fast_vec_dist(&from, &source_pos) < 24.0f && coll_line(&from, &source_pos, 2, moby, 0) != 0) {
            hit = 0;
        }
    }
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != BOT_DIES) {
        vars->info.health = vars->info.health - damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        k = truncate_float_to_s32(extermibot_scale * 409.6f);
        vars->knock.height = extermibot_scale * 0.4f;
        vars->knock.gravity = extermibot_knockback_gravity_gp * g_frame_time_sq;
        vars->knock.radius = k;
        vars->knock.flags = 9; /* what 1 and 8 do is not known */
        vars->knock.unk_3D = 0;
        switch (response) {
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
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
                vars->knock.top_anim_time = 5.0f;
                vars->knock.speed = extermibot_nonlethal_knockback_xy_scale_gp * g_frame_time;
                vars->knock.rise_speed = extermibot_nonlethal_knockback_z_scale_gp * g_frame_time;
                vars->knock.land_anim_time = 10.0f;
                /* BUG: here and below the source may be 0, as the tests above and below know. */
                yaw =
                    fast_atan2(moby->pos.x - ((Moby *)hit->source)->pos.x, moby->pos.y - ((Moby *)hit->source)->pos.y);
                from.q = hit->push.q;
                split_hit_push(&from, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, BOT_ANIM_THROWN, 1, 0);
                moby->state = BOT_THROWN;
                vars->fade.color[0] = 120;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knock.gravity = extermibot_death_knockback_gravity_gp * g_frame_time_sq;
                vars->knock.speed = extermibot_death_knockback_xy_scale_gp * g_frame_time;
                vars->knock.rise_speed = extermibot_death_knockback_z_scale_gp * g_frame_time;
                vars->knock.top_anim_time = 5.5f;
                vars->knock.land_anim_time = 11.0f;
                death_yaw =
                    fast_atan2(moby->pos.x - ((Moby *)hit->source)->pos.x, moby->pos.y - ((Moby *)hit->source)->pos.y);
                from.q = hit->push.q;
                split_hit_push(&from, &death_yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, death_yaw, BOT_ANIM_DIE, 1, 0);
                moby->state = BOT_DIES;
                vars->fade.color[0] = 240;
                if (hit->source != 0 && ((Moby *)hit->source)->pclass != 0 &&
                    ((Moby *)hit->source)->pclass->type == MOBY_TYPE_CREATURE) {
                    SetDeathBits(moby, 0x800, -1); /* 0x800: one of the flags for the bolts it drops */
                } else {
                    SetDeathBits(moby, 0, -1);
                }
                break;
        }
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = 255; /* none */
    StepColorFade(moby, &vars->fade);
    if (vars->info.taunter != 0) {
        vars->taunt_timer = truncate_float_to_s32(multiply_global_factor(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    fast_dec_timer(&vars->taunt_timer);
    if (vars->taunt_timer != 0) {
        vars->sight_now = vars->sight + 20.0f;
    } else {
        vars->sight_now = vars->sight;
    }
    /* lock.moby is 0 when nothing is found, and becomes the hero below. What is found may not be
       too far from the home of the bot, nor much higher or lower than the bot. */
    if (FindNearestEligibleMoby(vars->sight_now, moby, &vars->lock, 0, 0,
                                ((LevelPath *)l05_paths[vars->target_path])->points,
                                ((LevelPath *)l05_paths[vars->target_path])->count) != LOCK_NONE) {
        if (vars->sight_now < vec_distance_xy(&vars->home, &vars->lock.pos) ||
            3.0f < absolute_float(moby->pos.z - vars->lock.pos.f[2])) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->prey_group >= 0) {
        /* The prey is not tested for sight or place, only for the 120 in there. */
        Moby *prey = find_nearest_extermibot_group_target(moby, vars->prey_group);
        if (prey != 0) {
            if (vars->lock.result == LOCK_NONE ||
                vec_distance_xy(&moby->pos, &prey->pos) < vec_distance_xy(&moby->pos, &vars->lock.moby->pos)) {
                vars->lock.moby = prey;
                vars->lock.result = LOCK_DECOY; /* not the hero */
            }
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
    vars->glow_angle = FastAddRots(vars->glow_angle, g_frame_time * DEG(540));
    moby->glow_color = FastTweenColor(l05_extermibot_glow_color_start, l05_extermibot_glow_color_end,
                                      (FastSin(vars->glow_angle) + 1.0f) * 0.5f);
    k = moby->state;
    if (k < BOT_GOES_HOME) {
        if (k >= BOT_CHASES && vars->lock.moby == g_hero.moby) {
            float yaw, pitch;
            FastVecSub(&from, &vars->lock.moby->pos, &moby->pos);
            yaw = FastSubRots(fast_atan2(from.f[0], from.f[1]), moby->rot.z);
            pitch = -fast_atan2(vector_length_xy(&from), from.f[2]);
            if (moby->flags & MOBY_MIRRORED) {
                yaw = -yaw;
            }
            if (DEG(90) < yaw) {
                yaw = DEG(90);
            } else if (yaw < -DEG(90)) {
                yaw = -DEG(90);
            }
            if (DEG(30) < pitch) {
                pitch = DEG(30);
            } else if (pitch < -DEG(30)) {
                pitch = -DEG(30);
            }
            vars->head.pitch = pitch;
            vars->head.yaw = yaw * 0.7f;
            vars->waist.yaw = yaw * 0.3f;
        }
    }
    /* 1 and 2 are the joints: head and waist */
    update_joint_animation(moby, &vars->head, 1, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f);
    update_joint_animation(moby, &vars->waist, 2, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f);
}

extern float SteerAngleWithVelocity_v(float *angle, float goal, float *velocity, float, float, float) __asm__(
    "func_L00_0025CE58"); /* KEPT: SteerAngleWithVelocity with its arguments in this order */
extern int test_extermibot_offset_path_clearance(Moby *moby, float *goal, float distance);
extern f32 push_point_from_path(s32 path, void *from, void *to, f32 distance);

/* Walks an Extermibot to a place by paths that do not cross its edge. While it is more than 5 away and there is room,
   it goes `side_angle` beside the straight way. It is slow in turns and close to the next point. When no way goes
   there, the target is lost.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/l05/gameplay/entities/002d1688.c, FUN_L05_00303b08. */
void move_extermibot_along_path(Moby *moby, s32 place, f32 side_angle) {
    ExtermibotVars *vars = (ExtermibotVars *)moby->pvars;
    Vec4f direction, step, goal;
    f32 yaw;
    f32 distance;

    /* The way is worked out every fourth frame; which one, goes by the number of the moby. */
    if ((((s32)moby >> 8) & 3) == (rilgar_frame_count & 3)) {
        if (follow_path(&vars->edge_path, 1, vars->walk_path, &moby->pos, place, &vars->goal, BOT_RADIUS) == 0) {
            vars->lock.result = LOCK_NONE;
        }
    }
    qcopy(&goal, &vars->goal);
    distance = vec_distance_xy(&moby->pos, &goal);
    if (distance > 5.0f && side_angle != 0.0f &&
        test_extermibot_offset_path_clearance(moby, (float *)&goal, BOT_RADIUS)) {
        yaw = FastAddRots(fast_atan2(goal.x - moby->pos.x, goal.y - moby->pos.y), side_angle);
        SteerAngleWithVelocity_v(&moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(720),
                                 g_frame_time_sq * DEG(720), g_frame_time * DEG(1440));
    } else {
        SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(goal.x - moby->pos.x, goal.y - moby->pos.y),
                                 &vars->turn_velocity, g_frame_time_sq * DEG(720), g_frame_time_sq * DEG(720),
                                 g_frame_time * DEG(1440));
    }
    if (FastDiffRots(moby->rot.z, fast_atan2(goal.x - moby->pos.x, goal.y - moby->pos.y)) < DEG(90) &&
        distance > 3.0f) {
        ApproachValue(&vars->walk.max_speed, g_frame_time * BOT_SPEED, g_frame_time_sq * 6.0f);
    } else {
        ApproachValue(&vars->walk.max_speed, g_frame_time, g_frame_time_sq * 6.0f);
    }
    direction.x = FastCos(moby->rot.z) * 2.0f;
    direction.y = FastSin(moby->rot.z) * 2.0f;
    direction.z = 0.0f;
    MobySteerToward(moby, &vars->walk, &direction, &step, 1.0f);
    if (vars->edge_timer == 0) {
        /* It returns how far the edge is. When that is more than 2, the next test waits 5 ticks. */
        if (push_point_from_path(vars->edge_path, &moby->pos, &moby->pos, BOT_RADIUS) > 2.0f) {
            vars->edge_timer = scale_ticks(5);
        }
    }
}

/* Is there room to go beside the straight way to a goal? 1 when no edge is on the way to a place as far away as the
   goal, one and a half times `side_angle` aside.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/l05/gameplay/entities/002d1688.c, FUN_L05_00303e50. */
int test_extermibot_offset_path_clearance(Moby *moby, float *goal, float distance) {
    float aside[4];
    float start[4];
    ExtermibotVars *vars = (ExtermibotVars *)moby->pvars;
    float yaw;
    yaw = fast_atan2(goal[0] - moby->pos.x, goal[1] - moby->pos.y);
    yaw = FastAddRots(yaw, vars->side_angle * 1.5f);
    aside[0] = FastCos(yaw) * fast_vec_dist(goal, &moby->pos);
    aside[1] = FastSin(yaw) * fast_vec_dist(goal, &moby->pos);
    *(int *)&aside[2] = 0;
    FastVecAdd(aside, aside, &moby->pos);
    /* It starts `distance` further to that side. */
    FastVecSub(start, aside, goal);
    vec_scale_to_length(start, start, distance);
    FastVecAdd(start, start, &moby->pos);
    return test_path_segment_strict_crossing(vars->edge_path, aside, start) == 0;
}

extern Moby *moby_pool_4f60_m __asm__("D_L05_00160098") MACRO_ADDR; /* moby_pool_4f60 as an array */

/* The nearest moby of a group that is a target, within 120; 0 when there is none. A burst amoeboid (AMOEBOID_AWAY)
   still counts: nothing here takes MOBY_IS_TARGET from it. */
/* FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
Moby *find_nearest_extermibot_group_target(Moby *self, int group) {
    short *list = rilgar_moby_groups[group];
    float nearest = 120.0f;
    Moby *found = 0;
    if (list == 0) {
        return 0;
    }
    {
        do {
            int i = *(unsigned short *)list & MOBY_LIST_INDEX;
            if (moby_pool_4f60_m[i].flags & MOBY_IS_TARGET) {
                if (moby_pool_4f60_m[i].state < 127) { /* not deleted or free */
                    float distance = fast_vec_dist(&moby_pool_4f60_m[i].pos, &self->pos);
                    if (distance < nearest) {
                        nearest = distance;
                        found = (Moby *)(moby_pool_4f60 + (i << 8));
                    }
                }
            }
        } while (*list++ >= 0);
    }
    return found;
}

/* Keeps a point `distance` away from a path, pushing it off each piece of it, and returns how far it was from the
   nearest piece (as an endless line). A piece whose two points have w 0 does not count.
 * Adapted from the matched func_L00_00262DF0, based on Lombyte's project (GPL-3.0):
 * src/overlays/shared/gameplay/state/00261968.c, FUN_L00_00261d78. */
f32 push_point_from_path(s32 path_index, void *input, void *output, f32 distance) {
    Vec4 *point = input;
    Vec4 *out = output;
    Vec4 difference;
    Vec4 scaled_difference;
    Vec4 working;
    Vec4 segment;
    Vec4 scaled_segment;
    Vec4 cross;
    Vec4 scaled_cross;
    LevelPath **path;
    s32 i;
    s32 found;
    f32 best = 512.0f;

    found = 0;
    qcopy_nc(&working, point);
    for (i = 0; i < ((LevelPath **)l05_paths)[path_index]->count - 1; i++) {
        path = &((LevelPath **)l05_paths)[path_index];
        if ((*path)->points[i].w == 0.0f && (*path)->points[i + 1].w == 0.0f) {
            continue;
        }
        FastVecSub(&difference, &working, &(*path)->points[i]);
        difference.i[2] = 0;
        FastVecSub(&segment, &(*path)->points[i + 1], &(*path)->points[i]);
        segment.i[2] = 0;
        vec_scale_to_length(&scaled_segment, &segment, 1.0f);
        FastVecCross(&cross, &difference, &scaled_segment);
        {
            f32 wall_distance = absolute_float(cross.f[2]);
            if (wall_distance < best) {
                best = wall_distance;
            }
            if (distance < wall_distance) {
                continue;
            }
        }
        {
            f32 segment_length = FastVecLength(&segment);
            f32 projection = FastVecDot(&difference, &scaled_segment);
            if (segment_length < projection || projection < 0.0f) {
                if (!(FastVecLength(&difference) < distance)) {
                    continue;
                }
                found = 1;
                vec_scale_to_length(&scaled_difference, &difference, distance);
                FastVecAdd(&working, &scaled_difference, &(*path)->points[i]);
                working.f[2] = point->f[2];
            } else {
                found = 1;
                vec_scale_to_length(&scaled_cross, &scaled_segment, projection);
                FastVecSub(&scaled_difference, &difference, &scaled_cross);
                vec_scale_to_length(&scaled_difference, &scaled_difference, distance);
                FastVecAdd(&scaled_difference, &scaled_difference, &scaled_cross);
                FastVecAdd(&working, &scaled_difference, &(*path)->points[i]);
                working.f[2] = point->f[2];
            }
        }
    }
    if (found) {
        qcopy(out, &working);
    }
    return best;
}
/* ---- Extermitank */

enum ExtermitankState {
    TANK_STARTS = 0,
    TANK_PATROLS = 1, /* along its path */
    TANK_SPRAYS = 2, /* and drives on */
    TANK_DESTROYED = 3 /* gone in the next frame */
};

/* MobyTargetInfo.unk_E of the tank: with 2 it goes away without an explosion. Nothing that sets that is known. */
#define TANK_IS_THERE 1
#define TANK_GOES_AWAY 2

#define TANK_RIGHT_TREAD_CLASS 872 /* sides measured in the models */
#define TANK_LEFT_TREAD_CLASS 873
#define TANK_BARREL_CLASS 1757 /* what flies off a destroyed tank (measured) */
#define TANK_HATCH_CLASS 1759
#define TANK_MAST_CLASS 1760
#define TANK_WHEEL_CLASS 1790
#define TANK_TREAD_PIECE_CLASS 1791

#define TANK_SPRAYS_KEPT 8

typedef struct ExtermitankVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    MobyWalk walk; /* 0x070 */
    PathWalk path; /* 0x0C0 state is 1 forwards, -1 backwards */
    f32 pad_0E0[4]; /* 0x0E0 0.02, 0.01 and 0.035 in every placed tank; not read here */
    Manip turret; /* 0x0F0 */
    Manip barrel; /* 0x130 */
    u8 pad_170[4];
    f32 sight; /* 0x174 how far it sees */
    s32 taunt_timer; /* 0x178 frames left after a Taunter called it */
    u8 pad_17C[4];
    s32 unk_180; /* 0x180 only written: a second */
    Moby *right_tread; /* 0x184 */
    Moby *left_tread; /* 0x188 */
    u8 pad_18C[4];
    s32 zone; /* 0x190 it only fires at a hero inside of this path, -1 none */
    f32 turret_yaw; /* 0x194 in the level, not from the tank */
    f32 barrel_pitch; /* 0x198 */
    u8 pad_19C[2];
    s16 removal_timer; /* 0x19E only written */
    Particle *sprays[TANK_SPRAYS_KEPT]; /* 0x1A0 the particles that can hurt */
} ExtermitankVars;

extern void handle_extermitank_hits_and_sync_children(Moby *moby);
extern void process_extermitank_particle_hits(Moby *moby);

extern float extermitank_move_speed SDATA(extermitank_move_speed);
extern short extermitank_look_range;
extern float extermitank_look_height SDATA(extermitank_look_height);
extern float extermitank_spray_size_start SDATA(extermitank_spray_size_start);
extern float extermitank_spray_size_end SDATA(extermitank_spray_size_end);
extern float extermitank_spray_speed SDATA(extermitank_spray_speed);
extern float extermitank_spray_speed_z SDATA(extermitank_spray_speed_z);
extern float extermitank_spray_end_spread_deg SDATA(extermitank_spray_end_spread_deg);
extern float extermitank_spray_end_speed SDATA(extermitank_spray_end_speed);
extern float extermitank_spray_end_speed_z SDATA(extermitank_spray_end_speed_z);
extern float extermitank_spray_in_ticks_min SDATA(extermitank_spray_in_ticks_min);
extern float extermitank_spray_mid_ticks_min SDATA(extermitank_spray_mid_ticks_min);
extern float extermitank_spray_out_ticks_min SDATA(extermitank_spray_out_ticks_min);
extern int extermitank_spray_color_start SDATA(extermitank_spray_color_start);
extern int extermitank_spray_color_end SDATA(extermitank_spray_color_end);
extern float extermitank_spray2_size_start SDATA(extermitank_spray2_size_start);
extern float extermitank_spray2_size_end SDATA(extermitank_spray2_size_end);
extern float extermitank_spray2_spread_deg SDATA(extermitank_spray2_spread_deg);
extern float extermitank_spray2_speed SDATA(extermitank_spray2_speed);
extern float extermitank_spray2_speed_z SDATA(extermitank_spray2_speed_z);
extern float extermitank_spray2_end_spread_deg SDATA(extermitank_spray2_end_spread_deg);
extern float extermitank_spray2_end_speed SDATA(extermitank_spray2_end_speed);
extern float extermitank_spray2_end_speed_z SDATA(extermitank_spray2_end_speed_z);
extern float extermitank_spray2_in_ticks_min SDATA(extermitank_spray2_in_ticks_min);
extern float extermitank_spray2_mid_ticks_min SDATA(extermitank_spray2_mid_ticks_min);
extern float extermitank_spray2_out_ticks_min SDATA(extermitank_spray2_out_ticks_min);
extern int extermitank_spray2_color_start SDATA(extermitank_spray2_color_start);
extern int extermitank_spray2_color_end SDATA(extermitank_spray2_color_end);


/* KEPT: PartType02Spawn with the times as long, for the stack slots. */
typedef Particle *(*SpawnThreePhase)(void *, void *, void *, int, int, long, long, long, int);
#define spawn_spray_particle ((SpawnThreePhase)PartType02Spawn)

/* An Extermitank drives along its path and turns its gun to the hero, and sprays while it sees him. */
void extermitank_update(Moby *moby) {
    ExtermitankVars *vars = (ExtermitankVars *)moby->pvars;
    float nozzle[4]; /* also: a place over the tank */
    float velocity[4];
    float end_velocity[4];
    float place[4];

    handle_extermitank_hits_and_sync_children(moby);
    process_extermitank_particle_hits(moby);
    if (vars->info.unk_E == TANK_GOES_AWAY) {
        if (vars->right_tread != 0) {
            DeleteMoby(vars->right_tread);
        }
        if (vars->left_tread != 0) {
            DeleteMoby(vars->left_tread);
        }
        DeleteMoby(moby);
        return;
    }
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, rilgar_camera_pos) < 27.0f) {
            set_ground_height_band(moby); /* a shadow only near the camera */
            moby->shadow_range = 21;
        }
    }
    switch (moby->state) {
        case TANK_STARTS: {
            Moby *tread;
            if (vars->right_tread == 0) {
                vars->right_tread = CreateMoby(TANK_RIGHT_TREAD_CLASS);
                vars->right_tread->update_dist = 64;
                vars->right_tread->draw_dist = 64;
                vars->right_tread->visible = 1;
                vars->right_tread->spawn_frame = g_hero.moby->spawn_frame; /* the light */
                vars->right_tread->flags = 0x4000; /* what this flag does is not known */
                tread = vars->right_tread;
                qcopy(&tread->pos, &moby->pos);
                tread->collision = 0;
                moby_build_matrix(vars->right_tread);
            }
            if (vars->left_tread == 0) {
                vars->left_tread = CreateMoby(TANK_LEFT_TREAD_CLASS);
                vars->left_tread->update_dist = 64;
                vars->left_tread->draw_dist = 64;
                vars->left_tread->visible = 1;
                vars->left_tread->spawn_frame = g_hero.moby->spawn_frame;
                vars->left_tread->flags = 0x4000;
                tread = vars->left_tread;
                qcopy(&tread->pos, &moby->pos);
                tread->collision = 0;
                moby_build_matrix(vars->left_tread);
            }
            AttachManipulator(moby, 0, &vars->turret);
            AttachManipulator(moby, 1, &vars->barrel);
            moby->flags |= MOBY_IS_TARGET;
            moby->spawn_frame = g_hero.moby->spawn_frame;
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 4.0f;
            vars->walk.radius = 909; /* 0.89 */
            vars->walk.turn_accel = 0.01f;
            vars->walk.turn_damping = 0.3f;
            vars->walk.turn_max = 0.1f;
            vars->path.path = l05_paths[vars->path.path_number];
            vars->path.point = 1;
            qcopy(&moby->pos, &vars->path.path->points[0]);
            moby->state = TANK_PATROLS;
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, 0);
            }
            vars->walk.max_speed = extermitank_move_speed * g_frame_time;
            clear_u64_value(&vars->info.velocity);
            vars->info.flags |= MOBY_INFO_HARD;
            vars->info.unk_E = TANK_IS_THERE;
            vars->info.wrench_sound = 0;
            vars->info.max_health = 6;
            vars->info.weight = 3;
            vars->info.health = 6.0f;
            vars->unk_180 = scale_ticks(60);
            vars->barrel_pitch = 0.0f;
            {
                /* KEPT: the short declaration is for $gp, so volatile has to be in the cast. */
                float look_range = *(volatile float *)&extermitank_look_range;
                /* FAKEMATCH: volatile: a nop stays in this delay slot (8/3672 bytes differ without it). */
                vars->turret_yaw = *(volatile float *)&moby->rot.z;
                vars->info.look_range = truncate_float_to_s32(look_range);
            }
            vars->info.look_height = truncate_float_to_s32(extermitank_look_height * 8.0f); /* in eighths */
            break;
        }
        case TANK_PATROLS: {
            PathWalk *walk = &vars->path;
            LevelPath *path = walk->path;
            int count = path->count;
            signed char way = walk->state;
            int last = 0;
            int next;
            Vec4 *hero_pos;
            if (way >= 0) {
                last = count - 1;
            }
            next = (vars->path.point + count + way) % count;
            ClassifyTargetInCone(moby, &vars->walk, &path->points[next], &vars->info.velocity);
            if (vec_distance_xy(&moby->pos, &walk->path->points[next]) < 1.0f) {
                if (next == last) {
                    /* At the end of a path that is not a ring it turns round. */
                    LevelPath *path = walk->path;
                    if (5.0f < fast_vec_dist(&path->points[path->count - 1], &path->points[0])) {
                        int back = -walk->state;
                        walk->state = back;
                    }
                }
                walk->point = next;
            }
            hero_pos = &g_hero.motion.pos;
            if (vec_distance_xy(&moby->pos, hero_pos) < vars->sight) {
                if (absolute_float(moby->pos.z - hero_pos->f[2]) < 4.0f) {
                    if (vars->zone == -1 || point_in_path_xy(hero_pos, ((LevelPath *)l05_paths[vars->zone])->points,
                                                             ((LevelPath *)l05_paths[vars->zone])->count) != 0) {
                        qcopy(nozzle, &moby->pos);
                        nozzle[2] = nozzle[2] + 3.0f;
                        if (coll_line(nozzle, &g_hero.motion.body_center, 2, moby, 0) == 0) {
                            if (moby->next_seq != 0) {
                                MobyBlendAnimation(moby, 0, 0, 3);
                            }
                            moby->state = TANK_SPRAYS;
                        }
                    }
                }
            }
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 16.0f) {
                Hero *hero = &g_hero;
                float yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
                step_angle_toward_target(&vars->turret_yaw, 0, yaw, g_frame_time * DEG(90));
                step_angle_toward_target(&vars->barrel_pitch, 0, DEG(5), g_frame_time * DEG(90));
            } else {
                step_angle_toward_target(&vars->turret_yaw, 0, moby->rot.z, g_frame_time * DEG(90));
                step_angle_toward_target(&vars->barrel_pitch, 0, 0.0f, g_frame_time * DEG(90));
            }
            /* 1 and 2: around y and z */
            build_axis_rotation_quaternion(&vars->barrel.quat, 1, vars->barrel_pitch);
            build_axis_rotation_quaternion(&vars->turret.quat, 2, FastSubRots(vars->turret_yaw, moby->rot.z));
            break;
        }
        case TANK_SPRAYS: {
            PathWalk *walk = &vars->path;
            LevelPath *path = walk->path;
            int count = path->count;
            signed char way = walk->state;
            int last = 0;
            int next;
            int i;
            int k;
            Vec4 *hero_pos;
            if (way >= 0) {
                last = count - 1;
            }
            next = (vars->path.point + count + way) % count;
            ClassifyTargetInCone(moby, &vars->walk, &path->points[next], &vars->info.velocity);
            if (vec_distance_xy(&moby->pos, &walk->path->points[next]) < 1.0f) {
                if (next == last) {
                    LevelPath *path = walk->path;
                    if (5.0f < fast_vec_dist(&path->points[path->count - 1], &path->points[0])) {
                        int back = -walk->state;
                        walk->state = back;
                    }
                }
                walk->point = next;
            }
            /* The spray, two particles a frame. w of the velocities is the size at the start and at the end. */
            velocity[3] = extermitank_spray_size_start;
            end_velocity[3] = extermitank_spray_size_end;
            moby_point_position(moby, 2, nozzle);
            for (i = 0; i < 2; i++) {
                int in_ticks, mid_ticks, out_ticks;
                float aside;
                Particle *part;
                qcopy(place, nozzle);
                place[0] += random_float_between(-0.065f, 0.065f);
                place[1] += random_float_between(-0.065f, 0.065f);
                place[2] += random_float_between(-0.065f, 0.065f);
                velocity[0] = FastCos(vars->turret_yaw) * (extermitank_spray_speed * g_frame_time);
                velocity[1] = FastSin(vars->turret_yaw) * (extermitank_spray_speed * g_frame_time);
                velocity[2] = 0.0f;
                velocity[2] = random_float_between(extermitank_spray_speed_z * g_frame_time * 0.9f,
                                                   extermitank_spray_speed_z * g_frame_time * 1.1f);
                aside = random_float_between(-extermitank_spray_end_spread_deg, extermitank_spray_end_spread_deg) *
                        DEG_TO_RAD;
                end_velocity[0] =
                    FastCos(FastAddRots(vars->turret_yaw, aside)) * (extermitank_spray_end_speed * g_frame_time);
                end_velocity[1] =
                    FastSin(FastAddRots(vars->turret_yaw, aside)) * (extermitank_spray_end_speed * g_frame_time);
                end_velocity[2] = 0.0f;
                end_velocity[2] = random_float_between(extermitank_spray_end_speed_z * g_frame_time * 0.9f,
                                                       extermitank_spray_end_speed_z * g_frame_time * 1.1f);
                in_ticks = truncate_float_to_s32(multiply_global_factor(random_float_between(
                    extermitank_spray_in_ticks_min, extermitank_spray_in_ticks_min + extermitank_spray_in_ticks_min)));
                mid_ticks = truncate_float_to_s32(multiply_global_factor(
                    random_float_between(extermitank_spray_mid_ticks_min, extermitank_spray_mid_ticks_min * 1.2f)));
                out_ticks = truncate_float_to_s32(multiply_global_factor(
                    random_float_between(extermitank_spray_out_ticks_min, extermitank_spray_out_ticks_min * 1.2f)));
                part = spawn_spray_particle(place, velocity, end_velocity, extermitank_spray_color_start,
                                            extermitank_spray_color_end, in_ticks, mid_ticks, out_ticks, -1);
                /* One of every eighth frame can hurt, if there is a place free for it. */
                if ((rilgar_frame_count & 7) == 0 && part != 0 && i == 0) {
                    int j;
                    for (j = 0; j < TANK_SPRAYS_KEPT; j++) {
                        if (vars->sprays[j] == 0) {
                            vars->sprays[j] = part;
                            break;
                        }
                    }
                }
            }
            /* The mist round it, two more. */
            velocity[3] = extermitank_spray2_size_start;
            end_velocity[3] = extermitank_spray2_size_end;
            for (k = 1; k >= 0; k--) {
                int in_ticks, mid_ticks, out_ticks;
                float aside;
                qcopy(place, nozzle);
                place[0] += random_float_between(-0.2f, 0.2f);
                place[1] += random_float_between(-0.2f, 0.2f);
                place[2] += random_float_between(-0.2f, 0.2f);
                aside =
                    random_float_between(-extermitank_spray2_spread_deg, extermitank_spray2_spread_deg) * DEG_TO_RAD;
                velocity[0] = FastCos(FastAddRots(vars->turret_yaw, aside)) * (extermitank_spray2_speed * g_frame_time);
                velocity[1] = FastSin(FastAddRots(vars->turret_yaw, aside)) * (extermitank_spray2_speed * g_frame_time);
                velocity[2] = 0.0f;
                velocity[2] = random_float_between(extermitank_spray2_speed_z * g_frame_time * 0.7f,
                                                   extermitank_spray2_speed_z * g_frame_time * 1.5f);
                aside = random_float_between(-extermitank_spray2_end_spread_deg, extermitank_spray2_end_spread_deg) *
                        DEG_TO_RAD;
                end_velocity[0] =
                    FastCos(FastAddRots(vars->turret_yaw, aside)) * (extermitank_spray2_end_speed * g_frame_time);
                end_velocity[1] =
                    FastSin(FastAddRots(vars->turret_yaw, aside)) * (extermitank_spray2_end_speed * g_frame_time);
                end_velocity[2] = 0.0f;
                end_velocity[2] = random_float_between(extermitank_spray2_end_speed_z * g_frame_time * 0.7f,
                                                       extermitank_spray2_end_speed_z * g_frame_time * 1.5f);
                in_ticks = truncate_float_to_s32(multiply_global_factor(
                    random_float_between(extermitank_spray2_in_ticks_min,
                                         extermitank_spray2_in_ticks_min + extermitank_spray2_in_ticks_min)));
                mid_ticks = truncate_float_to_s32(multiply_global_factor(
                    random_float_between(extermitank_spray2_mid_ticks_min, extermitank_spray2_mid_ticks_min * 1.2f)));
                out_ticks = truncate_float_to_s32(multiply_global_factor(
                    random_float_between(extermitank_spray2_out_ticks_min, extermitank_spray2_out_ticks_min * 1.2f)));
                spawn_spray_particle(place, velocity, end_velocity, extermitank_spray2_color_start,
                                     extermitank_spray2_color_end, in_ticks, mid_ticks, out_ticks, -1);
            }
            /* The same tests as in TANK_PATROLS, the other way round. */
            qcopy(place, &moby->pos);
            place[2] = place[2] + 3.0f;
            hero_pos = &g_hero.motion.pos;
            if (vars->sight < vec_distance_xy(&moby->pos, hero_pos) ||
                4.0f <= absolute_float(moby->pos.z - hero_pos->f[2]) ||
                (vars->zone != -1 && point_in_path_xy(hero_pos, ((LevelPath *)l05_paths[vars->zone])->points,
                                                      ((LevelPath *)l05_paths[vars->zone])->count) == 0) ||
                coll_line(place, &((Hero *)VIA_BASE(g_hero))->motion.body_center, 2, moby, 0) != 0) {
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, 3);
                }
                moby->state = TANK_PATROLS;
            }
            {
                Hero *hero = &g_hero;
                float yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
                step_angle_toward_target(&vars->turret_yaw, 0, yaw, g_frame_time * DEG(90));
                step_angle_toward_target(&vars->barrel_pitch, 0, DEG(5), g_frame_time * DEG(90));
            }
            build_axis_rotation_quaternion(&vars->barrel.quat, 1, vars->barrel_pitch);
            build_axis_rotation_quaternion(&vars->turret.quat, 2, FastSubRots(vars->turret_yaw, moby->rot.z));
            break;
        }
        case TANK_DESTROYED:
            if (vars->right_tread != 0) {
                DeleteMoby(vars->right_tread);
            }
            if (vars->left_tread != 0) {
                DeleteMoby(vars->left_tread);
            }
            DeleteMoby(moby);
            break;
    }
}

extern int extermitank_removal_ticks SDATA(extermitank_removal_ticks);
extern float extermitank_tread_speed_ref SDATA(extermitank_tread_speed_ref);
extern float extermitank_tread_turn_scale SDATA(extermitank_tread_turn_scale);

#define HIT_HURTS_TANK 0x210000 /* a mask */

/* What the tank does in any state: takes the hits on itself and on its treads, and carries the treads along, which
   roll as fast as it drives and turns.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/l05/gameplay/entities/002d1688.c, FUN_L05_00305178. */
void handle_extermitank_hits_and_sync_children(Moby *moby) {
    ExtermitankVars *vars = (ExtermitankVars *)moby->pvars;
    Moby *right;
    Moby *left;
    HitMessage *hit;
    HitMessage *right_hit;
    HitMessage *left_hit;
    Moby *source;
    int result;
    float damage = 0.0f;
    float place[4] __attribute__((aligned(16)));
    float turret_rot[4] __attribute__((aligned(16)));
    float speed;
    float yaw;
    Hero *hero;

    hit = MobyGetHitMessage(moby, HIT_HURTS_TANK, 0);
    right = vars->right_tread;
    right_hit = right ? MobyGetHitMessage(right, HIT_HURTS_TANK, 0) : 0;
    left = vars->left_tread;
    left_hit = left ? MobyGetHitMessage(left, HIT_HURTS_TANK, 0) : 0;
    hit = select_candidate_by_max_float_2c(hit, right_hit, left_hit, 0);
    if (hit != 0) {
        /* Not its own hits, and not the wrench or the hero. */
        if ((Moby *)hit->source == moby) {
            hit = 0;
        }
        /* BUG: after its own hit this reads the source of no hit, at address 0x20. Nothing here sends such a hit: the
           spray only has HIT_HURTS_HERO, and the explosions have no radius. */
        source = (Moby *)hit->source;
        if (source != 0 && (source->oclass == MOBY_CLASS_WRENCH || source->oclass == MOBY_CLASS_RATCHET)) {
            hit = 0;
        }
    }
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != TANK_DESTROYED) {
        vars->info.health -= damage;
        /* BUG: a hit that counts but has no damage destroys it. ComputeHitResponse makes such ones, when the same bomb
           or strong shot hits again within 30 ticks. */
        if (vars->info.health > 0.0f && damage > 0.0f) {
            Moby_PlaySound(2, 0, moby);
            vars->fade.color[0] = 200;
        } else {
            /* Three explosions: over its middle, before and behind it. */
            Moby_PlaySound(3, 0, moby);
            SetDeathBits(moby, 0, -1);
            qcopy(place, &moby->pos);
            place[2] += 3.0f;
            spawn_explosion(moby, &vars->info.velocity, place, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f,
                            1, 1, -1, 0);
            qcopy(place, &moby->pos);
            place[0] += 2.0f * FastCos(moby->rot.z);
            place[1] += 2.0f * FastSin(moby->rot.z);
            spawn_explosion(moby, &vars->info.velocity, place, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f,
                            1, 1, -1, 0);
            qcopy(place, &moby->pos);
            yaw = FastAddRots(moby->rot.z, DEG(180));
            place[0] += 2.0f * FastCos(yaw);
            yaw = FastAddRots(moby->rot.z, DEG(180));
            place[1] += 2.0f * FastSin(yaw);
            spawn_explosion(moby, &vars->info.velocity, place, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f,
                            1, 1, -1, 0);
            vars->removal_timer = scale_ticks(extermitank_removal_ticks);
            moby->state = TANK_DESTROYED;
            /* BUG (assumed): the turn of the turret, meant for its pieces; they get the turn of the tank. */
            clear_u64_value(turret_rot);
            turret_rot[2] = vars->turret_yaw;
            SpawnBreakFragment(moby, TANK_BARREL_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            SpawnBreakFragment(moby, TANK_HATCH_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            SpawnBreakFragment(moby, TANK_MAST_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            SpawnBreakFragment(moby, TANK_WHEEL_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            SpawnBreakFragment(moby, TANK_WHEEL_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            SpawnBreakFragment(moby, TANK_TREAD_PIECE_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            SpawnBreakFragment(moby, TANK_TREAD_PIECE_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            SpawnBreakFragment(moby, TANK_TREAD_PIECE_CLASS, &moby->pos, &moby->rot, 0, 0, 0.0f, rilgar_zero_vec,
                               rilgar_zero_vec, rilgar_zero_vec);
            return;
        }
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = 255; /* none */
    if (vars->right_tread != 0) {
        vars->right_tread->hit_slot = 255;
    }
    if (vars->left_tread != 0) {
        vars->left_tread->hit_slot = 255;
    }
    if (vars->info.taunter != 0 && vars->taunt_timer == 0) {
        vars->taunt_timer = scale_ticks(240);
        vars->info.taunter = 0;
        hero = &g_hero;
        yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
        if (FastDiffRots(moby->rot.z, yaw) > DEG(90)) {
            vars->path.state *= -1; /* it drives to the hero */
        }
    }
    /* BUG (assumed): the wrong way round. This is 0 while the timer runs, so a taunted tank sees less far. The
       Extermibots and the enemy amoeboids do it the other way. */
    if (fast_dec_timer(&vars->taunt_timer) != 0) {
        vars->sight = 20.0f;
    } else {
        vars->sight = 14.0f;
    }
    if (vars->right_tread != 0) {
        Moby *tread;
        float turn_scale;
        speed = FastVecLength(&vars->info.velocity);
        speed /= extermitank_tread_speed_ref * g_frame_time;
        turn_scale = extermitank_tread_turn_scale;
        vars->right_tread->anim_speed = speed;
        vars->right_tread->anim_speed += vars->walk.turn_velocity * turn_scale;
        tread = vars->right_tread;
        qcopy(&tread->rot, &moby->rot);
        qcopy(&tread->pos, &moby->pos);
    }
    if (vars->left_tread != 0) {
        Moby *tread;
        float turn_scale;
        speed = FastVecLength(&vars->info.velocity);
        speed /= extermitank_tread_speed_ref * g_frame_time;
        turn_scale = extermitank_tread_turn_scale;
        vars->left_tread->anim_speed = speed;
        vars->left_tread->anim_speed -= vars->walk.turn_velocity * turn_scale;
        tread = vars->left_tread;
        qcopy(&tread->rot, &moby->rot);
        qcopy(&tread->pos, &moby->pos);
    }
    StepColorFade(moby, &vars->fade);
}

/* KEPT: coll_sphere_mobys with its arguments in this order. */
extern int coll_sphere_mobys_v(void *, int, void *, void *, float) __asm__("func_L00_001F2BE8");

/* The particles of the spray that can hurt hit the hero where they touch him, unless he wears the O2 Mask. Others get
   the hit too, but it does nothing to those that only look for HIT_HURTS_ENEMIES. */
void process_extermitank_particle_hits(Moby *moby) {
    Particle **sprays = ((ExtermitankVars *)moby->pvars)->sprays;
    Hero *hero;
    HitInfo hit;
    int i;
    int j;
    for (i = 0; i < TANK_SPRAYS_KEPT; i++) {
        Particle *part = sprays[i];
        if (part != 0) {
            /* Gone, or it has begun to fade out. */
            if (part->unk_00 != PART_TYPE_THREE_PHASE || ((ThreePhaseData *)part->data)->mid_ticks == 0) {
                sprays[i] = 0;
            }
        }
    }
    hero = &g_hero;
    if (hero->items[2].item_id == ITEM_O2_MASK) { /* what he wears on his head (assumed) */
        return;
    }
    hit.has_push |= 1; /* BUG: nothing has set it before */
    hit.source = moby;
    hit.flags = HIT_HURTS_HERO;
    hit.damage = 1.0f;
    FastVecSub(&hit.push, &hero->motion.pos, &moby->pos);
    hit.push.f[2] = 0.0f;
    vec_set_length_xy(&hit.push, &hit.push, 1.5f);
    hit.push.f[2] = 1.0f;
    hit.push.f[3] = HIT_PUSH_MARK;
    hit.strength = 1;
    hit.source_class = moby->oclass;
    hit.kind = HIT_KIND_WRENCH;
    for (j = 0; j < TANK_SPRAYS_KEPT; j++) {
        if (sprays[j] != 0) {
            coll_sphere_mobys_v(&sprays[j]->pos, 0, moby, &hit, 0.75f);
        }
    }
}

/* ---- Hoverboard racers */

enum RacerState {
    RACER_STARTS = 0,
    RACER_WAITS = 1, /* hidden, until the hero is on the hoverboard */
    RACER_RACES = 2
};

/* Animations of a racer; 1 to 4 are tricks. */
enum RacerAnim { RACER_ANIM_RIDE = 0, RACER_ANIM_FIRST_TRICK = 1, RACER_ANIM_JUMP = 5 };
#define BOARD_ANIM_JUMP 6 /* of the hoverboard, for RACER_ANIM_JUMP; the other numbers are the same */
#define RACER_NO_TRICK -1

/* w of the points of the race paths. On the way round: the number of the branch that starts there. On a branch: */
#define RACE_POINT_JUMP 1.0f
#define RACE_POINT_LANDING 2.0f

#define RACER_GRAVITY 21.0f /* per second squared */

/* One of the four racers (MOBY_CLASS_SKID_MCMARX_717). */
typedef struct RacerVars {
    JointTurn body; /* 0x000 which joint each of the four turns: measured in the model */
    JointTurn waist; /* 0x080 */
    JointTurn chest; /* 0x100 */
    JointTurn head; /* 0x180 */
    Vec4A pos; /* 0x200 of the board, without its bobbing */
    Vec4A landing; /* 0x210 where the jump ends */
    s32 lap_path; /* 0x220 the way round, in l05_paths */
    s32 branch_path[4]; /* 0x224 other ways, with a jump */
    s32 start_path; /* 0x234 from its place in the start */
    f32 normal_speed; /* 0x238 per frame */
    f32 boost_speed; /* 0x23C */
    f32 speed; /* 0x240 now */
    LevelPath *path; /* 0x244 */
    f32 turn_velocity; /* 0x248 */
    f32 z_velocity; /* 0x24C */
    s32 number; /* 0x250 0 to 3, the last one is the fastest */
    s32 pad_254;
    s16 path_point; /* 0x258 */
    s16 boost_timer; /* 0x25A runs at the start and after a boost pad (boost_racer_at_rings_and_pads) */
    s32 pad_25C[2];
    s32 boost_wait; /* 0x264 until the next ring or pad counts */
    Moby *board; /* 0x268 */
    s32 jump_frames; /* 0x26C since the jump began, 0 on the ground */
    s16 pad_270;
    s16 trick; /* 0x272 the animation of the trick, RACER_NO_TRICK none */
    f32 bob_phase; /* 0x274 */
    s32 pad_278;
    s32 landing_point; /* 0x27C on the path */
} RacerVars;

/* The place of a point of the racer's path. The game had a way to put it aside, but by 0. */
void copy_racer_path_node(Moby *moby, int point, float *out) {
    LevelPath *path = ((RacerVars *)moby->pvars)->path;
    float next[4];
    float side;
    qcopy(out, &path->points[point]);
    qcopy(next, &path->points[(point + 1) % path->count]);
    side = FastAddRots(fast_atan2(next[0] - out[0], next[1] - out[1]), DEG(90));
    out[0] = out[0] + FastCos(side) * 0.0f;
    out[1] = out[1] + FastSin(side) * 0.0f;
}

/* Goes on to the next point of the path while the racer is within 2 of its point, or passed it within 4. From the way
   round it takes nearly every branch that starts at a point; at the end of a branch, and of the start, it goes back to
   the way round, 5 points further than the nearest one. */
void advance_racer_path_node(Moby *moby) {
    RacerVars *vars = (RacerVars *)moby->pvars;
    float target[4];
    float heading, distance;

    copy_racer_path_node(moby, vars->path_point, target);
    heading = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
    for (;;) {
        LevelPath *path;
        LevelPath *lap;

        copy_racer_path_node(moby, vars->path_point, target);
        distance = vec_distance_xy(target, &vars->pos);
        if ((FastDiffRots(heading, moby->rot.z) < DEG(90) || distance > 4.0f) && distance > 2.0f) {
            break;
        }
        path = vars->path;
        vars->path_point = (vars->path_point + 1) % path->count;
        lap = (LevelPath *)l05_paths[vars->lap_path];
        if (path != lap) {
            if (vars->path_point == path->count - 1) {
                vars->path = lap;
                vars->path_point = select_point_index_by_distance(&vars->pos, lap, 0.0f);
                vars->path_point = offset_path_index(vars->path, vars->path_point, 5, 1);
            }
        } else if (path->points[vars->path_point].w > 0.0f && random_integer_below(100) > 0) {
            int branch = truncate_float_to_s32(vars->path->points[vars->path_point].w) - 1;
            vars->path = l05_paths[vars->branch_path[branch]];
            vars->path_point = 0;
        }
        copy_racer_path_node(moby, vars->path_point, target);
        heading = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
    }
}

/* At the point of a branch where the jump begins it looks for the point where it ends. */
void start_racer_branch_jump(Moby *moby) {
    RacerVars *vars = (RacerVars *)moby->pvars;
    LevelPath *path = vars->path;
    int point;
    if (path != (LevelPath *)l05_paths[vars->lap_path]) {
        if (vars->z_velocity <= 0.0f) {
            point = vars->path_point;
            if (path->points[point].w == RACE_POINT_JUMP) {
                while (path->points[point].w != RACE_POINT_LANDING) {
                    point = offset_path_index(path, point, 1, 1);
                    path = vars->path;
                }
                vars->landing_point = point;
                qcopy(&vars->landing, &vars->path->points[point]);
                vars->jump_frames = 1;
            }
        }
    }
}

/* The animation of the hoverboard that goes with one of the racer. */
int map_racer_animation_to_child_index(int anim) {
    return anim == RACER_ANIM_JUMP ? BOARD_ANIM_JUMP : anim;
}

/* Starts an animation on the racer and on the hoverboard, there at the frame of the same time. */
void blend_racer_and_child_animations(Moby *moby, int anim, int frame, int blend_ticks) {
    RacerVars *vars;
    Moby *board;
    float ratio;
    float board_frame;
    float last;
    int board_anim;
    MobyBlendAnimation(moby, anim, frame, blend_ticks);
    vars = (RacerVars *)moby->pvars;
    board = vars->board;
    if (board != 0) {
        ratio = board->blend_rate / moby->blend_rate;
        board_anim = map_racer_animation_to_child_index(anim);
        board_frame = (float)frame * ratio;
        last = (float)vars->board->pclass->seqs[board_anim]->nframes;
        if (last < board_frame) {
            board_frame = last;
        } else if (board_frame < 0.0f) {
            board_frame = 0.0f;
        }
        MobyBlendAnimation(vars->board, board_anim, (int)board_frame, blend_ticks);
    }
}

/* The animations of a jump: it takes off, does a trick when the jump is long enough, and gets ready to land. Their
   speeds go by the frames that are left until it lands. */
void update_racer_jump_animations(Moby *moby) {
    RacerVars *vars;
    float roots[2];
    float frames_left;
    float anim_left;
    float frame;
    float fall;
    int r;
    Moby *board;

    vars = (RacerVars *)moby->pvars;
    if (vars->jump_frames != 0) {
        if (moby->next_seq != RACER_ANIM_JUMP) {
            if (vars->jump_frames <= scale_ticks(3)) {
                blend_racer_and_child_animations(moby, RACER_ANIM_JUMP, 1, scale_ticks(5));
                vars->trick = RACER_NO_TRICK;
            }
        }
        /* When does it fall to the height of the landing? 30 when there is no answer. */
        fall = g_frame_time_sq * RACER_GRAVITY * -0.5f;
        frames_left = 30.0f;
        r = solve_quadratic_equation(&roots[0], &roots[1], fall, vars->z_velocity - fall,
                                     vars->pos.z - vars->landing.z);
        if (r > 0) {
            if (0.0f < roots[0]) {
                frames_left = (float)truncate_float_to_s32(roots[0]);
            }
        }
        if (scale_ticks(7) < vars->jump_frames) {
            if (vars->jump_frames < scale_ticks(11)) {
                if (moby->next_seq == RACER_ANIM_JUMP) {
                    if ((float)scale_ticks(27) < frames_left) {
                        vars->trick = random_int_between(0, 3) + RACER_ANIM_FIRST_TRICK;
                        blend_racer_and_child_animations(moby, vars->trick, 1, scale_ticks(7));
                    }
                }
            }
        }
        if (vars->trick != RACER_NO_TRICK) {
            if (moby->seq == moby->next_seq) {
                frame = get_moby_anim_frame(moby);
                if (7.0f < frame && frame < 20.0f && frames_left != 0.0f) {
                    float speed = 30.0f / frames_left;
                    if (1.7f < speed) {
                        speed = 1.7f;
                    }
                    if (speed < 0.3f) {
                        speed = 0.3f;
                    }
                    moby->anim_speed = speed;
                }
            }
            if (vars->trick != RACER_NO_TRICK) {
                if (frames_left < (float)scale_ticks(9)) {
                    blend_racer_and_child_animations(moby, RACER_ANIM_JUMP, 3, scale_ticks(7));
                    vars->trick = RACER_NO_TRICK;
                } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                    blend_racer_and_child_animations(moby, RACER_ANIM_JUMP, 2, scale_ticks(7));
                    vars->trick = RACER_NO_TRICK;
                }
            }
        }
        if (moby->seq == moby->next_seq && moby->seq == RACER_ANIM_JUMP && frames_left != 0.0f) {
            /* It lands with frame 25; the animation has two of the game's frames for each of its own (assumed). */
            anim_left = 25.0f;
            anim_left = anim_left - get_moby_anim_frame(moby);
            moby->anim_speed = anim_left / (frames_left * 0.5f);
        }
    } else {
        moby->anim_speed = 1.0f;
        if (moby->anim_flags & MOBY_ANIM_LOOPED) {
            if (moby->next_seq != RACER_ANIM_RIDE) {
                blend_racer_and_child_animations(moby, RACER_ANIM_RIDE, 0, scale_ticks(8));
            }
        }
    }
    board = vars->board;
    if (board != 0) {
        board->anim_speed = moby->anim_speed;
    }
}

extern unsigned char special_items_base[];
extern int rilgar_hoverboard_races_finished MACRO_ADDR;
extern Moby *rilgar_nearby_mobys[]; /* what coll_sphere_mobys found */

/* The vars of a hoverboard as far as they are used here; all of them are in
   src/overlays/shared/trigger_switches_and_hoverboard.c. */
typedef struct HoverboardVars {
    u8 pad_00[80];
    s32 keep_place; /* 0x50 it does not go back to its stand */
} HoverboardVars;

#define BOARD_BOOSTS 1 /* Moby.command of the hoverboard: a bigger flame */

/* A racer on a hoverboard goes along its paths, slower or faster by its place behind or before the hero. It leans in
   the turns, and breaks the crates in its way. All four are Skid McMarx. */
void SkidMcMarxUpdate(Moby *moby) {
    float point[4];
    float step[4];
    float ahead[4];
    float push[4];
    RacerVars *vars = (RacerVars *)moby->pvars;

    if (moby->visible != 0 && fast_vec_dist(&moby->pos, rilgar_camera_pos) < 29.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 23;
    }
    switch (moby->state) {
        case RACER_STARTS: {
            LevelPath *p;

            moby->update_dist = 24;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            p = (LevelPath *)l05_paths[vars->start_path];
            vars->path = p;
            copy_racer_path_node(moby, 0, point);
            qcopy(&moby->pos, point);
            qcopy(&vars->pos, &moby->pos);
            moby->rot.x = 0.0f;
            moby->rot.y = 0.0f;
            moby->rot.z = fast_atan2(p->points[1].x - p->points[0].x, p->points[1].y - p->points[0].y);
            vars->normal_speed = g_frame_time * 17.0f + (float)vars->number * (g_frame_time * 1.55f);
            vars->boost_speed = g_frame_time * 24.0f + (float)vars->number * (g_frame_time * 1.55f);
            /* Easier for who has not won the Zoomerator: from the fifth finished race on 1% slower for each, down to
               77%. */
            if (VIA_BASE(gSpecialItems)[SPECIAL_ITEM_ZOOMERATOR] == 0) {
                float slower = (float)(rilgar_hoverboard_races_finished - 4);

                if (slower < 0.0f) {
                    slower = 0.0f;
                }
                slower = 1.0f - slower * 0.01f;
                if (slower < 0.77f) {
                    slower = 0.77f;
                }
                vars->normal_speed *= slower;
                vars->boost_speed *= slower;
            }
            vars->bob_phase = random_angle_radians();
            moby->state = RACER_WAITS;
            break;
        }
        case RACER_WAITS:
            if (hero_control_mode == HERO_MODE_HOVERBOARD) {
                moby->update_dist = 255;
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->path_point = 0;
                vars->boost_timer = scale_ticks(180);
                vars->z_velocity = 0.0f;
                vars->turn_velocity = 0.0f;
                vars->jump_frames = 0;
                vars->boost_wait = 0;
                vars->speed = 0.0f;
                if (vars->board == 0) {
                    Moby *board = spawn_racer_hoverboard(moby);

                    vars->board = board;
                    if (board != 0) {
                        ((HoverboardVars *)board->pvars)->keep_place = 1;
                    }
                }
                if (vars->number % 2 == 1) {
                    moby->flags |= MOBY_MIRRORED;
                    if (vars->board != 0) {
                        vars->board->flags |= MOBY_MIRRORED;
                    }
                }
                moby->state = RACER_RACES;
            }
            break;
        case RACER_RACES: {
            Hero *hero = &g_hero;

            if (hero->state.control_mode != HERO_MODE_HOVERBOARD) {
                moby->state = RACER_STARTS;
            } else {
                float ground;
                float height;
                float limit;
                float turn;
                int found;
                int j;

                advance_racer_path_node(moby);
                boost_racer_at_rings_and_pads(moby);
                start_racer_branch_jump(moby);
                if (vars->jump_frames != 0) {
                    vars->jump_frames++;
                    if (vars->jump_frames < scale_ticks(17)) {
                        float distance = 0.0f;
                        float frames;
                        float goal;
                        int i;
                        int next;

                        for (i = vars->path_point; i < vars->landing_point; i = next) {
                            next = offset_path_index(vars->path, i, 1, 1);
                            distance += vec_distance_xy(&vars->path->points[i], &vars->path->points[next]);
                        }
                        frames = distance / vars->speed;
                        goal = (vars->path->points[vars->landing_point].z - vars->path->points[vars->path_point].z) /
                                   frames +
                               g_frame_time_sq * RACER_GRAVITY * frames * 0.5f;
                        if (vars->z_velocity < 0.0f) {
                            vars->z_velocity = 0.0f;
                        }
                        ApproachValue(&vars->z_velocity, goal, g_frame_time_sq * 110.0f);
                    }
                }
                update_racer_jump_animations(moby);
                copy_racer_path_node(moby, vars->path_point, point);
                spring_angle(&moby->rot.z, fast_atan2(point[0] - moby->pos.x, point[1] - moby->pos.y),
                             &vars->turn_velocity, 0, g_frame_scale_sq * 0.035f, g_frame_scale_sq * 0.3f,
                             g_frame_time * DEG(400));
                if (vars->pos.z < point[2] - 5.0f) {
                    vars->pos.z = point[2];
                }
                step[0] = FastCos(moby->rot.z) * vars->speed;
                step[1] = FastSin(moby->rot.z) * vars->speed;
                step[2] = 0.0f;
                FastVecAdd(&vars->pos, &vars->pos, step);
                FastVecScale(ahead, step, 4.0f);
                FastVecAdd(ahead, ahead, &vars->pos);
                found = coll_sphere_mobys_v(ahead, 0, moby, 0, 1.0f);
                if (found != 0) {
                    FastVecScale(push, step, 7.0f);
                    for (j = 0; j < found; j++) {
                        if (is_crate_moby((int)rilgar_nearby_mobys[j]) != 0) {
                            PostHitMessage(rilgar_nearby_mobys[j], (int)moby,
                                           0x30000 /* HIT_FROM_HERO without 0x800000 */, &vars->pos, push, 1.0f);
                        }
                    }
                }
                ground = probe_ground_height(&vars->pos, 0, 0.5f);
                height = vars->pos.z - ground;
                if (height > 0.0f || vars->z_velocity > 0.0f) {
                    vars->z_velocity -= g_frame_time_sq * RACER_GRAVITY;
                } else if (absolute_float(height) < 0.5f) {
                    vars->z_velocity = 0.0f;
                    vars->pos.z = ground;
                    vars->jump_frames = 0;
                }
                vars->pos.z += vars->z_velocity;
                if (FastDecTimer(&vars->boost_timer) != 0) { /* no boost, or it is over */
                    float target = vars->normal_speed;
                    Hero *hero;

                    if (ground < vars->pos.z) {
                        target = g_frame_time * 19.0f;
                    }
                    hero = &g_hero;
                    if (hero->race_time_frames < scale_ticks(700)) {
                        target += g_frame_time * 3.0f;
                    }
                    /* 1 is the first place */
                    if (hero->race_rank[vars->number] < hero->race_position) {
                        target -= g_frame_time * 1.5f; /* before the hero */
                    } else {
                        target += g_frame_time;
                    }
                    if (target < vars->speed) {
                        ApproachValue(&vars->speed, target, g_frame_time_sq * 7.0f);
                    } else {
                        ApproachValue(&vars->speed, target, g_frame_time_sq * 15.0f);
                    }
                } else {
                    ApproachValue(&vars->speed, vars->boost_speed, g_frame_time_sq * 20.0f);
                }
                if (height < 0.2f && vars->z_velocity < 0.0f) {
                    vars->pos.z = ground;
                    vars->jump_frames = 0;
                }
                manipulator_set_scale(&vars->head, 3.0f);
                limit = g_frame_time * DEG(150);
                turn = vars->turn_velocity;
                if (limit < turn) {
                    turn = limit;
                } else {
                    limit = -limit;
                    if (turn < limit) {
                        turn = limit;
                    }
                }
                if (moby->flags & MOBY_MIRRORED) {
                    turn = -turn;
                }
                vars->head.yaw = turn * 30.0f;
                vars->body.yaw = turn * 20.0f;
                vars->chest.yaw = turn * 50.0f;
                vars->waist.pitch = turn * 40.0f;
                update_joint_animation(moby, &vars->head, 3, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f);
                update_joint_animation(moby, &vars->body, 0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f);
                update_joint_animation(moby, &vars->chest, 1, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f);
                update_joint_animation(moby, &vars->waist, 2, g_frame_scale_sq * 0.015f, g_frame_scale_sq * 0.3f);
                qcopy(&moby->pos, &vars->pos);
                moby->pos.z += 0.25f;
                vars->bob_phase = FastAddRots(vars->bob_phase, g_frame_time * 6.108652f /* 350 degrees */);
                moby->pos.z += FastSin(vars->bob_phase) * 0.08f;
                if (vars->board != 0) {
                    Moby *board;

                    vars->board->spawn_frame = moby->spawn_frame; /* the light */
                    board = vars->board;
                    qcopy(&board->pos, &moby->pos);
                    qcopy(&board->rot, &moby->rot);
                    if (vars->boost_timer != 0) {
                        board->command = BOARD_BOOSTS;
                    }
                }
            }
            break;
        }
    }
}

/* ---- Floating platform and box */

typedef struct FloatingPlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 what stands on it moves with it */
    f32 pitch_phase; /* 0x60 */
    u8 pad_64[8];
    f32 roll_phase; /* 0x6C */
    u8 pad_70[8];
    s32 sound_timer; /* 0x78 frames until its next sound */
} FloatingPlatformVars;

typedef struct BoxVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    Vec4A carrier_pos; /* 0x60 its place in the space of its carrier */
    Vec4A carrier_rot; /* 0x70 */
    s32 carrier; /* 0x80 number of the moby it stands on, -1 none */
} BoxVars;

extern float rilgar_floating_platform_pitch_rate SDATA(rilgar_floating_platform_pitch_rate);
extern float rilgar_floating_platform_roll_rate SDATA(rilgar_floating_platform_roll_rate);
extern float rilgar_floating_platform_pitch_amp SDATA(rilgar_floating_platform_pitch_amp);
extern float rilgar_floating_platform_roll_amp SDATA(rilgar_floating_platform_roll_amp);
extern int rilgar_floating_platform_sound_min SDATA(rilgar_floating_platform_sound_min);
extern int rilgar_floating_platform_sound_max SDATA(rilgar_floating_platform_sound_max);

#define RANDOM_SOUND_TIME                         \
    truncate_float_to_s32(multiply_global_factor( \
        random_float_between((float)rilgar_floating_platform_sound_min, (float)rilgar_floating_platform_sound_max)))

/* A floating platform rocks around two axes, from random angles so that no two do the same, with a sound now and
   then. */
void floating_platform_update(Moby *moby) {
    FloatingPlatformVars *vars = (FloatingPlatformVars *)moby->pvars;
    float old_pos[4];
    float old_rot[4];
    float step[4];
    Vec4 *pos;
    Vec4 *rot;
    float *rot_before;
    float pitch_phase;
    switch (moby->state) {
        case 0: /* starts */
            vars->sound_timer = RANDOM_SOUND_TIME;
            vars->pitch_phase = random_angle_radians();
            vars->roll_phase = random_angle_radians();
            moby->state = 1;
            break;
        case 1: /* floats */
            if (fast_dec_timer(&vars->sound_timer)) {
                Moby_PlaySound(0, 0, moby);
                vars->sound_timer = RANDOM_SOUND_TIME;
            }
            /* KEPT: the three pointers. */
            pos = (Vec4 *)&moby->pos;
            qcopy(old_pos, pos);
            rot_before = old_rot;
            rot = (Vec4 *)&moby->rot;
            qcopy(rot_before, rot);
            pitch_phase =
                FastAddRots(vars->pitch_phase, rilgar_floating_platform_pitch_rate * DEG_TO_RAD * g_frame_time);
            vars->pitch_phase = pitch_phase;
            vars->roll_phase =
                FastAddRots(vars->roll_phase, rilgar_floating_platform_roll_rate * DEG_TO_RAD * g_frame_time);
            moby->rot.y = rilgar_floating_platform_pitch_amp * DEG_TO_RAD * FastSin(vars->pitch_phase);
            moby->rot.x = rilgar_floating_platform_roll_amp * DEG_TO_RAD * FastSin(vars->roll_phase);
            FastVecSub(step, pos, old_pos);
            get_moby_ride_from_poses(&vars->ride, step, rot_before, rot);
            break;
    }
}

/* A box stays where it was put on its carrier, a floating platform, and rocks with it. What stands on the box rocks
   along too. */
void box_update(Moby *moby) {
    BoxVars *vars = (BoxVars *)moby->pvars;
    Vec4 *pos;
    Vec4 *rot;
    Vec4A old_pos;
    Vec4A old_rot;
    Vec4A step;
    switch (moby->state) {
        case 0: /* starts, and stays here without a carrier */
            vars->ride.flags = 1; /* its use is not known */
            if (vars->carrier >= 0) {
                pose_to_moby_space(moby, (Moby *)moby_pool_4f60 + vars->carrier, &moby->pos, &moby->rot,
                                   &vars->carrier_pos, &vars->carrier_rot);
                moby->state = 1;
            }
            break;
        case 1: /* rides */
            qcopy(&old_pos, &moby->pos);
            qcopy(&old_rot, &moby->rot);
            pose_from_moby_space(moby, (Moby *)moby_pool_4f60 + vars->carrier, &vars->carrier_pos, &vars->carrier_rot,
                                 &moby->pos, &moby->rot);
            FastVecSub(&step, &moby->pos, &old_pos);
            get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
            break;
    }
}

/* ---- Water */

/* Two kinds. The pools of the Hydrodisplacer go up and down between WATER_HIGH and WATER_LOW. The sewer waits with
   low water, and floods when the hero steps on the floor button. Only the tile that leads goes to FLOOD_RISES; the
   others stay in FLOOD_WAITS and get their height from synchronize_group_water_heights, until all are FLOOD_DONE. */
enum WaterState {
    WATER_STARTS = 0,
    WATER_HIGH = 1, /* or on its way there */
    WATER_LOW = 2,
    FLOOD_WAITS = 3,
    FLOOD_DONE = 7,
    FLOOD_RISES = 8 /* only the tile that leads */
};

/* Moby.command of the water. It tells the faucet where it is; hydrodisplacer_update sends it up or down. */
#define WATER_IS_LOW 1
#define WATER_IS_HIGH 2
#define WATER_RISES 4
#define WATER_SINKS 8

#define WATER_TILES 48
#define LAST_FLOOD_STAGE 5
#define FLOOD_TOP_Z 44.0f
#define MISSION_DONE 255 /* saved_mission_state */
#define MISSION_STATE(moby) ((VIA_BASE(saved_mission_state))[(moby)->mission + (g_current_level_index << 4)])

/* One tile of water (MOBY_CLASS_WATER_831). */
typedef struct WaterVars {
    f32 high_z; /* 0x00 for the flood: above this the tile is no more needed */
    f32 low_z; /* 0x04 for the flood: below this the tile is not drawn */
    s32 starts_high; /* 0x08 */
    s32 floods; /* 0x0C it is in the sewer */
    s32 button; /* 0x10 number of the floor button, -1 none. In the sewer the one tile with it leads the others. The one
                   tile elsewhere with it is high once the mission is done (measured) */
    s32 tile; /* 0x14 its number in l05_water_grids */
    s32 timer; /* 0x18 frames left of this stage of the flood */
    s32 unk_1C; /* 0x1C only written */
    f32 z_velocity; /* 0x20 */
    s32 moves; /* 0x24 the hero used the Hydrodisplacer on it */
} WaterVars;

/* What enum PoolLayout is about, for this level. */
typedef struct PoolSettings {
    f32 size[2]; /* 0x00 of a tile */
    f32 first[2]; /* 0x08 from the middle to the first point */
    f32 step[2]; /* 0x10 */
    f32 unk_18;
    u8 pad_1C[4];
    f32 wave_rate; /* 0x20 */
    u8 pad_24[4];
    s32 texture; /* 0x28 */
    s32 second_texture; /* 0x2C */
    f32 light[3]; /* 0x30 where the light goes */
    u8 second_alpha; /* 0x3C */
    u8 alpha; /* 0x3D */
} PoolSettings;

/* The light of the level, as far as it is read here. */
typedef struct WaterLight {
    u8 pad_00[16];
    f32 x, y; /* 0x10 */
} WaterLight;

extern int g_current_level_index MACRO_ADDR;
extern unsigned char help_stats_base[]; /* for VIA_BASE */
extern PoolTile l05_water_grids[];
extern WaterLight l05_water_light_heading_source;
extern PoolSettings rilgar_pool_layout;
extern int rilgar_water_patch_positions[][4];
extern unsigned short rilgar_water_tile_blocks[]; /* PoolTile.blocks of each tile when it is drawn */
/* How long each stage of the flood lasts, and how fast the water rises in it, per second. */
extern int rilgar_flood_stage_ticks[];
extern float rilgar_flood_stage_speeds[];
extern int rilgar_flood_stage_base_ticks[];
extern float rilgar_flood_stage_base_speeds[];
extern int rilgar_water_patch_count MACRO_ADDR;
extern void *rilgar_water_patches MACRO_ADDR;
extern void *rilgar_water_patch_position_table MACRO_ADDR;
extern unsigned char rilgar_zone_tint2_red[] MACRO_ADDR;
extern unsigned char rilgar_zone_tint2_green[] MACRO_ADDR;
extern unsigned char rilgar_zone_tint2_blue[] MACRO_ADDR;
extern int rilgar_water_ripple_params_0 MACRO_ADDR;
extern float rilgar_water_ripple_params_1 MACRO_ADDR;
extern float rilgar_water_ripple_params_2 MACRO_ADDR;
extern float rilgar_water_ripple_params_3 MACRO_ADDR;
/* A tile to give other blocks, for tests (assumed): it is -1, and nothing sets it. */
extern int rilgar_water_override_patch SDATA(rilgar_water_override_patch);
extern unsigned short rilgar_water_override_value SDATA(rilgar_water_override_value);
extern int rilgar_flood_slowdown_count SDATA(rilgar_flood_slowdown_count); /* how often the hero drowned in it */
extern int rilgar_flood_stage SDATA(rilgar_flood_stage);
extern float rilgar_flood_skip_height SDATA(rilgar_flood_skip_height);
extern float rilgar_flood_water_z SDATA(rilgar_flood_water_z);
extern int rilgar_flood_checkpoint_reached SDATA(rilgar_flood_checkpoint_reached);
extern float rilgar_water_gate_accel SDATA(rilgar_water_gate_accel);
extern float rilgar_water_gate_max_speed SDATA(rilgar_water_gate_max_speed);

extern void synchronize_group_water_heights(Moby *moby);

extern void DrawRipplePatches(void);

/* A small wave at a random place of the tile. KEPT: the order of the two random numbers. */
#define SPLASH_ON_TILE(amount)                                                       \
    {                                                                                \
        float x = l05_water_grids[vars->tile].x + random_float_between(-4.0f, 4.0f); \
        float y = random_float_between(-4.0f, 4.0f);                                 \
        PoolTile *tile = &l05_water_grids[vars->tile];                               \
        pool_splash(tile, 1, 1, x, tile->y + y, 1.0f, amount);                       \
    }

/* One tile of water. The first tile also sets up and draws all of them. The pools: see enum WaterState. The flood
   rises in six stages, each with its own time and speed. For a hero who drowned in it twice or more it is slower. */
void WaterSurfaceUpdate(Moby *moby) {
    WaterVars *vars = (WaterVars *)moby->pvars;

    if (game_mode == GAME_MODE_CUTSCENE) {
        return;
    }
    switch (moby->state) {
        case WATER_STARTS:
            if (vars->tile == 0) {
                int i;
                int j;
                float heading;

                rilgar_flood_water_z = moby->pos.z;
                rilgar_flood_stage = 0;
                rilgar_flood_checkpoint_reached = 0;
                pool_init_tiles(l05_water_grids, WATER_TILES);
                pool_set_scale(1.0f);
                rilgar_pool_layout.size[0] = 16.0f;
                rilgar_pool_layout.size[1] = 16.0f;
                rilgar_pool_layout.first[0] = -8.0f;
                rilgar_pool_layout.first[1] = -8.0f;
                rilgar_pool_layout.step[0] = 1.0f;
                rilgar_pool_layout.step[1] = 1.0f;
                rilgar_pool_layout.unk_18 = 0.9f;
                rilgar_pool_layout.wave_rate = 0.1f;
                /* 45 degrees down. 1 / sqrt(3): meant to be of length 1, but it is less (assumed). */
                heading = fast_atan2(l05_water_light_heading_source.x, l05_water_light_heading_source.y);
                rilgar_pool_layout.light[0] = FastCos(heading) * 0.57735002f;
                rilgar_pool_layout.light[1] = FastSin(heading) * 0.57735002f;
                rilgar_pool_layout.light[2] = -0.57735002f;
                rilgar_pool_layout.texture = 41;
                rilgar_pool_layout.second_texture = 42;
                rilgar_pool_layout.second_alpha = 28;
                rilgar_pool_layout.alpha = 64;
                rilgar_water_patches = l05_water_grids;
                rilgar_water_patch_position_table = rilgar_water_patch_positions;
                rilgar_water_patch_count = WATER_TILES;
                rilgar_zone_tint2_red[0] = 0;
                rilgar_zone_tint2_green[0] = 11;
                rilgar_zone_tint2_blue[0] = 62;
                rilgar_water_ripple_params_0 = 0;
                rilgar_water_ripple_params_1 = 20480.0f;
                rilgar_water_ripple_params_2 = 255.0f;
                rilgar_water_ripple_params_3 = 26.0f;
                for (i = 0; i < WATER_TILES; i++) {
                    pool_bind_tile(&l05_water_grids[i], rilgar_water_patch_positions[i]);
                    /* BUG: sets tile 0 each time, not tile i. Each tile's own moby sets it anyway, below. */
                    l05_water_grids[vars->tile].blocks = rilgar_water_tile_blocks[vars->tile];
                }
                for (j = 0; j < WATER_TILES; j++) {
                    record_grid_entry_neighbor_indices(j);
                }
            }
            moby->draw_dist = 0;
            moby->flags |= MOBY_HIDDEN;
            if (vars->floods != 0) {
                if (vars->button >= 0) {
                    moby->update_dist = 255; /* the one that leads must not stop */
                    if (rilgar_flood_slowdown_count >= 2) {
                        int k;
                        float slower = (float)(rilgar_flood_slowdown_count - 1) * 0.014285714f + 1.0f; /* 1 / 70 */
                        if (slower > 1.4f) {
                            slower = 1.4f;
                        }
                        for (k = 0; k <= LAST_FLOOD_STAGE; k++) {
                            rilgar_flood_stage_ticks[k] =
                                truncate_float_to_s32((float)rilgar_flood_stage_base_ticks[k] * slower);
                            rilgar_flood_stage_speeds[k] = rilgar_flood_stage_base_speeds[k] / slower;
                        }
                    }
                }
                if (MISSION_STATE(moby) == MISSION_DONE) {
                    moby->state = FLOOD_DONE;
                    moby->pos.z = FLOOD_TOP_Z;
                } else {
                    moby->state = FLOOD_WAITS;
                    vars->timer = scale_ticks(60);
                    if (moby->pos.z < vars->low_z) {
                        l05_water_grids[vars->tile].blocks = 0;
                    }
                }
            } else {
                if (vars->button < 0) {
                    float z = moby->pos.z;
                    vars->low_z = z;
                    vars->high_z = z + 4.5f;
                    if (vars->starts_high != 0) {
                        moby->state = WATER_HIGH;
                        moby->pos.z = vars->high_z;
                    } else {
                        moby->state = WATER_LOW;
                        moby->pos.z = vars->low_z;
                    }
                } else {
                    moby->state = WATER_LOW;
                    moby->pos.z = vars->low_z;
                }
            }
            if (vars->tile == 47) { /* why this one is without is not known */
                moby->collision = 0;
            }
            break;
        case WATER_LOW:
            if (moby->command & WATER_RISES) {
                vars->moves = 1;
                set_moby_list_state(moby->group, WATER_HIGH);
            } else if (vars->button >= 0) {
                if (MISSION_STATE(moby) == MISSION_DONE) {
                    moby->state = WATER_HIGH;
                    moby->pos.z = vars->high_z;
                }
            }
            if (vars->moves != 0) {
                ApproachWithVelocity(
                    &moby->pos.z, &vars->z_velocity, vars->low_z, rilgar_water_gate_accel * g_frame_time_sq,
                    rilgar_water_gate_accel * g_frame_time_sq, rilgar_water_gate_max_speed * g_frame_time);
                synchronize_group_water_heights(moby);
            }
            moby->command = WATER_IS_LOW;
            if (random_integer_below(200) == 0) {
                SPLASH_ON_TILE(-0.05f);
            }
            break;
        case WATER_HIGH:
            if (moby->command & WATER_SINKS) {
                vars->moves = 1;
                set_moby_list_state(moby->group, WATER_LOW);
            } else {
                moby->command = WATER_IS_HIGH;
            }
            if (vars->moves != 0) {
                ApproachWithVelocity(
                    &moby->pos.z, &vars->z_velocity, vars->high_z, rilgar_water_gate_accel * g_frame_time_sq,
                    rilgar_water_gate_accel * g_frame_time_sq, rilgar_water_gate_max_speed * g_frame_time);
                if (absolute_float(moby->pos.z - vars->high_z) > 0.1f) {
                    Hero *hero = (Hero *)VIA_BASE(g_hero);
                    if (hero->state.control_mode == HERO_MODE_SWIM ||
                        hero->state.control_mode == HERO_MODE_WATER_SURFACE) {
                        if (moby->pos.z > hero->water_surface_z) {
                            hero->water_surface_z = moby->pos.z;
                        }
                    }
                }
                synchronize_group_water_heights(moby);
            }
            if (random_integer_below(200) == 0) {
                SPLASH_ON_TILE(-0.05f);
            }
            break;
        case FLOOD_WAITS:
            if (vec_distance_xy(&moby->pos, &((Hero *)VIA_BASE(g_hero))->motion.pos) < 16.0f) {
                Hero *hero = (Hero *)VIA_BASE(g_hero);
                if (hero->motion.pos.f[2] < moby->pos.z) {
                    if (hero->state.control_mode == HERO_MODE_SWIM) {
                        if (hero->water_surface_z < moby->pos.z) {
                            hero->water_surface_z = moby->pos.z;
                        }
                    }
                }
            }
            if (vars->button >= 0) {
                if (vec_distance_xy(&moby->pos, &((Hero *)VIA_BASE(g_hero))->motion.pos) < 10.0f) {
                    Hero *hero = (Hero *)VIA_BASE(g_hero);
                    if (hero->ground_moby != 0 && hero->air_frames.s == 0 &&
                        hero->ground_moby->oclass == MOBY_CLASS_FLOOR_BUTTON) {
                        vars->unk_1C = 0;
                        moby->state = FLOOD_RISES;
                        rilgar_flood_stage = 0;
                        vars->timer = scale_ticks(rilgar_flood_stage_ticks[0]);
                    }
                }
            }
            if (random_integer_below(50) == 0) {
                SPLASH_ON_TILE(-0.01f);
            }
            break;
        case FLOOD_DONE:
            if (vars->button >= 0) {
                Hero *hero = (Hero *)VIA_BASE(g_hero);
                if (hero->state.current == HERO_STATE_DROWN && hero->state_timer == 2 /* once */) {
                    rilgar_flood_slowdown_count++;
                }
            } else if (vars->high_z < moby->pos.z) {
                l05_water_grids[vars->tile].blocks = 0;
                DeleteMoby(moby); /* the water has gone over it */
                return;
            }
            break;
        case FLOOD_RISES:
            if (fast_dec_timer(&vars->timer) != 0) {
                if (rilgar_flood_stage < LAST_FLOOD_STAGE) {
                    rilgar_flood_stage++;
                    vars->timer = scale_ticks(rilgar_flood_stage_ticks[rilgar_flood_stage]);
                }
            }
            moby->pos.z += rilgar_flood_stage_speeds[rilgar_flood_stage] * g_frame_time;
            synchronize_group_water_heights(moby);
            rilgar_flood_water_z = moby->pos.z;
            {
                Vec4 checkpoint; /* a place on his way */

                checkpoint.q = 0;
                checkpoint.f[0] = 211.0f;
                checkpoint.f[1] = 338.0f;
                checkpoint.f[2] = 25.0f;
                if (fast_vec_dist(checkpoint.f, &((Hero *)VIA_BASE(g_hero))->motion.pos) < 6.0f) {
                    if (rilgar_flood_checkpoint_reached == 0) {
                        rilgar_flood_checkpoint_reached = 1;
                        /* The last stage is the fastest. If that is to help him or to press him is not known. */
                        if (moby->pos.z > rilgar_flood_skip_height) {
                            rilgar_flood_stage = LAST_FLOOD_STAGE;
                        }
                    }
                }
            }
            if (vars->button >= 0) {
                Hero *hero = (Hero *)VIA_BASE(g_hero);
                if (hero->state.current == HERO_STATE_DROWN && hero->state_timer == 2 /* once */) {
                    rilgar_flood_slowdown_count++;
                }
            }
            if (moby->pos.z >= FLOOD_TOP_Z) {
                set_moby_list_state(moby->group, FLOOD_DONE);
            }
            break;
    }
    if (vars->tile >= 0) {
        PoolTile *tile = &l05_water_grids[vars->tile];
        float is_drawn;

        tile->z = moby->pos.z;
        is_drawn = 0.0f;
        if (check_scaled_vector_bsphere(moby, 48.0f) != -1 &&
            (moby->state < FLOOD_WAITS || moby->state > FLOOD_DONE ||
             (moby->pos.z > vars->low_z && moby->pos.z < vars->high_z))) {
            is_drawn = 1.0f;
        }
        if (is_drawn == 0.0f) {
            l05_water_grids[vars->tile].blocks = 0;
        } else {
            l05_water_grids[vars->tile].blocks = rilgar_water_tile_blocks[vars->tile];
        }
        if (vars->tile == 0) {
            pool_flush(l05_water_grids, WATER_TILES);
            AddDrawCallback(DrawRipplePatches, moby);
        }
        if (vars->tile == rilgar_water_override_patch) {
            l05_water_grids[vars->tile].blocks = rilgar_water_override_value;
            rilgar_water_tile_blocks[vars->tile] = rilgar_water_override_value;
        }
    }
}

/* Gives the tiles of the moby's group its height. Those of a pool keep how much higher or lower they are at rest. */
void synchronize_group_water_heights(Moby *moby) {
    WaterVars *vars = (WaterVars *)moby->pvars;
    short *list = rilgar_moby_groups[moby->group];
    Moby *mobys = (Moby *)moby_pool_4f60;
    do {
        int number = *list & MOBY_LIST_INDEX;
        Moby *other = (Moby *)(number * 256 + (int)mobys); /* KEPT: the address by hand. */
        if (other->oclass == MOBY_CLASS_WATER_831) {
            WaterVars *other_vars = (WaterVars *)other->pvars;
            PoolTile *tile;
            float z;
            if (vars->floods != 0 || other_vars->low_z == vars->low_z) {
                z = moby->pos.z;
            } else {
                z = other_vars->low_z + (moby->pos.z - vars->low_z);
            }
            other->pos.z = z;
            tile = &l05_water_grids[other_vars->tile];
            tile->z = mobys[number].pos.z;
        }
    } while (*list++ >= 0);
}

/* The draw callback of all the water. */
void DrawRipplePatches(void) {
    render_water_grids((char *)l05_water_grids, WATER_TILES);
}
