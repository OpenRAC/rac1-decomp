/* The weapons that the hero holds, part 1: the Devastator (class DEVASTATOR), the Visibomb Gun and its missile, the
   Blaster, the Taunter, the Pyrocitor and the Tesla Claw; and the flames of the Thruster-Pack.

   Each weapon is a moby in the hand of the hero, made when it is chosen (docs/game/hero_items.md). Its _update function
   here runs once a frame, reads the fire button (g_hero.items[0].button_mask) and makes the shots. What flies is in
   other files: the Devastator missile in mine_bomb_and_debris.c, the beam of the Tesla Claw and the flames in
   walloper_and_beam_effects.c, the Blaster shot in morphoray_chicken_and_drones.c. docs/game/weapons.md tells it all
   together. Starts at 0x002B33E8. */
#include "common.h"
#include "callees.h"
#include "enums/hero_anim.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "pvars/mine.h"
#include "pvars/tesla_claw.h"
#include "pvars/trailing_flame.h"
#include "pvars/missile.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "data/executable.h"
#include "game/render/framebuf.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/sound_playback.h"
#include "structs/small_records.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/draw_lists.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "game/render/partupd.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/walloper_and_beam_effects.h"
#include "overlays/shared/morphoray_chicken_and_drones.h"
#include "overlays/shared/frame_counts.h"
#include "structs/gs_packet.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "structs/hit_message.h"
#include "structs/point_light.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/view.h"
#include "structs/world_quad.h"
#include "enums/game_mode.h"
#include "enums/moby_class.h"
#include "enums/part_type.h"
#include "structs/moby_anim.h"
#include "structs/hit_response.h"
#include "structs/particle.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
extern Hero g_hero;
extern PadState g_controller_state;
extern unsigned char usage_stats[]; /* MoveUsage, by MoveUsageId */
extern char help_stats_base[] NOT_SDA;
extern u8 gold_weapon_purchased[]; /* by ItemId */
extern CameraSystem gCameraLvl;
extern char level_camera_pos[]; /* gCameraLvl.pos */
extern CollisionHit coll_hit_result;
extern float level_coll_hit_point_z; /* coll_hit_result.point.f[2] */
extern float weapon_aim_mode1_launch_pitch;
extern Moby *active_mobies[]; /* ends with 0 */
extern PointLight level_point_lights[];
extern int level_game_mode MACRO_ADDR;
extern int level_frame_count MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;

/* KEPT: the next two take their floats in another order than the headers say. */
extern void queue_sprite(int, int, float, void *, float, int, int, float, int);
extern int coll_sphere_mobys_r(void *, float, int, void *, void *) __asm__("func_L00_001F2BE8");

/* ---- Devastator ---- */

/* Devastator (item) */
typedef struct DevastatorVars {
    int cooldown; /* 0x00 frames until the next shot */
    char pad04[12];
    Moby *target; /* 0x10 what the missile will follow */
    int target_timer; /* 0x14 frames until the target is forgotten */
    float target_height; /* 0x18 how far above its place to aim */
    short light; /* 0x1C point light, -1 none */
    short flash_timer; /* 0x1E frames that the flash of a shot is left */
} DevastatorVars;

#define DEVASTATOR_LIGHT_RANGE 7.0f

/* Devastator: one frame. In first person it draws the sight and a mark on what it points at. With the button it fires a
   missile. In first person it goes at what the sight points at, else at the nearest creature within the angle of view
   (a wider one for the gold weapon), which goes before the lock. The flash of a shot lights the surroundings for a
   moment. */
void devastator_update(Moby *m) {
    Vec4 rotation[3];
    Vec4 from_view[4];
    Vec4 velocity;
    Vec4 launch;
    Vec4 point;
    Vec4 place;
    DevastatorVars *vars = (DevastatorVars *)m->pvars;
    Moby *best;
    Moby *other;
    MobyTargetInfo *info;
    MoveUsage *usage;
    CollisionHit *hit;
    float height, nearest, yaw, pitch, yaw0, pitch0;
    float size;
    float red, green, blue;
    int i;

    emit_devastator_smoke(m);
    height = 0.75f;
    nearest = 10000.0f;
    if ((unsigned char)m->state == MOBY_STARTS) {
        m->state = MOBY_RUNS;
        vars->light = -1;
        vars->flash_timer = 0;
    }
    copy_matrix3x4(rotation, &gCameraLvl);
    matrix_from_basis_rows(from_view, rotation);
    fast_dec_timer(&vars->cooldown);
    if (fast_dec_timer(&vars->target_timer) || (vars->target && ((unsigned char)vars->target->state & MOBY_GONE)))
        vars->target = 0;
    if (g_hero.state.current == HERO_STATE_LOOK)
        HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
    if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON && (g_hero.moby->flags & MOBY_HIDDEN) &&
        !g_hero.item_use_locked) {
        /* First person: what the middle of the screen shows, up to 70 away, is the target for 20 ticks. */
        velocity.q = 0;
        velocity.f[2] = 70.0f;
        transform_vector(&velocity, &velocity, from_view);
        FastVecAdd(&launch, level_camera_pos, &velocity);
        if (coll_line(level_camera_pos, &launch, 0, (int)m, 0)) {
            hit = &coll_hit_result;
            if (hit->moby && (((Moby *)hit->moby)->flags & MOBY_IS_TARGET)) {
                vars->target = (Moby *)hit->moby;
                vars->target_timer = scale_ticks(20);
                vars->target_height = hit->point.f[2] - vars->target->pos.z;
            }
        }
        /* The sight turns once in four seconds. The green mark on the target turns the other way, and is smaller far
           away. */
        queue_sprite((int)m, 0xFF180A65, 1.0f, 0,
                     FastNormalizeAngle(IntToFloat(level_frame_count % scale_ticks(240)) * 360.0f /
                                        scale_frames(240.0f) * DEG_TO_RAD),
                     39, -1, 90.0f, 4);
        if (vars->target && !vars->cooldown && get_ammo(-1)) {
            float far = fast_vec_dist(level_camera_pos, &vars->target->pos) / 100.0f;
            qcopy(&point, &vars->target->pos);
            point.f[2] += vars->target_height;
            size = absolute_float(0.9f - far * 0.57f);
            queue_sprite((int)m, 0xFF0FFF0F, size, &point,
                         FastNormalizeAngle(IntToFloat(level_frame_count % scale_ticks(240)) * -360.0f /
                                            scale_frames(240.0f) * DEG_TO_RAD),
                         39, -1, 90.0f, 4);
        }
    }
    /* The lock (strafe button) chose a target. */
    if (g_hero.items[6].locked_on) {
        vars->target = g_hero.items[6].lock_target;
        vars->target_timer = scale_ticks(20);
        vars->target_height = level_coll_hit_point_z - vars->target->pos.z;
    }
    /* Fire. The weapon must have been in the hand for 22 ticks. */
    if (level_game_mode != GAME_MODE_CUTSCENE && !vars->cooldown && !g_hero.item_use_locked && m->seq < 2 &&
        (g_controller_state.held & g_hero.items[0].button_mask) && scale_ticks(22) < g_hero.items[0].ready_frames) {
        velocity.q = 0;
        if (m->next_seq == ITEM_ANIM_COMES_OUT)
            MobyBlendAnimation(m, ITEM_ANIM_READY, 0, scale_ticks(4));
        if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON && (g_hero.moby->flags & MOBY_HIDDEN)) {
            velocity.f[2] = g_frame_time * 10.0f;
            transform_vector(&velocity, &velocity, from_view);
        } else {
            velocity.f[0] = g_frame_time * 10.0f;
            transform_vector_by_basis(&velocity, &velocity, &g_hero.basis);
        }
        if (use_ammo(-1, 1)) {
            best = 0;
            if (g_hero.items[6].locked_on)
                yaw = g_hero.items[6].lock_yaw;
            else
                yaw = fast_atan2(velocity.f[0], velocity.f[1]);
            pitch = -fast_atan2(vector_length_xy(&velocity), velocity.f[2]);
            yaw0 = yaw;
            pitch0 = pitch;
            if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON && (g_hero.moby->flags & MOBY_HIDDEN)) {
                /* In first person the missile starts beside the camera. */
                clear_vector(&launch);
                launch.f[0] += 0.15f;
                launch.f[2] += 0.75f;
                launch.f[1] += 0.3f;
                transform_vector(&launch, &launch, from_view);
                FastVecAdd(&launch, &launch, level_camera_pos);
                if (vars->target)
                    height = vars->target_height;
            } else {
                moby_point_position(m, 0, &launch);
                i = 0;
                other = active_mobies[i];
                while (other) {
                    if ((*(signed char *)&other->state) >= 0) {
                        qcopy(&point, &other->pos);
                        info = get_moby_target_info_lvl(other);
                        if (info)
                            point.f[2] += info->aim_height;
                        else
                            point.f[2] += 0.5f;
                        if ((other->flags & MOBY_IS_TARGET) && other && other->pclass &&
                            other->pclass->type == MOBY_TYPE_CREATURE) {
                            float target_yaw, target_pitch, distance, spread, angle;
                            target_yaw = fast_atan2(point.f[0] - launch.f[0], point.f[1] - launch.f[1]);
                            target_pitch = fast_atan2(vec_distance_xy(&launch, &point), point.f[2] - launch.f[2]);
                            distance = fast_vec_dist(&launch, &point);
                            /* Something right in front of the hero is always the target; the search ends. */
                            if (distance < 2.5f) {
                                Moby *hero_moby = g_hero.moby;
                                if (FastDiffRots(hero_moby->rot.z, fast_atan2(other->pos.x - g_hero.motion.pos.f[0],
                                                                              other->pos.y - g_hero.motion.pos.f[1])) <
                                        DEG(60) &&
                                    absolute_float(target_pitch) < DEG(45)) {
                                    nearest = distance;
                                    pitch = -target_pitch;
                                    best = other;
                                    yaw = target_yaw;
                                    break;
                                }
                            }
                            if (!(nearest < distance)) {
                                /* The angle between the aim and the way to it, from the points at the same distance on
                                   both. A far target may be 10 degrees off, 50 with the gold weapon. The size of the
                                   target counts too. */
                                spread = IntToFloat(gold_weapon_purchased[ITEM_DEVASTATOR]) * DEG(40);
                                BuildSphericalOffset(&place, distance, yaw, pitch + g_hero.ground_pitch.f * 0.5f);
                                FastVecAdd(&place, &place, &launch);
                                angle = FastArcSin(fast_vec_dist(&place, &point) / (distance + distance));
                                angle = angle + angle;
                                if (spread + DEG(10) < angle) {
                                    if (info) {
                                        float radius = IntToFloat(info->radius) * 0.125f;
                                        if (radius < distance) {
                                            angle -= FastArcSin(radius / distance);
                                            if (angle < 0.0f)
                                                angle = 0.0f;
                                        }
                                    }
                                }
                                if (angle < spread + DEG(10)) {
                                    if (!coll_line(level_camera_pos, &point, COLL_NO_SHAPES | COLL_MOVES, (int)m, 0)) {
                                        best = other;
                                        nearest = distance;
                                        pitch = -target_pitch;
                                        yaw = target_yaw;
                                        /* A target that another missile already follows still gives the direction, but
                                           this missile does not follow it. */
                                        if (!find_homing_missile_by_target(best)) {
                                            height = 0.5f;
                                            vars->target = best;
                                            if (info)
                                                height = info->aim_height;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    i++;
                    other = active_mobies[i];
                }
            }
            Moby_PlaySound(0, 0, (int)m);
            vars->flash_timer = scale_ticks(5) + scale_ticks(10);
            if (g_hero.state.current != HERO_STATE_LOOK_WITH_WEAPON)
                spawn_devastator_shot_flash(m);
            usage = (MoveUsage *)VIA_BASE(item_usage);
            COUNT_USE(usage[ITEM_DEVASTATOR]);
            /* At a wall the weapon points up; right in front of a target there is no room to turn. Then the missile
               starts in the direction that it has to go. */
            if (g_hero.item_near_wall == 1 && g_hero.state.current != HERO_STATE_LOOK_WITH_WEAPON) {
                pitch = weapon_aim_mode1_launch_pitch;
                yaw = m->rot.z;
                info = get_moby_target_info_lvl(vars->target);
                if (info)
                    height = info->aim_height;
                spawn_devastator_missile(m, &launch, vars->target, yaw, pitch, height, yaw, pitch);
            } else if (nearest < 2.0f) {
                info = get_moby_target_info_lvl(vars->target);
                if (info)
                    height = info->aim_height;
                spawn_devastator_missile(m, &launch, vars->target, yaw, pitch, height, yaw, pitch);
            } else {
                if (!vars->target) {
                    if (best) {
                        /* The missile flies straight ahead at first: aim from where it is after 6 frames. */
                        nearest = calculate_eased_step_sum(6);
                        qcopy(&point, &best->pos);
                        info = get_moby_target_info_lvl(best);
                        if (info)
                            point.f[2] += info->aim_height;
                        else
                            point.f[2] += 0.5f;
                        pitch0 -= g_hero.ground_pitch.f * 0.5f;
                        BuildSphericalOffset(&place, nearest, yaw0, pitch0);
                        FastVecAdd(&place, &place, &launch);
                        yaw = fast_atan2(point.f[0] - place.f[0], point.f[1] - place.f[1]);
                        pitch = -fast_atan2(vec_distance_xy(&place, &point), point.f[2] - place.f[2]);
                    } else if (g_hero.state.current != HERO_STATE_LOOK_WITH_WEAPON) {
                        pitch -= g_hero.ground_pitch.f * 0.5f;
                        pitch0 -= g_hero.ground_pitch.f * 0.5f;
                    }
                }
                spawn_devastator_missile(m, &launch, vars->target, yaw, pitch, height, yaw0, pitch0);
            }
            if (g_hero.state.control_mode == HERO_MODE_IDLE ||
                (g_hero.state.current == HERO_STATE_RUN && g_hero.stick_magnitude < 0.7f)) {
                /* The hero stands: a shot has an animation of its own. */
                set_hero_animation(54, 1, (float)scale_ticks(10));
            } else {
                start_equipped_item_animation();
            }
        } else {
            Moby_PlaySound(1, 0, (int)m);
        }
        vars->cooldown = scale_ticks(35);
    }
    /* The flash: up in 5 ticks, down in 10, in the colour of fire. Sequence 2 is the weapon being put away. */
    if (m->seq != ITEM_ANIM_FIRES && vars->flash_timer > 0) {
        if (vars->flash_timer > scale_ticks(10)) {
            red = IntToFloat(scale_ticks(5) + scale_ticks(10) - vars->flash_timer) / (float)scale_ticks(5);
            green = IntToFloat(scale_ticks(5) + scale_ticks(10) - vars->flash_timer) * 0.8f / (float)scale_ticks(5);
            blue = IntToFloat(scale_ticks(5) + scale_ticks(10) - vars->flash_timer) * 0.5f / (float)scale_ticks(5);
        } else {
            red = IntToFloat(vars->flash_timer) / (float)scale_ticks(10);
            green = IntToFloat(vars->flash_timer) * 0.8f / (float)scale_ticks(10);
            blue = IntToFloat(vars->flash_timer) * 0.5f / (float)scale_ticks(10);
        }
        moby_point_position(m, 0, &velocity);
        velocity.f[0] += FastCos(fast_atan2(g_hero.facing_x, g_hero.facing_y));
        velocity.f[1] += FastSin(fast_atan2(g_hero.facing_x, g_hero.facing_y));
        velocity.f[2] += 0.3f;
        if (vars->light == -1) {
            vars->light =
                allocate_float_color_point_light_slot(&velocity, DEVASTATOR_LIGHT_RANGE, 0.0f, red, green, blue);
        } else {
            PointLight *light = &level_point_lights[vars->light];
            qcopy(&light->pos, &velocity);
            light->pos.w = DEVASTATOR_LIGHT_RANGE;
            light->red = red;
            light->green = green;
            light->blue = blue;
        }
        FastDecTimer(&vars->flash_timer);
    } else if (vars->light != -1) {
        release_point_light_slot(vars->light);
        vars->light = -1;
        vars->flash_timer = 0;
    }
    if (m->next_seq == ITEM_ANIM_FIRES) {
        release_point_light_slot(vars->light);
        vars->light = -1;
        vars->flash_timer = 0;
    }
}

/* ---- Visibomb Gun ---- */

extern int spawn_visibomb_missile(Moby *, Vec4 *, float, float);

/* Visibomb Gun (item) */
typedef struct VisibombVars {
    int cooldown; /* 0x00 frames until the next shot */
    int missile; /* 0x04 address of the missile in the air, 0 none */
} VisibombVars;

/* Visibomb Gun: one frame. With the button it fires a missile, which the player then steers. The hero must stand on
   firm ground, not on a teleporter, and be free to do so. */
void visibomb_update(Moby *m) {
    VisibombVars *vars;
    struct Hero *hero;
    PadState *pad;
    CameraSystem *camera;
    float launch[4];
    float offset[4];
    float yaw, pitch;

    if (m == 0)
        return;
    vars = (VisibombVars *)m->pvars;
    fast_dec_timer(vars);
    hero = &g_hero;
    pad = &g_controller_state;
    /* One missile at a time, and only from firm ground. */
    if ((pad->pressed & hero->items[0].button_mask) != 0 && vars->cooldown == 0 && vars->missile == 0 &&
        hero->item_use_locked == 0) {
        int mode = hero->state.control_mode;
        if (mode != HERO_MODE_HURT && mode != HERO_MODE_FALL && mode != HERO_MODE_LEDGE && mode != HERO_MODE_JUMP &&
            mode != HERO_MODE_GLIDE && mode != HERO_MODE_ATTACK && mode != HERO_MODE_SLIDE &&
            mode != HERO_MODE_GRAPPLE_SWING && mode != HERO_MODE_NO_CONTROL && mode != HERO_MODE_PUSHBACK &&
            mode != HERO_MODE_THRUSTER_SLAM && mode < HERO_MODE_GRAPPLE) {
            int state = hero->state.current;
            if (state != HERO_STATE_STAND_STILL && state != HERO_STATE_APPROACH_TARGET_POSE
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1) /* they forget the ride */
                && state != HERO_STATE_RIDE
#endif
            ) {
                Camera *current;
                camera = &gCameraLvl;
                current = camera->current;
                if (current == 0 || current->id != CAMERA_ID_POSE) {
                    if (hero->grounded_frames != 0) {
                        Moby *ground = (Moby *)hero->ground_moby;
                        if (ground == 0 || (ground->oclass != MOBY_CLASS_TELEPORTER_318 &&
                                            ground->oclass != MOBY_CLASS_TELEPORTER_1135)) {
                            if (use_ammo(-1, 1) != 0) {
                                pitch = 0;
                                yaw = hero->held_pose_rot.f[2];
                                if (hero->state.current == HERO_STATE_LOOK && (hero->moby->flags & MOBY_HIDDEN)) {
                                    /* In first person it starts at the eye. */
                                    Vec4 *forward = camera->matrix;
                                    yaw = fast_atan2(camera->matrix[0].f[0], camera->matrix[0].f[1]);
                                    pitch = -fast_atan2(vector_length_xy(forward), camera->matrix[0].f[2]);
                                    vec_scale_to_length(launch, forward, 0.3f);
                                    vec_scale_to_length(offset, &camera->matrix[2], -0.35f);
                                    FastVecAdd(launch, launch, offset);
                                    FastVecAdd(launch, launch, &camera->pos);
                                } else {
                                    struct Hero *hero2 = &g_hero;
                                    if (hero2->item_near_wall == 1) {
                                        /* At a wall the gun points up. */
                                        pitch = fast_atan2(vector_length_xy(&m->rot_row1), m->rot_row1.z);
                                        BuildSphericalOffset(launch, 0.6f, yaw, -pitch);
                                        FastVecAdd(launch, launch, &m->pos);
                                    } else {
                                        BuildSphericalOffset(launch, 0.6f, yaw, -pitch);
                                        FastVecAdd(launch, launch, &m->pos);
                                    }
                                }
                                if (m->next_seq != 3)
                                    MobyBlendAnimation(m, 3, 0, 0);
                                jet_camera_mode();
                                vars->missile = spawn_visibomb_missile(m, (Vec4 *)launch, yaw, pitch);
                                {
                                    MoveUsage *usage = (MoveUsage *)VIA_BASE(item_usage);
                                    COUNT_USE(usage[ITEM_VISIBOMB]);
                                    vars->cooldown = scale_ticks(60);
                                }
                            } else if ((pad->pressed & hero->items[0].button_mask) != 0) {
                                Moby_PlaySound(0, 0, (int)m);
                            }
                        }
                    }
                }
            }
        }
    }
    if ((m->anim_flags & MOBY_ANIM_LOOPED) != 0 && m->next_seq != ITEM_ANIM_READY)
        MobyBlendAnimation(m, ITEM_ANIM_READY, 0, 0);
    m->flags |= MOBY_NO_BOUNDS;
}

extern int moby_array_start MACRO_ADDR;
extern int linked_moby_selection_delay_gp SDATA(linked_moby_selection_delay_gp);
extern int linked_moby_hit_cooldown_gp SDATA(linked_moby_hit_cooldown_gp);

/* ---- Class 166, a spawner that is no weapon ---- */

/* A moby that wakes four others (class 166) */
typedef struct LinkedMobyVars {
    char pad00[4];
    int timer; /* 0x04 frames until the next one wakes */
    int hits_left; /* 0x08 */
    int hit_cooldown; /* 0x0C frames in which a hit does not count */
    int index[4]; /* 0x10 numbers of the four mobys */
    Moby *linked[4]; /* 0x20 the same, as addresses */
} LinkedMobyVars;

/* Moby.state of a linked moby. */
#define LINKED_WAITS 80
#define LINKED_WAKES 81

/* Class 166: wakes the four mobys that it is linked to, one after the other, at the place of this moby, until it has
   taken three hits. */
void four_moby_spawner_update(Moby *m) {
    LinkedMobyVars *vars = (LinkedMobyVars *)m->pvars;
    int mobys;
    char *hit;
    int i;
    Moby **linked;
    Moby *woken;

    switch (m->state) {
        case MOBY_STARTS:
            m->state = MOBY_RUNS;
            mobys = moby_array_start;
            vars->timer = linked_moby_selection_delay_gp;
            vars->hits_left = 3;
            vars->linked[0] = (Moby *)(mobys + (vars->index[0] << 8));
            vars->linked[1] = (Moby *)(mobys + (vars->index[1] << 8));
            vars->linked[2] = (Moby *)(mobys + (vars->index[2] << 8));
            vars->linked[3] = (Moby *)(mobys + (vars->index[3] << 8));
            break;
        case MOBY_RUNS:
            hit = MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
            fast_dec_timer(&vars->hit_cooldown);
            if (hit != 0 && vars->hit_cooldown == 0) {
                m->hit_slot = MOBY_NO_HIT;
                vars->hit_cooldown = linked_moby_hit_cooldown_gp;
                vars->hits_left = vars->hits_left - 1;
                if (vars->hits_left <= 0) {
                    DeleteMoby((int)m);
                    return;
                }
            }
            if (vars->linked[0]->state == LINKED_WAITS || vars->linked[1]->state == LINKED_WAITS ||
                vars->linked[2]->state == LINKED_WAITS || vars->linked[3]->state == LINKED_WAITS) {
                if (fast_dec_timer(&vars->timer)) {
                    vars->timer = linked_moby_selection_delay_gp;
                    linked = vars->linked;
                    i = 0;
                    do {
                        Moby *next = linked[i];
                        if (next->state == LINKED_WAITS) {
                            next->state = LINKED_WAKES;
                            woken = linked[i];
                            /* It appears where this moby is, and an old hit does not count. */
                            qcopy(&woken->pos, &m->pos);
                            woken->hit_slot = MOBY_NO_HIT;
                            break;
                        }
                        i++;
                    } while (i < 4);
                }
            }
            break;
    }
}

/* ---- Flames of the Thruster-Pack ---- */

/* The flame of one nozzle of the Thruster-Pack */
typedef struct ThrusterFlameVars {
    int timer; /* 0x00 frames left of growing or shrinking */
    int nozzle; /* 0x04 0 or 1 */
    Moby *pack; /* 0x08 the Thruster-Pack on the hero's back */
    int has_last_pos; /* 0x0C */
    Vec4 last_pos; /* 0x10 where the last smoke was, to fill the gap when the hero is fast */
    float cone_size; /* 0x20 */
    float unk_24; /* 0x24 grows with the others, but nothing reads it */
    float unk_28; /* 0x28 grows with the others too; nothing reads it */
    float glow_size; /* 0x2C of the two flames across the cone; the red glow keeps its size */
    float cone_step; /* 0x30 how much each of the four grows in a frame */
    float step_24; /* 0x34 of unk_24 */
    float step_28; /* 0x38 of unk_28 */
    float glow_step; /* 0x3C */
} ThrusterFlameVars;

/* Their full sizes. */
#define FLAME_CONE_SIZE 0.0125f
#define FLAME_SIZE_24 0.2f
#define FLAME_SIZE_28 0.05f
#define FLAME_GLOW_SIZE 0.025f

typedef struct JointPair {
    int joint[2];
} JointPair;

#define CONE_POINTS 196
#define CONE_SECOND_STRIP 146 /* its second strip starts here, with the last two points of the first */

extern JointPair thruster_flame_alt_joint_ids;
extern JointPair thruster_flame_joint_ids;
extern float thruster_flame_quad_a_corners[][4];
extern float thruster_flame_quad_uvs[][2];
extern float thruster_flame_quad_b_corners[][4];
extern QuadUv thruster_flame_ribbon_uvs[];
extern float thruster_flame_ring_points[][4];
extern Vec3f thruster_flame_world_points[];
extern int thruster_flame_ribbon_colors[];

extern long GetEffectTex_r(int) __asm__("func_001F4868"); /* KEPT: it gives a whole TEX0 */

/* Draws the flame at its nozzle, whose place and direction come from two joints of the pack: two quads that cross and
   flicker, a red glow that faces the camera, and a cone on which the texture runs down. */
void draw_thruster_flame(Moby *moby) {
    WorldQuad quad;
    Vec4A matrix[4];
    Vec4A joint_pos[2];
    JointPair joints;
    Vec4A up;
    Vec4A quad_matrix[4];
    Vec4A shift[4];
    Vec4A to_camera;
    Vec4A side;
    Vec4A glow_up;
    Vec4A glow_pos;
    Vec4A point;
    ThrusterFlameVars *vars = (ThrusterFlameVars *)moby->pvars;
    Moby *pack = vars->pack;
    int i;

    if (pack == 0 || pack->oclass != MOBY_CLASS_THRUSTER_PACK) {
        return;
    }
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    if (vars->nozzle != 0) {
        joints = thruster_flame_alt_joint_ids;
        get_moby_joint_places(pack, 2, &joints, joint_pos);
    } else {
        joints = thruster_flame_joint_ids;
        get_moby_joint_places(pack, 2, &joints, joint_pos);
    }
    /* The matrix of the flame: its third row runs along the nozzle, its last one is the end of the nozzle. */
    ((Vec4 *)&up)->q = 0;
    up.y = 1.0f;
    FastVecSub(&matrix[2], &joint_pos[0], &joint_pos[1]);
    vec_scale_to_length(&matrix[2], &matrix[2], 1.0f);
    matrix[2].w = 0.0f;
    FastVecCross(&matrix[0], &up, &matrix[2]);
    vec_scale_to_length(&matrix[0], &matrix[0], 1.0f);
    matrix[0].w = 0.0f;
    FastVecCross(&matrix[1], &matrix[2], &matrix[0]);
    matrix[1].w = 0.0f;
    qcopy(&matrix[3], &joint_pos[1]);
    matrix[3].w = 1.0f;
    qcopy(&moby->rot_row0, &matrix[0]);
    qcopy(&moby->rot_row1, &matrix[1]);
    qcopy(&moby->rot_row2, &matrix[2]);
    qcopy(&moby->pos, &matrix[3]);
    /* The two quads that cross, a little below the end. */
    set_identity_matrix(shift);
    shift[3].w = 1.0f;
    shift[3].z = -0.075f;
    shift[3].x = 0.0f;
    shift[3].y = 0.0f;
    multiply_matrix(quad_matrix, matrix, shift);
    quad.tex0 = GetEffectTex_r(12);
    for (i = 0; i < 4; i++) {
        quad.color[i] = 0x80808080;
        if (i == 0 || i == 2) {
            FastVecScale(quad.corner[i], thruster_flame_quad_a_corners[i], vars->glow_size);
        } else {
            /* the lower corners: they move, so the flame flickers */
            float *corner = quad.corner[i];
            FastVecScale(corner, thruster_flame_quad_a_corners[i], vars->glow_size);
            corner[2] -= random_float_between(0.0f, 0.1f);
        }
        quad.uv[i][0] = thruster_flame_quad_uvs[i][0];
        quad.uv[i][1] = thruster_flame_quad_uvs[i][1];
    }
    draw_world_quad(&quad, quad_matrix, 0);
    for (i = 0; i < 4; i++) {
        if (i == 0 || i == 2) {
            FastVecScale(quad.corner[i], thruster_flame_quad_b_corners[i], vars->glow_size);
        } else {
            float *corner = quad.corner[i];
            FastVecScale(corner, thruster_flame_quad_b_corners[i], vars->glow_size);
            corner[2] -= random_float_between(0.0f, 0.1f);
        }
    }
    draw_world_quad(&quad, quad_matrix, 0);
    /* The red glow; it turns to the camera. */
    quad.tex0 = GetEffectTex_r(11);
    FastVecScale(&glow_pos, &matrix[2], -0.13f);
    FastVecAdd(&glow_pos, &glow_pos, &matrix[3]);
    FastVecSub(&to_camera, level_camera_pos, &glow_pos);
    vec_scale_to_length(&to_camera, &to_camera, 1.0f);
    FastVecCross(&side, &to_camera, &g_hero.gravity_dir);
    vec_scale_to_length(&side, &side, -1.0f);
    FastVecCross(&glow_up, &side, &to_camera);
    quad.color[0] = quad.color[1] = quad.color[2] = quad.color[3] = 0x7F2020FF;
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], thruster_flame_quad_a_corners[i], 0.1f);
        transform_vector(quad.corner[i], quad.corner[i], &to_camera);
    }
    draw_world_quad(&quad, 0, 0);
    /* The cone, as two strips; its texture runs down and starts again after 7 pictures. */
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex_r(10));
    VU1_addGSregister(GS_REG_ALPHA, quad.alpha);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_FBA, 0);
    queue_strip_vu_state();
    for (i = 0; i < CONE_POINTS; i++) {
        FastVecScale(&point, thruster_flame_ring_points[i], vars->cone_size);
        transform_vector(&point, &point, matrix);
        thruster_flame_world_points[i].x = point.x;
        thruster_flame_world_points[i].y = point.y;
        thruster_flame_world_points[i].z = point.z;
        thruster_flame_ribbon_uvs[i].v -= 0.025f;
        if (thruster_flame_ribbon_uvs[i].v < -7.0f) {
            thruster_flame_ribbon_uvs[i].v += 7.0f;
        }
    }
    draw_env_overlay_mesh(148, thruster_flame_world_points, thruster_flame_ribbon_colors, thruster_flame_ribbon_uvs, 1);
    draw_env_overlay_mesh(50, &thruster_flame_world_points[CONE_SECOND_STRIP],
                          &thruster_flame_ribbon_colors[CONE_SECOND_STRIP],
                          &thruster_flame_ribbon_uvs[CONE_SECOND_STRIP], 1);
}

extern u8 *spawn_drifting_glow_particle_v(Vec4 *, f32, f32, f32, f32, s32, Vec4 *, u32) __asm__("func_L00_0026DEA0");

/* Leaves sparks and smoke behind the flame. One more
   spark half way to the last ones and more smoke on the first half of that way fill the gap, however far that is. The
   hero's state sets how many, and a glide and a hover get less.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002b2100.c, FUN_L00_002b3c50. */
void emit_thruster_flame_particles(Moby *moby) {
    Vec4 velocity;
    Vec4 place;
    Vec4 back;
    Vec4 between;
    ThrusterFlameVars *vars;
    f32 gap;
    f32 growth;
    u32 color;
    s32 i;
    s32 count;
    s32 state;
    u8 *smoke;

    vars = (ThrusterFlameVars *)moby->pvars;
    velocity.f[0] = FastCos(random_angle_radians()) * 0.05f;
    velocity.f[1] = FastSin(random_angle_radians()) * 0.05f;
    velocity.f[2] = 0.0f;
    velocity.f[2] = -random_float_between(0.01f, 0.03f);
    transform_vector_by_basis(&velocity, &velocity, &moby->rot_row0);
    qcopy(&place, &moby->pos);
    /* Sparks at the nozzle; a hover has only every third one. */
    if (g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
        if (level_frame_count % 3 == 0) {
            spawn_spark_particle(&place, &velocity, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(10), 1, 10000.0f);
        }
    } else {
        spawn_spark_particle(&place, &velocity, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(10), 1, 10000.0f);
    }
    if (vars->has_last_pos) {
        /* One more half way to where the last ones were. */
        gap = fast_vec_dist(&vars->last_pos, &place) * 0.5f;
        FastVecSub(&back, &vars->last_pos, &place);
        for (i = 1; i < 2; i++) {
            vec_scale_to_length(&between, &back, gap * (f32)i);
            FastVecAdd(&between, &place, &between);
            spawn_spark_particle(&between, &velocity, 0x4F007FFF, 0x1FFFFFFF, scale_ticks(10), 1, 10000.0f);
        }
    }
    vars->timer = random_integer_below(scale_ticks(10));
    /* Smoke, 0.3 below the nozzle. */
    growth = 1.075f;
    color = 0x808080;
    velocity.f[0] = 0.0f;
    velocity.f[1] = 0.0f;
    velocity.f[2] = -0.3f;
    velocity.f[3] = 1.0f;
    transform_vector_by_basis(&velocity, &velocity, &moby->rot_row0);
    FastVecAdd(&place, &moby->pos, &velocity);
    velocity.f[3] = 1.0f;
    velocity.f[2] = -0.075f;
    velocity.f[0] = 0.0f;
    velocity.f[1] = 0.0f;
    transform_vector_by_basis(&velocity, &velocity, &moby->rot_row0);
    velocity.f[2] = 0.025f;
    if (g_hero.state.current == HERO_STATE_PACK_GLIDE) {
        color = 0xA0A0A0;
        growth = 1.0165f;
        velocity.f[2] -= g_frame_time * 5.0f;
    }
    if (g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
        color = 0xA0A0A0;
        growth = 1.037f;
        velocity.f[2] -= g_frame_time * 3.0f;
    }
    smoke = spawn_drifting_glow_particle_v(&place, 0.05f, 1.01f, growth, 30000.0f, 6, &velocity, color);
    if (smoke)
        smoke[3] = PART_BLENDS;
    if (vars->has_last_pos) {
        /* More smoke between here and the last place. */
        gap = fast_vec_dist(&vars->last_pos, &place) * 0.16667f;
        FastVecSub(&back, &vars->last_pos, &place);
        state = g_hero.state.current;
        count = 4;
        if (state == HERO_STATE_PACK_GLIDE)
            count = 2;
        if (state == HERO_STATE_THRUSTER_HOVER)
            count = 1;
        for (i = 1; i < count; i++) {
            vec_scale_to_length(&between, &back, gap * (f32)i);
            FastVecAdd(&between, &place, &between);
            smoke = spawn_drifting_glow_particle_v(&between, 0.05f, 1.01f, growth, 30000.0f, 6, &velocity, color);
            if (smoke)
                smoke[3] = PART_BLENDS;
        }
    }
    qcopy(&vars->last_pos, &place);
    vars->has_last_pos = 1;
}

/* Creates the flame of a nozzle (0 or 1) of the Thruster-Pack. It does not show before the pack is used. */
char *spawn_thruster_pack_flame(int nozzle) {
    Moby *m = CreateMoby(MOBY_CLASS_THRUSTER_PACK_FLAME);
    if (m != 0) {
        ThrusterFlameVars *vars = (ThrusterFlameVars *)m->pvars;
        vars->nozzle = nozzle;
        vars->timer = 0;
        vars->pack = 0;
        vars->has_last_pos = 0;
        m->update_dist = 255;
        m->draw_dist = 126;
        m->visible = 0;
        m->state = 0;
    }
    return m;
}

enum ThrusterFlameState { FLAME_NEW = 0, FLAME_OFF = 1, FLAME_GROWS = 2, FLAME_ON = 3, FLAME_SHRINKS = 4 };

/* Flame of the Thruster-Pack: one frame. It burns while the hero rises in a high jump, in a part of the long jump and
   of the power slam, and while they glide or hover. It takes 2 frames (at 60 Hz) to grow and 8 to shrink.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002b2100.c, FUN_L00_002b4198. */
void thruster_pack_flame_update(Moby *moby) {
    ThrusterFlameVars *vars = (ThrusterFlameVars *)moby->pvars;
    s32 burns = 0;
    s32 state;

    if (g_hero.items[3].item_id == ITEM_THRUSTER_PACK) {
        if (moby->state == FLAME_OFF || moby->state == FLAME_ON) {
            state = g_hero.state.current;
            /* High jumps, until the hero starts to fall. The jump off a ledge burns only in the middle of its
               animation. */
            if ((u32)(state - HERO_STATE_HIGH_JUMP) < 4 ||
                (state == HERO_STATE_LEDGE_JUMP && g_hero.moby->seq == g_hero.moby->next_seq &&
                 g_hero.anim_frame >= 6.0f && g_hero.anim_frame <= 16.0f)) {
                if (!g_hero.past_jump_apex)
                    burns = 1;
            }
            if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP) {
                if (g_hero.state_timer < scale_ticks(44)) {
                    burns = 1;
                }
            }
            /* The power slam: at its start, and again while it goes down. */
            if (g_hero.state.current == HERO_STATE_THRUSTER_SLAM) {
                if (g_hero.state_timer < scale_ticks(15) ||
                    (scale_ticks(33) < g_hero.state_timer && g_hero.air_frames.s != 0)) {
                    burns = 1;
                }
            }
            if (g_hero.state.current == HERO_STATE_PACK_GLIDE || g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
                burns = 1;
            }
        }
    }
    switch (moby->state) {
        case FLAME_NEW:
            moby->pos.z += 0.5f;
            moby->state = FLAME_OFF;
            moby->update_dist = 255;
            moby->flags |= MOBY_HIDDEN;
            break;
        case FLAME_OFF:
            if (hero_slot_item_id(3) != ITEM_THRUSTER_PACK) {
                DeleteMoby(moby);
            } else if (burns != 0) {
                moby->state = FLAME_GROWS;
                vars->timer = scale_ticks(2);
                vars->cone_step = FLAME_CONE_SIZE / scale_ticks(2);
                vars->step_24 = FLAME_SIZE_24 / scale_ticks(2);
                vars->step_28 = FLAME_SIZE_28 / scale_ticks(2);
                vars->glow_step = FLAME_GLOW_SIZE / scale_ticks(2);
                vars->cone_size = 0.0f;
                vars->unk_24 = 0.0f;
                vars->unk_28 = 0.0f;
                vars->glow_size = 0.0f;
            }
            break;
        case FLAME_GROWS:
            vars->cone_size += vars->cone_step;
            vars->unk_24 += vars->step_24;
            vars->unk_28 += vars->step_28;
            vars->glow_size += vars->glow_step;
            vars->pack = g_hero.items[3].moby;
            add_late_draw_callback(draw_thruster_flame, moby);
            if (fast_dec_timer(vars) != 0) {
                moby->state = FLAME_ON;
                vars->cone_size = FLAME_CONE_SIZE;
                vars->unk_24 = FLAME_SIZE_24;
                vars->unk_28 = FLAME_SIZE_28;
                vars->has_last_pos = 0;
                vars->glow_size = FLAME_GLOW_SIZE;
            }
            break;
        case FLAME_ON:
            vars->pack = g_hero.items[3].moby;
            add_late_draw_callback(draw_thruster_flame, moby);
            if (burns == 0) {
                moby->state = FLAME_SHRINKS;
                vars->timer = scale_ticks(8);
                vars->cone_step = FLAME_CONE_SIZE / scale_ticks(8);
                vars->step_24 = FLAME_SIZE_24 / scale_ticks(8);
                vars->step_28 = FLAME_SIZE_28 / scale_ticks(8);
                vars->glow_step = FLAME_GLOW_SIZE / scale_ticks(8);
            } else {
                vars->cone_size = FLAME_CONE_SIZE;
                emit_thruster_flame_particles(moby);
            }
            break;
        case FLAME_SHRINKS:
            if (fast_dec_timer(vars) != 0) {
                moby->state = FLAME_OFF;
            } else {
                vars->cone_size -= vars->cone_step;
                vars->unk_24 -= vars->step_24;
                vars->unk_28 -= vars->step_28;
                vars->glow_size -= vars->glow_step;
                vars->pack = g_hero.items[3].moby;
                add_late_draw_callback(draw_thruster_flame, moby);
            }
            break;
    }
}

LINKER_REMNANT("asm/overlays", func_L00_002B5990);

/* ---- Blaster ---- */

extern Moby *updated_mobys MACRO_ADDR; /* linked by Moby.next */

/* Looks for a target of the Blaster near the way that it points (yaw, pitch): not further than 20, and within 9 degrees
   plus the size of the target. Changes pitch to hit it, and yaw if that is close. Stops at the first one behind a wall,
   with the best so far. Returns 0 if there is none.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002b2100.c, FUN_L00_002b46a8. */
Moby *select_blaster_auto_aim_target(Moby *blaster, Vec4 *from, float *yaw, float *pitch) {
    Vec4 start;
    Vec4 target;
    Vec4 aimed;
    Moby *moby;
    MobyTargetInfo *info;
    Moby *best;
    float nearest;
    float target_yaw;
    float target_pitch;
    float yaw_off;
    float distance;
    float angle;
    float radius;
    float size;
    struct Hero *hero;

    best = 0;
    start.q = from->q;
    from = &start;
    nearest = 20.0f;
    for (moby = updated_mobys; moby != 0; moby = moby->next) {
        if ((signed char)moby->state < 0) {
            continue;
        }
        qcopy(&target, &moby->pos);
        info = get_moby_target_info_lvl(moby);
        if (info != 0) {
            target.f[2] += info->aim_height;
        } else {
            target.f[2] += 0.5f;
        }
        if (!(moby->flags & MOBY_IS_TARGET)) {
            continue;
        }
        target_yaw = fast_atan2(target.f[0] - from->f[0], target.f[1] - from->f[1]);
        target_pitch = fast_atan2(vec_distance_xy(from, &target), target.f[2] - from->f[2]);
        yaw_off = FastDiffRots(*yaw, target_yaw);
        distance = fast_vec_dist(from, &target);
        if (nearest < distance) {
            continue;
        }
        hero = &g_hero;
        /* The angle between the two directions, from the points at the same distance on each of them. */
        BuildSphericalOffset(&aimed, distance, *yaw, *pitch + hero->ground_pitch.f * 0.5f);
        FastVecAdd(&aimed, &aimed, from);
        angle = FastArcSin(fast_vec_dist(&aimed, &target) / (distance + distance));
        angle = angle + angle;
        if (DEG(9) < angle) {
            info = get_moby_target_info_lvl(moby);
            if (info != 0) {
                radius = IntToFloat(info->radius) * 0.125f;
                size = FastArcSin(radius / distance);
                if (radius < distance) {
                    angle -= size;
                    if (angle < 0.0f) {
                        angle = 0.0f;
                    }
                }
            }
        }
        if (angle < DEG(9)) {
            /* Both the camera and the weapon must see it. */
            if (coll_line(level_camera_pos, &target, COLL_NO_SHAPES | COLL_MOVES, (int)blaster, 0) ||
                coll_line(from, &target, COLL_NO_SHAPES | COLL_MOVES, (int)blaster, 0)) {
                return best;
            }
            *pitch = -target_pitch;
            nearest = distance;
            if (yaw_off < DEG(10)) {
                *yaw = target_yaw;
            }
            best = moby;
        }
    }
    return best;
}

/* Blaster (item) */
typedef struct BlasterVars {
    int cooldown; /* 0x00 frames until the next shot */
    short lock; /* 0x04 a timer that hides the mark on the target; nothing here sets it */
    char pad06[10];
    int light; /* 0x10 point light, -1 none */
    int flash_timer; /* 0x14 frames that the flash of a shot is left */
} BlasterVars;

/* KEPT: one block of the stack for what is never needed at the same time. */
typedef union BlasterWork {
    Vec4 rotation[3];
    Vec4 point;
    HitInfo hit;
    struct {
        Vec4 velocity;
        Vec4 random;
    } spray;
} BlasterWork;

#define BLASTER_SHOT_SPEED (g_frame_time * 40.0f)
#define BLASTER_LIGHT_RANGE 6.0f

extern Moby *g_coll_hit_moby; /* coll_hit_result.moby */

/* Blaster: one frame. In first person it draws the sight; else it looks for a target by itself. While the button is
   held it fires shots with sparks, the first one a tick sooner with the gold weapon, and hits what is right in front of
   the hero at once. The flash of a shot lights the surroundings for a moment. */
void blaster_update(Moby *m) {
    Vec4 velocity;
    Vec4 target_point;
    Vec4 launch;
    BlasterWork w;
    Vec4 from_view[4];
    Vec4 reach;
    Vec4 end;
    Moby *target;
    float yaw;
    float pitch;
    float yaw0, pitch0;
    float red, green, blue;
    BlasterVars *vars;
    MoveUsage *usage;
    int i;

    velocity.q = 0;
    target = 0;
    pitch = 0.0f;
    vars = (BlasterVars *)m->pvars;
    if (m->state == MOBY_STARTS) {
        m->state = MOBY_RUNS;
        vars->light = -1;
        vars->flash_timer = 0;
    }
    FastDecTimer(&vars->lock);
    fast_dec_timer(&vars->cooldown);
    if (g_hero.state.current == HERO_STATE_LOOK)
        HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
    /* Not while the weapon is still coming out. */
    if (m->next_seq == ITEM_ANIM_COMES_OUT && m->next_frame < 3)
        vars->cooldown = scale_ticks(7);
    if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON && (g_hero.moby->flags & MOBY_HIDDEN)) {
        /* First person: the shot starts beside the camera, and the target is what the middle of the screen shows, up to
           20 away. */
        copy_matrix3x4(w.rotation, &gCameraLvl);
        matrix_from_basis_rows(from_view, w.rotation);
        velocity.f[2] = BLASTER_SHOT_SPEED;
        transform_vector(&velocity, &velocity, from_view);
        clear_vector(&launch);
        launch.f[0] += 0.15f;
        launch.f[2] += 0.75f;
        launch.f[1] += 0.15f;
        transform_vector(&launch, &launch, from_view);
        FastVecAdd(&launch, &launch, &gCameraLvl.pos);
        if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON && (g_hero.moby->flags & MOBY_HIDDEN) &&
            !g_hero.item_use_locked) {
            queue_sprite((int)m, 0xFF0F0FFF, 1.0f, 0, 0.0f, 38, -1, 90.0f, 4);
            vec_scale_to_length(&reach, &velocity, 20.0f);
            FastVecAdd(&end, &reach, &launch);
            reach = end;
            if (coll_line(&gCameraLvl.pos, &reach, 0, (int)m, 0)) {
                if (g_coll_hit_moby && (g_coll_hit_moby->flags & MOBY_IS_TARGET))
                    target = g_coll_hit_moby;
            }
        }
    } else {
        velocity.f[0] = BLASTER_SHOT_SPEED;
        transform_vector_by_basis(&velocity, &velocity, &g_hero.basis);
        moby_point_position(m, 0, &launch);
    }
    if (g_hero.items[6].locked_on)
        yaw = g_hero.items[6].lock_yaw;
    else
        yaw = fast_atan2(velocity.f[0], velocity.f[1]);
    pitch = -fast_atan2(vector_length_xy(&velocity), velocity.f[2]);
    yaw0 = yaw;
    pitch0 = pitch;
    if (g_hero.state.current != HERO_STATE_LOOK_WITH_WEAPON) {
        /* At a wall the weapon points up. */
        if (g_hero.item_near_wall == 1) {
            yaw = m->rot.z;
            yaw0 = yaw;
            pitch = weapon_aim_mode1_launch_pitch;
            pitch0 = pitch;
        }
        target = select_blaster_auto_aim_target(m, &launch, &yaw, &pitch);
    }
    if (target && vars->lock == 0) {
        if (get_ammo(-1)) {
            /* The green mark on the target. */
            MobyTargetInfo *info = get_moby_target_info_lvl(target);
            float far = fast_vec_dist(level_camera_pos, &target->pos) / 50.0f;
            float h;
            qcopy(&w.point, &target->pos);
            h = 0.5f;
            if (info)
                h = info->aim_height;
            w.point.f[2] += h;
            queue_sprite((int)m, 0xFF0FFF0F, absolute_float(0.9f - far * 0.65f), &w.point, 0.0f, 38, -1, 90.0f, 4);
        }
    }
    /* Shots come while the animation of the hero runs; the button only keeps it going. */
    if (g_hero.item_anim_active && g_hero.state.current != HERO_STATE_STAND_STILL &&
        level_game_mode != GAME_MODE_CUTSCENE) {
        if (scale_ticks(5 - gold_weapon_purchased[ITEM_BLASTER]) < g_hero.item_anim_frames && vars->cooldown == 0) {
            if (use_ammo(-1, 1) && !g_hero.item_use_locked) {
                vars->cooldown = scale_ticks(6);
                if (target) {
                    float speed = BLASTER_SHOT_SPEED;
                    MobyTargetInfo *info;
                    qcopy(&target_point, &target->pos);
                    info = get_moby_target_info_lvl(target);
                    if (info)
                        target_point.f[2] += info->aim_height;
                    else
                        target_point.f[2] += 0.5f;
                    pitch = -fast_atan2(vec_distance_xy(&launch, &target_point), target_point.f[2] - launch.f[2]);
                    /* The shot leaves the barrel at most 10 degrees above or below the aim, and turns to the target
                       from there. */
                    pitch0 -= g_hero.ground_pitch.f * 0.5f;
                    if (FastDiffRots(pitch0, pitch) < DEG(10)) {
                        pitch0 = pitch;
                    } else if (FastAddRots(pitch0, DEG(10)) < pitch) {
                        pitch0 = FastAddRots(pitch0, DEG(10));
                    } else if (pitch < FastAddRots(pitch0, -DEG(10))) {
                        pitch0 = FastAddRots(pitch0, -DEG(10));
                    }
                    BuildSphericalOffset(&w.point, speed, yaw0, -pitch0);
                    FastVecAdd(&w.point, &w.point, &launch);
                    yaw = fast_atan2(target_point.f[0] - w.point.f[0], target_point.f[1] - w.point.f[1]);
                    pitch = -fast_atan2(vec_distance_xy(&w.point, &target_point), target_point.f[2] - w.point.f[2]);
                } else if (g_hero.state.current != HERO_STATE_LOOK_WITH_WEAPON) {
                    pitch -= g_hero.ground_pitch.f * 0.5f;
                    pitch0 -= g_hero.ground_pitch.f * 0.5f;
                }
                /* What is right in front of the hero is hit at once: the shot would start behind it. */
                w.hit.flags = HIT_FROM_MOBY;
                w.hit.source = m;
                w.hit.damage = 0.25f;
                w.hit.has_push = 1;
                w.hit.push.f[0] = FastCos(fast_atan2(g_hero.facing_x, g_hero.facing_y));
                w.hit.push.f[1] = FastSin(fast_atan2(g_hero.facing_x, g_hero.facing_y));
                w.hit.push.f[2] = 1.0f;
                w.hit.push.f[3] = HIT_PUSH_MARK;
                w.hit.kind = HIT_KIND_SHOT;
                w.hit.strength = 1;
                w.hit.source_class = (*(unsigned short *)&m->oclass);
                transform_hero_local_offset_to_world(from_view, 0.7f, -0.15f, 0.5f);
                coll_sphere_mobys_r(from_view, 0.42f, COLL_NO_LEVEL | COLL_MOVES, g_hero.moby, &w.hit);
                spawn_blaster_shot(g_hero.moby, yaw, pitch, yaw0, pitch0, &launch, target);
                vars->flash_timer = scale_ticks(15);
                /* Five sparks and a flash at the barrel. */
                for (i = 0; i < 5; i++) {
                    w.spray.random.q = 0;
                    w.spray.random.f[0] = random_float_between(-1.0f, 1.0f);
                    w.spray.random.f[1] = random_float_between(-1.0f, 1.0f);
                    w.spray.random.f[2] = random_float_between(-1.0f, 1.0f);
                    w.spray.velocity = w.spray.random;
                    vec_scale_to_length(&w.spray.velocity, &w.spray.velocity, FastVecLength(&velocity) * 0.65f);
                    FastVecAdd(&w.spray.velocity, &velocity, &w.spray.velocity);
                    vec_scale_to_length(&w.spray.velocity, &w.spray.velocity,
                                        random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                    spawn_fading_particle(&launch, &w.spray.velocity, 0x5F2F4F6F,
                                          random_int_between(scale_ticks(5), scale_ticks(10)), 10000.0f);
                }
                vec_scale_to_length(&velocity, &velocity, g_frame_time * 0.5f);
                spawn_fading_particle(&launch, &velocity, 0x2F4F7F7F,
                                      random_int_between(scale_ticks(4), scale_ticks(7)), 200000.0f);
            }
            if (m->next_seq != 4)
                MobyBlendAnimation(m, 4, 0, scale_ticks(7));
            usage = (MoveUsage *)VIA_BASE(item_usage);
            COUNT_USE(usage[ITEM_BLASTER]);
        }
    }
    /* The button is let go, or there is no ammo: back to rest. */
    if (!(((g_controller_state.held & g_hero.items[0].button_mask) && get_ammo(-1)) ||
          (!(scale_ticks(9) < g_hero.item_anim_frames) && g_hero.item_anim_active)) ||
        g_hero.state.current == HERO_STATE_STAND_STILL || level_game_mode == GAME_MODE_CUTSCENE) {
        if ((m->next_seq != ITEM_ANIM_COMES_OUT || (m->anim_flags & MOBY_ANIM_LOOPED)) &&
            g_hero.state.current != HERO_STATE_STAND_STILL && level_game_mode != GAME_MODE_CUTSCENE) {
            if (m->next_seq != ITEM_ANIM_READY)
                MobyBlendAnimation(m, ITEM_ANIM_READY, 0, scale_ticks(7));
        } else if (g_hero.state.current == HERO_STATE_STAND_STILL || level_game_mode == GAME_MODE_CUTSCENE) {
            MobySetAnimation(m, ITEM_ANIM_READY, 0);
            MobyAnimAdvance(m);
        }
        cancel_hero_item_animation();
        vars->cooldown = 0;
    }
    if (m->seq != ITEM_ANIM_FIRES && vars->flash_timer > 0) {
        /* The light of the shot goes out in its last 9 ticks. */
        red = IntToFloat(vars->flash_timer < scale_ticks(9) ? vars->flash_timer : scale_ticks(9)) * 0.7f /
              (float)scale_ticks(9);
        green = IntToFloat(vars->flash_timer < scale_ticks(9) ? vars->flash_timer : scale_ticks(9)) * 0.7f /
                (float)scale_ticks(9);
        blue = IntToFloat(vars->flash_timer < scale_ticks(9) ? vars->flash_timer : scale_ticks(9)) * 0.7f /
               (float)scale_ticks(9);
        w.point.f[0] = g_hero.motion.pos.f[0] + FastCos(fast_atan2(g_hero.facing_x, g_hero.facing_y)) * 2.0f;
        w.point.f[1] = g_hero.motion.pos.f[1] + FastSin(fast_atan2(g_hero.facing_x, g_hero.facing_y)) * 2.0f;
        w.point.f[2] = g_hero.motion.pos.f[2] + 1.0f;
        if (vars->light == -1) {
            vars->light = allocate_float_color_point_light_slot(&w.point, BLASTER_LIGHT_RANGE, 0.0f, red, green, blue);
        } else {
            PointLight *light = &level_point_lights[vars->light];
            qcopy(&light->pos, &w.point);
            light->pos.w = BLASTER_LIGHT_RANGE;
            light->red = red;
            light->green = green;
            light->blue = blue;
        }
        fast_dec_timer(&vars->flash_timer);
    } else if (vars->light != -1) {
        release_point_light_slot(vars->light);
        vars->light = -1;
        vars->flash_timer = 0;
    }
}

/* ---- Visibomb missile ---- */

extern int visibomb_render_override_active MACRO_ADDR;
extern float level_fog_near_distance MACRO_ADDR;
extern float level_fog_far_distance MACRO_ADDR;
extern float level_fog_near_intensity MACRO_ADDR;
extern float level_fog_far_intensity MACRO_ADDR;
/* KEPT: each is one byte, but as a byte the compiler would reach it in another way. */
extern int level_fog_color_red MACRO_ADDR;
extern int level_fog_color_green MACRO_ADDR;
extern int level_fog_color_blue_m __asm__("D_L00_0015F546") MACRO_ADDR;
#define FOG_RED (*(u8 *)&level_fog_color_red)
#define FOG_GREEN (*(u8 *)&level_fog_color_green)
#define FOG_BLUE (*(u8 *)&level_fog_color_blue_m)
extern float level_tfrag_draw_distance MACRO_ADDR;
extern float level_tie_draw_distance MACRO_ADDR;
extern float shrub_draw_distance MACRO_ADDR;
extern int moby_draw_distance MACRO_ADDR;
extern int level_particle_clip_dist MACRO_ADDR;
extern int level_draw_globals_live;

/* Visibomb Missile */
typedef struct VisibombMissileVars {
    Moby *gun; /* 0x00 */
    f32 speed; /* 0x04 distance in a frame */
    s32 unk_08; /* 0x08 only set to 0 */
    s32 unk_0C; /* 0x0C only set to 0 */
    s32 timer; /* 0x10 frames that it still flies; below 0 it has exploded */
    s32 camera; /* 0x14 address of the orbit camera behind it */
    f32 turn_x; /* 0x18 the stick, smoothed */
    f32 turn_y;
    Moby *flame; /* 0x20 */
    Manip *fin[2]; /* 0x24 they turn the two fins */
    s32 sound; /* 0x2C voice of the engine, -1 none */
    f32 fog_near; /* 0x30 the fog of the level, to bring it back at the end */
    f32 fog_far;
    f32 fog_near_intensity;
    f32 fog_far_intensity;
    u8 fog_color[3]; /* 0x40 */
    f32 ground_height; /* 0x44 in the first second it keeps this far above the ground */
    f32 wanted_speed; /* 0x48 speed follows this */
} VisibombMissileVars;

#define MISSILE_FRAMES scale_ticks(3000)
#define MISSILE_END_FRAMES scale_ticks(100) /* the camera stays so long where it exploded */

/* Sets up the green picture of the missile's camera: puts the fog of the level away in the vars of the missile, and
   draws with a green fog and short distances. */
void start_visibomb_view(Moby *missile) {
    VisibombMissileVars *vars;
    float near_distance, far_distance, near_intensity, far_intensity;

    vars = (VisibombMissileVars *)missile->pvars;
    near_distance = level_fog_near_distance;
    far_distance = level_fog_far_distance;
    near_intensity = level_fog_near_intensity;
    far_intensity = level_fog_far_intensity;
    visibomb_render_override_active = 1;
    vars->fog_near = near_distance;
    vars->fog_far = far_distance;
    vars->fog_near_intensity = near_intensity;
    vars->fog_far_intensity = far_intensity;
    vars->fog_color[0] = FOG_RED;
    vars->fog_color[1] = FOG_GREEN;
    vars->fog_color[2] = FOG_BLUE;
    FOG_RED = 64;
    FOG_GREEN = 96;
    FOG_BLUE = 64;
    level_fog_far_distance = 128.0f * 1024.0f;
    level_fog_near_intensity = 255.0f;
    level_draw_globals_live = 0;
    level_tie_draw_distance = 144.0f;
    level_tfrag_draw_distance = 144.0f * 1024.0f;
    shrub_draw_distance = 144.0f;
    moby_draw_distance = 144;
    level_particle_clip_dist = 320 * 1024;
    *(int *)&level_fog_near_distance = 0;
    *(int *)&level_fog_far_intensity = 0;
    SetBackgroundColor(64, 96, 64);
}
extern unsigned char level_fog_color_blue;
extern ViewParams render_view_params;

/* Brings back the fog and the background of the level, and sets the draw distances to fixed numbers if
   distances_too is set. */
void end_visibomb_view(Moby *missile, int distances_too) {
    VisibombMissileVars *vars;
    float near_distance, far_distance, near_intensity, far_intensity;
    ViewParams *view;

    vars = (VisibombMissileVars *)missile->pvars;
    visibomb_render_override_active = 0;
    near_distance = vars->fog_near;
    far_distance = vars->fog_far;
    near_intensity = vars->fog_near_intensity;
    far_intensity = vars->fog_far_intensity;
    level_fog_near_distance = near_distance;
    level_fog_far_distance = far_distance;
    level_fog_near_intensity = near_intensity;
    level_fog_far_intensity = far_intensity;
    FOG_RED = vars->fog_color[0];
    FOG_GREEN = vars->fog_color[1];
    level_fog_color_blue = vars->fog_color[2];
    level_draw_globals_live = 1;
    if (distances_too != 0) {
        level_tfrag_draw_distance = 500.0f * 1024.0f;
        level_tie_draw_distance = 720.0f;
        shrub_draw_distance = 500.0f;
        moby_draw_distance = 500;
        level_particle_clip_dist = 2000 * 1024;
    }
    view = &render_view_params;
    SetBackgroundColor(view->background[0], view->background[1], view->background[2]);
}

extern int level_hud_skip_update;
extern int level_occl_fallback_mode MACRO_ADDR;
extern float visibomb_missile_default_speed_gp SDATA(visibomb_missile_default_speed_gp);
extern Vec4 level_coll_hit_point; /* coll_hit_result.point */

/* Fires the missile from `start` and gives the player its camera. Returns its moby, 0 if there was no room for one. If
   something is in the way between the gun and the start, it explodes right there.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002b2100.c, FUN_L00_002b58d8. */
int spawn_visibomb_missile(Moby *gun, Vec4 *start, float yaw, float pitch) {
    Moby *m = CreateMoby(MOBY_CLASS_VISIBOMB_MISSILE);
    if (m) {
        VisibombMissileVars *vars = (VisibombMissileVars *)m->pvars;
        Hero *hero = &g_hero;
        Vec4 from;
        hero->visibomb_missile = (u8 *)m;
        level_hud_skip_update = 1;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = MOBY_RUNS;
        m->rot.z = yaw;
        m->rot.y = pitch;
        vars->fin[0] = &hero->visibomb_fins[0];
        vars->fin[1] = &hero->visibomb_fins[1];
        vars->gun = gun;
        qcopy(&m->pos, start);
        vars->unk_08 = 0;
        vars->unk_0C = 0;
        /* On ground that moves the missile starts with the speed of the ground. */
        if (hero->ground_moby && get_moby_ride(hero->ground_moby))
            vars->speed = FastVecLength(&hero->motion.displacement);
        else
            *(int *)&vars->speed = 0;
        vars->timer = MISSILE_FRAMES;
        *(int *)&vars->turn_x = 0;
        *(int *)&vars->turn_y = 0;
        vars->camera = 0;
        vars->ground_height = 0.4f;
        start_visibomb_view(m);
        moby_build_matrix(m);
        vars->camera = start_orbit_camera(m);
        HeroEnterMoveState(HERO_STATE_VISIBOMB, 1);
        FastMemSet(vars->fin[0], 0, 64);
        FastMemSet(vars->fin[1], 0, 64);
        AttachManipulator(m, 0, vars->fin[0]);
        AttachManipulator(m, 1, vars->fin[1]);
        {
            Moby *flame = (Moby *)spawn_trailing_flame(m);
            float speed = visibomb_missile_default_speed_gp * g_frame_time;
            vars->flame = flame;
            vars->wanted_speed = speed;
        }
        copy_hero_light(m);
        vars->sound = Moby_PlaySound(0, 4, (int)m);
        /* A wall between the gun and the start: it explodes in its first frame. */
        from.q = ((Vec4 *)&gun->pos)->q;
        from.f[2] = start->f[2];
        if (coll_line(&from, start, 0, ({
                Hero *hero2 = &g_hero;
                ((int)hero2->moby);
            }),
                      0)) {
            m->command = MISSILE_HIT_WALL;
            qcopy(&m->pos, &level_coll_hit_point);
        }
        level_occl_fallback_mode = 1;
        force_help_message(6, 0);
    }
    return (int)m;
}

extern int camera_is_underwater_lvl NOT_SDA; /* gCameraLvl.underwater */

/* The end of a missile: deletes it, and gives the camera and the hero back to the player. */
void terminate_visibomb_missile(Moby *missile, VisibombMissileVars *vars) {
    VisibombVars *gun = (VisibombVars *)vars->gun->pvars;
    if (gun != 0)
        gun->missile = 0;
    g_hero.visibomb_missile = 0;
    select_camera_mode_by_hero_alignment_and_distance(vars->camera);
    vars->camera = 0;
    HeroEnterMoveState(HERO_STATE_IDLE, 1);
    end_visibomb_view(missile, 1);
    clear_jet_camera_mode_latch();
    DeleteMoby(missile);
    camera_is_underwater_lvl = 0;
}

extern float frame_scale MACRO_ADDR;

typedef struct Matrix {
    VecQuad row[4];
} Matrix;

/* Keeps the flame at the back of the missile, a quarter turn round (at 60 Hz; 108 degrees at 50), and brings its size
   to 0.45.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002b2100.c, FUN_L00_002b5ba0. */
void place_visibomb_flame(Moby *missile, VisibombMissileVars *vars) {
    Matrix matrix, flame_matrix, missile_matrix;
    Vec4 offset, turned;
    Moby *flame = vars->flame;
    TrailingFlameVars *flame_vars;
    if (flame == 0)
        return;
    offset.q = 0;
    offset.f[1] = 0.11f;
    flame_vars = (TrailingFlameVars *)flame->pvars;
    if (0.45f < flame_vars->size) {
        flame_vars->size = flame_vars->size - frame_scale * 0.05f;
    } else if (flame_vars->size < 0.45f) {
        flame_vars->size = flame_vars->size + frame_scale * 0.05f;
    }
    vars->flame->rot.z = frame_scale * -DEG(90);
    euler_to_matrix(&flame_matrix, &vars->flame->rot);
    copy_matrix_rotation(&missile_matrix, &missile->rot_row0);
    multiply_matrix(&matrix, &missile_matrix, &flame_matrix);
    copy_matrix3x4(&vars->flame->rot_row0, &matrix);
    transform_vector(&turned, &offset, &matrix);
    FastVecAdd(&vars->flame->pos, &turned, &missile->pos);
    refresh_moby_spatial_bounds_from_basis(vars->flame);
}

extern int truncate_float_to_s32(float);

extern void spawn_fire_particle_v(void *, void *, int, int, int, int, int, int, float,
                                  float) __asm__("func_L00_0026B890");
extern void spawn_glow_particle_v(void *, void *, void *, int, int, int, int, int, float) __asm__("func_L00_002ADBB0");

extern IntVec6 glow_burst_spark_colors_a;
extern IntVec6 glow_burst_spark_colors_b;
extern float cpu_frame_load MACRO_ADDR;

/* The fire of an explosion at the place of a moby: balls of smoke, and with `sparks` also sparks and flashes. The
   sparks are fewer and slower close to the camera, and some flashes are left out when the game is slow. */
void spawn_visibomb_explosion(Moby *moby, int sparks) {
    float place[4];
    float to_camera[4];
    float velocity[4];
    IntVec6 colors_a;
    IntVec6 colors_b;
    float distance, slower, speed;
    int count, i, j;

    qcopy(place, &moby->pos);
    place[2] += 0.3f;
    spawn_twinkle_particle(place, 1, 0x40808080, 0.3f, 1.01f, 1.075f, 0.05f, 50000.0f);
    for (j = 4; j >= 0; j--) {
        spawn_twinkle_particle(place, 1, 0x40808080, 0.3f, 1.01f, 1.07f, 0.05f, 50000.0f);
    }
    if (sparks != 0) {
        FastVecSub(to_camera, level_camera_pos, &moby->pos);
        clear_vector(velocity);
        /* Close to the camera fewer sparks do. */
        distance = FastVecLength(to_camera);
        if (distance < 8.0f) {
            count = truncate_float_to_s32(distance) + 2;
        } else {
            count = 10;
        }
        slower = 0.0f;
        if (distance < 7.0f)
            slower = 7.0f - distance;
        if (count > 0) {
            i = count;
            do {
                int *color_a, *color_b;
                int frames_a, frames_b;
                speed = random_float_between(8.0f, 10.0f) * g_frame_time - slower * g_frame_time;
                colors_a = glow_burst_spark_colors_a;
                colors_b = glow_burst_spark_colors_b;
                color_a = colors_a.v + random_integer_below(6);
                color_b = colors_b.v + random_integer_below(6);
                frames_a = random_int_between(scale_ticks(15), scale_ticks(20));
                frames_b = random_int_between(scale_ticks(25), scale_ticks(30));
                spawn_fire_particle_v(&moby->pos, velocity, *color_a, *color_b, frames_a, frames_b, 0, 0, 400000.0f,
                                      speed);
            } while (--i);
        }
        if (cpu_frame_load < 0.95f) {
            spawn_glow_particle_v(moby, &moby->pos, velocity, scale_ticks(15), 127, 127, 127, 32, 3.0f);
            spawn_glow_particle_v(moby, &moby->pos, velocity, scale_ticks(24), 127, 32, 0, 32, 2.0f);
        }
        spawn_glow_particle_v(moby, &moby->pos, velocity, scale_ticks(20), 127, 64, 0, 48, 3.0f);
        spawn_glow_particle_v(moby, &moby->pos, velocity, scale_ticks(27), 96, 16, 0, 64, 2.0f);
        spawn_glow_particle_v(moby, &moby->pos, velocity, scale_ticks(29), 32, 0, 0, 32, 1.0f);
    }
}

extern u8 voice_pool[]; /* SoundVoices */
extern Moby *coll_sphere_moby_hits[];
extern int visibomb_missile_cam_flag SDATA(visibomb_missile_cam_flag);
extern float visibomb_missile_pitch_range SDATA(visibomb_missile_pitch_range);
extern float visibomb_missile_boost_speed SDATA(visibomb_missile_boost_speed);
extern float visibomb_missile_speed_blend SDATA(visibomb_missile_speed_blend);
extern float visibomb_missile_speed_follow SDATA(visibomb_missile_speed_follow);


/* Stops voice `voice` if it still plays a sound of this moby. */
#define STOP_VOICE_OF(moby, voice)                                                       \
    {                                                                                    \
        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + (voice) * sizeof(SoundVoice)); \
        if (row->owner == (moby)) {                                                      \
            if (row->state != 0)                                                         \
                Sound_StopSlot(voice);                                                   \
        }                                                                                \
    }

/* Visibomb Missile: one frame. The player steers it with the stick; Cross makes it faster and Circle blows it up. In
   its first second it stays above the ground. It explodes on what it hits, and the camera stays there for a moment. It
   ends at once when something happens to the hero, or at the edge of the level. */
void visibomb_missile_update(Moby *m) {
    Vec4 last_pos;
    Vec4 bounce;
    Vec4 up;
    Vec4 velocity;
    Vec4 edge;
    HitInfo hit;
    Vec4 place;
    VisibombMissileVars *vars = (VisibombMissileVars *)m->pvars;
    int hit_hero = 0;

    up.q = 0;
    up.f[2] = g_frame_time * 8.0f;
    bounce.q = up.q;
    up.q = 0;
    up.f[2] = 1.0f;
    level_occl_fallback_mode = 1;
    visibomb_missile_cam_flag = 1;
    jet_camera_mode();
    level_hud_skip_update = 1;
    force_help_message(6, 0);
    vars->timer--;
    /* Its time and that of the last picture are over, or the hero was disturbed. */
    if (!(-MISSILE_END_FRAMES < vars->timer) || g_hero.state.current == HERO_STATE_HURT ||
        g_hero.state.current == HERO_STATE_DYING || g_hero.state.current == HERO_STATE_STAND_STILL ||
        g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_JUMP ||
        g_hero.state.control_mode == HERO_MODE_LEDGE || g_hero.state.control_mode > HERO_MODE_CROUCH ||
        g_hero.state.control_mode == HERO_MODE_HURT || g_hero.state.control_mode == HERO_MODE_PUSHBACK ||
        g_hero.state.control_mode == HERO_MODE_SLIDE || g_hero.state.control_mode == HERO_MODE_GLIDE ||
        g_hero.state.current == HERO_STATE_APPROACH_TARGET_POSE ||
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1) /* they forget the ride */
        g_hero.state.current == HERO_STATE_RIDE ||
#endif
        g_hero.grounded_frames == 0 ||
        (((Moby *)g_hero.ground_moby) != 0 && (((Moby *)g_hero.ground_moby)->oclass == MOBY_CLASS_TELEPORTER_318 ||
                                               ((Moby *)g_hero.ground_moby)->oclass == MOBY_CLASS_TELEPORTER_1135))) {
        terminate_visibomb_missile(m, vars);
        return;
    }
    /* It has exploded: the camera stays. */
    if (vars->timer < 0) {
        if (vars->camera != 0)
            update_orbit_camera_from_target_moby((void *)vars->camera, m);
        end_visibomb_view(m, 0);
        place_visibomb_flame(m, vars);
        return;
    }
    {
        /* The speed follows the wanted speed, and that follows Cross: two steps, so it changes softly. */
        float speed = visibomb_missile_default_speed_gp * g_frame_time;
        if (g_controller_state.held & PAD_CROSS)
            speed = visibomb_missile_boost_speed * g_frame_time;
        vars->wanted_speed += (speed - vars->wanted_speed) * visibomb_missile_speed_blend;
        vars->speed += (vars->wanted_speed - vars->speed) * visibomb_missile_speed_follow;
        if (visibomb_missile_boost_speed * g_frame_time < vars->speed)
            vars->speed = visibomb_missile_boost_speed * g_frame_time;
    }
    /* The engine sounds higher when it is faster. (BUG: brackets are missing; the default speed is divided
       before it is taken off.) */
    Sound_SetPitchBend(vars->sound, truncate_float_to_s32(
                                        (vars->wanted_speed - visibomb_missile_default_speed_gp * g_frame_time /
                                                                  (visibomb_missile_boost_speed * g_frame_time -
                                                                   visibomb_missile_default_speed_gp * g_frame_time)) *
                                        visibomb_missile_pitch_range));
    if (vars->timer > 0) {
        /* Steer: the stick is smoothed; it rolls into a turn, and cannot fly a loop. */
        if (vars->timer < MISSILE_FRAMES - scale_ticks(5)) {
            float pitch;
            float dx = g_hero.stick_x - vars->turn_x;
            float dy = g_hero.stick_y - vars->turn_y;
            float follow = frame_scale * 0.1f;
            float roll_follow = frame_scale * 0.06f;
            float turn = frame_scale * 0.0122718466f;
            vars->turn_x += dx * follow;
            vars->turn_y += dy * follow;
            m->rot.x += (vars->turn_x - m->rot.x) * roll_follow;
            pitch = FastSubRots(m->rot.y, vars->turn_y * turn);
            m->rot.y = pitch;
            if (DEG(90) <= pitch) {
                m->rot.y = 1.56979632f;
            } else if (pitch <= -DEG(90)) {
                m->rot.y = -1.56979632f;
            }
            m->rot.z = FastSubRots(m->rot.z, vars->turn_x * (frame_scale * 0.0122718466f));
            add_ground_shadow(m, 0.2f);
        }
    }
    BuildSphericalOffset(&velocity, vars->speed, m->rot.z, -m->rot.y);
    qcopy(&last_pos, &m->pos);
    FastVecAdd(&m->pos, &m->pos, &velocity);
    /* First second: it stays above the ground and above creatures; other mobys do not lift it. */
    if (MISSILE_FRAMES - scale_ticks(60) < vars->timer) {
        float lowest = probe_ground_height(&m->pos, 0, 0.5f) + vars->ground_height;
        if (m->pos.z < lowest) {
            if (g_coll_hit_moby == 0 ||
                (g_coll_hit_moby->pclass != 0 && g_coll_hit_moby->pclass->type == MOBY_TYPE_CREATURE)) {
                float turn = fast_atan2(vars->speed, ApproachValue(&m->pos.z, lowest, g_frame_time * 6.0f));
                if (g_frame_time * DEG(90) < turn)
                    turn = g_frame_time * DEG(90);
                m->rot.y -= turn;
            }
        }
    }
    if (m->pos.x < 4.5f || 1018.5f < m->pos.x || m->pos.y < 4.5f || 1018.5f < m->pos.y || m->pos.z < 4.5f ||
        1018.5f < m->pos.z) {
        terminate_visibomb_missile(m, vars);
        return;
    }
    place_visibomb_flame(m, vars);
    {
        /* The fins turn with the stick. */
        Moby *ignored = m;
        build_axis_rotation_quaternion(
            &vars->fin[0]->quat, 1,
            -(vars->turn_y * 0.5f + absolute_float(vars->turn_x / 3.0f) + (vars->turn_x - m->rot.x) * 1.1f) * 0.7f);
        build_axis_rotation_quaternion(
            &vars->fin[1]->quat, 1,
            -(vars->turn_y * 0.5f + absolute_float(vars->turn_x / 3.0f) - (vars->turn_x - m->rot.x) * 1.1f) * 0.7f);
        /* A direct hit does 6 damage. */
        hit.source = m;
        hit.flags = HIT_FROM_HERO;
        hit.damage = 6.0f;
        hit.has_push = 1;
        hit.push.q = velocity.q;
        vec_set_length_xy(&hit, &hit, 1.0f);
        hit.kind = HIT_KIND_BLAST;
        hit.push.f[3] = HIT_PUSH_MARK;
        hit.push.f[2] = 1.0f;
        hit.strength = 2;
        hit.source_class = (*(unsigned short *)&m->oclass);
        /* at the start it may not hit the hero */
        if (MISSILE_FRAMES - 40 < vars->timer)
            ignored = g_hero.moby;
        if (coll_line(&last_pos, &m->pos, 0, ignored, &hit)) {
            if (coll_hit_result.moby != 0) {
                hit_hero = 0;
                if (coll_hit_result.moby == (int)g_hero.moby)
                    hit_hero = 1;
                m->command = MISSILE_HIT_MOBY;
                qcopy(&m->pos, &coll_hit_result.point);
                FastVecSub(&edge, &coll_hit_result.corner_0, &coll_hit_result.corner_1);
                vec_scale_to_length(&edge, &edge, 1.0f);
                reflect_vector(&bounce, &velocity, &coll_hit_result.normal);
                vec_scale_to_length(&bounce, &bounce, g_frame_time + g_frame_time);
                vec_scale_to_length(&up, &coll_hit_result.normal, 1.0f);
                if (vars->sound != -1) {
                    STOP_VOICE_OF(m, vars->sound)
                }
                vars->sound = -1;
            } else if (coll_hit_result.surface > 0) {
                m->command = MISSILE_HIT_WALL;
                qcopy(&m->pos, &coll_hit_result.point);
                FastVecSub(&edge, &coll_hit_result.corner_0, &coll_hit_result.corner_1);
                vec_scale_to_length(&edge, &edge, 1.0f);
                reflect_vector(&bounce, &velocity, &coll_hit_result.normal);
                vec_scale_to_length(&bounce, &bounce, g_frame_time + g_frame_time);
                vec_scale_to_length(&up, &coll_hit_result.normal, 1.0f);
                if (vars->sound != -1) {
                    STOP_VOICE_OF(m, vars->sound)
                }
                vars->sound = -1;
            }
        } else if (vars->timer == 0) {
            terminate_visibomb_missile(m, vars);
            return;
        }
    }
    /* Circle blows it up, but not in the first second. */
    if (vars->timer < MISSILE_FRAMES - scale_ticks(60)) {
        if (g_controller_state.pressed & PAD_CIRCLE) {
            m->command = MISSILE_HIT_WALL;
            if (vars->sound != -1) {
                STOP_VOICE_OF(m, vars->sound)
            }
            vars->sound = -1;
        }
    }
    if (m->command != MISSILE_FLIES) {
        int i;
        int count;
        /* The blast reaches 4 and does 6 damage to all in it; not when it hit the hero itself. */
        if (hit_hero == 0) {
            spawn_explosion(m, &bounce, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 0.0f, 1.0f, 1, 20.0f, 1, 1, -1, 0);
            count = coll_sphere_mobys_r(&m->pos, 4.0f, COLL_BOTH_SIDES, m, 0);
            place.q = ((Vec4 *)&m->pos)->q;
            SendRadialMessageToMobys(m, &place, coll_sphere_moby_hits, count, 0, HIT_FROM_HERO, HIT_KIND_BLAST, 2, 6.0f,
                                     1.0f, 1.0f);
        }
        m->flags |= MOBY_HIDDEN;
        /* It stops here. One that hit something in its first half second ends without that picture. */
        vars->speed = frame_scale * 0.0199999996f;
        vars->turn_x = vars->turn_x * 0.00999999978f;
        if (MISSILE_FRAMES - scale_ticks(30) < vars->timer) {
            vars->timer = -MISSILE_END_FRAMES;
        } else {
            vars->timer = -1;
        }
        qcopy(&place, &m->pos);
        /* Five bursts of fire around the place. */
        for (i = 4; i >= 0; i--) {
            qcopy(&m->pos, &place);
            add_random_offset_to_vector_xyz(&m->pos, 1.5f);
            spawn_visibomb_explosion(m, 1);
            qcopy(&m->pos, &place);
        }
        velocity.f[0] = 0.0f;
        m->command = MISSILE_FLIES;
    }
    if (vars->camera != 0)
        update_orbit_camera_from_target_moby((void *)vars->camera, m);
}

/* ---- Taunter ---- */

extern short thrown_mine_list[]; /* [0] is how many there are, then their numbers */

/* Taunter (item) */
typedef struct TaunterVars {
    s32 sound; /* 0x00 number of the taunt that comes next */
    s32 voice; /* 0x04 voice that plays it, -1 none */
    f32 range; /* 0x08 */
    s32 held_frames; /* 0x0C how long the button has been held since the taunt began */
    s32 crate_delay; /* 0x10 frames; chosen at random, but nothing here uses it */
    s32 crate_count; /* 0x14 crates that were in front in the last look */
    s32 playing_frames; /* 0x18 */
} TaunterVars;

/* The hero must face what the Taunter reaches, with this much to each side. */
#define TAUNT_ANGLE DEG(55)

/* Makes the enemies and the mines in front of the hero, within `range`, come to the Taunter. An enemy that another
   Taunter calls stays with the nearer one; a mine always takes the last. One random crate among those within 12 breaks
   from the noise. Returns how many followed. */
int apply_taunter_to_nearby_mobies(Moby *m, float range) {
    int count = 0;
    TaunterVars *vars;
    Moby *other;
    Vec4A pos;
    Vec4A push;
    MobyTargetInfo *info;
    int chosen;
    int crates;
    float distance;
    int i;
    *(Vec4A *)&pos = *(Vec4A *)&m->pos;
    vars = (TaunterVars *)m->pvars;
    crates = vars->crate_count;
    chosen = random_integer_below(crates > 0 ? crates : 1);
    vars->crate_count = 0;
    for (i = 0; (other = active_mobies[i]) != 0; i++) {
        info = get_moby_target_info_lvl(other);
        if (info) {
            distance = vec_distance_xy(&pos, &other->pos);
            if (distance < 12.0f) {
                unsigned oclass = *(unsigned short *)&other->oclass;
                if ((oclass >= MOBY_CLASS_BOLT_CRATE && oclass <= MOBY_CLASS_NANOTECH_CRATE) ||
                    (short)oclass == MOBY_CLASS_OOM_OOM_BOX || (short)oclass == MOBY_CLASS_AMMO_CRATE) {
                    struct Hero *hero = &g_hero;
                    if (FastDiffRots(hero->motion.rot.f[2], fast_atan2(other->pos.x - hero->motion.pos.f[0],
                                                                       other->pos.y - hero->motion.pos.f[1])) <
                        TAUNT_ANGLE) {
                        /* The number was drawn from how many crates the last call counted. */
                        if (vars->crate_count == chosen) {
                            FastVecSub(&push, &other->pos, &m->pos);
                            vec_scale_to_length(&push, &push, 1.5f);
                            PostHitMessage(other, (int)m, HIT_FROM_MOBY, &hero->motion.pos, &push, 1.0f);
                            vars->crate_delay = scale_ticks(random_int_between(5, 45));
                        }
                        vars->crate_count = vars->crate_count + 1;
                    }
                }
            }
            if (distance < range) {
                float yaw;
                struct Hero *hero = &g_hero;
                yaw = fast_atan2(other->pos.x - hero->motion.pos.f[0], other->pos.y - hero->motion.pos.f[1]);
                if (FastDiffRots(hero->motion.rot.f[2], yaw) < TAUNT_ANGLE) {
                    /* It follows the Taunter that is nearest. */
                    Moby *taunter = info->taunter;
                    if (taunter == 0) {
                        info->taunter = m;
                        count++;
                    } else if (distance < vec_distance_xy(&taunter->pos, &other->pos)) {
                        info->taunter = m;
                        count++;
                    }
                }
            }
        }
    }
    /* The mines that lie around. */
    for (i = 1; i <= thrown_mine_list[0]; i++) {
        Moby *mine = *(char **)&moby_array_start + (thrown_mine_list[i] << 8);
        if (mine) {
            if ((signed char)mine->state >= 0) {
                MineVars *mine_vars = (MineVars *)mine->pvars;
                if (vec_distance_xy(&pos, &mine->pos) < range) {
                    struct Hero *hero = &g_hero;
                    if (FastDiffRots(hero->motion.rot.f[2], fast_atan2(mine->pos.x - hero->motion.pos.f[0],
                                                                       mine->pos.y - hero->motion.pos.f[1])) <
                        TAUNT_ANGLE) {
                        mine_vars->taunter = m;
                        count++;
                    }
                }
            }
        }
    }
    return count;
}

extern u32 pad_held[]; /* g_controller_state.held */
extern void update_taunter_effect_slots(Moby *);
extern MoveUsage item_usage[]; /* by ItemId */
extern s32 taunter_effect_reset_pending MACRO_ADDR;
extern s32 taunter_effect_emission_disabled MACRO_ADDR;

/* Moby.state of the Taunter. */
enum TaunterState { TAUNTER_NEW = 0, TAUNTER_APPEARS = 1, TAUNTER_READY = 2, TAUNTER_GONE = 3 };

/* Taunter: one frame. With the button it plays the next of its sounds and calls the enemies; held, it goes on with one
   sound after the other, and calls again every fourth frame. When the button is let go, the sound stops, but not in its
   first half second.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002b2100.c, FUN_L00_002b6f10. */
void taunter_update(Moby *m) {
    TaunterVars *vars;
    s32 state;
    s32 voice;
    s32 pressed;
    s32 next;
    s32 near_distance;
    s32 far_distance;
    VoicePoolRow *row;
    s32 time;

    if (m == 0)
        return;
    vars = (TaunterVars *)m->pvars;
    if (vars == 0)
        return;
    if (vars->range == 0.0f)
        vars->range = 30.0f;
    if (m->next_seq == 2)
        m->state = TAUNTER_GONE;
    taunter_effect_emission_disabled = 1;
    if (m->state == TAUNTER_NEW) {
        vars->voice = -1;
        m->state++;
        taunter_effect_reset_pending = 1;
    }
    state = m->state;
    if ((u8)state == TAUNTER_APPEARS) {
        if (m->anim_flags & MOBY_ANIM_LOOPED) {
            m->state = state + 1;
            vars->held_frames = 0;
        }
        goto end;
    }
    if ((u8)state != TAUNTER_READY)
        goto end;
    if (m->next_seq == 3 && g_hero.item_use_locked == 0) {
        taunter_effect_emission_disabled = 0;
        vars->playing_frames++;
    } else {
        vars->playing_frames = 0;
    }
    /* No taunt plays: start one on a press, or when the button is held and has been for 17 frames, counted from the
       start of the last one. */
    if (voice_is_playing(m, vars->voice) == 0) {
        pressed = g_controller_state.pressed & ((u32)g_hero.items[0].button_mask);
        if ((pressed != 0 ||
             ((g_controller_state.held & ((u32)g_hero.items[0].button_mask)) != 0 && vars->held_frames >= 17)) &&
            g_hero.item_use_locked == 0) {
            if (pressed != 0) {
                vars->crate_delay = scale_ticks(random_int_between(15, 45));
            }
            if (item_usage[ITEM_TAUNTER].count < 65535)
                item_usage[ITEM_TAUNTER].count++;
            time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            if (item_usage[ITEM_TAUNTER].last_time < time) {
                item_usage[ITEM_TAUNTER].last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            }
            item_usage[ITEM_TAUNTER].level_mask |= 1 << g_current_level_index;
            item_usage[ITEM_TAUNTER].level_mask |= USAGE_ANYWHERE;
            if (m->next_seq != 3)
                MobyBlendAnimation(m, 3, 0, scale_ticks(3));
            vars->voice = Moby_PlaySound(vars->sound, 1, (int)m);
            /* The next taunt. The taunts come first in the sounds of the class, all with a near and a far distance of
               3. */
            next = vars->sound + 1;
            vars->sound = next;
            near_distance = truncate_float_to_s32(m->pclass->sounds[next].near * 10.0f);
            far_distance = truncate_float_to_s32(m->pclass->sounds[next].far * 10.0f);
            /* a sound with other distances is not a taunt */
            if (!(vars->sound < m->pclass->sound_count && near_distance == 30 && far_distance == near_distance))
                vars->sound = 0;
            apply_taunter_to_nearby_mobies(m, vars->range);
            vars->held_frames = 0;
            goto end;
        }
        if (vars->voice < 0) {
            if ((g_controller_state.held & ((u32)g_hero.items[0].button_mask)) != 0 && g_hero.item_use_locked == 0)
                vars->held_frames++;
            else
                vars->held_frames = 0;
            if (m->next_seq != 1)
                MobyBlendAnimation(m, 1, 0, scale_ticks(5));
            goto end;
        }
    } else {
        vars->held_frames++;
        if ((pad_held[0] & ((u32)g_hero.items[0].button_mask)) != 0 || scale_ticks(30) >= vars->playing_frames) {
            if (g_hero.item_use_locked == 0)
                /* The button is still held, or the taunt is younger than half a second: it goes on. */
                goto call_again;
        }
    }
    if (m->next_seq != 1)
        MobyBlendAnimation(m, 1, 0, scale_ticks(5));
    voice = vars->voice;
    if (voice != -1) {
        row = voice_pool + voice * sizeof(SoundVoice);
        if (row->owner == m && row->state != 0)
            Sound_StopSlot(voice);
    }
    vars->held_frames = 0;
    vars->voice = -1;
    goto end;
call_again:
    if (!(level_frame_count & 3))
        apply_taunter_to_nearby_mobies(m, vars->range);
end:
    if ((s32)(((u32)g_hero.items[0].state) ^ HERO_ITEM_RELEASED) != 0)
        update_taunter_effect_slots(m);
}

/* One ring of the sound that comes out of the Taunter. */
typedef struct TaunterRing {
    float distance; /* 0x0 from the Taunter */
    short frames_left; /* 0x4 */
    short alpha; /* 0x6 */
    short active; /* 0x8 */
    short pad0A;
} TaunterRing;

#define TAUNTER_RINGS 10

extern TaunterRing taunter_effect_slots[TAUNTER_RINGS] NOT_SDA;
extern int taunter_effect_spawn_timer MACRO_ADDR;
extern float taunter_effect_inv_lifetime MACRO_ADDR;
extern float taunter_effect_origin[] MACRO_ADDR;
extern int taunter_effect_spawn_interval_frames_gp SDATA(taunter_effect_spawn_interval_frames_gp);
extern float taunter_effect_travel_distance_gp SDATA(taunter_effect_travel_distance_gp);
extern float taunter_effect_travel_speed_gp SDATA(taunter_effect_travel_speed_gp);
extern int taunter_effect_alpha SDATA(taunter_effect_alpha);
extern int taunter_effect_lifetime_frames SDATA(taunter_effect_lifetime_frames);

extern void draw_taunter_effect_quads(Moby *);

/* One frame of the rings: adds a new one from time to time while the Taunter plays, and moves the others away from
   it. */
void update_taunter_effect_slots(Moby *taunter) {
    TaunterRing *ring;
    unsigned short frames;

    int i;
    int lifetime;
    /* A Taunter that was only now taken out: no rings yet, and work out how long one lives. */
    if (taunter_effect_reset_pending != 0) {
        for (i = TAUNTER_RINGS - 1; i >= 0; i--)
            taunter_effect_slots[i].active = 0;
        taunter_effect_reset_pending = 0;
        taunter_effect_spawn_timer = 0;
        lifetime =
            truncate_float_to_s32(taunter_effect_travel_distance_gp / (taunter_effect_travel_speed_gp * g_frame_time));
        taunter_effect_lifetime_frames = lifetime;
        taunter_effect_inv_lifetime = 1.0f / IntToFloat(lifetime);
    }
    /* A new ring in the first free place. */
    if (taunter_effect_emission_disabled == 0) {
        if (fast_dec_timer(&taunter_effect_spawn_timer) != 0) {
            i = 0;
            do {
                ring = &taunter_effect_slots[i];
                if (ring->active == 0) {
                    taunter_effect_spawn_timer = scale_ticks(taunter_effect_spawn_interval_frames_gp);
                    /* KEPT: taunter_effect_lifetime_frames, as two words after the timer. */
                    frames = *(unsigned short *)(&taunter_effect_spawn_timer + 2);
                    ring->alpha = *(unsigned short *)&taunter_effect_alpha;
                    ring->active = 1;
                    ring->frames_left = frames;
                    ring->distance = 0;
                    break;
                }
            } while (++i < TAUNTER_RINGS);
        }
    }
    for (i = 0; i < TAUNTER_RINGS; i++) {
        ring = &taunter_effect_slots[i];
        if (ring->active != 0) {
            if (FastDecTimer(&ring->frames_left) != 0)
                ring->active = 0;
            else
                ring->distance += taunter_effect_travel_speed_gp * g_frame_time;
        }
    }
    moby_point_position(taunter, 0, taunter_effect_origin);
    AddDrawCallback(draw_taunter_effect_quads, taunter);
}

extern float taunter_effect_quad_corners[];
extern float taunter_effect_quad_final_scale_gp SDATA(taunter_effect_quad_final_scale_gp);
extern float taunter_effect_quad_initial_scale_gp SDATA(taunter_effect_quad_initial_scale_gp);
extern int taunter_effect_quad_rgb_gp SDATA(taunter_effect_quad_rgb_gp);

/* Draws the rings, at right angles to the way they go. They change their size and fade out as they get older. */
void draw_taunter_effect_quads(Moby *taunter) {
    WorldQuad quad;
    float facing[4], side[4], up[4], place[4], corner[4], forward[4], offset[4];
    int i, j;
    float left, size, alpha;
    quad.tex0 = GetEffectTex(8);
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    vec_scale_to_length(forward, &taunter->rot_row1, -1.0f);
    for (i = 0; i < TAUNTER_RINGS; i++) {
        if (taunter_effect_slots[i].active != 0) {
            FastVecScale(offset, forward, taunter_effect_slots[i].distance);
            FastVecAdd(place, taunter_effect_origin, offset);
            qcopy(facing, forward);
            FastVecScale(up, &g_hero.gravity_dir, -1.0f);
            FastVecCross(side, facing, up);
            vec_scale_to_length(side, side, 1.0f);
            FastVecCross(up, side, facing);
            /* 1 for a new ring, 0 for one at its end. */
            left = IntToFloat(taunter_effect_slots[i].frames_left) * taunter_effect_inv_lifetime;
            if (left > 1.0f)
                left = 1.0f;
            size = taunter_effect_quad_final_scale_gp +
                   (taunter_effect_quad_initial_scale_gp - taunter_effect_quad_final_scale_gp) * left;
            alpha = (IntToFloat(taunter_effect_alpha) - 0.0f) * left + 0.0f;
            j = truncate_float_to_s32(alpha);
            quad.color[3] = (taunter_effect_quad_rgb_gp & 0xFFFFFF) | (j << 24);
            quad.color[2] = quad.color[3];
            quad.color[1] = quad.color[3];
            quad.color[0] = quad.color[3];
            for (j = 0; j < 4; j++) {
                FastVecScale(corner, &taunter_effect_quad_corners[j * 4], size);
                transform_vector(quad.corner[j], corner, facing);
            }
            draw_world_quad(&quad, 0, 0);
        }
    }
}

/* ---- Pyrocitor ---- */

extern float pyrocitor_glow_size SDATA(pyrocitor_glow_size);
extern float pyrocitor_flame_maximum_speed_gp SDATA(pyrocitor_flame_maximum_speed_gp);
extern int pyrocitor_flame_primary_particle_count_gp SDATA(pyrocitor_flame_primary_particle_count_gp);
extern int pyrocitor_flame_extra_particle_count_gp SDATA(pyrocitor_flame_extra_particle_count_gp);
extern float pyrocitor_flame_base_range_gp SDATA(pyrocitor_flame_base_range_gp);
extern float pyrocitor_flame_full_length_random_range_gp SDATA(pyrocitor_flame_full_length_random_range_gp);
extern float pyrocitor_flame_zero_length_random_range_gp SDATA(pyrocitor_flame_zero_length_random_range_gp);
extern int pyrocitor_ammo_use_interval_frames_gp SDATA(pyrocitor_ammo_use_interval_frames_gp);
extern Vec4 pyrocitor_light_color_start_x_gp SDATA(pyrocitor_light_color_start_x_gp);
extern Vec4 pyrocitor_light_color_end_x_gp SDATA(pyrocitor_light_color_end_x_gp);
extern Vec4 veldin1_zero_vec MACRO_ADDR;
extern f32 g_frame_time_sq MACRO_ADDR;
extern f32 flame_particle_speed_decay MACRO_ADDR;

extern char player_camera_up_axis[]; /* gCameraLvl.matrix[2] */

extern void update_pyrocitor_usage_and_cleanup(Moby *);

extern float ApproachWithVelocity_v(float, float, float, float, float *, float *) __asm__("func_00214D88");

extern void register_pyrocitor_flame_effect(Moby *, s32);

extern void update_pyrocitor_flame_effect_slots(Moby *);

#define PYROCITOR_FLAMES 15

/* Pyrocitor (item) */
typedef struct PyrocitorVars {
    Moby *glow; /* 0x00 the glow at its mouth */
    int flame[PYROCITOR_FLAMES]; /* 0x04 particles that burn what they touch, 0 none */
    char pad40[4];
    short light; /* 0x44 point light, -1 none */
    char pad46[4];
    short voice; /* 0x4A the sound of the fire, -1 none */
    short timer; /* 0x4C frames that it still burns, at least */
    short spark_timer; /* 0x4E */
    short used_frames; /* 0x50 for the help text */
} PyrocitorVars;

/* Moby.state of the Pyrocitor. */
enum PyrocitorState {
    PYROCITOR_NEW = 0,
    PYROCITOR_APPEARS = 1,
    PYROCITOR_READY = 2,
    PYROCITOR_BURNS = 3,
    PYROCITOR_GONE = 4
};

#define PYROCITOR_LIGHT_RANGE 7.5f

/* The flame stops this far in front of a wall. */
#define FLAME_WALL_GAP 0.75f

/* Pyrocitor: one frame. While the button is held it blows fire, as far as the next wall, and hits what is right in
   front of the hero at once; some of the particles burn what they touch later. It uses ammo at a fixed pace. A light in
   the colours of the fire goes with it. */
void pyrocitor_update(Moby *moby) {
    PyrocitorVars *vars = (PyrocitorVars *)moby->pvars;
    Vec4 pos, dir, start, endpoint, particle_pos, random_vec;
    HitInfo hit;
    f32 pos_out, vel_out;
    f32 speed, length, accel, damping;
    s32 burns;
    s32 i;
    s32 flags;
    void *particle;
    s32 has_ammo;
    s32 voice;
    Moby *glow;

    update_pyrocitor_usage_and_cleanup(moby);
    moby_point_position(moby, 0, &pos);
    switch (moby->state) {
        case PYROCITOR_NEW:
            vars->light = -1;
            vars->voice = -1;
            moby->state = PYROCITOR_APPEARS;
            break;
        case PYROCITOR_APPEARS:
            if (moby->seq == ITEM_ANIM_READY)
                moby->state = PYROCITOR_READY;
            if (moby->seq != ITEM_ANIM_COMES_OUT)
                break;
            if (get_moby_anim_frame(moby) > 10.0f && (g_controller_state.held & g_hero.items[0].button_mask) &&
                moby->next_seq != ITEM_ANIM_READY)
                MobyBlendAnimation(moby, ITEM_ANIM_READY, 0, scale_ticks(5));
            break;
        case PYROCITOR_READY:
            if (vars->glow == 0) {
                vars->glow = spawn_trailing_flame(moby);
                if (vars->glow != 0) {
                    vars->glow->flags |= MOBY_OWN_MATRIX;
                    ((TrailingFlameVars *)vars->glow->pvars)->size = pyrocitor_glow_size;
                }
            }
            /* The light of the last flame goes out. */
            if (vars->light != -1) {
                lerp_vector(&level_point_lights[vars->light], &level_point_lights[vars->light], &veldin1_zero_vec,
                            0.1f);
                if (FastVecLength(&level_point_lights[vars->light]) < 0.001f) {
                    release_point_light_slot(vars->light);
                    vars->light = -1;
                }
            }
            if ((g_controller_state.held & g_hero.items[0].button_mask) && !g_hero.item_use_locked && get_ammo(-1)) {
                moby->state = PYROCITOR_BURNS;
                start_equipped_item_animation();
                vars->timer = scale_ticks(10);
                if (vars->light == -1)
                    vars->light = allocate_packed_color_point_light_slot(&moby->pos, PYROCITOR_LIGHT_RANGE, 0.0f, 0);
            } else if ((g_controller_state.pressed & g_hero.items[0].button_mask) && !get_ammo(-1)) {
                Moby_PlaySound(0, 0, (int)moby);
            }
            break;
        case PYROCITOR_BURNS:
            if (!voice_is_playing(moby, vars->voice))
                vars->voice = Moby_PlaySound(1, 4, (int)moby);
            if (vars->light != -1 && moby->state == PYROCITOR_BURNS) {
                /* The light: above and in front of the hero, its colour goes to and fro in 120 frames. */
                dir.q = 0;
                dir.f[0] = 2.0f;
                dir.f[2] = 2.0f;
                transform_vector_by_basis(&dir, &dir, &g_hero.basis);
                FastVecAdd(&level_point_lights[vars->light].pos, &g_hero.motion.pos, &dir);
                level_point_lights[vars->light].pos.w = PYROCITOR_LIGHT_RANGE;
                lerp_vector(&start, &pyrocitor_light_color_start_x_gp, &pyrocitor_light_color_end_x_gp,
                            FastSin(((f32)(level_frame_count % 120) / 120.0f) * 6.28318f - 3.14159f) * 0.5f + 0.5f);
                lerp_vector(&level_point_lights[vars->light], &level_point_lights[vars->light], &start, 0.1f);
            }
            /* KEPT: `speed` is how much further the gold flame goes, and `damping` the top speed of its particles. */
            /* How far the flame reaches: 4 further with the gold weapon, and to the first wall. Every fourth frame one
               of its particles burns what it touches. */
            pos_out = vel_out = 0.0f;
            speed = IntToFloat(gold_weapon_purchased[ITEM_PYROCITOR]) * 4.0f;
            if (!(level_frame_count & 3))
                burns = 1;
            else
                burns = 0;
            if (hero_current_state == HERO_STATE_LOOK && (moby->flags & MOBY_HIDDEN)) {
                vec_scale_to_length(&start, player_camera_up_axis, -1.0f);
                FastVecAdd(&start, &start, player_camera_up_axis - 560);
                vec_scale_to_length(&dir, player_camera_up_axis - 32,
                                    pyrocitor_flame_base_range_gp + speed + FLAME_WALL_GAP);
                FastVecAdd(&endpoint, &dir, &start);
            } else {
                qcopy(&start, &pos);
                vec_scale_to_length(&dir, &g_hero.facing_x, pyrocitor_flame_base_range_gp + speed + FLAME_WALL_GAP);
                FastVecAdd(&endpoint, &dir, &pos);
            }
            /* The muzzle is in a wall. */
            if (coll_line(&g_hero.motion.body_center, &start, COLL_NO_SHAPES, 0, 0)) {
                length = 0.0f;
            } else if (coll_line(&start, &endpoint, COLL_NO_SHAPES, 0, 0)) {
                length = fast_vec_dist(&start, &level_coll_hit_point) - FLAME_WALL_GAP;
                if (length < 0.0f)
                    length = 0.0f;
            } else {
                length = pyrocitor_flame_base_range_gp + speed;
            }
            /* The particles get slower as they fly: the speed at which they stop at the end. */
            accel = flame_particle_speed_decay * g_frame_time_sq;
            damping = pyrocitor_flame_maximum_speed_gp * g_frame_time;
            ApproachWithVelocity_v(length, 1.0f, accel, damping, &pos_out, &vel_out);
            vec_scale_to_length(&dir, &dir, vel_out);
            {
                s32 initial_count, extra;
                initial_count = pyrocitor_flame_primary_particle_count_gp;
                extra = pyrocitor_flame_extra_particle_count_gp;
                /* The bright core of the flame has only one particle when it is short or the weapon is hidden. */
                if (length < 4.0f || (moby->flags & MOBY_HIDDEN))
                    initial_count = 1;
                for (i = 0; i < extra + initial_count; i++) {
                    random_vector(
                        (float *)&random_vec, 0.0f,
                        ((pyrocitor_flame_full_length_random_range_gp - pyrocitor_flame_zero_length_random_range_gp) *
                             (length / (pyrocitor_flame_base_range_gp + speed)) +
                         pyrocitor_flame_zero_length_random_range_gp) *
                            g_frame_time);
                    FastVecAdd(&random_vec, &random_vec, &dir);
                    FastVecScale(&particle_pos, &dir, random_float_between(0.0f, 1.0f));
                    FastVecAdd(&particle_pos, &particle_pos, &start);
                    if (i < initial_count)
                        flags = 1;
                    else
                        flags = 0;
                    particle = spawn_flame_particle(&particle_pos, &random_vec, flags | 4, length);
                    if (i == 2 && burns)
                        register_pyrocitor_flame_effect(moby, (s32)particle);
                }
            }
            /* What is close is hit at once, in two balls just behind the muzzle. */
            particle_pos.q = 0;
            particle_pos.f[0] = -0.3f;
            transform_vector_by_basis(&random_vec, &particle_pos, &g_hero.basis);
            FastVecAdd(&random_vec, &random_vec, &pos);
            hit.source = moby;
            hit.flags = HIT_FROM_MOBY;
            hit.damage = IntToFloat(gold_weapon_purchased[ITEM_PYROCITOR]) + 1.0f;
            hit.push.q = dir.q;
            hit.has_push = 1;
            vec_set_length_xy(&hit.push, &hit.push, 1.0f);
            hit.push.f[2] = 1.0f;
            hit.push.f[3] = HIT_PUSH_MARK;
            hit.has_push = 1;
            hit.kind = HIT_KIND_FIRE;
            coll_sphere_mobys_r(&random_vec, 0.42f, COLL_NO_LEVEL | COLL_MOVES, g_hero.moby, &hit);
            particle_pos.f[0] = -0.8f;
            transform_vector_by_basis(&random_vec, &particle_pos, &g_hero.basis);
            FastVecAdd(&random_vec, &random_vec, &pos);
            coll_sphere_mobys_r(&random_vec, 0.42f, COLL_NO_LEVEL | COLL_MOVES, g_hero.moby, &hit);
            /* Now and then a spark. */
            if (FastDecTimer(&vars->spark_timer)) {
                vars->spark_timer = truncate_float_to_s32(scale_frames(random_float_between(10.0f, 30.0f)));
                random_vector((float *)&random_vec, 0.0f, g_frame_time + g_frame_time);
                FastVecScale(&particle_pos, &dir, random_float_between(0.5f, 0.1f));
                FastVecAdd(&particle_pos, &particle_pos, &random_vec);
                spawn_sticking_spark_particle(&start, &particle_pos, gold_weapon_purchased[ITEM_PYROCITOR]);
            }
            if (level_frame_count % scale_ticks(pyrocitor_ammo_use_interval_frames_gp) == 0)
                use_ammo(-1, 1);
            has_ammo = get_ammo(-1);
            /* It burns for 10 ticks at least, even after a short press. */
            if (FastDecTimer(&vars->timer)) {
                if ((g_controller_state.held & g_hero.items[0].button_mask) && !g_hero.item_use_locked && has_ammo)
                    break;
                moby->state = PYROCITOR_READY;
                cancel_hero_item_animation();
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = (VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice));
                    if (row->owner == moby && row->state)
                        Sound_StopSlot(voice);
                }
                vars->voice = -1;
                if (!has_ammo)
                    Moby_PlaySound(0, 0, (int)moby);
            }
            break;
    }
    if (vars->glow) {
        /* The glow stays at the muzzle. */
        euler_rotation_basis(&vars->glow->rot_row0, &vars->glow->rot);
        multiply_matrix3x3(&vars->glow->rot_row0, &moby->rot_row0, &vars->glow->rot_row0);
        glow = vars->glow;
        qcopy(&glow->pos, &pos);
        moby_build_matrix(glow);
    }
    update_pyrocitor_flame_effect_slots(moby);
}
extern unsigned short pyrocitor_help_shown_count NOT_SDA;

/* Puts the Pyrocitor away when the hero lets go of it. Until the player knows it, it also counts how it is used: after
   three times for less than half a second the game explains that the button can be held.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002b2100.c, FUN_L00_002b8230. */
void update_pyrocitor_usage_and_cleanup(Moby *m) {
    PyrocitorVars *vars = (PyrocitorVars *)m->pvars;
    MoveUsage *usage;
    VoicePoolRow *row;
    int voice, frames;
    if (m->next_seq == 2) {
        m->state = PYROCITOR_GONE;
        if (vars->glow)
            DeleteMoby(vars->glow);
        if (vars->light != -1) {
            release_point_light_slot(vars->light);
            vars->light = -1;
        }
        voice = vars->voice;
        if (voice != -1) {
            row = (VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice));
            if (row->owner == m && row->state)
                Sound_StopSlot(voice);
        }
        vars->voice = -1;
        return;
    }
    if (pyrocitor_help_shown_count)
        return;
    usage = (MoveUsage *)usage_stats;
    if (usage[USAGE_LONG_FLAME].count)
        return;
    if (m->state == PYROCITOR_BURNS) {
        (*(unsigned short *)&vars->used_frames)++;
        return;
    }
    frames = vars->used_frames;
    if (frames == 0)
        return;
    if (scale_ticks(120) < frames) {
        if (usage[USAGE_LONG_FLAME].count <= 65534)
            usage[USAGE_LONG_FLAME].count++;
        voice = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
        if (usage[USAGE_LONG_FLAME].last_time < voice)
            usage[USAGE_LONG_FLAME].last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
        usage[USAGE_LONG_FLAME].level_mask =
            usage[USAGE_LONG_FLAME].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
    } else if (vars->used_frames < scale_ticks(30)) {
        g_hero.short_flames++;
    }
    vars->used_frames = 0;
    if (g_hero.short_flames >= 3)
        help_request(HELP_USE_PYROCITOR, HELP_RECORD_USE_PYROCITOR);
}
extern char screen_globals_base[];
extern int pyrocitor_spark_texture_gp SDATA(pyrocitor_spark_texture_gp);
extern float pyrocitor_spark_random_vector_magnitude_scale_gp SDATA(pyrocitor_spark_random_vector_magnitude_scale_gp);
extern float pyrocitor_spark_start_size SDATA(pyrocitor_spark_start_size);
extern float pyrocitor_spark_end_size SDATA(pyrocitor_spark_end_size);
extern int pyrocitor_spark_initial_color_start_gp SDATA(pyrocitor_spark_initial_color_start_gp);
extern int pyrocitor_spark_initial_color_end_gp SDATA(pyrocitor_spark_initial_color_end_gp);
extern int pyrocitor_spark_second_color_start_gp SDATA(pyrocitor_spark_second_color_start_gp);
extern int pyrocitor_spark_second_color_end_gp SDATA(pyrocitor_spark_second_color_end_gp);
extern int pyrocitor_spark_random_frame_count_min_gp SDATA(pyrocitor_spark_random_frame_count_min_gp);
extern int pyrocitor_spark_random_frame_count_max_gp SDATA(pyrocitor_spark_random_frame_count_max_gp);
extern int pyrocitor_spark_burst_count_gp SDATA(pyrocitor_spark_burst_count_gp);

extern void make_hit_descriptor_v(char *arg, int a, int b, void *src, float scale) __asm__("func_L00_0025A8C0");

/* One frame of the particles that burn what they touch. Each one also throws sparks ten frames before its end. A
   particle that is over, or that became something else, leaves its place in the list. */
void update_pyrocitor_flame_effect_slots(Moby *m) {
    float push[4];
    HitInfo hit;
    Vec4 velocity;
    float random[4];
    float place[4];
    char *flames = ((char *)m->pvars) + 4; /* KEPT: PyrocitorVars.flame, as bytes */
    unsigned char *gold = (unsigned char *)VIA_BASE(gold_weapon_purchased);
    int i;

    for (i = 0; i < PYROCITOR_FLAMES; i++) {
        Particle *flame = *(Particle **)(flames - (-(i * 4)));
        if (flame == 0) {
            continue;
        }
        if (flame->type == PART_TYPE_FLAME && (signed char)flame->shape >= 0) {
            float radius = flame->size / PART_SIZE_ONE * 0.5f;
            Vec4 *direction = (Vec4 *)flame->data; /* its velocity */
            int frames;
            vec_set_length_xy(push, direction, 1.0f);
            push[2] = 1.0f;
            push[3] = HIT_PUSH_MARK;
            make_hit_descriptor_v((char *)&hit, (int)m, HIT_FROM_MOBY, push, IntToFloat(gold[ITEM_PYROCITOR]) + 1.0f);
            hit.kind = HIT_KIND_FIRE;
            hit.strength = 1;
            hit.source_class = *(unsigned short *)&m->oclass;
            coll_sphere_mobys_r(&flame->pos, radius, 0, m, &hit);
            frames = flame->timer;
            if (frames == 10) {
                int j;
                for (j = 0; j < pyrocitor_spark_burst_count_gp; j++) {
                    int color;
                    int color2;
                    int frames_a;
                    int frames_b;
                    qcopy(&velocity, direction);
                    random_vector(random, 0.0f, pyrocitor_spark_random_vector_magnitude_scale_gp * g_frame_time);
                    velocity.f[3] = pyrocitor_spark_start_size;
                    random[2] = g_frame_time * 4.0f;
                    random[3] = pyrocitor_spark_end_size;
                    color = FastTweenColor(pyrocitor_spark_initial_color_start_gp, pyrocitor_spark_initial_color_end_gp,
                                           random_float_between(0.0f, 1.0f));
                    /* (BUG: the swapped colour is not used, so these sparks look the same for both.) */
                    swap_packed_color_channels(color, gold[ITEM_PYROCITOR]);
                    color2 = FastTweenColor(pyrocitor_spark_second_color_start_gp, pyrocitor_spark_second_color_end_gp,
                                            random_float_between(0.0f, 1.0f));
                    swap_packed_color_channels(color2, gold[ITEM_PYROCITOR]);
                    frames_a = truncate_float_to_s32(
                        scale_frames(random_float_between((float)pyrocitor_spark_random_frame_count_min_gp,
                                                          (float)pyrocitor_spark_random_frame_count_max_gp)));
                    frames_b = truncate_float_to_s32(
                        scale_frames(random_float_between((float)pyrocitor_spark_random_frame_count_min_gp,
                                                          (float)pyrocitor_spark_random_frame_count_max_gp)));
                    random_vector(place, 0.0f, radius + radius);
                    FastVecAdd(place, place, &flame->pos);
                    PartType02Spawn(place, &velocity, random, color, color2, 10, frames_a, frames_b,
                                    pyrocitor_spark_texture_gp);
                }
            } else if (frames < 2) {
                *(int *)(flames - (-(i * 4))) = 0;
            }
        } else {
            *(int *)(flames - (-(i * 4))) = 0;
        }
    }
}

/* Puts a particle in the first free place of the list of flames that burn. When it is full, the particle only shows.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b2100.c, FUN_L00_002b8798. */
void register_pyrocitor_flame_effect(Moby *moby, s32 particle) {
    s32 *vars = (s32 *)moby->pvars;
    s32 i = 0;
    s32 *flames; /* KEPT: PyrocitorVars.flame, from the start of the vars */
    s32 offset;

    while (i < PYROCITOR_FLAMES) {
        offset = i * 4;
        flames = (s32 *)((u8 *)vars + 4);
        if (*(s32 *)((u8 *)flames + offset) == 0) {
            *(s32 *)((u8 *)flames + offset) = particle;
            break;
        }
        i++;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_002B9AA8);


/* ---- Tesla Claw ---- */

/* KEPT: usage_stats up to USAGE_LONG_BEAM, as a struct; with an index the code is different. */
typedef struct UsageToLongBeam {
    MoveUsage before[USAGE_LONG_BEAM];
    MoveUsage long_beam;
} UsageToLongBeam;

extern unsigned short tesla_claw_help_shown_count[];
extern unsigned short usage_stats_entry26_count[]; /* usage_stats[USAGE_LONG_BEAM].count */
extern float hero_joint_ease_11_scale;
extern unsigned char hero_globals_base[]; /* gold_weapon_purchased[ITEM_TESLA_CLAW] */
extern int tesla_beam_start_pending SDATA(tesla_beam_start_pending);
extern char level_camera_matrix[]; /* gCameraLvl.matrix */

extern void initialize_tesla_claw_beam(Moby *);

/* Moby.state of the Tesla Claw. */
enum TeslaClawState {
    TESLA_NEW = 0,
    TESLA_READY = 1,
    TESLA_STATE_2 = 2, /* this one and STATE_5 do nothing; nothing sets them */
    TESLA_FIRES = 3,
    TESLA_GONE = 4,
    TESLA_STATE_5 = 5
};

/* A target that is behind the hero (more than 120 degrees to the side) or further than this is lost. */
#define TESLA_LOSE_DISTANCE 20.0f
#define TESLA_LIGHT_RANGE 7.5f

/* Tesla Claw: one frame. While the button is held the beam is on, and uses ammo every 10 frames (at 60 Hz). It loses a
   target that is too far away or behind the hero. One that died holds the beam for a moment longer. The targets are
   chosen and hit in update_tesla_beam. It also counts how the weapon is used: after three times in a row for less than
   half a second the game explains that the button can be held. The light round the hero comes and goes with the
   beam. */
void tesla_claw_update(Moby *m) {
    Vec4 offset;
    TeslaClawVars *vars = (TeslaClawVars *)m->pvars;
    int active;
    int put_away = g_hero.items[0].state == HERO_ITEM_RELEASED;
    int ammo;
    Hero *hero;

    if ((g_controller_state.pressed & g_hero.items[0].button_mask) && !g_hero.item_use_locked) {
        vars->reach = 0.8f;
    }
    hero_joint_ease_11_scale = 0.9f;
    active = 0;
    ammo = get_ammo(-1);
    /* Help, only while the hero stands, runs or watches. */
    if (tesla_claw_help_shown_count[0] == 0 && usage_stats_entry26_count[0] == 0 && g_hero.short_beams >= 3) {
        if ((unsigned int)g_hero.state.control_mode <= HERO_MODE_RUN ||
            g_hero.state.control_mode == HERO_MODE_NO_CONTROL)
            help_request(HELP_USE_TESLA_CLAW, HELP_RECORD_USE_TESLA_CLAW);
    }
    if ((g_controller_state.held & g_hero.items[0].button_mask) && m->state != TESLA_GONE && m->state != TESLA_NEW &&
        !g_hero.item_use_locked && g_hero.state.current != HERO_STATE_STAND_STILL) {
        if (vars->start_timer == 0) {
            if (ammo > 0) {
                /* One ammo every 10 ticks; the two waits until the next hit count in these steps. */
                if (FastDecTimer(&vars->ammo_timer)) {
                    FastDecTimer(&vars->hit_wait);
                    FastDecTimer(&vars->hit_wait2);
                    use_ammo(-1, 1);
                    vars->ammo_timer = scale_ticks(10);
                }
                if (vars->light == -1) {
                    vars->light = allocate_packed_color_point_light_slot(&m->pos, TESLA_LIGHT_RANGE, 0.0f, 0);
                } else if (vars->brightness < scale_ticks(10)) {
                    vars->brightness++;
                }
                active = 1;
                /* Lose a target that is behind the hero, not on the screen, or too far away. */
                if (vars->target) {
                    if (2.0943f < FastDiffRots(g_hero.motion.rot.f[2],
                                               fast_atan2(vars->target->pos.x - g_hero.motion.pos.f[0],
                                                          vars->target->pos.y - g_hero.motion.pos.f[1])) ||
                        !vars->target->visible ||
                        TESLA_LOSE_DISTANCE < fast_vec_dist(&vars->target->pos, &g_hero.motion.pos)) {
                        vars->target = 0;
                        vars->may_change = 0;
                    }
                }
                if (vars->target2) {
                    if (2.0943f < FastDiffRots(g_hero.motion.rot.f[2],
                                               fast_atan2(vars->target2->pos.x - g_hero.motion.pos.f[0],
                                                          vars->target2->pos.y - g_hero.motion.pos.f[1])) ||
                        !vars->target2->visible ||
                        TESLA_LOSE_DISTANCE < fast_vec_dist(&vars->target2->pos, &g_hero.motion.pos)) {
                        vars->target2 = 0;
                        vars->may_change2 = 0;
                    }
                }
                qcopy(&vars->start, &m->pos);
                vars->start.f[2] += 0.7f;
                qcopy(&vars->end, &vars->start);
                /* A target that is dead or no longer a target (may_change) keeps the beam for 50 ticks; one that had
                   only 1 health for 5. */
                if (vars->target && vars->may_change) {
                    int hold_ticks = 50;
                    MobyTargetInfo *info;
                    short frames;
                    vars->hold_frames++;
                    info = get_moby_target_info_lvl(vars->target);
                    if (info && info->max_health == 1)
                        hold_ticks = 5;
                    frames = vars->hold_frames;
                    if (!(frames < scale_ticks(hold_ticks))) {
                        vars->target = 0;
                        vars->may_change = 0;
                    }
                } else {
                    vars->hold_frames = 0;
                }
                if (vars->target2 && vars->may_change2) {
                    int hold_ticks = 50;
                    MobyTargetInfo *info;
                    short frames;
                    vars->hold_frames2++;
                    info = get_moby_target_info_lvl(vars->target2);
                    if (info && info->max_health == 1)
                        hold_ticks = 5;
                    frames = vars->hold_frames2;
                    if (!(frames < scale_ticks(hold_ticks))) {
                        vars->target2 = 0;
                        vars->may_change2 = 0;
                    }
                } else {
                    vars->hold_frames2 = 0;
                }
                /* Which way the beam goes: as the camera, the weapon at a wall, or the hero points. Only the way
                   counts: how long it is comes from tesla_beam_length, whatever `reach` is. */
                vars->reach += (IntToFloat(hero_globals_base[0]) * 6.0f + 12.0f - vars->reach) * (frame_scale * 0.07f);
                if (g_hero.state.current == HERO_STATE_LOOK) {
                    offset.f[0] = 1.2f;
                    offset.f[1] = 0.0f;
                    offset.f[2] = 0.0f;
                    transform_vector_by_basis(&offset, &offset, level_camera_matrix);
                    vars->start.f[2] = offset.f[2] + m->pos.z;
                    vars->start.f[0] = offset.f[0] + g_hero.motion.pos.f[0];
                    vars->start.f[1] = offset.f[1] + g_hero.motion.pos.f[1];
                    offset.f[0] = vars->reach;
                    offset.f[1] = 0.0f;
                    offset.f[2] = 0.0f;
                    transform_vector_by_basis(&offset, &offset, level_camera_matrix);
                    FastVecAdd(&vars->end, &vars->start, &offset);
                } else if (g_hero.item_near_wall == 1) {
                    moby_point_position(m, 0, &vars->start);
                    offset.f[0] = 0.0f;
                    offset.f[1] = -vars->reach;
                    offset.f[2] = 0.0f;
                    transform_vector_by_basis(&offset, &offset, &m->rot_row0);
                    FastVecAdd(&vars->end, &vars->start, &offset);
                } else {
                    moby_point_position(m, 0, &vars->start);
                    vec_scale_to_length(&vars->end, &g_hero.basis, vars->reach);
                    FastVecAdd(&vars->end, &vars->start, &vars->end);
                }
                initialize_tesla_claw_beam(m);
                update_tesla_beam(m);
                add_late_draw_callback(draw_tesla_beam, m);
            } else {
                vars->target = 0;
                vars->target2 = 0;
                vars->may_change = 0;
                vars->may_change2 = 0;
                vars->hit_wait = 0;
                vars->hit_wait2 = 0;
            }
        }
    } else {
        vars->target = 0;
        vars->target2 = 0;
        vars->may_change = 0;
        vars->may_change2 = 0;
    }
    if (!active) {
        tesla_beam_start_pending = 1;
        if (vars->brightness > 0)
            vars->brightness--;
        if (vars->sound != -1) {
            VoicePoolRow *row = (VoicePoolRow *)(voice_pool + vars->sound * sizeof(SoundVoice));
            if (row->owner == m && row->state)
                Sound_StopSlot(vars->sound);
        }
        vars->sound = -1;
    } else if (!voice_is_playing(m, vars->sound)) {
        vars->sound = Moby_PlaySound(4, 4, (int)m);
    }
    /* Without a living target the beam may look for a new one. */
    if (!vars->target || vars->target->state == MOBY_FREE || vars->target->state == MOBY_DELETED ||
        !(vars->target->flags & MOBY_IS_TARGET))
        vars->may_change = 1;
    if (!vars->target2 || vars->target2->state == MOBY_FREE || vars->target2->state == MOBY_DELETED ||
        !(vars->target2->flags & MOBY_IS_TARGET))
        vars->may_change2 = 1;
    switch (m->state) {
        case TESLA_NEW:
            vars->start_timer = scale_ticks(16);
            vars->light = allocate_packed_color_point_light_slot(&vars->start, 0.0f, 0.0f, 0);
            tesla_beam_start_pending = 1;
            m->state = TESLA_READY;
            vars->point_count = 20;
            vars->sound = -1;
            vars->target2 = 0;
            vars->target = 0;
            vars->may_change = 0;
            vars->may_change2 = 0;
            vars->hit_wait2 = 0;
            vars->hit_wait = 0;
            break;
        case TESLA_READY:
            fast_dec_timer(&vars->start_timer);
            if (active) {
                start_equipped_item_animation();
                m->state = TESLA_FIRES;
            }
            if ((g_controller_state.pressed & (hero = &g_hero)->items[0].button_mask) && !hero->item_use_locked) {
                if (active) {
                    MoveUsage *usage = (MoveUsage *)VIA_BASE(item_usage);
                    COUNT_USE(usage[ITEM_TESLA_CLAW]);
                    start_equipped_item_animation();
                    m->state = TESLA_FIRES;
                } else {
                    vars->target = 0;
                    vars->target2 = 0;
                    vars->may_change = 0;
                    vars->may_change2 = 0;
                    m->state = TESLA_READY;
                    Moby_PlaySound(0, 0, (int)m);
                    cancel_hero_item_animation();
                }
            }
            break;
        case TESLA_STATE_2:
            break;
        case TESLA_FIRES:
            if ((g_controller_state.released & g_hero.items[0].button_mask) || !active || g_hero.item_use_locked) {
                hero = &g_hero;
                /* More than 70 ticks: the player knows that the button can be held. */
                if (scale_ticks(70) < hero->item_anim_frames)
                    COUNT_USE(((UsageToLongBeam *)usage_stats)->long_beam);
                if (g_hero.item_anim_frames < scale_ticks(30))
                    g_hero.short_beams++;
                else
                    g_hero.short_beams = 0;
                vars->target = 0;
                vars->target2 = 0;
                vars->may_change = 0;
                vars->may_change2 = 0;
                vars->reach = 0.0f;
                cancel_hero_item_animation();
                m->state = TESLA_READY;
            }
            break;
        case TESLA_GONE:
            break;
        case TESLA_STATE_5:
            break;
    }
    if (vars->light != -1) {
        float bright;
        /* The light, blue, above and in front of the hero. */
        qzero(&offset);
        offset.f[0] = 2.0f;
        offset.f[2] = 2.0f;
        transform_vector_by_basis(&offset, &offset, &g_hero.basis);
        level_point_lights[vars->light].pos.x = g_hero.motion.pos.f[0] + offset.f[0];
        level_point_lights[vars->light].pos.y = g_hero.motion.pos.f[1] + offset.f[1];
        level_point_lights[vars->light].pos.z = g_hero.motion.pos.f[2] + offset.f[2];
        level_point_lights[vars->light].pos.w = TESLA_LIGHT_RANGE;
        bright = IntToFloat(vars->brightness) / (float)scale_ticks(10);
        level_point_lights[vars->light].blue = bright;
        bright = bright * 0.7f;
        level_point_lights[vars->light].green = bright;
        level_point_lights[vars->light].red = level_point_lights[vars->light].green;
        if (put_away && vars->light != -1) {
            release_point_light_slot(vars->light);
            vars->light = -1;
        }
    }
    if (put_away && vars->light == -1)
        m->state = TESLA_GONE;
}
extern int tesla_beam_reset_word SDATA(tesla_beam_reset_word);
extern int tesla_beam_initial_frame_count_gp SDATA(tesla_beam_initial_frame_count_gp);
extern int tesla_beam_scaled_initial_frame_count MACRO_ADDR;
extern int tesla_color SDATA(tesla_color);
extern float tesla_beam_length SDATA(tesla_beam_length);
extern int tesla_wave_phase SDATA(tesla_wave_phase);
extern int tesla_side_phase SDATA(tesla_side_phase);
extern int tesla_side_size_phase SDATA(tesla_side_size_phase);
extern short tesla_arc_timers[] MACRO_ADDR;
extern short tesla_arc_lifetimes[] MACRO_ADDR;
extern short tesla_arc_lifetimes_1[] MACRO_ADDR;
extern short tesla_arc_lifetimes_2[] MACRO_ADDR;
extern short tesla_arc_lifetimes_3[] MACRO_ADDR;
extern short tesla_arc_bright_times[] MACRO_ADDR;
extern short tesla_arc_bright_times_1[] MACRO_ADDR;
extern short tesla_arc_bright_times_2[] MACRO_ADDR;
extern short tesla_arc_bright_times_3[] MACRO_ADDR;
extern Vec4 l00_tesla_beam_previous_point_window[];
extern Vec4 tesla_beam_points[];
extern int tesla_beam_waves[];
extern Vec4 tesla_side_offsets[];
extern int tesla_side_waves[];

#define TESLA_BEAM_POINTS 20

/* Starts a new beam if the last one is over: puts its points on a line from the claw, and takes the small arcs off it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002b2100.c, FUN_L00_002b9310. */
void initialize_tesla_claw_beam(Moby *moby) {
    Vec4 way;
    Vec4 step;
    TeslaClawVars *vars;
    int i;
    int j;

    vars = (TeslaClawVars *)moby->pvars;
    if (tesla_beam_start_pending == 0) {
        return;
    }
    tesla_beam_start_pending = 0;
    tesla_beam_reset_word = 0;
    tesla_beam_scaled_initial_frame_count = scale_ticks(tesla_beam_initial_frame_count_gp);
    tesla_color = 0x7F2020;
    FastVecSub(&way, &vars->end, &vars->start);
    vec_scale_to_length(&step, &way, tesla_beam_length / (float)TESLA_BEAM_POINTS);
    qcopy(tesla_beam_points, &vars->start);
    for (i = 1; i < TESLA_BEAM_POINTS; i++) {
        FastVecAdd(&tesla_beam_points[i], &l00_tesla_beam_previous_point_window[i], &step);
        tesla_beam_waves[i] = 0;
        clear_vector(&tesla_side_offsets[i]);
        tesla_side_waves[i] = 0;
    }
    /* No arcs yet; how long each of the four lives, and for how many frames it is bright. */
    for (j = 0; j < 4; j++) {
        tesla_arc_timers[j] = -1;
    }
    tesla_arc_lifetimes[0] = 8;
    tesla_arc_lifetimes_2[0] = 8;
    tesla_arc_bright_times[0] = 4;
    tesla_arc_lifetimes_1[0] = 4;
    tesla_arc_bright_times_1[0] = 2;
    tesla_arc_bright_times_2[0] = 4;
    tesla_arc_lifetimes_3[0] = 4;
    tesla_arc_bright_times_3[0] = 2;
    tesla_wave_phase = 0;
    tesla_side_phase = 0;
    tesla_side_size_phase = 0;
}
