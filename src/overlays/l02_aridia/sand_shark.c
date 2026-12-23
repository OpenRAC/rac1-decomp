/* Objects of level 02 (Aridia): the sand sharks and their nests, the Constructorbots, the elevators, the cranes, the
   transport pod, the rocket launcher, the doors of the rocket and of the Trespasser, the breakable rocks, and small
   scenery. Skid, his agent and the hints are in background_ship_and_skid.c. See docs/game/aridia.md.
   Starts at 0x002A59D8 (was vendor_002A59D8.c).

   In this file, in order:
     Water: call_with_stack_grid
     Sand sharks: the dust they become: emit_sand_shark_dust_puffs_along_segment
     Sand sharks: sand_shark_update
     Sand sharks: the dust they throw up: emit_sand_shark_radial_particles
     Sand sharks: hits, targets, and how they come back: handle_sand_shark_damage_and_targeting
     Constructorbot: constructorbot_update
     Elevators: ElevatorUpdate
     Bulldozer: bulldozer_update
     Sand shark nest: sand_shark_nest_update
     Grab crane and platforms: grab_crane_update
     Transport pod: transport_pod_update
     Crane: crane_update
     Rocket launcher: rocket_launcher_update
     Doors: rocket_door1_update
     Sand shark egg: sandshark_egg_update
     Rocks: rocks_update */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/hero_state.h"
#include "enums/moby_class.h"
#include "enums/special_item.h"
#include "enums/text_id.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/flame.h"
#include "structs/gs_packet.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/path.h"
#include "structs/records.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/textured_grid.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "structs/bolt_source.h"
#include "pvars/aridia.h"
#include "asm_functions/executable.h"
#include "asm_functions/level_02.h"
#include "asm_functions/shared_levels.h"
#include "core/libc/printf_rand.h"
#include "data/executable.h"
#include "data/level_02.h"
#include "game/audio/sound.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/render/draw.h"
#include "game/render/partupd.h"
#include "game/system/stub.h"
#include "overlays/l02_aridia/background_ship_and_skid.h"
#include "overlays/l02_aridia/hero_idle_and_item_input.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/shot_tracking.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "enums/help_record.h"

extern Hero g_hero;
extern char bolt_source_stats[];
extern char hero_pos[];
extern int mission_death_counts[];
extern char voice_pool[];
extern int aridia_mobys MACRO_ADDR;
extern LevelCuboid *aridia_cuboids MACRO_ADDR;
extern short *aridia_moby_groups[]; /* lists of places in aridia_mobys; the last one of a list is below 0 */
extern int aridia_particle_count MACRO_ADDR; /* that are in the air now */

#define ARIDIA_PATH(n) ((LevelPath *)aridia_paths[n])
#define GROUP_MOBY(id) ((id) & 0x7FFF) /* the top bit only marks the last one */

/* The type of a word that compiles to one 16-byte load and store. */
typedef int QuadWord __attribute__((mode(TI)));
#define COPY_QUAD(to, from) (*(QuadWord *)(to) = *(QuadWord *)(from))

/* MobyTargetInfo.morph: 1 lets the Morph-o-Ray change the moby, which sets it to 2 and leaves the rest to the moby. */
#define MORPH_ALLOWED 1
#define MORPH_DONE 2

/* ---- Water ---- */

/* KEPT: called with one argument here. */
extern void prepare_scaled_table_with_byte_128_v(TexturedGrid *) __asm__("func_L02_002A52B0");

/* Prepares the tables for drawing a TexturedGrid, with an alpha of 128, so that it can be seen. The sea calls it when
   it starts, to set the size of its waves.
   BUG: prepare_scaled_table_with_byte_128 also takes the scale of the waves, which is not given here. It is the float
   that the caller had in the register: ocean_aridia_update sets it. */
void call_with_stack_grid(void) {
    TexturedGrid grid;
    prepare_scaled_table_with_byte_128_v(&grid);
}

extern char aridia_textured_grid_scratchpad_index_table[];

/* The start of the drawing of a surface with an animated picture: its fog, its picture for this frame, and the data
   for the VU program in the scratchpad. */
void begin_animated_frame_rendering(int fog_red, int fog_green, int fog_blue, int frame_ticks, float fog_near,
                                    float fog_far, float fog_near_intensity, float fog_far_intensity, int first_frame,
                                    int frame_count, int packet) {
    TexturedGrid grid;
    grid.fog_color[0] = fog_red;
    grid.fog_color[1] = fog_green;
    grid.fog_color[2] = fog_blue;
    grid.fog_near = fog_near;
    grid.fog_far = fog_far;
    grid.fog_near_intensity = fog_near_intensity;
    grid.fog_far_intensity = fog_far_intensity;
    grid.first_frame = first_frame;
    grid.frame_count = frame_count;
    grid.frame_ticks = frame_ticks;
    grid.alpha = 128;
    grid.packet = (u8 *)packet;
    build_interpolated_dma_packet(&grid);
    write_spr_dma_channel(aridia_textured_grid_scratchpad_index_table, (SCRATCHPAD + 10240), 248);
}

/* ---- Sand sharks: the dust they become ---- */

extern float sand_shark_dust_rise_speed SDATA(sand_shark_dust_rise_speed);
extern float sand_shark_dust_puff_jitter SDATA(sand_shark_dust_puff_jitter);
extern unsigned short sand_shark_dust_puff_ticks SDATA(sand_shark_dust_puff_ticks); /* 0 (data): they are gone
    the first time their update runs */

/* Puffs of dust along a line. They get size_a.
   BUG: the size should go over to size_b along the line, but the step is added without its number, and before the
   size is turned into the unit of particles. */
void emit_sand_shark_dust_puffs_along_segment(Moby *moby, float *a, float *b, int count, float size_a, float size_b) {
    float step[4];
    float pos[4];
    float vel[4];
    int i;
    float steps = count;
    float size_gain;
    float size_step;
    FastVecSub(step, b, a);
    FastVecScale(step, step, 1.0f / steps);
    size_gain = size_b - size_a;
    *(QuadWord *)vel = 0;
    vel[2] = 0.01f;
    vel[3] = 1.0f;
    size_step = size_gain / steps;
    for (i = 0; i < count; i++) {
        int alpha, level, grey, spin;
        float size_factor;
        Particle *part;
        FastVecScale(pos, step, IntToFloat(i));
        FastVecAdd(pos, a, pos);
        alpha = random_int_between(64, 112);
        level = random_int_between(64, 127);
        grey = level | ((level << 16) | (level << 8));
        size_factor = random_float_between(1.0f, 1.02f);
        spin = random_int_between(-2, 2);
        vel[0] = randf_sym(0.0f, 0.0025f);
        vel[1] = randf_sym(0.0f, 0.0025f);
        vel[2] = random_float_between(sand_shark_dust_rise_speed * 0.1f, sand_shark_dust_rise_speed);
        part = spawn_drifting_glow_particle(pos, sand_shark_dust_puff_jitter, 1.0f, size_factor, spin, vel,
                                            size_step + size_a * PART_SIZE_ONE, (alpha << 24) | grey);
        if (part != 0) {
            DriftingGlowData *data = (DriftingGlowData *)part->data;
            if (random_integer_below(2) != 0) {
                part->blend = PART_BLENDS;
            }
            part->timer = sand_shark_dust_puff_ticks;
            data->state = GLOW_FADES_OUT_FROM_MAX;
            data->max_alpha = alpha;
            data->max_timer = *(unsigned char *)&sand_shark_dust_puff_ticks;
        }
    }
}

/* Corners of a sand shark, in pairs: x, y, z, and the size of the dust there. They are measured from
   sand_shark_dust_point_origin. */
extern float sand_shark_dust_points[][4];
extern Vec4 sand_shark_dust_point_origin SDATA(sand_shark_dust_point_origin); /* a vector */
extern float sand_shark_dust_size_scale SDATA(sand_shark_dust_size_scale);

/* Dust along the line from corner a to corner b of the moby. */
void emit_sand_shark_dust_segment(Moby *moby, int a, int b, int count) {
    float from[4];
    float to[4];
    float *point_a = sand_shark_dust_points[a];
    float *point_b;
    qcopy(from, point_a);
    from[3] = 1.0f;
    FastVecSub(from, from, &sand_shark_dust_point_origin);
    transform_vector_by_basis(from, from, &moby->rot_row0);
    FastVecAdd(from, from, &moby->pos);
    point_b = sand_shark_dust_points[b];
    qcopy(to, point_b);
    to[3] = 1.0f;
    FastVecSub(to, to, &sand_shark_dust_point_origin);
    transform_vector_by_basis(to, to, &moby->rot_row0);
    FastVecAdd(to, to, &moby->pos);
    emit_sand_shark_dust_puffs_along_segment(moby, from, to, count, point_a[3] * sand_shark_dust_size_scale,
                                             point_b[3] * sand_shark_dust_size_scale);
}
extern int l02_sand_shark_dust_segment_0_1_puff_count SDATA(l02_sand_shark_dust_segment_0_1_puff_count);
extern int l02_sand_shark_dust_segment_2_3_puff_count SDATA(l02_sand_shark_dust_segment_2_3_puff_count);
extern int l02_sand_shark_dust_segments_4_5_and_6_7_puff_count
    SDATA(l02_sand_shark_dust_segments_4_5_and_6_7_puff_count);
extern int l02_sand_shark_dust_segment_8_9_puff_count SDATA(l02_sand_shark_dust_segment_8_9_puff_count);

/* What is left of a sand shark: puffs in the shape of it, along five lines. Lines 4-5 and 6-7 are its two sides. */
void emit_sand_shark_dust_burst(Moby *moby) {
    emit_sand_shark_dust_segment(moby, 0, 1, l02_sand_shark_dust_segment_0_1_puff_count);
    emit_sand_shark_dust_segment(moby, 2, 3, l02_sand_shark_dust_segment_2_3_puff_count);
    emit_sand_shark_dust_segment(moby, 4, 5, l02_sand_shark_dust_segments_4_5_and_6_7_puff_count);
    emit_sand_shark_dust_segment(moby, 6, 7, l02_sand_shark_dust_segments_4_5_and_6_7_puff_count);
    emit_sand_shark_dust_segment(moby, 8, 9, l02_sand_shark_dust_segment_8_9_puff_count);
}

/* ---- Sand sharks ---- */

/* Moby.state of a sand shark. Above the ground it runs, below it swims: Moby.pos is sand_shark_sink_depth under the
   surface then, and only a trail of dust shows. "Its area" is the outline of SandSharkVars.path. */
enum SandSharkState {
    SHARK_STARTS = 0,
    SHARK_BEGINS = 1, /* on the ground: goes to SHARK_DIVES_HOME */
    SHARK_ROAMS = 2, /* below, round its home */
    SHARK_GUARDS = 3, /* on the ground: waits until the target is in guard_cuboid */
    SHARK_CHASES = 5,
    SHARK_BITES = 6,
    SHARK_GOES_HOME = 7,
    SHARK_IS_THROWN = 8, /* nothing sets it: thrown by a hit, but alive */
    SHARK_IS_SUCKED = 9, /* the Suck Cannon has it */
    SHARK_HAS_LANDED = 11, /* only after SHARK_IS_THROWN; does nothing */
    SHARK_WAITS_IN_NEST = 12, /* hidden, until the hero is in one of jump_cuboids */
    SHARK_FLIES = 13, /* out of a nest, to its home */
    SHARK_RUNS_TO_EDGE = 14, /* the target is outside its area: comes as near as it can */
    SHARK_WAITS_AT_EDGE = 15,
    SHARK_DIVES = 17, /* then SHARK_CHASES_BELOW */
    SHARK_DIVES_HOME = 18, /* then SHARK_GOES_HOME_BELOW */
    SHARK_RISES = 19, /* then SHARK_CHASES */
    SHARK_RISES_HOME = 20, /* nothing sets it: then SHARK_GOES_HOME */
    SHARK_RISES_ANGRY = 21, /* then SHARK_RUNS_TO_EDGE */
    SHARK_CHASES_BELOW = 22,
    SHARK_GOES_HOME_BELOW = 23,
    SHARK_DIES = 24,
    SHARK_FADES_OUT = 25, /* nothing sets it */
    SHARK_WAITS_FOR_NEST = 26, /* dead or not born: hidden, until a nest of its group throws it out */
    SHARK_IS_LAUNCHED = 27, /* by sand_shark_nest_update; as SHARK_FLIES, with sparks */
    SHARK_WAITS_FOR_MOUSE = 29 /* hidden, until the sand mouse of the Sonic Summoner comes out */
};

/* Its animations. What they look like is guessed from the states that play them. */
enum SandSharkAnim {
    SHARK_ANIM_RUNS = 0,
    SHARK_ANIM_BITES = 1,
    SHARK_ANIM_STANDS = 2,
    SHARK_ANIM_LANDS = 4,
    SHARK_ANIM_THREATENS = 5,
    SHARK_ANIM_DIES = 6,
    SHARK_ANIM_FLIES = 11,
    SHARK_ANIM_SWIMS = 12
};

#define SHARK_SOUND_RISES 4 /* number in the sounds of the class */
#define SHARK_BITE_FRAME 13.0f
#define SHARK_BITE_DISTANCE 1.5f
#define SHARK_HOP_GRAVITY 10.8f /* per second, each second, out of the nest */
#define SAND_MOUSE_COMES 5 /* Moby.state of the sand mouse (sandmouse_update), from here on it is out */

/* A sand shark (MOBY_CLASS_SAND_SHARK) */
typedef struct SandSharkVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 velocity: of its flight out of a nest */
    SuckRecord suck; /* 0x60 */
    ColorFade color_fade; /* 0x110 */
    Knockback knock; /* 0x120 */
    MobyWalk walk; /* 0x180 */
    TargetLock lock; /* 0x1D0 */
    Vec4 home; /* 0x220 where it was placed */
    Vec4 start_pos; /* 0x230 the same; no code reads it */
    f32 turn_velocity; /* 0x240 */
    f32 turn_offset; /* 0x244 it goes this much to the side of where it wants to be */
    f32 roam_angle; /* 0x248 the largest turn_offset, in degrees */
    f32 notice_range; /* 0x24C round its home */
    f32 lock_range; /* 0x250 of decoys and chickens, and how far from home the hero can be a target */
    f32 run_speed; /* 0x254 per second */
    s32 sand_mouse; /* 0x258 SHARK_WAITS_FOR_MOUSE waits for this moby, -1 none */
    s16 alert_timer; /* 0x25C a hero within 10 makes it angry only while this runs */
    s16 anger_timer; /* 0x25E while it runs it comes to a target outside its area */
    s32 roam_timer; /* 0x260 ticks until it changes its way */
    s32 unk_264; /* 0x264 -1 to 31 in the level; no code reads it */
    s32 unk_268; /* 0x268 -1, 37 or 38 in the level; no code reads it */
    s32 jump_cuboids[2]; /* 0x26C the hero in one of them brings it out of the nest; -1 in the first: not in a nest */
    s32 calm_cuboid; /* 0x274 it lets a target in here be, until that one leaves it or makes it angry; -1 none */
    s32 guard_cuboid; /* 0x278 -1 none */
    Moby *nest; /* 0x27C one of its group that still stands, 0 none */
    s32 old_state; /* 0x280 Moby.state in the frame before; no code reads it */
    s32 side; /* 0x284 -1 or 1: chases with turn_offset always on this side; 0: either */
    s32 counter; /* 0x288 the moby (Skid) that counts it, -1 none */
    s32 first_nest; /* 0x28C the moby that SHARK_WAITS_IN_NEST jumps out of, -1 none */
    s32 path; /* 0x290 in aridia_paths */
    f32 edge_distance; /* 0x294 how far from the edge of its area it stops */
    s32 left_area; /* 0x298 it goes home and does not look for a target on the way */
    s32 dust_thrown; /* 0x29C by the blow on the ground when it dies */
    Manip big_head; /* 0x2A0 */
} SandSharkVars;
typedef char sand_shark_vars_size[(sizeof(SandSharkVars) == 736) ? 1 : -1];

#define SHARK_VARS(moby) ((SandSharkVars *)(moby)->pvars)
/* The vars of the moby (Skid) that counts sharks and nests */
#define COUNTER_VARS(number) ((SkidVars *)LEVEL_MOBY_2(number)->pvars)

extern void handle_sand_shark_damage_and_targeting(Moby *moby);

extern void emit_sand_shark_single_particle(void *pos);

extern void begin_sand_shark_return_home_if_outside_path(Moby *moby);

extern void emit_sand_shark_radial_particles(void *pos, int count);

extern int CarriedMobyUpdate(void *, void *);

extern Moby *select_group_sand_shark_nest_moby(Moby *moby);

extern char sand_shark_no_path_fmt[];
extern char sand_shark_empty_path_fmt[];
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int aridia_frame_count MACRO_ADDR;
extern int sand_shark_updates_disabled SDATA(sand_shark_updates_disabled); /* 0 (data); nothing sets it */
extern unsigned char sand_shark_suck_anims[16] SDATA(sand_shark_suck_anims); /* its animations for the Suck Cannon */
extern unsigned char sand_shark_look_range;
extern float sand_shark_sink_depth SDATA(sand_shark_sink_depth);
extern int sand_shark_puff_start_color SDATA(sand_shark_puff_start_color);
extern int sand_shark_puff_end_color SDATA(sand_shark_puff_end_color);

/* A moby of the level by its number. KEPT: the address is worked out in bytes from an int. */
#define LEVEL_MOBY(n) ((Moby *)(aridia_mobys + ((n) << 8)))
/* KEPT: the same the other way round; the compiler adds in the order it is written. */
#define LEVEL_MOBY_2(n) ((Moby *)(((n) << 8) + aridia_mobys))

/* Timer 0 of the machine: starts it, and reads it; nothing uses what was read. What is left of a time measurement
   (assumed). */
#define EE_TIMER0_COUNT (*(volatile int *)0x10000000)
#define EE_TIMER0_MODE (*(volatile int *)0x10000010)
#define TIMER_RUNS_AT_BUS_CLOCK_16 129

/* The sand shark. It lives under the sand of its area, swims round its home, and comes to the surface when the target
   is near: then it runs at it and bites. When the target leaves the area it dives and goes home. After death it stays
   as a hidden moby as long as its group has a nest, which throws it out again.

   Its target is outside the area when lock.result is LOCK_NONE. A shark that is angry (anger_timer) comes to the edge
   all the same. */
void sand_shark_update(Moby *moby) {
    float v0[4];
    float v1[4];
    float v2[4];
    float v3[4];
    float v4[4];
    SandSharkVars *vars;
    Moby *nest;
    float yaw;
    float ground;
    int edge_is_near;

    if (sand_shark_updates_disabled != 0) {
        return;
    }
    EE_TIMER0_MODE = TIMER_RUNS_AT_BUS_CLOCK_16;
    EE_TIMER0_COUNT = 0;
    vars = SHARK_VARS(moby);
    apply_big_head_cheat(moby, 0, &vars->big_head, 2.1f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, aridia_camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    handle_sand_shark_damage_and_targeting(moby);
    EE_TIMER0_COUNT;
    switch (moby->state) {
        /* Once. How it starts depends on what the level gave it: jump_cuboids: in a nest; guard_cuboid: on guard;
           sand_mouse: hidden; else on the ground. */
        case SHARK_STARTS:
            if (vars->path == -1) {
                STUB_printf(sand_shark_no_path_fmt, *(short *)&moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (ARIDIA_PATH(vars->path)->count == 0) {
                STUB_printf(sand_shark_empty_path_fmt, *(short *)&moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (vars->counter >= 0) {
                COUNTER_VARS(vars->counter)->sharks += 1;
            }
            qcopy(&vars->home, &moby->pos);
            qcopy(&vars->start_pos, &moby->pos);
            vars->info.max_health = 1;
            vars->info.health = 1.0f;
            vars->info.look_range = sand_shark_look_range;
            vars->info.look_anim = 1;
            vars->info.morph = MORPH_ALLOWED;
            vars->info.wrench_sound = 1;
            vars->anger_timer = 0;
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_down = vars->walk.max_step_up = 2.0f;
            vars->walk.radius = 512;
            vars->walk.height = 0.5f;
            vars->walk.max_speed = vars->run_speed * g_frame_time;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            vars->suck.anims = sand_shark_suck_anims;
            if (vars->jump_cuboids[0] >= 0) {
                if (vars->first_nest == -1) {
                    DeleteMoby(moby);
                    return;
                }
                moby->pos.z += 10.0f;
                moby->state = SHARK_WAITS_IN_NEST;
                *(int *)&moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
                moby->flags &= ~MOBY_IS_TARGET;
                if (moby->next_seq != SHARK_ANIM_RUNS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                }
            } else if (vars->guard_cuboid >= 0) {
                vars->walk.max_step_up = 0.2f;
                moby->state = SHARK_GUARDS;
                if (moby->next_seq != SHARK_ANIM_STANDS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_STANDS, 0, scale_ticks(3));
                }
            } else if (vars->sand_mouse >= 0) {
                moby->state = SHARK_WAITS_FOR_MOUSE;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                *(int *)&moby->collision = 0;
                moby->flags &= ~MOBY_IS_TARGET;
            } else {
                moby->state = SHARK_BEGINS;
                if (moby->next_seq != SHARK_ANIM_STANDS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_STANDS, 0, scale_ticks(3));
                }
            }
            break;
        case SHARK_WAITS_FOR_MOUSE: {
            Moby *mouse = LEVEL_MOBY(vars->sand_mouse);
            if (mouse->state < SAND_MOUSE_COMES) {
                break;
            }
            if (g_hero.state.current == HERO_STATE_STAND_STILL) {
                break;
            }
            /* It starts again, below the sand. For 90 seconds a hero who comes near makes it angry. */
            moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            moby->flags |= MOBY_IS_TARGET;
            moby->collision = moby->pclass->collision;
            vars->sand_mouse = -1;
            vars->alert_timer = scale_ticks(5400);
            moby->state = SHARK_STARTS;
            moby->pos.z -= sand_shark_sink_depth;
            break;
        }
        /* One frame, then it dives to its home. */
        case SHARK_BEGINS:
            FastVecSub(v0, &g_hero.motion.pos, &moby->pos);
            moby->state = SHARK_DIVES_HOME;
            if (moby->next_seq != SHARK_ANIM_RUNS) {
                MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
            }
            break;
        case SHARK_ROAMS:
            /* it always goes towards its home, but up to roam_angle to the side */
            moby->pos.z += sand_shark_sink_depth;
            qcopy(v0, &vars->home);
            yaw = fast_atan2(v0[0] - moby->pos.x, v0[1] - moby->pos.y);
            yaw = FastAddRots(yaw, vars->turn_offset);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, 0.05f, 0.3f, 0.04f);
            moby->pos.x += FastCos(moby->rot.z) * g_frame_time;
            moby->pos.y += FastSin(moby->rot.z) * g_frame_time;
            if (fast_dec_timer(&vars->roam_timer)) {
                vars->roam_timer = scale_ticks(60);
                yaw = vars->roam_angle * DEG_TO_RAD;
                vars->turn_offset = random_float_between(-yaw, yaw);
            }
            if (moby->visible != 0 && (random_integer_below(255) & 1)) {
                COPY_QUAD(v1, &moby->pos);
                emit_sand_shark_single_particle(v1);
            }
            moby->pos.z -= sand_shark_sink_depth;
            if (vars->lock.result == LOCK_NONE) {
                if (vars->anger_timer == 0) {
                    break;
                }
                if (random_integer_below(19) != 0) {
                    break;
                }
                moby->state = SHARK_RISES_ANGRY;
                Moby_PlaySound(SHARK_SOUND_RISES, 0, moby);
                if (moby->next_seq != SHARK_ANIM_RUNS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, 0);
                }
                vars->calm_cuboid = -1;
                break;
            }
            if (vars->calm_cuboid >= 0) {
                if (is_point_in_cuboid(&vars->lock, vars->calm_cuboid) == 0 || vars->anger_timer != 0) {
                    if (random_integer_below(9) == 0) {
                        vars->calm_cuboid = -1;
                    }
                }
                break;
            }
            if (random_integer_below(4) != 0) {
                break;
            }
            vars->turn_offset = vars->roam_angle * DEG_TO_RAD;
            if (vars->side != 0) {
                vars->turn_offset = vars->turn_offset * (float)vars->side;
            } else if (random_integer_below(256) & 1) {
                vars->turn_offset = -vars->turn_offset;
            }
            vars->roam_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
            vars->walk.max_speed = g_frame_time * 4.0f;
            moby->state = SHARK_DIVES;
            if (moby->next_seq != SHARK_ANIM_SWIMS) {
                MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, scale_ticks(3));
            }
            break;
        /* Stands until the target is in guard_cuboid, then chases. */
        case SHARK_GUARDS:
            if (vars->lock.result == LOCK_NONE) {
                break;
            }
            if (is_point_in_cuboid(&vars->lock, vars->guard_cuboid) == 0) {
                break;
            }
            moby->state = SHARK_CHASES;
            if (moby->next_seq != SHARK_ANIM_RUNS) {
                MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
            }
            break;
        /* Runs towards the target, though that is outside its area. Waits at the edge, bites when it is near enough,
           chases when the target is in the area, and dives home when it is no longer angry. */
        case SHARK_RUNS_TO_EDGE:
            qcopy(v1, &vars->lock.pos);
            edge_is_near = 0;
            yaw = fast_atan2(v1[0] - moby->pos.x, v1[1] - moby->pos.y);
            MobySpringTurn(moby, yaw + vars->turn_offset, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            v0[0] = FastCos(moby->rot.z) * 2.0f;
            v0[1] = FastSin(moby->rot.z) * 2.0f;
            v0[2] = 0.0f;
            FastVecAdd(v0, v0, &moby->pos);
            MobySteerToward(moby, &vars->walk, v0, v2, 1.0f);
            begin_sand_shark_return_home_if_outside_path(moby);
            if (find_path_crossing(vars->path, &moby->pos, v1, v3) &&
                fast_vec_dist(&moby->pos, v3) < vars->edge_distance) {
                edge_is_near = 1;
            }
            if (vars->anger_timer == 0) {
                moby->state = SHARK_DIVES_HOME;
                break;
            }
            if (edge_is_near) {
                moby->state = SHARK_WAITS_AT_EDGE;
                if (moby->next_seq != SHARK_ANIM_THREATENS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_THREATENS, 0, scale_ticks(10));
                }
                break;
            }
            if (vec_distance_xy(&moby->pos, v1) < SHARK_BITE_DISTANCE) {
                moby->state = SHARK_BITES;
                if (moby->next_seq != SHARK_ANIM_BITES) {
                    MobyBlendAnimation(moby, SHARK_ANIM_BITES, 0, scale_ticks(10));
                }
                break;
            }
            if (vars->lock.result == LOCK_NONE) {
                break;
            }
            moby->state = SHARK_CHASES;
            if (moby->next_seq != SHARK_ANIM_RUNS) {
                MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(15));
            }
            break;
        /* Threatens the target from the edge. Goes on as in SHARK_RUNS_TO_EDGE. */
        case SHARK_WAITS_AT_EDGE: {
            float *own_yaw = &moby->rot.z;
            yaw = fast_atan2(vars->lock.pos.f[0] - moby->pos.x, vars->lock.pos.f[1] - moby->pos.y);
            SteerAngleWithVelocity(own_yaw, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
            if (vars->anger_timer == 0) {
                moby->state = SHARK_DIVES_HOME;
                break;
            }
            if (vec_distance_xy(&moby->pos, &vars->lock) < SHARK_BITE_DISTANCE) {
                moby->state = SHARK_BITES;
                if (moby->next_seq != SHARK_ANIM_BITES) {
                    MobyBlendAnimation(moby, SHARK_ANIM_BITES, 0, scale_ticks(10));
                }
                break;
            }
            if (vars->lock.result == LOCK_NONE) {
                break;
            }
            moby->state = SHARK_CHASES;
            if (moby->next_seq != SHARK_ANIM_RUNS) {
                MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(15));
            }
            break;
        }
        case SHARK_DIVES:
        case SHARK_DIVES_HOME:
            /* here Moby.pos is on the way from above the ground to below it: it is there when it meets the ground */
            moby->pos.z += sand_shark_sink_depth;
            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            if (ground < vars->home.f[2]) {
                ground = vars->home.f[2];
            }
            qcopy(v0, &moby->pos);
            v0[2] = ground;
            ApproachValue(&moby->pos.z, ground, g_frame_time * 4.0f);
            if (ground == moby->pos.z) {
                if (moby->next_seq != SHARK_ANIM_SWIMS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, scale_ticks(5));
                }
                if (moby->state == SHARK_DIVES) {
                    moby->state = SHARK_CHASES_BELOW;
                } else {
                    moby->state = SHARK_GOES_HOME_BELOW;
                }
            }
            moby->pos.z -= sand_shark_sink_depth;
            /* no dust when the level starts */
            if (scale_ticks(10) < aridia_frame_count) {
                emit_sand_shark_radial_particles(v0, 6);
            }
            break;
        /* All three come up out of the sand, and differ in what follows. */
        case SHARK_RISES:
        case SHARK_RISES_HOME:
        case SHARK_RISES_ANGRY: {
            float surface;
            moby->pos.z += sand_shark_sink_depth;
            surface = probe_ground_height(&moby->pos, 0, 0.5f);
            qcopy(v0, &moby->pos);
            v0[2] = surface;
            if (ApproachValue(&moby->pos.z, surface + sand_shark_sink_depth, g_frame_time * 4.0f) == 0.0f) {
                if (moby->state == SHARK_RISES) {
                    moby->state = SHARK_CHASES;
                    if (moby->next_seq != SHARK_ANIM_RUNS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                    }
                } else if (moby->state == SHARK_RISES_HOME) {
                    moby->state = SHARK_GOES_HOME;
                    if (moby->next_seq != SHARK_ANIM_RUNS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                    }
                } else {
                    vars->edge_distance = random_float_between(2.0f, 3.5f);
                    vars->walk.max_speed = g_frame_time * 4.0f;
                    moby->state = SHARK_RUNS_TO_EDGE;
                    if (moby->next_seq != SHARK_ANIM_RUNS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                    }
                }
            }
            moby->pos.z -= sand_shark_sink_depth;
            emit_sand_shark_radial_particles(v0, 6);
            break;
        }
        /* Runs or swims at the target. Below it comes up within 12 of it, above it bites. When the target is gone it
           goes home, or to the edge when it is angry. */
        case SHARK_CHASES:
        case SHARK_CHASES_BELOW:
            if (moby->state == SHARK_CHASES_BELOW) {
                moby->pos.z += sand_shark_sink_depth;
                if (random_integer_below(255) & 1) {
                    COPY_QUAD(v4, &moby->pos);
                    emit_sand_shark_single_particle(v4);
                }
            }
            qcopy(v3, &vars->lock.pos);
            yaw = fast_atan2(v3[0] - moby->pos.x, v3[1] - moby->pos.y);
            MobySpringTurn(moby, yaw + vars->turn_offset, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            v0[0] = FastCos(moby->rot.z) * 2.0f;
            v0[1] = FastSin(moby->rot.z) * 2.0f;
            v0[2] = 0.0f;
            FastVecAdd(v0, v0, &moby->pos);
            MobySteerToward(moby, &vars->walk, v0, v1, 1.0f);
            begin_sand_shark_return_home_if_outside_path(moby);
            if (moby->state == SHARK_CHASES_BELOW) {
                moby->pos.z -= sand_shark_sink_depth;
            }
            if (vars->lock.result != LOCK_NONE) {
                if (vars->guard_cuboid >= 0 && is_point_in_cuboid(&vars->lock, vars->guard_cuboid) == 0) {
                    moby->state = SHARK_GOES_HOME;
                    break;
                }
                FastVecSub(v2, &vars->lock, &vars->home);
                if (vec_distance_xy(&moby->pos, v3) < 12.0f && moby->state == SHARK_CHASES_BELOW) {
                    moby->state = SHARK_RISES;
                    Moby_PlaySound(SHARK_SOUND_RISES, 0, moby);
                    if (moby->next_seq != SHARK_ANIM_RUNS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                    }
                    break;
                }
                if (vec_distance_xy(&moby->pos, v3) < SHARK_BITE_DISTANCE && moby->state == SHARK_CHASES) {
                    moby->state = SHARK_BITES;
                    if (moby->next_seq != SHARK_ANIM_BITES) {
                        MobyBlendAnimation(moby, SHARK_ANIM_BITES, 0, scale_ticks(3));
                    }
                }
                break;
            }
            if (vars->guard_cuboid >= 0) {
                moby->state = SHARK_GOES_HOME;
            } else if (vars->anger_timer != 0) {
                moby->state = SHARK_RUNS_TO_EDGE;
            } else {
                moby->state = SHARK_DIVES_HOME;
            }
            break;
        /* Bites once in each round of the animation, until the target is too far away. */
        case SHARK_BITES:
            yaw = fast_atan2(vars->lock.pos.f[0] - moby->pos.x, vars->lock.pos.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            if (moby->seq == moby->next_seq && moby_anim_passes_frame(moby, SHARK_BITE_FRAME)) {
                vec_scale_to_length(v0, &moby->rot_row0, 0.75f);
                FastVecAdd(v0, v0, &moby->pos);
                v0[2] += 0.5f;
                MobySphereHitDirectional(moby, 0.5f, v0, HIT_HURTS_HERO, 1.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vec_distance_xy(&moby->pos, &vars->lock) > SHARK_BITE_DISTANCE) {
                    moby->state = SHARK_CHASES;
                    if (moby->next_seq != SHARK_ANIM_RUNS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                    }
                }
            }
            {
                float floor = probe_ground_height(&moby->pos, 0, 0.5f);
                vars->walk.fall_speed -= g_frame_time_sq * 9.8f;
                moby->pos.z += vars->walk.fall_speed;
                if (moby->pos.z < floor) {
                    vars->walk.fall_speed = 0.0f;
                    moby->pos.z = floor;
                }
            }
            break;
        /* Goes home, on the ground or below it. There it stands on guard or roams. On the way it turns back to a
           target that is near its home, but not when it has just left its area. */
        case SHARK_GOES_HOME:
        case SHARK_GOES_HOME_BELOW:
            if (moby->state == SHARK_GOES_HOME_BELOW) {
                moby->pos.z += sand_shark_sink_depth;
                if (random_integer_below(255) & 1) {
                    COPY_QUAD(v4, &moby->pos);
                    emit_sand_shark_single_particle(v4);
                }
            }
            qcopy(v3, &vars->home);
            yaw = fast_atan2(v3[0] - moby->pos.x, v3[1] - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            v0[0] = FastCos(moby->rot.z) * 2.0f;
            v0[1] = FastSin(moby->rot.z) * 2.0f;
            v0[2] = 0.0f;
            FastVecAdd(v0, v0, &moby->pos);
            MobySteerToward(moby, &vars->walk, v0, v1, 1.0f);
            if (moby->state == SHARK_GOES_HOME_BELOW) {
                moby->pos.z -= sand_shark_sink_depth;
            }
            if (vec_distance_xy(&moby->pos, &vars->home) < 0.5f) {
                vars->left_area = 0;
                if (moby->state == SHARK_GOES_HOME) {
                    if (vars->guard_cuboid >= 0) {
                        moby->state = SHARK_GUARDS;
                        if (moby->next_seq != SHARK_ANIM_STANDS) {
                            MobyBlendAnimation(moby, SHARK_ANIM_STANDS, 0, scale_ticks(3));
                        }
                    } else {
                        moby->state = SHARK_DIVES_HOME;
                        vars->walk.max_speed = g_frame_time * 1.5f;
                        if (moby->next_seq != SHARK_ANIM_RUNS) {
                            MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                        }
                    }
                } else {
                    moby->state = SHARK_ROAMS;
                    vars->walk.max_speed = g_frame_time * 1.5f;
                    if (moby->next_seq != SHARK_ANIM_SWIMS) {
                        MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, scale_ticks(5));
                    }
                }
            }
            if (vars->left_area == 0) {
                if (vars->lock.result != LOCK_NONE) {
                    FastVecSub(v2, &vars->lock, &vars->home);
                    if (vars->guard_cuboid >= 0) {
                        if (is_point_in_cuboid(&vars->lock, vars->guard_cuboid)) {
                            moby->state = SHARK_CHASES;
                            vars->walk.max_speed = vars->run_speed * g_frame_time;
                        }
                        break;
                    }
                    if (FastVecLength(v2) < vars->notice_range) {
                        if (moby->state == SHARK_GOES_HOME) {
                            moby->state = SHARK_CHASES;
                        } else {
                            moby->state = SHARK_CHASES_BELOW;
                        }
                        vars->walk.max_speed = vars->run_speed * g_frame_time;
                        if (moby->next_seq != SHARK_ANIM_RUNS) {
                            MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(3));
                        }
                    }
                    break;
                }
                if (vars->anger_timer == 0) {
                    break;
                }
                if (random_integer_below(19) != 0) {
                    break;
                }
                moby->state = SHARK_RISES_ANGRY;
                Moby_PlaySound(SHARK_SOUND_RISES, 0, moby);
                if (moby->next_seq != SHARK_ANIM_RUNS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, 0);
                }
                vars->calm_cuboid = -1;
                break;
            }
            /* outside its area it goes on a bit faster, also where MobySteerToward finds no way */
            vec_scale_to_length(v4, &moby->rot_row0, g_frame_time * 0.5f);
            FastVecAdd(&moby->pos, &moby->pos, v4);
            break;
        /* Falls until it lands. */
        case SHARK_IS_THROWN:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                moby->state = SHARK_HAS_LANDED;
                if (moby->next_seq != SHARK_ANIM_LANDS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_LANDS, 8, scale_ticks(3));
                }
                return;
            }
            if (moby->pos.z < 0.0f) {
                emit_sand_shark_dust_burst(moby);
                DeleteMoby(moby);
                return;
            }
            break;
        /* When the Suck Cannon is done with it, it begins again. */
        case SHARK_IS_SUCKED:
            if (CarriedMobyUpdate(moby, &vars->knock)) {
                moby->state = SHARK_BEGINS;
                vars->suck.state = SUCK_FREE;
            }
            break;
        case SHARK_WAITS_IN_NEST: {
            int hero_is_there;
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->jump_cuboids[0])) {
                hero_is_there = 1;
            } else {
                hero_is_there = is_point_in_cuboid(&g_hero.motion.pos, vars->jump_cuboids[1]) != 0;
            }
            if (hero_is_there) {
                /* from the nest up at rise, and as fast over the ground that it comes down at its home (about) */
                float drop, rise, flight_frames, speed;
                nest = LEVEL_MOBY(vars->first_nest);
                drop = nest->pos.z - vars->home.f[2];
                rise = random_float_between(6.0f, 10.0f) * g_frame_time;
                flight_frames = (square_root(g_frame_time_sq * SHARK_HOP_GRAVITY * 2.0f * drop) + rise * 2.0f) /
                                (g_frame_time_sq * SHARK_HOP_GRAVITY);
                speed = vec_distance_xy(&vars->home, &nest->pos) / flight_frames;
                FastVecSub(&vars->info.velocity, &vars->home, &nest->pos);
                vars->info.velocity.z = 0.0f;
                vec_scale_to_length(&vars->info.velocity, &vars->info.velocity, speed);
                vars->info.velocity.z = rise;
                qcopy(&moby->pos, &nest->pos);
                moby->collision = moby->pclass->collision;
                moby->flags &= ~MOBY_HIDDEN;
                moby->flags |= MOBY_IS_TARGET;
                if (moby->next_seq != SHARK_ANIM_FLIES) {
                    MobyBlendAnimation(moby, SHARK_ANIM_FLIES, 0, 0);
                }
                moby->state = SHARK_FLIES;
            }
            break;
        }
        /* Sparks fly from it, then as SHARK_FLIES. */
        case SHARK_IS_LAUNCHED: {
            int life;
            random_vector(v1, 0.0f, 0.2f);
            FastVecAdd(v0, v1, &moby->pos);
            FastVecScale(v1, v1, g_frame_time * 5.0f);
            life = scale_ticks(random_int_between(20, 40));
            spawn_growing_spark_particle(&moby->pos, v1, sand_shark_puff_start_color, sand_shark_puff_end_color, life,
                                         100, random_int_between(120, 150), 0);
        }
            /* fall through */
        /* Flies in a somersault to its home, and into the sand there. */
        case SHARK_FLIES: {
            float depth;
            moby->rot.y = FastSubRots(moby->rot.y, g_frame_time * DEG(720));
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            vars->info.velocity.z -= g_frame_time_sq * SHARK_HOP_GRAVITY;
            depth = sand_shark_sink_depth;
            if (moby->pos.z < vars->home.f[2] - depth) {
                moby->collision = moby->pclass->collision;
                moby->flags |= MOBY_IS_TARGET;
                moby->pos.z = vars->home.f[2] - depth;
                moby->state = SHARK_GOES_HOME_BELOW;
                moby->rot.y = 0.0f;
                if (moby->next_seq != SHARK_ANIM_SWIMS) {
                    MobyBlendAnimation(moby, SHARK_ANIM_SWIMS, 0, scale_ticks(1));
                }
                break;
            }
            if (moby->pos.z < vars->home.f[2] + 0.6f) {
                COPY_QUAD(v0, &moby->pos);
                emit_sand_shark_radial_particles(v0, 6);
            }
            break;
        }
        /* Falls. Then it waits for a nest of its group to throw it out again, or is gone when there is none. */
        case SHARK_DIES: {
            int motion = step_moby_motion(moby, &vars->knock);
            if ((motion & KNOCK_HIT_GROUND) && vars->dust_thrown == 0) {
                vars->dust_thrown = 1;
                COPY_QUAD(v0, &moby->pos);
                emit_sand_shark_radial_particles(v0, 27);
            }
            if (motion & (KNOCK_LOST | KNOCK_ANIM_ENDED)) {
                /* PAL v2.00 and the Japanese version blow it up; the two before only have the dust */
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                qcopy(v0, &moby->pos);
                v0[2] += 0.333f;
#endif
                SetDeathBits(moby, 0, -1);
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                spawn_small_gold_explosion(moby, v0, -1, 0.333f, 0.0f);
#endif
                if ((vars->nest = select_group_sand_shark_nest_moby(moby)) != 0) {
                    emit_sand_shark_dust_burst(moby);
                    moby->anim_speed = 0.0f;
                    moby->state = SHARK_WAITS_FOR_NEST;
                    qcopy(&moby->pos, &vars->home);
                    moby->pos.z -= 10.0f;
                    *(int *)&moby->collision = 0;
                    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    break;
                }
                emit_sand_shark_dust_burst(moby);
                DeleteMoby(moby);
                return;
            }
            if (moby->pos.z < 0.0f) {
                emit_sand_shark_dust_burst(moby);
                DeleteMoby(moby);
                return;
            }
            break;
        }
        /* Fades, then goes on as at the end of SHARK_DIES. */
        case SHARK_FADES_OUT:
            if (moby->alpha >= 8) {
                moby->alpha -= 8;
                break;
            }
            if ((vars->nest = select_group_sand_shark_nest_moby(moby)) != 0) {
                emit_sand_shark_dust_burst(moby);
                moby->alpha = 128;
                moby->state = SHARK_WAITS_FOR_NEST;
                qcopy(&moby->pos, &vars->home);
                *(int *)&moby->collision = 0;
                moby->pos.z -= 10.0f;
                break;
            }
            emit_sand_shark_dust_burst(moby);
            DeleteMoby(moby);
            return;
        /* Gone when the group has no nest any more. */
        case SHARK_WAITS_FOR_NEST:
            if ((vars->nest = select_group_sand_shark_nest_moby(moby)) == 0) {
                DeleteMoby(moby);
                return;
            }
            break;
    }
    EE_TIMER0_COUNT;
}

/* A nest of the moby's group that still stands, 0 none. With more than one, a coin is thrown at each. */
Moby *select_group_sand_shark_nest_moby(Moby *moby) {
    int nest = 0;
    short *member;
    if (moby->group == MOBY_NO_GROUP) {
        return 0;
    }
    member = aridia_moby_groups[moby->group];
    do {
        int place = GROUP_MOBY(*(unsigned short *)member) << 8;
        Moby *other = (Moby *)(place + aridia_mobys);
        if (other->oclass == MOBY_CLASS_SAND_SHARK_NEST && other->state < MOBY_GONE - 1) {
            if (nest == 0 || (random_integer_below(255) & 1)) {
                nest = aridia_mobys + place;
            }
        }
    } while (*member++ >= 0);
    return (Moby *)nest;
}

extern int truncate_float_to_s32(float);

/* Makes the whole group of a shark that was hit angry, for 4 to 5 seconds. */
void extend_group_sand_shark_timers(Moby *moby) {
    short *member;
    if (moby->group != MOBY_NO_GROUP) {
        member = aridia_moby_groups[moby->group];
        do {
            Moby *other = LEVEL_MOBY(GROUP_MOBY(*(unsigned short *)member));
            if (other->oclass == MOBY_CLASS_SAND_SHARK) {
                SandSharkVars *vars = SHARK_VARS(other);
                float ticks = scale_frames(random_float_between(240.0f, 300.0f));
                if ((float)vars->anger_timer < ticks) {
                    vars->anger_timer = truncate_float_to_s32(ticks);
                }
            }
        } while (*member++ >= 0);
    }
}

/* ---- Sand sharks: the dust they throw up ---- */

/* The numbers of a burst: speeds per second, sizes, times in frames. */
extern float sand_shark_burst_rise_min SDATA(sand_shark_burst_rise_min),
    sand_shark_burst_rise_max SDATA(sand_shark_burst_rise_max);
extern float sand_shark_burst_end_rise_min SDATA(sand_shark_burst_end_rise_min),
    sand_shark_burst_end_rise_max SDATA(sand_shark_burst_end_rise_max);
extern float sand_shark_burst_spread_min SDATA(sand_shark_burst_spread_min),
    sand_shark_burst_spread_max SDATA(sand_shark_burst_spread_max);
extern float sand_shark_burst_start_scale SDATA(sand_shark_burst_start_scale);
extern float sand_shark_burst_end_scale SDATA(sand_shark_burst_end_scale);
extern int sand_shark_burst_in_ticks_min SDATA(sand_shark_burst_in_ticks_min),
    sand_shark_burst_in_ticks_max SDATA(sand_shark_burst_in_ticks_max);
extern int sand_shark_burst_mid_ticks_min SDATA(sand_shark_burst_mid_ticks_min),
    sand_shark_burst_mid_ticks_max SDATA(sand_shark_burst_mid_ticks_max);
extern int sand_shark_burst_out_ticks_min SDATA(sand_shark_burst_out_ticks_min),
    sand_shark_burst_out_ticks_max SDATA(sand_shark_burst_out_ticks_max);
extern int sand_shark_burst_start_color SDATA(sand_shark_burst_start_color);
extern int sand_shark_burst_end_color SDATA(sand_shark_burst_end_color);
extern int sand_shark_burst_texture SDATA(sand_shark_burst_texture);

/* Throws `count` clouds of dust out of the ground to all sides: half as many while more than 1024 particles are in the
   air, a quarter from 1501 on. */
void emit_sand_shark_radial_particles(void *pos, int count) {
    float middle[4];
    float from[4];
    float vel_start[4];
    float vel_end[4];
    float yaw;
    int i;
    int in_ticks, mid_ticks, out_ticks;
    float *middle_p = middle;
    COPY_QUAD(middle, pos);
    if (aridia_particle_count >= 1501) {
        count = count / 4;
    } else if (aridia_particle_count > 1024) {
        count = count / 2;
    }
    for (i = 0; i < count; i++) {
        yaw = random_angle_radians();
        qcopy(from, middle_p);
        from[2] = from[2] + random_float_between(-0.25f, -0.75f);
        from[0] = from[0] + random_float_between(-0.25f, 0.25f);
        from[1] = from[1] + random_float_between(-0.25f, 0.25f);
        clear_vector(vel_start);
        vel_end[0] = FastCos(yaw) *
                     (random_float_between(sand_shark_burst_spread_min, sand_shark_burst_spread_max) * g_frame_time);
        vel_end[1] = FastSin(yaw) *
                     (random_float_between(sand_shark_burst_spread_min, sand_shark_burst_spread_max) * g_frame_time);
        vel_end[2] = 0.0f;
        vel_start[2] = random_float_between(sand_shark_burst_rise_min, sand_shark_burst_rise_max) * g_frame_time;
        vel_end[2] = random_float_between(sand_shark_burst_end_rise_min, sand_shark_burst_end_rise_max) * g_frame_time;
        vel_start[3] = sand_shark_burst_start_scale; /* the sizes go with the velocities (PartType02Spawn) */
        vel_end[3] = sand_shark_burst_end_scale;
        in_ticks = truncate_float_to_s32(
            random_float_between((float)sand_shark_burst_in_ticks_min, (float)sand_shark_burst_in_ticks_max));
        mid_ticks = truncate_float_to_s32(
            random_float_between((float)sand_shark_burst_mid_ticks_min, (float)sand_shark_burst_mid_ticks_max));
        out_ticks = truncate_float_to_s32(
            random_float_between((float)sand_shark_burst_out_ticks_min, (float)sand_shark_burst_out_ticks_max));
        PartType02Spawn(from, vel_start, vel_end, sand_shark_burst_start_color, sand_shark_burst_end_color, in_ticks,
                        mid_ticks, out_ticks, sand_shark_burst_texture);
    }
}

/* The same for the trail. */
extern float sand_shark_trail_rise_min SDATA(sand_shark_trail_rise_min),
    sand_shark_trail_rise_max SDATA(sand_shark_trail_rise_max);
extern float sand_shark_trail_end_rise_min SDATA(sand_shark_trail_end_rise_min),
    sand_shark_trail_end_rise_max SDATA(sand_shark_trail_end_rise_max);
extern float sand_shark_trail_spread_min SDATA(sand_shark_trail_spread_min),
    sand_shark_trail_spread_max SDATA(sand_shark_trail_spread_max);
extern float sand_shark_trail_start_scale SDATA(sand_shark_trail_start_scale);
extern float sand_shark_trail_end_scale SDATA(sand_shark_trail_end_scale);
extern int sand_shark_trail_in_ticks_min SDATA(sand_shark_trail_in_ticks_min),
    sand_shark_trail_in_ticks_max SDATA(sand_shark_trail_in_ticks_max);
extern int sand_shark_trail_mid_ticks_min SDATA(sand_shark_trail_mid_ticks_min),
    sand_shark_trail_mid_ticks_max SDATA(sand_shark_trail_mid_ticks_max);
extern int sand_shark_trail_out_ticks_min SDATA(sand_shark_trail_out_ticks_min),
    sand_shark_trail_out_ticks_max SDATA(sand_shark_trail_out_ticks_max);
extern int sand_shark_trail_start_color SDATA(sand_shark_trail_start_color);
extern int sand_shark_trail_end_color SDATA(sand_shark_trail_end_color);
extern int sand_shark_trail_texture SDATA(sand_shark_trail_texture);

/* One cloud of the trail over a shark that swims below; none while more than 1700 particles are in the air. */
void emit_sand_shark_single_particle(void *pos) {
    float middle[4];
    float from[4];
    float vel_start[4];
    float vel_end[4];
    float yaw;
    int in_ticks, mid_ticks, out_ticks;
    float *middle_p = middle;
    COPY_QUAD(middle, pos);
    if (aridia_particle_count < 1701) {
        yaw = random_angle_radians();
        qcopy(from, middle_p);
        from[2] = from[2] + random_float_between(0.125f, 0.0f);
        from[0] = from[0] + random_float_between(-0.125f, 0.125f);
        from[1] = from[1] + random_float_between(-0.125f, 0.125f);
        clear_vector(vel_start);
        vel_end[0] = FastCos(yaw) *
                     (random_float_between(sand_shark_trail_spread_min, sand_shark_trail_spread_max) * g_frame_time);
        vel_end[1] = FastSin(yaw) *
                     (random_float_between(sand_shark_trail_spread_min, sand_shark_trail_spread_max) * g_frame_time);
        vel_end[2] = 0.0f;
        vel_start[2] = random_float_between(sand_shark_trail_rise_min, sand_shark_trail_rise_max) * g_frame_time;
        vel_end[2] = random_float_between(sand_shark_trail_end_rise_min, sand_shark_trail_end_rise_max) * g_frame_time;
        vel_start[3] = sand_shark_trail_start_scale;
        vel_end[3] = sand_shark_trail_end_scale;
        in_ticks = truncate_float_to_s32(
            random_float_between((float)sand_shark_trail_in_ticks_min, (float)sand_shark_trail_in_ticks_max));
        mid_ticks = truncate_float_to_s32(
            random_float_between((float)sand_shark_trail_mid_ticks_min, (float)sand_shark_trail_mid_ticks_max));
        out_ticks = truncate_float_to_s32(
            random_float_between((float)sand_shark_trail_out_ticks_min, (float)sand_shark_trail_out_ticks_max));
        PartType02Spawn(from, vel_start, vel_end, sand_shark_trail_start_color, sand_shark_trail_end_color, in_ticks,
                        mid_ticks, out_ticks, sand_shark_trail_texture);
    }
}

/* ---- Sand sharks: hits, targets, and how they come back ---- */

extern float sand_shark_death_knockback_vertical_speed_gp SDATA(sand_shark_death_knockback_vertical_speed_gp);
extern float sand_shark_death_knockback_horizontal_speed_gp SDATA(sand_shark_death_knockback_horizontal_speed_gp);
extern float sand_shark_death_knockback_gravity_gp SDATA(sand_shark_death_knockback_gravity_gp);
extern float sand_shark_death_knockback_horizontal_speed_approach_rate_gp
    SDATA(sand_shark_death_knockback_horizontal_speed_approach_rate_gp);

/* What every sand shark does first in a frame: it takes hits (1 of health: nearly every hit kills it), becomes angry,
   and looks for its target. A shark that the Morph-o-Ray changed goes home, 10 below the ground, until a nest throws it
   out; without a nest it is deleted.
   KEPT: the damage is taken off twice when it dies.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l02/gameplay/entities/002400c8.c, FUN_L02_002d5c88. */
void handle_sand_shark_damage_and_targeting(Moby *moby) {
    SandSharkVars *vars = SHARK_VARS(moby);
    HitMessage *hit;
    LevelPath *path;
    int result;
    float damage;
    float yaw;
    float ground;
    Vec4 pos;
    Vec4 push;

    vars->old_state = moby->state;
    if (moby->state == SHARK_STARTS) {
        return;
    }
    if (vars->info.morph == MORPH_DONE) {
        vars->info.morph = MORPH_ALLOWED;
        if (vars->counter >= 0) {
            COUNTER_VARS(vars->counter)->sharks -= 1;
        }
        if ((vars->nest = select_group_sand_shark_nest_moby(moby)) == 0) {
            DeleteMoby(moby);
            return;
        }
        moby->state = SHARK_WAITS_FOR_NEST;
        qcopy(&moby->pos, &vars->home);
        *(int *)&moby->collision = 0;
        moby->pos.z -= 10.0f;
    }
    /* The Taunter makes it angry for 3 to 4 seconds; so does the hero within 10, but only while alert_timer runs
       (FastDecTimer is 0 as long as it does). */
    if (vars->info.taunter != 0 ||
        (!FastDecTimer(&vars->alert_timer) && vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 10.0f)) {
        vars->anger_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
    }
    vars->info.taunter = 0;
    if (FastDecTimer(&vars->anger_timer)) {
        vars->lock_range = vars->notice_range;
    } else {
        vars->lock_range = vars->notice_range + 5.0f;
    }
    damage = 0.0f;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != SHARK_DIES) {
        extend_group_sand_shark_timers(moby);
        vars->dust_thrown = 0;
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            vars->info.health -= damage;
            vars->knock.radius = 512;
            vars->knock.gravity = sand_shark_death_knockback_gravity_gp * g_frame_time_sq;
            vars->knock.drag = sand_shark_death_knockback_horizontal_speed_approach_rate_gp * g_frame_time_sq;
            vars->knock.speed = sand_shark_death_knockback_horizontal_speed_gp * g_frame_time;
            vars->knock.rise_speed = sand_shark_death_knockback_vertical_speed_gp * g_frame_time;
            vars->knock.unk_3D = 0;
            vars->knock.flags = 8 | 1;
            vars->knock.end_speed = 2.0f * g_frame_time;
            vars->knock.height = 0.5f;
            /* one that is below comes out for it */
            qcopy(&pos, &moby->pos);
            pos.f[2] += 2.0f;
            ground = probe_ground_height(&pos, 0, 0.5f);
            if (moby->pos.z < ground) {
                moby->pos.z = ground;
            }
            if (vars->counter >= 0) {
                COUNTER_VARS(vars->counter)->sharks -= 1;
                vars->knock.unk_3D = 0;
            } else {
                pos.f[2] += 0.01f;
            }
            vars->knock.flags |= KNOCK_DEAD;
            moby->flags &= ~MOBY_IS_TARGET;
            push.q = hit->push.q;
            split_hit_push(&push, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
            InitKnockback(moby, &vars->knock, yaw, SHARK_ANIM_DIES, 1, 0);
            vars->knock.height = 0.85f;
            vars->knock.top_anim_time = 7.0f;
            vars->knock.land_anim_time = 14.0f;
            moby->state = SHARK_DIES;
            *(int *)&moby->collision = 0;
            vars->color_fade.color[0] = 120;
            StartColorFade(moby, &vars->color_fade);
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color_fade);
    /* A target further than lock_range from its home, or more than 3 above or below the shark, is none. */
    path = ARIDIA_PATH(vars->path);
    if (FindNearestEligibleMoby(vars->lock_range, moby, &vars->lock, 0, 0, path->points, path->count) != LOCK_NONE &&
        (vars->lock_range < vec_distance_xy(&vars->home, &vars->lock) ||
         absolute_float(moby->pos.z - vars->lock.pos.f[2]) > 3.0f)) {
        vars->lock.result = LOCK_NONE;
    }
    /* without one it still looks at the hero */
    if (vars->lock.moby == 0) {
        Hero *hero = &g_hero;
        vars->lock.moby = hero->moby;
        qcopy(&vars->lock, hero->motion.pos.f);
    }
}

/* A nest throws a hidden shark out: from `position`, with `velocity` per frame. */
void launch_sand_shark(Moby *moby, void *position, float *velocity) {
    SandSharkVars *vars = SHARK_VARS(moby);
    moby->state = SHARK_IS_LAUNCHED;
    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    if (moby->next_seq != SHARK_ANIM_FLIES) {
        MobyBlendAnimation(moby, SHARK_ANIM_FLIES, 0, 1);
    }
    qcopy(&moby->pos, position);
    qcopy(&vars->info.velocity, velocity);
    moby->rot.z = fast_atan2(velocity[0], velocity[1]);
    moby_build_matrix(moby);
}

/* KEPT: aridia_mobys, read through the gp. */
extern int aridia_mobys_gp __asm__("D_L02_00160058__gp") MACRO_ADDR;

extern void *store_moby_in_suck_cannon(void *, void *);

/* SuckHooks.store of the class: the Suck Cannon takes the shark, which then counts as dead for Skid. */
void *handle_sand_shark_suck_cannon_storage(Moby *moby, void *muzzle) {
    void *stored = store_moby_in_suck_cannon(moby, muzzle);
    if (stored) {
        int counter;
        moby->state = SHARK_IS_SUCKED;
        counter = SHARK_VARS(moby)->counter;
        if (counter >= 0) {
            ((SkidVars *)((Moby *)(aridia_mobys_gp + counter * 256))->pvars)->sharks--;
        }
    } else if (moby->state == SHARK_IS_SUCKED) {
        moby->state = SHARK_BEGINS;
    }
    return stored;
}

/* SuckHooks.end of the class: a shark that was shot waits for a nest to throw it out again, or is gone for
   good. */
void prepare_sand_shark_for_relaunch_or_remove(Moby *moby) {
    SandSharkVars *vars = SHARK_VARS(moby);
    Moby *nest = select_group_sand_shark_nest_moby(moby);
    vars->nest = nest;
    if (nest != 0) {
        moby->state = SHARK_WAITS_FOR_NEST;
        moby->anim_speed = 0;
        qcopy(&moby->pos, &vars->home);
        moby->collision = 0;
        moby->pos.z -= 10.0f;
    } else {
        emit_sand_shark_dust_burst(moby);
        DeleteMoby(moby);
    }
}

/* A shark that got outside its area dives and goes home, without looking for a target on the way. */
void begin_sand_shark_return_home_if_outside_path(Moby *moby) {
    SandSharkVars *vars = SHARK_VARS(moby);
    LevelPath *path = ARIDIA_PATH(vars->path);
    if (point_in_path_xy(&moby->pos, path->points, path->count) == 0) {
        moby->state = SHARK_DIVES_HOME;
        if (moby->next_seq != SHARK_ANIM_RUNS) {
            MobyBlendAnimation(moby, SHARK_ANIM_RUNS, 0, scale_ticks(20));
        }
        vars->left_area = 1;
    }
}

/* ---- Constructorbot ---- */

extern void handle_constructorbot_damage_and_retargeting(Moby *moby);

extern LevelCuboid *aridia_cuboids MACRO_ADDR;
extern float aridia_zero_vec[] MACRO_ADDR;
extern float constructorbot_attack_shot_nominal_length_gp SDATA(constructorbot_attack_shot_nominal_length_gp);
extern float constructorbot_gravity_gp SDATA(constructorbot_gravity_gp);
extern int aridia_bot_spray_color SDATA(aridia_bot_spray_color);
extern int l02_constructorbot_wake_spray_frame_count_min SDATA(l02_constructorbot_wake_spray_frame_count_min);
extern int l02_constructorbot_wake_spray_frame_count_max SDATA(l02_constructorbot_wake_spray_frame_count_max);
extern float aridia_bot_spray_max_speed SDATA(aridia_bot_spray_max_speed);

/* Moby.state of a Constructorbot */
enum ConstructorbotState {
    BOT_STARTS = 0,
    BOT_WAKES = 2, /* until its animation is over */
    BOT_DROPS = 3, /* to the ground at its post */
    BOT_LANDS = 4,
    BOT_GOES_TO_POST = 5,
    BOT_WANDERS = 6, /* to `wander_goal` */
    BOT_CHOOSES = 7, /* attacks when the target is near its post, else wanders */
    BOT_WORKS = 8, /* until the hero comes, with sparks at its tool */
    BOT_WORKS_2 = 9, /* the same in another pose */
    BOT_WAITS = 10, /* the same without work */
    BOT_AIMS = 11,
    BOT_ATTACKS = 12, /* with its flame */
    BOT_RESTS = 13, /* then attacks again when the target is still near */
    BOT_IS_HIT = 16,
    BOT_DIES = 17
};

/* ConstructorbotVars.start */
enum ConstructorbotStart {
    BOT_STARTS_AWAKE = 0,
    BOT_STARTS_WAITING = 1,
    BOT_STARTS_AT_WORK = 2,
    BOT_STARTS_AT_WORK_2 = 3
};

/* Its animations, named for the states that play them. */
enum ConstructorbotAnim {
    BOT_ANIM_STANDS = 0,
    BOT_ANIM_WORKS = 2,
    BOT_ANIM_DROPS = 4,
    BOT_ANIM_LANDS = 5,
    BOT_ANIM_WALKS = 6,
    BOT_ANIM_AIMS = 8,
    BOT_ANIM_ATTACKS = 9,
    BOT_ANIM_RESTS = 10,
    BOT_ANIM_IS_HIT = 11,
    BOT_ANIM_DIES = 14,
    BOT_ANIM_WORKS_2 = 15,
    BOT_ANIM_WAKES_2 = 16
};

/* The classes of the pieces it breaks into */
#define BOT_PIECE_1 1751
#define BOT_PIECE_2 1752
#define BOT_PIECE_3 1753
#define BOT_PIECE_4 1769
#define BOT_PIECE_5 1922

/* A Constructorbot (MOBY_CLASS_CONSTRUCTORBOT_612) */
typedef struct ConstructorbotVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 velocity: z is how fast it drops */
    ColorFade color_fade; /* 0x60 */
    Knockback knock; /* 0x70 */
    MobyWalk walk; /* 0xD0 */
    u8 pad_120[96];
    f32 attack_range; /* 0x180 how near the target must be to its post */
    f32 wake_range; /* 0x184 the hero from its post, when there is no wake_cuboid */
    s32 post; /* 0x188 cuboid */
    s32 wake_cuboid; /* 0x18C the hero in it wakes it, -1 none */
    s32 unk_190; /* 0x190 -1 in the level; no code reads it */
    s32 start; /* 0x194 enum ConstructorbotStart */
    u8 pad_198[8];
    Manip big_head; /* 0x1A0 */
    Vec4 wander_goal; /* 0x1E0 */
    FlameShots flame; /* 0x1F0 */
    u8 pad_210[4];
    f32 turn_velocity; /* 0x214 */
    u8 pad_218[8];
    Moby *target; /* 0x220 */
} ConstructorbotVars;
typedef char constructorbot_vars_size[(sizeof(ConstructorbotVars) == 560) ? 1 : -1];

#define BOT_POST(vars) (&aridia_cuboids[(vars)->post].pos)

/* The Constructorbot: works or waits until the hero comes, walks to its post, and burns with its flame who is near
   that. It never goes after the hero: with nobody there it walks round the post. */
void constructorbot_update(Moby *moby) {
    float position[4];
    float direction[4];
    HitInfo hit;
    ConstructorbotVars *vars = (ConstructorbotVars *)moby->pvars;
    Moby *target;
    float yaw;
    float ground;
    float wander_yaw;
    float spark_yaw;
    float spark_speed;
    float speed;
    int woken;

    apply_big_head_cheat(moby, 1, &vars->big_head, 2.5f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, aridia_camera_pos) < 30.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 24;
    }
    handle_constructorbot_damage_and_retargeting(moby);
    switch (moby->state) {
        case BOT_STARTS:
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            moby->flags |= MOBY_IS_TARGET;
            vars->info.look_anim = 1;
            vars->info.aim_height = 1.0f;
            vars->info.look_range = 15;
            vars->info.look_height = 8;
            vars->info.wrench_sound = 0;
            *(long *)&moby->light = *(long *)&g_hero.moby->light;
            MoveCtl_Init(&vars->walk);
            speed = g_frame_time * 4.0f;
            vars->info.weight = 2;
            vars->walk.turn_accel = 0.03f;
            vars->walk.turn_damping = 0.3f;
            vars->walk.turn_max = 0.25f;
            vars->walk.max_speed = speed;
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->info.health = 3.0f;
            clear_vector(&vars->info.velocity);
            reset_flame_shots(&vars->flame);
            switch (vars->start) {
                case BOT_STARTS_AWAKE:
                default:
                    if (moby->next_seq != BOT_ANIM_STANDS) {
                        MobyBlendAnimation(moby, BOT_ANIM_STANDS, 0, 0);
                    }
                    moby->state = BOT_CHOOSES;
                    break;
                case BOT_STARTS_WAITING:
                    if (moby->next_seq != BOT_ANIM_STANDS) {
                        MobyBlendAnimation(moby, BOT_ANIM_STANDS, 0, 0);
                    }
                    moby->state = BOT_WAITS;
                    break;
                case BOT_STARTS_AT_WORK:
                    if (moby->next_seq != BOT_ANIM_WORKS) {
                        MobyBlendAnimation(moby, BOT_ANIM_WORKS, 0, 0);
                    }
                    moby->state = BOT_WORKS;
                    break;
                case BOT_STARTS_AT_WORK_2:
                    if (moby->next_seq != BOT_ANIM_WORKS_2) {
                        MobyBlendAnimation(moby, BOT_ANIM_WORKS_2, 0, 0);
                    }
                    moby->state = BOT_WORKS_2;
                    break;
            }
            break;
        case BOT_WAKES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = BOT_DROPS;
                if (moby->next_seq != BOT_ANIM_DROPS) {
                    MobyBlendAnimation(moby, BOT_ANIM_DROPS, 0, 0);
                }
            }
            break;
        case BOT_DROPS:
            target = vars->target;
            yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, 0.02f, 0.3f, g_frame_time * DEG(90));
            FastVecSub(position, BOT_POST(vars), &moby->pos);
            position[2] = 0.0f;
            ClampVectorLength(position, g_frame_time * 6.0f);
            FastVecAdd(&moby->pos, &moby->pos, position);
            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            ApproachValue(&vars->info.velocity.z, g_frame_time * 40.0f, constructorbot_gravity_gp * g_frame_time_sq);
            ApproachValue(&moby->pos.z, ground, vars->info.velocity.z);
            if (moby->pos.z == ground) {
                moby->state = BOT_LANDS;
                if (moby->next_seq != BOT_ANIM_LANDS) {
                    MobyBlendAnimation(moby, BOT_ANIM_LANDS, 4, scale_ticks(10));
                }
            }
            break;
        case BOT_LANDS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = BOT_GOES_TO_POST;
                if (moby->next_seq != BOT_ANIM_WALKS) {
                    MobyBlendAnimation(moby, BOT_ANIM_WALKS, 0, scale_ticks(6));
                }
            }
            break;
        case BOT_GOES_TO_POST:
            if (walk_moby_to_place(moby, &vars->walk, BOT_POST(vars), &vars->info.velocity) == WALK_ARRIVED) {
                if (moby->next_seq != BOT_ANIM_STANDS) {
                    MobyBlendAnimation(moby, BOT_ANIM_STANDS, 0, scale_ticks(30));
                }
                moby->state = BOT_CHOOSES;
            }
            break;
        case BOT_WANDERS:
            if (walk_moby_to_place(moby, &vars->walk, &vars->wander_goal, &vars->info.velocity) &
                (WALK_BLOCKED | WALK_ARRIVED)) {
                if (moby->next_seq != BOT_ANIM_STANDS) {
                    MobyBlendAnimation(moby, BOT_ANIM_STANDS, 0, scale_ticks(10));
                }
                moby->state = BOT_CHOOSES;
            } else if (fast_vec_dist(&vars->target->pos, BOT_POST(vars)) < vars->attack_range &&
                       absolute_float(vars->target->pos.z - moby->pos.z) < 4.0f) {
                moby->state = BOT_GOES_TO_POST;
                if (moby->next_seq != BOT_ANIM_WALKS) {
                    MobyBlendAnimation(moby, BOT_ANIM_WALKS, 0, scale_ticks(10));
                }
            }
            break;
        case BOT_CHOOSES:
            if (fast_vec_dist(&vars->target->pos, BOT_POST(vars)) < vars->attack_range &&
                absolute_float(vars->target->pos.z - moby->pos.z) < 4.0f) {
                if (fast_vec_dist(&moby->pos, BOT_POST(vars)) < 1.0f) {
                    target = vars->target;
                    yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
                    MobySpringTurn(moby, yaw, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
                    if (FastDiffRots(moby->rot.z, yaw) < DEG(5)) {
                        moby->state = BOT_AIMS;
                        if (moby->next_seq != BOT_ANIM_AIMS) {
                            MobyBlendAnimation(moby, BOT_ANIM_AIMS, 0, scale_ticks(6));
                        }
                    }
                } else {
                    moby->state = BOT_GOES_TO_POST;
                    if (moby->next_seq != BOT_ANIM_WALKS) {
                        MobyBlendAnimation(moby, BOT_ANIM_WALKS, 0, scale_ticks(10));
                    }
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                wander_yaw = random_angle_radians();
                vars->wander_goal.f[0] = FastCos(wander_yaw) * random_float_between(1.0f, 2.0f);
                vars->wander_goal.f[1] = FastSin(wander_yaw) * random_float_between(1.0f, 2.0f);
                vars->wander_goal.f[2] = 0.0f;
                FastVecAdd(&vars->wander_goal, &vars->wander_goal, BOT_POST(vars));
                moby->state = BOT_WANDERS;
                if (moby->next_seq != BOT_ANIM_WALKS) {
                    MobyBlendAnimation(moby, BOT_ANIM_WALKS, 0, scale_ticks(10));
                }
            }
            break;
        case BOT_WORKS:
        case BOT_WORKS_2:
            if (!(aridia_frame_count & 3) && moby->visible != 0) {
                spark_speed = random_float_between(0.0f, aridia_bot_spray_max_speed) * g_frame_time;
                spark_yaw = random_angle_radians();
                direction[0] = FastCos(spark_yaw) * spark_speed;
                direction[1] = FastSin(spark_yaw) * spark_speed;
                direction[2] = 0.0f;
                moby_point_position(moby, 0, position);
                spawn_spark_particle(position, direction, aridia_bot_spray_color, aridia_bot_spray_color,
                                     random_int_between(scale_ticks(l02_constructorbot_wake_spray_frame_count_min),
                                                        scale_ticks(l02_constructorbot_wake_spray_frame_count_max)),
                                     1, 40000.0f);
            }
            /* fall through */
        case BOT_WAITS:
            woken = 0;
            if (vars->wake_cuboid >= 0) {
                woken = is_point_in_cuboid(&g_hero.ground_point, vars->wake_cuboid) != 0;
            } else if (fast_vec_dist(&g_hero.motion.pos, BOT_POST(vars)) < vars->wake_range) {
                woken = 1;
            }
            if (woken) {
                if (moby->state == BOT_WORKS) {
                    if (moby->next_seq != BOT_ANIM_DROPS) {
                        MobyBlendAnimation(moby, BOT_ANIM_DROPS, 0, scale_ticks(10));
                    }
                    moby->state = BOT_WAKES;
                } else if (moby->state == BOT_WORKS_2) {
                    if (moby->next_seq != BOT_ANIM_WAKES_2) {
                        MobyBlendAnimation(moby, BOT_ANIM_WAKES_2, 0, scale_ticks(10));
                    }
                    moby->state = BOT_WAKES;
                } else {
                    moby->state = BOT_GOES_TO_POST;
                    if (moby->next_seq != BOT_ANIM_WALKS) {
                        MobyBlendAnimation(moby, BOT_ANIM_WALKS, 0, scale_ticks(6));
                    }
                }
            }
            break;
        case BOT_AIMS:
            moby->anim_speed = 2.0f;
            target = vars->target;
            yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->anim_speed = 1.0f;
                moby->state = BOT_ATTACKS;
                if (moby->next_seq != BOT_ANIM_ATTACKS) {
                    MobyBlendAnimation(moby, BOT_ANIM_ATTACKS, 0, scale_ticks(6));
                }
            }
            break;
        case BOT_ATTACKS:
            /* the flame goes from its middle out over the nozzle: it sweeps as the animation turns that */
            moby->anim_speed = 0.5f;
            moby_point_position(moby, 0, position);
            direction[0] = FastCos(fast_atan2(position[0] - moby->pos.x, position[1] - moby->pos.y));
            direction[1] = FastSin(fast_atan2(position[0] - moby->pos.x, position[1] - moby->pos.y));
            direction[2] = -0.1f;
            fire_flame(&vars->flame, position, direction, constructorbot_attack_shot_nominal_length_gp);
            direction[3] = HIT_PUSH_MARK;
            direction[2] = 1.0f;
            make_hit_descriptor(&hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, direction);
            hit.kind = HIT_KIND_FIRE;
            hit.strength = 1;
            *(s16 *)&hit.source_class = *(u16 *)&moby->oclass;
            hit_with_flame(&vars->flame, (int)moby, (int)&hit);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->anim_speed = 1.0f;
                moby->state = BOT_RESTS;
                if (random_integer_below(255) & 1) {
                    if (moby->next_seq != BOT_ANIM_RESTS) {
                        MobyBlendAnimation(moby, BOT_ANIM_RESTS, 0, scale_ticks(6));
                    }
                } else if (moby->next_seq != BOT_ANIM_AIMS) {
                    MobyBlendAnimation(moby, BOT_ANIM_AIMS, 0, scale_ticks(6));
                }
            }
            break;
        case BOT_RESTS:
            target = vars->target;
            yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            MobySpringTurn(moby, yaw, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vec_distance_xy(&moby->pos, &vars->target->pos) < vars->attack_range + 1.0f &&
                    absolute_float(vars->target->pos.z - moby->pos.z) < 3.0f) {
                    moby->state = BOT_ATTACKS;
                    if (moby->next_seq != BOT_ANIM_ATTACKS) {
                        MobyBlendAnimation(moby, BOT_ANIM_ATTACKS, 0, scale_ticks(6));
                    }
                } else {
                    moby->state = BOT_CHOOSES;
                    if (moby->next_seq != BOT_ANIM_STANDS) {
                        MobyBlendAnimation(moby, BOT_ANIM_STANDS, 0, scale_ticks(6));
                    }
                }
            }
            break;
        case BOT_IS_HIT:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_ANIM_ENDED) {
                moby->state = BOT_CHOOSES;
                if (moby->next_seq != BOT_ANIM_STANDS) {
                    MobyBlendAnimation(moby, BOT_ANIM_STANDS, 0, scale_ticks(6));
                }
            }
            break;
        case BOT_DIES:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_LOST | KNOCK_ANIM_ENDED)) {
                qcopy(position, &moby->pos);
                position[2] += 1.0f;
                SetDeathBits(moby, 0, -1);
                spawn_explosion(moby, &vars->info.velocity, position, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, 1, -1, 0);
                SpawnBreakFragment(moby, BOT_PIECE_1, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec,
                                   aridia_zero_vec, aridia_zero_vec);
                SpawnBreakFragment(moby, BOT_PIECE_2, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec,
                                   aridia_zero_vec, aridia_zero_vec);
                SpawnBreakFragment(moby, BOT_PIECE_3, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec,
                                   aridia_zero_vec, aridia_zero_vec);
                SpawnBreakFragment(moby, BOT_PIECE_4, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec,
                                   aridia_zero_vec, aridia_zero_vec);
                SpawnBreakFragment(moby, BOT_PIECE_5, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec,
                                   aridia_zero_vec, aridia_zero_vec);
                DeleteMoby(moby);
                return;
            }
            break;
    }
    set_ground_height_band(moby);
}

/* Speeds of a hit, per second */
extern float constructorbot_gravity SDATA(constructorbot_gravity_gp);
extern float aridia_bot_death_knock_speed SDATA(aridia_bot_death_knock_speed);
extern float aridia_bot_death_knock_lift SDATA(aridia_bot_death_knock_lift);
extern float aridia_bot_flinch_knock_speed SDATA(aridia_bot_flinch_knock_speed);
extern float aridia_bot_flinch_knock_lift SDATA(aridia_bot_flinch_knock_lift);
extern float constructorbot_death_knockback_horizontal_speed_approach_rate_gp
    SDATA(constructorbot_death_knockback_horizontal_speed_approach_rate_gp);
extern float constructorbot_hit_knockback_horizontal_speed_approach_rate_gp
    SDATA(constructorbot_hit_knockback_horizontal_speed_approach_rate_gp);
extern float constructorbot_knockback_horizontal_target_speed_gp
    SDATA(constructorbot_knockback_horizontal_target_speed_gp);

/* A Constructorbot takes hits, but not those of its own kind: damage of at least 1 throws it back, away from the hero.
   Then it looks for a target. It keeps the one it has only while it attacks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/entities/002400c8.c, FUN_L02_002d85b8. */
void handle_constructorbot_damage_and_retargeting(Moby *moby) {
    ConstructorbotVars *vars = (ConstructorbotVars *)moby->pvars;
    HitMessage *hit;
    Moby *target;
    TargetLock lock;
    int result;
    float damage;

    damage = 0.0f;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    if (hit != 0 && ((Moby *)hit->source)->oclass == MOBY_CLASS_CONSTRUCTORBOT_612) {
        hit = 0;
    }
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != BOT_DIES) {
        vars->info.health -= damage;
        vars->knock.radius = truncate_float_to_s32(614.4f);
        vars->knock.height = 0.6f;
        if (0.0f < vars->info.health) {
            if (damage < 1.0f) {
                vars->color_fade.color[0] = 100;
            } else {
                Knockback *knock = &vars->knock;
                vars->color_fade.color[0] = 120;
                vars->knock.gravity = constructorbot_gravity * g_frame_time_sq;
                vars->knock.drag = constructorbot_hit_knockback_horizontal_speed_approach_rate_gp * g_frame_time_sq;
                vars->knock.speed = aridia_bot_flinch_knock_speed * g_frame_time;
                vars->knock.rise_speed = aridia_bot_flinch_knock_lift * g_frame_time;
                vars->knock.end_speed = constructorbot_knockback_horizontal_target_speed_gp * g_frame_time;
                vars->knock.bounce = 0.5f;
                vars->knock.flags = KNOCK_STAYS_ON_LEDGE | 8 | 1;
                vars->knock.unk_3D = 0;
                InitKnockback(moby, knock,
                              fast_atan2(moby->pos.x - g_hero.motion.pos.f[0], moby->pos.y - g_hero.motion.pos.f[1]),
                              BOT_ANIM_IS_HIT, 1, 0);
                vars->knock.top_anim_time = 6.5f;
                vars->knock.land_anim_time = 11.0f;
                moby->state = BOT_IS_HIT;
            }
        } else {
            Knockback *knock = &vars->knock;
            vars->knock.gravity = constructorbot_gravity * g_frame_time_sq;
            vars->knock.drag = constructorbot_death_knockback_horizontal_speed_approach_rate_gp * g_frame_time_sq;
            vars->knock.speed = aridia_bot_death_knock_speed * g_frame_time;
            vars->knock.rise_speed = aridia_bot_death_knock_lift * g_frame_time;
            vars->knock.end_speed = constructorbot_knockback_horizontal_target_speed_gp * g_frame_time;
            vars->knock.flags = 8 | 1;
            vars->knock.unk_3D = 0;
            InitKnockback(moby, knock,
                          fast_atan2(moby->pos.x - g_hero.motion.pos.f[0], moby->pos.y - g_hero.motion.pos.f[1]),
                          BOT_ANIM_DIES, 1, 0);
            vars->knock.top_anim_time = 6.5f;
            vars->knock.land_anim_time = 13.0f;
            moby->flags &= ~MOBY_IS_TARGET;
            vars->color_fade.color[0] = 250;
            moby->state = BOT_DIES;
        }
        StartColorFade(moby, &vars->color_fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    target = vars->target;
    if (target == 0 || *(s8 *)&target->state < 0 ||
        (target->oclass != MOBY_CLASS_MORPHORAY_CHICKEN && target->oclass != MOBY_CLASS_DECOY &&
         target->oclass != MOBY_CLASS_RATCHET) ||
        moby->state != BOT_ATTACKS) {
        FindNearestTargetMoby(moby, 14.0f, &lock);
        vars->target = lock.moby;
    }
    if (vars->target == 0) {
        vars->target = g_hero.moby;
    }
    StepColorFade(moby, &vars->color_fade);
}

/* ---- Elevators ---- */

extern unsigned char item_available_26 NOT_SDA; /* item_available[ITEM_TRESPASSER] */
extern LevelCuboid *aridia_cylinders MACRO_ADDR; /* the cylinders of the level */
extern float aridia_elevator_stop_offset SDATA(aridia_elevator_stop_offset);
extern float aridia_elevator_accel SDATA(aridia_elevator_accel);
extern float aridia_elevator_max_speed SDATA(aridia_elevator_max_speed);

/* Moby.state of an elevator */
enum ElevatorState {
    ELEVATOR_STARTS = 0,
    ELEVATOR_WAITS = 1, /* for the first ride */
    ELEVATOR_RESTS = 2, /* also comes when the hero is at its other end */
    ELEVATOR_MOVES = 3
};

/* An elevator (MOBY_CLASS_ELEVATOR_651). It goes from the top to the bottom of its cylinder; Moby.command is 1 when it
   is at the top, or on the way there. */
typedef struct ElevatorVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    MobyRide ride; /* 0x60 */
    s32 cylinder; /* 0xA0 */
    s32 starts_ready; /* 0xA4 1: in ELEVATOR_RESTS, 0: in ELEVATOR_WAITS */
    f32 goal; /* 0xA8 height */
    u8 pad_AC[4];
    f32 speed; /* 0xB0 per frame */
    s32 voice; /* 0xB4 -1 none */
    f32 ring_offset; /* 0xB8 how much higher the rings are than the cylinder */
} ElevatorVars;

extern void DrawRotatingQuadRing(Moby *);

#define ELEVATOR_CYLINDER(vars) (&aridia_cylinders[(vars)->cylinder])

/* An elevator: goes to its other end when the hero stands on it. One that waits for the first ride also goes when the
   hero has the Trespasser; one at rest comes when the hero is within 20 of it and at the height of its other end. On
   the way down it stops over the head of a hero. Light rings go round its shaft while it moves. */
void ElevatorUpdate(Moby *moby) {
    Vec4 step, old_rot, offset;
    ElevatorVars *vars = (ElevatorVars *)moby->pvars;
    Vec4f *pos = &moby->pos;
    Vec4f *rot = &moby->rot;

    FastVecScale(&step, pos, -1.0f);
    qcopy(&old_rot, rot);
    if (vars) {
        switch (moby->state) {
            case ELEVATOR_STARTS:
                offset.q = 0;
                offset.f[2] = 1.0f;
                vars->voice = -1;
                transform_vector_by_basis(&offset, &offset, ELEVATOR_CYLINDER(vars));
                vars->goal = offset.f[2] + ELEVATOR_CYLINDER(vars)->pos.f[2];
                moby->pos.z = offset.f[2] + ELEVATOR_CYLINDER(vars)->pos.f[2] + aridia_elevator_stop_offset;
                moby->command = 1;
                if (vars->starts_ready) {
                    moby->state = ELEVATOR_RESTS;
                } else {
                    moby->state = ELEVATOR_WAITS;
                }
                break;
            case ELEVATOR_RESTS:
                if (voice_is_playing(moby, vars->voice)) {
                    Sound_StopSlot(vars->voice);
                    vars->voice = -1;
                }
                if (vec_distance_xy(pos, &g_hero.motion.pos) < 20.0f) {
                    clear_vector(&offset);
                    if (moby->command) {
                        offset.f[2] = -1.0f;
                    } else {
                        offset.f[2] = 1.0f;
                    }
                    transform_vector(&offset, &offset, ELEVATOR_CYLINDER(vars));
                    offset.f[2] = offset.f[2] + ELEVATOR_CYLINDER(vars)->pos.f[2] + aridia_elevator_stop_offset;
                    if (absolute_float(g_hero.motion.pos.f[2] - offset.f[2]) < 1.0f) {
                        moby->command = (moby->command + 1) & 1;
                        vars->goal = offset.f[2];
                        vars->speed = 0.0f;
                        moby->state = ELEVATOR_MOVES;
                        break;
                    }
                }
                if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0) {
                    clear_vector(&offset);
                    if (moby->command) {
                        offset.f[2] = -1.0f;
                    } else {
                        offset.f[2] = 1.0f;
                    }
                    moby->command = (moby->command + 1) & 1;
                    transform_vector(&offset, &offset, ELEVATOR_CYLINDER(vars));
                    vars->goal = offset.f[2] + ELEVATOR_CYLINDER(vars)->pos.f[2] + aridia_elevator_stop_offset;
                    vars->speed = 0.0f;
                    moby->state = ELEVATOR_MOVES;
                }
                break;
            case ELEVATOR_WAITS:
                if ((g_hero.ground_moby == moby && g_hero.air_frames.s == 0) || item_available_26 != 0) {
                    clear_vector(&offset);
                    if (moby->command) {
                        offset.f[2] = -1.0f;
                    } else {
                        offset.f[2] = 1.0f;
                    }
                    moby->command = (moby->command + 1) & 1;
                    transform_vector(&offset, &offset, ELEVATOR_CYLINDER(vars));
                    vars->goal = offset.f[2] + ELEVATOR_CYLINDER(vars)->pos.f[2] + aridia_elevator_stop_offset;
                    vars->speed = 0.0f;
                    moby->state = ELEVATOR_MOVES;
                }
                break;
            case ELEVATOR_MOVES: {
                float *hero_middle = g_hero.motion.body_center.f;
                float moved;

                /* KEPT: hero_middle[-18] is g_hero.motion.pos.f[2]; the game reads it from here */
                if (!is_point_in_cylinder(hero_middle, vars->cylinder) ||
                    absolute_float(moby->pos.z - hero_middle[-18] - 2.0f) > 1.0f || moby->pos.z < vars->goal) {
                    moved = ApproachWithVelocity(
                        &moby->pos.z, vars->goal, &vars->speed, aridia_elevator_accel * g_frame_time_sq,
                        aridia_elevator_accel * g_frame_time_sq, aridia_elevator_max_speed * g_frame_time);
                } else {
                    /* the hero is 1 to 3 below it: it brakes, four times as fast as it starts */
                    moved = ApproachWithVelocity(
                        &moby->pos.z, moby->pos.z, &vars->speed, aridia_elevator_accel * 4.0f * g_frame_time_sq,
                        aridia_elevator_accel * 4.0f * g_frame_time_sq, aridia_elevator_max_speed * g_frame_time);
                }
                clear_vector(&offset);
                offset.f[2] = moved;
                get_moby_ride_from_poses(&vars->ride, &offset, &moby->rot, &moby->rot);
                if (offset.f[2] != 0.0f) {
                    if (!voice_is_playing(moby, vars->voice)) {
                        vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
                    }
                } else if (voice_is_playing(moby, vars->voice)) {
                    Sound_StopSlot(vars->voice);
                    vars->voice = -1;
                }
                if (moby->pos.z == vars->goal && (g_hero.ground_moby != moby || g_hero.air_frames.s != 0)) {
                    clear_vector(&vars->ride.step);
                    moby->state = ELEVATOR_RESTS;
                    break;
                }
                if (vars->speed != 0.0f) {
                    AddDrawCallback(DrawRotatingQuadRing, moby);
                }
                break;
            }
        }
        FastVecAdd(&step, &step, &moby->pos);
        get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
    }
}

extern float aridia_elevator_ring_spacing SDATA(aridia_elevator_ring_spacing);
extern float aridia_elevator_ring_radius SDATA(aridia_elevator_ring_radius);
extern float aridia_elevator_ring_half_height SDATA(aridia_elevator_ring_half_height);
/* The four parts of GS_REG_ALPHA. With the values of the game (0, 2, 0, 1) it is GS_BLEND_ADD. */
extern int level02_elevator_ring_blend_color_a_selector SDATA(level02_elevator_ring_blend_color_a_selector);
extern int level02_elevator_ring_blend_color_b_selector SDATA(level02_elevator_ring_blend_color_b_selector);
extern int level02_elevator_ring_blend_alpha_selector SDATA(level02_elevator_ring_blend_alpha_selector);
extern int level02_elevator_ring_blend_color_d_selector SDATA(level02_elevator_ring_blend_color_d_selector);
extern int level02_elevator_ring_zero_speed_color SDATA(level02_elevator_ring_zero_speed_color);
extern int level02_elevator_ring_max_speed_color SDATA(level02_elevator_ring_max_speed_color);
extern float aridia_elevator_ring_quad_angle SDATA(aridia_elevator_ring_quad_angle); /* degrees */
extern float level02_elevator_ring_segment_uvs[][2];

#define RING_TICKS 120 /* a ring turns 180 degrees in this time */
#define RING_STEP 0.02617991715669632f /* DEG(1.5), with the smaller pi of this file's older parts */

/* A matrix whose first three rows are the axes. */
typedef struct RingMatrix {
    f32 axis[3][4];
    f32 pos[4];
} RingMatrix;

/* Draws the light rings of an elevator that moves: one every 2 units from the bottom to the top of its shaft, each of
   24 pictures, that turn one way and the other in turns. The faster it goes, the brighter they are. */
void DrawRotatingQuadRing(Moby *moby) {
    WorldQuad quad;
    RingMatrix matrix;
    ElevatorVars *vars = (ElevatorVars *)moby->pvars;
    /* KEPT: the address is worked out in this order */
    LevelCuboid *cylinder = (LevelCuboid *)((vars->cylinder << 7) + (int)aridia_cylinders);
    float offset = vars->ring_offset;
    float bottom = cylinder->pos.f[2];
    float half = cylinder->axis[2].f[2];
    float top = bottom + half + offset;
    int color;
    float (*uv)[2];
    float (*corner)[4];
    float *v, *u;
    float radius, side, turn;
    int i, j, way, period;

    bottom = bottom - half;
    bottom += offset;
    color = FastTweenColor(level02_elevator_ring_zero_speed_color, level02_elevator_ring_max_speed_color,
                           absolute_float(vars->speed) / (aridia_elevator_max_speed * g_frame_time));
    copy_matrix_rotation(&matrix, &moby->rot_row0);
    qcopy(matrix.pos, &moby->pos);
    matrix.pos[2] = bottom;
    matrix.pos[3] = 1.0f;
    quad.tex0 = GetEffectTex(14);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = (long)(level02_elevator_ring_blend_color_a_selector) |
                 ((long)(level02_elevator_ring_blend_color_b_selector) << 2) |
                 ((long)(level02_elevator_ring_blend_alpha_selector) << 4) |
                 ((long)(level02_elevator_ring_blend_color_d_selector) << 6) | GS_BLEND_FIXED(128);
    quad.clamp = GS_CLAMP_REPEAT;
    uv = level02_elevator_ring_segment_uvs;
    corner = quad.corner;
    v = &quad.uv[0][1];
    u = &quad.uv[0][0];
    /* one picture, a bit wider at the top */
    for (i = 0; i < 4; i++) {
        *u = (*uv)[0];
        *v = (*uv)[1];
        if (i & 1) {
            (*corner)[2] = aridia_elevator_ring_half_height;
            radius = aridia_elevator_ring_radius;
        } else {
            (*corner)[2] = -aridia_elevator_ring_half_height;
            radius = aridia_elevator_ring_radius - 0.05f;
        }
        side = (float)(i >> 1);
        (*corner)[0] = FastCos(side * (aridia_elevator_ring_quad_angle * DEG_TO_RAD)) * radius;
        (*corner)[1] = FastSin(side * (aridia_elevator_ring_quad_angle * DEG_TO_RAD)) * radius;
        (*corner)[3] = 1.0f;
        v += 2;
        u += 2;
        uv++;
        corner++;
    }
    way = 1;
    if (matrix.pos[2] < top) {
        period = RING_TICKS;
        do {
            turn = (float)(aridia_frame_count % period) * RING_STEP;
            way = -way;
            for (j = 0; (float)j < 360.0f / aridia_elevator_ring_quad_angle; j++) {
                matrix.axis[0][0] = FastCos(
                    FastNormalizeAngle(((aridia_elevator_ring_quad_angle)*DEG_TO_RAD) * (float)j + turn * (float)way));
                matrix.axis[0][1] = FastSin(
                    FastNormalizeAngle(((aridia_elevator_ring_quad_angle)*DEG_TO_RAD) * (float)j + turn * (float)way));
                matrix.axis[0][2] = 0.0f;
                matrix.axis[1][0] = FastCos(FastNormalizeAngle(
                    ((aridia_elevator_ring_quad_angle)*DEG_TO_RAD) * (float)j + DEG(90) + turn * (float)way));
                matrix.axis[1][1] = FastSin(FastNormalizeAngle(
                    ((aridia_elevator_ring_quad_angle)*DEG_TO_RAD) * (float)j + DEG(90) + turn * (float)way));
                matrix.axis[1][2] = 0.0f;
                matrix.axis[2][2] = 1.0f;
                quad.color[3] = color;
                quad.color[2] = color;
                quad.color[1] = color;
                quad.color[0] = color;
                draw_world_quad(&quad, &matrix, 0);
            }
            matrix.pos[2] += aridia_elevator_ring_spacing;
        } while (matrix.pos[2] < top);
    }
}

/* ---- Bulldozer ---- */

/* Moby.seq of the bulldozer */
enum BulldozerAnim {
    BULLDOZER_ANIM_TO_POSE_1 = 0,
    BULLDOZER_ANIM_POSE_1 = 1,
    BULLDOZER_ANIM_TO_POSE_3 = 2,
    BULLDOZER_ANIM_POSE_3 = 3
};

/* A bulldozer in the background: two poses and the ways between them. Moby.command is a timer here: it stays in a pose
   for 3 to 4 seconds. */
void bulldozer_update(Moby *moby) {
    switch (moby->next_seq) {
        case BULLDOZER_ANIM_TO_POSE_1:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, BULLDOZER_ANIM_POSE_1, 0, 0);
                moby->command = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
            }
            break;
        case BULLDOZER_ANIM_TO_POSE_3:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, BULLDOZER_ANIM_POSE_3, 0, 0);
                moby->command = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
            }
            break;
        case BULLDOZER_ANIM_POSE_1:
            if (fast_dec_byte_timer(&moby->command) != 0 && moby->next_seq != BULLDOZER_ANIM_TO_POSE_3) {
                MobyBlendAnimation(moby, BULLDOZER_ANIM_TO_POSE_3, 0, 0);
            }
            break;
        case BULLDOZER_ANIM_POSE_3:
            if (fast_dec_byte_timer(&moby->command) != 0 && moby->next_seq != BULLDOZER_ANIM_TO_POSE_1) {
                MobyBlendAnimation(moby, BULLDOZER_ANIM_TO_POSE_1, 0, 0);
            }
            break;
    }
}

/* ---- Sand shark nest ---- */

extern void handle_sand_shark_nest_damage(Moby *moby);

extern Moby *select_inactive_group_sand_shark_for_nest(Moby *nest);

extern unsigned char help_stats_base[] NOT_SDA;

/* Moby.state of a nest */
enum SandSharkNestState {
    NEST_STARTS = 0,
    NEST_WAITS = 1, /* until its timer is over and a shark is ready */
    NEST_THROWS = 2, /* a shark out */
    NEST_IS_HIT = 3,
    NEST_DIES = 4
};

enum SandSharkNestAnim { NEST_ANIM_WAITS = 0, NEST_ANIM_THROWS = 1, NEST_ANIM_IS_HIT = 2, NEST_ANIM_DIES = 3 };

#define NEST_THROW_FRAME 12.0f
/* The classes of the pieces it breaks into */
#define NEST_PIECE_1 1764
#define NEST_PIECE_2 1765

/* A sand shark nest (MOBY_CLASS_SAND_SHARK_NEST) */
typedef struct SandSharkNestVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Knockback knock; /* 0x70 */
    s32 unk_D0; /* 0xD0 -1 in the level; no code reads it */
    s32 delay; /* 0xD4 ticks from one shark to the next */
    s32 timer; /* 0xD8 until the next shark */
    s32 unk_DC; /* 0xDC the same */
    s32 counter; /* 0xE0 the moby (Skid) that counts it, -1 none */
} SandSharkNestVars;

/* bolt_source_stats from the row of this level on. */
typedef struct NestBoltTable {
    u8 pad_00[512]; /* the levels before this one: 64 rows each */
    BoltSource row[1];
} NestBoltTable;

/* A sand shark nest: throws dead sharks of its group out again, as long as it stands. The more often the hero died in
   its mission, the longer it waits: 15 ticks more for each death; more than 20 deaths count as 20. The sharks take
   their bolts from it. */
void sand_shark_nest_update(Moby *moby) {
    SandSharkNestVars *vars = (SandSharkNestVars *)moby->pvars;
    handle_sand_shark_nest_damage(moby);
    if ((signed char)moby->state < 0) {
        return;
    }
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, aridia_camera_pos) < 28.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 22;
        }
    }
    switch (moby->state) {
        case NEST_STARTS: {
            unsigned short bolts = *(unsigned short *)&moby->bolts;
            unsigned char row = moby->bolt_source;
            int left = bolts - ((NestBoltTable *)bolt_source_stats)->row[row].bolts;
            moby->bolts = left;
            if ((short)left <= 0) {
                moby->bolts = 1;
            }
            moby->state = NEST_WAITS;
            vars->info.health = 3.0f;
            vars->info.max_health = 3;
            vars->info.morph = MORPH_ALLOWED;
            vars->timer = scale_ticks(vars->delay);
            if (vars->counter >= 0) {
                COUNTER_VARS(vars->counter)->nests += 1;
            }
            return;
        }
        case NEST_WAITS: {
            if (!fast_dec_timer(&vars->timer)) {
                return;
            }
            if (select_inactive_group_sand_shark_for_nest(moby) != 0) {
                moby->state = NEST_THROWS;
                if (moby->next_seq == NEST_ANIM_THROWS) {
                    return;
                }
                MobyBlendAnimation(moby, NEST_ANIM_THROWS, 0, scale_ticks(10));
                return;
            }
            vars->timer = scale_ticks(vars->delay);
            return;
        }
        case NEST_THROWS: {
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = NEST_WAITS;
                if (moby->next_seq == NEST_ANIM_WAITS) {
                    return;
                }
                MobyBlendAnimation(moby, NEST_ANIM_WAITS, 0, scale_ticks(10));
                return;
            }
            if (get_moby_anim_frame(moby) != NEST_THROW_FRAME) {
                return;
            }
            {
                int deaths = mission_death_counts[moby->mission];
                int extra_delay;
                int ticks;
                Moby *shark;
                SandSharkVars *shark_vars;
                float velocity[4];
                float position[4];
                if (deaths >= 21) {
                    deaths = 20;
                }
                extra_delay = scale_ticks(deaths * 15);
                ticks = scale_ticks(vars->delay + extra_delay);
                vars->timer = ticks;
                shark = select_inactive_group_sand_shark_for_nest(moby);
                if (shark == 0) {
                    return;
                }
                shark_vars = SHARK_VARS(shark);
                if (vars->counter >= 0) {
                    COUNTER_VARS(vars->counter)->sharks += 1;
                }
                qcopy(position, &moby->pos);
                position[2] = position[2] + 1.5f;
                FastVecSub(velocity, &shark_vars->home, &moby->pos);
                vec_set_length_xy(velocity, velocity, g_frame_time + g_frame_time);
                velocity[2] = g_frame_time * 6.0f;
                launch_sand_shark(shark, position, velocity);
            }
            return;
        }
        case NEST_IS_HIT: {
            step_moby_motion(moby, &vars->knock);
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED)) {
                return;
            }
            moby->state = NEST_WAITS;
            if (moby->next_seq == NEST_ANIM_WAITS) {
                return;
            }
            MobyBlendAnimation(moby, NEST_ANIM_WAITS, 0, scale_ticks(20));
            return;
        }
        case NEST_DIES: {
            float explosion_position[4];
            if (!(step_moby_motion(moby, &vars->knock) & KNOCK_ANIM_ENDED)) {
                return;
            }
            if (vars->counter >= 0) {
                ((SkidVars *)((Moby *)((vars->counter << 8) + aridia_mobys_gp))->pvars)->nests -= 1;
            }
            qcopy(explosion_position, &moby->pos);
            spawn_explosion(moby, &vars->info.velocity, explosion_position, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f,
                            -1, 15.0f, 1, 1, -1, 0);
            SpawnBreakFragment(moby, NEST_PIECE_1, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec, aridia_zero_vec,
                               aridia_zero_vec);
            SpawnBreakFragment(moby, NEST_PIECE_1, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec, aridia_zero_vec,
                               aridia_zero_vec);
            SpawnBreakFragment(moby, NEST_PIECE_2, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec, aridia_zero_vec,
                               aridia_zero_vec);
            SpawnBreakFragment(moby, NEST_PIECE_2, &moby->pos, &moby->rot, 0, 0, 0.0f, aridia_zero_vec, aridia_zero_vec,
                               aridia_zero_vec);
            DeleteMoby(moby);
            return;
        }
    }
}

/* A nest takes hits: it shakes, or dies. Fire kills it at once. The Morph-o-Ray removes it. */
void handle_sand_shark_nest_damage(Moby *moby) {
    SandSharkNestVars *vars = (SandSharkNestVars *)moby->pvars;
    float push[4];
    int result;
    float damage;
    float hit_yaw;
    float death_yaw;
    HitMessage *hit;
    damage = 0.0f;
    if (vars->info.morph == MORPH_DONE) {
        vars->info.morph = MORPH_ALLOWED;
        if (vars->counter >= 0) {
            COUNTER_VARS(vars->counter)->nests -= 1;
        }
        DeleteMoby(moby);
        return;
    }
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (hit != 0 && result != HIT_RESULT_NONE && moby->state != NEST_DIES) {
        if (result == HIT_RESULT_FIRE) {
            vars->info.health = 0.0f;
        } else {
            vars->info.health -= damage;
        }
        vars->knock.flags = KNOCK_NO_TURN;
        if (0.0f < vars->info.health) {
            {
                float speed = g_frame_time * 4.0f;
                float rise_speed = g_frame_time * 3.0f;
                vars->knock.speed = speed;
                vars->knock.rise_speed = rise_speed;
            }
            COPY_QUAD(push, &hit->push);
            split_hit_push(push, &hit_yaw, &vars->knock.speed, &vars->knock.rise_speed);
            InitKnockback(moby, &vars->knock, hit_yaw, NEST_ANIM_DIES, 1, 0);
            if (1.0f <= damage) {
                vars->color_fade.color[0] = 120;
                moby->state = NEST_IS_HIT;
                MobyBlendAnimation(moby, NEST_ANIM_IS_HIT, 0, 0);
            } else {
                vars->color_fade.color[0] = 120;
            }
        } else {
            moby->flags &= ~MOBY_IS_TARGET;
            vars->color_fade.color[0] = 250;
            moby->state = NEST_DIES;
            {
                float speed = g_frame_time * 11.0f;
                float rise_speed = g_frame_time * 3.0f;
                vars->knock.rise_speed = rise_speed;
                vars->knock.speed = speed;
            }
            COPY_QUAD(push, &hit->push);
            split_hit_push(push, &death_yaw, &vars->knock.speed, &vars->knock.rise_speed);
            InitKnockback(moby, &vars->knock, death_yaw, NEST_ANIM_DIES, 1, 0);
            vars->knock.top_anim_time = 9.0f;
            vars->knock.land_anim_time = 19.0f;
            if (moby->next_seq != NEST_ANIM_DIES) {
                MobyBlendAnimation(moby, NEST_ANIM_DIES, 0, 0);
            }
            SetDeathBits(moby, 0, -1);
        }
        StartColorFade(moby, &vars->color_fade);
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color_fade);
    fast_dec_byte_timer(&moby->command); /* KEPT: nothing in this file sets or reads it for a nest */
}

/* The first shark of the nest's group that waits for it, 0 none. It becomes the nest's child, gets no more bolts than
   the nest has, and takes them from it; the nest keeps at least one. KEPT: a nest calls it twice for each throw, once
   to see if there is one, so it pays twice. */
Moby *select_inactive_group_sand_shark_for_nest(Moby *nest) {
    short *member;
    Moby *shark;
    Moby *mobys;
    if (nest->group == MOBY_NO_GROUP) {
        return 0;
    }
    member = aridia_moby_groups[nest->group];
    mobys = (Moby *)aridia_mobys;
    do {
        int i = GROUP_MOBY(*(unsigned short *)member);
        if (mobys[i].oclass == MOBY_CLASS_SAND_SHARK && mobys[i].state == SHARK_WAITS_FOR_NEST) {
            mobys[i].parent = nest;
            if (nest->bolts < mobys[i].bolts) {
                mobys[i].bolts = nest->bolts;
            }
            shark = LEVEL_MOBY_2(i);
            nest->bolts -= shark->bolts;
            if (nest->bolts <= 0) {
                nest->bolts = 1;
            }
            return shark;
        }
    } while (*member++ >= 0);
    return 0;
}
/* The end of select_inactive_group_sand_shark_for_nest: that jumps here in the game, so the split took it for
   functions. */
INCLUDE_ASM("asm/overlays", func_L02_002DE6FC);
INCLUDE_ASM("asm/overlays", func_L02_002DE798);

/* ---- Grab crane and platforms ---- */

/* Moby.seq of the grab crane */
enum GrabCraneAnim {
    GRAB_CRANE_ANIM_GOES = 0,
    GRAB_CRANE_ANIM_AT_END = 2,
    GRAB_CRANE_ANIM_GOES_BACK = 3,
    GRAB_CRANE_ANIM_IS_BACK = 7
};

/* The grab crane in the background: goes to one end, stays there for 1 to 3 seconds, and goes back. Moby.command is
   the timer. */
void grab_crane_update(Moby *moby) {
    switch (moby->next_seq) {
        case GRAB_CRANE_ANIM_GOES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, GRAB_CRANE_ANIM_AT_END, 0, scale_ticks(5));
                moby->command = truncate_float_to_s32(scale_frames(random_float_between(60.0f, 180.0f)));
            }
            break;
        case GRAB_CRANE_ANIM_AT_END:
            if (fast_dec_byte_timer(&moby->command)) {
                if (moby->next_seq != GRAB_CRANE_ANIM_GOES_BACK) {
                    MobyBlendAnimation(moby, GRAB_CRANE_ANIM_GOES_BACK, 0, scale_ticks(5));
                }
            }
            break;
        case GRAB_CRANE_ANIM_GOES_BACK:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                MobyBlendAnimation(moby, GRAB_CRANE_ANIM_IS_BACK, 0, scale_ticks(5));
                moby->command = truncate_float_to_s32(scale_frames(random_float_between(60.0f, 180.0f)));
            }
            break;
        case GRAB_CRANE_ANIM_IS_BACK:
            if (fast_dec_byte_timer(&moby->command)) {
                if (moby->next_seq != GRAB_CRANE_ANIM_GOES) {
                    MobyBlendAnimation(moby, GRAB_CRANE_ANIM_GOES, 0, scale_ticks(5));
                }
            }
            break;
    }
}

/* A platform that turns (MOBY_CLASS_PLATFORM_707 and _734). */
typedef struct RotatePlatformVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
} RotatePlatformVars;

/* A platform that turns by 5 degrees a second, with who stands on it. */
void RotatePlatformUpdate(Moby *moby) {
    Vec4 step;
    Vec4 old_rot;
    RotatePlatformVars *vars = (RotatePlatformVars *)moby->pvars;
    qzero(&step);
    qcopy(&old_rot, &moby->rot);
    moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * DEG(5));
    get_moby_ride_from_poses(&vars->ride, &step, &old_rot, &moby->rot);
}

/* ---- Transport pod ---- */

extern float transport_pod_max_speed SDATA(transport_pod_max_speed);
extern float transport_pod_accel SDATA(transport_pod_accel);
extern s32 g_current_level_index MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern char hero_globals_base[];
extern MoveUsage usage_stats[];
extern void advance_transport_pod_rails_to_offsets(Moby *);
extern void snap_transport_pod_rails_to_offsets(Moby *);
/* All 0 in the data, and nothing sets them: the first three are for POD_TEST_STARTS and after, the last one marks the
   path with numbers. */
extern float transport_pod_configured_rail_a_height_offset_gp SDATA(transport_pod_configured_rail_a_height_offset_gp);
extern float transport_pod_configured_rail_b_height_offset_gp SDATA(transport_pod_configured_rail_b_height_offset_gp);
extern float transport_pod_rail_cycle_enabled_gp SDATA(transport_pod_rail_cycle_enabled_gp);
extern float transport_pod_path_markers_enabled_gp SDATA(transport_pod_path_markers_enabled_gp);
/* The arguments of pose_camera_set_springs, in order */
extern float transport_pod_camera_pos_damping SDATA(transport_pod_camera_pos_damping);
extern float transport_pod_camera_pos_stiffness SDATA(transport_pod_camera_pos_stiffness);
extern float transport_pod_camera_pos_max_speed SDATA(transport_pod_camera_pos_max_speed);
extern float transport_pod_camera_turn_damping SDATA(transport_pod_camera_turn_damping);
extern float transport_pod_camera_turn_stiffness SDATA(transport_pod_camera_turn_stiffness);
extern float transport_pod_camera_turn_max_speed SDATA(transport_pod_camera_turn_max_speed);
typedef float FloatVec4[4] __attribute__((aligned(16)));

/* The Transport Pod (MOBY_CLASS_TRANSPORT_POD). Moby.command says at which stop it is: 0 or 1. */
typedef struct TransportPodVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    s32 stop_0; /* 0x60 cuboid: where the pod is when it is up, and how the hero stands on it */
    s32 stop_1; /* 0x64 */
    s32 path; /* 0x68 of the camera, from stop 1 to stop 0 */
    u8 pad_6C[4];
    s32 hatch[4]; /* 0x70 mobys: the two halves of the hatch over stop 0, then those over stop 1 */
    s32 timer; /* 0x80 */
    Moby *rail[2]; /* 0x84 two parts round the pod, that it makes itself */
    f32 rail_speed[2]; /* 0x8C */
    f32 rail_offset[2]; /* 0x94 the height each goes to, above the pod */
    f32 speed; /* 0x9C of the pod, up or down */
    s32 camera_goal; /* 0xA0 point of the path */
    f32 camera_point; /* 0xA4 */
    f32 camera_speed; /* 0xA8 points per frame */
    s32 ride_timer; /* 0xAC the hero must be in place before it ends */
    f32 camera_max_speed; /* 0xB0 */
    f32 camera_accel; /* 0xB4 */
} TransportPodVars;

/* Moby.state of the pod */
enum TransportPodState {
    POD_STARTS = 0,
    POD_WAITS_FOR_MISSION = 1, /* below stop 1 */
    POD_HATCHES_OPEN = 2, /* at both stops */
    POD_RISES = 3,
    POD_OPENS = 4, /* the rails go apart */
    POD_WAITS = 5, /* for the hero, here or at the other stop */
    POD_HERO_BOARDS = 6, /* the hero walks to its middle */
    POD_CLOSES = 7,
    POD_LEAVES = 8, /* goes down, then is at the other stop */
    POD_TRAVELS = 9, /* only the camera does, along the path */
    POD_ARRIVES = 10, /* rises there */
    POD_OPENS_AT_END = 11,
    POD_RISES_SLOWLY = 12, /* nothing sets it */
    POD_WAITS_FOR_EXIT = 13, /* until the hero steps off */
    /* Nothing sets the first one, so these never run: they move the rails to two heights from the data, or open and
       close them in turn. */
    POD_TEST_STARTS = 14,
    POD_TEST_OFFSETS = 15,
    POD_TEST_OPENS = 16,
    POD_TEST_CLOSES = 17
};

/* Moby.command of the pod: the stop where it is, or will come up */
enum TransportPodStop { POD_AT_STOP_0 = 0, POD_AT_STOP_1 = 1 };

#define POD_DEPTH 6.0f /* how far it goes below a stop */
#define POD_CALL_DISTANCE 16.0f /* the hero this near to the other stop calls it */
#define RAILS_CLOSED_DEPTH 1.0f /* both are this much below the pod's position then */
#define RAIL_A_OPEN_HEIGHT 2.0f
#define RAIL_B_OPEN_DEPTH 4.0f

/* get_hero_target_pose_status */
#define TARGET_POSE_NONE 0
#define TARGET_POSE_REACHED 2

/* KEPT: the address is worked out in this order. */
#define POD_STOP(n) ((LevelCuboid *)(((n) << 7) + (int)aridia_cuboids))
#define POD_HATCH(n) ((Moby *)((char *)aridia_mobys + ((n) << 8)))
#define HERO_POS ((float *)hero_pos)
#define HERO_BASE ((struct Hero *)VIA_BASE(g_hero))

/* The Transport Pod: takes the hero from one stop to the other, below the ground. It is hidden under its hatch until
   its mission is done. When the hero steps on it, it closes, goes down, and is at the other stop at once, with the
   hero; only the camera flies the whole way, along a path. With the hero near the other stop it comes by itself. */
void transport_pod_update(Moby *moby) {
    TransportPodVars *vars = (TransportPodVars *)moby->pvars;
    int i;
    int *path;
    int limit;
    int elapsed;
    float s;
    FloatVec4 step;
    FloatVec4 old_rot;
    FloatVec4 a;
    FloatVec4 b;
    FloatVec4 camera_pos;
    FloatVec4 camera_rot;

    FastVecScale(step, &moby->pos, -1.0f);
    qcopy(old_rot, &moby->rot);
    if ((transport_pod_path_markers_enabled_gp) != 0.0f) {
        for (i = 0; i < ARIDIA_PATH(vars->path)->count; i++) {
            qcopy(a, &ARIDIA_PATH(vars->path)->points[i]);
            spawn_number_particle(a, moby, 4, 0x800000FF, 127, 2, 255, 0.1f);
        }
    }
    switch (moby->state) {
        /* Once: below stop 1, with its two rails. */
        case POD_STARTS:
            moby->update_dist = 255;
            moby->command = POD_AT_STOP_1;
            qcopy(&moby->pos, &POD_STOP(vars->stop_1)->pos);
            moby->state = POD_WAITS_FOR_MISSION;
            moby->pos.z -= POD_DEPTH;
            vars->rail[0] = CreateMoby(MOBY_CLASS_TRANSPORT_POD_RAIL_1057);
            vars->rail[0]->draw_dist = 64;
            vars->rail[0]->visible = 1;
            vars->rail[0]->light = moby->light;
            vars->rail[0]->flags = moby->flags;
            qcopy_nc(&vars->rail[0]->pos, &moby->pos);
            qcopy_nc(&vars->rail[0]->rot, &moby->rot);
            vars->rail[1] = CreateMoby(MOBY_CLASS_TRANSPORT_POD_RAIL_1058);
            vars->rail[1]->draw_dist = 64;
            vars->rail[1]->visible = 1;
            vars->rail[1]->light = moby->light;
            vars->rail[1]->flags = moby->flags;
            qcopy_nc(&vars->rail[1]->pos, &moby->pos);
            qcopy_nc(&vars->rail[1]->rot, &moby->rot);
            vars->rail_offset[0] = -RAILS_CLOSED_DEPTH;
            vars->rail_offset[1] = -RAILS_CLOSED_DEPTH;
            vars->camera_accel = g_frame_time_sq * 0.1f * (float)ARIDIA_PATH(vars->path)->count;
            vars->camera_max_speed = g_frame_time * 0.3f * (float)ARIDIA_PATH(vars->path)->count;
            snap_transport_pod_rails_to_offsets(moby);
            break;
        /* Until its mission is done. */
        case POD_WAITS_FOR_MISSION:
            if (((unsigned char *)VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] ==
                MISSION_DONE) {
                vars->timer = scale_ticks(30);
                moby->state = POD_HATCHES_OPEN;
            }
            break;
        /* The four halves of the two hatches go apart for half a second. */
        case POD_HATCHES_OPEN:
            s = g_frame_time * 5.0f;
            vec_scale_to_length(a, &POD_HATCH(vars->hatch[0])->rot_row0, -s);
            FastVecAdd(&POD_HATCH(vars->hatch[0])->pos, &POD_HATCH(vars->hatch[0])->pos, a);
            vec_scale_to_length(a, &POD_HATCH(vars->hatch[1])->rot_row0, s);
            FastVecAdd(&POD_HATCH(vars->hatch[1])->pos, &POD_HATCH(vars->hatch[1])->pos, a);
            vec_scale_to_length(a, &POD_HATCH(vars->hatch[2])->rot_row0, -s);
            FastVecAdd(&POD_HATCH(vars->hatch[2])->pos, &POD_HATCH(vars->hatch[2])->pos, a);
            vec_scale_to_length(a, &POD_HATCH(vars->hatch[3])->rot_row0, s);
            FastVecAdd(&POD_HATCH(vars->hatch[3])->pos, &POD_HATCH(vars->hatch[3])->pos, a);
            moby_build_matrix(POD_HATCH(vars->hatch[0]));
            moby_build_matrix(POD_HATCH(vars->hatch[1]));
            moby_build_matrix(POD_HATCH(vars->hatch[2]));
            moby_build_matrix(POD_HATCH(vars->hatch[3]));
            if (fast_dec_timer(&vars->timer)) {
                moby->state = POD_RISES;
                Moby_PlaySound(1, 0, moby);
            }
            break;
        /* Rises to the height of the stops. */
        case POD_RISES:
            /* the height of stop 0 is used for both: they are at the same one */
            ApproachWithVelocity(&moby->pos.z, POD_STOP(vars->stop_0)->pos.f[2], &vars->speed,
                                 (transport_pod_accel)*g_frame_time_sq, (transport_pod_accel)*g_frame_time_sq,
                                 (transport_pod_max_speed)*g_frame_time);
            snap_transport_pod_rails_to_offsets(moby);
            if (POD_STOP(vars->stop_0)->pos.f[2] - 0.0001f <= moby->pos.z) {
                moby->state = POD_OPENS;
                Moby_PlaySound(0, 0, moby);
            }
            break;
        /* The rails go apart. Then the hero can step on it. */
        case POD_OPENS:
            vars->rail_offset[0] = RAIL_A_OPEN_HEIGHT;
            vars->rail_offset[1] = -RAIL_B_OPEN_DEPTH;
            advance_transport_pod_rails_to_offsets(moby);
            if (absolute_float(vars->rail[0]->pos.z - moby->pos.z - RAIL_A_OPEN_HEIGHT) < 0.0001f &&
                absolute_float(vars->rail[1]->pos.z - moby->pos.z + RAIL_B_OPEN_DEPTH) < 0.0001f) {
                moby->state = POD_WAITS;
            }
            break;
        /* At the stop. Goes to the other one, below the ground, when the hero is near that; or takes the hero who
           stands on it. */
        case POD_WAITS:
            if (moby->command == POD_AT_STOP_0 &&
                vec_distance_xy(HERO_POS, &aridia_cuboids[vars->stop_1].pos) < POD_CALL_DISTANCE) {
                qcopy(&moby->pos, &POD_STOP(vars->stop_1)->pos);
                moby->pos.z -= POD_DEPTH;
                vars->rail_offset[0] = -RAILS_CLOSED_DEPTH;
                vars->rail_offset[1] = -RAILS_CLOSED_DEPTH;
                snap_transport_pod_rails_to_offsets(moby);
                moby->state = POD_RISES;
                moby->command = POD_AT_STOP_1;
                Moby_PlaySound(1, 0, moby);
            } else if (moby->command == POD_AT_STOP_1 &&
                       vec_distance_xy(HERO_POS, &aridia_cuboids[vars->stop_0].pos) < POD_CALL_DISTANCE) {
                qcopy(&moby->pos, &POD_STOP(vars->stop_0)->pos);
                moby->pos.z -= POD_DEPTH;
                vars->rail_offset[0] = -RAILS_CLOSED_DEPTH;
                vars->rail_offset[1] = -RAILS_CLOSED_DEPTH;
                snap_transport_pod_rails_to_offsets(moby);
                moby->command = POD_AT_STOP_0;
                moby->state = POD_RISES;
                Moby_PlaySound(1, 0, moby);
            } else if (HERO_BASE->ground_moby == moby && HERO_BASE->air_frames.s == 0 &&
                       HERO_BASE->vehicle_mode == HERO_AS_RATCHET) {
                /* the camera goes to the end of the path that is here, and looks at a place 2 above the pod */
                qcopy(b, &moby->pos);
                b[2] += 2.0f;
                if (moby->command == POD_AT_STOP_0) {
                    vars->camera_goal = 0;
                    vars->camera_point = (float)(ARIDIA_PATH(vars->path)->count - 1);
                    qcopy_nc(a, &POD_STOP(vars->stop_0)->rot);
                    qcopy(camera_pos, &ARIDIA_PATH(vars->path)->points[truncate_float_to_s32(vars->camera_point)]);
                    clear_vector(camera_rot);
                    camera_rot[2] = fast_atan2(b[0] - camera_pos[0], b[1] - camera_pos[1]);
                    camera_rot[1] = -fast_atan2(vec_distance_xy(camera_pos, b), b[2] - camera_pos[2]);
                } else {
                    vars->camera_goal = ARIDIA_PATH(vars->path)->count - 1;
                    vars->camera_point = 0.0f;
                    qcopy_nc(a, &POD_STOP(vars->stop_1)->rot);
                    qcopy(camera_pos, &ARIDIA_PATH(vars->path)->points[truncate_float_to_s32(vars->camera_point)]);
                    clear_vector(camera_rot);
                    camera_rot[2] = fast_atan2(b[0] - camera_pos[0], b[1] - camera_pos[1]);
                    camera_rot[1] = -fast_atan2(vec_distance_xy(camera_pos, b), b[2] - camera_pos[2]);
                }
                moby->state = POD_HERO_BOARDS;
                vars->ride_timer = scale_ticks(180);
                request_hero_target_pose(&moby->pos, 0, a[2]);
                pose_camera_start(aridia_camera_pos, aridia_camera_pos + 16, POSE_CAMERA_ORBIT, scale_ticks(240), 0);
                pose_camera_set_springs((transport_pod_camera_pos_damping), (transport_pod_camera_pos_stiffness),
                                        (transport_pod_camera_pos_max_speed), (transport_pod_camera_turn_damping),
                                        (transport_pod_camera_turn_stiffness), (transport_pod_camera_turn_max_speed));
                set_camera_position(camera_pos);
                set_camera_rotation(camera_rot);
            }
            break;
        /* Closes when the hero is in its middle. After 3 seconds without that it gives up. */
        case POD_HERO_BOARDS: {
            int walk = get_hero_target_pose_status();
            if (walk == TARGET_POSE_REACHED) {
                moby->state = POD_CLOSES;
                Moby_PlaySound(2, 0, moby);
                l02_HeroEnterMoveState(HERO_STATE_STAND_STILL, 0);
            } else if (walk == TARGET_POSE_NONE) {
                pose_camera_end(2);
                moby->state = POD_WAITS_FOR_EXIT;
            } else if (fast_dec_timer(&vars->ride_timer)) {
                pose_camera_end(2);
                moby->state = POD_WAITS_FOR_EXIT;
                enter_hero_idle_or_stop();
            }
            break;
        }
        /* The rails come together. */
        case POD_CLOSES:
            vars->rail_offset[0] = -RAILS_CLOSED_DEPTH;
            vars->rail_offset[1] = -RAILS_CLOSED_DEPTH;
            advance_transport_pod_rails_to_offsets(moby);
            if (absolute_float(vars->rail[0]->pos.z - moby->pos.z + RAILS_CLOSED_DEPTH) < 0.01f &&
                absolute_float(vars->rail[1]->pos.z - moby->pos.z + RAILS_CLOSED_DEPTH) < 0.01f) {
                moby->state = POD_LEAVES;
            }
            break;
        /* Goes down. At the bottom it and the hero are put to the other stop. */
        case POD_LEAVES:
            ApproachWithVelocity(&moby->pos.z, POD_STOP(vars->stop_0)->pos.f[2] - POD_DEPTH, &vars->speed,
                                 (transport_pod_accel)*g_frame_time_sq, (transport_pod_accel)*g_frame_time_sq,
                                 (transport_pod_max_speed)*g_frame_time);
            snap_transport_pod_rails_to_offsets(moby);
            if (moby->pos.z < POD_STOP(vars->stop_0)->pos.f[2] - 5.999f) {
                if (moby->command == POD_AT_STOP_0) {
                    moby->command = POD_AT_STOP_1;
                    qcopy_nc(&moby->pos, &POD_STOP(vars->stop_1)->pos);
                    qcopy_nc(camera_pos, &POD_STOP(vars->stop_1)->rot); /* of the hero, here */
                    FastVecSub(a, &aridia_cuboids[vars->stop_1].pos, &aridia_cuboids[vars->stop_0].pos);
                } else {
                    moby->command = POD_AT_STOP_0;
                    qcopy_nc(&moby->pos, &POD_STOP(vars->stop_0)->pos);
                    qcopy_nc(camera_pos, &POD_STOP(vars->stop_0)->rot);
                    FastVecSub(a, &aridia_cuboids[vars->stop_0].pos, &aridia_cuboids[vars->stop_1].pos);
                }
                moby->pos.z -= POD_DEPTH;
                FastVecAdd(b, HERO_POS, a);
                place_hero(b, camera_pos, HERO_STATE_STAND_STILL, 0);
                vars->speed = -vars->speed;
                moby->state = POD_TRAVELS;
                pose_camera_change_mode(POSE_CAMERA_EASE, scale_ticks(180));
            }
            break;
        /* The camera flies along the path and looks at a place above the pod. */
        case POD_TRAVELS:
            ApproachWithVelocity(&vars->camera_point, (float)vars->camera_goal, &vars->camera_speed, vars->camera_accel,
                                 vars->camera_accel, vars->camera_max_speed);
            if (vars->camera_goal != 0 ? (float)vars->camera_goal <= vars->camera_point
                                       : vars->camera_point <= (float)vars->camera_goal) {
                moby->state = POD_ARRIVES;
            }
            sample_camera_path(vars->camera_point, ARIDIA_PATH(vars->path), 0, camera_pos, b, 0);
            qcopy(a, &moby->pos);
            a[2] += 8.0f;
            clear_vector(b);
            b[2] = fast_atan2(a[0] - camera_pos[0], a[1] - camera_pos[1]);
            b[1] = -fast_atan2(vec_distance_xy(camera_pos, a), a[2] - camera_pos[2]);
            set_camera_position(camera_pos);
            set_camera_rotation(b);
            break;
        /* Rises with the hero. */
        case POD_ARRIVES:
            ApproachWithVelocity(&moby->pos.z, POD_STOP(vars->stop_0)->pos.f[2], &vars->speed,
                                 (transport_pod_accel)*g_frame_time_sq, (transport_pod_accel)*g_frame_time_sq,
                                 (transport_pod_max_speed)*g_frame_time);
            snap_transport_pod_rails_to_offsets(moby);
            if (POD_STOP(vars->stop_0)->pos.f[2] <= moby->pos.z) {
                moby->state = POD_OPENS_AT_END;
                Moby_PlaySound(0, 0, moby);
            }
            break;
        /* The rails go apart and the hero can move again. */
        case POD_OPENS_AT_END:
            vars->rail_offset[0] = RAIL_A_OPEN_HEIGHT;
            vars->rail_offset[1] = -RAIL_B_OPEN_DEPTH;
            advance_transport_pod_rails_to_offsets(moby);
            if (absolute_float(vars->rail[0]->pos.z - moby->pos.z - RAIL_A_OPEN_HEIGHT) < 0.01f &&
                absolute_float(vars->rail[1]->pos.z - moby->pos.z + RAIL_B_OPEN_DEPTH) < 0.01f) {
                /* the hint about the map: an hour of play since the last frame in a level that has its map
                   (USAGE_MAP), and not told on this level */
                elapsed = scale_ticks(gameplay_event_frame_count) - usage_stats[USAGE_MAP].last_time * USAGE_TIME_UNIT;
                limit = scale_ticks(3600) * 60.0f;
                if (!(limit < elapsed) ||
                    ((unsigned int)((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_MAP_WHEN_LOST].level_mask &
                     (1 << g_current_level_index))) {
                } else {
                    help_request(HELP_MAP_WHEN_LOST, HELP_RECORD_MAP_WHEN_LOST);
                }
                moby->state = POD_WAITS_FOR_EXIT;
                pose_camera_end(2);
                l02_HeroEnterMoveState(HERO_STATE_IDLE, 1);
            }
            break;
        /* As POD_RISES at one speed. */
        case POD_RISES_SLOWLY:
            moby->pos.z += g_frame_time * 4.0f;
            if (POD_STOP(vars->stop_0)->pos.f[2] <= moby->pos.z) {
                moby->state = POD_WAITS;
            }
            break;
        /* Until the hero has stepped off, or it would take them back at once. */
        case POD_WAITS_FOR_EXIT:
            if (HERO_BASE->ground_moby != moby) {
                moby->state = POD_WAITS;
            }
            break;
        /* The four states for the test. */
        case POD_TEST_STARTS:
            vars->rail[0] = CreateMoby(MOBY_CLASS_TRANSPORT_POD_RAIL_1057);
            vars->rail[0]->draw_dist = 64;
            vars->rail[0]->visible = 1;
            vars->rail[0]->light = moby->light;
            vars->rail[0]->flags = moby->flags;
            qcopy_nc(&vars->rail[0]->pos, &moby->pos);
            qcopy_nc(&vars->rail[0]->rot, &moby->rot);
            vars->rail[1] = CreateMoby(MOBY_CLASS_TRANSPORT_POD_RAIL_1058);
            vars->rail[1]->draw_dist = 64;
            vars->rail[1]->visible = 1;
            vars->rail[1]->light = moby->light;
            vars->rail[1]->flags = moby->flags;
            qcopy_nc(&vars->rail[1]->pos, &moby->pos);
            qcopy_nc(&vars->rail[1]->rot, &moby->rot);
            moby->state = POD_TEST_OFFSETS;
            break;
        case POD_TEST_OFFSETS: {
            float offset_a = (transport_pod_configured_rail_a_height_offset_gp),
                  offset_b = (transport_pod_configured_rail_b_height_offset_gp);
            vars->rail_offset[0] = offset_a;
            vars->rail_offset[1] = offset_b;
        }
            advance_transport_pod_rails_to_offsets(moby);
            if ((transport_pod_rail_cycle_enabled_gp) != 0.0f) {
                moby->state = POD_TEST_OPENS;
            }
            break;
        case POD_TEST_OPENS:
            vars->rail_offset[0] = RAIL_A_OPEN_HEIGHT;
            vars->rail_offset[1] = -RAIL_B_OPEN_DEPTH;
            advance_transport_pod_rails_to_offsets(moby);
            if ((transport_pod_rail_cycle_enabled_gp) == 0.0f) {
                moby->state = POD_TEST_OFFSETS;
            } else if (absolute_float(vars->rail[0]->pos.z - moby->pos.z - RAIL_A_OPEN_HEIGHT) < 0.01f &&
                       absolute_float(vars->rail[1]->pos.z - moby->pos.z + RAIL_B_OPEN_DEPTH) < 0.01f) {
                moby->state = POD_TEST_CLOSES;
            }
            break;
        case POD_TEST_CLOSES:
            vars->rail_offset[0] = -RAILS_CLOSED_DEPTH;
            vars->rail_offset[1] = -RAILS_CLOSED_DEPTH;
            advance_transport_pod_rails_to_offsets(moby);
            if ((transport_pod_rail_cycle_enabled_gp) == 0.0f) {
                moby->state = POD_TEST_OFFSETS;
            } else if (absolute_float(vars->rail[0]->pos.z - moby->pos.z + RAILS_CLOSED_DEPTH) < 0.01f &&
                       absolute_float(vars->rail[1]->pos.z - moby->pos.z + RAILS_CLOSED_DEPTH) < 0.01f) {
                moby->state = POD_TEST_OPENS;
            }
            break;
    }
    /* the hero rides with it, but not when it jumps to a stop: place_hero does that */
    FastVecAdd(step, step, &moby->pos);
    if (FastVecLength(step) > 4.0f) {
        clear_vector(step);
    }
    get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
}

extern float transport_pod_rail_vertical_deceleration_gp SDATA(transport_pod_rail_vertical_deceleration_gp);
extern float transport_pod_rail_rotation_degrees_per_height_unit_gp
    SDATA(transport_pod_rail_rotation_degrees_per_height_unit_gp);

/* Moves the rails towards their heights. They turn as they go up and down, like a screw: 56 degrees per unit. */
void advance_transport_pod_rails_to_offsets(Moby *moby) {
    TransportPodVars *vars = (TransportPodVars *)moby->pvars;
    ApproachWithVelocity(&vars->rail[0]->pos.z, moby->pos.z + vars->rail_offset[0], &vars->rail_speed[0],
                         transport_pod_accel * g_frame_time_sq,
                         transport_pod_rail_vertical_deceleration_gp * g_frame_time_sq,
                         transport_pod_max_speed * g_frame_time);
    ApproachWithVelocity(&vars->rail[1]->pos.z, moby->pos.z + vars->rail_offset[1], &vars->rail_speed[1],
                         transport_pod_accel * g_frame_time_sq,
                         transport_pod_rail_vertical_deceleration_gp * g_frame_time_sq,
                         transport_pod_max_speed * g_frame_time);
    {
        float yaw = FastAddRots(moby->rot.z, (vars->rail[0]->pos.z - moby->pos.z) *
                                                 transport_pod_rail_rotation_degrees_per_height_unit_gp * DEG_TO_RAD);
        float turn = transport_pod_rail_rotation_degrees_per_height_unit_gp;
        vars->rail[0]->rot.z = yaw;
        vars->rail[1]->rot.z = FastAddRots(moby->rot.z, (vars->rail[1]->pos.z - moby->pos.z) * turn * DEG_TO_RAD);
    }
    moby_build_matrix(vars->rail[0]);
    moby_build_matrix(vars->rail[1]);
}

/* Puts the rails at their heights at once. */
void snap_transport_pod_rails_to_offsets(Moby *moby) {
    TransportPodVars *vars = (TransportPodVars *)moby->pvars;
    Moby *rail = vars->rail[0];
    float turn, turn_b;
    float yaw;
    qcopy(&rail->pos, &moby->pos);
    qcopy(&vars->rail[1]->pos, &moby->pos);
    turn = transport_pod_rail_rotation_degrees_per_height_unit_gp;
    rail->pos.z = moby->pos.z + vars->rail_offset[0];
    *(int *)&vars->rail_speed[0] = 0; /* KEPT: 0 as an int */
    vars->rail[1]->pos.z = moby->pos.z + vars->rail_offset[1];
    *(int *)&vars->rail_speed[1] = 0;
    yaw = FastAddRots(moby->rot.z, (vars->rail[0]->pos.z - moby->pos.z) * turn * DEG_TO_RAD);
    turn_b = transport_pod_rail_rotation_degrees_per_height_unit_gp;
    vars->rail[0]->rot.z = yaw;
    vars->rail[1]->rot.z = FastAddRots(moby->rot.z, (vars->rail[1]->pos.z - moby->pos.z) * turn_b * DEG_TO_RAD);
    moby_build_matrix(vars->rail[0]);
    moby_build_matrix(vars->rail[1]);
}

/* ---- Crane ---- */

extern float crane_animation_speed_gp SDATA(crane_animation_speed_gp);

/* Animations of the crane: it stands in one of three poses, and goes from the middle one to an end or back. */
enum CraneAnim {
    CRANE_AT_END_0 = 0,
    CRANE_LEAVES_END_0 = 1,
    CRANE_IN_MIDDLE = 2,
    CRANE_GOES_TO_END_1 = 3,
    CRANE_AT_END_1 = 4,
    CRANE_LEAVES_END_1 = 5,
    CRANE_GOES_TO_END_0 = 7
};

typedef struct CraneVars {
    s32 voice; /* 0x00 of its motor, -1 none */
} CraneVars;

/* A crane in the background: rests for 3 to 4 seconds in each pose. Moby.command is the timer while it rests, and the
   pose it goes to while it moves. */
void crane_update(Moby *moby) {
    CraneVars *vars = (CraneVars *)moby->pvars;
    moby->anim_speed = crane_animation_speed_gp;
    switch (moby->next_seq) {
        case CRANE_LEAVES_END_0:
        case CRANE_GOES_TO_END_1:
        case CRANE_LEAVES_END_1:
        case CRANE_GOES_TO_END_0:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                int voice;
                *(int *)&moby->anim_time = 0; /* KEPT: 0 as an int */
                if (moby->next_seq != moby->command) {
                    MobyBlendAnimation(moby, moby->command, 0, 0);
                }
                voice = vars->voice;
                if (voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
                Moby_PlaySound(1, 0, moby);
                moby->command = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
            }
            break;
        case CRANE_AT_END_0:
            if (fast_dec_byte_timer(&moby->command)) {
                if (moby->next_seq != CRANE_LEAVES_END_0) {
                    MobyBlendAnimation(moby, CRANE_LEAVES_END_0, 0, scale_ticks(10));
                }
                moby->command = CRANE_IN_MIDDLE;
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            }
            break;
        case CRANE_IN_MIDDLE:
            if (fast_dec_byte_timer(&moby->command)) {
                if (random_integer_below(255) & 1) {
                    if (moby->next_seq != CRANE_GOES_TO_END_1) {
                        MobyBlendAnimation(moby, CRANE_GOES_TO_END_1, 0, scale_ticks(10));
                    }
                    moby->command = CRANE_AT_END_1;
                } else {
                    if (moby->next_seq != CRANE_GOES_TO_END_0) {
                        MobyBlendAnimation(moby, CRANE_GOES_TO_END_0, 0, scale_ticks(10));
                    }
                    moby->command = CRANE_AT_END_0;
                }
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            }
            break;
        case CRANE_AT_END_1:
            if (fast_dec_byte_timer(&moby->command)) {
                if (moby->next_seq != CRANE_LEAVES_END_1) {
                    MobyBlendAnimation(moby, CRANE_LEAVES_END_1, 0, scale_ticks(10));
                }
                moby->command = CRANE_IN_MIDDLE;
                vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
            }
            break;
    }
}

/* ---- Rocket launcher ---- */

/* Degrees and seconds */
extern float rocket_launcher_yaw_acceleration_gp SDATA(rocket_launcher_yaw_acceleration_gp);
extern float rocket_launcher_max_yaw_speed_gp SDATA(rocket_launcher_max_yaw_speed_gp);
extern float rocket_launcher_shot_sound_initial_distance_gp SDATA(rocket_launcher_shot_sound_initial_distance_gp);
extern float rocket_launcher_shot_speed SDATA(rocket_launcher_shot_speed);
extern int l02_rocket_launcher_glow_blend_start_color SDATA(l02_rocket_launcher_glow_blend_start_color);
extern int l02_rocket_launcher_glow_blend_end_color SDATA(l02_rocket_launcher_glow_blend_end_color);
extern void play_rocket_launcher_delayed_shot_sounds(Moby *moby);

/* Moby.state of the launcher */
enum RocketLauncherState { LAUNCHER_WAITS = 0, LAUNCHER_TURNS = 1, LAUNCHER_GLOWS = 2 };

enum RocketLauncherSound {
    LAUNCHER_SOUND_SHOT_NEAR = 0,
    LAUNCHER_SOUND_SHOT_FAR = 1,
    LAUNCHER_SOUND_TURNS = 2,
    LAUNCHER_SOUND_STOPS = 3,
    LAUNCHER_SOUND_STARTS = 4
};

/* The rocket launcher (MOBY_CLASS_ROCKET_LAUNCHER) */
typedef struct RocketLauncherVars {
    f32 yaw_velocity; /* 0x00 */
    f32 target_yaw; /* 0x04 */
    s16 wait_timer; /* 0x08 */
    u8 pad_0A[2];
    s16 voice; /* 0x0C of its motor, -1 none */
    u8 pad_0E[2];
    f32 sound_distance; /* 0x10 how far the sound of its last shot has come, below 0 when it was heard */
} RocketLauncherVars;

/* The rocket launcher in the background: waits 1 to 3 seconds, turns to a random side (0 to 180 degrees), and fires a
   rocket. After the shot it glows and cools down. */
void rocket_launcher_update(Moby *moby) {
    RocketLauncherVars *vars;
    VoicePoolRow *row;
    int state;
    int voice;
    float acceleration;
    float max_speed;
    float turn_left;
    float cooled;
    float velocity[4];
    float muzzle[4];

    vars = (RocketLauncherVars *)moby->pvars;
    play_rocket_launcher_delayed_shot_sounds(moby);
    state = moby->state;
    switch (state) {
        case LAUNCHER_WAITS:
            if (FastDecTimer(&vars->wait_timer)) {
                vars->target_yaw = random_float_between(0.0f, 3.14159012f);
                moby->state = LAUNCHER_TURNS;
                Moby_PlaySound(LAUNCHER_SOUND_STARTS, 0, moby);
            }
            break;
        case LAUNCHER_TURNS:
            acceleration = rocket_launcher_yaw_acceleration_gp * DEG_TO_RAD * g_frame_time_sq;
            max_speed = rocket_launcher_max_yaw_speed_gp * DEG_TO_RAD * g_frame_time;
            SteerAngleWithVelocity(&moby->rot.z, vars->target_yaw, &vars->yaw_velocity, acceleration, acceleration,
                                   max_speed);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(LAUNCHER_SOUND_TURNS, VOICE_LOOPS, moby);
            }
            turn_left = FastDiffRots(moby->rot.z, vars->target_yaw);
            if (turn_left < DEG(1) && vars->yaw_velocity == 0.0f) {
                voice = vars->voice;
                if (voice != -1) {
                    row = VOICE_ROW(voice);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
                Moby_PlaySound(LAUNCHER_SOUND_STOPS, 0, moby);
                vars->sound_distance = rocket_launcher_shot_sound_initial_distance_gp;
                moby->state = LAUNCHER_GLOWS;
                if (moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, 1);
                }
                moby_point_position(moby, 1, muzzle);
                moby_point_position(moby, 0, velocity);
                FastVecSub(velocity, muzzle, velocity);
                vec_scale_to_length(velocity, velocity, rocket_launcher_shot_speed * g_frame_time);
                spawn_explosion(moby, velocity, muzzle, 0.0f, 0.0f, 0, 6, 32, 7.0f, 4.0f, 1.0f, 3.0f, -1, 30.0f, 0, 1,
                                -1, 0);
                spawn_launcher_rocket(moby, muzzle, velocity);
            }
            break;
        case LAUNCHER_GLOWS:
            moby->flags |= MOBY_GLOWS;
            cooled = get_moby_anim_frame(moby) / 10.0f;
            if (1.0f < cooled) {
                cooled = 1.0f;
            }
            moby->glow_color = FastTweenColor(l02_rocket_launcher_glow_blend_start_color,
                                              l02_rocket_launcher_glow_blend_end_color, cooled);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, 1);
                }
                moby->state = LAUNCHER_WAITS;
                vars->wait_timer = truncate_float_to_s32(scale_frames(random_float_between(60.0f, 180.0f)));
            }
            break;
    }
}

extern float rocket_launcher_shot_sound_speed_gp SDATA(rocket_launcher_shot_sound_speed_gp);
extern float rocket_launcher_near_sound_full_distance_gp SDATA(rocket_launcher_near_sound_full_distance_gp);
extern float rocket_launcher_near_sound_silent_distance_gp SDATA(rocket_launcher_near_sound_silent_distance_gp);
extern float rocket_launcher_far_sound_silent_distance_gp SDATA(rocket_launcher_far_sound_silent_distance_gp);
extern float rocket_launcher_far_sound_full_distance_gp SDATA(rocket_launcher_far_sound_full_distance_gp);

/* The sound of a shot is heard later the further the camera is away: it goes 100 units a second, and has a start of
   100, so within that there is no delay. It waits while the hero has to stand still (a talk or a scene). It is mixed of
   two, for near and for far: the volume of the first goes from 1024 near to 0 at 200. */
void play_rocket_launcher_delayed_shot_sounds(Moby *moby) {
    RocketLauncherVars *vars = (RocketLauncherVars *)moby->pvars;
    float distance;
    int near_voice, far_voice, near_volume, far_volume;
    if (vars->sound_distance >= 0.0f) {
        distance = fast_vec_dist(aridia_camera_pos, &moby->pos);
        vars->sound_distance += rocket_launcher_shot_sound_speed_gp * g_frame_time;
        if (distance < vars->sound_distance && hero_current_state != HERO_STATE_STAND_STILL) {
            near_voice = Moby_PlaySound(LAUNCHER_SOUND_SHOT_NEAR, VOICE_FULL_VOLUME, moby);
            far_voice = Moby_PlaySound(LAUNCHER_SOUND_SHOT_FAR, VOICE_FULL_VOLUME, moby);
            near_volume = truncate_float_to_s32((1.0f - (distance - rocket_launcher_near_sound_full_distance_gp) /
                                                            (rocket_launcher_near_sound_silent_distance_gp -
                                                             rocket_launcher_near_sound_full_distance_gp)) *
                                                1024.0f);
            far_volume = truncate_float_to_s32(
                ((distance - rocket_launcher_far_sound_silent_distance_gp) /
                 (rocket_launcher_far_sound_full_distance_gp - rocket_launcher_far_sound_silent_distance_gp)) *
                1024.0f);
            if (near_volume > VOICE_MAX_VOLUME)
                near_volume = VOICE_MAX_VOLUME;
            else if (near_volume < 0)
                near_volume = 0;
            if (far_volume > VOICE_MAX_VOLUME)
                far_volume = VOICE_MAX_VOLUME;
            else if (far_volume < 0)
                far_volume = 0;
            Sound_SetVolume(near_voice, near_volume);
            Sound_SetVolume(far_voice, far_volume);
            vars->sound_distance = -1.0f;
        }
    }
}

/* ---- Doors ---- */

/* Moby.state of a door of the rocket */
enum RocketDoorState {
    ROCKET_DOOR_STARTS = 0,
    ROCKET_DOOR_IS_SHUT = 1,
    ROCKET_DOOR_OPENS = 2,
    ROCKET_DOOR_IS_OPEN = 3
};

/* A door of the rocket (MOBY_CLASS_ROCKET_DOOR1 and 2) */
typedef struct RocketDoorVars {
    Vec4 start; /* 0x00 how it is turned when shut, as a quaternion */
    Vec4 goal; /* 0x10 when open: angles in degrees, then a quaternion too */
    f32 speed; /* 0x20 */
    f32 t; /* 0x24 0 shut, 1 open */
} RocketDoorVars;
extern s32 aridia_game_mode MACRO_ADDR;
extern u8 saved_mission_state[][16];

/* The two doors of the rocket. They open when Moby.command is set: Skid does that when his hunt is over
   (update_skid_mcmarx_relocation_sequence). In a cutscene they are hidden as long as command is 0. After their mission
   they are open from the start; command is 0 then too, so scenes hide them.
   KEPT: the state stays ROCKET_DOOR_OPENS after they have opened.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l02/gameplay/entities/002400c8.c, FUN_L02_002df948. */
void rocket_door1_update(Moby *moby) {
    Vec4 qx;
    Vec4 qy;
    Vec4 qz;
    Vec4 qxy;
    Vec4 start_qxy;
    RocketDoorVars *vars = (RocketDoorVars *)moby->pvars;

    if (aridia_game_mode == GAME_MODE_CUTSCENE && moby->command == 0) {
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
    } else {
        moby->visible = 1;
        moby->flags &= ~MOBY_HIDDEN;
    }
    switch (moby->state) {
        case ROCKET_DOOR_STARTS:
            qcopy(&vars->start, &moby->rot);
            vars->start.f[3] = 0.0f;
            if (saved_mission_state[g_current_level_index][moby->mission] == MISSION_DONE) {
                moby->rot.x = vars->goal.f[0] * DEG_TO_RAD;
                moby->rot.y = vars->goal.f[1] * DEG_TO_RAD;
                moby->rot.z = vars->goal.f[2] * DEG_TO_RAD;
                moby->state = ROCKET_DOOR_IS_OPEN;
            } else {
                moby->state = ROCKET_DOOR_IS_SHUT;
                moby->flags |= MOBY_OWN_MATRIX;
                build_axis_rotation_quaternion(&qx, 0, vars->goal.f[0] * DEG_TO_RAD);
                build_axis_rotation_quaternion(&qy, 1, vars->goal.f[1] * DEG_TO_RAD);
                build_axis_rotation_quaternion(&qz, 2, vars->goal.f[2] * DEG_TO_RAD);
                multiply_quaternions(&qxy, &qx, &qy);
                multiply_quaternions(&vars->goal, &qxy, &qz);
                build_axis_rotation_quaternion(&qx, 0, moby->rot.x);
                build_axis_rotation_quaternion(&qy, 1, moby->rot.y);
                build_axis_rotation_quaternion(&qz, 2, moby->rot.z);
                multiply_quaternions(&start_qxy, &qx, &qy);
                multiply_quaternions(&vars->start, &start_qxy, &qz);
            }
            break;
        case ROCKET_DOOR_IS_SHUT:
            if (moby->command != 0) {
                moby->state = ROCKET_DOOR_OPENS;
                vars->speed = 0.0f;
                vars->t = 0.0f;
            }
            break;
        case ROCKET_DOOR_OPENS:
            SteerAngleWithVelocity(&vars->t, 1.0f, &vars->speed, g_frame_time_sq * 0.5f, g_frame_time_sq * 0.5f,
                                   g_frame_time);
            quaternion_nlerp(&qx, &vars->start, &vars->goal, vars->t);
            quaternion_to_rotation_basis(&qx, &moby->rot_row0);
            break;
    }
}

/* Moby.state of a Trespasser door */
enum TrespasserDoorState { PAD_DOOR_STARTS = 0, PAD_DOOR_IS_SHUT = 1, PAD_DOOR_OPENS = 2, PAD_DOOR_IS_OPEN = 3 };

#define TRESPASSER_PAD_IS_SOLVED 4 /* PUZZLE_DONE in overlays/shared/trespasser_pad_and_background_ships.c */
#define MOBY_CLASS_575 575 /* not known; no level has one */

/* A half of a door that a Trespasser pad opens (MOBY_CLASS_TRESPASSER_DOOR1 and 2) */
typedef struct TrespasserDoorVars {
    Vec4A shut_pos; /* 0x00 */
    s32 pad; /* 0x10 the moby of the pad, -1 none */
} TrespasserDoorVars;

/* The first half of the door: slides 2 to its side when the pad is solved. It makes the sounds for both. */
void trespasser_door1_update(Moby *moby) {
    TrespasserDoorVars *vars = (TrespasserDoorVars *)moby->pvars;
    float goal[4];
    float step[4];
    switch (moby->state) {
        case PAD_DOOR_STARTS:
            qcopy(&vars->shut_pos, &moby->pos);
            moby->state = PAD_DOOR_IS_SHUT;
            break;
        case PAD_DOOR_IS_SHUT:
            if (vars->pad >= 0) {
                Moby *pad = (Moby *)((vars->pad << 8) + aridia_mobys_gp);
                short oclass = pad->oclass;
                if (oclass == MOBY_CLASS_TRESPASSER_PAD || oclass == MOBY_CLASS_575) {
                    if (pad->state == TRESPASSER_PAD_IS_SOLVED) {
                        moby->state = PAD_DOOR_OPENS;
                        Moby_PlaySound(0, 0, moby);
                    }
                }
            }
            break;
        case PAD_DOOR_OPENS:
            vec_scale_to_length(goal, &moby->rot_row1, 2.0f);
            FastVecAdd(goal, &vars->shut_pos, goal);
            FastVecSub(step, goal, &moby->pos);
            ClampVectorLength(step, g_frame_time + g_frame_time);
            FastVecAdd(&moby->pos, &moby->pos, step);
            if (FastVecLength(step) == 0.0f) {
                Moby_PlaySound(1, 0, moby);
                moby->state = PAD_DOOR_IS_OPEN;
            }
            break;
    }
}

/* The other half: slides to the other side, without sounds. */
void trespasser_door2_update(Moby *moby) {
    TrespasserDoorVars *vars = (TrespasserDoorVars *)moby->pvars;
    switch (moby->state) {
        case PAD_DOOR_STARTS:
            qcopy(&vars->shut_pos, &moby->pos);
            moby->state = PAD_DOOR_IS_SHUT;
            break;
        case PAD_DOOR_IS_SHUT: {
            int number = vars->pad;
            if (number >= 0) {
                Moby *pad = (Moby *)((number << 8) + aridia_mobys_gp);
                int oclass = pad->oclass;
                if (oclass == MOBY_CLASS_TRESPASSER_PAD || oclass == MOBY_CLASS_575) {
                    if (pad->state == TRESPASSER_PAD_IS_SOLVED)
                        moby->state = PAD_DOOR_OPENS;
                }
            }
            break;
        }
        case PAD_DOOR_OPENS: {
            float goal[4];
            float step[4];
            Vec4f *pos = &moby->pos;
            vec_scale_to_length(goal, &moby->rot_row1, -2.0f);
            FastVecAdd(goal, &vars->shut_pos, goal);
            FastVecSub(step, goal, pos);
            ClampVectorLength(step, g_frame_time + g_frame_time);
            FastVecAdd(pos, pos, step);
            if (FastVecLength(step) == 0.0f)
                moby->state = PAD_DOOR_IS_OPEN;
            break;
        }
    }
}

/* ---- Sand shark egg ---- */

extern int l02_sandshark_egg_effect_initial_color SDATA(l02_sandshark_egg_effect_initial_color);
extern int l02_sandshark_egg_effect_color_endpoint SDATA(l02_sandshark_egg_effect_color_endpoint);

/* Moby.state of an egg */
enum SandSharkEggState { EGG_FLIES = 1, EGG_HATCHES = 2 };

/* An egg with a sand shark in it (MOBY_CLASS_SANDSHARK_EGG). None is in the level and nothing found makes one: a nest
   throws the sharks themselves. */
typedef struct SandSharkEggVars {
    Knockback knock; /* 0x00 */
    Moby *shark; /* 0x60 */
} SandSharkEggVars;

/* The egg: flies with a trail of sparks until it hits the ground, and leaves its shark there, which dives. */
void sandshark_egg_update(Moby *moby) {
    float velocity[4];
    float pos[4];
    SandSharkEggVars *vars = (SandSharkEggVars *)moby->pvars;
    int i;
    float *pos_p;
    int life;
    int size_gain;
    Moby *shark;
    switch (moby->state) {
        case EGG_FLIES:
            clear_vector(velocity);
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                moby->state = EGG_HATCHES;
            }
            pos_p = pos;
            i = 2;
            do {
                qcopy(pos_p, &moby->pos);
                pos[2] += random_float_between(0.0f, 0.5f);
                pos[0] += random_float_between(-0.15f, 0.15f);
                pos[1] += random_float_between(-0.15f, 0.15f);
                life = scale_ticks(random_int_between(20, 40));
                size_gain = random_int_between(20, 40);
                spawn_growing_spark_particle(pos_p, velocity, l02_sandshark_egg_effect_initial_color,
                                             l02_sandshark_egg_effect_color_endpoint, life, 40, size_gain, 1);
                i--;
            } while (i >= 0);
            break;
        case EGG_HATCHES:
            shark = vars->shark;
            qcopy(&shark->pos, &moby->pos);
            shark->state = SHARK_DIVES;
            MobyBlendAnimation(vars->shark, SHARK_ANIM_THREATENS, 0, 1);
            vars->shark->collision = vars->shark->pclass->collision;
            vars->shark->anim_speed = 1.0f;
            moby_build_matrix(vars->shark);
            DeleteMoby(moby);
            break;
    }
}

/* ---- Rocks ---- */

extern unsigned char special_item_aridia_rocks_gone
    NOT_SDA; /* saved in the game: the rocks are gone; also shows a part of the map (map_filter_l02_0) */
extern int rocks_debris_classes[]; /* no colours: the classes of the three pieces, 696 to 698 */
extern int rocks_dust_initial_color SDATA(rocks_dust_initial_color);
extern int rocks_dust_end_color SDATA(rocks_dust_end_color);

extern void spawn_debris_moby(void *, void *, unsigned int, float, int, float, float, float, int);

typedef struct RockPieceClasses {
    int oclass[3];
} RockPieceClasses;

/* Moby.state of the rocks */
enum RocksState { ROCKS_START = 0, ROCKS_WAIT = 1 };

/* The rocks that block a way: a hit breaks them into 200 puffs of dust and 50 pieces, for good. */
void rocks_update(Moby *moby) {
    float v0[4]; /* KEPT: each of the four is used for more than one thing */
    float v1[4];
    float v2[4];
    float offset[4];
    char *hit;
    float speed;
    float size;
    float x;
    float y;
    int i;
    int left;
    int life;
    int piece_life;
    int *oclass;

    hit = MobyGetHitMessage(moby, HIT_STRONG, 0);
    switch (moby->state) {
        case ROCKS_START:
            if (special_item_aridia_rocks_gone != 0) {
                DeleteMoby(moby);
            } else {
                moby->state = ROCKS_WAIT;
            }
            return;
        case ROCKS_WAIT:
            break;
        default:
            return;
    }
    if (hit == 0)
        return;
    special_item_aridia_rocks_gone = 1;
    Moby_PlaySound(0, 0, moby);
    /* dust: at v1, with v0 as its velocity */
    for (i = 0; i < 200; i++) {
        *(QuadWord *)v1 = 0;
        v1[0] = random_float_between(-1.0f, 1.0f);
        v1[1] = random_float_between(-1.0f, 1.0f);
        v1[2] = random_float_between(-1.0f, 1.0f);
        *(QuadWord *)v2 = 0;
        COPY_QUAD(v0, v1);
        x = random_float_between(-2.0f, 2.0f);
        x = x * FastCos(moby->rot.z);
        v2[0] = x;
        y = random_float_between(-1.0f, 1.0f);
        y = y * FastSin(moby->rot.z);
        v2[1] = y;
        v2[2] = random_float_between(0.0f, 4.0f);
        COPY_QUAD(v1, v2);
        FastVecAdd(v1, v1, &moby->pos);
        speed = random_float_between(1.5f, 3.5f) * g_frame_time;
        vec_scale_to_length(v0, v0, speed);
        size = random_float_between(1.5f, 3.5f) * (float)PART_SIZE_ONE;
        life = scale_ticks(random_int_between(120, 240));
        spawn_growing_particle(v1, v0, rocks_dust_initial_color, rocks_dust_end_color, size, life);
    }

    /* pieces: at v2, with v1 as their velocity */
    left = 49;
    do {
        *(RockPieceClasses *)v0 = *(RockPieceClasses *)rocks_debris_classes;
        *(QuadWord *)v2 = 0;
        left--;
        v2[0] = random_float_between(-1.0f, 1.0f);
        v2[1] = random_float_between(-1.0f, 1.0f);
        v2[2] = random_float_between(-1.0f, 1.0f);
        *(QuadWord *)offset = 0;
        COPY_QUAD(v1, v2);
        x = random_float_between(-2.0f, 2.0f);
        x = x * FastCos(moby->rot.z);
        offset[0] = x;
        y = random_float_between(-1.0f, 1.0f);
        y = y * FastSin(moby->rot.z);
        offset[1] = y;
        offset[2] = random_float_between(1.0f, 4.0f);
        COPY_QUAD(v2, offset);
        FastVecAdd(v2, v2, &moby->pos);
        speed = random_float_between(1.0f, 5.0f) * g_frame_time;
        vec_scale_to_length(v1, v1, speed);
        oclass = (int *)v0 + random_integer_below(3);
        size = random_float_between(0.05f, 0.15f);
        piece_life = random_int_between(60, 180);
        spawn_debris_moby(v2, v1, *oclass, size, piece_life, 1.0f, 1.0f, 0.75f, 0);
    } while (left >= 0);
    DeleteMoby(moby);
}
