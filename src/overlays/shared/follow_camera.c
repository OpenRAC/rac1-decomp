/* The follow camera, the one behind the hero (camera id 0), and in front of it a few objects that retail put in the
   same file: helpers of the Hydrodisplacer, the Pilot's Helmet, the electric beams of the Plasmabots, the pterodactyls
   and the red plants of Veldin, and a falling robot part.

   The follow camera begins at follow_camera_hero_target and is all the rest. Its state is FollowCameraState
   (structs/camera.h). follow_camera_update (camera_modes_and_scripts.c) first moves it with the platform under the hero
   (apply_follow_camera_translation), and then runs three functions, in this order:

   1. follow_camera_apply_overrides: what the state of the hero asks for (distance, height, turning by itself).
   2. follow_camera_springs: where the hero is, eased; the point looked at and the point the camera orbits. While the
      hero jumps the height is held still or moved evenly (enum FollowCameraMode).
   3. update_follow_camera_pose: turn by the stick, stay out of walls, place the camera and build its view.

   Then follow_camera_approach clears all that was asked for. Scripts ask through the setters in the middle of the file
   (follow_camera_set_distance and those after it), each frame again. docs/game/camera.md has the whole picture.
   Starts at 0x002E1660 (was vendor_002E1660.c). */
#include "common.h"
#include "callees.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/usage_stats.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "game/system/memcard.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/collision_queries.h"
#include "overlays/shared/follow_camera_angle_blend.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/cuboid.h"
#include "structs/pad.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/path.h"
#include "structs/point_light.h"
#include "structs/target_info.h"
#include "structs/world_quad.h"
#include "enums/game_mode.h"
#include "enums/ground_type.h"
#include "enums/level.h"
#include "pvars/hydro_faucet.h"
#include "enums/help_record.h"
extern char g_hero[];
extern u8 hero_gravity_dir[];
extern char hero_pos[];
extern char g_controller_state[];
extern float g_controller_state_analog;
extern char g_hero_moby[];
extern int hero_control_mode;
extern int hero_current_state;
extern unsigned char hero_vehicle_mode NOT_SDA;
extern char pad_held[];

extern char hero_globals_base[];
extern float g_frame_time MACRO_ADDR;
extern Moby *moby_array_start_r __asm__("D_L00_00160098") MACRO_ADDR;

/* ---- Hydrodisplacer ---- */

/* The part of HydrodisplacerVars (nanotech_ball_and_suck_cannon.c) that this file uses. */
typedef struct HydroDripVars {
    s32 wait; /* 0x00 */
    s32 drop_timer; /* 0x04 frames until the next drop */
} HydroDripVars;

/* Lets drops fall from the Hydrodisplacer m, one every 5 to 15 ticks. They keep most of the hero's movement. */
void emit_hydrodisplacer_effect(Moby *m) {
    HydroDripVars *vars = (HydroDripVars *)m->pvars;
    float pos[4];
    float velocity[4];
    Hero *hero;
    float speed;
    if (fast_dec_timer(&vars->drop_timer)) {
        moby_point_position(m, 0, pos);
        speed = random_float_between(g_frame_time, g_frame_time * 3.0f);
        vec_scale_to_length(velocity, &m->rot_row1, -speed);
        hero = (Hero *)g_hero;
        velocity[0] += hero->motion.displacement.f[0] * 0.8f;
        velocity[1] += hero->motion.displacement.f[1] * 0.8f;
        velocity[2] +=
            hero->motion.displacement.f[2] + random_float_between(g_frame_time * -0.5f, g_frame_time + g_frame_time);
        spawn_drop_particle(pos, velocity, 2, random_int_between(90, 120));
        vars->drop_timer = random_int_between(scale_ticks(5), scale_ticks(15));
    }
}

/* Whether the Hydrodisplacer can work on the pad the hero stands on: with a full tank the pool must be low, with an
   empty one high.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/002df730.c, FUN_L00_002e02e0. */
s32 can_use_hydrodisplacer_pad(void) {
    Hero *hero = (Hero *)g_hero;
    Moby *pool = moby_array_start_r;
    Moby *pad = hero->ground_moby;
    u8 tank_full = hero->hydro_tank_full;
    pool += ((HydroFaucetVars *)pad->pvars)->water;
    if (!tank_full) {
        if (pool->command & POOL_IS_HIGH)
            return 1;
    } else {
        if (pool->command & POOL_IS_LOW)
            return 1;
    }
    return 0;
}
/* The end of the function above, which the tools took for one of its own. */
INCLUDE_ASM("asm/overlays", func_L00_002E17D4);
extern int scripted_camera_move_active MACRO_ADDR;
extern int gFadeLvl SDATA(gFadeLvl);

/* Moby.state of the Hydrodisplacer while the camera is at the water (nanotech_ball_and_suck_cannon.c has them all) */
#define HYDRO_SHOWS_WATER 4

/* Ends the use of the Hydrodisplacer m: gives the camera back if it was at the water, and makes the hero idle. */
void end_hydrodisplacer_interaction(Moby *m) {
    if (m->state == HYDRO_SHOWS_WATER) {
        scripted_camera_move_active = 0;
        gFadeLvl = 0;
        pose_camera_end(3);
    }
    if (((Hero *)g_hero)->state.control_mode == HERO_MODE_HYDRODISPLACER) {
        HeroEnterMoveState(HERO_STATE_IDLE, 1);
    }
}

/* ---- The Pilot's Helmet ---- */

/* Pilot's Helmet (MOBY_CLASS_PILOTS_HELMET) */
typedef struct PilotsHelmetVars {
    s32 scene; /* 0x00 plays when the hero takes it, -1 none (an error of the level) */
    s32 switch_moby; /* 0x04 number of the moby that counts as done with it, -1 none */
} PilotsHelmetVars;

/* Moby.state */
enum PilotsHelmetState {
    HELMET_STARTS = 0,
    HELMET_WAITS = 1, /* for the hero to come near */
    HELMET_SCENE = 2,
    HELMET_TAKEN = 3
};

extern u8 pilots_helmet_missing_cutscene_format[];
extern u8 pilots_helmet_already_owned_message[];
extern u8 pilots_helmet_missing_segment_switch_format[];
extern u8 pilots_helmet_acquired_message[];
extern s32 level_game_mode MACRO_ADDR;
extern s32 banner_frames_left MACRO_ADDR;
extern u16 pilots_helmet_help_record[]; /* its first field: how often the message was shown */
extern Moby *moby_array_start SDATA(moby_array_start);
extern CheckpointState current_level_state;
extern CheckpointState checkpoint_level_state;
extern u8 mission_state[] MACRO_ADDR;
extern short g_current_level_index SDATA(g_current_level_index);
extern u8 saved_mission_state[];
extern s32 g_hero_pending_item_2[];
extern u8 item_available[];

extern void draw_pickup_glow_r(void *) __asm__("func_L00_002E1C38");

/* Pilot's Helmet: one frame. It turns and glitters until the hero comes within 3 of it sideways and 2 in height, while
   alive. Then its scene plays, the hero gets it, and the game is saved.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e03a0. */
void pilots_helmet_update(Moby *m) {
    PilotsHelmetVars *vars = (PilotsHelmetVars *)m->pvars;
    char *hero;

    m->rot.z = FastAddRots(m->rot.z, g_frame_time * DEG(90));
    switch (m->state) {
        case HELMET_STARTS:
            start_infobot_sparkles(m);
            if (vars->scene == -1)
                STUB_printf(pilots_helmet_missing_cutscene_format, (s16)m->save_id);
            if (item_available[ITEM_PILOTS_HELMET]) {
                STUB_printf(pilots_helmet_already_owned_message);
                DeleteMoby(m);
                return;
            }
            m->state = HELMET_WAITS;
            m->pos.z += 1.0f;
            break;
        case HELMET_WAITS:
            draw_pickup_glow_r(m);
            hero = hero_pos;
            if (vec_distance_xy(&m->pos, hero) < 3.0f) {
                hero -= 128; /* KEPT: from hero_pos back to the start of g_hero */
                if (absolute_float(m->pos.z - ((Hero *)hero)->motion.pos.f[2]) < 2.0f && ((Hero *)hero)->health.hp) {
                    m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    if (vars->scene != -1)
                        start_scene(vars->scene);
                    else
                        STUB_printf(pilots_helmet_missing_cutscene_format, (s16)m->save_id);
                    m->state = HELMET_SCENE;
                }
            }
            break;
        case HELMET_SCENE:
            if (level_game_mode == GAME_MODE_CUTSCENE)
                return;
            STUB_printf(pilots_helmet_acquired_message);
            queue_dialogue_message(TEXT_FOUND_PILOTS_HELMET, -1);
            banner_frames_left = 180;
            grant_inventory_item(ITEM_PILOTS_HELMET, 1);
            if (pilots_helmet_help_record[0] == 0)
                help_request(HELP_GOT_PILOTS_HELMET, HELP_RECORD_GOT_PILOTS_HELMET);
            if (vars->switch_moby != -1) {
                /* The other moby stays killed after the hero dies: at once, and from the checkpoint when its mission
                   is done or it has none. */
                current_level_state.mobys.killed[(s16)(moby_array_start)[vars->switch_moby].save_id] =
                    (moby_array_start)[vars->switch_moby].mission + 2;
                if ((moby_array_start)[vars->switch_moby].mission == MISSION_NONE ||
                    (mission_state[(moby_array_start)[vars->switch_moby].mission] != MISSION_DONE &&
                     saved_mission_state[(moby_array_start)[vars->switch_moby].mission +
                                         (*(s32 *)&g_current_level_index) * 16] == MISSION_DONE)) {
                    checkpoint_level_state.mobys.killed[(s16)(moby_array_start)[vars->switch_moby].save_id] =
                        (moby_array_start)[vars->switch_moby].mission + 2;
                }
            } else {
                STUB_printf(pilots_helmet_missing_segment_switch_format, (s16)m->save_id);
            }
            if (m->mission != MISSION_NONE)
                mission_set_done(m->mission);
            g_hero_pending_item_2[0] = ITEM_PILOTS_HELMET;
            m->state = HELMET_TAKEN;
            break;
        case HELMET_TAKEN:
            memcard_Save(0, -1);
            DeleteMoby(m);
            break;
    }
}
extern float g_debug_camera[]; /* gCameraLvl.pos */

extern int truncate_float_to_s32(float);
/* KEPT: the callers in this file want the prototype with the size first. */
extern unsigned char *spawn_timed_sprite_particle_r(float size, void *pos, int color, unsigned char spin, int type,
                                                    int blends, int life, int mode) __asm__("func_L00_00273E08");

#define PICKUP_GLOWS 4

/* Variables of a pickup from 0x10 on: the four sprites that turn behind it. */
typedef struct PickupGlowVars {
    u8 own[16]; /* the variables of the pickup itself */
    f32 spin[PICKUP_GLOWS]; /* 0x10 a turn is 255 */
    f32 spin_speed[PICKUP_GLOWS]; /* 0x20 per frame */
    s32 timer[PICKUP_GLOWS]; /* 0x30 frames left of the change of colour */
    f32 size[PICKUP_GLOWS]; /* 0x40 */
} PickupGlowVars;

/* Draws the four sprites that turn behind a pickup, each a little further from the camera than the one before. Their
   alpha goes down and up again in 255 ticks. start_infobot_sparkles sets the variables up.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e0788.
   */
void draw_pickup_glow(char *p) {
    float pos[8]; /* pos[4] on: the step to the next sprite */
    PickupGlowVars *vars = (PickupGlowVars *)((Moby *)p)->pvars;
    float *spin;
    int *timer;
    int left, i, color, angle;
    float turned, phase;
    i = 0;
    p += 16; /* KEPT: to Moby.pos; retail moves the pointer itself */
    FastVecSub(pos, g_debug_camera, (float *)p);
    timer = vars->timer;
    spin = vars->spin;
    vec_scale_to_length(pos, pos, -0.3f);
    vec_scale_to_length(&pos[4], pos, 0.1f);
    FastVecAdd(pos, pos, p);
    for (left = PICKUP_GLOWS - 1; left >= 0; left--) {
        turned = *spin + vars->spin_speed[i];
        *spin = turned;
        if (turned >= 255.0f) {
            *spin = turned - 255.0f;
        } else if (turned <= 0.0f) {
            *spin = turned + 255.0f;
        }
        if (fast_dec_timer(timer)) {
            vars->timer[i] = scale_ticks(255);
        }
        timer++;
        phase = IntToFloat(scale_ticks(255) - vars->timer[i]);
        phase = phase / (float)scale_ticks(255);
        color = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - phase));
        angle = truncate_float_to_s32(*spin++);
        spawn_timed_sprite_particle_r(vars->size[i], pos, color, angle, 53, 1, 2, 0);
        i++;
        FastVecAdd(pos, pos, &pos[4]);
    }
}

/* ---- Electric beams ----

   Up to three beams at once, each held by the moby that makes it: a robot of the first visit to Veldin, a Plasmabot, or
   a turret on Oltanis. A beam is two strands from its origin to its end: a wave that stands up, and one that turns
   around the line and trembles. Each strand is drawn as a bright band in a wide faint one.

   The owner takes a slot (register_beam_slot) and gives the beam its place each frame
   (set_beam_origin_transform_and_endpoint). One more moby of the level goes through the slots each frame: it calls
   update_beam_slot, sets BEAM_STALE, and frees a slot that is still stale the next time. So a beam ends by
   itself when its owner does not place it any more. */

#define BEAM_SLOTS 3
#define BEAM_POINTS 20 /* of a strand; the last one is not moved */

/* beam_slot_state */
enum BeamState {
    BEAM_FREE = 0,
    BEAM_TAKEN = 1, /* has no place yet */
    BEAM_PLACED = 2, /* the next update lays out its strands */
    BEAM_RUNS = 3,
    BEAM_STALE = 4 /* drawn, and not placed again since */
};

/* beam_endpoint_effect_flags */
#define BEAM_LIGHTS_ORIGIN 1
#define BEAM_LIGHTS_TIP 2

/* All by slot. */
extern s32 beam_slot_state[] MACRO_ADDR;
extern s32 beam_amplitude_phase[] MACRO_ADDR;
extern s32 beam_twist_phase[] MACRO_ADDR;
extern s32 beam_swell_phase[] MACRO_ADDR;
extern s32 beam_endpoint_light[] MACRO_ADDR;
extern s32 beam_tip_light[] MACRO_ADDR;
extern s32 beam_endpoint_effect_flags[] MACRO_ADDR;
extern s32 beam_endpoint_spark_tag_mode[] MACRO_ADDR;
extern s32 beam_texture_scroll[] MACRO_ADDR;
extern s32 beam_slot_id[] MACRO_ADDR;

/* Takes a free beam slot for moby id. lights is BEAM_LIGHTS_*; with spark_style 1 the big sparks at the ends stay at
   the places in the variables of the moby (FLICKER_AT_PVARS_D0 and _1F0). Returns 1 when it has a slot, now or
   already, and 0 when all three are taken.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e1f28. */
s32 register_beam_slot(s32 id, s32 lights, s32 spark_style) {
    s32 i, slot;
    for (i = 0; i < BEAM_SLOTS; i++) {
        if (beam_slot_id[i] == id)
            return 1;
    }
    for (slot = 0; slot < BEAM_SLOTS; slot++) {
        if (beam_slot_id[slot] == 0) {
            beam_slot_id[slot] = id;
            beam_amplitude_phase[slot] = 0;
            beam_twist_phase[slot] = 0;
            beam_swell_phase[slot] = 0;
            beam_endpoint_light[slot] = -1;
            beam_tip_light[slot] = -1;
            beam_endpoint_effect_flags[slot] = lights;
            beam_endpoint_spark_tag_mode[slot] = spark_style;
            beam_texture_scroll[slot] = 0;
            beam_slot_state[slot] = BEAM_TAKEN;
            return 1;
        }
    }
    return 0;
}

/* Frees the beam slot that belongs to moby id, with its two lights. Returns 1 if there was one. */
int release_beam_slot_by_id(int id) {
    unsigned int i;
    for (i = 0; (int)i < BEAM_SLOTS; i++) {
        if (beam_slot_id[i] == id) {
            beam_slot_state[i] = BEAM_FREE;
            beam_slot_id[i] = 0;
            if (beam_endpoint_light[i] != -1) {
                release_point_light_slot(beam_endpoint_light[i]);
                beam_endpoint_light[i] = -1;
            }
            if (beam_tip_light[i] != -1) {
                release_point_light_slot(beam_tip_light[i]);
                beam_tip_light[i] = -1;
            }
            return 1;
        }
    }
    return 0;
}
/* Frees beam slot i, with its two lights. */
void release_beam_slot(int i) {
    int light;
    light = beam_endpoint_light[i];
    beam_slot_state[i] = BEAM_FREE;
    beam_slot_id[i] = 0;
    if (light != -1) {
        release_point_light_slot(light);
        beam_endpoint_light[i] = -1;
    }
    if (beam_tip_light[i] != -1) {
        release_point_light_slot(beam_tip_light[i]);
        beam_tip_light[i] = -1;
    }
}

/* Where a beam starts and which way it points: the matrix of the moby's attachment point. */
typedef struct BeamOrigin {
    Vec4 axis[3]; /* 0x00 */
    Vec4 pos; /* 0x30 */
} BeamOrigin;
extern BeamOrigin beam_transforms[];
extern Vec4 beam_endpoints[];

/* Places the beam of moby id for this frame: from the matrix origin to the point end. Returns 0 when it has no slot. */
int set_beam_origin_transform_and_endpoint(int id, void *origin, void *end) {
    int i;
    for (i = 0; i < BEAM_SLOTS; i++) {
        if (id == beam_slot_id[i]) {
            if (beam_slot_state[i] == BEAM_TAKEN)
                beam_slot_state[i] = BEAM_PLACED;
            else if (beam_slot_state[i] == BEAM_STALE)
                beam_slot_state[i] = BEAM_RUNS;
            FastMemCopy(&beam_transforms[i], origin, sizeof(BeamOrigin));
            qcopy(&beam_endpoints[i], end);
            return 1;
        }
    }
    return 0;
}
extern Vec4 beam_origins_r[][4] __asm__("D_L00_001E70A0"); /* BeamOrigin.pos of each slot */
extern Vec4 beam_tip_positions_r[] __asm__("D_L00_001E7160"); /* where point 18 of the wave is */
extern Vec4f beam_strand_points_r[][BEAM_POINTS] __asm__("D_L00_001E7190"); /* two for each slot */
extern PointLight level_point_lights[];
extern char veldin1_zero_vec_r[] __asm__("D_L00_0015F660") MACRO_ADDR;
/* KEPT: the phases as floats; register_beam_slot sets them to 0 with integer stores. */
extern float beam_wave_phase_r[] __asm__("D_L00_00161CD8") MACRO_ADDR;
extern float beam_twist_phase_r[] __asm__("D_L00_00161CE8") MACRO_ADDR;
extern float beam_swell_phase_r[] __asm__("D_L00_00161CF8") MACRO_ADDR;
extern float beam_endpoint_light_radius_gp SDATA(beam_endpoint_light_radius_gp);

extern Particle *spawn_flicker_particle_r(void *, void *, int, int) __asm__("func_L00_002757E8");

/* One frame of the beam in slot idx: moves the points of its two strands, makes sparks at both ends, and keeps the
   lights there that it asked for. The points are along the line from the origin to the end: x is how far, y and z how
   far beside it. */
void update_beam_slot(int unused, int idx) {
    Vec4 beam;
    Vec4 dir;
    Vec4 side;
    Vec4 up;
    Vec4 from;
    Vec4 whole;
    Vec4 tip;
    Vec4 velocity;
    Vec4 pos;
    int wave = idx * 2;
    int twist = wave + 1;
    float step;
    float wave_step;
    float one;
    Vec4f *point;
    int i;
    int j;
    int n;

    FastVecSub(&beam, &beam_endpoints[idx], &beam_origins_r[idx]);
    step = FastVecLength(&beam) / 20.0f;
    if (beam_slot_state[idx] == BEAM_PLACED) {
        beam_slot_state[idx] = BEAM_RUNS;
        for (i = 0; i < BEAM_POINTS; i++) {
            Vec4f *a = &beam_strand_points_r[wave][i];
            Vec4f *b = &beam_strand_points_r[twist][i];

            a->x = step * (float)i;
            a->y = a->z = 0.0f;
            a->w = 1.0f;
            b->x = step * (float)i;
            b->y = b->z = 0.0f;
            b->w = 1.0f;
        }
    }
    beam_wave_phase_r[idx] = FastAddRots(beam_wave_phase_r[idx], DEG(10));
    beam_twist_phase_r[idx] = FastSubRots(beam_twist_phase_r[idx], DEG(46));
    beam_swell_phase_r[idx] = FastAddRots(beam_swell_phase_r[idx], 0.05236f);
    /* The first strand: two waves on its length, higher towards the end (0.1 to 0.4). */
    wave_step = 360.0f / (IntToFloat(BEAM_POINTS) * 0.5f) * DEG_TO_RAD;
    for (j = 0; j < BEAM_POINTS - 1; j++) {
        float number = (float)j;
        float height = IntToFloat(j) / IntToFloat(BEAM_POINTS) * 0.3f + 0.1f;
        Vec4f *p = &beam_strand_points_r[wave][j];

        height = height * FastSin(normalize_angle(beam_wave_phase_r[idx] + number * wave_step));
        p->y = 0.0f;
        p->w = 1.0f;
        p->z = height;
        p->x = step * number;
    }
    /* Where its last point is in the level: the tip, with the light and the sparks. */
    qcopy_nc(&from, &beam_origins_r[idx]);
    one = 1.0f;
    FastVecSub(&whole, &beam_endpoints[idx], &from);
    vec_scale_to_length(&dir, &whole, one);
    FastVecCross(&side, &dir, hero_gravity_dir);
    vec_scale_to_length(&side, &side, -1.0f);
    FastVecCross(&up, &side, &dir);
    transform_vector(&tip, &beam_strand_points_r[wave][BEAM_POINTS - 2], &dir);
    qcopy(&beam_tip_positions_r[idx], &tip);
    /* The second strand turns 57 degrees from point to point, and its height swells and trembles. */
    point = beam_strand_points_r[twist];
    for (n = 0; n < BEAM_POINTS - 1; n++) {
        float number = (float)n;
        float turn;
        float swell;
        float a;
        float b;
        float c;

        point->z = 0.0f;
        turn = normalize_angle(beam_twist_phase_r[idx] + number * 0.99483764f);
        swell = normalize_angle(beam_swell_phase_r[idx] + number * 0.20944f);
        a = FastSin(swell) * 0.5f;
        b = FastSin(turn);
        c = randf_sym(0.0f, 0.2f);
        point->z += a * b + c;
        point->y = FastCos(turn) * 0.3f;
        point->w = 1.0f;
        point->x = step * number;
        point++;
    }
    {
        float one;
        float speed = random_float_between(0.01f, 0.05f);
        float angle;

        /* Small sparks fly from both ends; one frame in three there is a big one that stays. */
        one = 1.0f;
        angle = randf_sym(DEG(20), DEG(40));
        velocity.q = 0;
        velocity.f[0] = one;
        velocity.f[3] = one;
        velocity.f[0] = speed * FastCos(angle);
        velocity.f[1] = speed * FastSin(angle);
        transform_vector_by_basis(&velocity, &velocity, &beam_transforms[idx]);
        spawn_flicker_particle_r(&beam_transforms[idx].pos, &velocity, 127, beam_slot_id[idx]);
        if (random_integer_below(3) == 0) {
            Particle *spark;

            FastVecScale(&pos, &beam_transforms[idx], 0.3f);
            FastVecAdd(&pos, &pos, &beam_transforms[idx].pos);
            spark = spawn_flicker_particle_r(&pos, veldin1_zero_vec_r, 127, beam_slot_id[idx]);
            if (spark != 0) {
                FlickerData *flicker = (FlickerData *)spark->data;

                spark->size = 120000.0f;
                spark->timer = scale_ticks(4);
                flicker->inv_life = one / IntToFloat(spark->timer);
                flicker->color = 0x7F7F7F;
                if (beam_endpoint_spark_tag_mode[idx] == 1)
                    flicker->mode = FLICKER_AT_PVARS_D0;
            }
        }
        random_float_between(0.01f, 0.05f);
        random_spherical_offset(&velocity, 0.01f, 0.05f);
        spawn_flicker_particle_r(&tip, &velocity, 127, beam_slot_id[idx]);
        if (random_integer_below(3) == 0) {
            Particle *spark = spawn_flicker_particle_r(&tip, veldin1_zero_vec_r, 127, beam_slot_id[idx]);

            if (spark != 0) {
                FlickerData *flicker = (FlickerData *)spark->data;

                spark->size = 120000.0f;
                spark->timer = scale_ticks(4);
                flicker->inv_life = 1.0f / IntToFloat(spark->timer);
                flicker->color = 0x7F7F7F;
                if (beam_endpoint_spark_tag_mode[idx] == 1)
                    flicker->mode = FLICKER_AT_PVARS_1F0;
            }
        }
    }
    if (beam_endpoint_effect_flags[idx] != 0) {
        if (beam_endpoint_effect_flags[idx] & BEAM_LIGHTS_ORIGIN) {
            qcopy(&pos, &beam_origins_r[idx]);
            pos.f[2] -= 0.25f;
            if (beam_endpoint_light[idx] == -1) {
                beam_endpoint_light[idx] =
                    allocate_float_color_point_light_slot(&pos, beam_endpoint_light_radius_gp, 0.0f, 1.0f, 1.0f, 2.0f);
            }
            if (beam_endpoint_light[idx] >= 0) {
                PointLight *light = &level_point_lights[beam_endpoint_light[idx]];

                qcopy(&light->pos, &pos);
                light->pos.w = beam_endpoint_light_radius_gp;
            }
        }
        if (beam_endpoint_effect_flags[idx] & BEAM_LIGHTS_TIP) {
            tip.f[2] += 0.5f;
            if (beam_tip_light[idx] == -1) {
                beam_tip_light[idx] =
                    allocate_float_color_point_light_slot(&tip, beam_endpoint_light_radius_gp, 0.0f, 1.0f, 1.0f, 2.0f);
            }
            if (beam_tip_light[idx] >= 0) {
                PointLight *light = &level_point_lights[beam_tip_light[idx]];

                qcopy(&light->pos, &tip);
                light->pos.w = beam_endpoint_light_radius_gp;
            }
        }
    }
}
extern float beam_texture_scroll_r[] __asm__("D_L00_00161D48") MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern Vec4 beam_strands[][BEAM_POINTS]; /* two for each slot */

extern void draw_beam_endpoint_quads_with_glow(int, int);
extern void draw_beam_strand_with_glow(int, int, void *, int, int, int);

/* Variables of the moby that draws all beams. */
typedef struct BeamDrawerVars {
    s32 glow_texture; /* 0x00 effect texture, less 40 */
    s32 texture; /* 0x04 the same */
} BeamDrawerVars;

/* Draw callback of the moby that looks after the beams: scrolls the texture of each beam and draws it. */
void draw_active_beam_slots(Moby *m) {
    BeamDrawerVars *vars = (BeamDrawerVars *)m->pvars;
    int i;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    for (i = 0; i < BEAM_SLOTS; i++) {
        float scroll;
        int texture, glow_texture;
        int wave, twist;
        if (beam_slot_id[i] == 0 || beam_slot_state[i] < BEAM_PLACED)
            continue;
        wave = i << 1;
        twist = wave + 1;
        scroll = beam_texture_scroll_r[i] - frame_scale * 0.2f;
        beam_texture_scroll_r[i] = scroll;
        if (scroll <= -8.0f)
            beam_texture_scroll_r[i] = scroll + 8.0f;
        draw_beam_endpoint_quads_with_glow(beam_slot_id[i], i);
        texture = vars->texture + 40;
        glow_texture = vars->glow_texture + 40;
        draw_beam_strand_with_glow(texture, glow_texture, &beam_strands[wave], 128, 64, i);
        draw_beam_strand_with_glow(texture, glow_texture, &beam_strands[twist], 48, 16, i);
    }
}

extern struct {
    Vec4 up; /* BeamOrigin.axis[1] */
    Vec4 pad;
    Vec4 pos;
    Vec4 next;
} l00_beam_strand_axis_and_origin_slots[]; /* beam_transforms, from its second row on */
extern long GetEffectTex_v(int) __asm__("func_001F4868");

/* KEPT: WorldQuad with other types for some fields, which the order of the stores needs. */
struct GeometryQuad {
    Vec4 positions[4];
    u32 colors[4];
    f32 texture_coordinates[4][2];
    struct {
        u64 value;
    } clamp;
    u64 texture;
    u64 tex1;
    u64 alpha;
};

/* Draws a strand of beam `slot` along its 20 points: 18 quads that face the camera, each with a fainter one twice as
   wide. They get narrower towards the end. The first quad of the strand fades in. The beams of the Plasmabots are half
   as wide. */
void draw_beam_strand_with_glow(int texture_id, int glow_texture_id, void *points, int alpha, int glow_alpha,
                                int slot) {
    struct GeometryQuad quads[2]; /* the beam, and its glow */
    Vec4 width, glow_width;
    Vec4 basis[4];
    Vec4 transform[4];
    Vec4 direction, from, to;
    float zero, half_width, uv_offset;
    int color, glow_color;
    int i;

    quads[0].texture = GetEffectTex_v(texture_id);
    color = (alpha << 24) | 0x7F7F7F;
    quads[0].alpha = GS_BLEND_FIXED(0x80) | GS_BLEND_ADD;
    quads[0].tex1 = GS_TEX1_SMOOTH;
    quads[0].clamp.value = 0;
    quads[0].colors[0] = quads[0].colors[1] = quads[0].colors[2] = quads[0].colors[3] = color;
    quads[1].texture = GetEffectTex_v(glow_texture_id);
    *(int *)&quads[1].texture_coordinates[0][1] = 0;
    glow_color = (glow_alpha << 24) | 0x7F4040;
    zero = quads[1].texture_coordinates[0][1];
    uv_offset = *(float *)&beam_texture_scroll[slot];
    quads[1].colors[0] = quads[1].colors[1] = quads[1].colors[2] = quads[1].colors[3] = glow_color;
    quads[1].alpha = quads[0].alpha;
    quads[1].tex1 = quads[0].tex1;
    quads[1].clamp.value = quads[0].clamp.value;
    quads[1].texture_coordinates[0][0] = 1.0f;
    quads[1].texture_coordinates[1][0] = 1.0f;
    quads[1].texture_coordinates[1][1] = 1.0f;
    quads[1].texture_coordinates[2][0] = 0.0f;
    quads[1].texture_coordinates[2][1] = 0.0f;
    quads[1].texture_coordinates[3][0] = 0.0f;
    quads[1].texture_coordinates[3][1] = 1.0f;
    quads[0].texture_coordinates[1][0] = quads[0].texture_coordinates[0][0] = uv_offset + zero;
    quads[0].texture_coordinates[0][1] = zero;
    quads[0].texture_coordinates[1][1] = 1.0f;
    quads[0].texture_coordinates[3][0] = quads[0].texture_coordinates[2][0] = uv_offset + 1.0f;
    quads[0].texture_coordinates[2][1] = zero;
    quads[0].texture_coordinates[3][1] = 1.0f;
    half_width = 0.6f;
    if (((struct Moby *)beam_slot_id[slot])->oclass == MOBY_CLASS_PLASMABOT_28)
        half_width = 0.3f;
    width.q = 0;
    glow_width.q = 0;
    glow_width.f[2] = half_width + half_width;
    width.f[3] = 1.0f;
    width.f[2] = half_width;
    glow_width.f[3] = 1.0f;

    qcopy(&basis[0], &l00_beam_strand_axis_and_origin_slots[slot].up);
    FastVecSub((float *)&basis[1], g_debug_camera, (float *)&l00_beam_strand_axis_and_origin_slots[slot].pos);
    FastVecScale(&basis[1], &basis[1], 1.0f);
    FastVecCross(&basis[2], &basis[1], &basis[0]);
    vec_scale_to_length(&basis[2], &basis[2], 1.0f);
    FastVecCross(&basis[0], &basis[2], &basis[1]);
    qcopy(&basis[3], &l00_beam_strand_axis_and_origin_slots[slot].pos);
    qcopy(&transform[3], &l00_beam_strand_axis_and_origin_slots[slot].pos);
    FastVecSub((float *)&direction, (float *)&beam_endpoints[slot], (float *)&transform[3]);
    vec_scale_to_length(&transform[0], &direction, 1.0f);
    FastVecCross(&transform[1], &transform[0], (char *)&hero_gravity_dir);
    vec_scale_to_length(&transform[1], &transform[1], -1.0f);
    FastVecCross(&transform[2], &transform[1], &transform[0]);

    qcopy(&quads[0].positions[0], &width);
    FastVecScale(&quads[0].positions[1], &quads[0].positions[0], -1.0f);
    qcopy(&quads[1].positions[0], &glow_width);
    FastVecScale(&quads[1].positions[1], &quads[1].positions[0], -1.0f);
    transform_vector(&from, &((Vec4 *)points)[0], &transform);
    transform_vector(&to, &((Vec4 *)points)[1], &transform);
    FastVecSub((float *)&basis[0], (float *)&to, (float *)&from);
    vec_scale_to_length(&basis[0], &basis[0], 1.0f);
    FastVecSub((float *)&basis[1], g_debug_camera, (float *)&from);
    FastVecCross(&basis[2], &basis[1], &basis[0]);
    vec_scale_to_length(&basis[2], &basis[2], 1.0f);
    FastVecCross(&basis[1], &basis[0], &basis[2]);
    qcopy(&basis[3], &from);
    transform_vector(&quads[0].positions[0], &quads[0].positions[0], &basis);
    transform_vector(&quads[0].positions[1], &quads[0].positions[1], &basis);
    transform_vector(&quads[1].positions[0], &quads[1].positions[0], &basis);
    transform_vector(&quads[1].positions[1], &quads[1].positions[1], &basis);

    i = 1;
    do {
        float taper, scroll;
        qcopy(&quads[0].positions[2], &width);
        FastVecScale(&quads[0].positions[3], &quads[0].positions[2], -1.0f);
        qcopy(&quads[1].positions[2], &glow_width);
        FastVecScale(&quads[1].positions[3], &quads[1].positions[2], -1.0f);
        transform_vector(&from, &((Vec4 *)points)[i], &transform);
        transform_vector(&to, &((Vec4 *)points)[i + 1], &transform);
        FastVecSub((float *)&basis[0], (float *)&to, (float *)&from);
        vec_scale_to_length(&basis[0], &basis[0], 1.0f);
        FastVecSub((float *)&basis[1], g_debug_camera, (float *)&from);
        FastVecCross(&basis[2], &basis[1], &basis[0]);
        vec_scale_to_length(&basis[2], &basis[2], 1.0f);
        FastVecCross(&basis[1], &basis[0], &basis[2]);
        qcopy(&basis[3], &from);
        transform_vector(&quads[0].positions[2], &quads[0].positions[2], &basis);
        transform_vector(&quads[0].positions[3], &quads[0].positions[3], &basis);
        transform_vector(&quads[1].positions[2], &quads[1].positions[2], &basis);
        transform_vector(&quads[1].positions[3], &quads[1].positions[3], &basis);
        if (i == 1) {
            int saved_color = quads[0].colors[0];
            int saved_glow_color = quads[1].colors[0];
            quads[0].colors[0] = quads[0].colors[1] = 0xFFFFFF;
            quads[1].colors[0] = quads[1].colors[1] = 0x7F4040;
            draw_world_quad(&quads[0], 0, 0);
            draw_world_quad(&quads[1], 0, 0);
            quads[0].colors[0] = quads[0].colors[1] = quads[0].colors[2] = quads[0].colors[3] = saved_color;
            quads[1].colors[0] = quads[1].colors[1] = quads[1].colors[2] = quads[1].colors[3] = saved_glow_color;
        } else {
            draw_world_quad(&quads[0], 0, 0);
            draw_world_quad(&quads[1], 0, 0);
        }
        qcopy(&quads[0].positions[0], &quads[0].positions[2]);
        qcopy(&quads[0].positions[1], &quads[0].positions[3]);
        qcopy(&quads[1].positions[0], &quads[1].positions[2]);
        qcopy(&quads[1].positions[1], &quads[1].positions[3]);
        taper = cubic_hermite_scalar(-1.0f, zero, 1.0f, zero, IntToFloat(i) / IntToFloat(20));
        scroll = beam_texture_scroll_r[slot];
        quads[0].texture_coordinates[0][0] = scroll + zero;
        quads[0].texture_coordinates[0][1] = zero;
        quads[0].texture_coordinates[1][0] = scroll + zero;
        quads[0].texture_coordinates[1][1] = 1.0f;
        quads[0].texture_coordinates[2][0] = scroll + 1.0f;
        quads[0].texture_coordinates[2][1] = zero;
        quads[0].texture_coordinates[3][0] = scroll + 1.0f;
        quads[0].texture_coordinates[3][1] = 1.0f;
        width.f[2] = half_width + (0.05f - half_width) * taper;
        glow_width.f[2] = width.f[2] + width.f[2];
        i++;
    } while (i < 19);
}
extern Vec4 beam_origins[][4]; /* BeamOrigin.pos of each slot */
extern Vec4 beam_tip_positions[];
extern f32 beam_endpoint_quad_local_vertices[4][4];
extern u8 g_debug_camera_r[] __asm__("D_L00_00166EC0");

#define BEAM_GLOW_COLOR 0x607F4040
/* KEPT: signed; as u32 the constants are loaded in another way. */
#define QUAD_COLOR(corner) (*(s32 *)&quad.color[corner])

/* Draws the light at both ends of beam idx: a white quad that trembles, and a faint blue one three times as big. Both
   face the camera.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e3388. */
void draw_beam_endpoint_quads_with_glow(s32 unused, s32 idx) {
    WorldQuad quad;
    Vec4 axis[4]; /* to the camera, to the side, up; and the place */
    Vec4 tremble;
    f32 size;
    s32 i;
    s32 j;

    qcopy(&axis[3], &beam_origins[idx]);
    axis[3].f[3] = 1.0f;
    FastVecSub(&axis[0], g_debug_camera_r, &axis[3]);
    vec_scale_to_length(&axis[0], &axis[0], 1.0f);
    FastVecCross(&axis[1], &axis[0], hero_gravity_dir);
    vec_scale_to_length(&axis[1], &axis[1], -1.0f);
    FastVecCross(&axis[2], &axis[1], &axis[0]);
    quad.tex0 = GetEffectTex_v(11);
    quad.alpha = GS_BLEND_FIXED(0xFF) | GS_BLEND_MIX;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    QUAD_COLOR(3) = -1;
    QUAD_COLOR(2) = -1;
    QUAD_COLOR(1) = -1;
    QUAD_COLOR(0) = -1;
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    size = random_float_between(0.3f, 0.325f);
    tremble.f[0] = randf_sym(0.0f, 0.05f);
    tremble.f[1] = randf_sym(0.0f, 0.05f);
    tremble.f[2] = randf_sym(0.0f, 0.05f);
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], beam_endpoint_quad_local_vertices[i], size);
        transform_vector(quad.corner[i], quad.corner[i], axis);
        FastVecAdd(quad.corner[i], quad.corner[i], &tremble);
    }
    draw_world_quad(&quad, 0, 0);
    quad.alpha = GS_BLEND_FIXED(0xFF) | GS_BLEND_ADD;
    QUAD_COLOR(3) = BEAM_GLOW_COLOR;
    QUAD_COLOR(2) = BEAM_GLOW_COLOR;
    QUAD_COLOR(1) = BEAM_GLOW_COLOR;
    QUAD_COLOR(0) = BEAM_GLOW_COLOR;
    for (j = 0; j < 4; j++) {
        FastVecScale(quad.corner[j], beam_endpoint_quad_local_vertices[j], size * 3.0f);
        transform_vector(quad.corner[j], quad.corner[j], axis);
    }
    draw_world_quad(&quad, 0, 0);

    /* The same at the tip, a little smaller. */
    qcopy(&axis[3], &beam_tip_positions[idx]);
    FastVecSub(&axis[0], g_debug_camera_r, &axis[3]);
    vec_scale_to_length(&axis[0], &axis[0], 1.0f);
    FastVecCross(&axis[1], &axis[0], hero_gravity_dir);
    vec_scale_to_length(&axis[1], &axis[1], -1.0f);
    FastVecCross(&axis[2], &axis[1], &axis[0]);
    size = random_float_between(0.2f, 0.225f);
    quad.alpha = GS_BLEND_FIXED(0xFF) | GS_BLEND_MIX;
    QUAD_COLOR(3) = -1;
    QUAD_COLOR(2) = -1;
    QUAD_COLOR(1) = -1;
    QUAD_COLOR(0) = -1;
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], beam_endpoint_quad_local_vertices[i], size);
        transform_vector(quad.corner[i], quad.corner[i], axis);
        FastVecAdd(quad.corner[i], quad.corner[i], &tremble);
    }
    draw_world_quad(&quad, 0, 0);
    quad.alpha = GS_BLEND_FIXED(0xFF) | GS_BLEND_ADD;
    QUAD_COLOR(3) = BEAM_GLOW_COLOR;
    QUAD_COLOR(2) = BEAM_GLOW_COLOR;
    QUAD_COLOR(1) = BEAM_GLOW_COLOR;
    QUAD_COLOR(0) = BEAM_GLOW_COLOR;
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], beam_endpoint_quad_local_vertices[i], size * 3.0f);
        transform_vector(quad.corner[i], quad.corner[i], axis);
    }
    draw_world_quad(&quad, 0, 0);
}

/* ---- Pterodactyl, red plant, falling part ---- */

/* Pterodactyl */
typedef struct PterodactylVars {
    u8 pad00[96];
    s32 path; /* 0x60 its number, -1 none */
    f32 height; /* 0x64 above the path */
    f32 start; /* 0x68 where on the path it starts, 0 to 1 */
    f32 point; /* 0x6C the point it is at; the fraction is the way to the next one */
    s32 closed; /* 0x70 the path is a ring */
    f32 speed; /* 0x74 points per frame */
} PterodactylVars;

enum PterodactylState { PTERODACTYL_STARTS = 0, PTERODACTYL_FLIES = 1 };

/* KEPT: LevelPath as numbers; the point n is at 4 + 4 * n. */
extern int *level_paths[];
extern float pterodactyl_path_speed_gp SDATA(pterodactyl_path_speed_gp);
extern float pterodactyl_scale_multiplier_gp SDATA(pterodactyl_scale_multiplier_gp);

extern void SamplePathAt_v(int *, float, int, void *, float *, int) __asm__("func_00215CA8");

/* Pterodactyl: one frame. It flies round and round on its path (LevelPath). At the end of each animation it may choose
   the other one: it always flaps (0) while it goes up, and glides (1) one time in three while it goes down.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e3a88. */
void pterodactyl_update(Moby *m) {
    PterodactylVars *vars = (PterodactylVars *)m->pvars;
    int *path = level_paths[vars->path];
    float old_z;
    switch (m->state) {
        case PTERODACTYL_STARTS:
            /* BUG: the path was looked up with -1 above, but nothing was read from it. */
            if (vars->path == -1) {
                DeleteMoby(m);
                return;
            }
            {
                float first_piece = fast_vec_dist(path + 4, path + 8);
                float first_to_last = fast_vec_dist(path + 4, path + *path * 4);
                /* In points a frame: right for the whole path only when its points are equally far apart. */
                vars->speed = pterodactyl_path_speed_gp * g_frame_time / first_piece;
                vars->closed = absolute_float(first_piece - first_to_last) < 0.1f;
            }
            vars->point = vars->start * (float)*path;
            m->state = PTERODACTYL_FLIES;
            m->scale *= pterodactyl_scale_multiplier_gp;
            m->update_dist = 255;
            /* fall through */
        case PTERODACTYL_FLIES:
            old_z = m->pos.z;
            SamplePathAt_v(path, vars->point, vars->closed, &m->pos, (float *)(&m->rot), 0);
            m->rot.y *= 0.5f;
            m->pos.z += vars->height;
            vars->point += vars->speed;
            if ((float)*path < vars->point)
                vars->point -= (float)*path;
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (old_z < m->pos.z || random_integer_below(3) != 0) {
                    if (m->next_seq)
                        MobyBlendAnimation(m, 0, 0, 10);
                } else {
                    if (m->next_seq != 1)
                        MobyBlendAnimation(m, 1, 0, 10);
                }
            }
            break;
    }
}

/* Red plant and green plant: rustles when the hero comes within 1 and moves faster than 2 per second. */
void red_plant_update(Moby *m) {
    if (fast_vec_dist(hero_pos, &m->pos) < 1.0f) {
        /* hero_pos + 128 is HeroMotion.displacement. */
        if (FastVecLength(hero_pos + 128) > g_frame_time + g_frame_time) {
            if (m->next_seq != 1) {
                MobyBlendAnimation(m, 1, 0, scale_ticks(6));
            }
        }
    }
    if (m->anim_flags & MOBY_ANIM_LOOPED) {
        if (m->next_seq == 1) {
            MobyBlendAnimation(m, 0, 0, scale_ticks(6));
        }
    }
}

/* A robot part that flies off and tumbles. */
typedef struct TumblingPartVars {
    Vec4A velocity; /* 0x00 */
    Vec4A spin; /* 0x10 turn per frame around x, y and z */
    f32 center[3]; /* 0x20 what it turns around, in the space of its model */
    f32 radius; /* 0x2C for collisions */
    s32 timer; /* 0x30 frames */
    s32 flags; /* 0x34 TUMBLING_PART_* */
    f32 gravity; /* 0x38 taken off velocity.z each frame */
} TumblingPartVars;

#define TUMBLING_PART_FADES 1 /* at the end, instead of an explosion */
#define TUMBLING_PART_GOLD_EXPLOSION 2 /* a smaller, gold one */

/* Moby.state */
enum TumblingPartState {
    TUMBLING_PART_ENDS = 0,
    TUMBLING_PART_FLIES = 1,
    TUMBLING_PART_EXPLODES = 2,
    TUMBLING_PART_FADING = 3
};

extern void spawn_explosion_v(void *, void *, void *, float, float, int, float, int, float, float, int, float, int,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");
extern int coll_sphere_s(void *, float, int, void *) __asm__("func_L00_001F10E0");

extern char veldin1_zero_vec[] MACRO_ADDR;
extern float coll_hit_normal[] NOT_SDA;

/* Tumbling part: one frame. It flies and turns until its timer ends, and then explodes or fades in 10 ticks. It bounces
   off what it touches: as fast as before, but flatter, and it then rolls the way it goes. */
void tumbling_part_update(Moby *m) {
    TumblingPartVars *vars = (TumblingPartVars *)m->pvars;
    float center[4];
    float turn[12];
    float new_center[4];
    float shift[4];
    float probe[4];
    float spin_matrix[16];
    float push[4];
    float axis[4];
    char *spin;
    float radius;
    float *normal;

    switch (m->state) {
        case TUMBLING_PART_ENDS:
            DeleteMoby(m);
            return;
        case TUMBLING_PART_FLIES:
            if (fast_dec_timer(&vars->timer)) {
                m->state = (vars->flags & TUMBLING_PART_FADES) ? TUMBLING_PART_FADING : TUMBLING_PART_EXPLODES;
                vars->timer = truncate_float_to_s32(scale_by_frame_scale_sq(10.0f));
                return;
            }
            break;
        case TUMBLING_PART_EXPLODES:
            transform_vector_by_basis(center, vars->center, &m->rot_row0);
            FastVecAdd(center, center, &m->pos);
            if (vars->flags & TUMBLING_PART_GOLD_EXPLOSION) {
                spawn_small_gold_explosion(m, center, -1, vars->radius * 0.5f, 0.0f);
            } else {
                float half = vars->radius * 0.5f;
                spawn_explosion_v(m, veldin1_zero_vec, center, 0.0f, 0.0f, 5, vars->radius, 3, half, 9.0f, 5, half, -1,
                                  0.0f, 0, 0, -1, 0);
            }
            DeleteMoby(m);
            return;
        case TUMBLING_PART_FADING:
            if (fast_dec_timer(&vars->timer)) {
                DeleteMoby(m);
                return;
            }
            m->alpha = truncate_float_to_s32((float)vars->timer / scale_by_frame_scale_sq(10.0f) * 128.0f);
            break;
    }
    /* Turn it around its centre: what the centre moved by goes back off its place. */
    spin = (char *)&vars->spin;
    euler_rotation_basis(turn, spin);
    transform_vector_by_basis(center, vars->center, &m->rot_row0);
    multiply_matrix3x3(&m->rot_row0, turn, &m->rot_row0);
    transform_vector_by_basis(new_center, vars->center, &m->rot_row0);
    FastVecSub(shift, new_center, center);
    FastVecSub(&m->pos.x, &m->pos.x, shift);
    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    radius = vars->radius;
    vars->velocity.z = vars->velocity.z - vars->gravity;
    transform_vector_by_basis(probe, vars->center, &m->rot_row0);
    FastVecAdd(probe, probe, &m->pos);
    if (coll_sphere_s(probe, radius, 0, m)) {
        float speed, into;
        normal = coll_hit_normal;
        vec_scale_to_length(normal, normal, 1.0f);
        speed = FastVecLength(&vars->velocity);
        into = FastVecDot(&vars->velocity, normal);
        if (into < 0.0f) {
            reflect_vector(&vars->velocity, &vars->velocity, normal);
            vec_scale_to_length(push, normal, into * 0.5f);
            FastVecAdd(&vars->velocity, &vars->velocity, push);
            vec_scale_to_length(&vars->velocity, &vars->velocity, speed);
            FastVecCross(axis, normal, &vars->velocity);
            vec_scale_to_length(axis, axis, 1.0f);
            build_quaternion_from_axis_angle(axis, axis, FastVecLength(spin));
            quaternion_to_matrix(axis, spin_matrix);
            matrix_to_euler(spin_matrix, spin);
        }
    }
}

/* ---- The follow camera: what it follows ----

   "Up" is a direction, because the hero can walk on walls with the Magneboots. Two are in use: CameraFollow.up_target
   is minus gravity now, CameraFollow.up goes to it on a spring. A place is split in its part along up_target ("the
   height", though it is a vector) and the rest, and the two follow the hero in their own way. */

/* What the follow camera follows: the hero's position. The camera is not used. */
void follow_camera_hero_target(char *camera, void *out) {
    qcopy(out, hero_pos);
}

extern int level_spheres MACRO_ADDR; /* LevelCuboid[] */
extern char coll_hit_position[];

/* If pos is in a camera volume, or less than radius from one that is a sphere, writes where a collision would have put
   it: out of the volume to collision_hit_point + 16 (coll_hit_position), and the point it touches to
   collision_hit_point. Returns 1 then. BUG: the test looks at the shape of the volume, but this takes each one for a
   sphere (assumed: the levels only have spheres).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e4180. */
int compute_follow_camera_radial_collision_positions(QuadCorner *pos, float radius) {
    QuadCorner point;
    QuadCorner away;
    char *sphere;
    char *center;
    char *pushed;
    float sphere_radius, scale;
    CameraVolume *volume;
    point = *pos;
    volume = (CameraVolume *)find_camera_collision_volume_for_point(&point, radius);
    if (volume != 0) {
        sphere = (char *)level_spheres + volume->number * sizeof(LevelCuboid);
        center = sphere + 48; /* KEPT: LevelCuboid.pos; with the field name the compiler adds it later */
        FastVecSub(away.f, pos->f, (float *)center);
        sphere_radius = FastVecLength(sphere);
        scale = 1.0f / FastVecLength(&away);
        pushed = coll_hit_position;
        FastVecScale(pushed, &away, (sphere_radius + radius) * scale);
        FastVecScale(pushed - 16, &away, sphere_radius * scale);
        FastVecAdd(pushed, pushed, center);
        FastVecAdd(pushed - 16, pushed - 16, center);
        return 1;
    }
    return 0;
}

/* Whether point is in a camera volume of the level. */
int test_follow_camera_point_in_collision_volume(QuadCorner *point) {
    QuadCorner copy;
    copy = *point;
    return find_camera_collision_volume_for_point(&copy, 0.0f) != 0;
}
extern char camera_view[]; /* gCameraLvl.follow, a CameraFollow */
extern char collision_hit_point_a[] __asm__("D_L00_00173F60");

/* The point on the ground under the hero, or the hero's own place when they stand. In the air it uses the distance the
   hero code measured (with near_only and below 30), else a line from just above the hero to 30 below. Returns 1 when
   it is sure, 0 when the line found the ground, -1 when there is none: then it is the hero's place. */
int compute_follow_camera_ground_aware_target_position(void *out, int near_only) {
    Vec4 pos, above, below, step;
    Hero *hero = (Hero *)g_hero;
    float distance;
    char *view = camera_view;

    if (hero->frames_off_ground.s == 0) {
        follow_camera_hero_target(*(char **)CAMERA_FROM(view, follow, current), out);
        return 1;
    }
    follow_camera_hero_target(*(char **)CAMERA_FROM(view, follow, current), &pos);
    distance = hero->ground_distance;
    if (distance >= 30.0f || near_only == 0) {
        FastVecScale(&step, &((CameraFollow *)view)->up_target, 0.2f);
        FastVecAdd(&above, &pos, &step);
        FastVecScale(&step, &((CameraFollow *)view)->up_target, -30.0f);
        FastVecAdd(&below, &pos, &step);
        if (coll_line(&above, &below, COLL_NO_SHAPES | COLL_BOTH_SIDES, (int)hero->moby, 0) != 0) {
            qcopy(out, collision_hit_point_a);
            return 0;
        }
        qcopy(out, &pos);
        return -1;
    }
    FastVecScale(&above, &((CameraFollow *)view)->up_target, -distance);
    FastVecAdd(out, &pos, &above);
    return 1;
}

/* Puts the follow camera's target on the ground under the hero at once, with every spring at rest. */
void follow_camera_reset(Camera *camera) {
    float ground[4];
    float height[4];
    float offset[4];
    char *view = camera_view;
    char *up_target = view + 48; /* CameraFollow.up_target */
    FollowCameraState *state = (FollowCameraState *)camera->state_buf;
    FollowCameraTarget *target;
    FollowCameraOrbit *orbit;
    float along;
    compute_follow_camera_ground_aware_target_position(ground, 0);
    target = &state->target;
    along = FastVecDot(ground, up_target);
    orbit = &state->orbit;
    FastVecScale(height, up_target, along);
    FastVecSub(&target->pos, ground, height);
    qcopy(&state->target.pos_up, height);
    FastVecAdd(&target->pos, &target->pos, &state->target.pos_up);
    view += 32; /* KEPT: to CameraFollow.up; retail moves the pointer itself */
    FastVecScale(offset, view, target->look_height);
    FastVecAdd(&state->target.look, offset, &target->pos);
    FastVecAdd(&state->target.eased_look, offset, &target->pos);
    clear_u64_value(state->target.eased_look_vel);
    target->mode = FOLLOW_CAMERA_ON_GROUND;
    target->blend_rate = 1.0f;
    target->prev_mode = FOLLOW_CAMERA_ON_GROUND;
    target->blend_frames = 0;
    qcopy(&state->target.eased, &target->pos);
    clear_u64_value(state->target.side_vel);
    clear_u64_value(state->target.up_vel);
    FastVecScale(offset, view, orbit->height);
    FastVecAdd(&state->target.origin, offset, &target->pos);
}

/* How far, as an angle, the point `height` above the hero is from the middle of the view, up (above 0) or down. The
   point is first moved sideways into the plane through the view and its up axis. */
float compute_follow_camera_signed_target_angle(char *camera, float height) {
    float hero[4], point[4], to_point[4], side_part[4];
    float angle, length;
    char *view = camera_view;
    follow_camera_hero_target(camera, hero);
    FastVecScale(point, view + 32, height); /* CameraFollow.up */
    FastVecAdd(point, point, hero);
    FastVecSub(to_point, point, (float *)(camera + 48)); /* Camera.pos */
    length = FastVecDot(to_point, camera + 16);
    FastVecScale(side_part, camera + 16, length);
    FastVecSub(to_point, to_point, side_part);
    angle = FastVecDot(to_point, camera);
    length = FastVecLength(to_point);
    if (length == 0.0f) {
        return 0.0f;
    }
    angle = DEG(90) - FastArcSin(angle / length);
    if (FastVecDot(to_point, camera + 32) < 0.0f) {
        angle = -angle;
    }
    return angle;
}
extern char camera_view[] NOT_SDA;
/* Moves the follow camera with the platform the hero stands on, so that the springs do not see that movement, and
   turns it with the platform. */
void apply_follow_camera_translation(Camera *camera) {
    VecQuad carry;
    VecQuad run, up_part;
    char *view = camera_view;
    FollowCameraState *state = (FollowCameraState *)camera->state_buf;
    FollowCameraTarget *target = &state->target;
    char *hero, *hero3;
    qcopy(&carry, VIA_BASE(g_hero_platform_carry));
    FastVecAdd(&camera->pos, &carry, &camera->pos);
    FastVecAdd(&state->target.eased, &carry, &state->target.eased);
    FastVecAdd(&target->pos, &carry, &target->pos);
    FastVecAdd(&state->target.eased_look, &carry, &state->target.eased_look);
    FastVecAdd(&state->eye, &carry, &state->eye);
    hero = VIA_BASE(g_hero);
    if (((Hero *)hero)->magnet_mode == 0) {
        Moby *ground = ((Hero *)hero)->ground_moby;
        char *cameras;
        /* The shuttle turns the camera only from 30 ticks after a camera switch on. */
        if (ground == 0 || ground->oclass != MOBY_CLASS_SHUTTLE_557 ||
            ((cameras = CAMERA_FROM(view, follow, to_view)), scale_ticks(30)) < ((CameraSystem *)cameras)->frames) {
            Hero *hero2 = (Hero *)VIA_BASE(g_hero);
            ((FollowCameraState *)camera->state_buf)->turn.carry_yaw = hero2->motion.platform_carry.f[3];
        }
    }
    hero3 = VIA_BASE(g_hero);
    /* In a high jump, move with the hero sideways too, with no delay. */
    if ((unsigned)(((Hero *)hero3)->state.current - HERO_STATE_HIGH_JUMP) < 2) {
        FollowCameraState *state2 = (FollowCameraState *)camera->state_buf;
        char *up_target = (char *)&((CameraFollow *)view)->up_target;
        float along;
        state2->keep_orbit = 0;
        /* The movement of the hero across up, less what the platform did across up. */
        FastVecScale(&run, &((CameraFollow *)view)->hero_delta_side, ((CameraFollow *)view)->side_dist);
        along = FastVecDot(up_target, &carry);
        FastVecScale(&up_part, up_target, along);
        FastVecSub((float *)&up_part, (float *)&carry, (float *)&up_part);
        FastVecSub((float *)&run, (float *)&run, (float *)&up_part);
        FastVecAdd(&camera->pos, &run, &camera->pos);
        FastVecAdd(&target->eased, &run, &target->eased);
        FastVecAdd(&target->pos, &run, &target->pos);
        FastVecAdd(&target->eased_look, &run, &target->eased_look);
        FastVecAdd(&state2->eye, &run, &state2->eye);
    }
}
extern char *g_current_follow_cam; /* gCameraLvl.current */

/* out = the height of the point `offset` above the hero, as a vector along up_target. */
void compute_follow_camera_offset_target_up_projection(void *out, float offset) {
    VecQuad point, hero;
    char *view = (char *)&g_current_follow_cam + 16; /* gCameraLvl.follow */
    FastVecScale(&point, view + 32, offset); /* up */
    follow_camera_hero_target(g_current_follow_cam, &hero);
    FastVecAdd(&point, &point, &hero);
    FastVecScale(out, view + 48, FastVecDot(view + 48, &point)); /* up_target */
}

extern float camera_ground_dz; /* CameraFollow.ground_dz: not 0 on a platform that goes up or down */

/* How long and how far, for the modes. The names do not always tell the mode; the comment does. Ticks where the code
   uses scale_ticks, else frames. The shorts are the lower half of an int (KEPT: some are read as both). */
extern int follow_cam_view_blend_time SDATA(follow_cam_view_blend_time); /* FollowCameraView.blend_frames */
extern short follow_camera_ground_aware_focus_transition_frames_gp; /* blend into JUMP */
extern short l00_follow_camera_ground_focus_exit_transition_frames_gp; /* into FALL */
extern short follow_camera_focus_blend_transition_frames_gp; /* into HELI_JUMP and HIGH_JUMP_UP */
extern short follow_camera_hold_focus_transition_frames_gp; /* into DOUBLE_JUMP and JUMP_12 */
extern short follow_camera_continue_projected_focus_transition_frames_gp; /* into SLAM_ENDS */
extern short l00_follow_camera_post_blend_focus_transition_frames_gp; /* back to ON_GROUND or FALL */
extern int follow_camera_hold_focus_exit_base_frames_gp
    SDATA(follow_camera_hold_focus_exit_base_frames_gp); /* back from DOUBLE_JUMP and JUMP_12 */
extern int follow_camera_project_hero_focus_blend_base_frames_gp
    SDATA(follow_camera_project_hero_focus_blend_base_frames_gp); /* the move of HELI_JUMP */
extern int follow_cam_high_jump_move_time SDATA(follow_cam_high_jump_move_time); /* of HIGH_JUMP_UP and _DOWN */
extern int follow_camera_hold_focus_blend_base_frames_gp
    SDATA(follow_camera_hold_focus_blend_base_frames_gp); /* of DOUBLE_JUMP */
extern int follow_cam_wrench_slam_move_time SDATA(follow_cam_wrench_slam_move_time); /* of SLAM */
extern float follow_camera_project_hero_focus_offset_gp
    SDATA(follow_camera_project_hero_focus_offset_gp); /* how high the move of HELI_JUMP goes */
extern float follow_camera_blend_out_focus_offset_gp SDATA(follow_camera_blend_out_focus_offset_gp); /* HIGH_JUMP_UP */
extern float follow_camera_hold_focus_blend_offset_gp SDATA(follow_camera_hold_focus_blend_offset_gp); /* DOUBLE_JUMP */
extern float follow_camera_projected_focus_blend_offset_gp
    SDATA(follow_camera_projected_focus_blend_offset_gp); /* SLAM */

#define HERO ((Hero *)g_hero)

/* Goes to another mode, with a blend of the springs over so many frames. */
#define FOLLOW_MODE(new_mode, frames) \
    target->prev_mode = target->mode; \
    target->mode = new_mode;          \
    target->blend_frames = frames;    \
    target->blend_rate = 1.0f / IntToFloat(target->blend_frames);

/* Goes to a mode with a move: from the height now to the hero's height plus `rise`, in move_ticks. */
#define FOLLOW_MOVE(new_mode, move_ticks, frames, rise)                          \
    target->prev_mode = target->mode;                                            \
    target->mode = new_mode;                                                     \
    target->move_frames = scale_ticks(move_ticks);                               \
    target->move_rate = 1.0f / IntToFloat(target->move_frames);                  \
    target->blend_frames = frames;                                               \
    blend_rate = 1.0f / IntToFloat(target->blend_frames);                        \
    target->move_offset = rise;                                                  \
    target->move_hit = 0;                                                        \
    offset = rise;                                                               \
    target->blend_rate = blend_rate;                                             \
    compute_follow_camera_offset_target_up_projection(&target->move_to, offset); \
    qcopy(&target->move_from, &target->pos_up);

/* The blend back to the ground, or from a big jump into a fall. */
#define BACK_FRAMES scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp)

/* Picks what the follow camera does with the hero's height (enum FollowCameraMode), from the hero's state: it should
   not go up and down with each jump. From the ground a jump starts the mode of its kind, unless the hero stands on
   something that goes up or down. FOLLOW_CAMERA_FATAL_FALL is set by CamAttach_EasePose. */
void CamAttach_UpdateMode(Camera *camera) {
    FollowCameraState *state = (FollowCameraState *)camera->state_buf;
    FollowCameraTarget *target = &state->target;
    FollowCameraState *state2;
    float blend_rate, offset, rise;
    int view_ticks;

    if (target->mode == FOLLOW_CAMERA_ON_GROUND) {
        if (HERO->state.control_mode == HERO_MODE_FALL) {
            FOLLOW_MODE(FOLLOW_CAMERA_FALL, l00_follow_camera_ground_focus_exit_transition_frames_gp)
        } else if (HERO->state.current == HERO_STATE_HELI_JUMP && camera_ground_dz == 0.0f) {
            FOLLOW_MOVE(FOLLOW_CAMERA_HELI_JUMP, follow_camera_project_hero_focus_blend_base_frames_gp,
                        follow_camera_focus_blend_transition_frames_gp, follow_camera_project_hero_focus_offset_gp)
        } else if (HERO->state.current == HERO_STATE_JUMP_12 && camera_ground_dz == 0.0f) {
            FOLLOW_MODE(FOLLOW_CAMERA_JUMP_12, follow_camera_hold_focus_transition_frames_gp)
        } else if (HERO->state.current == HERO_STATE_HIGH_JUMP && camera_ground_dz == 0.0f) {
            FOLLOW_MOVE(FOLLOW_CAMERA_HIGH_JUMP_UP, follow_cam_high_jump_move_time,
                        follow_camera_focus_blend_transition_frames_gp, follow_camera_blend_out_focus_offset_gp)
        } else if ((HERO->state.current == HERO_STATE_THRUSTER_JUMP || HERO->state.current == HERO_STATE_DOUBLE_JUMP) &&
                   camera_ground_dz == 0.0f) {
            FOLLOW_MOVE(FOLLOW_CAMERA_DOUBLE_JUMP, follow_camera_hold_focus_blend_base_frames_gp,
                        follow_camera_hold_focus_transition_frames_gp, follow_camera_hold_focus_blend_offset_gp)
        } else if (HERO->state.control_mode == HERO_MODE_JUMP && camera_ground_dz == 0.0f) {
            FOLLOW_MODE(FOLLOW_CAMERA_JUMP, follow_camera_ground_aware_focus_transition_frames_gp)
        }
        return;
    }
    if (target->mode != FOLLOW_CAMERA_SLAM && target->mode != FOLLOW_CAMERA_FALL &&
        hero_current_state == HERO_STATE_WRENCH_SLAM) {
        float move_rate;
        target->prev_mode = target->mode;
        target->mode = FOLLOW_CAMERA_SLAM;
        target->move_frames = scale_ticks(follow_cam_wrench_slam_move_time);
        move_rate = 1.0f / IntToFloat(target->move_frames);
        rise = follow_camera_projected_focus_blend_offset_gp;
        target->move_hit = 0;
        target->blend_frames = 0;
        offset = follow_camera_projected_focus_blend_offset_gp;
        target->blend_rate = 1.0f;
        target->move_offset = rise;
        target->move_rate = move_rate;
        compute_follow_camera_offset_target_up_projection(&target->move_to, offset);
        qcopy(&target->move_from, &target->pos_up);
        return;
    }
    if ((target->mode == FOLLOW_CAMERA_FALL || target->mode == FOLLOW_CAMERA_JUMP) &&
        hero_control_mode != HERO_MODE_JUMP && hero_control_mode != HERO_MODE_FALL) {
        target->blend_frames = 0;
        target->blend_rate = 1.0f;
        target->mode = FOLLOW_CAMERA_ON_GROUND;
        return;
    }
    if (target->mode == FOLLOW_CAMERA_HIGH_JUMP_DOWN) {
        if (HERO->past_jump_apex == 0) {
            FOLLOW_MOVE(FOLLOW_CAMERA_HIGH_JUMP_UP, follow_cam_high_jump_move_time,
                        follow_camera_focus_blend_transition_frames_gp, follow_camera_blend_out_focus_offset_gp)
            return;
        }
        if (HERO->state.control_mode == HERO_MODE_FALL) {
            FOLLOW_MODE(FOLLOW_CAMERA_FALL, BACK_FRAMES)
            return;
        }
    }
    if (target->mode == FOLLOW_CAMERA_MOVE_DONE && hero_control_mode != HERO_MODE_JUMP) {
        if (hero_control_mode == HERO_MODE_FALL) {
            target->prev_mode = FOLLOW_CAMERA_MOVE_DONE;
            target->mode = FOLLOW_CAMERA_FALL;
            target->blend_frames = BACK_FRAMES;
            target->blend_rate = 1.0f / IntToFloat(target->blend_frames);
        } else {
            target->prev_mode = FOLLOW_CAMERA_MOVE_DONE;
            target->mode = FOLLOW_CAMERA_ON_GROUND;
            target->blend_frames = BACK_FRAMES;
            target->blend_rate = 1.0f / IntToFloat(target->blend_frames);
        }
        return;
    }
    if (target->mode == FOLLOW_CAMERA_HELI_JUMP && hero_current_state == HERO_STATE_HIGH_JUMP) {
        FOLLOW_MOVE(FOLLOW_CAMERA_HIGH_JUMP_UP, follow_cam_high_jump_move_time,
                    follow_camera_focus_blend_transition_frames_gp, follow_camera_blend_out_focus_offset_gp)
        return;
    }
    if (target->mode == FOLLOW_CAMERA_DOUBLE_JUMP && hero_current_state == HERO_STATE_JUMP_12) {
        FOLLOW_MODE(FOLLOW_CAMERA_JUMP_12, follow_camera_hold_focus_transition_frames_gp)
        return;
    }
    if (target->mode == FOLLOW_CAMERA_JUMP_12 && hero_current_state != HERO_STATE_JUMP_12) {
        FOLLOW_MODE(FOLLOW_CAMERA_ON_GROUND, scale_ticks(follow_camera_hold_focus_exit_base_frames_gp))
        return;
    }
    if (target->mode == FOLLOW_CAMERA_HIGH_JUMP_UP && hero_current_state != HERO_STATE_HIGH_JUMP) {
        FOLLOW_MODE(FOLLOW_CAMERA_ON_GROUND, BACK_FRAMES)
        return;
    }
    if ((target->mode == FOLLOW_CAMERA_HELI_JUMP || target->mode == FOLLOW_CAMERA_DOUBLE_JUMP) &&
        hero_control_mode != HERO_MODE_JUMP) {
        FOLLOW_MODE(FOLLOW_CAMERA_ON_GROUND, BACK_FRAMES)
        return;
    }
    /* A slam that goes over an edge: falls, with the view blending from the one now. */
    if (target->mode == FOLLOW_CAMERA_SLAM) {
        if (HERO->state.control_mode == HERO_MODE_FALL || HERO->frames_off_ground.s >= scale_ticks(55)) {
            goto to_fall;
        }
    }
    if (target->mode == FOLLOW_CAMERA_SLAM_ENDS) {
        if (HERO->state.control_mode == HERO_MODE_FALL || HERO->frames_off_ground.s >= scale_ticks(55)) {
            float rate;
        to_fall:
            target->prev_mode = target->mode;
            target->mode = FOLLOW_CAMERA_FALL;
            target->blend_frames = BACK_FRAMES;
            rate = 1.0f / IntToFloat(target->blend_frames);
            view_ticks = follow_cam_view_blend_time;
            target->blend_rate = rate;
            state2 = (FollowCameraState *)camera->state_buf;
            state2->view.blend_frames = scale_ticks(view_ticks);
            qcopy(camera->type_data, camera);
            return;
        }
    }
    if (target->mode == FOLLOW_CAMERA_SLAM && hero_current_state != HERO_STATE_WRENCH_SLAM) {
        FOLLOW_MODE(FOLLOW_CAMERA_SLAM_ENDS, follow_camera_continue_projected_focus_transition_frames_gp)
        return;
    }
    if (target->mode == FOLLOW_CAMERA_SLAM_ENDS && FastDecTimer(&target->move_frames)) {
        FOLLOW_MODE(FOLLOW_CAMERA_ON_GROUND, BACK_FRAMES)
        return;
    }
    if (target->mode == FOLLOW_CAMERA_DOUBLE_JUMP && hero_current_state == HERO_STATE_PACK_LONG_JUMP) {
        FOLLOW_MODE(FOLLOW_CAMERA_ON_GROUND, scale_ticks(follow_camera_hold_focus_exit_base_frames_gp))
    }
}
extern float follow_camera_ground_focus_angle_lower_bound_gp SDATA(follow_camera_ground_focus_angle_lower_bound_gp);
extern float follow_camera_ground_focus_angle_upper_bound_gp SDATA(follow_camera_ground_focus_angle_upper_bound_gp);
extern float follow_camera_projected_focus_blend_fraction_gp SDATA(follow_camera_projected_focus_blend_fraction_gp);
extern void lerp_vector_v(float, void *, void *, void *) __asm__("func_001F9C08");

extern int compute_follow_camera_ground_aware_target_position_r(void *, int) __asm__("func_L00_002E5770");

/* Works out the target for this frame: its height goes to height_out, the rest to target->pos. The mode decides about
   the height; the rest is the hero's, but in a fatal fall it stays where it was, and near the landing of a jump it is
   the point on the ground. */
void CamAttach_EasePose(Camera *camera, float *height_out) {
    float hero_pos_now[4];
    float ground[4]; /* also the hero's height, for a moment */
    FollowCameraState *state;
    FollowCameraTarget *target;
    CameraFollow *view;
    Hero *hero;
    Hero *hero2;
    Hero *hero3;
    FollowCameraState *state2;
    float along, amount;
    int hold;
    view = (CameraFollow *)camera_view;
    state = (FollowCameraState *)camera->state_buf;
    follow_camera_hero_target(camera, hero_pos_now);
    hero = (Hero *)g_hero;
    target = &state->target;
    if (hero->state.current == HERO_STATE_FATAL_FALL) {
        /* Stay at the last place, and blend to a view that looks after the hero. */
        along = FastVecDot(target, &view->up_target);
        FastVecScale(height_out, &view->up_target, along);
        FastVecSub((char *)target, (char *)target, height_out);
        amount = FastVecDot(&view->up_target, &state->target.eased);
        FastVecScale(height_out, &view->up_target, amount);
        qcopy(&state->target.pos_up, height_out);
        if (target->mode != FOLLOW_CAMERA_FATAL_FALL) {
            target->mode = FOLLOW_CAMERA_FATAL_FALL;
            qcopy(camera->type_data, camera);
            state2 = (FollowCameraState *)camera->state_buf;
            state2->view.blend_frames = scale_ticks(follow_cam_view_blend_time);
        }
        return;
    }
    switch (target->mode) {
        case FOLLOW_CAMERA_JUMP:
            /* A wall jump, or a hero who comes down so far that the point looked at above them is below the middle of
               the view: follow them down. */
            hero2 = (Hero *)g_hero;
            if (hero2->state.current == HERO_STATE_WALL_JUMP ||
                (hero2->past_jump_apex != 0 && hero2->ground_distance > 0.2f &&
                 ((amount = compute_follow_camera_signed_target_angle(camera, target->look_height)) <
                      follow_camera_ground_focus_angle_lower_bound_gp ||
                  follow_camera_ground_focus_angle_upper_bound_gp < amount))) {
                int frames;
                target->mode = FOLLOW_CAMERA_FALL;
                frames = *(unsigned short *)&l00_follow_camera_ground_focus_exit_transition_frames_gp;
                target->blend_frames = frames;
                target->blend_rate = 1.0f / IntToFloat((short)frames);
            }
            /* Hold the height on the way up and until 16 frames before the landing. After that too when the ground
               below is lower than where the jump began, or not known. */
            hero3 = (Hero *)g_hero;
            hold = 0;
            if (hero3->frames_off_ground.s != 0 && view->ground_dz == 0.0f &&
                (hero3->past_jump_apex == 0 || hero3->frames_to_land >= 16)) {
                hold = 1;
            } else {
                if (compute_follow_camera_ground_aware_target_position_r(ground, 1) == 1) {
                    along = FastVecDot(ground, &view->up_target);
                    if (along < FastVecLength(&target->pos_up))
                        hold = 1;
                } else {
                    hold = 1;
                }
            }
            if (hold != 0) {
                /* When up itself turns, the old height means nothing. */
                if (absolute_float(view->up_target.f[0] - view->up_target_prev.f[0]) > 0.001f ||
                    absolute_float(view->up_target.f[1] - view->up_target_prev.f[1]) > 0.001f ||
                    absolute_float(view->up_target.f[2] - view->up_target_prev.f[2]) > 0.001f) {
                    along = FastVecDot(hero_pos_now, &view->up_target);
                    FastVecScale(height_out, &view->up_target, along);
                    FastVecSub((char *)target, hero_pos_now, height_out);
                } else {
                    qcopy(height_out, &target->pos_up);
                    along = FastVecDot(hero_pos_now, &view->up_target);
                    FastVecScale(ground, &view->up_target, along);
                    FastVecSub((char *)target, hero_pos_now, ground);
                }
            } else {
                compute_follow_camera_ground_aware_target_position(ground, 1);
                along = FastVecDot(ground, &view->up_target);
                FastVecScale(height_out, &view->up_target, along);
                FastVecSub((char *)target, ground, height_out);
            }
            break;
        case FOLLOW_CAMERA_HELI_JUMP:
        case FOLLOW_CAMERA_DOUBLE_JUMP:
        case FOLLOW_CAMERA_HIGH_JUMP_UP:
        case FOLLOW_CAMERA_HIGH_JUMP_DOWN:
            /* The timer runs down, so the share of move_from does too. Touching something stops the move. */
            lerp_vector_v((float)target->move_frames * target->move_rate, &target->pos_up, &target->move_to,
                          &target->move_from);
            if (target->move_hit == 0) {
                if (coll_sphere(0.2f, &camera->pos, COLL_NO_SHAPES | COLL_BOTH_SIDES, 0)) {
                    qcopy(&target->move_to, &target->pos_up);
                    target->move_hit = 1;
                }
            }
            qcopy(height_out, &target->pos_up);
            along = FastVecDot(hero_pos_now, &view->up_target);
            FastVecScale(ground, &view->up_target, along);
            FastVecSub((char *)target, hero_pos_now, ground);
            if (FastDecTimer(&target->move_frames)) {
                if (target->mode == FOLLOW_CAMERA_SLAM) {
                    /* Never true here: the slam has a case of its own below. */
                    target->mode = FOLLOW_CAMERA_SLAM_ENDS;
                    target->move_frames = scale_ticks(follow_cam_wrench_slam_move_time);
                    qcopy(&target->move_from, &target->pos_up);
                    FastVecScale(ground, &view->up_target, target->move_offset);
                    FastVecSub((float *)&target->move_to, (float *)&target->move_from, ground);
                } else if (target->mode == FOLLOW_CAMERA_HIGH_JUMP_UP) {
                    target->mode = FOLLOW_CAMERA_HIGH_JUMP_DOWN;
                    target->move_frames = scale_ticks(follow_cam_high_jump_move_time);
                    qcopy(&target->move_to, &target->move_from);
                    qcopy(&target->move_from, &target->pos_up);
                } else {
                    int frames;
                    target->mode = FOLLOW_CAMERA_MOVE_DONE;
                    frames = *(unsigned short *)&l00_follow_camera_post_blend_focus_transition_frames_gp;
                    target->blend_frames = frames;
                    target->blend_rate = 1.0f / IntToFloat((short)frames);
                }
            }
            break;
        case FOLLOW_CAMERA_JUMP_12:
            qcopy(height_out, &target->pos_up);
            along = FastVecDot(hero_pos_now, &view->up_target);
            FastVecScale(ground, &view->up_target, along);
            FastVecSub((char *)target, hero_pos_now, ground);
            break;
        case FOLLOW_CAMERA_SLAM:
        case FOLLOW_CAMERA_SLAM_ENDS:
            along = FastVecDot(hero_pos_now, &view->up_target);
            FastVecScale(height_out, &view->up_target, along);
            FastVecSub((char *)target, hero_pos_now, height_out);
            lerp_vector_v(follow_camera_projected_focus_blend_fraction_gp, height_out, height_out, &target->move_from);
            break;
        case FOLLOW_CAMERA_MOVE_DONE:
        default:
            along = FastVecDot(hero_pos_now, &view->up_target);
            FastVecScale(height_out, &view->up_target, along);
            FastVecSub((char *)target, hero_pos_now, height_out);
            break;
    }
}
extern float Cam_InterpValues_v(void *, float, float, float, float, float) __asm__("func_001EC120");

/* One frame of the spring of the point looked at: moves `value` toward `goal`. A max_speed of 0 is no limit. */
void interpolate_follow_camera_position(char *camera, float *value, float *goal, float stiffness, float damping,
                                        float max_speed) {
    FollowCameraState *state = (FollowCameraState *)((Camera *)camera)->state_buf;
    value[0] = Cam_InterpValues_v(&state->target.eased_look_vel[0], value[0], goal[0], stiffness, damping, max_speed);
    value[1] = Cam_InterpValues_v(&state->target.eased_look_vel[1], value[1], goal[1], stiffness, damping, max_speed);
    value[2] = Cam_InterpValues_v(&state->target.eased_look_vel[2], value[2], goal[2], stiffness, damping, max_speed);
}

/* out = the target plus offset; in a fall the hero plus offset. Returns 0 in the modes with a move and in
   FOLLOW_CAMERA_MOVE_DONE, and 1 else; the caller does not look at that. */
int compute_follow_camera_target_position(char *camera, void *offset, void *out, int mode) {
    int follows = 1;
    FollowCameraTarget *target = &((FollowCameraState *)((Camera *)camera)->state_buf)->target;
    float hero[4];
    switch (mode) {
        case FOLLOW_CAMERA_HELI_JUMP:
            follows = 0;
            FastVecAdd(out, offset, &target->pos);
            break;
        case FOLLOW_CAMERA_MOVE_DONE:
            follows = 0;
            FastVecAdd(out, offset, &target->pos);
            break;
        case FOLLOW_CAMERA_DOUBLE_JUMP:
            follows = 0;
            FastVecAdd(out, offset, &target->pos);
            break;
        case FOLLOW_CAMERA_HIGH_JUMP_UP:
            follows = 0;
            FastVecAdd(out, offset, &target->pos);
            break;
        case FOLLOW_CAMERA_HIGH_JUMP_DOWN:
            follows = 0;
            FastVecAdd(out, offset, &target->pos);
            break;
        case FOLLOW_CAMERA_FALL:
            follow_camera_hero_target(camera, hero);
            FastVecAdd(out, offset, hero);
            break;
        case FOLLOW_CAMERA_JUMP:
        default:
            FastVecAdd(out, offset, &target->pos);
            break;
    }
    return follows;
}

extern void interpolate_follow_camera_position(char *m, float *out, float *in, float a, float b, float c);
extern float follow_camera_position_default_stiffness_gp SDATA(follow_camera_position_default_stiffness_gp);
extern float follow_camera_position_default_damping_gp SDATA(follow_camera_position_default_damping_gp);
extern float follow_camera_position_transition_end_stiffness_gp
    SDATA(follow_camera_position_transition_end_stiffness_gp);
extern float follow_camera_position_transition_end_damping_gp SDATA(follow_camera_position_transition_end_damping_gp);

/* Eases the point looked at toward the target plus offset. In a fall and in the modes with a move the spring gets
   stiffer during the blend into the mode, so that the view keeps up with the hero. */
void follow_camera_transition(Camera *camera, float *offset) {
    FollowCameraState *state = (FollowCameraState *)camera->state_buf;
    FollowCameraTarget *target = &state->target;
    float goal[4];
    float left;
    float stiffness, damping;
    int mode;
    if (FastDecTimer(&state->target.blend_frames)) {
        target->prev_mode = *(char *)&target->mode;
    }
    left = (float)target->blend_frames * target->blend_rate; /* of the blend, 1 to 0 */
    compute_follow_camera_target_position(camera, offset, goal, target->mode);
    mode = target->mode;
    if (mode == FOLLOW_CAMERA_HELI_JUMP || mode == FOLLOW_CAMERA_DOUBLE_JUMP || mode == FOLLOW_CAMERA_HIGH_JUMP_UP ||
        mode == FOLLOW_CAMERA_HIGH_JUMP_DOWN || mode == FOLLOW_CAMERA_FALL) {
        stiffness =
            follow_camera_position_transition_end_stiffness_gp +
            (follow_camera_position_default_stiffness_gp - follow_camera_position_transition_end_stiffness_gp) * left;
        damping = follow_camera_position_transition_end_damping_gp +
                  (follow_camera_position_default_damping_gp - follow_camera_position_transition_end_damping_gp) * left;
    } else {
        stiffness = follow_camera_position_default_stiffness_gp;
        damping = follow_camera_position_default_damping_gp;
    }
    interpolate_follow_camera_position(camera, &target->eased_look.f[0], goal, stiffness, damping, 0.0f);
}
extern void Cam_GetHeroPosition_r(char *, void *) __asm__("func_L00_002E5618"); /* follow_camera_hero_target */
extern float Cam_InterpValues_r(void *, float, float, float, float, float) __asm__("func_001EC120");
extern void lerp_vector_r(float, void *, void *, void *) __asm__("func_001F9C08");
extern void follow_camera_set_height_r(float, float) __asm__("func_L00_002E9968");
extern char camera_view_r[] __asm__("D_L00_00166F10");
extern Camera *g_current_follow_cam_r __asm__("D_L00_00166F00");
extern int camera_collision_mask_r __asm__("D_L00_0015F058") MACRO_ADDR;
extern int follow_cam_slide_time_r SDATA(D_L00_00161DF0); /* ticks until a slide has its whole effect */
extern float follow_cam_min_distance_gp SDATA(follow_cam_min_distance_gp); /* size of the smallest probe */

/* The size of the biggest probe of the sweep from the orbit's centre to the camera (follow_camera_springs and the
   collision code below): the camera needs so much room around it. */
#define BIGGEST_PROBE(state)      \
    (follow_cam_min_distance_gp + \
     (state)->collision.probe_scale * (state)->collision.step_growth * ((state)->collision.steps - 1.0f))

#define CURRENT_STATE(camera) ((FollowCameraState *)(camera)->state_buf)

/* Follows the hero: works out the target (CamAttach_*), eases it, then the point looked at and the point the camera
   orbits. That point is orbit->height above the target, but it stays between the ceiling and the floor with room for
   the camera. */
void follow_camera_springs(Camera *camera) {
    float height[4], hero[4], old_pos[4], eased_height[4], eased_rest[4], offset[4], point[4], probe_end[4];
    float ceiling[4], room[4], middle[4];
    CameraFollow *view = (CameraFollow *)camera_view_r;
    FollowCameraState *state = (FollowCameraState *)camera->state_buf;
    FollowCameraOrbit *orbit = &state->orbit;
    FollowCameraTarget *target = &state->target;
    float amount, orbit_height;

    Cam_GetHeroPosition_r(camera, hero);
    CamAttach_UpdateMode(camera);
    CamAttach_EasePose(camera, height);
    qcopy(&state->target.pos_up, height);
    qcopy(old_pos, &target->pos); /* not used */

    /* Two springs, one for the height and one for the rest. */
    amount = FastVecDot(&view->up_target, &state->target.eased);
    FastVecScale(eased_height, &view->up_target, amount);
    FastVecSub(eased_rest, &state->target.eased, eased_height);
    eased_height[0] = Cam_InterpValues_r(&state->target.up_vel[0], eased_height[0], target->pos_up.f[0],
                                         target->up_stiffness, target->up_damping, 0.0f);
    eased_height[1] = Cam_InterpValues_r(&state->target.up_vel[1], eased_height[1], target->pos_up.f[1],
                                         target->up_stiffness, target->up_damping, 0.0f);
    eased_height[2] = Cam_InterpValues_r(&state->target.up_vel[2], eased_height[2], target->pos_up.f[2],
                                         target->up_stiffness, target->up_damping, 0.0f);
    eased_rest[0] = Cam_InterpValues_r(&state->target.side_vel[0], eased_rest[0], target->pos.f[0],
                                       target->side_stiffness, target->side_damping, 0.0f);
    eased_rest[1] = Cam_InterpValues_r(&state->target.side_vel[1], eased_rest[1], target->pos.f[1],
                                       target->side_stiffness, target->side_damping, 0.0f);
    eased_rest[2] = Cam_InterpValues_r(&state->target.side_vel[2], eased_rest[2], target->pos.f[2],
                                       target->side_stiffness, target->side_damping, 0.0f);
    FastVecAdd(&target->pos, &target->pos, &state->target.pos_up);
    FastVecAdd(&state->target.eased, eased_rest, eased_height);

    /* The point looked at. During a slide it goes from the target to the eased one, and back after. */
    FastVecScale(offset, &view->up, target->look_height);
    if (target->sliding) {
        if (++target->slide_frames > scale_ticks(follow_cam_slide_time_r)) {
            target->slide_frames = scale_ticks(follow_cam_slide_time_r);
        }
        lerp_vector_r((float)target->slide_frames / IntToFloat(scale_ticks(follow_cam_slide_time_r)), point,
                      &target->pos, &state->target.eased);
        FastVecAdd(&state->target.look, offset, point);
    } else {
        FastDecTimer(&state->target.slide_frames);
        if (target->slide_frames < 0) {
            target->slide_frames = 0;
        }
        lerp_vector_r((float)target->slide_frames / IntToFloat(scale_ticks(follow_cam_slide_time_r)), point,
                      &target->pos, &state->target.eased);
        FastVecAdd(&state->target.look, offset, point);
    }
    follow_camera_transition(camera, offset);

    /* The point the camera orbits. First look for the ceiling and the floor from the middle of the hero, 20 far. */
    if (((Hero *)g_hero)->vehicle_mode == HERO_AS_GIANT_CLANK) {
        FastVecScale(offset, &view->up, 3.0f);
    } else if (((Hero *)g_hero)->vehicle_mode == HERO_AS_CLANK) {
        FastVecScale(offset, &view->up, 0.4f);
    } else {
        FastVecScale(offset, &view->up, 0.5f);
    }
    FastVecAdd(point, hero, offset);
    FastVecScale(offset, &view->up, orbit->height);
    FastVecAdd(&target->origin, offset, &target->pos);
    amount = BIGGEST_PROBE(CURRENT_STATE(g_current_follow_cam_r));
    FastVecScale(probe_end, &view->up, 20.0f);
    FastVecAdd(probe_end, point, probe_end);
    if (coll_line(point, probe_end, camera_collision_mask_r, (int)((Hero *)g_hero)->moby, 0)) {
        qcopy(ceiling, collision_hit_point_a);
    } else {
        qcopy(ceiling, probe_end);
    }
    FastVecScale(probe_end, &view->up, 20.0f);
    FastVecSub(probe_end, point, probe_end);
    if (coll_line(point, probe_end, camera_collision_mask_r, (int)((Hero *)g_hero)->moby, 0)) {
        qcopy(probe_end, collision_hit_point_a);
    }
    FastVecSub(room, probe_end, ceiling);
    if (FastVecLength(room) < amount + amount) {
        /* No room for the camera: in the middle. */
        FastVecAdd(middle, ceiling, probe_end);
        FastVecScale(middle, middle, 0.5f);
        qcopy(&target->origin, middle);
        FastVecSub(room, middle, &target->pos);
        follow_camera_set_height_r(FastVecDot(room, &view->up), 0.003f);
    } else {
        float length;
        FastVecSub(room, ceiling, &target->pos);
        length = FastVecLength(room);
        orbit_height = orbit->height;
        if (length <= orbit_height + amount) {
            /* A low ceiling: just below it. */
            FastVecScale(middle, &view->up, amount);
            FastVecSub(middle, ceiling, middle);
            qcopy(&target->origin, middle);
            FastVecSub(room, middle, &target->pos);
            follow_camera_set_height_r(FastVecDot(room, &view->up), 0.003f);
        } else {
            /* Room enough: above the target, or above the floor when that is higher. */
            amount = FastVecDot(&target->pos, &view->up_target);
            if (FastVecDot(probe_end, &view->up_target) < amount) {
                qcopy(probe_end, &target->pos);
            }
            FastVecScale(offset, &view->up, orbit_height);
            FastVecAdd(&target->origin, offset, probe_end);
        }
    }
}

/* ---- What scripts and the hero's state ask for ---- */

extern float follow_camera_yaw_speed_r __asm__("D_L00_0015F044") MACRO_ADDR; /* FollowCameraTurn.yaw_speed */
extern unsigned char follow_cam_defaults_ptr_r[] __asm__("D_L00_001690C0") NOT_SDA; /* FollowCameraState * */
extern int gCamSphereMaskBaseLvl_r __asm__("D_L00_0015F060") MACRO_ADDR;
extern float follow_cam_distance_goal_damping SDATA(follow_cam_distance_goal_damping);
extern float follow_cam_height_goal_damping SDATA(follow_cam_height_goal_damping);
extern float follow_cam_target_stiffness SDATA(follow_cam_target_stiffness);
extern float l00_follow_camera_probe_scale SDATA(l00_follow_camera_probe_scale); /* FollowCameraCollision.probe_scale */
extern float l00_follow_camera_probe_steps SDATA(l00_follow_camera_probe_steps); /* FollowCameraCollision.steps */
extern float l00_follow_camera_probe_step_growth
    SDATA(l00_follow_camera_probe_step_growth); /* FollowCameraCollision.step_growth */
extern float follow_cam_default_pull_back_distance SDATA(follow_cam_default_pull_back_distance);

/* KEPT: sets a float to 0 with an integer store inside a struct, which is how retail clears them. */
typedef struct {
    s32 bits;
} FloatBits;
#define CLEAR_BITS(field) (((FloatBits *)&(field))->bits = 0)

float cam_interp_values(void *, float, float, float, float, float) __asm__("func_001EC120"); /* Cam_InterpValues */

/* Eases the distance and heights to what this frame's scripts asked for, or to the defaults when none did. Then it
   clears the requests and puts the settings back that a script can change (but not the three stiffnesses), so a script
   has to ask again each frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/vendor/002e5e38.c, follow_camera_approach
   (FUN_L00_002e5e38). */
void follow_camera_approach(Camera *camera) {
    FollowCameraTurn *turn;
    FollowCameraState *state, *defaults;
    FollowCameraOrbit *orbit, *default_orbit;
    FollowCameraTarget *target, *default_target;
    FollowCameraControl *control;
    FollowCameraCollision *collision;
    turn = &CURRENT_STATE(camera)->turn;
    turn->yaw_speed = follow_camera_yaw_speed_r;
    CLEAR_BITS(turn->auto_yaw);
    CLEAR_BITS(turn->carry_yaw);
    turn->flags = 0;
    CLEAR_BITS(turn->auto_pitch);
    state = CURRENT_STATE(camera);
    defaults = *(FollowCameraState **)follow_cam_defaults_ptr_r;
    orbit = &state->orbit;
    target = &state->target;
    default_orbit = &defaults->orbit;
    default_target = &defaults->target;
    if (orbit->distance_set) {
        orbit->distance =
            cam_interp_values(&state->orbit.distance_vel, orbit->distance, orbit->distance_goal,
                              orbit->distance_stiffness, follow_cam_distance_goal_damping, turn->auto_yaw);
    } else {
        orbit->distance =
            cam_interp_values(&state->orbit.distance_vel, orbit->distance, default_orbit->distance,
                              orbit->distance_stiffness, follow_cam_distance_goal_damping, turn->auto_yaw);
    }
    if (orbit->height_set) {
        orbit->height = cam_interp_values(&orbit->height_vel, orbit->height, orbit->height_goal,
                                          orbit->height_stiffness, follow_cam_height_goal_damping, 0.0f);
    } else {
        orbit->height = cam_interp_values(&orbit->height_vel, orbit->height, default_orbit->height,
                                          orbit->height_stiffness, follow_cam_height_goal_damping, 0.0f);
    }
    if (target->look_height_set) {
        target->look_height = cam_interp_values(&target->look_height_vel, target->look_height, target->look_height_goal,
                                                target->look_height_stiffness, 0.2f, 0.0f);
    } else {
        target->look_height = cam_interp_values(&target->look_height_vel, target->look_height,
                                                default_target->look_height, target->look_height_stiffness, 0.2f, 0.0f);
    }
    orbit->distance_set = 0;
    orbit->height_set = 0;
    CLEAR_BITS(orbit->distance_goal);
    CLEAR_BITS(orbit->height_goal);
    orbit->rest_distance = default_orbit->distance;
    target->look_height_set = 0;
    CLEAR_BITS(target->look_height_goal);
    CURRENT_STATE(camera)->keep_orbit = 1;
    CURRENT_STATE(camera)->view.pitch_down = 0;
    target->side_stiffness = follow_cam_target_stiffness;
    target->up_stiffness = follow_cam_target_stiffness;
    target->side_damping = 0.2f;
    target->up_damping = 0.2f;
    target->sliding = 0;
    collision = &CURRENT_STATE(camera)->collision;
    collision->probe_scale = l00_follow_camera_probe_scale;
    collision->step_growth = l00_follow_camera_probe_step_growth;
    collision->steps = l00_follow_camera_probe_steps;
    collision->mask = gCamSphereMaskBaseLvl_r;
    control = &CURRENT_STATE(camera)->control;
    control->pull_back_goal = follow_cam_default_pull_back_distance;
    control->no_pull_back = 0;
}
#define hero74 (*(Hero *)g_hero)
extern CameraSystem gCameraLvl;
extern u8 *coll_sphere_moby_hits[];
/* How much of last frame's place of the camera is in the new offset, 0 to 1. */
extern float follow_cam_turn_blend_weight MACRO_ADDR;
#ifdef VERSION_JP
#define NORMAL_TURN_WEIGHT 0.7f
#else
#define NORMAL_TURN_WEIGHT 0.75f
#endif
#define PAD ((PadState *)g_controller_state)

/* KEPT: the shorts below are ints and floats, read through a cast. */
extern short follow_camera_rotation_slide_enabled_gp; /* 0 in the data, and nothing sets it */
extern short follow_camera_rotation_slide_trigger_threshold_gp;
extern short follow_camera_rotation_slide_lateral_spring_target_gp;
extern short follow_cam_vehicle2_eye_offset; /* these five for Giant Clank */
extern short follow_cam_vehicle2_distance;
extern short follow_cam_vehicle2_height;
extern short follow_camera_vehicle_probe_scale_gp;
extern short follow_camera_vehicle_probe_step_growth_gp;
#define AS_FLOAT(tuning) (*(f32 *)&tuning)

/* How long the parts of a turn slide take, in ticks. */
#define TURN_SLIDE_TICKS 32
#define TURN_SLIDE_RISE_TICKS 30
#define TURN_SLIDE_FADE_TICKS 45

#define LOOK_MOBY_TICKS 400 /* until the turn to CameraFollow.look_moby is as fast as it gets */

extern void set_follow_camera_angle_blend_from_direction(void *, float, float);
extern void follow_camera_start_slide(void);
extern void follow_camera_set_height(float, float);
extern void follow_camera_set_distance(float, float, int);
extern void follow_camera_set_look_height(int, float, float);
extern void follow_camera_no_pull_back(void);
extern void follow_camera_set_keep_orbit(int);
extern void follow_camera_set_lateral_spring(float, float);
extern void set_follow_camera_angle_blend_from_position(int, float, float);

/* Asks for what the state of the hero needs in this frame: behind the back of a hero who hangs from a ledge, another
   distance and height while they swim, glide, or play as Clank or Giant Clank, a calmer view with an item that has an
   animation of its own (Hero.items, anim_held). It also turns to CameraFollow.look_moby, notes whether a moby near the
   hero wants to be looked at, and calls the function of the Swingshot targets. The last part would let the camera swing
   wide in a fast turn, but it is switched off. */
void follow_camera_apply_overrides(Camera *camera) {
    FollowCameraControl *control;
    FollowCameraTarget *target;
    FollowCameraCollision *collision;
    FollowCameraState *state;
    CameraSystem *cameras;
    CameraSystem *cameras2;
    TargetLook *target_look;
    f32 dir[4]; /* later the turns of the last four frames */
    f32 amount, sum;
    s32 gliding = 0;
    s32 count, i;
    s16 frames;
    s32 *hit;
    MobyTargetInfo *info;

    control = &CURRENT_STATE(camera)->control;
    if (hero74.camera_id == HERO_CAMERA_LEDGE && control->mode != FOLLOW_CONTROL_LOCKED) {
        amount = FastAddRots(hero74.ledge_normal_yaw, DEG(180));
        dir[0] = FastCos(amount);
        dir[1] = FastSin(amount);
        dir[2] = 0.0f;
        set_follow_camera_angle_blend_from_direction(dir, DEG(12), dir[2]);
        follow_camera_start_slide();
    }
    if (hero74.state.control_mode == HERO_MODE_SWIM) {
        CURRENT_STATE(camera)->target.look_height = 0.25f;
        follow_camera_set_height(0.5f, 0.003f);
    }
    if (hero74.state.control_mode == HERO_MODE_GLIDE) {
        gliding = 1;
        {
            FollowCameraTarget *glide_target = &CURRENT_STATE(camera)->target;
            if (hero74.vehicle_mode == HERO_AS_CLANK) {
                glide_target->look_height = 0.25f;
                follow_camera_set_height(1.5f, 0.003f);
            } else {
                glide_target->look_height = 0.25f;
                follow_camera_set_height(2.5f, 0.003f);
            }
        }
    }
    if (hero74.state.control_mode == HERO_MODE_SLIDE)
        CURRENT_STATE(camera)->target.look_height = 0.25f;
    if (hero74.vehicle_mode == HERO_AS_CLANK) {
        if (control->volume == 0) {
            target = &CURRENT_STATE(camera)->target;
            follow_camera_set_distance(3.0f, 0.003f, 1);
            if (gliding == 0) {
                target->look_height = 1.0f;
                follow_camera_set_height(1.0f, 0.003f);
            }
        }
        CURRENT_STATE(camera)->collision.step_growth = 0.6f;
    }
    if (hero74.vehicle_mode == HERO_AS_GIANT_CLANK) {
        if (control->mode < FOLLOW_CONTROL_GIANT_CLANK) {
            follow_camera_set_look_height(0, AS_FLOAT(follow_cam_vehicle2_eye_offset), 0.005f);
            follow_camera_set_distance(AS_FLOAT(follow_cam_vehicle2_distance), 0.003f, 1);
            follow_camera_set_height(AS_FLOAT(follow_cam_vehicle2_height), 0.003f);
        }
        follow_camera_no_pull_back();
        collision = &CURRENT_STATE(camera)->collision;
        {
            f32 growth = AS_FLOAT(follow_camera_vehicle_probe_step_growth_gp);
            f32 scale = AS_FLOAT(follow_camera_vehicle_probe_scale_gp);
            collision->step_growth = growth;
            collision->probe_scale = scale;
        }
    }
    if (hero74.item_anim_held != 0 && hero74.state.control_mode != HERO_MODE_GRIND) {
        follow_camera_set_keep_orbit(0);
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.04f, 0.2f);
    }
    target_look = &gCameraLvl.target_look;
    if (target_look->apply != 0)
        target_look->apply();
    cameras = &gCameraLvl;
    if (cameras->follow.look_moby != 0 && control->mode < FOLLOW_CONTROL_GIANT_CLANK) {
        if ((s8)cameras->follow.look_moby->state < 0) {
            cameras->follow.look_moby = 0;
        } else {
            /* The turn starts again when the player moves the camera. */
            if (0.3f <= absolute_float(PAD->analog[RIGHT_X]) || 0.3f <= absolute_float(PAD->analog[RIGHT_Y])) {
                cameras->follow.look_frames = 0;
            }
            cameras2 = &gCameraLvl;
            cameras2->follow.look_frames++;
            if (scale_ticks(LOOK_MOBY_TICKS) < cameras2->follow.look_frames)
                cameras2->follow.look_frames = scale_ticks(LOOK_MOBY_TICKS);
            amount = IntToFloat(cameras2->follow.look_frames) / IntToFloat(scale_ticks(LOOK_MOBY_TICKS));
            set_follow_camera_angle_blend_from_position((s32)&cameras2->follow.look_moby->pos, amount * DEG(12), 0.0f);
        }
    }
    control->mode = FOLLOW_CONTROL_NONE;
    count = coll_sphere_mobys(15.0f, &hero74.motion.pos, COLL_NO_LEVEL, hero74.moby, 0);
    if (count > 0) {
        hit = (s32 *)coll_sphere_moby_hits;
        for (i = 0; i < count; hit++, i++) {
            info = (MobyTargetInfo *)get_moby_target_info_lvl(*hit);
            if (info != 0 && (f32)info->steers_camera != 0.0f) {
                control->mode = FOLLOW_CONTROL_NEAR_MOBY;
                break;
            }
        }
    }
    if (hero74.state.current == HERO_STATE_THRUSTER_HOVER && (PAD->held & (PAD_L2 | PAD_R2))) {
        follow_camera_set_keep_orbit(0);
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.04f, 0.2f);
        {
            FollowCameraState *state2 = CURRENT_STATE(camera);
            state2->turn_rise_frames = 0;
            state2->turn_frames = 0;
            state2->turn_fade_frames = 0;
        }
        return;
    }
    /* When the hero's heading changes fast, let the camera slide, and follow last frame's position less. */
    if (*(s32 *)&follow_camera_rotation_slide_enabled_gp == 0)
        return;
    state = CURRENT_STATE(camera);
    sum = 0.0f;
    {
        s32 j = 0, next;
        f32 *turn = dir;
        char *view = camera_view;
        f32 *yaws = (f32 *)view + 44; /* CameraFollow.yaw_hist, from its second */
        do {
            next = j + 1;
            *turn = FastDiffRots(yaws[j - 1], yaws[j]);
            sum += *turn;
            turn++;
            j = next;
        } while (j < 4);
    }

    sum *= 0.25f;
    {
        f32 steady = sum * 5.0f;
        if (1.0f < steady)
            steady = 1.0f;
        steady = 1.0f - steady;
        if (steady < AS_FLOAT(follow_camera_rotation_slide_trigger_threshold_gp))
            state->turn_frames = scale_ticks(TURN_SLIDE_TICKS);
    }
    if (state->turn_frames != 0) {
        if (FastDecTimer(&state->turn_frames))
            state->turn_fade_frames = scale_ticks(TURN_SLIDE_FADE_TICKS);
        follow_camera_start_slide();
        frames = ++state->turn_rise_frames;
        if (scale_ticks(TURN_SLIDE_RISE_TICKS) < frames)
            state->turn_rise_frames = scale_ticks(TURN_SLIDE_RISE_TICKS);
        amount = IntToFloat(state->turn_rise_frames) / IntToFloat(scale_ticks(TURN_SLIDE_RISE_TICKS));
        follow_camera_set_lateral_spring(
            (AS_FLOAT(follow_camera_rotation_slide_lateral_spring_target_gp) - 0.015f) * amount + 0.015f, 0.2f);
        follow_cam_turn_blend_weight = 0.0f;
    } else if (state->turn_fade_frames != 0) {
        FastDecTimer(&state->turn_fade_frames);
        amount = IntToFloat(state->turn_fade_frames) / IntToFloat(scale_ticks(TURN_SLIDE_FADE_TICKS));
        amount *= -NORMAL_TURN_WEIGHT;
        amount += NORMAL_TURN_WEIGHT;
        follow_cam_turn_blend_weight = amount;
        state->turn_rise_frames = 0;
    } else {
        state->turn_rise_frames = 0;
        follow_cam_turn_blend_weight = NORMAL_TURN_WEIGHT;
    }
}
extern float camera_view_vertical_axis[]; /* CameraFollow.up_target */
extern float follow_cam_min_eye_distance SDATA(follow_cam_min_eye_distance);

/* What coll_line looks for when the camera is put behind the hero; the second also has type 2 (what these types are is
   not known). */
#define SNAP_MASK 148
#define SNAP_MASK_2 150

/* ---- Start and restart ---- */

/* Builds the follow camera's view from its target. With snap it first puts the camera behind the hero, at the orbit's
   distance and height, half a unit in front of any wall in between. */
void rebuild_follow_camera_pose(int snap) {
    CameraSystem *cameras = &gCameraLvl;
    Camera *camera = cameras->current;
    CameraFollow *follow = &cameras->follow;
    FollowCameraState *state = CURRENT_STATE(camera);
    FollowCameraOrbit *orbit = &state->orbit;
    FollowCameraTarget *target = &state->target;
    float up[4], rise[4], look[4], eye[4]; /* eye is the point looked at, near the hero's head */
    int mask;
    float *from, *to;
    if (snap) {
        float offset[4], part[4], basis[12], way[4], start[4];
        float length;
        Hero *hero = (Hero *)g_hero;
        char *hero2, *hero3;
        part[0] = -orbit->distance;
        part[1] = 0.0f;
        part[2] = orbit->height;
        part[3] = 0.0f;
        mask = SNAP_MASK;
        copy_matrix3x4(basis, hero); /* not used */
        transform_vector_by_basis(offset, part, &target->moby->rot_row0);
        FastVecAdd(&camera->pos, &target->pos, offset);
        FastVecScale(rise, &target->moby->rot_row2, target->look_height);
        FastVecAdd(eye, &target->pos, rise);
        /* A hit right at the start says the point is inside something: use the other mask. */
        if (coll_line(eye, &camera->pos, mask, (int)hero->moby, 0)) {
            if (vec_distance_xy(collision_hit_point_a, eye) < 0.001f)
                mask = SNAP_MASK_2;
        }
        hero2 = g_hero;
        if (coll_line(eye, &camera->pos, mask, (int)((Hero *)hero2)->moby, 0)) {
            FastVecSub(way, (float *)collision_hit_point_a, eye);
            length = FastVecLength(way);
            if (length == 0.0f) {
                qcopy(&camera->pos, &target->pos);
            } else if (length < follow_cam_min_eye_distance) {
                /* The wall is too close to the hero: push a sphere out of it, three times at most, and put the camera
                   on that side instead. */
                float radius = 0.5f;
                int i;
                FastVecScale(rise, &target->moby->rot_row2, radius);
                FastVecAdd(eye, &target->pos, rise);
                qcopy(start, eye);
                for (i = 0; i < 3; i++) {
                    if (coll_sphere(radius, eye, COLL_MOVES, 0)) {
                        qcopy(eye, coll_hit_position);
                    } else if (i == 0) {
                        radius += 0.25f;
                    } else {
                        break;
                    }
                }
                FastVecSub(way, eye, start);
                length = FastVecLength(way);
                if (length == 0.0f) {
                    qcopy(&camera->pos, &target->pos);
                } else {
                    FastVecScale(way, way, orbit->distance / length);
                    FastVecAdd(&camera->pos, start, way);
                    hero3 = g_hero;
                    if (coll_line(start, &camera->pos, mask, (int)((Hero *)hero3)->moby, 0)) {
                        FastVecSub(way, (float *)collision_hit_point_a, eye);
                        length = FastVecLength(way);
                        if (length == 0.0f) {
                            qcopy(&camera->pos, &target->pos);
                        } else {
                            FastVecScale(way, way, (length - 0.5f) / length);
                            FastVecAdd(&camera->pos, eye, way);
                        }
                    }
                }
            } else {
                FastVecScale(way, way, (length - 0.5f) / length);
                FastVecAdd(&camera->pos, eye, way);
            }
        }
        /* Straight above or below the target there is no direction to look along: move the camera to a random side. */
        FastVecSub(offset, &camera->pos.x, &target->pos.f[0]);
        length = FastVecDot(offset, &follow->up_target);
        FastVecScale(part, &follow->up_target, length);
        FastVecSub(offset, offset, part);
        if (FastVecLength(offset) < 0.05f) {
            if (random_integer_below(2))
                camera->pos.x += 0.5f;
            else
                camera->pos.x -= 0.5f;
            if (random_integer_below(2))
                camera->pos.y += 0.5f;
            else
                camera->pos.y -= 0.5f;
            camera->pos.z += 0.5f;
        }
    }
    from = &camera->pos.x;
    to = &camera->prev_pos.x;
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    qcopy(up, camera_view_vertical_axis);
    vec_scale_to_length(rise, up, target->look_height);
    FastVecAdd(eye, rise, &target->pos);
    FastVecSub(look, eye, &camera->pos.x);
    vec_scale_to_length(camera->basis, look, 1.0f);
    qcopy(&camera->basis[2], up);
    FastVecCross(&camera->basis[1], camera, &camera->basis[2]);
    vec_scale_to_length(&camera->basis[1], &camera->basis[1], 1.0f);
    FastVecCross(&camera->basis[2], &camera->basis[1], camera);
    qcopy(camera->type_data, (char *)camera);
}
extern char hero_gravity_dir_r[] __asm__("D_0013F6E0");

/* Takes over the follow camera from where the camera already is, so that the view does not jump: the target is the
   hero, and the offset is what is between the two.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/002e5e38.c, FUN_L00_002e6bf8. */
void reset_follow_camera_state_from_position(Camera *camera) {
    float up[4];
    float rise[4];
    FollowCameraState *state;
    char *pos;
    FollowCameraOrbit *orbit;
    FollowCameraTarget *target;

    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        pos = (char *)camera->state_buf;
        state = (FollowCameraState *)pos;
        orbit = &state->orbit;
        pos += 64; /* KEPT: to FollowCameraState.target; retail moves this pointer and copies it to target */
        target = (FollowCameraTarget *)pos;
        FastVecScale(up, hero_gravity_dir_r, -1.0f);
        qcopy(&target->pos, hero_gravity_dir_r - 528); /* Hero.motion.pos */
        qcopy(&state->target.eased, pos);
        FastVecScale(&state->target.pos_up, up, FastVecDot(pos, up));
        clear_u64_value(state->target.side_vel);
        clear_u64_value(state->target.up_vel);
        clear_u64_value(state->target.eased_look_vel);
        FastVecScale(rise, up, orbit->height);
        FastVecAdd(&state->target.origin, rise, &target->pos);
        FastVecScale(rise, up, ((FollowCameraTarget *)pos)->look_height);
        FastVecAdd(&state->target.eased_look, rise, &target->pos);
        qcopy(&state->target.look, &state->target.eased_look);
        FastVecSub(&orbit->offset, &camera->pos, &state->target.origin);
        qcopy(&state->orbit.eased_offset, &orbit->offset);
        qcopy(&state->eye, &camera->pos);
        FastVecAdd(&state->collision.eye, &state->target.origin, &orbit->offset);
        state->control.volume = 0;
    }
}
extern Hero g_hero_r __asm__("D_0013F450");
extern char gHeroPos_r[] __asm__("D_0013F4D0");
extern int follow_cam_manual_turn_frames SDATA(follow_cam_manual_turn_frames);
extern int follow_cam_manual_turn_counted SDATA(follow_cam_manual_turn_counted);
extern float follow_cam_turn_blend_weight_r __asm__("D_L00_0015F040") MACRO_ADDR;
extern Camera *level_previous_camera; /* gCameraLvl.previous */

#define DEFAULT_DISTANCE 4.64f
#define PULL_IN_TICKS 2000 /* pull_in_frames when the way back out starts; it is nearly out well before the end */

/* Sets up the state of the follow camera (its activate hook): the default distance is 4.64, the orbit's centre 2 and
   the point looked at 1.5 above the hero. When the switch was a hand-off (CAMERA_HANDED_OFF) it goes on from the
   view it finds, else it starts behind the hero. */
void follow_camera_setup(Camera *camera) {
    FollowCameraTarget *target;
    FollowCameraOrbit *orbit;
    FollowCameraState *state;
    FollowCameraState *state2;
    FollowCameraView *view;
    FollowCameraState *state3;
    FollowCameraCollision *collision;
    char *unused; /* KEPT: these three point to the state first, then to a part of it */
    char *turn;
    char *control;
    FollowCameraUnused2 *unused2;
    int ticks;
    float pull_in;
    float up_part[4];
    float side_part[4];

    follow_cam_manual_turn_frames = 0;
    follow_cam_manual_turn_counted = 0;
    target = &CURRENT_STATE(camera)->target;
    qcopy(&target->pos, gHeroPos_r);
    target->look_height = 1.5f;
    target->moby = g_hero_r.moby;
    target->mode = FOLLOW_CAMERA_ON_GROUND;
    target->sliding = 0;
    target->side_damping = 0.2f;
    target->side_stiffness = follow_cam_target_stiffness;
    target->up_stiffness = follow_cam_target_stiffness;
    target->up_damping = 0.2f;
    target->look_height_stiffness = 0.005f;
    target->blend_frames = 0;
    target->slide_frames = 0;
    CLEAR_BITS(target->look_height_goal);
    target->look_height_set = 0;
    CLEAR_BITS(target->look_height_vel);

    orbit = &CURRENT_STATE(camera)->orbit;
    orbit->distance = DEFAULT_DISTANCE;
    orbit->distance_stiffness = 0.003f;
    orbit->height_stiffness = 0.003f;
    orbit->height = 2.0f;
    orbit->rest_distance = DEFAULT_DISTANCE;
    CLEAR_BITS(orbit->yaw_step);
    CLEAR_BITS(orbit->pitch_step);
    CLEAR_BITS(orbit->dist_vel);
    CLEAR_BITS(orbit->yaw_vel);
    CLEAR_BITS(orbit->pitch_vel);
    orbit->distance_set = 0;
    orbit->height_set = 0;
    CLEAR_BITS(orbit->distance_vel);
    CLEAR_BITS(orbit->height_vel);

    state = CURRENT_STATE(camera);
    state->keep_orbit = 1;
    state->turn_frames = 0;
    state->turn_fade_frames = 0;
    state->turn_rise_frames = 0;
    follow_cam_turn_blend_weight_r = NORMAL_TURN_WEIGHT;

    state2 = CURRENT_STATE(camera);
    state2->view.blend_frames = 0;
    view = &state2->view;
    CLEAR_BITS(view->height_vel);
    CLEAR_BITS(view->look_height_vel);
    view->pitch_down = 0;
    CLEAR_BITS(view->tilt);
    CLEAR_BITS(view->tilt_vel);

    unused = (char *)camera->state_buf;
    ((FollowCameraState *)unused)->unused.unk_00 = 0;
    unused = (char *)&((FollowCameraState *)unused)->unused;
    ((FollowCameraUnused *)unused)->unk_08 = 0.005f;
    ((FollowCameraUnused *)unused)->unk_0C = 0.2f;
    ((FollowCameraUnused *)unused)->unk_10 = DEG(9);
    ((FollowCameraUnused *)unused)->unk_04 = 0;
    ((FollowCameraUnused *)unused)->unk_14 = 14.2857f;

    turn = (char *)camera->state_buf;
    CLEAR_BITS(((FollowCameraState *)turn)->turn.yaw);
    turn = (char *)&((FollowCameraState *)turn)->turn;
    ((FollowCameraTurn *)turn)->yaw_speed = follow_camera_yaw_speed_r;
    ((FollowCameraTurn *)turn)->unk_18 = DEG(30);
    CLEAR_BITS(((FollowCameraTurn *)turn)->pitch);
    CLEAR_BITS(((FollowCameraTurn *)turn)->yaw_vel);
    CLEAR_BITS(((FollowCameraTurn *)turn)->pitch_vel);
    ((FollowCameraTurn *)turn)->flags = 0;
    CLEAR_BITS(((FollowCameraTurn *)turn)->auto_yaw);
    CLEAR_BITS(((FollowCameraTurn *)turn)->carry_yaw);
    CLEAR_BITS(((FollowCameraTurn *)turn)->auto_pitch);

    control = (char *)camera->state_buf;
    ((FollowCameraState *)control)->control.volume = 0;
    control = (char *)&((FollowCameraState *)control)->control;
    ((FollowCameraControl *)control)->mode = 0;
    ((FollowCameraControl *)control)->pull_back_frames = 0;
    ((FollowCameraControl *)control)->no_pull_back = 0;
    ((FollowCameraControl *)control)->pull_back = orbit->distance;
    ((FollowCameraControl *)control)->pull_back_goal = follow_cam_default_pull_back_distance;

    state3 = CURRENT_STATE(camera);
    ticks = scale_ticks(PULL_IN_TICKS);
    collision = &state3->collision;
    collision->pull_in = 0.0f;
    collision->let_out = 0;
    collision->unk_36 = 0;
    collision->surface = 0;
    collision->blocked_frames = 0;
    collision->pull_in_frames = ticks;
    collision->probe_scale = l00_follow_camera_probe_scale;
    collision->step_growth = l00_follow_camera_probe_step_growth;
    collision->steps = l00_follow_camera_probe_steps;
    collision->mask = gCamSphereMaskBaseLvl_r;
    clear_u64_value(state3->collision.unk_10);

    unused2 = &CURRENT_STATE(camera)->unused_2;
    unused2->unk_28 = 0;
    unused2->unk_24 = 0;
    qcopy(unused2->unk_00, gHeroPos_r);
    qcopy(unused2->unk_10, gHeroPos_r);

    if (camera->handoff_state == CAMERA_HANDED_OFF) {
        reset_follow_camera_state_from_position(camera);
        qcopy(camera->type_data, camera->basis);
        if (level_previous_camera->id == HERO_CAMERA_SWINGSHOT && g_hero_r.frames_off_ground.s == 0) {
            state2->view.blend_frames = 0;
        } else {
            view->blend_frames = scale_ticks(follow_cam_view_blend_time);
        }
    } else {
        follow_camera_reset(camera);
        rebuild_follow_camera_pose(1);
    }
    /* From here on it goes back out from the distance it has now; from too far away it starts to come in at once. */
    FastVecSub(&orbit->offset, &camera->pos, &target->origin);
    qcopy(&orbit->eased_offset, &orbit->offset);
    qcopy(&state->eye, &camera->pos);
    qcopy(&collision->eye, &camera->pos);
    FastVecScale(up_part, hero_gravity_dir_r, FastVecDot(&orbit->offset, hero_gravity_dir_r));
    FastVecSub(side_part, &orbit->offset, up_part);
    pull_in = orbit->distance - FastVecLength(side_part);
    collision->pull_in = pull_in;
    if (pull_in < -0.1f) {
        collision->let_out = 1;
    }
    view->height = orbit->height;
    view->look_height = target->look_height;
    camera->transition_state = CAMERA_TRANSITION_NONE;
}

/* ---- Keeping out of walls ----

   follow_camera_avoid_mobies runs these tests. The camera's place is orbit.offset from the orbit's centre
   (target.origin). A wall can turn the offset, or shorten it: collision.pull_in is by how much. The camera goes back
   out slowly once nothing is hit; it waits as long as a wall is hit, or the player pushes the stick right or down. */

extern Hero g_hero_r2 __asm__("D_0013F450");
extern float follow_cam_collision_pull_in_speed SDATA(follow_cam_collision_pull_in_speed);

short scale_ticks_short(int) __asm__("func_001F9850");

/* pull_in_frames after a hit. The way back out starts when nothing is hit and the stick is not pushed right or down;
   once it has started it goes on even with the stick pushed. */
#define PULL_IN_WAIT_TICKS (PULL_IN_TICKS + 180)

/* Takes over pos, where the collision tests put the camera, as the new offset. At a floor or a ceiling, or with no wall
   hit, it keeps its distance; else the distance may only get smaller, down to follow_cam_min_eye_distance, unless a
   camera volume was hit or the hero falls. A player who turns the camera into a wall brings it closer still. in_volume:
   a camera volume was hit, hit: a wall was. Returns whether the camera hit something or was too close; a floor or a
   ceiling counts only when it was a wall hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e7138. */
int update_follow_camera_orbit_after_collision(Camera *camera, void *pos, int in_volume, int hit) {
    FollowCameraState *state = CURRENT_STATE(camera);
    FollowCameraOrbit *orbit = &state->orbit;
    FollowCameraCollision *collision = &state->collision;
    FollowCameraTarget *target = &state->target;
    float old_length, length, min_length;
    old_length = FastVecLength(&orbit->offset);
    FastVecSub(&orbit->offset, pos, &state->target.origin);
    if (collision->surface) {
        vec_scale_to_length(&orbit->offset, &orbit->offset, orbit->distance - collision->pull_in);
        return hit;
    }
    length = FastVecLength(&orbit->offset);
    if (g_hero_r2.vehicle_mode != HERO_AS_GIANT_CLANK && absolute_float(g_controller_state_analog) > 0.05f && hit) {
        length -= (follow_cam_collision_pull_in_speed)*frame_scale;
        collision->pull_in_frames = scale_ticks_short(PULL_IN_WAIT_TICKS);
    }
    min_length = (follow_cam_min_eye_distance);
    if (!in_volume && g_hero_r2.state.control_mode != HERO_MODE_FALL && old_length < length) {
        FastVecScale(&orbit->offset, &orbit->offset, old_length / length);
        collision->pull_in = orbit->distance - old_length;
        return hit;
    }
    if (length < min_length) {
        if (length <= 1e-4f)
            vec_scale_to_length(&orbit->offset, &target->moby->rot_row0, -min_length); /* behind the hero */
        else
            FastVecScale(&orbit->offset, &orbit->offset, min_length / length);
        length = (follow_cam_min_eye_distance);
    }
    collision->pull_in = orbit->distance - length;
    return 1;
}
extern CameraFollow camera_view_r2 __asm__("D_L00_00166F10");
extern Vec4 collision_hit_point_r __asm__("D_L00_00173F60");
extern Vec4 coll_resolved_pos_r __asm__("D_L00_00173F70"); /* coll_hit_position */

extern s32 compute_follow_camera_radial_collision_positions_r(Vec4 *, f32) __asm__("func_L00_002E5630");
extern s32 coll_sphere_r(Vec4 *, f32, s32, s32) __asm__("func_L00_001F10E0");
extern s32 update_follow_camera_orbit_after_collision_r(Camera *, Vec4 *, s32, s32) __asm__("func_L00_002E85E8");

#define SURFACE_UNKNOWN 2 /* FollowCameraCollision.surface, only inside this function */

/* Pushes the camera's place out of walls and camera volumes, three times at most, and notes whether it touches a
   ceiling or a floor. Returns what update_follow_camera_orbit_after_collision says.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/002e5e38.c, FUN_L00_002e7318. */
s32 resolve_follow_camera_endpoint_collisions(Camera *camera) {
    Vec4 pos;
    Vec4 push;
    FollowCameraState *state = CURRENT_STATE(camera);
    FollowCameraCollision *collision = &state->collision;
    FollowCameraTarget *target = &state->target;
    FollowCameraOrbit *orbit = &state->orbit;
    FollowCameraState *current;
    f32 radius;
    f32 along;
    s32 mask;
    s32 i;
    s32 in_volume = 0;
    s32 hit = 0;
    s32 result;
    CameraFollow *view = &camera_view_r2;

    FastVecAdd(&pos, &state->target.origin, &orbit->offset);
    collision->surface = SURFACE_UNKNOWN;
    current = (FollowCameraState *)((Camera **)view)[-4]->state_buf; /* gCameraLvl.current */
    mask = collision->mask;
    radius = BIGGEST_PROBE(current);
    i = 0;
    while (i < 3) {
        if (compute_follow_camera_radial_collision_positions_r(&pos, radius)) {
            in_volume = 1;
        } else {
            if (!coll_sphere_r(&pos, radius, mask, (s32)view->hero_coll_moby))
                break;
            hit = 1;
        }
        if (collision->surface != 0) {
            FastVecSub(&push, &collision_hit_point_r, &pos);
            vec_scale_to_length(&push, &push, 1.0f);
            along = FastVecDot(&view->up_target, &push);
            if (along > 0.75f)
                collision->surface = 1;
            else if (along < -0.75f)
                collision->surface = -1;
            else
                collision->surface = 0;
        }
        qcopy(&pos, &coll_resolved_pos_r);
        i++;
    }
    result = update_follow_camera_orbit_after_collision_r(camera, &pos, in_volume, hit);
    FastVecAdd(&collision->eye, &target->origin, &orbit->offset);
    if (collision->surface == SURFACE_UNKNOWN)
        collision->surface = 0;
    return result;
}

/* A test that retail left out: never a collision. KEPT: the unused buffer gives the function its stack frame. */
long return_follow_camera_no_collision(void) {
    char buf[80];
    return 0;
}

/* The move that takes a probe out of a wall. on_line is the point of the line from the orbit's centre to the camera
   that is nearest to the hit; it goes `more` further away from the hit, and then to the distance `length` from the
   orbit's centre. out is the way from `probe` to there. */
void compute_follow_camera_collision_delta(Camera *camera, float *out, float *on_line, float *hit, float *probe,
                                           float more, float length) {
    float away[4];
    float step[4];
    float from_origin[4];
    float moved[4];
    char *origin = (char *)camera->state_buf;
    FastVecSub(away, on_line, hit);
    origin += 144; /* KEPT: to FollowCameraState.target.origin; retail moves the pointer itself */
    vec_scale_to_length(step, away, more);
    FastVecAdd(on_line, on_line, step);
    FastVecSub(from_origin, on_line, (float *)origin);
    vec_scale_to_length(from_origin, from_origin, length);
    FastVecAdd(moved, origin, from_origin);
    FastVecSub(out, moved, probe);
}
extern int coll_sphere_r2(void *, int, void *, float) __asm__("func_L00_001F10E0");

extern void compute_follow_camera_collision_delta_r(void *, void *, void *, void *, void *, float,
                                                    float) __asm__("func_L00_002E89E0");
extern Camera *g_current_follow_cam_r2 __asm__("D_L00_00166F00");
extern char coll_resolved_pos_r2[] __asm__("D_L00_00173F70"); /* coll_hit_position */
extern int gCamSphereMaskLvl_r __asm__("D_L00_0015F05C") MACRO_ADDR;
extern char g_hero_r3[] __asm__("D_0013F450");

extern int func_L00_002E8AC8_r(Camera *camera, float *pos, int unused, float length,
                               float radius) __asm__("func_L00_002E8AC8");

/* A hit counts only when it is nearer to the line than this: three quarters of the size of the sweep at that point. */
#define ALLOWED_NEAR_LINE                                                                            \
    near = fast_vec_dist(&state->target.origin, on_line.f) / (orbit->distance - collision->pull_in); \
    near = (follow_cam_min_distance_gp + (biggest - follow_cam_min_distance_gp) * near) * 0.75f;

/* Moves a probe at pos (size radius, `length` from the orbit's centre) out of the wall it touches, three times at most.
   A hit counts only when it is closer to the line from the orbit's centre to the camera than ALLOWED_NEAR_LINE. Returns
   1 when the first one counted. The caller made the first test: its result is still in coll_hit_result. */
int func_L00_002E8AC8_r(Camera *camera, float *pos, int unused, float length, float radius) {
    Vec4 moved;
    Vec4 back;
    Vec4 start;
    Vec4 hit;
    Vec4 pushed;
    Vec4 end;
    Vec4 on_line;
    Vec4 more;
    FollowCameraState *current = CURRENT_STATE(g_current_follow_cam_r2);
    FollowCameraState *state = CURRENT_STATE(camera);
    FollowCameraOrbit *orbit = &state->orbit;
    FollowCameraCollision *collision = &state->collision;
    int result = 0;
    float biggest;
    float distance;
    float near;

    biggest = BIGGEST_PROBE(current);
    clear_u64_value(&moved);
    qcopy(&start, pos);
    qcopy(&hit, collision_hit_point_a);
    qcopy(&pushed, coll_resolved_pos_r2);
    FastVecAdd(&end, &state->target.origin, &orbit->offset);
    distance = get_nearest_point_on_path_piece(&on_line, hit.f, &state->target.origin, &end, 0.0f);
    ALLOWED_NEAR_LINE
    if (distance < near) {
        result = 1;
        compute_follow_camera_collision_delta_r(camera, &moved, &on_line, &hit, &start, near - distance, length);
        /* From the place where the collision put it: does it still touch something? */
        qcopy(pos, &pushed);
        if (coll_sphere_r2(pos, gCamSphereMaskLvl_r, (void *)((Hero *)g_hero_r3)->moby, radius)) {
            FastVecSub(&back, &start, pos);
            FastVecAdd(&hit, collision_hit_point_a, &back);
            distance = get_nearest_point_on_path_piece(&on_line, hit.f, &state->target.origin, &end, 0.0f);
            ALLOWED_NEAR_LINE
            if (distance < near) {
                compute_follow_camera_collision_delta_r(camera, &more, &on_line, &hit, &start, near - distance, length);
                FastVecAdd(&moved, &moved, &more);
                qcopy(pos, coll_resolved_pos_r2);
                if (coll_sphere_r2(pos, gCamSphereMaskLvl_r, (void *)((Hero *)g_hero_r3)->moby, radius)) {
                    FastVecSub(&back, &start, pos);
                    FastVecAdd(&hit, collision_hit_point_a, &back);
                    distance = get_nearest_point_on_path_piece(&on_line, hit.f, &state->target.origin, &end, 0.0f);
                    ALLOWED_NEAR_LINE
                    if (distance < near) {
                        compute_follow_camera_collision_delta_r(camera, &more, &on_line, &hit, &start, near - distance,
                                                                length);
                        FastVecAdd(&moved, &moved, &more);
                    }
                }
            }
        }
    }
    FastVecAdd(pos, &start, &moved);
    return result;
}

extern Vec4 collision_hit_point;

/* 1 when the sweep's probe number 1 hit something on the side of the orbit's centre. That cannot block the
   view. */
int reject_follow_camera_first_step_backward_hit(Camera *camera, int step, float *probe) {
    Vec4 diff;
    FollowCameraOrbit *orbit;

    if (step == 1) {
        orbit = &CURRENT_STATE(camera)->orbit;
        FastVecSub(&diff, &collision_hit_point, probe);
        if (FastVecDot(&diff, &orbit->offset) < 0.0f) {
            return 1;
        }
    }
    return 0;
}
extern int coll_sphere_b(void *, int, void *, float) __asm__("func_L00_001F10E0");
extern int reject_follow_camera_first_step_backward_hit_f(void *, int, float *, float) __asm__("func_L00_002E8E78");

extern int gCamSphereMaskLvl MACRO_ADDR;

/* Sweeps bigger and bigger probes from the orbit's centre to the camera, and turns the offset past what they hit. While
   the player turns the camera into a wall it also comes closer. Returns 1 if a probe was in the way. */
int resolve_follow_camera_orbit_path_collisions(Camera *camera) {
    Vec4 offset, probe, dir, step, before, way;
    FollowCameraTarget *target;
    int turned;
    int i;
    float radius, length;
    FollowCameraState *state;
    FollowCameraOrbit *orbit;
    FollowCameraCollision *collision;
    turned = 0;
    state = CURRENT_STATE(camera);
    target = &state->target;
    orbit = &state->orbit;
    collision = &state->collision;
    qcopy(&offset, &orbit->offset);
    length = 0.0f;
    qcopy(&probe, &state->target.origin);
    radius = follow_cam_min_distance_gp;
    vec_scale_to_length(&dir, &offset, 1.0f);
    i = 0;
    while (i < truncate_float_to_s32(collision->steps - 1.0f)) {
        /* The first probe is at the centre itself and is not tested. In a camera volume the walls do not count. */
        if (i > 0 && test_follow_camera_point_in_collision_volume((QuadCorner *)&probe) == 0) {
            Hero *hero = (Hero *)g_hero;
            if (coll_sphere_b(&probe, gCamSphereMaskLvl, *(void **)&hero->moby, radius) != 0 &&
                reject_follow_camera_first_step_backward_hit_f(camera, i, probe.f, radius) == 0) {
                qcopy(&step, &collision_hit_point);
                qcopy(&before, &probe);
                if (adjust_follow_camera_orbit_probe_for_collisions(camera, &probe, i, length, radius) != 0) {
                    turned = 1;
                    if (hero->vehicle_mode != HERO_AS_GIANT_CLANK) {
                        if (absolute_float(*(float *)(&g_controller_state_analog)) > 0.05f) {
                            FastVecSub(&way, &step, &before);
                            vec_scale_to_length(&way, &way, 1.0f);
                            /* Only at a wall, not at a floor or a ceiling. */
                            if (absolute_float(FastVecDot(camera_view_vertical_axis, &way)) < 0.75f) {
                                int frames = scale_ticks(PULL_IN_WAIT_TICKS);
                                float min_length = follow_cam_min_eye_distance;
                                collision->pull_in += follow_cam_collision_pull_in_speed * frame_scale;
                                collision->pull_in_frames = frames;
                                if (orbit->distance - collision->pull_in < min_length) {
                                    collision->pull_in = orbit->distance - min_length;
                                }
                            }
                        }
                    }
                    /* The line now goes through where the probe is free. */
                    FastVecSub(&way, &probe, &target->origin.f[0]);
                    vec_scale_to_length(&orbit->offset, &way, orbit->distance - collision->pull_in);
                    vec_scale_to_length(&dir, &orbit->offset, 1.0f);
                }
            }
        }
        radius += collision->probe_scale * collision->step_growth;
        length += radius;
        FastVecScale(&step, &dir, radius * ((orbit->distance - collision->pull_in) / orbit->distance));
        i++;
        FastVecAdd(&probe, &probe, &step);
    }
    return turned;
}
extern Moby *follow_cam_hidden_collision_mobies[];
extern f32 follow_cam_moby_min_distance SDATA(follow_cam_moby_min_distance);
extern int camera_collision_mask SDATA(camera_collision_mask);
extern float g_frame_scale_sq MACRO_ADDR;

/* KEPT: hero, level and collision result, each with the address that retail uses here. */
#define HERO_HERE (*(Hero *)g_hero)
#define LEVEL_FROM_BLOCK (*(int *)((char *)&g_frame_scale_sq + 0x20)) /* g_current_level_index */
#define LEVEL (*(int *)&g_current_level_index)
#define HIT_HERE (*(CollisionHit *)((u8 *)&collision_hit_point - 0x20)) /* coll_hit_result */

s32 coll_sphere_mobys_v(void *, s32, void *, s32, f32) __asm__("func_L00_001F2BE8");
void lerp_vector_f(void *, void *, void *, f32) __asm__("func_001F9C08"); /* KEPT: with the float last, as here */
void InitDirectionalHitQuery_v(void *, void *, s32, void *, f32) __asm__("func_L00_0025A8C0");

/* Two classes with no name yet: big things on Quartu that only Giant Clank can break. */
#define UNKNOWN_CLASS_A 154
#define UNKNOWN_CLASS_B 255

#define HIDDEN_TICKS 30 /* a hero out of sight for so long resets the camera */

/* Is the hero in a death where the view may be blocked: in ice water, or in deadly ground on Gemlik? */
#define HERO_GOES_UNDER                                       \
    (HERO_HERE.state.current == HERO_STATE_FREEZE_IN_WATER || \
     (LEVEL == LEVEL_GEMLIK && HERO_HERE.state.current == HERO_STATE_DEADLY_GROUND_SINK))

/* Keeps the view on the hero free, in four steps:
   1. It turns the camera one degree past the mobys of a few big classes, and hides the others from the collision tests
      of this function (those that have a collision, and mostly not those with a linked record).
   2. The wall tests, which turn the camera or pull it in.
   3. When nothing is hit, or at once with let_out set, it lets the camera go back out.
   4. A crate between the hero and the camera breaks. When the hero stays out of sight for half a second, the whole
      camera system starts again. */
void follow_camera_avoid_mobies(int camera_address) {
    Camera *camera = (Camera *)camera_address;
    Vec4 point, to_moby, along_up, moby_dir, side;
    HitInfo crate_hit;
    FollowCameraState *state;
    FollowCameraOrbit *orbit;
    FollowCameraCollision *collision;
    s32 hit, hidden, as_giant;
    s32 i;
    Moby *moby;
    s32 count;
    s32 left;
    s32 oclass;
    s32 frames;
    f32 size;
    f32 angle;
    CameraFollow *view;
    f32 distance;
    Moby *restored;

    view = (CameraFollow *)camera_view;
    state = CURRENT_STATE(camera);
    orbit = &state->orbit;
    collision = &state->collision;
    hit = 0;
    hidden = 0;
    as_giant = 0;
    size = orbit->distance - collision->pull_in + 1.5f;
    if (LEVEL_FROM_BLOCK == LEVEL_QUARTU) {
        as_giant = HERO_HERE.vehicle_mode == HERO_AS_GIANT_CLANK;
    }
    /* The mobys around the middle between the orbit's centre and the eye (gCameraLvl.pos). */
    lerp_vector_f(&point, &state->target.origin, (u8 *)view - 80, 0.5f);
    count = coll_sphere_mobys_v(&point, COLL_NO_LEVEL, HERO_HERE.moby, 0, size * 0.5f);
    if (count > 0) {
        left = count;
        i = 0;
        do {
            moby = (Moby *)coll_sphere_moby_hits[i];
            if (moby->collision == 0 || (test_moby_linked_record_word8(moby) && !as_giant)) {
                goto next;
            }
            oclass = moby->oclass;
            if (oclass != MOBY_CLASS_RESORT_OWNER && oclass != MOBY_CLASS_VENDOR && oclass != MOBY_CLASS_SENTRYBOT &&
                oclass != UNKNOWN_CLASS_A && oclass != UNKNOWN_CLASS_B && oclass != MOBY_CLASS_ROBOT_QWARK &&
                oclass != MOBY_CLASS_SNAGGLEBEAST && oclass != MOBY_CLASS_QWARK_OLTANIS) {
                follow_cam_hidden_collision_mobies[hidden] = moby;
                hidden++;
                moby->collision = 0;
                goto next;
            }
            /* Within 25 degrees of the way to the camera, seen from the orbit's centre: turn away from it. */
            FastVecSub(&to_moby, &moby->pos, &state->target.origin);
            FastVecScale(&along_up, &view->up_target, FastVecDot(&view->up_target, &to_moby));
            FastVecSub(&moby_dir, &to_moby, &along_up);
            vec_scale_to_length(&moby_dir, &moby_dir, 1.0f);
            angle = FastVecDot(&moby_dir, &orbit->offset);
            angle = FastArcSin(angle / (orbit->distance - collision->pull_in));
            if (absolute_float(DEG(90) - angle) < DEG(25)) {
                FastVecCross(&side, &orbit->offset, &view->up_target);
                vec_scale_to_length(&side, &side, 1.0f);
                if (0.0f < FastVecDot(&side, &to_moby)) {
                    rotate_vector_around_axis(&orbit->offset, &orbit->offset, &view->up, -DEG(1));
                } else {
                    rotate_vector_around_axis(&orbit->offset, &orbit->offset, &view->up, DEG(1));
                }
            }
        next:
            i++;
        } while (--left != 0);
    }
    if (!HERO_GOES_UNDER) {
        hit = resolve_follow_camera_orbit_path_collisions(camera) != 0;
    }
    hit = ((s32 (*)(void *))return_follow_camera_no_collision)(camera) == 0 ? hit : 1;
    hit = resolve_follow_camera_endpoint_collisions(camera) == 0 ? hit : 1;
    distance = orbit->distance;
    if (distance - collision->pull_in < follow_cam_moby_min_distance) {
        collision->pull_in = distance - follow_cam_moby_min_distance;
        collision->pull_in_frames = scale_ticks(PULL_IN_TICKS);
    }
    /* Back out: always while let_out is set. Else only when nothing was hit, and it was on its way already or the stick
       is not pushed right or down. */
    if (collision->let_out != 0 ||
        (!hit && ((collision->pull_in_frames < scale_ticks(PULL_IN_TICKS) && collision->pull_in_frames > 0) ||
                  (PAD->analog[RIGHT_X] < 0.3f && PAD->analog[RIGHT_Y] < 0.3f)))) {
        if (FastDecTimer((u8 *)&collision->pull_in_frames)) {
            collision->let_out = 0;
        }
        /* Twice as fast. */
        if (collision->let_out != 0) {
            if (FastDecTimer((u8 *)&collision->pull_in_frames)) {
                collision->let_out = 0;
            }
        }
        angle = IntToFloat(collision->pull_in_frames);
        collision->pull_in =
            cosine_interpolate(0.0f, collision->pull_in, angle / IntToFloat(scale_ticks(PULL_IN_TICKS)));
    } else {
        frames = collision->pull_in_frames;
        if (scale_ticks(PULL_IN_TICKS) < frames) {
            FastDecTimer((u8 *)&collision->pull_in_frames);
        } else {
            collision->pull_in_frames = scale_ticks(PULL_IN_TICKS);
        }
    }
    vec_scale_to_length(&orbit->offset, &orbit->offset, orbit->distance - collision->pull_in);
    FastVecAdd(&to_moby, &orbit->offset, &state->target.origin); /* here the camera's place */
    if (!HERO_GOES_UNDER && coll_line(&state->target.origin, &to_moby, camera_collision_mask, (s32)HERO_HERE.moby, 0) &&
        !test_follow_camera_point_in_collision_volume((void *)&HIT_HERE.point)) {
        if (HIT_HERE.moby != 0 && is_crate_moby(HIT_HERE.moby)) {
            FastVecSub(&along_up, (u8 *)HIT_HERE.moby + 16, g_debug_camera); /* from the eye to Moby.pos */
            along_up.i[2] = 0;
            vec_scale_to_length(&along_up, &along_up, 1.0f);
            along_up.f[3] = HIT_PUSH_MARK;
            InitDirectionalHitQuery_v(&crate_hit, HERO_HERE.moby, HIT_STRONG, &along_up, 20.0f);
            crate_hit.kind = HIT_KIND_BLAST;
            crate_hit.strength = 3;
            crate_hit.source_class = HERO_HERE.moby->oclass;
            record_moby_hit(HIT_HERE.moby, &crate_hit);
        }
        collision->blocked_frames++;
        if (collision->blocked_frames >= scale_ticks(HIDDEN_TICKS)) {
            init_camera_system();
        }
    } else {
        collision->blocked_frames = 0;
    }
    if (hidden > 0) {
        Moby **next_hidden = follow_cam_hidden_collision_mobies;
        s32 k = hidden;
        do {
            restored = *next_hidden++;
            restored->collision = restored->pclass->collision;
        } while (--k != 0);
    }
}

/* A step of the follow camera that retail left empty.
   Adapted from Lombyte's project (GPL-3.0), FUN_L00_002e8378; the volatile buffer is what keeps the frame. */
void run_follow_camera_noop(int a) {
    char buf[80];
}
extern Camera *g_current_follow_cam_r3 __asm__("D_L00_00166F00");
/* Takes the follow camera away from volume camera id. Returns 1 if it had it, 0 if not, and -1 when the follow
   camera is not the current one.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/vendor/002df730.c, FUN_L00_002e8388.
   */
s32 clear_follow_camera_volume_if_current(s32 id) {
    Camera *camera = g_current_follow_cam_r3;
    if (camera->id != CAMERA_ID_BEHIND_HERO) {
        return -1;
    }
    if (CURRENT_STATE(camera)->control.volume == id) {
        CURRENT_STATE(camera)->control.volume = 0;
        return 1;
    }
    return 0;
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_002E9854);
extern u32 camera_descriptors MACRO_ADDR; /* gCameraDefs */
/* The priority of volume camera cam. */
#define VOLUME_PRIORITY(table, cam) (((CameraDef *)(table))[((Camera *)(cam))->def_index].info->priority)

/* Gives volume camera `volume` the follow camera. Returns 1 when it has it now: it was free, its own, or held by
   one with a lower priority. Returns 0 when refused, and -1 when the follow camera is not the current one. */
int try_select_follow_camera_volume(int volume) {
    Camera *camera = (Camera *)g_current_follow_cam;
    FollowCameraState *state;
    u8 old_priority;
    u8 new_priority;
    u32 table;
    if (camera->id != CAMERA_ID_BEHIND_HERO) {
        return -1;
    }
    state = CURRENT_STATE(camera);
    if (state->control.volume == 0) {
        state->control.volume = volume;
        return 1;
    }
    if (state->control.volume == volume) {
        return 1;
    }
    table = (u32)camera_descriptors;
    old_priority = VOLUME_PRIORITY(table, state->control.volume);
    new_priority = VOLUME_PRIORITY(table, volume);
    if (old_priority < new_priority) {
        state->control.volume = volume;
        return 1;
    }
    return 0;
}
/* Not functions: three more pieces of the one before them. */
INCLUDE_ASM("asm/overlays", func_L00_002E988C);
INCLUDE_ASM("asm/overlays", func_L00_002E98A8);
INCLUDE_ASM("asm/overlays", func_L00_002E98B8);

/* ---- What other code can ask of the follow camera ----

   Each of these is for one frame, and does nothing while another camera is the current one. follow_camera_approach
   uses the values and then sets the defaults again; only the stiffnesses stay. */

/* Asks for a distance from the orbit's centre, eased with the stiffness. With rest_too it is also the distance the
   camera comes back to after a pull-back (follow_camera_pull_back). */
void follow_camera_set_distance(float distance, float stiffness, int rest_too) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraOrbit *orbit = &CURRENT_STATE(camera)->orbit;
        orbit->distance_set = 1;
        orbit->distance_stiffness = stiffness;
        orbit->distance_goal = distance;
        if (rest_too != 0) {
            orbit->rest_distance = distance;
        }
    }
}
/* Sets how far the camera pulls back when the hero runs toward it. */
void follow_camera_set_pull_back_distance(float distance) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraState *state = CURRENT_STATE(camera);
        state->control.pull_back_goal = distance;
    }
}
/* Asks for a height of the orbit's centre above the hero, eased with the stiffness. */
void follow_camera_set_height(float height, float stiffness) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraOrbit *orbit = &CURRENT_STATE(camera)->orbit;
        orbit->height_set = 1;
        orbit->height_goal = height;
        orbit->height_stiffness = stiffness;
    }
}
extern char *follow_cam_defaults_ptr;

/* Asks for a height of the point looked at above the hero, eased with the stiffness; with add it is on top of the
   default.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/vendor/002df730.c, FUN_L00_002e84f0.
   */
void follow_camera_set_look_height(int add, float height, float stiffness) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraTarget *target = &CURRENT_STATE(camera)->target;
        target->look_height_set = 1;
        target->look_height_stiffness = stiffness;
        if (add) {
            target->look_height_goal = ((FollowCameraState *)follow_cam_defaults_ptr)->target.look_height + height;
        } else {
            target->look_height_goal = height;
        }
    }
}
/* Stores value 180 bytes into a record. By its name it is part of the function before it, where that is
   FollowCameraTarget.look_height_goal; nothing here calls it by name (assumed).
   From Lombyte's project (GPL-3.0), FUN_L00_002e8534 (PR #66), adapted to PAL. */
void cam_set_eye_offset_tail(void *unused, char *target, float value) {
    /* KEPT: swc1, jr, nop: probably a volatile field of a record not known yet. */
    *(volatile float *)(target + 180) = value;
}
/* Sets the pitch that the view goes to while the player does not touch the stick. */
void follow_camera_set_auto_pitch(float pitch) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraState *state = CURRENT_STATE(camera);
        state->turn.auto_pitch = pitch;
    }
}
/* With 0 the camera does not trail behind the hero (follow_camera_auto_turn): it keeps its direction. */
void follow_camera_set_keep_orbit(int on) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraState *state = CURRENT_STATE(camera);
        state->keep_orbit = on;
    }
}
/* Sets the spring that follows the hero sideways: 0 leaves a value as it is. */
void follow_camera_set_lateral_spring(float stiffness, float damping) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraTarget *target = &CURRENT_STATE(camera)->target;
        if (stiffness != 0.0f)
            target->side_stiffness = stiffness;
        if (damping != 0.0f)
            target->side_damping = damping;
    }
}
/* Keeps the camera from pulling back when the hero runs toward it. */
void follow_camera_no_pull_back(void) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        CURRENT_STATE(camera)->control.no_pull_back = 1;
    }
}
/* Lets the point looked at slide from the target to the eased one, which lags behind the hero
   (FollowCameraTarget.sliding). */
void follow_camera_start_slide(void) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        CURRENT_STATE(camera)->target.sliding = 1;
    }
}
/* Takes the camera away from the stick. */
void follow_camera_lock_stick(void) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraTurn *turn = &CURRENT_STATE(camera)->turn;
        turn->flags |= FOLLOW_CAMERA_LOCK_YAW | FOLLOW_CAMERA_LOCK_PITCH;
    }
}

/* Turns the camera until it looks along the direction, as if the player used the stick: at full speed when 90 degrees
   or more are left, and slower near the end. Returns the angle left. It does nothing when that is more than the limit,
   unless the limit is 0. */
float update_follow_camera_angle_blend_from_direction(char *camera, float *direction, float limit) {
    float along_up[4];
    float want[4];
    float have[4];
    float side[4];
    char *view = camera_view;
    char *up = view + 32; /* CameraFollow.up */
    FollowCameraState *state = CURRENT_STATE((Camera *)camera);
    FollowCameraTurn *turn = &state->turn;
    FollowCameraOrbit *orbit = &state->orbit;
    float dot;
    float length;
    float angle;
    float sign;
    float left = 0.0f;
    float no_limit;
    float speed;

    FastVecScale(along_up, up, FastVecDot(direction, up));
    FastVecSub(want, direction, along_up);
    FastVecScale(along_up, up, FastVecDot(&orbit->offset, up));
    FastVecSub(have, &orbit->offset.f[0], along_up);
    dot = FastVecDot(want, have);
    length = FastVecLength(want);
    if (length == left) {
        return left;
    }
    no_limit = 0.0f;
    length = length * FastVecLength(have);
    if (length == left) {
        return left;
    }
    angle = DEG(90) - FastArcSin(dot / length);
    sign = -1.0f;
    FastVecCross(side, want, up);
    if (FastVecDot(side, have) >= 0.0f) {
        sign = 1.0f;
    }
    left = FastSubRots(DEG(180), angle); /* the camera looks against the offset */
    if (limit != no_limit && limit < absolute_float(left)) {
        return left;
    }
    speed = left / DEG(90);
    if (speed > 1.0f) {
        speed = 1.0f;
    }
    turn->auto_yaw = cubic_hermite_scalar(-1.0f, 0.0f, 1.0f, 0.0f, speed) * sign;
    return left;
}
extern float update_follow_camera_angle_blend_from_direction(char *, float *, float);

/* Asks the camera to look along a direction, with a speed in radians a frame and a limit of the angle (0 for none). */
void set_follow_camera_angle_blend_from_direction(void *direction, float speed, float limit) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        if (speed != 0.0f) {
            CURRENT_STATE(camera)->turn.yaw_speed = speed;
            update_follow_camera_angle_blend_from_direction(camera, direction, limit);
        }
    }
}

/* As set_follow_camera_angle_blend_from_direction, to look toward a point. */
void set_follow_camera_angle_blend_from_position(int point, float speed, float limit) {
    Camera *camera = g_current_follow_cam;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        CURRENT_STATE(camera)->turn.yaw_speed = speed;
        update_follow_camera_angle_blend_from_position(camera, point, limit);
    }
}

/* ---- The view of one frame ---- */

extern s32 g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern float g_controller_state_analog_r[] __asm__("D_0013CB40");
extern int opt_cam_invert MACRO_ADDR; /* the options for the two directions of the stick */
extern int aim_is_inverted MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern f32 follow_camera_yaw_speed_gp SDATA(follow_camera_yaw_speed);
extern MoveUsage usage_stats_r[] __asm__("D_00141948");

/* The view's pitch at full stick, up or down. */
#define FULL_PITCH DEG(40)
/* USAGE_TURN_CAMERA counts so many times that the stick was held for TURN_USE_TICKS. */
#define TURN_USES 3
#define TURN_USE_TICKS 60
#define USE_TIME (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT) /* MoveUsage.last_time, in 10 seconds */

void func_L00_002E9E60_r(char *camera, float *yaw, float *pitch) __asm__("func_L00_002E9E60");

/* Reads the stick into yaw and pitch, -1 to 1. While it is at rest, what the scripts asked for counts. It also counts,
   up to three times, that the player turned the camera for a second, for the help messages.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/002e89b0.c, FUN_L00_002e89b0. */
void func_L00_002E9E60_r(char *camera, float *yaw, float *pitch) {
    FollowCameraTurn *turn = &CURRENT_STATE((Camera *)camera)->turn;
    MoveUsage *usage;

    if (turn->flags & FOLLOW_CAMERA_LOCK_YAW) {
        *yaw = 0.0f;
    } else {
        *yaw = g_controller_state_analog_r[0];
        if (opt_cam_invert == 0) {
            *yaw = -*yaw;
        }
    }
    if (*yaw == 0.0f) {
        follow_cam_manual_turn_frames = 0;
        follow_cam_manual_turn_counted = 0;
        if (turn->auto_yaw != 0.0f) {
            *yaw = turn->auto_yaw;
        }
    } else {
        turn->yaw_speed = follow_camera_yaw_speed_gp;
        usage = usage_stats_r;
        if (usage[USAGE_TURN_CAMERA].count < TURN_USES) {
            follow_cam_manual_turn_frames++;
            if (follow_cam_manual_turn_counted == 0 && scale_ticks(TURN_USE_TICKS) < follow_cam_manual_turn_frames) {
                /* KEPT: COUNT_USE written out; the flag is set between its second and third step. */
                if (usage[USAGE_TURN_CAMERA].count <= 65534) {
                    usage[USAGE_TURN_CAMERA].count++;
                }
                if (USE_TIME > usage[USAGE_TURN_CAMERA].last_time) {
                    usage[USAGE_TURN_CAMERA].last_time = USE_TIME;
                }
                follow_cam_manual_turn_counted = 1;
                usage[USAGE_TURN_CAMERA].level_mask =
                    usage[USAGE_TURN_CAMERA].level_mask | (1 << g_current_level_index_r) | USAGE_ANYWHERE;
            }
        }
    }
    if (turn->flags & FOLLOW_CAMERA_LOCK_PITCH) {
        *pitch = 0.0f;
        *pitch = turn->auto_pitch / FULL_PITCH;
    } else {
        float stick = g_controller_state_analog_r[1];
        *pitch = -stick;
        if (aim_is_inverted == 0) {
            *pitch = stick;
        }
        if (*pitch == 0.0f) {
            *pitch = turn->auto_pitch / FULL_PITCH;
        }
    }
}

extern float follow_cam_turn_stiffness SDATA(follow_cam_turn_stiffness);
extern float follow_cam_turn_damping SDATA(follow_cam_turn_damping);
extern float follow_camera_pitch_input_return_step_limit SDATA(follow_camera_pitch_input_return_step_limit);
extern float follow_camera_pitch_input_tracking_step_limit SDATA(follow_camera_pitch_input_tracking_step_limit);
extern float follow_camera_pitch_angle_step_limit SDATA(follow_camera_pitch_angle_step_limit);

#define PITCH_DEAD_ZONE 0.3f
#define PITCH_SCALE 1.4285715f /* 1 / 0.7: the rest of the way goes to 1 again */

/* Turns the orbit by the stick. Yaw is a speed. Pitch is a place: full stick is 40 degrees above or below the target,
   and the view goes back to level when the stick does. It goes there with a spring that has a speed limit, faster when
   the player pushes than when they let go; and then the orbit follows by at most a fixed step a frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e8bb8. */
void follow_camera_turn_and_pitch(int camera_address, float yaw, float pitch) {
    Camera *camera = (Camera *)camera_address;
    FollowCameraState *state = CURRENT_STATE(camera);
    FollowCameraOrbit *orbit = &state->orbit;
    FollowCameraTurn *turn = &state->turn;
    CameraFollow *view = (CameraFollow *)camera_view;
    float axis[4];
    float zero, max_speed, length, size, goal;
    char *up;

    state->turn.yaw = Cam_InterpValues_v(&state->turn.yaw_vel, state->turn.yaw, yaw, follow_cam_turn_stiffness,
                                         follow_cam_turn_damping, 0.0f);
    orbit->yaw_step = turn->yaw_speed * state->turn.yaw;
    if (pitch < -PITCH_DEAD_ZONE) {
        pitch = (pitch + PITCH_DEAD_ZONE) * PITCH_SCALE;
    } else if (PITCH_DEAD_ZONE < pitch) {
        pitch = (pitch - PITCH_DEAD_ZONE) * PITCH_SCALE;
    } else {
        pitch = 0.0f;
    }
    zero = 0.0f;
    if (pitch == zero) {
        max_speed = follow_camera_pitch_input_return_step_limit;
    } else if (!(absolute_float(pitch) < absolute_float(turn->pitch))) {
        max_speed = follow_camera_pitch_input_tracking_step_limit;
    } else if (zero < pitch && zero < turn->pitch) {
        max_speed = follow_camera_pitch_input_return_step_limit;
    } else if (pitch < zero && turn->pitch < zero) {
        max_speed = follow_camera_pitch_input_return_step_limit;
    } else {
        max_speed = follow_camera_pitch_input_tracking_step_limit;
    }
    turn->pitch = Cam_InterpValues_v(&turn->pitch_vel, turn->pitch, pitch, follow_cam_turn_stiffness,
                                     follow_cam_turn_damping, max_speed);
    goal = turn->pitch * FULL_PITCH;
    if (yaw == 0.0f) {
        rotate_vector_around_axis(orbit->offset.f, orbit->offset.f, &view->up, turn->carry_yaw);
        up = (char *)&view->up;
    } else {
        up = (char *)&view->up;
        rotate_vector_around_axis(orbit->offset.f, orbit->offset.f, up, orbit->yaw_step);
    }
    pitch = FastVecDot(orbit->offset.f, up);
    length = FastVecLength(orbit->offset.f);
    FastVecCross(axis, up, orbit->offset.f);
    vec_scale_to_length(axis, axis, 1.0f);
    pitch = fast_atan2(length, pitch); /* from here the pitch of the offset */
    size = absolute_float(pitch);
    if (size < absolute_float(goal) && max_speed == follow_camera_pitch_input_return_step_limit) {
        turn->pitch = pitch / FULL_PITCH;
    }
    if (pitch < goal) {
        if (goal < FastAddRots(pitch, follow_camera_pitch_angle_step_limit)) {
            orbit->pitch_step = FastSubRots(goal, pitch);
        } else {
            orbit->pitch_step = follow_camera_pitch_angle_step_limit;
        }
    } else if (goal < pitch) {
        if (CURRENT_STATE(camera)->collision.surface < 0) {
            CLEAR_BITS(orbit->pitch_step);
        } else {
            if (FastAddRots(pitch, -follow_camera_pitch_angle_step_limit) < goal) {
                orbit->pitch_step = FastSubRots(goal, pitch);
            } else {
                orbit->pitch_step = -follow_camera_pitch_angle_step_limit;
            }
        }
    } else {
        CLEAR_BITS(orbit->pitch_step);
    }
    if (goal < 0.0f) {
        CURRENT_STATE(camera)->view.pitch_down = 1;
    }
    rotate_vector_around_axis(orbit->offset.f, orbit->offset.f, axis, orbit->pitch_step);
}
extern void lerp_vector_v(float, void *, void *, void *) __asm__("func_001F9C08");

/* Lets the hero's movement turn the camera: the offset goes part of the way to where the camera was in the last frame,
   so it trails behind the hero. Its length stays between the orbit's distance and that distance less pull_in. */
void follow_camera_auto_turn(int camera) {
    FollowCameraState *state = CURRENT_STATE((Camera *)camera);
    FollowCameraCollision *collision = &state->collision;
    FollowCameraOrbit *orbit = &state->orbit;
    if (state->keep_orbit > 0) {
        float old_offset[4];
        float length;
        float distance;
        FastVecSub(old_offset, &state->eye.f[0], &state->target.origin.f[0]);
        lerp_vector_v(follow_cam_turn_blend_weight, &orbit->offset, &orbit->offset, old_offset);
        length = FastVecLength(&orbit->offset);
        distance = orbit->distance;
        if (distance < length) {
            length = distance;
            vec_scale_to_length(&orbit->offset, &orbit->offset, length);
            collision->pull_in = orbit->distance - length;
        } else {
            float shortest = distance - collision->pull_in;
            if (length < shortest) {
                length = shortest;
                vec_scale_to_length(&orbit->offset, &orbit->offset, length);
            }
            collision->pull_in = orbit->distance - length;
        }
    }
}
extern char hero_globals_base[] NOT_SDA;
extern char camera_view_up_axis[] NOT_SDA; /* CameraFollow.up */

#define VIEW_STIFFNESS 0.004f
#define MAX_VIEW_PITCH DEG(70)

/* Turns the camera to the point looked at, with springs on both heights so that a script's change of them does not make
   the view jump. Looking up from below, it turns the view down by up to 15 degrees. In a fatal fall it just looks after
   the hero. While view.blend_frames runs it blends from the direction kept in type_data. */
void follow_camera_build_view(int camera_address) {
    Camera *camera = (u8 *)camera_address;
    FollowCameraTarget *target;
    FollowCameraState *state, *state2;
    FollowCameraView *view;
    FollowCameraOrbit *orbit;
    u8 *up_target, *follow, *right, *up_row, *vector, *up;
    float distance, look_height, along, frames, blend;
    float dot, length, pitch, drop, tilt, steep, new_tilt;
    float part[4], look_flat[4], pos_flat[4], ahead[4], look_from[4];

    follow = camera_view;
    state = CURRENT_STATE(camera);
    target = &state->target;
    view = &state->view;
    if (target->mode == FOLLOW_CAMERA_FATAL_FALL) {
        FastVecSub((float *)camera, (float *)hero_pos, &camera->pos.x);
        right = (u8 *)&camera->basis[1];
        vec_scale_to_length(camera, camera, 1.0f);
        up_row = (u8 *)&camera->basis[2];
        FastDecTimer(&view->blend_frames);
        up = camera_view_up_axis;
    } else {
        /* The level direction to the point looked at. */
        up = camera_view_up_axis;
        up_target = follow + 32;
        dot = FastVecDot(&state->target.look, up_target);
        FastVecScale(part, up_target, dot);
        FastVecSub(look_flat, &state->target.look.f[0], part);
        state2 = CURRENT_STATE(camera);
        orbit = &state2->orbit;
        dot = FastVecDot(&camera->pos, up_target);
        FastVecScale(part, up_target, dot);
        FastVecSub(pos_flat, &camera->pos.x, part);
        FastVecSub(ahead, look_flat, pos_flat);
        distance = FastVecLength(ahead);
        if (0.05f <= distance) {
            FastVecScale(camera, ahead, 1.0f / distance);
        }
        vector = (u8 *)&camera->basis[1];
        FastVecCross(vector, camera, up);
        vec_scale_to_length(vector, vector, 1.0f);
        right = vector;
        view->height =
            Cam_InterpValues_v(&state->view.height_vel, view->height, orbit->height, VIEW_STIFFNESS, 0.2f, 0.0f);
        up_row = (u8 *)&camera->basis[2];
        look_height = Cam_InterpValues_v(&state->view.look_height_vel, view->look_height, target->look_height,
                                         VIEW_STIFFNESS, 0.2f, 0.0f);
        /* look_from: the point looked at, from the eased offset and the eased heights. */
        drop = view->height - look_height;
        view->look_height = look_height;
        FastVecScale(part, up, -FastVecDot(&state2->orbit.eased_offset, up));
        FastVecSub(part, part, ahead);
        vector = (u8 *)look_from;
        FastVecSub((float *)vector, &camera->pos.x, part);
        FastVecScale(part, up, -drop);
        FastVecSub((float *)vector, (float *)vector, part);
        FastVecSub(ahead, (float *)vector, &camera->pos.x);
        length = FastVecLength(ahead);
        if (length != 0.0f) {
            pitch = DEG(90) - FastArcSin(FastVecDot(camera, ahead) / length);
            FastVecCross(up_row, right, camera);
            if (FastVecDot(up_row, ahead) < 0.0f) {
                pitch = -pitch;
            }
            /* From below the orbit's centre the view is turned down a little, the most half way down to full pitch. */
            along = FastVecDot(&orbit->offset, up);
            steep = fast_atan2(FastVecLength(&orbit->offset), along) / FULL_PITCH;
            tilt = 0.0f;
            if (steep < -0.1f) {
                steep = -steep;
                if (0.5f < steep) {
                    steep = 1.0f - steep;
                }
                steep = steep + steep;
                tilt = steep * DEG(15) + tilt;
            }
            new_tilt = camera_smooth_angle(&view->tilt_vel, view->tilt, tilt, 0.005f, 0.2f, 0.0f);
            view->tilt = new_tilt;
            pitch = FastSubRots(pitch, new_tilt);
            if (MAX_VIEW_PITCH < pitch) {
                pitch = MAX_VIEW_PITCH;
            } else if (pitch < -MAX_VIEW_PITCH) {
                pitch = -MAX_VIEW_PITCH;
            }
            rotate_vector_around_axis(camera, camera, right, pitch);
            vec_scale_to_length(camera, camera, 1.0f);
        }
    }
    if (view->blend_frames != 0) {
        FastDecTimer(&view->blend_frames);
        frames = IntToFloat(view->blend_frames);
        blend = frames / IntToFloat(scale_ticks(follow_cam_view_blend_time));
        lerp_vector_v(blend, camera, camera, camera->type_data);
        vec_scale_to_length(camera, camera, 1.0f);
    }
    FastVecCross(right, camera, up);
    vec_scale_to_length(right, right, 1.0f);
    FastVecCross(up_row, right, camera);
}

extern void follow_camera_set_distance(float, float, int);
extern float orbit_distance_default_stiffness_gp SDATA(orbit_distance_default_stiffness_gp);
extern float orbit_distance_default_damping_gp SDATA(orbit_distance_default_damping_gp);
extern float orbit_distance_pull_back_stiffness_gp SDATA(orbit_distance_pull_back_stiffness_gp);
extern float orbit_distance_pull_back_damping_gp SDATA(orbit_distance_pull_back_damping_gp);
#define PULL_BACK_TICKS 120 /* only as a flag: nothing counts it down */
#define TOWARD_CAMERA (-0.3f) /* cosine of the angle between the hero's way and the view */
#define FULL_SPEED_SCALE 14.2857f /* the hero's step across up that gives the whole pull-back: 0.07 */

/* Pulls the camera back while the hero runs toward it, so that the player sees what is ahead. The faster the hero, the
   further; it stays there while the hero stops but still faces the camera. The two outputs are the spring for the
   distance. */
void follow_camera_pull_back(char *camera_object, float *stiffness, float *damping) {
    CameraFollow *view = (CameraFollow *)camera_view;
    FollowCameraState *camera_state = CURRENT_STATE((Camera *)camera_object);
    FollowCameraControl *control = &camera_state->control;
    FollowCameraOrbit *orbit = &camera_state->orbit;
    float speed;
    float pull_back_target;
    float reference_distance;
    float current_distance;
    float interpolated_pull_back_value;

    if (control->no_pull_back == 0 &&
        ((control->pull_back_frames != 0 && view->side_dist == 0.0f &&
          FastVecDot(&(*(struct Moby **)g_hero_moby)->rot_row0, camera_object) <= TOWARD_CAMERA) ||
         (absolute_float(view->side_dist) > 0.0001f &&
          FastVecDot(&view->hero_delta_side, camera_object) <= TOWARD_CAMERA))) {
        control->pull_back_frames = scale_ticks(PULL_BACK_TICKS);
        speed = view->side_dist * FULL_SPEED_SCALE;
        if (speed > 1.0f)
            speed = 1.0f;
        pull_back_target = (hero_vehicle_mode == HERO_AS_CLANK) ? 4.0f : control->pull_back_goal;
        reference_distance = orbit->rest_distance;
        current_distance = control->pull_back;
        interpolated_pull_back_value = reference_distance + (pull_back_target - reference_distance) * speed;
        if (current_distance < interpolated_pull_back_value)
            control->pull_back = interpolated_pull_back_value;
        follow_camera_set_distance(control->pull_back, 0.003f, 0);
        *stiffness = orbit_distance_default_stiffness_gp +
                     (orbit_distance_pull_back_stiffness_gp - orbit_distance_default_stiffness_gp) * speed;
        *damping = orbit_distance_default_damping_gp +
                   (orbit_distance_pull_back_damping_gp - orbit_distance_default_damping_gp) * speed;
    } else {
        if (control->pull_back_frames != 0) {
            control->pull_back_frames = 0;
            control->pull_back = orbit->rest_distance;
        }
        *stiffness = orbit_distance_default_stiffness_gp;
        *damping = orbit_distance_default_damping_gp;
    }
}
extern float orbit_pitch_spring_stiffness_gp SDATA(orbit_pitch_spring_stiffness_gp);
extern float orbit_pitch_spring_damping_gp SDATA(orbit_pitch_spring_damping_gp);
extern float orbit_yaw_spring_stiffness_gp SDATA(orbit_yaw_spring_stiffness_gp);
extern float orbit_yaw_spring_damping_gp SDATA(orbit_yaw_spring_damping_gp);
extern void follow_camera_pull_back(char *, float *, float *);

#define MIN_ANGLE_TO_UP DEG(15)

/* Places the camera: eases the offset's pitch, yaw and length, each on its own spring, and adds it to the orbit's
   centre. */
void follow_camera_orbit(int camera_address) {
    Camera *camera = (char *)camera_address;
    FollowCameraState *state = CURRENT_STATE(camera);
    float goal_up[4];
    float goal_side[4];
    float now_up[4];
    float now_side[4];
    float axis[4];
    float turned[4];
    float rise[4];
    float center[4];
    float down_axis[4];
    float spring[4]; /* stiffness and damping */
    float x, length, dot, goal_height, goal_pitch, height, angle, pitch_step, sign, eased_length;
    char *view = camera_view;
    char *up = view + 32; /* CameraFollow.up */
    char *view2;
    char *up_target;
    FollowCameraOrbit *orbit = &state->orbit;
    Vec4 *eased = &state->orbit.eased_offset;
    FollowCameraCollision *collision = &state->collision;
    FastVecAdd(&state->eye, &state->target.origin, &orbit->offset);
    x = orbit->distance;
    x -= collision->pull_in;
    length = FastVecLength(eased);
    follow_camera_pull_back(camera, &spring[0], &spring[1]);
    length = Cam_InterpValues_v(&state->orbit.dist_vel, length, x, spring[0], spring[1], 0.0f);
    goal_height = FastVecDot(&orbit->offset, up);
    goal_pitch = FastArcSin(goal_height / x);
    height = FastVecDot(eased, up);
    angle = FastArcSin(height / length);
    pitch_step = camera_smooth_angle(&state->orbit.pitch_vel, angle, goal_pitch, orbit_pitch_spring_stiffness_gp,
                                     orbit_pitch_spring_damping_gp, 0.0f);
    FastVecScale(goal_up, up, goal_height);
    FastVecSub(goal_side, (char *)&orbit->offset, goal_up);
    FastVecScale(now_up, up, height);
    FastVecSub(now_side, eased, now_up);
    dot = FastVecDot(goal_side, now_side);
    x = FastVecLength(goal_side);
    x = x * FastVecLength(now_side);
    angle = DEG(90) - FastArcSin(dot / x);
    x = camera_smooth_angle(&state->orbit.yaw_vel, 0.0f, angle, orbit_yaw_spring_stiffness_gp,
                            orbit_yaw_spring_damping_gp, 0.0f);
    FastVecCross(axis, now_side, up);
    sign = (FastVecDot(axis, goal_side) >= 0.0f) ? 1.0f : -1.0f;
    view2 = camera_view;
    up_target = view2 + 48; /* CameraFollow.up_target */
    rotate_vector_around_axis(turned, now_side, up, x * sign);
    FastVecCross(axis, up, turned);
    rotate_vector_around_axis(turned, turned, axis, pitch_step);
    vec_scale_to_length(eased, turned, length);
    FastVecScale(rise, up, orbit->height);
    FastVecAdd(center, rise, &state->target.eased);
    /* The camera may not come closer than 15 degrees to straight above the centre. */
    dot = FastVecDot(eased, up_target);
    eased_length = FastVecLength(eased);
    if (eased_length != 0.0f) {
        x = DEG(90) - FastArcSin(dot / eased_length);
        if (absolute_float(x) < MIN_ANGLE_TO_UP) {
            FastVecCross(down_axis, eased, up_target);
            rotate_vector_around_axis(eased, eased, down_axis, FastSubRots(MIN_ANGLE_TO_UP, absolute_float(x)));
            orbit->dist_vel = 0.0f;
            orbit->yaw_vel = 0.0f;
            orbit->pitch_vel = 0.0f;
        }
    }
    FastVecAdd(&camera->pos, center, &orbit->eased_offset);
}
extern void Profile_Mark_v(void *, float) __asm__("func_001E9768");
extern char *camera_collision_grid MACRO_ADDR;

/* Visits every sphere among the camera volumes, in all cells of the grid. What it calls for them is empty, so this is
   left over debug code (assumed). */
void visit_camera_sphere_volumes(int unused) {
    int row, column, i;
    for (row = 0; row < CAMERA_GRID_SIZE; row++) {
        for (column = 0; column < CAMERA_GRID_SIZE; column++) {
            int index = row * CAMERA_GRID_SIZE + column;
            char *grid = camera_collision_grid;
            char *cell = *(char **)(index * 4 + grid); /* an offset from the grid, 0 for an empty cell */
            if (cell == 0)
                continue;
            cell += (int)grid;
            for (i = 0; i < ((CameraVolumeCell *)cell)->count; i++) {
                CameraVolume *volume = (CameraVolume *)(cell + 16 + i * 48);
                if (volume->shape == CAMERA_VOLUME_SPHERE) {
                    char *sphere = (char *)level_spheres + (volume->number << 7);
                    Profile_Mark_v(sphere + 48, FastVecLength(sphere));
                }
            }
        }
    }
}
extern void visit_camera_sphere_volumes(int);
extern void follow_camera_auto_turn(int);

extern void follow_camera_turn_and_pitch(int, float, float);
extern void follow_camera_avoid_mobies(int);
extern void follow_camera_orbit(int);
extern void run_follow_camera_noop(int);
extern void follow_camera_build_view(int);

/* The second half of a frame of the follow camera; the first (follow_camera_springs) worked out what it looks at and
   what it orbits. The offset trails behind, turns with the stick and avoids walls; then the camera goes to its place
   and turns to the hero. */
void update_follow_camera_pose(int camera) {
    float stick[2];
    visit_camera_sphere_volumes(camera);
    follow_camera_auto_turn(camera);
    follow_camera_read_stick(camera, &stick[0], &stick[1]);
    follow_camera_turn_and_pitch(camera, stick[0], stick[1]);
    follow_camera_avoid_mobies(camera);
    follow_camera_orbit(camera);
    run_follow_camera_noop(camera);
    follow_camera_build_view(camera);
}
