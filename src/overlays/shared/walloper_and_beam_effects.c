/* Shared code following vendor: the beam of the Tesla Claw, the Walloper, the Morph-o-Ray and its beam, and how a
   Doom Bot finds its way. Starts at 0x002BA7C8 (was vendor_002BA7C8.c). */
#include "common.h"
#include "enums/hud_icon.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/collision.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_frame_packet.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "structs/small_records.h"
#include "structs/level_records.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "game/render/vuchain.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/ui/hud.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/shared/morphoray_chicken_and_drones.h"
#include "structs/gs_packet.h"

#include "enums/item_id.h"
#include "pvars/doom_bot.h"
#include "pvars/morphoray.h"
#include "pvars/tesla_claw.h"
#include "structs/camera.h"
#include "structs/hit_message.h"
#include "structs/moby_motion.h"
#include "structs/pad.h"
#include "structs/point_light.h"
#include "structs/target_info.h"
#include "structs/usage_stats.h"
#include "structs/world_quad.h"
#include "enums/ground_type.h"
#include "overlays/shared/walloper_and_beam_effects.h"

extern Hero g_hero;
extern u8 hero_pos[]; /* g_hero.motion.pos */
extern CameraSystem gCameraLvl;
extern float g_debug_camera[]; /* gCameraLvl.pos */
extern u32 pad_held[]; /* [0]: the buttons */
extern MoveUsage item_usage[]; /* by ItemId */
extern u8 hero_globals_base[] NOT_SDA; /* gold_weapon_purchased[ITEM_TESLA_CLAW] */
extern Moby *active_mobies[];
extern PointLight level_point_lights[];
extern u8 gSkillPoints[];

extern CollisionHit coll_hit_result;
extern Vec4 collision_hit_point; /* coll_hit_result.point */
extern Vec4 coll_hit_normal; /* coll_hit_result.normal */
extern Moby *g_coll_hit_moby; /* coll_hit_result.moby */

extern float g_frame_time MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern char veldin1_zero_vec[] MACRO_ADDR;

extern int truncate_float_to_s32(float);
extern void PartType53Spawn_v(void *, int, int, int, int, void *, float, float, float) __asm__("func_L00_00272F00");

#define HIT_MOBY ((Moby *)coll_hit_result.moby)

/* After get_moby_target_info_lvl: a moby of this kind is a creature. */
#define IS_CREATURE(moby) ((moby)->pclass->type == MOBY_TYPE_CREATURE)

typedef float RibbonVec[4] __attribute__((aligned(16)));

/* The points of the beam of the Tesla Claw, and those of the thinner beam that winds around it. KEPT: as bytes. */
extern char tesla_beam_points[];
extern float tesla_beam_waves[]; /* how far each point is moved up now */
extern float tesla_side_waves[];
extern Vec4 tesla_side_offsets[]; /* from the beam to the thinner one */
/* Four small arcs of five points each; two start at the claw and two at the end of the beam. */
extern char tesla_arc_points[];
#define TESLA_ARCS ((Vec4(*)[TESLA_ARC_POINTS])tesla_arc_points)
extern short tesla_arc_timers[] MACRO_ADDR;
extern short tesla_arc_lifetimes[] MACRO_ADDR;
extern short tesla_arc_bright_times[] MACRO_ADDR; /* an arc is brightest when its timer is here */
extern int tesla_arc_alpha_0 MACRO_ADDR;

extern float tesla_beam_length SDATA(tesla_beam_length);
extern float tesla_target_max_hero_angle_diff SDATA(tesla_target_max_hero_angle_diff);
extern float tesla_target_max_camera_angle_diff SDATA(tesla_target_max_camera_angle_diff);
extern float tesla_target_angle_score_weight SDATA(tesla_target_angle_score_weight);
extern float tesla_beam_wave_phase_step SDATA(tesla_beam_wave_phase_step);
extern float tesla_beam_wave_amplitude_start SDATA(tesla_beam_wave_amplitude_start);
extern float tesla_beam_wave_amplitude_end SDATA(tesla_beam_wave_amplitude_end);
extern float tesla_beam_wave_jitter_min SDATA(tesla_beam_wave_jitter_min);
extern float tesla_beam_wave_jitter_max SDATA(tesla_beam_wave_jitter_max);
extern float tesla_wave_phase SDATA(tesla_wave_phase);
extern float tesla_wave_speed SDATA(tesla_wave_speed);
extern float tesla_side_phase SDATA(tesla_side_phase);
extern float tesla_side_speed SDATA(tesla_side_speed);
extern float tesla_side_size_phase SDATA(tesla_side_size_phase);
extern float tesla_side_size_speed SDATA(tesla_side_size_speed);
extern float tesla_beam_side_phase_step SDATA(tesla_beam_side_phase_step);
extern float tesla_beam_side_wave_amplitude SDATA(tesla_beam_side_wave_amplitude);
extern float tesla_beam_side_offset_scale SDATA(tesla_beam_side_offset_scale);
extern float tesla_beam_side_amplitude_phase_step SDATA(tesla_beam_side_amplitude_phase_step);
extern int tesla_color SDATA(tesla_color);
extern float tesla_spark_speed SDATA(tesla_spark_speed);

extern void InitDirectionalHitQuery_v(void *, void *, int, void *, float) __asm__("func_L00_0025A8C0");
extern void coll_sphere_mobys_v(void *, int, void *, void *, float) __asm__("func_L00_001F2BE8");

#define TESLA_BEAM_POINTS 20
#define TESLA_ARC_POINTS 5
#define HIT_FROM_TESLA 0x210000

/* target_delta = the way from the camera to the target, over the ground. */
#define AWAY_FROM_CAMERA(the_target)                               \
    FastVecSub(&target_delta, &(the_target)->pos, g_debug_camera); \
    target_delta.f[2] = 0.0f;                                      \
    vec_scale_to_length(&target_delta, &target_delta, 1.0f);

/* Hits a target and pushes it along target_delta. Then no new hit for five ticks, one for a boss (assumed). */
#define HIT_TARGET(hit, the_target, wait)                                             \
    target_delta.f[3] = HIT_PUSH_MARK;                                                \
    InitDirectionalHitQuery_v(&(hit), m, HIT_FROM_TESLA, &target_delta, gold + 2.0f); \
    (hit).kind = 5;                                                                   \
    (hit).strength = 3;                                                               \
    (hit).source_class = m->oclass;                                                   \
    record_moby_hit(the_target, &(hit));                                              \
    {                                                                                 \
        MobyTargetInfo *info;                                                         \
        int ticks = 5;                                                                \
        info = (MobyTargetInfo *)get_moby_target_info_lvl(the_target);                \
        if (info && info->kind == 1)                                                  \
            ticks = 1;                                                                \
        wait = scale_ticks(ticks);                                                    \
    }

/* KEPT: a HitInfo without what comes after has_push. */
typedef struct TeslaHit {
    Vec4 push;
    int words[2];
    u8 kind, strength;
    short source_class;
    float damage;
    int has_push;
} TeslaHit;

/* KEPT: coll_hit_result.moby, as it is found from collision_hit_point. */
#define BEFORE_HIT_POINT (*(int *)((char *)&collision_hit_point - 8))

/* KEPT: the height of the same point of the thinner beam, 20 points further. */
#define SIDE_POINT_Z (*(float *)((char *)&beam[point] + 328))

/* A frame of the beam of the Tesla Claw. It takes the best target in front of the hero, and with the gold claw one
   more; bends the beam to them, with waves that run along it, and stops it at walls; hits the targets and whatever else
   it touches; moves the four small arcs; and adds sparks at both ends. Body ported from Lombyte's project
   (build_beam_and_arc_points, MIT). */
void update_tesla_beam(Moby *m) {
    Vec4 target_pos, target2_pos;
    TeslaHit hit;
    Vec4 camera_direction, direction, way, blend, step, offset;
    Moby *collided[128];
    Vec4 target_delta;
    union {
        struct {
            Vec4 origin;
            TeslaHit hit0;
        } first;
        TeslaHit hit1;
    } effects;
    /* Retail uses a five-vector scratch span with differences beginning at slot 1. */
    Vec4 differences[5];
    TeslaClawVars *vars = (TeslaClawVars *)m->pvars;
    int i;
    Moby *best = 0, *second = 0, *other, **list;
    MobyTargetInfo *info;
    float best_score = 0.0f, second_score = 0.0f;
    int gold = hero_globals_base[0];
    float spacing = tesla_beam_length / 20.0f;
    float distance, angle, score, n, amplitude, wave, length, factor, phase, side_wave;
    float side_phase;
    float side_sin, side_up, side_yaw, side_out;
    Hero *player;
    float *camera;
    Hero *aim_hero;
    float primary_distance, sign;
    float best_distance;
    float other_distance;
    float arc_length;
    float bend;
    float to_target;
    float camera_off;
    int k;
    int corner;
    int mirror;
    int point;
    int j, hit_result, collided_count, spin;
    char *previous, *side;
    Vec4 *beam;
    float *side_waves;
    tesla_wave_phase = FastAddRots(tesla_wave_phase, tesla_wave_speed);
    tesla_side_phase = FastSubRots(tesla_side_phase, tesla_side_speed);
    tesla_side_size_phase = FastAddRots(tesla_side_size_phase, tesla_side_size_speed);
    if (!vars->target || (gold && !vars->target2)) {
        if (vars->target2) {
            vars->target = vars->target2;
            vars->may_change = vars->may_change2;
            vars->target2 = 0;
            vars->may_change2 = 0;
        } else {
            for (k = 0; (other = active_mobies[k]) != 0; k++) {
                camera = ((float *)&gCameraLvl);
                aim_hero = &g_hero;
                if (other == vars->target || other == vars->target2 || !other || !other->pclass ||
                    other->pclass->type != MOBY_TYPE_CREATURE)
                    continue;
                if (other->state == 254)
                    goto next_candidate;
                if (other->state == 253)
                    goto next_candidate;
                if (!get_moby_target_info_lvl(other))
                    continue;
                FastVecSub(&target_pos, &other->pos, vars);
                other_distance = vector_length_xy(&target_pos);
                if (tesla_beam_length < other_distance)
                    continue;
                camera_off = FastDiffRots(camera[86], fast_atan2(other->pos.x - camera[80], other->pos.y - camera[81]));
                if (tesla_target_max_camera_angle_diff < camera_off)
                    continue;
                score = FastDiffRots(
                    fast_atan2(other->pos.x - aim_hero->motion.pos.f[0], other->pos.y - aim_hero->motion.pos.f[1]),
                    aim_hero->motion.rot.f[2]);
                if (tesla_target_max_hero_angle_diff < score)
                    continue;
                score = ((tesla_target_max_camera_angle_diff - camera_off) / tesla_target_max_camera_angle_diff) *
                            tesla_target_angle_score_weight +
                        (tesla_beam_length - other_distance) / tesla_beam_length;
                if (best_score < score) {
                    second_score = best_score;
                    second = best;
                    best_score = score;
                    best = other;
                } else if (second_score < score) {
                    second_score = score;
                    second = other;
                }
            next_candidate:;
            }
        }
    }
    if (best) {
        if (vars->target)
            second = best;
        else {
            vars->target = best;
            vars->may_change = 0;
            Moby_PlaySound(1, 0, m);
        }
    }
    if (second && gold) {
        best_distance = fast_vec_dist(vars, &best->pos);
        if (best_distance < tesla_beam_length) {
            angle = fast_vec_dist(&best->pos, &second->pos);
            if (best_distance + angle < tesla_beam_length) {
                vars->target2 = second;
                vars->may_change2 = 0;
            }
        }
    }
    primary_distance = 0.0f;
    if (vars->target) {
        info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target);
        qcopy(&target_pos, &vars->target->pos);
        target_pos.f[2] += info->aim_height;
        primary_distance = fast_vec_dist(vars, &target_pos);
        spacing = primary_distance * 0.05f;
    }
    if (vars->target2) {
        info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target2);
        qcopy(&target2_pos, &vars->target2->pos);
        target2_pos.f[2] += info->aim_height;
        spacing = (fast_vec_dist(&target_pos, &target2_pos) + primary_distance) * 0.05f;
    }
    if (gold)
        tesla_color = 0x207F20;
    else
        tesla_color = 0x7F2020;
    clear_u64_value(&camera_direction);
    InitDirectionalHitQuery_v(&hit, m, HIT_FROM_TESLA, &camera_direction, gold + 2.0f);
    hit.kind = 5;
    hit.strength = 1;
    hit.source_class = m->oclass;
    vars->point_count = 20;
    player = &g_hero;
    coll_sphere_mobys_v(vars, 16, player->moby, &hit, 0.3f);
    FastVecSub(&direction, &vars->end, vars);
    vec_scale_to_length(&direction, &direction, 1.0f);
    if (vars->target || vars->target2) {
        FastVecCross(&way, &direction, &player->gravity_dir);
        rotate_vector_around_axis(&direction, &direction, &way, DEG(10));
    }
    hit_result = 0;
    collided_count = 0;
    FastVecScale(&step, &direction, spacing);
    qcopy(tesla_beam_points, vars);
    qcopy(tesla_beam_points + 320, vars);
    beam = (Vec4 *)tesla_beam_points;
    side_waves = tesla_side_waves;
    for (point = 1; point < 20; point++) {
        previous = (char *)&beam[point - 1];
        side = (char *)&beam[point + 20];
        n = (float)point;
        factor = tesla_beam_wave_amplitude_start +
                 (tesla_beam_wave_amplitude_end - tesla_beam_wave_amplitude_start) * (IntToFloat(point) * 0.05f);
        phase = normalize_angle(tesla_wave_phase + n * tesla_beam_wave_phase_step);
        wave = factor * FastSin(phase);
        wave += randf_sym(tesla_beam_wave_jitter_min, tesla_beam_wave_jitter_max);

        beam[point].f[2] -= tesla_beam_waves[point];
        tesla_beam_waves[point] = wave;
        FastVecSub(&way, &beam[point], (char *)tesla_beam_points - 16 + point * 16);
        lerp_vector(&blend, &way, &step, 0.85f);
        {
            float blend_length = FastVecLength(&blend);
            if (blend_length == 0.0f)
                qcopy(&beam[point], previous);
            else {
                FastVecScale(&blend, &blend, spacing / blend_length);
                FastVecAdd(&beam[point], (char *)tesla_beam_points - 16 + point * 16, &blend);
                qcopy(&step, &blend);
            }
        }
        beam[point].f[2] += wave;
        FastVecSub(&way, &beam[point], (char *)tesla_beam_points - 16 + point * 16);
        if (vars->target) {
            if (!gold || !vars->target2) {
                FastVecSub(&target_delta, &target_pos, &beam[point]);
                to_target = FastVecLength(&target_delta);
                if (to_target != 0.0f) {
                    if (point == 19) {
                        bend = 0.5f;
                        spacing = to_target;
                    } else if (point >= 16) {
                        bend = 0.5f;
                        spacing = to_target / IntToFloat(19 - point);
                    } else
                        bend = 0.1f;
                    FastVecScale(&target_delta, &target_delta, spacing / to_target);
                    lerp_vector(&step, &step, &target_delta, bend);
                }
            } else {
                if (point >= 10)
                    FastVecSub(&target_delta, &target2_pos, &beam[point]);
                else
                    FastVecSub(&target_delta, &target_pos, &beam[point]);
                to_target = FastVecLength(&target_delta);
                if (to_target != 0.0f) {
                    if (point == 9 || point == 19) {
                        bend = 0.7f;
                        spacing = to_target;
                    } else if ((unsigned)(point - 5) < 5) {
                        bend = 0.7f;
                        spacing = to_target / IntToFloat(9 - point);
                    } else if (point > 14) {
                        bend = 0.7f;
                        spacing = to_target / IntToFloat(19 - point);
                    } else
                        bend = 0.2f;
                    FastVecScale(&target_delta, &target_delta, spacing / to_target);
                    lerp_vector(&step, &step, &target_delta, bend);
                }
            }
        }
        if (point < 10) {
            Vec4 *side_offset, *kept_offset;
            side_phase = normalize_angle(tesla_side_phase + (float)point * tesla_beam_side_phase_step);
            angle = normalize_angle(tesla_side_size_phase + (float)point * tesla_beam_side_amplitude_phase_step);
            factor = tesla_beam_side_wave_amplitude * FastSin(angle);
            qcopy(side, &beam[point]);
            side_sin = FastSin(side_phase);
            side_wave = randf_sym(0.0f, 0.1f);
            side_up = factor * side_sin + side_wave;
            side_waves[point] = side_up;
            SIDE_POINT_Z += side_up;
            side_yaw = FastAddRots(fast_atan2(way.f[0], way.f[1]), DEG(90));
            side_out = tesla_beam_side_offset_scale * FastCos(side_phase);
            offset.f[0] = FastCos(side_yaw) * side_out;
            offset.f[1] = FastSin(side_yaw) * side_out;
            kept_offset = &tesla_side_offsets[point];
            side_offset = &offset;
            offset.f[2] = 0.0f;
            qcopy_nc(kept_offset, side_offset);
            FastVecAdd(side, side, side_offset);
        } else {
            mirror = 21 - point;
            qcopy(side, &beam[point]);
            SIDE_POINT_Z += side_waves[mirror];
            FastVecAdd(side, side, &tesla_side_offsets[mirror]);
            qcopy(&offset, &tesla_side_offsets[point]);
        }
        if (point == 1) {
            Hero *near_hero = &g_hero;
            FastVecScale(&effects.first.origin, &near_hero->moby->rot_row2, 0.5f);
            FastVecAdd(&target_delta, &near_hero->motion.pos, &effects.first.origin);
            hit_result = coll_line((Vec4f *)&target_delta, (Vec4f *)vars, 16, near_hero->moby, 0);
        } else if (point == 19 || !(point & 1)) {
            hit_result =
                coll_line((Vec4f *)((char *)tesla_beam_points - 32 + point * 16), (Vec4f *)&beam[point], 16, m, 0);
        } else
            continue;
        FastVecSub(&camera_direction, &beam[point], g_debug_camera);
        camera_direction.f[2] = 0.0f;
        length = FastVecLength(&camera_direction);
        if (length == 0.0f)
            camera_direction.f[2] = 1.0f;
        else
            FastVecScale(&camera_direction, &camera_direction, 1.0f / length);
        camera_direction.f[2] = 1.0f;
        camera_direction.f[3] = HIT_PUSH_MARK;
        qcopy(&hit.push, &camera_direction);
        if (hit_result) {
            other = (Moby *)BEFORE_HIT_POINT;
            if (other) {
                if (!get_moby_target_info_lvl(other) || !other->pclass || other->pclass->type != MOBY_TYPE_CREATURE)
                    record_moby_hit(other, &hit);
                else {
                    hit_result = 0;
                    collided[collided_count++] = other;
                    other->collision = 0;
                }
            }
            if (hit_result) {
                qcopy(&beam[point], &collision_hit_point);
                vars->point_count = point;
                qcopy(&vars->end, &collision_hit_point);
                if (!BEFORE_HIT_POINT || test_moby_linked_record_word8(BEFORE_HIT_POINT)) {
                    vars->target = 0;
                    vars->may_change = 0;
                }
                break;
            }
        }
    }
    for (k = 0; k < collided_count; k++)
        collided[k]->collision = collided[k]->pclass->collision;
    if (!hit_result)
        qcopy(&vars->end, tesla_beam_points + 304);
    if (vars->target && !(*(unsigned long *)&vars->may_change & 0xFFFF0000FFFFUL)) {
        AWAY_FROM_CAMERA(vars->target)
        target_delta.f[2] = 1.0f;
        HIT_TARGET(effects.first.hit0, vars->target, vars->hit_wait)
    }
    if (vars->target2 && !(*(unsigned long *)&vars->may_change & 0xFFFF0000FFFF0000UL)) {
        AWAY_FROM_CAMERA(vars->target2)
        target_delta.f[2] = 1.0f;
        HIT_TARGET(effects.hit1, vars->target2, vars->hit_wait2)
    }
    for (i = 0; i < 4; i++) {
        Vec4 *rows;
        if (i < 2) {
            qcopy(&effects.first.origin, vars);
            arc_length = 0.4f;
        } else {
            qcopy(&effects.first.origin, &vars->end);
            arc_length = 0.5f;
        }
        if (FastDecTimer(&tesla_arc_timers[i])) {
            tesla_arc_timers[i] = scale_ticks(tesla_arc_lifetimes[i]);
            ((short *)&tesla_arc_alpha_0)[i] = 0;
            angle = randf_sym(DEG(30), DEG(60));
            phase = random_float_between(-DEG(60), DEG(10));
            FastVecScale(&target_delta, &direction, arc_length);
            rows = (Vec4 *)&g_hero.basis[1];
            rotate_vector_around_axis(&target_delta, &target_delta, rows, phase);
            rotate_vector_around_axis(&target_delta, &target_delta, rows + 1, angle);
            qcopy(&TESLA_ARCS[i][0], &effects.first.origin);
            FastVecAdd(&TESLA_ARCS[i][1], &effects.first.origin, &target_delta);
            sign = 1.0f;
            for (corner = 2; corner < 5; corner++) {
                FastVecSub(&effects.first.hit0, &TESLA_ARCS[i][-1] + corner, g_debug_camera);
                phase = random_float_between(DEG(10), DEG(55)) * sign;
                sign = -sign;
                rotate_vector_around_axis(&target_delta, &target_delta, &effects.first.hit0, phase);
                FastVecAdd(&TESLA_ARCS[i][corner], &TESLA_ARCS[i][-1] + corner, &target_delta);
            }
        } else {
            int off_peak, timer;
            for (j = 1; j < 5; j++) {
                FastVecSub(&differences[j], &TESLA_ARCS[i][j], &TESLA_ARCS[i][-1] + j);
                differences[j].f[0] += randf_sym(0.0f, 0.1f);
                differences[j].f[1] += randf_sym(0.0f, 0.1f);
                differences[j].f[2] += randf_sym(0.0f, 0.1f);
            }
            qcopy(&TESLA_ARCS[i][0], &effects.first.origin);
            for (j = 1; j < 5; j++)
                FastVecAdd(&TESLA_ARCS[i][j], &TESLA_ARCS[i][-1] + j, &differences[j]);
            off_peak = tesla_arc_bright_times[i];
            timer = tesla_arc_timers[i];
            if (off_peak < timer)
                off_peak = timer - off_peak;
            else
                off_peak = off_peak - timer;
            distance = IntToFloat(off_peak) / IntToFloat(scale_ticks(15));
            ((short *)&tesla_arc_alpha_0)[i] = truncate_float_to_s32((1.0f - distance) * 32.0f);
        }
    }
    angle = randf_sym(DEG(30), DEG(60));
    phase = random_float_between(-DEG(30), DEG(60));
    FastVecScale(&target_delta, &direction, tesla_spark_speed * frame_scale);
    rotate_vector_around_axis(&target_delta, &target_delta, &g_hero.basis[1], phase);
    rotate_vector_around_axis(&target_delta, &target_delta, &g_hero.basis[2], angle);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    amplitude = random_float_between(0.2f, 0.6f);
    PartType53Spawn(vars, scale_ticks(15), amplitude * 0.3f, amplitude, tesla_color | 0x7F000000, 0, spin,
                    (float *)&target_delta, 0.0f);
    spin = -spin + (*(unsigned char *)vars >> 8) + (((unsigned char *)vars)[1] >> 8);
    PartType53Spawn(vars, scale_ticks(15), amplitude * 0.15f, amplitude * 0.5f, 0x307F7F7F, 0, spin,
                    (float *)&target_delta, 0.0f);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    amplitude = random_float_between(0.15f, 3.0f);
    {
        /* FAKEMATCH: a never-taken branch (cprop proves dead == 0, then jump deletes it). Retail
           had about 30 more insns before gcse that vanish later; they size the PRE hash table,
           which orders the &target_delta and &effects spill slots. */
        int dead = 0;
        if (amplitude < 0.0f)
            dead = 0;
        if (dead) {
            PartType53Spawn(vars, scale_ticks(15), amplitude, amplitude, 0, 0, spin, (float *)&target_delta, 0.0f);
            PartType53Spawn(vars, scale_ticks(15), amplitude, amplitude, 0, 0, spin, (float *)&target_delta, 0.0f);
            PartType53Spawn(vars, scale_ticks(15), amplitude, amplitude, 0, 0, spin, (float *)&target_delta, 0.0f);
        }
    }
    PartType53Spawn(&vars->end, scale_ticks(12), amplitude * 0.1f, amplitude, tesla_color | 0x7F000000, 0, spin,
                    (float *)veldin1_zero_vec, 0.0f);
}

extern float tesla_scroll SDATA(tesla_scroll);
extern float tesla_scroll_speed SDATA(tesla_scroll_speed);
extern int tesla_outer_alpha SDATA(tesla_outer_alpha);
extern int tesla_inner_alpha SDATA(tesla_inner_alpha);
extern float tesla_outer_half_width SDATA(tesla_outer_half_width);
extern float tesla_inner_half_width SDATA(tesla_inner_half_width);
extern float tesla_inner_overlap SDATA(tesla_inner_overlap);
extern int tesla_side_outer_alpha SDATA(tesla_side_outer_alpha);
extern int tesla_side_inner_alpha SDATA(tesla_side_inner_alpha);
extern float tesla_side_outer_half_width SDATA(tesla_side_outer_half_width);
extern float tesla_side_inner_half_width SDATA(tesla_side_inner_half_width);
extern float tesla_side_inner_overlap SDATA(tesla_side_inner_overlap);
extern int tesla_arc_alpha_1 MACRO_ADDR;
extern int tesla_arc_alpha_2 MACRO_ADDR;
extern int tesla_arc_alpha_3 MACRO_ADDR;
extern void draw_tesla_glow(Moby *);

/* One of the small arcs. KEPT: its alpha is a short, declared as an int. */
#define DRAW_TESLA_ARC(points, arc_alpha)                                                             \
    draw_tesla_ribbon((Vec4 *)(points), *(short *)&arc_alpha, *(short *)&arc_alpha, TESLA_ARC_POINTS, \
                      tesla_side_outer_half_width, tesla_side_inner_half_width, 0.2f);

/* Draws the beam of the Tesla Claw, the thinner one around it, the four small arcs and the glow at the claw. */
void draw_tesla_beam(Moby *m) {
    TeslaClawVars *vars = (TeslaClawVars *)m->pvars;
    float scroll = tesla_scroll - tesla_scroll_speed * frame_scale;
    tesla_scroll = scroll;
    if (scroll <= -8.0f) {
        tesla_scroll = scroll + 8.0f;
    }
    draw_tesla_ribbon((Vec4 *)tesla_beam_points, tesla_outer_alpha, tesla_inner_alpha, vars->point_count,
                      tesla_outer_half_width, tesla_inner_half_width, tesla_inner_overlap);
    draw_tesla_ribbon((Vec4 *)(tesla_beam_points + 320), tesla_side_outer_alpha, tesla_side_inner_alpha,
                      vars->point_count, tesla_side_outer_half_width, tesla_side_inner_half_width,
                      tesla_side_inner_overlap);
    DRAW_TESLA_ARC(tesla_arc_points, tesla_arc_alpha_0)
    DRAW_TESLA_ARC(tesla_arc_points + 80, tesla_arc_alpha_1)
    DRAW_TESLA_ARC(tesla_arc_points + 160, tesla_arc_alpha_2)
    DRAW_TESLA_ARC(tesla_arc_points + 240, tesla_arc_alpha_3)
    draw_tesla_glow(m);
}

extern int tesla_outer_texture SDATA(tesla_outer_texture);
extern int tesla_outer_color SDATA(tesla_outer_color);
extern int tesla_inner_texture SDATA(tesla_inner_texture);

/* Draws a line of points as light, twice: a wide ribbon with a texture that moves along it, and a thin one on top whose
   pieces are made longer by `inner_overlap`, so that there are no gaps. Both always show their flat side to the camera
   and fade at their ends. (The width of the wide one is always tesla_outer_half_width.) */
void draw_tesla_ribbon(Vec4 *points, int outer_alpha, int inner_alpha, int count, float outer_half_width,
                       float inner_half_width, float inner_overlap) {
    WorldQuad outer __attribute__((aligned(16)));
    WorldQuad inner __attribute__((aligned(16)));
    RibbonVec side, half, to_point, way, from, to, to_from, to_to, to_camera, overlap;
    int i, outer_color, inner_color;
    float length, first_length, inner_length, near, far;
    outer.tex0 = GetEffectTex(tesla_outer_texture);
    outer_color = tesla_outer_color | (outer_alpha << 24);
    outer.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    outer.tex1 = GS_TEX1_SMOOTH;
    outer.clamp = GS_CLAMP_REPEAT;
    outer.color[3] = outer_color;
    outer.color[2] = outer_color;
    outer.color[1] = outer_color;
    outer.color[0] = outer_color;
    inner.tex0 = GetEffectTex(tesla_inner_texture);
    inner_color = tesla_color | (inner_alpha << 24);
    inner.alpha = outer.alpha;
    inner.tex1 = outer.tex1;
    inner.clamp = outer.clamp;
    inner.color[3] = inner_color;
    inner.color[2] = inner_color;
    inner.color[1] = inner_color;
    inner.color[0] = inner_color;
    inner.uv[0][0] = 0;
    inner.uv[0][1] = 0;
    inner.uv[1][0] = 0;
    inner.uv[1][1] = 1.0f;
    inner.uv[2][0] = 1.0f;
    inner.uv[2][1] = 0;
    inner.uv[3][0] = 1.0f;
    inner.uv[3][1] = 1.0f;
    outer.uv[0][0] = inner.uv[0][0] + tesla_scroll;
    outer.uv[0][1] = inner.uv[0][1];
    outer.uv[1][0] = inner.uv[1][0] + tesla_scroll;
    outer.uv[1][1] = inner.uv[1][1];
    outer.uv[2][0] = inner.uv[2][0] + tesla_scroll;
    outer.uv[2][1] = inner.uv[2][1];
    outer.uv[3][0] = inner.uv[3][0] + tesla_scroll;
    outer.uv[3][1] = inner.uv[3][1];
    FastVecSub(to_point, points, g_debug_camera);
    FastVecSub(way, &points[1], points);
    FastVecCross(side, way, to_point);
    first_length = FastVecLength(side);
    if (first_length != 0)
        first_length = 1.0f / first_length;
    FastVecScale(side, side, tesla_outer_half_width * first_length);
    FastVecAdd(outer.corner[0], points, side);
    FastVecSub(outer.corner[1], points, side);
    for (i = 1; i < count - 1; i++) {
        FastVecSub(to_point, &points[i], g_debug_camera);
        FastVecSub(way, &points[i + 1], &points[i]);
        FastVecCross(side, way, to_point);
        length = FastVecLength(side);
        if (length != 0)
            length = 1.0f / length;
        FastVecScale(side, side, tesla_outer_half_width * length);
        FastVecAdd(outer.corner[2], &points[i], side);
        FastVecSub(outer.corner[3], &points[i], side);
        if (i == 1) {
            outer.color[1] = tesla_outer_color;
            outer.color[0] = tesla_outer_color;
        } else if (i == count - 2) {
            outer.color[3] = tesla_outer_color;
            outer.color[2] = tesla_outer_color;
        } else if (i == 2) {
            outer.color[1] = outer_color;
            outer.color[0] = outer_color;
        }
        draw_world_quad(&outer, 0, 0);
        qcopy(outer.corner[0], outer.corner[2]);
        qcopy(outer.corner[1], outer.corner[3]);
    }
    for (i = 0; i < count - 1; i++) {
        FastVecSub(to_from, &points[i], g_debug_camera);
        FastVecSub(to_to, &points[i + 1], g_debug_camera);
        near = FastVecLength(to_from);
        far = FastVecLength(to_to);
        if (far < near) {
            if (far == 0)
                qcopy(to_to, to_from);
            else
                FastVecScale(to_to, to_to, near / far);
        } else {
            if (near == 0)
                qcopy(to_from, to_to);
            else
                FastVecScale(to_from, to_from, far / near);
        }
        FastVecAdd(from, g_debug_camera, to_from);
        FastVecAdd(to, g_debug_camera, to_to);
        FastVecSub(way, to, from);
        FastVecScale(overlap, way, inner_overlap);
        FastVecSub(from, from, overlap);
        FastVecAdd(to, to, overlap);
        FastVecSub(to_camera, g_debug_camera, from);
        FastVecCross(side, to_camera, way);
        inner_length = FastVecLength(side);
        if (inner_length != 0)
            inner_length = 1.0f / inner_length;
        FastVecScale(half, side, inner_half_width * inner_length);
        FastVecAdd(inner.corner[0], from, half);
        FastVecSub(inner.corner[1], from, half);
        FastVecAdd(inner.corner[2], to, half);
        FastVecSub(inner.corner[3], to, half);
        if (i == 0) {
            inner.color[1] = tesla_color;
            inner.color[0] = tesla_color;
        } else if (i == count - 2) {
            inner.color[3] = tesla_color;
            inner.color[2] = tesla_color;
        } else if (i == 1) {
            inner.color[1] = inner_color;
            inner.color[0] = inner_color;
        }
        draw_world_quad(&inner, 0, 0);
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

extern Vec4 tesla_glow_corners[];
extern QuadUv tesla_glow_uvs[];
extern int tesla_glow_color SDATA(tesla_glow_color);
extern float tesla_glow_outer_size SDATA(tesla_glow_outer_size);
extern float tesla_glow_inner_size SDATA(tesla_glow_inner_size);

#define GLOW_TEXTURE 11

/* Draws the glow where the beam of the Tesla Claw starts: two pictures that face the camera, and tremble a little.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002b94d0.c, FUN_L00_002bb0b0. */
void draw_tesla_glow(Moby *m) {
    WorldQuad quad __attribute__((aligned(16)));
    Vec4 view[4]; /* towards the camera, to the side, up, and where it is */
    Vec4 *pos = &((TeslaClawVars *)m->pvars)->start;
    unsigned int color;
    float size;
    int i;
    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    FastVecSub(&view[3], g_debug_camera, pos);
    vec_scale_to_length(&view[3], &view[3], 0.3f);
    FastVecAdd(&view[3], &view[3], pos);
    view[3].f[3] = 1.0f;
    FastVecSub(&view[0], g_debug_camera, &view[3]);
    vec_scale_to_length(&view[0], &view[0], 1.0f);
    FastVecCross(&view[1], &view[0], &g_hero.gravity_dir);
    vec_scale_to_length(&view[1], &view[1], -1.0f);
    FastVecCross(&view[2], &view[1], &view[0]);
    color = tesla_glow_color;
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    size = tesla_glow_outer_size + randf_sym(0.0f, 0.025f);
    for (i = 0; i < 4; i++) {
        FastVecScale(&quad.corner[i], &tesla_glow_corners[i], size);
        transform_vector(&quad.corner[i], &quad.corner[i], &view[0]);
        quad.uv[i][0] = tesla_glow_uvs[i].u;
        quad.uv[i][1] = tesla_glow_uvs[i].v;
    }
    draw_world_quad(&quad, 0, 0);
    color = tesla_color;
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    size = tesla_glow_inner_size + randf_sym(0.0f, 0.05f);
    for (i = 0; i < 4; i++) {
        FastVecScale(&quad.corner[i], &tesla_glow_corners[i], size);
        transform_vector(&quad.corner[i], &quad.corner[i], &view[0]);
        quad.uv[i][0] = tesla_glow_uvs[i].u;
        quad.uv[i][1] = tesla_glow_uvs[i].v;
    }
    draw_world_quad(&quad, 0, 0);
}

/* A flame that hangs on another moby (MOBY_CLASS_TRAILING_FLAME). */
typedef struct TrailingFlameVars {
    s32 unk00;
    s32 scroll; /* 0x04 how far its texture has moved, 0 to 4096 */
    Moby *parent; /* 0x08 */
    f32 size; /* 0x0C also how fast it turns */
} TrailingFlameVars;

/* KEPT: a row of a matrix, moved as one. */
typedef struct MobyRow {
    int a[4];
} MobyRow __attribute__((aligned(16)));

/* Makes a flame that is turned as `parent`, 0 if there is no room. */
Moby *spawn_trailing_flame(Moby *parent) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_TRAILING_FLAME);
    if (m != 0) {
        TrailingFlameVars *vars = (TrailingFlameVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        *(short *)&m->flags = 0x200 | MOBY_NO_BOUNDS;
        m->alpha = 80;
        m->state = 0;
        vars->parent = parent;
        clear_u64_value(&m->rot);
        *(MobyRow *)&m->rot_row0 = *(MobyRow *)&parent->rot_row0;
        *(MobyRow *)&m->rot_row1 = *(MobyRow *)&parent->rot_row1;
        *(MobyRow *)&m->rot_row2 = *(MobyRow *)&parent->rot_row2;
        refresh_moby_spatial_bounds_from_basis(m);
        moby_build_matrix(m);
    }
    return m;
}

/* The flame: flickers and turns, and is hidden when its parent is, or when the hero has just taken the item out. */
void trailing_flame_update(Moby *m) {
    TrailingFlameVars *vars = (TrailingFlameVars *)m->pvars;
    Moby *parent = vars->parent;
    Hero *hero;
    int scroll;
    int step;
    if (parent->state == 0 || (parent->state & 0xF0) == 0xF0) {
        DeleteMoby(m);
        return;
    }
    if (parent != 0) {
        if ((m->flags & MOBY_HIDDEN) != (parent->flags & MOBY_HIDDEN)) {
            m->flags &= 0xFFFF & ~MOBY_HIDDEN;
            m->flags |= vars->parent->flags & MOBY_HIDDEN;
        }
    }
    hero = &g_hero;
    if (hero->items[0].ready_frames < scale_ticks(25)) {
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    }
    scroll = vars->scroll;
    step = -192;
    vars->scroll = scroll - 192;
    if (scroll - 192 > 4096) {
        step = -192 - 4096;
        vars->scroll = scroll - 192 - 4096;
    } else if (scroll - 192 < 0) {
        step = 4096 - 192;
        vars->scroll = scroll - 192 + 4096;
    }
    offset_moby_class_point_pairs((unsigned char *)m->pclass, 0, step);
    m->scale = m->pclass->scale * vars->size * random_float_between(0.5f, 1.0f);
    m->rot.y = FastAddRots(m->rot.y, normalize_angle(vars->size));
    refresh_moby_spatial_bounds_from_basis(m);
}

#define WALLOPER_ARCS 10
#define WALLOPER_ARC_POINTS 5
#define WALLOPER_ARC_SIZE (WALLOPER_ARC_POINTS * 16)

/* KEPT: the points of an arc, seen from 16 bytes before them: [n - 1] is the one before point n. */
typedef struct WalloperArcBack {
    float previous[4];
    float point[4][4];
} WalloperArcBack;

extern short walloper_arc_timers[]; /* frames that each arc still stays */
extern short walloper_arc_alphas[];
extern short walloper_arc_state_a[];
extern short walloper_arc_state_b[];
extern char walloper_arc_points[];
extern WalloperArcBack walloper_arc_previous_points[];
extern int walloper_fade_in_time SDATA(walloper_fade_in_time);
extern int walloper_fade_out_time SDATA(walloper_fade_out_time);
extern int walloper_fade_in_timer MACRO_ADDR;
extern int walloper_fade_out_timer MACRO_ADDR;
extern float walloper_brightness MACRO_ADDR;
extern float walloper_arc_step SDATA(walloper_arc_step);
extern float held_weapon_tesla_walloper_factor;

#define ARC(i) ((float (*)[4])(walloper_arc_points + (i) * WALLOPER_ARC_SIZE))

extern void draw_walloper_effect(Moby *);

/* Moby.state of the Walloper. */
enum WalloperState { WALLOPER_STARTS = 0, WALLOPER_READY = 2 };

/* The Walloper: between frame 6 and the end of a punch ten small arcs jump around the glove. They fade in, and fade out
   after frame 12. */
void walloper_update(Moby *m) {
    int punching = 0;
    float glove[4] __attribute__((aligned(16)));
    float way[4] __attribute__((aligned(16)));
    float axis[4] __attribute__((aligned(16)));
    float steps[WALLOPER_ARC_POINTS][4] __attribute__((aligned(16)));
    Hero *hero = &g_hero;
    int i;
    int next;
    int j;
    int n;
    int any;

    if (hero->moby->next_seq != 130) {
        held_weapon_tesla_walloper_factor = 0.1f;
    }
    switch (m->state) {
        case WALLOPER_STARTS:
            m->state = WALLOPER_READY;
            for (n = 0; n < WALLOPER_ARCS; n++) {
                walloper_arc_timers[n] = 0;
                walloper_arc_state_a[n] = 2;
                walloper_arc_state_b[n] = 1;
            }
            walloper_fade_in_timer = scale_ticks(walloper_fade_in_time);
            walloper_fade_out_timer = scale_ticks(walloper_fade_out_time);
            break;
        case WALLOPER_READY:
            if (hero->state.current == HERO_STATE_HELD_ITEM_ATTACK) {
                float frame = get_moby_anim_frame(m);
                if (6.0f <= frame) {
                    punching = 1;
                    if (fast_dec_timer(&walloper_fade_in_timer) == 0) {
                        float left = IntToFloat(walloper_fade_in_timer);
                        left = left / IntToFloat(scale_ticks(walloper_fade_in_time));
                        walloper_brightness = 1.0f - left;
                    } else if (12.0f <= frame) {
                        if (fast_dec_timer(&walloper_fade_out_timer) == 0) {
                            float left = IntToFloat(walloper_fade_out_timer);
                            left = left / IntToFloat(scale_ticks(walloper_fade_out_time));
                            walloper_brightness = left;
                        } else {
                            walloper_brightness = 0.0f;
                        }
                    } else {
                        walloper_brightness = 1.0f;
                    }
                }
            } else {
                walloper_fade_in_timer = scale_ticks(walloper_fade_in_time);
                walloper_fade_out_timer = scale_ticks(walloper_fade_out_time);
                MobyBlendAnimation(m, 1, 0, scale_ticks(12));
            }
    }
    FastVecScale(glove, &m->rot_row1, -0.5f);
    FastVecAdd(glove, glove, &m->pos);
    any = 0;
    for (j = 0; j < WALLOPER_ARCS; j++) {
        if (walloper_arc_timers[j] != 0) {
            any = 1;
            break;
        }
    }
    if (!punching && !any)
        return;
    for (i = 0; i < WALLOPER_ARCS; i = next) {
        walloper_arc_timers[i]--;
        if (walloper_arc_timers[i] < 0)
            walloper_arc_timers[i] = 0;
        if (walloper_arc_timers[i] == 0) {
            if (punching) {
                /* a new arc: a random way, bent to one side and the other in turn */
                float side;
                int k;
                walloper_arc_timers[i] = 2;
                walloper_arc_alphas[i] = 64;
                random_spherical_offset(way, walloper_arc_step, walloper_arc_step);
                qcopy(ARC(i), glove);
                next = i + 1;
                side = 1.0f;
                for (k = 1; k < WALLOPER_ARC_POINTS; k++) {
                    float angle;
                    FastVecSub(axis, walloper_arc_previous_points[i].point[k - 1], g_debug_camera);
                    angle = random_float_between(DEG(10), DEG(45)) * side;
                    side = -side;
                    rotate_vector_around_axis(way, way, axis, angle);
                    FastVecAdd(ARC(i)[k], walloper_arc_previous_points[i].point[k - 1], way);
                }
            } else {
                next = i + 1;
            }
        } else {
            /* an old one: follows the glove, and its points tremble */
            int k;
            float (*step)[4] = steps;
            for (k = 1; k < WALLOPER_ARC_POINTS; k++) {
                float *v = step[k];
                FastVecSub(v, ARC(i)[k], walloper_arc_previous_points[i].point[k - 1]);
                v[0] += randf_sym(0.0f, 0.1f);
                v[1] += randf_sym(0.0f, 0.1f);
                v[2] += randf_sym(0.0f, 0.1f);
            }
            next = i + 1;
            qcopy(ARC(i), glove);
            for (k = 1; k < WALLOPER_ARC_POINTS; k++) {
                FastVecAdd(ARC(i)[k], walloper_arc_previous_points[i].point[k - 1], step[k]);
            }
            if (walloper_arc_timers[i] > 0)
                walloper_arc_alphas[i] = 32;
            else
                walloper_arc_alphas[i] = 0;
        }
    }
    AddDrawCallback(draw_walloper_effect, m);
}

extern float walloper_arc_outer_half_width SDATA(walloper_arc_outer_half_width);
extern float walloper_arc_inner_half_width SDATA(walloper_arc_inner_half_width);
extern void draw_walloper_arc(Vec4 *, int, int, int, float, float, float);
extern void draw_walloper_glow(Moby *);

/* Draws the arcs of the Walloper and the glow around the glove. */
void draw_walloper_effect(Moby *m) {
    int left;
    for (left = WALLOPER_ARCS - 1; left >= 0; left--) {
        if (walloper_arc_timers[9 - left] != 0) {
            int alpha = truncate_float_to_s32(IntToFloat(walloper_arc_alphas[9 - left]) * walloper_brightness);
            draw_walloper_arc((Vec4 *)(walloper_arc_points + (9 - left) * WALLOPER_ARC_SIZE), alpha, alpha,
                              WALLOPER_ARC_POINTS, walloper_arc_outer_half_width, walloper_arc_inner_half_width, 0.2f);
        }
    }
    draw_walloper_glow(m);
}

extern int walloper_arc_outer_texture SDATA(walloper_arc_outer_texture);
extern int walloper_arc_outer_color SDATA(walloper_arc_outer_color);
extern int walloper_arc_inner_texture SDATA(walloper_arc_inner_texture);
extern int walloper_arc_inner_color SDATA(walloper_arc_inner_color);

/* Draws an arc of the Walloper, as draw_tesla_ribbon does but with a texture that stands still. */
void draw_walloper_arc(Vec4 *points, int outer_alpha, int inner_alpha, int count, float outer_half_width,
                       float inner_half_width, float inner_overlap) {
    WorldQuad outer __attribute__((aligned(16)));
    WorldQuad inner __attribute__((aligned(16)));
    RibbonVec side, half, to_point, way, from, to, to_from, to_to, to_camera, overlap;
    int i, outer_color, inner_color;
    float length, first_length, near, far;
    outer.tex0 = GetEffectTex(walloper_arc_outer_texture);
    outer_color = walloper_arc_outer_color | (outer_alpha << 24);
    outer.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    outer.tex1 = GS_TEX1_SMOOTH;
    outer.clamp = GS_CLAMP_REPEAT;
    outer.color[3] = outer_color;
    outer.color[2] = outer_color;
    outer.color[1] = outer_color;
    outer.color[0] = outer_color;
    inner.tex0 = GetEffectTex(walloper_arc_inner_texture);
    inner_color = walloper_arc_inner_color | (inner_alpha << 24);
    inner.alpha = outer.alpha;
    inner.tex1 = outer.tex1;
    inner.clamp = outer.clamp;
    inner.color[3] = inner_color;
    inner.color[2] = inner_color;
    inner.color[1] = inner_color;
    inner.color[0] = inner_color;
    inner.uv[0][0] = 0;
    inner.uv[0][1] = 0;
    inner.uv[1][0] = 0;
    inner.uv[1][1] = 1.0f;
    inner.uv[2][0] = 1.0f;
    inner.uv[2][1] = 0;
    inner.uv[3][0] = 1.0f;
    inner.uv[3][1] = 1.0f;
    outer.uv[0][0] = 0;
    outer.uv[0][1] = 0;
    outer.uv[1][0] = 0;
    outer.uv[1][1] = 1.0f;
    outer.uv[2][0] = 1.0f;
    outer.uv[2][1] = 0;
    outer.uv[3][0] = 1.0f;
    outer.uv[3][1] = 1.0f;
    FastVecSub(to_point, points, g_debug_camera);
    FastVecSub(way, &points[1], points);
    FastVecCross(side, way, to_point);
    first_length = FastVecLength(side);
    if (first_length != 0)
        first_length = 1.0f / first_length;
    FastVecScale(side, side, outer_half_width * first_length);
    FastVecAdd(outer.corner[0], points, side);
    FastVecSub(outer.corner[1], points, side);
    for (i = 1; i < count - 1; i++) {
        FastVecSub(to_point, &points[i], g_debug_camera);
        FastVecSub(way, &points[i + 1], &points[i]);
        FastVecCross(side, way, to_point);
        length = FastVecLength(side);
        if (length != 0)
            length = 1.0f / length;
        FastVecScale(side, side, outer_half_width * length);
        FastVecAdd(outer.corner[2], &points[i], side);
        FastVecSub(outer.corner[3], &points[i], side);
        if (i == 1) {
            outer.color[1] = walloper_arc_outer_color;
            outer.color[0] = walloper_arc_outer_color;
        } else if (i == count - 2) {
            outer.color[3] = walloper_arc_outer_color;
            outer.color[2] = walloper_arc_outer_color;
        } else if (i == 2) {
            outer.color[1] = outer_color;
            outer.color[0] = outer_color;
        }
        draw_world_quad(&outer, 0, 0);
        qcopy(outer.corner[0], outer.corner[2]);
        qcopy(outer.corner[1], outer.corner[3]);
    }
    for (i = 0; i < count - 1; i++) {
        FastVecSub(to_from, &points[i], g_debug_camera);
        FastVecSub(to_to, &points[i + 1], g_debug_camera);
        near = FastVecLength(to_from);
        far = FastVecLength(to_to);
        if (far < near) {
            if (far == 0)
                qcopy(to_to, to_from);
            else
                FastVecScale(to_to, to_to, near / far);
        } else {
            if (near == 0)
                qcopy(to_from, to_to);
            else
                FastVecScale(to_from, to_from, far / near);
        }
        FastVecAdd(from, g_debug_camera, to_from);
        FastVecAdd(to, g_debug_camera, to_to);
        FastVecSub(way, to, from);
        FastVecScale(overlap, way, inner_overlap);
        FastVecSub(from, from, overlap);
        FastVecAdd(to, to, overlap);
        FastVecSub(to_camera, g_debug_camera, from);
        FastVecCross(side, to_camera, way);
        length = FastVecLength(side);
        if (length != 0)
            length = 1.0f / length;
        FastVecScale(half, side, inner_half_width * length);
        FastVecAdd(inner.corner[0], from, half);
        FastVecSub(inner.corner[1], from, half);
        FastVecAdd(inner.corner[2], to, half);
        FastVecSub(inner.corner[3], to, half);
        if (i == 0) {
            inner.color[1] = walloper_arc_inner_color;
            inner.color[0] = walloper_arc_inner_color;
        } else if (i == count - 2) {
            inner.color[3] = walloper_arc_inner_color;
            inner.color[2] = walloper_arc_inner_color;
        } else if (i == 1) {
            inner.color[1] = inner_color;
            inner.color[0] = inner_color;
        }
        draw_world_quad(&inner, 0, 0);
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

extern float walloper_glow_size SDATA(walloper_glow_size);
extern float walloper_glow_offset SDATA(walloper_glow_offset);
extern int walloper_glow_color SDATA(walloper_glow_color);
extern int walloper_glow_flash_color SDATA(walloper_glow_flash_color);
extern int walloper_glow_texture SDATA(walloper_glow_texture);
extern float walloper_glow_quad_corners[][4];

/* Draws the glow around the glove: one picture that faces the camera, in another colour one time out of four. */
void draw_walloper_glow(Moby *m) {
    WorldQuad quad __attribute__((aligned(16)));
    RibbonVec view[3]; /* towards the camera, to the side, up */
    RibbonVec pos, scaled, offset, way;
    float (*corner)[4];
    int i, color, alpha;
    float *out;
    float *to_camera;
    FastVecScale(offset, &m->rot_row1, walloper_glow_offset);
    FastVecAdd(pos, offset, &m->pos);
    quad.tex0 = GetEffectTex(walloper_glow_texture);
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    *(int *)&quad.uv[0][0] = 0;
    *(int *)&quad.uv[0][1] = 0;
    *(int *)&quad.uv[1][0] = 0;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    *(int *)&quad.uv[2][1] = 0;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    if (random_integer_below(4) == 0) {
        color = walloper_glow_flash_color;
    } else {
        color = walloper_glow_color;
    }
    alpha = truncate_float_to_s32(IntToFloat(color >> 24) * walloper_brightness);
    color = (color & 0xFFFFFF) | (alpha << 24);
    to_camera = view[0];
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    FastVecSub(way, g_debug_camera, pos);
    vec_scale_to_length(to_camera, way, 1.0f);
    FastVecCross(view[1], to_camera, &g_hero.gravity_dir);
    vec_scale_to_length(view[1], view[1], -1.0f);
    FastVecCross(view[2], view[1], to_camera);
    FastVecScale(way, to_camera, 0.2f);
    FastVecAdd(pos, pos, way);
    corner = walloper_glow_quad_corners;
    out = quad.corner[0];
    for (i = 3; i >= 0; i--) {
        FastVecScale(scaled, corner, walloper_glow_size);
        corner++;
        transform_vector(out, scaled, view);
        out += 4;
    }
    draw_world_quad(&quad, 0, 0);
}

extern float morphoray_range SDATA(morphoray_range);
extern float morphoray_aim_angle SDATA(morphoray_aim_angle); /* degrees */

/* Looks for the target of the Morph-o-Ray: the creature closest to the beam, which starts at `pos`; one right in front
   of the hero comes first. Turns `yaw` and `pitch` to it. Returns it, or 0. With a wall between the hero and `pos`
   there is no target, and `pos` goes back to that wall. */
Moby *select_morphoray_target_and_adjust_aim(Moby *m, float *pos, float *yaw, float *pitch) {
    float start[4] __attribute__((aligned(16)));
    float end[4] __attribute__((aligned(16)));
    float target[4] __attribute__((aligned(16)));
    float offset[4] __attribute__((aligned(16)));
    Moby *other;
    MobyTargetInfo *info;
    Moby *hero_moby;
    int collision;
    int self[1]; /* KEPT: not used */
    int best[1]; /* KEPT: a Moby *, in an array of one */
    float distance, angle, elevation, yaw_off, limit, off, radius, reduction;
    int i;
    Hero *hero;
    Moby *blocker;

    limit = morphoray_range;
    self[0] = (int)m;
    *(VecQuad *)start = *(VecQuad *)pos;
    hero = &g_hero;
    blocker = hero->moby;
    *(VecQuad *)end = *(VecQuad *)&blocker->pos;
    pos = start;
    end[2] = pos[2];
    collision = coll_line(end, pos, 6, blocker, 0);
    best[0] = 0;
    if (collision) {
        qcopy(pos, &collision_hit_point);
        return 0;
    }
    i = 0;
    if ((other = active_mobies[i]) != 0)
        do {
            if (*(signed char *)&other->state < 0 || other->oclass == MOBY_CLASS_DREK_FINAL_BOSS_ROBOT ||
                other->oclass == MOBY_CLASS_SNAGGLEBEAST)
                continue;
            qcopy(target, &other->pos);
            info = (MobyTargetInfo *)get_moby_target_info_lvl(other);
            if (!info)
                continue;
            target[2] += info->aim_height;
            if (!other || !other->pclass || other->pclass->type != MOBY_TYPE_CREATURE)
                continue;
            angle = fast_atan2(target[0] - pos[0], target[1] - pos[1]);
            distance = vec_distance_xy(pos, target);
            elevation = fast_atan2(distance, target[2] - pos[2]);
            yaw_off = FastDiffRots(*yaw, angle);
            distance = fast_vec_dist(pos, target);
            if (distance < 2.5f) {
                float toward;
                Hero *near_hero = &g_hero;
                hero_moby = near_hero->moby;
                toward =
                    fast_atan2(other->pos.x - near_hero->motion.pos.f[0], other->pos.y - near_hero->motion.pos.f[1]);
                if (FastDiffRots(hero_moby->rot.z, toward) < DEG(60) && absolute_float(pos[2] - target[2]) < 2.0f &&
                    !coll_line(pos, target, 6, near_hero->moby, 0)) {
                    best[0] = (int)other;
                    *pitch = -elevation;
                    *yaw = angle;
                    goto done;
                }
            }
            if (distance > limit)
                continue;
            {
                Hero *aiming_hero = &g_hero;
                BuildSphericalOffset(offset, distance, *yaw, *pitch + aiming_hero->ground_pitch.f * 0.5f);
            }
            FastVecAdd(offset, offset, pos);
            off = FastArcSin(fast_vec_dist(offset, target) / (distance + distance));
            off += off;
            if (morphoray_aim_angle * DEG_TO_RAD < off) {
                info = (MobyTargetInfo *)get_moby_target_info_lvl(other);
                if (info) {
                    radius = IntToFloat(info->radius) * 0.125f;
                    reduction = FastArcSin(radius / distance);
                    if (radius < distance) {
                        off -= reduction;
                        if (off < 0.0f)
                            off = 0.0f;
                    }
                }
            }
            if (off < morphoray_aim_angle * DEG_TO_RAD) {
                int valid = 1;
                if (coll_line(pos, target, 6, m, 0)) {
                    if (!coll_hit_result.moby || HIT_MOBY != other)
                        valid = 0;
                }
                if (valid) {
                    *pitch = -elevation;
                    limit = distance;
                    if (yaw_off < DEG(10))
                        *yaw = angle;
                    best[0] = (int)other;
                }
            }
        } while ((other = active_mobies[++i]) != 0);
done:
    return (Moby *)best[0];
}

/* KEPT: these two as structs; with an index the code is different. */
typedef struct UsageTable {
    MoveUsage item[40]; /* by ItemId */
} UsageTable;

typedef struct SkillPoints {
    u8 done[32];
} SkillPoints;

#define VOICE_ROW(voice) ((VoicePoolRow *)(voice_pool + (voice) * 112))

#define METER_FULL 10000
#define SKILL_POINT_CHICKEN_TANK 8 /* turn an Extermitank of Rilgar into a chicken */

extern char voice_pool[];
extern float morphoray_drain_rate SDATA(morphoray_drain_rate); /* health per second */
extern int morphoray_meter SDATA(morphoray_meter); /* how far the target has changed, for the HUD */
extern int morphoray_beam_is_new_gp SDATA(morphoray_beam_is_new);
extern int morphoray_light_slot MACRO_ADDR;
extern int morphoray_light_fade_timer MACRO_ADDR;
extern int morphoray_beam_voice MACRO_ADDR;

extern void update_morphoray_beam(Moby *);
extern int show_hud_element_v(int, int, void *, void *, void *, int *, int) __asm__("func_001FFB38");
extern int Moby_PlaySound_v(int, int, void *) __asm__("func_0022ED80");

/* Moby.state of the Morph-o-Ray. */
enum MorphorayState { MORPHORAY_STARTS = 0, MORPHORAY_READY = 1 };

/* The Morph-o-Ray: while the button is held it sends the beam, takes the health of the target and shows how much is
   left; a target without any becomes a chicken. The light of the beam fades for a third of a second after it. */
void morphoray_update(Moby *m) {
    Vec4A way;
    Vec4A v[3];
    Vec4A view[4];
    MorphorayVars *vars;
    int put_away;
    int ready;
    Moby *target;
    int now;

    put_away = 0;
    if (g_hero.items[0].state == 3) {
        put_away = 1;
    }
    vars = (MorphorayVars *)m->pvars;
    if (m->state == MORPHORAY_STARTS) {
        m->state = MORPHORAY_READY;
        morphoray_light_slot = -1;
        morphoray_beam_voice = -1;
        morphoray_light_fade_timer = 0;
    }
    ready = 1;
    if (m->next_seq == 0 && get_moby_anim_frame(m) < 6.0f) {
        ready = 0;
    }
    FastDecTimer(&vars->shot_timer);
    if ((((unsigned int)g_hero.state.control_mode < 2 || g_hero.state.control_mode == HERO_MODE_CROUCH ||
          g_hero.state.control_mode == HERO_MODE_JUMP || g_hero.state.control_mode == HERO_MODE_LAND)) &&
        (pad_held[0] & g_hero.items[0].button_mask) != 0 && !put_away && ready) {
        if (g_hero.item_anim_active == 0) {
            start_equipped_item_animation();
        }
        if (vars->counted == 0) {
            vars->counted = 1;
            COUNT_USE(((UsageTable *)item_usage)->item[ITEM_MORPH_O_RAY])
        }
        if (vars->shot_timer == 0) {
            vars->shot_timer = scale_ticks(15);
        }
        moby_point_position(m, 0, vars);
        if (g_hero.state.current == HERO_STATE_LOOK) {
            HeroEnterMoveState(HERO_STATE_LOOK_RELEASE_WAIT, 1);
        }
        *(VecQuad *)&way = 0;
        if (g_hero.state.current == HERO_STATE_LOOK_RELEASE_WAIT && (g_hero.moby->flags & MOBY_HIDDEN)) {
            /* they look through the eyes of the hero */
            copy_matrix3x4(v, &gCameraLvl);
            matrix_from_basis_rows(view, v);
            way.z = 1.0f;
            transform_vector(&way, &way, view);
        } else if (g_hero.item_near_wall == 1) {
            FastVecScale(&way, &m->rot_row1, -1.0f);
        } else {
            way.x = 1.0f;
            transform_vector_by_basis(&way, &way, g_hero.basis[0].f);
        }
        vars->yaw = fast_atan2(way.x, way.y);
        vars->pitch = fast_atan2(vector_length_xy(&way), way.z);
        *(VecQuad *)&v[0] = *(VecQuad *)&vars->start;
        target = select_morphoray_target_and_adjust_aim(m, (float *)&v[0], &vars->yaw, &vars->pitch);
        fast_dec_timer(&vars->target_wait);
        if (vars->target != 0) {
            if (vars->target->state == 254) {
                vars->target = 0;
                vars->target_wait = 0;
            } else if (vars->target->state == 253) {
                vars->target = 0;
                vars->target_wait = 0;
            }
        }
        if (target != 0 || vars->target_wait != 0) {
            if (target != 0) {
                MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
                if (target != vars->target && vars->target_wait == 0) {
                    vars->target = target;
                    vars->full_health = IntToFloat(info->kind);
                    vars->health_left = info->health;
                    vars->target_wait = scale_ticks(30);
                    if (vars->full_health <= 1.0f) {
                        vars->health_left = 0.0f;
                    }
                    vars->meter =
                        show_hud_element_v(HUD_SLOT_AIR, HUD_ICON_MORPHORAY_METER, init_hud_bubbles, update_hud_bubbles,
                                           draw_morphoray_hud_meter, &morphoray_meter, METER_FULL);
                }
            }
            {
                float strength = IntToFloat(hero_globals_base[2]) * 0.33f + 1.0f; /* the gold one */
                float left = vars->health_left - morphoray_drain_rate * g_frame_time * strength;
                vars->health_left = left;
                if (left < 0.0f) {
                    vars->health_left = 0.0f;
                }
            }
            morphoray_meter =
                METER_FULL - truncate_float_to_s32(vars->health_left * (float)METER_FULL / vars->full_health);
        }
        if (vars->target != 0 && vars->health_left <= 0.0f) {
            if (g_current_level_index == LEVEL_RILGAR && vars->target->oclass == MOBY_CLASS_EXTERMITANK &&
                ((SkillPoints *)gSkillPoints)->done[SKILL_POINT_CHICKEN_TANK] == 0) {
                ((SkillPoints *)gSkillPoints)->done[SKILL_POINT_CHICKEN_TANK] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
            spawn_morphoray_chicken(vars->target);
            vars->target = 0;
        }
        update_morphoray_beam(m);
        if (morphoray_light_slot == -1) {
            morphoray_light_slot = allocate_packed_color_point_light_slot((float *)&m->pos, 7.5f, 0.0f, 0x207F7F);
        }
        if (morphoray_light_slot >= 0) {
            morphoray_light_fade_timer = scale_ticks(20);
            vec_scale_to_length(&v[0], &m->rot_row1, -0.5f);
            FastVecAdd(&v[1], vars, &v[0]);
            level_point_lights[morphoray_light_slot].pos.x = v[1].x;
            level_point_lights[morphoray_light_slot].pos.y = v[1].y;
            level_point_lights[morphoray_light_slot].pos.z = v[1].z;
            level_point_lights[morphoray_light_slot].pos.w = 7.5f;
        }
        if (voice_is_playing(m, morphoray_beam_voice) == 0) {
            morphoray_beam_voice = Moby_PlaySound_v(0, 4, m);
        }
    } else {
        vars->target = 0;
        vars->counted = 0;
        vars->target_wait = 0;
        if (vars->meter != -1) {
            remove_hud_item(vars->meter);
            vars->meter = -1;
        }
        morphoray_beam_is_new_gp = 1;
        if (morphoray_light_slot >= 0) {
            float bright;
            vec_scale_to_length(&way, &m->rot_row1, -0.5f);
            FastVecAdd(&v[0], vars, &way);
            level_point_lights[morphoray_light_slot].pos.x = v[0].x;
            level_point_lights[morphoray_light_slot].pos.y = v[0].y;
            level_point_lights[morphoray_light_slot].pos.z = v[0].z;
            level_point_lights[morphoray_light_slot].pos.w = 7.5f;
            bright = IntToFloat(morphoray_light_fade_timer) * 0.05f;
            level_point_lights[morphoray_light_slot].red = bright;
            level_point_lights[morphoray_light_slot].green = bright;
            level_point_lights[morphoray_light_slot].blue = bright * 0.25f;
            if (fast_dec_timer(&morphoray_light_fade_timer) != 0) {
                release_point_light_slot(morphoray_light_slot);
                morphoray_light_slot = -1;
            }
        }
        if (morphoray_light_slot >= 0 && morphoray_light_fade_timer == 0) {
            release_point_light_slot(morphoray_light_slot);
            morphoray_light_slot = -1;
        }
        if (morphoray_beam_voice >= 0) {
            if (morphoray_beam_voice != -1 && VOICE_ROW(morphoray_beam_voice)->owner == m &&
                VOICE_ROW(morphoray_beam_voice)->state != 0) {
                Sound_StopSlot(morphoray_beam_voice);
            }
            morphoray_beam_voice = -1;
        }
        cancel_hero_item_animation();
    }
    if (put_away && morphoray_light_slot >= 0) {
        release_point_light_slot(morphoray_light_slot);
        morphoray_light_slot = -1;
    }
}

#define RAY_NODES 12 /* the beam: 12 points */
#define RING_POINTS 20 /* around each of them */
#define RAY_PULSES 3 /* pictures that fly along the beam */

extern int morphoray_beam_is_new MACRO_ADDR;
extern Vec4A morphoray_nodes[];
extern char morphoray_previous_nodes[]; /* morphoray_nodes[-1] */
extern float morphoray_segment_length MACRO_ADDR; /* from one node to the next */
/* How far the textures of the ring have moved. KEPT: floats, declared as shorts. */
extern short morphoray_ring_u_scroll;
extern short morphoray_ring_v_scroll_a;
extern short morphoray_ring_v_scroll_b;
extern float morphoray_rail_angle MACRO_ADDR;
extern int morphoray_pulse_active[RAY_PULSES] MACRO_ADDR;
extern int morphoray_pulse_spawn_timer MACRO_ADDR;
extern Vec4A morphoray_pulse_directions[];

/* A beam that has just started: puts its nodes on a line from the Morph-o-Ray, and takes the pulses away. */
void reset_morphoray_beam(Moby *m) {
    MorphorayVars *vars = (MorphorayVars *)m->pvars;
    if (morphoray_beam_is_new != 0) {
        float length;
        Vec4A step;
        int i, j;
        morphoray_beam_is_new = 0;
        length = morphoray_range / IntToFloat(RAY_NODES);
        morphoray_segment_length = length;
        FastVecScale(&step, &m->rot_row1, -length);
        qcopy(&morphoray_nodes[0], &vars->start);
        for (i = 10; i >= 0; i--) {
            FastVecAdd((char *)morphoray_nodes + 16 * (11 - i), morphoray_previous_nodes + 16 * (11 - i), &step);
        }
        *(int *)&morphoray_ring_u_scroll = 0;
        *(int *)&morphoray_ring_v_scroll_a = 0;
        *(int *)&morphoray_ring_v_scroll_b = 0;
        *(int *)&morphoray_rail_angle = 0;
        morphoray_pulse_spawn_timer = 0;
        for (j = 0; j < RAY_PULSES; j++) {
            morphoray_pulse_active[j] = 0;
            qcopy(&morphoray_pulse_directions[j], &step);
        }
    }
}

typedef struct SparkColors {
    int color[5];
} SparkColors;

extern float morphoray_segment_ratio SDATA(morphoray_segment_ratio);
extern int morphoray_straight_segments SDATA(morphoray_straight_segments); /* after these it bends to the target */
extern float morphoray_rail_turn_speed SDATA(morphoray_rail_turn_speed);
extern float morphoray_rail_angle_step SDATA(morphoray_rail_angle_step);
extern float morphoray_rail_start_radius SDATA(morphoray_rail_start_radius);
extern float morphoray_rail_end_radius SDATA(morphoray_rail_end_radius);
extern float morphoray_ring_angle_step SDATA(morphoray_ring_angle_step);
extern float morphoray_ring_start_radius SDATA(morphoray_ring_start_radius);
extern float morphoray_ring_end_radius SDATA(morphoray_ring_end_radius);
extern float morphoray_spark_speed SDATA(morphoray_spark_speed);
extern float morphoray_spark_spread SDATA(morphoray_spark_spread);
extern float morphoray_spark_offset SDATA(morphoray_spark_offset);
extern SparkColors morphoray_spark_colors;
extern int morphoray_pulse_interval SDATA(morphoray_pulse_interval);
extern float morphoray_pulse_speed SDATA(morphoray_pulse_speed);
extern int morphoray_pulse_lifetime SDATA(morphoray_pulse_lifetime);
extern int morphoray_pulse_fade_time SDATA(morphoray_pulse_fade_time);
extern float morphoray_pulse_fade_step SDATA(morphoray_pulse_fade_step);
extern float morphoray_pulse_start_size SDATA(morphoray_pulse_start_size);
extern float morphoray_pulse_end_size SDATA(morphoray_pulse_end_size);
extern signed char morphoray_pulse_start_alpha[] MACRO_ADDR;
extern int morphoray_pulse_timers[RAY_PULSES] MACRO_ADDR;
extern float morphoray_pulse_alphas[RAY_PULSES] MACRO_ADDR;
extern float morphoray_pulse_distances[RAY_PULSES] MACRO_ADDR;
extern float morphoray_pulse_sizes[RAY_PULSES] MACRO_ADDR;
extern Vec4A morphoray_pulse_positions[];
extern Vec4A morphoray_rail_a_points[];
extern Vec4A morphoray_rail_b_points[];
extern Vec4A morphoray_ring_vertices[RAY_NODES][RING_POINTS];

extern void draw_morphoray_beam(Moby *);
extern int coll_line_v(void *, void *, int, void *, int) __asm__("func_L00_001EFFF0");

/* A spark at the end of one of the rails, half of the time: in its colour, and a smaller white one on top. */
#define RAIL_SPARK(rail, color)                                                                                    \
    if (random_integer_below(2) == 0) {                                                                            \
        qcopy(&tmp, &(rail)[RAY_NODES - 1]);                                                                       \
        PartType53Spawn_v(&tmp, scale_ticks(30), color, 0, sign, veldin1_zero_vec, size * 0.1f, size, 0.003f);     \
        sign = -sign;                                                                                              \
        PartType53Spawn_v(&tmp, scale_ticks(30), 0x7F7F7F7F, 1, sign, veldin1_zero_vec, size * 0.07f, size * 0.7f, \
                          0.003f);                                                                                 \
    }

/* A frame of the beam of the Morph-o-Ray. Its nodes lag behind, the more the closer they are to the claw, and bend to
   the target; around each node goes a ring, which makes the tube, and on two sides of it the two rails, which turn.
   Sparks fly from both ends, and now and then a pulse starts that flies along the beam and grows. */
void update_morphoray_beam(Moby *m) {
    Vec4A aim;
    Vec4A old;
    Vec4A rail;
    Vec4A end;
    Vec4A tmp;
    Vec4A way;
    Vec4A side;
    MorphorayVars *vars;
    MobyTargetInfo *info;
    int j;
    int k;
    int q;
    int sign;
    int n;
    int color;
    float reach;
    float t;
    float a;
    float w;
    float size;

    vars = (MorphorayVars *)m->pvars;
    rail.w = 1.0f;
    rail.x = 0.0f;
    reset_morphoray_beam(m);
    morphoray_rail_angle = normalize_angle(morphoray_rail_angle + morphoray_rail_turn_speed);
    BuildSphericalOffset(&aim, morphoray_segment_length, vars->yaw, vars->pitch);
    if (vars->target != 0 && (info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target)) != 0) {
        qcopy(&end, &vars->target->pos);
        end.z = end.z + info->aim_height;
    } else {
        BuildSphericalOffset(&end, morphoray_range, vars->yaw, vars->pitch);
        FastVecAdd(&end, &end, vars);
    }
    reach = morphoray_range;
    if (vars->target == 0) {
        if (coll_line_v(vars, &end, 20, g_hero.moby, 0) != 0) {
            reach = vec_distance_xy(&collision_hit_point, vars);
        }
    } else {
        reach = vec_distance_xy(&vars->target->pos, vars);
    }
    {
        int i;

        morphoray_segment_length = reach * morphoray_segment_ratio;
        qcopy(&morphoray_nodes[0], vars);
        qcopy(&morphoray_rail_a_points[0], vars);
        qcopy(&morphoray_rail_b_points[0], vars);
        for (i = 1; i < RAY_NODES; i++) {
            float length;

            FastVecSub(&old, &morphoray_nodes[i], &morphoray_nodes[i - 1]);
            t = IntToFloat(i) * morphoray_segment_ratio;
            a = t * -0.49999997f + 0.9f;
            if (morphoray_straight_segments < i && vars->target != 0) {
                FastVecSub(&tmp, &vars->target->pos, &morphoray_nodes[i]);
                vec_scale_to_length(&tmp, &tmp, morphoray_segment_length);
                lerp_vector(&aim, &aim, &tmp, 0.2f);
            }
            lerp_vector(&tmp, &old, &aim, a);
            length = FastVecLength(&tmp);
            if (length == 0.0f) {
                qcopy(&morphoray_nodes[i], &morphoray_nodes[i - 1]);
            } else {
                FastVecScale(&tmp, &tmp, morphoray_segment_length / length);
                FastVecAdd(&morphoray_nodes[i], &morphoray_nodes[i - 1], &tmp);
            }
            FastVecSub(&way, &morphoray_nodes[i], &morphoray_nodes[i - 1]);
            FastVecCross(&side, &way, &g_hero.gravity_dir);
            vec_scale_to_length(&side, &side,
                                morphoray_ring_start_radius +
                                    (morphoray_ring_end_radius - morphoray_ring_start_radius) * t);
            {
                Vec4A ring;
                Vec4A basis[3]; /* along the beam, to the side, up */
                Vec4A node;

                for (j = 0; j < RING_POINTS; j++) {
                    rotate_vector_around_axis(&ring, &side, &way, (float)j * morphoray_ring_angle_step);
                    FastVecAdd(&morphoray_ring_vertices[i][j], &ring, &morphoray_nodes[i]);
                }
                qcopy(&node, &morphoray_nodes[i]);
                vec_scale_to_length(&basis[0], &way, 1.0f);
                vec_scale_to_length(&basis[1], &side, 1.0f);
                FastVecCross(&basis[2], &basis[1], &basis[0]);
                w = morphoray_rail_start_radius;
                w = w + (morphoray_rail_end_radius - w) * t;
                a = normalize_angle(morphoray_rail_angle + morphoray_rail_angle_step * IntToFloat(i));
                rail.y = w * FastSin(a);
                w = w * FastCos(a);
                rail.z = w;
                transform_vector(&morphoray_rail_a_points[i], &rail, &basis[0]);
                rail.z = -rail.z;
                transform_vector(&morphoray_rail_b_points[i], &rail, &basis[0]);
            }
        }
    }
    AddDrawCallback(draw_morphoray_beam, m);
    size = random_float_between(0.1f, 2.0f);
    sign = random_integer_below(2);
    if (sign == 0) {
        sign = sign - 1;
    }
    RAIL_SPARK(morphoray_rail_a_points, 0x7F7F2020)
    RAIL_SPARK(morphoray_rail_b_points, 0x7F20207F)
    FastVecSub(&way, &morphoray_nodes[1], &morphoray_nodes[0]);
    vec_scale_to_length(&way, &way, morphoray_spark_speed * frame_scale);
    if (random_integer_below(2) == 0) {
        vec_scale_to_length(&side, &m->rot_row1, morphoray_spark_offset);
        FastVecAdd(&tmp, &morphoray_nodes[0], &side);
        {
            SparkColors colors;
            Vec4A velocity;
            Vec4A up;

            colors = morphoray_spark_colors;
            color = colors.color[random_integer_below(5)];
            w = randf_sym(0.0f, morphoray_spark_spread);
            rotate_vector_around_axis(&velocity, &way, &g_hero.gravity_dir, randf_sym(0.0f, morphoray_spark_spread));
            FastVecCross(&up, &way, &g_hero.gravity_dir);
            rotate_vector_around_axis(&velocity, &velocity, &up, w);
            n = truncate_float_to_s32(reach * 1.2f / (morphoray_spark_speed * frame_scale));
            if (vars->target != 0) {
                n = n * 3;
            }
            spawn_proximity_corrected_size_alpha_tween_particle(&tmp, n, color, 0, sign, &velocity, vars->target,
                                                                size * 0.1f, size);
            spawn_proximity_corrected_size_alpha_tween_particle(&tmp, n, 0x7F7F7F7F, 1, -sign, &velocity, vars->target,
                                                                size * 0.07f, size * 0.7f);
        }
    }
    if (fast_dec_timer(&morphoray_pulse_spawn_timer) != 0) {
        morphoray_pulse_spawn_timer = scale_ticks(morphoray_pulse_interval);
        for (k = 0; k < RAY_PULSES; k++) {
            if (morphoray_pulse_active[k] == 0) {
                morphoray_pulse_active[k] = 1;
                morphoray_pulse_timers[k] = scale_ticks(morphoray_pulse_lifetime);
                morphoray_pulse_distances[k] = 0.0f;
                morphoray_pulse_sizes[k] = morphoray_pulse_start_size;
                morphoray_pulse_alphas[k] = IntToFloat(morphoray_pulse_start_alpha[0]);
                qcopy(&morphoray_pulse_positions[k], vars);
                FastVecSub(&side, &morphoray_nodes[1], &morphoray_nodes[0]);
                vec_scale_to_length(&morphoray_pulse_directions[k], &side, 1.0f);
                break;
            }
        }
    }
    for (q = 0; q < RAY_PULSES; q++) {
        Vec4A step;
        float moved;
        float distance;
        float range;
        float ratio;
        float past;
        float length;

        if (morphoray_pulse_active[q] == 0) {
            continue;
        }
        if (fast_dec_timer(&morphoray_pulse_timers[q]) != 0) {
            morphoray_pulse_active[q] = 0;
            continue;
        }
        if (morphoray_pulse_timers[q] < morphoray_pulse_fade_time) {
            morphoray_pulse_alphas[q] = morphoray_pulse_alphas[q] - morphoray_pulse_fade_step;
        }
        moved = morphoray_pulse_speed * g_frame_time;
        distance = morphoray_pulse_distances[q] + moved;
        range = morphoray_range;
        ratio = distance / range;
        morphoray_pulse_distances[q] = distance;
        if (1.0f < ratio) {
            ratio = 1.0f;
        }
        morphoray_pulse_sizes[q] =
            morphoray_pulse_start_size + (morphoray_pulse_end_size - morphoray_pulse_start_size) * ratio;
        if (range <= distance) {
            /* behind the end of the beam: straight on */
            FastVecScale(&side, &morphoray_pulse_directions[q], moved);
            FastVecAdd(&morphoray_pulse_positions[q], &morphoray_pulse_positions[q], &side);
            continue;
        }
        n = truncate_float_to_s32(distance / morphoray_segment_length);
        past = morphoray_pulse_distances[q] - IntToFloat(n) * morphoray_segment_length;
        qcopy(&morphoray_pulse_positions[q], &morphoray_nodes[n]);
        if (n == RAY_NODES - 1) {
            FastVecSub(&side, &morphoray_nodes[n], &((Vec4A *)morphoray_previous_nodes)[n]);
        } else {
            FastVecSub(&side, &morphoray_nodes[n + 1], &morphoray_nodes[n]);
        }
        length = FastVecLength(&side);
        if (length == 0.0f) {
            continue;
        }
        length = 1.0f / length;
        FastVecScale(&step, &side, past * length);
        FastVecAdd(&morphoray_pulse_positions[q], &morphoray_pulse_positions[q], &step);
        vec_scale_to_length(&step, &side, length);
        lerp_vector(&morphoray_pulse_directions[q], &morphoray_pulse_directions[q], &step, 0.1f);
        vec_scale_to_length(&morphoray_pulse_directions[q], &morphoray_pulse_directions[q], 1.0f);
    }
}

extern u8 gGoldMorphORay NOT_SDA;
extern int morphoray_ring_texture SDATA(morphoray_ring_texture);
extern int morphoray_ring_color SDATA(morphoray_ring_color);
extern int morphoray_gold_ring_color SDATA(morphoray_gold_ring_color);
extern float morphoray_ring_u_step SDATA(morphoray_ring_u_step); /* the part of the texture on one face of the tube */
extern float morphoray_ring_v_step SDATA(morphoray_ring_v_step);
extern float morphoray_ring_u_speed SDATA(morphoray_ring_u_speed);
extern float morphoray_ring_v_speed SDATA(morphoray_ring_v_speed);
extern int morphoray_rail_outer_alpha SDATA(morphoray_rail_outer_alpha);
extern int morphoray_rail_inner_alpha SDATA(morphoray_rail_inner_alpha);
extern float morphoray_rail_outer_half_width SDATA(morphoray_rail_outer_half_width);
extern float morphoray_rail_inner_half_width SDATA(morphoray_rail_inner_half_width);
extern float morphoray_rail_inner_overlap SDATA(morphoray_rail_inner_overlap);
extern int morphoray_rail_a_color SDATA(morphoray_rail_a_color);
extern int morphoray_rail_b_color SDATA(morphoray_rail_b_color);
extern float morphoray_rail_scroll SDATA(morphoray_rail_scroll);
extern float morphoray_rail_scroll_speed SDATA(morphoray_rail_scroll_speed);
extern long GetEffectTex_l(int) __asm__("func_001F4868");
extern VecQuad morphoray_ring_vertices_base[][RING_POINTS]; /* KEPT: morphoray_ring_vertices[-1] */
void draw_morphoray_rail_v(void *, int, int, int, float, float, float, int) __asm__("func_L00_002BF380");
void draw_morphoray_pulses(void *);
void draw_morphoray_glow(Moby *);

#define RING_VERTICES ((VecQuad(*)[RING_POINTS])morphoray_ring_vertices)
#define U_SCROLL (*(float *)&morphoray_ring_u_scroll)
#define V_SCROLL_A (*(float *)&morphoray_ring_v_scroll_a)
#define V_SCROLL_B (*(float *)&morphoray_ring_v_scroll_b)

/* Draws the beam of the Morph-o-Ray: the two rails, the pulses, the glow, and the tube between the rings of the nodes.
   Only the faces of the tube that look at the camera are drawn, twice: the texture turns around the tube both ways.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/002b94d0.c, FUN_L00_002bdc50. */
void draw_morphoray_beam(Moby *m) {
    WorldQuad quad __attribute__((aligned(16)));
    Vec4 edge1, edge2, normal, to_face;
    float u, v_a, v_b, scroll;
    int color, i, j, gold, unused1, unused2;

    morphoray_rail_scroll = morphoray_rail_scroll - morphoray_rail_scroll_speed * frame_scale;
    if (morphoray_rail_scroll <= -8.0f)
        morphoray_rail_scroll += 8.0f;
    draw_morphoray_rail_v(morphoray_rail_a_points, morphoray_rail_outer_alpha, morphoray_rail_inner_alpha, RAY_NODES,
                          morphoray_rail_outer_half_width, morphoray_rail_inner_half_width,
                          morphoray_rail_inner_overlap, morphoray_rail_a_color);
    draw_morphoray_rail_v(morphoray_rail_b_points, morphoray_rail_outer_alpha, morphoray_rail_inner_alpha, RAY_NODES,
                          morphoray_rail_outer_half_width, morphoray_rail_inner_half_width,
                          morphoray_rail_inner_overlap, morphoray_rail_b_color);
    draw_morphoray_pulses(m);
    draw_morphoray_glow(m);
    gold = gGoldMorphORay;
    color = gold ? morphoray_gold_ring_color : morphoray_ring_color;
    quad.tex0 = GetEffectTex_l(morphoray_ring_texture);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.clamp = GS_CLAMP_REPEAT;
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    u = U_SCROLL;
    U_SCROLL = u - morphoray_ring_u_speed * frame_scale;
    if (U_SCROLL <= -8.0f)
        U_SCROLL += 8.0f;
    scroll = morphoray_ring_v_speed * frame_scale;
    V_SCROLL_A = V_SCROLL_A - scroll;
    if (V_SCROLL_A <= -7.0f)
        V_SCROLL_A += 7.0f;
    V_SCROLL_B = V_SCROLL_B + scroll;
    if (V_SCROLL_B >= 5.0f)
        V_SCROLL_B -= 5.0f;
    for (i = 2; i < RAY_NODES; i++) {
        v_a = V_SCROLL_A;
        v_b = V_SCROLL_B;
        for (j = 0; j < RING_POINTS; j++) {
            qcopy(&quad.corner[0], &RING_VERTICES[i][j]);
            qcopy(&quad.corner[1], &RING_VERTICES[i][(j + 1) % RING_POINTS]);
            qcopy(&quad.corner[2], &morphoray_ring_vertices_base[i][j]);
            qcopy(&quad.corner[3], &morphoray_ring_vertices_base[i][(j + 1) % RING_POINTS]);
            FastVecSub(&edge1, &quad.corner[0], &quad.corner[1]);
            FastVecSub(&edge2, &quad.corner[2], &quad.corner[1]);
            FastVecCross(&normal, &edge2, &edge1);
            FastVecSub(&to_face, &quad.corner[1], g_debug_camera);
            if (FastVecDot(&normal, &to_face) >= 0.0f) {
                v_a += morphoray_ring_v_step;
                v_b += morphoray_ring_v_step;
            } else {
                if (i == RAY_NODES - 1) {
                    quad.color[0] = quad.color[1] = morphoray_ring_color & 0xFFFFFF;
                }
                quad.uv[2][1] = v_a;
                quad.uv[0][1] = v_a;
                quad.uv[1][1] = v_a + morphoray_ring_v_step;
                quad.uv[2][0] = u - morphoray_ring_u_step;
                quad.uv[0][0] = u;
                quad.uv[1][0] = u;
                quad.uv[3][1] = v_a + morphoray_ring_v_step;
                quad.uv[3][0] = u - morphoray_ring_u_step;
                v_a = v_a + morphoray_ring_v_step;
                draw_world_quad(&quad, 0, 0);
                quad.uv[0][0] = u;
                quad.uv[0][1] = v_b;
                quad.uv[1][0] = u;
                quad.uv[1][1] = v_b + morphoray_ring_v_step;
                quad.uv[2][1] = v_b;
                quad.uv[2][0] = u - morphoray_ring_u_step;
                quad.uv[3][0] = u - morphoray_ring_u_step;
                quad.uv[3][1] = v_b + morphoray_ring_v_step;
                v_b = v_b + morphoray_ring_v_step;
                draw_world_quad(&quad, 0, 0);
            }
        }
        u += morphoray_ring_u_step;
    }
}

extern int morphoray_rail_outer_texture SDATA(morphoray_rail_outer_texture);
extern int morphoray_rail_outer_color SDATA(morphoray_rail_outer_color);
extern int morphoray_rail_inner_texture SDATA(morphoray_rail_inner_texture);

/* Draws one of the rails of the Morph-o-Ray, as draw_tesla_ribbon does; `color` is that of the thin ribbon.
   (The width of the wide one is always morphoray_rail_outer_half_width.) */
void draw_morphoray_rail(Vec4 *points, int outer_alpha, int inner_alpha, float outer_half_width, float inner_half_width,
                         float inner_overlap, int count, int color) {
    WorldQuad outer __attribute__((aligned(16)));
    WorldQuad inner __attribute__((aligned(16)));
    RibbonVec side, half, to_point, way, from, to, to_from, to_to, to_camera, overlap;
    int i, outer_color, inner_color;
    float length, first_length, inner_length, near, far;
    outer.tex0 = GetEffectTex(morphoray_rail_outer_texture);
    outer_color = morphoray_rail_outer_color | (outer_alpha << 24);
    outer.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    outer.tex1 = GS_TEX1_SMOOTH;
    outer.clamp = GS_CLAMP_REPEAT;
    outer.color[3] = outer_color;
    outer.color[2] = outer_color;
    outer.color[1] = outer_color;
    outer.color[0] = outer_color;
    inner.tex0 = GetEffectTex(morphoray_rail_inner_texture);
    inner_color = color | (inner_alpha << 24);
    inner.alpha = outer.alpha;
    inner.tex1 = outer.tex1;
    inner.clamp = outer.clamp;
    inner.color[3] = inner_color;
    inner.color[2] = inner_color;
    inner.color[1] = inner_color;
    inner.color[0] = inner_color;
    inner.uv[0][0] = 0;
    inner.uv[0][1] = 0;
    inner.uv[1][0] = 0;
    inner.uv[1][1] = 1.0f;
    inner.uv[2][0] = 1.0f;
    inner.uv[2][1] = 0;
    inner.uv[3][0] = 1.0f;
    inner.uv[3][1] = 1.0f;
    outer.uv[0][0] = inner.uv[0][0] + morphoray_rail_scroll;
    outer.uv[0][1] = inner.uv[0][1];
    outer.uv[1][0] = inner.uv[1][0] + morphoray_rail_scroll;
    outer.uv[1][1] = inner.uv[1][1];
    outer.uv[2][0] = inner.uv[2][0] + morphoray_rail_scroll;
    outer.uv[2][1] = inner.uv[2][1];
    outer.uv[3][0] = inner.uv[3][0] + morphoray_rail_scroll;
    outer.uv[3][1] = inner.uv[3][1];
    FastVecSub(to_point, points, g_debug_camera);
    FastVecSub(way, &points[1], points);
    FastVecCross(side, way, to_point);
    first_length = FastVecLength(side);
    if (first_length != 0)
        first_length = 1.0f / first_length;
    FastVecScale(side, side, morphoray_rail_outer_half_width * first_length);
    FastVecAdd(outer.corner[0], points, side);
    FastVecSub(outer.corner[1], points, side);
    for (i = 1; i < count - 1; i++) {
        FastVecSub(to_point, &points[i], g_debug_camera);
        FastVecSub(way, &points[i + 1], &points[i]);
        FastVecCross(side, way, to_point);
        length = FastVecLength(side);
        if (length != 0)
            length = 1.0f / length;
        FastVecScale(side, side, morphoray_rail_outer_half_width * length);
        FastVecAdd(outer.corner[2], &points[i], side);
        FastVecSub(outer.corner[3], &points[i], side);
        if (i == 1) {
            outer.color[1] = morphoray_rail_outer_color;
            outer.color[0] = morphoray_rail_outer_color;
        } else if (i == count - 2) {
            outer.color[3] = morphoray_rail_outer_color;
            outer.color[2] = morphoray_rail_outer_color;
        } else if (i == 2) {
            outer.color[1] = outer_color;
            outer.color[0] = outer_color;
        }
        draw_world_quad(&outer, 0, 0);
        qcopy(outer.corner[0], outer.corner[2]);
        qcopy(outer.corner[1], outer.corner[3]);
    }
    for (i = 0; i < count - 1; i++) {
        FastVecSub(to_from, &points[i], g_debug_camera);
        FastVecSub(to_to, &points[i + 1], g_debug_camera);
        near = FastVecLength(to_from);
        far = FastVecLength(to_to);
        if (far < near) {
            if (far == 0)
                qcopy(to_to, to_from);
            else
                FastVecScale(to_to, to_to, near / far);
        } else {
            if (near == 0)
                qcopy(to_from, to_to);
            else
                FastVecScale(to_from, to_from, far / near);
        }
        FastVecAdd(from, g_debug_camera, to_from);
        FastVecAdd(to, g_debug_camera, to_to);
        FastVecSub(way, to, from);
        FastVecScale(overlap, way, inner_overlap);
        FastVecSub(from, from, overlap);
        FastVecAdd(to, to, overlap);
        FastVecSub(to_camera, g_debug_camera, from);
        FastVecCross(side, to_camera, way);
        inner_length = FastVecLength(side);
        if (inner_length != 0)
            inner_length = 1.0f / inner_length;
        FastVecScale(half, side, inner_half_width * inner_length);
        FastVecAdd(inner.corner[0], from, half);
        FastVecSub(inner.corner[1], from, half);
        FastVecAdd(inner.corner[2], to, half);
        FastVecSub(inner.corner[3], to, half);
        if (i == 0) {
            inner.color[1] = color;
            inner.color[0] = color;
        } else if (i == count - 2) {
            inner.color[3] = color;
            inner.color[2] = color;
        } else if (i == 1) {
            inner.color[1] = inner_color;
            inner.color[0] = inner_color;
        }
        draw_world_quad(&inner, 0, 0);
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

extern Vec4A morphoray_quad_corners[];
extern int morphoray_pulse_color SDATA(morphoray_pulse_color);
extern int morphoray_gold_pulse_color SDATA(morphoray_gold_pulse_color);

#define PULSE_TEXTURE 8

/* Draws the pulses: pictures that stand across the beam. */
void draw_morphoray_pulses(void *unused) {
    WorldQuad quad;
    Vec4A view[3]; /* along the beam, to the side, up; then the place */
    Vec4A pos, scaled;
    int base;
    Vec4A *out_pos;
    int i;
    int j;
    quad.tex0 = GetEffectTex_l(PULSE_TEXTURE);
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    quad.uv[0][0] = 0;
    quad.uv[0][1] = 0;
    quad.uv[1][0] = 0;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    {
        int color = (hero_globals_base[2] != 0) ? morphoray_gold_pulse_color : morphoray_pulse_color;
        base = color & 0xFFFFFF;
    }
    out_pos = &pos;
    for (i = 0; i < RAY_PULSES; i++) {
        int color;
        if (morphoray_pulse_active[i] != 0) {
            color = base | (truncate_float_to_s32(morphoray_pulse_alphas[i]) << 24);
            quad.color[3] = color;
            quad.color[2] = color;
            quad.color[1] = color;
            quad.color[0] = color;
            qcopy(out_pos, &morphoray_pulse_positions[i]);
            qcopy(&view[0], &morphoray_pulse_directions[i]);
            FastVecScale(&view[2], &g_hero.gravity_dir, -1.0f);
            FastVecCross(&view[1], &view[0], &view[2]);
            vec_scale_to_length(&view[1], &view[1], 1.0f);
            FastVecCross(&view[2], &view[1], &view[0]);
            for (j = 0; j < 4; j++) {
                FastVecScale(&scaled, &morphoray_quad_corners[j], morphoray_pulse_sizes[i]);
                transform_vector(&quad.corner[j], &scaled, &view[0]);
            }
            draw_world_quad(&quad, 0, 0);
        }
    }
}

extern int morphoray_glow_color SDATA(morphoray_glow_color);
extern float morphoray_glow_offset SDATA(morphoray_glow_offset);
extern float morphoray_glow_outer_size SDATA(morphoray_glow_outer_size);
extern float morphoray_glow_inner_size SDATA(morphoray_glow_inner_size);

/* Draws the glow where the beam of the Morph-o-Ray starts: a coloured picture and a white one, which face the camera.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002b94d0.c, FUN_L00_002be890. */
void draw_morphoray_glow(Moby *m) {
    WorldQuad quad __attribute__((aligned(16)));
    Vec4A view[4]; /* towards the camera, to the side, up, and where it is */
    Vec4A scaled;
    Vec4A way;
    int color;
    int i, j;
    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    color = morphoray_glow_color;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    *(int *)&quad.uv[0][0] = 0;
    *(int *)&quad.uv[0][1] = 0;
    quad.color[3] = color;
    quad.color[2] = color;
    quad.color[1] = color;
    quad.color[0] = color;
    *(int *)&quad.uv[1][0] = 0;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    *(int *)&quad.uv[2][1] = 0;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    vec_scale_to_length(&way, &m->rot_row1, morphoray_glow_offset);
    FastVecAdd(&view[3], &morphoray_nodes[0], &way);
    FastVecSub(&way, g_debug_camera, &view[3]);
    vec_scale_to_length(&view[0], &way, 1.0f);
    FastVecCross(&view[1], &view[0], &g_hero.gravity_dir);
    vec_scale_to_length(&view[1], &view[1], -1.0f);
    FastVecCross(&view[2], &view[1], &view[0]);
    for (i = 3; i >= 0; i--) {
        FastVecScale(&scaled, &morphoray_quad_corners[3 - i], morphoray_glow_outer_size);
        transform_vector(&quad.corner[3 - i], &scaled, &view[0]);
    }
    draw_world_quad(&quad, 0, 0);
    *(int *)&quad.color[3] = -1;
    *(int *)&quad.color[2] = -1;
    *(int *)&quad.color[1] = -1;
    *(int *)&quad.color[0] = -1;
    for (j = 3; j >= 0; j--) {
        FastVecScale(&scaled, &morphoray_quad_corners[3 - j], morphoray_glow_inner_size);
        transform_vector(&quad.corner[3 - j], &scaled, &view[0]);
    }
    draw_world_quad(&quad, 0, 0);
}

/* Is a Doom Bot in something? `pos` is the place to look at, 0 the one where it is. The result, with the place it must
   go to, is in coll_hit_result. The ball for the test is bigger for the bots of the gold glove. */
int probe_moby_raised_sphere_collision(Moby *m, int flags, Vec4 *pos) {
    Vec4A center;
    float scale;
    float up;
    int hit;
    scale = IntToFloat(hero_globals_base[1]) * 0.5f + 1.0f;
    if (pos != 0) {
        qcopy(&center, pos);
    } else {
        qcopy(&center, &m->pos);
    }
    up = scale * 0.2f;
    center.z = center.z + up;
    hit = coll_sphere(scale * 0.1999f, &center, flags, m);
    if (hit != 0) {
        CollisionHit *result = &coll_hit_result;
        result->pushed.f[2] -= up;
    }
    return hit;
}

/* Puts how a Doom Bot walks now in Hero.bot_walk, for the functions that move it. */
void load_bot_walk(DoomBotVars *vars) {
    Hero *hero = &g_hero;
    hero->bot_walk.speed = vars->speed;
    hero->bot_walk.turn_velocity = vars->turn_velocity;
    hero->bot_walk.fall_speed = vars->fall_speed;
    hero->bot_walk.walk_timer = vars->walk_timer;
    hero->bot_walk.max_speed = vars->max_speed;
}

/* Takes it back from there. */
void store_bot_walk(DoomBotVars *vars) {
    Hero *hero = &g_hero;
    vars->speed = hero->bot_walk.speed;
    vars->turn_velocity = hero->bot_walk.turn_velocity;
    vars->fall_speed = hero->bot_walk.fall_speed;
    vars->walk_timer = hero->bot_walk.walk_timer;
    vars->max_speed = hero->bot_walk.max_speed;
}

/* Puts the hop of a Doom Bot in Hero.bot_hop, for the functions that move it. */
void load_bot_hop(DoomBotVars *vars) {
    Hero *hero = &g_hero;
    hero->bot_hop.rise_speed = vars->hop_rise_speed;
    hero->bot_hop.speed = vars->hop_speed;
    hero->bot_hop.yaw = vars->hop_yaw;
    hero->bot_hop.state = vars->hop_state;
    hero->bot_hop.turn_velocity = vars->turn_velocity;
    qcopy(&hero->bot_hop, &vars->goal);
}

/* Takes it back from there, but for the goal. */
void store_bot_hop(DoomBotVars *vars) {
    Hero *hero = &g_hero;
    vars->hop_rise_speed = hero->bot_hop.rise_speed;
    vars->hop_speed = hero->bot_hop.speed;
    vars->hop_yaw = hero->bot_hop.yaw;
    vars->hop_state = hero->bot_hop.state;
    vars->turn_velocity = hero->bot_hop.turn_velocity;
}

/* The ground that a Doom Bot does not walk on. */
#define CASES_OF_BAD_GROUND        \
    case GROUND_WATER:             \
    case GROUND_BURNING:           \
    case GROUND_QUICKSAND:         \
    case GROUND_SLIPPERY:          \
    case GROUND_DEADLY:            \
    case GROUND_SLIPPERY_NO_LEDGE: \
    case GROUND_SINK:

extern CollisionHit coll_hit_result_n __asm__("D_L00_00173F40") NOT_SDA;
#define HIT_MOBY_N ((Moby *)coll_hit_result_n.moby)

/* The height of the ground below `pos`, at most 5 metres down and 1 metre up; 0 when there is none, or when it is
   ground that a Doom Bot must not step on. A creature is also good to land on.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002b94d0.c, FUN_L00_002bec80. */
float probe_moby_landing_height(void *pos, Moby *m) {
    Vec4A bottom;
    Vec4A top;
    float z;
    float lowest;
    qcopy(&bottom, pos);
    qcopy(&top, pos);
    lowest = bottom.z - 5.0f;
    if (lowest < 0.1f)
        z = 0.1f;
    else
        z = lowest;
    bottom.z = z;
    top.z = z + 6.0f;
    if (coll_line(&top, &bottom, 6, m, 0) != 0) {
        Moby *hit = HIT_MOBY_N;
        if (hit != 0 && hit->pclass != 0 && hit->pclass->type == MOBY_TYPE_CREATURE) {
            return coll_hit_result_n.point.f[2];
        }
        switch (CollType()) {
            CASES_OF_BAD_GROUND
            return 0.0f;
        }
        return coll_hit_result_n.point.f[2];
    }
    return 0.0f;
}

/* The best target for a Doom Bot: the closest creature within 40 metres; one that is more than 3 metres higher counts
   as further away, and so does one behind a wall, which is left out without `behind_walls`. 0 when there is none, or
   the hero if they are more than 3 metres away: then the bot follows them.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/002b94d0.c, FUN_L00_002bed90. */
Moby *select_doom_bot_target(Moby *m, float *pos, float *rot, Moby *unused, int behind_walls) {
    Moby *other;
    Moby *best = 0;
    float target[4] __attribute__((aligned(16)));
    float best_score = 1000000000.0f;
    float distance, score, yaw_off, pitch_off, penalty;
    int test_walls = 1;
    int hidden;
    int i;
    (void)unused;
    for (i = 0; (other = active_mobies[i]) != 0; i++) {
        MobyClass *pclass = other->pclass;
        short type = pclass ? pclass->type : 0;
        if (type != MOBY_TYPE_CREATURE)
            continue;
        distance = fast_vec_dist(pos, &other->pos);
        if (distance > 40.0f)
            continue;
        /* (BUG, assumed: it stays off for all that follow.) */
        if (distance > 30.0f)
            test_walls = 0;
        qcopy(target, &other->pos);
        target[2] += 0.4f;
        yaw_off = FastDiffRots(rot[2], fast_atan2(target[0] - pos[0], target[1] - pos[1]));
        yaw_off *= yaw_off;
        pitch_off = FastDiffRots(rot[1], fast_atan2(distance, target[2] - pos[2]));
        pitch_off *= pitch_off;
        if (test_walls) {
            if (8.0f < absolute_float(other->pos.z - m->pos.z))
                hidden = 1;
            else
                hidden = coll_line_v(pos, target, 6, other, 0) != 0;
        } else {
            hidden = other->visible == 0;
        }
        if (behind_walls != 0 || !hidden) {
            penalty = 0.0f;
            score = fast_vec_dist(pos, target);
            if (other->pos.z - m->pos.z > 3.25f)
                score += 15.0f;
            if (hidden)
                penalty = 5.0f;
            {
                float total = score + penalty + pitch_off + yaw_off;
                if (total < best_score) {
                    best_score = total;
                    best = other;
                }
            }
        }
    }
    if (best == 0) {
        char *near_hero = (char *)hero_pos;
        if (vec_distance_xy(&m->pos, near_hero) > 3.2f)
            best = *(Moby **)(near_hero + 8192); /* KEPT: g_hero.moby */
    }
    return best;
}

/* The two ends of a line for a test: from `side` metres off the middle, `distance` metres on. */
#define PROBE_LINE(yaw)                 \
    qcopy(&from, pos);                  \
    from.f[1] += FastSin(yaw) * radius; \
    from.f[0] += FastCos(yaw) * radius; \
    from.f[2] += height;                \
    qcopy(&to, pos);                    \
    to.f[1] += FastSin(yaw) * range;    \
    to.f[0] += FastCos(yaw) * range;    \
    to.f[2] += height + height;

/* The same, but from one side of the bot; it goes the way `best`. */
#define PROBE_SIDE_LINE                 \
    qcopy(&from, pos);                  \
    from.f[1] += FastSin(yaw) * radius; \
    from.f[0] += FastCos(yaw) * radius; \
    from.f[2] += height * 0.125f;       \
    qcopy(&to, &from);                  \
    to.f[1] += FastSin(best) * range;   \
    to.f[0] += FastCos(best) * range;   \
    to.f[2] += 0.12f;

/* Can the Doom Bot attack this moby? */
#define IS_PREY(moby) \
    ((moby) == vars->target || ((moby) != 0 && (moby)->pclass != 0 && (moby)->pclass->type == MOBY_TYPE_CREATURE))

/* Which way a Doom Bot has to go to get to `goal`, or on the way `yaw` without a goal. It tries that way, and `count`
   ways in an arc of `arc` around `yaw`: the best is one that is free for `range` metres and has ground at its end, then
   the one that is free the longest. A way to a target is taken at once. Walls next to the way turn it aside, and it
   never turns around by more than 144 degrees at once. `clear` gets how far the way is free, 100 for a target.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/unclassified_002b94d0.c, FUN_L00_002bf050. */
/* Exact match: tools/ps2eeas_nops.py keeps the hazard nop after the label the branch lands on. */
f32 select_moby_heading_by_collision_probes(Moby *m, Vec4 *pos, f32 yaw, f32 arc, f32 count, f32 height, f32 range,
                                            f32 *goal, f32 *clear, f32 radius) {
    Vec4 from;
    Vec4 to;
    f32 step;
    s32 ways;
    s32 i;
    f32 best;
    f32 best_distance;
    f32 best_off;
    f32 wanted;
    f32 unused1;
    f32 unused2;
    f32 distance;
    f32 off;
    DoomBotVars *vars;
    Moby *unused3;

    step = arc / count;
    best = yaw;
    ways = truncate_float_to_s32(count);
    best_distance = 0.0f;
    vars = (DoomBotVars *)m->pvars;
    best_off = DEG(360);
    *clear = best_distance;
    if (goal != 0) {
        wanted = fast_atan2(goal[0] - m->pos.x, goal[1] - m->pos.y);
    } else {
        wanted = yaw;
    }
    arc *= 0.5f;
    FastAddRots(yaw, arc);
    arc = FastSubRots(yaw, arc); /* from here on the way to try */

    PROBE_LINE(wanted)
    if (coll_line_v(&from, &to, 4, m, 0) == 0) {
        if (probe_moby_landing_height(&to, m) != 0.0f) {
            best = wanted;
            best_distance = range;
            *clear = range;
        }
    } else {
        if (IS_PREY(g_coll_hit_moby)) {
            *clear = 100.0f;
            return wanted;
        }
        best = wanted;
        best_distance = fast_vec_dist(&from, &collision_hit_point);
        best_off = 0.0f;
        if (*clear < best_distance) {
            *clear = best_distance;
        }
    }

    for (i = 0; i < ways; i++) {
        PROBE_LINE(arc)
        if (coll_line_v(&from, &to, 4, m, 0) == 0) {
            if (probe_moby_landing_height(&to, m) != 0.0f) {
                off = FastDiffRots(arc, wanted);
                if (off < best_off || best_distance < range) {
                    best_off = off;
                    best = arc;
                    best_distance = range;
                    if (*clear < range) {
                        *clear = range;
                    }
                }
            }
        } else {
            if (IS_PREY(HIT_MOBY)) {
                *clear = 100.0f;
                return arc;
            }
            distance = fast_vec_dist(&from, &collision_hit_point);
            if (best_distance < distance) {
                best = arc;
                best_distance = distance;
                best_off = FastDiffRots(best, wanted);
                if (*clear < distance) {
                    *clear = distance;
                }
            } else if (distance == best_distance) {
                off = FastDiffRots(arc, wanted);
                if (off < best_off) {
                    best_off = off;
                    best = arc;
                    best_distance = distance;
                    if (*clear < distance) {
                        *clear = distance;
                    }
                }
            }
        }
        arc = FastAddRots(arc, step);
    }

    yaw = FastSubRots(best, DEG(90));
    PROBE_SIDE_LINE
    if (coll_line_v(&from, &to, 4, m, 0) != 0) {
        if (!IS_PREY(g_coll_hit_moby)) {
            distance = fast_vec_dist(&from, &collision_hit_point);
            best = FastAddRots(best, (range - distance) * DEG(180) / (range * 3.0f));
        }
    }
    yaw = FastAddRots(yaw, DEG(180));
    PROBE_SIDE_LINE
    if (coll_line_v(&from, &to, 4, m, 0) != 0) {
        if (!IS_PREY(g_coll_hit_moby)) {
            distance = fast_vec_dist(&from, &collision_hit_point);
            best = FastSubRots(best, (range - distance) * DEG(180) / (range * 3.0f));
        }
    }
    if (DEG(144) < FastDiffRots(best, m->rot.z)) {
        best = FastAddRots(m->rot.z, FastSubRots(best, m->rot.z) * 0.5f);
    }
    return best;
}

/* Goes from `from` to `to` in `count` steps and does nothing on the way: what is left of a function that drew the hop
   (assumed; its callers also give it the numbers for a particle). */
void accumulate_local_vector_steps(void *from, void *to, int count) {
    float step[4];
    float pos[4];
    int i;
    FastVecSub(step, to, from);
    FastVecScale(step, step, 1.0f / IntToFloat(count));
    qcopy(pos, from);
    for (i = 0; i < count; i++) {
        FastVecAdd(pos, pos, step);
    }
}

extern float jump_speed_4318_v(void *, void *, float, float, void *) __asm__("func_L00_0025BC48");

/* Starts a hop to `goal`. The further away and the less high the goal, the faster it goes, up to max_speed; it goes up
   by at most 7 metres per second.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002b94d0.c, FUN_L00_002bf8b0. */
void initialize_moby_hop_trajectory(Moby *m, MobyHop *hop, void *goal) {
    float distance, speed, rise, max_rise;
    *(int *)&hop->turn_velocity = 0;
    qcopy(&hop->target, goal);
    distance = vec_distance_xy(&m->pos, &hop->target);
    distance = distance * distance;
    speed = hop->gravity * 35.0f * hop->max_speed / (absolute_float(hop->target.f[2] - m->pos.z) + 1.0f) *
            (distance + 0.25f);
    hop->speed = speed;
    if (hop->max_speed < speed)
        hop->speed = hop->max_speed;
    hop->yaw = fast_atan2(hop->target.f[0] - m->pos.x, hop->target.f[1] - m->pos.y);
    rise = get_jump_rise_speed(&m->pos, &hop->target, 0, hop->speed, -hop->gravity);
    max_rise = g_frame_time * 7.0f;
    hop->rise_speed = rise;
    if (max_rise < rise)
        hop->rise_speed = max_rise;
    hop->state = HOP_CROUCHES;
    hop->speed = hop->speed * (rise / hop->rise_speed);
}

extern float calculate_triangular_corrected_scalar_v(void *, void *, int *, float) __asm__("func_L00_0025A4A0");
extern void accumulate_local_vector_steps_v(void *, void *, int, int, int, int, float,
                                            int) __asm__("func_L00_002C0B18");

/* `metres` for a Doom Bot of the normal size. */
#define BOT_SIZE(metres) (m->scale * (metres) / m->pclass->scale)

/* This hop does not work: try one half as far, unless that is less than half a metre. */
#define TRY_SHORTER_HOP                                     \
    {                                                       \
        if (may_halve) {                                    \
            return try_start_moby_hop(m, vars, halfway, 1); \
        }                                                   \
        return 0;                                           \
    }

/* Starts a hop of a Doom Bot towards `goal`, at most 5.2 metres far, if there is good ground to land on, not too high
   or too steep, and nothing in the way. With `test_line` there must be something between the two places, or it can just
   walk (assumed). When it does not work, it tries half the distance. 1 if it hops. */
int try_start_moby_hop(Moby *m, DoomBotVars *vars, void *goal, int test_line) {
    float way[4];
    float land[4];
    float from[4];
    float to[4];
    float halfway[4];
    float middle[4];
    float velocity[4];
    int may_halve;
    float length;
    float flat;

    may_halve = 1;
    FastVecSub(way, goal, &m->pos);
    clamp_vec_length_xy(BOT_SIZE(5.2f), way, way);
    FastVecAdd(land, &m->pos, way);
    FastVecScale(halfway, way, 0.5f);
    length = vector_length_xy(halfway);
    FastVecAdd(halfway, &m->pos, halfway);
    if (!(0.5f < length)) {
        may_halve = 0;
    }
    land[2] = probe_moby_landing_height(land, m);
    way[2] = land[2] - m->pos.z;
    if (land[2] == 0.0f)
        TRY_SHORTER_HOP
    if (BOT_SIZE(3.0f) < way[2])
        TRY_SHORTER_HOP
    qcopy(middle, &coll_hit_normal);
    vec_scale_to_length(middle, middle, 1.0f);
    flat = absolute_float(middle[0]);
    flat = flat + absolute_float(middle[1]);
    if (absolute_float(middle[2]) < flat)
        TRY_SHORTER_HOP
    land[2] = land[2] + BOT_SIZE(0.025f);
    if (probe_moby_raised_sphere_collision(m, 6, (Vec4 *)land))
        TRY_SHORTER_HOP
    land[2] = land[2] - BOT_SIZE(0.025f);
    qcopy_nc(from, &m->pos);
    from[2] = from[2] + BOT_SIZE(0.2f);
    qcopy_nc(to, land);
    to[2] = to[2] + BOT_SIZE(0.2f);
    if (test_line) {
        if (coll_line_v(from, to, 6, m, 0) == 0)
            TRY_SHORTER_HOP
    }
    load_bot_hop(vars);
    initialize_moby_hop_trajectory(m, &g_hero.bot_hop, land);
    store_bot_hop(vars);
    FastVecScale(middle, way, 0.5f);
    FastVecAdd(middle, middle, &m->pos);
    qzero(velocity);
    velocity[2] = vars->hop_rise_speed;
    middle[2] =
        calculate_triangular_corrected_scalar_v(&m->pos, velocity, 0, ((Hero *)VIA_BASE(g_hero))->bot_hop.gravity);
    accumulate_local_vector_steps_v(from, middle, 10, 0, 32, 32, 40000.0f, 60);
    accumulate_local_vector_steps_v(to, middle, 10, 0, 32, 32, 40000.0f, 60);
    if (coll_line_v(from, middle, 6, m, 0) != 0 && g_coll_hit_moby != vars->target)
        TRY_SHORTER_HOP
    if (coll_line_v(middle, to, 6, m, 0) != 0 && g_coll_hit_moby != vars->target)
        TRY_SHORTER_HOP
    m->command = 13;
    return 1;
}

/* Makes a Doom Bot at `pos` that is thrown with `velocity`, 0 if there is no room. It starts small and grows. */
Moby *spawn_doom_bot(Moby *owner, void *pos, void *velocity) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_DOOM_BOT);
    if (m != 0) {
        DoomBotVars *vars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        vars = (DoomBotVars *)m->pvars;
        m->state = DOOM_BOT_STARTS;
        m->command = 0;
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->owner = owner;
        moby_build_matrix(m);
        copy_hero_light(m);
        m->scale = m->pclass->scale * 0.1f;
    }
    return m;
}

/* The next state of a Doom Bot: it explodes when it stands on ground that is bad for it, or on a creature; else it
   keeps its state. */
int compute_moby_state_from_vertical_probe(Moby *m) {
    Vec4f bottom, top;
    int state;

    state = m->state;
    qcopy(&bottom, &m->pos);
    qcopy(&top, &m->pos);
    bottom.z -= 0.3f;
    top.z += 1.0f;
    if (coll_line(&top, &bottom, 6, m, 0) != 0) {
        Moby *hit = g_coll_hit_moby;
        if (hit != 0) {
            MobyClass *pclass = hit->pclass;
            if (pclass != 0) {
                if (pclass->type == MOBY_TYPE_CREATURE) {
                    state = DOOM_BOT_EXPLODES;
                    goto end;
                }
            }
        }
        switch (CollType()) {
            CASES_OF_BAD_GROUND
            state = DOOM_BOT_EXPLODES;
            break;
        }
    }
end:
    return state;
}
