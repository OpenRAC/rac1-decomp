/* Orxon (level 10), the second of two files: the toxic crabs (MOBY_CLASS_TOXIC_CRAB), the Blarg saucers (1229), the
   machine that sells more health (1326), the Helpdesk hints (1344), the gun that ten Gadgebots start (1346), two
   gates (1421, 1424), vents, sparks and drips (1240, 1544) and two sorts of breakable things (1855, 1856). The other
   file is platforms_doors_and_bombthrower.c. The page docs/game/orxon.md tells how they work together.
   Starts at 0x002E30F8 (was vendor_002E30F8.c).

   In this file, in order:
     Toxic crabs: toxic_crab_update
     Blarg saucers: BlargShipUpdate
     Vents: directional_particle_emitter_update
     The machine that sells health: nanotech_text
     Hints: help_hints_update_l10
     The gun: gun_update
     The gates between the two parts: gate_1_update
     Sparks, drips and smoke: configurable_particle_emitter_update
     Small things: infobot_sparks_update_l10 */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "structs/records.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/radial_particle_burst.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "asm_functions/shared_levels.h"
#include "data/level_10.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/ground_type.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "game/system/memcard.h"
#include "game/render/partupd.h"
#include "overlays/shared/spawner_and_chase_enemies.h"
#include "overlays/shared/gadgebot_containers_and_frog.h"
#include "overlays/l10_orxon/platforms_doors_and_bombthrower.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "structs/pad.h"
#include "structs/moby_anim.h"
#include "enums/skill_point.h"
#include "enums/special_item.h"
#include "pvars/camera_trigger.h"
#include "pvars/morphoray.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/help.h"
#include "structs/usage_stats.h"
#include "structs/cutscene.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "enums/help_record.h"
#include "overlays/shared/frame_counts.h"

extern unsigned char gSkillPoints[];
extern unsigned char gSpecialItems[];
extern Hero g_hero;
extern MoveUsage help_records[];

extern int level_moby_killed[][64];
extern int pad0_pressed;

/* ---- Toxic crabs ---- */

/* Vars of a toxic crab */
typedef struct ToxicCrabVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade color_fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    MobyWalk walk; /* 0x0D0 */
    TargetLock lock; /* 0x120 */
    Vec4 home; /* 0x170 w is the yaw there */
    u8 pad_180[16];
    f32 turn_velocity; /* 0x190 */
    f32 random_angle; /* 0x194 up to random_degrees to either side, new for each chase; nothing here reads it */
    f32 random_degrees; /* 0x198 30 in the level */
    u8 pad_19C[4];
    f32 sight_now; /* 0x1A0 how far from its home a target may be */
    f32 speed; /* 0x1A4 per second */
    s32 wait_timer; /* 0x1A8 frames */
    s32 taunted_timer; /* 0x1AC frames for which it sees farther, after a Taunter */
    s32 area_path; /* 0x1B0 it only sees a target inside this path, place in orxon_paths */
    s32 stands; /* 0x1B4 it does not sleep, but stands there */
    s32 longest_wait; /* 0x1B8 frames before it starts to chase */
    s32 energy_sphere; /* 0x1BC its group wakes when this moby is gone: place in orxon_mobys, -1 none */
    Vec4 last_pos; /* 0x1C0 where it was a moment ago, to see whether it gets on */
    u8 pad_1D0[4];
    s32 lost_frames; /* 0x1D4 for so long it has had no target */
    s32 is_blocked; /* 0x1D8 */
    s32 not_for_clank; /* 0x1DC it is deleted while the player is Clank */
    u8 pad_1E0[208];
    Manip manip; /* 0x2B0 */
} ToxicCrabVars;

/* Moby.state of a toxic crab */
enum ToxicCrabState {
    CRAB_STARTS = 0,
    CRAB_SLEEPS = 1,
    CRAB_WAKES = 2,
    CRAB_LOOKS = 3, /* turns to the target */
    CRAB_WAITS = 4,
    CRAB_CHASES = 5,
    CRAB_STOPS = 6, /* the level is in its way */
    CRAB_STRIKES = 7,
    CRAB_GOES_HOME = 8,
    CRAB_STEPS_BACK = 9, /* nothing here sets it */
    CRAB_IS_THROWN = 10,
    CRAB_BURSTS = 11,
    CRAB_FALLS = 12
};

/* Its animations */
enum ToxicCrabAnim {
    CRAB_ANIM_SLEEP = 0,
    CRAB_ANIM_STAND = 1,
    CRAB_ANIM_WAKE = 2,
    CRAB_ANIM_CHASE = 3,
    CRAB_ANIM_WALK = 4,
    CRAB_ANIM_STRIKE_A = 6, /* with one claw */
    CRAB_ANIM_STRIKE_B = 7, /* and with the other */
    CRAB_ANIM_THROWN = 9,
    CRAB_ANIM_DIE = 13,
    CRAB_ANIM_FALL = 14
};

#define CRAB_HEALTH 5
/* How far from its target it stands, and from how far it strikes: nearer to a Gadgebot, but
   the functions that look for a target never return one */
#define CRAB_PLACE(target) ((target)->oclass == MOBY_CLASS_GADGEBOT_857 ? 2.0f : 3.57f)
#define CRAB_REACH(target) ((target)->oclass == MOBY_CLASS_GADGEBOT_857 ? 2.45f : 4.02f)
/* How far it goes from its home */
#define CRAB_RANGE(vehicle_mode) ((vehicle_mode) == HERO_AS_CLANK ? 1.0f : 30.0f)
#define OCLASS_FORCE_FIELD 794
#define IS_OUTSIDE(v) (v[0] < 2.0f || 1021.0f < v[0] || v[1] < 2.0f || 1021.0f < v[1] || v[2] < 2.0f || 1021.0f < v[2])
#define BLEND_TO(moby, anim, frame, ticks)                                   \
    if ((moby)->next_seq != (anim)) {                                        \
        MobyBlendAnimation((void *)(moby), anim, frame, scale_ticks(ticks)); \
    }

extern Moby *orxon_mobys MACRO_ADDR;
extern LevelPath *orxon_paths[];
extern unsigned char hero_vehicle_mode NOT_SDA;
extern unsigned char saved_mission_state[] NOT_SDA;
extern int g_current_level_index MACRO_ADDR;
#define GROUND_HIT ((CollisionHit *)orxon_coll_hit)
/* KEPT: &mobys[place], but the code works out the place before the address. */
#define MOBY_AT(mobys, place) ((Moby *)((int)((place) * sizeof(Moby)) + (int)(mobys)))
#define KILLED_WORD(id) (*(int *)((char *)&level_moby_killed + (((short)(id) >> 5) * 4 + (g_current_level_index << 8))))
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int orxon_frame_count MACRO_ADDR;
extern float orxon_zero_vec[] MACRO_ADDR;

extern char orxon_camera_pos[];
extern float l10_toxic_crab_size_scale SDATA(l10_toxic_crab_size_scale),
    toxic_crab_death_knockback_gravity_gp SDATA(toxic_crab_death_knockback_gravity_gp),
    toxic_crab_obstacle_pause_distance_gp SDATA(toxic_crab_obstacle_pause_distance_gp),
    toxic_crab_aggro_radius SDATA(toxic_crab_aggro_radius),
    toxic_crab_back_away_distance_limit_gp SDATA(toxic_crab_back_away_distance_limit_gp),
    toxic_crab_pursuit_heading_threshold_degrees_gp SDATA(toxic_crab_pursuit_heading_threshold_degrees_gp);

extern void update_toxic_crab_hit_reactions_and_targeting(void *);
extern void emit_moby_particles(void *);

extern s32 truncate_float_to_s32(f32);

extern float compute_toxic_crab_group_approach_angle(Moby *moby);

/* A toxic crab. It sleeps until something wakes its group: a hit, a Screamer, the end of an energy sphere, or the hero
   who touches it. Then it chases its target (the hero, a Decoy or a chicken of the Morph-o-Ray) up to 30 from its home,
   and strikes with one of its claws. When level geometry is in its way it stops for a second. The crabs of a group come
   from different sides. It dies when it falls off an edge. */
void toxic_crab_update(Moby *m) {
    int see = 0;
    ToxicCrabVars *vars = (ToxicCrabVars *)m->pvars;
    Moby *target;
    float from[4];
    float to[4];

    update_toxic_crab_hit_reactions_and_targeting(m);
    target = vars->lock.moby;
    m->scale = m->pclass->scale * l10_toxic_crab_size_scale;
    apply_big_head_cheat(m, 2, &vars->manip, 2.5f);
    *(VecQuad *)from = *(VecQuad *)&m->pos;
    from[2] += 1.0f;
    *(VecQuad *)to = *(VecQuad *)&target->pos;
    to[2] += 1.0f;
    /* It sees a target within 15 with no level in between, at its own height or while the hero is on a crate. */
    if (fast_vec_dist(from, to) < 15.0f && !IS_OUTSIDE(from) && !IS_OUTSIDE(to)) {
        see = coll_line(from, to, COLL_NO_SHAPES, m, 0) == 0;
    }
    if (!see ||
        (!(absolute_float(target->pos.z - m->pos.z) < 1.0f) && is_crate_moby(*(int *)&g_hero.ground_moby) == 0)) {
        see = 0;
    }
    switch (m->state) {
        /* Once: its values. An energy sphere that is already gone does not count. Then it sleeps. */
        case CRAB_STARTS:
            if (vars->not_for_clank != 0 && hero_vehicle_mode == HERO_AS_CLANK) {
                DeleteMoby(m);
                return;
            }
            vars->info.aim_height = 0.5f;
            vars->info.max_health = CRAB_HEALTH;
            vars->info.wrench_sound = 1;
            vars->info.health = (float)CRAB_HEALTH;
            vars->info.weight = 3;
            vars->info.look_range = truncate_float_to_s32(10.0f);
            vars->info.look_height = truncate_float_to_s32(16.0f);
            m->flags |= MOBY_IS_TARGET | MOBY_TAKES_HITS;
            qcopy(&vars->home, &m->pos);
            vars->home.f[3] = m->rot.z;
            MoveCtl_Init(&vars->walk);
            {
                float k = l10_toxic_crab_size_scale * 1024.0f;
                float s;
                float e;
                int r;
                vars->walk.max_step_up = 0.5f;
                vars->walk.max_step_down = 2.0f;
                r = truncate_float_to_s32(k);
                s = vars->speed * g_frame_time;
                e = l10_toxic_crab_size_scale;
                vars->walk.radius = r;
                vars->walk.height = e;
                vars->walk.max_speed = s;
            }
            if (vars->energy_sphere != -1) {
                Moby *mobys = orxon_mobys;
                Moby *p = (Moby *)((char *)mobys + vars->energy_sphere * sizeof(Moby));
                if (p == 0 || p->state == MOBY_FREE || p->state == MOBY_DELETED ||
                    (((KILLED_WORD(p->save_id) >> (p->save_id & 0x1F)) & 1) &&
                     saved_mission_state[p->mission + (g_current_level_index << 4)] == MISSION_DONE)) {
                    vars->energy_sphere = -1;
                }
            }
            m->state = CRAB_SLEEPS;
            if (m->next_seq != CRAB_ANIM_SLEEP) {
                MobyBlendAnimation(m, CRAB_ANIM_SLEEP, 0, 0);
            }
            vars->sight_now = toxic_crab_aggro_radius;
            break;
        /* Sleeps until the energy sphere is gone, it has a target or it is one that stands. Then it wakes its whole
           group. */
        case CRAB_SLEEPS:
            MobySpringTurn(m, vars->home.f[3], &vars->turn_velocity, 0.02f, 0.3f, g_frame_time * DEG(360));
            if (vars->energy_sphere != -1) {
                Moby *mobys = orxon_mobys;
                Moby *p = (Moby *)((char *)mobys + vars->energy_sphere * sizeof(Moby));
                if (p == 0 || p->state == MOBY_FREE || p->state == MOBY_DELETED ||
                    ((KILLED_WORD(p->save_id) >> (p->save_id & 0x1F)) & 1)) {
                    m->state = CRAB_WAKES;
                    vars->wait_timer = scale_ticks(1);
                    if (m->group != MOBY_NO_GROUP) {
                        activate_waiting_moby_group_members(m);
                    }
                }
            }
            if (vars->lock.result != LOCK_NONE || vars->stands != 0) {
                m->state = CRAB_WAKES;
                vars->wait_timer = scale_ticks(1);
                if (m->group != MOBY_NO_GROUP) {
                    activate_waiting_moby_group_members(m);
                }
            }
            break;
        /* Waits a moment, a different one for each, and gets up. Chases when the hero is near, else it looks around. */
        case CRAB_WAKES:
            if (m->next_seq == CRAB_ANIM_SLEEP) {
                if (vars->wait_timer == 0) {
                    vars->wait_timer = truncate_float_to_s32(scale_frames(random_float_between(0.0f, 20.0f)));
                } else if (fast_dec_timer(&vars->wait_timer)) {
                    if (vars->stands != 0) {
                        BLEND_TO(m, CRAB_ANIM_STAND, 0, 10);
                    } else {
                        BLEND_TO(m, CRAB_ANIM_WAKE, 0, 10);
                    }
                }
            } else if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < toxic_crab_aggro_radius) {
                    float x;
                    m->state = CRAB_CHASES;
                    vars->is_blocked = 0;
                    qcopy(&vars->last_pos, &m->pos);
                    vars->walk.max_speed = 0.0f;
                    x = vars->random_degrees * DEG_TO_RAD;
                    vars->random_angle = random_float_between(x, -x);
                    BLEND_TO(m, CRAB_ANIM_CHASE, 0, 5);
                } else {
                    m->state = CRAB_LOOKS;
                    BLEND_TO(m, CRAB_ANIM_STAND, 0, 10);
                }
            }
            break;
        /* Turns until it has a target. */
        case CRAB_LOOKS: {
            float ang = fast_atan2(vars->lock.pos.f[0] - m->pos.x, vars->lock.pos.f[1] - m->pos.y);
            MobySpringTurn(m, ang, &vars->turn_velocity, 0.02f, 0.3f, g_frame_time * DEG(360));
            if (vars->lock.result != LOCK_NONE) {
                m->state = CRAB_WAITS;
                vars->wait_timer = truncate_float_to_s32(random_float_between(0.0f, (float)vars->longest_wait));
            }
            break;
        }
        /* Waits up to longest_wait, then chases. */
        case CRAB_WAITS:
            if (fast_dec_timer(&vars->wait_timer)) {
                float x;
                m->state = CRAB_CHASES;
                vars->is_blocked = 0;
                qcopy(&vars->last_pos, &m->pos);
                vars->walk.max_speed = 0.0f;
                x = vars->random_degrees * DEG_TO_RAD;
                vars->random_angle = random_float_between(x, -x);
                BLEND_TO(m, CRAB_ANIM_CHASE, 0, 5);
            }
            break;
        /* Goes to its place beside the target and strikes when it is near enough. It stops when it does not get on,
           and goes home when it is too far from there or has no target. While the hero is Clank it only turns. */
        case CRAB_CHASES: {
            {
                float dir[4];
                float out[4];
                float old[4];
                float v[4];
                float dist;
                float ang;
                float diff;
                float aim;

                dist = fast_vec_dist(&m->pos, &target->pos);
                if (dist > CRAB_PLACE(target)) {
                    ApproachValue(&vars->walk.max_speed, vars->speed * g_frame_time, g_frame_time_sq * 8.0f);
                } else {
                    ApproachValue(&vars->walk.max_speed, vars->speed * g_frame_time * 0.3f, g_frame_time_sq * 20.0f);
                }
                *(VecQuad *)old = *(VecQuad *)&m->pos;
                if (see && absolute_float(dist - CRAB_PLACE(target)) < 0.35f) {
                    ApproachValue(&vars->walk.max_speed, 0.0f, g_frame_time_sq * 30.0f);
                } else if (vars->is_blocked != 0) {
                    ApproachValue(&vars->walk.max_speed, 0.0f, g_frame_time_sq * 10.0f);
                }
                ang = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
                diff = FastDiffRots(ang, m->rot.z);
                if (DEG(50) < diff) {
                    float lim = vars->speed * g_frame_time * 0.25f;
                    if (lim < vars->walk.max_speed) {
                        vars->walk.max_speed = lim;
                    }
                }
                if (toxic_crab_pursuit_heading_threshold_degrees_gp * DEG_TO_RAD < diff || vars->is_blocked == 0) {
                    MobySpringTurn(m, ang, &vars->turn_velocity, 0.02f, 0.3f, g_frame_time * DEG(360));
                }
                aim = compute_toxic_crab_group_approach_angle(m);
                v[0] = FastCos(aim) * CRAB_PLACE(target);
                v[1] = FastSin(aim) * CRAB_PLACE(target);
                v[2] = 0.0f;
                FastVecAdd(v, v, &target->pos);
                if (g_hero.vehicle_mode != HERO_AS_CLANK) {
                    float rot = m->rot.z;
                    int r;
                    m->rot.z = fast_atan2(v[0] - m->pos.x, v[1] - m->pos.y);
                    dir[0] = FastCos(m->rot.z) * 2.0f;
                    dir[1] = FastSin(m->rot.z) * 2.0f;
                    dir[2] = 0.0f;
                    clear_vector(out);
                    {
                        float from2[4];
                        float to2[4];
                        *(VecQuad *)from2 = *(VecQuad *)&m->pos;
                        from2[2] += 1.0f;
                        *(VecQuad *)to2 = *(VecQuad *)&target->pos;
                        to2[2] += 1.0f;
                        if (coll_line(from2, to2, COLL_NO_SHAPES, m, 0)) {
                            CollisionHit *in_way = GROUND_HIT;
                            if ((*(Moby **)&in_way->moby == 0 ||
                                 (*(Moby **)&in_way->moby)->oclass != OCLASS_FORCE_FIELD) &&
                                fast_vec_dist(from2, &in_way->point) < toxic_crab_obstacle_pause_distance_gp) {
                                m->state = CRAB_STOPS;
                                vars->wait_timer = scale_ticks(60);
                                BLEND_TO(m, CRAB_ANIM_STAND, 0, 7);
                            }
                        }
                    }
                    r = MobySteerToward(m, &vars->walk, dir, out, 1.0f);
                    m->rot.z = rot;
                    if (r & 3) {
                        if (vec_distance_xy(&m->pos, old) < vars->walk.max_speed * 0.25f) {
                            vars->is_blocked = 1;
                        } else {
                            vars->is_blocked = 0;
                        }
                        if (orxon_frame_count % 7 == 0 && vars->wait_timer == 0) {
                            if (vec_distance_xy(&vars->last_pos, &m->pos) < vars->walk.max_speed &&
                                diff <= toxic_crab_pursuit_heading_threshold_degrees_gp * DEG_TO_RAD) {
                                m->state = CRAB_STOPS;
                                vars->wait_timer = scale_ticks(60);
                                BLEND_TO(m, CRAB_ANIM_STAND, 0, 7);
                            } else if (m->next_seq == CRAB_ANIM_STAND) {
                                MobyBlendAnimation(m, CRAB_ANIM_CHASE, 0, scale_ticks(7));
                            }
                            qcopy(&vars->last_pos, &m->pos);
                        }
                    } else {
                        vars->is_blocked = 0;
                    }
                    if (m->state == CRAB_CHASES && fast_dec_timer(&vars->wait_timer) && 0.0f < vars->walk.max_speed &&
                        vars->is_blocked == 0 && m->next_seq == CRAB_ANIM_STAND) {
                        MobyBlendAnimation(m, CRAB_ANIM_CHASE, 0, scale_ticks(7));
                    }
                } else {
                    if (absolute_float(vars->turn_velocity) > g_frame_time * DEG(5)) {
                        BLEND_TO(m, CRAB_ANIM_CHASE, 0, 7);
                    } else {
                        BLEND_TO(m, CRAB_ANIM_STAND, 0, 7);
                    }
                }
                m->anim_speed = 1.2f;
                {
                    float home = fast_vec_dist(&m->pos, &vars->home);
                    if (CRAB_RANGE(g_hero.vehicle_mode) < home || vars->lock.result == LOCK_NONE) {
                        m->state = CRAB_GOES_HOME;
                        MobyBlendAnimation(m, CRAB_ANIM_WALK, 0, scale_ticks(12));
                    } else if (vec_distance_xy(&m->pos, &target->pos) < CRAB_REACH(target)) {
                        if (g_hero.invulnerable_frames < scale_ticks(10) && diff < DEG(20) && see) {
                            int anim = CRAB_ANIM_STRIKE_B;
                            if (random_integer_below(100) & 1) {
                                anim = CRAB_ANIM_STRIKE_A;
                            }
                            m->state = CRAB_STRIKES;
                            MobyBlendAnimation(m, anim, 0, scale_ticks(7));
                        }
                    }
                }
            }
            break;
        }
        /* Stands for a second, then chases again if the way is free. It strikes or goes home as when it chases. */
        case CRAB_STOPS: {
            float diff;

            diff = FastDiffRots(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), m->rot.z);
            if (DEG(50) < diff) {
                float lim = vars->speed * g_frame_time * 0.25f;
                if (lim < vars->walk.max_speed) {
                    vars->walk.max_speed = lim;
                }
            }
            if (fast_dec_timer(&vars->wait_timer) ||
                toxic_crab_pursuit_heading_threshold_degrees_gp * DEG_TO_RAD < diff) {
                float from2[4];
                float to2[4];
                int ok = 1;
                *(VecQuad *)from2 = *(VecQuad *)&m->pos;
                from2[2] += 1.0f;
                *(VecQuad *)to2 = *(VecQuad *)&target->pos;
                to2[2] += 1.0f;
                if (coll_line(from2, to2, COLL_NO_SHAPES, m, 0)) {
                    CollisionHit *in_way = GROUND_HIT;
                    if ((*(Moby **)&in_way->moby == 0 || (*(Moby **)&in_way->moby)->oclass != OCLASS_FORCE_FIELD) &&
                        fast_vec_dist(from2, &in_way->point) < toxic_crab_obstacle_pause_distance_gp) {
                        ok = 0;
                    }
                }
                if (ok) {
                    m->state = CRAB_CHASES;
                    vars->is_blocked = 0;
                    qcopy(&vars->last_pos, &m->pos);
                    vars->walk.max_speed = 0.0f;
                    vars->wait_timer = scale_ticks(15);
                }
            }
            {
                float home = fast_vec_dist(&m->pos, &vars->home);
                if (CRAB_RANGE(g_hero.vehicle_mode) < home || vars->lock.result == LOCK_NONE) {
                    m->state = CRAB_GOES_HOME;
                    MobyBlendAnimation(m, CRAB_ANIM_WALK, 0, scale_ticks(12));
                } else if (vec_distance_xy(&m->pos, &target->pos) < CRAB_REACH(target)) {
                    if (g_hero.invulnerable_frames < scale_ticks(10) &&
                        diff < toxic_crab_pursuit_heading_threshold_degrees_gp * DEG_TO_RAD && see) {
                        int anim = CRAB_ANIM_STRIKE_B;
                        if (random_integer_below(100) & 1) {
                            anim = CRAB_ANIM_STRIKE_A;
                        }
                        m->state = CRAB_STRIKES;
                        MobyBlendAnimation(m, anim, 0, scale_ticks(7));
                    }
                }
            }
        }
            /* Runs on into the next case. */
        case CRAB_STRIKES: {
            float fr;
            float ang;

            fr = get_moby_anim_frame(m);
            ang = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            MobySpringTurn(m, ang, &vars->turn_velocity, 0.03f, 0.3f, g_frame_time * DEG(360));
            if (m->next_seq >= CRAB_ANIM_STRIKE_A && m->next_seq <= CRAB_ANIM_STRIKE_B && 4.0f <= fr && fr <= 7.0f) {
                HitInfo hit;
                float v[4];
                float pos[4];
                *(VecQuad *)pos = *(VecQuad *)&m->pos;
                pos[2] += 0.25f;
                hit.source = m;
                hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
                hit.damage = 3.1f;
                hit.has_push = 1;
                hit.push.f[0] = FastCos(m->rot.z);
                hit.push.f[1] = FastSin(m->rot.z);
                hit.push.f[2] = 1.0f;
                hit.push.f[3] = HIT_PUSH_MARK;
                hit.kind = HIT_KIND_WRENCH;
                hit.strength = 1;
                hit.source_class = (*(unsigned short *)&m->oclass);
                if (m->next_seq == CRAB_ANIM_STRIKE_A) {
                    moby_point_position(m, 0, v);
                    coll_sphere_mobys(v, 0.75f, 0, m, &hit);
                    v[2] += 0.5f;
                    coll_sphere_mobys(v, 0.75f, 0, m, &hit);
                    coll_line(pos, v, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, m, &hit);
                } else {
                    moby_point_position(m, 1, v);
                    coll_sphere_mobys(v, 0.75f, 0, m, &hit);
                    v[2] += 0.5f;
                    coll_sphere_mobys(v, 0.75f, 0, m, &hit);
                    coll_line(pos, v, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, m, &hit);
                }
            } else if (m->next_seq >= CRAB_ANIM_STRIKE_A && m->next_seq <= CRAB_ANIM_STRIKE_B &&
                       (m->anim_flags & MOBY_ANIM_LOOPED)) {
                float home = fast_vec_dist(&m->pos, &vars->home);
                if (CRAB_RANGE(hero_vehicle_mode) < home || vars->lock.result == LOCK_NONE) {
                    m->state = CRAB_GOES_HOME;
                    MobyBlendAnimation(m, CRAB_ANIM_WALK, 0, scale_ticks(12));
                } else {
                    m->state = CRAB_CHASES;
                    vars->is_blocked = 0;
                    qcopy(&vars->last_pos, &m->pos);
                    vars->walk.max_speed = 0.0f;
                    BLEND_TO(m, CRAB_ANIM_CHASE, 0, 7);
                }
            }
            break;
        }
        /* Goes backwards until the time is over or it is far enough away, then strikes. */
        case CRAB_STEPS_BACK: {
            {
                float dir[4];
                float out[4];
                float rot;
                float ang;

                ApproachValue(&vars->walk.max_speed, vars->speed * 3.0f * g_frame_time, g_frame_time_sq * 20.0f);
                ang = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
                MobySpringTurn(m, ang, &vars->turn_velocity, 0.02f, 0.3f, g_frame_time * DEG(360));
                rot = m->rot.z;
                m->rot.z = FastAddRots(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), 3.14159f);
                dir[0] = FastCos(m->rot.z) * 2.0f;
                dir[1] = FastSin(m->rot.z) * 2.0f;
                dir[2] = 0.0f;
                MobySteerToward(m, &vars->walk, dir, out, 1.0f);
                m->rot.z = rot;
                if (see) {
                    if (fast_dec_timer(&vars->wait_timer) ||
                        toxic_crab_back_away_distance_limit_gp < fast_vec_dist(&m->pos, &target->pos)) {
                        int anim;
                        m->state = CRAB_STRIKES;
                        vars->walk.max_speed = g_frame_time * 5.0f;
                        anim = CRAB_ANIM_STRIKE_B;
                        if (random_integer_below(100) & 1) {
                            anim = CRAB_ANIM_STRIKE_A;
                        }
                        MobyBlendAnimation(m, anim, 0, scale_ticks(6));
                    }
                }
            }
            break;
        }
        /* Walks home and looks around there. Chases again when it gets a target. */
        case CRAB_GOES_HOME: {
            {
                float dir[4];
                float out[4];
                float ang;

                ApproachValue(&vars->walk.max_speed, vars->speed * g_frame_time, g_frame_time_sq * 5.0f);
                ang = fast_atan2(vars->home.f[0] - m->pos.x, vars->home.f[1] - m->pos.y);
                MobySpringTurn(m, ang, &vars->turn_velocity, 0.02f, 0.3f, g_frame_time * DEG(360));
                if (DEG(50) < FastDiffRots(ang, m->rot.z)) {
                    float lim = vars->speed * g_frame_time * 0.25f;
                    if (lim < vars->walk.max_speed) {
                        vars->walk.max_speed = lim;
                    }
                }
                dir[0] = FastCos(m->rot.z) * 2.0f;
                dir[1] = FastSin(m->rot.z) * 2.0f;
                dir[2] = 0.0f;
                MobySteerToward(m, &vars->walk, dir, out, 1.0f);
                if (fast_vec_dist(&m->pos, &vars->home) < 1.0f) {
                    m->state = CRAB_LOOKS;
                    BLEND_TO(m, CRAB_ANIM_STAND, 0, 20);
                } else if (vars->lock.result != LOCK_NONE) {
                    m->state = CRAB_CHASES;
                    vars->is_blocked = 0;
                    qcopy(&vars->last_pos, &m->pos);
                    vars->walk.max_speed = 0.0f;
                    BLEND_TO(m, CRAB_ANIM_CHASE, 0, 7);
                }
            }
            break;
        }
        /* Thrown by a hit that did not kill. It strikes when it lands, and falls when it is below its home. */
        case CRAB_IS_THROWN:
            if (step_moby_motion(m, &vars->knock) & (KNOCK_HIT_GROUND | KNOCK_ANIM_ENDED)) {
                int anim;
                m->state = CRAB_STRIKES;
                vars->walk.max_speed = g_frame_time * 5.0f;
                anim = CRAB_ANIM_STRIKE_B;
                if (random_integer_below(100) & 1) {
                    anim = CRAB_ANIM_STRIKE_A;
                }
                MobyBlendAnimation(m, anim, 0, scale_ticks(6));
            } else if (m->pos.z < vars->home.f[2] - 0.2f) {
                BLEND_TO(m, CRAB_ANIM_FALL, 0, 6);
                m->state = CRAB_FALLS;
                vars->knock.velocity.f[2] = vars->knock.velocity.f[2] / 3.0f;
            }
            break;
        /* Falls. In water, lava or quicksand it is gone, on other ground it bursts. */
        case CRAB_FALLS: {
            {
                float tmp[4];
                int r;

                vars->knock.velocity.f[2] = vars->knock.velocity.f[2] - vars->knock.gravity;
                add_vectors(tmp, &m->pos, &vars->knock); /* the sum goes to `m->pos` */
                if (m->pos.z < probe_ground_height(&m->pos, 0, 0.5f)) {
                    int q;
                    float x;
                    r = CollType();
                    if (r == GROUND_WATER || r == GROUND_BURNING || r == GROUND_QUICKSAND) {
                        SetDeathBits(m, 512, -1);
                        DeleteMoby(m);
                        return;
                    }
                    m->flags &= ~MOBY_IS_TARGET;
                    m->state = CRAB_BURSTS;
                    q = truncate_float_to_s32(768.0f);
                    x = toxic_crab_death_knockback_gravity_gp * g_frame_time_sq;
                    vars->knock.unk_3D = 0;
                    vars->knock.radius = q;
                    vars->knock.height = 0.75f;
                    vars->knock.flags = 9;
                    vars->knock.gravity = x;
                    set_knockback_arc(&vars->knock, 2.0f, 1.5f);
                    vars->knock.top_anim_time = 7.0f;
                    vars->knock.land_anim_time = 13.0f;
                    InitKnockback(m, &vars->knock, FastAddRots(m->rot.z, DEG(180)), CRAB_ANIM_DIE, 1, 0);
                    vars->color_fade.color[0] = 250;
                    StartColorFade(m, &vars->color_fade);
                    SetDeathBits(m, 0, -1);
                    break;
                }
            }
        }
            /* Runs on into the next case: it bursts in its first frame here, not when it lands. */
        case CRAB_BURSTS: {
            {
                float p[4];

                spawn_ground_puff_near_moby(m);
                emit_moby_particles(m);
                emit_moby_particles(m);
                spawn_small_gold_explosion(m, &m->pos, -1, 1.25f, 20.0f);
                SpawnBreakFragment(m, 1909, &m->pos, &m->rot, 0, 2, 0.0f, orxon_zero_vec, orxon_zero_vec,
                                   orxon_zero_vec);
                SpawnBreakFragment(m, 1914, &m->pos, &m->rot, 0, 2, 0.0f, orxon_zero_vec, orxon_zero_vec,
                                   orxon_zero_vec);
                SpawnBreakFragment(m, 1915, &m->pos, &m->rot, 0, 2, 0.0f, orxon_zero_vec, orxon_zero_vec,
                                   orxon_zero_vec);
                SpawnBreakFragment(m, 1916, &m->pos, &m->rot, 0, 2, 0.0f, orxon_zero_vec, orxon_zero_vec,
                                   orxon_zero_vec);
                qcopy(p, &m->pos);
                p[2] += 0.55f;
                p[0] += randf_sym(0.0f, 0.3f);
                p[1] += randf_sym(0.0f, 0.3f);
                SpawnBreakFragment(m, 1571, &m->pos, &m->rot, 0, 2, 0.0f, orxon_zero_vec, orxon_zero_vec,
                                   orxon_zero_vec);
                SpawnBreakFragment(m, 1572, &m->pos, &m->rot, 0, 2, 0.0f, orxon_zero_vec, orxon_zero_vec,
                                   orxon_zero_vec);
                SetDeathBits(m, 0, -1);
                DeleteMoby(m);
                return;
            }
        }
    }
    /* On its feet: down to the ground. It falls when that is more than 2 below its home. */
    if (m->state == CRAB_LOOKS || m->state == CRAB_CHASES || m->state == CRAB_STRIKES || m->state == CRAB_GOES_HOME) {
        float g = probe_ground_height(&m->pos, 0, 0.5f);
        if (g < m->pos.z) {
            vars->knock.velocity.f[2] = vars->knock.velocity.f[2] - vars->knock.gravity;
            if (vars->knock.velocity.f[2] < g_frame_time * -7.0f) {
                vars->knock.velocity.f[2] = g_frame_time * -7.0f;
            }
            m->pos.z = m->pos.z + vars->knock.velocity.f[2];
            if (m->pos.z < g) {
                m->pos.z = g;
            }
            if (g < vars->home.f[2] - 2.0f) {
                BLEND_TO(m, CRAB_ANIM_FALL, 0, 6);
                m->state = CRAB_FALLS;
            }
        }
    }
    if (m->visible != 0) {
        if (fast_vec_dist(&m->pos, orxon_camera_pos) < 18.0f) {
            set_ground_height_band(m);
            m->shadow_range = 14;
        }
    }
}
extern int l10_toxic_crab_particle_group_count SDATA(l10_toxic_crab_particle_group_count),
    l10_toxic_crab_particles_per_group SDATA(l10_toxic_crab_particles_per_group);
extern float l10_toxic_crab_particle_group_position_jitter SDATA(l10_toxic_crab_particle_group_position_jitter),
    l10_toxic_crab_particle_position_jitter SDATA(l10_toxic_crab_particle_position_jitter),
    l10_toxic_crab_particle_end_velocity_jitter SDATA(l10_toxic_crab_particle_end_velocity_jitter),
    l10_toxic_crab_particle_speed_lower_bound SDATA(l10_toxic_crab_particle_speed_lower_bound),
    l10_toxic_crab_particle_speed_upper_bound SDATA(l10_toxic_crab_particle_speed_upper_bound),
    l10_toxic_crab_particle_rise_lower_bound SDATA(l10_toxic_crab_particle_rise_lower_bound),
    l10_toxic_crab_particle_rise_upper_bound SDATA(l10_toxic_crab_particle_rise_upper_bound);
extern float l10_toxic_crab_particle_vertical_velocity_drop_scale
    SDATA(l10_toxic_crab_particle_vertical_velocity_drop_scale);
extern float toxic_crab_debris_start_size SDATA(toxic_crab_debris_start_size),
    toxic_crab_debris_end_size SDATA(toxic_crab_debris_end_size);
extern int l10_toxic_crab_particle_start_color_a SDATA(l10_toxic_crab_particle_start_color_a),
    l10_toxic_crab_particle_end_color_a SDATA(l10_toxic_crab_particle_end_color_a),
    l10_toxic_crab_particle_start_color_b SDATA(l10_toxic_crab_particle_start_color_b),
    l10_toxic_crab_particle_end_color_b SDATA(l10_toxic_crab_particle_end_color_b),
    l10_toxic_crab_particle_in_ticks SDATA(l10_toxic_crab_particle_in_ticks),
    l10_toxic_crab_particle_mid_ticks SDATA(l10_toxic_crab_particle_mid_ticks),
    l10_toxic_crab_particle_out_ticks_base SDATA(l10_toxic_crab_particle_out_ticks_base);

/* The splash of a crab that bursts: groups of drops that fly out in random directions, with half its own speed. */
void emit_moby_particles(void *crab) {
    Moby *moby = crab;
    Vec4A place;
    Vec4A velocity; /* w is the size of a drop */
    Vec4A end_velocity;
    Vec4A own;
    ToxicCrabVars *vars = (ToxicCrabVars *)moby->pvars;
    float speed;
    float rise;
    float yaw;
    float part;
    int groups = l10_toxic_crab_particle_group_count;
    int i;
    int j;
    int ticks;
    int fade_ticks, life_ticks, end_color, start_color, duration;
    for (i = 0; i < groups; i++) {
        {
            /* KEPT: one more copy of the pointer gives another order of the code. */
            Vec4A *to = &place;
            void *from = &moby->pos;
            Vec4A *to_2 = to;
            qcopy_nc(to_2, from);
        }
        add_random_offset_to_vector_xyz(&place, (l10_toxic_crab_particle_group_position_jitter));
        place.z = place.z + 0.55f;
        yaw = random_angle_radians();
        speed = random_float_between((l10_toxic_crab_particle_speed_lower_bound),
                                     (l10_toxic_crab_particle_speed_upper_bound));
        rise = random_float_between((l10_toxic_crab_particle_rise_lower_bound),
                                    (l10_toxic_crab_particle_rise_upper_bound));
        if (((unsigned char)moby->state) == CRAB_BURSTS) {
            speed = speed * 0.55f;
            rise = rise * 0.55f;
            place.z = place.z - 0.2f;
        }
        part = FastCos(yaw);
        velocity.x = part * (speed * g_frame_time);
        part = FastSin(yaw);
        velocity.y = part * (speed * g_frame_time);
        velocity.z = (rise * g_frame_time) + 0.0f;
        FastVecScale(&own, &vars->knock.velocity, 0.5f);
        own.z = 0.0f;
        FastVecAdd(&velocity, &velocity, &own);
        qcopy(&end_velocity, &velocity);
        ticks = scale_ticks((l10_toxic_crab_particle_mid_ticks));
        end_velocity.z =
            end_velocity.z - ((l10_toxic_crab_particle_vertical_velocity_drop_scale)*g_frame_time_sq) * (float)ticks;
        for (j = 0; j < (l10_toxic_crab_particles_per_group); j++) {
            part = random_float_between(0.5f, 1.5f);
            velocity.w = part * toxic_crab_debris_start_size;
            end_velocity.w = part * toxic_crab_debris_end_size;
            add_random_offset_to_vector_xyz(&place, (l10_toxic_crab_particle_position_jitter));
            add_random_offset_to_vector_xyz(&end_velocity, (l10_toxic_crab_particle_end_velocity_jitter)*g_frame_time);
            part = random_float_between(0.0f, 1.0f);
            start_color =
                FastTweenColor((l10_toxic_crab_particle_start_color_a), (l10_toxic_crab_particle_start_color_b), part);
            part = random_float_between(0.0f, 1.0f);
            end_color =
                FastTweenColor((l10_toxic_crab_particle_end_color_a), (l10_toxic_crab_particle_end_color_b), part);
            life_ticks = scale_ticks((l10_toxic_crab_particle_in_ticks));
            fade_ticks = scale_ticks((l10_toxic_crab_particle_mid_ticks));
            part = random_float_between((float)(l10_toxic_crab_particle_out_ticks_base) * 0.5f,
                                        (float)(l10_toxic_crab_particle_out_ticks_base) * 2.5f);
            part = scale_frames(part);
            duration = truncate_float_to_s32(part);
            PartType02Spawn(&place, &velocity, &end_velocity, start_color, end_color, life_ticks, fade_ticks, duration,
                            -1);
        }
    }
}

extern float toxic_crab_hit_gravity SDATA(toxic_crab_hit_gravity);
extern Vec4 orxon_coll_hit_normal; /* GROUND_HIT->normal */

/* Takes the hits on a toxic crab and picks its target. While the hero attacks with the Walloper, and half a second
   after that, a hit takes at most 2 of its 5 health. No damage comes from: another crab, a hit through a wall, and
   Clank while it strikes. Any hit wakes its group, and the Morph-o-Ray does too. A crab that a Taunter called in the
   last three or four seconds and that touches a force field gives skill point 17 (Hey, Over Here!). After five seconds
   without a target it goes home and sleeps again, but it stays awake while the player is Clank. */
void update_toxic_crab_hit_reactions_and_targeting(void *crab) {
    Moby *m = crab;
    Vec4 from; /* and the push of the hit */
    Vec4 to;
    Vec4 way;
    Vec4 normal;
    Vec4 delta;
    int result;
    float damage;
    float yaw;
    ToxicCrabVars *vars = (ToxicCrabVars *)m->pvars;
    HitMessage *hit;
    Moby *source;
    int response;

    if (g_hero.items[0].item_id == ITEM_MORPH_O_RAY) {
        if (((MorphorayVars *)g_hero.items[0].moby->pvars)->target == m) {
            activate_waiting_moby_group_members(m);
            if (m->state == CRAB_SLEEPS) {
                m->state = CRAB_WAKES;
            }
        }
    }
    if (vars->info.taunter != 0) {
        activate_waiting_moby_group_members(m);
        vars->taunted_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    fast_dec_timer(&vars->taunted_timer);
    result = HIT_RESULT_NONE;
    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES | HIT_FROM_HERO, 0);
    response = ComputeHitResponse(m, hit, &vars->info, 0, &result, &damage, 0, HIT_AGAIN_STRONG_FIRE_MOVES);
    FastDecTimer(&vars->info.hurt_timer);
    if ((unsigned int)result >= HIT_RESULT_HIT && m->state != CRAB_BURSTS && m->state != CRAB_FALLS) {
        if (g_current_level_index == LEVEL_ORXON && hit != 0 && hit->source != 0 &&
            ((Moby *)hit->source)->oclass == OCLASS_FORCE_FIELD) {
            if (vars->taunted_timer != 0) {
                unsigned char *skill_points = gSkillPoints;
                if (skill_points[SKILL_POINT_ORXON_FORCE_FIELD] == 0) {
                    skill_points[SKILL_POINT_ORXON_FORCE_FIELD] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
            }
        }
        if (vars->info.hurt_timer != 0 && hit->kind == HIT_KIND_WRENCH) {
            response = HIT_IGNORED;
            if (damage < 3.0f) {
                damage = 0.0f;
            }
        }
        if (g_hero.state.current == HERO_STATE_WALLOPER_ATTACK ||
            (g_hero.state.prev == HERO_STATE_WALLOPER_ATTACK && g_hero.state_timer < scale_ticks(30))) {
            if (2.0f < damage) {
                damage = 2.0f;
            }
        }
        if (*(unsigned short *)&hit->source_class == m->oclass) {
            damage = 0.0f;
            response = HIT_IGNORED;
        }
        if ((unsigned int)(m->next_seq - CRAB_ANIM_STRIKE_A) < 2) {
            if (g_hero.vehicle_mode == HERO_AS_CLANK && (Moby *)hit->source == g_hero.moby) {
                damage = 0.0f;
                response = HIT_IGNORED;
            }
        }
        if (*(unsigned short *)&hit->source_class == MOBY_CLASS_WRENCH) {
            from.q = *(VecQuad *)&g_hero.motion.pos.i[0];
            to.q = *(VecQuad *)&m->pos;
            from.f[2] += 1.0f;
            to.f[2] += 1.0f;
            if (coll_line(&from, &to, COLL_NO_SHAPES, m, 0) != 0) {
                response = HIT_IGNORED;
                damage = 0.0f;
            }
        } else if ((source = (Moby *)hit->source) != 0 && source->oclass != MOBY_CLASS_GADGEBOT_857) {
            from.q = *(VecQuad *)&source->pos;
            to.q = *(VecQuad *)&m->pos;
            to.f[2] += 1.0f;
            if (((Moby *)hit->source)->oclass == MOBY_CLASS_DOOM_BOT ||
                ((Moby *)hit->source)->oclass == MOBY_CLASS_RATCHET) {
                from.f[2] += 0.25f;
            }
            if (coll_line(&from, &to, COLL_NO_SHAPES | COLL_BOTH_SIDES, m, 0) != 0) {
                FastVecSub(&delta, &to, &from);
                way.q = delta.q;
                vec_scale_to_length(&way, &way, 1.0f);
                vec_scale_to_length(&normal, &orxon_coll_hit_normal, 1.0f);
                if (0.5f < absolute_float(FastVecDot(&way, &normal))) {
                    damage = 0.0f;
                    response = HIT_IGNORED;
                }
            }
        }
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        activate_waiting_moby_group_members(m);
        vars->knock.radius = truncate_float_to_s32(768.0f);
        vars->knock.height = 0.75f;
        vars->knock.flags = 9;
        vars->knock.unk_3D = 0;
        yaw = fast_atan2(hit->push.f[0], hit->push.f[1]);
        switch (response) {
            case HIT_THROWS:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                m->state = CRAB_IS_THROWN;
                vars->info.hurt_timer = scale_ticks(60);
                vars->knock.gravity = toxic_crab_hit_gravity * g_frame_time_sq;
                set_knockback_arc(&vars->knock, 0.5f, 0.5f);
                vars->knock.top_anim_time = 8.0f;
                vars->knock.land_anim_time = 10.0f;
                from.q = hit->push.q;
                split_hit_push(&from, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(m, &vars->knock, yaw, CRAB_ANIM_THROWN, 1, 0);
                vars->color_fade.color[0] = 250;
                StartColorFade(m, &vars->color_fade);
                break;
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR: {
                float distance;
                m->state = CRAB_IS_THROWN;
                vars->info.hurt_timer = scale_ticks(60);
                vars->knock.gravity = toxic_crab_hit_gravity * g_frame_time_sq;
                distance = g_hero.vehicle_mode == HERO_AS_CLANK ? 1.0f : 3.0f;
                set_knockback_arc(&vars->knock, distance, 0.5f);
                vars->knock.top_anim_time = 3.5f;
                vars->knock.land_anim_time = 7.0f;
                from.q = hit->push.q;
                split_hit_push(&from, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(m, &vars->knock, fast_atan2(hit->push.f[0], hit->push.f[1]), CRAB_ANIM_THROWN, 1, 0);
                vars->color_fade.color[0] = 250;
                StartColorFade(m, &vars->color_fade);
                break;
            }
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                m->state = CRAB_BURSTS;
                m->flags &= ~MOBY_IS_TARGET;
                break;
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
        }
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->color_fade);
    if ((unsigned char)(m->state - CRAB_IS_THROWN) < 3) {
        vars->lost_frames = 0;
        return;
    }
    if (vars->taunted_timer != 0) {
        vars->sight_now = toxic_crab_aggro_radius + 6.0f;
    } else if (m->state == CRAB_SLEEPS) {
        if (m == ((Moby *)g_hero.moby_ahead) || m == ((Moby *)g_hero.coll_hit_moby)) {
            vars->sight_now = 6.0f;
        } else {
            vars->sight_now = 0.0f;
        }
        if (g_hero.vehicle_mode == HERO_AS_CLANK) {
            activate_waiting_moby_group_members(m);
        }
    } else {
        vars->sight_now = toxic_crab_aggro_radius;
    }
    if (vars->taunted_timer != 0) {
        FindNearestTargetMoby(m, vars->sight_now, &vars->lock);
        if (vars->sight_now < vec_distance_xy(&vars->home, &vars->lock) ||
            3.0f < absolute_float(m->pos.z - vars->lock.pos.f[2])) {
            vars->lock.result = LOCK_NONE;
        }
    } else if (vars->sight_now < vec_distance_xy(&vars->home, &vars->lock) ||
               3.0f < absolute_float(m->pos.z - vars->lock.pos.f[2])) {
        FindNearestTargetMoby(m, vars->sight_now, &vars->lock);
        vars->lock.result = LOCK_NONE;
    } else {
        FindNearestEligibleMoby(vars->sight_now, m, &vars->lock, 0, 0, orxon_paths[vars->area_path]->points,
                                orxon_paths[vars->area_path]->count);
    }
    if (m->state != CRAB_SLEEPS && vars->lock.result == LOCK_NONE) {
        vars->lost_frames++;
        if (scale_ticks(300) < vars->lost_frames) {
            if (1.0f < fast_vec_dist(&m->pos, &vars->home)) {
                m->state = CRAB_GOES_HOME;
                BLEND_TO(m, CRAB_ANIM_WALK, 0, 12);
            } else if (g_hero.vehicle_mode != HERO_AS_CLANK) {
                m->state = CRAB_SLEEPS;
                BLEND_TO(m, CRAB_ANIM_SLEEP, 0, 20);
            }
        }
    } else {
        vars->lost_frames = 0;
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
}
extern float toxic_crab_group_spread_deg SDATA(toxic_crab_group_spread_deg);

/* The side from which a crab should come: the angle from its target to a place for it. In a group it is the middle
   between the neighbours on the left and right that chase too or are nearer, so that they spread around the target. */
float compute_toxic_crab_group_approach_angle(Moby *moby) {
    Moby *target = ((ToxicCrabVars *)moby->pvars)->lock.moby;
    float left, right, angle, distance, place[3];
    short *entry;
    if (moby->group == MOBY_NO_GROUP) {
        return fast_atan2(moby->pos.x - target->pos.x, moby->pos.y - target->pos.y);
    }
    right = -(toxic_crab_group_spread_deg * DEG_TO_RAD);
    left = toxic_crab_group_spread_deg * DEG_TO_RAD;
    angle = fast_atan2(moby->pos.x - target->pos.x, moby->pos.y - target->pos.y);
    distance = fast_vec_dist(&target->pos, &moby->pos);
    /* Worked out, but nothing reads it. */
    place[0] = FastCos(angle) * 2.0f;
    place[1] = FastSin(angle) * 2.0f;
    place[2] = 0.0f;
    FastVecAdd(place, place, &g_hero.motion.pos);
    entry = orxon_moby_groups[moby->group];
    if (entry != 0) {
        do {
            int other = *(unsigned short *)entry & 0x7FFF;
            if (orxon_mobys[other].state == CRAB_CHASES ||
                fast_vec_dist(&orxon_mobys[other].pos, &target->pos) < distance) {
                float other_angle =
                    fast_atan2(orxon_mobys[other].pos.x - target->pos.x, orxon_mobys[other].pos.y - target->pos.y);
                float side = FastSubRots(other_angle, angle);
                if (side > 0.0f && side < left) {
                    left = side;
                } else if (side < 0.0f && side > right) {
                    right = side;
                }
            }
        } while (*entry++ >= 0);
    }
    return FastAddRots(FastAddRots(right, FastDiffRots(left, right) * 0.5f), angle);
}
/* ---- Blarg saucers ---- */

/* Vars of a saucer. Paths are places in orxon_paths, cuboids places in orxon_cuboids. */
typedef struct SaucerVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    u8 pad_060[96];
    ColorFade color_fade; /* 0x0C0 */
    TargetLock lock; /* 0x0D0 */
    Vec4 velocity; /* 0x120 */
    u8 pad_130[16];
    s32 path_in; /* 0x140 -1 none: it is deleted */
    s32 path_round; /* 0x144 where it flies while it fires; it stays at the end */
    s32 start_cuboid; /* 0x148 it comes when its target is in here */
    u8 pad_14C[12];
    s32 point; /* 0x158 of the path that it flies to */
    u8 pad_15C[4];
    f32 fire_time; /* 0x160 seconds */
    f32 pause_time; /* 0x164 */
    s32 timer; /* 0x168 frames */
    u8 pad_16C[36];
    s32 area_path; /* 0x190 a target outside of this path does not count */
    u8 pad_194[2];
    s16 start_timer; /* 0x196 set at the start; nothing here reads it */
    f32 yaw_velocity; /* 0x198 */
    f32 pitch_velocity; /* 0x19C */
    u8 pad_1A0[16];
    s32 end_cuboid; /* 0x1B0 it leaves when the hero is in here */
    u8 pad_1B4[28];
    Manip manip; /* 0x1D0 */
} SaucerVars;

/* Moby.state of a saucer */
enum SaucerState {
    SAUCER_STARTS = 0,
    SAUCER_HIDES = 1,
    SAUCER_RISES = 2,
    SAUCER_FLIES_IN = 3,
    SAUCER_FIRES = 4,
    SAUCER_PAUSES = 5,
    SAUCER_LEAVES = 6,
    SAUCER_WAS_HIT = 7,
    SAUCER_EXPLODES = 8
};

/* Its animations */
enum SaucerAnim {
    SAUCER_ANIM_REST = 0,
    SAUCER_ANIM_RISE = 1,
    SAUCER_ANIM_FLY = 2,
    SAUCER_ANIM_FIRE = 3,
    SAUCER_ANIM_HIT = 4
};

#define SAUCER_HEALTH 9.0f
#define SAUCER_SIGHT 101.0f
#define SAUCER_SPEED 8.0f /* per second */
#define FRAMES(seconds) truncate_float_to_s32(scale_frames((seconds) * 60.0f))

extern char blarg_ship_missing_path_error_format[];
extern Moby *orxon_coll_hit_moby; /* orxon_coll_hit.moby: what the last collision test hit */
extern int orxon_blarg_ship_start_timer_ticks SDATA(orxon_blarg_ship_start_timer_ticks);
extern float blarg_ship_rocket_speed SDATA(blarg_ship_rocket_speed),
    blarg_ship_fire_anim_speed SDATA(blarg_ship_fire_anim_speed);
extern float frame_scale MACRO_ADDR;
extern HelpState orxon_help_popup_state;
extern unsigned char gHaveHeliPack[]; /* item_available[ITEM_HELI_PACK] */
#define HAS_ITEM(item) (gHaveHeliPack[(item) - ITEM_HELI_PACK] != 0)
#define HINT_CAN_SHOW (orxon_help_popup_state.state == HELP_CLOSED && orxon_help_popup_state.pending == -1)

extern void update_blarg_ship_hit_reactions_and_targeting(Moby *m);

/* KEPT: these types and this order of the arguments; the shared prototype gives other code. */
extern char *spawn_rocket_with_target_v(void *vel, void *pos, int a, int b, int c,
                                        float scale) __asm__("func_L10_002CD578");

/* A Blarg saucer. It waits hidden at the first point of its path until its target enters its cuboid, flies the path,
   and then a second one, at whose end it stays. Meanwhile it fires rockets from two barrels in turn for 5 seconds and
   pauses for 3.5 (times from its vars). It aims at the place where Clank will be 20 ticks later. It fires only when the
   last collision test hit its target: at Ratchet that is the line to him, so nothing may be in between; for Clank the
   code writes the target there itself. When the hero gets to the cuboid at the end it flies off. */
void BlargShipUpdate(Moby *m) {
    SaucerVars *vars = (SaucerVars *)m->pvars;
    Moby *target;
    Vec4 aim; /* where it aims, or the point of the path */
    Vec4 way;
    Vec4 muzzle; /* and a step of its flight */
    Vec4 burst;
    Vec4 unused;
    float yaw;
    float pitch;

    apply_big_head_cheat(m, 2, &vars->manip, 2.5f);
    if (vars->path_in == -1) {
        STUB_printf(blarg_ship_missing_path_error_format, m->oclass, *(unsigned short *)&m->pose_key);
        goto deleted;
    }
    update_blarg_ship_hit_reactions_and_targeting(m);
    target = vars->lock.moby;
    switch (m->state) {
        case SAUCER_STARTS:
            m->flags |= MOBY_IS_TARGET;
            vars->info.health = SAUCER_HEALTH;
            vars->info.max_health = truncate_float_to_s32(SAUCER_HEALTH);
            vars->info.weight = 3;
            vars->info.wrench_sound = 0;
            vars->pitch_velocity = 0.0f;
            m->draw_dist = 127;
            qcopy(&m->pos, &orxon_paths[vars->path_in]->points[0]);
            vars->start_timer = scale_ticks(orxon_blarg_ship_start_timer_ticks);
            m->collision = 0;
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            if (m->next_seq != SAUCER_ANIM_REST) {
                MobyBlendAnimation(m, SAUCER_ANIM_REST, 0, 0);
            }
            m->state = SAUCER_HIDES;
            if (saved_mission_state[m->mission + (g_current_level_index << 4)] != MISSION_DONE) {
                break;
            }
            goto deleted;
        case SAUCER_HIDES:
            if (!is_point_in_cuboid(&target->pos, vars->start_cuboid)) {
                break;
            }
            m->state = SAUCER_RISES;
            BLEND_TO(m, SAUCER_ANIM_RISE, 0, 20);
            m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            m->collision = m->pclass->collision;
            if (HINT_CAN_SHOW && hero_vehicle_mode == HERO_AS_RATCHET &&
                help_records[HELP_RECORD_DEVASTATOR_FOR_SAUCERS].count == 0 && !HAS_ITEM(ITEM_DEVASTATOR)) {
                help_request(HELP_DEVASTATOR_FOR_SAUCERS, HELP_RECORD_DEVASTATOR_FOR_SAUCERS);
            }
            break;
        case SAUCER_RISES:
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            MobySpringTurn(m, yaw, &vars->yaw_velocity, 0.02f, 0.3f, g_frame_time * DEG(180));
            pitch = fast_atan2(vec_distance_xy(&m->pos, &target->pos), target->pos.z - m->pos.z);
            m->rot.y = SpringTurn(m->rot.y, -pitch, &vars->pitch_velocity, 0.02f, 0.3f, g_frame_time * DEG(180));
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->next_seq == SAUCER_ANIM_RISE) {
                MobyBlendAnimation(m, SAUCER_ANIM_FLY, 0, scale_ticks(20));
            }
            m->pos.z += g_frame_time * 4.0f;
            if (fast_vec_dist(&m->pos, &orxon_paths[vars->path_in]->points[0]) < 0.5f) {
                m->state = SAUCER_FLIES_IN;
                BLEND_TO(m, SAUCER_ANIM_FLY, 0, 10);
            }
            break;
        case SAUCER_FLIES_IN:
            qcopy(&aim, &orxon_paths[vars->path_in]->points[vars->point]);
            yaw = fast_atan2(aim.f[0] - m->pos.x, aim.f[1] - m->pos.y);
            MobySpringTurn(m, yaw, &vars->yaw_velocity, 0.02f, 0.3f, g_frame_time * DEG(720));
            pitch = fast_atan2(vec_distance_xy(&m->pos, &target->pos), target->pos.z - m->pos.z);
            m->rot.y = SpringTurn(m->rot.y, -pitch, &vars->pitch_velocity, 0.02f, 0.3f, g_frame_time * DEG(180));
            FastVecSub(&way, &aim, &m->pos);
            vec_scale_to_length(&vars->velocity, &way, g_frame_time * SAUCER_SPEED);
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            if (FastVecLength(&way) < 0.5f) {
                int next = vars->point + 1;
                if (next < orxon_paths[vars->path_in]->count) {
                    vars->point = next;
                } else {
                    vars->point = 0;
                    m->state = SAUCER_FIRES;
                    vars->timer = FRAMES(vars->fire_time);
                }
            }
            break;
        case SAUCER_FIRES:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->end_cuboid)) {
                m->state = SAUCER_LEAVES;
                break;
            }
            aim.q = *(VecQuad *)&target->pos;
            if (g_hero.vehicle_mode != HERO_AS_CLANK) {
                aim.q = vars->lock.ground_point.q;
                coll_line(&m->pos, &aim, 0, m, 0);
            } else {
                if (g_hero.moby == target) {
                    FastVecScale(&muzzle, &g_hero.motion.displacement, (float)scale_ticks(20));
                    way.q = muzzle.q;
                    add_vectors(&muzzle, &aim, &way); /* the sum goes to `aim` */
                    aim.f[2] = probe_ground_height(&aim, 0, 0.5f);
                }
                aim.f[2] += 0.2f;
                orxon_coll_hit_moby = target;
            }
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            MobySpringTurn(m, yaw, &vars->yaw_velocity, 0.02f, 0.3f, g_frame_time * DEG(720));
            pitch = fast_atan2(vec_distance_xy(&m->pos, &aim), aim.f[2] - m->pos.z);
            m->rot.y = SpringTurn(m->rot.y, -pitch, &vars->pitch_velocity, 0.02f, 0.3f, g_frame_time * DEG(180));
            if (FastDiffRots(m->rot.z, fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y)) < DEG(10)) {
                BLEND_TO(m, SAUCER_ANIM_FIRE, 0, 6);
                m->anim_speed = blarg_ship_fire_anim_speed;
            }
            if (m->seq == SAUCER_ANIM_FIRE && vars->lock.result != LOCK_NONE && orxon_coll_hit_moby == target) {
                int first = moby_anim_passes_frame(m, 1.0f);
                int second = moby_anim_passes_frame(m, 16.0f);
                if (first || second) {
                    moby_point_position(m, second == 0, &muzzle);
                    BuildSphericalOffset(&way, 1.0f, m->rot.z, -m->rot.y);
                    add_vectors(&unused, &muzzle, &way);
                    FastVecSub(&way, &aim, &muzzle);
                    vec_scale_to_length(&way, &way, blarg_ship_rocket_speed * g_frame_time);
                    FastVecScale(&burst, &way, scale_frames(3.0f));
                    add_vectors(&unused, &burst, &muzzle);
                    spawn_gun_smoke(m, &burst, 0);
                    spawn_rocket_with_target_v(&way, &muzzle, (int)m, (int)target, scale_ticks(300), 1.0f);
                }
            } else if (m->seq == SAUCER_ANIM_FIRE && m->next_seq != SAUCER_ANIM_FLY) {
                MobyBlendAnimation(m, SAUCER_ANIM_FLY, 0, scale_ticks(10));
            }
            if (fast_dec_timer(&vars->timer)) {
                BLEND_TO(m, SAUCER_ANIM_FLY, 0, 10);
                m->state = SAUCER_PAUSES;
                vars->timer = FRAMES(vars->pause_time);
            }
            qcopy(&way, &orxon_paths[vars->path_round]->points[vars->point]);
            FastVecSub(&muzzle, &way, &m->pos);
            ClampVectorLength(&muzzle, g_frame_time * SAUCER_SPEED);
            FastVecAdd(&m->pos, &m->pos, &muzzle);
            if (FastVecLength(&muzzle) < g_frame_time) {
                int next = vars->point + 1;
                if (next < orxon_paths[vars->path_round]->count) {
                    vars->point = next;
                }
            }
            break;
        case SAUCER_PAUSES:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->end_cuboid)) {
                m->state = SAUCER_LEAVES;
                break;
            }
            aim.q = *(VecQuad *)&target->pos;
            if (g_hero.vehicle_mode != HERO_AS_CLANK) {
                aim.q = vars->lock.ground_point.q;
                coll_line(&m->pos, &aim, 0, m, 0);
            } else {
                if (g_hero.moby == target) {
                    FastVecScale(&muzzle, &g_hero.motion.displacement, (float)scale_ticks(20));
                    way.q = muzzle.q;
                    add_vectors(&muzzle, &aim, &way); /* the sum goes to `aim` */
                    aim.f[2] = probe_ground_height(&aim, 0, 0.5f);
                }
                aim.f[2] += 0.2f;
                orxon_coll_hit_moby = target;
            }
            yaw = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            MobySpringTurn(m, yaw, &vars->yaw_velocity, 0.02f, 0.3f, g_frame_time * DEG(720));
            pitch = fast_atan2(vec_distance_xy(&m->pos, &aim), aim.f[2] - m->pos.z);
            m->rot.y = SpringTurn(m->rot.y, -pitch, &vars->pitch_velocity, 0.02f, 0.3f, g_frame_time * DEG(180));
            if (fast_dec_timer(&vars->timer)) {
                MobyBlendAnimation(m, SAUCER_ANIM_FIRE, 0, scale_ticks(10));
                m->anim_speed = blarg_ship_fire_anim_speed;
                m->state = SAUCER_FIRES;
                vars->timer = FRAMES(vars->fire_time);
            }
            qcopy(&way, &orxon_paths[vars->path_round]->points[vars->point]);
            FastVecSub(&muzzle, &way, &m->pos);
            ClampVectorLength(&muzzle, g_frame_time * SAUCER_SPEED);
            FastVecAdd(&m->pos, &m->pos, &muzzle);
            if (FastVecLength(&muzzle) < g_frame_time) {
                int next = vars->point + 1;
                if (next < orxon_paths[vars->path_round]->count) {
                    vars->point = next;
                }
            }
            break;
        case SAUCER_LEAVES:
            m->pos.z += g_frame_time * 10.0f;
            m->scale *= frame_scale * -0.015299976f + 1.0f;
            if (250.0f < m->pos.z) {
                goto deleted;
            }
            if (!(m->scale < 0.01f)) {
                break;
            }
            goto deleted;
        case SAUCER_WAS_HIT: {
            unsigned char next;
            if (m->seq != SAUCER_ANIM_HIT) {
                break;
            }
            if (!(m->anim_flags & MOBY_ANIM_LOOPED)) {
                break;
            }
            next = m->command;
            if (next == SAUCER_FIRES) {
                MobyBlendAnimation(m, SAUCER_ANIM_FIRE, 0, scale_ticks(10));
                m->anim_speed = blarg_ship_fire_anim_speed;
                m->state = next;
                vars->timer = FRAMES(vars->fire_time);
            } else if (next == SAUCER_LEAVES) {
                MobyBlendAnimation(m, SAUCER_ANIM_FLY, 0, scale_ticks(10));
                m->state = next;
            } else {
                MobyBlendAnimation(m, SAUCER_ANIM_FLY, 0, scale_ticks(10));
                m->state = SAUCER_PAUSES;
                vars->timer = FRAMES(vars->pause_time);
            }
            break;
        }
        case SAUCER_EXPLODES: {
            float zero = 0.0f;
            spawn_explosion(m, &vars->info.velocity, &m->pos, zero, zero, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 5, 15.0f, 1,
                            1, -1, 0);
            SetDeathBits(m, 0, -1);
            SpawnBreakFragment(m, 1533, &m->pos, &m->rot, 0, 0, 0.0f, orxon_zero_vec, orxon_zero_vec, orxon_zero_vec);
            SpawnBreakFragment(m, 1534, &m->pos, &m->rot, 0, 0, 0.0f, orxon_zero_vec, orxon_zero_vec, orxon_zero_vec);
            DeleteMoby(m);
            return;
        deleted:
            DeleteMoby(m);
            return;
        }
    }
    if (m->visible != 0) {
        if (fast_vec_dist(&m->pos, orxon_camera_pos) < 28.0f) {
            set_ground_height_band(m);
            m->shadow_range = 22;
        }
    }
}

/* Takes the hits on a saucer (9 health) and picks its target within 101: for Clank also his Gadgebots. A target outside
   of the area in its vars does not count. A shot of the big gun destroys it at once. */
void update_blarg_ship_hit_reactions_and_targeting(Moby *m) {
    SaucerVars *vars = (SaucerVars *)m->pvars;
    HitMessage *hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES | HIT_FROM_GUN, 0);
    int hit_result;
    float damage = 0;
    int response = ComputeHitResponse(m, hit, &vars->info, 5, &hit_result, &damage, 0, HIT_AGAIN_STRONG_FIRE_MOVES);
    if (hit && hit_result != HIT_RESULT_NONE && m->state != SAUCER_EXPLODES) {
        vars->info.health -= damage;
        if (vars->info.health <= 0) {
            response = HIT_KILLS;
        }
        if (hit->flags & HIT_FROM_GUN) {
            response = HIT_KILLS;
        }
        switch (response) {
            case HIT_KILLS:
                goto dies;
            case HIT_KILLS_AND_THROWS:
                goto shakes;
            case HIT_THROWS:
                goto shakes;
            case HIT_THROWS_UP:
                goto shakes;
            case HIT_THROWS_FAR:
                goto shakes;
            case HIT_DROPS:
                goto shakes;
            case HIT_SHAKES:
                goto shakes;
            case HIT_SHAKES_UP:
                goto shakes;
            case HIT_FLASHES:
                goto flashes;
            case HIT_FLASHES_TARGET:
                goto flashes;
            case HIT_IGNORED:
                goto shakes;
            case HIT_AGAIN_WEAK_SHOT:
                goto flashes;
            case HIT_AGAIN:
                goto done;
            default:
                goto shakes;
        }
    flashes:
        vars->color_fade.color[0] = 250;
        StartColorFade(m, &vars->color_fade);
        goto done;
    dies:
        vars->color_fade.color[0] = 250;
        StartColorFade(m, &vars->color_fade);
        m->state = SAUCER_EXPLODES;
        goto done;
    shakes:
        vars->color_fade.color[0] = 250;
        vars->info.hurt_timer = scale_ticks(60);
        StartColorFade(m, &vars->color_fade);
        MobyBlendAnimation(m, SAUCER_ANIM_HIT, 0, scale_ticks(6));
        m->command = m->state; /* it goes back to it if it fired or left, else to a pause */
        m->state = SAUCER_WAS_HIT;
    }
done:
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->color_fade);
    {
        Hero *hero = &g_hero;
        if (hero->vehicle_mode == HERO_AS_CLANK) {
            LevelPath *area;
            select_hero_or_gadgebot_target(m, &vars->lock.moby, SAUCER_SIGHT);
            if (vars->lock.moby == 0) {
                vars->lock.result = LOCK_NONE;
            } else {
                area = orxon_paths[vars->area_path];
                if (!point_in_path_xy(&vars->lock.moby->pos, area->points, area->count)) {
                    vars->lock.moby = 0;
                    vars->lock.result = LOCK_NONE;
                } else {
                    vars->lock.result = LOCK_HERO;
                    goto has_target;
                }
            }
        } else {
            LevelPath *area = orxon_paths[vars->area_path];
            if (FindNearestEligibleMoby(SAUCER_SIGHT, m, &vars->lock, 0, 0, area->points, area->count) != LOCK_NONE &&
                m->visible == 0) {
                vars->lock.result = LOCK_NONE;
            }
        }
    has_target:;
    }
    if (vars->lock.moby == 0) {
        Hero *hero = &g_hero;
        vars->lock.moby = hero->moby;
    }
}

/* ---- Vents ---- */

extern float puff_speed_min SDATA(orxon_vent_puff_speed_min), puff_speed_max SDATA(orxon_vent_puff_speed_max),
    puff_gravity SDATA(orxon_vent_puff_gravity);
extern int vent_spark_percent SDATA(orxon_vent_spark_percent), puff_color_a SDATA(orxon_vent_puff_color_a),
    puff_color_b SDATA(orxon_vent_puff_color_b);

/* Vars of a vent */
typedef struct VentVars {
    f32 floor_z; /* 0x00 spawn_ember_particle: from here a spark jumps up again */
    f32 size; /* 0x04 of a puff */
    f32 life; /* 0x08 seconds */
    s32 count; /* 0x0C puffs per frame */
    f32 half_width; /* 0x10 of its opening */
    f32 half_height; /* 0x14 */
} VentVars;

/* A vent: each frame it blows smoke out of a random spot of its opening, the way it faces. Three in ten puffs are
   small sparks instead. */
void directional_particle_emitter_update(Moby *moby) {
    Vec4A pos;
    Vec4A velocity;
    Vec4A offset;
    VentVars *vars = (VentVars *)moby->pvars;
    int i;
    moby->update_dist = 128;
    for (i = 0; i < vars->count; i++) {
        int is_spark = random_integer_below(100) < vent_spark_percent;
        Vec4f *moby_position = &moby->pos;
        float x, y, z;
        float size;
        int color, end_color;
        qcopy(&pos, moby_position);
        offset.x =
            FastCos(FastAddRots(moby->rot.z, DEG(90))) * random_float_between(-vars->half_width, vars->half_width);
        offset.y =
            FastSin(FastAddRots(moby->rot.z, DEG(90))) * random_float_between(-vars->half_width, vars->half_width);
        offset.z = 0.0f;
        offset.z = random_float_between(-vars->half_height, vars->half_height);
        FastVecAdd(&pos, &pos, &offset);
        x = random_float_between(puff_speed_min, puff_speed_max);
        y = random_float_between(puff_speed_min, puff_speed_max);
        z = random_float_between(puff_speed_min, puff_speed_max);
        if (x < y) {
            x = y;
        }
        if (x < z) {
            x = z;
        }
        BuildSphericalOffset(&velocity, x * g_frame_time, moby->rot.z, -moby->rot.y);
        if (is_spark) {
            FastVecScale(&velocity, &velocity, random_float_between(0.5f, 1.5f));
            size = vars->size * random_float_between(0.24f, 0.36f);
        } else {
            size = vars->size * random_float_between(0.8f, 1.2f);
        }
        color = FastTweenColor(puff_color_a, puff_color_b, random_float_between(0.5f, 1.0f));
        end_color = FastTweenColor(puff_color_b, puff_color_b & 0xFF000000, random_float_between(0.25f, 0.5f));
        spawn_ember_particle(&pos, &velocity, truncate_float_to_s32(scale_frames(vars->life * 60.0f)), size,
                             vars->floor_z, puff_gravity * g_frame_time_sq, color, end_color, is_spark);
    }
}

/* ---- The machine that sells health ---- */

/* Vars of the machine */
typedef struct NanotechVendorVars {
    u8 pad_00[4];
    s32 wait_timer; /* 0x04 frames until it offers something again */
} NanotechVendorVars;

/* Moby.state of it */
enum NanotechVendorState { NANOTECH_SELLS = 0, NANOTECH_IN_SCENE = 1 };

#define PREMIUM_NANOTECH_PRICE 4000
#define ULTRA_NANOTECH_PRICE 30000
#define SCENE_PREMIUM_NANOTECH 0 /* numbers for start_scene */
#define SCENE_ULTRA_NANOTECH 1

extern int orxon_game_mode MACRO_ADDR; /* enum GameMode */
extern int gBolts MACRO_ADDR;
extern int hero_max_health SDATA(hero_max_health), orxon_banner_frames_left SDATA(orxon_banner_frames_left);
extern unsigned char special_items_base[]; /* 315 before gSpecialItems */

/* The text after a purchase: for the Ultra Nanotech when the hero has it, else for the Premium Nanotech. */
static inline short nanotech_text(void) {
    if (special_items_base[315 + SPECIAL_ITEM_ULTRA_NANOTECH] != 0) {
        return TEXT_GOT_ULTRA_NANOTECH;
    }
    return TEXT_GOT_PREMIUM_NANOTECH;
}

/* The machine that sells health (MOBY_CLASS_NANOTECH_UPGRADE_VENDOR). Within 4 and in front of it, Triangle buys the
   Premium Nanotech (5 health, 4000 bolts) and after that the Ultra Nanotech (8 health, 30000 bolts). Each one plays a
   scene and saves the game. */
void nanotech_upgrade_vendor_update(Moby *m) {
    Moby *moby = m;
    NanotechVendorVars *vars = (NanotechVendorVars *)moby->pvars;
    Hero *hero;
    unsigned char *special_items;

    fast_dec_timer(&vars->wait_timer);
    switch (moby->state) {
        case NANOTECH_SELLS:
            hero = &g_hero;
            if (FastDiffRots(moby->rot.z, fast_atan2(hero->motion.pos.f[0] - moby->pos.x,
                                                     hero->motion.pos.f[1] - moby->pos.y)) < DEG(90)) {
                if (vec_distance_xy(&moby->pos, &hero->motion.pos) < 4.0f) {
                    if (vars->wait_timer == 0) {
                        if (orxon_game_mode != GAME_MODE_CUTSCENE) {
                            set_moby_map_point_state(moby, 1);
                            special_items = gSpecialItems;
                            /* BUG: > in both tests: a hero with exactly the price cannot buy. */
                            if (special_items[SPECIAL_ITEM_PREMIUM_NANOTECH] == 0) {
                                if (gBolts > PREMIUM_NANOTECH_PRICE) {
                                    int is_shown = try_set_help_message(1, TEXT_ASK_BUY_PREMIUM_NANOTECH) != 0;
                                    if ((pad0_pressed & PAD_TRIANGLE) && is_shown) {
                                        /* KEPT: the 1 of both stores comes from the variable of the vars. */
                                        vars = (NanotechVendorVars *)1;
                                        special_items[SPECIAL_ITEM_PREMIUM_NANOTECH] = (int)vars;
                                        hero->health.hp = 5;
                                        gBolts = gBolts - PREMIUM_NANOTECH_PRICE;
                                        hero_max_health = 5;
                                        start_scene(SCENE_PREMIUM_NANOTECH);
                                        moby->state = (int)vars;
                                    }
                                } else {
                                    try_set_help_message(1, TEXT_NEED_BOLTS_PREMIUM_NANOTECH);
                                }
                            } else if (special_items[SPECIAL_ITEM_ULTRA_NANOTECH] == 0) {
                                if (vars->wait_timer == 0) {
                                    if (gBolts > ULTRA_NANOTECH_PRICE) {
                                        int is_shown = try_set_help_message(1, TEXT_ASK_BUY_ULTRA_NANOTECH) != 0;
                                        if ((pad0_pressed & PAD_TRIANGLE) && is_shown) {
                                            vars = (NanotechVendorVars *)1;
                                            special_items[SPECIAL_ITEM_ULTRA_NANOTECH] = (int)vars;
                                            hero->health.hp = 8;
                                            gBolts = gBolts - ULTRA_NANOTECH_PRICE;
                                            hero_max_health = 8;
                                            start_scene(SCENE_ULTRA_NANOTECH);
                                            moby->state = (int)vars;
                                        }
                                    } else {
                                        try_set_help_message(1, TEXT_NEED_BOLTS_ULTRA_NANOTECH);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            break;
        case NANOTECH_IN_SCENE:
            if (orxon_game_mode != GAME_MODE_CUTSCENE) {
                memcard_Save(0, -1);
                queue_dialogue_message(nanotech_text(), -1);
                orxon_banner_frames_left = 180;
                vars->wait_timer = scale_ticks(240);
                moby->state = NANOTECH_SELLS;
            }
            break;
    }
}

/* ---- Hints ---- */

/* Vars of the moby with the hints. Cuboids are places in orxon_cuboids, mobys places in orxon_mobys. */
typedef struct OrxonHintVars {
    s32 tiptoe_cuboid; /* 0x00 */
    s32 nanotech_cuboid; /* 0x04 */
    s32 saucers_cuboid; /* 0x08 */
    u8 pad_0C[4];
    s32 bot_port; /* 0x10 this hint comes near both of these */
    s32 bot_port_pad; /* 0x14 */
    s32 bot_device_cuboid; /* 0x18 */
    s32 sniper_cuboid; /* 0x1C for the skill point: the hero hits a Screamer from in here */
    s32 bot_device_door; /* 0x20 the door that the device opens: no hint when it is open */
} OrxonHintVars;

/* From the code of the lab door */
#define LAB_DOOR_IS_OPEN 4
#define BOT_IN_CONTAINER 1 /* Moby.state of a Gadgebot that is still in its container */
#define HERO_IS_CALM \
    ((unsigned int)g_hero.state.control_mode <= HERO_MODE_RUN || g_hero.state.control_mode == HERO_MODE_NO_CONTROL)

extern Moby *orxon_updated_mobys MACRO_ADDR; /* the mobys to update, by Moby.next */
extern int gameplay_event_frame_count MACRO_ADDR;
extern int hero_is_at_sniper_place SDATA(hero_at_screamer_skill_point);
extern unsigned char items_acquired_from_21[]; /* 21 after items_acquired */

/* The Helpdesk hints of Orxon: tiptoe past sleeping enemies, the two Nanotechs, Magneboots are too small for Clank,
   the Devastator against saucers, and how Gadgebots use ports and devices. It also keeps note of whether the hero
   stands where a hit on a Screamer gives a skill point. */
void help_hints_update_l10(Moby *m) {
    OrxonHintVars *vars = (OrxonHintVars *)m->pvars;
    Moby *moby;
    int has_gadgebot;
    int since;

    if (is_point_in_cuboid(&g_hero.motion.pos, vars->sniper_cuboid)) {
        hero_is_at_sniper_place = 1;
    } else {
        hero_is_at_sniper_place = 0;
    }
    switch (m->state) {
        case MOBY_STARTS:
            m->update_dist = 255;
            m->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->tiptoe_cuboid) != 0 && HERO_IS_CALM && HINT_CAN_SHOW &&
                help_records[HELP_RECORD_TIPTOE].count == 0) {
                help_request(HELP_TIPTOE, HELP_RECORD_TIPTOE);
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->nanotech_cuboid) != 0 && HERO_IS_CALM && HINT_CAN_SHOW) {
                if (gSpecialItems[SPECIAL_ITEM_PREMIUM_NANOTECH] == 0) {
                    if (help_records[HELP_RECORD_PREMIUM_NANOTECH].count == 0) {
                        help_request(HELP_PREMIUM_NANOTECH, HELP_RECORD_PREMIUM_NANOTECH);
                    }
                } else if (gSpecialItems[SPECIAL_ITEM_ULTRA_NANOTECH] == 0) {
                    if (help_records[HELP_RECORD_ULTRA_NANOTECH].count == 0) {
                        help_request(HELP_ULTRA_NANOTECH, HELP_RECORD_ULTRA_NANOTECH);
                    }
                }
            }
            if (orxon_game_mode == GAME_MODE_PLAY && items_acquired_from_21[ITEM_MAGNEBOOTS - 21] != 0 &&
                HINT_CAN_SHOW && help_records[HELP_RECORD_MAGNEBOOTS_TOO_SMALL].count == 0) {
                help_request(HELP_MAGNEBOOTS_TOO_SMALL, HELP_RECORD_MAGNEBOOTS_TOO_SMALL);
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->saucers_cuboid) != 0 && HERO_IS_CALM &&
                !HAS_ITEM(ITEM_DEVASTATOR) && HINT_CAN_SHOW &&
                help_records[HELP_RECORD_DEVASTATOR_FOR_SAUCERS].count == 0) {
                help_request(HELP_DEVASTATOR_FOR_SAUCERS, HELP_RECORD_DEVASTATOR_FOR_SAUCERS);
            }
            has_gadgebot = 0;
            for (moby = orxon_updated_mobys; moby != 0; moby = moby->next) {
                if (moby->oclass == MOBY_CLASS_GADGEBOT_857 && moby->state != BOT_IN_CONTAINER) {
                    has_gadgebot = 1;
                }
            }
            if (has_gadgebot == 0) {
                break;
            }
            if (vars->bot_port != -1 && vec_distance_xy(&g_hero.motion.pos, &orxon_mobys[vars->bot_port].pos) < 15.0f &&
                vars->bot_port_pad != -1 &&
                vec_distance_xy(&g_hero.motion.pos, &orxon_mobys[vars->bot_port_pad].pos) < 15.0f &&
                help_records[HELP_RECORD_GADGEBOTS_BOT_PORTS].count == 0) {
                help_request(HELP_GADGEBOTS_BOT_PORTS, HELP_RECORD_GADGEBOTS_BOT_PORTS);
            }
            if (has_gadgebot == 0) {
                break;
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->bot_device_cuboid) == 0) {
                break;
            }
            if (vars->bot_device_door == -1) {
                break;
            }
            if (orxon_mobys[vars->bot_device_door].oclass != MOBY_CLASS_LAB_DOOR) {
                break;
            }
            if (orxon_mobys[vars->bot_device_door].state == LAB_DOOR_IS_OPEN) {
                break;
            }
            /* Not at the first time, only when they come back after 8 to 18 seconds at 60 Hz: last_time counts in units
               of 10 seconds and is set again while they stay here. */
            if (help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].count != 0) {
                since = scale_ticks(gameplay_event_frame_count) -
                        help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].last_time * USAGE_TIME_UNIT;
                if ((int)((float)scale_ticks(18) * 60.0f) < since ||
                    help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].last_time * USAGE_TIME_UNIT == 0) {
                    help_request(HELP_GADGEBOTS_BOT_DEVICE_ORXON, HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON);
                    break;
                }
                if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT >
                    help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].last_time) {
                    help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].last_time =
                        scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                }
                break;
            }
            /* As COUNT_USE, without its test of the count. */
            help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].count++;
            if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT >
                help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].last_time) {
                help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].last_time =
                    scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            }
            help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].level_mask =
                help_records[HELP_RECORD_GADGEBOTS_BOT_DEVICE_ORXON].level_mask | (1 << g_current_level_index) |
                USAGE_ANYWHERE;
            break;
    }
}

extern CheckpointState orxon_checkpoint_level_state; /* checkpoint_level_state of the level */

/* The word with the bit of a moby among those that are gone for good, and whether that bit is set */
#define IS_KILLED(id) ((KILLED_WORD(id) >> ((id) & 0x1F)) & 1)

/* ---- The gun ---- */

/* Vars of the gun. All are places in orxon_mobys, -1 none. */
typedef struct GunVars {
    s32 scene_trigger; /* 0x00 the cutscene trigger that starts with the gun */
    s32 targets[3]; /* 0x04 */
    f32 turn_velocity; /* 0x10 */
    s32 gate; /* 0x14 opens when all targets are gone */
} GunVars;

/* Moby.state of the gun */
enum GunState {
    GUN_STARTS = 0,
    GUN_WAITS = 1,
    GUN_FIRES = 2, /* set by the device with the ten Gadgebots */
    GUN_IS_DONE = 3
};

#define GATE_OPENS 1 /* Moby.state of the gate (gate_update) */
#define IS_LEFT(m) ((m) != 0 && (m)->state != MOBY_FREE && (m)->state != MOBY_DELETED)

/* The gun (MOBY_CLASS_GUN_1346). A device that needs ten Gadgebots sets it to state 2. It turns to the first target
   that is left and fires, one shot for each of the three: two saucers and the wall in the way (measured). Its first
   turn starts the cutscene. When all are gone it opens the gate to the Infobot. Done once, it stays done: on a later
   visit the first two targets are deleted. Its model looks backwards, so its yaw is turned by 180 degrees for the sums.
   */
void gun_update(Moby *moby) {
    GunVars *vars = (GunVars *)moby->pvars;
    int *killed;
    Vec4 velocity;
    Vec4 muzzle;
    Vec4 unused;
    float yaw;
    int state;

    state = moby->state;
    if (state == GUN_WAITS) {
        return;
    }
    if (state < GUN_FIRES) {
        if (state == GUN_STARTS) {
            goto starts;
        }
        return;
    }
    if (state == GUN_FIRES) {
        goto fires;
    }
    if (state == GUN_IS_DONE) {
        goto is_done;
    }
    return;
starts: {
    unsigned short id;
    int signed_id; /* KEPT: the same number twice */
    id = moby->save_id;
    signed_id = (short)id;
    if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0 ||
        ((*(int *)((char *)&level_moby_killed + ((signed_id >> 5) * 4 + (g_current_level_index << 8))) >> (id & 31)) &
         1) != 0) {
        moby->state = GUN_IS_DONE;
        return;
    }
    {
        if (vars->targets[0] == -1) {
            DeleteMoby(moby);
            return;
        }
        vars->turn_velocity = 0.0f;
        moby->state = GUN_WAITS;
        return;
    }
}
fires: {
    unsigned short id;
    int signed_id;
    Moby *target;
    Moby *third;
    id = moby->save_id;
    signed_id = (short)id;
    if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0 ||
        ((*(int *)((char *)&level_moby_killed + ((signed_id >> 5) * 4 + (g_current_level_index << 8))) >> (id & 31)) &
         1) != 0) {
        moby->state = GUN_IS_DONE;
        return;
    }
    {
        Moby *left;
        left = 0;
        if (vars->targets[0] != -1) {
            Moby *first;
            first = &orxon_mobys[vars->targets[0]];
            left = IS_LEFT(first) ? first : 0;
        }
        {
            Moby *found;
            found = left;
            if (left == 0) {
                if (vars->targets[1] != -1) {
                    Moby *second;
                    second = &orxon_mobys[vars->targets[1]];
                    if (IS_LEFT(second)) {
                        found = second;
                    }
                }
            }
            left = found;
        }
        target = left;
    }
    if (target == 0) {
        if (vars->targets[2] != -1) {
            third = &orxon_mobys[vars->targets[2]];
            if (IS_LEFT(third)) {
                target = third;
            }
        }
    }
    if (target != 0) {
        float half_turn = DEG(180);
        moby->rot.z = FastAddRots(moby->rot.z, half_turn);
        yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
        moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(90),
                                 g_frame_time_sq * half_turn, g_frame_time * DEG(45));
        yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
        if (FastDiffRots(moby->rot.z, yaw) < DEG(2.5)) {
            muzzle.f[0] = FastCos(moby->rot.z) * 1.5f;
            muzzle.f[1] = FastSin(moby->rot.z) * 1.5f;
            muzzle.f[2] = 0.0f;
            add_vectors(&unused, &muzzle, &moby->pos); /* the sum goes to `muzzle` */
            BuildSphericalOffset(&velocity, g_frame_time * 40.0f,
                                 fast_atan2(target->pos.x - muzzle.f[0], target->pos.y - muzzle.f[1]),
                                 fast_atan2(vec_distance_xy(&muzzle, &target->pos), target->pos.z - muzzle.f[2]));
            spawn_turret_shot(moby, &muzzle, &velocity, scale_ticks(30));
            /* One shot for each: it never fires at the same one again. */
            if (target == &orxon_mobys[vars->targets[0]]) {
                vars->targets[0] = -1;
            } else if (target == &orxon_mobys[vars->targets[1]]) {
                vars->targets[1] = -1;
            } else {
                vars->targets[2] = -1;
            }
        }
        moby->rot.z = FastAddRots(moby->rot.z, DEG(180));
    } else {
        moby->state = GUN_IS_DONE;
        if (vars->gate != -1) {
            MOBY_AT(orxon_mobys, vars->gate)->state = GATE_OPENS;
            vars->gate = -1;
        }
    }
    if (vars->scene_trigger != -1) {
        MOBY_AT(orxon_mobys, vars->scene_trigger)->command = CAMERA_TRIGGER_STARTS;
        vars->scene_trigger = -1;
    }
    return;
}
is_done: {
    /* One target per frame. BUG: the first one is deleted twice, and the third one is never looked at. */
    unsigned short id;
    Moby *first;
    Moby *left;
    first = 0;
    if (vars->targets[0] != -1) {
        Moby *target = &orxon_mobys[vars->targets[0]];
        if (IS_LEFT(target)) {
            first = target;
        }
    }
    if (first != 0) {
        DeleteMoby(first);
        left = first;
        goto deletes_left;
    }
    if (vars->targets[1] == -1) {
        goto no_second;
    }
    left = &orxon_mobys[vars->targets[1]];
    if (left == 0 || left->state == MOBY_FREE || left->state == MOBY_DELETED) {
        goto no_second;
    }
    goto deletes_left;
no_second:
    left = first;
deletes_left:
    if (left != 0) {
        DeleteMoby(left);
    }
    id = moby->save_id;
    /* KEPT: (short)id >> 5 in two shifts. */
    killed = (int *)((char *)&level_moby_killed +
                     (((int)((unsigned int)id << 16) >> 21) * 4 + (g_current_level_index << 8)));
    *killed |= 1 << (id & 31);
    id = moby->save_id;
    orxon_session_moby_killed[(int)((unsigned int)id << 16) >> 21] |= 1 << (id & 31);
    return;
}
}

/* ---- The gates between the two parts ---- */

/* Vars of gate 1421 */
typedef struct SwingGateVars {
    s32 unk_00; /* 0x00 4 in the level; it opens only when this is above 0 */
    f32 closed_angle; /* 0x04 nothing here reads it */
    s32 timer; /* 0x08 frames */
    s32 cuboid; /* 0x0C it opens when the hero is in here */
    s32 camera; /* 0x10 the path camera that shows it, a row of orxon_camera_descriptors; above 0 or it stays shut */
} SwingGateVars;

/* Moby.state of both gates */
enum PartGateState { PART_GATE_STARTS = 0, PART_GATE_IS_SHUT = 1, PART_GATE_OPENS = 2, PART_GATE_IS_OPEN = 3 };

#define PART_GATE_TIME 90.0f /* frames */
#define SWING_GATE_ANGLE DEG(80)
/* KEPT: level_moby_killed as a table of levels; KILLED_WORD gives other code here. */
#define LEVEL_KILLED(id) (level_moby_killed[g_current_level_index][(short)(id) >> 5])

extern unsigned char hoven_available[]; /* level_available[LEVEL_HOVEN] */

extern int truncate_float_to_s32(float);

/* The door between Clank's part and Ratchet's part (MOBY_CLASS_GATE_1). For Clank it is always open. For Ratchet it
   swings open by 80 degrees in one and a half seconds when they enter its cuboid, or when Hoven is known, and stays
   open.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l10/gameplay/vendor/002df270.c, FUN_L10_002e9648. */
void gate_1_update(Moby *moby) {
    SwingGateVars *vars = (SwingGateVars *)moby->pvars;
    unsigned short id;

    switch (moby->state) {
        case PART_GATE_STARTS:
            moby->update_dist = 255;
            if (hero_vehicle_mode == HERO_AS_RATCHET) {
                id = moby->save_id;
                if (orxon_checkpoint_level_state.mobys.killed[(short)id] == 0 &&
                    ((LEVEL_KILLED(id) >> (id & 31)) & 1) == 0) {
                    vars->closed_angle = moby->rot.y;
                    moby->state = PART_GATE_IS_SHUT;
                    return;
                }
            }
            moby->rot.y = FastAddRots(moby->rot.y, -SWING_GATE_ANGLE);
            moby->state = PART_GATE_IS_OPEN;
            return;
        case PART_GATE_IS_SHUT:
            if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
                goto open;
            }
            id = moby->save_id;
            if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0 ||
                ((LEVEL_KILLED(id) >> (id & 31)) & 1) != 0) {
            open:
                moby->rot.y = FastAddRots(moby->rot.y, -SWING_GATE_ANGLE);
                moby->state = PART_GATE_IS_OPEN;
                return;
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid) == 0 && hoven_available[0] == 0) {
                return;
            }
            if (vars->unk_00 <= 0 || vars->camera <= 0) {
                return;
            }
            id = moby->save_id;
            LEVEL_KILLED(id) |= 1 << (id & 31);
            id = moby->save_id;
            orxon_session_moby_killed[(short)id >> 5] |= 1 << (id & 31);
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid)) {
                start_path_camera(vars->camera);
            }
            vars->timer = truncate_float_to_s32(scale_frames(PART_GATE_TIME));
            moby->state = PART_GATE_OPENS;
            return;
        case PART_GATE_OPENS:
            moby->rot.y = FastAddRots(moby->rot.y, -SWING_GATE_ANGLE / scale_frames(PART_GATE_TIME));
            if (fast_dec_timer(&vars->timer)) {
                moby->state = PART_GATE_IS_OPEN;
            }
            return;
        case PART_GATE_IS_OPEN:
            /* Shut again when it was open only for Clank and the player is Ratchet now. */
            if (hero_vehicle_mode != HERO_AS_RATCHET) {
                return;
            }
            id = moby->save_id;
            if (orxon_checkpoint_level_state.mobys.killed[(short)id] != 0) {
                return;
            }
            if ((((LEVEL_KILLED(id) >> (id & 31)) ^ 1) & 1) == 0) { /* KEPT: the bit is set */
                return;
            }
            moby->rot.y = FastAddRots(moby->rot.y, SWING_GATE_ANGLE);
            moby->state = PART_GATE_STARTS;
            return;
    }
}

/* Vars of gate 1424 */
typedef struct LiftGateVars {
    Vec4A closed; /* 0x00 its place when it is shut */
    s32 camera; /* 0x10 as in SwingGateVars, 0 none */
    s32 timer; /* 0x14 frames */
    u8 pad_18[4];
    s32 lift; /* 0x1C behind it, not updated until then: place in orxon_mobys, 0 none */
} LiftGateVars;

#define LIFT_GATE_WAY 1.5f /* to the side */

extern unsigned char level_available_base[]; /* 3 after level_available */
extern unsigned char help_stats_base[]; /* 43893 before level_moby_killed */
/* KEPT: level_moby_killed from help_stats_base; the function reads both tables from one register. */
#define KILLED_BASE (help_stats_base + 43893)
#define KILLED_WORD_OF(m) (((((short)(m)->save_id >> 5) * 4) + (g_current_level_index << 8)))

/* The sliding door in front of a lift (MOBY_CLASS_GATE_2). It opens 1.5 to the side when Hoven is known, that is
   after Ratchet got the Infobot there; until then the lift behind it does not run. For Clank it is always open. */
void gate_2_update(Moby *m) {
    LiftGateVars *vars = (LiftGateVars *)m->pvars;
    float way[3];
    Vec4A pos;
    unsigned char state = m->state;

    switch (state) {
        case PART_GATE_STARTS:
            m->update_dist = 255;
            vars->closed = (*(Vec4A *)&m->pos);
            if (hero_vehicle_mode != HERO_AS_RATCHET ||
                orxon_checkpoint_level_state.mobys.killed[(short)m->save_id] != 0 ||
                ((*(int *)(KILLED_BASE + KILLED_WORD_OF(m)) >> (m->save_id & 0x1F)) & 1) != 0) {
                way[0] = FastCos(FastAddRots(m->rot.z, DEG(180))) * LIFT_GATE_WAY;
                way[1] = FastSin(FastAddRots(m->rot.z, DEG(180))) * LIFT_GATE_WAY;
                way[2] = 0.0f;
                FastVecAdd(&pos, &vars->closed, way);
                m->state = PART_GATE_IS_OPEN;
                (*(Vec4A *)&m->pos) = pos;
            } else {
                if (vars->lift > 0) {
                    orxon_mobys[vars->lift].flags |= MOBY_NO_UPDATE;
                }
                m->state = PART_GATE_IS_SHUT;
            }
            break;
        case PART_GATE_IS_SHUT: {
            unsigned char *killed;
            if (hero_vehicle_mode != HERO_AS_RATCHET ||
                orxon_checkpoint_level_state.mobys.killed[(short)m->save_id] != 0 ||
                ((*(int *)((killed = KILLED_BASE) + KILLED_WORD_OF(m)) >> (m->save_id & 0x1F)) & 1) != 0) {
                /* BUG: open now, but it is put at the place where it is shut. */
                (*(Vec4A *)&m->pos) = vars->closed;
                m->state = PART_GATE_IS_OPEN;
                if (vars->lift > 0) {
                    orxon_mobys[vars->lift].flags &= (u16)~MOBY_NO_UPDATE;
                }
            } else if (level_available_base[9] != 0) { /* level_available[LEVEL_HOVEN] */
                if (vars->lift > 0) {
                    orxon_mobys[vars->lift].flags &= (u16)~MOBY_NO_UPDATE;
                }
                /* KEPT: `state` is 1 here. */
                *(int *)(killed + KILLED_WORD_OF(m)) |= state << (m->save_id & 0x1F);
                orxon_session_moby_killed[(short)m->save_id >> 5] |= state << (m->save_id & 0x1F);
                if (vars->camera > 0) {
                    start_path_camera(vars->camera);
                }
                vars->timer = truncate_float_to_s32(scale_frames(PART_GATE_TIME));
                m->state = PART_GATE_OPENS;
            }
            break;
        }
        case PART_GATE_OPENS:
            way[0] = FastCos(FastAddRots(m->rot.z, DEG(180))) * LIFT_GATE_WAY *
                     IntToFloat(truncate_float_to_s32(scale_frames(PART_GATE_TIME)) - vars->timer) /
                     scale_frames(PART_GATE_TIME);
            way[1] = FastSin(FastAddRots(m->rot.z, DEG(180))) * LIFT_GATE_WAY *
                     IntToFloat(truncate_float_to_s32(scale_frames(PART_GATE_TIME)) - vars->timer) /
                     scale_frames(PART_GATE_TIME);
            way[2] = 0.0f;
            FastVecAdd(&pos, &vars->closed, way);
            (*(Vec4A *)&m->pos) = pos;
            if (fast_dec_timer(&vars->timer)) {
                m->state = PART_GATE_IS_OPEN;
            }
            break;
        case PART_GATE_IS_OPEN:
            /* Shut again when it was open only for Clank and the player is Ratchet now. */
            if (hero_vehicle_mode == HERO_AS_RATCHET &&
                orxon_checkpoint_level_state.mobys.killed[(short)m->save_id] == 0 &&
                (((*(int *)(KILLED_BASE + KILLED_WORD_OF(m)) >> (m->save_id & 0x1F)) ^ 1) & 1)) {
                (*(Vec4A *)&m->pos) = vars->closed;
                m->state = PART_GATE_STARTS;
            }
            break;
    }
}

/* ---- Sparks, drips and smoke ---- */

/* Vars of an emitter: one source at the moby, or one at each point of a path */
typedef struct EmitterVars {
    s32 sort; /* 0x00 enum EmitterSort */
    s32 path; /* 0x04 place in orxon_paths, -1: at the moby */
    s16 timers[32]; /* 0x08 of each source: frames until the next particle */
    s16 bursts[32]; /* 0x48 of each source: frames that are left of a burst; below 0 of a pause */
    f32 ground_height; /* 0x88 the z of the ground below the moby, for drips. For a path it is in w of its points. */
} EmitterVars;

enum EmitterSort { EMITS_SPARKS = 0, EMITS_DRIPS = 1, EMITS_SMOKE = 2 };

/* Moby.state of it */
enum EmitterState { EMITTER_STARTS = 0, EMITTER_SPARKS = 1, EMITTER_DRIPS = 2, EMITTER_SMOKES = 3 };

#define EMITTER_MAX_SOURCES 32

extern void emit_burst_spark_particle(void *, short *, short *);
/* KEPT: emit_falling_drip_particle with the height first; the order shows in the code. */
extern void emit_falling_drip_particle_v(float height, void *pos, short *timer,
                                         short *burst) __asm__("func_L10_002EBDC8");
extern void emit_timed_smoke_particle(void *, short *);

/* Sparks, drips or smoke, from one place or from up to 32 points of a path. For drips it first finds the ground below
   each point. */
void configurable_particle_emitter_update(Moby *m) {
    EmitterVars *vars = (EmitterVars *)m->pvars;
    switch (m->state) {
        case EMITTER_STARTS:
            switch (vars->sort) {
                case EMITS_SPARKS:
                    m->state = EMITTER_SPARKS;
                    break;
                case EMITS_DRIPS:
                    if (vars->path != -1) {
                        LevelPath *path = orxon_paths[vars->path];
                        Vec4A *point = path->points;
                        int count = path->count;
                        if (count > EMITTER_MAX_SOURCES) {
                            count = EMITTER_MAX_SOURCES;
                        }
                        if (count > 0) {
                            int left = count;
                            float *height = &path->points[0].w;
                            do {
                                *height = probe_ground_height(point, 0, 0.5f);
                                point++;
                                height += 4;
                            } while (--left);
                        }
                    } else {
                        vars->ground_height = probe_ground_height(&m->pos, 0, 0.5f);
                    }
                    m->state = EMITTER_DRIPS;
                    break;
                case EMITS_SMOKE:
                    m->state = EMITTER_SMOKES;
                    break;
            }
            break;
        case EMITTER_SPARKS:
            if (vars->path == -1) {
                emit_burst_spark_particle(&m->pos, &vars->timers[0], &vars->bursts[0]);
            } else {
                LevelPath *path = orxon_paths[vars->path];
                int count = path->count;
                if (count > EMITTER_MAX_SOURCES) {
                    count = EMITTER_MAX_SOURCES;
                }
                if (count > 0) {
                    short *burst = &vars->bursts[0];
                    short *timer = &vars->timers[0];
                    Vec4A *point = path->points;
                    int left = count;
                    do {
                        emit_burst_spark_particle(point, timer, burst);
                        timer++;
                        ++burst;
                        --left;
                        point++;
                    } while (left);
                }
            }
            break;
        case EMITTER_DRIPS:
            if (vars->path == -1) {
                emit_falling_drip_particle_v(vars->ground_height, &m->pos, &vars->timers[0], &vars->bursts[0]);
            } else {
                LevelPath *path = orxon_paths[vars->path];
                int count = path->count;
                if (count > EMITTER_MAX_SOURCES) {
                    count = EMITTER_MAX_SOURCES;
                }
                if (count > 0) {
                    float *height = &path->points[0].w;
                    short *burst = &vars->bursts[0];
                    short *timer = &vars->timers[0];
                    Vec4A *point = path->points;
                    int left = count;
                    do {
                        emit_falling_drip_particle_v(*height, point, timer, burst);
                        height += 4;
                        ++burst;
                        ++timer;
                        --left;
                        point++;
                    } while (left);
                }
            }
            break;
        case EMITTER_SMOKES:
            if (vars->path == -1) {
                emit_timed_smoke_particle(&m->pos, &vars->timers[0]);
            } else {
                LevelPath *path = orxon_paths[vars->path];
                int count = path->count;
                if (count > EMITTER_MAX_SOURCES) {
                    count = EMITTER_MAX_SOURCES;
                }
                if (count > 0) {
                    short *timer = &vars->timers[0];
                    Vec4A *point = path->points;
                    int left = count;
                    do {
                        emit_timed_smoke_particle(point, timer);
                        ++timer;
                        --left;
                        point++;
                    } while (left);
                }
            }
            break;
    }
}

/* The sparks. Speeds and the spread are per second, times and pauses in frames; the two colours of a pair are mixed. */
extern float spark_start_speed_z SDATA(orxon_spark_start_rise_speed_gp),
    spark_spread SDATA(orxon_spark_end_spread_speed_gp), spark_end_speed_z SDATA(orxon_spark_end_rise_speed_gp),
    spark_start_size_min SDATA(orxon_spark_start_size_min_gp),
    spark_start_size_max SDATA(orxon_spark_start_size_max_gp), spark_end_size_min SDATA(orxon_spark_end_size_min_gp),
    spark_end_size_max SDATA(orxon_spark_end_size_max_gp), spark_time_spread SDATA(orxon_spark_time_spread);
extern int spark_pause_min SDATA(orxon_spark_pause_ticks_min), spark_pause_max SDATA(orxon_spark_pause_ticks_max),
    spark_burst_min SDATA(orxon_spark_burst_ticks_min), spark_burst_max SDATA(orxon_spark_burst_ticks_max),
    spark_in_time SDATA(orxon_spark_in_ticks), spark_mid_time SDATA(orxon_spark_mid_ticks),
    spark_out_time SDATA(orxon_spark_out_ticks), spark_start_color_a SDATA(orxon_spark_start_color_a),
    spark_start_color_b SDATA(orxon_spark_start_color_b), spark_end_color_a SDATA(orxon_spark_end_color_a),
    spark_end_color_b SDATA(orxon_spark_end_color_b), spark_interval_min SDATA(orxon_spark_interval_min),
    spark_interval_max SDATA(orxon_spark_interval_max);

/* Sparks in bursts: `burst` counts up to 0 during a pause and then down through a burst, in which a spark comes each
   time `timer` is over. Nothing happens more than 32 from the camera, and less outside the view. */
void emit_burst_spark_particle(void *pos, short *timer, short *burst) {
    Vec4A bounds;
    Vec4A velocity;
    Vec4A end_velocity;
    float scale;
    int in_time, mid_time, out_time, color;
    if (*burst >= 0) {
        if (FastDecTimer(burst)) {
            *burst = -truncate_float_to_s32(random_float_between((float)spark_pause_min, (float)spark_pause_max));
            return;
        }
    } else {
        if (++*burst != 0) {
            return;
        }
        *burst = truncate_float_to_s32(random_float_between((float)spark_burst_min, (float)spark_burst_max));
    }
    if (32.0f < fast_vec_dist(orxon_camera_pos, pos)) {
        return;
    }
    qcopy(&bounds, pos);
    bounds.w = 2.0f;
    if (FastBSphereCheck(&bounds, 32.0f) == -1 && random_integer_below(3) != 0) {
        return;
    }
    if (!FastDecTimer(timer)) {
        return;
    }
    clear_vector(&velocity);
    velocity.z = spark_start_speed_z * g_frame_time;
    random_vector(&end_velocity, 0.0f, spark_spread * g_frame_time);
    end_velocity.z += spark_end_speed_z * g_frame_time;
    velocity.w = random_float_between(spark_start_size_min, spark_start_size_max);
    end_velocity.w = random_float_between(spark_end_size_min, spark_end_size_max);
    scale = random_float_between(1.0f - spark_time_spread, spark_time_spread + 1.0f);
    in_time = truncate_float_to_s32((float)spark_in_time * scale);
    mid_time = truncate_float_to_s32((float)spark_mid_time * scale);
    out_time = truncate_float_to_s32((float)spark_out_time * scale);
    color = FastTweenColor(spark_start_color_a, spark_start_color_b, random_float_between(0.0f, 1.0f));
    PartType02Spawn(pos, &velocity, &end_velocity, color,
                    FastTweenColor(spark_end_color_a, spark_end_color_b, random_float_between(0.0f, 1.0f)), in_time,
                    mid_time, out_time, -1);
    *timer = truncate_float_to_s32(random_float_between((float)spark_interval_min, (float)spark_interval_max));
}

/* The smoke, with the same sort of numbers */
extern float smoke_start_speed_z SDATA(orxon_smoke_start_speed_z), smoke_spread SDATA(orxon_smoke_end_spread_speed),
    smoke_end_speed_z SDATA(orxon_smoke_end_speed_z), smoke_start_size_min SDATA(orxon_smoke_start_size_min),
    smoke_start_size_max SDATA(orxon_smoke_start_size_max), smoke_end_size_min SDATA(orxon_smoke_end_size_min),
    smoke_end_size_max SDATA(orxon_smoke_end_size_max), smoke_time_spread SDATA(orxon_smoke_time_spread);
extern int smoke_in_time SDATA(orxon_smoke_in_ticks), smoke_mid_time SDATA(orxon_smoke_mid_ticks),
    smoke_out_time SDATA(orxon_smoke_out_ticks), smoke_start_color_a SDATA(orxon_smoke_start_color_a),
    smoke_start_color_b SDATA(orxon_smoke_start_color_b), smoke_end_color_a SDATA(orxon_smoke_end_color_a),
    smoke_end_color_b SDATA(orxon_smoke_end_color_b), smoke_interval_min SDATA(orxon_smoke_interval_min),
    smoke_interval_max SDATA(orxon_smoke_interval_max);

/* Smoke: one puff each time `timer` is over, within 32 of the camera, and less outside the view. */
void emit_timed_smoke_particle(void *pos, short *timer) {
    Vec4A bounds;
    Vec4A velocity;
    Vec4A end_velocity;
    float scale;
    int in_time, mid_time, out_time, color;
    if (32.0f < fast_vec_dist(orxon_camera_pos, pos)) {
        return;
    }
    qcopy(&bounds, pos);
    bounds.z += 6.0f;
    bounds.w = 5.0f;
    if (FastBSphereCheck(&bounds, 32.0f) == -1 && random_integer_below(3) != 0) {
        return;
    }
    if (!FastDecTimer(timer)) {
        return;
    }
    clear_vector(&velocity);
    velocity.z = smoke_start_speed_z * g_frame_time;
    random_vector(&end_velocity, 0.0f, smoke_spread * g_frame_time);
    end_velocity.z += smoke_end_speed_z * g_frame_time;
    velocity.w = random_float_between(smoke_start_size_min, smoke_start_size_max);
    end_velocity.w = random_float_between(smoke_end_size_min, smoke_end_size_max);
    scale = random_float_between(1.0f - smoke_time_spread, smoke_time_spread + 1.0f);
    in_time = truncate_float_to_s32((float)smoke_in_time * scale);
    mid_time = truncate_float_to_s32((float)smoke_mid_time * scale);
    out_time = truncate_float_to_s32((float)smoke_out_time * scale);
    color = FastTweenColor(smoke_start_color_a, smoke_start_color_b, random_float_between(0.0f, 1.0f));
    PartType02Spawn(pos, &velocity, &end_velocity, color,
                    FastTweenColor(smoke_end_color_a, smoke_end_color_b, random_float_between(0.0f, 1.0f)), in_time,
                    mid_time, out_time, -1);
    *timer = truncate_float_to_s32(random_float_between((float)smoke_interval_min, (float)smoke_interval_max));
}

/* The drips */
extern float drip_time_spread SDATA(orxon_drip_time_spread_gp), drip_gravity SDATA(orxon_drip_gravity_gp),
    drip_fall_time_scale SDATA(orxon_drip_fall_time_scale_gp), drip_spread SDATA(orxon_drip_spread_speed_gp),
    drip_start_size_min SDATA(orxon_drip_start_size_min_gp), drip_start_size_max SDATA(orxon_drip_start_size_max_gp),
    drip_end_size_min SDATA(orxon_drip_end_size_min_gp), drip_end_size_max SDATA(orxon_drip_end_size_max_gp);
extern int drip_pause_min SDATA(orxon_drip_pause_ticks_min_gp), drip_pause_max SDATA(orxon_drip_pause_ticks_max_gp),
    drip_burst_max SDATA(orxon_drip_burst_ticks_max_gp), drip_in_time SDATA(orxon_drip_in_ticks_gp),
    drip_out_time SDATA(orxon_drip_out_ticks_gp), drip_start_color_a SDATA(orxon_drip_start_color_a),
    drip_start_color_b SDATA(orxon_drip_start_color_b), drip_end_color_a SDATA(orxon_drip_end_color_a),
    drip_end_color_b SDATA(orxon_drip_end_color_b), drip_texture SDATA(orxon_drip_texture),
    drip_interval_min SDATA(orxon_drip_interval_min_gp), drip_interval_max SDATA(orxon_drip_interval_max_gp);
/* The US version has it at an address of its own that the tools cannot find. */
#if defined(VERSION_US)
extern int drip_burst_min SDATA(D_U_L10_0016203C);
#else
extern int drip_burst_min SDATA(orxon_drip_burst_ticks_min);
#endif

/* Drips in bursts, as emit_burst_spark_particle. BUG: a drip lives as long as it takes to
   fall `height`, but the caller gives the z of the ground there, not how far it is below. */
void emit_falling_drip_particle(void *pos, short *timer, short *burst, float height) {
    Vec4A bounds;
    Vec4A velocity;
    Vec4A end_velocity;
    float scale;
    int in_time, out_time, fall_time, color;
    if (*burst >= 0) {
        if (FastDecTimer(burst)) {
            *burst = -truncate_float_to_s32(random_float_between((float)drip_pause_min, (float)drip_pause_max));
            return;
        }
    } else {
        if (++*burst != 0) {
            return;
        }
        *burst = truncate_float_to_s32(random_float_between((float)drip_burst_min, (float)drip_burst_max));
    }
    qcopy(&bounds, pos);
    bounds.w = 3.0f;
    bounds.z -= 4.0f;
    if (FastBSphereCheck(&bounds, 32.0f) == -1) {
        return;
    }
    if (!FastDecTimer(timer)) {
        return;
    }
    scale = random_float_between(1.0f - drip_time_spread, drip_time_spread + 1.0f);
    in_time = truncate_float_to_s32((float)drip_in_time * scale);
    out_time = truncate_float_to_s32((float)drip_out_time * scale);
    fall_time = truncate_float_to_s32(square_root((height + height) / (drip_gravity * g_frame_time_sq)) *
                                      drip_fall_time_scale * scale);
    clear_vector(&velocity);
    random_vector(&end_velocity, 0.0f, drip_spread * g_frame_time);
    end_velocity.z -= drip_gravity * g_frame_time_sq * (float)fall_time;
    velocity.w = random_float_between(drip_start_size_min, drip_start_size_max);
    end_velocity.w = random_float_between(drip_end_size_min, drip_end_size_max);
    color = FastTweenColor(drip_start_color_a, drip_start_color_b, random_float_between(0.0f, 1.0f));
    PartType02Spawn(pos, &velocity, &end_velocity, color,
                    FastTweenColor(drip_end_color_a, drip_end_color_b, random_float_between(0.0f, 1.0f)), in_time,
                    fall_time, out_time, drip_texture);
    *timer = truncate_float_to_s32(random_float_between((float)drip_interval_min, (float)drip_interval_max));
}
/* ---- Small things ---- */

extern CutsceneState orxon_cutscene_state;

/* Effects of the cutscenes of Orxon: sparks around the Infobot in scenes 3, 5, 6 and 7. */
void infobot_sparks_update_l10(Moby *m) {
    switch (m->state) {
        case MOBY_STARTS:
            m->update_dist = 255;
            m->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (orxon_game_mode == GAME_MODE_CUTSCENE) {
                if (orxon_cutscene_state.scene == 3 || orxon_cutscene_state.scene == 5 ||
                    orxon_cutscene_state.scene == 6 || orxon_cutscene_state.scene == 7) {
                    int scene = orxon_cutscene_state.scene;
                    int actor; /* which one is the Infobot */
                    actor = 0;
                    if (scene == 3) {
                        actor = 1;
                    } else if (scene == 5 || scene == 6) {
                        actor = 2;
                    } else if (scene == 7) {
                        actor = 3;
                    }
                    spawn_infobot_glow(orxon_cutscene_state.mobys[actor]);
                }
            }
            break;
    }
}

/* Moby.state of the two things that break */
enum PropState { PROP_STARTS = 0, PROP_STANDS = 1, PROP_BREAKS = 2 };

#define PROP_PIECE_CLASS 1858
#define BROKEN_PROP_CLASS 1857
#define BROKEN_WALL_TOP_CLASS 1921

/* Something that breaks into pieces at the first hit: a sound, bolts, up to twelve pieces. */
void shattering_prop_update_l10(Moby *m) {
    int is_hit = 0;
    HitMessage *hit = MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
    switch (m->state) {
        case PROP_STARTS:
            m->state = PROP_STANDS;
            break;
        case PROP_STANDS:
            if (hit != 0 && hit->damage > 0.0f) {
                is_hit = 1;
            }
            if (is_hit) {
                m->state = PROP_BREAKS;
            }
            break;
        case PROP_BREAKS:
            Moby_PlaySound(0, 0, m);
            spawn_proximity_gated_bolts(m);
            spawn_moby_break_fragments(m, PROP_PIECE_CLASS, 1, PROP_PIECE_CLASS, 1, 11, 2);
            DeleteMoby(m);
            break;
    }
}

/* As shattering_prop_update_l10, for class 1856, but it leaves its broken model in place of pieces. */
void breakable_prop_update_l10(Moby *moby) {
    int is_hit = 0;
    HitMessage *hit = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case PROP_STARTS:
            moby->state = PROP_STANDS;
            break;
        case PROP_STANDS:
            if (hit != 0) {
                if (0.0f < hit->damage) {
                    is_hit = 1;
                }
            }
            if (is_hit != 0) {
                moby->state = PROP_BREAKS;
            }
            break;
        case PROP_BREAKS:
            Moby_PlaySound(0, 0, moby);
            spawn_proximity_gated_bolts(moby);
            spawn_moby_from_placement(moby, BROKEN_PROP_CLASS);
            DeleteMoby(moby);
            break;
    }
}

/* Puts the second part of the broken wall in the place of the one that the gun destroyed, at height 59. */
Moby *spawn_destruction_replacement_moby(Moby *wall) {
    Moby *moby = CreateMoby(BROKEN_WALL_TOP_CLASS);
    if (moby != 0) {
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        *(int *)&moby->rot.x = 0;
        *(int *)&moby->rot.y = 0;
        moby->rot.z = wall->rot.z;
        moby->light = wall->light;
        qcopy(&moby->pos, &wall->pos);
        moby->pos.z = 59.0f;
        moby_build_matrix(moby);
    }
    return moby;
}
