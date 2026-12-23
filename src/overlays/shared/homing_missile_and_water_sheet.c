/* What flies over Pokitaru and shoots there, and its sea. The missiles of the jet (class FIGHTER_JET_MISSILE), the
   shots of the Blarg ships (BLARG_SHIP_SHOT), a rocket (ROCKET_1034), the raritanium to pick up, the sea
   (OCEAN_POKITARU), and the switch for the power slam (THRUSTER_PACK_LOCK).

   And functions that ship_flight_and_oil_tanker.c and the jets of other levels call: pictures on the screen for the
   sight of the jet, the flames of its engines, and the trails, the hits and the path of the Blarg ships. Starts at
   0x002C99E0. */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "asm_functions/level_08.h"
#include "asm_functions/shared_levels.h"
#include "data/level_11.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "structs/small_records.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "core/libc/sprintf.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "pvars/blarg_ship.h"
#include "pvars/ship_shot.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/display.h"
#include "structs/particle.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/view.h"
#include "structs/water_pool.h"
#include "structs/world_quad.h"
#include "pvars/ship_rocket.h"
#include "pvars/pokitaru.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "game/system/stub.h"
#include "enums/help_record.h"

extern Hero g_hero;
extern u8 hero_pos[]; /* g_hero.motion.pos */
extern ScreenExtent g_screen_extent;
extern CameraSystem l11_camera;
extern Vec4 pokitaru_coll_hit_normal; /* CollisionHit.normal */
extern Moby *pokitaru_mobys MACRO_ADDR;

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int pokitaru_frame_count MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;

extern MoveUsage help_records[]; /* by help message: how often it was shown */
extern u8 help_stats_base[];
extern u8 hero_globals_base[];
extern u8 gCheats[] MACRO_ADDR; /* by CheatId */

extern int truncate_float_to_s32(float);
extern void libc_memset(void *, int, int);

/* Moby.state from which a moby is being deleted. */
#define IS_GONE(moby) ((moby) == 0 || (moby)->state == MOBY_FREE || (moby)->state == MOBY_DELETED)

#define IS_THERE(moby) ((moby) != 0 && (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED)

/* A moby this close to the edge of the level is deleted. */
#define OUT_OF_LEVEL(pos) \
    ((pos).x < 2.0f || (pos).x > 1021.0f || (pos).y < 2.0f || (pos).y > 1021.0f || (pos).z < 2.0f || (pos).z > 1021.0f)

/* Goes over to the animation, unless it plays already. */
#define BLEND_TO(moby, anim, ticks) \
    if ((moby)->next_seq != (anim)) \
        MobyBlendAnimation(moby, anim, 0, scale_ticks(ticks));

/* A random direction; the length is not even. */
#define RANDOM_DIRECTION(vector)                       \
    (vector).q = 0;                                    \
    (vector).f[0] = random_float_between(-1.0f, 1.0f); \
    (vector).f[1] = random_float_between(-1.0f, 1.0f); \
    (vector).f[2] = random_float_between(-1.0f, 1.0f);

/* Five sparks fly off the wall that a shot hit, half as wide apart as they are fast. */
#define BURST_INTO_SPARKS                                                                                        \
    for (i = 0; i < 5; i++) {                                                                                    \
        RANDOM_DIRECTION(way)                                                                                    \
        spark = way;                                                                                             \
        reflect_vector(&way, &vars->velocity, &pokitaru_coll_hit_normal);                                        \
        vec_scale_to_length(&spark, &spark, FastVecLength(&way) * 0.5f);                                         \
        FastVecAdd(&spark, &way, &spark);                                                                        \
        vec_scale_to_length(&spark, &spark, random_float_between(g_frame_time * 5.0f, g_frame_time * 9.0f));     \
        spawn_fading_particle(&m->pos, &spark, 0x7F2F4F6F, random_int_between(scale_ticks(10), scale_ticks(15)), \
                              90000.0f);                                                                         \
    }

/* The places of a group of mobys in the array of all of them; the last one has the top bit set. */
#define GROUP_INDEX 0x7FFF

/* A place on the screen for the GS; x and y are in sixteenths of a pixel, from the top left of the picture. */
#define POINT_ON(screen, x, y) \
    ((unsigned long)((x) + (screen)->left - 8) | ((unsigned long)((y) + (screen)->top - 8) << 16))

LINKER_REMNANT("asm/overlays", func_L11_002C99E0);

/* ---- Raritanium ---- */

extern u8 special_item_raritanium[];
extern char pokitaru_banner_text[];
extern char raritanium_acquired_text[];
extern int pokitaru_banner_frames_left MACRO_ADDR;

/* Raritanium: the hero picks it up by coming close, and a message says so for three seconds.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002c8830.c, FUN_L11_002cb790. */
void raritanium_pickup_update(Moby *m) {
    if (fast_vec_dist(&m->pos, hero_pos) < 2.0f) {
        special_item_raritanium[0] = 1;
        sprintf(pokitaru_banner_text, raritanium_acquired_text);
        pokitaru_banner_frames_left = scale_ticks(180);
        DeleteMoby(m);
    }
}

/* ---- Missiles and shots ---- */

extern Moby *pokitaru_updated_mobys MACRO_ADDR;

/* The creature that is easiest to hit from `pos` with a missile that looks along `rot`, 0 none. It must be closer than
   `range` over the ground, and not further off to the side or up and down than `max_yaw` and `max_pitch`. */
Moby *select_homing_missile_target(float *pos, float *rot, float max_yaw, float max_pitch, float range) {
    Moby *best = 0;
    char *other_pos;
    Moby *other = pokitaru_updated_mobys;
    float best_score = 10.0f;
    while (other != 0) {
        if ((other->flags & MOBY_IS_TARGET) && other != 0 && other->pclass != 0 &&
            other->pclass->type == MOBY_TYPE_CREATURE) {
            float distance;
            other_pos = (char *)&other->pos;
            distance = vec_distance_xy(pos, other_pos);
            if (distance < range) {
                float aim[4];
                float yaw, pitch, pitch_off, score;
                qcopy(aim, other_pos);
                /* Aim 0.4 above its feet. Both angles count as squares. */
                aim[2] = aim[2] + 0.4f;
                yaw = FastDiffRots(rot[2], fast_atan2(aim[0] - pos[0], aim[1] - pos[1]));
                yaw = yaw * yaw;
                if (yaw < max_yaw * max_yaw) {
                    /* BUG: rot[1] of a missile is less than 0 when it climbs, this angle is more than 0. A target
                       straight ahead of one that climbs or dives counts as off by twice its slope. */
                    pitch_off = FastDiffRots(rot[1], fast_atan2(distance, aim[2] - pos[2]));
                    pitch = pitch_off * pitch_off;
                    if (pitch < max_pitch * max_pitch) {
                        /* The lowest score wins: the distance, and the angles only when both are off. */
                        score = yaw * pitch * 30.0f;
                        score = score + square_root(fast_vec_dist(pos, aim));
                        if (score < best_score) {
                            best_score = score;
                            best = other;
                        }
                    }
                }
            }
        }
        other = other->next;
    }
    return best;
}

/* Fires a missile of a jet from `pos`. It goes `range` metres; with a speed of 0 or less, `way` is also its speed. */
Moby *spawn_fighter_jet_missile(Moby *owner, float *way, float *pos, float range, float speed) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_FIGHTER_JET_MISSILE);
    if (m) {
        ShipShotVars *vars = (ShipShotVars *)m->pvars;
        float flat;
        vars->owner = owner;
        m->update_dist = 255;
        m->draw_dist = truncate_float_to_s32(range);
        *(int *)&m->rot.x = 0;
        m->visible = 1;
        flat = vector_length_xy(way);
        m->rot.y = -fast_atan2(flat, way[2]);
        m->rot.z = fast_atan2(way[0], way[1]);
        vars->size = 1.0f;
        if (speed > 0.0f) {
            vec_scale_to_length(&vars->velocity, way, speed);
        } else {
            qcopy(&vars->velocity, way);
            speed = FastVecLength(way);
        }
        qcopy(&m->pos, pos);
        vars->timer = vars->lifetime = truncate_float_to_s32(range / speed);
        *(short *)&m->flags = MOBY_BLENDS_ADD;
        m->scale = m->pclass->scale * (owner->scale / owner->pclass->scale);
        m->alpha = truncate_float_to_s32(vars->size * 24.0f);
        set_moby_color(m, 255, 255, 255);
        moby_build_matrix(m);
    }
    return m;
}

/* Copies x, y and z. */
static inline void copy_xyz_089d0(float *dst, float *src) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

/* The missile of a jet: looks for the best target when it has none, and forgets the old one every sixth
   frame. It turns towards it by at most 50 degrees per second
   as long as it is less than 15 degrees off, and flies on. When it hits something it bursts into five sparks; when its
   time is over it shrinks away.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002c8830.c, FUN_L11_003089d0. */
void fighter_jet_missile_update(Moby *m) {
    ShipShotVars *vars = (ShipShotVars *)m->pvars;
    float old_pos[4];
    float target_pos[4];
    HitInfo hit;
    Vec4 spark;
    Vec4 way;
    Moby *target;
    float speed, yaw, yaw_off, pitch, pitch_off, max_yaw, max_pitch;
    int i;

    m->scale += (m->pclass->scale - m->scale) * 0.1f;
    qcopy(old_pos, &m->pos);
    /* not all missiles look for a target in the same frame */
    if (pokitaru_frame_count % 6 == (((char *)m - (char *)pokitaru_mobys) >> 8) % 6)
        vars->target = 0;
    m->alpha = truncate_float_to_s32(vars->size * 24.0f);
    copy_xyz_089d0(target_pos, vars->target_pos);
    ((int *)target_pos)[3] = 0;
    target = vars->target;
    /* a target that jumps further than 3 metres in one frame is another moby in the same place */
    if (IS_GONE(target) || fast_vec_dist(&target->pos, target_pos) > 3.0f)
        vars->target = select_homing_missile_target((float *)&m->pos, (float *)&m->rot, DEG(15), DEG(15), 60.0f);
    if (vars->target != 0) {
        /* Turn towards the target; one that is 15 degrees off or more is forgotten. */
        copy_xyz_089d0(vars->target_pos, (float *)&vars->target->pos);
        speed = FastVecLength(&vars->velocity);
        yaw_off = FastSubRots(fast_atan2(vars->target->pos.x - m->pos.x, vars->target->pos.y - m->pos.y), m->rot.z);
        yaw = absolute_float(yaw_off);
        pitch_off = FastSubRots(
            -fast_atan2(vec_distance_xy(&m->pos, &vars->target->pos), vars->target->pos.z - m->pos.z), m->rot.y);
        pitch = absolute_float(pitch_off);
        if (yaw < DEG(15) && pitch < DEG(15)) {
            max_yaw = g_frame_time * DEG(50);
            if (max_yaw < yaw) {
                yaw_off /= yaw;
                yaw_off *= max_yaw;
            }
            m->rot.z = FastAddRots(m->rot.z, yaw_off);
            max_pitch = g_frame_time * DEG(50);
            if (max_pitch < pitch) {
                pitch_off /= pitch;
                pitch_off *= max_pitch;
            }
            m->rot.y = FastAddRots(m->rot.y, pitch_off);
            BuildSphericalOffset(&vars->velocity, speed, m->rot.z, -m->rot.y);
            Profile_Mark(&m->pos, &vars->target->pos);
        } else {
            vars->target = 0;
        }
    }
    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    if (OUT_OF_LEVEL(m->pos)) {
        DeleteMoby(m);
        return;
    }
    /* One point of damage. */
    initialize_hit_descriptor(1.0f, &hit, m, HIT_FROM_MOBY);
    hit.source_class = m->oclass;
    if (coll_line(old_pos, &m->pos, 0, vars->owner, &hit)) {
        BURST_INTO_SPARKS
        DeleteMoby(m);
        return;
    }
    /* Its time is over: a quarter smaller every frame. */
    if (fast_dec_timer(&vars->timer)) {
        vars->size *= 0.74f;
        if (vars->size < 0.02f)
            DeleteMoby(m);
    }
}

/* Fires a shot of a Blarg ship from `pos`. It goes `range` metres; with a speed of 0 or less, `way` is also its
   speed. */
Moby *spawn_blarg_ship_shot(Moby *owner, float *way, float *pos, float range, float speed, float damage) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_BLARG_SHIP_SHOT);
    if (m != 0) {
        ShipShotVars *vars = (ShipShotVars *)m->pvars;
        int lifetime;
        m->collision = 0;
        vars->owner = owner;
        m->update_dist = 255;
        m->draw_dist = truncate_float_to_s32(range);
        *(int *)&m->rot.x = 0;
        m->visible = 1;
        m->rot.y = -fast_atan2(vector_length_xy(way), way[2]);
        m->rot.z = fast_atan2(way[0], way[1]);
        vars->size = 1.0f;
        if (speed > 0.0f) {
            vec_scale_to_length(&vars->velocity, way, speed);
        } else {
            qcopy(&vars->velocity, way);
            speed = FastVecLength(way);
        }
        qcopy(&m->pos, pos);
        lifetime = truncate_float_to_s32(range / speed);
        vars->lifetime = lifetime;
        vars->damage = damage;
        vars->timer = lifetime - 13; /* so many frames pass until `size` is below 0.02 */
        *(short *)&m->flags = MOBY_BLENDS_ADD;
        moby_build_matrix(m);
    }
    return m;
}

/* KEPT: colours, a number of ticks, a size and a factor, declared as shorts. */
extern short blarg_ship_shot_trail_color_a, blarg_ship_shot_trail_color_b, blarg_ship_shot_trail_life_ticks,
    blarg_ship_shot_trail_size, blarg_ship_shot_trail_speed_scale;

/* The shot of a Blarg ship: flies on and leaves a trail of particles. When it hits something it bursts into five
   sparks; when its time is over it shrinks away. */
void blarg_ship_shot_update(Moby *m) {
    float old_pos[4];
    float trail_pos[4];
    float trail_way[4];
    HitInfo hit;
    Vec4 spark;
    Vec4 way;
    ShipShotVars *vars;
    char *pos;
    int color;
    if (m == 0)
        return;
    vars = (ShipShotVars *)m->pvars;
    if (vars == 0)
        return;
    pos = (char *)&m->pos;
    qcopy(old_pos, pos);
    /* A particle of the trail: near the shot, in a colour between the two. */
    color = FastTweenColor(*(int *)&blarg_ship_shot_trail_color_a, *(int *)&blarg_ship_shot_trail_color_b,
                           random_float_between(0.0f, 1.0f));
    random_vector(trail_pos, 0.0f, 0.1f);
    FastVecAdd(trail_pos, trail_pos, pos);
    FastVecScale(trail_way, &vars->velocity, *(float *)&blarg_ship_shot_trail_speed_scale);
    spawn_fading_particle(trail_pos, trail_way, color, scale_ticks(*(int *)&blarg_ship_shot_trail_life_ticks),
                          (float)*(int *)&blarg_ship_shot_trail_size);
    FastVecAdd(pos, pos, &vars->velocity);
    make_hit_descriptor(&hit, m, HIT_FROM_MOBY, vars->damage, &vars->velocity);
    if (coll_line(old_pos, pos, 0, vars->owner, &hit)) {
        int i;
        BURST_INTO_SPARKS
        DeleteMoby(m);
        return;
    }
    /* Its time is over: a quarter smaller every frame. */
    if (fast_dec_timer(&vars->timer)) {
        vars->size *= 0.74f;
        if (vars->size < 0.02f) {
            DeleteMoby(m);
        }
    }
}

extern u8 *pokitaru_part_type_textures[]; /* the pictures of each kind of effect */
extern Vec4 pokitaru_coll_hit_point; /* CollisionHit.point */

/* The rocket: leaves smoke and sparks, and points at its target in every frame; one that lost its target flies straight
   on. It explodes when it hits something, and is simply gone when its time is over. */
void rocket_1034_update(Moby *m) {
    ShipRocketVars *vars = (ShipRocketVars *)m->pvars;
    Vec4f *pos;
    Vec4 old_pos, tip, offset, velocity, random;
    float fraction;
    Moby *target;
    u8 **pictures;

    qcopy(&old_pos, &m->pos);
    m->scale += (m->pclass->scale - m->scale) * 0.1f;
    /* A small bright cloud at the rocket. */
    RANDOM_DIRECTION(random)
    velocity.q = random.q;
    vec_scale_to_length(&velocity, &velocity, random_float_between(0.1f, 0.2f) * g_frame_time);
    vec_scale_to_length(&offset, &vars->velocity, -random_float_between(g_frame_time * 0.1f, g_frame_time));
    FastVecAdd(&velocity, &velocity, &offset);
    spawn_cloud_particle(&m->pos, &velocity, scale_ticks(6), 127, 0xB0B0B0, 3, 40000.0f, 1000.0f, 1.0f, -0.0004f, 0.0f);
    pictures = pokitaru_part_type_textures;
    /* three puffs of smoke along the way of this frame */
    for (fraction = 0.0f; fraction < 1.0f; fraction += 1.0f / 3.0f) {
        struct PartBase *smoke;
        vec_scale_to_length(&offset, &vars->velocity,
                            random_float_between(fraction, fraction + 1.0f / 3.0f) * vars->speed);
        FastVecAdd(&offset, &offset, &m->pos);
        smoke = spawn_cloud_particle(&offset, &velocity, scale_ticks(60), 127, 0x606060, 3, 40000.0f, 1000.0f, 1.0f,
                                     -0.0002f, 0.0f);
        if (smoke != 0) {
            u8 *smoke_pictures = pictures[23];
            u8 picture = smoke_pictures[0];
            smoke->blend = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_BLEND;
            smoke->texture = picture;
        }
        /* A spark off to the side with each puff. */
        random.q = 0;
        random.f[2] = 0.02f;
        transform_vector_by_basis(&random, &random, &m->rot_row0);
        rotate_vector_around_axis(&random, &random, &m->rot_row0, random_angle_radians());
        spawn_spark_particle(&offset, &random, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(5), 1, 20000.0f);
    }
    pos = &m->pos;
    target = vars->target;
    /* A target that jumps further than 3 in one frame is another moby in the same place. */
    if (IS_THERE(target) && fast_vec_dist(&vars->target_pos, &target->pos) < 3.0f) {
        m->rot.z = fast_atan2(vars->target->pos.x - m->pos.x, vars->target->pos.y - m->pos.y);
        m->rot.y = -fast_atan2(vec_distance_xy(pos, &vars->target->pos), vars->target->pos.z - m->pos.z);
        qcopy(&vars->target_pos, &vars->target->pos);
    } else {
        /* This steers to the way that it has already, and yaw_velocity is always 0, so it changes nothing. */
        SteerAngleWithVelocity(&m->rot.z, &vars->yaw_velocity, m->rot.z, g_frame_time_sq * DEG(14400),
                               g_frame_time_sq * DEG(14400), g_frame_time * 2513.2742f);
        SteerAngleWithVelocity(&m->rot.y, &vars->yaw_velocity, m->rot.y, g_frame_time_sq * DEG(14400),
                               g_frame_time_sq * DEG(14400), g_frame_time * 2513.2742f);
        vars->target = 0;
    }
    BuildSphericalOffset(&vars->velocity, vars->speed, m->rot.z, -m->rot.y);
    FastVecAdd(pos, pos, &vars->velocity);
    if (OUT_OF_LEVEL(m->pos)) {
        DeleteMoby(m);
        return;
    }
    moby_point_position(m, 1, &tip);
    if (coll_line(&old_pos, &tip, 0, vars->owner, 0)) {
        /* A blast at the place that it hit. */
        spawn_explosion(m, vars, &pokitaru_coll_hit_point, 2.0f, 10.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 20.0f, 0,
                        1, -1, 0);
        DeleteMoby(m);
        return;
    }
    if (fast_dec_timer(&vars->life))
        DeleteMoby(m);
}

/* ---- The sea ---- */

/* The sea of Pokitaru (MOBY_CLASS_OCEAN_POKITARU). */
typedef struct OceanVars {
    s32 near_color; /* 0x00 of the water, close to the camera */
    s32 far_color; /* 0x04 */
    s32 haze_color; /* 0x08 at the top of the haze that stands behind the water */
    s32 wave_near_color; /* 0x0C */
    s32 wave_far_color; /* 0x10 */
    f32 height; /* 0x14 */
    f32 cell_size; /* 0x18 of the squares with waves */
    s32 wave_texture; /* 0x1C */
    f32 lowest_camera; /* 0x20 with the camera below this the sea does not move and is not drawn */
    f32 haze_drop; /* 0x24 how far below the camera the haze ends */
    f32 far_distance; /* 0x28 */
    f32 wave_range; /* 0x2C no waves when the camera is this high above the water */
} OceanVars;

typedef struct TexturePoint {
    f32 u, v;
} TexturePoint;

extern ViewParams pokitaru_view_params;

extern char pokitaru_camera_matrix[];

extern float pokitaru_ocean_height MACRO_ADDR;
extern Vec3f l11_ocean_strip_vertex_positions[];
extern int ocean_strip_vertex_colors[];
extern TexturePoint l11_ocean_strip_vertex_uvs[];
extern Vec3f l11_ocean_wave_grid_vertex_positions[];
extern int pokitaru_water_sheet_colors[];
extern TexturePoint l11_ocean_wave_grid_vertex_uvs[];
extern float pokitaru_wave_texture_scale[2]
    SDATA(pokitaru_wave_texture_scale); /* how often the picture of each layer fits in two cells */
extern TexturePoint wave_offset[] MACRO_ADDR; /* how far each layer has moved, -1 to 1 */

#define WAVE_LAYERS 2

/* The columns of squares with waves go from two cells behind the camera to two cells in front of it. */
#define MAX_WAVE_VERTICES 64

/* One corner of a square with waves. */
#define WAVE_VERTEX(n, px, py, tx, ty)                                                               \
    l11_ocean_wave_grid_vertex_uvs[n].u =                                                            \
        (tx) / (vars->cell_size * 2.0f) * pokitaru_wave_texture_scale[layer] + wave_offset[layer].u; \
    l11_ocean_wave_grid_vertex_uvs[n].v =                                                            \
        (ty) / (vars->cell_size * 2.0f) * pokitaru_wave_texture_scale[layer] + wave_offset[layer].v; \
    l11_ocean_wave_grid_vertex_positions[n].x = px + l11_camera.pos.f[0] + 1.0f;                     \
    l11_ocean_wave_grid_vertex_positions[n].y = py + l11_camera.pos.f[1] + 1.0f;                     \
    l11_ocean_wave_grid_vertex_positions[n].z = pokitaru_ocean_height;

/* Draws the sea: a strip that gets wider and changes its colour with the distance, the haze that stands at its far
   edge, and two layers of waves around the camera that fade with the distance. The fog is nearly off while it does
   so. */
void draw_pokitaru_ocean(Moby *m) {
    Vec4f v0;
    Vec4f v1;
    Vec4f ahead;
    Vec4f side;
    Vec4f corner[4]; /* near left, far left, near right, far right */
    Vec4f left_edge;
    Vec4f right_edge;
    WorldQuad haze __attribute__((aligned(16)));
    OceanVars *vars = (OceanVars *)m->pvars;
    float fog_near = pokitaru_view_params.fog_near_intensity;
    float fog_far = pokitaru_view_params.fog_far_intensity;
    int i;
    int layer;
    int near_color;
    int far_color;
    int n;
    float t;
    float x;
    float y;

    if (g_hero.state.current != HERO_STATE_VISIBOMB && pokitaru_render_setup_packet_default == 0) {
        pokitaru_view_params.fog_near_intensity = 255.0f;
        pokitaru_view_params.fog_far_intensity = 249.9f;
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(50));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(22));
    queue_strip_vu_state();
    /* The way ahead and to the right, level with the ground. */
    ahead.x = 1.0f;
    ahead.y = 0.0f;
    ahead.z = 0.0f;
    ahead.w = 1.0f;
    transform_vector_by_basis(&ahead, &ahead, pokitaru_camera_matrix);
    side.x = 0.0f;
    side.y = 1.0f;
    side.z = 0.0f;
    side.w = 1.0f;
    transform_vector_by_basis(&side, &side, pokitaru_camera_matrix);
    ahead.z = 0.0f;
    vec_scale_to_length(&ahead, &ahead, 1.0f);
    side.z = 0.0f;
    vec_scale_to_length(&side, &side, 1.0f);
    /* The corners of the strip: 75 behind the camera and 87 to each side, far away 750 to each side. */
    vec_scale_to_length(&v0, &ahead, -75.0f);
    vec_scale_to_length(&v1, &side, -87.0f);
    FastVecAdd(&corner[0], &v0, &v1);
    vec_scale_to_length(&v1, &side, 87.0f);
    FastVecAdd(&corner[2], &v0, &v1);
    vec_scale_to_length(&v0, &ahead, vars->far_distance);
    vec_scale_to_length(&v1, &side, -750.0f);
    FastVecAdd(&corner[1], &v0, &v1);
    vec_scale_to_length(&v1, &side, 750.0f);
    FastVecAdd(&corner[3], &v0, &v1);
    for (i = 0; i < 4; i++) {
        Vec4f *p = &corner[i];
        FastVecAdd(p, p, pokitaru_camera_pos);
        p->z = pokitaru_ocean_height;
    }
    /* The strip: six lines across, one every fifth of the way. */
    FastVecSub(&left_edge, &corner[1], &corner[0]);
    FastVecSub(&right_edge, &corner[3], &corner[2]);
    t = 10.0f;
    for (i = 0; i < 12; i += 2) {
        float f = IntToFloat(i) / 10.0f;
        int color = FastTweenColor(vars->near_color, vars->far_color, IntToFloat(i) / t);
        FastVecScale(&v0, &left_edge, f);
        ocean_strip_vertex_colors[i] = color;
        l11_ocean_strip_vertex_uvs[i].u = 0.0f;
        l11_ocean_strip_vertex_uvs[i].v = 0.0f;
        FastVecAdd(&v0, &v0, &corner[0]);
        l11_ocean_strip_vertex_positions[i].x = v0.x;
        l11_ocean_strip_vertex_positions[i].y = v0.y;
        l11_ocean_strip_vertex_positions[i].z = v0.z;
        FastVecScale(&v0, &right_edge, f);
        ocean_strip_vertex_colors[i + 1] = color;
        l11_ocean_strip_vertex_uvs[i + 1].u = 0.0f;
        l11_ocean_strip_vertex_uvs[i + 1].v = 0.0f;
        FastVecAdd(&v0, &v0, &corner[2]);
        l11_ocean_strip_vertex_positions[i + 1].x = v0.x;
        l11_ocean_strip_vertex_positions[i + 1].y = v0.y;
        l11_ocean_strip_vertex_positions[i + 1].z = v0.z;
    }
    draw_env_overlay_mesh(12, l11_ocean_strip_vertex_positions, ocean_strip_vertex_colors, l11_ocean_strip_vertex_uvs,
                          1);
    /* The haze: a wall at the far edge, from the water up. */
    haze.tex0 = GetEffectTex(22);
    haze.tex1 = GS_TEX1_SMOOTH;
    haze.alpha = GS_BLEND_MIX | GS_BLEND_FIXED(128);
    haze.clamp = GS_CLAMP_REPEAT;
    if (vars->height < l11_camera.pos.f[2] - vars->haze_drop && g_hero.state.current != HERO_STATE_VISIBOMB &&
        pokitaru_render_setup_packet_default == 0) {
        haze.uv[0][0] = 0.0f;
        haze.uv[0][1] = 0.0f;
        haze.uv[1][0] = 0.0f;
        haze.uv[1][1] = 0.0f;
        haze.uv[2][0] = 0.0f;
        haze.uv[2][1] = 0.0f;
        haze.uv[3][0] = 0.0f;
        haze.uv[3][1] = 0.0f;
        haze.color[0] = vars->far_color;
        haze.color[1] = vars->haze_color;
        haze.color[2] = haze.color[0];
        haze.color[3] = haze.color[1];
        *(VecQuad *)haze.corner[0] = *(VecQuad *)&corner[1];
        *(VecQuad *)haze.corner[1] = *(VecQuad *)&corner[1];
        haze.corner[1][2] = l11_camera.pos.f[2] - vars->haze_drop;
        *(VecQuad *)haze.corner[2] = *(VecQuad *)&corner[3];
        *(VecQuad *)haze.corner[3] = *(VecQuad *)&corner[3];
        haze.corner[3][2] = l11_camera.pos.f[2] - vars->haze_drop;
        draw_world_quad(&haze, 0, 0);
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    /* The waves: weaker the higher the camera is. */
    near_color = vars->wave_near_color;
    far_color = vars->wave_far_color;
    t = 1.0f - (l11_camera.pos.f[2] - pokitaru_ocean_height) / vars->wave_range;
    if (t > 1.0f) {
        t = 1.0f;
    }
    if (t >= 0.0f) {
        near_color = FastTweenColor(0, near_color, t);
        far_color = FastTweenColor(0, far_color, t);
        for (layer = 0; layer < WAVE_LAYERS; layer++) {
            int texture = layer + 40;
            VU1_addGSregister(GS_REG_TEX0, GetEffectTex(vars->wave_texture + texture));
            for (y = vars->cell_size * -2.0f; y < vars->cell_size * 2.0f; y += vars->cell_size) {
                n = 0;
                for (x = vars->cell_size * -2.0f; x < vars->cell_size * 2.0f; x += vars->cell_size) {
                    /* The four corners of a square, coloured by how far away they are. */
                    WAVE_VERTEX(n, x, y, x, y)
                    i = n + 1;
                    WAVE_VERTEX(i, x, y + vars->cell_size, x, y + vars->cell_size)
                    i = n + 2;
                    WAVE_VERTEX(i, x + vars->cell_size, y, x + vars->cell_size, y)
                    i = n + 3;
                    WAVE_VERTEX(i, x + vars->cell_size, y + vars->cell_size, x + vars->cell_size, y + vars->cell_size)
                    for (i = n; i < n + 4; i++) {
                        v0.x = l11_ocean_wave_grid_vertex_positions[i].x - l11_camera.pos.f[0];
                        v0.y = l11_ocean_wave_grid_vertex_positions[i].y - l11_camera.pos.f[1];
                        v0.z = l11_ocean_wave_grid_vertex_positions[i].z - l11_camera.pos.f[2];
                        v0.w = 1.0f;
                        t = vector_length_xy(&v0) / (vars->cell_size * 2.0f);
                        if (t > 1.0f) {
                            t = 1.0f;
                        }
                        pokitaru_water_sheet_colors[i] = FastTweenColor(near_color, far_color, t);
                    }
                    n += 4;
                    if (n >= MAX_WAVE_VERTICES) {
                        raise_kernel_trap();
                    }
                }
                draw_env_overlay_mesh(n, l11_ocean_wave_grid_vertex_positions, pokitaru_water_sheet_colors,
                                      l11_ocean_wave_grid_vertex_uvs, 1);
            }
        }
    }
    /* The fog as it was. */
    pokitaru_view_params.fog_near_intensity = fog_near;
    pokitaru_view_params.fog_far_intensity = fog_far;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

/* Moby.state of the sea. */
enum OceanState { OCEAN_STARTS = 0, OCEAN_MOVES = 1 };

extern u8 pokitaru_underwater_screen_tint_r[] MACRO_ADDR;
extern u8 pokitaru_underwater_screen_tint_g[] MACRO_ADDR;
extern u8 pokitaru_underwater_screen_tint_b[] MACRO_ADDR;
extern u8 pokitaru_underwater_screen_tint_a[] MACRO_ADDR;
extern u8 pokitaru_water_fog_red[] MACRO_ADDR;
extern u8 pokitaru_water_fog_green[] MACRO_ADDR;
extern u8 pokitaru_water_fog_blue[] MACRO_ADDR;
#if defined(VERSION_US)
extern Vec4 pokitaru_ocean_last_camera_pos SDATA(D_U_L11_00162840);
#elif defined(VERSION_PAL_V1)
extern Vec4 pokitaru_ocean_last_camera_pos SDATA(D_E1_L11_001627C0);
#else
extern Vec4 pokitaru_ocean_last_camera_pos SDATA(pokitaru_ocean_last_camera_pos);
#endif
extern float pokitaru_ocean_base_height MACRO_ADDR;
extern TexturePoint pokitaru_wave_scroll_speed[]; /* per second */
/* The round surface that resolve_camera_surface_height (src/game/moby/mobyutil.c) takes for water: the sea, all over
   the level. */
extern int ocean_area_on __asm__("D_L11_0016135C") MACRO_ADDR;
extern float ocean_area_x __asm__("D_L11_00161360") MACRO_ADDR;
extern float ocean_area_y __asm__("D_L11_00161364") MACRO_ADDR;
extern float pokitaru_ocean_tide_z MACRO_ADDR;
extern float ocean_area_radius __asm__("D_L11_0016136C") MACRO_ADDR;
extern float frame_delta_time MACRO_ADDR;

/* The sea: moves the two layers of waves, against the camera so that they seem to stay where they are, and with their
   own speed; and lets the water go a quarter of a metre up and down every 360 frames. */
void ocean_pokitaru_update(Moby *m) {
    OceanVars *vars = (OceanVars *)m->pvars;
    float moved[4];
    float shift[4];
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    float tide;
#endif
    int i;

    if (m->state == OCEAN_STARTS) {
        m->state = OCEAN_MOVES;
        m->update_dist = 255;
        for (i = 0; i < WAVE_LAYERS; i++) {
            wave_offset[i].u = 0.0f;
            wave_offset[i].v = 0.0f;
        }
        qcopy(&pokitaru_ocean_last_camera_pos, pokitaru_camera_pos);
        pokitaru_ocean_base_height = vars->height;
        return;
    }
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    /* High up the water tint is turquoise. */
    if (180.0f < l11_camera.pos.f[2]) {
        pokitaru_underwater_screen_tint_r[0] = 40;
        pokitaru_underwater_screen_tint_g[0] = 144;
        pokitaru_underwater_screen_tint_b[0] = 144;
        pokitaru_water_fog_green[0] = 144;
        pokitaru_water_fog_red[0] = 40;
        pokitaru_underwater_screen_tint_a[0] = 64;
        pokitaru_water_fog_blue[0] = 144;
    }
#endif
    FastVecSub(moved, &l11_camera.pos, &pokitaru_ocean_last_camera_pos);
    qcopy(&pokitaru_ocean_last_camera_pos, &l11_camera.pos);
    if (!(vars->lowest_camera < l11_camera.pos.f[2])) {
        return;
    }
    for (i = 0; i < WAVE_LAYERS; i++) {
        /* Against the way of the camera. */
        FastVecScale(shift, moved,
                     (pokitaru_wave_texture_scale[i] + pokitaru_wave_texture_scale[i]) / (vars->cell_size * 5.0f));
        /* (BUG, harmless: the second test was meant to be < -1; like this it is done for every value but 1.) */
        if (1.0f < shift[0] || shift[0] < 1.0f) {
            shift[0] = shift[0] - IntToFloat(truncate_float_to_s32(shift[0]));
        }
        if (1.0f < shift[1] || shift[1] < 1.0f) {
            shift[1] = shift[1] - IntToFloat(truncate_float_to_s32(shift[1]));
        }
        wave_offset[i].u = wave_offset[i].u + shift[0];
        wave_offset[i].v = wave_offset[i].v + shift[1];
        if (1.0f < wave_offset[i].u) {
            wave_offset[i].u = wave_offset[i].u - 1.0f;
        }
        if (wave_offset[i].u < -1.0f) {
            wave_offset[i].u = wave_offset[i].u + 1.0f;
        }
        if (1.0f < wave_offset[i].v) {
            wave_offset[i].v = wave_offset[i].v - 1.0f;
        }
        if (wave_offset[i].v < -1.0f) {
            wave_offset[i].v = wave_offset[i].v + 1.0f;
        }
    }
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
    pokitaru_ocean_height =
        pokitaru_ocean_base_height + FastSin(IntToFloat(pokitaru_frame_count % 360) * 0.017444445f - 3.14f) * 0.25f;
#else
    tide = pokitaru_ocean_base_height + FastSin(IntToFloat(pokitaru_frame_count % 360) * 0.017444445f - 3.14f) * 0.25f;
    ocean_area_on = 1;
    ocean_area_x = 512.0f;
    ocean_area_y = 512.0f;
    ocean_area_radius = 1024.0f;
    pokitaru_ocean_height = tide;
    pokitaru_ocean_tide_z = tide;
#endif
    for (i = 0; i < WAVE_LAYERS; i++) {
        /* And their own way. */
        float offset = wave_offset[i].u + pokitaru_wave_scroll_speed[i].u * frame_delta_time;
        wave_offset[i].u = offset;
        if (1.0f < offset) {
            wave_offset[i].u = offset - 1.0f;
        }
        if (wave_offset[i].u < -1.0f) {
            wave_offset[i].u = wave_offset[i].u + 1.0f;
        }
        offset = wave_offset[i].v + pokitaru_wave_scroll_speed[i].v * frame_delta_time;
        wave_offset[i].v = offset;
        if (1.0f < offset) {
            wave_offset[i].v = offset - 1.0f;
        }
        if (wave_offset[i].v < -1.0f) {
            wave_offset[i].v = wave_offset[i].v + 1.0f;
        }
    }
    AddDrawCallback(draw_pokitaru_ocean, m);
}

/* ---- A pool whose water moves ---- */

#define WATER_TILES ((PoolTile *)l11_water_grids)

/* Puts the water of all tiles in the group of this moby at the height of this moby. */
void Group_CopyZToTableSlots(Moby *m) {
    short *index = pokitaru_moby_groups[m->group];
    int base = pokitaru_mobys;
    do {
        int offset = (*index & GROUP_INDEX) * sizeof(Moby);
        Moby *tile = (Moby *)(offset + base);
        PoolTile *water;
        tile->pos.z = m->pos.z;
        water = &WATER_TILES[((WaterTileVars *)tile->pvars)->tile];
        water->z = m->pos.z;
    } while (*index++ >= 0);
}

/* ---- The switch for the power slam ---- */


extern u8 gHaveHeliPack[]; /* [1]: the Thruster-Pack */
extern CheckpointState pokitaru_checkpoint_level_state; /* checkpoint_level_state */
extern CheckpointState pokitaru_current_level_state; /* current_level_state */
extern u8 pokitaru_mission_state_at_load[]; /* saved_mission_state of the level when it was loaded; 255 is done */

typedef struct HelpRecordTable {
    MoveUsage row[200];
} HelpRecordTable;

#define RECORDS (((HelpRecordTable *)VIA_BASE(help_records))->row)
#define HERO ((Hero *)VIA_BASE(g_hero))

/* MoveUsage.last_time for now. */
#define USAGE_TIME (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT)
#define SET_USAGE_TIME(usage)               \
    {                                       \
        int now = USAGE_TIME;               \
        if ((usage).last_time < now) {      \
            (usage).last_time = USAGE_TIME; \
        }                                   \
    }

/* A switch for the power slam of the Thruster-Pack: goes down for good when the hero slams onto it. While the hero
   stands near and does nothing it gives a hint: that they need the pack, or how it is done. Each hint comes only when
   the hero was away for 8 to 18 seconds at 60 Hz (last_time counts in tens): the time starts again each frame that they
   stand near. */
void thruster_pack_lock_update(Moby *m) {
    char *vars = (char *)m->pvars;

    switch (m->state) {
        case LOCK_STARTS: {
            int level = g_current_level_index;
            RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].count = 0;
            RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].last_time = 0;
            ((MobyTargetInfo *)(vars + 32))->flags |= MOBY_INFO_NO_WALK_GROUND;
            /* Pressed before: it stays down. */
            if (level == LEVEL_POKITARU && m->mission != MISSION_NONE) {
                if (pokitaru_checkpoint_level_state.mobys.killed[(short)m->save_id] != 0 ||
                    ((*(int *)(VIA_BASE(level_moby_killed) + (((short)m->save_id >> 5) * 4 + (level << 8))) >>
                      (m->save_id & 31)) &
                     1)) {
                    m->state = LOCK_PRESSED;
                    m->pos.z = m->pos.z - 1.5f;
                    Moby_PlaySound(0, 0, m);
                    return;
                }
            }
            m->state = LOCK_CLOSED;
            break;
        }
        case LOCK_CLOSED:
            /* The power slam onto it. */
            if (HERO->ground_moby == m && gHaveHeliPack[1] != 0 && HERO->air_frames.s == 0 &&
                HERO->state.current == HERO_STATE_THRUSTER_SLAM) {
                /* Remember it. For the checkpoint only if the mission was done in this visit: not yet at the load. */
                if (g_current_level_index == LEVEL_POKITARU && m->mission != MISSION_NONE) {
                    int mission;
                    int row;
                    pokitaru_current_level_state.mobys.killed[(short)m->save_id] = m->mission + 2;
                    mission = m->mission;
                    row = mission & 255;
                    if (mission == 255 ||
                        (pokitaru_mission_state_at_load[row] != 255 &&
                         (VIA_BASE(saved_mission_state))[row + (g_current_level_index << 4)] == MISSION_DONE)) {
                        pokitaru_checkpoint_level_state.mobys.killed[(short)m->save_id] = mission + 2;
                    }
                }
                m->state = LOCK_PRESSED;
                m->pos.z = m->pos.z - 1.5f;
                Moby_PlaySound(0, 0, m);
            }
            /* The hints. */
            if (m->mission == MISSION_NONE) {
                return;
            }
            if (!(vec_distance_xy(&m->pos, VIA_BASE(hero_pos)) < 4.0f)) {
                return;
            }
            if (!((unsigned int)HERO->state.control_mode <= HERO_MODE_RUN)) {
                return;
            }
            if (gHaveHeliPack[1] == 0) {
                int waited = scale_ticks(gameplay_event_frame_count) -
                             RECORDS[HELP_RECORD_NEED_THRUSTER_PACK].last_time * USAGE_TIME_UNIT;
                if ((int)((float)scale_ticks(18) * 60.0f) < waited ||
                    RECORDS[HELP_RECORD_NEED_THRUSTER_PACK].last_time * USAGE_TIME_UNIT == 0) {
                    help_request(HELP_NEED_THRUSTER_PACK, HELP_RECORD_NEED_THRUSTER_PACK);
                    return;
                }
                SET_USAGE_TIME(RECORDS[HELP_RECORD_NEED_THRUSTER_PACK])
            } else if (RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].count != 0) {
                int waited = scale_ticks(gameplay_event_frame_count) -
                             RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].last_time * USAGE_TIME_UNIT;
                if ((int)((float)scale_ticks(18) * 60.0f) < waited ||
                    RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].last_time * USAGE_TIME_UNIT == 0) {
                    help_request(HELP_POWER_SLAM_SWITCH, HELP_RECORD_POWER_SLAM_SWITCH);
                    return;
                }
                SET_USAGE_TIME(RECORDS[HELP_RECORD_POWER_SLAM_SWITCH])
            } else {
                RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].count += 1;
                SET_USAGE_TIME(RECORDS[HELP_RECORD_POWER_SLAM_SWITCH])
                RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].level_mask =
                    RECORDS[HELP_RECORD_POWER_SLAM_SWITCH].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
            }
            break;
    }
}

/* Is this a lock that has been pressed? */
int is_pack_lock_pressed(Moby *m) {
    if (m->oclass == MOBY_CLASS_THRUSTER_PACK_LOCK && m->state == LOCK_PRESSED) {
        return 1;
    }
    return 0;
}

/* ---- Pictures on the screen, for the sight of the jet ---- */

extern char *l11_gif_packet_cursor MACRO_ADDR; /* the end of the picture's packet */
extern VecQuad l11_screen_triangle_strip_setup_gif_tag_template;
extern VecQuad l11_screen_triangle_strip_vertex_gif_tag_template;

/* Draws a strip of triangles in one colour on the screen: `count` points (x, y) of `shape`, made bigger by `scale`,
   from (x, y) on. `depth` is the Z of all of it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/0030e690.c, FUN_L11_00310ad0. */
void append_scaled_screen_triangle_strip(void *shape, int count, float x, float y, unsigned int depth,
                                         unsigned long color, float scale) {
    short *points = shape;
    int quadwords = (count + 1) / 2 + 3;
    unsigned long *out;
    int px, py;
    int i;
    *(int *)(l11_gif_packet_cursor + 0) = DMA_CNT(quadwords);
    *(int *)(l11_gif_packet_cursor + 4) = 0;
    *(int *)(l11_gif_packet_cursor + 8) = 0;
    *(int *)(l11_gif_packet_cursor + 12) = VIF_DIRECT(quadwords);
    {
        char *start = l11_gif_packet_cursor;
        l11_gif_packet_cursor = start + 16;
        qcopy(l11_gif_packet_cursor, &l11_screen_triangle_strip_setup_gif_tag_template);
        *(short *)(start + 16) = -32767; /* one row, and it is the last one */
    }
    {
        unsigned long *setup = (unsigned long *)(l11_gif_packet_cursor + 16);
        l11_gif_packet_cursor = (char *)setup;
        setup[0] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_BLEND | GS_PRIM_UV;
        setup[1] = color;
    }
    {
        char *start = l11_gif_packet_cursor;
        l11_gif_packet_cursor = start + 16;
        qcopy(l11_gif_packet_cursor, &l11_screen_triangle_strip_vertex_gif_tag_template);
        *(short *)(start + 16) = count - 32768;
    }
    l11_gif_packet_cursor += 16;
    out = (unsigned long *)l11_gif_packet_cursor;
    for (i = 0; i < count; i++) {
        px = truncate_float_to_s32((IntToFloat(points[i * 2]) * scale + x) * 16.0f);
        py = truncate_float_to_s32((IntToFloat(points[i * 2 + 1]) * scale + y) * 16.0f);
        out[i] = POINT_ON(&g_screen_extent, px, py) | ((unsigned long)depth << 32);
    }
    l11_gif_packet_cursor += ((count + 1) / 2) * 16;
}

/* Draws a picture on the screen that can be turned. (x, y) is its top right corner before it is turned, and the
   point it turns around; `u` and `v` are the far end of the part of the texture to show. */
void append_rotated_textured_screen_quad(float x, float y, float width, float height, float angle, int u, int v,
                                         long tex0, int depth, int red, int green, int blue, int alpha) {
    float up[4];
    float across[4];
    float corner[4];
    float left_top[4];
    float right_top[4];
    float left_bottom[4];
    float right_bottom[4];
    unsigned long color;
    unsigned long color1;
    unsigned long color2;
    unsigned long color3;
    unsigned long tex;
    int z;
    unsigned long depth_bits;
    unsigned long gif_tag;
    unsigned long registers;
    unsigned long prim;
    unsigned long first_uv;
    int direct;
    int u_bits;
    int v_bits;
    char *start;
    unsigned long *out;
    ScreenExtent *screen;
    float sixteen;

    color = red & 0xFF;
    color1 = green & 0xFF;
    color2 = blue & 0xFF;
    color3 = alpha & 0xFF;
    tex = tex0;
    z = depth;

    /* The four corners. */
    corner[0] = x;
    corner[1] = y;
    up[0] = height * FastSin(angle);
    up[1] = height * FastCos(angle);
    across[0] = width * FastCos(angle);
    across[1] = -width * FastSin(angle);
    FastVecAdd(left_top, corner, up);
    FastVecSub(left_top, left_top, across);
    FastVecAdd(right_top, corner, up);
    FastVecSub(left_bottom, corner, across);
    qcopy(right_bottom, corner);

    /* The packet: texture, kind of shape, colour, then a texture point and a place for each corner. */
    *(int *)(l11_gif_packet_cursor + 0) = DMA_CNT(7);
    color1 = color1 << 8;
    color = color | color1;
    direct = VIF_DIRECT(7);
    registers = GS_REGS_QUAD;
    *(int *)(l11_gif_packet_cursor + 4) = 0;
    color2 = color2 << 16;
    color = color | color2;
    color3 = color3 << 24;
    prim = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    first_uv = 0x100010;
    gif_tag = GIF_REGLIST_END(11);
    color = color | color3;
    *(int *)(l11_gif_packet_cursor + 8) = 0;
    sixteen = 16.0f;
    u_bits = u << 4;
    v_bits = v << 20;
    depth_bits = (unsigned long)z << 32;
    *(int *)(l11_gif_packet_cursor + 12) = direct;
    start = l11_gif_packet_cursor;
    out = (unsigned long *)(start + 16);
    l11_gif_packet_cursor = (char *)out;
    *(unsigned long *)(start + 16) = gif_tag;
    out[1] = registers;
    out[2] = tex;
    out[3] = prim;
    out[4] = color;
    out[5] = first_uv;

    {
        int px = truncate_float_to_s32(left_top[0] * sixteen);
        int py = truncate_float_to_s32(left_top[1] * sixteen);
        screen = &g_screen_extent;
        out[6] = POINT_ON(screen, px, py) | depth_bits;
        out[7] = u_bits;
    }
    {
        int px = truncate_float_to_s32(right_top[0] * sixteen);
        int py = truncate_float_to_s32(right_top[1] * sixteen);
        out[8] = POINT_ON(screen, px, py) | depth_bits;
        out[9] = v_bits;
    }
    {
        int px = truncate_float_to_s32(left_bottom[0] * sixteen);
        int py = truncate_float_to_s32(left_bottom[1] * sixteen);
        v_bits = v_bits + u_bits;
        out[10] = POINT_ON(screen, px, py) | depth_bits;
        out[11] = v_bits;
    }
    {
        int px = truncate_float_to_s32(right_bottom[0] * sixteen);
        int py = truncate_float_to_s32(right_bottom[1] * sixteen);
        out[12] = POINT_ON(screen, px, py) | depth_bits;
        out[13] = 0;
    }

    l11_gif_packet_cursor += 112;
}

#define LOCK_MARK_TEXTURE 66
#define FRONT_DEPTH 0xFFFFF3

/* Draws the mark around a target: a quarter of it, four times, each a quarter turn further. */
void draw_quarter_turn_textured_quads(float x, float y, float scale, float angle, unsigned char red,
                                      unsigned char green, unsigned char blue, unsigned char alpha) {
    int texture;
    float size;
    texture = GetEffectTex(LOCK_MARK_TEXTURE);
    size = scale * 20.0f;
    append_rotated_textured_screen_quad(x, y, size, size, angle, 63, 63, texture, FRONT_DEPTH, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, size, size, angle, 63, 63, texture, FRONT_DEPTH, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, size, size, angle, 63, 63, texture, FRONT_DEPTH, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, size, size, angle, 63, 63, texture, FRONT_DEPTH, red, green, blue, alpha);
}

/* Where a point of the level is on the screen, in pixels; `down` pixels lower. */
void project_world_point_to_screen_pixels(void *point, int *x, int *y, int down) {
    float projected[4];
    ScreenExtent *screen;
    project_to_screen(projected, point);
    screen = &g_screen_extent;
    *x = truncate_float_to_s32((projected[0] - (float)screen->left) * 0.0625f);
    *y = truncate_float_to_s32((projected[1] - (float)screen->top) * 0.0625f) + down;
}

/* ---- The flames of the jet ---- */

/* The variables of a jet that its flames use. */
typedef struct JetVars {
    u8 pad_00[100];
    f32 speed; /* 0x64 */
    u8 pad_68[92];
    f32 boost; /* 0xC4 how far the speed is above the normal one, 0 to 1 */
} JetVars;

extern float ship_cruise_speed SDATA(ship_cruise_speed); /* the normal speed of the jet */
/* What each of the flames looks like. KEPT: declared as shorts. */
extern short jet_first_flame;
extern short jet_second_flame;
extern short jet_third_flame;
extern short jet_side_flame;
extern short jet_last_flame;

/* One flame: shorter when the jet is slower than normal, longer with the boost. */
#define FLAME(pos, longer, config)                                                                      \
    velocity[0] = -((random_float_between(6.0f, 7.0f) + jet->boost * (longer)) * g_frame_time) * scale; \
    spawn_spark_on_moby_particle(m, pos, velocity, &(config), 1);

/* The flames behind the two engines of a jet: three each, and eight with more than half of the boost. */
void emit_jet_flames(Moby *m, JetVars *jet) {
    int engine;
    for (engine = 1; engine < 3; engine++) {
        float velocity[4];
        float pos[4];
        float first[4];
        float second[4];
        float third[4];
        float scale;

        *(VecQuad *)velocity = 0;
        scale = jet->speed / ship_cruise_speed;
        if (scale > 1.0f) {
            scale = 1.0f;
        } else if (scale < 0.35f) {
            scale = 0.35f;
        }
        moby_point_position(m, engine, pos);
        pos[3] = 0.0f;
        qcopy(first, pos);
        qcopy(second, pos);
        qcopy(third, pos);
        add_random_offset_to_vector_xyz(first, jet->boost * 0.02f + 0.02f);
        add_random_offset_to_vector_xyz(second, jet->boost * 0.02f + 0.02f);
        add_random_offset_to_vector_xyz(third, jet->boost * 0.01f + 0.02f);
        FLAME(first, 2.0f, jet_first_flame)
        FLAME(second, 3.0f, jet_second_flame)
        FLAME(third, 4.0f, jet_third_flame)
        if (jet->boost > 0.5f) {
            add_random_offset_to_vector_xyz(first, jet->boost * 0.02f + 0.01f);
            add_random_offset_to_vector_xyz(second, jet->boost * 0.02f + 0.01f);
            add_random_offset_to_vector_xyz(third, jet->boost * 0.01f + 0.01f);
            FLAME(first, 2.0f, jet_first_flame)
            FLAME(second, 3.0f, jet_second_flame)
            FLAME(third, 4.0f, jet_third_flame)
            FLAME(first, 2.0f, jet_side_flame)
            FLAME(pos, 3.0f, jet_last_flame)
        }
    }
}

/* ---- Blarg ships and oil tankers ---- */

extern float blarg_ship_trail_length SDATA(blarg_ship_trail_length);
extern float blarg_ship_trail_uvs[][2];

#define TRAIL_POINTS 16
#define TRAIL_TEXTURE 19

/* Draws the trails behind the wings of all Blarg ships in the group: up to 5 pieces each, 16 with the cheat for long
   trails. */
void draw_linked_moby_trails(Moby *m) {
    WorldQuad quads[TRAIL_POINTS];
    float half_width[2][4];
    short *index, *next;
    int i, j, piece, wing, start, more, next_piece, next_wing, oclass, own_oclass, visible, behind, n;
    float shift, t;
    long skip;
    Moby *ship;
    BlargShipVars *vars;

    if (m->group == MOBY_NO_GROUP) {
        return;
    }
    if (gCheats[CHEAT_LONG_TRAILS] != 0) {
        blarg_ship_trail_length = 16.0f;
    } else {
        blarg_ship_trail_length = 5.0f;
    }

    for (i = 0; i < TRAIL_POINTS; i++) {
        long texture = GetEffectTex(TRAIL_TEXTURE);
        WorldQuad *quad = &quads[i];
        quad->tex0 = texture;
        quad->tex1 = GS_TEX1_SMOOTH;
        quad->clamp = GS_CLAMP_REPEAT;
        quad->alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
        /* a new point comes every fourth frame; in between the colours move on */
        shift = IntToFloat((pokitaru_frame_count + 3) & 3) / (blarg_ship_trail_length * 4.0f);
        for (j = 0; j < 4; j++) {
            behind = (j >> 1) - 1;
            quads[i].uv[j][0] = blarg_ship_trail_uvs[j][0];
            quads[i].uv[j][1] = blarg_ship_trail_uvs[j][1];
            t = IntToFloat(i - behind) / blarg_ship_trail_length + shift;
            if (1.0f < t) {
                t = 1.0f;
            } else if (t < 0.0f) {
                t = 0.0f;
            }
            quads[i].color[j] = FastTweenColor(0x8C28AA28, 0x144646, t);
        }
    }

    /* The trail stands upright: a quarter of a metre up and down. */
    libc_memset(half_width, 0, 32);
    half_width[0][2] = 0.25f;
    half_width[1][2] = -0.25f;

    index = pokitaru_moby_groups[m->group];
    do {
        next = index + 1;
        skip = 1;
        ship = (Moby *)(((*index & GROUP_INDEX) << 8) + (int)pokitaru_mobys);
        oclass = ship->oclass;
        own_oclass = m->oclass;
        visible = ship->visible;
        /* Only ships of this class that are on the screen. */
        if ((oclass ^ own_oclass) == 0) {
            skip = 0;
        }
        if (visible == 0) {
            skip = 1;
        }
        if (!skip) {
            vars = (BlargShipVars *)ship->pvars;
            piece = 0;
            if (vars->trail_count > 0) {
                do {
                    next_piece = piece + 1;
                    /* From the newest point back. */
                    start = (vars->trail_head - piece + TRAIL_POINTS - 1) % TRAIL_POINTS;
                    wing = 0;
                    do {
                        next_wing = wing + 1;
                        for (n = 0; n < 4; n++) {
                            int point = (start + (n >> 1)) % TRAIL_POINTS;
                            FastVecAdd(quads[piece].corner[n], &vars->trail[wing][point], half_width[n & 1]);
                        }
                        draw_world_quad(&quads[piece], 0, 0);
                        wing = next_wing;
                    } while (wing < 2);
                    piece = next_piece;
                } while (piece < vars->trail_count);
            }
        }
        more = *index >= 0;
        index = next;
    } while (more);
}

/* Puts the tips of the wings of a Blarg ship in its trails: the newest point follows the ship, and every fourth frame a
   new one starts. The first ship of the group that gets here in a frame has the trails of all of them drawn. */
void update_moby_trail_points(Moby *m) {
    BlargShipVars *vars = (BlargShipVars *)m->pvars;
    float left[4];
    float right[4];
    int frame;
    if ((pokitaru_frame_count & 3) == 0) {
        int count;
        float length = blarg_ship_trail_length;
        count = vars->trail_count;
        vars->trail_head = (vars->trail_head + 1) % TRAIL_POINTS;
        if ((float)count < length) {
            vars->trail_count = count + 1;
        }
    }
    *(VecQuad *)left = 0;
    /* The tips of the wings: 1.2 back, 0.7 to the side, 0.3 up. */
    left[1] = 0.7f;
    left[0] = -1.2f;
    left[2] = 0.3f;
    transform_vector_by_basis(left, left, &m->rot_row0);
    FastVecAdd(&vars->trail[0][vars->trail_head], left, &m->pos);
    vars->trail[0][vars->trail_head].f[3] = 1.0f;
    *(VecQuad *)right = 0;
    right[0] = -1.2f;
    right[1] = -0.7f;
    right[2] = 0.3f;
    transform_vector_by_basis(right, right, &m->rot_row0);
    FastVecAdd(&vars->trail[1][vars->trail_head], right, &m->pos);
    frame = pokitaru_frame_count;
    vars->trail[1][vars->trail_head].f[3] = 1.0f;
    if (frame != 0) {
        /* The ships of the group share this number. */
        int *drawn_frame = vars->trail_frame;
        if (frame != *drawn_frame) {
            *drawn_frame = frame;
            AddDrawCallback(draw_linked_moby_trails, m);
        }
    }
}

extern int skill_point_18_kill_count MACRO_ADDR;
extern u8 gSkillPoints[] NOT_SDA;

#define SKILL_POINT_BLARG_SHIPS 18 /* three Blarg ships of Pokitaru with the Visibomb */

/* What happens when a Blarg ship is hit: it is counted, also for the skill point, and it goes down. A ship that hunts
   the hero also goes down when it flies into something, and hides when the hero leaves the jet. Weapons can aim at the
   ships only while the hero is in the jet. */
void update_moby_hit_stats_and_state(Moby *m) {
    BlargShipVars *vars = (BlargShipVars *)m->pvars;
    HitMessage *message = (HitMessage *)MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    Hero *hero;
    m->hit_slot = MOBY_NO_HIT;
    hero = &g_hero;
    if (hero->state.current != HERO_STATE_RIDE) {
        m->flags &= ~MOBY_IS_TARGET;
    } else {
        m->flags |= MOBY_IS_TARGET;
    }
    if (message != 0) {
        MoveUsage *records = help_records;
        int new_state;
        int state;
        /* BUG: this is the number of the message, not its row in help_records, and far behind the end of them. */
        COUNT_USE(records[HELP_JET_MISSILES])
        if (g_current_level_index == LEVEL_POKITARU && message->source != 0 &&
            ((Moby *)message->source)->oclass == MOBY_CLASS_VISIBOMB_MISSILE) {
            if (++skill_point_18_kill_count >= 3 && gSkillPoints[SKILL_POINT_BLARG_SHIPS] == 0) {
                gSkillPoints[SKILL_POINT_BLARG_SHIPS] = 1;
                Moby_PlayCommonSound(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        if (vars->hunter != 0) {
            new_state = BLARG_SHIP_HUNTER_HIT;
            state = m->state;
        } else {
            state = m->state;
            new_state = BLARG_SHIP_SHOT_DOWN;
        }
        if (state != new_state) {
            m->state = new_state;
            BLEND_TO(m, 1, 10)
        }
    } else if (m->state == BLARG_SHIP_HUNTS) {
        Hero *pilot = &g_hero;
        if (pilot->state.current != HERO_STATE_RIDE) {
            m->state = BLARG_SHIP_WAITS;
            m->collision = 0;
            m->flags |= MOBY_HIDDEN;
        }
        if (coll_sphere(1.0f, &m->pos, 0, m)) {
            m->state = BLARG_SHIP_HUNTER_HIT;
            BLEND_TO(m, 1, 10)
        }
    }
}

extern LevelPath *pokitaru_paths[];

/* Moves a Blarg ship along its path: it looks the way that the path goes, with the turn from one piece to the next
   spread over the whole piece, and flies beside the path, at side_distance. */
void update_moby_path_transform(Moby *m) {
    float basis[4][4];
    float from[4];
    float to[4];
    float next[4];
    float goal[4];
    float rot[4];
    float step[4];
    float unused_speed;
    BlargShipVars *vars = (BlargShipVars *)m->pvars;
    LevelPath *path = pokitaru_paths[vars->path];
    int point = vars->point;
    int count;
    float yaw, next_yaw, pitch, distance;

    qcopy(from, &path->points[point]);
    count = path->count;
    qcopy(to, &path->points[(point + 1) % count]);
    qcopy(next, &path->points[(point + 2) % count]);
    clear_vector(rot);
    /* The turn of this piece and of the next one, mixed by how far it is on the piece. */
    yaw = fast_atan2(from[0] - to[0], from[1] - to[1]);
    next_yaw = fast_atan2(to[0] - next[0], to[1] - next[1]);
    pitch = fast_atan2(vec_distance_xy(from, to), to[2] - from[2]);
    rot[1] =
        FastAddRots(FastSubRots(fast_atan2(vec_distance_xy(to, next), next[2] - to[2]), pitch) * vars->progress, pitch);
    rot[2] = FastAddRots(FastSubRots(next_yaw, yaw) * vars->progress, yaw);
    qcopy(&m->rot, rot);
    /* The angles look backwards along the path, so a ship that flies forwards turns around. */
    if (vars->speed > 0.0f) {
        m->rot.z = FastAddRots(m->rot.z, 3.14159f);
        m->rot.y = -m->rot.y;
    }
    /* Its place: beside the path, at side_angle around it. */
    lerp_vector(goal, from, to, vars->progress);
    euler_to_matrix(basis, rot);
    vec_scale_to_length(step, basis[1], vars->side_distance * FastSin(vars->side_angle));
    FastVecAdd(goal, goal, step);
    vec_scale_to_length(step, basis[2], vars->side_distance * FastCos(vars->side_angle));
    FastVecAdd(goal, goal, step);
    /* Go there, faster and faster, at most 20 metres a second. */
    unused_speed = 0.0f;
    distance = fast_vec_dist(&m->pos, goal);
    ApproachWithVelocity(&unused_speed, &vars->move_speed, distance, g_frame_time_sq * 10.0f, g_frame_time_sq * 10.0f,
                         g_frame_time * 20.0f);
    FastVecSub(step, goal, &m->pos);
    vec_scale_to_length(step, step, vars->move_speed);
    FastVecAdd(&m->pos, &m->pos, step);
}

extern int green_falls_texture_2b_batch_uv_tables[];
extern int green_falls_texture_2b_batch_position_tables[];
extern IntPair green_falls_2b_scroll[] MACRO_ADDR;

#define TANKER_BATCHES 5

/* Draws the part of the oil tankers whose texture moves: five pieces, each with its texture points moved on by row
   `scroll` of green_falls_2b_scroll. */
void queue_oil_tanker_front_texture_2b_batches(int scroll) {
    int i;
    for (i = 0; i < TANKER_BATCHES; i++) {
        add_uv_scroll_offset(green_falls_scrolled_uvs, green_falls_texture_2b_batch_uv_tables[i],
                             green_falls_texture_2b_batch_vertex_counts[i], &green_falls_2b_scroll[scroll]);
        draw_env_overlay_mesh(green_falls_texture_2b_batch_vertex_counts[i],
                              green_falls_texture_2b_batch_position_tables[i],
                              green_falls_texture_2b_batch_color_tables[i], green_falls_scrolled_uvs, 1);
    }
}
