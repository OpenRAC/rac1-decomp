/* The Snagglebeast, the boss of Umbris (level 7), and what stands around its arena: the homing mine, the diving mine,
   the pillars and the machine-gun turret. Its bridges, balls, shock waves and sweep beam are in taxi_platform.c, its
   shield is in snagglebeast_sphere_draw.c. Starts at 0x00313D28 (was vendor_00313D28.c).

   In this file, in order:
     Snagglebeast: drawing: draw_snagglebeast_sphere_effect
     Snagglebeast: health and movement: collect_snagglebeast_navigation_ids
     Snagglebeast: update: snagglebeast_update
     Snagglebeast: the suction beam: draw_snagglebeast_suction_beam
     Homing mine: HomingMineUpdate
     Diving mine: mark_mine_for_removal
     Pillar: BreakablePropUpdate
     Machine-gun turret: machinegun_turret_update_l07 */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/gadgebot_containers_and_frog.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "asm_functions/level_06.h"
#include "data/level_07.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "overlays/shared/candidate_adjacency_masks.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "enums/game_mode.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "game/render/vuchain.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"
#include "asm_functions/level_07.h"
#include "overlays/shared/projectile_expiry_particles.h"
#include "overlays/l07_umbris/white_particles.h"
#include "overlays/l07_umbris/snagglebeast_sphere_draw.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "pvars/ammo_pickup.h"
#include "pvars/camera_trigger.h"
#include "pvars/snagglebeast.h"
#include "pvars/umbris.h"
#include "overlays/l07_umbris/taxi_platform.h"
#include "structs/collision.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/item_def.h"
#include "structs/particle.h"
#include "structs/path.h"
#include "structs/target_lock.h"
#include "structs/world_quad.h"
#include "enums/ground_type.h"
#include "structs/particle_data.h"
#include "structs/suction_spark.h"

/* The Snagglebeast has twins of two functions of the Suck Cannon. They work on its own beam (suction_beam_alpha), and
   the project gives them the symbols of the first ones. */
#define reset_snagglebeast_suction_beam suck_reset
#define fade_snagglebeast_suction_beam suck_beam_queue_draw /* and has it drawn while it can be seen */
extern int weapon_ammo_counts[];

/* ---- Snagglebeast: drawing ---- */

/* Draws the shield. It closes from the bottom up, and is whole at 0.8 of its size. */
void draw_snagglebeast_sphere_effect(Moby *moby) {
    struct SnagglebeastVars *data = (struct SnagglebeastVars *)moby->pvars;
    float ang;
    if (data->shield_size < 0.8f) {
        ang = data->shield_size * 3.0434179f / 0.8f + 0.09817477f;
        if (ang > DEG(180))
            ang = DEG(180);
    } else {
        ang = DEG(180);
    }
    draw_snagglebeast_shield(moby, 0, 1.0f, 5.8f, ang, 1.0f, data->shield_size);
}

extern s32 umbris_frame_count MACRO_ADDR;

extern int truncate_float_to_s32(float);

/* Draws one layer of the spinning cone of the pillar attack; in its last step the cone fades.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/00312948.c, FUN_L07_00312e70.
   The NTSC decomp's C for the same instructions was carried over by the same tool. */
void draw_snagglebeast_pillar_attack_layer(void *mobyp, float radius, int phase, float speed, int color) {
    Moby *moby = (Moby *)mobyp;
    struct SnagglebeastVars *vars = (struct SnagglebeastVars *)moby->pvars;
    CornerQuad quad;
    CornerQuad inner;
    float offset[4];
    float spin;
    float step;
    float angle;
    float wrapped;
    u64 texture;

    spin = IntToFloat(umbris_frame_count + phase) * speed;
    if (vars->phase == PILLAR_ATTACK_FADES) {
        float alpha = IntToFloat(color >> 24);
        float fade = IntToFloat(vars->phase_timer);
        fade = fade / scale_ticks(20);
        alpha = alpha * fade;
        if (alpha < 0.0f)
            alpha = 0.0f;
        color &= 0xFFFFFF;
        color |= truncate_float_to_s32(alpha) << 24;
    } else if (vars->phase > PILLAR_ATTACK_FADES) {
        return;
    }
    step = DEG(30);
    texture = GetEffectTex(61);
    {
        float zero = 0.0f;
        float one = 1.0f;
        float half = 0.5f;

        quad.color[3] = color;
        quad.color[2] = color;
        quad.color[1] = color;
        quad.color[0] = color;
        quad.tex0 = texture;
        quad.tex1 = GS_TEX1_SMOOTH;
        quad.clamp = 4;
        quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
        quad.uv[0][0] = zero;
        quad.uv[2][0] = zero;
        quad.uv[1][0] = one;
        quad.uv[3][0] = one;
        quad.uv[0][1] = zero;
        quad.uv[1][1] = zero;
        quad.uv[2][1] = half;
        quad.uv[3][1] = half;
    }
    qcopy(&quad.corner[1], &vars->attack_start);
    qcopy(&quad.corner[3], &vars->attack_point);
    inner = quad;
    qcopy(&inner.corner[0], &vars->attack_end);
    qcopy(&inner.corner[1], &vars->attack_end);
    for (angle = -DEG(180); angle < step + DEG(180); angle += step) {
        qcopy(&quad.corner[0], &quad.corner[1]);
        qcopy(&quad.corner[2], &quad.corner[3]);
        wrapped = normalize_angle(angle + spin * 0.02f);
        offset[1] = radius * FastCos(wrapped);
        offset[2] = radius * FastSin(wrapped);
        offset[0] = 0.0f;
        transform_vector_by_basis(offset, offset, &moby->rot_row0);
        FastVecAdd(&quad.corner[3], &vars->attack_point, offset);
        if (angle != -DEG(180)) {
            draw_world_quad(&quad, 0, 1);
            qcopy(&inner.corner[2], &quad.corner[2]);
            qcopy(&inner.corner[3], &quad.corner[3]);
            draw_world_quad(&inner, 0, 0);
        }
    }
}

extern void draw_snagglebeast_pillar_attack_layer(void *, float, int, float, int);

/* The hit that breaks a pillar: BreakablePropUpdate knows it by this damage. */
#define PILLAR_DAMAGE 1.000123f
#define HIT_BREAKS_PILLAR (HIT_FROM_MOBY | HIT_BREAKS_METAL)

/* Draws the cone of the pillar attack and sends the hit that breaks a pillar. That hit does not hurt the hero, who only
   takes hits with flag 1; the explosion of the pillar does. */
void draw_and_probe_snagglebeast_pillar_attack(Moby *moby) {
    float displacement[4];
    HitInfo hit;
    float direction[4];
    struct SnagglebeastVars *data = (struct SnagglebeastVars *)moby->pvars;
    void *origin;
    void *position;
    qzero(displacement);
    origin = (char *)&data->attack_start;
    position = (char *)&data->attack_end;
    vec_scale_to_length(displacement, &data->attack_dir, data->attack_reach * 0.8f);
    FastVecAdd(&data->attack_point, displacement, origin);
    vec_scale_to_length(displacement, displacement, data->attack_reach);
    FastVecAdd(position, displacement, origin);
    draw_snagglebeast_pillar_attack_layer(moby, 1.0f, 0, 1.0f, 0x20000080);
    draw_snagglebeast_pillar_attack_layer(moby, 0.7f, 10, 2.0f, 0x28008080);
    draw_snagglebeast_pillar_attack_layer(moby, 0.4f, 20, 3.0f, 0x30B0FFFF);
    FastVecSub(direction, position, origin);
    vec_scale_to_length(direction, direction, 1.0f);
    make_hit_descriptor(&hit, moby, HIT_BREAKS_PILLAR, PILLAR_DAMAGE, direction);
    if (!coll_line(origin, position, 0, moby, &hit)) {
        coll_sphere_mobys(position, 0.5f, 0, moby, &hit);
    }
}

/* ---- Snagglebeast: health and movement ---- */

/* Collects the paths that it cannot cross: the walls, and the pits whose bridge is gone. Returns how many. */
void *collect_snagglebeast_navigation_ids(void *unused, void *vars_, void *out_) {
    SnagglebeastVars *vars = vars_;
    int *out = out_;
    int n = 0;
    int a = vars->wall_paths[0];
    int b, c, d, e, f;
    if (a != -1)
        out[n++] = a;
    b = vars->wall_paths[1];
    if (b != -1)
        out[n++] = b;
    c = vars->wall_paths[2];
    if (c != -1)
        out[n++] = c;
    if (((vars->standing_bridges ^ 1) & 1)) {
        d = vars->pit_paths[0];
        if (d != -1)
            out[n++] = d;
    }
    if (!(vars->standing_bridges & 2)) {
        e = vars->pit_paths[1];
        if (e != -1)
            out[n++] = e;
    }
    if (!(vars->standing_bridges & 4)) {
        f = vars->pit_paths[2];
        if (f != -1)
            out[n++] = f;
    }
    return (void *)n;
}

/* Mobys that have no name in the enum. The names here say what they look like in the code. */
#define FIRST_PILLAR_CLASS MOBY_CLASS_UMBRIS_ROCK_PILLAR_1113 /* four classes, one for each pillar */
#define LAST_PILLAR_CLASS MOBY_CLASS_UMBRIS_ROCK_PILLAR_1116

/* The sounds of its moby class */
enum SnagglebeastSound {
    SOUND_BALL = 0,
    SOUND_SUCTION = 9,
    SOUND_SUCTION_ENDS = 10,
    SOUND_AMMO_FALLS = 11,
    SOUND_SHIELD = 15
};

extern LevelCuboid *umbris_cuboids MACRO_ADDR;
extern int hero_current_state;
extern char voice_pool[];

/* Takes hits: lights up the shield, or lowers the health and starts the next stage when a part of the meter is gone. */
void process_snagglebeast_damage(void *moby_, void *vars, void *info_) {
    Moby *moby = moby_;
    SnagglebeastVars *data = vars;
    MobyTargetInfo *info = info_;
    int result;
    float mark;
    HitMessage *hit;
    float old_health, part, suction_mark, suction_mark2;
    unsigned char brightness;

    if (moby->state != SNAGGLEBEAST_DIES) {
        hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, 4);
        if (hit != 0) {
            if (0.0f < hit->damage) {
                switch ((u16)hit->source_class) {
                    case MOBY_CLASS_BLASTER_SHOT:
                        hit->damage = 0.2f;
                        break;
                    case MOBY_CLASS_DOOM_BOT:
                    case MOBY_CLASS_BOMB_121:
                        hit->damage = 1.0f;
                        break;
                }
            }
            if (hit->source == 0 || ((Moby *)hit->source)->oclass == GLOW_BALL_CLASS ||
                ((Moby *)hit->source)->oclass == SHOCK_WAVE_CLASS) {
                result = HIT_RESULT_NONE;
            }
        }
        if (!(0.0f < data->shield_size) && data->shield_mode == SHIELD_STAYS) {
            if (result >= HIT_RESULT_HIT) {
                old_health = info->health;
                if (old_health <= hit->damage) {
                    info->health = 0.0f;
                    moby->flags &= ~MOBY_IS_TARGET;
                    SetDeathBits(moby, 0, -1);
                    data->color_fade.color[0] = 120;
                    StartColorFade(moby, &data->color_fade);
                    if (moby->next_seq != BEAST_ANIM_HURT) {
                        MobyBlendAnimation(moby, BEAST_ANIM_HURT, 0, random_int_between(10, 13));
                    }
                    /* the state of a hero that the suction beam holds: lets go of them, here and below */
                    if (hero_current_state == HERO_STATE_BEAM_HELD) {
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                    }
                    if (data->checkpoint_cuboid != -1) {
                        set_moby_map_point_state(moby, 1);
                        SetDeathBits(moby, 0, -1);
                        mission_set_done(moby->mission);
                        set_checkpoint(&umbris_cuboids[data->checkpoint_cuboid].pos,
                                       &umbris_cuboids[data->checkpoint_cuboid].rot);
                    }
                    moby->state = SNAGGLEBEAST_DIES;
                } else {
                    part = (float)info->max_health / SNAGGLEBEAST_METER_PARTS;
                    /* 35 and 25 of its 120 health: both in the third open stage, the only one with the suction beam */
                    suction_mark = part * 1.75f;
                    suction_mark2 = part * 1.25f;
                    data->recoil_pitch = (2.0f < hit->damage + hit->damage) ? -2.0f : -(hit->damage + hit->damage);
                    /* mark: where the part of the meter that it is in ends. It is the number of whole parts below the
                       health, and 5 of 6 at full health, where the division gives 6. */
                    split_float_fraction(&mark, old_health / part);
                    if ((float)data->info.max_health - 1.0f < old_health)
                        mark = 5.0f;
                    mark = mark * part;
                    info->health = info->health - hit->damage;
                    data->color_fade.color[0] = 250;
                    data->info.hurt_timer = scale_ticks(0);
                    StartColorFade(moby, &data->color_fade);
                    if (moby->state < SNAGGLEBEAST_DIES && info->health < mark) {
                        if (hero_current_state == HERO_STATE_BEAM_HELD) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        if (moby->next_seq != BEAST_ANIM_HURT) {
                            int frame = random_int_between(0, 2);
                            MobyBlendAnimation(moby, BEAST_ANIM_HURT, frame, random_int_between(20, 22));
                        }
                        data->shield_size = 0.0f;
                        data->shield_mode = SHIELD_GROWS;
                        if (data->voice != -1) {
                            VoicePoolRow *row = VOICE_ROW(data->voice);
                            if (row->owner == moby && row->state != VOICE_FREE) {
                                Sound_StopSlot(data->voice);
                            }
                        }
                        data->voice = -1;
                        data->voice = Moby_PlaySound(SOUND_SHIELD, VOICE_LOOPS, moby);
                        moby->state = SNAGGLEBEAST_IS_HURT;
                        moby->command++;
                    }
                    if ((suction_mark < old_health && info->health <= suction_mark) ||
                        (suction_mark2 < old_health && info->health <= suction_mark2)) {
                        data->wants_suction = 1;
                    }
                }
            }
        } else if (result >= HIT_RESULT_HIT) {
            data->shield_brightness = 255;
        }
        brightness = data->shield_brightness;
        if (brightness >= 21) {
            data->shield_brightness = brightness - 20;
        } else {
            data->shield_brightness = 0;
        }
        moby->hit_slot = MOBY_NO_HIT;
    }
    StepColorFade(moby, &data->color_fade);
    data->recoil_pitch = data->recoil_pitch + 0.3f;
    if (0.0f < data->recoil_pitch)
        data->recoil_pitch = 0.0f;
}

/* Adds a random offset in [-value, value] to the x and y of out. */
void add_random_xy_offset(float *out, float value) {
    float neg = -value;
    out[0] += random_float_between(neg, value);
    out[1] += random_float_between(neg, value);
}
extern void *collect_snagglebeast_navigation_ids(void *, void *, void *);
/* KEPT: other argument types. */
extern int follow_path_v(void *, void *, int, float, void *, void *, void *) __asm__("func_L01_00277FD8");

#define PIT_SURFACE_Z 34.6f /* where the ripples appear in a pit */

#define UMBRIS_PATH(n) ((LevelPath *)umbris_paths[n])

/* Finds the next point on the way to a place, round the walls and the open pits. If there is no way, it tries one to
   the waypoint near the chase path's point nearest to the place, and then takes the waypoint nearest to itself. */
void select_snagglebeast_chase_waypoint(Moby *m, SnagglebeastVars *vars, void *goal, void *out) {
    float walls[8];
    void *wall_count = collect_snagglebeast_navigation_ids(m, vars, walls);
    if (follow_path_v(walls, wall_count, vars->waypoint_path, 0.0f, &m->pos, goal, out))
        return;
    {
        int i = select_point_index_by_distance(goal, umbris_paths[vars->chase_path], 0.0f);
        int j = select_point_index_by_distance(&UMBRIS_PATH(vars->chase_path)->points[i],
                                               umbris_paths[vars->waypoint_path], 0.0f);
        if (follow_path_v(walls, wall_count, vars->waypoint_path, 0.0f, &m->pos,
                          &UMBRIS_PATH(vars->waypoint_path)->points[j], out))
            return;
        i = select_point_index_by_distance(&m->pos, umbris_paths[vars->waypoint_path], 0.0f);
        qcopy(out, &UMBRIS_PATH(vars->waypoint_path)->points[i]);
    }
}
extern Hero g_hero NOT_SDA;
/* Where the suction attack holds the hero, and a yaw that turns them there. Only this attack uses the two; Hero has no
   names for them. */
#define HERO_HELD_POS STRUCT_OFFSET(&g_hero, 0x1D30, Vec4)
#define HERO_HELD_YAW(hero) STRUCT_OFFSET(hero, 0x1D48, f32)
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern int umbris_frame_count MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern CollisionHit umbris_coll_hit;

/* Walks towards a place and turns to the hero when it is there. A bridge plate below it tips a little; the middle plate
   also pulls it to its centre and makes the whole bridge fall. */
int update_snagglebeast_chase_movement(Moby *m, SnagglebeastVars *vars, void *goal, float *next, float near) {
    float v[4];
    char *mp = (char *)&m->pos;
    float d = vec_distance_xy(mp, goal);
    int r = WALK_ARRIVED;
    LevelPath *path = UMBRIS_PATH(vars->chase_path);
    if (near < d) {
        r = walk_moby_to_place(m, &vars->walk, next, &vars->move);
        if (r & WALK_BLOCKED) {
            int i = select_point_index_by_distance(mp, path, 0.0f);
            FastVecSub(v, &path->points[i], mp);
            clamp_vec_length(v, v, vars->walk.max_speed);
            FastVecAdd(mp, mp, v);
        }
    } else {
        Hero *g = &g_hero;
        float h;
        float dx = g->motion.pos.f[0] - m->pos.x;
        float dy = g->motion.pos.f[1] - m->pos.y;
        h = fast_atan2(dx, dy);
        MobySpringTurn(m, h, &vars->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                       g_frame_time * DEG(120));
    }
    if ((umbris_frame_count & 3) == 3) {
        char *mp2 = (char *)&m->pos;
        if (probe_vertical_ground_collision(mp2, (int)m, 0, 0.1f, 1.0f)) {
            CollisionHit *t = &umbris_coll_hit;
            Moby *q = (Moby *)t->moby;
            if (q != 0 && t->surface > 0 && q->oclass == BRIDGE_PLATE_CLASS && q->command == PLATE_NO_COMMAND) {
                if (((BridgePlateVars *)q->pvars)->is_middle != 0) {
                    FastVecSub(v, &q->pos, mp2);
                    v[2] = 0;
                    FastVecScale(v, v, 0.5f);
                    FastVecAdd(mp2, mp2, v);
                }
                /* The middle plate then lets its whole bridge fall, and sets the boss to SNAGGLEBEAST_STARTS_FALL
                   (bridge_plate_update). */
                ((Moby *)t->moby)->command = PLATE_IS_LOADED;
            }
        }
    }
    return r;
}
/* Runs faster the further it has to go: 0.06 per frame up to `near`, 0.1 from 50 beyond it. Its animation goes with it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/00312948.c, FUN_L07_00313d30. */
float update_snagglebeast_chase_speed(Moby *m, SnagglebeastVars *vars, float distance, float near, float anim_speed) {
    float speed = frame_scale * 0.06f;
    if (near < distance) {
        speed = distance - near;
        if (50.0f < speed)
            speed = 50.0f;
        if (speed < 0.0f)
            speed = 0.0f;
        speed = speed / 50.0f;
        speed = speed * speed;
        speed = speed * (frame_scale * 0.1f - frame_scale * 0.06f);
        speed = speed + frame_scale * 0.06f;
    }
    vars->chase_speed = speed;
    vars->walk.max_speed = speed;
    m->anim_speed = vars->walk.speed / (frame_scale * 0.06f) * anim_speed;
    return speed;
}

/* Starts a turn on the spot, and returns 1, when a place is too far round to walk to. */
int start_snagglebeast_turn_toward_target(Moby *m, SnagglebeastVars *vars, float *goal, int seq, int fixed) {
    float h = fast_atan2(goal[0] - m->pos.x, goal[1] - m->pos.y);
    if (vars->walk.walk_angle < FastDiffRots(m->rot.z, h)) {
        vars->turn_vel = 0.0f;
        m->anim_speed = 1.0f;
        vars->state_after_turn = m->state;
        vars->seq_after_turn = seq;
        vars->turn_target_fixed = fixed;
        qcopy(&vars->turn_target, goal);
        /* BUG: tests the yaw of the place itself, not how it differs from its own yaw, so it can begin with the wrong
           animation. SNAGGLEBEAST_TURNS then changes it. */
        if (fast_atan2(goal[0] - m->pos.x, goal[1] - m->pos.y) < 0.0f) {
            if (m->next_seq != BEAST_ANIM_TURNS_RIGHT) {
                int frame = random_int_between(0, 1);
                MobyBlendAnimation(m, BEAST_ANIM_TURNS_RIGHT, frame, random_int_between(15, 20));
            }
        } else {
            if (m->next_seq != BEAST_ANIM_TURNS_LEFT) {
                int frame = random_int_between(0, 1);
                MobyBlendAnimation(m, BEAST_ANIM_TURNS_LEFT, frame, random_int_between(15, 20));
            }
        }
        m->state = SNAGGLEBEAST_TURNS;
        return 1;
    }
    return 0;
}

extern float g_frame_scale_sq MACRO_ADDR;

/* Turns the head to a place, up to 80 degrees, and tips it back after a hit. */
void update_snagglebeast_target_joint_animation(Moby *moby, SnagglebeastVars *vars, float *goal) {
    float a;
    float k;
    if (moby->state < SNAGGLEBEAST_DIES) {
        a = fast_atan2(goal[0] - moby->pos.x, goal[1] - moby->pos.y);
        vars->head.yaw = FastSubRots(a, moby->rot.z);
    } else {
        vars->head.yaw = 0.0f;
    }
    if (vars->head.yaw > DEG(80)) {
        vars->head.yaw = DEG(80);
    } else if (vars->head.yaw < -DEG(80)) {
        vars->head.yaw = -DEG(80);
    }
    k = g_frame_scale_sq;
    vars->head.pitch = vars->recoil_pitch;
    update_joint_turn(moby, &vars->head, 11, k * 0.030f, k * 0.3f);
}
extern int umbris_game_mode MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState umbris_cutscene_state;
extern Manip l07_snagglebeast_big_head_manipulator;

/* Big head cheat: in a cutscene, makes the head of the actor that plays the boss bigger. */
void apply_snagglebeast_big_head_cheat(Moby *boss) {
    if (umbris_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        int i;
        for (i = 0; i < umbris_cutscene_state.moby_count; i++) {
            Moby *m = umbris_cutscene_state.mobys[i];
            if (m->oclass == boss->oclass) {
                if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
                    Manip *p = &l07_snagglebeast_big_head_manipulator;
                    if (p->attached == 0) {
                        AttachManipulator(m, 11, p);
                        p->scale.f[0] = 2.75f;
                        p->scale.f[1] = 2.75f;
                        p->scale.f[2] = 2.75f;
                    }
                }
            }
        }
    }
}

extern void stop_snagglebeast_suction_beam(int);

extern int truncate_float_to_s32(float);

extern void AddDrawCallback(void (*)(), void *);

extern float update_snagglebeast_suction_beam(void *, void *);

extern void draw_and_probe_snagglebeast_pillar_attack();

extern char umbris_camera_pos[];
extern Moby *umbris_mobys MACRO_ADDR;
/* KEPT: umbris_mobys[n] adds the two the other way round in some places. */
#define LEVEL_MOBY(n) ((Moby *)((char *)umbris_mobys + ((n) << 8)))
extern ItemDef umbris_item_defs[];
extern int snagglebeast_ammo_items[][4]; /* a row for each weapon that can lose ammo, its item first; -1 ends */

extern int snagglebeast_start_cleared_word SDATA(snagglebeast_start_cleared_word);

/* Pvars of a cutscene trigger (CutsceneTriggerVars), only what is read here */
typedef struct FallSceneVars {
    u8 pad_00[40];
    s32 hero_point; /* 0x28 the cuboid that the hero is put at, -1 none */
} FallSceneVars;

/* ---- Snagglebeast: update ---- */

/* The Snagglebeast. Moby.command is the stage of the fight, Moby.state what it does now. In each frame: takes the
   hits, finds the target and how far it is, works out which attacks the timers and distances allow, takes away what
   the stage does not allow, sets the health meter, and lets the shield grow or shrink. Then comes the state, and
   last the shadow and the light. */
void snagglebeast_update(Moby *m) {
    Vec4 old_pos;
    TargetLock target;
    Vec4 va;
    Vec4 vb;
    Vec4 vc;
    Vec4 ve;
    Vec4 vf;
    Vec4 vg;
    Vec4 vh;
    struct SnagglebeastVars *d = (struct SnagglebeastVars *)m->pvars;
    int wants_chase;
    int may_stomp;
    int may_sweep;
    int may_suck;
    int may_throw;
    int goes_to_exit;
    int hero_on_pillar;
    float dist;
    float target_yaw;
    float hero_dist;
    float hero_yaw;
    int i;
    float *health;

    apply_big_head_cheat(m, 11, &d->scale_manip, 2.5f);
    apply_snagglebeast_big_head_cheat(m);
    if (umbris_game_mode == GAME_MODE_CUTSCENE)
        return;
    if (d->arena_cuboid != -1 && !is_point_in_cuboid(&g_hero.motion.pos, d->arena_cuboid))
        return;
    if (m->visible != 0) {
        if (fast_vec_dist(&m->pos, umbris_camera_pos) < 35.0f) {
            set_ground_height_band(m);
            m->shadow_range = 28;
        }
    }
    qcopy(&old_pos, &m->pos);
    health = &d->info.health;
    process_snagglebeast_damage(m, d, health);
    wants_chase = 0;
    FindNearestTargetMoby(m, 30.0f, &target);
    dist = vec_distance_xy(&target, &m->pos);
    target_yaw = fast_atan2(target.pos.f[0] - m->pos.x, target.pos.f[1] - m->pos.y);
    hero_dist = vec_distance_xy(&m->pos, &g_hero.motion.pos);
    {
        Hero *g = &g_hero;
        hero_yaw = fast_atan2(g->motion.pos.f[0] - m->pos.x, g->motion.pos.f[1] - m->pos.y);
    }
    if (fast_dec_byte_timer(&d->blocked_wait)) { /* returns what FastDecTimer does, for a u8 */
        if ((vec_distance_xy(&m->pos, &g_hero.motion.pos) > 8.0f && m->state != SNAGGLEBEAST_CHASES) ||
            (vec_distance_xy(&m->pos, &g_hero.motion.pos) > 6.0f &&
             (m->state == SNAGGLEBEAST_CHASES || m->command % 3U == STAGE_SHIELDED))) {
            wants_chase = 1;
        }
    }
    may_sweep = 0;
    may_stomp = FastDecTimer(&d->stomp_cooldown) != 0;
    if (FastDecTimer(&d->sweep_cooldown) && dist > 9.0f)
        may_sweep = 1;
    may_suck = 0;
    if (d->wants_suction != 0) {
        Hero *g = &g_hero;
        if (target.moby == g->moby && dist < 30.0f && absolute_float(FastSubRots(target_yaw, m->rot.z)) < DEG(80)) {
            may_suck = 1;
        }
    }
    may_throw = 0;
    if (FastDecTimer(&d->throw_cooldown)) {
        if (((m->state == SNAGGLEBEAST_CHASES || m->command % 3U == STAGE_SHIELDED) && dist < 14.0f) ||
            (m->state != SNAGGLEBEAST_CHASES && dist < 10.0f))
            may_throw = 1;
    }
    {
        Hero *g = &g_hero;
        goes_to_exit = 0;
        hero_on_pillar = 0;
        if (m->pos.z + 1.0f < g->ground_z.f) {
            if (g->ground_moby != 0 && g->ground_moby->oclass >= FIRST_PILLAR_CLASS &&
                g->ground_moby->oclass < LAST_PILLAR_CLASS + 1) {
                hero_on_pillar = 1;
            }
        }
    }
    /* What each stage allows, out of what the distances and timers would allow. */
    switch (m->command) {
        /* The open stages: it stands and sweeps, stomps or throws. After a pit it first goes to its exit waypoint,
           and does not stomp or throw on the way. */
        case STAGE_OPEN:
            wants_chase = 0;
            may_suck = 0;
            break;
        case 3 + STAGE_OPEN:
            if (d->exit_goal != -1) {
                wants_chase = 1;
                goes_to_exit = 1;
                may_stomp = 0;
                may_throw = 0;
            } else {
                wants_chase = 0;
            }
            may_suck = 0;
            break;
        /* The same, and the only stage with the suction beam. */
        case 6 + STAGE_OPEN:
            if (d->exit_goal != -1) {
                wants_chase = 1;
                goes_to_exit = 1;
                may_stomp = 0;
                may_throw = 0;
            } else {
                wants_chase = 0;
            }
            break;
        /* The shielded stages: it chases and throws; it sweeps only from where it stands. */
        case STAGE_SHIELDED:
        case 3 + STAGE_SHIELDED:
        case 6 + STAGE_SHIELDED:
            may_stomp = 0;
            may_suck = 0;
            if (m->state != SNAGGLEBEAST_WAITS)
                may_sweep = 0;
            break;
        /* The fallen stages: no attack. */
        case STAGE_FALLEN:
        case 3 + STAGE_FALLEN:
        case STAGE_LAST_FALL:
            may_throw = 0;
            may_stomp = 0;
            may_suck = 0;
            may_sweep = 0;
            break;
    }
    d->hud_value = truncate_float_to_s32(d->info.health * 16.0f) & 0xFFF0;
    if (d->hud_value >= truncate_float_to_s32(((float)d->info.max_health - 0.5f) * 16.0f)) {
        d->hud_value |= 0xF;
    }
    if (m->command % 3U == STAGE_OPEN) {
        if (d->info.health > 0.5f) {
            int r = ((truncate_float_to_s32(d->info.health) % (d->info.max_health / SNAGGLEBEAST_METER_PARTS)) * 16) /
                    (d->info.max_health / SNAGGLEBEAST_METER_PARTS);
            if (r < 0)
                r = 0;
            d->hud_value += r & 0xF;
        } else {
            d->hud_value = 0;
        }
    }
    if (m->command % 3U == STAGE_FALLEN)
        d->hud_value += 15;
    /* While it does not suck, what is left of the suction beam fades out. */
    if (m->state != SNAGGLEBEAST_SUCKS && m->state != SNAGGLEBEAST_STARTS)
        fade_snagglebeast_suction_beam((int)m);
    if (d->shield_mode == SHIELD_GROWS) {
        if (d->voice == -1)
            d->voice = Moby_PlaySound(SOUND_SHIELD, VOICE_LOOPS, m);
        d->shield_size += frame_scale * 0.01f;
        if (d->shield_size >= 1.0f)
            d->shield_mode = SHIELD_STAYS;
        if (d->shield_size > 1.0f)
            d->shield_size = 1.0f;
    }
    if (d->shield_mode == SHIELD_SHRINKS) {
        if (d->voice == -1)
            d->voice = Moby_PlaySound(SOUND_SHIELD, VOICE_LOOPS, m);
        d->shield_size -= frame_scale * 0.01f;
        if (d->shield_size <= 0.0f) {
            if (d->voice != -1) {
                VoicePoolRow *row = VOICE_ROW(d->voice);
                if (row->owner == m && row->state != VOICE_FREE) {
                    Sound_StopSlot(d->voice);
                }
            }
            d->shield_mode = SHIELD_STAYS;
            d->voice = -1;
        }
        if (d->shield_size < 0.0f)
            d->shield_size = 0.0f;
    }
    if (d->shield_size > 0.0f)
        AddDrawCallback(draw_snagglebeast_sphere_effect, m);
    update_snagglebeast_target_joint_animation(m, d, g_hero.motion.pos.f);
    if (m->state != SNAGGLEBEAST_STARTS && m->state != SNAGGLEBEAST_DIES && m->state != SNAGGLEBEAST_IS_GONE) {
        /* base + 32 is draw_hud_segment_meter */
        d->hud_element = show_hud_element(HUD_SLOT_METER | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)init_hud_counter,
                                          (int)Hud_UpdateCounter, (int)((char *)draw_segmented_hud_meter_base + 32),
                                          (int)&d->hud_value, (d->info.max_health << 4) | 0xF);
    }
    switch (m->state) {
        /* Once: measures its paths, finds the straight ways between the points it can go to, and sets the start
           values. */
        case SNAGGLEBEAST_STARTS:
            snagglebeast_start_cleared_word = 0;
            m->state = SNAGGLEBEAST_WAITS;
            m->command = 0;
            d->light_slot = -1;
            d->ammo_path_length = 0.0f;
            if (d->ammo_path != -1) {
                int i;
                for (i = 0; i < UMBRIS_PATH(d->ammo_path)->count; i++) {
                    UMBRIS_PATH(d->ammo_path)->points[i].w =
                        fast_vec_dist(&UMBRIS_PATH(d->ammo_path)->points[i],
                                      &UMBRIS_PATH(d->ammo_path)->points[(i + 1) % UMBRIS_PATH(d->ammo_path)->count]);
                    d->ammo_path_length += UMBRIS_PATH(d->ammo_path)->points[i].w;
                }
            }
            if (d->chase_path != -1) {
                LevelPath *path = UMBRIS_PATH(d->chase_path);
                int i;
                for (i = 0; i < path->count; i++) {
                    path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
                }
            }
            if (d->waypoint_path != -1) {
                int i;
                for (i = 0; i < UMBRIS_PATH(d->waypoint_path)->count; i++) {
                    int k = truncate_float_to_s32(UMBRIS_PATH(d->waypoint_path)->points[i].w);
                    if ((unsigned int)k < 4)
                        d->exit_waypoints[k] = i;
                }
            }
            d->walk.flags &= ~WALK_OVER_EDGES;
            m->flags |= MOBY_IS_TARGET;
            find_straight_ways_between_path_points(d->wall_paths, 3, d->waypoint_path);
            d->standing_bridges = 7;
            m->update_dist = 255;
            m->draw_dist = 255;
            d->exit_goal = -1;
            d->hud_element = -1;
            d->start_waypoint = select_point_index_by_distance(&m->pos, umbris_paths[d->waypoint_path], 0.0f);
            reset_snagglebeast_suction_beam(m);
            m->scale *= 1.75f;
            d->wants_suction = 0;
            d->walk.walk_angle = DEG(100);
            d->info.wrench_sound = 1;
            d->info.look_range = truncate_float_to_s32(30.0f);
            d->info.look_height = truncate_float_to_s32(40.0f);
            break;
        /* Stands. When the pause after the last attack is over it starts an attack that is allowed. It runs after
           the target when it stands too far away. */
        case SNAGGLEBEAST_WAITS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (m->next_seq != (rand() & 1)) {
                    int anim = rand() & 1;
                    int frame = random_int_between(0, 15);
                    MobyBlendAnimation(m, anim, frame, random_int_between(30, 42));
                }
            }
            if (fast_dec_timer(&d->phase_timer)) {
                if (may_sweep) {
                    d->phase = 0;
                    d->phase_timer = 0;
                    if (m->next_seq != BEAST_ANIM_SWEEPS) {
                        int frame = random_int_between(0, 2);
                        MobyBlendAnimation(m, BEAST_ANIM_SWEEPS, frame, random_int_between(18, 20));
                    }
                    m->state = SNAGGLEBEAST_SWEEPS;
                }
                if (may_stomp) {
                    /* always true: the state is never SNAGGLEBEAST_CHASES in this case */
                    if (m->state != SNAGGLEBEAST_CHASES || random_integer_below(4) == 0) {
                        d->phase = 0;
                        if (m->next_seq != BEAST_ANIM_STOMPS) {
                            int frame = random_int_between(0, 9);
                            MobyBlendAnimation(m, BEAST_ANIM_STOMPS, frame, random_int_between(20, 40));
                        }
                        m->state = SNAGGLEBEAST_STOMPS;
                        m->anim_speed = 1.0f;
                    }
                }
                if (may_suck) {
                    if (m->next_seq != BEAST_ANIM_SUCKS) {
                        int frame = random_int_between(0, 2);
                        MobyBlendAnimation(m, BEAST_ANIM_SUCKS, frame, random_int_between(15, 25));
                    }
                    d->phase = 0;
                    d->attack_reach = 0.0f;
                    d->hero_caught = 0;
                    m->state = SNAGGLEBEAST_SUCKS;
                    d->suction_started = 0;
                    d->voice = Moby_PlaySound(SOUND_SUCTION, VOICE_LOOPS, m);
                }
                if (may_throw) {
                    if (m->next_seq != BEAST_ANIM_THROWS) {
                        int frame = random_int_between(0, 2);
                        MobyBlendAnimation(m, BEAST_ANIM_THROWS, frame, random_int_between(17, 25));
                    }
                    m->state = SNAGGLEBEAST_THROWS;
                }
            }
            if (wants_chase && m->state != SNAGGLEBEAST_SUCKS) {
                if (m->next_seq != BEAST_ANIM_RUNS) {
                    int frame = random_int_between(0, 4);
                    MobyBlendAnimation(m, BEAST_ANIM_RUNS, frame, random_int_between(20, 30));
                }
                m->anim_speed = 1.5f;
                d->chase_frame = 0;
                m->state = SNAGGLEBEAST_CHASES;
            }
            break;
        /* Turns to the target and throws. Ends after the last ball, or when the target gets out of reach. */
        case SNAGGLEBEAST_THROWS: {
            float rot;
            rot = m->rot.z;
            if (umbris_frame_count % 6 == 0)
                spawn_animated_glow_on_joint_particle((char *)m, 0, 600000.0f, 5.0f);
            if ((umbris_frame_count - 2) % 6 == 0)
                spawn_animated_glow_on_joint_particle((char *)m, 1, 600000.0f, 5.0f);
            if (start_snagglebeast_turn_toward_target(m, d, g_hero.motion.pos.f, BEAST_ANIM_THROWS, 0))
                break;
            MobySpringTurn(m, target_yaw, &d->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                           g_frame_time * DEG(120));
            if (FastDiffRots(m->rot.z, rot) > g_frame_time * DEG(10)) {
                if (m->next_seq != BEAST_ANIM_TURNS_AND_THROWS) {
                    int frame = random_int_between(0, 1);
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_AND_THROWS, frame, random_int_between(15, 22));
                }
            } else {
                if (m->next_seq != BEAST_ANIM_THROWS) {
                    int frame = random_int_between(0, 1);
                    MobyBlendAnimation(m, BEAST_ANIM_THROWS, frame, random_int_between(15, 22));
                }
            }
            if (m->seq == BEAST_ANIM_THROWS || m->seq == BEAST_ANIM_TURNS_AND_THROWS)
                /* Each ball bursts with a damage of 1 (glow_ball_update). After ball 21 the call returns
                   SNAGGLEBEAST_WAITS, before that the state as it is.
                   BUG: the count of balls is not cleared at the start of a burst. */
                m->state = throw_snagglebeast_glow_balls(m, d, &target);
            if ((m->command % 3U == STAGE_OPEN && vec_distance_xy(&target, &m->pos) > 13.0f) ||
                (m->command % 3U == STAGE_SHIELDED && vec_distance_xy(&target, &m->pos) > 20.0f)) {
                d->throw_cooldown = scale_ticks(35);
                d->phase_timer = scale_ticks(30);
                m->state = SNAGGLEBEAST_WAITS;
            }
            break;
        }
        /* Stomps four times, a shock wave from each, then waits. */
        case SNAGGLEBEAST_STOMPS:
            MobySpringTurn(m, target_yaw, &d->turn_vel, g_frame_time_sq * DEG(90), g_frame_time_sq * DEG(40),
                           g_frame_time * DEG(60));
            /* A foot comes down: at 31, 67, 101 and, when the animation has looped, 31 again. Four rings. */
            if (moby_anim_passes_frame(m, 31.0f) || moby_anim_passes_frame(m, 67.0f) ||
                moby_anim_passes_frame(m, 101.0f)) {
                d->phase += 1;
                qcopy(&va, &m->pos);
                d->turn_vel = 0.0f;
                /* The ring hits the hero with a damage of 1 when it passes them, unless they are above it. */
                spawn_shock_wave((int)m, &va, 58, 1.0f, 25.0f, 2.0f, g_frame_time * 8.0f, 1.0f);
                moby_point_position(m, (d->phase & 1) + 5, &va);
                configure_timed_point_light(m, d, 1, &va, scale_ticks(30), 0x800060FF, 0, 10.0f);
                va.f[2] = m->pos.z;
                for (i = 0; i < 55; i++) {
                    float r1 = random_angle_radians();
                    float r2 = random_float_between(DEG(22.5), DEG(45));
                    BuildSphericalOffset(&vb, g_frame_time * 5.0f, r1, r2);
                    vec_scale_to_length(&vc, &vb, 0.75f);
                    vc.f[2] += 0.1f;
                    FastVecAdd(&vc, &vc, &va);
                    vb.i[3] = 0;
                    spawn_white_spark_particle(&vc, &vb);
                }
                camera_shake_by_distance(m);
            }
            if (d->phase >= 3 && moby_anim_passes_frame(m, 51.0f)) {
                if (may_sweep) {
                    d->stomp_cooldown = 192; /* these two in frames, not in ticks as elsewhere */
                    d->phase_timer = 170;
                } else {
                    d->stomp_cooldown = scale_ticks(60);
                    d->phase_timer = scale_ticks(55);
                    if (d->sweep_cooldown <= scale_ticks(55))
                        d->sweep_cooldown += scale_ticks(60);
                }
                m->anim_speed = 1.0f;
                if (m->next_seq != (rand() & 1)) {
                    int anim = rand() & 1;
                    int frame = random_int_between(0, 15);
                    MobyBlendAnimation(m, anim, frame, random_int_between(30, 42));
                }
                m->state = SNAGGLEBEAST_WAITS;
            }
            break;
        /* Turns to the hero, lays out a line on the ground, and lets the beam go along it for 60 ticks. Then it
           waits. */
        case SNAGGLEBEAST_SWEEPS:
            if (start_snagglebeast_turn_toward_target(m, d, g_hero.motion.pos.f, BEAST_ANIM_SWEEPS, 0))
                break;
            if (d->phase_timer < scale_ticks(60) / 2) {
                moby_point_position(m, 2, &va);
                configure_timed_point_light(m, d, 2, &va, scale_ticks(30), 0x800060FF, 0, 10.0f);
                if ((umbris_frame_count & 7) == 0)
                    spawn_animated_glow_on_joint_particle((char *)m, 2, 0.0f, 0.2f);
                if (((umbris_frame_count - 4) & 7) == 0)
                    spawn_animated_glow_on_joint_particle((char *)m, 3, 0.0f, 0.2f);
            }
            if (m->seq == BEAST_ANIM_SWEEPS) {
                qcopy(&va, &target);
                va.f[2] = probe_ground_height(&va, 0, 0.5f);
                d->phase_timer += 1; /* counts up here */
                if (d->phase == SWEEP_AIMS) {
                    /* Lays out the line on the ground that the beam follows. vb: from the target towards the boss. */
                    FastVecSub(&vb, &m->pos, &va);
                    vb.f[2] = 0.0f;
                    vec_scale_to_length(&vb, &vb, 1.0f);
                    vec_scale_to_length(&vg, &vb, 0.075f);
                    /* vc: the way the target faces, without its part along vb, so it points to one side */
                    vc.f[0] = FastCos(target.rot.f[2]);
                    vc.f[1] = FastSin(target.rot.f[2]);
                    vc.f[2] = 0.0f;
                    {
                        float s = FastVecDot(&vc, &vb);
                        vec_scale_to_length(&vh, &vb, s);
                    }
                    FastVecSub(&vc, &vc, &vh);
                    vc.f[2] = 0.0f;
                    /* ve, the start: 8 from the target towards the boss, and 4 to the side behind them */
                    vec_scale_to_length(&ve, &vb, 8.0f);
                    vec_scale_to_length(&vc, &vc, 4.0f);
                    FastVecAdd(&ve, &ve, &va);
                    FastVecSub(&ve, &ve, &vc);
                    /* vc, the end: 2 from the target away from the boss, and 8 to the side that they face */
                    vec_scale_to_length(&vc, &vc, 8.0f);
                    FastVecAdd(&vc, &vc, &va);
                    vec_scale_to_length(&vb, &vb, 2.0f);
                    FastVecSub(&vc, &vc, &vb);
                    /* moves the line until its middle is where the hero will be in 40 ticks */
                    qcopy(&vh, &g_hero.motion.displacement);
                    vh.f[2] = 0.0f;
                    FastVecScale(&vf, &vh, (float)scale_ticks(40));
                    FastVecSub(&vb, &vc, &ve);
                    FastVecScale(&vb, &vb, 0.5f);
                    FastVecAdd(&vb, &vb, &ve);
                    FastVecSub(&vb, &vb, &va);
                    FastVecSub(&vb, &vb, &vg);
                    FastVecSub(&vb, &vf, &vb);
                    FastVecAdd(&ve, &ve, &vb);
                    FastVecAdd(&vc, &vc, &vb);
                    qcopy(&d->attack_start, &ve);
                    qcopy(&d->attack_end, &vc);
                    qcopy(&d->attack_point, &ve);
                    FastVecSub(&d->attack_dir, &vc, &ve);
                    FastVecScale(&d->attack_dir, &d->attack_dir, 1.0f / (float)scale_ticks(60));
                    qcopy(&d->mark, &d->attack_point);
                    d->mark.i[3] = 0;
                    d->phase = SWEEP_READY;
                } else {
                    if (d->phase_timer < scale_ticks(60)) {
                        FastVecAdd(&d->attack_point, &d->attack_point, &d->attack_dir);
                        /* The beam does not hurt, but the fires that it lights on the ground do
                           (update_ground_fire_particle). */
                        AddDrawCallback(draw_snagglebeast_sweep_beam, m);
                        d->phase = SWEEP_RUNS;
                    } else {
                        d->phase = SWEEP_AIMS;
                        d->sweep_cooldown = scale_ticks(240);
                        d->phase_timer = scale_ticks(200);
                        m->state = SNAGGLEBEAST_WAITS;
                    }
                }
            }
            break;
        /* Runs to a goal: the exit waypoint after a pit, else the target. Turns on the spot first when the way is
           too far to the side. Ends when it arrives, is stopped, has no reason to chase, or can attack. */
        case SNAGGLEBEAST_CHASES:
        case SNAGGLEBEAST_LEAVES_PIT: {
            float arrive_dist = 2.0f;
            float rot = m->rot.z;
            float way;
            collect_snagglebeast_navigation_ids(m, d, &vc);
            if (!goes_to_exit) {
                arrive_dist = 6.0f;
                if (d->middle_cuboid != -1 && (d->standing_bridges & 3) == 0 &&
                    is_point_in_cuboid(&target, d->middle_cuboid)) {
                    qcopy(&vb,
                          &UMBRIS_PATH(d->exit_path)
                               ->points[select_point_index_by_distance(&target, umbris_paths[d->exit_path], 0.0f)]);
                    way = vec_distance_xy(&m->pos, &vb);
                } else {
                    /* to the point of the chase path nearest to the target; when it is there, to the target itself */
                    qcopy(&vb, &target);
                    qcopy(&vb, &UMBRIS_PATH(d->chase_path)
                                    ->points[select_point_index_by_distance(&vb, umbris_paths[d->chase_path], 0.0f)]);
                    way = vec_distance_xy(&m->pos, &vb);
                    if (way < d->walk.arrive_distance + 1.0f)
                        qcopy(&vb, &target);
                }
            } else {
                qcopy(&vb, &UMBRIS_PATH(d->waypoint_path)->points[d->exit_goal]);
                way = vec_distance_xy(&m->pos, &vb);
            }
            update_snagglebeast_chase_speed(m, d, way, arrive_dist, 1.5f);
            if ((d->chase_frame & 3) == 0)
                select_snagglebeast_chase_waypoint(m, d, &vb, &d->attack_point);
            qcopy(&va, &d->attack_point);
            d->chase_frame += 1;
            if (d->walk.walk_angle < FastDiffRots(m->rot.z, fast_atan2(va.f[0] - m->pos.x, va.f[1] - m->pos.y))) {
                m->anim_speed = 1.0f;
                d->state_after_turn = m->state;
                d->seq_after_turn = BEAST_ANIM_RUNS;
                d->turn_target_fixed = 1;
                qcopy(&d->turn_target, &va);
                if (m->next_seq != BEAST_ANIM_TURNS_RIGHT) {
                    int frame = random_int_between(0, 1);
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_RIGHT, frame, random_int_between(15, 22));
                }
                m->state = SNAGGLEBEAST_TURNS;
            } else {
                int hit = update_snagglebeast_chase_movement(m, d, &vb, va.f, arrive_dist);
                float speed;
                int near;
                int moving;
                FastDiffRots(m->rot.z, rot);
                speed = FastVecLength(&d->move);
                near = 0;
                if (!goes_to_exit && dist < 20.0f)
                    near = 1;
                moving = g_frame_time * 0.01f < speed;
                if ((hit & WALK_ARRIVED) || !moving) {
                    d->blocked_wait = scale_ticks(90);
                    if (m->next_seq != (rand() & 1)) {
                        int r1 = rand() & 1;
                        int r2 = random_int_between(0, 9);
                        MobyBlendAnimation(m, r1, r2, random_int_between(20, 40));
                    }
                    d->exit_goal = -1;
                    m->state = SNAGGLEBEAST_WAITS;
                    break;
                }
                if (m->next_seq != BEAST_ANIM_RUNS) {
                    if (!near && (m->anim_flags & MOBY_ANIM_LOOPED))
                        MobyBlendAnimation(m, BEAST_ANIM_RUNS, 5, random_int_between(10, 13));
                } else {
                    if (near && (m->anim_flags & MOBY_ANIM_LOOPED))
                        MobyBlendAnimation(m, BEAST_ANIM_RUNS_AND_THROWS, 5, random_int_between(10, 13));
                }
                if (fast_dec_timer(&d->phase_timer)) {
                    if (may_sweep) {
                        d->phase = 0;
                        d->phase_timer = 0;
                        m->anim_speed = 1.0f;
                        if (m->next_seq != BEAST_ANIM_SWEEPS) {
                            int frame = random_int_between(0, 2);
                            MobyBlendAnimation(m, BEAST_ANIM_SWEEPS, frame, random_int_between(20, 25));
                        }
                        m->state = SNAGGLEBEAST_SWEEPS;
                    }
                    /* never true here: no stage allows both a chase and a stomp */
                    if (may_stomp) {
                        d->phase = 0;
                        if (m->next_seq != BEAST_ANIM_STOMPS) {
                            int frame = random_int_between(0, 5);
                            MobyBlendAnimation(m, BEAST_ANIM_STOMPS, frame, random_int_between(20, 40));
                        }
                        m->state = SNAGGLEBEAST_STOMPS;
                        m->anim_speed = 1.0f;
                    }
                    if (hero_on_pillar) {
                        d->phase = 0;
                        {
                            Hero *g = &g_hero;
                            qcopy(&d->mark, &g->ground_moby->pos);
                        }
                        d->mark.f[2] += 3.0f;
                        m->state = SNAGGLEBEAST_BREAKS_PILLAR;
                    }
                    if (may_suck) {
                        m->anim_speed = 1.0f;
                        if (m->next_seq != BEAST_ANIM_SUCKS) {
                            int frame = random_int_between(0, 2);
                            MobyBlendAnimation(m, BEAST_ANIM_SUCKS, frame, random_int_between(20, 25));
                        }
                        d->phase = 0;
                        d->attack_reach = 0.0f;
                        d->hero_caught = 0;
                        d->suction_started = 0;
                        m->state = SNAGGLEBEAST_SUCKS;
                        d->voice = Moby_PlaySound(SOUND_SUCTION, VOICE_LOOPS, m);
                    }
                }
                if (!wants_chase) {
                    m->anim_speed = 1.0f;
                    if (m->next_seq != (rand() & 1)) {
                        int r1 = rand() & 1;
                        int r2 = random_int_between(0, 2);
                        MobyBlendAnimation(m, r1, r2, random_int_between(28, 40));
                    }
                    m->state = SNAGGLEBEAST_WAITS;
                }
                /* It throws on while it runs, so the state that the call returns after the last ball is not used. */
                if (m->seq == BEAST_ANIM_RUNS_AND_THROWS)
                    throw_snagglebeast_glow_balls(m, d, &target);
            }
            if (m->seq == BEAST_ANIM_RUNS || m->seq == BEAST_ANIM_RUNS_AND_THROWS) {
                if (moby_anim_passes_frame(m, 27.5f))
                    camera_shake_by_distance(m);
                if (moby_anim_passes_frame(m, 73.0f))
                    camera_shake_by_distance(m);
            }
            break;
        }
        /* Turns to turn_target, or to the hero, and then goes back to state_after_turn. */
        case SNAGGLEBEAST_TURNS: {
            float diff;
            if (d->turn_target_fixed == 0)
                qcopy(&d->turn_target, &g_hero.motion.pos);
            diff = FastSubRots(fast_atan2(d->turn_target.f[0] - m->pos.x, d->turn_target.f[1] - m->pos.y), m->rot.z);
            if (!may_throw && (m->anim_flags & MOBY_ANIM_LOOPED)) {
                if (diff < 0.0001f) {
                    if (m->next_seq != BEAST_ANIM_TURNS_RIGHT)
                        MobyBlendAnimation(m, BEAST_ANIM_TURNS_RIGHT, 5, random_int_between(10, 13));
                } else {
                    if (m->next_seq != BEAST_ANIM_TURNS_LEFT)
                        MobyBlendAnimation(m, BEAST_ANIM_TURNS_LEFT, 5, random_int_between(10, 13));
                }
            }
            if (m->seq == BEAST_ANIM_TURNS_RIGHT || m->seq == BEAST_ANIM_TURNS_LEFT ||
                m->seq == BEAST_ANIM_TURNS_AND_THROWS) {
                float dz = get_moby_anim_frame(m);
                if (dz < 14.5f || (dz > 19.0f && dz < 35.5f) || dz > 40.5f) {
                    MobySpringTurn(m, fast_atan2(d->turn_target.f[0] - m->pos.x, d->turn_target.f[1] - m->pos.y),
                                   &d->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                                   g_frame_time * DEG(120));
                }
                if (diff > 0.001f && m->next_seq == BEAST_ANIM_TURNS_RIGHT) {
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_LEFT, 5, random_int_between(10, 13));
                } else if (diff < 0.001f && m->next_seq == BEAST_ANIM_TURNS_LEFT) {
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_RIGHT, 5, random_int_between(10, 13));
                }
            } else {
                d->walk.turn_velocity = 0.0f;
            }
            if (FastDiffRots(m->rot.z, fast_atan2(d->turn_target.f[0] - m->pos.x, d->turn_target.f[1] - m->pos.y)) <
                d->walk.walk_angle * 0.25f) {
                qzero(&d->move);
                if (m->next_seq != d->seq_after_turn) {
                    int anim = d->seq_after_turn;
                    int frame = random_int_between(0, 2);
                    MobyBlendAnimation(m, anim, frame, random_int_between(15, 27));
                }
                m->state = d->state_after_turn;
            }
            if (m->seq == BEAST_ANIM_TURNS_RIGHT || m->seq == BEAST_ANIM_TURNS_LEFT) {
                if (moby_anim_passes_frame(m, 16.0f))
                    camera_shake_by_distance(m);
                if (moby_anim_passes_frame(m, 37.0f))
                    camera_shake_by_distance(m);
            } else if (m->seq == BEAST_ANIM_TURNS_AND_THROWS) {
                if (moby_anim_passes_frame(m, 13.0f))
                    camera_shake_by_distance(m);
                if (moby_anim_passes_frame(m, 34.0f))
                    camera_shake_by_distance(m);
            }
            break;
        }
        /* The plate under it is gone: the stage goes up to STAGE_FALLEN, and the camera scene of this pit starts. */
        case SNAGGLEBEAST_STARTS_FALL: {
            int k;
            if (d->info.health <= IntToFloat(d->info.max_health / SNAGGLEBEAST_METER_PARTS)) {
                if (m->next_seq != BEAST_ANIM_LAST_FALL)
                    MobyBlendAnimation(m, BEAST_ANIM_LAST_FALL, 53, random_int_between(10, 13));
            } else {
                if (m->next_seq != BEAST_ANIM_FALLS)
                    MobyBlendAnimation(m, BEAST_ANIM_FALLS, 61, 1);
            }
            m->state = SNAGGLEBEAST_FALLS;
            d->move.f[2] = 0.0f;
            if (m->command % 3U < STAGE_FALLEN)
                m->command += 1;
            if (m->command % 3U < STAGE_FALLEN)
                m->command += 1;
            if (m->command >= STAGE_LAST_FALL)
                m->command = STAGE_LAST_FALL;
            if (d->fall_scenes[d->pit] != -1) {
                int k2;
                k = d->pit;
                k2 = k + 3;
                if (d->fall_scenes[k2] != -1) {
                    FallSceneVars *scene1 = (FallSceneVars *)LEVEL_MOBY(d->fall_scenes[k])->pvars;
                    FallSceneVars *scene2 = (FallSceneVars *)LEVEL_MOBY(d->fall_scenes[k2])->pvars;
                    if (scene1->hero_point != -1 && scene2->hero_point != -1) {
                        float d1 = vec_distance_xy(&g_hero.motion.pos, &umbris_cuboids[scene1->hero_point].pos);
                        int sel;
                        if (vec_distance_xy(&g_hero.motion.pos, &umbris_cuboids[scene2->hero_point].pos) < d1) {
                            sel = scene2->hero_point;
                            k = k2;
                        } else {
                            sel = scene1->hero_point;
                        }
                        m->rot.z = fast_atan2(umbris_cuboids[sel].pos.f[0] - m->pos.x,
                                              umbris_cuboids[sel].pos.f[1] - m->pos.y);
                    }
                }
                umbris_mobys[d->fall_scenes[k]].command = CAMERA_TRIGGER_STARTS;
            }
            break;
        }
        /* Falls until it lies in the pit. In the last fall it is moved by hand, down to pit_floor_z. */
        case SNAGGLEBEAST_FALLS: {
            int done = 0;
            if (get_moby_anim_frame(m) > 10.0f) {
                moby_point_position(m, 10, &va);
                va.f[2] = PIT_SURFACE_Z;
                if (random_integer_below(26) == 0)
                    spawn_ripple_particle(&va, 0, 0x40103080, 1.6f, 14700.0f);
            }
            if (m->command == STAGE_LAST_FALL) {
                float z = d->move.f[2];
                FastVecScale(&d->move, &d->move, 0.7f);
                d->move.f[2] = z;
                d->move.f[2] -= g_frame_time * 9.8f;
                FastVecAdd(&m->pos, &m->pos, &d->move);
                if (m->pos.z < d->pit_floor_z)
                    done = 1;
            } else {
                if (get_moby_anim_frame(m) > 79.0f) /* it lies in the pit */
                    done = 1;
            }
            if (done) {
                d->phase_timer = scale_ticks(10);
                d->shield_mode = SHIELD_SHRINKS;
                m->state = SNAGGLEBEAST_IN_PIT;
                d->phase = d->info.max_health / SNAGGLEBEAST_METER_PARTS;
            }
            break;
        }
        /* Loses the health of one part of the meter, a point every 10 ticks. Then it dies, or climbs out with a new
           exit_goal. */
        case SNAGGLEBEAST_IN_PIT:
            FastVecScale(&d->move, &d->move, 0.4f);
            FastVecAdd(&m->pos, &m->pos, &d->move);
            if (get_moby_anim_frame(m) < 168.0f) {
                moby_point_position(m, 10, &va);
                va.f[2] = PIT_SURFACE_Z;
                if (random_integer_below(26) == 0)
                    spawn_ripple_particle(&va, 0, 0x40103080, 1.6f, 14700.0f);
            }
            /* It jumps out and lands with both feet at 168. Each sends out a ring as a stomp does. */
            if (moby_anim_passes_frame(m, 168.0f)) {
                moby_point_position(m, 5, &va);
                spawn_shock_wave((int)m, &va, 58, 1.0f, 25.0f, 2.0f, g_frame_time * 8.0f, 1.0f);
            }
            if (moby_anim_passes_frame(m, 168.5f)) {
                moby_point_position(m, 6, &va);
                spawn_shock_wave((int)m, &va, 58, 1.0f, 25.0f, 2.0f, g_frame_time * 8.0f, 1.0f);
                camera_shake_by_distance(m);
            }
            if (d->phase > 0) {
                if (fast_dec_timer(&d->phase_timer)) {
                    d->phase -= 1;
                    *health -= 1.0f;
                    d->color_fade.color[0] = 250;
                    StartColorFade(m, &d->color_fade);
                    if (*health <= 0.0f) {
                        *health = 0.0f;
                        if (m->next_seq != BEAST_ANIM_LAST_FALL)
                            MobyBlendAnimation(m, BEAST_ANIM_LAST_FALL, 0, random_int_between(10, 13));
                        if (d->checkpoint_cuboid != -1) {
                            set_moby_map_point_state(m, 1);
                            SetDeathBits(m, 0, -1);
                            mission_set_done(m->mission);
                            set_checkpoint(&umbris_cuboids[d->checkpoint_cuboid].pos,
                                           &umbris_cuboids[d->checkpoint_cuboid].rot);
                        }
                        m->state = SNAGGLEBEAST_DIES;
                    } else {
                        if (d->phase > 0) {
                            d->phase_timer = scale_ticks(10);
                        } else {
                            d->phase_timer = scale_ticks(20);
                        }
                    }
                }
            } else {
                if (fast_dec_timer(&d->phase_timer)) {
                    switch (d->pit) {
                        case 0:
                            qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[0]);
                            d->standing_bridges &= 254;
                            break;
                        case 1:
                            qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[1]);
                            d->standing_bridges &= 253;
                            break;
                        case 2: {
                            /* The farther of two exits. Only the height of the point is read, in the next state. */
                            float d1 = vec_distance_xy(&g_hero.motion.pos, &UMBRIS_PATH(d->exit_path)->points[2]);
                            if (vec_distance_xy(&g_hero.motion.pos, &UMBRIS_PATH(d->exit_path)->points[3]) < d1) {
                                qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[2]);
                            } else {
                                qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[3]);
                            }
                            d->standing_bridges &= 251;
                            break;
                        }
                    }
                    d->exit_goal = d->exit_waypoints[d->pit];
                    find_straight_ways_between_path_points(
                        (int *)&va, (int)collect_snagglebeast_navigation_ids(m, d, &va), d->waypoint_path);
                    m->state = SNAGGLEBEAST_CLIMBS_OUT;
                }
            }
            break;
        /* After the climb it is put beside the pit, the next stage begins, and it runs off. */
        case SNAGGLEBEAST_CLIMBS_OUT: {
            int iF0;
            if (get_moby_anim_frame(m) > 198.0f) { /* the climb is over */
                if (m->next_seq != BEAST_ANIM_RUNS)
                    MobyBlendAnimation(m, BEAST_ANIM_RUNS, 0, 0);
                moby_point_position(m, 10, &va);
                qcopy(&d->turn_target, &va);
                d->turn_target.f[2] = d->attack_end.f[2];
                iF0 = 10;
                get_moby_joint_matrices(m, 1, &iF0, &vb);
                matrix_to_euler(&vb, &vg);
                d->turn_target.f[3] = FastAddRots(m->rot.z, vg.f[2]);
            }
            if (m->seq == BEAST_ANIM_RUNS) {
                qcopy(&m->pos, &d->turn_target);
                m->rot.z = d->turn_target.f[3];
                if (d->fall_scenes[d->pit] != -1) {
                    umbris_mobys[d->fall_scenes[d->pit]].command = CAMERA_TRIGGER_OFF;
                }
                m->anim_speed = 1.5f;
                m->command += 1;
                d->chase_frame = 0;
                m->state = SNAGGLEBEAST_LEAVES_PIT;
                d->phase_timer = scale_ticks(55);
            }
            break;
        }
        /* Turns to the hero and pulls with the beam. When it has them it holds them in the air and shakes the ammo
           of one weapon after the other out of them. Ends when no weapon is left, or when it may not suck any more;
           it can also go on to throw. */
        case SNAGGLEBEAST_SUCKS: {
            float beam_distance;
            if (d->suction_started <= 0) {
                if (start_snagglebeast_turn_toward_target(m, d, g_hero.motion.pos.f, BEAST_ANIM_SUCKS, 0))
                    break;
            }
            d->suction_started = 1;
            MobySpringTurn(m, hero_yaw, &d->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                           g_frame_time * DEG(120));
            moby_point_position(m, 4, &va);
            beam_distance = update_snagglebeast_suction_beam(m, &va);
            if (m->seq != BEAST_ANIM_SUCKS)
                break;
            qcopy(&d->attack_point, &g_hero.motion.pos);
            d->attack_point.f[2] += 0.6f;
            if (d->attack_reach < hero_dist) {
                d->phase_timer = 0;
                d->attack_reach += g_frame_time * 15.0f;
            } else {
                if (d->hero_caught != 0 || (fast_dec_timer(&d->phase_timer) && beam_distance < 0.6f)) {
                    int item;
                    Hero *g = &g_hero;
                    d->hero_caught = 1;
                    if (g->state.current != HERO_STATE_BEAM_HELD) {
                        /* here attack_start is where they are held now, and attack_end where they are lifted to */
                        qcopy(&d->attack_start, &g_hero.motion.pos);
                        qcopy(&d->attack_end, &g_hero.motion.pos);
                        if (m->pos.z < g->motion.pos.f[2]) {
                            d->attack_end.f[2] = g->motion.pos.f[2] + 2.0f;
                        } else {
                            d->attack_end.f[2] = m->pos.z + 2.0f;
                        }
                        /* the state in which the beam holds them: they have no control and do not move by themselves */
                        HeroEnterMoveState(HERO_STATE_BEAM_HELD, 1);
                        d->phase = 0;
                        d->ammo_path_distance = 20.0f;
                        d->ammo_per_drop = 0;
                    }
                    FastVecSub(&vb, &d->attack_end, &d->attack_start);
                    FastVecScale(&vb, &vb, frame_scale * 0.1f);
                    FastVecAdd(&d->attack_start, &d->attack_start, &vb);
                    qcopy(&HERO_HELD_POS, &d->attack_start);
                    qcopy(&g_hero.motion.pos, &d->attack_start);
                    {
                        Hero *g2 = &g_hero;
                        HERO_HELD_YAW(g2) = FastAddRots(HERO_HELD_YAW(g2), g_frame_time * DEG(1440));
                        g2->motion.rot.f[2] = FastAddRots(HERO_HELD_YAW(g2), g_frame_time * DEG(1440));
                    }
                    d->attack_reach = hero_dist;
                    item = snagglebeast_ammo_items[d->phase][0];
                    if (item == -1) {
                        d->phase = 0;
                        d->suction_cooldown = scale_ticks(800);
                        d->phase_timer = scale_ticks(240);
                        stop_snagglebeast_suction_beam((int)m);
                        {
                            Hero *g3 = &g_hero;
                            if (g3->state.current == HERO_STATE_BEAM_HELD)
                                HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        d->wants_suction = 0;
                        if (d->voice != -1) {
                            VoicePoolRow *row = VOICE_ROW(d->voice);
                            if (row->owner == m && row->state != VOICE_FREE) {
                                Sound_StopSlot(d->voice);
                            }
                        }
                        d->voice = -1;
                        m->state = SNAGGLEBEAST_WAITS;
                    } else {
                        /* The ammo of one weapon after the other flies out of them, a pickup a frame: up to
                           8 of the same size, and the first also has what is left over. The weapon is empty then. */
                        int amount = umbris_item_defs[item].min_ammo_drop;
                        int rest;
                        int pos;
                        if (d->ammo_per_drop == 0) {
                            d->ammo_per_drop = weapon_ammo_counts[item] / 8;
                            if (d->ammo_per_drop < amount)
                                d->ammo_per_drop = amount;
                            d->ammo_path_distance =
                                random_float_between(d->ammo_path_distance + 20.0f, d->ammo_path_distance + 100.0f);
                        }
                        amount = d->ammo_per_drop;
                        /* not enough for a whole pickup: drops what there is and goes on to the next weapon */
                        if (weapon_ammo_counts[item] < amount) {
                            amount = weapon_ammo_counts[item];
                            d->ammo_per_drop = 0;
                            d->phase += 1;
                        }
                        rest = weapon_ammo_counts[item] - amount * 8;
                        pos = rest > 0;
                        amount = amount + pos * rest;
                        if (amount > 0) {
                            float landing_z = 0.0f;
                            if (d->ammo_path == -1) {
                                random_vector(vb.f, g_frame_time * 4.0f, g_frame_time * 10.0f);
                                if (vb.f[2] < g_frame_time * 2.0f)
                                    vb.f[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f);
                                vec_scale_to_length(&vc, &vb, 0.9f);
                                FastVecAdd(&vc, &vc, &g_hero.motion.pos);
                            } else {
                                char *path = umbris_paths[d->ammo_path];
                                int pidx = 0;
                                float pfrac = 0.0f;
                                float d1;
                                float d2;
                                pidx = select_point_index_by_distance(&g_hero.motion.pos, path, 0.0f);
                                do {
                                    d->ammo_path_distance += 10.0f;
                                    sample_path_dist_first(path, &ve, &pidx, &pfrac, d->ammo_path_distance, 1);
                                    d1 = vec_distance_xy(&g_hero.motion.pos, &ve);
                                    d2 = vec_distance_xy(&m->pos, &ve);
                                } while (d1 < 8.0f || d2 < 12.0f);
                                add_random_xy_offset(ve.f, 0.5f);
                                FastVecSub(&vc, &ve, &g_hero.motion.pos);
                                landing_z = ve.f[2];
                                vec_scale_to_length(&vc, &vc, 0.9f);
                                qcopy(&vb, &vc);
                                vb.f[2] = 0.0f;
                                vec_scale_to_length(&vb, &vb, g_frame_time * 15.0f);
                                FastVecAdd(&vc, &vc, &g_hero.motion.pos);
                                vb.f[2] =
                                    get_jump_rise_speed(&vc, &ve, 0, g_frame_time * 15.0f, g_frame_time_sq * -9.8f);
                                d->ammo_path_distance += random_float_between(0.7f, 2.0f);
                            }
                            Moby_PlaySound(SOUND_AMMO_FALLS, 0, m);
                            {
                                Moby *obj = spawn_ammo_pickup(&vc, item, amount, 0);
                                if (obj != 0) {
                                    qcopy_nc(&((AmmoPickupVars *)obj->pvars)->velocity, &vb);
                                    ((AmmoPickupVars *)obj->pvars)->resting_height = landing_z;
                                    weapon_ammo_counts[item] -= amount;
                                    d->phase_timer = scale_ticks(0);
                                }
                            }
                        }
                    }
                }
            }
            if (!may_suck) {
                d->phase = 0;
                d->suction_cooldown = scale_ticks(15);
                stop_snagglebeast_suction_beam((int)m);
                {
                    Hero *g3 = &g_hero;
                    if (g3->state.current == HERO_STATE_BEAM_HELD)
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                }
                d->phase_timer = scale_ticks(70);
                d->wants_suction = 0;
                if (d->voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(d->voice);
                    if (row->owner == m && row->state != VOICE_FREE) {
                        Sound_StopSlot(d->voice);
                    }
                }
                d->voice = -1;
                m->state = SNAGGLEBEAST_WAITS;
            }
            if (may_throw) {
                d->suction_cooldown = scale_ticks(30);
                if (m->next_seq != BEAST_ANIM_THROWS) {
                    int frame = random_int_between(0, 2);
                    MobyBlendAnimation(m, BEAST_ANIM_THROWS, frame, random_int_between(16, 25));
                }
                stop_snagglebeast_suction_beam((int)m);
                {
                    Hero *g3 = &g_hero;
                    if (g3->state.current == HERO_STATE_BEAM_HELD)
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                }
                if (d->voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(d->voice);
                    if (row->owner == m && row->state != VOICE_FREE) {
                        Sound_StopSlot(d->voice);
                    }
                }
                d->voice = -1;
                m->state = SNAGGLEBEAST_THROWS;
            }
            break;
        }
        /* Turns to the pillar and charges. Then a beam grows to the pillar until it is as long as the way to the
           target, and fades. Then it waits. */
        case SNAGGLEBEAST_BREAKS_PILLAR:
            if (d->phase <= PILLAR_ATTACK_STARTS) {
                if (start_snagglebeast_turn_toward_target(m, d, d->mark.f, BEAST_ANIM_BREAKS_PILLAR, 1))
                    break;
            }
            MobySpringTurn(m, fast_atan2(d->mark.f[0] - m->pos.x, d->mark.f[1] - m->pos.y), &d->turn_vel,
                           g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40), g_frame_time * DEG(120));
            switch (d->phase) {
                case PILLAR_ATTACK_STARTS:
                    if (m->next_seq != BEAST_ANIM_BREAKS_PILLAR)
                        MobyBlendAnimation(m, BEAST_ANIM_BREAKS_PILLAR, 0, random_int_between(10, 13));
                    d->phase_timer = 0;
                    d->phase = PILLAR_ATTACK_AIMS;
                    break;
                case PILLAR_ATTACK_AIMS:
                    /* reads seq and next_seq together: true unless both are BEAST_ANIM_BREAKS_PILLAR */
                    if ((*(unsigned long *)&m->frame & 0xFFFF0000) != 0x07070000 &&
                        m->next_seq != BEAST_ANIM_BREAKS_PILLAR) {
                        MobyBlendAnimation(m, BEAST_ANIM_BREAKS_PILLAR, 0, random_int_between(10, 13));
                    }
                    if (m->seq == BEAST_ANIM_BREAKS_PILLAR) {
                        if (get_moby_anim_frame(m) >= 9.5f) {
                            moby_point_position(m, 0, &vb);
                            moby_point_position(m, 1, &vc);
                            FastVecAdd(&va, &vb, &vc);
                            FastVecScale(&va, &va, 0.5f);
                            qcopy(&d->attack_start, &va);
                            FastVecSub(&d->attack_dir, &d->mark, &d->attack_start);
                            vec_scale_to_length(&d->attack_dir, &d->attack_dir, frame_scale);
                            d->phase = PILLAR_ATTACK_CHARGES;
                        }
                    }
                    break;
                case PILLAR_ATTACK_CHARGES:
                    if ((*(unsigned long *)&m->frame & 0xFFFF0000) != 0x07070000 &&
                        m->next_seq != BEAST_ANIM_BREAKS_PILLAR) {
                        MobyBlendAnimation(m, BEAST_ANIM_BREAKS_PILLAR, 0, random_int_between(7, 10));
                    }
                    if (fast_dec_timer(&d->phase_timer)) {
                        d->phase_timer = scale_ticks(10);
                        spawn_animated_glow_on_joint_particle((char *)m, 0, 800000.0f, 5.0f);
                        spawn_animated_glow_on_joint_particle((char *)m, 1, 800000.0f, 5.0f);
                    }
                    if (get_moby_anim_frame(m) >= 31.5f) {
                        d->attack_reach = 0.0f;
                        d->phase = PILLAR_ATTACK_GROWS;
                        d->attack_start.i[3] = 0;
                    }
                    break;
                case PILLAR_ATTACK_GROWS: {
                    /* It aims at the pillar, but grows until it is as long as the way to the target on top of it. */
                    float r = vec_distance_xy(&m->pos, &target.body_point);
                    d->attack_reach += frame_scale;
                    if (r <= d->attack_reach)
                        d->phase = PILLAR_ATTACK_FADES;
                    if (fast_dec_timer(&d->phase_timer))
                        d->phase_timer = scale_ticks(20);
                    AddDrawCallback(draw_and_probe_snagglebeast_pillar_attack, m);
                    break;
                }
                case PILLAR_ATTACK_FADES:
                    FastVecSub(&va, &d->attack_end, &d->attack_start);
                    vec_scale_to_length(&va, &va, frame_scale);
                    FastVecAdd(&d->attack_start, &d->attack_start, &va);
                    configure_timed_point_light(m, d, 3, &d->attack_start, scale_ticks(30), 0x800060FF, 0, 10.0f);
                    if (d->phase != PILLAR_ATTACK_STARTS) {
                        if (fast_dec_timer(&d->phase_timer))
                            d->phase = PILLAR_ATTACK_ENDS;
                    }
                    AddDrawCallback(draw_and_probe_snagglebeast_pillar_attack, m);
                    break;
                case PILLAR_ATTACK_ENDS:
                    m->anim_speed = 1.0f;
                    d->phase = 0;
                    d->phase_timer = 0;
                    if (m->next_seq != (rand() & 1)) {
                        int r1 = rand() & 1;
                        int r2 = random_int_between(0, 7);
                        MobyBlendAnimation(m, r1, r2, random_int_between(27, 45));
                    }
                    m->state = SNAGGLEBEAST_WAITS;
                    break;
            }
            break;
        /* When the animation of its death is over it explodes, and the infobot appears. */
        case SNAGGLEBEAST_DIES:
            if (d->hud_element != -1) {
                set_hud_element_flags(d->hud_element, 0);
                d->hud_element = -1;
            }
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                vec_scale_to_length(&d->move, &d->move, 1.0f);
                d->move.f[2] = 1.0f;
                qcopy(&va, &m->pos);
                va.f[2] = d->pit_floor_z + 1.0f;
                spawn_explosion(m, &d->move, &va, 0.0f, 0.0f, 20, 12, 64, 7.0f, 5.0f, 10.0f, 1.0f, -1, 50.0f, 1, 1, -1,
                                0);
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                if (d->reward_moby != -1)
                    infobot_appear(&umbris_mobys[d->reward_moby]);
                m->state = SNAGGLEBEAST_IS_GONE;
                m->pos.z = 20.0f;
            }
            break;
        /* After the animation it breaks the pillar when the hero stands on one, else it waits. */
        case SNAGGLEBEAST_IS_HURT:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (hero_on_pillar) {
                    d->phase = 0;
                    {
                        Hero *g = &g_hero;
                        qcopy(&d->mark, &g->ground_moby->pos);
                    }
                    d->mark.f[2] += 3.0f;
                    m->state = SNAGGLEBEAST_BREAKS_PILLAR;
                } else {
                    m->state = SNAGGLEBEAST_WAITS;
                }
            }
            break;
        /* Not to be seen any more: raises raised_moby to the surface of the pit, then removes itself. */
        case SNAGGLEBEAST_IS_GONE:
            if (d->light_slot != -1)
                release_point_light_slot(d->light_slot);
            if (d->raised_moby == -1 || !(LEVEL_MOBY(d->raised_moby)->pos.z < 34.5f)) {
                DeleteMoby(m);
                return;
            }
            LEVEL_MOBY(d->raised_moby)->pos.z += (PIT_SURFACE_Z - LEVEL_MOBY(d->raised_moby)->pos.z) * 0.1f;
            break;
        case SNAGGLEBEAST_STATE_17:
            break;
    }
    FastVecSub(&d->move, &m->pos, &old_pos);
    if (m->state < SNAGGLEBEAST_DIES)
        add_ground_shadow(m, 2.5f);
    update_timed_point_light_color(d);
}
extern s32 depth_buffer_address MACRO_ADDR;
typedef float SuctionVec[4] __attribute__((aligned(16)));

extern float suction_beam_scroll_phase SDATA(suction_beam_scroll_phase);
extern float suction_beam_row_phase SDATA(suction_beam_row_phase);
extern float suction_beam_row_phase_step SDATA(suction_beam_row_phase_step);
extern short suction_beam_alpha[];

#define SUCTION_POINTS 10
#define SUCTION_CORNERS 20
#define SUCTION_SPARKS 200
#define SUCTION_TEXTURE 21
#define SUCTION_SEGMENT 2.8f /* between two points */

extern SuctionVec suction_beam_rings[][SUCTION_CORNERS];

/* ---- Snagglebeast: the suction beam ----
   A copy of the one of the Suck Cannon (suck_beam_build). */
/* Draws the suction beam: its rings as textured quads between neighbouring rows, each row faded by its level.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l07/gameplay/entities/00312948.c, FUN_L07_00317910. */
void draw_snagglebeast_suction_beam(void) {
    WorldQuad packet;
    float phase;
    float row_phase;
    float end_phase;
    int row;
    int column;
    int k;
    int color;
    float phase_step;
    float column_step;

    packet.tex0 = GetEffectTex(SUCTION_TEXTURE);
    packet.tex1 = GS_TEX1_SMOOTH;
    packet.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    packet.clamp = GS_CLAMP_REPEAT;
    phase = suction_beam_scroll_phase;
    suction_beam_scroll_phase += 0.001f;
    if (suction_beam_scroll_phase > 7.0f)
        suction_beam_scroll_phase -= 7.0f;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(1) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    phase_step = 0.3f;
    phase += phase_step;
    column_step = 0.05f;
    VU1_addGSregister(GS_REG_ZBUF, (depth_buffer_address >> 13) | GS_DEPTH_24_BITS | GS_DEPTH_NOT_WRITTEN);
    for (row = 1; row < SUCTION_POINTS; row++) {
        row_phase = suction_beam_row_phase;
        suction_beam_row_phase += suction_beam_row_phase_step;
        if (suction_beam_row_phase > 7.0f)
            suction_beam_row_phase -= 7.0f;
        for (column = 0; column < SUCTION_CORNERS; column++) {
            qcopy(packet.corner[0], suction_beam_rings[row][column]);
            qcopy(packet.corner[1], suction_beam_rings[row][(column + 1) % SUCTION_CORNERS]);
            qcopy(packet.corner[2], suction_beam_rings[row - 1][column]);
            qcopy(packet.corner[3], suction_beam_rings[row - 1][(column + 1) % SUCTION_CORNERS]);
            end_phase = row_phase + column_step;
            color = suction_beam_alpha[row];
            for (k = 0; k < 2; k++) {
                if (color < 0)
                    color = 0;
                if (color > 64)
                    color = 64;
                color = (color << 24) | 0x404040;
                packet.color[k * 2 + 1] = packet.color[k * 2] = color;
                color = suction_beam_alpha[row - 1];
            }
            if (row == 1) {
                packet.color[3] = 0x20404040;
                packet.color[2] = 0x20404040;
            } else if (row == SUCTION_POINTS - 1) {
                packet.color[1] = 0x404040;
                packet.color[0] = 0x404040;
            }
            packet.uv[0][0] = phase;
            packet.uv[0][1] = row_phase;
            packet.uv[1][0] = phase;
            packet.uv[1][1] = end_phase;
            packet.uv[2][0] = phase - phase_step;
            packet.uv[2][1] = row_phase;
            packet.uv[3][0] = phase - phase_step;
            packet.uv[3][1] = end_phase;
            row_phase = end_phase;
            draw_world_quad(&packet, 0, 0);
        }
        phase += phase_step;
    }
    VU1_addGSregister(GS_REG_ZBUF, (s64)(depth_buffer_address >> 13) | GS_DEPTH_24_BITS);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

typedef int SuctionQword __attribute__((mode(TI)));
typedef union SuctionQuad {
    SuctionQword q;
    float f[4];
} SuctionQuad;

extern int suction_beam_reset_pending SDATA(suction_beam_reset_pending);
extern int suction_beam_sparks_reset_pending SDATA(suction_beam_sparks_reset_pending);
extern int suction_beam_timer SDATA(suction_beam_timer);
extern float suction_beam_wobble_phase SDATA(suction_beam_wobble_phase);
extern float suction_beam_sway_angle MACRO_ADDR;
extern char suction_beam_sway_from[] MACRO_ADDR;
extern char suction_beam_sway_to[] MACRO_ADDR;
extern SuctionVec suction_beam_previous_points[]; /* suction_beam_previous_points[i] is suction_beam_points[i - 1] */
extern SuctionVec suction_beam_points[];
extern SuctionSpark suction_beam_sparks[];

/* Makes a new beam when one is asked for: straight on from the mouth, and not to be seen yet. Forgets the old
 * sparks when that is asked for too.
 * Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l07/gameplay/entities/00312948.c, FUN_L07_00317cb0. */
void build_snagglebeast_suction_beam(char *moby, void *anchor) {
    SuctionVec step;
    SuctionVec up;
    SuctionQuad c;
    SuctionQuad d;
    float r;
    int i;
    int j;
    SuctionQuad *pc;
    SuctionQuad *pd;

    if (suction_beam_reset_pending == 0) {
        return;
    }
    suction_beam_reset_pending = 0;
    vec_scale_to_length(step, &((Moby *)moby)->rot_row0, SUCTION_SEGMENT);
    vec_scale_to_length(up, &((Moby *)moby)->rot_row2, 1.0f);
    qcopy(suction_beam_points, anchor);
    pc = &c;
    pd = &d;
    suction_beam_alpha[0] = 0;
    for (i = 1; i < SUCTION_POINTS; i++) {
        FastVecAdd(suction_beam_points[i], suction_beam_previous_points[i], step);
        suction_beam_alpha[i] = 0;
    }
    clear_vector(suction_beam_sway_from);
    c.q = 0;
    d.q = 0;
    c.f[2] = 0.1f;
    c.f[3] = 1.0f;
    d.f[0] = 1.0f;
    d.f[3] = 1.0f;
    r = random_angle_radians();
    rotate_vector_around_axis(suction_beam_sway_to, pc, pd, r);
    suction_beam_sway_angle = r;
    suction_beam_row_phase_step = 0.006f;
    suction_beam_timer = 0;
    suction_beam_wobble_phase = 0.0f;
    if (suction_beam_sparks_reset_pending != 0) {
        suction_beam_sparks_reset_pending = 0;
        for (j = SUCTION_SPARKS - 1; j >= 0; j--) {
            suction_beam_sparks[j].part = 0;
        }
    }
}
extern SuctionVec suction_beam_points_before_previous[]; /* [i] is suction_beam_points[i - 2] */
extern SuctionVec suction_beam_previous_rings[][SUCTION_CORNERS]; /* [i] is suction_beam_rings[i - 1] */
extern SuctionVec suction_beam_circle[];
extern float suction_beam_turn_speeds[];
extern char hero_pos[];
/* KEPT: g_hero.gravity_dir, reached from hero_pos as in the rest of the function. */
#define HERO_GRAVITY_DIR (hero_pos + 528)
extern void draw_snagglebeast_suction_beam();

/* A frame of the suction beam, from the mouth (joint 4, the end of the tongue) to the hero: each piece swings softly
 * behind the one before, and sparks fly along it. Returns how near the beam comes to the hero. */
float update_snagglebeast_suction_beam(void *moby, void *mouth) {
    SuctionVec hero_middle;
    SuctionVec step; /* the piece before, at full length */
    SuctionVec unused_side;
    SuctionVec sway_a;
    SuctionVec sway_b;
    SuctionVec up;
    /* These also hold other values outside the loop over the pieces. */
    SuctionVec old_piece;
    SuctionVec wanted;
    struct {
        SuctionVec along;
        SuctionVec side;
        SuctionVec up;
    } frame;
    SuctionVec turn_axis;
    SuctionVec piece;
    SuctionVec full_piece;
    SuctionVec work;
    SuctionVec along; /* these three are the axes of a ring */
    SuctionVec side;
    SuctionVec ring_up;
    SuctionVec corner_pos;
    SuctionVec old_side;
    SuctionVec old_way;
    float best;

    best = 1000.0f;
    build_snagglebeast_suction_beam(moby, mouth);
    qcopy(hero_middle, hero_pos);
    hero_middle[2] += 0.6f;
    /* it gets brighter, first at the mouth */
    suction_beam_alpha[0] += 4;
    {
        int n;
        for (n = 1; n < SUCTION_POINTS; n++) {
            suction_beam_alpha[n] = suction_beam_alpha[n - 1] - 32;
        }
    }
    /* the way from the mouth to the hero, which sways: every 60 ticks to a new side */
    FastVecSub(step, hero_pos, mouth);
    step[2] += 0.6f;
    vec_scale_to_length(step, step, SUCTION_SEGMENT);
    FastVecCross(unused_side, step, &((Moby *)moby)->rot_row1);
    vec_scale_to_length(unused_side, unused_side, 1.0f);
    qcopy(suction_beam_points, mouth);
    transform_vector_by_basis(sway_a, suction_beam_sway_from, &((Moby *)moby)->rot_row0);
    FastVecAdd(sway_a, sway_a, step);
    transform_vector_by_basis(sway_b, suction_beam_sway_to, &((Moby *)moby)->rot_row0);
    FastVecAdd(sway_b, sway_b, step);
    {
        float t = (float)suction_beam_timer / IntToFloat(scale_ticks(60));
        suction_beam_timer++;
        step[0] = sway_a[0] + (sway_b[0] - sway_a[0]) * t;
        step[1] = sway_a[1] + (sway_b[1] - sway_a[1]) * t;
        step[2] = sway_a[2] + (sway_b[2] - sway_a[2]) * t;
    }
    if (suction_beam_timer >= scale_ticks(60)) {
        qcopy(suction_beam_sway_from, suction_beam_sway_to);
        vec_scale_to_length(up, &((Moby *)moby)->rot_row0, SUCTION_SEGMENT);
        *(SuctionQword *)old_piece = 0;
        *(SuctionQword *)wanted = 0;
        old_piece[2] = 0.1f;
        old_piece[3] = 1.0f;
        wanted[0] = 1.0f;
        wanted[3] = 1.0f;
        {
            float new_angle = FastAddRots(suction_beam_sway_angle, random_float_between(45.0f, 315.0f) * DEG_TO_RAD);
            rotate_vector_around_axis(suction_beam_sway_to, old_piece, wanted, new_angle);
            suction_beam_sway_angle = new_angle;
        }
        suction_beam_timer = 0;
    }
    suction_beam_wobble_phase = FastAddRots(suction_beam_wobble_phase, 0.1f);
    /* the first ring, a small one at the mouth */
    vec_scale_to_length(up, HERO_GRAVITY_DIR, -1.0f);
    qcopy(frame.up, up);
    FastVecCross(frame.side, step, frame.up);
    vec_scale_to_length(frame.side, frame.side, 1.0f);
    FastVecCross(frame.along, frame.up, frame.side);
    {
        int m;
        for (m = 0; m < SUCTION_CORNERS; m++) {
            FastVecScale(old_piece, suction_beam_circle[m], 0.02f);
            transform_vector_by_basis(old_piece, old_piece, frame.along);
            FastVecAdd(suction_beam_rings[0][m], suction_beam_points[0], old_piece);
        }
    }
    {
        float dot;
        float len;
        float bend;
        float turned;
        float too_far;
        float fi;
        int i;
        for (i = 1; i < SUCTION_POINTS; i++) {
            /* turns this piece softly to the way of the piece before; a bend is at most 18 degrees */
            FastVecSub(old_piece, suction_beam_points[i], suction_beam_previous_points[i]);
            qcopy(wanted, step);
            FastVecCross(turn_axis, wanted, old_piece);
            dot = FastVecDot(old_piece, wanted);
            len = FastVecLength(old_piece);
            bend = DEG(90) - FastArcSin(dot / (len * SUCTION_SEGMENT));
            turned = camera_smooth_angle(&suction_beam_turn_speeds[i], 0.0f, bend, 0.06f, 0.2f, 0.0f);
            too_far = FastSubRots(bend, turned);
            if (absolute_float(too_far) > DEG(18)) {
                turned = FastAddRots(turned, FastSubRots(too_far, DEG(18)));
            }
            rotate_vector_around_axis(piece, old_piece, turn_axis, turned);
            vec_scale_to_length(full_piece, piece, SUCTION_SEGMENT);
            /* a lerp by 1 only copies full_piece, so the limit of 3.9 below is never reached */
            lerp_vector(piece, piece, full_piece, 1.0f);
            {
                float length = FastVecLength(piece);
                if (length > 3.9f) {
                    FastVecScale(piece, piece, 3.9f / length);
                }
            }
            /* the last pieces lag behind more */
            if (i >= 6) {
                lerp_vector(piece, piece, old_piece, (float)i / IntToFloat(SUCTION_POINTS) + 0.0f);
            }
            fi = i;
            FastVecAdd(suction_beam_points[i], suction_beam_previous_points[i], piece);
            {
                float distance = select_segment_point_near_sphere_surface(
                    work, hero_middle, hero_middle, suction_beam_previous_points[i], suction_beam_points[i], 0.0f);
                if (distance < best) {
                    best = distance;
                }
            }
            /* The axes of the ring here. On a steep piece, up comes from the ring before, turned round if needed. */
            qcopy(work, step);
            if (absolute_float(step[2]) > 2.1f) {
                qcopy(ring_up, up);
                FastVecCross(corner_pos, ring_up, step);
                FastVecSub(old_way, suction_beam_points_before_previous[i], suction_beam_previous_points[i]);
                FastVecCross(old_side, ring_up, old_way);
                {
                    float d = FastVecDot(corner_pos, old_side);
                    if (d > 0.0f) {
                        FastVecScale(ring_up, ring_up, -1.0f);
                    }
                }
            } else {
                vec_scale_to_length(ring_up, HERO_GRAVITY_DIR, -1.0f);
            }
            vec_scale_to_length(along, work, 1.0f);
            FastVecCross(side, along, ring_up);
            vec_scale_to_length(side, side, 1.0f);
            FastVecCross(ring_up, side, along);
            qcopy(up, ring_up);
            {
                int m;
                float sc;
                /* each ring is wider than the one before, and a wave goes along them */
                for (m = 0; m < SUCTION_CORNERS; m++) {
                    sc = fi * 0.2f + 0.02f;
                    sc += sc * 0.25f * FastSin(FastAddRots(suction_beam_wobble_phase + fi * 0.7f, 0.0f));
                    FastVecScale(corner_pos, suction_beam_circle[m], sc);
                    transform_vector_by_basis(corner_pos, corner_pos, along);
                    FastVecAdd(suction_beam_rings[i][m], suction_beam_points[i], corner_pos);
                }
            }
            vec_scale_to_length(step, piece, SUCTION_SEGMENT);
        }
    }
    AddDrawCallback(draw_snagglebeast_suction_beam, moby);
    {
        int nspawn;
        int nfly;
        int j;
        float t;
        float len;
        float s;
        float sc;
        int r;
        int corner;
        struct PartBase *p;
        struct PartBase *q;
        int k;
        short lf;
        lf = 200;
        nspawn = 0;
        nfly = 0;
        for (k = 0; k < SUCTION_SPARKS; k++) {
            /* a free place: a new spark starts at the farthest point that is bright, up to 5 a frame */
            if (suction_beam_sparks[k].part == 0 && nspawn < 5) {
                for (j = SUCTION_POINTS - 1; j >= 0; j--) {
                    if (suction_beam_alpha[j] >= 64) {
                        break;
                    }
                }
                if (j > 0) {
                    /* and up to 2 that fly off the beam anywhere */
                    if (j >= 2 && nfly < 2) {
                        r = random_integer_below(SUCTION_CORNERS);
                        s = random_float_between(0.2f, 1.0f);
                        lerp_vector(old_piece, suction_beam_rings[0][r], suction_beam_rings[j][r], s);
                        lerp_vector(turn_axis, suction_beam_points[0], suction_beam_points[j], s);
                        sc = random_float_between(60000.0f, 180000.0f);
                        p = spawn_drifting_glow_particle(old_piece, 0.0f, 1.0f, 1.03f, random_integer_below(5) + 1,
                                                         wanted, sc, 0x404040);
                        if (p != 0) {
                            DriftingGlowData *tail = (DriftingGlowData *)p->data;
                            FastVecSub(piece, old_piece, turn_axis);
                            nfly++;
                            vec_scale_to_length(&tail->vel, piece, 0.01f);
                            tail->vel.f[2] += 0.02f;
                        }
                    }
                    qcopy(old_piece, suction_beam_points[j]);
                    clear_vector(wanted);
                    q = spawn_drifting_glow_particle(old_piece, 0.0f, 1.0f, 1.0f, 6, wanted,
                                                     random_float_between(60000.0f, 180000.0f), 0x7F404040);
                    suction_beam_sparks[k].part = q;
                    if (q != 0) {
                        DriftingGlowData *tail;
                        q->timer = lf;
                        tail = (DriftingGlowData *)q->data;
                        tail->state = GLOW_FADES_OUT_FROM_MAX;
                        nspawn++;
                        tail->max_alpha = 127;
                        tail->max_timer = lf;
                    }
                    suction_beam_sparks[k].point = j;
                    suction_beam_sparks[k].way = 0.0f;
                    suction_beam_sparks[k].turn = 0.0f;
                    suction_beam_sparks[k].corner = random_integer_below(SUCTION_CORNERS);
                    suction_beam_sparks[k].turn_speed = random_float_between(0.1f, 0.8f);
                    suction_beam_sparks[k].speed = random_float_between(0.1f, 0.4f);
                }
            }
            /* moves the spark towards the mouth */
            if (suction_beam_sparks[k].part != 0) {
                FastVecSub(old_piece, suction_beam_previous_points[suction_beam_sparks[k].point],
                           suction_beam_points[suction_beam_sparks[k].point]);
                len = FastVecLength(old_piece);
                suction_beam_sparks[k].way += suction_beam_sparks[k].speed;
                suction_beam_sparks[k].part->timer = lf;
                if (len < suction_beam_sparks[k].way) {
                    if (--suction_beam_sparks[k].point <= 0) {
                        KillPart(suction_beam_sparks[k].part);
                        suction_beam_sparks[k].part = 0;
                    } else {
                        suction_beam_sparks[k].way -= len;
                        FastVecSub(old_piece, suction_beam_previous_points[suction_beam_sparks[k].point],
                                   suction_beam_points[suction_beam_sparks[k].point]);
                        len = FastVecLength(old_piece);
                    }
                }
                if (suction_beam_sparks[k].part != 0) {
                    t = suction_beam_sparks[k].way / len;
                    if (suction_beam_sparks[k].point == 2) {
                        suction_beam_sparks[k].part->timer = 100;
                    } else if (suction_beam_sparks[k].point < 2) {
                        suction_beam_sparks[k].part->timer = truncate_float_to_s32((1.0f - t) * 100.0f);
                        if (suction_beam_sparks[k].part->timer <= 60) {
                            suction_beam_sparks[k].part->timer = 60;
                        }
                    }
                    if (suction_beam_sparks[k].point == 1) {
                        /* the last piece: straight into the mouth */
                        FastVecSub(wanted, mouth, &suction_beam_sparks[k].part->pos);
                        vec_scale_to_length(wanted, wanted, suction_beam_sparks[k].speed);
                        FastVecAdd(&suction_beam_sparks[k].part->pos, &suction_beam_sparks[k].part->pos, wanted);
                        suction_beam_sparks[k].part->size *= frame_scale * -0.050000012f + 1.0f;
                    } else {
                        /* goes round the beam, between two corners of this ring and of the one before */
                        FastVecScale(old_piece, old_piece, t);
                        FastVecAdd(&suction_beam_sparks[k].part->pos, suction_beam_points[suction_beam_sparks[k].point],
                                   old_piece);
                        corner = suction_beam_sparks[k].corner;
                        FastVecSub(wanted, suction_beam_rings[suction_beam_sparks[k].point][corner],
                                   suction_beam_points[suction_beam_sparks[k].point]);
                        FastVecSub(turn_axis, suction_beam_previous_rings[suction_beam_sparks[k].point][corner],
                                   suction_beam_previous_points[suction_beam_sparks[k].point]);
                        interpolate_vector(piece, wanted, turn_axis, t);
                        corner = (corner + SUCTION_CORNERS - 1) % SUCTION_CORNERS;
                        FastVecSub(full_piece, suction_beam_rings[suction_beam_sparks[k].point][corner],
                                   suction_beam_points[suction_beam_sparks[k].point]);
                        FastVecSub(work, suction_beam_previous_rings[suction_beam_sparks[k].point][corner],
                                   suction_beam_previous_points[suction_beam_sparks[k].point]);
                        interpolate_vector(along, full_piece, work, t);
                        interpolate_vector(piece, piece, along, suction_beam_sparks[k].turn);
                        suction_beam_sparks[k].turn += suction_beam_sparks[k].turn_speed;
                        if (suction_beam_sparks[k].turn >= 1.0f) {
                            suction_beam_sparks[k].turn -= 1.0f;
                            suction_beam_sparks[k].corner = corner;
                        }
                        FastVecAdd(&suction_beam_sparks[k].part->pos, &suction_beam_sparks[k].part->pos, piece);
                    }
                }
            }
        }
    }
    return best;
}

/* Ends the beam: lets go of its sparks with a push outwards. */
void stop_snagglebeast_suction_beam(int moby) {
    float a[4];
    float b[4];
    float c[4];
    struct PartBase *part;
    float len;
    int i;

    suction_beam_reset_pending = 1;
    suction_beam_sparks_reset_pending = 1;
    suction_beam_row_phase_step = suction_beam_row_phase_step * 0.5f;
    Moby_PlaySound(SOUND_SUCTION_ENDS, 0, moby);
    for (i = 0; i < SUCTION_SPARKS; i++) {
        part = suction_beam_sparks[i].part;
        if (part != 0) {
            suction_beam_sparks[i].part = 0;
            FastVecSub(a, suction_beam_previous_points[suction_beam_sparks[i].point],
                       suction_beam_points[suction_beam_sparks[i].point]);
            len = FastVecLength(a);
            FastVecScale(a, a, suction_beam_sparks[i].way / len);
            FastVecAdd(b, suction_beam_points[suction_beam_sparks[i].point], a);
            FastVecSub(c, &part->pos, b);
            vec_scale_to_length(c, c, 0.03f);
            FastVecScale(a, a, 0.1f / len);
            FastVecAdd(&((DriftingGlowData *)part->data)->vel, c, a);
            part->timer = 70;
        }
    }
    fade_snagglebeast_suction_beam(moby);
}
extern Vec4 umbris_coll_resolved_pos;
extern Moby *umbris_coll_hit_moby NOT_SDA; /* the moby that the last collision test touched, 0 none */

/* ---- Homing mine ---- */

/* Classes that the mines do not touch; what they are is not known. */
/* No level has these two. The code treats them as mines. */
#define CLASS_867 867
#define CLASS_869 869

/* Moby.state of a homing mine */
enum HomingMineState {
    HOMING_MINE_STARTS = 0,
    HOMING_MINE_WAITS = 1,
    HOMING_MINE_WAKES = 2,
    HOMING_MINE_HOMES = 3,
    HOMING_MINE_STATE_4 = 4 /* does nothing */
};

/* Moby.command of both mines: a short hop when they wake. They already fly at the target during it. */
enum MineBob { MINE_LEVEL = 0, MINE_RISES = 1, MINE_SINKS = 2 };

/* The animations of both mines; 0 is for when they wait */
enum MineAnim { MINE_ANIM_WAKES = 1, MINE_ANIM_FLIES = 2 };

typedef struct HomingMineVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Vec4 home; /* 0x60 */
    f32 speed; /* 0x70 per frame */
    s32 group; /* 0x74 the mobys that wake with it, -1 none */
    s32 timeout; /* 0x78 frames until it explodes */
    s32 bob_timer; /* 0x7C */
} HomingMineVars;

/* Homing mine: spins in place until the hero, a Decoy or a Taunter is near. Then it flies at the hero, or at a nearer
   Decoy, but not at the Taunter, and explodes. */
void HomingMineUpdate(void *moby_) {
    Moby *moby = moby_;
    HomingMineVars *vars;
    float *health;
    TargetLock target;
    HitMessage *hit;
    Vec4 dir;
    HitInfo contact;
    Vec4 probe;
    Vec4 push;
    int touching;
    float speed;
    float turn;
    float new_speed;
    float max_speed;
    int timer;

    if (moby == 0)
        return;
    vars = (HomingMineVars *)moby->pvars;
    if (vars == 0)
        return;

    /* the hero, however far they are, or a Decoy or a Morph-o-Ray chicken that is nearer than 8 */
    FindNearestTargetMoby(moby, 8.0f, &target);
    if (moby->visible && fast_vec_dist(&moby->pos, umbris_camera_pos) < 27.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 21;
    }
    health = &vars->info.health;
    hit = MobyGetHitMessage(moby, HIT_HURTS_MINES_AND_TURRETS, 0);
    ComputeHitResponse(moby, hit, health, 0, &touching, 0, 0, 4);
    if (touching >= HIT_RESULT_HIT && hit != 0 && ((Moby *)hit->source)->oclass != MOBY_CLASS_HOMING_MINE &&
        ((Moby *)hit->source)->oclass != CLASS_869 && ((Moby *)hit->source)->oclass != MOBY_CLASS_MINE_GROUP) {
        clear_vector(dir.f);
        spawn_explosion(moby, &dir, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 1, -1, 0);
        SetDeathBits(moby, 0, -1);
        DeleteMoby(moby);
        return;
    }

    switch (moby->state) {
        case HOMING_MINE_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            qcopy(&vars->home, &moby->pos);
            moby->collision = moby->pclass->collision;
            moby->state = HOMING_MINE_WAITS;
            break;
        case HOMING_MINE_WAITS:
            timer = scale_ticks(600);
            turn = g_frame_time * DEG(360);
            vars->timeout = timer;
            moby->rot.z = FastAddRots(moby->rot.z, turn);
            if ((vars->info.taunter != 0 && vec_distance_xy(&moby->pos, &vars->info.taunter->pos) < 20.0f &&
                 absolute_float(moby->pos.z - vars->info.taunter->pos.z) < 3.0f) ||
                (target.moby != 0 && fast_vec_dist(&moby->pos, &target) < 8.0f)) {
                vars->speed = 0.0f;
                vars->timeout = scale_ticks(600);
                moby->command = MINE_RISES;
                vars->bob_timer = scale_ticks(7);
                moby->state = HOMING_MINE_HOMES; /* no effect: replaced below */
                if (vars->group != -1)
                    set_moby_list_state(vars->group, HOMING_MINE_WAKES);
                moby->state = HOMING_MINE_WAKES;
            }
            break;
        case HOMING_MINE_WAKES:
            if (moby->next_seq != MINE_ANIM_WAKES)
                MobyBlendAnimation(moby, MINE_ANIM_WAKES, 0, 10);
            moby->state = HOMING_MINE_HOMES;
            /* fall through */
        case HOMING_MINE_HOMES:
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->seq == MINE_ANIM_WAKES &&
                moby->next_seq != MINE_ANIM_FLIES) {
                MobyBlendAnimation(moby, MINE_ANIM_FLIES, 0, 10);
            }
            speed = g_frame_time_sq;
            new_speed = vars->speed + speed * 30.0f;
            max_speed = g_frame_time * 6.0f;
            vars->speed = new_speed;
            if (max_speed < new_speed)
                vars->speed = max_speed;
            if (moby->command == MINE_RISES) {
                moby->pos.z += frame_scale * 0.1f;
                if (fast_dec_timer(&vars->bob_timer)) {
                    vars->bob_timer = scale_ticks(7);
                    moby->command = MINE_SINKS;
                }
            } else if (moby->command == MINE_SINKS) {
                moby->pos.z -= frame_scale * 0.1f;
                if (fast_dec_timer(&vars->bob_timer))
                    moby->command = MINE_LEVEL;
            }
            FastVecSub(&dir, &target, &moby->pos);
            vec_scale_to_length(&dir, &dir, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, &dir);
            if (fast_vec_dist(&moby->pos, &vars->home) > 64.0f) { /* goes away without an explosion */
                DeleteMoby(moby);
                return;
            }
            make_hit_descriptor(&contact, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, &dir);
            qcopy(&probe, &moby->pos);
            probe.f[2] += 0.75f;
            if (coll_sphere_mobys(&probe, 0.75f, COLL_BOTH_SIDES, moby, &contact) && umbris_coll_hit_moby != 0 &&
                umbris_coll_hit_moby->oclass != CLASS_867 && umbris_coll_hit_moby->oclass != MOBY_CLASS_HOMING_MINE &&
                umbris_coll_hit_moby->oclass != MOBY_CLASS_MINE_1112 && umbris_coll_hit_moby->oclass != CLASS_869 &&
                umbris_coll_hit_moby->oclass != MOBY_CLASS_MINE_GROUP) {
                spawn_explosion(moby, &dir, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 1, -1, 0);
                DeleteMoby(moby);
                return;
            }
            qcopy(&probe, &moby->pos);
            probe.f[2] += 0.55f;
            if (coll_sphere(&probe, 0.55f, 0, moby)) {
                FastVecSub(&push, &umbris_coll_resolved_pos, &probe);
                FastVecAdd(&moby->pos, &moby->pos, &push);
            }
            if (!fast_dec_timer(&vars->timeout))
                break;
            spawn_explosion(moby, &dir, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 1, -1, 0);
            DeleteMoby(moby);
            return;
        case HOMING_MINE_STATE_4:
            break;
    }
    add_ground_shadow(moby, 0.7f);
}

/* ---- Diving mine ---- */

/* Removes a mine, and tells its group how long to wait before it comes back. */
void mark_mine_for_removal(Moby *moby, MineGroupVars *group_vars) {
    DivingMineVars *vars = (DivingMineVars *)moby->pvars;

    if (group_vars != 0) {
        vars->life_timer = scale_ticks(group_vars->linger_time);
    }
    DeleteMoby(moby);
}

/* Diving mine (MOBY_CLASS_MINE_1112): circles with its group until it sees the hero or a Decoy, or a Taunter is near.
 * Then it dives at the hero or the Decoy, not at the Taunter, and explodes on contact.
 * Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l07/gameplay/entities/00312948.c, FUN_L07_003196e0. */
void diving_mine_update(struct Moby *moby) {
    DivingMineVars *vars;
    MineGroupVars *group_vars;
    TargetLock target;
    HitMessage *hit;
    MobyTargetInfo *info;
    Vec4 dir;
    HitInfo contact;
    Vec4 probe;
    Vec4 push;
    s32 touching;
    f32 pitch;

    if (moby == 0) {
        return;
    }
    vars = (DivingMineVars *)moby->pvars;
    if (vars == 0 || vars->mine_group == 0) {
        return;
    }
    info = &vars->info;
    group_vars = (MineGroupVars *)vars->mine_group->pvars;
    FindNearestTargetMoby(moby, group_vars->view_range, &target);
    if (moby->visible && fast_vec_dist(&moby->pos, umbris_camera_pos) < 27.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 21;
    }
    hit = MobyGetHitMessage(moby, HIT_HURTS_MINES_AND_TURRETS, 0);
    ComputeHitResponse(moby, hit, info, 0, &touching, 0, 0, 4);
    if (touching >= HIT_RESULT_HIT && hit != 0 && ((Moby *)hit->source)->oclass != CLASS_867 &&
        ((Moby *)hit->source)->oclass != MOBY_CLASS_MINE_1112 &&
        ((Moby *)hit->source)->oclass != MOBY_CLASS_MINE_GROUP) {
        spawn_explosion(moby, &vars->velocity, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 1, -1, 0);
        SetDeathBits(moby, 0, -1);
        /* It goes on after the mine is removed, here and below. */
        mark_mine_for_removal(moby, group_vars);
    }
    switch (moby->state) {
        case DIVING_MINE_STARTS:
            if (group_vars == 0) {
                break;
            }
            moby->flags |= MOBY_IS_TARGET;
            clear_vector(&vars->velocity);
            qcopy(&vars->home, &moby->pos);
            moby->rot.y = 0.0f;
            moby->rot.z = fast_atan2(vars->goal.f[0] - moby->pos.x, vars->goal.f[1] - moby->pos.y);
            vars->info.wrench_sound = 0;
            moby->state = DIVING_MINE_CIRCLES;
            moby->command = MINE_LEVEL;
            break;
        case DIVING_MINE_CIRCLES:
            FastVecSub(&vars->velocity, &vars->goal, &moby->pos);
            MobySpringTurn(moby, fast_atan2(vars->goal.f[0] - moby->pos.x, vars->goal.f[1] - moby->pos.y),
                           &vars->turn_speed, g_frame_time_sq * DEG(360), g_frame_time * DEG(180),
                           g_frame_time * DEG(360));
            qcopy(&moby->pos, &vars->goal);
            if ((vars->info.taunter != 0 && vec_distance_xy(&moby->pos, &vars->info.taunter->pos) < 20.0f &&
                 absolute_float(moby->pos.z - vars->info.taunter->pos.z) < 3.0f) ||
                (target.moby != 0 && fast_vec_dist(&moby->pos, &target.pos) < group_vars->view_range &&
                 vec_distance_xy(&moby->pos, &vars->mine_group->pos) > 2.0f &&
                 FastDiffRots(moby->rot.z, fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y)) <
                     group_vars->view_angle * DEG_TO_RAD)) {
                if (moby->next_seq != MINE_ANIM_WAKES) {
                    MobyBlendAnimation(moby, MINE_ANIM_WAKES, 0, 10);
                }
                vars->dive_speed = group_vars->speed * g_frame_time;
                vars->life_timer = scale_ticks(600);
                moby->command = MINE_RISES;
                vars->bob_timer = scale_ticks(7);
                moby->state = DIVING_MINE_DIVES;
            }
            break;
        case DIVING_MINE_DIVES:
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->seq == MINE_ANIM_WAKES &&
                moby->next_seq != MINE_ANIM_FLIES) {
                MobyBlendAnimation(moby, MINE_ANIM_FLIES, 0, 10);
            }
            if (moby->command == MINE_RISES) {
                moby->pos.z += frame_scale * 0.1f;
                if (fast_dec_timer(&vars->bob_timer)) {
                    vars->bob_timer = scale_ticks(7);
                    moby->command = MINE_SINKS;
                }
            } else if (moby->command == MINE_SINKS) {
                moby->pos.z -= frame_scale * 0.1f;
                if (fast_dec_timer(&vars->bob_timer)) {
                    moby->command = MINE_LEVEL;
                }
            }
            MobySpringTurn(moby, fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y),
                           &vars->turn_speed, g_frame_time_sq * DEG(180), g_frame_time * DEG(180),
                           g_frame_time * DEG(360));
            pitch = fast_atan2(vec_distance_xy(&moby->pos, &target.pos), target.pos.f[2] - moby->pos.z);
            moby->rot.y = SpringTurn(moby->rot.y, pitch, &vars->pitch_speed, g_frame_time_sq * DEG(180),
                                     g_frame_time * DEG(180), g_frame_time * DEG(360));
            FastVecSub(&dir, &target.pos, &moby->pos);
            if (moby->command != MINE_LEVEL) {
                dir.f[2] = 0.0f;
            }
            vec_scale_to_length(&dir, &dir, g_frame_time_sq * 30.0f);
            FastVecAdd(&vars->velocity, &vars->velocity, &dir);
            clamp_vec_length(&vars->velocity, &vars->velocity, g_frame_time * 10.0f);
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            if (fast_vec_dist(&moby->pos, &vars->home) > 64.0f) { /* goes away without an explosion */
                mark_mine_for_removal(moby, group_vars);
            }
            make_hit_descriptor(&contact, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, &vars->velocity);
            qcopy(&probe, &moby->pos);
            probe.f[2] += 0.75f;
            if (coll_sphere_mobys(&probe, 0.75f, COLL_BOTH_SIDES, moby, &contact) && umbris_coll_hit_moby != 0 &&
                umbris_coll_hit_moby->oclass != CLASS_867 && umbris_coll_hit_moby->oclass != MOBY_CLASS_HOMING_MINE &&
                umbris_coll_hit_moby->oclass != MOBY_CLASS_MINE_1112 && umbris_coll_hit_moby->oclass != CLASS_869 &&
                umbris_coll_hit_moby->oclass != MOBY_CLASS_MINE_GROUP) {
                spawn_explosion(moby, &vars->velocity, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 1,
                                -1, 0);
                mark_mine_for_removal(moby, group_vars);
            }
            qcopy(&probe, &moby->pos);
            probe.f[2] += 0.55f;
            if (coll_sphere(&probe, 0.55f, 0, moby)) {
                FastVecSub(&push, &umbris_coll_resolved_pos, &probe);
                FastVecAdd(&moby->pos, &moby->pos, &push);
            }
            /* BUG: never true. The time is set to 600 ticks at the dive, but nothing counts it down in a live mine. */
            if (vars->life_timer == 0) {
                mark_mine_for_removal(moby, group_vars);
            }
            break;
        case DIVING_MINE_EXPLODES:
            spawn_explosion(moby, &vars->velocity, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 1, -1,
                            0);
            mark_mine_for_removal(moby, group_vars);
            break;
        case DIVING_MINE_STATE_4:
            break;
    }
    add_ground_shadow(moby, 0.7f);
}
/* ---- Pillar ---- */

#define CLASS_1045 1045 /* could break a pillar too, but no level has this class */

typedef struct PillarVars {
    s32 shards; /* 0x00 */
    Vec3f size; /* 0x04 */
} PillarVars;

extern struct Moby *spawn_debris_moby(void *, void *, s32, f32, s32, f32, f32, f32, s32);

/* Pillar of the boss arena: breaks into rocks when the Snagglebeast hits it with its pillar attack.
 * Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l07/gameplay/entities/00312948.c, FUN_L07_00319f48. */
void BreakablePropUpdate(struct Moby *m) {
    PillarVars *v = (PillarVars *)m->pvars;
    HitMessage *hit;
    Vec4f ext, p, vel;
    f32 scale;
    s32 cls;
    s32 i;

    hit = MobyGetHitMessage(m, HIT_BREAKS_PILLAR, 0);
    if (hit != 0 && hit->source != 0 &&
        ((((Moby *)hit->source)->oclass == CLASS_1045 && ((Moby *)hit->source)->state == 8) ||
         (((Moby *)hit->source)->oclass == MOBY_CLASS_SNAGGLEBEAST &&
          ((Moby *)hit->source)->state == SNAGGLEBEAST_BREAKS_PILLAR)) &&
        hit->damage == PILLAR_DAMAGE) {
        ext.x = v->size.x;
        ext.y = v->size.y;
        ext.z = v->size.z;
        transform_vector_by_basis(&ext, &ext, &m->rot_row0);
        for (i = 0; i < v->shards; i++) {
            p.x = random_float_between(-ext.x, ext.x) * 0.5f;
            p.y = random_float_between(-ext.y, ext.y) * 0.5f;
            p.z = random_float_between(1.5f, ext.z);
            FastVecAdd(&p, &p, &m->pos);
            random_vector(&vel, g_frame_time * 5.0f, g_frame_time * 10.0f);
            if (vel.z < 0.0f)
                vel.z = -vel.z;
            if (vel.z < g_frame_time + g_frame_time)
                vel.z = vel.z + (g_frame_time + g_frame_time);
            cls = i % 3 + MOBY_CLASS_ROCK_PIECE_696;
            scale = random_float_between(0.41f, 0.5f);
            spawn_debris_moby(&p, &vel, cls, scale, random_int_between(50, 80), 1.0f, 1.0f, 0.75f, 0);
        }
        spawn_explosion(m, &hit->push, hit, 3.0f, 1.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, 0, 15.0f, 1, 1, -1, 0);
        DeleteMoby(m);
        return;
    }
    m->hit_slot = MOBY_NO_HIT;
}
/* ---- Machine-gun turret ---- */

/* Moby.state of the machine-gun turret */
enum TurretState {
    TURRET_STARTS = 0,
    TURRET_FIRES = 1,
    TURRET_IS_HIT = 2, /* spins */
    TURRET_SINKS = 3,
    TURRET_RISES = 4,
    TURRET_STATE_5 = 5 /* does nothing */
};

enum TurretAnim {
    TURRET_ANIM_FIRES = 1,
    TURRET_ANIM_HIT = 2,
    TURRET_ANIM_RISES = 3,
    TURRET_ANIM_DOWN = 4 /* while it spins after the hit, and in the ground */
};

/* The sounds of its moby class */
enum TurretSound { TURRET_SOUND_SHOT = 0, TURRET_SOUND_HIT = 1, TURRET_SOUND_RISES = 2 };

/* Moby.command of a turret that fires. It does a step every 6 ticks, less often when the hero is far. */
enum TurretFire { TURRET_IN_BURST = 0, TURRET_PAUSES = 1 };

typedef struct MachinegunTurretVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    s32 from_moby; /* 0x70 it turns between these two mobys, -1 none */
    s32 to_moby; /* 0x74 */
    f32 speed; /* 0x78 degrees per second */
    s16 timer; /* 0x7C */
    s16 turns_back; /* 0x7E */
    f32 start; /* 0x80 yaw to from_moby */
    f32 end; /* 0x84 */
    f32 angle; /* 0x88 from start */
    f32 range; /* 0x8C */
    f32 height; /* 0x90 Moby.pos.z when it is up */
    s32 burst; /* 0x94 steps of a burst; it fires on every second one */
    s32 pause; /* 0x98 steps without fire after a burst; 0: no bursts, it fires on every step */
    s16 shot; /* 0x9C steps left of the burst or the pause */
    u8 shot_kind; /* 0x9E */
} MachinegunTurretVars;

/* Machine-gun turret: turns to and fro between two marker mobys and fires. After a hit it sinks for three seconds and
   comes up again; nothing destroys it. */
void machinegun_turret_update_l07(Moby *moby) {
    float pos[4];
    float vel[4];
    int result;
    MachinegunTurretVars *data;
    MobyTargetInfo *info;

    if (moby == 0) {
        return;
    }
    data = (MachinegunTurretVars *)moby->pvars;
    if (data == 0) {
        return;
    }
    info = &data->info;
    ComputeHitResponse(moby, MobyGetHitMessage(moby, HIT_HURTS_MINES_AND_TURRETS, 0), info, 0, &result, 0, 0, 4);
    if (moby->state < TURRET_IS_HIT && result >= HIT_RESULT_HIT) {
        Moby_PlaySound(TURRET_SOUND_HIT, 0, moby);
        SetDeathBits(moby, 0, -1);
        moby->flags &= ~MOBY_IS_TARGET;
        data->color_fade.color[0] = 250;
        data->info.hurt_timer = scale_ticks(60);
        StartColorFade(moby, &data->color_fade);
        data->timer = scale_ticks(60);
        if (moby->next_seq != TURRET_ANIM_HIT) {
            MobyBlendAnimation(moby, TURRET_ANIM_HIT, 0, 5);
        }
        moby->state = TURRET_IS_HIT;
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &data->color_fade);

    switch (moby->state) {
        case TURRET_STARTS:
            if (data->from_moby != -1) {
                float a = fast_atan2(umbris_mobys[data->from_moby].pos.x - moby->pos.x,
                                     umbris_mobys[data->from_moby].pos.y - moby->pos.y);
                data->start = a;
                if (a < 0.0f) {
                    data->start = a + DEG(360);
                }
            }
            if (data->to_moby != -1) {
                float b = fast_atan2(umbris_mobys[data->to_moby].pos.x - moby->pos.x,
                                     umbris_mobys[data->to_moby].pos.y - moby->pos.y);
                data->end = b;
                if (b < 0.0f) {
                    data->end = b + DEG(360);
                }
                if (data->end < data->start) {
                    data->end = data->end + DEG(360);
                }
            } else {
                data->end = data->start + DEG(360);
            }
            {
                float st = data->start;
                data->angle = 0.0f;
                data->range = data->end - st;
                moby->rot.z = normalize_angle(st);
            }
            data->height = moby->pos.z;
            data->info.wrench_sound = 0;
            moby->command = TURRET_IN_BURST;
            data->shot = data->burst;
            if (moby->next_seq != TURRET_ANIM_FIRES) {
                MobyBlendAnimation(moby, TURRET_ANIM_FIRES, 0, 0);
            }
            moby->state = TURRET_FIRES;
            break;

        case TURRET_FIRES:
            if (moby->seq != TURRET_ANIM_FIRES && (moby->anim_flags & MOBY_ANIM_LOOPED) &&
                moby->next_seq != TURRET_ANIM_FIRES) {
                MobyBlendAnimation(moby, TURRET_ANIM_FIRES, 0, 1);
            }
            if (data->turns_back != 0) {
                float a = data->angle - data->speed * DEG_TO_RAD * g_frame_time;
                data->angle = a;
                if (a < 0.0f) {
                    data->angle = 0.0f;
                    data->turns_back = 0;
                }
            } else {
                float a = data->angle + data->speed * DEG_TO_RAD * g_frame_time;
                data->angle = a;
                if (data->range < a) {
                    data->angle = data->range;
                    data->turns_back = 1;
                }
            }
            moby->rot.z = normalize_angle(data->start + data->angle);
            if (FastDecTimer(&data->timer) == 0) {
                break;
            }
            if (moby->command == TURRET_IN_BURST) {
                if (data->pause == 0 || (data->shot & 1) != 0) {
                    moby_point_position(moby, 0, pos);
                    vel[0] = FastCos(moby->rot.z) * (g_frame_time * 15.0f);
                    vel[1] = FastSin(moby->rot.z) * (g_frame_time * 15.0f);
                    vel[2] = 0.0f;
                    Moby_PlaySound(TURRET_SOUND_SHOT, 0, moby);
                    spawn_machinegun_turret_projectile(pos, vel, moby, data->shot_kind);
                }
                if (data->pause != 0) {
                    if (FastDecTimer(&data->shot)) {
                        moby->command = TURRET_PAUSES;
                        data->shot = data->pause;
                    }
                } else {
                    data->shot = data->shot ^ 1; /* no effect: without a pause it always fires */
                }
            } else if (FastDecTimer(&data->shot)) {
                moby->command = TURRET_IN_BURST;
                data->shot = data->burst;
            }
            data->timer = scale_ticks(6);
            {
                float dist = vec_distance_xy(&moby->pos, hero_pos);
                if (55.0f < dist || (35.0f < dist && moby->visible == 0)) {
                    if (80.0f < dist) {
                        data->timer = data->timer * 3;
                        /* BUG: never true, 80 is tested first. */
                    } else if (120.0f < dist) {
                        data->timer = data->timer * 4;
                    } else {
                        data->timer = data->timer * 2;
                    }
                }
            }
            break;

        case TURRET_IS_HIT:
            if (moby->seq != TURRET_ANIM_DOWN && (moby->anim_flags & MOBY_ANIM_LOOPED) &&
                moby->next_seq != TURRET_ANIM_DOWN) {
                MobyBlendAnimation(moby, TURRET_ANIM_DOWN, 0, 1);
            }
            moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * DEG(720));
            if (FastDecTimer(&data->timer) == 0) {
                break;
            }
            data->timer = scale_ticks(180);
            moby->state = TURRET_SINKS;
            break;

        case TURRET_SINKS:
            if (moby->seq != TURRET_ANIM_DOWN && (moby->anim_flags & MOBY_ANIM_LOOPED) &&
                moby->next_seq != TURRET_ANIM_DOWN) {
                MobyBlendAnimation(moby, TURRET_ANIM_DOWN, 0, 0);
            }
            {
                float low = data->height - 0.7f;
                float z = moby->pos.z;
                if (low < z) {
                    moby->pos.z = z - g_frame_time * 5.0f;
                } else {
                    moby->pos.z = low;
                }
            }
            {
                float diff = FastDiffRots(moby->rot.z, normalize_angle(data->start + data->angle));
                float turn = g_frame_time * DEG(720);
                if (turn < diff) {
                    moby->rot.z = FastAddRots(moby->rot.z, turn);
                } else {
                    moby->rot.z = normalize_angle(data->start + data->angle);
                }
            }
            if (FastDecTimer(&data->timer) == 0) {
                break;
            }
            Moby_PlaySound(TURRET_SOUND_RISES, 0, moby);
            if (moby->next_seq != TURRET_ANIM_RISES) {
                MobyBlendAnimation(moby, TURRET_ANIM_RISES, 0, 5);
            }
            moby->state = TURRET_RISES;
            break;

        case TURRET_RISES: {
            float top = data->height;
            float z = moby->pos.z;
            if (z < top) {
                moby->pos.z = z + g_frame_time * 5.0f;
                break;
            }
            moby->pos.z = top;
            moby->flags |= MOBY_IS_TARGET;
            if (moby->next_seq != TURRET_ANIM_FIRES) {
                MobyBlendAnimation(moby, TURRET_ANIM_FIRES, 0, 5);
            }
            moby->state = TURRET_FIRES;
            break;
        }
        case TURRET_STATE_5:
            break;
    }
}
