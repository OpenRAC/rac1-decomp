/* Mobys of Hoven (level 12): the water reservoirs, the shot of helicopters, the hints and a skill point, the lights
   with electricity between them, the turret, the homing mines and what they come out of, the Planetbuster with the ship
   that carries it, the barriers, the scene triggers, the lamps and the water with moving textures.
   docs/game/hoven.md tells how they belong together, and the numbers of their classes. Each update
   function is called by the moby's class, once a frame.
   Starts at 0x002EDAA0 (was vendor_002EDAA0.c). */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "overlays/l12_hoven/hero_idle_animation.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/linked_moby_transforms.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/scoutbot_and_paratrooper.h"
#include "asm_functions/level_08.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "game/system/memcard.h"
#include "game/render/partupd.h"
#include "overlays/shared/smoke_puff_projectiles.h"
#include "overlays/l12_hoven/jittered_quad_layers.h"
#include "callees.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/cuboid.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "structs/pad.h"
#include "structs/manipulator.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/joint_turn.h"
#include "structs/path.h"
#include "structs/hit_response.h"
#include "structs/cutscene.h"
#include "enums/item_id.h"
#include "enums/game_mode.h"
#include "enums/cheat.h"
#include "data/level_12.h"
#include "enums/ground_type.h"
#include "enums/help_record.h"

extern char gSkillPoints[];
extern Hero g_hero;
extern MoveUsage help_records[];
extern unsigned char saved_mission_state[];
extern char voice_pool[];
extern char gSpecialItems[];
extern int g_current_level_index MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern int hoven_game_mode MACRO_ADDR; /* the game mode */
extern int hoven_frame_count MACRO_ADDR;
extern char hoven_camera_pos[];
extern float hoven_zero_vec[] MACRO_ADDR;
extern CameraSystem l12_camera;
extern LevelCuboid *hoven_cuboids MACRO_ADDR; /* the cuboids of the level */
extern Moby *hoven_mobys MACRO_ADDR;

/* hoven_mobys[number]. KEPT: with the address as a number, and in some places added the other way round, for the same
   code. */
extern int hoven_mobys_m __asm__("D_L12_00160058") MACRO_ADDR;
#define HOVEN_MOBY(number) ((Moby *)(hoven_mobys_m + ((number) << 8)))
#define HOVEN_MOBY_R(number) ((Moby *)(((number) << 8) + hoven_mobys_m))


/* ---- The water reservoirs ---- */

/* Vars of a water reservoir: a column of water, which the Hydrodisplacer empties or fills */
typedef struct ReservoirVars {
    f32 glow; /* 0x00 an angle: the colour goes to and fro with its sine */
    s32 timer; /* 0x04 while drops fly between it and the Hydrodisplacer */
    f32 level; /* 0x08 of the water, above the moby */
    s32 pad_0C;
} ReservoirVars;

enum ReservoirState { RESERVOIR_STARTS = 0, RESERVOIR_WORKS = 1 };

/* Moby.command of a reservoir. The first two are what it is now, the others what to do. */
#define RESERVOIR_EMPTY 1
#define RESERVOIR_FULL 2
#define RESERVOIR_FILL 4
#define RESERVOIR_DRAIN 8

extern float hoven_fade_level MACRO_ADDR;
extern float water_reservoir_glow_speed SDATA(water_reservoir_glow_speed); /* 180 degrees per second, of `glow` */
extern int water_reservoir_transition_frames SDATA(water_reservoir_transition_frames); /* 105 ticks */
extern float water_reservoir_spray_spread SDATA(water_reservoir_spray_spread);
extern int water_reservoir_drop_color SDATA(water_reservoir_drop_color);
extern float water_reservoir_level_speed SDATA(water_reservoir_level_speed); /* 6 metres per second */
extern int l12_water_reservoir_spark_table_selector SDATA(l12_water_reservoir_spark_table_selector);
extern float drop_size_min SDATA(D_L12_00161A60);
extern float drop_size_max SDATA(D_L12_00161A64);
extern int drop_first_ticks SDATA(D_L12_00161A68);
extern int drop_ticks SDATA(D_L12_00161A6C);
extern int drop_last_ticks SDATA(D_L12_00161A70);
/* The way of a drop: from the bottom to the middle, then to the top; metres above the moby */
extern float drop_bottom SDATA(D_L12_00161A7C);
extern float drop_middle SDATA(D_L12_00161A80);
extern float drop_top SDATA(D_L12_00161A84);

extern void draw_water_reservoir(Moby *);

/* A water reservoir. While it is drained drops of water fly down in it, while it is filled up, more at the end of
   draining and at the start of filling, and the water goes down or up. */
void water_reservoir_update(Moby *moby) {
    ReservoirVars *vars = (ReservoirVars *)moby->pvars;
    float start[4];
    float middle[4];
    float end[4];
    float velocity[4];
    float end_velocity[4];
    float chance;

    switch (moby->state) {
        case RESERVOIR_STARTS:
            moby->state = RESERVOIR_WORKS;
            moby->command = RESERVOIR_FULL;
            vars->glow = random_angle_radians();
            vars->level = 5.0f;
            break;
        case RESERVOIR_WORKS:
            if (moby->command & RESERVOIR_DRAIN) {
                moby->command = RESERVOIR_EMPTY;
                vars->timer = scale_ticks(water_reservoir_transition_frames);
            } else if (moby->command & RESERVOIR_FILL) {
                moby->command = RESERVOIR_FULL;
                vars->timer = scale_ticks(water_reservoir_transition_frames);
            }
            vars->glow = FastAddRots(vars->glow, water_reservoir_glow_speed * DEG_TO_RAD * g_frame_time);
            break;
    }

    if (hoven_fade_level == 0.0f) {
        if (fast_dec_timer(&vars->timer) == 0) {
            if (moby->command & RESERVOIR_EMPTY) {
                chance = IntToFloat(vars->timer) / IntToFloat(water_reservoir_transition_frames);
                chance = 1.0f - chance;
            } else {
                chance = IntToFloat(vars->timer) / IntToFloat(water_reservoir_transition_frames);
            }
            if (random_float_between(0.0f, 1.0f) < chance) {
                float per_tick;

                random_vector(start, 0.0f, water_reservoir_spray_spread);
                random_vector(middle, 0.0f, water_reservoir_spray_spread);
                random_vector(end, 0.0f, water_reservoir_spray_spread);
                FastVecSub(velocity, start, middle);
                velocity[2] = velocity[2] + (drop_middle - drop_bottom);
                FastVecSub(end_velocity, middle, end);
                end_velocity[2] = end_velocity[2] + (drop_top - drop_middle);
                per_tick = 2.0f / (float)drop_ticks;
                FastVecScale(velocity, velocity, per_tick);
                FastVecScale(end_velocity, end_velocity, per_tick);
                FastVecAdd(start, start, &moby->pos);
                if (moby->command & RESERVOIR_EMPTY) {
                    start[2] = start[2] + drop_top;
                    velocity[2] = -velocity[2];
                    end_velocity[2] = -end_velocity[2];
                } else {
                    start[2] = start[2] + drop_bottom;
                }
                velocity[3] = random_float_between(drop_size_min, drop_size_max);
                end_velocity[3] = random_float_between(drop_size_min, drop_size_max);
                PartType02Spawn(start, velocity, end_velocity, water_reservoir_drop_color, water_reservoir_drop_color,
                                drop_first_ticks, scale_ticks(drop_ticks), drop_last_ticks,
                                l12_water_reservoir_spark_table_selector);
            }
        }
        if ((moby->command & RESERVOIR_EMPTY) && vars->timer == 0) {
            ApproachValue(&vars->level, -1.0f, water_reservoir_level_speed * g_frame_time);
        } else if (moby->command & RESERVOIR_FULL) {
            ApproachValue(&vars->level, 3.0f, water_reservoir_level_speed * g_frame_time);
        }
    }
    AddDrawCallback(draw_water_reservoir, moby);
}

/* The four numbers of GS_REG_ALPHA */
extern int l12_water_reservoir_alpha_a_selector SDATA(l12_water_reservoir_alpha_a_selector);
extern int l12_water_reservoir_alpha_b_selector SDATA(l12_water_reservoir_alpha_b_selector);
extern int l12_water_reservoir_alpha_c_selector SDATA(l12_water_reservoir_alpha_c_selector);
extern int l12_water_reservoir_alpha_d_selector SDATA(l12_water_reservoir_alpha_d_selector);
extern int l12_water_reservoir_tween_start_color SDATA(l12_water_reservoir_tween_start_color);
extern int l12_water_reservoir_tween_end_color SDATA(l12_water_reservoir_tween_end_color);
extern float water_reservoir_segment_cosine_scale_gp SDATA(water_reservoir_segment_cosine_scale_gp);
extern char water_reservoir_quad_vertex_template[]; /* 4 corners */

#define RESERVOIR_TEXTURE 16
#define ALPHA_SELECTORS(a, b, c, d) \
    ((long)(a) | ((long)(b) << 2) | ((long)(c) << 4) | ((long)(d) << 6) | (0x8000L << 24))

/* Draws the surface of the water in a reservoir: 8 strips from side to side that make an arch. It goes up in the middle
   when the reservoir is full, and down when it is empty. */
void draw_water_reservoir(Moby *moby) {
    ReservoirVars *vars = (ReservoirVars *)moby->pvars;
    WorldQuad quad;
    float matrix[12];
    float pos[4]; /* KEPT: it has to be behind `matrix`: it is its fourth row */
    float side, next_side;
    int i, color;
    copy_matrix_rotation(matrix, &moby->rot_row0);
    qcopy(pos, &moby->pos);
    pos[2] = pos[2] + vars->level;
    pos[3] = 1.0f;
    quad.tex0 = GetEffectTex(RESERVOIR_TEXTURE);
    quad.clamp = GS_CLAMP_REPEAT;
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = ALPHA_SELECTORS(l12_water_reservoir_alpha_a_selector, l12_water_reservoir_alpha_b_selector,
                                 l12_water_reservoir_alpha_c_selector, l12_water_reservoir_alpha_d_selector);
    color = FastTweenColor(l12_water_reservoir_tween_start_color, l12_water_reservoir_tween_end_color,
                           (FastSin(vars->glow) + 1.0f) * 0.5f);
    for (i = 0; i < 4; i++) {
        quad.uv[i][0] = 0.5f;
        quad.uv[i][1] = 0.5f;
        quad.color[i] = color;
        qcopy(quad.corner[i], water_reservoir_quad_vertex_template + i * 16);
    }
    for (side = -0.4f; side < 0.36f; side += 0.1f) {
        next_side = side + 0.1f;
        quad.corner[2][1] = side;
        quad.corner[0][1] = side;
        quad.corner[3][1] = next_side;
        quad.corner[1][1] = next_side;
        if (moby->command & RESERVOIR_EMPTY) {
            quad.corner[0][2] = -FastCos(side * water_reservoir_segment_cosine_scale_gp) + 2.0f;
            quad.corner[1][2] = -FastCos(next_side * water_reservoir_segment_cosine_scale_gp) + 2.0f;
        } else {
            quad.corner[0][2] = FastCos(side * water_reservoir_segment_cosine_scale_gp);
            quad.corner[1][2] = FastCos(next_side * water_reservoir_segment_cosine_scale_gp);
        }
        draw_world_quad(&quad, matrix, 0);
    }
}

/* ---- The shot of the helicopters ---- */

/* Vars of a shot (MOBY_CLASS_ROCKET_409) */
typedef struct HovenShotVars {
    Vec4f velocity; /* 0x00 per frame */
    struct Moby *owner; /* 0x10 */
    s32 timer; /* 0x14 how long it flies */
    f32 unk_18; /* 0x18 0 from the only caller; not read */
    f32 yaw; /* 0x1C */
    u8 pad_20[4];
    f32 unk_24; /* 0x24 only written, a speed */
    s32 unk_28; /* 0x28 only set to 0 */
} HovenShotVars;

enum HovenShotState { SHOT_FLIES = 1, SHOT_BURSTS = 2 };

/* The hero is in the turret, or in a ship. */
#define HERO_RIDES (g_current_level_index == LEVEL_HOVEN && hero_current_state == HERO_STATE_RIDE)

#define GUNSHIP_WAITS 1 /* Moby.state of a helicopter, as in water_grid_and_troopers.c */

/* Makes a shot. `yaw` is where it looks, `ticks` how long it flies. */
char *SpawnHovenShot(char *velocity, char *pos, int owner, int ticks, float yaw, float speed, float unused) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_ROCKET_409);
    if (moby != 0) {
        HovenShotVars *vars;
        int life;
        vars = (HovenShotVars *)moby->pvars;
        moby->update_dist = 255;
        moby->draw_dist = 126;
        moby->visible = 1;
        moby->state = SHOT_FLIES;
        qcopy(&moby->pos, pos);
        qcopy(&vars->velocity, velocity);
        moby->rot.z = fast_atan2(vars->velocity.x, vars->velocity.y);
        moby->rot.y = -fast_atan2(vector_length_xy(&vars->velocity), vars->velocity.z);
        life = scale_ticks(ticks);
        vars->owner = (Moby *)owner;
        vars->unk_18 = unused;
        vars->yaw = yaw;
        vars->unk_24 = speed;
        vars->unk_28 = 0;
        vars->timer = life;
        moby_build_matrix(moby);
    }
    return (char *)moby;
}

/* What coll_line and coll_sphere found last */
typedef struct CollHit {
    u8 pad_00[24];
    Moby *moby; /* 0x18 */
} CollHit;
extern CollHit hoven_coll_hit;
extern int hoven_turret_attempts MACRO_ADDR;

extern int coll_sphere_v(void *, int, struct Moby *, float) __asm__("func_L00_001F10E0");
extern void spawn_explosion_v(void *, void *, void *, float, float, int, int, int, float, float, float, int, float,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");

/* A shot of a helicopter. It flies straight on with smoke and sparks behind it, and bursts on what it meets, when it is
   hit, and at the end of its time. It hurts whoever it meets, but not its owner. In the turret it does 3 damage, or 2
   when the hero has tried 16 times, and the camera shakes when it bursts; there it also goes away with its owner.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/entities/002ec720.c, FUN_L12_002ece00. */
void HovenShotUpdate(struct Moby *moby) {
    HovenShotVars *vars = (HovenShotVars *)moby->pvars;
    float old_pos[4]; /* later: the way from the camera to it */
    float smoke_velocity[4];
    float back[4];
    float behind[4];
    HitInfo hit;
    float length;
    switch (moby->state) {
        case SHOT_FLIES: {
            HitMessage *touch = MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_ELECTRIC, 0);
            int damage;
            if (touch != 0 && (Moby *)touch->source != vars->owner) {
                moby->state = SHOT_BURSTS;
                break;
            }
            if (HERO_RIDES && vars->owner != 0) {
                if ((s8)vars->owner->state < 0) {
                    DeleteMoby(moby);
                    return;
                }
                if (vars->owner->state <= GUNSHIP_WAITS) { /* the helicopter burst */
                    moby->state = SHOT_BURSTS;
                    break;
                }
            }
            qcopy(old_pos, &moby->pos);
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            moby->rot.z = vars->yaw;
            moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(360));
            length = 0.2f;
            vec_scale_to_length(smoke_velocity, &vars->velocity, length);
            vec_scale_to_length(back, &vars->velocity, -0.2f);
            /* BUG: `behind` is made and not used: the smoke starts at `back`, near the origin of the level. */
            add_vectors(behind, back, &moby->pos);
            spawn_growing_spark_particle(back, smoke_velocity, 0x6F00AFFF, 255, scale_ticks(random_int_between(15, 22)),
                                         40, random_int_between(20, 35), 1);
            spawn_growing_spark_particle(back, smoke_velocity, 0x1FFFFFFF, 0x4F4F4F,
                                         scale_ticks(random_int_between(30, 60)), 40, random_int_between(50, 75), 0);
            if (coll_line(&moby->pos, old_pos, 0, moby, 0) || coll_sphere_v(&moby->pos, 0, moby, length)) {
                if (hoven_coll_hit.moby != 0 && hoven_coll_hit.moby != vars->owner) {
                    damage = 1;
                    if (HERO_RIDES) {
                        damage = hoven_turret_attempts >= 16 ? 2 : 3;
                    }
                    make_hit_descriptor(&hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO | 2, damage, &vars->velocity);
                    hit.push.f[0] = FastCos(vars->yaw);
                    hit.push.f[1] = FastSin(vars->yaw);
                    hit.push.f[2] = 1.0f;
                    hit.push.f[3] = HIT_PUSH_MARK;
                    hit.kind = HIT_KIND_SHOT;
                    hit.strength = 1;
                    hit.source_class = moby->oclass;
                    record_moby_hit(hoven_coll_hit.moby, &hit);
                }
                moby->state = SHOT_BURSTS;
            }
            if (fast_dec_timer(&vars->timer)) {
                moby->state = SHOT_BURSTS;
            }
            break;
        }
        case SHOT_BURSTS:
            /* 40 centimetres further away from the camera; why is not known */
            FastVecSub(old_pos, &moby->pos, hoven_camera_pos);
            vec_scale_to_length(old_pos, old_pos, 0.4f);
            FastVecAdd(&moby->pos, &moby->pos, old_pos);
            if (HERO_RIDES) {
                /* KEPT: l12_camera, for the same code */
                CameraSystem *camera = (CameraSystem *)(hoven_camera_pos - 320);
                spawn_explosion_v(moby, hoven_zero_vec, 0, 0.0f, 0.0f, 3, 3, 5, 0.3f, 0.2f, 0.0f, -1, 0.15f, 0.0f, 0, 0,
                                  -1, 0);
                camera->shake[0].amplitude = 0.025f;
                camera->shake[0].frames = scale_ticks(20);
            } else {
                spawn_small_explosion(moby, &moby->pos, 0, 0.25f, 13.0f);
            }
            DeleteMoby(moby);
            break;
    }
}

/* ---- Hints and a skill point ---- */

/* Vars of the moby that watches for them */
typedef struct HintVars {
    s32 hover_cuboid; /* 0x00 the hint about hovering comes when the hero is in there */
    s32 hover_ticks; /* 0x04 how long the hero has hovered without this trick */
    s32 strafe_ticks; /* 0x08 how long the hero goes sideways now while they hover */
    s32 enemies; /* 0x0C a group: the skill point is for killing all of them */
} HintVars;


#define ANKLEBITER_SKILL_POINT 20 /* of gSkillPoints */
#define HAS_HYDRO_PACK gHaveHeliPack[ITEM_HYDRO_PACK - ITEM_HELI_PACK]

/* The time of play in the unit of MoveUsage.last_time, 10 seconds */
#define PLAY_TIME (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT)

/* Notes that a move was used, or its hint was due, now and on this level. */
#define NOTE_MOVE_USED(record)             \
    if (PLAY_TIME > (record)->last_time) { \
        (record)->last_time = PLAY_TIME;   \
    }                                      \
    (record)->level_mask = (record)->level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;

extern unsigned char gHaveHeliPack[] NOT_SDA;
extern int pad_globals_base[] NOT_SDA;
extern int gameplay_event_frame_count MACRO_ADDR;

/* PAD_* now. KEPT: pad_held through pad_globals_base, for the same code */
#define PAD_HELD pad_globals_base[0x2600 / 4]

/* Gives the skill point for killing all of a group of anklebiters, and shows three hints: how to hover with the
   Thruster-Pack, until the hero has done it; how to go sideways while hovering, after 30 seconds of hovering without
   it; when it was done once, only after 20 more minutes of play and 2 and a half minutes of hovering; and how to use
   the Hydro-Pack. */
void hoven_hints_and_skill_point_update(Moby *m) {
    HintVars *vars = (HintVars *)m->pvars;
    if (count_active_moby_group_members(vars->enemies, -1) == 0) {
        unsigned char *skill_points = gSkillPoints;
        if (skill_points[ANKLEBITER_SKILL_POINT] == 0) {
            skill_points[ANKLEBITER_SKILL_POINT] = 1;
            allocate_voice_for_bank_entry(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
    }
    {
        MoveUsage *hints = help_records;
        if (hints[HELP_RECORD_HOVER].count == 0) {
            Hero *hero = &g_hero;
            if (hero->state.current == HERO_STATE_THRUSTER_HOVER) {
                hints[HELP_RECORD_HOVER].count = hints[HELP_RECORD_HOVER].count + 1;
            }
            NOTE_MOVE_USED(&hints[HELP_RECORD_HOVER])
            if (is_point_in_cuboid(&hero->motion, vars->hover_cuboid)) {
                help_request(HELP_HOVER, HELP_RECORD_HOVER);
            }
        }
    }
    {
        MoveUsage *hints = help_records;
        if (hints[HELP_RECORD_HOVER_STRAFE].count == 0 ||
            (hints[HELP_RECORD_HOVER_STRAFE].count < 2 &&
             scale_ticks(gameplay_event_frame_count) - hints[HELP_RECORD_HOVER_STRAFE].last_time * USAGE_TIME_UNIT >
                 scale_ticks(72000))) {
            Hero *hero = &g_hero;
            if (hero->state.current == HERO_STATE_THRUSTER_HOVER) {
                vars->hover_ticks++;
                if ((PAD_HELD & (PAD_L2 | PAD_R2)) && 0.3f < hero->stick_magnitude) {
                    vars->strafe_ticks++;
                } else {
                    vars->strafe_ticks = 0;
                }
                if (scale_ticks(40) < vars->strafe_ticks) {
                    MoveUsage *same = help_records;
                    vars->hover_ticks = 0;
                    if (same[HELP_RECORD_HOVER_STRAFE].count <= 65534) {
                        same[HELP_RECORD_HOVER_STRAFE].count = same[HELP_RECORD_HOVER_STRAFE].count + 1;
                    }
                    NOTE_MOVE_USED(&same[HELP_RECORD_HOVER_STRAFE])
                }
                {
                    int more = scale_ticks(7200);
                    int first = scale_ticks(1800);
                    MoveUsage *same = help_records;
                    if (same[HELP_RECORD_HOVER_STRAFE].count * more + first < vars->hover_ticks) {
                        help_request(HELP_HOVER_STRAFE, HELP_RECORD_HOVER_STRAFE);
                    }
                }
            }
        }
    }
    if (HAS_HYDRO_PACK != 0) {
        MoveUsage *hints = help_records;
        if (hints[HELP_RECORD_GOT_HYDRO_PACK].count == 0) {
            help_request(HELP_GOT_HYDRO_PACK, HELP_RECORD_GOT_HYDRO_PACK);
        }
    }
}

/* ---- Lights with electricity between them ---- */

#define ARCS 4
#define ARC_POINTS 70

#define ARC_VELOCITY(n) (0x1180 + (n) * 16) /* where ArcVars.velocity[0][n] is */

/* Vars of one of two lights that face each other */
typedef struct ArcVars {
    Vec4f point[ARCS][ARC_POINTS]; /* 0x0000 of each arc, in the space of the moby: x goes to the other one */
    Vec4f velocity[ARCS][ARC_POINTS]; /* 0x1180 */
    s32 timer[ARCS]; /* 0x2300 until the arc starts again as a straight line */
    s32 path; /* 0x2310 of l12_paths: it swings between the first two points */
    s32 other; /* 0x2314 of hoven_mobys, -1 none */
    f32 swing; /* 0x2318 an angle */
    s32 unk_231C; /* 0x231C only written */
    s32 has_arcs; /* 0x2320 1: of the two this one has the electricity */
    f32 distance; /* 0x2324 to the other one */
    f32 swing_rate; /* 0x2328 degrees per second */
    s32 points; /* 0x232C how many of ARC_POINTS it uses */
    s32 cuboid; /* 0x2330 nothing is there while the camera is in there, -1 none */
} ArcVars;

enum ArcState { ARC_STARTS = 0, ARC_WORKS = 1 };

/* How the arcs are turned: 0 the other way round, for the other light, and 1 not turned, for this light */
extern float oscillating_link_strip_transform_rotations[][4];
extern float target_link_strip_uvs[][2];
extern float oscillating_link_strip_quad_vertex_offsets[][4];
extern int oscillating_link_strip_reset_ticks MACRO_ADDR; /* 45: how long an arc lasts */
extern int oscillating_link_strip_fade_pivot_ticks MACRO_ADDR; /* 22: it is the brightest then */
extern int oscillating_link_strip_blend_minuend_color_selector
    SDATA(oscillating_link_strip_blend_minuend_color_selector);
extern int oscillating_link_strip_blend_subtrahend_color_selector
    SDATA(oscillating_link_strip_blend_subtrahend_color_selector);
extern int oscillating_link_strip_blend_alpha_factor_selector SDATA(oscillating_link_strip_blend_alpha_factor_selector);
extern int oscillating_link_strip_blend_addend_color_selector SDATA(oscillating_link_strip_blend_addend_color_selector);
extern int oscillating_link_strip_fade_source_color SDATA(oscillating_link_strip_fade_source_color);
extern int oscillating_link_strip_fade_target_color SDATA(oscillating_link_strip_fade_target_color);
extern float electric_arc_tex_u_step SDATA(electric_arc_tex_u_step);
extern float electric_arc_tex_scroll SDATA(electric_arc_tex_scroll);
extern float electric_arc_tex_scroll_speed SDATA(electric_arc_tex_scroll_speed); /* textures per second */
extern float electric_arc_jitter SDATA(electric_arc_jitter); /* metres per second */

#define ARC_TEXTURE 14

/* Draws the arcs between two lights, each piece of an arc as a rectangle, and all of them twice: once from this light
   and once from the other, so that it looks like 8 arcs. */
void draw_electric_arcs(Moby *moby) {
    WorldQuad quad[2]; /* KEPT: only the second one is used; for the same places on the stack */
    float turn[4][4];
    float matrix[5][16]; /* two of them are used */
    float origin[4];
    ArcVars *vars;
    float *pos;
    float *row;
    float brightness;
    float u;
    int i, j, k, n, side, arc;

    vars = (ArcVars *)moby->pvars;
    euler_to_matrix(turn, &moby->rot);
    pos = (float *)&moby->pos;
    row = &matrix[0][12];
    for (i = 0; i < 2; i++) {
        float *m = matrix[i];

        euler_to_matrix(m, oscillating_link_strip_transform_rotations[i]);
        multiply_matrix(m, turn, m);
        if (!(i & 1) && vars->other != -1) {
            qcopy(origin, &hoven_mobys[vars->other].pos);
        } else {
            qcopy(origin, pos);
        }
        FastVecAdd(row, row, origin);
        row += 16;
        m[15] = 1.0f;
    }
    quad[1].tex0 = GetEffectTex(ARC_TEXTURE);
    quad[1].alpha = ALPHA_SELECTORS(
        oscillating_link_strip_blend_minuend_color_selector, oscillating_link_strip_blend_subtrahend_color_selector,
        oscillating_link_strip_blend_alpha_factor_selector, oscillating_link_strip_blend_addend_color_selector);
    quad[1].tex1 = GS_TEX1_SMOOTH;
    quad[1].clamp = GS_CLAMP_REPEAT;
    {
        float *v = &quad[1].uv[0][1];
        int c;

        for (c = 0; c < 4; c++) {
            *v = target_link_strip_uvs[c][1];
            v += 2;
        }
    }
    for (arc = 0; arc < ARCS; arc++) {
        if (oscillating_link_strip_fade_pivot_ticks < vars->timer[arc]) {
            brightness = IntToFloat(vars->timer[arc] - oscillating_link_strip_fade_pivot_ticks) /
                         IntToFloat(oscillating_link_strip_reset_ticks - oscillating_link_strip_fade_pivot_ticks);
        } else {
            brightness = 1.0f - IntToFloat(vars->timer[arc]) / IntToFloat(oscillating_link_strip_fade_pivot_ticks);
        }
        quad[1].color[0] = quad[1].color[1] = quad[1].color[2] = quad[1].color[3] = FastTweenColor(
            oscillating_link_strip_fade_source_color, oscillating_link_strip_fade_target_color, brightness);
        u = 0.0f;
        for (j = 0; j < vars->points - 1; j++) {
            u = u + electric_arc_tex_u_step;
            if (1.0f < u) {
                u = u - 1.0f;
            }
            for (k = 0; k < 4; k++) {
                quad[1].uv[k][0] = target_link_strip_uvs[k][0] + u + electric_arc_tex_scroll;
            }
            for (n = 0; n < 4; n++) {
                FastVecAdd(quad[1].corner[n], oscillating_link_strip_quad_vertex_offsets[n],
                           &vars->point[arc][j + (n >> 1)]);
            }
            for (side = 0; side < 2; side++) {
                draw_world_quad(&quad[1], matrix[side], 0);
            }
        }
    }
}

/* One frame of the arcs. An arc starts as a straight line; each of its points gets a random velocity, the mean of three
   so that it stays smooth, and so it bends more and more until its time is over. The ends do not move. */
void update_electric_arcs(struct Moby *moby) {
    ArcVars *vars = (ArcVars *)moby->pvars;
    float scroll = (electric_arc_tex_scroll) + (electric_arc_tex_scroll_speed)*g_frame_time;
    int arc;
    (electric_arc_tex_scroll) = scroll;
    if (scroll > 1.0f)
        (electric_arc_tex_scroll) = scroll - 1.0f;
    for (arc = 0; arc < ARCS; arc++) {
        int number;
        int i;
        float *point;
        float *randoms;
        if (fast_dec_timer((int *)((char *)vars + 8960 + arc * 4))) {
            int points = vars->points;
            float random[points][4];
            char *timers = (char *)vars->timer;
            randoms = &random[0][0];
            i = 0;
            if (0 < vars->points) {
                point = (float *)((char *)vars + arc * sizeof(vars->point[0]));
                do {
                    float point_count;
                    float length;
                    float index;
                    float speed;
                    clear_u64_value(point);
                    point_count = (float)vars->points;
                    length = vars->distance;
                    index = (float)i;
                    speed = (electric_arc_jitter)*g_frame_time;
                    point[3] = 1.0f;
                    point[0] = index * (length / point_count);
                    random_vector(randoms + i * 4, 0.0f, speed);
                    point += 4;
                    i++;
                } while (i < vars->points);
            }
            number = 1;
            if (number < vars->points - 1) {
                point = (float *)((char *)vars + arc * sizeof(vars->point[0]) + ARC_VELOCITY(1));
                do {
                    FastVecAdd(point, random[number - 1], random[number]);
                    FastVecAdd(point, point, random[number + 1]);
                    FastVecScale(point, point, 0.333f);
                    number++;
                    point += 4;
                } while (number < vars->points - 1);
            }
            *(int *)(timers + (arc << 2)) = oscillating_link_strip_reset_ticks;
        } else {
            for (i = 1; i < vars->points - 1; i++) {
                float *place = (float *)((char *)vars + arc * sizeof(vars->point[0]) + i * 16);
                float *velocity =
                    (float *)((char *)vars + arc * sizeof(vars->point[0]) + ARC_VELOCITY(1) + i * 16 - 16);
                FastVecAdd(place, place, velocity);
            }
        }
    }
    if (fast_vec_dist(&moby->pos, hoven_camera_pos) < 48.0f)
        AddDrawCallback(draw_electric_arcs, moby);
}

extern float hero_pos[];

/* One of two lights with electricity between them. It swings between two points and always looks at the other one. The
   one with has_arcs makes the arcs, and hurts the hero who touches the straight line between them. */
void electric_arc_light_update(Moby *moby) {
    Vec4 a; /* a place, or a ball round the two */
    Vec4 b;
    u8 hit[48];
    ArcVars *vars = (ArcVars *)moby->pvars;
    LevelPath *path;
    float t;
    float half;
    int other;

    if (vars->other == -1) {
        return;
    }
    switch (moby->state) {
        case ARC_STARTS:
            oscillating_link_strip_fade_pivot_ticks = 22;
            oscillating_link_strip_reset_ticks = 45;
            vars->unk_231C = -1;
            vars->timer[1] = 11;
            vars->timer[2] = 23;
            vars->timer[3] = 34;
            vars->timer[0] = 0;
            moby->state = ARC_WORKS;
            break;
        case ARC_WORKS:
            moby->rot.z =
                fast_atan2(hoven_mobys[vars->other].pos.x - moby->pos.x, hoven_mobys[vars->other].pos.y - moby->pos.y);
            vars->distance = fast_vec_dist(&moby->pos, (char *)hoven_mobys + (vars->other << 8) + 16);
            vars->swing = FastAddRots(vars->swing, vars->swing_rate * DEG_TO_RAD * g_frame_time);
            path = l12_paths[vars->path];
            t = FastSin(vars->swing);
            if (DEG(90) < vars->swing && vars->swing < DEG(180)) {
                t = 2.0f - t;
            }
            if (-DEG(180) < vars->swing && vars->swing < -DEG(90)) {
                t = 2.0f - t;
            }
            half = 0.5f;
            t = t * half;
            t = t + half;
            if (1.0f < t) {
                t = t - 2.0f;
            }
            t = absolute_float(t);
            a.q = *(VecQuad *)&path->points[0];
            b.q = *(VecQuad *)&path->points[1];
            interpolate_vector(&moby->pos, &a, &b, t);
            if (vec_distance_xy(&moby->pos, hero_pos) > 64.0f) {
                return;
            }
            if (moby->visible == 0 && hoven_mobys[vars->other].visible == 0) {
                FastVecAdd(&a, &moby->pos, &hoven_mobys[vars->other].pos);
                FastVecScale(&a, &a, half);
                a.f[3] = 16.0f;
                if (FastBSphereCheck(&a, 32.0f) == -1) {
                    return;
                }
            }
            if (vars->cuboid != -1 && is_point_in_cuboid(hoven_camera_pos, vars->cuboid) != 0) {
                return;
            }
            if (vars->has_arcs == 0) {
                return;
            }
            update_electric_arcs(moby);
            other = vars->other;
            if (other == -1) {
                return;
            }
            qcopy(&a, &moby->pos.z); /* the same as pos: a quadword is always read from a multiple of 16 */
            qcopy(&b, &hoven_mobys[other].pos);
            make_hit_descriptor(hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, hoven_zero_vec);
            coll_line(&a, &b, 0, 0, hit);
            break;
    }
}

/* ---- The turret ---- */

/* Vars of the turret (MOBY_CLASS_HOVEN_TURRET) */
typedef struct HovenTurretVars {
    Manip guns; /* 0x00 turns the guns up and down */
    s32 target[10]; /* 0x40 of hoven_mobys, for the light in the HUD: the 5 guns of the ship and 5 helicopters */
    u8 pad_68[8];
    s16 shot_timer; /* 0x70 */
    s16 unk_72; /* 0x72 only set to 0 */
    f32 pitch; /* 0x74 of the guns, and the camera */
    f32 pitch_velocity; /* 0x78 */
    f32 yaw_velocity; /* 0x7C */
    s32 gun; /* 0x80 0 or 1: the two shoot in turn */
    s32 max_health; /* 0x84 only written */
    s32 aim_ticks; /* 0x88 goes up to 30 while a target is in the middle of the picture */
    f32 health; /* 0x8C */
    s32 hit_timer; /* 0x90 no hit counts while it runs */
    s32 planetbuster; /* 0x94 of hoven_mobys: the fight is won when it is gone */
    s32 unk_98; /* 0x98 only set to -1. Else what hangs on it would run while the hero is not on the turret */
    s32 pad_9C;
    f32 rest_z; /* 0xA0 */
    f32 turn_velocity; /* 0xA4 while it turns its back to the hero */
    s32 pad_A8;
    s16 end_timer; /* 0xAC after it was destroyed */
    s16 explosion_timer; /* 0xAE */
} HovenTurretVars;

enum HovenTurretState {
    TURRET_STARTS = 0,
    TURRET_WAITS = 3, /* for the hero */
    TURRET_IS_MANNED = 4,
    TURRET_WON = 5,
    TURRET_IS_DONE = 6,
    TURRET_DESTROYED = 7,
    TURRET_SCENE = 8 /* the scene after the fight */
};

enum HovenTurretAnim {
    TURRET_ANIM_EMPTY = 0,
    TURRET_ANIM_SHOOT_LEFT = 3, /* which of the two is which is not known */
    TURRET_ANIM_SHOOT_RIGHT = 4,
    TURRET_ANIM_MANNED = 5
};

#define TURRET_HEALTH 200.0f
#define TURRET_AIM_TICKS 30
#define TURRET_DESTROYED_TICKS 120 /* explosions round the camera, then the hero starts again */

extern int hoven_turret_manned MACRO_ADDR; /* 1 while the hero is in it */
extern int hoven_turret_destroyed MACRO_ADDR;
/* The same two. KEPT: near the global pointer, for the same code */
extern int turret_is_manned SDATA(D_L12_00161F80);
extern int turret_is_destroyed SDATA(D_L12_00161F84);
extern int planetbuster_defeated MACRO_ADDR;
extern int planetbuster_death_cam_active MACRO_ADDR; /* 1 from then on, while the camera shows how the ship falls */
/* sound_probe_ignore: the moby that does not dampen sounds. KEPT: through voice_pool, for the same code */
typedef struct SoundProbe {
    u8 pad_00[0x6C];
    Moby *ignore; /* 0x6C */
} SoundProbe;
#define PROBE_IGNORES ((SoundProbe *)voice_pool)->ignore
extern int vendor_stock[] MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
/* The eye in the space of the turret: 4 floats. KEPT: as a char, for the same code */
extern char hoven_turret_camera_local_offset;
extern float hoven_turret_pitch_min SDATA(hoven_turret_pitch_min); /* -45 degrees */
extern float hoven_turret_pitch_max SDATA(hoven_turret_pitch_max); /* 35 degrees */
/* Degrees per second, then per second and second */
extern float hoven_turret_yaw_input_rate SDATA(hoven_turret_yaw_input_rate); /* 150 */
extern float hoven_turret_pitch_input_rate SDATA(hoven_turret_pitch_input_rate); /* 70 */
extern float hoven_turret_yaw_acceleration_rate SDATA(hoven_turret_yaw_acceleration_rate); /* 240 */
extern float hoven_turret_pitch_acceleration_rate SDATA(hoven_turret_pitch_acceleration_rate); /* 180 */
extern float hoven_turret_yaw_braking_rate SDATA(hoven_turret_yaw_braking_rate); /* 360 */
extern float hoven_turret_pitch_braking_rate SDATA(hoven_turret_pitch_braking_rate); /* 720 */
extern float hoven_turret_firing_offset_rate SDATA(hoven_turret_firing_offset_rate); /* 50: the speed of its rockets */
extern float hoven_turret_destruction_view_offset_distance_min SDATA(hoven_turret_destruction_view_offset_distance_min);
extern float hoven_turret_destruction_view_offset_distance_max SDATA(hoven_turret_destruction_view_offset_distance_max);

extern void set_level_state_flag_88_v(void *) __asm__("func_L08_00315068");

/* Puts the camera into the turret; it looks where the guns point. */
void update_hoven_turret_camera(Moby *moby) {
    float place[8]; /* the place, then the angles */
    HovenTurretVars *vars = (HovenTurretVars *)moby->pvars;
    set_level_state_flag_88_v(moby);
    transform_vector_by_basis(place, &hoven_turret_camera_local_offset, &moby->rot_row0);
    FastVecAdd(place, place, &moby->pos);
    set_camera_position(place);
    place[4] = 0;
    place[5] = -vars->pitch;
    place[6] = FastAddRots(DEG(90), moby->rot.z);
    set_camera_rotation(place + 4);
}

/* Counts aim_ticks up while one of the targets is near the middle of the picture (7 degrees; for a gun of the ship 2 to
   the side and 3 up or down), down otherwise. It is only for the colour of the HUD.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/vendor/003028c8.c, FUN_L12_00303370. */
void update_hoven_turret_target_alignment_timer(void *turret) {
    HovenTurretVars *vars = (HovenTurretVars *)((struct Moby *)turret)->pvars;
    int found = 0;
    int i;
    Vec4 place;

    for (i = 0; i < 10; i++) {
        if (vars->target[i] != -1) {
            Moby *target = &hoven_mobys[vars->target[i]];
            float yaw_limit;
            float pitch_limit;
            float yaw;
            float pitch;

            qcopy(&place, &target->pos);
            yaw_limit = DEG(7);
            pitch_limit = yaw_limit;
            if (target->oclass == MOBY_CLASS_BLARG_HELICOPTER_326)
                place.f[2] += 1.5f;
            if (target->oclass == MOBY_CLASS_PLANETBUSTER_SHIP_GUN) {
                yaw_limit = DEG(2);
                pitch_limit = DEG(3);
                place.f[2] += 1.5f;
            }
            yaw = fast_atan2(place.f[0] - l12_camera.pos.f[0], place.f[1] - l12_camera.pos.f[1]);
            pitch = fast_atan2(vec_distance_xy(&l12_camera.pos, &place), place.f[2] - l12_camera.pos.f[2]);
            if (FastDiffRots(yaw, l12_camera.rot.f[2]) < yaw_limit &&
                FastDiffRots(pitch, -l12_camera.rot.f[1]) < pitch_limit)
                found = 1;
        }
    }
    if (!found) {
        fast_dec_timer(&vars->aim_ticks);
    } else {
        vars->aim_ticks += 2;
        if (scale_ticks(TURRET_AIM_TICKS) < vars->aim_ticks)
            vars->aim_ticks = scale_ticks(TURRET_AIM_TICKS);
    }
}

typedef int u128 __attribute__((mode(TI)));
typedef float AlignedVec[4] __attribute__((aligned(16)));

extern void draw_hoven_turret_hud(Moby *);
extern void draw_hoven_turret_destruction_fade(Moby *);

/* The turret. While the hero is near, it sinks 1.2 metres and turns its back to them; a hero within 1.3 metres of its
   middle, on the ground, gets in: the camera goes into the turret, the stick turns it, and Circle or Square shoots
   rockets. It is destroyed after 200 damage, and then the hero starts again. When the ship with the Planetbuster is
   gone, the way to the next level is open. hoven_turret_attempts counts how often the hero got in; giving up with more
   than half of the health does not count. The more tries, the easier it gets (blarg_helicopter_326_update,
   HovenShotUpdate, update_planetbuster_maximus_guns). */
void hoven_turret_update(Moby *moby) {
    HovenTurretVars *vars = (HovenTurretVars *)moby->pvars;

    PROBE_IGNORES = moby;
    switch (moby->state) {
        case TURRET_STARTS:
            turret_is_manned = 0;
            turret_is_destroyed = 0;
            if ((saved_mission_state)[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                moby->state = TURRET_IS_DONE;
            } else {
                AttachManipulator(moby, 0, &vars->guns);
                moby->state = TURRET_WAITS;
                vars->max_health = 200;
                moby->rot.y = 0.0f;
                vars->shot_timer = scale_ticks(30);
                vars->unk_72 = 0;
                vars->pitch_velocity = 0.0f;
                vars->yaw_velocity = 0.0f;
                vars->rest_z = moby->pos.z;
                vars->unk_98 = -1;
                moby->rot.z = DEG(180);
                PROBE_IGNORES = moby;
            }
            break;
        case TURRET_WAITS: {
            {
                AlignedVec unused;

                moby_point_position(moby, 3, unused);
            }
            if (vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < 7.0f || g_hero.ground_moby == moby) {
                moby->pos.z = moby->pos.z + ((vars->rest_z - 1.2f) - moby->pos.z) * 0.11f;
                vars->turn_velocity =
                    FastAddRots(vars->turn_velocity,
                                FastAddRots(FastSubRots(fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x,
                                                                   g_hero.motion.pos.f[1] - moby->pos.y),
                                                        moby->rot.z),
                                            DEG(90)) *
                                    0.01f) *
                    0.9f;
                moby->rot.z = FastAddRots(moby->rot.z, vars->turn_velocity);
            } else {
                if (moby->pos.z < vars->rest_z) {
                    moby->pos.z = moby->pos.z + g_frame_time;
                } else {
                    moby->pos.z = vars->rest_z;
                }
                if (g_hero.ground_moby != moby && vars->unk_98 != -1) {
                    Moby_PlaySound(2, 0, (int)moby);
                }
            }
            if (vec_distance_xy(&moby->pos, &g_hero.moby->pos) < 1.3f) {
                if (scale_ticks(15) < g_hero.grounded_frames) {
                    pose_camera_start(&moby->pos, &moby->rot, 1, 0, 0);
                    if (moby->next_seq != TURRET_ANIM_MANNED) {
                        MobySetAnimation(moby, TURRET_ANIM_MANNED, 0);
                    }
                    HeroL12_SetMoveState(HERO_STATE_RIDE, 1);
                    update_hoven_turret_camera(moby);
                    vars->health = TURRET_HEALTH;
                    moby->hit_slot = MOBY_NO_HIT;
                    hoven_turret_attempts++;
                    moby->state = TURRET_IS_MANNED;
                }
            }
            break;
        }
        case TURRET_IS_MANNED:
            turret_is_manned = 1;
            g_hero.hide_hero = 1;
            g_hero.collision_off_frames = scale_ticks(120);
            g_hero.invulnerable_frames = scale_ticks(120);
            if (hoven_game_mode != GAME_MODE_CUTSCENE && planetbuster_death_cam_active == 0) {
                AddDrawCallback(draw_hoven_turret_hud, moby);
            }
            update_hoven_turret_target_alignment_timer(moby);
            if (fast_dec_timer(&vars->hit_timer)) {
                HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
                if (hit != 0) {
                    vars->hit_timer = scale_ticks(4);
                    vars->health = vars->health - hit->damage;
                }
                moby->hit_slot = MOBY_NO_HIT;
            }
            if (planetbuster_defeated == 0) {
                if (g_hero.ship_flags & SHIP_IS_LEFT) {
                    if (vars->health > TURRET_HEALTH / 2) {
                        hoven_turret_attempts--;
                    }
                    g_hero.ship_flags = 0;
                    count_hero_death();
                }
                if (vars->health <= 0.0f) {
                    turret_is_destroyed = 1;
                    vars->end_timer = scale_ticks(TURRET_DESTROYED_TICKS);
                    moby->state = TURRET_DESTROYED;
                    break;
                }
            }
            if (vars->planetbuster != -1 && (s8)HOVEN_MOBY_R(vars->planetbuster)->state < 0) {
                if (hoven_game_mode == GAME_MODE_CUTSCENE) {
                    if (vars->guns.attached != 0) {
                        DetachManipulator(moby, &vars->guns);
                    }
                    if (moby->next_seq != TURRET_ANIM_EMPTY) {
                        MobySetAnimation(moby, TURRET_ANIM_EMPTY, 0);
                    }
                    moby->pos.z = vars->rest_z;
                    moby->rot.z = DEG(180);
                } else {
                    mission_set_done(moby->mission);
                    PlayMovieEntryIfIdle(13);
                    unlock_planet(LEVEL_GEMLIK);
                    {
                        AlignedVec place = {328.4f, 338.7f, 60.98f}; /* next to the turret */
                        AlignedVec angles = {0.0f, 0.0f, -1.7f};

                        turret_is_manned = 0;
                        place_hero(place, angles, HERO_STATE_IDLE, 1);
                    }
                    moby->state = TURRET_WON;
                    break;
                }
            }
            if (planetbuster_death_cam_active != 0) {
                break;
            }
            {
                float stick[2];
                float up;
                float yaw_goal;
                float pitch_goal;

                stick[0] = g_hero.stick_x;
                up = g_hero.stick_y;
                if (vendor_stock[3] == 0) { /* the option "invert52" is off (assumed: its name) */
                    up = -up;
                }
                stick[1] = up;
                yaw_goal = hoven_turret_yaw_input_rate * DEG_TO_RAD * g_frame_time * -stick[0];
                if ((vars->yaw_velocity >= 0.0f && vars->yaw_velocity < yaw_goal) ||
                    (vars->yaw_velocity <= 0.0f && yaw_goal < vars->yaw_velocity)) {
                    ApproachValue(&vars->yaw_velocity, yaw_goal,
                                  hoven_turret_yaw_acceleration_rate * DEG_TO_RAD * g_frame_time_sq);
                } else {
                    ApproachValue(&vars->yaw_velocity, yaw_goal,
                                  hoven_turret_yaw_braking_rate * DEG_TO_RAD * g_frame_time_sq);
                }
                moby->rot.z = FastAddRots(moby->rot.z, vars->yaw_velocity);
                pitch_goal = -(hoven_turret_pitch_input_rate * DEG_TO_RAD * g_frame_time) * -stick[1];
                if ((vars->pitch_velocity >= 0.0f && vars->pitch_velocity < pitch_goal) ||
                    (vars->pitch_velocity <= 0.0f && pitch_goal < vars->pitch_velocity)) {
                    ApproachValue(&vars->pitch_velocity, pitch_goal,
                                  hoven_turret_pitch_acceleration_rate * DEG_TO_RAD * g_frame_time_sq);
                } else {
                    ApproachValue(&vars->pitch_velocity, pitch_goal,
                                  hoven_turret_pitch_braking_rate * DEG_TO_RAD * g_frame_time_sq);
                }
                vars->pitch = FastAddRots(vars->pitch, vars->pitch_velocity);
                if (vars->pitch > hoven_turret_pitch_max) {
                    vars->pitch = hoven_turret_pitch_max;
                }
                if (vars->pitch < hoven_turret_pitch_min) {
                    vars->pitch = hoven_turret_pitch_min;
                }
                build_axis_rotation_quaternion(&vars->guns.quat, 1, -vars->pitch);
                if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                    MobyBlendAnimation(moby, TURRET_ANIM_MANNED, 0, 1);
                }
                FastDecTimer(&vars->shot_timer);
                if ((PAD_HELD & (PAD_CIRCLE | PAD_SQUARE)) && vars->shot_timer == 0) {
                    AlignedVec velocity;
                    AlignedVec muzzle;
                    float yaw;
                    int i;

                    MobyBlendAnimation(moby, vars->gun == 1 ? TURRET_ANIM_SHOOT_RIGHT : TURRET_ANIM_SHOOT_LEFT, 0, 1);
                    yaw = FastAddRots(moby->rot.z, DEG(90));
                    BuildSphericalOffset(velocity, hoven_turret_firing_offset_rate * g_frame_time, yaw, vars->pitch);
                    if (vars->gun == 1) {
                        vars->gun = 0;
                        moby_point_position(moby, 2, muzzle);
                    } else {
                        moby_point_position(moby, 1, muzzle);
                        vars->gun = 1;
                    }
                    FastVecAdd(muzzle, muzzle, velocity);
                    FastVecAdd(muzzle, muzzle, velocity);
                    FastVecAdd(muzzle, muzzle, velocity);
                    spawn_turret_shell(moby, muzzle, velocity, 0);
                    Moby_PlaySound(0, 0, (int)moby);
                    l12_camera.shake[0].amplitude = 0.03f;
                    l12_camera.shake[0].frames = scale_ticks(10);
                    l12_camera.shake[1].amplitude = 0.03f;
                    l12_camera.shake[1].frames = scale_ticks(7);
                    vars->shot_timer = scale_ticks(20);
                    for (i = 0; i < 5; i++) {
                        AlignedVec smoke;
                        AlignedVec random;

                        *(u128 *)random = 0;
                        random[0] = random_float_between(-1.0f, 1.0f);
                        random[1] = random_float_between(-1.0f, 1.0f);
                        random[2] = random_float_between(-1.0f, 1.0f);
                        *(u128 *)smoke = *(u128 *)random;
                        vec_scale_to_length(smoke, smoke,
                                            FastVecLength(velocity) * (frame_scale * (0.65f - 1.0f) + 1.0f));
                        FastVecAdd(smoke, velocity, smoke);
                        vec_scale_to_length(smoke, smoke,
                                            random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                        spawn_fading_particle(muzzle, smoke, 0x5F2F4F6F,
                                              random_int_between(scale_ticks(5), scale_ticks(10)), 50000.0f);
                    }
                    vec_scale_to_length(velocity, velocity, g_frame_time * 0.5f);
                    spawn_fading_particle(muzzle, velocity, 0x2F4F7F7F,
                                          random_int_between(scale_ticks(4), scale_ticks(7)), 500000.0f);
                }
                if (planetbuster_death_cam_active == 0) {
                    update_hoven_turret_camera(moby);
                }
            }
            break;
        case TURRET_DESTROYED:
            AddDrawCallback(draw_hoven_turret_destruction_fade, moby);
            if (FastDecTimer(&vars->explosion_timer)) {
                AlignedVec place;
                float distance;
                float yaw;
                float pitch;
                float size;

                distance = random_float_between(hoven_turret_destruction_view_offset_distance_min,
                                                hoven_turret_destruction_view_offset_distance_max);
                yaw = FastAddRots(l12_camera.rot.f[2], randf_sym(0.0f, DEG(30)));
                pitch = FastAddRots(l12_camera.rot.f[1], randf_sym(0.0f, DEG(30)));
                qcopy(place, &l12_camera.pos);
                AddSphericalOffset(place, place, distance, yaw, pitch);
                size = random_float_between(0.5f, 1.3f);
                spawn_explosion_v(moby, hoven_zero_vec, place, 0.0f, 0.0f, 7, 15, 25, size, size * 0.57f, 10.0f, 3,
                                  0.7f, 0.0f, 0, 0, -1, 0);
                vars->explosion_timer = scale_ticks(random_int_between(5, 13));
            }
            if (FastDecTimer(&vars->end_timer)) {
                count_hero_death();
            }
            break;
        case TURRET_WON:
            if (hoven_game_mode != GAME_MODE_CUTSCENE) {
                start_scene(1);
                moby->state = TURRET_SCENE;
            }
            break;
        case TURRET_SCENE:
            if (hoven_game_mode != GAME_MODE_CUTSCENE) {
                memcard_Save(0, -1);
                moby->state = TURRET_IS_DONE;
            }
            break;
        case TURRET_IS_DONE:
            if (moby->next_seq != TURRET_ANIM_EMPTY) {
                MobySetAnimation(moby, TURRET_ANIM_EMPTY, 0);
            }
            break;
    }
}

extern long GetEffectTex_r2(int) __asm__("func_001F4868");
extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");
extern void draw_geometry_quad_5188_v(void *, void *, void *, long, int) __asm__("func_L02_0020BF88");

/* The HUD of the turret: on the left below the middle a round frame, in it a dial of 32 pieces for its health; and
   round the middle of the picture two needles. Places and sizes are in dots, from the middle of the picture. Texture
   coordinates: x in the low half, y in the high half. */
#define DIAL_PIECES 32
#define DIAL_PIECE_ANGLE 0.19634955f /* 1/32 of the way round */
#define DIAL_TEXTURE 6
extern float hoven_turret_hud_gauge_center_x SDATA(hoven_turret_hud_gauge_center_x);
extern float hoven_turret_hud_gauge_center_y SDATA(hoven_turret_hud_gauge_center_y);
extern float hoven_turret_hud_frame_half_width SDATA(hoven_turret_hud_frame_half_width);
extern float hoven_turret_hud_frame_half_height SDATA(hoven_turret_hud_frame_half_height);
extern int hoven_turret_hud_frame_color SDATA(hoven_turret_hud_frame_color);
extern int hoven_turret_hud_frame_vertex_0_uv SDATA(hoven_turret_hud_frame_vertex_0_uv);
extern int hoven_turret_hud_frame_vertex_1_uv SDATA(hoven_turret_hud_frame_vertex_1_uv);
extern int hoven_turret_hud_frame_vertex_2_uv SDATA(hoven_turret_hud_frame_vertex_2_uv);
extern int hoven_turret_hud_frame_vertex_3_uv SDATA(hoven_turret_hud_frame_vertex_3_uv);
extern int hoven_turret_hud_frame_texture_index_offset SDATA(hoven_turret_hud_frame_texture_index_offset);
extern float hoven_turret_hud_health_dial_radius_x SDATA(hoven_turret_hud_health_dial_radius_x);
extern float hoven_turret_hud_health_dial_radius_y SDATA(hoven_turret_hud_health_dial_radius_y);
extern int hoven_turret_hud_health_dial_vertex_0_uv SDATA(hoven_turret_hud_health_dial_vertex_0_uv);
extern int hoven_turret_hud_health_dial_vertex_1_uv SDATA(hoven_turret_hud_health_dial_vertex_1_uv);
extern int hoven_turret_hud_health_dial_vertex_2_uv SDATA(hoven_turret_hud_health_dial_vertex_2_uv);
extern int hoven_turret_hud_health_dial_vertex_3_uv SDATA(hoven_turret_hud_health_dial_vertex_3_uv);
extern float hoven_turret_hud_orientation_indicator_radius_x SDATA(hoven_turret_hud_orientation_indicator_radius_x);
extern float hoven_turret_hud_orientation_indicator_radius_y SDATA(hoven_turret_hud_orientation_indicator_radius_y);
extern int hoven_turret_hud_orientation_indicator_vertex_0_uv SDATA(hoven_turret_hud_orientation_indicator_vertex_0_uv);
extern int hoven_turret_hud_orientation_indicator_vertex_1_uv SDATA(hoven_turret_hud_orientation_indicator_vertex_1_uv);
extern int hoven_turret_hud_orientation_indicator_vertex_2_uv SDATA(hoven_turret_hud_orientation_indicator_vertex_2_uv);
extern int hoven_turret_hud_orientation_indicator_vertex_3_uv SDATA(hoven_turret_hud_orientation_indicator_vertex_3_uv);
extern int hoven_turret_hud_yaw_indicator_texture_index SDATA(hoven_turret_hud_yaw_indicator_texture_index);
extern int hoven_turret_hud_pitch_indicator_texture_index SDATA(hoven_turret_hud_pitch_indicator_texture_index);

/* A corner on the screen, for the GS: z in the highest half, y above x, both in 16ths of a dot from 0x8000 on.
   CORNER_Y takes 16ths, CORNER_X whole dots and CORNER_X_FINE 16ths. KEPT: two ways for x, for the same code. */
#define CORNER_Z 0xFFFFF000000000L
#define CORNER_Y(y) (u32)((truncate_float_to_s32_r(y) << 16) - (int)0x80000000)
#define CORNER_X(x) ((truncate_float_to_s32_r(x) << 4) + 0x8000)
#define CORNER_X_FINE(x) (truncate_float_to_s32_r(x) + 0x8000)
#define START_CORNERS  \
    xyz[3] = CORNER_Z; \
    xyz[2] = CORNER_Z; \
    xyz[1] = CORNER_Z; \
    xyz[0] = CORNER_Z;
#define SET_COLORS(c) \
    color[3] = c;     \
    color[2] = c;     \
    color[1] = c;     \
    color[0] = c;

/* The corner `n` of a needle that is turned by `turn`: `corner` is where it is on the circle. */
#define NEEDLE_CORNER(n, turn, corner)                                                            \
    angle = FastNormalizeAngle(FastAddRots(turn, corner));                                        \
    xyz[n] += CORNER_Y(FastSin(angle) * hoven_turret_hud_orientation_indicator_radius_y * 16.0f); \
    xyz[n] += CORNER_X_FINE(FastCos(angle) * hoven_turret_hud_orientation_indicator_radius_x * 16.0f);

/* Draws the HUD of the turret. The pieces of the dial go dark one after the other, and the dial goes from green to
   yellow to red with its health. The needles turn with the turret, 4 times as far, and with the guns, 8 times as far;
   they go from green to red while a target is in the middle of the picture. The needles are drawn round the middle of
   the picture, not in the dial: they are the sight (assumed). */
void draw_hoven_turret_hud(Moby *moby) {
    int uv[4];
    long xyz[4];
    int color[4];
    HovenTurretVars *vars = (HovenTurretVars *)moby->pvars;
    long texture;
    int dark_pieces;
    int c;
    int dark;
    int i;
    int j;
    float angle;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    uv[0] = hoven_turret_hud_frame_vertex_0_uv;
    uv[1] = hoven_turret_hud_frame_vertex_1_uv;
    uv[2] = hoven_turret_hud_frame_vertex_2_uv;
    uv[3] = hoven_turret_hud_frame_vertex_3_uv;
    SET_COLORS(hoven_turret_hud_frame_color)
    texture = GetEffectTex_r2(hoven_turret_hud_frame_texture_index_offset + 40);
    /* the frame: one quarter, drawn four times */
    for (i = 0; i < 4; i++) {
        float side;
        float down;
        if (i & 1) {
            side = -1.0f;
        } else {
            side = 1.0f;
        }
        if (i >= 2) {
            down = -1.0f;
        } else {
            down = 1.0f;
        }
        START_CORNERS
        xyz[0] += CORNER_Y((hoven_turret_hud_gauge_center_y + hoven_turret_hud_frame_half_height * down) * 16.0f);
        xyz[0] += CORNER_X(hoven_turret_hud_gauge_center_x + hoven_turret_hud_frame_half_width * side);
        xyz[1] += CORNER_Y(hoven_turret_hud_gauge_center_y * 16.0f);
        xyz[1] += CORNER_X(hoven_turret_hud_gauge_center_x + hoven_turret_hud_frame_half_width * side);
        xyz[2] += CORNER_Y((hoven_turret_hud_gauge_center_y + hoven_turret_hud_frame_half_height * down) * 16.0f);
        xyz[2] += CORNER_X(hoven_turret_hud_gauge_center_x);
        xyz[3] += CORNER_Y(hoven_turret_hud_gauge_center_y * 16.0f);
        xyz[3] += CORNER_X(hoven_turret_hud_gauge_center_x);
        draw_geometry_quad_5188_v(xyz, uv, color, texture, 1);
    }
    texture = GetEffectTex_r2(DIAL_TEXTURE);
    uv[0] = hoven_turret_hud_health_dial_vertex_0_uv;
    uv[1] = hoven_turret_hud_health_dial_vertex_1_uv;
    uv[2] = hoven_turret_hud_health_dial_vertex_2_uv;
    uv[3] = hoven_turret_hud_health_dial_vertex_3_uv;
    if (vars->health > TURRET_HEALTH / 2) {
        c = FastTweenColor(0x6000FFFF, 0x6000FF00, (vars->health - TURRET_HEALTH / 2) / (TURRET_HEALTH / 2));
    } else {
        c = FastTweenColor(0x600000FF, 0x6000FFFF, vars->health / (TURRET_HEALTH / 2));
    }
    dark_pieces = truncate_float_to_s32_r((1.0f - vars->health / TURRET_HEALTH) * 32.0f);
    dark = (c & 0xFFFFFF) + 0x20000000;
    for (j = 0; j < DIAL_PIECES; j++) {
        float from, to;
        int x0, y0, x1, y1;
        if (j >= dark_pieces) {
            SET_COLORS(c)
        } else {
            SET_COLORS(dark)
        }
        from = FastNormalizeAngle((float)j * DIAL_PIECE_ANGLE);
        to = FastAddRots(from, DIAL_PIECE_ANGLE);
        x0 = truncate_float_to_s32_r(hoven_turret_hud_health_dial_radius_x * FastSin(from));
        y0 = truncate_float_to_s32_r(hoven_turret_hud_health_dial_radius_y * -FastCos(from));
        x1 = truncate_float_to_s32_r(hoven_turret_hud_health_dial_radius_x * FastSin(to));
        y1 = truncate_float_to_s32_r(hoven_turret_hud_health_dial_radius_y * -FastCos(to));
        START_CORNERS
        xyz[0] += CORNER_Y((hoven_turret_hud_gauge_center_y + (float)y1) * 16.0f);
        xyz[0] += CORNER_X(hoven_turret_hud_gauge_center_x + (float)x1);
        xyz[1] += CORNER_Y(hoven_turret_hud_gauge_center_y * 16.0f);
        xyz[1] += CORNER_X(hoven_turret_hud_gauge_center_x);
        xyz[2] += CORNER_Y((hoven_turret_hud_gauge_center_y + (float)y0) * 16.0f);
        xyz[2] += CORNER_X(hoven_turret_hud_gauge_center_x + (float)x0);
        xyz[3] += CORNER_Y(hoven_turret_hud_gauge_center_y * 16.0f);
        xyz[3] += CORNER_X(hoven_turret_hud_gauge_center_x);
        draw_geometry_quad_5188_v(xyz, uv, color, texture, 1);
    }
    if (scale_ticks(TURRET_AIM_TICKS / 2) < vars->aim_ticks) {
        c = FastTweenColor(0x5000FFFF, 0x500000FF,
                           IntToFloat(vars->aim_ticks - scale_ticks(TURRET_AIM_TICKS / 2)) /
                               (float)scale_ticks(TURRET_AIM_TICKS / 2));
    } else {
        c = FastTweenColor(0x5000FF00, 0x5000FFFF,
                           IntToFloat(vars->aim_ticks) / (float)scale_ticks(TURRET_AIM_TICKS / 2));
    }
    uv[0] = hoven_turret_hud_orientation_indicator_vertex_0_uv;
    uv[1] = hoven_turret_hud_orientation_indicator_vertex_1_uv;
    uv[2] = hoven_turret_hud_orientation_indicator_vertex_2_uv;
    uv[3] = hoven_turret_hud_orientation_indicator_vertex_3_uv;
    SET_COLORS(c)
    START_CORNERS
    NEEDLE_CORNER(0, moby->rot.z * 4.0f, 0.0f)
    NEEDLE_CORNER(1, moby->rot.z * 4.0f, DEG(90))
    NEEDLE_CORNER(2, moby->rot.z * 4.0f, -DEG(90))
    NEEDLE_CORNER(3, moby->rot.z * 4.0f, DEG(180))
    draw_geometry_quad_5188_v(xyz, uv, color, GetEffectTex(hoven_turret_hud_yaw_indicator_texture_index), 1);
    START_CORNERS
    NEEDLE_CORNER(0, vars->pitch * 8.0f, 0.0f)
    NEEDLE_CORNER(1, vars->pitch * 8.0f, DEG(90))
    NEEDLE_CORNER(2, vars->pitch * 8.0f, -DEG(90))
    NEEDLE_CORNER(3, vars->pitch * 8.0f, DEG(180))
    draw_geometry_quad_5188_v(xyz, uv, color, GetEffectTex(hoven_turret_hud_pitch_indicator_texture_index), 1);
}

/* The picture goes red in the last 80 ticks before the hero starts again. */
void draw_hoven_turret_destruction_fade(Moby *moby) {
    HovenTurretVars *vars = (HovenTurretVars *)moby->pvars;
    int fade_ticks = scale_ticks(80);
    int left = vars->end_timer;
    if (left < fade_ticks) {
        emit_rgba_draw_packet(170, 0, 0, (fade_ticks - left) * 80 / fade_ticks);
    }
}

/* ---- The homing mines ---- */

/* Vars of a mine (MOBY_CLASS_MINE_1269) */
typedef struct MineVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    Vec4 start; /* 0x60 */
    f32 speed; /* 0x70 */
    f32 bob; /* 0x74 how far it is above or below its height now */
    f32 bob_angle; /* 0x78 */
    f32 rise_velocity; /* 0x7C */
    f32 side; /* 0x80 it comes from 40 degrees to one side when it is near */
    s32 ticks; /* 0x84 since it came out */
} MineVars;

enum MineState { MINE_STARTS = 0, MINE_CHASES = 1, MINE_BURSTS = 2 };
enum MineAnim { MINE_ANIM_SHUT = 0, MINE_ANIM_OPENS = 1, MINE_ANIM_OPEN = 2 }; /* its spikes come out (assumed) */

#define MINE_RISE_TICKS 30 /* it goes up; from the 15th on it also flies */
#define MINE_SPEED 5.75f /* metres per second */

extern int coll_sphere_mobys_v(void *, int, struct Moby *, void *, float) __asm__("func_L00_001F2BE8");
extern void jet_animate_v(float, struct Moby *) __asm__("func_L00_0025B040");
extern struct Moby *hit_moby;

/* A homing mine: it comes out of its spawner, rises for half a second, flies to its target, half a metre above the
   ground. It bursts when it touches something, and any hit but one of another mine destroys it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/vendor/003028c8.c, FUN_L12_00304e00. */
void HovenHomingMineUpdate(struct Moby *moby) {
    MineVars *vars = (MineVars *)moby->pvars;
    MobyTargetInfo *info = &vars->info;
    TargetLock lock;
    f32 velocity[3];
    HitInfo hit_info;
    Vec4 push;
    Vec4 middle;
    int result;
    HitMessage *hit;
    float yaw;
    float way;
    float ground;
    float height;

    FindNearestTargetMoby(moby, &lock, 8.0f);
    hit = MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_ELECTRIC, 0);
    ComputeHitResponse(moby, hit, info, 0, &result, 0, 0, HIT_WEIGHT_OF_TARGET);
    if (vec_distance_xy(&moby->pos, &lock) < 0.25f ||
        (result >= HIT_RESULT_HIT && hit != 0 && ((Moby *)hit->source)->oclass != MOBY_CLASS_MINE_1269)) {
        spawn_explosion(moby, hoven_zero_vec, 0, 0.0f, 0.0f, 3, 3, 5, 1.0f, 0.5f, 4.0f, 0.7f, 2, 7.0f, 0, 0, -1, 0);
        SetDeathBits(moby, 0, -1);
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case MINE_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            qcopy(&vars->start, &moby->pos);
            moby->state = MINE_CHASES;
            vars->side = DEG(40);
            if (moby->parent != 0 && ((struct Moby *)moby->parent)->command != 0)
                vars->side = -vars->side;
            vars->ticks = 0;
            break;
        case MINE_CHASES:
            vars->ticks++;
            if (vars->ticks < scale_ticks(MINE_RISE_TICKS))
                moby->pos.z += FastSin((f32)vars->ticks * DEG(180) / (f32)scale_ticks(MINE_RISE_TICKS)) * 0.07f;
            if (scale_ticks(15) < vars->ticks)
                vars->speed += g_frame_time_sq * 30.0f;
            if (scale_ticks(MINE_RISE_TICKS) < vars->ticks) {
                if (moby->next_seq == MINE_ANIM_SHUT)
                    MobyBlendAnimation(moby, MINE_ANIM_OPENS, 0, 2);
                if (moby->next_seq == MINE_ANIM_OPENS && (moby->anim_flags & MOBY_ANIM_LOOPED))
                    MobyBlendAnimation(moby, MINE_ANIM_OPEN, 0, 2);
            }
            if (g_frame_time * MINE_SPEED < vars->speed)
                vars->speed = g_frame_time * MINE_SPEED;
            yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
            way = yaw;
            if (vec_distance_xy(&moby->pos, &lock) < 7.0f)
                way = FastAddRots(yaw, vars->side);
            velocity[0] = FastCos(way) * vars->speed;
            velocity[1] = FastSin(way) * vars->speed;
            velocity[2] = 0.0f;
            FastVecAdd(&moby->pos, &moby->pos, velocity);
            if (scale_ticks(MINE_RISE_TICKS) < vars->ticks) {
                vars->bob_angle = FastAddRots(vars->bob_angle, g_frame_time * DEG(300));
                moby->pos.z -= vars->bob;
                vars->bob = FastSin(vars->bob_angle) * 0.1f;
                moby->pos.z += vars->bob;
            }
            if (scale_ticks(MINE_RISE_TICKS) < vars->ticks) {
                ground = probe_ground_height(&moby->pos, 0, 0.5f);
                if (ground < g_hero.ground_z.f)
                    ground = g_hero.ground_z.f;
                height = ground - moby->pos.z;
                if (height < 0.5f && -3.0f < height)
                    Spring(&moby->pos.z, &vars->rise_velocity, ground + 0.58f, g_frame_scale_sq * 0.02f,
                           g_frame_scale_sq * 0.3f, g_frame_time * 4.0f);
            }
            if (scale_ticks(MINE_RISE_TICKS) < vars->ticks) {
                push.f[0] = FastCos(yaw) * 0.3f;
                push.f[1] = FastSin(yaw) * 0.3f;
                push.f[3] = HIT_PUSH_MARK;
                push.f[2] = 1.2f;
                make_hit_descriptor(&hit_info, moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, &push);
                qcopy(&middle, &moby->pos);
                middle.f[2] += 0.4f;
                if (!coll_sphere_mobys_v(&middle, COLL_BOTH_SIDES, moby, &hit_info, 0.4f) || hit_moby == 0 ||
                    hit_moby->oclass == MOBY_CLASS_MINE_1269 || hit_moby == moby->parent) {
                    qcopy(&middle, &moby->pos);
                    middle.f[2] += 0.35f;
                    if (coll_sphere_v(&middle, 0, moby, 0.35f))
                        moby->state = MINE_BURSTS;
                } else {
                    moby->state = MINE_BURSTS;
                }
            }
            break;
        case MINE_BURSTS:
            spawn_explosion(moby, hoven_zero_vec, 0, 0.0f, 0.0f, 5, 15, 25, 2.0f, 1.0f, 4.0f, 1.0f, 2, 7.0f, 0, 9, -1,
                            0);
            DeleteMoby(moby);
            return;
    }
    jet_animate_v(1.0f, moby);
}

/* ---- The Planetbuster ---- */

/* The Planetbuster is a bomb (MOBY_CLASS_PLANETBUSTER) below a ship. The ship is one moby, the middle
   of its hull (..._1274), with the vars here, and 17 parts that follow it: pieces of the hull, 5 guns (..._1278), 6
   barrels (..._1277; assumed from their shape) and the bomb. */
#define SHIP_PARTS 17
#define SHIP_GUNS 5
#define SHIP_ITSELF 17 /* as the number of a part: the moby with the vars */
#define SHIP_BARREL_CLASS MOBY_CLASS_PLANETBUSTER_MAXIMUS_PART_1277

/* A part of the ship, and where it is: capture_linked_moby_relative_transforms writes it, and
   apply_linked_moby_relative_transforms puts the part there. */
typedef struct ShipPart {
    Vec4f pos; /* 0x00 */
    Vec4f rot; /* 0x10 */
    s32 moby; /* 0x20 of hoven_mobys, -1 it has come off */
    u8 pad_24[12];
} ShipPart;

/* Vars of the ship. The arrays with 18 are for the 17 parts and SHIP_ITSELF, when they fall. */
typedef struct PlanetbusterVars {
    ShipPart part[SHIP_PARTS]; /* 0x000 */
    Vec4f velocity[SHIP_PARTS + 1]; /* 0x330 per frame */
    Vec4f spin[SHIP_PARTS + 1]; /* 0x450 per frame; w: how fast a barrel turns downwards */
    f32 gravity[SHIP_PARTS + 1]; /* 0x570 per frame */
    u8 pad_5B8[8];
    s32 path; /* 0x5C0 of l12_paths */
    s32 pad_5C4;
    f32 bob_angle; /* 0x5C8 it goes up and down a little */
    f32 bob; /* 0x5CC */
    s32 gun[SHIP_GUNS]; /* 0x5D0 numbers of parts */
    f32 sway_a; /* 0x5E4 two angles: it leans a little to all sides */
    f32 sway_b; /* 0x5E8 */
    s32 start_cuboid; /* 0x5EC it flies off when the hero is in there, or in the turret */
    f32 speed; /* 0x5F0 */
    f32 turn_velocity; /* 0x5F4 */
    s16 path_point; /* 0x5F8 */
    s16 fall_frames; /* 0x5FA */
    s16 health; /* 0x5FC 100, and 20 less for each gun that is gone */
    u8 pad_5FE[6];
    s32 voice; /* 0x604 of its sound, -1 none */
    s32 first_camera; /* 0x608 of hoven_cuboids: the camera goes from here to there while it falls; -1 none */
    s32 last_camera; /* 0x60C */
    f32 camera_way; /* 0x610 0 to 1 */
    f32 camera_velocity; /* 0x614 */
    f32 rest_z; /* 0x618 */
    s32 far_up_cuboid; /* 0x61C like up_cuboid, but 19 metres, and only for a hero below SHIP_LOW_Z */
    s32 far_up_timer; /* 0x620 and for 90 ticks after that */
    s32 hidden_cuboid; /* 0x624 nothing of it is there while the camera is in here */
    s32 up_cuboid; /* 0x628 10 metres */
    f32 rise_velocity; /* 0x62C */
} PlanetbusterVars;

/* KEPT: vars->part[number], and the row `number` of velocity[] and spin[] (as row 0 of vars moved by that many rows),
   for the same code */
#define PART(number) (vars->part + (number))
#define FALL(number) ((PlanetbusterVars *)((char *)vars + (number) * sizeof(Vec4f)))

enum PlanetbusterState {
    SHIP_STARTS = 0,
    SHIP_WAITS = 1,
    SHIP_FLIES = 2, /* along its path, and shoots */
    SHIP_STANDS = 3, /* at the end of it, and shoots */
    SHIP_FALLS = 4
};

/* Moby.command of the ship while it falls */
enum PlanetbusterFall { FALL_CAMERA_STARTS = 0, FALL_CAMERA_MOVES = 1, FALL_IS_OVER = 2 };

/* Vars of a gun of the ship */
typedef struct ShipGunVars {
    JointTurn barrels; /* 0x00 */
    f32 health; /* 0x80 */
    s32 hit_timer; /* 0x84 no hit counts while it runs */
    s32 pad_88;
    f32 side; /* 0x8C 1 or -1: which side of its target it turns to next */
    s16 has_aimed; /* 0x90 1: it looked at its target once, and now sweeps to and fro */
    u8 pause_timer; /* 0x92 after a shot */
    u8 sound_timer; /* 0x93 */
    f32 yaw_velocity; /* 0x94 */
    s16 wait_timer; /* 0x98 */
    s16 barrel; /* 0x9A 0 or 1: the two shoot in turn */
    s16 shot_timer; /* 0x9C */
    s16 fire_timer; /* 0x9E it goes on shooting after its target is in front of it */
} ShipGunVars;

#define SHIP_GUN_HEALTH 10.0f
#define SHIP_GUN_SMOKES 10.0f /* below this */

extern int planetbuster_near_ticks SDATA(planetbuster_near_ticks);
/* The same as hoven_turret_attempts and planetbuster_defeated. KEPT: near the global pointer, for the same code */
extern int turret_attempts SDATA(D_L12_00161FA0);
extern int ship_is_defeated SDATA(D_L12_00161FA4);
/* Frames since the ship stands; 0 again when the hero is more than 90 metres away or 7 above or below it. Set to 4000
   when a hero who is not in the turret hits a gun. */
#define near_ticks planetbuster_near_ticks
extern int planetbuster_maximus_gun_part_slots[]; /* for each gun the part that it stands on, and takes with it */
extern int
    planetbuster_detached_part_ids[]; /* the mobys of the parts that fall: 0 none, -1 gone; the last one is 1 when
                                                the ship itself falls */

extern float step_angle_toward_target_v(float *, float, int, float) __asm__("func_L00_0025CC58");
extern void initialize_planetbuster_maximus_detached_part_motion(struct Moby *moby, int number);
extern void update_planetbuster_maximus_detached_parts(char *);

/* A random place round `at`: `near` to `far` away */
#define PLACE_AROUND(at, near, far)         \
    angle = random_angle_radians();         \
    size = random_float_between(near, far); \
    (at)[0] += FastCos(angle) * size;       \
    (at)[1] += FastSin(angle) * size;

/* The guns of the ship: each turns to the turret or the hero, sweeps to and fro over them, and shoots. While nobody is
   in the turret they only shoot at a hero within 80 metres of the ship and 4 of its height, and only when near_ticks is
   over 20 seconds or the hero has shot at a gun. Only hits from the turret hurt them: 1 for a gun, 0.2 for the part it
   stands on. When the health of the ship is 0 it falls. A gun that is gone makes smoke once and its part comes off;
   with number 4 of vars->gun the barrels come off too. A gun with less than all of its health smokes, the more the less
   it has. */
void update_planetbuster_maximus_guns(Moby *moby) {
    PlanetbusterVars *vars = (PlanetbusterVars *)moby->pvars;
    int i;
    float place[4];
    float velocity[4]; /* and other vectors */
    float aim[4];
    float spark_velocity[4];
    float *p_velocity;
    float *hero_place;

    for (i = 0; i < SHIP_GUNS; i++) {
        int number;
        ShipPart *part;
        Moby *gun;
        ShipGunVars *gun_vars;
        float yaw;
        float distance;
        float height;
        int shoots_at_hero;
        float angle;
        float size;

        if (vars->gun[i] != -1) {
            number = vars->gun[i];
            part = &vars->part[number];
            gun = HOVEN_MOBY(part->moby);
            gun_vars = (ShipGunVars *)gun->pvars;
            qcopy(place, hoven_camera_pos);
            p_velocity = velocity;
            place[2] -= 0.7f;
            qcopy_nc(p_velocity, &gun->pos);
            velocity[2] += 1.5f;
            gun_vars->barrels.roll = fast_atan2(vec_distance_xy(velocity, place), place[2] - velocity[2]);
            update_joint_turn(gun, &gun_vars->barrels, 0, g_frame_scale_sq * 0.008f, g_frame_scale_sq * 0.3f);
            yaw = FastSubRots(
                FastAddRots(fast_atan2(g_hero.motion.pos.f[0] - gun->pos.x, g_hero.motion.pos.f[1] - gun->pos.y),
                            -DEG(90)),
                moby->rot.z);
            if (gun_vars->has_aimed == 0) {
                if (step_angle_toward_target_v(&part->rot.z, yaw, 0,
                                               g_frame_time * DEG(30) + g_frame_time * DEG(10) * (float)i) < DEG(5)) {
                    gun_vars->has_aimed = 1;
                    gun_vars->side = 1.0f;
                    if (i & 1) {
                        gun_vars->side = -1.0f;
                    }
                }
            } else {
                float goal = FastAddRots(yaw, gun_vars->side * DEG(32));
                if (absolute_float(spring_angle(&part->rot.z, goal, &gun_vars->yaw_velocity, 0,
                                                g_frame_scale_sq * 0.022f, g_frame_scale_sq * 0.3f,
                                                g_frame_time * DEG(15) + (float)i * (g_frame_time * DEG(3)))) <
                    DEG(1)) {
                    gun_vars->side = -gun_vars->side;
                }
            }
            shoots_at_hero = 0;
            hero_place = (float *)((char *)&g_hero + 128); /* KEPT: g_hero.motion.pos, for the same code */
            distance = vec_distance_xy(&moby->pos, hero_place);
            height = absolute_float(hero_place[2] - moby->pos.z);
            if (scale_ticks(1200) < near_ticks) {
                if (distance < 80.0f && height < 4.0f) {
                    shoots_at_hero = 1;
                }
            }
            if (distance > 90.0f || height > 7.0f) {
                near_ticks = 0;
            }
            if ((hoven_turret_manned != 0 || shoots_at_hero) && gun_vars->health > 0.0f) {
                FastDecTimer(&gun_vars->wait_timer);
                FastDecTimer(&gun_vars->shot_timer);
                if (gun_vars->wait_timer == 0) {
                    if (FastDiffRots(vars->part[number].rot.z, yaw) < DEG(4)) {
                        gun_vars->fire_timer = scale_ticks(20);
                    }
                    if (FastDecTimer(&gun_vars->fire_timer) == 0) {
                        if (fast_dec_byte_timer(&gun_vars->pause_timer) == 0) {
                            if (fast_dec_byte_timer(&gun_vars->sound_timer) != 0) {
                                Moby_PlaySound(0, 0, gun);
                                gun_vars->sound_timer = scale_ticks(9);
                            }
                        }
                        if (FastDecTimer(&gun_vars->shot_timer) != 0) {
                            float shot_yaw;
                            float pitch;
                            int easier;
                            moby_point_position(gun, gun_vars->barrel + 1, place);
                            gun_vars->barrel = gun_vars->barrel == 0;
                            shot_yaw = FastAddRots(gun->rot.z, DEG(90));
                            if (hoven_turret_manned != 0) {
                                qcopy(aim, hoven_camera_pos);
                                aim[2] += random_float_between(-1.5f, 0.3f);
                            } else {
                                qcopy(aim, &g_hero.motion.body_center);
                                aim[2] += randf_sym(0.0f, 0.5f);
                            }
                            /* From the 4th try on they aim worse. */
                            easier = turret_attempts - 3;
                            if (scale_ticks(5) < easier) {
                                easier = scale_ticks(5);
                            }
                            if (easier < 0) {
                                easier = 0;
                            }
                            aim[2] += random_float_between((float)easier * -0.3f, (float)easier * 0.3f);
                            pitch = fast_atan2(vec_distance_xy(place, aim), aim[2] - place[2]);
                            BuildSphericalOffset(velocity, g_frame_time * 80.0f, shot_yaw, pitch);
                            if (spawn_blarg_trooper_projectile(gun, place, velocity, scale_ticks(150)) != 0) {
                                int j;
                                gun_vars->pause_timer = scale_ticks(20);
                                for (j = 0; j < 9; j++) {
                                    int red;
                                    int color;
                                    int life;
                                    spark_velocity[0] = randf_sym(0.0f, g_frame_time * 1.7f);
                                    spark_velocity[1] = randf_sym(0.0f, g_frame_time * 1.7f);
                                    spark_velocity[2] = randf_sym(0.0f, g_frame_time * 1.7f);
                                    red = random_int_between(170, 240);
                                    color = random_int_between(110, 200);
                                    color = 0x7F000000 | (color << 8) | red;
                                    life = scale_ticks(random_int_between(15, 30));
                                    spawn_growing_spark_particle(place, spark_velocity, color, 255, life, 55,
                                                                 random_int_between(180, 270), 1);
                                }
                            }
                            gun_vars->shot_timer = scale_ticks(7);
                            easier = turret_attempts;
                            if (scale_ticks(11) < easier) {
                                easier = scale_ticks(11);
                            }
                            if (easier < 0) {
                                easier = 0;
                            }
                            gun_vars->shot_timer += easier;
                        }
                    }
                }
            }
            if (hoven_turret_destroyed == 0 && gun_vars->health > 0.0f) {
                if (fast_dec_timer(&gun_vars->hit_timer) != 0) {
                    float damage = 1.0f;
                    char *hit = MobyGetHitMessage(gun, HIT_FROM_MOBY | HIT_FROM_GUN, 0);
                    if (hit == 0) {
                        int slot = planetbuster_maximus_gun_part_slots[i];
                        Moby *below = 0;
                        if (slot == SHIP_ITSELF) {
                            below = moby;
                        } else {
                            int id = PART(slot)->moby;
                            if (id != -1) {
                                below = HOVEN_MOBY(id);
                            }
                        }
                        if (below != 0) {
                            damage = 0.2f;
                            hit = MobyGetHitMessage(below, HIT_FROM_MOBY | HIT_FROM_GUN, 0);
                            below->hit_slot = MOBY_NO_HIT;
                        }
                        if (hit == 0) {
                            goto done;
                        }
                    }
                    if (hoven_turret_manned == 0) {
                        near_ticks = scale_ticks(4000);
                        goto done;
                    }
                    gun_vars->hit_timer = scale_ticks(20);
                    gun_vars->health -= damage;
                    if (gun_vars->health <= 0.0f) {
                        int j;
                        int k;
                        vars->health -= 20;
                        if (vars->health < 0) {
                            vars->health = 0;
                        }
                        Moby_PlaySound(1, 0, gun);
                        if (vars->health > 0) {
                            int slot = planetbuster_maximus_gun_part_slots[i];
                            if (slot != SHIP_ITSELF) {
                                planetbuster_detached_part_ids[slot] = PART(slot)->moby;
                                PART(slot)->moby = -1;
                            } else {
                                planetbuster_detached_part_ids[SHIP_ITSELF] = 1;
                            }
                            initialize_planetbuster_maximus_detached_part_motion(moby, slot);
                            if (i == 4) {
                                for (j = 0; j < SHIP_PARTS; j++) {
                                    int id = PART(j)->moby;
                                    if (id != -1 && HOVEN_MOBY_R(id)->oclass == SHIP_BARREL_CLASS) {
                                        planetbuster_detached_part_ids[j] = id;
                                        PART(j)->moby = -1;
                                        initialize_planetbuster_maximus_detached_part_motion(moby, j);
                                    }
                                }
                            }
                        }
                        for (k = 0; k < 130; k++) {
                            int life;
                            qcopy(place, &gun->pos);
                            place[2] += random_float_between(0.1f, 0.5f);
                            PLACE_AROUND(place, 0.1f, 0.8f)
                            life = random_int_between(scale_ticks(90), scale_ticks(180));
                            size = random_float_between(g_frame_time * 0.7f, g_frame_time * 1.5f);
                            velocity[0] = FastCos(angle) * size;
                            velocity[1] = FastSin(angle) * size;
                            velocity[2] = 0.0f;
                            velocity[2] = random_float_between(g_frame_time, g_frame_time * 5.5f);
                            spawn_growing_particle(place, velocity, 0x500A1414, 0xA0A0A, 420000.0f, life);
                        }
                        gun->collision = 0;
                        gun->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    }
                }
            done:
                gun->hit_slot = MOBY_NO_HIT;
            } else {
                gun->hit_slot = MOBY_NO_HIT;
            }
            if (gun_vars->health > 0.0f && gun_vars->health < SHIP_GUN_SMOKES) {
                /* fire, then smoke: 0 to 4 */
                int harm = (9 - truncate_float_to_s32_r(gun_vars->health)) / 2;
                int j;
                int count = harm + 3;
                for (j = 0; j < count; j++) {
                    int life;
                    qcopy(place, &gun->pos);
                    place[2] += 0.7f;
                    PLACE_AROUND(place, 0.1f, 0.4f)
                    life = random_int_between(scale_ticks(25), scale_ticks(55));
                    size = random_float_between(g_frame_time * 0.5f, g_frame_time * 3.0f);
                    velocity[0] = FastCos(angle) * size;
                    velocity[1] = FastSin(angle) * size;
                    velocity[2] = 0.0f;
                    velocity[2] = random_float_between(g_frame_time * 7.0f, g_frame_time * 17.0f) * IntToFloat(harm) *
                                  1.5f / IntToFloat(5);
                    spawn_growing_particle(place, velocity, (random_int_between(70, 205) << 8) | 0x460A00AA, 0xA0A46,
                                           420000.0f, life);
                }
                for (j = 0; j < 3; j++) {
                    int life;
                    qcopy(place, &gun->pos);
                    PLACE_AROUND(place, 0.1f, 0.8f)
                    life = random_int_between(scale_ticks(40), scale_ticks(70));
                    size = random_float_between(g_frame_time * 0.1f, g_frame_time * 0.4f);
                    velocity[0] = FastCos(angle) * size;
                    velocity[1] = FastSin(angle) * size;
                    velocity[2] = 0.0f;
                    velocity[2] = random_float_between(g_frame_time * 2.4f, g_frame_time * 5.5f);
                    spawn_growing_particle(place, velocity, 0x460A1414, 0xA0A0A, 504000.03f, life);
                }
            }
        }
    }
    update_planetbuster_maximus_detached_parts((char *)moby);
    if (vars->health <= 0 && hoven_turret_destroyed == 0) {
        ship_is_defeated = 1;
        moby->state = SHIP_FALLS;
        moby->command = FALL_CAMERA_STARTS;
    }
}

/* Gives a part that comes off its gravity and how it turns; barrels fall faster, the bomb the fastest.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/vendor/003028c8.c, FUN_L12_00306350. */
void initialize_planetbuster_maximus_detached_part_motion(struct Moby *moby, int number) {
    PlanetbusterVars *vars = (PlanetbusterVars *)moby->pvars;
    struct Moby *part;
    float *gravity;
    int offset;
    float start_gravity;
    float frame;
    float spin_x;
    float same_frame;
    PlanetbusterVars *fall;

    if (number == SHIP_ITSELF) {
        part = moby;
        offset = SHIP_ITSELF * 4;
    } else {
        part = (struct Moby *)((char *)hoven_mobys + planetbuster_detached_part_ids[number] * 256);
        offset = number * 4;
    }

    start_gravity = random_float_between(g_frame_time_sq * 3.7f, g_frame_time_sq * 5.0f);
    frame = g_frame_time;
    {
        char *base = (char *)vars->gravity;
        gravity = (float *)(base + offset);
    }
    *gravity = start_gravity;
    spin_x = randf_sym(frame * DEG(3), frame * DEG(8));
    same_frame = g_frame_time;
    fall = FALL(number);
    fall->spin[0].x = spin_x;
    fall->spin[0].y = randf_sym(same_frame * DEG(3), same_frame * DEG(10));
    if (part->oclass == MOBY_CLASS_PLANETBUSTER_MAXIMUS_PART_1277) {
        float turn_down = random_float_between(0.001f, 0.0045f);
        float frame_sq = g_frame_time_sq;
        fall->spin[0].w = turn_down;
        *gravity = random_float_between(frame_sq * 5.5f, frame_sq * 9.0f);
    } else if (part->oclass == MOBY_CLASS_PLANETBUSTER) {
        *gravity = g_frame_time_sq * 13.0f;
    }
}

/* Where the ship itself is while it falls, and where it would be without that (its state goes on) */
extern Vec4f planetbuster_fall_pos MACRO_ADDR; /* x -1: it does not fall yet */
extern Vec4f planetbuster_maximus_detached_owner_rotation MACRO_ADDR;
extern Vec4f planetbuster_path_pos MACRO_ADDR;
extern Vec4f planetbuster_path_rot MACRO_ADDR;

/* One frame of all parts that fall. Below 20 metres a part is deleted; at the ship itself this ends. */
void update_planetbuster_maximus_detached_parts(char *m) {
    Moby *moby = (Moby *)m;
    int i;
    int off;
    PlanetbusterVars *vars = (PlanetbusterVars *)moby->pvars;
    int last = SHIP_ITSELF;
    for (i = 0, off = 0; i < SHIP_PARTS + 1; i++, off += 4) {
        int id = planetbuster_detached_part_ids[i];
        Moby *part;
        float f;
        if (id == 0) {
            continue;
        }
        if (i == last) {
            part = moby;
        } else {
            if (id == -1) {
                continue;
            }
            part = HOVEN_MOBY(id);
        }
        if (i == last) {
            f = planetbuster_fall_pos.x;
            if (f == -1.0f) {
                qcopy(&planetbuster_fall_pos, &part->pos);
                qcopy(&planetbuster_maximus_detached_owner_rotation, &part->rot);
            }
            qcopy(&planetbuster_path_pos, &part->pos);
            qcopy(&planetbuster_path_rot, &part->rot);
            qcopy(&part->pos, &planetbuster_fall_pos);
            qcopy(&part->rot, &planetbuster_maximus_detached_owner_rotation);
            f = part->pos.z;
        } else {
            f = part->pos.z;
        }
        if (f < 20.0f) {
            if (i == last) {
                return;
            }
            DeleteMoby(part);
            planetbuster_detached_part_ids[i] = -1;
        }
        f = FALL(i)->velocity[0].z - ((PlanetbusterVars *)((char *)vars + off))->gravity[0];
        FALL(i)->velocity[0].z = f;
        part->pos.z = part->pos.z + f;
        if (part->oclass == MOBY_CLASS_PLANETBUSTER) {
            /* the bomb: with its tip down (assumed) */
            part->rot.x = FastAddRots(part->rot.x, g_frame_time * DEG(20));
            spring_angle(&part->rot.y, DEG(90), &FALL(i)->spin[0].y, 0, 0.002f, 0.3f, 0.0f);
        } else if (part->oclass == MOBY_CLASS_PLANETBUSTER_MAXIMUS_PART_1277) {
            part->rot.x = FastAddRots(part->rot.x, FALL(i)->spin[0].x);
            spring_angle(&part->rot.y, -DEG(90), (float *)&vars->spin[i] + 1, 0, FALL(i)->spin[0].w, 0.3f, 0.0f);
        } else if (part->oclass == MOBY_CLASS_PLANETBUSTER_SHIP) {
            float pitch;
            part->rot.x = FastAddRots(part->rot.x, g_frame_time * -DEG(50));
            pitch = FastAddRots(part->rot.y, FALL(i)->spin[0].y);
            part->pos.y = part->pos.y + g_frame_time * -4.0f;
            part->rot.y = pitch;
        } else {
            part->pos.y = part->pos.y + g_frame_time * -4.0f;
            part->rot.x = FastAddRots(part->rot.x, FALL(i)->spin[0].x);
            part->rot.y = FastAddRots(part->rot.y, FALL(i)->spin[0].y);
        }
        if (i == last) {
            qcopy(&planetbuster_fall_pos, &part->pos);
            qcopy(&planetbuster_maximus_detached_owner_rotation, &part->rot);
        }
        moby_build_matrix(part);
    }
}

extern int truncate_float_to_s32(float);

/* Lets the whole ship, but not its guns, glow in a colour between yellow and brown that comes and goes in 170 ticks.
   BUG: for a part that has come off (number -1) it writes in front of hoven_mobys. */
void update_planetbuster_maximus_glow_color(char *m) {
    struct Moby *moby = (struct Moby *)m;
    int i;
    int alpha = 0x80000000;
    PlanetbusterVars *vars = (PlanetbusterVars *)moby->pvars;
    for (i = 0; i < SHIP_PARTS + 1; i++) {
        struct Moby *part;
        int period;
        float sine;
        float change;
        int red;
        int green;
        int blue;
        int color;
        float phase;
        float divisor;
        if (i == SHIP_ITSELF) {
            part = moby;
        } else {
            part = (struct Moby *)((char *)hoven_mobys + ((unsigned int)PART(i)->moby << 8));
        }
        if (part->oclass == MOBY_CLASS_PLANETBUSTER_SHIP_GUN)
            continue;
        {
            period = scale_ticks(170);
            divisor = IntToFloat(period);
            phase = (float)(hoven_frame_count % period) / divisor;
            sine = FastSin((phase + phase) * DEG(180) + -DEG(180));
            change = sine * 70.0f;
            red = truncate_float_to_s32(change);
            green = truncate_float_to_s32(change);
            blue = truncate_float_to_s32(sine * 10.0f);
            color = ((blue + 70) << 16) | alpha | ((green + 180 > 255 ? 255 : green + 180) << 8) |
                    (red + 180 > 255 ? 255 : red + 180);
            part->flags |= MOBY_GLOWS;
            part->glow_color = color;
        }
    }
}

extern int planetbuster_engaged MACRO_ADDR; /* 1 from when the ship flies off until it is gone */
extern int hoven_cutscene_active MACRO_ADDR;
extern float planetbuster_maximus_rotation_oscillation_common_factor_phase_rate_degrees
    SDATA(planetbuster_maximus_rotation_oscillation_common_factor_phase_rate_degrees); /* 35 degrees per second */
extern float planetbuster_maximus_rotation_oscillation_component_mix_phase_rate_degrees
    SDATA(planetbuster_maximus_rotation_oscillation_component_mix_phase_rate_degrees); /* 30 */
extern float planetbuster_sway_amplitude SDATA(planetbuster_sway_amplitude); /* 2 degrees */

extern void MobySpringTurn_v(char *moby, float target, float *vel, float k, float d,
                             float max) __asm__("func_L00_002592B0");

extern unsigned char mission_state[][16] __asm__("D_0014C150");

#define SHIP_LOW_Z 52.0f /* below this the hero is on the ground of the level, and the ship stays higher */
#define SHIP_END_YAW 3.0543261f /* 175 degrees: with its side to the turret (assumed) */
#define SCENE_SHIP_FALLS 7

/* The ship goes up and down a little, and leans to all sides. */
#define SHIP_BOBS                                                                                               \
    bob_moby(0.7f, g_frame_time *DEG(70), moby, &vars->bob, &vars->bob_angle);                                  \
    wobble_moby(                                                                                                \
        moby, (char *)&vars->sway_a, (char *)&vars->sway_b, planetbuster_sway_amplitude,                        \
        planetbuster_maximus_rotation_oscillation_common_factor_phase_rate_degrees * DEG_TO_RAD * g_frame_time, \
        planetbuster_maximus_rotation_oscillation_component_mix_phase_rate_degrees * DEG_TO_RAD * g_frame_time);

/* The ship with the Planetbuster. It waits over the start of its path, higher while the hero is below it; when the hero
   comes near the turret it flies along the path and fights. When its health is 0 the camera shows how it falls to
   pieces, and then a scene starts. */
void planetbuster_ship_update(char *m) {
    Moby *moby = (Moby *)m;
    float v[4];
    float angles[4];
    PlanetbusterVars *vars = (PlanetbusterVars *)moby->pvars;
    if (moby->state != SHIP_STARTS && planetbuster_detached_part_ids[SHIP_ITSELF] != 0) {
        qcopy(&moby->pos, &planetbuster_path_pos);
        qcopy(&moby->rot, &planetbuster_path_rot);
    }
    switch (moby->state) {
        case SHIP_STARTS:
            planetbuster_engaged = 0;
            if (mission_state[g_current_level_index][moby->mission] == MISSION_DONE) {
                int i;
                for (i = 0; i < SHIP_PARTS; i++) {
                    int id = PART(i)->moby;
                    if (id != -1)
                        DeleteMoby(HOVEN_MOBY(id));
                }
                DeleteMoby(moby);
                return;
            } else {
                LevelPath *path;
                int i;
                int j;
                planetbuster_defeated = 0;
                capture_linked_moby_relative_transforms(moby, vars->part, SHIP_PARTS);
                path = l12_paths[vars->path];
                qcopy(&moby->pos, &path->points[0]);
                vars->rest_z = moby->pos.z;
                moby->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
                if (g_hero.motion.pos.f[2] < SHIP_LOW_Z) {
                    moby->pos.z = moby->pos.z + 3.0f;
                }
                for (i = 0; i < SHIP_GUNS; i++) {
                    int number = vars->gun[i];
                    Moby *gun = HOVEN_MOBY(PART(number)->moby);
                    ((ShipGunVars *)gun->pvars)->health = SHIP_GUN_HEALTH;
                }
                planetbuster_fall_pos.x = -1.0f;
                for (j = SHIP_ITSELF; j >= 0; j--)
                    planetbuster_detached_part_ids[j] = 0;
                vars->voice = -1;
                vars->health = 100;
                moby->state = SHIP_WAITS;
            }
            break;
        case SHIP_WAITS: {
            char *hero_place;
            int is_up;
            if (is_point_in_cuboid(hoven_camera_pos, vars->hidden_cuboid)) {
                int i;
                char *base = (char *)hoven_mobys_m;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                for (i = 0; i < SHIP_PARTS; i++) {
                    int id = PART(i)->moby;
                    if (id != -1)
                        ((Moby *)(base + (id << 8)))->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                }
            } else {
                int i;
                char *base = (char *)hoven_mobys_m;
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                for (i = 0; i < SHIP_PARTS; i++) {
                    int id = PART(i)->moby;
                    if (id != -1)
                        ((Moby *)(base + (id << 8)))->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                }
            }
            hero_place = &g_hero.motion.pos;
            is_up = is_point_in_cuboid(hero_place, vars->up_cuboid);
            if (((Vec4f *)hero_place)->z > SHIP_LOW_Z && is_up == 0) {
                ApproachValue(&moby->pos.z, vars->rest_z, g_frame_time + g_frame_time);
            } else {
                float higher = 3.0f;
                if (is_up)
                    higher = 10.0f;
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->far_up_cuboid)) {
                    vars->far_up_timer = scale_ticks(90);
                }
                if (!fast_dec_timer(&vars->far_up_timer))
                    higher = 19.0f;
                Spring(&moby->pos.z, &vars->rise_velocity, vars->rest_z + higher, g_frame_scale_sq * 0.03f,
                       g_frame_scale_sq * 0.3f, g_frame_time * 2.7f);
            }
            SHIP_BOBS
            apply_linked_moby_relative_transforms(moby, vars->part, SHIP_PARTS);
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->start_cuboid) || hoven_turret_manned) {
                int i;
                planetbuster_engaged = 1;
                for (i = 0; i < SHIP_GUNS; i++) {
                    int number = vars->gun[i];
                    HOVEN_MOBY(PART(number)->moby)->hit_slot = MOBY_NO_HIT;
                }
                moby->state = SHIP_FLIES;
            }
            break;
        }
        case SHIP_FLIES: {
            LevelPath *path;
            int next;
            float yaw;
            SHIP_BOBS
            path = l12_paths[vars->path];
            if (vars->path_point < path->count - 11) {
                ApproachValue(&vars->speed, g_frame_time * 8.0f, g_frame_time_sq * 10.0f);
            } else {
                ApproachValue(&vars->speed, 0.0f, g_frame_time_sq * 8.0f);
                if (vars->speed == 0.0f) {
                    moby->state = SHIP_STANDS;
                    break;
                }
            }
            next = (vars->path_point + 1) % path->count;
            FastVecSub(v, &path->points[next], &path->points[vars->path_point]);
            vec_scale_to_length(v, v, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, v);
            yaw = fast_atan2(path->points[next].x - path->points[vars->path_point].x,
                             path->points[next].y - path->points[vars->path_point].y);
            if (path->count - 20 < vars->path_point)
                yaw = SHIP_END_YAW;
            MobySpringTurn_v((char *)moby, yaw, &vars->turn_velocity, g_frame_scale_sq * 0.0015f,
                             g_frame_scale_sq * 0.3f, g_frame_time * DEG(10));
            /* the next point, when it is there or has flown past it */
            if (vec_distance_xy(&moby->pos, &path->points[vars->path_point]) < 5.0f ||
                FastDiffRots(moby->rot.z, fast_atan2(path->points[vars->path_point].x - moby->pos.x,
                                                     path->points[vars->path_point].y - moby->pos.y)) > DEG(90)) {
                vars->path_point = (vars->path_point + 1) % path->count;
            }
            apply_linked_moby_relative_transforms(moby, vars->part, SHIP_PARTS);
            update_planetbuster_maximus_guns(moby);
            break;
        }
        case SHIP_STANDS:
            near_ticks++;
            spring_angle(&moby->rot.z, SHIP_END_YAW, &vars->turn_velocity, -1, g_frame_scale_sq * 0.0015f,
                         g_frame_scale_sq * 0.3f, g_frame_time * DEG(10));
            SHIP_BOBS
            apply_linked_moby_relative_transforms(moby, vars->part, SHIP_PARTS);
            update_planetbuster_maximus_guns(moby);
            break;
        case SHIP_FALLS:
            if (vars->first_camera != -1 && vars->last_camera != -1) {
                switch (moby->command) {
                    case FALL_CAMERA_STARTS:
                        moby->command = FALL_CAMERA_MOVES;
                        set_camera_position(&hoven_cuboids[vars->first_camera].pos);
                        set_camera_rotation(&hoven_cuboids[vars->first_camera].rot);
                        hoven_cutscene_active = 1;
                        planetbuster_death_cam_active = 1;
                        break;
                    case FALL_CAMERA_MOVES:
                        if (vars->camera_way < 1.0f) {
                            ApproachWithVelocity(&vars->camera_way, &vars->camera_velocity, 1.0f,
                                                 g_frame_time_sq * 0.666f, g_frame_time_sq * 0.666f,
                                                 g_frame_time * 0.4f);
                            lerp_vector(v, &hoven_cuboids[vars->first_camera].pos,
                                        &hoven_cuboids[vars->last_camera].pos, vars->camera_way);
                            clear_u64_value(angles);
                            angles[0] = FastSubRots(hoven_cuboids[vars->last_camera].rot.f[0],
                                                    hoven_cuboids[vars->first_camera].rot.f[0]) *
                                        vars->camera_way;
                            /* BUG: angles[1], which is still 0, instead of angles[0]: the camera keeps its first angle
                               around x. */
                            angles[0] = FastAddRots(hoven_cuboids[vars->first_camera].rot.f[0], angles[1]);
                            angles[1] = FastSubRots(hoven_cuboids[vars->last_camera].rot.f[1],
                                                    hoven_cuboids[vars->first_camera].rot.f[1]) *
                                        vars->camera_way;
                            angles[1] = FastAddRots(hoven_cuboids[vars->first_camera].rot.f[1], angles[1]);
                            angles[2] = FastSubRots(hoven_cuboids[vars->last_camera].rot.f[2],
                                                    hoven_cuboids[vars->first_camera].rot.f[2]) *
                                        vars->camera_way;
                            angles[2] = FastAddRots(hoven_cuboids[vars->first_camera].rot.f[2], angles[2]);
                            set_camera_position(v);
                            set_camera_rotation(angles);
                        } else {
                            moby->command = FALL_IS_OVER;
                            hoven_cutscene_active = 0;
                            pose_camera_end(3);
                        }
                        break;
                    case FALL_IS_OVER: {
                        int i;
                        for (i = 0; i < SHIP_PARTS; i++) {
                            int id = PART(i)->moby;
                            if (id != -1) {
                                Moby *part = HOVEN_MOBY(id);
                                if ((s8)part->state >= 0)
                                    DeleteMoby(part);
                                PART(i)->moby = -1;
                            } else if (planetbuster_detached_part_ids[i] > 0) {
                                Moby *part = HOVEN_MOBY(planetbuster_detached_part_ids[i]);
                                if ((s8)part->state >= 0)
                                    DeleteMoby(part);
                            }
                        }
                        planetbuster_engaged = 0;
                        start_scene(SCENE_SHIP_FALLS);
                        DeleteMoby(moby);
                        return;
                    }
                }
            }
            if (vars->fall_frames == 0) {
                int i;
                for (i = 0; i < SHIP_PARTS; i++) {
                    if (planetbuster_detached_part_ids[i] == 0)
                        planetbuster_detached_part_ids[i] = PART(i)->moby;
                    PART(i)->moby = -1;
                }
                planetbuster_detached_part_ids[SHIP_ITSELF] = 1;
                for (i = 0; i < SHIP_PARTS + 1; i++)
                    initialize_planetbuster_maximus_detached_part_motion(moby, i);
            }
            vars->fall_frames = vars->fall_frames + 1;
            update_planetbuster_maximus_detached_parts((char *)moby);
            break;
    }
    update_planetbuster_maximus_glow_color((char *)moby);
    if (moby->state >= SHIP_WAITS && moby->state <= SHIP_STANDS) {
        if (vars->voice == -1)
            vars->voice = Moby_PlaySound(0, 4, moby);
    } else {
        int voice = vars->voice;
        if (voice != -1) {
            char *row = voice_pool + voice * sizeof(SoundVoice);
            if (((SoundVoices *)row)->voices[0].moby == moby && ((SoundVoices *)row)->voices[0].state != VOICE_FREE)
                Sound_StopSlot(voice);
        }
        vars->voice = -1;
    }
}

/* ---- What the homing mines come out of ---- */

#define SPAWNER_MINES 12

/* Vars of a flat six-sided thing on the ground (MOBY_CLASS_HOMING_MINE_SPAWNER) */
typedef struct MineSpawnerVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    u8 pad_60[16];
    TargetLock lock; /* 0x70 */
    s32 mine[SPAWNER_MINES]; /* 0xC0 of hoven_mobys, -1 from there on none */
    s32 next_mine; /* 0xF0 */
    f32 normal_range; /* 0xF4 */
    f32 range; /* 0xF8 */
    s16 mine_timer; /* 0xFC until the next one */
    s16 taunt_timer; /* 0xFE */
} MineSpawnerVars;

enum MineSpawnerState {
    SPAWNER_STARTS = 0,
    SPAWNER_WAITS = 1,
    SPAWNER_OPENS = 2,
    SPAWNER_WORKS = 3,
    SPAWNER_SHUTS = 4,
    SPAWNER_IS_DONE = 5
};

enum MineSpawnerAnim { SPAWNER_ANIM_SHUT = 0, SPAWNER_ANIM_OPENS = 1, SPAWNER_ANIM_OPEN = 2, SPAWNER_ANIM_SHUTS = 3 };

#define BLEND_TO(moby, anim, ticks)               \
    if ((moby)->next_seq != (anim)) {             \
        MobyBlendAnimation(moby, anim, 0, ticks); \
    }

/* Moby.state of a moby that is not in the level now */
#define MOBY_IS_DELETED 254
#define MOBY_IS_DEAD 253

/* Lets the next mine come out. The mines are mobys of the level that homing_mine_spawner_update deleted at the start:
   this puts one back, with all that such a moby needs, and with a puff of dust. */
void spawn_next_homing_mine(char *m) {
    struct Moby *moby = (struct Moby *)m;
    u8 *vars = moby->pvars; /* KEPT: MineSpawnerVars as bytes, for the same code */
    int *from = (int *)(vars + (((MineSpawnerVars *)vars)->next_mine << 2));
    struct Moby *mine = HOVEN_MOBY(from[0xC0 / 4]); /* vars->mine[vars->next_mine] */
    struct MobyClass *mine_class;
    MobyTargetInfo *info;
    int i;
    qcopy(&mine->pos, &moby->pos);
    mine->pos.z = mine->pos.z - 0.35f;
    mine->state = MINE_STARTS;
    mine->command = 0;
    mine_class = mine->pclass;
    mine->flags = mine_class->flags;
    mine->scale = mine_class->scale;
    mine->update_dist = 255;
    mine->visible = 1;
    mine->occlusion = 32640;
    mine->draw_dist = 255;
    mine->bounds_frame = 255;
    mine->lod_dist = 255;
    mine->hit_slot = MOBY_NO_HIT;
    mine->collision = mine_class->collision;
    mine->spawn_frame = moby->spawn_frame;
    moby_build_matrix(mine);
    mine->parent = moby;
    for (i = 0; i < 14; i++) {
        spawn_small_cloud_particle(random_float_between(g_frame_time * 3.0f, g_frame_time * 5.0f), &moby->pos, 0);
    }
    info = (MobyTargetInfo *)get_moby_target_info_lvl(mine);
    if (info != 0) {
        info->health = (float)info->max_health;
    }
}

extern void update_homing_mine_spawner_target(char *m);

/* Homing mines come out of it, one after the other, once its target is near. Then it shuts for good. */
void homing_mine_spawner_update(Moby *moby) {
    MineSpawnerVars *vars = (MineSpawnerVars *)moby->pvars;
    int *mine;
    int i;
    update_homing_mine_spawner_target((char *)moby);
    mine = &vars->mine[0];
    switch (moby->state) {
        case SPAWNER_STARTS:
            for (i = 0; i < SPAWNER_MINES; i++) {
                if (mine[i] != -1) {
                    Moby *one = HOVEN_MOBY(mine[i]);
                    if (one != 0 && one->state != MOBY_IS_DELETED && one->state != MOBY_IS_DEAD) {
                        DeleteMoby(one);
                    }
                }
            }
            moby->state = SPAWNER_WAITS;
            break;
        case SPAWNER_WAITS:
            if (vars->lock.result != LOCK_NONE) {
                if (vec_distance_xy(&moby->pos, &vars->lock) < vars->range) {
                    moby->state = SPAWNER_OPENS;
                }
            }
            break;
        case SPAWNER_OPENS:
            BLEND_TO(moby, SPAWNER_ANIM_OPENS, scale_ticks(2))
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(moby, SPAWNER_ANIM_OPEN, scale_ticks(2))
                moby->state = SPAWNER_WORKS;
            }
            break;
        case SPAWNER_WORKS:
            if (FastDecTimer(&vars->mine_timer)) {
                if (mine[vars->next_mine] != -1) {
                    spawn_next_homing_mine((char *)moby);
                    moby->command = moby->command == 0; /* the next mine comes from the other side */
                    vars->mine_timer = scale_ticks(40);
                }
                vars->next_mine += 1;
            }
            if (vars->next_mine == SPAWNER_MINES || mine[vars->next_mine] == -1) {
                moby->state = SPAWNER_SHUTS;
            }
            break;
        case SPAWNER_SHUTS:
            moby->flags &= ~MOBY_IS_TARGET;
            BLEND_TO(moby, SPAWNER_ANIM_SHUTS, scale_ticks(2))
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                BLEND_TO(moby, SPAWNER_ANIM_SHUT, scale_ticks(2))
                moby->state = SPAWNER_IS_DONE;
            }
            break;
        case SPAWNER_IS_DONE:
            break;
    }
}

/* Finds the target of a spawner. A Taunter lets it see 5 metres further for three seconds. A target more than 3 metres
   above or below it does not count. */
void update_homing_mine_spawner_target(char *m) {
    struct Moby *moby = (struct Moby *)m;
    MineSpawnerVars *vars = (MineSpawnerVars *)moby->pvars;
    struct Hero *hero;
    if (moby->state != SPAWNER_STARTS) {
        if (vars->info.taunter != 0) {
            vars->taunt_timer = scale_ticks(180);
        }
        vars->info.taunter = 0;
        if (FastDecTimer(&vars->taunt_timer)) {
            vars->range = vars->normal_range;
        } else {
            vars->range = vars->normal_range + 5.0f;
        }
        if (FindNearestTargetMoby(moby, &vars->lock, vars->range) != LOCK_NONE) {
            if (absolute_float(moby->pos.z - vars->lock.pos.f[2]) > 3.0f) {
                vars->lock.result = LOCK_NONE;
            }
        }
        if (vars->lock.moby == 0) {
            hero = &g_hero;
            vars->lock.moby = hero->moby;
            qcopy(&vars->lock.pos, &hero->motion.pos);
        }
    }
}

/* ---- Barriers, scenes and lamps ---- */

/* Vars of a barrier */
typedef struct BarrierVars {
    s32 pad; /* 0x00 of hoven_mobys: the timed pad that switches it off */
    s32 voice; /* 0x04 of its sound, -1 none */
} BarrierVars;

enum BarrierState { BARRIER_STARTS = 0, BARRIER_IS_ON = 1, BARRIER_IS_OFF = 2 };
#define PAD_IS_DONE 7 /* Moby.state of a timed activation pad */

/* A barrier of electricity in front of a way. It goes away when its timed pad is done, and stays away.
   BUG: its sound is started and stopped again in every frame; the stop belongs into the `if` below it (assumed).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/vendor/003028c8.c, FUN_L12_003081b0. */
void electric_barrier_update(struct Moby *moby) {
    int state = moby->state;
    int is_seen;
    BarrierVars *vars = (BarrierVars *)moby->pvars;

    switch (state) {
        case BARRIER_STARTS:
            if (moby->mission != MISSION_NONE &&
                saved_mission_state[moby->mission + (g_current_level_index) * 16] == MISSION_DONE) {
                DeleteMoby(moby);
                break;
            }
            moby->state = BARRIER_IS_ON;
            break;
        case BARRIER_IS_ON:
            is_seen = 1;
            if (check_scaled_vector_bsphere(moby, 48.0f) == -1) {
                is_seen = 0;
            }
            if (is_seen) {
                AddDrawCallback(draw_electric_barrier, moby);
            }
            if (vars->voice == -1) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            if (vars->pad >= 0) {
                int voice = vars->voice;
                char *row;
                if (voice != -1) {
                    row = voice_pool + voice * sizeof(SoundVoice);
                    if (((SoundVoices *)row)->voices[0].moby == moby &&
                        ((SoundVoices *)row)->voices[0].state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                row = (char *)((vars->pad << 8) + (int)hoven_mobys); /* KEPT: the same variable, for the same code */
                vars->voice = -1;
                if (((Moby *)row)->state == PAD_IS_DONE) {
                    if (moby->mission != MISSION_NONE) {
                        mission_set_done(moby->mission);
                    }
                    Moby_PlaySound(1, 0, moby);
                    moby->collision = 0;
                    moby->state = BARRIER_IS_OFF;
                }
            }
            break;
    }
}

/* Vars of a scene trigger */
typedef struct SceneTriggerVars {
    s32 cuboid; /* 0x00 the scene starts when the hero is in there */
    s32 number; /* 0x04 0 or 1 */
    s32 scene; /* 0x08 */
} SceneTriggerVars;

extern char hoven_cutscene_hero_pos[]; /* hero_pos in hoven_cutscene_state */

#define SCENE_WAS_SEEN 92 /* from here on in gSpecialItems, one for each of these triggers */

/* Starts a scene once in a game, when the hero comes to a place, and lets the hero stand there after it. */
void hoven_scene_trigger_update(Moby *moby) {
    SceneTriggerVars *vars = (SceneTriggerVars *)moby->pvars;
    char *items;
    char *hero_place;
    CutsceneState *cutscene;
    if (hoven_frame_count != 0 && hoven_game_mode == GAME_MODE_PLAY) {
        items = gSpecialItems;
        if (*(u8 *)(vars->number + items + SCENE_WAS_SEEN) != 0) {
            DeleteMoby(moby);
            return;
        }
        hero_place = &g_hero.motion.pos;
        if (is_point_in_cuboid(hero_place, vars->cuboid) != 0) {
            *(char *)(vars->number + items + SCENE_WAS_SEEN) = 1;
            qcopy(hoven_cutscene_hero_pos, hero_place);
            cutscene = (CutsceneState *)(hoven_cutscene_hero_pos - 16);
            cutscene->hero_pos.f[2] = *(float *)(hero_place + 600); /* g_hero.ground_z */
            qcopy(hoven_cutscene_hero_pos + 16, hero_place + 16);
            cutscene->moves_hero = 1;
            start_scene(vars->scene);
        }
    }
}

enum InfobotSparksState { INFOBOT_SPARKS_START = 0, INFOBOT_SPARKS_WORK = 1 };

extern CutsceneState hoven_cutscene_state;

/* Which actor of a scene is the Infobot */
static inline unsigned char infobot_of_scene(int scene) {
    if (scene == 1)
        return 2;
    return 0;
}

/* Sparks round the Infobot in the scenes 1 and 7, the ones after the fight with the Planetbuster. */
void infobot_sparks_update_l12(Moby *moby) {
    CutsceneState *cutscene;
    CutsceneState *same;
    int scene;
    int actor;
    switch (moby->state) {
        case INFOBOT_SPARKS_START:
            moby->update_dist = 255;
            moby->state = INFOBOT_SPARKS_WORK;
            break;
        case INFOBOT_SPARKS_WORK:
            if (hoven_game_mode == GAME_MODE_CUTSCENE) {
                cutscene = &hoven_cutscene_state;
                scene = cutscene->scene;
                if (scene == 1 || scene == SCENE_SHIP_FALLS) {
                    actor = infobot_of_scene(scene);
                    same = &hoven_cutscene_state;
                    spawn_infobot_glow((int)same->mobys[actor]);
                }
            }
            break;
    }
}

enum LampState { LAMP_STARTS = 0, LAMP_IS_WHOLE = 1, LAMP_BREAKS = 2 };

/* A lamp. Any hit with damage breaks it: bolts and pieces, and the broken lamp in its place. */
void hoven_lamp_update(char *m) {
    Moby *moby = (Moby *)m;
    int is_hit = 0;
    HitMessage *hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case LAMP_STARTS:
            moby->state = LAMP_IS_WHOLE;
            break;
        case LAMP_IS_WHOLE:
            if (hit != 0 && hit->damage > 0.0f)
                is_hit = 1;
            if (is_hit)
                moby->state = LAMP_BREAKS;
            break;
        case LAMP_BREAKS:
            Moby_PlaySound(0, 0, (int)moby);
            spawn_proximity_gated_bolts(moby);
            spawn_moby_break_fragments(moby, MOBY_CLASS_LAMP_PIECE_1864, 1, MOBY_CLASS_LAMP_PIECE_1864, 1, 11, 2);
            spawn_moby_from_placement(moby, MOBY_CLASS_LAMP_DAMAGED_1863);
            DeleteMoby(moby);
            break;
    }
}

/* ---- Water with moving textures ---- */

/* Vars of it */
typedef struct ScrollingWaterVars {
    s32 cuboid; /* 0x00 the first ten meshes are only drawn while the camera is in there */
} ScrollingWaterVars;

enum ScrollingWaterState { WATER_STARTS = 0, WATER_MOVES = 1 };

#define CUBOID_MESHES 10
#define CUBOID_TEXTURE 44
#define LAYERS 2
#define LAYER_TEXTURE_0 47
#define LAYER_TEXTURE_1 48

extern char hoven_scrolling_clipped_scrolled_uv_buffer[];
extern float hoven_overlay_uv_scroll[2] MACRO_ADDR; /* how far the texture of the ten meshes has moved */
extern int hoven_scrolling_clipped_base_uv_tables[];
extern int hoven_scrolling_clipped_vertex_counts[];
extern int hoven_scrolling_clipped_vertex_position_tables[];
extern int hoven_scrolling_clipped_vertex_color_tables[];
extern int hoven_scrolling_second_layer_fixed_alpha MACRO_ADDR;

/* Draws ten meshes, and then two layers of the same other meshes, one over the other
   (queue_oil_tanker_front_texture_2b_batches, which is not about an oil tanker here). */
void draw_hoven_scrolling_texture_layers(Moby *moby) {
    ScrollingWaterVars *vars = (ScrollingWaterVars *)moby->pvars;
    int i;
    font_queue_vu_state();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(127));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    VU1_addGSregister(GS_REG_TEST, 0x5360A);
    if (is_point_in_cuboid(hoven_camera_pos, vars->cuboid)) {
        VU1_addGSregister(GS_REG_TEX0, GetEffectTex(CUBOID_TEXTURE));
        for (i = 0; i < CUBOID_MESHES; i++) {
            add_uv_scroll_offset(hoven_scrolling_clipped_scrolled_uv_buffer, hoven_scrolling_clipped_base_uv_tables[i],
                                 hoven_scrolling_clipped_vertex_counts[i], hoven_overlay_uv_scroll);
            draw_env_overlay_mesh(
                hoven_scrolling_clipped_vertex_counts[i], hoven_scrolling_clipped_vertex_position_tables[i],
                hoven_scrolling_clipped_vertex_color_tables[i], hoven_scrolling_clipped_scrolled_uv_buffer, 1);
        }
    }
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(LAYER_TEXTURE_0));
    queue_oil_tanker_front_texture_2b_batches(0);
    VU1_addGSregister(GS_REG_ALPHA, ((long)hoven_scrolling_second_layer_fixed_alpha << 32) | GS_BLEND_ADD_FIXED);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(LAYER_TEXTURE_1));
    queue_oil_tanker_front_texture_2b_batches(1);
}

extern int layer_colors_are_scaled SDATA(D_L12_00162170);
/* How far the textures of the two layers have moved: [layer * 2]. The rates are x and y in turn, in textures per
   second. KEPT: x and y are two symbols each, for the same code. */
extern float hoven_layer_uv_scroll[] MACRO_ADDR;
extern float hoven_layer_uv_scroll_v[] MACRO_ADDR;
extern float layer_scroll_rates_x[1] SDATA(D_L12_00162160);
extern float hoven_layer_scroll_rates[] MACRO_ADDR;
extern float overlay_scroll_rate_x[2] SDATA(D_L12_00162158);
extern float hoven_scrolling_clipped_uv_scroll_rates[] MACRO_ADDR;
extern float frame_delta_time MACRO_ADDR;
extern int *hoven_scrolling_color_tables[];
extern int hoven_scrolling_color_table_entry_counts[];

/* Moves `scroll` on and keeps it between -1 and 1. */
#define MOVE_SCROLL(scroll, rate)        \
    scroll += (rate) * frame_delta_time; \
    if (scroll > 1.0f) {                 \
        scroll -= 1.0f;                  \
    }                                    \
    if (scroll < -1.0f) {                \
        scroll += 1.0f;                  \
    }

/* Colours the meshes the first time, moves the textures and has the water drawn. The colours are multiplied in place,
   which must not be done twice, so a flag remembers it. Like green_pool_update of Pokitaru (level 11).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l12/gameplay/vendor/003028c8.c, FUN_L12_0030bff0. */
void hoven_scrolling_water_update(Moby *moby) {
    int i;
    switch (moby->state) {
        case WATER_STARTS:
            if (layer_colors_are_scaled == 0) {
                scale_rgba_tables(hoven_scrolling_color_tables, 5, hoven_scrolling_color_table_entry_counts, 0.1f, 0.5f,
                                  0.4f, 0.5f, 1);
                scale_rgba_tables(hoven_scrolling_clipped_vertex_color_tables, CUBOID_MESHES,
                                  hoven_scrolling_clipped_vertex_counts, 0.1f, 0.6f, 0.4f, 0.5f, 1);
                layer_colors_are_scaled = 1;
            }
            moby->state = WATER_MOVES;
            moby->update_dist = 255;
            moby->draw_dist = 255;
            for (i = 0; i < LAYERS; i++) {
                hoven_layer_uv_scroll[i * 2] = 0.0f;
                hoven_layer_uv_scroll_v[i * 2] = 0.0f;
            }
            break;
        case WATER_MOVES:
            for (i = 0; i < LAYERS; i++) {
                MOVE_SCROLL(hoven_layer_uv_scroll[i * 2], layer_scroll_rates_x[i * 2])
                MOVE_SCROLL(hoven_layer_uv_scroll_v[i * 2], hoven_layer_scroll_rates[i * 2 + 1])
            }
            MOVE_SCROLL(hoven_overlay_uv_scroll[0], overlay_scroll_rate_x[0])
            MOVE_SCROLL(hoven_overlay_uv_scroll[1], hoven_scrolling_clipped_uv_scroll_rates[1])
            AddDrawCallback(draw_hoven_scrolling_texture_layers, moby);
            break;
    }
}
