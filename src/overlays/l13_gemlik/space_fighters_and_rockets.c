/* What flies in the space fight over Gemlik Base (level 13), and three things on its ground. Starts at 0x002C2638 (was
   vendor_002C2638.c).

   Space: the rocket and the mine of Qwark's starfighter, the Blarg fighters that protect it, the asteroids, its
   shield, and the parts of the starfighter's own code that move it, hurt it, draw its engines and let it talk and
   fire. Its update function, which calls them, is in qwark_starfighter_and_forcefield.c.
   Ground: the Blarg fighter that hovers and fires rockets, the things that turn open and shut (classes 127, 128, 159
   and 169), the tower that feeds a force field, and the switches that must all be hit.

   docs/game/gemlik_starfighter.md tells how the fight goes, docs/game/gemlik.md has the rest of the level. */
#include "common.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/vector.h"
#include "callees.h"
#include "structs/records.h"
#include "include_asm.h"
#include "via_base.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/l13_gemlik/qwark_starfighter_and_forcefield.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "overlays/shared/ship_pickup_and_rocket.h"
#include "asm_functions/shared_levels.h"
#include "data/level_13.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "structs/level_records.h"
#include "enums/moby_class.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/l13_gemlik/scene_controller.h"
#include "overlays/l13_gemlik/voice_position.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/hero_state.h"
#include "structs/music.h"
#include "structs/moby_anim.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "pvars/gemlik.h"
#include "enums/ground_type.h"
extern Hero g_hero;
extern char voice_pool[];
extern char level_moby_killed[];
extern CollisionHit gemlik_coll_hit;
extern Moby *gemlik_coll_hit_moby; /* gemlik_coll_hit.moby */
extern LevelCuboid *gemlik_cuboids MACRO_ADDR;
extern float gemlik_camera_pos[];
#define CAMERA_DIRECTION (gemlik_camera_pos + 132) /* the first row of its matrix, 0x210 after the position */
extern int gemlik_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float g_frame_time MACRO_ADDR; /* seconds in a frame */
extern float g_frame_time_sq MACRO_ADDR;
extern float frame_scale MACRO_ADDR; /* 1 at 60 frames a second */
extern int truncate_float_to_s32(float);

/* The level is 1024 m wide, and outside of it there is no grid for mobys, so nothing may leave it.
   KEPT: `high` is 1023 less `low`, but the compiler would not work that out before the game runs. */
#define IS_NEAR_LEVEL_EDGE(pos, low, high) \
    ((pos).x < (low) || (high) < (pos).x || (pos).y < (low) || (high) < (pos).y || (pos).z < (low) || (high) < (pos).z)
#define KEEP_IN_LEVEL(pos, low, high) \
    if ((pos).x < (low)) {            \
        (pos).x = (low);              \
    }                                 \
    if ((pos).x > (high)) {           \
        (pos).x = (high);             \
    }                                 \
    if ((pos).y < (low)) {            \
        (pos).y = (low);              \
    }                                 \
    if ((pos).y > (high)) {           \
        (pos).y = (high);             \
    }                                 \
    if ((pos).z < (low)) {            \
        (pos).z = (low);              \
    }                                 \
    if ((pos).z > (high)) {           \
        (pos).z = (high);             \
    }

/* What the weapons of the starfighter fly through: itself, its rockets and mines. Nothing in the game makes the classes
   1284 and 1332 to 1338; no level has code for them. */
#define ROCKET_PASSES(c)                                                                                      \
    ((c) == 1284 || (c) == 1332 || (c) == 1333 || (c) == 1334 || (c) == 1335 || (c) == 1336 || (c) == 1337 || \
     (c) == 1338 || (c) == MOBY_CLASS_STARFIGHTER_HOMING_ROCKET || (c) == MOBY_CLASS_STARFIGHTER_MINE ||      \
     IS_STARFIGHTER(c))

/* KEPT: the same list in the order that the mine needs. */
#define MINE_PASSES(c)                                                                                   \
    ((c) == 1284 || (c) == 1332 || (c) == 1333 || (c) == 1334 || (c) == 1335 || (c) == 1336 ||           \
     (c) == MOBY_CLASS_STARFIGHTER_HOMING_ROCKET || (c) == MOBY_CLASS_STARFIGHTER_MINE || (c) == 1337 || \
     (c) == 1338 || IS_STARFIGHTER(c))

/* ---- The weapons of the starfighter ---- */

/* The homing rocket (MOBY_CLASS_STARFIGHTER_HOMING_ROCKET) */
typedef struct StarfighterRocketVars {
    Vec4A velocity; /* 0x00 per frame */
    Vec4A target_pos; /* 0x10 where its target was in the last frame */
    Moby *owner; /* 0x20 */
    Moby *target; /* 0x24 0 when it lost it */
    s32 timer; /* 0x28 frames left */
    f32 speed; /* 0x2C per frame; it goes towards full_speed */
    f32 yaw_speed; /* 0x30 */
    f32 pitch_speed; /* 0x34 */
    f32 full_speed; /* 0x38 */
} StarfighterRocketVars;

/* Fires a homing rocket of the starfighter from `pos`, in the direction `rot`. It lives `life` frames.
   BUG: the first velocity is copied from 0xC0 of the owner's vars. In those of the starfighter that is not a velocity
   but a path number and three moby pointers. As floats they are almost 0, so it does not show.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/unclassified_002c13b0.c, FUN_L13_002c13b0. */
Moby *spawn_level_13_homing_rocket(Moby *owner, void *pos, Moby *target, void *rot, int life, float speed,
                                   float full_speed) {
    Moby *moby = CreateMoby(MOBY_CLASS_STARFIGHTER_HOMING_ROCKET);
    if (moby != 0) {
        StarfighterRocketVars *vars = (StarfighterRocketVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        vars->target = target;
        vars->owner = owner;
        qcopy(&moby->pos, pos);
        qcopy(&moby->rot, rot);
        {
            float *first_speed = &speed; /* KEPT: `vars->speed = speed` has other bytes */
            vars->speed = *first_speed;
        }
        vars->full_speed = full_speed;
        vars->timer = life;
        vars->yaw_speed = 0.0f;
        vars->pitch_speed = 0.0f;
        qcopy(&vars->velocity, owner->pvars + 0xC0);
        if (moby->next_seq != 1) {
            MobyBlendAnimation(moby, 1, 0, 10);
        }
        FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
        if (vars->target != 0) {
            qcopy(&vars->target_pos, &vars->target->pos);
        }
        moby->scale = moby->pclass->scale;
        moby_build_matrix(moby);
        spawn_glow_on_moby_particle(moby, 0x60808080, life, 0, 500000.0f);
    }
    return moby;
}

typedef int Quad __attribute__((mode(TI))); /* KEPT: qzero and qcopy are calls; here the 16 bytes go in one move */

/* The particle type that the clouds use; its fourth texture is taken for the smoke of the rocket. */
typedef struct PartTypeTextures {
    u8 pad_00[92];
    u8 *smoke; /* 0x5C */
} PartTypeTextures;
extern PartTypeTextures gemlik_part_type_textures;

#define ROCKET_TURN g_frame_time_sq *DEG(720), g_frame_time_sq *DEG(720), g_frame_time *DEG(1440)

/* The homing rocket flies on with a trail of smoke and turns to its target. If that is the jet, it aims at where the
   jet will be. It loses a target that is gone or that moved by 3 or more in one frame, and then flies straight on.
   It explodes when it hits something (10 damage within 5 m) or is hit itself, but its own kind
   cannot destroy it. In its last 120 ticks its flight follows its nose less and less, so at the end it flies straight
   on. */
void level_13_homing_rocket_update(Moby *moby) {
    StarfighterRocketVars *vars = (StarfighterRocketVars *)moby->pvars;
    Vec4A old_pos;
    Vec4A tip;
    Vec4A step;
    Vec4A drift;
    Vec4A random;
    HitMessage *hit;
    float along;
    float yaw;
    float pitch;

    qcopy(&old_pos, &moby->pos);
    moby->scale += (moby->pclass->scale - moby->scale) * 0.1f;
    hit = MobyGetHitMessage(moby, HIT_FROM_HERO | HIT_ELECTRIC, 0);
    if (hit != 0 && hit->source != 0 && ((Moby *)hit->source)->oclass != MOBY_CLASS_STARFIGHTER_HOMING_ROCKET) {
        spawn_explosion(moby, vars, 0, 0.0f, 0.0f, 5, 2, 7, 0.0f, 0.0f, 0.0f, 1.0f, 1, 0.0f, 0, 1, -1, 0);
        DeleteMoby(moby);
        return;
    }

    *(Quad *)&random = 0;
    random.x = random_float_between(-1.0f, 1.0f);
    random.y = random_float_between(-1.0f, 1.0f);
    random.z = random_float_between(-1.0f, 1.0f);
    drift = random;
    vec_scale_to_length(&drift, &drift, random_float_between(0.1f, 0.2f) * g_frame_time);
    vec_scale_to_length(&step, vars, -random_float_between(g_frame_time * 0.1f, g_frame_time));
    FastVecAdd(&drift, &drift, &step);
    spawn_cloud_particle(&moby->pos, (float *)&drift, scale_ticks(6), 127, 0xB0B0B0, 3, 80000.0f, 1000.0f, 1.0f,
                         -0.0004f, 0.0f);
    /* The smoke: three puffs, spread over the way of this frame */
    for (along = 0.0f; along < 1.0f; along += 0.33333334f) {
        unsigned char *puff;
        vec_scale_to_length(&step, vars, random_float_between(along, along + 0.33333334f) * vars->speed);
        FastVecAdd(&step, &step, &moby->pos);
        puff = spawn_cloud_particle(&step, (float *)&drift, scale_ticks(60), 127, 0x606060, 3, 80000.0f, 1000.0f, 1.0f,
                                    -0.0002f, 0.0f);
        if (puff != 0) {
            PartTypeTextures *textures = &gemlik_part_type_textures;
            puff[2] = *textures->smoke;
            puff[3] = 68;
        }
        *(Quad *)&random = 0;
        random.z = 0.02f;
        transform_vector_by_basis(&random, &random, &moby->rot_row0);
        rotate_vector_around_axis(&random, &random, &moby->rot_row0, random_angle_radians());
        spawn_spark_particle(&step, &random, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(5), 1, 40000.0f);
    }

    if (vars->target != 0 && vars->target->state != MOBY_FREE && vars->target->state != MOBY_DELETED &&
        fast_vec_dist(&vars->target_pos, &vars->target->pos) < 3.0f) {
        Hero *hero = &g_hero;
        if (hero->ship_moby != 0 && hero->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69 &&
            vars->owner->state != STARFIGHTER_PULLS) {
            FighterJetVars *jet = (FighterJetVars *)hero->ship_moby->pvars;
            float jet_yaw = FastAddRots(hero->ship_moby->rot.z, jet->turn_x_speed);
            float jet_pitch = FastAddRots(hero->ship_moby->rot.y, jet->turn_y_speed);
            /* 24 m a frame more than its speed: it aims ahead by almost nothing (assumed: meant per second) */
            BuildSphericalOffset(&step,
                                 fast_vec_dist(&moby->pos, &hero->ship_moby->pos) / (vars->speed + 24.0f) * jet->speed,
                                 jet_yaw, -jet_pitch);
            FastVecAdd(&step, &step, &hero->ship_moby->pos);
            yaw = fast_atan2(step.x - moby->pos.x, step.y - moby->pos.y);
            pitch = -fast_atan2(vec_distance_xy(&moby->pos, &step), step.z - moby->pos.z);
        } else {
            yaw = fast_atan2(vars->target->pos.x - moby->pos.x, vars->target->pos.y - moby->pos.y);
            pitch = -fast_atan2(vec_distance_xy(&moby->pos, &vars->target->pos), vars->target->pos.z - moby->pos.z);
        }
        if (FastDiffRots(yaw, moby->rot.z) < DEG(60)) {
            vars->speed += (vars->full_speed - vars->speed) * 0.05f;
        }
        SteerAngleWithVelocity(&moby->rot.z, &vars->yaw_speed, yaw, ROCKET_TURN);
        SteerAngleWithVelocity(&moby->rot.y, &vars->pitch_speed, pitch, ROCKET_TURN);
        qcopy(&vars->target_pos, &vars->target->pos);
    } else {
        SteerAngleWithVelocity(&moby->rot.z, &vars->yaw_speed, moby->rot.z, ROCKET_TURN);
        SteerAngleWithVelocity(&moby->rot.y, &vars->pitch_speed, moby->rot.y, ROCKET_TURN);
        vars->target = 0;
    }

    if (scale_ticks(120) < vars->timer) {
        BuildSphericalOffset(vars, vars->speed, moby->rot.z, -moby->rot.y);
    } else {
        float left = IntToFloat(vars->timer) / IntToFloat(scale_ticks(120));
        if (1.0f < left) {
            left = 1.0f;
        } else if (left < 0.0f) {
            left = 0.0f;
        }
        left = left * left;
        BuildSphericalOffset(&step, vars->speed * left, moby->rot.z, -moby->rot.y);
        FastVecScale(vars, vars, 1.0f - left);
        FastVecAdd(vars, vars, &step);
    }
    FastVecAdd(&moby->pos, &moby->pos, vars);
    if (IS_NEAR_LEVEL_EDGE(moby->pos, 2.0f, 1021.0f)) {
        DeleteMoby(moby);
        return;
    }

    moby_point_position(moby, 1, &tip);
    if (coll_line(&old_pos, &tip, 0, moby, 0) != 0) {
        Moby *other = gemlik_coll_hit_moby;
        if (other == 0 || (other != vars->owner && !ROCKET_PASSES(other->oclass))) {
            spawn_explosion(moby, vars, 0, 5.0f, 10.0f, 20, 5, 16, 7.0f, 4.0f, 1.0f, 1.0f, 0, 15.0f, 1, 1, -1, 0);
            DeleteMoby(moby);
            return;
        }
    } else if (coll_sphere(1.5f, &moby->pos, 0, moby) != 0) {
        Moby *other = gemlik_coll_hit_moby;
        if (other == 0 || (other != vars->owner && !ROCKET_PASSES(other->oclass))) {
            spawn_explosion(moby, vars, 0, 5.0f, 10.0f, 20, 5, 16, 7.0f, 4.0f, 1.0f, 1.0f, 0, 15.0f, 1, 1, -1, 0);
            DeleteMoby(moby);
            return;
        }
    }
    if (fast_dec_timer(&vars->timer) != 0 || (moby->visible == 0 && vars->owner != 0 && vars->owner->visible != 0)) {
        DeleteMoby(moby);
    }
}

/* The mine (MOBY_CLASS_STARFIGHTER_MINE). Its flags do not have MOBY_HAS_BLOCKS, so only this file reads info. */
typedef struct StarfighterMineVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Vec4f velocity; /* 0x60 per frame */
    s32 timer; /* 0x70 frames until it may go away */
    Moby *owner; /* 0x74 */
} StarfighterMineVars;

#define MINE_TICKS 360

/* Puts a mine of the starfighter at `pos`, with a velocity per frame. */
Moby *spawn_mine_83_projectile(Moby *owner, void *pos, void *velocity) {
    Moby *moby = CreateMoby(MOBY_CLASS_STARFIGHTER_MINE);
    if (moby != 0) {
        StarfighterMineVars *vars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        moby->command = 0;
        moby->scale = moby->pclass->scale * 0.1f;
        vars = (StarfighterMineVars *)moby->pvars;
        qcopy(&moby->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->owner = owner;
        vars->info.weight = 0;
        vars->info.health = 20.0f;
        vars->info.max_health = 20;
        vars->info.aim_height = 0.5f;
        vars->info.wrench_sound = 1;
        vars->timer = scale_ticks(MINE_TICKS);
        if (moby->next_seq != 1) {
            MobyBlendAnimation(moby, 1, 0, 10);
        }
        moby_build_matrix(moby);
        copy_hero_light(moby);
    }
    return moby;
}

extern int coll_sphere_r(void *, float, int, void *) __asm__("func_L00_001F10E0");
extern float frame_scale_r __asm__("D_0015EE60") MACRO_ADDR;
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;

#define MINE_SHOT_DOWN 0x2000 /* beside the results of the collision tests */

/* The mine grows to twice the size of its class and drifts. Within 60 m of the hero's jet it is drawn to it, the more
   the nearer. More than 8 m away from the starfighter it explodes when it touches something or is hit for 20 health;
   touched, it does 16 damage within 4 m. After its time it goes away as soon as it is out of the picture.
   BUG: in its first 10 ticks it works out a push away from the starfighter and does not use it. */
void update_level_13_mine_83_projectile(Moby *moby) {
    Vec4 way;
    HitInfo hit;
    StarfighterMineVars *vars = (StarfighterMineVars *)moby->pvars;
    Hero *hero;
    Moby *owner;
    HitMessage *message;
    Moby *touched;
    float rate;
    float class_scale;
    float scale;
    float distance;
    float pull;
    int ticks;
    int hits;

    rate = frame_scale_r * 0.1f;
    class_scale = moby->pclass->scale;
    scale = moby->scale;
    scale = scale + ((class_scale + class_scale) - scale) * rate;
    moby->scale = scale;

    if (moby->anim_flags & MOBY_ANIM_LOOPED) {
        if (moby->seq != 2 && moby->next_seq != 2) {
            MobyBlendAnimation(moby, 2, 0, 10);
        }
    }

    hero = &g_hero;
    if (hero->ship_moby != 0) {
        distance = fast_vec_dist(&moby->pos, &hero->ship_moby->pos);
        if (distance < 60.0f && moby->visible != 0) {
            pull = 1.0f - distance / 60.0f;
            if (1.0f < pull) {
                pull = 1.0f;
            }
            pull = pull * (g_frame_time_r * 1.5f);
            FastVecSub(&way, &hero->ship_moby->pos, &moby->pos);
            vec_scale_to_length(&way, &way, pull);
            FastVecAdd(&vars->velocity, &vars->velocity, &way);
        }
    }

    ticks = scale_ticks(MINE_TICKS);
    if (vars->timer < ticks - 9) {
        FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
        FastVecScale(&vars->velocity, &vars->velocity, 0.945f);
    } else {
        FastVecSub(&way, &moby->pos, &vars->owner->pos);
        vec_scale_to_length(&way, &way, g_frame_time_r * 20.0f);
        FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    }

    if (IS_NEAR_LEVEL_EDGE(moby->pos, 2.0f, 1021.0f)) {
        DeleteMoby(moby);
        return;
    }

    owner = vars->owner;
    if (owner != 0 && owner->state != MOBY_FREE && owner->state != MOBY_DELETED &&
        8.0f < fast_vec_dist(&moby->pos, &owner->pos)) {
        make_hit_descriptor(&hit, moby, HIT_FROM_MOBY | HIT_BREAKS_METAL, 16.0f, &vars->velocity);
        qcopy(&way, &moby->pos);
        way.f[2] = way.f[2] + 0.75f;
        hits = coll_sphere_mobys(1.7f, &way, COLL_BOTH_SIDES, moby, &hit);
        hits |= coll_sphere_r(&way, 1.7f, COLL_MOVES, moby);
        message = MobyGetHitMessage(moby, -1, 0);
        if (message != 0) {
            vars->info.health = vars->info.health - message->damage;
            if (vars->info.health <= 0.0f) {
                hits |= MINE_SHOT_DOWN;
                gemlik_coll_hit.moby = 0;
            }
        }
        touched = (Moby *)gemlik_coll_hit.moby;
        if (touched != 0) {
            short touched_class = touched->oclass;
            if (MINE_PASSES(touched_class)) {
                hits = 0;
            }
        }
        if (hits != 0) {
            if (moby->visible != 0) {
                if ((hits & MINE_SHOT_DOWN) != 0) {
                    spawn_explosion(moby, &vars->velocity, 0, 0.0f, 0.0f, 5, 2, 7, 0.0f, 0.0f, 0.0f, 1.0f, 3, 0.0f, 1,
                                    1, -1, 0);
                } else {
                    spawn_explosion(moby, &vars->velocity, 0, 4.0f, 16.0f, 20, 5, 16, 7.0f, 4.0f, 1.0f, 1.0f, 0, 15.0f,
                                    1, 1, -1, 0);
                }
            }
            DeleteMoby(moby);
            return;
        }
    }

    if (fast_dec_timer(&vars->timer) != 0) {
        if (moby->visible == 0) {
            DeleteMoby(moby);
        }
    }
}

/* ---- The Blarg fighter that hovers over the ground ---- */

/* Moby.state */
enum HoverFighterState {
    HOVER_FIGHTER_STARTS = 0,
    HOVER_FIGHTER_STATE_1 = 1, /* nothing sets this one or 3 */
    HOVER_FIGHTER_WAITS = 2,
    HOVER_FIGHTER_STATE_3 = 3,
    HOVER_FIGHTER_ATTACKS = 4,
    HOVER_FIGHTER_HIDES = 5, /* until the target is near; nothing here makes it invisible */
    HOVER_FIGHTER_COMES = 6, /* on its way to the place it attacks from; see the BUG there */
    HOVER_FIGHTER_IS_HURT = 7,
    HOVER_FIGHTER_EXPLODES = 8
};

/* Moby.command in HOVER_FIGHTER_ATTACKS: the animation with that number plays */
enum HoverFighterStep {
    HOVER_STEP_RESTARTS = 0,
    HOVER_STEP_HATCH_OPENS = 1, /* two doors under it go to the sides */
    HOVER_STEP_RACK_LOWERS = 2, /* the rockets hang on it */
    HOVER_STEP_FIRES = 3, /* a rocket each second, from both sides in turn */
    HOVER_STEP_RACK_RISES = 4,
    HOVER_STEP_LOOKS = 5, /* fires again when the target is back */
    HOVER_STEP_HATCH_CLOSES = 6
};
#define HOVER_ANIM_HURT 7

/* The Blarg fighter that hovers with two rockets on it (MOBY_CLASS_BLARG_SPACE_FIGHTER_101) */
typedef struct HoverFighterVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    TargetLock lock; /* 0x70 LOCK_NONE also when it cannot reach or see the target */
    Vec4 home; /* 0xC0 */
    s32 area_path; /* 0xD0 in gemlik_paths: it attacks who is inside */
    s32 place_cuboid; /* 0xD4 it comes to there first, -1 none */
    f32 range; /* 0xD8 how far away it finds a target */
    f32 yaw_speed; /* 0xDC */
    u8 pad_E0[8];
    s32 shot_timer; /* 0xE8 */
    f32 shot_range; /* 0xEC 5 m more with each rocket, up to the target */
    f32 speed; /* 0xF0 to its place */
    s32 fires_left; /* 0xF4 the next one is left_rocket */
    Moby *left_rocket; /* 0xF8 on joint 1 */
    Moby *right_rocket; /* 0xFC on joint 0 */
    f32 bob_angle; /* 0x100 */
    f32 bob_height; /* 0x104 */
    f32 sway_x; /* 0x108 angles */
    f32 sway_y; /* 0x10C */
    s32 sound; /* 0x110 -1 none */
} HoverFighterVars;

extern void update_hovering_rocket_attacker_common(Moby *);
extern float ApproachWithVelocity_v(float *, float, float *, float, float, float) __asm__("func_00214D88");
extern float hovering_rocket_attacker_launch_vector_speed SDATA(hovering_rocket_attacker_launch_vector_speed); /* 30 */

/* The Blarg fighter that hovers. It waits until a target is near and in its area, flies to its place if it has one,
   then fires a rocket each second and stops when the target is away. */
void hover_fighter_update(Moby *m) {
    Moby *moby = m;
    HoverFighterVars *vars;
    Moby *target;
    char pos[16];
    char shot_velocity[16];
    float zero;
    float distance;
    float yaw;
    Vec4f *moby_pos;
    Vec4f *moby_pos_2;
    float *moby_yaw;
    float *moby_yaw_2;
    char *velocity;
    int state;

    vars = (HoverFighterVars *)moby->pvars;
    update_hovering_rocket_attacker_common(moby);
    target = vars->lock.moby;
    state = moby->state;
    if ((unsigned)state > HOVER_FIGHTER_EXPLODES) {
        return;
    }
    switch (state) {
        case HOVER_FIGHTER_STARTS:
            qcopy(&vars->home, &moby->pos);
            moby->flags |= MOBY_TAKES_HITS | MOBY_IS_TARGET;
            vars->info.health = 4.0f;
            vars->info.max_health = 4;
            vars->info.weight = 3;
            vars->shot_range = 15.0f;
            vars->info.look_range = 50;
            vars->info.look_height = 0;
            moby->draw_dist = 255;
            moby->pos.z = moby->pos.z + 1.0f;
            if (moby->next_seq) {
                MobyBlendAnimation(moby, 0, 0, 10);
            }
            moby->command = HOVER_STEP_RESTARTS;
            vars->right_rocket = create_attached_rocket(moby, 0);
            vars->left_rocket = create_attached_rocket(moby, 1);
            if (vars->place_cuboid != -1) {
                moby->state = HOVER_FIGHTER_HIDES;
            } else {
                moby->state = HOVER_FIGHTER_WAITS;
            }
            vars->bob_angle = random_angle_radians();
            vars->sway_x = random_angle_radians();
            vars->sway_y = random_angle_radians();
            vars->sound = -1;
            return;
        case HOVER_FIGHTER_HIDES:
            if (vars->lock.result == LOCK_NONE) {
                return;
            }
            moby->command = HOVER_STEP_RESTARTS;
            moby->state = HOVER_FIGHTER_COMES;
            return;
        case HOVER_FIGHTER_COMES: {
            int cuboid = vars->place_cuboid;
            moby_pos = &moby->pos;
            zero = 0.0f;
            distance = fast_vec_dist(moby_pos, &gemlik_cuboids[cuboid].pos);
        }
            FastVecSub(pos, &gemlik_cuboids[vars->place_cuboid].pos, moby_pos);
            ApproachWithVelocity_v(&zero, distance, &vars->speed, g_frame_time_sq * 10.0f, g_frame_time_sq * 10.0f,
                                   g_frame_time * 20.0f);
            vec_scale_to_length(pos, pos, vars->speed);
            /* BUG: update_hovering_rocket_attacker_common puts x and y back to `home` each frame, so it only goes up or
               down here. It never arrives at a place that is more than about a metre to the side of its home. */
            FastVecAdd(moby_pos, moby_pos, pos);
            if (!(distance < 0.1f)) {
                return;
            }
            if (!(vars->speed < 0.01f)) {
                return;
            }
            if (moby->next_seq) {
                MobyBlendAnimation(moby, 0, 0, 10);
            }
            moby->command = HOVER_STEP_RESTARTS;
            moby->state = HOVER_FIGHTER_WAITS;
            return;
        case HOVER_FIGHTER_WAITS:
            moby_yaw = &moby->rot.z;
            yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            SteerAngleWithVelocity(moby_yaw, &vars->yaw_speed, yaw, g_frame_time_sq * DEG(270),
                                   g_frame_time_sq * DEG(270), g_frame_time * DEG(580));
            if (vars->lock.result == LOCK_NONE) {
                return;
            }
            vars->shot_range = 15.0f;
            moby->command = HOVER_STEP_HATCH_OPENS;
            if (moby->next_seq != HOVER_STEP_HATCH_OPENS) {
                MobyBlendAnimation(moby, HOVER_STEP_HATCH_OPENS, 0, 0);
            }
            moby->state = HOVER_FIGHTER_ATTACKS;
            return;
        case HOVER_FIGHTER_ATTACKS:
            moby_yaw_2 = &moby->rot.z;
            yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            SteerAngleWithVelocity(moby_yaw_2, &vars->yaw_speed, yaw, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(1440), g_frame_time * DEG(360));
            switch (moby->command) {
                case HOVER_STEP_HATCH_OPENS:
                    if (!(moby->anim_flags & MOBY_ANIM_LOOPED)) {
                        return;
                    }
                    moby->command = HOVER_STEP_RACK_LOWERS;
                    if (moby->next_seq != HOVER_STEP_RACK_LOWERS) {
                        MobyBlendAnimation(moby, HOVER_STEP_RACK_LOWERS, 0, 2);
                    }
                    vars->shot_timer = 0;
                    return;
                case HOVER_STEP_RACK_LOWERS:
                    if (!(moby->anim_flags & MOBY_ANIM_LOOPED)) {
                        return;
                    }
                    moby->command = HOVER_STEP_FIRES;
                    if (moby->next_seq != HOVER_STEP_FIRES) {
                        MobyBlendAnimation(moby, HOVER_STEP_FIRES, 0, 2);
                    }
                    return;
                case HOVER_STEP_FIRES:
                    if (fast_dec_timer(&vars->shot_timer) != 0) {
                        vars->shot_timer = scale_ticks(60);
                        if (vars->fires_left) {
                            moby_point_position(moby, 1, pos);
                        } else {
                            moby_point_position(moby, 0, pos);
                        }
                        velocity = shot_velocity;
                        FastVecSub(velocity, &target->pos, pos);
                        vec_scale_to_length(velocity, velocity,
                                            hovering_rocket_attacker_launch_vector_speed * g_frame_time);
                        if (vars->fires_left != 0) {
                            if (vars->left_rocket) {
                                launch_attached_rocket(vars->left_rocket, velocity, target, vars->shot_range);
                                Moby_PlaySound(0, 0, (int)moby);
                            }
                            vars->left_rocket = create_attached_rocket(moby, 1);
                            vars->fires_left = 0;
                        } else {
                            if (vars->right_rocket) {
                                launch_attached_rocket(vars->right_rocket, velocity, target, vars->shot_range);
                                Moby_PlaySound(0, 0, (int)moby);
                            }
                            vars->right_rocket = create_attached_rocket(moby, 0);
                            vars->fires_left = 1;
                        }
                        vars->shot_range = vars->shot_range + 5.0f;
                        moby_pos_2 = &moby->pos;
                        distance = vec_distance_xy(moby_pos_2, &target->pos);
                        if (distance < vars->shot_range) {
                            vars->shot_range = vec_distance_xy(moby_pos_2, &target->pos);
                        }
                    }
                    if (vars->lock.result != LOCK_NONE) {
                        return;
                    }
                    if (moby->next_seq != HOVER_STEP_RACK_RISES) {
                        MobyBlendAnimation(moby, HOVER_STEP_RACK_RISES, 0, 2);
                    }
                    moby->command = HOVER_STEP_RACK_RISES;
                    return;
                case HOVER_STEP_RACK_RISES:
                    if (!(moby->anim_flags & MOBY_ANIM_LOOPED)) {
                        return;
                    }
                    moby->command = HOVER_STEP_LOOKS;
                    if (moby->next_seq != HOVER_STEP_LOOKS) {
                        MobyBlendAnimation(moby, HOVER_STEP_LOOKS, 0, 2);
                    }
                    return;
                case HOVER_STEP_LOOKS:
                    if (vars->lock.result == LOCK_NONE) {
                        if (moby->next_seq != HOVER_STEP_HATCH_CLOSES) {
                            MobyBlendAnimation(moby, HOVER_STEP_HATCH_CLOSES, 0, 2);
                        }
                        moby->command = HOVER_STEP_HATCH_CLOSES;
                        return;
                    }
                    moby->command = HOVER_STEP_RACK_LOWERS;
                    if (moby->next_seq != HOVER_STEP_RACK_LOWERS) {
                        MobyBlendAnimation(moby, HOVER_STEP_RACK_LOWERS, 0, 2);
                    }
                    return;
                case HOVER_STEP_HATCH_CLOSES:
                    if (!(moby->anim_flags & MOBY_ANIM_LOOPED)) {
                        return;
                    }
                    if (vars->lock.result != LOCK_NONE) {
                        moby->command = HOVER_STEP_HATCH_OPENS;
                        if (moby->next_seq != HOVER_STEP_HATCH_OPENS) {
                            MobyBlendAnimation(moby, HOVER_STEP_HATCH_OPENS, 0, 2);
                        }
                        return;
                    }
                    if (moby->next_seq) {
                        MobyBlendAnimation(moby, 0, 0, 2);
                    }
                    moby->state = HOVER_FIGHTER_WAITS;
                    moby->command = HOVER_STEP_RESTARTS;
                    return;
                case HOVER_STEP_RESTARTS:
                    moby->command = HOVER_STEP_HATCH_OPENS;
                    if (moby->next_seq != HOVER_STEP_HATCH_OPENS) {
                        MobyBlendAnimation(moby, HOVER_STEP_HATCH_OPENS, 0, 2);
                    }
                    return;
                default:
                    return;
            }
        case HOVER_FIGHTER_EXPLODES:
            clear_vector(pos);
            spawn_explosion(moby, pos, &moby->pos, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, 2, 15.0f, 1, 1, -1,
                            0);
            if (vars->left_rocket) {
                DeleteMoby(vars->left_rocket);
            }
            if (vars->right_rocket) {
                DeleteMoby(vars->right_rocket);
            }
            DeleteMoby(moby);
            return;
        case HOVER_FIGHTER_IS_HURT:
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED)) {
                return;
            }
            if (moby->next_seq != moby->command) {
                MobyBlendAnimation(moby, moby->command, 0, 10);
            }
            moby->state = HOVER_FIGHTER_ATTACKS;
            return;
        case HOVER_FIGHTER_STATE_1:
        case HOVER_FIGHTER_STATE_3:
        default:
            return;
    }
}

extern int gemlik_frame_count_r __asm__("D_L13_0015F6B0") MACRO_ADDR;
extern float hover_fighter_scale SDATA(hover_fighter_scale); /* 0.75: the size of the fighter that hovers */

/* The part of hover_fighter_update that is the same in every state: the sound, the bobbing and swaying, the
   two jets of sparks below it, hits, and the search for a target. Its own rockets cannot hurt it. */
void update_hovering_rocket_attacker_common(Moby *moby) {
    Moby *m = moby;
    HoverFighterVars *vars;
    HitMessage *message;
    int response;
    int result;
    int found;
    float damage;
    float down;
    float speed;
    char jet_1[16];
    char jet_2[16];
    char spark_velocity[16];
    float way[4];

    vars = (HoverFighterVars *)m->pvars;
    if (m->state == HOVER_FIGHTER_STARTS) {
        return;
    }
    if (vars->sound == -1 || voice_is_playing(m, vars->sound) == 0) {
        vars->sound = -1;
        vars->sound = Moby_PlaySound(1, VOICE_LOOPS, (int)m);
    }
    bob_moby(0.5f, g_frame_time_r * DEG(80), m, &vars->bob_angle, &vars->bob_height);
    wobble_moby(m, &vars->sway_x, &vars->sway_y, DEG(6), g_frame_time_r * DEG(18), g_frame_time_r * DEG(21));
    m->pos.x = vars->home.f[0] + FastSin(vars->sway_x);
    m->pos.y = vars->home.f[1] + FastSin(vars->sway_y);
    *(Quad *)way = 0;
    speed = random_float_between(4.5f, 5.5f);
    down = -(speed * g_frame_time_r);
    way[2] = down;
    *(Quad *)spark_velocity = *(Quad *)way;
    moby_point_position(m, 2, jet_1);
    moby_point_position(m, 3, jet_2);
    if (gemlik_frame_count_r & 1) {
        spawn_growing_spark_particle(jet_1, spark_velocity, 0xCF0000FF, 0x0000CF,
                                     scale_ticks(random_int_between(18, 22)), 50, -10, 1);
        spawn_growing_spark_particle(jet_2, spark_velocity, 0xCF0000FF, 0x0000CF,
                                     scale_ticks(random_int_between(18, 22)), 50, -10, 1);
    } else {
        spawn_growing_spark_particle(jet_1, spark_velocity, 0x6000FFFF, 0x000080,
                                     scale_ticks(random_int_between(20, 24)), 100, -10, 1);
        spawn_growing_spark_particle(jet_2, spark_velocity, 0x6000FFFF, 0x000080,
                                     scale_ticks(random_int_between(20, 24)), 100, -10, 1);
    }
    {
        int size = random_int_between(10, 25);
        int life = random_int_between(10, 15);
        spawn_growing_spark_particle(jet_1, spark_velocity, 0xEFFF7F4F, 0xFF0000, scale_ticks(life), size, -size, 1);
        size = random_int_between(10, 25);
        life = random_int_between(10, 15);
        spawn_growing_spark_particle(jet_2, spark_velocity, 0xEFFF7F4F, 0xFF0000, scale_ticks(life), size, -size, 1);
    }
    m->scale = m->pclass->scale * hover_fighter_scale;

    damage = 0.0f;
    message = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, message, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (message != 0) {
        Moby *source = (Moby *)message->source;
        if (source != 0 && source->oclass == MOBY_CLASS_ROCKET_1233) {
            result = HIT_RESULT_NONE;
            damage = 0.0f;
        }
    }
    if (result != HIT_RESULT_NONE) {
        vars->info.health = vars->info.health - damage;
        if (m->next_seq != HOVER_ANIM_HURT) {
            MobyBlendAnimation(m, HOVER_ANIM_HURT, 0, 5);
        }
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        } else {
            m->state = HOVER_FIGHTER_IS_HURT;
        }
        switch (response) {
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->color_fade.color[0] = 250;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
                vars->color_fade.color[0] = 120;
                break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                SetDeathBits(m, 0, -1);
                m->state = HOVER_FIGHTER_EXPLODES;
                vars->color_fade.color[0] = 240;
                break;
            case HIT_NOTHING:
            case HIT_IGNORED:
            default:
                break;
        }
        StartColorFade(m, &vars->color_fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->color_fade);

    if (m->state == HOVER_FIGHTER_ATTACKS) {
        vars->range = 50.0f;
    } else {
        vars->range = 40.0f;
    }
    {
        LevelPath *area = (LevelPath *)gemlik_paths[vars->area_path];
        found = FindNearestEligibleMoby(vars->range, m, &vars->lock, 0, 0, area->points, area->count);
    }
    if (found != LOCK_NONE) {
        if (vars->range < vec_distance_xy(&m->pos, &vars->lock.pos) ||
            8.0f < absolute_float(m->pos.z - vars->lock.pos.f[2])) {
            vars->lock.result = LOCK_NONE;
        } else if (m->state != HOVER_FIGHTER_HIDES &&
                   coll_line(&m->pos, &g_hero.motion.body_center, COLL_NO_SHAPES, m, 0) != 0) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
}

/* ---- The Blarg fighters that protect the starfighter ---- */

/* Moby.state */
enum EscortState {
    ESCORT_STARTS = 0,
    ESCORT_WAITS = 1, /* hidden, until the starfighter puts up its shield */
    ESCORT_FIGHTS = 2,
    ESCORT_IS_SHOT_DOWN = 3,
    ESCORT_IS_GONE = 4 /* until the starfighter is in another stage than STAGE_SHIELD: then it can come again */
};

/* Moby.command in ESCORT_FIGHTS */
enum EscortStep {
    ESCORT_FOLLOWS = 0,
    ESCORT_FIRES = 1, /* only STARFIGHTER_MAX_FIGHTERS_FIRING of them at a time */
    ESCORT_PAUSES = 2
};

/* A Blarg fighter that protects the starfighter in STAGE_SHIELD (MOBY_CLASS_STARFIGHTER_ESCORT). Eight are
   placed, each with its own path of 300 points. */
typedef struct EscortVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Vec4 velocity; /* 0x70 per frame */
    u8 pad_80[4];
    f32 pitch_speed; /* 0x84 */
    f32 yaw_speed; /* 0x88 */
    u8 pad_8C[4];
    Vec4A start_pos; /* 0x90 only written */
    s32 path; /* 0xA0 in gemlik_paths, -1 none */
    s32 shot_timer; /* 0xA4 */
    s32 unseen_frames; /* 0xA8 counted while it fights out of the picture; it stops firing at once then, not after 20 */
    f32 aim_spread; /* 0xAC 1 when it starts to fire, then less: how far beside the target it aims */
    f32 aim_angle; /* 0xB0 */
    s16 point; /* 0xB4 of its path: the one it flies to */
    s16 last_point; /* 0xB6 the one it comes from */
    s32 timer; /* 0xB8 of the EscortStep */
    s32 starfighter; /* 0xBC in umbris_mobys, -1 none */
    u8 pad_C0[12];
    f32 speed; /* 0xCC per frame */
    s8 direction; /* 0xD0 1 or -1: which way it goes along its path */
    s16 turn_timer; /* 0xD2 slows it down before it turns round, every 10 frames */
    s32 engine_sound; /* 0xD4 -1 none */
} EscortVars;

/* Takes the hits on an escort: it flashes and is pushed a little, or at no health goes to ESCORT_IS_SHOT_DOWN. */
void process_blarg_space_fighter_damage(Moby *moby, EscortVars *vars, float *health) {
    if (moby->state != ESCORT_IS_SHOT_DOWN) {
        int result;
        float push[4];
        HitMessage *hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        switch (ComputeHitResponse(moby, hit, health, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET)) {
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                *health = 0;
                break;
            case HIT_NOTHING:
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
            case HIT_IGNORED:
                break;
        }
        if (result >= HIT_RESULT_HIT) {
            if (*health <= hit->damage) {
                *health = 0;
                moby->flags &= ~MOBY_IS_TARGET;
                vars->color_fade.color[0] = 120;
                StartColorFade(moby, &vars->color_fade);
                moby->state = ESCORT_IS_SHOT_DOWN;
            } else {
                *health = *health - hit->damage;
                vars->color_fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->color_fade);
                vec_scale_to_length(push, &hit->push, 0.1f);
                FastVecAdd(&moby->pos, &moby->pos, push);
                random_vector(push, -0.1f, 0.1f);
                FastVecAdd(&moby->pos, &moby->pos, push);
            }
            moby->hit_slot = MOBY_NO_HIT;
        } else {
            moby->hit_slot = MOBY_NO_HIT;
        }
    }
    StepColorFade(moby, &vars->color_fade);
}

/* Turns an escort towards a yaw and a pitch. It rolls against the turn, up to 90 degrees, and then slowly back. */
void steer_blarg_space_fighter(Moby *moby, EscortVars *vars, float yaw, float pitch) {
    float rest;
    float roll;
    MobySpringTurn(moby, &vars->yaw_speed, yaw, g_frame_time_sq * DEG(1440), g_frame_time_sq * DEG(360),
                   g_frame_time * DEG(1440));
    moby->rot.y = SpringTurn(&vars->pitch_speed, moby->rot.y, pitch, g_frame_time_sq * DEG(1440),
                             g_frame_time_sq * DEG(360), g_frame_time * DEG(1440));
    rest = (DEG(90) - absolute_float(moby->rot.x)) / DEG(90);
    roll = moby->rot.x + -vars->yaw_speed * rest;
    moby->rot.x = roll;
    if (DEG(90) < roll) {
        moby->rot.x = DEG(90);
    }
    if (moby->rot.x < -DEG(90)) {
        moby->rot.x = -DEG(90);
    }
    moby->rot.x = moby->rot.x * 0.98f;
    normalize_angle(moby->rot.x); /* BUG: the result is not used */
}

/* The number of the point of a closed path that is nearest to `target` metres from `pos`. It looks from `start` on in
   both directions, and points far along the path from there count as further away. */
int select_blarg_space_fighter_path_point_by_distance(void *pos, LevelPath *path, int start, float target) {
    int best = start;
    int i = 0;
    float best_distance = 1e11f;
    while (i < path->count / 2) {
        int point = (start + i) % path->count;
        float distance = fast_vec_dist(&path->points[point], pos);
        float cost = absolute_float(distance - target) + IntToFloat(i) * 0.4f;
        if (cost < best_distance + IntToFloat(i) * 0.1f) {
            best_distance = distance;
            best = point;
        }
        point = (path->count + start - i) % path->count;
        distance = fast_vec_dist(&path->points[point], pos);
        cost = absolute_float(distance - target) + IntToFloat(i) * 0.4f;
        if (cost < best_distance) {
            best_distance = distance;
            best = point;
        }
        i++;
    }
    return best;
}

/* Moves an escort one step along its path and, with `aim`, turns it to the hero. Its direction goes over from that of
   one piece of the path to the next on the way. Returns 1 when it came to the end of the path and starts again. */
int advance_blarg_space_fighter_along_path(Moby *moby, EscortVars *vars, int aim) {
    LevelPath *path = (LevelPath *)gemlik_paths[vars->path];
    float done, length, left, blend;
    int wrapped = 0;
    float way[4];
    done = fast_vec_dist(&path->points[vars->last_point], &moby->pos);
    length = fast_vec_dist(&path->points[vars->last_point], &path->points[vars->point]);
    left = length - done;
    if ((0.0f <= left && left < vars->speed) || length < vars->speed) {
        vars->last_point = vars->point;
        vars->point = vars->point + vars->direction;
        if (vars->point >= path->count) {
            vars->point = 0;
            wrapped = 1;
        }
        if (vars->point < 0) {
            wrapped = 1;
            vars->point = path->count - 1;
        }
        blend = 0.0f;
    } else {
        blend = done / length;
    }
    if (blend < 0.05f) {
        blend = 0.05f;
    }
    if (1.0f < blend) {
        blend = 1.0f;
    }
    FastVecScale(&vars->velocity, &vars->velocity, 1.0f - blend);
    FastVecSub(way, &path->points[vars->point], &moby->pos);
    vec_scale_to_length(way, way, vars->speed);
    FastVecScale(way, way, blend);
    FastVecAdd(&vars->velocity, &vars->velocity, way);
    vec_scale_to_length(&vars->velocity, &vars->velocity, vars->speed);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    if (aim != 0) {
        float yaw = fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y);
        steer_blarg_space_fighter(
            moby, vars, yaw,
            -fast_atan2(vec_distance_xy(&moby->pos, &g_hero.motion.pos), g_hero.motion.pos.f[2] - moby->pos.z));
    }
    return wrapped;
}

/* Where the hero's jet will be after `frames` frames at its speed, with the turn of the stick added; without a jet,
   where the hero is. */
void predict_hero_vehicle_position(void *out, float frames) {
    Hero *hero = &g_hero;
    if (hero->ship_moby == 0) {
        qcopy(out, &hero->motion.pos);
    } else {
        FighterJetVars *jet = (FighterJetVars *)hero->ship_moby->pvars;
        float yaw = FastAddRots(hero->ship_moby->rot.z, jet->turn_x_speed);
        float pitch = FastAddRots(hero->ship_moby->rot.y, jet->turn_y_speed);
        BuildSphericalOffset(out, frames * jet->speed, yaw, -pitch);
        FastVecAdd(out, out, &hero->ship_moby->pos);
    }
}
extern Moby *gemlik_mobys MACRO_ADDR; /* umbris_mobys */

/* Chooses which way an escort goes along its path and how fast, then moves it. It wants to be at a point of the path
   that is 30 m or more from the middle between the starfighter and the jet (or from what is there of the two), and
   takes the shorter way round. To turn round it first slows down; the further the point is, the faster it flies.
   Returns what advance_blarg_space_fighter_along_path does, 0 without a path.
   KEPT: the jumps to the end. */
int update_blarg_space_fighter_path_following(Moby *moby, EscortVars *vars, int aim) {
    LevelPath *path = (LevelPath *)gemlik_paths[vars->path];
    Moby *boss;
    Moby *ship;
    int result = 0;
    int point_count;
    int forward;
    int goal;
    int index;
    int direction;
    int tries;
    int direct;
    int around;
    float forward_distance;
    float backward_distance;
    float goal_distance;
    float distance;
    float speed;
    float top_speed;
    float place[4] __attribute__((aligned(16)));
    float ahead[4] __attribute__((aligned(16)));
    float behind[4] __attribute__((aligned(16)));

    if (path == 0) {
        goto done;
    }
    ship = g_hero.ship_moby;
    if (ship != 0 && ship->oclass == MOBY_CLASS_FIGHTER_JET_69) {
        if (vars->starfighter != -1 && (boss = &gemlik_mobys[vars->starfighter]) != 0 && boss->state != MOBY_FREE &&
            boss->state != MOBY_DELETED) {
            FastVecSub(place, &ship->pos, &boss->pos);
            FastVecScale(place, place, 0.5f);
            clamp_vec_length(place, place, 100.0f);
            FastVecAdd(place, place, &boss->pos);
        } else {
            predict_hero_vehicle_position(place, 140.0f);
        }
    } else {
        if (vars->starfighter == -1 || (boss = &gemlik_mobys[vars->starfighter]) == 0 || boss->state == MOBY_FREE ||
            boss->state == MOBY_DELETED) {
            qcopy(place, &g_hero.motion.pos);
        } else {
            qcopy(place, &boss->pos);
        }
    }

    /* The point of the path nearest to that place; it starts five points from there, on the side farther
       from the hero. */
    goal = select_blarg_space_fighter_path_point_by_distance(place, path, vars->point, 0.0f);
    forward = goal + 5;
    point_count = path->count;
    if (forward >= point_count) {
        forward -= point_count;
    }
    qcopy(ahead, &path->points[forward]);
    goal = goal - 5;
    forward_distance = fast_vec_dist(ahead, &g_hero.motion.pos);
    if (goal < 0) {
        goal += path->count;
    }
    qcopy(behind, &path->points[goal]);
    backward_distance = fast_vec_dist(behind, &g_hero.motion.pos);
    if (backward_distance < forward_distance) {
        goal = forward;
        direction = 1;
    } else {
        direction = -1;
        if (!(forward_distance < backward_distance) && vars->direction == 1) {
            goal = forward;
            direction = 1;
        }
    }
    /* BUG: going backwards, the number can get below 0, and then it reads in front of the path. */
    index = goal;
    tries = 0;
    while (fast_vec_dist(place, &path->points[index]) < 30.0f && tries < path->count) {
        index = (index + direction) % path->count;
        tries++;
    }

    goal = vars->point;
    if (goal < index) {
        direct = index - goal;
        around = path->count - index + goal;
        direction = direct < around ? 1 : -1;
    } else {
        direct = goal - index;
        around = path->count - goal + index;
        direction = direct < around ? -1 : 1;
    }
    goal_distance = fast_vec_dist(&moby->pos, &path->points[index]);
    if (direction != vars->direction) {
        if (FastDecTimer(&vars->turn_timer) != 0) {
            float slower = frame_scale * -0.04000002f + 1.0f;
            vars->turn_timer = 10;
            vars->speed = vars->speed * slower;
            distance = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
            if ((vars->speed < frame_scale * 0.1f) | (moby->visible == 0) | (distance < 40.0f)) {
                short point = vars->point;
                vars->direction = direction;
                vars->point = vars->last_point;
                vars->last_point = point;
            }
            goto update_path;
        }
    }
    if (direction != vars->direction) {
        goto update_path;
    }
    top_speed = g_frame_time * 100.0f;
    speed = vars->speed;
    speed = speed + (goal_distance / 60.0f - speed) * (frame_scale * 0.07f);
    vars->speed = speed;
    if (top_speed < speed) {
        vars->speed = top_speed;
    }
update_path:
    result = advance_blarg_space_fighter_along_path(moby, vars, aim);
done:
    return result;
}
typedef float AlignedVec[4] __attribute__((aligned(16)));

extern char blarg_space_fighter_missing_path_debug_format[];
/* The part of a frame that the processor and the drawing took: 1 is a whole frame. */
extern float gemlik_cpu_frame_load MACRO_ADDR;
extern float gemlik_draw_frame_load MACRO_ADDR;

#define STARFIGHTER_OF(vars) (&gemlik_mobys[(vars)->starfighter])

/* An escort. When the starfighter puts up its shield, it comes from the point of its path nearest to 40 m behind the
   camera and follows the fight. While it is in the picture and the jet within 110 m it fires, for up to 10 seconds,
   at where the jet will be, first beside it and then nearer and nearer. Shot down, it drops health (6 of 10), ammo (1
   of 10) or nothing, and takes one from StarfighterVars.fighters_left. */
void blarg_space_fighter_update(Moby *moby) {
    EscortVars *vars;
    Moby *ship;
    FighterJetVars *jet = 0;
    int near = 0;
    LevelPath *path;
    float target[4];
    float way[4];
    float muzzle[4];
    float lead_way[4];

    vars = (EscortVars *)moby->pvars;
    ship = g_hero.ship_moby;
    path = 0;
    if (vars->path != -1) {
        path = (LevelPath *)gemlik_paths[vars->path];
    }
    switch (moby->state) {
        case ESCORT_STARTS:
            if (moby->update_dist == 0 && moby->draw_dist == 0) {
                DeleteMoby(moby);
                return;
            }
            if (path == 0) {
                STUB_printf(blarg_space_fighter_missing_path_debug_format, (s16)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            {
                int number = vars->path;
                qcopy(&moby->pos, ((LevelPath *)gemlik_paths[number])->points);
                vars->point = 1;
                vars->last_point = ((LevelPath *)gemlik_paths[number])->count - 1;
            }
            qcopy(&vars->start_pos, &path->points[1]);
            qcopy(&moby->pos, &vars->start_pos);
            vars->unseen_frames = scale_ticks(20) + 5;
            moby->update_dist = 255;
            moby->draw_dist = 255;
            moby->state = ESCORT_WAITS;
            moby->command = ESCORT_FOLLOWS;
            moby->flags = (moby->flags | MOBY_HIDDEN) & (0xFFFF & ~MOBY_IS_TARGET);
            moby->collision = 0;
            moby->visible = 0;
            vars->direction = 1;
            break;
        case ESCORT_WAITS: {
            Moby *boss;
            if (vars->starfighter == -1 || (boss = STARFIGHTER_OF(vars)) == 0 || boss->state == MOBY_FREE ||
                boss->state == MOBY_DELETED || boss->command == STAGE_SHIELD) {
                vec_scale_to_length(way, CAMERA_DIRECTION, 40.0f);
                FastVecSub(way, gemlik_camera_pos, way);
                vars->last_point = vars->point = select_point_index_by_distance(way, path, 0.0f);
                qcopy(&vars->start_pos, &path->points[vars->last_point]);
                qcopy(&moby->pos, &vars->start_pos);
                moby->collision = moby->pclass->collision;
                moby->visible = 1;
                moby->flags = (moby->flags & ~MOBY_HIDDEN) | MOBY_IS_TARGET;
                moby->state = ESCORT_FIGHTS;
            }
            break;
        }
        case ESCORT_FIGHTS: {
            Moby *boss;
            StarfighterVars *boss_vars;
            float distance;

            process_blarg_space_fighter_damage(moby, vars, &vars->info.health);
            if (ship != 0 && ship->state != MOBY_FREE && ship->state != MOBY_DELETED) {
                jet = (FighterJetVars *)ship->pvars;
                qcopy(target, &g_hero.ship_moby->pos);
                near = 0;
                distance = fast_vec_dist(&moby->pos, target);
                if (g_hero.state.current == HERO_STATE_RIDE &&
                    (ship->oclass == MOBY_CLASS_FIGHTER_JET_69 || ship->oclass == MOBY_CLASS_JET_FIGHTER)) {
                    if (distance < 110.0f) {
                        near = 1;
                    }
                }
            } else {
                qcopy(target, &g_hero.motion.pos);
            }
            if (moby->visible == 0) {
                vars->unseen_frames++;
            } else if (near != 0) {
                vars->unseen_frames = 0;
            }
            boss = 0;
            boss_vars = 0;
            if (vars->starfighter != -1) {
                Moby *p = STARFIGHTER_OF(vars);
                if (p != 0 && p->state != MOBY_FREE && p->state != MOBY_DELETED) {
                    boss = p;
                    boss_vars = (StarfighterVars *)p->pvars;
                }
            }
            if (boss == 0 || boss->state == MOBY_FREE || boss->state == MOBY_DELETED ||
                boss->state == STARFIGHTER_WAITS) {
                moby->state = ESCORT_IS_GONE;
                moby->collision = 0;
                moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF & ~MOBY_IS_TARGET);
                return;
            }
            {
                VoicePoolRow *voice;
                if (vars->engine_sound == -1 || (voice = VOICE_ROW(vars->engine_sound))->owner != moby ||
                    voice->state == VOICE_FREE) {
                    vars->engine_sound = -1;
                    vars->engine_sound = Moby_PlaySound(1, VOICE_LOOPS, (int)moby);
                }
            }
            update_blarg_space_fighter_path_following(moby, vars, 1);
            switch (moby->command) {
                case ESCORT_FOLLOWS:
                    if (jet != 0 && ship->state == JET_FLIES && moby->visible != 0 && near != 0 && boss != 0 &&
                        boss_vars->fighters_firing < STARFIGHTER_MAX_FIGHTERS_FIRING) {
                        vars->timer = scale_ticks(600);
                        vars->aim_spread = 1.0f;
                        vars->unseen_frames = 0;
                        moby->command = ESCORT_FIRES;
                    }
                    break;
                case ESCORT_FIRES:
                    if (boss != 0) {
                        boss_vars->fighters_firing++;
                    }
                    if (boss_vars->fighters_firing < STARFIGHTER_MAX_FIGHTERS_FIRING + 1) {
                        if (moby->visible == 0) {
                            vars->unseen_frames++;
                        }
                        if (moby->visible == 0 || near == 0 || scale_ticks(20) <= vars->unseen_frames) {
                            vars->timer = scale_ticks(30);
                            moby->command = ESCORT_PAUSES;
                        }
                        if (fast_dec_timer(&vars->timer) != 0) {
                            vars->timer = scale_ticks(120);
                            moby->command = ESCORT_PAUSES;
                        }
                        if (fast_dec_timer(&vars->shot_timer) != 0 && gemlik_cpu_frame_load < 0.9f &&
                            gemlik_draw_frame_load < 0.9f) {
                            vars->shot_timer =
                                scale_ticks(6) +
                                truncate_float_to_s32((gemlik_cpu_frame_load + gemlik_draw_frame_load) * 1.3f);
                            if (jet != 0) {
                                AlignedVec up = {0.0f, 0.0f, 1.0f};
                                float side[4];
                                float distance;

                                FastVecCross(side, &jet->direction, up);
                                FastVecCross(up, side, &jet->direction);
                                vec_scale_to_length(up, up, vars->aim_spread * 5.0f * FastSin(vars->aim_angle));
                                vec_scale_to_length(side, side, vars->aim_spread * 5.0f * FastCos(vars->aim_angle));
                                FastVecAdd(way, target, up);
                                FastVecAdd(way, way, side);
                                add_random_offset_to_vector_xyz(way, 0.6f);
                                distance = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                                vec_scale_to_length(lead_way, &jet->direction,
                                                    jet->speed * (distance / (jet->speed + g_frame_time * 50.0f)));
                                FastVecAdd(way, way, lead_way);
                                FastVecSub(way, way, &moby->pos);
                                vec_scale_to_length(muzzle, way, 2.6f);
                                FastVecAdd(muzzle, muzzle, &moby->pos);
                                spawn_blarg_ship_shot((int)moby, way, muzzle, 121.0f, g_frame_time * 50.0f, 5.0f);
                                Moby_PlaySound(0, 0, (int)moby);
                            }
                            vars->aim_spread =
                                vars->aim_spread * ((random_float_between(0.92f, 0.94f) - 1.0f) * frame_scale + 1.0f);
                            if (vars->aim_angle > DEG(90)) {
                                vars->aim_angle =
                                    vars->aim_angle - random_float_between(20.0f, 40.0f) * DEG_TO_RAD * g_frame_time;
                            } else {
                                vars->aim_angle =
                                    vars->aim_angle + random_float_between(20.0f, 40.0f) * DEG_TO_RAD * g_frame_time;
                            }
                        }
                    }
                    break;
                case ESCORT_PAUSES:
                    if (fast_dec_timer(&vars->timer) != 0) {
                        moby->command = ESCORT_FOLLOWS;
                    }
                    break;
            }
            break;
        }
        case ESCORT_IS_SHOT_DOWN: {
            Moby *boss;
            StarfighterVars *boss_vars;

            if (vars->engine_sound != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->engine_sound);
                if (voice->owner == moby && voice->state != VOICE_FREE) {
                    Sound_StopSlot(vars->engine_sound);
                }
                vars->engine_sound = -1;
            }
            FastVecSub(way, gemlik_camera_pos, &moby->pos);
            spawn_explosion(moby, way, 0, 0.0f, 0.0f, 5, 3, 10, 4.0f, 3.0f, 9.0f, 1.1f, -1, 20.0f, 0, 1, -1, 0);
            vec_scale_to_length(way, way, 4.0f);
            FastVecSub(muzzle, &moby->pos, way);
            FastVecScale(way, &vars->velocity, 0.5f);
            switch (rand() % 10) {
                case 0:
                    spawn_ship_pickup((char *)muzzle, MOBY_CLASS_SHIP_AMMO_PICKUP);
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                    spawn_ship_pickup((char *)muzzle, MOBY_CLASS_SHIP_HEALTH_PICKUP);
                    break;
                case 7:
                case 8:
                case 9:
                    break;
            }
            boss = 0;
            boss_vars = 0;
            if (vars->starfighter != -1) {
                Moby *p = STARFIGHTER_OF(vars);
                if (p != 0 && p->state != MOBY_FREE && p->state != MOBY_DELETED) {
                    boss = p;
                    boss_vars = (StarfighterVars *)p->pvars;
                }
            }
            if (boss != 0) {
                if (boss_vars->fighters_left != 0) {
                    boss_vars->fighters_left--;
                }
            }
            moby->state = ESCORT_IS_GONE;
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF & ~MOBY_IS_TARGET);
            break;
        }
        case ESCORT_IS_GONE: {
            Moby *boss;
            if (vars->starfighter != -1 && (boss = STARFIGHTER_OF(vars)) != 0 && boss->state != MOBY_FREE &&
                boss->state != MOBY_DELETED && boss->command != STAGE_SHIELD) {
                vars->info.health = vars->info.max_health;
                moby->state = ESCORT_STARTS;
            }
            break;
        }
    }
    KEEP_IN_LEVEL(moby->pos, 20.0f, 1003.0f);
}

/* ---- Doors ---- */

/* Moby.state */
enum TurningDoorState {
    DOOR_STARTS = 0,
    DOOR_RESTS = 1,
    DOOR_TURNS = 2,
    DOOR_IS_TURNED = 3,
    DOOR_TURNS_BACK = 4,
    DOOR_STATE_5 = 5 /* does nothing */
};

/* A door that turns when another moby gets into a state: at the lifts (classes 127 and 128), at two mobys of class 6
   and at the hero's jet (159 and 169). */
typedef struct TurningDoorVars {
    Vec3f rest_rot; /* 0x00 */
    f32 done; /* 0x0C 0 at rest, 1 turned */
    s32 other; /* 0x10 the moby it watches, in umbris_mobys; without one it turns at once */
    s32 turn_state; /* 0x14 the Moby.state of that one at which it turns */
    s32 return_state; /* 0x18 and at which it turns back */
    f32 turn_degrees[3]; /* 0x1C how far it turns, about x, y and z */
    f32 unk_28; /* 0x28 4 in all; nothing reads it */
    f32 seconds; /* 0x2C */
    s32 start_sound; /* 0x30 -1 none */
    s32 end_sound; /* 0x34 -1 none */
    f32 size; /* 0x38 of the class, 0: as it was placed */
    s32 starts_turning; /* 0x3C 1: it does not wait for the other one */
} TurningDoorVars;

extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern unsigned char help_stats_base[];
extern Moby *gemlik_mobys_r __asm__("D_L13_00160058") MACRO_ADDR; /* umbris_mobys */

/* The two halves of these doors turn by themselves: they watch another moby, and open in the state turn_state and shut
   in return_state. When the mission of a door is done, it watches nothing and stays open.
   BUG: when it is open it tests end_sound but plays start_sound, and when it is shut the other way round. */
void turning_door_update(Moby *m) {
    Moby *moby = m;
    TurningDoorVars *vars = (TurningDoorVars *)moby->pvars;
    Moby *other;

    if (moby->mission != MISSION_NONE) {
        if ((VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index_r << 4)] != MISSION_DONE) {
        } else {
            vars->other = -1;
        }
    }
    switch (moby->state) {
        case DOOR_STARTS:
            qcopy(vars, &moby->rot);
            moby->state = vars->starts_turning == 0 ? DOOR_RESTS : DOOR_TURNS;
            vars->done = 0.0f;
            if (vars->done < vars->size) {
                moby->scale = moby->pclass->scale * vars->size;
            }
            break;
        case DOOR_RESTS:
            if (vars->other != -1 && (other = &gemlik_mobys_r[vars->other]) != 0 && other->state != MOBY_FREE &&
                other->state != MOBY_DELETED && other->state != vars->turn_state) {
                return;
            }
            if (vars->start_sound != -1) {
                Moby_PlaySound(vars->start_sound, 0, (int)moby);
            }
            vars->done = 0.0f;
            moby->state = DOOR_TURNS;
            break;
        case DOOR_TURNS:
            if (vars->other != -1 && (other = &gemlik_mobys_r[vars->other]) != 0 && other->state != MOBY_FREE &&
                other->state != MOBY_DELETED && other->state == vars->return_state) {
                if (vars->start_sound != -1) {
                    Moby_PlaySound(vars->start_sound, 0, (int)moby);
                }
                moby->state = DOOR_TURNS_BACK;
            } else {
                float step = vars->seconds * 60.0f;
                float one = 1.0f;
                float radians = DEG(1);
                step = one / step;
                vars->done = vars->done + step;
                moby->rot.x = FastAddRots(moby->rot.x, vars->turn_degrees[0] * radians * step);
                moby->rot.y = FastAddRots(moby->rot.y, vars->turn_degrees[1] * radians * step);
                moby->rot.z = FastAddRots(moby->rot.z, vars->turn_degrees[2] * radians * step);
                if (one <= vars->done) {
                    moby->rot.x = FastAddRots(vars->rest_rot.x, vars->turn_degrees[0] * radians);
                    moby->rot.y = FastAddRots(vars->rest_rot.y, vars->turn_degrees[1] * radians);
                    moby->rot.z = FastAddRots(vars->rest_rot.z, vars->turn_degrees[2] * radians);
                    vars->done = one;
                    moby->state = DOOR_IS_TURNED;
                    if (vars->end_sound != -1) {
                        Moby_PlaySound(vars->start_sound, 0, (int)moby);
                    }
                }
            }
            break;
        case DOOR_IS_TURNED:
            if (vars->other != -1 && (other = &gemlik_mobys_r[vars->other]) != 0 && other->state != MOBY_FREE &&
                other->state != MOBY_DELETED && other->state == vars->return_state) {
                vars->done = 1.0f;
                if (vars->start_sound != -1) {
                    Moby_PlaySound(vars->start_sound, 0, (int)moby);
                }
                moby->state = DOOR_TURNS_BACK;
            }
            break;
        case DOOR_TURNS_BACK:
            if (vars->other == -1 || (other = &gemlik_mobys_r[vars->other]) == 0 || other->state == MOBY_FREE ||
                other->state == MOBY_DELETED || other->state == vars->turn_state) {
                if (vars->start_sound != -1) {
                    Moby_PlaySound(vars->start_sound, 0, (int)moby);
                }
                moby->state = DOOR_TURNS;
            } else {
                float step = 1.0f;
                float radians = DEG(1);
                step = step / (vars->seconds * 60.0f);
                vars->done = vars->done - step;
                moby->rot.x = FastSubRots(moby->rot.x, vars->turn_degrees[0] * radians * step);
                moby->rot.y = FastSubRots(moby->rot.y, vars->turn_degrees[1] * radians * step);
                moby->rot.z = FastSubRots(moby->rot.z, vars->turn_degrees[2] * radians * step);
                if (vars->done <= 0.0f) {
                    moby->rot.x = vars->rest_rot.x;
                    moby->rot.y = vars->rest_rot.y;
                    moby->rot.z = vars->rest_rot.z;
                    vars->done = 0.0f;
                    if (vars->start_sound != -1) {
                        Moby_PlaySound(vars->end_sound, 0, (int)moby);
                    }
                    moby->state = DOOR_RESTS;
                }
            }
            break;
        case DOOR_STATE_5:
            break;
    }
}

/* ---- The tower of a force field ---- */

/* Moby.state */
enum TowerState { TOWER_STARTS = 0, TOWER_WORKS = 1, TOWER_FALLS = 2 };

/* A tower (MOBY_CLASS_FORCEFIELD_TOWER) that feeds a force field: that one is there until its tower has fallen
   (forcefield_update). It has 2 health. */
typedef struct ForcefieldTowerVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    s32 sound; /* 0x70 -1 none */
    s32 fallen_flag; /* 0x74 in gemlik_map_filter_unlocked_flags: 1 when it has fallen, -1 none */
} ForcefieldTowerVars;

typedef struct DebrisColors {
    s32 colors[6];
} DebrisColors;

extern float gemlik_zero_vec[] MACRO_ADDR;
extern DebrisColors forcefield_tower_debris_start_colors;
extern DebrisColors forcefield_tower_debris_end_colors;
extern void spawn_fire_particle_v(void *, void *, int, int, int, int, int, float, int,
                                  float) __asm__("func_L00_0026B890");

/* The burst at a place of the falling tower: a few glints and eight pieces; with `fire`, also flames and glows,
   fewer of them near to the camera. */
void emit_forcefield_tower_destruction_effects(Moby *moby, void *at, int fire) {
    int i;
    int j;
    float place[4];
    float above[4];
    float velocity[4];
    float piece_pos[4];
    float way[4];
    DebrisColors start_colors;
    DebrisColors end_colors;
    int count;
    int kind;
    int life;
    float distance;
    float slower;
    float speed;
    float flame_speed;
    s32 *start_table;
    s32 *start_color;
    s32 *end_color;
    int row;
    int end_row;
    int low;
    int high;
    int fade_in;
    int low_2;
    int high_2;
    int fade_out;

    char *place_r; /* KEPT: `place` through this pointer in some calls */
    place_r = (char *)place;
    *(Quad *)place = *(Quad *)at;
    qcopy(above, place_r);
    above[2] = above[2] + 0.3f;
    spawn_twinkle_particle(above, 1, 0x40808080, 0.3f, 1.01f, 1.205f, 0.05f, 150000.0f);
    for (i = 0; i < 5; i++) {
        spawn_twinkle_particle(above, 1, 0x40808080, 0.3f, 1.01f, 1.1800001f, 0.05f, 150000.0f);
    }
    for (i = 0; i < 4; i++) {
        *(Quad *)way = 0;
        way[0] = random_float_between(-1.875f, 1.875f);
        way[1] = random_float_between(-1.875f, 1.875f);
        way[2] = random_float_between(0.0f, 3.75f);
        *(Quad *)piece_pos = *(Quad *)way;
        FastVecAdd(piece_pos, piece_pos, above);
        FastVecSub(velocity, piece_pos, place_r);
        vec_scale_to_length(velocity, velocity, random_float_between(0.025f, 0.23f));
        spawn_crate_debris(moby, velocity, piece_pos, gemlik_zero_vec, MOBY_CLASS_METAL_CRATE_FRAGMENT_354, 0,
                           0.90000004f, 2.1f);
    }
    for (i = 0; i < 4; i++) {
        *(Quad *)way = 0;
        way[0] = random_float_between(-1.875f, 1.875f);
        way[1] = random_float_between(-1.875f, 1.875f);
        way[2] = random_float_between(0.0f, 3.75f);
        *(Quad *)piece_pos = *(Quad *)way;
        FastVecAdd(piece_pos, piece_pos, above);
        FastVecSub(velocity, piece_pos, place_r);
        vec_scale_to_length(velocity, velocity, random_float_between(0.025f, 0.23f));
        kind = random_integer_below(2);
        spawn_crate_debris(moby, velocity, piece_pos, gemlik_zero_vec, kind + MOBY_CLASS_METAL_CRATE_FRAGMENT_355, 0,
                           1.2f, 2.4f);
    }
    if (fire == 0) {
        return;
    }
    FastVecSub(piece_pos, gemlik_camera_pos, place_r);
    clear_vector(way);
    distance = FastVecLength(piece_pos);
    count = (distance < 8.0f) ? truncate_float_to_s32(distance) + 2 : 10;
    slower = (distance < 7.0f) ? 7.0f - distance : 0.0f;
    if (count > 0) {
        start_table = start_colors.colors;
        j = count;
        do {
            speed = random_float_between(8.0f, 10.0f);
            j--;
            start_colors = forcefield_tower_debris_start_colors;
            flame_speed = speed * g_frame_time;
            end_colors = forcefield_tower_debris_end_colors;
            flame_speed = flame_speed - slower * g_frame_time;
            row = random_integer_below(6);
            start_color = &start_table[row];
            end_row = random_integer_below(6);
            end_color = &end_colors.colors[end_row];
            low = scale_ticks(15);
            high = scale_ticks(20);
            fade_in = random_int_between(low, high);
            low_2 = scale_ticks(25);
            high_2 = scale_ticks(30);
            fade_out = random_int_between(low_2, high_2);
            spawn_fire_particle_v(place_r, way, *start_color, *end_color, fade_in, fade_out, 0, 1200000.0f, 0,
                                  flame_speed);
        } while (j != 0);
    }
    if (gemlik_cpu_frame_load < 0.95f) {
        life = scale_ticks(15);
        spawn_glow_particle(moby, place_r, way, 9.0f, life, 127, 127, 127, 32);
        life = scale_ticks(24);
        spawn_glow_particle(moby, place_r, way, 6.0f, life, 127, 32, 0, 32);
    }
    life = scale_ticks(20);
    spawn_glow_particle(moby, place_r, way, 9.0f, life, 127, 64, 0, 48);
    life = scale_ticks(27);
    spawn_glow_particle(moby, place_r, way, 6.0f, life, 96, 16, 0, 64);
    life = scale_ticks(29);
    spawn_glow_particle(moby, place_r, way, 3.0f, life, 32, 0, 0, 32);
}
extern char forcefield_tower_damage_debug_format[];
extern char forcefield_tower_hit_debug_format[];

/* How far above the tower the sender of a hit must be, so that it counts. */
#define TOWER_HIT_HEIGHT 8.7f

/* Takes the hits on a tower. Only hits from higher than its top count, so not those from the ground beside it. At no
   health it starts to fall. */
void process_forcefield_tower_damage(Moby *moby, ForcefieldTowerVars *vars, float *health) {
    if (moby->state != TOWER_FALLS) {
        int result;
        float velocity[4];
        float up[4];
        HitMessage *hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        if (hit != 0) {
            int x, y, z;
            char *format = forcefield_tower_damage_debug_format;
            int oclass = moby->oclass;
            STUB_printf(format, oclass, float_to_double(hit->damage));
            {
                char *format_2 = forcefield_tower_hit_debug_format;
                x = float_to_double(hit->place.f[0]);
                y = float_to_double(hit->place.f[1]);
                z = float_to_double(hit->place.f[2]);
                STUB_printf(format_2, hit->ball, x, y, z);
            }
        }
        switch (ComputeHitResponse(moby, hit, health, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET)) {
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                *health = 0;
                break;
            case HIT_NOTHING:
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
            case HIT_IGNORED:
                break;
        }
        if (result >= HIT_RESULT_HIT) {
            if (hit == 0) {
                moby->hit_slot = MOBY_NO_HIT;
                goto end;
            }
            if (hit->source != 0 && moby->pos.z + TOWER_HIT_HEIGHT < ((Moby *)hit->source)->pos.z) {
                if (*health <= hit->damage) {
                    *(Quad *)up = 0;
                    up[2] = g_frame_time * 8.0f;
                    *health = 0;
                    moby->flags &= ~MOBY_IS_TARGET;
                    *(Quad *)velocity = *(Quad *)up;
                    SetDeathBits(moby, 0, -1);
                    vars->color_fade.color[0] = 120;
                    StartColorFade(moby, &vars->color_fade);
                    moby_point_position(moby, 0, up); /* now a place: that of the explosion */
                    spawn_explosion(moby, velocity, up, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 0.0f, 1.0f, 1, 20.0f, 1, 1,
                                    -1, 0);
                    if (moby->next_seq != 1) {
                        MobyBlendAnimation(moby, 1, 0, 0);
                    }
                    if (vars->sound != -1) {
                        VoicePoolRow *voice = VOICE_ROW(vars->sound);
                        if (voice->owner == moby && voice->state != VOICE_FREE) {
                            Sound_StopSlot(vars->sound);
                        }
                    }
                    vars->sound = -1;
                    moby->state = TOWER_FALLS;
                } else {
                    *health = *health - hit->damage;
                    vars->color_fade.color[0] = 250;
                    vars->info.hurt_timer = scale_ticks(60);
                    StartColorFade(moby, &vars->color_fade);
                }
            }
        }
        moby->hit_slot = MOBY_NO_HIT;
    }
end:
    StepColorFade(moby, &vars->color_fade);
}
extern int gemlik_map_filter_unlocked_flags[];

/* The size of the invisible moby on top of the tower that takes hits for it. PAL v2.00 made it a little larger. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define TOWER_HIT_PROXY_SIZE 2.7f
#else
#define TOWER_HIT_PROXY_SIZE 2.8f
#endif

/* The tower of a force field. It hums and gives off flashes; when it falls it explodes three times, then breaks into
   pieces, sets its flag, and is never there again. */
void forcefield_tower_update(Moby *moby) {
    ForcefieldTowerVars *vars = (ForcefieldTowerVars *)moby->pvars;
    float place[4];
    float point[4];
    float burst[4];
    int state = moby->state;

    switch (state) {
        case TOWER_STARTS: {
            int update_dist = moby->update_dist;
            int draw_dist = moby->draw_dist;
            unsigned short save_id;
            int killed, level;
            moby->command = 0;
            moby->state = TOWER_WORKS;
            if (update_dist < draw_dist) {
                moby->update_dist = moby->draw_dist;
            }
            level = g_current_level_index;
            vars->sound = -1;
            save_id = moby->save_id;
            killed = *(int *)(level_moby_killed + ((short)save_id >> 5) * 4 + (level << 8));
            if ((killed >> (save_id & 0x1F)) & 1) {
                if (vars->fallen_flag != -1) {
                    gemlik_map_filter_unlocked_flags[vars->fallen_flag] = 1;
                }
                DeleteMoby(moby);
            } else {
                moby_point_position(moby, 0, place);
                place[2] = place[2] + 1.1f;
                spawn_hit_proxy(moby, place, TOWER_HIT_PROXY_SIZE);
                moby->flags &= ~MOBY_IS_TARGET;
            }
            break;
        }
        case TOWER_WORKS: {
            int flag = vars->fallen_flag;
            int visible;
            if (flag != -1) {
                gemlik_map_filter_unlocked_flags[flag] = 0;
            }
            if (vars->sound == -1 || !voice_is_playing(moby, vars->sound)) {
                if (vars->sound == -1) {
                    vars->sound = Moby_PlaySound(0, VOICE_LOOPS, (int)moby);
                }
                if (vars->sound != -1) {
                    qzero(place);
                    place[2] = place[2] + 8.7f;
                    set_voice_position(vars->sound, place);
                }
            }
            visible = moby->visible;
            if (visible != 0 && random_integer_below(9) == 0) {
                int red = rand();
                int green, blue, ticks, life;
                float size;
                red = (red + 0x30) & 0x3F;
                green = rand();
                green = (green + 0x20) & 0x3F;
                blue = rand() & 0x2F;
                moby_point_position(moby, 0, place);
                place[2] = place[2] + 0.5f;
                size = random_float_between(900000.0f, 1800000.0f);
                ticks = rand();
                life = scale_ticks(ticks % 40 + 40);
                spawn_flash_particle(place, red, green, blue, size, 0.0f, life);
            }
            process_forcefield_tower_damage(moby, vars, &vars->info.health);
            break;
        }
        case TOWER_FALLS: {
            float speed = g_frame_time;
            float frame;
            int step;
            int i;
            *(Quad *)point = 0;
            speed = speed * 8.0f;
            frame = 1000.0f;
            step = moby->command;
            point[2] = speed;
            *(Quad *)place = *(Quad *)point;
            /* Moby.command counts the explosions: each at a frame of the animation, one joint further down */
            switch (step) {
                case 0:
                    frame = 8.5f;
                    break;
                case 1:
                    frame = 17.0f;
                    break;
                case 2:
                    frame = 17.0f;
                    break;
            }
            if (frame < 100.0f) {
                if (moby_anim_passes_frame(moby, frame)) {
                    moby_point_position(moby, moby->command + 1, point);
                    spawn_explosion(moby, place, point, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 0.0f, 1.0f, -1, 20.0f, 1, 1,
                                    -1, 0);
                    moby->command = moby->command + 1;
                }
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                spawn_explosion(moby, place, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 0.0f, 1.0f, -1, 20.0f, 1, 1, -1, 0);
                moby_point_position(moby, 3, point);
                FastVecSub(point, point, &moby->pos);
                i = 4;
                do {
                    float along;
                    i--;
                    along = random_float_between(0.0f, 3.0f);
                    FastVecScale(burst, point, along);
                    FastVecAdd(burst, burst, &moby->pos);
                    emit_forcefield_tower_destruction_effects(moby, burst, 1);
                } while (i >= 0);
                if (vars->fallen_flag != -1) {
                    gemlik_map_filter_unlocked_flags[vars->fallen_flag] = 1;
                }
                DeleteMoby(moby);
            }
        } break;
    }
}

/* ---- Asteroids ---- */

/* Moby.state; a piece of an asteroid starts in ASTEROID_FLIES */
enum AsteroidState {
    ASTEROID_STARTS = 0,
    ASTEROID_WAITS = 1, /* until the hero flies and it is in the picture or near */
    ASTEROID_FLIES = 2,
    ASTEROID_GOES_HOME = 3,
    ASTEROID_IS_GONE = 4 /* until its place is out of the picture */
};

/* An asteroid (MOBY_CLASS_ASTEROID_212) or a piece of one (MOBY_CLASS_ASTEROID_1412) */
typedef struct AsteroidVars {
    Vec4A velocity; /* 0x00 per frame */
    Vec4A home; /* 0x10 where it was placed; w is the radius that must be out of the picture */
    Vec3f direction; /* 0x20 that it sets out in */
    f32 start_scale; /* 0x2C */
    Vec4A spin; /* 0x30 angles per frame */
    s32 is_piece; /* 0x40 */
    s32 timer; /* 0x44 ticks until it goes away, out of the picture */
    Moby *owner; /* 0x48 of a piece: what it broke off, which it does not hit */
    s16 cooldown; /* 0x4C it cannot be hit while this runs */
    s16 pieces; /* 0x4E how often it can still break */
} AsteroidVars;

/* Makes a piece of an asteroid of the size `scale` that can break `pieces` more times. It turns slowly about one axis
   and faster about another, which can be the same one. */
Moby *spawn_asteroid_fragment(Moby *owner, void *pos, void *velocity, int pieces, float scale) {
    Moby *moby = CreateMoby(MOBY_CLASS_ASTEROID_1412);
    if (moby != 0) {
        AsteroidVars *vars;
        float spin;
        moby->update_dist = 255;
        vars = (AsteroidVars *)moby->pvars;
        moby->draw_dist = owner->draw_dist;
        moby->visible = 1;
        moby->state = ASTEROID_FLIES;
        moby->command = 0;
        moby->lod_dist = 0;
        qcopy(&moby->pos, pos);
        qcopy(&vars->velocity, velocity);
        moby->scale = scale;
        vars->owner = owner;
        vars->is_piece = 1;
        vars->cooldown = scale_ticks(30);
        vars->pieces = pieces;
        moby->collision = 0;
        spin = random_float_between(-30.0f, 30.0f) * DEG_TO_RAD * g_frame_time;
        switch (rand() % 3) {
            case 0:
                vars->spin.x = spin;
                break;
            case 1:
                vars->spin.y = spin;
                break;
            case 2:
                vars->spin.z = spin;
                break;
        }
        spin = random_float_between(-180.0f, 180.0f) * DEG_TO_RAD * g_frame_time;
        switch (rand() % 3) {
            case 0:
                vars->spin.x = spin;
                break;
            case 1:
                vars->spin.y = spin;
                break;
            case 2:
                vars->spin.z = spin;
                break;
        }
        moby->rot.x = random_angle_radians();
        moby->rot.y = random_angle_radians();
        moby->rot.z = random_angle_radians();
        moby_build_matrix(moby);
        copy_hero_light(moby);
    }
    return moby;
}
extern char gemlik_up_axis[] MACRO_ADDR; /* straight up */

/* Breaks an asteroid; `size` is its scale as a part of the normal one. Within 20 m of the hero the explosion hurts.
   One or two pieces break off, each a quarter to three quarters of what is left; no second one when it cannot break any
   more or is down to a fifth of its normal size. If it could not break at all, it goes away.
   BUG: the loop asks for a new random number of pieces, 1 or 2, before each one. */
void process_asteroid_hit(Moby *moby, AsteroidVars *vars, float size) {
    float velocity[4];
    float pos[4];
    float radius = size * 7.0f;
    float damage;
    int i;
    damage = size * 10.0f;
    if (20.0f < fast_vec_dist(&moby->pos, &g_hero.motion.pos)) {
        radius = damage = 0.0f;
    }
    Moby_PlaySound(0, 0, (int)moby);
    if (vars->cooldown == 0) {
        spawn_explosion(moby, gemlik_up_axis, 0, radius, damage, truncate_float_to_s32(size * 10.0f),
                        truncate_float_to_s32(size * 3.0f), truncate_float_to_s32(size * 16.0f), size * 4.0f,
                        size + size, 9.0f, 1.0f, -1, size * 15.0f, 0, 1, -1, 0);
    }
    moby->lod_dist = 0;
    if (vars->pieces > 0) {
        for (i = 0; i < random_int_between(1, 2); i++) {
            float piece = moby->scale * random_float_between(0.25f, 0.75f);
            random_vector(velocity, g_frame_time * 5.0f, g_frame_time * 10.0f);
            FastVecScale(vars, vars, 0.75f);
            FastVecAdd(velocity, velocity, vars);
            vec_scale_to_length(pos, velocity, 0.5f);
            FastVecAdd(pos, pos, &moby->pos);
            FastVecAdd(pos, pos, velocity);
            spawn_asteroid_fragment(moby, pos, velocity, vars->pieces - 1, piece);
            moby->scale -= piece;
            if (--vars->pieces == 0) {
                break;
            }
            if (moby->scale / moby->pclass->scale <= 0.2f) {
                break;
            }
        }
        moby->collision = 0;
        vars->cooldown = scale_ticks(30);
    } else if (vars->is_piece == 0) {
        moby->state = ASTEROID_IS_GONE;
        moby->flags |= MOBY_HIDDEN;
        moby->collision = 0;
        moby->visible = 0;
        moby->scale = vars->start_scale;
    } else {
        DeleteMoby(moby);
    }
}
extern int FastBSphereCheck_v(float, void *) __asm__("func_L00_00200290");

/* An asteroid and its pieces. It sets out when the hero flies and it is in the picture or within 40 m, bounces off what
   it touches, on every other frame, and breaks when it is hit or what it touches is not a whole asteroid. When it
   was out of the picture for 6 seconds (a piece: 2) it goes back to its place, and a piece away. */
void asteroid_update(Moby *moby) {
    AsteroidVars *vars = (AsteroidVars *)moby->pvars;
    float distance = fast_vec_dist(&moby->pos, &g_hero.motion.pos);
    float size;
    float spin;
    void *push;
    HitMessage *hit;

    switch (moby->state) {
        case ASTEROID_STARTS:
            qcopy(&vars->home, &moby->pos);
            vars->home.w = 20.0f;
            qcopy(&vars->direction, &moby->rot_row0);
            vars->start_scale = moby->scale;
            vars->pieces = random_int_between(2, 3);
            if (moby->scale < moby->pclass->scale) {
                moby->lod_dist = 0;
            }
            moby->state = ASTEROID_GOES_HOME;
            break;
        case ASTEROID_WAITS:
            if (g_hero.state.current == HERO_STATE_RIDE && g_hero.ship_moby != 0 &&
                g_hero.ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69 && (moby->visible != 0 || distance < 40.0f)) {
                vec_scale_to_length(vars, &vars->direction, random_float_between(1.0f, 10.0f) * g_frame_time);
                moby->state = ASTEROID_FLIES;
            }
            break;
        case ASTEROID_FLIES:
            FastDecTimer(&vars->cooldown);
            FastVecAdd(&moby->pos, &moby->pos, vars);
            if (moby->visible != 0 || distance < 40.0f) {
                if (vars->is_piece == 0) {
                    vars->timer = scale_ticks(360);
                } else {
                    vars->timer = scale_ticks(120);
                }
                if (vars->cooldown == 0) {
                    moby->collision = moby->pclass->collision;
                    size = moby->scale / moby->pclass->scale;
                    if ((gemlik_frame_count & 1) == (((char *)moby - (char *)gemlik_mobys) >> 8 & 1) &&
                        coll_sphere(size * 6.2f, &moby->pos, 0, moby) != 0) {
                        if ((Moby *)gemlik_coll_hit.moby != vars->owner) {
                            reflect_vector(vars, vars, &gemlik_coll_hit.normal);
                            qcopy(&moby->pos, &gemlik_coll_hit.pushed);
                            if (gemlik_coll_hit.moby == 0 ||
                                ((Moby *)gemlik_coll_hit.moby)->oclass != MOBY_CLASS_ASTEROID_212) {
                                process_asteroid_hit(moby, vars, size);
                            }
                        }
                    } else {
                        hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
                        if (hit != 0 && ((Moby *)hit->source)->oclass != MOBY_CLASS_ASTEROID_212) {
                            push = &hit->push;
                            size = moby->scale;
                            size /= moby->pclass->scale;
                            clamp_vec_length(push, push, g_frame_time * 20.0f);
                            FastVecAdd(vars, vars, push);
                            process_asteroid_hit(moby, vars, size);
                        }
                        moby->hit_slot = MOBY_NO_HIT;
                    }
                }
            } else if (fast_dec_timer(&vars->timer) != 0) {
                if (vars->is_piece == 1) {
                    DeleteMoby(moby);
                    return;
                }
                moby->state = ASTEROID_IS_GONE;
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
                moby->visible = 0;
                moby->scale = vars->start_scale;
            }
            break;
        case ASTEROID_GOES_HOME:
            qcopy(&moby->pos, &vars->home);
            qzero(&vars->spin);
            spin = random_float_between(-30.0f, 30.0f) * DEG_TO_RAD * g_frame_time;
            switch (rand() % 3) {
                case 0:
                    vars->spin.x = spin;
                    break;
                case 1:
                    vars->spin.y = spin;
                    break;
                case 2:
                    vars->spin.z = spin;
                    break;
            }
            spin = random_float_between(-180.0f, 180.0f) * DEG_TO_RAD * g_frame_time;
            switch (rand() % 3) {
                case 0:
                    vars->spin.x = spin;
                    break;
                case 1:
                    vars->spin.y = spin;
                    break;
                case 2:
                    vars->spin.z = spin;
                    break;
            }
            moby->rot.x = random_angle_radians();
            moby->rot.y = random_angle_radians();
            moby->rot.z = random_angle_radians();
            qzero(&vars->velocity);
            moby->scale = vars->start_scale;
            if (moby->pclass->scale < moby->scale) {
                moby->lod_dist = 100;
            }
            moby->state = ASTEROID_WAITS;
            break;
        case ASTEROID_IS_GONE:
            if (FastBSphereCheck_v(moby->draw_dist, &vars->home) < 0) {
                qcopy(&moby->pos, &vars->home);
                moby->collision = moby->pclass->collision;
                moby->visible = 1;
                moby->flags &= ~MOBY_HIDDEN;
                moby->state = ASTEROID_GOES_HOME;
            }
            break;
    }
    KEEP_IN_LEVEL(moby->pos, 20.0f, 1003.0f);
    moby->rot.x = FastAddRots(moby->rot.x, vars->spin.x);
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin.y);
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin.z);
}

/* ---- The switches that must all be hit ---- */

/* Moby.state */
enum HitSwitchState {
    HIT_SWITCH_STARTS = 0,
    HIT_SWITCH_WAITS = 1,
    HIT_SWITCH_COUNTS = 2, /* only the leader: at least one of them is hit */
    HIT_SWITCH_RESETS = 3, /* the time was over */
    HIT_SWITCH_IS_OPEN = 4
};

/* One of the switches of a moby group (MOBY_CLASS_HIT_SWITCH). The first of the group that starts is the leader and
   counts for all. The one group on Gemlik has 4, with 2 health, no limit for the time and 3600 ticks open. */
typedef struct HitSwitchVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    s16 timer; /* 0x70 of the leader: until the others must be hit, or until it shuts; -1 it stays open */
    s16 beep_timer; /* 0x72 the beeps come faster towards the end */
    s16 is_hit; /* 0x74 */
    s16 blink_timer; /* 0x76 */
    u8 is_blue; /* 0x78 the colour while it is open */
    u8 has_leader; /* 0x79 1: another one is the leader */
    u8 hit_count; /* 0x7A of the leader */
    u8 switch_count; /* 0x7B of the leader */
    s32 hit_ticks; /* 0x7C to hit all of them; 0: they are reset at once, below 0: no limit */
    Moby *leader; /* 0x80 */
    s16 open_ticks; /* 0x84 */
} HitSwitchVars;

/* Takes the hits on a switch; returns 1 when it has no health left. */
int process_linked_switch_damage(Moby *moby, HitSwitchVars *vars, float *health) {
    HitMessage *hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    int result;
    int is_broken = 0;
    ColorFade *fade;
    switch (ComputeHitResponse(moby, hit, health, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET)) {
        case HIT_NOTHING:
            break;
        case HIT_KILLS:
            *health = 0;
            break;
        case HIT_KILLS_AND_THROWS:
            *health = 0;
            break;
        case HIT_THROWS:
        case HIT_THROWS_UP:
        case HIT_THROWS_FAR:
        case HIT_DROPS:
        case HIT_SHAKES:
        case HIT_SHAKES_UP:
        case HIT_FLASHES:
        case HIT_FLASHES_TARGET:
        case HIT_IGNORED:
            break;
    }
    fade = &vars->color_fade;
    if (result >= HIT_RESULT_HIT) {
        float damage = hit->damage;
        unsigned short flags;
        if (*health <= damage) {
            *health = 0;
            flags = moby->flags;
            moby->flags = flags & (0xFFFF & ~MOBY_IS_TARGET);
            vars->color_fade.color[0] = 120;
            StartColorFade(moby, fade);
            is_broken = 1;
        } else {
            *health = *health - damage;
            vars->color_fade.color[0] = 250;
            vars->info.hurt_timer = scale_ticks(60);
            StartColorFade(moby, fade);
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, fade);
    return is_broken;
}
extern char linked_switch_group_opened_debug_format[];
extern char linked_switch_group_hit_timeout_debug_format[];
extern char linked_switch_closed_debug_format[];

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define BEEP_TICKS(timer) MIN(scale_ticks(45), scale_ticks(5) + (timer) / scale_ticks(40))

/* The switches that must all be hit. A hit one turns green. When the last one is hit, the whole group goes to
   HIT_SWITCH_IS_OPEN and blinks green and blue; the mobys that belong to it look at that state. After open_ticks it
   shuts again.
   BUG: the switch that is hit first clears its own hit_count and reads its own hit_ticks, not those of the leader. With
   the values of the level that makes no difference.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/entities/002c13b0.c, FUN_L13_002e4448. */
void linked_switch_group_update(Moby *moby) {
    HitSwitchVars *vars = (HitSwitchVars *)moby->pvars;
    int was_broken = 0;

    if (vars->is_hit == 0 && (unsigned char)(moby->state - 1) < 2) {
        was_broken = process_linked_switch_damage(moby, vars, &vars->info.health);
    }
    switch (moby->state) {
        case HIT_SWITCH_STARTS:
            if (vars->has_leader == 0) {
                Moby *next[4];
                Moby *other;

                vars->switch_count = 0;
                vars->leader = moby;
                get_first_moby_in_group(next, (unsigned char)moby->group, 0, 0);
                while ((other = *next) != 0) {
                    other = next[0];
                    if (other != moby && other->oclass == MOBY_CLASS_HIT_SWITCH) {
                        HitSwitchVars *other_vars = (HitSwitchVars *)other->pvars;

                        other_vars->leader = moby;
                        other_vars->has_leader = 1;
                    }
                    vars->switch_count++;
                    get_next_moby_in_group(next, (int)next[0], 0, 0);
                }
            }
            vars->timer = 0;
            vars->beep_timer = 0;
            vars->hit_count = 0;
            vars->is_hit = 0;
            vars->blink_timer = 0;

            set_moby_color(moby, 128, 128, 128);
            moby->state = HIT_SWITCH_WAITS;
            break;
        case HIT_SWITCH_WAITS:
        case HIT_SWITCH_COUNTS:
            if (vars->is_hit == 0 && was_broken != 0) {
                Moby *leader;
                HitSwitchVars *leader_vars;
                leader = vars->leader;
                leader_vars = (HitSwitchVars *)leader->pvars;
                if (leader->state == HIT_SWITCH_WAITS) {
                    vars->hit_count = 0;
                    leader->state = HIT_SWITCH_COUNTS;
                    if (leader_vars->hit_ticks > 0) {
                        leader_vars->timer = scale_ticks(vars->hit_ticks);
                    }
                }
                leader_vars->hit_count++;
                Moby_PlaySound(3, 0, (int)moby);
                set_moby_color(moby, 0, 255, 0);
                vars->is_hit = 1;
            }
            if (moby->state == HIT_SWITCH_COUNTS) {
                if (vars->hit_count >= vars->switch_count) {
                    set_moby_list_state((unsigned char)moby->group, HIT_SWITCH_IS_OPEN);
                    Moby_PlaySound(1, 0, (int)moby);
                    vars->timer = vars->open_ticks;
                    STUB_printf(linked_switch_group_opened_debug_format, (short)moby->save_id, moby->oclass,
                                gemlik_frame_count);
                    moby->state = HIT_SWITCH_IS_OPEN;
                } else {
                    if (vars->hit_ticks >= 0) {
                        if (FastDecTimer(&vars->timer) != 0) {
                            vars->hit_count = 0;
                            vars->is_hit = 0;

                            Moby_PlaySound(2, 0, (int)moby);
                            set_moby_list_state((unsigned char)moby->group, HIT_SWITCH_RESETS);
                            STUB_printf(linked_switch_group_hit_timeout_debug_format, (short)moby->save_id,
                                        moby->oclass, gemlik_frame_count);
                            moby->state = HIT_SWITCH_RESETS;
                        } else if (FastDecTimer(&vars->beep_timer) != 0) {
                            Moby_PlaySound(0, 0, (int)moby);
                            vars->beep_timer = BEEP_TICKS(vars->timer);
                        }
                    }
                }
            }
            break;
        case HIT_SWITCH_RESETS:
            set_moby_color(moby, 128, 128, 128);

            vars->hit_count = 0;
            vars->is_hit = 0;
            vars->info.health = (float)vars->info.max_health;
            moby->state = HIT_SWITCH_WAITS;

            break;
        case HIT_SWITCH_IS_OPEN:
            if (vars->has_leader == 0 && vars->timer != -1) {
                if (FastDecTimer(&vars->timer) != 0) {
                    vars->hit_count = 0;
                    vars->is_hit = 0;

                    Moby_PlaySound(2, 0, (int)moby);
                    set_moby_list_state((unsigned char)moby->group, HIT_SWITCH_RESETS);
                    STUB_printf(linked_switch_closed_debug_format, (short)moby->save_id, moby->oclass,
                                gemlik_frame_count);
                    moby->state = HIT_SWITCH_RESETS;
                } else if (FastDecTimer(&vars->beep_timer) != 0) {
                    Moby_PlaySound(0, 0, (int)moby);
                    vars->beep_timer = BEEP_TICKS(vars->timer);
                }
            }
            if (FastDecTimer(&vars->blink_timer) != 0) {
                vars->blink_timer = scale_ticks(20);
                if (vars->is_blue != 0) {
                    set_moby_color(moby, 0, 255, 0);
                    vars->is_blue = 0;
                } else {
                    set_moby_color(moby, 0, 0, 255);
                    vars->is_blue = 1;
                }
            }
            break;
    }
}

/* ---- The shield of the starfighter ---- */

/* The shield round the starfighter in STAGE_SHIELD (MOBY_CLASS_STARFIGHTER_SHIELD) */
typedef struct StarfighterShieldVars {
    Moby *owner; /* 0x00 */
    f32 strength; /* 0x04 0 to 1 */
    s32 texture_offset; /* 0x08 its picture moves over it, 0 to 4096 */
} StarfighterShieldVars;

/* Puts the shield round the starfighter. */
Moby *spawn_qwarks_starfighter_shield(Moby *owner) {
    Moby *moby = CreateMoby(MOBY_CLASS_STARFIGHTER_SHIELD);
    if (moby != 0) {
        StarfighterShieldVars *vars;
        moby->update_dist = 255;
        moby->draw_dist = 1023;
        moby->visible = 1;
        vars = (StarfighterShieldVars *)moby->pvars;
        moby->state = BUBBLE_STARTS;
        moby->command = 0;
        qcopy(&moby->pos, &owner->pos);
        vars->owner = owner;
        vars->strength = 0.0f;
        moby->flags |= MOBY_BLENDS_ADD;
        moby_build_matrix(moby);
        copy_hero_light(moby);
        moby->scale = moby->pclass->scale;
    }
    return moby;
}

/* The shield grows and fades in, stays as long as the starfighter is there, then shrinks and fades out. The
   starfighter moves it (update_moby_joint_attachments).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l13/gameplay/entities/002c13b0.c, FUN_L13_002e84d8. */
void qwarks_starfighter_shield_update(Moby *moby) {
    StarfighterShieldVars *vars = (StarfighterShieldVars *)moby->pvars;
    int old_offset;
    int step;

    switch (moby->state) {
        case BUBBLE_STARTS:
            moby->collision = moby->pclass->collision;
            moby->state = BUBBLE_GROWS;
            break;
        case BUBBLE_GROWS: {
            float fade = frame_scale_r * 0.02f;
            moby->scale += (moby->pclass->scale * 4.0f - moby->scale) * 0.1f;
            vars->strength += fade;
            if (vars->strength >= 1.0f) {
                vars->strength = 1.0f;
                moby->state = BUBBLE_STANDS;
            }
            moby->alpha = truncate_float_to_s32(vars->strength * 60.0f);
            break;
        }
        case BUBBLE_STANDS:
            moby->scale += (moby->pclass->scale * 4.0f - moby->scale) * 0.1f;
            if (vars->owner == 0 || vars->owner->state == MOBY_FREE || vars->owner->state == MOBY_DELETED) {
                moby->state = BUBBLE_FADES;
            }
            break;
        case BUBBLE_FADES: {
            float fade = frame_scale_r * 0.02f;
            moby->scale += (moby->pclass->scale - moby->scale) * 0.1f;
            vars->strength -= fade;
            if (vars->strength <= 0.0f) {
                vars->strength = 0.0f;
                moby->state = BUBBLE_ENDS;
            }
            moby->alpha = truncate_float_to_s32(vars->strength * 60.0f);
            break;
        }
        case BUBBLE_ENDS:
            DeleteMoby(moby);
            return;
    }
    old_offset = vars->texture_offset;
    step = -64;
    vars->texture_offset = old_offset + step;
    if (vars->texture_offset > 4096) {
        step = -4160;
        vars->texture_offset = old_offset + step;
    } else if (vars->texture_offset < 0) {
        step = 4032;
        vars->texture_offset = old_offset + step;
    }
    offset_moby_class_point_pairs((unsigned char *)moby->pclass, 0, step);
}

/* ---- Parts of the update function of the starfighter ---- */

extern struct MusicStreamState cd_read_state;
extern unsigned char l13_starfighter_voice_line_ids[];

#define VOICE_LINE_TRACK 50000 /* added to the number of a line: its place on the disc */

/* Asks for one of the `count` lines from LINE_* `base` on, one that was not used yet. Taunts and the lines about the
   fight only come when their timer is over and no other line plays; LINE_WON and later ones always. Returns 1 when it
   is asked for; line_waits stays 1 until it plays.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/entities/002c13b0.c, FUN_L13_002e86f8. */
int queue_starfighter_voice_line(void *unused, StarfighterVars *vars, int base, int count) {
    int line = rand() % count;
    int id = l13_starfighter_voice_line_ids[base + line];
    int i;
    int can_wait;
    if (base < LINE_WON) {
        if (base < LINE_STAGE_2) {
            if (vars->stage_almost_over != 0) {
                return 0;
            }
            if (vars->taunt_timer > 0) {
                return 0;
            }
        } else {
            if (vars->line_timer > 0) {
                return 0;
            }
            if (vars->stage_almost_over != 0 && base >= LINE_BEAM_CAUGHT && base < LINE_SHIELD_DOWN) {
                return 0;
            }
        }
    }
    can_wait = base < LINE_WON;
    if (cd_read_state.secondary.handle != 0 || cd_read_state.queued_secondary_track != -1) {
        if (can_wait) {
            return 0;
        }
    }
    if (base < LINE_WON) {
        for (i = 0; i < count; i++) {
            if ((vars->lines_used >> id) & 1) {
                if (base < LINE_STAGE_2 && random_integer_below(4) == 0) {
                    vars->lines_used &= ~(1 << id);
                }
                line++;
                line %= count;
                id = l13_starfighter_voice_line_ids[base + line];
            } else {
                cd_read_state.queued_secondary_track = id + VOICE_LINE_TRACK;
                vars->line_waits = 1;
                vars->lines_used |= 1 << id;
                return 1;
            }
        }
        if (base < LINE_STAGE_2) {
            vars->lines_used &= ~(1 << id);
        }
    } else {
        cd_read_state.queued_secondary_track = id + VOICE_LINE_TRACK;
        vars->line_waits = 1;
        return 1;
    }
    return 0;
}

/* STARFIGHTER_MODEL_SCALE is how large it is in the fight, of its class: sizes of effects are for that. */
#define STARFIGHTER_MODEL_SCALE 4.0f
#define PART_ENGINES 6
extern int
    l13_starfighter_attachment_slot_indices_by_command[]; /* the part that goes at the end of each stage, from 1 */
extern int starfighter_engine_part_slots[]; /* the part that each of the PART_ENGINES is on, 10: the body */
extern int starfighter_engine_joints[]; /* and its joint */
extern int starfighter_other_jet_joints[]; /* the joints of the other jets, up to -1 */

/* The jets of sparks from the parts that the starfighter still has. The part that is to go next has fewer.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/entities/002c13b0.c, FUN_L13_002e8920. */
void emit_gated_moby_joint_effects(Moby *moby, StarfighterVars *vars) {
    Quad no_velocity;
    float pos[4];
    int i;
    for (i = 0; i < PART_ENGINES; i++) {
        if (vars->parts[starfighter_engine_part_slots[i]] != 0) {
            float size;
            int life, spark;
            no_velocity = 0;
            size = moby->scale / (moby->pclass->scale * STARFIGHTER_MODEL_SCALE);
            moby_point_position(moby, starfighter_engine_joints[i], pos);
            if (gemlik_frame_count_r & 1) {
                life = scale_ticks(random_int_between(15, 20));
                spawn_growing_spark_particle(pos, &no_velocity, 0xCF0000FF, 0x0000CF, life,
                                             truncate_float_to_s32(size * 350.0f), -100, 1);
            } else if (moby->command == STAGE_ARRIVAL ||
                       l13_starfighter_attachment_slot_indices_by_command[moby->command - 1] !=
                           starfighter_engine_part_slots[i] ||
                       random_integer_below(9) == 0) {
                life = scale_ticks(random_int_between(15, 22));
                spawn_growing_spark_particle(pos, &no_velocity, 0x6000FFFF, 0x000080, life,
                                             truncate_float_to_s32(size * 600.0f), -100, 1);
            }
            spark = truncate_float_to_s32(random_float_between(100.0f, 250.0f) * size);
            life = scale_ticks(random_int_between(8, 12));
            spawn_growing_spark_particle(pos, &no_velocity, 0xEFFF7F4F, 0xFF0000, life, spark, -spark, 1);
        }
    }
}

/* Larger sparks from six joints of the starfighter; after its arrival only few of the bright ones. */
void emit_randomized_moby_joint_effects(Moby *moby) {
    Quad no_velocity;
    float pos[4];
    int i;
    for (i = 0; starfighter_other_jet_joints[i] != -1; i++) {
        float size;
        int life, spark;
        Quad *velocity = &no_velocity;
        no_velocity = 0;
        size = moby->scale / (moby->pclass->scale * STARFIGHTER_MODEL_SCALE);
        size = size * random_float_between(0.8f, 1.1f);
        moby_point_position(moby, starfighter_other_jet_joints[i], pos);
        add_random_offset_to_vector_xyz(pos, size * 1.4f);
        if (gemlik_frame_count & 1) {
            life = scale_ticks(random_int_between(20, 60));
            spark = truncate_float_to_s32(random_float_between(450.0f, 550.0f) * size);
            spawn_growing_spark_particle(pos, velocity, 0xDF000FFF, 0x0000CF, life, spark, -100, 1);
        } else {
            if (moby->command != STAGE_ARRIVAL) {
                if (random_integer_below(12) != 0) {
                    continue;
                }
            }
            life = scale_ticks(random_int_between(20, 50));
            spark = truncate_float_to_s32(random_float_between(600.0f, 800.0f) * size);
            spawn_growing_spark_particle(pos, velocity, 0x8000FFFF, 0x000080, life, spark, -100, 1);
        }
    }
}

extern int starfighter_weak_spot_joints_by_command[]; /* where the weak spot is in each stage, -1 none */

#define COPY_ROTATION(to, from)                            \
    qcopy(&(to)->rot, &(from)->rot);                       \
    *(Quad *)&(to)->rot_row0 = *(Quad *)&(from)->rot_row0; \
    *(Quad *)&(to)->rot_row1 = *(Quad *)&(from)->rot_row1; \
    *(Quad *)&(to)->rot_row2 = *(Quad *)&(from)->rot_row2

/* Moves the parts, the weak spot and the shield along with the starfighter. It makes the weak spot for the stage, and
   takes it away in stages that have none and while the tractor beam is on. */
void update_moby_joint_attachments(Moby *moby, StarfighterVars *vars) {
    int i;
    int joint;
    Moby *part;
    Moby *shield;
    for (i = 0; i < STARFIGHTER_PARTS; i++) {
        part = vars->parts[i];
        if (part != 0) {
            moby_point_position(moby, i, &part->pos);
            KEEP_IN_LEVEL(part->pos, 22.0f, 1001.0f);
            COPY_ROTATION(part, moby);
        }
    }
    joint = starfighter_weak_spot_joints_by_command[moby->command];
    if (moby->state == STARFIGHTER_PULLS) {
        joint = -1;
    }
    if (joint != -1) {
        if (vars->weak_spot == 0 || vars->weak_spot->state == MOBY_FREE || vars->weak_spot->state == MOBY_DELETED) {
            vars->weak_spot = spawn_moby_joint_attachment(moby, joint, MOBY_CLASS_STARFIGHTER_WEAK_SPOT);
        }
        part = vars->weak_spot;
        if (part && part->state != MOBY_FREE && part->state != MOBY_DELETED) {
            moby_point_position(moby, joint, &part->pos);
            KEEP_IN_LEVEL(part->pos, 22.0f, 1001.0f);
            COPY_ROTATION(part, moby);
        }
    } else {
        Moby *old = vars->weak_spot;
        if (old && old->state != MOBY_FREE && old->state != MOBY_DELETED) {
            DeleteMoby(old);
            vars->weak_spot = 0;
        }
    }
    shield = vars->shield;
    if (shield != 0) {
        qcopy(&shield->pos, &moby->pos);
        COPY_ROTATION(shield, moby);
    }
}

/* Turns the starfighter towards a yaw and a pitch. It rolls against the turn and then slowly back. */
void update_moby_spring_steering_and_banking(Moby *moby, StarfighterVars *vars, float yaw, float pitch) {
    float roll;
    MobySpringTurn(moby, &vars->yaw_speed, yaw, g_frame_time_sq * DEG(180), g_frame_time_sq * DEG(360),
                   g_frame_time * DEG(360));
    moby->rot.y = SpringTurn(&vars->pitch_speed, moby->rot.y, pitch, g_frame_time_sq * DEG(180),
                             g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
    roll = absolute_float(moby->rot.x);
    moby->rot.x += -vars->yaw_speed * ((DEG(90) - roll) / DEG(90)) * 0.5f;
    if (moby->rot.x > DEG(90)) {
        moby->rot.x = DEG(90);
    }
    if (moby->rot.x < -DEG(90)) {
        moby->rot.x = -DEG(90);
    }
    moby->rot.x *= 0.985f;
    normalize_angle(moby->rot.x); /* BUG: the result is not used */
}

/* Moves the starfighter one step along one of its paths; as advance_blarg_space_fighter_along_path. With `turn` it
   looks where it flies, or, while it pulls, at the hero. Returns 1 when it came to the end of the path. */
int advance_moby_along_selected_path(Moby *moby, StarfighterVars *vars, int which, int turn) {
    LevelPath *path = (LevelPath *)gemlik_paths[vars->paths[which]];
    float yaw, pitch;
    float done, length, left, blend;
    int wrapped = 0;
    float way[4];
    done = fast_vec_dist(&path->points[vars->last_point], &moby->pos);
    length = fast_vec_dist(&path->points[vars->last_point], &path->points[vars->point]);
    left = length - done;
    if (0.0f <= left && left < vars->speed) {
        vars->last_point = vars->point;
        vars->point = vars->point + vars->direction;
        if (vars->point >= path->count) {
            vars->point = 0;
            wrapped = 1;
        }
        if (vars->point < 0) {
            wrapped = 1;
            vars->point = path->count - 1;
        }
        blend = 0.0f;
    } else {
        blend = done / length;
    }
    if (blend < 0.05f) {
        blend = 0.05f;
    }
    if (1.0f < blend) {
        blend = 1.0f;
    }
    FastVecScale(&vars->velocity, &vars->velocity, 1.0f - blend);
    FastVecSub(way, &path->points[vars->point], &moby->pos);
    vec_scale_to_length(way, way, vars->speed);
    FastVecScale(way, way, blend);
    FastVecAdd(&vars->velocity, &vars->velocity, way);
    vec_scale_to_length(&vars->velocity, &vars->velocity, vars->speed);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    yaw = fast_atan2(way[0], way[1]);
    pitch = -fast_atan2(vector_length_xy(way), way[2]);
    if (moby->state == STARFIGHTER_PULLS) {
        Hero *hero = &g_hero;
        yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
        pitch = -fast_atan2(vec_distance_xy(&moby->pos, &hero->motion.pos), hero->motion.pos.f[2] - moby->pos.z);
    }
    if (turn != 0) {
        update_moby_spring_steering_and_banking(moby, vars, yaw, pitch);
    }
    return wrapped;
}

extern char hero_pos[];

/* Flies the starfighter along one of its paths, away from the hero: to the neighbour point that is further away,
   faster the nearer the hero is, and three times as fast in STAGE_SHIELD. Before it turns round it slows down. Returns
   bit 0 at the end of the path, and bit 1 when the w of its next point is above 0.
   BUG: it reads that point also when there is no path.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/entities/002c13b0.c, FUN_L13_002e9408. */
int update_moby_path_following_away_from_hero(Moby *moby, StarfighterVars *vars, int which, int turn) {
    LevelPath *path = (LevelPath *)gemlik_paths[vars->paths[which]];
    int events = 0;
    float ahead[4];
    float behind[4];
    float ahead_distance, behind_distance;
    int next;
    int previous;
    int direction;
    if (path != 0) {
        next = vars->point + 1;
        if (next >= path->count) {
            next = 0;
        }
        qcopy(ahead, &path->points[next]);
        ahead_distance = fast_vec_dist(ahead, hero_pos);
        previous = vars->point - 1;
        if (previous < 0) {
            previous = path->count - 1;
        }
        qcopy(behind, &path->points[previous]);
        behind_distance = fast_vec_dist(behind, hero_pos);
        if (ahead_distance < behind_distance) {
            direction = -1;
        } else if (behind_distance < ahead_distance) {
            direction = 1;
        } else {
            direction = vars->direction == 1 ? 1 : -1;
        }
        if (direction != vars->direction) {
            float ticks = frame_scale;
            vars->speed *= ticks * -0.100000024f + 1.0f;
            if (vars->speed < ticks * 0.15f) {
                short point = vars->point;
                vars->direction = direction;
                vars->point = vars->last_point;
                vars->last_point = point;
            }
        } else {
            float distance = fast_vec_dist(&moby->pos, hero_pos);
            float factor = 1.0f;
            float speed;
            if (moby->command == STAGE_SHIELD) {
                factor = 3.0f;
            }
            speed = vars->speed;
            speed += (factor * 30.0f / distance - speed) * (frame_scale * 0.12f);
            vars->speed = speed;
            if (speed < 0.0f) {
                vars->speed = 0.0f;
            }
        }
        events = advance_moby_along_selected_path(moby, vars, which, turn);
    }
    if (0.0f < path->points[vars->point].w) {
        events |= 2;
    }
    return events;
}

/* Takes part `which` off the starfighter: a small explosion, and it flies off with about the speed of that, turning. */
void detach_starfighter_part(Moby *moby, StarfighterVars *vars, int which) {
    char *parts = (char *)vars->parts;
    int offset = which * 4;
    Moby **slot = (Moby **)(parts + offset);
    Moby *part = *slot;
    if (part != 0) {
        StarfighterPartVars *part_vars = (StarfighterPartVars *)part->pvars;
        Vec4A *velocity = &part_vars->velocity;
        float turn, x, y, z;
        spawn_small_explosion(moby, &part->pos, -1, 2.0f, 13.0f);
        FastVecScale(velocity, &vars->velocity, 0.95f);
        add_random_offset_to_vector_xyz(velocity, g_frame_time * 30.0f);
        part->state = PART_FLIES_OFF;
        FastVecAdd(&part->pos, &part->pos, velocity);
        turn = g_frame_time;
        turn = turn * DEG(20);
        x = random_float_between(-turn, turn);
        turn = g_frame_time;
        part_vars->spin.x = x;
        turn = turn * DEG(180);
        y = random_float_between(-turn, turn);
        turn = g_frame_time;
        part_vars->spin.y = y;
        turn = turn * DEG(180);
        z = random_float_between(-turn, turn);
        part_vars->spin.z = z;
        *(long *)&part->light = 0x40404000000000L; /* KEPT: 8 bytes at once, the last 3 are its colour 64, 64, 64 */
        part->hit_slot = MOBY_NO_HIT;
        *slot = 0;
    }
}

/* Beats the starfighter: it goes to the start of the path of its fall, looks along it and flies in the direction of a
   cuboid of the level. The jet of the hero is taken away, a path camera shows the fall, and the health meter goes.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/entities/002c13b0.c, FUN_L13_002e97e0. */
void begin_starfighter_death_sequence(Moby *moby, StarfighterVars *vars, float *health) {
    Moby *mobys;
    float distance;

    *health = 0;
    moby->flags &= ~MOBY_IS_TARGET;
    SetDeathBits(moby, 0, -1);
    vars->color_fade.color[0] = 120;
    StartColorFade(moby, &vars->color_fade);
    vars->path = 4;
    vars->point = 0;
    vec_scale_to_length(&vars->velocity, &gemlik_cuboids[vars->end_cuboid], g_frame_time * 10.0f);
    {
        int point = vars->point;
        LevelPath *path = (LevelPath *)gemlik_paths[vars->paths[vars->path]];
        qcopy(&moby->pos, &path->points[point]);
        moby->rot.z = fast_atan2(path->points[point + 1].x - path->points[point].x,
                                 path->points[point + 1].y - path->points[point].y);
    }
    {
        LevelPath *path = (LevelPath *)gemlik_paths[vars->paths[vars->path]];
        distance = vec_distance_xy(&path->points[vars->point], &path->points[vars->point + 1]);
    }
    {
        LevelPath *path = (LevelPath *)gemlik_paths[vars->paths[vars->path]];
        float height = path->points[vars->point + 1].z - path->points[vars->point].z;
        moby->rot.y = -fast_atan2(distance, height);
    }
    vars->direction = 1;
    mobys = gemlik_mobys;
    mobys[vars->jet].flags |= MOBY_NO_UPDATE;
    mobys[vars->jet].flags |= MOBY_HIDDEN;
    mobys[vars->jet].visible = 0;
    start_path_camera(vars->end_camera);
    moby->state = STARFIGHTER_FALLS;
    vars->speed = g_frame_time * 80.0f;
    vars->timer = scale_ticks(600);
    queue_starfighter_voice_line(moby, vars, LINE_BEATEN, 1);
    vars->lines_said = 0;
    vars->stage_almost_over = 0;
    if (vars->health_meter != -1) {
        set_hud_element_flags(vars->health_meter, 0);
        vars->health_meter = -1;
    }
    vars->lines_used = -1;
}
/* KEPT: called with the hit as a fourth argument, which it does not take. */
extern void begin_starfighter_death_sequence_r(void *, void *, void *, void *) __asm__("func_L13_002EAC18");

/* What a hit did to the starfighter */
enum StarfighterHit { HIT_MISSED = 0, HIT_HURT = 1, HIT_ENDED_STAGE = 2, HIT_BEAT_IT = 3 };

/* Takes the hits on the starfighter: first those on its weak spot, then, if there was none, on the first of its
   parts that has one, and last on its body. A shot of the jet's guns (MOBY_CLASS_FIGHTER_JET_MISSILE) does 0.3
   damage on the weak spot but 0.1 elsewhere, one of its rockets (MOBY_CLASS_ROCKET_295) half as much elsewhere, and
   in STAGE_LAST_MINES everything half as much again; its own rockets and mines and asteroids do nothing. When the
   health of a stage is gone, a part breaks off (when STAGE_LAST_MINES begins, parts 4 to 7), the jet loses its
   target, and Qwark says a line for the next stage. */
void process_starfighter_hits(Moby *moby, StarfighterVars *vars) {
    int result;
    int next_stage;
    int what;
    int i;
    int k;
    int j;
    float almost;
    float stage_end;
    float health_parts;
    float stage_health;
    HitMessage *hit;
    MobyTargetInfo *info;

    if (moby->state < STARFIGHTER_HAS_WON) {
        info = &vars->info;
        what = HIT_MISSED;
        next_stage = 0;
        health_parts = (float)STARFIGHTER_HEALTH_PARTS;
        stage_health = (float)info->max_health / health_parts;
        stage_end = (health_parts - IntToFloat(moby->command)) * stage_health;
        if (moby->command >= STAGE_BEAM_AND_BOTH) {
            stage_end = (health_parts - IntToFloat(moby->command - 1)) * stage_health; /* the shield took no health */
        }
        almost = stage_end + stage_health * 0.3f;
        if (vars->weak_spot != 0) {
            hit = MobyGetHitMessage(vars->weak_spot, HIT_FROM_HERO_OR_MOBY, 0);
            ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
            if (hit != 0 && hit->source != 0 &&
                (((Moby *)hit->source)->oclass == MOBY_CLASS_STARFIGHTER_HOMING_ROCKET ||
                 ((Moby *)hit->source)->oclass == MOBY_CLASS_STARFIGHTER_MINE ||
                 ((Moby *)hit->source)->oclass == MOBY_CLASS_ASTEROID_212)) {
                vars->weak_spot->hit_slot = MOBY_NO_HIT;
            } else if (result >= HIT_RESULT_HIT) {
                if (0.0f < hit->damage && (u16)hit->source_class == MOBY_CLASS_FIGHTER_JET_MISSILE) {
                    hit->damage = 0.3f;
                }
                if (hit != 0 && moby->command == STAGE_LAST_MINES) {
                    hit->damage = hit->damage * 1.5f;
                }
                if (info->health <= hit->damage) {
                    begin_starfighter_death_sequence_r(moby, vars, info, hit);
                    what = HIT_BEAT_IT;
                    vars->weak_spot->hit_slot = MOBY_NO_HIT;
                } else {
                    info->health = info->health - hit->damage;
                    vars->color_fade.color[0] = 250;
                    what = HIT_HURT;
                    vars->info.hurt_timer = scale_ticks(0);
                    StartColorFade(moby, &vars->color_fade);
                    vars->weak_spot->hit_slot = MOBY_NO_HIT;
                }
                if (moby->state == STARFIGHTER_FALLS) {
                    moby->command++;
                    next_stage = 1;
                    {
                        FighterJetVars *jet = (FighterJetVars *)g_hero.ship_moby->pvars;

                        jet->target = 0;
                        jet->locked_target = 0;
                        jet->target_timer = 0;
                        jet->lost_timer = 0;
                    }
                } else if (info->health < stage_end) {
                    int part = l13_starfighter_attachment_slot_indices_by_command[moby->command - 1];

                    if (part != -1) {
                        Moby_PlaySound(7, 0, (int)moby);
                        detach_starfighter_part(moby, vars, part);
                    }
                    if (moby->state == STARFIGHTER_PULLS) {
                        moby->state = STARFIGHTER_FLIES_AND_FIRES;
                    }
                    moby->command++;
                    if (vars->beam_sound != -1) {
                        if (VOICE_ROW(vars->beam_sound)->owner == moby &&
                            VOICE_ROW(vars->beam_sound)->state != VOICE_FREE) {
                            Sound_StopSlot(vars->beam_sound);
                        }
                        vars->beam_sound = -1;
                    }
                    next_stage = 1;
                    {
                        FighterJetVars *jet = (FighterJetVars *)g_hero.ship_moby->pvars;

                        jet->target = 0;
                        jet->locked_target = 0;
                        jet->target_timer = 0;
                        jet->lost_timer = 0;
                    }
                    vars->lines_said = 0;
                    vars->stage_almost_over = 0;
                    what = HIT_ENDED_STAGE;
                    if (moby->command == STAGE_LAST_MINES) {
                        for (j = moby->command - 1; j < STARFIGHTER_PARTS; j++) {
                            detach_starfighter_part(moby, vars, l13_starfighter_attachment_slot_indices_by_command[j]);
                        }
                        Moby_PlaySound(7, 0, (int)moby);
                    }
                } else if (info->health < almost) {
                    vars->stage_almost_over = 1;
                }
            }
        }
        for (i = 0; i < STARFIGHTER_PARTS + 1 && what == HIT_MISSED; i++) {
            if (vars->parts[i] == 0) {
                continue;
            }
            hit = MobyGetHitMessage(vars->parts[i], HIT_FROM_HERO_OR_MOBY, 0);
            ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
            if (hit != 0 && hit->source != 0 &&
                (((Moby *)hit->source)->oclass == MOBY_CLASS_STARFIGHTER_HOMING_ROCKET ||
                 ((Moby *)hit->source)->oclass == MOBY_CLASS_STARFIGHTER_MINE ||
                 ((Moby *)hit->source)->oclass == MOBY_CLASS_ASTEROID_212)) {
                vars->parts[i]->hit_slot = MOBY_NO_HIT;
                continue;
            }
            if (result < HIT_RESULT_HIT) {
                continue;
            }
            if (0.0f < hit->damage) {
                switch ((u16)hit->source_class) {
                    case MOBY_CLASS_FIGHTER_JET_MISSILE:
                        hit->damage = 0.1f;
                        break;
                    case MOBY_CLASS_ROCKET_295:
                        hit->damage = hit->damage * 0.5f;
                        break;
                }
            }
            if (hit != 0 && moby->command == STAGE_LAST_MINES) {
                hit->damage = hit->damage * 1.5f;
            }
            if (info->health <= hit->damage) {
                begin_starfighter_death_sequence_r(moby, vars, info, hit);
                what = HIT_BEAT_IT;
                vars->parts[i]->hit_slot = MOBY_NO_HIT;
            } else {
                info->health = info->health - hit->damage;
                vars->color_fade.color[0] = 250;
                what = HIT_HURT;
                vars->info.hurt_timer = scale_ticks(0);
                StartColorFade(moby, &vars->color_fade);
                vars->parts[i]->hit_slot = MOBY_NO_HIT;
            }
            if (moby->state == STARFIGHTER_FALLS) {
                moby->command++;
                next_stage = 1;
                {
                    FighterJetVars *jet = (FighterJetVars *)g_hero.ship_moby->pvars;

                    jet->target = 0;
                    jet->locked_target = 0;
                    jet->target_timer = 0;
                    jet->lost_timer = 0;
                }
            } else if (info->health < stage_end) {
                int part = l13_starfighter_attachment_slot_indices_by_command[moby->command - 1];

                if (part != -1) {
                    detach_starfighter_part(moby, vars, part);
                }
                Moby_PlaySound(7, 0, (int)moby);
                if (moby->state == STARFIGHTER_PULLS) {
                    moby->state = STARFIGHTER_FLIES_AND_FIRES;
                }
                moby->command++;
                if (vars->beam_sound != -1) {
                    if (VOICE_ROW(vars->beam_sound)->owner == moby &&
                        VOICE_ROW(vars->beam_sound)->state != VOICE_FREE) {
                        Sound_StopSlot(vars->beam_sound);
                    }
                    vars->beam_sound = -1;
                }
                next_stage = 1;
                {
                    FighterJetVars *jet = (FighterJetVars *)g_hero.ship_moby->pvars;

                    jet->target = 0;
                    jet->locked_target = 0;
                    jet->target_timer = 0;
                    jet->lost_timer = 0;
                }
                vars->lines_said = 0;
                vars->stage_almost_over = 0;
                what = HIT_ENDED_STAGE;
                if (moby->command == STAGE_LAST_MINES) {
                    for (k = moby->command - 1; k < STARFIGHTER_PARTS; k++) {
                        detach_starfighter_part(moby, vars, l13_starfighter_attachment_slot_indices_by_command[k]);
                    }
                    Moby_PlaySound(7, 0, (int)moby);
                }
            } else if (info->health < almost) {
                vars->stage_almost_over = 1;
            }
        }
        if (what > HIT_MISSED) {
            if (next_stage != 0) {
                switch (moby->command - 1) { /* the stage that is over */
                    case STAGE_ARRIVAL:
                        break;
                    case STAGE_ROCKETS:
                        queue_starfighter_voice_line(moby, vars, LINE_STAGE_2, 4);
                        break;
                    case STAGE_ROCKETS_AND_MINES:
                        vars->beam_timer = scale_ticks(120);
                        queue_starfighter_voice_line(moby, vars, LINE_STAGE_3, 1);
                        break;
                    case STAGE_BEAM_AND_ROCKETS:
                        queue_starfighter_voice_line(moby, vars, LINE_STAGE_4, 1);
                        break;
                    case STAGE_SHIELD:
                        break;
                    case STAGE_BEAM_AND_BOTH:
                        queue_starfighter_voice_line(moby, vars, LINE_STAGE_6, 1);
                        break;
                    case STAGE_BEAM_AND_BOTH_2:
                        queue_starfighter_voice_line(moby, vars, LINE_STAGE_7, 1);
                        break;
                    case STAGE_LAST_MINES:
                        break;
                }
            } else if (moby->command == STAGE_LAST_MINES && vars->stage_almost_over != 0) {
                if (!(vars->lines_said & SAID_ALMOST_BEATEN) &&
                    queue_starfighter_voice_line(moby, vars, LINE_ALMOST_BEATEN, 2) != 0) {
                    vars->lines_said |= SAID_ALMOST_BEATEN;
                }
                if (!(vars->lines_said & SAID_ALMOST_BEATEN_2) &&
                    queue_starfighter_voice_line(moby, vars, LINE_ALMOST_BEATEN, 2) != 0) {
                    vars->lines_said |= SAID_ALMOST_BEATEN_2;
                }
            }
        }
    }
    StepColorFade(moby, &vars->color_fade);
}

/* Where the jet will be when something from `from`, faster than it by `speed` per frame, gets there. */
void predict_hero_ship_projectile_lead_position(void *out, void *from, float speed) {
    Hero *hero = &g_hero;
    FighterJetVars *jet = (FighterJetVars *)hero->ship_moby->pvars;
    float yaw = FastAddRots(hero->ship_moby->rot.z, jet->turn_x_speed);
    float pitch = FastAddRots(hero->ship_moby->rot.y, jet->turn_y_speed);
    float distance = fast_vec_dist(from, &hero->ship_moby->pos);
    float jet_speed = jet->speed;
    BuildSphericalOffset(out, distance / (jet_speed + speed) * jet_speed, yaw, -pitch);
    FastVecAdd(out, out, &hero->ship_moby->pos);
}

/* The yaw and pitch from a place to the jet (ahead of it, with a `speed` above 0), or to the hero without a jet. */
float calculate_hero_aim_angles(float *from, float *pitch_out, float *yaw_out, float speed) {
    Hero *hero = &g_hero;
    Moby *ship = hero->ship_moby;
    float target[4];
    float yaw;
    float pitch;
    if (ship != 0 && ship->oclass == MOBY_CLASS_FIGHTER_JET_69) {
        if (speed > 0.0f) {
            predict_hero_ship_projectile_lead_position(target, from, speed);
        } else {
            qcopy(target, &ship->pos);
        }
        yaw = fast_atan2(target[0] - from[0], target[1] - from[1]);
        pitch = -fast_atan2(vec_distance_xy(from, target), target[2] - from[2]);
    } else {
        Hero *hero_2 = &g_hero;
        yaw = fast_atan2(hero_2->motion.pos.f[0] - from[0], hero_2->motion.pos.f[1] - from[1]);
        pitch = -fast_atan2(vec_distance_xy(from, &hero_2->motion.pos), hero_2->motion.pos.f[2] - from[2]);
    }
    if (yaw_out != 0) {
        *yaw_out = yaw;
    }
    if (pitch_out != 0) {
        *pitch_out = pitch;
    }
    return yaw;
}

/* KEPT: the same function with its float in another place among the arguments. */
extern unsigned char *spawn_level_13_homing_rocket_r(void *, void *, void *, void *, float, int,
                                                     float) __asm__("func_L13_002C2638");

/* Fires a homing rocket from the left or the right of the starfighter (joints 16 and 18), in turn, or at random in
   STAGE_BEAM_AND_BOTH_2. It starts 25 degrees down in the direction of the starfighter.
   BUG: it works out the way to the jet and does not use it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/entities/002c13b0.c, FUN_L13_002ea540. */
void *fire_starfighter_homing_rocket(Moby *moby, StarfighterVars *vars) {
    float muzzle[4];
    struct {
        s32 x;
        f32 y;
        f32 z;
    } rot;
    int joint;
    float speed;
    void *rocket;
    Hero *hero;
    joint = (vars->rocket_side & 1) ? 18 : 16;
    if (moby->command != STAGE_BEAM_AND_BOTH_2 || (rand() & 1)) {
        vars->rocket_side ^= 1;
    }
    moby_point_position(moby, joint, muzzle);
    rot.x = 0;
    if (moby->state != STARFIGHTER_PULLS) {
        calculate_hero_aim_angles(muzzle, &rot.y, &rot.z, g_frame_time_r * 17.0f);
    } else {
        calculate_hero_aim_angles(muzzle, &rot.y, &rot.z, -1.0f);
    }
    hero = &g_hero;
    speed = g_frame_time_r * 18.0f + vars->speed;
    rot.z = moby->rot.z;
    rot.y = DEG(25);
    rocket = spawn_level_13_homing_rocket_r(moby, muzzle, hero->ship_moby, &rot, speed, scale_ticks(300),
                                            g_frame_time_r * 18.0f);
    if (rocket != 0) {
        Moby_PlaySound(2, 0, (int)moby);
    }
    return rocket;
}

/* Drops a mine behind the starfighter (joint 14). With a jet to aim at, it goes to where that will be, with a random
   part to the side and up of 5 to 30 metres a second; without one, in any direction. */
void *fire_mine_83_projectile(Moby *moby, StarfighterVars *vars) {
    float pos[4], velocity[4], target[4], way[4], side[4];
    Hero *hero;
    void *mine;
    moby_point_position(moby, 14, pos);
    hero = &g_hero;
    if (hero->ship_moby != 0 && hero->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
        predict_hero_ship_projectile_lead_position(target, pos, g_frame_time * 20.0f);
        FastVecSub(way, target, pos);
        vec_scale_to_length(velocity, way, g_frame_time * 20.0f);
        vec_scale_to_length(side, &hero->ship_moby->rot_row1,
                            random_float_between(-(g_frame_time * 30.0f), g_frame_time * 30.0f));
        vec_scale_to_length(way, &hero->ship_moby->rot_row2,
                            random_float_between(-(g_frame_time * 30.0f), g_frame_time * 30.0f));
        FastVecAdd(side, side, way);
        vec_scale_to_length(side, side, random_float_between(g_frame_time * 5.0f, g_frame_time * 30.0f));
        FastVecAdd(velocity, velocity, side);
    } else {
        random_vector(velocity, g_frame_time * 0.0f, g_frame_time * 30.0f);
    }
    FastVecAdd(velocity, velocity, &vars->velocity);
    mine = spawn_mine_83_projectile(moby, pos, velocity);
    if (mine) {
        Moby_PlaySound(3, 0, (int)moby);
    }
    return mine;
}
