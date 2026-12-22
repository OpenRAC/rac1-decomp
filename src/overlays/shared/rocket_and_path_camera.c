/* The rocket of the ultramechs of Quartu, which also takes part on Orxon (MOBY_CLASS_ROCKET_819); the spinning lights
   of a big reward (Magneboots, Bolt Grabber); the dust that some enemies and ships leave near the ground; the gas vent
   of Orxon that carries the hero up; and the camera that flies along a path (CAMERA_ID_PATH). Starts at 0x00299AF0. */
#include "structs/collision.h"
#include "common.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "asm_functions/shared_levels.h"
#include "data/level_10.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "game/system/stub.h"
#include "structs/gs_packet.h"
#include "structs/hit_message.h"
#include "structs/world_quad.h"
#include "enums/moby_class.h"
#include "enums/ground_type.h"
extern Hero g_hero;

/* ---- Lights of a big reward ---- */

#define LIGHT_COUNT 4
#define LIGHT_COLOUR_TIME 255 /* ticks */
#define EFFECT_LIGHT 53 /* number for GetEffectTex */

/* The first vars of the Magneboots and of the Bolt Grabber. start_infobot_sparkles sets them. */
typedef struct {
    u8 first_vars[16]; /* 0x00 of the moby itself; not used here */
    f32 spin[LIGHT_COUNT]; /* 0x10: a turn is 255 */
    f32 spin_speed[LIGHT_COUNT]; /* 0x20: per frame */
    s32 timer[LIGHT_COUNT]; /* 0x30: frames left of the colour, which goes there and back */
    f32 size[LIGHT_COUNT]; /* 0x40 */
} RewardLightVars;

extern int truncate_float_to_s32(float);
extern char orxon_camera_pos[];

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00298940.c, FUN_L10_00298940. */
/* Draws the four spinning lights of a reward, half a unit above its place. They stand one behind the other, away from
   the camera (orxon_camera_pos), the first 0.3 from the middle. */
void draw_reward_lights(Moby *m) {
    RewardLightVars *p = (RewardLightVars *)m->pvars;
    float d[4] __attribute__((aligned(16)));
    float e[4] __attribute__((aligned(16)));
    int i, col;
    float f;

    m->pos.z += 0.5f;
    FastVecSub(d, orxon_camera_pos, &m->pos);
    vec_scale_to_length(d, d, -0.3f);
    vec_scale_to_length(e, d, 0.1f);
    FastVecAdd(d, d, &m->pos);
    m->pos.z -= 0.5f;
    for (i = 0; i < LIGHT_COUNT; i++) {
        float h = p->spin[i] + p->spin_speed[i];
        p->spin[i] = h;
        if (255.0f <= h) {
            p->spin[i] = h - 255.0f;
        } else if (h <= 0.0f) {
            p->spin[i] = h + 255.0f;
        }
        if (fast_dec_timer(&p->timer[i])) {
            p->timer[i] = scale_ticks(LIGHT_COLOUR_TIME);
        }
        f = IntToFloat(scale_ticks(LIGHT_COLOUR_TIME) - p->timer[i]);
        f = f / (float)scale_ticks(LIGHT_COLOUR_TIME);
        col = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - f));
        spawn_timed_sprite_particle(d, col, truncate_float_to_s32(p->spin[i]) & 0xFF, EFFECT_LIGHT, 1, 2, 0,
                                    p->size[i]);
        FastVecAdd(d, d, e);
    }
}

/* ---- Rocket ---- */

typedef struct RocketVars {
    f32 vel[4]; /* 0x00: per frame */
    Moby *owner; /* 0x10 */
    Moby *target; /* 0x14: the rocket blows up when that is gone */
    s32 timer; /* 0x18: frames it has left */
    u8 pad1C[12];
    f32 yaw_speed; /* 0x28 */
    f32 pitch_speed; /* 0x2C */
    s32 came_closer; /* 0x30: to the hero, since it was fired */
    s32 passed; /* 0x34: it made the sound of passing by */
    f32 hero_dist; /* 0x38: in the last frame */
} RocketVars;

enum RocketState { ROCKET_FLIES = 1, ROCKET_BLOWS_UP = 2 };

#define ROCKET_EXPLOSION_SOUND 153
#define ROCKET_TURN DEG(360) /* per second */
#define ROCKET_FLASH 0x6F00AFFF /* yellow */
#define ROCKET_SMOKE 0x1FFFFFFF
#define ROCKET_SMOKE_END 0x4F4F4F

/* Fires a rocket from `pos` with speed `vel` (per frame), which lives `frames`. Returns the rocket, or 0 when no moby
   is free. The Ultramech passes a time that is scaled already, so it is scaled twice; it matters only in PAL. */
char *spawn_rocket_with_target(float scale, void *vel, void *pos, int owner, int target, int frames) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_ROCKET_819);
    RocketVars *d;
    if (m) {
        m->scale = m->scale * scale;
        m->update_dist = 255;
        m->draw_dist = 126;
        d = (RocketVars *)m->pvars;
        m->visible = 1;
        m->state = ROCKET_FLIES;
        qcopy(&m->pos, pos);
        qcopy(d->vel, vel);
        d->timer = scale_ticks(frames);
        d->owner = (Moby *)owner;
        d->target = (Moby *)target;
        *(s32 *)&d->yaw_speed = 0; /* KEPT: as an int */
        d->hero_dist = fast_vec_dist(&m->pos, &g_hero.motion.pos);
        d->came_closer = 0;
        d->passed = 0;
        m->rot.z = fast_atan2(d->vel[0], d->vel[1]);
        m->rot.y = -fast_atan2(vector_length_xy(d->vel), d->vel[2]);
        moby_build_matrix(m);
    }
    return (char *)m;
}
extern s32 g_current_level_index MACRO_ADDR;
typedef int Q_cc2e8 __attribute__((mode(TI), aligned(16)));
extern char hero_pos[];

extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

extern float SpringTurn_v(float, float, float, float, float, float *) __asm__("func_L00_00259148");
extern void BuildSphericalOffset_v(float, float, float, void *) __asm__("func_00215C00");

extern void PostHitMessage_v(float, int, void *, int, void *, void *) __asm__("func_L00_0025AC00");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00298940.c, FUN_L10_002cc2e8. */
/* Moves the rocket. Only a target that is Clank or Giant Clank, played by the hero, is followed: the rocket turns to
   the place where it will meet them. Any other target makes it fly straight on. It leaves smoke, and makes a sound when
   it passes closer than 5. It blows up on a hit, which also throws what it hit, when its time is over, or when its
   target is gone. */
void rocket_819_update(Moby *m) {
    RocketVars *d = (RocketVars *)m->pvars;
    float old_pos[4] __attribute__((aligned(16)));
    float rest[4] __attribute__((aligned(16)));
    float to_target[4] __attribute__((aligned(16)));
    float target_speed[4] __attribute__((aligned(16)));
    float target_pos[4] __attribute__((aligned(16)));
    float aim[4] __attribute__((aligned(16)));
    float speed, qa, qb, root, time1, time2, time, yaw, pitch, dist;
    char *p;
    struct Hero *g;
    Moby *target;
    float ground;
    CollisionHit *hit;

    switch ((unsigned char)*(char *)&m->state) {
        case ROCKET_FLIES:
            qcopy(old_pos, &m->pos);
            if (d->target == 0 || d->target->state == MOBY_FREE || d->target->state == MOBY_DELETED)
                m->state = ROCKET_BLOWS_UP;
            p = (char *)&m->pos;
            g = &g_hero;
            if ((unsigned char)(g->vehicle_mode - HERO_AS_CLANK) < 2 &&
                (target = (char *)d->target) == *(char **)&g->moby) {
                speed = FastVecLength(d);
                qcopy(target_pos, &target->pos);
                ground = probe_ground_height(target_pos, 0, 0.5f) + 0.2f;
                *(Q_cc2e8 *)target_speed = *(Q_cc2e8 *)&g->motion.displacement;
                target_speed[2] = 0.0f;
                target_pos[2] = ground;
                if (g->vehicle_mode == HERO_AS_GIANT_CLANK)
                    target_pos[2] = ground + 2.0f;
                FastVecSub(to_target, target_pos, p);
                /* The times at which the rocket can meet the vehicle are the answers of a quadratic equation. */
                qa = speed * speed - lensq_cc2e8(target_speed);
                qb =
                    (target_speed[0] * to_target[0] + target_speed[1] * to_target[1] + target_speed[2] * to_target[2]) *
                    -2.0f;
                root = square_root(qb * qb - qa * 4.0f * -lensq_cc2e8(to_target));
                time1 = (-qb + root) / (qa + qa);
                time2 = (-qb - root) / (qa + qa);
                if (time1 > 0.0f && time2 > 0.0f) {
                    if (time1 > time2)
                        time = time1;
                    else
                        time = time2;
                } else if (time1 > 0.0f) {
                    time = time1;
                } else {
                    time = -1.0f;
                    if (time2 > 0.0f)
                        time = time2;
                }
                if (time > 0.0f) {
                    FastVecScale(aim, target_speed, time);
                    FastVecAdd(aim, aim, to_target);
                    yaw = fast_atan2(aim[0], aim[1]);
                    pitch = -fast_atan2(vector_length_xy(aim), aim[2]);
                } else {
                    yaw = fast_atan2(to_target[0], to_target[1]);
                    pitch = -fast_atan2(vector_length_xy(to_target), to_target[2]);
                }
                m->rot.z = SpringTurn_v(m->rot.z, yaw, g_frame_time_sq * ROCKET_TURN, g_frame_time_sq * DEG(180),
                                        g_frame_time * ROCKET_TURN, &d->yaw_speed);
                m->rot.y = SpringTurn_v(m->rot.y, pitch, g_frame_time_sq * ROCKET_TURN, g_frame_time_sq * DEG(180),
                                        g_frame_time * ROCKET_TURN, &d->pitch_speed);
                m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(360));
                BuildSphericalOffset_v(speed, m->rot.z, -m->rot.y, d);
            }
            clear_u64_value(rest);
            spawn_growing_spark_particle(p, rest, ROCKET_FLASH, 255, scale_ticks(random_int_between(15, 22)), 40,
                                         random_int_between(20, 35), 1);
            spawn_growing_spark_particle(p, rest, ROCKET_SMOKE, ROCKET_SMOKE_END,
                                         scale_ticks(random_int_between(30, 60)), 40, random_int_between(50, 75), 0);
            dist = fast_vec_dist(p, hero_pos);
            FastVecAdd(p, p, d);
            if (d->passed == 0 && d->came_closer != 0 && d->hero_dist < dist && dist < 5.0f) {
                Moby_PlaySound(0, 0, m);
                d->passed = 1;
            }
            if (dist < d->hero_dist)
                d->came_closer = 1;
            d->hero_dist = dist;
            if (coll_line(p, old_pos, COLL_BOTH_SIDES, d->owner, 0)) {
                hit = (CollisionHit *)ground_hit;
                if ((Moby *)hit->moby != d->owner) {
                    if (hit->moby != 0) {
                        vec_set_length_xy(to_target, d, 1.0f);
                        d->vel[2] = 1.0f; /* BUG (assumed): meant for to_target[2], the push */
                        PostHitMessage_v(1.0f, hit->moby, m, HIT_FROM_MOBY | HIT_HURTS_HERO | 2, &hit->point,
                                         to_target);
                    }
                    m->state = ROCKET_BLOWS_UP;
                }
            }
            if (fast_dec_timer(&d->timer))
                m->state = ROCKET_BLOWS_UP;
            break;
        case ROCKET_BLOWS_UP:
            if (g_current_level_index != LEVEL_ORXON)
                spawn_small_explosion(m, &m->pos, -1, 0.25f, 13.0f);
            else
                spawn_small_explosion(m, &m->pos, -1, 0.25f, 0.0f);
            Sound_PlayClassSound(0, 0, m, ROCKET_EXPLOSION_SOUND);
            DeleteMoby(m);
            break;
    }
}

/* ---- Puff near the ground ---- */

extern float type_52_particle_offset_radius_upper_bound SDATA(type_52_particle_offset_radius_upper_bound);
extern float type_52_particle_scale_upper_bound SDATA(type_52_particle_scale_upper_bound);
extern float type_52_particle_random_value_upper_bound SDATA(type_52_particle_random_value_upper_bound);
extern int type_52_particle_divisor_lower_bound SDATA(type_52_particle_divisor_lower_bound);
extern int type_52_particle_divisor_upper_bound SDATA(type_52_particle_divisor_upper_bound);
extern int type_52_particle_header_value SDATA(type_52_particle_header_value);
extern int type_52_particle_data_value SDATA(type_52_particle_data_value);

/* A puff at a random place around a moby, 0.025 above its place, which grows and changes its colour. The ranges come
   from the data of the level. */
void spawn_ground_puff_near_moby(char *moby) {
    float pos[3];
    int colour, end_colour;
    float angle = random_angle_radians();
    float distance = random_float_between(0.0f, type_52_particle_offset_radius_upper_bound);
    float size = random_float_between(0.0f, type_52_particle_scale_upper_bound);
    float end_size =
        random_float_between(type_52_particle_scale_upper_bound, type_52_particle_random_value_upper_bound);
    int life = random_int_between(type_52_particle_divisor_lower_bound, type_52_particle_divisor_upper_bound);
    pos[0] = FastCos(angle) * distance;
    pos[1] = FastSin(angle) * distance;
    pos[2] = 0.0f;
    FastVecAdd(pos, pos, &((Moby *)moby)->pos);
    pos[2] = pos[2] + 0.025f;
    colour = type_52_particle_header_value;
    end_colour = type_52_particle_data_value;
    spawn_tween_particle(pos, size, end_size, colour, end_colour, life);
}

/* ---- Gas vent ---- */

extern void draw_moby_animated_quad_layers(unsigned char *);
typedef struct VentVars {
    f32 width; /* 0x00: times the size of the picture */
    f32 height; /* 0x04 */
} VentVars;

enum VentState { VENT_START = 0, VENT_BLOWS = 1 };

/* A gas vent of Orxon (class 1378). Its air carries the hero up (Hero.vent_updraft). That is a box, 10 wide and 8 high,
   in the axes of the vent, up to y = 0.5. `hero + 80` is the middle of the hero (assumed). It draws the gas too, at any
   distance. From 8 away on it does not clear vent_updraft; reset_hero_to_idle does that too. */
void updraft_vent_update(Moby *m) {
    float v[4] __attribute__((aligned(16)));
    float mtx[16] __attribute__((aligned(16)));
    char *hero;
    unsigned int s = m->state;
    switch (s) {
        case VENT_START:
            m->state = VENT_BLOWS;
            m->flags |= MOBY_HIDDEN;
            m->visible = 0;
            break;
        case VENT_BLOWS:
            hero = &g_hero.motion.pos;
            if (fast_vec_dist(&m->pos, hero) < 8.0f) {
                FastVecSub(v, hero + 80, &m->pos);
                matrix_from_basis_rows(mtx, &m->rot_row0);
                transform_vector(v, v, mtx);
                if (-5.0f < v[0] && v[0] < 5.0f && 0.0f < v[2] && v[2] < 8.0f) {
                    if (v[1] < 0.5f) {
                        ((struct Hero *)(hero - 128))->vent_updraft = 1;
                    } else {
                        ((struct Hero *)(hero - 128))->vent_updraft = 0;
                    }
                } else if (0.0f < v[1]) {
                    g_hero.vent_updraft = 0;
                }
            }
            AddDrawCallback(draw_moby_animated_quad_layers, m);
            break;
    }
}
/* How each layer looks comes from tables of the level. */
#define EFFECT_GAS 44 /* number for GetEffectTex */

extern int quad_layer_count SDATA(quad_layer_count);
extern short quad_layer_alpha_a_selectors;
extern short quad_layer_alpha_b_selectors;
extern short quad_layer_alpha_c_selectors;
extern short quad_layer_alpha_d_selectors;
extern int quad_uv_animation_phase_input MACRO_ADDR;
extern int quad_layer_colors[];
extern float quad_layer_uv_phase_divisors[][2];
extern int quad_layer_uv_cosine_selectors[][2];
extern float quad_corner_base_uvs[][2];
extern QuadCorner l10_animated_quad_second_base_corners[];
extern QuadCorner l10_animated_quad_first_base_corners[];

extern long GetEffectTex_v(int) __asm__("func_001F4868");

/* GS_REG_ALPHA from its parts */
#define BLEND(a, b, c, d, fix)                                                                                \
    ((unsigned long)(a) | ((unsigned long)(b) << 2) | ((unsigned long)(c) << 4) | ((unsigned long)(d) << 6) | \
     ((unsigned long)(fix) << 32))

/* Draws the gas of a vent: layers of two pictures each, every layer 0.1 further back. Their textures slide in circles.
   The first picture has one colour, the second gets black (nothing) at two of its corners. */
void draw_moby_animated_quad_layers(unsigned char *m) {
    CornerQuad first, second;
    float transform[12] __attribute__((aligned(16)));
    float position[4] __attribute__((aligned(16)));
    float *scale;
    int pass, axis, c, i;
    float *pa, *pb, *qb;
    QuadCorner *s1, *s2;
    CornerQuad *sv;

    scale = ((float *)((Moby *)m)->pvars);
    copy_matrix_rotation(transform, &((Moby *)m)->rot_row0);
    qcopy(position, &((Moby *)m)->pos);
    position[3] = 1.0f;
    first.tex0 = GetEffectTex_v(EFFECT_GAS);
    first.tex1 = GS_TEX1_SMOOTH;
    first.clamp = GS_CLAMP_REPEAT;
    second.tex0 = GetEffectTex_v(EFFECT_GAS);
    second.tex1 = GS_TEX1_SMOOTH;
    second.clamp = GS_CLAMP_REPEAT;
    second.color[3] = 0;
    second.color[1] = 0;
    sv = &second;
    pb = (float *)sv;
    qb = (float *)sv;
    pa = (float *)&first;
    s1 = l10_animated_quad_first_base_corners;
    s2 = l10_animated_quad_second_base_corners;
    for (i = 0; i < 4; i++) {
        qcopy(pa, &s1[i]);
        qcopy(qb, s2);
        pa[0] = pa[0] * scale[0];
        pb[0] = pb[0] * scale[0];
        pa[2] = pa[2] * scale[1];
        pb[2] = pb[2] * scale[1];
        pa += 4;
        pb += 4;
        s2++;
        qb += 4;
    }
    for (pass = 0; pass < quad_layer_count; pass++) {
        int parity = pass & 1;
        int level;
        first.alpha =
            BLEND(((int *)&quad_layer_alpha_a_selectors)[parity], ((int *)&quad_layer_alpha_b_selectors)[parity],
                  ((int *)&quad_layer_alpha_c_selectors)[parity], ((int *)&quad_layer_alpha_d_selectors)[parity], 128);
        second.alpha =
            BLEND(((int *)&quad_layer_alpha_a_selectors)[parity], ((int *)&quad_layer_alpha_b_selectors)[parity],
                  ((int *)&quad_layer_alpha_c_selectors)[parity], ((int *)&quad_layer_alpha_d_selectors)[parity], 128);
        level = quad_layer_colors[pass];
        second.color[2] = level;
        second.color[0] = level;
        first.color[3] = level;
        first.color[2] = level;
        first.color[1] = level;
        first.color[0] = level;
        for (i = 0; i < 4; i++) {
            for (axis = 0; axis < 2; axis++) {
                int limit = truncate_float_to_s32(quad_layer_uv_phase_divisors[pass][axis] * 360.0f);
                float angle =
                    IntToFloat(quad_uv_animation_phase_input % limit) / quad_layer_uv_phase_divisors[pass][axis] -
                    180.0f;
                float delta;
                if (quad_layer_uv_cosine_selectors[pass][axis] != 0) {
                    delta = FastCos(angle * DEG_TO_RAD);
                } else {
                    delta = FastSin(angle * DEG_TO_RAD);
                }
                first.uv[i][axis] = quad_corner_base_uvs[i][axis] + delta * 0.125f;
            }
        }
        for (c = 0; c < 2; c++) {
            float step = (float)c * 0.125f;
            second.uv[0][c] = first.uv[1][c];
            second.uv[1][c] = first.uv[1][c] + step;
            second.uv[2][c] = first.uv[3][c];
            second.uv[3][c] = first.uv[3][c] + step;
        }
        draw_world_quad(&first, transform, 0);
        draw_world_quad(sv, transform, 0);
        {
            float *q = (float *)sv;
            float *p = (float *)&first;
            for (i = 0; i < 4; i++) {
                p[1] += 0.1f;
                q[1] += 0.1f;
                p += 4;
                q += 4;
            }
        }
    }
}
/* ---- Path camera ---- */

extern char *orxon_camera_descriptors MACRO_ADDR;

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002e3de8.c, FUN_L10_002f5a50. */
/* Lets path camera `index` of the level start, even when it ran before. */
void start_path_camera(int index) {
    PathCameraInfo *info;
    info = (PathCameraInfo *)((CameraDef *)orxon_camera_descriptors)[index].info;
    info->started = 1;
    info->finished = 0;
}
extern char *l10_paths[];

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002e3de8.c, FUN_L10_002f5a78. */
/* Whether the hero is in the place that starts the path camera. One with no place waits for start_path_camera. */
int is_hero_in_path_camera_place(char *camera, char *unused) {
    PathCameraInfo *info = CAMERA_INFO(PathCameraInfo, orxon_camera_descriptors, camera);

    if (info->clip_volume >= 0) {
        if (is_point_in_cuboid(hero_pos, info->clip_volume))
            return 1;
    } else if (info->cylinder >= 0) {
        if (is_point_in_cylinder(hero_pos, info->cylinder))
            return 1;
    } else if (info->sphere >= 0) {
        if (is_point_in_sphere((float *)hero_pos, info->sphere))
            return 1;
    } else if (info->area_path >= 0) {
        int path = info->area_path;
        if (point_in_path_xy((float *)hero_pos, &((CameraPath *)l10_paths[path])->points[0].x,
                             ((CameraPath *)l10_paths[path])->count))
            return 1;
    } else if (info->started != 0 && info->finished == 0) {
        return 1;
    }
    return 0;
}
extern char *orxon_camera_descriptors MACRO_ADDR;
extern char *l10_paths[];
extern char l10_camera_view[];

/* Starts the path camera: measures both paths, keeps the points that set a field of view, and takes over the view of
   the current camera. */
void initialize_path_camera(char *cam) {
    PathCameraInfo *info;
    PathCameraRun *run;
    PathCameraZoom *stops;
    f32 *fov;
    char *path;
    PathCameraState *saved;
    char *base;
    Camera *source;
    char *basis1;
    char *basis2;
    char *pos;
    char *view;
    float dist, angle;
    int i, next, path_index, n;

    info = CAMERA_INFO(PathCameraInfo, orxon_camera_descriptors, cam);
    info->started = 1;
    run = &((PathCameraState *)((Camera *)cam)->state_buf)->run;
    run->segment = 0;
    run->segment_dist = 0.0f;
    run->path_length = 0.0f;
    run->look_path_length = 0.0f;
    run->dist = 0.0f;
    run->stage = PATH_CAMERA_START;
    run->timer = scale_ticks(info->frames);

    stops = &((PathCameraState *)((Camera *)cam)->state_buf)->zoom;
    fov = ((PathCameraState *)((Camera *)cam)->state_buf)->zoom.fov;
    {
        int c;
        for (c = 0; c < 8; c++) {
            stops->fov[c] = 0.0f;
            stops->point[c] = -1;
        }
    }

    view = l10_camera_view;
    pos = (char *)&((Camera *)cam)->pos;
    basis1 = (char *)&((Camera *)cam)->basis[1];
    basis2 = (char *)&((Camera *)cam)->basis[2];
    angle = fast_atan2(1.0f, *(float *)(view + 176));
    stops->old_fov = angle + angle;

    /* A point can hold a field of view; more than 180 stands for the one from before. Its length takes that place. */
    path_index = info->path;
    if (path_index >= 0) {
        path = l10_paths[path_index];
        {
            /* KEPT: by offset. The plain index makes GCC count it in another way. */
            for (i = 0, n = 0; i < ((CameraPath *)path)->count; i++) {
                angle = *(float *)(path + (i << 4) + 28);
                if (0.0f < angle) {
                    fov[n] = angle;
                    if (180.0f < angle) {
                        fov[n] = stops->old_fov * 57.295776f;
                    }
                    stops->point[n] = i;
                    n++;
                }
                next = (i + 1) % ((CameraPath *)path)->count;
                dist = fast_vec_dist(path + (i * 16 + 16), path + (next * 16 + 16));
                *(float *)(path + (i << 4) + 28) = dist;
                if (i < ((CameraPath *)path)->count - 1) {
                    run->path_length = run->path_length + dist;
                }
            }
        }
    }

    if (info->frames > 0) {
        info->speed = run->path_length / IntToFloat(scale_ticks(info->frames)) * 60.0f;
    }

    path_index = info->look_path;
    if (path_index >= 0) {
        char *path2 = l10_paths[path_index];
        {
            int i2, off2, next2;
            for (i2 = 0; i2 < ((CameraPath *)path2)->count; i2++) {
                off2 = i2 * 16;
                next2 = (i2 + 1) % ((CameraPath *)path2)->count;
                dist = fast_vec_dist(path2 + (off2 + 16), &((CameraPath *)path2)->points[next2]);
                *(float *)(path2 + off2 + 28) = dist;
                if (i2 < ((CameraPath *)path2)->count - 1) {
                    run->look_path_length = run->look_path_length + dist;
                }
            }
        }
    }

    saved = (PathCameraState *)((Camera *)cam)->state_buf;
    saved->spring[0].stiffness = 0.03f;
    saved->spring[0].damping = 0.2f;
    clear_u64_value(saved->spring[0].vel);
    saved = (PathCameraState *)((Camera *)cam)->state_buf;
    saved->spring[1].stiffness = 0.03f;
    saved->spring[1].damping = 0.2f;
    clear_u64_value(saved->spring[1].vel);

    base = orxon_player_camera;
    source = *(char **)(base + 388);
    qcopy(pos, &source->pos);
    qcopy(cam, source);
    qcopy(basis1, &source->basis[1]);
    qcopy(basis2, &source->basis[2]);

    if (info->keep_hero_state == 0) {
        HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
    }
}
extern char *orxon_camera_descriptors MACRO_ADDR;
extern float l10_path_camera_transition_amount MACRO_ADDR;
extern char *orxon_mobys MACRO_ADDR;
extern char *l10_paths[];
extern int l10_path_flythrough_active MACRO_ADDR;
extern float orxon_view_params_fov_tan;
extern float orxon_player_camera_fade_rate;
extern char l10_camera_view[];
extern float l10_path_camera_anchor_offset_basis[];

extern int Spline_AdvanceByDistance_v(void *, void *, int *, float *, float, int) __asm__("func_L00_0025E860");

#define FADE_RATE 0.05f /* per frame, without g_frame_time: 20 frames */

/* Flies the path camera: fades out, moves along the path while it looks at a moby or along the second path, changes the
   field of view between the points that set one, and fades back to the old camera. */
void update_path_flythrough_camera(Camera *cam) {
    float va[4];
    float v1[4];
    float v2[4];
    float v3[4];
    int segment;
    float segment_dist;
    PathCameraState *state;
    PathCameraRun *run;
    PathCameraZoom *zoom;
    PathCameraInfo *info;
    char *path;
    short stage;

    state = (PathCameraState *)cam->state_buf;
    run = &state->run;
    zoom = &state->zoom;
    info = CAMERA_INFO(PathCameraInfo, orxon_camera_descriptors, cam);
    stage = run->stage;

    if (stage == PATH_CAMERA_START) {
        char *path_start;
        char *look_start;
        char *cam_pos;
        Moby *look_moby;
        float *offset;
        l10_path_camera_transition_amount += FADE_RATE;
        if (1.0f <= l10_path_camera_transition_amount) {
            path_start = l10_paths[info->path];
            look_start = l10_paths[info->look_path];
            cam_pos = (char *)&cam->pos;
            l10_path_camera_transition_amount = 1.0f;
            path_start = path_start + 16;
            l10_path_flythrough_active = 1;
            run->stage = PATH_CAMERA_FLY;
            qcopy(cam_pos, path_start);
            if (info->look_moby >= 0) {
                look_moby = orxon_mobys + (info->look_moby << 8);
                offset = info->look_offset;
                v1[0] = offset[0];
                v1[1] = offset[1];
                v1[2] = offset[2];
                v1[3] = 0.0f;
                transform_vector_by_basis(v1, v1, l10_path_camera_anchor_offset_basis);
                FastVecAdd(v2, &look_moby->pos, v1);
                FastVecSub(va, v2, cam_pos);
            } else {
                FastVecSub(va, look_start + 16, cam_pos);
            }
            FastVecScale(v1, &g_hero.gravity_dir, -1.0f);
            vec_scale_to_length(cam, va, 1.0f);
            FastVecCross(&cam->basis[1], cam, v1);
            vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
            FastVecCross(&cam->basis[2], &cam->basis[1], cam);
        }
        return;
    }
    if (stage == PATH_CAMERA_FADE) {
        float half_fov;
        float sine;
        float cosine;
        l10_path_camera_transition_amount += FADE_RATE;
        if (1.0f <= l10_path_camera_transition_amount) {
            run->stage = PATH_CAMERA_DONE;
            l10_path_camera_transition_amount = 1.0f;
            half_fov = zoom->old_fov * 0.5f;
            sine = FastSin(half_fov);
            cosine = FastCos(half_fov);
            orxon_view_params_fov_tan = sine / cosine;
            UpdateViewContext();
            info->finished = 1;
            orxon_player_camera_fade_rate = FADE_RATE;
            cam->transition_state = CAMERA_TRANSITION_CUT;
            l10_path_flythrough_active = 0;
            if (info->keep_hero_state == 0) {
                HeroEnterMoveState(HERO_STATE_IDLE, 1);
            }
        }
        if (info->move_in_fade == 0) {
            return;
        }
    } else if (stage == PATH_CAMERA_DONE) {
        return;
    } else {
        l10_path_camera_transition_amount -= FADE_RATE;
        if (l10_path_camera_transition_amount < 0.0f) {
            l10_path_camera_transition_amount = 0.0f;
        }
    }

    {
        float dist;
        float flown;
        int ends;
        int i;

        path = l10_paths[info->path];
        qcopy(va, &cam->pos);
        ends = Spline_AdvanceByDistance_v(path, &cam->pos, &run->segment, &run->segment_dist,
                                          info->speed * g_frame_time, 0);
        if (run->timer != 0) {
            if (FastDecTimer(&run->timer) != 0) {
                ends = 1;
            } else if (info->move_in_fade != 0) {
                short frames_left = run->timer;
                if (frames_left < scale_ticks(truncate_float_to_s32(20.0f))) {
                    ends = 1;
                }
            }
        }
        if (info->finished != 0) {
            ends = 1;
        }
        if (ends != 0) {
            run->stage = PATH_CAMERA_FADE;
            if (info->move_in_fade == 0) {
                return;
            }
        }
        for (i = 0; i < 7 && zoom->point[i] >= 0 && zoom->point[i + 1] >= 0; i++) {
            if (run->segment >= zoom->point[i] && run->segment < zoom->point[i + 1]) {
                char *view;
                float sum = 0.0f;
                float on_segment = run->segment_dist;
                float total;
                float fov;
                float half_fov;
                float sine;
                float cosine;
                int j;
                int j2;
                for (j = zoom->point[i]; j < run->segment; j++) {
                    sum = sum + ((CameraPath *)path)->points[j].w;
                }
                total = sum;
                sum = sum + on_segment;
                for (j2 = run->segment; j2 < zoom->point[i + 1]; j2++) {
                    total = total + ((CameraPath *)path)->points[j2].w;
                }
                fov = cosine_interpolate(zoom->fov[i], zoom->fov[i + 1], sum / total);
                half_fov = fov * DEG_TO_RAD * 0.5f;
                sine = FastSin(half_fov);
                cosine = FastCos(half_fov);
                view = l10_camera_view;
                *(float *)(view + 176) = sine / cosine;
                UpdateViewContext();
            }
        }
        dist = fast_vec_dist(va, &cam->pos);
        flown = run->dist + dist;
        run->dist = flown;
        if (info->look_moby >= 0) {
            Moby *look_moby = orxon_mobys + (info->look_moby << 8);
            float *offset = info->look_offset;
            v2[0] = offset[0];
            v2[1] = offset[1];
            v2[2] = offset[2];
            v2[3] = 0.0f;
            transform_vector_by_basis(v2, v2, l10_path_camera_anchor_offset_basis);
            FastVecAdd(v3, &look_moby->pos, v2);
            FastVecSub(v1, v3, &cam->pos);
        } else {
            char *look;
            dist = (flown / run->path_length) * run->look_path_length;
            look = l10_paths[info->look_path];
            segment = 0;
            segment_dist = 0.0f;
            Spline_AdvanceByDistance_v(look, v2, &segment, &segment_dist, dist, 0);
            /* Left from debugging: Profile_Mark does nothing. */
            ((void (*)(void *, float))Profile_Mark)(v2, 0.2f);
            Profile_Mark(look + 16, look + (((CameraPath *)look)->count << 4));
            FastVecSub(v1, v2, &cam->pos);
        }
        FastVecScale(v2, &g_hero.gravity_dir, -1.0f);
        vec_scale_to_length(cam, v1, 1.0f);
        FastVecCross(&cam->basis[1], cam, v2);
        vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
        FastVecCross(&cam->basis[2], &cam->basis[1], cam);
    }
}
extern char *orxon_camera_descriptors MACRO_ADDR;

/* CameraType.check of the path camera: NEVER when it has finished. The hero must be in its
   place, and in the state and control mode it asks for. */
int path_camera_may_start(Camera *camera, Camera *current) {
    PathCameraInfo *info = CAMERA_INFO(PathCameraInfo, orxon_camera_descriptors, camera);
    int mode;
    int state;
    if (info->finished != 0) {
        return CAMERA_CHECK_NEVER;
    }
    if (info->started != 0 && current->id != CAMERA_ID_PATH) {
        return CAMERA_CHECK_ALWAYS;
    }
    if (current != 0 && current->transition_state == CAMERA_TRANSITION_NONE &&
        (unsigned char)current->priority >= (unsigned char)camera->priority) {
        return CAMERA_CHECK_RULE_DECIDES;
    }
    if (is_hero_in_path_camera_place(camera, current) == 0) {
        return CAMERA_CHECK_RULE_DECIDES;
    }
    mode = info->required_control_mode;
    if (mode >= 0 && g_hero.state.control_mode != mode) {
        return CAMERA_CHECK_RULE_DECIDES;
    }
    state = info->required_hero_state;
    if (state >= 0 && g_hero.state.current != state) {
        return CAMERA_CHECK_RULE_DECIDES;
    }
    return CAMERA_CHECK_ALWAYS;
}
