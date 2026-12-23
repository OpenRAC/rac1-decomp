/* What some weapons send out: the ball of the Glove of Doom (class BOMB_230), the chickens of the Morph-o-Ray
   (MORPHORAY_CHICKEN) and their feathers (FEATHER), the shots of the Blaster (BLASTER_SHOT), the RYNO with its rockets
   (RYNO_ROCKET), and the drones (DRONE) of the Drone Device. And the crates (507 to 540).

   The weapons that make them are in visibomb_and_pyrocitor.c (Blaster), walloper_and_beam_effects.c (Morph-o-Ray) and
   trespasser_and_throwing_gloves.c (Glove of Doom, which also has the Doom Bots). docs/game/weapons.md tells it all
   together. Starts at 0x002C96D0. */
#include "common.h"
#include "enums/item_id.h"
#include "structs/knockback.h"
#include "structs/records.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/collision.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/walloper_and_beam_effects.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"
#include "overlays/shared/collision_queries.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/ground_type.h"
#include "overlays/shared/morphoray_chicken_and_drones.h"
#include "overlays/shared/frame_counts.h"
#include "pvars/crate.h"
#include "pvars/doom_ball.h"
#include "pvars/mine.h"
#include "pvars/missile.h"
#include "structs/camera.h"
#include "structs/particle.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/moby_anim.h"
#include "structs/hit_response.h"
#include "enums/game_mode.h"

extern Hero g_hero;
extern PadState g_controller_state;
extern CameraSystem gCameraLvl;
extern CollisionHit coll_hit_result;
extern Vec4 level_coll_hit_point; /* coll_hit_result.point */
extern Vec4 level_coll_resolved_pos; /* coll_hit_result.pushed */
extern Vec4 coll_hit_normal; /* coll_hit_result.normal */
extern Vec4 level_camera_pos; /* gCameraLvl.pos */
extern Moby *coll_sphere_moby_hits[];
extern Moby *active_mobies[];
extern Moby *updated_mobys MACRO_ADDR; /* all mobys that get an update */

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern int level_game_mode MACRO_ADDR;
extern int level_frame_count MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float cpu_frame_load MACRO_ADDR;
extern float level_draw_frame_load MACRO_ADDR;

extern unsigned char screen_globals_base[];
extern unsigned char gold_weapon_purchased[]; /* by ItemId */
extern unsigned char gold_weapon_purchased_20 NOT_SDA; /* ITEM_GLOVE_OF_DOOM */
extern unsigned char hero_globals_base[];
#define MAX_DRONES 6

#define GOLD_MORPH_O_RAY hero_globals_base[2] /* KEPT: gold_weapon_purchased[ITEM_MORPH_O_RAY] */

extern int truncate_float_to_s32(float);

#define HIT_MOBY ((Moby *)coll_hit_result.moby)

#define IS_GONE(moby) ((moby) == 0 || (moby)->state == MOBY_FREE || (moby)->state == MOBY_DELETED)

/* A way in any direction: each part from -1 to 1. */
#define RANDOM_WAY(way)                             \
    (way).q = 0;                                    \
    (way).f[0] = random_float_between(-1.0f, 1.0f); \
    (way).f[1] = random_float_between(-1.0f, 1.0f); \
    (way).f[2] = random_float_between(-1.0f, 1.0f);

/* ---- The ball of the Glove of Doom ---- */

/* The glove lets go of the ball at `pos`. If the ground of the hero moves, that speed is added. If a wall is in the
   way, the ball starts at the wall and bounces off.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002bffa8.c, FUN_L00_002c82f0. */
void throw_doom_ball(Vec4 *pos, Moby *ball, Vec4 *new_velocity) {
    u8 *velocity = ball->pvars; /* DoomBallVars.velocity */
    Hero *hero;
    Vec4f *ball_pos;
    Moby *hero_moby;
    Vec4 from, away;
    qcopy(velocity, new_velocity);
    hero = &g_hero;
    if (hero->ground_moby && get_moby_ride(hero->ground_moby)) {
        FastVecAdd(velocity, velocity, &hero->motion.displacement);
    }
    ball_pos = &ball->pos;
    qcopy(ball_pos, pos);
    {
        Hero *hero2 = &g_hero;
        hero_moby = hero2->moby;
    }
    from.q = ((Vec4 *)&hero_moby->pos)->q;
    /* From the middle of the hero, at the height of the hand. */
    from.f[2] = pos->f[2];
    if (coll_line(&from, pos, 0, (int)hero_moby, 0)) {
        char *point = (char *)&level_coll_hit_point;
        float second_sq;
        qcopy(ball_pos, point);
        second_sq = g_frame_time_sq;
        point += 32; /* KEPT: coll_hit_result.normal */
        vec_scale_to_length(&away, point, second_sq * DOOM_BALL_GRAVITY - second_sq * 0.1f);
        FastVecAdd(ball_pos, ball_pos, &away);
        reflect_vector(velocity, velocity, point);
        FastVecScale(velocity, velocity, 0.6f);
    }
    ball->state = DOOM_BALL_FLIES;
}

/* Works out where the ball comes down, ten frames of flight at a time, and lets the mark there be drawn. Still in
   the hand it starts next to the hero, else where it is. Returns 1 if it found the place.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002c8440.c, FUN_L00_002c8440. */
s32 predict_doom_bot_spawner_landing(DoomBallVars *vars, Moby *ball, s32 mode) {
    Vec4 pos, velocity, last_pos, from, probe;
    s32 frames;
    s32 found = 0;
    s32 i;

    if (g_hero.state.current == HERO_STATE_STAND_STILL)
        return 0;
    if (level_game_mode != 0)
        return 0;
    qcopy(&last_pos, &ball->pos);
    if (ball->state == DOOM_BALL_IN_HAND) {
        /* Where the hand lets go: 0.86 away, 21 degrees to the right and 0.39 up. */
        pos.f[0] = FastCos(FastAddRots(-0.36196801f, fast_atan2(g_hero.facing_x, g_hero.facing_y))) * 0.85903901f;
        pos.f[1] = FastSin(FastAddRots(-0.36196801f, fast_atan2(g_hero.facing_x, g_hero.facing_y))) * 0.85903901f;
        pos.f[2] = 0.0f;
        FastVecAdd(&pos, &pos, &g_hero.motion.pos);
        pos.f[2] += 0.39082f;
        qcopy(&velocity, &vars->velocity);
        if (g_hero.state.control_mode == HERO_MODE_GRIND)
            FastVecAdd(&velocity, &velocity, &g_hero.motion.displacement);
        if (g_hero.ground_moby && get_moby_ride(g_hero.ground_moby) && mode != PREDICT_MOVING_GROUND)
            FastVecAdd(&velocity, &velocity, &g_hero.motion.displacement);
        frames = scale_ticks(300);
    } else {
        u8 *owner_vars = vars->owner->pvars;

        qcopy(&pos, &ball->pos);
        qcopy(&velocity, &vars->velocity);
        {
            s32 timer = vars->timer;
            s32 released = *(s32 *)(owner_vars + 80); /* GloveVars.held */

            frames = timer;
            if (released)
                vars->released = 1;
        }
    }
    velocity.f[2] -= g_frame_time * 0.5f;
    from.q = ((Vec4 *)&g_hero.moby->pos)->q;
    from.f[2] = pos.f[2];
    /* A wall between the hero and the hand: the mark goes there. */
    if (coll_line(&from, &pos, COLL_BOTH_SIDES, g_hero.moby, 0) && (CollType() || 0.0f < velocity.f[2])) {
        if (HIT_MOBY != 0 && coll_hit_result.surface <= 0) {
            if ((HIT_MOBY != g_hero.moby && HIT_MOBY != vars->owner) || frames < scale_ticks(300) - scale_ticks(10)) {
                /* On a moby the mark goes to its middle, not to the point that the ball touches. */
                probe.q = 0;
                probe.f[2] = 0.5f;
                qcopy(&vars->landing, &HIT_MOBY->pos);
                found = 1;
                FastVecAdd(&probe, &probe, &vars->landing);
                probe_ground_height(&probe, 0, 0.5f);
            }
        } else if (coll_hit_result.surface > 0) {
            qcopy(&vars->landing, &coll_hit_result.point);
            found = 1;
        }
    }
    /* The flight: ten frames for each turn of the loop. The hero and the glove are no obstacle in the first ten
       turns. */
    while (!fast_dec_timer(&frames) && !found) {
        qcopy(&last_pos, &pos);
        for (i = 9; i >= 0; i--) {
            FastVecAdd(&pos, &pos, &velocity);
            velocity.f[2] -= g_frame_time_sq * DOOM_BALL_GRAVITY;
        }
        if (!coll_line(&last_pos, &pos, COLL_BOTH_SIDES, ball, 0))
            continue;
        if (CollType() == GROUND_WATER && 0.0f < velocity.f[2])
            continue;
        if (HIT_MOBY != 0 && coll_hit_result.surface <= 0) {
            if ((HIT_MOBY == g_hero.moby || HIT_MOBY == vars->owner) && !(frames < scale_ticks(300) - scale_ticks(10)))
                continue;
            probe.q = 0;
            probe.f[2] = 0.5f;
            qcopy(&vars->landing, &HIT_MOBY->pos);
            FastVecAdd(&probe, &probe, &vars->landing);
            probe_ground_height(&probe, 0, 0.5f);
            break;
        } else if (coll_hit_result.surface > 0) {
            qcopy(&vars->landing, &coll_hit_result.point);
            break;
        }
    }
    if (frames == 0)
        return 0;
    /* This mode wants only a landing on ground that moves. */
    if (mode == PREDICT_MOVING_GROUND) {
        if (HIT_MOBY == 0)
            return 0;
        if (get_moby_ride(HIT_MOBY) == 0)
            goto not_moving_ground;
    }
    if (mode != PREDICT_HIDE_ON_MOVING_GROUND || HIT_MOBY == 0 || !get_moby_ride(HIT_MOBY))
        AddDrawCallback(draw_bomb_landing_marker, ball);
    /* A bit towards the camera, so that the ground does not hide the mark. */
    vars->landing_normal.q = coll_hit_normal.q;
    FastVecSub(&last_pos, &vars->landing, &level_camera_pos);
    FastVecScale(&last_pos, &last_pos, 0.95f);
    FastVecAdd(&vars->landing, &last_pos, &level_camera_pos);
    return 1;
not_moving_ground:
    /* KEPT: the same as above, but the code has it twice. */
    return 0;
}

extern Moby *g_coll_hit_moby; /* coll_hit_result.moby */

#define IS_OUTSIDE_LEVEL(m)                                                                                         \
    ((m)->pos.x < 2.0f || 1021.0f < (m)->pos.x || (m)->pos.y < 2.0f || 1021.0f < (m)->pos.y || (m)->pos.z < 2.0f || \
     1021.0f < (m)->pos.z)

/* Doom Bot spawner: one frame.
   In the hand it grows and shows where it would come down. Thrown, it flies and bounces. When it lies still it lets out
   four Doom Bots, each a quarter turn further; with 8 of them in the level it waits. Then it shrinks and goes. With the
   gold glove it is twice as big. */
void doom_ball_update(Moby *m) {
    DoomBallVars *vars;
    float ground, part, small, drop, lift;
    Vec4 next, line_from, line_to, probe;
    int hit;
    Hero *hero;
    Hero *base; /* KEPT: one variable for three addresses */
    char *carry;

    if (m == 0)
        return;
    vars = (DoomBallVars *)m->pvars;
    if (vars == 0)
        return;
    if (IS_OUTSIDE_LEVEL(m)) {
        DeleteMoby(m);
        return;
    }
    {
        Hero *hero2 = &g_hero;
        /* In the hand it hides together with the hero. */
        if (hero2->hide_hero != 0 && m->state < DOOM_BALL_FLIES) {
            m->flags = m->flags | (MOBY_HIDDEN | MOBY_NO_ANIM);
        } else {
            m->flags = m->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        }
    }
    /* On ground that moves, first try a landing on it; else show the mark on ground that stands still. */
    if (vars->owner->oclass == MOBY_CLASS_GLOVE_OF_DOOM && vars->released == 0 &&
        FastVecLength(&vars->velocity) > 0.0f) {
        Hero *hero2 = &g_hero;
        if (hero2->ground_moby == 0 || get_moby_ride(hero2->ground_moby) == 0) {
            predict_doom_bot_spawner_landing(vars, m, PREDICT_ANY);
        } else if (predict_doom_bot_spawner_landing(vars, m, PREDICT_MOVING_GROUND) == 0) {
            predict_doom_bot_spawner_landing(vars, m, PREDICT_HIDE_ON_MOVING_GROUND);
        }
    }
    switch (m->state) {
        case DOOM_BALL_STARTS:
            m->state = DOOM_BALL_IN_HAND;
            vars->spark_timer = scale_ticks(4);
            vars->timer = 0;
            vars->bot_count = 0;
            break;
        case DOOM_BALL_IN_HAND: {
            vars->timer = 0;
            {
                MobyClass *pclass = m->pclass;
                if (m->scale < pclass->scale * 0.25f) {
                    m->scale = m->scale + pclass->scale * (frame_scale * 0.05f);
                }
            }
            if (fast_dec_timer(&vars->spark_timer) != 0) {
                Hero *hero2;
                vars->spark_timer = scale_ticks(4);
                hero2 = &g_hero;
                if (hero2->hide_hero == 0) {
                    spawn_moby_heat_particle(m);
                }
            }
            {
                Hero *hero2 = &g_hero;
                /* It stays only as long as the glove is in the hand. */
                if (hero2->vehicle_mode == 0) {
                    Moby *owner = vars->owner;
                    if (owner != 0 && (owner->state & 0xF0) != 240) {
                        Moby *held = hero2->items[0].moby;
                        if (held != 0 && held->oclass == MOBY_CLASS_GLOVE_OF_DOOM) {
                            return;
                        }
                    }
                }
            }
            DeleteMoby(m);
            break;
        }
        case DOOM_BALL_FLIES: {
            float half = 0.5f;
            float size = IntToFloat(gold_weapon_purchased_20) + 1.0f;
            {
                MobyClass *pclass = m->pclass;
                if (m->scale < pclass->scale * half * size) {
                    m->scale = m->scale + pclass->scale * (frame_scale * 0.05f) * size;
                }
            }
            if (fast_dec_timer(&vars->spark_timer) != 0) {
                vars->spark_timer = scale_ticks(4);
                spawn_moby_heat_particle(m);
            }
            /* Flight: 9 a second faster down every second, bigger all the time. */
            vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * DOOM_BALL_GRAVITY;
            FastVecAdd(&next, &m->pos, &vars->velocity);
            carry = (char *)&g_hero.motion.platform_carry;
            add_vectors(&probe, &m->pos, carry);
            qcopy(&line_from, &m->pos);
            lift = 0.15f;
            {
                MobyClass *pclass = m->pclass;
                float below = frame_scale * lift * m->scale;
                line_from.f[2] = line_from.f[2] - below / pclass->scale;
                qcopy(&line_to, &next);
                line_to.f[2] = line_to.f[2] - below / pclass->scale;
            }
            qcopy(&probe, &next);
            hero = &g_hero;
            {
                Moby *hero_moby = hero->moby;
                drop = size * 0.2f;
                probe.f[2] = probe.f[2] + drop;
                /* A ball around it first, then a line at its lower edge. */
                hit = coll_sphere(size * 0.3f, &probe, COLL_MOVES, hero_moby);
            }
            if (hit != 0) {
                base = (char *)&level_coll_resolved_pos;
                qcopy(&m->pos, base);
                m->pos.z = m->pos.z - drop;
                small = 0.01f;
                /* It bounces with half of its speed; when that is nearly nothing it lies still. */
                reflect_vector(&vars->velocity, &vars->velocity, (char *)base + 16); /* coll_hit_result.normal */
                FastVecScale(&vars->velocity, &vars->velocity, half);
                if (FastVecLength(&vars->velocity) < frame_scale * small)
                    goto lies_still;
            } else {
                hit = coll_line(&line_from, &line_to, 0, (int)hero->moby, 0);
                if (hit == 0)
                    goto nothing_hit;
                base = (char *)&level_coll_hit_point;
                qcopy(&m->pos, base);
                {
                    MobyClass *pclass = m->pclass;
                    m->pos.z = m->pos.z + frame_scale * lift * m->scale / pclass->scale;
                }
                small = 0.01f;
                reflect_vector(&vars->velocity, &vars->velocity, (char *)base + 32); /* coll_hit_result.normal */
                FastVecScale(&vars->velocity, &vars->velocity, half);
                if (FastVecLength(&vars->velocity) < frame_scale * small)
                    goto lies_still;
            }
            if (hero->ground_moby == 0)
                goto move_on;
            if (get_moby_ride(hero->ground_moby) != 0) {
                float speed = FastVecLength(&vars->velocity);
                /* KEPT: g_hero.motion.displacement */
                if (speed < frame_scale * small + FastVecLength(carry - 64)) {
                    goto lies_still;
                }
            }
            goto add_ground_speed;
        lies_still: {
            int still_frames = *(unsigned short *)&vars->timer + 1;
            vars->timer = still_frames;
            /* On the ground of the level it opens; on a moby only after four seconds. */
            if (HIT_MOBY == 0 || coll_hit_result.surface > 0 || (short)still_frames > scale_ticks(240)) {
                m->state = DOOM_BALL_OPENS;
                vars->timer = 0;
            }
        }
        add_ground_speed:
            base = (char *)&g_hero;
            if (base->ground_moby != 0 && get_moby_ride(base->ground_moby) != 0) {
                FastVecAdd(&vars->velocity, &vars->velocity, &base->motion.displacement);
            }
        move_on:
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            spawn_moby_collision_particles(m);
            return;
        nothing_hit:
            qcopy(&m->pos, &next);
            return;
        }
        case DOOM_BALL_OPENS: {
            ground = probe_ground_height(&m->pos, 0, 0.5f);
            if (ground != 0.0f && g_coll_hit_moby != 0) {
                RotateWithMoby((int)m, g_coll_hit_moby, (char *)&m->pos, &m->rot, (char *)&m->pos, &m->rot);
            }
            if (FastDecTimer(&vars->timer) != 0) {
                /* How many Doom Bots are there already? */
                Moby *other = updated_mobys;
                int bots = 0;
                while (other != 0) {
                    if (other->oclass == MOBY_CLASS_DOOM_BOT && (other->state & 0xF0) != 240) {
                        bots++;
                        other = other->next;
                    } else {
                        other = other->next;
                    }
                }
                if (bots >= 8) {
                    vars->timer = scale_ticks(15);
                } else {
                    Hero *hero2 = &g_hero;
                    /* The next bot, a quarter turn further than the last one. */
                    float turn = DEG(360);
                    float quarter = 0.25f;
                    float speed;
                    part = 0.05f;
                    ground = FastCos((float)vars->bot_count * turn * quarter);
                    line_from.f[0] = frame_scale * part * ground;
                    ground = FastSin((float)vars->bot_count * turn * quarter);
                    speed = frame_scale * part;
                    speed = speed * ground;
                    line_from.f[1] = speed;
                    line_from.f[2] = frame_scale * 0.02f;
                    if (hero2->ground_moby != 0 && get_moby_ride(hero2->ground_moby) != 0) {
                        FastVecAdd(&line_from, &line_from, &hero2->motion.displacement);
                    }
                    FastVecAdd(&next, &line_from, &m->pos);
                    spawn_doom_bot(vars->owner, &next, &line_from);
                    vars->timer = scale_ticks(8);
                    vars->bot_count = vars->bot_count + 1;
                    if (vars->bot_count >= 4) {
                        m->state = DOOM_BALL_FADES;
                    }
                }
            }
            if (vars->bot_count < 2) {
                if (fast_dec_timer(&vars->spark_timer) != 0) {
                    vars->spark_timer = scale_ticks(4);
                    spawn_moby_heat_particle(m);
                }
            }
            break;
        }
        case DOOM_BALL_FADES:
            /* It shrinks and fades, and stays with the ground if that turns. */
            ground = m->scale * 0.92f;
            m->alpha = m->alpha - 4;
            m->scale = ground;
            ground = probe_ground_height(&m->pos, 0, 0.5f);
            if (ground != 0.0f && g_coll_hit_moby != 0) {
                RotateWithMoby((int)m, g_coll_hit_moby, (char *)&m->pos, &m->rot, (char *)&m->pos, &m->rot);
            }
            if (m->alpha == 0) {
                DeleteMoby(m);
            }
            break;
        case DOOM_BALL_STATE_5:
        default:
            m->state = DOOM_BALL_STARTS;
            break;
    }
}

/* ---- Chickens of the Morph-o-Ray ---- */

/* Makes the Suck Cannon record of a chicken ready for a new one. */
void reset_morphoray_chicken_slot_defaults(SuckRecord *record) {
    if (record != 0) {
        *(int *)&record->fall_anim_speed = 0;
        record->growth = 0.05f;
        record->radius = 0.863f;
        record->end_collision_disable = 4;
        record->shot_collision_disable = 3;
        record->fall_radius = 0.625f;
        record->fire_sound = -1;
        record->hit_sound = -1;
        record->unk_A0 = -1;
        record->unk_A4 = -1;
        record->unk_A8 = -1;
        record->unk_AC = -1;
    }
}

/* Moby.state of a chicken. */
enum ChickenState {
    CHICKEN_STARTS = 0,
    CHICKEN_STANDS = 1,
    CHICKEN_TURNS = 2, /* away from the hero */
    CHICKEN_WALKS = 3,
    CHICKEN_RUNS = 4,
    CHICKEN_CARRIED = 5, /* the Suck Cannon has it */
    CHICKEN_GONE = 6 /* only feathers are left */
};

/* Morph-o-Ray chicken: what the Morph-o-Ray makes of an enemy */
typedef struct ChickenVars {
    MobyBlocks blocks; /* 0x00 */
    u8 head_scale[68]; /* 0x20 makes the head big, for the cheat */
    s16 sound_timer; /* 0x64 */
    s16 wait_timer; /* 0x66 before it moves again */
    f32 turn_speed; /* 0x68 */
    f32 fall_speed; /* 0x6C per frame */
    s32 life; /* 0x70 frames that are left to it, -1 no end */
    s32 gold; /* 0x74 made by the gold Morph-o-Ray */
    f32 health; /* 0x78 it bursts below 1 */
    s32 hurt_timer; /* 0x7C it takes no other hit until this is 0 */
} ChickenVars;

#define MAX_CHICKENS 20

extern void spawn_flash_particle_v(void *, float, int, int, int, int, float) __asm__("func_L00_0026AA10");

extern Moby *morphoray_chicken_slots[];
extern SuckRecord morphoray_chicken_suck_records[];
extern Knockback morphoray_chicken_knockbacks[];
extern int morphoray_chicken_next_slot SDATA(morphoray_chicken_next_slot);
extern u8 morphoray_chicken_suck_anims;

/* Turns an enemy into a chicken, in the colour of the same light, with its back to the hero. The gold one is bigger and
   takes more hits; the Suck Cannon can take the normal one. There is room for 20: the oldest one before that has to
   go. */
char *spawn_morphoray_chicken(Moby *enemy) {
    float normal[4] __attribute__((aligned(16)));
    float turned[4] __attribute__((aligned(16)));
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_MORPHORAY_CHICKEN);
    ChickenVars *vars;
    unsigned char *color;
    MobyTargetInfo *info;
    Vec4f *pos;
    Hero *hero;
    unsigned char *gold;
    Moby *old;
    int *hit;
    SuckRecord *record2;
    Knockback *knockback2;
    SuckRecord *record;
    Knockback *knockback;
    float ground;
    float zero;
    int is_gold;
    if (m != 0) {
        m->update_dist = 127;
        m->draw_dist = 127;
        m->visible = 1;
        vars = (ChickenVars *)m->pvars;
        if ((enemy->flags & MOBY_HAS_BLOCKS) && (color = ((MobyBlocks *)enemy->pvars)->color) != 0) {
            set_moby_color(m, color[4], color[5], color[6]);
        } else {
            *(long *)&m->light = *(long *)&enemy->light;
        }
        m->anim_speed = random_float_between(0.85f, 1.15f);
        pos = &m->pos;
        qcopy(pos, &enemy->pos);
        clear_vector(&m->rot);
        hero = &g_hero;
        m->rot.z = fast_atan2(m->pos.x - hero->motion.pos.f[0], m->pos.y - hero->motion.pos.f[1]);
        ground = probe_ground_height(pos, 0, 0.5f);
        if (m->pos.z <= ground) {
            /* It stands on the ground, and leans with its slope. */
            m->pos.z = ground;
            hit = (int *)&coll_hit_result;
            m->pos.z = *(float *)&hit[10]; /* KEPT: .point.z */
            qcopy(normal, hit + 16); /* KEPT: .normal */
            turned[0] = normal[0] * FastCos(m->rot.z) + normal[1] * FastSin(m->rot.z);
            turned[1] = normal[1] * FastCos(m->rot.z) - normal[0] * FastSin(m->rot.z);
            turned[2] = normal[2];
            m->rot.x = -fast_atan2(square_root(turned[0] * turned[0] + normal[2] * normal[2]), turned[1]);
            m->rot.y = fast_atan2(turned[2], turned[0]);
        }
        m->collision = m->pclass->collision;
        Moby_PlaySound(1, 0, m);
        m->state = CHICKEN_STANDS;
        vars->wait_timer = 0;
        vars->sound_timer = random_int_between(scale_ticks(120), scale_ticks(300));
        gold = VIA_BASE(gold_weapon_purchased);
        vars->health = IntToFloat(gold[ITEM_MORPH_O_RAY]) * 3.0f + 1.0f;
        vars->life = -1;
        vars->gold = gold[ITEM_MORPH_O_RAY];
        m->command = *(unsigned char *)&vars->gold;
        /* The enemy counts as dead. One whose info says 1 is told and goes away itself; any other is deleted
           here. */
        SetDeathBits(enemy, 0, -1);
        info = (MobyTargetInfo *)get_moby_target_info_lvl(enemy);
        if (info != 0 && info->morph == 1) {
            info->morph = 2;
        } else {
            DeleteMoby(enemy);
        }
        zero = 0.0f;
        spawn_flash_particle_v(&m->pos, 1000000.0f, 127, 127, 127, scale_ticks(15), zero);
        FastMemSet(vars, 0, 32);
        /* The place in the list of 20. Whoever is still in it has to go as soon as nobody sees it. */
        old = morphoray_chicken_slots[morphoray_chicken_next_slot];
        if (old != 0 && old->oclass == MOBY_CLASS_MORPHORAY_CHICKEN && old->state != MOBY_FREE &&
            old->state != MOBY_DELETED) {
            if (old->state == CHICKEN_CARRIED) {
                /* Its record is still in use: the new chicken bursts at once. */
                vars->health = zero;
                m->flags &= ~MOBY_HAS_BLOCKS;
            } else if (vars->gold == 0) {
                record = &morphoray_chicken_suck_records[morphoray_chicken_next_slot];
                knockback = &morphoray_chicken_knockbacks[morphoray_chicken_next_slot];
                vars->blocks.suck_record = record;
                vars->blocks.knockback = knockback;
                m->flags |= MOBY_IS_TARGET | MOBY_HAS_BLOCKS;
                ((SuckRecord *)vars->blocks.suck_record)->anims = &morphoray_chicken_suck_anims;
            }
            ((ChickenVars *)morphoray_chicken_slots[morphoray_chicken_next_slot]->pvars)->life = 1;
        } else if (vars->gold == 0) {
            record2 = &morphoray_chicken_suck_records[morphoray_chicken_next_slot];
            knockback2 = &morphoray_chicken_knockbacks[morphoray_chicken_next_slot];
            vars->blocks.suck_record = record2;
            vars->blocks.knockback = knockback2;
            m->flags |= MOBY_IS_TARGET | MOBY_HAS_BLOCKS;
            ((SuckRecord *)vars->blocks.suck_record)->anims = &morphoray_chicken_suck_anims;
        }
        reset_morphoray_chicken_slot_defaults(vars->blocks.suck_record);
        morphoray_chicken_slots[morphoray_chicken_next_slot] = m;
        morphoray_chicken_next_slot = morphoray_chicken_next_slot + 1;
        is_gold = vars->gold;
        morphoray_chicken_next_slot = morphoray_chicken_next_slot % MAX_CHICKENS;
        if (is_gold != 0) {
            m->flags &= ~MOBY_HAS_BLOCKS;
        }
        moby_build_matrix(m);
    }
    return (char *)m;
}
LINKER_REMNANT("asm/overlays", func_L00_002CABB8);

/* KEPT: the next two take their floats in another order than the headers say. */
extern void apply_big_head_cheat(void *, int, void *, float);
extern int coll_sphere_mobys_v(void *, float, int, void *, void *) __asm__("func_L00_001F2BE8");

extern int chicken_head_joint SDATA(chicken_head_joint);
extern float morphoray_chicken_feather_pitch_spread_degrees SDATA(morphoray_chicken_feather_pitch_spread_degrees);
extern float morphoray_chicken_feather_speed_min SDATA(morphoray_chicken_feather_speed_min);
extern float morphoray_chicken_feather_speed_max SDATA(morphoray_chicken_feather_speed_max);
extern float morphoray_chicken_feather_lift SDATA(morphoray_chicken_feather_lift);
extern float morphoray_chicken_feather_radius_min SDATA(morphoray_chicken_feather_radius_min);
extern float morphoray_chicken_feather_radius_max SDATA(morphoray_chicken_feather_radius_max);
extern float coll_hit_result_floats[] __asm__("D_L00_00173F40"); /* KEPT: coll_hit_result, for the slope */

/* Animations (Moby.seq). */
#define CHICKEN_ANIM_RUNS 2
#define CHICKEN_ANIM_WALKS 3

/* Morph-o-Ray chicken: one frame. It stands and clucks. When the hero comes near it turns away, walks, and from close
   by runs; it stops at walls and edges. Hits take its health; below 1, or in water, it bursts into feathers, and the
   gold one explodes. When the console is busy the ones that nobody sees go first. The Suck Cannon can take it and fire
   it. */
void morphoray_chicken_update(Moby *m) {
    Vec4A pos;
    Vec4A step;
    Vec4A velocity;
    Vec4A way;
    ChickenVars *vars;
    Hero *hero;
    float anim_speed;
    float away;
    float size;
    float max_step;
    float radius;
    float angle;
    int can_go; /* what the test of the next step gave: not 0 when it is free */
    int i;
    int j;
    int count;
    HitMessage *message;

    can_go = 0;
    hero = &g_hero;
    vars = (ChickenVars *)m->pvars;
    anim_speed = m->anim_speed;
    away = fast_atan2(m->pos.x - hero->motion.pos.f[0], m->pos.y - hero->motion.pos.f[1]);
    if (m->state == CHICKEN_STARTS) {
        m->state = CHICKEN_STANDS;
        vars->wait_timer = 0;
        vars->life = -1;
        vars->sound_timer = random_int_between(scale_ticks(120), scale_ticks(300));
        vars->health = 1.0f;
    }
    if (m->state == CHICKEN_GONE) {
        return;
    }
    /* With the cheat for big heads: 7.7 times as big, 5 times on the gold one. */
    if (GOLD_MORPH_O_RAY != 0) {
        apply_big_head_cheat(m, chicken_head_joint, vars->head_scale, 5.0f);
    } else {
        apply_big_head_cheat(m, chicken_head_joint, vars->head_scale, 7.7f);
    }
    qcopy(&pos, &m->pos);
    /* One that has to go waits until nobody sees it. */
    if (vars->life >= 0 && fast_dec_timer(&vars->life) != 0 && m->visible == 0) {
        DeleteMoby(m);
        return;
    }
    if (vars->life >= 0) {
        /* The console is busy: one that nobody sees goes by chance, and with a load above 1 also one on the screen,
           which bursts. */
        if ((0.9f < level_draw_frame_load || 0.9f < cpu_frame_load) && m->visible == 0 && vars->life != -1) {
            if (random_integer_below(199) == 0) {
                DeleteMoby(m);
                return;
            }
            vars->life = random_int_between(20, 30);
        }
        if (1.0f < level_draw_frame_load || 1.0f < cpu_frame_load) {
            if (m->visible != 0) {
                if (random_integer_below(99) == 0) {
                    vars->health = 0.0f;
                } else {
                    vars->life = random_int_between(20, 30);
                }
            } else if (random_integer_below(24) == 0) {
                DeleteMoby(m);
                return;
            }
        }
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1) /* there only the ones that already have an end can go */
    } else if (1.0f < level_draw_frame_load || 1.0f < cpu_frame_load) {
        if (m->visible == 0 && random_integer_below(9) == 0) {
            vars->life = 0;
        } else {
            vars->life = random_int_between(30, 50);
        }
#endif
    }
    if (vars->gold > 0) {
        /* The gold one grows to four times the size. */
        m->scale += ((IntToFloat(vars->gold) * 3.0f + 1.0f) * m->pclass->scale - m->scale) * 0.1f;
    }
    size = m->scale / m->pclass->scale;
    /* A hit, and then none for 25 ticks. */
    if (fast_dec_timer(&vars->hurt_timer) != 0) {
        message = (HitMessage *)MobyGetHitMessage(m, -1, 0);
        if (message != 0) {
            Moby_PlaySound(1, 0, m);
            vars->health -= message->damage;
            vars->hurt_timer = scale_ticks(25);
        }
    }
    m->hit_slot = MOBY_NO_HIT;
    if (vars->health < 1.0f) {
        /* It is over: a cloud, or a blast of 3 around it that does 1 damage with the gold weapon. */
        if (vars->gold == 0) {
            for (i = 0; i < truncate_float_to_s32(size) * 20; i++) {
                radius = random_float_between(0.0f, 0.37f) * size;
                angle = random_angle_radians();
                BuildSphericalOffset(&way, radius, angle, random_angle_radians());
                way.z += random_float_between(0.25f, 0.5f) * size;
                FastVecAdd(&way, &way, &pos);
                radius = random_float_between(g_frame_time * 0.1f, g_frame_time) * size;
                angle = random_angle_radians();
                BuildSphericalOffset(&velocity, radius, angle, random_angle_radians());
                spawn_growing_particle(&way, &velocity, 0x3F7F7F7F, 0x2F2F2F, size * 150000.0f,
                                       random_int_between(scale_ticks(30), scale_ticks(57)));
            }
        } else {
            *(VecQuad *)&way = 0;
            way.x = frame_scale * 0.5f;
            way.z = frame_scale * 0.7f;
            way.y = frame_scale * 0.5f;
            *(VecQuad *)&velocity = *(VecQuad *)&way;
            spawn_explosion(m, &velocity, 0, 0.0f, 2.0f, 0, 0, 0, 4.0f, 3.0f, 9.0f, 1.0f, -1, 12.0f, 1, 1, -1,
                            (unsigned char)vars->gold);
            count = coll_sphere_mobys_v(&m->pos, 3.0f, COLL_BOTH_SIDES, m, 0);
            *(VecQuad *)&way = *(VecQuad *)&m->pos;
            SendRadialMessageToMobys(m, &way, coll_sphere_moby_hits, count, 0, HIT_FROM_HERO, HIT_KIND_BOMB, 1, 1.0f,
                                     1.0f, 1.0f);
        }
        /* And feathers, fewer when the console is busy. */
        count = random_int_between(5, 8);
        if (0.85f < cpu_frame_load || 0.85f < level_draw_frame_load) {
            if (1.0f < cpu_frame_load || 1.0f < level_draw_frame_load) {
                count = 1;
            } else {
                count /= 2;
            }
        }
        for (j = 0; j < count; j++) {
            radius =
                random_float_between(morphoray_chicken_feather_radius_min, morphoray_chicken_feather_radius_max) * size;
            angle = random_angle_radians();
            BuildSphericalOffset(&way, radius, angle, random_angle_radians());
            way.z += morphoray_chicken_feather_lift * size;
            FastVecAdd(&way, &way, &pos);
            angle = random_float_between(morphoray_chicken_feather_speed_min * g_frame_time,
                                         morphoray_chicken_feather_speed_max * g_frame_time);
            BuildSphericalOffset(&velocity, angle, random_angle_radians(),
                                 morphoray_chicken_feather_pitch_spread_degrees * DEG_TO_RAD);
            velocity.z = random_float_between(3.5f, 5.5f) * g_frame_time;
            spawn_feather_moby(m, &way, &velocity);
        }
        Moby_PlaySound(1, 0, m);
        if (vars->life >= 0) {
            DeleteMoby(m);
            return;
        }
        m->collision = 0;
        m->flags = (m->flags & ~MOBY_IS_TARGET) | (MOBY_HIDDEN | MOBY_NO_ANIM);
        vars->gold = 0;
        m->state = CHICKEN_GONE;
        m->command = 0;
        return;
    }
    if (FastDecTimer(&vars->sound_timer) != 0) {
        Moby_PlaySound(random_integer_below(100) >= 75, 0, m);
        vars->sound_timer = random_int_between(scale_ticks(120), scale_ticks(300));
    }
    if (vars->life >= 0) {
        /* How high or low a step it may take. */
        max_step = (g_frame_time + g_frame_time) * size;
    } else {
        max_step = 0.333f;
    }
    switch (m->state) {
        case CHICKEN_STARTS:
            break;
        case CHICKEN_STANDS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
            }
            /* The hero is within 5: walk away from them if the next step is free, else wait one to three seconds. */
            if (FastDecTimer(&vars->wait_timer) != 0 && vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 5.0f) {
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                can_go = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, max_step,
                                                                 DEG(15));
                if (can_go != 0 || (FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) < DEG(90) &&
                                    fast_vec_dist(&m->pos, &pos) > size * 0.01f)) {
                    m->state = CHICKEN_WALKS;
                    MobyBlendAnimation(m, CHICKEN_ANIM_WALKS, 0, scale_ticks(10));
                } else {
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                }
            } else if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 5.0f &&
                       DEG(30) < FastDiffRots(away, m->rot.z)) {
                move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, max_step, DEG(15));
                m->state = CHICKEN_TURNS;
                MobyBlendAnimation(m, CHICKEN_ANIM_WALKS, 0, scale_ticks(10));
            } else {
                move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, max_step, DEG(15));
            }
            break;
        case CHICKEN_TURNS:
            MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                           g_frame_time * DEG(45));
            move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, max_step, DEG(15));
            if (FastDecTimer(&vars->wait_timer) != 0 && vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 5.0f) {
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                if (absolute_float(probe_ground_height(&step, 0, 0.5f) - step.z) <=
                    (g_frame_time + g_frame_time) * size) {
                    m->state = CHICKEN_WALKS;
                    MobyBlendAnimation(m, CHICKEN_ANIM_WALKS, 0, scale_ticks(10));
                }
            } else if (FastDiffRots(away, m->rot.z) < DEG(5) ||
                       vec_distance_xy(&m->pos, &g_hero.motion.pos) > size * 6.0f) {
                m->state = CHICKEN_STANDS;
                vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
            }
            break;
        case CHICKEN_WALKS:
            /* The hero is more than 6 away: stand still. Within 3: run. */
            if (vec_distance_xy(&m->pos, &g_hero.motion.pos) > size * 6.0f) {
                m->state = CHICKEN_STANDS;
                vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, max_step, DEG(15));
            } else if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 3.0f) {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * (g_frame_time + g_frame_time);
                step.y = FastSin(m->rot.z) * (g_frame_time + g_frame_time);
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                can_go = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, max_step,
                                                                 DEG(15));
                if (can_go == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                    fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                } else {
                    m->state = CHICKEN_RUNS;
                    MobyBlendAnimation(m, CHICKEN_ANIM_RUNS, 0, scale_ticks(10));
                }
            } else {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                can_go = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, max_step,
                                                                 DEG(15));
                if (can_go == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                    fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                }
            }
            break;
        case CHICKEN_RUNS:
            if (FastDecTimer(&vars->wait_timer) != 0 && vec_distance_xy(&m->pos, &g_hero.motion.pos) > size * 4.0f) {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                can_go = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, max_step,
                                                                 DEG(15));
                if (can_go == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                    fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                } else {
                    m->state = CHICKEN_WALKS;
                    MobyBlendAnimation(m, CHICKEN_ANIM_WALKS, 0, scale_ticks(10));
                }
            } else {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * (g_frame_time + g_frame_time) * size;
                step.y = FastSin(m->rot.z) * (g_frame_time + g_frame_time) * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                can_go = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, max_step,
                                                                 DEG(15));
                if (can_go == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                    fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                }
            }
            break;
        case CHICKEN_CARRIED:
            /* The Suck Cannon moves it; back on the ground it starts anew. It loses feathers. */
            if (CarriedMobyUpdate(m, vars->blocks.knockback) != 0) {
                m->state = CHICKEN_STARTS;
                ((SuckRecord *)vars->blocks.suck_record)->state = SUCK_FREE;
            }
            if (random_integer_below(4) != 0) {
                return;
            }
            {
                Vec4A *way_at;
                Vec4A *velocity_at;
                way_at = &way;
                radius =
                    random_float_between(morphoray_chicken_feather_radius_min, morphoray_chicken_feather_radius_max) *
                    size;
                angle = random_angle_radians();
                BuildSphericalOffset(way_at, radius, angle, random_angle_radians());
                way.z += morphoray_chicken_feather_lift * size;
                FastVecAdd(way_at, way_at, &pos);
                velocity_at = &velocity;
                angle = random_float_between(morphoray_chicken_feather_speed_min * g_frame_time,
                                             morphoray_chicken_feather_speed_max * g_frame_time);
                BuildSphericalOffset(velocity_at, angle, random_angle_radians(),
                                     morphoray_chicken_feather_pitch_spread_degrees * DEG_TO_RAD);
                velocity.z = random_float_between(3.5f, 5.5f) * g_frame_time;
                spawn_feather_moby(m, way_at, velocity_at);
            }
            return;
    }
    if (can_go == 0) {
        float length;
        float longest;
        /* Take the step, no longer than its pace, unless the ground there is higher or lower. */
        FastVecSub(&velocity, &pos, &m->pos);
        length = FastVecLength(&velocity);
        longest = g_frame_time * size;
        if (longest < length) {
            vec_scale_to_length(&velocity, &velocity, longest);
        }
        FastVecAdd(&pos, &m->pos, &velocity);
        if (absolute_float(probe_ground_height_under_water(&pos) - m->pos.z) <= g_frame_time * size) {
            qcopy(&m->pos, &pos);
        }
    } else {
        qcopy(&m->pos, &pos);
    }
    /* It falls until it is on the ground. Water ends it. */
    vars->fall_speed += g_frame_time_sq * 9.8f;
    m->pos.z -= vars->fall_speed;
    {
        float ground = probe_ground_height(&m->pos, 0, 0.5f);
        if (m->pos.z < ground && ground < m->pos.z + size * 0.25f) {
            vars->fall_speed = 0.0f;
            m->pos.z = ground;
        }
    }
    if (CollType() == GROUND_WATER) {
        vars->health = 0.0f;
    }
    if (m->state != CHICKEN_CARRIED) {
        float pitch;
        float roll;
        /* Lean with the slope of the ground, softly. */
        m->pos.z = coll_hit_result_floats[10];
        qcopy(&velocity, &coll_hit_result_floats[16]);
        way.x = velocity.x * FastCos(m->rot.z) + velocity.y * FastSin(m->rot.z);
        way.y = velocity.y * FastCos(m->rot.z) - velocity.x * FastSin(m->rot.z);
        way.z = velocity.z;
        pitch = -fast_atan2(square_root(way.x * way.x + way.z * way.z), way.y);
        roll = fast_atan2(way.z, way.x);
        m->rot.x = FastAddRots(m->rot.x, FastSubRots(pitch, m->rot.x) * (g_frame_time * DEG(360)));
        m->rot.y = FastAddRots(m->rot.y, FastSubRots(roll, m->rot.y) * (g_frame_time * DEG(360)));
    }
    if (m->pos.z < 0.0f) {
        DeleteMoby(m);
    } else {
        m->anim_speed = anim_speed;
    }
}

/* The Suck Cannon pulls at the moby: 0 when it cannot take it, else 1 to 3 as process_moby_suck_cannon_suction says.
   An enemy that it lost stands up again.
   The hooks that store such a class and, on two levels, fire one differ only in what they call, so the project gives
   them one symbol. The arguments go on as they came (retail touches none of a1, a2 and $f12 before its call); the fire
   gets (moby, velocity, target, height). */
int moby_set_state_from_check(Moby *m, void *pos, void *target, float height) {
    int has_it = process_moby_suck_cannon_suction(m, pos, target, height);
    if (has_it == 0) {
        if (m->state == CHICKEN_CARRIED)
            m->state = CHICKEN_STANDS;
    } else {
        m->state = CHICKEN_CARRIED;
    }
    return has_it;
}

/* The Suck Cannon fires the moby. If it cannot, the moby stands up again. */
int launch_suck_cannon_projectile_and_update_moby_state(Moby *m, int velocity, int target, float height) {
    SuckRecord *record = (SuckRecord *)get_moby_suck_cannon_record(m);
    int fired = launch_suck_cannon_projectile(m, velocity, target, height);
    if (fired != 0) {
        m->state = CHICKEN_CARRIED;
    } else if (m->state == CHICKEN_CARRIED) {
        m->state = CHICKEN_STANDS;
    }
    if (record->state == SUCK_ROLLS) {
        Moby_PlaySound(1, 0, m);
    }
    return fired;
}

/* The Suck Cannon lets go of the moby, which still counts as carried until it is on the ground. */
int cancel_suck_cannon_suction_and_set_moby_state_5(Moby *m) {
    int done = cancel_suck_cannon_suction(m);
    m->state = CHICKEN_CARRIED;
    return done;
}

/* The Suck Cannon record of a chicken, 0 none. */
int get_morphoray_chicken_suck_record(Moby *m) {
    if (m != 0) {
        if (m->pvars != 0)
            return (int)((MobyBlocks *)m->pvars)->suck_record;
        return 0;
    }
    return 0;
}

/* ---- Shots of the Blaster ---- */

/* Blaster shot */
typedef struct BlasterShotVars {
    Vec4f target_pos; /* 0x00 all 0: it has no target */
    f32 yaw_velocity; /* 0x10 */
    f32 pitch_velocity; /* 0x14 */
    f32 yaw; /* 0x18 the way it goes without a target */
    f32 pitch; /* 0x1C */
    Moby *owner; /* 0x20 */
    s16 life; /* 0x24 frames left */
    s16 full_life; /* 0x26 */
    s32 bounce_count; /* 0x28 */
    struct PartBase *head; /* 0x2C */
    struct PartBase *trail[16]; /* 0x30 */
} BlasterShotVars;

#define SHOT_TRAIL 16

/* Spawn, with the head counted as the first of the trail. */
#define SHOT_PARTICLES(vars) ((int *)&(vars)->head)

/* The gold Blaster's shots bounce once more than this. */
#define SHOT_BOUNCES 5

#define SHOT_SPARK_COLOR 0x7F2F4F6F

extern unsigned char coll_hit_normal_v[] __asm__("D_L00_00173F80"); /* coll_hit_result.normal */
extern float veldin1_zero_vec[] MACRO_ADDR;
extern float homing_shot_look_up_angles MACRO_ADDR; /* [1]: the shape of the shot looks up by this angle */
extern short homing_shot_attached_particle_size;
extern float homing_shot_trail_initial_size_min SDATA(homing_shot_trail_initial_size_min);
extern float homing_shot_trail_initial_size_max SDATA(homing_shot_trail_initial_size_max);
extern float homing_shot_trail_size_blend_target SDATA(homing_shot_trail_size_blend_target);
extern void end_blaster_shot(Moby *, int);

/* The Blaster fires a shot at `target`, or ahead if that is 0: it starts the way that `pitch` and `yaw` say. If a wall
   is between the weapon and `pos`, it hits that at once; the gold one bounces off there. Returns 0 if nothing flies. */
char *spawn_blaster_shot(Moby *owner, float goal_yaw, float goal_pitch, float yaw, float pitch, void *pos,
                         Moby *target) {
    float start[4];
    float from[4];
    float velocity[4];
    float part[4];
    float way[4];
    Moby *m;
    BlasterShotVars *vars;
    struct PartBase *particle;
    unsigned char *gold;
    int alpha;
    int life;
    int longest;
    int i;
    int k;
    float length;
    float blend;
    float number;
    float share;
    float *pointer;

    pointer = start;
    *(VecQuad *)start = *(VecQuad *)pos;
    m = (Moby *)CreateMoby(MOBY_CLASS_BLASTER_SHOT);
    if (m != 0) {
        vars = (BlasterShotVars *)m->pvars;
        vars->owner = owner;
        m->update_dist = 127;
        m->draw_dist = 127;
        m->visible = 1;
        *(long *)&m->light = *(long *)&owner->light;
        m->rot.x = ((float *)&homing_shot_attached_particle_size)[2];
        m->rot.y = FastAddRots(pitch, (&homing_shot_look_up_angles)[1]);
        m->rot.z = yaw;
        qcopy(&m->pos, pointer);
        /* It flies to where the target is now, not after it. */
        if (target != 0) {
            MobyTargetInfo *info;
            qcopy(&vars->target_pos, &target->pos);
            info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
            if (info != 0) {
                vars->target_pos.z = vars->target_pos.z + info->aim_height;
            } else {
                vars->target_pos.z = vars->target_pos.z + 0.5f;
            }
        } else {
            clear_vector(&vars->target_pos);
        }
        vars->yaw = goal_yaw;
        vars->pitch = goal_pitch;
        vars->yaw_velocity = 0;
        vars->pitch_velocity = 0;
        /* 35 ticks to live, 10 frames more for the gold one. */
        life = scale_ticks(35);
        gold = (unsigned char *)VIA_BASE(gold_weapon_purchased);
        life = life + gold[ITEM_BLASTER] * 10;
        vars->bounce_count = 0;
        vars->life = life;
        vars->full_life = life;
        *(VecQuad *)from = *(VecQuad *)&owner->pos;
        from[2] = pointer[2];
        alpha = coll_line(from, pointer, 0, (int)owner, 0);
        /* A wall between the weapon and the start: five sparks, and the end, or a bounce of the gold one. */
        if (alpha != 0) {
            BuildSphericalOffset(velocity, g_frame_time * 40.0f, m->rot.z, -m->rot.y);
            qcopy(&m->pos, &level_coll_hit_point);
            pointer = part;
            k = 4;
            do {
                *(VecQuad *)way = 0;
                way[0] = random_float_between(-1.0f, 1.0f);
                k--;
                way[1] = random_float_between(-1.0f, 1.0f);
                way[2] = random_float_between(-1.0f, 1.0f);
                *(VecQuad *)part = *(VecQuad *)way;
                reflect_vector(way, velocity, coll_hit_normal_v);
                length = FastVecLength(way);
                vec_scale_to_length(pointer, pointer, length * 0.5f);
                FastVecAdd(way, way, pointer);
                vec_scale_to_length(way, way, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                alpha = scale_ticks(10);
                life = scale_ticks(15);
                longest = random_int_between(alpha, life);
                spawn_fading_particle(&m->pos, (char *)way, SHOT_SPARK_COLOR, longest, 30000.0f);
            } while (k >= 0);
            gold = (unsigned char *)VIA_BASE(gold_weapon_purchased);
            if (gold[ITEM_BLASTER] == 0) {
                end_blaster_shot(m, 0);
                DeleteMoby(m);
                return 0;
            }
            vars->bounce_count = vars->bounce_count + 1;
            if (gold[ITEM_BLASTER] + SHOT_BOUNCES < vars->bounce_count) {
                end_blaster_shot(m, 1);
                DeleteMoby(m);
                return 0;
            }
            reflect_vector(velocity, velocity, coll_hit_normal_v);
            m->rot.z = fast_atan2(velocity[0], velocity[1]);
            length = vector_length_xy(velocity);
            m->rot.y = -fast_atan2(length, velocity[2]);
            return (char *)m;
        } else {
            spawn_glow_on_moby_particle(m, 0x2F4F7F7F, vars->life, -1, *(float *)&homing_shot_attached_particle_size);
            /* The trail gets smaller and paler towards its end. */
            for (i = 0; i < SHOT_TRAIL + 1; i++) {
                particle =
                    (struct PartBase *)spawn_morph_spark_particle((char *)&m->pos, (char *)veldin1_zero_vec, 1, 0.0f);
                if (particle != 0) {
                    particle->size =
                        random_float_between(homing_shot_trail_initial_size_min, homing_shot_trail_initial_size_max);
                    number = IntToFloat(i);
                    share = number / IntToFloat(SHOT_TRAIL);
                    blend = cubic_hermite_scalar(-1.5f, 0.0f, 1.0f, 0.0f, share);
                    particle->size = particle->size + (homing_shot_trail_size_blend_target - particle->size) * blend;
                    alpha = truncate_float_to_s32(blend * -64.0f + 128.0f);
                    particle->color = (alpha << 24) | 0xFFFFFF;
                    SHOT_PARTICLES(vars)[i] = (int)particle;
                } else {
                    SHOT_PARTICLES(vars)[i] = 0;
                }
            }
        }
    }
    return (char *)m;
}

extern Vec4 player_camera_up_axis;
extern Vec4 hero_pos; /* g_hero.motion.pos */
extern Moby *g_hero_item_slot0_moby; /* g_hero.items[0].moby */
extern float homing_shot_look_up_angles_r[2] __asm__("D_L00_00161960") MACRO_ADDR;
extern float homing_shot_trail_jitter SDATA(homing_shot_trail_jitter);
extern float homing_shot_trail_gap SDATA(homing_shot_trail_gap);
extern float homing_shot_trail_gap_factor SDATA(homing_shot_trail_gap_factor);

extern char level_coll_hit_point_v[] __asm__("D_L00_00173F60");
/* Blaster shot: one frame.
   It turns towards the place where its target was when it was fired, 40 a second. Where it hits something it throws
   sparks and ends, but the gold one bounces, up to six times, not off water and other bad ground. Its trail of 16
   particles hangs behind it. */
void blaster_shot_update(Moby *m) {
    Vec4A last_pos;
    Vec4A step;
    HitInfo hit;
    Vec4A part;
    Vec4A way;
    Vec4A velocity;
    BlasterShotVars *vars;
    float yaw;
    float pitch;
    float gap;
    float length;
    int i;
    int j;
    int age;

    vars = (BlasterShotVars *)m->pvars;
    m->rot.y = FastAddRots(m->rot.y, -homing_shot_look_up_angles_r[1]);
    if (FastVecLength(&vars->target_pos) < 0.1f) {
        /* Where to turn: the way that it got, after a bounce straight on, or to its target. */
        if (vars->life < scale_ticks(35) - scale_ticks(1) && vars->bounce_count == 0) {
            yaw = vars->yaw;
            pitch = vars->pitch;
        } else {
            yaw = m->rot.z;
            pitch = m->rot.y;
        }
    } else {
        yaw = fast_atan2(vars->target_pos.x - m->pos.x, vars->target_pos.y - m->pos.y);
        pitch = -fast_atan2(vec_distance_xy(&m->pos, &vars->target_pos), vars->target_pos.z - m->pos.z);
    }
    if (FastVecLength(&vars->target_pos) < 0.1f) {
        /* The turn is slower with a target: 270 degrees a second at most, 360 without. */
        m->rot.z = SpringTurn(&vars->yaw_velocity, m->rot.z, yaw, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
        m->rot.y = SpringTurn(&vars->pitch_velocity, m->rot.y, pitch, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(360));
    } else {
        m->rot.z = SpringTurn(&vars->yaw_velocity, m->rot.z, yaw, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(270));
        m->rot.y = SpringTurn(&vars->pitch_velocity, m->rot.y, pitch, g_frame_time_sq * DEG(360),
                              g_frame_time_sq * DEG(180), g_frame_time * DEG(270));
    }
    BuildSphericalOffset(&step, g_frame_time * 40.0f, m->rot.z, -m->rot.y);
    qcopy(&last_pos, &m->pos);
    FastVecAdd(&m->pos, &m->pos, &step);
    /* Outside of the level, or more than 64 from the camera. */
    if (m->pos.x < 0.0f || m->pos.y < 0.0f || m->pos.z < 0.0f || vec_distance_xy(&m->pos, &level_camera_pos) > 64.0f) {
        end_blaster_shot(m, 0);
        DeleteMoby(m);
        return;
    }
    /* A quarter of a point of damage. It flies through its owner. */
    hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
    hit.damage = 0.25f;
    hit.source = m;
    hit.has_push = 1;
    FastVecSub(&hit, &m->pos, &hero_pos);
    vec_set_length_xy(&hit, &hit, 1.0f);
    hit.push.f[2] = 1.0f;
    hit.kind = HIT_KIND_SHOT;
    hit.strength = 1;
    hit.push.f[3] = HIT_PUSH_MARK;
    hit.source_class = m->oclass;
    if (FastDecTimer(&vars->life) != 0) {
        end_blaster_shot(m, 0);
        DeleteMoby(m);
        return;
    }
    if (coll_line(&last_pos, &m->pos, 0, vars->owner, &hit) != 0) {
        if (CollType() == GROUND_WATER) {
            /* Water does not stop it, but it goes out in 3 ticks. */
            if (vars->life > scale_ticks(3)) {
                vars->life = scale_ticks(3);
            }
        } else {
            qcopy(&m->pos, level_coll_hit_point_v);
            for (i = 0; i < 5; i++) {
                *(long long *)&way = 0;
                way.x = random_float_between(-1.0f, 1.0f);
                way.y = random_float_between(-1.0f, 1.0f);
                way.z = random_float_between(-1.0f, 1.0f);
                part = way;
                reflect_vector(&way, &step, level_coll_hit_point_v + 32);
                vec_scale_to_length(&part, &part, FastVecLength(&way) * 0.5f);
                FastVecAdd(&way, &way, &part);
                vec_scale_to_length(&way, &way, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                spawn_fading_particle(&m->pos, &way, SHOT_SPARK_COLOR,
                                      random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
            }
            if (gold_weapon_purchased[ITEM_BLASTER] == 0) {
                end_blaster_shot(m, 0);
                DeleteMoby(m);
                return;
            }
            vars->bounce_count++;
            switch (CollType()) {
                case GROUND_WATER:
                case GROUND_BURNING:
                case GROUND_QUICKSAND:
                case GROUND_SLIDE:
                case GROUND_ICE:
                case GROUND_DEADLY:
                case GROUND_ICE_WATER:
                    vars->bounce_count = 1000; /* it ends here */
                    break;
            }
            if (gold_weapon_purchased[ITEM_BLASTER] + SHOT_BOUNCES < vars->bounce_count) {
                end_blaster_shot(m, 1);
                DeleteMoby(m);
                return;
            }
            /* The bounce, from just off the wall. The weapon makes the sound. */
            reflect_vector(&part, &step, level_coll_hit_point_v + 32);
            m->rot.z = fast_atan2(part.x, part.y);
            m->rot.y = -fast_atan2(vector_length_xy(&part), part.z);
            vars->yaw_velocity = 0.0f;
            vars->pitch_velocity = 0.0f;
            vec_scale_to_length(&way, level_coll_hit_point_v + 32, 0.05f);
            FastVecAdd(&m->pos, level_coll_hit_point_v, &way);
            if (g_hero_item_slot0_moby != 0 && g_hero_item_slot0_moby->oclass == MOBY_CLASS_BLASTER &&
                g_hero_item_slot0_moby->state != MOBY_FREE && g_hero_item_slot0_moby->state != MOBY_DELETED) {
                Moby_PlaySound(4, 0, g_hero_item_slot0_moby);
            }
        }
    }
    m->rot.y = FastAddRots(m->rot.y, homing_shot_look_up_angles_r[1]);
    /* The trail: each particle a step behind the one before, with a little jitter. It gets to its length in 13 ticks.
       */
    age = vars->full_life - vars->life;
    if (age < scale_ticks(13)) {
        gap = IntToFloat(age);
        gap = gap / IntToFloat(scale_ticks(13));
        gap = gap * homing_shot_trail_gap;
    } else {
        gap = homing_shot_trail_gap;
    }
    FastVecSub(&step, &last_pos, &m->pos);
    vec_scale_to_length(&step, &step, gap);
    qcopy(&part, &m->pos);
    if (vars->head != 0) {
        qcopy(&vars->head->pos, &part);
    }
    for (j = 0; j < SHOT_TRAIL; j++) {
        struct PartBase *particle = vars->trail[j];
        if (particle != 0) {
            FastVecAdd(&particle->pos, &part, &step);
            qcopy(&part, &particle->pos);
            particle->pos.f[0] = particle->pos.f[0] + randf_sym(0.0f, homing_shot_trail_jitter);
            particle->pos.f[1] = particle->pos.f[1] + randf_sym(0.0f, homing_shot_trail_jitter);
            particle->pos.f[2] = particle->pos.f[2] + randf_sym(0.0f, homing_shot_trail_jitter);
            FastVecScale(&step, &step, homing_shot_trail_gap_factor);
        }
    }
    /* One frame in five it throws a spark to the side. */
    if (random_integer_below(5) != 0) {
        return;
    }
    FastVecCross(&way, &step, &player_camera_up_axis);
    rotate_vector_around_axis(&way, &way, &step, randf_sym(0.0f, DEG(180)));
    length = FastVecLength(&way);
    if (length == 0.0f) {
        return;
    }
    FastVecScale(&velocity, &way, random_float_between(g_frame_time * 0.5f, g_frame_time + g_frame_time) / length);
    spawn_fading_particle(&m->pos, &velocity, SHOT_SPARK_COLOR, random_int_between(scale_ticks(10), scale_ticks(15)),
                          30000.0f);
}

extern u8 *spawn_drifting_glow_particle_v(void *, s32, f32, f32, void *, u32, f32, f32) __asm__("func_L00_0026DEA0");

/* The end of a Blaster shot: its trail goes, and there are three puffs of smoke, with five sparks if asked. */
void end_blaster_shot(Moby *m, s32 with_sparks) {
    s32 i;
    s32 j;
    struct PartBase **particle;
    Vec4f *pos;
    Vec4 vectors[2];
    s32 life;
    s32 color;
    s32 way;
    struct PartBase *smoke;
    s32 blend;

    particle = &((BlasterShotVars *)m->pvars)->head;
    for (i = SHOT_TRAIL; i >= 0; i--) {
        if (*particle != 0)
            KillPart(*particle);
        *particle++ = 0;
    }
    pos = &m->pos;

    if (with_sparks != 0) {
        Vec4 *vector = &vectors[1];
        for (j = 4; j >= 0; j--) {
            vectors[1].q = 0;
            vectors[1].f[0] = random_float_between(-1.0f, 1.0f);
            vectors[1].f[1] = random_float_between(-1.0f, 1.0f);
            vectors[1].f[2] = random_float_between(-1.0f, 1.0f);
            vectors[0].q = vectors[1].q;
            vec_scale_to_length(vector, &vectors[0], random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
            life = random_int_between(scale_ticks(10), scale_ticks(15));
            spawn_fading_particle(pos, vector, SHOT_SPARK_COLOR, life, 35000.0f);
        }
    }

    {
        s32 j;
        for (j = 2; j >= 0; j--) {
            color = ((u32)random_int_between(32, 128) << 24) | 0x606060;
            way = random_integer_below(2) ? -1 : 1;
            vectors[0].q = 0;
            vectors[0].f[2] = 1.0f;
            vectors[0].f[3] = 1.0f;
            vectors[0].f[2] = random_float_between(0.01f, 0.025f) * frame_scale;
            smoke = (struct PartBase *)spawn_drifting_glow_particle_v(pos, way, 0.2f, 1.0f, &vectors[0], color, 1.02f,
                                                                      140000.0f);
            if (smoke != 0) {
                smoke->timer = scale_ticks(random_int_between(50, 80));
                i = (s32)smoke->data;
                *(s32 *)(i + 4) = 2;
                ((u8 *)i)[10] = color >> 24;
                ((u8 *)i)[11] = smoke->timer;
                blend = random_integer_below(2);
                if (blend) {
                    blend = PART_BLENDS;
                    smoke->blend = blend;
                }
            }
        }
    }
}

/* ---- Feathers ---- */

extern int feather_base_lifetime_gp SDATA(feather_base_lifetime_gp);
extern float feather_scale_multiplier_gp SDATA(feather_scale_multiplier_gp);

/* Feather of a chicken */
typedef struct FeatherVars {
    Vec4 velocity; /* 0x00 per frame */
    f32 unk_10; /* 0x10 any angle; nothing reads it */
    f32 unk_14; /* 0x14 the same */
    u8 pad_18[4];
    s32 life; /* 0x1C frames left */
    f32 fall_speed; /* 0x20 it does not fall faster */
    s32 rock_way; /* 0x24 1 or -1 */
    f32 turn_speed; /* 0x28 */
    f32 rock_speed; /* 0x2C */
} FeatherVars;

/* Makes a feather near `pos`. With the gold Morph-o-Ray they are twice as big.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002c8440.c, FUN_L00_002cbf68. */
char *spawn_feather_moby(void *unused, void *pos, float *velocity) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_FEATHER);
    if (m) {
        FeatherVars *vars;
        int shortest, longest;
        float scale;
        m->update_dist = 64;
        m->flags |= MOBY_IS_TARGET;
        m->draw_dist = 32;
        m->visible = 1;
        vars = (FeatherVars *)m->pvars;
        m->state = 0;
        m->command = 0;
        qcopy(&m->pos, pos);
        m->pos.z += random_float_between(0.2f, 0.7f);
        m->pos.x += velocity[0] * 3.0f;
        m->pos.y += velocity[1] * 3.0f;
        qcopy(&vars->velocity, velocity);
        m->rot.y = randf_sym(DEG(10), DEG(30));
        m->rot.x = random_float_between(DEG(10), DEG(45));
        {
            float rock_speed = random_float_between(200.0f, 370.0f) * DEG_TO_RAD * g_frame_time;
            vars->rock_way = -1;
            vars->rock_speed = rock_speed;
        }
        if (rand() & 1) {
            vars->rock_way = 1;
            m->rot.y = -m->rot.y;
        }
        m->rot.z = random_angle_radians();
        vars->turn_speed = -(random_float_between(200.0f, 550.0f) * DEG_TO_RAD * g_frame_time);
        vars->unk_10 = random_angle_radians();
        {
            float angle = random_angle_radians();
            float life = (float)feather_base_lifetime_gp;
            vars->unk_14 = angle;
            shortest = truncate_float_to_s32(life * 0.7f);
        }
        longest = truncate_float_to_s32((float)feather_base_lifetime_gp * 1.2f);
        vars->life = scale_ticks(random_int_between(shortest, longest));
        scale = feather_scale_multiplier_gp;
        m->scale = m->scale * scale;
        if (GOLD_MORPH_O_RAY) {
            m->scale += m->scale;
        }
        vars->fall_speed = random_float_between(-1.2f, -0.4f) * g_frame_time;
        moby_build_matrix(m);
        copy_hero_light(m);
    }
    return (char *)m;
}

extern float feather_side_speed_kept SDATA(feather_side_speed_kept);

/* Feather: one frame. It sinks, turns and rocks from side to side up to 45 degrees; in its last half second it
   fades. */
void feather_update(Moby *m) {
    FeatherVars *vars = (FeatherVars *)m->pvars;
    float fall;
    float keep;
    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    keep = feather_side_speed_kept;
    fall = vars->velocity.f[2] - g_frame_time_sq * 15.0f;
    vars->velocity.f[0] *= keep;
    vars->velocity.f[1] *= keep;
    vars->velocity.f[2] = fall;
    if (fall < vars->fall_speed)
        vars->velocity.f[2] = vars->fall_speed;
    m->rot.z = FastAddRots(m->rot.z, vars->turn_speed);
    m->rot.x = FastAddRots(m->rot.x, vars->rock_speed * (float)vars->rock_way);
    if (absolute_float(m->rot.x) > DEG(45)) {
        vars->rock_way = -vars->rock_way;
    }
    if (fast_dec_timer(&vars->life) || m->visible == 0) {
        DeleteMoby(m);
        return;
    }
    if (vars->life < scale_ticks(30)) {
        if (fast_dec_byte_timer(&m->alpha)) {
            DeleteMoby(m);
        }
    }
}

/* ---- RYNO ---- */

#define RYNO_SHOTS 7

/* The best target within `distance` of `pos`, and within the two angles from `rot`: the nearer it is to the middle, the
   better. It must be a living enemy that can be seen from there. Leaves out the 7 mobys of `skip`; without that list
   only what is on the screen counts. 0 if there is none. */
char *select_ryno_target(float *pos, float *rot, int *skip, float max_yaw, float max_pitch, float max_distance) {
    char *best = 0;
    float best_score = 1e9f;
#if defined(VERSION_US) || defined(VERSION_PAL_V1) /* there it walks the list of the mobys, not the table */
    Moby *m = updated_mobys;
#else
    int i = 0;
    Moby *m = active_mobies[0];
#endif
    while (m != 0) {
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
        int next = i + 1;
#endif
        if (m->draw_dist != 0) {
            if (skip != 0) {
                int found = 0;
                int k;
                for (k = 0; k < RYNO_SHOTS; k++) {
                    if (skip[k] == (int)m) {
                        found = 1;
                        break;
                    }
                }
                if (found)
                    goto next;
            } else if (m->visible == 0) {
                goto next;
            }
            {
                MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(m);
                if (info != 0 && !(info->health < 0.0f) && (m->flags & MOBY_IS_TARGET) && m != 0 && m->pclass != 0 &&
                    m->pclass->type == MOBY_TYPE_CREATURE) {
                    float score;
                    Vec4f *target_pos = &m->pos;
                    float distance = vec_distance_xy(pos, target_pos);
                    if (distance < max_distance) {
                        float aim[4];
                        float yaw, pitch, pitch_sq;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                        Moby *hit;
                        MobyClass *hit_class;
#endif
                        qcopy(aim, target_pos);
                        aim[2] = aim[2] + (info->aim_height + 0.1f);
                        yaw = fast_atan2(aim[0] - pos[0], aim[1] - pos[1]);
                        yaw = FastDiffRots(rot[2], yaw);
                        score = yaw * yaw;
                        if (score < max_yaw * max_yaw) {
                            pitch = fast_atan2(distance, aim[2] - pos[2]);
                            pitch = FastDiffRots(rot[1], pitch);
                            pitch_sq = pitch * pitch;
                            if (pitch_sq < max_pitch * max_pitch) {
                                /* The score: both angles and the distance; within 5 only the distance, so close ones
                                   win. */
                                if (distance > 5.0f) {
                                    score = score * pitch_sq * distance;
                                    score = score + distance;
                                } else
                                    score = distance / 5.0f;
                                if (score < best_score) {
#if defined(VERSION_US) || defined(VERSION_PAL_V1) /* there whatever is in the way counts, creatures too */
                                    if (coll_line(pos, aim, COLL_NO_SHAPES, (int)m, 0) == 0) {
                                        best_score = score;
                                        best = (char *)m;
                                    }
#else
                                    /* A creature in the way does not matter, nor does a moby of type 15 (not known what
                                       these are). */
                                    if (coll_line(pos, aim, COLL_NO_SHAPES, (int)m, 0) != 0) {
                                        hit = HIT_MOBY;
                                        if (hit == 0)
                                            goto next;
                                        if ((hit_class = hit->pclass) != 0 && hit_class->type == MOBY_TYPE_CREATURE)
                                            goto accept;
                                        if ((hit_class = hit->pclass) == 0 || hit_class->type != 15)
                                            goto next;
                                    }
                                accept:
                                    best_score = score;
                                    best = (char *)m;
#endif
                                }
                            }
                        }
                    }
                }
            }
        }
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
    next:
        m = m->next;
#else
    next: {
        Moby **list = active_mobies;
        i = next;
        m = list[i];
    }
#endif
    }
    return best;
}

/* Moby.state of the RYNO. */
enum RynoState {
    RYNO_STARTS = 0,
    RYNO_COMES_OUT = 1,
    RYNO_READY = 2,
    RYNO_AIMS = 3, /* as READY, with the sight on the screen; nothing here starts it */
    RYNO_FIRES = 4,
    RYNO_WAITS = 5,
    RYNO_STATE_6 = 6, /* this one and the next two do nothing; nothing sets them */
    RYNO_STATE_7 = 7,
    RYNO_STATE_8 = 8
};

/* RYNO */
typedef struct RynoVars {
    Moby *target; /* 0x00 */
    u8 shots; /* 0x04 fired so far */
    u8 barrel; /* 0x05 the point of the model where the next one comes out */
    s16 shot_timer; /* 0x06 */
    s32 target_timer; /* 0x08 it looks for another target after this */
    f32 aim_height; /* 0x0C */
    s16 ready_timer; /* 0x10 after a salvo: no mark on the target until this is 0 */
    s16 hit_count; /* 0x12 how many are in `done` */
    f32 rockets_needed; /* 0x14 for this target: its health */
    Moby *done[RYNO_SHOTS]; /* 0x18 targets that got enough rockets */
} RynoVars;

/* KEPT: item_usage up to these rows, as structs; with an index the code is different. */
typedef struct UsageToRyno {
    MoveUsage before[ITEM_RYNO];
    u16 count;
    u16 last_time;
    u32 level_mask;
} UsageToRyno;
typedef struct UsageToDrones {
    MoveUsage before[ITEM_DRONE_DEVICE];
    u16 count;
    u16 last_time;
    u32 level_mask;
} UsageToDrones;
extern UsageToDrones item_usage;
extern char help_stats_base[];

/* Counts one use of the RYNO. */
#define COUNT_RYNO_USE                                                                         \
    {                                                                                          \
        int unit;                                                                              \
        UsageToRyno *usage = (UsageToRyno *)VIA_BASE(item_usage);                              \
        if (usage->count <= 65534)                                                             \
            usage->count++;                                                                    \
        unit = 600;                                                                            \
        if (scale_ticks(gameplay_event_frame_count) / unit > usage->last_time)                 \
            usage->last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;      \
        usage->level_mask = usage->level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE; \
    }

/* Begins a salvo. */
#define START_RYNO_SALVO                              \
    g_hero.items[0].switch_lock = HERO_SWITCH_LOCKED; \
    m->state = RYNO_FIRES;                            \
    vars->shot_timer = 0;                             \
    vars->barrel = 0;                                 \
    vars->shots = 0;                                  \
    start_equipped_item_animation();                  \
    {                                                 \
        int k;                                        \
        for (k = RYNO_SHOTS - 1; k >= 0; k--)         \
            vars->done[k] = 0;                        \
    }                                                 \
    vars->hit_count = 0;

extern unsigned char *spawn_ryno_rocket(Moby *, Vec4 *, Moby *, float, float, float);
extern Vec4 level_camera_rot; /* gCameraLvl.rot */

/* RYNO: one frame.
   It marks the best target in front of the camera. One press of the button fires seven rockets, one every 9 ticks. Each
   target gets as many as it has health; then it looks for another one all round, and if there is none it picks one of
   the old ones by chance. After the salvo it needs a second. */
void ryno_update(Moby *m) {
    float camera[3][4] __attribute__((aligned(16)));
    float view[4][4] __attribute__((aligned(16)));
    Vec4 aim;
    Vec4 way;
    Vec4 motion;
    RynoVars *vars = (RynoVars *)m->pvars;
    Moby *found;
    MobyTargetInfo *info;
    float yaw, pitch;
    int i;

    copy_matrix3x4(camera, &gCameraLvl);
    matrix_from_basis_rows(view, camera);
    /* It shows a target, one at a time, and chooses again after 20 ticks. 97 degrees to each side, 80 far. */
    if ((unsigned int)(m->state - RYNO_READY) <= RYNO_AIMS - RYNO_READY) {
        if (fast_dec_timer(&vars->target_timer) || vars->target == 0 || vars->target->state == MOBY_FREE ||
            vars->target->state == MOBY_DELETED) {
            vars->target = 0;
            vars->aim_height = 0;
        }
        qcopy(aim.f, level_camera_rot.f);
        aim.f[1] = -aim.f[1];
        moby_point_position(m, vars->barrel, way.f);
        found = select_ryno_target(way.f, aim.f, 0, 1.6981583f, 1.6981583f, 80.0f);
        if ((found != 0 && vars->target == 0) || vars->target == 0 || vars->target->state == MOBY_FREE ||
            vars->target->state == MOBY_DELETED || vars->target->visible == 0) {
            vars->aim_height = 0;
            vars->target = found;
            vars->target_timer = scale_ticks(20);
            vars->rockets_needed = 1.0f;
            info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target);
            if (info != 0) {
                vars->aim_height = info->aim_height;
                vars->rockets_needed = info->health;
            }
        }
        if (vars->target != 0 && FastDecTimer(&vars->ready_timer) && get_ammo(-1)) {
            if (IS_GONE(vars->target)) {
                vars->target = 0;
                vars->aim_height = 0;
            } else {
                /* The green mark on it, smaller far away. */
                float far = fast_vec_dist(&level_camera_pos, &vars->target->pos) / 150.0f;
                qcopy(aim.f, &vars->target->pos);
                far = far * 0.65f;
                aim.f[2] = aim.f[2] + vars->aim_height;
                queue_sprite(m, 0xFF0FFF0F, absolute_float(0.9f - far), 0.0f, aim.f, 35, -1, 90.0f, 4);
            }
        }
    }
    switch (m->state) {
        case RYNO_STARTS:
            vars->target = 0;
            hero_globals_base[7881] = 0; /* KEPT: g_hero.items[0].switch_lock */
            m->state = RYNO_COMES_OUT;
            vars->ready_timer = 0;
            break;
        case RYNO_COMES_OUT:
            if (m->anim_flags & MOBY_ANIM_LOOPED)
                m->state = RYNO_READY;
            break;
        case RYNO_READY:
            /* First person: its state for weapons, until L1 and L2 are let go. */
            if (g_hero.state.current == HERO_STATE_LOOK)
                HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
            if ((g_controller_state.pressed & g_hero.items[0].button_mask) == 0)
                return;
            if (g_hero.item_use_locked != 0)
                return;
            if (use_ammo(-1, 1) == 0)
                return;
            COUNT_RYNO_USE
            START_RYNO_SALVO
            break;
        case RYNO_AIMS:
            queue_sprite(m, 0xFF0F0FFF, 1.0f, 0.0f, 0, 35, -1, 90.0f, 4);
            if ((g_controller_state.held & (PAD_L2 | PAD_L1)) == 0) {
                m->state = RYNO_READY;
                return;
            }
            if ((g_controller_state.pressed & g_hero.items[0].button_mask) == 0)
                return;
            if (g_hero.item_use_locked != 0)
                return;
            if (use_ammo(-1, 1) == 0)
                return;
            COUNT_RYNO_USE
            START_RYNO_SALVO
            break;
        case RYNO_FIRES:
            if (FastDecTimer(&vars->shot_timer) == 0)
                return;
            vars->shot_timer = scale_ticks(9);
            vars->barrel++;
            vars->barrel = vars->barrel % 9;
            vars->shots++;
            /* The way of the rocket: along the camera or the hero, with their speed. */
            way.q = 0;
            if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
                way.f[2] = 1.0f;
                transform_vector(way.f, way.f, view);
            } else {
                way.f[0] = 1.0f;
                transform_vector_by_basis(way.f, way.f, g_hero.basis[0].f);
            }
            FastVecAdd(motion.f, &g_hero.motion.displacement, &g_hero.motion.platform_carry);
            FastVecScale(motion.f, motion.f, 3.0f);
            FastVecAdd(way.f, way.f, motion.f);
            if (g_hero.items[6].locked_on != 0) {
                yaw = g_hero.items[6].lock_yaw;
            } else {
                yaw = fast_atan2(way.f[0], way.f[1]);
            }
            pitch = -fast_atan2(vector_length_xy(way.f), way.f[2]);
            moby_point_position(m, vars->barrel, aim.f);
            start_equipped_item_animation();
            spawn_ryno_rocket(m, aim.f, vars->target, vars->aim_height, yaw, pitch);
            /* The seventh: wait a second. */
            if (vars->shots >= RYNO_SHOTS) {
                g_hero.items[0].switch_lock = HERO_SWITCH_FREE;
                cancel_hero_item_animation();
                m->state = RYNO_WAITS;
                vars->shot_timer = scale_ticks(60);
                vars->ready_timer = scale_ticks(60);
            }
            /* This target has as many rockets as health: the next one, all round, up to 100 away. */
            vars->rockets_needed = vars->rockets_needed - 1.0f;
            if (vars->rockets_needed <= 0.0f || vars->target == 0 || vars->target->state == MOBY_FREE ||
                vars->target->state == MOBY_DELETED) {
                vars->done[vars->hit_count] = vars->target;
                vars->hit_count++;
                vars->hit_count = vars->hit_count % RYNO_SHOTS;
                qcopy(aim.f, level_camera_rot.f);
                aim.f[1] = -aim.f[1];
                vars->target = select_ryno_target(&m->pos.x, aim.f, vars->done, DEG(180), DEG(180), 100.0f);
                /* No new one: sometimes one that had enough already. */
                if (vars->target == 0 && vars->hit_count > 0 && (rand() & (vars->hit_count + 1)) == 0) {
                    vars->target = vars->done[rand() % vars->hit_count];
                }
                vars->aim_height = 0;
                vars->target_timer = scale_ticks(20);
                vars->rockets_needed = 1.0f;
                info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target);
                if (info != 0) {
                    vars->aim_height = info->aim_height;
                    vars->rockets_needed = info->health;
                }
            }
            break;
        case RYNO_WAITS:
            if (FastDecTimer(&vars->shot_timer) == 0)
                return;
            vars->shots = 0;
            vars->target = 0;
            m->state = RYNO_READY;
            break;
        case RYNO_STATE_6:
        case RYNO_STATE_7:
        case RYNO_STATE_8:
            break;
    }
}

/* RYNO rocket */
typedef struct RynoRocketVars {
    Vec4 aim_pos; /* 0x00 where the target was in the last frame, with aim_height */
    Vec4 path_pos; /* 0x10 the middle of the screw that the rocket flies in */
    Moby *owner; /* 0x20 */
    s32 life; /* 0x24 frames left */
    Moby *target; /* 0x28 */
    f32 aim_height; /* 0x2C */
    f32 speed; /* 0x30 per frame */
    f32 yaw_velocity; /* 0x34 */
    f32 pitch_velocity; /* 0x38 */
    u8 pad3C[8];
    f32 width; /* 0x44 of the screw */
    f32 phase; /* 0x48 where it is in the screw */
    f32 phase2; /* 0x4C the screw itself gets wider and narrower */
    f32 phase_speed; /* 0x50 */
    f32 phase2_speed; /* 0x54 */
    s32 target_class; /* 0x58 another class: the target is no longer the same moby */
} RynoRocketVars;

#define ROCKET_LIFE 250

/* The RYNO fires a rocket at `target`, or ahead if that is 0. If a wall is between the weapon and `pos` it bursts
   there; then this returns 0.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002c8440.c, FUN_L00_002ccee0. */
unsigned char *spawn_ryno_rocket(Moby *owner, Vec4 *pos, Moby *target, float aim_height, float yaw, float pitch) {
    Vec4 velocity;
    Vec4 from;
    Vec4 away;
    Vec4 up;
    Moby *m;
    RynoRocketVars *vars;
    MobyTargetInfo *info;
    Moby *hero_moby;
    float fastest;
    float value;

    m = (Moby *)CreateMoby(MOBY_CLASS_RYNO_ROCKET);
    if (m != 0) {
        vars = (RynoRocketVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->rot.z = yaw;
        m->rot.y = pitch;
        m->state = 0;
        vars->owner = owner;
        qcopy(&m->pos, pos);
        qcopy(&vars->path_pos, pos);
        *(int *)&vars->yaw_velocity = 0; /* KEPT: as ints; the same for speed and width */
        *(int *)&vars->pitch_velocity = 0;
        *(int *)&vars->speed = 0;
        vars->target = target;
        m->scale = m->pclass->scale * 0.25f;
        if (target != 0) {
            vars->target_class = target->oclass;
            info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
            if (info != 0) {
                /* The target can see it coming. */
                info->flags |= MOBY_INFO_MISSILE_COMES;
            }
            qcopy(&vars->aim_pos, &target->pos);
            vars->aim_height = aim_height;
            vars->aim_pos.f[2] += aim_height;
        }
        vars->life = scale_ticks(ROCKET_LIFE);
        *(int *)&vars->width = 0;
        vars->phase = random_float_between(-DEG(180), DEG(180));
        /* Each rocket has a screw of its own. */
        value = random_float_between(-DEG(180), DEG(180));
        fastest = frame_scale;
        fastest *= 0.00967f;
        vars->phase2 = value;
        value = random_float_between(-fastest, fastest);
        fastest = frame_scale;
        fastest *= 0.02406f;
        vars->phase_speed = value;
        vars->phase2_speed = random_float_between(-fastest, fastest);
        moby_build_matrix(m);
        Moby_PlaySound(1, 0, m);
        up.q = 0;
        up.f[2] = g_frame_time * 8.0f;
        hero_moby = g_hero.moby;
        away.q = up.q;
        from.q = ((Vec4 *)&hero_moby->pos)->q;
        from.f[2] = pos->f[2];
        if (coll_line(&from, pos, 0, (int)hero_moby, 0)) {
            m->command = MISSILE_HIT_MOBY;
            qcopy(&m->pos, &level_coll_hit_point);
            BuildSphericalOffset(&velocity, vars->speed, m->rot.z, -m->rot.y);
            reflect_vector(&away, &velocity, (char *)&level_coll_hit_point + 32); /* KEPT: coll_hit_result.normal */
            vec_scale_to_length(&away, &away, g_frame_time + g_frame_time);
            spawn_explosion(m, &away, 0, 0.0f, 0.0f, 10, 3, 9, 4.0f, 2.0f, 9.0f, 1.0f, 0, 15.0f, 1, 1, -1, 0);
            DeleteMoby(m);
            return 0;
        }
    }
    return (unsigned char *)m;
}

/* RYNO rocket: one frame.
   It speeds up and flies to where it will meet its target, in a screw round the straight way; without a target it just
   wanders. If a wall is in the way of the screw, the screw gets narrower until it fits. It bursts on what it hits, but
   not on other rockets, and goes after ROCKET_LIFE ticks or when it is 200 away from the hero. */
void ryno_rocket_update(Moby *m) {
    RynoRocketVars *vars;
    Moby *target;
    Moby *hit_moby;
    CollisionHit *hit;
    Vec4 last_pos;
    Vec4 away;
    Vec4 smoke_pos;
    Vec4 velocity;
    union {
        struct {
            Vec4 way;
            Vec4 target_step;
            Vec4 target_pos;
        } v;
        HitInfo hit;
    } u;
    Vec4 meet;
    Vec4 matrix[4];
    int first;
    unsigned char made_narrower;
    float time;
    float distance;
    float second;
    float frames;
    float scale;
    float angle;
    float width;
    float zero;

    if (m == 0)
        return;
    vars = (RynoRocketVars *)m->pvars;
    if (vars == 0)
        return;

    scale = m->scale;
    second = g_frame_time;
    smoke_pos.q = 0;
    smoke_pos.f[2] = second * 8.0f;
    away.q = smoke_pos.q;
    frames = frame_scale;
    {
        float frames_sq = g_frame_scale_sq;
        /* It grows to its size and speeds up to 20 a second. */
        m->scale = scale + (m->pclass->scale - scale) * (frames * 0.05f);
        {
            float speed = vars->speed;
            vars->speed = speed + (second * 20.0f - speed) * (frames * 0.1f) * frames_sq;
        }
    }
    first = scale_ticks(ROCKET_LIFE);
    first -= scale_ticks(5);
    /* Straight on for its first 5 ticks. */
    if (vars->life < first) {
        target = vars->target;
        if (target == 0 || target->oclass != vars->target_class || target->state == MOBY_FREE ||
            target->state == MOBY_DELETED) {
            /* No target (any more): it wanders. */
            vars->width = vars->width + frame_scale * 0.1f;
            vars->target = 0;
            first = scale_ticks(ROCKET_LIFE);
            first -= scale_ticks(100);
            if (vars->life < first) {
                m->rot.y = FastAddRots(m->rot.y, FastSin(vars->phase) * (frame_scale * 0.04f));
            }
            m->rot.z = FastAddRots(m->rot.z, FastCos(vars->phase) * (frame_scale * 0.05f));
        } else {
            qcopy(&u.v.target_pos, &target->pos);
            u.v.target_pos.f[2] = u.v.target_pos.f[2] + vars->aim_height;
            FastVecSub(&u.v.target_step, &u.v.target_pos, &vars->aim_pos);
            FastVecSub(&u.v.way, &u.v.target_pos, &vars->path_pos);
            qcopy(&vars->aim_pos, &u.v.target_pos);
            {
                /* When will target and rocket meet, if both go straight on? The later one of the two answers that are
                   ahead. */
                float step_sq = lensq_cc2e8(&u.v.target_step);
                float b = (u.v.target_step.f[0] * u.v.way.f[0] + u.v.target_step.f[1] * u.v.way.f[1] +
                           u.v.target_step.f[2] * u.v.way.f[2]) *
                          -2.0f;
                float a = vars->speed * vars->speed - step_sq;
                float way_sq = lensq_cc2e8(&u.v.way);
                float root = square_root(b * b - (4.0f * a) * (-way_sq));
                float time1 = (-b + root) / (a + a);
                float time2 = (-b - root) / (a + a);
                if (0.0f < time1 && 0.0f < time2) {
                    time = (time2 < time1) ? time1 : time2;
                } else if (0.0f < time1) {
                    time = time1;
                } else if (0.0f < time2) {
                    time = time2;
                } else {
                    time = -1.0f;
                }
            }
            if (0.0f < time) {
                FastVecScale(&meet, &u.v.target_step, time);
                FastVecAdd(&meet, &meet, &u.v.way);
                angle = fast_atan2(meet.f[0], meet.f[1]);
                m->rot.z = SpringTurn(&vars->yaw_velocity, m->rot.z, angle, g_frame_time_sq * DEG(10800), 0.0f, 0.0f);
                angle = fast_atan2(vector_length_xy(&meet), meet.f[2]);
                m->rot.y =
                    SpringTurn(&vars->pitch_velocity, m->rot.y, -angle, g_frame_time_sq * DEG(10800), 0.0f, 0.0f);
            }
            distance = FastVecLength(&u.v.way);
            /* Near the target the screw gets narrow. */
            if (distance < 6.0f) {
                vars->width = vars->width * (distance / 6.0f);
            } else {
                vars->width = vars->width + frame_scale * 0.1f;
            }
        }
    }

    BuildSphericalOffset(&velocity, vars->speed, m->rot.z, -m->rot.y);
    /* The smoke behind it. */
    u.v.target_step.q = 0;
    u.v.target_step.f[0] = random_float_between(-1.0f, 1.0f);
    u.v.target_step.f[1] = random_float_between(-1.0f, 1.0f);
    u.v.target_step.f[2] = random_float_between(-1.0f, 1.0f);
    u.v.way.q = u.v.target_step.q;
    vec_scale_to_length(&u.v.way, &u.v.way, random_float_between(0.1f, 0.2f) * g_frame_time);
    vec_scale_to_length(&smoke_pos, &velocity, -random_float_between(g_frame_time * 0.1f, g_frame_time));
    FastVecAdd(&u.v.way, &u.v.way, &smoke_pos);
    vec_scale_to_length(&smoke_pos, &velocity, random_float_between(0.0f, 1.0f) * vars->speed);
    FastVecAdd(&smoke_pos, &smoke_pos, &m->pos);
    {
        int life = scale_ticks(random_int_between(28, 40));
        spawn_growing_spark_particle(&smoke_pos, &u.v.way, 0x6F00AFFF, 0x100000FF, life, 40, random_int_between(40, 70),
                                     1);
    }
    qcopy(&last_pos, &m->pos);
    FastVecAdd(&vars->path_pos, &vars->path_pos, &velocity);
    vars->phase = FastAddRots(vars->phase, vars->phase_speed);
    vars->phase2 = FastAddRots(vars->phase2, vars->phase2_speed);
    vars->phase = FastAddRots(vars->phase, FastSin(vars->phase2) * 0.15f);
    if (0.9f < vars->width)
        vars->width = 0.9f;

    /* Where in the screw it is; narrower and narrower while there is a wall. */
    made_narrower = 0;
    goto body;
    for (;;) {
        float out;
        if (!(0.1f < width))
            goto done;
    body:
        out = FastSin(vars->phase);
        u.v.way.f[1] = vars->width * out * FastCos(vars->phase2);
        out = FastCos(vars->phase);
        u.v.way.f[2] = vars->width * out * FastCos(vars->phase2);
        zero = 0.0f;
        u.v.way.f[3] = zero;
        u.v.way.f[0] = zero;
        euler_to_matrix(matrix, &m->rot);
        transform_vector(&u.v.way, &u.v.way, matrix);
        FastVecAdd(&m->pos, &vars->path_pos, &u.v.way);
        if (coll_line(&last_pos, &m->pos, COLL_NO_SHAPES | COLL_MOVES, (int)m, 0) == 0)
            goto done;
        goto hit;
    top:;
    }
hit:
    made_narrower = 1;
    width = vars->width * 0.7f;
    vars->width = width;
    goto top;
done:

    if (made_narrower) {
        m->rot.z = fast_atan2(m->pos.x - last_pos.f[0], m->pos.y - last_pos.f[1]);
        m->rot.y = -fast_atan2(vec_distance_xy(&last_pos, &m->pos), m->pos.z - last_pos.f[2]);
        *(int *)&vars->yaw_velocity = 0;
        *(int *)&vars->pitch_velocity = 0;
    }

    if (m->pos.x < 0.0f || m->pos.y < 0.0f || m->pos.z < 0.0f)
        goto del;
    /* Each rocket does 3 damage to what it hits, with no blast around it. */
    u.hit.flags = HIT_FROM_HERO;
    u.hit.damage = 3.0f;
    u.hit.source = m;
    u.hit.has_push = 1;
    qcopy(&u.v.way, &velocity);
    vec_set_length_xy(&u.v.way, &u.v.way, 1.0f);
    u.hit.push.f[2] = 1.0f;
    u.hit.kind = HIT_KIND_BLAST;
    u.hit.push.f[3] = HIT_PUSH_MARK;
    u.hit.strength = 3;
    u.hit.source_class = m->oclass;
    if (coll_line(&last_pos, &m->pos, 0, (int)m, (int)&u.v.way)) {
        hit = &coll_hit_result;
        hit_moby = (Moby *)hit->moby;
        if (hit_moby != 0) {
            if (hit_moby == g_hero.moby || hit_moby == vars->owner || hit_moby->oclass == MOBY_CLASS_RYNO_ROCKET ||
                hit_moby->oclass == MOBY_CLASS_RATCHET)
                goto keep;
            m->command = MISSILE_HIT_MOBY;
            qcopy(&m->pos, &hit->point);
            reflect_vector(&away, &velocity, &hit->normal);
            vec_scale_to_length(&away, &away, g_frame_time + g_frame_time);
            spawn_explosion(m, &away, 0, 0.0f, 0.0f, 10, 3, 9, 4.0f, 2.0f, 9.0f, 1.0f, 0, 15.0f, 1, 1, -1, 0);
            DeleteMoby(m);
            return;
        } else {
            if (hit->surface <= 0)
                goto keep;
            m->command = MISSILE_HIT_WALL;
            qcopy(&m->pos, &hit->point);
            reflect_vector(&away, &velocity, &hit->normal);
            vec_scale_to_length(&away, &away, g_frame_time + g_frame_time);
            spawn_explosion(m, &away, 0, 0.0f, 1.0f, 10, 3, 9, 4.0f, 2.0f, 9.0f, 1.0f, 0, 15.0f, 1, 1, -1, 0);
            DeleteMoby(m);
            return;
        }
    } else {
        if (fast_dec_timer(&vars->life) == 0 && !(200.0f < vec_distance_xy(&m->pos, &g_hero.moby->pos)))
            goto keep;
    }
del:
    DeleteMoby(m);
    return;
keep:
    /* About twice a second the screw can change its way. */
    if (vars->life % scale_ticks(32) != 0)
        return;
    if (rand() & 1) {
        vars->phase_speed = vars->phase_speed * random_float_between(-0.7f, -1.5f);
    }
    if (rand() & 1) {
        vars->phase2_speed = vars->phase2_speed * random_float_between(-0.6f, -1.6f);
    }
}

/* ---- Drones ---- */

extern void *spawn_hero_drone(void *, void *);

/* Makes drones until the hero has six of them, for one round of ammo.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002c8440.c, FUN_L00_002cdcc0. */
void replenish_hero_drones(void) {
    Hero *hero = &g_hero;
    UsageToDrones *usage;
    float velocity[4] __attribute__((aligned(16)));
    float pos[4] __attribute__((aligned(16)));
    Moby *m;
    int i;
    hero->refill_drones = 0;
    if (get_ammo(ITEM_DRONE_DEVICE)) {
        /* As if they flew up and forwards out of the hero; but drone_update works out the velocity anew. */
        velocity[0] = FastCos(hero->motion.rot.f[2]) * 0.25f;
        velocity[1] = FastSin(hero->motion.rot.f[2]) * 0.25f;
        velocity[2] = 0.25f;
        if (hero->drone_count < MAX_DRONES) {
            use_ammo(ITEM_DRONE_DEVICE, 1);
            usage = &item_usage;
            if (usage->count < 65535) {
                usage->count++;
            }
            if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT > usage->last_time) {
                usage->last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            }
            usage->level_mask = usage->level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;

            FastVecAdd(pos, hero->motion.pos.f, &hero->moby->rot_row2);
            FastVecAdd(pos, pos, &hero->moby->rot_row0);
            for (i = hero->drone_count; i < MAX_DRONES; i++) {
                m = (Moby *)spawn_hero_drone(m, pos);
                if (m) {
                    qcopy(m->pvars, velocity);
                }
            }
        }
    }
}

/* Moby.state of a drone. */
enum DroneState {
    DRONE_CIRCLES = 2, /* round the hero */
    DRONE_ATTACKS = 3,
    DRONE_FADES = 4,
    DRONE_ENDS = 5
};

/* Drone */
typedef struct DroneVars {
    Vec4 velocity; /* 0x00 how it moved this frame */
    Vec4 target_pos; /* 0x10 where the target was in the last frame */
    f32 radius; /* 0x20 of the circle */
    f32 pitch; /* 0x24 its place in the circle */
    f32 yaw; /* 0x28 */
    u8 pad_2C[4];
    Moby *target; /* 0x30 */
    f32 goal_pitch; /* 0x34 */
    u8 pad_38[4];
    f32 height; /* 0x3C */
    f32 goal_yaw; /* 0x40 without the turning of the whole circle */
    void *unk_44; /* 0x44 what the caller gives; nothing uses it */
    s32 target_class; /* 0x48 another class: the target is no longer the same moby */
    s32 lights[2]; /* 0x4C the particles that shine on it */
    s16 slot; /* 0x54 in g_hero.drones */
    s16 health; /* 0x56 only against MOBY_CLASS_GEMLIK_SHOT */
    f32 yaw_velocity; /* 0x58 */
    f32 pitch_velocity; /* 0x5C */
} DroneVars;

/* Puts the two lights on a drone, if it does not have them. */
void ensure_drone_attached_particles(Moby *m) {
    DroneVars *vars = (DroneVars *)m->pvars;
    if (vars->lights[0] == 0) {
        vars->lights[0] = spawn_joint_tail_particle(m, 0, 0.05f, 0.01f, 0x80808080, 0x10808080);
    }
    if (vars->lights[1] == 0) {
        vars->lights[1] = spawn_joint_tail_particle(m, 1, 0.05f, 0.01f, 0x80808080, 0x10808080);
    }
}

#define DRONE_TARGETS 9

/* The nearest moby that a drone at `pos` may attack: an enemy within 4, or a thing of type 7 or 8 within 5.3 or 6. It
   must be on the screen, seen from there, and not in the Suck Cannon. Leaves out the 9 mobys of `skip`. 0 if there is
   none. Exact match: tools/ps2eeas_nops.py keeps the hazard nop after the label the branch lands on. */
char *select_nearest_drone_target(char *pos, int *skip) {
    char *result = 0;
    Moby *m;
    float nearest = 1e9f;
    float aim[4];
    for (m = updated_mobys; m != 0; m = m->next) {
        MobyClass *pclass = m->pclass;
        int type = 0;
        float distance;
        SuckRecord *record;
        MobyTargetInfo *info;
        if (pclass != 0)
            type = *(unsigned char *)&pclass->type;
        if (m == 0 || m->state == MOBY_FREE)
            continue;
        if (m->state == MOBY_DELETED)
            continue;
        if (type != MOBY_TYPE_CREATURE && type != MOBY_TYPE_7 && type != MOBY_TYPE_8)
            continue;
        if (skip != 0) {
            int found = 0;
            int i;
            for (i = 0; i < DRONE_TARGETS; i++) {
                if (skip[i] == (int)m) {
                    found = 1;
                    break;
                }
            }
            if (found)
                continue;
        }
        if (type == MOBY_TYPE_CREATURE && (m->flags & MOBY_IS_TARGET) == 0)
            continue;
        if (m->visible == 0) {
            short oclass = m->oclass;
            /* These two may also be off the screen. (848: the spark of the gunship, helicopter_spark_update.) */
            if (oclass != MOBY_CLASS_HELICOPTER_SPARK && oclass != MOBY_CLASS_ROCKET_49)
                continue;
        }
        distance = fast_vec_dist(pos, &m->pos);
        if (m->oclass == MOBY_CLASS_GEMLIK_SHOT) {
            /* Its pvars start with the way it goes: only when it comes nearer. */
            vec_scale_to_length(aim, m->pvars, distance);
            FastVecAdd(aim, aim, &m->pos);
            if (distance < fast_vec_dist(pos, aim))
                continue;
        } else {
            float range;
            switch (type) {
                case MOBY_TYPE_CREATURE:
                    range = 4.0f;
                    break;
                case MOBY_TYPE_7:
                    range = 5.3f;
                    break;
                case MOBY_TYPE_8:
                    range = 6.0f;
                    break;
                default:
                    goto in_range;
            }
            if (range < distance)
                continue;
        }
    in_range:
        if (!(distance < nearest))
            continue;
        record = (SuckRecord *)get_moby_suck_cannon_record(m);
        if (record != 0 && record->state > SUCK_FREE)
            continue;
        info = (MobyTargetInfo *)get_moby_target_info_lvl(m);
        qcopy(aim, &m->pos);
        if (info != 0)
            aim[2] = aim[2] + (info->aim_height + 0.05f);
        if (coll_line(pos, aim, COLL_NO_SHAPES | COLL_MOVES, (int)m, 0) == 0) {
            nearest = distance;
            result = (char *)m;
        }
    }
    return result;
}

/* Makes a drone at `pos` and puts it in the first free place of the hero's six.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002c8440.c, FUN_L00_002ce1f0. */
void *spawn_hero_drone(void *unused, void *pos) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_DRONE);
    DroneVars *vars;
    Hero *hero;

    if (m != 0) {
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = DRONE_CIRCLES;
        vars = (DroneVars *)m->pvars;
        m->command = 0;
        qcopy(&m->pos, pos);
        vars->unk_44 = unused;
        hero = &g_hero;
        hero->drone_count++;
        moby_build_matrix(m);
        copy_hero_light(m);
        vars->yaw = fast_atan2(m->pos.x - hero->motion.pos.f[0], m->pos.y - hero->motion.pos.f[1]);
        vars->pitch = fast_atan2(vec_distance_xy(&hero->motion.pos, &m->pos), m->pos.z - hero->motion.pos.f[2]);
        vars->radius = vec_distance_xy(&m->pos, &hero->motion.pos);
        vars->height = hero->motion.pos.f[2];
        for (vars->slot = 0; vars->slot < MAX_DRONES; (vars->slot)++) {
            if (g_hero.drones[vars->slot] == 0) {
                g_hero.drones[vars->slot] = m;
                break;
            }
        }
        vars->health = 100;
        m->collision = 0;
    }
    return m;
}

/* KEPT: the next ones take their floats in another order than the headers say. */
extern s32 MoveMobyWithCollision_v(f32, f32, f32, void *, void *, s32) __asm__("func_L00_00259868");
extern void initialize_hit_descriptor_v(void *, void *, s32, f32) __asm__("func_L00_0025A890");
extern f32 SpringTurn_v(f32, f32, f32, f32, f32, f32 *) __asm__("func_L00_00259148");

/* KEPT: the hit is put together on top of the two vectors `way` and `turned`. It is 4 bytes longer than they are. */
#define WORK_HIT ((HitInfo *)&way)

/* The drone hits what it touched. An enemy makes it burst; against MOBY_CLASS_GEMLIK_SHOT it lasts as long as its
   health. */
#define DRONE_HITS(type)                                                                                    \
    initialize_hit_descriptor_v(WORK_HIT, m, HIT_FROM_MOBY, 1.0f);                                          \
    vec_set_length_xy(WORK_HIT, &vars->velocity, 1.0f);                                                     \
    WORK_HIT->push.f[2] = 1.0f;                                                                             \
    WORK_HIT->push.f[3] = HIT_PUSH_MARK;                                                                    \
    WORK_HIT->kind = HIT_KIND_SHOT;                                                                         \
    WORK_HIT->strength = 2;                                                                                 \
    WORK_HIT->source_class = m->oclass;                                                                     \
    record_moby_hit(HIT_MOBY, WORK_HIT);                                                                    \
    if (type == MOBY_TYPE_CREATURE) {                                                                       \
        if (HIT_MOBY && HIT_MOBY->oclass == MOBY_CLASS_GEMLIK_SHOT && (health = vars->health) > 0) {        \
            left = truncate_float_to_s32(WORK_HIT->damage);                                                 \
            if (left > 0)                                                                                   \
                left = health - truncate_float_to_s32(WORK_HIT->damage);                                    \
            else                                                                                            \
                left = health - 1;                                                                          \
            vars->health = left;                                                                            \
        } else {                                                                                            \
            spawn_explosion(m, vars, 0, 0.0f, 0.0f, 0, 1, 1, 0.4f, 0.2f, 4.0f, 1, 1.0f, 8.0f, 1, 1, -1, 0); \
            m->state = DRONE_FADES;                                                                         \
        }                                                                                                   \
    }

/* Drone: one frame.
   The first one of each frame also does the work for all: it turns the circle, counts them, and sends the one that is
   nearest to the nearest free target. Circling, they keep the same distance from each other round the hero and look at
   where they go. One that attacks flies into its target. After that, or when something hits it, it fades out.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/entities/bomb.c, FUN_L00_002ce358,
   which carries this file's earlier near miss (nonmatching/shared/func_L00_002CF808.c) to a match. cinematic_mode is
   MACRO_ADDR: retail loads it with the lui into the same register. */
void drone_update(Moby *m) {
    DroneVars *vars = (DroneVars *)m->pvars;
    Vec4 ball_pos[1], old_pos;
    Vec4 way, turned;
    Vec4 target_pos, matrix[4];
    Moby *target;
    Moby *nearest;
    Moby *other;
    f32 goal, distance;
    s32 i, count, category, left, health;
    s32 state;
    Moby *drone;
    s32 k, j;

    if (level_game_mode == GAME_MODE_CUTSCENE || level_game_mode == GAME_MODE_VENDOR ||
        level_game_mode == GAME_MODE_SPACE || g_hero.state.current == HERO_STATE_RIDE) {
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    if (m->state < DRONE_ENDS) {
        /* The first drone of the frame does the work for all. */
        g_hero.drones_updated++;
        if (g_hero.drone_count < g_hero.drones_updated) {
            nearest = 0;
            count = 0;
            distance = 1000000.0f;
            g_hero.drones_updated = 1;
            g_hero.drones_ready = 0;
            g_hero.drone_phase = FastAddRots(g_hero.drone_phase, frame_scale * 0.05f);
            /* Which drones are left, and what do they attack? */
            for (k = 0; k < MAX_DRONES; k++) {
                drone = g_hero.drones[k];
                if (drone != 0) {
                    if (drone->oclass == MOBY_CLASS_DRONE) {
                        if (drone->state == MOBY_FREE) {
                            g_hero.drones[k] = 0;
                        } else if (drone->state == MOBY_DELETED) {
                            g_hero.drones[k] = 0;
                        } else {
                            g_hero.drone_targets[count] = ((DroneVars *)drone->pvars)->target;
                            count++;
                            if (drone->state < DRONE_FADES)
                                g_hero.drones_ready++;
                            if (count > DRONE_TARGETS - 1)
                                break;
                        }
                    } else {
                        g_hero.drones[k] = 0;
                    }
                }
            }
            for (j = count; j < DRONE_TARGETS; j++)
                g_hero.drone_targets[j] = 0;
            other = select_nearest_drone_target(&g_hero.motion, g_hero.drone_targets);
            if (other != 0) {
                /* A target that no drone has yet: the nearest drone without one gets it. */
                MobyTargetInfo *info;
                info = (MobyTargetInfo *)get_moby_target_info_lvl(other);
                qcopy(&old_pos, &other->pos);
                if (info != 0)
                    old_pos.f[2] += info->aim_height;
                for (i = 0; i < MAX_DRONES; i++) {
                    drone = g_hero.drones[i];
                    if (drone != 0) {
                        Moby *drone_target = ((DroneVars *)drone->pvars)->target;
                        if (drone_target == 0 || drone_target->state == MOBY_FREE ||
                            drone_target->state == MOBY_DELETED) {
                            f32 candidate_distance = vec_distance_xy(&drone->pos, &old_pos);
                            if (candidate_distance < distance) {
                                nearest = drone;
                                distance = candidate_distance;
                            }
                        }
                    }
                }
                if (nearest != 0) {
                    DroneVars *assigned = (DroneVars *)nearest->pvars;
                    MobyTargetInfo *info2;
                    assigned->target = other;
                    assigned->target_class = other->oclass;
                    info2 = (MobyTargetInfo *)get_moby_target_info_lvl(other);
                    qcopy(&old_pos, &other->pos);
                    if (info2 != 0)
                        old_pos.f[2] += info2->aim_height;
                    qcopy(&assigned->target_pos, &old_pos);
                    nearest->state = DRONE_ATTACKS;
                    left = rand() % 3;
                    Moby_PlaySound(left + (left > 0), 0, m);
                    g_hero.drone_targets[count] = assigned->target;
                }
            }
        }
        {
            /* Its place in the circle: the drones share the full turn, and each is a little higher or lower. */
            s32 total = g_hero.drone_count;
            s32 divisor = total ? total : 1;
            s32 next = total + 1;
            s32 counter = g_hero.drones_updated;
            if (next == 0)
                next = 1;
            vars->goal_yaw = IntToFloat(counter) / (f32)divisor * DEG(360) - DEG(180);
            vars->goal_pitch = (IntToFloat((counter * (next / 5)) % next) / (f32)divisor * DEG(360) - DEG(180)) * 0.25f;
        }
        {
            /* A hit from a creature, or from types 6 to 8, ends it; the shots of Gemlik only when its health is used
               up. */
            HitMessage *hit = (HitMessage *)MobyGetHitMessage(m, HIT_HURTS_HERO, 0);
            if (hit != 0) {
                Moby *source = (Moby *)hit->source;
                s32 type = source && source->pclass ? source->pclass->type : 0;
                if (type > 8)
                    goto dispatch_state;
                if (type >= MOBY_TYPE_CREATURE) {
                    if (hit == 0 || source == 0 || source->oclass != MOBY_CLASS_GEMLIK_SHOT ||
                        FastDecTimer(&vars->health))
                        m->state = DRONE_FADES;
                }
            }
        }
    }
dispatch_state:
    state = m->state;
    if (state == DRONE_ATTACKS)
        goto attacks;
    if (state < DRONE_FADES) {
        if (state == DRONE_CIRCLES)
            goto circles;
    } else {
        if (state == DRONE_FADES)
            goto fades;
        if (state == DRONE_ENDS)
            goto ends;
    }
    goto update_effects;
circles: {
    m->collision = 0;
    qcopy(&old_pos, &m->pos);
    ensure_drone_attached_particles(m);
    {
        /* Softly to its place in the circle, which has a radius of 1. */
        f32 step = frame_scale * 0.05f;
        m->scale += (m->pclass->scale - m->scale) * step;
        vars->radius = vars->radius + (1.0f - vars->radius) * step;
    }
    goal = FastAddRots(vars->goal_yaw, g_hero.drone_phase);
    distance = FastSubRots(goal, vars->yaw);
    vars->yaw = FastAddRots(vars->yaw, distance * (frame_scale * 0.05f));
    distance = FastSubRots(vars->goal_pitch, vars->pitch);
    vars->pitch = FastAddRots(vars->pitch, distance * (frame_scale * 0.01f));
    way.f[0] = FastCos(vars->yaw) * vars->radius;
    way.f[1] = FastSin(vars->yaw) * vars->radius;
    way.f[2] = 0.0f;
    turned.f[0] = 0.0f;
    turned.f[1] = vars->pitch;
    turned.f[2] = 0.0f;
    turned.f[3] = 0.0f;
    euler_to_matrix(matrix, &turned);
    transform_vector(&way, &way, matrix);
    FastVecAdd(&target_pos, &g_hero.motion, &g_hero.moby->rot_row2);
    target_pos.f[0] += way.f[0];
    target_pos.f[1] += way.f[1];
    vars->height = vars->height + (target_pos.f[2] - vars->height) * (frame_scale * 0.05f);
    target_pos.f[2] = vars->height + way.f[2];
    FastVecSub(&target_pos, &target_pos, &m->pos);
    clamp_vec_length(&target_pos, &target_pos, g_frame_time * 10.0f);
    if (MoveMobyWithCollision_v(0.0f, 0.18f, 0.0f, m, &target_pos, 0) & 1) {
        /* Stuck where the camera does not see it: put it back beside the camera. */
        if (!m->visible) {
            Vec4 *camera = &level_camera_pos;
            FastVecAdd(&m->pos, camera, camera + 35); /* KEPT: gCameraLvl.matrix[2] */
            FastVecSub(&m->pos, &m->pos, camera + 33); /* KEPT: .matrix[0] */
        }
    }
    qcopy(&ball_pos[0], &m->pos);
    /* What touches a circling drone is hit too. */
    if (coll_sphere(0.2f, &ball_pos[0], 0, m)) {
        if (HIT_MOBY && HIT_MOBY->oclass == MOBY_CLASS_RATCHET && HIT_MOBY->state != MOBY_FREE &&
            HIT_MOBY->state != MOBY_DELETED)
            goto update_rotations;
        category = HIT_MOBY && HIT_MOBY->pclass ? *(u8 *)&HIT_MOBY->pclass->type : 0;
        if (HIT_MOBY && HIT_MOBY->state != MOBY_FREE && HIT_MOBY->state != MOBY_DELETED &&
            (category == MOBY_TYPE_CREATURE || category == MOBY_TYPE_7 || category == MOBY_TYPE_8)) {
            DRONE_HITS(category)
        }
    }
update_rotations:
    FastVecSub(&vars->velocity, &m->pos, &old_pos);
    {
        f32 yaw = fast_atan2(m->pos.x - old_pos.f[0], m->pos.y - old_pos.f[1]);
        f32 pitch = -fast_atan2(vec_distance_xy(&old_pos, &m->pos), m->pos.z - old_pos.f[2]);
        m->rot.z = SpringTurn_v(m->rot.z, yaw, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180),
                                g_frame_time * DEG(360), &vars->yaw_velocity);
        m->rot.y = SpringTurn_v(m->rot.y, pitch, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(180),
                                g_frame_time * DEG(360), &vars->pitch_velocity);
    }
    goto update_effects;
}
attacks: {
    struct MobyClass *pclass = m->pclass;
    m->collision = pclass->collision;
    qcopy(&old_pos, &m->pos);
    m->scale += (pclass->scale - m->scale) * (frame_scale * 0.05f);
    m->collision = pclass->collision;
    ensure_drone_attached_particles(m);
    target = vars->target;
    if (target != 0 && target->oclass == vars->target_class && target->state != MOBY_FREE &&
        target->state != MOBY_DELETED) {
        MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
        qcopy(&target_pos, &vars->target->pos);
        if (info != 0)
            target_pos.f[2] += info->aim_height;
        FastVecSub(&way, &target_pos, &vars->target_pos);
        /* Aim 3.1 frames ahead of the target, and go a fifth of the way there (at 60 Hz). */
        FastVecScale(&way, &way, 3.1f);
        FastVecAdd(&turned, &target_pos, &way);
        FastVecSub(&vars->velocity, &turned, &m->pos);
        FastVecScale(&vars->velocity, &vars->velocity, frame_scale * -0.8f + 1.0f);
        FastVecAdd(&m->pos, &m->pos, &vars->velocity);
        qcopy(&vars->target_pos, &target_pos);
        qcopy(&ball_pos[0], &m->pos);
        if (coll_sphere(0.25f, &ball_pos[0], 0, m)) {
            Moby *hit_moby = HIT_MOBY;
            if (!hit_moby || hit_moby->state == MOBY_FREE || hit_moby->state == MOBY_DELETED ||
                hit_moby != vars->target || hit_moby->oclass == MOBY_CLASS_RATCHET) {
                qcopy(&m->pos, &level_coll_resolved_pos);
            } else {
                s32 type = hit_moby->pclass ? *(u8 *)&hit_moby->pclass->type : 0;
                DRONE_HITS(type)
            }
        }
    } else {
        m->state = DRONE_CIRCLES;
        vars->target_class = -1;
        vars->target = 0;
    }
    m->rot.z = fast_atan2(m->pos.x - old_pos.f[0], m->pos.y - old_pos.f[1]);
    m->rot.y = -fast_atan2(vec_distance_xy(&old_pos, &m->pos), m->pos.z - old_pos.f[2]);
    goto update_effects;
}
fades: {
    target = vars->target;
    if (target == 0)
        goto fade_clear;
    if (target->oclass != vars->target_class)
        goto fade_clear;
    if (target->state == MOBY_FREE)
        goto fade_clear;
    if (target->state == MOBY_DELETED)
        goto fade_clear;
    {
        MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
        qcopy(&old_pos, &vars->target->pos);
        if (info != 0)
            old_pos.f[2] += info->aim_height;
        FastVecSub(&vars->velocity, &old_pos, &m->pos);
        FastVecScale(&vars->velocity, &vars->velocity, frame_scale * -0.8f + 1.0f);
        clamp_vec_length(&vars->velocity, &vars->velocity, frame_scale * 0.9f);
        FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    }
    goto fade_alpha;
fade_clear:
    vars->target = 0;
fade_alpha:
    /* It goes on to its target while it fades. */
    m->alpha -= 4;
    if (m->alpha < 6)
        m->state = DRONE_ENDS;
    goto update_effects;
}
ends: {
    g_hero.drone_count--;
    g_hero.drones[vars->slot] = 0;
    DeleteMoby(m);
    return;
}
update_effects:
    add_ground_shadow(m, 0.17f);
}

/* ---- Crates ---- */

/* HitMessage.flags */

/* A hit message whose source and flags are also read as one word of 64 bits. */
typedef struct CrateHit {
    u8 pad00[32];
    union {
        u64 bits;
        struct {
            Moby *source; /* 0x20 */
            u32 flags; /* 0x24 */
        } s;
    } hit;
    u8 pad28[4];
    f32 damage; /* 0x2C */
} CrateHit;

extern u8 item_available[];
extern s32 weapon_ammo_counts[];
extern VendorItemPrice item_price_table[];
extern u8 g_class_slot[];
extern struct MobyClass *moby_class_headers[];
extern Moby *g_hero_moby; /* g_hero.moby */
extern s32 hero_control_mode; /* g_hero.state.control_mode */

/* A metal crate is one of these four classes, each with more dents; the last one breaks. */
#define CRATE_METAL_FIRST 507
#define CRATE_METAL_LAST 510
#define IS_DENTABLE(crate) ((crate)->oclass >= CRATE_METAL_FIRST && (crate)->oclass <= CRATE_METAL_LAST - 1)

/* The crate is there again. */
#define SHOW_CRATE                       \
    m->visible = 1;                      \
    m->flags &= ~MOBY_HIDDEN;            \
    m->collision = m->pclass->collision; \
    m->flags |= MOBY_IS_TARGET;

/* Crate: one frame. It breaks from a hit and drops its bolts. An Oom-oom box starts to tick when it is touched or hit
   and goes off after three seconds, at once from a strong hit; others near it make it go off sooner. Some crates come
   back after a while, where nobody looks, on top of another one of their group; on Veldin 2 only when the hero is
   short of ammo.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002c8440.c, FUN_L00_002cf218. */
void crate_update(Moby *m) {
    HitInfo blast;
    Vec4f middle;
    s32 hit_result; /* HitResult */
    s32 unused;
    s32 weapon_class;
    Moby *other;
    CrateVars *vars;
    CrateHit *message;
    CrateInfo *info;
    s32 touched;
    s32 breaks;

    vars = (CrateVars *)m->pvars;
    if (vars->above != 0) {
        if (is_crate_moby(vars->above) == 0) {
            vars->above = 0;
        }
    }
    if (vars->below != 0) {
        if (is_crate_moby(vars->below) == 0) {
            vars->below = 0;
        }
    }
    /* The hero can hang from the top one of a stack only. */
    vars->update_frame = level_frame_count;
    info = &vars->info;
    if (vars->above == 0) {
        info->flags |= MOBY_INFO_LEDGE;
    } else {
        info->flags &= ~MOBY_INFO_LEDGE;
    }
    if (vars->last_frame != level_frame_count && m->state != CRATE_STARTS &&
        (vars->flags & (CRATE_FALLS | CRATE_RIDES))) {
        update_crate_stack_motion(m);
    }
    touched = 0;
    message = MobyGetHitMessage(m, HIT_FROM_HERO | HIT_CRATE_TOUCHED, 0);
    if (message != 0 && message->hit.s.flags == HIT_CRATE_TOUCHED) {
        message = 0;
        touched = 1;
    }
    if (IS_DENTABLE(m)) {
        ComputeHitResponse(m, message, info, 0, &hit_result, &unused, &weapon_class, 4);
    }

    switch (m->state) {
        case CRATE_STARTS:
            clear_vector(&vars->motion);
            /* On Veldin 2 an ammo crate that comes back is not there at first. */
            if (g_current_level_index == LEVEL_VELDIN2 && m->oclass == MOBY_CLASS_AMMO_CRATE && vars->comes_back != 0) {
                m->state = CRATE_WAITS;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                m->collision = 0;
                m->flags &= ~MOBY_IS_TARGET;
            } else {
                m->state = CRATE_WHOLE;
            }
            vars->unk_A8 = 0;
            if ((vars->flags ^ CRATE_PLACED) & CRATE_PLACED) {
                settle_crate_on_ground(m);
            }
            vars->flags |= CRATE_SETTLED | CRATE_FALLS;
            if (m->oclass == MOBY_CLASS_AMMO_CRATE) {
                vars->ammo_item = CRATE_ANY_AMMO;
            } else if (m->oclass == MOBY_CLASS_NANOTECH_CRATE) {
                create_linked_nanotech_ball(m);
            }
            break;

        case CRATE_WHOLE:
            if (m->oclass == MOBY_CLASS_OOM_OOM_BOX &&
                /* The hero stands on it, walks into it or hangs from it. */
                (g_hero.moby_ahead == (s32)m || g_hero.coll_hit_moby == (u8 *)m ||
                 (g_hero.ground_moby == m && g_hero.air_frames.s == 0) || g_hero.ledge_moby == (s32)m || touched)) {
                m->command = 0;
                m->state = CRATE_TICKS;
                break;
            }
            if (message == 0 || !(message->damage > 0.0f)) {
                break;
            }
            breaks = 1;
            /* Only a strong hit breaks a metal crate. */
            if (m->oclass == MOBY_CLASS_METAL_CRATE && !(message->hit.s.flags & HIT_BREAKS_METAL)) {
                breaks = 0;
            }
            if (m->oclass == MOBY_CLASS_OOM_OOM_BOX) {
                m->state = CRATE_TICKS;
                /* A strong hit sets it off at once, anything else in 5 to 15 ticks. */
                if (message->hit.s.flags & HIT_BREAKS_METAL) {
                    m->command = 1;
                } else {
                    m->command = truncate_float_to_s32(scale_frames(random_float_between(5.0f, 15.0f)));
                }
                vars->light = m->light;
                breaks = 0;
            }
            if (IS_DENTABLE(m)) {
                if (message->hit.s.flags & HIT_BREAKS_METAL) {
                    m->oclass = CRATE_METAL_LAST;
                }
                if (hit_result == HIT_RESULT_FIRE) {
                    m->oclass = CRATE_METAL_LAST;
                }
                /* Some hits make two dents (flags 0x500000, or the Walloper). */
                if ((message->hit.bits & 0x0050000000000000LL) || weapon_class == MOBY_CLASS_WALLOPER) {
                    s32 next = m->oclass + 1;

                    if (next >= CRATE_METAL_LAST + 1) {
                        next = CRATE_METAL_LAST;
                    }
                    m->oclass = next;
                }
                if (m->oclass != CRATE_METAL_LAST) {
                    m->oclass++;
                    m->class_slot = g_class_slot[m->oclass];
                    m->pclass = moby_class_headers[m->class_slot];
                    update_moby_animation_state(m);
                    m->lod_dist = m->pclass->lod_dist;
                    m->state = CRATE_DENTED;
                    m->command = scale_ticks(15);
                    breaks = 0;
                }
            }
            if (breaks == 0) {
                break;
            }
            break_crate(m, m->oclass == MOBY_CLASS_OOM_OOM_BOX, message);
            if (vars->comes_back != 0 && message != 0 && message->hit.s.source != 0) {
                /* On the hoverboard tracks one that comes back gives no bolts to the other racers. */
                s16 hit_class = message->hit.s.source->oclass;

                if (hit_class == MOBY_CLASS_SKID_MCMARX_717 || hit_class == MOBY_CLASS_TEST_DUMMY_ON_HOVERBOARD) {
                    s16 saved_count = m->bolts;

                    m->bolts = 0;
                    crate_drop_bolts(m);
                    m->bolts = saved_count;
                    break;
                }
            }
            crate_drop_bolts(m);
            break;

        case CRATE_DENTED:
            if (--m->command == 255) {
                m->hit_slot = MOBY_NO_HIT;
                m->state = CRATE_WHOLE;
            }
            break;

        case CRATE_BROKEN:
            if (m->oclass == MOBY_CLASS_OOM_OOM_BOX && vars->blast_frames <= scale_ticks(20)) {
                /* The blast grows for 20 ticks: to 2 for the hero, to 3 for others. */
                f32 radius;

                blast.source = m;
                blast.damage = 2.0f;
                clear_vector(&blast.push);
                blast.has_push = 0;
                vec_scale_to_length(&middle, &m->rot_row2, 0.5f);
                FastVecAdd(&middle, &middle, &m->pos);
                radius = IntToFloat(vars->blast_frames) / scale_frames(20.0f);
                blast.flags = HIT_HURTS_HERO;
                coll_sphere_mobys(radius + radius, &middle, COLL_BOTH_SIDES, m, &blast);
                blast.flags = HIT_FROM_MOBY | HIT_BREAKS_METAL;
                coll_sphere_mobys(radius * 3.0f, &middle, COLL_BOTH_SIDES, g_hero_moby, &blast);
                vars->blast_frames++;
                break;
            }
            if (vars->comes_back != 0) {
                m->flags |= MOBY_HIDDEN;
                m->collision = 0;
                m->flags &= ~MOBY_IS_TARGET;
                m->visible = 0;
                if (m->bolts >= 2) {
                    m->bolts = 1;
                }
                m->state = CRATE_WAITS;
                if (g_current_level_index == LEVEL_VELDIN2) {
                    /* (BUG: wait_frames is a byte, so only the lowest 8 bits count.) */
                    vars->wait_frames = random_int_between(300, 720);
                } else {
                    vars->wait_frames = random_int_between(30, 60);
                }
                break;
            }
            DeleteMoby(m);
            return;

        case CRATE_WAITS: {
            qcopy(&blast.push, &m->pos);
            blast.push.f[2] += 0.5f;
            blast.push.f[3] = 1.0f;
            /* Not while the camera could see it. */
            if (FastBSphereCheck(&blast.push, m->draw_dist) != -1) {
                break;
            }
            if (!fast_dec_byte_timer(&vars->wait_frames)) {
                break;
            }
            if (m->group == MOBY_NO_GROUP) {
                m->state = CRATE_WHOLE;
                SHOW_CRATE
                break;
            }
            {
                s32 may_come = 1;

                if (g_current_level_index == LEVEL_VELDIN2) {
                    /* Veldin 2: only if three weapons have less than 80 percent of their ammo, or all when the hero has
                       fewer than three. (`weapons` counts all of their items, gadgets too.) */
                    s32 short_of_ammo = 0;
                    s32 weapons = 0;
                    s32 i;

                    for (i = 0; i < ITEM_DEVASTATOR_36 + 1; i++) {
                        if (item_available[i] != 0) {
                            VendorItemPrice *price = &item_price_table[i];

                            weapons++;
                            if (price->max_ammo != 0 && (f32)weapon_ammo_counts[i] < (f32)price->max_ammo * 0.8f) {
                                short_of_ammo++;
                            }
                        }
                    }
                    if ((short_of_ammo < 3 && weapons >= 3) || (weapons < 3 && short_of_ammo != weapons)) {
                        may_come = 0;
                    }
                }
                if (!may_come) {
                    break;
                }
            }
            /* On top of a stack of its group that stands in the same place; without one, on the ground. */
            get_first_moby_in_group(&other, m->group, 0, 0);
            while (other != 0) {
                if (m != other && !(vec_distance_xy(&m->pos, &other->pos) > 0.1f) && other->state == CRATE_WHOLE) {
                    CrateVars *other_vars = (CrateVars *)other->pvars;

                    if (other_vars->above == 0) {
                        qcopy(&m->pos, &other->pos);
                        m->pos.z += 1.0f;
                        other_vars->above = m;
                        vars->below = other;
                        vars->above = 0;
                        m->state = CRATE_WHOLE;
                        SHOW_CRATE
                        vars->flags |= CRATE_FALLS;
                        break;
                    }
                }
                get_next_moby_in_group(&other, other, 0, 0);
            }
            if (m->state != CRATE_WHOLE) {
                m->pos.z = probe_ground_height(&m->pos, 0, 0.5f);
                m->state = CRATE_WHOLE;
                vars->above = 0;
                vars->below = 0;
                SHOW_CRATE
            }
            break;
        }

        case CRATE_TICKS:
            if (m->command == 0) {
                m->command = scale_ticks(60) * 3 - 1;
                vars->light = m->light;
            } else if (m->command > scale_ticks(15) && message != 0) {
                m->command = truncate_float_to_s32(scale_frames(random_float_between(5.0f, 15.0f)));
            }
            /* It beeps once a second, and is red for a third of it. */
            if (m->command % scale_ticks(60) == scale_ticks(60) - 3 || m->command == scale_ticks(13)) {
                Moby_PlaySound(1, 32, (char *)m);
            }
            if (m->command % scale_ticks(60) > scale_ticks(40) || m->command < scale_ticks(15)) {
                set_moby_color(m, 200, 64, 64);
            } else {
                m->light = vars->light;
            }
            if (m->command == 1 || hero_control_mode == HERO_MODE_HOVERBOARD) {
                m->light = vars->light;
                break_crate(m, 1, 0);
                crate_drop_bolts(m);
            }
            m->command--;
            break;

        case CRATE_HIDDEN:
            if (fast_dec_byte_timer(&m->command)) {
                m->state = CRATE_WHOLE;
                m->flags &= ~MOBY_HIDDEN;
            }
            break;
    }
    m->hit_slot = MOBY_NO_HIT;
}
