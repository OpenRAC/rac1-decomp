/*
 * The fights with ships of Gemlik and the fleet: marks on the screen, ammo and health for the ship, and its rockets.
 * Starts at 0x002B7D50. turrets_and_fighter_jet.c of Gemlik and fighter_jet_and_turrets.c of the fleet use most of it.
 * On Gemlik ammo and health lie at the same places: each waits for the other to be taken (data).
 */
#include "common.h"
#include "structs/camera.h"
#include "structs/gs_packet.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/particle.h"
#include "structs/target_info.h"
#include "pvars/ship_rocket.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "callees.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/effect_particle_updates.h"
#include "enums/hero_state.h"
#include "enums/moby_class.h"
#include "enums/ground_type.h"

typedef unsigned int Quad128 __attribute__((mode(TI)));

extern int gemlik_dma_packet_cursor MACRO_ADDR;
extern Quad128 l13_shape_2d_prim_tag;
extern Quad128 l13_shape_2d_points_tag;
extern int g_screen_extent[];
extern int truncate_float_to_s32(float);

#define SHAPE_PRIM 324 /* PRIM: a triangle strip with blending, and places in UV */

/* Draws a flat shape of `count` points (x and y in pixels, as a triangle strip) round the place x, y of the screen,
   turned by `angle`. `depth` is its place in the depth buffer.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b7d50.c, FUN_L13_002b7d50. */
void draw_turned_shape_2d(short *points, int count, float x, float y, unsigned int depth, unsigned long color,
                          float scale, float angle) {
    float matrix[4][4];
    float rot[4];
    float place[4];
    float point[4];
    int quadwords = (count + 1) / 2 + 3;
    unsigned long *out;
    int screen_x, screen_y;
    int i;
    *(int *)(gemlik_dma_packet_cursor + 0) = DMA_CNT(quadwords);
    *(int *)(gemlik_dma_packet_cursor + 4) = 0;
    *(int *)(gemlik_dma_packet_cursor + 8) = 0;
    *(int *)(gemlik_dma_packet_cursor + 12) = VIF_DIRECT(quadwords);
    {
        char *tag = (char *)gemlik_dma_packet_cursor;
        gemlik_dma_packet_cursor = (int)(tag + 16);
        qcopy((void *)gemlik_dma_packet_cursor, &l13_shape_2d_prim_tag);
        *(short *)(tag + 16) = 1 - 32768; /* one loop, the end of the packet */
    }
    {
        unsigned long *registers = (unsigned long *)((char *)gemlik_dma_packet_cursor + 16);
        gemlik_dma_packet_cursor = (int)registers;
        registers[0] = SHAPE_PRIM;
        registers[1] = color;
    }
    {
        char *tag = (char *)gemlik_dma_packet_cursor;
        gemlik_dma_packet_cursor = (int)(tag + 16);
        qcopy((void *)gemlik_dma_packet_cursor, &l13_shape_2d_points_tag);
        *(short *)(tag + 16) = count - 32768;
    }
    *(Quad128 *)rot = 0;
    rot[2] = angle;
    gemlik_dma_packet_cursor += 16;
    out = (unsigned long *)gemlik_dma_packet_cursor;
    euler_to_matrix(matrix, rot);
    for (i = 0; i < count; i++) {
        *(Quad128 *)point = 0;
        point[0] = IntToFloat(points[i * 2]);
        point[1] = IntToFloat(points[i * 2 + 1]);
        *(Quad128 *)place = *(Quad128 *)point;
        transform_vector(place, place, matrix);
        FastVecScale(place, place, scale);
        place[0] += x;
        place[1] += y;
        screen_x = truncate_float_to_s32(place[0] * 16.0f);
        screen_y = truncate_float_to_s32(place[1] * 16.0f);
        out[i] = (unsigned long)SCREEN_X(screen_x) | ((unsigned long)SCREEN_Y(screen_y) << 16) |
                 ((unsigned long)depth << 32);
    }
    gemlik_dma_packet_cursor += ((count + 1) / 2) * 16;
}

/* Goes from `from` to `to` while x goes from `low` to `high`: slowly at first, the more so the higher `softness` is (1
   is a straight line; each step more squares the part again). With `is_angle` it takes the short way round. */
float ease_between(int is_angle, int softness, float x, float from, float to, float low, float high) {
    float part;
    float rest;
    float result = 0.0f;
    int i;
    if (x > low) {
        part = (x - low) / (high - low);
        if (part < 0.0f) {
            part = 0.0f;
        }
        if (part > 1.0f) {
            part = 1.0f;
        }
        for (i = 1; i < softness; i++) {
            part = part * part;
        }
        rest = 1.0f - part;
        if (is_angle != 0) {
            result = FastAddRots(from, FastSubRots(to, from) * part);
        } else {
            result = from * rest + to * part;
        }
    } else {
        result = from;
    }
    return result;
}

/* Moby.state of a pickup */
enum ShipPickupState {
    PICKUP_STARTS = 0,
    PICKUP_IS_HIDDEN = 1,
    PICKUP_WAITS_FOR_MOBY = 2,
    PICKUP_WAITS = 3,
    PICKUP_IS_THERE = 4,
    PICKUP_IS_TAKEN = 5, /* it shrinks */
    PICKUP_IS_GONE = 6
};

/* Ammo or health for a ship */
typedef struct ShipPickupVars {
    s32 waits_for; /* 0x00 it comes when this moby is gone, or in state `for_state`; -1 none */
    s32 for_state; /* 0x04 with -1 it does not wait at all */
    s32 wait; /* 0x08 frames until it can come back after it was taken; -1 at once */
    u8 is_there_at_once; /* 0x0C */
    u8 comes_back; /* 0x0D */
    s32 timer; /* 0x10 */
    f32 sway; /* 0x14 how far up it is now */
    f32 sway_angle; /* 0x18 */
} ShipPickupVars;

/* Makes ammo (class SHIP_AMMO_PICKUP) or health (SHIP_HEALTH_PICKUP) for a ship. 0 when there is no room for a moby. */
Moby *spawn_ship_pickup(void *position, int moby_class) {
    Moby *m = (Moby *)CreateMoby(moby_class);
    if (m != 0) {
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = PICKUP_STARTS;
        m->command = 0;
        qcopy(&m->pos, position);
        moby_build_matrix(m);
        copy_hero_light(m);
    }
    return m;
}

extern Hero g_hero;
extern struct Moby *gemlik_mobys MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern Moby *gemlik_coll_hit_moby __attribute__((section(".data")));

#define IS_THERE(moby) ((moby) != 0 && (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED)
#define IS_SHIP(class)                                                            \
    ((class) == MOBY_CLASS_JET_FIGHTER || (class) == MOBY_CLASS_FIGHTER_JET_69 || \
     (class) == MOBY_CLASS_FIGHTER_JET_1379)

/* The level is 1024 m wide, long and high. */
#define KEEP_IN_LEVEL(place) \
    if ((place) < 20.0f)     \
        (place) = 20.0f;     \
    if (1003.0f < (place))   \
        (place) = 1003.0f;

/* Ammo or health for a ship: it can wait for a moby or a time, then turns in the air, flies to a ship that comes near,
   and gives 5 rockets or 10 health when it gets there. */
void ShipPickupUpdate(Moby *m) {
    ShipPickupVars *vars = (ShipPickupVars *)m->pvars;
    Moby *ship = (Moby *)g_hero.ship_moby;
    int hit = 0;
    float distance = 100000.0f;
    float middle[4];
    float way[4];
    float full_scale, start_scale;
    short class;
    float frame_time;
    switch (m->state) {
        case PICKUP_STARTS:
            if (vars->is_there_at_once != 0) {
                m->scale = m->pclass->scale;
                m->state = PICKUP_IS_THERE;
                break;
            }
            m->collision = 0;
            m->visible = 0;
            m->flags |= MOBY_HIDDEN;
            full_scale = m->pclass->scale;
            m->state = PICKUP_IS_HIDDEN;
            m->scale = full_scale * 0.1f;
            break;
        case PICKUP_IS_HIDDEN:
            if (vars->waits_for != -1) {
                m->state = PICKUP_WAITS_FOR_MOBY;
                break;
            }
            m->state = PICKUP_WAITS;
            break;
        case PICKUP_WAITS_FOR_MOBY: {
            int number = vars->waits_for;
            Moby *other = &gemlik_mobys[number];
            if (IS_THERE(other) && vars->for_state != -1 && other->state != vars->for_state) {
                goto moves;
            }
            m->state = PICKUP_WAITS;
            break;
        }
        case PICKUP_WAITS:
            if (vars->wait == -1 || fast_dec_timer(&vars->timer)) {
                m->state = PICKUP_IS_THERE;
            }
            if (m->state != PICKUP_IS_THERE)
                goto moves;
            m->collision = m->pclass->collision;
            m->visible = 1;
            m->flags &= 0xFFFF & ~MOBY_HIDDEN;
            start_scale = m->pclass->scale;
            m->scale = start_scale * 0.1f;
            break;
        case PICKUP_IS_THERE:
            m->rot.z = FastAddRots(m->rot.z, g_frame_time * DEG(45));
            KEEP_IN_LEVEL(m->pos.x)
            KEEP_IN_LEVEL(m->pos.y)
            KEEP_IN_LEVEL(m->pos.z)
            moby_point_position(m, 0, middle);
            m->scale += (m->pclass->scale - m->scale) * 0.1f;
            if (coll_sphere(2.0f, middle, COLL_NO_LEVEL, m) && gemlik_coll_hit_moby != 0) {
                short class = gemlik_coll_hit_moby->oclass;
                if (IS_SHIP(class))
                    hit = 1;
            }
            if (g_hero.state.current == HERO_STATE_RIDE && IS_THERE(ship)) {
                short class = ship->oclass;
                if (IS_SHIP(class))
                    distance = fast_vec_dist(&ship->pos, &m->pos);
            }
            if (hit || distance < 4.0f) {
                class = m->oclass;
                m->collision = 0;
                switch (class) {
                    case MOBY_CLASS_SHIP_AMMO_PICKUP:
                        g_hero.ship_ammo += 5;
                        if (IS_THERE((Moby *)g_hero.ship_moby))
                            Moby_PlaySound(4, 0, g_hero.ship_moby);
                        if (g_hero.ship_ammo_max < g_hero.ship_ammo)
                            g_hero.ship_ammo = g_hero.ship_ammo_max;
                        break;
                    case MOBY_CLASS_SHIP_HEALTH_PICKUP:
                        g_hero.ship_hp += 10.0f;
                        if (IS_THERE((Moby *)g_hero.ship_moby))
                            Moby_PlaySound(5, 0, g_hero.ship_moby);
                        if (g_hero.ship_hp_max < g_hero.ship_hp)
                            g_hero.ship_hp = g_hero.ship_hp_max;
                        break;
                }
                m->state = PICKUP_IS_TAKEN;
                break;
            } else if (distance < 40.0f && m->visible != 0) {
                float step = 0.8f / square_root(distance);
                FastVecSub(way, &ship->pos, &m->pos);
                vec_scale_to_length(way, way, step);
                FastVecAdd(&m->pos, &m->pos, way);
            }
            goto moves;
        case PICKUP_IS_TAKEN: {
            float turn = m->pclass->scale - m->scale;
            m->rot.z = FastAddRots(m->rot.z, turn + turn);
            m->scale += (m->pclass->scale * 0.01f - m->scale) * 0.3f;
            if (m->scale < m->pclass->scale * 0.05f)
                m->state = PICKUP_IS_GONE;
            break;
        }
        case PICKUP_IS_GONE:
            if (vars->comes_back == 0) {
                DeleteMoby(m);
                return;
            }
            m->collision = 0;
            m->visible = 0;
            m->flags |= MOBY_HIDDEN;
            m->scale = m->pclass->scale * 0.1f;
            vars->timer = vars->wait;
            m->state = PICKUP_IS_HIDDEN;
            break;
    }
moves:
    frame_time = g_frame_time;
    bob_moby(0.7f, frame_time * DEG(70), m, &vars->sway_angle, &vars->sway);
    KEEP_IN_LEVEL(m->pos.x)
    KEEP_IN_LEVEL(m->pos.y)
    KEEP_IN_LEVEL(m->pos.z)
}

/* Makes a rocket at `pos`, turned as `rot`, that flies at `target` (0 none: straight on) for `life` frames. It is as
   much too big or small as its owner is. 0 when there is no room for a moby. */
Moby *spawn_fighter_jet_rocket(Moby *owner, void *pos, Moby *target, void *rot, int life, float speed) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_ROCKET_295);
    if (m != 0) {
        ShipRocketVars *vars = (ShipRocketVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = 0;
        vars->owner = owner;
        vars->target = target;
        qcopy(&m->pos, pos);
        qcopy(&m->rot, rot);
        if (target != 0) {
            MobyTargetInfo *info;
            vars->target_class = target->oclass;
            info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
            if (info != 0) {
                info->flags |= MOBY_INFO_MISSILE_COMES;
            }
        }
        vars->life = life;
        vars->speed = speed;
        *(int *)&vars->yaw_velocity = 0;
        *(int *)&vars->pitch_velocity = 0;
        BuildSphericalOffset(&vars->velocity, speed, ((Vec4f *)rot)->z, -((Vec4f *)rot)->y);
        if (m->next_seq != 1) {
            MobyBlendAnimation(m, 1, 0, 10);
        }
        FastVecAdd(&m->pos, &m->pos, &vars->velocity);
        if (vars->target != 0) {
            qcopy(&vars->target_pos, &vars->target->pos);
        }
        m->scale = m->pclass->scale * (owner->scale / owner->pclass->scale);
        moby_build_matrix(m);
        spawn_glow_on_moby_particle(m, 0x60808080, life, 0, 500000.0f);
    }
    return m;
}

/* The textures of the particles, by type (enum PartType). */
typedef struct PartTextures {
    unsigned char *of_type[23];
    unsigned char *drifting_glow; /* 0x5C PART_TYPE_DRIFTING_GLOW */
} PartTextures;

extern float SteerAngleWithVelocity_v(float *, float, float *, float, float, float) __asm__("func_L00_0025CE58");
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern PartTextures gemlik_part_type_textures;
extern Vec4A gemlik_coll_hit_point;

#define THIRD 0.33333334f

/* A frame of the rocket of a fighter jet: it leaves sparks and smoke, turns to its target as long as that moves no more
   than 3 m per frame, and explodes at what it hits. It is gone after its time, or at the edge of the level. */
void fighter_jet_rocket_update(Moby *m) {
    ShipRocketVars *vars = (ShipRocketVars *)m->pvars;
    Vec4A old_pos;
    Vec4A nose;
    Vec4A work;
    Vec4A smoke_velocity;
    Vec4A random;
    struct PartBase *part;
    float way;

    qcopy(&old_pos, &m->pos);
    m->scale += (m->pclass->scale - m->scale) * 0.1f;
    *(Quad128 *)&random = 0;
    random.x = random_float_between(-1.0f, 1.0f);
    random.y = random_float_between(-1.0f, 1.0f);
    random.z = random_float_between(-1.0f, 1.0f);
    smoke_velocity = random;
    vec_scale_to_length(&smoke_velocity, &smoke_velocity, random_float_between(0.1f, 0.2f) * g_frame_time_r);
    vec_scale_to_length(&work, vars, -random_float_between(g_frame_time_r * 0.1f, g_frame_time_r));
    FastVecAdd(&smoke_velocity, &smoke_velocity, &work);
    part = spawn_cloud_particle(&m->pos, &smoke_velocity, scale_ticks(6), 127, 0xB0B0B0, 3, 40000.0f, 1000.0f, 1.0f,
                                -0.0004f, 0.0f);
    if (part != 0) {
        part->blend = 72;
    }
    /* smoke and a spark in each third of the way it goes */
    for (way = 0.0f; way < 1.0f; way += THIRD) {
        vec_scale_to_length(&work, vars, random_float_between(way, way + THIRD) * vars->speed);
        FastVecAdd(&work, &work, &m->pos);
        part = spawn_cloud_particle(&work, &smoke_velocity, scale_ticks(60), 127, 0x606060, 3, 40000.0f, 1000.0f, 1.0f,
                                    -0.0002f, 0.0f);
        if (part != 0) {
            PartTextures *textures = &gemlik_part_type_textures;
            part->texture = *textures->drifting_glow; /* not the picture of a cloud */
            part->blend = 72;
        }
        *(Quad128 *)&random = 0;
        random.z = 0.02f;
        transform_vector_by_basis(&random, &random, &m->rot_row0);
        rotate_vector_around_axis(&random, &random, &m->rot_row0, random_angle_radians());
        part = (struct PartBase *)spawn_spark_particle(&work, &random, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(5), 1,
                                                       20000.0f);
        if (part != 0) {
            part->blend = 72;
        }
    }
    if (vars->target != 0 && !(vars->target->flags & MOBY_IS_TARGET) && (vars->target->flags & MOBY_HIDDEN) &&
        vars->target->collision == 0) {
        vars->target = 0;
    }
    if (vars->target != 0 && vars->target->oclass == vars->target_class && vars->target->state != MOBY_FREE &&
        vars->target->state != MOBY_DELETED && fast_vec_dist(&vars->target_pos, &vars->target->pos) < 3.0f) {
        m->rot.z = fast_atan2(vars->target->pos.x - m->pos.x, vars->target->pos.y - m->pos.y);
        m->rot.y = -fast_atan2(vec_distance_xy(&m->pos, &vars->target->pos), vars->target->pos.z - m->pos.z);
        qcopy(&vars->target_pos, &vars->target->pos);
    } else {
        SteerAngleWithVelocity_v(&m->rot.z, m->rot.z, &vars->yaw_velocity, g_frame_time_sq * DEG(14400),
                                 g_frame_time_sq * DEG(14400), g_frame_time_r * DEG(144000));
        SteerAngleWithVelocity_v(&m->rot.y, m->rot.y, &vars->pitch_velocity, g_frame_time_sq * DEG(14400),
                                 g_frame_time_sq * DEG(14400), g_frame_time_r * DEG(144000));
        vars->target = 0;
    }
    BuildSphericalOffset(vars, vars->speed, m->rot.z, -m->rot.y);
    FastVecAdd(&m->pos, &m->pos, vars);
    if (m->pos.x < 2.0f || m->pos.x > 1021.0f || m->pos.y < 2.0f || m->pos.y > 1021.0f || m->pos.z < 2.0f ||
        m->pos.z > 1021.0f) {
        DeleteMoby(m);
        return;
    }
    moby_point_position(m, 1, &nose);
    if (coll_line(&old_pos, &nose, 0, vars->owner, 0) != 0) {
        qcopy(&work, &gemlik_coll_hit_point);
        spawn_explosion(m, vars, &work, 2.0f, 10.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, 0, 20.0f, 0, 1, -1, 0);
        DeleteMoby(m);
        return;
    }
    if (fast_dec_timer(&vars->life) != 0) {
        DeleteMoby(m);
    }
}

#define CAMERA_ID_PATH 19

extern Camera *gemlik_current_camera;
extern CameraDef *gemlik_camera_descriptors MACRO_ADDR;

/* Ends the flight of a camera that flies along a path, if such a one is on. */
void end_path_camera(int index) {
    Camera *camera = gemlik_current_camera;
    CameraDef *def = (CameraDef *)(index * 32 + (int)gemlik_camera_descriptors);
    PathCameraInfo *info = (PathCameraInfo *)def->info;
    if (camera->id == CAMERA_ID_PATH)
        info->finished = 1;
}
