/* Batalia (level 8), first part: the bomber tanks and their bombs, the bomb throwers and theirs, the shuttle between
   the parts of the level, the guided rockets, the small fighters that fly round it, and the water. Also a bolt pickup
   that nothing makes. Starts at 0x002B9438 (was vendor_002B9438.c). The other enemies are in
   cannon_gunship_bolt_thief.c and commando_deserter_and_effects.c. */
#include "common.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/smoke_puff_projectiles.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "structs/collision.h"
#include "enums/level.h"
#include "enums/moby_class.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "game/ui/hud.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "game/audio/music.h"
#include "game/render/partupd.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/trigger_switches_and_hoverboard.h"
#include "asm_functions/level_08.h"
#include "overlays/l08_batalia/offset_effects.h"
#include "callees.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/candidate_adjacency_masks.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/pad.h"
#include "structs/particle.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "enums/hero_state.h"
#include "enums/item_id.h"
#include "pvars/batalia.h"
#include "pvars/flying_piece.h"
#include "structs/checkpoint.h"
#include "structs/help.h"
#include "structs/knockback.h"
#include "structs/moby_motion.h"
#include "enums/game_mode.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
extern char g_hero_moby[];

extern unsigned char gSkillPoints[];
extern Hero g_hero;
extern char level_bolts[];
extern char saved_mission_state[];
extern char gSpecialItems[];

#define BATALIA_PATH(n) ((LevelPath *)l08_paths[n])
#define BATALIA_CUBOID(n) (&((LevelCuboid *)batalia_scene_points)[n])

/* A list of the mobys of a group: their numbers, the last one with the top bit set. */
#define GROUP_MOBY_NUMBER 0x7FFF
#define GROUP_GOES_ON (-1) /* an entry of at least this is not the last */

/* gSpecialItems: a tank came through the wall of the ruin that hides two of them, so the wall is gone. */
#define SPECIAL_TANK_WALL_DOWN 46

/* gSkillPoints */
#define SKILL_POINT_FIGHTER 12 /* shoot down a small fighter with the turret */
#define SKILL_POINT_SAND_MOUSE_TANKS 13 /* destroy the tanks with Sand Mice */


/* MobyTargetInfo.morph: 1 lets the Morph-o-Ray change the moby, which sets it to 2 and leaves the rest to the moby. */
#define MORPH_ALLOWED 1
#define MORPH_DONE 2

/* ---- Bolt pickup ---- */

/* Variables of the bolt pickup */
typedef struct BoltPickupVars {
    u8 pad_00[8];
    f32 base_z; /* 0x08 its height without the bobbing */
    f32 spin; /* 0x0C turn per frame */
    f32 velocity[4]; /* 0x10 per frame */
    s32 bolts; /* 0x20 what it is worth */
    Particle *glow; /* 0x24 the animation on it */
    s32 age; /* 0x28 frames */
    s32 falls; /* 0x2C not 0: it was thrown, and has to come down first */
} BoltPickupVars;

/* Moby.state */
enum BoltPickupState {
    BOLT_PICKUP_STARTS = 0,
    BOLT_PICKUP_FALLS = 1,
    BOLT_PICKUP_WAITS = 2,
    BOLT_PICKUP_IDLE = 3, /* cannot be taken */
    BOLT_PICKUP_GOES = 4
};

extern float bolt_pickup_spin_increment_range_start_gp SDATA(bolt_pickup_spin_increment_range_start_gp);
extern float bolt_pickup_spin_increment_range_end_gp SDATA(bolt_pickup_spin_increment_range_end_gp);

/* Tilts a new bolt pickup and gives it its spin, its light and its glow. */
void initialize_bolt_pickup(Moby *moby) {
    float min_spin = bolt_pickup_spin_increment_range_start_gp;
    float max_spin = bolt_pickup_spin_increment_range_end_gp;
    BoltPickupVars *vars;
    moby->rot.x = 0.0f;
    moby->rot.y = DEG(30);
    moby->rot.z = 0.0f;
    vars = (BoltPickupVars *)moby->pvars;
    vars->spin = random_float_between(min_spin, max_spin);
    vars->age = 0;
    vars->base_z = moby->pos.z;
    copy_hero_light(moby);
    vars->glow = (Particle *)spawn_bolt_glow_particle(moby);
}


extern char *batalia_mobys_r __asm__("D_L08_00160058") MACRO_ADDR;
extern int batalia_frame_count MACRO_ADDR;
extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern int gBolts MACRO_ADDR;
extern CollisionHit batalia_coll_hit;
extern int batalia_coll_hit_moby;
extern Vec4 batalia_coll_hit_normal;
extern float bolt_pickup_radius SDATA(D_L08_001614DC);
extern float bolt_pickup_stop_speed SDATA(D_L08_001614E8);
extern float bolt_pickup_bounce_loss SDATA(D_L08_001614EC);
extern int bolt_pickup_bob_frames SDATA(D_L08_001614F0);
extern float bolt_pickup_bob_step SDATA(D_L08_001614F4);

/* A bolt that lies in the air, turns and bobs up and down until the hero touches it. None is placed in the
   level and nothing found makes one, so it may be left over.
   On its way down it bounces off what it hits, but in its first 10 frames not off mobys. The test for the ground is
   made in every second frame, on even or odd ones by its number. */
void bolt_pickup_update(Moby *moby) {
    BoltPickupVars *vars = (BoltPickupVars *)moby->pvars;
    float next[4], reflected[4], behind[4], ahead[4], pos[4], offset[4];
    float speed, angle, value;
    int taken, moves, frames;

    vars->age++;
    if (moby->state != BOLT_PICKUP_STARTS)
        moby->pos.z = vars->base_z;
    switch (moby->state) {
        case BOLT_PICKUP_STARTS:
            initialize_bolt_pickup(moby);
            if (vars->falls != 0)
                moby->state = BOLT_PICKUP_FALLS;
            else
                moby->state = BOLT_PICKUP_WAITS;
            break;
        case BOLT_PICKUP_FALLS:
            qcopy(pos, &moby->pos);
            vars->velocity[2] = vars->velocity[2] - g_frame_time_sq * 9.8f;
            speed = FastVecLength(vars->velocity);
            if (bolt_pickup_radius * 1.8f * frame_scale < speed) {
                vec_scale_to_length(vars->velocity, vars->velocity, bolt_pickup_radius * 1.8f * frame_scale);
                speed = bolt_pickup_radius * 1.8f * frame_scale;
            }
            FastVecAdd(next, pos, vars->velocity);
            vec_scale_to_length(behind, vars->velocity, bolt_pickup_radius);
            FastVecSub(behind, pos, behind);
            vec_scale_to_length(ahead, vars->velocity, speed + bolt_pickup_radius);
            FastVecAdd(ahead, ahead, pos);
            if (batalia_frame_count % 2 == (((char *)moby - batalia_mobys_r) >> 8) % 2 &&
                coll_point_query_stub(behind, ahead, 2, 0, 0) != 0) {
                moves = 1;
                if (batalia_coll_hit_moby == 0 || vars->age >= 10) {
                    if (speed < bolt_pickup_stop_speed) {
                        moves = 0;
                    } else {
                        FastVecSub(offset, pos, &batalia_coll_hit.point);
                        vec_scale_to_length(offset, offset, bolt_pickup_radius);
                        FastVecAdd(pos, &batalia_coll_hit.point, offset);
                    }
                    if (moves != 0) {
                        reflect_vector(reflected, vars->velocity, &batalia_coll_hit_normal);
                        value = FastVecLength(reflected) - bolt_pickup_bounce_loss;
                        vec_scale_to_length(vars->velocity, reflected, value < 0.0f ? 0.0f : value);
                    } else {
                        clear_u64_value(vars->velocity);
                        qcopy(pos, &batalia_coll_hit.point);
                        pos[2] = pos[2] + bolt_pickup_radius;
                        if (batalia_coll_hit.moby == 0) {
                            clear_u64_value(vars->velocity);
                            moby->state = BOLT_PICKUP_WAITS;
                        }
                    }
                } else {
                    qcopy(pos, next);
                }
            } else {
                qcopy(pos, next);
            }
            qcopy(&moby->pos, pos);
            /* fall through */
        case BOLT_PICKUP_WAITS:
            taken = 0;
            moby->rot.z = FastAddRots(moby->rot.z, vars->spin);
            /* On a rail his feet and hips count, else his place and reach. */
            if (g_hero.state.control_mode == HERO_MODE_GRIND) {
                if (vec_distance_xy(g_hero.joint9_world_pos.f, &moby->pos) < 0.5f)
                    taken = 1;
                if (vec_distance_xy(g_hero.joint14_world_pos.f, &moby->pos) < 0.5f)
                    taken = 1;
                if (vec_distance_xy(g_hero.root_joint_pos.f, &moby->pos) < 0.5f)
                    taken = 1;
            } else if (vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < g_hero.reach_distance) {
                if (absolute_float(moby->pos.z - g_hero.motion.pos.f[2]) < g_hero.reach_height)
                    taken = 1;
            }
            if (taken == 0)
                break;
            if (vars->glow != 0)
                vars->glow->timer = 0;
            gBolts = gBolts + vars->bolts;
            ((int *)level_bolts)[g_current_level_index_r] = ((int *)level_bolts)[g_current_level_index_r] + vars->bolts;
            Moby_PlaySound(0, 0, moby);
            show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, init_bolt_hud, update_bolt_hud, draw_bolt_hud, &gBolts,
                             9999999);
            DeleteMoby(moby);
            return;
        case BOLT_PICKUP_IDLE:
            break;
        case BOLT_PICKUP_GOES:
            if (vars->glow != 0)
                vars->glow->timer = 0;
            DeleteMoby(moby);
            return;
    }
    /* The next step of the bobbing. The height without it is put back at the start of the next frame. */
    frames = bolt_pickup_bob_frames;
    angle = (float)(vars->age % frames) / (float)(frames - 1) * DEG(360) - DEG(180);
    value = FastSin(angle);
    vars->base_z = moby->pos.z;
    moby->pos.z = moby->pos.z + bolt_pickup_bob_step * value;
}

/* ---- Bomb of the bomb throwers ---- */

/* Variables of the bomb (MOBY_CLASS_BOMB_248) */
typedef struct ThrownBombVars {
    ColorFade color_fade; /* 0x00 */
    Vec4A velocity; /* 0x10 per frame */
    s32 timer; /* 0x20 frames to the next state */
    s32 bounces; /* 0x24 */
    f32 fade_rate; /* 0x28 only written */
    f32 unk_2C; /* 0x2C 1 at the start; nothing here reads it */
    Moby *owner; /* 0x30 not hit by its own bomb before that has bounced */
} ThrownBombVars;

/* Moby.state */
enum ThrownBombState {
    THROWN_BOMB_FLIES = 1,
    THROWN_BOMB_LIES = 2, /* blinks three times, then explodes */
    THROWN_BOMB_BLAST_BIG = 98,
    THROWN_BOMB_BLAST_SMALL = 99
};

/* Moby.command of a bomb: what its thrower wants */
#define BOMB_BOUNCES 0x1 /* off the ground; else it explodes there */
#define BOMB_BLAST_SMALL 0x2

/* Makes a bomb that flies from a place with a velocity per frame, for at most 5 seconds. */
Moby *spawn_bomb_with_velocity(Moby *owner, void *pos, float *velocity) {
    Moby *moby = CreateMoby(MOBY_CLASS_BOMB_248);
    if (moby != 0) {
        ThrownBombVars *vars = (ThrownBombVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = THROWN_BOMB_FLIES;
        vars->owner = owner;
        vars->timer = scale_ticks(300);
        vars->unk_2C = 1.0f;
        vars->bounces = 0;
        qcopy(&moby->pos, pos);
        qcopy(&vars->velocity, velocity);
        moby->rot.x = random_float_between(-180.0f, 180.0f) * DEG_TO_RAD;
        moby->rot.z = fast_atan2(velocity[0], velocity[1]) + DEG(90);
        moby_build_matrix(moby);
    }
    return moby;
}

/* A HitInfo without its unused end. The function needs this size for its place on the stack. */
typedef struct ShortHitInfo {
    float push[4]; /* 0x00 */
    void *source; /* 0x10 */
    s32 flags; /* 0x14 */
    s32 kind; /* 0x18 with strength and source_class; never set here */
    f32 damage; /* 0x1C */
    s32 has_push; /* 0x20 */
} ShortHitInfo;

/* What the bomb works with: a piece of its way, or a hit, on the same place of the stack. */
typedef union BombWork {
    struct {
        float start[4];
        float end[4];
        ShortHitInfo hit;
    } way;
    ShortHitInfo hit;
} BombWork;

typedef struct FourColors {
    u8 bytes[16];
} FourColors;

extern int coll_sphere_mobys_v(void *, float, int, void *, void *) __asm__("func_L00_001F2BE8");

extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern float batalia_zero_vec[] MACRO_ADDR;
extern Vec4 batalia_coll_hit_point;
extern FourColors l08_bomb_moving_particle_initial_colors;
extern float bomb_downward_acceleration_gp SDATA(bomb_downward_acceleration_gp);

/* Update of a bomb of the bomb throwers. It falls and, with BOMB_BOUNCES, bounces with 0.4 of its speed and in a
   direction that is a little random, until it is slow; then it lies for 2 seconds. A moby that it touches, or 3
   seconds without a bounce, make it explode.
   Either blast hits what is within 1, for 1 damage. */
void batalia_thrown_bomb_update(Moby *moby) {
    BombWork work;
    FourColors colors;
    float drift[4];
    float random[4];
    ThrownBombVars *vars;
    int state;
    int lies;
    float radius;

    vars = (ThrownBombVars *)moby->pvars;
    if (moby->state != 55 /* no bomb gets this state */) {
        if (coll_sphere(0.5f, &moby->pos, COLL_NO_LEVEL | COLL_BOTH_SIDES, moby)) {
            Moby *hit_moby = (Moby *)batalia_coll_hit_moby;
            if (hit_moby != 0 && (hit_moby != vars->owner || vars->bounces != 0)) {
                if (!(moby->command & BOMB_BLAST_SMALL))
                    moby->state = THROWN_BOMB_BLAST_BIG;
                else
                    moby->state = THROWN_BOMB_BLAST_SMALL;
                qcopy(&moby->pos, &batalia_coll_hit.point);
                reflect_vector(&vars->velocity, &vars->velocity, &batalia_coll_hit.normal);
                vec_scale_to_length(&vars->velocity, &vars->velocity, g_frame_time_r + g_frame_time_r);
            }
        }
    }

    state = moby->state;
    lies = THROWN_BOMB_LIES;
    switch (state) {
        case THROWN_BOMB_FLIES: {
            float speed;
            speed = FastVecLength(&vars->velocity);
            moby->rot.x = FastAddRots(moby->rot.x, speed * 0.5f);
            if (vars->bounces == 0) {
                float lo = -1.0f;
                float hi = 1.0f;
                int *color;
                colors = l08_bomb_moving_particle_initial_colors;
                *(VecQuad *)random = 0;
                random[0] = random_float_between(lo, hi);
                random[1] = random_float_between(lo, hi);
                random[2] = random_float_between(lo, hi);
                *(VecQuad *)drift = *(VecQuad *)random;
                vec_scale_to_length(drift, drift, g_frame_time_r);
                color = (int *)colors.bytes + random_integer_below(4);
                spawn_growing_spark_particle(&moby->pos, drift, *color, 20479, scale_ticks(45), 50, 120, 1);
            }
            qcopy(work.way.start, &moby->pos);
            radius = 0.16f;
            work.way.start[2] -= radius;
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            vars->velocity.z -= bomb_downward_acceleration_gp * g_frame_time_sq;
            qcopy(work.way.end, &moby->pos);
            work.way.end[2] -= radius;
            work.way.hit.source = moby;
            work.way.hit.flags = HIT_FROM_BLAST;
            work.way.hit.has_push = state;
            work.way.hit.damage = 1.0f;
            qcopy(work.way.hit.push, &vars->velocity);
            if (coll_line(work.way.start, work.way.end, 0, moby, 0)) {
                CollisionHit *ground = &batalia_coll_hit;
                Moby *other = (Moby *)ground->moby;
                if (other != 0) {
                    if (other != vars->owner || vars->bounces != 0) {
                        if (!(moby->command & BOMB_BLAST_SMALL))
                            moby->state = THROWN_BOMB_BLAST_BIG;
                        else
                            moby->state = THROWN_BOMB_BLAST_SMALL;
                        qcopy(&moby->pos, &batalia_coll_hit.point);
                        {
                            Vec4A *velocity = &vars->velocity;
                            reflect_vector(velocity, velocity, &batalia_coll_hit.normal);
                            vec_scale_to_length(velocity, velocity, g_frame_time_r + g_frame_time_r);
                        }
                    }
                } else if (ground->surface > 0) {
                    if (moby->command & BOMB_BOUNCES) {
                        float max_turn;
                        Moby_PlaySound(1, 0, moby);
                        qcopy(&moby->pos, &ground->point);
                        moby->pos.z += radius;
                        reflect_vector(&vars->velocity, &vars->velocity, &ground->normal);
                        FastVecCross(&colors, &vars->velocity, &ground->normal);
                        max_turn = g_frame_time_r * 1.5f;
                        vec_scale_to_length(&colors, &colors, random_float_between(-max_turn, max_turn));
                        FastVecAdd(&vars->velocity, &vars->velocity, &colors);
                        FastVecScale(&vars->velocity, &vars->velocity, 0.4f);
                        vars->bounces += 1;
                        vars->timer = scale_ticks(180);
                        if (FastVecLength(&vars->velocity) < g_frame_time_r) {
                            int life;
                            moby->state = lies;
                            life = scale_ticks(120);
                            vars->timer = life;
                            vars->fade_rate = 254.0f / (float)life;
                            clear_u64_value(&vars->velocity);
                        }
                    } else {
                        moby->state = THROWN_BOMB_BLAST_BIG;
                        qcopy(&moby->pos, &ground->point);
                        reflect_vector(&vars->velocity, &vars->velocity, &ground->normal);
                        vec_scale_to_length(&vars->velocity, &vars->velocity, g_frame_time_r + g_frame_time_r);
                    }
                }
            } else if (fast_dec_timer(&vars->timer)) {
                if (moby->command & BOMB_BLAST_SMALL) {
                    moby->state = THROWN_BOMB_BLAST_SMALL;
                } else {
                    moby->state = THROWN_BOMB_BLAST_BIG;
                }
            }
            break;
        }
        case THROWN_BOMB_LIES:
            if (fast_dec_timer(&vars->timer)) {
                moby->state = THROWN_BOMB_BLAST_SMALL;
            } else if (vars->timer == scale_ticks(60) || vars->timer == scale_ticks(40) ||
                       vars->timer == scale_ticks(20)) {
                vars->color_fade.color[0] = 250;
                StartColorFade(moby, &vars->color_fade);
            }
            StepColorFade(moby, &vars->color_fade);
            break;
        case THROWN_BOMB_BLAST_BIG:
            Moby_PlaySound(0, 0, moby);
            work.hit.source = moby;
            work.hit.flags = HIT_FROM_BLAST | HIT_HURTS_HERO;
            work.hit.damage = 1.0f;
            clear_u64_value(&work.hit);
            work.hit.has_push = 0;
            coll_sphere_mobys_v(&moby->pos, 1.0f, COLL_BOTH_SIDES, moby, &work.hit);
            spawn_explosion(moby, batalia_zero_vec, 0, 0.0f, 0.0f, 7, 10, 20, 3.0f, 1.7f, 4.0f, 1.0f, -1, 7.0f, 0, 7,
                            -1, 0);
            DeleteMoby(moby);
            return;
        case THROWN_BOMB_BLAST_SMALL: {
            Vec4f *p;
            Moby_PlaySound(0, 0, moby);
            p = &moby->pos;
            work.hit.source = moby;
            work.hit.flags = HIT_FROM_BLAST | HIT_HURTS_HERO;
            work.hit.damage = 1.0f;
            clear_u64_value(&work.hit);
            work.hit.has_push = 0;
            coll_sphere_mobys_v(p, 1.0f, COLL_BOTH_SIDES, moby, &work.hit);
            spawn_small_explosion(moby, p, -1, 0.5f, 13.0f);
            DeleteMoby(moby);
            return;
        }
    }
    add_ground_shadow(moby, 0.2f);
}

/* ---- Bomber tank ---- */

/* Moby.state of its bomb (MOBY_CLASS_BOMB_425) */
#define TANK_BOMB_FLIES 1
#define TANK_BOMB_EXPLODES 99

/* Variables of the bomber tank. The level gives the numbers from `crank` to `area_path`, and `number`. */
typedef struct BomberTankVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    MobyRide ride; /* 0x060 */
    ColorFade color_fade; /* 0x0A0 */
    TargetLock target; /* 0x0B0 */
    Manip turret; /* 0x100 turns joint 0 */
    s32 crank; /* 0x140 the bolt crank that it waits for, -1 none */
    s32 wall_piece; /* 0x144 one of the pieces of the wall that it stands behind, -1 none */
    s32 debris_cuboid; /* 0x148 where the pieces of that wall appear */
    s32 crank_path; /* 0x14C it appears at the start of this path when the crank is turned */
    s32 path; /* 0x150 its way round */
    s32 area_path; /* 0x154 the shape that a target must be in */
    f32 turn_velocity; /* 0x158 */
    s32 engine_voice; /* 0x15C */
    Moby *tracks[2]; /* 0x160 left and right */
    s32 point; /* 0x168 of its path: where it goes */
    f32 target_speed; /* 0x16C per frame */
    f32 turret_yaw; /* 0x170 */
    f32 turret_yaw_velocity; /* 0x174 */
    f32 turret_pitch; /* 0x178 */
    f32 turret_pitch_velocity; /* 0x17C */
    f32 speed; /* 0x180 */
    s32 number; /* 0x184 of the tank, 1 to 4: for the skill point */
} BomberTankVars;

/* Moby.state */
enum BomberTankState {
    TANK_STARTS = 0,
    TANK_FIRES = 3,
    TANK_DRIVES = 6,
    TANK_WAITS_FOR_CRANK = 11,
    TANK_UNUSED_12 = 12, /* nothing sets it */
    TANK_BEHIND_WALL = 14,
    TANK_WRECKED = 99 /* it drives on and smokes, until it has lost 6 more health */
};

/* Its animations */
#define TANK_ANIM_STANDS 0
#define TANK_ANIM_DRIVES 1
#define TANK_ANIM_FIRES 2


extern char special_items_base[] NOT_SDA;
extern unsigned char menu_item_enabled_25[] NOT_SDA;
extern unsigned char gHaveHeliPack[] NOT_SDA;
extern char help_stats_base[] NOT_SDA;
/* The same bytes by the names that retail reaches them with. */
#define SPECIAL_ITEM_FLAG(n) (menu_item_enabled_25[(n) - 37])
#define ITEM_OWNED(item) (gHaveHeliPack[(item) - ITEM_HELI_PACK])
#define HELP_SHOWN(record) (((MoveUsage *)(help_stats_base + 845))[record].count)
extern int l08_paths[];
extern const float bomber_tank_vars_b58_init SDATA(bomber_tank_vars_b58_init);
extern float bomber_tank_vars_b5a_init SDATA(bomber_tank_vars_b5a_init);
extern float batalia_bomber_tank_shot_speed SDATA(batalia_bomber_tank_shot_speed);

extern int truncate_float_to_s32(float);

extern void update_bomber_tank_damage_and_aim(Moby *moby);
extern void advance_bomber_tank_along_path(Moby *moby, int path_number);
extern void remove_bomber_tank_linked_debris(Moby *moby);
extern void scatter_bomber_tank_linked_debris(Moby *moby);
extern void spawn_bomber_tank_joint_particles(Moby *moby, int joint, int count);
extern Moby *spawn_bomber_tank_bomb(Moby *owner, void *pos, float *velocity);

/* Update of a bomber tank. It drives round its path, and fires bombs from two barrels while its target is within
   20; from 22 on it stops that.
   Two of the four are not there at first. One appears when a bolt crank was turned all the way. The other two (the
   ones with wall_piece) break through a wall when the hero comes near; that is remembered, and after it they drive
   about at once. */
void bomber_tank_update(Moby *moby) {
    float old_pos[4];
    float old_rot[4];
    float step[4];
    float muzzle[4];
    BomberTankVars *vars = (BomberTankVars *)moby->pvars;
    Moby *target;

    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    if (vars->info.morph == MORPH_DONE) {
        if (vars->tracks[0] != 0)
            DeleteMoby(vars->tracks[0]);
        if (vars->tracks[1] != 0)
            DeleteMoby(vars->tracks[1]);
        DeleteMoby(moby);
        return;
    }
    update_bomber_tank_damage_and_aim(moby);
    target = vars->target.moby;
    switch (moby->state) {
        case TANK_STARTS:
            if (vars->tracks[0] == 0) {
                Moby *p;
                vars->tracks[0] = (Moby *)CreateMoby(MOBY_CLASS_TANK_TRACK);
                vars->tracks[0]->update_dist = 64;
                vars->tracks[0]->draw_dist = 64;
                vars->tracks[0]->visible = 1;
                vars->tracks[0]->spawn_frame = g_hero.moby->spawn_frame;
                vars->tracks[0]->flags = MOBY_TAKES_HITS;
                p = vars->tracks[0];
                qcopy(&p->pos, &moby->pos);
                p->collision = 0;
                MobyBlendAnimation(vars->tracks[0], 0, 0, 0);
                moby_build_matrix(vars->tracks[0]);
            }
            if (vars->tracks[1] == 0) {
                Moby *p;
                vars->tracks[1] = (Moby *)CreateMoby(MOBY_CLASS_TANK_TRACK);
                vars->tracks[1]->update_dist = 64;
                vars->tracks[1]->draw_dist = 64;
                vars->tracks[1]->visible = 1;
                vars->tracks[1]->spawn_frame = g_hero.moby->spawn_frame;
                vars->tracks[1]->flags = MOBY_MIRRORED | MOBY_TAKES_HITS;
                p = vars->tracks[1];
                qcopy(&p->pos, &moby->pos);
                p->collision = 0;
                MobyBlendAnimation(vars->tracks[1], 0, 0, 0);
                moby_build_matrix(vars->tracks[1]);
            }
            AttachManipulator(moby, 0, &vars->turret);
            moby->flags |= MOBY_IS_TARGET;
            vars->target_speed = g_frame_time_r + g_frame_time_r;
            if (vars->crank > 0) {
                moby->state = TANK_WAITS_FOR_CRANK;
                moby->flags = (moby->flags & ~MOBY_IS_TARGET) | (MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->tracks[0]->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                vars->tracks[1]->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                moby->collision = 0;
                vars->tracks[0]->collision = 0;
                vars->tracks[1]->collision = 0;
                if (moby->next_seq != TANK_ANIM_STANDS)
                    MobyBlendAnimation(moby, TANK_ANIM_STANDS, 0, 0);
            } else if (vars->wall_piece > 0) {
                if (SPECIAL_ITEM_FLAG(SPECIAL_TANK_WALL_DOWN) == 0) {
                    moby->state = TANK_BEHIND_WALL;
                    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    vars->tracks[0]->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    vars->tracks[1]->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    moby->collision = 0;
                    vars->tracks[0]->collision = 0;
                    vars->tracks[1]->collision = 0;
                    if (moby->next_seq != TANK_ANIM_STANDS)
                        MobyBlendAnimation(moby, TANK_ANIM_STANDS, 0, 0);
                } else {
                    remove_bomber_tank_linked_debris(moby);
                    qcopy(&moby->pos, &BATALIA_PATH(vars->path)->points[0]);
                    moby->state = TANK_DRIVES;
                    if (moby->next_seq != TANK_ANIM_DRIVES)
                        MobyBlendAnimation(moby, TANK_ANIM_DRIVES, 0, 0);
                }
            } else {
                qcopy(&moby->pos, &BATALIA_PATH(vars->path)->points[0]);
                moby->state = TANK_DRIVES;
                if (moby->next_seq != TANK_ANIM_DRIVES)
                    MobyBlendAnimation(moby, TANK_ANIM_DRIVES, 0, 0);
            }
            clear_u64_value(&vars->info.velocity);
            vars->info.wrench_sound = 0;
            vars->info.weight = 3;
            vars->info.aim_height = 3.0f;
            vars->info.health = 9.0f;
            vars->info.radius = 12;
            vars->info.morph = MORPH_ALLOWED;
            vars->info.flags |= MOBY_INFO_HARD;
            clear_u64_value(&vars->info.velocity);
            vars->turret_pitch = 0.0f;
            vars->turret_yaw = moby->rot.z;
            vars->info.look_range = truncate_float_to_s32(bomber_tank_vars_b58_init);
            vars->info.look_height = truncate_float_to_s32(bomber_tank_vars_b5a_init * 8.0f /* in eighths */);
            break;
        case TANK_DRIVES:
            advance_bomber_tank_along_path(moby, vars->path);
            if (vars->target.result != LOCK_NONE && vec_distance_xy(&moby->pos, &target->pos) < 20.0f) {
                if (HELP_SHOWN(HELP_RECORD_BUY_DEVASTATOR) == 0 && ITEM_OWNED(ITEM_DEVASTATOR) == 0) {
                    help_request(HELP_BUY_DEVASTATOR, HELP_RECORD_BUY_DEVASTATOR);
                }
                moby->state = TANK_FIRES;
                if (moby->next_seq != TANK_ANIM_FIRES)
                    MobyBlendAnimation(moby, TANK_ANIM_FIRES, 0, scale_ticks(10));
            }
            break;
        case TANK_FIRES:
            advance_bomber_tank_along_path(moby, vars->path);
            if (vars->target.result == LOCK_NONE || vec_distance_xy(&moby->pos, &target->pos) > 22.0f) {
                moby->state = TANK_DRIVES;
                if (moby->next_seq != TANK_ANIM_DRIVES)
                    MobyBlendAnimation(moby, TANK_ANIM_DRIVES, 0, scale_ticks(10));
            }
            if (moby_anim_passes_frame(moby, 4.0f) != 0 || moby_anim_passes_frame(moby, 10.0f) != 0) {
                float speed;
                Moby *shot;
                if (get_moby_anim_frame(moby) == 4.0f) {
                    moby_point_position(moby, 1, muzzle);
                } else {
                    moby_point_position(moby, 2, muzzle);
                }
                speed = batalia_bomber_tank_shot_speed * g_frame_time_r;
                step[0] = FastCos(FastAddRots(vars->turret_yaw, moby->rot.z)) * (FastCos(vars->turret_pitch) * speed);
                step[1] = FastSin(FastAddRots(vars->turret_yaw, moby->rot.z)) * (FastCos(vars->turret_pitch) * speed);
                step[2] = 0.0f;
                step[2] = -FastSin(vars->turret_pitch) * speed;
                shot = spawn_bomber_tank_bomb(moby, muzzle, step);
                if (shot != 0)
                    shot->state = TANK_BOMB_FLIES;
            }
            break;
        case TANK_WAITS_FOR_CRANK:
            /* how far the crank is turned, from 0 to 1 (BoltCrankVars) */
            if (*(float *)((Moby *)batalia_mobys_r + vars->crank)->pvars == 1.0f) {
                qcopy(&moby->pos, &BATALIA_PATH(vars->crank_path)->points[0]);
                qcopy(&vars->tracks[0]->pos, &moby->pos);
                qcopy(&vars->tracks[1]->pos, &moby->pos);
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->tracks[0]->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->tracks[1]->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->collision = moby->pclass->collision;
                vars->tracks[0]->collision = vars->tracks[0]->pclass->collision;
                vars->tracks[1]->collision = vars->tracks[1]->pclass->collision;
                moby->flags |= MOBY_IS_TARGET;
                if (vars->target.result != LOCK_NONE) {
                    moby->state = TANK_DRIVES;
                    if (moby->next_seq != TANK_ANIM_DRIVES)
                        MobyBlendAnimation(moby, TANK_ANIM_DRIVES, 0, scale_ticks(10));
                }
            }
            break;
        case TANK_BEHIND_WALL:
            if (vars->target.result != LOCK_NONE) {
                unsigned char *special_items;
                scatter_bomber_tank_linked_debris(moby);
                special_items = gSpecialItems;
                if (special_items[SPECIAL_TANK_WALL_DOWN] != 0)
                    Moby_PlaySound(6, 0, moby);
                special_items[SPECIAL_TANK_WALL_DOWN] = 1;
                qcopy(&vars->tracks[0]->pos, &moby->pos);
                qcopy(&vars->tracks[1]->pos, &moby->pos);
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->tracks[0]->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->tracks[1]->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->collision = moby->pclass->collision;
                vars->tracks[0]->collision = vars->tracks[0]->pclass->collision;
                vars->tracks[1]->collision = vars->tracks[1]->pclass->collision;
                moby->flags |= MOBY_IS_TARGET;
                if (vars->target.result != LOCK_NONE) {
                    moby->state = TANK_DRIVES;
                    if (moby->next_seq != TANK_ANIM_DRIVES)
                        MobyBlendAnimation(moby, TANK_ANIM_DRIVES, 0, scale_ticks(10));
                }
            }
            break;
        case TANK_UNUSED_12:
            break;
        case TANK_WRECKED: {
            float frame;
            advance_bomber_tank_along_path(moby, vars->path);
            frame = get_moby_anim_frame(moby);
            if ((59.0f <= frame && frame <= 60.0f) || (119.0f <= frame && frame <= 120.0f)) {
                spawn_bomber_tank_joint_particles(moby, 4, 10);
            } else if ((29.0f <= frame && frame <= 30.0f) || (89.0f <= frame && frame <= 90.0f)) {
                spawn_bomber_tank_joint_particles(moby, 5, 10);
            }
            break;
        }
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, step, &moby->rot, old_rot);
}

extern float g_frame_time_r2 __asm__("D_0015EE6C") MACRO_ADDR;
/* Which of the four tanks a Sand Mouse destroyed, by BomberTankVars.number */
extern int bomber_tank_part1_destroyed MACRO_ADDR;
extern int bomber_tank_part2_destroyed MACRO_ADDR;
extern int bomber_tank_part3_destroyed MACRO_ADDR;
extern int bomber_tank_part4_destroyed MACRO_ADDR;


/* KEPT: FindNearestEligibleMoby and SteerAngleWithVelocity with the arguments in another order; it decides the order of
   the code. */
extern int FindNearestEligibleMoby_v(float, Moby *, TargetLock *, int, int, void *, int) __asm__("func_L00_00260FB0");


extern float SteerAngleWithVelocity_v(float *, float, float *, float, float, float) __asm__("func_L00_0025CE58");

/* Hits on a bomber tank, and where its turret aims; bomber_tank_update calls it in every frame.
   The tank takes the hardest of the hits on itself and on its tracks. Its own bombs and the wrench do not count.
   Without health it becomes a wreck with 6 health; when that is gone too it is deleted. The turret goes for a
   target within 100 that stands in area_path: at most 20 degrees down and 45 up, and to the front when there is
   none.
   BUG (assumed): the skill point asks for all tanks, but the first two are enough: 3 and 4 are noted and not
   tested. */
void update_bomber_tank_damage_and_aim(Moby *moby) {
    BomberTankVars *vars = (BomberTankVars *)moby->pvars;
    HitMessage *hit;
    HitMessage *left_hit;
    HitMessage *right_hit;
    float pos[4];
    int result;
    float damage = 0.0f;
    int one;

    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (vars->tracks[0] != 0) {
        left_hit = MobyGetHitMessage(vars->tracks[0], HIT_FROM_MOBY | HIT_ELECTRIC, 0);
    } else {
        left_hit = 0;
    }
    if (vars->tracks[1] != 0) {
        right_hit = MobyGetHitMessage(vars->tracks[1], HIT_FROM_MOBY | HIT_ELECTRIC, 0);
    } else {
        right_hit = 0;
    }
    hit = get_strongest_hit(hit, left_hit, right_hit, 0);
    if (hit != 0 && hit->source != 0) {
        short weapon = ((Moby *)hit->source)->oclass;
        if (weapon == MOBY_CLASS_BOMB_425 || weapon == MOBY_CLASS_WRENCH)
            hit = 0;
    }
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    one = 1;
    if (result != one /* HIT_RESULT_NONE */ && moby->state != TANK_STARTS) {
        vars->info.health -= damage;
        if (damage != 0.0f)
            Moby_PlaySound(4, 0, moby);
        if (vars->info.health > 0.0f) {
            if (damage < 4.0f) {
                vars->color_fade.color[0] = 120;
                if ((unsigned short)(((Moby *)hit->source)->oclass - MOBY_CLASS_PYROCITOR) <
                    2 /* it or the Tesla Claw */) {
                    vars->info.hurt_timer = scale_ticks(60);
                } else {
                    vars->info.hurt_timer = scale_ticks(30);
                }
            } else if (damage < 6.0f) {
                vars->color_fade.color[0] = 200;
                vars->info.hurt_timer = scale_ticks(30);
            } else {
                vars->color_fade.color[0] = 230;
                vars->info.hurt_timer = scale_ticks(30);
            }
            if (moby->state == TANK_UNUSED_12 && moby->next_seq != TANK_ANIM_DRIVES) {
                MobyBlendAnimation(moby, TANK_ANIM_DRIVES, 0, 0);
            }
        } else {
            int wrecked = TANK_WRECKED;
            if (moby->state != wrecked) {
                qcopy(pos, &moby->pos);
                pos[2] += 3.0f;
                vars->color_fade.color[0] = 250;
                clear_u64_value(&vars->turret.scale);
                spawn_explosion(moby, &vars->info.velocity, pos, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, one, -1, 0);
                SpawnBreakFragment(moby, 1728, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1729, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1730, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1731, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1732, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                if (moby->next_seq != one)
                    MobyBlendAnimation(moby, TANK_ANIM_DRIVES, 0, 3);
                moby->state = wrecked;
                vars->info.health = 6.0f;
                vars->info.flags &= ~MOBY_INFO_HARD;
            } else {
                if (g_current_level_index_r == LEVEL_BATALIA) {
                    int number = vars->number;
                    if (number != 0 && hit != 0 && hit->source != 0 &&
                        ((Moby *)hit->source)->oclass == MOBY_CLASS_SANDMOUSE_SHOT) {
                        if (number == one)
                            bomber_tank_part1_destroyed = one;
                        if (number == 2)
                            bomber_tank_part2_destroyed = one;
                        if (number == 3)
                            bomber_tank_part3_destroyed = one;
                        if (number == 4)
                            bomber_tank_part4_destroyed = one;
                        if (bomber_tank_part1_destroyed != 0 && bomber_tank_part2_destroyed != 0) {
                            unsigned char *skill_points = gSkillPoints;
                            if (skill_points[SKILL_POINT_SAND_MOUSE_TANKS] == 0) {
                                skill_points[SKILL_POINT_SAND_MOUSE_TANKS] = one;
                                allocate_voice_for_bank_entry(1, 0, 0);
                                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                            }
                        }
                    }
                }
                qcopy(pos, &moby->pos);
                pos[2] += 1.0f;
                SetDeathBits(moby, 0, -1);
                Moby_PlaySound(2, 0, moby);
                spawn_explosion(moby, &vars->info.velocity, pos, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, 1, -1, 0);
                SpawnBreakFragment(moby, 1790, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1790, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1791, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1791, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(moby, 1791, (float *)&moby->pos, (float *)&moby->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                if (vars->tracks[0] != 0)
                    DeleteMoby(vars->tracks[0]);
                if (vars->tracks[1] != 0)
                    DeleteMoby(vars->tracks[1]);
                DeleteMoby(moby);
                return;
            }
        }
        StartColorFade(moby, &vars->color_fade);
    }

    moby->hit_slot = MOBY_NO_HIT;
    if (vars->tracks[0] != 0)
        vars->tracks[0]->hit_slot = MOBY_NO_HIT;
    if (vars->tracks[1] != 0)
        vars->tracks[1]->hit_slot = MOBY_NO_HIT;

    FindNearestEligibleMoby_v(100.0f, moby, &vars->target, 0, 0, BATALIA_PATH(vars->area_path)->points,
                              BATALIA_PATH(vars->area_path)->count);
    if (vars->target.moby == 0)
        vars->target.moby = g_hero.moby;
    if (vars->target.result != LOCK_NONE) {
        float yaw, distance, pitch;
        FastVecSub(pos, &vars->target.pos, (float *)&moby->pos);
        pos[2] -= 3.0f;
        yaw = fast_atan2(pos[0], pos[1]);
        distance = vector_length_xy(pos);
        pitch = -fast_atan2(distance, pos[2]);
        if (DEG(20) < pitch) {
            pitch = DEG(20);
        } else if (pitch < -DEG(45)) {
            pitch = -DEG(45);
        }
        yaw = FastSubRots(yaw, moby->rot.z);
        SteerAngleWithVelocity_v(&vars->turret_yaw, yaw, &vars->turret_yaw_velocity, g_frame_time_sq * DEG(720),
                                 g_frame_time_sq * DEG(720), g_frame_time_r2 * DEG(540));
        SteerAngleWithVelocity_v(&vars->turret_pitch, pitch, &vars->turret_pitch_velocity, g_frame_time_sq * DEG(720),
                                 g_frame_time_sq * DEG(720), g_frame_time_r2 * DEG(540));
    } else {
        SteerAngleWithVelocity_v(&vars->turret_yaw, 0.0f, &vars->turret_yaw_velocity, g_frame_time_sq * DEG(720),
                                 g_frame_time_sq * DEG(720), g_frame_time_r2 * DEG(540));
        SteerAngleWithVelocity_v(&vars->turret_pitch, 0.0f, &vars->turret_pitch_velocity, g_frame_time_sq * DEG(720),
                                 g_frame_time_sq * DEG(720), g_frame_time_r2 * DEG(540));
    }
    build_axis_rotation_quaternion(pos, 1, vars->turret_pitch);
    build_axis_rotation_quaternion(&vars->turret.quat, 2, vars->turret_yaw);
    multiply_quaternions(&vars->turret.quat, pos, &vars->turret.quat);
    {
        short timer = vars->color_fade.timer;
        short goes_back = vars->color_fade.goes_back;
        StepColorFade(moby, &vars->color_fade);
        if (vars->tracks[0] != 0) {
            vars->color_fade.timer = timer;
            vars->color_fade.goes_back = goes_back;
            StepColorFade(vars->tracks[0], &vars->color_fade);
        }
        if (vars->tracks[1] != 0) {
            vars->color_fade.timer = timer;
            vars->color_fade.goes_back = goes_back;
            StepColorFade(vars->tracks[1], &vars->color_fade);
        }
    }
}
extern f32 g_frame_time MACRO_ADDR;
extern f32 g_frame_time_sq MACRO_ADDR;
extern char voice_pool[];
extern float batalia_bomber_tank_anim_ref_speed SDATA(batalia_bomber_tank_anim_ref_speed);

/* Drives a bomber tank towards the next point of its path, on the ground, with its tracks turning as fast as it
   goes. The engine gets louder while it moves (assumed: volume goes into the pitch bend, so it may also be the
   tone) and softer until it stops.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002b8228.c, FUN_L08_002d55c8. */
void advance_bomber_tank_along_path(Moby *moby, int path_number) {
    BomberTankVars *vars = (BomberTankVars *)moby->pvars;
    LevelPath *path = BATALIA_PATH(path_number);
    float point[4];
    float step[3];
    float anim_speed;
    float yaw;
    float speed;
    float *heading;

    qcopy(point, &path->points[vars->point]);
    heading = &moby->rot.z;
    yaw = fast_atan2(point[0] - moby->pos.x, point[1] - moby->pos.y);
    SteerAngleWithVelocity(heading, &vars->turn_velocity, yaw, g_frame_time_sq * DEG(270), g_frame_time_sq * DEG(270),
                           g_frame_time * DEG(180));
    ApproachValue(&vars->speed, vars->target_speed, g_frame_time_sq + g_frame_time_sq);
    step[0] = FastCos(moby->rot.z) * vars->speed;
    step[1] = FastSin(moby->rot.z) * vars->speed;
    step[2] = 0.0f;
    FastVecAdd(&moby->pos, &moby->pos, step);
    moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
    if (vec_distance_xy(&moby->pos, point) < 0.5f) {
        vars->point = (vars->point + 1) % path->count;
    }
    anim_speed = vars->speed / (batalia_bomber_tank_anim_ref_speed * g_frame_time);
    if (anim_speed > 2.0f) {
        anim_speed = 2.0f;
    } else if (anim_speed < 0.0f) {
        anim_speed = 0.0f;
    }
    if (vars->tracks[0] != 0) {
        Moby *track;

        vars->tracks[0]->anim_speed = anim_speed;
        track = vars->tracks[0];
        qcopy(&track->rot, &moby->rot);
        qcopy(&track->pos, &moby->pos);
    }
    if (vars->tracks[1] != 0) {
        Moby *track;

        vars->tracks[1]->anim_speed = anim_speed;
        track = vars->tracks[1];
        qcopy(&track->rot, &moby->rot);
        qcopy(&track->pos, &moby->pos);
    }
    speed = FastVecLength(&vars->info.velocity);
    if (g_frame_time * 0.1f < speed) {
        if (voice_is_playing(moby, vars->engine_voice) == 0) {
            vars->engine_voice = Moby_PlaySound(1, VOICE_LOOPS, moby);
            Sound_SetPitchBend(vars->engine_voice, 1);
        } else if (VOICE_ROW(vars->engine_voice)->volume < VOICE_MAX_VOLUME) {
            Sound_SetPitchBend(vars->engine_voice,
                               VOICE_ROW(vars->engine_voice)->volume + VOICE_MAX_VOLUME / scale_ticks(60));
        }
    } else if (voice_is_playing(moby, vars->engine_voice) != 0) {
        if (VOICE_ROW(vars->engine_voice)->volume < 256) {
            Sound_StopSlot(vars->engine_voice);
            vars->engine_voice = -1;
        } else {
            Sound_SetPitchBend(vars->engine_voice,
                               VOICE_ROW(vars->engine_voice)->volume - VOICE_MAX_VOLUME / scale_ticks(60));
        }
    }
}

extern int tank_smoke_color_start SDATA(D_L08_00161964);
extern int tank_smoke_color_end SDATA(D_L08_00161968);
extern float tank_smoke_speed SDATA(D_L08_0016196C);
extern float tank_smoke_end_rise_speed SDATA(D_L08_00161970);
extern float tank_smoke_end_side_speed SDATA(D_L08_00161978);
extern int tank_smoke_in_ticks SDATA(D_L08_0016197C);
extern int tank_smoke_mid_ticks SDATA(D_L08_00161980);
extern int tank_smoke_out_ticks SDATA(D_L08_00161984);
extern float tank_smoke_size_start SDATA(D_L08_00161988);
extern float tank_smoke_size_end SDATA(D_L08_0016198C);

/* Smoke from a joint of a wrecked tank, in the direction of its up axis (assumed): a third of the puffs are slow
   and stay near, the others are thrown out. They move on with the tank at first. */
void spawn_bomber_tank_joint_particles(Moby *moby, int joint, int count) {
    BomberTankVars *vars = (BomberTankVars *)moby->pvars;
    float axes[4][4];
    float joint_pos[4];
    float velocity_start[4];
    float velocity_end[4];
    float burst[4];
    float pos[4];
    int i;
    int in_ticks, mid_ticks, out_ticks;
    float angle, side;

    moby_point_position(moby, joint, joint_pos);
    get_moby_joint_matrix_in_level(moby, joint, axes[0]);
    for (i = 0; i < count; i++) {
        float *pos_p = pos;

        angle = random_angle_radians();
        qcopy(pos_p, joint_pos);
        pos[0] += random_float_between(-0.05f, 0.05f);
        pos[1] += random_float_between(-0.05f, 0.05f);
        pos[2] += random_float_between(-0.05f, 0.05f);
        qcopy(velocity_start, &vars->info.velocity);
        qcopy(velocity_end, &vars->info.velocity);
        if (count / 3 < i) {
            vec_scale_to_length(burst, axes[2],
                                random_float_between(tank_smoke_speed, tank_smoke_speed * 1.2f) * g_frame_time_r2);
            FastVecAdd(velocity_start, velocity_start, burst);
            FastVecScale(velocity_end, velocity_end, 0.5f);
            side = FastCos(angle);
            side = side * (random_float_between(0.0f, tank_smoke_end_side_speed) * g_frame_time_r2);
            velocity_end[0] = velocity_end[0] + side;
            side = FastSin(angle);
            side = side * (random_float_between(0.0f, tank_smoke_end_side_speed) * g_frame_time_r2);
            velocity_end[1] = velocity_end[1] + side;
            velocity_end[2] = tank_smoke_end_rise_speed * g_frame_time_r2;
        } else {
            vec_scale_to_length(burst, axes[2], random_float_between(0.0f, tank_smoke_speed) * g_frame_time_r2);
            FastVecAdd(velocity_start, velocity_start, burst);
            FastVecScale(velocity_end, velocity_end, 0.5f);
            side = FastCos(angle);
            side = side * (random_float_between(0.0f, tank_smoke_end_side_speed * 0.25f) * g_frame_time_r2);
            velocity_end[0] = velocity_end[0] + side;
            side = FastSin(angle);
            side = side * (random_float_between(0.0f, tank_smoke_end_side_speed * 0.25f) * g_frame_time_r2);
            velocity_end[1] = velocity_end[1] + side;
            velocity_end[2] = tank_smoke_end_rise_speed * g_frame_time_r2;
        }
        velocity_start[3] = tank_smoke_size_start;
        velocity_end[3] = tank_smoke_size_end;
        in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
            random_float_between((float)tank_smoke_in_ticks, (float)tank_smoke_in_ticks * 1.2f)));
        mid_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
            random_float_between((float)tank_smoke_mid_ticks, (float)tank_smoke_mid_ticks * 1.2f)));
        out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
            random_float_between((float)tank_smoke_out_ticks, (float)tank_smoke_out_ticks * 1.5f)));
        PartType02Spawn(joint_pos, velocity_start, velocity_end, tank_smoke_color_start, tank_smoke_color_end, in_ticks,
                        mid_ticks, out_ticks, -1);
    }
}
extern char *batalia_mobys MACRO_ADDR;
extern short *batalia_moby_groups[];
extern int available_moby_slot_count MACRO_ADDR;
extern char *batalia_scene_points MACRO_ADDR;
extern CameraSystem batalia_player_camera_r __asm__("D_L08_00167500");

/* The pieces of the wall that two tanks stand behind: 11 classes, all with flying_piece_update */
#define FIRST_WALL_PIECE_CLASS 588
#define WALL_PIECE_CLASSES 11
#define WALL_CLEARER_CLASS MOBY_CLASS_CRANK_LIFT_DOOR /* lift_door_update */
/* Small pieces of rubble (assumed) */
#define RUBBLE_CLASS_A 784
#define RUBBLE_CLASS_B 785

#define SET_VECTOR(v, a, b, c) \
    *(VecQuad *)(v) = 0;       \
    (v)[0] = (a);              \
    (v)[1] = (b);              \
    (v)[2] = (c)

/* Lets the wall in front of a tank fly apart: up to 40 pieces of rubble, while there is room for mobys, and every
   piece of the wall that the level placed. All go one way, along x and up to 15 degrees to a side. A piece that
   flies at the camera lives shorter.
   KEPT: SET_VECTOR into a second array, and the count of the switch taken twice; other forms give other code. */
void scatter_bomber_tank_linked_debris(Moby *moby) {
    float velocity[4];
    float pivot[4];
    float center[4];
    BomberTankVars *vars = (BomberTankVars *)moby->pvars;
    short *entry = batalia_moby_groups[((Moby *)batalia_mobys + vars->wall_piece)->group];
    Moby *other;
    unsigned short index;
    int i;

    if (entry == 0)
        return;
    index = *entry & GROUP_MOBY_NUMBER;
    other = ((Moby *)batalia_mobys + index);
    for (i = 0; i < 40 && available_moby_slot_count >= 50; i++) {
        Moby *rubble;
        if (random_integer_below(255) & 1)
            rubble = CreateMoby(RUBBLE_CLASS_A);
        else
            rubble = CreateMoby(RUBBLE_CLASS_B);
        if (rubble != 0) {
            float yaw;
            rubble->draw_dist = 64;
            rubble->update_dist = 255;
            rubble->visible = 1;
            rubble->rot.x = random_angle_radians();
            rubble->rot.y = random_angle_radians();
            rubble->rot.z = random_angle_radians();
            velocity[0] = random_float_between(-1.0f, 1.0f);
            velocity[1] = random_float_between(-1.0f, 1.0f);
            velocity[2] = random_float_between(-1.0f, 1.0f);
            velocity[3] = 1.0f;
            transform_vector(velocity, velocity, BATALIA_CUBOID(vars->debris_cuboid));
            qcopy(&rubble->pos, velocity);
            yaw = random_float_between(-DEG(15), DEG(15));
            clear_u64_value(pivot);
            center[0] = FastCos(yaw) * (g_frame_time * 15.0f);
            center[1] = FastSin(yaw) * (g_frame_time * 15.0f);
            center[2] = 0.0f;
            center[2] = random_float_between(g_frame_time * 8.0f, g_frame_time * 12.0f);
            launch_flying_piece(rubble, moby, center, pivot, truncate_float_to_s32(random_float_between(60.0f, 90.0f)));
        }
    }
    /* Ends with the last entry of the group. */
    while (1) {
        if (other->state < MOBY_GONE - 1 /* it is there */ && other != moby) {
            unsigned short oclass = other->oclass;
            if ((unsigned short)(oclass - FIRST_WALL_PIECE_CLASS) < WALL_PIECE_CLASSES) {
                float yaw;
                yaw = random_float_between(-DEG(15), DEG(15));
                velocity[0] = FastCos(yaw) * (g_frame_time * 15.0f);
                velocity[1] = FastSin(yaw) * (g_frame_time * 15.0f);
                velocity[2] = 0.0f;
                velocity[2] = random_float_between(g_frame_time * 8.0f, g_frame_time * 12.0f);
                switch ((short)(other->oclass - FIRST_WALL_PIECE_CLASS)) {
                    case 0:
                        SET_VECTOR(center, 1.629f, -1.341f, 11.48f);
                        qcopy(pivot, center);
                        break;
                    case 1:
                        SET_VECTOR(center, 1.299f, -5.558f, 11.48f);
                        qcopy(pivot, center);
                        break;
                    case 2:
                        SET_VECTOR(center, 0.629f, -2.527f, 3.409f);
                        qcopy(pivot, center);
                        break;
                    case 3:
                        SET_VECTOR(center, 0.019f, -6.19f, 3.409f);
                        qcopy(pivot, center);
                        break;
                    case 4:
                        SET_VECTOR(center, 3.196f, -2.105f, 7.784f);
                        qcopy(pivot, center);
                        break;
                    case 5:
                        SET_VECTOR(center, 2.11f, -3.013f, 2.625f);
                        qcopy(pivot, center);
                        break;
                    case 6:
                        SET_VECTOR(center, 4.33f, -6.449f, 7.397f);
                        qcopy(pivot, center);
                        break;
                    case 7:
                        SET_VECTOR(center, 3.286f, -6.925f, 2.96f);
                        qcopy(pivot, center);
                        break;
                    case 8:
                        SET_VECTOR(center, 1.539f, -1.071f, 13.144f);
                        qcopy(pivot, center);
                        break;
                    case 9:
                        SET_VECTOR(center, 1.596f, -2.512f, 8.359f);
                        qcopy(pivot, center);
                        break;
                    case 10:
                        SET_VECTOR(center, 0.885f, -5.824f, 8.224f);
                        qcopy(pivot, center);
                        break;
                }
                if (FastDiffRots(fast_atan2(velocity[0], velocity[1]),
                                 fast_atan2(batalia_player_camera_r.pos.f[0] - moby->pos.x,
                                            batalia_player_camera_r.pos.f[1] - moby->pos.y)) < DEG(15)) {
                    launch_flying_piece(other, moby, velocity, pivot,
                                        truncate_float_to_s32(random_float_between(10.0f, 20.0f)));
                } else {
                    launch_flying_piece(other, moby, velocity, pivot,
                                        truncate_float_to_s32(random_float_between(30.0f, 45.0f)));
                }
            } else if ((short)oclass == WALL_CLEARER_CLASS) {
                clear_u64_value(velocity);
                spawn_explosion(other, velocity, &other->pos, 0.0f, 0.0f, 50, 60, 60, 12.0f, 8.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, 1, -1, 0);
                DeleteMoby(other);
            }
        }
        if (*entry++ < GROUP_GOES_ON)
            break;
        index = *entry & GROUP_MOBY_NUMBER;
        other = ((Moby *)batalia_mobys + index);
    }
}

/* Takes the wall away without a show, when it was broken on an earlier visit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002b8228.c, FUN_L08_002d6450. */
void remove_bomber_tank_linked_debris(Moby *moby) {
    short *entry = batalia_moby_groups[(((Moby *)batalia_mobys) + ((BomberTankVars *)moby->pvars)->wall_piece)->group];
    Moby *other;
    u16 index;

    if (entry != 0) {
        index = *entry & GROUP_MOBY_NUMBER;
        other = (Moby *)batalia_mobys + index;
        /* Ends with the last entry of the group. */
        while (1) {
            if (other->state < MOBY_GONE - 1 /* it is there */ && other != moby) {
                u16 oclass = other->oclass;
                if ((u32)(oclass - FIRST_WALL_PIECE_CLASS) < WALL_PIECE_CLASSES) {
                    DeleteMoby(other);
                } else if ((s16)oclass == WALL_CLEARER_CLASS) {
                    DeleteMoby(other);
                }
            }
            if (*entry++ < GROUP_GOES_ON)
                break;
            index = *entry & GROUP_MOBY_NUMBER;
            other = (Moby *)batalia_mobys + index;
        }
    }
}
/* The end of a function that is gone. */
LINKER_REMNANT("asm/overlays", func_L08_002DB438);
extern Hero g_hero_r2 __asm__("D_0013F450");
extern short water_is_set_up SDATA(D_L08_00161A00);
/* A TexturedGrid (trespasser_pad_and_background_ships.c). It starts with its place, and WATER_Z is how high it is. */
extern float water_entry_plane_data[4];
#define WATER_Z water_entry_plane_data[2]
#define WATER_IS_SET_UP (*(int *)&water_is_set_up)

/* The water of the level, one flat grid at height 15. Draws it, and makes a splash when the hero falls
   through it: a burst, 16 drops and 16 rings.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002b8228.c, FUN_L08_002da0f0. */
void water_surface_update(Moby *moby) {
    Vec4 pos;
    Vec4 velocity;
    Moby *burst;
    int i;
    int life;
    float size, turn_speed;

    if (WATER_IS_SET_UP == 0) {
        WATER_IS_SET_UP = 1;
        prepare_scaled_table_with_byte_128(water_entry_plane_data, 0.6666667f);
    }
    AddDrawCallback(register_audio_stream_callback, moby);
    if (g_current_level_index_r != LEVEL_BATALIA)
        return;
    /* Only in the frame in which he goes through the surface. */
    if (!(g_hero_r2.motion.pos.f[2] < WATER_Z))
        return;
    if (!(WATER_Z <= g_hero_r2.motion.pos.f[2] - g_hero_r2.motion.displacement.f[2]))
        return;
    if (voice_is_playing(g_hero_r2.moby, g_hero_r2.health.fall_voice_slot)) {
        Sound_StopSlot(g_hero_r2.health.fall_voice_slot);
        g_hero_r2.health.fall_voice_slot = -1;
    }
    qcopy(&pos, &g_hero_r2.motion.pos);
    pos.f[2] = WATER_Z;
    burst = spawn_burst_moby(&pos, 3.0f);
    if (burst)
        burst->alpha = 112;
    for (i = 0; i < 16; i++) {
        float angle = random_angle_radians();
        float speed = random_float_between(g_frame_time_r2 * 0.0f, g_frame_time_r2 * 3.0f);
        velocity.f[0] = FastCos(angle) * speed;
        velocity.f[1] = FastSin(angle) * speed;
        velocity.f[2] = random_float_between(g_frame_time_r2 * 3.0f, g_frame_time_r2 * 6.5f);
        life = random_int_between(90, 120);
        spawn_drop_particle(&pos, &velocity, random_integer_below(2), life);
    }
    for (i = 0; i < 16; i++) {
        Particle *ring;
        random_vector(velocity.f, 1.0f, 1.0f);
        FastVecAdd(&velocity, &velocity, &pos);
        velocity.f[2] = WATER_Z + 0.05f;
        size = random_float_between(0.7f, 1.0f);
        turn_speed = i == 0 ? 2.0f : -2.0f;
        ring = (Particle *)spawn_splash_particle(&velocity, batalia_zero_vec, &WATER_Z, size, turn_speed);
        if (ring)
            ring->timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(30.0f, 60.0f)));
    }
}

extern float line_puff_initial_z_velocity_range_end_gp SDATA(line_puff_initial_z_velocity_range_end_gp);
extern float line_puff_position_jitter_range_end_gp SDATA(line_puff_position_jitter_range_end_gp);
extern u16 line_puff_duration_frames_gp;

/* A line of `count` puffs of smoke from one place to another, size0 at one end and size1 at the other, and a spark
   at each end. Nothing found calls it. BUG: the puffs live line_puff_duration_frames_gp, which is 0 (data).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002b8228.c, FUN_L08_002da3f0. */
void spawn_particle_line_effect(Moby *moby, void *from, void *to, int count, f32 size0, f32 size1) {
    Vec4 step;
    Vec4 pos;
    Vec4 vel;
    f32 grow;
    f32 size;
    Particle *puff;
    u8 *data;
    int alpha, grey;
    int i;

    FastVecSub(&step, to, from);
    FastVecScale(&step, &step, 1.0f / (f32)count);
    grow = (size1 - size0) / (f32)count;
    vel.q = 0;
    vel.f[3] = 1.0f;
    vel.f[2] = 0.01f;
    for (i = 0; i < count; i++) {
        FastVecScale(&pos, &step, IntToFloat(i));
        FastVecAdd(&pos, from, &pos);
        vel.f[0] = randf_sym(0.0f, 0.005f);
        vel.f[1] = randf_sym(0.0f, 0.005f);
        vel.f[2] = random_float_between(line_puff_initial_z_velocity_range_end_gp * 0.1f,
                                        line_puff_initial_z_velocity_range_end_gp);
        alpha = random_int_between(48, 112);
        grey = random_int_between(48, 127);
        grey |= (grey << 16) | (grey << 8);
        size = random_float_between(1.0f, 1.02f);
        puff = (Particle *)spawn_drifting_glow_particle(&pos, line_puff_position_jitter_range_end_gp, 1.0f, size,
                                                        random_int_between(-2, 2), &vel, grow + size0 * PART_SIZE_ONE,
                                                        (alpha << 24) | grey);
        if (puff) {
            data = puff->data;
            if (random_integer_below(2)) {
                puff->blend = PART_BLENDS;
                grey = random_int_between(96, 224);
                grey |= (grey << 16) | (grey << 8);
                puff->color = (alpha << 24) | grey;
            }
            puff->timer = line_puff_duration_frames_gp;
            *(s32 *)(data + 4) = 2;
            data[10] = alpha;
            data[11] = line_puff_duration_frames_gp;
        }
    }
    vel.f[0] = FastCos(random_angle_radians()) * 0.05f;
    vel.f[1] = FastSin(random_angle_radians()) * 0.05f;
    vel.f[2] = 0.0f;
    vel.f[2] = random_float_between(0.01f, 0.03f);
    spawn_spark_particle(from, &vel, 0x4F007FFF, 0x1FFFFFFF, random_int_between(scale_ticks(10), scale_ticks(20)), 1,
                         10000.0f);
    vel.f[0] = FastCos(random_angle_radians()) * 0.05f;
    vel.f[1] = FastSin(random_angle_radians()) * 0.05f;
    vel.f[2] = 0.0f;
    vel.f[2] = random_float_between(0.01f, 0.03f);
    spawn_spark_particle(to, &vel, 0x4F007FFF, 0x1FFFFFFF, random_int_between(scale_ticks(10), scale_ticks(20)), 1,
                         20000.0f);
}

/* ---- Bomb thrower ---- */

/* Variables of the bomb thrower (MOBY_CLASS_BLARG_BOMBTHROWER) */
typedef struct BombThrowerVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade color_fade; /* 0x060 */
    Knockback knockback; /* 0x070 */
    MobyWalk walk; /* 0x0D0 */
    Moby *bush; /* 0x120 it hides there, or goes there */
    Moby *bomb; /* 0x124 its last one; only written */
    s32 timer; /* 0x128 before it throws */
    f32 turn_velocity; /* 0x12C */
    s16 fade_timer; /* 0x130 */
    s16 fade_alpha; /* 0x132 Moby.alpha when the fade starts */
    s32 walk_timer; /* 0x134 after 4 seconds on the way it takes another bush */
    u8 pad_138[40];
    Manip head; /* 0x160 for the cheat with big heads (assumed) */
} BombThrowerVars;

/* Moby.state */
enum BombThrowerState {
    THROWER_STARTS = 0,
    THROWER_RUNS = 1, /* to a bush */
    THROWER_HIDES = 3,
    THROWER_COMES_OUT = 4,
    THROWER_THROWS = 5,
    THROWER_GOES_IN = 6,
    THROWER_IS_HIT = 90,
    THROWER_91 = 91, /* nothing here sets 91 to 93 */
    THROWER_92 = 92,
    THROWER_93 = 93,
    THROWER_DIES = 99,
    THROWER_FADES = 100 /* never seen: when it gets this state it is deleted in the same frame */
};

/* Its animations */
enum BombThrowerAnim {
    THROWER_ANIM_HIDES = 1,
    THROWER_ANIM_COMES_OUT = 2,
    THROWER_ANIM_THROWS = 3,
    THROWER_ANIM_RUNS = 4,
    THROWER_ANIM_GOES_IN = 5,
    THROWER_ANIM_HIT = 6,
    THROWER_ANIM_7 = 7,
    THROWER_ANIM_DIES = 9
};

/* Moby.command of a bush (MOBY_CLASS_BOMBTHROWER_GRASS_492) */
#define BUSH_FREE 0
#define BUSH_TAKEN 1

#define THROWER_KNOCK_FLAGS 9 /* bits 1 and 8 of Knockback.flags have no name yet */

/* The bush that a bomb thrower goes to next, from the free ones in its group. Of those towards the hero (less than 90
   degrees off the way to them) it is the one farthest to a side. Of the others it is the one nearest to 16 away: the
   nearest that is farther, or the farthest that is nearer. The later of the two kinds in the group counts. Returns 0
   when none is free.
   KEPT: `hero`, read again for each bush. */
Moby *select_blarg_bombthrower_waypoint(Moby *moby) {
    short *entry = batalia_moby_groups[moby->group];
    Moby *best;
    Moby *bush;
    float best_distance, best_angle;
    int index;
    Hero *hero;
    if (entry == 0)
        return 0;
    best = 0;
    index = *(unsigned short *)entry & GROUP_MOBY_NUMBER;
    bush = (Moby *)(batalia_mobys + (index << 8));
    best_angle = 0.0f;
    best_distance = best_angle;
    /* Ends with the last entry of the group. */
    for (;;) {
        if (bush->oclass != MOBY_CLASS_BLARG_BOMBTHROWER && bush->command == BUSH_FREE) {
            float angle, distance, bush_yaw;
            bush_yaw = fast_atan2(bush->pos.x - moby->pos.x, bush->pos.y - moby->pos.y);
            hero = &g_hero;
            angle = FastDiffRots(bush_yaw,
                                 fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y));
            distance = fast_vec_dist(&moby->pos, &bush->pos);
            if (angle < DEG(90)) {
                if (best_angle < angle) {
                    best = bush;
                    best_distance = distance;
                    best_angle = angle;
                }
            } else if ((distance >= 16.0f && (distance < best_distance || best_distance < 16.0f)) ||
                       (distance < 16.0f && best_distance < distance)) {
                best = bush;
                best_distance = distance;
                best_angle = angle;
            }
        }
        if (*entry < GROUP_GOES_ON)
            return best;
        entry++;
        index = *(unsigned short *)entry & GROUP_MOBY_NUMBER;
        bush = (Moby *)(batalia_mobys + (index << 8));
    }
}
/* KEPT: these three with the arguments in another order; it decides the order of the code. */
extern void apply_big_head_cheat_v(Moby *, int, float, Manip *) __asm__("func_L00_00264B40");

extern int FindNearestTargetMoby_v(Moby *, float, TargetLock *) __asm__("func_L00_00260D30");


extern void MobySpringTurn_v(float, Moby *, float *, float, float, float) __asm__("func_L00_002592B0");

extern float batalia_camera_pos[];
extern CameraSystem batalia_player_camera_c __asm__("D_L08_00167500");
extern int batalia_bombthrower_scale SDATA(batalia_bombthrower_scale);
extern int l08_bombthrower_fade_interpolation_divisor_gp SDATA(l08_bombthrower_fade_interpolation_divisor_gp);
extern float l08_bombthrower_death_horizontal_knockback_speed_gp
    SDATA(l08_bombthrower_death_horizontal_knockback_speed_gp);
extern float l08_bombthrower_death_vertical_knockback_speed_gp SDATA(l08_bombthrower_death_vertical_knockback_speed_gp);
extern float batalia_bombthrower_walk_speed_max SDATA(batalia_bombthrower_walk_speed_max);
extern float l08_bombthrower_throw_timing_speed_gp SDATA(l08_bombthrower_throw_timing_speed_gp);
extern float l08_bombthrower_aim_shortening_rate_gp SDATA(l08_bombthrower_aim_shortening_rate_gp);

/* Update of a bomb thrower. It runs from bush to bush of its group. In one it hides until its target is between 8
   and 20 away and near the middle of the picture (or a Taunter calls it), comes out, throws a bomb and runs on. In
   a bush weapons cannot aim at it, and nothing hits it.
   The bomb flies for one and a half seconds and is aimed 2 short of the target, at a place 3 to 10 away.
   Hits of less than 1 damage only make it flash.
   KEPT: the comma in the test of the camera, and the assignments in tests. */
void blarg_bombthrower_update(Moby *moby) {
    BombThrowerVars *vars = (BombThrowerVars *)moby->pvars;
    TargetLock look;
    float pos[4];
    float velocity[4];
    float aim[4];
    int result;
    float damage;
    float time;
    Moby *target;
    Moby *old_bush;

    damage = 0.0f;
    apply_big_head_cheat_v(moby, batalia_bombthrower_scale, 3.0f, &vars->head);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, batalia_camera_pos) < 29.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 23;
        }
    }
    if (moby->state == THROWER_HIDES) {
        moby->flags &= ~MOBY_HAS_SHADOW;
    } else {
        moby->flags |= MOBY_HAS_SHADOW;
    }
    if (moby->state == THROWER_FADES) {
        float fade_ticks = IntToFloat(l08_bombthrower_fade_interpolation_divisor_gp);
        int alpha = vars->fade_alpha;
        moby->alpha = truncate_float_to_s32(
            (float)alpha +
            (float)-alpha * ((float)(l08_bombthrower_fade_interpolation_divisor_gp - vars->fade_timer) / fade_ticks));
        spawn_puffs_along_edges(moby);
        return;
    }
    ComputeHitResponse(moby, MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0), &vars->info, 0, &result, &damage, 0,
                       HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != THROWER_DIES) {
        moby->flags |= MOBY_IS_TARGET;
        vars->info.health -= damage;
        if (0.0f < vars->info.health) {
            if (damage < 1.0f) {
                vars->color_fade.color[0] = 100;
            } else {
                struct Hero *hero;
                vars->knockback.gravity = g_frame_time_sq * 30.0f;
                vars->knockback.speed = g_frame_time * 5.0f;
                vars->knockback.rise_speed = g_frame_time * 7.0f;
                vars->knockback.flags = THROWER_KNOCK_FLAGS;
                vars->knockback.drag = 0.0005f;
                vars->knockback.unk_3D = 0;
                hero = &g_hero;
                InitKnockback(moby, &vars->knockback,
                              fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]),
                              THROWER_ANIM_HIT, 1, 0);
                vars->knockback.top_anim_time = 6.0f;
                vars->knockback.land_anim_time = 10.0f;
                vars->color_fade.color[0] = 120;
                moby->state = THROWER_IS_HIT;
            }
        } else {
            struct Hero *hero;
            vars->knockback.flags = THROWER_KNOCK_FLAGS;
            vars->knockback.drag = 0.0005f;
            vars->knockback.gravity = g_frame_time_sq * 30.0f;
            vars->knockback.speed = l08_bombthrower_death_horizontal_knockback_speed_gp * g_frame_time;
            vars->knockback.rise_speed = l08_bombthrower_death_vertical_knockback_speed_gp * g_frame_time;
            vars->knockback.unk_3D = 0;
            hero = &g_hero;
            InitKnockback(moby, &vars->knockback,
                          fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]),
                          THROWER_ANIM_DIES, 1, 0);
            vars->knockback.top_anim_time = 6.0f;
            vars->knockback.land_anim_time = 10.0f;
            SetDeathBits(moby, 0, -1);
            vars->color_fade.color[0] = 250;
            moby->state = THROWER_DIES;
            moby->flags &= ~MOBY_IS_TARGET;
            vars->bush->command = BUSH_FREE;
        }
        StartColorFade(moby, &vars->color_fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    look.result = FindNearestTargetMoby_v(moby, 16.0f, &look);
    if (look.moby == 0) {
        look.moby = g_hero.moby;
    }
    target = look.moby;
    switch (moby->state) {
        case THROWER_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            vars->info.wrench_sound = 1;
            vars->info.health = 2.0f;
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->walk.turn_accel = 0.03f;
            vars->walk.turn_damping = 0.3f;
            vars->walk.turn_max = 0.25f;
            vars->walk.max_speed = batalia_bombthrower_walk_speed_max * g_frame_time;
            vars->info.look_range = truncate_float_to_s32(17.0f);
            vars->info.look_height = truncate_float_to_s32(10.4f /* in eighths */);
            clear_u64_value(&vars->info.velocity);
            vars->bush = select_blarg_bombthrower_waypoint(moby);
            vars->bush->command = BUSH_TAKEN;
            vars->timer = scale_ticks(180);
            if (moby->next_seq != THROWER_ANIM_RUNS) {
                MobyBlendAnimation(moby, THROWER_ANIM_RUNS, 0, 0);
            }
            moby->state = THROWER_RUNS;
            vars->walk_timer = scale_ticks(240);
            break;
        case THROWER_RUNS:
            ClassifyTargetInCone(moby, &vars->walk, (float *)&vars->bush->pos, (char *)&vars->info.velocity);
            if (fast_vec_dist(&moby->pos, &vars->bush->pos) < 3.0f) {
                if (FastDiffRots(moby->rot.z, fast_atan2(vars->bush->pos.x - moby->pos.x,
                                                         vars->bush->pos.y - moby->pos.y)) < DEG(15)) {
                    if (6.0f < vec_distance_xy(&moby->pos, &target->pos)) {
                        if (moby->next_seq != THROWER_ANIM_GOES_IN) {
                            MobyBlendAnimation(moby, THROWER_ANIM_GOES_IN, 0, 10);
                        }
                        moby->state = THROWER_GOES_IN;
                        break;
                    }
                    vars->walk_timer = scale_ticks(240);
                    {
                        Moby *o = vars->bush;
                        Moby *n = select_blarg_bombthrower_waypoint(moby);
                        vars->bush = n;
                        if (n == 0) {
                            vars->bush = o;
                        }
                        o->command = BUSH_FREE;
                        vars->bush->command = BUSH_TAKEN;
                    }
                    break;
                }
            }
            if (fast_dec_timer(&vars->walk_timer) != 0) {
                old_bush = vars->bush;
                if ((vars->bush = select_blarg_bombthrower_waypoint(moby)) == 0) {
                    vars->bush = old_bush;
                }
                old_bush->command = BUSH_FREE;
                vars->bush->command = BUSH_TAKEN;
                vars->walk_timer = scale_ticks(240);
            }
            break;
        case THROWER_GOES_IN:
            ClassifyTargetInCone(moby, &vars->walk, (float *)&vars->bush->pos, (char *)&vars->info.velocity);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(vars->bush, 1 /* shakes (assumed) */, 0, scale_ticks(6));
                qcopy(&moby->pos, &vars->bush->pos);
                moby->pos.z -= 0.1f;
                if (moby->next_seq != THROWER_ANIM_HIDES) {
                    MobyBlendAnimation(moby, THROWER_ANIM_HIDES, 0, 10);
                }
                moby->state = THROWER_HIDES;
                moby->flags &= ~MOBY_IS_TARGET;
                moby->rot.z = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
                vars->timer = scale_ticks(120);
                moby->collision = 0;
            }
            break;
        case THROWER_HIDES: {
            float dist = vec_distance_xy(&moby->pos, &target->pos);
            MobySpringTurn_v(fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y), moby,
                             &vars->turn_velocity, 0.02f, 0.3f, 0.2f);
            if (dist < 20.0f && 8.0f < dist && fast_dec_timer(&vars->timer) != 0) {
                CameraSystem *cam = &batalia_player_camera_c;
                if (FastDiffRots(cam->rot.f[2], fast_atan2(moby->pos.x - cam->pos.f[0], moby->pos.y - cam->pos.f[1])) <
                    DEG(32)) {
                    goto attack;
                }
            }
            if (vars->info.taunter == 0 || !(0.5f < dist)) {
                break;
            }
        attack:
            MobyBlendAnimation(vars->bush, 1 /* shakes (assumed) */, 0, scale_ticks(6));
            if (moby->next_seq != THROWER_ANIM_COMES_OUT) {
                MobyBlendAnimation(moby, THROWER_ANIM_COMES_OUT, 0, scale_ticks(7));
            }
            moby->state = THROWER_COMES_OUT;
            moby->flags |= MOBY_IS_TARGET;
            moby->collision = moby->pclass->collision;
            break;
        }
        case THROWER_COMES_OUT:
            pos[0] = FastCos(moby->rot.z) * 2.0f;
            pos[1] = FastSin(moby->rot.z) * 2.0f;
            pos[2] = 0.0f;
            FastVecAdd(pos, pos, &vars->bush->pos);
            if (0.2f < vec_distance_xy(&moby->pos, pos)) {
                ClassifyTargetInCone(moby, &vars->walk, pos, (char *)&vars->info.velocity);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                CameraSystem *cam;
                if (vec_distance_xy(&moby->pos, &target->pos) < 6.0f ||
                    (cam = &batalia_player_camera_c,
                     DEG(32) < FastDiffRots(cam->rot.f[2],
                                            fast_atan2(moby->pos.x - cam->pos.f[0], moby->pos.y - cam->pos.f[1])))) {
                    old_bush = vars->bush;
                    if ((vars->bush = select_blarg_bombthrower_waypoint(moby)) == 0) {
                        vars->bush = old_bush;
                    }
                    old_bush->command = BUSH_FREE;
                    vars->bush->command = BUSH_TAKEN;
                    if (moby->next_seq != THROWER_ANIM_RUNS) {
                        MobyBlendAnimation(moby, THROWER_ANIM_RUNS, 0, scale_ticks(7));
                    }
                    moby->state = THROWER_RUNS;
                    vars->walk_timer = scale_ticks(240);
                } else {
                    if (moby->next_seq != THROWER_ANIM_THROWS) {
                        MobyBlendAnimation(moby, THROWER_ANIM_THROWS, 0, scale_ticks(6));
                    }
                    moby->state = THROWER_THROWS;
                }
            }
            break;
        case THROWER_THROWS:
            MobySpringTurn_v(fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y), moby,
                             &vars->turn_velocity, 0.02f, 0.3f, 0.2f);
            if (moby->seq == moby->next_seq && get_moby_anim_frame(moby) == 19.0f) {
                float distance, frames_speed;
                Moby *p;
                FastVecSub(aim, &target->pos, &moby->pos);
                aim[2] = 0.0f;
                distance = FastVecLength(aim);
                frames_speed = distance / scale_by_frame_scale_sq(l08_bombthrower_throw_timing_speed_gp);
                distance = distance - (l08_bombthrower_aim_shortening_rate_gp * frames_speed + 2.0f);
                if (10.0f < distance) {
                    distance = 10.0f;
                } else if (distance < 3.0f) {
                    distance = 3.0f;
                }
                ClampVectorLength(aim, distance);
                FastVecAdd(aim, aim, &moby->pos);
                moby_point_position(moby, 9, pos);
                FastVecSub(velocity, &target->pos, pos);
                vec_set_length_xy(velocity, velocity, frames_speed);
                velocity[2] = get_jump_rise_speed(pos, aim, &time, frames_speed,
                                                  -(g_frame_time_sq * 15.0f /* bomb_downward_acceleration_gp */));
                p = spawn_bomb_with_velocity(moby, pos, velocity);
                vars->bomb = p;
                if (p != 0) {
                    ThrownBombVars *pd = (ThrownBombVars *)p->pvars;
                    pd->timer = scale_ticks(180);
                    pd->color_fade.in_ticks = scale_ticks(10);
                    pd->color_fade.out_ticks = scale_ticks(10);
                    vars->bomb->state = THROWN_BOMB_FLIES;
                    vars->bomb->command |= BOMB_BOUNCES | BOMB_BLAST_SMALL;
                    vars->timer = scale_ticks(180);
                }
                break;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = THROWER_RUNS;
                if (moby->next_seq != THROWER_ANIM_RUNS) {
                    MobyBlendAnimation(moby, THROWER_ANIM_RUNS, 0, 3);
                }
                vars->walk_timer = scale_ticks(240);
            }
            break;
        case THROWER_91:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != THROWER_ANIM_7) {
                    MobyBlendAnimation(moby, THROWER_ANIM_7, 0, 3);
                }
                moby->state = THROWER_93;
            }
            break;
        case THROWER_IS_HIT:
        case THROWER_92:
        case THROWER_93:
            if (step_moby_motion(moby, &vars->knockback) & KNOCK_ANIM_ENDED) {
                old_bush = vars->bush;
                if ((vars->bush = select_blarg_bombthrower_waypoint(moby)) == 0) {
                    vars->bush = old_bush;
                } else {
                    old_bush->command = BUSH_FREE;
                    vars->bush->command = BUSH_TAKEN;
                }
                if (moby->next_seq != THROWER_ANIM_RUNS) {
                    MobyBlendAnimation(moby, THROWER_ANIM_RUNS, 0, 10);
                }
                moby->state = THROWER_RUNS;
                vars->walk_timer = scale_ticks(240);
            }
            /* It fell out of the level. */
            if (moby->pos.z < 5.0f) {
                DeleteMoby(moby);
                return;
            }
            break;
        case THROWER_DIES:
            if (step_moby_motion(moby, &vars->knockback) & KNOCK_ANIM_ENDED) {
                moby->anim_speed = 0.0f;
                moby->state = THROWER_FADES;
                moby->collision = 0;
                vars->fade_alpha = 40;
                vars->fade_timer = l08_bombthrower_fade_interpolation_divisor_gp;
                spawn_puffs_along_edges(moby);
                DeleteMoby(moby);
                return;
            }
            break;
    }
    StepColorFade(moby, &vars->color_fade);
    vars->info.taunter = 0;
}
/* ---- Shuttle ---- */

/* Variables of the shuttle (MOBY_CLASS_SHUTTLE_424). The level gives the paths and the missions. */
typedef struct ShuttleVars {
    u8 pad_00[32];
    MobyRide ride; /* 0x20 */
    Vec4 base_pos; /* 0x60 where it is, without the swaying */
    Vec4 base_rot; /* 0x70 */
    s32 city_path; /* 0x80 from the entrance of the city to the ship; -1: this one is only scenery */
    s32 turret_path; /* 0x84 from the turret to the ship */
    s32 deserter_path; /* 0x88 from the deserter to the ship */
    s32 rail_path; /* 0x8C the path of 8 points that keeps the hero on board */
    s32 unk_90; /* 0x90 2 in the level, -1 in the one that is scenery; nothing reads it */
    s32 city_mission; /* 0x94 it flies to the city when this mission is done */
    s32 turret_mission; /* 0x98 and to the turret when this one is */
    u8 pad_9C[4];
    Manip rotor; /* 0xA0 turns joint 0 */
    s16 unk_E0; /* 0xE0 only set to -1 */
    f32 progress; /* 0xE4 on the path: 0 its start, 1 the ship */
    f32 progress_velocity; /* 0xE8 */
    f32 bob_phase; /* 0xEC the angles of its three wobbles */
    f32 pitch_phase; /* 0xF0 */
    f32 roll_phase; /* 0xF4 */
    u8 pad_F8[8];
    s32 stop; /* 0x100 SHUTTLE_AT_* */
    f32 goal; /* 0x104 of progress */
    f32 turn; /* 0x108 while it turns round before it lands */
    f32 turn_velocity; /* 0x10C */
    Vec4 rotor_rot; /* 0x110 */
    LevelPath *path; /* 0x120 */
    s32 is_here; /* 0x124 0: hidden, as it has nowhere to go */
} ShuttleVars;
typedef char shuttle_vars_size[(sizeof(ShuttleVars) <= 0x150) ? 1 : -1];

/* Moby.state */
enum ShuttleState { SHUTTLE_STARTS = 0, SHUTTLE_WAITS = 2, SHUTTLE_FLIES = 3, SHUTTLE_SCENERY = 4 };

/* ShuttleVars.stop: where it stands. Nothing sets the third, so the deserter gets no shuttle, though there is a path
   and a text for it. */
enum ShuttleStop { SHUTTLE_AT_SHIP = 0, SHUTTLE_AT_CITY = 1, SHUTTLE_AT_DESERTER = 2, SHUTTLE_AT_TURRET = 3 };

#define SHUTTLE_HELP_OWNER 10

extern int batalia_game_mode MACRO_ADDR;
extern HelpState l08_shuttle_departure_lock; /* the help window of the level */
extern int batalia_help_message_selector MACRO_ADDR; /* who shows a help message now */
extern int pad_globals_base[] NOT_SDA;
#define PAD_PRESSED pad_globals_base[2433] /* PadState.pressed */

extern s32 push_point_out_of_path_v(int, void *, float, void *) __asm__("func_L00_00262DF0");

extern void select_shuttle_route_for_hero(Moby *moby);
extern void try_set_shuttle_departure_help_message(Moby *moby);
extern int advance_shuttle_path_travel(Moby *moby);
extern void update_shuttle_wobble(Moby *moby);
extern void update_shuttle_stop_world_points(Moby *moby);

/* Update of the shuttle that takes the hero from the ship to the entrance of the city or to the turret, and back.
   It comes to where they are. On board, away from the edge and with no help window open, Triangle starts the
   flight; until it ends a path keeps them inside.
   The rotor turns once in 4 seconds, faster in flight. The second one of the level has no path: it is scenery that
   a rocket blows up. */
void batalia_shuttle_update(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    float old_pos[4];
    float old_rot[4];
    float step[4];
    float inside[4];
    float *old_rot_p;
    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    if (batalia_game_mode != GAME_MODE_CUTSCENE && vars->is_here != 0) {
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
    } else {
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
    }
    old_rot_p = old_rot;
    if (vars->rotor.attached == 0) {
        AttachManipulator(moby, 0, &vars->rotor);
    }
    vars->rotor_rot.f[0] = FastAddRots(vars->rotor_rot.f[0], g_frame_time_r2 * DEG(90));
    build_quaternion_from_axis_rotations(&vars->rotor.quat, &vars->rotor_rot);
    switch (moby->state) {
        case SHUTTLE_STARTS:
            clear_u64_value(&vars->rotor_rot);
            if (vars->city_path == -1) {
                qcopy(&vars->base_pos, &moby->pos);
                qcopy(&vars->base_rot, &moby->rot);
                moby->state = SHUTTLE_SCENERY;
                vars->is_here = 1;
            } else {
                vars->stop = -1;
                vars->unk_E0 = -1;
                select_shuttle_route_for_hero(moby);
                moby->state = SHUTTLE_WAITS;
                moby->update_dist = 255;
            }
            break;
        case SHUTTLE_WAITS: {
            Hero *hero = &g_hero;
            if (hero->ground_moby == moby) {
                if (l08_shuttle_departure_lock.state == HELP_CLOSED && l08_shuttle_departure_lock.pending == -1) {
                    qcopy(inside, &hero->motion.pos);
                    push_point_out_of_path_v(vars->rail_path, inside, 0.5f, inside);
                    if (fast_vec_dist(&hero->motion.pos, inside) < 0.001f) {
                        try_set_shuttle_departure_help_message(moby);
                        if ((PAD_PRESSED & PAD_TRIANGLE) && hero->air_frames.s == 0 &&
                            batalia_help_message_selector == SHUTTLE_HELP_OWNER) {
                            moby->state = SHUTTLE_FLIES;
                        }
                    }
                }
            } else {
                select_shuttle_route_for_hero(moby);
            }
            break;
        }
        case SHUTTLE_FLIES: {
            Hero *hero = &g_hero;
            hero->jump_lock_timer = 5;
            hero->carried_timer = 5;
            hero->path_constrain_pending = *(u16 *)&vars->rail_path;
            if (advance_shuttle_path_travel(moby)) {
                select_shuttle_route_for_hero(moby);
                moby->state = SHUTTLE_WAITS;
            }
            break;
        }
    }
    update_shuttle_wobble(moby);
    if (vars->rail_path != -1) {
        update_shuttle_stop_world_points(moby);
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, step, old_rot_p, &moby->rot);
}
extern Vec4 shuttle_stop_local_points[];

/* Moves the path that keeps the hero on board with the shuttle: its 8 points are given from the shuttle. */
void update_shuttle_stop_world_points(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    LevelPath *rail = BATALIA_PATH(vars->rail_path);
    if (rail->count == 8) {
        Vec4 *local = shuttle_stop_local_points;
        Vec4f *axes = &moby->rot_row0;
        Vec4f *pos = &moby->pos;
        Vec4A *point = rail->points;
        int i;
        for (i = 7; i >= 0; i--) {
            transform_vector_by_basis(point, local, axes);
            local++;
            FastVecAdd(point, point, pos);
            point++;
        }
    }
}

/* Puts the shuttle at the stop that is nearest to the hero, when that is a new one. At the ship its path is the one
   to the turret, or else to the city, whichever mission is done. When none is, it is hidden if it is more than 32
   away (or in the first frames of the level); nearer it stays, so it does not vanish in view. */
void select_shuttle_route_for_hero(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    Vec4 *hero_pos = &g_hero.motion.pos;
    LevelPath *deserter_path = BATALIA_PATH(vars->deserter_path);
    LevelPath *city_path = BATALIA_PATH(vars->city_path);
    LevelPath *turret_path = BATALIA_PATH(vars->turret_path);
    float nearest = fast_vec_dist(hero_pos, &deserter_path->points[deserter_path->count - 1]);
    float city_distance = fast_vec_dist(hero_pos, &city_path->points[0]);
    float turret_distance = fast_vec_dist(hero_pos, &turret_path->points[0]);
    int stop = SHUTTLE_AT_SHIP;
    float yaw;
    if (city_distance < nearest) {
        nearest = city_distance;
        stop = SHUTTLE_AT_CITY;
    }
    if (turret_distance < nearest)
        stop = SHUTTLE_AT_TURRET;
    if (vars->stop == stop)
        return;
    vars->stop = stop;
    *(int *)&vars->progress = 0;
    vars->goal = 1.0f;
    moby->visible = 1;
    moby->flags &= ~MOBY_HIDDEN;
    vars->is_here = 1;
    moby->collision = moby->pclass->collision;
    switch (stop) {
        case SHUTTLE_AT_SHIP: {
            int count = deserter_path->count;
            unsigned char *mission_state;
            int to_city, to_turret;
            int level_row;
            qcopy(&vars->base_pos, &deserter_path->points[count - 1]);
            yaw = fast_atan2(deserter_path->points[count - 2].x - vars->base_pos.f[0],
                             deserter_path->points[count - 2].y - vars->base_pos.f[1]);
            level_row = g_current_level_index_r << 4;
            mission_state = (unsigned char *)saved_mission_state;
            vars->base_rot.f[2] = yaw;
            vars->progress = 1.0f;
            *(int *)&vars->goal = 0;
            to_city = mission_state[vars->city_mission + level_row] == MISSION_DONE;
            to_turret = mission_state[vars->turret_mission + level_row] == MISSION_DONE;
            if (to_turret) {
                vars->path = turret_path;
            } else if (to_city) {
                vars->path = city_path;
            } else if (32.0f < vec_distance_xy(&moby->pos, hero_pos) || batalia_frame_count < 5) {
                moby->visible = 0;
                moby->flags |= MOBY_HIDDEN;
                vars->is_here = 0;
                moby->collision = 0;
            }
            return;
        }
        case SHUTTLE_AT_CITY:
            qcopy(&vars->base_pos, &city_path->points[0]);
            yaw =
                fast_atan2(city_path->points[1].x - vars->base_pos.f[0], city_path->points[1].y - vars->base_pos.f[1]);
            vars->path = city_path;
            break;
        case SHUTTLE_AT_DESERTER:
            qcopy(&vars->base_pos, &deserter_path->points[0]);
            yaw = fast_atan2(deserter_path->points[1].x - vars->base_pos.f[0],
                             deserter_path->points[1].y - vars->base_pos.f[1]);
            vars->path = deserter_path;
            break;
        case SHUTTLE_AT_TURRET:
            qcopy(&vars->base_pos, &turret_path->points[0]);
            yaw = fast_atan2(turret_path->points[1].x - vars->base_pos.f[0],
                             turret_path->points[1].y - vars->base_pos.f[1]);
            vars->path = turret_path;
            break;
        default:
            return;
    }
    vars->base_rot.f[2] = yaw;
}

extern float g_frame_time MACRO_ADDR;

/* Puts the shuttle where it should be, plus the slow swaying of a thing that hovers. A copy of sway_taxi
   (trigger_switches_and_hoverboard.c), which explains it. */
void update_shuttle_wobble(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    float phase, value, step;
    qcopy(&moby->pos, &vars->base_pos);
    qcopy(&moby->rot, &vars->base_rot);
    phase = FastAddRots(vars->bob_phase, g_frame_time * DEG(120));
    vars->bob_phase = phase;
    value = FastSin(phase);
    step = g_frame_time * DEG(97);
    moby->pos.z += value * 0.25f;
    phase = FastAddRots(vars->pitch_phase, step);
    vars->pitch_phase = phase;
    value = FastAddRots(moby->rot.y, FastSin(phase) * DEG(5));
    step = g_frame_time * DEG(53);
    moby->rot.y = value;
    phase = FastAddRots(vars->roll_phase, step);
    vars->roll_phase = phase;
    moby->rot.x = FastAddRots(moby->rot.x, FastSin(phase) * DEG(5));
    if (moby->rot.x > DEG(10))
        moby->rot.x = DEG(10);
    else if (moby->rot.x < -DEG(10))
        moby->rot.x = -DEG(10);
    if (moby->rot.y > DEG(10))
        moby->rot.y = DEG(10);
    else if (moby->rot.y < -DEG(10))
        moby->rot.y = -DEG(10);
}

extern float g_frame_time_sq MACRO_ADDR;

/* Moves the shuttle along its path for a frame, slower at both ends. In the last fifth it turns round by up to 180
   degrees; on the way from the ship it flies backwards along the path, so it is turned by 180 degrees all the time.
   Returns 1 when it is there. */
int advance_shuttle_path_travel(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    LevelPath *path;
    float accel = g_frame_time_sq * 0.1f;
    float max_speed = g_frame_time * 0.08f;
    path = vars->path;
    ApproachWithVelocity(&vars->progress, &vars->progress_velocity, vars->goal, accel, accel, max_speed);
    vars->rotor_rot.f[0] = FastAddRots(vars->rotor_rot.f[0], vars->progress_velocity * 50.0f);
    sample_camera_path(path, 0, &vars->base_pos, vars->base_rot.f, 0, vars->progress * (float)(path->count - 1));
    vars->base_rot.i[1] = 0;
    if (absolute_float(vars->progress - vars->goal) < 0.2f) {
        ApproachWithVelocity(&vars->turn, &vars->turn_velocity, 3.14159f /* DEG(180), but not all of its digits */,
                             g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(120), g_frame_time * DEG(360));
    } else {
        *(int *)&vars->turn = 0;
    }
    if (vars->goal == 0.0f) {
        vars->base_rot.f[2] = FastAddRots(vars->base_rot.f[2], 3.14159f /* DEG(180), but not all of its digits */);
    }
    vars->base_rot.f[2] = FastAddRots(vars->base_rot.f[2], vars->turn);
    return vars->progress == vars->goal;
}

/* Asks the player whether to go where the shuttle would go. At a stop that is the ship, at the ship the stop at the
   start of its path. */
void try_set_shuttle_departure_help_message(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    if (vars->goal > 0.9f) {
        try_set_help_message(SHUTTLE_HELP_OWNER, TEXT_ASK_RETURN_TO_SHIP_BATALIA);
    } else if (vars->path == BATALIA_PATH(vars->city_path)) {
        try_set_help_message(SHUTTLE_HELP_OWNER, TEXT_ASK_GO_TO_CITY_ENTRANCE);
    } else if (vars->path == BATALIA_PATH(vars->deserter_path)) {
        try_set_help_message(SHUTTLE_HELP_OWNER, TEXT_ASK_GO_TO_DESERTER);
    } else {
        try_set_help_message(SHUTTLE_HELP_OWNER, TEXT_ASK_GO_TO_TURRET);
    }
}

/* ---- Bomb of the bomber tank ---- */

/* Variables of the bomb (MOBY_CLASS_BOMB_425) */
typedef struct TankBombVars {
    Vec4A velocity; /* 0x00 per frame */
    s32 life; /* 0x10 frames */
    s32 bounces; /* 0x14 never counted here */
    u8 pad_18[4];
    f32 unk_1C; /* 0x1C 1 at the start; nothing here reads it */
    Moby *owner; /* 0x20 it goes through this one */
} TankBombVars;

/* Makes a bomb of a tank: the same as spawn_bomb_with_velocity, with another class. */
Moby *spawn_bomber_tank_bomb(Moby *owner, void *pos, float *velocity) {
    Moby *moby = CreateMoby(MOBY_CLASS_BOMB_425);
    TankBombVars *vars;
    if (moby) {
        vars = (TankBombVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = TANK_BOMB_FLIES;
        vars->owner = owner;
        vars->life = scale_ticks(300);
        vars->unk_1C = 1.0f;
        vars->bounces = 0;
        qcopy(&moby->pos, pos);
        qcopy(&vars->velocity, velocity);
        moby->rot.x = random_float_between(-180.0f, 180.0f) * DEG_TO_RAD;
        moby->rot.z = fast_atan2(velocity[0], velocity[1]) + DEG(90);
        moby_build_matrix(moby);
    }
    return moby;
}
extern int coll_sphere_mobys_v(void *, float, int, void *, void *) __asm__("func_L00_001F2BE8");

extern void vec_scale_to_length_v(float, void *, void *) __asm__("func_L00_001FF4B0");

extern float g_frame_time_r3 __asm__("D_0015EE6C") MACRO_ADDR;

/* Four floats, copied as two parts of 8 bytes */
typedef struct __attribute__((packed)) FloatsInTwoParts {
    unsigned long values[2];
} FloatsInTwoParts;

/* A place, and the hit that goes with it: both ways to look along the path of the bomb pass 0 for the hit, so it is not
   sent. */
typedef struct BombStep {
    float pos[4];
    ShortHitInfo hit;
} BombStep;

/* What flies out of the explosion */
enum TankBombDebris { TANK_BOMB_SMOKE = 0, TANK_BOMB_NOTHING = 1, TANK_BOMB_SPARK = 2, TANK_BOMB_FIRE = 3 };

/* Update of the bomb of a tank: it falls until something but the tank is in its way, then explodes. That hits what
   is within 1 for 1 damage, and throws up 50 pieces: smoke, sparks and fire. A quarter of them is left out
   (TANK_BOMB_NOTHING).
   KEPT: one variable for the place of the bomb and the speed of a piece, a local with the name of the global for
   the frame time, and one place on the stack for the hit and the places of the pieces.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002b8228.c, FUN_L08_002dc9a8. */
void bomber_tank_bomb_update(Moby *moby) {
    Moby *bomb = moby;
    TankBombVars *vars = (TankBombVars *)bomb->pvars;
    float old_pos[4];
    BombStep step;
    float *pos;
    float piece_velocity[4];
    float random[4];
    float spread;
    float radius;
    int i, kind;
    float angle;

    if (coll_sphere_mobys_v(&bomb->pos, 0.5f, 0, bomb, 0) != 0 && batalia_coll_hit_moby != 0 &&
        (batalia_coll_hit_moby != (int)vars->owner || vars->bounces != 0)) {
        bomb->state = TANK_BOMB_EXPLODES;
    }
    switch (bomb->state) {
        case TANK_BOMB_FLIES: {
            pos = (float *)&bomb->pos;
            qcopy(old_pos, pos);
            FastVecAdd(pos, pos, &vars->velocity);
            vars->velocity.z -= g_frame_time_sq * 10.8f;
            qcopy(step.pos, pos);
            step.hit.source = bomb;
            step.hit.flags = HIT_FROM_BLAST;
            step.hit.has_push = 1;
            step.hit.damage = 1.0f;
            qcopy(step.hit.push, &vars->velocity);
            if (coll_line(old_pos, &step, 0, bomb, 0) != 0) {
                if ((int)vars->owner != 0 && batalia_coll_hit.moby != (int)vars->owner) {
                    bomb->state = TANK_BOMB_EXPLODES;
                    qcopy(pos, batalia_coll_hit.point.f);
                    reflect_vector(&vars->velocity, &vars->velocity, &batalia_coll_hit.normal);
                    vec_scale_to_length_v(g_frame_time_r3 + g_frame_time_r3, &vars->velocity, &vars->velocity);
                }
            } else {
                if (fast_dec_timer(&vars->life) != 0)
                    bomb->state = TANK_BOMB_EXPLODES;
            }
        } break;
        case TANK_BOMB_EXPLODES: {
            /* how fast each kind may fly up */
            step.pos[0] = g_frame_time_r3 * 14.0f;
            step.pos[1] = g_frame_time_r3 * 22.0f;
            step.pos[2] = g_frame_time_r3 * 12.0f;
            step.pos[3] = 0.0f;
            *(FloatsInTwoParts *)old_pos = *(FloatsInTwoParts *)step.pos;
            step.hit.source = bomb;
            step.hit.flags = HIT_FROM_BLAST | HIT_HURTS_HERO;
            step.hit.damage = 1.0f;
            clear_u64_value(step.hit.push);
            step.hit.has_push = 0;
            coll_sphere_mobys_v(&bomb->pos, 1.0f, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, bomb, &step.hit);
            Moby_PlaySound(0, 0, bomb);
            for (i = 0; i < 50; i++) {
                kind = i % 4;
                *(VecQuad *)random = 0;
                random[0] = random_float_between(g_frame_time_r3 * -0.5f, g_frame_time_r3 * 0.5f);
                random[1] = random_float_between(g_frame_time_r3 * -0.5f, g_frame_time_r3 * 0.5f);
                random[2] = random_float_between(g_frame_time_r3 * 4.0f, old_pos[kind]);
                *(VecQuad *)piece_velocity = *(VecQuad *)random;
                radius = random_float_between(0.0f, 0.25f);
                angle = random_angle_radians();
                step.pos[0] = FastCos(angle) * radius;
                step.pos[1] = FastSin(angle) * radius;
                step.pos[2] = 0.0f;
                FastVecAdd(step.pos, step.pos, &bomb->pos);
                spread = radius * g_frame_time_r3;
                radius *= 0.717f;
                step.pos[2] -= radius;
                piece_velocity[2] -= spread * 8.0f;
                pos = piece_velocity;
                switch (kind) {
                    case TANK_BOMB_SMOKE: {
                        int color, color_end, alpha;
                        float size = random_float_between(200000.0f, 300000.0f);
                        color = scale_ticks(60);
                        color_end = scale_ticks(120);
                        alpha = random_int_between(color, color_end);
                        spawn_debris_particle(step.pos, pos, 0x1f101820, 0x101010, size, alpha, 0);
                    } break;
                    case TANK_BOMB_SPARK: {
                        int color, color_end, alpha;
                        color = random_integer_below(100) < 40 ? 0x5ff8f8f8 : 0x2f486078;
                        color_end = scale_ticks(30);
                        alpha = scale_ticks(45);
                        spawn_debris_particle(step.pos, pos, color, 0x0f000020, 150000.0f,
                                              random_int_between(color_end, alpha), 2);
                    } break;
                    case TANK_BOMB_FIRE: {
                        int color, color_end, alpha;
                        /* here this name calls one that mixes two colours (assumed) */
                        color = call_through_wrapper(random_float_between(0.25f, 1.0f), 0x7f000000, 0x7f182030);
                        color_end = call_through_wrapper(random_float_between(0.5f, 1.0f), 0, 0x5f5f5f);
                        radius = random_float_between(0.0f, 1.0f) * g_frame_time_r3;
                        BuildSphericalOffset(pos, radius, angle, random_angle_radians());
                        radius = random_float_between(150000.0f, 200000.0f);
                        alpha = scale_ticks(60);
                        alpha = random_int_between(alpha, scale_ticks(120));
                        spawn_debris_particle(step.pos, pos, color, color_end, radius, alpha, 3);
                    } break;
                    case TANK_BOMB_NOTHING:
                        break;
                }
            }
            DeleteMoby(bomb);
        } break;
    }
}
/* ---- Guided rocket ---- */

/* gSpecialItems: the first of the two rockets of the level has hit; the next entry is the second one. commando_update
   sets the first one too, after the first talk with the commando, and takes it for its own on a later visit. */
#define SPECIAL_ROCKET_HIT 44

/* The pieces of the wall that the second rocket breaks: 6 classes, all with flying_piece_update */
#define FIRST_GATE_PIECE_CLASS 547
#define GATE_PIECE_CLASSES 6

#define ROCKET_DAMAGE 60 /* to the cannon */

extern CameraSystem l08_camera;
extern unsigned int batalia_mobys_last MACRO_ADDR;
extern float rocket_configured_heading_speed_base_gp SDATA(rocket_configured_heading_speed_base_gp);
extern float rocket_guidance_velocity_correction_limit_gp SDATA(rocket_guidance_velocity_correction_limit_gp);
extern float rocket_route_speed_gp SDATA(rocket_route_speed_gp);
extern float rocket_target_hit_distance_gp SDATA(rocket_target_hit_distance_gp);
extern float rocket_effect_radial_speed_range_end_gp SDATA(rocket_effect_radial_speed_range_end_gp);
extern int rocket_guidance_effect_frame_count_gp SDATA(rocket_guidance_effect_frame_count_gp);
extern float rocket_guidance_effect_velocity_w_gp SDATA(rocket_guidance_effect_velocity_w_gp);
extern float rocket_guidance_effect_auxiliary_vector_w_gp SDATA(rocket_guidance_effect_auxiliary_vector_w_gp);
extern int rocket_guidance_effect_initial_color_gp SDATA(rocket_guidance_effect_initial_color_gp);
extern int rocket_guidance_effect_second_color_gp SDATA(rocket_guidance_effect_second_color_gp);

/* Update of the guided rockets.
   Two stand in the level and wait for the hero. Then they fly along a path into something and break it: one the
   shuttle that is scenery, one a wall. An entry of gSpecialItems keeps that, and on a later visit the group is gone
   at once.
   Those that the ships fire at the cannon turn round it first, 70 away, until they are at their place; then they
   grow and fly into it, for 60 of its 200 health. Any hit of the hero or a blast destroys a rocket, but not on its
   path.
   KEPT: the group walked with a goto; the calls that copy a vector to itself. */
void GuidedRocketUpdate(Moby *moby) {
    float target[4], delta[4], accel[4], effect[4], aux[4];
    GuidedRocketVars *vars = (GuidedRocketVars *)moby->pvars;
    if (MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_ELECTRIC, 0) && moby->state != ROCKET_ON_PATH) {
        Moby_PlaySound(0, 0, moby);
        spawn_small_explosion(moby, &moby->pos, -1, 0.5f, 13.0f);
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case ROCKET_STARTS: {
            unsigned char *persistence_base = gSpecialItems;
            unsigned char *special_items = persistence_base + vars->number;
            if (special_items[SPECIAL_ROCKET_HIT]) {
                short *entry = batalia_moby_groups[moby->group];
                do {
                    DeleteMoby(batalia_mobys + ((*(unsigned short *)entry & GROUP_MOBY_NUMBER) << 8));
                } while (*entry++ >= GROUP_GOES_ON);
                return;
            }
            if (!vars->number)
                vars->timer = scale_ticks(10);
            vars->walk.path = BATALIA_PATH(vars->walk.path_number);
            qcopy(&moby->pos, &vars->walk.path->points[0]);
            vars->walk.point = 1;
            moby->state = ROCKET_WAITS;
            moby->collision = 0;
            moby->draw_dist = 0; /* not seen */
            return;
        }
        case ROCKET_GOES_OUT: {
            BataliaCannonVars *cannon = (BataliaCannonVars *)vars->cannon->pvars;
            int life, size, size_gain;
            float yaw, pitch, radius, angle;
            moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(360));
            qcopy(target, &vars->cannon->pos);
            target[2] += 5.0f;
            yaw = fast_atan2(moby->pos.x - target[0], moby->pos.y - target[1]);
            pitch = fast_atan2(vec_distance_xy(target, &moby->pos), moby->pos.z - target[2]);
            AddSphericalOffset(target, target, vars->distance, vars->yaw, vars->pitch);
            FastVecSub(delta, target, &moby->pos);
            ClampVectorLength(delta, cannon->rocket_speed * g_frame_time);
            FastVecSub(accel, delta, &vars->info.velocity);
            ClampVectorLength(accel, rocket_guidance_velocity_correction_limit_gp * g_frame_time_sq);
            FastVecAdd(&vars->info.velocity, &vars->info.velocity, accel);
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            moby->rot.y = -fast_atan2(vector_length_xy(&vars->info.velocity), vars->info.velocity.z);
            moby->rot.z = fast_atan2(vars->info.velocity.x, vars->info.velocity.y);
            if (FastDiffRots(yaw, vars->yaw) < DEG(5) && FastDiffRots(pitch, vars->pitch) < DEG(5))
                moby->state = ROCKET_ATTACKS;
            radius = random_float_between(0.0f, rocket_effect_radial_speed_range_end_gp) * g_frame_time;
            angle = random_angle_radians();
            vec_scale_to_length(effect, &moby->rot_row2, radius * FastCos(angle));
            vec_scale_to_length(aux, &moby->rot_row1, radius * FastSin(angle));
            FastVecAdd(effect, effect, aux);
            qcopy(aux, aux);
            effect[3] = rocket_guidance_effect_velocity_w_gp;
            aux[3] = rocket_guidance_effect_auxiliary_vector_w_gp;
            life = scale_ticks(rocket_guidance_effect_frame_count_gp);
            size = truncate_float_to_s32(rocket_guidance_effect_velocity_w_gp);
            size_gain = truncate_float_to_s32(rocket_guidance_effect_auxiliary_vector_w_gp);
            spawn_growing_spark_particle(&moby->pos, effect, rocket_guidance_effect_initial_color_gp,
                                         rocket_guidance_effect_second_color_gp, life, size, size_gain, 1);
            return;
        }
        case ROCKET_ATTACKS: {
            BataliaCannonVars *cannon = (BataliaCannonVars *)vars->cannon->pvars;
            int life, size, size_gain;
            float scale, radius, angle;
            moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(360));
            scale = moby->pclass->scale * 3.0f;
            ApproachValue(&moby->scale, scale, moby->pclass->scale / (float)scale_ticks(180));
            qcopy(target, &vars->cannon->pos);
            target[2] += 5.0f;
            FastVecSub(delta, target, &moby->pos);
            ClampVectorLength(delta, cannon->rocket_speed * g_frame_time);
            FastVecSub(accel, delta, &vars->info.velocity);
            ClampVectorLength(accel, rocket_guidance_velocity_correction_limit_gp * 4.0f * g_frame_time_sq);
            FastVecAdd(&vars->info.velocity, &vars->info.velocity, accel);
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            moby->rot.y = -fast_atan2(vector_length_xy(&vars->info.velocity), vars->info.velocity.z);
            moby->rot.z = fast_atan2(vars->info.velocity.x, vars->info.velocity.y);
            if (fast_vec_dist(&moby->pos, &vars->cannon->pos) < rocket_target_hit_distance_gp) {
                cannon->health -= ROCKET_DAMAGE;
                clear_u64_value(&vars->info.velocity);
                Moby_PlaySound(0, 0, moby);
                moby->state = ROCKET_EXPLODES;
            }
            radius = random_float_between(0.0f, rocket_effect_radial_speed_range_end_gp) * g_frame_time;
            angle = random_angle_radians();
            vec_scale_to_length(effect, &moby->rot_row2, radius * FastCos(angle));
            vec_scale_to_length(aux, &moby->rot_row1, radius * FastSin(angle));
            FastVecAdd(effect, effect, aux);
            qcopy(aux, aux);
            effect[3] = rocket_guidance_effect_velocity_w_gp;
            aux[3] = rocket_guidance_effect_auxiliary_vector_w_gp;
            life = scale_ticks(rocket_guidance_effect_frame_count_gp);
            size = truncate_float_to_s32(rocket_guidance_effect_velocity_w_gp);
            size_gain = truncate_float_to_s32(rocket_guidance_effect_auxiliary_vector_w_gp);
            spawn_growing_spark_particle(&moby->pos, effect, rocket_guidance_effect_initial_color_gp,
                                         rocket_guidance_effect_second_color_gp, life, size, size_gain, 1);
            return;
        }
        case ROCKET_WAITS:
            if (batalia_game_mode != GAME_MODE_PLAY)
                return;
            if (fast_vec_dist(&g_hero.motion.pos, &vars->walk.path->points[vars->walk.path->count - 1]) <
                    vars->start_range &&
                fast_dec_timer(&vars->timer)) {
                moby->draw_dist = 64;
                moby->state = ROCKET_ON_PATH;
                moby->collision = moby->pclass->collision;
                moby->rot.z =
                    fast_atan2(vars->walk.path->points[1].x - moby->pos.x, vars->walk.path->points[1].y - moby->pos.y);
                Moby_PlaySound(1, 0, moby);
            }
            return;
        case ROCKET_ON_PATH: {
            PathWalk *route;
            int next;
            float yaw;
            if (batalia_game_mode != GAME_MODE_PLAY)
                return;
            route = &vars->walk;
            next = (route->point + route->path->count + route->state) % route->path->count;
            yaw = fast_atan2(route->path->points[next].x - moby->pos.x, route->path->points[next].y - moby->pos.y);
            MobySpringTurn(moby, &vars->turn_velocity, yaw, 0.1f, 1.3f, 1.0f);
            moby->rot.y = fast_atan2(vec_distance_xy(&route->path->points[next], &moby->pos),
                                     moby->pos.z - route->path->points[next].z);
            qcopy_nc(target, &route->path->points[next]);
            if (route->point != route->path->count - 1) {
                int life, life2, size_gain;
                FastVecSub(delta, target, &moby->pos);
                vec_scale_to_length(delta, delta, rocket_route_speed_gp * g_frame_time);
                FastVecAdd(&moby->pos, &moby->pos, delta);
                if (fast_vec_dist(&moby->pos, target) < 0.5f)
                    route->point = next;
                *(VecQuad *)effect = (VecQuad)0;
                effect[0] = random_float_between(-1.0f, 1.0f);
                effect[1] = random_float_between(-1.0f, 1.0f);
                effect[2] = random_float_between(-1.0f, 1.0f);
                *(VecQuad *)accel = *(VecQuad *)effect;
                ClampVectorLength(accel, g_frame_time + g_frame_time);
                life = scale_ticks(random_int_between(30, 45));
                size_gain = random_int_between(40, 70);
                spawn_growing_spark_particle(&moby->pos, accel, 0x6F00AFFF, 255, life, 40, size_gain, 1);
                *(VecQuad *)aux = (VecQuad)0;
                aux[0] = random_float_between(-1.0f, 1.0f);
                aux[1] = random_float_between(-1.0f, 1.0f);
                aux[2] = random_float_between(-1.0f, 1.0f);
                *(VecQuad *)effect = *(VecQuad *)aux;
                ClampVectorLength(effect, g_frame_time + g_frame_time);
                life2 = scale_ticks(random_int_between(60, 120));
                size_gain = random_int_between(100, 150);
                spawn_growing_spark_particle(&moby->pos, effect, 0x1FFFFFFF, 0x4F4F4F, life2, 40, size_gain, 0);
                return;
            } else {
                short *entry = batalia_moby_groups[moby->group];
                long has_shuttle = 0;
                int index;
                Moby *other;
                if (!entry)
                    return;
                index = *(unsigned short *)entry & GROUP_MOBY_NUMBER;
                other = (Moby *)(batalia_mobys + (index << 8));
                {
                    char *special = special_items_base + vars->number + 315; /* = gSpecialItems + number */
                    special[SPECIAL_ROCKET_HIT] = 1;
                }
            linked_object:
                if (other->state < MOBY_GONE - 1 /* it is there */ && other != moby) {
                    unsigned short oclass = other->oclass;
                    if ((unsigned int)(oclass - FIRST_GATE_PIECE_CLASS) < GATE_PIECE_CLASSES) {
                        clear_u64_value(accel);
                        switch ((short)(other->oclass - FIRST_GATE_PIECE_CLASS)) {
                            case 0:
                                *(VecQuad *)aux = (VecQuad)0;
                                aux[0] = -3.331f;
                                aux[1] = 3.331f;
                                aux[2] = 0.275f;
                                qcopy(effect, aux);
                                break;
                            case 1:
                                *(VecQuad *)aux = (VecQuad)0;
                                aux[0] = -6.0f;
                                aux[1] = 6.0f;
                                aux[2] = -1.772f;
                                qcopy(effect, aux);
                                break;
                            case 2:
                                *(VecQuad *)aux = (VecQuad)0;
                                aux[0] = -2.0f;
                                aux[1] = -1.152f;
                                aux[2] = -1.772f;
                                qcopy(effect, aux);
                                break;
                            case 3:
                                *(VecQuad *)aux = (VecQuad)0;
                                aux[2] = 0.975f;
                                qcopy(effect, aux);
                                break;
                            case 4:
                                *(VecQuad *)aux = (VecQuad)0;
                                aux[1] = -1.665f;
                                aux[2] = 0.642f;
                                qcopy(effect, aux);
                                break;
                            case 5:
                                *(VecQuad *)aux = (VecQuad)0;
                                qcopy(effect, aux);
                                break;
                        }
                        if (other->bsphere.w > 1500.0f)
                            DeleteMoby(other);
                        else {
                            float yaw, camera_yaw, min_life, max_life, yaw_diff;
                            float *pivot;
                            FastVecSub(accel, &other->pos, &moby->pos);
                            accel[2] = 0.0f;
                            vec_scale_to_length(accel, accel, g_frame_time * 12.0f);
                            accel[2] = random_float_between(g_frame_time * 8.0f, g_frame_time * 12.0f);
                            other->collision = 0;
                            yaw = fast_atan2(accel[0], accel[1]);
                            camera_yaw =
                                fast_atan2(l08_camera.pos.f[0] - moby->pos.x, l08_camera.pos.f[1] - moby->pos.y);
                            yaw_diff = FastDiffRots(yaw, camera_yaw);
                            pivot = effect;
                            if (yaw_diff < DEG(45)) {
                                min_life = 10.0f;
                                max_life = 20.0f;
                            } else {
                                min_life = 60.0f;
                                max_life = 90.0f;
                            }
                            launch_flying_piece(other, moby, accel, pivot,
                                                truncate_float_to_s32(random_float_between(min_life, max_life)));
                        }
                    } else if ((short)oclass == MOBY_CLASS_SHUTTLE_424) {
                        has_shuttle = 1;
                        clear_u64_value(accel);
                        spawn_explosion(other, accel, &other->pos, 0.0f, 0.0f, 50, 60, 60, 12.0f, 8.0f, 9.0f, 1.0f, -1,
                                        15.0f, 1, 1, -1, 0);
                        DeleteMoby(other);
                    }
                }
                if (*entry++ >= GROUP_GOES_ON) {
                    index = *(unsigned short *)entry & GROUP_MOBY_NUMBER;
                    other = (Moby *)(batalia_mobys + (index << 8));
                    goto linked_object;
                }
                if (has_shuttle)
                    spawn_rocket_explosion_and_debris(moby, vars->debris_cuboid, 30, 1);
                else
                    spawn_rocket_explosion_and_debris(moby, vars->debris_cuboid, 30, 0);
                Moby_PlaySound(2, 0, moby);
                moby->state = ROCKET_EXPLODES;
            }
            return;
        }
        case ROCKET_FLIES_ON:
            step_angle_toward_target(&moby->rot.z, 0, vars->yaw, g_frame_time * DEG(30));
            step_angle_toward_target(&moby->rot.y, 0, -vars->pitch, g_frame_time * DEG(30));
            moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(360));
            BuildSphericalOffset(&vars->info.velocity,
                                 (rocket_configured_heading_speed_base_gp + rocket_configured_heading_speed_base_gp) *
                                     g_frame_time,
                                 moby->rot.z, -moby->rot.y);
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            if (coll_point_query_stub(&moby->pos, 1024, 2, moby, 0) || moby->pos.x < 5.0f || moby->pos.x > 500.0f ||
                moby->pos.y < 5.0f || moby->pos.y > 500.0f || moby->pos.z < 5.0f || moby->pos.z > 500.0f ||
                fast_vec_dist(&g_hero.motion.pos, &moby->pos) < 16.0f)
                moby->state = ROCKET_EXPLODES;
            return;
        case ROCKET_EXPLODES:
            /* not for one that the level placed (assumed) */
            if (batalia_mobys_last < (unsigned int)moby)
                spawn_explosion(moby, &vars->info.velocity, &moby->pos, 0.0f, 0.0f, 15, 10, 10, 3.0f, 2.0f, 9.0f, 1.0f,
                                -1, 15.0f, 1, 1, -1, 0);
            DeleteMoby(moby);
            break;
        default:
            break;
    }
}
LINKER_REMNANT("asm/overlays", func_L08_002DF750);

extern int rocket_color_red_gp SDATA(rocket_color_red_gp);
extern int rocket_color_green_gp SDATA(rocket_color_green_gp);
extern int rocket_color_blue_gp SDATA(rocket_color_blue_gp);
extern float rocket_scale_multiplier_gp SDATA(rocket_scale_multiplier_gp);

/* Makes a rocket that a ship fires at the cannon. pitch and yaw are its place around the cannon. It looks at the
   camera at first.
   KEPT: the second names of two arguments, and the camera read through a pointer that goes back from its place to
   its start.
   Adapted from Lombyte's project (the US decompilation): FUN_L08_002de3e0. */
Moby *spawn_rocket_435_projectile(void *pos, Moby *target, void *velocity, float pitch, float yaw) {
    Moby *moby = CreateMoby(MOBY_CLASS_ROCKET_435);
    GuidedRocketVars *vars;
    float *camera;
    float distance;
    float scale;
    Moby *target_copy = target;
    void *velocity_copy = velocity;
    if (moby != 0) {
        vars = (GuidedRocketVars *)moby->pvars;
        qcopy(&moby->pos, pos);
        camera = batalia_camera_pos;
        distance = vec_distance_xy(camera, &moby->pos);
        camera = (float *)((char *)camera - 320);
        moby->rot.y = -fast_atan2(distance, camera[320 / 4 + 2] - moby->pos.z);
        moby->rot.z = fast_atan2(camera[320 / 4] - moby->pos.x, camera[320 / 4 + 1] - moby->pos.y);
        scale = moby->pclass->scale;
        scale *= rocket_scale_multiplier_gp;
        moby->update_dist = 255;
        moby->visible = 1;
        moby->state = ROCKET_GOES_OUT;
        moby->draw_dist = 255;
        moby->scale = scale;
        set_moby_color(moby, rocket_color_red_gp, rocket_color_green_gp, rocket_color_blue_gp);
        vars->pitch = pitch;
        vars->distance = 70.0f;
        vars->yaw = yaw;
        vars->cannon = target_copy;
        qcopy(&vars->info.velocity, velocity_copy);
        moby_build_matrix(moby);
    }
    return moby;
}
/* Two sizes of rubble (assumed: 784 and 785 are the ones of a wall) */
#define SHUTTLE_DEBRIS_CLASS_A 782
#define SHUTTLE_DEBRIS_CLASS_B 783

/* A big explosion where a rocket hit, and `count` pieces that appear at random places in a cuboid and fly away from
   the rocket. For the shuttle the explosion is smaller and the pieces are others. */
void spawn_rocket_explosion_and_debris(void *rocket, int cuboid, int count, int is_shuttle) {
    Moby *moby = rocket;
    float pos[4];
    float pivot[4];
    float velocity[4];
    GuidedRocketVars *data = (GuidedRocketVars *)moby->pvars;
    int i;

    if (is_shuttle) {
        spawn_explosion(moby, &data->info.velocity, &moby->pos, 0.0f, 0.0f, 30, 20, 20, 6.0f, 4.0f, 9.0f, 1.0f, -1,
                        15.0f, 1, 1, -1, 0);
    } else {
        spawn_explosion(moby, &data->info.velocity, &moby->pos, 0.0f, 0.0f, 45, 30, 30, 10.0f, 6.0f, 9.0f, 1.0f, -1,
                        15.0f, 1, 1, -1, 0);
    }
    for (i = 0; i < count; i++) {
        {
            Moby *piece;
            if (is_shuttle) {
                if (random_integer_below(255) & 1)
                    piece = CreateMoby(SHUTTLE_DEBRIS_CLASS_A);
                else
                    piece = CreateMoby(SHUTTLE_DEBRIS_CLASS_B);
            } else {
                if (random_integer_below(255) & 1)
                    piece = CreateMoby(RUBBLE_CLASS_A);
                else
                    piece = CreateMoby(RUBBLE_CLASS_B);
            }
            /* BUG: no test whether there was room for it, unlike in scatter_bomber_tank_linked_debris. */
            piece->draw_dist = 64;
            piece->visible = 1;
            piece->update_dist = 64;
            piece->spawn_frame = moby->spawn_frame;
            piece->rot.x = random_angle_radians();
            piece->rot.y = random_angle_radians();
            piece->rot.z = random_angle_radians();
            pos[0] = random_float_between(-1.0f, 1.0f);
            pos[1] = random_float_between(-1.0f, 1.0f);
            pos[2] = random_float_between(-1.0f, 1.0f);
            pos[3] = 1.0f;
            transform_vector(pos, pos, BATALIA_CUBOID(cuboid));
            qcopy(&piece->pos, pos);
            clear_u64_value(pivot);
            FastVecSub(velocity, pos, &moby->pos);
            vec_set_length_xy(velocity, velocity, random_float_between(g_frame_time * 12.0f, g_frame_time * 15.0f));
            velocity[2] = random_float_between(g_frame_time * 6.0f, g_frame_time * 18.0f);
            launch_flying_piece(piece, moby, velocity, pivot,
                                truncate_float_to_s32(random_float_between(60.0f, 90.0f)));
        }
    }
}

/* ---- Small fighters ---- */

/* Variables of the small fighters that fly round the level. The level gives path and progress. */
typedef struct SmallFighterVars {
    s32 path; /* 0x00 */
    f32 progress; /* 0x04 on it, in points; the level gives a part of the whole path, 0 to 1 */
    f32 step; /* 0x08 per frame */
    f32 bob; /* 0x0C how far beside its path it flies: up by 0 to 5, or down */
    Vec4A velocity; /* 0x10 per frame, when it falls */
} SmallFighterVars;

/* Moby.state */
enum SmallFighterState { FIGHTER_STARTS = 0, FIGHTER_FLIES = 1, FIGHTER_FALLS = 2 };

extern void spawn_small_fighter_fire(Moby *moby, float *old_pos);
extern float batalia_path_mover_speed SDATA(batalia_path_mover_speed);
extern int hero_current_state;

/* Update of a small fighter: it flies round a path with a trail of fire. One hit makes it explode and fall, and it
   explodes again where it comes down. The skill point is for a hit from the cannon.
   KEPT: the first fast_vec_dist whose result is not used, and constants in variables. */
void small_fighter_update(Moby *moby) {
    float old_pos[4];
    float step[4];
    SmallFighterVars *vars = (SmallFighterVars *)moby->pvars;
    Vec4f *pos = &moby->pos;
    LevelPath *path;
    qcopy(old_pos, pos);
    path = BATALIA_PATH(vars->path);
    switch (moby->state) {
        case FIGHTER_STARTS:
            if (vars->path == -1) {
                DeleteMoby(moby);
                return;
            }
            {
                float length = fast_vec_dist(&path->points[0], &path->points[1]);
                fast_vec_dist(&path->points[0], &path->points[path->count - 1]);
                vars->step = batalia_path_mover_speed * g_frame_time / length;
                vars->progress = vars->progress * (float)path->count;
                vars->bob = randf_sym(0.0f, 5.0f);
            }
            moby->state = FIGHTER_FLIES;
            moby->update_dist = 255;
            /* fall through */
        case FIGHTER_FLIES: {
            float count;
            sample_camera_path(path, 1, &moby->pos, &moby->rot.x, 0, vars->progress);
            moby->rot.y = moby->rot.y * 0.5f;
            moby->pos.z = moby->pos.z + vars->bob;
            vars->progress = vars->progress + vars->step;
            count = (float)path->count;
            if (count < vars->progress) {
                vars->progress = vars->progress - count;
            }
            break;
        }
        case FIGHTER_FALLS: {
            float gravity = 15.0f;
            float floor_z = 10.0f;
            float roll;
            float spin;
            Vec4A *velocity = &vars->velocity;
            spin = g_frame_time * DEG(420);
            vars->velocity.z = vars->velocity.z - g_frame_time_sq * gravity;
            /* BUG: the new angle is added to the old one, so the spin gets faster and faster. */
            roll = FastAddRots(moby->rot.x, spin);
            moby->rot.x = moby->rot.x + roll;
            moby->rot.y = -fast_atan2(vector_length_xy(velocity), vars->velocity.z);
            FastVecAdd(pos, pos, velocity);
            if (moby->pos.z < floor_z) {
                DeleteMoby(moby);
                return;
            }
            if (coll_sphere(1.25f, pos, 0, moby)) {
                spawn_explosion(moby, velocity, pos, 0.0f, 0.0f, 20, 40, 16, floor_z, 5.0f, 9.0f, 1.0f, -1, gravity, 1,
                                1, -1, 0);
                DeleteMoby(moby);
                return;
            }
            break;
        }
        default:
            break;
    }
    /* No collisions near the edge of the level. */
    if (moby->pos.x < 4.0f || moby->pos.y < 4.0f || moby->pos.z < 4.0f) {
        moby->collision = 0;
    } else {
        moby->collision = moby->pclass->collision;
    }
    if (MobyGetHitMessage(moby, HIT_FROM_MOBY, 0) != 0 && moby->state != FIGHTER_FALLS) {
        if (hero_current_state == HERO_STATE_RIDE && gSkillPoints[SKILL_POINT_FIGHTER] == 0) {
            gSkillPoints[SKILL_POINT_FIGHTER] = 1;
            allocate_voice_for_bank_entry(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        FastVecSub(step, &moby->pos, old_pos);
        qcopy(&vars->velocity, step);
        vars->velocity.z = vars->velocity.z + (g_frame_time + g_frame_time);
        spawn_explosion(moby, step, &moby->pos, 0.0f, 0.0f, 20, 40, 16, 10.0f, 5.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1, -1,
                        0);
        moby->state = FIGHTER_FALLS;
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (moby->visible != 0) {
        spawn_small_fighter_fire(moby, old_pos);
    }
}


extern float moby_motion_spark_first_displacement_scale_gp SDATA(moby_motion_spark_first_displacement_scale_gp);
extern float moby_motion_spark_second_displacement_scale_gp SDATA(moby_motion_spark_second_displacement_scale_gp);
extern float moby_motion_spark_jitter_magnitude_range_end_gp SDATA(moby_motion_spark_jitter_magnitude_range_end_gp);
extern int moby_motion_spark_frame_count_random_span_gp SDATA(moby_motion_spark_frame_count_random_span_gp);
extern int moby_motion_spark_second_frame_count_base_gp SDATA(moby_motion_spark_second_frame_count_base_gp);
extern int moby_motion_spark_third_frame_count_base_gp SDATA(moby_motion_spark_third_frame_count_base_gp);
extern float moby_motion_spark_frame_count_variation_extent_gp SDATA(moby_motion_spark_frame_count_variation_extent_gp);
extern float moby_motion_spark_first_vector_w_range_start_gp SDATA(moby_motion_spark_first_vector_w_range_start_gp);
extern float moby_motion_spark_first_vector_w_range_end_gp SDATA(moby_motion_spark_first_vector_w_range_end_gp);
extern float moby_motion_spark_second_vector_w_range_start_gp SDATA(moby_motion_spark_second_vector_w_range_start_gp);
extern float moby_motion_spark_second_vector_w_range_end_gp SDATA(moby_motion_spark_second_vector_w_range_end_gp);
extern int moby_motion_spark_initial_color_start_gp SDATA(moby_motion_spark_initial_color_start_gp);
extern int moby_motion_spark_initial_color_end_gp SDATA(moby_motion_spark_initial_color_end_gp);
extern int moby_motion_spark_second_color_start_gp SDATA(moby_motion_spark_second_color_start_gp);
extern int moby_motion_spark_second_color_end_gp SDATA(moby_motion_spark_second_color_end_gp);

/* The fire behind a small fighter: one particle from its engine, which goes on with a part of the speed of the
   fighter. The colours, sizes and times are random within the ranges above. */
void spawn_small_fighter_fire(Moby *moby, float *old_pos) {
    float velocity_start[4];
    float velocity_end[4];
    float step[4];
    float jitter[4];
    float pos[4];
    float engine[4];
    int color_start, color_end, in_ticks, mid_ticks, out_ticks;
    Particle *fire;
    FastVecSub(step, &moby->pos, old_pos);
    *(VecQuad *)engine = 0;
    engine[0] = -2.3f;
    engine[2] = 0.3f;
    transform_vector_by_basis(pos, engine, &moby->rot_row0);
    FastVecAdd(pos, pos, &moby->pos);
    FastVecScale(velocity_start, step, moby_motion_spark_first_displacement_scale_gp);
    FastVecScale(velocity_end, step, moby_motion_spark_second_displacement_scale_gp);
    random_vector(jitter, 0.0f, moby_motion_spark_jitter_magnitude_range_end_gp * g_frame_time);
    FastVecAdd(velocity_end, velocity_end, jitter);
    velocity_start[3] = random_float_between(moby_motion_spark_first_vector_w_range_start_gp,
                                             moby_motion_spark_first_vector_w_range_end_gp);
    velocity_end[3] = random_float_between(moby_motion_spark_second_vector_w_range_start_gp,
                                           moby_motion_spark_second_vector_w_range_end_gp);
    color_start = FastTweenColor(moby_motion_spark_initial_color_start_gp, moby_motion_spark_initial_color_end_gp,
                                 random_float_between(0.0f, 1.0f));
    color_end = FastTweenColor(moby_motion_spark_second_color_start_gp, moby_motion_spark_second_color_end_gp,
                               random_float_between(0.0f, 1.0f));
    in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
        (float)moby_motion_spark_frame_count_random_span_gp * random_float_between(0.0f, 1.0f) + 1.0f));
    mid_ticks = truncate_float_to_s32(
        scale_by_frame_scale_sq((float)moby_motion_spark_second_frame_count_base_gp *
                                (random_float_between(-moby_motion_spark_frame_count_variation_extent_gp,
                                                      moby_motion_spark_frame_count_variation_extent_gp) +
                                 1.0f)));
    out_ticks = truncate_float_to_s32(
        scale_by_frame_scale_sq((float)moby_motion_spark_third_frame_count_base_gp *
                                (random_float_between(-moby_motion_spark_frame_count_variation_extent_gp,
                                                      moby_motion_spark_frame_count_variation_extent_gp) +
                                 1.0f)));
    fire =
        PartType02Spawn(pos, velocity_start, velocity_end, color_start, color_end, in_ticks, mid_ticks, out_ticks, -1);
    if (fire != 0) {
        fire->draw_range = truncate_float_to_s32(8.0f) - 112;
    }
}
