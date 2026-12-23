/* What the hero throws, and two gadgets: the Doom Bots (class DOOM_BOT), the Trespasser, the gloves that throw mines
   (MINE_GLOVE), bombs (BOMB_GLOVE) and the ball of the Glove of Doom (GLOVE_OF_DOOM), the Decoy (DECOY and
   GOLD_DECOY), ammo that lies around, and the Swingshot with its hook (SWINGSHOT, SWINGSHOT_HOOK).

   The Decoy Glove is in another file; it calls spawn_decoy and throw_decoy. Mines and bombs in
   flight are in mine_bomb_and_debris.c, the ball of the Glove of Doom in morphoray_chicken_and_drones.c, and how a Doom
   Bot chooses its way in walloper_and_beam_effects.c. docs/game/weapons.md tells it all together. Starts at
   0x002C12B0. */
#include "common.h"
#include "enums/item_id.h"
#include "structs/records.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/moby_ground_collision.h"
#include "data/executable.h"
#include "data/shared_levels.h"
#include "game/math/fastfunc.h"
#include "structs/collision.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/walloper_and_beam_effects.h"
#include "overlays/shared/morphoray_chicken_and_drones.h"
#include "overlays/shared/effect_particle_updates.h"
#include "core/libc/printf_rand.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"
#include "overlays/shared/frame_counts.h"
#include "enums/ground_type.h"
#include "enums/game_mode.h"
#include "pvars/ammo_pickup.h"
#include "pvars/decoy.h"
#include "pvars/doom_ball.h"
#include "pvars/doom_bot.h"
#include "pvars/glove.h"
#include "pvars/mine.h"
#include "structs/camera.h"
#include "structs/hit_message.h"
#include "structs/item_def.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/world_quad.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/hit_response.h"

extern Hero g_hero;
extern PadState g_controller_state;
extern CameraSystem gCameraLvl;
extern CollisionHit coll_hit_result;
extern Vec4 level_coll_hit_point; /* coll_hit_result.point */
extern Vec4 level_coll_resolved_pos; /* coll_hit_result.pushed */
extern Vec4 coll_hit_normal; /* coll_hit_result.normal */
extern Moby *g_coll_hit_moby; /* coll_hit_result.moby */
extern Vec4 level_camera_pos; /* gCameraLvl.pos */
extern Moby *coll_sphere_moby_hits[];
extern Moby *active_mobies[];
extern Moby *moby_array_start MACRO_ADDR;
extern s16 decoy_list[]; /* [0]: how many; then their places in moby_array_start */
extern s16 thrown_mine_list[];

extern int pad_held; /* g_controller_state.held */
extern u32 pad0_pressed; /* g_controller_state.pressed */

extern int weapon_ammo_counts[]; /* by ItemId */
extern u8 gold_weapon_purchased[40]; /* by ItemId */
extern u8 hero_globals_base[] NOT_SDA;
extern u8 bomb_glove_aimed_range_modifier[]; /* gold_weapon_purchased[ITEM_BOMB_GLOVE] */
extern MoveUsage item_usage[]; /* by ItemId */
extern char help_stats_base[];
extern ItemDef item_defs[] NOT_SDA;
extern VendorItemPrice item_price_table[];

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float inv_frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern int level_game_mode MACRO_ADDR;
extern int level_game_mode_gp SDATA(D_L00_0015F6A8);
extern int level_frame_count MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int ammo_pickup_sound_frame MACRO_ADDR;

extern int truncate_float_to_s32(float);
extern void *libc_memset(void *, int, unsigned int);

#define HIT_MOBY ((Moby *)coll_hit_result.moby)

#define IS_GONE(moby) ((moby) == 0 || (moby)->state == MOBY_FREE || (moby)->state == MOBY_DELETED)

/* A moby this close to the edge of the level is deleted. */
#define OUT_OF_LEVEL(pos) \
    ((pos).x < 2.0f || (pos).x > 1021.0f || (pos).y < 2.0f || (pos).y > 1021.0f || (pos).z < 2.0f || (pos).z > 1021.0f)

/* Goes over to the animation, unless it plays already. */
#define BLEND_TO(moby, anim, ticks) \
    if ((moby)->next_seq != (anim)) \
        MobyBlendAnimation(moby, anim, 0, scale_ticks(ticks));

/* ---- Doom Bots ---- */

/* DoomBotVars.max_speed */
#define BOT_RUN_SPEED 0.1f
#define BOT_HOP_SPEED 0.066f
#define BOT_WALK_SPEED 0.0273f

extern char doom_bot_state_0_text[] __asm__("D_L00_001E9EC8");
extern char doom_bot_state_13_text[] __asm__("D_L00_001E9EF0");

extern int move_moby_with_collision_integer_radius_v(void *, void *, int, int, float,
                                                     float) __asm__("func_L00_00259B08");
extern int coll_line_v(void *, void *, int, void *, int) __asm__("func_L00_001EFFF0");
extern void spawn_explosion_v(void *, void *, void *, float, float, int, int, int, float, float, float, int, float,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");

extern int coll_sphere_v(void *, float, int, void *) __asm__("func_L00_001F10E0");

#define HIT_BOT_MASK 0x800001 /* HitInfo.flags of the hits that a Doom Bot looks at */
#define MAX_TROUBLE 4000 /* DoomBotVars.trouble: more than this, and it explodes; each time it gets stuck costs 500 */

/* Animations (Moby.seq). */
#define DOOM_BOT_ANIM_WALKS 6

/* Doom Bot: one frame.
   It falls out of its ball, walks about until it sees a creature, runs after it and explodes next to it, or after a
   minute. It also explodes when it is hit, or when it got stuck too often. With the gold glove it is twice as big
   and its blast reaches further. */
void doom_bot_update(Moby *m) {
    Vec4 scratch[4];
    float clearance;
    DoomBotVars *vars;
    Moby *target;
    MobyTargetInfo *info;
    float scale, speed, z, height, reach, angle, distance;
    int blocked, move_flags, count, result;
    unsigned char old_state;
    if (!m || !(vars = (DoomBotVars *)m->pvars))
        return;
    /* Not to be seen in a scene. */
    if (level_game_mode_gp == 2) {
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    if (OUT_OF_LEVEL(m->pos)) {
        DeleteMoby(m);
        return;
    }
    if (MobyGetHitMessage(m, HIT_BOT_MASK, 0))
        m->state = DOOM_BOT_EXPLODES;
    {
        u8 *gold = gold_weapon_purchased;
        /* The gold ones: twice the size, 1.5 times the speed. They grow after they are let out. */
        scale = IntToFloat(gold[ITEM_GLOVE_OF_DOOM]) + 1.0f;
        m->scale += (m->pclass->scale * scale - m->scale) * 0.05f;
        speed = IntToFloat(gold[ITEM_GLOVE_OF_DOOM]) * 0.5f + 1.0f;
        if (m->seq == 0 || m->seq == DOOM_BOT_ANIM_WALKS || m->seq == 7)
            m->anim_speed = speed / scale;
        else
            m->anim_speed = 1.0f;
    }
    if (m->state != DOOM_BOT_EXPLODES) {
        /* How it walks: Hero.bot_walk and bot_hop are the place where the walking code reads it. */
        int radius = truncate_float_to_s32(scale * 183.296f) + 1;
        Hero *hero = &g_hero;
        hero->bot_walk.radius = radius;
        hero->bot_walk.pos_height = 0;
        hero->bot_walk.height = scale * 0.198f + 0.02f;
        if (m->state == DOOM_BOT_STARTS) {
            float frame, turn;
            libc_memset(&hero->bot_hop, 0, 64);
            frame = frame_scale;
            hero->bot_walk.max_step_up = hero->bot_walk.max_step_down = scale * 0.25f;
            vars->turn_velocity = frame * 0.2f;
            turn = scale * 0.01f * frame;
            vars->speed = turn;
            hero->bot_walk.braking = 0.3f;
            hero->bot_walk.max_speed = 2.7f;
            hero->bot_walk.acceleration = turn;
            *(int *)&hero->bot_walk.fall_speed = 0;
            vars->max_speed = frame * BOT_HOP_SPEED * speed;
            hero->bot_hop.start_anim = 2;
            hero->bot_hop.air_anim = 3;
            hero->bot_hop.land_anim = 4;
            hero->bot_walk.walk_angle = DEG(180);
            hero->bot_walk.turn_damping = frame * 0.01f;
            hero->bot_walk.turn_accel = frame * 0.02f;
            hero->bot_walk.turn_max = frame * 0.045f;
            hero->bot_hop.gravity = g_frame_time_sq * 29.7f;
            hero->bot_hop.max_speed = scale * 0.1f;
            hero->bot_hop.start_anim_time = 7.5f;
            hero->bot_hop.land_frames = 11.5f;
            hero->bot_hop.turn_accel = frame * 0.02f;
            hero->bot_hop.turn_damping = frame * 0.01f;
            hero->bot_hop.turn_max = frame * 0.045f;
            vars->target = 0;
            m->state = DOOM_BOT_FALLS;
            vars->trouble = 0;
            vars->max_speed = frame_scale * BOT_RUN_SPEED * speed;
            load_bot_walk(vars);
            load_bot_hop(vars);
            BLEND_TO(m, 5, 5)
        }
        if (m->state == DOOM_BOT_OFF) {
            if (IS_GONE(vars->owner) || OUT_OF_LEVEL(m->pos)) {
                DeleteMoby(m);
                return;
            }
            return;
        }
        /* After a minute it explodes. */
        vars->age++;
        if (scale_ticks(60 * 60) < vars->age)
            m->state = DOOM_BOT_EXPLODES;
        fast_dec_timer(&vars->trouble);
        qcopy(&vars->last_pos, &m->pos);
        /* It is in something: a creature sets it off, a wall flings it out. */
        if (probe_moby_raised_sphere_collision(m, 5, 0)) {
            if (HIT_MOBY && coll_hit_result.surface < 0 && (HIT_MOBY->flags & MOBY_IS_TARGET) && HIT_MOBY->pclass &&
                HIT_MOBY->pclass->type == MOBY_TYPE_CREATURE) {
                m->state = DOOM_BOT_EXPLODES;
            } else if (!HIT_MOBY || coll_hit_result.surface < 0) {
                z = m->pos.z;
                qcopy_nc(&m->pos, &coll_hit_result.pushed);
                if (absolute_float(m->pos.z - z) > 0.6f)
                    m->pos.z = z + 0.01f;
                qcopy(&vars->velocity, &coll_hit_result.normal);
                clamp_vec_length(&vars->velocity, &vars->velocity, frame_scale * 0.05f);
                clamp_vec_length_xy(frame_scale * 0.05f, &vars->velocity, &vars->velocity);
                m->state = DOOM_BOT_FLUNG;
                if (vars->target) {
                    /* Thrown on its way to a target: another target next time, and closer to giving up. */
                    vars->last_target = vars->target;
                    vars->trouble += 500;
                }
                BLEND_TO(m, 5, 5)
            }
        }
        if (m->pos.z < 0.1f) {
            DeleteMoby(m);
            return;
        }
        if (vars->trouble > MAX_TROUBLE)
            m->state = DOOM_BOT_EXPLODES;
    }
    /* It goes with the ground when that moves or turns. */
    if (probe_ground_height(&m->pos, 0, 0.5f) != 0 && g_coll_hit_moby)
        RotateWithMoby(m, g_coll_hit_moby, &m->pos, &m->rot, &m->pos, &m->rot);
    switch (m->state) {
        case DOOM_BOT_STARTS:
            STUB_printf(doom_bot_state_0_text);
            m->state = DOOM_BOT_WAITS;
            break;
        case DOOM_BOT_FLUNG: {
            Hero *hero;
            /* It flies until its animation is over and it lies on the ground. */
            FastVecAdd(&scratch[0], &m->pos, &vars->velocity);
            vars->velocity.f[2] -= g_frame_time_sq * 9.0f;
            load_bot_walk(vars);
            hero = &g_hero;
            blocked = move_moby_with_collision_integer_radius_v(m, &vars->velocity, hero->bot_walk.radius, 0,
                                                                scale * 0.7f, hero->bot_walk.pos_height) &
                      2;
            if (blocked) {
                vars->velocity.f[2] = 0;
                FastVecScale(&vars->velocity, &vars->velocity, 0.5f);
            }
            clamp_vec_length_xy(frame_scale * 0.05f, &vars->velocity, &vars->velocity);
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (!blocked) {
                    BLEND_TO(m, 5, 5)
                } else
                    m->state = DOOM_BOT_STANDS;
            }
            goto Falling;
        }
        case DOOM_BOT_WAITS:
        case DOOM_BOT_STATE_9:
        case DOOM_BOT_STATE_10:
            if (m->anim_flags & MOBY_ANIM_LOOPED)
                m->state = DOOM_BOT_STANDS;
            goto Contact;
        case DOOM_BOT_STANDS:
        case DOOM_BOT_STATE_3:
        case DOOM_BOT_RUNS:
        case DOOM_BOT_WALKS: {
            target = vars->target;
            if (target && target->state != MOBY_FREE && target->state != MOBY_DELETED) {
                height = target->pos.z;
                info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target);
                reach = speed;
                if (info) {
                    reach = speed + IntToFloat(info->radius) * 0.125f;
                    height += info->aim_height;
                }
                /* At the target: explode. Nearly there: a hop at it is prepared, but the state is set to
                   DOOM_BOT_RUNS below, so it runs on. */
                if (fast_vec_dist(&m->pos, &vars->target->pos) < reach &&
                    coll_sphere_v(&m->pos, speed, COLL_NO_LEVEL, m)) {
                    m->state = DOOM_BOT_EXPLODES;
                    break;
                }
                if (vec_distance_xy(&m->pos, &vars->target->pos) < reach * 0.5f &&
                    absolute_float(height - (m->pos.z + speed * 0.1f)) < reach * 0.5f) {
                    load_bot_hop(vars);
                    initialize_moby_hop_trajectory(m, &g_hero.bot_hop, &vars->target->pos);
                    store_bot_hop(vars);
                    qcopy(&vars->goal, &vars->target->pos);
                    vars->max_speed = frame_scale * BOT_HOP_SPEED * speed;
                    BLEND_TO(m, 0, 2)
                    m->state = DOOM_BOT_TURNS;
                }
            }
            /* Now and then look for a better target. */
            qcopy(&scratch[0], &m->pos);
            scratch[0].f[2] += scale * 0.3f;
            if (random_integer_below(4) == 0)
                vars->target = select_doom_bot_target(m, &scratch[0], &m->rot, vars->last_target, 1);
            vars->max_speed = frame_scale * BOT_RUN_SPEED * speed;
            m->state = DOOM_BOT_RUNS;
            /* None: any way that is free. */
            if (!vars->target) {
                angle = random_float_between(-DEG(180), DEG(180));
                if (random_integer_below(4) == 0) {
                    float step_height = scale * 0.35f;
                    float range = 4.0f;
                    float radius = IntToFloat(g_hero.bot_walk.radius) * (1.0f / 1024.0f);
                    vars->yaw = select_moby_heading_by_collision_probes(m, &m->pos, angle, 1.84799564f, range,
                                                                        step_height, 4.0f, 0, &clearance, radius);
                } else
                    clearance = 5.0f;
            }
            /* The target is gone or no longer one. */
            if (vars->target && vars->target != g_hero.moby &&
                (!vars->target || vars->target->state == MOBY_FREE || vars->target->state == MOBY_DELETED ||
                 !vars->target->pclass || vars->target->pclass->type != MOBY_TYPE_CREATURE ||
                 !(vars->target->flags & MOBY_IS_TARGET))) {
                vars->target = 0;
                m->state = DOOM_BOT_STANDS;
                vars->max_speed = frame_scale * BOT_WALK_SPEED * speed;
                break;
            }
            old_state = m->state;
            if (!vars->target) {
                m->state = DOOM_BOT_WALKS;
                BLEND_TO(m, 6, 10)
                vars->max_speed = frame_scale * BOT_WALK_SPEED * speed;
            } else {
                /* To the target: now and then with a hop; it runs within 20, else it walks. That goes for the hero
                   too: the walk that is set for them first does not last. */
                if (random_integer_below(4) == 0 && try_start_moby_hop(m, vars, &vars->target->pos, 1)) {
                    qcopy(&vars->goal, &vars->target->pos);
                    vars->max_speed = frame_scale * BOT_HOP_SPEED * speed;
                    BLEND_TO(m, 0, 2)
                    m->state = DOOM_BOT_TURNS;
                    break;
                }
                distance = vec_distance_xy(&m->pos, &vars->target->pos);
                {
                    Hero *hero = &g_hero;
                    if (vars->target == hero->moby) {
                        m->state = DOOM_BOT_WALKS;
                        if ((m->anim_flags & MOBY_ANIM_LOOPED) && m->next_seq != DOOM_BOT_ANIM_WALKS)
                            MobyBlendAnimation(m, DOOM_BOT_ANIM_WALKS, 0, scale_ticks(0));
                        vars->max_speed = frame_scale * BOT_WALK_SPEED * speed;
                    }
                }
                if (!(distance < 8.0f) && distance > 20.0f) {
                    m->state = DOOM_BOT_WALKS;
                    BLEND_TO(m, 0, 10)
                    vars->max_speed = frame_scale * BOT_WALK_SPEED * speed;
                } else {
                    m->state = DOOM_BOT_RUNS;
                    BLEND_TO(m, 7, 10)
                    vars->max_speed = frame_scale * BOT_RUN_SPEED * speed;
                }
                if (random_integer_below(4) == 0) {
                    Hero *hero = &g_hero;
                    Vec4f *target_pos = &vars->target->pos;
                    float range = 4.0f;
                    float radius = IntToFloat(hero->bot_walk.radius) * (1.0f / 1024.0f);
                    vars->yaw = select_moby_heading_by_collision_probes(m, &m->pos, m->rot.z, 1.84799564f, range, 0.35f,
                                                                        4.0f, target_pos, &clearance, radius);
                } else
                    clearance = 5.0f;
            }
            /* Meant for a target that it has just seen: first the animation for that. It never comes: old_state is read
               after the state was set to DOOM_BOT_RUNS. */
            if (m->state == DOOM_BOT_RUNS && old_state == DOOM_BOT_WALKS) {
                m->state = DOOM_BOT_NOTICES;
                BLEND_TO(m, 1, 10)
                goto Contact;
            }
            /* Walk to a place 5 ahead. */
            vars->goal.f[1] = m->pos.y + FastSin(vars->yaw) * 5.0f;
            vars->goal.f[0] = m->pos.x + FastCos(vars->yaw) * 5.0f;
            vars->goal.f[2] = m->pos.z + 1.0f;
            load_bot_walk(vars);
            {
                Hero *hero = &g_hero;
                MobySpringTurn(m, &vars->turn_velocity, vars->yaw, hero->bot_walk.turn_accel,
                               hero->bot_walk.turn_damping, hero->bot_walk.turn_max);
            }
            FastVecScale(&scratch[3], &vars->velocity, 5.0f);
            scratch[3].f[2] = 0;
            qcopy(&scratch[1], &m->pos);
            scratch[1].f[2] += scale * 0.15f;
            FastVecAdd(&scratch[2], &scratch[1], &scratch[3]);
            /* Nothing in the way of the next five frames, or what is there is prey. */
            if (!coll_line_v(&scratch[1], &scratch[2], COLL_NO_SHAPES | COLL_MOVES, m, 0) ||
                g_coll_hit_moby == vars->target ||
                (g_coll_hit_moby && g_coll_hit_moby->pclass && g_coll_hit_moby->pclass->type == MOBY_TYPE_CREATURE)) {
                z = m->pos.z;
                move_flags = walk_moby_to_place(m, &g_hero.bot_walk, &vars->goal, &vars->velocity);
                if (absolute_float(m->pos.z - z) > 1.0f) {
                    m->pos.z = z;
                    if (probe_moby_raised_sphere_collision(m, 5, 0)) {
                        qcopy(&m->pos, &coll_hit_result.pushed);
                        if (absolute_float(m->pos.z - z) > 1.0f)
                            m->pos.z = z;
                    }
                }
            } else {
                clearance = 0;
                move_flags = 2;
                vars->velocity.f[0] = m->pos.x - vars->goal.f[0];
                vars->velocity.f[1] = m->pos.y - vars->goal.f[1];
                vars->velocity.f[2] = 0.01f;
                vec_scale_to_length(&vars->velocity, &vars->velocity, 0.1f);
            }
            store_bot_walk(vars);
            /* Stuck: hop over it, or else jump back. */
            if ((move_flags & 2) || clearance < 4.0f) {
                if (try_start_moby_hop(m, vars, &vars->goal, 0)) {
                    vars->max_speed = frame_scale * BOT_HOP_SPEED * speed;
                    BLEND_TO(m, 0, 2)
                    m->state = DOOM_BOT_TURNS;
                    goto Contact;
                }
                if (vars->target) {
                    vars->last_target = vars->target;
                    vars->trouble += 500;
                }
                vars->velocity.f[0] = m->pos.x - vars->goal.f[0];
                vars->velocity.f[1] = m->pos.y - vars->goal.f[1];
                vars->velocity.f[2] = 0.01f;
                vec_scale_to_length(&vars->velocity, &vars->velocity, 0.1f);
                m->state = DOOM_BOT_FLUNG;
                BLEND_TO(m, 5, 5)
                break;
            }
            goto Contact;
        }
        case DOOM_BOT_TURNS: {
            /* Turn to the goal, and hop when it is less than 5 degrees off. */
            float heading = fast_atan2(vars->goal.f[0] - m->pos.x, vars->goal.f[1] - m->pos.y);
            float *velocity;
            Hero *hero;
            load_bot_walk(vars);
            velocity = &g_hero.bot_walk.turn_velocity;
            hero = &g_hero;
            MobySpringTurn(m, velocity, heading, 2.0f * hero->bot_walk.turn_accel, 0.5f * hero->bot_walk.turn_damping,
                           2.0f * hero->bot_walk.turn_max);
            store_bot_walk(vars);
            if (FastDiffRots(m->rot.z, heading) < DEG(5)) {
                MobyBlendAnimation(m, hero->bot_hop.start_anim, 0, scale_ticks(3));
                m->state = DOOM_BOT_HOPS;
            }
            goto Contact;
        }
        case DOOM_BOT_HOPS:
            z = m->pos.z;
            load_bot_hop(vars);
            result = update_arc_motion(m, &g_hero.bot_hop);
            if (result == HOP_DONE) {
                m->state = result; /* KEPT: HOP_DONE is also DOOM_BOT_RUNS */
                BLEND_TO(m, 7, 3)
                vars->max_speed = frame_scale * BOT_RUN_SPEED * speed;
            }
            store_bot_hop(vars);
            absolute_float(m->pos.z - z);
            goto Contact;
        case DOOM_BOT_EXPLODES: {
            u8 *gold;
            if (!OUT_OF_LEVEL(m->pos)) {
                /* The blast: 3 damage to all that is near, 1 around the bot, 1.5 around a gold one. */
                qcopy(&scratch[1], &m->pos);
                gold = gold_weapon_purchased;
                scratch[2].q = 0;
                scratch[2].f[2] = 1.0f;
                scratch[2].f[3] = 1.0f;
                ((void (*)(void *, void *, void *, float, float, int, int, int, float, float, float, float, int, float,
                           int, int, int, int))spawn_explosion_v)(m, &scratch[2], &m->pos, 0.0f, 0.0f, 5, 2, 4,
                                                                  2.0f * speed, speed, 9.0f, 1.0f, -1, 15.0f, 1, 5, -1,
                                                                  gold[ITEM_GLOVE_OF_DOOM]);
                scratch[1].f[2] += scale * 0.5f;
                count = ((int (*)(void *, float, int, void *, void *))coll_sphere_mobys)(&m->pos, speed, 21, m, 0);
                scratch[3] = *(Vec4 *)&m->pos;
                SendRadialMessageToMobys(m, &scratch[3], coll_sphere_moby_hits, count, 0, HIT_FROM_MOBY, HIT_KIND_BOMB,
                                         3, 3.0f, 1.0f, 1.0f);
                if (gold[ITEM_GLOVE_OF_DOOM])
                    Moby_PlaySound(4, 0, m);
                else
                    Moby_PlaySound(0, 0, m);
            }
        }
            DeleteMoby(m);
            return;
        case DOOM_BOT_NOTICES:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = DOOM_BOT_RUNS;
                BLEND_TO(m, 7, 10)
                vars->max_speed = frame_scale * BOT_RUN_SPEED * speed;
            }
            break;
        case DOOM_BOT_OFF:
            STUB_printf(doom_bot_state_13_text);
            break;
        case DOOM_BOT_FALLS: {
            Hero *hero;
            FastVecAdd(&scratch[1], &m->pos, &vars->velocity);
            /* It moves out of another Doom Bot. */
            if (coll_sphere_v(&m->pos, scale * 0.5f, COLL_NO_LEVEL, m) && HIT_MOBY &&
                HIT_MOBY->oclass == MOBY_CLASS_DOOM_BOT) {
                FastVecSub(&scratch[1], &coll_hit_result.pushed, &m->pos);
                distance = FastVecLength(&scratch[1]);
                scratch[1].f[2] = 0;
                vec_scale_to_length(&scratch[1], &scratch[1], distance * 1.1f);
                FastVecAdd(&m->pos, &m->pos, &scratch[1]);
            }
            vars->velocity.f[2] -= g_frame_time_sq * 9.0f;
            load_bot_walk(vars);
            hero = &g_hero;
            blocked = move_moby_with_collision_integer_radius_v(m, &vars->velocity, hero->bot_walk.radius, 0,
                                                                scale * 0.7f, hero->bot_walk.pos_height) &
                      2;
            if (blocked) {
                vars->velocity.f[2] = 0;
                FastVecScale(&vars->velocity, &vars->velocity, 0.5f);
            }
            clamp_vec_length(&vars->velocity, &vars->velocity, frame_scale * 0.05f);
            if (!blocked) {
                BLEND_TO(m, 5, 5)
            } else
                m->state = DOOM_BOT_STANDS;
        }
        Falling:
            do {
                float direction = fast_atan2(vars->velocity.f[0], vars->velocity.f[1]);
                Hero *hero = &g_hero;
                /* (BUG: these are the numbers for the speed, not those for the turn, as in the two other places.) */
                MobySpringTurn(m, &vars->speed, direction, hero->bot_walk.acceleration, hero->bot_walk.braking,
                               hero->bot_walk.max_speed);
                vars = (DoomBotVars *)((int)vars | ((unsigned char)(int)vars >> 8));
            } while (0);
            store_bot_walk(vars);
        Contact:
            m->state = compute_moby_state_from_vertical_probe(m) | ((unsigned char)(int)vars >> 8);
            break;
        case DOOM_BOT_STATE_15:
            m->state = DOOM_BOT_STARTS;
            break;
        default:
            m->state = DOOM_BOT_STARTS;
            break;
    }
    if (OUT_OF_LEVEL(m->pos))
        DeleteMoby(m);
    return;
}

/* ---- Trespasser ---- */

/* Trespasser */
typedef struct TrespasserVars {
    u8 pad_00[4];
    s32 is_pickup; /* 0x04 it lies in the level */
} TrespasserVars;

extern void update_trespasser_pickup(Moby *);

/* Trespasser: one frame. Moby.command tells the lock it is used on that the player holds the button. */
void trespasser_update(Moby *m) {
    if (((TrespasserVars *)m->pvars)->is_pickup != 0) {
        update_trespasser_pickup(m);
    } else if (pad_held & g_hero.items[0].button_mask) {
        m->command = 1;
    } else {
        m->command = 0;
    }
}

extern float trespasser_pickup_height_gp SDATA(D_L00_001618F8);
extern float trespasser_pickup_z_rotation_step_gp SDATA(trespasser_pickup_z_rotation_step_gp);

enum TrespasserPickupState { PICKUP_STARTS = 0, PICKUP_WAITS = 1, PICKUP_TAKEN = 2 };

/* The Trespasser that lies in the level: it turns until the hero is within a metre, then goes to the inventory and
   shrinks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002bffa8.c, FUN_L00_002c1778. */
void update_trespasser_pickup(Moby *m) {
    Hero *hero;
    switch (m->state) {
        case PICKUP_STARTS:
            probe_ground_height(&m->pos, 0, 0.5f);
            m->rot.x = DEG(90);
            m->rot.y = DEG(180);
            m->pos.z = coll_hit_result.point.f[2] + trespasser_pickup_height_gp;
            m->state = PICKUP_WAITS;
            break;
        case PICKUP_WAITS: {
            float yaw = FastAddRots(m->rot.z, trespasser_pickup_z_rotation_step_gp);
            int frame = level_frame_count;
            m->rot.z = yaw;
            /* Every tenth frame: is the hero near, and alive? */
            if (frame % 10 == 0) {
                hero = &g_hero;
                if (hero->health.hp) {
                    if (vec_distance_xy(&m->pos, &hero->motion) < 1.0f) {
                        if (absolute_float(m->pos.z - hero->motion.pos.f[2]) < 2.0f) {
                            grant_inventory_item(ITEM_TRESPASSER, 1);
                            m->state = PICKUP_TAKEN;
                        }
                    }
                }
            }
        } break;
        case PICKUP_TAKEN:
            ApproachValue(&m->scale, 0.0f, m->pclass->scale * 0.02f);
            if (m->scale == 0.0f)
                DeleteMoby(m);
            break;
    }
}

/* ---- Mine Glove ---- */

/* The velocity for a throw from `pos` to `target` at 45 degrees, at most `range` far. */
void compute_mine_launch_velocity(float gravity, float min_distance, float range, float *pos, float *target,
                                  float *velocity) {
    float goal[4];
    float max_speed_sq = gravity * range * 0.5f;
    float unused1, unused2, distance, height, yaw, speed_sq, speed;
    /* Too far: towards it, as far as it goes. */
    if (range < fast_vec_dist(pos, target)) {
        FastVecSub(goal, target, pos);
        vec_scale_to_length(goal, goal, range - 0.01f);
        FastVecAdd(goal, goal, pos);
    } else {
        qcopy(goal, target);
    }
    distance = vec_distance_xy(pos, goal);
    height = goal[2] - pos[2];
    yaw = fast_atan2(goal[0] - pos[0], goal[1] - pos[1]);
    /* The speed for 45 degrees; a target steeper than that cannot be reached. */
    if (distance < min_distance)
        distance = min_distance;
    if (distance <= height)
        height = distance - 0.01f;
    speed_sq = gravity * distance * distance / ((distance - height) + (distance - height));
    if (speed_sq > max_speed_sq)
        speed_sq = max_speed_sq;
    speed = square_root(speed_sq);
    velocity[0] = FastCos(yaw) * speed;
    velocity[1] = FastSin(yaw) * speed;
    velocity[2] = speed;
}

#define AIMS (g_controller_state.held & (PAD_L2 | PAD_L1))

#define MINE_GRAVITY 9.8f
#define MINE_RANGE (gold_weapon_purchased[ITEM_MINE_GLOVE] ? (AIMS ? 12.0f : 4.0f) : (AIMS ? 6.0f : 4.0f))

/* Mine Glove: one frame.
   Holds a mine and throws it: straight ahead, or with L1 or L2 to where the camera looks. */
void mine_glove_update(Moby *m) {
    MineGloveVars *vars;
    Vec4 joint, offset, to_palm;
    Vec4 bone[4];
    Vec4 pos, target;
    Vec4 basis[3];
    Vec4 matrix[4];
    Vec4 way, aim, probe;
    float *velocity; /* MineVars.velocity of the mine in the hand */
    float yaw, pitch, rise, height, distance_xy, root;
    s32 hit;

    if (m == 0)
        return;
    vars = (MineGloveVars *)m->pvars;
    if (vars->delay < 3) {
        ++vars->delay;
        return;
    }
    offset.q = 0;
    offset.f[1] = -0.09f;
    offset.f[2] = -0.02f;
    copy_matrix3x4(basis, &gCameraLvl);
    matrix_from_basis_rows(matrix, basis);
    if (vars == 0)
        return;
    /* Where the mine is in the hand. */
    moby_point_position(m, 0, &joint);
    get_moby_joint_matrix_in_level(m, 0, bone);
    transform_vector(&to_palm, &offset, bone);
    FastVecAdd(&vars->grip, &joint, &to_palm);
    if (vars->held != 0)
        vars->held->collision_disable = 1;
    if (IS_GONE(vars->held))
        vars->held = 0;
    if (g_hero.state.current == HERO_STATE_LOOK)
        HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
    if (fast_dec_timer(&vars->use_timer) && !g_hero.item_use_locked) {
        if (GLOVE_LETS_GO) {
            play_hero_sound(26, 0);
            use_ammo(-1, 1);
            m->state = GLOVE_THROWS;
        }
    }
    if (vars->held != 0 && !g_hero.item_use_locked) {
        /* Straight ahead, as far as the range. */
        velocity = (float *)vars->held->pvars;
        aim.q = 0;
        aim.f[0] = g_frame_time * MINE_RANGE;
        way = aim;
        transform_vector_by_basis(&way, &way, g_hero.basis);
        GLOVE_HAND_POS(pos.f, g_hero, 0.490819991f)
        yaw = fast_atan2(way.f[0], way.f[1]);
        FastVecScale(&target, &way, inv_frame_scale * 60.0f);
        FastVecAdd(&target, &target, &pos);
        if (AIMS) {
            /* Along the camera, from 80 degrees down to 34 up. The range is shorter upwards. */
            probe.q = 0;
            probe.f[2] = MINE_RANGE;
            aim = probe;
            hit = 0;
            transform_vector(&aim, &aim, matrix);
            FastSubRots(g_hero.moby->rot.z, fast_atan2(aim.f[0], aim.f[1]));
            yaw = fast_atan2(aim.f[0], aim.f[1]);
            pitch = fast_atan2(vector_length_xy(&aim), aim.f[2]);
            if (DEG(34) < pitch)
                pitch = DEG(34);
            if (pitch < -DEG(80))
                pitch = -DEG(80);
            BuildSphericalOffset(&aim, MINE_RANGE, yaw, pitch);
            {
                float length = vector_length_xy(&aim);
                float z = aim.f[2];
                if (length != 0.0f)
                    rise = z / length;
                else
                    rise = z / 0.01f;
            }
            root = square_root(g_frame_time_sq * MINE_GRAVITY * MINE_RANGE * 0.5f);
            distance_xy = (root + root) * root * (1.0f - rise) / (g_frame_time_sq * MINE_GRAVITY);
            height = rise * distance_xy;
            if (0.0f < distance_xy) {
                aim.f[0] = FastCos(yaw) * distance_xy;
                aim.f[1] = FastSin(yaw) * distance_xy;
                aim.f[2] = height;
                FastVecAdd(&probe, &level_camera_pos, &aim);
                /* To what the camera looks at; if that is nothing in the range, five times as far. */
                if (coll_line_v(&level_camera_pos, &probe, COLL_NO_SHAPES, m, 0) && HIT_MOBY != g_hero.moby) {
                    qcopy(&target, &coll_hit_result.point);
                    hit = 1;
                    yaw = fast_atan2(target.f[0] - pos.f[0], target.f[1] - pos.f[1]);
                }
                if (!hit) {
                    target.f[0] = FastCos(yaw) * distance_xy * 5.0f;
                    target.f[1] = FastSin(yaw) * distance_xy * 5.0f;
                    target.f[2] = height * 5.0f;
                    FastVecAdd(&target, &target, &level_camera_pos);
                }
            }
        }
        compute_mine_launch_velocity(g_frame_time_sq * MINE_GRAVITY, 1.0f, MINE_RANGE, pos.f, target.f, velocity);
    }
    switch (m->state) {
        case GLOVE_STARTS:
            vars->held = 0;
            if (!(m->anim_flags & MOBY_ANIM_LOOPED))
                m->state = GLOVE_COMES_OUT;
            else
                m->state = GLOVE_READY;
            /* fall through */
        case GLOVE_COMES_OUT:
            if (m->anim_flags & MOBY_ANIM_LOOPED)
                m->state = GLOVE_READY;
            break;
        case GLOVE_THROWS:
            if (vars->held != 0) {
                initialize_moby_motion_at_position(&pos, vars->held, vars->held->pvars);
                COUNT_USE(item_usage[ITEM_MINE_GLOVE])
                moby_index_list_add(vars->held, thrown_mine_list, 63);
                vars->held = 0;
                vars->refill_timer = scale_ticks(10);
            }
            m->state = GLOVE_THROWN;
            vars->use_timer = scale_ticks(20);
            break;
        case GLOVE_THROWN:
            if (g_hero.state.current != HERO_STATE_GLOVE_THROW && !g_hero.item_anim_active)
                m->state = GLOVE_READY;
            break;
        case GLOVE_GOES:
            m->state = GLOVE_GONE;
            break;
        case GLOVE_GONE:
            /* The glove is put away: the mine in it goes too. */
            if (vars->held != 0) {
                DeleteMoby(vars->held);
                vars->held = 0;
            }
            break;
    }
    fast_dec_timer(&vars->refill_timer);
    if (vars->held != 0) {
        qcopy(&vars->held->pos, &vars->grip);
    } else if (vars->refill_timer == 0 && get_ammo(-1)) {
        qzero(&way);
        vars->held = (Moby *)spawn_mine(m, &vars->grip, &way);
    }
}

/* ---- Bomb Glove ---- */

extern float get_jump_rise_speed_v(float *, float *, float, float, float *) __asm__("func_L00_0025BC48");

/* The velocity for a throw from `pos` to `target`: always 8.5 metres per second over the ground, and as much up as it
   takes. At most `range` far; a target more than 50 degrees to the side, or closer than 1.5, becomes one 1.5 in front
   of the hero. */
void aim_throw_arc(float *pos, float *target, float *velocity, float gravity, float unused, float range) {
    Vec4A goal;
    float ahead[3];
    float yaw, speed, max_rise;
    Hero *hero;
    if (range < fast_vec_dist(pos, target)) {
        FastVecSub(&goal, target, pos);
        vec_scale_to_length(&goal, &goal, range - 0.01f);
        FastVecAdd(&goal, &goal, pos);
    } else {
        qcopy(&goal, target);
    }
    yaw = fast_atan2(goal.x - pos[0], goal.y - pos[1]);
    hero = &g_hero;
    if (DEG(50) < FastDiffRots(hero->motion.rot.f[2], yaw) || vec_distance_xy(pos, &goal) < 1.5f) {
        yaw = hero->motion.rot.f[2];
        ahead[0] = FastCos(yaw) * 1.5f;
        ahead[1] = FastSin(hero->motion.rot.f[2]) * 1.5f;
        ahead[2] = 0.0f;
        FastVecAdd(ahead, ahead, pos);
        goal.x = ahead[0];
        goal.y = ahead[1];
    }
    speed = g_frame_time * 8.5f;
    velocity[0] = FastCos(yaw) * speed;
    velocity[1] = FastSin(yaw) * speed;
    /* Not longer in the air than a throw as far as the range takes. */
    velocity[2] = 0.0f;
    velocity[2] = get_jump_rise_speed_v(pos, (float *)&goal, speed, -gravity, 0);
    if (pad_held & (PAD_L2 | PAD_L1)) {
        /* KEPT: gold_weapon_purchased[ITEM_BOMB_GLOVE] */
        max_rise = (IntToFloat(*(hero_globals_base - 9)) * 2.5f + 8.5f) / speed;
    } else {
        max_rise = 8.5f / speed;
    }
    max_rise = gravity * max_rise * 0.5f;
    if (max_rise < velocity[2]) {
        velocity[2] = max_rise;
    }
}

#define BOMB_GRAVITY 11.0f
#define BOMB_RANGE (AIMS ? IntToFloat(bomb_glove_aimed_range_modifier[0]) * 2.5f + 8.5f : 8.5f)

extern void aim_throw_arc_r(Vec4 *, Vec4 *, float *, float, float, float) __asm__("func_L00_002C3790");

/* Bomb Glove: one frame.
   Holds a bomb and throws it: at the closest target in front of the hero (Hero.throw_target), or with L1 or L2 to where
   the camera looks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002bffa8.c, FUN_L00_002c26c8. */
void bomb_glove_update(Moby *m) {
    GloveVars *vars;
    Vec4 bone[4], joint, offset, to_palm, pos, target, basis[3], matrix[4];
    Vec4 way;
    Vec4 aim;
    Vec4 unused;
    Vec4 probe;
    f32 yaw, pitch, distance, rise, height, distance_xy, speed;
    f32 gravity, root;
    s32 hit = 0;

    if (m == 0)
        return;
    vars = (GloveVars *)m->pvars;
    offset.q = 0;
    offset.f[1] = -0.09f;
    offset.f[2] = -0.02f;
    copy_matrix3x4(basis, &gCameraLvl);
    matrix_from_basis_rows(matrix, basis);
    if (vars == 0)
        return;
    if (vars->delay < 3) {
        ++vars->delay;
        return;
    }
    /* Where the bomb is in the hand. */
    moby_point_position(m, 0, &joint);
    get_moby_joint_matrix_in_level(m, 0, bone);
    transform_vector(&to_palm, &offset, bone);
    FastVecAdd(&vars->grip, &joint, &to_palm);
    if (vars->held != 0)
        vars->held->collision_disable = 1;
    if (IS_GONE(vars->held))
        vars->held = 0;
    if (g_hero.state.current == HERO_STATE_LOOK)
        HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
    if (fast_dec_timer(&vars->use_timer) && !g_hero.item_use_locked) {
        if (GLOVE_LETS_GO) {
            play_hero_sound(26, 0);
            use_ammo(-1, 1);
            m->state = GLOVE_THROWS;
        }
    }
    if (vars->held != 0) {
        f32 best = 15.0f;
        f32 *velocity = (f32 *)vars->held->pvars;
        way.q = 0;
        way.f[0] = 1.0f;
        transform_vector_by_basis(&way, &way, g_hero.basis);
        GLOVE_HAND_POS(pos.f, g_hero, 0.490819991f)
        yaw = fast_atan2(way.f[0], way.f[1]);
        {
            f32 speed = BOMB_RANGE;
            FastVecScale(&target, &way, speed);
        }
        FastVecAdd(&target, &target, &pos);
        if (AIMS && !g_hero.item_use_locked) {
            /* Along the camera, from 80 degrees down to 34 up. The range is shorter upwards. */
            aim.q = 0;
            aim.f[2] = 1.0f;
            transform_vector(&aim, &aim, matrix);
            hit = 0;
            FastSubRots(g_hero.moby->rot.z, fast_atan2(aim.f[0], aim.f[1]));
            yaw = fast_atan2(aim.f[0], aim.f[1]);
            pitch = fast_atan2(vector_length_xy(&aim), aim.f[2]);
            if (DEG(34) < pitch)
                pitch = DEG(34);
            if (pitch < -DEG(80))
                pitch = -DEG(80);
            {
                f32 speed = BOMB_RANGE;
                BuildSphericalOffset(&aim, speed, yaw, pitch);
            }
            qcopy(&unused, &level_camera_pos);
            {
                f32 length = vector_length_xy(&aim);
                f32 z = aim.f[2];
                if (length != 0.0f)
                    rise = z / length;
                else
                    rise = z / 0.01f;
            }
            gravity = g_frame_time_sq * BOMB_GRAVITY;
            root = square_root(gravity * BOMB_RANGE * 0.5f);
            distance_xy = (root + root) * root * (1.0f - rise) / (g_frame_time_sq * BOMB_GRAVITY);
            height = rise * distance_xy;
            if (0.0f < distance_xy) {
                aim.f[0] = FastCos(yaw) * distance_xy;
                aim.f[1] = FastSin(yaw) * distance_xy;
                aim.f[2] = height;
                FastVecAdd(&probe, &level_camera_pos, &aim);
                /* To what the camera looks at; if that is nothing in the range, five times as far. */
                if (coll_line_v(&level_camera_pos, &probe, COLL_NO_SHAPES, m, 0) && HIT_MOBY != g_hero.moby) {
                    qcopy(&target, &coll_hit_result.point);
                    hit = 1;
                    yaw = fast_atan2(target.f[0] - pos.f[0], target.f[1] - pos.f[1]);
                }
                if (!hit) {
                    target.f[0] = FastCos(yaw) * distance_xy * 5.0f;
                    target.f[1] = FastSin(yaw) * distance_xy * 5.0f;
                    target.f[2] = height * 5.0f;
                    FastVecAdd(&target, &target, &level_camera_pos);
                }
            }
        } else {
            /* The nearest target within 15 and 45 degrees to each side (90 when closer than 4), at most 2 higher, in
               sight. */
            s32 i = 0;
            Moby *candidate;
            g_hero.throw_target = 0;
            while ((candidate = active_mobies[i]) != 0) {
                MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(candidate);
                if ((s8)candidate->state >= 0 && info && (candidate->flags & MOBY_IS_TARGET)) {
                    f32 candidate_yaw, candidate_pitch, difference;
                    qcopy(&aim, &candidate->pos);
                    aim.f[2] += info->aim_height;
                    distance = vec_distance_xy(&pos, &aim);
                    candidate_yaw = fast_atan2(aim.f[0] - pos.f[0], aim.f[1] - pos.f[1]);
                    candidate_pitch = fast_atan2(vec_distance_xy(&pos, &aim), aim.f[2] - pos.f[2]);
                    difference = FastDiffRots(yaw, candidate_yaw);
                    if ((difference < DEG(45) || (distance < 4.0f && difference < DEG(90))) && distance < best &&
                        candidate_pitch < DEG(55) && aim.f[2] - pos.f[2] < 2.0f &&
                        !coll_line_v(&level_camera_pos, &aim, COLL_NO_SHAPES | COLL_MOVES, m, 0)) {
                        best = distance;
                        g_hero.throw_target = candidate;
                        yaw = candidate_yaw;
                        qcopy(&target, &aim);
                    }
                }
                ++i;
            }
        }
        gravity = g_frame_time_sq * BOMB_GRAVITY;
        speed = BOMB_RANGE;
        aim_throw_arc_r(&pos, &target, velocity, gravity, 0.00001f, speed);
    }
    switch (m->state) {
        case GLOVE_STARTS:
            vars->held = 0;
            if (!(m->anim_flags & MOBY_ANIM_LOOPED))
                m->state = GLOVE_COMES_OUT;
            else
                m->state = GLOVE_READY;
            /* fall through */
        case GLOVE_COMES_OUT:
            if (m->anim_flags & MOBY_ANIM_LOOPED)
                m->state = GLOVE_READY;
            break;
        case GLOVE_THROWS:
            if (vars->held == 0) {
                vars->held = (Moby *)spawn_bomb((int)m, &vars->grip);
            } else {
                launch_bomb(pos.f, vars->held, (float *)vars->held->pvars);
                COUNT_USE(item_usage[ITEM_BOMB_GLOVE])
                vars->held = 0;
                m->state = GLOVE_THROWN;
                vars->use_timer = scale_ticks(20);
            }
            break;
        case GLOVE_THROWN:
            if (g_hero.state.current != HERO_STATE_GLOVE_THROW && !g_hero.item_anim_active)
                m->state = GLOVE_READY;
            break;
        case GLOVE_GOES:
            m->state = GLOVE_GONE;
            break;
        case GLOVE_GONE:
            /* BUG: vars->held stays set, so the deleted bomb is still moved along below. */
            if (vars->held != 0)
                DeleteMoby(vars->held);
            break;
    }
    if (vars->held != 0)
        qcopy(&vars->held->pos, &vars->grip);
    else if (get_ammo(-1) || g_hero.item_anim_active)
        vars->held = (Moby *)spawn_bomb((int)m, &vars->grip);
}

/* ---- Decoy ---- */

#define GRAY 0x80808080 /* a vertex colour that leaves the picture as it is */

/* Draws the mark on the ground where the Decoy will land: two pictures on top of each other that turn in opposite ways.
 */
void draw_decoy_landing_marker(Moby *moby) {
#define LANDING_VARS DecoyVars
#include "overlays/shared/landing_marker.inc"
#undef LANDING_VARS
}

/* Deletes a Decoy with ten sparks of any dark colour, when it falls in water or the like.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002bffa8.c, FUN_L00_002c3440. */
void destroy_decoy_with_particles(Moby *m) {
    float pos[4] __attribute__((aligned(16)));
    int i;
    int red, green;
    unsigned char blue;
    float size;
    for (i = 0; i < 10; i++) {
        qcopy(pos, &m->pos);
        pos[0] += random_float_between(-0.2f, 0.2f);
        pos[1] += random_float_between(-0.2f, 0.2f);
        pos[2] += random_float_between(-0.2f, 0.2f);
        red = (rand() + 48) & 63;
        green = (rand() + 32) & 63;
        blue = rand() & 47;
        size = random_float_between(100000.0f, 600000.0f);
        spawn_flash_particle(pos, red, green, blue, size, 0.0f, scale_ticks(rand() % 40 + 10));
    }
    moby_index_list_remove(m, decoy_list);
    DeleteMoby(m);
}

#define MAX_DECOYS 6

/* Puts a new Decoy in the hand of the glove. When there are six already, the oldest one shrinks away.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002bffa8.c, FUN_L00_002c35c0. */
Moby *spawn_decoy(Moby *owner, Vec4 *pos, Vec4 *velocity) {
    u8 *gold = gold_weapon_purchased;
    Moby *m;
    DecoyVars *vars;
    Moby *oldest;
    s32 i;
    s32 best_age;
    s32 age;
    f32 half;

    m = (Moby *)CreateMoby(gold[ITEM_DECOY_GLOVE] ? MOBY_CLASS_GOLD_DECOY : MOBY_CLASS_DECOY);
    if (m != 0) {
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        vars = (DecoyVars *)m->pvars;
        m->state = DECOY_STARTS;
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, velocity);
        half = frame_scale * -0.5f;
        vars->owner = owner;
        vars->timer = 0;
        vars->age = 0;
        m->scale = m->pclass->scale * (half + 1.0f);
        vars->health = (IntToFloat(gold[ITEM_DECOY_GLOVE]) + 1.0f) * 4.0f;
        BLEND_TO(m, 0, 0)
        m->collision = 0;
        m->collision_disable = -1;
        m->rot.z = random_float_between(-DEG(180), DEG(180));
        vars->attacker = 0;
        vars->attacker_timer = 0;
        while (decoy_list[0] >= MAX_DECOYS) {
            oldest = 0;
            best_age = 0;
            for (i = 1; i <= decoy_list[0]; i++) {
                Moby *other = moby_array_start + decoy_list[i];
                if (other != 0 && (other->oclass == MOBY_CLASS_DECOY || other->oclass == MOBY_CLASS_GOLD_DECOY) &&
                    other->state < DECOY_FOLDS) {
                    age = ((DecoyVars *)other->pvars)->age;
                    if (best_age <= age) {
                        oldest = other;
                        best_age = age;
                    }
                }
            }
            if (oldest != 0) {
                moby_index_list_remove(oldest, decoy_list);
                oldest->state = DECOY_SHRINKS;
            }
        }
        moby_build_matrix(m);
        copy_hero_light(m);
        /* A hit makes it red for a moment. */
        vars->fade.timer = 0;
        vars->fade.color[1] = 0;
        vars->fade.color[2] = 0;
        vars->fade.color[0] = 128;
        vars->fade.in_ticks = 4;
        vars->fade.out_ticks = 15;
        moby_index_list_add(m, decoy_list, 31);
        if (g_hero.hide_hero != 0 || g_hero.hide_item != 0)
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    }
    return m;
}

/* The glove lets go of the Decoy at `pos`. If the ground of the hero moves, that speed is added. If a wall is in the
   way, the Decoy stays there, leans against it and goes after half a second. */
void throw_decoy(float *pos, Moby *m, Vec4 *new_velocity) {
    float from[4], normal[4], turned[4];
    DecoyVars *vars = (DecoyVars *)m->pvars;
    Hero *hero;
    Moby *hero_moby;
    qcopy(&vars->velocity, new_velocity);
    {
        Hero *hero2 = &g_hero;
        if (hero2->ground_moby && get_moby_ride(hero2->ground_moby))
            FastVecAdd(&vars->velocity, &vars->velocity, &hero2->motion.displacement);
    }
    /* A line from the hero to a little beyond the hand. */
    qcopy(&m->pos, pos);
    hero = &g_hero;
    hero_moby = hero->moby;
    *(Vec4 *)from = *(Vec4 *)&hero_moby->pos;
    from[2] = pos[2];
    FastVecSub(pos, pos, from);
    vec_scale_to_length(pos, pos, FastVecLength(pos) + 0.2f);
    FastVecAdd(pos, pos, from);
    if (coll_line(from, pos, 0, (int)hero->moby, 0)) {
        float rate;
        qcopy(&m->pos, &level_coll_hit_point);
        qzero(&vars->velocity);
        m->state = DECOY_AT_WALL;
        vars->timer = scale_ticks(30);
        m->pos.z = coll_hit_result.point.f[2];
        qcopy(normal, &coll_hit_result.normal);
        {
            float cos, sin;
            cos = FastCos(m->rot.z);
            rate = 0.1f;
            sin = FastSin(m->rot.z);
            turned[0] = normal[0] * cos + normal[1] * sin;
        }
        {
            float cos, sin;
            cos = FastCos(m->rot.z);
            sin = FastSin(m->rot.z);
            turned[1] = normal[1] * cos - normal[0] * sin;
            turned[2] = normal[2];
        }
        vars->lean_x = -fast_atan2(square_root(turned[0] * turned[0] + turned[2] * turned[2]), turned[1]);
        vars->lean_y = fast_atan2(turned[2], turned[0]);
        m->rot.x = FastAddRots(m->rot.x, FastSubRots(vars->lean_x, m->rot.x) * (frame_scale * rate));
        m->rot.y = FastAddRots(m->rot.y, FastSubRots(vars->lean_y, m->rot.y) * (frame_scale * rate));
    } else
        m->state = DECOY_FLIES;
}

extern void draw_decoy_landing_marker_r(void) __asm__("func_L00_002C44C8");

#define DECOY_GRAVITY 9.0f

/* Works out where the Decoy comes down, ten frames of flight at a time, and lets the mark there be drawn. Still
   in the hand it starts next to the hero, else where it is. Returns 1 if it found the place.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002bffa8.c, FUN_L00_002c3af8. */
s32 predict_decoy_landing(DecoyVars *vars, Moby *m, s32 mode) {
    Vec4 pos, velocity, last_pos, from, probe;
    s32 frames;
    s32 found = 0;
    s32 i;

    if (g_hero.state.current == HERO_STATE_STAND_STILL)
        return 0;
    if (level_game_mode != 0)
        return 0;
    qcopy(&last_pos, &m->pos);
    if (m->state == DECOY_IN_HAND) {
        GLOVE_HAND_POS(pos.f, g_hero, 0.39082f)
        qcopy(&velocity, &vars->velocity);
        if (g_hero.state.control_mode == HERO_MODE_GRIND)
            FastVecAdd(&velocity, &velocity, &g_hero.motion.displacement);
        if (g_hero.ground_moby && get_moby_ride(g_hero.ground_moby) && mode != PREDICT_MOVING_GROUND)
            FastVecAdd(&velocity, &velocity, &g_hero.motion.displacement);
        frames = scale_ticks(300);
    } else {
        /* On its way: its timer counts how long it lies still, so it is 0 in the air, and nothing is found. */
        u8 *owner_vars = vars->owner->pvars;

        qcopy(&pos, &m->pos);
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
    /* A wall between the hero and the hand: the mark goes there. */
    from.q = ((Vec4 *)&g_hero.moby->pos)->q;
    from.f[2] = pos.f[2];
    if (coll_line_v(&from, &pos, COLL_BOTH_SIDES, g_hero.moby, 0) && (CollType() || 0.0f < velocity.f[2])) {
        if (HIT_MOBY != 0 && coll_hit_result.surface <= 0) {
            if ((HIT_MOBY != g_hero.moby && HIT_MOBY != vars->owner) || frames < scale_ticks(300) - scale_ticks(10)) {
                /* On a moby the mark goes to its middle, not to the point that the Decoy touches. */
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
    while (!fast_dec_timer(&frames) && !found) {
        qcopy(&last_pos, &pos);
        for (i = 9; i >= 0; i--) {
            FastVecAdd(&pos, &pos, &velocity);
            velocity.f[2] -= g_frame_time_sq * DECOY_GRAVITY;
        }
        if (!coll_line_v(&last_pos, &pos, COLL_BOTH_SIDES, m, 0))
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
            goto ret0;
    }
    if (mode != PREDICT_HIDE_ON_MOVING_GROUND || HIT_MOBY == 0 || !get_moby_ride(HIT_MOBY))
        AddDrawCallback(draw_decoy_landing_marker_r, m);
    vars->landing_normal = coll_hit_normal;
    /* A little closer to the camera, so that the ground does not hide it. */
    FastVecSub(&last_pos, &vars->landing, &level_camera_pos);
    FastVecScale(&last_pos, &last_pos, 0.95f);
    FastVecAdd(&vars->landing, &last_pos, &level_camera_pos);
    return 1;
ret0:
    /* a second return 0 block, as in retail */
    return 0;
}

extern float Spring_v(float *, float, float *, float, float, float) __asm__("func_L00_0025C918");
extern short g_frame_time_sq_s __asm__("D_0015EE70"); /* KEPT: addressed as if it were small */

/* Lets the hero push a Decoy when still_frames is not 0: within a metre it goes 1.4 metres away, and falls if
   there is no ground.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002bffa8.c, FUN_L00_002c40a0. */
void update_decoy_proximity_motion(Moby *m) {
    DecoyVars *vars = (DecoyVars *)m->pvars;
    Hero *hero = &g_hero;
    s32 still_frames = hero->still_frames;
    f32 away[4];
    f32 too_close, distance, ground;
    if (vars->is_pushed == 0) {
        if (still_frames == 0)
            return;
        if (!(vec_distance_xy(&hero->motion.pos, &m->pos) < 1.0f))
            return;
        if (!(absolute_float(hero->motion.pos.f[2] - m->pos.z) < 1.3f))
            return;
        vars->is_pushed = 1;
    }
    /* A spring moves it away from the hero. */
    FastVecSub(away, &m->pos, &hero->motion.pos);
    away[2] = 0.0f;
    too_close = vector_length_xy(away) - 1.4f;
    if (too_close > 0.0f)
        too_close = 0.0f;
    if (still_frames == 0)
        too_close = 0.0f;
    Spring_v(&too_close, 0.0f, &vars->push_speed, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f,
             g_frame_time * 4.0f);
    if (too_close == 0.0f && vars->push_speed == 0.0f) {
        if (absolute_float(m->pos.z - probe_ground_height(&m->pos, 0, 0.5f)) < 0.02f)
            vars->is_pushed = 0;
    }
    distance = FastVecLength(away);
    if (distance < vars->push_speed)
        vars->push_speed = distance;
    if (vars->push_speed < distance)
        vec_scale_to_length(away, away, vars->push_speed);
    MoveMobyWithCollision(m, away, 0.5f, 0.4f, 0.0f, 0);
    /* And it falls. */
    ground = probe_ground_height(&m->pos, 0, 0.5f);
    if (m->pos.z < ground) {
        m->pos.z = ground;
        vars->push_fall_speed = 0.0f;
    } else {
        vars->push_fall_speed = vars->push_fall_speed - *(float *)&g_frame_time_sq_s * 24.0f;
        m->pos.z = m->pos.z + vars->push_fall_speed;
        if (m->pos.z < ground)
            m->pos.z = ground;
    }
}

/* Deletes the Decoy with sparks when what the last collision test hit is water, lava or the like. */
void destroy_decoy_on_selected_materials(Moby *m) {
    switch (CollType()) {
        case GROUND_WATER:
        case GROUND_BURNING:
        case GROUND_QUICKSAND:
        case GROUND_SLIPPERY:
        case GROUND_DEADLY:
        case GROUND_SLIPPERY_NO_LEDGE:
        case GROUND_ICE_WATER:
            destroy_decoy_with_particles(m);
            break;
    }
}

/* HitInfo.flags of the hits that a Decoy looks at. */
#define HIT_DECOY_MASK (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_HURTS_HERO)

/* How a moby has to lean to stand on a slope, seen from its own yaw. */
#define LEAN_WITH_SLOPE(vars, m, normal, turned)                                                             \
    {                                                                                                        \
        float cos, sin;                                                                                      \
        cos = FastCos((m)->rot.z);                                                                           \
        sin = FastSin((m)->rot.z);                                                                           \
        turned[0] = normal[0] * cos + normal[1] * sin;                                                       \
        cos = FastCos((m)->rot.z);                                                                           \
        sin = FastSin((m)->rot.z);                                                                           \
        turned[1] = normal[1] * cos - normal[0] * sin;                                                       \
        turned[2] = normal[2];                                                                               \
        (vars)->lean_x = -fast_atan2(square_root(turned[0] * turned[0] + turned[2] * turned[2]), turned[1]); \
        (vars)->lean_y = fast_atan2(turned[2], turned[0]);                                                   \
    }

extern void add_random_offset_to_vector_xyz_v(float, void *) __asm__("func_L00_00260958");
extern int MoveMobyWithCollision_i(void *, void *, float, float, float, int) __asm__("func_L00_00259868");

/* KEPT: the hit is put together on top of the vectors `away` and `normal`. */
#define HIT ((HitInfo *)away)

#define REMOVE_DECOY(m)                    \
    moby_index_list_remove(m, decoy_list); \
    DeleteMoby(m);

/* Decoy: one frame.
   Still in the hand, it goes when the glove goes or the hero gets into a vehicle. Thrown, it bounces until it lies
   still on ground that is not too steep, and stands up there for the robots to shoot at. When the gold one breaks,
   that hurts all that is near. */
void decoy_update(Moby *m) {
    int gold = hero_globals_base[6]; /* KEPT: gold_weapon_purchased[ITEM_DECOY_GLOVE] */
    DecoyVars *vars = (DecoyVars *)m->pvars;
    Moby *other;
    HitMessage *message;
    Moby *ground;
    float pos[4] __attribute__((aligned(16)));
    float away[4] __attribute__((aligned(16)));
    float normal[4] __attribute__((aligned(16)));
    float turned[4] __attribute__((aligned(16)));
    float length, angle, rate, gold_factor, damage;
    int i, hits;
    short *entry;

    if (m->oclass == MOBY_CLASS_DECOY)
        gold = 0;
    gold_factor = IntToFloat(gold);
    if (OUT_OF_LEVEL(m->pos)) {
        REMOVE_DECOY(m)
        return;
    }
    {
        /* In the hand it goes with the glove, and when the hero gets into a vehicle. */
        if ((g_hero.items[0].moby == 0 || g_hero.items[0].moby->oclass != MOBY_CLASS_DECOY_GLOVE) &&
            m->state == DECOY_IN_HAND) {
            REMOVE_DECOY(m)
            return;
        }
    }
    {
        if (g_hero.vehicle_mode != 0 && m->state == DECOY_IN_HAND) {
            REMOVE_DECOY(m)
            return;
        }
    }
    vars->age = vars->age + 1;
    if (g_hero.hide_hero != 0 && m->state < DECOY_FLIES)
        m->flags = m->flags | MOBY_HIDDEN | MOBY_NO_ANIM;
    else
        m->flags = m->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    /* On ground that moves, first try a landing on it; else show the mark on ground that stands still. */
    if (vars->owner->oclass == MOBY_CLASS_DECOY_GLOVE && vars->released == 0 && FastVecLength(&vars->velocity) > 0.0f) {
        ground = g_hero.ground_moby;
        if (ground == 0 || get_moby_ride(ground) == 0) {
            predict_decoy_landing(vars, m, PREDICT_ANY);
        } else if (predict_decoy_landing(vars, m, PREDICT_MOVING_GROUND) == 0) {
            predict_decoy_landing(vars, m, PREDICT_HIDE_ON_MOVING_GROUND);
        }
    }
    switch (m->state) {
        case DECOY_STARTS:
            m->state = DECOY_IN_HAND;
            vars->timer = 0;
            m->collision_disable = -1;
            vars->hit_timer = 0;
            vars->hit_once = 0;
            break;
        case DECOY_IN_HAND:
            vars->timer = 0;
            {
                Moby *glove = vars->owner;
                if (glove != 0 && (glove->state & 0xF0) != 240 && (glove = g_hero.items[0].moby) != 0 &&
                    glove->oclass == MOBY_CLASS_DECOY_GLOVE)
                    return;
            }
            REMOVE_DECOY(m)
            return;
        case DECOY_FLIES:
            if (m->scale < m->pclass->scale)
                m->scale = m->scale + frame_scale * 0.02f;
            qcopy(pos, &m->pos);
            vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * DECOY_GRAVITY;
            /* Decoys push each other away when they are closer than 1.8. */
            for (i = 1; i <= decoy_list[0]; i++) {
                entry = decoy_list + i;
                other = moby_array_start + *entry;
                if (other != m && other->state > DECOY_IN_HAND && other != 0 && other->state != MOBY_FREE &&
                    other->state != MOBY_DELETED) {
                    FastVecSub(away, &m->pos, &other->pos);
                    away[2] = 0.0f;
                    {
                        float d = FastVecLength(away);
                        if (d < 1.8f) {
                            FastVecScale(away, away, (1.8f - d) * 0.015f);
                            FastVecAdd(&vars->velocity, &vars->velocity, away);
                        }
                    }
                }
            }
            /* In first person it flies through the hero. */
            if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON)
                g_hero.moby->collision = 0;
            hits = MoveMobyWithCollision_i(m, &vars->velocity, 0.2f, 0.2f, 0.0f, 0);
            if (hits & 1) {
                qcopy(away, &m->pos);
                away[2] = away[2] + 0.2f;
                if (coll_sphere(0.23f, away, 0, m) != 0) {
                    /* And the hero pushes it away too. */
                    if (vars->velocity.f[2] < 0.0f) {
                        FastVecSub(normal, &m->pos, &g_hero.motion.pos);
                        normal[2] = 0.0f;
                        {
                            float d = FastVecLength(normal);
                            if (d < 1.8f) {
                                FastVecScale(normal, normal, (1.8f - d) * 0.015f);
                                FastVecAdd(&vars->velocity, &vars->velocity, normal);
                            }
                        }
                    }
                    /* It bounces, with a fifth of its speed; off a moby with a little more than it had. */
                    reflect_vector(&vars->velocity, &vars->velocity, &coll_hit_result.normal);
                    if (HIT_MOBY != 0 && coll_hit_result.surface <= 0)
                        FastVecScale(&vars->velocity, &vars->velocity, 1.05f);
                    else
                        FastVecScale(&vars->velocity, &vars->velocity, 0.2f);
                    length = FastVecLength(&vars->velocity);
                    /* Slow enough, and not steeper than 35 degrees: it stands up. On a moby only after four seconds. */
                    if (length < frame_scale * 0.01f ||
                        (g_hero.ground_moby != 0 && get_moby_ride(g_hero.ground_moby) != 0 &&
                         FastVecLength(&vars->velocity) <
                             frame_scale * 0.01f + FastVecLength(&g_hero.motion.displacement))) {
                        angle = fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(&coll_hit_result.normal));
                        if (angle < DEG(35)) {
                            int rest_ticks = (unsigned short)vars->timer + 1;
                            vars->timer = rest_ticks;
                            if (HIT_MOBY == 0 || coll_hit_result.surface > 0 || (short)rest_ticks > scale_ticks(240)) {
                                BLEND_TO(m, 1, 10)
                                m->collision = m->pclass->collision;
                                m->collision_disable = 0;
                                qzero(&vars->velocity);
                                m->state = DECOY_STANDS;
                                vars->timer = (short)scale_ticks(600);
                                m->pos.z = coll_hit_result.point.f[2];
                                qcopy(normal, &coll_hit_result.normal);
                                {
                                    float cos, sin;
                                    cos = FastCos(m->rot.z);
                                    sin = FastSin(m->rot.z);
                                    turned[0] = normal[0] * cos + normal[1] * sin;
                                }
                                {
                                    float cos, sin;
                                    cos = FastCos(m->rot.z);
                                    sin = FastSin(m->rot.z);
                                    turned[1] = normal[1] * cos - normal[0] * sin;
                                    turned[2] = normal[2];
                                    vars->lean_x = -fast_atan2(
                                        square_root(turned[0] * turned[0] + turned[2] * turned[2]), turned[1]);
                                    vars->lean_y = fast_atan2(turned[2], turned[0]);
                                }
                                rate = 0.1f;
                                m->rot.x =
                                    FastAddRots(m->rot.x, FastSubRots(vars->lean_x, m->rot.x) * (frame_scale * rate));
                                m->rot.y =
                                    FastAddRots(m->rot.y, FastSubRots(vars->lean_y, m->rot.y) * (frame_scale * rate));
                            }
                        }
                    }
                    destroy_decoy_on_selected_materials(m);
                    if (fast_dec_byte_timer(&vars->sound_timer) != 0) {
                        Moby_PlaySound(0, 0, m);
                        vars->sound_timer = (unsigned char)scale_ticks(20);
                    } else {
                        add_random_offset_to_vector_xyz_v(g_frame_time, &vars->velocity);
                    }
                }
            }
            if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
                Moby *hero_moby = g_hero.moby;
                hero_moby->collision = hero_moby->pclass->collision;
            }
            break;
        case DECOY_STANDS:
        case DECOY_AT_WALL:
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
            if (g_hero.state.current == HERO_STATE_SLIDE) {
                if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < 1.5f)
                    post_hit_message_without_push(1000.0f, m, m, HIT_FROM_MOBY, &g_hero.motion.pos);
            }
#endif
            message = (HitMessage *)MobyGetHitMessage(m, HIT_DECOY_MASK, 0);
            m->rot.x = FastAddRots(m->rot.x, FastSubRots(vars->lean_x, m->rot.x) * (frame_scale * 0.1f));
            m->rot.y = FastAddRots(m->rot.y, FastSubRots(vars->lean_y, m->rot.y) * (frame_scale * 0.1f));
            update_decoy_proximity_motion(m);
            fast_dec_timer(&vars->attacker_timer);
            FastDecTimer(&vars->hit_timer);
            if (message != 0) {
                /* One attacker can hurt it again only after half a second. */
                if ((s32)message->source != vars->attacker) {
                    vars->attacker = (s32)message->source;
                    vars->attacker_timer = scale_ticks(30);
                } else if (vars->attacker_timer <= 0) {
                    vars->attacker = (s32)message->source;
                    vars->attacker_timer = scale_ticks(30);
                } else
                    goto skip;
                {
                    if (vars->hit_timer == 0) {
                        /* After a first weak hit (kind 1, strength 1) it takes none for 100 ticks. */
                        if (*(u16 *)&message->kind == 257 /* KEPT: kind 1, strength 1 */ && vars->hit_timer == 0 &&
                            vars->hit_once == 0) {
                            vars->hit_timer = (short)scale_ticks(100);
                            vars->hit_once = 1;
                        } else {
                            vars->hit_once = 0;
                        }
                        Moby_PlaySound(0, 0, m);
                        damage = message->damage;
                        vars->fade.color[0] = 250;
                        vars->health = vars->health - damage;
                        StartColorFade(m, vars);
                        if (vars->health < 0.0f) {
                            /* Broken. The gold one takes others with it: 2 damage within 3. */
                            float a = frame_scale * 0.5f;
                            float b = frame_scale * 0.7f;
                            *(VecQuad *)away = 0;
                            away[0] = a;
                            away[2] = b;
                            away[1] = a;
                            *(VecQuad *)pos = *(VecQuad *)away;
                            add_random_offset_to_vector_xyz_v(a, pos);
                            spawn_explosion_v(m, pos, 0, 0.0f, 0.0f, 0, 0, 0, 4.0f, 3.0f, 9.0f, 2, 1.0f, 12.0f, 1, 1,
                                              -1, gold);
                            if (gold != 0) {
                                initialize_hit_descriptor(gold_factor + gold_factor, away, m, HIT_FROM_BLAST);
                                HIT->kind = HIT_KIND_BOMB;
                                HIT->strength = 1;
                                HIT->source_class = m->oclass;
                                coll_sphere_mobys(gold_factor * 3.0f, &m->pos, COLL_BOTH_SIDES, m, away);
                            }
                            REMOVE_DECOY(m)
                            return;
                        }
                    }
                }
            }
        skip:
            m->hit_slot = MOBY_NO_HIT;
            StepColorFade(m, vars);
            if ((m->anim_flags & MOBY_ANIM_LOOPED) != 0) {
                BLEND_TO(m, 2, 10)
                m->anim_speed = random_float_between(0.7f, 1.05f);
            }
            if (m->state != DECOY_AT_WALL) {
                length = probe_ground_height(&m->pos, 0, 0.5f);
                if (length == 0.0f)
                    return;
                destroy_decoy_on_selected_materials(m);
                /* The ground went away: it falls, and leans with the new ground. */
                if (length + 0.02f < m->pos.z) {
                    vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * 9.8f;
                    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
                    length = probe_ground_height(&m->pos, 0, 0.5f);
                    if (m->pos.z < length) {
                        m->pos.z = length;
                        qzero(&vars->velocity);
                        qcopy(pos, &coll_hit_result.normal);
                        LEAN_WITH_SLOPE(vars, m, pos, away)
                    }
                } else {
                    qzero(&vars->velocity);
                }
                /* It goes with the ground when that turns. */
                if (HIT_MOBY != 0)
                    RotateWithMoby(m, HIT_MOBY, &m->pos, &m->rot, &m->pos, &m->rot);
            } else {
                /* At a wall: it still grows, and folds up when its time is over. */
                if (m->scale < m->pclass->scale)
                    m->scale = m->scale + frame_scale * 0.02f;
                if (FastDecTimer(&vars->timer) != 0) {
                    BLEND_TO(m, 0, 60)
                    moby_index_list_remove(m, decoy_list);
                    m->state = DECOY_FOLDS;
                }
            }
            break;
        case DECOY_FOLDS:
            length = probe_ground_height(&m->pos, 0, 0.5f);
            if (length != 0.0f && HIT_MOBY != 0)
                RotateWithMoby(m, HIT_MOBY, &m->pos, &m->rot, &m->pos, &m->rot);
            if ((m->anim_flags & MOBY_ANIM_LOOPED) != 0)
                *(int *)&m->anim_speed = 0;
            if (FastDecTimer(&vars->timer) != 0 || (m->anim_flags & MOBY_ANIM_LOOPED) != 0)
                m->state = DECOY_SHRINKS;
            break;
        case DECOY_SHRINKS:
            length = probe_ground_height(&m->pos, 0, 0.5f);
            if (length != 0.0f && HIT_MOBY != 0)
                RotateWithMoby(m, HIT_MOBY, &m->pos, &m->rot, &m->pos, &m->rot);
            m->scale = m->scale - m->scale * (frame_scale * 0.02f);
            if (!(m->scale < m->pclass->scale * 0.1f))
                return;
            DeleteMoby(m);
            break;
        case DECOY_STATE_7:
        default:
            m->state = DECOY_STARTS;
            break;
    }
}

/* ---- Ammo that lies around ---- */

/* Makes ammo for the weapon that lies at `pos`; amount -1: as much as normal. Returns 0 if the weapon has none. All
   callers give 0 as `unused`, and nothing reads the variable that keeps it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002bffa8.c, FUN_L00_002c52a8. */
Moby *spawn_ammo_pickup(void *pos, int weapon, int amount, int unused) {
    Moby *m = (Moby *)0;
    AmmoPickupVars *vars;
    {
        ItemDef *item = &item_defs[weapon];
        if (item->ammo_class > 0)
            m = (Moby *)CreateMoby(item->ammo_class);
    }
    if (m != 0) {
        m->update_dist = 255;
        m->draw_dist = 255;
        vars = (AmmoPickupVars *)m->pvars;
        m->visible = 1;
        m->state = AMMO_LIES;
        m->command = 0;
        qcopy(&m->pos, pos);
        if (amount == -1) {
            vars->amount = item_price_table[weapon].pickup_ammo;
        } else {
            vars->amount = amount;
        }
        vars->weapon = weapon;
        vars->unk_0C = (float)unused;
        vars->timer = scale_ticks(16);
        vars->resting_height = m->pos.z;
        moby_build_matrix(m);
        copy_hero_light(m);
    }
    return m;
}

#define AMMO_GRAVITY 4.9f /* twice per frame */

/* Tells the hero has the ammo: `got` pieces of it. */
#define SHOW_AMMO_MESSAGE(text, weapon_id, got)      \
    if ((got) == 1) {                                \
        text = item_defs[weapon_id].pickup_text_one; \
    } else {                                         \
        text = item_defs[weapon_id].pickup_text;     \
    }                                                \
    queue_formatted_dialogue_message(text, got, -1);

#define AMMO_PICKUP_TOTALS ((int *)VIA_BASE(weapon_ammo_pickup_totals))

/* Ammo that lies around: one frame. All kinds have this update.
   It falls, and the hero who is close enough gets it. With full ammo it stays and gets faint. */
void ammo_pickup_update(Moby *m) {
    AmmoPickupVars *vars;
    unsigned int state;
    Vec4A position;
    Vec4A predicted;
    float alpha;
    float magnitude;
    float current;
    float target;
    float step;
    float remaining;
    vars = (AmmoPickupVars *)m->pvars;
    fast_dec_timer(&vars->timer);
    state = m->state;
    if (state == AMMO_LIES || state == AMMO_GROWS || state == AMMO_NOT_NEEDED) {
        magnitude = FastVecLength(&vars->velocity);
        /* It falls, and stays out of walls. */
        if (magnitude != 0.0f) {
            qcopy(&position, &m->pos);
            position.z += 0.5f;
            if (coll_sphere(0.4f, &position, COLL_NO_SHAPES, 0)) {
                qcopy(&m->pos, &level_coll_resolved_pos);
                m->pos.z -= 0.5f;
            }
        }
        vars->velocity.z -= g_frame_time_sq * AMMO_GRAVITY;
        FastVecAdd(&predicted, &m->pos, &vars->velocity);
        vars->velocity.z -= g_frame_time_sq * AMMO_GRAVITY;
        qcopy(&position, &m->pos);
        position.z += 0.1f;
        if (coll_line(&position, &predicted, COLL_NO_SHAPES, 0, 0)) {
            clear_vector(&vars->velocity);
            qcopy(&m->pos, &level_coll_hit_point);
        } else {
            qcopy(&m->pos, &predicted);
        }
    }
    switch (m->state) {
        case AMMO_STARTS:
            m->state = AMMO_LIES;
            break;
        case AMMO_LIES: {
            Hero *player;
            float *alpha_at;
            float height;
            float distance;
            int duration;
            int can_take;
            int weapon;
            int weapon2;
            int weapon3;
            int before;
            int after;
            int got;
            int text;
            int frames;
            int frames_since;
            int max_ammo;
            alpha_at = &alpha;
            *alpha_at = (float)m->alpha;
            duration = scale_ticks(30);
            ApproachValue(alpha_at, 128.0f, (float)(128 / duration));
            m->alpha = truncate_float_to_s32(*alpha_at);
            if (vars->timer > 0)
                return;
            if (FastVecLength(&vars->velocity) != 0.0f)
                return;
            player = &g_hero;
            can_take = 1;
            /* Close enough, room for it, and alive? */
            height = absolute_float(m->pos.z - player->motion.pos.f[2]);
            if (player->reach_height < height) {
                can_take = 0;
            } else {
                distance = vec_distance_xy(&m->pos, &player->motion.pos);
                if (player->reach_distance < distance)
                    can_take = 0;
            }
            weapon = vars->weapon;
            before = weapon_ammo_counts[weapon];
            max_ammo = item_price_table[weapon].max_ammo;
            if (before >= max_ammo)
                can_take = 0;
            /* Fell off something: else it would be lost. */
            if (m->pos.z < vars->resting_height - 2.0f)
                can_take = 1;
            if (g_hero.health.hp == 0)
                can_take = 0;
            if (!can_take)
                goto pickup_failed;

            {
                add_ammo(weapon, vars->amount);
                weapon2 = vars->weapon;
                after = weapon_ammo_counts[weapon2];
                if (before < after) {
                    got = after - before;
                    SHOW_AMMO_MESSAGE(text, weapon2, got)
                }
                /* It jumps up, then flies to the hero. The sound comes at most six times a second. */
                weapon3 = vars->weapon;
                AMMO_PICKUP_TOTALS[weapon3] += weapon_ammo_counts[weapon3] - before;
                m->state = AMMO_TAKEN;
                m->scale *= frame_scale * 0.20000005f + 1.0f;
                clear_vector(&vars->velocity);
                frames = level_frame_count - ammo_pickup_sound_frame;
                vars->rise_speed = g_frame_time * 8.0f;
                frames_since = absolute_int(frames);
                if (scale_ticks(10) < frames_since) {
                    Sound_PlayClassSound(0, 0, (int)m, MOBY_CLASS_TESLA_CLAW_AMMO);
                    ammo_pickup_sound_frame = level_frame_count;
                }
                return;
            }
        pickup_failed:
            if (m->alpha < 255)
                ++m->alpha;
            /* The hero stands in it and cannot use it. */
            if (moby_bounds_distance(m, g_hero.moby) <= -0.2f) {
                m->state = AMMO_NOT_NEEDED;
                vars->recovery_timer = scale_ticks(60);
            }
            return;
        }
        case AMMO_TAKEN: {
            float limit;
            float distance;
            float factor;
            float class_scale;
            /* Faster and faster to the middle of the hero, and smaller when close. */
            ApproachValue(&vars->rise_speed, 0.0f, g_frame_time_sq * 24.0f);
            m->pos.z += vars->rise_speed;
            limit = FastVecLength(&vars->velocity);
            ApproachValue(&limit, g_frame_time * 64.0f, g_frame_time_sq * 24.0f);
            FastVecSub(&vars->velocity, &g_hero.motion.body_center, &m->pos);
            if (m->scale == 0.0f || FastVecLength(&vars->velocity) < limit) {
                DeleteMoby(m);
                return;
            }
            vec_scale_to_length(&vars->velocity, &vars->velocity, limit);
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            distance = fast_vec_dist(&m->pos, &g_hero.motion.body_center);
            factor = (float)scale_ticks(30);
            factor = factor * limit;
            factor = factor + 0.01f;
            distance = distance / factor;
            if (1.0f < distance) {
                distance = 1.0f;
            } else if (distance < 0.3f) {
                distance = 0.3f;
            }
            class_scale = m->pclass->scale;
            ApproachValue(&m->scale, class_scale * distance, class_scale * 0.1f);
            return;
        }
        case AMMO_NOT_NEEDED: {
            float *alpha_at;
            float angle;
            float goal;
            float target;
            int phase;
            int frames_since;
            int weapon;
            /* The faint light goes up and down once every 60 frames. */
            phase = level_frame_count % 60;
            alpha = (float)m->alpha;
            angle = (float)phase / 60.0f;
            angle = angle * 6.28318f;
            angle = angle - 3.14159f;
            goal = FastCos(angle);
            goal = goal * 5.0f;
            goal = goal + 5.0f;
            target = (float)(truncate_float_to_s32(goal) + 10);
            alpha_at = &alpha;
            frames_since = scale_ticks(30);
            ApproachValue(alpha_at, target, (float)(128 / frames_since));
            m->alpha = truncate_float_to_s32(*alpha_at);
            if (moby_bounds_distance(m, g_hero.moby) >= 0.0f) {
                m->state = AMMO_LIES;
                return;
            }
            weapon = vars->weapon;
            if (weapon_ammo_counts[weapon] < item_price_table[weapon].max_ammo) {
                m->state = AMMO_LIES;
            }
            return;
        }
        case AMMO_GROWS:
            current = m->scale;
            target = m->pclass->scale;
            step = frame_scale * 0.03f;
            current += (target - current) * step;
            m->scale = current;
            target = m->pclass->scale;
            remaining = (target - current) / target;
            if (remaining < 0.01f) {
                m->scale = target;
                m->state = AMMO_LIES;
                m->collision = m->pclass->collision;
            }
            break;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_002C6F40);

/* Gives the hero the ammo, for the Suck Cannon and the Wrench. Returns 0 if there is no need for it or somebody has it
   already. If a part of it did not fit, the rest goes too.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002bffa8.c, FUN_L00_002c5be8. */
int try_collect_ammo_pickup(Moby *m) {
    AmmoPickupVars *vars = (AmmoPickupVars *)m->pvars;
    int before, after, text, frames;
    float left_over; /* what did not fit */
    if (m->state == AMMO_TAKEN) {
    fail:
        return 0;
    }
    before = weapon_ammo_counts[vars->weapon];
    left_over = add_ammo(vars->weapon, vars->amount);
    after = weapon_ammo_counts[vars->weapon];
    if (before >= after)
        goto fail;
    SHOW_AMMO_MESSAGE(text, vars->weapon, after - before)
    if (left_over < (float)vars->amount) {
        AMMO_PICKUP_TOTALS[vars->weapon] += weapon_ammo_counts[vars->weapon] - before;
        m->state = AMMO_TAKEN;
        m->scale *= frame_scale * 0.20000005f + 1.0f;
        clear_vector(&vars->velocity);
        frames = level_frame_count - ammo_pickup_sound_frame;
        vars->rise_speed = g_frame_time * 8.0f;
        {
            int frames_since = absolute_int(frames);
            if (scale_ticks(10) < frames_since) {
                Sound_PlayClassSound(0, 0, (int)m, MOBY_CLASS_TESLA_CLAW_AMMO);
                ammo_pickup_sound_frame = level_frame_count;
            }
        }
    }
    return 1;
}

/* ---- Swingshot ---- */

/* Moby.state of the Swingshot */
enum SwingshotState {
    SWINGSHOT_STARTS = 0,
    SWINGSHOT_READY = 1,
    SWINGSHOT_HOOK_FLIES = 2, /* to a target that pulls the hero */
    SWINGSHOT_HOOK_HITS = 3,
    SWINGSHOT_TIGHTENS = 4, /* the cable swings out */
    SWINGSHOT_PULLS = 5,
    SWINGSHOT_LETS_GO = 6,
    SWINGSHOT_REELS_IN = 7,
    SWINGSHOT_8 = 8, /* nothing sets it; the hook would fold up */
    SWINGSHOT_SWING_HOOK_FLIES = 9, /* to a target that the hero swings from */
    SWINGSHOT_SWING_HOOK_HITS = 10,
    SWINGSHOT_SWING_TIGHTENS = 11,
    SWINGSHOT_SWINGS = 12,
    SWINGSHOT_SWING_LETS_GO = 13,
    SWINGSHOT_SWING_REELS_IN = 14,
    SWINGSHOT_STATE_15 = 15 /* does nothing; nothing sets it */
};

/* Swingshot */
typedef struct SwingshotVars {
    u8 pad_00[20];
    Moby *hook; /* 0x14 */
    f32 wave_phase; /* 0x18 the cable swings to both sides */
    f32 wave_length; /* 0x1C half of a wave */
    f32 wave_size; /* 0x20 0: the cable is straight */
} SwingshotVars;

/* The hook of the Swingshot */
typedef struct SwingshotHookVars {
    Moby *owner; /* 0x00 the Swingshot */
    f32 speed; /* 0x04 per frame */
} SwingshotHookVars;

/* The three rows of Moby.rot_row0. */
typedef struct MobyBasis {
    Vec4 row[3];
} MobyBasis;

typedef float CableVec[4] __attribute__((aligned(16)));

#define CABLE_PIECE 0.2f
#define CABLE_HALF_WIDTH 0.05f

/* Draws the cable from the hook to the glove: one picture for each 20 centimetres, that all face the camera. It waves
   most in the middle.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002bffa8.c, FUN_L00_002c5dc8. */
void draw_swingshot_cable(Moby *m) {
    SwingshotVars *vars;
    WorldQuad quad;
    CableVec from, pos, glove, along, side, up, wave, to_camera, width;
    float length, done, swing;
    float half_width = CABLE_HALF_WIDTH;
    if (m == 0)
        return;
    vars = (SwingshotVars *)m->pvars;
    if (vars == 0)
        return;
    quad.tex0 = GetEffectTex(15);
    quad.color[3] = GRAY;
    quad.color[2] = GRAY;
    quad.color[1] = GRAY;
    quad.color[0] = GRAY;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.alpha = GS_BLEND_MIX | GS_BLEND_FIXED(255);
    quad.uv[0][0] = 0;
    quad.uv[0][1] = 0;
    quad.uv[1][0] = 1.0f;
    quad.uv[1][1] = 0;
    quad.uv[2][0] = 0;
    quad.uv[2][1] = 1.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    moby_point_position(m, 0, glove);
    qcopy(from, &vars->hook->pos);
    qcopy(pos, from);
    FastVecSub(along, glove, from);
    done = 0.0f;
    length = FastVecLength(along);
    qcopy(wave, along);
    wave[2] = wave[2] - 0.1f;
    /* It waves to the side, across the cable. */
    FastVecCross(side, along, wave);
    FastVecCross(up, along, side);
    qcopy(quad.corner[0], from);
    qcopy(quad.corner[2], from);
    quad.corner[0][2] = quad.corner[0][2] - half_width;
    quad.corner[2][2] = quad.corner[2][2] + half_width;
    swing = FastCos(FastNormalizeAngle(vars->wave_phase));
    /* From the hook to the glove. The end of one piece is the start of the next. */
    while (done < length) {
        float step = CABLE_PIECE;
        float left = length - done;
        float angle, size, middle, ripple;
        if (left < step)
            step = left;
        done += step;
        angle = done * DEG(180);
        middle = FastSin(angle / length);
        ripple = FastSin(FastNormalizeAngle(angle / vars->wave_length));
        size = ripple * middle;
        size = size * swing;
        size = size * vars->wave_size;
        vec_scale_to_length(along, along, step);
        FastVecAdd(pos, pos, along);
        qcopy(quad.corner[1], pos);
        qcopy(quad.corner[3], pos);
        FastVecSub(to_camera, &level_camera_pos, pos);
        FastVecCross(width, to_camera, along);
        vec_scale_to_length(width, width, CABLE_HALF_WIDTH);
        FastVecAdd(quad.corner[1], quad.corner[1], width);
        FastVecSub(quad.corner[3], quad.corner[3], width);
        vec_scale_to_length(wave, side, size);
        FastVecAdd(quad.corner[1], quad.corner[1], wave);
        FastVecAdd(quad.corner[3], quad.corner[3], wave);
        draw_world_quad(&quad, 0, 1);
        qcopy(from, pos);
        qcopy(quad.corner[0], quad.corner[1]);
        qcopy(quad.corner[2], quad.corner[3]);
    }
}

extern Moby *spawn_swingshot_hook_r(Moby *, float) __asm__("func_L00_002C82E8");
extern void queue_sprite(int, int, float, void *, int, float, int, float, int);
extern void AddDrawCallback_v(void (*)(Moby *), void *) __asm__("func_001F49B0");
extern void draw_swingshot_cable_r(Moby *) __asm__("func_L00_002C7128");

#define ARROWS(target, color, size) queue_sprite((int)m, color, size, target, 36, 0.0f, -1, 90.0f, 4)

#define DRAW_CABLE AddDrawCallback_v(draw_swingshot_cable_r, m)

/* A new cable: it waves a lot. */
#define START_CABLE(size)     \
    vars->wave_size = size;   \
    vars->wave_length = 1.0f; \
    vars->wave_phase = 0.0f;

/* The cable swings from side to side (once in 9 frames), less each time. */
#define CABLE_STRAIGHTENS(rate)                    \
    vars->wave_phase = vars->wave_phase + DEG(40); \
    vars->wave_size = vars->wave_size * (frame_scale * (rate) + 1.0f);

#define CABLE_TIGHT 0.168000013f /* waves smaller than this count as straight */
#define HOOK_SPEED 24.0f
#define HOOK_BACK_SPEED 80.0f

/* Swingshot: one frame.
   Shows what the hook can reach, shoots it at the target that the hero code chose, and tells the hero code when the
   cable is tight. States 2 to 7 are for targets that pull the hero, 9 to 14 for those to swing from. */
void swingshot_update(Moby *m) {
    Vec4 way;
    Vec4 from;
    SwingshotVars *vars;
    SwingshotHookVars *hook_vars;
    float speed;
    int frames;

    if (m == 0)
        return;
    if (g_hero.state.current == HERO_STATE_LOOK)
        HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
    vars = (SwingshotVars *)m->pvars;
    if (vars == 0)
        return;
    hook_vars = 0;
    if (!vars->hook)
        vars->hook = spawn_swingshot_hook_r(m, g_frame_time * HOOK_SPEED);
    if (vars->hook)
        hook_vars = (SwingshotHookVars *)vars->hook->pvars;
    /* First person: red arrows in the middle, green ones on what it can reach. */
    if ((g_hero.state.current == HERO_STATE_LOOK || g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) &&
        g_hero.state_timer >= 2) {
        ARROWS(0, 0xFF0000FF, 1.0f);
        if (g_hero.grapple_target_in_sight && g_hero.grapple_target)
            ARROWS(&g_hero.grapple_target->pos, 0xFF00FF00, 0.5f);
        else if (g_hero.swing_target)
            ARROWS(&g_hero.swing_target->pos, 0xFF00FF00, 0.5f);
    }
    switch (m->state) {
        case SWINGSHOT_STARTS:
        case SWINGSHOT_READY:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 1, 10)
                m->state = SWINGSHOT_READY;
            }
            if (vars->hook) {
                moby_point_position(m, 0, &vars->hook->pos);
                *(MobyBasis *)&vars->hook->rot_row0 = *(MobyBasis *)&m->rot_row0;
            }
            /* The hero code has a target that pulls: shoot. */
            if (g_hero.state.current == HERO_STATE_GRAPPLE_SHOOT ||
                (g_hero.state.control_mode == HERO_MODE_GRIND && g_hero.grind_hook_flying)) {
                if (hook_vars) {
                    START_CABLE(0.28f)
                    hook_vars->speed = g_frame_time * HOOK_SPEED;
                    BLEND_TO(m, 3, 10)
                    Moby_PlaySound(0, 0, m);
                    m->state = SWINGSHOT_HOOK_FLIES;
                }
            }
            /* Or one to swing from: the hook gets there in 7 ticks, 5 when the Swingshot has just come out. */
            if (g_hero.state.current == HERO_STATE_GRAPPLE_SWING && hook_vars) {
                speed = fast_vec_dist(&g_hero.swing_target_moby->pos, &vars->hook->pos);
                frames = scale_ticks(7);
                if (g_hero.items[0].ready_frames < scale_ticks(30))
                    frames = scale_ticks(5);
                hook_vars->speed = speed / (float)frames;
                START_CABLE(0.28f)
                BLEND_TO(m, 3, 10)
                Moby_PlaySound(0, 0, m);
                m->state = SWINGSHOT_SWING_HOOK_FLIES;
            }
            break;
        case SWINGSHOT_HOOK_FLIES:
            DRAW_CABLE;
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            FastVecSub(&way, &g_hero.grapple_target->pos, &vars->hook->pos);
            /* Faster on a rail, and twice as fast high up in the air. */
            speed = hook_vars->speed;
            if (g_hero.state.control_mode == HERO_MODE_GRIND) {
                speed = speed + g_hero.grind_speed;
            } else if (g_hero.state.prev_control_mode == HERO_MODE_JUMP ||
                       g_hero.state.prev_control_mode == HERO_MODE_FALL) {
                if (2.0f < g_hero.ground_distance)
                    speed = g_frame_time * (HOOK_SPEED * 2.0f);
            }
            qcopy(&from, &g_hero.motion.pos);
            from.f[2] += 0.5f;
            /* Something came in between: let go. */
            if (coll_line(&from, &g_hero.grapple_target->pos, COLL_NO_SHAPES, 0, 0)) {
                if (0.5f < g_hero.ground_distance) {
                    HeroEnterMoveState(HERO_STATE_FALL, 1);
                } else {
                    HeroEnterMoveState(HERO_STATE_IDLE, 0);
                    set_hero_animation(hero_idle_sequence(0), 0, (float)scale_ticks(14));
                }
                m->state = SWINGSHOT_LETS_GO;
            } else if (speed < fast_vec_dist(&vars->hook->pos, &g_hero.grapple_target->pos)) {
                vec_scale_to_length(&way, &way, speed);
                FastVecAdd(&vars->hook->pos, &vars->hook->pos, &way);
            } else {
                qcopy(&vars->hook->pos, &g_hero.grapple_target->pos);
                m->state = SWINGSHOT_HOOK_HITS;
            }
            break;
        case SWINGSHOT_HOOK_HITS:
            Moby_PlaySound(1, 0, m);
            DRAW_CABLE;
            qcopy(&vars->hook->pos, &g_hero.grapple_target->pos);
            m->state = SWINGSHOT_TIGHTENS;
            break;
        case SWINGSHOT_TIGHTENS:
            moby_point_position(m, 0, &way);
            qcopy(&way, &g_hero.motion.pos);
            way.f[2] += 0.5f;
            if (coll_line(&way, &g_hero.grapple_target->pos, COLL_NO_SHAPES, 0, 0)) {
                if (g_hero.air_frames.s)
                    HeroEnterMoveState(HERO_STATE_FALL, 1);
                else
                    HeroEnterMoveState(HERO_STATE_IDLE, 1);
                m->state = SWINGSHOT_LETS_GO;
                break;
            }
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            DRAW_CABLE;
            CABLE_STRAIGHTENS(-0.100000024f)
            if (vars->wave_size < CABLE_TIGHT) {
                g_hero.grind_hook_flying = 0;
                /* The cable is tight. Pull if the button is still held and the target is more than 3.5 away. */
                if (vars->hook && 3.5f < fast_vec_dist(&vars->hook->pos, &g_hero.motion.pos)) {
                    if (!(g_controller_state.held & g_hero.items[0].button_mask)) {
                        g_hero.swingshot_released = 1;
                        HeroEnterMoveState(HERO_STATE_IDLE, 0);
                        set_hero_animation(hero_idle_sequence(0), 0, (float)scale_ticks(14));
                        m->state = SWINGSHOT_LETS_GO;
                    } else {
                        Moby_PlaySound(2, 0, m);
                        if (g_hero.grapple_hangs)
                            HeroEnterMoveState(HERO_STATE_GRAPPLE_HANG, 1);
                        else
                            HeroEnterMoveState(HERO_STATE_GRAPPLE_PULL, 1);
                        m->state = SWINGSHOT_PULLS;
                    }
                } else {
                    HeroEnterMoveState(HERO_STATE_IDLE, 1);
                    m->state = SWINGSHOT_LETS_GO;
                }
            }
            break;
        case SWINGSHOT_PULLS:
            qcopy(&vars->hook->pos, &g_hero.grapple_target->pos);
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            vars->wave_size = vars->wave_size * (frame_scale * -0.100000024f + 1.0f);
            vars->wave_phase = vars->wave_phase + DEG(40);
            DRAW_CABLE;
            if ((unsigned int)(g_hero.state.current - HERO_STATE_GRAPPLE_PULL) >= 2)
                m->state = SWINGSHOT_LETS_GO;
            break;
        case SWINGSHOT_LETS_GO:
            DRAW_CABLE;
            hook_vars->speed = g_frame_time * HOOK_BACK_SPEED;
            m->state = SWINGSHOT_REELS_IN;
            break;
        case SWINGSHOT_REELS_IN:
            moby_point_position(m, 0, &from);
            FastVecSub(&way, &from, &vars->hook->pos);
            if (hook_vars->speed < fast_vec_dist(&vars->hook->pos, &from)) {
                vec_scale_to_length(&way, &way, hook_vars->speed);
                FastVecAdd(&vars->hook->pos, &vars->hook->pos, &way);
                DRAW_CABLE;
            } else {
                qcopy(&vars->hook->pos, &from);
                BLEND_TO(m, 1, 10)
                m->state = SWINGSHOT_READY;
            }
            break;
        case SWINGSHOT_8:
            break;
        case SWINGSHOT_SWING_HOOK_FLIES:
            DRAW_CABLE;
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            FastVecSub(&way, &g_hero.swing_target_moby->pos, &vars->hook->pos);
            if (hook_vars->speed < FastVecLength(&way)) {
                vec_scale_to_length(&way, &way, hook_vars->speed);
                FastVecAdd(&vars->hook->pos, &vars->hook->pos, &way);
            } else {
                qcopy(&vars->hook->pos, &g_hero.swing_target_moby->pos);
                m->state = SWINGSHOT_SWING_TIGHTENS;
                Moby_PlaySound(1, 0, m);
            }
            break;
        case SWINGSHOT_SWING_HOOK_HITS:
            DRAW_CABLE;
            m->state = SWINGSHOT_SWING_TIGHTENS;
            break;
        case SWINGSHOT_SWING_TIGHTENS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            DRAW_CABLE;
            CABLE_STRAIGHTENS(-0.6f)
            if (vars->wave_size < CABLE_TIGHT) {
                g_hero.swing_hooked = 1;
                m->state = SWINGSHOT_SWINGS;
            }
            break;
        case SWINGSHOT_SWINGS:
            if (g_hero.swing_target_moby)
                qcopy(&vars->hook->pos, &g_hero.swing_target_moby->pos);
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            vars->wave_size = vars->wave_size * (frame_scale * -0.6f + 1.0f);
            vars->wave_phase = vars->wave_phase + DEG(40);
            DRAW_CABLE;
            if (g_hero.state.current != HERO_STATE_GRAPPLE_SWING)
                m->state = SWINGSHOT_SWING_LETS_GO;
            break;
        case SWINGSHOT_SWING_LETS_GO:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            DRAW_CABLE;
            hook_vars->speed = g_frame_time * HOOK_BACK_SPEED;
            m->state = SWINGSHOT_SWING_REELS_IN;
            break;
        case SWINGSHOT_SWING_REELS_IN:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
            }
            moby_point_position(m, 0, &from);
            FastVecSub(&way, &from, &vars->hook->pos);
            if (hook_vars->speed < fast_vec_dist(&vars->hook->pos, &from)) {
                vec_scale_to_length(&way, &way, hook_vars->speed);
                FastVecAdd(&vars->hook->pos, &vars->hook->pos, &way);
                DRAW_CABLE;
            } else {
                qcopy(&vars->hook->pos, &from);
                BLEND_TO(m, 1, 10)
                m->state = SWINGSHOT_READY;
            }
            if (g_hero.state.current == HERO_STATE_GRAPPLE_SWING && hook_vars) {
                hook_vars->speed = fast_vec_dist(&g_hero.swing_target_moby->pos, &vars->hook->pos) / 10.0f;
                vars->wave_length = 1.0f;
                vars->wave_size = 0.0f;
                vars->wave_phase = 0.0f;
                BLEND_TO(m, 3, 10)
                m->state = SWINGSHOT_SWING_HOOK_FLIES;
            }
            break;
        case SWINGSHOT_STATE_15:
            break;
    }
}

/* Makes the hook of a Swingshot, where the glove is and turned like it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002bffa8.c, FUN_L00_002c6f88. */
Moby *spawn_swingshot_hook(Moby *owner, float speed) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_SWINGSHOT_HOOK);
    if (m) {
        SwingshotHookVars *vars = (SwingshotHookVars *)m->pvars;
        vars->speed = speed;
        vars->owner = owner;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        set_moby_color(m, 128, 128, 128);
        moby_point_position(owner, 0, &m->pos);
        *(Vec4 *)&m->rot_row0 = *(Vec4 *)&owner->rot_row0;
        *(Vec4 *)&m->rot_row1 = *(Vec4 *)&owner->rot_row1;
        *(Vec4 *)&m->rot_row2 = *(Vec4 *)&owner->rot_row2;
        BLEND_TO(m, 0, 10)
        moby_build_matrix(m);
        m->state = 0;
        m->flags |= MOBY_NO_BOUNDS;
    }
    return m;
}

extern unsigned char hero_hidden[] NOT_SDA; /* &g_hero.hide_hero */

/* Moby.state of the hook; the same as Moby.next_seq, but for the first */
enum SwingshotHookState {
    HOOK_STARTS = 0,
    HOOK_CLOSED = 1,
    HOOK_FOLDS_UP = 2,
    HOOK_OPENS = 3,
    HOOK_OPEN = 4,
    HOOK_GRIPS = 5,
    HOOK_STATE_6 = 6, /* does nothing; nothing sets it */
    HOOK_CLOSES = 7
};

/* The hook of the Swingshot: one frame. For a target that pulls the hero it opens, grips and closes with the state of
   the Swingshot; for one to swing from it stays closed. It goes when the Swingshot is gone. */
void swingshot_hook_update(Moby *m) {
    SwingshotHookVars *vars;
    Moby *owner;
    int owner_state;
    if (m == 0)
        return;
    vars = (SwingshotHookVars *)m->pvars;
    if (vars == 0)
        return;
    owner = vars->owner;
    if (owner == 0 || owner->oclass != MOBY_CLASS_SWINGSHOT || owner->state == MOBY_FREE ||
        owner->state == MOBY_DELETED || ((SwingshotVars *)owner->pvars)->hook != m) {
        DeleteMoby(m);
        return;
    }
    if ((owner->flags & MOBY_HIDDEN) || hero_hidden[10] != 0) { /* KEPT: g_hero.hide_item */
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    } else {
        m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
    switch (m->state) {
        case HOOK_STARTS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 1, 10)
                m->state = HOOK_CLOSED;
                m->anim_speed = 1.0f;
            }
            break;
        case HOOK_CLOSED:
            owner_state = vars->owner->state;
            if (owner_state == SWINGSHOT_HOOK_FLIES) {
                BLEND_TO(m, 3, 10)
                m->state = HOOK_OPENS;
                m->anim_speed = 1.0f;
            } else if (owner_state == SWINGSHOT_8) {
                BLEND_TO(m, 2, 10)
                m->state = HOOK_FOLDS_UP;
                m->anim_speed = 1.0f;
            }
            break;
        case HOOK_FOLDS_UP:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                DeleteMoby(m);
                return;
            }
            break;
        case HOOK_OPENS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(m, 4, 10)
                m->state = HOOK_OPEN;
            }
            break;
        case HOOK_OPEN:
            if ((unsigned)(vars->owner->state - SWINGSHOT_HOOK_HITS) < 3) { /* to SWINGSHOT_PULLS */
                BLEND_TO(m, 5, 10)
                m->state = HOOK_GRIPS;
            }
            break;
        case HOOK_GRIPS:
            if (m->anim_flags & MOBY_ANIM_LOOPED)
                *(int *)&m->anim_speed = 0;
            if ((unsigned)(vars->owner->state - SWINGSHOT_LETS_GO) < 2) { /* or SWINGSHOT_REELS_IN */
                m->anim_speed = 1.0f;
                BLEND_TO(m, 7, 10)
                m->state = HOOK_CLOSES;
            }
            break;
        case HOOK_STATE_6:
            break;
        case HOOK_CLOSES:
            if (!(m->anim_flags & MOBY_ANIM_LOOPED))
                break;
            /* fall through */
        default:
            BLEND_TO(m, 1, 10)
            m->state = HOOK_CLOSED;
            break;
    }
    refresh_moby_spatial_bounds_from_basis(m);
}

/* ---- Glove of Doom ---- */

#define DOOM_RANGE (AIMS ? 3.5f : 2.5f)

/* As aim_throw_arc, for the Glove of Doom and the Decoy Glove: the ranges are shorter.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002bffa8.c, FUN_L00_002c7320. */
void compute_glove_of_doom_launch_velocity(float *pos, float *target, float *velocity, float gravity, float unused,
                                           float range) {
    Vec4A goal;
    Vec4A ahead;
    float yaw;
    float speed;
    float frames;
    float max_rise;
    Hero *hero;
    if (range < fast_vec_dist(pos, target)) {
        FastVecSub(&goal, target, pos);
        vec_scale_to_length(&goal, &goal, range - 0.01f);
        FastVecAdd(&goal, &goal, pos);
    } else {
        qcopy(&goal, target);
    }
    yaw = fast_atan2(goal.x - pos[0], goal.y - pos[1]);
    hero = &g_hero;
    if (FastDiffRots(hero->motion.rot.f[2], yaw) > DEG(50) || vec_distance_xy(pos, &goal) < 1.5f) {
        yaw = hero->motion.rot.f[2];
        ahead.x = FastCos(yaw) * 1.5f;
        ahead.y = FastSin(hero->motion.rot.f[2]) * 1.5f;
        *(int *)&ahead.z = 0;
        FastVecAdd(&ahead, &ahead, pos);
        goal.x = ahead.x;
        goal.y = ahead.y;
    }
    speed = g_frame_time * 8.5f;
    velocity[0] = FastCos(yaw) * speed;
    velocity[1] = FastSin(yaw) * speed;
    /* Not longer in the air than a throw as far as the range takes. */
    *(int *)&velocity[2] = 0;
    velocity[2] = get_jump_rise_speed_v(pos, (float *)&goal, speed, -gravity, 0);
    if (pad_held & (PAD_L2 | PAD_L1)) {
        frames = 3.5f / speed;
    } else {
        frames = 2.5f / speed;
    }
    max_rise = gravity * frames * 0.5f;
    if (max_rise < velocity[2]) {
        velocity[2] = max_rise;
    }
}

/* Works out the velocity for the ball in the Glove of Doom and puts it in its DoomBallVars: straight ahead, or with L1
   or L2 to where the camera looks. */
void compute_glove_of_doom_throw_velocity(Moby *glove, GloveVars *vars, Vec4 *grip) {
    CableVec pos_vec;
    float camera[3][4] __attribute__((aligned(16)));
    float view[4][4] __attribute__((aligned(16)));
    CableVec ahead, target, aim, unused, end;
    Moby *ball;
    float *velocity;
    float rise, distance, yaw, height, pitch, length, root;
    int hit;
    float range;
    float *pos = pos_vec;

    *(VecQuad *)pos = *(VecQuad *)grip;
    copy_matrix3x4(camera, &gCameraLvl);
    matrix_from_basis_rows(view, camera);
    ball = vars->held;
    if (ball == 0)
        return;
    velocity = (float *)ball->pvars;
    /* Straight ahead, as far as the range. */
    *(VecQuad *)ahead = 0;
    ahead[0] = 1.0f;
    transform_vector_by_basis(ahead, ahead, g_hero.basis);
    {
        Hero *hero = &g_hero;
        GLOVE_HAND_POS(pos, *hero, 0.390819997f)
        fast_atan2(ahead[0], ahead[1]);
        range = DOOM_RANGE;
        FastVecScale(target, ahead, range);
        FastVecAdd(target, target, pos);
        if (AIMS && hero->item_use_locked == 0) {
            /* Along the camera, from 80 degrees down to 34 up. The range is shorter upwards. */
            *(VecQuad *)aim = 0;
            aim[2] = 1.0f;
            transform_vector(aim, aim, view);
            hit = 0;
            FastSubRots(hero->moby->rot.z, fast_atan2(aim[0], aim[1]));
            yaw = fast_atan2(aim[0], aim[1]);
            pitch = fast_atan2(vector_length_xy(aim), aim[2]);
            if (DEG(34) < pitch)
                pitch = DEG(34);
            if (pitch < -DEG(80))
                pitch = -DEG(80);
            BuildSphericalOffset(aim, DOOM_RANGE, yaw, pitch);
            qcopy(unused, &gCameraLvl.pos);
            length = vector_length_xy(aim);
            {
                float z = aim[2];
                if (length != 0.0f) {
                    rise = z / length;
                } else {
                    rise = z / 0.01f;
                }
            }
            root = square_root(g_frame_time_sq * DOOM_BALL_GRAVITY * DOOM_RANGE * 0.5f);
            distance = (root + root) * root * (1.0f - rise) / (g_frame_time_sq * DOOM_BALL_GRAVITY);
            height = rise * distance;
            if (0.0f < distance) {
                aim[0] = FastCos(yaw) * distance;
                aim[1] = FastSin(yaw) * distance;
                aim[2] = height;
                FastVecAdd(end, &level_camera_pos, aim);
                /* To what the camera looks at; if that is nothing in the range, five times as far. */
                if (coll_line(&level_camera_pos, end, COLL_NO_SHAPES, (int)glove, 0) && HIT_MOBY != g_hero.moby) {
                    qcopy(target, &coll_hit_result.point);
                    hit = 1;
                    yaw = fast_atan2(target[0] - pos[0], target[1] - pos[1]);
                }
                if (hit == 0) {
                    rise = 5.0f;
                    target[0] = FastCos(yaw) * distance * rise;
                    target[1] = FastSin(yaw) * distance * rise;
                    target[2] = height * rise;
                    FastVecAdd(target, target, &level_camera_pos);
                }
            }
        } else {
            g_hero.throw_target = 0;
        }
    }
    compute_glove_of_doom_launch_velocity(pos, target, velocity, g_frame_time_sq * DOOM_BALL_GRAVITY, 0.00001f,
                                          DOOM_RANGE);
}

extern Moby *spawn_glove_of_doom_held_moby_r(Moby *, Vec4 *, Vec4 *) __asm__("func_L00_002C9578");

/* Glove of Doom: one frame. Holds a ball, aims it and throws it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/entities/002bffa8.c, FUN_L00_002c7a58. */
void glove_of_doom_update(Moby *m) {
    Vec4 joint;
    Vec4 offset;
    Vec4 to_palm;
    Vec4 bone[4];
    Vec4 velocity;
    GloveVars *vars = (GloveVars *)m->pvars;

    offset.q = 0;
    offset.f[0] = 0.01f;
    offset.f[1] = -0.14f;
    offset.f[2] = -0.05f;
    /* Where the ball is in the hand. */
    moby_point_position(m, 0, &joint);
    get_moby_joint_matrix_in_level(m, 0, bone);
    transform_vector(&to_palm, &offset, bone);
    FastVecAdd(&vars->grip, &joint, &to_palm);
    if (vars->held != 0) {
        vars->held->collision_disable = 1;
    }
    if (IS_GONE(vars->held)) {
        vars->held = 0;
    }
    if (g_hero.state.current == HERO_STATE_LOOK) {
        HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
    }
    if (fast_dec_timer(&vars->use_timer) && !g_hero.item_use_locked) {
        if (GLOVE_LETS_GO) {
            play_hero_sound(26, 0);
            use_ammo(-1, 1);
            m->state = GLOVE_THROWS;
        }
    }
    velocity = vars->grip;
    compute_glove_of_doom_throw_velocity(m, vars, &velocity);
    switch (m->state) {
        case GLOVE_STARTS:
            vars->held = 0;
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = GLOVE_READY;
            } else {
                m->state = GLOVE_COMES_OUT;
            }
            /* fall through */
        case GLOVE_COMES_OUT:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = GLOVE_READY;
            }
            break;
        case GLOVE_READY:
            break;
        case GLOVE_THROWS:
            if (vars->held != 0) {
                COUNT_USE(((UsageTable *)VIA_BASE(item_usage))->item[ITEM_GLOVE_OF_DOOM])
                throw_doom_ball(&vars->grip, vars->held, (Vec4 *)vars->held->pvars);
                vars->held = 0;
            } else {
                Moby_PlaySound(0, 0, m);
            }
            m->state = GLOVE_THROWN;
            vars->use_timer = scale_ticks(20);
            break;
        case GLOVE_THROWN:
            if (g_hero.state.current != HERO_STATE_GLOVE_THROW && !g_hero.item_anim_active) {
                m->state = GLOVE_READY;
            }
            break;
        case GLOVE_GOES:
            m->state = GLOVE_GONE;
            break;
        case GLOVE_GONE:
            return;
    }
    if (vars->held != 0) {
        qcopy(&vars->held->pos, &vars->grip);
    } else if (get_ammo(-1)) {
        qzero(&velocity);
        vars->held = spawn_glove_of_doom_held_moby_r(m, &vars->grip, &velocity);
    }
}

extern void spawn_flash_particle_v(void *, unsigned char, unsigned char, int, float, float,
                                   int) __asm__("func_L00_0026AA10");

/* When the ball of the Glove of Doom comes down in water, lava or the like: twenty sparks, and it fades. */
void spawn_moby_collision_particles(Moby *m) {
    Vec4A pos;
    int life, i;
    Vec4f *moby_pos;
    switch (CollType()) {
        case GROUND_WATER:
        case GROUND_BURNING:
        case GROUND_QUICKSAND:
        case GROUND_SLIPPERY:
        case GROUND_DEADLY:
        case GROUND_SLIPPERY_NO_LEDGE:
        case GROUND_ICE_WATER:
            moby_pos = &m->pos;
            life = 40;
            i = 19;
            do {
                int red, green, blue;
                float size;
                qcopy(&pos, moby_pos);
                pos.x += random_float_between(-0.3f, 0.3f);
                pos.y += random_float_between(-0.3f, 0.3f);
                pos.z += random_float_between(-0.3f, 0.3f);
                red = (rand() + 48) & 63;
                green = (rand() + 32) & 63;
                blue = rand() & 47;
                size = random_float_between(100000.0f, 800000.0f);
                spawn_flash_particle_v(&pos, red, green, blue, size, 0.0f, scale_ticks(rand() % life + 10));
            } while (--i >= 0);
            m->state = DOOM_BALL_FADES;
            break;
    }
}

extern int glove_of_doom_ring_index SDATA(glove_of_doom_ring_index);

#define MAX_DOOM_BALLS 20

/* Puts a new ball in the hand of the Glove of Doom. The one from twenty balls ago fades, if it is still there. */
Moby *spawn_glove_of_doom_held_moby(Moby *owner, Vec4 *pos, Vec4 *velocity) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_BOMB_230);
    DoomBallVars *vars;
    Hero *hero;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    Moby *old;
#endif

    if (m != 0) {
        vars = (DoomBallVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = DOOM_BALL_STARTS;
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->owner = owner;
        vars->spark_timer = 0;
        vars->timer = 0;
        m->scale = m->pclass->scale * 0.01f;
        hero = &g_hero;
        if (hero->hide_hero != 0 || hero->hide_item != 0) {
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1) /* US and PAL v1 have no limit */
        old = (Moby *)glove_of_doom_ring[glove_of_doom_ring_index];
        if (old != 0) {
            if (old->oclass == MOBY_CLASS_BOMB_230 && old->state != MOBY_FREE && old->state != MOBY_DELETED) {
                old->state = DOOM_BALL_FADES;
            }
        }
        glove_of_doom_ring[(glove_of_doom_ring_index)++] = (int)m;
        glove_of_doom_ring_index = glove_of_doom_ring_index % MAX_DOOM_BALLS;
#endif
    }
    return m;
}
