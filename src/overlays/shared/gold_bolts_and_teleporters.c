/*
 * Things of many levels (starts at func_L01_002F7700):
 *   paths that carry the hero over slippery ground (679), the explosive shot of Novalis (686) and its pieces of rock,
 *   the trigger of a camera scene (737), the plumber (774), the checkpoint (805), the limits of the Visibomb (832),
 *   the gold bolt (1134), the teleporter (1135), a light that changes (1504), the helper of the Sonic Summoner (1818)
 *   with its shots (1633), and the camera of type 3, on a path beside the way of the hero.
 * The level's code calls the update function of each moby once per frame; the camera's functions are in the table of
 * camera types.
 */
#include "common.h"
#include "callees.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/records.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/gold_bolts_and_teleporters.h"
#include "overlays/shared/hero_update_ground_material.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "data/level_01.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "structs/collision.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/draw_lists.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "game/system/memcard.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/l01_novalis/hero_idle_and_items.h"
#include "overlays/shared/moby_context_table.h"
#include "overlays/shared/visibomb_and_pyrocitor.h"
#include "overlays/shared/frame_counts.h"
#include "core/libc/printf_rand.h"
#include "structs/pad.h"
#include "enums/cheat.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/path.h"
#include "enums/game_mode.h"
#include "structs/cutscene.h"
#include "pvars/camera_trigger.h"
#include "pvars/novalis.h"
#include "pvars/spawn_point.h"
#include "structs/cuboid.h"
#include "structs/dialog.h"
#include "structs/joint_turn.h"
#include "structs/checkpoint.h"
#include "structs/manipulator.h"
#include "via_base.h"
#include "structs/gs_packet.h"
#include "structs/world_quad.h"
#include "structs/point_light.h"
#include "structs/camera.h"
#include "structs/level_rail.h"
#include "pvars/sand_mouse.h"
#include "structs/voice.h"
#include "structs/target_info.h"
#include "enums/ground_type.h"

/* ---- Shared data */

extern Hero g_hero;
extern int pad0_pressed;
extern unsigned char saved_mission_state[];
extern char voice_pool[];
extern struct Hero g_hero_r __asm__("D_0013F450");

/* ---- Path that carries the hero (679) */

typedef struct SlidePathVars {
    s32 paths[24]; /* 0x00 numbers of paths; -1 as the first: none */
    f32 speed; /* 0x60 per frame */
    f32 range; /* 0x64 it does nothing for a hero who is farther away than this */
    s32 measured; /* 0x68 the lengths of the pieces are in the paths */
    u8 pad6C[4];
    s32 count; /* 0x70 of paths */
} SlidePathVars;
extern LevelPath *novalis_paths_r[] __asm__("D_L01_001B0C30");
extern s32 g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern f32 frame_scale_gp SDATA(frame_scale);
extern f32 g_frame_scale_sq_r __asm__("D_0015EE64") MACRO_ADDR;
extern f32 g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern f32 frame_time_sq_gp SDATA(g_frame_time_sq);

extern void ApproachValue_r(float *, float, float) __asm__("func_00214D28");
extern s32 find_nearest_path_point(void *, void *, void *, s32 *, f32 *, s32, f32, f32, f32);
extern s32 sample_path_r(void *, void *, s32 *, f32 *, s32, f32) __asm__("func_L00_0025E860");
extern f32 Spring(f32 *value, f32 target, f32 *speed, f32 accel, f32 decel, f32 max);

/* Paths over slippery ground. While the hero slides (HERO_MODE_SLIDE) the nearest path takes them along: it gives them
   its speed in the direction of the path and pulls them to its middle. After its last point the hero slows down.
   On Novalis the speed depends on how much of the path is left: slow at its end.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002f6328.c, FUN_L01_002f6328. */
void slide_path_update(struct Moby *moby) {
    SlidePathVars *vars = (SlidePathVars *)moby->pvars;
    LevelPath *path;
    LevelPath *best_path;
    Vec4 best_place;
    Vec4 place; /* on the path; then a point 0.3 further along it */
    Vec4 dir;
    Vec4 pull;
    s32 piece;
    f32 along;
    s32 best_piece;
    f32 best_along;
    f32 drag;
    f32 best;
    f32 dist;
    f32 left;
    f32 rate;
    s32 i, j, k, n, at_end;

    if (vars == 0 || vars->paths[0] == -1 || vars->count == 0) {
        return;
    }
    if (vars->measured == 0) {
        vars->measured = 1;
        for (i = 0; i < vars->count; i++) {
            LevelPath *p = novalis_paths_r[vars->paths[i]];
            for (j = 0; j < p->count - 1; j++) {
                p->points[j].w = fast_vec_dist(&p->points[j], &p->points[j + 1]);
            }
            p->points[j].w = fast_vec_dist(&p->points[j], &p->points[0]);
        }
        moby->update_dist = 255;
    }
    if (g_hero_r.state.control_mode != HERO_MODE_SLIDE) {
        return;
    }
    best = 9999.0f;
    best_path = 0;
    for (k = 0; k < vars->count; k++) {
        path = novalis_paths_r[vars->paths[k]];
        find_nearest_path_point(path, &g_hero_r.motion.pos, &place, &piece, &along, 0, 999.0f, 5.0f, 0.0f);
        dist = vec_distance_xy(&g_hero_r.motion.pos, &place);
        if (dist < best) {
            best_path = path;
            qcopy(&best_place, &place);
            best = dist;
            best_piece = piece;
            best_along = along;
        }
    }
    if (best_path == 0) {
        return;
    }
    at_end = sample_path_r(best_path, &place, &best_piece, &best_along, 0, 0.3f);
    if (vars->range < best) {
        return;
    }
    if (g_current_level_index_r == LEVEL_NOVALIS) {
        left = 0.0f;
        for (n = best_piece; n < best_path->count - 1; n++) {
            left += best_path->points[n].w;
        }
        if (left < 8.0f) {
            vars->speed = g_frame_time_r * 3.0f;
        } else if (left < 15.0f) {
            vars->speed = g_frame_time_r * 4.0f;
        } else if (left < 30.0f) {
            vars->speed = g_frame_time_r * 5.0f;
        } else {
            vars->speed = g_frame_time_r * 9.0f;
        }
    }
    if (at_end == 0) {
        FastVecSub(&dir, &place, &best_place);
        g_hero_r.slide_pitch = fast_atan2(vector_length_xy(&dir), dir.f[2]);
        g_hero_r.slide_yaw = fast_atan2(dir.f[0], dir.f[1]);
        dir.i[2] = 0;
        /* Both ways are the same. */
        if (g_hero_r.slide_speed < vars->speed) {
            ApproachValue_r(&g_hero_r.slide_speed, vars->speed, frame_time_sq_gp * 6.0f);
        } else {
            ApproachValue_r(&g_hero_r.slide_speed, vars->speed, frame_time_sq_gp * 6.0f);
        }
        if (0.001f < FastVecLength(&dir)) {
            vec_scale_to_length(&g_hero_r.motion.platform_delta, &dir, g_hero_r.slide_speed);
        }
        FastVecSub(&pull, &best_place, &g_hero_r.motion.pos);
        rate = g_frame_time_r * 5.0f;
        pull.f[2] = 0.0f;
        drag = -vector_length_xy(&pull);
        Spring(&drag, 0.0f, &g_hero_r.slide_pull_speed, g_frame_scale_sq_r * 0.008f, g_frame_scale_sq_r * 0.3f, rate);
        {
            f32 len = FastVecLength(&pull);
            if (len < g_hero_r.slide_pull_speed) {
                g_hero_r.slide_pull_speed = len;
            }
            if (g_hero_r.slide_pull_speed < len) {
                vec_scale_to_length(&pull, &pull, g_hero_r.slide_pull_speed);
            }
        }
        FastVecAdd(&g_hero_r.motion.platform_delta, &g_hero_r.motion.platform_delta, &pull);
        g_hero_r.motion.platform_delta.f[3] = 0.0f;
        qcopy(&g_hero_r.motion.momentum, &g_hero_r.motion.platform_delta);
        if (g_hero_r.slide_timer < scale_ticks(30)) {
            g_hero_r.slide_timer = scale_ticks(30);
        }
    } else {
        FastVecScale(&g_hero_r.motion.momentum, &g_hero_r.motion.momentum, frame_scale_gp * -0.0099999905f + 1.0f);
        qcopy(&g_hero_r.motion.platform_delta, &g_hero_r.motion.momentum);
        g_hero_r.motion.platform_delta.i[3] = 0;
    }
}

/* ---- Explosive shot (686) */

#define FIRE_COLORS 6
typedef struct FireColors {
    int c[FIRE_COLORS];
} FireColors;

/* What the shot reads of an emitter of falling rocks (MOBY_CLASS_DEBRIS_EMITTER). */
typedef struct EmitterStart {
    int timer; /* 0x00 frames it lets rocks fall */
    short rest_timer; /* 0x04 it cannot start before this ends */
    int cuboid; /* 0x08 the hero and the camera must be in it */
} EmitterStart;

extern int novalis_letterbox_enabled MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float novalis_cpu_frame_load MACRO_ADDR;
extern Moby *novalis_mobys MACRO_ADDR;
extern Moby *novalis_coll_hit_moby;
extern FireColors l01_explosive_projectile_initial_color_palette;
extern FireColors l01_explosive_projectile_secondary_color_palette;

extern int random_int_between(int, int);

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

enum ExplosiveShotState { EXPLOSIVE_SHOT_FLIES = 0, EXPLOSIVE_SHOT_IS_THERE = 1 };

/* The shot flies to its target with a trail of fire and smoke, and explodes there. The explosion only hits things in a
   scene (novalis_letterbox_enabled): then it breaks a piece of the bridge. Outside of scenes it is just light and
   smoke, and it starts the emitters of falling rocks near the hero. In a scene it makes fewer and smaller particles. */
void explosive_projectile_update(Moby *moby) {
    Vec4 old_pos; /* not used */
    Vec4 a;
    ExplosiveShotVars *vars;
    int div; /* makes the particles of a scene smaller and shorter */
    int i;
    int j;
    int m;
    int q;
    int r;
    int k;
    int n;
    float len;
    float size;
    float camera_distance;
    float dist;
    float near;
    div = 2;
    if (novalis_letterbox_enabled != 0) {
        div = 4;
    }
    vars = (ExplosiveShotVars *)moby->pvars;
    qcopy(&old_pos, &moby->pos);
    FastVecAdd(&moby->pos, &moby->pos, vars);
    len = FastVecLength(vars);
    for (i = 0; novalis_letterbox_enabled != 0 ? i < 2 : i < 4; i++) {
        Vec4A b = {random_float_between(-1.0f, 1.0f), random_float_between(-1.0f, 1.0f),
                   random_float_between(-1.0f, 1.0f)};
        {
            vec_scale_to_length(&b, &b, random_float_between(0.5f, 1.0f) * g_frame_time);
            vec_scale_to_length(&a, vars, -random_float_between(g_frame_time * 0.1f, g_frame_time));
            FastVecAdd(&b, &b, &a);
            vec_scale_to_length(&a, vars, random_float_between(0.0f, 1.0f) * len);
            FastVecAdd(&a, &a, &moby->pos);
            spawn_growing_spark_particle(&a, &b, 0x6F00AFFF, 255, scale_ticks(random_int_between(30, 45)) / div, 80,
                                         random_int_between(80, 140) / div, 1);
            vec_scale_to_length(&a, vars, random_float_between(0.0f, 1.0f) * len);
            FastVecAdd(&a, &a, &moby->pos);
            spawn_growing_spark_particle(&a, &b, 0x1FFFFFFF, 0x4F4F4F, scale_ticks(random_int_between(60, 120)) / div,
                                         80, random_int_between(200, 300) / div, 0);
        }
    }
    if (moby->pos.x < 0.0f || moby->pos.y < 0.0f || moby->pos.z < 0.0f) {
        DeleteMoby(moby);
        return;
    }
    if (fast_vec_dist(&vars->target, &moby->pos) < vars->speed) {
        qcopy(&moby->pos, &vars->target);
        moby->state = EXPLOSIVE_SHOT_IS_THERE;
    }
    if (moby->state != EXPLOSIVE_SHOT_FLIES) {
        size = 8.0f;
        camera_distance = fast_vec_dist(novalis_camera_pos, &moby->pos);
        if (novalis_letterbox_enabled != 0) {
            size = 4.0f;
        }
        FastVecScale(vars, vars, -0.55f);
        if (novalis_letterbox_enabled != 0) {
            HitInfo hit;
            {
                hit.source = moby;
                hit.flags = HIT_FROM_BLAST | HIT_HURTS_HERO;
                hit.damage = 0.0f;
                clear_vector(&hit);
                hit.has_push = 0;
                coll_sphere_mobys(1.0f, &moby->pos, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, (void *)g_hero.moby, &hit);
                if (novalis_coll_hit_moby != 0 && novalis_coll_hit_moby->oclass >= MOBY_CLASS_BRIDGE_PIECE_1 &&
                    novalis_coll_hit_moby->oclass < MOBY_CLASS_BRIDGE_PIECE_3 + 1) {
                    Moby_PlaySound(2, 0, (int)moby);
                } else {
                    Moby_PlaySound(1, 0, (int)moby);
                }
            }
        }
        dist = fast_vec_dist(&moby->pos, novalis_camera_pos);
        k = 5;
        if (novalis_letterbox_enabled != 0) {
            k = 2;
        }
        if (dist < IntToFloat(k) * 2.0f) {
            n = truncate_float_to_s32_r(dist) / 2;
        } else {
            n = k;
        }
        near = 0.0f;
        if (dist < 7.0f) {
            near = 7.0f - dist;
        }
        for (j = 0; j < n; j++) {
            float spd = random_float_between(8.0f, 10.0f) * g_frame_time - near * g_frame_time;
            FireColors c1 = l01_explosive_projectile_initial_color_palette;
            FireColors c2 = l01_explosive_projectile_secondary_color_palette;
            spd = spd * size;
            spawn_fire_particle(&moby->pos, vars, c1.c[random_integer_below(FIRE_COLORS)],
                                c2.c[random_integer_below(FIRE_COLORS)], size * 400000.0f,
                                random_int_between(scale_ticks(30), scale_ticks(40)) / div,
                                random_int_between(scale_ticks(60), scale_ticks(90)) / div, 0, 8, spd);
            spawn_fire_particle(&moby->pos, vars, 0x7FFFFFFF, 0xFFFFFF, size * 400000.0f,
                                random_int_between(scale_ticks(10), scale_ticks(20)) / div,
                                random_int_between(scale_ticks(30), scale_ticks(40)) / div, 0, 8, spd * 0.5f);
        }
        for (m = 0; m < 5; m++) {
            FireColors c1 = l01_explosive_projectile_initial_color_palette;
            FireColors c2 = l01_explosive_projectile_secondary_color_palette;
            Vec4A vel = {random_float_between(-1.0f, 1.0f), random_float_between(-1.0f, 1.0f),
                         random_float_between(-1.0f, 1.0f)};
            {
                vec_scale_to_length(&vel, &vel, size * (random_float_between(0.0f, 3.0f) * g_frame_time));
                spawn_smoke_particle(&moby->pos, &vel, c1.c[random_integer_below(FIRE_COLORS)],
                                     c2.c[random_integer_below(FIRE_COLORS)],
                                     random_int_between(scale_ticks(15), scale_ticks(20)) / div, 200000.0f);
            }
        }
        if (novalis_cpu_frame_load < 0.95f && dist > 9.0f) {
            spawn_glow_particle(moby, &moby->pos, vars, size * 4.0f, scale_ticks(15), 127, 127, 127, 32);
            spawn_glow_particle(moby, &moby->pos, vars, size * 4.0f, scale_ticks(24), 127, 127, 127, 32);
        }
        spawn_glow_particle(moby, &moby->pos, vars, size * 4.0f, scale_ticks(20), 127, 127, 0, 48);
        spawn_glow_particle(moby, &moby->pos, vars, size * 2.0f, scale_ticks(19), 255, 255, 255, 32);
        if (camera_distance > 100.0f) {
            if (novalis_cpu_frame_load < 0.95f && dist > 9.0f) {
                spawn_glow_particle(moby, &moby->pos, vars, 30.0f, scale_ticks(15), 127, 127, 127, 32);
                spawn_glow_particle(moby, &moby->pos, vars, 30.0f, scale_ticks(24), 127, 127, 127, 32);
            }
            spawn_glow_particle(moby, &moby->pos, vars, 30.0f, scale_ticks(20), 127, 127, 0, 48);
            spawn_glow_particle(moby, &moby->pos, vars, 15.0f, scale_ticks(19), 255, 255, 255, 32);
        }
        for (q = 0; novalis_letterbox_enabled != 0 ? q < 10 : q < 40; q++) {
            Vec4A b = {random_float_between(-1.0f, 1.0f), random_float_between(-1.0f, 1.0f),
                       random_float_between(-1.0f, 1.0f)};
            float sp = random_float_between(10.0f, 40.0f) * g_frame_time;
            float sz;
            vec_scale_to_length(&b, &b, novalis_letterbox_enabled != 0 ? sp * 0.2f : sp);
            sz = 105000.0f;
            FastVecAdd(&b, &b, vars);
            if (novalis_letterbox_enabled != 0) {
                sz = 21000.0f;
            }
            spawn_falling_spark_particle(&moby->pos, &b, 0x4F007FFF, 0x1F00007F, sz,
                                         random_int_between(scale_ticks(90), scale_ticks(150)) / div, 1, -1, -1);
        }
        /* A size that nothing uses. */
        size = (200.0f - camera_distance) / 200.0f;
        if (vars->near_hero == 0) {
            if (size < 0.1f) {
                size = 0.1f;
            }
            /* Never used again: the compiler drops this second test, but only after it has kept the first one. */
            if (size > 1.0f) {
                size = 1.0f;
            }
        }
        for (r = 0; r < 4; r++) {
            if (novalis_letterbox_enabled == 0 && vars->emitters[r] != -1) {
                if (novalis_mobys[vars->emitters[r]].oclass == MOBY_CLASS_DEBRIS_EMITTER) {
                    EmitterStart *e = (EmitterStart *)novalis_mobys[vars->emitters[r]].pvars;
                    if (e->rest_timer == 0 && e->timer == 0 && is_point_in_cuboid(&g_hero.motion.pos, e->cuboid) != 0 &&
                        is_point_in_cuboid(novalis_camera_pos, e->cuboid) != 0) {
                        e->timer = scale_ticks(random_int_between(60, 180));
                    }
                }
            }
        }
        DeleteMoby(moby);
    }
}

/* ---- Pieces of rock (200, 201, 205 to 207, 210, 696 to 698, 1806, 1807) */

typedef struct DebrisVars {
    Vec4f vel; /* 0x00 per frame */
    s32 life; /* 0x10 frames left */
    f32 scale; /* 0x14 also the size of the ball that hits the ground */
    f32 spin; /* 0x18 per frame */
    s32 ghost_timer; /* 0x1C while this runs it goes through everything */
    s32 fades; /* 0x20 1: it fades away; 0: it turns to dust when it lies still or its time is over */
    f32 gravity; /* 0x24 */
    s32 full_life; /* 0x28 */
} DebrisVars;
extern f32 g_frame_time_sq_r __asm__("D_0015EE70") MACRO_ADDR;
extern struct Moby *CreateMoby_r(s32) __asm__("func_0020D348");
extern void copy_hero_light(struct Moby *);

extern s32 truncate_float_to_s32_r2(f32) __asm__("func_001FA898");
extern void moby_build_matrix_r(struct Moby *) __asm__("func_L00_00251E30");

/* Makes a piece of rock, or 0 when there is no room for a moby. `spin` is how fast it turns (1 for 90 to 360 degrees
   per second, to a random side), `ghost_seconds` how long it touches nothing.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002f6328.c, FUN_L01_002f8530. */
struct Moby *spawn_debris_moby(Vec4f *pos, Vec4f *vel, s32 oclass, s32 life, s32 fades, f32 scale, f32 gravity,
                               f32 spin, f32 ghost_seconds) {
    VecQuad start;
    VecQuad start_vel;
    VecQuad *start_ptr = &start;
    VecQuad *start_vel_ptr = &start_vel;
    struct Moby *m;
    DebrisVars *vars;
    f32 r;
    f32 s;
    start = *(VecQuad *)pos;
    start_vel = *(VecQuad *)vel;
    m = CreateMoby_r(oclass);
    if (m != 0) {
        vars = (DebrisVars *)m->pvars;
        copy_hero_light(m);
        m->scale *= scale;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->rot.x = random_float_between(-DEG(180), DEG(180));
        m->rot.y = random_float_between(-DEG(180), DEG(180));
        m->rot.z = random_float_between(-DEG(180), DEG(180));
        qcopy(&m->pos, start_ptr);
        qcopy(&vars->vel, start_vel_ptr);
        r = random_float_between(g_frame_time_r * DEG(90), g_frame_time_r * DEG(360));
        if (rand() & 1) {
            s = -r * spin;
        } else {
            s = r * spin;
        }
        vars->life = life;
        vars->full_life = life;
        vars->scale = scale;
        vars->spin = s;
        vars->ghost_timer = truncate_float_to_s32_r2(scale_frames(ghost_seconds * 60.0f));
        vars->fades = fades;
        vars->gravity = gravity * 9.8f * g_frame_time_sq_r;
        moby_build_matrix_r(m);
    }
    return m;
}
extern f32 g_frame_time MACRO_ADDR;

extern CollisionHit novalis_coll_hit;

extern s32 random_int_between(s32, s32);

/* A piece of rock falls and spins. When it hits something it jumps off slowly, to a random side, with a new spin. It
   ends as 40 bits of dust, or fades away (DebrisVars.fades).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002f6328.c, FUN_L01_002f8718. */
void debris_piece_update(struct Moby *m) {
    DebrisVars *vars = (DebrisVars *)m->pvars;
    Vec4 old_pos;
    Vec4 v;
    Vec4 p;
    Vec4 t;
    f32 ang;
    f32 spin;
    s32 i;

    qcopy(&old_pos, &m->pos);
    vars->vel.z -= vars->gravity;
    FastVecAdd(&m->pos, &m->pos, &vars->vel);
    m->rot.z = FastAddRots(m->rot.z, vars->spin);
    if (m->pos.x < 2.0f || 1021.0f < m->pos.x || m->pos.y < 2.0f || 1021.0f < m->pos.y || m->pos.z < 2.0f ||
        1021.0f < m->pos.z) {
        DeleteMoby(m);
        return;
    }
    if (fast_dec_timer(&vars->ghost_timer)) {
        if (coll_line(&old_pos, &m->pos, 0, m, 0) != 0 || coll_sphere(vars->scale, &m->pos, 0, m) != 0) {
            ang = fast_atan2(vars->vel.x, vars->vel.y);
            v.f[0] = FastCos(FastAddRots(ang, random_float_between(-DEG(180), DEG(180)))) *
                     random_float_between(0.0f, vars->vel.z * 0.35f);
            v.f[1] = FastSin(FastAddRots(ang, random_float_between(-DEG(180), DEG(180)))) *
                     random_float_between(0.0f, vars->vel.z * 0.35f);
            v.f[2] = 0.0f;
            m->rot.x = random_float_between(-DEG(180), DEG(180));
            m->rot.y = random_float_between(-DEG(180), DEG(180));
            m->rot.z = random_float_between(-DEG(180), DEG(180));
            reflect_vector(&vars->vel, &vars->vel, &novalis_coll_hit.normal.f[0]);
            FastVecScale(&vars->vel, &vars->vel, random_float_between(0.07f, 0.13f));
            FastVecAdd(&vars->vel, &vars->vel, &v);
            vec_scale_to_length(&novalis_coll_hit.normal.f[0], &novalis_coll_hit.normal.f[0], 0.1f);
            FastVecAdd(&m->pos, &novalis_coll_hit.normal.f[0], &novalis_coll_hit.point);
            spin = random_float_between(g_frame_time * DEG(90), g_frame_time * DEG(360));
            if (0.0f < vars->spin) {
                spin = -spin;
            }
            vars->spin = spin;
        }
    }
    if (vars->fades == 0) {
        if (fast_dec_timer(&vars->life) == 0) {
            if (!(FastVecLength(&vars->vel) < g_frame_time * 0.5f)) {
                return;
            }
            if (vars->ghost_timer != 0) {
                return;
            }
        }
        for (i = 0; i < 40; i++) {
            p.q = 0;
            p.f[0] = random_float_between(-1.0f, 1.0f);
            p.f[1] = random_float_between(-1.0f, 1.0f);
            p.f[2] = random_float_between(-1.0f, 1.0f);
            t.q = 0;
            v.q = p.q;
            t.f[0] = random_float_between(-1.0f, 1.0f);
            t.f[1] = random_float_between(-1.0f, 1.0f);
            t.f[2] = random_float_between(-1.0f, 1.0f);
            p.q = t.q;
            vec_scale_to_length(&p, &p, random_float_between(0.0f, 0.5f));
            FastVecAdd(&p, &p, &m->pos);
            vec_scale_to_length(&v, &v, random_float_between(0.0f, 0.5f) * g_frame_time);
            FastVecAdd(&v, &v, &vars->vel);
            spawn_growing_particle(&p, &v, 0x1F0C1820, 0x81020, random_float_between(70000.0f, 140000.0f),
                                   scale_ticks(random_int_between(20, 60)));
        }
        DeleteMoby(m);
    } else if (fast_dec_timer(&vars->life) != 0) {
        DeleteMoby(m);
    } else {
        m->alpha = vars->life * 127 / vars->full_life;
    }
}

/* ---- Big heads in scenes (CHEAT_BIG_HEAD_NPCS) */

extern int novalis_game_mode MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState novalis_cutscene_state;
extern Manip novalis_big_head_manipulator;
#define big_head novalis_big_head_manipulator

/* In a scene, gives Qwark a big head. */
void attach_cutscene_fixed_scale_manipulator(void) {
    if (novalis_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        int i;
        for (i = 0; i < novalis_cutscene_state.moby_count; i++) {
            Moby *moby = novalis_cutscene_state.mobys[i];
            short oclass = moby->oclass;
            if (oclass == MOBY_CLASS_QWARK_RILGAR || oclass == MOBY_CLASS_QWARK_UMBRIS) {
                Manip *manip = &big_head;
                if (manip->attached == 0) {
                    AttachManipulator(moby, 0, manip);
                    manip->scale.f[0] = 2.1f;
                    manip->scale.f[1] = 2.1f;
                    manip->scale.f[2] = 2.1f;
                }
            }
        }
    }
}


/* ---- Trigger of a camera scene (737) */

enum CutsceneTriggerState {
    SCENE_TRIGGER_STARTS = 0,
    SCENE_TRIGGER_WAITS = 1,
    SCENE_TRIGGER_PLAYS = 2,
    SCENE_TRIGGER_DONE = 3 /* until another moby sets Moby.command to 1 */
};

/* The vars of the trigger. CameraTriggerVars in pvars/novalis.h is the start of the same, for the mobys that start
   it. */
typedef struct CutsceneTriggerVars {
    Vec4A camera_pos; /* 0x00 where the camera stands */
    Vec4A camera_rot; /* 0x10 */
    s32 volume; /* 0x20 the hero starts the scene inside of this box */
    s32 camera_place; /* 0x24 the box that gives the place of the camera; -1 is a mistake in the level */
    s32 hero_place; /* 0x28 the hero is put there; -1: stays */
    s32 duration; /* 0x2C in ticks, then in frames */
    s32 moves_camera; /* 0x30 1: the camera first moves there from where it is */
    s32 move_frames; /* 0x34 how long that takes */
} CutsceneTriggerVars;

extern void attach_cutscene_fixed_scale_manipulator_m(char *) __asm__("func_L01_002FC890");
extern char cutscene_camera_init_position_error_format[];
extern CheckpointState novalis_checkpoint_level_state;
extern LevelCuboid *novalis_cuboids_c __asm__("D_L01_0016016C") MACRO_ADDR;
extern int g_current_level_index_c __asm__("D_0015EE84") MACRO_ADDR;
extern unsigned char help_stats_base[];

/* 1 when the save file has the moby as gone. */
#define SAVED_AS_KILLED(moby)                                                                                          \
    ((*(int *)((((short)(moby)->save_id >> 5) << 2) + (g_current_level_index_c << 8) + VIA_BASE(level_moby_killed)) >> \
      ((moby)->save_id & 0x1F)) &                                                                                      \
     1)

/* Starts a scene when the hero comes into its box, or when another moby sets Moby.command to 1: it puts the hero in
   a place, holds the camera at another one for a time, and gives the hero back. It plays only once, unless that
   command starts it again; then it ends in the next frame, because `duration` was counted down to 0 the first time.
   A trigger that the save file or the checkpoint has as gone does nothing. */
void camera_scene_trigger_update(Moby *m) {
    CutsceneTriggerVars *vars = (CutsceneTriggerVars *)m->pvars;
    float from_pos[4];
    float from_rot[4];
    attach_cutscene_fixed_scale_manipulator_m((char *)m);
    switch (m->state) {
        case SCENE_TRIGGER_STARTS:
            if (vars->camera_place == -1) {
                STUB_printf(cutscene_camera_init_position_error_format, m->oclass, (u16)m->pose_key);
                DeleteMoby(m);
                return;
            }
            vars->duration = scale_ticks(vars->duration);
            m->state = SCENE_TRIGGER_WAITS;
            {
                int always = 255;
                m->draw_dist = always;
                m->update_dist = always;
            }
            break;
        case SCENE_TRIGGER_WAITS: {
            char *hero_pos;
            if (novalis_checkpoint_level_state.mobys.killed[(short)m->save_id] != 0) {
                m->state = SCENE_TRIGGER_WAITS;
                break;
            }
            if (SAVED_AS_KILLED(m)) {
                m->state = SCENE_TRIGGER_WAITS;
                break;
            }
            hero_pos = (char *)&g_hero.motion.pos;
            if (is_point_in_cuboid(hero_pos, vars->volume) == 0 && m->command != CAMERA_TRIGGER_STARTS)
                break;
            qcopy(from_pos, novalis_camera_pos);
            qcopy(from_rot, novalis_camera_pos + 16);
            if (vars->hero_place == -1) {
                place_hero(hero_pos, hero_pos + 16, HERO_STATE_STAND_STILL, 1); /* where they are */
            } else {
                LevelCuboid *place = &novalis_cuboids_c[vars->hero_place];
                place_hero(&place->pos, &place->rot, HERO_STATE_STAND_STILL, 1);
            }
            if (vars->moves_camera != 0) {
                pose_camera_start(from_pos, from_rot, 2, vars->move_frames, 0);
            } else {
                LevelCuboid *place = &novalis_cuboids_c[vars->camera_place];
                pose_camera_start(&place->pos, &place->rot, 0, 0, 0);
            }
            novalis_letterbox_enabled = 1;
            m->state = SCENE_TRIGGER_PLAYS;
            m->command = CAMERA_TRIGGER_STARTS;
            {
                int place = vars->camera_place;
                LevelCuboid *places = novalis_cuboids_c;
                qcopy(&vars->camera_pos, &places[place].pos);
                qcopy(&vars->camera_rot, &places[place].rot);
            }
            break;
        }
        case SCENE_TRIGGER_PLAYS:
            if (fast_dec_timer(&vars->duration) != 0 || m->command != CAMERA_TRIGGER_STARTS) {
                if (vars->moves_camera != 0) {
                    pose_camera_end(2);
                } else {
                    pose_camera_end(0);
                }
                l01_set_hero_idle_state_for_vehicle_mode();
                novalis_letterbox_enabled = 0;
                m->state = SCENE_TRIGGER_DONE;
                m->command = 0;
            } else {
                set_camera_position(&vars->camera_pos);
                set_camera_rotation(&vars->camera_rot);
            }
            break;
        case SCENE_TRIGGER_DONE:
            if (m->command == CAMERA_TRIGGER_STARTS)
                m->state = m->command; /* SCENE_TRIGGER_WAITS */
            break;
    }
}

extern char pool_tiles[];
#define NOVALIS_POOL_TILES 21

/* Draws the pools of the level. */
void render_level_water_grids_l01(void) {
    render_water_grids(pool_tiles, NOVALIS_POOL_TILES);
}
extern float cutscene_big_head_scale_gp SDATA(cutscene_big_head_scale_gp);

/* In a scene, gives the actors of the class of `moby_`, and the mayor of Novalis, a big head. There is one manipulator,
   so only the first one that it finds gets it. */
void attach_cutscene_big_head_manipulator(char *moby_) {
    if (novalis_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        int i;
        for (i = 0; i < novalis_cutscene_state.moby_count; i++) {
            Moby *moby = novalis_cutscene_state.mobys[i];
            short oclass = moby->oclass;
            if (oclass == ((Moby *)moby_)->oclass || oclass == MOBY_CLASS_MAYOR_NOVALIS) {
                Manip *manip = &big_head;
                if (manip->attached == 0) {
                    AttachManipulator(moby, 0, manip);
                    manip->scale.f[0] = cutscene_big_head_scale_gp;
                    manip->scale.f[1] = cutscene_big_head_scale_gp;
                    manip->scale.f[2] = cutscene_big_head_scale_gp;
                }
            }
        }
    }
}

/* ---- The plumber (774) */

enum PlumberState {
    PLUMBER_STARTS = 0,
    PLUMBER_WAITS = 1, /* Novalis: to talk */
    PLUMBER_TALKS = 2,
    PLUMBER_LEAVES = 3,
    PLUMBER_WAITS_BATALIA = 4,
    PLUMBER_TALKS_BATALIA = 5,
    PLUMBER_ASKED_BATALIA = 6, /* the hero is at the gun */
    PLUMBER_ELSEWHERE = 7
};

#define PLUMBER_STEP_GIVES_COORDINATES 4 /* DialogState.last_step on Novalis */
#define PLUMBER_STEP_ASKS_BATALIA 2 /* DialogState.unk_06 */
#define PLUMBER_SEES 8.0f
#define PLUMBER_LOOK_DISTANCE 6.0f
#define PLUMBER_HEAD_SCALE 2.75f /* with CHEAT_BIG_HEAD_NPCS */

typedef struct PlumberVars {
    DialogState dialog; /* 0x00 */
    u8 pad40[4];
    s32 unk_44; /* 0x44 set to 0 at the start; nothing here reads it */
    u8 pad48[4];
    s32 checkpoint; /* 0x4C box where the hero comes back after they talked, -1 none */
    JointTurn head; /* 0x50 joint 0: the cheat for big heads makes this one bigger */
    JointTurn body; /* 0xD0 joint 1 */
    Vec4 look_target; /* 0x150 looks at this place when not at the hero */
    u8 pad160[4];
    s32 look_at_hero_timer; /* 0x164 runs while the hero moves near, and 2 seconds after */
    s32 look_timer; /* 0x168 until a new look_target */
} PlumberVars;

extern void set_ground_height_band(void *);
extern void unlock_planet(int);
extern char plumber_name_novalis[]; /* "Water Pump Worker" */
extern char plumber_name_batalia[]; /* "Big Turret Guy" */
extern char plumber_default_dialogue_name[]; /* "Mystery 774" */
extern float g_frame_scale_sq MACRO_ADDR;
extern unsigned char items_acquired_from_21[];
extern Hero g_hero_v __asm__("D_0013F450");

/* The plumber. On Novalis they give the coordinates of Aridia: that saves the game, and they are gone from then on. The
   part for Batalia is not in use: the plumber there has a function of their own (the_plumber_batalia_update). While
   they stand still they look at a hero who moves near them, else at a new place every 3 to 5 seconds. */
void the_plumber_update(Moby *m) {
    Moby *plumber_moby = m;
    PlumberVars *plumber_vars = (PlumberVars *)plumber_moby->pvars;
    float rate;
    float damping;
    int tracking;
    float s_target[4];
    float s_eye[4];
    float s_delta[4];

    if (plumber_vars == 0)
        return;
    attach_cutscene_big_head_manipulator(m);
    if (plumber_moby->visible != 0) {
        if (fast_vec_dist(&plumber_moby->pos, novalis_camera_pos) < 32.0f) {
            set_ground_height_band(plumber_moby);
            plumber_moby->shadow_range = 26;
        }
    }
    switch (plumber_moby->state) {
        case PLUMBER_STARTS:
            plumber_moby->update_dist = 255;
            plumber_vars->unk_44 = 0;
            if (g_current_level_index_c == LEVEL_NOVALIS) {
                if ((VIA_BASE(level_available))[LEVEL_ARIDIA] != 0) {
                    DeleteMoby(m);
                    return;
                }
                plumber_vars->dialog.name = plumber_name_novalis;
                plumber_moby->state = PLUMBER_WAITS;
            } else if (g_current_level_index_c == LEVEL_BATALIA) {
                plumber_vars->dialog.name = plumber_name_batalia;
                plumber_moby->state = PLUMBER_WAITS_BATALIA;
            } else {
                plumber_vars->dialog.name = plumber_default_dialogue_name;
                plumber_moby->state = PLUMBER_ELSEWHERE;
            }
            DialogRequest_Init(m, plumber_vars);
            break;
        case PLUMBER_WAITS:
            if (Npc_TryStartDialog(m, plumber_vars)) {
                set_hero_in_front_of_moby_after_scene(2.2f, m);
                plumber_moby->state = PLUMBER_TALKS;
            }
            break;
        case PLUMBER_TALKS:
            if (novalis_game_mode != GAME_MODE_CUTSCENE) {
                if (*(unsigned char *)(plumber_moby->mission + (g_current_level_index_c << 4) +
                                       (int)saved_mission_state) != MISSION_DONE) {
                    mission_set_done(plumber_moby->mission);
                    if (plumber_vars->checkpoint != -1) {
                        LevelCuboid *place = &novalis_cuboids_c[plumber_vars->checkpoint];
                        set_checkpoint(&place->pos, &place->rot);
                    }
                }
                plumber_moby->state = PLUMBER_WAITS;
                if (plumber_vars->dialog.last_step == PLUMBER_STEP_GIVES_COORDINATES) {
                    unlock_planet(LEVEL_ARIDIA);
                    queue_planet_unlock_message(LEVEL_ARIDIA);
                    plumber_moby->state = PLUMBER_LEAVES;
                    save_moby_bytes(&plumber_moby->state, 1, plumber_moby, 1, novalis_current_moby_states);
                    memcard_Save(0, -1);
                }
            }
            break;
        case PLUMBER_LEAVES:
            DeleteMoby(m);
            return;
        case PLUMBER_WAITS_BATALIA:
            if (Npc_TryStartDialog(m, plumber_vars)) {
                plumber_moby->state = PLUMBER_TALKS_BATALIA;
                plumber_vars->dialog.starts_itself = 0;
            }
            break;
        case PLUMBER_TALKS_BATALIA:
            if (novalis_game_mode != GAME_MODE_CUTSCENE) {
                if (plumber_vars->dialog.unk_06 == PLUMBER_STEP_ASKS_BATALIA) {
                    Hero *h = &g_hero_v;
                    h->motion.pos.f[0] = 130.5f;
                    h->motion.pos.f[1] = 299.5f;
                    h->motion.pos.f[2] = 46.0f;
                    plumber_moby->state = PLUMBER_ASKED_BATALIA;
                } else {
                    plumber_moby->state = PLUMBER_WAITS_BATALIA;
                }
            }
            break;
        case PLUMBER_ASKED_BATALIA:
            break;
    }
    rate = 0.02f;
    damping = 0.3f;
    tracking = 0;
    if (plumber_moby->next_seq == 0) {
        char *hero_position = (char *)&g_hero_v.motion.pos;
        Hero *hero_aim_view;
        tracking = 1;
        if (vec_distance_xy(&plumber_moby->pos, hero_position) < PLUMBER_SEES &&
            (hero_aim_view = (Hero *)(hero_position - 128),
             FastDiffRots(plumber_moby->rot.z,
                          fast_atan2(hero_aim_view->motion.body_center.f[0] - plumber_moby->pos.x,
                                     hero_aim_view->motion.body_center.f[1] - plumber_moby->pos.y))) < DEG(90)) {
            if (FastVecLength(hero_position + 128) > 0.01f)
                plumber_vars->look_at_hero_timer = scale_ticks(120);
            else
                fast_dec_timer(&plumber_vars->look_at_hero_timer);
        } else if (plumber_vars->look_at_hero_timer != 0) {
            plumber_vars->look_at_hero_timer = 0;
            qcopy(&plumber_vars->look_target, g_hero_v.motion.body_center.f);
        }
        if (fast_dec_timer(&plumber_vars->look_timer)) {
            float heading;
            plumber_vars->look_timer = truncate_float_to_s32_r(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(plumber_moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(&plumber_vars->look_target, PLUMBER_LOOK_DISTANCE, heading,
                                 random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(&plumber_vars->look_target, &plumber_vars->look_target, &plumber_moby->pos);
        }
        if (plumber_vars->look_at_hero_timer != 0) {
            qcopy(s_target, g_hero_v.motion.body_center.f);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(s_target, &plumber_vars->look_target);
        }
    }
    if (tracking) {
        float yaw;
        float pitch;
        qcopy(s_eye, &plumber_moby->pos);
        s_eye[2] += 1.0f;
        FastVecSub(s_delta, s_target, s_eye);
        yaw = FastSubRots(fast_atan2(s_delta[0], s_delta[1]), plumber_moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(s_delta), s_delta[2]);
        if (yaw > DEG(90))
            yaw = DEG(90);
        else if (yaw < -DEG(90))
            yaw = -DEG(90);
        if (pitch > DEG(30))
            pitch = DEG(30);
        else if (pitch < -DEG(30))
            pitch = -DEG(30);
        plumber_vars->head.yaw = yaw * 0.5f;
        plumber_vars->body.yaw = yaw * 0.5f;
        plumber_vars->head.pitch = pitch * 1.25f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
        plumber_vars->head.scale = PLUMBER_HEAD_SCALE;
    update_joint_turn(m, &plumber_vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &plumber_vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}
extern char hero_pos_r[] __asm__("D_0013F4D0");
extern s32 level_moby_killed[][64];

/* ---- Checkpoint (805) */

extern CheckpointState novalis_current_level_state;
extern u8 saved_mission_state_r[] __asm__("D_0014C150");
extern u8 hero_vehicle_mode NOT_SDA;
extern u32 hero_control_mode;

#define SPAWN_POINT_MAX_HEIGHT 2.0f

/* A checkpoint: when the hero comes into its box (or when the save file or the checkpoint has it as gone) it becomes
   the place where they come back after they die, and its mission is done. The place is on the ground below the moby, or
   the moby itself when the ground is more than 2 away.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002f6328.c, FUN_L01_00300220. */
void checkpoint_update(struct Moby *moby) {
    SpawnPointVars *vars = (SpawnPointVars *)moby->pvars;
    s32 entered = 0;
    Vec4f pos;
    u32 mode;

    if (vars->flags & SPAWN_POINT_OFF) {
        return;
    }
    if (moby->command == 0) { /* the first frame */
        moby->command = 1;
        vars->hero_inside = 0;
        return;
    }
    if (vars->needs_mission != -1 &&
        saved_mission_state_r[vars->needs_mission + g_current_level_index_r * 16] != MISSION_DONE) {
        return;
    }
    if ((vars->flags & SPAWN_POINT_AS_CLANK) && hero_vehicle_mode != HERO_AS_CLANK) {
        return;
    }
    if ((vars->flags & SPAWN_POINT_AS_RATCHET) && hero_vehicle_mode != HERO_AS_HOLOGUISE && hero_vehicle_mode != 0) {
        return;
    }
    if (vars->flags & SPAWN_POINT_ON_FOOT) {
        mode = hero_control_mode;
        if (mode > HERO_MODE_RUN && mode != HERO_MODE_NO_CONTROL) {
            return;
        }
    }
    if (is_point_in_cuboid(hero_pos_r, vars->volume)) {
        if (vars->hero_inside == 0) {
            entered = 1;
        }
        vars->hero_inside = 1;
    } else {
        vars->hero_inside = 0;
    }
    if (entered || novalis_checkpoint_level_state.mobys.killed[(s16)moby->save_id] != 0 ||
        ((level_moby_killed[g_current_level_index_r][(s16)moby->save_id >> 5] >> (moby->save_id & 0x1F)) & 1)) {
        if (vars->used == 0 || vars->every_time != 0) {
            entered = 1;
            vars->used = entered;
            mission_set_done(moby->mission);
            qcopy(&pos, &moby->pos);
            pos.z = probe_ground_height(&pos, 0, 0.5f);
            if (absolute_float(moby->pos.z - pos.z) > SPAWN_POINT_MAX_HEIGHT) {
                pos.z = moby->pos.z;
            }
            set_checkpoint(&pos, &moby->rot);
            novalis_current_level_state.mobys.killed[(s16)moby->save_id] = 0;
            novalis_checkpoint_level_state.mobys.killed[(s16)moby->save_id] = 0;
            level_moby_killed[g_current_level_index_r][(s16)moby->save_id >> 5] &= ~(entered << (moby->save_id & 0x1F));
            novalis_moby_killed[(s16)moby->save_id >> 5] &= ~(entered << (moby->save_id & 0x1F));
        }
    } else {
        vars->used = 0;
    }
    if (moby->state == SPAWN_POINT_NEW &&
        saved_mission_state_r[moby->mission + g_current_level_index_r * 16] == MISSION_DONE) {
        moby->state = SPAWN_POINT_MISSION_DONE;
    }
}

/* ---- Where the Visibomb may fly (832) */

#define VISIBOMB_ZONES 20
#define VISIBOMB_OUTSIDE_TICKS 90 /* so long it may be outside */

typedef struct VisibombZone {
    int path; /* 0x00 number of the path around it, -1 none */
    float low; /* 0x04 heights */
    float high; /* 0x08 */
    int volume; /* 0x0C or it is this box */
} VisibombZone;

typedef struct VisibombZoneVars {
    VisibombZone zones[VISIBOMB_ZONES]; /* 0x000 */
    s32 frames_outside; /* 0x140 */
} VisibombZoneVars;

typedef struct ScreenExtent {
    int width;
    int height;
    int half_width;
    int half_height;
} ScreenExtent;
extern ScreenExtent g_screen_extent;
extern long GetEffectTex_v(int) __asm__("func_001F4868");
extern int truncate_float_to_s32(float);

#define NOISE_TILE 32 /* pixels */

/* Covers the picture with noise, stronger the longer the missile is outside of its zones. In the game it is switched
   off (novalis_visibomb_render_override_active). */
void draw_visibomb_outside_zone_overlay(char *moby) {
    VisibombZoneVars *vars = (VisibombZoneVars *)((Moby *)moby)->pvars;
    int row_count;
    int column_count;
    int row;
    int column;
    float screen_center[2];
    float coordinate[2];
    float opacity;
    int color;
    int texture_x;
    int texture_y;
    int draw_x;
    int draw_y;
    int tile_size = NOISE_TILE;
    int tile_half;
    long texture;

    screen_center[0] = IntToFloat(g_screen_extent.half_width);
    screen_center[1] = IntToFloat(g_screen_extent.half_height);
    texture = GetEffectTex_v(30);
    row_count = g_screen_extent.width / NOISE_TILE + 1;
    column_count = g_screen_extent.height / NOISE_TILE + 1;
    for (row = 0; row < row_count; row++) {
        int base_color = 0xff7f7f;
        for (column = 0; column < column_count; column++) {
            coordinate[0] = (float)(row * NOISE_TILE);
            coordinate[1] = (float)(column * NOISE_TILE);
            tile_half = tile_size >> 1;
            opacity = IntToFloat(vars->frames_outside) * 127.5f / IntToFloat(scale_ticks(VISIBOMB_OUTSIDE_TICKS));
            color = (truncate_float_to_s32(opacity) << 24) + base_color;
            texture_x = random_integer_below(NOISE_TILE);
            texture_y = random_integer_below(NOISE_TILE);
            draw_x = truncate_float_to_s32(coordinate[0] - (float)tile_half);
            draw_y = truncate_float_to_s32(coordinate[1] - (float)tile_half);
            DrawTexturedQuad(draw_x, draw_y, NOISE_TILE, NOISE_TILE, texture_x, texture_y, NOISE_TILE, NOISE_TILE,
                             color, texture);
        }
    }
}

extern Moby *novalis_updated_mobys MACRO_ADDR;

extern int novalis_visibomb_render_override_active SDATA(novalis_visibomb_render_override_active);
extern int point_in_path_xy(void *, void *, int);

/* Ends the Visibomb's missile after it was outside of all its zones for 1.5 seconds. A zone is a path with a lowest and
   a highest height, or a box. */
void visibomb_limits_update(char *m) {
    struct Moby *moby = (struct Moby *)m;
    VisibombZoneVars *vars = (VisibombZoneVars *)moby->pvars;
    struct Moby *target_moby = 0;
    struct Moby *candidate_moby;
    VisibombZone *zone;
    Vec4f *missile_pos;

    moby->update_dist = 255;
    if (g_hero.state.current != HERO_STATE_VISIBOMB)
        goto fail;
    {
        for (candidate_moby = novalis_updated_mobys; candidate_moby != 0; candidate_moby = candidate_moby->next) {
            if (candidate_moby->oclass == MOBY_CLASS_VISIBOMB_MISSILE) {
                target_moby = candidate_moby;
                break;
            }
        }
    }
    if (target_moby == 0 || target_moby->oclass != MOBY_CLASS_VISIBOMB_MISSILE) {
    fail:
        vars->frames_outside = 0;
        return;
    }
    vars->frames_outside += 1;
    missile_pos = &target_moby->pos;
    {
        int none = -1;
        zone = vars->zones;
        do {
            if (zone->path != none && target_moby->pos.z > zone->low && target_moby->pos.z < zone->high) {
                LevelPath *path = (LevelPath *)novalis_paths[zone->path];
                if (point_in_path_xy(missile_pos, path->points, path->count)) {
                    vars->frames_outside = 0;
                    break;
                }
            }
            if (is_point_in_cuboid(missile_pos, zone->volume)) {
                vars->frames_outside = 0;
                break;
            }
            zone++;
        } while ((int)zone < (int)(vars->zones + VISIBOMB_ZONES));
    }
    if (vars->frames_outside > 0) {
        if (novalis_visibomb_render_override_active != 0) {
            add_late_draw_callback(draw_visibomb_outside_zone_overlay, m);
        }
        if (scale_ticks(VISIBOMB_OUTSIDE_TICKS) < vars->frames_outside) {
            terminate_visibomb_missile(target_moby, target_moby->pvars);
        }
    }
}

/* ---- Gold bolt (1134) */

enum GoldBoltState { GOLD_BOLT_STARTS = 0, GOLD_BOLT_WAITS = 1, GOLD_BOLT_TAKEN = 2 /* the hero holds it up */ };
enum GoldBoltAnim { GOLD_BOLT_ANIM_GONE = 0, GOLD_BOLT_ANIM_TAKEN = 1 };

#define GOLD_BOLTS_PER_LEVEL 4
#define GOLD_BOLT_REACH 3.0f
#define GOLD_BOLT_REACH_Z 2.0f
#define GLOW_RINGS 4
#define GLOW_TURN 255 /* a whole turn */
#define HERO_ANIM_HOLDS_GOLD_BOLT 130
#define GOLD_BOLT_CAMERA_FRAMES 170.0f /* the frame of the animation where the camera has come to its end */

typedef struct GoldBoltVars {
    s32 number; /* 0x00 0 to 3 in its level */
    s32 camera_from; /* 0x04 the places between which the camera moves, -1: it goes around the hero */
    s32 camera_to; /* 0x08 */
    s16 no_scene; /* 0x0C not 0: it is just taken */
    u8 pad0E[2];
    Vec4f home; /* 0x10 w is its direction */
    f32 ring_turn[GLOW_RINGS]; /* 0x20 */
    f32 ring_spin[GLOW_RINGS]; /* 0x30 in each frame */
    s32 ring_timer[GLOW_RINGS]; /* 0x40 the light gets weaker and stronger with it */
    f32 ring_size[GLOW_RINGS]; /* 0x50 */
    f32 spin_z; /* 0x60 radians per frame */
    f32 spin_y; /* 0x64 */
    f32 spin_x; /* 0x68 */
    s32 timer; /* 0x6C until the scene ends */
} GoldBoltVars;

extern u8 gold_bolts_collected_r[] __asm__("D_0014BFC0");
extern s32 novalis_banner_frames_left_r __asm__("D_L01_0015F720") MACRO_ADDR;
extern s32 novalis_letterbox_enabled_r __asm__("D_L01_0015F504") MACRO_ADDR;
extern float gold_bolt_scale_factor SDATA(gold_bolt_scale_factor);
extern float l01_gold_bolt_bobbing_height_offset_gp SDATA(l01_gold_bolt_bobbing_height_offset_gp);
extern float l01_gold_bolt_bobbing_amplitude_gp SDATA(l01_gold_bolt_bobbing_amplitude_gp);
extern float l01_gold_bolt_bobbing_phase_degrees_per_second_gp SDATA(l01_gold_bolt_bobbing_phase_degrees_per_second_gp);
extern f32 gold_bolt_spin_x_deg_gp SDATA(gold_bolt_spin_x_deg);
extern f32 gold_bolt_spin_y_deg_gp SDATA(gold_bolt_spin_y_deg);
extern f32 gold_bolt_spin_z_deg_gp SDATA(gold_bolt_spin_z_deg);
extern int gold_bolt_sparkle_chance SDATA(gold_bolt_sparkle_chance); /* 1 in so many frames */

/* The headers have these with other types or another order. */
extern int Moby_PlaySound_r(int, int, void *) __asm__("func_0022ED80");
extern void MobyBlendAnimation_r(Moby *, s32, s32, s32) __asm__("func_00213DE0");
extern void set_hero_animation_r(f32, s32, s32) __asm__("func_L00_00232C10");

void initialize_gold_bolt_glow_rings(Moby *moby);
void update_gold_bolt_glow_rings(Moby *moby);
void update_gold_bolt_visuals(Moby *moby);
void update_gold_bolt_pickup_camera(Moby *moby);
void spawn_gold_bolt_particles(Moby *moby);

/* The gold bolt. It turns and goes up and down until Ratchet comes near (not Clank). Then it goes to the hand of the
   hero, who holds it up while the camera moves; at the end it counts as found and the game is saved. With
   GoldBoltVars.no_scene that all happens at once. A gold bolt that was found before is not there.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/entities/002f6328.c, FUN_L01_00307ca0.
   */
void gold_bolt_update(Moby *moby) {
    GoldBoltVars *vars = (GoldBoltVars *)moby->pvars;
    Hero *h;
    Vec4f hero_pos;
    Vec4f hero_rot;
    Vec4f eye;
    Vec4f eye_rot;
    int i;

    switch (moby->state) {
        case GOLD_BOLT_STARTS:
            if (vars->number == -1 ||
                gold_bolts_collected_r[vars->number + g_current_level_index_r * GOLD_BOLTS_PER_LEVEL] != 0) {
                goto remove;
            }
            qcopy(&vars->home, &moby->pos);
            vars->home.w = moby->rot.z;
            moby->rot.x = random_angle_radians();
            moby->rot.y = random_angle_radians();
            moby->rot.z = random_angle_radians();
            moby->rot.w = random_angle_radians();
            vars->spin_x = gold_bolt_spin_x_deg_gp * DEG_TO_RAD * g_frame_time_r;
            vars->spin_y = gold_bolt_spin_y_deg_gp * DEG_TO_RAD * g_frame_time_r;
            vars->spin_z = gold_bolt_spin_z_deg_gp * DEG_TO_RAD * g_frame_time_r;
            moby->state = GOLD_BOLT_WAITS;
            initialize_gold_bolt_glow_rings(moby);
            return;
        case GOLD_BOLT_WAITS:
            moby->scale = moby->pclass->scale * gold_bolt_scale_factor;
            moby->pos.z = vars->home.z + l01_gold_bolt_bobbing_height_offset_gp +
                          l01_gold_bolt_bobbing_amplitude_gp * FastSin(moby->rot.w);
            moby->rot.x = FastAddRots(moby->rot.x, gold_bolt_spin_x_deg_gp * DEG_TO_RAD * g_frame_time_r);
            moby->rot.y = FastAddRots(moby->rot.y, gold_bolt_spin_y_deg_gp * DEG_TO_RAD * g_frame_time_r);
            moby->rot.z = FastAddRots(moby->rot.z, gold_bolt_spin_z_deg_gp * DEG_TO_RAD * g_frame_time_r);
            moby->rot.w = FastAddRots(moby->rot.w,
                                      l01_gold_bolt_bobbing_phase_degrees_per_second_gp * DEG_TO_RAD * g_frame_time_r);
            update_gold_bolt_glow_rings(moby);
            if (!random_integer_below(gold_bolt_sparkle_chance)) {
                spawn_gold_bolt_particles(moby);
            }
            if (!(vec_distance_xy(&moby->pos, &g_hero_v.motion.pos) < GOLD_BOLT_REACH)) {
                return;
            }
            if (!(absolute_float(moby->pos.z - g_hero_v.motion.pos.f[2]) < GOLD_BOLT_REACH_Z)) {
                return;
            }
            if (g_hero_v.health.hp == 0) {
                return;
            }
            if (g_hero_v.vehicle_mode != HERO_AS_HOLOGUISE && g_hero_v.vehicle_mode != 0) {
                return;
            }
            if (vars->no_scene != 0) {
                novalis_banner_frames_left_r = scale_ticks(180);
                queue_dialogue_message(TEXT_GOT_GOLD_BOLT, -1);
                gold_bolts_collected_r[vars->number + g_current_level_index_r * GOLD_BOLTS_PER_LEVEL] = 1;
                memcard_Save(0, -1);
            remove:
                DeleteMoby(moby);
                return;
            }
            /* The hero stands 2.5 before it, and looks at it... */
            hero_pos.x = FastCos(vars->home.w) * 2.5f;
            hero_pos.y = FastSin(vars->home.w) * 2.5f;
            hero_pos.z = 0.0f;
            FastVecAdd(&hero_pos, &hero_pos, &vars->home);
            clear_vector(&hero_rot);
            hero_rot.z = FastAddRots(vars->home.w, DEG(180));
            FadeToBlack(scale_ticks(10));
            if (g_hero_v.vehicle_mode == HERO_AS_HOLOGUISE) {
                l01_exit_hero_vehicle_mode();
            }
            place_hero(&hero_pos, &hero_rot, HERO_STATE_STAND_STILL, 0);
            Moby_PlaySound_r(0, 0, moby);
            /* ...and the camera is to the side of both. */
            eye.x = FastCos(vars->home.w) * 1.25f;
            eye.y = FastSin(vars->home.w) * 1.25f;
            eye.z = 0.0f;
            eye.x += FastCos(FastAddRots(vars->home.w, DEG(90))) * 4.0f;
            eye.y += FastSin(FastAddRots(vars->home.w, DEG(90))) * 4.0f;
            FastVecAdd(&eye, &eye, &vars->home);
            eye.z += 1.0f;
            clear_vector(&eye_rot);
            eye_rot.z = FastSubRots(vars->home.w, DEG(90));
            pose_camera_start(&eye, &eye_rot, 1, 0, 0);
            set_camera_position(&eye);
            set_camera_rotation(&eye_rot);
            qcopy(&moby->pos, &g_hero_v.motion.pos);
            qcopy(&moby->rot, &g_hero_v.motion.rot);
            if (moby->next_seq != GOLD_BOLT_ANIM_TAKEN) {
                MobyBlendAnimation_r(moby, GOLD_BOLT_ANIM_TAKEN, 0, 0);
            }
            set_hero_animation_r(0.0f, HERO_ANIM_HOLDS_GOLD_BOLT, 0);
            if (gCheats[CHEAT_MIRRORED_HERO]) {
                moby->flags |= MOBY_MIRRORED;
            }
            g_hero_v.hide_item = 1;
            novalis_letterbox_enabled_r = 1;
            moby->state = GOLD_BOLT_TAKEN;
            vars->timer = scale_ticks(60);
            return;
        case GOLD_BOLT_TAKEN:
            update_gold_bolt_pickup_camera(moby);
            qcopy(&moby->pos, &g_hero_v.motion.pos);
            qcopy(&moby->rot, &g_hero_v.motion.rot);
            if (moby->seq == GOLD_BOLT_ANIM_TAKEN) {
                update_gold_bolt_visuals(moby);
                if (!random_integer_below(10)) {
                    spawn_gold_bolt_particles(moby);
                }
                if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                    if (moby->next_seq != GOLD_BOLT_ANIM_GONE) {
                        MobyBlendAnimation_r(moby, GOLD_BOLT_ANIM_GONE, 0, 0);
                    }
                    moby->visible = 0;
                    moby->flags |= MOBY_HIDDEN;
                    for (i = 0; i < 4; i++) {
                        spawn_gold_bolt_particles(moby);
                    }
                }
            }
            h = &g_hero_v;
            if (h->anim_flags & MOBY_ANIM_LOOPED) {
                set_hero_animation_r(scale_ticks(30), 0, 0);
            }
            if (moby->seq != GOLD_BOLT_ANIM_GONE || !fast_dec_timer(&vars->timer)) {
                return;
            }
            novalis_banner_frames_left_r = scale_ticks(180);
            queue_dialogue_message(TEXT_GOT_GOLD_BOLT, -1);
            gold_bolts_collected_r[vars->number + g_current_level_index_r * GOLD_BOLTS_PER_LEVEL] = 1;
            novalis_letterbox_enabled_r = 0;
            place_hero(&h->motion.pos, &h->motion.rot, HERO_STATE_IDLE, 0);
            pose_camera_end(0);
            memcard_Save(0, -1);
            DeleteMoby(moby);
            break;
    }
}

/* Moves, turns and lights the gold bolt, with a sparkle now and then. gold_bolt_update has most of this again. */
void update_gold_bolt_visuals(Moby *moby) {
    GoldBoltVars *data = (GoldBoltVars *)moby->pvars;
    float r;
    float s;
    float k;
    moby->scale = moby->pclass->scale * gold_bolt_scale_factor;
    if (moby->state == GOLD_BOLT_WAITS) {
        s = FastSin(moby->rot.w);
        moby->pos.z = data->home.z + l01_gold_bolt_bobbing_height_offset_gp + l01_gold_bolt_bobbing_amplitude_gp * s;
        moby->rot.x = FastAddRots(moby->rot.x, data->spin_x);
        moby->rot.y = FastAddRots(moby->rot.y, data->spin_y);
        r = FastAddRots(moby->rot.z, data->spin_z);
        k = l01_gold_bolt_bobbing_phase_degrees_per_second_gp * DEG_TO_RAD * g_frame_time;
        moby->rot.z = r;
        moby->rot.w = FastAddRots(moby->rot.w, k);
    }
    update_gold_bolt_glow_rings(moby);
    if (random_integer_below(gold_bolt_sparkle_chance) == 0) {
        spawn_gold_bolt_particles(moby);
    }
}

/* Sets the glowing rings to a start, each with its own spin; two are bigger.
   (start_infobot_sparkles in crates_and_veldin_ship.c is the same for the Infobot.) */
void initialize_gold_bolt_glow_rings(Moby *moby) {
    Moby *gold_bolt = moby;
    GoldBoltVars *vars = (GoldBoltVars *)gold_bolt->pvars;
    f32 *turn = vars->ring_turn;
    s32 *timer;
    int i;
    int ticks;
    for (i = GLOW_RINGS - 1; i >= 0; i--, turn++) {
        *turn = (float)random_integer_below(GLOW_TURN);
    }
    timer = vars->ring_timer;
    ticks = 63;
    vars->ring_spin[0] = -1.0f;
    vars->ring_spin[1] = -2.25f;
    vars->ring_spin[2] = 1.25f;
    vars->ring_spin[3] = 2.5f;
    for (i = GLOW_RINGS - 1; i >= 0; i--, timer++) {
        *timer = scale_ticks(ticks);
        ticks += 64;
    }
    vars->ring_size[0] = 2.5f;
    vars->ring_size[1] = 3.0f;
    vars->ring_size[3] = 2.5f;
    vars->ring_size[2] = 3.0f;
}

extern int gold_bolt_glow_ring_tween_start_color_gp SDATA(gold_bolt_glow_ring_tween_start_color_gp);
extern int gold_bolt_glow_ring_tween_end_color_gp SDATA(gold_bolt_glow_ring_tween_end_color_gp);
extern int gold_bolt_glow_ring_blends_gp SDATA(gold_bolt_glow_ring_blends_gp);
extern int gold_bolt_glow_ring_particle_texture_index_gp SDATA(gold_bolt_glow_ring_particle_texture_index_gp);

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

/* The four rings of light: they turn, get weaker and stronger, and are drawn a bit behind the gold bolt, one after the
   other. While it is taken they get smaller at the end of its animation. */
void update_gold_bolt_glow_rings(Moby *m) {
    GoldBoltVars *vars = (GoldBoltVars *)m->pvars;
    float dir[4];
    float pos[4];
    float step[4];
    float scale = 1.0f;
    int i;
    float *turn;
    float *spin;
    int *timer;
    float *size;
    if (m->state == GOLD_BOLT_WAITS) {
        FastVecScale(pos, &m->bsphere, 1.0f / 1024.0f);
    } else {
        moby_point_position(m, 0, pos);
        scale = (160.0f - get_moby_anim_frame(m)) / 160.0f * 16.0f;
        if (1.0f < scale)
            scale = 1.0f;
    }
    FastVecSub(dir, novalis_camera_pos, pos);
    vec_scale_to_length(dir, dir, -0.3f);
    vec_scale_to_length(step, dir, 0.1f);
    FastVecAdd(dir, dir, pos);
    turn = &vars->ring_turn[0];
    spin = &vars->ring_spin[0];
    timer = &vars->ring_timer[0];
    size = &vars->ring_size[0];
    for (i = 0; i < GLOW_RINGS; i++) {
        float a = turn[i] + spin[i];
        float t;
        int color;
        turn[i] = a;
        if ((float)GLOW_TURN <= a) {
            turn[i] = a - (float)GLOW_TURN;
        } else if (a <= 0.0f) {
            turn[i] = a + (float)GLOW_TURN;
        }
        if (fast_dec_timer(&vars->ring_timer[0] + i)) {
            timer[i] = scale_ticks(255);
        }
        t = IntToFloat(scale_ticks(255) - timer[i]) / (float)scale_ticks(255);
        color = FastTweenColor(gold_bolt_glow_ring_tween_start_color_gp, gold_bolt_glow_ring_tween_end_color_gp,
                               absolute_float(0.5f - t));
        spawn_timed_sprite_particle(dir, color, truncate_float_to_s32_r(turn[i]),
                                    gold_bolt_glow_ring_particle_texture_index_gp, gold_bolt_glow_ring_blends_gp, 2, 0,
                                    size[i] * scale);
        FastVecAdd(dir, dir, step);
    }
}

extern LevelCuboid *novalis_cuboids MACRO_ADDR;

/* Holds the camera while the hero holds the gold bolt: it goes from camera_from to camera_to, or 40 degrees around the
   front of the hero, 5 away. */
void update_gold_bolt_pickup_camera(Moby *m) {
    float eye[4];
    float eye_rot[4];
    float from[4];
    float to[4];
    GoldBoltVars *vars = (GoldBoltVars *)m->pvars;
    float frame;
    float k; /* 0 at the start, 1 at the end */
    LevelCuboid *places;
    struct Hero *g;
    if (m->seq == GOLD_BOLT_ANIM_TAKEN) {
        frame = get_moby_anim_frame(m);
    } else {
        frame = GOLD_BOLT_CAMERA_FRAMES;
    }
    k = frame / GOLD_BOLT_CAMERA_FRAMES;
    if (vars->camera_from == -1 || vars->camera_to == -1) {
        float ang;
        g = &g_hero;
        ang = FastAddRots(k * DEG(40) - DEG(20), g->motion.rot.f[2]);
        eye[0] = FastCos(ang) * 5.0f;
        eye[1] = FastSin(ang) * 5.0f;
        eye[2] = 0;
        FastVecAdd(eye, eye, &g->motion.pos);
        eye[2] = eye[2] + 1.0f;
        clear_vector(eye_rot);
        eye_rot[2] = FastAddRots(ang, 3.14159f);
        eye_rot[1] = k * -0.17f;
    } else {
        lerp_vector(eye, &novalis_cuboids[vars->camera_from].pos, &novalis_cuboids[vars->camera_to].pos, k);
        places = novalis_cuboids;
        qcopy(from, &places[vars->camera_from].rot);
        qcopy(to, &places[vars->camera_to].rot);
        eye_rot[2] = FastAddRots(FastSubRots(to[2], from[2]) * k, from[2]);
        eye_rot[1] = FastAddRots(FastSubRots(to[1], from[1]) * k, from[1]);
        eye_rot[0] = FastAddRots(FastSubRots(to[0], from[0]) * k, from[0]);
    }
    set_camera_position(eye);
    set_camera_rotation(eye_rot);
}
extern float gold_bolt_particle_initial_speed_min_gp SDATA(gold_bolt_particle_initial_speed_min_gp);
extern float gold_bolt_particle_initial_speed_max_gp SDATA(gold_bolt_particle_initial_speed_max_gp);
extern unsigned char gold_bolt_particle_lifetime_gp SDATA(gold_bolt_particle_lifetime_gp);
extern int gold_bolt_particle_initial_color_gp SDATA(gold_bolt_particle_initial_color_gp);
extern float gold_bolt_particle_initial_scale_gp SDATA(gold_bolt_particle_initial_scale_gp);
extern float gold_bolt_particle_velocity_jitter_speed_min_gp SDATA(gold_bolt_particle_velocity_jitter_speed_min_gp);
extern float gold_bolt_particle_velocity_jitter_speed_max_gp SDATA(gold_bolt_particle_velocity_jitter_speed_max_gp);
extern int gold_bolt_particle_loop_color_gp SDATA(gold_bolt_particle_loop_color_gp);
extern float gold_bolt_particle_loop_scale_gp SDATA(gold_bolt_particle_loop_scale_gp);

extern void random_vector(float *, float, float);

/* Makes one sparkle that flies off, and three smaller ones that fly a bit beside it.
 */
void spawn_gold_bolt_particles(Moby *m) {
    float pos[4];
    float vel[4];
    float extra[4];
    float frame_time;
    int i;
    int first_life;
    int life;
    if (m->state == GOLD_BOLT_WAITS) {
        FastVecScale(pos, &m->bsphere, 1.0f / 1024.0f);
    } else {
        moby_point_position(m, 0, pos);
    }
    frame_time = g_frame_time;
    random_vector(vel, gold_bolt_particle_initial_speed_min_gp * frame_time,
                  gold_bolt_particle_initial_speed_max_gp * frame_time);
    first_life = gold_bolt_particle_lifetime_gp;
    spawn_fading_glow_particle(pos, vel, gold_bolt_particle_initial_color_gp, first_life,
                               random_integer_below(255) & 0xFF, 0, gold_bolt_particle_initial_scale_gp);
    for (i = 2; i >= 0; i--) {
        frame_time = g_frame_time;
        random_vector(extra, gold_bolt_particle_velocity_jitter_speed_min_gp * frame_time,
                      gold_bolt_particle_velocity_jitter_speed_max_gp * frame_time);
        FastVecAdd(vel, vel, extra);
        life = gold_bolt_particle_lifetime_gp;
        spawn_fading_glow_particle(pos, vel, gold_bolt_particle_loop_color_gp, life, random_integer_below(255) & 0xFF,
                                   0, gold_bolt_particle_loop_scale_gp);
    }
}

extern unsigned char help_stats_base[] NOT_SDA;


/* ---- Teleporter (1135) */

enum TeleporterState {
    TELEPORTER_STARTS = 0,
    TELEPORTER_WAITS = 1, /* for a hero who stands on it and presses Triangle */
    TELEPORTER_OPENS = 2,
    TELEPORTER_TAKES_HERO = 3,
    TELEPORTER_CLOSES = 4, /* the hero came out of it, or got away */
    TELEPORTER_HIDDEN = 5, /* until the hero comes into its box */
    TELEPORTER_SHOWS = 6,
    TELEPORTER_OPENS_ALONE = 7, /* for a scene: nothing in this file sets it */
    TELEPORTER_CLOSES_ALONE = 8
};

#define TELEPORTER_PARTS 3
#define TELEPORTER_RING_RADIUS 1.95f
#define HELP_SLOT_TELEPORTER 4

typedef struct TeleporterVars {
    s32 target; /* 0x00 number of the teleporter where the hero comes out, -1 none */
    s32 volume; /* 0x04 the hero makes it work when they come into this box, -1 none */
    s32 needs_mission; /* 0x08 it does nothing before this mission is done, below 0 none */
    u8 pad_0C[4];
    s32 message; /* 0x10 number of the text in the table of the level */
    Moby *parts[TELEPORTER_PARTS]; /* 0x14 */
    f32 raised; /* 0x20 0 to 1: the parts slide out and a bit up... */
    f32 tilted; /* 0x24 0 to 1: ...and then turn up by 60 degrees */
    f32 raise_vel; /* 0x28 */
    f32 tilt_vel; /* 0x2C */
    s32 unk_30; /* 0x30 only set to -1 */
    f32 ring_radius; /* 0x34 of the ring of light */
    s32 shown_at_start; /* 0x38 */
    s32 challenge_only; /* 0x3C not 0: only there in challenge mode */
    s32 music_track; /* 0x40 that starts where the hero comes out, -1 none */
    s32 music_arg; /* 0x44 */
} TeleporterVars;

/* Makes the teleporter work, for good: writes that to the save file, and starts its group, or it when it has none. */
void activate_teleporter_and_record_state(Moby *moby) {
    int level_offset = g_current_level_index_c << 8;
    unsigned char group;
    *(int *)(VIA_BASE(level_moby_killed) + (((short)moby->save_id >> 5) * 4 + level_offset)) |=
        1 << (moby->save_id & 0x1F);
    novalis_moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
    group = moby->group;
    if (group != 255)
        set_moby_list_state((char *)group, 1);
    else
        moby->state = TELEPORTER_WAITS;
}
extern float g_frame_time_sq MACRO_ADDR;
extern int challenge_mode_count MACRO_ADDR;
extern unsigned char hero_hidden[] NOT_SDA;
extern float teleporter_child_motion_acceleration_gp SDATA(teleporter_child_motion_acceleration_gp);
extern float teleporter_child_motion_deceleration_gp SDATA(teleporter_child_motion_deceleration_gp);
extern float teleporter_child_motion_max_speed_gp SDATA(teleporter_child_motion_max_speed_gp);
extern int novalis_help_message_owner SDATA(novalis_help_message_owner);

void place_teleporter_parts(Moby *moby);
void try_set_teleporter_help_message(Moby *moby);
void draw_teleporter_ring_l01(Moby *moby);
void hide_teleporter_and_children(Moby *moby);
void show_teleporter_and_children(Moby *moby);

/* The header has this with other types. */
extern void MobySphereHitDirectional(int, float, void *, int, float, float, int, int, int);

/* The teleporter. The hero stands on it and presses Triangle; its three parts slide out and turn up, a ring of light
   gets small around the hero, and they come out of the other teleporter, which then closes. One that is hidden comes
   out when the hero is in its box, and stays from then on. As it opens it pushes away what is near. */
void teleporter_update(Moby *moby) {
    TeleporterVars *data = (TeleporterVars *)moby->pvars;
    int active = 0;
    if (novalis_checkpoint_level_state.mobys.killed[(short)moby->save_id] != 0 ||
        (*(int *)(VIA_BASE(level_moby_killed) + (((short)moby->save_id >> 5) * 4 + (g_current_level_index_c << 8))) >>
         (moby->save_id & 0x1F)) &
            1) {
        active = 1;
    }
    active = active != 0;
    if (moby->state != 0 && data->volume != -1 && !active &&
        is_point_in_cuboid(&g_hero.motion.pos, data->volume) != 0) {
        active = 1;
        activate_teleporter_and_record_state(moby);
        show_teleporter_and_children(moby);
        if (moby->state == TELEPORTER_HIDDEN)
            moby->state = TELEPORTER_WAITS;
    }
    if (data->challenge_only != 0) {
        if (challenge_mode_count == 0) {
            moby->collision = 0;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            return;
        }
        moby->collision = moby->pclass->collision;
        moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
    switch (moby->state) {
        case TELEPORTER_STARTS: {
            Moby **parts = &data->parts[0];
            int i;
            moby->update_dist = 255;
            for (i = 0; i < TELEPORTER_PARTS; i++) {
                struct Hero *g = &g_hero;
                Moby *part;
                parts[i] = (Moby *)CreateMoby(MOBY_CLASS_TELEPORTER_PART);
                parts[i]->draw_dist = 64;
                parts[i]->visible = 1;
                *(long *)&parts[i]->light = *(long *)&g->moby->light;
                parts[i]->flags = moby->flags;
                part = parts[i];
                qcopy(&part->pos, &moby->pos);
                qcopy(&part->rot, &moby->rot);
                parts[i]->rot.z = FastAddRots(part->rot.z, (float)i * DEG(120));
            }
            if (data->shown_at_start != 0 || active) {
                moby->state = TELEPORTER_SHOWS;
            } else {
                moby->state = TELEPORTER_HIDDEN;
                hide_teleporter_and_children(moby);
            }
            place_teleporter_parts(moby);
            break;
        }
        case TELEPORTER_SHOWS:
            if (moby->group != MOBY_NO_GROUP) {
                set_moby_list_state((char *)moby->group, 1);
            }
            moby->state = TELEPORTER_WAITS;
            /* fall through */
        case TELEPORTER_WAITS: {
            struct Hero *g;
            if (data->needs_mission >= 0 &&
                *(saved_mission_state + (data->needs_mission + (g_current_level_index_c << 4))) != MISSION_DONE)
                break;
            if (data->target == -1)
                break;
            g = &g_hero;
            if (g->vehicle_mode == HERO_AS_GIANT_CLANK)
                break;
            if (g->ground_moby != moby)
                break;
            if (g->air_frames.s != 0)
                break;
            try_set_teleporter_help_message(moby);
            if (!(pad0_pressed & PAD_TRIANGLE))
                break;
            Moby_PlaySound(0, 0, (int)moby);
            moby->state = TELEPORTER_OPENS;
            data->unk_30 = -1;
            *(int *)&data->tilt_vel = 0;
            *(int *)&data->raise_vel = 0;
            request_hero_target_pose(&moby->pos.x, 0, moby->rot.z);
            MobySphereHitDirectional((int)moby, 1.5f, &moby->pos, HIT_FROM_MOBY, 20.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
            break;
        }
        case TELEPORTER_OPENS_ALONE:
            if (data->raised < 1.0f) {
                ApproachWithVelocity(&data->raised, &data->raise_vel, 1.0f,
                                     teleporter_child_motion_acceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_deceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_max_speed_gp * g_frame_time);
            } else if (data->tilted < 1.0f) {
                ApproachWithVelocity(&data->tilted, &data->tilt_vel, 1.0f,
                                     teleporter_child_motion_acceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_deceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_max_speed_gp * g_frame_time);
            } else {
                Moby_PlaySound(1, 0, (int)moby);
                moby->state = TELEPORTER_CLOSES_ALONE;
                data->ring_radius = 0.0f;
            }
            place_teleporter_parts(moby);
            break;
        case TELEPORTER_OPENS: {
            int hero_pose = get_hero_target_pose_status(); /* the hero walks to the middle */
            if (data->raised < 1.0f) {
                ApproachWithVelocity(&data->raised, &data->raise_vel, 1.0f,
                                     teleporter_child_motion_acceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_deceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_max_speed_gp * g_frame_time);
            } else if (data->tilted < 1.0f) {
                ApproachWithVelocity(&data->tilted, &data->tilt_vel, 1.0f,
                                     teleporter_child_motion_acceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_deceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_max_speed_gp * g_frame_time);
            } else if (novalis_help_message_owner != HELP_SLOT_TELEPORTER || !(data->raised > 0.25f)) {
                if (hero_pose == 2) { /* there */
                    data->ring_radius = TELEPORTER_RING_RADIUS;
                    moby->state = TELEPORTER_TAKES_HERO;
                } else if (hero_pose == 0) { /* something stopped them */
                    moby->state = TELEPORTER_CLOSES;
                }
            }
            place_teleporter_parts(moby);
            break;
        }
        case TELEPORTER_TAKES_HERO:
            if (data->ring_radius != 0.0f) {
                AddDrawCallback(draw_teleporter_ring_l01, moby);
                ApproachValue(&data->ring_radius, 0.0f, g_frame_time * 4.0f);
            } else {
                Moby *target = &novalis_mobys[data->target];
                TeleporterVars *target_data = (TeleporterVars *)target->pvars;
                float arrival[4];
                qcopy(arrival, &target->pos);
                arrival[2] += 0.2f;
                place_hero(arrival, &target->rot, HERO_STATE_IDLE, 1);
                hero_hidden[0] = 1; /* Hero.hide_hero */
                if (data->music_track != -1 && data->music_arg != -1) {
                    request_music_track(data->music_track, data->music_arg);
                }
                target->state = TELEPORTER_CLOSES;
                target_data->ring_radius = 0.0f;
                target_data->raise_vel = 0.0f;
                target_data->tilt_vel = 0.0f;
                target_data->raised = 1.0f;
                target_data->tilted = 1.0f;
                Moby_PlaySound(1, 0, (int)target);
                moby->state = TELEPORTER_WAITS;
                data->raised = 0.0f;
                data->tilted = 0.0f;
                data->raise_vel = 0.0f;
                data->tilt_vel = 0.0f;
                data->ring_radius = TELEPORTER_RING_RADIUS;
                place_teleporter_parts(moby);
            }
            break;
        case TELEPORTER_CLOSES:
        case TELEPORTER_CLOSES_ALONE:
            /* The two speeds are mixed up here. Where the hero comes out they are 0; where the hero left while it
               opened they still are the last ones of the opening, and go in the wrong way round. */
            if (data->ring_radius < TELEPORTER_RING_RADIUS) {
                AddDrawCallback(draw_teleporter_ring_l01, moby);
                ApproachValue(&data->ring_radius, TELEPORTER_RING_RADIUS, g_frame_time * 4.0f);
            } else if (0.0f < data->tilted) {
                ApproachWithVelocity(&data->tilted, &data->raise_vel, 0.0f,
                                     teleporter_child_motion_acceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_deceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_max_speed_gp * g_frame_time);
            } else if (0.0f < data->raised) {
                ApproachWithVelocity(&data->raised, &data->tilt_vel, 0.0f,
                                     teleporter_child_motion_acceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_deceleration_gp * g_frame_time_sq,
                                     teleporter_child_motion_max_speed_gp * g_frame_time);
            } else {
                moby->state = TELEPORTER_WAITS;
            }
            place_teleporter_parts(moby);
            break;
    }
}

extern float teleporter_child_position_z_offset_gp SDATA(teleporter_child_position_z_offset_gp);
extern float teleporter_child_displacement_angle_degrees_gp SDATA(teleporter_child_displacement_angle_degrees_gp);

/* Puts the three parts around the teleporter as far out and as far tilted as they should be. */
void place_teleporter_parts(Moby *moby) {
    TeleporterVars *vars = (TeleporterVars *)moby->pvars;
    Moby **part = &vars->parts[0];
    float out[4];
    int i;
    for (i = TELEPORTER_PARTS - 1; i >= 0; i--) {
        float distance;
        float angle;
        Moby *first = *part;
        qcopy(&first->pos, &moby->pos);
        angle = teleporter_child_displacement_angle_degrees_gp * DEG_TO_RAD;
        first->pos.z += teleporter_child_position_z_offset_gp;
        (*part)->rot.y = angle;
        distance = vars->raised * 2.4f - 1.2f;
        euler_rotation_basis(&(*part)->rot_row0, &(*part)->rot);
        vec_scale_to_length(out, &(*part)->rot_row0, distance);
        FastVecAdd(&(*part)->pos, &(*part)->pos, out);
        (*part)->rot.y = vars->tilted * -DEG(60) - DEG(20);
        euler_rotation_basis(&(*part)->rot_row0, &(*part)->rot);
        moby_build_matrix(*part);
        part++;
    }
}
extern int level_17_teleporter_help_message_ids[];
extern int shared_teleporter_help_message_ids[];
extern int level_8_teleporter_help_message_ids[2] SDATA(level_8_teleporter_help_message_ids);
extern int level_12_teleporter_help_message_ids[2] SDATA(level_12_teleporter_help_message_ids);
extern int level_16_teleporter_help_message_ids[2] SDATA(level_16_teleporter_help_message_ids);
extern int level_18_teleporter_help_message_ids[2] SDATA(level_18_teleporter_help_message_ids);

/* Shows the text of the button for this teleporter, from the table of the level. */
void try_set_teleporter_help_message(Moby *moby) {
    TeleporterVars *vars = (TeleporterVars *)moby->pvars;
    switch (g_current_level_index_c) {
        case LEVEL_HOVEN:
            try_set_help_message(HELP_SLOT_TELEPORTER, level_12_teleporter_help_message_ids[vars->message]);
            break;
        case LEVEL_FLEET:
            try_set_help_message(HELP_SLOT_TELEPORTER, level_17_teleporter_help_message_ids[vars->message]);
            break;
        case LEVEL_NOVALIS:
        case LEVEL_UMBRIS:
        case LEVEL_GEMLIK:
            try_set_help_message(HELP_SLOT_TELEPORTER, shared_teleporter_help_message_ids[vars->message]);
            break;
        case LEVEL_BATALIA:
            try_set_help_message(HELP_SLOT_TELEPORTER, level_8_teleporter_help_message_ids[vars->message]);
            break;
        case LEVEL_KALEBO3:
            try_set_help_message(HELP_SLOT_TELEPORTER, level_16_teleporter_help_message_ids[vars->message]);
            break;
        case LEVEL_VELDIN2:
            try_set_help_message(HELP_SLOT_TELEPORTER, level_18_teleporter_help_message_ids[vars->message]);
            break;
    }
}
extern short novalis_teleporter_ring_blend_minuend_selector, teleporter_ring_alpha_b,
    novalis_teleporter_ring_blend_alpha_factor_selector, novalis_teleporter_ring_blend_addend_selector,
    novalis_teleporter_ring_texture_index, novalis_teleporter_ring_vertex_color;
extern float novalis_teleporter_ring_center_z SDATA(novalis_teleporter_ring_center_z);
extern float novalis_teleporter_ring_quad_uvs[];
extern unsigned char hero_hidden_q __asm__("D_001414F5") NOT_SDA;

extern long GetEffectTex_v(int) __asm__("func_001F4868");

#define RING_PIECES 32
#define RING_GROWS_BELOW 1.15f /* radius */
#define RING_HIDES_HERO_BELOW 0.65f

/* Draws the ring of light. The smaller it is the higher it gets, and the hero disappears in it when it is small
   (Hero.hide_hero). */
void draw_teleporter_ring_l01(Moby *moby) {
    WorldQuad quad;
    float matrix[12];
    float pos[4];
    TeleporterVars *vars;
    float half_height;
    int i, j, next;
    vars = (TeleporterVars *)moby->pvars;
    copy_matrix_rotation(matrix, &moby->rot_row0);
    qcopy(pos, &moby->pos);
    quad.tex0 = GetEffectTex_v(*(int *)&novalis_teleporter_ring_texture_index);
    quad.alpha = (long)*(int *)&novalis_teleporter_ring_blend_minuend_selector |
                 ((long)*(int *)&teleporter_ring_alpha_b << 2) |
                 ((long)*(int *)&novalis_teleporter_ring_blend_alpha_factor_selector << 4) |
                 ((long)*(int *)&novalis_teleporter_ring_blend_addend_selector << 6) | (0x8000L << 24);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = 0;
    for (i = 0; i < 4; i++) {
        quad.uv[i][0] = novalis_teleporter_ring_quad_uvs[i * 2];
        quad.uv[i][1] = novalis_teleporter_ring_quad_uvs[i * 2 + 1];
        quad.color[i] = *(int *)&novalis_teleporter_ring_vertex_color;
    }
    half_height = 0.1f;
    if (vars->ring_radius < RING_GROWS_BELOW) {
        float t = (RING_GROWS_BELOW - vars->ring_radius) * 2.0f;
        if (1.0f < t) {
            t = 1.0f;
        } else if (t < 0.0f) {
            t = 0.0f;
        }
        half_height = t + 0.1f;
        if (moby->state != TELEPORTER_OPENS_ALONE && moby->state != TELEPORTER_CLOSES_ALONE) {
            if (vars->ring_radius < RING_HIDES_HERO_BELOW) {
                hero_hidden_q = 1;
            } else {
                hero_hidden_q = 0;
            }
        }
    }
    for (j = 0; j < RING_PIECES; j = next) {
        int k;
        float *p;
        k = 0;
        next = j + 1;
        p = quad.corner[0];
        for (; k < 4;) {
            float a = (float)(j + k / 2) * 6.28318f * (1.0f / RING_PIECES) - 3.14159f;
            p[0] = FastCos(a) * vars->ring_radius;
            p[1] = FastSin(a) * vars->ring_radius;
            p[2] = 0.0f;
            if (k++ & 1) {
                p[2] = novalis_teleporter_ring_center_z + half_height + p[2];
            } else {
                p[2] = novalis_teleporter_ring_center_z - half_height + p[2];
            }
            p[3] = 1.0f;
            p += 4;
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

/* Hides the teleporter and its parts; the hero can go through it. */
void hide_teleporter_and_children(Moby *moby) {
    Moby **part = ((TeleporterVars *)moby->pvars)->parts;
    int i;
    moby->collision = 0;
    moby->flags |= MOBY_HIDDEN;
    moby->visible = 0;
    for (i = TELEPORTER_PARTS - 1; i >= 0; i--, part++) {
        if (*part != 0) {
            (*part)->flags |= MOBY_HIDDEN;
            (*part)->visible = 0;
        }
    }
}
/* Shows the teleporter and its parts again.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002f6328.c, FUN_L01_00309838. */
void show_teleporter_and_children(Moby *moby) {
    MobyClass *pclass = moby->pclass;
    Moby **part;
    s32 i;
    s8 one;
    part = ((TeleporterVars *)moby->pvars)->parts;
    moby->collision = pclass->collision;
    moby->flags &= ~MOBY_HIDDEN;
    moby->visible = 1;
    one = 1;
    for (i = TELEPORTER_PARTS - 1; i >= 0; i--) {
        if (*part != 0) {
            (*part)->flags &= 0xFFFF & ~MOBY_HIDDEN;
            (*part)->visible = one;
        }
        part++;
    }
}
/* ---- Light that changes its colour (1504) */

typedef struct FlickeringLightVars {
    Vec4 colors[4]; /* 0x00 red, green and blue; 1/256 in the level, then 1 is full */
    Vec4 color; /* 0x40 now */
    s32 shortest; /* 0x50 frames from one colour to the next */
    s32 longest; /* 0x54 */
    s32 color_count; /* 0x58 */
    f32 seen_from; /* 0x5C it is only on when the camera is nearer than this */
    f32 radius; /* 0x60 how far it shines */
    u8 pad64[4];
    s32 light; /* 0x68 number of the point light it has, -1 none */
    s32 timer; /* 0x6C frames until the next colour */
    s32 period; /* 0x70 what it started with */
    s32 from; /* 0x74 colours */
    s32 to; /* 0x78 */
    s32 falling; /* 0x7C 1: the second half of the wave, every second time */
    s32 volume; /* 0x80 it is only on when the camera is in this box, -1 none */
    s32 owner; /* 0x84 number of a moby: the light goes when that one is gone, -1 none */
} FlickeringLightVars;

extern PointLight novalis_point_lights[];

enum FlickeringLightState { FLICKERING_LIGHT_STARTS = 0, FLICKERING_LIGHT_WORKS = 1 };

/* A point light that goes from one of its colours to another one, picked at random, in a time that is random too. It
   gets dark in the last quarter of the distance from which it is seen. */
void flickering_point_light_update(Moby *m) {
    int state = m->state;
    FlickeringLightVars *vars = (FlickeringLightVars *)m->pvars;
    int i;
    int period;
    int next;
    int slot;
    float distance;
    float active;
    float phase;
    float blend;
    float fade_start;
    Vec4 first;
    Vec4 second;

    switch (state) {
        case FLICKERING_LIGHT_STARTS:
            if (vars->color_count < 2) {
                DeleteMoby(m);
                return;
            }
            {
                int i;
                for (i = 0; i < vars->color_count; i++) {
                    float *color = ((float *)vars) + i * 4;
                    color[0] *= 1.0f / 256.0f;
                    color[1] *= 1.0f / 256.0f;
                    color[2] *= 1.0f / 256.0f;
                    color[3] *= 1.0f / 256.0f;
                }
            }
            vars->light = -1;
            if (m->update_dist < truncate_float_to_s32(vars->seen_from) + 4)
                m->update_dist = truncate_float_to_s32(vars->seen_from) + 4;
            m->state = FLICKERING_LIGHT_WORKS;
            return;
        case FLICKERING_LIGHT_WORKS:
            break;
        default:
            return;
    }

    distance = vec_distance_xy(&m->pos, novalis_camera_pos);
    active = distance < vars->seen_from ? 1.0f : 0.0f;
    if (active != 0.0f && vars->volume != -1) {
        if (!is_point_in_cuboid(novalis_camera_pos, vars->volume))
            active = 0.0f;
    }
    i = vars->owner;
    if (i != -1 && (signed char)novalis_mobys[i].state < 0) {
        slot = vars->light;
        if (slot != -1)
            release_point_light_slot(slot);
        DeleteMoby(m);
        return;
    }
    if (active != 0.0f) {

        if (fast_dec_timer(&vars->timer)) {
            period = random_int_between(vars->shortest, vars->longest);
            vars->from = vars->to;
            vars->period = period;
            vars->timer = period;
            next = random_int_between(1, vars->color_count - 1);
            i = (vars->to + next) % vars->color_count;
            vars->falling = vars->falling == 0;
            vars->to = i;
        }
        phase = IntToFloat(vars->period - vars->timer);
        phase = phase / IntToFloat(vars->period);
        phase *= DEG(180);
        blend = phase * 0.5f;
        if (vars->falling != 0)
            blend += DEG(90);
        blend = FastSin(blend);

        if (vars->falling != 0) {
            first.q = ((Vec4 *)vars)[vars->to].q;
            second.q = ((Vec4 *)vars)[vars->from].q;
            interpolate_vector(&vars->color, &first, &second, blend);
        } else {
            first.q = ((Vec4 *)vars)[vars->from].q;
            second.q = ((Vec4 *)vars)[vars->to].q;
            interpolate_vector(&vars->color, &first, &second, blend);
        }
        fade_start = vars->seen_from * 0.75f;
        {
            float fade_length = vars->seen_from - fade_start;
            if (fade_start < distance) {
                float fade = (distance - fade_start) / fade_length;
                qzero(&first);
                second.q = vars->color.q;
                interpolate_vector(&vars->color, &second, &first, fade);
            }
        }
        slot = vars->light;
        if (slot == -1) {
            slot = allocate_float_color_point_light_slot(&m->pos, vars->radius, vars->color.f[3], vars->color.f[0],
                                                         vars->color.f[1], vars->color.f[2]);
            vars->light = slot;
            return;
        }
        {
            PointLight *light = novalis_point_lights + slot;
            qcopy(&light->pos, &m->pos);
            light->pos.w = vars->radius;
            qcopy(light, &vars->color);
        }
    } else {
        slot = vars->light;
        if (slot != -1) {
            release_point_light_slot(slot);
            vars->light = -1;
        }
    }
}
/* ---- Glow of a burning piece */

extern Vec4 burning_piece_glow_corners[4];
extern Vec4 hero_gravity_dir[];
extern f32 burning_piece_glow_offset_x SDATA(burning_piece_glow_offset_x);
extern f32 burning_piece_glow_offset_z SDATA(burning_piece_glow_offset_z);
extern s64 GetEffectTex_v(s32) __asm__("func_001F4868");

/* Draws a glow that looks at the camera, a bit away from the moby (burning_piece_update of Novalis, for the pieces of
   ships). It has its place from the first and the third axis of the moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/0030b618.c, FUN_L01_0030bfa8. */
void draw_burning_piece_glow(Moby *m) {
    struct {
        CornerQuad quad;
        Vec4 src_corner[4];
        struct {
            Vec4 mat0, mat1, mat2, point, partial, offset;
        } basis;
    } local;
    Vec4 *dst;
    Vec4 *src;
    Vec4 *basis;
    s32 i;
    f32 one;
    VecQuad q0, q1, q2, q3;

    i = 3;
    one = 1.0f;
    q0 = burning_piece_glow_corners[0].q;
    q1 = burning_piece_glow_corners[1].q;
    q2 = burning_piece_glow_corners[2].q;
    q3 = burning_piece_glow_corners[3].q;
    local.src_corner[0].q = q0;
    local.src_corner[1].q = q1;
    local.src_corner[2].q = q2;
    local.src_corner[3].q = q3;
    local.quad.tex0 = GetEffectTex_v(11);
    local.quad.alpha = GS_BLEND_ADD | (0x80L << 32);
    local.quad.tex1 = GS_TEX1_SMOOTH;
    local.quad.clamp = 5;
    *(s32 *)&local.quad.uv[0][0] = 0;
    *(s32 *)&local.quad.uv[0][1] = 0;
    *(s32 *)&local.quad.uv[1][0] = 0;
    local.quad.uv[1][1] = one;
    local.quad.uv[2][0] = one;
    *(s32 *)&local.quad.uv[2][1] = 0;
    local.quad.uv[3][0] = one;
    local.quad.uv[3][1] = one;

    FastVecScale(&local.basis.offset, &m->rot_row0, (burning_piece_glow_offset_x));
    FastVecScale(&local.basis.partial, &m->rot_row2, (burning_piece_glow_offset_z));
    FastVecAdd(&local.basis.offset, &local.basis.offset, &local.basis.partial);
    src = &local.basis.mat0;
    FastVecAdd(&local.basis.point, &local.basis.offset, &m->pos);
    FastVecSub(src, novalis_camera_pos, &local.basis.point);
    vec_scale_to_length(src, src, one);
    dst = &local.basis.mat1;
    FastVecCross(dst, src, hero_gravity_dir);
    vec_scale_to_length(dst, dst, -1.0f);
    FastVecCross(&local.basis.mat2, dst, src);
    basis = src;

    local.quad.color[3] = 0x202020FF;
    local.quad.color[2] = 0x202020FF;
    local.quad.color[1] = 0x202020FF;
    local.quad.color[0] = 0x202020FF;
    src = local.src_corner;
    dst = local.quad.corner;
    do {
        FastVecScale(dst, src, 0.4f);
        src++;
        transform_vector(dst, dst, basis);
        dst++;
        i--;
    } while (i >= 0);
    draw_world_quad(&local.quad, 0, 0);
}

/* ---- Shot of the helper of the Sonic Summoner (1633) */

#define SHOT_LIFE_TICKS 35

typedef struct SandmouseShotVars {
    f32 yaw_vel; /* 0x00 */
    f32 pitch_vel; /* 0x04 */
    f32 target_yaw; /* 0x08 it turns to this way */
    f32 target_pitch; /* 0x0C */
    Moby *owner; /* 0x10 */
    s16 life; /* 0x14 frames left */
    s16 life_max; /* 0x16 */
} SandmouseShotVars;
/* Fires a shot from `pos_`. It starts in the direction start_yaw and start_pitch and turns to target_yaw and
   target_pitch. */
char *spawn_sandmouse_projectile(char *owner, char *pos_, float target_yaw, float target_pitch, float start_yaw,
                                 float start_pitch) {
    VecQuad pos;
    char *pos_ptr = (char *)&pos;
    Moby *shot;
    pos = *(VecQuad *)pos_;
    shot = (Moby *)CreateMoby(MOBY_CLASS_SANDMOUSE_SHOT);
    if (shot) {
        SandmouseShotVars *e = (SandmouseShotVars *)shot->pvars;
        int t;
        e->owner = (Moby *)owner;
        shot->update_dist = 255;
        shot->draw_dist = 127;
        shot->visible = 1;
        *(long *)&shot->light = *(long *)&((Moby *)owner)->light;
        shot->rot.y = start_pitch;
        shot->rot.z = start_yaw;
        *(int *)&shot->rot.x = 0;
        qcopy(&shot->pos, pos_ptr);
        e->target_yaw = target_yaw;
        e->target_pitch = target_pitch;
        *(int *)&e->yaw_vel = 0;
        *(int *)&e->pitch_vel = 0;
        t = scale_ticks(SHOT_LIFE_TICKS);
        e->life = t;
        e->life_max = t;
        shot->alpha = 64;
        shot->flags |= MOBY_BLENDS_ADD | 0x800;
        shot->scale = shot->scale * 0.5f;
    }
    return (char *)shot;
}
extern f32 frame_scale MACRO_ADDR;
extern f32 g_frame_time_sq MACRO_ADDR;
extern f32 SpringTurn(f32 *, f32, f32, f32, f32, f32);
extern Vec4 novalis_coll_hit_point;

/* The shot grows to its full size, turns softly to its target direction and flies 40 per second. It ends after 35
   ticks, at the first thing that it hits, or 64 from the camera. Water does not stop it, but it goes out in 3 ticks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/0030b618.c, FUN_L01_0030c9a8. */
void sandmouse_shot_update(Moby *m) {
    SandmouseShotVars *vars = (SandmouseShotVars *)m->pvars;
    f32 *pos;
    Vec4 old_pos;
    Vec4 offset;
    HitInfo hit;
    f32 desired_yaw, desired_pitch;
    f32 pitch_k, pitch_d, pitch_max;
    f32 full_scale = m->pclass->scale;

    if (m->scale < full_scale)
        m->scale += frame_scale * 0.21f * full_scale;

    /* In the first frame it goes straight on. */
    if (vars->life < scale_ticks(SHOT_LIFE_TICKS) - scale_ticks(1)) {
        desired_yaw = vars->target_yaw;
        desired_pitch = vars->target_pitch;
    } else {
        desired_yaw = m->rot.z;
        desired_pitch = m->rot.y;
    }
    pos = &m->pos.x;
    desired_yaw = SpringTurn(&vars->yaw_vel, m->rot.z, desired_yaw, g_frame_time_sq * DEG(270),
                             g_frame_time_sq * DEG(180), g_frame_time * DEG(180));
    pitch_d = g_frame_time_sq * DEG(180);
    pitch_k = g_frame_time_sq * DEG(270);
    pitch_max = g_frame_time * DEG(180);
    m->rot.z = desired_yaw;
    {
        f32 pitch_result = SpringTurn(&vars->pitch_vel, m->rot.y, desired_pitch, pitch_k, pitch_d, pitch_max);
        pitch_max = g_frame_time * 40.0f;
        m->rot.y = pitch_result;
        BuildSphericalOffset(offset.f, pitch_max, m->rot.z, -pitch_result);
    }
    qcopy(&old_pos, pos);
    FastVecAdd(pos, pos, &offset);
    if (m->pos.x < 2.0f || m->pos.x > 1021.0f || m->pos.y < 2.0f || m->pos.y > 1021.0f || m->pos.z < 2.0f ||
        m->pos.z > 1021.0f || m->pos.x < 0.0f || m->pos.y < 0.0f || m->pos.z < 0.0f ||
        vec_distance_xy(pos, novalis_camera_pos) > 64.0f) {
        DeleteMoby(m);
        return;
    }
    hit.source = m;
    hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
    hit.damage = 0.5f;
    hit.has_push = 1;
    FastVecSub(&hit.push, pos, hero_pos_r);
    vec_set_length_xy(&hit.push, &hit.push, 1.0f);
    hit.push.f[2] = 1.0f;
    hit.push.f[3] = HIT_PUSH_MARK;
    hit.kind = HIT_KIND_SHOT;
    hit.strength = 1;
    hit.source_class = (u16)m->oclass;
    if (FastDecTimer(&vars->life)) {
        DeleteMoby(m);
        return;
    }
    {
        if (!coll_line(&old_pos, pos, 0, vars->owner, &hit))
            return;
        if (CollType() == GROUND_WATER) {
            if (vars->life > scale_ticks(3))
                vars->life = scale_ticks(3);
            return;
        }
        qcopy(pos, &novalis_coll_hit_point);
    }
    DeleteMoby(m);
}


/* ---- Sandmouse (1818): the helper that the Sonic Summoner calls. The sand mouse (437) in water_pool_and_sand_mouse.c
   is another one of the same sort. */

enum SandmouseState {
    SANDMOUSE_STARTS = 0,
    SANDMOUSE_HIDES = 1, /* in its house, until the hero calls it */
    SANDMOUSE_WAITS_FOR_DOOR = 2,
    SANDMOUSE_COMES = 3, /* to the hero */
    SANDMOUSE_ARRIVES = 4,
    SANDMOUSE_FOLLOWS = 5, /* and shoots */
    SANDMOUSE_FADES = 6,
    SANDMOUSE_GOES_HOME = 7,
    SANDMOUSE_OFF = 8
};

enum SandmouseAnim {
    SANDMOUSE_ANIM_STAND = 0,
    SANDMOUSE_ANIM_FLY = 1, /* played at a speed that is a bit random */
    SANDMOUSE_ANIM_WAIT = 2
};

/* Moby.command of it while it flies */
enum SandmouseCommand { SANDMOUSE_TURNS = 0 /* on the spot */, SANDMOUSE_FLIES = 2 };

#define SANDMOUSE_FAR 1.3f /* from the hero: it flies after them */
#define SANDMOUSE_TOO_NEAR 1.1f

typedef struct SandmouseVars {
    Vec4 goal; /* 0x00 the place it goes to */
    Vec4 velocity; /* 0x10 per frame */
    Vec4 start; /* 0x20 */
    Vec4 home; /* 0x30 */
    s32 call_volume; /* 0x40 the hero can call it inside this box */
    u8 pad_44[4];
    s32 house; /* 0x48 number of the moby, -1 none */
    u8 pad_4C[4];
    s16 stuck_frames; /* 0x50 */
    s16 timer; /* 0x52 */
    s16 fire_timer; /* 0x54 until the next shot */
    u8 barrel; /* 0x56 0 or 1: the side that shoots next */
    u8 pad_57;
    s32 follow_timer; /* 0x58 */
    s32 shots; /* 0x5C fired */
    Moby *enemy; /* 0x60 what it shoots at, 0 none */
    s32 voice; /* 0x64 row of voice_pool of its sound, -1 none */
    u8 pad_68[8];
    Vec4 eyes[2]; /* 0x70 */
    Manip head; /* 0x90 for CHEAT_BIG_HEAD_NPCS */
} SandmouseVars;

/* The goal of the sandmouse: beside, above and a bit higher than the hero. */
void compute_sandmouse_follow_goal(void *unused, SandmouseVars *vars) {
    float side[4];
    float up[4];
    struct Hero *g = &g_hero;
    vec_scale_to_length(side, &g->moby->rot_row1, 1.1f);
    vec_scale_to_length(up, &g->moby->rot_row2, 1.0f);
    FastVecAdd(&vars->goal, side, up);
    FastVecAdd(&vars->goal, &vars->goal, &g->motion.pos);
    vars->goal.f[2] = vars->goal.f[2] + 1.0f;
}
extern Moby *novalis_active_mobies[];
extern char novalis_coll_hit_r[] __asm__("D_L01_00174340");
extern void *get_moby_target_info_lvl(void *);
extern float sandmouse_projectile_target_range_gp SDATA(sandmouse_projectile_target_range_gp);
extern float sandmouse_projectile_target_yaw_limit_degrees_gp SDATA(sandmouse_projectile_target_yaw_limit_degrees_gp);
extern float sandmouse_projectile_target_pitch_limit_degrees_gp
    SDATA(sandmouse_projectile_target_pitch_limit_degrees_gp);
extern float sandmouse_projectile_spawn_offset_distance_gp SDATA(sandmouse_projectile_spawn_offset_distance_gp);
extern float sandmouse_projectile_fallback_aim_height_gp SDATA(sandmouse_projectile_fallback_aim_height_gp);
extern int sandmouse_fire_interval SDATA(sandmouse_fire_interval);
extern Vec4 hero_pos;

/* The creature that the sandmouse shoots at: the one that is best by the two angles from the way it looks (squared)
   times the root of its distance. `yawMax` and `pitchMax` are how far from there it may be, or the two near ones
   when it is nearer than `near`. Only other creatures may be between them. */
void *select_sandmouse_projectile_target(void *moby, void *from, void *reference_rotation, float yawMax, float pitchMax,
                                         float range, float near, float nearYaw, float nearPitch) {
    float tp[4];
    struct Moby *best = 0;
    float bestScore = 1.0e9f;
    s32 i;
    struct Moby *candidate_moby;

    for (i = 0; (candidate_moby = novalis_active_mobies[i]) != 0; i++) {
        CollisionHit *collision_hit = (CollisionHit *)novalis_coll_hit_r;
        Hero *hero_ptr = &g_hero;
        f32 *hp;
        s32 candidate_target_kind;
        f32 candidate_distance, score, pitch_error_squared;

        if (candidate_moby->draw_dist == 0)
            continue;
        hp = get_moby_target_info_lvl(candidate_moby);
        if (candidate_moby == 0 || candidate_moby->pclass == 0)
            continue;
        candidate_target_kind = candidate_moby->pclass->type;
        if (candidate_target_kind != MOBY_TYPE_CREATURE || hp == 0 || !(0.0f < *hp))
            continue;
        candidate_distance = fast_vec_dist(from, &candidate_moby->pos);
        if (!(candidate_distance < range))
            continue;
        qcopy(tp, &candidate_moby->pos);
        tp[2] += 0.4f;
        score = FastDiffRots(((f32 *)reference_rotation)[2],
                             fast_atan2(tp[0] - ((f32 *)from)[0], tp[1] - ((f32 *)from)[1]));
        score = score * score;
        if (!(score < yawMax * yawMax)) {
            if (!(candidate_distance < near) || !(score < nearYaw * nearYaw))
                continue;
        }
        pitch_error_squared =
            FastDiffRots(((f32 *)reference_rotation)[1], fast_atan2(candidate_distance, tp[2] - ((f32 *)from)[2]));
        pitch_error_squared = pitch_error_squared * pitch_error_squared;
        if (!(pitch_error_squared < pitchMax * pitchMax)) {
            if (!(candidate_distance < near) || !(pitch_error_squared < nearPitch * nearPitch))
                continue;
        }
        score *= pitch_error_squared;
        score *= square_root(fast_vec_dist(from, tp));
        if (!(score < bestScore))
            continue;
        if (coll_line(from, tp, 0, moby, 0)) {
            struct Moby *hit = (struct Moby *)collision_hit->moby;
            if (hit == 0 || hit == hero_ptr->moby || hit == 0 || hit->pclass == 0 ||
                hit->pclass->type != candidate_target_kind) {
                continue;
            }
        }
        bestScore = score;
        best = candidate_moby;
    }
    return best;
}

/* The sandmouse looks for an enemy, then waits a few ticks after each shot. It shoots at it when it flies high
   enough above the hero and faces it within 30 degrees. The shots come from its two sides in turn. Not in a scene.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_0030b618.c, FUN_L01_0030d5f0. */
void try_fire_sandmouse_projectile(Moby *moby, SandmouseVars *vars) {
    Vec4 muzzle;
    Vec4 aim;
    Vec4 toward;
    Moby *enemy;
    float yaw, pitch, start_yaw, start_pitch, t, dist;

    if (FastDecTimer(&vars->fire_timer) == 0)
        return;
    moby_point_position(moby, (vars->barrel & 1) + 1, &muzzle);
    vars->barrel = vars->barrel ^ 1;
    enemy = select_sandmouse_projectile_target(moby, &muzzle, &moby->rot,
                                               (sandmouse_projectile_target_yaw_limit_degrees_gp)*DEG_TO_RAD,
                                               (sandmouse_projectile_target_pitch_limit_degrees_gp)*DEG_TO_RAD,
                                               (sandmouse_projectile_target_range_gp), 2.0f, DEG(180), DEG(180));
    if (enemy != 0) {
        vars->enemy = enemy;
        if (hero_pos.f[2] + 1.1f < moby->pos.z) {
            t = fast_atan2(enemy->pos.x - moby->pos.x, enemy->pos.y - moby->pos.y);
            if (FastDiffRots(moby->rot.z, t) < DEG(30)) {
                if ((*(int *)&novalis_game_mode) != GAME_MODE_CUTSCENE) {
                    MobyTargetInfo *info;
                    qcopy(&aim, &enemy->pos);
                    info = get_moby_target_info_lvl(enemy);
                    if (info != 0)
                        aim.f[2] = aim.f[2] + info->aim_height;
                    else
                        aim.f[2] = aim.f[2] + (sandmouse_projectile_fallback_aim_height_gp);
                    FastVecSub(&toward, &aim, &muzzle);
                    vec_scale_to_length(&toward, &toward, (sandmouse_projectile_spawn_offset_distance_gp));
                    FastVecAdd(&muzzle, &muzzle, &toward);
                    yaw = fast_atan2(aim.f[0] - muzzle.f[0], aim.f[1] - muzzle.f[1]);
                    dist = vec_distance_xy(&muzzle, &aim);
                    pitch = -fast_atan2(dist, aim.f[2] - muzzle.f[2]);
                    start_yaw = fast_atan2(aim.f[0] - muzzle.f[0], aim.f[1] - muzzle.f[1]);
                    dist = vec_distance_xy(&muzzle, &aim);
                    start_pitch = -fast_atan2(dist, aim.f[2] - muzzle.f[2]);
                    spawn_sandmouse_projectile(moby, &muzzle, yaw, pitch, start_yaw, start_pitch);
                    Moby_PlaySound(0, 0, moby);
                    vars->fire_timer = scale_ticks((sandmouse_fire_interval));
                    vars->shots = vars->shots + 1;
                }
            }
        }
    } else {
        *(int *)&vars->enemy = 0;
    }
}
extern SandMouseWalk sand_mouse_move_ctl_r __asm__("D_L01_001DEE08");
extern f32 sand_mouse_move_ctl_turn_vel_r __asm__("D_L01_001DEE1C");
extern f32 sandmouse_target_yaw_spring_strength_degrees_gp SDATA(sandmouse_target_yaw_spring_strength_degrees_gp);
extern f32 sandmouse_target_yaw_damping_degrees_gp SDATA(sandmouse_target_yaw_damping_degrees_gp);
extern f32 sandmouse_target_yaw_turn_limit_degrees_gp SDATA(sandmouse_target_yaw_turn_limit_degrees_gp);
extern f32 sandmouse_roll_per_turn_gp SDATA(sandmouse_roll_per_turn);
extern f32 sandmouse_hover_velocity_to_rotation_y_scale_gp SDATA(sandmouse_hover_velocity_to_rotation_y_scale_gp);
extern f32 sandmouse_hover_rotation_x_blend_factor_gp SDATA(sandmouse_hover_rotation_x_blend_factor_gp);
extern f32 sandmouse_hover_rotation_y_blend_factor_gp SDATA(sandmouse_hover_rotation_y_blend_factor_gp);

extern void MobySpringTurn_r(struct Moby *, f32 *, f32, f32, f32, f32) __asm__("func_L00_002592B0");
extern s32 move_moby_with_collision_integer_radius(struct Moby *, Vec4 *, f32, f32, s32, s32);
extern f32 normalize_angle(f32);

/* Moves the flying sandmouse to its goal and turns it to its enemy, or else to the goal. It pushes itself away from
   the hero when it is too near, leans with its speed and turn, and when it is stuck out of sight it jumps to the goal.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/0030b618.c, FUN_L01_0030d880. */
void update_sandmouse_hover_movement(struct Moby *m, SandmouseVars *vars) {
    Vec4 v;
    f32 d; /* distance to the hero */
    f32 k;
    f32 ang;
    f32 len;
    s32 hit;
    s16 n;
    SandMouseWalk *walk;

    FastVecSub(&v, vars, &m->pos);
    if (m->state == SANDMOUSE_FADES) {
        d = vec_distance_xy(&m->pos, &vars->home);
    } else {
        d = vec_distance_xy(&m->pos, &g_hero_r.motion.pos);
    }
    vec_distance_xy(&m->pos, vars);
    switch (m->command) {
        case SANDMOUSE_TURNS:
            ang = fast_atan2(vars->goal.f[0] - m->pos.x, vars->goal.f[1] - m->pos.y);
            MobySpringTurn_r(m, &sand_mouse_move_ctl_turn_vel_r, ang, g_frame_time_sq_r * DEG(360),
                             g_frame_time_sq_r * DEG(180), g_frame_time_r * DEG(660));
            if (SANDMOUSE_FAR < d) {
                m->command = SANDMOUSE_FLIES;
            }
            break;
        case SANDMOUSE_FLIES:
            if (vars->enemy == 0) {
                ang = fast_atan2(vars->goal.f[0] - m->pos.x, vars->goal.f[1] - m->pos.y);
                MobySpringTurn_r(m, &sand_mouse_move_ctl_turn_vel_r, ang, g_frame_time_sq_r * DEG(360),
                                 g_frame_time_sq_r * DEG(180), g_frame_time_r * DEG(660));
            } else {
                ang = fast_atan2(vars->enemy->pos.x - m->pos.x, vars->enemy->pos.y - m->pos.y);
                MobySpringTurn_r(m, &sand_mouse_move_ctl_turn_vel_r, ang,
                                 sandmouse_target_yaw_spring_strength_degrees_gp * DEG_TO_RAD * g_frame_time_sq_r,
                                 sandmouse_target_yaw_damping_degrees_gp * DEG_TO_RAD * g_frame_time_sq_r,
                                 sandmouse_target_yaw_turn_limit_degrees_gp * DEG_TO_RAD * g_frame_time_r);
            }
            FastVecScale(&v, &v, frame_scale * 0.04f);
            FastVecSub(&v, &v, &vars->velocity);
            if (SANDMOUSE_FAR < d) {
                FastVecScale(&v, &v, g_frame_scale_sq_r * 0.13f);
            } else {
                FastVecScale(&v, &v, g_frame_scale_sq_r * 0.25f);
            }
            v.f[2] *= frame_scale * -0.100000024f + 1.0f;
            FastVecAdd(&vars->velocity, &vars->velocity, &v);
            if (m->state == SANDMOUSE_FADES) {
                clamp_vec_length(&vars->velocity, &vars->velocity, g_frame_time_r * 2.7f);
            }
            walk = &sand_mouse_move_ctl_r;
            hit = move_moby_with_collision_integer_radius(m, &vars->velocity, 1.0f, walk->walk.pos_height,
                                                          walk->walk.radius, 0);
            len = FastVecLength(&vars->velocity);
            if (hit == 0) {
                vars->stuck_frames = 0;
            } else if (len < 0.005f) {
                n = ++vars->stuck_frames;
                if (scale_ticks(20) < n && m->visible == 0) {
                    qcopy(&m->pos, vars);
                    vars->stuck_frames = 0;
                }
            }
            if (d < SANDMOUSE_TOO_NEAR) {
                k = SANDMOUSE_TOO_NEAR - d;
                ang = fast_atan2(g_hero_r.motion.pos.f[0] - m->pos.x, g_hero_r.motion.pos.f[1] - m->pos.y);
                vars->velocity.f[0] -= k * FastCos(ang) * (g_frame_scale_sq_r * 0.1f);
                vars->velocity.f[1] -= k * FastSin(ang) * (g_frame_scale_sq_r * 0.1f);
            }
            break;
        default:
            m->command = SANDMOUSE_TURNS;
            if (SANDMOUSE_FAR < d) {
                m->command = SANDMOUSE_FLIES;
            }
            break;
    }
    walk = &sand_mouse_move_ctl_r;
    m->rot.x += (normalize_angle(walk->walk.turn_velocity * sandmouse_roll_per_turn_gp) - m->rot.x) *
                sandmouse_hover_rotation_x_blend_factor_gp;
    m->rot.y +=
        (normalize_angle(FastVecLength(&vars->velocity) * sandmouse_hover_velocity_to_rotation_y_scale_gp) - m->rot.y) *
        sandmouse_hover_rotation_y_blend_factor_gp;
}

extern char sandmouse_first_particle_config, sandmouse_second_particle_config, sandmouse_third_particle_config;

/* Sparks that fall from the flying sandmouse, of three sorts. */
void emit_sandmouse_particles(Moby *m) {
    if (m->visible != 0) {
        float place[4];
        float vel[4];
        float down[4];
        *(VecQuad *)down = 0;
        down[2] = -(random_float_between(1.0f, 2.0f) * g_frame_time);
        *(VecQuad *)vel = *(VecQuad *)down;
        moby_point_position(m, 0, place);
        spawn_spark_on_moby_particle(m, place, vel, &sandmouse_first_particle_config, 1);
        spawn_spark_on_moby_particle(m, place, vel, &sandmouse_second_particle_config, 1);
        spawn_spark_on_moby_particle(m, place, vel, &sandmouse_third_particle_config, 1);
    }
}

/* Draws the light of the two eyes. */
void draw_sandmouse_eyes(Moby *moby) {
    SandmouseVars *vars = (SandmouseVars *)moby->pvars;
    char *eye = (char *)vars->eyes;
    int i;
    for (i = 1; i >= 0; i--) {
        draw_glow_facing_camera(eye, 0x2528AA28, 0.1f, 0.08f);
        eye += sizeof(Vec4);
    }
}

/* Finds the places of the eyes (points 3 and 4 of the model), and has their light drawn. */
void update_sandmouse_eyes(Moby *moby) {
    SandmouseVars *vars = (SandmouseVars *)moby->pvars;
    char *eye = (char *)vars->eyes;
    int i;
    for (i = 0; i < 2; i++) {
        moby_point_position(moby, i + 3, eye);
        eye += sizeof(Vec4);
    }
    AddDrawCallback(draw_sandmouse_eyes, moby);
}
extern SandMouseWalk sand_mouse_move_ctl;
extern f32 sand_mouse_move_ctl_turn_vel;
extern char sandmouse_collected_msg[];
extern char sandmouse_no_link_msg[];
extern unsigned char gHaveHeliPack[];
extern int sandmouse_follow_duration_frames_gp SDATA(sandmouse_follow_duration_frames_gp);
extern int sandmouse_projectile_count_limit_gp SDATA(sandmouse_projectile_count_limit_gp);
extern int sandmouse_fade_duration_frames_gp SDATA(sandmouse_fade_duration_frames_gp);
extern int sandmouse_fade_particle_min_lifetime_gp SDATA(sandmouse_fade_particle_min_lifetime_gp);
extern int sandmouse_fade_particle_max_lifetime_gp SDATA(sandmouse_fade_particle_max_lifetime_gp);
extern f32 sandmouse_fade_particle_position_offset_distance_gp
    SDATA(sandmouse_fade_particle_position_offset_distance_gp);
extern f32 sandmouse_fade_particle_min_size_gp SDATA(sandmouse_fade_particle_min_size_gp);
extern f32 sandmouse_fade_particle_max_size_gp SDATA(sandmouse_fade_particle_max_size_gp);
extern int sandmouse_fade_particle_color_high_byte_gp SDATA(sandmouse_fade_particle_color_high_byte_gp);
extern f32 sandmouse_dust_accel SDATA(sandmouse_dust_accel);

extern void MobySpringTurn(void *, f32, void *, f32, f32, f32);
extern int walk_moby_to_place(void *, void *, void *, void *);
extern void add_ground_shadow(void *, f32);

extern void set_hero_animation_v(f32, int, int) __asm__("func_L00_00232C10");

extern void add_random_offset_to_vector_xyz(void *, f32);

extern Moby *sandmouse_grab_moby;
extern int g_current_level_index MACRO_ADDR;
extern Camera *novalis_current_camera;

#define HOUSE (novalis_mobys + vars->house)
#define BIG_HEAD_SCALE 2.1f

/* The helper of the Sonic Summoner. When the hero uses it near its house, the house opens, the sandmouse flies to them
   and the hero waits for it. Then it follows them and shoots at enemies, until its time or its shots are used up or the
   hero does something else; then it fades away and is at home again. The house looks at the hero, or at the sandmouse
   once that follows them. */
void sandmouse_update(Moby *m) {
    SandmouseVars *vars;
    f32 ang;
    int dv;
    s16 t;
    if (m == 0)
        return;
    vars = (SandmouseVars *)m->pvars;
    if (vars == 0)
        return;
    if (vars->house != -1) {
        if (m->state >= SANDMOUSE_FOLLOWS) {
            ((SandMouseHouseVars *)HOUSE->pvars)->yaw = fast_atan2(m->pos.x - HOUSE->pos.x, m->pos.y - HOUSE->pos.y);
        } else {
            struct Hero *hero = &g_hero;
            ((SandMouseHouseVars *)HOUSE->pvars)->yaw =
                fast_atan2(hero->motion.pos.f[0] - HOUSE->pos.x, hero->motion.pos.f[1] - HOUSE->pos.y);
        }
        if (vars->house != -1) {
            HOUSE->collision = 0;
        }
    }
    if (m->state >= SANDMOUSE_COMES) {
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
            if (vars->head.attached == 0) {
                AttachManipulator(m, 5, &vars->head);
            }
            vars->head.scale.f[0] = BIG_HEAD_SCALE;
            vars->head.scale.f[1] = BIG_HEAD_SCALE;
            vars->head.scale.f[2] = BIG_HEAD_SCALE;
        } else if (vars->head.attached != 0) {
            DetachManipulator(m, &vars->head);
        }
        update_sandmouse_eyes(m);
    }
    switch (m->state) {
        case SANDMOUSE_STARTS:
            qzero(vars);
            qzero(&vars->velocity);
            vars->stuck_frames = 0;
            vars->timer = 0;
            if (m->next_seq != SANDMOUSE_ANIM_STAND) {
                MobyBlendAnimation(m, SANDMOUSE_ANIM_STAND, 0, scale_ticks(10));
            }
            m->update_dist = 255;
            m->draw_dist = 255;
            if (vars->house != -1) {
                qcopy(&m->pos, &HOUSE->pos);
                m->pos.z += 0.02f;
                if (novalis_checkpoint_level_state.mobys.killed[(short)m->save_id] != 0 ||
                    (*(int *)(VIA_BASE(level_moby_killed) +
                              (((short)m->save_id >> 5) * 4 + (g_current_level_index << 8))) >>
                     (m->save_id & 0x1F)) &
                        1) {
                    STUB_printf(sandmouse_collected_msg);
                    DeleteMoby(m);
                    return;
                }
            } else {
                STUB_printf(sandmouse_no_link_msg);
                DeleteMoby(m);
                return;
            }
            qcopy(&vars->start, &m->pos);
            qcopy(&vars->home, &m->pos);
            MoveCtl_Init(&sand_mouse_move_ctl);
            sand_mouse_move_ctl.walk.radius = 500;
            sand_mouse_move_ctl.walk.max_step_down = 0.15f;
            sand_mouse_move_ctl.walk.max_step_up = 0.15f;
            sand_mouse_move_ctl.walk.turn_velocity = frame_scale * 0.4f;
            sand_mouse_move_ctl.walk.speed = frame_scale * 0.01f;
            sand_mouse_move_ctl.walk.max_speed = g_frame_time * 2.7f;
            sand_mouse_move_ctl.walk.acceleration = frame_scale * 0.01f;
            sand_mouse_move_ctl.walk.height = 0.3f;
            sand_mouse_move_ctl.walk.pos_height = 0.005f;
            sand_mouse_move_ctl.walk.flags |= WALK_OVER_EDGES;
            sand_mouse_move_ctl.walk.turn_accel = g_frame_time_sq * DEG(360);
            sand_mouse_move_ctl.walk.turn_damping = g_frame_time_sq * DEG(180);
            sand_mouse_move_ctl.walk.turn_max = g_frame_time * DEG(660);
            sand_mouse_move_ctl.walk.walk_timer = scale_ticks(4);
            sand_mouse_move_ctl.walk.walk_angle = DEG(180);
            m->state = SANDMOUSE_HIDES;
            m->draw_dist = 0;
            break;
        case SANDMOUSE_HIDES:
            if (gHaveHeliPack[ITEM_SONIC_SUMMONER - ITEM_HELI_PACK] != 0) {
                struct Hero *h;
                {
                    struct Hero *h1 = &g_hero;
                    if (h1->items[2].item_id != ITEM_SONIC_SUMMONER)
                        break;
                }
                vars->shots = 0;
                vars->follow_timer = scale_ticks(sandmouse_follow_duration_frames_gp);
                if (m->visible != 0) {
                    if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->next_seq != SANDMOUSE_ANIM_WAIT) {
                        MobyBlendAnimation(m, SANDMOUSE_ANIM_WAIT, 0, scale_ticks(10));
                    }
                }
                if (vars->house != -1) {
                    if (is_point_in_cuboid(&g_hero.motion.pos, vars->call_volume)) {
                        HOUSE->command = HOUSE_LOOK_OUT;
                    } else {
                        HOUSE->command = HOUSE_CLOSE;
                    }
                }
                h = &g_hero;
                if (h->items[2].moby != 0) {
                    Vec4 a;
                    Vec4 b;
                    f32 a1;
                    if (h->items[2].item_id != ITEM_SONIC_SUMMONER)
                        break;
                    a1 = fast_atan2(h->motion.pos.f[0] - m->pos.x, h->motion.pos.f[1] - m->pos.y);
                    MobySpringTurn(m, a1, &sand_mouse_move_ctl_turn_vel, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
                    qcopy(&a, &HOUSE->pos);
                    a.f[2] += 0.5f;
                    qcopy(&b, &h->motion.pos);
                    b.f[2] += 0.2f;
                    if (is_point_in_cuboid(&h->motion.pos, vars->call_volume) == 0)
                        break;
                    if (coll_line(&a, &b, 0, m, 0)) {
                        if (novalis_coll_hit_moby != h->moby)
                            break;
                    }
                    compute_sand_mouse_approach_target(m, vars);
                    if (h->items[2].moby != 0 && h->items[2].moby->oclass == MOBY_CLASS_SONIC_SUMMONER &&
                        h->items[2].moby->state != MOBY_FREE && h->items[2].moby->state != MOBY_DELETED) {
                        h->items[2].moby->state = SUMMONER_MOUSE_COMES;
                    }
                    sandmouse_grab_moby = m;
                    l01_HeroEnterMoveState(HERO_STATE_STAND_STILL_31, 0);
                    set_hero_animation_v((float)scale_ticks(6), 0, 0);
                    if (vars->house != -1) {
                        HOUSE->command = HOUSE_OPEN;
                        m->state = SANDMOUSE_WAITS_FOR_DOOR;
                    } else {
                        m->draw_dist = 255;
                        if (m->next_seq != SANDMOUSE_ANIM_STAND) {
                            MobyBlendAnimation(m, SANDMOUSE_ANIM_STAND, 0, scale_ticks(10));
                        }
                        m->state = SANDMOUSE_COMES;
                    }
                }
            }
            break;
        case SANDMOUSE_WAITS_FOR_DOOR:
            if (vars->house != -1) {
                if (HOUSE->state == HOUSE_DOOR_OPEN) {
                    if (m->next_seq != SANDMOUSE_ANIM_STAND) {
                        MobyBlendAnimation(m, SANDMOUSE_ANIM_STAND, 0, scale_ticks(10));
                    }
                    m->state = SANDMOUSE_COMES;
                    vars->timer = 0;
                    m->draw_dist = 255;
                }
            } else {
                vars->timer = 0;
                m->draw_dist = 255;
                if (m->next_seq != SANDMOUSE_ANIM_STAND) {
                    MobyBlendAnimation(m, SANDMOUSE_ANIM_STAND, 0, scale_ticks(20));
                }
                if (vars->voice == -1) {
                    vars->voice = Moby_PlaySound(1, VOICE_LOOPS, (int)m);
                }
                m->state = SANDMOUSE_COMES;
            }
            break;
        case SANDMOUSE_COMES: {
            int r;
            {
                VoicePoolRow *voice = VOICE_ROW(vars->voice);
                if (voice->owner != m || voice->state == VOICE_FREE) {
                    vars->voice = -1;
                    vars->voice = Moby_PlaySound(1, VOICE_LOOPS, (int)m);
                }
            }
            if (0.6f < vec_distance_xy(&m->pos, &vars->home) && vars->timer == 0) {
                sand_mouse_move_ctl.walk.height = 0.7f;
                compute_sandmouse_follow_goal(m, vars);
                update_sandmouse_hover_movement(m, vars);
                r = vars->stuck_frames < 21;
                r = r ? 0 : WALK_BLOCKED;
            } else {
                compute_sand_mouse_approach_target(m, vars);
                ang = fast_atan2(vars->goal.f[0] - m->pos.x, vars->goal.f[1] - m->pos.y);
                MobySpringTurn(m, ang, &sand_mouse_move_ctl.walk.turn_velocity, g_frame_time_sq * DEG(360),
                               g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
                vars->velocity.f[2] = 0;
                r = walk_moby_to_place(m, &sand_mouse_move_ctl, vars, &vars->velocity);
            }
            if ((r & (WALK_BLOCKED | WALK_ARRIVED)) != 0 || fast_vec_dist(&m->pos, vars) < 0.25f) {
                if (m->next_seq != SANDMOUSE_ANIM_WAIT) {
                    MobyBlendAnimation(m, SANDMOUSE_ANIM_WAIT, 0, scale_ticks(10));
                }
                qzero(&vars->velocity);
                m->state = SANDMOUSE_ARRIVES;
                vars->timer = scale_ticks(120);
            }
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (m->next_seq != SANDMOUSE_ANIM_FLY) {
                    MobyBlendAnimation(m, SANDMOUSE_ANIM_FLY, 0, scale_ticks(random_int_between(7, 12)));
                }
                m->anim_speed = random_float_between(0.95f, 1.05f);
            }
            break;
        }
        case SANDMOUSE_ARRIVES: {
            VoicePoolRow *voice = VOICE_ROW(vars->voice);
            if (voice->owner != m || voice->state == VOICE_FREE) {
                vars->voice = -1;
                vars->voice = Moby_PlaySound(1, VOICE_LOOPS, (int)m);
            }
        }
            l01_HeroEnterMoveState(HERO_STATE_IDLE, 1);
            m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            if (vars->house != -1) {
                HOUSE->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            m->state = SANDMOUSE_FOLLOWS;
            break;
        case SANDMOUSE_FOLLOWS: {
            VoicePoolRow *voice = VOICE_ROW(vars->voice);
            if (voice->owner != m || voice->state == VOICE_FREE) {
                vars->voice = -1;
                vars->voice = Moby_PlaySound(1, VOICE_LOOPS, (int)m);
            }
        }
            if (vars->timer == scale_ticks(20) || sandmouse_projectile_count_limit_gp - 5 < vars->shots) {
                if (m->next_seq != SANDMOUSE_ANIM_WAIT) {
                    MobyBlendAnimation(m, SANDMOUSE_ANIM_WAIT, 0, scale_ticks(5));
                }
            } else if (t = vars->timer, scale_ticks(20) < t && (m->anim_flags & MOBY_ANIM_LOOPED)) {
                if (m->next_seq != SANDMOUSE_ANIM_FLY) {
                    MobyBlendAnimation(m, SANDMOUSE_ANIM_FLY, 0, scale_ticks(random_int_between(7, 12)));
                }
                m->anim_speed = random_float_between(0.95f, 1.05f);
            }
            {
                struct Hero *h = &g_hero;
                if (h->items[2].moby != 0 && h->items[2].item_id == ITEM_SONIC_SUMMONER &&
                    h->state.control_mode != HERO_MODE_HOVERBOARD && h->state.control_mode != HERO_MODE_DYING &&
                    h->vehicle_mode == 0 && novalis_current_camera->id != CAMERA_ID_RACE_INTRO &&
                    fast_dec_timer(&vars->follow_timer) == 0 && vars->shots < sandmouse_projectile_count_limit_gp) {
                    compute_sandmouse_follow_goal(m, vars);
                    update_sandmouse_hover_movement(m, vars);
                } else {
                    qzero(&vars->velocity);
                    vars->timer = sandmouse_fade_duration_frames_gp;
                    if (vars->voice != -1) {
                        VoicePoolRow *voice = VOICE_ROW(vars->voice);
                        if (voice->owner == m && voice->state != VOICE_FREE) {
                            Sound_StopSlot(vars->voice);
                        }
                    }
                    vars->voice = -1;
                    Moby_PlaySound(2, 0, (int)m);
                    m->state = SANDMOUSE_FADES;
                    if (vars->house != -1) {
                        HOUSE->command = HOUSE_OPEN;
                    }
                }
            }
            try_fire_sandmouse_projectile(m, vars);
            break;
        case SANDMOUSE_FADES:
            if (vars->voice != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->voice);
                if (voice->owner == m && voice->state != VOICE_FREE) {
                    Sound_StopSlot(vars->voice);
                }
            }
            vars->voice = -1;
            if (FastDecTimer(&vars->timer) != 0) {
                m->alpha = 128;
                qcopy(&m->pos, &vars->home);
                qcopy(vars, &vars->home);
                qzero(&vars->velocity);
                m->state = SANDMOUSE_GOES_HOME;
                m->flags &= ~MOBY_BLENDS_ADD;
            } else {
                Vec4 pos;
                Vec4 vel = {0};
                int c0, c1, c2, color, life, spin;
                f32 size;
                qcopy(&pos, &m->pos);
                add_random_offset_to_vector_xyz(&pos, sandmouse_fade_particle_position_offset_distance_gp);
                c0 = (rand() + 0x30) & 0x3F;
                c1 = (rand() + 0x20) & 0x3F;
                c2 = rand() & 0x2F;
                color = c0 | (c1 << 8) | (c2 << 16) | (sandmouse_fade_particle_color_high_byte_gp << 24);
                spin = rand() % 2;
                if (vars->timer & 1)
                    spin = -spin;
                life = random_int_between(sandmouse_fade_particle_min_lifetime_gp,
                                          sandmouse_fade_particle_max_lifetime_gp);
                size = random_float_between(sandmouse_fade_particle_min_size_gp, sandmouse_fade_particle_max_size_gp);
                spawn_flare_particle(&pos, life, size, 0.001f, color, 2, spin, &vel,
                                     sandmouse_dust_accel * g_frame_time_sq);
                dv = sandmouse_fade_duration_frames_gp;
                m->flags |= MOBY_BLENDS_ADD;
                m->alpha -= 128 / dv;
                m->rot.z = FastAddRots(m->rot.z, g_frame_time * DEG(1440));
            }
            break;
        case SANDMOUSE_GOES_HOME:
            if (vars->voice != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->voice);
                if (voice->owner == m && voice->state != VOICE_FREE) {
                    Sound_StopSlot(vars->voice);
                }
            }
            vars->voice = -1;
            qzero(&vars->velocity);
            qcopy(vars, &HOUSE->pos);
            sand_mouse_move_ctl.moby = 0;
            ang = fast_atan2(vars->goal.f[0] - m->pos.x, vars->goal.f[1] - m->pos.y);
            MobySpringTurn(m, ang, &sand_mouse_move_ctl.walk.turn_velocity, g_frame_time_sq * DEG(360),
                           g_frame_time_sq * DEG(180), g_frame_time * DEG(660));
            if (m->next_seq != SANDMOUSE_ANIM_STAND) {
                MobyBlendAnimation(m, SANDMOUSE_ANIM_STAND, 0, scale_ticks(6));
            }
            HOUSE->command = HOUSE_CLOSE;
            m->state = SANDMOUSE_HIDES;
            m->draw_dist = 0;
            break;
        case SANDMOUSE_OFF:
            break;
    }
    if (m->state >= SANDMOUSE_WAITS_FOR_DOOR) {
        add_ground_shadow(m, 0.3f);
        ((void (*)(void *, void *))emit_sandmouse_particles)(m, vars);
    }
    if (vars->house != -1) {
        HOUSE->collision = HOUSE->pclass->collision;
    }
}

/* ---- Camera of type 3: on a path beside the way of the hero */

/* RailCameraInfo.kind */
enum RailCameraKind {
    RAIL_CAMERA_SAME_PIECE = 0, /* the path has a piece for each piece of the rail */
    RAIL_CAMERA_NEAREST = 1, /* `offset` from the place on the path that is the nearest to the hero */
    RAIL_CAMERA_KEYS = 2, /* pairs of points say where the camera is when the hero is at a place of the rail */
    RAIL_CAMERA_NEAREST_START = 3 /* as NEAREST, for either way; the next camera starts with a straight blend */
};

/* CameraInfo of camera 3. */
typedef struct RailCameraInfo {
    f32 look_ahead; /* 0x00 it looks at a point so far before the hero */
    u8 pad04[28]; /* as in CameraInfo */
    s32 path; /* 0x20 of the camera */
    s32 rail; /* 0x24 row of the level's rails that the hero is on, below 0: none, the hero walks */
    s32 camera_keys; /* 0x28 RAIL_CAMERA_KEYS: path of the points for the camera; w is the stiffness of its spring */
    s32 rail_keys; /* 0x2C path of the points on the rail; w is look_ahead from there, 0 as it is */
    s32 kind; /* 0x30 enum RailCameraKind */
    s16 ready; /* 0x34 the keys are worked out */
    s16 starts_ahead; /* 0x36 1: the camera began on the side that the path goes to; `offset` counts -4 times then */
    f32 offset; /* 0x38 along the path */
} RailCameraInfo;

/* What the start does with the points of the key paths: their places are not needed any more. */
#define KEY_VALUE(point) ((point).x) /* the w from the level */
#define KEY_LENGTH(point) ((point).y) /* the way from the key before to this one */
#define KEY_POINT(point) ((point).w) /* number of the point on the rail, or on the path of the camera */

/* The next types are the state of camera 3, as far as this file knows it. The unknown parts are only set.
   Most of it has the layout of HoverboardCameraState (structs/camera.h); the names are from there. */
typedef struct RailCameraView {
    Vec4 unk_00; /* 0x00 0 */
    u8 pad10[16];
    f32 stiffness; /* 0x20 of the turn; goes slowly to its goal */
    f32 unk_24; /* 0x24 0.3 */
    f32 unk_28; /* 0x28 0.2 */
    s16 unk_2C; /* 0x2C 0 */
    u8 pad2E[6];
    f32 turn_velocity; /* 0x34 */
    u8 pad38[24];
} RailCameraView;
typedef struct RailCameraTarget {
    Vec4 pos; /* 0x00 only written */
    u8 pad10[48];
    s32 unk_40; /* 0x40 0 */
    u8 pad44[4];
    f32 unk_48; /* 0x48 an angle: 12 degrees */
    f32 look_height; /* 0x4C it looks at a point so far above */
    u8 pad50[16];
} RailCameraTarget;
typedef struct RailCameraOffset {
    f32 distance; /* 0x00 all of these are only set: they do nothing here */
    f32 unk_04; /* 0x04 0.5 */
    u8 pad08[8];
    f32 height; /* 0x10 */
    u8 pad14[12];
} RailCameraOffset;
typedef struct RailCameraSide {
    Vec4 unk_00; /* 0x00 0 */
    u8 pad10[16];
    Vec4 velocity; /* 0x20 */
    f32 unk_30; /* 0x30 0.003 */
    f32 stiffness; /* 0x34 */
    f32 damping; /* 0x38 */
    s32 max_speed; /* 0x3C */
    f32 offset; /* 0x40 */
    u8 pad44[12];
} RailCameraSide;
typedef struct RailCameraPlace {
    s32 point; /* 0x00 of the path */
    f32 along; /* 0x04 */
    s32 unk_08; /* 0x08 0 */
    s32 unk_0C; /* 0x0C 0 */
    s32 key; /* 0x10 the hero is on the way to this one */
} RailCameraPlace;
typedef struct RailCameraState {
    Vec4 velocity; /* 0x000 */
    f32 stiffness; /* 0x010 of the position */
    f32 damping; /* 0x014 not read: the code has the number */
    s32 max_speed; /* 0x018 not read */
    s16 unk_1C; /* 0x01C 0 */
    u8 pad1E[2];
    f32 unk_20; /* 0x020 0.0005 */
    s32 unk_24; /* 0x024 0 */
    u8 pad28[8];
    RailCameraView view; /* 0x030 */
    RailCameraTarget target; /* 0x080 */
    RailCameraOffset offset; /* 0x0E0 */
    RailCameraSide side; /* 0x100 */
    RailCameraPlace place; /* 0x150 */
} RailCameraState;

#define RAIL_CAMERA_STIFFNESS 0.01f
#define RAIL_CAMERA_DAMPING 0.175f
#define RAIL_CAMERA_STIFFNESS_STEP 0.00015f /* the stiffness changes so much in a frame */
#define RAIL_CAMERA_STATE(cam) ((RailCameraState *)(cam)->state_buf)
#define RAIL_CAMERA_INFO(defs, cam) ((RailCameraInfo *)(defs)[(cam)->def_index].info)

/* KEPT: the start of camera 3 writes Camera.transition_state through an address of this part of the Camera. */
typedef struct CameraSwitchPart {
    u8 pad_74[10];
    s16 transition_state; /* 0x7E of the Camera */
} CameraSwitchPart;

extern CameraDef *novalis_camera_descriptors_r __asm__("D_L01_0015F050") MACRO_ADDR;
extern LevelRail *novalis_rails_r __asm__("D_L01_0015F7EC") MACRO_ADDR;
extern s32 truncate_float_to_s32(f32);
extern s32 find_nearest_path_point(void *, void *, void *, s32 *, f32 *, s32, f32, f32, f32);

/* Sets the state of camera 3 to its start. For RAIL_CAMERA_KEYS it also works out once at which point of the rail or
   path each key is, and how long the way between two keys is.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/0030b618.c, FUN_L01_00314e98. */
void rail_camera_reset(Camera *cam) {
    Vec4 at;
    s32 point;
    f32 along_or_length;
    RailCameraInfo *info = RAIL_CAMERA_INFO(novalis_camera_descriptors_r, cam);
    CameraSwitchPart *switch_part;
    RailCameraTarget *target;
    RailCameraOffset *offset;
    RailCameraState *state;
    RailCameraView *view;
    RailCameraSide *side;
    RailCameraPlace *place;
    LevelPath *camera_keys, *path, *rail_keys, *rail;
    s32 i, j, k, n, prev;

    target = &RAIL_CAMERA_STATE(cam)->target;
    target->look_height = 1.5f;
    target->unk_40 = 0;
    if (info->kind == RAIL_CAMERA_NEAREST_START) {
        target->look_height = 0.5f;
    }
    switch_part = (CameraSwitchPart *)&cam->activation;
    target->unk_48 = DEG(12);
    offset = &RAIL_CAMERA_STATE(cam)->offset;
    offset->distance = 6.0f;
    offset->unk_04 = 0.5f;
    offset->height = 2.0f;
    state = RAIL_CAMERA_STATE(cam);
    state->stiffness = RAIL_CAMERA_STIFFNESS;
    state->damping = RAIL_CAMERA_DAMPING;
    state->max_speed = 0;
    state->unk_1C = 0;
    state->unk_20 = 0.0005f;
    state->unk_24 = 0;
    clear_vector(state);
    view = &RAIL_CAMERA_STATE(cam)->view;
    view->stiffness = 0.01f;
    view->unk_24 = 0.3f;
    view->unk_28 = 0.2f;
    view->unk_2C = 0;
    clear_vector(view);
    side = &RAIL_CAMERA_STATE(cam)->side;
    clear_vector(side);
    clear_vector(&side->velocity);
    side->offset = 3.0f;
    side->unk_30 = 0.003f;
    side->stiffness = 0.1f;
    side->damping = 0.2f;
    side->max_speed = 0;
    place = &RAIL_CAMERA_STATE(cam)->place;
    place->point = 0;
    place->along = 0;
    place->unk_08 = 0;
    place->unk_0C = 0;
    place->key = 1;
    if (info->kind == RAIL_CAMERA_KEYS && info->ready == 0) {
        path = (LevelPath *)novalis_paths[info->path];
        rail = (LevelPath *)novalis_rails_r[info->rail].spline;
        camera_keys = (LevelPath *)novalis_paths[info->camera_keys];
        rail_keys = (LevelPath *)novalis_paths[info->rail_keys];
        info->ready = 1;
        for (i = 0; i < camera_keys->count; i++) {
            find_nearest_path_point(path, &camera_keys->points[i], &at, &point, &along_or_length, 0, 20.0f, 5.0f, 0.0f);
            KEY_VALUE(camera_keys->points[i]) = camera_keys->points[i].w;
            KEY_POINT(camera_keys->points[i]) = point;
        }
        prev = camera_keys->count - 1;
        for (i = 0; i < camera_keys->count; i++) {
            j = truncate_float_to_s32(KEY_POINT(camera_keys->points[prev]));
            n = truncate_float_to_s32(KEY_POINT(camera_keys->points[i])) - j;
            if (n < 0) {
                n += path->count;
            }
            along_or_length = 0.0f;
            for (k = 0; k < n; k++) {
                /* BUG: this has i for k, so it adds the length of one piece n times. */
                along_or_length += path->points[(j + i) % path->count].w;
            }
            KEY_LENGTH(camera_keys->points[i]) = along_or_length;
            prev = i;
        }
        for (i = 0; i < rail_keys->count; i++) {
            find_nearest_path_point(rail, &rail_keys->points[i], &at, &point, &along_or_length, 0, 20.0f, 5.0f, 0.0f);
            KEY_VALUE(rail_keys->points[i]) = rail_keys->points[i].w;
            KEY_POINT(rail_keys->points[i]) = point;
        }
        prev = rail_keys->count - 1;
        for (i = 0; i < rail_keys->count; i++) {
            j = truncate_float_to_s32(KEY_POINT(rail_keys->points[prev]));
            n = truncate_float_to_s32(KEY_POINT(rail_keys->points[i])) - j;
            if (n < 0) {
                n += rail->count;
            }
            along_or_length = 0.0f;
            for (k = 0; k < n; k++) {
                /* BUG: as above. */
                along_or_length += rail->points[(j + i) % rail->count].w;
            }
            KEY_LENGTH(rail_keys->points[i]) = along_or_length;
            prev = i;
        }
    }
    switch_part->transition_state = CAMERA_TRANSITION_NONE;
}

extern CameraDef *novalis_camera_descriptors MACRO_ADDR;
extern LevelRail *novalis_rails MACRO_ADDR;
extern float novalis_camera_view_up_axis[];
extern int sample_path(void *, void *, int *, float *, float, int);
extern float Cam_InterpValues(float a, float b, float *p, float c, float d, float e);

/* The camera moves softly along its path (RailCameraInfo.kind says to which place) and turns softly to a point before
   the hero, on the rail or in the direction of the path.
   KEPT: the four `= 0` in the RAIL_CAMERA_KEYS part have no effect and leave no code: they make up for the insns that
   the parameters of qcopy() add, which decide the size of a table of the compiler and so the order on the stack. */
void rail_camera_update(Camera *cam) {
    float path_pos[4];
    float up[4];
    float look[4];
    float point[4]; /* on the path or rail, then the point it looks at */
    float goal[4];
    float dir[4];
    float eye[4];
    int seg;
    float along;
    RailCameraState *state = RAIL_CAMERA_STATE(cam);
    RailCameraView *view = &state->view;
    RailCameraTarget *target = &state->target;
    RailCameraPlace *place = &state->place;
    RailCameraInfo *info = RAIL_CAMERA_INFO(novalis_camera_descriptors, cam);
    float stiffness = RAIL_CAMERA_STIFFNESS;
    int kind = info->kind;
    int path_number = info->path;
    float look_ahead = info->look_ahead;
    float ang;
    float len;
    float rot;

    if (kind == RAIL_CAMERA_SAME_PIECE) {
        LevelPath *path;
        float dist;

        seg = g_hero.rail_segment;
        along = g_hero.rail_seg_frac;
        place->along = along;
        place->point = seg;
        sample_path(novalis_paths[path_number], path_pos, &place->point, &place->along, 1.0f, 0);
        qcopy(&target->pos, path_pos);
        path = (LevelPath *)novalis_paths[path_number];
        dist = path->points[seg].w * (along / ((LevelPath *)g_hero.rail_spline)->points[seg].w);
        FastVecSub(dir, &path->points[seg + 1], &path->points[seg]);
        vec_scale_to_length(goal, dir, dist);
        FastVecAdd(eye, &path->points[seg], goal);
        cam->pos.x = Cam_InterpValues(cam->pos.x, eye[0], &state->velocity.f[0], stiffness, RAIL_CAMERA_DAMPING, 0.0f);
        cam->pos.y = Cam_InterpValues(cam->pos.y, eye[1], &state->velocity.f[1], stiffness, RAIL_CAMERA_DAMPING, 0.0f);
        cam->pos.z = Cam_InterpValues(cam->pos.z, eye[2], &state->velocity.f[2], stiffness, RAIL_CAMERA_DAMPING, 0.0f);
    } else if (kind == RAIL_CAMERA_KEYS) {
        LevelPath *path = (LevelPath *)novalis_paths[path_number];
        LevelPath *rail = (LevelPath *)novalis_rails[info->rail].spline;
        LevelPath *camera_keys = (LevelPath *)novalis_paths[info->camera_keys];
        LevelPath *rail_keys = (LevelPath *)novalis_paths[info->rail_keys];
        int i;
        int prev = 0;
        int lo = 0;
        int hi = 0;
        int j = 0;
        int count;
        int base;
        int start;
        float start_along;
        float hero_dist;
        float rail_length;
        float camera_length;
        float x;
        float dist;

        /* The two keys that the hero is between */
        prev = rail_keys->count - 1;
        for (i = 0; i < rail_keys->count; i++) {
            lo = truncate_float_to_s32_r(KEY_POINT(rail_keys->points[prev]));
            hi = truncate_float_to_s32_r(KEY_POINT(rail_keys->points[i]));
            if (hi < lo) {
                if (g_hero.rail_segment >= lo || g_hero.rail_segment < hi) {
                    break;
                }
            } else {
                if (g_hero.rail_segment >= lo && g_hero.rail_segment < hi) {
                    break;
                }
            }
            prev = i;
        }
        place->key = i;
        hero_dist = 0.0f;
        j = (i - 1 + rail_keys->count) % rail_keys->count;
        rail_length = KEY_LENGTH(rail_keys->points[i]);
        camera_length = KEY_LENGTH(camera_keys->points[i]);
        if (KEY_VALUE(rail_keys->points[j]) != 0.0f) {
            look_ahead = KEY_VALUE(rail_keys->points[j]);
        }
        /* How far the hero is from the first of them, and the camera the same part of its own way */
        base = truncate_float_to_s32_r(KEY_POINT(rail_keys->points[j]));
        count = g_hero.rail_segment - base;
        if (count < 0) {
            count += rail->count;
        }
        for (i = 0; i < count; i++) {
            hero_dist += rail->points[(base + i) % rail->count].w;
        }
        hero_dist += g_hero.rail_seg_frac;
        dist = camera_length * (hero_dist / rail_length);
        start = truncate_float_to_s32_r(KEY_POINT(camera_keys->points[j]));
        start_along = 0.0f;
        sample_path(path, goal, &start, &start_along, dist, 1);
        x = KEY_VALUE(camera_keys->points[j]);
        if (x <= 0.0f) {
            x = 0.01f;
        } else {
            stiffness *= x;
            x *= 0.01f;
        }
        if (absolute_float(state->stiffness - x) < RAIL_CAMERA_STIFFNESS_STEP) {
            state->stiffness = x;
        } else if (state->stiffness < x) {
            state->stiffness = state->stiffness + RAIL_CAMERA_STIFFNESS_STEP;
        } else {
            state->stiffness = state->stiffness - RAIL_CAMERA_STIFFNESS_STEP;
        }
        cam->pos.x =
            Cam_InterpValues(cam->pos.x, goal[0], &state->velocity.f[0], state->stiffness, RAIL_CAMERA_DAMPING, 0.0f);
        cam->pos.y =
            Cam_InterpValues(cam->pos.y, goal[1], &state->velocity.f[1], state->stiffness, RAIL_CAMERA_DAMPING, 0.0f);
        cam->pos.z =
            Cam_InterpValues(cam->pos.z, goal[2], &state->velocity.f[2], state->stiffness, RAIL_CAMERA_DAMPING, 0.0f);
    } else {
        LevelPath *path = (LevelPath *)novalis_paths[path_number];

        if (info->rail < 0) {
            float offset;

            find_nearest_path_point(path, g_hero.motion.pos.f, point, &seg, &along, 0, 20.0f, 1.0f, 0.0f);
            if (info->starts_ahead == 1) {
                offset = -(info->offset * 4.0f);
            } else {
                offset = info->offset;
            }
            sample_path(path, point, &seg, &along, offset, 1);
            qcopy(path_pos, point);
        } else {
            int hero_seg;
            float hero_along;

            hero_seg = g_hero.rail_segment;
            hero_along = g_hero.rail_seg_frac;
            sample_path(g_hero.rail_spline, point, &hero_seg, &hero_along, info->offset, 1);
            find_nearest_path_point(path, point, path_pos, &seg, &along, 0, 20.0f, 1.0f, 0.0f);
        }
        cam->pos.x =
            Cam_InterpValues(cam->pos.x, path_pos[0], &state->velocity.f[0], stiffness, RAIL_CAMERA_DAMPING, 0.0f);
        cam->pos.y =
            Cam_InterpValues(cam->pos.y, path_pos[1], &state->velocity.f[1], stiffness, RAIL_CAMERA_DAMPING, 0.0f);
        cam->pos.z =
            Cam_InterpValues(cam->pos.z, path_pos[2], &state->velocity.f[2], stiffness, RAIL_CAMERA_DAMPING, 0.0f);
    }
    /* The point before the hero */
    if (info->rail < 0) {
        LevelPath *path = (LevelPath *)novalis_paths[info->path];

        find_nearest_path_point(path, g_hero.motion.pos.f, goal, &seg, &along, 0, 20.0f, 1.0f, 0.0f);
        if (g_current_level_index_c == LEVEL_OLTANIS && info->kind == RAIL_CAMERA_SAME_PIECE) {
            sample_path(path, dir, &seg, &along, look_ahead, 0);
        } else {
            sample_path(path, dir, &seg, &along, look_ahead, 1);
        }
        FastVecSub(dir, dir, goal);
        FastVecAdd(goal, g_hero.motion.pos.f, dir);
    } else {
        int hero_seg;
        float hero_along;

        hero_seg = g_hero.rail_segment;
        hero_along = g_hero.rail_seg_frac;
        sample_path(g_hero.rail_spline, goal, &hero_seg, &hero_along, look_ahead, 1);
    }
    vec_scale_to_length(up, novalis_camera_view_up_axis, target->look_height);
    FastVecAdd(point, up, goal);
    FastVecSub(look, point, &cam->pos);
    len = FastVecLength(look);
    if (len != 0.0f) {
        FastVecScale(look, look, 1.0f / len);
        ang = DEG(90) - FastArcSin(FastVecDot(look, cam)); /* the angle between the two */
    } else {
        ang = 0.0f;
    }
    if (absolute_float(view->stiffness - stiffness) < RAIL_CAMERA_STIFFNESS_STEP) {
        view->stiffness = stiffness;
    } else if (view->stiffness < stiffness) {
        view->stiffness = view->stiffness + RAIL_CAMERA_STIFFNESS_STEP;
    } else {
        view->stiffness = view->stiffness - RAIL_CAMERA_STIFFNESS_STEP;
    }
    rot = camera_smooth_angle(&view->turn_velocity, 0.0f, ang, view->stiffness, RAIL_CAMERA_DAMPING, 0.0f);
    FastVecCross(dir, look, cam->type_data);
    rotate_vector_around_axis(cam, cam->type_data, dir, rot);
    vec_scale_to_length(cam->type_data, cam, 1.0f);
    vec_scale_to_length(cam, cam, 1.0f);
    FastVecCross(&cam->basis[1], cam, novalis_camera_view_up_axis);
    vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
    FastVecCross(&cam->basis[2], &cam->basis[1], cam);
}

extern Camera *novalis_previous_camera;

/* When camera 3 becomes the current one: it starts with the view of the camera before, measures the pieces of its
   path, and for RAIL_CAMERA_NEAREST_START sees on which side of the hero it is.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/0030b618.c, FUN_L01_00315de0. */
void rail_camera_activate(Camera *cam) {
    CameraDef *defs = novalis_camera_descriptors;
    Camera *src = novalis_previous_camera;
    RailCameraInfo *info = RAIL_CAMERA_INFO(defs, cam);
    Vec4 at, delta, to_camera;
    s32 seg;
    f32 along;

    qcopy(&cam->pos, &src->pos);
    qcopy(cam, src);
    qcopy(&cam->basis[1], &src->basis[1]);
    qcopy(&cam->basis[2], &src->basis[2]);
    qcopy(cam->type_data, cam);

    if (info->path >= 0) {
        LevelPath *path;
        s32 i;
        s32 next;
        path = (LevelPath *)novalis_paths[info->path];
        for (i = 0; i < path->count; i++) {
            next = (i + 1) % path->count;
            path->points[i].w = fast_vec_dist(&path->points[i], &path->points[next]);
        }
    }

    info->starts_ahead = 0;
    if (info->kind == RAIL_CAMERA_NEAREST_START) {
        LevelPath *path;
        s32 next;
        path = (LevelPath *)novalis_paths[info->path];
        seg = 0;
        along = 0.0f;
        if (find_nearest_path_point(path, &hero_pos, &at, &seg, &along, 0, 20.0f, 1.0f, 0.0f)) {
            s32 count = path->count;
            next = seg + 1;
            if (next >= count)
                next = count - 1;
            FastVecSub(&delta, &path->points[next], &path->points[seg]);
            if (FastVecLength(&delta) != 0.0f && next != seg) {
                vec_scale_to_length(&delta, &delta, 1.0f);
                FastVecSub(&to_camera, &cam->pos, &hero_pos);
                if (0.0f < FastVecDot(&to_camera, &delta))
                    info->starts_ahead = 1;
            }
        }
    }
    rail_camera_reset(cam);
}

/* Each frame before the update: camera 3 ends when the state of the hero does not ask for it any more, or when the
   hero is off its rail.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/vendor/0030b618.c, FUN_L01_00316030.
   */
void rail_camera_exit(Camera *cam) {
    RailCameraInfo *info = RAIL_CAMERA_INFO(novalis_camera_descriptors_r, cam);

    if (g_hero_v.camera_id == cam->id) {
        if (info->rail < 0) {
            return;
        }
        if (g_hero_v.rail_spline == novalis_rails_r[info->rail].spline && g_hero_v.rail_off_frames == 0) {
            return;
        }
    }
    if (info->kind == RAIL_CAMERA_NEAREST_START) {
        cam->transition_state = CAMERA_TRANSITION_HANDOFF_LERP;
    } else {
        cam->transition_state = CAMERA_TRANSITION_HANDOFF;
    }
}

#define CAMERA_ID_POSE 5

/* Sets how the pose camera (id 5) starts and ends its next move: fast or slow (elevator_update). */
void set_pose_camera_ease_slopes(float start_slope, float end_slope) {
    Camera *current = novalis_current_camera;
    Camera *cam;
    PoseCameraMove *move;
    if (current->id != CAMERA_ID_POSE)
        cam = (Camera *)find_camera_record_by_id(CAMERA_ID_POSE);
    else
        cam = current;
    move = &((PoseCameraState *)cam->state_buf)->move;
    move->start_slope = start_slope;
    move->end_slope = end_slope;
}
