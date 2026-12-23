/* Drek's Fleet (level 17): the second half of the robot dogs (their update is in fighter_jet_and_turrets.c), the
   shuttle between the launch bay and the observation deck, the hints and skill points of the level, two beams of light
   far away behind the ships, the Blarg ships and two sorts of scenery that breaks.

   In this file, in order:
     Robot dogs: update_robot_dog_hit_reaction_and_target_detection
     Waving surfaces: draw_moby_radial_ripple_mesh_pair
     Shuttle: shuttle_1448_update
     Hints and skill points: fleet_watcher_update
     Sparks of the Infobot: infobot_sparks_update_l17
     Beams far away: draw_far_beam
     Blarg ships: blarg_ship_1843_update
     Scenery that breaks: shattering_prop_update_l17
     Meshes that mirror: compute_reflection_sphere_map_uvs */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/records.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/help_message_removal.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_update_ledge_grab.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/ship_pickup_and_rocket.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "asm_functions/shared_levels.h"
#include "data/level_17.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_ground_collision.h"
#include "structs/small_records.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "asm_functions/level_08.h"
#include "overlays/l17_fleet/hero_idle_and_items.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/game_mode.h"
#include "enums/hero_state.h"
#include "structs/pad.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/help.h"
#include "structs/hit_response.h"
#include "structs/path.h"
#include "structs/world_quad.h"
#include "pvars/ripple.h"
#include "pvars/blarg_ship.h"
#include "pvars/fleet.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"
#include "overlays/shared/frame_counts.h"

extern Hero g_hero;
extern char level_moby_killed[];
extern int pad0_pressed;

#define HERO ((Hero *)VIA_BASE(g_hero))
/* A place with a direction that the level gives */
#define PLACE(number) (&((LevelCuboid *)fleet_cuboids)[number])
#define PATH(number) (((LevelPath **)fleet_paths)[number])

extern char hero_globals_base[];
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

extern int truncate_float_to_s32(float);

/* ---- Robot dogs ---- */

/* Looks for hits and for the hero, for one frame of a robot dog. Any hit kills it: it is thrown away, or towards
   its home if a beam did it. RobotDogVars.sight stays as it was while there is nothing to aim at or the target is
   far away.
   hidden is not 0 while the dog is not there: then it does not look. */
void update_robot_dog_hit_reaction_and_target_detection(Moby *moby, int hidden) {
    RobotDogVars *vars;
    HitMessage *hit;
    float push[4];
    int result;
    float damage;
    float yaw;
    int is_clear;
    float angle;
    float target_yaw;

    vars = (RobotDogVars *)moby->pvars;
    if (moby->state == DOG_STARTS) {
        return;
    }
    if (vars->info.taunter != 0) {
        vars->taunted_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    update_float_countdown(&vars->taunted_timer);
    damage = 0;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info.health, 0, &result, &damage, 0, 4);
    if (result != HIT_RESULT_NONE && moby->state != DOG_THROWN) {
        vars->info.health -= damage;
        vars->knockback.gravity = g_frame_time_sq * 42.0f;
        vars->knockback.drag = g_frame_time_sq * 24.0f;
        vars->knockback.unk_3D = 0;
        vars->knockback.flags = 9;
        vars->knockback.rise_speed = g_frame_time * 15.7f;
        vars->knockback.speed = g_frame_time * 19.0f;
        vars->knockback.top_anim_time = -1.0f;
        vars->knockback.land_anim_time = -1.0f;
        *(VecQuad *)push = hit->push.q;
        split_hit_push(push, &yaw, &vars->knockback.speed, &vars->knockback.rise_speed);
        if (hit != 0 && hit->source != 0 && ((Moby *)hit->source)->oclass == MOBY_CLASS_FLEET_BEAM) {
            yaw = fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y);
        }
        InitKnockback(moby, &vars->knockback, yaw, 11, 1, 0);
        moby->state = DOG_THROWN;
        vars->fade.color[0] = 240;
        StartColorFade(moby, &vars->fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (hidden != 0) {
        return;
    }
    if (FindNearestEligibleMoby(128.0f, (char *)moby, &vars->target, 0, 0, 0, 0) == LOCK_NONE) {
        return;
    }
    if (fast_vec_dist(&moby->pos, &vars->target.body_point) < 64.0f) {
        target_yaw = fast_atan2(vars->target.pos.f[0] - moby->pos.x, vars->target.pos.f[1] - moby->pos.y);
        angle = FastDiffRots(moby->rot.z, target_yaw);
        qcopy(push, &moby->pos);
        push[2] += 1.0f;
        is_clear = coll_line(push, &g_hero.motion.body_center, COLL_NO_SHAPES, 0, 0) == 0;
        vars->sight = is_clear;
        if (angle < DEG(60)) {
            vars->sight = is_clear << 1;
        }
    }
}

/* One step of a dog that runs to target. Gives 1 when it is there. */
int move_robot_dog_toward_position(Moby *moby, float *target, float speed) {
    RobotDogVars *vars;
    float *yaw = &moby->rot.z;
    float target_yaw;
    float accel;
    float step[3];
    vars = (RobotDogVars *)moby->pvars;
    target_yaw = fast_atan2(target[0] - moby->pos.x, target[1] - moby->pos.y);
    accel = g_frame_time_sq * DEG(720);
    SteerAngleWithVelocity(yaw, target_yaw, &vars->turn_velocity, accel, accel, g_frame_time * DEG(420));
    ApproachValue(&vars->speed, speed, g_frame_time_sq * 13.0f);
    step[0] = FastCos(moby->rot.z) * vars->speed;
    step[1] = FastSin(moby->rot.z) * vars->speed;
    step[2] = -(g_frame_time * 0.5f);
    MoveMobyWithCollision((int)moby, (int)step, 0.5f, 0.5f, 0.0f, 0);
    return vec_distance_xy(&moby->pos, target) < 0.2f;
}

/* The Suck Cannon pulls at a robot dog: the first of its SuckHooks. The dog hangs in the cannon as long as that
   works, and when the cannon lets go it is on guard again. The hooks for storing and firing it have the same code but
   call store_moby_in_suck_cannon and launch_suck_cannon_projectile, so the project counts the three as one function.
   KEPT: the last two arguments are not in SuckHooks.pull; the game leaves these registers alone here and passes
   them on. */
int robot_dog_suck_take(Moby *moby, void *muzzle, void *cannon, float height) {
    int state = process_moby_suck_cannon_suction(moby, muzzle, cannon, height);
    if (state) {
        moby->state = DOG_IN_CANNON;
    } else if (moby->state == DOG_IN_CANNON) {
        moby->state = DOG_GREETS;
        if (moby->next_seq != DOG_ANIM_GREET) {
            int ticks = scale_ticks(10);
            MobyBlendAnimation(moby, DOG_ANIM_GREET, 0, ticks);
        }
    }
    return state;
}

/* The Suck Cannon drops a dog that it holds: the fourth of its SuckHooks. The dog falls in DOG_IN_CANNON and gets
   up by itself. */
int robot_dog_suck_cancel(Moby *moby) {
    int result = cancel_suck_cannon_suction(moby);
    moby->state = DOG_IN_CANNON;
    return result;
}
extern float g_frame_scale_sq MACRO_ADDR;

/* Turns the head of a dog to the hero, as far as the neck allows. */
void update_robot_dog_aim_joint(Moby *moby) {
    RobotDogVars *vars = (RobotDogVars *)moby->pvars;
    float accel = 0.02f;
    float speed = 0.3f;
    float neck[4];
    float way[4];
    float yaw;
    float pitch;
    qcopy(neck, &moby->pos);
    neck[2] += 0.5f;
    FastVecSub(way, &g_hero.motion.body_center, neck);
    yaw = FastSubRots(fast_atan2(way[0], way[1]), moby->rot.z);
    pitch = -fast_atan2(vector_length_xy(way), way[2]);
    if (yaw > DEG(60)) {
        yaw = DEG(60);
    } else if (yaw < -DEG(60)) {
        yaw = -DEG(60);
    }
    if (pitch > DEG(30)) {
        pitch = DEG(30);
    } else if (pitch < -DEG(30)) {
        pitch = -DEG(30);
    }
    vars->head.pitch = pitch;
    vars->head.yaw = yaw;
    update_joint_turn(moby, &vars->head, 0, accel * g_frame_scale_sq, speed * g_frame_scale_sq);
}

extern void draw_robot_dog_lights(Moby *);
extern int fleet_frame_count MACRO_ADDR;

/* Lets the lights of a dog pulse and has them drawn: green when it is calm, red when it is alert or angry, and faster
   the angrier it is. In the Suck Cannon the colour stays as it was, and the lights are not drawn. */
void update_robot_dog_glow_effects(Moby *moby) {
    RobotDogVars *vars;
    enum { NO_PULSE = -1, CALM = 0, ALERT = 1, ANGRY = 2 };
    int period;
    int alpha;
    int mood;
    int i;
    int red_change, green_change, blue_change;
    int red, green, blue;
    float pulse;
    int colour;

    /* The same values for every state. */
    if (moby->state < DOG_THROWN + 1) {
        period = 170;
        red = 50;
        green = 180;
        blue = 20;
    } else {
        period = 170;
        red = 50;
        green = 180;
        blue = 20;
    }
    vars = (RobotDogVars *)moby->pvars;
    period = scale_ticks(period);
    alpha = 128;
    mood = CALM;
    switch (moby->state) {
        case DOG_FALLS:
        case DOG_WATCHES:
        case DOG_GREETS:
            mood = ALERT;
            break;
        case DOG_THREATENS:
        case DOG_GETS_READY:
        case DOG_RUNS:
        case DOG_BITES:
        case DOG_GOES_HOME:
        case DOG_STATE_13:
        case DOG_STATE_14:
        case DOG_THROWN:
            mood = ANGRY;
            break;
        case DOG_IN_CANNON:
            mood = NO_PULSE;
            break;
    }
    if (mood >= CALM) {
        if (mood == ANGRY) {
            period = scale_ticks(50);
        } else if (mood == ALERT) {
            period = scale_ticks(90);
        }
        pulse = FastSin(((float)(fleet_frame_count % period) / IntToFloat(period)) * 2.0f * DEG(180) + -DEG(180));
        red_change = truncate_float_to_s32(pulse * 20.0f);
        green_change = truncate_float_to_s32(pulse * 70.0f);
        blue_change = truncate_float_to_s32(pulse * 10.0f);
        red += red_change;
        green += green_change;
        blue += blue_change;
        if (red > 255) {
            red = 255;
        }
        if (green > 255) {
            green = 255;
        }
        if (mood == ANGRY) {
            colour = (alpha << 24) | (blue << 16) | ((red / 2) << 8) | green;
        } else if (mood != CALM) {
            colour = (alpha << 24) | (blue << 16) | ((red / 2) << 8) | green;
        } else {
            colour = (alpha << 24) | (blue << 16) | (green << 8) | red;
        }
        moby->glow_color = FastTweenColor(moby->glow_color, colour, 0.1f);
        for (i = 0; i < 3; i++) {
            moby_point_position(moby, i + 1, &vars->glow_pos[i]);
        }
        AddDrawCallback(draw_robot_dog_lights, moby);
    }
}

/* Draws the three lights of a dog. */
void draw_robot_dog_lights(Moby *moby) {
    int colour = (moby->glow_color & 0xFFFFFF) | 0x30000000;
    char *pos = (char *)((RobotDogVars *)moby->pvars)->glow_pos;
    int i;
    for (i = 2; i >= 0; i--) {
        draw_glow_facing_camera(pos, colour, 0.2f, 0.08f);
        pos += 16;
    }
}

/* ---- Waving surfaces ---- */

extern short ripple_pair_vertex_counts;
extern short ripple_pair_world_vertex_tables;
extern short ripple_pair_scrolled_uv_tables;
extern short ripple_pair_colour_tables;
extern int ripple_pair_template_vertex_tables SDATA(ripple_pair_template_vertex_tables);
extern short ripple_pair_template_uv_tables;
extern int ripple_pair_alpha_1_fix SDATA(ripple_pair_alpha_1_fix);
extern int ripple_pair_effect_texture_id SDATA(ripple_pair_effect_texture_id);
extern int ripple_pair_vertex_alpha SDATA(ripple_pair_vertex_alpha);
extern float fleet_ripple_pair_wavelength SDATA(fleet_ripple_pair_wavelength);
extern float fleet_ripple_pair_wave_period SDATA(fleet_ripple_pair_wave_period);
extern float fleet_ripple_pair_wave_height SDATA(fleet_ripple_pair_wave_height);
extern float fleet_ripple_pair_uv_scroll_speed SDATA(fleet_ripple_pair_uv_scroll_speed);

/* Three surfaces that wave like water, each with two layers of a picture that slide over it. Nothing in the level was
   found that uses them; Quartu (level 15) has the same code. */

typedef struct LayerSpeeds {
    LayerSpeed layer[2];
} LayerSpeeds;
extern LayerSpeeds ripple_pair_uv_scroll_factors;

/* The tables of the meshes hold addresses and counts. KEPT: `short` gives the right way to read them. */
#define TABLE(symbol) ((int *)&symbol)

/* Draws a waving surface made of two meshes. The waves go round in rings from the middle. */
void draw_moby_radial_ripple_mesh_pair(char *moby) {
    Moby *self = (Moby *)moby;
    RippleVars *vars = (RippleVars *)self->pvars;
    float slide;
    int red, green, blue;
    int colour;
    int layer, vertex, mesh, uv, drawn;

    slide = IntToFloat(fleet_frame_count) * (fleet_ripple_pair_uv_scroll_speed * g_frame_time);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(ripple_pair_effect_texture_id));
    VU1_addGSregister(GS_REG_ALPHA, ((long)ripple_pair_alpha_1_fix << 32) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    vars->old_phase = vars->phase;
    vars->phase =
        FastAddRots(vars->phase, 360.0f / scale_frames(fleet_ripple_pair_wave_period) * DEG_TO_RAD * g_frame_time);
    get_moby_color(moby, &red, &green, &blue);
    colour = (ripple_pair_vertex_alpha << 24) | (blue << 16) | (green << 8) | red;
    for (mesh = 0; mesh < 2; mesh++) {
        for (vertex = 0; vertex < TABLE(ripple_pair_vertex_counts)[mesh]; vertex++) {
            int *rest_mesh = &ripple_pair_template_vertex_tables + mesh;
            float *rest = (float *)(*rest_mesh + vertex * 12);
            float lift =
                fleet_ripple_pair_wave_height *
                FastSin(FastAddRots(FastNormalizeAngle(fast_fmod(square_root(rest[0] * rest[0] + rest[1] * rest[1]),
                                                                 fleet_ripple_pair_wavelength) *
                                                       DEG(360) / fleet_ripple_pair_wavelength),
                                    vars->phase));
            *(float *)(vertex * 12 + TABLE(ripple_pair_world_vertex_tables)[mesh]) = rest[0] + self->pos.x;
            *(float *)(vertex * 12 + TABLE(ripple_pair_world_vertex_tables)[mesh] + 4) = rest[1] + self->pos.y;
            *(float *)(vertex * 12 + TABLE(ripple_pair_world_vertex_tables)[mesh] + 8) = rest[2] + self->pos.z + lift;
            *(int *)(vertex * 4 + TABLE(ripple_pair_colour_tables)[mesh]) = colour;
        }
    }
    for (layer = 0; layer < 2; layer++) {
        for (mesh = 0; mesh < 2; mesh++) {
            for (uv = 0; uv < TABLE(ripple_pair_vertex_counts)[mesh]; uv++) {
                LayerSpeeds speeds = ripple_pair_uv_scroll_factors;
                *(float *)(uv * 8 + TABLE(ripple_pair_scrolled_uv_tables)[mesh]) =
                    *(float *)(uv * 8 + TABLE(ripple_pair_template_uv_tables)[mesh]) +
                    fast_fmod(slide * speeds.layer[layer].v[0], 1.0f);
                *(float *)(uv * 8 + TABLE(ripple_pair_scrolled_uv_tables)[mesh] + 4) =
                    *(float *)(uv * 8 + TABLE(ripple_pair_template_uv_tables)[mesh] + 4) +
                    fast_fmod(slide * speeds.layer[layer].v[1], 1.0f);
            }
        }
        queue_strip_vu_state();
        for (drawn = 0; drawn < 2; drawn++) {
            draw_env_overlay_mesh(
                TABLE(ripple_pair_vertex_counts)[drawn], TABLE(ripple_pair_world_vertex_tables)[drawn],
                TABLE(ripple_pair_colour_tables)[drawn], (void *)TABLE(ripple_pair_scrolled_uv_tables)[drawn], 1);
        }
    }
}
extern Vec3f ring_ripple_template_vertices[];
extern Vec3f ring_ripple_world_vertices[];
extern int ring_ripple_colours[];
extern float ring_ripple_template_uvs[][2];
extern float ring_ripple_scrolled_uvs[][2];
extern int ring_ripple_vertex_counts[1] SDATA(ring_ripple_vertex_counts);
extern int ring_ripple_world_vertex_tables[1] SDATA(ring_ripple_world_vertex_tables);
extern int ring_ripple_scrolled_uv_tables[1] SDATA(ring_ripple_scrolled_uv_tables);
extern int ring_ripple_colour_tables[1] SDATA(ring_ripple_colour_tables);
extern int ring_ripple_alpha_1_fix SDATA(ring_ripple_alpha_1_fix);
extern int ring_ripple_effect_texture_id SDATA(ring_ripple_effect_texture_id);
extern int ring_ripple_vertex_alpha SDATA(ring_ripple_vertex_alpha);
extern float ring_ripple_wavelength SDATA(ring_ripple_wavelength);
extern float ring_ripple_wave_seconds SDATA(ring_ripple_wave_seconds);
extern float ring_ripple_wave_height SDATA(ring_ripple_wave_height);
extern float ring_ripple_uv_scroll_speed SDATA(ring_ripple_uv_scroll_speed);
extern LayerSpeeds ring_ripple_uv_scroll_factors;

/* As draw_moby_radial_ripple_mesh_pair, with one mesh of 89 points. */
void draw_ripple_ring(Moby *moby) {
    RippleVars *vars = ((RippleVars *)moby->pvars);
    LayerSpeeds speeds;
    float slide;
    int red, green, blue;
    int colour;
    int vertex, layer, uv, mesh;

    slide = IntToFloat(fleet_frame_count) * (ring_ripple_uv_scroll_speed * g_frame_time);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(ring_ripple_effect_texture_id));
    VU1_addGSregister(GS_REG_ALPHA, ((long)ring_ripple_alpha_1_fix << 32) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    vars->old_phase = vars->phase;
    vars->phase = FastAddRots(vars->phase, 360.0f / scale_frames(ring_ripple_wave_seconds) * DEG_TO_RAD * g_frame_time);
    get_moby_color(moby, &red, &green, &blue);
    colour = (ring_ripple_vertex_alpha << 24) | (blue << 16) | (green << 8) | red;
    for (vertex = 0; vertex < ring_ripple_vertex_counts[0]; vertex++) {
        Vec3f *rest = &ring_ripple_template_vertices[vertex];
        float lift =
            ring_ripple_wave_height *
            FastSin(FastAddRots(FastNormalizeAngle(fast_fmod(square_root(rest->x * rest->x + rest->y * rest->y),
                                                             ring_ripple_wavelength) *
                                                   DEG(360) / ring_ripple_wavelength),
                                vars->phase));
        ring_ripple_world_vertices[vertex].x = rest->x + moby->pos.x;
        ring_ripple_world_vertices[vertex].y = rest->y + moby->pos.y;
        ring_ripple_world_vertices[vertex].z = rest->z + moby->pos.z + lift;
        ring_ripple_colours[vertex] = colour;
    }
    for (layer = 0; layer < 2; layer++) {
        for (uv = 0; uv < ring_ripple_vertex_counts[0]; uv++) {
            speeds = ring_ripple_uv_scroll_factors;
            ring_ripple_scrolled_uvs[uv][0] =
                ring_ripple_template_uvs[uv][0] + fast_fmod(slide * speeds.layer[layer].v[0], 1.0f);
            ring_ripple_scrolled_uvs[uv][1] =
                ring_ripple_template_uvs[uv][1] + fast_fmod(slide * speeds.layer[layer].v[1], 1.0f);
        }
        queue_strip_vu_state();
        for (mesh = 0; mesh < 1; mesh++) {
            draw_env_overlay_mesh(ring_ripple_vertex_counts[mesh], ring_ripple_world_vertex_tables[mesh],
                                  ring_ripple_colour_tables[mesh], (void *)ring_ripple_scrolled_uv_tables[mesh], 1);
        }
    }
}
extern float fleet_light_ring_world_vertices[];
extern float fleet_light_ring_template_vertices[];
extern int fleet_light_ring_colours[];
extern float fleet_light_ring_template_uvs[][2];
extern float fleet_light_ring_scrolled_uvs[][2];

extern UvScrollFactors fleet_light_ring_uv_scroll_factors;
extern int fleet_light_ring_vertex_counts[1] SDATA(fleet_light_ring_vertex_counts);
extern int fleet_light_ring_world_vertex_tables[1] SDATA(fleet_light_ring_world_vertex_tables);
extern int fleet_light_ring_scrolled_uv_tables[1] SDATA(fleet_light_ring_scrolled_uv_tables);
extern int fleet_light_ring_colour_tables[1] SDATA(fleet_light_ring_colour_tables);
extern int fleet_light_ring_alpha_1_fix SDATA(fleet_light_ring_alpha_1_fix);
extern int fleet_light_ring_effect_texture_id SDATA(fleet_light_ring_effect_texture_id);
extern int fleet_light_ring_vertex_alpha SDATA(fleet_light_ring_vertex_alpha);
extern float fleet_light_ring_wavelength SDATA(fleet_light_ring_wavelength);
extern float fleet_light_ring_wave_period SDATA(fleet_light_ring_wave_period);
extern float fleet_light_ring_wave_height SDATA(fleet_light_ring_wave_height);
extern float fleet_light_ring_uv_scroll_speed SDATA(fleet_light_ring_uv_scroll_speed);

/* As draw_moby_radial_ripple_mesh_pair, with one mesh of 45 points. */
void DrawLightRing(Moby *moby) {
    unsigned int vertex = 0;
    unsigned int offset = 0;
    RippleVars *vars = (RippleVars *)moby->pvars;
    unsigned int uv;
    int layer;
    int mesh;
    int colour;
    UvScrollFactors speeds;
    int red;
    int green;
    int blue;
    float slide;
    UvScrollFactors *v_speeds;
    float *world;
    slide = IntToFloat(fleet_frame_count) * (fleet_light_ring_uv_scroll_speed * g_frame_time);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(fleet_light_ring_effect_texture_id));
    VU1_addGSregister(GS_REG_ALPHA, ((long)fleet_light_ring_alpha_1_fix << 32) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    vars->old_phase = vars->phase;
    vars->phase =
        FastAddRots(vars->phase, 360.0f / scale_frames(fleet_light_ring_wave_period) * DEG_TO_RAD * g_frame_time);
    get_moby_color(moby, &red, &green, &blue);
    /* The second number of each layer: f[0] of it is f[1] of speeds. */
    v_speeds = (UvScrollFactors *)&speeds.f[1];
    colour = (fleet_light_ring_vertex_alpha << 24) | (blue << 16) | (green << 8) | red;
    world = fleet_light_ring_world_vertices;
    do {
        float *rest = &fleet_light_ring_template_vertices[vertex * 3];
        float x = rest[0];
        float y = rest[1];
        float distance = square_root(x * x + y * y);
        float in_wave = fast_fmod(distance, fleet_light_ring_wavelength);
        float angle = FastNormalizeAngle(in_wave * DEG(360) / fleet_light_ring_wavelength);
        float height = FastSin(FastAddRots(angle, vars->phase));
        world[0] = rest[0] + moby->pos.x;
        *(float *)((char *)fleet_light_ring_world_vertices + 4 + offset) = rest[1] + moby->pos.y;
        world[2] = rest[2] + moby->pos.z + fleet_light_ring_wave_height * height;
        fleet_light_ring_colours[vertex] = colour;
        vertex++;
        offset += 12;
        world += 3;
    } while (vertex < 45);
    for (layer = 0; layer < 2; layer++) {
        for (uv = 0; uv < 45; uv++) {
            speeds = fleet_light_ring_uv_scroll_factors;
            fleet_light_ring_scrolled_uvs[uv][0] =
                fleet_light_ring_template_uvs[uv][0] + fast_fmod(slide * speeds.f[layer * 2], 1.0f);
            fleet_light_ring_scrolled_uvs[uv][1] =
                fleet_light_ring_template_uvs[uv][1] + fast_fmod(slide * v_speeds->f[layer * 2], 1.0f);
        }
        queue_strip_vu_state();
        for (mesh = 0; mesh < 1; mesh++) {
            draw_env_overlay_mesh(fleet_light_ring_vertex_counts[mesh], fleet_light_ring_world_vertex_tables[mesh],
                                  fleet_light_ring_colour_tables[mesh],
                                  (void *)fleet_light_ring_scrolled_uv_tables[mesh], 1);
        }
    }
}

/* ---- Shuttle ---- */

extern unsigned char help_stats_base[] NOT_SDA;
extern int g_current_level_index MACRO_ADDR;
extern LevelState fleet_checkpoint_level_state;
extern int fleet_moby_killed[];
extern char *fleet_cuboids MACRO_ADDR;

extern float shuttle_scale_near SDATA(shuttle_scale_near);
extern float shuttle_scale_far SDATA(shuttle_scale_far);
extern int fleet_help_message_owner SDATA(fleet_help_message_owner);

/* The shuttle is at one of two stops: ShuttleVars.stop */
enum ShuttleStop { LAUNCH_BAY = 0, OBSERVATION_DECK = 1 };

/* Moby.state of the shuttle */
enum ShuttleState {
    SHUTTLE_STARTS = 0,
    SHUTTLE_WAITS = 1, /* for the hero to get on and press Triangle */
    SHUTTLE_FLIES = 2,
    SHUTTLE_LANDS = 3
};

/* Its animations */
enum ShuttleAnim { SHUTTLE_ANIM_FLY = 0, SHUTTLE_ANIM_WAIT = 2 };

/* ShuttleVars.question: which one it asks. The code has the last two of another shuttle. */
enum ShuttleQuestion {
    ASK_OBSERVATION_DECK = 0,
    ASK_LAUNCH_BAY = 1,
    ASK_ESCAPE = 2,
    ASK_INVENTOR = 3,
    ASK_LAUNCH_BAY_2 = 4
};

/* Variables of the shuttle. The level gives the paths and the places, one for each flight: 0 goes to the
   observation deck, 1 back to the launch bay. */
typedef struct ShuttleVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    s32 camera_path[2]; /* 0x60 where the camera flies */
    s32 look_path[2]; /* 0x68 where it looks */
    s32 ship_path[2]; /* 0x70 */
    s32 stops[2]; /* 0x78 places */
    s32 question; /* 0x80 ASK_* */
    s32 hero_place; /* 0x84 out of sight: the hero stands there during the flight */
    f32 turn; /* 0x88 at the end of a flight it turns round, up to 180 degrees */
    f32 turn_velocity; /* 0x8C */
    u8 pad_90[4];
    s32 stop; /* 0x94 where it is or flies to */
    s32 flight; /* 0x98 */
    f32 start_scale; /* 0x9C it is larger near the launch bay */
    f32 end_scale; /* 0xA0 */
    f32 progress; /* 0xA4 of the flight, 0 to 1 */
    s32 go; /* 0xA8 */
    s32 sound_played; /* 0xAC */
    s32 timer; /* 0xB0 frames since it landed; US and PAL v1.00 do not have it */
} ShuttleVars;

#define SHUTTLE_FLIGHT_FRAMES 900
#define HELP_SLOT_SHUTTLE 10

/* Whether the shuttle has been used, now or in an earlier visit: the level keeps its number with those of the mobys
   that are gone. */
#define SHUTTLE_KILLED_WORD(moby) \
    (*(int *)(level_moby_killed + (((short)(moby)->save_id >> 5) * 4 + (g_current_level_index << 8))))
#define SHUTTLE_WAS_USED(moby)                                              \
    (fleet_checkpoint_level_state.collected[(short)(moby)->save_id] != 0 || \
     (SHUTTLE_KILLED_WORD(moby) >> ((moby)->save_id & 0x1F)) & 1)

extern void update_shuttle_help_message();

/* Update of the shuttle that flies the hero to the other side of the fleet and back. It waits at the observation deck
   at first. After a flight it always goes to the stop that is nearer to the hero. */
void shuttle_1448_update(Moby *moby) {
    ShuttleVars *vars = ((ShuttleVars *)moby->pvars);
    float old_pos[4];
    float old_rot[4];
    float step[4];
    float pos[4];
    float rot[4];
    float camera_pos[4];
    int other;
    int flight;
    char *unused;
    struct Hero *hero;

    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    moby->scale = moby->pclass->scale * shuttle_scale_near;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    vars->timer += 1;
#endif
    switch (moby->state) {
        case SHUTTLE_STARTS:
            /* Without effect: the same three are set again below. */
            if (SHUTTLE_WAS_USED(moby)) {
                vars->stop = LAUNCH_BAY;
                vars->question = ASK_OBSERVATION_DECK;
                vars->flight = 0;
            }
            moby->update_dist = 255;
            moby->draw_dist = 128;
            moby->light = g_hero.moby->light;
            moby->state = SHUTTLE_WAITS;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
            vars->timer = 0;
#endif
            if (moby->next_seq != SHUTTLE_ANIM_WAIT) {
                MobyBlendAnimation(moby, SHUTTLE_ANIM_WAIT, 0, 0);
            }
            {
                int places = (int)fleet_cuboids;
                vars->stop = OBSERVATION_DECK;
                vars->flight = 1;
                vars->question = ASK_LAUNCH_BAY;
                *(VecQuad *)&moby->pos = *(VecQuad *)&((LevelCuboid *)((vars->stops[1] << 7) + places))->pos;
                *(VecQuad *)&moby->rot = *(VecQuad *)&((LevelCuboid *)((vars->stops[1] << 7) + places))->rot;
            }
            break;
        case SHUTTLE_WAITS:
            if (moby->next_seq == SHUTTLE_ANIM_WAIT && (moby->anim_flags & MOBY_ANIM_LOOPED) &&
                vars->sound_played == 0) {
                Moby_PlaySound(1, 0, moby);
                vars->sound_played = 0;
            }
            hero = &g_hero;
            if (hero->ground_moby == moby && hero->air_frames.s == 0
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                && scale_ticks(30) < vars->timer
#endif
            ) {
                update_shuttle_help_message(moby);
                if ((pad0_pressed & PAD_TRIANGLE) && fleet_help_message_owner == HELP_SLOT_SHUTTLE) {
                    int question = vars->question;
                    if (question >= 0) {
                        vars->go = 1;
                        switch (question) {
                            case ASK_OBSERVATION_DECK: {
                                float start = shuttle_scale_near;
                                float end = shuttle_scale_far;
                                vars->stop = OBSERVATION_DECK;
                                vars->start_scale = start;
                                vars->end_scale = end;
                                vars->flight = 0;
                                break;
                            }
                            case ASK_LAUNCH_BAY: {
                                float start = shuttle_scale_far;
                                float end = shuttle_scale_near;
                                vars->flight = question;
                                vars->start_scale = start;
                                vars->end_scale = end;
                                vars->stop = LAUNCH_BAY;
                                break;
                            }
                        }
                    }
                }
            }
            if (vars->go != 0) {
                vars->go = 0;
                remove_help_message_for_selector(HELP_SLOT_SHUTTLE);
                moby->state = SHUTTLE_FLIES;
                Moby_PlaySound(2, 0, moby);
                if (moby->next_seq != SHUTTLE_ANIM_FLY) {
                    MobyBlendAnimation(moby, SHUTTLE_ANIM_FLY, 0, 0);
                }
                FadeToBlack(scale_ticks(10));
                *(int *)&vars->turn = 0;
                flight = vars->flight;
                qcopy(camera_pos, &PATH(vars->camera_path[flight])->points[0]);
                qcopy(pos, &PATH(vars->look_path[flight])->points[0]);
                clear_vector(rot);
                rot[2] = fast_atan2(pos[0] - camera_pos[0], pos[1] - camera_pos[1]);
                rot[1] = -fast_atan2(vec_distance_xy(camera_pos, pos), pos[2] - camera_pos[2]);
                pose_camera_start(camera_pos, rot, 2, scale_ticks(300), 0);
                pose_camera_set_springs(0.001f, 1.0f, 1.0f, 0.001f, 1.0f, 1.0f);
                set_camera_position(camera_pos);
                set_camera_rotation(rot);
                place_hero(&PLACE(vars->hero_place)->pos, &PLACE(vars->hero_place)->rot, HERO_STATE_STAND_STILL, 0);
            } else if (SHUTTLE_WAS_USED(moby)) {
                float distance = vec_distance_xy(&g_hero.motion.pos, &PLACE(vars->stops[vars->stop])->pos);
                if (vec_distance_xy(&g_hero.motion.pos, &PLACE(vars->stops[vars->stop ^ 1])->pos) < distance) {
                    int places;
                    int offset;
                    other = vars->stop ^ 1;
                    vars->question ^= 1;
                    vars->flight ^= 1;
                    vars->stop = other;
                    places = (int)fleet_cuboids;
                    offset = vars->stops[other] << 7;
                    qcopy(&moby->pos, &((LevelCuboid *)(offset + places))->pos);
                    qcopy(&moby->rot, &((LevelCuboid *)(offset + places))->rot);
                    euler_rotation_basis(&moby->rot_row0, &moby->rot);
                    moby->scale = moby->pclass->scale;
                }
            }
            break;
        case SHUTTLE_FLIES:
            if (update_shuttle_travel_and_camera(moby, vars->flight)) {
                int offset;
                int places;
                moby->state = SHUTTLE_LANDS;
                *(int *)&vars->progress = 0;
                offset = vars->stops[vars->stop] << 7;
                places = (int)fleet_cuboids;
                qcopy(&moby->pos, &((LevelCuboid *)(offset + places))->pos);
                qcopy(&moby->rot, &((LevelCuboid *)(offset + places))->rot);
                euler_rotation_basis(&moby->rot_row0, &moby->rot);
                moby->scale = moby->pclass->scale;
                qcopy(pos, &moby->pos);
                vec_scale_to_length(camera_pos, &moby->rot_row0, -2.0f);
                FastVecAdd(camera_pos, camera_pos, &moby->rot_row2);
                FastVecAdd(pos, pos, camera_pos);
                clear_vector(rot);
                rot[2] = FastAddRots(moby->rot.z, DEG(180));
                place_hero(pos, rot, HERO_STATE_IDLE, 0);
                pose_camera_end(0);
                SHUTTLE_KILLED_WORD(moby) |= 1 << (moby->save_id & 0x1F);
                fleet_moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 0x1F);
            }
            break;
        case SHUTTLE_LANDS:
            moby->state = SHUTTLE_WAITS;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
            vars->timer = 0;
#endif
            if (moby->next_seq != SHUTTLE_ANIM_WAIT) {
                MobyBlendAnimation(moby, SHUTTLE_ANIM_WAIT, 0, scale_ticks(30));
            }
            Moby_PlaySound(0, 0, moby);
            vars->sound_played = 1;
            break;
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
}

/* Shows the question of the shuttle for the stop where it is. */
void update_shuttle_help_message(Moby *moby) {
    ShuttleVars *vars = (ShuttleVars *)moby->pvars;
    int stop = vars->stop;
    switch (stop) {
        case LAUNCH_BAY:
            vars->question = ASK_OBSERVATION_DECK;
            break;
        case OBSERVATION_DECK:
            vars->question = stop;
            break;
    }
    switch (vars->question) {
        case ASK_OBSERVATION_DECK:
            try_set_help_message(HELP_SLOT_SHUTTLE, TEXT_ASK_GO_TO_OBSERVATION_DECK);
            break;
        case ASK_LAUNCH_BAY:
        case ASK_LAUNCH_BAY_2:
            try_set_help_message(HELP_SLOT_SHUTTLE, TEXT_ASK_RETURN_TO_LAUNCH_BAY);
            break;
        case ASK_ESCAPE:
            try_set_help_message(HELP_SLOT_SHUTTLE, TEXT_ESCAPE_THE_SHIP);
            break;
        case ASK_INVENTOR:
            try_set_help_message(HELP_SLOT_SHUTTLE, TEXT_ASK_FLY_TO_INVENTOR);
            break;
    }
}

/* One frame of a flight: puts the shuttle and the camera on their paths and holds the hero in a place far above.
   The view goes a little ahead of the shuttle. Gives 1 when the flight is over. */
int update_shuttle_travel_and_camera(Moby *moby, int flight) {
    float camera_rot[4], camera_pos[4];
    ShuttleVars *vars = ((ShuttleVars *)moby->pvars);
    LevelPath *camera_path = PATH(vars->camera_path[flight]);
    LevelPath *look_path = PATH(vars->look_path[flight]);
    LevelPath *ship_path = PATH(vars->ship_path[flight]);
    float along, whole, camera_part, look_part, ship_part, yaw, accel;
    int camera_point, look_point, ship_point;

    ApproachValue(&vars->progress, 1.0f, 1.0f / (float)scale_ticks(SHUTTLE_FLIGHT_FRAMES));
    along = vars->progress * (float)(camera_path->count - 1);
    camera_point = truncate_float_to_s32(along);
    whole = (float)camera_point;
    camera_part = along - whole;
    look_part = vars->progress * 1.02f;
    if (look_part > 1.0f)
        look_part = 1.0f;
    along = look_part * (float)(look_path->count - 1);
    look_point = truncate_float_to_s32(along);
    look_part = along - (float)look_point;
    along = vars->progress * (float)(ship_path->count - 1);
    ship_part = along - whole;
    ship_point = truncate_float_to_s32(along);
    lerp_vector(camera_pos, &camera_path->points[camera_point], &camera_path->points[camera_point + 1], camera_part);
    lerp_vector(&moby->pos, &ship_path->points[ship_point], &ship_path->points[ship_point + 1], ship_part);
    set_camera_position(camera_pos);
    {
        LevelCuboid *place = PLACE(vars->hero_place);
        place_hero(&place->pos, &place->rot, HERO_STATE_STAND_STILL, 0);
    }
    if (ship_point > 0) {
        yaw = fast_atan2(ship_path->points[ship_point].x - ship_path->points[ship_point - 1].x,
                         ship_path->points[ship_point].y - ship_path->points[ship_point - 1].y);
        moby->rot.z =
            FastAddRots(FastSubRots(fast_atan2(ship_path->points[ship_point + 1].x - ship_path->points[ship_point].x,
                                               ship_path->points[ship_point + 1].y - ship_path->points[ship_point].y),
                                    yaw) *
                            ship_part,
                        yaw);
        yaw = -fast_atan2(vec_distance_xy(&ship_path->points[ship_point - 1], &ship_path->points[ship_point]),
                          ship_path->points[ship_point].z - ship_path->points[ship_point - 1].z);
        moby->rot.y = FastAddRots(
            FastSubRots(-fast_atan2(vec_distance_xy(&ship_path->points[ship_point], &ship_path->points[ship_point + 1]),
                                    ship_path->points[ship_point + 1].z - ship_path->points[ship_point].z),
                        yaw) *
                ship_part,
            yaw);
        moby->rot.y = moby->rot.y * FastCos(vars->turn);
        moby->rot.z = FastAddRots(moby->rot.z, vars->turn);
    } else {
        moby->rot.y = -fast_atan2(vec_distance_xy(&ship_path->points[0], &ship_path->points[1]),
                                  ship_path->points[1].z - ship_path->points[0].z);
        moby->rot.z = fast_atan2(ship_path->points[1].x - ship_path->points[0].x,
                                 ship_path->points[1].y - ship_path->points[0].y);
    }
    if (camera_point > 0 && look_point > 0) {
        clear_vector(camera_rot);
        yaw = fast_atan2(look_path->points[look_point].x - camera_pos[0],
                         look_path->points[look_point].y - camera_pos[1]);
        camera_rot[2] = FastAddRots(FastSubRots(fast_atan2(look_path->points[look_point + 1].x - camera_pos[0],
                                                           look_path->points[look_point + 1].y - camera_pos[1]),
                                                yaw) *
                                        look_part,
                                    yaw);
        yaw = -fast_atan2(vec_distance_xy(camera_pos, &look_path->points[look_point]),
                          look_path->points[look_point].z - camera_pos[2]);
        camera_rot[1] =
            FastAddRots(FastSubRots(-fast_atan2(vec_distance_xy(camera_pos, &look_path->points[look_point + 1]),
                                                look_path->points[look_point + 1].z - camera_pos[2]),
                                    yaw) *
                            look_part,
                        yaw);
        set_camera_rotation(camera_rot);
    }
    moby->scale = moby->pclass->scale * (vars->start_scale - (vars->start_scale - vars->end_scale) * vars->progress);
    if (vars->progress > 0.8f) {
        accel = g_frame_time_sq * DEG(720);
        SteerAngleWithVelocity(&vars->turn, DEG(180), &vars->turn_velocity, accel, accel, g_frame_time * DEG(360));
    }
    return vars->progress == 1.0f;
}
/* The end of a function that is gone. */
LINKER_REMNANT("asm/overlays", func_L17_002F4208);

/* ---- Hints and skill points ---- */

/* Moby.state of the watcher */
enum FleetWatcherState {
    WATCHER_STARTS = 0,
    WATCHER_WATCHES = 1,
    WATCHER_SHOWS_FAR = 2, /* turns the camera away from the turrets */
    WATCHER_SHOWS_NEAR = 3
};

/* FleetWatcherVars.swim_state */
enum SwimState { SWIM_NOT_STARTED = 0, SWIM_UNHURT = 1 };

/* Variables of fleet_watcher_update. The level gives the cuboids and the mission; -1 is none. */
typedef struct FleetWatcherVars {
    s32 robot_boxes[3]; /* 0x00 in front of a force field that robots open; only the first is read */
    s32 robot_timer; /* 0x0C how long the hero has been in it */
    s32 force_fields[3]; /* 0x10 numbers in fleet_mobys, one for each box */
    u8 pad_1C[4];
    s32 water_boxes[3]; /* 0x20 where the Hydro-pack is of use */
    s32 water_timer; /* 0x2C */
    s32 last_box; /* 0x30 that gave a hint, -1 none */
    u8 pad_34[4];
    s32 robot_delay; /* 0x38 until the next hint about the Hologuise */
    s32 turret_box; /* 0x3C at the turrets that the Magneboots can go round */
    s32 near_view; /* 0x40 places that the camera looks at */
    s32 far_view; /* 0x44 */
    s32 turret_hero_place; /* 0x48 only tested */
    u8 turrets_done; /* 0x4C the camera has shown the way, or something is missing */
    u8 pad_4D[3];
    s32 unk_50; /* 0x50 only set to 0 */
    u8 pad_54[4];
    s32 mission; /* 0x58 when it is done the camera does not show the way; MISSION_NONE */
    s32 timer; /* 0x5C */
    s32 swim_start; /* 0x60 */
    s32 swim_end; /* 0x64 */
    s32 other_swim_end; /* 0x68 */
    s32 swim_state; /* 0x6C */
    s32 search; /* 0x70 number of the moby that it looks at next */
    s32 found; /* 0x74 enemies found in this round */
    s32 no_search_box; /* 0x78 enemies in it do not count */
} FleetWatcherVars;

#define SKILL_NO_ENEMIES_LEFT 27
#define SKILL_UNHURT_SWIM 28
#define SEARCH_PER_FRAME 30
#define HAVE_HYDRO_PACK 2 /* index from gHaveHeliPack */
#define CLASS_FORCE_FIELD 78
#define FORCE_FIELD_OPEN 3
#define VIEW_TURN_SPEED DEG(1.5) /* per frame */

/* A row of g_help_stats: a help text that may still come has 0 or more. KEPT: read through an odd address. */
#define HELP_MAY_COME(offset) (*(int *)(help_stats_base + (offset)) >= 0)
extern char *fleet_mobys MACRO_ADDR;
extern char *fleet_mobys_end MACRO_ADDR;
extern char fleet_camera_box_missing_ids_msg[];
extern HelpState fleet_help_popup_state;
extern unsigned char gHaveHologuise NOT_SDA;
extern CameraSystem l17_camera;
extern unsigned char gSkillPoints[];
extern unsigned char gHaveHeliPack[] NOT_SDA;

/* Update of a moby that nobody sees. It gives the two skill points of the fleet: no enemies left, and the swim
   through the water tanker without a hit. It gives the hints about the Hologuise and the Hydro-pack, and at the
   turrets it stops the hero and turns the camera to the way round them.
   KEPT: `off`, the pointers p and q and the names for one pointer twice. */
void fleet_watcher_update(Moby *moby) {
    int offset;
    FleetWatcherVars *vars = (FleetWatcherVars *)moby->pvars;
    int state;
    int i;
    int j;
    int found;
    int box;
    int field_number;
    Moby *field;
    int *fields;
    int *water_box;
    float yaw;
    int next;
    int level_bit;
    unsigned char *skill_points;
    int is_more;

    state = vars->swim_state;
    switch (state) {
        case SWIM_NOT_STARTED:
            if (is_point_in_cuboid(&HERO->motion.pos, vars->swim_start)) {
                if (HERO->state.control_mode == HERO_MODE_SWIM) {
                    vars->swim_state = SWIM_UNHURT;
                }
            }
            break;
        case SWIM_UNHURT: {
            Hero *hero = HERO;
            int hero_state = hero->state.current;
            if (hero_state == HERO_STATE_SWIM_HURT || hero_state == HERO_STATE_RIDE) {
                vars->swim_state = SWIM_NOT_STARTED;
            } else if (is_point_in_cuboid(&hero->motion.pos, vars->swim_end) ||
                       is_point_in_cuboid(&hero->motion.pos, vars->other_swim_end)) {
                if (gSkillPoints[SKILL_UNHURT_SWIM] == 0) {
                    gSkillPoints[SKILL_UNHURT_SWIM] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
            }
            break;
        }
    }

    if (gSkillPoints[SKILL_NO_ENEMIES_LEFT] == 0) {
        for (j = 0; j < SEARCH_PER_FRAME; j++) {
            Moby *enemy;
            skill_points = gSkillPoints;
            enemy = fleet_mobys + (vars->search << 8);
            if ((enemy->oclass == MOBY_CLASS_SENTRYBOT || enemy->oclass == MOBY_CLASS_ROBOT_DOG_1382) &&
                (signed char)enemy->state >= 0 && !is_point_in_cuboid(&enemy->pos, vars->no_search_box)) {
                vars->found += 1;
            }
            next = vars->search + 1;
            is_more = fleet_mobys + (next << 8) < fleet_mobys_end;
            vars->search = next;
            if (!is_more) {
                if (vars->found == 0 && skill_points[SKILL_NO_ENEMIES_LEFT] == 0) {
                    skill_points[SKILL_NO_ENEMIES_LEFT] = 1;
                    Moby_PlayCommonSound(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
                vars->search = 0;
                vars->found = 0;
            }
        }
    }

    switch (moby->state) {
        case WATCHER_STARTS:
            moby->update_dist = 255;
            vars->robot_delay = scale_ticks(600);
            vars->turrets_done = 0;
            if (vars->far_view == -1 || vars->near_view == -1 || vars->turret_box == -1 ||
                vars->turret_hero_place == -1) {
                STUB_printf(fleet_camera_box_missing_ids_msg, vars->turret_box, vars->turret_hero_place,
                            vars->near_view, vars->far_view);
                vars->turrets_done = 1;
            }
            moby->state = WATCHER_WATCHES;
            break;
        case WATCHER_WATCHES:
            box = -1;
            field_number = -1;
            found = 0;
            for (i = 0; i < 1; i++) {
                offset = i * 4;
                if (is_point_in_cuboid(&HERO->motion.pos, *(int *)((char *)vars + offset))) {
                    found = 1;
                    if (vars->last_box != *(int *)((char *)vars + offset)) {
                        box = *(int *)((char *)vars + offset);
                        fields = &vars->force_fields[0];
                        field_number = fields[i];
                    }
                    break;
                }
            }
            if (found) {
                vars->robot_timer += 1;
            } else {
                vars->robot_timer = 0;
                vars->last_box = -1;
            }
            if (field_number != -1) {
                field = (Moby *)(fleet_mobys + (field_number << 8));
                if (field == 0)
                    goto no_hologuise_hint;
                if (field->oclass != CLASS_FORCE_FIELD)
                    goto no_hologuise_hint;
                if (field->state == MOBY_FREE)
                    goto no_hologuise_hint;
                if (field->state == MOBY_DELETED)
                    goto no_hologuise_hint;
                if (field->state == FORCE_FIELD_OPEN)
                    goto no_hologuise_hint;
            }
            if (vars->robot_timer > vars->robot_delay && box != -1 &&
                ((unsigned int)HERO->state.control_mode <= HERO_MODE_RUN ||
                 HERO->state.control_mode == HERO_MODE_NO_CONTROL) &&
                fleet_help_popup_state.state == HELP_CLOSED && fleet_help_popup_state.pending == -1 &&
                gHaveHologuise != 0) {
                vars->robot_delay = scale_ticks(1800);
                if (HELP_MAY_COME(1849)) {
                    help_request(HELP_HOLOGUISE_WAVE, HELP_RECORD_HOLOGUISE_WAVE);
                }
                vars->last_box = box;
                vars->robot_timer = 0;
            }
        no_hologuise_hint:
            if (is_point_in_cuboid(&HERO->motion.pos, vars->water_boxes[0]) &&
                fleet_help_popup_state.state == HELP_CLOSED && fleet_help_popup_state.pending == -1 &&
                gHaveHeliPack[HAVE_HYDRO_PACK] == 0) {
                int levels = *(int *)(help_stats_base + 1889);
                level_bit = 1 << g_current_level_index;
                if (!(levels & level_bit)) {
                    help_request(HELP_NEED_HYDRO_PACK, HELP_RECORD_NEED_HYDRO_PACK);
                }
            }
            box = -1;
            found = 0;
            for (i = 0; i < 3; i++) {
                offset = i * 4;
                water_box = (int *)((char *)vars + 32 + offset) /* water_boxes */;
                if (is_point_in_cuboid(&HERO->motion.pos, *water_box)) {
                    found = 1;
                    if (vars->last_box != *water_box) {
                        box = *water_box;
                    }
                    break;
                }
            }
            if (!found || (vars->water_timer += 1, HERO->state.current == HERO_STATE_HYDRO_PACK_DASH)) {
                vars->water_timer = 0;
                vars->last_box = -1;
            }
            if (scale_ticks(3600) < vars->water_timer && box != -1 && is_hero_in_water_or_dying() &&
                fleet_help_popup_state.state == HELP_CLOSED && fleet_help_popup_state.pending == -1 &&
                gHaveHeliPack[HAVE_HYDRO_PACK] != 0) {
                help_request(HELP_HYDRO_PACK_JETS, HELP_RECORD_HYDRO_PACK_JETS);
                vars->last_box = box;
                vars->water_timer = 0;
            }
            if (vars->mission != MISSION_NONE &&
                (VIA_BASE(saved_mission_state))[vars->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                vars->turrets_done = 1;
            }
            if (vars->turrets_done == 0 && is_point_in_cuboid(&HERO->motion.pos, vars->turret_box)) {
                clear_active_help_record();
                if (HELP_MAY_COME(1961)) {
                    help_request(HELP_TURRETS_DETOUR, HELP_RECORD_TURRETS_DETOUR);
                }
                if (fleet_help_popup_state.state != HELP_CLOSED || fleet_help_popup_state.pending != -1) {
                    vars->unk_50 = 0;
                    moby->state = WATCHER_SHOWS_FAR;
                    vars->timer = scale_ticks(180);
                    l17_HeroEnterMoveState(HERO_STATE_STAND_STILL, 0);
                }
            }
            break;
        case WATCHER_SHOWS_FAR: {
            CameraSystem *camera;
            follow_camera_lock_stick();
            set_follow_camera_angle_blend_from_position((int)&PLACE(vars->far_view)->pos, VIEW_TURN_SPEED, 0.0f);
            camera = &l17_camera;
            yaw = fast_atan2(PLACE(vars->far_view)->pos.f[0] - camera->pos.f[0],
                             PLACE(vars->far_view)->pos.f[1] - camera->pos.f[1]);
            if (FastDiffRots(camera->rot.f[2], yaw) < DEG(2)) {
                moby->state = WATCHER_SHOWS_NEAR;
                vars->timer = scale_ticks(60);
            }
            break;
        }
        case WATCHER_SHOWS_NEAR:
            follow_camera_lock_stick();
            if (fast_dec_timer(&vars->timer)) {
                CameraSystem *camera;
                set_follow_camera_angle_blend_from_position((int)&PLACE(vars->near_view)->pos, VIEW_TURN_SPEED, 0.0f);
                camera = &l17_camera;
                yaw = fast_atan2(PLACE(vars->near_view)->pos.f[0] - camera->pos.f[0],
                                 PLACE(vars->near_view)->pos.f[1] - camera->pos.f[1]);
                if (FastDiffRots(camera->rot.f[2], yaw) < DEG(2)) {
                    l06_set_hero_idle_state_for_vehicle_mode();
                    vars->turrets_done = 1;
                    moby->state = WATCHER_WATCHES;
                }
            }
            break;
    }
}

/* ---- Sparks of the Infobot ---- */

extern int fleet_game_mode MACRO_ADDR;
/* What the scenes of the level work with */
extern struct {
    int pad0[12];
    int scene;
    int pad1[81];
    int mobys[3]; /* that act in it */
} fleet_cutscene_state;

/* Update of a moby that nobody sees: gives the infobot its sparks in the scenes 0 and 2. */
void infobot_sparks_update_l17(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (fleet_game_mode == GAME_MODE_CUTSCENE) {
                int scene = fleet_cutscene_state.scene;
                int actor;
                if (scene != 0 && scene != fleet_game_mode)
                    return;
                actor = 0;
                if (scene == 0 || scene == fleet_game_mode)
                    actor = 2;
                spawn_infobot_glow(fleet_cutscene_state.mobys[actor]);
            }
            break;
    }
}

/* ---- Beams far away ---- */

/* Two beams of light and a glow, very far away behind the ships */
#define GLOWS 5
#define BEAM_LAYERS 2
#define GLOW_TEXTURE 47

/* Variables of one. There are two in the level. */
typedef struct FarBeamVars {
    Vec4A start; /* 0x00 */
    Vec4A end; /* 0x10 the glow is round it */
    u8 pad_20[8];
    f32 end_half_width; /* 0x28 */
    u8 pad_2C[24];
    f32 bend_yaw; /* 0x44 the way of the last part */
    u8 pad_48[4];
    s32 fall_box; /* 0x4C cuboid with its own height for a fall, -1: this one does not set it */
} FarBeamVars;

extern float fleet_view_far_clip;
extern float far_beam_quad_start_half_widths[];
extern float far_beam_quad_base_uv_coordinates[];
extern int far_beam_quad_texture_indices[];
extern float far_beam_uv_scroll[];
extern float frame_delta_time MACRO_ADDR;
extern float far_beam_glow_side_lengths[];
extern float far_beam_glow_uv_rotation_angles[];
extern int far_beam_glow_color_blend_colors_a[];
extern int far_beam_glow_color_blend_colors_b[];
extern float far_beam_glow_color_blend_factors[];
extern int far_beam_quad_color SDATA(far_beam_quad_color);
extern short far_beam_scroll_speeds;

/* WorldQuad, with corners that can be copied whole */
typedef struct FarQuad {
    VecQuad corner[4];
    int color[4];
    float uv[8];
    int regs[8]; /* clamp, tex0, tex1, alpha */
} FarQuad;

/* Draws the beam in two layers and the five round lights at its end, which turn and change colour. The end always
   goes to y -8000. */
void draw_far_beam(Moby *moby) {
    FarQuad quad;
    VecQuad v[4];
    FarBeamVars *vars = (FarBeamVars *)moby->pvars;
    char *end;
    int layer;
    int glow;
    int corner2;
    VecQuad *along;
    float *u;
    float *v_coord;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    along = &v[2];
    end = (char *)&vars->end;
    u = &quad.uv[0];
    v_coord = &quad.uv[1];
    fleet_view_far_clip = 8192000.0f;
    vars->end.y = -8000.0f;
    for (layer = 0; layer < BEAM_LAYERS; layer++) {
        FastVecSub(along, &vars->start, end);
        FastVecSub(&v[0], &vars->start, fleet_camera_pos);
        FastVecSub(&v[1], end, fleet_camera_pos);
        FastVecCross(&v[0], &v[0], along);
        vec_scale_to_length(&v[0], &v[0], far_beam_quad_start_half_widths[layer]);
        FastVecCross(&v[1], &v[1], along);
        vec_scale_to_length(&v[1], &v[1], vars->end_half_width);
        *(long *)&quad.regs[4] = 0x0000FF9000000260LL;
        *(long *)&quad.regs[6] = GS_BLEND_ADD | GS_BLEND_FIXED(128);
        *(long *)&quad.regs[0] = 0;
        quad.color[3] = far_beam_quad_color;
        quad.color[2] = far_beam_quad_color;
        quad.color[1] = far_beam_quad_color;
        quad.color[0] = far_beam_quad_color;
        {
            float *rest_u = &quad.uv[0];
            float *rest_v = &quad.uv[1];
            int corner;
            for (corner = 0; corner < 4; corner++) {
                rest_u[corner * 2] = far_beam_quad_base_uv_coordinates[corner * 2];
                rest_v[corner * 2] = far_beam_quad_base_uv_coordinates[corner * 2 + 1];
            }
        }
        FastVecSub(&v[3], &vars->start, &v[0]);
        quad.corner[0] = v[3];
        FastVecAdd(&v[3], &vars->start, &v[0]);
        quad.corner[1] = v[3];
        FastVecSub(&v[3], end, &v[1]);
        quad.corner[2] = v[3];
        FastVecAdd(&v[3], end, &v[1]);
        quad.corner[3] = v[3];
        *(long *)&quad.regs[2] = GetEffectTex(far_beam_quad_texture_indices[layer]);
        for (corner2 = 0; corner2 < 4; corner2++) {
            u[corner2 * 2] = far_beam_quad_base_uv_coordinates[corner2 * 2] + far_beam_uv_scroll[layer];
            v_coord[corner2 * 2] = far_beam_quad_base_uv_coordinates[corner2 * 2 + 1];
        }
        far_beam_uv_scroll[layer] += *(float *)((char *)&far_beam_scroll_speeds + layer * 4) * frame_delta_time;
        draw_world_quad(&quad, 0, 0);
    }
    *(long *)&quad.regs[2] = GetEffectTex(GLOW_TEXTURE);
    for (glow = 0; glow < GLOWS; glow++) {
        float size = far_beam_glow_side_lengths[glow];
        float angle = far_beam_glow_uv_rotation_angles[glow];
        float left = vars->end.x - size * 0.5f;
        float top;
        ((float *)&quad)[0] = left;
        ((float *)&quad)[1] = vars->end.y + 1000.0f;
        top = vars->end.z + size * 0.5f;
        ((float *)&quad)[3] = 1.0f;
        ((float *)&quad)[2] = top;
        quad.corner[3] = quad.corner[0];
        quad.corner[2] = quad.corner[0];
        quad.corner[1] = quad.corner[0];
        ((float *)&quad)[0] = left + 0.0f;
        ((float *)&quad)[2] = top + 0.0f;
        ((float *)&quad)[4] = ((float *)&quad)[4] + 0.0f;
        ((float *)&quad)[6] = ((float *)&quad)[6] - size;
        ((float *)&quad)[8] = ((float *)&quad)[8] + size;
        ((float *)&quad)[10] = ((float *)&quad)[10] + 0.0f;
        ((float *)&quad)[12] = ((float *)&quad)[12] + size;
        ((float *)&quad)[14] = ((float *)&quad)[14] - size;
        quad.uv[0] = FastSin(FastAddRots(angle, DEG(270))) * 0.5f + 0.5f;
        quad.uv[1] = FastCos(FastAddRots(angle, DEG(270))) * 0.5f + 0.5f;
        quad.uv[2] = FastSin(FastAddRots(angle, DEG(180))) * 0.5f + 0.5f;
        quad.uv[3] = FastCos(FastAddRots(angle, DEG(180))) * 0.5f + 0.5f;
        quad.uv[4] = FastSin(angle) * 0.5f + 0.5f;
        quad.uv[5] = FastCos(angle) * 0.5f + 0.5f;
        quad.uv[6] = FastSin(FastAddRots(angle, DEG(90))) * 0.5f + 0.5f;
        quad.uv[7] = FastCos(FastAddRots(angle, DEG(90))) * 0.5f + 0.5f;
        {
            int colour =
                FastTweenColor(far_beam_glow_color_blend_colors_a[glow], far_beam_glow_color_blend_colors_b[glow],
                               far_beam_glow_color_blend_factors[glow]);
            quad.color[3] = colour;
            quad.color[2] = colour;
            quad.color[1] = colour;
            quad.color[0] = colour;
        }
        draw_world_quad(&quad, 0, 0);
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

extern float fleet_death_height MACRO_ADDR;
extern float far_beam_bend_length SDATA(far_beam_bend_length);
extern float far_beam_base_length SDATA(far_beam_base_length);
extern float far_beam_length_divisor SDATA(far_beam_length_divisor);
extern float far_beam_glow_uv_rotation_rate_factors[];
extern float far_beam_glow_blend_dir[];
extern float far_beam_glow_color_blend_rates[];

/* The height below which the hero falls out of the level */
#define FALL_HEIGHT_AT_TURRETS 150.0f
#define FALL_HEIGHT 10.0f

/* Update of a beam far away: works out where it ends, then slides its picture and turns and blends the lights. It
   also sets how deep the hero may fall: the box at the turrets lies high above the rest of the level, and there
   they fall out earlier. In the fighter jet the box does not count.
   KEPT: the goto. */
void far_beam_update(unsigned char *moby) {
    Moby *self = (Moby *)moby;
    FarBeamVars *vars = (FarBeamVars *)self->pvars;
    float offset[4];
    float bend[4];
    float sum[4];
    int i;
    if (vars->fall_box != -1) {
        Hero *hero = &g_hero;
        if (hero->state.current != HERO_STATE_RIDE || hero->ship_moby == 0 ||
            (hero->ship_moby)->oclass != MOBY_CLASS_FIGHTER_JET_1379) {
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->fall_box)) {
                fleet_death_height = FALL_HEIGHT_AT_TURRETS;
                goto height_is_set;
            }
        }
        fleet_death_height = FALL_HEIGHT;
    }
height_is_set:
    if (self->state == MOBY_STARTS) {
        self->state = MOBY_RUNS;
        for (i = 0; i < GLOWS; i++) {
            far_beam_glow_uv_rotation_angles[i] = (float)i * 25.0f;
        }
        qcopy(&vars->start, &self->pos);
        BuildSphericalOffset(offset, (far_beam_base_length + far_beam_bend_length) / far_beam_length_divisor,
                             self->rot.z, 0.0f);
        BuildSphericalOffset(bend, far_beam_bend_length / far_beam_length_divisor, vars->bend_yaw, 0.0f);
        FastVecAdd(sum, offset, bend);
        *(VecQuad *)offset = *(VecQuad *)sum;
        FastVecAdd(sum, &vars->start, offset);
        *(VecQuad *)&vars->end.x = *(VecQuad *)sum;
        self->update_dist = 255;
        vars->end.x -= 300.0f;
    } else {
        for (i = 0; i < GLOWS; i++) {
            far_beam_glow_color_blend_factors[i] +=
                far_beam_glow_color_blend_rates[i] * far_beam_glow_blend_dir[i] * frame_delta_time;
            if (1.0f < far_beam_glow_color_blend_factors[i]) {
                far_beam_glow_color_blend_factors[i] = 1.0f;
                far_beam_glow_blend_dir[i] = -1.0f;
            }
            if (far_beam_glow_color_blend_factors[i] < 0.0f) {
                far_beam_glow_color_blend_factors[i] = 0.0f;
                far_beam_glow_blend_dir[i] = 1.0f;
            }
        }
        for (i = 0; i < GLOWS; i++) {
            far_beam_glow_uv_rotation_angles[i] =
                FastAddRots(far_beam_glow_uv_rotation_angles[i],
                            far_beam_glow_uv_rotation_rate_factors[i] * 0.1f * frame_delta_time);
        }
        for (i = 0; i < BEAM_LAYERS; i++) {
            far_beam_uv_scroll[i] += ((float *)&far_beam_scroll_speeds)[i] * frame_delta_time;
            if (1.0f <= far_beam_uv_scroll[i]) {
                far_beam_uv_scroll[i] -= 1.0f;
            }
            if (far_beam_uv_scroll[i] < 0.0f) {
                far_beam_uv_scroll[i] += 1.0f;
            }
        }
        AddDrawCallback(draw_far_beam, moby);
    }
}

/* ---- Blarg ships ---- */

extern char blarg_ship_positive_y_launch_offset[];
extern char blarg_ship_negative_y_launch_offset[];
extern float fleet_blarg_ship_shot_speed SDATA(fleet_blarg_ship_shot_speed);

#define HUNTER_DISTANCE 20.0f
#define HUNTER_FIRE_FRAMES 10

/* Update of a Blarg ship. Most fly round on a path; shot down or out of sight, they come back when nobody looks.
   The hunters are hidden until a turret sends them: such a ship stays in front of the jet, in its corner of the
   picture, and fires at the hero until it is hit or out of the picture. Pokitaru (level 11) has nearly the same. */
void blarg_ship_1843_update(Moby *moby) {
    float offset[4];
    float goal[4];
    float hero_step[4];
    float view[4];
    float ahead[4];
    float side[4];
    float up[4];
    float to_hero[4];
    float shot_way[4];
    float shot_speed[4];
    float muzzle[4];
    float aim[4];
    float moved;
    BlargShipVars *vars = (BlargShipVars *)moby->pvars;
    float corner;
    float distance;
    Moby *shot;

    update_moby_hit_stats_and_state(moby);
    switch (moby->state) {
        case BLARG_SHIP_STARTS:
            moby->draw_dist = 255;
            moby->update_dist = 255;
            if (vars->hunter == 0) {
                moby->state = BLARG_SHIP_ON_PATH;
                vars->speed = randf_sym(0.3f, 0.5f);
                vars->side_angle = random_angle_radians();
                vars->side_turn = randf_sym(60.0f, 120.0f) * DEG_TO_RAD * g_frame_time;
                vars->side_distance = random_float_between(8.0f, 12.0f);
            } else {
                moby->state = BLARG_SHIP_WAITS;
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
            }
            break;
        case BLARG_SHIP_ON_PATH:
        case BLARG_SHIP_SHOT_DOWN:
            update_moby_trail_points(moby);
            vars->progress += vars->speed;
            if (vars->progress > 1.0f) {
                vars->progress -= 1.0f;
                vars->point = (vars->point + 1) % PATH(vars->path)->count;
            } else if (vars->progress < 0.0f) {
                vars->progress += 1.0f;
                vars->point = (vars->point + PATH(vars->path)->count - 1) % PATH(vars->path)->count;
            }
            /* BUG: the result is not used, so it stays on one side of its path. */
            FastAddRots(vars->side_angle, vars->side_turn);
            update_moby_path_transform(moby);
            if (moby->state == BLARG_SHIP_SHOT_DOWN) {
                spawn_small_explosion(moby, &moby->pos, -1, 2.0f, 13.0f);
                if (random_integer_below(2)) {
                    spawn_ship_pickup(&moby->pos, MOBY_CLASS_SHIP_AMMO_PICKUP);
                } else {
                    spawn_ship_pickup(&moby->pos, MOBY_CLASS_SHIP_HEALTH_PICKUP);
                }
                Moby_PlaySound(1, 0, moby);
                moby->state = BLARG_SHIP_AWAY;
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
            } else if (moby->visible == 0) {
                if (fast_vec_dist(&moby->pos, &HERO->motion.pos) < 32.0f) {
                    moby->state = BLARG_SHIP_AWAY;
                    moby->collision = 0;
                    moby->flags |= MOBY_HIDDEN;
                }
            }
            break;
        case BLARG_SHIP_AWAY:
            qcopy(offset, &moby->pos);
            offset[3] = 3.0f;
            /* BUG: tests moby->pos, whose w is not a radius, and not the ball of radius 3 that was made. */
            if (FastBSphereCheck(&moby->pos, 512.0f) == -1) {
                if (fast_vec_dist(&moby->pos, &HERO->motion.pos) > 32.0f) {
                    vars->away_timer += 1;
                    if (scale_ticks(60) < vars->away_timer) {
                        moby->state = BLARG_SHIP_ON_PATH;
                        if (moby->next_seq) {
                            MobyBlendAnimation(moby, 0, 0, scale_ticks(10));
                        }
                        moby->flags &= ~MOBY_HIDDEN;
                        moby->collision = moby->pclass->collision;
                    }
                } else {
                    vars->away_timer = 0;
                }
            } else {
                vars->away_timer = 0;
            }
            break;
        case BLARG_SHIP_WAITS:
            break;
        case BLARG_SHIP_HUNTS:
            moved = 0.0f;
            qcopy(view, fleet_camera_rot);
            view[0] = 0.0f;
            if (view[1] > DEG(15)) {
                view[1] = DEG(15);
            } else if (view[1] < -DEG(15)) {
                view[1] = -DEG(15);
            }
            euler_rotation_basis(ahead, view);
            FastVecSub(hero_step, &HERO->motion.pos, &vars->hero_pos);
            qcopy(&vars->hero_pos, &HERO->motion.pos);
            FastVecAdd(&moby->pos, &moby->pos, hero_step);
            corner = FastAddRots(DEG(45), (float)vars->hunter * DEG(90));
            vec_scale_to_length(offset, side, FastSin(corner) * 8.0f);
            FastVecAdd(goal, fleet_camera_pos, offset);
            vec_scale_to_length(offset, up, FastCos(corner) * 8.0f);
            FastVecAdd(goal, goal, offset);
            vec_scale_to_length(offset, ahead, HUNTER_DISTANCE);
            FastVecAdd(goal, goal, offset);
            FastVecSub(offset, goal, &moby->pos);
            distance = FastVecLength(offset);
            if (HERO->ship_flags & SHIP_IS_STEERED) {
                ApproachWithVelocity(&moved, distance, &vars->speed, g_frame_time_sq + g_frame_time_sq,
                                     g_frame_time_sq * 20.0f, g_frame_time);
            } else if (moby->command) {
                ApproachWithVelocity(&moved, distance, &vars->speed, g_frame_time_sq + g_frame_time_sq,
                                     g_frame_time_sq * 20.0f, g_frame_time * 15.0f);
            } else {
                ApproachWithVelocity(&moved, distance, &vars->speed, g_frame_time_sq + g_frame_time_sq,
                                     g_frame_time_sq * 20.0f, g_frame_time * 5.0f);
            }
            ClampVectorLength(offset, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, offset);
            if (moby->command) {
                if (moby->visible) {
                    vars->seen_timer += 1;
                }
                if (fast_vec_dist(goal, &moby->pos) < 2.0f) {
                    moby->command = 0;
                } else if (scale_ticks(120) < vars->seen_timer) {
                    moby->command = 0;
                }
            } else {
                float *hero_pos = (float *)(&HERO->motion.pos);
                float *yaw = &moby->rot.z;
                float *pitch = &moby->rot.y;
                float goal_angle;
                FastVecSub(to_hero, hero_pos, &moby->pos);
                goal_angle = fast_atan2(to_hero[0], to_hero[1]);
                SteerAngleWithVelocity(yaw, goal_angle, &vars->yaw_speed, g_frame_time_sq * DEG(720),
                                       g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
                goal_angle = -fast_atan2(vector_length_xy(to_hero), to_hero[2]);
                SteerAngleWithVelocity(pitch, goal_angle, &vars->pitch_speed, g_frame_time_sq * DEG(720),
                                       g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
                if (fleet_frame_count % HUNTER_FIRE_FRAMES == 0) {
                    Moby_PlaySound(2, 0, moby);
                    ApproachValue(&vars->lead, 0.0f, 0.25f);
                    vec_scale_to_length(aim, hero_step, vars->lead);
                    FastVecAdd(aim, aim, hero_pos);
                    if (fleet_frame_count % (2 * HUNTER_FIRE_FRAMES) == 0) {
                        transform_vector_by_basis(muzzle, blarg_ship_positive_y_launch_offset, &moby->rot_row0);
                    } else {
                        transform_vector_by_basis(muzzle, blarg_ship_negative_y_launch_offset, &moby->rot_row0);
                    }
                    FastVecAdd(muzzle, muzzle, &moby->pos);
                    FastVecSub(shot_way, aim, muzzle);
                    vec_scale_to_length(shot_speed, shot_way, fleet_blarg_ship_shot_speed * g_frame_time);
                    FastVecAdd(shot_speed, shot_speed, hero_step);
                    shot = spawn_blarg_ship_shot((int)moby, shot_speed, muzzle, 128.0f, -1.0f, 10.0f);
                    if (shot) {
                        FastVecSub(shot_speed, shot_speed, hero_step);
                        shot->rot.y = -fast_atan2(vector_length_xy(shot_speed), shot_speed[2]);
                        shot->rot.z = fast_atan2(shot_speed[0], shot_speed[1]);
                    }
                }
                if (moby->visible == 0) {
                    moby->state = BLARG_SHIP_WAITS;
                    moby->collision = 0;
                    moby->flags |= MOBY_HIDDEN;
                }
            }
            break;
        case BLARG_SHIP_HUNTER_HIT:
            FastVecSub(offset, &HERO->motion.pos, &vars->hero_pos);
            qcopy(&vars->hero_pos, &HERO->motion.pos);
            FastVecAdd(&moby->pos, &moby->pos, offset);
            spawn_small_explosion(moby, &moby->pos, -1, 2.0f, 13.0f);
            if (random_integer_below(2)) {
                spawn_ship_pickup(&moby->pos, MOBY_CLASS_SHIP_AMMO_PICKUP);
            } else {
                spawn_ship_pickup(&moby->pos, MOBY_CLASS_SHIP_HEALTH_PICKUP);
            }
            Moby_PlaySound(1, 0, moby);
            moby->state = BLARG_SHIP_WAITS;
            moby->collision = 0;
            moby->flags |= MOBY_HIDDEN;
            break;
    }
}
/* The end of a function that is gone. */
LINKER_REMNANT("asm/overlays", func_L17_002F6AF0);

/* An entry of fleet_moby_groups is the number of a moby. The last one of a group is below 0. */
#define GROUP_MOBY 0x7FFF

/* Sends one of the hunters of a group after the hero: each that waits gets a chance of 1 in 10, and the first to
   get it appears at the edge of the picture. Gives that ship, or 0. */
char *try_activate_blarg_ship_from_list(int group) {
    short *numbers = fleet_moby_groups[group];
    float offset_vec[4], pos[4], view[4], ahead[4], side[4], up[4];
    Moby *moby;
    BlargShipVars *vars;
    int offset;
    do {
        offset = (*numbers & GROUP_MOBY) << 8;
        if (*(short *)(166 + offset + fleet_mobys) != MOBY_CLASS_BLARG_SHIP_1843)
            continue;
        if (*(unsigned char *)(32 + offset + fleet_mobys) != BLARG_SHIP_WAITS)
            continue;
        if (random_integer_below(10))
            continue;
        moby = fleet_mobys + offset;
        vars = (BlargShipVars *)moby->pvars;
        qcopy(view, fleet_camera_rot);
        view[0] = 0;
        if (view[1] > DEG(10))
            view[1] = DEG(10);
        else if (view[1] < -DEG(10))
            view[1] = -DEG(10);
        euler_rotation_basis(ahead, view);
        {
            float corner = FastAddRots(DEG(45), (float)vars->hunter * DEG(90));
            vec_scale_to_length(offset_vec, side, FastSin(corner) * 12.0f);
            FastVecAdd(pos, fleet_camera_pos, offset_vec);
            vec_scale_to_length(offset_vec, up, FastCos(corner) * 12.0f);
        }
        FastVecAdd(pos, pos, offset_vec);
        vec_scale_to_length(offset_vec, ahead, 6.0f);
        FastVecAdd(pos, pos, offset_vec);
        qcopy(&vars->hero_pos, &g_hero.motion.pos);
        qcopy(&moby->pos, pos);
        moby->state = BLARG_SHIP_HUNTS;
        moby->command = 1;
        vars->speed = g_frame_time * 20.0f;
        vars->lead = 5.0f;
        if (moby->next_seq)
            MobyBlendAnimation(moby, 0, 0, scale_ticks(10));
        moby->flags &= ~MOBY_HIDDEN;
        moby->collision = moby->pclass->collision;
        return moby;
    } while (*numbers++ >= 0);
    return 0;
}

/* ---- Scenery that breaks ---- */

/* Moby.state of a prop that breaks */
enum PropState { PROP_STARTS = 0, PROP_STANDS = 1, PROP_BREAKS = 2 };

#define CLASS_PROP_PIECE 1875
#define CLASS_PROP_SMALL_PIECE 1878
#define CLASS_PROP_BROKEN 1874
#define CLASS_PROP_2_BROKEN 1877

/* Update of a part of the scenery that breaks when it is hit: it leaves pieces, bolts and its broken form. */
void shattering_prop_update_l17(Moby *moby) {
    int is_hit = 0;
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case PROP_STARTS:
            moby->state = PROP_STANDS;
            break;
        case PROP_STANDS:
            if (hit && hit->damage > 0.0f)
                is_hit = 1;
            if (is_hit)
                moby->state = PROP_BREAKS;
            break;
        case PROP_BREAKS:
            Moby_PlaySound(0, 0, moby);
            SetDeathBits(moby, 0, -1);
            spawn_proximity_gated_bolts(moby);
            spawn_moby_break_fragments(moby, CLASS_PROP_PIECE, 1, CLASS_PROP_PIECE, 1, 11, 2);
            spawn_moby_break_fragments(moby, CLASS_PROP_SMALL_PIECE, 1, CLASS_PROP_SMALL_PIECE, 1, 1, 2);
            spawn_moby_from_placement(moby, CLASS_PROP_BROKEN);
            DeleteMoby(moby);
            break;
    }
}
extern float fleet_zero_vec[] MACRO_ADDR;

/* As shattering_prop_update_l17, for another part, which leaves one large piece in place of eleven. */
void breakaway_prop_update(Moby *moby) {
    int is_hit = 0;
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case PROP_STARTS:
            moby->state = PROP_STANDS;
            break;
        case PROP_STANDS:
            if (hit) {
                if (hit->damage > 0.0f)
                    is_hit = 1;
            }
            if (is_hit)
                moby->state = PROP_BREAKS;
            break;
        case PROP_BREAKS:
            Moby_PlaySound(0, 0, moby);
            SetDeathBits(moby, 0, -1);
            spawn_proximity_gated_bolts(moby);
            SpawnBreakFragment((char *)moby, CLASS_PROP_PIECE, &moby->pos.x, &moby->rot, 0, 0, 0.0f, fleet_zero_vec,
                               fleet_zero_vec, fleet_zero_vec);
            spawn_moby_break_fragments(moby, CLASS_PROP_SMALL_PIECE, 1, CLASS_PROP_SMALL_PIECE, 1, 1, 2);
            spawn_moby_from_placement(moby, CLASS_PROP_2_BROKEN);
            DeleteMoby(moby);
            break;
    }
}

/* ---- Meshes that mirror ---- */

/* Meshes that mirror their surroundings: each point takes the part of a round picture (a sphere map) that the eye would
   see in it. Nothing in the level was found that draws them. */

typedef struct Point4 {
    Vec3f v;
    float w;
} Point4;

#define MIRROR_TEXTURE 48
#define MIRROR_REPEATS 4.0f

/* Works out the place in the mirror picture for n points with their normals. */
void compute_reflection_sphere_map_uvs(int count, Vec3f *normals, Vec3f *points, int unused, float *uv) {
    Point4 eye;
    Point4 point;
    Point4 mirrored;
    Point4 normal;
    int i;
    for (i = 0; i < count; i++) {
        float cosine;
        float size;
        point.w = 1.0f;
        point.v.x = points[i].x;
        point.v.y = points[i].y;
        point.v.z = points[i].z;
        FastVecSub(&eye, &point, fleet_camera_pos);
        vec_scale_to_length(&eye, &eye, 1.0f);
        normal.w = 1.0f;
        normal.v.x = normals[i].x;
        normal.v.y = normals[i].y;
        normal.v.z = normals[i].z;
        vec_scale_to_length(&normal, &normal, 1.0f);
        cosine = FastVecDot(&normal, &eye);
        FastVecScale(&mirrored, &normal, cosine + cosine);
        FastVecSub(&mirrored, &eye, &mirrored);
        vec_scale_to_length(&mirrored, &mirrored, 1.0f);
        mirrored.v.z = mirrored.v.z + 1.0f;
        size = FastVecLength(&mirrored);
        size = size + size;
        uv[i * 2] = (mirrored.v.x / size + 0.5f) * MIRROR_REPEATS;
        uv[i * 2 + 1] = (mirrored.v.y / size + 0.5f) * MIRROR_REPEATS;
    }
}
extern char reflection_strip_pair0_uv_buffer[];
extern short reflection_strip_pair0_vertex_counts;
extern short reflection_strip_pair0_position_tables;
extern short reflection_strip_pair0_unused_pair_tables;
extern short reflection_strip_pair0_normal_tables;
extern short reflection_strip_pair0_colour_tables;

/* Draws the two meshes that mirror, mixed a quarter to three quarters with what is behind them. */
void draw_reflection_strips(void) {
    int mesh;
    float *uv;
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(MIRROR_TEXTURE));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(32));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    queue_strip_vu_state();
    uv = (float *)reflection_strip_pair0_uv_buffer;
    for (mesh = 0; mesh < 2; mesh++) {
        compute_reflection_sphere_map_uvs(TABLE(reflection_strip_pair0_vertex_counts)[mesh],
                                          TABLE(reflection_strip_pair0_normal_tables)[mesh],
                                          TABLE(reflection_strip_pair0_position_tables)[mesh],
                                          TABLE(reflection_strip_pair0_unused_pair_tables)[mesh], uv);
        draw_env_overlay_mesh(TABLE(reflection_strip_pair0_vertex_counts)[mesh],
                              TABLE(reflection_strip_pair0_position_tables)[mesh],
                              TABLE(reflection_strip_pair0_colour_tables)[mesh], uv, 1);
    }
}
extern char reflection_strip0_uv_buffer[];
extern short reflection_strip0_vertex_counts;
extern short reflection_strip0_position_tables;
extern short reflection_strip0_unused_pair_tables;
extern short reflection_strip0_normal_tables;
extern short reflection_strip0_colour_tables;

/* As draw_reflection_strips, for one mesh. */
void draw_reflection_strip(void) {
    int mesh;
    float *uv;
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(MIRROR_TEXTURE));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(32));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    queue_strip_vu_state();
    uv = (float *)reflection_strip0_uv_buffer;
    for (mesh = 0; mesh < 1; mesh++) {
        compute_reflection_sphere_map_uvs(TABLE(reflection_strip0_vertex_counts)[mesh],
                                          (Vec3f *)TABLE(reflection_strip0_normal_tables)[mesh],
                                          (Vec3f *)TABLE(reflection_strip0_position_tables)[mesh],
                                          TABLE(reflection_strip0_unused_pair_tables)[mesh], uv);
        draw_env_overlay_mesh(TABLE(reflection_strip0_vertex_counts)[mesh],
                              TABLE(reflection_strip0_position_tables)[mesh],
                              TABLE(reflection_strip0_colour_tables)[mesh], uv, 1);
    }
}

/* The same as compute_reflection_sphere_map_uvs, with the way from the point to the eye. */
void compute_vertex_to_reference_sphere_map_uvs(int count, char *normals, char *points, int unused, float *uv) {
    float eye[4];
    float point[4];
    float mirrored[4];
    float normal[4];
    int i;
    for (i = 0; i < count; i++) {
        float *in_point = (float *)(i * 12 + (int)points);
        float *in_normal;
        float size;
        point[3] = 1.0f;
        point[0] = in_point[0];
        point[1] = in_point[1];
        point[2] = in_point[2];
        FastVecSub(eye, fleet_camera_pos, point);
        vec_scale_to_length(eye, eye, 1.0f);
        normal[3] = 1.0f;
        in_normal = (float *)(i * 12 + (int)normals);
        normal[0] = in_normal[0];
        normal[1] = in_normal[1];
        normal[2] = in_normal[2];
        vec_scale_to_length(normal, normal, 1.0f);
        FastVecScale(mirrored, normal, FastVecDot(normal, eye) * 2.0f);
        FastVecSub(mirrored, eye, mirrored);
        vec_scale_to_length(mirrored, mirrored, 1.0f);
        mirrored[2] += 1.0f;
        size = FastVecLength(mirrored) * 2.0f;
        uv[i * 2] = (mirrored[0] / size + 0.5f) * MIRROR_REPEATS;
        uv[i * 2 + 1] = (mirrored[1] / size + 0.5f) * MIRROR_REPEATS;
    }
}
