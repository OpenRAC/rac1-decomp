/* What Drek's robot fights with, and what stands in its arenas, on Veldin at the end of the game (level 18): rockets,
   mines, the ring, the electric ball, the missiles; the platforms that sink, the locks of the Thruster Pack, the
   pieces of scenery that break, and the camera moves of the fight. The robot itself is in drek_boss_fight.c, the
   rocket tank in rocket_tank.c. See docs/game/veldin2.md and docs/game/veldin2_drek.md.
   Starts at 0x002A8400 (was vendor_002A8400.c). */
#include "common.h"
#include "callees.h"
#include "enums/text_id.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "enums/game_mode.h"
#include "pvars/boss_rocket.h"
#include "pvars/camera_transition.h"
#include "overlays/shared/electric_water.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "asm_functions/shared_levels.h"
#include "data/level_18.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "structs/small_records.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "game/render/partupd.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/space_commando_and_door_lock.h"
#include "asm_functions/level_18.h"
#include "overlays/l18_veldin2/hero_idle_and_items.h"
#include "structs/moby_anim.h"
#include "structs/gs_packet.h"
#include "structs/hit_message.h"
#include "structs/camera.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/help.h"
#include "structs/knockback.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/spline.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
#include "structs/burst_colors.h"
#include "structs/electric_bolt.h"

extern Hero g_hero;
extern char hero_globals_base[];
extern float g_frame_time MACRO_ADDR; /* seconds in a frame */
extern float g_frame_time_sq MACRO_ADDR;
extern int veldin2_game_mode MACRO_ADDR; /* GAME_MODE_CUTSCENE while a scene plays */
extern int veldin2_frame_count MACRO_ADDR;
extern float veldin2_zero_vec[] MACRO_ADDR;
extern char *veldin2_coll_hit_moby; /* the moby that the last collision test hit, 0 for the ground of the level */
/* The array of all mobys, by bytes. */
extern char *veldin2_moby_table MACRO_ADDR;
extern s16 *veldin2_moby_groups[]; /* lists of numbers in it; the last one of a list has GROUP_END */
extern LevelCuboid *veldin2_cuboids MACRO_ADDR; /* the cuboids of the level */


/* The entries of veldin2_moby_groups[]. A moby is 256 bytes. */
#define GROUP_END 0x8000
#define GROUP_MOBY(entry) (((entry) & 0x7FFF) << 8)

/* Classes that enums/moby_class.h does not have. The names say what they do in the code. */
#define TALL_SCENERY_CLASS MOBY_CLASS_BURSTING_SCENERY /* breaks into fire and smoke 6 m high; the others fly away */


/* PartType02Spawn: the texture brightens what is behind it. */
#define PART_TEXTURE_ADDS 0x10000

/* ---- Rockets of the rocket tank ---- */

/* A rocket of the rocket tank (MOBY_CLASS_ROCKET_41) */
struct TankRocketVars {
    Vec4f velocity; /* 0x00 per frame */
    s16 timer; /* 0x10 ticks until it explodes */
    s16 homing; /* 0x12 1: flies at the hero */
    Moby *owner; /* 0x14 it cannot hit this moby */
};

/* KEPT: the header has these functions with other types of arguments, and that gives other code. */
extern void InitDirectionalHitQuery_v(HitInfo *hit, Moby *source, int flags, void *push,
                                      float damage) __asm__("func_L00_0025A8C0");

extern unsigned char *rocket_smoke_texture_ptr;

/* KEPT: a vector as one struct, set and copied at once. */
typedef struct {
    float v[4];
} __attribute__((aligned(16))) QVec;

/* Flies on, or turns to the hero, with smoke and sparks behind it. Explodes when it hits something or after 4 seconds;
   one that got nearer to the hero than 0.1 is just gone. */
void rocket_tank_rocket_update(Moby *moby) {
    float next_pos[4];
    HitInfo hit;
    float push[4];
    float smoke_velocity[4];
    float place[4];
    float spark_velocity[4];
    struct TankRocketVars *vars = (struct TankRocketVars *)moby->pvars;
    float speed;
    float distance;
    Moby *owner;

    moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(360));
    if (vars->homing != 0) {
        speed = FastVecLength(&vars->velocity);
        FastVecSub(&vars->velocity, &g_hero.motion.near_ground_point, &moby->pos);
        distance = FastVecLength(&vars->velocity);
        if (speed < distance) {
            vec_scale_to_length(&vars->velocity, &vars->velocity, speed);
            moby->rot.z = fast_atan2(vars->velocity.x, vars->velocity.y);
            moby->rot.y = -fast_atan2(vector_length_xy(&vars->velocity), vars->velocity.z);
        } else if (distance < 0.1f) {
            DeleteMoby(moby);
            return;
        }
    }
    FastVecAdd(next_pos, &moby->pos, &vars->velocity);
    owner = vars->owner;
    /* From an owner (moby 46) it pushes away from the owner. The tank is of another class, so here it pushes along
       its way. */
    if (owner != 0 && owner->oclass == 46 && owner->state != MOBY_FREE && owner->state != MOBY_DELETED) {
        FastVecSub(push, &moby->pos, &owner->pos);
        push[2] = 0.0f;
        vec_scale_to_length(push, push, 2.0f);
        push[3] = HIT_PUSH_MARK;
    } else {
        vec_scale_to_length(push, &vars->velocity, 2.0f);
    }
    InitDirectionalHitQuery_v(&hit, moby, HIT_HURTS_HERO, push, 2.0f);
    hit.source_class = (unsigned short)moby->oclass;
    if (coll_line(&moby->pos, next_pos, 0, vars->owner, &hit) != 0 || FastDecTimer(&vars->timer) != 0) {
        spawn_explosion(moby, vars, &moby->pos, 1.5f, 1.0f, 10, 6, 4, 1.0f, 0.5f, 9.0f, 0.5f, 0, 0.0f, 0, 0, -1, 0);
        DeleteMoby(moby);
    } else {
        Particle *smoke;
        qcopy(&moby->pos, next_pos);
        random_vector(smoke_velocity, g_frame_time * 0.1f, g_frame_time * 0.2f);
        /* Somewhere on the way that it makes in this frame, so that the smoke has no gaps. */
        FastVecScale(place, &vars->velocity, random_float_between(0.0f, 1.0f));
        FastVecAdd(place, place, &moby->pos);
        smoke = spawn_cloud_particle(place, smoke_velocity, scale_ticks(10), 127, 0x606060, 3, 40000.0f, 1000.0f, 1.0f,
                                     -0.0002f, 0.0f);
        if (smoke != 0) {
            smoke->texture = *rocket_smoke_texture_ptr;
            smoke->blend = PART_BLENDS;
        }
        *(QVec *)spark_velocity = (QVec){{0.0f, 0.0f, 0.0f, 0.0f}};
        spark_velocity[2] = 0.02f;
        transform_vector_by_basis(spark_velocity, spark_velocity, &moby->rot_row0);
        spawn_spark_particle(place, spark_velocity, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(10), 1, 20000.0f);
    }
}

/* Fires a rocket of the rocket tank, three times as large as its class. `velocity` is per frame; homing: 1 flies at the
   hero. */
char *create_class_29_moby(char *owner, float *pos, float *velocity, int homing) {
    Moby *moby = CreateMoby(MOBY_CLASS_ROCKET_41);
    if (moby != 0) {
        struct TankRocketVars *vars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        /* the light on the owner */
        *(long *)&moby->spawn_frame = *(long *)&((Moby *)owner)->spawn_frame;
        moby->scale = moby->scale * 3.0f;
        qcopy(&moby->pos, pos);
        vars = (struct TankRocketVars *)moby->pvars;
        qcopy(&vars->velocity, velocity);
        vars->timer = scale_ticks(240);
        vars->homing = homing;
        vars->owner = (Moby *)owner;
        moby->rot.z = fast_atan2(velocity[0], velocity[1]);
        moby->rot.y = -fast_atan2(vector_length_xy(velocity), velocity[2]);
    }
    return moby;
}

/* ---- Rockets of the boss ---- */

/* A rocket of the boss (MOBY_CLASS_ROCKET_564) */
struct BossRocketVars {
    Vec4f velocity; /* 0x00 per frame: the way it starts */
    Vec4f target; /* 0x10 */
    u8 pad_20[4];
    f32 swing_yaw; /* 0x24 radians that it aims past the target: its way is a curve */
    f32 swing_pitch; /* 0x28 */
    s32 frame; /* 0x2C */
    s32 turn_frames; /* 0x30 until then it still partly flies the way it started: half of `frames` */
    s32 frames; /* 0x34 it gets there after these */
    s32 flags; /* 0x38 ROCKET_* */
};

extern void spawn_rocket_trail_effects(void *, void *);
extern void spawn_rocket_explosion(void *, void *);
extern void draw_rocket_target_pulse_quad();
extern float rocket_target_pulse_lead_time SDATA(rocket_target_pulse_lead_time); /* 60 */

/* Flies in a curve to its target: it aims past it by swing_yaw and swing_pitch, and gets there after `frames` frames.
   Explodes there or when it hits Giant Clank or a drone; other mobys do not stop it. It is gone when a camera takes
   over from the player. */
void rocket_moby_update(Moby *moby) {
    struct BossRocketVars *vars = (struct BossRocketVars *)moby->pvars;
    float to_target[4];
    float step[4];
    float angles[4];
    float old_pos[4];
    float heading[12];
    float swing[12];
    float heading_inverse[16];
    float part, pitch_or_frames_left, frame_time;
    int hit;
    if (g_hero.state.current == HERO_STATE_STAND_STILL || veldin2_game_mode == GAME_MODE_CUTSCENE) {
        DeleteMoby(moby);
    } else if (moby->state == 0) {
        qcopy(old_pos, &moby->pos);
        part = IntToFloat(vars->frame);
        part = part / IntToFloat(vars->turn_frames);
        if (1.0f < part) {
            part = 1.0f;
        }
        /* The straight way in the frames that are left, turned by the swing as seen along that way. */
        FastVecSub(to_target, &vars->target, &moby->pos);
        FastVecScale(to_target, to_target, 1.0f / IntToFloat(vars->frames - vars->frame));
        clear_u64_value(angles);
        angles[2] = fast_atan2(to_target[0], to_target[1]);
        euler_rotation_basis(heading, angles);
        matrix_from_basis_rows(heading_inverse, heading);
        clear_u64_value(angles);
        angles[2] = vars->swing_yaw;
        angles[1] = vars->swing_pitch;
        euler_rotation_basis(swing, angles);
        transform_vector_by_basis(to_target, to_target, heading_inverse);
        transform_vector_by_basis(to_target, to_target, swing);
        transform_vector_by_basis(to_target, to_target, heading);
        lerp_vector(step, &vars->velocity, to_target, part);
        spawn_rocket_trail_effects(moby, step);
        FastVecAdd(&moby->pos, &moby->pos, step);
        moby->rot.z = fast_atan2(step[0], step[1]);
        pitch_or_frames_left = fast_atan2(vector_length_xy(step), step[2]);
        frame_time = g_frame_time;
        moby->rot.y = -pitch_or_frames_left;
        moby->rot.x = FastAddRots(moby->rot.x, frame_time * DEG(1080));
        vars->frame = vars->frame + 1;
        hit = coll_line(old_pos, &moby->pos, 0, moby, 0);
        if (hit) {
            Moby *hit_moby = (Moby *)veldin2_coll_hit_moby;
            if (hit_moby != 0) {
                short hit_class = hit_moby->oclass;
                if (hit_class == MOBY_CLASS_DRONE) {
                    vars->flags = vars->flags & ROCKET_IS_HARMLESS;
                } else if (hit_class != MOBY_CLASS_GIANT_CLANK) {
                    hit = 0;
                }
            }
        }
        if (vars->frame == vars->frames || hit) {
            spawn_rocket_explosion(moby, step);
            DeleteMoby(moby);
        } else if (vars->flags & ROCKET_SHOWS_TARGET) {
            pitch_or_frames_left = (float)(vars->frames - vars->frame);
            if (pitch_or_frames_left <= scale_by_frame_scale_sq(rocket_target_pulse_lead_time)) {
                AddDrawCallback(draw_rocket_target_pulse_quad, moby);
            }
        }
    }
}

extern float rocket_scale SDATA(rocket_scale); /* 5 */

/* Fires a rocket of the boss. `velocity` is per frame, the angles are radians, `flags` ROCKET_*.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002d5348. */
char *create_rocket_moby(float *pos, float *velocity, float *target, float swing_yaw, float swing_pitch, int frames,
                         int flags) {
    Moby *moby = CreateMoby(MOBY_CLASS_ROCKET_564);
    if (moby != 0) {
        struct BossRocketVars *vars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        set_moby_color(moby, 192, 192, 192);
        moby->scale = moby->scale * rocket_scale;
        qcopy(&moby->pos, pos);
        vars = (struct BossRocketVars *)moby->pvars;
        qcopy(&vars->velocity, velocity);
        qcopy(&vars->target, target);
        vars->swing_yaw = swing_yaw;
        vars->swing_pitch = swing_pitch;
        vars->frame = 0;
        vars->frames = frames;
        vars->turn_frames = frames >> 1;
        vars->flags = flags;
        moby->rot.z = fast_atan2(velocity[0], velocity[1]);
        moby->rot.y = -fast_atan2(vector_length_xy(velocity), velocity[2]);
        Moby_PlaySound(0, 0, (int)moby);
    }
    return moby;
}

/* Smoke and a spark somewhere on the way (`step`) that a rocket of the boss makes in this frame. */
void spawn_rocket_trail_effects(void *rocket, void *step) {
    Moby *moby = rocket;
    float smoke_velocity[4];
    float place[4];
    float spark_velocity[4];
    Particle *smoke;
    random_vector(smoke_velocity, g_frame_time * 0.1f, g_frame_time * 0.2f);
    FastVecScale(place, step, random_float_between(0.0f, 1.0f));
    FastVecAdd(place, place, &moby->pos);
    smoke = spawn_cloud_particle(place, smoke_velocity, scale_ticks(20), 127, 0x606060, 3, 40000.0f, 1000.0f, 1.0f,
                                 -0.0002f, 0.0f);
    if (smoke != 0) {
        smoke->texture = *rocket_smoke_texture_ptr;
        smoke->blend = PART_BLENDS;
    }
    *(long long *)spark_velocity = 0;
    spark_velocity[2] = 0.02f;
    transform_vector_by_basis(spark_velocity, spark_velocity, &moby->rot_row0);
    spawn_spark_particle(place, spark_velocity, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(20), 1, 20000.0f);
}

extern float rocket_explosion_damage SDATA(rocket_explosion_damage); /* 3 */

/* KEPT: as InitDirectionalHitQuery_v. */
extern void spawn_explosion_x(void *, void *, void *, float, float, int, int, int, int, int, float, float, float, float,
                              float, int, int, int) __asm__("func_L00_0025F4A8");

/* The explosion of a rocket of the boss. Giant Clank gets a second hit from it. */
void spawn_rocket_explosion(void *rocket, void *step) {
    Moby *moby = rocket;
    float way[4];
    float *way_copy = way;
    int flags;
    float glow_size, smoke_size, shake, radius;
    *(QVec *)way_copy = *(QVec *)step;
    flags = ((struct BossRocketVars *)moby->pvars)->flags;
    shake = (flags & ROCKET_IS_BIG) ? 2.0f : 0.75f;
    glow_size = (flags & ROCKET_IS_BIG) ? 4.0f : 2.0f;
    smoke_size = (flags & ROCKET_IS_BIG) ? 2.0f : 1.0f;
    radius = (flags & ROCKET_IS_HARMLESS) ? 0.0f : 1.5f;
    spawn_explosion_x(moby, way_copy, &moby->pos, radius, 1.0f, 20, 6, 32, 1, 0, glow_size, smoke_size, 9.0f, shake,
                      5.0f, 0, -1, 0);
    if (radius != 0.0f) {
        if ((unsigned char)hero_globals_base[11969] == HERO_AS_GIANT_CLANK) {
            MobySphereHitDirectional((int)moby, 2.0f, &moby->pos, 2, rocket_explosion_damage, 1.0f, HIT_KIND_WRENCH, 1,
                                     0);
        }
    }
}

/* GS_REG_ALPHA of the mark, in its four parts: GS_BLEND_MIX */
extern int rocket_target_pulse_blend_minuend_selector_gp SDATA(rocket_target_pulse_blend_minuend_selector_gp);
extern int rocket_target_pulse_blend_subtrahend_selector_gp SDATA(rocket_target_pulse_blend_subtrahend_selector_gp);
extern int rocket_target_pulse_blend_alpha_factor_selector_gp SDATA(rocket_target_pulse_blend_alpha_factor_selector_gp);
extern int rocket_target_pulse_blend_addend_selector_gp SDATA(rocket_target_pulse_blend_addend_selector_gp);
extern int rocket_target_pulse_color_a SDATA(rocket_target_pulse_color_a); /* red */
extern int rocket_target_pulse_color_b SDATA(rocket_target_pulse_color_b); /* yellow */
extern float sparkle_quad_corners[];
extern float sparkle_quad_uvs[];

/* Draws the mark on the target of a rocket; it goes from red to yellow and back in 16 frames. */
void draw_rocket_target_pulse_quad(Moby *moby) {
    struct BossRocketVars *vars = (struct BossRocketVars *)moby->pvars;
    /* KEPT: a WorldQuad in four parts */
    float corners[16];
    int colors[4];
    float uvs[8];
    long registers[4];
    float *uv_from;
    float *corner_from;
    float phase;
    int i, color;
    float *corner_to;
    int *color_to;
    float *u_to;
    float *v_to;
    long tex0;

    phase = FastSin(FastNormalizeAngle((float)(vars->frame & 0xF) * (1.0f / 16) * 6.28318f));
    color = FastTweenColor(rocket_target_pulse_color_a, rocket_target_pulse_color_b, (phase + 1.0f) * 0.5f);
    tex0 = GetEffectTex(13);
    registers[1] = tex0;
    registers[2] = GS_TEX1_SMOOTH;
    registers[3] =
        (rocket_target_pulse_blend_minuend_selector_gp | ((long)rocket_target_pulse_blend_subtrahend_selector_gp << 2) |
         ((long)rocket_target_pulse_blend_alpha_factor_selector_gp << 4) |
         ((long)rocket_target_pulse_blend_addend_selector_gp << 6)) |
        GS_BLEND_FIXED(128);
    registers[0] = GS_CLAMP_REPEAT;
    {
        float *first_corner = sparkle_quad_corners;
        float *first_uv = sparkle_quad_uvs;
        uv_from = first_uv;
        corner_from = first_corner;
    }
    v_to = uvs + 1;
    u_to = uvs;
    color_to = colors;
    corner_to = corners;
    for (i = 3; i >= 0; i--) {
        FastVecAdd(corner_to, corner_from, &vars->target);
        corner_from += 4;
        corner_to[3] = 1.0f;
        corner_to += 4;
        *color_to++ = color;
        *u_to = uv_from[0];
        *v_to = uv_from[1];
        uv_from += 2;
        u_to += 2;
        v_to += 2;
    }
    draw_world_quad(corners, 0, 0);
}

/* ---- Mines ---- */

extern int CarriedMobyUpdate(void *moby, void *knockback); /* step_moby_motion with the normal animations */
extern float mine_pitch SDATA(mine_pitch); /* 2.5 */
extern short mine_suck_anims; /* the animations for SuckRecord.anims: 2 for all */
extern Moby *g_hero_moby NOT_SDA;

/* Moby.state of a mine */
enum MineState {
    MINE_STARTS = 0,
    MINE_FLIES = 1,
    MINE_SETTLES = 2, /* on the ground, it tips upright */
    MINE_STANDS = 3, /* and slides to a target that is near */
    MINE_IN_SUCK_CANNON = 4,
    MINE_IS_FREE = 5 /* hidden, until the boss throws it */
};

/* A mine (MOBY_CLASS_MINE_568). They are placed in the level, and the boss throws them again and again. */
struct MineVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 its velocity is how the mine slides */
    SuckRecord suck; /* 0x60 */
    Knockback knockback; /* 0x110 */
    Vec4f landing; /* 0x170 */
    Vec4f velocity; /* 0x180 per frame, while it flies */
    u8 pad_190[4];
    s32 timer; /* 0x194 ticks until it explodes */
    s32 launcher; /* 0x198 the moby that threw it; nothing here reads it */
    s32 explodes_now; /* 0x19C */
};

#define MINE_GRAVITY 10.0f
#define MINE_SEES 6.0f /* a target nearer than this */

#define MOBY_FLAG_1000 0x1000 /* set while the mine is in use; what it does is not known */

/* A mine: flies in a high curve to its place, tips upright, and then slides to the hero, or to a decoy, that comes
   near. */
void update_mine_568_moby(Moby *moby) {
    struct MineVars *vars = (struct MineVars *)moby->pvars;
    float v[4];
    update_mine_explosion(moby);
    switch (moby->state) {
        case MINE_STARTS:
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_FLAG_1000;
            vars->suck.anims = (u8 *)&mine_suck_anims;
            vars->info.aim_height = 0.05f;
            moby->state = MINE_IS_FREE;
            break;
        case MINE_FLIES:
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            vars->velocity.z -= g_frame_time_sq * MINE_GRAVITY;
            if (moby->pos.z < vars->landing.z) {
                moby->pos.z = vars->landing.z;
                moby->state = MINE_SETTLES;
                /* from here on: how fast it tips, in radians per frame. It ends when the whole pitch is done. */
                vars->velocity.z = -(mine_pitch * 2.0f * g_frame_time);
            }
            break;
        case MINE_SETTLES: {
            float tip = ApproachValue(&vars->velocity.z, 0.0f, mine_pitch * 2.0f * g_frame_time_sq);
            moby->rot.y += tip;
            v[0] = FastCos(moby->rot.z) * tip;
            v[1] = FastSin(moby->rot.z) * tip;
            v[2] = 0.0f;
            FastVecAdd(&moby->pos, &moby->pos, v);
            if (vars->velocity.z == 0.0f) {
                if (moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(12));
                }
                moby->state = MINE_STANDS;
                moby->hit_slot = MOBY_NO_HIT;
            }
            break;
        }
        case MINE_STANDS:
            if (moby->next_seq == 1 && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, 2, 0, scale_ticks(12));
            }
            if (moby->visible) {
                TargetLock lock;
                float old_pos[4];
                int result = FindNearestTargetMoby((char *)moby, &lock, MINE_SEES);
                Moby *target;
                Vec4f *slide;
                if (result == LOCK_NONE)
                    return;
                target = lock.moby;
                if (target == 0)
                    return;
                if (vec_distance_xy(&moby->pos, &target->pos) < MINE_SEES) {
                    float max_speed = g_frame_time * 3.0f;
                    float max_accel = g_frame_time_sq * 6.0f;
                    qcopy(old_pos, &moby->pos);
                    FastVecSub(v, &lock.moby->pos, &moby->pos);
                    v[2] = -(g_frame_time_sq * MINE_GRAVITY);
                    if (max_accel < vector_length_xy(v)) {
                        vec_set_length_xy(v, v, max_accel);
                    }
                    slide = &vars->info.velocity;
                    FastVecAdd(slide, slide, v);
                    if (max_speed < vector_length_xy(slide)) {
                        vec_set_length_xy(slide, slide, max_speed);
                    }
                    MoveMobyWithCollision((int)moby, (int)slide, 0.0f, 0.5f, 0.0f, 0);
                    /* what is left of it after walls and the ground */
                    FastVecSub(slide, &moby->pos, old_pos);
                    if (0.0f < vars->info.velocity.z) {
                        vars->info.velocity.z = 0.0f;
                    } else if (vars->info.velocity.z < -max_speed) {
                        vars->info.velocity.z = -max_speed;
                    }
                    if (lock.moby != g_hero_moby) {
                        /* The hero sets it off by touching it. */
                        if (fast_vec_dist(&lock.moby->pos, &moby->pos) < 2.0f) {
                            vars->explodes_now = 1;
                        }
                    }
                }
            }
            break;
        case MINE_IN_SUCK_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knockback)) {
                moby->state = MINE_STANDS;
                vars->suck.state = SUCK_FREE;
            }
            break;
    }
}

/* The boss throws a free mine of group `group` from `from` to `to`, `speed` metres per frame over the ground; it
   explodes after `life` frames. `to` is raised by 0.75 m, for the caller too. Returns the mine, 0 when none is free. */
char *launch_mine_568_moby_from_list(float speed, int launcher, int group, float *from, float *to, int life) {
    float v[4];
    float pitch;
    float gravity;
    char *found = 0;
    s16 *entry = veldin2_moby_groups[group];
    Moby *moby;
    struct MineVars *vars;
    if (entry == 0) {
        return 0;
    }
    {
        char *mobys = veldin2_moby_table;
        unsigned short number;
        do {
            number = *entry;
            {
                Moby *mine = (Moby *)(mobys + GROUP_MOBY(number));
                if (mine->oclass == MOBY_CLASS_MINE_568) {
                    if (mine->state == MINE_IS_FREE) {
                        found = (char *)mine;
                    }
                }
            }
            entry++;
        } while ((short)number >= 0);
    }
    moby = (Moby *)found;
    if (moby != 0) {
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = MINE_FLIES;
        moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_FLAG_1000;
        moby->command = 0;
        moby->collision = moby->pclass->collision;
        if (moby->next_seq != 0) {
            MobyBlendAnimation(moby, 0, 0, 1);
        }
        qcopy(&moby->pos, from);
        pitch = mine_pitch;
        *(int *)&moby->rot.x = 0;
        moby->rot.y = -pitch;
        to[2] = to[2] + 0.75f;
        /* It lands before the place: tipping upright brings it there. */
        FastVecSub(v, to, from);
        vec_set_length_xy(v, v, vector_length_xy(v) - mine_pitch);
        FastVecAdd(v, v, from);
        vars = (struct MineVars *)moby->pvars;
        qcopy(&vars->landing, v);
        FastVecSub(&vars->velocity, v, from);
        *(int *)&vars->velocity.z = 0;
        vec_scale_to_length(&vars->velocity, &vars->velocity, speed);
        gravity = g_frame_time_sq * MINE_GRAVITY;
        vars->suck.state = SUCK_FREE;
        vars->velocity.z = get_jump_rise_speed(from, v, 0, speed, -gravity);
        moby->rot.z = fast_atan2(vars->velocity.x, vars->velocity.y);
        vars->timer = life;
        vars->launcher = launcher;
        vars->explodes_now = 0;
        Moby_PlaySound(0, 0, (int)moby);
    }
    return (char *)moby;
}


/* KEPT: the header has it with another type. */
void func_L18_002D7310_r(Moby *m) __asm__("func_L18_002D7310");

/* Hides a mine until it is thrown again. */
#define FREE_MINE(m)                                                                                  \
    (m)->state = MINE_IS_FREE;                                                                        \
    *(short *)&(m)->flags = (*(short *)&(m)->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_FLAG_1000; \
    (m)->collision = 0;

/* update_mine_explosion: does a mine explode in this frame? With damage when the hero touches it or when it came
   to a decoy; without damage when it was hit, when its time is over, or when it is still in the air and the hero is
   less than 2 m from it. When a camera takes over from the player it is just gone.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002d5f20. */
void func_L18_002D7310_r(Moby *m) {
    struct MineVars *vars = (struct MineVars *)m->pvars;
    Hero *h;
    int hit;
    if (m->state == MINE_IS_FREE || m->state == MINE_STARTS || m->state == MINE_IN_SUCK_CANNON)
        return;
    h = &g_hero;
    if (h->state.current == HERO_STATE_STAND_STILL) {
        FREE_MINE(m)
        return;
    }
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    m->hit_slot = MOBY_NO_HIT;
    if (h->coll_hit_moby == (u8 *)m || *(Moby **)&h->moby_ahead == m || vars->explodes_now != 0) {
        spawn_explosion(m, veldin2_zero_vec, 0, 1.5f, 1.0f, 20, 6, 32, 3.0f, 1.5f, 9.0f, 1.5f, 1, 0.0f, 1, 0, -1, 0);
        FREE_MINE(m)
        return;
    }
    if (fast_dec_timer(&vars->timer) == 0 && hit == 0) {
        if (m->state != MINE_FLIES)
            return;
        if (!(vec_distance_xy(&m->pos, &h->motion) < 2.0f))
            return;
    }
    spawn_explosion(m, veldin2_zero_vec, 0, 0.0f, 0.0f, 5, 2, 8, 1.0f, 0.5f, 9.0f, 0.5f, 1, 0.0f, 0, 0, -1, 0);
    FREE_MINE(m)
}

extern int process_moby_suck_cannon_suction(void *moby, void *muzzle, void *cannon);

/* SuckHooks.pull of a mine: only one that has settled can be taken. While the cannon has it, its state waits in
   Moby.command. Returns a SuckState.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002d6108. */
int mine_suck_pull(Moby *m, void *muzzle, void *cannon) {
    struct MineVars *vars = (struct MineVars *)m->pvars;
    int pull = process_moby_suck_cannon_suction(m, muzzle, cannon);
    if (pull != SUCK_FREE) {
        unsigned char state = m->state;
        if ((unsigned)(state - MINE_STANDS) < 2) { /* MINE_STANDS or MINE_IN_SUCK_CANNON */
            pull = SUCK_RISES;
            if (state != MINE_IN_SUCK_CANNON) {
                m->command = state;
                m->state = MINE_IN_SUCK_CANNON;
            }
        } else {
            vars->suck.state = SUCK_FREE;
            pull = SUCK_FREE;
        }
    } else {
        long state = m->state;
        if (state == MINE_IN_SUCK_CANNON) {
            m->state = m->command;
        }
    }
    return pull;
}

extern int store_moby_in_suck_cannon(Moby *, void *, void *, float);

/* SuckHooks.store of a mine: it goes into the cannon, or, when that did not work, on with what it did.
   The other hooks (store, cancel, fire) that look like this one in other classes were made into one: each calls its own
   function, the fire with (moby, velocity, target, height), so the arguments go on as they came (retail touches none of
   a1, a2 and $f12 before its call). */
int mine_suck_store(Moby *moby, void *velocity, void *target, float height) {
    int taken = store_moby_in_suck_cannon(moby, velocity, target, height);
    if (taken != 0) {
        moby->state = MINE_IN_SUCK_CANNON;
    } else if (moby->state == MINE_IN_SUCK_CANNON) {
        moby->state = moby->command;
    }
    return taken;
}

/* SuckHooks.end of a mine: the shot is over and the mine is free, for the boss to throw. */
void free_mine(Moby *moby) {
    u16 flags;
    moby->state = MINE_IS_FREE;
    if (moby->next_seq != 0) {
        MobyBlendAnimation(moby, 0, 0, scale_ticks(10));
    }
    flags = moby->flags;
    moby->visible = 0;
    flags |= MOBY_HIDDEN;
    moby->collision = 0;
    flags &= 0xFFFF & ~MOBY_FLAG_1000;
    moby->flags = flags;
}

/* ---- The rails of the last arena ---- */

char *create_nanotech_ball(void *pos);

/* A rail that the hero can grind on */
typedef struct GrindRail {
    u8 pad_00[12];
    f32 weight; /* 0x0C 0: the hero cannot get onto it */
    Spline *path; /* 0x10 */
    u8 pad_14[12];
} GrindRail;

/* The moby that watches the rails (moby 582). Each rail is there twice, once for each way. */
struct RailJunctionVars {
    struct {
        GrindRail *first;
        GrindRail *second;
    } pair[4]; /* 0x00 second ends where first begins */
    struct {
        f32 first;
        f32 second;
    } weight[4]; /* 0x20 their weights from the level */
    s32 nanotech_place[2]; /* 0x40 in veldin2_cuboids */
};

extern GrindRail *l18_splines MACRO_ADDR;
extern s32 path_link_count MACRO_ADDR;

/* Lets the hero onto only one rail of each pair, the one that begins nearer, so that every ride goes away from where
   it started. Puts nanotech at two places in the first frame.
   (It would never end if the level had fewer than four pairs.)
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002d62e8. */
void grind_rail_junction_update(Moby *moby) {
    struct RailJunctionVars *vars = (struct RailJunctionVars *)moby->pvars;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    f32 to_first;

    switch (moby->state) {
        case MOBY_STARTS:
            moby->state = MOBY_RUNS;
            moby->update_dist = 255;
            n = 0;
            do {
                for (i = 0; i < path_link_count; i++) {
                    if (l18_splines[i].weight == 0.0f) {
                        continue;
                    }
                    vars->pair[n].first = &l18_splines[i];
                    vars->weight[n].first = l18_splines[i].weight;
                    for (j = 0; j < path_link_count; j++) {
                        if (l18_splines[j].weight == 0.0f) {
                            continue;
                        }
                        if (fast_vec_dist(&l18_splines[i].path->points[0],
                                          &l18_splines[j].path->points[l18_splines[j].path->count - 1]) < 0.5f) {
                            vars->pair[n].second = &l18_splines[j];
                            vars->weight[n].second = l18_splines[j].weight;
                            l18_splines[j].weight = 0.0f;
                            l18_splines[i].weight = 0.0f;
                            n++;
                            break;
                        }
                    }
                }
            } while (n < 4);
            for (n = 0; n < 2; n++) {
                create_nanotech_ball(&veldin2_cuboids[vars->nanotech_place[n]].pos);
            }
            break;
        case MOBY_RUNS:
            g_hero.rail_catch_grace = 5;
            for (k = 0; k < 4; k++) {
                if (g_hero.state.control_mode == HERO_MODE_GRIND &&
                    (g_hero.rail_spline == vars->pair[k].first->path ||
                     g_hero.rail_spline == vars->pair[k].second->path)) {
                    continue;
                }
                to_first = vec_distance_xy(&g_hero.motion.pos, &vars->pair[k].first->path->points[0]);
                if (to_first < vec_distance_xy(&g_hero.motion.pos, &vars->pair[k].second->path->points[0])) {
                    vars->pair[k].first->weight = vars->weight[k].first;
                    vars->pair[k].second->weight = 0.0f;
                } else {
                    vars->pair[k].first->weight = 0.0f;
                    vars->pair[k].second->weight = vars->weight[k].second;
                }
            }
            break;
    }
}

/* ---- The green locks of the Thruster Pack ---- */

extern float green_thruster_lock_scale SDATA(green_thruster_lock_scale); /* 2 */
/* How high the button stands above its place. */
extern float green_thruster_lock_active_height SDATA(green_thruster_lock_active_height); /* -1 */
extern float green_thruster_lock_idle_height SDATA(green_thruster_lock_idle_height); /* -2.8 */

/* A green lock round the last arena (MOBY_CLASS_THRUSTER_PACK_LOCK_GREEN): a button under two doors. The boss opens
   the doors and the button comes up; a power slam on it closes it again. */
struct GreenLockVars {
    Vec4f base; /* 0x00 on the ground */
    f32 base_z; /* 0x10 */
    Moby *left_door; /* 0x14 */
    Moby *right_door; /* 0x18 */
    Moby *frame; /* 0x1C */
    f32 opening; /* 0x20 how far each door is out, metres */
    f32 opening_goal; /* 0x24 0: closes */
    f32 speed; /* 0x28 of the doors, or of the button: they move one after the other */
    s32 open_timer; /* 0x2C ticks until it closes by itself */
    s32 stays_open; /* 0x30 */
    f32 button_height; /* 0x34 above base_z */
    s32 is_on_moby; /* 0x38 it stands on an arena that falls: it goes away in scene 3 */
};

#define GREEN_LOCK_OPEN 1.5f /* opening_goal */

/* Puts one door at the side of the lock where it looks, `opening` out and a little down. */
#define PLACE_DOOR(door)                                                      \
    if (door != 0) {                                                          \
        vec_scale_to_length(&(door)->pos, &(door)->rot_row1, -vars->opening); \
        vec_scale_to_length(v, &(door)->rot_row2, -vars->opening * 0.2f);     \
        FastVecAdd(&(door)->pos, &(door)->pos, v);                            \
        FastVecAdd(&(door)->pos, &(door)->pos, vars);                         \
        moby_build_matrix(door);                                              \
    }

/* A frame of a green lock. It opens the doors first and then raises the button, and closes in the other order. */
void thruster_pack_lock_green_update(Moby *moby) {
    enum { LOCK_STARTS = 0, LOCK_WORKS = 1 };
    struct GreenLockVars *vars = (struct GreenLockVars *)moby->pvars;
    moby->scale = moby->pclass->scale * green_thruster_lock_scale;
    switch (moby->state) {
        case LOCK_STARTS: {
            moby->pos.z = moby->pos.z + 1.0f;
            moby->collision = 0;
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
            qcopy(&vars->base, &moby->pos);
            if (veldin2_coll_hit_moby != 0) {
                vars->is_on_moby = 1;
            }
            {
                Moby *frame = CreateMoby(MOBY_CLASS_GREEN_LOCK_FRAME);
                frame->update_dist = 64;
                frame->draw_dist = 86;
                frame->visible = 1;
                frame->draw_dist = 86;
                frame->scale = frame->pclass->scale * green_thruster_lock_scale;
                qcopy(&frame->pos, &vars->base);
                qcopy(&frame->rot, &moby->rot);
                moby_build_matrix(frame);
                vars->frame = frame;
            }
            vars->left_door = CreateMoby(MOBY_CLASS_GREEN_LOCK_DOOR);
            vars->left_door->update_dist = 64;
            vars->left_door->draw_dist = 86;
            vars->left_door->visible = 1;
            vars->left_door->scale = vars->left_door->pclass->scale * green_thruster_lock_scale;
            {
                Moby *door = vars->left_door;
                qcopy(&door->rot, &moby->rot);
                moby_build_matrix(door);
            }
            vars->right_door = CreateMoby(MOBY_CLASS_GREEN_LOCK_DOOR);
            vars->right_door->update_dist = 64;
            vars->right_door->draw_dist = 64; /* (BUG: the other parts are drawn as far as 86) */
            vars->right_door->visible = 1;
            vars->right_door->scale = vars->right_door->pclass->scale * green_thruster_lock_scale;
            {
                Moby *door = vars->right_door;
                qcopy(&door->rot, &moby->rot);
                vars->right_door->rot.z = FastAddRots(door->rot.z, 3.1415901f); /* half a turn */
                moby_build_matrix(vars->right_door);
            }
            moby->state = LOCK_WORKS;
            {
                float base_z = moby->pos.z;
                float height = green_thruster_lock_idle_height;
                vars->base_z = base_z;
                vars->button_height = height;
            }
            moby->collision = moby->pclass->collision;
            break;
        }
        case LOCK_WORKS: {
            float v[4];
            if (veldin2_game_mode == GAME_MODE_CUTSCENE) {
                if (vars->is_on_moby != 0) {
                    if (veldin2_scene_number == 3) {
                        if (vars->left_door != 0)
                            DeleteMoby(vars->left_door);
                        if (vars->right_door != 0)
                            DeleteMoby(vars->right_door);
                        if (vars->frame != 0)
                            DeleteMoby(vars->frame);
                        DeleteMoby(moby);
                    }
                }
            }
            if (vars->opening_goal != 0.0f) {
                if ((vars->stays_open == 0 && fast_dec_timer(&vars->open_timer) == 2) ||
                    (veldin2_game_mode == GAME_MODE_CUTSCENE && veldin2_scene_number >= 4)) {
                    Moby_PlaySound(0, 0, (int)moby);
                    vars->opening_goal = 0;
                }
                {
                    /* (BUG: the hero does not have to be on this lock: a slam anywhere closes every open one) */
                    Hero *h = &g_hero;
                    if (h->air_frames.s == 0 && h->state.current == HERO_STATE_THRUSTER_SLAM) {
                        Moby_PlaySound(0, 0, (int)moby);
                        vars->opening_goal = 0;
                    }
                }
            }
            if (vars->opening_goal != 0.0f) {
                if (vars->opening != vars->opening_goal) {
                    ApproachWithVelocity(&vars->opening, &vars->speed, vars->opening_goal, g_frame_time_sq * 4.0f,
                                         g_frame_time_sq * 4.0f, g_frame_time * 4.0f);
                } else {
                    float per_frame_sq = g_frame_time_sq;
                    ApproachWithVelocity(&vars->button_height, &vars->speed, green_thruster_lock_active_height,
                                         per_frame_sq * 16.0f, per_frame_sq * 4.0f, g_frame_time * 8.0f);
                }
            } else if (vars->button_height != green_thruster_lock_idle_height) {
                float per_frame_sq = g_frame_time_sq;
                ApproachWithVelocity(&vars->button_height, &vars->speed, green_thruster_lock_idle_height,
                                     per_frame_sq * 16.0f, per_frame_sq * 4.0f, g_frame_time * 8.0f);
            } else {
                ApproachWithVelocity(&vars->opening, &vars->speed, vars->opening_goal, g_frame_time_sq * 4.0f,
                                     g_frame_time_sq * 4.0f, g_frame_time * 4.0f);
            }
            PLACE_DOOR(vars->left_door)
            PLACE_DOOR(vars->right_door)
            moby->pos.z = vars->base_z + vars->button_height;
        }
    }
}

/* Returns the green lock of group `group` whose way from `centre` turns most from the way to `pos` (`centre` is the
   place of the boss, so: the lock behind the boss), or 0. */
void *find_thruster_pack_lock_green_moby_with_largest_xy_angle_in_list(float *centre, float *pos, int group) {
    s16 *entry = veldin2_moby_groups[group];
    char *best = 0;
    float best_turn = 0.0f;
    if (entry == 0)
        return 0;
    while (1) {
        int offset = GROUP_MOBY(*entry);
        if (((Moby *)(offset + (int)veldin2_moby_table))->oclass == MOBY_CLASS_THRUSTER_PACK_LOCK_GREEN) {
            float angle = fast_atan2(centre[0] - pos[0], centre[1] - pos[1]);
            Moby *lock = (Moby *)(offset + (int)veldin2_moby_table);
            float turn = FastDiffRots(angle, fast_atan2(centre[0] - lock->pos.x, centre[1] - lock->pos.y));
            if (best_turn < turn) {
                best_turn = turn;
                best = veldin2_moby_table + offset;
            }
        }
        if (*entry++ < 0)
            return best;
    }
}

/* Returns the green lock of group `group` that is nearest to `pos` and within 255 m, or 0. */
char *find_nearest_thruster_pack_lock_green_moby_in_list(void *pos, int group) {
    s16 *entry = veldin2_moby_groups[group];
    char *best = 0;
    float best_distance = 255.0f;
    if (entry == 0)
        return 0;
    while (1) {
        int offset = GROUP_MOBY(*entry);
        Moby *lock = (Moby *)(offset + (int)veldin2_moby_table);
        if (lock->oclass == MOBY_CLASS_THRUSTER_PACK_LOCK_GREEN) {
            float distance = fast_vec_dist(pos, &lock->pos);
            if (distance < best_distance) {
                best_distance = distance;
                best = veldin2_moby_table + offset;
            }
        }
        if (*entry++ < 0)
            return best;
    }
}

/* Opens every green lock of group `group` until it is slammed. */
void open_green_locks(int group) {
    s16 *entry = veldin2_moby_groups[group];
    if (entry != 0) {
        char *mobys = veldin2_moby_table;
        do {
            int offset = GROUP_MOBY(*entry);
            Moby *moby = (Moby *)(offset + (int)mobys);
            if (moby->oclass == MOBY_CLASS_THRUSTER_PACK_LOCK_GREEN) {
                struct GreenLockVars *vars = (struct GreenLockVars *)moby->pvars;
                vars->stays_open = 1;
                vars->opening_goal = GREEN_LOCK_OPEN;
            }
        } while (*entry++ >= 0);
    }
}

/* Opens a green lock, or keeps it open: it closes by itself a few frames after the last call. */
void keep_green_lock_open(Moby *moby) {
    struct GreenLockVars *vars = (struct GreenLockVars *)moby->pvars;
    vars->open_timer = 5;
    vars->opening_goal = GREEN_LOCK_OPEN;
}

/* ---- The red locks of the Thruster Pack ---- */

extern s32 g_current_level_index MACRO_ADDR;
extern unsigned int gameplay_event_frame_count SDATA(gameplay_event_frame_count);
extern unsigned char menu_item_enabled_115 NOT_SDA; /* special item 13 of the menu (assumed) */
extern struct MoveUsage help_records[];
extern char voice_pool[];

extern float l18_thruster_pack_lock_red_scale_multiplier SDATA(l18_thruster_pack_lock_red_scale_multiplier); /* 2 */
/* How high the button stands above its place while the hero must slam it, and when not. */
extern float l18_thruster_pack_lock_red_grounded_trigger_wait_height_offset
    SDATA(l18_thruster_pack_lock_red_grounded_trigger_wait_height_offset); /* -2 */
extern float l18_thruster_pack_lock_red_approach_height_offset
    SDATA(l18_thruster_pack_lock_red_approach_height_offset); /* -3 */

/* Moby.state of a red lock */
enum RedLockState {
    RED_LOCK_STARTS = 0,
    /* the one of the arena */
    RED_LOCK_DOWN = 1,
    RED_LOCK_UP = 2, /* the time runs */
    RED_LOCK_SLAMMED = 3, /* the boss has not seen it yet */
    /* the one on the way to the arena */
    RED_LOCK_CLOSED = 4,
    RED_LOCK_GOES_DOWN = 5,
    RED_LOCK_PRESSED = 6
};

/* A red lock (MOBY_CLASS_THRUSTER_PACK_LOCK_RED). One stands in the middle of the third arena: it comes up when the
   boss has lost enough health, and the hero has to slam it before the time is over. The other is a switch on the way
   there. */
struct RedLockVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 is_arena_lock; /* 0x60 */
    f32 base_z; /* 0x64 */
    f32 speed; /* 0x68 */
    s32 timer; /* 0x6C ticks until the hero has lost */
    s32 voice; /* 0x70 the alarm, -1 none */
};


/* The play time in units of 10 seconds */
#define USAGE_TIME (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT)

/* KEPT: the function by another name, before it is defined with another type. */
extern void draw_red_lock_countdown_r(void) __asm__("func_L18_002D9488");

/* A frame of a red lock. The one of the arena waits until raise_red_lock, then goes up and shows
   the time; at the end of it the hero has lost: the boss sees that with
   poll_red_lock, and scene 7 plays.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002d7b20. */
void thruster_pack_lock_red_update(Moby *moby) {
    struct RedLockVars *vars = (struct RedLockVars *)moby->pvars;
    int voice;

    switch (moby->state) {
        case RED_LOCK_STARTS:
            vars->base_z = moby->pos.z;
            vars->info.flags |= MOBY_INFO_NO_WALK_GROUND;
            if (vars->is_arena_lock != 0) {
                moby->state = RED_LOCK_DOWN;
                moby->scale = moby->pclass->scale * l18_thruster_pack_lock_red_scale_multiplier;
                return;
            }
            moby->state = RED_LOCK_CLOSED;
            return;
        case RED_LOCK_DOWN:
        case RED_LOCK_SLAMMED:
            ApproachWithVelocity(&moby->pos.z, &vars->speed,
                                 vars->base_z + l18_thruster_pack_lock_red_approach_height_offset,
                                 g_frame_time_sq * 20.0f, g_frame_time_sq * 40.0f, g_frame_time * 20.0f);
            break;
        case RED_LOCK_UP:
            ApproachWithVelocity(&moby->pos.z, &vars->speed,
                                 vars->base_z + l18_thruster_pack_lock_red_grounded_trigger_wait_height_offset,
                                 g_frame_time_sq * 5.0f, g_frame_time_sq * 10.0f, g_frame_time * 20.0f);
            if (g_hero.air_frames.s == 0 && g_hero.ground_moby == moby &&
                g_hero.state.current == HERO_STATE_THRUSTER_SLAM) {
                moby->state = RED_LOCK_SLAMMED;
                Moby_PlaySound(0, 0, (int)moby);
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = (VoicePoolRow *)((unsigned char *)voice_pool + voice * 112);
                    if (row->owner == moby && row->state != VOICE_FREE)
                        Sound_StopSlot(voice);
                }
                vars->voice = -1;
            } else if (g_hero.state.current != HERO_STATE_STAND_STILL) {
                AddDrawCallback(draw_red_lock_countdown_r, moby);
                if (fast_dec_timer(&vars->timer) != 0)
                    drek_boss_camera_move_request = 1;
            }
            break;
        case RED_LOCK_CLOSED:
            if (g_hero.air_frames.s == 0 && g_hero.ground_moby == moby &&
                g_hero.state.current == HERO_STATE_THRUSTER_SLAM) {
                moby->state = RED_LOCK_GOES_DOWN;
                moby->command = 1;
                moby->pos.z -= 1.5f;
                if (g_current_level_index == LEVEL_VELDIN2)
                    menu_item_enabled_115 = 1;
            }
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 2.5f) {
                struct MoveUsage *records = help_records;
                int one = 1;
                /* (BUG: the first index is the id of the text, not a row: it looks at memory far behind the table.
                   Meant was the row, with the bit of this level: the help was shown here.) */
                if ((records[HELP_NEED_THRUSTER_PACK].level_mask & (one << g_current_level_index)) == 0) {
                    /* The first time it only counts. It helps when the last time was more than 18 seconds ago, or
                       in the first 10 seconds of play time (last_time is 0). */
                    if (records[HELP_RECORD_NEED_THRUSTER_PACK].count != 0) {
                        if (scale_ticks(gameplay_event_frame_count) -
                                    records[HELP_RECORD_NEED_THRUSTER_PACK].last_time * USAGE_TIME_UNIT >
                                (int)((float)scale_ticks(18) * 60.0f) ||
                            records[HELP_RECORD_NEED_THRUSTER_PACK].last_time * USAGE_TIME_UNIT == 0) {
                            help_request(HELP_NEED_THRUSTER_PACK, HELP_RECORD_NEED_THRUSTER_PACK);
                        } else if (USAGE_TIME > records[HELP_RECORD_NEED_THRUSTER_PACK].last_time) {
                            records[HELP_RECORD_NEED_THRUSTER_PACK].last_time = USAGE_TIME;
                        }
                    } else {
                        records[HELP_RECORD_NEED_THRUSTER_PACK].count++;
                        if (USAGE_TIME > records[HELP_RECORD_NEED_THRUSTER_PACK].last_time) {
                            records[HELP_RECORD_NEED_THRUSTER_PACK].last_time = USAGE_TIME;
                        }
                        records[HELP_RECORD_NEED_THRUSTER_PACK].level_mask =
                            records[HELP_RECORD_NEED_THRUSTER_PACK].level_mask | (one << g_current_level_index) |
                            USAGE_ANYWHERE;
                    }
                }
            }
            break;
        case RED_LOCK_GOES_DOWN:
            if (ApproachValue(&moby->pos.z, vars->base_z - 1.5f, 0.15f) != 0.0f)
                return;
            moby->state = RED_LOCK_PRESSED;
            break;
    }
}

/* Raises the red lock of the arena for `ticks` frames, with the alarm (sound 18 of the class). One that is up already
   keeps its time. */
void raise_red_lock(Moby *moby, int ticks) {
    struct RedLockVars *vars = (struct RedLockVars *)moby->pvars;
    if (moby->state != RED_LOCK_UP) {
        moby->state = RED_LOCK_UP;
        vars->timer = ticks;
    }
    if (!voice_is_playing(moby, vars->voice)) {
        vars->voice = allocate_voice_for_group_entry(18, 0, moby);
    }
}

/* The red lock goes down again and the alarm stops, as if the hero had slammed it. */
void lower_red_lock(Moby *moby) {
    struct RedLockVars *vars = (struct RedLockVars *)moby->pvars;
    if (moby->state == RED_LOCK_UP) {
        int voice;
        moby->state = RED_LOCK_SLAMMED;
        voice = vars->voice;
        if (voice != -1) {
            VoicePoolRow *row = (VoicePoolRow *)((unsigned char *)voice_pool + voice * 112);
            if (row->owner == moby && row->state) {
                Sound_StopSlot(voice);
            }
        }
        vars->voice = -1;
    }
}

/* What came of a raised red lock: 1 it was slammed (says so only once), -1 the time is over, 0 neither. */
int poll_red_lock(Moby *moby) {
    unsigned char state = moby->state;
    struct RedLockVars *vars = (struct RedLockVars *)moby->pvars;
    if (state == RED_LOCK_SLAMMED) {
        moby->state = RED_LOCK_DOWN;
        return 1;
    }
    if (state == RED_LOCK_UP) {
        if (vars->timer == 0) {
            return -1;
        }
    }
    return 0;
}

/* The end of the function before, once more; nothing calls it. */
INCLUDE_ASM("asm/overlays", func_L18_002D9460);

extern int timer_text_x SDATA(timer_text_x);
extern int timer_text_y SDATA(timer_text_y);
extern int timer_color_dim SDATA(timer_color_dim); /* grey */
extern int timer_color_bright SDATA(timer_color_bright); /* red */
/* The frame, from the place of the text */
extern int timer_frame_top SDATA(timer_frame_top);
extern int timer_frame_bottom SDATA(timer_frame_bottom);
extern int timer_frame_left SDATA(timer_frame_left);
extern int timer_frame_right SDATA(timer_frame_right);
extern int l18_timer_frame_alpha SDATA(l18_timer_frame_alpha);

/* KEPT: another name for the function, declared another way than in the header, for the same code. */
extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

/* Draws the time that is left of a red lock, as 0m:ss:tt, in a colour that blinks once a second. The last digit is
   random. (draw_electric_water_countdown of level 15 is the same.) */
void draw_red_lock_countdown(Moby *moby) {
    char text[8];
    struct RedLockVars *vars = (struct RedLockVars *)moby->pvars;
    float part;
    int color;

    DrawUIFrame(timer_frame_top + timer_text_y, timer_frame_bottom + timer_text_y, timer_frame_left + timer_text_x,
                timer_frame_right + timer_text_x, l18_timer_frame_alpha);
    part = FastSin(IntToFloat(veldin2_frame_count % 60) / 60.0f * 6.28318f) * 3.0f + 0.5f;
    if (part > 1.0f) {
        part = 1.0f;
    } else if (part < 0.0f) {
        part = 0.0f;
    }
    color = FastTweenColor(timer_color_dim, timer_color_bright, part);
    text[0] = '0';
    text[1] = vars->timer / scale_ticks(3600) + '0';
    text[2] = ':';
    text[3] = vars->timer % scale_ticks(3600) / scale_ticks(600) + '0';
    text[4] = vars->timer % scale_ticks(600) / scale_ticks(60) + '0';
    text[5] = ':';
    text[6] = vars->timer % scale_ticks(60) / scale_ticks(6) + '0';
    text[7] = truncate_float_to_s32_r((float)random_integer_below(10)) + '0';
    FontPrintCenterLarge(timer_text_x, timer_text_y, color, (int)text, 8);
}

/* ---- The platforms between the arenas ---- */

extern void update_floating_platform_tilt_and_bob(Moby *moby);

/* Moby.state of a platform */
enum PlatformState {
    PLATFORM_STARTS = 0,
    PLATFORM_FLOATS = 1, /* until the boss comes within 24 m */
    PLATFORM_WAITS = 2, /* until the boss lets it fall */
    PLATFORM_IS_HIT = 3, /* a rocket of the boss is on its way to it */
    PLATFORM_IS_LOOSE = 4, /* it falls when the hero is on it */
    PLATFORM_SINKS = 5
};

/* A floating platform (MOBY_CLASS_FLOATING_PLATFORM_587). A row of them is the way from one arena to the next. */
struct PlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    f32 base_z; /* 0x60 */
    f32 z; /* 0x64 without the bobbing */
    s32 unk_68; /* 0x68 set to 0 and never read here */
    f32 tilt_rate; /* 0x6C radians per frame */
    f32 speed; /* 0x70 up; below 0 it sinks */
    f32 bob_phase; /* 0x74 */
    s32 tilt_ticks; /* 0x78 from the boss: how long it should tilt (assumed); never read here */
    s32 hit_timer; /* 0x7C until the rocket is there */
    s32 falls_near_hero; /* 0x80 when loose, it does not wait for the hero to stand on it, and falls fast */
    s32 is_slow; /* 0x84 it tilts and sinks much slower */
    s32 waits; /* 0x88 starts as PLATFORM_WAITS */
    s32 spark_timer; /* 0x8C */
    u8 pad_90[2];
    s16 voice; /* 0x92 */
};

extern float veldin2_hero_fall_state_height SDATA(veldin2_hero_fall_state_height); /* below it, falling kills */
/* The slow ones are first. Metres per second squared, and degrees per second. */
extern float floating_platform_sink_acceleration_config_84_nonzero_gp
    SDATA(floating_platform_sink_acceleration_config_84_nonzero_gp); /* 0.5 */
extern float floating_platform_sink_acceleration_config_84_zero_gp
    SDATA(floating_platform_sink_acceleration_config_84_zero_gp); /* 2 */
extern float floating_platform_tilt_rate_degrees_config_84_nonzero_gp
    SDATA(floating_platform_tilt_rate_degrees_config_84_nonzero_gp); /* 2 */
extern float floating_platform_tilt_rate_degrees_config_84_zero_gp
    SDATA(floating_platform_tilt_rate_degrees_config_84_zero_gp); /* 20 */
extern float sinking_platform_trigger_radius SDATA(sinking_platform_trigger_radius); /* 10 */
/* How often the hero must have fallen from here before the platforms get slower, and until they do not any more. */
extern float floating_platform_motion_scale_input_start_gp SDATA(floating_platform_motion_scale_input_start_gp); /* 3 */
extern float floating_platform_motion_scale_input_end_gp SDATA(floating_platform_motion_scale_input_end_gp); /* 12 */

/* Help for a player who fell often: `scale` goes from 1 to 2/3. */
#define SCALE_BY_FALLS(scale)                                                                              \
    scale = (IntToFloat(sinking_platform_fall_count) - floating_platform_motion_scale_input_start_gp) /    \
            (floating_platform_motion_scale_input_end_gp - floating_platform_motion_scale_input_start_gp); \
    if (1.0f < scale) {                                                                                    \
        scale = 1.0f;                                                                                      \
    } else if (scale < 0.0f) {                                                                             \
        scale = 0.0f;                                                                                      \
    }                                                                                                      \
    scale = 1.0f - scale * 0.333f;

extern void spawn_floating_platform_sparks(Moby *moby);

/* A frame of a floating platform. The rocket of the boss makes it loose: it tilts and sparks, and falls faster and
   faster when the hero is on it (or near, for some). A hero who goes down with it dies.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002d82c0. */
void SinkingPlatformUpdate(Moby *moby) {
    struct PlatformVars *vars;
    float step[4] __attribute__((aligned(16)));
    float old_rot[4] __attribute__((aligned(16)));
    float tilt_scale;
    float rate;
    float sink_scale;
    float phase;

    vars = (struct PlatformVars *)moby->pvars;
    FastVecScale(step, &moby->pos, -1.0f);
    qcopy(old_rot, &moby->rot);
    switch (moby->state) {
        case PLATFORM_STARTS:
            vars->base_z = moby->pos.z;
            vars->z = moby->pos.z;
            *(int *)&vars->speed = 0;
            vars->unk_68 = 0;
            *(int *)&vars->tilt_rate = 0;
            phase = random_angle_radians();
            vars->ride.flags |= MOBY_RIDE_LEDGE;
            vars->bob_phase = phase;
            if (vars->waits != 0) {
                moby->state = PLATFORM_WAITS;
            } else {
                moby->state = PLATFORM_FLOATS;
            }
            break;
        case PLATFORM_IS_HIT:
            if (fast_dec_timer(&vars->hit_timer) == 0) {
                break;
            }
            SCALE_BY_FALLS(tilt_scale)
            if (vars->is_slow != 0) {
                rate = floating_platform_tilt_rate_degrees_config_84_nonzero_gp * tilt_scale;
            } else {
                rate = floating_platform_tilt_rate_degrees_config_84_zero_gp * tilt_scale;
            }
            vars->tilt_rate = rate * DEG_TO_RAD * g_frame_time;
            moby->state = PLATFORM_IS_LOOSE;
            break;
        case PLATFORM_IS_LOOSE:
            if (moby->visible != 0 && fast_dec_timer(&vars->spark_timer) != 0) {
                spawn_floating_platform_sparks(moby);
                vars->spark_timer = scale_ticks(random_int_between(90, 120));
            }
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0) {
                vars->spark_timer = 0;
                moby->state = PLATFORM_SINKS;
                vars->voice = Moby_PlaySound(1, 0, moby);
            }
            if (vars->falls_near_hero == 0) {
                break;
            }
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < sinking_platform_trigger_radius) {
                moby->state = PLATFORM_SINKS;
                vars->voice = Moby_PlaySound(1, 0, moby);
            }
            break;
        case PLATFORM_SINKS:
            if (moby->visible != 0 && fast_dec_timer(&vars->spark_timer) != 0) {
                spawn_floating_platform_sparks(moby);
                vars->spark_timer = scale_ticks(random_int_between(15, 30));
            }
            SCALE_BY_FALLS(sink_scale)
            if (vars->falls_near_hero != 0 || (vars->waits != 0 && vars->is_slow == 0)) {
                vars->speed -= g_frame_time_sq * 15.0f;
            } else if (vars->is_slow != 0) {
                vars->speed -= floating_platform_sink_acceleration_config_84_nonzero_gp * sink_scale * g_frame_time_sq;
            } else {
                vars->speed -= floating_platform_sink_acceleration_config_84_zero_gp * sink_scale * g_frame_time_sq;
            }
            vars->z += vars->speed;
            if (moby->pos.z < vars->base_z - 10.0f) {
                if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0) {
                    if (g_hero.motion.pos.f[2] < veldin2_hero_fall_state_height &&
                        g_hero.state.current != HERO_STATE_FATAL_FALL) {
                        l18_HeroEnterMoveState(HERO_STATE_FATAL_FALL, 1);
                    }
                }
                vars->speed -= g_frame_time_sq * 13.7f;
                if (moby->pos.z < 15.0f) {
                    DeleteMoby(moby);
                    return;
                }
            }
            break;
        case PLATFORM_FLOATS:
            break;
        case PLATFORM_WAITS:
            break;
        default:
            break;
    }
    update_floating_platform_tilt_and_bob(moby);
    FastVecAdd(step, step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
}

extern float floating_platform_bob_speed SDATA(floating_platform_bob_speed); /* 120 degrees per second */
extern float floating_platform_bob_height SDATA(floating_platform_bob_height); /* 0.3 */

/* Turns a platform on by its tilt rate, no further than 30 degrees while it sinks, 5 while it is loose and else 2, and
   lets it bob up and down. */
void update_floating_platform_tilt_and_bob(Moby *moby) {
    struct PlatformVars *vars = (struct PlatformVars *)moby->pvars;
    float tilt = FastAddRots(moby->rot.y, vars->tilt_rate);
    moby->rot.y = tilt;
    if (moby->state == PLATFORM_SINKS) {
        if (tilt > DEG(30)) {
            moby->rot.y = DEG(30);
        } else if (tilt < -DEG(30)) {
            moby->rot.y = -DEG(30);
        }
    } else if (moby->state == PLATFORM_IS_LOOSE) {
        if (tilt > DEG(5)) {
            moby->rot.y = DEG(5);
        } else if (tilt < -DEG(5)) {
            moby->rot.y = -DEG(5);
        }
    } else {
        if (tilt > DEG(2)) {
            moby->rot.y = DEG(2);
        } else if (tilt < -DEG(2)) {
            moby->rot.y = -DEG(2);
        }
    }
    vars->bob_phase = FastAddRots(vars->bob_phase, floating_platform_bob_speed * DEG_TO_RAD * g_frame_time);
    moby->pos.z = vars->z + floating_platform_bob_height * FastSin(vars->bob_phase);
}

/* The boss flies over the platforms of this group. A waiting one sinks at once. Returns 1 when it floats: then only
   loosen_platform makes it loose. */
int sink_waiting_platform(Moby *moby) {
    if (moby->state == PLATFORM_FLOATS) {
        return 1;
    }
    if (moby->state == PLATFORM_WAITS) {
        moby->state = PLATFORM_SINKS;
    }
    return 0;
}

/* The boss fires at a floating platform; the rocket is there after `ticks` frames. Returns 0 when it does not float. */
int loosen_platform(Moby *moby, int ticks, int unknown) {
    struct PlatformVars *vars = (struct PlatformVars *)moby->pvars;
    if (moby->state == PLATFORM_FLOATS) {
        moby->state = PLATFORM_IS_HIT;
        vars->hit_timer = ticks;
        vars->tilt_ticks = unknown;
        return 1;
    }
    return 0;
}

/* The end of the function before, once more; nothing calls it. */
INCLUDE_ASM("asm/overlays", func_L18_002D9C90);

/* The sparks of a loose platform: speeds per second, sizes (the *_vector_w_*), frames, colours. */
extern float floating_platform_spark_first_vector_length_base_rate_gp
    SDATA(floating_platform_spark_first_vector_length_base_rate_gp);
extern float l18_floating_platform_spark_second_vector_length_base_rate_gp
    SDATA(l18_floating_platform_spark_second_vector_length_base_rate_gp);
extern float floating_platform_spark_second_vector_downward_z_rate_gp
    SDATA(floating_platform_spark_second_vector_downward_z_rate_gp);
extern float floating_platform_spark_vector_length_relative_variation_limit_gp
    SDATA(floating_platform_spark_vector_length_relative_variation_limit_gp);
extern float floating_platform_spark_vector_offset_range_end_rate_gp
    SDATA(floating_platform_spark_vector_offset_range_end_rate_gp);
extern int floating_platform_spark_frame_count_random_span_gp SDATA(floating_platform_spark_frame_count_random_span_gp);
extern int floating_platform_spark_second_frame_count_base_gp SDATA(floating_platform_spark_second_frame_count_base_gp);
extern int floating_platform_spark_third_frame_count_base_gp SDATA(floating_platform_spark_third_frame_count_base_gp);
extern float floating_platform_spark_frame_count_relative_variation_limit_gp
    SDATA(floating_platform_spark_frame_count_relative_variation_limit_gp);
extern float floating_platform_spark_first_vector_w_range_start_gp
    SDATA(floating_platform_spark_first_vector_w_range_start_gp);
extern float floating_platform_spark_first_vector_w_range_end_gp
    SDATA(floating_platform_spark_first_vector_w_range_end_gp);
extern float floating_platform_spark_second_vector_w_range_start_gp
    SDATA(floating_platform_spark_second_vector_w_range_start_gp);
extern float floating_platform_spark_second_vector_w_range_end_gp
    SDATA(floating_platform_spark_second_vector_w_range_end_gp);
extern int floating_platform_spark_initial_color_range_start_gp
    SDATA(floating_platform_spark_initial_color_range_start_gp);
extern int floating_platform_spark_initial_color_range_end_gp SDATA(floating_platform_spark_initial_color_range_end_gp);
extern int floating_platform_spark_second_color_range_start_gp
    SDATA(floating_platform_spark_second_color_range_start_gp);
extern int floating_platform_spark_second_color_range_end_gp SDATA(floating_platform_spark_second_color_range_end_gp);
extern int floating_platform_spark_lookup_index_and_flags_gp SDATA(floating_platform_spark_lookup_index_and_flags_gp);

/* A burst of 5 to 9 sparks somewhere on a platform; they fly up from it and then fall. */
void spawn_floating_platform_sparks(Moby *moby) {
    float pos[4];
    float up[4];
    float start_velocity[4];
    float end_velocity[4];
    float spread[4];
    int count;
    float radius;
    float angle;
    int start_color, end_color, in_ticks, mid_ticks, out_ticks;
    Vec4f *basis = &moby->rot_row0;
    int i;

    count = random_integer_below(5) + 5;
    radius = random_float_between(1.0f, 2.5f);
    angle = random_angle_radians();
    pos[0] = FastCos(angle) * radius;
    pos[1] = FastSin(angle) * radius;
    pos[2] = 0.0f;
    transform_vector_by_basis(pos, pos, basis);
    FastVecAdd(pos, pos, &moby->pos);
    set_vector_unit_z(up);
    transform_vector_by_basis(up, up, basis);
    for (i = 0; i < count; i++) {
        random_vector(spread, 0.0f, floating_platform_spark_vector_offset_range_end_rate_gp * g_frame_time);
        vec_scale_to_length(
            start_velocity, up,
            floating_platform_spark_first_vector_length_base_rate_gp *
                (random_float_between(-floating_platform_spark_vector_length_relative_variation_limit_gp,
                                      floating_platform_spark_vector_length_relative_variation_limit_gp) +
                 1.0f) *
                g_frame_time);
        FastVecAdd(start_velocity, start_velocity, spread);
        vec_scale_to_length(
            end_velocity, start_velocity,
            l18_floating_platform_spark_second_vector_length_base_rate_gp *
                (random_float_between(-floating_platform_spark_vector_length_relative_variation_limit_gp,
                                      floating_platform_spark_vector_length_relative_variation_limit_gp) +
                 1.0f) *
                g_frame_time);
        end_velocity[2] = end_velocity[2] - floating_platform_spark_second_vector_downward_z_rate_gp * g_frame_time;
        start_velocity[3] = random_float_between(floating_platform_spark_first_vector_w_range_start_gp,
                                                 floating_platform_spark_first_vector_w_range_end_gp);
        end_velocity[3] = random_float_between(floating_platform_spark_second_vector_w_range_start_gp,
                                               floating_platform_spark_second_vector_w_range_end_gp);
        start_color =
            FastTweenColor(floating_platform_spark_initial_color_range_start_gp,
                           floating_platform_spark_initial_color_range_end_gp, random_float_between(0.0f, 1.0f));
        end_color = FastTweenColor(floating_platform_spark_second_color_range_start_gp,
                                   floating_platform_spark_second_color_range_end_gp, random_float_between(0.0f, 1.0f));
        in_ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
            (float)floating_platform_spark_frame_count_random_span_gp * random_float_between(0.0f, 1.0f) + 1.0f));
        mid_ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
            (float)floating_platform_spark_second_frame_count_base_gp *
            (random_float_between(-floating_platform_spark_frame_count_relative_variation_limit_gp,
                                  floating_platform_spark_frame_count_relative_variation_limit_gp) +
             1.0f)));
        out_ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
            (float)floating_platform_spark_third_frame_count_base_gp *
            (random_float_between(-floating_platform_spark_frame_count_relative_variation_limit_gp,
                                  floating_platform_spark_frame_count_relative_variation_limit_gp) +
             1.0f)));
        PartType02Spawn(pos, start_velocity, end_velocity, start_color, end_color, in_ticks, mid_ticks, out_ticks,
                        floating_platform_spark_lookup_index_and_flags_gp);
    }
}

/* ---- The ring shot of the boss ---- */

/* A ring shot (class MOBY_CLASS_DREK_BOSS_RING_SHOT): a ball that falls in a curve; where it lands, a ring goes out
   over the ground. */
struct RingShotVars {
    Vec4f velocity; /* 0x00 per frame, of the ball */
    u8 pad_10[16];
    f32 ring_speed; /* 0x20 metres per frame */
    f32 radius; /* 0x24 */
    f32 max_radius; /* 0x28 */
    s32 timer; /* 0x2C frames until the ball is a ring */
    f32 glow_phase; /* 0x30 */
    Moby *owner; /* 0x34 the ring goes through this moby */
};

extern void process_expanding_ring_collisions(Moby *moby);
extern void draw_expanding_projectile_ring(void *);
/* The ball flashes from one colour to the other. */
extern int ring_projectile_glow_color_a SDATA(ring_projectile_glow_color_a);
extern int ring_projectile_glow_color_b SDATA(ring_projectile_glow_color_b);
/* The sparks behind the ball: speeds per second, sizes (*_w_*), frames, colours. */
extern float ring_projectile_spark_gravity SDATA(ring_projectile_spark_gravity);
extern float ring_projectile_spark_speed_scale SDATA(ring_projectile_spark_speed_scale);
extern float ballistic_ring_trail_vector_offset_rate_gp SDATA(ballistic_ring_trail_vector_offset_rate_gp);
extern int ring_projectile_spark_life SDATA(ring_projectile_spark_life);
extern int ballistic_ring_trail_spark_gravity_multiplier_base_gp
    SDATA(ballistic_ring_trail_spark_gravity_multiplier_base_gp);
extern int ring_projectile_spark_time3 SDATA(ring_projectile_spark_time3);
extern float ballistic_ring_trail_spark_relative_variation_limit_gp
    SDATA(ballistic_ring_trail_spark_relative_variation_limit_gp);
extern float ballistic_ring_trail_first_spark_w_range_start_gp SDATA(ballistic_ring_trail_first_spark_w_range_start_gp);
extern float ballistic_ring_trail_first_spark_w_range_end SDATA(ballistic_ring_trail_first_spark_w_range_end);
extern float ballistic_ring_trail_second_spark_w_range_start_gp
    SDATA(ballistic_ring_trail_second_spark_w_range_start_gp);
extern float ballistic_ring_trail_second_spark_w_range_end_gp SDATA(ballistic_ring_trail_second_spark_w_range_end_gp);
extern int ring_projectile_spark_start_color_a SDATA(ring_projectile_spark_start_color_a);
extern int ballistic_ring_trail_initial_color_end SDATA(ballistic_ring_trail_initial_color_end);
extern int ring_projectile_spark_end_color_a SDATA(ring_projectile_spark_end_color_a);
extern int ring_projectile_spark_end_color_b SDATA(ring_projectile_spark_end_color_b);
extern int ring_projectile_spark_count SDATA(ring_projectile_spark_count);
extern int ballistic_ring_trail_spark_resource_selector_gp SDATA(ballistic_ring_trail_spark_resource_selector_gp);

/* A ring shot. The ball falls until it touches the ground and then becomes the ring, which goes out to its largest
   size. A ball that falls past everything, below a height of 10, is gone. */
void drek_boss_ring_projectile_update(Moby *moby) {
    enum { SHOT_FLIES = 0, SHOT_LANDS = 1, SHOT_IS_RING = 2, SHOT_IS_OVER = 3 };
    float start_velocity[4];
    float end_velocity[4];
    float spark_spread[4];
    float place[4];
    struct RingShotVars *vars = (struct RingShotVars *)moby->pvars;
    int i;
    int start_color, end_color, in_ticks, mid_ticks, out_ticks;

    if (g_hero.state.current == HERO_STATE_STAND_STILL || veldin2_game_mode == GAME_MODE_CUTSCENE) {
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case SHOT_FLIES: {
            float *spread;
            i = 0;
            for (; i < ring_projectile_spark_count; i++) {
                spread = spark_spread;
                FastVecScale(start_velocity, &vars->velocity, ring_projectile_spark_speed_scale);
                random_vector(spread, 0.0f, ballistic_ring_trail_vector_offset_rate_gp * g_frame_time);
                FastVecAdd(start_velocity, spread, start_velocity);
                random_vector(place, 0.0f, 0.5f);
                FastVecAdd(place, place, &moby->pos);
                clear_u64_value(end_velocity);
                start_velocity[3] = random_float_between(ballistic_ring_trail_first_spark_w_range_start_gp,
                                                         ballistic_ring_trail_first_spark_w_range_end);
                end_velocity[3] = random_float_between(ballistic_ring_trail_second_spark_w_range_start_gp,
                                                       ballistic_ring_trail_second_spark_w_range_end_gp);
                start_color = FastTweenColor(ring_projectile_spark_start_color_a,
                                             ballistic_ring_trail_initial_color_end, random_float_between(0.0f, 1.0f));
                end_color = FastTweenColor(ring_projectile_spark_end_color_a, ring_projectile_spark_end_color_b,
                                           random_float_between(0.0f, 1.0f));
                in_ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
                    (float)ring_projectile_spark_life * random_float_between(0.0f, 1.0f) + 1.0f));
                mid_ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
                    (float)ballistic_ring_trail_spark_gravity_multiplier_base_gp *
                    (random_float_between(-ballistic_ring_trail_spark_relative_variation_limit_gp,
                                          ballistic_ring_trail_spark_relative_variation_limit_gp) +
                     1.0f)));
                out_ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
                    (float)ring_projectile_spark_time3 *
                    (random_float_between(-ballistic_ring_trail_spark_relative_variation_limit_gp,
                                          ballistic_ring_trail_spark_relative_variation_limit_gp) +
                     1.0f)));
                end_velocity[2] = end_velocity[2] - ring_projectile_spark_gravity * g_frame_time_sq * (float)mid_ticks;
                PartType02Spawn(place, start_velocity, end_velocity, start_color, end_color, in_ticks, mid_ticks,
                                out_ticks, ballistic_ring_trail_spark_resource_selector_gp);
            }
            vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(1080));
            {
                int color = FastTweenColor(ring_projectile_glow_color_a, ring_projectile_glow_color_b,
                                           (FastSin(vars->glow_phase) + 1.0f) * 0.5f);
                float gravity = g_frame_time_sq * 10.0f;
                moby->glow_color = color;
                vars->velocity.z = vars->velocity.z - gravity;
            }
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            {
                float ground_z = probe_ground_height(&moby->pos, 0, 0.5f);
                if (moby->pos.z - 0.333f < ground_z) {
                    moby->state = SHOT_LANDS;
                    moby->pos.z = ground_z + 0.333f;
                    vars->timer = scale_ticks(1);
                }
            }
            moby->rot.y = FastAddRots(moby->rot.y, g_frame_time * DEG(500));
            if (moby->pos.z < 10.0f) {
                DeleteMoby(moby);
            } else {
                add_ground_shadow((unsigned char *)moby, 1.0f);
            }
            break;
        }
        case SHOT_LANDS:
            vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(1080));
            moby->glow_color = FastTweenColor(ring_projectile_glow_color_a, ring_projectile_glow_color_b,
                                              (FastSin(vars->glow_phase) + 1.0f) * 0.5f);
            if (fast_dec_timer(&vars->timer)) {
                Sound_PlayClassSound(15, 0, (int)moby, MOBY_CLASS_DREK_FINAL_BOSS_ROBOT);
                moby->state = SHOT_IS_RING;
                vars->radius = 0.5f;
                moby->collision = 0;
                moby->visible = 0;
                moby->flags |= MOBY_HIDDEN;
            }
            break;
        case SHOT_IS_RING:
            vars->radius = vars->radius + vars->ring_speed;
            process_expanding_ring_collisions(moby);
            AddDrawCallback(draw_expanding_projectile_ring, moby);
            if (vars->radius > vars->max_radius) {
                moby->state = SHOT_IS_OVER;
            }
            break;
        case SHOT_IS_OVER:
            DeleteMoby(moby);
            break;
    }
}

extern float ring_projectile_scale SDATA(ring_projectile_scale); /* 1 */

/* The boss throws a ring shot: `velocity` and `ring_speed` are metres per frame. */
void spawn_drek_boss_ring_projectile(float *pos, float *velocity, Moby *owner, float max_radius, float ring_speed) {
    Moby *moby = CreateMoby(MOBY_CLASS_DREK_BOSS_RING_SHOT);
    if (moby != 0) {
        struct RingShotVars *vars;
        int color;
        moby->update_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        color = ring_projectile_glow_color_a;
        moby->scale = moby->scale * ring_projectile_scale;
        moby->draw_dist = 255;
        moby->flags |= MOBY_GLOWS;
        moby->glow_color = color;
        vars = (struct RingShotVars *)moby->pvars;
        qcopy(&moby->pos, pos);
        moby->rot.z = fast_atan2(velocity[0], velocity[1]);
        qcopy(&vars->velocity, velocity);
        vars->owner = owner;
        vars->max_radius = max_radius;
        vars->ring_speed = ring_speed;
        vars->glow_phase = 0;
    }
}

/* The four parts of GS_REG_ALPHA: GS_BLEND_ADD */
extern int expanding_projectile_ring_blend_minuend_selector_gp
    SDATA(expanding_projectile_ring_blend_minuend_selector_gp);
extern int expanding_projectile_ring_blend_subtrahend_selector_gp
    SDATA(expanding_projectile_ring_blend_subtrahend_selector_gp);
extern int expanding_projectile_ring_blend_alpha_factor_selector_gp
    SDATA(expanding_projectile_ring_blend_alpha_factor_selector_gp);
extern int expanding_projectile_ring_blend_addend_selector_gp SDATA(expanding_projectile_ring_blend_addend_selector_gp);
extern int projectile_ring_color_start SDATA(projectile_ring_color_start);
extern int projectile_ring_color_end SDATA(projectile_ring_color_end);
extern float projectile_ring_segment_degrees SDATA(projectile_ring_segment_degrees); /* 10: the ring is 36 pieces */
extern float projectile_ring_height SDATA(projectile_ring_height); /* 0.25 above its place */
extern float projectile_ring_band_height SDATA(projectile_ring_band_height); /* 5, of a band that is wide */
extern float projectile_ring_layer_spacing SDATA(projectile_ring_layer_spacing); /* 0.1 between the four bands */
extern float projectile_ring_phase_scale SDATA(projectile_ring_phase_scale); /* 0.1 */
extern float projectile_ring_fade_in_rate SDATA(projectile_ring_fade_in_rate); /* 4 */
extern float expanding_projectile_ring_fade_duration_input_gp
    SDATA(expanding_projectile_ring_fade_duration_input_gp); /* 20 at the end */
extern float expanding_projectile_ring_quad_uvs[][2];


#define RING_BANDS 4

/* Draws a ring of pieces with four bands, one inside the other. The bands go by, and it fades near its largest size.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002dba20. */
void draw_expanding_projectile_ring(void *ring) {
    Moby *moby = ring;
    CornerQuad bands[RING_BANDS];
    QuadCorner matrix[4];
    QuadCorner turn[3];
    QuadCorner angles;
    struct RingShotVars *vars = (struct RingShotVars *)moby->pvars;
    int band, k, n;
    int color;

    set_identity_matrix(matrix);
    qcopy(&matrix[3], &moby->pos);
    matrix[3].f[2] += projectile_ring_height;
    matrix[3].f[3] = 1.0f;
    for (band = 0; band < RING_BANDS; band++) {
        float band_number;
        float phase, alpha, radius;
        bands[band].tex0 = GetEffectTex(14);
        bands[band].clamp = GS_CLAMP_REPEAT;
        bands[band].tex1 = GS_TEX1_SMOOTH;
        bands[band].alpha = (long)expanding_projectile_ring_blend_minuend_selector_gp |
                            ((long)expanding_projectile_ring_blend_subtrahend_selector_gp << 2) |
                            ((long)expanding_projectile_ring_blend_alpha_factor_selector_gp << 4) |
                            ((long)expanding_projectile_ring_blend_addend_selector_gp << 6) | GS_BLEND_FIXED(128);
        phase = vars->radius * projectile_ring_phase_scale + (float)band * 0.25f;
        radius = vars->radius + projectile_ring_layer_spacing * (float)band;
        phase = phase - (float)truncate_float_to_s32_r(phase);
        color = FastTweenColor(projectile_ring_color_start, projectile_ring_color_end, phase);
        alpha = phase * projectile_ring_fade_in_rate;
        if (alpha > 1.0f)
            alpha = 1.0f;
        color = FastTweenColor(color & 0xFFFFFF, color, alpha);
        alpha = (vars->max_radius - vars->radius) /
                (vars->ring_speed * scale_by_frame_scale_sq(expanding_projectile_ring_fade_duration_input_gp));
        if (alpha > 1.0f) {
            alpha = 1.0f;
        } else if (alpha < 0.0f) {
            alpha = 0.0f;
        }
        color = FastTweenColor(color & 0xFFFFFF, color, alpha);
        band_number = (float)band;
        for (k = 0; k < 4; k++) {
            float angle;
            bands[band].uv[k][0] = expanding_projectile_ring_quad_uvs[k][0];
            bands[band].uv[k][1] = expanding_projectile_ring_quad_uvs[k][1];
            if (k & 1) {
                bands[band].corner[k].f[2] = phase * projectile_ring_band_height;
            } else {
                bands[band].corner[k].f[2] = -phase * projectile_ring_band_height;
            }
            angle = FastAddRots((float)(k >> 1) * (projectile_ring_segment_degrees * DEG_TO_RAD) - 3.14159f,
                                projectile_ring_segment_degrees * 0.25f * band_number * DEG_TO_RAD);
            bands[band].corner[k].f[0] = FastCos(angle) * radius;
            bands[band].corner[k].f[1] = FastSin(angle) * radius;
            bands[band].corner[k].f[3] = 1.0f;
            bands[band].color[k] = color;
        }
    }
    clear_u64_value(&angles);
    angles.f[2] = projectile_ring_segment_degrees * DEG_TO_RAD;
    euler_rotation_basis(turn, &angles);
    for (n = 0; (float)n < 360.0f / projectile_ring_segment_degrees; n++) {
        draw_world_quad(&bands[0], matrix, 0);
        draw_world_quad(&bands[1], matrix, 0);
        draw_world_quad(&bands[2], matrix, 0);
        draw_world_quad(&bands[3], matrix, 0);
        multiply_matrix3x3(matrix, matrix, turn);
    }
}

extern void spawn_expanding_ring_segment_particles(Moby *moby, void *from, void *to);

#define RING_SIDES 64

/* Hits everything on the ring, half a metre above the ground: 64 lines, with 3 damage. The hit throws away from the
   middle to where the hero is, and up. A ring that is still small also has particles. */
void process_expanding_ring_collisions(Moby *moby) {
    HitInfo hit;
    float push[4];
    float from[4];
    float to[4];
    struct RingShotVars *vars = (struct RingShotVars *)moby->pvars;
    float from_angle, to_angle, step;
    int i;

    FastVecSub(push, &g_hero.motion.pos, &moby->pos);
    push[2] = 0.0f;
    vec_scale_to_length(push, push, g_frame_time * 4.0f);
    push[2] = g_frame_time * 4.0f;
    InitDirectionalHitQuery_v(&hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, push, 3.0f);
    step = 1.0f / IntToFloat(RING_SIDES) * 6.28318f;
    from_angle = -3.14159f;
    to_angle = FastAddRots(from_angle, step);
    for (i = RING_SIDES - 1; i >= 0; i--) {
        from[0] = FastCos(from_angle) * vars->radius;
        from[1] = FastSin(from_angle) * vars->radius;
        from[2] = 0.0f;
        to[0] = FastCos(to_angle) * vars->radius;
        to[1] = FastSin(to_angle) * vars->radius;
        to[2] = 0.0f;
        FastVecAdd(from, from, &moby->pos);
        from[2] += 0.5f;
        FastVecAdd(to, to, &moby->pos);
        to[2] += 0.5f;
        coll_line(from, to, COLL_NO_LEVEL, vars->owner, &hit);
        if (vars->radius < 3.0f) {
            spawn_expanding_ring_segment_particles(moby, from, to);
        }
        from_angle = FastAddRots(from_angle, step);
        to_angle = FastAddRots(to_angle, step);
    }
}

extern float expanding_ring_cull_margin SDATA(expanding_ring_cull_margin);
extern float expanding_ring_particle_chance SDATA(expanding_ring_particle_chance);
extern int expanding_ring_particle_color_b SDATA(expanding_ring_particle_color_b);
extern int expanding_ring_particle_color_a SDATA(expanding_ring_particle_color_a);
extern int expanding_ring_particle_life SDATA(expanding_ring_particle_life);
extern float expanding_ring_particle_scale SDATA(expanding_ring_particle_scale);
extern int expanding_ring_flat_particle_life SDATA(expanding_ring_flat_particle_life);

/* A glow somewhere on one of the lines of a ring that goes up and out with it, and one that stays on the ground. Not
   every time, and only when the camera sees it. */
void spawn_expanding_ring_segment_particles(Moby *moby, void *from, void *to) {
    float sphere[4];
    float place[4];
    float velocity[4];
    struct RingShotVars *vars = (struct RingShotVars *)moby->pvars;
    int color;

    lerp_vector(sphere, from, to, 0.5f);
    sphere[3] = fast_vec_dist(from, to) * 0.5f;
    if (FastBSphereCheck((char *)sphere, expanding_ring_cull_margin) == -1) {
        return;
    }
    if (random_float_between(0.0f, 1.0f) < expanding_ring_particle_chance) {
        lerp_vector(place, from, to, random_float_between(0.0f, 1.0f));
        FastVecSub(velocity, place, &moby->pos);
        vec_scale_to_length(velocity, velocity, vars->ring_speed);
        color = FastTweenColor(expanding_ring_particle_color_a, expanding_ring_particle_color_b,
                               random_float_between(0.0f, 1.0f));
        spawn_fading_glow_particle(place, velocity, color, scale_ticks(expanding_ring_particle_life) & 0xFF,
                                   random_integer_below(255) & 0xFF, 0, expanding_ring_particle_scale);
        velocity[2] = 0.0f;
        spawn_fading_glow_particle(place, velocity, color, scale_ticks(expanding_ring_flat_particle_life) & 0xFF,
                                   random_integer_below(255) & 0xFF, 0, expanding_ring_particle_scale);
    }
}

/* ---- The ring round the boss ---- */

/* The ring that the boss has round it while it runs after the hero (class MOBY_CLASS_DREK_BOSS_DAMAGE_RING) */
struct DamageRingVars {
    f32 radius; /* 0x00 */
    f32 scroll; /* 0x04 how far the bands went by */
    s32 timer; /* 0x08 frames that it stays without a refresh_damage_ring */
    Moby *owner; /* 0x0C */
};

extern void draw_damage_ring(void *);
extern float ring_effect_color_scroll_speed SDATA(ring_effect_color_scroll_speed); /* 2 per second */

/* A frame of the ring: hurts the hero inside of it, and in 4 of 8 frames everything else. It fades and goes when the
   boss does not keep it. */
void drek_boss_damage_ring_update(Moby *moby) {
    HitInfo hit;
    float push[4];
    struct DamageRingVars *vars = (struct DamageRingVars *)moby->pvars;
    char *hero_pos;
    Vec4f *pos;
    int phase;

    if (fast_dec_timer(&vars->timer)) {
        DeleteMoby(moby);
        return;
    }
    pos = &moby->pos;
    hero_pos = (char *)&g_hero.motion.pos;
    if (vec_distance_xy(pos, hero_pos) < vars->radius + 0.5f) {
        FastVecSub(push, hero_pos, pos);
        push[2] = 0.0f;
        vec_scale_to_length(push, push, g_frame_time * 4.0f);
        push[2] = g_frame_time * 4.0f;
        InitDirectionalHitQuery_v(&hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, push, 1.0f);
        record_moby_hit(*(Moby **)(hero_pos + 8192), &hit); /* KEPT: g_hero.moby, from the place of the hero */
    }
    phase = veldin2_frame_count & 4;
    vars->scroll = vars->scroll + ring_effect_color_scroll_speed * g_frame_time;
    if (phase == 0) {
        MobySphereHitDirectional((int)vars->owner, vars->radius, pos, HIT_FROM_MOBY, 1.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
    }
    AddDrawCallback(draw_damage_ring, moby);
}

/* Puts a damage ring at `pos`. The boss keeps it there with refresh_damage_ring. */
char *create_damage_ring(void *owner, void *pos, float radius) {
    Moby *moby = CreateMoby(MOBY_CLASS_DREK_BOSS_DAMAGE_RING);
    if (moby != 0) {
        struct DamageRingVars *vars = (struct DamageRingVars *)moby->pvars;
        moby->update_dist = 255;
        qcopy(&moby->pos, pos);
        vars->radius = radius;
        vars->timer = 3;
        vars->owner = owner;
    }
    return (char *)moby;
}

extern int class_274_ring_countdown_frames_gp SDATA(class_274_ring_countdown_frames_gp); /* 20 ticks */

/* Moves the ring and keeps it for a frame more; it gets brighter with every call, up to its longest time. */
void refresh_damage_ring(Moby *moby, void *pos, float radius) {
    struct DamageRingVars *vars = (struct DamageRingVars *)moby->pvars;
    int max_ticks;
    qcopy(&moby->pos, pos);
    max_ticks = class_274_ring_countdown_frames_gp;
    vars->timer += 2;
    vars->radius = radius;
    if (scale_ticks(max_ticks) < vars->timer) {
        vars->timer = scale_ticks(class_274_ring_countdown_frames_gp);
    }
}

/* As for draw_expanding_projectile_ring. */
extern int class_274_ring_blend_minuend_selector_gp SDATA(class_274_ring_blend_minuend_selector_gp);
extern int class_274_ring_blend_subtrahend_selector_gp SDATA(class_274_ring_blend_subtrahend_selector_gp);
extern int class_274_ring_blend_alpha_factor_selector_gp SDATA(class_274_ring_blend_alpha_factor_selector_gp);
extern int class_274_ring_blend_addend_selector_gp SDATA(class_274_ring_blend_addend_selector_gp);
extern int class274_ring_color_start SDATA(class274_ring_color_start);
extern int class274_ring_color_end SDATA(class274_ring_color_end);
extern float class274_ring_segment_degrees SDATA(class274_ring_segment_degrees); /* 30 */
extern float class274_ring_height SDATA(class274_ring_height); /* 1 */
extern float class274_ring_band_height SDATA(class274_ring_band_height); /* 3 */
extern float class274_ring_layer_spacing SDATA(class274_ring_layer_spacing); /* 0.05 */
extern float class274_ring_fade_in_rate SDATA(class274_ring_fade_in_rate); /* 4 */
extern float class_274_ring_quad_uvs[][2];


/* Draws the ring round the boss, as draw_expanding_projectile_ring does; it is brighter the longer it will stay.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002dc4b8. */
void draw_damage_ring(void *ring) {
    Moby *moby = ring;
    CornerQuad bands[RING_BANDS];
    QuadCorner matrix[4];
    QuadCorner turn[3];
    QuadCorner angles;
    struct DamageRingVars *vars;
    int band, k, n;
    int color;
    float phase, radius, timer, alpha, step;

    vars = (struct DamageRingVars *)moby->pvars;
    set_identity_matrix(matrix);
    qcopy(&matrix[3], &moby->pos);
    matrix[3].f[2] = matrix[3].f[2] + class274_ring_height;
    matrix[3].f[3] = 1.0f;
    for (band = 0; band < RING_BANDS; band++) {
        bands[band].tex0 = GetEffectTex(14);
        step = class274_ring_layer_spacing * (float)band;
        bands[band].clamp = GS_CLAMP_REPEAT;
        bands[band].tex1 = GS_TEX1_SMOOTH;
        bands[band].alpha = (long)class_274_ring_blend_minuend_selector_gp |
                            ((long)class_274_ring_blend_subtrahend_selector_gp << 2) |
                            ((long)class_274_ring_blend_alpha_factor_selector_gp << 4) |
                            ((long)class_274_ring_blend_addend_selector_gp << 6) | GS_BLEND_FIXED(128);
        phase = vars->scroll + (float)band * 0.25f;
        radius = vars->radius + step;
        phase = phase - (float)truncate_float_to_s32_r(phase);
        color = FastTweenColor(class274_ring_color_start, class274_ring_color_end, phase);
        alpha = phase * class274_ring_fade_in_rate;
        if (alpha > 1.0f)
            alpha = 1.0f;
        color = FastTweenColor(color & 0xFFFFFF, color, alpha);
        timer = IntToFloat(vars->timer);
        alpha = timer / (float)scale_ticks(class_274_ring_countdown_frames_gp);
        if (alpha > 1.0f) {
            alpha = 1.0f;
        } else if (alpha < 0.0f) {
            alpha = 0.0f;
        }
        color = FastTweenColor(color & 0xFFFFFF, color, alpha);
        for (k = 0; k < 4; k++) {
            float angle;
            bands[band].uv[k][0] = class_274_ring_quad_uvs[k][0];
            bands[band].uv[k][1] = class_274_ring_quad_uvs[k][1];
            bands[band].corner[k].f[2] =
                (k & 1) ? phase * class274_ring_band_height : -phase * class274_ring_band_height;
            angle = FastAddRots((float)(k >> 1) * (class274_ring_segment_degrees * DEG_TO_RAD) - 3.14159f,
                                class274_ring_segment_degrees * 0.25f * (float)band * DEG_TO_RAD);
            bands[band].corner[k].f[0] = FastCos(angle) * radius;
            bands[band].corner[k].f[1] = FastSin(angle) * radius;
            bands[band].corner[k].f[3] = 1.0f;
            bands[band].color[k] = color;
        }
    }
    clear_u64_value(&angles);
    angles.f[2] = class274_ring_segment_degrees * DEG_TO_RAD;
    euler_rotation_basis(&turn[0], &angles);
    for (n = 0; (float)n < 360.0f / class274_ring_segment_degrees; n++) {
        draw_world_quad(&bands[0], matrix, 0);
        draw_world_quad(&bands[1], matrix, 0);
        draw_world_quad(&bands[2], matrix, 0);
        draw_world_quad(&bands[3], matrix, 0);
        multiply_matrix3x3(matrix, matrix, &turn[0]);
    }
}

/* ---- The camera between the arenas ---- */

extern int veldin2_position_transition_flag;
extern float veldin2_screen_fade MACRO_ADDR; /* 1: the screen is black */
extern int camera_transition_active MACRO_ADDR;
extern HelpState veldin2_help_popup_state;

/* Moby.state of the camera */
enum TransitionState {
    TRANSITION_STARTS = 0,
    TRANSITION_IS_OFF = 1,
    TRANSITION_FADES_OUT = 2,
    TRANSITION_FLIES = 3,
    TRANSITION_FLIES_WITH_HELP = 4, /* until the player has read the text */
    TRANSITION_FADES_IN = 5
};

/* The moby that moves the camera from one arena to the next (moby 644); there is one. Angles
   are radians. */
struct TransitionVars {
    Vec4f from; /* 0x00 of the camera */
    Vec4f to; /* 0x10 */
    Vec4f from_rot; /* 0x20 */
    Vec4f to_rot; /* 0x30 */
    Vec4f hero_place; /* 0x40 where the hero stands after it; w is the yaw */
    u8 pad_50[16];
    f32 progress; /* 0x60 0 to 1 */
    f32 speed; /* 0x64 of it, per frame */
    f32 accel; /* 0x68 */
    f32 fade; /* 0x6C 1: the screen is black */
    f32 max_speed; /* 0x70 */
    s32 timer; /* 0x74 ticks until it starts to fly */
    s32 kind; /* 0x78 1: with the help for the red lock */
};

/* Puts the camera where it is at vars->progress. v[0..3] is its place, v[4..7] how it is turned. */
#define MOVE_CAMERA                                                                                           \
    if (fast_dec_timer(&vars->timer)) {                                                                       \
        ApproachWithVelocity(&vars->progress, &vars->speed, 1.0f, vars->accel, vars->accel, vars->max_speed); \
    }                                                                                                         \
    lerp_vector(v, &vars->from, &vars->to, vars->progress);                                                   \
    clear_u64_value(v + 4);                                                                                   \
    v[5] = FastSubRots(vars->to_rot.y, vars->from_rot.y) * vars->progress;                                    \
    v[5] = FastAddRots(vars->from_rot.y, v[5]);                                                               \
    v[6] = FastSubRots(vars->to_rot.z, vars->from_rot.z) * vars->progress;                                    \
    v[6] = FastAddRots(vars->from_rot.z, v[6]);                                                               \
    set_camera_position(v);                                                                                   \
    set_camera_rotation(v + 4);

/* Moves the camera: the screen goes dark, the hero stands at a new place and does not move, and the camera flies. At
   the end the hero is let go. */
void boss_camera_transition_update(Moby *moby) {
    struct TransitionVars *vars = (struct TransitionVars *)moby->pvars;
    float v[12];
    switch (moby->state) {
        case TRANSITION_STARTS:
            moby->state = TRANSITION_IS_OFF;
            moby->update_dist = 255;
            break;
        case TRANSITION_FADES_OUT:
            veldin2_position_transition_flag = 1;
            ApproachValue(&vars->fade, 1.0f, g_frame_time * 4.0f);
            {
                float fade = vars->fade;
                if (veldin2_screen_fade < fade) {
                    veldin2_screen_fade = fade;
                }
                if (1.0f <= fade) {
                    camera_transition_active = 1;
                    clear_u64_value(v);
                    v[2] = vars->hero_place.w;
                    place_hero(&vars->hero_place, v, HERO_STATE_STAND_STILL, 1);
                    pose_camera_start(&vars->from, &vars->from_rot, 1, 0, 0);
                    if (vars->kind == TRANSITION_WITH_HELP) {
                        help_request(HELP_POWER_SLAM_COUNTDOWN, HELP_RECORD_POWER_SLAM_COUNTDOWN);
                        moby->state = TRANSITION_FLIES_WITH_HELP;
                    } else {
                        moby->state = TRANSITION_FLIES;
                    }
                }
            }
            break;
        case TRANSITION_FLIES:
            veldin2_position_transition_flag = 1;
            MOVE_CAMERA
            ApproachValue(&vars->fade, 0.0f, g_frame_time * 4.0f);
            {
                float progress = vars->progress;
                veldin2_screen_fade = vars->fade;
                if (1.0f <= progress) {
                    camera_transition_active = 0;
                    clear_u64_value(v + 8);
                    v[10] = vars->hero_place.w;
                    place_hero(&vars->hero_place, v + 8, HERO_STATE_IDLE, 0);
                    pose_camera_end(2);
                    moby->state = TRANSITION_FADES_IN;
                } else if (g_hero.state.current != HERO_STATE_STAND_STILL) {
                    /* something else let the hero go: hold them again */
                    clear_u64_value(v + 8);
                    v[10] = vars->hero_place.w;
                    place_hero(&vars->hero_place, v + 8, HERO_STATE_STAND_STILL, 1);
                    return;
                }
            }
            break;
        case TRANSITION_FLIES_WITH_HELP:
            MOVE_CAMERA
            if (1.0f <= vars->progress || (0.2f < vars->progress && veldin2_help_popup_state.state == HELP_CLOSED &&
                                           veldin2_help_popup_state.pending == -1)) {
                float fade;
                ApproachValue(&vars->fade, 1.0f, g_frame_time * 4.0f);
                fade = vars->fade;
                veldin2_screen_fade = fade;
                if (1.0f <= fade) {
                    camera_transition_active = 0;
                    vars->progress = 1.0f;
                    clear_u64_value(v + 8);
                    v[10] = vars->hero_place.w;
                    place_hero(&vars->hero_place, v + 8, HERO_STATE_IDLE, 0);
                    pose_camera_end(3);
                    moby->state = TRANSITION_FADES_IN;
                }
            } else if (g_hero.state.current != HERO_STATE_STAND_STILL) {
                clear_u64_value(v + 8);
                v[10] = vars->hero_place.w;
                place_hero(&vars->hero_place, v + 8, HERO_STATE_STAND_STILL, 1);
                return;
            } else {
                ApproachValue(&vars->fade, 0.0f, g_frame_time * 4.0f);
                veldin2_screen_fade = vars->fade;
            }
            break;
        case TRANSITION_FADES_IN:
            if (0.0f < vars->fade) {
                ApproachValue(&vars->fade, 0.0f, g_frame_time * 4.0f);
                veldin2_screen_fade = vars->fade;
            } else {
                moby->state = TRANSITION_IS_OFF;
            }
            break;
    }
}

/* Starts a camera flight of `ticks` that waits `wait_ticks` first. The hero cannot be hurt for `ticks`. */
void start_camera_transition(Moby *moby, void *from, void *to, void *from_rot, void *to_rot, void *hero_place,
                             int ticks, int wait_ticks, int kind) {
    struct TransitionVars *vars = (struct TransitionVars *)moby->pvars;
    *(int *)&vars->progress = 0;
    *(int *)&vars->speed = 0;
    qcopy(&vars->from, from);
    qcopy(&vars->to, to);
    qcopy(&vars->from_rot, from_rot);
    qcopy(&vars->to_rot, to_rot);
    qcopy(&vars->hero_place, hero_place);
    moby->state = TRANSITION_FADES_OUT;
    vars->accel = g_frame_time_sq * 0.333f;
    vars->max_speed = 1.0f / (float)scale_ticks(ticks);
    vars->timer = scale_ticks(wait_ticks);
    vars->kind = kind;
    g_hero.invulnerable_frames = scale_ticks(ticks);
}

/* How far the camera is on its way, 0 to 1. */
float get_camera_transition_progress(Moby *moby) {
    return ((struct TransitionVars *)moby->pvars)->progress;
}

/* What the camera does (TransitionPhase). */
int get_camera_transition_phase(Moby *moby) {
    int state = moby->state;
    if (state == TRANSITION_FADES_OUT)
        return TRANSITION_PHASE_DARKENS;
    if (state == TRANSITION_FLIES)
        return TRANSITION_PHASE_FLIES;
    return TRANSITION_PHASE_NONE;
}

/* ---- Nanotech and scenery ---- */

/* A nanotech ball (MOBY_CLASS_NANOTECH_BALL), as far as this file needs it */
struct NanotechBallVars {
    u8 pad_00[12];
    Moby *self; /* 0x0C */
};

/* Puts a nanotech ball at `pos`. It is hidden at first; its own update shows it. */
char *create_nanotech_ball(void *pos) {
    Moby *moby = CreateMoby(MOBY_CLASS_NANOTECH_BALL);
    if (moby != 0) {
        struct NanotechBallVars *vars = (struct NanotechBallVars *)moby->pvars;
        moby->update_dist = 64;
        moby->state = 0;
        vars->self = moby;
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        qcopy(&moby->pos, pos);
        clear_u64_value(&moby->rot);
        euler_rotation_basis(&moby->rot_row0, &moby->rot);
    }
    return (char *)moby;
}

/* KEPT: the colours as one struct, copied at once. */
extern BurstColors destructible_burst_first_colors; /* of fire, at the start and at the end */
extern BurstColors destructible_burst_second_colors;
extern unsigned char help_stats_base[]; /* saved_mission_state is in it; 255: done */

/* Moby.state of a piece of scenery */
enum SceneryState {
    SCENERY_STARTS = 0,
    SCENERY_STANDS = 1,
    SCENERY_BREAKS = 2, /* the group was hit */
    SCENERY_FLIES = 3
};

/* A piece of scenery round the arena of Giant Clank (classes 885, 888, 891, 892, 894, 900, 901 and 936) */
struct SceneryVars {
    int *shared; /* 0x00 a number of the level that is set to 3 at the start, 0 none; what it is for is not known */
    u8 pad_04[4];
    f32 spin; /* 0x08 radians per frame */
    f32 unused_spin; /* 0x0C a second random spin (BUG: nothing uses it: both angles turn by the first) */
    Vec4f velocity; /* 0x10 per frame; w is the height where it started */
};

/* KEPT: as InitDirectionalHitQuery_v. */
extern void PartType11Spawn_v(void *, void *, u32, u32, f32, s32, s32, f32, s32, s32) __asm__("func_L00_0026B890");

void break_scenery_group(char *arg);

/* A piece of scenery that only a hit of Giant Clank breaks (HIT_FROM_GIANT_CLANK), and then with its whole group. The
   tall ones (TALL_SCENERY_CLASS) burst into fire and smoke; the others fly away from the hero and explode where they
   land. */
void destructible_scenery_update(Moby *moby) {
    struct SceneryVars *vars = (struct SceneryVars *)moby->pvars;
    /* KEPT: the vectors and colours of the two loops share their places on the stack. */
    union {
        struct {
            int start[6];
            int pad0[2];
            int end[6];
            int pad1[2];
            float place[4];
        } fire;
        struct {
            float place[4];
            int start[6];
            int pad0[2];
            float velocity[4];
            float unused[4];
            int end[6];
            int pad1[2];
            QVec way;
        } smoke;
        float jitter[4];
    } u;

    switch (moby->state) {
        case SCENERY_STARTS:
            if (moby->mission != MISSION_NONE && /* it is broken, and stays so */
                (VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            moby->state = SCENERY_STANDS;
            {
                int *shared = vars->shared;
                if (shared != 0) {
                    *shared = 3;
                }
            }
            break;
        case SCENERY_STANDS:
            if (MobyGetHitMessage(moby, HIT_FROM_GIANT_CLANK, 0) != 0) {
                break_scenery_group((char *)(int)moby->group);
                Sound_PlayClassSound(0, 0, (int)moby, 885);
            }
            moby->hit_slot = MOBY_NO_HIT;
            break;
        case SCENERY_BREAKS:
            if (moby->oclass == TALL_SCENERY_CLASS) {
                int i;
                int j;
                for (i = 0; i < 10.0f;) {
                    int *ends = u.fire.end;
                    float size = random_float_between(8.0f, 10.0f) * g_frame_time;
                    int *start_color;
                    int *end_color;
                    *(BurstColors *)u.fire.start = destructible_burst_first_colors;
                    *(BurstColors *)u.fire.end = destructible_burst_second_colors;
                    qcopy(u.fire.place, &moby->pos);
                    i++;
                    u.fire.place[2] += random_float_between(0.0f, 6.0f);
                    start_color = u.fire.start + random_integer_below(6);
                    end_color = ends + random_integer_below(6);
                    PartType11Spawn_v(u.fire.place, veldin2_zero_vec, *start_color, *end_color, 1500000.0f,
                                      random_int_between(scale_ticks(15), scale_ticks(20)),
                                      random_int_between(scale_ticks(30), scale_ticks(45)), size, 0, 0);
                    PartType11Spawn_v(u.fire.place, veldin2_zero_vec, 0x7FFFFFFF, 0xFFFFFF, 1500000.0f,
                                      random_int_between(scale_ticks(5), scale_ticks(10)),
                                      random_int_between(scale_ticks(15), scale_ticks(20)), size * 0.5f, 0, 0);
                }
                for (j = 0; j < 10.0f;) {
                    int *starts = u.smoke.start;
                    int *start_color;
                    int *end_color;
                    qcopy(u.smoke.place, &moby->pos);
                    j++;
                    u.smoke.place[2] += random_float_between(0.0f, 6.0f);
                    *(BurstColors *)u.smoke.start = destructible_burst_first_colors;
                    *(BurstColors *)u.smoke.end = destructible_burst_second_colors;
                    *(VecQuad *)&u.smoke.way = 0;
                    u.smoke.way.v[0] = random_float_between(-1.0f, 1.0f);
                    u.smoke.way.v[1] = random_float_between(-1.0f, 1.0f);
                    u.smoke.way.v[2] = random_float_between(-1.0f, 1.0f);
                    *(VecQuad *)u.smoke.velocity = *(VecQuad *)&u.smoke.way;
                    vec_scale_to_length(u.smoke.velocity, u.smoke.velocity,
                                        random_float_between(0.0f, 3.0f) * g_frame_time);
                    start_color = starts + random_integer_below(6);
                    {
                        int *ends = u.smoke.end;
                        end_color = ends + random_integer_below(6);
                    }
                    spawn_smoke_particle(u.smoke.place, u.smoke.velocity, *start_color, *end_color,
                                         random_int_between(scale_ticks(30), scale_ticks(45)), 500000.0f);
                }
                DeleteMoby(moby);
                return;
            } else {
                float speed = random_float_between(10.0f, 15.0f) * g_frame_time;
                moby->collision = 0;
                moby->state = SCENERY_FLIES;
                vars->spin = randf_sym(0.0f, 90.0f) * DEG_TO_RAD * g_frame_time;
                vars->unused_spin = randf_sym(0.0f, 90.0f) * DEG_TO_RAD * g_frame_time;
                FastVecSub(&vars->velocity, &moby->pos, &((struct Hero *)VIA_BASE(g_hero))->motion.pos);
                vars->velocity.z = 0.0f;
                vec_scale_to_length(&vars->velocity, &vars->velocity, speed);
                random_vector(u.jitter, speed, speed);
                FastVecAdd(&vars->velocity, &vars->velocity, u.jitter);
                vars->velocity.z = absolute_float(vars->velocity.z);
                vars->velocity.w = moby->pos.z;
            }
            break;
        case SCENERY_FLIES:
            moby->rot.x = FastAddRots(moby->rot.x, vars->spin);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin);
            vars->velocity.z -= g_frame_time_sq * 20.0f;
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            if (moby->pos.z < vars->velocity.w - 16.0f || coll_sphere(1.0f, &moby->pos, COLL_NO_SHAPES, moby) != 0) {
                spawn_small_explosion(moby, &moby->pos, -1, 1.5f, 0.0f);
                DeleteMoby(moby);
            }
            break;
    }
}

/* Breaks every piece of scenery of a group. KEPT: the number of the group is passed as a pointer. */
void break_scenery_group(char *group) {
    set_moby_list_state(group, SCENERY_BREAKS);
}

/* ---- The electric ball of the boss ---- */

/* An electric ball (class MOBY_CLASS_DREK_BOSS_ELECTRIC_BALL): first the boss carries it, then it flies to its target,
   with a bolt of electricity round it, and explodes there. */
struct ElectricBallVars {
    Vec4A target; /* 0x00 */
    Vec4A bolt_end; /* 0x10 a random place near the ball, another one each frame */
    Moby *owner; /* 0x20 */
    f32 size; /* 0x24 0 to 1 */
    s32 timer; /* 0x28 frames that it stays without a hold_or_throw_electric_ball */
    f32 first_angle; /* 0x2C of the two pictures that turn */
    f32 second_angle; /* 0x30 */
    s32 life; /* 0x34 frames until it shrinks */
};

enum ElectricBallState { BALL_IS_HELD = 0, BALL_FLIES = 1 };

extern void spawn_electric_ball_sparks();

extern float target_effect_first_rotation_rate_degrees_gp SDATA(target_effect_first_rotation_rate_degrees_gp);
extern float target_effect_second_rotation_rate_degrees_gp SDATA(target_effect_second_rotation_rate_degrees_gp);
extern float homing_spark_bolt_jitter SDATA(homing_spark_bolt_jitter);
extern float homing_spark_travel_speed SDATA(homing_spark_travel_speed);
extern void spawn_electric_ball_explosion(Moby *);

extern void update_electric_bolt(Moby *);
extern void draw_electric_ball(Moby *);
/* KEPT: as InitDirectionalHitQuery_v. */
extern void MobySphereHitDirectional_r(int, void *, float, int, float, float, int, int,
                                       int) __asm__("func_L00_0025A8E8");

/* A frame of the electric ball. */
void drek_boss_electric_ball_update(Moby *moby) {
    struct ElectricBallVars *vars = (struct ElectricBallVars *)moby->pvars;
    float first_angle =
        FastAddRots(vars->first_angle, target_effect_first_rotation_rate_degrees_gp * DEG_TO_RAD * g_frame_time);
    float second_step = target_effect_second_rotation_rate_degrees_gp * DEG_TO_RAD * g_frame_time;
    vars->first_angle = first_angle;
    vars->second_angle = FastAddRots(vars->second_angle, second_step);
    switch (moby->state) {
        case BALL_IS_HELD:
            if (fast_dec_timer(&vars->timer)) {
                DeleteMoby(moby);
                return;
            }
            break;
        case BALL_FLIES: {
            float way[4];
            float ground[4];
            float *pos = &moby->pos.x;
            float *bolt_end = (float *)&vars->bolt_end;
            float step = homing_spark_travel_speed * g_frame_time;
            float distance;
            FastVecSub(way, &vars->target, pos);
            distance = FastVecLength(way);
            spawn_electric_ball_sparks(moby);
            random_vector(bolt_end, homing_spark_bolt_jitter * vars->size, homing_spark_bolt_jitter * vars->size);
            FastVecAdd(bolt_end, bolt_end, pos);
            initialize_electric_bolt_effect_if_requested(moby);
            update_electric_bolt(moby);
            AddDrawCallback((void (*)(void))draw_water_bolt, moby);
            if (distance < step) {
                spawn_electric_ball_explosion(moby);
                DeleteMoby(moby);
                return;
            }
            vec_scale_to_length(way, way, step);
            FastVecAdd(pos, pos, way);
            /* it hurts where it is and on the ground below */
            qcopy(ground, pos);
            ground[2] = probe_ground_height(ground, 0, 0.5f);
            MobySphereHitDirectional_r((int)vars->owner, pos, 2.0f, HIT_FROM_MOBY | HIT_HURTS_HERO, 5.0f, 1.0f,
                                       HIT_KIND_WRENCH, 1, 0);
            MobySphereHitDirectional_r((int)vars->owner, ground, 2.0f, HIT_FROM_MOBY | HIT_HURTS_HERO, 5.0f, 1.0f,
                                       HIT_KIND_WRENCH, 1, 0);
            if (fast_dec_timer(&vars->life)) {
                ApproachValue(&vars->size, 0.0f, 0.2f);
                if (vars->size == 0.0f) {
                    DeleteMoby(moby);
                    return;
                }
            }
            break;
        }
    }
    AddDrawCallback(draw_electric_ball, moby);
}

/* The boss makes an electric ball at `pos`, still with no size. Its flight lasts at most `life` frames. */
char *spawn_drek_boss_electric_ball(void *owner, void *pos, int life) {
    Moby *moby = CreateMoby(MOBY_CLASS_DREK_BOSS_ELECTRIC_BALL);
    if (moby != 0) {
        struct ElectricBallVars *vars;
        moby->update_dist = 255;
        qcopy(&moby->pos, pos);
        vars = (struct ElectricBallVars *)moby->pvars;
        vars->owner = owner;
        vars->timer = 5;
        vars->life = life;
        *(int *)&vars->size = 0;
    }
    return (char *)moby;
}

/* Holds an electric ball at `pos`; the boss calls it each frame while the ball grows. `throw` not 0: it flies to
   `target` now. */
void hold_or_throw_electric_ball(Moby *moby, void *pos, void *target, int throw, float size) {
    struct ElectricBallVars *vars = (struct ElectricBallVars *)moby->pvars;
    qcopy(&moby->pos, pos);
    vars->timer = scale_ticks(5);
    vars->size = size;
    if (throw && moby->state == BALL_IS_HELD) {
        moby->state = BALL_FLIES;
        vars->timer = 0;
        qcopy(&vars->target, target);
    }
}

extern CameraSystem l18_camera;
extern float homing_spark_quad_uvs[][2];
extern float homing_spark_quad_vertices[][4][4];
/* The four parts of GS_REG_ALPHA: GS_BLEND_ADD */
extern int l18_homing_spark_blend_minuend_selector SDATA(l18_homing_spark_blend_minuend_selector);
extern int l18_homing_spark_blend_subtrahend_selector SDATA(l18_homing_spark_blend_subtrahend_selector);
extern int l18_homing_spark_blend_alpha_factor_selector SDATA(l18_homing_spark_blend_alpha_factor_selector);
extern int l18_homing_spark_blend_addend_selector SDATA(l18_homing_spark_blend_addend_selector);
/* KEPT: the first of four numbers each */
extern int l18_homing_spark_quad_colors SDATA(l18_homing_spark_quad_colors);
extern short l18_homing_spark_quad_texture_ids;

/* The four pictures of the ball: one that is just there, one that grows with it, and two that also turn, each its own
   way. All face the camera. */
#define BALL_QUADS 4

/* Draws the electric ball. */
void draw_electric_ball(Moby *moby) {
    WorldQuad quads[BALL_QUADS];
    float angles[4];
    float matrix[BALL_QUADS][4][4];
    struct ElectricBallVars *vars = (struct ElectricBallVars *)moby->pvars;

    clear_u64_value(angles);
    angles[2] = fast_atan2(l18_camera.pos.f[0] - moby->pos.x, l18_camera.pos.f[1] - moby->pos.y);
    angles[1] = -fast_atan2(vec_distance_xy(&moby->pos, &l18_camera.pos), l18_camera.pos.f[2] - moby->pos.z);
    euler_to_matrix(matrix[0][0], angles);
    euler_to_matrix(matrix[1][0], angles);
    FastVecScale(matrix[1][1], matrix[1][1], vars->size);
    FastVecScale(matrix[1][2], matrix[1][2], vars->size);
    qcopy(matrix[0][3], &moby->pos);
    qcopy(matrix[1][3], &moby->pos);
    angles[0] = vars->first_angle;
    euler_to_matrix(matrix[2][0], angles);
    FastVecScale(matrix[2][1], matrix[2][1], vars->size);
    FastVecScale(matrix[2][2], matrix[2][2], vars->size);
    qcopy(matrix[2][3], &moby->pos);
    angles[0] = vars->second_angle;
    euler_to_matrix(matrix[3][0], angles);
    FastVecScale(matrix[3][1], matrix[3][1], vars->size);
    FastVecScale(matrix[3][2], matrix[3][2], vars->size);
    qcopy(matrix[3][3], &moby->pos);
    {
        int i;
        int j;
        WorldQuad *quad;
        for (i = 0; i < BALL_QUADS; i++) {
            {
                long tex0 = ((long (*)(int))GetEffectTex)(((int *)&l18_homing_spark_quad_texture_ids)[i]);
                quad = &quads[i];
                quad->tex0 = tex0;
            }
            quad->tex1 = GS_TEX1_SMOOTH;
            quad->alpha = l18_homing_spark_blend_minuend_selector |
                          (long)l18_homing_spark_blend_subtrahend_selector << 2 |
                          (long)l18_homing_spark_blend_alpha_factor_selector << 4 |
                          (long)l18_homing_spark_blend_addend_selector << 6 | GS_BLEND_FIXED(128);
            quad->clamp = GS_CLAMP_REPEAT;
            for (j = 0; j < 4; j++) {
                quads[i].uv[j][0] = homing_spark_quad_uvs[j][0];
                quads[i].uv[j][1] = homing_spark_quad_uvs[j][1];
                if (i == 0) {
                    quads[0].color[j] = FastTweenColor(l18_homing_spark_quad_colors & 0xFFFFFF,
                                                       l18_homing_spark_quad_colors, vars->size);
                } else {
                    quads[i].color[j] = ((int *)&l18_homing_spark_quad_colors)[i];
                }
                qcopy(quads[i].corner[j], homing_spark_quad_vertices[i][j]);
            }
        }
    }
    draw_world_quad(&quads[0], matrix[0], 0);
    draw_world_quad(&quads[1], matrix[1], 0);
    draw_world_quad(&quads[2], matrix[2], 0);
    draw_world_quad(&quads[3], matrix[3], 0);
}

/* The sparks of the ball while it flies: colours, sizes (*_w_*), ticks and speeds per second. */
extern int target_direction_spark_initial_color_range_start_gp
    SDATA(target_direction_spark_initial_color_range_start_gp);
extern int target_direction_spark_initial_color_range_end_gp SDATA(target_direction_spark_initial_color_range_end_gp);
extern int target_direction_spark_second_color_range_start_gp SDATA(target_direction_spark_second_color_range_start_gp);
extern int target_direction_spark_second_color_range_end_gp SDATA(target_direction_spark_second_color_range_end_gp);
extern float target_direction_spark_first_vector_w_range_start_gp
    SDATA(target_direction_spark_first_vector_w_range_start_gp);
extern float target_direction_spark_first_vector_w_range_end_gp
    SDATA(target_direction_spark_first_vector_w_range_end_gp);
extern float target_direction_spark_second_vector_w_range_start_gp
    SDATA(target_direction_spark_second_vector_w_range_start_gp);
extern float target_direction_spark_second_vector_w_range_end_gp
    SDATA(target_direction_spark_second_vector_w_range_end_gp);
extern float target_direction_spark_frame_count_range_start_gp SDATA(target_direction_spark_frame_count_range_start_gp);
extern float target_direction_spark_frame_count_range_end_gp SDATA(target_direction_spark_frame_count_range_end_gp);
extern float target_direction_spark_second_frame_count_range_start_gp
    SDATA(target_direction_spark_second_frame_count_range_start_gp);
extern float target_direction_spark_second_frame_count_range_end_gp
    SDATA(target_direction_spark_second_frame_count_range_end_gp);
extern float target_direction_spark_third_frame_count_range_start_gp
    SDATA(target_direction_spark_third_frame_count_range_start_gp);
extern float target_direction_spark_third_frame_count_range_end_gp
    SDATA(target_direction_spark_third_frame_count_range_end_gp);
extern float target_direction_spark_speed_range_start_gp SDATA(target_direction_spark_speed_range_start_gp);
extern float target_direction_spark_speed_range_end_gp SDATA(target_direction_spark_speed_range_end_gp);
extern float target_direction_spark_second_vector_scale_gp SDATA(target_direction_spark_second_vector_scale_gp);
extern float target_direction_spark_downward_z_rate_range_start_gp
    SDATA(target_direction_spark_downward_z_rate_range_start_gp);
extern float target_direction_spark_downward_z_rate_range_end_gp
    SDATA(target_direction_spark_downward_z_rate_range_end_gp);
extern int target_direction_spark_lookup_index_and_flags_gp SDATA(target_direction_spark_lookup_index_and_flags_gp);

/* Three sparks somewhere on the metre that the ball flies in this frame. */
void spawn_electric_ball_sparks(Moby *moby) {
    float place[4];
    float start_velocity[4];
    float end_velocity[4];
    float step[4];
    int i;
    int start_color, end_color, in_ticks, mid_ticks, out_ticks;
    float min_speed, max_speed, min_fall, max_fall;
    FastVecSub(step, &((struct ElectricBallVars *)moby->pvars)->target, &moby->pos);
    vec_scale_to_length(step, step, g_frame_time * 60.0f);
    min_speed = target_direction_spark_speed_range_start_gp * g_frame_time;
    max_speed = target_direction_spark_speed_range_end_gp * g_frame_time;
    min_fall = target_direction_spark_downward_z_rate_range_start_gp * g_frame_time;
    max_fall = target_direction_spark_downward_z_rate_range_end_gp * g_frame_time;
    for (i = 0; i < 3; i++) {
        random_vector(start_velocity, min_speed, max_speed);
        FastVecScale(end_velocity, start_velocity, target_direction_spark_second_vector_scale_gp);
        end_velocity[2] -= random_float_between(min_fall, max_fall);
        in_ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(random_float_between(
            target_direction_spark_frame_count_range_start_gp, target_direction_spark_frame_count_range_end_gp)));
        mid_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq(random_float_between(target_direction_spark_second_frame_count_range_start_gp,
                                                         target_direction_spark_second_frame_count_range_end_gp)));
        out_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq(random_float_between(target_direction_spark_third_frame_count_range_start_gp,
                                                         target_direction_spark_third_frame_count_range_end_gp)));
        start_velocity[3] = random_float_between(target_direction_spark_first_vector_w_range_start_gp,
                                                 target_direction_spark_first_vector_w_range_end_gp);
        end_velocity[3] = random_float_between(target_direction_spark_second_vector_w_range_start_gp,
                                               target_direction_spark_second_vector_w_range_end_gp);
        FastVecScale(place, step, random_float_between(0.0f, 1.0f));
        FastVecAdd(place, place, &moby->pos);
        start_color =
            FastTweenColor(target_direction_spark_initial_color_range_start_gp,
                           target_direction_spark_initial_color_range_end_gp, random_float_between(0.0f, 1.0f));
        end_color = FastTweenColor(target_direction_spark_second_color_range_start_gp,
                                   target_direction_spark_second_color_range_end_gp, random_float_between(0.0f, 1.0f));
        PartType02Spawn(place, start_velocity, end_velocity, start_color, end_color, in_ticks, mid_ticks, out_ticks,
                        target_direction_spark_lookup_index_and_flags_gp);
    }
}

extern int truncate_float_to_s32(float);

/* The explosion of the ball: sparks (homing_spark_burst_*), fire that goes up (homing_spark_plume_*,
   explosion_burst_particle_*), three glows and a shake of the camera. Speeds per second, times in ticks. */
extern int homing_spark_burst_spark_count SDATA(homing_spark_burst_spark_count);
extern float homing_spark_burst_speed_min SDATA(homing_spark_burst_speed_min);
extern float homing_spark_burst_speed_max SDATA(homing_spark_burst_speed_max);
extern int explosion_burst_spark_initial_color_gp SDATA(explosion_burst_spark_initial_color_gp);
extern int explosion_burst_spark_second_color_gp SDATA(explosion_burst_spark_second_color_gp);
extern int homing_spark_burst_life SDATA(homing_spark_burst_life);
extern int homing_spark_burst_time2 SDATA(homing_spark_burst_time2);
extern int homing_spark_burst_time3 SDATA(homing_spark_burst_time3);
extern float explosion_burst_spark_vector_w_gp SDATA(explosion_burst_spark_vector_w_gp);
extern float explosion_burst_spark_second_vector_z_rate_gp SDATA(explosion_burst_spark_second_vector_z_rate_gp);
extern float homing_spark_burst_end_speed_scale SDATA(homing_spark_burst_end_speed_scale);
extern int homing_spark_plume_count SDATA(homing_spark_plume_count);
extern float homing_spark_plume_speed_min SDATA(homing_spark_plume_speed_min);
extern float homing_spark_plume_speed_max SDATA(homing_spark_plume_speed_max);
extern float explosion_burst_particle_scale_multiplier_gp SDATA(explosion_burst_particle_scale_multiplier_gp);
extern int explosion_burst_particle_frame_count_range_start_gp
    SDATA(explosion_burst_particle_frame_count_range_start_gp);
extern int explosion_burst_particle_frame_count_range_end_gp SDATA(explosion_burst_particle_frame_count_range_end_gp);
extern int explosion_burst_particle_second_frame_count_range_start_gp
    SDATA(explosion_burst_particle_second_frame_count_range_start_gp);
extern int explosion_burst_particle_second_frame_count_range_end_gp
    SDATA(explosion_burst_particle_second_frame_count_range_end_gp);
extern float homing_spark_plume_spread_radius SDATA(homing_spark_plume_spread_radius);
extern float explosion_burst_first_glow_scale_multiplier_gp SDATA(explosion_burst_first_glow_scale_multiplier_gp);
extern int explosion_burst_first_glow_duration_frames_gp SDATA(explosion_burst_first_glow_duration_frames_gp);
extern short
    l18_explosion_burst_first_glow_color_channel; /* KEPT: a byte: red. The next three are green, blue and alpha. */
extern float explosion_burst_second_glow_scale_multiplier_gp SDATA(explosion_burst_second_glow_scale_multiplier_gp);
extern int explosion_burst_second_glow_duration_frames_gp SDATA(explosion_burst_second_glow_duration_frames_gp);
extern short
    l18_explosion_burst_second_glow_color_channel; /* KEPT: a byte: red. The next three are green, blue and alpha. */
extern float explosion_burst_third_glow_scale_multiplier_gp SDATA(explosion_burst_third_glow_scale_multiplier_gp);
extern int explosion_burst_third_glow_duration_frames_gp SDATA(explosion_burst_third_glow_duration_frames_gp);
extern short
    l18_explosion_burst_third_glow_color_channel; /* KEPT: a byte: red. The next three are green, blue and alpha. */
extern float homing_spark_burst_shake_amplitude SDATA(homing_spark_burst_shake_amplitude);
extern int homing_spark_burst_shake_frames SDATA(homing_spark_burst_shake_frames);
extern unsigned char homing_spark_glow1_gba[3] MACRO_ADDR;
extern unsigned char homing_spark_glow2_gba[3] MACRO_ADDR;
extern unsigned char homing_spark_glow3_gba[3] MACRO_ADDR;
extern int explosion_burst_particle_first_color_choices[], explosion_burst_particle_second_color_choices[];

/* The explosion of an electric ball at its target. It is only to look at: the ball does the damage on its way. */
void spawn_electric_ball_explosion(Moby *moby) {
    QVec velocity;
    float offset[4] __attribute__((aligned(16)));
    int i, j;
    velocity = *(QVec *)&moby->pos;
    spawn_timed_projected_sprite_effect(&velocity, scale_ticks(30), 0x80806060, 0x801010);
    Sound_PlayClassSound(16, 0, (int)moby, MOBY_CLASS_DREK_FINAL_BOSS_ROBOT);
    for (i = 0; i < homing_spark_burst_spark_count;) {
        float elevation, angle, scale;
        int in_ticks, mid_ticks, out_ticks;
        elevation = random_float_between(-DEG(20), DEG(20));
        angle = random_angle_radians();
        BuildSphericalOffset(
            &velocity, random_float_between(homing_spark_burst_speed_min, homing_spark_burst_speed_max) * g_frame_time,
            angle, elevation);
        FastVecScale(offset, &velocity, homing_spark_burst_end_speed_scale);
        i++;
        offset[2] += explosion_burst_spark_second_vector_z_rate_gp * random_float_between(0.8f, 1.2f) * g_frame_time;
        velocity.v[3] = explosion_burst_spark_vector_w_gp;
        offset[3] = explosion_burst_spark_vector_w_gp;
        scale = random_float_between(0.8f, 1.2f);
        in_ticks = truncate_float_to_s32(scale_ticks(homing_spark_burst_life) * scale);
        mid_ticks = truncate_float_to_s32(scale_ticks(homing_spark_burst_time2) * scale);
        out_ticks = truncate_float_to_s32(scale_ticks(homing_spark_burst_time3) * scale);
        PartType02Spawn(&moby->pos, &velocity, offset, explosion_burst_spark_initial_color_gp,
                        explosion_burst_spark_second_color_gp, in_ticks, mid_ticks, out_ticks,
                        target_direction_spark_lookup_index_and_flags_gp);
    }
    for (j = 0; j < homing_spark_plume_count;) {
        float speed, elevation, angle, offset_x, offset_y, scale;
        int start_color, end_color, in_ticks, out_ticks;
        j++;
        speed = random_float_between(homing_spark_plume_speed_min, homing_spark_plume_speed_max) * g_frame_time;
        elevation = random_float_between(DEG(60), DEG(80));
        BuildSphericalOffset(&velocity, speed, random_angle_radians(), elevation);
        angle = random_angle_radians();
        offset_x = FastCos(angle);
        offset_x = offset_x * random_float_between(0.0f, homing_spark_plume_spread_radius);
        offset[0] = offset_x;
        offset_y = FastSin(angle);
        offset_y = offset_y * random_float_between(0.0f, homing_spark_plume_spread_radius);
        offset[2] = 0.0f;
        offset[1] = offset_y;
        FastVecAdd(offset, offset, &moby->pos);
        start_color = explosion_burst_particle_first_color_choices[random_integer_below(6)];
        end_color = explosion_burst_particle_second_color_choices[random_integer_below(6)];
        scale = explosion_burst_particle_scale_multiplier_gp * 400000.0f;
        in_ticks = scale_ticks(random_int_between(explosion_burst_particle_frame_count_range_start_gp,
                                                  explosion_burst_particle_frame_count_range_end_gp));
        out_ticks = scale_ticks(random_int_between(explosion_burst_particle_second_frame_count_range_start_gp,
                                                   explosion_burst_particle_second_frame_count_range_end_gp));
        PartType11Spawn_v(offset, &velocity, start_color, end_color, scale, in_ticks, out_ticks, speed, 0, 0);
    }
    if (explosion_burst_first_glow_scale_multiplier_gp > 0.0f) {
        Vec4f *pos = &moby->pos;
        int ticks = scale_ticks(explosion_burst_first_glow_duration_frames_gp);
        spawn_glow_particle(moby, pos, veldin2_zero_vec, explosion_burst_first_glow_scale_multiplier_gp, ticks,
                            *(unsigned char *)&l18_explosion_burst_first_glow_color_channel, homing_spark_glow1_gba[0],
                            homing_spark_glow1_gba[1], homing_spark_glow1_gba[2]);
    }
    if (explosion_burst_second_glow_scale_multiplier_gp > 0.0f) {
        Vec4f *pos = &moby->pos;
        int ticks = scale_ticks(explosion_burst_second_glow_duration_frames_gp);
        spawn_glow_particle(moby, pos, veldin2_zero_vec, explosion_burst_second_glow_scale_multiplier_gp, ticks,
                            *(unsigned char *)&l18_explosion_burst_second_glow_color_channel, homing_spark_glow2_gba[0],
                            homing_spark_glow2_gba[1], homing_spark_glow2_gba[2]);
    }
    if (explosion_burst_third_glow_scale_multiplier_gp > 0.0f) {
        Vec4f *pos = &moby->pos;
        int ticks = scale_ticks(explosion_burst_third_glow_duration_frames_gp);
        spawn_glow_particle(moby, pos, veldin2_zero_vec, explosion_burst_third_glow_scale_multiplier_gp, ticks,
                            *(unsigned char *)&l18_explosion_burst_third_glow_color_channel, homing_spark_glow3_gba[0],
                            homing_spark_glow3_gba[1], homing_spark_glow3_gba[2]);
    }
    if (homing_spark_burst_shake_amplitude > 0.0f) {
        CameraSystem *camera = &l18_camera;
        camera->shake[0].amplitude = homing_spark_burst_shake_amplitude;
        camera->shake[0].frames = scale_ticks(homing_spark_burst_shake_frames);
    }
}

/* The bolt of the electric ball: a line of points that waves and wanders, a thinner one that winds around it, and four
   small branches, two at each end. The electric water of level 15 (src/overlays/shared/electric_water.c) has the same
   code with its own data, and draw_water_bolt of that file draws both. */

extern int electric_bolt_initialization_requested SDATA(electric_bolt_initialization_requested); /* until the first */
extern float electric_bolt_initial_length_scale_gp SDATA(electric_bolt_initial_length_scale_gp); /* metres */
extern int electric_bolt_initial_frame_count_gp SDATA(electric_bolt_initial_frame_count_gp);
extern int electric_bolt_scaled_initial_frame_count MACRO_ADDR;
extern int electric_bolt_zero_at_start SDATA(electric_bolt_zero_at_start); /* only set to 0 here */
/* One for each branch */
extern short electric_bolt_branch_period_1_r[] MACRO_ADDR;
extern short electric_bolt_branch_period_2_r[] MACRO_ADDR;
extern short electric_bolt_branch_period_3_r[] MACRO_ADDR;
extern short electric_bolt_branch_peak_ticks_1_r[] MACRO_ADDR;
extern short electric_bolt_branch_peak_ticks_2_r[] MACRO_ADDR;
extern short electric_bolt_branch_peak_ticks_3_r[] MACRO_ADDR;

/* KEPT: the header has it with another type. */
void func_L18_002EC0C8_r(Moby *m) __asm__("func_L18_002EC0C8");

extern char hero_gravity_dir[];
/* The wave: its phase goes on by `speed` each frame and by `step` from point to point. */
extern float electric_bolt_wave_phase SDATA(electric_bolt_wave_phase);
extern float electric_bolt_wave_phase_speed SDATA(electric_bolt_wave_phase_speed);
extern float electric_bolt_wave_phase_step SDATA(electric_bolt_wave_phase_step);
extern float electric_bolt_wave_height_start SDATA(electric_bolt_wave_height_start); /* at the first point */
extern float electric_bolt_wave_height_end SDATA(electric_bolt_wave_height_end); /* and at the last */
extern float primary_bolt_z_jitter_range_start_gp SDATA(primary_bolt_z_jitter_range_start_gp);
extern float primary_bolt_z_jitter_range_end_gp SDATA(primary_bolt_z_jitter_range_end_gp);
/* How the thinner one winds around it; the swell makes it go up and down more and less. */
extern float electric_bolt_twist_phase SDATA(electric_bolt_twist_phase);
extern float electric_bolt_twist_phase_speed SDATA(electric_bolt_twist_phase_speed);
extern float electric_bolt_twist_phase_step SDATA(electric_bolt_twist_phase_step);
extern float electric_bolt_twist_height SDATA(electric_bolt_twist_height);
extern float electric_bolt_twist_width SDATA(electric_bolt_twist_width);
extern float electric_bolt_swell_phase SDATA(electric_bolt_swell_phase);
extern float electric_bolt_swell_phase_speed SDATA(electric_bolt_swell_phase_speed);
/* The same number in every version. It is written out for these two because the table that finds the places of the data
   in the other versions does not find this one. */
#if defined(VERSION_PAL_V1)
extern float electric_bolt_swell_phase_step SDATA(D_E1_L18_00161FAC);
#elif defined(VERSION_JP)
extern float electric_bolt_swell_phase_step SDATA(D_J_L18_001620AC);
#else
extern float electric_bolt_swell_phase_step SDATA(electric_bolt_swell_phase_step);
#endif
extern int electric_bolt_color SDATA(electric_bolt_color);
extern float electric_bolt_particle_direction_scale_gp
    SDATA(electric_bolt_particle_direction_scale_gp); /* speed of the sparks */
extern float electric_bolt_wander_blend SDATA(electric_bolt_wander_blend); /* how much each piece goes its own way */
extern float frame_scale MACRO_ADDR;
/* KEPT: a second symbol for the point before, as in points_base[i] == points[i - 1]. */
extern Vec4 electric_bolt_points[2][BOLT_POINTS]; /* the bolt, and the thinner one */
extern Vec4 electric_bolt_points_base[];
extern Vec4 electric_bolt_twist_offsets[]; /* how far the thinner one is to the side of the bolt */
extern float electric_bolt_wave_heights[]; /* how far each point is moved up now */
extern float electric_bolt_twist_heights[]; /* how far the thinner one is above the bolt */
extern BranchPointsPrev l18_electric_bolt_side_arc_predecessor_view[];
extern Vec4 l18_electric_bolt_side_arc_points[BOLT_BRANCHES][BOLT_BRANCH_POINTS];
extern short electric_bolt_branch_timers[] MACRO_ADDR; /* frames that each branch goes on, -1 none */
extern short electric_bolt_branch_alpha[] MACRO_ADDR;
extern short electric_bolt_branch_periods[] MACRO_ADDR; /* how long they go on */
extern short electric_bolt_branch_peak_ticks[] MACRO_ADDR; /* a branch is brightest when its timer is here */
extern float veldin2_camera_pos[];

/* initialize_electric_bolt_effect_if_requested: before the first bolt, puts its points on the straight line, with no
   waves and no branches.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/entities/002a7220.c, FUN_L18_002eacd8. */
void func_L18_002EC0C8_r(Moby *m) {
    struct ElectricBallVars *vars = (struct ElectricBallVars *)m->pvars;
    float way[4];
    float step[4];
    int i;
    int j;
    if (electric_bolt_initialization_requested != 0) {
        electric_bolt_initialization_requested = 0;
        electric_bolt_zero_at_start = 0;
        electric_bolt_scaled_initial_frame_count = scale_ticks(electric_bolt_initial_frame_count_gp);
        electric_bolt_color = 0x7F2020;
        FastVecSub(way, &vars->bolt_end, &m->pos);
        vec_scale_to_length(step, way, electric_bolt_initial_length_scale_gp / 20.0f);
        qcopy(electric_bolt_points, &m->pos);
        for (i = 1; i < BOLT_POINTS; i++) {
            FastVecAdd(&electric_bolt_points[0][i], &electric_bolt_points_base[i], step);
            *(int *)&electric_bolt_wave_heights[i] = 0;
            clear_u64_value(&electric_bolt_twist_offsets[i]);
            *(int *)&electric_bolt_twist_heights[i] = 0;
        }
        for (j = 0; j < BOLT_BRANCHES; j++)
            electric_bolt_branch_timers[j] = -1;
        *electric_bolt_branch_periods = 8;
        *electric_bolt_branch_peak_ticks = 4;
        *electric_bolt_branch_period_1_r = 4;
        *electric_bolt_branch_peak_ticks_1_r = 2;
        *electric_bolt_branch_peak_ticks_2_r = 4;
        *electric_bolt_branch_period_2_r = 8;
        *electric_bolt_branch_period_3_r = 4;
        *electric_bolt_branch_peak_ticks_3_r = 2;
        *(int *)&electric_bolt_wave_phase = 0;
        *(int *)&electric_bolt_twist_phase = 0;
        *(int *)&electric_bolt_swell_phase = 0;
    }
}

/* A frame of the bolt from the ball to a place near it (bolt_end), and three sparks: update_water_bolt with other data.
   */
void update_electric_bolt(Moby *m) {
    Vec4 work[10];
    Vec4 pieces[BOLT_BRANCH_POINTS];
    struct ElectricBallVars *vars = (struct ElectricBallVars *)m->pvars;
    unsigned char is_gold = *(unsigned char *)hero_globals_base;
    float spacing;
    int i;
    int k;
    float turn;
    int spin;

    electric_bolt_wave_phase = FastAddRots(electric_bolt_wave_phase, electric_bolt_wave_phase_speed);
    electric_bolt_twist_phase = FastSubRots(electric_bolt_twist_phase, electric_bolt_twist_phase_speed);
    electric_bolt_swell_phase = FastAddRots(electric_bolt_swell_phase, electric_bolt_swell_phase_speed);
    spacing = fast_vec_dist(&m->pos, &vars->bolt_end) * 0.05f;
    if (is_gold) {
        electric_bolt_color = 0x7F2040;
    } else {
        electric_bolt_color = 0x7F2020;
    }
    /* work[0] is the way of the bolt, a little up; work[3] the piece that comes next */
    FastVecSub(&work[0], &vars->bolt_end, &m->pos);
    vec_scale_to_length(&work[0], &work[0], 1.0f);
    FastVecCross(&work[1], &work[0], hero_gravity_dir);
    rotate_vector_around_axis(&work[0], &work[0], &work[1], DEG(10));
    FastVecScale(&work[3], &work[0], spacing);
    qcopy(electric_bolt_points[0], &m->pos);
    qcopy(electric_bolt_points[1], &m->pos);
    for (i = 1; i < BOLT_POINTS; i++) {
        float wave;
        float to_target;
        float length;
        float yaw;
        float pitch;
        wave = electric_bolt_wave_height_start +
               (electric_bolt_wave_height_end - electric_bolt_wave_height_start) * (IntToFloat(i) * 0.05f);
        wave = wave * FastSin(normalize_angle(electric_bolt_wave_phase + (float)i * electric_bolt_wave_phase_step));
        wave = wave + randf_sym(primary_bolt_z_jitter_range_start_gp, primary_bolt_z_jitter_range_end_gp);
        electric_bolt_points[0][i].f[2] = electric_bolt_points[0][i].f[2] - electric_bolt_wave_heights[i];
        electric_bolt_wave_heights[i] = wave;
        yaw = random_angle_radians();
        pitch = random_angle_radians();
        BuildSphericalOffset(&work[1], spacing, yaw, pitch);
        work[1].f[2] = work[1].f[2] * 0.5f;
        lerp_vector(&work[2], &work[3], &work[1], electric_bolt_wander_blend);
        length = FastVecLength(&work[2]);
        if (length == 0.0f) {
            qcopy(&electric_bolt_points[0][i], &electric_bolt_points[0][i - 1]);
        } else {
            FastVecScale(&work[2], &work[2], spacing / length);
            FastVecAdd(&electric_bolt_points[0][i], &electric_bolt_points_base[i], &work[2]);
            qcopy(&work[3], &work[2]);
        }
        electric_bolt_points[0][i].f[2] = electric_bolt_points[0][i].f[2] + wave;
        FastVecSub(&work[1], &electric_bolt_points[0][i], &electric_bolt_points_base[i]);
        /* bends it to the target, the last points more */
        FastVecSub(&work[5], &vars->bolt_end, &electric_bolt_points[0][i]);
        to_target = FastVecLength(&work[5]);
        if (to_target != 0.0f) {
            float bend;
            if (i == 19) {
                bend = 0.5f;
                spacing = to_target;
            } else if (i >= 16) {
                bend = 0.5f;
                spacing = to_target / IntToFloat(19 - i);
            } else {
                bend = 0.1f;
            }
            FastVecScale(&work[5], &work[5], spacing / to_target);
            lerp_vector(&work[3], &work[3], &work[5], bend);
        }
        /* the thinner one; its second half goes back as the first half came */
        if (i < BOLT_POINTS / 2) {
            float twist;
            float up;
            float side_yaw;
            float out;
            twist = normalize_angle(electric_bolt_twist_phase + (float)i * electric_bolt_twist_phase_step);
            up = electric_bolt_twist_height *
                 FastSin(normalize_angle(electric_bolt_swell_phase + (float)i * electric_bolt_swell_phase_step));
            qcopy(&electric_bolt_points[1][i], &electric_bolt_points[0][i]);
            up = up * FastSin(twist) + randf_sym(0.0f, 0.1f);
            electric_bolt_points[1][i].f[2] = electric_bolt_points[1][i].f[2] + up;
            electric_bolt_twist_heights[i] = up;
            side_yaw = FastAddRots(fast_atan2(work[1].f[0], work[1].f[1]), DEG(90));
            out = electric_bolt_twist_width * FastCos(twist);
            work[4].f[0] = FastCos(side_yaw) * out;
            work[4].f[1] = FastSin(side_yaw) * out;
            work[4].f[2] = 0.0f;
            qcopy(&electric_bolt_twist_offsets[i], &work[4]);
            FastVecAdd(&electric_bolt_points[1][i], &electric_bolt_points[1][i], &work[4]);
        } else {
            int mirror = 21 - i;
            qcopy(&electric_bolt_points[1][i], &electric_bolt_points[0][i]);
            electric_bolt_points[1][i].f[2] = electric_bolt_points[1][i].f[2] + electric_bolt_twist_heights[mirror];
            FastVecAdd(&electric_bolt_points[1][i], &electric_bolt_points[1][i], &electric_bolt_twist_offsets[mirror]);
            qcopy(&work[4], &electric_bolt_twist_offsets[i]);
        }
    }
    FastVecCross(&work[6], &work[0], hero_gravity_dir);
    vec_scale_to_length(&work[6], &work[6], 1.0f);
    vec_scale_to_length(&work[7], hero_gravity_dir, 1.0f);
    for (k = 0; k < BOLT_BRANCHES; k++) {
        float length;
        if (k < 2) {
            qcopy(&work[8], &m->pos);
            length = 0.4f;
        } else {
            qcopy(&work[8], &vars->bolt_end);
            length = 0.5f;
        }
        if (FastDecTimer(&electric_bolt_branch_timers[k])) {
            /* a new branch, a zigzag */
            int j;
            electric_bolt_branch_timers[k] = scale_ticks(electric_bolt_branch_periods[k]);
            electric_bolt_branch_alpha[k] = 0;
            spacing = randf_sym(DEG(30), DEG(60));
            turn = random_float_between(-DEG(60), DEG(10));
            FastVecScale(&work[5], &work[0], length);
            rotate_vector_around_axis(&work[5], &work[5], &work[6], turn);
            rotate_vector_around_axis(&work[5], &work[5], &work[7], spacing);
            qcopy(&l18_electric_bolt_side_arc_points[k][0], &work[8]);
            FastVecAdd(&l18_electric_bolt_side_arc_points[k][1], &work[8], &work[5]);
            length = 1.0f; /* from here on the sign of the turn */
            for (j = 2; j < BOLT_BRANCH_POINTS; j++) {
                FastVecSub(&work[9], &l18_electric_bolt_side_arc_predecessor_view[k].before[j - 1], veldin2_camera_pos);
                turn = random_float_between(DEG(10), DEG(55)) * length;
                length = -length;
                rotate_vector_around_axis(&work[5], &work[5], &work[9], turn);
                FastVecAdd(&l18_electric_bolt_side_arc_points[k][j],
                           &l18_electric_bolt_side_arc_predecessor_view[k].before[j - 1], &work[5]);
            }
        } else {
            int j;
            for (j = 1; j < BOLT_BRANCH_POINTS; j++) {
                FastVecSub(&pieces[j], &l18_electric_bolt_side_arc_points[k][j],
                           &l18_electric_bolt_side_arc_predecessor_view[k].before[j - 1]);
                pieces[j].f[0] += randf_sym(0.0f, 0.1f);
                pieces[j].f[1] += randf_sym(0.0f, 0.1f);
                pieces[j].f[2] += randf_sym(0.0f, 0.1f);
            }
            qcopy(&l18_electric_bolt_side_arc_points[k][0], &work[8]);
            for (j = 1; j < BOLT_BRANCH_POINTS; j++) {
                FastVecAdd(&l18_electric_bolt_side_arc_points[k][j],
                           &l18_electric_bolt_side_arc_predecessor_view[k].before[j - 1], &pieces[j]);
            }
            {
                int off_peak = electric_bolt_branch_peak_ticks[k];
                int timer = electric_bolt_branch_timers[k];
                float part;
                if (off_peak < timer) {
                    off_peak = timer - off_peak;
                } else {
                    off_peak = off_peak - timer;
                }
                part = IntToFloat(off_peak);
                part = part / IntToFloat(scale_ticks(15));
                electric_bolt_branch_alpha[k] = truncate_float_to_s32_r((1.0f - part) * 32.0f);
            }
        }
    }
    /* two sparks at the start that fly along, and one at the target */
    spacing = randf_sym(DEG(30), DEG(60));
    turn = random_float_between(-DEG(30), DEG(60));
    FastVecScale(&work[5], &work[0], electric_bolt_particle_direction_scale_gp * frame_scale);
    rotate_vector_around_axis(&work[5], &work[5], &work[6], turn);
    rotate_vector_around_axis(&work[5], &work[5], &work[7], spacing);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    turn = random_float_between(0.2f, 0.6f); /* from here on the size */
    spawn_flare_particle(&m->pos, scale_ticks(15), turn * 0.3f, turn, electric_bolt_color | 0x7F000000, 0, spin,
                         &work[5], 0.0f);
    spin = -spin;
    spawn_flare_particle(&m->pos, scale_ticks(15), turn * 0.15f, turn * 0.5f, 0x307F7F7F, 0, spin, &work[5], 0.0f);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    turn = random_float_between(0.15f, 3.0f);
    spawn_flare_particle(&vars->bolt_end, scale_ticks(12), turn * 0.1f, turn, electric_bolt_color | 0x7F000000, 0, spin,
                         veldin2_zero_vec, 0.0f);
}

/* A square, two metres wide. */
extern QuadCorner billboard_quad_pair_corners[];
extern float billboard_quad_pair_uvs[][2];
extern int l18_billboard_quad_pair_first_color SDATA(l18_billboard_quad_pair_first_color);
extern float l18_billboard_quad_pair_first_corner_scale_base SDATA(l18_billboard_quad_pair_first_corner_scale_base);
extern float l18_billboard_quad_pair_second_corner_scale_base SDATA(l18_billboard_quad_pair_second_corner_scale_base);

/* Puts the quad, `half_size` metres to each side, on the matrix `view`, in one colour. */
#define DRAW_GLOW_QUAD(quad_color, half_size)                                 \
    color = quad_color;                                                       \
    quad.color[3] = color;                                                    \
    quad.color[2] = color;                                                    \
    quad.color[1] = color;                                                    \
    quad.color[0] = color;                                                    \
    size = half_size;                                                         \
    for (i = 0; i < 4; i++) {                                                 \
        FastVecScale(&quad.corner[i], &billboard_quad_pair_corners[i], size); \
        transform_vector(&quad.corner[i], &quad.corner[i], &view[0]);         \
        quad.uv[i][0] = billboard_quad_pair_uvs[i][0];                        \
        quad.uv[i][1] = billboard_quad_pair_uvs[i][1];                        \
    }                                                                         \
    draw_world_quad(&quad, 0, 0);

/* Draws the glow at the start of the bolt: two quads that face the camera, 0.3 m nearer to it, whose sizes tremble.
   (draw_water_bolt_glow of level 15 is the same.) KEPT: the moby as an array of vectors; the second one is its place.
   */
void draw_moby_billboard_quad_pair(QuadCorner *pos) {
    CornerQuad quad;
    QuadCorner view[4]; /* towards the camera, to the side, up, and where it is */
    unsigned int color;
    float size;
    int i;
    quad.tex0 = GetEffectTex(11);
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    pos = pos + 1;
    FastVecSub(&view[3], veldin2_camera_pos, pos);
    vec_scale_to_length(&view[3], &view[3], 0.3f);
    FastVecAdd(&view[3], &view[3], pos);
    view[3].f[3] = 1.0f;
    FastVecSub(&view[0], veldin2_camera_pos, &view[3]);
    vec_scale_to_length(&view[0], &view[0], 1.0f);
    FastVecCross(&view[1], &view[0], &g_hero.gravity_dir);
    vec_scale_to_length(&view[1], &view[1], -1.0f);
    FastVecCross(&view[2], &view[1], &view[0]);
    DRAW_GLOW_QUAD(l18_billboard_quad_pair_first_color,
                   l18_billboard_quad_pair_first_corner_scale_base + randf_sym(0.0f, 0.025f))
    DRAW_GLOW_QUAD(electric_bolt_color, l18_billboard_quad_pair_second_corner_scale_base + randf_sym(0.0f, 0.05f))
}

/* ---- The missiles of the last fight ---- */

/* Moby.state of a missile */
enum FightMissileState {
    MISSILE_STARTS = 0,
    MISSILE_WAITS = 1, /* hidden, until the boss lets it out */
    MISSILE_WANDERS = 2,
    MISSILE_DIVES = 3,
    MISSILE_IS_STUCK = 4 /* in the ground, and explodes soon */
};

#define TRAIL_POINTS 16 /* in memory */
#define TRAIL_LENGTH 4.0f /* used */

/* A missile (MOBY_CLASS_DREK_FIGHT_MISSILE); there are 36, all in one group. */
struct FightMissileVars {
    u8 pad_00[16];
    Vec4A trail[TRAIL_POINTS]; /* 0x10 where it was, one place every four frames */
    Vec4A wander_target; /* 0x110 */
    Vec4f home; /* 0x120 on the ground where it was placed; it wanders above and dives to it */
    Vec4f velocity; /* 0x130 per frame, when it began to dive */
    f32 turn_speed; /* 0x140 radians per frame */
    f32 climb_speed; /* 0x144 */
    f32 yaw_offset; /* 0x148 added to the way to the target; nothing here sets it */
    f32 dive; /* 0x14C 0 to 1: how much of its way is down to home */
    f32 turn_accel; /* 0x150 */
    f32 max_turn_speed; /* 0x154 */
    f32 climb_accel; /* 0x158 */
    f32 max_climb_speed; /* 0x15C */
    s32 timer; /* 0x160 */
    s16 trail_len; /* 0x164 */
    s16 trail_head; /* 0x166 the newest one */
    f32 glow_phase; /* 0x168 */
    Moby *owner; /* 0x16C the boss */
};

extern float l18_drek_missile_roll_rate_degrees_gp SDATA(l18_drek_missile_roll_rate_degrees_gp); /* 360 per second */
extern float l18_drek_missile_wander_horizontal_speed_gp SDATA(l18_drek_missile_wander_horizontal_speed_gp); /* 20 */
extern float l18_drek_missile_dive_speed_gp SDATA(l18_drek_missile_dive_speed_gp); /* 40 */
extern int l18_drek_missile_wander_to_dive_random_bound_gp
    SDATA(l18_drek_missile_wander_to_dive_random_bound_gp); /* 1000 */
extern int update_drek_fight_missile_wander_movement(Moby *moby, float *target);
extern void select_drek_fight_missile_wander_target(Moby *moby, void *out);
extern void update_drek_fight_missile_trail_and_queue_effects(Moby *moby);

/* A missile: it wanders over its home until it dives, one frame in 1000 (at every frame rate), sticks in the ground for
   a second and a half, explodes, and comes back 20 m above the camera. */
void drek_fight_missile_update(Moby *moby) {
    Moby *m = moby;
    struct FightMissileVars *vars = (struct FightMissileVars *)m->pvars;
    if (m->state != MISSILE_IS_STUCK) {
        m->rot.x = FastAddRots(m->rot.x, l18_drek_missile_roll_rate_degrees_gp * DEG_TO_RAD * g_frame_time);
    }
    if (veldin2_game_mode == GAME_MODE_CUTSCENE && veldin2_scene_number == 3) {
        DeleteMoby(moby);
        return;
    }
    switch (m->state) {
        case MISSILE_STARTS: {
            float per_frame_sq = g_frame_time_sq;
            float per_frame = g_frame_time;
            vars->climb_accel = per_frame_sq * 10.0f;
            vars->max_turn_speed = per_frame * DEG(720);
            vars->turn_accel = per_frame_sq * DEG(180);
            vars->max_climb_speed = per_frame * 10.0f;
            vars->glow_phase = random_angle_radians();
            m->draw_dist = 255;
            qcopy(&vars->home, &m->pos);
            vars->home.z += 5.0f;
            vars->home.z = probe_ground_height(&vars->home, 0, 0.5f);
            select_drek_fight_missile_wander_target(moby, &vars->wander_target);
            m->state = MISSILE_WAITS;
            m->flags |= MOBY_HIDDEN;
            m->visible = 0;
            m->collision = 0;
            break;
        }
        case MISSILE_WANDERS: {
            Vec4A *target = &vars->wander_target;
            if (update_drek_fight_missile_wander_movement(moby, (float *)target)) {
                select_drek_fight_missile_wander_target(moby, target);
            }
            update_drek_fight_missile_trail_and_queue_effects(moby);
            if (random_integer_below(l18_drek_missile_wander_to_dive_random_bound_gp)) {
                return;
            }
            m->state = MISSILE_DIVES;
            vars->velocity.x = FastCos(m->rot.z) * (l18_drek_missile_wander_horizontal_speed_gp * g_frame_time);
            vars->velocity.y = FastSin(m->rot.z) * (l18_drek_missile_wander_horizontal_speed_gp * g_frame_time);
            vars->velocity.z = vars->climb_speed;
            *(int *)&vars->dive = 0;
            break;
        }
        case MISSILE_DIVES: {
            float step[4];
            float tip[4];
            FastVecSub(step, &vars->home, &m->pos);
            vec_scale_to_length(step, step, l18_drek_missile_dive_speed_gp * g_frame_time);
            ApproachValue(&vars->dive, 1.0f, g_frame_time);
            lerp_vector(step, &vars->velocity, step, vars->dive);
            FastVecAdd(&m->pos, &m->pos, step);
            m->rot.z = fast_atan2(step[0], step[1]);
            m->rot.y = -fast_atan2(vector_length_xy(step), step[2]);
            vec_scale_to_length(tip, &m->rot_row0, 1.0f);
            FastVecAdd(tip, tip, &m->pos);
            update_drek_fight_missile_trail_and_queue_effects(moby);
            /* its point, a metre ahead, is in the ground */
            if (tip[2] < vars->home.z) {
                float lowest;
                Moby_PlaySound(1, 0, (int)moby);
                m->state = MISSILE_IS_STUCK;
                vars->timer = scale_ticks(90);
                lowest = vars->home.z + 0.7f;
                if (m->pos.z < lowest) {
                    m->pos.z = lowest;
                }
            }
            break;
        }
        case MISSILE_IS_STUCK: {
            float pitch = m->rot.y;
            if (pitch < DEG(50)) {
                pitch = DEG(50);
            }
            step_angle_toward_target(&m->rot.y, 0, pitch, g_frame_time * DEG(720));
            if (fast_dec_timer(&vars->timer)) {
                int i;
                Vec4f *pos = &m->pos;
                m->state = MISSILE_WANDERS;
                vars->trail_len = 0;
                spawn_explosion(vars->owner, veldin2_zero_vec, pos, 1.0f, 1.0f, 10, 3, 16, 1.5f, 0.5f, 9.0f, 1.0f, 2,
                                5.0f, 0, 0, -1, 0);
                qcopy(pos, veldin2_camera_pos);
                m->pos.z += 20.0f;
                for (i = 0; (float)i < TRAIL_LENGTH; i++) {
                    qcopy(&vars->trail[i], pos);
                }
            } else {
                update_drek_fight_missile_trail_and_queue_effects(moby);
            }
            break;
        }
    }
}

/* The boss lets out every missile of a group that waits; they all start at `pos`. Returns 0 when there was one, else 1.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l18/gameplay/vendor/002efb88.c, FUN_L18_002f0030. */
int activate_drek_fight_missiles_in_group(Moby *owner, int group, float *pos) {
    s16 *entry = veldin2_moby_groups[group];
    int none;
    int i;
    if (entry == 0)
        return 1;
    none = 1;
    while (1) {
        Moby *m = (Moby *)(GROUP_MOBY(*entry) + (int)veldin2_moby_table);
        if (m->oclass == MOBY_CLASS_DREK_FIGHT_MISSILE && m->state == MISSILE_WAITS) {
            struct FightMissileVars *vars = (struct FightMissileVars *)m->pvars;
            none = 0;
            qcopy(&m->pos, pos);
            i = 0;
            do {
                qcopy(&vars->trail[i], &m->pos);
                i++;
            } while ((float)i < TRAIL_LENGTH);
            vars->owner = owner;
            m->visible = 1;
            m->flags &= ~MOBY_HIDDEN;
            m->collision = m->pclass->collision;
            m->state = MISSILE_WANDERS;
        }
        if (*entry++ < 0)
            return none;
    }
}

/* The end of the function before, once more; nothing calls it (assumed). */
INCLUDE_ASM("asm/overlays", func_L18_002F1444);

/* Degrees it looks up or down for each metre per frame that it climbs */
extern float drek_missile_wander_vertical_velocity_to_pitch_scale_gp
    SDATA(drek_missile_wander_vertical_velocity_to_pitch_scale_gp);

/* Steers a missile to `target`. Returns 1 when it needs a new one: it is there, or 3 seconds are over. A missile that
   is nearer than 4.5 m to the boss gets a target 15 to 20 m away from the boss. */
int update_drek_fight_missile_wander_movement(Moby *moby, float *target) {
    float way[4];
    float away[4];
    struct FightMissileVars *vars = (struct FightMissileVars *)moby->pvars;
    Moby *owner;
    float yaw;

    FastVecSub(way, target, &moby->pos);
    yaw = FastAddRots(fast_atan2(way[0], way[1]), vars->yaw_offset);
    SteerAngleWithVelocity(&moby->rot.z, &vars->turn_speed, yaw, vars->turn_accel, vars->turn_accel,
                           vars->max_turn_speed);
    moby->pos.x += FastCos(moby->rot.z) * (l18_drek_missile_wander_horizontal_speed_gp * g_frame_time);
    moby->pos.y += FastSin(moby->rot.z) * (l18_drek_missile_wander_horizontal_speed_gp * g_frame_time);
    ApproachWithVelocity(&moby->pos.z, &vars->climb_speed, target[2], vars->climb_accel, vars->climb_accel,
                         vars->max_climb_speed);
    moby->rot.y = drek_missile_wander_vertical_velocity_to_pitch_scale_gp * vars->climb_speed;
    if (FastVecLength(way) < 2.0f) {
        return 1;
    }
    if (fast_dec_timer(&vars->timer)) {
        return 1;
    }
    owner = vars->owner;
    if (owner) {
        FastVecSub(away, &moby->pos, &owner->pos);
        if (!(vector_length_xy(away) < 4.5f)) {
            return 0;
        }
        vec_set_length_xy(away, away, random_float_between(15.0f, 20.0f));
        FastVecAdd(away, away, &vars->owner->pos);
        away[2] = target[2];
        qcopy(target, away);
    }
    return 0;
}

/* Metres from home: over the ground 5 to 15, and 4 to 16 up */
extern float drek_missile_wander_radius_range_end_gp SDATA(drek_missile_wander_radius_range_end_gp);
extern float drek_missile_wander_radius_range_start_gp SDATA(drek_missile_wander_radius_range_start_gp);
extern float drek_missile_wander_z_offset_range_start_gp SDATA(drek_missile_wander_z_offset_range_start_gp);
extern float drek_missile_wander_z_offset_range_end_gp SDATA(drek_missile_wander_z_offset_range_end_gp);

/* Picks a random place over the home of a missile, for the next 3 seconds. */
void select_drek_fight_missile_wander_target(Moby *moby, void *out) {
    struct FightMissileVars *vars = (struct FightMissileVars *)moby->pvars;
    float offset[3];
    float radius =
        random_float_between(drek_missile_wander_radius_range_start_gp, drek_missile_wander_radius_range_end_gp);
    float angle = random_angle_radians();
    offset[0] = FastCos(angle) * radius;
    offset[1] = FastSin(angle) * radius;
    offset[2] = 0.0f;
    offset[2] =
        random_float_between(drek_missile_wander_z_offset_range_start_gp, drek_missile_wander_z_offset_range_end_gp);
    FastVecAdd(out, offset, &vars->home);
    vars->timer = scale_ticks(180);
}

/* For tests (assumed): nothing in the game sets them. */
extern int l18_drek_missile_group_effects_disabled SDATA(l18_drek_missile_group_effects_disabled);
extern int drek_missile_trails_hidden SDATA(drek_missile_trails_hidden);

/* KEPT: a WorldQuad with other types. */
struct TrailQuad {
    Vec4 corner[4];
    u32 color[4];
    f32 uv[4][2];
    union {
        u64 value;
        volatile u64 ordered;
    } clamp;
    u64 tex0;
    u64 tex1;
    u64 alpha;
};
/* The four parts of GS_REG_ALPHA: GS_BLEND_ADD */
extern int drek_missile_trail_alpha_a SDATA(drek_missile_trail_alpha_a);
extern int drek_missile_trail_alpha_b SDATA(drek_missile_trail_alpha_b);
extern int drek_missile_trail_alpha_c SDATA(drek_missile_trail_alpha_c);
extern int drek_missile_trail_alpha_d SDATA(drek_missile_trail_alpha_d);
extern int drek_missile_trail_color_head SDATA(drek_missile_trail_color_head);
extern int drek_missile_trail_color_tail SDATA(drek_missile_trail_color_tail);
extern void libc_memset(void *, int, int);
extern float drek_missile_trail_texture_coordinates[4][2];

/* Draws the trails of all missiles of the group: upright ribbons, 0.3 m high, that fade to their end. The first missile
   of a frame asks for it, for all. */
void draw_drek_fight_missile_group_trails(Moby *moby) {
    struct TrailQuad quads[TRAIL_POINTS];
    float edge[2][4];
    s16 *entry;
    Moby *missile;
    struct FightMissileVars *vars;
    float scroll;
    float part;
    int i;
    int j;
    int k;
    int n;
    int from;

    if (l18_drek_missile_group_effects_disabled != 0) {
        return;
    }
    for (i = 0; i < TRAIL_POINTS; i++) {
        quads[i].tex0 = ((long (*)(int))GetEffectTex)(19);
        quads[i].clamp.value = GS_CLAMP_REPEAT;
        quads[i].tex1 = GS_TEX1_SMOOTH;
        quads[i].alpha = (u64)drek_missile_trail_alpha_a | ((u64)drek_missile_trail_alpha_b << 2) |
                         ((u64)drek_missile_trail_alpha_c << 4) | ((u64)drek_missile_trail_alpha_d << 6) |
                         0x8000000000ULL;
        /* The points move on only every fourth frame; this lets the colours go on between them. */
        scroll = IntToFloat((veldin2_frame_count + 3) & 3) * 0.0625f;
        for (j = 0; j < 4; j++) {
            quads[i].uv[j][0] = drek_missile_trail_texture_coordinates[j][0];
            quads[i].uv[j][1] = drek_missile_trail_texture_coordinates[j][1];
            part = IntToFloat(i + 1 - (j >> 1)) * 0.25f + scroll;
            if (part > 1.0f) {
                part = 1.0f;
            } else if (part < 0.0f) {
                part = 0.0f;
            }
            quads[i].color[j] = FastTweenColor(drek_missile_trail_color_head, drek_missile_trail_color_tail, part);
        }
    }
    libc_memset(edge, 0, 32);
    edge[0][2] = 0.15f;
    edge[1][2] = -0.15f;
    entry = veldin2_moby_groups[moby->group];
    do {
    again:
        missile = (Moby *)(GROUP_MOBY(*entry) + (int)veldin2_moby_table);
        if (missile->oclass != MOBY_CLASS_DREK_FIGHT_MISSILE) {
            goto again; /* (BUG: with the same entry, so it would never end. The group has only missiles.) */
        }
        vars = (struct FightMissileVars *)missile->pvars;
        for (n = 0; n < vars->trail_len; n++) {
            from = (vars->trail_head - n + TRAIL_POINTS - 1) & (TRAIL_POINTS - 1);
            if (drek_missile_trails_hidden == 0) {
                for (k = 0; k < 4; k++) {
                    FastVecAdd(&quads[n].corner[k], &vars->trail[(from + (k >> 1)) & (TRAIL_POINTS - 1)], edge[k & 1]);
                }
                draw_world_quad(&quads[n], 0, 0);
            }
        }
    } while (*entry++ >= 0);
}

extern float drek_missile_glow_pulse_speed SDATA(drek_missile_glow_pulse_speed); /* degrees per second */
extern float drek_missile_dive_glow_pulse_speed SDATA(drek_missile_dive_glow_pulse_speed); /* when it is stuck */
extern int drek_missile_glow_color_a SDATA(drek_missile_glow_color_a);
extern int drek_missile_glow_color_b SDATA(drek_missile_glow_color_b);
extern float drek_missile_glow_size SDATA(drek_missile_glow_size);
extern float drek_missile_glow_offset SDATA(drek_missile_glow_offset); /* metres along the missile */

/* Draws the pulsing glow at the end of all missiles of the group; it pulses twice as fast on one that is stuck. */
void render_drek_fight_missile_group_effects(Moby *moby) {
    s16 *entry;
    float pulse, stuck_pulse;
    if (l18_drek_missile_group_effects_disabled != 0) {
        return;
    }
    entry = veldin2_moby_groups[moby->group];
    pulse = drek_missile_glow_pulse_speed * DEG_TO_RAD * g_frame_time;
    stuck_pulse = drek_missile_dive_glow_pulse_speed * DEG_TO_RAD * g_frame_time;
    do {
        Moby *missile = (Moby *)(veldin2_moby_table + (*(u16 *)entry & 0x7FFF) * 256);
        if (missile->oclass == MOBY_CLASS_DREK_FIGHT_MISSILE) {
            struct FightMissileVars *vars = (struct FightMissileVars *)missile->pvars;
            int color = FastTweenColor(drek_missile_glow_color_a, drek_missile_glow_color_b,
                                       FastSin(vars->glow_phase) * 0.5f + 0.5f);
            float place[4];
            int state;
            vec_scale_to_length(place, &missile->rot_row0, drek_missile_glow_offset);
            FastVecAdd(place, place, &missile->pos);
            state = missile->state;
            switch (state) {
                case MISSILE_WANDERS:
                case MISSILE_DIVES:
                    draw_glow_facing_camera(place, color, drek_missile_glow_size, 0.0f);
                    vars->glow_phase = FastAddRots(vars->glow_phase, pulse);
                    break;
                case MISSILE_IS_STUCK:
                    draw_glow_facing_camera(place, color, drek_missile_glow_size, 0.0f);
                    vars->glow_phase = FastAddRots(vars->glow_phase, stuck_pulse);
                    break;
            }
        }
    } while (*(entry++) >= 0);
}

extern int drek_missile_effect_callbacks_last_queued_frame_gp SDATA(drek_missile_effect_callbacks_last_queued_frame_gp);

/* Adds the place of a missile to its trail, and once per frame asks for the trails and glows of the group. */
void update_drek_fight_missile_trail_and_queue_effects(Moby *moby) {
    struct FightMissileVars *vars = (struct FightMissileVars *)moby->pvars;
    int offset;
    int frame;
    int last_frame;
    if ((veldin2_frame_count & 3) == 0) {
        vars->trail_head = (*(u16 *)&vars->trail_head + 1) & (TRAIL_POINTS - 1);
        if ((float)vars->trail_len < TRAIL_LENGTH) {
            vars->trail_len = *(u16 *)&vars->trail_len + 1;
        }
    }
    /* KEPT: vars->trail[vars->trail_head], by its offset. */
    offset = vars->trail_head << 4;
    qcopy((char *)(offset + (int)vars) + 16, &moby->pos);
    frame = veldin2_frame_count;
    last_frame = drek_missile_effect_callbacks_last_queued_frame_gp;
    *(float *)((char *)vars + offset + 28) = 1.0f;
    if (frame != last_frame) {
        drek_missile_effect_callbacks_last_queued_frame_gp = frame;
        AddDrawCallback(draw_drek_fight_missile_group_trails, moby);
        AddDrawCallback(render_drek_fight_missile_group_effects, moby);
    }
}
