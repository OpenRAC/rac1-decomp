/* Things of the Blarg troopers. Their shot (class BLARG_SHOT), which the troopers of Eudora and Hoven and the guns of
   the Planet Buster on Hoven fire. The gun that a trooper holds (GUN_499). And the smoke when such a trooper is gone,
   which the bomb thrower of Batalia uses too. */
#include "common.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/moby.h"
#include "structs/hit_response.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/level.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/smoke_puff_projectiles.h"
#include "overlays/l04_eudora/big_axebot.h"

extern struct Hero g_hero_r __asm__("D_0013F450");
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;

/* Moby.command of a shot */
enum BlargShotState {
    BLARG_SHOT_FLIES = 0,
    BLARG_SHOT_IS_OVER = 1 /* it goes on for a quarter of its time, but does no more damage */
};

/* Shot of a Blarg trooper, or of a BIG_SHOT_OWNER, whose shot is bigger, and blue. That is a storage tank on Quartu,
   which fires nothing: a leftover (assumed). */
typedef struct BlargShotVars {
    Vec4f velocity; /* 0x00 per frame */
    f32 spin; /* 0x10 a quarter turn per second at most, either way */
    s32 unk_14; /* 0x14 only set to 0 */
    Moby *owner; /* 0x18 */
    s16 time; /* 0x1C frames left */
    s16 full_time; /* 0x1E */
    f32 hero_distance; /* 0x20 in the last frame */
    s32 comes_closer; /* 0x24 it came closer to the hero */
    s32 sound_played; /* 0x28 the sound when it goes past them */
} BlargShotVars;

#define BIG_SHOT_OWNER MOBY_CLASS_QUARTU_STORAGE_TANK

/* Makes a shot at `pos` that moves by `velocity` per frame, for `life` frames. 0 when there is no room for a moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002aee30.c, FUN_L04_002aee30. */
void *spawn_blarg_trooper_projectile(void *owner_moby, void *pos, void *velocity, int life) {
    Moby *owner = (Moby *)owner_moby;
    Moby *m;
    BlargShotVars *vars;
    Vec4 start;
    Vec4 way;
    Vec4 *p = &start;
    Vec4f *v = (Vec4f *)&way;

    start = *(Vec4 *)pos;
    way = *(Vec4 *)velocity;
    m = CreateMoby(MOBY_CLASS_BLARG_SHOT);
    if (m != 0) {
        vars = (BlargShotVars *)m->pvars;
        vars->owner = owner;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        if (owner->oclass != BIG_SHOT_OWNER)
            m->scale = m->scale * 0.5f;
        m->rot.x = 0.0f;
        m->rot.y = 0.0f;
        m->rot.z = fast_atan2(v->x, v->y);
        qcopy(&m->pos, p);
        qcopy(&vars->velocity, v);
        vars->spin = random_float_between(-(g_frame_time_r * DEG(90)), g_frame_time_r * DEG(90));
        vars->unk_14 = 0;
        vars->time = life;
        vars->full_time = life;
        vars->hero_distance = fast_vec_dist(&m->pos, &g_hero_r.motion.pos);
        vars->comes_closer = 0;
        vars->sound_played = 0;
        if (owner->oclass == BIG_SHOT_OWNER) {
            spawn_glow_on_moby_particle(m, 0x2F7F4F4F, life * 5 / 4, -1, 100000.0f);
            spawn_glow_on_moby_particle(m, 0x4F7F7F7F, life * 5 / 4, -1, 40000.0f);
        } else {
            spawn_glow_on_moby_particle(m, 0x2F4F7F7F, life * 5 / 4, -1, 100000.0f);
            spawn_glow_on_moby_particle(m, 0x4F6F7F7F, life * 5 / 4, -1, 40000.0f);
        }
        moby_build_matrix(m);
    }
    return m;
}

extern struct Hero g_hero;
extern float g_frame_time MACRO_ADDR;
extern s32 g_current_level_index SDATA(g_current_level_index);
extern f32 eudora_camera_pos[];
extern Vec4 eudora_coll_hit_point;
extern u8 eudora_coll_hit_normal[];

/* HitInfo.flags of the shot; the lowest bit is HIT_HURTS_HERO. */
#define HIT_FROM_BLARG (HIT_FROM_MOBY | HIT_HURTS_HERO)
#define HIT_FROM_BIG_BLARG (HIT_FROM_MOBY | HIT_FROM_GUN | HIT_HURTS_HERO)

/* A frame of the shot of a Blarg trooper: it flies on, makes its sound when it goes past the hero, and bursts into five
   sparks at what it hits. It is gone far from the camera, or outside of the level.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002aee30.c, FUN_L04_002af058. */
void blarg_trooper_projectile_update(struct Moby *m) {
    Vec4 old_pos;
    HitInfo hit;
    Vec4 spark_velocity;
    Vec4 random;
    BlargShotVars *vars = (BlargShotVars *)m->pvars;
    HitInfo *sent_hit;
    f32 range;
    f32 distance;
    s32 i;

    /* How far from the camera it still goes on. */
    range = 64.0f;
    if (vars->owner->oclass == BIG_SHOT_OWNER)
        range = 128.0f;
    if (g_current_level_index == LEVEL_HOVEN)
        range = 100.0f;
    distance = fast_vec_dist(&m->pos, &g_hero.motion.pos);
    qcopy(&old_pos, &m->pos);
    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    if (vars->sound_played == 0 && vars->comes_closer != 0 && vars->hero_distance < distance && distance < 3.0f) {
        Moby_PlaySound(0, 0, m);
        vars->sound_played = 1;
    }
    if (distance < vars->hero_distance)
        vars->comes_closer = 1;
    vars->hero_distance = distance;
    if (m->pos.x < 0.0f || m->pos.y < 0.0f || m->pos.z < 0.0f || range < vec_distance_xy(&m->pos, eudora_camera_pos)) {
        DeleteMoby(m);
        return;
    }

    sent_hit = 0;
    if (m->command == BLARG_SHOT_FLIES) {
        /* The shot of a turret or a BIG_SHOT_OWNER does 3 damage, all others 1. */
        hit.source = m;
        if (vars->owner->oclass == BIG_SHOT_OWNER || vars->owner->oclass == MOBY_CLASS_TURRET) {
            hit.flags = HIT_FROM_BIG_BLARG;
            hit.damage = 3.0f;
        } else {
            hit.flags = HIT_FROM_BLARG;
            hit.damage = 1.0f;
        }
        hit.has_push = 1;
        qcopy(&hit.push, &vars->velocity);
        vec_set_length_xy(&hit.push, &hit.push, 1.0f);
        sent_hit = &hit;
        hit.push.f[2] = 1.0f;
        hit.push.f[3] = HIT_PUSH_MARK;
        hit.strength = hit.kind = HIT_KIND_SHOT;
        hit.source_class = m->oclass;
    }
    /* Its time is over, but its light needs a while to go out. */
    if (FastDecTimer(&vars->time) && m->command == BLARG_SHOT_FLIES) {
        m->command = BLARG_SHOT_IS_OVER;
        vars->time = vars->full_time / 4;
    } else if (vars->time <= 0 && m->command != BLARG_SHOT_FLIES) {
        DeleteMoby(m);
        return;
    }
    if (coll_line(&old_pos, &m->pos, 0, vars->owner, sent_hit) == 0)
        return;

    qcopy(&m->pos, &eudora_coll_hit_point);
    if (m->command == BLARG_SHOT_FLIES) {
        /* sparks that fly back from the wall, each a little its own way */
        for (i = 0; i < 5; i++) {
            random.q = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            spark_velocity.q = random.q;
            reflect_vector(&random, &vars->velocity, eudora_coll_hit_normal);
            vec_scale_to_length(&spark_velocity, &spark_velocity, FastVecLength(&random) * 0.5f);
            FastVecAdd(&spark_velocity, &random, &spark_velocity);
            vec_scale_to_length(&spark_velocity, &spark_velocity,
                                random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
            spawn_fading_particle(&m->pos, &spark_velocity, 0x7F2F4F6F,
                                  random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
        }
    }
    DeleteMoby(m);
}

/* Places on the moby, with the size of the puffs there in w. */
extern Vec4 puff_edge_points[];
extern float puff_edge_scale SDATA(puff_edge_scale);

/* Puts `count` puffs of smoke on the line between two of those places. */
void spawn_puffs_along_edge(Moby *m, int from, int to, int count) {
    float start[4], end[4];
    Vec4 *from_point, *to_point;
    from_point = &puff_edge_points[from];
    qcopy(start, from_point);
    start[3] = 1.0f;
    transform_vector_by_basis(start, start, &m->rot_row0);
    FastVecAdd(start, start, &m->pos);
    to_point = &puff_edge_points[to];
    qcopy(end, to_point);
    end[3] = 1.0f;
    transform_vector_by_basis(end, end, &m->rot_row0);
    FastVecAdd(end, end, &m->pos);
    spawn_smoke_puff_trail_with_endpoint_bursts(m, start, end, count, from_point->f[3] * puff_edge_scale,
                                                to_point->f[3] * puff_edge_scale);
}

extern int eudora_puff_count_a SDATA(eudora_puff_count_a);
extern int eudora_puff_count_b SDATA(eudora_puff_count_b);
extern int eudora_puff_count_c SDATA(eudora_puff_count_c);
extern int eudora_puff_count_d SDATA(eudora_puff_count_d);
extern int eudora_puff_count_e SDATA(eudora_puff_count_e);
extern int eudora_puff_count_f SDATA(eudora_puff_count_f);
extern int eudora_puff_count_g SDATA(eudora_puff_count_g);
extern int eudora_puff_count_h SDATA(eudora_puff_count_h);

/* The whole moby goes up in smoke. */
void spawn_puffs_along_edges(void *moby) {
    spawn_puffs_along_edge(moby, 0, 1, eudora_puff_count_a);
    spawn_puffs_along_edge(moby, 2, 3, eudora_puff_count_b);
    spawn_puffs_along_edge(moby, 4, 5, eudora_puff_count_c);
    spawn_puffs_along_edge(moby, 5, 6, eudora_puff_count_d);
    spawn_puffs_along_edge(moby, 6, 7, eudora_puff_count_e);
    spawn_puffs_along_edge(moby, 8, 9, eudora_puff_count_c);
    spawn_puffs_along_edge(moby, 9, 10, eudora_puff_count_d);
    spawn_puffs_along_edge(moby, 10, 11, eudora_puff_count_e);
    spawn_puffs_along_edge(moby, 12, 13, eudora_puff_count_f);
    spawn_puffs_along_edge(moby, 14, 15, eudora_puff_count_f);
    spawn_puffs_along_edge(moby, 16, 17, eudora_puff_count_g);
    spawn_puffs_along_edge(moby, 20, 21, eudora_puff_count_g);
    spawn_puffs_along_edge(moby, 18, 19, eudora_puff_count_h);
    spawn_puffs_along_edge(moby, 22, 23, eudora_puff_count_h);
}


/* Makes the gun that `owner` holds at `pos`, in the light that the owner is in. 0 when there is no room for a moby. */
void *spawn_gun(void *owner, void *pos) {
    Vec4 start = *(Vec4 *)pos;
    Vec4 *p = &start;
    Moby *m = CreateMoby(MOBY_CLASS_GUN_499);

    if (m != 0) {
        m->update_dist = 255;
        m->draw_dist = ((Moby *)owner)->draw_dist;
        m->visible = 1;
        *(int *)&m->rot.x = 0;
        *(int *)&m->rot.y = 0;
        m->rot.z = ((Moby *)owner)->rot.z;
        m->light = ((Moby *)owner)->light;
        qcopy(&m->pos, p);
        moby_build_matrix(m);
    }

    return m;
}
