/* Objects of level 03 (Kerwan): the mine layers and their mines, the taxis and the lift, the sign of the Robo Shack,
   the homing rockets, the moving ramps, the people who talk (Helga, Big Al, Robot Qwark), the hints of the Helpdesk,
   the effects of the scenes, the lampposts and one camera. See docs/game/kerwan.md.
   Starts at 0x002CB280 (was vendor_002CB280.c). */
#include "common.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "enums/hero_state.h"
#include "enums/hud_icon.h"
#include "enums/item_id.h"
#include "enums/moby_class.h"
#include "enums/text_id.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/dialog.h"
#include "structs/flash_light.h"
#include "structs/help.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/hud.h"
#include "structs/item_def.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/map.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/pad.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/vector.h"
#include "structs/voice.h"
#include "callees.h"
#include "include_asm.h"
#include "data/level_03.h"
#include "asm_functions/executable.h"
#include "asm_functions/level_03.h"
#include "asm_functions/shared_levels.h"
#include "game/audio/sound.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/system/memcard.h"
#include "game/system/stub.h"
#include "game/ui/hud.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/helicopter_gunship_and_spawners.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_context_table.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/radial_particle_burst.h"
#include "overlays/shared/shot_tracking.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/twin_names.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"

extern char gSkillPoints[];
extern Hero g_hero;
extern char item_available[];
extern char voice_pool[];
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;

/* What falls this low is gone. */
#define KERWAN_BOTTOM 5.0f

/* ---- Mine layer ---- */

/* Vars of the mine layer. The level gives the path. */
typedef struct MineLayerVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    MobyWalk walk; /* 0x0D0 */
    PathWalk patrol; /* 0x120 state is 1 on its way along the path and -1 back */
    f32 unk_140[4]; /* 0x140 0.02, 0.01, 0.035, 0 in all, as behind the PathWalk of other mobys; nothing reads them */
    f32 turn_velocity; /* 0x150 */
    s16 throw_timer; /* 0x154 frames until the next mines */
    s16 patrol_timer; /* 0x156 it neither stops nor turns back while it runs */
    s32 unk_158; /* 0x158 3 in all; nothing reads it */
    s32 taunt_timer; /* 0x15C it sees further while it runs */
    Manip big_head; /* 0x160 of the cheat */
} MineLayerVars;

enum MineLayerState {
    MINE_LAYER_STARTS = 0,
    MINE_LAYER_WAITS = 1, /* turns to its target */
    MINE_LAYER_SETS_OFF = 2, /* one animation */
    MINE_LAYER_PATROLS = 3, /* walks its path and throws mines */
    MINE_LAYER_IS_HIT = 4,
    MINE_LAYER_DIES = 5
};

#define MINE_LAYER_MINES 2 /* to each side, and one in the middle */

extern s32 kerwan_mine_layer_fire_ticks SDATA(kerwan_mine_layer_fire_ticks); /* 300 */
extern f32 kerwan_mine_layer_patrol_anim_speed SDATA(kerwan_mine_layer_patrol_anim_speed); /* 1.0 */
extern f32 kerwan_mine_layer_scale_factor SDATA(kerwan_mine_layer_scale_factor); /* 1.0 */
extern f32 kerwan_mine_layer_mine_forward_speed SDATA(kerwan_mine_layer_mine_forward_speed); /* 2.0 to the side */
extern f32 kerwan_mine_layer_mine_up_speed SDATA(kerwan_mine_layer_mine_up_speed); /* 6.0 */

extern void apply_big_head_cheat_v(struct Moby *, int, void *, f32) __asm__("func_L00_00264B40");
extern void MobySpringTurn_v(f32, f32, f32, f32, struct Moby *, void *) __asm__("func_L00_002592B0");
void handle_mine_layer_damage(struct Moby *m);
Moby *spawn_mine_layer_projectile(Moby *parent, void *pos, float *launch_velocity);

/* The mine layer bursts and is gone for good. Ends the function. */
#define BURST_MINE_LAYER(m, vars, place)                                                                            \
    qcopy(place, &(m)->pos);                                                                                        \
    place[2] += 0.5f;                                                                                               \
    spawn_explosion(m, &(vars)->info.velocity, place, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1, \
                    -1, 0);                                                                                         \
    SetDeathBits(m, 0, -1);                                                                                         \
    DeleteMoby(m);                                                                                                  \
    return;

/* Animations (Moby.seq). */
#define MINE_LAYER_ANIM_WAITS 0
#define MINE_LAYER_ANIM_SETS_OFF 1
#define MINE_LAYER_ANIM_PATROLS 2

/* Mine layer: waits at the start of its path until its target comes near, then walks round the path and throws five
   mines to its sides every five seconds.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002c9eb8. */
void mine_layer_update(struct Moby *m) {
    MineLayerVars *vars = (MineLayerVars *)m->pvars;
    PathWalk *patrol;
    LevelPath *path;
    float sight;
    TargetLock target;
    float place[4];
    float velocity[4];
    float along[4]; /* a little of the velocity forward or back */
    float side; /* also a distance */
    float ground;
    s32 point;
    s32 i;

    FindNearestTargetMoby(m, &target, 100.0f);
    sight = 14.0f;
    apply_big_head_cheat_v(m, 0, &vars->big_head, 4.5f);
    handle_mine_layer_damage(m);
    if (vars->info.taunter) {
        vars->info.taunter = 0;
        vars->taunt_timer = scale_ticks(240);
    }
    if (!fast_dec_timer(&vars->taunt_timer)) {
        sight = 28.0f;
    }
    switch (m->state) {
        case MINE_LAYER_STARTS:
            MoveCtl_Init(&vars->walk);
            vars->walk.turn_accel = g_frame_time_sq * DEG(360);
            vars->walk.turn_max = g_frame_time * DEG(360);
            vars->walk.turn_damping = g_frame_time_sq * DEG(1080);
            vars->walk.max_speed = g_frame_time * 5.0f;
            vars->info.look_range = 8;
            vars->info.look_height = 8;
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->info.health = 2.0f;
            vars->info.max_health = 2;
            vars->info.weight = 1;
            vars->info.wrench_sound = 0;
            path = kerwan_paths[vars->patrol.path_number];
            vars->patrol.path = path;
            qcopy(&m->pos, &path->points[0]);
            vars->patrol.point = 1;
            m->scale *= kerwan_mine_layer_scale_factor;
            m->state = MINE_LAYER_WAITS;
            if (m->next_seq != MINE_LAYER_ANIM_WAITS) {
                MobyBlendAnimation(m, MINE_LAYER_ANIM_WAITS, 0, 0);
            }
            break;
        case MINE_LAYER_WAITS:
            MobySpringTurn_v(fast_atan2(target.pos.f[0] - m->pos.x, target.pos.f[1] - m->pos.y), 0.01f, 0.3f, 0.1f, m,
                             &vars->turn_velocity);
            if (vec_distance_xy(&m->pos, &target.pos) < sight && absolute_float(target.pos.f[2] - m->pos.z) < 4.0f) {
                m->state = MINE_LAYER_SETS_OFF;
                if (m->next_seq != MINE_LAYER_ANIM_SETS_OFF) {
                    MobyBlendAnimation(m, MINE_LAYER_ANIM_SETS_OFF, 0, scale_ticks(10));
                }
            }
            break;
        case MINE_LAYER_SETS_OFF:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = MINE_LAYER_PATROLS;
                vars->patrol_timer = scale_ticks(120);
                if (m->next_seq != MINE_LAYER_ANIM_PATROLS) {
                    MobyBlendAnimation(m, MINE_LAYER_ANIM_PATROLS, 0, scale_ticks(10));
                }
                m->anim_speed = kerwan_mine_layer_patrol_anim_speed;
                vars->throw_timer = scale_ticks(120);
            }
            break;
        case MINE_LAYER_PATROLS:
            patrol = &vars->patrol;
            point = patrol->point;
            walk_moby_to_place(m, &vars->walk, &patrol->path->points[point], &vars->info.velocity);
            m->anim_speed = kerwan_mine_layer_patrol_anim_speed;
            FastDecTimer(&vars->patrol_timer);
            if (fast_vec_dist(&m->pos, &patrol->path->points[point]) < 1.0f) {
                if (vars->patrol_timer == 0 && vec_distance_xy(&m->pos, &target.pos) > 25.0f) {
                    m->state = MINE_LAYER_WAITS;
                    if (m->next_seq != MINE_LAYER_ANIM_WAITS) {
                        MobyBlendAnimation(m, MINE_LAYER_ANIM_WAITS, 0, scale_ticks(10));
                    }
                } else {
                    point = (patrol->point + patrol->path->count + patrol->state) % patrol->path->count;
                    if (vars->patrol_timer == 0) {
                        /* The target is nearer to the next point: it turns back, away from it. */
                        side = vec_distance_xy(&target.pos, &patrol->path->points[point]);
                        if (side < vec_distance_xy(&m->pos, &patrol->path->points[point])) {
                            patrol->state *= -1;
                            vars->patrol_timer = scale_ticks(120);
                        }
                    }
                    patrol->point = (patrol->point + patrol->path->count + patrol->state) % patrol->path->count;
                }
            }
            if (FastDecTimer(&vars->throw_timer)) {
                vars->throw_timer = scale_ticks(kerwan_mine_layer_fire_ticks);
                qcopy(place, &m->pos);
                place[2] += 2.0f;
                Sound_PlayClassSound(1, 0, m, MOBY_CLASS_MINE_LAYER_MINE);
                for (i = -MINE_LAYER_MINES; i < MINE_LAYER_MINES + 1; i++) {
                    side = IntToFloat(i) * random_float_between(0.9f, 1.1f);
                    vec_set_length_xy(place, &m->rot_row1, (float)i * 0.5f);
                    FastVecAdd(place, place, &m->pos);
                    place[2] += 2.0f;
                    vec_set_length_xy(along, &m->rot_row0, random_float_between(-1.0f, 1.0f) * g_frame_time);
                    vec_set_length_xy(velocity, &m->rot_row1, kerwan_mine_layer_mine_forward_speed * g_frame_time);
                    FastVecScale(velocity, velocity, side);
                    FastVecAdd(velocity, velocity, along);
                    velocity[2] = kerwan_mine_layer_mine_up_speed * g_frame_time * random_float_between(0.9f, 1.1f);
                    spawn_mine_layer_projectile(m, place, velocity);
                }
            }
            break;
        case MINE_LAYER_IS_HIT:
            if (step_moby_motion(m, &vars->knock) & (KNOCK_NEVER | KNOCK_ANIM_ENDED)) {
                if (m->next_seq != MINE_LAYER_ANIM_WAITS) {
                    MobyBlendAnimation(m, MINE_LAYER_ANIM_WAITS, 0, scale_ticks(10));
                }
                m->state = MINE_LAYER_WAITS;
            } else if (m->pos.z < KERWAN_BOTTOM) {
                BURST_MINE_LAYER(m, vars, place)
            }
            break;
        case MINE_LAYER_DIES:
            if ((step_moby_motion(m, &vars->knock) & (KNOCK_NEVER | KNOCK_ANIM_ENDED)) || m->pos.z < KERWAN_BOTTOM) {
                BURST_MINE_LAYER(m, vars, place)
            }
            break;
    }
    /* It falls. The ground is looked for from 2 above where it would be. */
    if (m->state < MINE_LAYER_IS_HIT) {
        vars->walk.fall_speed += g_frame_time_sq * 9.8f;
        m->pos.z -= vars->walk.fall_speed - 2.0f;
        ground = probe_ground_height(&m->pos, 0, 0.5f);
        m->pos.z -= 2.0f;
        if (m->pos.z < ground) {
            m->pos.z = ground;
            vars->walk.fall_speed = 0.0f;
        } else if (m->pos.z < KERWAN_BOTTOM) {
            BURST_MINE_LAYER(m, vars, place)
        }
    }
    if (m->visible != 0 && fast_vec_dist(&m->pos, kerwan_camera_pos) < 32.0f) {
        set_ground_height_band(m);
    }
}

/* How a hit throws the mine layer: gravity, then how far and how high (set_knockback_arc). */
extern f32 mine_layer_kill_gravity SDATA(mine_layer_kill_gravity); /* 60, gravity */
extern f32 mine_layer_hit_gravity SDATA(mine_layer_hit_gravity); /* 70, gravity */
extern f32 mine_layer_hit_distance SDATA(mine_layer_hit_distance); /* 2.5 far */
extern f32 mine_layer_hit_height SDATA(mine_layer_hit_height); /* 1.5 high */
extern f32 mine_layer_kill_distance SDATA(mine_layer_kill_distance); /* 6 far */
extern f32 mine_layer_kill_height SDATA(mine_layer_kill_height); /* 2.5 high */

extern void InitKnockback_r(f32, struct Moby *, void *, s32, s32, s32) __asm__("func_L00_0025D5B0");

#define YAW_FROM_HERO(m) fast_atan2((m)->pos.x - g_hero.motion.pos.f[0], (m)->pos.y - g_hero.motion.pos.f[1])

/* Throws the mine layer away from the hero with one animation, which is at `top` at the highest point and at `land`
   when it lands. */
#define THROW_MINE_LAYER(m, vars, fall, far, high, anim, top, land)               \
    (vars)->knock.gravity = (fall) * g_frame_time_sq;                             \
    set_knockback_arc(&(vars)->knock, far, high);                                 \
    (vars)->knock.unk_3D = 0;                                                     \
    (vars)->knock.flags = 9;                                                      \
    push = *(Vec4 *)&hit->push;                                                   \
    split_hit_push(&push, &yaw, &(vars)->knock.speed, &(vars)->knock.rise_speed); \
    InitKnockback_r(YAW_FROM_HERO(m), m, &(vars)->knock, anim, 1, 0);             \
    (vars)->knock.top_anim_time = top;                                            \
    (vars)->knock.land_anim_time = land;

/* A hit on the mine layer: it loses health, flashes and flies away from the hero.
   BUG: it works out from which side the hit came (also that of a push), but always flies away from the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002ca808. */
void handle_mine_layer_damage(struct Moby *m) {
    MineLayerVars *vars = (MineLayerVars *)m->pvars;
    HitMessage *hit;
    Vec4 push;
    s32 result;
    f32 damage;
    f32 yaw;
    s32 response;

    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && m->state != MINE_LAYER_DIES) {
        if (hit->source != 0) {
            if ((Moby *)hit->source != g_hero.items[0].moby) {
                yaw = fast_atan2(m->pos.x - ((Moby *)hit->source)->pos.x, m->pos.y - ((Moby *)hit->source)->pos.y);
            } else {
                yaw = YAW_FROM_HERO(m);
            }
        } else {
            yaw = YAW_FROM_HERO(m);
        }
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        switch (response) {
            case HIT_THROWS:
            case HIT_DROPS:
                THROW_MINE_LAYER(m, vars, mine_layer_hit_gravity, mine_layer_hit_distance, mine_layer_hit_height, 3,
                                 5.0f, 10.0f)
                m->state = MINE_LAYER_IS_HIT;
                break;
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
                THROW_MINE_LAYER(m, vars, mine_layer_hit_gravity, mine_layer_hit_distance, mine_layer_hit_height, 4,
                                 7.5f, 15.0f)
                m->state = MINE_LAYER_IS_HIT;
                break;
            case HIT_KILLS:
                THROW_MINE_LAYER(m, vars, mine_layer_kill_gravity, mine_layer_kill_distance, mine_layer_kill_height, 5,
                                 8.0f, 15.0f)
                m->flags &= ~MOBY_IS_TARGET;
                vars->fade.color[0] = 250;
                m->state = MINE_LAYER_DIES;
                break;
        }
        StartColorFade(m, &vars->fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->fade);
}

/* ---- Mine of the mine layer ---- */

typedef struct LayerMineVars {
    Knockback knock; /* 0x00 how it flies after it is thrown */
    s32 unk_60; /* 0x60 set to 0 each frame; nothing here reads it */
    s32 arm_timer; /* 0x64 frames after it landed until its mine layer can set it off or call it back */
    struct Moby *layer; /* 0x68 the mine layer that threw it */
    s32 age; /* 0x6C frames since then */
} LayerMineVars;

/* Moby.state */
enum LayerMineState {
    LAYER_MINE_STATE_0 = 0, /* nothing sets it; the mine only grows older */
    LAYER_MINE_FLIES = 1,
    LAYER_MINE_GOES_BACK = 2, /* to the mine layer, who has come near */
    LAYER_MINE_LIES = 3,
    LAYER_MINE_BURSTS = 4,
    LAYER_MINE_SHRINKS = 5 /* it is too old */
};

/* How much an explosion shakes the picture; `far` is for a distance of 20 and more. As in
   src/overlays/shared/mine_bomb_and_debris.c. */
#define BLAST_SHAKE(distance, far) ((distance) < 20.0f ? 0.4f - (distance) * 0.0175f : (far))

extern FlashLight kerwan_mine_flash;
extern struct Moby *kerwan_coll_sphere_moby_hits[];
extern CameraSystem l03_camera;
extern char kerwan_thrown_mine_list[];
extern float frame_scale MACRO_ADDR;
extern s32 truncate_float_to_s32(f32);

/* KEPT: these names for DeleteMoby, coll_sphere_mobys, Moby_PlaySound and FastTweenColor: with other arguments, or with
   the float in another place, the code is different. */
extern s32 fast_dec_timer_r2(s32 *) __asm__("func_001F9908");
extern void Moby_PlaySound_r(int, int, struct Moby *) __asm__("func_0022ED80");
extern int coll_sphere_mobys_v(void *, int, struct Moby *, void *, f32) __asm__("func_L00_001F2BE8");
/* The level's own function that only calls FastTweenColor. (Each level keeps such small functions apart; in the
   listing they all have the name of the first one.) */
extern int blend_color_l03(int color, int to, f32 part) __asm__("func_L00_00237B70");

void handle_mine_hit(Moby *mine);

/* Mine of a mine layer. It goes off when the hero steps on it, when something that can be hit comes near, and when it
   is hit itself. When the mine layer that threw it comes near it flies back to it, and after one minute it goes away
   if the mine layer is dead, else after one and a half. The burst looks like the one of the Mine Glove
   (src/overlays/shared/mine_bomb_and_debris.c).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002cbea8. */
void mine_layer_mine_update(struct Moby *m) {
    FlashLight flash = kerwan_mine_flash;
    float work[4] __attribute__((aligned(16))); /* the way to the layer, the place of the burst, the fastest debris */
    LayerMineVars *vars = (LayerMineVars *)m->pvars;
    struct Moby *layer;
    float distance;
    int count;
    int i;
    int k;

    handle_mine_hit(m);
    vars->unk_60 = 0;
    vars->age++;
    switch (m->state) {
        case LAYER_MINE_STATE_0:
            break;
        case LAYER_MINE_FLIES:
            if (step_moby_motion(m, &vars->knock) & KNOCK_HIT_GROUND) {
                m->state = LAYER_MINE_LIES;
                if (m->next_seq != 1) {
                    MobyBlendAnimation(m, 1, 0, scale_ticks(10));
                }
                vars->arm_timer = scale_ticks(60);
            } else if (m->pos.z < KERWAN_BOTTOM) {
                DeleteMoby(m);
                return;
            }
            break;
        case LAYER_MINE_GOES_BACK:
            FastVecSub(work, &vars->layer->pos, &m->pos);
            if (FastVecLength(work) < 0.25f) {
                DeleteMoby(m);
                return;
            }
            vec_scale_to_length(work, work, g_frame_time * 14.0f);
            work[2] += g_frame_time * 4.0f;
            FastVecAdd(&m->pos, &m->pos, work);
            break;
        case LAYER_MINE_LIES:
            fast_dec_timer_r2(&vars->arm_timer);
            layer = vars->layer;
            if (layer != 0 && layer->state != MOBY_FREE && layer->state != MOBY_DELETED &&
                vec_distance_xy(&m->pos, &layer->pos) < 3.0f && vars->arm_timer == 0) {
                m->state = LAYER_MINE_GOES_BACK;
                Moby_PlaySound_r(2, 0, m);
            }
            if (scale_ticks(3600) < vars->age &&
                (vars->layer == 0 || vars->layer->state == MOBY_FREE || vars->layer->state == MOBY_DELETED ||
                 scale_ticks(5400) < vars->age)) {
                m->state = LAYER_MINE_SHRINKS;
            }
            if (vec_distance_xy(&g_hero.moby->pos, &m->pos) < 0.5f &&
                absolute_float(m->pos.z - g_hero.motion.pos.f[2]) < 0.25f) {
                m->state = LAYER_MINE_BURSTS;
                break;
            }
            count = coll_sphere_mobys_v(&m->pos, COLL_BOTH_SIDES, m, 0, 1.0f);
            for (k = 0; k < count; k++) {
                struct Moby *near = kerwan_coll_sphere_moby_hits[k];

                if ((near->flags & MOBY_IS_TARGET) && (near != vars->layer || vars->arm_timer == 0)) {
                    m->state = LAYER_MINE_BURSTS;
                    break;
                }
            }
            break;
        case LAYER_MINE_BURSTS: {
            int debris;

            distance = vec_distance_xy(&m->pos, kerwan_camera_pos);
            count = coll_sphere_mobys_v(&m->pos, COLL_BOTH_SIDES, m, 0, 2.0f);
            *(Vec4 *)work = *(Vec4 *)&m->pos;
            SendRadialMessageToMobys(m, work, kerwan_coll_sphere_moby_hits, count, 0, HIT_FROM_BLAST | HIT_HURTS_HERO,
                                     HIT_KIND_4, 1, 3.0f, 0.25f, 1.5f);
            /* BUG (assumed): the farther the camera is, the more debris there is. The Mine Glove has it too. */
            debris = truncate_float_to_s32(distance * 15.0f);
            for (i = 0; i < debris; i++) {
                int kind = random_integer_below(4);

                *(Vec4f *)work = (Vec4f){g_frame_time * 14.0f, g_frame_time * 22.0f, g_frame_time * 12.0f, 0.0f};
                {
                    float velocity[4] __attribute__((aligned(16)));
                    float place[4] __attribute__((aligned(16)));
                    float radius;
                    float angle;

                    ((Vec4 *)place)->q = 0;
                    place[0] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
                    place[1] = random_float_between(g_frame_time * -0.5f, g_frame_time * 0.5f);
                    place[2] = random_float_between(g_frame_time * 4.0f, work[kind]);
                    *(Vec4 *)velocity = *(Vec4 *)place;
                    radius = random_float_between(0.0f, kind == 1 ? 0.5f : 0.25f);
                    angle = random_angle_radians();
                    place[0] = FastCos(angle) * radius;
                    place[1] = FastSin(angle) * radius;
                    place[2] = 0.0f;
                    FastVecAdd(place, place, &m->pos);
                    place[2] -= radius * FastCos(0.785398f); /* 45 degrees */
                    velocity[2] -= radius * g_frame_time * 8.0f;
                    switch (kind) {
                        case 0:
                            spawn_debris_particle(place, velocity, 0x1F101820, 0x101010,
                                                  random_float_between(200000.0f, 300000.0f),
                                                  random_int_between(scale_ticks(180), scale_ticks(240)), 0);
                            break;
                        case 1:
                            spawn_debris_particle(place, velocity, 0x3F081020, 0x0F081020,
                                                  random_float_between(50000.0f, 100000.0f), scale_ticks(180), 1);
                            break;
                        case 2:
                            spawn_debris_particle(place, velocity,
                                                  random_integer_below(100) < 40 ? 0x5FF8F8F8 : 0x2F486078, 0x0F000020,
                                                  150000.0f, random_int_between(scale_ticks(30), scale_ticks(45)), 2);
                            break;
                        case 3: {
                            int color = blend_color_l03(0x7F000000, 0x7F182030, random_float_between(0.25f, 1.0f));
                            int color_end = blend_color_l03(0, 0x5F5F5F, random_float_between(0.5f, 1.0f));

                            BuildSphericalOffset(velocity, random_float_between(0.0f, 1.0f) * g_frame_time, angle,
                                                 random_angle_radians());
                            spawn_debris_particle(place, velocity, color, color_end,
                                                  random_float_between(200000.0f, 300000.0f),
                                                  random_int_between(scale_ticks(240), scale_ticks(300)), 3);
                            break;
                        }
                    }
                }
            }
            Moby_PlaySound_r(0, 0, m);
            l03_camera.shake[0].amplitude = BLAST_SHAKE(distance, 0.050000012f);
            l03_camera.shake[0].frames = scale_ticks(25);
            spawn_flash_light(&flash, &m->pos, 0, 0);
            /* The list of the mines that the Mine Glove threw: nothing here puts this one in it. */
            moby_index_list_remove(m, kerwan_thrown_mine_list);
            DeleteMoby(m);
            return;
        }
        case LAYER_MINE_SHRINKS:
            m->scale *= frame_scale * -0.074f + 1.0f;
            if (m->scale < m->pclass->scale * 0.01f) {
                moby_index_list_remove(m, kerwan_thrown_mine_list);
                DeleteMoby(m);
            }
            break;
    }
}

/* A hit makes the mine go off, unless it comes from another mine. */
void handle_mine_hit(Moby *mine) {
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(mine, HIT_HURTS_ENEMIES & ~HIT_ELECTRIC, 0);
    if (hit != 0) {
        Moby *source = (Moby *)hit->source;
        if (source != 0 && source->oclass != mine->oclass) {
            mine->state = LAYER_MINE_BURSTS;
        }
    }
    mine->hit_slot = MOBY_NO_HIT;
}

extern float g_frame_scale_sq MACRO_ADDR;

extern void InitKnockback_v(void *, void *, int, int, int, float) __asm__("func_L00_0025D5B0");

/* Throws a mine from `pos` with a velocity per frame. Returns it, or 0.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002cc888. */
Moby *spawn_mine_layer_projectile(Moby *parent, void *pos, float *launch_velocity) {
    Moby *mine = CreateMoby(MOBY_CLASS_MINE_LAYER_MINE);
    LayerMineVars *vars;
    float scale_sq;

    if (mine == 0) {
        return 0;
    }
    *(u16 *)&mine->draw_dist = *(u16 *)&parent->draw_dist;
    mine->update_dist = *(char *)&parent->draw_dist;
    mine->visible = 1;
    mine->light = parent->light;
    qcopy(&mine->pos, pos);
    vars = (LayerMineVars *)mine->pvars;
    scale_sq = g_frame_scale_sq;
    vars->knock.gravity = scale_sq * 0.008f;
    vars->knock.drag = scale_sq * 0.0005f;
    vars->knock.speed = vector_length_xy(launch_velocity);
    vars->knock.rise_speed = launch_velocity[2];
    vars->knock.radius = 1024;
    vars->knock.height = 1.0f;
    vars->knock.bounce = 0.75f;
    vars->knock.unk_34 = 0.5f;
    vars->knock.unk_38 = 0.65f;
    vars->knock.turn_max = 0.2f;
    vars->knock.end_speed = 0.01f;
    vars->knock.unk_3D = 0;
    vars->knock.flags = 1;
    InitKnockback_v(mine, &vars->knock, 0, 1, 0, fast_atan2(launch_velocity[0], launch_velocity[1]));
    vars->layer = parent;
    vars->age = 0;
    mine->state = LAYER_MINE_FLIES;
    return mine;
}

/* ---- Taxi ---- */

/* How a taxi or the lift is on its way along a path (advance_moby_along_rail_path). */
typedef struct RailFlight {
    f32 speed; /* 0x00 per frame */
    s32 point; /* 0x04 of the path, that it goes to */
    f32 yaw_velocity; /* 0x08 */
    f32 pitch_velocity; /* 0x0C */
    f32 roll_velocity; /* 0x10 */
} RailFlight;

/* The start of the vars of what flies along a path: taxi (816) and lift (1012). */
typedef struct RailVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    RailFlight flight; /* 0x60 */
} RailVars;

#define TAXI_ROUTES 5

/* Vars of the taxi. The level gives the routes; -1 is none. Each taxi has one route. */
typedef struct RailTaxiVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    RailFlight flight; /* 0x60 */
    s32 next_route; /* 0x74 it comes for this one at once; only ever -1 here */
    s32 voice; /* 0x78 the sound of the flight, -1 none */
    s32 active; /* 0x7C 0: it never comes; 1 in all */
    s32 volume[TAXI_ROUTES]; /* 0x80 cuboid: it comes when the hero is in it */
    s32 path_in[TAXI_ROUTES]; /* 0x94 path on which it comes, empty */
    s32 path_ride[TAXI_ROUTES]; /* 0xA8 path with the hero */
    s32 path_out[TAXI_ROUTES]; /* 0xBC path on which it leaves when the hero is gone; none: it stays */
    s32 question[TAXI_ROUTES]; /* 0xD0 argument of request_taxi_return_help_message */
    s32 unk_E4; /* 0xE4 set to -1 when it has come; nothing here reads it */
    f32 bob_phase; /* 0xE8 */
    f32 bob_offset; /* 0xEC */
    f32 rock_phase_a; /* 0xF0 */
    f32 rock_phase_b; /* 0xF4 */
} RailTaxiVars;

enum RailTaxiState {
    TAXI_STARTS = 0,
    TAXI_IS_AWAY = 1, /* not drawn, until the hero is in the volume of a route */
    TAXI_COMES = 2,
    TAXI_WAITS = 3, /* asks the hero to take it */
    TAXI_SEATS_HERO = 4, /* the hero goes to their place on it */
    TAXI_FLIES = 5, /* with the hero */
    TAXI_HAS_ARRIVED = 6, /* until the hero has left */
    TAXI_FLIES_OFF = 7
};

/* Vars of the lift, a taxi that flies between two places (rail_lift_update). The level gives start_end, path, question
   and volume. */
typedef struct RailLiftVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    RailFlight flight; /* 0x60 */
    u8 pad74[4];
    s32 voice; /* 0x78 the sound of the flight, -1 none */
    s32 started; /* 0x7C 0: it is hidden until the hero needs it */
    u8 start_end; /* 0x80 the end where it is placed */
    u8 pad81[3];
    s32 ready; /* 0x84 the hero has left it since it came: it may fly again */
    s32 rest_timer; /* 0x88 frames until it may be ready */
    s32 comes_at_once; /* 0x8C it does not wait for the hero to be in the volume */
    s32 path[2]; /* 0x90 path that starts at end 0 and 1 */
    s32 question[2]; /* 0x98 enum LiftQuestion for a ride that starts there */
    s32 volume; /* 0xA0 cuboid: it comes when the hero is in it */
    s32 hud; /* 0xA4 the element for the text of the question, -1 none */
    f32 bob_phase; /* 0xA8 */
    f32 bob_offset; /* 0xAC */
    f32 rock_phase_a; /* 0xB0 */
    f32 rock_phase_b; /* 0xB4 */
} RailLiftVars;

/* kerwan_shown_help_message, the number of the one that asked for the message: a taxi or the lift */
#define HELP_ASKS_TAXI 8

extern s32 kerwan_rail_taxi_debug_draw_path SDATA(kerwan_rail_taxi_debug_draw_path);
extern float kerwan_rail_taxi_max_speed SDATA(kerwan_rail_taxi_max_speed); /* 18 per second */
extern float kerwan_rail_taxi_speed_accel SDATA(kerwan_rail_taxi_speed_accel); /* 4.5 */
extern float kerwan_rail_taxi_pitch_accel_deg SDATA(kerwan_rail_taxi_pitch_accel_deg); /* 180 */
extern float kerwan_rail_taxi_yaw_accel_deg SDATA(kerwan_rail_taxi_yaw_accel_deg); /* 45 */
extern float kerwan_rail_taxi_roll_accel_deg SDATA(kerwan_rail_taxi_roll_accel_deg); /* 45 */
extern float kerwan_rail_taxi_turn_roll_factor SDATA(kerwan_rail_taxi_turn_roll_factor); /* -50 */
extern s32 level_moby_killed[][64];
extern s32 level_index_gp SDATA(D_0015EE84); /* KEPT: g_current_level_index, read from $gp */
extern CheckpointState kerwan_checkpoint_level_state;
extern u32 pad0_pressed;
extern s32 kerwan_help_message_owner SDATA(kerwan_help_message_owner);

extern void request_hero_target_pose_v(void *, float, int) __asm__("func_L00_00234768");
extern f32 SteerAngleWithVelocity_v(f32 *, f32, f32 *, f32, f32, f32) __asm__("func_L00_0025CE58");

int advance_moby_along_rail_path(Moby *moby, int path_number, int *voice);
void update_taxi_bobbing_and_rocking(Moby *m);

/* 1 for the taxi (816) from when it comes until the hero has left it, else 0. */
s32 is_kerwan_taxi_busy(Moby *m) {
    if (m->oclass != MOBY_CLASS_TAXI_816) {
        return 0;
    }
    return m->state >= TAXI_COMES && m->state < TAXI_FLIES_OFF;
}

/* Asks the hero whether they want to go back to the ship. Both questions are the same one. */
void request_taxi_return_help_message(void *unused, int question) {
    if (question == 1) {
        try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_RETURN_TO_SHIP_KERWAN);
    } else {
        try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_RETURN_TO_SHIP_KERWAN);
    }
}

/* Draws the first path of `paths` as numbers in the picture. */
#define DEBUG_DRAW_TAXI_PATH(paths, color)                                                             \
    for (i = 0; i < kerwan_paths[(paths)[0]]->count; i++) {                                            \
        spawn_number_particle(&kerwan_paths[(paths)[0]]->points[i], m, 4, color, 127, 2, 255, 0.333f); \
    }

/* Puts the taxi at the start of `path`, along it. */
#define PUT_TAXI_AT_START(copy, m, path) \
    copy(&(m)->pos, &(path)->points[0]); \
    (m)->rot.z = fast_atan2((path)->points[1].x - (m)->pos.x, (path)->points[1].y - (m)->pos.y);

/* Turns the taxi level again while it stands. */
#define LEVEL_TAXI(m, vars)                                                                   \
    SteerAngleWithVelocity_v(&(m)->rot.y, 0.0f, &(vars)->flight.pitch_velocity,               \
                             kerwan_rail_taxi_pitch_accel_deg * DEG_TO_RAD * g_frame_time_sq, \
                             kerwan_rail_taxi_pitch_accel_deg * DEG_TO_RAD * g_frame_time_sq, \
                             g_frame_time * DEG(720));                                        \
    SteerAngleWithVelocity_v(&(m)->rot.x, 0.0f, &(vars)->flight.roll_velocity,                \
                             kerwan_rail_taxi_roll_accel_deg * DEG_TO_RAD * g_frame_time_sq,  \
                             kerwan_rail_taxi_roll_accel_deg * DEG_TO_RAD * g_frame_time_sq, g_frame_time * DEG(720));

/* Taxi back to the ship: comes when the hero is at its stop, takes them along its path when they press Triangle, and
   flies off once they have left it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002d3198. */
void rail_taxi_update(struct Moby *m) {
    RailTaxiVars *vars = (RailTaxiVars *)m->pvars;
    Vec4 old_pos, old_rot, move;
    LevelPath *path;
    s32 i;
    s32 route;

    set_moby_map_point_state(m, is_kerwan_taxi_busy(m));
    if (kerwan_rail_taxi_debug_draw_path != 0) {
        DEBUG_DRAW_TAXI_PATH(vars->path_in, 0x800000FF)
        DEBUG_DRAW_TAXI_PATH(vars->path_ride, 0x8000FF00)
        DEBUG_DRAW_TAXI_PATH(vars->path_out, 0x80FF0000)
    }
    qcopy(&old_pos, &m->pos);
    qcopy(&old_rot, &m->rot);
    switch (m->state) {
        case TAXI_STARTS:
            if (vars->path_in[0] != -1) {
                PUT_TAXI_AT_START(qcopy_nc, m, kerwan_paths[vars->path_in[0]])
            } else if (vars->path_ride[0] != -1) {
                PUT_TAXI_AT_START(qcopy_nc, m, kerwan_paths[vars->path_ride[0]])
            }
            m->draw_dist = 0;
            m->update_dist = 255;
            vars->next_route = -1;
            m->state = TAXI_IS_AWAY;
            m->collision = 0;
            if (kerwan_checkpoint_level_state.mobys.killed[(s16)m->save_id] != 0 ||
                (level_moby_killed[level_index_gp][(s16)m->save_id >> 5] >> (m->save_id & 0x1F)) & 1) {
                DeleteMoby(m);
                return;
            }
            break;
        case TAXI_IS_AWAY:
            if (vars->active == 0) {
                break;
            }
            for (route = 0; route < TAXI_ROUTES; route++) {
                if ((vars->volume[route] != -1 || vars->next_route == route) &&
                    (is_point_in_cuboid(&g_hero.motion.pos, vars->volume[route]) || vars->next_route == route)) {
                    m->collision = m->pclass->collision;
                    if (vars->path_in[route] != -1) {
                        path = kerwan_paths[vars->path_in[route]];
                        PUT_TAXI_AT_START(qcopy, m, path)
                    } else if (vars->path_ride[route] != -1) {
                        path = kerwan_paths[vars->path_ride[route]];
                        PUT_TAXI_AT_START(qcopy, m, path)
                    }
                    m->command = route;
                    m->state = TAXI_COMES;
                    m->draw_dist = 128;
                    vars->flight.point = 1;
                    vars->flight.speed = kerwan_rail_taxi_max_speed * g_frame_time;
                    vars->next_route = -1;
                    break;
                }
            }
            break;
        case TAXI_COMES:
            if (vars->path_in[m->command] == -1 ||
                advance_moby_along_rail_path(m, vars->path_in[m->command], &vars->voice)) {
                m->state = TAXI_WAITS;
                vars->unk_E4 = -1;
            }
            break;
        case TAXI_WAITS:
            LEVEL_TAXI(m, vars)
            if (g_hero.ground_moby == m && g_hero.air_frames.s == 0) {
                request_taxi_return_help_message(m, vars->question[m->command]);
                if ((pad0_pressed & PAD_TRIANGLE) && kerwan_help_message_owner == HELP_ASKS_TAXI) {
                    request_hero_target_pose_v(&m->pos, m->rot.z, 0);
                    m->state = TAXI_SEATS_HERO;
                    vars->flight.point = 1;
                }
            }
            break;
        case TAXI_SEATS_HERO:
            if (!get_hero_target_pose_status()) {
                m->state = TAXI_FLIES;
            }
            break;
        case TAXI_FLIES:
            if (is_hero_on_moby(m)) {
                g_hero.jump_lock_timer = 4; /* they cannot jump off */
                g_hero.carried_timer = 4;
            }
            if (advance_moby_along_rail_path(m, vars->path_ride[m->command], &vars->voice)) {
                m->state = TAXI_HAS_ARRIVED;
            }
            break;
        case TAXI_HAS_ARRIVED:
            LEVEL_TAXI(m, vars)
            if (vars->path_out[m->command] != -1 && fast_vec_dist(&m->pos, &g_hero.motion.pos) > 15.0f) {
                m->state = TAXI_FLIES_OFF;
                vars->flight.point = 1;
            } else if (vars->path_out[m->command] == -1 && vec_distance_xy(&m->pos, &g_hero.motion.pos) > 5.0f) {
                m->state = TAXI_IS_AWAY;
            }
            break;
        case TAXI_FLIES_OFF:
            if (advance_moby_along_rail_path(m, vars->path_out[m->command], &vars->voice)) {
                m->draw_dist = 0;
                m->state = TAXI_IS_AWAY;
                m->collision = 0;
            }
            break;
    }
    update_taxi_bobbing_and_rocking(m);
    FastVecSub(&move, &m->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &move, &old_rot, &m->rot);
}

#define TAXI_MAX_PITCH DEG(15)

/* Flies a taxi (816) or the lift (1012) along a path for one frame: slows down at the end, turns where it goes and
   leans into the bends. Returns 1 at the last point. `voice` is the sound of the flight. */
int advance_moby_along_rail_path(Moby *moby, int path_number, int *voice) {
    LevelPath **path = &kerwan_paths[path_number];
    RailVars *vars = (RailVars *)moby->pvars;
    Vec4f goal;
    Vec4f move;
    f32 velocity = 0.0f;
    f32 step, distance, accel, pitch;
    s32 arrived = 0;
    Vec4 *pos;

    qcopy(&goal, &(*path)->points[vars->flight.point]);
    pos = (Vec4 *)&moby->pos;
    FastVecSub(&move, &goal, pos);
    distance = FastVecLength(&move);
    step = kerwan_rail_taxi_max_speed * g_frame_time;
    if (distance < step + step) {
        vars->flight.point++;
        arrived = vars->flight.point == (*path)->count;
    }
    distance = fast_vec_dist(pos, &(*path)->points[(*path)->count - 1]);
    accel = kerwan_rail_taxi_speed_accel * g_frame_time_sq;
    ApproachWithVelocity(&velocity, &vars->flight.speed, distance, accel, accel,
                         kerwan_rail_taxi_max_speed * g_frame_time);
    vec_scale_to_length(&move, &move, vars->flight.speed);
    FastVecAdd(pos, &move, pos);
    pitch = -fast_atan2(vector_length_xy(&move), move.z);
    if (pitch > TAXI_MAX_PITCH) {
        pitch = TAXI_MAX_PITCH;
    } else if (pitch < -TAXI_MAX_PITCH) {
        pitch = -TAXI_MAX_PITCH;
    }
    SteerAngleWithVelocity_v(&moby->rot.y, pitch, &vars->flight.pitch_velocity,
                             kerwan_rail_taxi_pitch_accel_deg * DEG_TO_RAD * g_frame_time_sq,
                             kerwan_rail_taxi_pitch_accel_deg * DEG_TO_RAD * g_frame_time_sq, g_frame_time * DEG(720));
    SteerAngleWithVelocity_v(&moby->rot.z, fast_atan2(goal.x - moby->pos.x, goal.y - moby->pos.y),
                             &vars->flight.yaw_velocity, kerwan_rail_taxi_yaw_accel_deg * DEG_TO_RAD * g_frame_time_sq,
                             kerwan_rail_taxi_yaw_accel_deg * DEG_TO_RAD * g_frame_time_sq, g_frame_time * DEG(720));
    SteerAngleWithVelocity_v(
        &moby->rot.x, vars->flight.yaw_velocity * vars->flight.speed * kerwan_rail_taxi_turn_roll_factor,
        &vars->flight.roll_velocity, kerwan_rail_taxi_roll_accel_deg * DEG_TO_RAD * g_frame_time_sq,
        kerwan_rail_taxi_roll_accel_deg * DEG_TO_RAD * g_frame_time_sq, g_frame_time * DEG(720));
    if (arrived == 0) {
        if (voice_is_playing(moby, *voice) == 0) {
            *voice = Sound_PlayClassSound(0, VOICE_LOOPS, (int)moby, MOBY_CLASS_TAXI_816);
        }
    } else {
        if (*voice != -1) {
            VoicePoolRow *row = (VoicePoolRow *)(voice_pool + *voice * sizeof(SoundVoice));
            if (row->owner == moby && row->state != VOICE_FREE) {
                Sound_StopSlot(*voice);
            }
        }
        *voice = -1;
    }
    return arrived;
}

extern float taxi_bobbing_amplitude SDATA(taxi_bobbing_amplitude); /* 0.2 */
extern float taxi_bobbing_phase_rate_degrees SDATA(taxi_bobbing_phase_rate_degrees); /* 120 per second */
extern float taxi_rocking_amplitude SDATA(taxi_rocking_amplitude); /* 4.5 degrees, in radians */
extern float taxi_rocking_first_phase_rate_degrees SDATA(taxi_rocking_first_phase_rate_degrees); /* 70 */
extern float taxi_rocking_second_phase_rate_degrees SDATA(taxi_rocking_second_phase_rate_degrees); /* 100 */

/* The taxi bobs up and down and rocks, also while it stands. */
void update_taxi_bobbing_and_rocking(Moby *m) {
    RailTaxiVars *vars = (RailTaxiVars *)m->pvars;
    bob_moby(taxi_bobbing_amplitude, taxi_bobbing_phase_rate_degrees * DEG_TO_RAD * g_frame_time, m, &vars->bob_offset,
             &vars->bob_phase);
    wobble_moby(m, &vars->rock_phase_a, &vars->rock_phase_b, taxi_rocking_amplitude,
                taxi_rocking_first_phase_rate_degrees * DEG_TO_RAD * g_frame_time,
                taxi_rocking_second_phase_rate_degrees * DEG_TO_RAD * g_frame_time);
}

/* ---- Sign of the Robo Shack ---- */

/* Turns the sign, by 27.5 degrees each second. The hero can stand on it (MobyRide).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002d3e58. */
void robo_shack_sign_update(struct Moby *m) {
    Vec4 move;
    Vec4 old_rot;
    RailVars *vars;
    move.q = 0;
    old_rot = *(Vec4 *)&m->rot;
    vars = (RailVars *)m->pvars;
    m->draw_dist = 255;
    m->update_dist = 255;
    m->rot.z = FastAddRots(m->rot.z, g_frame_time * DEG(27.5));
    get_moby_ride_from_poses(&vars->ride, &move, &old_rot, &m->rot);
}

/* ---- Homing rocket ---- */

typedef struct HomingRocketVars {
    Vec4 velocity; /* 0x00 per frame */
    Moby *owner; /* 0x10 it does not hit this one */
    s32 timer; /* 0x14 frames until it bursts */
    f32 unk_18; /* 0x18 0.75 from the only caller; not read */
    f32 yaw; /* 0x1C where it flies */
    f32 pitch_velocity; /* 0x20 of its turn up or down */
    f32 speed; /* 0x24 per frame */
    s32 unk_28; /* 0x28 only set to 0 */
} HomingRocketVars;

enum HomingRocketState { HOMING_ROCKET_FLIES = 1, HOMING_ROCKET_BURSTS = 2 };

/* Fires a homing rocket from `pos` with a velocity per frame. Returns it, or 0. When there is a wall between the owner
   and `pos` it bursts there at once. A robot of src/overlays/l03_kerwan/train_locomotive.c fires it.
   BUG: `ticks` goes through scale_ticks here, but the caller has done that already: at 50 Hz it bursts too soon. */
Moby *spawn_homing_rocket(void *velocity, float *pos, Moby *owner, int ticks, float yaw, float speed, float unk18) {
    Moby *rocket = CreateMoby(MOBY_CLASS_HOMING_ROCKET);
    HomingRocketVars *vars;
    if (rocket != 0) {
        float from[4] __attribute__((aligned(16)));
        rocket->update_dist = 255;
        rocket->draw_dist = 126;
        vars = (HomingRocketVars *)rocket->pvars;
        rocket->visible = 1;
        rocket->state = HOMING_ROCKET_FLIES;
        qcopy(&rocket->pos, pos);
        qcopy(&vars->velocity, velocity);
        rocket->rot.z = fast_atan2(vars->velocity.f[0], vars->velocity.f[1]);
        vars->timer = scale_ticks(ticks);
        vars->unk_18 = unk18;
        vars->yaw = yaw;
        vars->speed = speed;
        vars->owner = owner;
        vars->unk_28 = 0;
        *(Vec4 *)from = *(Vec4 *)&owner->pos;
        from[2] = pos[2];
        if (coll_line(from, pos, COLL_NO_SHAPES, owner, 0) != 0) {
            vars->timer = 0;
            *(Vec4 *)&rocket->pos = *(Vec4 *)kerwan_coll_hit_point;
            *(int *)&vars->speed = 0;
        }
        moby_build_matrix(rocket);
    }
    return rocket;
}

extern Vec4 g_hero_platform_carry; /* KEPT: g_hero.motion.platform_carry, by its own name */
extern float kerwan_rocket_carry_z_scale SDATA(kerwan_rocket_carry_z_scale); /* 0.35 */
extern char kerwan_coll_hit[];

/* Homing rocket: flies on the way it was fired; it only turns up or down to its target, by at most 30 degrees a
   second.
   It and its smoke go along with what the hero stands on, which is the train.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002d43c8. */
void homing_rocket_update(struct Moby *m) {
    Vec4 old_pos;
    Vec4 smoke_velocity;
    Vec4 behind;
    Vec4 carry;
    TargetLock target;
    Vec4 work;
    HitInfo hit;
    HomingRocketVars *vars = (HomingRocketVars *)m->pvars;
    Vec4f *pos;
    u8 state = m->state;
    CollisionHit *touched;
    float pitch;
    float range;

    switch (state) {
        case HOMING_ROCKET_FLIES:
            pos = &m->pos;
            range = IntToFloat(vars->timer * 2) * vars->speed;
            FindNearestTargetMoby(m, &target, range);
            qcopy(&old_pos, pos);
            FastVecAdd(pos, pos, vars);
            carry.q = g_hero_platform_carry.q;
            carry.f[2] *= kerwan_rocket_carry_z_scale;
            add_vectors(&work, pos, &carry); /* pos += carry; its first argument does nothing */
            m->rot.z = vars->yaw;
            m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(360));
            /* Half of its own velocity. */
            smoke_velocity.f[0] = FastCos(vars->yaw) * vars->speed * -0.5f;
            smoke_velocity.f[1] = FastSin(vars->yaw) * vars->speed * -0.5f;
            smoke_velocity.f[2] = 0.0f;
            FastVecAdd(&work, &smoke_velocity, vars);
            smoke_velocity.q = work.q;
            FastVecAdd(&work, &smoke_velocity, &carry);
            smoke_velocity.q = work.q;
            vec_scale_to_length(&behind, vars, -0.2f);
            add_vectors(&work, &behind, pos);
            spawn_growing_spark_particle(&behind, &smoke_velocity, 0x6F00AFFF, 255,
                                         scale_ticks(random_int_between(15, 22)), 40, random_int_between(20, 35), 1);
            spawn_growing_spark_particle(&behind, &smoke_velocity, 0x1FFFFFFF, 0x4F4F4F,
                                         scale_ticks(random_int_between(30, 60)), 40, random_int_between(50, 75), 0);
            if (target.moby != 0) {
                pitch = -fast_atan2(vec_distance_xy(pos, &target.ground_point), target.ground_point.f[2] - m->pos.z);
                m->rot.y = SpringTurn(&vars->pitch_velocity, m->rot.y, pitch, g_frame_time_sq * DEG(45),
                                      g_frame_time_sq * DEG(180), g_frame_time * DEG(30));
                m->pos.z += FastSin(-m->rot.y) * vars->speed;
            }
            if (coll_line(pos, &old_pos, 0, vars->owner, 0) != 0 || coll_sphere(0.2f, pos, 0, vars->owner) != 0) {
                touched = (CollisionHit *)kerwan_coll_hit;
                if (touched->moby != 0) {
                    make_hit_descriptor(&hit, m, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, vars);
                    hit.push.f[0] = FastCos(vars->yaw);
                    hit.push.f[1] = FastSin(vars->yaw);
                    hit.push.f[2] = 1.0f;
                    hit.push.f[3] = HIT_PUSH_MARK;
                    /* KEPT: `state` for the 1 that HIT_KIND_SHOT and the strength are. */
                    hit.kind = state;
                    hit.strength = state;
                    hit.source_class = m->oclass;
                    record_moby_hit(touched->moby, &hit);
                }
                m->state = HOMING_ROCKET_BURSTS;
            }
            if (fast_dec_timer(&vars->timer) != 0) {
                m->state = HOMING_ROCKET_BURSTS;
            }
            break;
        case HOMING_ROCKET_BURSTS:
            spawn_small_explosion(m, &m->pos, 0, 0.25f, 13.0f);
            DeleteMoby(m);
            break;
    }
}

/* ---- Helga ---- */

extern int kerwan_game_mode MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState kerwan_cutscene_state;
extern float kerwan_big_head_cutscene_camera_pullback MACRO_ADDR;
extern Manip kerwan_big_head_manipulator;
extern float kerwan_big_head_scale SDATA(kerwan_big_head_scale); /* 2.3 */

#define HELGA_SCENE 2

/* The cheat for big heads, in scenes: puts a big head on the actors of the class of `moby` (Helga), and in two shots of
   her scene moves the camera by 0.2 (big_head_cutscene_camera_pullback of cutscene_and_movie_playback.c).
   There is one Manip, so only one actor can have it. */
void apply_helga_big_head_cutscene_adjustments(Moby *moby) {
    int i;
    if (kerwan_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS]) {
        if (kerwan_cutscene_state.scene == HELGA_SCENE && kerwan_cutscene_state.frame >= 490 &&
            kerwan_cutscene_state.frame < 614) {
            kerwan_big_head_cutscene_camera_pullback = -0.2f;
        }
        if (kerwan_cutscene_state.scene == HELGA_SCENE && kerwan_cutscene_state.frame >= 750 &&
            kerwan_cutscene_state.frame < 801) {
            kerwan_big_head_cutscene_camera_pullback = 0.2f;
        }
        for (i = 0; i < kerwan_cutscene_state.moby_count; i++) {
            Moby *actor = kerwan_cutscene_state.mobys[i];
            if (actor->oclass == moby->oclass) {
                if (kerwan_big_head_manipulator.attached == 0) {
                    float scale;
                    AttachManipulator(actor, 0, &kerwan_big_head_manipulator);
                    scale = kerwan_big_head_scale;
                    kerwan_big_head_manipulator.scale.f[0] = scale;
                    kerwan_big_head_manipulator.scale.f[1] = scale;
                    kerwan_big_head_manipulator.scale.f[2] = scale;
                }
            }
        }
    }
}

/* ---- What Helga and Big Al share ---- */

extern unsigned char help_stats_base[], special_items_base[], special_item_veldin2_red_lock_down[],
    items_acquired_from_21[];
extern char hero_globals_base[];
extern int g_current_level_index MACRO_ADDR;
extern Moby *kerwan_mobys MACRO_ADDR;
extern LevelCuboid *kerwan_cuboids SDATA(kerwan_cuboids);
extern CheckpointState kerwan_current_level_state;
/* The mission_state of this level: saved_mission_state as it was when the level was loaded; 255 is done. */
extern u8 kerwan_mission_state_at_load[];
extern int truncate_float_to_s32(f32);

/* KEPT: these with the address made from a neighbour (via_base.h). */
#define HERO ((Hero *)VIA_BASE(g_hero))
#define MISSION_STATE(mission) (VIA_BASE(saved_mission_state)[(mission) + (g_current_level_index << 4)])

/* A moby of the level by its number. KEPT: a sum of numbers, for the order of the addition. */
#define LEVEL_MOBY(number) ((Moby *)(((number) << 8) + (int)kerwan_mobys))

/* Someone who can be talked to. */
enum TalkerState { TALKER_STARTS = 0, TALKER_WAITS = 1, TALKER_TALKS = 2 };

/* Both talks: this step is over when the hero has paid for the gadget. */
#define TALK_STEP_PAID 2

/* While the idle animation plays: finds out where they look. When the hero walks around nearby and in front of them
   they look at the hero, until the hero has stood still for two seconds; else at some place 6 away for three to five
   seconds. Leaves the place in `goal`, sets `looks`, and `rate` and `damping` for the spring that turns the head.
   KEPT: a macro: the function is written out in both, with their own variables. */
#define NPC_LOOKS_AROUND(m, vars)                                                                                  \
    rate = 0.02f;                                                                                                  \
    damping = 0.3f;                                                                                                \
    looks = 0;                                                                                                     \
    if ((m)->next_seq == 0) {                                                                                      \
        hero_pos = &g_hero.motion.pos;                                                                             \
        looks = 1;                                                                                                 \
        if (vec_distance_xy(&(m)->pos, hero_pos) < 8.0f &&                                                         \
            (hero = HERO_OF_POS(hero_pos),                                                                         \
             FastDiffRots((m)->rot.z, fast_atan2(hero->motion.body_center.f[0] - (m)->pos.x,                       \
                                                 hero->motion.body_center.f[1] - (m)->pos.y))) < DEG(90)) {        \
            if (FastVecLength(&HERO_OF_POS(hero_pos)->motion.displacement) > 0.01f) {                              \
                (vars)->watch_timer = scale_ticks(120);                                                            \
            } else {                                                                                               \
                fast_dec_timer(&(vars)->watch_timer);                                                              \
            }                                                                                                      \
        } else if ((vars)->watch_timer) {                                                                          \
            (vars)->watch_timer = 0;                                                                               \
            qcopy(&(vars)->look_at, &g_hero.motion.body_center);                                                   \
        }                                                                                                          \
        if (fast_dec_timer(&(vars)->look_timer)) {                                                                 \
            float heading;                                                                                         \
            (vars)->look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));        \
            heading = FastAddRots((m)->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);                   \
            BuildSphericalOffset(&(vars)->look_at, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD); \
            FastVecAdd(&(vars)->look_at, &(vars)->look_at, &(m)->pos);                                             \
        }                                                                                                          \
        if ((vars)->watch_timer) {                                                                                 \
            qcopy(goal, &g_hero.motion.body_center);                                                               \
            rate = 0.04f;                                                                                          \
            damping = 0.3f;                                                                                        \
        } else {                                                                                                   \
            qcopy(goal, &(vars)->look_at);                                                                         \
        }                                                                                                          \
    }

/* Works out `yaw` and `pitch` of the head from `goal`: at most 90 degrees to a side and 30 up or down. */
#define NPC_LOOK_ANGLES(m)                                     \
    qcopy(eye, &(m)->pos);                                     \
    eye[2] += 1.0f;                                            \
    FastVecSub(way, goal, eye);                                \
    yaw = FastSubRots(fast_atan2(way[0], way[1]), (m)->rot.z); \
    pitch = -fast_atan2(vector_length_xy(way), way[2]);        \
    if (yaw > DEG(90)) {                                       \
        yaw = DEG(90);                                         \
    } else if (yaw < -DEG(90)) {                               \
        yaw = -DEG(90);                                        \
    }                                                          \
    if (pitch > DEG(30)) {                                     \
        pitch = DEG(30);                                       \
    } else if (pitch < -DEG(30)) {                             \
        pitch = -DEG(30);                                      \
    }

/* ---- Helga ---- */

/* Vars of Helga. The level gives the numbers from checkpoint on. */
typedef struct HelgaVars {
    u8 unk_000[128]; /* 0x000 a path walk at 0x50 without a path; not used here */
    DialogState dialog; /* 0x080 */
    u8 padC0[8];
    s32 unk_C8; /* 0x0C8 only set to 5 */
    s32 checkpoint; /* 0x0CC cuboid: where the hero comes back after they met her, -1 none */
    s32 collects; /* 0x0D0 number of a moby that is gone when the hero has the Swingshot, -1 none */
    s32 lift; /* 0x0D4 number of the lift back to the start of the course, -1 none */
    s32 lift_volume; /* 0x0D8 what the lift gets as its volume when the hero has the Swingshot */
    u8 padDC[4];
    JointTurn head; /* 0x0E0 joint 0 */
    JointTurn body; /* 0x160 joint 1, her hips; it gets no goal, so it does nothing */
    Vec4 look_at; /* 0x1E0 */
    s32 watch_timer; /* 0x1F0 frames that she still looks at the hero */
    s32 look_timer; /* 0x1F4 frames until the next place to look at */
} HelgaVars;

extern u8 gHaveHeliPack[]; /* KEPT: item_available from ITEM_HELI_PACK on */
extern u8 kerwan_current_moby_states[]; /* the MobyStates of the checkpoint: what mobys keep after a death */
extern char helga_dialogue_name[]; /* "Helga" */

/* Makes the lift come at once, also after the hero has died. */
#define CALL_HELGAS_LIFT(m, vars)                                               \
    lift = LEVEL_MOBY((vars)->lift);                                            \
    if (lift->oclass == MOBY_CLASS_TAXI_LIFT) {                                 \
        flag = &((RailLiftVars *)lift->pvars)->comes_at_once;                   \
        *flag = 1;                                                              \
        save_moby_bytes(flag, sizeof(*flag), m, 2, kerwan_current_moby_states); \
    }

/* The lift goes, and comes again when the hero is in Helga's own volume for it. */
#define RESET_HELGAS_LIFT(vars)                                \
    lift = LEVEL_MOBY((vars)->lift);                           \
    if (lift->oclass == MOBY_CLASS_TAXI_LIFT) {                \
        RailLiftVars *lift_vars = (RailLiftVars *)lift->pvars; \
        lift_vars->started = 0;                                \
        lift_vars->comes_at_once = 0;                          \
        lift_vars->volume = (vars)->lift_volume;               \
    }

/* Helga, at the end of her obstacle course: sells the Swingshot. When the hero first talks to her, her lift
   comes, which brings them to the start of the course and back. She is gone once they have the Swingshot; the lift then
   waits until they are in her volume for it. */
void helga_update(struct Moby *m) {
    HelgaVars *vars = (HelgaVars *)m->pvars;
    DialogState *dialog = &vars->dialog;
    struct Moby *lift;
    struct Moby *collected;
    u8 mission;
    s32 *flag;
    Vec4 *hero_pos;
    struct Hero *hero;
    float goal[4];
    float eye[4];
    float way[4];
    float rate;
    float damping;
    float yaw;
    float pitch;
    int looks;

    apply_helga_big_head_cutscene_adjustments(m);
    switch (m->state) {
        case TALKER_STARTS:
            if (gHaveHeliPack[ITEM_SWINGSHOT - ITEM_HELI_PACK] != 0) {
                if (vars->lift != -1) {
                    CALL_HELGAS_LIFT(m, vars)
                }
                DeleteMoby(m);
                return;
            }
            if (MISSION_STATE(m->mission) == MISSION_DONE && vars->lift != -1) {
                CALL_HELGAS_LIFT(m, vars)
            }
            m->light = HERO->moby->light;
            m->state = TALKER_WAITS;
            dialog->name = helga_dialogue_name;
            vars->unk_C8 = 5;
            DialogRequest_Init(m, dialog);
            init_moby_height_range(m);
            break;
        case TALKER_WAITS:
            if (Npc_TryStartDialog(m, dialog)) {
                set_hero_in_front_of_moby_after_scene(2.3f, m);
                m->state = TALKER_TALKS;
                if (vars->lift != -1) {
                    CALL_HELGAS_LIFT(m, vars)
                }
            }
            break;
        case TALKER_TALKS:
            if (kerwan_game_mode != GAME_MODE_CUTSCENE) {
                if (vars->dialog.last_step != TALK_STEP_PAID) {
                    mission_set_done(m->mission);
                    if (vars->lift != -1) {
                        CALL_HELGAS_LIFT(m, vars)
                    }
                    if (vars->checkpoint != -1) {
                        set_checkpoint(&kerwan_cuboids[vars->checkpoint].pos, &kerwan_cuboids[vars->checkpoint].rot);
                    }
                }
                m->state = TALKER_WAITS;
                if (vars->dialog.last_step == TALK_STEP_PAID) {
                    grant_inventory_item(ITEM_SWINGSHOT, 1);
                    queue_dialogue_message(TEXT_BOUGHT_SWINGSHOT, -1);
                    if (vars->collects != -1) {
                        kerwan_current_level_state.mobys.killed[(s16)LEVEL_MOBY(vars->collects)->save_id] =
                            LEVEL_MOBY(vars->collects)->mission + 2;
                        collected = LEVEL_MOBY(vars->collects);
                        /* KEPT: the jump into the loop, for `mission is none, or done since the level was loaded`. */
                        if (collected->mission == MISSION_NONE)
                            goto record;
                        do {
                            mission = collected->mission;
                        } while (0);
                        if (kerwan_mission_state_at_load[mission] != 255 && MISSION_STATE(mission) == MISSION_DONE) {
                            do {
                            record:
                                kerwan_checkpoint_level_state.mobys.killed[(s16)collected->save_id] =
                                    collected->mission + 2;
                            } while (0);
                        }
                        DeleteMoby(&kerwan_mobys[vars->collects]);
                    }
                    if (vars->lift != -1) {
                        RESET_HELGAS_LIFT(vars)
                    }
                    memcard_Save(0, -1);
                    DeleteMoby(m);
                    return;
                }
            } else if (vars->dialog.step == TALK_STEP_PAID && vars->lift != -1) {
                RESET_HELGAS_LIFT(vars)
            }
            break;
    }
    NPC_LOOKS_AROUND(m, vars)
    if (looks) {
        NPC_LOOK_ANGLES(m)
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.5f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS]) {
        vars->head.scale = 2.75f;
    }
    update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

/* ---- Moving ramps ---- */

/* Vars of one plate of a moving ramp */
typedef struct PathMoverVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    LevelPath *path; /* 0x60 */
    f32 distance; /* 0x64 it has gone along the path */
} PathMoverVars;

/* Vars of what sends the plates out */
typedef struct PathMoverSpawnerVars {
    s32 path; /* 0x00 from the level; -1 none */
    s32 timer; /* 0x04 frames until the next plate */
    s32 voice; /* 0x08 the sound of the ramp, -1 none */
} PathMoverSpawnerVars;

#define PATH_MOVER_GAP 2.9f /* between two plates */

extern float path_mover_distance_step MACRO_ADDR; /* per frame; path_mover_spawner_update sets it */
extern char path_mover_spawner_bad_path_format[];

/* A plate of a moving ramp: goes along its path, on which all pieces have the same length, and is gone at the end.
   The hero can ride on it (MobyRide).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002db020. */
void path_mover_update(struct Moby *m) {
    float old_pos[4] __attribute__((aligned(16)));
    float move[4];
    float piece[4];
    PathMoverVars *vars;
    LevelPath *path;
    int point;
    float part;

    *(Vec4 *)old_pos = *(Vec4 *)&m->pos;
    vars = (PathMoverVars *)m->pvars;
    vars->distance += path_mover_distance_step;
    /* Where it would be on a straight path; not used. */
    move[0] = FastCos(m->rot.z) * vars->distance;
    move[1] = FastSin(m->rot.z) * vars->distance;
    *(int *)&move[2] = 0;
    FastVecAdd(move, move, &vars->path->points[0]);
    point = truncate_float_to_s32(vars->distance / vars->path->points[0].w);
    part = IntToFloat(point);
    path = vars->path;
    part = (vars->distance - part * path->points[0].w) / path->points[0].w;
    if (point >= path->count - 2) {
        DeleteMoby(m);
        return;
    }
    FastVecSub(piece, &path->points[point + 1], &path->points[point]);
    FastVecScale(piece, piece, part);
    FastVecAdd(&m->pos, piece, &vars->path->points[point]);
    FastVecSub(move, &m->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, move, &m->rot, &m->rot);
}

/* Makes a plate that starts `distance` along the path and faces its last point. Returns it, or 0.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002db198. */
struct Moby *spawn_path_mover(LevelPath *path, float distance) {
    struct Moby *m = CreateMoby(MOBY_CLASS_MOVING_RAMP_PLATE);
    PathMoverVars *vars;
    MobyRide *ride;
    Vec4 *end;

    if (m != 0) {
        m->update_dist = 128;
        m->draw_dist = 64;
        m->visible = 1;
        m->state = 0;
        vars = (PathMoverVars *)m->pvars;
        m->flags |= MOBY_HAS_BLOCKS;
        copy_hero_light(m);
        qcopy(&m->pos, &path->points[0]);
        clear_vector(&m->rot);
        end = (Vec4 *)((u8 *)path + (path->count - 1) * sizeof(Vec4)) + 1; /* KEPT: the last point */
        m->rot.z = fast_atan2(end->f[0] - m->pos.x, end->f[1] - m->pos.y);
        ride = &vars->ride;
        vars->distance = distance;
        vars->path = path;
        vars->blocks.ride = ride;
        moby_build_matrix(m);
    }
    return m;
}

/* A moving ramp: covers its path with plates at the start, then sends out a new one each time the last has gone 2.9.
   They go 3 a second. It also gives the points of the path their distances.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002db280. */
void path_mover_spawner_update(Moby *moby) {
    PathMoverSpawnerVars *vars = (PathMoverSpawnerVars *)moby->pvars;
    LevelPath *path;
    float distance;
    int i;

    if (moby->state == MOBY_STARTS) {
        if (vars->path == -1) {
            STUB_printf(path_mover_spawner_bad_path_format,
                        *(u16 *)&moby->pose_key /* the low half, so not its index */);
            DeleteMoby(moby);
            return;
        }
        path = kerwan_paths[vars->path];
        path_mover_distance_step = g_frame_time * 3.0f;
        for (i = 0; i < path->count - 2; i++) {
            path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
        }
        vars->timer = 0;
        moby->state = MOBY_RUNS;
        vars->voice = -1;
        for (distance = PATH_MOVER_GAP; distance < path->count * path->points[0].w; distance += PATH_MOVER_GAP) {
            spawn_path_mover(path, distance);
        }
        moby->update_dist = 96;
    }
    if (fast_dec_timer(&vars->timer)) {
        vars->timer = truncate_float_to_s32(PATH_MOVER_GAP / path_mover_distance_step);
        spawn_path_mover(kerwan_paths[vars->path], 0.0f);
    }
    if (!voice_is_playing(moby, vars->voice)) {
        vars->voice = Sound_PlayClassSound(0, VOICE_LOOPS, moby, MOBY_CLASS_MOVING_RAMP_PLATE);
    }
}

/* ---- Big Al ---- */

/* Vars of Big Al. The level gives the numbers. */
typedef struct BigAlVars {
    DialogState dialog; /* 0x000 */
    JointTurn head; /* 0x040 joint 1 */
    JointTurn body; /* 0x0C0 joint 0 */
    s32 faces_hero; /* 0x140 0: he still works with his back to the shop */
    s32 door; /* 0x144 number of the garage door that opens for the hero with the Heli-Pack, -1 none */
    s32 lift; /* 0x148 number of the lift between here and the vendor, -1 none */
    s32 checkpoint; /* 0x14C cuboid in front of him, -1 none */
    Vec4 look_at; /* 0x150 */
    u8 pad160[4];
    s32 watch_timer; /* 0x164 frames that he still looks at the hero */
    s32 look_timer; /* 0x168 frames until the next place to look at */
} BigAlVars;

#define MAP_POINT_BIG_AL 20 /* its state is not 0 once the hero has talked to him */

/* Moby.state of the garage door, as in src/overlays/shared/helicopter_gunship_and_spawners.c */
#define GARAGE_DOOR_CLOSED 0
#define GARAGE_DOOR_OPENS 1

/* KEPT: kerwan_cuboids, with the address made from kerwan_mobys. */
#define LEVEL_CUBOIDS_VIA_MOBYS (((LevelCuboid **)&kerwan_mobys)[0x45])

/* The lift does not wait for the hero to be in its volume. */
#define CALL_BIG_ALS_LIFT(vars)                            \
    other = LEVEL_MOBY((vars)->lift);                      \
    if (other->oclass == MOBY_CLASS_TAXI_LIFT) {           \
        ((RailLiftVars *)other->pvars)->comes_at_once = 1; \
    }

/* KEPT: item_available[ITEM_HELI_PACK], read through a pointer. */
static inline u8 has_heli_pack(void) {
    u8 *items = item_available;
    return items[ITEM_HELI_PACK];
}

/* Big Al in his Robo Shack: puts the Heli-Pack on Clank for bolts, then the garage door to the course opens. After
   the first talk his lift comes. */
void big_al_update(struct Moby *m) {
    BigAlVars *vars = (BigAlVars *)m->pvars;
    struct Moby *other;
    struct Moby *door;
    Vec4 *hero_pos;
    struct Hero *hero;
    float goal[4];
    float eye[4];
    float way[4];
    float rate;
    float damping;
    float yaw;
    float pitch;
    int looks;
    u8 mission;

    attach_shared_manipulator_to_matching_class_moby(m);
    switch (m->state) {
        case TALKER_STARTS:
            if (((MapPoint *)VIA_BASE(global_map_points))[MAP_POINT_BIG_AL].state == MAP_POINT_NOTHING_YET) {
                m->rot.z = FastAddRots(m->rot.z, DEG(180));
                vars->faces_hero = 0;
            } else {
                vars->faces_hero = 1;
            }
            if (MISSION_STATE(m->mission) == MISSION_DONE && vars->lift != -1) {
                CALL_BIG_ALS_LIFT(vars)
            }
            m->light = HERO->moby->light;
            m->state = TALKER_WAITS;
            DialogRequest_Init(m, &vars->dialog);
            init_moby_height_range(m);
            if (gHaveHeliPack[0] != 0) {
                vars->dialog.step = -1;
            }
            break;
        case TALKER_WAITS: {
            if (has_heli_pack() != 0) {
                if (vars->door != -1) {
                    other = LEVEL_MOBY(vars->door);
                    if (other->oclass == MOBY_CLASS_GARAGE_DOOR && other->state == GARAGE_DOOR_CLOSED) {
                        other->state = GARAGE_DOOR_OPENS;
                        kerwan_current_level_state.mobys.killed[(s16)LEVEL_MOBY(vars->door)->save_id] =
                            LEVEL_MOBY(vars->door)->mission + 2;
                        door = LEVEL_MOBY(vars->door);
                        {
                            s32 door_mission = door->mission;
                            u32 row = door_mission & 0xFF; /* KEPT */
                            if (door_mission == MISSION_NONE ||
                                (kerwan_mission_state_at_load[row] != 255 && MISSION_STATE(row) == MISSION_DONE)) {
                                kerwan_checkpoint_level_state.mobys.killed[(s16)door->save_id] = door_mission + 2;
                            }
                        }
                    }
                }
                if (has_heli_pack() != 0 && MISSION_STATE(m->mission) == MISSION_DONE) {
                    break;
                }
            }
            if (Npc_TryStartDialog(m, &vars->dialog)) {
                if (vars->faces_hero == 0) {
                    m->rot.z = FastAddRots(m->rot.z, DEG(180));
                    vars->faces_hero = 1;
                }
                set_hero_in_front_of_moby_after_scene(2.7f, m);
                m->anim_speed = 0.0f;
                m->state = TALKER_TALKS;
            }
            break;
        }
        case TALKER_TALKS:
            if (kerwan_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            m->anim_speed = 1.0f;
            if (vars->dialog.last_step != TALK_STEP_PAID) {
                mission_set_done(m->mission);
                if (vars->lift != -1) {
                    CALL_BIG_ALS_LIFT(vars)
                }
                if (vars->checkpoint != -1) {
                    set_checkpoint(&LEVEL_CUBOIDS_VIA_MOBYS[vars->checkpoint].pos,
                                   &LEVEL_CUBOIDS_VIA_MOBYS[vars->checkpoint].rot);
                }
            }
            m->state = TALKER_WAITS;
            if (vars->dialog.last_step != TALK_STEP_PAID) {
                break;
            }
            grant_inventory_item(ITEM_HELI_PACK, 1);
            queue_dialogue_message(TEXT_GOT_HELI_PACK, -1);
            if (vars->door != -1) {
                other = LEVEL_MOBY(vars->door);
                if (other->oclass == MOBY_CLASS_GARAGE_DOOR && other->state == GARAGE_DOOR_CLOSED) {
                    other->state = GARAGE_DOOR_OPENS;
                    kerwan_current_level_state.mobys.killed[(s16)LEVEL_MOBY(vars->door)->save_id] =
                        LEVEL_MOBY(vars->door)->mission + 2;
                    door = LEVEL_MOBY(vars->door);
                    if (door->mission == MISSION_NONE)
                        goto record;
                    do {
                        mission = door->mission;
                    } while (0);
                    if (kerwan_mission_state_at_load[mission] != 255 && MISSION_STATE(mission) == MISSION_DONE) {
                    record:
                        kerwan_checkpoint_level_state.mobys.killed[(s16)door->save_id] = door->mission + 2;
                    }
                }
            }
            if (vars->checkpoint != -1) {
                set_checkpoint(&LEVEL_CUBOIDS_VIA_MOBYS[vars->checkpoint].pos,
                               &LEVEL_CUBOIDS_VIA_MOBYS[vars->checkpoint].rot);
            }
            memcard_Save(0, -1);
            place_hero(&LEVEL_CUBOIDS_VIA_MOBYS[vars->checkpoint].pos, &LEVEL_CUBOIDS_VIA_MOBYS[vars->checkpoint].rot,
                       HERO_STATE_IDLE, 1);
            break;
    }
    NPC_LOOKS_AROUND(m, vars)
    if (looks) {
        NPC_LOOK_ANGLES(m)
        vars->head.pitch = pitch;
        vars->body.yaw = vars->head.yaw = yaw * 0.5f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS]) {
        vars->head.scale = 2.75f;
    }
    update_joint_turn(m, &vars->head, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, &vars->body, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

/* ---- Robot Qwark ---- */

/* Vars of the Robot Qwark */
typedef struct RobotQwarkVars {
    DialogState dialog; /* 0x00 */
    u8 pad40[12];
    s32 checkpoint; /* 0x4C cuboid, -1 none; -1 here */
} RobotQwarkVars;

enum RobotQwarkState {
    ROBOT_QWARK_STARTS = 0,
    ROBOT_QWARK_WAITS = 1,
    ROBOT_QWARK_TALKS = 2,
    ROBOT_QWARK_BROKEN = 3 /* smokes, for good */
};

/* DialogState.last_step and step. Both are set at the start when the hero met it in an earlier visit. In its list of
   talks 0 starts by itself when they come near, 1 is the first talk with them, and 2 and 3 are the later ones in
   turn. */
enum RobotQwarkStep { ROBOT_QWARK_FIRST_TALK = 1, ROBOT_QWARK_TALKS_AGAIN = 2 };

#define SKILL_POINT_ROBOT_QWARK 5 /* break the Robot Qwark */
#define TALKED_TO_ROBOT_QWARK (special_item_aridia_rocks_gone[4]) /* gSpecialItems[25], KEPT: from a neighbour */
#define MOBY_KILLED_BIT(m) (1 << ((m)->save_id & 0x1F))
#define MOBY_KILLED_WORD(m) (level_moby_killed[g_current_level_index][(short)(m)->save_id >> 5])

extern unsigned char special_item_aridia_rocks_gone[];
extern int kerwan_moby_killed[]; /* the same bits as in level_moby_killed, for this level */

/* Robot Qwark before the obstacle course: talks until the hero has the Swingshot. A blast (Bomb Glove) breaks it,
   which gives a skill point; a broken one stays broken. */
void robot_qwark_update(Moby *m) {
    RobotQwarkVars *vars = (RobotQwarkVars *)m->pvars;
    HitMessage *hit;
    unsigned char kind;
    LevelCuboid *place;
    float velocity[4] __attribute__((aligned(16)));
    float pos[4] __attribute__((aligned(16)));
    float unused[4] __attribute__((aligned(16)));

    if (m->visible != 0 && fast_vec_dist(&m->pos, kerwan_camera_pos) < 26.0f) {
        set_ground_height_band(m);
        m->shadow_range = 21;
    }
    if (kerwan_checkpoint_level_state.mobys.killed[(short)m->save_id] != 0 ||
        (MOBY_KILLED_WORD(m) >> (m->save_id & 0x1F)) & 1) {
        if (m->state != ROBOT_QWARK_BROKEN) {
            m->state = ROBOT_QWARK_BROKEN;
            MobySetAnimation(m, 1, 0);
        }
    }
    hit = (HitMessage *)MobyGetHitMessage(m, -1, 0);
    /* KEPT: `kind`, which is also the number of the broken state. */
    if (hit != 0 && hit->source != 0 && (kind = hit->kind) == HIT_KIND_BLAST &&
        kerwan_checkpoint_level_state.mobys.killed[(short)m->save_id] == 0 &&
        (((MOBY_KILLED_WORD(m) >> (m->save_id & 0x1F)) ^ 1) & 1)) {
        unsigned char *skill_points = gSkillPoints;
        if (skill_points[SKILL_POINT_ROBOT_QWARK] == 0) {
            skill_points[SKILL_POINT_ROBOT_QWARK] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        *(Vec4 *)pos = *(Vec4 *)&m->pos;
        pos[2] += 1.0f;
        ((Vec4 *)velocity)->q = 0;
        spawn_explosion(m, velocity, pos, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, 0, 15.0f, 1, 1, -1, 0);
        m->state = kind; /* ROBOT_QWARK_BROKEN */
        MobySetAnimation(m, 1, 0);
        MOBY_KILLED_WORD(m) |= MOBY_KILLED_BIT(m);
        kerwan_moby_killed[(short)m->save_id >> 5] |= MOBY_KILLED_BIT(m);
    }
    m->hit_slot = MOBY_NO_HIT;
    if (gHaveHeliPack[ITEM_SWINGSHOT - ITEM_HELI_PACK] != 0 && m->state != ROBOT_QWARK_BROKEN) {
        return;
    }
    switch (m->state) {
        case ROBOT_QWARK_STARTS:
            m->light = g_hero.moby->light;
            m->state = ROBOT_QWARK_WAITS;
            DialogRequest_Init(m, &vars->dialog);
            if (TALKED_TO_ROBOT_QWARK != 0) {
                vars->dialog.last_step = ROBOT_QWARK_FIRST_TALK;
                vars->dialog.step = ROBOT_QWARK_TALKS_AGAIN;
            }
            break;
        case ROBOT_QWARK_WAITS:
            if (Npc_TryStartDialog(m, &vars->dialog)) {
                TALKED_TO_ROBOT_QWARK = 1;
                set_hero_in_front_of_moby_after_scene(2.7f, m);
                m->state = ROBOT_QWARK_TALKS;
            }
            break;
        case ROBOT_QWARK_TALKS:
            if (kerwan_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            m->state = ROBOT_QWARK_WAITS;
            if (vars->dialog.last_step == ROBOT_QWARK_TALKS_AGAIN && vars->checkpoint != -1) {
                place = &kerwan_cuboids[vars->checkpoint];
                set_checkpoint(&place->pos, &place->rot);
            }
            break;
        case ROBOT_QWARK_BROKEN:
            velocity[0] = FastCos(random_angle_radians()) * (random_float_between(0.0f, 0.25f) * g_frame_time);
            velocity[1] = FastSin(random_angle_radians()) * (random_float_between(0.0f, 0.25f) * g_frame_time);
            velocity[2] = 0.0f;
            pos[0] =
                FastCos(random_angle_radians()) * random_float_between(0.0f, 0.5f) * random_float_between(0.0f, 1.0f);
            pos[1] =
                FastSin(random_angle_radians()) * random_float_between(0.0f, 0.5f) * random_float_between(0.0f, 1.0f);
            pos[2] = 0.0f;
            add_vectors(unused, pos, &m->pos); /* pos += m->pos */
            if (random_integer_below(3) == 0) {
                spawn_growing_particle(pos, velocity, 0x20202020, 0x7F7F7F, 157500.0f,
                                       scale_ticks(random_int_between(60, 120)));
            }
            break;
    }
}

/* Parts of garage_door_update (helicopter_gunship_and_spawners.c) that jump into each other. */
INCLUDE_ASM("asm/overlays", func_L03_002DDE38);
INCLUDE_ASM("asm/overlays", func_L03_002DDE9C);

/* ---- Lift ---- */

enum RailLiftState {
    LIFT_STARTS = 0,
    LIFT_STANDS = 1,
    LIFT_SEATS_HERO = 2, /* the hero goes to their place on it */
    LIFT_FLIES = 3
};

/* RailLiftVars.question */
enum LiftQuestion { LIFT_TO_VENDOR = 1, LIFT_TO_BIG_AL = 2, LIFT_TO_COURSE_START = 3, LIFT_TO_COURSE_END = 4 };

/* 1 if this is a lift that the hero may use.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002dcb30. */
int is_rail_lift_started(struct Moby *moby) {
    RailLiftVars *vars = (RailLiftVars *)moby->pvars;
    if (moby->oclass != MOBY_CLASS_TAXI_LIFT) {
        return 0;
    }
    if (moby->state && vars->started == 1) {
        return 1;
    }
    return 0;
}

/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L03_002DDF10);

/* Asks the hero whether they want to go to the other end, and keeps the text on the screen. */
void update_rail_lift_help_and_hud(Moby *m, int question) {
    RailLiftVars *vars = (RailLiftVars *)m->pvars;
    int hud;
    switch (question) {
        case LIFT_TO_VENDOR:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_RETURN_TO_VENDOR);
            break;
        case LIFT_TO_BIG_AL:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_VISIT_BIG_AL);
            break;
        case LIFT_TO_COURSE_START:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_GO_TO_COURSE_START);
            break;
        case LIFT_TO_COURSE_END:
            try_set_help_message(HELP_ASKS_TAXI, TEXT_ASK_GO_TO_COURSE_END);
            break;
        default:
            try_set_help_message(HELP_ASKS_TAXI, -1);
            break;
    }
    hud = vars->hud;
    if (hud == -1) {
        vars->hud = show_hud_element(HUD_SLOT_TEXT, 0, (int)init_hud_counter_short, (int)update_text_hud,
                                     (int)draw_text_hud, 0, 0);
    } else {
        hud_keep_visible(hud, 10);
    }
}

void update_rail_lift_oscillation(Moby *m);

/* Lift: a taxi between two places, one path each way. It is hidden until the hero needs it: then it comes to the end
   away from the hero and flies to them. From then on it is always at the hero's end, and takes them to the other when
   they press Triangle on it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/entities/002c9eb8.c, FUN_L03_002dccc0. */
void rail_lift_update(struct Moby *m) {
    RailLiftVars *vars = (RailLiftVars *)m->pvars;
    Vec4 old_pos, old_rot, move;
    s32 hero_near_0, lift_near_0; /* nearer to end 0 than to end 1 */

    if (vars->path[0] == -1 || vars->path[1] == -1) {
        return;
    }
    set_moby_map_point_state(m, is_rail_lift_started(m));
    qcopy(&old_pos, &m->pos);
    old_rot = *(Vec4 *)&m->rot;
    fast_dec_timer(&vars->rest_timer);
    switch (m->state) {
        case LIFT_STARTS:
            m->command = vars->start_end;
            qcopy(&m->pos, &kerwan_paths[vars->path[m->command]]->points[0]);
            vars->hud = -1;
            vars->rest_timer = 0;
            m->state = LIFT_STANDS;
            m->update_dist = 255;
            m->draw_dist = 255;
            break;
        case LIFT_STANDS:
            hero_near_0 = fast_vec_dist(&g_hero.motion.pos, &kerwan_paths[vars->path[0]]->points[0]) <
                          fast_vec_dist(&g_hero.motion.pos, &kerwan_paths[vars->path[1]]->points[0]);
            lift_near_0 = fast_vec_dist(&m->pos, &kerwan_paths[vars->path[0]]->points[0]) <
                          fast_vec_dist(&m->pos, &kerwan_paths[vars->path[1]]->points[0]);
            if (!vars->started) {
                if (vars->comes_at_once || is_point_in_cuboid(&g_hero.motion.pos, vars->volume)) {
                    m->collision = m->pclass->collision;
                    m->command = hero_near_0; /* the end where the hero is not */
                    m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    *(Vec4 *)&m->pos = *(Vec4 *)&kerwan_paths[vars->path[hero_near_0]]->points[0];
                    m->state = LIFT_FLIES;
                    vars->flight.point = 1;
                    vars->started = 1;
                    vars->ready = 0;
                    break;
                }
            }
            if (!vars->started) {
                m->collision = 0;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            } else if (vars->ready && is_hero_on_moby(m)) {
                update_rail_lift_help_and_hud(m, vars->question[m->command ^ 1]);
                if ((pad0_pressed & PAD_TRIANGLE) && kerwan_help_message_owner == HELP_ASKS_TAXI) {
                    request_hero_target_pose_v(&m->pos, m->rot.z, 0);
                    m->command ^= 1;
                    vars->flight.point = 1;
                    vars->ready = 0;
                    m->state = LIFT_SEATS_HERO;
                }
            } else if (hero_near_0 != lift_near_0) {
                m->state = LIFT_FLIES;
                m->command ^= 1;
                vars->flight.point = 1;
                vars->ready = 0;
            }
            break;
        case LIFT_SEATS_HERO:
            if (!get_hero_target_pose_status()) {
                m->state = LIFT_FLIES;
            }
            break;
        case LIFT_FLIES:
            if (is_hero_on_moby(m)) {
                g_hero.jump_lock_timer = 4; /* they cannot jump off */
                g_hero.carried_timer = 4;
            }
            if (advance_moby_along_rail_path(m, vars->path[m->command], &vars->voice)) {
                m->state = LIFT_STANDS;
                vars->rest_timer = scale_ticks(15);
            }
            break;
    }
    update_rail_lift_oscillation(m);
    FastVecSub(&move, &m->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &move, &old_rot, &m->rot);
    if (!is_hero_on_moby(m) && vec_distance_xy(&m->pos, &g_hero.motion.pos) > 2.0f && vars->rest_timer == 0) {
        vars->ready = 1;
    }
}

extern float kerwan_rail_lift_bob_height SDATA(kerwan_rail_lift_bob_height); /* these are as for the taxi: 0.2 */
extern float kerwan_rail_lift_bob_rate_deg SDATA(kerwan_rail_lift_bob_rate_deg); /* 120 per second */
extern float kerwan_rail_lift_rock_amplitude SDATA(kerwan_rail_lift_rock_amplitude); /* 4.5 degrees, in radians */
extern float kerwan_rail_lift_rock_rate_a_deg SDATA(kerwan_rail_lift_rock_rate_a_deg); /* 70 */
extern float kerwan_rail_lift_rock_rate_b_deg SDATA(kerwan_rail_lift_rock_rate_b_deg); /* 100 */

/* The lift bobs and rocks as the taxi does (update_taxi_bobbing_and_rocking). */
void update_rail_lift_oscillation(Moby *m) {
    RailLiftVars *vars = (RailLiftVars *)m->pvars;
    bob_moby(kerwan_rail_lift_bob_height, kerwan_rail_lift_bob_rate_deg * DEG_TO_RAD * g_frame_time, m,
             &vars->bob_offset, &vars->bob_phase);
    wobble_moby(m, &vars->rock_phase_a, &vars->rock_phase_b, kerwan_rail_lift_rock_amplitude,
                kerwan_rail_lift_rock_rate_a_deg * DEG_TO_RAD * g_frame_time,
                kerwan_rail_lift_rock_rate_b_deg * DEG_TO_RAD * g_frame_time);
}

/* ---- Hints of the Helpdesk ---- */

/* gSpecialItems of Kerwan. TALKED_TO_ROBOT_QWARK is 25. */
#define SPECIAL_KERWAN_PLACE 24 /* was in place_volume (which place: not known); a mission asks for it */
#define SPECIAL_JUMPS_DONE 26 /* has passed the first jumps: no more hints for them */

#define SKILL_POINT_ROBO_SHACK_SIGN 3 /* stand on the sign of the Robo Shack */

#define ITEM_DEFS 37
#define HINT_MAP_AFTER 0x34BC0 /* an hour, in frames at 60 Hz */

/* Vars of the hints. All `..._volume` are cuboids from the level, -1 none. */
typedef struct TutorialHintVars {
    s32 glide_volume; /* 0x00 */
    s32 unk_04[2]; /* 0x04 -1 in the level; nothing reads them, nor the other unknown ones */
    s32 boost_jump_volume; /* 0x0C */
    s32 unk_10[2]; /* 0x10 -1 in the level; not read here */
    s32 stretch_jump_volume; /* 0x18 */
    s32 unk_1C[2]; /* 0x1C -1 in the level; not read here */
    s32 slot_volume; /* 0x24 at the bottom of the jump slot */
    s32 map_volume; /* 0x28 */
    s32 zipline_volume; /* 0x2C */
    s32 slot_top_volume; /* 0x30 */
    s32 swing_end_volume; /* 0x34 */
    s32 look_volume; /* 0x38 */
    s32 blaster_volume; /* 0x3C */
    s32 moving_slot_volume; /* 0x40 */
    s32 camera_volume; /* 0x44 */
    s32 unk_48[2]; /* 0x48 31 (as camera_volume) and 29 in the level; not read here */
    s32 slot_jumps; /* 0x50 jumps at the bottom of the slot */
    s32 swings; /* 0x54 times the hero let go of the Swingshot */
    s32 jump_timer; /* 0x58 frames until another jump counts */
    s32 unk_5C[5]; /* 0x5C -1, -1, -1, 0, 0 in the level; not read here */
    s32 place_volume; /* 0x70 */
    s32 sign_volume; /* 0x74 on the sign of the Robo Shack */
    s32 jumps_end_volume; /* 0x78 behind the first jumps */
    s32 quick_select_volume; /* 0x7C */
} TutorialHintVars;

extern MoveUsage usage_stats[];
extern MoveUsage help_records[];
extern unsigned char gHavePersuader[];
#define GOT_SWINGSHOT ((gHavePersuader + 17)[0] != 0) /* items_acquired[ITEM_SWINGSHOT], KEPT: from a neighbour */
extern int gameplay_event_frame_count MACRO_ADDR;
extern HelpState kerwan_help_popup_state;
extern Moby *kerwan_updated_mobys MACRO_ADDR;
extern int kerwan_look_stat_count MACRO_ADDR; /* times the hero looked around for a second */
extern int kerwan_look_stat_timer MACRO_ADDR; /* -1: that second is over */
extern ItemDef kerwan_item_defs[];

#if defined(VERSION_US) || defined(VERSION_PAL_V1) || defined(VERSION_JP)
/* The place of the hero from hero_pos; v2.00 has it from g_hero. The same address, but other code. */
#define HINT_HERO_POS VIA_BASE(hero_pos)
#else
#define HINT_HERO_POS (&HERO->motion.pos)
#endif

#define HERO_IS_IN(volume) (is_point_in_cuboid(HINT_HERO_POS, volume) != 0)
#define HERO_MODE ((unsigned int)HERO->state.control_mode)
#define HERO_IS_ON_FEET (HERO_MODE < HERO_MODE_FALL || HERO_MODE == HERO_MODE_NO_CONTROL)
#define HELP_IS_CLOSED (kerwan_help_popup_state.state == HELP_CLOSED && kerwan_help_popup_state.pending == -1)

/* Counts the first use of something: COUNT_USE of usage_stats.h without its limit. */
#define COUNT_FIRST_USE(usage)                                                                   \
    {                                                                                            \
        int now;                                                                                 \
        (usage).count++;                                                                         \
        now = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;                         \
        if ((usage).last_time < now) {                                                           \
            (usage).last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;       \
        }                                                                                        \
        (usage).level_mask = (usage).level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE; \
    }

/* Hints for the moves and gadgets that Kerwan teaches. Each is given at its place, when the hero is on their feet and
   no help is open; most of them once in the game. Also counts what the hero has learned, and gives the skill point for
   standing on the sign of the Robo Shack. */
void TutorialHintTriggerUpdate(Moby *moby) {
    TutorialHintVars *vars = (TutorialHintVars *)moby->pvars;

    fast_dec_timer(&vars->jump_timer);
    switch (moby->state) {
        case MOBY_STARTS:
            vars->slot_jumps = 0;
            vars->swings = 0;
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (HERO_IS_IN(vars->jumps_end_volume) && HERO_IS_ON_FEET) {
                /* KEPT: gSpecialItems through a pointer, each time. */
                unsigned char *special_items = VIA_BASE(gSpecialItems);
                special_items[SPECIAL_JUMPS_DONE] = 1;
            }

            /* The three jumps with the Heli-Pack: again after each death, until the hero has got past them. */
            {
                unsigned char *special_items = VIA_BASE(gSpecialItems);
                if (special_items[SPECIAL_JUMPS_DONE] == 0) {
                    if (HERO_IS_IN(vars->glide_volume) && HERO_IS_ON_FEET && HELP_IS_CLOSED) {
                        if (!(help_records[HELP_RECORD_GLIDE].level_mask & USAGE_ANYWHERE)) {
                            help_request(HELP_GLIDE, HELP_RECORD_GLIDE);
                        }
                    }
                    if (HERO_IS_IN(vars->boost_jump_volume) && HERO_IS_ON_FEET && HELP_IS_CLOSED) {
                        if (!(help_records[HELP_RECORD_BOOST_JUMP].level_mask & USAGE_ANYWHERE)) {
                            help_request(HELP_BOOST_JUMP, HELP_RECORD_BOOST_JUMP);
                        }
                    }
                    if (HERO_IS_IN(vars->stretch_jump_volume) && HERO_IS_ON_FEET && HELP_IS_CLOSED) {
                        if (!(help_records[HELP_RECORD_STRETCH_JUMP].level_mask & USAGE_ANYWHERE)) {
                            help_request(HELP_STRETCH_JUMP, HELP_RECORD_STRETCH_JUMP);
                        }
                    }
                }
            }

            /* Jump slot: once, after the sixth jump at its bottom (or the twelfth, if help was open) without
               having been at the top. jump_timer keeps one jump from counting more than once. */
            if (HERO_IS_IN(vars->slot_top_volume)) {
                if (usage_stats[USAGE_JUMP_SLOT].count == 0 && HERO_IS_ON_FEET) {
                    COUNT_FIRST_USE(usage_stats[USAGE_JUMP_SLOT])
                }
            }

            if (HERO_IS_IN(vars->slot_volume) && usage_stats[USAGE_JUMP_SLOT].count == 0 &&
                HERO_MODE >= HERO_MODE_FALL && HERO_MODE != HERO_MODE_NO_CONTROL && vars->jump_timer == 0) {
                vars->slot_jumps++;
                vars->jump_timer = scale_ticks(60);
            } else if (vars->jump_timer != 0) {
                if (HERO_IS_ON_FEET) {
                    vars->jump_timer = 0;
                }
            }

            if (HERO_IS_IN(vars->slot_volume) && usage_stats[USAGE_JUMP_SLOT].count == 0 && HERO_IS_ON_FEET &&
                vars->slot_jumps % 6 == 0 && vars->slot_jumps != 0 && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_JUMP_SLOT].count == 0) {
                    help_request(HELP_JUMP_SLOT, HELP_RECORD_JUMP_SLOT);
                }
            }

            /* Map: after an hour of play since the last frame in a level that has its map (USAGE_MAP). */
            if (HERO_IS_IN(vars->map_volume) && HERO_IS_ON_FEET && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_MAP_OF_PLANET].count == 0) {
                    int elapsed =
                        scale_ticks(gameplay_event_frame_count) - usage_stats[USAGE_MAP].last_time * USAGE_TIME_UNIT;
                    if (scale_ticks(HINT_MAP_AFTER) < elapsed) {
                        help_request(HELP_MAP_OF_PLANET, HELP_RECORD_MAP_OF_PLANET);
                    }
                }
            }

            /* Aim the Blaster: with more than 20 shots and no enemy within 8. */
            {
                Moby *other;
                int enemies = 0;
                for (other = kerwan_updated_mobys; other != 0; other = other->next) {
                    if (other->pclass != 0 && other->pclass->type == MOBY_TYPE_CREATURE &&
                        vec_distance_xy(&other->pos, &HERO->motion.pos) < 8.0f) {
                        enemies++;
                    }
                }

                if (HERO_IS_IN(vars->blaster_volume) && enemies == 0 && HERO_IS_ON_FEET &&
                    HERO->state.current != HERO_STATE_LOOK_WITH_WEAPON &&
                    gHaveHeliPack[ITEM_BLASTER - ITEM_HELI_PACK] != 0 && get_ammo(ITEM_BLASTER) >= 21 &&
                    HELP_IS_CLOSED && help_records[HELP_RECORD_AIM_BLASTER].count == 0 &&
                    usage_stats[USAGE_AIM].count == 0) {
                    help_request(HELP_AIM_BLASTER, HELP_RECORD_AIM_BLASTER);
                } else if (HERO->state.current == HERO_STATE_LOOK_WITH_WEAPON) {
                    COUNT_USE(usage_stats[USAGE_AIM])
                }
            }

            /* Look around: when they did it less than three times; then, while they do it, with a weapon. */
            if (HERO_IS_IN(vars->look_volume) && HERO_IS_ON_FEET && kerwan_look_stat_count < 3 && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_LOOK_AROUND].count == 0) {
                    help_request(HELP_LOOK_AROUND, HELP_RECORD_LOOK_AROUND);
                }
            }

            if (HERO_IS_IN(vars->look_volume) && HERO_IS_ON_FEET && HERO->state.current == HERO_STATE_LOOK &&
                kerwan_look_stat_timer == -1 && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_LOOK_AROUND].count != 0 &&
                    help_records[HELP_RECORD_LOOK_AROUND_WEAPONS].count == 0) {
                    help_request(HELP_LOOK_AROUND_WEAPONS, HELP_RECORD_LOOK_AROUND_WEAPONS);
                }
            }

            if (HERO_IS_IN(vars->moving_slot_volume) && HERO_IS_ON_FEET && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_MOVING_JUMP_SLOT].count == 0) {
                    help_request(HELP_MOVING_JUMP_SLOT, HELP_RECORD_MOVING_JUMP_SLOT);
                }
            }

            if (kerwan_game_mode == GAME_MODE_PLAY && GOT_SWINGSHOT && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_GOT_SWINGSHOT].count == 0) {
                    help_request(HELP_GOT_SWINGSHOT, HELP_RECORD_GOT_SWINGSHOT);
                }
            }

            /* Swingshot: when the hero let go three times and never got to the other side. */
            if (HERO_IS_IN(vars->swing_end_volume)) {
                if (usage_stats[USAGE_SWINGSHOT].count == 0 && HERO_IS_ON_FEET) {
                    COUNT_FIRST_USE(usage_stats[USAGE_SWINGSHOT])
                }
            }

            if (HERO->swingshot_released != 0 && usage_stats[USAGE_SWINGSHOT].count == 0) {
                HERO->swingshot_released = 0;
                vars->swings++;
            }
            if (usage_stats[USAGE_SWINGSHOT].count == 0 && HERO_IS_ON_FEET && vars->swings >= 3 && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_HOLD_SWINGSHOT].count == 0) {
                    help_request(HELP_HOLD_SWINGSHOT, HELP_RECORD_HOLD_SWINGSHOT);
                }
            }

            /* Zip line: when the hero swings the wrench below it and was never on one. */
            if (HERO->state.current == HERO_STATE_ZIPLINE) {
                if (usage_stats[USAGE_ZIPLINE].count == 0) {
                    COUNT_FIRST_USE(usage_stats[USAGE_ZIPLINE])
                }
            }

            if (HERO_IS_IN(vars->zipline_volume) && usage_stats[USAGE_ZIPLINE].count == 0 &&
                HERO_MODE == HERO_MODE_ATTACK && HERO->items[0].item_id == ITEM_WRENCH && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_ZIPLINE].count == 0) {
                    help_request(HELP_ZIPLINE, HELP_RECORD_ZIPLINE);
                }
            }

            if (HERO_IS_IN(vars->camera_volume) && HERO_IS_ON_FEET && HELP_IS_CLOSED) {
                if (help_records[HELP_RECORD_CENTER_CAMERA].count == 0) {
                    help_request(HELP_CENTER_CAMERA, HELP_RECORD_CENTER_CAMERA);
                }
            }

            /* Quick select: with two things for the hand, not counting the wrench and the Drone Device. */
            if (HERO_IS_IN(vars->quick_select_volume) && HERO_MODE < HERO_MODE_FALL) {
                if (help_records[HELP_RECORD_QUICK_SELECT].count == 0 && usage_stats[USAGE_QUICK_SELECT].count == 0) {
                    int count = 0;
                    int i;
                    for (i = 0; i < ITEM_DEFS; i++) {
                        if (kerwan_item_defs[i].slot == 0 && i != ITEM_WRENCH && i != ITEM_DRONE_DEVICE) {
                            if (VIA_BASE(item_available)[i] != 0) {
                                count++;
                            }
                        }
                    }
                    if (count >= 2) {
                        help_request(HELP_QUICK_SELECT, HELP_RECORD_QUICK_SELECT);
                    }
                }
            }

            if (HERO_IS_IN(vars->place_volume)) {
                unsigned char *special_items = VIA_BASE(gSpecialItems);
                special_items[SPECIAL_KERWAN_PLACE] = 1;
            }
            if (HERO_IS_IN(vars->sign_volume)) {
                unsigned char *skill_points = VIA_BASE(gSkillPoints);
                if (skill_points[SKILL_POINT_ROBO_SHACK_SIGN] == 0) {
                    skill_points[SKILL_POINT_ROBO_SHACK_SIGN] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
            }
            break;
    }
}

/* ---- Effects of the scenes ---- */

/* Vars of the moby that adds particles to scenes: none. Its scenes: */
#define SCENE_SMOKE 3 /* smoke at two points of actor 3 */
#define SCENE_INFOBOT_IS_ACTOR_2 4
#define SCENE_INFOBOT_IS_ACTOR_0 10

/* Particles in scenes: sparks of the Infobot in 4 and 10, and two trails in 3, from tick 900 to 10000.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/vendor/002df520.c, FUN_L03_002e01d0. */
void kerwan_cutscene_effects_update(Moby *m) {
    Moby *actor;
    float from[4];
    float to[4];
    Vec4 zero;

    switch (m->state) {
        case MOBY_STARTS:
            m->update_dist = 255;
            m->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (kerwan_game_mode != GAME_MODE_CUTSCENE) {
                break;
            }
            if (kerwan_cutscene_state.scene == SCENE_INFOBOT_IS_ACTOR_2 ||
                kerwan_cutscene_state.scene == SCENE_INFOBOT_IS_ACTOR_0) {
                int scene = kerwan_cutscene_state.scene;
                int infobot;
                infobot = 0;
                if (scene == SCENE_INFOBOT_IS_ACTOR_2) {
                    infobot = 2;
                } else if (scene == SCENE_INFOBOT_IS_ACTOR_0) {
                    infobot = 0;
                }
                spawn_infobot_glow(kerwan_cutscene_state.mobys[infobot]);
            }
            if (kerwan_game_mode != GAME_MODE_CUTSCENE || kerwan_cutscene_state.scene != SCENE_SMOKE) {
                break;
            }
            if (kerwan_cutscene_state.frame < scale_ticks(900)) {
                break;
            }
            if (kerwan_cutscene_state.frame > scale_ticks(10000)) {
                break;
            }
            actor = kerwan_cutscene_state.mobys[3];
            if (actor == 0) {
                break;
            }
            zero.q = 0;
            moby_point_position(actor, 0, from);
            moby_point_position(actor, 1, to);
            spawn_growing_particle(from, &zero, 0x7F7F7F7F, 0x7F7F7F, random_float_between(0.25f, 0.5f) * 210000.0f,
                                   scale_ticks(random_int_between(45, 60)));
            spawn_growing_particle(to, &zero, 0x407F7F7F, 0x7F7F7F, random_float_between(0.25f, 0.5f) * 210000.0f,
                                   scale_ticks(random_int_between(45, 60)));
            break;
    }
}

/* ---- Lamppost ---- */

enum LamppostState { LAMPPOST_STARTS = 0, LAMPPOST_STANDS = 1, LAMPPOST_BREAKS = 2 };

/* Lamppost: any hit that hurts breaks it, for bolts. */
void lightpost_update(Moby *m) {
    int is_hit = 0;
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
    switch (m->state) {
        case LAMPPOST_STARTS:
            m->state = LAMPPOST_STANDS;
            break;
        case LAMPPOST_STANDS:
            if (hit != 0 && hit->damage > 0.0f) {
                is_hit = 1;
            }
            if (is_hit) {
                m->state = LAMPPOST_BREAKS;
            }
            break;
        case LAMPPOST_BREAKS:
            Moby_PlaySound(0, 0, (int)m);
            spawn_proximity_gated_bolts(m);
            spawn_moby_break_fragments(m, MOBY_CLASS_LAMPPOST_PIECE, 1, MOBY_CLASS_LAMPPOST_PIECE, 1, 1, 2);
            spawn_moby_from_placement(m, MOBY_CLASS_LAMPPOST_STUMP);
            DeleteMoby(m);
            break;
    }
}

/* ---- Camera with a fixed direction (camera id 14) ---- */

/* What it looks at */
typedef struct FixedViewLook {
    f32 pos[3]; /* 0x00 the hero's place at the start; the last goes on after the hero's height. Not read */
    f32 velocity; /* 0x0C of pos[2] */
    Moby *hero; /* 0x10 not read here */
    f32 height; /* 0x14 above the hero */
    u8 pad18[8];
} FixedViewLook;

/* Where it is */
typedef struct FixedViewOffset {
    f32 distance; /* 0x00 behind the hero */
    u8 pad04[4];
    f32 distance_goal; /* 0x08 the same number; not read here */
    u8 pad0C[4];
    f32 height; /* 0x10 above the hero */
    u8 pad14[12];
} FixedViewOffset;

typedef struct FixedViewDirection {
    Vec4 forward; /* 0x00 the direction from the level */
    Vec4 view; /* 0x10 where it looks at the start */
    s32 unk_20[5]; /* 0x20 only set to 0 */
    f32 hero_z; /* 0x34 the hero's height; it stays as it is during a jump */
} FixedViewDirection;

/* The state of that camera: it always looks the way the level says, from a place behind and above the hero. */
typedef struct FixedViewCameraState {
    Vec4 target; /* 0x00 the hero's place, behind by a spring */
    f32 velocity[4]; /* 0x10 */
    f32 stiffness; /* 0x20 */
    f32 damping; /* 0x24 */
    f32 max_speed; /* 0x28 0: no limit */
    u8 pad2C[4];
    s32 unk_30; /* 0x30 only set, to 120 ticks */
    u8 pad34[124];
    FixedViewLook look; /* 0xB0 */
    FixedViewOffset offset; /* 0xD0 */
    FixedViewDirection direction; /* 0xF0 */
} FixedViewCameraState;

/* CameraInfo of this camera: what comes after the first 0x20 is its own. */
typedef struct FixedViewCameraInfo {
    u8 info[32];
    f32 distance; /* 0x20 */
    f32 height; /* 0x24 */
} FixedViewCameraInfo;

extern CameraDef *kerwan_camera_descriptors MACRO_ADDR;
extern float camera_target_height_stiffness SDATA(camera_target_height_stiffness); /* 0.005 */
extern float camera_target_height_damping SDATA(camera_target_height_damping); /* 0.2 */
extern float Cam_InterpValues(void *, float, float, float, float, float);

#define CAMERA_STATE(camera) ((FixedViewCameraState *)(camera)->state_buf)
#define CAMERA_DEF_ANGLES 0x10 /* in a CameraDef: for this camera, its three angles */

/* Puts the camera at its place at once: behind and above the hero, with its view on a point above them.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l03/gameplay/vendor/002df520.c, FUN_L03_002eb7e0. */
void fixed_view_camera_place(Camera *camera) {
    FixedViewCameraState *state = CAMERA_STATE(camera);
    FixedViewLook *target = &state->look;
    FixedViewDirection *direction = &state->direction;
    Vec4 *view = &state->direction.view;
    float back[4];
    float up[4];
    float pos[4];
    float look[4];
    float dir[4];

    vec_scale_to_length(up, &g_hero.gravity_dir, -state->offset.height);
    vec_scale_to_length(back, &direction->forward, -state->offset.distance);
    FastVecAdd(pos, &g_hero.motion.pos, up);
    FastVecAdd(&camera->pos, pos, back);
    vec_scale_to_length(look, &g_hero.gravity_dir, -target->height);
    FastVecAdd(look, &g_hero.motion.pos, look);
    FastVecSub(dir, look, &camera->pos);
    vec_scale_to_length(view, dir, 1.0f);
    vec_scale_to_length(&camera->basis[0], view, 1.0f);
    vec_scale_to_length(camera->type_data, &camera->basis[0], 1.0f);
    qcopy(&camera->basis[0], camera->type_data);
    FastVecCross(&camera->basis[1], &camera->basis[0], &g_hero.gravity_dir);
    vec_scale_to_length(&camera->basis[1], &camera->basis[1], -1.0f);
    FastVecCross(&camera->basis[2], &camera->basis[1], &camera->basis[0]);
}

/* CameraType.activate: takes the distance, the height and the direction from the level. */
void fixed_view_camera_activate(Camera *camera) {
    struct Hero *hero = &g_hero;
    FixedViewCameraInfo *info = (FixedViewCameraInfo *)kerwan_camera_descriptors[camera->def_index].info;
    /* KEPT: the state read again for each part. */
    FixedViewLook *look;
    FixedViewOffset *offset;
    FixedViewCameraState *state;
    FixedViewCameraState *timed;
    FixedViewDirection *direction;
    CameraDef *defs;
    float distance, height;
    float buf[16]; /* the matrix of the angles, and in the last row the angles themselves */
    look = &CAMERA_STATE(camera)->look;
    look->height = 1.5f;
    look->hero = hero->moby;
    qcopy(look->pos, &hero->motion.pos);
    *(int *)&look->velocity = 0;
    offset = &CAMERA_STATE(camera)->offset;
    distance = info->distance;
    offset->distance_goal = distance;
    offset->distance = distance;
    offset->height = info->height;
    state = CAMERA_STATE(camera);
    *(s32 *)&state->max_speed = 0;
    state->stiffness = 0.01f;
    state->damping = 0.2f;
    clear_vector(state->velocity);
    qcopy(&state->target, &hero->motion.pos);
    timed = CAMERA_STATE(camera);
    timed->unk_30 = scale_ticks(120);
    defs = kerwan_camera_descriptors;
    direction = &CAMERA_STATE(camera)->direction;
    direction->unk_20[4] = 0;
    direction->unk_20[2] = 0;
    direction->unk_20[3] = 0;
    height = hero->motion.pos.f[2];
    direction->unk_20[0] = 0;
    direction->hero_z = height;
    direction->unk_20[1] = 0;
    {
        /* KEPT: the address of the angles as a number, in these steps. */
        int angles = camera->def_index * (int)sizeof(CameraDef);
        angles += (int)defs;
        angles += CAMERA_DEF_ANGLES;
        buf[12] = *(float *)(angles + 0);
        buf[13] = *(float *)(angles + 4);
        buf[14] = *(float *)(angles + 8);
    }
    *(int *)(buf + 15) = 0;
    euler_rotation_basis(buf, buf + 12);
    qcopy(&direction->forward, buf);
    fixed_view_camera_place(camera);
    camera->transition_state = CAMERA_TRANSITION_NONE;
    l03_camera.blend.orbit.frames = 120;
}

/* Goes after the hero with a spring. In a jump it keeps its height. */
void fixed_view_camera_follow(Camera *camera) {
    FixedViewCameraState *state = CAMERA_STATE(camera);
    FixedViewOffset *offset = &state->offset;
    FixedViewDirection *direction = &state->direction;
    struct Hero *hero = &g_hero;
    float back[4];
    float up[4];
    float pos[4];
    struct Hero *hero_again; /* KEPT */
    if (hero->camera_id != HERO_CAMERA_JUMP || hero->state.current == HERO_STATE_WALL_JUMP) {
        direction->hero_z = hero->motion.pos.f[2];
    }
    vec_scale_to_length(up, &g_hero.gravity_dir, -offset->height);
    vec_scale_to_length(back, &direction->forward, -offset->distance);
    hero_again = &g_hero;
    state->target.f[0] = Cam_InterpValues(&state->velocity[0], state->target.f[0], hero_again->motion.pos.f[0],
                                          state->stiffness, state->damping, state->max_speed);
    state->target.f[1] = Cam_InterpValues(&state->velocity[1], state->target.f[1], hero_again->motion.pos.f[1],
                                          state->stiffness, state->damping, state->max_speed);
    state->target.f[2] = Cam_InterpValues(&state->velocity[2], state->target.f[2], direction->hero_z, state->stiffness,
                                          state->damping, state->max_speed);
    FastVecAdd(pos, &state->target, up);
    FastVecAdd(pos, pos, back);
    camera->pos.x = pos[0];
    camera->pos.y = pos[1];
    camera->pos.z = pos[2];
}

/* Turns the view to the point above where the camera has the hero. */
void fixed_view_camera_turn(Camera *camera) {
    FixedViewCameraState *state = CAMERA_STATE(camera);
    FixedViewLook *target = &state->look;
    float dir[4];
    float look[4];
    float up[4];
    qcopy(look, &state->target);
    target->pos[2] = Cam_InterpValues(&state->look.velocity, target->pos[2], g_hero.motion.pos.f[2],
                                      camera_target_height_stiffness, camera_target_height_damping, 0.0f);
    vec_scale_to_length(up, &l03_camera.follow.up_target, target->height);
    FastVecAdd(look, up, look);
    FastVecSub(dir, look, &camera->pos);
    vec_scale_to_length(&camera->basis[0], dir, 1.0f);
    qcopy(camera->type_data, &camera->basis[0]);
    FastVecCross(&camera->basis[1], &camera->basis[0], &l03_camera.follow.up);
    vec_scale_to_length(&camera->basis[1], &camera->basis[1], 1.0f);
    FastVecCross(&camera->basis[2], &camera->basis[1], &camera->basis[0]);
}

/* CameraType.check: not while the hero falls or is in a jump (-1), else the rule of the camera decides (0). */
int fixed_view_camera_check(void) {
    struct Hero *hero = &g_hero;

    if (hero->camera_id != HERO_CAMERA_JUMP || hero->state.current == HERO_STATE_WALL_JUMP) {
        if (hero->state.current != HERO_STATE_FALL) {
            goto none;
        }
    }
    return -1;
none:
    return 0;
}

/* CameraType.update: moves the camera, then turns it. */
void fixed_view_camera_update(Camera *camera) {
    fixed_view_camera_follow(camera);
    empty_function(camera);
    fixed_view_camera_turn(camera);
}

/* CameraType.exit: hands over to the next camera when the hero has left its volume. */
void fixed_view_camera_exit(Camera *camera) {
    /* KEPT: a sum of numbers, for the order of the addition. */
    CameraDef *def = (CameraDef *)(camera->def_index * (int)sizeof(CameraDef) + (int)kerwan_camera_descriptors);
    CameraInfo *info = def->info;
    int volume = info->clip_volume;
    if (volume >= 0 && is_point_in_cuboid(&g_hero.motion.pos, volume) == 0) {
        camera->transition_state = CAMERA_TRANSITION_HANDOFF;
    }
}
