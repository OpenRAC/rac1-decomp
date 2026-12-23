/* Veldin (return), level 18: what the Deplanetizer looks like in the scenes, the mobys that hang on the pieces of the
   arenas, and the gadgebots that Drek throws.

   1563 the effects of the scenes, one moby for all       scene_effects_update
   1568 a part of the gun, turned over in scene 3         deplanetizer_gun_part_update
   1584 a link to an arena piece, with a moby 1892        arena_link_update
   1799 a trail behind an actor of the scenes             cutscene_joint_trail_update
   1906 a gadgebot (MOBY_CLASS_GADGEBOT_1906)             gadgebot_1906_update

   Drek's robot (drek_boss_fight.c) starts the scenes, tells the links when their piece breaks, and throws the
   gadgebots; all of these wait for it. */
#include "common.h"
#include "include_asm.h"
#include "enums/hero_state.h"
#include "enums/game_mode.h"
#include "enums/moby_class.h"
#include "structs/camera.h"
#include "structs/color_fade.h"
#include "structs/cutscene.h"
#include "structs/gs_packet.h"
#include "structs/hero.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"
#include "structs/world_quad.h"
#include "pvars/morphoray.h"
#include "asm_functions/executable.h"
#include "asm_functions/level_18.h"
#include "asm_functions/shared_levels.h"
#include "data/level_18.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "overlays/l18_veldin2/bone_glow_quads.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/walloper_and_beam_effects.h"

extern int truncate_float_to_s32(float);

extern Hero g_hero;
extern CameraSystem l18_camera;
extern CutsceneState veldin2_cutscene_state;
extern float frame_scale MACRO_ADDR;
extern float g_frame_time MACRO_ADDR; /* seconds in a frame */
extern float g_frame_time_sq MACRO_ADDR;
extern float veldin2_zero_vec[] MACRO_ADDR;
extern int veldin2_frame_count MACRO_ADDR;
extern int veldin2_game_mode MACRO_ADDR; /* GAME_MODE_CUTSCENE while a scene plays */
extern Moby *veldin2_updated_mobys MACRO_ADDR;
extern Moby *veldin2_mobys MACRO_ADDR;
extern unsigned short *veldin2_moby_groups[]; /* numbers of mobys; the last one has bit 15 set */
extern LevelPath *veldin2_paths[];
#define GROUP_MOBY(entry) ((entry) & 0x7FFF)
#define LAST_POINT(path) ((path)->points[(path)->count - 1])

/* Classes that enums/moby_class.h does not have. The names say what they do in the code. */
#define LINK_CLASS MOBY_CLASS_ARENA_LINK
#define LINK_CHILD_CLASS MOBY_CLASS_BROKEN_ARENA_LINK

/* The scenes of the level (CutsceneState.scene), as in drek_boss_fight.c */
enum BossScene {
    SCENE_GIANT_CLANK = 0,
    SCENE_AFTER_GIANT_CLANK = 1,
    SCENE_THIRD_ARENA = 2,
    SCENE_BEATEN = 3,
    SCENE_LAST_SLAM = 4,
    SCENE_END = 5,
    SCENE_TIME_IS_OVER = 7
};

/* ---- What the scenes show (moby 1563) ---- */

/* Three effects of the shot: a glow in the mouth of the gun, then the beam that gets longer, then a flash in front of
   the camera. Each has a time in ticks since the start of the scene; those of the last slam are set at the start of
   the level, and those of the scene where the time is over when that one begins. */
extern int deplanetizer_glow_start_tick SDATA(deplanetizer_glow_start_tick); /* 60 */
extern int deplanetizer_glow_end_tick SDATA(deplanetizer_glow_end_tick); /* 200 */
extern int deplanetizer_beam_start_tick SDATA(deplanetizer_beam_start_tick); /* 190 */
extern int deplanetizer_beam_end_tick SDATA(deplanetizer_beam_end_tick); /* 365 */
extern int deplanetizer_flash_start_tick SDATA(deplanetizer_flash_start_tick); /* 355: the flash */
extern int deplanetizer_flash_full_tick SDATA(deplanetizer_flash_full_tick); /* 365 */
extern int deplanetizer_flash_end_tick SDATA(deplanetizer_flash_end_tick); /* 380 */
/* The same for SCENE_TIME_IS_OVER. */
extern int deplanetizer_time_over_glow_start_tick SDATA(deplanetizer_time_over_glow_start_tick); /* 10 */
extern int deplanetizer_time_over_glow_end_tick SDATA(deplanetizer_time_over_glow_end_tick); /* 100 */
extern int deplanetizer_time_over_beam_start_tick SDATA(deplanetizer_time_over_beam_start_tick); /* 70 */
extern int deplanetizer_time_over_beam_end_tick SDATA(deplanetizer_time_over_beam_end_tick); /* 100 */
extern int deplanetizer_time_over_flash_start_tick SDATA(deplanetizer_time_over_flash_start_tick); /* 80 */
extern int deplanetizer_time_over_flash_full_tick SDATA(deplanetizer_time_over_flash_full_tick); /* 90 */

/* What scene_effects_update works out for the drawing functions. */
extern Moby *l18_deplanetizer_glow_moby MACRO_ADDR; /* the first part of the gun */
extern int deplanetizer_glow_quad_alpha MACRO_ADDR; /* 0 to 255 */
extern float deplanetizer_beam_length MACRO_ADDR; /* the length of the beam, metres */
extern float deplanetizer_flash_size MACRO_ADDR; /* half the size of the flash, metres */
extern float deplanetizer_flash_start_size SDATA(deplanetizer_flash_start_size); /* 0.1 */
extern float deplanetizer_flash_full_size SDATA(deplanetizer_flash_full_size); /* 2 */

/* The sizes of the trails of actors 3 to 7 in SCENE_LAST_SLAM */
typedef struct TrailSizes {
    float of_actor[5];
} TrailSizes;
extern TrailSizes l18_deplanetizer_object_trail_base_radii;

/* The trail of an actor in SCENE_END */
extern float deplanetizer_trail_prev_tip_a[] MACRO_ADDR; /* the two ends a frame ago */
extern float deplanetizer_trail_prev_tip_b[] MACRO_ADDR;
extern float deplanetizer_joint_trail_base_size_gp SDATA(deplanetizer_joint_trail_base_size_gp);

/* The beam of the Morph-o-Ray, which one actor of SCENE_AFTER_GIANT_CLANK fires */
extern float l18_morphoray_range MACRO_ADDR;
extern int l18_morphoray_rail_a_color MACRO_ADDR;
extern int l18_morphoray_rail_b_color MACRO_ADDR;

/* The ring of sparks in SCENE_BEATEN */
#define BURST_SPARKS 32
extern float deplanetizer_burst_local_spawn_offset_x_gp[4]
    SDATA(deplanetizer_burst_local_spawn_offset_x_gp); /* where: 10 m ahead of the camera, 0.6 m up */
extern float deplanetizer_burst_velocity_scale_gp SDATA(deplanetizer_burst_velocity_scale_gp);
extern float deplanetizer_burst_particle_size_gp SDATA(deplanetizer_burst_particle_size_gp);

/* The high half of Particle.draw_range: drawn up to 4 * 32 units away. */
#define GLOW_DRAW_FAR 64

extern void spawn_deplanetizer_gun_trail_effects(void *near_pos, void *far_pos, void *velocity, float near_size,
                                                 float far_size);
extern void draw_deplanetizer_flash(void);
extern void draw_deplanetizer_glow(Moby *gun);
extern void draw_deplanetizer_beam(Moby *gun);

#define SCENE_FRAME veldin2_cutscene_state.frame
#define ACTOR(n) veldin2_cutscene_state.mobys[n]

/* The first part of the gun in the list of mobys. */
#define FIND_GUN()                                                             \
    {                                                                          \
        Moby *found;                                                           \
        for (found = veldin2_updated_mobys; found != 0; found = found->next) { \
            if (found->oclass == MOBY_CLASS_DEPLANETIZER_GUN_PART_1435) {      \
                l18_deplanetizer_glow_moby = found;                            \
                break;                                                         \
            }                                                                  \
        }                                                                      \
    }

/* An explosion on an actor, in the tick `tick` of the scene. */
#define ACTOR_EXPLODES(tick, number)                                                                                  \
    if (SCENE_FRAME == scale_ticks(tick)) {                                                                           \
        Moby *actor = ACTOR(number);                                                                                  \
        if (actor != 0) {                                                                                             \
            float pos[4];                                                                                             \
            float up[4];                                                                                              \
            moby_point_position(actor, 0, pos);                                                                       \
            clear_vector(up);                                                                                         \
            up[2] = 1.0f;                                                                                             \
            spawn_explosion(actor, up, pos, 0.0f, 0.0f, 50, 25, 25, 8.0f, 4.0f, 9.0f, 1.0f, -1, 30.0f, 0, 15, -1, 0); \
        }                                                                                                             \
    }

/* A frame of the moby that makes the effects of all scenes, by the number of the scene and its frame. The actors
   (CutsceneState.mobys) come from the data of the scene.
     SCENE_GIANT_CLANK, SCENE_THIRD_ARENA, SCENE_BEATEN  two glows on actor 2
     SCENE_AFTER_GIANT_CLANK    two glows on actor 3; for a second, actor 4 fires a beam as that of the Morph-o-Ray
     SCENE_BEATEN               a ring of sparks at tick 586, which ends the glows
     SCENE_LAST_SLAM            the shot of the gun; from tick 500 five actors fly with trails, and four explode
     SCENE_END                  a trail of the two ends of actor 2
     SCENE_TIME_IS_OVER         the shot of the gun, faster */
void scene_effects_update(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            deplanetizer_flash_start_tick = 355;
            deplanetizer_glow_start_tick = 60;
            deplanetizer_glow_end_tick = 200;
            deplanetizer_beam_start_tick = 190;
            deplanetizer_flash_full_tick = 365;
            deplanetizer_beam_end_tick = 365;
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (veldin2_game_mode != GAME_MODE_CUTSCENE)
                break;
            if (veldin2_cutscene_state.scene == SCENE_LAST_SLAM) {
                if (SCENE_FRAME == 1) {
                    FIND_GUN()
                }
                if (SCENE_FRAME >= scale_ticks(500) && SCENE_FRAME <= scale_ticks(860)) {
                    union { /* KEPT: retail has more room for it than the five sizes need */
                        TrailSizes sizes;
                        float room[8];
                    } trail;
                    float pos[4];
                    int i;
                    trail.sizes = l18_deplanetizer_object_trail_base_radii;
                    for (i = 3; i < 8; i++) {
                        float size;
                        if (ACTOR(i) == 0)
                            continue;
                        moby_point_position(ACTOR(i), 0, pos);
                        size = trail.sizes.of_actor[i - 3];
                        if (i == 3 && SCENE_FRAME >= scale_ticks(645) && SCENE_FRAME <= scale_ticks(736))
                            continue;
                        if (i == 5 && SCENE_FRAME >= scale_ticks(645) && SCENE_FRAME <= scale_ticks(730))
                            size = 300000.0f;
                        spawn_engine_flame(pos, pos, veldin2_zero_vec, size, size * 0.4f);
                    }
                }
                ACTOR_EXPLODES(706, 7)
                ACTOR_EXPLODES(710, 4)
                ACTOR_EXPLODES(720, 6)
                ACTOR_EXPLODES(730, 5)
                if (SCENE_FRAME == scale_ticks(748)) {
                    float pos[4];
                    float up[4];
                    *(VecQuad *)pos = 0;
                    pos[0] = 634.556f;
                    pos[1] = 454.163f;
                    pos[2] = 102.999f;
                    pos[3] = 1.0f;
                    clear_vector(up);
                    up[2] = 1.0f;
                    spawn_explosion(moby, up, pos, 0.0f, 0.0f, 300, 200, 200, 12.0f, 6.0f, 9.0f, 1.0f, -1, 60.0f, 0, 60,
                                    -1, 0);
                }
                if (SCENE_FRAME >= scale_ticks(deplanetizer_glow_start_tick) &&
                    SCENE_FRAME < scale_ticks(deplanetizer_glow_end_tick)) {
                    float part = IntToFloat(SCENE_FRAME - scale_ticks(deplanetizer_glow_start_tick));
                    part = part / IntToFloat(scale_ticks(deplanetizer_glow_end_tick - deplanetizer_glow_start_tick));
                    deplanetizer_glow_quad_alpha = truncate_float_to_s32(part * 255.0f);
                    AddDrawCallback(draw_deplanetizer_glow, l18_deplanetizer_glow_moby);
                }
                if (SCENE_FRAME >= scale_ticks(deplanetizer_beam_start_tick) &&
                    SCENE_FRAME < scale_ticks(deplanetizer_beam_end_tick)) {
                    float part = IntToFloat(SCENE_FRAME - scale_ticks(deplanetizer_beam_start_tick));
                    part = part / IntToFloat(scale_ticks(deplanetizer_beam_end_tick - deplanetizer_beam_start_tick));
                    deplanetizer_beam_length = part * 200.0f + 0.25f;
                    AddDrawCallback(draw_deplanetizer_beam, l18_deplanetizer_glow_moby);
                }
                if (SCENE_FRAME >= scale_ticks(deplanetizer_flash_start_tick) &&
                    SCENE_FRAME < scale_ticks(deplanetizer_flash_end_tick)) {
                    AddDrawCallback(draw_deplanetizer_flash, ACTOR(0));
                    if (SCENE_FRAME >= scale_ticks(deplanetizer_flash_full_tick)) {
                        deplanetizer_flash_size = 10.0f;
                    } else {
                        float part = IntToFloat(SCENE_FRAME - scale_ticks(deplanetizer_flash_start_tick));
                        part = part /
                               IntToFloat(scale_ticks(deplanetizer_flash_full_tick - deplanetizer_flash_start_tick));
                        deplanetizer_flash_size = deplanetizer_flash_start_size +
                                                  (deplanetizer_flash_full_size - deplanetizer_flash_start_size) * part;
                    }
                }
            }
            {
                float near_pos[4];
                float far_pos[4];
                float dir[4];
                if (veldin2_cutscene_state.scene == SCENE_TIME_IS_OVER) {
                    if (SCENE_FRAME == 1) {
                        deplanetizer_glow_start_tick = deplanetizer_time_over_glow_start_tick;
                        deplanetizer_glow_end_tick = deplanetizer_time_over_glow_end_tick;
                        deplanetizer_beam_start_tick = deplanetizer_time_over_beam_start_tick;
                        deplanetizer_beam_end_tick = deplanetizer_time_over_beam_end_tick;
                        deplanetizer_flash_start_tick = deplanetizer_time_over_flash_start_tick;
                        deplanetizer_flash_full_tick = deplanetizer_time_over_flash_full_tick;
                        FIND_GUN()
                    }
                    /* BUG: the parts are worked out in frames as if they were ticks. That is the same at 60 frames per
                       second. At 50, where a time in ticks is five sixths as many frames, each part starts below 0 and
                       ends too soon. The beam starts at -80 m, the wrong way from the mouth, and gets to 80 m, not 200.
                       The alpha of the glow is below 0 for two frames, which shows as nearly full, and gets to 204, not
                       255. The flash starts with a size of -2.4 and is full in frame 90, not 75. */
                    if (SCENE_FRAME >= scale_ticks(deplanetizer_glow_start_tick) &&
                        SCENE_FRAME < scale_ticks(deplanetizer_glow_end_tick)) {
                        float part = IntToFloat(SCENE_FRAME - deplanetizer_glow_start_tick);
                        part = part / IntToFloat(deplanetizer_glow_end_tick - deplanetizer_glow_start_tick);
                        deplanetizer_glow_quad_alpha = truncate_float_to_s32(part * 255.0f);
                        AddDrawCallback(draw_deplanetizer_glow, l18_deplanetizer_glow_moby);
                    }
                    if (SCENE_FRAME >= scale_ticks(deplanetizer_beam_start_tick) &&
                        SCENE_FRAME < scale_ticks(deplanetizer_beam_end_tick)) {
                        float part = IntToFloat(SCENE_FRAME - deplanetizer_beam_start_tick);
                        part = part / IntToFloat(deplanetizer_beam_end_tick - deplanetizer_beam_start_tick);
                        deplanetizer_beam_length = part * 200.0f + 0.25f;
                        AddDrawCallback(draw_deplanetizer_beam, l18_deplanetizer_glow_moby);
                    }
                    if (SCENE_FRAME >= scale_ticks(deplanetizer_flash_start_tick) &&
                        SCENE_FRAME < scale_ticks(deplanetizer_flash_end_tick)) {
                        AddDrawCallback(draw_deplanetizer_flash, ACTOR(0));
                        if (SCENE_FRAME >= deplanetizer_flash_full_tick) {
                            deplanetizer_flash_size = 10.0f;
                        } else {
                            float part = IntToFloat(SCENE_FRAME - deplanetizer_flash_start_tick);
                            part = part / IntToFloat(deplanetizer_flash_full_tick - deplanetizer_flash_start_tick);
                            deplanetizer_flash_size =
                                deplanetizer_flash_start_size +
                                (deplanetizer_flash_full_size - deplanetizer_flash_start_size) * part;
                        }
                    }
                }
                if (veldin2_cutscene_state.scene == SCENE_AFTER_GIANT_CLANK && ACTOR(3) != 0) {
                    AddDrawCallback(draw_drek_seat_lamps, ACTOR(3));
                }
                if (veldin2_cutscene_state.scene == SCENE_END && SCENE_FRAME >= scale_ticks(138) &&
                    SCENE_FRAME <= scale_ticks(264)) {
                    Moby *actor = ACTOR(2);
                    if (actor != 0) {
                        if (SCENE_FRAME > scale_ticks(140)) {
                            float near_step[4];
                            float far_step[4];
                            int i;
                            moby_point_position(actor, 0, near_pos);
                            moby_point_position(actor, 2, far_pos);
                            /* twelve steps from where the ends were */
                            for (i = 0; i < 12; i++) {
                                float part = IntToFloat(i) / 12.0f;
                                lerp_vector(near_step, near_pos, deplanetizer_trail_prev_tip_a, part);
                                lerp_vector(far_step, far_pos, deplanetizer_trail_prev_tip_b, part);
                                spawn_deplanetizer_gun_trail_effects(near_step, near_step, veldin2_zero_vec,
                                                                     deplanetizer_joint_trail_base_size_gp,
                                                                     deplanetizer_joint_trail_base_size_gp * 0.4f);
                                spawn_deplanetizer_gun_trail_effects(far_step, far_step, veldin2_zero_vec,
                                                                     deplanetizer_joint_trail_base_size_gp,
                                                                     deplanetizer_joint_trail_base_size_gp * 0.4f);
                            }
                            qcopy(deplanetizer_trail_prev_tip_a, near_pos);
                            qcopy(deplanetizer_trail_prev_tip_b, far_pos);
                        } else {
                            moby_point_position(actor, 0, deplanetizer_trail_prev_tip_a);
                            moby_point_position(actor, 2, deplanetizer_trail_prev_tip_b);
                        }
                    }
                }
                if (veldin2_cutscene_state.scene == SCENE_AFTER_GIANT_CLANK && SCENE_FRAME >= scale_ticks(446) &&
                    SCENE_FRAME < scale_ticks(502)) {
                    Moby *actor = ACTOR(4);
                    if (actor != 0) {
                        MorphorayVars *beam = (MorphorayVars *)moby->pvars;
                        float length;
                        int color_a; /* KEPT: both set before the calls */
                        int color_b;
                        beam->target = 0;
                        moby_point_position(actor, 3, near_pos);
                        moby_point_position(actor, 10, far_pos);
                        FastVecSub(dir, far_pos, near_pos);
                        vec_scale_to_length(&moby->rot_row1, dir, 1.0f);
                        qcopy(&beam->start, far_pos);
                        color_a = 0x207F7F;
                        color_b = 0x7F7F20;
                        beam->yaw = fast_atan2(moby->rot_row1.x, moby->rot_row1.y);
                        beam->pitch = fast_atan2(vector_length_xy(&moby->rot_row1), moby->rot_row1.z);
                        length = l18_morphoray_range;
                        l18_morphoray_range = 24.0f;
                        update_morphoray_beam(moby);
                        l18_morphoray_range = length;
                        l18_morphoray_rail_a_color = color_a;
                        l18_morphoray_rail_b_color = color_b;
                    }
                }
                if (veldin2_cutscene_state.scene == SCENE_THIRD_ARENA ||
                    veldin2_cutscene_state.scene == SCENE_GIANT_CLANK ||
                    (veldin2_cutscene_state.scene == SCENE_BEATEN && SCENE_FRAME < scale_ticks(586))) {
                    if (ACTOR(2) != 0) {
                        AddDrawCallback(draw_drek_seat_lamps, ACTOR(2));
                    }
                }
                if (veldin2_cutscene_state.scene == SCENE_BEATEN && SCENE_FRAME == scale_ticks(586)) {
                    int i;
                    transform_vector_by_basis(near_pos, deplanetizer_burst_local_spawn_offset_x_gp, l18_camera.matrix);
                    FastVecAdd(near_pos, near_pos, &l18_camera.pos);
                    qcopy(far_pos, &l18_camera.matrix[1]);
                    for (i = 0; i < BURST_SPARKS; i++) {
                        int spin;
                        Particle *spark;
                        rotate_vector_around_axis(dir, far_pos, l18_camera.matrix, IntToFloat(i) * DEG(11.25));
                        vec_scale_to_length(dir, dir, deplanetizer_burst_velocity_scale_gp * frame_scale);
                        spin = random_integer_below(16);
                        spark = spawn_drifting_glow_particle(near_pos, 0.0f, 1.0f, 1.01f,
                                                             random_integer_below(2) ? -spin : spin, dir,
                                                             deplanetizer_burst_particle_size_gp, 0x7F7F7F7F);
                        if (spark != 0) {
                            DriftingGlowData *glow = (DriftingGlowData *)spark->data;
                            spark->timer = scale_ticks(60);
                            *(s8 *)&spark->draw_range = truncate_float_to_s32(4.0f) + GLOW_DRAW_FAR;
                            glow->state = GLOW_FADES_OUT_FROM_MAX;
                            glow->max_alpha = 127;
                            glow->max_timer = spark->timer;
                        }
                    }
                }
            }
            break;
    }
}

/* All pictures of the shot are the whole of effect texture 11. */
#define GLOW_TEXTURE 11
#define FULL_TEXTURE(quad) \
    quad.uv[0][0] = 1.0f;  \
    quad.uv[0][1] = 1.0f;  \
    quad.uv[1][0] = 0.0f;  \
    quad.uv[1][1] = 1.0f;  \
    quad.uv[2][0] = 1.0f;  \
    quad.uv[2][1] = 0.0f;  \
    quad.uv[3][0] = 0.0f;  \
    quad.uv[3][1] = 0.0f;
#define ALL_CORNERS(quad, colour) \
    quad.color[3] = colour;       \
    quad.color[2] = colour;       \
    quad.color[1] = colour;       \
    quad.color[0] = colour;

/* How the flash is turned and where, from the camera. */
extern float deplanetizer_flash_cam_offset_x MACRO_ADDR;
/* KEPT: volatile: retail writes these two in the order of the code. */
extern volatile float deplanetizer_flash_cam_offset_y MACRO_ADDR;
extern volatile float deplanetizer_flash_cam_offset_z MACRO_ADDR;
/* The other versions have it at an address of their own that the tools cannot find. */
#if defined(VERSION_US)
extern float deplanetizer_flash_cam_offset_w __asm__("D_U_L18_0016255C") MACRO_ADDR;
#elif defined(VERSION_PAL_V1)
extern float deplanetizer_flash_cam_offset_w __asm__("D_E1_L18_001624DC") MACRO_ADDR;
#elif defined(VERSION_JP)
extern float deplanetizer_flash_cam_offset_w __asm__("D_J_L18_001625DC") MACRO_ADDR;
#else
extern float deplanetizer_flash_cam_offset_w MACRO_ADDR;
#endif
extern int deplanetizer_flash_outer_color SDATA(deplanetizer_flash_outer_color);
extern int deplanetizer_flash_inner_color SDATA(deplanetizer_flash_inner_color);
extern float veldin2_deplanetizer_quad_corners[4][4];

/* Draws the flash in front of the camera: three pictures over each other, a metre ahead and a little up (down when the
   time is over). Together they fill the screen when the size is 10. */
void draw_deplanetizer_flash(void) {
    WorldQuad quad;
    float to_level[4][4];
    float up[4];
    int i;
    int color;
    float height;

    if (SCENE_FRAME == scale_ticks(deplanetizer_flash_start_tick + 1)) {
        deplanetizer_flash_cam_offset_x = 1.0f;
        deplanetizer_flash_cam_offset_y = 0.0f;
        if (veldin2_cutscene_state.scene == SCENE_TIME_IS_OVER) {
            height = -0.15f;
        } else {
            height = 0.15f;
        }
        deplanetizer_flash_cam_offset_z = height;
        deplanetizer_flash_cam_offset_w = 1.0f;
    }
    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    quad.tex1 = 0xFF9000000260;
    quad.alpha = 0x8000000000 | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    transform_vector_by_basis(to_level[3], &deplanetizer_flash_cam_offset_x, l18_camera.matrix);
    FastVecAdd(to_level[3], to_level[3], &l18_camera.pos);
    FastVecSub(to_level[0], to_level[3], &l18_camera.pos);
    vec_scale_to_length(to_level[0], to_level[0], 1.0f);
    *(VecQuad *)up = 0;
    up[2] = 1.0f;
    up[3] = 1.0f;
    FastVecCross(to_level[1], to_level[0], up);
    vec_scale_to_length(to_level[1], to_level[1], 1.0f);
    FastVecCross(to_level[2], to_level[1], to_level[0]);
    FULL_TEXTURE(quad)
    color = deplanetizer_flash_outer_color;
    ALL_CORNERS(quad, color)
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_flash_size);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
    color = deplanetizer_flash_inner_color;
    ALL_CORNERS(quad, color)
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_flash_size * 0.75f);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_flash_size * 0.5f);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
}

/* The mouth of the gun, from the middle of the gun. */
extern float deplanetizer_glow_local_offset_x MACRO_ADDR;
extern float deplanetizer_glow_local_offset_y MACRO_ADDR;
extern float deplanetizer_glow_local_offset_z MACRO_ADDR;
extern float deplanetizer_glow_local_offset_w MACRO_ADDR;
extern int deplanetizer_glow_tint_a SDATA(deplanetizer_glow_tint_a); /* white */
extern int deplanetizer_glow_tint_b SDATA(deplanetizer_glow_tint_b); /* orange */
extern float deplanetizer_glow_quad_a_scale SDATA(deplanetizer_glow_quad_a_scale); /* 4 */
extern float deplanetizer_glow_quad_b_scale SDATA(deplanetizer_glow_quad_b_scale); /* 7 */

/* Draws the glow in the mouth of the gun, turned to the camera: a white one of 8 m and an orange one of 14 m. In the
   second frame of the effect it also works out where the mouth is, 45 m below the gun (above it when
   that is turned over), for the beam as well.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/vendor/002f88e8.c, FUN_L18_002f9c20. */
void draw_deplanetizer_glow(Moby *gun) {
    WorldQuad quad;
    float to_level[4][4];
    float up[4];
    int white;
    int orange;
    int i;
    if (SCENE_FRAME == scale_ticks(deplanetizer_glow_start_tick + 1)) {
        deplanetizer_glow_local_offset_z = -45.0f;
        deplanetizer_glow_local_offset_w = 1.0f;
        deplanetizer_glow_local_offset_x = 0;
        deplanetizer_glow_local_offset_y = 0;
    }
    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    quad.tex1 = 0xFF9000000260;
    quad.alpha = 0x8000000000 | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    transform_vector_by_basis(to_level[3], &deplanetizer_glow_local_offset_x, &gun->rot_row0);
    FastVecAdd(to_level[3], to_level[3], &gun->pos);
    FastVecSub(to_level[0], to_level[3], &l18_camera.pos);
    vec_scale_to_length(to_level[0], to_level[0], 1.0f);
    *(VecQuad *)up = 0;
    up[2] = 1.0f;
    up[3] = 1.0f;
    FastVecCross(to_level[1], to_level[0], up);
    vec_scale_to_length(to_level[1], to_level[1], 1.0f);
    FastVecCross(to_level[2], to_level[1], to_level[0]);
    white = deplanetizer_glow_tint_a | (deplanetizer_glow_quad_alpha << 24);
    FULL_TEXTURE(quad)
    ALL_CORNERS(quad, white)
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_glow_quad_a_scale);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
    orange = deplanetizer_glow_tint_b | (deplanetizer_glow_quad_alpha << 24);
    ALL_CORNERS(quad, orange)
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_glow_quad_b_scale);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
}

/* The beam: a white middle and two orange ones, each wider than the last */
extern float deplanetizer_beam_inner_half_width
    SDATA(deplanetizer_beam_inner_half_width); /* 2: half of its width, metres */
extern float deplanetizer_beam_middle_half_width SDATA(deplanetizer_beam_middle_half_width); /* 2.5 */
extern float deplanetizer_beam_outer_half_width SDATA(deplanetizer_beam_outer_half_width); /* 3 */
/* The other versions have it at an address of their own that the tools cannot find. */
#if defined(VERSION_US)
extern float deplanetizer_beam_quad_corners[4][4] __asm__("D_U_L18_001DFBD0");
#elif defined(VERSION_PAL_V1)
extern float deplanetizer_beam_quad_corners[4][4] __asm__("D_E1_L18_001DFAD0");
#elif defined(VERSION_JP)
extern float deplanetizer_beam_quad_corners[4][4] __asm__("D_J_L18_001E0290");
#else
extern float deplanetizer_beam_quad_corners[4][4]; /* x is -1 to 1 along the beam, 0 the mouth; z -1 or 1 across */
#endif

/* One picture of the beam, as long as it is now. */
#define DRAW_BEAM(shape, width)                                 \
    for (i = 0; i < 4; i++) {                                   \
        qcopy_nc(&corner[i], shape[i]);                         \
        {                                                       \
            corner[i].f[2] *= width;                            \
            corner[i].f[0] *= deplanetizer_beam_length;         \
        }                                                       \
    }                                                           \
    for (i = 0; i < 4; i++) {                                   \
        transform_vector(quad.corner[i], &corner[i], to_level); \
    }                                                           \
    draw_world_quad(&quad, 0, 0);

/* Draws the beam, turned round its length to the camera: from the mouth of the gun down, or up when the gun is turned
   over (SCENE_LAST_SLAM), and as far the other way, through the gun.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/vendor/002f88e8.c, FUN_L18_002f9eb8. */
void draw_deplanetizer_beam(Moby *gun) {
    WorldQuad quad;
    float to_level[4][4];
    float down[4];
    Vec4 corner[4];
    int i;
    int white;

    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    quad.tex1 = 0xFF9000000260;
    quad.alpha = 0x8000000000 | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    transform_vector_by_basis(to_level[3], &deplanetizer_glow_local_offset_x, &gun->rot_row0);
    FastVecAdd(to_level[3], to_level[3], &gun->pos);
    *(VecQuad *)down = 0;
    down[2] = -1.0f;
    down[3] = 1.0f;
    transform_vector_by_basis(to_level[0], down, &gun->rot_row0);
    FastVecSub(to_level[1], to_level[3], &l18_camera.pos);
    FastVecCross(to_level[2], to_level[1], to_level[0]);
    vec_scale_to_length(to_level[2], to_level[2], 1.0f);
    FastVecCross(to_level[1], to_level[0], to_level[2]);

    white = deplanetizer_glow_tint_a | 0xFF000000;
    FULL_TEXTURE(quad)
    ALL_CORNERS(quad, white)
    DRAW_BEAM(deplanetizer_beam_quad_corners, deplanetizer_beam_inner_half_width)

    quad.color[3] = deplanetizer_glow_tint_b | 0x7F000000;
    quad.color[2] = quad.color[3];
    quad.color[1] = quad.color[3];
    quad.color[0] = quad.color[3];
    DRAW_BEAM(deplanetizer_beam_quad_corners, deplanetizer_beam_middle_half_width)

    quad.color[3] = deplanetizer_glow_tint_b | 0x7F000000;
    quad.color[2] = quad.color[3];
    quad.color[1] = quad.color[3];
    quad.color[0] = quad.color[3];
    DRAW_BEAM(deplanetizer_beam_quad_corners, deplanetizer_beam_outer_half_width)
}

/* One place of a trail, as spawn_engine_flame makes them but smaller and shorter: two orange glows of a quarter second
   at `near_pos` and three white ones of four ticks at `far_pos`. */
void spawn_deplanetizer_gun_trail_effects(void *near_pos, void *far_pos, void *velocity, float near_size,
                                          float far_size) {
    float orange_pos[4];
    float white_pos[4];
    int i;
    Particle *glow;
    int next_spin;
    int state, max_alpha; /* KEPT: set before the loop */
    qcopy(orange_pos, near_pos);
    qcopy(white_pos, far_pos);
    for (i = 1; i >= 0; i--) {
        DriftingGlowData *data;
        int spin = random_integer_below(16);
        glow = spawn_drifting_glow_particle(orange_pos, 0.0f, 1.0f, 0.9f, random_integer_below(2) ? -spin : spin,
                                            velocity, near_size, 0x7F204080);
        data = (DriftingGlowData *)glow->data;
        if (glow) {
            glow->timer = scale_ticks(15);
            *(s8 *)&glow->draw_range = truncate_float_to_s32(4.0f) + GLOW_DRAW_FAR;
            data->state = GLOW_FADES_OUT_FROM_MAX;
            data->max_alpha = 127;
            data->max_timer = glow->timer;
        }
    }
    next_spin = 16;
    state = GLOW_FADES_OUT_FROM_MAX;
    max_alpha = 127;
    i = 2;
    do {
        DriftingGlowData *data;
        int spin = next_spin;
        next_spin = -next_spin;
        glow = spawn_drifting_glow_particle(white_pos, 0.0f, 1.0f, 0.97f, spin, velocity, far_size, 0x7FFFFFFF);
        data = (DriftingGlowData *)glow->data;
        if (glow) {
            *(s8 *)&glow->draw_range = truncate_float_to_s32(4.0f) + GLOW_DRAW_FAR;
            glow->timer = scale_ticks(4);
            glow->spin = random_integer_below(255);
            data->state = state;
            data->max_alpha = max_alpha;
            data->max_timer = glow->timer;
        }
    } while (--i >= 0);
}

/* ---- The part of the gun that turns over in scene 3 (moby 1568) ---- */

/* A frame of it: in SCENE_BEATEN it is hidden and turned upside down, and after the scene it is shown again, for
   good. */
void deplanetizer_gun_part_update(Moby *moby) {
    enum { STARTS = 0, WAITS_FOR_SCENE = 1, IS_HIDDEN = 2, IS_TURNED = 3 };
    switch (moby->state) {
        case STARTS:
            moby->state = WAITS_FOR_SCENE;
            break;
        case WAITS_FOR_SCENE:
            if (veldin2_game_mode == GAME_MODE_CUTSCENE && veldin2_cutscene_scene == SCENE_BEATEN) {
                moby->flags |= MOBY_HIDDEN;
                moby->visible = 0;
                moby->rot.x = FastAddRots(moby->rot.x, DEG(180));
                moby->state = IS_HIDDEN;
            }
            break;
        case IS_HIDDEN:
            if (veldin2_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = IS_TURNED;
                moby->visible = 1;
                moby->flags &= ~MOBY_HIDDEN;
            }
            break;
    }
}

/* ---- The links of the arena pieces (moby 1584) ---- */

/* A moby that lies on an arena piece: the piece moves it (apply_linked_moby_relative_transforms), and it tells what
   stands on it how it moves. When the piece breaks it gets a second moby (MOBY_CLASS_BROKEN_ARENA_LINK) on top: the rim
   of the broken piece, with glowing cracks. The hero counts as standing on the piece when they stand on that one. */
typedef struct ArenaLinkVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    Vec4 last_pos; /* 0x60 a frame ago */
    Vec4 last_rot; /* 0x70 */
    s32 has_child; /* 0x80 */
    Moby *child; /* 0x84 0 until the piece breaks */
} ArenaLinkVars;

/* A frame of a link. */
void arena_link_update(Moby *link) {
    ArenaLinkVars *vars = (ArenaLinkVars *)link->pvars;
    float step[4];
    Moby *child;
    switch (link->state) {
        case MOBY_STARTS:
            link->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            FastVecSub(step, &link->pos, &vars->last_pos);
            get_moby_ride_from_poses(&vars->ride, step, &vars->last_rot, &link->rot);
            break;
    }
    if (link->command != 0 && vars->has_child != 0 && vars->child == 0) {
        Moby *made = CreateMoby(LINK_CHILD_CLASS);
        vars->child = made;
        if (made != 0) {
            made->draw_dist = link->draw_dist;
            vars->child->visible = 1;
            vars->child->light = link->light;
            vars->child->scale *= link->scale / link->pclass->scale;
        }
    }
    qcopy(&vars->last_pos, &link->pos);
    qcopy(&vars->last_rot, &link->rot);
    child = vars->child;
    if (child != 0) {
        qcopy(&child->pos, &link->pos);
        qcopy(&child->rot, &link->rot);
        moby_build_matrix(child);
    }
}

/* Tells all links of a group that their piece is broken (`value` 1). */
void tell_arena_links_piece_is_broken(int group, int value) {
    unsigned short *entries = veldin2_moby_groups[group];
    if (entries != 0) {
        unsigned short *entry = entries;
        do {
            /* KEPT: not &veldin2_mobys[number]: that adds the two the other way round */
            Moby *moby = (Moby *)((GROUP_MOBY(entry[0]) << 8) + (int)veldin2_mobys);
            if (moby->oclass == LINK_CLASS) {
                moby->command = value;
            }
        } while ((short)*entry++ >= 0);
    }
}

/* Takes a link away, with its second moby. */
void remove_arena_link(Moby *link) {
    if (link->oclass == LINK_CLASS) {
        Moby *child = ((ArenaLinkVars *)link->pvars)->child;
        if (child != 0) {
            DeleteMoby(child);
        }
        DeleteMoby(link);
    }
}

/* ---- A trail in the scenes (moby 1799) ---- */

extern float cutscene_joint_trail_velocity_scale_gp SDATA(cutscene_joint_trail_velocity_scale_gp); /* 0.1 */
extern float cutscene_joint_trail_orange_size_gp SDATA(cutscene_joint_trail_orange_size_gp);
extern float cutscene_joint_trail_white_size_gp SDATA(cutscene_joint_trail_white_size_gp);

/* A frame of it: in the scenes 0 to 3 actor 3 (actor 4 in SCENE_AFTER_GIANT_CLANK) leaves a trail at its joint 8,
   which goes away from joint 9: the flame of the engine under the robot. */
void cutscene_joint_trail_update(Moby *moby) {
    float pos[4];
    float before[4];
    float velocity[4];
    int number;
    Moby *actor;
    switch (moby->state) {
        case MOBY_STARTS:
            moby->update_dist = 255;
            moby->state = MOBY_RUNS;
            break;
        case MOBY_RUNS:
            if (veldin2_game_mode == GAME_MODE_CUTSCENE) {
                if ((unsigned int)veldin2_cutscene_state.scene < 4) {
                    number = 0;
                    if (veldin2_cutscene_state.scene == SCENE_GIANT_CLANK ||
                        veldin2_cutscene_state.scene == SCENE_THIRD_ARENA ||
                        veldin2_cutscene_state.scene == SCENE_BEATEN)
                        number = 3;
                    if (veldin2_cutscene_state.scene == SCENE_AFTER_GIANT_CLANK)
                        number = 4;
                    actor = ACTOR(number);
                    moby_point_position(actor, 8, pos);
                    moby_point_position(actor, 9, before);
                    FastVecSub(velocity, pos, before);
                    vec_scale_to_length(velocity, velocity, cutscene_joint_trail_velocity_scale_gp);
                    spawn_engine_flame(pos, pos, velocity, cutscene_joint_trail_orange_size_gp,
                                       cutscene_joint_trail_white_size_gp);
                }
            }
            break;
    }
}

/* ---- The gadgebots of Drek (moby 1906) ---- */

/* There are 18 of them, all in one group and hidden; the robot of Drek throws them one after the other
   (throw_gadgebot). One that is gone waits to be thrown again. */

/* Moby.state of a gadgebot */
enum GadgebotState {
    GADGEBOT_STARTS = 0,
    GADGEBOT_FLIES = 1, /* thrown */
    GADGEBOT_STANDS = 2,
    GADGEBOT_WALKS = 3,
    GADGEBOT_HITS = 4,
    GADGEBOT_IS_THROWN_BACK = 5, /* a hit that destroyed it */
    GADGEBOT_EXPLODES = 6,
    GADGEBOT_IN_SUCK_CANNON = 7,
    GADGEBOT_IS_HIDDEN = 8
};

enum GadgebotAnim { GADGEBOT_ANIM_STAND = 0, GADGEBOT_ANIM_WALK = 1, GADGEBOT_ANIM_HIT = 2, GADGEBOT_ANIM_THROWN = 3 };

typedef struct GadgebotVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade color_fade; /* 0x060 */
    Knockback knock; /* 0x070 */
    SuckRecord suck; /* 0x0D0 */
    TargetLock target; /* 0x180 */
    Vec4 velocity; /* 0x1D0 of the throw */
    s32 path; /* 0x1E0 it does not leave the area of this path */
    s32 unk_1E4; /* 0x1E4 -1, not read */
    f32 turn_speed; /* 0x1E8 */
    f32 off_course; /* 0x1EC it walks this far beside the way to its target, 15 to 45 degrees left or right */
    f32 speed; /* 0x1F0 */
    f32 stretch; /* 0x1F4 1 when it is thrown, down to 0: it is drawn long and thin, with a glow */
    f32 color_angle; /* 0x1F8 */
} GadgebotVars;

/* The numbers of the gadgebots */
/* SuckRecord.anims. KEPT: declared as one byte, not as an array: retail reaches it through $gp. */
extern u8 gadgebot_suck_anims;
extern float gadgebot_scale SDATA(gadgebot_scale); /* 1 */
extern float gadgebot_hit_anim_start_frame SDATA(gadgebot_hit_anim_start_frame);
extern int gadgebot_glows_queued_frame SDATA(gadgebot_glows_queued_frame); /* the frame for which they are drawn */
extern u8 gadgebot_start_metal_dist SDATA(gadgebot_start_metal_dist);
extern int gadgebot_glow_color_from SDATA(gadgebot_glow_color_from); /* its lights go between these two */
extern int gadgebot_glow_color_to SDATA(gadgebot_glow_color_to);
extern float gadgebot_glow_pulse_rate SDATA(gadgebot_glow_pulse_rate); /* 400 degrees per second */
extern float gadgebot_glow_pulse_rate_attack SDATA(gadgebot_glow_pulse_rate_attack); /* 800 */
extern float gadgebot_knock_gravity SDATA(gadgebot_knock_gravity); /* 10 */
extern float gadgebot_knock_drag SDATA(gadgebot_knock_drag); /* 20 */
extern float gadgebot_knock_speed SDATA(gadgebot_knock_speed); /* 15 */
extern float gadgebot_knock_rise_speed SDATA(gadgebot_knock_rise_speed); /* 3 */

extern void update_gadgebot_hits_and_target(Moby *moby);
extern float move_gadgebot_toward_target(Moby *moby, float *goal);
extern void draw_gadgebot_launch_glow_quad(Moby *moby);
extern void draw_group_gadgebot_1906_joint_glows(Moby *moby);

#define PLAY_ANIM(anim, frame, ticks) \
    if (moby->next_seq != anim)       \
        MobyBlendAnimation(moby, anim, frame, scale_ticks(ticks));

/* A frame of a gadgebot. Thrown, it falls to the ground (it explodes below 10 m, but the shared part has it explode
   below 100 m already); then it walks to the hero (or a decoy) and hits from 1.5 m. When there is nothing it may attack
   it goes to within 5 m of the hero and stands there, until that one is 10 m away. */
void gadgebot_1906_update(Moby *moby) {
    float v[4];
    GadgebotVars *vars = (GadgebotVars *)moby->pvars;
    update_gadgebot_hits_and_target(moby);
    switch (moby->state) {
        case GADGEBOT_STARTS:
            moby->state = GADGEBOT_IS_HIDDEN;
            if (random_integer_below(2))
                moby->flags |= MOBY_MIRRORED;
            else
                moby->flags &= ~MOBY_MIRRORED;
            moby->flags |= MOBY_OWN_MATRIX;
            moby->metal_dist = gadgebot_start_metal_dist;
            vars->suck.anims = &gadgebot_suck_anims;
            vars->info.health = 1.0f;
            vars->info.look_range = 8;
            vars->info.max_health = 1;
            vars->info.look_anim = 1;
            vars->info.aim_height = 0.5f;
            vars->color_angle = random_angle_radians();
            moby->update_dist = 255;
            moby->draw_dist = 255;
            moby->visible = 0;
            moby->collision = 0;
            moby->flags = (moby->flags | MOBY_HIDDEN) & ~MOBY_IS_TARGET;
            break;
        case GADGEBOT_FLIES: {
            float ground;
            vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * 10.0f;
            FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
            qcopy(v, &moby->pos);
            v[2] += 1.0f;
            ground = probe_ground_height(v, 0, 0.5f);
            if (moby->pos.z < ground) {
                moby->pos.z = ground;
                moby->state = GADGEBOT_STANDS;
                PLAY_ANIM(GADGEBOT_ANIM_STAND, 0, 10)
            } else if (moby->pos.z < 10.0f) {
                moby->state = GADGEBOT_EXPLODES;
            }
            break;
        }
        case GADGEBOT_IN_SUCK_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knock)) {
                moby->state = GADGEBOT_STANDS;
                vars->suck.state = SUCK_FREE;
            }
            break;
        case GADGEBOT_STANDS:
            if (vars->target.result == LOCK_NONE) {
                if (!(10.0f < vec_distance_xy(&moby->pos, &vars->target.pos)))
                    break;
            }
            moby->state = GADGEBOT_WALKS;
            PLAY_ANIM(GADGEBOT_ANIM_WALK, 0, 10)
            break;
        case GADGEBOT_WALKS: {
            float distance;
            *(Vec4A *)v = *(Vec4A *)&vars->target.pos;
            distance = move_gadgebot_toward_target(moby, v);
            if (vars->target.result == LOCK_NONE && distance < 5.0f) {
                moby->state = GADGEBOT_STANDS;
                PLAY_ANIM(GADGEBOT_ANIM_STAND, 0, 10)
                break;
            }
            if (distance < 1.5f) {
                moby->state = GADGEBOT_HITS;
                if (moby->next_seq != GADGEBOT_ANIM_HIT) {
                    int frame = (int)gadgebot_hit_anim_start_frame;
                    MobyBlendAnimation(moby, GADGEBOT_ANIM_HIT, frame, scale_ticks(5));
                }
            }
            break;
        }
        case GADGEBOT_HITS: {
            float *heading = &moby->rot.z; /* KEPT: worked out before the rest */
            float yaw = fast_atan2(vars->target.pos.f[0] - moby->pos.x, vars->target.pos.f[1] - moby->pos.y);
            SteerAngleWithVelocity(heading, yaw, &vars->turn_speed, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
            if (moby_anim_passes_frame(moby, 14.0f))
                hit_mobys_around_moby_point(moby, 0.5f, 1.0f, 1.0f, 1, 1, 0, 1, 0);
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->target.result == LOCK_NONE) {
                    moby->state = GADGEBOT_STANDS;
                    PLAY_ANIM(GADGEBOT_ANIM_STAND, 0, 10)
                    break;
                }
                if (!(2.5f < vec_distance_xy(&moby->pos, &vars->target.pos)))
                    break;
                moby->state = GADGEBOT_WALKS;
                PLAY_ANIM(GADGEBOT_ANIM_WALK, 0, 10)
                break;
            }
            break;
        }
        case GADGEBOT_IS_THROWN_BACK:
            if (!(step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_LOST)))
                break;
            /* fall through */
        case GADGEBOT_EXPLODES:
            qcopy(v, &moby->pos);
            v[2] += 0.5f;
            spawn_explosion(moby, &vars->info.velocity, v, 0.0f, 0.0f, 5, 2, 4, 1.0f, 0.5f, 9.0f, 0.5f, 4, 0.0f, 0, 1,
                            -1, 0);
            moby->state = GADGEBOT_IS_HIDDEN;
            PLAY_ANIM(GADGEBOT_ANIM_STAND, 0, 10)
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET;
            break;
    }
    euler_rotation_basis(&moby->rot_row0, &moby->rot);
    if (vars->stretch != 0.0f) {
        float width;
        ApproachValue(&vars->stretch, 0.0f, g_frame_time * 4.0f);
        FastVecScale(&moby->rot_row2, &moby->rot_row2, vars->stretch + 1.0f);
        width = 1.0f - vars->stretch;
        FastVecScale(&moby->rot_row0, &moby->rot_row0, width);
        FastVecScale(&moby->rot_row1, &moby->rot_row1, width);
        AddDrawCallback(draw_gadgebot_launch_glow_quad, moby);
    }
}

/* The part of a frame that all states share: the light, hits (it has 1 health; destroyed, it explodes at once or is
   thrown back first, half of the time each) and the target. It explodes when it is below 100 m, and hides as soon as a
   scene starts or the hero stands still for one. */
void update_gadgebot_hits_and_target(Moby *moby) {
    GadgebotVars *vars = (GadgebotVars *)moby->pvars;
    float push[4];
    int result;
    float damage;
    float yaw;
    float color_speed;
    HitMessage *hit;
    /* KEPT: two variables, each with two uses that have nothing to do with each other */
    int flags_or_path;
    int radius_or_entry;

    if (moby->state == GADGEBOT_STARTS || moby->state == GADGEBOT_IS_HIDDEN) {
        return;
    }
    if (moby->state != GADGEBOT_IN_SUCK_CANNON && veldin2_frame_count != gadgebot_glows_queued_frame) {
        /* the first one in a frame has the lights of all drawn */
        gadgebot_glows_queued_frame = veldin2_frame_count;
        AddDrawCallback(draw_group_gadgebot_1906_joint_glows, moby);
    }
    color_speed = gadgebot_glow_pulse_rate;
    if (moby->state == GADGEBOT_HITS || moby->state == GADGEBOT_IS_THROWN_BACK) {
        color_speed = gadgebot_glow_pulse_rate_attack;
    }
    vars->color_angle = FastAddRots(vars->color_angle, color_speed * DEG_TO_RAD * g_frame_time);
    moby->glow_color =
        FastTweenColor(gadgebot_glow_color_from, gadgebot_glow_color_to, FastSin(vars->color_angle) * 0.5f + 0.5f);
    if (moby->pos.z < 100.0f && moby->state != GADGEBOT_IN_SUCK_CANNON) {
        moby->state = GADGEBOT_EXPLODES;
    }
    moby->scale = moby->pclass->scale * gadgebot_scale;
    if (g_hero.state.current == HERO_STATE_STAND_STILL || veldin2_game_mode == GAME_MODE_CUTSCENE) {
        if (moby->state != GADGEBOT_IN_SUCK_CANNON) {
            moby->state = GADGEBOT_IS_HIDDEN;
            PLAY_ANIM(GADGEBOT_ANIM_STAND, 0, 10)
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET;
            return;
        }
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, 4);
    if (result != HIT_RESULT_NONE && moby->state != GADGEBOT_EXPLODES && damage != 0.0f) {
        vars->info.health -= damage;
        if (vars->info.health <= 0.0f) {
            if (random_integer_below(2) != 0) {
                moby->state = GADGEBOT_EXPLODES;
            } else {
                flags_or_path = KNOCK_DEAD | 8 | 1;
                radius_or_entry = 512;
                vars->knock.radius = radius_or_entry;
                vars->knock.height = 0.5f;
                vars->knock.gravity = gadgebot_knock_gravity * g_frame_time_sq;
                vars->knock.drag = gadgebot_knock_drag * g_frame_time_sq;
                vars->knock.speed = gadgebot_knock_speed * g_frame_time;
                vars->knock.rise_speed = gadgebot_knock_rise_speed * g_frame_time;
                vars->knock.flags = flags_or_path;
                vars->knock.unk_3D = 0;
                vars->knock.end_speed = g_frame_time + g_frame_time;
                moby->flags &= ~MOBY_IS_TARGET;
                *(Vec4A *)push = *(Vec4A *)&hit->push;
                split_hit_push(push, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, GADGEBOT_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 7.5f;
                vars->knock.land_anim_time = 15.0f;
                moby->state = GADGEBOT_IS_THROWN_BACK;
                moby->collision = 0;
                vars->color_fade.color[0] = 120;
                StartColorFade(moby, &vars->color_fade);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color_fade);
    radius_or_entry = (int)&veldin2_paths[vars->path];
    flags_or_path = *(int *)radius_or_entry;
    FindNearestEligibleMoby(512.0f, moby, &vars->target, 0, 0, ((LevelPath *)flags_or_path)->points,
                            ((LevelPath *)flags_or_path)->count);
    if (vars->target.result == LOCK_NONE) {
        /* nothing in its area to attack: it goes near the hero, or to the end of the rail that they grind on */
        if (g_hero.state.control_mode == HERO_MODE_GRIND) {
            LevelPath *rail = (LevelPath *)g_hero.rail_spline;
            qcopy(&vars->target.pos, &LAST_POINT(rail));
        } else {
            qcopy(&vars->target.pos, &g_hero.motion.pos);
        }
    }
    if (vars->target.moby == 0) {
        vars->target.moby = g_hero.moby;
    }
}

/* Walks a step to `goal`, off_course beside the straight way, but not out of the area of its path. At most 5 m/s,
   slower near the goal. Returns how far away it was, over the ground. */
float move_gadgebot_toward_target(Moby *moby, float *goal) {
    Vec4A to;
    float step[4];
    float at[4];
    float zero = 0.0f; /* KEPT: these two in variables: retail keeps them over the calls */
    float radius = 0.5f;
    GadgebotVars *vars = (GadgebotVars *)moby->pvars;
    float distance;
    to = *(Vec4A *)goal;
    {
        float yaw = FastAddRots(fast_atan2(to.x - moby->pos.x, to.y - moby->pos.y), vars->off_course);
        SteerAngleWithVelocity(&moby->rot.z, yaw, &vars->turn_speed, g_frame_time_sq * DEG(360),
                               g_frame_time_sq * DEG(360), g_frame_time * DEG(360));
    }
    at[0] = zero;
    distance = vec_distance_xy(&moby->pos, &to);
    ApproachWithVelocity(at, distance, &vars->speed, g_frame_time_sq * 6.0f, g_frame_time_sq * 6.0f,
                         g_frame_time * 5.0f);
    step[0] = FastCos(moby->rot.z) * vars->speed;
    step[1] = FastSin(moby->rot.z) * vars->speed;
    step[2] = -(g_frame_time + g_frame_time);
    MoveMobyWithCollision((int)moby, (int)step, radius, radius, zero, 0);
    push_point_out_of_path(vars->path, radius, &moby->pos, &moby->pos);
    return distance;
}

/* Throws the first hidden gadgebot of a group from `from` to `to`; `speed` is that over the ground, in metres per
   frame. Returns 1, or 0 when all of them are out.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/vendor/002f88e8.c, FUN_L18_002fc668. */
int throw_gadgebot(int group, void *from, void *to, float speed) {
    unsigned short *entry = veldin2_moby_groups[group];
    Moby *moby;

    if (entry == 0)
        return 0;
    for (;;) {
        moby = &veldin2_mobys[GROUP_MOBY(*entry)];
        if (moby->oclass == MOBY_CLASS_GADGEBOT_1906) {
            if (moby->state == GADGEBOT_IS_HIDDEN) {
                GadgebotVars *vars = (GadgebotVars *)moby->pvars;
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->collision = moby->pclass->collision;
                moby->flags |= MOBY_IS_TARGET;
                qcopy(&moby->pos, from);
                moby->state = GADGEBOT_FLIES;
                vars->stretch = 1.0f;
                FastVecSub(&vars->velocity, to, from);
                vars->velocity.f[2] = 0.0f;
                vec_scale_to_length(&vars->velocity, &vars->velocity, speed);
                vars->velocity.f[2] = get_jump_rise_speed(from, to, 0, speed, -(g_frame_time_sq * 10.0f));
                vars->off_course = randf_sym(15.0f, 45.0f) * DEG_TO_RAD;
                return 1;
            }
        }
        if ((short)*entry++ < 0)
            return 0;
    }
}

/* How many gadgebots of a group are out. */
short count_gadgebots_out(int group) {
    unsigned short *entry = veldin2_moby_groups[group];
    short count = 0;
    Moby *table;
    if (entry == 0)
        return 0;
    table = veldin2_mobys;
    while (1) {
        Moby *moby = &table[GROUP_MOBY(entry[0])];
        if (moby->oclass == MOBY_CLASS_GADGEBOT_1906 && moby->state != GADGEBOT_IS_HIDDEN)
            count++;
        if ((short)*entry++ < 0)
            return count;
    }
    return count;
}
/* The rest of the function above, which the tools hold as two (config/overlays/joined.tsv). */
INCLUDE_ASM("asm/overlays", func_L18_002FDCC4);

/* The glow of a gadgebot that was thrown just now */
extern int gadgebot_launch_glow_blend_minuend_selector SDATA(gadgebot_launch_glow_blend_minuend_selector);
extern int gadgebot_launch_glow_blend_subtrahend_selector SDATA(gadgebot_launch_glow_blend_subtrahend_selector);
extern int gadgebot_launch_glow_blend_alpha_factor_selector SDATA(gadgebot_launch_glow_blend_alpha_factor_selector);
extern int gadgebot_launch_glow_blend_addend_selector SDATA(gadgebot_launch_glow_blend_addend_selector);
extern int gadgebot_launch_glow_tint_start SDATA(gadgebot_launch_glow_tint_start); /* clear red, at the end */
extern int gadgebot_launch_glow_tint_end SDATA(gadgebot_launch_glow_tint_end); /* yellow, at the start */
extern int gadgebot_launch_glow_texture_index SDATA(gadgebot_launch_glow_texture_index); /* 6 */
extern float gadgebot_launch_glow_z_offset SDATA(gadgebot_launch_glow_z_offset); /* 0.5 */
extern float gadgebot_launch_glow_vertical_scale_adjustment
    SDATA(gadgebot_launch_glow_vertical_scale_adjustment); /* 1 */
extern float gadgebot_launch_glow_horizontal_scale_adjustment
    SDATA(gadgebot_launch_glow_horizontal_scale_adjustment); /* 0.3 */
extern float gadgebot_launch_glow_quad_uvs[4][2];

/* Draws that glow: an upright picture round it, turned to the camera, that gets shorter and wider as the gadgebot
   does.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l18/gameplay/vendor/002f88e8.c, FUN_L18_002fc860. */
void draw_gadgebot_launch_glow_quad(Moby *moby) {
    GadgebotVars *vars = (GadgebotVars *)moby->pvars;
    WorldQuad quad;
    float to_level[4][4];
    float width;
    float height;
    int color;
    int i;
    float *corner;
    height = vars->stretch + 1.0f + gadgebot_launch_glow_vertical_scale_adjustment;
    width = 1.0f - vars->stretch + gadgebot_launch_glow_horizontal_scale_adjustment;
    qcopy(to_level[3], &moby->pos);
    to_level[3][2] -= gadgebot_launch_glow_z_offset;
    clear_vector(to_level[2]);
    to_level[2][2] = height;
    FastVecSub(to_level[0], &l18_camera.pos, &moby->pos);
    FastVecCross(to_level[1], to_level[0], to_level[2]);
    FastVecCross(to_level[0], to_level[1], to_level[2]);
    vec_scale_to_length(to_level[0], to_level[0], width);
    vec_scale_to_length(to_level[1], to_level[1], width);
    quad.tex0 = GetEffectTex(gadgebot_launch_glow_texture_index);
    quad.tex1 = 0xFF9000000260;
    quad.clamp = GS_CLAMP_REPEAT;
    quad.alpha = gadgebot_launch_glow_blend_minuend_selector |
                 (long)gadgebot_launch_glow_blend_subtrahend_selector << 2 |
                 (long)gadgebot_launch_glow_blend_alpha_factor_selector << 4 |
                 (long)gadgebot_launch_glow_blend_addend_selector << 6 | 0x8000000000;
    color = FastTweenColor(gadgebot_launch_glow_tint_start, gadgebot_launch_glow_tint_end, vars->stretch);
    for (i = 0; i < 4; i++) {
        quad.uv[i][0] = gadgebot_launch_glow_quad_uvs[i][0];
        quad.uv[i][1] = gadgebot_launch_glow_quad_uvs[i][1];
        corner = quad.corner[i];
        clear_vector(corner);
        if (i & 1)
            corner[2] = 1.0f;
        else
            corner[2] = 0.0f;
        if (i < 2)
            corner[1] = 1.0f;
        else
            corner[1] = -1.0f;
        corner[3] = 1.0f;
        quad.color[i] = color;
    }
    draw_world_quad(&quad, to_level, 0);
}

extern int gadgebot_joint_glow_alpha_gp SDATA(gadgebot_joint_glow_alpha_gp); /* 32 */

/* Draws the lights of all gadgebots in the group of `moby`: three glows on each one that is out and
   neither explodes nor is in the Suck Cannon, at its joints 2, 3 and 4. */
void draw_group_gadgebot_1906_joint_glows(Moby *moby) {
    unsigned short *entry = veldin2_moby_groups[moby->group];
    if (entry != 0) {
        while (1) {
            Moby *gadgebot = &veldin2_mobys[GROUP_MOBY(entry[0])];
            unsigned short *next = entry + 1;
            if (gadgebot->oclass == MOBY_CLASS_GADGEBOT_1906 && gadgebot->state != GADGEBOT_STARTS &&
                gadgebot->state < GADGEBOT_EXPLODES) {
                int joint;
                int color = (gadgebot->glow_color & 0xFFFFFF) + (gadgebot_joint_glow_alpha_gp << 24);
                float pos[4];
                for (joint = 2; joint < 5; joint++) {
                    moby_point_position(gadgebot, joint, pos);
                    draw_glow_facing_camera(pos, color, 0.175f, 0.08f);
                }
            }
            if (*(short *)entry < 0)
                break;
            entry = next;
        }
    }
}

/* SuckHooks.pull of a gadgebot: while the Suck Cannon has it, it does nothing else. Its hooks for storing and firing it
   have the same code but call store_moby_in_suck_cannon and launch_suck_cannon_projectile, so the project counts the
   three as one function. */
int gadgebot_suck_take(Moby *moby, void *muzzle, Moby *cannon, float height) {
    int result = process_moby_suck_cannon_suction(moby, muzzle, cannon, height);
    if (result == SUCK_FREE) {
        if (moby->state == GADGEBOT_IN_SUCK_CANNON)
            moby->state = GADGEBOT_STANDS;
    } else {
        moby->state = GADGEBOT_IN_SUCK_CANNON;
    }
    return result;
}

/* Hides a gadgebot; it can be thrown again. */
void hide_gadgebot(Moby *moby) {
    moby->state = GADGEBOT_IS_HIDDEN;
    PLAY_ANIM(GADGEBOT_ANIM_STAND, 0, 10)
    moby->visible = 0;
    moby->collision = 0;
    moby->flags = (moby->flags | MOBY_HIDDEN) & ~MOBY_IS_TARGET;
}
