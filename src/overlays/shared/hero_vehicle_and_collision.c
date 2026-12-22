/* The end of the hero's frame and the actions most levels share: the probes for walls and edges ahead, all the
   timers, the Swingshot's targets, HeroEnterMoveState (every state's start), the way into and out of water, bobbing
   on it, items used from the pad, jumping, and how fast the legs go. Starts at 0x00221A98.

   Levels with fewer bodies to play as have their own copies of some of these (hero_update_ground_material.c,
   hero_update_ledge_grab.c, hero_update_bone_attachment.c). docs/game/hero_motion.md tells how it fits together. */
#include "common.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "structs/pad.h"
#include "pvars/blaster.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/hero_high_jump_input.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/vendor_menu.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "structs/collision.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/hero_motion.h"
#include "enums/game_mode.h"
#include "structs/hero_views.h"
#include "enums/hero_anim.h"
#include "structs/hero_attack.h"
#include "structs/hero_speed_step.h"
#include "structs/records.h"
#include "structs/hit_message.h"
#include "structs/usage_stats.h"
#include "pvars/swing_target.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/ui/hud.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "enums/ground_type.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/cheat.h"

extern int gameplay_event_frame_count MACRO_ADDR;
extern unsigned char hero_globals_base[] NOT_SDA;
extern CollisionHit coll_hit_result;
extern MoveUsage item_usage[];
extern unsigned int pad_held;
extern MoveUsage usage_stats[];

extern struct Hero g_hero;

extern s32 level_frame_count MACRO_ADDR;

extern s32 probe_hero_forward_collision_v(f32 *, f32, f32) __asm__("func_L00_0020A8B8");

extern int coll_line_r(void *from, void *to, int mask, void *ignore, int) __asm__("func_L00_001EFFF0");

/* Moves the hero, and looks ahead of them now and then. Every third frame: how far a wall is, up to 4 units, how
   steep it is, and whether it is a crate. Every fifth frame, on the ground: whether they stand before an edge, and
   how deep the drop is there (edge_ahead, edge_drop_depth), with a ray 1.1 units ahead, 20 down. The depth counts
   from 1 unit over the feet. edge_probe_offset is how far ahead the edge is. Ground less than 2 units below their
   feet is no edge.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/hero/00221310.c, FUN_L00_00221310. */
void update_hero_motion_and_collision_probes(void) {
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#define probe_hero_forward_collision(radius, reach, distance) probe_hero_forward_collision_v(distance, radius, reach)
#include "overlays/shared/hero_move_and_probe.inc"
#undef HERO_LEVEL
#undef probe_hero_forward_collision
}

extern struct PadState g_controller_state;
extern HeroFidgetTimer idle_fidget_wait_timers[];
extern int level_game_mode_s SDATA(level_game_mode); /* KEPT: the same variable, read through the gp here */
extern u8 gHaveBoltGrabber NOT_SDA;
extern float g_frame_time MACRO_ADDR;


extern void push_hero_off_wall(void);
/* The last part of hero_update: tilts the hero (update_hero_tilt), counts all their timers, and works out a few
   places that others use. A hero lower than 1 unit in the level starts again, after a fade to black. The Hologuise
   goes on or off when vehicle_toggle_timer runs out; a Square press in those 18 frames, when it comes off, puts the
   wrench in the hand. still_frames counts how long a falling hero has not really moved, by the last 8 steps: stuck.
   reach_distance and reach_height are how far bolts and the like come to them, four times as far and 2.6 times as
   high with the Bolt Grabber, which does nothing for either Clank. near_ground_point is just over the ground under a
   hero who is less than 4 units over it, or else their middle.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/hero/00221310.c, FUN_L00_002215c8. */
void update_hero_timers_and_reach_state(void) {
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#define hero_countdown_records idle_fidget_wait_timers
#include "overlays/shared/hero_timers.inc"
#undef HERO_LEVEL
#undef hero_countdown_records
}

extern float g_frame_scale_sq MACRO_ADDR;

/* Pushes the hero away from a wall they were stopped by in the air, until their body no longer touches it. It starts
   when they touch one while almost still, with the stick let go, and goes on for 5 frames after the last touch. */
/* FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
void push_hero_off_wall(void) {
    float too_near;
    float distance;
    float clearance;
    float yaw;

    if (g_hero.wall_hit != 0 && g_hero.ground_distance > 0.0f && g_hero.motion.full_speed < g_frame_time * 3.0f &&
        FastVecLength(&g_hero.motion.velocity) < g_frame_time * 3.0f && g_hero.stick_magnitude < 0.2f) {
        if (g_hero.state.control_mode == HERO_MODE_IDLE || g_hero.state.control_mode == HERO_MODE_FALL ||
            g_hero.state.control_mode == HERO_MODE_JUMP || g_hero.state.control_mode == HERO_MODE_PUSHBACK ||
            g_hero.state.control_mode == HERO_MODE_RUN) {
            g_hero.wall_push_timer = scale_ticks(5);
        }
    }
    if (g_hero.wall_push_timer != 0) {
        distance = vec_distance_xy(&g_hero.motion.pos, &g_hero.wall_contact_point);
        clearance = g_hero.capsule_radius * 0.9f;
        if (distance < clearance) {
            yaw = fast_atan2(g_hero.motion.pos.f[0] - g_hero.wall_contact_point.f[0],
                             g_hero.motion.pos.f[1] - g_hero.wall_contact_point.f[1]);
            if (distance < g_hero.capsule_radius * 0.05f) {
                yaw = g_hero.motion.rot.f[2];
            }
            too_near = distance - clearance;
            Spring(&too_near, &g_hero.wall_push_speed, 0.0f, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f,
                   g_frame_time * 2.8f);
            g_hero.motion.platform_delta.f[0] = FastCos(yaw) * g_hero.wall_push_speed;
            g_hero.motion.platform_delta.f[1] = FastSin(yaw) * g_hero.wall_push_speed;
            g_hero.motion.platform_delta.f[2] = 0.0f;
        }
    } else {
        g_hero.wall_push_speed = 0.0f;
    }
}

extern int stick_direction_vs_facing(void);
/* How many frames apart the flick of the stick and Cross may be for a high jump: 12, but none when the stick points
   forwards. */
int get_hero_high_jump_input_window_frames(void) {
    int frames = scale_ticks(12);
    int dir = stick_direction_vs_facing();
    if (dir == STICK_FORWARD) {
        frames = 0;
    } else if (dir == STICK_BACK) {
        frames = scale_ticks(12);
    }
    return frames;
}
extern void stick_target_v(int, float) __asm__("func_L00_00211F80");

/* Which way the stick points, seen from the hero: a StickDirection. */
int stick_direction_vs_facing(void) {
    float turn;
    int dir = STICK_FORWARD;
    stick_target_v(0, 1.0f);
    turn = FastSubRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]);
    if (FastDiffRots(turn, DEG(180)) < DEG(45)) {
        dir = STICK_BACK;
    } else if (FastDiffRots(turn, -DEG(90)) < DEG(45)) {
        dir = STICK_RIGHT;
    } else if (FastDiffRots(turn, DEG(90)) < DEG(45)) {
        dir = STICK_LEFT;
    }
    return dir;
}
extern char *updated_mobys MACRO_ADDR;

extern float score_hero_target_candidate_v(void *, int *, float, float, float, float) __asm__("func_L00_0020DD48");

/* Picks the best Swingshot target the hero can swing from: the lowest score of angle and distance
   (score_hero_target_candidate), out of those in front of them, in range, and not more than 3 units under them. They
   may be further to the side while falling out of a swing, and must be in the middle of the view in first person.
   One that is not on the screen gets 10 points more. swing_target_in_sight is set when no wall is in between.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00221310.c, FUN_L00_00221ee0. */
void select_hero_grapple_swing_target(void) {
    Moby *moby;
    Moby *best;
    SwingTargetVars *vars;
    float best_score, score, max_range, yaw_limit, pitch_limit, yaw;
    int out_of_reach;
    Vec4 from, to;

    best = 0;
    g_hero.swing_target_in_sight = 0;
    best_score = 1e8f;
    for (moby = (Moby *)updated_mobys; moby != 0; moby = moby->next) {
        if (moby->oclass != MOBY_CLASS_SWINGSHOT_SWINGING_VERSATARGET)
            continue;
        vars = (SwingTargetVars *)moby->pvars;
        if (vars->toggled == 0)
            continue;
        if (moby->flags & MOBY_HIDDEN)
            continue;
        if (3.0f < g_hero.motion.pos.f[2] - moby->pos.z)
            continue;
        if (vars->max_range != 0.0f && vars->max_range < fast_vec_dist(&g_hero.motion.pos, &moby->pos))
            continue;
        yaw_limit = DEG(45);
        if (g_hero.state.current == HERO_STATE_GRAPPLE_SWING_FALL)
            yaw_limit = DEG(70);
        pitch_limit = DEG(45);
        if (g_hero.state.current == HERO_STATE_GRAPPLE_SWING_FALL)
            pitch_limit = DEG(65);
        if (g_hero.state.current == HERO_STATE_LOOK || g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
            pitch_limit = DEG(5);
            yaw_limit = pitch_limit;
        }
        yaw = g_hero.motion.rot.f[2];
        max_range = 16.0f;
        if (vars->max_range != 0.0f)
            max_range = vars->max_range;
        score = score_hero_target_candidate_v(moby, &out_of_reach, yaw, max_range, yaw_limit, pitch_limit);
        if (out_of_reach != 0)
            continue;
        if (moby->visible == 0)
            score += 10.0f;
        if (vars->clip_volume >= 0 && is_point_in_cuboid(&g_hero.motion.pos, vars->clip_volume) != 0)
            continue;
        if (score < best_score) {
            best_score = score;
            best = moby;
        }
    }
    g_hero.swing_target = best;
    if (best != 0) {
        qcopy(&from, &g_hero.motion.pos);
        from.f[2] += 0.5f;
        qcopy(&to, &best->pos);
        if (coll_line(&from, &to, COLL_NO_SHAPES, 0, 0) == 0) {
            g_hero.swing_target_dist = best_score;
            g_hero.swing_target_in_sight = 1;
        }
    }
}

/* Picks the best Swingshot target that pulls the hero to it, by the same score. It may be up to 30 units away, or as
   far as the target says (max_range), but not nearer than 4; on a rail it is looked for along the rail. Returns
   whether no wall is in between. While they are pulled the target stays. */
int select_hero_grapple_target(void) {
    Moby *moby;
    Moby *best;
    SwingTargetVars *vars;
    float best_score, score, max_range, yaw_limit, pitch_limit, yaw;
    int out_of_reach;
    Vec4 from, to;

    if (g_hero.state.control_mode == HERO_MODE_GRAPPLE) {
        return g_hero.grapple_target_in_sight;
    }
    best = 0;
    best_score = 1e8f;
    g_hero.grapple_target_in_sight = 0;
    for (moby = (Moby *)updated_mobys; moby != 0; moby = moby->next) {
        if (moby->oclass != MOBY_CLASS_SWINGSHOT_VERSATARGET)
            continue;
        if (moby->flags & MOBY_HIDDEN)
            continue;
        vars = (SwingTargetVars *)moby->pvars;
        if (vars->toggled != 0)
            continue;
        if (vars->max_range != 0.0f && vars->max_range < fast_vec_dist(&g_hero.motion.pos, &moby->pos))
            continue;
        yaw_limit = DEG(30);
        pitch_limit = -1.0f;
        if (g_hero.state.current == HERO_STATE_LOOK || g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
            pitch_limit = DEG(5);
            yaw_limit = pitch_limit;
        }
        yaw = g_hero.motion.rot.f[2];
        if (g_hero.state.control_mode == HERO_MODE_GRIND)
            yaw = g_hero.rail_dir_yaw;
        max_range = 30.0f;
        if (vars->max_range != 0.0f)
            max_range = vars->max_range;
        score = score_hero_target_candidate_v(moby, &out_of_reach, yaw, max_range, yaw_limit, pitch_limit);
        if (out_of_reach != 0)
            continue;
        if (vec_distance_xy(&g_hero.motion.pos, &moby->pos) < 4.0f)
            continue;
        if (moby->visible == 0)
            score += 10.0f;
        if (vars->clip_volume >= 0 && is_point_in_cuboid(&g_hero.motion.pos, vars->clip_volume) != 0)
            continue;
        if (score < best_score) {
            best_score = score;
            best = moby;
        }
    }
    if (best != 0) {
        SwingTargetVars *best_vars;
        g_hero.grapple_target = best;
        qcopy(&from, &g_hero.motion.pos);
        from.f[2] += 0.5f;
        qcopy(&to, &best->pos);
        best_vars = (SwingTargetVars *)best->pvars;
        g_hero.grapple_hangs = best_vars->hangs_after;
        g_hero.grapple_target_radius = best_vars->length;
        g_hero.grapple_target_dist = best_score;
        if (coll_line(&from, &to, COLL_NO_SHAPES, 0, 0) == 0) {
            g_hero.grapple_target_in_sight = 1;
        }
    }
    return g_hero.grapple_target_in_sight;
}

extern void set_hero_idle_state_for_vehicle_mode(void);

extern int truncate_float_to_s32(float);

extern int level_game_mode MACRO_ADDR;
extern int level_pool_draw_tiles MACRO_ADDR;
extern int level_pool_draw_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int pal_mode MACRO_ADDR;
extern float frame_scale MACRO_ADDR;

extern unsigned char gCheats[] MACRO_ADDR;
extern int look_stat_timer SDATA(look_stat_timer);
extern short hero_run_step_start_frames;
extern short hero_state_f_jump_velocity_keys; /* KEPT: a small type, for the gp-relative address; HeroVelocityKey[] */
extern HeroVelocityKey hero_state_d_jump_velocity_keys[];
extern HeroVelocityKey hero_state_12_jump_velocity_keys[];
extern unsigned char hero_run_jump_anim_ids[];
extern HeroAttack attack_records[];
extern float hero_anim_blend_curves[][25];

/* Puts the hero into a state: its mode, its camera, its speeds, and its animation when play_anim is set (2: also while
   a cutscene runs). Returns 0 when the state is refused, or when another one starts in its place; but 1 when IDLE
   becomes the idle state of Clank, of Giant Clank or of the Hologuise. */
int HeroEnterMoveState(int state, int play_anim){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_enter_state.inc"
#undef HERO_LEVEL
}

/* Lets the hero stand still, in the state that the body they are in has for it. */
void set_hero_idle_state_for_vehicle_mode(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_stand_still.inc"
#undef HERO_LEVEL
}

/* Stops a throw that has just begun while the hero barely moves, and starts it again as HERO_STATE_GLOVE_THROW, which
   uses the whole body and not only the arm. Returns whether it did. */
int try_start_hero_weapon_fire_state(void) {
    if (g_hero.state.current == HERO_STATE_RUN || g_hero.state.current == HERO_STATE_STOP ||
        g_hero.state.current == HERO_STATE_IDLE) {
        if (g_hero.item_anim_active != 0 && g_hero.item_anim_frames < scale_ticks(6) && g_hero.stick_magnitude < 0.7f &&
            g_hero.item_hands == 0) {
            cancel_hero_item_animation();
            g_hero.item_anim_fade = 2;
            HeroEnterMoveState(HERO_STATE_GLOVE_THROW, 1);
            return 1;
        }
    }
    return 0;
}
struct Moby;
#define AIR_FULL 10000 /* Hero.underwater_air */

extern unsigned char item_available[];
extern int camera_is_underwater_lvl[];

extern int HeroEnterMoveState(int, int);
extern void HeroEnterMoveState_r(int, int) __asm__("func_L00_00222B80");

/* Counts down the hero's air under water, 15 seconds without the O2 Mask, and takes them out of the water: they
   drown, or come out at the top. Who has just no air left while they swim up near the surface is spared. A hero on
   the surface with ground just above dives. Returns whether the state changed.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/hero/00227778.c, FUN_L00_00227778. */
int try_transition_hero_water_state(void) {
    Vec4 start;
    Vec4 end;
    int used;
    int state;

    if (g_hero.state.control_mode == HERO_MODE_SWIM) {
        if (item_available[ITEM_O2_MASK] != 0) {
            used = 0;
        } else {
            used = AIR_FULL / (scale_ticks(60) * 15);
            show_hud_element(HUD_SLOT_AIR, HUD_ICON_AIR_METER, init_hud_bubbles, update_hud_bubbles, draw_air_hud_meter,
                             &g_hero.underwater_air, AIR_FULL);
        }
        g_hero.underwater_air -= used;
        if (g_hero.underwater_air < 0)
            g_hero.underwater_air = 0;
        if (g_hero.underwater_air == 0 &&
            (!(g_hero.water_surface_z - 2.0f < g_hero.motion.pos.f[2]) || !(g_hero.motion.rot.f[1] < -DEG(50)) ||
             !(g_frame_time < g_hero.motion.displacement.f[2]))) {
            state = HERO_STATE_DROWN;
        } else if (g_hero.water_surface_z + 0.4f < g_hero.motion.pos.f[2]) {
            camera_is_underwater_lvl[0] = 0;
            state = HERO_STATE_FALL;
        } else {
            goto on_surface;
        }
    change_state:
        HeroEnterMoveState(state, 1);
        return 1;
    } else if (g_hero.state.current != HERO_STATE_DROWN && g_hero.state.current != HERO_STATE_SWIM_HURT) {
        g_hero.underwater_air = AIR_FULL;
    }
on_surface:
    if (g_hero.state.control_mode != HERO_MODE_WATER_SURFACE)
        return 0;
    qcopy(&start, &g_hero.motion.pos);
    start.f[2] = g_hero.water_surface_z + 0.01f;
    qcopy(&end, &start);
    end.f[2] += 0.3f;
    if (coll_line_r(&start, &end, COLL_NO_SHAPES, g_hero.moby, 0)) {
        if (item_available[ITEM_HYDRO_PACK] != 0 && (pad_held & (PAD_R2 | PAD_R1)) != 0) {
            state = HERO_STATE_HYDRO_PACK_DASH;
            goto change_state;
        }
        /* KEPT: declared as a function without a result, so the compiler does not merge this call with the one
           above. */
        HeroEnterMoveState_r(HERO_STATE_SWIM, 1);
        return 1;
    }
    return 0;
}

extern int level_frame_count MACRO_ADDR;

/* Puts a hero who has reached the water into it: on its surface, or under it (HERO_STATE_SWIM_IDLE) when there is
   water above them. Only where the water is deeper than 0.8, and not on the way up in a jump. Returns whether it did.
   */
int try_enter_hero_water_state(void) {
    int enter;
    Vec4 from;
    Vec4 to;
    float reach;
    float ray_length;

    if (g_hero.state.current == HERO_STATE_DROWN) {
        return 0;
    }
    enter = 0;
    if (g_hero.in_water != 0) {
        if (g_hero.state.control_mode == HERO_MODE_SWIM) {
            /* Comes up from a dive. */
            if (g_hero.state.step != STEP_DIVES && 0.0f < g_hero.motion.displacement.f[2] &&
                g_hero.water_surface_z - 0.4f < g_hero.motion.pos.f[2]) {
                enter = 1;
            }
        } else if (g_hero.state.control_mode != HERO_MODE_WATER_SURFACE &&
                   g_hero.state.control_mode != HERO_MODE_LEDGE) {
            reach = 0.2f;
            if (reach < absolute_float(g_hero.motion.velocity.f[2]) + 0.07f) {
                reach = absolute_float(g_hero.motion.velocity.f[2]) + 0.07f;
            }
            if (absolute_float(g_hero.water_surface_z - (g_hero.motion.pos.f[2] + 0.45f)) < reach) {
                if (g_hero.state.control_mode != HERO_MODE_JUMP || g_hero.past_jump_apex != 0) {
                    if (0.8f < g_hero.water_depth && g_hero.motion.displacement.f[2] < 0.0f) {
                        enter = 1;
                    }
                }
            }
            if (g_hero.motion.pos.f[2] < g_hero.water_surface_z - 0.8f) {
                if (g_hero.state.control_mode != HERO_MODE_JUMP || g_hero.past_jump_apex != 0) {
                    enter = 1;
                }
            }
        }
    }
    reach = 0.27f;
    if (reach < absolute_float(g_hero.motion.velocity.f[2]) + 0.07f) {
        reach = absolute_float(g_hero.motion.velocity.f[2]);
    }
    if (g_hero.state.current == HERO_STATE_WATER_JUMP && g_hero.past_jump_apex != 0 &&
        g_hero.motion.pos.f[2] < g_hero.water_surface_z - 0.7f) {
        enter = 1;
    }
    /* Looks for water overhead now and then, in case the hero got under it some other way. */
    if (g_hero.state.control_mode != HERO_MODE_SWIM && g_hero.state.control_mode != HERO_MODE_WATER_SURFACE &&
        g_hero.state.control_mode != HERO_MODE_HURT && g_hero.state.control_mode != HERO_MODE_DYING &&
        g_hero.state.current != HERO_STATE_WATER_JUMP && level_frame_count % 16 == 0) {
        ray_length = 4.0f;
        if (level_frame_count % 64 == 0) {
            ray_length = 16.0f;
        }
        hero_get_collision_ray_endpoints(&from, &to, 0, ray_length, 1.3f);
        if (coll_line(&from, &to, COLL_NO_SHAPES, g_hero.moby, 0) != 0) {
            g_hero.ground_type = CollType();
            if (g_hero.ground_type == GROUND_WATER) {
                from.f[2] = coll_hit_result.point.f[2] - 0.01f;
                if (coll_line(&from, &to, COLL_NO_SHAPES, g_hero.moby, 0) == 0) {
                    HeroEnterMoveState(HERO_STATE_SWIM_IDLE, 1);
                    return 1;
                }
            }
        }
    }
    if (enter != 0) {
        HeroEnterMoveState(HERO_STATE_WATER_SURFACE_ENTRY, 1);
        play_hero_sound(3 /* the hero goes into water */, 0);
    }
    return enter;
}

/* Lets the hero bob on the water, a spring that dies out, and puts them at its height, eased. The height is that of
   the water, or of the floor under the hoverboard. */
void update_hero_water_height_and_bobbing(void) {
    float water_z;

    if (g_hero.state_timer > scale_ticks(10) || g_hero.surface_bob < 0.0f ||
        g_hero.state.prev_control_mode == HERO_MODE_SWIM || g_hero.state.prev2_control_mode == HERO_MODE_SWIM) {
        if (g_hero.state.current == HERO_STATE_WATER_SURFACE_MOVE) {
            Spring(&g_hero.surface_bob, &g_hero.water_spring_vel, 0.0f, g_frame_scale_sq * 0.03f,
                   g_frame_scale_sq * 0.3f, g_frame_time * 1.5f);
            g_hero.surface_bob_vel = 0.0f;
        } else {
            g_hero.surface_bob_vel -=
                g_frame_scale_sq * 0.005f * g_hero.surface_bob + frame_scale * 0.045f * g_hero.surface_bob_vel;
            if (absolute_float(g_hero.surface_bob) < 0.001f && g_hero.surface_bob_vel < 0.0001f) {
                g_hero.surface_bob_vel = 0.0f;
            }
        }
    }
    g_hero.surface_bob += g_hero.surface_bob_vel;
    if (g_hero.state.current == HERO_STATE_WATER_SURFACE_MOVE && 0.0f < g_hero.surface_bob) {
        if (0.0f < g_hero.surface_bob_vel) {
            g_hero.surface_bob_vel = 0.0f;
        }
        ApproachValue(&g_hero.surface_bob, 0.0f, g_frame_time * 0.7f);
    }
    if (g_hero.state.current != HERO_STATE_FREEZE_IN_WATER) {
        water_z = g_hero.water_surface_z;
        if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
            water_z = g_hero.board_floor_z;
        }
        Spring(&g_hero.surface_z, &g_hero.surface_z_vel, water_z, g_frame_scale_sq * 0.027f, g_frame_scale_sq * 0.3f,
               0.0f);
    }
    g_hero.motion.pos.f[2] = g_hero.surface_z + -0.12f + g_hero.surface_bob;
}
extern int chosen_items;
extern int hero_hover_start_tap_timer SDATA(hero_hover_start_tap_timer);


/* Gadget and weapon input for the current hero state: starts the matching move and returns 1 when the state changed. */
int process_hero_equipped_item_input(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_item_input.inc"
#undef HERO_LEVEL
}

extern int get_hero_high_jump_input_window_frames(void);

/* Jumps when Cross was pressed in the last `buffer` frames: a high jump when crouch is held and the stick was flicked
   close enough to the press, or else a normal jump, unless only_high_jump is set. Returns whether it did. */
int try_start_hero_jump(int buffer, int only_high_jump) {
    s32 frames_ago;
    int window;

    if (!pad_pressed_within(PAD_CROSS, buffer, &frames_ago))
        return 0;
    window = get_hero_high_jump_input_window_frames();
    if ((pad_held & (PAD_R2 | PAD_R1)) != 0) {
        if (window > 0 && check_pad_press_separation(PAD_CROSS, PAD_MOVE, buffer + window, window)) {
            HeroEnterMoveState(HERO_STATE_HIGH_JUMP, 1);
            return 1;
        }
    }
    if (only_high_jump != 0)
        return 0;
    HeroEnterMoveState(HERO_STATE_JUMP, 1);
    return 1;
}
extern HeroSpeedStep hero_speed_steps[];
extern short
    l00_hero_speed_step_animation_frame_offsets; /* KEPT: a small type, for the gp-relative address; int[2][2] */

/* Sets how fast the walk or run animation plays, so that the feet keep up with the ground, and changes between the
   two when the hero's speed asks for it. */
void update_hero_animation_for_movement_speed(void) {
    int step;
    int old_step;
    int too_slow;

    if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
        g_hero.anim_speed = g_hero.motion.full_speed * 54.0f;
        if (g_hero.anim_speed < 0.7f)
            g_hero.anim_speed = 0.7f;
    } else if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        g_hero.anim_speed = g_hero.motion.full_speed * 90.0f;
        if (g_hero.anim_speed < 0.5f)
            g_hero.anim_speed = 0.5f;
    } else {
        if (scale_ticks(4) < g_hero.step_frames && g_hero.run_start_blending == 0) {
            too_slow = g_hero.ground_speed < hero_speed_steps[g_hero.state.step].min_speed * g_frame_time;
            if (too_slow || hero_speed_steps[g_hero.state.step].max_speed * g_frame_time < g_hero.ground_speed) {
                if (scale_ticks(4) < g_hero.step_frames && g_hero.run_start_blending == 0) {
                    old_step = g_hero.state.step;
                    if (too_slow) {
                        while (g_hero.ground_speed < hero_speed_steps[g_hero.state.step].min_speed * g_frame_time) {
                            g_hero.state.step--;
                        }
                    } else {
                        while (hero_speed_steps[g_hero.state.step].max_speed * g_frame_time < g_hero.ground_speed) {
                            g_hero.state.step++;
                        }
                    }
                    if (g_hero.state.step < STEP_WALKING)
                        g_hero.state.step = STEP_WALKING;
                    if (g_hero.state.step > STEP_RUNNING)
                        g_hero.state.step = STEP_RUNNING;
                    step = g_hero.state.step;
                    if (old_step != step) {
                        /* Starts the new animation with the same foot in front. */
                        int anim = HERO_ANIM_WALK + step;
                        int old_anim = HERO_ANIM_WALK + old_step;
                        AnimSeq *new_seq = g_hero.moby->pclass->seqs[anim];
                        AnimSeq *old_seq = g_hero.moby->pclass->seqs[old_anim];
                        int offset = ((int *)&l00_hero_speed_step_animation_frame_offsets + step)[old_step * 2];
                        int start_frame =
                            (g_hero.moby->next_frame * new_seq->nframes / old_seq->nframes + offset) % new_seq->nframes;
                        set_hero_animation(anim, start_frame, (float)scale_ticks(8));
                    }
                }
            }
        }
        switch (g_hero.state.step) {
            case STEP_WALKING:
                g_hero.anim_speed = g_hero.ground_speed * 157.0f;
                if (g_hero.anim_speed < 0.6f)
                    g_hero.anim_speed = 0.6f;
                if (4.0f < g_hero.anim_speed)
                    g_hero.anim_speed = 4.0f;
                break;
            case STEP_RUNNING:
                g_hero.anim_speed = g_hero.ground_speed * 14.0f;
                if (g_hero.anim_speed < 0.6f)
                    g_hero.anim_speed = 0.6f;
                if (2.2f < g_hero.anim_speed)
                    g_hero.anim_speed = 2.2f;
                break;
        }
    }
}

/* Takes away the moby of an idle animation, and shows the pack the hero wears again. */
void remove_hero_cached_moby_and_clear_slot_three_moby_flags(void) {
    if (g_hero.fidget_moby != 0) {
        DeleteMoby(g_hero.fidget_moby);
        g_hero.fidget_moby = 0;
    }
    if (g_hero.items[3].moby != 0) {
        g_hero.items[3].moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
    if (g_hero.items[3].moby2 != 0) {
        g_hero.items[3].moby2->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
}
