/* The boss of Gemlik Base (level 13), Qwark in his starfighter, and most of the level's own objects. Starts at
   0x002EBD00 (was vendor_002EBD00.c).

   The starfighter: its update function, its attacks, the tractor beam and its parts. What it calls to move, to be hurt
   and to fire is in space_fighters_and_rockets.c.
   Then: force fields and gates, the moby that shows the help about the force fields, one that passes on states, the
   rocket of the Blarg fighter that hovers, a shot, the poison vessel, the Blarg space commando with its shock wave, the
   water, the lift, and a moby that waits until groups of enemies are beaten.

   docs/game/gemlik_starfighter.md tells how the fight goes, docs/game/gemlik.md has the rest of the level.

   In this file, in order:
     Qwark's starfighter: draw_starfighter_tractor_beam
     The starfighter itself: qwarks_starfighter_update
     Its parts: spawn_moby_joint_attachment
     Force fields: hurt_mobys_at_forcefield
     Help, switches and gates: tower_help_update
     The rocket of the Blarg fighter that hovers: create_attached_rocket
     The shot of the turrets: spawn_gemlik_projectile
     The poison vessel: spawn_poison_vessel_destruction_effects
     The Blarg space commando: BlargSpaceCommandoUpdate
     Water: gemlik_bobbing_pool_tile_update
     The lift: Lift1270Update
     Groups of enemies: count_live_mobys_in_list */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/l13_gemlik/qwark_starfighter_and_forcefield.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/shared/projectile_expiry_particles.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "overlays/shared/ship_pickup_and_rocket.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "asm_functions/level_06.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "data/level_13.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/ripple_patches.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "game/system/stub.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "game/audio/music.h"
#include "game/render/partupd.h"
#include "overlays/l13_gemlik/space_fighters_and_rockets.h"
#include "overlays/l13_gemlik/scene_controller.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/moby_anim.h"
#include "enums/item_id.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/cuboid.h"
#include "structs/gs_packet.h"
#include "structs/help.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/music.h"
#include "structs/path.h"
#include "structs/point_light.h"
#include "structs/space_flight.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/water_pool.h"
#include "structs/world_quad.h"
#include "structs/water_look.h"
#include "enums/game_mode.h"
#include "pvars/gemlik.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/draw_lists.h"
extern Hero g_hero;
extern char level_moby_killed[];
extern char voice_pool[];
extern SpaceFlight level_render_state;
extern CollisionHit gemlik_coll_hit;
extern int gemlik_frame_count MACRO_ADDR;
extern int truncate_float_to_s32(float);
extern float g_frame_time MACRO_ADDR; /* seconds in a frame */
extern float g_frame_time_sq MACRO_ADDR;
extern float frame_scale MACRO_ADDR; /* 1 at 60 frames a second */
extern Moby *gemlik_mobys MACRO_ADDR; /* umbris_mobys */
extern int g_current_level_index MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern unsigned char help_stats_base[] NOT_SDA;
extern char hero_globals_base[] NOT_SDA;

typedef int Quad __attribute__((mode(TI))); /* KEPT: qzero and qcopy are calls; here the 16 bytes go in one move */

/* The level is 1024 m wide, and outside of it there is no grid for mobys, so nothing may leave it. */
#define IS_NEAR_LEVEL_EDGE(pos, low, high) \
    ((pos).x < (low) || (pos).x > (high) || (pos).y < (low) || (pos).y > (high) || (pos).z < (low) || (pos).z > (high))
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

/* ---- Qwark's starfighter ---- */

#define BEAM_JOINT 19 /* of the starfighter, where the tractor beam starts */
extern char gemlik_up_axis[] MACRO_ADDR; /* straight up */

/* Draws the tractor beam from the starfighter to StarfighterVars.beam_end, as a row of see-through quads that come
   towards the starfighter. The last 10 m fade out.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l13/gameplay/entities/002ea8c8.c, FUN_L13_002ea8c8. */
void draw_starfighter_tractor_beam(Moby *moby) {
    StarfighterVars *vars = (StarfighterVars *)moby->pvars;
    WorldQuad quad;
    float start[4];
    float way[4];
    float pos[4];
    float offset[4];
    float side[4];
    float up[4];
    float edge[4];
    float length;
    float step;
    float distance;
    float width;
    float pieces;
    float zero = 0.0f;
    float one = 1.0f;
    long texture;

    texture = GetEffectTex(52);
    quad.color[3] = 0x40808080;
    quad.color[2] = 0x40808080;
    quad.color[1] = 0x40808080;
    quad.color[0] = 0x40808080;
    quad.tex0 = texture;
    quad.tex1 = 0xFF9000000260LL;
    quad.clamp = 4;
    quad.alpha = 0x8000000048LL;
    quad.uv[0][0] = zero;
    quad.uv[2][0] = zero;
    quad.uv[1][0] = one;
    quad.uv[3][0] = one;
    quad.uv[0][1] = zero;
    quad.uv[1][1] = zero;
    quad.uv[2][1] = one;
    quad.uv[3][1] = one;
    moby_point_position(moby, BEAM_JOINT, start);
    FastVecSub(way, &vars->beam_end, start);
    clamp_vec_length(way, way, 100.0f);
    length = FastVecLength(way);
    pieces = length / 100.0f;
    if (pieces < 1.0f) {
        step = 1.0f;
    } else {
        step = pieces;
    }
    vec_scale_to_length(way, way, step);
    qcopy(pos, start);
    distance = zero;
    vec_scale_to_length(offset, way, IntToFloat(gemlik_frame_count % 20) / 20.0f);
    FastVecSub(pos, pos, offset);
    while (distance < length) {
        width = (distance * 0.0f) / (length + length) + 0.5f; /* always 0.5 */
        FastVecCross(side, way, gemlik_up_axis);
        vec_scale_to_length(side, side, width);
        FastVecCross(up, way, side);
        vec_scale_to_length(up, up, width);
        FastVecSub(edge, pos, up);
        FastVecSub(quad.corner[0], edge, side);
        FastVecAdd(quad.corner[1], edge, side);
        FastVecAdd(edge, pos, up);
        FastVecSub(quad.corner[2], edge, side);
        FastVecAdd(quad.corner[3], edge, side);
        if (10.0f < length && length - 10.0f < distance) {
            int color = truncate_float_to_s32((length - distance) * 6.4f) << 24 | 0x808080;
            quad.color[3] = color;
            quad.color[2] = color;
            quad.color[1] = color;
            quad.color[0] = color;
        }
        draw_world_quad(&quad, 0, 1);
        distance += step;
        FastVecAdd(pos, pos, way);
    }
}

/* What the starfighter does in each stage of the fight: fires rockets and mines by its timers, in the state
   STARFIGHTER_FLIES_AND_FIRES while it is the turn of the rockets, and starts or ends the tractor beam. The beam
   starts when the hero is 60 to 100 m away; the homing rockets then hit the jet that it holds. In STAGE_SHIELD it only
   waits until its fighters are shot down. */
void update_qwarks_starfighter_attack_commands(Moby *moby, StarfighterVars *vars) {
    float muzzle[4];
    float distance;
    int sound;
    VoicePoolRow *voice;

    switch (moby->command) {
        case STAGE_ROCKETS:
            if (moby->state == STARFIGHTER_FLIES_AND_FIRES) {
                if (!fast_dec_timer(&vars->timer)) {
                    return;
                }
                fire_starfighter_homing_rocket(moby, vars);
                vars->timer = scale_ticks(60);
                vars->shots++;
                if (vars->shots < 11) {
                    return;
                }
                vars->shots = 0;
                moby->state = STARFIGHTER_FLIES;
                vars->timer = scale_ticks(300);
            } else {
                if (!fast_dec_timer(&vars->timer)) {
                    return;
                }
                if (!(vars->lines_said & SAID_STAGE_1)) {
                    if (queue_starfighter_voice_line(moby, vars, LINE_STAGE_1, 2)) {
                        vars->lines_said |= SAID_STAGE_1;
                    }
                }
                vars->timer = scale_ticks(30);
                moby->state = STARFIGHTER_FLIES_AND_FIRES;
            }
            return;

        case STAGE_BEAM_AND_ROCKETS:
        case STAGE_BEAM_AND_BOTH:
        case STAGE_BEAM_AND_BOTH_2:
            fast_dec_timer(&vars->rocket_timer);
            fast_dec_timer(&vars->beam_timer);
            fast_dec_timer(&vars->timer);
            if (moby->state != STARFIGHTER_PULLS) {
                sound = vars->beam_sound;
                if (sound != -1) {
                    voice = VOICE_ROW(sound);
                    if (voice->owner == moby && voice->state) {
                        Sound_StopSlot(sound);
                    }
                    vars->beam_sound = -1;
                }
                moby_point_position(moby, BEAM_JOINT, muzzle);
                distance = fast_vec_dist(muzzle, &g_hero.motion.pos);
                if (vars->beam_timer == 0 && distance < 100.0f && 60.0f < distance) {
                    if (vars->timer != 0) {
                        return;
                    }
                    if (vars->rocket_timer != 0) {
                        return;
                    }
                    vars->beam_timer = scale_ticks(600);
                    qcopy(&vars->beam_end, muzzle);
                    vars->beam_has_jet = 0;
                    moby->state = STARFIGHTER_PULLS;
                    return;
                }
                if (moby->command == STAGE_BEAM_AND_ROCKETS) {
                    moby->state = STARFIGHTER_FLIES_AND_FIRES;
                    if (vars->timer != 0) {
                        return;
                    }
                } else {
                    if (vars->timer != 0) {
                        return;
                    }
                    if (fast_dec_byte_timer(&vars->shots) != 0 && vars->rocket_timer == 0) {
                        vars->fires_mines ^= 1;
                        if (!vars->fires_mines) {
                            vars->shots = random_int_between(4, 6);
                            moby->state = STARFIGHTER_FLIES_AND_FIRES;
                        } else {
                            vars->shots = random_int_between(20, 50);
                            moby->state = STARFIGHTER_FLIES;
                        }
                        vars->timer = scale_ticks(120);
                        return;
                    }
                    if (vars->fires_mines != 0) {
                        fire_mine_83_projectile(moby, vars);
                        vars->timer = scale_ticks(20);
                        vars->rocket_timer = scale_ticks(240);
                        return;
                    }
                }
            } else {
                if (vars->beam_timer == 0) {
                    if (vars->rocket_timer != 0) {
                        return;
                    }
                    vars->beam_timer = scale_ticks(600);
                    vars->timer = scale_ticks(120);
                    moby->state = STARFIGHTER_FLIES_AND_FIRES;
                    Moby_PlaySound(5, 0, moby);
                    return;
                }
                if (vars->timer != 0 || vars->beam_has_jet != 1) {
                    return;
                }
            }
            fire_starfighter_homing_rocket(moby, vars);
            vars->timer = scale_ticks(60);
            vars->rocket_timer = scale_ticks(120);
            return;

        case STAGE_ROCKETS_AND_MINES:
        case STAGE_LAST_MINES:
            if (!fast_dec_timer(&vars->timer)) {
                return;
            }
            if (moby->command == STAGE_ROCKETS_AND_MINES) {
                if (fast_dec_byte_timer(&vars->shots) != 0) {
                    vars->fires_mines ^= 1;
                    if (!vars->fires_mines) {
                        vars->shots = random_int_between(4, 6);
                        moby->state = STARFIGHTER_FLIES_AND_FIRES;
                    } else {
                        vars->shots = random_int_between(20, 50);
                        moby->state = STARFIGHTER_FLIES;
                    }
                    vars->timer = scale_ticks(60);
                } else if (vars->fires_mines == 0) {
                    fire_starfighter_homing_rocket(moby, vars);
                    vars->timer = scale_ticks(60);
                } else {
                    fire_mine_83_projectile(moby, vars);
                    vars->timer = scale_ticks(20);
                }
            } else {
                moby->state = STARFIGHTER_FLIES;
                fire_mine_83_projectile(moby, vars);
                vars->timer = scale_ticks(20);
            }
            return;

        case STAGE_SHIELD:
            moby->state = STARFIGHTER_FLIES;
            if (vars->fighters_left != 0) {
                return;
            }
            moby->command = STAGE_BEAM_AND_BOTH;
            queue_starfighter_voice_line(moby, vars, LINE_SHIELD_DOWN, 2);
            {
                FighterJetVars *jet = (FighterJetVars *)g_hero.ship_moby->pvars;
                jet->target = 0;
                jet->locked_target = 0;
                jet->target_timer = 0;
                jet->lost_timer = 0;
            }
            return;

        default:
            return;
    }
}
/* ---- The starfighter itself ---- */

#define STARFIGHTER_ESCORTS 8
/* From this long after the start of the fight on (6 seconds each), a new try is easier. */
#define STARFIGHTER_LATE_1 26
#define STARFIGHTER_LATE_2 41

#define HERO ((Hero *)VIA_BASE(g_hero))
#define PATH(vars, i) ((LevelPath *)gemlik_paths[(vars)->paths[i]])
#define STAGE_PATH qwarks_starfighter_command_path_slots[moby->command]

/* draw_segmented_hud_meter of this level: the address name is the one of level 6, 32 bytes before it. */
#define DRAW_STARFIGHTER_HEALTH (int)((char *)draw_segmented_hud_meter_base + 32)

extern int qwarks_starfighter_attachment_class_ids[];
extern char qwarks_starfighter_boss_start_time_format[];
extern char qwarks_starfighter_high_elapsed_time_adjustment_message[];
extern char qwarks_starfighter_mid_elapsed_time_adjustment_message[];
extern int qwarks_starfighter_command_path_slots[]; /* StarfighterVars.path for each stage */
extern Moby *gemlik_coll_hit_moby; /* gemlik_coll_hit.moby */
extern char qwarks_starfighter_tractor_offscreen_abort_message[];
extern char starfighter_target_too_far_msg[];
extern char gemlik_camera[];
extern float starfighter_light_offset[] MACRO_ADDR;
extern PointLight gemlik_point_lights[];
extern short dialogue_playback_phase NOT_SDA;
extern int l13_starfighter_won_voice_line_index SDATA(l13_starfighter_won_voice_line_index);
extern int l13_starfighter_boss_start_counter SDATA(l13_starfighter_boss_start_counter);

/* Update of Qwark's starfighter, the boss of the level: STARFIGHTER_* are its states, and Moby.command is the stage
   of the fight. The hero fights it in the jet; it is made easier when the fight has taken long already.
   Its parts, its weak spot and its shield are mobys of their own that it makes and removes. */
void qwarks_starfighter_update(Moby *moby) {
    StarfighterVars *vars = (StarfighterVars *)moby->pvars;
    float offset[4];
    float joint[4];
    float ray_start[4];
    float probe[4];
    int i;

    vars->meter_value = truncate_float_to_s32(vars->info.health * 16.0f) & 0xFFF0;
    if (vars->meter_value >= truncate_float_to_s32(((float)vars->info.max_health - 0.5f) * 16.0f)) {
        vars->meter_value |= 0xF;
    }
    if (0.5f < vars->info.health) {
        int sixteenths =
            ((truncate_float_to_s32(vars->info.health) % (vars->info.max_health / STARFIGHTER_HEALTH_PARTS)) * 16) /
            (vars->info.max_health / STARFIGHTER_HEALTH_PARTS);
        if (sixteenths < 0) {
            sixteenths = 0;
        }
        vars->meter_value += sixteenths & 0xF;
    } else {
        vars->meter_value = 0;
    }

    switch (moby->state) {
        /* Once: makes its parts, goes to the start of its first path and hides. It goes away when the mission is
           done. */
        case STARFIGHTER_STARTS: {
            int j;
            if (moby->mission != MISSION_NONE &&
                *(VIA_BASE(saved_mission_state) + (moby->mission + (g_current_level_index << 4))) == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            moby->scale = moby->pclass->scale * 4.0f;
            for (i = 0; i < STARFIGHTER_PARTS; i++) {
                vars->parts[i] = spawn_moby_joint_attachment(moby, i, qwarks_starfighter_attachment_class_ids[i]);
            }
            vars->body = moby;
            for (j = 0; j < STARFIGHTER_PATHS; j++) {
                LevelPath *path = PATH(vars, j);
                if (fast_vec_dist(&path->points[0], &path->points[path->count - 1]) < 0.5f) {
                    path->count -= 1;
                }
            }
            vars->speed = g_frame_time * 42.0f * 0.1f;
            vars->velocity.x = FastCos(moby->rot.z) * vars->speed;
            vars->velocity.y = FastSin(moby->rot.z) * vars->speed;
            vars->velocity.z = 0;
            qcopy(&moby->pos, PATH(vars, 0)->points);
            vars->last_point = 0;
            vars->point = 1;
            moby->update_dist = 255;
            moby->draw_dist = 255;
            vars->direction = 1;
            vars->fires_mines = 0;
            vars->rocket_side = 0;
            moby->state = STARFIGHTER_WAITS;
            vars->fighters_left = STARFIGHTER_ESCORTS;
            vars->shield = 0;
            vars->engine_sound = -1;
            vars->shield_sound = -1;
            vars->beam_sound = -1;
            vars->info.health = vars->info.max_health;
            vars->light = -1;
            vars->lines_said = 0;
            vars->stage_almost_over = 0;
            vars->lines_used = 0;
            if (vars->health_meter != -1) {
                set_hud_element_flags(vars->health_meter, 0);
                vars->health_meter = -1;
            }
            moby->collision = 0;
            moby->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
            break;
        }
        /* Hidden until the hero rides in the jet. Then its health is lowered if the fight has taken long already,
           and it arrives. */
        case STARFIGHTER_WAITS: {
            Hero *hero = HERO;
            if (hero->state.current == HERO_STATE_RIDE && hero->ship_moby != 0) {
                moby->flags &= ~(MOBY_NO_ANIM | MOBY_HIDDEN);
                moby->collision = moby->pclass->collision;
                moby->draw_dist = 1023; /* the whole level */
                if (hero->ship_moby != 0) {
                    FighterJetVars *jet = (FighterJetVars *)hero->ship_moby->pvars;
                    int elapsed; /* in units of 360 frames: 6 seconds */
                    if (l13_starfighter_boss_start_counter == -1) {
                        l13_starfighter_boss_start_counter = gameplay_event_frame_count;
                        STUB_printf(qwarks_starfighter_boss_start_time_format, gameplay_event_frame_count,
                                    gameplay_event_frame_count / 60, gameplay_event_frame_count / 360);
                    }
                    elapsed = (unsigned int)(gameplay_event_frame_count - l13_starfighter_boss_start_counter) / 360;
                    if (elapsed >= STARFIGHTER_LATE_2) {
                        STUB_printf(qwarks_starfighter_high_elapsed_time_adjustment_message);
                        vars->info.max_health = 102;
                        vars->info.health = 102.0f;
                        jet->lock_ticks = 545;
                    } else if (elapsed >= STARFIGHTER_LATE_1) {
                        STUB_printf(qwarks_starfighter_mid_elapsed_time_adjustment_message);
                        vars->info.max_health = 120;
                        vars->info.health = 120.0f;
                        jet->lock_ticks = 564;
                    }
                }
                moby->state = STARFIGHTER_ARRIVES;
            }
            break;
        }
        /* Along its first path, with its health on the screen. At the end the first stage of the fight begins, on
           the path of the stages. */
        case STARFIGHTER_ARRIVES: {
            {
                Hero *hero = HERO;
                if (hero->ship_moby != 0 && hero->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
                    hero->ship_moby->command = JET_IS_FREE;
                }
            }
            vars->health_meter = show_hud_element(
                HUD_SLOT_HEALTH | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)init_hud_counter, (int)Hud_UpdateCounter,
                DRAW_STARFIGHTER_HEALTH, (int)&vars->meter_value, (vars->info.max_health << 4) | 0xF);
            vars->speed += (g_frame_time * 42.0f - vars->speed) * 0.1f;
            if (advance_moby_along_selected_path(moby, vars, 0, 1) != 0) {
                Hero *hero = HERO;
                FighterJetVars *jet;
                moby->command = STAGE_ROCKETS;
                jet = (FighterJetVars *)hero->ship_moby->pvars;
                jet->target = 0;
                jet->locked_target = 0;
                jet->target_timer = 0;
                jet->lost_timer = 0;
                vars->path = STAGE_PATH;
                vars->timer = scale_ticks(20);
                moby->state = STARFIGHTER_FLIES;
                vars->point = select_point_index_by_distance(&moby->pos, PATH(vars, vars->path), 0.0f);
                vars->point = vars->point + random_int_between(3, 7);
                vars->point = vars->point % PATH(vars, vars->path)->count;
                vars->last_point = vars->point - 1;
                if (vars->last_point < 0) {
                    vars->last_point = PATH(vars, vars->path)->count - 1;
                }
            }
            break;
        }
        /* Follows its path, away from the hero. update_qwarks_starfighter_attack_commands picks the attacks. */
        case STARFIGHTER_FLIES:
        case STARFIGHTER_FLIES_AND_FIRES:
            vars->health_meter = show_hud_element(
                HUD_SLOT_HEALTH | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)init_hud_counter, (int)Hud_UpdateCounter,
                DRAW_STARFIGHTER_HEALTH, (int)&vars->meter_value, (vars->info.max_health << 4) | 0xF);
            {
                Hero *hero = HERO;
                if (hero->ship_moby != 0 && hero->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
                    hero->ship_moby->command = JET_IS_FREE;
                }
            }
            update_qwarks_starfighter_attack_commands(moby, vars);
            /* At a point of a path whose w is above 0 it changes to the path of this stage, a few points after the
               nearest one. */
            if (update_moby_path_following_away_from_hero(moby, vars, vars->path, 1) & 2) {
                if (vars->path != STAGE_PATH) {
                    vars->path = STAGE_PATH;
                    vars->point = select_point_index_by_distance(&moby->pos, PATH(vars, STAGE_PATH), 0.0f);
                    vars->point = vars->point + random_int_between(3, 7);
                    vars->point = vars->point % PATH(vars, STAGE_PATH)->count;
                    vars->last_point = vars->point - 1;
                    if (vars->last_point < 0) {
                        vars->last_point = PATH(vars, STAGE_PATH)->count - 1;
                    }
                }
            }
            if (moby->command != STAGE_SHIELD) {
                process_starfighter_hits(moby, vars);
            } else {
                StepColorFade(moby, &vars->color_fade);
            }
            break;
        /* The beam grows until it has the jet, then the starfighter turns to the jet and pulls it. */
        case STARFIGHTER_PULLS: {
            float hero_distance;
            vars->health_meter = show_hud_element(
                HUD_SLOT_HEALTH | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)init_hud_counter, (int)Hud_UpdateCounter,
                DRAW_STARFIGHTER_HEALTH, (int)&vars->meter_value, (vars->info.max_health << 4) | 0xF);
            update_qwarks_starfighter_attack_commands(moby, vars);
            moby_point_position(moby, BEAM_JOINT, joint);
            hero_distance = fast_vec_dist(&vars->beam_end, &HERO->motion.pos);
            if (vars->beam_sound != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->beam_sound);
                if (voice->owner == moby && voice->state != VOICE_FREE) {
                    goto pulling;
                }
            }
            vars->beam_sound = -1;
            vars->beam_sound = Moby_PlaySound(4, VOICE_LOOPS, moby);
        pulling:
            if (vars->beam_has_jet == 0) { /* the beam grows towards the jet, 40 m a second */
                {
                    Hero *hero = HERO;
                    if (hero->ship_moby != 0 && hero->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
                        hero->ship_moby->command = JET_IS_FREE;
                    }
                }
                vars->speed += (g_frame_time * 30.0f - vars->speed) * 0.1f;
                if (g_frame_time * 40.0f < hero_distance) {
                    FastVecSub(offset, &HERO->motion.pos, &vars->beam_end);
                    vec_scale_to_length(offset, offset, g_frame_time * 40.0f);
                    FastVecAdd(&vars->beam_end, &vars->beam_end, offset);
                } else {
                    qcopy(offset, &HERO->motion.pos);
                    vars->timer = scale_ticks(120);
                    if (!(vars->lines_said & SAID_BEAM_CAUGHT)) {
                        if (queue_starfighter_voice_line(moby, vars, LINE_BEAM_CAUGHT, 4) != 0) {
                            vars->lines_said |= SAID_BEAM_CAUGHT;
                        }
                    }
                    vars->beam_has_jet = 1;
                }
                /* It never does that here: the return value is only 0 or 1. */
                if (advance_moby_along_selected_path(moby, vars, vars->path, 1) & 2) {
                    if (vars->path != STAGE_PATH) {
                        vars->path = STAGE_PATH;
                        vars->point = select_point_index_by_distance(&moby->pos, PATH(vars, STAGE_PATH), 0.0f);
                        vars->point = vars->point + random_int_between(3, 7);
                        vars->point = vars->point % PATH(vars, STAGE_PATH)->count;
                        vars->last_point = vars->point - 1;
                        if (vars->last_point < 0) {
                            vars->last_point = PATH(vars, STAGE_PATH)->count - 1;
                        }
                    }
                }
                FastVecSub(ray_start, &vars->beam_end, joint);
                vec_scale_to_length(ray_start, ray_start, 8.0f);
                FastVecAdd(ray_start, ray_start, joint);
                /* It breaks off when it hits the ground or an asteroid, is out of the picture, or when the jet is more
                   than 100 m away. */
                if (coll_line(ray_start, &vars->beam_end, 0, moby, 0) != 0) {
                    if (gemlik_coll_hit_moby == 0 || gemlik_coll_hit_moby->oclass == MOBY_CLASS_ASTEROID_212) {
                        vars->beam_timer = 0;
                    }
                }
                qcopy(probe, &vars->beam_end);
                probe[3] = 1.0f;
                if (FastBSphereCheck(probe, 100.0f) <= 0 && moby->visible == 0) {
                    STUB_printf(qwarks_starfighter_tractor_offscreen_abort_message);
                    vars->beam_timer = 0;
                }
                if (fast_vec_dist(ray_start, &HERO->motion.pos) > 100.0f) {
                    STUB_printf(starfighter_target_too_far_msg);
                    vars->beam_timer = 0;
                }
            } else {
                Hero *hero = HERO;
                float yaw, pitch, distance;
                yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
                pitch =
                    -fast_atan2(vec_distance_xy(&moby->pos, &hero->motion.pos), hero->motion.pos.f[2] - moby->pos.z);
                update_moby_spring_steering_and_banking(moby, vars, yaw, pitch);
                if (hero->ship_moby != 0 && hero->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
                    hero->ship_moby->command = JET_IS_HELD;
                }
                vars->speed *= 0.8f;
                /* It pulls the jet to 30 m from it, 15 m a second, and lets it turn away only 22 to 32 degrees. */
                fast_vec_dist(&moby->pos, &HERO->motion.pos);
                moby_point_position(moby, BEAM_JOINT, probe);
                FastVecSub(ray_start, &vars->beam_end, probe);
                vec_scale_to_length(ray_start, ray_start, 30.0f);
                FastVecAdd(ray_start, ray_start, probe);
                FastVecSub(offset, ray_start, &vars->beam_end);
                distance = fast_vec_dist(ray_start, &HERO->motion.pos);
                if (distance != 30.0f) {
                    vec_scale_to_length(offset, offset,
                                        (g_frame_time * 15.0f < distance) ? g_frame_time * 15.0f : distance);
                    FastVecAdd(&vars->beam_end, &vars->beam_end, offset);
                }
                {
                    Hero *hero = HERO;
                    if (hero->ship_moby != 0) {
                        Moby *ship_moby = hero->ship_moby;
                        FighterJetVars *jet;
                        float yaw_error, abs_yaw_error, pitch_error, abs_pitch_error;
                        qcopy(&ship_moby->pos, &vars->beam_end);
                        jet = (FighterJetVars *)ship_moby->pvars;
                        yaw_error = FastSubRots(
                            fast_atan2(moby->pos.x - ship_moby->pos.x, moby->pos.y - ship_moby->pos.y), jet->rot.z);
                        abs_yaw_error = absolute_float(yaw_error);
                        pitch_error = FastSubRots(-fast_atan2(vec_distance_xy(&hero->ship_moby->pos, &moby->pos),
                                                              moby->pos.z - hero->ship_moby->pos.z),
                                                  jet->rot.y);
                        abs_pitch_error = absolute_float(pitch_error);
                        if (abs_yaw_error > DEG(22)) {
                            jet->rot.z = FastAddRots(jet->rot.z,
                                                     normalize_angle((abs_yaw_error - DEG(22)) / DEG(10) * yaw_error));
                        }
                        if (abs_pitch_error > DEG(22)) {
                            jet->rot.y = FastAddRots(
                                jet->rot.y, normalize_angle((abs_pitch_error - DEG(22)) / DEG(10) * pitch_error));
                        }
                    }
                }
            }
            if (moby->command != STAGE_SHIELD) {
                process_starfighter_hits(moby, vars);
            } else {
                StepColorFade(moby, &vars->color_fade);
            }
            {
                Hero *hero = HERO;
                if (FastDiffRots(moby->rot.z, fast_atan2(hero->motion.pos.f[0] - moby->pos.x,
                                                         hero->motion.pos.f[1] - moby->pos.y)) < DEG(60)) {
                    AddDrawCallback(draw_starfighter_tractor_beam, moby);
                }
            }
            break;
        }
        /* Flies on, and says one of its four lines. */
        case STARFIGHTER_HAS_WON: {
            struct MusicStreamState *music;
            if (HERO->ship_moby != 0 && HERO->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
                HERO->ship_moby->command = JET_IS_FREE;
            }
            advance_moby_along_selected_path(moby, vars, vars->path, 1);
            music = (struct MusicStreamState *)VIA_BASE(cd_read_state);
            if (music->secondary.handle == 0) {
                int line = music->queued_secondary_track;
                if (line == -1 && (short)vars->lines_said <= 0) {
                    if (queue_starfighter_voice_line(moby, vars, l13_starfighter_won_voice_line_index + LINE_WON, 1) !=
                        0) {
                        l13_starfighter_won_voice_line_index = (l13_starfighter_won_voice_line_index + 1) % 4;
                        vars->lines_said += 1;
                    }
                }
            }
            break;
        }
        /* Spins, gets smaller and slower, and has small explosions. At the end of the path it explodes. */
        case STARFIGHTER_FALLS: {
            float target_yaw, target_pitch;
            if (HERO->ship_moby != 0 && HERO->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
                HERO->ship_moby->command = JET_IS_FREE;
            }
            if (vars->timer == 1) {
                detach_starfighter_part(moby, vars, 8);
                Moby_PlaySound(7, 0, moby);
            }
            fast_dec_timer(&vars->timer);
            if (advance_moby_along_selected_path(moby, vars, vars->path, 0) != 0 ||
                vars->point >= PATH(vars, vars->path)->count - 1) {
                vars->timer = scale_ticks(180);
                moby->state = STARFIGHTER_EXPLODES;
            }
            moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(240));
            {
                LevelPath *path = PATH(vars, vars->path);
                int i = vars->point;
                int n = path->count;
                target_yaw = fast_atan2(path->points[(i + 3 >= n - 1) ? n - 1 : i + 3].x - path->points[i].x,
                                        path->points[(i + 3 < n - 1) ? i + 3 : n - 1].y - path->points[i].y);
            }
            {
                LevelPath *path = PATH(vars, vars->path);
                int i = vars->point;
                int n = path->count;
                float flat_distance =
                    vec_distance_xy(&path->points[i], &path->points[(i + 3 >= n - 1) ? n - 1 : i + 3]);
                LevelPath *path2 = PATH(vars, vars->path);
                int i2 = vars->point;
                int point_count = path2->count;
                target_pitch =
                    -fast_atan2(flat_distance, path2->points[(i2 + 3 >= point_count - 1) ? point_count - 1 : i2 + 3].z -
                                                   path2->points[i2].z);
            }
            MobySpringTurn(moby, target_yaw, &vars->yaw_speed, g_frame_time_sq * DEG(180), g_frame_time_sq * DEG(360),
                           g_frame_time * DEG(360));
            moby->rot.y = SpringTurn(moby->rot.y, target_pitch, &vars->pitch_speed, g_frame_time_sq * DEG(180),
                                     g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
            moby->scale *= 0.99925f;
            vars->speed *= 0.9992f;
            if (random_integer_below(17) == 0) {
                float size_ratio = moby->scale / (moby->pclass->scale * 3.0f);
                vec_scale_to_length(joint, &moby->rot_row0, random_float_between(-5.0f, 5.0f) * size_ratio);
                FastVecAdd(offset, &moby->pos, joint);
                vec_scale_to_length(joint, &moby->rot_row1, random_float_between(-4.0f, 4.0f) * size_ratio);
                FastVecAdd(offset, offset, joint);
                vec_scale_to_length(joint, &moby->rot_row2, random_float_between(-4.0f, 4.0f) * size_ratio);
                FastVecAdd(offset, offset, joint);
                spawn_small_explosion(moby, offset, -1, size_ratio * 1.6f, 13.0f);
            }
            emit_randomized_moby_joint_effects(moby, vars);
            {
                struct MusicStreamState *music = (struct MusicStreamState *)VIA_BASE(cd_read_state);
                if (music->secondary.handle == 0 && music->queued_secondary_track == -1) {
                    if (vars->timer < scale_ticks(420) && vars->lines_used < 0 /* BEATEN_2_IS_LEFT */) {
                        if (queue_starfighter_voice_line(moby, vars, LINE_BEATEN_2, 1) != 0) {
                            vars->lines_used &= ~BEATEN_2_IS_LEFT;
                        }
                    } else if (vars->timer < scale_ticks(180) && (vars->lines_used & BEATEN_3_IS_LEFT) &&
                               queue_starfighter_voice_line(moby, vars, LINE_BEATEN_3, 1) != 0) {
                        vars->lines_used &= ~BEATEN_3_IS_LEFT;
                    }
                }
            }
            break;
        }
        /* Three seconds of effects, with the big explosion half a second before the end. Then the mission is over. */
        case STARFIGHTER_EXPLODES: {
            if (HERO->ship_moby != 0 && HERO->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69) {
                HERO->ship_moby->command = JET_IS_FREE;
            }
            moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(240));
            /* It turns as the camera does. */
            moby->rot.z = ((CameraSystem *)gemlik_camera)->rot.f[2];
            moby->rot.y = ((CameraSystem *)gemlik_camera)->rot.f[1];
            moby->scale *= 0.98f;
            if (vars->timer == scale_ticks(30)) {
                spawn_explosion(moby, &vars->velocity, 0, 0.0f, 0.0f, 30, 8, 32, 5.0f, 3.0f, 0.0f, 1.0f, 7, 0.0f, 1, 5,
                                -1, 0);
            }
            emit_randomized_moby_joint_effects(moby, vars);
            if (fast_dec_timer(&vars->timer) != 0) {
                Moby *jet_moby = &gemlik_mobys[vars->jet];
                jet_moby->state = JET_ENDS_MISSION;
                jet_moby->flags |= MOBY_NO_UPDATE;
                if (vars->light != -1) {
                    release_point_light_slot(vars->light);
                }
                end_path_camera(vars->end_camera);
                DeleteMoby(moby);
                return;
            }
            break;
        }
        /* Takes away all its parts, sounds and lights, clears its variables and starts again. */
        case STARFIGHTER_RESETS: {
            LevelPath *path;
            Moby **parts;
            if (vars->weak_spot != 0) {
                DeleteMoby(vars->weak_spot);
                vars->weak_spot = 0;
            }
            if (vars->shield != 0) {
                DeleteMoby(vars->shield);
                vars->shield = 0;
            }
            parts = vars->parts;
            for (i = 0; i < STARFIGHTER_PARTS; i++) {
                if (parts[i] != 0) {
                    DeleteMoby(parts[i]);
                    parts[i] = 0;
                }
            }
            if (vars->shield_sound != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->shield_sound);
                if (voice->owner == moby && voice->state != VOICE_FREE) {
                    Sound_StopSlot(vars->shield_sound);
                }
                vars->shield_sound = -1;
            }
            if (vars->engine_sound != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->engine_sound);
                if (voice->owner == moby && voice->state != VOICE_FREE) {
                    Sound_StopSlot(vars->engine_sound);
                }
                vars->engine_sound = -1;
            }
            if (vars->beam_sound != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->beam_sound);
                if (voice->owner == moby && voice->state != VOICE_FREE) {
                    Sound_StopSlot(vars->beam_sound);
                }
                vars->beam_sound = -1;
            }
            if (vars->light != -1) {
                release_point_light_slot(vars->light);
            }
            if (vars->health_meter != -1) {
                set_hud_element_flags(vars->health_meter, 0);
                vars->health_meter = -1;
            }
            path = PATH(vars, 0);
            qcopy(&moby->pos, &path->points[0]);
            moby->rot.z = fast_atan2(path->points[1].x - moby->pos.x, path->points[1].y - moby->pos.y);
            vars->direction = 1;
            vars->point = 0;
            vars->last_point = 0;
            vars->unk_A0 = 0;
            vars->pitch_speed = 0;
            vars->yaw_speed = 0;
            vars->speed = 0;
            vars->unk_F4 = 0;
            vars->timer = 0;
            vars->rocket_side = 0;
            vars->shots = 0;
            vars->fires_mines = 0;
            vars->beam_has_jet = 0;
            vars->beam_timer = 0;
            vars->unk_10D = 0;
            vars->fighters_left = 0;
            vars->fighters_firing = 0;
            vars->rocket_timer = 0;
            vars->lines_said = 0;
            vars->line_waits = 0;
            vars->path = 0;
            vars->lines_used = 0;
            vars->taunt_timer = 0;
            vars->line_timer = 0;
            vars->stage_almost_over = 0;
            moby->command = 0;
            qzero(&vars->velocity);
            qzero(&vars->beam_end);
            moby->state = STARFIGHTER_STARTS;
            return;
        }
    }

    KEEP_IN_LEVEL(moby->pos, 22.0f, 1001.0f)

    /* The shield bubble and its sound, only in the stage with the shield. */
    if (moby->command == STAGE_SHIELD) {
        if (vars->shield == 0) {
            vars->shield = spawn_qwarks_starfighter_shield(moby);
        } else if (vars->shield->state >= BUBBLE_FADES) {
            vars->shield->state = BUBBLE_GROWS;
        }
        if (vars->shield_sound != -1) {
            VoicePoolRow *voice = VOICE_ROW(vars->shield_sound);
            if (voice->owner == moby && voice->state != VOICE_FREE) {
                goto humming;
            }
        }
        vars->shield_sound = -1;
        vars->shield_sound = Moby_PlaySound(6, VOICE_LOOPS, moby);
    humming:;
    } else {
        if (vars->shield != 0) {
            Moby *shield;
            if (vars->shield_sound != -1) {
                VoicePoolRow *voice = VOICE_ROW(vars->shield_sound);
                if (voice->owner == moby && voice->state != VOICE_FREE) {
                    Sound_StopSlot(vars->shield_sound);
                }
                vars->shield_sound = -1;
            }
            shield = vars->shield;
            if (shield == 0) {
                vars->shield = 0;
            } else if (shield->oclass != MOBY_CLASS_STARFIGHTER_SHIELD) {
                vars->shield = 0;
            } else if (shield->state == MOBY_FREE) {
                vars->shield = 0;
            } else if (shield->state == MOBY_DELETED) {
                vars->shield = 0;
            } else if (shield->state < BUBBLE_FADES) {
                shield->state = BUBBLE_FADES;
            }
        }
    }

    /* From the arrival on: its parts, the engine sound and the light. */
    if (moby->state >= STARFIGHTER_ARRIVES) {
        update_moby_joint_attachments(moby, vars);
        if (moby->state != STARFIGHTER_EXPLODES || scale_ticks(120) < vars->timer) {
            emit_gated_moby_joint_effects(moby, vars);
        }
        if (vars->engine_sound != -1) {
            VoicePoolRow *voice = VOICE_ROW(vars->engine_sound);
            if (voice->owner == moby && voice->state != VOICE_FREE) {
                goto engine_on;
            }
        }
        vars->engine_sound = -1;
        vars->engine_sound = Moby_PlaySound(0, VOICE_LOOPS, moby);
    engine_on:
        transform_vector_by_basis(offset, starfighter_light_offset, &moby->rot_row0);
        vec_scale_to_length(offset, offset, 7.0f);
        FastVecSub(offset, &moby->pos, offset);
        offset[3] = 50.0f;
        if (vars->light == -1) {
            vars->light = allocate_float_color_point_light_slot(offset, 50.0f, 0.0f, 3.0f, 0.5f, 0.01f);
        } else {
            PointLight *light = &gemlik_point_lights[vars->light];
            qcopy(&light->pos, offset);
        }
    }
    vars->fighters_firing = 0;

    /* The jet is gone: it has won. */
    {
        Moby *jet_moby = &gemlik_mobys[vars->jet];
        if (moby->state != STARFIGHTER_HAS_WON) {
            if (jet_moby == 0 || jet_moby->oclass != MOBY_CLASS_FIGHTER_JET_69 || jet_moby->state == MOBY_FREE ||
                jet_moby->state == MOBY_DELETED || jet_moby->state == JET_WAITS_FOR_RESPAWN) {
                moby->state = STARFIGHTER_HAS_WON;
                if (queue_starfighter_voice_line(moby, vars, l13_starfighter_won_voice_line_index + LINE_WON, 1) != 0) {
                    l13_starfighter_won_voice_line_index = (l13_starfighter_won_voice_line_index + 1) % 4;
                    vars->lines_said = 1;
                } else {
                    vars->lines_said = 0;
                }
            }
        }
    }

    /* A line that was asked for plays when it is loaded. Else it may taunt the hero when the jet was hit. */
    if (vars->line_waits != 0) {
        if (dialogue_playback_phase == STREAM_READY) {
            continue_audio_stream_if_ready();
            vars->taunt_timer = scale_ticks(360);
            vars->line_timer = scale_ticks(60);
            vars->line_waits = 0;
        }
    } else {
        if (moby->state != STARFIGHTER_HAS_WON) {
            Hero *hero = HERO;
            if (hero->state.current == HERO_STATE_RIDE) {
                if (hero->ship_moby != 0 && hero->ship_moby->oclass == MOBY_CLASS_FIGHTER_JET_69 &&
                    (unsigned int)(((FighterJetVars *)hero->ship_moby->pvars)->hit_class - 1) < 9999 &&
                    random_integer_below(2) == 0) {
                    queue_starfighter_voice_line(moby, vars, LINE_TAUNT, 9);
                }
            }
        }
    }
    FastDecTimer(&vars->taunt_timer);
    FastDecTimer(&vars->line_timer);
    /* The hero left the jet: start again. */
    if (moby->state >= STARFIGHTER_ARRIVES && moby->state <= STARFIGHTER_PULLS && (HERO->ship_flags & SHIP_IS_LEFT)) {
        moby->state = STARFIGHTER_RESETS;
    }
}

/* ---- Its parts ---- */

/* Makes a part of the starfighter, or its weak spot, at a joint of `src`. */
Moby *spawn_moby_joint_attachment(Moby *src, int joint, int oclass) {
    Moby *moby = CreateMoby(oclass);
    if (moby != 0) {
        StarfighterPartVars *vars;
        float scale = moby->pclass->scale * src->scale / src->pclass->scale;
        vars = (StarfighterPartVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = PART_STARTS;
        moby->scale = scale;
        vars->joint = joint;
        moby_point_position(src, joint, &moby->pos);
        vars->owner = src;
        moby_build_matrix(moby);
        qcopy(&moby->rot, &src->rot);
        *(Quad *)&moby->rot_row0 = *(Quad *)&src->rot_row0;
        *(Quad *)&moby->rot_row1 = *(Quad *)&src->rot_row1;
        *(Quad *)&moby->rot_row2 = *(Quad *)&src->rot_row2;
        vars->timer = scale_ticks(600);
        moby_build_matrix(moby);
    }
    return moby;
}

/* Update of a part of the starfighter and of its weak spot. While it is on,
   update_moby_joint_attachments moves it; shot off, it flies on until it hits something, or, after
   600 ticks, is out of sight. */
void qwarks_starfighter_part_update(Moby *moby) {
    StarfighterPartVars *vars = (StarfighterPartVars *)moby->pvars;
    Moby *owner = vars->owner;

    if (owner == 0 || owner->oclass != STARFIGHTER_CLASS || owner->state == MOBY_FREE || owner->state == MOBY_DELETED) {
        DeleteMoby(moby);
        return;
    }
    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_UPDATE);
    moby->flags |= vars->owner->flags & (MOBY_HIDDEN | MOBY_NO_UPDATE);
    switch (moby->state) {
        case PART_STARTS:
            moby->state = PART_IS_ON;
            qzero(&vars->unk_20);
            return;
        case PART_IS_ON:
            moby->scale = moby->pclass->scale * vars->owner->scale / vars->owner->pclass->scale;
            moby->light = vars->owner->light;
            return;
        case PART_STATE_2:
            return;
        case PART_FLIES_OFF:
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            FastVecScale(&vars->velocity, &vars->velocity, 0.995f);
            if (coll_sphere(&moby->pos, 2.0f, 0, moby)) {
                CollisionHit *hit = &gemlik_coll_hit;
                Moby *other = (Moby *)hit->moby;
                if (other == 0 || !IS_STARFIGHTER(other->oclass)) {
                    reflect_vector(&vars->velocity, &vars->velocity, &hit->normal);
                    moby->state = PART_EXPLODES;
                }
            }
            moby->rot.x = FastAddRots(moby->rot.x, vars->spin.x);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin.y);
            moby->rot.z = FastAddRots(moby->rot.z, vars->spin.z);
            vars->spin.x *= 0.999f;
            vars->spin.y *= 0.999f;
            vars->spin.z *= 0.999f;
            if (IS_NEAR_LEVEL_EDGE(moby->pos, 10.0f, 1013.0f)) {
                DeleteMoby(moby);
                return;
            }
            if (fast_dec_timer(&vars->timer) == 0) {
                return;
            }
            if (moby->visible != 0) {
                return;
            }
            DeleteMoby(moby);
            return;
        case PART_EXPLODES:
            spawn_explosion(moby, &vars->velocity, 0, 2.0f, 4.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1,
                            -1, 0);
            DeleteMoby(moby);
            return;
    }
}

/* ---- Force fields ---- */

/* A force field. It stands upright in the x and z direction of the moby. */
typedef struct ForcefieldVars {
    s32 tower; /* 0x00 the moby that keeps it up, in umbris_mobys; -1 none */
    f32 strength; /* 0x04 1 solid, 0 gone */
    s16 width; /* 0x08 */
    s16 height; /* 0x0A */
    s16 scroll; /* 0x0C of its texture, 4096 is once around */
    s16 light; /* 0x0E a point light, -1 none */
} ForcefieldVars;

enum ForcefieldState { FORCEFIELD_STARTS = 0, FORCEFIELD_IS_ON = 1, FORCEFIELD_FADES = 2, FORCEFIELD_IS_GONE = 3 };

#define FORCEFIELD_ALPHA 20 /* of 128, when it is solid */
#define FORCEFIELD_SCROLL 192 /* per frame */

#define HERO_RADIUS 0.7f /* what comes this near to a force field touches it (assumed: as wide as the hero) */

extern Moby *gemlik_coll_sphere_moby_hits[]; /* what coll_sphere_mobys found */

/* Hurts what touches the force field: of each moby near it, takes the nearest point of the field, and when the moby is
   at that point too it gets 1 damage. The hit has that point as its place and does not push. */
void hurt_mobys_at_forcefield(Moby *moby, ForcefieldVars *vars) {
    float axes[12];
    float center[4];
    float way[4];
    float local[4];
    float to_local[16];
    float nearest[4];
    Moby **found;
    int count, touching, i, j;
    Moby *other;
    short width, height, size;
    float radius;
    float half_width, reach_x, half_height, reach_z;

    euler_rotation_basis(axes, &moby->rot);
    size = vars->height < vars->width ? vars->width : vars->height;
    radius = (float)size * 0.5f;
    qzero(center);
    center[2] = radius;
    transform_vector_by_basis(center, center, axes);
    FastVecAdd(center, center, &moby->pos);
    count = coll_sphere_mobys(center, radius, COLL_BOTH_SIDES, moby, 0);
    if (count == 0) {
        return;
    }
    found = __builtin_alloca(((unsigned)count << 5) >> 3);
    libc_memcpy(found, gemlik_coll_sphere_moby_hits, count * 4);
    for (i = 0; i < count; i++) {
        /* KEPT: found[i], with the sum the other way round */
        other = *(Moby **)((u32)found + (i << 2));
        if (other == 0 || other->state == MOBY_FREE || other->state == MOBY_DELETED) {
            continue;
        }
        FastVecSub(way, &other->pos, &moby->pos);
        matrix_from_basis_rows(to_local, axes);
        transform_vector(local, way, to_local);
        qcopy(nearest, local);
        width = vars->width;
        half_width = (float)width * 0.5f;
        reach_x = half_width + HERO_RADIUS;
        if (nearest[0] < -reach_x) {
            nearest[0] = (float)-width * 0.5f;
        } else if (reach_x < nearest[0]) {
            nearest[0] = half_width;
        }
        height = vars->height;
        half_height = (float)height * 0.5f;
        reach_z = half_height + 1.5f;
        /* BUG: from here on z goes from -height / 2 to height / 2, but the sphere above stands on the moby, so the
           field goes from 0 to height. The upper half gives a point that is too low. */
        if (nearest[2] < -reach_z) {
            nearest[2] = (float)-height * 0.5f;
        } else if (reach_z < nearest[2]) {
            nearest[2] = half_height;
        }
        nearest[1] = 0.0f;
        transform_vector_by_basis(nearest, nearest, axes);
        FastVecAdd(nearest, nearest, &moby->pos);
        touching = coll_sphere_mobys(nearest, HERO_RADIUS, COLL_BOTH_SIDES, moby, 0);
        for (j = 0; j < touching; j++) {
            if (gemlik_coll_sphere_moby_hits[j] == other) {
                post_hit_message_without_push(1.0f, other, moby, HIT_FROM_MOBY | 1, nearest);
            }
        }
    }
}

extern char forcefield_missing_trigger_format[];

/* Update of a force field: it is there until its tower is shot down, then it fades out. */
void forcefield_update(Moby *moby) {
    ForcefieldVars *vars = (ForcefieldVars *)moby->pvars;
    int scroll, step;

    switch (moby->state) {
        case FORCEFIELD_STARTS:
            moby->state = FORCEFIELD_IS_ON;
            moby->alpha = FORCEFIELD_ALPHA;
            moby->flags |= 0x800 | MOBY_BLENDS_ADD | MOBY_SEE_THROUGH;
            vars->light = -1;
            vars->strength = 1.0f;
            set_moby_color(moby, 128, 128, 128);
            break;
        case FORCEFIELD_IS_ON:
            if (vars->tower != -1) {
                Moby *tower = &gemlik_mobys[vars->tower];
                if (tower == 0 || tower->state == MOBY_FREE || tower->state == MOBY_DELETED ||
                    (*(int *)(level_moby_killed + (((short)tower->save_id >> 5) * 4 + (g_current_level_index << 8))) >>
                     (tower->save_id & 0x1F)) &
                        1) {
                    vars->strength = 1.0f;
                    moby->state = FORCEFIELD_FADES;
                }
            } else {
                vars->strength = 1.0f;
                moby->state = FORCEFIELD_FADES;
                STUB_printf(forcefield_missing_trigger_format, moby->oclass, (short)moby->save_id);
            }
            hurt_mobys_at_forcefield(moby, vars);
            break;
        case FORCEFIELD_FADES: /* in 20 frames */
            vars->strength = vars->strength - frame_scale * 0.05f;
            if (vars->strength < 0.0f) {
                moby->state = FORCEFIELD_IS_GONE;
            } else {
                moby->alpha = truncate_float_to_s32(vars->strength * (float)FORCEFIELD_ALPHA);
            }
            break;
        case FORCEFIELD_IS_GONE:
            if (vars->light != -1) {
                release_point_light_slot(vars->light);
                vars->light = -1;
            }
            DeleteMoby(moby);
            return;
    }
    /* KEPT: scroll in a variable of its own; with vars->scroll all along the code is different. */
    scroll = (unsigned short)vars->scroll;
    step = FORCEFIELD_SCROLL;
    vars->scroll = scroll + FORCEFIELD_SCROLL;
    scroll += FORCEFIELD_SCROLL;
    if ((short)scroll > 4096) {
        vars->scroll = scroll - 4096;
        step = FORCEFIELD_SCROLL - 4096;
    } else if ((short)scroll < 0) {
        vars->scroll = scroll + 4096;
        step = FORCEFIELD_SCROLL + 4096;
    }
    offset_moby_class_point_pairs((unsigned char *)moby->pclass, step, 0);
}

/* Update of the purple ship: hides it, unless it is the one the hero came with. */
void purple_ship_update(Moby *moby) {
    if (level_render_state.ship != moby) {
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_UPDATE;
    }
}

/* ---- Help, switches and gates ---- */

/* The moby that shows the help about the force field towers */
typedef struct TowerHelpVars {
    s32 help_cuboid; /* 0x00 the hero gets the help in here */
    s32 tower; /* 0x04 in umbris_mobys, -1 none */
    s32 air_cuboid; /* 0x08 in here the hero needs no O2 Mask */
} TowerHelpVars;

extern int gemlik_help_popup_state[] NOT_SDA;
extern int gemlik_game_mode MACRO_ADDR;
extern unsigned char special_item_veldin2_red_lock_down[] NOT_SDA;

/* Update of that moby: tells the hero to shoot down the force field towers with the Devastator or the Visibomb, as long
   as the tower stands, or they have neither; when the tower is down and one of the two is there, the help counts as
   read.
   It also makes the hero wear the O2 Mask outside of its second cuboid. */
void tower_help_update(Moby *moby) {
    TowerHelpVars *vars;
    unsigned char *items;

    moby->update_dist = 255;
    vars = (TowerHelpVars *)moby->pvars;
    if (gemlik_help_popup_state[0] == 0 && gemlik_help_popup_state[9] == -1) {
        unsigned int mode = HERO->state.control_mode;
        if ((mode <= HERO_MODE_RUN || mode == HERO_MODE_NO_CONTROL) ? gemlik_game_mode == GAME_MODE_PLAY : 0) {
            if (vars->tower != -1) {
                Moby *tower = &gemlik_mobys[vars->tower];
                if (tower != 0 && tower->oclass == MOBY_CLASS_FORCEFIELD_TOWER) {
                    if (tower->state == MOBY_FREE) {
                        goto tower_is_down;
                    }
                    if (tower->state != MOBY_DELETED) {
                        goto show_help;
                    }
                }
            }
        tower_is_down:
            items = VIA_BASE(item_available);
            if (items[ITEM_DEVASTATOR] != 0 || items[ITEM_VISIBOMB] != 0) {
                MoveUsage *records = (MoveUsage *)VIA_BASE(help_records);
                COUNT_USE(records[HELP_RECORD_FORCE_FIELD_TOWERS])
            } else {
            show_help:
                if (is_point_in_cuboid(&HERO->motion.pos, vars->help_cuboid) != 0) {
                    if (((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_FORCE_FIELD_TOWERS].level_mask >= 0) {
                        help_request(HELP_FORCE_FIELD_TOWERS, HELP_RECORD_FORCE_FIELD_TOWERS);
                    }
                }
            }
        }
    }
    /* The field is named after what sets it in level 6. Here too it makes Ratchet put on the O2 Mask. */
    if (is_point_in_cuboid(&HERO->motion.pos, vars->air_cuboid) != 0) {
        HERO->vent_updraft = 0;
    } else {
        HERO->vent_updraft = 1;
    }
}

/* A moby that watches another one and sets the state and the command of a third one and of itself. -1 leaves a value
   as it is. */
typedef struct StateRelayVars {
    s32 watched; /* 0x00 in umbris_mobys */
    s8 states_a[6]; /* 0x04 the watched moby has one of these: case a */
    s8 states_b[6]; /* 0x0A or one of these: case b */
    s32 target; /* 0x10 in umbris_mobys, -1 none */
    s8 target_state_a; /* 0x14 */
    s8 target_state_b; /* 0x15 */
    s8 target_command_a; /* 0x16 */
    s8 target_command_b; /* 0x17 */
    s8 own_state_a; /* 0x18 */
    s8 own_state_b; /* 0x19 */
    s8 own_command_a; /* 0x1A */
    s8 own_command_b; /* 0x1B */
    s8 phase; /* 0x1C RELAY_* */
    s8 starts_in_a; /* 0x1D */
} StateRelayVars;

enum StateRelayPhase { RELAY_STARTS = 0, RELAY_WAITS_FOR_B = 1, RELAY_WAITS_FOR_A = 2 };

extern char state_relay_missing_link_fmt[];

/* Update of a state relay: waits in turn until the watched moby has one of the states for a, then one of those for b,
   and each time passes that on. */
void moby_state_relay_update(Moby *moby) {
    StateRelayVars *vars = (StateRelayVars *)moby->pvars;
    Moby *watched = 0;
    int found;
    int i;

    if (vars->watched != -1) {
        watched = &gemlik_mobys[vars->watched];
    }
    switch (vars->phase) {
        case RELAY_STARTS:
            if (watched == 0) {
                STUB_printf(state_relay_missing_link_fmt, (short)moby->save_id, moby->oclass);
                DeleteMoby(moby);
            } else if (vars->starts_in_a != 0) {
                vars->phase = RELAY_WAITS_FOR_B;
            } else {
                vars->phase = RELAY_WAITS_FOR_A;
            }
            break;
        case RELAY_WAITS_FOR_B:
            found = 0;
            for (i = 0; i < 6; i++) {
                if (watched->state == vars->states_b[i]) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                if (vars->target != -1) {
                    Moby *target = &gemlik_mobys[vars->target];
                    if (vars->target_state_b != -1) {
                        target->state = vars->target_state_b;
                    }
                    if (vars->target_command_b != -1) {
                        target->command = vars->target_command_b;
                    }
                }
                if (vars->own_state_b != -1) {
                    moby->state = vars->own_state_b;
                }
                if (vars->own_command_b != -1) {
                    moby->command = vars->own_command_b;
                }
                vars->phase = RELAY_WAITS_FOR_A;
            }
            break;
        case RELAY_WAITS_FOR_A:
            found = 0;
            for (i = 0; i < 6; i++) {
                if (watched->state == vars->states_a[i]) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                if (vars->target != -1) {
                    Moby *target = &gemlik_mobys[vars->target];
                    if (vars->target_state_a != -1) {
                        target->state = vars->target_state_a;
                    }
                    if (vars->target_command_a != -1) {
                        target->command = vars->target_command_a;
                    }
                }
                if (vars->own_state_a != -1) {
                    moby->state = vars->own_state_a;
                }
                if (vars->own_command_a != -1) {
                    moby->command = vars->own_command_a;
                }
                vars->phase = RELAY_WAITS_FOR_B;
            }
            break;
    }
}

/* A force field that another moby turns on and off. Two of Gemlik are on until the four switches are hit, and two
   while the hero flies the jet. */
typedef struct LinkedGateVars {
    s32 watched; /* 0x00 in umbris_mobys */
    s8 on_states[6]; /* 0x04 the watched moby has one of these: it comes on */
    s8 off_states[6]; /* 0x0A */
    f32 strength; /* 0x10 1 solid, 0 gone */
    s32 scroll; /* 0x14 of its texture, 4096 is once around */
    s32 starts_off; /* 0x18 */
} LinkedGateVars;

enum LinkedGateState { GATE_STARTS = 0, GATE_IS_ON = 1, GATE_FADES_OUT = 2, GATE_IS_OFF = 3, GATE_FADES_IN = 4 };

extern char gate_missing_controller_format[];

/* Update of that force field: it fades in and out in 20 frames, and can be passed from the moment it starts to go. */
void controller_linked_gate_update(Moby *moby) {
    LinkedGateVars *vars = (LinkedGateVars *)moby->pvars;
    Moby *watched = 0;
    int comes_on;
    int goes_off;
    int step;

    if (vars->watched != -1) {
        watched = &gemlik_mobys[vars->watched];
    }
    comes_on = 0;
    goes_off = 0;
    if (moby->state != GATE_STARTS) {
        int i;
        for (i = 0; i < 6; i++) {
            if (watched->state == vars->on_states[i]) {
                comes_on = 1;
                break;
            }
        }
        for (i = 0; i < 6; i++) {
            if (watched->state == vars->off_states[i]) {
                goes_off = 1;
                break;
            }
        }
    }
    switch (moby->state) {
        case GATE_STARTS:
            if (watched == 0) {
                STUB_printf(gate_missing_controller_format, (short)moby->save_id, moby->oclass);
                DeleteMoby(moby);
                return;
            }
            set_moby_color(moby, 128, 128, 128);
            moby->flags |= 0x800 | MOBY_BLENDS_ADD | MOBY_SEE_THROUGH;
            if (vars->starts_off == 0) {
                vars->strength = 1.0f;
                moby->state = GATE_IS_ON;
                moby->collision = moby->pclass->collision;
                moby->alpha = FORCEFIELD_ALPHA;
            } else {
                vars->strength = 0.0f;
                moby->state = GATE_IS_OFF;
                moby->collision = 0;
                moby->alpha = 0;
            }
            break;
        case GATE_IS_ON:
            if (goes_off) {
                moby->collision = 0;
                moby->state = GATE_FADES_OUT;
            }
            break;
        case GATE_FADES_OUT:
            if (comes_on) {
                moby->state = GATE_FADES_IN;
                moby->collision = moby->pclass->collision;
            }
            vars->strength -= frame_scale * 0.05f;
            if (vars->strength < 0.0f) {
                vars->strength = 0.0f;
                moby->state = GATE_IS_OFF;
                moby->collision = 0;
                moby->visible = 0;
                moby->flags |= MOBY_HIDDEN;
            }
            break;
        case GATE_IS_OFF:
            if (comes_on) {
                moby->state = GATE_FADES_IN;
                moby->collision = moby->pclass->collision;
                moby->visible = 1;
                moby->flags &= ~MOBY_HIDDEN;
            }
            break;
        case GATE_FADES_IN:
            if (goes_off) {
                moby->collision = 0;
                moby->state = GATE_FADES_OUT;
            }
            vars->strength += frame_scale * 0.05f;
            if (1.0f < vars->strength) {
                vars->strength = 1.0f;
                moby->state = GATE_IS_ON;
                moby->collision = moby->pclass->collision;
            }
            break;
    }
    moby->alpha = truncate_float_to_s32(vars->strength * (float)FORCEFIELD_ALPHA);
    step = FORCEFIELD_SCROLL;
    vars->scroll += step;
    if (vars->scroll > 4096) {
        vars->scroll -= 4096;
        step -= 4096;
    } else if (vars->scroll < 0) {
        vars->scroll += 4096;
        step += 4096;
    }
    offset_moby_class_point_pairs((unsigned char *)moby->pclass, step, 0);
}

/* ---- The rocket of the Blarg fighter that hovers ---- */

/* A rocket that hangs at a joint of the fighter until it is launched */
typedef struct AttachedRocketVars {
    Vec4A velocity; /* 0x00 per frame */
    Vec4A start; /* 0x10 where it was launched */
    Moby *owner; /* 0x20 */
    s16 hits_level; /* 0x24 1; with 0 it would only hit mobys (COLL_NO_LEVEL) */
    s16 joint; /* 0x26 of the owner */
    f32 range; /* 0x28 over the ground */
    Moby *target; /* 0x2C it explodes when it is farther from its start than this one */
} AttachedRocketVars;

enum AttachedRocketState { ATTACHED_ROCKET_FLIES = 0, ATTACHED_ROCKET_HANGS = 1 };

#define SPARK_COLOR 0x7F2F4F6F /* alpha, blue, green, red */

/* Hangs a new rocket at a joint of a Blarg fighter.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/vendor/003058a8.c, FUN_L13_003058a8. */
Moby *create_attached_rocket(Moby *owner, short joint) {
    Moby *moby = CreateMoby(MOBY_CLASS_ROCKET_1233);
    if (moby != 0) {
        AttachedRocketVars *vars = (AttachedRocketVars *)moby->pvars;
        void *pos;
        moby->visible = 1;
        moby->update_dist = 255;
        moby->draw_dist = 127;
        moby->state = ATTACHED_ROCKET_HANGS;
        vars->owner = owner;
        vars->joint = joint;
        vars->hits_level = 1;
        pos = &moby->pos;
        moby_point_position(owner, joint, pos);
        qcopy(&moby->rot, &owner->rot);
        *(Quad *)&moby->rot_row0 = *(Quad *)&owner->rot_row0;
        *(Quad *)&moby->rot_row1 = *(Quad *)&owner->rot_row1;
        *(Quad *)&moby->rot_row2 = *(Quad *)&owner->rot_row2;
        qcopy(&vars->start, pos);
        moby->collision = 0;
        moby_build_matrix(moby);
    }
    return moby;
}

/* Launches the rocket from where it hangs. */
void launch_attached_rocket(Moby *moby, void *velocity, Moby *target, float range) {
    AttachedRocketVars *vars = (AttachedRocketVars *)moby->pvars;
    Moby *owner = vars->owner;
    void *pos;

    vars->range = range;
    qcopy(&moby->rot, &owner->rot);
    pos = &moby->pos;
    *(Quad *)&moby->rot_row0 = *(Quad *)&owner->rot_row0;
    *(Quad *)&moby->rot_row1 = *(Quad *)&owner->rot_row1;
    *(Quad *)&moby->rot_row2 = *(Quad *)&owner->rot_row2;
    moby_point_position(vars->owner, vars->joint, pos);
    qcopy(&vars->start, pos);
    qcopy(&vars->velocity, velocity);
    vars->target = target;
    moby->state = ATTACHED_ROCKET_FLIES;
    moby->flags &= ~MOBY_HIDDEN;
    moby->collision = moby->pclass->collision;
    moby_build_matrix(moby);
}

extern void spawn_attached_rocket_explosion(Moby *);
extern void spawn_attached_rocket_non_damaging_explosion(Moby *);
extern float gemlik_zero_vec[] MACRO_ADDR;

/* Update of the attached rocket: goes with its fighter, or flies straight with a trail of smoke. It
   explodes at the end of its range, as far away as its target, or at what it hits. A drone of the Drone Device stops it
   without damage. */
void attached_rocket_update(Moby *moby) {
    AttachedRocketVars *vars = (AttachedRocketVars *)moby->pvars;
    struct {
        Vec4A old_pos;
        Vec4A push;
        Vec4A way;
        HitInfo hit;
        Vec4A spread;
    } work;
    int i;
    int coll_flags;
    float length;
    float flown;
    float target_distance;

    qcopy(&work.old_pos, &moby->pos);
    if (moby->state == ATTACHED_ROCKET_HANGS) {
        Moby *owner = vars->owner;
        if (owner == 0 || owner->oclass != MOBY_CLASS_BLARG_SPACE_FIGHTER_101 || owner->state == MOBY_FREE ||
            owner->state == MOBY_DELETED) {
            goto remove;
        }
        qcopy(&moby->rot, &owner->rot);
        *(Quad *)&moby->rot_row0 = *(Quad *)&owner->rot_row0;
        *(Quad *)&moby->rot_row1 = *(Quad *)&owner->rot_row1;
        *(Quad *)&moby->rot_row2 = *(Quad *)&owner->rot_row2;
        moby_point_position(vars->owner, vars->joint, &moby->pos);
        qcopy(&vars->start, &moby->pos);
        {
            Moby *owner = vars->owner;
            if (owner != 0 && owner->state != MOBY_FREE && owner->state != MOBY_DELETED &&
                (owner->flags & MOBY_HIDDEN)) {
                moby->flags |= MOBY_HIDDEN;
            } else {
                moby->flags &= ~MOBY_HIDDEN;
            }
        }
        goto still_there;
    }

    {
        HitMessage *hit = MobyGetHitMessage(moby, HIT_FROM_HERO_OR_MOBY, 0);
        if (hit != 0 && hit->source != 0 && ((Moby *)hit->source)->oclass == MOBY_CLASS_DRONE) {
            goto stopped_by_drone;
        }
    }
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    for (i = 0; i < 4; i++) { /* the smoke, spread over the way of this frame */
        unsigned char *smoke;
        FastVecScale(&work.way, &vars->velocity, -IntToFloat(i) * 0.25f);
        FastVecAdd(&work.push, &moby->pos, &work.way);
        length = random_float_between(25000.0f, 35000.0f);
        smoke = spawn_cloud_particle(&work.push, gemlik_zero_vec, scale_ticks(15), 96, 0x4040FF, 3, length, 500.0f,
                                     1.0f, -0.0004f, 0.0f);
        if (smoke != 0) {
            smoke[9] = truncate_float_to_s32(4.0f) - 128;
        }
    }
    qcopy(&work.push, &vars->velocity);
    work.push.z = 0.0f;
    vec_set_length_xy(&work.push, &work.push, 1.0f);
    work.push.z = 1.0f;
    make_hit_descriptor(&work.hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, &work.push);
    coll_flags = vars->hits_level == 0;
    flown = vec_distance_xy(&moby->pos, &vars->start);
    target_distance = vec_distance_xy(&vars->target->pos, &vars->start);
    if (vars->range < flown || target_distance < flown) {
        if (moby->visible != 0) {
            int i;
            for (i = 0; i < 3; i++) {
                *(Quad *)&work.spread = 0;
                work.spread.x = random_float_between(-1.0f, 1.0f);
                work.spread.y = random_float_between(-1.0f, 1.0f);
                work.spread.z = random_float_between(-1.0f, 1.0f);
                *(Quad *)&work.way = *(Quad *)&work.spread;
                length = FastVecLength(&work.spread);
                vec_scale_to_length(&work.way, &work.way, length * 0.1f);
                FastVecAdd(&work.way, &work.spread, &work.way);
                vec_scale_to_length(&work.way, &work.way,
                                    random_float_between(g_frame_time + g_frame_time, g_frame_time * 4.0f));
                spawn_puff_particle(&moby->pos, &work.way);
            }
        }
        spawn_attached_rocket_explosion(moby);
        goto remove;
    }
    if (coll_line(&work.old_pos, &moby->pos, coll_flags, moby, &work.hit) == 0) {
        goto still_there;
    }
    {
        Moby *other = (Moby *)gemlik_coll_hit.moby;
        if (other != 0 && other == vars->owner) {
            goto still_there;
        }
    }
    qcopy(&moby->pos, &gemlik_coll_hit.point);
    if (moby->visible != 0) {
        int i;
        for (i = 0; i < 5; i++) {
            *(Quad *)&work.way = 0;
            work.way.x = random_float_between(-1.0f, 1.0f);
            work.way.y = random_float_between(-1.0f, 1.0f);
            work.way.z = random_float_between(-1.0f, 1.0f);
            *(Quad *)&work.spread = *(Quad *)&work.way;
            reflect_vector(&work.way, &vars->velocity, &gemlik_coll_hit.normal);
            length = FastVecLength(&work.way);
            vec_scale_to_length(&work.spread, &work.spread, length * 0.5f);
            FastVecAdd(&work.spread, &work.way, &work.spread);
            vec_scale_to_length(&work.spread, &work.spread,
                                random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
            spawn_fading_particle(&moby->pos, &work.spread, SPARK_COLOR,
                                  random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
        }
    }
    {
        Moby *other = (Moby *)gemlik_coll_hit.moby;
        if (other != 0 && other->oclass == MOBY_CLASS_DRONE) {
        stopped_by_drone:
            spawn_attached_rocket_non_damaging_explosion(moby);
        } else {
            spawn_attached_rocket_explosion(moby);
        }
    }
remove:
    DeleteMoby(moby);
    return;
still_there:
    if (IS_NEAR_LEVEL_EDGE(moby->pos, 2.0f, 1021.0f)) {
        DeleteMoby(moby);
    }
}

/* The explosion of the attached rocket: 1 damage. */
void spawn_attached_rocket_explosion(Moby *moby) {
    char velocity[16];
    clear_vector(velocity);
    spawn_explosion(moby, velocity, &moby->pos, 2.0f, 1.0f, 12, 4, 18, 4.0f, 3.0f, 1.0f, 2.0f, 0, 20.0f, 1, 1, -1, 0);
}

/* As spawn_attached_rocket_explosion, small and without damage. */
void spawn_attached_rocket_non_damaging_explosion(Moby *moby) {
    char velocity[16];
    clear_vector(velocity);
    spawn_explosion(moby, velocity, &moby->pos, 0.0f, 0.0f, 5, 1, 5, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0.0f, 0, 1, -1, 0);
}

/* ---- The shot of the turrets ---- */

/* The shot */
typedef struct GemlikShotVars {
    Vec4A velocity; /* 0x00 per frame; w is SHOT_AT_DRONE when a drone has stopped it */
    Vec4A start; /* 0x10 */
    Moby *owner; /* 0x20 it does not hit this one */
    s32 hits_level; /* 0x24 1; with 0 it would only hit mobys (COLL_NO_LEVEL) */
    f32 range; /* 0x28 over the ground */
    s32 timer; /* 0x2C it is gone when it is over */
} GemlikShotVars;

#define SHOT_AT_DRONE 31337.6015625f /* a number nothing else has */

extern HitMessage gemlik_moby_hits[]; /* the hits of this frame, by Moby.hit_slot */

/* Fires a shot from `pos` that flies `range` metres. */
Moby *spawn_gemlik_projectile(float range, float *pos, float *velocity, Moby *owner) {
    Moby *moby;
    GemlikShotVars *vars;
    float flat;

    moby = CreateMoby(MOBY_CLASS_GEMLIK_SHOT);
    if (moby != 0) {
        moby->rot.x = 0.0f;
        moby->update_dist = 255;
        moby->draw_dist = 127;
        moby->visible = 1;
        vars = (GemlikShotVars *)moby->pvars;
        flat = vector_length_xy(velocity);
        moby->rot.y = -fast_atan2(flat, velocity[2]);
        moby->rot.z = fast_atan2(velocity[0], velocity[1]);
        qcopy(&moby->pos, pos);
        qcopy(&vars->start, pos);
        qcopy(&vars->velocity, velocity);
        MobyBlendAnimation(moby, 1, 0, scale_ticks(5));
        moby->flags = MOBY_BLENDS_ADD | MOBY_SEE_THROUGH;
        vars->hits_level = 1;
        vars->owner = owner;
        vars->range = range;
        moby->alpha = 16;
        vars->timer = truncate_float_to_s32(range / FastVecLength(&vars->velocity) + 1.0f);
        moby_build_matrix(moby);
    }
    return moby;
}

/* Update of the shot: flies straight, 1 damage. Within 2 m of a hero who has drones it stops, is gone
   after 5 frames, and one of the drones takes the hit. */
void gemlik_projectile_update(Moby *moby) {
    GemlikShotVars *vars = (GemlikShotVars *)moby->pvars;
    struct {
        Vec4A old_pos;
        HitInfo hit;
        Vec4A push;
        Vec4A way;
        Vec4A spread;
    } work;
    int i;
    int hit_flags;
    int coll_flags;
    Hero *hero;
    Moby *drone;
    HitMessage *message;

    qcopy(&work.old_pos, &moby->pos);
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    qcopy(&work.push, &vars->velocity);
    work.push.z = 0.0f;
    vec_set_length_xy(&work.push, &work.push, 1.0f);
    work.push.z = 1.0f;
    hit_flags = HIT_FROM_MOBY | 1;
    hero = &g_hero;
    if (hero->drone_count != 0 && vars->velocity.w != SHOT_AT_DRONE &&
        fast_vec_dist(&moby->pos, &hero->motion.pos) < 2.0f) {
        vec_scale_to_length(&vars->velocity, &vars->velocity, 0.5f);
        FastVecSub(&moby->pos, &moby->pos, &vars->velocity);
        qzero(&vars->velocity);
        vars->timer = 5;
        vars->velocity.w = SHOT_AT_DRONE;
        for (i = 0; i < 6; i++) {
            Hero *hero = &g_hero;
            drone = hero->drones[i];
            if (drone != 0) {
                int flags = hit_flags | 1;
                make_hit_descriptor(&work.hit, moby, flags, 1.0f, &work.push);
                work.hit.kind = HIT_KIND_SHOT;
                work.hit.source_class = moby->oclass;
                work.hit.strength = 1;
                /* A drone that has a hit already gets this one added to it. */
                if (drone->hit_slot == MOBY_NO_HIT || (message = &gemlik_moby_hits[drone->hit_slot])->target != drone) {
                    record_moby_hit(drone, &work.hit);
                } else {
                    message->damage += 1.0f;
                    gemlik_moby_hits[drone->hit_slot].kind = HIT_KIND_SHOT;
                    gemlik_moby_hits[drone->hit_slot].strength = 1;
                    gemlik_moby_hits[drone->hit_slot].source_class = moby->oclass;
                    gemlik_moby_hits[drone->hit_slot].flags = flags;
                }
                break;
            }
        }
    }

    make_hit_descriptor(&work.hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, &work.push);
    work.hit.source_class = moby->oclass;
    work.hit.kind = HIT_KIND_SHOT;
    work.hit.strength = 1;
    coll_flags = vars->hits_level == 0;
    if (vars->range < vec_distance_xy(&moby->pos, &vars->start) || fast_dec_timer(&vars->timer) != 0) {
        if (moby->visible != 0) {
            int i;
            for (i = 0; i < 3; i++) {
                *(Quad *)&work.spread = 0;
                work.spread.x = random_float_between(-1.0f, 1.0f);
                work.spread.y = random_float_between(-1.0f, 1.0f);
                work.spread.z = random_float_between(-1.0f, 1.0f);
                *(Quad *)&work.way = *(Quad *)&work.spread;
                vec_scale_to_length(&work.way, &work.way, FastVecLength(&work.spread) * 0.1f);
                FastVecAdd(&work.way, &work.spread, &work.way);
                vec_scale_to_length(&work.way, &work.way,
                                    random_float_between(g_frame_time + g_frame_time, g_frame_time * 4.0f));
                spawn_puff_particle(&moby->pos, &work.way);
            }
        }
        goto remove;
    }
    if (coll_line(&work.old_pos, &moby->pos, coll_flags, vars->owner, &work.hit) == 0) {
        goto still_there;
    }
    qcopy(&moby->pos, &gemlik_coll_hit.point);
    if (moby->visible != 0) {
        int i;
        for (i = 0; i < 5; i++) {
            *(Quad *)&work.spread = 0;
            work.spread.x = random_float_between(-1.0f, 1.0f);
            work.spread.y = random_float_between(-1.0f, 1.0f);
            work.spread.z = random_float_between(-1.0f, 1.0f);
            *(Quad *)&work.way = *(Quad *)&work.spread;
            reflect_vector(&work.spread, &vars->velocity, &gemlik_coll_hit.normal);
            vec_scale_to_length(&work.way, &work.way, FastVecLength(&work.spread) * 0.5f);
            FastVecAdd(&work.way, &work.spread, &work.way);
            vec_scale_to_length(&work.way, &work.way, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
            spawn_fading_particle(&moby->pos, &work.way, SPARK_COLOR,
                                  random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
        }
    }
    {
        Moby *other = (Moby *)gemlik_coll_hit.moby;
        if (other != 0 && other->oclass == 0) { /* the hero */
            Moby_PlaySound(0, 0, moby);
        }
    }
remove:
    DeleteMoby(moby);
    return;
still_there:
    if (IS_NEAR_LEVEL_EDGE(moby->pos, 2.0f, 1021.0f)) {
        DeleteMoby(moby);
    }
}

/* ---- The poison vessel ---- */

/* The poison vessel */
typedef struct PoisonVesselVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    s32 timer; /* 0x70 of the blast, in frames */
} PoisonVesselVars;

enum PoisonVesselState { POISON_VESSEL_INTACT = 0, POISON_VESSEL_BLASTS = 1 };

/* Particle colours: alpha, blue, green, red */
typedef struct SixColors {
    char bytes[24];
} __attribute__((packed)) SixColors;

extern char gemlik_camera_pos[];
extern char l13_poison_vessel_particle_start_color_palette[];
extern char l13_poison_vessel_particle_end_color_palette[];

/* What is seen when a poison vessel bursts: 10 small pieces and 4 larger ones with a trail fly to all sides,
   one more flies towards the camera, then fire that rises, and glows: 3, or 5 when it is more than 9 m from the camera.
   Near the camera the fire rises more slowly. */
void spawn_poison_vessel_destruction_effects(Moby *moby, PoisonVesselVars *vars) {
    float to_camera[4];
    float velocity[4];
    float up[4];
    float part[4];
    float pos[4];
    float way[4];
    float random_way[4];
    int from_colors[6];
    int to_colors[6];
    float distance;
    float factor;
    float rise;
    float speed;
    float amount;
    int i, j, k;
    int fires;
    int low1, low2, low3, low4, low5;
    int high;
    int duration;
    int duration2;
    int *from_color;
    int *to_color;
    float size;
    float scale = 1.5f;
    float slower;

    *(Quad *)up = 0;
    up[2] = g_frame_time + g_frame_time;
    *(Quad *)velocity = *(Quad *)up; /* 2 m a second up */
    *(Quad *)up = 0;
    up[2] = 1.0f;
    qcopy(pos, &moby->pos);
    pos[2] = pos[2] + 1.0f;
    FastVecScale(velocity, velocity, scale);
    FastVecSub(to_camera, gemlik_camera_pos, pos);
    distance = FastVecLength(to_camera);

    for (i = 0; i < 10; i++) {
        *(Quad *)random_way = 0;
        random_way[0] = random_float_between(-1.0f, 1.0f);
        random_way[1] = random_float_between(-1.0f, 1.0f);
        *(Vec4A *)way = *(Vec4A *)random_way;
        amount = FastVecDot(way, up);
        vec_scale_to_length(part, up, amount);
        FastVecSub(way, way, part);
        speed = random_float_between(0.0f, 1.0f);
        vec_scale_to_length(part, up, speed);
        FastVecAdd(way, way, part);
        speed = scale * random_float_between(3.5f, 6.5f);
        vec_scale_to_length(way, way, speed * g_frame_time);
        FastVecAdd(way, way, velocity);
        low1 = scale_ticks(60);
        high = scale_ticks(120);
        spawn_poison_vessel_fragment(pos, way, random_int_between(low1, high), 0);
    }

    factor = distance + distance;
    for (j = 0; j < 4; j++) {
        *(Quad *)random_way = 0;
        random_way[0] = random_float_between(-1.0f, 1.0f);
        random_way[1] = random_float_between(-1.0f, 1.0f);
        *(Vec4A *)way = *(Vec4A *)random_way;
        amount = FastVecDot(way, up);
        vec_scale_to_length(part, up, amount);
        FastVecSub(way, way, part);
        speed = random_float_between(0.0f, 1.0f);
        vec_scale_to_length(part, up, speed);
        FastVecAdd(way, way, part);
        speed = scale * random_float_between(6.5f, 10.0f);
        vec_scale_to_length(way, way, speed * g_frame_time);
        FastVecAdd(way, way, velocity);
        low2 = scale_ticks(60);
        high = scale_ticks(90);
        spawn_poison_vessel_fragment(pos, way, random_int_between(low2, high), 1);
    }

    *(Quad *)random_way = 0;
    random_way[0] = random_float_between(-1.0f, 1.0f);
    random_way[1] = random_float_between(-1.0f, 1.0f);
    random_way[2] = random_float_between(-1.0f, 1.0f);
    to_camera[2] = to_camera[2] + distance * 0.5f;
    *(Vec4A *)way = *(Vec4A *)random_way;
    vec_scale_to_length(way, way, (distance / 5.0f) * g_frame_time);
    vec_scale_to_length(to_camera, to_camera, factor * g_frame_time);
    FastVecAdd(way, way, to_camera);
    clamp_vec_length(way, way, 10.0f * g_frame_time);
    low3 = scale_ticks(60);
    high = scale_ticks(90);
    spawn_poison_vessel_fragment(pos, way, random_int_between(low3, high), 1);

    if (distance < 6.0f) {
        fires = truncate_float_to_s32(distance) + 1;
    } else {
        fires = 4;
    }
    factor = 0.0f;
    if (distance < 7.0f) {
        factor = 7.0f - distance;
    }

    for (k = 0; k < fires; k++) {
        speed = random_float_between(8.0f, 10.0f);
        size = scale * 400000.0f;
        rise = scale * speed;
        slower = factor * g_frame_time;
        *(SixColors *)from_colors = *(SixColors *)l13_poison_vessel_particle_start_color_palette;
        rise = rise * g_frame_time;
        *(SixColors *)to_colors = *(SixColors *)l13_poison_vessel_particle_end_color_palette;
        rise = rise - slower;
        from_color = &from_colors[random_integer_below(6)];
        to_color = &to_colors[random_integer_below(6)];
        low4 = scale_ticks(15);
        high = scale_ticks(20);
        duration = random_int_between(low4, high);
        low5 = scale_ticks(25);
        high = scale_ticks(30);
        duration2 = random_int_between(low5, high);
        spawn_fire_particle(pos, velocity, *from_color, *to_color, size, duration, duration2, 0, 0, rise);
    }

    if (9.0f < distance) {
        float radius = 4.0f;
        spawn_blast_glow(moby, pos, velocity, scale * radius, scale_ticks(15), 127, 127, 127, 32);
        spawn_blast_glow(moby, pos, velocity, scale * radius, scale_ticks(24), 32, 127, 0, 32);
    }
    {
        float radius = 4.0f;
        spawn_blast_glow(moby, pos, velocity, scale * radius, scale_ticks(20), 63, 127, 0, 48);
    }
    {
        float radius = 3.5f;
        spawn_blast_glow(moby, pos, velocity, scale * radius, scale_ticks(27), 16, 96, 0, 64);
    }
    {
        float radius = 3.0f;
        spawn_blast_glow(moby, pos, velocity, scale * radius, scale_ticks(29), 0, 32, 0, 32);
    }
}

extern char poison_vessel_hit_fmt[];
extern int poison_vessel_blast_ticks SDATA(poison_vessel_blast_ticks);
extern float poison_vessel_blast_radius_start SDATA(poison_vessel_blast_radius_start);
extern float poison_vessel_blast_radius_end SDATA(poison_vessel_blast_radius_end);
extern float poison_vessel_blast_damage SDATA(poison_vessel_blast_damage);

/* Update of the poison vessel: one hit breaks it. Its blast grows for 20 ticks from 0.5 to 4.5 m and
   does 4 damage to all mobys, also to other vessels (data). */
void poison_vessel_1261_update(Moby *moby) {
    PoisonVesselVars *vars = (PoisonVesselVars *)moby->pvars;
    float pos[4];
    int result[4];

    switch (moby->state) {
        case POISON_VESSEL_INTACT: {
            MobyTargetInfo *info;
            HitMessage *hit;
            int response;

            vars->info.wrench_sound = 0;
            moby->rot.x = moby->rot.x * 0.7f;
            moby->rot.y = moby->rot.y * 0.7f;
            info = &vars->info;
            hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES | HIT_HURTS_HERO, 0);
            if (hit != 0) {
                int oclass = moby->oclass;
                int id = (s16)moby->save_id;
                STUB_printf(poison_vessel_hit_fmt, oclass, id, float_to_double(hit->damage));
            }
            response = ComputeHitResponse(moby, hit, info, 0, result, 0, 0, HIT_WEIGHT_OF_TARGET);
            switch (response) {
                case HIT_NOTHING:
                    break;
                case HIT_KILLS:
                case HIT_KILLS_AND_THROWS:
                    info->health = 0;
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
            if (result[0] >= HIT_RESULT_HIT) {
                if (info->health <= hit->damage) {
                    info->health = 0;
                    moby->flags &= 0xFFFF & ~MOBY_IS_TARGET;
                    SetDeathBits(moby, 0, -1);
                    vars->color_fade.color[0] = 120;
                    StartColorFade(moby, &vars->color_fade);
                    vars->timer = 0;
                    spawn_poison_vessel_destruction_effects(moby, vars);
                    spawn_ground_puff_near_moby(moby);
                    Moby_PlaySound(0, 0, moby);
                    moby->state = POISON_VESSEL_BLASTS;
                } else {
                    info->health = info->health - hit->damage;
                    vars->color_fade.color[0] = 250;
                    vars->info.hurt_timer = scale_ticks(60);
                    StartColorFade(moby, &vars->color_fade);
                    moby->rot.x = random_float_between(-DEG(2), DEG(2));
                    moby->rot.y = random_float_between(-DEG(2), DEG(2));
                }
            }
            moby->hit_slot = MOBY_NO_HIT;
            StepColorFade(moby, &vars->color_fade);
            break;
        }
        case POISON_VESSEL_BLASTS: {
            float elapsed, whole, radius, frames;
            float one;
            int timer, hits, duration;

            qcopy(pos, &moby->pos);
            one = 1.0f;
            pos[2] = pos[2] + one;
            elapsed = IntToFloat(vars->timer);
            whole = IntToFloat(scale_ticks(poison_vessel_blast_ticks));
            radius = lerp_float(poison_vessel_blast_radius_start, poison_vessel_blast_radius_end, elapsed / whole);
            hits = coll_sphere_mobys(pos, radius, COLL_BOTH_SIDES, moby, 0);
            SendRadialMessageToMobys(moby, pos, gemlik_coll_sphere_moby_hits, hits, 0, HIT_FROM_HERO | HIT_HURTS_HERO,
                                     HIT_KIND_BOMB, 1, poison_vessel_blast_damage, one, one);
            frames = (float)vars->timer;
            if (scale_frames((float)poison_vessel_blast_ticks * 0.5f) < frames) {
                moby->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
                spawn_ground_puff_near_moby(moby);
            } else {
                int fade = (u8)moby->alpha * 7;
                moby->alpha = fade / 8;
            }
            timer = vars->timer;
            duration = poison_vessel_blast_ticks;
            timer = timer + 1;
            vars->timer = timer;
            if (scale_ticks(duration) < timer) {
                spawn_ground_puff_near_moby(moby);
                DeleteMoby(moby);
            }
            break;
        }
    }
}

/* ---- The Blarg space commando ---- */

#define WAVE_POINTS 16

/* A shock wave: an arc of points that go away from the commando along the ground */
typedef struct ShockWave {
    Vec4A center; /* 0x00 where it started; w counts down the frames that are left */
    Vec4A normal; /* 0x10 of the ground there */
    Vec4A point[WAVE_POINTS]; /* 0x20 w: 1 whole, from 0.98 on down it fades; between two whole ones it hurts */
} ShockWave;

/* The Blarg space commando */
typedef struct CommandoVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    Knockback knockback; /* 0x060 its velocity.z is also the speed it falls with */
    MobyWalk walk; /* 0x0C0 */
    ColorFade color_fade; /* 0x110 */
    TargetLock lock; /* 0x120 */
    Vec4A home; /* 0x170 */
    s32 area_path; /* 0x180 in gemlik_paths: the target must be inside of this ring */
    s32 call_timer; /* 0x184 runs after a Taunter has called it */
    f32 turn_speed; /* 0x188 */
    u8 pad_18C[4];
    f32 range; /* 0x190 of its home: one of the two below */
    s32 timer; /* 0x194 until it fires again */
    s32 border_path; /* 0x198 it does not walk out of this ring */
    f32 normal_range; /* 0x19C */
    f32 called_range; /* 0x1A0 after a Taunter has called it */
    s32 cuboid; /* 0x1A4 no target counts until one comes in here; then -1 */
    f32 side_turn; /* 0x1A8 to get round what is in its way */
    u8 pad_1AC[52];
    Vec4A claw_pos; /* 0x1E0 in the last frame */
    ShockWave wave; /* 0x1F0 */
    u8 pad_310[240];
    Manip manip; /* 0x400 of joint 1, 2.5 times as large with the cheat for big heads */
} CommandoVars;

enum CommandoState {
    COMMANDO_STARTS = 0,
    COMMANDO_STANDS = 1, /* turns to its target and chooses what to do */
    COMMANDO_AIMS = 2,
    COMMANDO_FIRES = 3, /* a shock wave */
    COMMANDO_WAITS_TO_FIRE = 4,
    COMMANDO_STRIKES = 5,
    COMMANDO_RECOVERS = 6,
    COMMANDO_COMES = 7,
    COMMANDO_IS_CALLED = 11, /* by a Taunter */
    COMMANDO_STRIKES_WHEN_CALLED = 12,
    COMMANDO_GOES_HOME = 13,
    COMMANDO_IS_THROWN = 15,
    COMMANDO_DIES = 16
};

enum CommandoAnim {
    COMMANDO_ANIM_STAND = 0,
    COMMANDO_ANIM_WALK = 1,
    COMMANDO_ANIM_RECOVER = 2,
    COMMANDO_ANIM_AIM = 3,
    COMMANDO_ANIM_WAIT = 4,
    COMMANDO_ANIM_FIRE = 5,
    COMMANDO_ANIM_STRIKE = 6,
    COMMANDO_ANIM_THROWN = 7,
    COMMANDO_ANIM_DIE = 8
};

#define COMMANDO_WAVE_RANGE 15.0f

#if defined(VERSION_US) || defined(VERSION_PAL_V1)
/* These versions fire from any distance out of COMMANDO_STANDS. Later ones first come within range. */
#define MAY_FIRE_AT(dist) 1
#else
#define MAY_FIRE_AT(dist) ((dist) < COMMANDO_WAVE_RANGE)
#endif

#define BLEND_TO(anim, ticks)                                    \
    if (moby->next_seq != (anim)) {                              \
        MobyBlendAnimation(moby, (anim), 0, scale_ticks(ticks)); \
    }

extern void update_blarg_space_commando_damage_targeting_and_ground_motion(Moby *);
extern void start_commando_wave(Moby *);
extern void update_commando_wave(Moby *);
extern void spawn_point_table_sparks(Moby *);
extern char draw_space_commando_wave[]; /* draws the shock wave */

extern float blarg_commando_scale SDATA(blarg_commando_scale); /* 2.5 */
extern int blarg_commando_attack_ticks SDATA(blarg_commando_attack_ticks); /* 90, between two waves */
extern float blarg_commando_engage_range SDATA(blarg_commando_engage_range); /* 4 m: from here on it strikes */
extern float commando_walk_speed SDATA(commando_walk_speed); /* 4 m a second */
extern float blarg_space_commando_stun_horizontal_knockback_speed
    SDATA(blarg_space_commando_stun_horizontal_knockback_speed); /* 11 m a second */
extern float blarg_space_commando_stun_vertical_knockback_speed
    SDATA(blarg_space_commando_stun_vertical_knockback_speed); /* 5.5 */
extern float blarg_space_commando_dying_horizontal_knockback_speed
    SDATA(blarg_space_commando_dying_horizontal_knockback_speed); /* 19 */
extern float blarg_space_commando_dying_vertical_knockback_speed
    SDATA(blarg_space_commando_dying_vertical_knockback_speed); /* 5.7 */
extern float commando_wave_speed SDATA(commando_wave_speed); /* 6 m a second, the speed of the wave */
extern short commando_wave_arc_degrees, commando_wave_lifetime_frames; /* 45 and 150 */

/* Update of the Blarg space commando. It sends a shock wave over the ground when the target is less than
   15 m away, and strikes with its claw when it is within reach. A Taunter lures it out for some seconds: then it comes
   as near as the border of its area lets it, and strikes whatever is there. */
void BlargSpaceCommandoUpdate(Moby *moby) {
    CommandoVars *vars = (CommandoVars *)moby->pvars;
    Moby *target;
    Vec4 way; /* also the place of its claw */
    Vec4 other;
    Vec4 point;
    HitInfo hit;
    s32 at_border;
    s32 at_border_2;
    s32 motion;

    update_blarg_space_commando_damage_targeting_and_ground_motion(moby);
    target = vars->lock.moby;
    apply_big_head_cheat((void *)moby, 1, &vars->manip, 2.5f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, gemlik_camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    switch (moby->state) {
        case COMMANDO_STARTS:
            vars->info.health = 2.0f;
            vars->info.weight = 1;
            vars->info.look_range = 12;
            vars->info.look_height = 8;
            vars->info.max_health = 2;
            vars->info.aim_height = 1.5f;
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_down = 2.0f;
            vars->walk.max_step_up = 0.5f;
            vars->walk.radius = truncate_float_to_s32(blarg_commando_scale * (0.7f * 1024.0f));
            vars->walk.height = blarg_commando_scale * 0.7f;
            vars->walk.max_speed = commando_walk_speed * g_frame_time * random_float_between(0.95f, 1.05f);
            qcopy(&vars->home, &moby->pos);
            moby_point_position(moby, 0, &vars->claw_pos);
            moby->state = COMMANDO_STANDS;
            break;
        case COMMANDO_STANDS:
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_speed, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(180));
            if (vars->lock.result != LOCK_NONE) {
                f32 dist = vec_distance_xy(&moby->pos, &target->pos);
                if (blarg_commando_engage_range < dist) {
                    if (FastDiffRots(moby->rot.z,
                                     fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y)) < DEG(15) &&
                        MAY_FIRE_AT(dist)) {
                        moby->state = COMMANDO_AIMS;
                        BLEND_TO(COMMANDO_ANIM_AIM, 10)
                    } else {
                        moby->state = COMMANDO_COMES;
                        BLEND_TO(COMMANDO_ANIM_WALK, 20)
                    }
                } else {
                    moby->state = COMMANDO_STRIKES;
                    BLEND_TO(COMMANDO_ANIM_STRIKE, 10)
                }
            } else if (vars->call_timer != 0) {
                moby->state = COMMANDO_IS_CALLED;
                BLEND_TO(COMMANDO_ANIM_WALK, 20)
            }
            break;
        case COMMANDO_AIMS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = COMMANDO_FIRES;
                start_commando_wave(moby);
                BLEND_TO(COMMANDO_ANIM_FIRE, 10)
            }
            break;
        case COMMANDO_FIRES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                f32 dist = vec_distance_xy(&moby->pos, &target->pos);
                if (vars->lock.result != LOCK_NONE && dist < COMMANDO_WAVE_RANGE) {
                    moby->state = COMMANDO_WAITS_TO_FIRE;
                    BLEND_TO(COMMANDO_ANIM_WAIT, 20)
                    vars->timer = scale_ticks(blarg_commando_attack_ticks);
                } else {
                    moby->state = COMMANDO_STANDS;
                    BLEND_TO(COMMANDO_ANIM_STAND, 20)
                }
            }
            break;
        case COMMANDO_WAITS_TO_FIRE:
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_speed, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(180));
            if (fast_dec_timer(&vars->timer) != 0) {
                moby->state = COMMANDO_FIRES;
                start_commando_wave(moby);
                BLEND_TO(COMMANDO_ANIM_FIRE, 5)
            } else if (vec_distance_xy(&moby->pos, &target->pos) < blarg_commando_engage_range) {
                moby_point_position(moby, 0, &vars->claw_pos);
                moby->state = COMMANDO_STRIKES;
                BLEND_TO(COMMANDO_ANIM_STRIKE, 10)
            } else if (vars->call_timer != 0) {
                moby->state = COMMANDO_IS_CALLED;
                BLEND_TO(COMMANDO_ANIM_WALK, 20)
            }
            break;
        case COMMANDO_STRIKES:
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_speed, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(180));
            moby_point_position(moby, 0, &way);
            qcopy(&other, &moby->pos);
            other.f[2] += 0.3f;
            {
                f32 frame = get_moby_anim_frame(moby);
                if (frame >= 9.0f && frame <= 15.0f) {
                    point.f[0] = FastCos(moby->rot.z);
                    point.f[1] = FastSin(moby->rot.z);
                    point.f[2] = 1.0f;
                    point.f[3] = HIT_PUSH_MARK;
                    make_hit_descriptor(&hit, moby, HIT_HURTS_HERO, 1.0f, &point);
                    hit.kind = HIT_KIND_WRENCH;
                    hit.strength = 1;
                    hit.source_class = moby->oclass;
                    sweep_line_hits(&way, &other, &vars->claw_pos, &other, moby, &hit, 5);
                }
            }
            qcopy(&vars->claw_pos, &way);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = COMMANDO_RECOVERS;
                moby->command = COMMANDO_STANDS; /* what comes after it */
                BLEND_TO(COMMANDO_ANIM_RECOVER, 10)
            }
            break;
        case COMMANDO_RECOVERS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                BLEND_TO(COMMANDO_ANIM_STAND, 20)
            }
            break;
        case COMMANDO_COMES:
            MobySpringTurn(
                moby,
                FastAddRots(fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y), vars->side_turn),
                &vars->turn_speed, 0.05f, 0.3f, g_frame_time * DEG(360));
            way.f[0] = 2.0f * FastCos(moby->rot.z);
            way.f[1] = 2.0f * FastSin(moby->rot.z);
            way.f[2] = 0.0f;
            if (MobySteerToward(moby, &vars->walk, &way, &other, 1.0f) & WALK_BLOCKED) {
                /* BUG: the random number is not used, so it always tries to get round on the same side. */
                rand();
                vars->side_turn = IntToFloat(-1) * DEG(63);
            } else {
                vars->side_turn = 0.0f;
            }
            push_point_out_of_path(vars->border_path, 0.75f, &moby->pos, &moby->pos);
            /* At the border of its area it stops and fires from there. */
            at_border_2 = 0;
            if (find_path_crossing(vars->border_path, &moby->pos, &target->pos, &point) != 0 &&
                fast_vec_dist(&moby->pos, &point) < 0.8f) {
                at_border_2 = 1;
            }
            {
                f32 dist = vec_distance_xy(&moby->pos, &target->pos);
                if (dist < COMMANDO_WAVE_RANGE) {
                    moby->state = COMMANDO_AIMS;
                    BLEND_TO(COMMANDO_ANIM_AIM, 10)
                } else if (at_border_2 != 0) {
                    moby->state = COMMANDO_AIMS;
                    BLEND_TO(COMMANDO_ANIM_AIM, 10)
                } else if (dist < blarg_commando_engage_range) {
                    moby->state = COMMANDO_STRIKES;
                    BLEND_TO(COMMANDO_ANIM_STRIKE, 10)
                }
            }
            break;
        case COMMANDO_IS_CALLED:
            at_border = 0;
            MobySpringTurn(moby, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                           &vars->turn_speed, 0.05f, 0.3f, g_frame_time * DEG(360));
            way.f[0] = 2.0f * FastCos(moby->rot.z);
            way.f[1] = 2.0f * FastSin(moby->rot.z);
            way.f[2] = 0.0f;
            MobySteerToward(moby, &vars->walk, &way, &other, 1.0f);
            push_point_out_of_path(vars->border_path, 0.75f, &moby->pos, &moby->pos);
            if (find_path_crossing(vars->border_path, &moby->pos, &target->pos, &point) != 0 &&
                fast_vec_dist(&moby->pos, &point) < 0.8f) {
                at_border = 1;
            }
            if (vars->call_timer == 0) {
                moby->state = COMMANDO_GOES_HOME;
            } else if (at_border != 0) {
                moby->state = COMMANDO_STRIKES_WHEN_CALLED;
                BLEND_TO(COMMANDO_ANIM_STRIKE, 10)
            } else if (vec_distance_xy(&moby->pos, &target->pos) < blarg_commando_engage_range) {
                moby_point_position(moby, 0, &vars->claw_pos);
                moby->state = COMMANDO_STRIKES_WHEN_CALLED;
                BLEND_TO(COMMANDO_ANIM_STRIKE, 10)
            }
            break;
        case COMMANDO_STRIKES_WHEN_CALLED:
            moby_point_position(moby, 0, &way);
            qcopy(&other, &moby->pos);
            other.f[2] += 1.5f;
            {
                f32 frame = get_moby_anim_frame(moby);
                if (frame >= 9.0f && frame <= 15.0f) {
                    point.f[0] = FastCos(moby->rot.z);
                    point.f[1] = FastSin(moby->rot.z);
                    point.f[2] = 1.0f;
                    point.f[3] = HIT_PUSH_MARK;
                    make_hit_descriptor(&hit, moby, HIT_HURTS_HERO, 1.0f, &point);
                    hit.kind = HIT_KIND_WRENCH;
                    hit.strength = 1;
                    hit.source_class = moby->oclass;
                    sweep_line_hits(&way, &other, &vars->claw_pos, &other, moby, &hit, 5);
                }
            }
            qcopy(&vars->claw_pos, &way);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = COMMANDO_IS_CALLED;
                BLEND_TO(COMMANDO_ANIM_WALK, 20)
            }
            break;
        case COMMANDO_GOES_HOME:
            MobySpringTurn(moby, fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y), &vars->turn_speed,
                           0.05f, 0.3f, g_frame_time * DEG(360));
            way.f[0] = 2.0f * FastCos(moby->rot.z);
            way.f[1] = 2.0f * FastSin(moby->rot.z);
            way.f[2] = 0.0f;
            if (FastDiffRots(moby->rot.z, fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y)) <
                DEG(45)) {
                MobySteerToward(moby, &vars->walk, &way, &other, 1.0f);
                push_point_out_of_path(vars->border_path, 0.75f, &moby->pos, &moby->pos);
            }
            if (fast_vec_dist(&vars->home, &moby->pos) < 1.0f) {
                moby->state = COMMANDO_STANDS;
                BLEND_TO(COMMANDO_ANIM_STAND, 20)
            }
            break;
        case COMMANDO_IS_THROWN:
            motion = step_moby_motion(moby, &vars->knockback);
            if (motion & KNOCK_ANIM_ENDED) {
                qzero(&vars->knockback);
                moby->state = COMMANDO_STANDS;
                BLEND_TO(COMMANDO_ANIM_STAND, 10)
            } else if (motion & (KNOCK_LOST | KNOCK_NEVER)) {
                DeleteMoby(moby);
            }
            break;
        case COMMANDO_DIES:
            if (step_moby_motion(moby, &vars->knockback) & (KNOCK_LOST | KNOCK_ANIM_ENDED | KNOCK_NEVER)) {
                spawn_explosion(moby, &vars->knockback, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1,
                                1, -1, 0);
                DeleteMoby(moby);
            }
            break;
    }
}

/* The part of its update that all states share: hits (2 health; its own kind does not hurt it), the shock wave, what it
   aims at, and the ground, which it falls to and which kills it when it is water, ice water, quicksand, burning or
   deadly. */
void update_blarg_space_commando_damage_targeting_and_ground_motion(Moby *moby) {
    CommandoVars *vars = (CommandoVars *)moby->pvars;
    HitMessage *hit;
    int response;
    int result;
    float damage;
    float ground;
    LevelPath *path;
    float push[4];
    int ticks;

    moby->scale = moby->pclass->scale * blarg_commando_scale;
    update_commando_wave(moby);
    if (vars->info.taunter != 0) {
        vars->call_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    fast_dec_timer(&vars->call_timer);
    damage = 0.0f;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != COMMANDO_DIES) {
        if (hit != 0 && hit->source != 0 && ((Moby *)hit->source)->oclass == MOBY_CLASS_BLARG_SPACE_COMMANDO_1262) {
            damage = 0.0f;
        }
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        vars->knockback.radius = 717; /* 0.7 m */
        vars->knockback.height = 0.7f;
        switch (response) {
            case HIT_NOTHING:
            case HIT_IGNORED:
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP:
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET: {
                float speed, rise_speed;
                moby->state = COMMANDO_IS_THROWN;
                ticks = scale_ticks(60);
                speed = blarg_space_commando_stun_horizontal_knockback_speed * g_frame_time;
                rise_speed = blarg_space_commando_stun_vertical_knockback_speed * g_frame_time;
                vars->info.hurt_timer = ticks;
                vars->knockback.speed = speed;
                vars->knockback.rise_speed = rise_speed;
                vars->knockback.top_anim_time = 8.0f;
                vars->knockback.land_anim_time = 15.0f;
                InitKnockback(moby, &vars->knockback, fast_atan2(hit->push.f[0], hit->push.f[1]), COMMANDO_ANIM_THROWN,
                              1, 0);
                vars->color_fade.color[0] = 250;
            } break;
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS: {
                float speed, rise_speed;
                moby->state = COMMANDO_DIES;
                speed = blarg_space_commando_dying_horizontal_knockback_speed * g_frame_time;
                rise_speed = blarg_space_commando_dying_vertical_knockback_speed * g_frame_time;
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knockback.speed = speed;
                vars->knockback.top_anim_time = 9.0f;
                vars->knockback.rise_speed = rise_speed;
                vars->knockback.land_anim_time = 17.0f;
                InitKnockback(moby, &vars->knockback, fast_atan2(hit->push.f[0], hit->push.f[1]), COMMANDO_ANIM_DIE, 1,
                              0);
                vars->color_fade.color[0] = 250;
                SetDeathBits(moby, 0, -1);
            } break;
        }
        StartColorFade(moby, &vars->color_fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color_fade);
    if (vars->call_timer != 0) {
        vars->range = vars->called_range;
    } else {
        vars->range = vars->normal_range;
    }
    path = (LevelPath *)gemlik_paths[vars->area_path];
    if (FindNearestEligibleMoby(vars->range, moby, &vars->lock, 0, 0, path->points, path->count) != LOCK_NONE) {
        if (vars->range < vec_distance_xy(&vars->home, &vars->lock.pos) ||
            absolute_float(moby->pos.z - vars->lock.pos.f[2]) > 3.0f) {
            vars->lock.result = LOCK_NONE;
        }
        if (vars->cuboid != -1 && is_point_in_cuboid(&vars->lock.pos, vars->cuboid) == 0) {
            vars->lock.result = LOCK_NONE;
        } else {
            vars->cuboid = -1;
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
    ground = probe_ground_height(&moby->pos, 0, 0.5f);
    if (ground != 0.0f) {
        switch (CollType()) {
            case GROUND_WATER:
            case GROUND_BURNING:
            case GROUND_QUICKSAND:
            case GROUND_DEADLY:
            case GROUND_ICE_WATER:
                moby->flags &= ~MOBY_IS_TARGET;
                SetDeathBits(moby, 0, -1);
                spawn_explosion(moby, gemlik_up_axis, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1,
                                -1, 0);
                DeleteMoby(moby);
                return;
            default:
                if (moby->state < COMMANDO_IS_THROWN) {
                    /* On a slope of more than 40 degrees it slides. */
                    if (fast_atan2(gemlik_coll_hit.normal.f[2], vector_length_xy(&gemlik_coll_hit.normal)) > DEG(40)) {
                        vec_scale_to_length(push, &gemlik_coll_hit.normal, 0.05f);
                        FastVecAdd(&moby->pos, &moby->pos, push);
                    }
                    if (ground < moby->pos.z) {
                        vars->knockback.velocity.f[2] -= g_frame_time_sq * 9.8f;
                        moby->pos.z += vars->knockback.velocity.f[2];
                        if (moby->pos.z < ground) {
                            vars->knockback.velocity.f[2] = 0.0f;
                            moby->pos.z = ground;
                        }
                    } else if (moby->pos.z < ground) {
                        moby->pos.z += 0.05f;
                    }
                }
                break;
        }
    } else {
        if (moby->state < COMMANDO_IS_THROWN) {
            vars->knockback.velocity.f[2] -= g_frame_time_sq * 9.8f;
            moby->pos.z += vars->knockback.velocity.f[2];
        }
    }
    if (IS_NEAR_LEVEL_EDGE(moby->pos, 2.0f, 1021.0f)) {
        DeleteMoby(moby);
    }
}

/* Starts the shock wave: its points on an arc of 45 degrees, half a metre before the claw. */
void start_commando_wave(Moby *moby) {
    float way[4];
    int i;
    CommandoVars *vars = (CommandoVars *)moby->pvars;

    probe_ground_height(&moby->pos, 0, 0.5f);
    vec_scale_to_length(&vars->wave.normal, &gemlik_coll_hit.normal, 1.0f);
    moby_point_position(moby, 0, &vars->wave.center);
    for (i = 0; i < WAVE_POINTS; i++) {
        float angle =
            (IntToFloat(i) * (1.0f / WAVE_POINTS) - 0.5f) * (*(float *)&commando_wave_arc_degrees * DEG_TO_RAD);
        way[0] = FastCos(FastAddRots(angle, moby->rot.z)) * 0.5f;
        way[1] = FastSin(FastAddRots(angle, moby->rot.z)) * 0.5f;
        way[2] = 0;
        FastVecAdd(&vars->wave.point[i], &vars->wave.center, way);
        if (i == 0 || i == WAVE_POINTS - 1) {
            vars->wave.point[i].w = 0.0f;
        } else {
            vars->wave.point[i].w = 1.0f;
        }
    }
    vars->wave.center.w = scale_ticks(*(int *)&commando_wave_lifetime_frames);
}

/* A frame of the shock wave: each point goes on, away from the centre and 0.35 m above the ground. Where a point runs
   into something it fades. Two neighbours that are still whole hurt what is between them. */
void update_commando_wave(Moby *moby) {
    CommandoVars *vars = (CommandoVars *)moby->pvars;
    Vec4A next;
    union {
        struct {
            Vec4A from_moby;
            Vec4A up;
            Vec4A above;
        } s;
        HitInfo hit;
    } work; /* KEPT: they share one place on the stack, as in the game */
    Vec4A below;
    int ticks;
    int i;
    int j;
    float rise;
    float height;
    int hit_flags = HIT_FROM_MOBY | 1;

    ticks = truncate_float_to_s32(vars->wave.center.w);
    fast_dec_timer(&ticks);
    vars->wave.center.w = (float)ticks;
    if (ticks == 0) {
        return;
    }
    if (ticks == 20) {
        int k;
        for (k = 0; k < WAVE_POINTS; k++) {
            if (1.0f <= vars->wave.point[k].w) {
                vars->wave.point[k].w = 0.98f;
            }
        }
    }
    for (i = 0; i < WAVE_POINTS; i++) {
        FastVecSub(&next, &vars->wave.point[i], &vars->wave.center);
        next.z = 0.0f;
        vec_scale_to_length(&next, &next, commando_wave_speed * g_frame_time);
        FastVecAdd(&next, &vars->wave.point[i], &next);
        FastVecSub(&work.s.from_moby, &next, &moby->pos);
        height = FastVecDot(&work.s.from_moby, &vars->wave.normal);
        vec_scale_to_length(&work.s.up, &vars->wave.normal, -height + 0.35f);
        FastVecAdd(&work.s.from_moby, &work.s.from_moby, &work.s.up);
        rise = work.s.up.z;
        qcopy(&work.s.above, &vars->wave.point[i]);
        work.s.above.z = work.s.above.z + 1.0f;
        qcopy(&below, &vars->wave.point[i]);
        below.z = below.z - 3.0f;
        /* BUG: `rise` is a way and next.z a place in the level, so this is always true; meant was from_moby
           (assumed). */
        if (coll_line(&work.s.above, &below, COLL_NO_SHAPES, 0, 0) && rise < next.z) {
            ApproachValue(&next.z, gemlik_coll_hit.point.f[2] + 0.35f, g_frame_time * 4.0f);
        }
        if (1.0f <= vars->wave.point[i].w && coll_line(&vars->wave.point[i], &next, COLL_NO_SHAPES, 0, 0)) {
            next.w = 0.98f;
        } else if (next.w < 1.0f) {
            ApproachValue(&next.w, 0.0f, g_frame_time + g_frame_time);
        }
        qcopy(&vars->wave.point[i], &next);
    }
    for (j = 0; j < WAVE_POINTS - 1; j++) {
        if (0.98f <= vars->wave.point[j].w && 0.98f <= vars->wave.point[j + 1].w) {
            next.x = FastCos(moby->rot.z);
            next.y = FastSin(moby->rot.z);
            next.z = 1.0f;
            next.w = HIT_PUSH_MARK;
            make_hit_descriptor(&work.hit, moby, hit_flags, 1.0f, &next);
            work.hit.source_class = moby->oclass;
            work.hit.kind = HIT_KIND_WRENCH;
            work.hit.strength = 1;
            coll_line(&vars->wave.point[j], &vars->wave.point[j + 1], 0, moby, &work.hit);
        }
    }
    AddDrawCallback(draw_space_commando_wave, moby);
    spawn_point_table_sparks(moby);
}

/* Settings of the sparks; the ranges in frames are at 60 a second */
extern int commando_wave_spark_start_color
    SDATA(commando_wave_spark_start_color); /* a colour, and the one it goes to */
extern int commando_wave_spark_end_color SDATA(commando_wave_spark_end_color);
extern float commando_wave_spark_start_size SDATA(commando_wave_spark_start_size);
extern float commando_wave_spark_end_size SDATA(commando_wave_spark_end_size);
extern float commando_wave_spark_in_ticks_min SDATA(commando_wave_spark_in_ticks_min);
extern float commando_wave_spark_in_ticks_max SDATA(commando_wave_spark_in_ticks_max);
extern float commando_wave_spark_mid_ticks_min SDATA(commando_wave_spark_mid_ticks_min);
extern float commando_wave_spark_mid_ticks_max SDATA(commando_wave_spark_mid_ticks_max);
extern float commando_wave_spark_out_ticks_min SDATA(commando_wave_spark_out_ticks_min);
extern float commando_wave_spark_out_ticks_max SDATA(commando_wave_spark_out_ticks_max);
extern float commando_wave_spark_side_speed_min SDATA(commando_wave_spark_side_speed_min);
extern float commando_wave_spark_side_speed_max SDATA(commando_wave_spark_side_speed_max);
extern float commando_wave_spark_rise_min SDATA(commando_wave_spark_rise_min);
extern float commando_wave_spark_rise_max SDATA(commando_wave_spark_rise_max);
extern float commando_wave_spark_chance SDATA(commando_wave_spark_chance);
extern int commando_wave_spark_texture SDATA(commando_wave_spark_texture);

/* Sparks that jump off the whole points of the shock wave, at random. */
void spawn_point_table_sparks(Moby *moby) {
    CommandoVars *vars = (CommandoVars *)moby->pvars;
    int i, next;
    for (i = 0; i < WAVE_POINTS - 1; i = next) {
        float angle, end_angle;
        int first_ticks, second_ticks, third_ticks;
        float pos[4];
        float way[4], end_way[4];
        Vec4A *point;
        next = i + 1;
        if (vars->wave.point[i].w < 0.99f && vars->wave.point[next].w < 0.99f) {
            continue;
        }
        if (commando_wave_spark_chance < random_float_between(0.0f, 1.0f)) {
            continue;
        }
        angle = random_angle_radians();
        end_angle = random_angle_radians();
        way[0] = FastCos(angle) *
                 random_float_between(commando_wave_spark_side_speed_min, commando_wave_spark_side_speed_max);
        way[1] = FastSin(angle) *
                 random_float_between(commando_wave_spark_side_speed_min, commando_wave_spark_side_speed_max);
        way[2] = 0;
        end_way[0] = FastCos(end_angle) *
                     random_float_between(commando_wave_spark_side_speed_min, commando_wave_spark_side_speed_max);
        end_way[1] = FastSin(end_angle) *
                     random_float_between(commando_wave_spark_side_speed_min, commando_wave_spark_side_speed_max);
        end_way[2] = 0;
        way[2] = random_float_between(commando_wave_spark_rise_min, commando_wave_spark_rise_max);
        end_way[2] = random_float_between(commando_wave_spark_rise_min, commando_wave_spark_rise_max);
        first_ticks = truncate_float_to_s32(
            scale_frames(random_float_between(commando_wave_spark_in_ticks_min, commando_wave_spark_in_ticks_max)));
        second_ticks = truncate_float_to_s32(
            scale_frames(random_float_between(commando_wave_spark_mid_ticks_min, commando_wave_spark_mid_ticks_max)));
        third_ticks = truncate_float_to_s32(
            scale_frames(random_float_between(commando_wave_spark_out_ticks_min, commando_wave_spark_out_ticks_max)));
        FastVecScale(way, way, 1.0f / (float)first_ticks);
        way[3] = commando_wave_spark_start_size;
        FastVecScale(end_way, end_way, 1.0f / (float)third_ticks);
        end_way[3] = commando_wave_spark_end_size;
        /* BUG: from a point to itself; meant was the next one (assumed). */
        point = &vars->wave.point[i];
        lerp_vector(pos, point, point, random_float_between(0.0f, 1.0f));
        PartType02Spawn(pos, way, end_way, commando_wave_spark_start_color, commando_wave_spark_end_color, first_ticks,
                        second_ticks, third_ticks, commando_wave_spark_texture);
    }
}

/* ---- Water ---- */

#define GEMLIK_WATER_TILES 22
#define WATER_TILE_SIZE 16.0f

/* One tile of the water */
typedef struct WaterTileVars {
    f32 high_z; /* 0x00 */
    f32 low_z; /* 0x04 */
    f32 angle; /* 0x08 where it is between the two; degrees until it starts */
    f32 speed; /* 0x0C degrees a second, then radians per frame */
    s32 tile; /* 0x10 its number in l13_water_grids */
} WaterTileVars;

enum WaterTileState { WATER_STARTS = 0, WATER_RISES_AND_FALLS = 1 };

extern PoolTile l13_water_grids[];
extern WaterLook l13_gemlik_pool_tile_settings;
extern float gemlik_directional_lights[]; /* the light of the level; its direction is at 4 */
extern unsigned short gemlik_pool_tile_visible_subtiles[]; /* PoolTile.blocks of each tile */
extern int gemlik_pool_tile_places[][4];
/* What render_water_grids reads */
extern int gemlik_water_fog_near_dist MACRO_ADDR;
extern float gemlik_water_fog_far_dist MACRO_ADDR;
extern float gemlik_water_fog_near_intensity MACRO_ADDR;
extern float gemlik_water_fog_far_intensity MACRO_ADDR;
extern PoolTile *gemlik_pool_draw_tiles MACRO_ADDR;
extern int (*gemlik_pool_draw_places)[4] MACRO_ADDR;
extern int gemlik_pool_draw_count MACRO_ADDR;
/* For tests while the level was made (assumed): changes the blocks of one tile. */
extern int gemlik_pool_override_tile_index SDATA(gemlik_pool_override_tile_index); /* -1 none */
extern unsigned short gemlik_pool_override_blocks;

extern void render_level13_water_grids(void);
extern void initialize_gemlik_pool_tile_neighbors(int number);

/* Update of a tile of the water: it rises and falls all the time, but while the hero dies. The
   moby of tile 0 also sets up all the tiles, moves their waves on and has them drawn. While the hero flies the jet the
   water stands still and is not drawn.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l13/gameplay/vendor/003058a8.c, FUN_L13_00309e88. */
void gemlik_bobbing_pool_tile_update(Moby *moby) {
    WaterTileVars *vars;
    float half; /* also whether the tile can be seen */
    int i, j, k, n;
    Hero *hero = &g_hero;
    Moby *ship = hero->ship_moby;

    if (ship != 0 && ship->oclass == MOBY_CLASS_FIGHTER_JET_69 && ship->state != MOBY_FREE &&
        ship->state != MOBY_DELETED && hero->state.current == HERO_STATE_RIDE) {
        return;
    }
    vars = (WaterTileVars *)moby->pvars;
    if (vars == 0) {
        return;
    }
    switch (moby->state) {
        case WATER_STARTS: {
            float frame_time = g_frame_time;
            moby->flags |= MOBY_HIDDEN;
            vars->angle = vars->angle * DEG_TO_RAD;
            vars->speed = vars->speed * DEG_TO_RAD * frame_time;
            if (vars->tile == 0) {
                WaterLook *look;
                int (*records)[4];
                float angle;
                pool_init_tiles(l13_water_grids, GEMLIK_WATER_TILES);
                pool_set_scale(1.0f);
                moby->update_dist = 255;
                look = &l13_gemlik_pool_tile_settings;
                look->tile_width = WATER_TILE_SIZE;
                look->tile_height = WATER_TILE_SIZE;
                look->first_x = -8.0f;
                look->first_y = -8.0f;
                look->step_x = 1.0f;
                look->step_y = 1.0f;
                look->mirror_scale = 0.9f;
                look->wave_rate = 0.1f;
                angle = fast_atan2(gemlik_directional_lights[4], gemlik_directional_lights[5]);
                look->light_x = FastCos(angle) * 0.57735f; /* 1 / the square root of 3 */
                look->light_y = FastSin(angle) * 0.57735f;
                look->light_z = -0.57735f;
                look->texture = 45;
                look->second_texture = 46;
                look->second_alpha = 96;
                look->alpha = 64;
                records = gemlik_pool_tile_places;
                gemlik_pool_draw_count = GEMLIK_WATER_TILES;
                gemlik_water_fog_far_dist = 32768.0f;
                gemlik_water_fog_near_intensity = 255.0f;
                gemlik_water_fog_far_intensity = 48.0f;
                gemlik_pool_draw_tiles = l13_water_grids;
                gemlik_pool_draw_places = records;
                gemlik_water_fog_near_dist = 0;
                for (i = 0; i < GEMLIK_WATER_TILES; i++) {
                    pool_bind_tile(&l13_water_grids[i], records[i]);
                    /* BUG: sets tile 0 each time, not tile i. Each tile's own moby sets it anyway, below. */
                    l13_water_grids[vars->tile].blocks = gemlik_pool_tile_visible_subtiles[vars->tile];
                }
                /* The water does not start flat. */
                for (k = 0; k < GEMLIK_WATER_TILES; k++) {
                    for (j = 0; j < 2; j++) {
                        PoolTile *tile = &l13_water_grids[k];
                        float x = tile->x + random_float_between(-6.0f, 6.0f);
                        float y = tile->y + random_float_between(-6.0f, 6.0f);
                        pool_ripple(x, y, 2.0f, 0.2f, l13_water_grids, GEMLIK_WATER_TILES);
                    }
                }
                for (n = 0; n < GEMLIK_WATER_TILES; n++) {
                    initialize_gemlik_pool_tile_neighbors(n);
                }
            }
            moby->draw_dist = 0;
            moby->state = WATER_RISES_AND_FALLS;
            break;
        }
        case WATER_RISES_AND_FALLS: {
            Hero *hero;
            half = vars->high_z;
            half -= vars->low_z;
            half *= 0.5f;
            moby->pos.z = vars->low_z + (FastCos(vars->angle) * half + half);
            hero = &g_hero;
            if (hero->state.control_mode != HERO_MODE_DYING && hero->state.control_mode != HERO_MODE_QUICKSAND &&
                hero->state.current != HERO_STATE_DYING && hero->state.current != HERO_STATE_DEADLY_GROUND_SINK &&
                hero->state.current != HERO_STATE_BURN_DEATH) {
                vars->angle = FastAddRots(vars->angle, vars->speed);
            }
            l13_water_grids[vars->tile].second_alpha = l13_gemlik_pool_tile_settings.second_alpha;
            l13_water_grids[vars->tile].alpha = l13_gemlik_pool_tile_settings.alpha;
            if (random_integer_below(200) == 0) {
                float x = l13_water_grids[vars->tile].x + random_float_between(-4.0f, 4.0f);
                float y = random_float_between(-4.0f, 4.0f);
                PoolTile *tile = &l13_water_grids[vars->tile];
                pool_splash(tile, 1, 1, x, tile->y + y, 1.0f, -0.05f);
            }
            break;
        }
    }
    if (vars->tile >= 0) {
        half = 0.0f;
        (l13_water_grids + vars->tile)->z = moby->pos.z; /* KEPT: [vars->tile] adds the other way round */
        if (check_scaled_vector_bsphere(moby, 48.0f) != -1) {
            half = 1.0f;
        }
        if (half == 0.0f) {
            l13_water_grids[vars->tile].blocks = 0;
        } else {
            l13_water_grids[vars->tile].blocks = gemlik_pool_tile_visible_subtiles[vars->tile];
        }
        if (vars->tile == 0) {
            pool_flush(l13_water_grids, GEMLIK_WATER_TILES);
            add_late_draw_callback(render_level13_water_grids, moby);
        }
        if (vars->tile == gemlik_pool_override_tile_index) {
            l13_water_grids[vars->tile].blocks = gemlik_pool_override_blocks;
            gemlik_pool_tile_visible_subtiles[vars->tile] = gemlik_pool_override_blocks;
        }
    }
}

/* Draws all the water of the level. */
void render_level13_water_grids(void) {
    render_water_grids(l13_water_grids, GEMLIK_WATER_TILES);
}

#define NEAR_ZERO(a) (absolute_float(a) < 0.1f)

/* Finds the eight tiles round a tile, by their places. The same as initialize_level07_water_grid_neighbors of Umbris,
   for the tiles of this level. */
void initialize_gemlik_pool_tile_neighbors(int number) {
    int i;
    PoolTile *first = &l13_water_grids[number];
    first->neighbor[POOL_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_ROW_AFTER] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_COLUMN_AFTER] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_ROW_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_COLUMN_BEFORE] = POOL_NO_NEIGHBOR;
    first->neighbor[POOL_CORNER_AFTER] = POOL_NO_NEIGHBOR;
    for (i = 0; i < GEMLIK_WATER_TILES; i++) {
        PoolTile *tiles = l13_water_grids;
        if (number != i) {
            PoolTile *tile = &tiles[number];
            float x = tile->x - tiles[i].x;
            float y = tile->y - tiles[i].y;
            if (NEAR_ZERO(x)) {
                if (NEAR_ZERO(y - WATER_TILE_SIZE)) {
                    tile->neighbor[POOL_ROW_BEFORE] = i;
                }
                if (NEAR_ZERO(y + WATER_TILE_SIZE)) {
                    tile->neighbor[POOL_ROW_AFTER] = i;
                }
            } else if (NEAR_ZERO(y)) {
                if (NEAR_ZERO(x - WATER_TILE_SIZE)) {
                    tile->neighbor[POOL_COLUMN_BEFORE] = i;
                }
                if (NEAR_ZERO(x + WATER_TILE_SIZE)) {
                    tile->neighbor[POOL_COLUMN_AFTER] = i;
                }
            } else {
                if (NEAR_ZERO(x + WATER_TILE_SIZE)) {
                    if (NEAR_ZERO(y - WATER_TILE_SIZE)) {
                        tile->neighbor[POOL_CORNER_ROW_BEFORE] = i;
                    }
                    if (NEAR_ZERO(y + WATER_TILE_SIZE)) {
                        tile->neighbor[POOL_CORNER_AFTER] = i;
                    }
                } else if (NEAR_ZERO(x - WATER_TILE_SIZE)) {
                    if (NEAR_ZERO(y - WATER_TILE_SIZE)) {
                        tile->neighbor[POOL_CORNER_BEFORE] = i;
                    }
                    if (NEAR_ZERO(y + WATER_TILE_SIZE)) {
                        tile->neighbor[POOL_CORNER_COLUMN_BEFORE] = i;
                    }
                }
            }
        }
    }
}

/* ---- The lift ---- */

/* The lift between the upper and the lower part of the base */
typedef struct LiftVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    f32 top; /* 0x60 */
    f32 bottom; /* 0x64 */
    f32 speed; /* 0x68 per frame, below 0 down */
    s32 sound; /* 0x6C -1 none */
    union {
        f32 f;
        s32 i;
    } camera_blend; /* 0x70 1: the camera is at its place on the lift. KEPT: a union, it is set to 0 as an int */
    f32 camera_blend_speed; /* 0x74 */
    f32 glow_angle; /* 0x78 */
    f32 angle; /* 0x7C how it stands at the top, in degrees; it turns by 180 on its way */
    s32 unk_80; /* 0x80 51 (data); nothing reads it */
    s32 timer; /* 0x84 after the ride, until the hero can move */
} LiftVars;

/* Moby.state of the lift. Moby.command is the one that comes after LIFT_TAKES_CAMERA; later 1 when it carries the
   hero, 0 when it comes for them. */
enum LiftState {
    LIFT_STARTS = 0,
    LIFT_TAKES_CAMERA = 1,
    LIFT_GOES_UP = 2,
    LIFT_GOES_DOWN = 3,
    LIFT_AT_TOP = 4,
    LIFT_AT_BOTTOM = 5,
    LIFT_ARRIVED_AT_TOP = 6, /* until the hero has left it */
    LIFT_ARRIVED_AT_BOTTOM = 7
};

/* Moby.command of the lift: while it takes the camera, the state that comes next; then one of these. */
#define LIFT_WITHOUT_HERO 0
#define LIFT_WITH_HERO 1

extern void compute_lift_mount_transform(Moby *moby, float *pos, float *rot);

/* Update of the lift. It takes the hero to its other end when they stand in its middle, with a camera of
   its own, and comes by itself when the hero is 5 to 32 m away on the floor of the other end. It turns over by 180
   degrees (rot.y) on the way, and the camera with it. */
void Lift1270Update(Moby *moby) {
    LiftVars *vars = (LiftVars *)moby->pvars;
    float step[4];
    float old_rot[4];
    float camera_pos[4];
    float camera_rot[4];
    float blend_rot[4];

    FastVecScale(step, &moby->pos, -1.0f);
    qcopy(old_rot, &moby->rot);
    moby->rot.y = FastAddRots((1.0f - (moby->pos.z - vars->bottom) / (vars->top - vars->bottom)) * DEG(180),
                              vars->angle * DEG_TO_RAD);
    switch (moby->state) {
        case LIFT_STARTS:
            vars->glow_angle = random_angle_radians();
            vars->sound = -1;
            vars->timer = 0;
            moby->state = LIFT_AT_TOP;
            break;
        case LIFT_TAKES_CAMERA: {
            float old_blend = vars->camera_blend.f;
            ApproachWithVelocity(&vars->camera_blend.f, 1.0f, &vars->camera_blend_speed, g_frame_time_sq * 4.0f,
                                 g_frame_time_sq * 4.0f, g_frame_time * 4.0f);
            if (vars->camera_blend.f < 1.0f) {
                /* What is left of the way, as a part of what was left in the last frame. */
                float left = (1.0f - vars->camera_blend.f) / (1.0f - old_blend);
                CameraSystem *camera;
                compute_lift_mount_transform(moby, camera_rot, blend_rot);
                FastVecSub(camera_pos, gemlik_camera_pos, camera_rot);
                camera = (CameraSystem *)(gemlik_camera_pos - 320);
                FastVecScale(camera_pos, camera_pos, left);
                FastVecAdd(camera_rot, camera_rot, camera_pos);
                blend_rot[1] = FastAddRots(FastSubRots(camera->rot.f[1], blend_rot[1]) * left, blend_rot[1]);
                blend_rot[2] = FastAddRots(FastSubRots(camera->rot.f[2], blend_rot[2]) * left, blend_rot[2]);
                set_camera_position(camera_rot);
                set_camera_rotation(blend_rot);
            } else {
                unsigned char next = moby->command;
                moby->command = LIFT_WITH_HERO;
                moby->state = next;
            }
            break;
        }
        case LIFT_GOES_UP:
        case LIFT_GOES_DOWN: {
            float target;
            if (!voice_is_playing(moby, vars->sound)) {
                vars->sound = Moby_PlaySound(0, VOICE_LOOPS, moby);
            }
            if (moby->command != LIFT_WITHOUT_HERO) {
                compute_lift_mount_transform(moby, camera_pos, camera_rot);
                set_camera_position(camera_pos);
                set_camera_rotation(camera_rot);
            }
            if (moby->state == LIFT_GOES_UP) {
                target = vars->top;
            } else {
                target = vars->bottom;
            }
            ApproachWithVelocity(&moby->pos.z, target, &vars->speed, g_frame_time_sq * 8.0f, g_frame_time_sq * 8.0f,
                                 g_frame_time * 40.0f);
            if (absolute_float(moby->pos.z - target) == 0.0f) {
                vars->timer = scale_ticks(70);
                if (moby->state == LIFT_GOES_UP) {
                    moby->state = LIFT_ARRIVED_AT_TOP;
                } else {
                    moby->state = LIFT_ARRIVED_AT_BOTTOM;
                }
                if (moby->command != LIFT_WITHOUT_HERO) {
                    pose_camera_end(2);
                }
            }
            break;
        }
        case LIFT_ARRIVED_AT_TOP:
        case LIFT_ARRIVED_AT_BOTTOM:
            if (vars->timer != 0 && fast_dec_timer(&vars->timer)) {
                HeroEnterMoveState(HERO_STATE_IDLE, 0);
            }
            if (voice_is_playing(moby, vars->sound)) {
                Sound_StopSlot(vars->sound);
                vars->sound = -1;
            }
            if (g_hero.ground_moby != moby) {
                if (moby->state == LIFT_ARRIVED_AT_BOTTOM) {
                    moby->state = LIFT_AT_BOTTOM;
                } else {
                    moby->state = LIFT_AT_TOP;
                }
            }
            break;
        case LIFT_AT_TOP:
        case LIFT_AT_BOTTOM: {
            int glow;
            Hero *hero;
            vars->glow_angle = FastAddRots(vars->glow_angle, g_frame_time * DEG(360));
            glow = truncate_float_to_s32((FastSin(vars->glow_angle) * 4.0f - 3.0f) * 128.0f);
            if (glow > 128) {
                glow = 128;
            } else if (glow < 32) {
                glow = 32;
            }
            moby->glow_color = 0x80000000 | (glow << 16) | (glow << 8) | glow;
            hero = &g_hero;
            if (hero->ground_moby == moby && hero->air_frames.s == 0 &&
                vec_distance_xy(&hero->motion.pos, &moby->pos) < 0.5f) {
                moby->glow_color = 0x80208020; /* green */
                if (moby->state == LIFT_AT_BOTTOM) {
                    moby->command = LIFT_GOES_UP;
                } else {
                    moby->command = LIFT_GOES_DOWN;
                }
                moby->state = LIFT_TAKES_CAMERA;
                HeroEnterMoveState(HERO_STATE_STAND_STILL, 1);
                pose_camera_start(gemlik_camera_pos, gemlik_camera_pos + 16, 1, 0, 0);
                vars->camera_blend.i = 0;
            } else if (moby->state == LIFT_AT_TOP) {
                float distance = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                float height = absolute_float(g_hero.ground_z.f - vars->bottom);
                if (height < 2.0f && distance < 32.0f && distance > 5.0f) {
                    moby->command = LIFT_WITHOUT_HERO;
                    moby->state = LIFT_GOES_DOWN;
                    vars->speed = -(g_frame_time * 5.0f);
                }
            } else if (moby->state == LIFT_AT_BOTTOM) {
                float distance = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                float height = absolute_float(g_hero.ground_z.f - vars->top);
                if (height < 2.0f && distance < 32.0f && distance > 5.0f) {
                    moby->command = LIFT_WITHOUT_HERO;
                    moby->state = LIFT_GOES_UP;
                    vars->speed = g_frame_time * 5.0f;
                }
            }
            break;
        }
    }
    FastVecAdd(step, step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
}

/* Gives the place of the camera on the lift: 2.25 m to one side of its middle, 1.5 m up, turned to the hero. On the way
   down it is on the other side than on the way up. */
void compute_lift_mount_transform(Moby *moby, float *pos, float *rot) {
    float side, radius;
    clear_vector(rot);
    radius = 2.25f;
    if ((moby->command >= LIFT_GOES_UP && (moby->command & 1)) || (moby->state >= LIFT_GOES_UP && (moby->state & 1))) {
        side = -DEG(90);
        rot[0] = moby->rot.y;
    } else {
        side = DEG(90);
        rot[0] = -moby->rot.y;
    }
    pos[0] = FastCos(side) * radius;
    pos[1] = FastSin(side) * radius;
    pos[2] = 1.5f;
    transform_vector_by_basis(pos, pos, &moby->rot_row0);
    FastVecAdd(pos, pos, &moby->pos);
    rot[2] = fast_atan2(g_hero.motion.body_center.f[0] - pos[0], g_hero.motion.body_center.f[1] - pos[1]);
}

/* ---- Groups of enemies ---- */

/* Counts the mobys of a group that are still there. Those that the Suck Cannon has taken do not count, nor those in
   `except_state`; -1 takes all states. */
int count_live_mobys_in_list(int group, int except_state) {
    short *list = gemlik_moby_groups[group];
    short *entry;
    int count = 0;
    if (list == 0) {
        return 0;
    }
    entry = list;
    do {
        int id = *entry & 0x7FFF; /* bit 15 marks the last one */
        /* KEPT: &gemlik_mobys[id] adds the other way round. */
        Moby *moby = (Moby *)((id << 8) + (int)gemlik_mobys);
        if ((s8)moby->state >= 0) {
            SuckRecord *record = get_moby_suck_cannon_record(moby);
            if (record == 0 || record->state < SUCK_STORED) {
                if (except_state == -1 || gemlik_mobys[id].state != except_state) {
                    count++;
                }
            }
        }
    } while (*entry++ >= 0);
    return count;
}

/* A moby that sets its own state when groups of enemies are beaten */
typedef struct GroupClearedVars {
    s32 groups[8]; /* 0x00 -1 none */
    s32 state; /* 0x20 -1 leaves it as it is */
    s32 command; /* 0x24 the same */
    s32 cuboid; /* 0x28 the hero must be in here too, -1 anywhere */
} GroupClearedVars;

/* Update of that moby: once all the groups are beaten, the hero does not fly and is in its cuboid, it sets its own
   state and command. A state relay (moby_state_relay_update) watches it and passes that on. */
void GroupClearedSetState(Moby *moby) {
    GroupClearedVars *vars = (GroupClearedVars *)moby->pvars;
    int *group = vars->groups;
    int i;

    for (i = 0; i < 8; i++) {
        /* BUG: `group` stays at the first -1, so groups after a -1 are not looked at. The one of the level has its
           -1 at the end (data). */
        if (*group != -1) {
            if (count_live_mobys_in_list(*group, -1) != 0) {
                return;
            }
            group++;
        }
    }
    if (g_hero.ship_moby != 0 && g_hero.state.current == HERO_STATE_RIDE) {
        return;
    }
    if (vars->cuboid != -1 && is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid) == 0) {
        return;
    }
    if (vars->state != -1) {
        moby->state = vars->state;
    }
    if (vars->command == -1) {
        return;
    }
    moby->command = vars->command;
}
