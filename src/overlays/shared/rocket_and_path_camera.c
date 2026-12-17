/*
 * The Blarg ship's rocket, the updraft vent, and the camera that flies along a path (id 19), as used on Orxon.
 * Starts at 0x00299AF0 (was vendor_00299AF0.c).
 */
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
extern unsigned char g_hero[];
/* Vars of the rocket. */
typedef struct RocketVars {
    f32 vel[4];      /* 0x00 per frame */
    s32 owner;       /* 0x10 the moby that fired it */
    struct Moby *target; /* 0x14 it homes in on the hero in a vehicle only; it blows up when the target is gone */
    s32 timer;       /* 0x18 frames it has left */
    u8 pad1C[12];
    f32 yaw_speed;   /* 0x28 */
    f32 pitch_speed; /* 0x2C */
    s32 came_closer; /* 0x30 it has come closer to the hero since it was fired */
    s32 passed;      /* 0x34 it has played the sound of passing by */
    f32 hero_dist;   /* 0x38 in the last frame */
} RocketVars;

/* Vars of the moby with four spinning sprites. The arrays have one entry for each sprite. */
typedef struct {
    float pad00[4];
    float spin[4];       /* 0x10 a turn is 255 */
    float spin_speed[4]; /* 0x20 per frame */
    int timer[4];       /* 0x30 frames left of the colour, which goes there and back */
    float size[4];       /* 0x40 */
} L10SpriteData;

extern int truncate_float_to_s32(float);
extern char orxon_camera_pos[];

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/unclassified_00298940.c, FUN_L10_00298940. */
/* Draws the four spinning sprites of moby m, half a unit above it and a little toward the camera. */
void emit_moby_sprite_particles(char *m) {
    L10SpriteData *p = ((L10SpriteData *)((Moby *)m)->pvars);
    float d[4] __attribute__((aligned(16)));
    float e[4] __attribute__((aligned(16)));
    int i, col;
    float f;

    ((Moby *)m)->pos.z += 0.5f;
    FastVecSub(d, orxon_camera_pos, &((Moby *)m)->pos);
    vec_scale_to_length(d, d, -0.3f);
    vec_scale_to_length(e, d, 0.1f);
    FastVecAdd(d, d, &((Moby *)m)->pos);
    ((Moby *)m)->pos.z -= 0.5f;
    for (i = 0; i < 4; i++) {
        float h = p->spin[i] + p->spin_speed[i];
        p->spin[i] = h;
        if (255.0f <= h) {
            p->spin[i] = h - 255.0f;
        } else if (h <= 0.0f) {
            p->spin[i] = h + 255.0f;
        }
        if (fast_dec_timer(&p->timer[i])) {
            p->timer[i] = scale_ticks(255);
        }
        f = IntToFloat(scale_ticks(255) - p->timer[i]);
        f = f / (float)scale_ticks(255);
        col = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - f));
        spawn_timed_hero_relative_particle(d, col, truncate_float_to_s32(p->spin[i]) & 0xFF, 53, 1, 2, 0, p->size[i]);
        FastVecAdd(d, d, e);
    }
}

/* Fires a rocket from pos with speed vel, which lives c ticks. a is the moby that fires it and b the target. Returns
   the rocket, or 0 when there is no free moby. */
char *spawn_blarg_ship_rocket(float scale, void *vel, void *pos, int a, int b, int c) {
    Moby *m = (Moby *)((char *)CreateMoby(819));
    RocketVars *d;
    if (m) {
        m->scale = m->scale * scale;
        m->update_dist = 255;
        m->draw_dist = 126;
        d = (RocketVars *)m->pvars;
        m->visible = 1;
        m->state = 1;
        qcopy(&m->pos, pos);
        qcopy(d->vel, vel);
        d->timer = scale_ticks(c);
        d->owner = a;
        *(s32 *)&d->target = b;
        *(s32 *)&d->yaw_speed = 0;
        d->hero_dist = fast_vec_dist(&m->pos, &((struct Hero *)g_hero)->motion.pos);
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
extern unsigned char g_hero[];
extern char hero_pos[];

extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

extern float SpringTurn_v(float, float, float, float, float, float *) __asm__("func_L00_00259148");
extern void BuildSphericalOffset_v(float, float, float, void *) __asm__("func_00215C00");

extern void PostHitMessage_v(float, int, void *, int, void *, void *) __asm__("func_L00_0025AC00");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/00298940.c, FUN_L10_002cc2e8. */
/* Moves the rocket. It turns toward the place where it can hit the hero's vehicle, leaves smoke, and makes a sound
   when it passes close by. It blows up on a hit, when its time is over, or when its target is gone. */
void rocket_819_update(Moby *m) {
    RocketVars *d = (RocketVars *)m->pvars;
    float pos0[4] __attribute__((aligned(16)));
    float c[4] __attribute__((aligned(16)));
    float diff[4] __attribute__((aligned(16)));
    float hv[4] __attribute__((aligned(16)));
    float tp[4] __attribute__((aligned(16)));
    float aim[4] __attribute__((aligned(16)));
    float speed, a, b, s, r1, r2, t, yaw, pitch, dist;
    char *p;
    struct Hero *g;
    char *tg;
    float h;
    char *tb;

    switch ((unsigned char)*(char *)&m->state) {
        case 1:
            qcopy(pos0, &m->pos);
            if (d->target == 0 || d->target->state == 254 || d->target->state == 253)
                m->state = 2;
            p = (char *)&m->pos;
            g = (struct Hero *)g_hero;
            if ((unsigned char)(g->vehicle_mode - 1) < 2 && (tg = (char *)d->target) == *(char **)&g->moby) {
                speed = FastVecLength(d);
                qcopy(tp, &((Moby *)tg)->pos);
                h = probe_ground_height(tp, 0, 0.5f) + 0.2f;
                *(Q_cc2e8 *)hv = *(Q_cc2e8 *)&g->motion.displacement;
                hv[2] = 0.0f;
                tp[2] = h;
                if (g->vehicle_mode == HERO_AS_GIANT_CLANK)
                    tp[2] = h + 2.0f;
                FastVecSub(diff, tp, p);
                /* The times at which the rocket can meet the vehicle are the answers of a quadratic equation. */
                a = speed * speed - lensq_cc2e8(hv);
                b = (hv[0] * diff[0] + hv[1] * diff[1] + hv[2] * diff[2]) * -2.0f;
                s = square_root(b * b - a * 4.0f * -lensq_cc2e8(diff));
                r1 = (-b + s) / (a + a);
                r2 = (-b - s) / (a + a);
                if (r1 > 0.0f && r2 > 0.0f) {
                    if (r1 > r2)
                        t = r1;
                    else
                        t = r2;
                } else if (r1 > 0.0f) {
                    t = r1;
                } else {
                    t = -1.0f;
                    if (r2 > 0.0f)
                        t = r2;
                }
                if (t > 0.0f) {
                    FastVecScale(aim, hv, t);
                    FastVecAdd(aim, aim, diff);
                    yaw = fast_atan2(aim[0], aim[1]);
                    pitch = -fast_atan2(vector_length_xy(aim), aim[2]);
                } else {
                    yaw = fast_atan2(diff[0], diff[1]);
                    pitch = -fast_atan2(vector_length_xy(diff), diff[2]);
                }
                m->rot.z = SpringTurn_v(m->rot.z, yaw, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180),
                                        g_frame_time * DEG(360), &d->yaw_speed);
                m->rot.y = SpringTurn_v(m->rot.y, pitch, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180),
                                        g_frame_time * DEG(360), &d->pitch_speed);
                m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(360));
                BuildSphericalOffset_v(speed, m->rot.z, -m->rot.y, d);
            }
            clear_u64_value(c);
            spawn_growing_spark_particle(p, c, 0x6F00AFFF, 255, scale_ticks(random_int_between(15, 22)), 40,
                                         random_int_between(20, 35), 1);
            spawn_growing_spark_particle(p, c, 0x1FFFFFFF, 0x4F4F4F, scale_ticks(random_int_between(30, 60)), 40,
                                         random_int_between(50, 75), 0);
            dist = fast_vec_dist(p, hero_pos);
            FastVecAdd(p, p, d);
            if (d->passed == 0 && d->came_closer != 0 && d->hero_dist < dist && dist < 5.0f) {
                Moby_PlaySound(0, 0, m);
                d->passed = 1;
            }
            if (dist < d->hero_dist)
                d->came_closer = 1;
            d->hero_dist = dist;
            if (coll_line(p, pos0, 0x10, d->owner, 0)) {
                tb = ground_hit;
                if (*(int *)(tb + 0x18) != d->owner) {
                    if (*(int *)(tb + 0x18) != 0) {
                        vec_set_length_xy(diff, d, 1.0f);
                        d->vel[2] = 1.0f;
                        PostHitMessage_v(1.0f, *(int *)(tb + 0x18), m, 0x10003, tb + 0x20, diff);
                    }
                    m->state = 2;
                }
            }
            if (fast_dec_timer(&d->timer))
                m->state = 2;
            break;
        case 2:
            if (g_current_level_index != LEVEL_ORXON)
                spawn_small_explosion(m, &m->pos, -1, 0.25f, 13.0f);
            else
                spawn_small_explosion(m, &m->pos, -1, 0.25f, 0.0f);
            Sound_PlayClassSound(0, 0, m, 153);
            DeleteMoby(m);
            break;
    }
}

extern float type_52_particle_offset_radius_upper_bound SDATA(type_52_particle_offset_radius_upper_bound);
extern float type_52_particle_scale_upper_bound SDATA(type_52_particle_scale_upper_bound);
extern float type_52_particle_random_value_upper_bound SDATA(type_52_particle_random_value_upper_bound);
extern int type_52_particle_divisor_lower_bound SDATA(type_52_particle_divisor_lower_bound);
extern int type_52_particle_divisor_upper_bound SDATA(type_52_particle_divisor_upper_bound);
extern int type_52_particle_header_value SDATA(type_52_particle_header_value);
extern int type_52_particle_data_value SDATA(type_52_particle_data_value);

/* Spawns a particle of type 52 at a random place around moby, just above the ground. */
void spawn_type_52_particle_near_moby(char *moby) {
    float v[3];
    int g, h;
    float a = random_angle_radians();
    float b = random_float_between(0.0f, type_52_particle_offset_radius_upper_bound);
    float c = random_float_between(0.0f, type_52_particle_scale_upper_bound);
    float d = random_float_between(type_52_particle_scale_upper_bound, type_52_particle_random_value_upper_bound);
    int e = random_int_between(type_52_particle_divisor_lower_bound, type_52_particle_divisor_upper_bound);
    v[0] = FastCos(a) * b;
    v[1] = FastSin(a) * b;
    v[2] = 0.0f;
    FastVecAdd(v, v, &((Moby *)moby)->pos.x);
    v[2] = v[2] + 0.025f;
    g = type_52_particle_header_value;
    h = type_52_particle_data_value;
    spawn_type_52_particle(v, c, d, g, h, e);
}

extern void draw_moby_animated_quad_layers(unsigned char *);
/* The updraft vent: tells the hero when the hero is in its air, and draws it. The test is made in the
   vent's own axes, with a box 10 wide and 8 high, and a hero who is in front of the vent (y of 0.5 or more) is not
   in the air. */
void updraft_vent_update(unsigned char *m) {
    float v[4] __attribute__((aligned(16)));
    float mtx[16] __attribute__((aligned(16)));
    char *hero;
    unsigned int s = ((Moby *)m)->state;
    switch (s) {
        case 0:
            ((Moby *)m)->state = 1;
            ((Moby *)m)->flags |= 1;
            ((Moby *)m)->visible = 0;
            break;
        case 1:
            hero = &((struct Hero *)g_hero)->motion.pos;
            if (fast_vec_dist(&((Moby *)m)->pos, hero) < 8.0f) {
                FastVecSub(v, hero + 0x50, &((Moby *)m)->pos);
                matrix_from_basis_rows(mtx, &((Moby *)m)->rot_row0);
                transform_vector(v, v, mtx);
                if (-5.0f < v[0] && v[0] < 5.0f && 0.0f < v[2] && v[2] < 8.0f) {
                    if (v[1] < 0.5f) {
                        ((struct Hero *)(hero - 0x80))->vent_updraft = 1;
                    } else {
                        ((struct Hero *)(hero - 0x80))->vent_updraft = 0;
                    }
                } else if (0.0f < v[1]) {
                    ((struct Hero *)g_hero)->vent_updraft = 0;
                }
            }
            AddDrawCallback(draw_moby_animated_quad_layers, m);
            break;
    }
}
typedef struct {
    float v[4];
} V4_2EA578;
typedef struct {
    V4_2EA578 corner[4];
    int col[4];
    float uv[4][2];
    long unk70, tex, unk80, unk88;
} Quad;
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
extern V4_2EA578 l10_animated_quad_second_base_corners[];
extern V4_2EA578 l10_animated_quad_first_base_corners[];

extern long GetEffectTex_v(int) __asm__("func_001F4868");

#define ALPHA_2EA578(a, b, c, d, fix)                                                                         \
    ((unsigned long)(a) | ((unsigned long)(b) << 2) | ((unsigned long)(c) << 4) | ((unsigned long)(d) << 6) | \
     ((unsigned long)(fix) << 32))

/* Draws the air of the vent: layers of two quads each, every layer 0.1 further, with textures that slide in circles. */
void draw_moby_animated_quad_layers(unsigned char *m) {
    Quad first, second;
    float transform[12] __attribute__((aligned(16)));
    float position[4] __attribute__((aligned(16)));
    float *scale;
    int pass, axis, c, i;
    float *pa, *pb, *qb;
    V4_2EA578 *s1, *s2;
    Quad *sv;

    scale = ((float *)((Moby *)m)->pvars);
    copy_matrix_rotation(transform, &((Moby *)m)->rot_row0);
    qcopy(position, &((Moby *)m)->pos);
    position[3] = 1.0f;
    first.tex = GetEffectTex_v(44);
    first.unk80 = 0xFF9000000260L;
    first.unk70 = 0;
    second.tex = GetEffectTex_v(44);
    second.unk80 = 0xFF9000000260L;
    second.unk70 = 0;
    second.col[3] = 0;
    second.col[1] = 0;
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
        first.unk88 = ALPHA_2EA578(
            ((int *)&quad_layer_alpha_a_selectors)[parity], ((int *)&quad_layer_alpha_b_selectors)[parity],
            ((int *)&quad_layer_alpha_c_selectors)[parity], ((int *)&quad_layer_alpha_d_selectors)[parity], 0x80);
        second.unk88 = ALPHA_2EA578(
            ((int *)&quad_layer_alpha_a_selectors)[parity], ((int *)&quad_layer_alpha_b_selectors)[parity],
            ((int *)&quad_layer_alpha_c_selectors)[parity], ((int *)&quad_layer_alpha_d_selectors)[parity], 0x80);
        level = quad_layer_colors[pass];
        second.col[2] = level;
        second.col[0] = level;
        first.col[3] = level;
        first.col[2] = level;
        first.col[1] = level;
        first.col[0] = level;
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
extern char *l10_descriptor_table MACRO_ADDR;

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002e3de8.c, FUN_L10_002f5a50. */
/* Lets path camera i start. */
void activate_descriptor(int i) {
    PathCameraInfo *q;
    q = (PathCameraInfo *)((CameraDef *)l10_descriptor_table)[i].info;
    q->started = 1;
    q->finished = 0;
}
extern char *l10_paths[];

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002e3de8.c, FUN_L10_002f5a78. */
/* Whether the hero is in the place that starts the path camera. One with no place waits for activate_descriptor. */
int check_descriptor_hero_trigger(char *moby, char *unused) {
    PathCameraInfo *e = CAMERA_INFO(PathCameraInfo, l10_descriptor_table, moby);

    if (e->clip_volume >= 0) {
        if (is_point_in_cuboid(hero_pos, e->clip_volume))
            return 1;
    } else if (e->cylinder >= 0) {
        if (is_point_in_cylinder(hero_pos, e->cylinder))
            return 1;
    } else if (e->sphere >= 0) {
        if (is_point_in_sphere((float *)hero_pos, e->sphere))
            return 1;
    } else if (e->area_path >= 0) {
        int i = e->area_path;
        if (point_in_path_xy((float *)hero_pos, &((CameraPath *)l10_paths[i])->points[0].x,
                             ((CameraPath *)l10_paths[i])->count))
            return 1;
    } else if (e->started != 0 && e->finished == 0) {
        return 1;
    }
    return 0;
}
extern char *l10_descriptor_table MACRO_ADDR;
extern char *l10_paths[];
extern char l10_camera_view[];

/* Starts the path camera: measures both paths, keeps the points that set a field of view, and takes over the view of
   the current camera. */
void initialize_path_camera(char *cam) {
    PathCameraInfo *rec;
    PathCameraRun *run;
    PathCameraZoom *stops;
    f32 *fov;
    char *path;
    PathCameraState *saved;
    char *base;
    char *source;
    char *m1;
    char *m2;
    char *pos;
    char *cf;
    float d, f;
    int i, k, idx, n;

    rec = CAMERA_INFO(PathCameraInfo, l10_descriptor_table, cam);
    rec->started = 1;
    run = &((PathCameraState *)((Camera *)cam)->state_buf)->run;
    run->segment = 0;
    run->segment_dist = 0.0f;
    run->path_length = 0.0f;
    run->look_path_length = 0.0f;
    run->dist = 0.0f;
    run->stage = PATH_CAMERA_START;
    run->timer = scale_ticks(rec->frames);

    stops = &((PathCameraState *)((Camera *)cam)->state_buf)->zoom;
    fov = ((PathCameraState *)((Camera *)cam)->state_buf)->zoom.fov;
    {
        int c;
        for (c = 0; c < 8; c++) {
            stops->fov[c] = 0.0f;
            stops->point[c] = -1;
        }
    }

    cf = l10_camera_view;
    pos = (char *)&((Camera *)cam)->pos;
    m1 = (char *)&((Camera *)cam)->basis[1];
    m2 = (char *)&((Camera *)cam)->basis[2];
    f = fast_atan2(1.0f, *(float *)(cf + 0xB0));
    stops->old_fov = f + f;

    /* A point can hold a field of view; more than 180 stands for the one from before. Its length takes that place. */
    idx = rec->path;
    if (idx >= 0) {
        path = l10_paths[idx];
        {
            /* KEPT: by offset. The plain index makes GCC count it in another way. */
            for (i = 0, n = 0; i < ((CameraPath *)path)->count; i++) {
                f = *(float *)(path + (i << 4) + 0x1C);
                if (0.0f < f) {
                    fov[n] = f;
                    if (180.0f < f) {
                        fov[n] = stops->old_fov * 57.295776f;
                    }
                    stops->point[n] = i;
                    n++;
                }
                k = (i + 1) % ((CameraPath *)path)->count;
                d = fast_vec_dist(path + (i * 16 + 0x10), path + (k * 16 + 0x10));
                *(float *)(path + (i << 4) + 0x1C) = d;
                if (i < ((CameraPath *)path)->count - 1) {
                    run->path_length = run->path_length + d;
                }
            }
        }
    }

    if (rec->frames > 0) {
        rec->speed = run->path_length / IntToFloat(scale_ticks(rec->frames)) * 60.0f;
    }

    idx = rec->look_path;
    if (idx >= 0) {
        char *path2 = l10_paths[idx];
        {
            int i2, off2, k2;
            for (i2 = 0; i2 < ((CameraPath *)path2)->count; i2++) {
                off2 = i2 * 16;
                k2 = (i2 + 1) % ((CameraPath *)path2)->count;
                d = fast_vec_dist(path2 + (off2 + 0x10), &((CameraPath *)path2)->points[k2]);
                *(float *)(path2 + off2 + 0x1C) = d;
                if (i2 < ((CameraPath *)path2)->count - 1) {
                    run->look_path_length = run->look_path_length + d;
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
    source = *(char **)(base + 0x184);
    qcopy(pos, &((Camera *)source)->pos);
    qcopy(cam, source);
    qcopy(m1, &((Camera *)source)->basis[1]);
    qcopy(m2, &((Camera *)source)->basis[2]);

    if (rec->keep_hero_state == 0) {
        HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
    }
}
extern char *l10_descriptor_table MACRO_ADDR;
extern float l10_path_camera_transition_amount MACRO_ADDR;
extern char *orxon_mobys MACRO_ADDR;
extern char *l10_paths[];
extern int l10_path_flythrough_active MACRO_ADDR;
extern float orxon_view_params_fov_tan;
extern float orxon_player_camera_fade_rate;
extern char l10_camera_view[];
extern float l10_path_camera_anchor_offset_basis[];

extern int Spline_AdvanceByDistance_v(void *, void *, int *, float *, float, int) __asm__("func_L00_0025E860");

extern void Profile_Mark_v(void *, void *) __asm__("func_001E9768");

/* Flies the path camera: fades out, moves along the path while it looks at a moby or along the second path, changes the
   field of view between the points that set one, and fades back to the old camera. */
void update_path_flythrough_camera(char *moby) {
    float va[4];
    float v1[4];
    float v2[4];
    float v3[4];
    int ia;
    float ib;
    PathCameraState *dat;
    PathCameraRun *f;
    PathCameraZoom *k;
    PathCameraInfo *e;
    char *g;
    short st;
    float t;

    dat = (PathCameraState *)((Camera *)moby)->state_buf;
    f = &dat->run;
    k = &dat->zoom;
    e = CAMERA_INFO(PathCameraInfo, l10_descriptor_table, moby);
    st = f->stage;

    if (st == PATH_CAMERA_START) {
        char *a;
        char *b;
        char *pm;
        char *gb;
        float *c3;
        l10_path_camera_transition_amount += 0.05f;
        if (1.0f <= l10_path_camera_transition_amount) {
            a = l10_paths[e->path];
            b = l10_paths[e->look_path];
            pm = (char *)&((Camera *)moby)->pos;
            l10_path_camera_transition_amount = 1.0f;
            a = a + 0x10;
            l10_path_flythrough_active = 1;
            f->stage = PATH_CAMERA_FLY;
            qcopy(pm, a);
            if (e->look_moby >= 0) {
                gb = orxon_mobys + (e->look_moby << 8);
                c3 = e->look_offset;
                v1[0] = c3[0];
                v1[1] = c3[1];
                v1[2] = c3[2];
                v1[3] = 0.0f;
                transform_vector_by_basis(v1, v1, l10_path_camera_anchor_offset_basis);
                FastVecAdd(v2, &((struct Moby *)gb)->pos, v1);
                FastVecSub(va, v2, pm);
            } else {
                FastVecSub(va, b + 0x10, pm);
            }
            FastVecScale(v1, &((struct Hero *)g_hero)->gravity_dir, -1.0f);
            vec_scale_to_length(moby, va, 1.0f);
            FastVecCross(&((Camera *)moby)->basis[1], moby, v1);
            vec_scale_to_length(&((Camera *)moby)->basis[1], &((Camera *)moby)->basis[1], 1.0f);
            FastVecCross(&((Camera *)moby)->basis[2], &((Camera *)moby)->basis[1], moby);
        }
        return;
    }
    if (st == PATH_CAMERA_FADE) {
        float x;
        float aa;
        float bb;
        l10_path_camera_transition_amount += 0.05f;
        if (1.0f <= l10_path_camera_transition_amount) {
            f->stage = PATH_CAMERA_DONE;
            l10_path_camera_transition_amount = 1.0f;
            x = k->old_fov * 0.5f;
            aa = FastSin(x);
            bb = FastCos(x);
            orxon_view_params_fov_tan = aa / bb;
            UpdateViewContext();
            e->finished = 1;
            orxon_player_camera_fade_rate = 0.05f;
            ((Camera *)moby)->transition_state = CAMERA_TRANSITION_CUT;
            l10_path_flythrough_active = 0;
            if (e->keep_hero_state == 0) {
                HeroEnterMoveState(HERO_STATE_IDLE, 1);
            }
        }
        if (e->move_in_fade == 0) {
            return;
        }
    } else if (st == PATH_CAMERA_DONE) {
        return;
    } else {
        l10_path_camera_transition_amount -= 0.05f;
        if (l10_path_camera_transition_amount < 0.0f) {
            l10_path_camera_transition_amount = 0.0f;
        }
    }

    {
        float d;
        float nv;
        int rr;
        int i;

        g = l10_paths[e->path];
        qcopy(va, &((Camera *)moby)->pos);
        rr = Spline_AdvanceByDistance_v(g, &((Camera *)moby)->pos, &f->segment, &f->segment_dist,
                                        e->speed * g_frame_time, 0);
        if (f->timer != 0) {
            if (FastDecTimer(&f->timer) != 0) {
                rr = 1;
            } else if (e->move_in_fade != 0) {
                short s16 = f->timer;
                if (s16 < scale_ticks(truncate_float_to_s32(20.0f))) {
                    rr = 1;
                }
            }
        }
        if (e->finished != 0) {
            rr = 1;
        }
        if (rr != 0) {
            f->stage = PATH_CAMERA_FADE;
            if (e->move_in_fade == 0) {
                return;
            }
        }
        for (i = 0; i < 7 && k->point[i] >= 0 && k->point[i + 1] >= 0; i++) {
            if (f->segment >= k->point[i] && f->segment < k->point[i + 1]) {
                char *cam;
                float sum = 0.0f;
                float fv = f->segment_dist;
                float total;
                float r;
                float m;
                float aa;
                float bb;
                int j;
                int j2;
                for (j = k->point[i]; j < f->segment; j++) {
                    sum = sum + ((CameraPath *)g)->points[j].w;
                }
                total = sum;
                sum = sum + fv;
                for (j2 = f->segment; j2 < k->point[i + 1]; j2++) {
                    total = total + ((CameraPath *)g)->points[j2].w;
                }
                r = cosine_interpolate(k->fov[i], k->fov[i + 1], sum / total);
                m = r * DEG_TO_RAD * 0.5f;
                aa = FastSin(m);
                bb = FastCos(m);
                cam = l10_camera_view;
                *(float *)(cam + 0xB0) = aa / bb;
                UpdateViewContext();
            }
        }
        d = fast_vec_dist(va, &((Camera *)moby)->pos);
        nv = f->dist + d;
        f->dist = nv;
        if (e->look_moby >= 0) {
            char *b17 = orxon_mobys + (e->look_moby << 8);
            float *c3 = e->look_offset;
            v2[0] = c3[0];
            v2[1] = c3[1];
            v2[2] = c3[2];
            v2[3] = 0.0f;
            transform_vector_by_basis(v2, v2, l10_path_camera_anchor_offset_basis);
            FastVecAdd(v3, &((struct Moby *)b17)->pos, v2);
            FastVecSub(v1, v3, &((Camera *)moby)->pos);
        } else {
            char *h;
            d = (nv / f->path_length) * f->look_path_length;
            h = l10_paths[e->look_path];
            ia = 0;
            ib = 0.0f;
            Spline_AdvanceByDistance_v(h, v2, &ia, &ib, d, 0);
            ((void (*)(void *, float))Profile_Mark_v)(v2, 0.2f);
            Profile_Mark_v(h + 0x10, h + (((CameraPath *)h)->count << 4));
            FastVecSub(v1, v2, &((Camera *)moby)->pos);
        }
        FastVecScale(v2, &((struct Hero *)g_hero)->gravity_dir, -1.0f);
        vec_scale_to_length(moby, v1, 1.0f);
        FastVecCross(&((Camera *)moby)->basis[1], moby, v2);
        vec_scale_to_length(&((Camera *)moby)->basis[1], &((Camera *)moby)->basis[1], 1.0f);
        FastVecCross(&((Camera *)moby)->basis[2], &((Camera *)moby)->basis[1], moby);
    }
}
extern char *l10_descriptor_table MACRO_ADDR;

/* Whether the path camera wants to be current: -1 never (it has finished), 0 no, 1 yes. The hero must be in its
   place, and in the state and control mode it asks for. */
int evaluate_descriptor_eligibility(char *descriptor_owner, char *comparison_object) {
    PathCameraInfo *info = CAMERA_INFO(PathCameraInfo, l10_descriptor_table, descriptor_owner);
    int x;
    int y;
    if (info->finished != 0) {
        return -1;
    }
    if (info->started != 0 && ((Camera *)comparison_object)->id != CAMERA_ID_PATH) {
        return 1;
    }
    if (comparison_object != 0 && ((Camera *)comparison_object)->transition_state == CAMERA_TRANSITION_NONE &&
        (unsigned char)((Camera *)comparison_object)->priority >=
            (unsigned char)((Camera *)descriptor_owner)->priority) {
        return 0;
    }
    if (check_descriptor_hero_trigger(descriptor_owner, comparison_object) == 0) {
        return 0;
    }
    x = info->required_control_mode;
    if (x >= 0 && ((struct Hero *)g_hero)->state.control_mode != x) {
        return 0;
    }
    y = info->required_hero_state;
    if (y >= 0 && ((struct Hero *)g_hero)->state.current != y) {
        return 0;
    }
    return 1;
}
