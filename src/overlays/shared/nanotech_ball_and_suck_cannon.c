/* The Suck Cannon (class SUCKCANNON): how it takes mobys in, stores and fires them, and its beam. And mobys that lie
   next to it in the code: the nanotech balls, the rings of the Morph-o-Ray, the red orbs, the orb of the vendor, the
   glow of a blast and the Hydrodisplacer.

   Every class that the cannon can take has six hooks (SuckHooks) and a SuckRecord in its pvars. The cannon calls the
   hooks; most of them only pass on to the functions here (process_moby_suck_cannon_suction, store_moby_in_suck_cannon,
   launch_suck_cannon_projectile, cancel_suck_cannon_suction), and the update of the class calls CarriedMobyUpdate as
   long as the cannon has the moby. docs/game/weapons.md tells the whole of it. Starts at 0x002D9438.

   In this file, in order:
     Rings of the Morph-o-Ray: morphoray_target_effect_update
     Nanotech balls: is_nanotech_ball_in_crate
     Suck Cannon: what it takes in: hero_cannot_use_suck_cannon
     Suck Cannon: the weapon: suckcannon_update
     Suck Cannon: the mobys that it has: get_moby_suck_cannon_record
     Suck Cannon: its beam: suck_beam_draw_mesh
     Red orbs, the planes of the menu and the orb of the vendor: draw_red_orbs
     The glow of a blast: spawn_blast_glow
     Hydrodisplacer: hydrodisplacer_update */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/particle_data.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/moby_ground_collision.h"
#include "data/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/draw_lists.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "game/ui/hud.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/follow_camera.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"
#include "overlays/shared/collision_queries.h"
#include "game/ui/vendor.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "enums/hero_anim.h"
#include "enums/item_id.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/frame_counts.h"
#include "pvars/nanotech_ball.h"
#include "pvars/suck_cannon.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "structs/cuboid.h"
#include "structs/flash_light.h"
#include "structs/hit_message.h"
#include "structs/knockback.h"
#include "structs/particle.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "structs/hit_response.h"
#include "structs/burst_colors.h"
#include "structs/suction_spark.h"
#include "game/system/stub.h"
#include "enums/ground_type.h"
#include "enums/game_mode.h"

extern Hero g_hero NOT_SDA;
extern char hero_pos[]; /* g_hero.motion.pos */
extern char hero_basis[]; /* g_hero.basis */
extern CameraSystem gCameraLvl;
extern char level_camera_pos[] NOT_SDA; /* the place of the camera */
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern s32 gameplay_event_frame_count MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern CollisionHit coll_hit_result;
extern float level_coll_hit_point_z; /* coll_hit_result.point */
extern int *coll_sphere_moby_hits[];
extern char voice_pool[];
extern MoveUsage item_usage[];
extern u8 gold_weapon_purchased[];
extern PadState g_controller_state;
extern Moby *updated_mobys MACRO_ADDR; /* all mobys that get an update */

extern int truncate_float_to_s32(float);
extern unsigned char hero_gadget_switch_lock[]; /* g_hero.items[0].switch_lock */

/* Moby.anim_flags: the animation came to its end */
#define ANIM_ENDED(moby) ((moby)->anim_flags & 2)
#define HIT_MOBY ((Moby *)coll_hit_result.moby)
#define CHEAT_INVINCIBLE (gCheats[CHEAT_HEALTH_INVINCIBLE] != 0)

/* ---- Rings of the Morph-o-Ray ---- */

/* A ring of light that flies through the beam of the Morph-o-Ray. */
typedef struct MorphorayRingVars {
    Moby *morphoray; /* 0x00 */
    f32 distance; /* 0x04 from its start */
    s32 timer; /* 0x08 */
    f32 scale; /* 0x0C */
} MorphorayRingVars;
extern float morphoray_range MACRO_ADDR;

/* A frame of a ring in the beam of the Morph-o-Ray: it flies to the end of the beam in half a second, gets bigger, and
   is gone a tenth behind it, or when the Morph-o-Ray is gone.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002d7f88.c, FUN_L00_002d7f88. */
void morphoray_target_effect_update(Moby *m) {
    MorphorayRingVars *vars = (MorphorayRingVars *)m->pvars;
    Moby *morphoray;
    void *start;
    f32 scale;
    vars->distance += (morphoray_range + morphoray_range) * g_frame_time;
    if (fast_dec_timer(&vars->timer) != 0 || morphoray_range * 1.1f <= vars->distance)
        goto end;
    morphoray = vars->morphoray;
    if (morphoray == 0 || morphoray->oclass != MOBY_CLASS_MORPHORAY_185 || morphoray->state == MOBY_FREE ||
        morphoray->state == MOBY_DELETED) {
    end:
        DeleteMoby(m);
        return;
    }
    start = morphoray->pvars; /* MorphorayVars.start */
    clear_vector(&m->pos);
    m->pos.y = -vars->distance;
    transform_vector_by_basis(&m->pos, &m->pos, &vars->morphoray->rot_row0);
    FastVecAdd(&m->pos, &m->pos, start);
    qcopy(&m->rot, &vars->morphoray->rot);
    if (vars->distance > morphoray_range) {
        m->alpha = truncate_float_to_s32((1.0f - (vars->distance - morphoray_range) * 10.0f) * 127.0f);
    }
    scale = vars->scale;
    m->scale = scale * 0.1f + scale * vars->distance / morphoray_range;
}

/* ---- Nanotech balls ---- */

/* Is this nanotech ball still in its crate? */
int is_nanotech_ball_in_crate(Moby *m) {
    return m->state == NANOTECH_IN_CRATE;
}

/* Makes a nanotech ball in a crate. 0 when the crate is not there (any more). */
Moby *create_linked_nanotech_ball(Moby *crate) {
    Moby *m;
    if (*(s8 *)&crate->state < 0)
        return 0;
    m = (Moby *)CreateMoby(MOBY_CLASS_NANOTECH_BALL);
    if (m != 0) {
        NanotechVars *vars = (NanotechVars *)m->pvars;
        m->update_dist = 64;
        m->state = NANOTECH_STARTS;
        vars->crate = crate;
        m->collision = 0;
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        qcopy(&m->pos, &crate->pos);
    }
    return m;
}

/* A nanotech ball falls until it is on the ground, at most 0.3 metres a frame. Moby.command is 1 while it falls. On a
   crate, or another moby whose class is from 500 to 540, it goes to the middle of it; on any other moby it stays where
   it is and moves along with it. */
void let_nanotech_ball_fall(Moby *m) {
    NanotechVars *vars = (NanotechVars *)m->pvars;
    Vec4A from;
    Vec4A to;
    int hit = 0;
    float ground;
    float z;
    qcopy(&from, &m->pos.x);
    /* The ground, from half a metre above the ball to one below it. */
    from.z = from.z + 0.5f;
    qcopy(&to, &from);
    to.z = to.z - 1.5f;
    if (coll_line(&from, &to, COLL_NO_SHAPES, m, 0)) {
        hit = 1;
        ground = level_coll_hit_point_z;
    } else {
        ground = to.z;
    }
    if (hit) {
        if (HIT_MOBY != 0) {
            if (is_crate_moby((void *)HIT_MOBY)) {
                m->pos.x = vars->center.x = HIT_MOBY->pos.x;
                m->pos.y = vars->center.y = HIT_MOBY->pos.y;
                vars->center.z = (m->pos.z = coll_hit_result.point.f[2]) + 0.5f;
            } else if (vars->on_moby != 0) {
                m->pos.x = vars->center.x = HIT_MOBY->pos.x + vars->stand_offset[0];
                m->pos.y = vars->center.y = HIT_MOBY->pos.y + vars->stand_offset[1];
                vars->center.z = (m->pos.z = HIT_MOBY->pos.z + vars->stand_offset[2]) + 0.5f;
            } else {
                vars->on_moby = 1;
                vars->stand_offset[0] = m->pos.x - HIT_MOBY->pos.x;
                vars->stand_offset[1] = m->pos.y - HIT_MOBY->pos.y;
                vars->stand_offset[2] = m->pos.z - HIT_MOBY->pos.z;
            }
        }
    }
    z = m->pos.z;
    /* On the ground, or still in the air: 9.8 a second faster every second. */
    if (z <= ground) {
        m->command = 0;
        if (vars->on_moby != 0) {
            vars->stand_offset[2] = vars->stand_offset[2] + (ground - z);
        }
        m->pos.z = ground;
        *(int *)&vars->fall_speed = 0;
    } else {
        float speed;
        float step;
        m->command = 1;
        m->pos.z = z - vars->fall_speed;
        speed = vars->fall_speed + g_frame_time_sq * 9.8f;
        vars->fall_speed = speed;
        step = !(0.3f < speed) ? speed : 0.3f;
        vars->fall_speed = step;
        if (vars->on_moby != 0) {
            vars->stand_offset[2] = vars->stand_offset[2] - step;
        }
    }
}

extern float nanotech_spark_speed_min SDATA(nanotech_spark_speed_min);
extern float nanotech_spark_speed_max SDATA(nanotech_spark_speed_max);
extern unsigned char nanotech_spark_life;
extern int nanotech_spark_color_a SDATA(nanotech_spark_color_a);
extern int nanotech_spark_color_b SDATA(nanotech_spark_color_b);
extern float nanotech_spark_size_a SDATA(nanotech_spark_size_a);
extern float nanotech_spark_size_b SDATA(nanotech_spark_size_b);

/* Two sparks that fly off the hero who got nanotech, both the same way: along the gravity, turned by any angle as seen
   from the camera. */
void spawn_nanotech_sparks(Moby *m) {
    Vec4A to_camera;
    Vec4A along;
    Vec4A way;
    Vec4f *pos = &m->pos;
    FastVecSub(&to_camera, level_camera_pos, pos);
    FastVecScale(
        &along, &g_hero.gravity_dir,
        random_float_between(nanotech_spark_speed_min * g_frame_time, nanotech_spark_speed_max * g_frame_time));
    rotate_vector_around_axis(&way, &along, &to_camera, random_angle_radians());
    spawn_fading_glow_particle(pos, &way, nanotech_spark_color_a, nanotech_spark_life, random_integer_below(255) & 0xFF,
                               1, nanotech_spark_size_a);
    spawn_fading_glow_particle(pos, &way, nanotech_spark_color_b, nanotech_spark_life, random_integer_below(255) & 0xFF,
                               1, nanotech_spark_size_b);
}

extern struct {
    u8 pad_00[248];
    u8 *type_62; /* 0xF8 */
} part_type_textures;
extern s32 nanotech_ring_fade_ticks SDATA(nanotech_ring_fade_ticks);
extern s32 nanotech_ring_color_a SDATA(nanotech_ring_color_a);
extern s32 nanotech_ring_color_b SDATA(nanotech_ring_color_b);
extern s32 nanotech_ring_blends SDATA(nanotech_ring_blends);
extern s32 nanotech_ring_texture SDATA(nanotech_ring_texture);
/* One for each ring. KEPT: not declared as arrays. */
extern f32 nanotech_ring_spins SDATA(nanotech_ring_spins);
extern f32 nanotech_ring_sizes SDATA(nanotech_ring_sizes);
extern f32 nanotech_ring_heights SDATA(nanotech_ring_heights);

#define RING_TEXTURE (*part_type_textures.type_62)

/* The rings of light around a hero who got nanotech, for this frame: each turns, gets bigger and fades, in colour and
   once more in white. 1 as long as a ring is new (its first ticks), which is when sparks fly too. */
s32 spawn_nanotech_rings(Moby *m) {
    NanotechVars *vars;
    Vec4A pos, step;
    s32 i, is_new, color, alpha, faded;
    f32 z, part, angle;
    struct PartBase *ring;
    vars = (NanotechVars *)m->pvars;
    FastVecSub(&pos, level_camera_pos, &m->pos);
    is_new = 0;
    /* The rings are a little behind the hero as seen from the camera, each a bit further away. */
    vec_scale_to_length(&pos, &pos, -0.3f);
    vec_scale_to_length(&step, &pos, 0.1f);
    FastVecAdd(&pos, &pos, &m->pos);
    z = pos.z;
    for (i = 0; i < NANOTECH_RINGS; i++) {
        if (FastDecTimer(&vars->ring_timers[i]))
            continue;
        if (vars->ring_timers[i] > scale_ticks(48))
            is_new = 1;
        angle = vars->ring_angles[i] += (&nanotech_ring_spins)[i];
        if (255.0f <= angle)
            vars->ring_angles[i] = angle - 255.0f;
        else if (angle <= 0.0f)
            vars->ring_angles[i] = angle + 255.0f;
        /* The colour goes from near the first one to the middle of the two (a ring starts with 90 ticks,
           nanotech_ring_fade_ticks, not with 255); the alpha goes down. */
        part = IntToFloat(scale_ticks(255) - vars->ring_timers[i]);
        part = part / (f32)scale_ticks(255);
        color = FastTweenColor(nanotech_ring_color_a, nanotech_ring_color_b, absolute_float(0.5f - part));
        alpha = color >> 24;
        part = 1.0f - vars->ring_timers[i] / IntToFloat(scale_ticks(nanotech_ring_fade_ticks));
        faded = truncate_float_to_s32(IntToFloat(alpha) * (1.0f - part)) << 24;
        color = faded | (color & 0xFFFFFF);
        pos.z = z + (&nanotech_ring_heights)[i];
        ring = (struct PartBase *)spawn_timed_sprite_particle(&pos, color, truncate_float_to_s32(vars->ring_angles[i]),
                                                              nanotech_ring_texture, 0, 2, 1,
                                                              (&nanotech_ring_sizes)[i] * part);
        if (ring)
            ring->texture = RING_TEXTURE;
        ring = (struct PartBase *)spawn_timed_sprite_particle(
            &pos, faded | 0xFFFFFF, truncate_float_to_s32(vars->ring_angles[i]), nanotech_ring_texture,
            nanotech_ring_blends, 2, 1, (&nanotech_ring_sizes)[i] * (part * 0.7f));
        if (ring)
            ring->texture = RING_TEXTURE;
        FastVecAdd(&pos, &pos, &step);
    }
    return is_new;
}

/* The orbits are the same for all balls: turned by orbit_turn for each, and worked out once a frame by the main
   ball. */
extern Vec4A nanotech_orbit_offsets[] NOT_SDA; /* where each dot is now, from the middle */
extern Vec4A nanotech_orbit_axes[]; /* it turns around this one */
extern float nanotech_orbit_pulse_speeds[];
extern float nanotech_orbit_speed SDATA(nanotech_orbit_speed);
extern float nanotech_orbit_radius SDATA(nanotech_orbit_radius);
extern float nanotech_orbit_pulse SDATA(nanotech_orbit_pulse);

/* The place of dot i of a nanotech ball. */
void get_nanotech_dot_pos(Moby *m, float *out, int i) {
    Vec4A offset;
    NanotechVars *vars = (NanotechVars *)m->pvars;
    struct PartBase *dot;
    rotate_vector_around_axis(&offset, &nanotech_orbit_offsets[i], &vars->orbit_turn, vars->orbit_turn.w);
    dot = vars->dots[i];
    if (dot != 0 && m->state == NANOTECH_WAITS) {
        vec_scale_to_length(&offset, &offset, ((NanotechDot *)dot->data)->u.orbit.distance);
    }
    FastVecAdd(out, &vars->center, &offset);
    out[2] += vars->bob;
}

/* Turns all orbits by one step. */
void turn_nanotech_orbits(void) {
    int i;
    for (i = 0; i < NANOTECH_DOTS; i++) {
        rotate_vector_around_axis(&nanotech_orbit_offsets[i], &nanotech_orbit_offsets[i], &nanotech_orbit_axes[i],
                                  nanotech_orbit_speed);
        vec_scale_to_length(&nanotech_orbit_offsets[i], &nanotech_orbit_offsets[i], nanotech_orbit_radius);
    }
}

/* Is nothing between the ball and the hero, half a metre above the ground? */
int can_nanotech_ball_see_hero(Moby *m) {
    Vec4A from, to;
    qcopy(&from, &m->pos);
    from.z += 0.5f;
    qcopy(&to, &g_hero.moby->pos);
    to.z += 0.5f;
    return coll_line(&from, &to, COLL_NO_SHAPES | COLL_BOTH_SIDES, 0, 0) == 0;
}

/* The ball that turns the orbits: the first one that was made. */
extern Moby *nanotech_main_ball MACRO_ADDR;
extern int hero_max_health MACRO_ADDR;
extern float nanotech_target_height SDATA(nanotech_target_height);
extern float nanotech_curve_radius SDATA(nanotech_curve_radius);
extern int nanotech_flight_time_max SDATA(nanotech_flight_time_max);
extern int nanotech_flight_time_min SDATA(nanotech_flight_time_min);
extern int nanotech_invincible_time SDATA(nanotech_invincible_time);
extern int nanotech_collect_time SDATA(nanotech_collect_time);
extern float nanotech_bob_height SDATA(nanotech_bob_height);
extern float nanotech_bob_speed SDATA(nanotech_bob_speed);
extern int nanotech_dot_color SDATA(nanotech_dot_color);
extern float nanotech_dot_size SDATA(nanotech_dot_size);
extern float nanotech_trail_size SDATA(nanotech_trail_size);
extern unsigned char nanotech_dot_spin SDATA(nanotech_dot_spin);

extern void draw_nanotech_ball(Moby *);

#define DOT_OF(part) ((NanotechDot *)(part)->data)
#define MAIN_VARS ((NanotechVars *)nanotech_main_ball->pvars)
#define CLANK_MAX_HEALTH 4
#define GET_MAX_HEALTH(hero, max)            \
    max = hero_max_health;                   \
    if (hero->vehicle_mode == HERO_AS_CLANK) \
        max = CLANK_MAX_HEALTH;

/* An orbit that starts along `along` and turns around `around`. */
#define ORBIT(i, along, around)                                                    \
    vec_scale_to_length(&nanotech_orbit_offsets[i], along, nanotech_orbit_radius); \
    qcopy(&nanotech_orbit_axes[i], around);
/* One that starts between two axes and turns at right angles to `across`. */
#define TILTED_ORBIT(i, add, first, second, across)                                                     \
    add(&nanotech_orbit_offsets[i], first, second);                                                     \
    vec_scale_to_length(&nanotech_orbit_offsets[i], &nanotech_orbit_offsets[i], nanotech_orbit_radius); \
    FastVecCross(&nanotech_orbit_axes[i], &nanotech_orbit_offsets[i], across);

#define COPY_VEC3(to, from)   \
    {                         \
        Vec3f *copy = to;     \
        Vec3f *source = from; \
        copy->x = source->x;  \
        copy->y = source->y;  \
        copy->z = source->z;  \
    }

/* A dot that stays behind as a trail, a centimetre away. */
#define LEAVE_TRAIL(place)                                          \
    work.fly.trail.x = randf_sym(0.0f, 0.01f) + (place).x;          \
    work.fly.trail.y = randf_sym(0.0f, 0.01f) + (place).y;          \
    work.fly.trail.z = randf_sym(0.0f, 0.01f) + (place).z;          \
    left = spawn_dot_particle(&work.fly.trail, scale_ticks(20), 0); \
    if (left != 0) {                                                \
        left->color = nanotech_dot_color;                           \
        left->size = nanotech_trail_size;                           \
    }

/* The stack of nanotech_ball_update: two of its states use the same places for other things. */
typedef union NanotechWork {
    struct {
        Vec4A bend, dot_pos, to_hero, goal, side, middle, turned;
    } wait;
    struct {
        Vec4A start_way, start, target, end_way, old_pos, trail;
    } fly;
} NanotechWork;

/* A frame of a nanotech ball. It waits in its crate until that is broken, then falls to the ground and bobs up and down
   with its dots around it. When a hero who lost health comes within ten metres and nothing is in between, the dots fly
   to them in curves; the first one that arrives gives the health. `coming` of the main ball takes care that not more
   balls come than the hero needs. With the cheat for invincibility a ball also makes them invincible for ten
   seconds. */
void nanotech_ball_update(Moby *m) {
    NanotechWork work;
    NanotechVars *vars = (NanotechVars *)m->pvars;

    switch (m->state) {
        case NANOTECH_STARTS: {
            Moby *crate;
            int i;
            m->state = NANOTECH_IN_CRATE;
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            m->collision = 0;
            m->command = 0;
            crate = vars->crate;
            qcopy(&m->pos, &crate->pos);
            qcopy(&m->rot, &crate->rot);
            qcopy(&vars->center, &m->pos);
            *(int *)&vars->bob = 0;
            *(s16 *)vars->pad_08 = 0;
            vars->center.z += 0.5f;
            vars->bob_phase = random_float_between(vars->bob, DEG(180));
            vars->healed = 0;
            vars->on_moby = 0;
            for (i = 0; i < NANOTECH_RINGS; i++)
                vars->ring_angles[i] = (float)random_integer_below(255);
            for (i = 0; i < NANOTECH_RINGS; i++)
                vars->ring_timers[i] = scale_ticks(nanotech_ring_fade_ticks);
            for (i = NANOTECH_DOTS - 1; i >= 0; i--)
                vars->dots[i] = 0;
            /* The first ball of the level sets up the eight orbits for all of them: three along the axes, five tilted.
               */
            if (nanotech_main_ball == 0) {
                euler_rotation_basis(&m->rot_row0, &m->rot);
                nanotech_main_ball = m;
                m->update_dist = 255;
                vars->coming = 0;
                ORBIT(0, &m->rot_row0, &m->rot_row2)
                ORBIT(1, &m->rot_row1, &m->rot_row0)
                ORBIT(2, &m->rot_row2, &m->rot_row1)
                TILTED_ORBIT(3, FastVecAdd, &m->rot_row0, &m->rot_row2, &m->rot_row1)
                TILTED_ORBIT(4, FastVecAdd, &m->rot_row0, &m->rot_row1, &m->rot_row2)
                TILTED_ORBIT(5, FastVecSub, &m->rot_row1, &m->rot_row2, &m->rot_row0)
                TILTED_ORBIT(6, FastVecSub, &m->rot_row0, &m->rot_row2, &m->rot_row1)
                TILTED_ORBIT(7, FastVecSub, &m->rot_row0, &m->rot_row1, &m->rot_row2)
            }
            {
                float yaw = random_float_between(0.0f, DEG(360));
                BuildSphericalOffset(&vars->orbit_turn, 1.0f, yaw, random_float_between(-DEG(90), DEG(90)));
            }
            vars->orbit_turn.w = randf_sym(0.785398f, DEG(90));
        }
            /* fall through */
        case NANOTECH_IN_CRATE: {
            Moby *crate = vars->crate;
            qcopy(&m->pos, &crate->pos);
            qcopy(&vars->center, &crate->pos);
            vars->center.z += 0.5f;
            /* The crate is broken. */
            if (*(s8 *)&crate->state < 0 || crate == m) {
                m->state = NANOTECH_WAITS;
                *(int *)&vars->fall_speed = 0;
            }
        }
            /* fall through */
        case NANOTECH_WAITS:
            if (m->state == NANOTECH_WAITS) {
                int i;
                qcopy(&vars->center, &m->pos);
                vars->center.z += 0.5f;
                let_nanotech_ball_fall(m);
                for (i = 0; i < NANOTECH_DOTS; i++) {
                    /* The dots come a little nearer and go away again. */
                    if (vars->dots[i] != 0) {
                        NanotechDot *dot = DOT_OF(vars->dots[i]);
                        dot->u.orbit.distance =
                            nanotech_orbit_pulse * FastSin(dot->u.orbit.phase) + nanotech_orbit_radius;
                        dot->u.orbit.phase = FastAddRots(dot->u.orbit.phase, nanotech_orbit_pulse_speeds[i]);
                    }
                }
            }
            {
                Hero *hero = &g_hero;
                int max;
                /* Does the hero need it? Balls that already fly to them count too. */
                GET_MAX_HEALTH(hero, max)
                if (m->state != NANOTECH_IN_CRATE && nanotech_main_ball != 0 && MAIN_VARS != 0 &&
                    hero->health.hp != 0 &&
                    (hero->health.hp + MAIN_VARS->coming < max ||
                     (CHEAT_INVINCIBLE && hero->invulnerable_frames == 0)) &&
                    fast_vec_dist(&m->pos, &hero->motion.pos) < 10.0f && can_nanotech_ball_see_hero(m)) {
                    int i;
                    m->state = NANOTECH_COLLECTED;
                    MAIN_VARS->coming++;
                    if (CHEAT_INVINCIBLE)
                        hero->invulnerable_frames = scale_ticks(600);
                    vars->collect_timer = scale_ticks(nanotech_collect_time);
                    /* Each dot flies from where it is to the middle of the hero, in a curve to its own side. */
                    FastVecScale(&work.wait.goal, &hero->gravity_dir, -nanotech_target_height);
                    FastVecAdd(&work.wait.goal, &hero->motion.pos, &work.wait.goal);
                    FastVecScale(&work.wait.bend, &hero->gravity_dir, -nanotech_curve_radius);
                    FastVecSub(&work.wait.to_hero, &work.wait.goal, &m->pos);
                    work.wait.to_hero.z -= 0.5f;
                    /* `bend` is at right angles to the way; each dot gets it turned a little more */
                    FastVecCross(&work.wait.side, &work.wait.to_hero, &work.wait.bend);
                    FastVecCross(&work.wait.bend, &work.wait.side, &work.wait.to_hero);
                    rotate_vector_around_axis(&work.wait.bend, &work.wait.bend, &work.wait.to_hero, -DEG(90));
                    vec_scale_to_length(&work.wait.bend, &work.wait.bend, nanotech_curve_radius);
                    FastVecScale(&work.wait.middle, &work.wait.to_hero, 0.5f);
                    for (i = 0; i < NANOTECH_DOTS; i++) {
                        if (vars->dots[i] != 0) {
                            NanotechDot *dot = DOT_OF(vars->dots[i]);
                            rotate_vector_around_axis(&work.wait.dot_pos, &work.wait.bend, &work.wait.to_hero,
                                                      (float)i * 0.44854963f);
                            FastVecAdd(&work.wait.turned, &work.wait.middle, &work.wait.dot_pos);
                            {
                                Vec3f *curve = &dot->u.curve;
                                curve->x = work.wait.turned.x;
                                curve->y = work.wait.turned.y;
                                curve->z = work.wait.turned.z;
                            }
                            COPY_VEC3(&dot->start, (Vec3f *)&vars->dots[i]->pos)
                            dot->time_left = dot->time =
                                scale_ticks(random_int_between(nanotech_flight_time_min, nanotech_flight_time_max));
                        }
                    }
                }
            }
            vars->bob = nanotech_bob_height * FastSin(vars->bob_phase);
            vars->bob_phase = FastAddRots(vars->bob_phase, nanotech_bob_speed);
            if (nanotech_main_ball == m)
                turn_nanotech_orbits();
            qcopy(&work.wait.bend, &m->pos);
            work.wait.bend.z += 0.5f;
            work.wait.bend.w = 1.0f;
            /* On the screen: draw it, and give each dot a particle and a trail, which is shorter far away. */
            if (FastBSphereCheck(&work.wait.bend, 64.0f) >= 0) {
                int i;
                int time;
                AddDrawCallback(draw_nanotech_ball, (int)m);
                if (10.0f < vec_distance_xy(&m->pos, level_camera_pos))
                    time = scale_ticks(5);
                else
                    time = scale_ticks(40);
                for (i = 0; i < NANOTECH_DOTS; i++) {
                    struct PartBase *trail;
                    struct PartBase *part;
                    get_nanotech_dot_pos(m, (float *)&work.wait.dot_pos, i);
                    trail = spawn_dot_particle(&work.wait.dot_pos, time, 2);
                    if (trail != 0) {
                        NanotechDot *dot = DOT_OF(trail);
                        dot->start.x = trail->pos.f[0] - m->pos.x;
                        dot->start.y = trail->pos.f[1] - m->pos.y;
                        dot->start.z = trail->pos.f[2] - m->pos.z;
                        if (m->state == NANOTECH_WAITS)
                            dot->u.orbit.ball = m;
                        else
                            dot->u.orbit.ball = vars->crate;
                        trail->color = nanotech_dot_color;
                        trail->size = nanotech_trail_size;
                    }
                    part = vars->dots[i];
                    if (part == 0) {
                        vars->dots[i] = spawn_dot_particle(&work.wait.dot_pos, 0, 1);
                        if (vars->dots[i] != 0) {
                            NanotechDot *dot = DOT_OF(vars->dots[i]);
                            dot->u.orbit.distance = nanotech_orbit_radius;
                            dot->u.orbit.phase = 0.0f;
                            vars->dots[i]->size = nanotech_dot_size;
                            vars->dots[i]->color = nanotech_dot_color;
                        }
                    } else {
                        qcopy(&part->pos, &work.wait.dot_pos);
                        part->spin += nanotech_dot_spin;
                    }
                }
            }
            break;
        case NANOTECH_COLLECTED:
            if (nanotech_main_ball == m)
                turn_nanotech_orbits();
            /* The hero has it: rings and sparks go with them. */
            if (vars->healed != 0) {
                FastVecScale(&m->pos, &g_hero.gravity_dir, -nanotech_target_height);
                FastVecAdd(&m->pos, &g_hero.motion.pos, &m->pos);
                m->rot.w = DEG(30);
                if (spawn_nanotech_rings(m) != 0 && random_integer_below(5) == 0)
                    spawn_nanotech_sparks(m);
            }
            {
                Hero *hero = &g_hero;
                int max;
                GET_MAX_HEALTH(hero, max)
                if (hero->health.hp == max && hero->invulnerable_frames != 0 && CHEAT_INVINCIBLE) {
                    int time = scale_ticks(nanotech_invincible_time);
                    /* With the cheat the rings stay as long as the hero cannot be hurt, and 250 ticks more. */
                    if (vars->collect_timer < time) {
                        int i;
                        vars->collect_timer = time;
                        for (i = 0; i < NANOTECH_RINGS; i++)
                            vars->ring_timers[i]++;
                    }
                }
            }
            if (FastDecTimer(&vars->collect_timer)) {
                int i;
                for (i = 0; i < NANOTECH_DOTS; i++) {
                    if (vars->dots[i] != 0) {
                        KillPart(vars->dots[i]);
                        vars->dots[i] = 0;
                    }
                }
                if (nanotech_main_ball == m)
                    m->state = NANOTECH_USED;
                else
                    DeleteMoby(m);
            } else {
                int i;
                FastVecScale(&work.fly.target, &g_hero.gravity_dir, -nanotech_target_height);
                FastVecAdd(&work.fly.target, &g_hero.motion.pos, &work.fly.target);
                for (i = 0; i < NANOTECH_DOTS; i++) {
                    struct PartBase *part = vars->dots[i];
                    NanotechDot *dot;
                    if (part == 0)
                        continue;
                    dot = DOT_OF(part);
                    /* A dot has arrived. The first one gives the health. */
                    if (FastDecTimer(&dot->time_left)) {
                        if (vars->healed == 0) {
                            Hero *hero = &g_hero;
                            int max;
                            GET_MAX_HEALTH(hero, max)
                            if (hero->health.hp != 0) {
                                int health = hero->health.hp + 1;
                                hero->health.hp = (max < health) ? max : health;
                            }
                            {
                                NanotechVars *main_vars = MAIN_VARS;
                                main_vars->coming--;
                                if (main_vars->coming < 0)
                                    main_vars->coming = 0;
                            }
                            Sound_PlayClassSound(1, 0, m, MOBY_CLASS_NANOTECH_CRATE);
                            vars->healed = 1;
                        }
                        KillPart(part);
                        vars->dots[i] = 0;
                    } else {
                        float way;
                        float left_part;
                        struct PartBase *left;
                        qcopy(&work.fly.old_pos, &part->pos);
                        left_part = IntToFloat(dot->time);
                        left_part = (float)dot->time_left / left_part;
                        {
                            Vec3f *from = &dot->start;
                            work.fly.start.x = from->x;
                            work.fly.start.y = from->y;
                            work.fly.start.z = from->z;
                        }
                        work.fly.start.w = 0.0f;
                        /* The curve starts and ends on the way that leads away from its bend. */
                        way = 1.0f - left_part;
                        work.fly.start_way.x = work.fly.start.x - dot->u.curve.x;
                        work.fly.start_way.y = work.fly.start.y - dot->u.curve.y;
                        work.fly.start_way.z = work.fly.start.z - dot->u.curve.z;
                        work.fly.end_way.x = work.fly.target.x - dot->u.curve.x;
                        work.fly.end_way.y = work.fly.target.y - dot->u.curve.y;
                        work.fly.end_way.z = work.fly.target.z - dot->u.curve.z;
                        part->pos.f[0] = cubic_hermite_scalar(work.fly.start_way.x, work.fly.start.x, work.fly.target.x,
                                                              work.fly.end_way.x, way);
                        part->pos.f[1] = cubic_hermite_scalar(work.fly.start_way.y, work.fly.start.y, work.fly.target.y,
                                                              work.fly.end_way.y, way);
                        part->pos.f[2] = cubic_hermite_scalar(work.fly.start_way.z, work.fly.start.z, work.fly.target.z,
                                                              work.fly.end_way.z, way);
                        /* Two dots of the trail: here, and half way from the last place. */
                        LEAVE_TRAIL(*(Vec4A *)&part->pos)
                        FastVecAdd(&work.fly.old_pos, &part->pos, &work.fly.old_pos);
                        FastVecScale(&work.fly.old_pos, &work.fly.old_pos, 0.5f);
                        LEAVE_TRAIL(work.fly.old_pos)
                    }
                }
            }
            break;
        case NANOTECH_USED:
            if (nanotech_main_ball == m)
                turn_nanotech_orbits();
            break;
    }
}

/* GS_REG_ALPHA of the ball, in its parts. */
extern int nanotech_blend_a SDATA(nanotech_blend_a);
extern int nanotech_blend_b SDATA(nanotech_blend_b);
extern int nanotech_blend_c SDATA(nanotech_blend_c);
extern int nanotech_blend_d SDATA(nanotech_blend_d);
extern int nanotech_blend_fixed SDATA(nanotech_blend_fixed);
extern int nanotech_mesh_texture SDATA(nanotech_mesh_texture);
extern u32 nanotech_quad_color SDATA(nanotech_quad_color);
extern float nanotech_halo_size SDATA(nanotech_halo_size);
extern u32 nanotech_halo_color SDATA(nanotech_halo_color);
extern int nanotech_glass_texture SDATA(nanotech_glass_texture);
extern float nanotech_glass_uv_size SDATA(nanotech_glass_uv_size);
extern float nanotech_halo_outer_scale SDATA(nanotech_halo_outer_scale); /* times nanotech_halo_size */
extern int nanotech_halo_alpha MACRO_ADDR;
extern char nanotech_center_offset[] MACRO_ADDR;
/* The ball itself, made of three strips. KEPT: as bytes. */
extern char nanotech_mesh_vertices[];
extern char nanotech_mesh_uvs[];
extern char nanotech_mesh_colors[];
extern char nanotech_mesh_turned_vertices[]; /* room for the vertices of this frame */
/* The halo around it: 32 pictures with the numbers of their four corners. */
extern char nanotech_halo_vertices[];
extern char nanotech_halo_quads[];
/* The glass around the ball while it is in its crate: a pane in each of the four sides. */
extern char nanotech_glass_vertices[];
extern char nanotech_glass_quads[];

#define NANOTECH_MESH_VERTICES 290
#define NANOTECH_STRIP_1 148
#define NANOTECH_STRIP_2 109
#define NANOTECH_STRIP_3 36
#define NANOTECH_HALO_TEXTURE 11
#define NANOTECH_GLASS_COLOR 0x107F7F7F

/* Draws strip `count` of the ball, whose first vertex is number `first`. */
#define DRAW_STRIP(count, first)                                                                                   \
    draw_env_overlay_mesh(count, nanotech_mesh_turned_vertices + (first) * 12, nanotech_mesh_colors + (first) * 4, \
                          nanotech_mesh_uvs + (first) * 8, 1);

/* Draws a nanotech ball, turned to the camera: the ball, the halo, which gets brighter as it goes up, and the glass
   while it is in a crate.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/entities/nanotech_ball.c,
   FUN_L00_002d9810, which carries this file's earlier near miss (nonmatching/shared/func_L00_002DACC0.c) to a match. */
void draw_nanotech_ball(Moby *m) {
    WorldQuad quad __attribute__((aligned(16)));
    float basis[4] __attribute__((aligned(16)));
    float *forward;
    float side[4] __attribute__((aligned(16)));
    float up[4] __attribute__((aligned(16)));
    float center[4] __attribute__((aligned(16)));
    float view_dir[4] __attribute__((aligned(16)));
    float to_camera[4] __attribute__((aligned(16)));
    float vertex[4] __attribute__((aligned(16)));
    NanotechVars *vars = (NanotechVars *)m->pvars;
    Moby *crate;
    float pulse = vars->bob / nanotech_bob_height;
    int i, j, color;
    short *indices;
    short *row;
    short *rows;
    char *corner;
    char *outer, *inner;
    float *u, *v;
    float *v_base, *u_base;

    quad.tex0 = GetEffectTex(nanotech_mesh_texture);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = (u64)nanotech_blend_a | ((u64)nanotech_blend_b << 2) | ((u64)nanotech_blend_c << 4) |
                 ((u64)nanotech_blend_d << 6) | ((u64)nanotech_blend_fixed << 32);
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    /* Its axes: to the camera, to the side and up. KEPT: `side` and `up` are the next rows of `basis` on the stack. */
    forward = basis;
    center[0] = m->pos.x;
    center[1] = m->pos.y;
    center[2] = m->pos.z + 0.5f;
    center[2] += vars->bob;
    center[3] = 1.0f;
    FastVecAdd(&center, &center, nanotech_center_offset);
    FastVecSub(&to_camera, level_camera_pos, &center);
    vec_scale_to_length(forward, &to_camera, 1.0f);
    crate = vars->crate;
    FastVecCross(&side, forward, &crate->rot_row2);
    vec_scale_to_length(&side, &side, 1.0f);
    FastVecCross(&up, &side, forward);
    quad.color[3] = nanotech_quad_color;
    quad.color[2] = nanotech_quad_color;
    quad.color[1] = nanotech_quad_color;
    quad.color[0] = nanotech_quad_color;
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(nanotech_mesh_texture));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_FIXED(128) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_FBA, 0);
    queue_strip_vu_state();
    /* The ball. */
    for (j = 0; j < NANOTECH_MESH_VERTICES; j++) {
        transform_vector(&vertex, nanotech_mesh_vertices + j * 16, basis);
        {
            float x = vertex[0], y = vertex[1], z = vertex[2];
            ((Vec3f *)nanotech_mesh_turned_vertices)[j].x = x;
            ((Vec3f *)nanotech_mesh_turned_vertices)[j].y = y;
            ((Vec3f *)nanotech_mesh_turned_vertices)[j].z = z;
        }
    }
    DRAW_STRIP(NANOTECH_STRIP_1, 0)
    DRAW_STRIP(NANOTECH_STRIP_2, 146)
    DRAW_STRIP(NANOTECH_STRIP_3, 254)
    /* The halo: bright inside, nothing at its outer edge. */
    quad.tex0 = GetEffectTex(NANOTECH_HALO_TEXTURE);
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    color = truncate_float_to_s32(pulse * 64.0f + 128.0f);
    color = ((u32)(color + nanotech_halo_alpha) << 24) | nanotech_halo_color;
    quad.color[3] = 0;
    quad.color[2] = 0;
    quad.color[1] = color;
    quad.color[0] = color;
    for (i = 0; i < 32; i++) {
        indices = (short *)(nanotech_halo_quads + i * 8);
        j = 0;
        inner = (char *)quad.corner;
        outer = (char *)quad.corner;
        for (; j < 4; j++) {
            short index = *indices;
            if (j >= 2)
                FastVecScale(outer, nanotech_halo_vertices + index * 16,
                             nanotech_halo_size * nanotech_halo_outer_scale);
            else
                FastVecScale(inner, nanotech_halo_vertices + index * 16, nanotech_halo_size);
            inner += 16;
            outer += 16;
            indices++;
        }
        quad.uv[0][0] = 0.5f;
        quad.uv[0][1] = 0.5f;
        quad.uv[1][0] = 0.5f;
        quad.uv[1][1] = 0.5f;
        quad.uv[2][0] = 0.5f;
        quad.uv[2][1] = 1.0f;
        quad.uv[3][0] = 0.5f;
        quad.uv[3][1] = 1.0f;
        draw_world_quad(&quad, basis, 0);
    }
    /* The glass, turned as the crate. */
    if (is_nanotech_ball_in_crate(m)) {
        quad.tex0 = GetEffectTex(nanotech_glass_texture);
        quad.color[3] = NANOTECH_GLASS_COLOR;
        quad.color[2] = NANOTECH_GLASS_COLOR;
        quad.color[1] = NANOTECH_GLASS_COLOR;
        quad.color[0] = NANOTECH_GLASS_COLOR;
        quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_MIX;
        {
            Moby *crate = vars->crate;
            qcopy(basis, &crate->rot_row0);
            qcopy(&side, &crate->rot_row1);
            qcopy(&up, &crate->rot_row2);
        }
        center[2] = m->pos.z;
        v_base = &quad.uv[0][0];
        u_base = &quad.uv[0][1];
        rows = (short *)nanotech_glass_quads;
        for (i = 0; i < 4; i++) {
            u = u_base;
            v = v_base;
            row = (short *)(i * 8 + (u32)rows);
            corner = (char *)quad.corner;
            for (j = 3; j >= 0; j--) {
                transform_vector(corner, nanotech_glass_vertices + (*row++) * 16, basis);
                /* its texture moves with the camera, like something that mirrors */
                FastVecSub(view_dir, corner, level_camera_pos);
                corner += 16;
                view_dir[1] = view_dir[2];
                vec_set_length_xy(view_dir, view_dir, nanotech_glass_uv_size);
                *v = view_dir[0] * 0.5f + 0.5f;
                *v = fast_fmod(*v, 8.0f);
                v += 2;
                *u = view_dir[1] * 0.5f + 0.5f;
                *u = fast_fmod(*u, 8.0f);
                u += 2;
            }
            draw_world_quad(&quad, 0, 0);
        }
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

/* ---- Suck Cannon: what it takes in ---- */

#define GOLD_SUCK_CANNON (gold_weapon_purchased[ITEM_SUCK_CANNON])
/* How many mobys fit in it. */
#define SUCK_CANNON_ROOM (GOLD_SUCK_CANNON == 0 ? 5 : 10)
/* KEPT: not `count < SUCK_CANNON_ROOM`. */
#define FITS_IN_SUCK_CANNON(count) (GOLD_SUCK_CANNON == 0 ? (count) < 5 : (count) < 10)

#define PLAY_SUCK_ANIM(moby, record, anim, ticks)                         \
    {                                                                     \
        u8 *anims = record->anims;                                        \
        if (moby->next_seq != anims[anim])                                \
            MobyBlendAnimation(moby, anims[anim], 0, scale_ticks(ticks)); \
    }
/* KEPT: the same, but it reads the number of the animation once more. */
#define PLAY_SUCK_ANIM_2(moby, record, anim, ticks)           \
    if (moby->next_seq != record->anims[anim]) {              \
        u8 seq = record->anims[anim];                         \
        MobyBlendAnimation(moby, seq, 0, scale_ticks(ticks)); \
    }

/* 1 while the hero cannot use the Suck Cannon: it works when they stand, run, glide, crouch, jump or fall, but not
   when they jump because they burn. */
int hero_cannot_use_suck_cannon(void) {
    Hero *hero = &g_hero;
    int cannot = 1;
    switch (hero->state.control_mode) {
        case HERO_MODE_IDLE:
        case HERO_MODE_RUN:
        case HERO_MODE_GLIDE:
        case HERO_MODE_CROUCH:
            cannot = 0;
            break;
        case HERO_MODE_FALL:
        case HERO_MODE_JUMP:
            if (g_hero.state.current != HERO_STATE_BURN_JUMP)
                cannot = 0;
            break;
    }
    return cannot;
}

typedef struct Matrix44 {
    int words[16];
} Matrix44 __attribute__((aligned(16)));

/* Turns `to` as `from` is turned, and then by three angles more. */
void copy_moby_rotation_with_offset(Moby *from, Moby *to, void *angles) {
    Matrix44 offset, rotation, sum;
    euler_to_matrix(&offset, angles);
    copy_matrix_rotation(&rotation, &from->rot_row0);
    multiply_matrix(&sum, &rotation, &offset);
    copy_matrix3x4(&to->rot_row0, &sum);
    to->flags |= MOBY_NO_BOUNDS;
    refresh_moby_spatial_bounds_from_basis(to);
}

/* The beam is on a moby. Its class hook pulls; when that says that it may fly in and there is room, it gets a slot of
   the hero. Gives what the hook said. */
int suck_in_moby(Moby *cannon, void *unused, Moby *m, SuckRecord *record, void *muzzle) {
    int state = 0;
    s32 (*pull)(Moby *, void *, Moby *) = SUCK_HOOKS(m)->pull;
    Hero *hero;
    int count;
    int i;
    if (pull != 0) {
        state = pull(m, muzzle, cannon);
        /* It has risen: it may fly in if there is room, also for those on their way. */
        if (state == SUCK_RISES && record->state != SUCK_FLIES_IN) {
            hero = &g_hero;
            count = hero->sucked_moby_count + hero->suck_cannon_incoming;
            if (FITS_IN_SUCK_CANNON(count)) {
                PLAY_SUCK_ANIM(m, record, SUCK_ANIM_FLY_IN, 10)
                record->state = SUCK_FLIES_IN;
                *(int *)&record->progress = 0;
                m->anim_speed = 1.0f;
                record->start_dist = vec_distance_xy(&m->pos, muzzle);
                for (i = 0; i < SUCK_CANNON_ROOM; i++) {
                    if (g_hero.suction_mobys[i] == 0) {
                        g_hero.suction_mobys[i] = m;
                        record->slot = i;
                        g_hero.suck_cannon_incoming++;
                        break;
                    }
                }
            }
        }
    }
    return state;
}

/* The beam lost a moby: calls its class hook. 1 when there is none. */
int stop_sucking_moby(Moby *m) {
    s32 (*cancel)(Moby *) = SUCK_HOOKS(m)->cancel;
    if (cancel != 0) {
        return cancel(m);
    }
    return 1;
}

/* A moby arrived at the muzzle: calls its class hook. 1 when there is none. */
int store_sucked_moby(Moby *m, void *muzzle) {
    s32 (*store)(Moby *, void *) = SUCK_HOOKS(m)->store;
    if (store != 0) {
        return store(m, muzzle);
    }
    return 1;
}

/* Where the Suck Cannon points and where its muzzle is. In first person both come from the camera; at a wall it points
   up as far as the hero holds it up. */
void get_suck_cannon_aim(Moby *cannon, float *yaw, float *pitch, float *muzzle) {
    float offset[3];
    Hero *hero;
    moby_point_position(cannon, 0, muzzle);
    hero = &g_hero;
    if (hero->state.current == HERO_STATE_LOOK || hero->state.current == HERO_STATE_LOOK_WITH_WEAPON) {
        CameraSystem *camera = &gCameraLvl;
        /* In first person the muzzle is 1.2 away from the hero, the way the camera looks. */
        offset[1] = 0;
        offset[0] = 1.2f;
        *yaw = camera->rot.f[2];
        offset[2] = 0;
        *pitch = -camera->rot.f[1];
        transform_vector_by_basis(offset, offset, camera->matrix);
        muzzle[2] = offset[2] + cannon->pos.z;
        muzzle[0] = offset[0] + hero->motion.pos.f[0];
        muzzle[1] = offset[1] + hero->motion.pos.f[1];
    } else if (hero->item_near_wall == 1) {
        *yaw = hero->held_pose_rot.f[2];
        *pitch = cannon->rot.y;
    } else {
        *yaw = hero->held_pose_rot.f[2];
        *pitch = hero->held_pose_rot.f[1];
    }
}

#define SUCK_RANGE 15.0f
/* How far from the middle of the beam a moby may be: squares of an angle, 12 degrees, and 110 from less than 3
   metres. */
#define SUCK_ANGLE_SQ 0.04386491f
#define SUCK_CLOSE_ANGLE_SQ 3.6858706f

/* The Suck Cannon sucks for a frame: every moby that it can take and that is in the beam, with no wall in between, is
   pulled on; what left the beam is let go; one that already flies in only when it is out
   of range, the cannon is full or the hero cannot use it. Bolts and ammo in the beam fly to the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002d7f88.c, FUN_L00_002da360. */
void update_suck_cannon_suction(Moby *cannon, void *vars) {
    u8 muzzle[16] __attribute__((aligned(16)));
    Vec4f target;
    f32 yaw, pitch;
    Moby *m;
    SuckRecord *record;
    f32 distance, max_angle_sq, angle;
    s32 count;

    get_suck_cannon_aim(cannon, &yaw, &pitch, (float *)muzzle);
    suck_beam_update(cannon, muzzle);
    for (m = updated_mobys; m != 0; m = m->next) {
        if (m->oclass != MOBY_CLASS_RATCHET && (m->flags & MOBY_IS_TARGET) &&
            *(void **)&SUCK_HOOKS(m)->pull != (void *)noop_callback_l) {
            record = get_moby_suck_cannon_record(m);
            if (record != 0 && record->state < SUCK_ROLLS) {
                distance = vec_distance_xy(&cannon->pos, &m->pos);
                if (distance < SUCK_RANGE && !hero_cannot_use_suck_cannon() &&
                    ((count = g_hero.sucked_moby_count), FITS_IN_SUCK_CANNON(count))) {
                    /* It is not flying yet: is it in the beam, and nothing in between? */
                    if (record->state < SUCK_FLIES_IN) {
                        max_angle_sq = SUCK_ANGLE_SQ;
                        if (distance < 3.0f)
                            max_angle_sq = SUCK_CLOSE_ANGLE_SQ;
                        record->slot = -1;
                        qcopy(&target, &m->pos);
                        target.z += 0.4f;
                        angle = FastDiffRots(yaw, fast_atan2(target.x - cannon->pos.x, target.y - cannon->pos.y));
                        if (angle * angle < max_angle_sq) {
                            angle = fast_atan2(distance, target.z - cannon->pos.z);
                            angle = FastDiffRots(pitch, angle);
                            if (angle * angle < max_angle_sq) {
                                if (!coll_line(muzzle, &target, COLL_NO_SHAPES, m, 0))
                                    goto in_beam;
                                if (record->state > SUCK_FREE)
                                    stop_sucking_moby(m);
                            } else if (record->state > SUCK_FREE)
                                stop_sucking_moby(m);
                        } else if (record->state > SUCK_FREE)
                            stop_sucking_moby(m);
                    } else if (record->state < SUCK_STORED) {
                    in_beam:
                        suck_in_moby(cannon, vars, m, record, muzzle);
                    }
                } else if (record->state != SUCK_FREE)
                    stop_sucking_moby(m);
            }
        } else {
            collect_drop_in_suck_beam(m);
        }
    }
}

extern char suck_cannon_cleaned_up_moby_fmt[];

/* Counts again how many mobys are in the Suck Cannon and how many fly in. A slot whose moby is not in either state gets
   empty. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002d7f88.c, FUN_L00_002da660.
   */
void refresh_suck_cannon_slots(void) {
    s32 i;
    g_hero.suck_cannon_incoming = 0;
    g_hero.sucked_moby_count = 0;
    for (i = 0; i < SUCK_CANNON_ROOM; i++) {
        SuckRecord *record;
        s32 state;
        if (g_hero.suction_mobys[i] == 0)
            continue;
        record = get_moby_suck_cannon_record(g_hero.suction_mobys[i]);
        if (record == 0 || (state = record->state) < SUCK_FLIES_IN || state >= SUCK_SHOT || record->slot == -1) {
            Moby *m = g_hero.suction_mobys[i];
            STUB_printf(suck_cannon_cleaned_up_moby_fmt, *(s16 *)&m->save_id, m->oclass);
            g_hero.suction_mobys[i] = 0;
        } else if (state == SUCK_FLIES_IN) {
            g_hero.suck_cannon_incoming++;
        } else if (state == SUCK_STORED) {
            g_hero.sucked_moby_count++;
        }
    }
}

/* ---- Suck Cannon: the weapon ---- */

typedef struct Matrix34 {
    Vec4 row[3];
} Matrix34;

extern char suck_fire_angles[1] SDATA(suck_fire_angles);
extern float frame_scale_gp SDATA(frame_scale);

#define CANNON_SLOT (g_hero.items[0])
#define FIRE_BUTTON_HELD (g_controller_state.held & CANNON_SLOT.button_mask)
#define CANNON_IS_LOCKED (g_hero.item_select_blocked != 0)
#define PLAY_CANNON_ANIM(anim, ticks) MobyBlendAnimation(m, anim, 0, scale_ticks(ticks));
#define FIRST_PERSON (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON && (g_hero.moby->flags & MOBY_HIDDEN))

#define STOP_CANNON_SOUND                                                              \
    voice = vars->voice;                                                               \
    if (voice != -1) {                                                                 \
        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice)); \
        if (row->owner == m && row->state)                                             \
            Sound_StopSlot(voice);                                                     \
    }                                                                                  \
    vars->voice = -1;

/* How the Suck Cannon aims and how it fires: both use the same place on the stack. */
typedef union CannonWork {
    struct {
        Vec4 way, end;
        Matrix34 camera;
        Vec4 to_world[4];
        Vec4 point, offset;
    } aim;
    struct {
        Vec4 velocity;
        Matrix34 camera;
        Vec4 to_world[4];
        Vec4 muzzle, point, offset;
    } fire;
} CannonWork;

/* Suck Cannon: one frame. While it is empty, the fire button makes it suck until it is full or the button is let go.
   Then it is loaded: it fires a moby every 25 ticks while the button is held. In first person it aims at what is in the
   middle of the screen. Otherwise it looks for the closest creature in front of the hero, at most 26 degrees off, and
   10 to the side; one right before them counts always. A creature behind a wall ends that search. When the item is put
   away its sound stops and L1 and L2 count as let go. */
void suckcannon_update(Moby *m) {
    CannonWork work;
    SuckCannonVars *vars;
    MoveUsage *usage;
    int is_released, i, voice, next_state;
    Moby *shot;

    show_hud_element(HUD_SLOT_AIR, HUD_ICON_AIR_METER, (int)initialize_suck_cannon_hud_counter,
                     (int)update_suck_cannon_hud_gauge, (int)draw_suck_cannon_hud_gauge, (int)&g_hero.sucked_moby_count,
                     5);
    vars = (SuckCannonVars *)m->pvars;
    is_released = CANNON_SLOT.state == HERO_ITEM_RELEASED;
    if (m->state != CANNON_SUCKS && m->state != CANNON_STARTS)
        suck_beam_queue_draw((int)m);
    refresh_suck_cannon_slots();
    switch (m->state) {
        /* Once: loaded when it still holds something, else empty. */
        case CANNON_STARTS:
            for (i = 0; i < SUCK_CANNON_ROOM; ++i) {
                if (g_hero.suction_mobys[i]) {
                    g_hero.suction_mobys[i]->collision = 0;
                    g_hero.suction_mobys[i]->flags &= ~MOBY_IS_TARGET;
                }
            }
            CANNON_SLOT.switch_lock = HERO_SWITCH_FREE;
            if (g_hero.sucked_moby_count > 0) {
                vars->wait_for_release = 1;
                PLAY_CANNON_ANIM(CANNON_ANIM_LOADED, 4)
                m->state = CANNON_IS_LOADED;
            } else {
                vars->wait = 0;
                m->state = CANNON_IS_EMPTY;
            }
            suck_reset(m);
            break;
        /* Waits for the fire button. */
        case CANNON_IS_EMPTY:
            if (ANIM_ENDED(m))
                PLAY_CANNON_ANIM(CANNON_ANIM_EMPTY, 0)
            fast_dec_timer(&vars->wait);
            if (vars->wait == 0)
                cancel_hero_item_animation();
            if (g_hero.sucked_moby_count > 0) {
                PLAY_CANNON_ANIM(CANNON_ANIM_LOADED, 4)
                m->state = CANNON_IS_LOADED;
                break;
            }
            /* Start to suck. */
            if (FIRE_BUTTON_HELD && vars->wait == 0 && g_hero.item_select_blocked == 0 && g_hero.item_use_locked == 0 &&
                scale_ticks(15) < CANNON_SLOT.ready_frames && hero_cannot_use_suck_cannon() == 0) {
                start_equipped_item_animation();
                vars->voice = Moby_PlaySound(2, 4, m);
                vars->wait = scale_ticks(10);
                usage = item_usage;
                COUNT_USE(usage[ITEM_SUCK_CANNON])
                m->state = CANNON_WARMS_UP;
            }
            break;
        /* 10 ticks before it sucks. It stops when the hero cannot use it now. */
        case CANNON_WARMS_UP:
            if (ANIM_ENDED(m))
                PLAY_CANNON_ANIM(CANNON_ANIM_SUCK, 5)
            if (hero_cannot_use_suck_cannon() != 0 || g_hero.item_use_locked || g_hero.item_select_blocked) {
                STOP_CANNON_SOUND
                cancel_hero_item_animation();
                CANNON_SLOT.switch_lock = HERO_SWITCH_FREE;
                if (g_hero.sucked_moby_count > 0) {
                    PLAY_CANNON_ANIM(CANNON_ANIM_LOADED, 4)
                    next_state = CANNON_IS_LOADED;
                    goto changed;
                } else {
                    vars->wait = 0;
                    PLAY_CANNON_ANIM(CANNON_ANIM_EMPTY, 4)
                    next_state = CANNON_IS_EMPTY;
                    goto changed;
                }
            } else if (fast_dec_timer(&vars->wait)) {
                vars->wait = scale_ticks(20);
                next_state = CANNON_SUCKS;
                goto changed;
            }
            break;
        /* Sucks while the button is held, there is room, and the hero can use it. */
        case CANNON_SUCKS:
            if (m->next_seq != CANNON_ANIM_SUCK && (m->next_seq != 0 || ANIM_ENDED(m)))
                PLAY_CANNON_ANIM(CANNON_ANIM_SUCK, 5)
            fast_dec_timer(&vars->wait);
            /* it goes on as long as something flies in */
            if (!(g_hero.suck_cannon_incoming ||
                  (g_hero.sucked_moby_count < SUCK_CANNON_ROOM && hero_cannot_use_suck_cannon() == 0 &&
                   (FIRE_BUTTON_HELD || vars->wait) && !g_hero.item_use_locked && !g_hero.item_select_blocked))) {
                cancel_hero_item_animation();
                STOP_CANNON_SOUND
                stop_suck_cannon_suction_effect((int)m);
                CANNON_SLOT.switch_lock = HERO_SWITCH_FREE;
                if (g_hero.sucked_moby_count > 0) {
                    PLAY_CANNON_ANIM(CANNON_ANIM_LOADED, 4)
                    vars->wait = 0;
                    vars->wait_for_release = 1;
                    m->state = CANNON_IS_LOADED;
                    goto done;
                } else {
                    vars->wait = 0;
                    PLAY_CANNON_ANIM(CANNON_ANIM_EMPTY, 4)
                    m->state = CANNON_IS_EMPTY;
                    goto done;
                }
            } else {
                if (ANIM_ENDED(m))
                    PLAY_CANNON_ANIM(CANNON_ANIM_SUCK, 2)
                update_suck_cannon_suction(m, vars);
            }
            break;
        /* Holds something. Looks for a target and fires with the button. */
        case CANNON_IS_LOADED:
            fast_dec_timer(&vars->wait);
            if (!vars->wait)
                cancel_hero_item_animation();
            if (ANIM_ENDED(m)) {
                PLAY_CANNON_ANIM(CANNON_ANIM_LOADED, 0)
                cancel_hero_item_animation();
            }
            /* The press that took something in must end before it can fire. */
            if (!FIRE_BUTTON_HELD)
                vars->wait_for_release = 0;
            if (fast_dec_timer(&vars->target_timer) || (vars->target && (vars->target->state & MOBY_GONE)))
                vars->target = 0;
            if (g_hero.state.current == HERO_STATE_LOOK)
                HeroEnterMoveState(HERO_STATE_LOOK_WITH_WEAPON, 1);
            if (FIRST_PERSON && !g_hero.item_use_locked) {
                CameraSystem *camera = &gCameraLvl;
                Vec4 *eye;
                CollisionHit *hit;
                work.aim.way.q = 0;
                work.aim.way.f[2] = 50.0f;
                copy_matrix3x4(&work.aim.camera, camera);
                eye = &camera->pos;
                matrix_from_basis_rows(&work.aim.to_world, &work.aim.camera);
                transform_vector(&work.aim.way, &work.aim.way, &work.aim.to_world);
                FastVecAdd(&work.aim.end, eye, &work.aim.way);
                if (coll_line(eye, &work.aim.end, 0, m, 0)) {
                    hit = &coll_hit_result;
                    if (hit->moby && (((Moby *)hit->moby)->flags & MOBY_IS_TARGET)) {
                        vars->target = (Moby *)hit->moby;
                        vars->target_timer = scale_ticks(20);
                        vars->target_height = hit->point.f[2] - vars->target->pos.z;
                    }
                }
                /* the sight, in another colour when it has a target */
                if (vars->target && !vars->wait) {
                    qcopy(&work.aim.point, &vars->target->pos);
                    work.aim.point.f[2] += vars->target_height;
                    queue_sprite((int)m, 0xFF0FFF0F, 1.0f, 0.0f, 0, 33, -1, 90.0f, 4);
                } else {
                    queue_sprite((int)m, 0xFF0F0FFF, 1.0f, 0.0f, 0, 33, -1, 90.0f, 4);
                }
            }
            /* The lock (strafe button) chose a target. */
            if (g_hero.items[6].locked_on) {
                vars->target = g_hero.items[6].lock_target;
                vars->target_timer = scale_ticks(20);
                vars->target_height = level_coll_hit_point_z - vars->target->pos.z;
            }
            /* Fire. */
            if (!vars->wait_for_release && g_hero.sucked_moby_count > 0 && !vars->wait && FIRE_BUTTON_HELD &&
                g_hero.state.control_mode != HERO_MODE_HURT && g_hero.state.control_mode != HERO_MODE_LEDGE &&
                g_hero.state.control_mode != HERO_MODE_WATER_SURFACE && g_hero.state.control_mode != HERO_MODE_SWIM &&
                !g_hero.item_use_locked && !g_hero.item_select_blocked && scale_ticks(22) < CANNON_SLOT.ready_frames) {
                start_equipped_item_animation();
                PLAY_CANNON_ANIM(CANNON_ANIM_FIRE, 2)
                CANNON_SLOT.switch_lock = HERO_SWITCH_LOCKED;
                vars->wait = scale_ticks(25);
                usage = item_usage;
                COUNT_USE(usage[ITEM_SUCK_CANNON])
                m->state = CANNON_FIRES;
            }
            break;
        case CANNON_STATE_6:
            break;
        case CANNON_FIRES:
            shot = 0;
            /* KEPT: a test that is always true. Then the first moby in the slots goes. */
            if (!(0.0f <= get_moby_anim_frame(m)))
                break;
            for (i = 0; i < SUCK_CANNON_ROOM; i++) {
                if (g_hero.suction_mobys[i]) {
                    shot = g_hero.suction_mobys[i];
                    g_hero.suction_mobys[i] = 0;
                    break;
                }
            }
            if (shot) {
                Moby *best, *other;
                float yaw, pitch, best_distance;
                /* How it flies: 0.4462 a frame, with the speed of the hero added. */
                work.fire.velocity.q = 0;
                copy_matrix3x4(&work.fire.camera, &gCameraLvl);
                matrix_from_basis_rows(&work.fire.to_world, &work.fire.camera);
                if (FIRST_PERSON) {
                    work.fire.offset.q = 0;
                    work.fire.offset.f[2] = frame_scale * 0.4462f;
                    work.fire.point = work.fire.offset;
                    transform_vector(&work.fire.velocity, &work.fire.point, &work.fire.to_world);
                    work.fire.offset.q = 0;
                    work.fire.offset.f[0] = 0.15f;
                    work.fire.offset.f[1] = 0.3f;
                    work.fire.offset.f[2] = 1.0f;
                    transform_vector(&work.fire.muzzle, &work.fire.offset, &work.fire.to_world);
                    FastVecAdd(&work.fire.muzzle, &work.fire.muzzle, &gCameraLvl.pos);
                } else {
                    work.fire.offset.q = 0;
                    work.fire.offset.f[0] = frame_scale_gp * 0.4462f;
                    work.fire.point = work.fire.offset;
                    transform_vector_by_basis(&work.fire.velocity, &work.fire.point, &g_hero.basis);
                    moby_point_position(m, 0, &work.fire.muzzle);
                }
                qcopy(&shot->pos, &work.fire.muzzle);
                refresh_moby_spatial_bounds_from_basis(shot);
                FastVecAdd(&work.fire.velocity, &work.fire.velocity, &g_hero.motion.displacement);
                if (g_hero.state.current != HERO_STATE_LOOK_WITH_WEAPON || !(g_hero.moby->flags & MOBY_HIDDEN)) {
                    /* Not in first person: look for the nearest creature near the line of the shot. */
                    best_distance = 10000.0f;
                    best = 0;
                    if (g_hero.items[6].locked_on)
                        yaw = g_hero.items[6].lock_yaw;
                    else
                        yaw = fast_atan2(work.fire.velocity.f[0], work.fire.velocity.f[1]);
                    pitch = -fast_atan2(vector_length_xy(&work.fire.velocity), work.fire.velocity.f[2]);
                    other = updated_mobys;
                    while (other) {
                        if (*(s8 *)&other->state >= 0 && other != shot) {
                            float other_yaw, other_pitch, yaw_off, distance, angle;
                            MobyTargetInfo *info;
                            qcopy(&work.fire.point, &other->pos);
                            info = get_moby_target_info_lvl(other);
                            if (info)
                                work.fire.point.f[2] += info->aim_height;
                            else
                                work.fire.point.f[2] += 0.5f;
                            if ((other->flags & MOBY_IS_TARGET) && other && other->pclass &&
                                other->pclass->type == MOBY_TYPE_CREATURE) {
                                other_yaw = fast_atan2(work.fire.point.f[0] - work.fire.muzzle.f[0],
                                                       work.fire.point.f[1] - work.fire.muzzle.f[1]);
                                other_pitch = fast_atan2(vec_distance_xy(&work.fire.muzzle, &work.fire.point),
                                                         work.fire.point.f[2] - work.fire.muzzle.f[2]);
                                yaw_off = FastDiffRots(yaw, other_yaw);
                                distance = fast_vec_dist(&work.fire.muzzle, &work.fire.point);
                                /* One right in front of the hero is taken at once. */
                                if (distance < 2.5f &&
                                    FastDiffRots(g_hero.held_pose_rot.f[2],
                                                 fast_atan2(other->pos.x - g_hero.motion.pos.f[0],
                                                            other->pos.y - g_hero.motion.pos.f[1])) < DEG(60) &&
                                    absolute_float(other_pitch) < DEG(45)) {
                                    best = other;
                                    break;
                                }
                                if (!(best_distance < distance)) {
                                    float away;
                                    /* the angle between the shot and the way to it, less the half of what it looks
                                       wide */
                                    BuildSphericalOffset(&work.fire.offset, distance, yaw, pitch);
                                    FastVecAdd(&work.fire.offset, &work.fire.offset, &work.fire.muzzle);
                                    away = fast_vec_dist(&work.fire.offset, &work.fire.point);
                                    angle =
                                        DEG(90) - FastArcSin(1.0f - away * away / ((distance + distance) * distance));
                                    if (DEG(26) < angle) {
                                        float radius = other->bsphere.w * 0.0009765625f;
                                        float half_width =
                                            DEG(90) -
                                            FastArcSin(distance / square_root(distance * distance + radius * radius));
                                        if (radius < distance)
                                            angle -= half_width;
                                    }
                                    if (angle < DEG(26)) {
                                        if (coll_line(level_camera_pos, &work.fire.point, COLL_NO_SHAPES | COLL_MOVES,
                                                      m, 0))
                                            break;
                                        best_distance = distance;
                                        pitch = -other_pitch;
                                        if (yaw_off < DEG(10)) {
                                            yaw = other_yaw;
                                            best = other;
                                        }
                                    }
                                }
                            }
                        }
                        other = other->next;
                    }
                    if (best)
                        vars->target = best;
                }
                copy_moby_rotation_with_offset(m, shot, suck_fire_angles);
                /* The class of the moby starts its own flight. */
                if (SUCK_HOOKS(shot)->fire)
                    SUCK_HOOKS(shot)->fire(shot, &work.fire.velocity, vars->target, vars->target_height);
                g_hero.sucked_moby_count--;
                if (g_hero.sucked_moby_count > 0) {
                    CANNON_SLOT.switch_lock = HERO_SWITCH_FREE;
                    m->state = CANNON_IS_LOADED;
                    goto done;
                } else {
                    vars->wait = scale_ticks(20);
                    next_state = CANNON_IS_EMPTY;
                    CANNON_SLOT.switch_lock = HERO_SWITCH_FREE;
                    m->state = next_state;
                    goto done;
                }
            }
            break;
    }
    goto done;
changed:
    m->state = next_state;
done:
    if (is_released) {
        STOP_CANNON_SOUND
        if (g_controller_state.held & (PAD_L2 | PAD_L1))
            g_controller_state.released |= PAD_L2 | PAD_L1;
    }
}

/* ---- Suck Cannon: the mobys that it has ---- */

/* The Suck Cannon record of a moby, from its class hook; 0 when it has none or is gone.
   From Lombyte's project (GPL-3.0), FUN_L00_002db890 (PR #66), adapted to PAL. */
SuckRecord *get_moby_suck_cannon_record(Moby *m) {
    SuckRecord *(*get_record)(Moby *);
    if (m == 0 || m->state == MOBY_FREE)
        return 0;
    if (m->state == MOBY_DELETED || m->pvars == 0 || m->pclass == 0)
        return 0;
    get_record = SUCK_HOOKS(m)->get_record;
    if (get_record)
        return get_record(m);
    return 0;
}

extern u8 suck_cannon_no_record_msg[];

/* `m` is a moby that is there and that the Suck Cannon can take. */
#define CAN_BE_SUCKED(m, record) \
    (m != 0 && m->state != MOBY_FREE && m->state != MOBY_DELETED && record->state != SUCK_NEVER)

/* The beam is on a moby for a frame: it starts to turn, then to rise, then to fly in. Gives 0 when the Suck Cannon
   cannot take it, 1 while it turns or rises, 2 when it may fly in, 3 when it is stored.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002d7f88.c, FUN_L00_002db8f8. */
s32 process_moby_suck_cannon_suction(Moby *m, u8 *muzzle, Moby *cannon, float unused) {
    SuckRecord *record = get_moby_suck_cannon_record(m);
    s16 state;
    if (record == 0)
        goto no_record;
    if (m == 0 || m->state == MOBY_FREE || m->state == MOBY_DELETED || record->state == SUCK_NEVER)
        goto cannot;
    qcopy_nc((u8 *)record, muzzle);
    record->cannon = cannon;
    record->pull_pos.f[3] = 1.0f;
    /* KEPT: the numbers of the cases are one less than those of the states */
    state = (s16)(*(u16 *)&record->state - 1);
    switch (state) {
        case SUCK_TURNS - 1:
            if (1.0f <= record->progress) {
                PLAY_SUCK_ANIM(m, record, SUCK_ANIM_RISE, 10)
                *(int *)&record->progress = 0;
                record->state = SUCK_RISES;
                return 1;
            }
            PLAY_SUCK_ANIM(m, record, SUCK_ANIM_TURN, 10)
            return 1;
        case SUCK_RISES - 1:
            if (!(1.0f <= record->progress))
                return 1;
            return 2;
        case SUCK_FLIES_IN - 1:
            break;
        case SUCK_STORED - 1:
            return 3;
        case SUCK_SHOT - 1:
        case SUCK_ROLLS - 1:
        case SUCK_FALLS - 1:
            PLAY_SUCK_ANIM(m, record, SUCK_ANIM_FLY_IN, 10)
            record->state = SUCK_FLIES_IN;
            *(int *)&record->progress = 0;
            m->anim_speed = 1.0f;
            record->start_dist = vec_distance_xy(&m->pos, &cannon->pos);
            break;
        default:
            PLAY_SUCK_ANIM(m, record, SUCK_ANIM_TURN, 10)
            *(int *)&record->progress = 0;
            record->state = SUCK_TURNS;
            return 1;
    }
    return 2;
no_record:
    STUB_printf(suck_cannon_no_record_msg);
cannot:
    return 0;
}

extern Vec4 suck_store_angles SDATA(suck_store_angles); /* three angles */

/* A moby is in the Suck Cannon now: it goes to the muzzle, counts as dead and gets size 0. 0 when it cannot.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002d7f88.c, FUN_L00_002dbb20. */
int store_moby_in_suck_cannon(Moby *m, void *muzzle, Moby *unused_cannon, float unused) {
    SuckRecord *record = get_moby_suck_cannon_record(m);
    Moby *cannon;
    if (record == 0)
        return 0;
    if (CAN_BE_SUCKED(m, record)) {
        qcopy(&m->pos, muzzle);
        copy_moby_rotation_with_offset(record->cannon, m, &suck_store_angles);
        refresh_moby_spatial_bounds_from_basis(m);
        cannon = g_hero.items[0].moby;
        if (cannon != 0 && *(s16 *)&cannon->oclass == MOBY_CLASS_SUCKCANNON) {
            Moby_PlaySound(5, 0, cannon);
        }
        SetDeathBits(m, 0, -1);
        record->state = SUCK_STORED;
        PLAY_SUCK_ANIM_2(m, record, SUCK_ANIM_STORED, 10)
        *(int *)&m->scale = 0;
        return 1;
    }
    return 0;
}

/* The w of a velocity that makes a shot roll from the start. */
#define SUCK_ROLLS_AT_ONCE 1.23456f
#define SHOT_LIFE 300

/* The Suck Cannon fires a moby at `target` (0 none; it aims `aim_height` above its place). 2, or 0 when it cannot. */
int launch_suck_cannon_projectile(Moby *m, float *velocity, Moby *target, float aim_height) {
    SuckRecord *record;
    unsigned char *anims;
    MobyTargetInfo *info;
    short sound;

    record = get_moby_suck_cannon_record(m);
    if (record == 0)
        return 0;
    if (CAN_BE_SUCKED(m, record)) {
        m->visible = 1;
        m->flags &= 0xFFFF & ~(MOBY_HIDDEN | MOBY_NO_UPDATE);
        anims = record->anims;
        if (velocity[3] == SUCK_ROLLS_AT_ONCE) {
            if (m->next_seq != anims[SUCK_ANIM_ROLL]) {
                MobyBlendAnimation(m, anims[SUCK_ANIM_ROLL], 0, scale_ticks(20));
            }
            m->collision_disable = record->shot_collision_disable;
            record->state = SUCK_ROLLS;
        } else {
            if (m->next_seq != anims[SUCK_ANIM_SHOT]) {
                MobyBlendAnimation(m, anims[SUCK_ANIM_SHOT], 0, scale_ticks(0));
            }
            record->state = SUCK_SHOT;
        }
        qcopy(&record->velocity, velocity);
        record->life = scale_ticks(SHOT_LIFE);
        record->target = target;
        if (target) {
            info = get_moby_target_info_lvl(target);
            /* The target can see it coming. */
            if (info)
                info->flags |= MOBY_INFO_MISSILE_COMES;
            qcopy(&record->target_pos, &target->pos);
            record->aim_height = aim_height;
            record->target_pos.f[2] += aim_height;
        }
        /* It starts a step ahead when it is still inside the hero. */
        if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < 1.0f) {
            FastVecAdd(&m->pos, &m->pos, &record->velocity);
        }
        sound = record->fire_sound;
        if (sound >= 0)
            Moby_PlaySound(sound, 0, m);
        return 2;
    }
    return 0;
}

/* The beam lost a moby. It falls, and its slot in the cannon is free again. 1 when it is stored and cannot be let go.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002d7f88.c, FUN_L00_002dbe20. */
int cancel_suck_cannon_suction(Moby *m) {
    SuckRecord *record = get_moby_suck_cannon_record(m);
    int state;
    if (record == 0)
        return 0;
    if (m == 0)
        return 0;
    if (m->state == MOBY_FREE)
        return 0;
    if (m->state == MOBY_DELETED)
        return 0;
    state = record->state;
    if (state == SUCK_NEVER)
        return 0;
    switch (state) {
        case SUCK_FLIES_IN: {
            int slot = record->slot;
            if (slot != -1) {
                Hero *hero = &g_hero;
                hero->suction_mobys[slot] = 0;
                if (hero->suck_cannon_incoming > 0) {
                    hero->suck_cannon_incoming = hero->suck_cannon_incoming - 1;
                }
            }
        }
            /* fall through */
        case SUCK_TURNS:
        case SUCK_RISES: {
            PLAY_SUCK_ANIM_2(m, record, SUCK_ANIM_FALL, 10)
            record->state = SUCK_FALLS;
            return 0;
        }
        case SUCK_STORED:
            return 1;
        case SUCK_FREE:
        case SUCK_SHOT:
        case SUCK_ROLLS:
        case SUCK_FALLS:
        case SUCK_NEVER:
        case SUCK_STATE_9:
        default:
            return 0;
    }
}

extern FlashLight suck_blast_flash;
extern BurstColors suck_blast_colors_a;
extern BurstColors suck_blast_colors_b;

#define NEW_COLOR(color) swap_packed_color_channels(color, GOLD_SUCK_CANNON)

/* A way to any side: some of it along `up`, the rest flat. */
#define FLAT_WAY                                                      \
    *(VecQuad *)random = 0;                                           \
    random[0] = random_float_between(-1.0f, 1.0f);                    \
    random[1] = random_float_between(-1.0f, 1.0f);                    \
    *(VecQuad *)way = *(VecQuad *)random;                             \
    part = FastVecDot(way, up);                                       \
    vec_scale_to_length(along, up, part);                             \
    FastVecSub(way, way, along);                                      \
    vec_scale_to_length(along, up, random_float_between(0.0f, 1.0f)); \
    FastVecAdd(way, way, along);

#define THROW_SPARK(way, time_max, kind)                                                                           \
    {                                                                                                              \
        int time_min = scale_ticks(60);                                                                            \
        SpawnFallingSpark((char *)&m->pos, (char *)way, random_int_between(time_min, scale_ticks(time_max)), kind, \
                          GOLD_SUCK_CANNON);                                                                       \
    }

/* A glow in another colour for the gold Suck Cannon. */
#define GLOW(size, time, red, green, blue, red_value, green_value, alpha)                          \
    red = red_value;                                                                               \
    green = green_value;                                                                           \
    blue = 0;                                                                                      \
    swap_color_channel_words(&red, &green, &blue, GOLD_SUCK_CANNON);                               \
    {                                                                                              \
        float glow_size = scale * size;                                                            \
        spawn_blast_glow(m, &m->pos, rise, glow_size, scale_ticks(time), red, green, blue, alpha); \
    }

/* A moby that the Suck Cannon fired explodes: sparks, flashes of light, and the camera shakes, less from far away. With
   the gold one the blast is twice as big, in other colours, and hits everything within three metres. */
void explode_sucked_moby(Moby *m, SuckRecord *record) {
    FlashLight flash;
    float to_camera[4];
    float rise[4];
    float up[4];
    float along[4];
    float way[4];
    float random[4];
    BurstColors colors_a;
    BurstColors colors_b;
    int glow_red, glow_green, glow_blue;
    int red, green, blue;
    float scale, distance, closer, unused, part;
    int divisor, i, j, count;

    flash = suck_blast_flash;
    *(VecQuad *)up = 0;
    up[2] = g_frame_time + g_frame_time;
    i = 0;
    *(VecQuad *)rise = *(VecQuad *)up;
    *(VecQuad *)up = 0;
    up[2] = 1.0f;
    scale = IntToFloat(GOLD_SUCK_CANNON) + 1.0f;
    divisor = 1;
    if (GOLD_SUCK_CANNON == 0)
        divisor = 2;
    FastVecScale(rise, rise, scale);
    FastVecSub(to_camera, level_camera_pos, &m->pos);
    distance = FastVecLength(to_camera);
    /* Sparks: ten slow ones and four fast ones, half as many without the gold weapon. */
    for (; i < 10 / divisor; i++) {
        FLAT_WAY
        vec_scale_to_length(way, way, scale * random_float_between(3.5f, 6.5f) * g_frame_time);
        FastVecAdd(way, way, rise);
        THROW_SPARK(way, 120, 0)
    }
    for (j = 0; j < 4 / divisor; j++) {
        FLAT_WAY
        vec_scale_to_length(way, way, scale * random_float_between(6.5f, 10.0f) * g_frame_time);
        FastVecAdd(way, way, rise);
        THROW_SPARK(way, 90, 1)
    }
    /* one flies at the camera */
    *(VecQuad *)random = 0;
    random[0] = random_float_between(-1.0f, 1.0f);
    random[1] = random_float_between(-1.0f, 1.0f);
    random[2] = random_float_between(-1.0f, 1.0f);
    *(VecQuad *)way = *(VecQuad *)random;
    to_camera[2] += distance * 0.5f;
    vec_scale_to_length(way, way, distance / 5.0f * g_frame_time);
    vec_scale_to_length(to_camera, to_camera, (distance + distance) * g_frame_time);
    FastVecAdd(way, way, to_camera);
    clamp_vec_length(way, way, g_frame_time * 10.0f);
    THROW_SPARK(way, 90, 1)
    /* Balls of fire: fewer and slower close to the camera. */
    if (distance < 6.0f) {
        count = truncate_float_to_s32(distance) + 1;
    } else {
        count = 4;
    }
    closer = 0.0f;
    if (distance < 7.0f) {
        closer = 7.0f - distance;
    }
    if (count > 0) {
        int bursts = count;
        do {
            float speed = scale * random_float_between(8.0f, 10.0f) * g_frame_time - closer * g_frame_time;
            int color_a, color_b, time_1, time_2;
            float size;
            colors_a = suck_blast_colors_a;
            colors_b = suck_blast_colors_b;
            color_a = NEW_COLOR(colors_a.color[random_integer_below(6)]);
            color_b = NEW_COLOR(colors_b.color[random_integer_below(6)]);
            size = scale * 400000.0f;
            time_1 = random_int_between(scale_ticks(15), scale_ticks(20));
            time_2 = random_int_between(scale_ticks(25), scale_ticks(30));
            spawn_fire_particle(&m->pos, rise, color_a, color_b, size, time_1, time_2, 0, 0, speed);
        } while (--bursts);
    }
    if (distance > 9.0f) {
        float glow_size = scale * 4.0f;
        spawn_blast_glow(m, &m->pos, rise, glow_size, scale_ticks(15), 127, 127, 127, 32);
        glow_red = 127;
        glow_green = 32;
        glow_blue = 0;
        swap_color_channel_words(&glow_red, &glow_green, &glow_blue, GOLD_SUCK_CANNON);
        spawn_blast_glow(m, &m->pos, rise, glow_size, scale_ticks(24), glow_red, glow_green, glow_blue, 32);
    }
    GLOW(4.0f, 20, red, green, blue, 127, 63, 48)
    GLOW(3.5f, 27, red, green, blue, 96, 16, 64)
    GLOW(3.0f, 29, red, green, blue, 32, 0, 32)
    /* The camera shakes for 25 ticks. */
    gCameraLvl.shake[0].amplitude = (distance < 20.0f) ? 0.4f - distance * 0.0175f : 0.050000012f;
    gCameraLvl.shake[0].frames = scale_ticks(25);
    spawn_flash_light(&flash, &m->pos, 0, 0);
    if (GOLD_SUCK_CANNON) {
        count = coll_sphere_mobys(&m->pos, 3.0f, COLL_BOTH_SIDES, m, 0);
        *(VecQuad *)way = *(VecQuad *)&m->pos;
        SendRadialMessageToMobys(m, way, coll_sphere_moby_hits, count, 0, HIT_FROM_HERO, HIT_KIND_BOMB, 1, 2.0f, 1.0f,
                                 1.0f);
    }
}

/* The shot of a moby is over: it can explode, gets its size back, and its class hook says what comes next; without one
   it is gone. */
void end_sucked_moby_shot(Moby *m, SuckRecord *record, int explodes) {
    Matrix44 matrix;
    void (*end)(Moby *);
    if (explodes)
        explode_sucked_moby(m, record);
    m->collision_disable = record->end_collision_disable;
    qzero(&m->rot);
    euler_to_matrix(&matrix, &m->rot);
    copy_matrix3x4(&m->rot_row0, &matrix);
    refresh_moby_spatial_bounds_from_basis(m);
    m->flags &= ~MOBY_NO_BOUNDS;
    m->collision_disable = record->end_collision_disable;
    m->scale = m->pclass->scale;
    record->state = SUCK_FREE;
    end = SUCK_HOOKS(m)->end;
    if (end)
        end(m);
    else
        DeleteMoby(m);
}

extern unsigned char gGoldSuckCannon[]; /* gold_weapon_purchased[ITEM_SUCK_CANNON] */
extern char suckstate_death_obsolete_msg[];

/* The stack of sucked_moby_update: its cases use the same places for other things. */
typedef union SuckWork {
    Vec4A v[15];
    long long first;
    struct {
        Vec4A pad;
        HitInfo hit;
    } shot;
} SuckWork;

#define HIT_FROM_SHOT \
    (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_FROM_SUCK_CANNON) /* HitInfo.flags of a moby that the cannon fired */
#define CLASS_OF(moby) ((moby)->pclass)
#define SHOT_TURN (g_frame_time_sq * 90.0f)
#define END_SHOT(explodes)                         \
    {                                              \
        end_sucked_moby_shot(m, record, explodes); \
        return 0;                                  \
    }
#define PLAY_HIT_SOUND          \
    if (record->hit_sound >= 0) \
        Moby_PlaySound(record->hit_sound, 0, m);

/* A frame of a moby that the Suck Cannon has or had (SuckState). In the beam it turns its back to the cannon, rises,
   and flies in faster and faster, around the hero when it has to, while it gets smaller and turns the way the cannon
   does. Fired, it flies at its target, bounces off the ground and rolls, and explodes at a wall, after its time, or
   when it is too slow or too far away; with the gold cannon also when it hits a creature. A moby that was let go falls.
   1 when that one is on the ground, so that it can go on with its own life. */
int CarriedMobyUpdate(Moby *m, void *knock) {
    SuckWork work;
    SuckRecord *record;

    if (m == 0 || m->state == MOBY_FREE || m->state == MOBY_DELETED)
        return 0;
    record = get_moby_suck_cannon_record(m);
    if (record != 0) {
        *(Vec4A *)&record->old_pos = *(Vec4A *)&m->pos;
        /* KEPT: the numbers of the cases are one less than those of the states */
        switch ((short)(record->state - 1)) {
            case SUCK_TURNS - 1: {
                float yaw, max_off;
                max_off = 0.01f;
                yaw = FastAddRots(fast_atan2(record->pull_pos.f[0] - m->pos.x, record->pull_pos.f[1] - m->pos.y),
                                  DEG(180));
                MobySpringTurn(m, yaw, &((Knockback *)knock)->turn_velocity, g_frame_scale_sq * 0.19634955f,
                               g_frame_scale_sq * 0.19634955f, frame_scale * 0.3927f);
                if (FastSubRots(yaw, max_off) < m->rot.z && m->rot.z < FastAddRots(yaw, max_off)) {
                    record->state = SUCK_RISES;
                    record->progress = 0.0f;
                }
                clear_vector(&record->velocity);
                break;
            }
            case SUCK_RISES - 1:
                m->anim_speed = record->progress + 1.0f;
                record->progress = record->progress + 1.0f / IntToFloat(scale_ticks(1));
                if (1.0f < record->progress)
                    record->progress = 1.0f;
                m->pos.z += record->progress / 100.0f * frame_scale;
                extract_matrix_rotation_quaternion(&record->start_turn, &m->rot_row0);
                clear_vector(&record->velocity);
                break;
            case SUCK_FLIES_IN - 1: {
                float one, distance, half;
                m->visible = 1;
                m->flags &= 0xFFFF & ~MOBY_HIDDEN;
                one = 1.0f;
                if (record->progress < one) {
                    record->progress = record->progress + one / IntToFloat(scale_ticks(30));
                    /* For half a second it turns from how it was to how the cannon holds it. */
                    work.first = 0;
                    work.v[0].x = -DEG(90);
                    work.v[0].z = -DEG(90);
                    euler_to_matrix(&work.v[11], &work.v[0]);
                    copy_matrix_rotation(&work.v[3], &record->cannon->rot_row0);
                    multiply_matrix(&work.v[7], &work.v[3], &work.v[11]);
                    matrix_to_quaternion(&work.v[1], &work.v[7]);
                    quaternion_nlerp(&work.v[2], &record->start_turn, &work.v[1], record->progress);
                    quaternion_to_matrix(&work.v[2], &work.v[3]);
                    copy_matrix3x4(&m->rot_row0, &work.v[3]);
                    m->flags = (m->flags | MOBY_NO_BOUNDS) & (0xFFFF & ~MOBY_MIRRORED);
                } else {
                    record->progress = one;
                }
                moby_point_position(record->cannon, 0, &work.v[0]);
                half = 0.5f;
                distance = vec_distance_xy(&m->pos, &work.v[0]);
                m->scale = CLASS_OF(m)->scale * (distance / (record->start_dist + record->start_dist) + half);
                /* It flies faster and faster, and gets smaller, down to half its size. */
                record->pull_speed = record->pull_speed + g_frame_scale_sq * 0.11f;
                if (frame_scale * 0.75f < record->pull_speed)
                    record->pull_speed = frame_scale * 0.75f;
                if (distance < record->pull_speed * 70.0f) {
                    MobyBlendAnimation(record->cannon, CANNON_ANIM_SWALLOW, 0, scale_ticks(2));
                }
                /* Close: the item cannot be changed, and nothing touches the moby any more. */
                if (distance < 3.0f) {
                    hero_gadget_switch_lock[0] = HERO_SWITCH_LOCKED;
                    m->collision = 0;
                }
                if (distance < record->pull_speed) {
                    /* It is in. */
                    g_hero.suck_cannon_incoming--;
                    g_hero.sucked_moby_count++;
                    store_sucked_moby(m, &work.v[0]);
                    g_hero.suction_mobys[record->slot]->flags &= 0xFFFF & ~MOBY_IS_TARGET;
                } else {
                    /* v[2]: where it is, seen from the cannon. Behind it, it first flies to a side. */
                    matrix_from_basis_rows(&work.v[5], hero_basis);
                    FastVecSub(&work.v[2], &m->pos, &work.v[0]);
                    transform_vector(&work.v[2], &work.v[2], &work.v[5]);
                    if (work.v[2].x < 0.0f) {
                        if (0.0f < work.v[2].y) {
                            work.v[3].y = (-work.v[2].x < 2.0f) ? -work.v[2].x : 2.0f;
                        } else {
                            work.v[3].y = (-2.0f < work.v[2].x) ? work.v[2].x : -2.0f;
                        }
                        work.v[3].x = -work.v[2].x * 0.5f;
                    } else {
                        work.v[3].y = work.v[2].y * half;
                        work.v[3].x = (absolute_float(work.v[2].y) < 2.0f) ? absolute_float(work.v[2].y) : 2.0f;
                    }
                    work.v[3].z = 0.0f;
                    transform_vector_by_basis(&work.v[3], &work.v[3], hero_basis);
                    work.v[3].z = 0.0f;
                    qcopy(&work.v[4], &work.v[0]);
                    FastVecAdd(&work.v[0], &work.v[0], &work.v[3]);
                    Profile_Mark(&work.v[4], &work.v[0]);
                    FastVecSub(&work.v[1], &work.v[0], &m->pos);
                    vec_scale_to_length(&work.v[1], &work.v[1], record->pull_speed);
                    FastVecAdd(&m->pos, &m->pos, &work.v[1]);
                    refresh_moby_spatial_bounds_from_basis(m);
                }
                break;
            }
            case SUCK_STORED - 1:
                m->flags = (m->flags | MOBY_HIDDEN | MOBY_NO_UPDATE) & (0xFFFF & ~MOBY_NO_BOUNDS);
                m->visible = 0;
                m->collision = 0;
                if (ANIM_ENDED(m)) {
                    PLAY_SUCK_ANIM_2(m, record, SUCK_ANIM_STORED, 3)
                    m->scale = CLASS_OF(m)->scale * 0.3f;
                    qzero(&m->rot);
                }
                break;
            case SUCK_SHOT - 1:
            case SUCK_ROLLS - 1: {
                float angle, one;
                int hit, hit_type;
                m->visible = 1;
                m->flags &= 0xFFFF & ~MOBY_HIDDEN;
                /* It fell out of the level. */
                if (m->pos.z < 2.0f)
                    END_SHOT(0)
                work.v[0] = *(Vec4A *)&record->velocity;
                m->scale = m->scale + CLASS_OF(m)->scale * (record->growth * frame_scale);
                /* It gets its size back in flight, but no more. */
                if (CLASS_OF(m)->scale < m->scale)
                    m->scale = CLASS_OF(m)->scale;
                if (record->target != 0 && record->target->state != MOBY_FREE &&
                    record->target->state != MOBY_DELETED) {
                    int life = scale_ticks(SHOT_LIFE);
                    if (record->life < life - scale_ticks(5)) {
                        /* Aims ahead: it solves where target and shot meet when both go on straight. */
                        float speed, a, b, root, time_1, time_2, time;
                        qcopy(&work.v[3], &record->target->pos);
                        work.v[3].z = work.v[3].z + record->aim_height;
                        FastVecSub(&work.v[2], &work.v[3], &record->target_pos);
                        FastVecSub(&work.v[1], &work.v[3], &m->pos);
                        qcopy(&record->target_pos, &work.v[3]);
                        speed = FastVecLength(&record->velocity);
                        a = speed * speed - lensq_cc2e8(&work.v[2]);
                        b = (work.v[2].x * work.v[1].x + work.v[2].y * work.v[1].y + work.v[2].z * work.v[1].z) * -2.0f;
                        root = square_root(b * b - a * 4.0f * -lensq_cc2e8(&work.v[1]));
                        time_1 = (-b + root) / (2.0f * a);
                        time_2 = (-b - root) / (2.0f * a);
                        if (0.0f < time_1 && 0.0f < time_2) {
                            time = (time_2 < time_1) ? time_1 : time_2;
                        } else if (0.0f < time_1) {
                            time = time_1;
                        } else if (0.0f < time_2) {
                            time = time_2;
                        } else {
                            time = -1.0f;
                        }
                        if (0.0f < time) {
                            /* Turn to that place by a part of the way, and keep the speed. */
                            FastVecScale(&work.v[4], &work.v[2], time);
                            FastVecAdd(&work.v[4], &work.v[4], &work.v[1]);
                            vec_scale_to_length(&work.v[4], &work.v[4], SHOT_TURN);
                            FastVecAdd(&record->velocity, &record->velocity, &work.v[4]);
                            vec_scale_to_length(&record->velocity, &record->velocity, speed);
                        } else {
                            vec_scale_to_length(&work.v[1], &work.v[1], SHOT_TURN);
                            FastVecAdd(&record->velocity, &record->velocity, &work.v[1]);
                            vec_scale_to_length(&record->velocity, &record->velocity, speed);
                        }
                    }
                }
                one = 1.0f;
                FastVecAdd(&m->pos, &m->pos, &record->velocity);
                /* What it touches gets 2 damage. The hero does not stop it. */
                make_hit_descriptor(&work.v[1], m, HIT_FROM_SHOT, 2.0f, &record->velocity);
                vec_set_length_xy(&work.v[1], &work.v[1], one);
                work.shot.hit.push.f[3] = HIT_PUSH_MARK;
                work.shot.hit.kind = HIT_KIND_SHOT;
                work.shot.hit.strength = 3;
                work.shot.hit.source_class = MOBY_CLASS_SUCKCANNON;
                work.shot.hit.push.f[2] = one;
                hit = coll_sphere_mobys(&m->pos, record->radius, COLL_NO_LEVEL, m, &work.v[1]);
                hit |= coll_sphere(&m->pos, record->radius, 0, m);
                if (hit != 0) {
                    qcopy_nc(&m->pos, &coll_hit_result.pushed);
                    FastVecSub(&record->way_to_touched, &coll_hit_result.point, &m->pos);
                }
                if (HIT_MOBY != 0 && HIT_MOBY->oclass == MOBY_CLASS_RATCHET)
                    hit = 0;
                if (record->state == SUCK_ROLLS) {
                    /* it turns as far as a ball of its size rolls */
                    m->flags &= 0xFFFF & ~MOBY_MIRRORED;
                    m->collision = CLASS_OF(m)->collision;
                    m->flags |= MOBY_NO_BOUNDS;
                    record->way_to_touched.f[2] = one;
                    record->way_to_touched.f[0] = 0.0f;
                    record->way_to_touched.f[1] = 0.0f;
                    record->way_to_touched.f[3] = 0.01f;
                    angle = FastVecLength(&work.v[0]) / record->radius;
                    extract_matrix_rotation_quaternion(&work.v[1], &m->rot_row0);
                    vec_scale_to_length(&record->way_to_touched, &record->way_to_touched, one);
                    normalize_angle(angle);
                    vec_scale_to_length(&work.v[4], &record->velocity, -1.0f);
                    FastVecCross(&work.v[3], &work.v[4], &record->way_to_touched);
                    vec_scale_to_length(&work.v[3], &work.v[3], one);
                    build_quaternion_from_axis_angle(&work.v[2], &work.v[3], angle);
                    multiply_quaternions(&work.v[5], &work.v[1], &work.v[2]);
                    quaternion_to_matrix(&work.v[5], &work.v[6]);
                    vec_scale_to_length(&m->rot_row0, &work.v[6], one);
                    vec_scale_to_length(&m->rot_row1, &work.v[7], one);
                    vec_scale_to_length(&m->rot_row2, &work.v[8], one);
                }
                if (hit != 0) {
                    hit_type = 0;
                    if (HIT_MOBY != 0 && CLASS_OF(HIT_MOBY) != 0) {
                        hit_type = CLASS_OF(HIT_MOBY)->type;
                    }
                    /* From now on it rolls. A slope of more than 50 degrees ends the shot; off flatter ground it
                       bounces. */
                    vec_scale_to_length(&coll_hit_result.normal, &coll_hit_result.normal, 1.0f);
                    PLAY_SUCK_ANIM_2(m, record, SUCK_ANIM_ROLL, 20)
                    m->collision_disable = record->shot_collision_disable;
                    record->state = SUCK_ROLLS;
                    if (DEG(50) < fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(&coll_hit_result.normal))) {
                        PLAY_HIT_SOUND
                        END_SHOT(1)
                    }
                    /* (BUG: no return as in END_SHOT, so the rest still runs for the ended shot.) */
                    if (gGoldSuckCannon[0] != 0 && hit_type >= MOBY_TYPE_CREATURE) {
                        PLAY_HIT_SOUND
                        end_sucked_moby_shot(m, record, 1);
                    }
                    qzero(&work.v[1]);
                    work.v[1].z = coll_hit_result.normal.f[2];
                    reflect_vector(&record->velocity, &record->velocity, &work.v[1]);
                }
                if (fast_dec_timer(&record->life) != 0)
                    END_SHOT(1)
                if (60.0f < vec_distance_xy(&m->pos, hero_pos))
                    END_SHOT(1)
                if (FastVecLength(&record->velocity) < frame_scale * 0.01f)
                    END_SHOT(1)
                record->velocity.f[2] = record->velocity.f[2] - g_frame_scale_sq * 0.00925f;
                spawn_sinking_dust_particle(&m->pos, &m->rot_row0);
                break;
            }
            case SUCK_FALLS - 1: {
                int is_down;
                m->visible = 1;
                m->flags &= 0xFFFF & ~MOBY_HIDDEN;
                record->velocity.f[2] = record->velocity.f[2] - g_frame_scale_sq * 0.013f;
                if (m->pos.z < 2.0f)
                    END_SHOT(1)
                is_down = move_moby_with_collision_integer_radius(
                    m, &record->velocity, 0.8f, truncate_float_to_s32(record->fall_radius * 1024.0f), 0.0f, 0);
                m->rot.x = m->rot.x / 1.5f;
                m->rot.y = m->rot.y / 1.5f;
                if (is_down != 0) {
                    m->rot.x = 0.0f;
                    m->rot.y = 0.0f;
                    m->anim_speed = 1.0f;
                    return 1;
                }
                if (ANIM_ENDED(m)) {
                    m->anim_speed = record->fall_anim_speed;
                }
                break;
            }
            case SUCK_NEVER - 1:
                STUB_printf(suckstate_death_obsolete_msg);
                break;
        }
    }
    if (m->flags & MOBY_NO_BOUNDS)
        refresh_moby_spatial_bounds_from_basis(m);
    /* the beam is no longer on it: let go. (BUG: `record` can be 0 here.) */
    if (record->state < SUCK_STORED) {
        if (record->pull_pos.f[3] <= 0.0f) {
            if (SUCK_HOOKS(m)->cancel != 0)
                SUCK_HOOKS(m)->cancel(m);
        }
        record->pull_pos.f[3] = record->pull_pos.f[3] - 1.0f;
    }
    return 0;
}

/* ---- Suck Cannon: its beam ---- */

#define SUCK_BEAM_POINTS 10
#define SUCK_BEAM_CORNERS 20
#define SUCK_BEAM_SPARKS 200
#define SUCK_BEAM_TEXTURE 21

/* The beam is a rope of ten points that hangs on the muzzle; each point has a ring of 20 corners. KEPT: as bytes, and
   with a second symbol for the point before, as in points_prev[i] == points[i - 1]. */
extern char suck_beam_points[];
extern char suck_beam_points_prev[];
extern char suck_beam_ring_vertices[];
extern char suck_beam_ring_vertices_prev[];
#define POINT(i) (suck_beam_points + (i) * 16)
#define POINT_BEFORE(i) (suck_beam_points_prev + (i) * 16)
#define CORNER(i, corner) (suck_beam_ring_vertices + ((corner) * 16 + (i) * (SUCK_BEAM_CORNERS * 16)))
#define CORNER_BEFORE(i, corner) (suck_beam_ring_vertices_prev + ((corner) * 16 + (i) * (SUCK_BEAM_CORNERS * 16)))
extern short suck_beam_segment_alpha[]; /* can be over 64, but is drawn with 0 to 64 */
extern Vec4 suck_beam_circle[]; /* the corners of a ring, one metre from the middle */
extern float suck_beam_turn_speeds[];
extern SuctionSpark suck_beam_particles[];
extern float suck_beam_u SDATA(suck_beam_u); /* its texture moves along the beam and around it */
extern float suck_beam_v SDATA(suck_beam_v);
extern float suck_beam_scroll_speed SDATA(suck_beam_scroll_speed);
extern int suck_beam_clear_particles SDATA(suck_beam_clear_particles);
extern int suck_beam_rebuild SDATA(suck_beam_rebuild); /* the next frame with the beam makes it new */
extern float suck_beam_segment_length MACRO_ADDR;
/* The beam sways: the way at its start goes from one offset to the other in a second, then to a new one. */
extern char suck_beam_wobble_from[] MACRO_ADDR;
extern char suck_beam_wobble_to[] MACRO_ADDR;
extern float suck_beam_wobble_angle MACRO_ADDR;
extern int suck_beam_wobble_frames SDATA(suck_beam_wobble_frames);
extern float suck_beam_wave SDATA(suck_beam_wave); /* its rings get wider and narrower */
#define SUCK_BEAM_WAVE suck_beam_wave
extern char level_coll_hit_point[];

#define SCROLL(place, speed) \
    place = place + speed;   \
    if (place > 7.0f)        \
        place -= 7.0f;

/* Draws the beam: the sides of its rings that face the camera. It is half as strong at the first ring and fades to
   nothing at the last. */
void suck_beam_draw_mesh(void) {
    WorldQuad quad;
    float edge_a[4];
    float edge_b[4];
    float normal[4];
    float to_quad[4];
    float u, next_u, last_u, v, next_v, dot;
    float step;
    short *end_alpha;
    int i, corner, end, alpha;
    unsigned short start_alpha;
    quad.tex0 = GetEffectTex(SUCK_BEAM_TEXTURE);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    u = suck_beam_u;
    suck_beam_u = u + 0.001f;
    if (suck_beam_u > 7.0f)
        suck_beam_u -= 7.0f;
    step = 0.3f;
    u += step;
    for (i = 1; i < SUCK_BEAM_POINTS; i++) {
        v = suck_beam_v;
        suck_beam_v = v + suck_beam_scroll_speed;
        if (suck_beam_v > 7.0f)
            suck_beam_v -= 7.0f;
        next_u = u + step;
        for (corner = 0; corner < SUCK_BEAM_CORNERS; corner++) {
            qcopy(quad.corner[0], CORNER(i, corner));
            qcopy(quad.corner[1], CORNER(i, (corner + 1) % SUCK_BEAM_CORNERS));
            qcopy(quad.corner[2], CORNER_BEFORE(i, corner));
            qcopy(quad.corner[3], CORNER_BEFORE(i, (corner + 1) % SUCK_BEAM_CORNERS));
            FastVecSub(edge_a, quad.corner[0], quad.corner[1]);
            FastVecSub(edge_b, quad.corner[2], quad.corner[1]);
            FastVecCross(normal, edge_b, edge_a);
            FastVecSub(to_quad, quad.corner[1], level_camera_pos);
            /* Only the sides that face the camera. */
            dot = FastVecDot(normal, to_quad);
            if (0.0f <= dot) {
                v += 0.05f;
            } else {
                next_v = v + 0.05f;
                last_u = u - step;
                start_alpha = suck_beam_segment_alpha[i - 1];
                end_alpha = &suck_beam_segment_alpha[i];
                alpha = *end_alpha;
                for (end = 0; end < 2; end++) {
                    if (alpha < 0)
                        alpha = 0;
                    if (alpha > 64)
                        alpha = 64;
                    alpha = (alpha << 24) | 0x404040;
                    quad.color[end * 2] = alpha;
                    quad.color[end * 2 + 1] = alpha;
                    alpha = (short)start_alpha;
                }
                /* The first ring is half as strong, the last one not visible. */
                if (i == 1) {
                    quad.color[3] = 0x20404040;
                    quad.color[2] = 0x20404040;
                } else if (i == SUCK_BEAM_POINTS - 1) {
                    quad.color[1] = 0x404040;
                    quad.color[0] = 0x404040;
                }
                quad.uv[0][0] = u;
                quad.uv[0][1] = v;
                quad.uv[1][0] = u;
                quad.uv[1][1] = next_v;
                quad.uv[2][0] = last_u;
                quad.uv[2][1] = v;
                quad.uv[3][0] = last_u;
                quad.uv[3][1] = next_v;
                v = next_v;
                draw_world_quad(&quad, 0, 0);
            }
        }
        u = next_u;
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

/* The next beam starts as a new one, with no sparks. */
void suck_reset(Moby *unused) {
    suck_beam_rebuild = 1;
    suck_beam_clear_particles = 1;
    suck_beam_segment_alpha[0] = 0;
}

/* Makes the beam new when suck_beam_rebuild is set: straight on from the muzzle, and not to be seen yet. */
void suck_beam_build(Moby *cannon, char *muzzle) {
    struct {
        Vec4 way, side, up; /* of the camera in first person, else of the cannon or the hero */
        Vec4 step;
        Vec4 up_step;
        Vec4 offset;
        Vec4 axis;
    } work;
    Vec4 *up;
    int i, state, j;
    if (suck_beam_rebuild == 0)
        return;
    suck_beam_segment_length = 1.7f;
    suck_beam_rebuild = 0;
    state = g_hero.state.current;
    if ((state == HERO_STATE_LOOK_WITH_WEAPON || state == HERO_STATE_LOOK) && (g_hero.moby->flags & MOBY_HIDDEN)) {
        qcopy(&work.way, level_camera_matrix);
        qcopy(&work.side, level_camera_matrix + 16);
        qcopy(&work.up, level_camera_matrix + 32);
        up = &work.up;
    } else {
        if (g_hero.item_near_wall == 1) {
            FastVecScale(&work.way, &cannon->rot_row1, -1.0f);
            qcopy(&work.side, &cannon->rot_row0);
            qcopy(&work.up, &cannon->rot_row2);
            up = &work.up;
        } else {
            qcopy(&work.way, &g_hero.basis[0]);
            qcopy(&work.side, &g_hero.basis[1]);
            qcopy(&work.up, &g_hero.basis[2]);
            up = &work.up;
        }
    }
    vec_scale_to_length(&work.step, &work.way, suck_beam_segment_length);
    vec_scale_to_length(&work.up_step, up, 1.0f);
    qcopy(suck_beam_points, muzzle);
    suck_beam_segment_alpha[0] = 0;
    for (i = 1; i < SUCK_BEAM_POINTS; i++) {
        FastVecAdd(POINT(i), POINT_BEFORE(i), &work.step);
        suck_beam_segment_alpha[i] = 0;
    }
    clear_vector(suck_beam_wobble_from);
    work.offset.q = 0;
    work.axis.q = 0;
    work.offset.f[2] = 0.1f;
    work.offset.f[3] = 1.0f;
    work.axis.f[0] = 1.0f;
    work.axis.f[3] = 1.0f;
    {
        float angle = random_angle_radians();
        rotate_vector_around_axis(suck_beam_wobble_to, &work.offset, &work.axis, angle);
        suck_beam_wobble_angle = angle;
    }
    suck_beam_scroll_speed = 0.006f;
    suck_beam_wobble_frames = 0;
    suck_beam_wave = 0.0f;
    if (suck_beam_clear_particles != 0) {
        suck_beam_clear_particles = 0;
        for (j = SUCK_BEAM_SPARKS - 1; j >= 0; j--)
            suck_beam_particles[j].part = 0;
    }
}

#define SPARK suck_beam_particles[i]
/* The corner that it is at, of the ring at its point and of the one before. */
#define SPARK_CORNER ((char *)((Vec4 *)suck_beam_ring_vertices) + SPARK.point * (SUCK_BEAM_CORNERS * 16) + corner * 16)
#define SPARK_CORNER_BEFORE \
    ((char *)((Vec4 *)suck_beam_ring_vertices_prev) + SPARK.point * (SUCK_BEAM_CORNERS * 16) + corner * 16)

/* Lengths of the beam: a bend of more than this many degrees, or a step of more metres, is cut off. */
#define SUCK_BEAM_MAX_BEND DEG(18)
#define SUCK_BEAM_MAX_STEP 2.0f

/* A frame of the beam of the Suck Cannon. Its first point is at the muzzle; every other one swings softly behind the
   one before, as a rope would. Behind a wall it fades. Sparks fly in from the last point that can be seen, around the
   beam, and are sucked into the muzzle at the end. */
void suck_beam_update(Moby *cannon, void *muzzle) {
    Vec4 step, up, look[3], beam_end, sway_a, sway_b, axis, before, wanted, frame[3], work, motion, full_step, way,
        around, side, rest, corner_pos, unused_a, unused_b;
    Vec4 *forward;
    int i, corner, count, point, next_ring;
    float part, angle, turn, off, dot, length, amount, size;
    struct PartBase *spark;
    Vec4 *here, *previous, *source;

    suck_beam_build(cannon, muzzle);
    /* Which way the beam goes: as the camera in first person, as the weapon at a wall, else as the hero. */
    if ((g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON || g_hero.state.current == HERO_STATE_LOOK) &&
        (g_hero.moby->flags & MOBY_HIDDEN)) {
        qcopy(&look[0], level_camera_matrix);
        qcopy(&look[1], level_camera_matrix + 16);
        qcopy(&look[2], level_camera_matrix + 32);
        forward = &look[0];
    } else if (g_hero.item_near_wall == 1) {
        FastVecScale(&look[0], &cannon->rot_row1, -1.0f);
        {
            Moby *m = cannon;
            qcopy_nc(&look[1], &m->rot_row0);
            qcopy_nc(&look[2], &m->rot_row2);
        }
        forward = &look[0];
    } else {
        qcopy(&look[0], &g_hero.basis[0]);
        qcopy(&look[1], &g_hero.basis[1]);
        qcopy(&look[2], &g_hero.basis[2]);
        forward = &look[0];
    }
    vec_scale_to_length(&step, forward, suck_beam_segment_length);
    vec_scale_to_length(&up, &look[2], 1.0f);
    qcopy(suck_beam_points, muzzle);
    /* what is behind a wall fades; the rest gets brighter, first at the muzzle */
    vec_scale_to_length(&beam_end, forward, suck_beam_segment_length * 10.0f);
    FastVecAdd(&beam_end, &beam_end, muzzle);
    if (coll_line(muzzle, &beam_end, COLL_MOVES | COLL_BOTH_SIDES, g_hero.moby, 0)) {
        int seen, i, k;
        seen = truncate_float_to_s32(vec_distance_xy(level_coll_hit_point, muzzle) / suck_beam_segment_length);
        for (i = seen; i < SUCK_BEAM_POINTS; i++) {
            if (suck_beam_segment_alpha[i] > 64)
                suck_beam_segment_alpha[i] = 64;
            suck_beam_segment_alpha[i] = (u16)suck_beam_segment_alpha[i] - 4;
            if (suck_beam_segment_alpha[i] < 0)
                suck_beam_segment_alpha[i] = 0;
        }
        for (k = seen - 1; k >= 0; k--)
            suck_beam_segment_alpha[k] = suck_beam_segment_alpha[k + 1] + 32;
    } else {
        int i;
        suck_beam_segment_alpha[0] = (u16)suck_beam_segment_alpha[0] + 4;
        for (i = 1; i < SUCK_BEAM_POINTS; i++)
            suck_beam_segment_alpha[i] = suck_beam_segment_alpha[i - 1] - 32;
    }
    /* the way at the muzzle sways */
    transform_vector_by_basis(&sway_a, &(*(Vec4 *)suck_beam_wobble_from), forward);
    FastVecAdd(&sway_a, &sway_a, &step);
    transform_vector_by_basis(&sway_b, &(*(Vec4 *)suck_beam_wobble_to), forward);
    FastVecAdd(&sway_b, &sway_b, &step);
    part = (float)suck_beam_wobble_frames / IntToFloat(scale_ticks(60));
    suck_beam_wobble_frames++;
    step.f[0] = sway_a.f[0] + (sway_b.f[0] - sway_a.f[0]) * part;
    step.f[1] = sway_a.f[1] + (sway_b.f[1] - sway_a.f[1]) * part;
    step.f[2] = sway_a.f[2] + (sway_b.f[2] - sway_a.f[2]) * part;
    /* A second is over: choose the next offset, on another side. */
    if (suck_beam_wobble_frames >= scale_ticks(60)) {
        qcopy(&(*(Vec4 *)suck_beam_wobble_from), &(*(Vec4 *)suck_beam_wobble_to));
        vec_scale_to_length(&axis, forward, suck_beam_segment_length);
        before.q = 0;
        wanted.q = 0;
        before.f[2] = 0.1f;
        before.f[3] = 1.0f;
        wanted.f[0] = 1.0f;
        wanted.f[3] = 1.0f;
        angle = FastAddRots(suck_beam_wobble_angle, random_float_between(45.0f, 315.0f) * DEG_TO_RAD);
        rotate_vector_around_axis(&(*(Vec4 *)suck_beam_wobble_to), &before, &wanted, angle);
        suck_beam_wobble_angle = angle;
        suck_beam_wobble_frames = 0;
    }
    /* The ring at the muzzle. */
    SUCK_BEAM_WAVE = FastAddRots(SUCK_BEAM_WAVE, 0.1f);
    qcopy(&axis, &look[2]);
    qcopy(&frame[2], &axis);
    FastVecCross(&frame[1], &step, &frame[2]);
    vec_scale_to_length(&frame[1], &frame[1], 1.0f);
    FastVecCross(&frame[0], &frame[2], &frame[1]);
    {
        int k;
        for (k = 0; k < SUCK_BEAM_CORNERS; k++) {
            FastVecScale(&before, &suck_beam_circle[k], 0.1f);
            transform_vector_by_basis(&before, &before, frame);
            FastVecAdd(&((Vec4 *)suck_beam_ring_vertices)[k], suck_beam_points, &before);
        }
    }
    {
        int i;
        for (i = 1; i < SUCK_BEAM_POINTS; i++) {
            /* turns the piece that ends here softly to the way of the piece before */
            here = (Vec4 *)POINT(i);
            previous = (Vec4 *)POINT_BEFORE(i);
            FastVecSub(&before, here, previous);
            qcopy(&wanted, &step);
            FastVecCross(&work, &wanted, &before);
            dot = FastVecDot(&before, &wanted);
            {
                float target = DEG(90) - FastArcSin(dot / (FastVecLength(&before) * suck_beam_segment_length));
                turn = camera_smooth_angle(&suck_beam_turn_speeds[i], 0.0f, target, 0.06f, 0.2f, 0.0f);
                off = FastSubRots(target, turn);
            }
            if (absolute_float(off) > SUCK_BEAM_MAX_BEND)
                turn = FastAddRots(turn, FastSubRots(off, SUCK_BEAM_MAX_BEND));
            rotate_vector_around_axis(&motion, &before, &work, turn);
            vec_scale_to_length(&full_step, &motion, suck_beam_segment_length);
            lerp_vector(&motion, &motion, &full_step, 1.0f);
            {
                float motion_length = FastVecLength(&motion);
                if (motion_length > SUCK_BEAM_MAX_STEP)
                    FastVecScale(&motion, &motion, SUCK_BEAM_MAX_STEP / motion_length);
            }
            /* The end of the rope keeps more of its old direction. */
            if (i >= 6)
                lerp_vector(&motion, &motion, &before, (float)i / IntToFloat(SUCK_BEAM_POINTS) + 0.0f);
            FastVecAdd(here, previous, &motion);
            /* the ring at this point, wider than the one before */
            qcopy_nc(&way, &step);
            qcopy_nc(&rest, &axis);
            vec_scale_to_length(&around, &way, 1.0f);
            FastVecCross(&side, &around, &rest);
            vec_scale_to_length(&side, &side, 1.0f);
            FastVecCross(&rest, &side, &around);
            qcopy(&axis, &rest);
            {
                int j;
                for (j = 0; j < SUCK_BEAM_CORNERS; j++) {
                    angle = (float)i * 0.3f + 0.1f;
                    angle += FastSin(FastAddRots(SUCK_BEAM_WAVE + (float)i * 0.7f, 0.0f)) * 0.1f;
                    FastVecScale(&corner_pos, &suck_beam_circle[j], angle);
                    transform_vector_by_basis(&corner_pos, &corner_pos, &around);
                    FastVecAdd(&((Vec4(*)[SUCK_BEAM_CORNERS])suck_beam_ring_vertices)[i][j], POINT(i), &corner_pos);
                }
            }
            vec_scale_to_length(&step, &motion, suck_beam_segment_length);
        }
    }
    add_late_draw_callback(suck_beam_draw_mesh, (int)cannon);
    {
        int new_sparks, flashes;
        new_sparks = 0;
        flashes = 0;
        /* The sparks: at most five new ones a frame. */
        for (i = 0; i < SUCK_BEAM_SPARKS; i++) {
            if (!SPARK.part && new_sparks < 5) {
                for (point = SUCK_BEAM_POINTS - 1; point >= 0 && suck_beam_segment_alpha[point] < 64; point--)
                    ;
                if (point > 0) {
                    if (point >= 2 && flashes < 2) {
                        /* one that flies off the beam anywhere */
                        {
                            int k = random_integer_below(SUCK_BEAM_CORNERS);
                            Vec4 *ring;
                            amount = random_float_between(0.2f, 1.0f);
                            ring = (Vec4 *)suck_beam_ring_vertices + k;
                            lerp_vector(&before, ring, ring + point * SUCK_BEAM_CORNERS, amount);
                        }
                        lerp_vector(&work, suck_beam_points, POINT(point), amount);
                        size = random_float_between(60000.0f, 180000.0f);
                        spark = spawn_drifting_glow_particle(&before, 0.0f, 1.0f, 1.03f, random_integer_below(5) + 1,
                                                             &wanted, size, 0x404040);
                        if (spark) {
                            DriftingGlowData *data = (DriftingGlowData *)spark->data;
                            FastVecSub(&motion, &before, &work);
                            flashes++;
                            vec_scale_to_length(&data->vel, &motion, 0.01f);
                            data->vel.f[2] += 0.02f;
                        }
                    }
                    qcopy(&before, POINT(point));
                    clear_vector(&wanted);
                    size = random_float_between(60000.0f, 180000.0f);
                    {
                        struct PartBase *inner =
                            spawn_drifting_glow_particle(&before, 0.0f, 1.0f, 1.0f, 6, &wanted, size, 0x7F404040);
                        SPARK.part = inner;
                        if (inner) {
                            DriftingGlowData *data = (DriftingGlowData *)inner->data;
                            inner->timer = 200;
                            /* so its brightness goes with PartBase.timer, which is set each frame below */
                            data->state = GLOW_FADES_OUT_FROM_MAX;
                            new_sparks++;
                            data->max_alpha = 127;
                            data->max_timer = 200;
                        }
                    }
                    SPARK.point = point;
                    SPARK.way = 0;
                    SPARK.turn = 0;
                    SPARK.corner = random_integer_below(SUCK_BEAM_CORNERS);
                    SPARK.turn_speed = random_float_between(0.1f, 0.8f);
                    SPARK.speed = random_float_between(0.1f, 0.4f);
                }
            }
            if (SPARK.part) {

                FastVecSub(&before, POINT_BEFORE(SPARK.point), POINT(SPARK.point));
                /* Along the beam: to the next point when this piece is over, and gone at the muzzle. */
                length = FastVecLength(&before);
                SPARK.way += SPARK.speed;
                SPARK.part->timer = 200;
                if (length < SPARK.way) {
                    SPARK.point = (u16)SPARK.point - 1;
                    if (SPARK.point <= 0) {
                        KillPart(SPARK.part);
                        SPARK.part = 0;
                    } else {
                        SPARK.way -= length;
                        FastVecSub(&before, POINT_BEFORE(SPARK.point), POINT(SPARK.point));
                        length = FastVecLength(&before);
                    }
                }
                if (SPARK.part) {

                    amount = SPARK.way / length;
                    /* It fades in the last two pieces. */
                    if (SPARK.point == 2)
                        SPARK.part->timer = 100;
                    else if (SPARK.point < 2) {
                        SPARK.part->timer = truncate_float_to_s32((1.0f - amount) * 100.0f);
                        if (SPARK.part->timer < 61)
                            SPARK.part->timer = 60;
                    }

                    if (SPARK.point == 1) {
                        FastVecSub(&wanted, muzzle, &SPARK.part->pos);
                        vec_scale_to_length(&wanted, &wanted, SPARK.speed);
                        FastVecAdd(&SPARK.part->pos, &SPARK.part->pos, &wanted);
                        SPARK.part->size *= 1.0f + frame_scale * -0.050000012f;
                    } else {
                        /* between the corner it is at and the one before it, of this ring and the one before */
                        FastVecScale(&before, &before, amount);
                        FastVecAdd(&SPARK.part->pos, POINT(SPARK.point), &before);
                        corner = SPARK.corner;
                        FastVecSub(&wanted, SPARK_CORNER, POINT(SPARK.point));
                        FastVecSub(&work, SPARK_CORNER_BEFORE, POINT_BEFORE(SPARK.point));
                        interpolate_vector(&motion, &wanted, &work, amount);
                        corner = (corner + SUCK_BEAM_CORNERS - 1) % SUCK_BEAM_CORNERS;
                        FastVecSub(&full_step, SPARK_CORNER, POINT(SPARK.point));
                        FastVecSub(&way, SPARK_CORNER_BEFORE, POINT_BEFORE(SPARK.point));
                        interpolate_vector(&around, &full_step, &way, amount);
                        interpolate_vector(&motion, &motion, &around, SPARK.turn);
                        SPARK.turn += SPARK.turn_speed;
                        if (SPARK.turn >= 1.0f) {
                            SPARK.turn -= 1.0f;
                            SPARK.corner = corner;
                        }
                        FastVecAdd(&SPARK.part->pos, &SPARK.part->pos, &motion);
                    }
                }
            }
        }
    }
}

/* The cannon does not suck any more: draws what is left of the beam, while it fades. */
void suck_beam_queue_draw(int cannon) {
    int i;
    if (suck_beam_segment_alpha[0] > 0) {
        for (i = 0; i < SUCK_BEAM_POINTS; i++) {
            if (suck_beam_segment_alpha[i] > 64)
                suck_beam_segment_alpha[i] = 64;
            suck_beam_segment_alpha[i] = (unsigned short)suck_beam_segment_alpha[i] - 4;
        }
        AddDrawCallback(suck_beam_draw_mesh, cannon);
    }
}

typedef float AlignedVec[4] __attribute__((aligned(16)));

/* The cannon stops: the sparks fly off the beam, on towards the cannon, and the beam starts to fade. */
void stop_suck_cannon_suction_effect(int cannon) {
    AlignedVec along, middle, away;
    int i;
    float length;
    struct PartBase *part;

    suck_beam_rebuild = 1;
    suck_beam_scroll_speed = suck_beam_scroll_speed * 0.5f;
    suck_beam_clear_particles = 1;
    for (i = 0; i < SUCK_BEAM_SPARKS; i++) {
        part = SPARK.part;
        if (part != 0) {
            SPARK.part = 0;
            FastVecSub(along, POINT_BEFORE(SPARK.point), POINT(SPARK.point));
            length = FastVecLength(along);
            FastVecScale(along, along, SPARK.way / length);
            FastVecAdd(middle, POINT(SPARK.point), along);
            FastVecSub(away, &part->pos, middle);
            vec_scale_to_length(away, away, 0.03f);
            FastVecScale(along, along, 0.1f / length);
            FastVecAdd(&((DriftingGlowData *)part->data)->vel, away, along);
            part->timer = 70;
        }
    }
    suck_beam_queue_draw(cannon);
}

/* A bolt or ammo that is in the beam flies to the hero, or is taken: each frame for one in ten, so they do not all come
   at once. */
void collect_drop_in_suck_beam(Moby *m) {
    char *hero;
    char *pos;
    int i;
    float radius;
    if (m == 0)
        return;
    if (m->state == MOBY_FREE)
        return;
    if (m->state == MOBY_DELETED)
        return;
    if (random_integer_below(10))
        return;
    if (m->pclass == 0 || m->pclass->type != MOBY_TYPE_BOLT) {
        if (!is_ammo_moby(m))
            return;
    }
    if (!(fast_vec_dist(&m->pos, pos = (char *)&g_hero.motion.pos) < 30.0f))
        return;
    for (i = 0; i < SUCK_BEAM_POINTS && suck_beam_segment_alpha[i] >= 8; i++) {
        radius = i * 0.3f + 0.1f;
        if (radius < 2.0f)
            radius = 2.0f;
        if (fast_vec_dist(&m->pos, POINT(i)) < radius) {
            if (m != 0 && m->pclass != 0 && m->pclass->type == MOBY_TYPE_BOLT) {
                hero = pos - 128; /* KEPT: g_hero, from the place of the hero */
                begin_bolt_attraction(m, ((Hero *)hero)->moby, 0.0f, 0.0f);
            } else {
                try_collect_ammo_pickup(m);
            }
        }
    }
}

/* ---- Red orbs, the planes of the menu and the orb of the vendor ---- */

/* Moby.state of a red orb */
enum RedOrbState { RED_ORB_STARTS = 0, RED_ORB_PULSES = 1 };

/* A red orb */
typedef struct RedOrbVars {
    f32 phase; /* 0x00 of its light */
    s32 color; /* 0x04 */
    s32 *drawn_frame; /* 0x08 shared by a group: the frame in which all of it was drawn */
} RedOrbVars;

/* Draws the glow of all red orbs of a group. It is a little bigger outside of Veldin.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002d7f88.c, FUN_L00_002df3d8. */
void draw_red_orbs(Moby *m) {
    Moby *next[2] __attribute__((aligned(16)));
    f32 size = 1.2f;
    if (g_current_level_index == LEVEL_VELDIN1 || g_current_level_index == LEVEL_VELDIN2) {
        size = 1.0f;
    }
    get_first_moby_in_group(next, m->group, 0, 0);
    while (next[0] != 0) {
        Moby *orb = next[0];
        if (orb->visible != 0) {
            RedOrbVars *vars = (RedOrbVars *)orb->pvars;
            if (orb->oclass == m->oclass) {
                draw_glow_facing_camera(&orb->pos, vars->color, size, 0.5f);
            }
        }
        get_next_moby_in_group(next, (void *)next[0], 0, 0);
    }
}

extern s32 level_frame_count SDATA(level_frame_count);

/* The first orb of a group in a frame has all of them drawn.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002d7f88.c, FUN_L00_002df4a8. */
void queue_red_orbs(Moby *m) {
    u8 group;
    s32 frame;
    RedOrbVars *vars;
    group = m->group;
    if (group == 255)
        return;
    vars = (RedOrbVars *)m->pvars;
    frame = level_frame_count;
    if (frame == 0)
        return;
    if (frame != *vars->drawn_frame) {
        *vars->drawn_frame = frame;
        AddDrawCallback((void (*)(void))draw_red_orbs, (int)m);
    }
}

extern float red_orb_pulse_speed SDATA(red_orb_pulse_speed); /* degrees per second */
extern int red_orb_color_a SDATA(red_orb_color_a);
extern int red_orb_color_b SDATA(red_orb_color_b);

/* Red orb: its light goes to and fro between two colours.
   (BUG: set_moby_color gets red, blue and the top byte of the colour, which is 0, not red, green and blue.) */
void red_orb_update(Moby *m) {
    RedOrbVars *vars = (RedOrbVars *)m->pvars;
    unsigned char state = m->state;
    float phase;
    int color, alpha, red, green, blue;
    switch (state) {
        case RED_ORB_STARTS:
            vars->phase = vars->phase * DEG_TO_RAD;
            m->state = RED_ORB_PULSES;
            break;
        case RED_ORB_PULSES:
            phase = FastAddRots(vars->phase, red_orb_pulse_speed * DEG_TO_RAD * g_frame_time);
            vars->phase = phase;
            phase = FastSin(phase);
            color = FastTweenColor(red_orb_color_a, red_orb_color_b, phase * 0.5f + 0.5f);
            blue = (color >> 16) & 0xFF;
            green = (color >> 8) & 0xFF;
            red = color & 0xFF;
            alpha = 56;
            if (g_current_level_index == LEVEL_VELDIN1 || g_current_level_index == LEVEL_VELDIN2)
                alpha = 32;
            vars->color = (alpha << 24) | (blue << 16) | (green << 8) | red;
            queue_red_orbs(m);
            set_moby_color(m, color & 0xFF, (color >> 16) & 0xFF, (unsigned)color >> 24);
            break;
    }
}

/* Update of the planes of the menu: an animation that came to its end stays there. */
void quad_moby_update(Moby *m) {
    if (ANIM_ENDED(m)) {
        float end = 1.0f;
        if (0.0f < m->anim_speed)
            end = 0.0f;
        m->anim_time = end;
        m->anim_speed = 0.0f;
    }
    update_instance_attachment_points_and_lengths(m);
}

extern float vendor_orb_turn_speed SDATA(vendor_orb_turn_speed); /* degrees per second */

/* Moby.state of the vendor's orb */
enum VendorOrbState { VENDOR_ORB_STARTS = 0, VENDOR_ORB_TURNS = 1 };

/* The orb of the vendor */
typedef struct VendorOrbVars {
    Manip spin; /* 0x00 of its joint 1 */
    f32 angle; /* 0x40 of that joint */
} VendorOrbVars;

/* The orb of the vendor turns, and its inner part as fast the other way: joint 1 turns back twice as fast,
   on top of the turn of the orb. */
void vendor_orb_update(Moby *m) {
    VendorOrbVars *vars = (VendorOrbVars *)m->pvars;
    switch (m->state) {
        case VENDOR_ORB_STARTS:
            m->state = VENDOR_ORB_TURNS;
            m->metal_dist = 32;
            vars->angle = random_angle_radians();
            AttachManipulator((char *)m, 1, &vars->spin);
            break;
        case VENDOR_ORB_TURNS: {
            float step = vendor_orb_turn_speed * DEG_TO_RAD * g_frame_time;
            m->rot.z = FastAddRots(m->rot.z, step);
            vars->angle = FastAddRots(vars->angle, step * -2.0f);
            build_axis_rotation_quaternion(&vars->spin.quat, 2, vars->angle);
            break;
        }
    }
}

/* ---- The glow of a blast ---- */

/* The glow of a blast: gets to its size, and fades, in `life` frames. */
typedef struct BlastGlowVars {
    u8 velocity[16]; /* 0x00 */
    void *owner; /* 0x10 */
    s32 life; /* 0x14 frames left */
    f32 scale; /* 0x18 */
    s16 full_life; /* 0x1C */
    s16 alpha; /* 0x1E */
} BlastGlowVars;

/* Makes the glow of a blast, turned any way. 0 when there is no room for a moby. */
char *spawn_blast_glow(void *owner, void *pos, void *velocity, float scale, int life, unsigned char red,
                       unsigned char green, unsigned char blue, unsigned char alpha) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_BLAST_GLOW);
    if (m != 0) {
        BlastGlowVars *vars = (BlastGlowVars *)m->pvars;
        Vec4 rot;
        Vec4 random;
        random.q = 0;
        random.f[0] = random_float_between(-DEG(180), DEG(180));
        random.f[1] = random_float_between(-DEG(180), DEG(180));
        random.f[2] = random_float_between(-DEG(180), DEG(180));
        rot = random;
        m->state = 0;
        m->alpha = alpha;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        set_moby_color(m, red, green, blue);
        vars->scale = m->scale * scale;
        *(int *)&m->scale = 0;
        vars->owner = owner;
        qcopy(&m->pos, pos);
        qcopy(vars, velocity);
        qcopy(&m->rot, &rot);
        vars->alpha = alpha;
        vars->life = life;
        vars->full_life = *(unsigned short *)&vars->life;
        moby_build_matrix(m);
    }
    return (char *)m;
}

/* ---- Hydrodisplacer ---- */

/* Moby.state of the Hydrodisplacer */
enum HydrodisplacerState {
    HYDRO_STARTS = 0,
    HYDRO_UNFOLDS = 1,
    HYDRO_IS_READY = 2,
    HYDRO_BEGINS = 3, /* the hero puts it on the pad */
    HYDRO_SHOWS_WATER = 4, /* the camera goes to the water */
    HYDRO_WAITS = 5 /* the same on a pad without cameras */
};

/* Moby.command in HYDRO_SHOWS_WATER */
enum HydroScene { HYDRO_SCENE_FADES_OUT = 0, HYDRO_SCENE_CAMERA_MOVES = 1, HYDRO_SCENE_ENDS = 2 };

/* Hydrodisplacer (item) */
typedef struct HydrodisplacerVars {
    s32 wait; /* 0x00 frames left of HYDRO_WAITS */
    s32 drop_timer; /* 0x04 emit_hydrodisplacer_effect */
    s32 from; /* 0x08 the camera goes from this cuboid */
    s32 to; /* 0x0C to this one */
    f32 way; /* 0x10 0 to 1 */
    f32 way_speed; /* 0x14 */
} HydrodisplacerVars;

/* A pad for the Hydrodisplacer (class HYDRODISPLACER_FAUCET) */
typedef struct HydroPadVars {
    s32 water; /* 0x00 the moby number of the water */
    s32 cuboid_full; /* 0x04 two cuboids for the camera, -1 none */
    s32 cuboid_empty; /* 0x08 */
} HydroPadVars;

extern int level_game_mode MACRO_ADDR;
extern int level_letterbox_enabled MACRO_ADDR;
extern char *moby_array_start MACRO_ADDR;
extern char *level_cuboids MACRO_ADDR;
extern float gFadeLvl MACRO_ADDR;
extern float hydrodisplacer_pad_wait_time MACRO_ADDR;
extern int pad_held;

/* KEPT: some with the number of the cuboid times 128, some as an array. */
#define CUBOID_POS(number) (level_cuboids + ((number) << 7) + 48)
#define CUBOID_ROT(number) (level_cuboids + ((number) << 7) + 112)
#define CUBOIDS ((LevelCuboid *)level_cuboids)

#define HERO_IS_ON_PAD (g_hero.ground_moby != 0 && g_hero.ground_moby->oclass == MOBY_CLASS_HYDRODISPLACER_FAUCET)
#define HERO_LEFT_PAD (g_hero.ground_moby == 0 || g_hero.ground_moby->oclass != MOBY_CLASS_HYDRODISPLACER_FAUCET)
#define HERO_USES_IT ((unsigned int)(g_hero.state.current - HERO_STATE_HYDRODISPLACER_START) < 2)
#define FADE_TO(goal) ApproachValue(&gFadeLvl, goal, 1.0f / scale_ticks(15));

/* Moby.command of the water */
#define WATER_RISES 4
#define WATER_SINKS 8

/* Takes the water into the tank, or gives it back. */
#define MOVE_WATER(water)                       \
    if (g_hero.hydro_tank_full == 0) {          \
        ((Moby *)water)->command = WATER_SINKS; \
        g_hero.hydro_tank_full = 1;             \
    } else {                                    \
        ((Moby *)water)->command = WATER_RISES; \
        g_hero.hydro_tank_full = 0;             \
    }

/* Hydrodisplacer: one frame. With a full tank it drips, its tank is bigger, and the hero holds it another way. On a pad
   the fire button starts it: the hero sets it down, then the screen goes black, the water sinks or rises while the
   camera flies past it, and after that they take it up again. On a pad without cameras they only wait. Who leaves the
   pad ends it. */
void hydrodisplacer_update(Moby *m) {
    Vec4A pos, rot;
    HydrodisplacerVars *vars = (HydrodisplacerVars *)m->pvars;

    if (g_hero.items[0].state == HERO_ITEM_RELEASED) {
        end_hydrodisplacer_interaction(m);
        return;
    }
    if (g_hero.hydro_tank_full != 0) {
        if (level_game_mode == GAME_MODE_PLAY && !HERO_USES_IT) {
            emit_hydrodisplacer_effect(m);
        }
        if (g_hero.hydro_tank_full != 0) {
            /* A full tank: joint 1 of the weapon, its tank (assumed), grows to 2.3 of its size, and others move
               (Hero.item_eases). */
            float accel = g_frame_scale_sq * 0.02f;
            float max_speed = g_frame_scale_sq * 0.3f;

            g_hero.item_eases[0].attach_joint = 1;
            g_hero.item_eases[0].scale = 2.3f;
            g_hero.item_eases[0].accel = accel;
            g_hero.item_eases[0].max_speed = max_speed;
            if (!HERO_USES_IT) {
                float offset = 1024.0f / m->scale * -0.2f;

                g_hero.item_eases[1].accel = accel;
                g_hero.item_eases[1].max_speed = max_speed;
                g_hero.item_eases[2].max_speed = max_speed;
                g_hero.item_eases[1].attach_joint = 2;
                g_hero.item_eases[2].attach_joint = 3;
                g_hero.item_eases[2].accel = accel;
                g_hero.item_eases[1].pos_target.f[1] = offset;
                g_hero.item_eases[2].pos_target.f[1] = offset;
            }
        }
    }
    switch (m->state) {
        case HYDRO_STARTS:
            Moby_PlaySound(0, 0, m);
            m->state = HYDRO_UNFOLDS;
            break;
        case HYDRO_UNFOLDS:
            if (ANIM_ENDED(m)) {
                m->state = HYDRO_IS_READY;
            }
            break;
        case HYDRO_IS_READY:
            if (pad_pressed_within(g_hero.items[0].button_mask, scale_ticks(8), 0) == 0) {
                break;
            }
            if ((pad_held & g_hero.items[0].button_mask) == 0) {
                break;
            }
            if (g_hero.ground_moby == 0 || g_hero.air_frames.s != 0 ||
                g_hero.ground_moby->oclass != MOBY_CLASS_HYDRODISPLACER_FAUCET) {
                break;
            }
            if (can_use_hydrodisplacer_pad(m) == 0 || (unsigned int)g_hero.state.control_mode > HERO_MODE_RUN) {
                break;
            }
            m->state = HYDRO_BEGINS;
            HeroEnterMoveState(HERO_STATE_HYDRODISPLACER_START, 0);
            if (g_hero.hydro_tank_full != 0) {
                set_hero_animation(HERO_ANIM_HYDRODISPLACER_FULL_START, 0, scale_ticks(6));
            } else {
                set_hero_animation(HERO_ANIM_HYDRODISPLACER_START, 0, scale_ticks(6));
            }
            break;
        case HYDRO_BEGINS: {
            HydroPadVars *pad;
            char *water;

            if (HERO_LEFT_PAD) {
                end_hydrodisplacer_interaction(m);
                return;
            }
            if (!(g_hero.anim_flags & 2)) {
                break;
            }
            pad = (HydroPadVars *)g_hero.ground_moby->pvars;
            water = moby_array_start + (pad->water << 8);
            HeroEnterMoveState(HERO_STATE_HYDRODISPLACER_USE, 0);
            if (g_hero.hydro_tank_full != 0) {
                set_hero_animation(HERO_ANIM_HYDRODISPLACER_FULL_USE, 0, scale_ticks(6));
            } else {
                set_hero_animation(HERO_ANIM_HYDRODISPLACER_USE, 0, scale_ticks(6));
            }
            if (g_hero.hydro_tank_full == 0) {
                Moby_PlaySound(20, 0, g_hero.moby);
            } else {
                Moby_PlaySound(21, 0, g_hero.moby);
            }
            /* The pad has places for the camera: show the water. It moves when the screen is black. */
            if (pad->cuboid_full != -1 && pad->cuboid_empty != -1) {
                m->command = HYDRO_SCENE_FADES_OUT;
                m->state = HYDRO_SHOWS_WATER;
                vars->way = 0.0f;
                pose_camera_start(level_camera_pos, level_camera_pos + 16, 1, 0, 0);
                if (g_hero.hydro_tank_full != 0) {
                    vars->from = pad->cuboid_full;
                    vars->to = pad->cuboid_empty;
                } else {
                    vars->to = pad->cuboid_full;
                    vars->from = pad->cuboid_empty;
                }
                break;
            }
            m->state = HYDRO_WAITS;
            vars->wait = truncate_float_to_s32(scale_frames(hydrodisplacer_pad_wait_time));
            MOVE_WATER(water)
            break;
        }
        case HYDRO_SHOWS_WATER:
            if (HERO_LEFT_PAD) {
                end_hydrodisplacer_interaction(m);
                return;
            }
            switch (m->command) {
                case HYDRO_SCENE_FADES_OUT: {
                    char *water;

                    FADE_TO(1.0f)
                    if (!(1.0f <= gFadeLvl)) {
                        break;
                    }
                    water = moby_array_start + (((HydroPadVars *)g_hero.ground_moby->pvars)->water << 8);
                    m->command = HYDRO_SCENE_CAMERA_MOVES;
                    set_camera_position(CUBOID_POS(vars->from));
                    set_camera_rotation(CUBOID_ROT(vars->from));
                    level_letterbox_enabled = 1;
                    MOVE_WATER(water)
                    break;
                }
                case HYDRO_SCENE_CAMERA_MOVES:
                    if (vars->way == 0.0f && 0.0f < gFadeLvl) {
                        FADE_TO(0.0f)
                        return;
                    }
                    if (vars->way < 1.0f) {
                        ApproachWithVelocity(&vars->way, 1.0f, &vars->way_speed, g_frame_time_sq * 0.666f,
                                             g_frame_time_sq * 0.666f, g_frame_time * 0.5f);
                        lerp_vector(&pos, CUBOID_POS(vars->from), CUBOID_POS(vars->to), vars->way);
                        clear_vector(&rot);
                        rot.y = FastSubRots(CUBOIDS[vars->to].rot.f[1], CUBOIDS[vars->from].rot.f[1]) * vars->way;
                        rot.y = FastAddRots(CUBOIDS[vars->from].rot.f[1], rot.y);
                        rot.z = FastSubRots(CUBOIDS[vars->to].rot.f[2], CUBOIDS[vars->from].rot.f[2]) * vars->way;
                        rot.z = FastAddRots(CUBOIDS[vars->from].rot.f[2], rot.z);
                        set_camera_position(&pos);
                        set_camera_rotation(&rot);
                        return;
                    }
                    if (gFadeLvl < 1.0f) {
                        FADE_TO(1.0f)
                        return;
                    }
                    m->command = HYDRO_SCENE_ENDS;
                    level_letterbox_enabled = 0;
                    pose_camera_end(3);
                    return;
                case HYDRO_SCENE_ENDS:
                    if (0.0f < gFadeLvl) {
                        FADE_TO(0.0f)
                        return;
                    }
                    m->state = HYDRO_IS_READY;
                    HeroEnterMoveState(HERO_STATE_HYDRODISPLACER_END, 0);
                    if (g_hero.hydro_tank_full != 0) {
                        set_hero_animation(HERO_ANIM_HYDRODISPLACER_END, 0, scale_ticks(6));
                    } else {
                        set_hero_animation(HERO_ANIM_HYDRODISPLACER_FULL_END, 0, scale_ticks(6));
                    }
                    return;
            }
            break;
        case HYDRO_WAITS:
            if (HERO_IS_ON_PAD && fast_dec_timer(&vars->wait) == 0) {
                break;
            }
            end_hydrodisplacer_interaction(m);
            m->state = HYDRO_IS_READY;
            break;
    }
}
