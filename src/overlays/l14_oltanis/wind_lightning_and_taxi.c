/* Level 14 (Oltanis), the middle part of its own code. What the player sees of it: docs/game/oltanis.md.
   The list of classes says which function runs each frame for which moby (docs/game/mobys.md):

     class  update function                    what it is
     557    swing_shuttle_update_l14                     flying shuttle with a Swingshot target
     610    wind_control_update                wind that pushes the hero, with dust
     643    looping_path_mine_update           mine that goes round a path
     681    flying_bolt_update                 bolt of the machine-gun turret
     684    path_lightning_controller_update   the first scene, then lightning over the city
     685    city_lift_update                lift to the upper city, or to Qwark
     712    taxi_update_l14                         taxi between the ship and the upper city
     851    qwark_oltanis_update               Qwark, who sells the PDA
     908    enemy_fighter_update               fighter
     921    statue_fighter_update       fighter that destroys the statue
     922    statue_rocket_update                        its rocket

   The first functions belong to moby 386, the electricity across the grind rails: rail_electricity_update
   (heavy_interceptor_and_turrets.c) runs it, move_rail_electricity (ribbon_effects.c) moves it.

   Times are in ticks of 1/60 second; scale_ticks makes frames of them. The numbers after the declarations are the
   values in the PAL game. */
#include "common.h"
#include "enums/hero_state.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/pad.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/projectile_expiry_particles.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "overlays/shared/ship_pickup_and_rocket.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/trigger_switches_and_hoverboard.h"
#include "asm_functions/shared_levels.h"
#include "data/level_14.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "game/render/vuchain.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/follow_camera.h"
#include "game/system/memcard.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "asm_functions/level_14.h"
#include "overlays/shared/tracked_moby_show.h"
#include "overlays/l14_oltanis/bolt_thief_and_path_cameras.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "overlays/shared/space_commando_and_door_lock.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "structs/gs_packet.h"
#include "structs/hit_message.h"
#include "structs/world_quad.h"
#include "structs/checkpoint.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "structs/dialog.h"
#include "structs/joint_turn.h"
#include "structs/camera.h"
#include "structs/cuboid.h"
#include "structs/target_info.h"
#include "pvars/path_follower.h"
#include "pvars/rail_electricity.h"
#include "pvars/taxi.h"
#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "enums/ground_type.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/draw_lists.h"

extern Hero g_hero;
extern unsigned char saved_mission_state[]; /* 16 missions for each level */
extern char hero_pos[];
extern int truncate_float_to_s32(float);
void spawn_rocket_strike_fighter_exhaust(struct Moby *m);
int advance_rocket_strike_fighter_along_flight_path(char *m);
void call_city_lift_to_qwark(Moby *moby);
void settle_city_lift(Moby *m);
void lay_city_lift_rail_path(Moby *moby);
int move_city_lift(char *m);
void pulse_city_lift_glow(char *moby);
void init_city_lift_paths(struct Moby *m);
void draw_wind_sparks(struct Moby *m);
void update_wind_sparks(struct Moby *m);
void initialize_wind_spark(struct Moby *m, int i, void *dir);
extern char gSpecialItems[];
extern char voice_pool[];

/* ---- Electricity across the rails (moby 386) ---- */

#define GLOW_QUAD_ALPHA (GS_BLEND_ADD | GS_BLEND_FIXED(128)) /* it makes what is behind it brighter */
/* With this one the first segment fades in, and the last but one out; the last is bright again. */
#define COIL_GLOW_ALPHA 16
#define TEX_GLOW_WIDE 44
#define TEX_GLOW_THIN 45

void draw_electricity_band(struct Moby *m, void *path, int thin_alpha, int glow_alpha, int point_count);
typedef int quad_zero __attribute__((mode(TI)));
extern float frame_scale MACRO_ADDR;

/* Draw callback: the texture runs along the two bands. move_rail_electricity (ribbon_effects.c) sets it. */
void draw_rail_electricity(Moby *m) {
    RailElectricityVars *vars = (RailElectricityVars *)m->pvars;
    float scroll = vars->scroll - frame_scale * 0.2f;
    vars->scroll = scroll;
    if (scroll <= -8.0f) {
        vars->scroll = scroll + 8.0f;
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    draw_electricity_band(m, vars->arc, 128, 64, RAIL_ELECTRICITY_ARC_POINTS);
    draw_electricity_band(m, vars->coil, 48, COIL_GLOW_ALPHA, RAIL_ELECTRICITY_COIL_POINTS);
}

/* Draws one band along the points of `path`: quads that turn to the camera, a thin bright layer (quad[0]) and a wider,
   blue glow (quad[1]). `to_world` has the way along the band, the way to the camera and across at each point. */
void draw_electricity_band(struct Moby *m, void *path, int thin_alpha, int glow_alpha, int point_count) {
    QuadCorner *points = (QuadCorner *)path;
    CornerQuad quad[2];
    QuadCorner half_width[2];
    QuadCorner heading;
    QuadCorner to_world[4];
    QuadCorner moby_to_world[4];
    QuadCorner at[2];
    RailElectricityVars *vars = (RailElectricityVars *)m->pvars;
    int glow_color;
    int i;

    quad[0].tex0 = GetEffectTex(TEX_GLOW_THIN);
    quad[0].alpha = GLOW_QUAD_ALPHA;
    quad[0].tex1 = GS_TEX1_SMOOTH;
    quad[0].clamp = GS_CLAMP_REPEAT;
    quad[0].color[0] = quad[0].color[1] = quad[0].color[2] = quad[0].color[3] = (thin_alpha << 24) | 0x7F7F7F;
    quad[1].tex0 = GetEffectTex(TEX_GLOW_WIDE);
    glow_color = (glow_alpha << 24) | 0x7F4040;
    quad[1].color[3] = glow_color;
    quad[1].color[2] = glow_color;
    quad[1].color[1] = glow_color;
    quad[1].color[0] = glow_color;
    quad[1].alpha = quad[0].alpha;
    quad[1].tex1 = quad[0].tex1;
    quad[1].clamp = quad[0].clamp;
    quad[1].uv[0][0] = 1.0f;
    quad[1].uv[0][1] = 0.0f;
    quad[1].uv[1][0] = 1.0f;
    quad[1].uv[1][1] = 1.0f;
    quad[1].uv[2][0] = 0.0f;
    quad[1].uv[2][1] = 0.0f;
    quad[1].uv[3][0] = 0.0f;
    quad[1].uv[3][1] = 1.0f;
    quad[0].uv[0][0] = vars->scroll + 0.0f;
    quad[0].uv[0][1] = 0.0f;
    quad[0].uv[1][0] = vars->scroll + 0.0f;
    quad[0].uv[1][1] = 1.0f;
    quad[0].uv[2][0] = vars->scroll + 1.0f;
    quad[0].uv[2][1] = 0.0f;
    quad[0].uv[3][0] = vars->scroll + 1.0f;
    quad[0].uv[3][1] = 1.0f;
    *(quad_zero *)&half_width[0] = 0;
    half_width[0].f[3] = 1.0f;
    *(quad_zero *)&half_width[1] = 0;
    half_width[0].f[2] = 0.2f;
    half_width[1].f[2] = 0.4f;
    half_width[1].f[3] = 1.0f;
    heading.f[0] = FastCos(m->rot.z);
    heading.f[1] = FastSin(m->rot.z);
    heading.f[2] = 0.0f;
    /* The first `to_world` is not used: it is worked out again below. */
    qcopy(&to_world[0], &heading);
    FastVecSub(&to_world[1], oltanis_camera_pos, &m->pos);
    FastVecScale(&to_world[1], &to_world[1], 1.0f);
    FastVecCross(&to_world[2], &to_world[1], &to_world[0]);
    vec_scale_to_length(&to_world[2], &to_world[2], 1.0f);
    FastVecCross(&to_world[0], &to_world[2], &to_world[1]);
    qcopy(&to_world[3], &m->pos);
    euler_to_matrix(&moby_to_world[0], &m->rot);
    qcopy(&moby_to_world[3], &m->pos);
    qcopy(&quad[0].corner[0], &half_width[0]);
    FastVecScale(&quad[0].corner[1], &quad[0].corner[0], -1.0f);
    qcopy(&quad[1].corner[0], &half_width[1]);
    FastVecScale(&quad[1].corner[1], &quad[1].corner[0], -1.0f);
    transform_vector(&at[0], &points[0], &moby_to_world[0]);
    transform_vector(&at[1], &points[1], &moby_to_world[0]);
    FastVecSub(&to_world[0], &at[1], &at[0]);
    vec_scale_to_length(&to_world[0], &to_world[0], 1.0f);
    FastVecSub(&to_world[1], oltanis_camera_pos, &at[0]);
    FastVecCross(&to_world[2], &to_world[1], &to_world[0]);
    vec_scale_to_length(&to_world[2], &to_world[2], 1.0f);
    FastVecCross(&to_world[1], &to_world[0], &to_world[2]);
    qcopy(&to_world[3], &at[0]);
    transform_vector(&quad[0].corner[0], &quad[0].corner[0], &to_world[0]);
    transform_vector(&quad[0].corner[1], &quad[0].corner[1], &to_world[0]);
    transform_vector(&quad[1].corner[0], &quad[1].corner[0], &to_world[0]);
    transform_vector(&quad[1].corner[1], &quad[1].corner[1], &to_world[0]);
    for (i = 1; i < point_count; i++) {
        float width;
        qcopy(&quad[0].corner[2], &half_width[0]);
        FastVecScale(&quad[0].corner[3], &quad[0].corner[2], -1.0f);
        qcopy(&quad[1].corner[2], &half_width[1]);
        FastVecScale(&quad[1].corner[3], &quad[1].corner[2], -1.0f);
        if (i == point_count - 1) {
            transform_vector(&to_world[3], &points[i], &moby_to_world[0]);
        } else {
            transform_vector(&at[0], &points[i], &moby_to_world[0]);
            transform_vector(&at[1], &points[i + 1], &moby_to_world[0]);
            FastVecSub(&to_world[0], &at[1], &at[0]);
            vec_scale_to_length(&to_world[0], &to_world[0], 1.0f);
            FastVecSub(&to_world[1], oltanis_camera_pos, &at[0]);
            FastVecCross(&to_world[2], &to_world[1], &to_world[0]);
            vec_scale_to_length(&to_world[2], &to_world[2], 1.0f);
            FastVecCross(&to_world[1], &to_world[0], &to_world[2]);
            qcopy(&to_world[3], &at[0]);
        }
        transform_vector(&quad[0].corner[2], &quad[0].corner[2], &to_world[0]);
        transform_vector(&quad[0].corner[3], &quad[0].corner[3], &to_world[0]);
        transform_vector(&quad[1].corner[2], &quad[1].corner[2], &to_world[0]);
        transform_vector(&quad[1].corner[3], &quad[1].corner[3], &to_world[0]);
        if (i == 1 && glow_alpha == COIL_GLOW_ALPHA) {
            int thin_color = quad[0].color[0];
            int wide_color = quad[1].color[0];
            quad[0].color[0] = quad[0].color[1] = 0xFFFFFF;
            quad[1].color[0] = quad[1].color[1] = 0x7F4040;
            draw_world_quad(&quad[0], 0, 0);
            draw_world_quad(&quad[1], 0, 0);
            quad[0].color[3] = thin_color;
            quad[0].color[2] = thin_color;
            quad[0].color[1] = thin_color;
            quad[0].color[0] = thin_color;
            quad[1].color[3] = wide_color;
            quad[1].color[2] = wide_color;
            quad[1].color[1] = wide_color;
            quad[1].color[0] = wide_color;
        } else if (i == point_count - 2 && glow_alpha == COIL_GLOW_ALPHA) {
            int thin_color = quad[0].color[2];
            int wide_color = quad[1].color[2];
            quad[0].color[2] = quad[0].color[3] = 0xFFFFFF;
            quad[1].color[2] = quad[1].color[3] = 0x7F4040;
            draw_world_quad(&quad[0], 0, 0);
            draw_world_quad(&quad[1], 0, 0);
            quad[0].color[3] = thin_color;
            quad[0].color[2] = thin_color;
            quad[0].color[1] = thin_color;
            quad[0].color[0] = thin_color;
            quad[1].color[3] = wide_color;
            quad[1].color[2] = wide_color;
            quad[1].color[1] = wide_color;
            quad[1].color[0] = wide_color;
        } else {
            draw_world_quad(&quad[0], 0, 0);
            draw_world_quad(&quad[1], 0, 0);
        }
        qcopy(&quad[0].corner[0], &quad[0].corner[2]);
        qcopy(&quad[0].corner[1], &quad[0].corner[3]);
        qcopy(&quad[1].corner[0], &quad[1].corner[2]);
        qcopy(&quad[1].corner[1], &quad[1].corner[3]);
        width = cubic_hermite_scalar(-1.0f, 0.0f, 1.0f, 0.0f, IntToFloat(i) / IntToFloat(point_count)) * 0.0f +
                0.2f; /* always 0.2: the band is equally wide everywhere */
        half_width[0].f[2] = width;
        half_width[1].f[2] = 2.0f * width;
        quad[0].uv[0][0] = vars->scroll + 0.0f;
        quad[0].uv[0][1] = 0.0f;
        quad[0].uv[1][0] = vars->scroll + 0.0f;
        quad[0].uv[1][1] = 1.0f;
        quad[0].uv[2][0] = vars->scroll + 1.0f;
        quad[0].uv[2][1] = 0.0f;
        quad[0].uv[3][0] = vars->scroll + 1.0f;
        quad[0].uv[3][1] = 1.0f;
    }
}

/* Kills the hero who is in the electricity. rail_electricity_update (heavy_interceptor_and_turrets.c) calls it. */
void kill_hero_in_rail_electricity(Moby *moby) {
    char *hero_place = &g_hero.motion.pos;
    HitInfo hit;
    struct Hero *hero;
    if (is_point_in_cuboid(hero_place, ((RailElectricityVars *)moby->pvars)->kill_cuboid) != 0) {
        hit.flags = HIT_ELECTRIC | HIT_HURTS_HERO;
        hit.damage = 100.0f;
        hit.has_push = 1;
        hit.source = moby;
        clear_vector(&hit);
        hit.push.f[2] = 1.0f;
        hit.push.f[3] = HIT_PUSH_MARK;
        hit.kind = HIT_KIND_FIRE;
        hit.strength = 4;
        hit.source_class = moby->oclass;
        hero = &g_hero;
        hero->health.hp = 0;
        record_moby_hit(*(int *)&hero->moby, &hit);
    }
}

/* ---- Flying shuttle with a Swingshot target (moby 557) ---- */

/* Goes along a smooth path and carries a Swingshot target (moby 758). While the hero swings from it, it goes slowly.
   0x00 to 0x14F are what follow_smooth_path uses. */
typedef struct SwingShuttleVars {
    PathFollowerVars follow; /* 0x000 */
    s32 target; /* 0x150 number of the moby with the Swingshot target */
    s32 target_point; /* 0x154 attachment point that it hangs from, -1: at `offset` from Moby.pos */
    s32 place_target; /* 0x158 SHUTTLE_PLACES_TARGET: it moves the target too */
    s32 voice; /* 0x15C */
    f32 offset[4]; /* 0x160 of the target, in the space of the shuttle */
    u8 pad_170[16];
    MobyRide ride; /* 0x180 */
    Manip rotor; /* 0x1C0 */
    f32 rotor_angle; /* 0x200 */
    s16 hero_swings; /* 0x204 */
    s16 unk_206; /* 0x206 only set to 0 here */
    u8 pad_208[4]; /* 0x208 has 114 in the data; nothing here reads it */
    s16 speed_timer; /* 0x20C while the speed changes */
    s16 pad_20E;
    f32 speed_timer_inverse; /* 0x210 1 / its first value */
    f32 normal_speed; /* 0x214 per frame */
    f32 slow_speed; /* 0x218 its speed when the hero let go */
    s32 off_cuboid; /* 0x21C while the hero is in it, it is not there; -1 for none */
} SwingShuttleVars;
typedef char swing_shuttle_vars_size[(0x220 == sizeof(SwingShuttleVars)) ? 1 : -1];

#define SHUTTLE_PLACES_TARGET 12345
#define SHUTTLE_SLOW_SPEED 0.005f /* per frame; it is not scaled for 50 Hz, like the normal speed */

extern LevelPath *oltanis_paths[];
extern char swing_shuttle_no_target_msg[];
extern struct Moby *oltanis_mobys MACRO_ADDR;
extern s32 swing_shuttle_slow_down_ticks MACRO_ADDR; /* 60 ticks */
extern s32 swing_shuttle_speed_up_ticks MACRO_ADDR; /* 90 ticks */
extern f32 swing_shuttle_hero_pull_speed SDATA(swing_shuttle_hero_pull_speed); /* metres per second */
extern float g_frame_time MACRO_ADDR;

#define LEVEL_MOBY(number) ((struct Moby *)((u8 *)oltanis_mobys + ((number) << 8)))

/* Shuttle: follows its path, turns its rotor and keeps the Swingshot target under it. When the hero hangs on, it slows
   down in one second; when the hero has landed or fallen 3 metres below it, it speeds up again in 1.5 seconds.
   In between, the hero who let go is still pulled to the place under the target, 3 metres per second.
   BUG: the way down in speed always begins at the normal one. A hero who catches the target again before it has sped
   up makes it jump to its normal speed first. */
void swing_shuttle_update_l14(struct Moby *m) {
    SwingShuttleVars *vars;
    Vec4 old_pos, old_rot, delta, base, offset;
    f32 rot_matrix[16];
    struct Moby *target;
    f32 pull, max_pull;

    if (m == 0)
        return;
    vars = (SwingShuttleVars *)m->pvars;
    if (vars == 0)
        return;
    if (vars->off_cuboid >= 0 && is_point_in_cuboid(&g_hero.motion.pos, vars->off_cuboid) != 0) {
        m->collision = 0;
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        if (vars->target >= 0) {
            struct Moby *off_target = LEVEL_MOBY(vars->target);
            off_target->collision = 0;
            off_target->flags = (off_target->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (u16)~MOBY_IS_TARGET;
        }
        return;
    }
    if (m->collision == 0) {
        m->flags &= (u16) ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        m->collision = m->pclass->collision;
        if (vars->target >= 0) {
            struct Moby *on_target = LEVEL_MOBY(vars->target);
            on_target->flags &= (u16) ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            on_target->collision = on_target->pclass->collision;
            on_target->flags |= MOBY_IS_TARGET;
        }
    }
    qcopy(&old_pos, &m->pos);
    qcopy(&old_rot, &m->rot);
    if (m->state == PATH_FOLLOWER_STARTS) {
        qcopy(&m->pos, &oltanis_paths[vars->follow.walk.path_number]->points[0]);
        vars->rotor_angle = 0.0f;
        vars->voice = -1;
        vars->unk_206 = 0;
        AttachManipulator(m, 0, &vars->rotor);
        if (vars->target == -1) {
            STUB_printf(swing_shuttle_no_target_msg, (s16)m->save_id);
            DeleteMoby(m);
            return;
        }
        vars->hero_swings = 0;
        vars->normal_speed = vars->follow.speed;
    }
    follow_smooth_path(m);
    target = LEVEL_MOBY(vars->target);
    if (vars->place_target == SHUTTLE_PLACES_TARGET) {
        if (vars->target_point != -1)
            moby_point_position(m, vars->target_point, &base);
        else
            qcopy(&base, &m->pos);
        euler_to_matrix(rot_matrix, &m->rot);
        transform_vector(&offset, vars->offset, rot_matrix);
        FastVecAdd(&target->pos, &base, &offset);
    }
    /* A voice that has ended leaves its number here, so the sound does not start again (the test asks for -1 twice). */
    if (vars->voice == -1 || (voice_is_playing(m, vars->voice) == 0 && vars->voice == -1))
        vars->voice = Moby_PlaySound(0, 4, m);
    vars->rotor_angle = FastAddRots(vars->rotor_angle, DEG(10));
    build_axis_rotation_quaternion(&vars->rotor.quat, 0, vars->rotor_angle);
    FastVecSub(&delta, &m->pos, &old_pos);
    get_moby_ride_from_poses(&vars->ride, &delta, &old_rot, &m->rot);
    if (g_hero.state.control_mode == HERO_MODE_GRAPPLE && g_hero.grapple_target == target) {
        if (vars->hero_swings == 0) {
            vars->hero_swings = 1;
            vars->speed_timer = scale_ticks(swing_shuttle_slow_down_ticks);
            vars->speed_timer_inverse = 1.0f / IntToFloat(vars->speed_timer);
        }
    } else {
        if (vars->hero_swings == 1) {
            if (g_hero.air_frames.s == 0 || g_hero.motion.pos.f[2] <= ((Vec4 *)&m->pos)->f[2] - 3.0f) {
                vars->hero_swings = 0;
                vars->speed_timer = scale_ticks(swing_shuttle_speed_up_ticks);
                vars->speed_timer_inverse = 1.0f / IntToFloat(vars->speed_timer);
                vars->slow_speed = vars->follow.speed;
            } else {
                qcopy(&base, &g_hero.motion.pos);
                FastVecSub(&delta, &target->pos, &base);
                delta.f[2] = 0.0f;
                pull = FastVecLength(&delta);
                max_pull = swing_shuttle_hero_pull_speed * g_frame_time;
                if (max_pull < pull)
                    pull = max_pull;
                vec_scale_to_length(&g_hero.motion.platform_delta, &delta, pull);
            }
        }
        if (vars->hero_swings == 0) {
            FastDecTimer(&vars->speed_timer);
            {
                f32 left = IntToFloat(vars->speed_timer) * vars->speed_timer_inverse;
                vars->follow.speed = vars->normal_speed + (vars->slow_speed - vars->normal_speed) * left;
            }
            return;
        }
    }
    FastDecTimer(&vars->speed_timer);
    {
        f32 left = IntToFloat(vars->speed_timer) * vars->speed_timer_inverse;
        vars->follow.speed = (vars->normal_speed - SHUTTLE_SLOW_SPEED) * left + SHUTTLE_SLOW_SPEED;
    }
}

/* ---- Wind (moby 610) ---- */

#define WIND_SPARKS 48

/* Wind that pushes the hero the way the moby looks, with dots of dust that fly along. The names of the cuboids are
   those of the error texts: "fxAct" and "fxArea". */
typedef struct WindVars {
    s32 push_cuboid; /* 0x000 it pushes the hero in here */
    f32 unk_04; /* 0x004 24 to 64; nothing reads it */
    f32 speed; /* 0x008 of the push, metres per second */
    s16 fade_timer; /* 0x00C the push ends slowly when the hero is out of it */
    s16 pushes; /* 0x00E */
    f32 fade_inverse; /* 0x010 1 / the first value of fade_timer */
    f32 area_length; /* 0x014 of fx_area along the wind, twice what it should be: see initialize_wind_spark */
    f32 area_half_width; /* 0x018 */
    f32 area_half_height; /* 0x01C */
    f32 spark_pos[WIND_SPARKS][4]; /* 0x020 w: size */
    s16 spark_timer[WIND_SPARKS]; /* 0x320 frames left */
    s16 spark_life[WIND_SPARKS]; /* 0x380 all its frames */
    s16 spark_alpha[WIND_SPARKS]; /* 0x3E0 */
    f32 spark_speed[WIND_SPARKS]; /* 0x440 per frame */
    s32 fx_act_cuboid; /* 0x500 nothing happens while the hero is not in it */
    s32 fx_area_cuboid; /* 0x504 where the dust flies */
    s16 rise_ticks; /* 0x508 how long until the push is at full speed */
    s16 rise_timer; /* 0x50A */
    f32 rise_inverse; /* 0x50C */
} WindVars;
typedef char wind_vars_size[(0x510 == sizeof(WindVars)) ? 1 : -1];

enum WindState { WIND_SETS_UP = 0, WIND_BLOWS = 1 };

/* The wind the hero is in, for other code; no reader is known. */
typedef struct WindPush {
    Vec4f velocity; /* 0x00 per frame */
    f32 on; /* 0x10 1 */
} WindPush;
extern WindPush wind_push_vector MACRO_ADDR;
extern char wind_control_no_push_cuboid_msg[];
extern char wind_control_no_fx_area_msg[];
extern char wind_control_no_fx_act_msg[];
extern LevelCuboid *l14_cuboids MACRO_ADDR;
extern int wind_push_fade_ticks SDATA(wind_push_fade_ticks); /* 30 ticks */
extern float wind_drift_speed SDATA(wind_drift_speed); /* 20 metres per second */

/* Wind: pushes the hero while they are in the air, or slide on ice, and have no Magneboots on. The push grows over
   rise_ticks and ends over 30 ticks; 15 on normal ground or with the Magneboots. */
void wind_control_update(Moby *m) {
    WindVars *vars = (WindVars *)m->pvars;
    float dir[4]; /* the way it blows; then the push of this frame */
    int i;

    if (m->state == WIND_SETS_UP) {
        m->state = WIND_BLOWS;
        if (vars->push_cuboid < 0) {
            STUB_printf(wind_control_no_push_cuboid_msg, *(short *)&m->save_id);
            DeleteMoby(m);
            return;
        }
        if (vars->fx_area_cuboid < 0) {
            STUB_printf(wind_control_no_fx_area_msg, *(short *)&m->save_id);
            DeleteMoby(m);
            return;
        }
        if (vars->fx_act_cuboid < 0) {
            STUB_printf(wind_control_no_fx_act_msg, *(short *)&m->save_id);
            DeleteMoby(m);
            return;
        }
        vars->pushes = 0;
        vars->area_length = FastVecLength(&l14_cuboids[vars->fx_area_cuboid].axis[0]) * 2.0f;
        vars->area_half_width = FastVecLength(&l14_cuboids[vars->fx_area_cuboid].axis[1]);
        vars->area_half_height = FastVecLength(&l14_cuboids[vars->fx_area_cuboid].axis[2]);
        vars->rise_timer = scale_ticks(vars->rise_ticks);
        vars->rise_inverse = 1.0f / IntToFloat(vars->rise_timer);
        dir[0] = FastCos(m->rot.z);
        dir[1] = FastSin(m->rot.z);
        dir[2] = 0.0f;
        for (i = 0; i < WIND_SPARKS; i++) {
            initialize_wind_spark(m, i, dir);
        }
    }
    if (is_point_in_cuboid(&g_hero.motion.pos, vars->fx_act_cuboid)) {
        Hero *hero;
        wind_push_vector.velocity.x = FastCos(m->rot.z) * (wind_drift_speed * g_frame_time);
        wind_push_vector.velocity.y = FastSin(m->rot.z) * (wind_drift_speed * g_frame_time);
        wind_push_vector.velocity.z = 0.0f;
        wind_push_vector.on = 1.0f;
        update_wind_sparks(m);
        hero = &g_hero;
        if (hero->magnet_mode == 0 && hero->camera_id != HERO_CAMERA_LEDGE &&
            (hero->on_ice_ground != 0 || hero->frames_off_ground.s != 0) &&
            is_point_in_cuboid(&g_hero.motion.pos, vars->push_cuboid)) {
            float push;
            FastDecTimer(&vars->rise_timer);
            push = (1.0f - IntToFloat(vars->rise_timer) * vars->rise_inverse) * (vars->speed * g_frame_time);
            vars->pushes = 1;
            dir[0] = FastCos(m->rot.z) * push;
            dir[1] = FastSin(m->rot.z) * push;
            dir[2] = 0.0f;
            FastVecAdd(&g_hero.motion.platform_delta, &g_hero.motion.platform_delta, dir);
            vars->fade_timer = scale_ticks(wind_push_fade_ticks);
            vars->fade_inverse = 1.0f / IntToFloat(vars->fade_timer);
            return;
        }
    }
    if (vars->pushes != 0 && vars->fade_timer != 0) {
        float left;
        float push;
        if (FastDecTimer(&vars->fade_timer)) {
            vars->pushes = 0;
            vars->rise_timer = scale_ticks(vars->rise_ticks);
            vars->rise_inverse = 1.0f / IntToFloat(vars->rise_timer);
        }
        if (g_hero.magnet_mode != 0 || g_hero.on_ice_ground == 0) {
            if (vars->fade_timer > scale_ticks(15)) {
                vars->fade_timer = scale_ticks(15);
                vars->fade_inverse = 1.0f / (float)vars->fade_timer;
            }
        }
        left = IntToFloat(vars->fade_timer) * vars->fade_inverse;
        push = (vars->speed * g_frame_time - 0.0f) * left + 0.0f;
        dir[0] = FastCos(m->rot.z) * push;
        dir[1] = FastSin(m->rot.z) * push;
        dir[2] = 0.0f;
        FastVecAdd(&g_hero.motion.platform_delta, &g_hero.motion.platform_delta, dir);
    }
}

extern int wind_spark_speed_min SDATA(wind_spark_speed_min); /* 15 to 40 metres per second */
extern int wind_spark_speed_max SDATA(wind_spark_speed_max);
extern float wind_spark_size_min SDATA(wind_spark_size_min); /* 2 to 6 */
extern float wind_spark_size_max SDATA(wind_spark_size_max);

/* Puts one dot of dust at the end of fx_area where the wind comes from, at a random place across it. It lives as long
   as it needs for the whole way.
   BUG: area_length is the whole length, and it starts that far from the middle and flies twice as far. Half of its
   way is before the area and after it. (At 50 Hz it flies only five sixths of that: the speed is already per 1/50
   second, so the life is right without scale_ticks, which makes it shorter.)
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002eb388. */
void initialize_wind_spark(struct Moby *m, int i, void *dir) {
    WindVars *vars = (WindVars *)m->pvars;
    float forward[4];
    float side[4];
    float up[4];
    float offset[4];
    float x, y, z;
    char *pos;
    int life;
    qcopy(forward, dir);
    up[0] = 0.0f;
    up[2] = 1.0f;
    up[1] = 0.0f;
    up[3] = 0.0f;
    FastVecCross(side, forward, up);
    qcopy(vars->spark_pos[i], &l14_cuboids[vars->fx_area_cuboid].pos);
    x = -vars->area_length;
    y = randf_sym(0.0f, vars->area_half_width);
    z = randf_sym(0.0f, vars->area_half_height);
    FastVecScale(offset, forward, x);
    pos = (char *)vars->spark_pos[i];
    FastVecAdd(pos, pos, offset);
    FastVecScale(offset, side, y);
    FastVecAdd(pos, pos, offset);
    FastVecScale(offset, up, z);
    FastVecAdd(pos, pos, offset);
    vars->spark_pos[i][3] = random_float_between(wind_spark_size_min, wind_spark_size_max);
    vars->spark_speed[i] = random_float_between(wind_spark_speed_min, wind_spark_speed_max) * g_frame_time;
    life = scale_ticks(truncate_float_to_s32(vars->area_length * 2.0f / vars->spark_speed[i]));
    vars->spark_timer[i] = life;
    vars->spark_life[i] = life;
    vars->spark_alpha[i] = 0;
}

extern int wind_spark_max_alpha SDATA(wind_spark_max_alpha); /* 50 */
extern int wind_spark_fade_ticks SDATA(wind_spark_fade_ticks); /* 30 */
extern CameraSystem l14_camera;

/* Moves the dots with the wind and sets how bright they are: up over 30 frames, down over the rest of their life.
   While the hero is in fx_area, only half of them come back, and one that comes near a camera that looks against the
   wind has at most 20 ticks left.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002eb568. */
void update_wind_sparks(struct Moby *m) {
    WindVars *vars = (WindVars *)m->pvars;
    float dir[4];
    float hero_place[4];
    float step[4];
    float part;
    int hero_is_in;
    int i;
    int max_alpha;
    short *alpha;
    float *pos;
    dir[0] = FastCos(m->rot.z);
    dir[1] = FastSin(m->rot.z);
    dir[2] = 0.0f;
    qcopy(hero_place, &g_hero.motion.pos);
    hero_place[2] += 1.0f;
    hero_is_in = is_point_in_cuboid(hero_place, vars->fx_area_cuboid);
    i = 0;
    pos = vars->spark_pos[0];
    alpha = vars->spark_alpha;
    do {
        if (FastDecTimer(&vars->spark_timer[i]) != 0) {
            if (hero_is_in == 0 || i < WIND_SPARKS / 2) {
                initialize_wind_spark(m, i, dir);
            }
        } else {
            max_alpha = wind_spark_max_alpha;
            if (vars->spark_life[i] - wind_spark_fade_ticks < vars->spark_timer[i]) {
                part = IntToFloat(vars->spark_life[i] - vars->spark_timer[i]);
                part = part / IntToFloat(wind_spark_fade_ticks);
            } else {
                part = IntToFloat(vars->spark_timer[i]);
                part = part / IntToFloat(vars->spark_life[i] - wind_spark_fade_ticks);
            }
            {
                int new_alpha = truncate_float_to_s32(((float)max_alpha - 0.0f) * part + 0.0f);
                *alpha = new_alpha;
                /* KEPT: the second store does nothing, but the registers depend on it. */
                if (new_alpha != 0) {
                    *alpha = new_alpha;
                }
            }
            FastVecScale(step, dir, vars->spark_speed[i]);
            FastVecAdd(pos, pos, step);
            if (hero_is_in != 0 && absolute_float(pos[0] - l14_camera.pos.f[0]) < 8.0f &&
                absolute_float(pos[1] - l14_camera.pos.f[1]) < 8.0f &&
                FastDiffRots(m->rot.z, l14_camera.rot.f[2]) > DEG(135)) {
                if (vars->spark_timer[i] > scale_ticks(20)) {
                    vars->spark_timer[i] = scale_ticks(20);
                }
            }
        }
        pos += 4;
        alpha++;
        i++;
    } while (i < WIND_SPARKS);
    add_late_draw_callback(draw_wind_sparks, m);
}

#define TEX_WIND_SPARK 48
extern int wind_spark_color SDATA(wind_spark_color); /* grey, 0x7F7F7F */
extern float wind_spark_quad_corners[4][4];
typedef unsigned int spark_quad_zero __attribute__((mode(TI)));

/* Draw callback: each dot as a square that turns to the camera.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002eb810. */
void draw_wind_sparks(struct Moby *m) {
    WindVars *vars = (WindVars *)m->pvars;
    WorldQuad quad;
    float to_world[4][4];
    float up[4];
    u32 color;
    int i;
    int k;
    quad.tex0 = GetEffectTex(TEX_WIND_SPARK);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GLOW_QUAD_ALPHA;
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    quad.uv[0][0] = 1.0f;
    quad.uv[0][1] = 1.0f;
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 1.0f;
    quad.uv[2][0] = 1.0f;
    quad.uv[2][1] = 0.0f;
    quad.uv[3][0] = 0.0f;
    quad.uv[3][1] = 0.0f;
    for (i = 0; i < WIND_SPARKS; i++) {
        if (vars->spark_timer[i] != 0) {
            color = wind_spark_color | (vars->spark_alpha[i] << 24);
            quad.color[3] = color;
            quad.color[2] = color;
            quad.color[1] = color;
            quad.color[0] = color;
            qcopy(to_world[3], vars->spark_pos[i]);
            *(spark_quad_zero *)up = 0;
            up[2] = 1.0f;
            up[3] = 1.0f;
            FastVecSub(to_world[0], vars->spark_pos[i], oltanis_camera_pos);
            vec_scale_to_length(to_world[0], to_world[0], 1.0f);
            FastVecCross(to_world[1], to_world[0], up);
            vec_scale_to_length(to_world[1], to_world[1], 1.0f);
            FastVecCross(to_world[2], to_world[1], to_world[0]);
            for (k = 0; k < 4; k++) {
                /* KEPT: spark_pos[i][3] gives other code. */
                FastVecScale(quad.corner[k], wind_spark_quad_corners[k],
                             ((WindVars *)((char *)vars + (i << 4)))->spark_pos[0][3]);
                transform_vector(quad.corner[k], quad.corner[k], to_world);
            }
            draw_world_quad(&quad, 0, 0);
        }
    }
}

/* ---- Mine that goes round a path (moby 643) ---- */

typedef struct PathMineVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 path; /* 0x60 row of oltanis_paths */
    s32 point; /* 0x64 the piece of the path it is on */
    f32 point_distance; /* 0x68 on that piece */
    f32 direction; /* 0x6C 1 or -1, at random */
    f32 velocity[3]; /* 0x70 */
    f32 glow_phase; /* 0x7C */
    f32 spin[3]; /* 0x80 per frame */
    u8 pad_8C[4];
} PathMineVars;
typedef char path_mine_vars_size[(0x90 == sizeof(PathMineVars)) ? 1 : -1];

enum PathMineState { PATH_MINE_SETS_UP = 0, PATH_MINE_MOVES = 1 };

extern char path_mine_no_path_msg[];
extern char path_mine_empty_path_msg[];
extern f32 path_mine_speed SDATA(path_mine_speed); /* 6 metres per second */
extern f32 path_mine_glow_rate SDATA(path_mine_glow_rate); /* 3 degrees per frame */

/* Path mine: goes round its path while it spins and pulses red. It blows up when the hero touches it or when it is
   hit, but not by another of these mines; then only the touch does damage.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002ec810. */
void looping_path_mine_update(struct Moby *m) {
    PathMineVars *vars = (PathMineVars *)m->pvars;
    float target[4];
    Vec4 push;
    s32 response;
    LevelPath *path;
    HitMessage *hit;
    int i;
    float pulse;
    int red;
    int green;

    switch (m->state) {
        case PATH_MINE_SETS_UP:
            if (vars->path == -1) {
                STUB_printf(path_mine_no_path_msg, (s16)m->save_id);
                DeleteMoby(m);
                return;
            }
            path = oltanis_paths[vars->path];
            if (path->count == 0) {
                STUB_printf(path_mine_empty_path_msg, (s16)m->save_id);
                DeleteMoby(m);
                return;
            }
            for (i = 0; i < path->count; i++) {
                f32 length = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
                path->points[i].w = length;
            }
            vars->point = 0;
            vars->point_distance = 0;
            vars->direction = random_integer_below(2) != 0 ? 1.0f : -1.0f;
            qcopy(&m->pos, &path->points[0]);
            m->state = PATH_MINE_MOVES;
            vars->spin[0] = random_float_between(DEG(3), DEG(6));
            vars->spin[1] = random_float_between(DEG(2), DEG(4));
            vars->spin[2] = random_float_between(DEG(1), DEG(2));
            clear_vector(vars->velocity);
            vars->glow_phase = randf_sym(0.0f, DEG(180));
            break;
        case PATH_MINE_MOVES:
            sample_path(oltanis_paths[vars->path], target, &vars->point, &vars->point_distance, 1,
                        path_mine_speed * g_frame_time * vars->direction);
            Spring(&m->pos.x, &vars->velocity[0], target[0], 0.02f, 0.2f, 0.0f);
            Spring(&m->pos.y, &vars->velocity[1], target[1], 0.02f, 0.2f, 0.0f);
            Spring(&m->pos.z, &vars->velocity[2], target[2], 0.02f, 0.2f, 0.0f);
            hit = MobyGetHitMessage(m, HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_ELECTRIC, 0);
            ComputeHitResponse(m, hit, &vars->info, 0, &response, 0, 0, 4);
            if ((response >= 2 && hit != 0 && ((Moby *)hit->source)->oclass != MOBY_CLASS_PATH_MINE) ||
                g_hero.coll_hit_moby == (u8 *)m) {
                clear_vector(&push);
                Moby_PlaySound(0, 0, m);
                if (g_hero.coll_hit_moby == (u8 *)m)
                    spawn_explosion(m, &push, &m->pos, 3.0f, 1.0f, 10, 20, 60, 3.0f, 5.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1,
                                    -1, 0);
                else
                    spawn_explosion(m, &push, &m->pos, 0.0f, 0.0f, 10, 20, 60, 3.0f, 5.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1,
                                    -1, 0);
                DeleteMoby(m);
                return;
            }
            m->rot.x = FastAddRots(m->rot.x, vars->spin[0]);
            m->rot.y = FastAddRots(m->rot.y, vars->spin[1]);
            m->rot.z = FastAddRots(m->rot.z, vars->spin[2]);
            vars->glow_phase = FastAddRots(vars->glow_phase, path_mine_glow_rate);
            pulse = FastSin(vars->glow_phase);
            red = truncate_float_to_s32(pulse * 48.0f) + 207;
            green = truncate_float_to_s32(pulse * 32.0f) + 48;
            m->glow_color = green << 16 | (0xFF000000 | green << 8) | red;
            break;
    }
}

/* ---- Bolt that a turret fires (moby 681) ---- */

/* The shot of a machine-gun turret (moby 30, heavy_interceptor_and_turrets.c). */
typedef struct FlyingBoltVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 origin; /* 0x10 */
    struct Moby *owner; /* 0x20 it does not hit this one */
    s32 hits_level; /* 0x24 0: it only hits mobys (COLL_NO_LEVEL); 1 in the only call */
    u8 pad_28[8];
} FlyingBoltVars;

/* Creates a bolt at `pos` that flies with `velocity`; returns it, or 0. */
char *spawn_flying_bolt(void *pos, float *velocity, int owner, int hits_level) {
    Moby *m = CreateMoby(MOBY_CLASS_TURRET_BOLT);
    if (m) {
        FlyingBoltVars *vars;
        *(int *)&m->rot.x = 0;
        m->update_dist = 255;
        m->draw_dist = 127;
        m->visible = 1;
        vars = (FlyingBoltVars *)m->pvars;
        m->rot.y = -fast_atan2(vector_length_xy(velocity), velocity[2]);
        m->rot.z = fast_atan2(velocity[0], velocity[1]);
        qcopy(&m->pos, pos);
        qcopy(&vars->origin, pos);
        qcopy(&vars->velocity, velocity);
        MobyBlendAnimation(m, 1, 0, scale_ticks(5));
        m->flags = 0x8 /* not known */ | MOBY_FADES;
        *(int *)&vars->owner = owner;
        vars->hits_level = hits_level;
        m->alpha = 16;
        moby_build_matrix(m);
    }
    return m;
}

/* KEPT: the name make_hit_descriptor is another address in this level's copy. */
extern void make_hit_descriptor_v(void *, struct Moby *, s32, void *, f32) __asm__("func_L00_0025A8C0");

/* What the last collision test hit. */
extern struct {
    u8 pad0[24];
    struct Moby *moby;
    u8 pad1C[4];
    Vec4 pos;
} oltanis_coll_hit;
extern char oltanis_coll_hit_normal[];

/* `dir` becomes `spark` plus the old `dir`, which is cut first to `k` times the length of `spark`. */
#define SET_SPARK(k)                                              \
    vec_scale_to_length(&dir, &dir, FastVecLength(&spark) * (k)); \
    FastVecAdd(&dir, &spark, &dir)

/* Bolt: flies 30 metres, then goes out in three puffs. On what it hits it throws five sparks and is gone. It passes
   through Scoutbots, three in one frame at most. Out of the level (0 to 1023) it is deleted.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002ece00. */
void flying_bolt_update(struct Moby *m) {
    FlyingBoltVars *vars = (FlyingBoltVars *)m->pvars;
    Vec4 old_pos;
    Vec4 new_pos;
    HitInfo sent_hit;
    Vec4 push;
    Vec4 dir;
    Vec4 spark;
    struct Moby *ignore;
    struct Moby *hit;
    int mask;
    int tries;
    int i;
    int j;

    qcopy(&old_pos, &m->pos);
    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
    qcopy(&new_pos, &m->pos);
    ignore = vars->owner;
    qcopy(&push, &vars->velocity);
    push.f[2] = 0.0f;
    vec_set_length_xy(&push, &push, 1.0f);
    tries = 0;
    push.f[2] = 1.0f;
    make_hit_descriptor_v(&sent_hit, m, HIT_FROM_MOBY | HIT_HURTS_HERO, &push, 1.0f);
    sent_hit.kind = HIT_KIND_SHOT;
    sent_hit.strength = 1;
    mask = vars->hits_level == 0;
    if (vec_distance_xy(&m->pos, &vars->origin) > 30.0f) {
        if (m->visible != 0) {
            for (i = 0; i < 3; i++) {
                spark.q = 0;
                spark.f[0] = random_float_between(-1.0f, 1.0f);
                spark.f[1] = random_float_between(-1.0f, 1.0f);
                spark.f[2] = random_float_between(-1.0f, 1.0f);
                dir.q = spark.q;
                SET_SPARK(0.1f);
                vec_scale_to_length(&dir, &dir, random_float_between(g_frame_time + g_frame_time, g_frame_time * 4.0f));
                spawn_puff_particle(&m->pos, &dir);
            }
        }
        DeleteMoby(m);
        return;
    }
    /* First without sending the hit; again with it when it is no Scoutbot. */
    while (tries < 3 && coll_line(&old_pos, &new_pos, mask, ignore, 0) != 0) {
        hit = oltanis_coll_hit.moby;
        tries++;
        if (hit != 0 && hit->oclass == MOBY_CLASS_SCOUTBOT) {
            qcopy(&old_pos, &oltanis_coll_hit.pos);
            ignore = hit;
            continue;
        }
        coll_line(&old_pos, &new_pos, mask, ignore, &sent_hit);
        qcopy(&m->pos, &oltanis_coll_hit.pos);
        if (m->visible != 0) {
            for (j = 0; j < 5; j++) {
                spark.q = 0;
                spark.f[0] = random_float_between(-1.0f, 1.0f);
                spark.f[1] = random_float_between(-1.0f, 1.0f);
                spark.f[2] = random_float_between(-1.0f, 1.0f);
                dir.q = spark.q;
                reflect_vector(&spark, &vars->velocity, oltanis_coll_hit_normal);
                SET_SPARK(0.5f);
                vec_scale_to_length(&dir, &dir, random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                spawn_fading_particle((char *)&m->pos, (char *)&dir, 0x7F2F4F6F,
                                      random_int_between(scale_ticks(10), scale_ticks(15)), 30000.0f);
            }
        }
        Moby_PlaySound(0, 0, m);
        DeleteMoby(m);
        return;
    }
    if (m->pos.x < 2.0f || m->pos.x > 1021.0f || m->pos.y < 2.0f || m->pos.y > 1021.0f || m->pos.z < 2.0f ||
        m->pos.z > 1021.0f) {
        DeleteMoby(m);
    }
}

/* ---- Lightning over the city (moby 684) ---- */

typedef struct LightningVars {
    s32 path; /* 0x00 the flashes start at a point of it */
    u8 pad_04[12];
} LightningVars;

enum LightningState {
    LIGHTNING_SETS_UP = 0,
    LIGHTNING_WAITS_FOR_SCENE = 1,
    LIGHTNING_SCENE_PLAYS = 2,
    LIGHTNING_FLASHES = 3
};

#define LIGHTNING_POINTS 40 /* of the main flash */
#define LIGHTNING_BRANCHES 3
#define LIGHTNING_BRANCH_POINTS 16
#define SPECIAL_ITEM_SAW_OLTANIS_SCENE 104 /* the first scene of the level was shown (assumed) */

extern int g_current_level_index MACRO_ADDR;
extern int oltanis_game_mode MACRO_ADDR;
extern LevelState oltanis_checkpoint_level_state;

extern int lightning_arc_interval_remaining_frames_gp SDATA(lightning_arc_interval_remaining_frames_gp);
extern int lightning_arc_interval_frames_gp SDATA(lightning_arc_interval_frames_gp); /* 180 ticks */
extern int lightning_arc_initialized_gp SDATA(lightning_arc_initialized_gp); /* 0: the next one gets a new form */
extern float lightning_displaced_endpoint_z_setting_gp SDATA(lightning_displaced_endpoint_z_setting_gp); /* 350 */
extern float lightning_visibility_radius_gp SDATA(lightning_visibility_radius_gp); /* radius: 10 */
extern float lightning_visibility_test_z_offset_gp SDATA(lightning_visibility_test_z_offset_gp); /* 10 */
extern int lightning_arc_remaining_frames MACRO_ADDR;
extern float lightning_arc_start_pos[] MACRO_ADDR; /* the point of the path; the flash is drawn from the other end */
extern float lightning_arc_end_pos[] MACRO_ADDR; /* up in the sky */

void update_branched_lightning_arc(char *owner);

/* Lightning controller. First it shows scene 0, once for a saved game; when that was seen before, it does nothing more,
   so there is no lightning. After the scene, 3 seconds after each flash has gone, it takes at random one of the first
   five points of its path that are in the picture and lets lightning strike there from the height 350. With no point in
   the picture it uses the place of the last flash again. */
void path_lightning_controller_update(Moby *m) {
    LightningVars *vars = (LightningVars *)m->pvars;
    int seen[5];
    float sphere[4];
    int state;
    if (m->state == LIGHTNING_SETS_UP) {
        if (g_current_level_index == LEVEL_OLTANIS)
            g_hero.pack_disabled = 1; /* Clank's pack does not work in the rain */
        m->state = LIGHTNING_WAITS_FOR_SCENE;
        m->update_dist = 255;
        lightning_arc_initialized_gp = 0;
        lightning_arc_interval_remaining_frames_gp = 0;
    }
    state = m->state;
    if (state == LIGHTNING_WAITS_FOR_SCENE) {
        unsigned char *special_items;
        if (oltanis_game_mode != GAME_MODE_PLAY)
            return;
        special_items = gSpecialItems;
        if (special_items[SPECIAL_ITEM_SAW_OLTANIS_SCENE] != 0)
            return;
        start_scene(0);
        special_items[SPECIAL_ITEM_SAW_OLTANIS_SCENE] = state;
        m->state = LIGHTNING_SCENE_PLAYS;
        hide_hero_ship();
        return;
    }
    if (state == LIGHTNING_SCENE_PLAYS) {
        if (oltanis_game_mode == GAME_MODE_CUTSCENE)
            return;
        m->state = LIGHTNING_FLASHES;
        show_hero_ship();
        return;
    }
    if (fast_dec_timer(&lightning_arc_interval_remaining_frames_gp) == 0)
        return;
    if (lightning_arc_initialized_gp == 0) {
        LevelPath *path = oltanis_paths[vars->path];
        int i;
        int count = 0;
        for (i = 0; i < path->count && count < 5; i++) {
            qcopy(sphere, &path->points[i]);
            sphere[2] += lightning_visibility_test_z_offset_gp;
            sphere[3] = lightning_visibility_radius_gp;
            if (FastBSphereCheck(sphere, 255.0f) > 0) {
                seen[count++] = i;
            }
        }
        if (count > 0) {
            int k = random_integer_below(count);
            qcopy(lightning_arc_start_pos, &path->points[seen[k]]);
            lightning_arc_start_pos[3] = 1.0f;
            qcopy(lightning_arc_end_pos, lightning_arc_start_pos);
            lightning_arc_end_pos[2] = lightning_displaced_endpoint_z_setting_gp;
            lightning_arc_end_pos[0] += randf_sym(0.0f, 20.0f);
            lightning_arc_end_pos[1] += randf_sym(0.0f, 20.0f);
            qcopy(&m->pos, lightning_arc_start_pos);
        }
    }
    update_branched_lightning_arc(m);
    if (lightning_arc_remaining_frames == 0) {
        lightning_arc_interval_remaining_frames_gp = scale_ticks(lightning_arc_interval_frames_gp);
        lightning_arc_initialized_gp = 0;
    }
}

/* The form of the flash. Its own space has x along it from the sky (0) to the ground, z to the side; y is 0. */
extern float lightning_main_arc_points[LIGHTNING_POINTS][4];
/* The last point but one. */
extern float lightning_main_arc_penultimate_point[];
/* From each point of a branch to the next, in the same space. */
extern float lightning_branch_points[LIGHTNING_BRANCHES][LIGHTNING_BRANCH_POINTS][4];
extern int lightning_branch_starts[] MACRO_ADDR; /* the point of the main flash where each branch begins */
/* The age of each point in frames; below 0 it is not there yet. KEPT: unsigned here, signed in
   draw_branched_lightning_arc: the code is lhu and lh. */
extern unsigned short lightning_main_arc_point_ages[LIGHTNING_POINTS];
extern unsigned short lightning_branch_point_ages[LIGHTNING_BRANCHES][LIGHTNING_BRANCH_POINTS];

extern int lightning_grow_ticks SDATA(lightning_grow_ticks); /* 10 until it reaches the ground */
extern int lightning_arc_life_min SDATA(lightning_arc_life_min); /* 56 to 90 ticks in all */
extern int lightning_arc_life_max SDATA(lightning_arc_life_max);
extern float lightning_arc_segment_length SDATA(lightning_arc_segment_length); /* between two points */
extern float lightning_side_step_min SDATA(lightning_side_step_min); /* 0 */
extern float lightning_side_step_max SDATA(lightning_side_step_max); /* 3 */
extern float lightning_arc_max_offset SDATA(lightning_arc_max_offset); /* 8 to the side */
extern float lightning_arc_pulse_speed SDATA(lightning_arc_pulse_speed); /* 18 degrees per frame */
extern float lightning_arc_pulse_progress SDATA(lightning_arc_pulse_progress); /* so far; one turn in all */
extern float lightning_arc_alpha_pulse_phase MACRO_ADDR;
extern int lightning_arc_alpha_pulse_offset MACRO_ADDR; /* KEPT: used as a short, but declared larger */
extern unsigned char lightning_arc_alpha_fade[] MACRO_ADDR; /* 0 full, 255 gone */
extern int lightning_arc_initial_lifetime_frames MACRO_ADDR;
extern float lightning_arc_inverse_fade_duration MACRO_ADDR; /* 1 / its frames after it has grown */
extern int lightning_arc_sound_pending MACRO_ADDR;
extern char *lightning_arc_owner_moby MACRO_ADDR;

void spawn_lightning_arc_particle_pairs(float *pos, int n);
void draw_branched_lightning_arc();

/* Lightning. The first time (lightning_arc_initialized_gp 0) it makes up the form: 40 points on the way down that move
   0 to 3 to one side at each step, and three branches of 16 pieces that begin at point 5 to 22 and go to the left and
   the right in turn. Then, in each frame, the points get older; when it has grown, there is thunder, it flickers once
   (if it lives longer than 60 ticks) and fades out, and while it is bright, three pairs of sparks fly up from the
   ground in each frame. */
void update_branched_lightning_arc(char *owner) {
    Vec4f delta;
    float length;
    float t;
    float side;
    float angle;
    float piece;
    int i;
    int j;
    int n;
    float *point;
    s32 *branch_starts;
    u16 *age;

    if (lightning_arc_initialized_gp == 0) {
        lightning_arc_initialized_gp = 1;
        lightning_arc_sound_pending = 1;
        lightning_arc_owner_moby = owner;
        i = 0;
        branch_starts = lightning_branch_starts;
        lightning_arc_pulse_progress = 0;
        FastVecSub(&delta, lightning_arc_end_pos, lightning_arc_start_pos);
        length = FastVecLength(&delta);
        lightning_arc_segment_length = length / IntToFloat(LIGHTNING_POINTS);
        lightning_arc_alpha_fade[0] = 0;
        for (; i < LIGHTNING_POINTS; i++) {
            age = &lightning_main_arc_point_ages[i];
            point = lightning_main_arc_points[i];
            point[1] = point[2] = 0.0f;
            point[3] = 1.0f;
            point[0] = lightning_arc_segment_length * (float)i;
            if (i < LIGHTNING_POINTS - 1) {
                point[2] = point[-2] + randf_sym(lightning_side_step_min, lightning_side_step_max);
                if (lightning_arc_max_offset < (*&point)[2]) { /* KEPT: `*&` */
                    point[2] = lightning_arc_max_offset;
                } else if (point[2] < -lightning_arc_max_offset) {
                    point[2] = -lightning_arc_max_offset;
                }
            }
            t = IntToFloat(i) / IntToFloat(LIGHTNING_POINTS);
            *age = truncate_float_to_s32((float)-scale_ticks(lightning_grow_ticks) * t + 0.0f);
        }
        lerp_vector(lightning_main_arc_penultimate_point, lightning_main_arc_penultimate_point - 4,
                    lightning_main_arc_penultimate_point + 4, 0.5f);
        side = -1.0f;
        lightning_arc_remaining_frames = lightning_arc_initial_lifetime_frames =
            scale_ticks(random_int_between(lightning_arc_life_min, lightning_arc_life_max));
        lightning_arc_inverse_fade_duration =
            1.0f / IntToFloat(lightning_arc_remaining_frames - scale_ticks(lightning_grow_ticks));
        if (random_integer_below(2) != 0) {
            side = 1.0f;
        }
        for (j = 0; j < LIGHTNING_BRANCHES; j++) {
            int start = random_int_between(5, 22);
            int m;
            float (*pieces)[4] = lightning_branch_points[j];
            u16 *ages = lightning_branch_point_ages[j];
            branch_starts[j] = start;
            ages[0] = lightning_main_arc_point_ages[start];
            pieces[0][0] = 0.0f;
            pieces[0][2] = 0.0f;
            piece = random_float_between(1.0f, 10.0f);
            angle = random_float_between(DEG(30), DEG(80)) * side;
            pieces[0][0] = piece * FastCos(angle);
            pieces[0][2] = piece * FastSin(angle);
            for (m = 1; m < LIGHTNING_BRANCH_POINTS; m++) {
                float turn;
                float new_angle;
                piece = random_float_between(1.0f, 10.0f);
                turn = randf_sym(0.0f, 40.0f) * DEG_TO_RAD;
                new_angle = FastAddRots(angle, turn);
                if (absolute_float(new_angle) > DEG(80) || (angle > 0.0f && new_angle < 0.0f) ||
                    (angle < 0.0f && new_angle > 0.0f)) {
                    angle = FastAddRots(angle, -turn);
                } else {
                    angle = new_angle;
                }
                lightning_branch_points[j][m][0] = piece * FastCos(angle);
                lightning_branch_points[j][m][2] = piece * FastSin(angle);
                lightning_branch_point_ages[j][m] = lightning_main_arc_point_ages[branch_starts[j] + m];
            }
            side = -side;
        }
    }
    if (owner == lightning_arc_owner_moby) {
        fast_dec_timer(&lightning_arc_remaining_frames);
        for (i = 0; i < LIGHTNING_POINTS; i++) {
            s16 new_age = ++lightning_main_arc_point_ages[i];
            if (scale_ticks(lightning_grow_ticks) < new_age) {
                lightning_main_arc_point_ages[i] = scale_ticks(lightning_grow_ticks);
            }
            if (i != 0) {
                if (i >= LIGHTNING_POINTS - 5) {
                    float count = 5.0f;
                    float *near_end = lightning_main_arc_points[i];
                    near_end[2] = near_end[2] + (0.0f - near_end[2]) * (IntToFloat(i - (LIGHTNING_POINTS - 5)) / count);
                }
            }
        }
        scale_ticks(lightning_grow_ticks);
        for (j = 0; j < LIGHTNING_BRANCHES; j++) {
            for (n = 0; n < LIGHTNING_BRANCH_POINTS; n++) {
                s16 new_age = ++lightning_branch_point_ages[j][n];
                if (scale_ticks(lightning_grow_ticks) < new_age) {
                    lightning_branch_point_ages[j][n] = scale_ticks(lightning_grow_ticks);
                }
            }
        }
        if (lightning_arc_remaining_frames <
            lightning_arc_initial_lifetime_frames - scale_ticks(lightning_grow_ticks)) {
            if (scale_ticks(60) < lightning_arc_initial_lifetime_frames) {
                if (lightning_arc_pulse_progress < DEG(360)) {
                    (*(short *)&lightning_arc_alpha_pulse_offset) =
                        truncate_float_to_s32(FastSin(lightning_arc_alpha_pulse_phase) * 128.0f);
                    lightning_arc_alpha_pulse_phase =
                        FastAddRots(lightning_arc_alpha_pulse_phase, lightning_arc_pulse_speed);
                    lightning_arc_pulse_progress += lightning_arc_pulse_speed * frame_scale;
                } else {
                    (*(short *)&lightning_arc_alpha_pulse_offset) = 0;
                }
            } else {
                (*(short *)&lightning_arc_alpha_pulse_offset) = 0;
            }
            lightning_arc_alpha_fade[0] = (unsigned char)(*(short *)&lightning_arc_alpha_pulse_offset) +
                                          truncate_float_to_s32(IntToFloat(lightning_arc_remaining_frames) *
                                                                    lightning_arc_inverse_fade_duration * -255.0f +
                                                                255.0f);
            if (lightning_arc_sound_pending != 0) {
                Moby_PlayLevelSound(0, 0, owner);
                lightning_arc_sound_pending = 0;
            }
            if (lightning_arc_alpha_fade[0] < 50) {
                spawn_lightning_arc_particle_pairs(lightning_arc_start_pos, 3);
            }
        } else {
            lightning_arc_alpha_fade[0] = 0;
        }
        add_late_draw_callback(draw_branched_lightning_arc, (struct Moby *)owner);
    }
}
/* ABGR without alpha */
extern int lightning_core_color SDATA(lightning_core_color); /* 0x7F7F7F */
extern int lightning_glow_color SDATA(lightning_glow_color); /* 0x7F4040 */
extern float lightning_arc_outer_half_width_end_gp SDATA(lightning_arc_outer_half_width_end_gp); /* 0.5 */
extern float lightning_arc_outer_half_width_start_gp SDATA(lightning_arc_outer_half_width_start_gp); /* 5 */
extern float lightning_arc_glow_width_scale SDATA(lightning_arc_glow_width_scale); /* 4 */

/* Draws the lightning bolt between two points: a chain of pairs of textured quads, a thin one and a wide glow, with
   three side branches. */
void draw_branched_lightning_arc(void) {
    CornerQuad quad[2];
    QuadCorner flash_to_world[4];
    QuadCorner half_width[2];
    QuadCorner at[2];
    QuadCorner to_world[4];
    QuadCorner branch_at[3];
    int alpha;
    int i;
    int j;
    QuadCorner *piece;
    short *age;
    int color;
    QuadCorner *second_point;

    quad[0].tex0 = GetEffectTex(TEX_GLOW_THIN);
    quad[0].alpha = GLOW_QUAD_ALPHA;
    quad[0].tex1 = GS_TEX1_SMOOTH;
    quad[0].clamp = GS_CLAMP_REPEAT;
    alpha = truncate_float_to_s32(IntToFloat(((short *)lightning_main_arc_point_ages)[0]) /
                                  IntToFloat(scale_ticks(lightning_grow_ticks)) * 255.0f) -
            lightning_arc_alpha_fade[0];
    if (alpha < 0)
        alpha = 0;
    if (alpha > 255)
        alpha = 255;
    color = lightning_core_color | (alpha << 24);
    quad[0].color[1] = color;
    quad[0].color[0] = color;
    quad[0].uv[0][0] = 0.0f;
    quad[0].uv[0][1] = 0.0f;
    quad[0].uv[1][0] = 0.0f;
    quad[0].uv[1][1] = 1.0f;
    quad[0].uv[2][0] = 1.0f;
    quad[0].uv[2][1] = 0.0f;
    quad[0].uv[3][0] = 1.0f;
    quad[0].uv[3][1] = 1.0f;
    FastMemCopy(&quad[1], &quad[0], sizeof(CornerQuad));
    quad[1].tex0 = GetEffectTex(TEX_GLOW_WIDE);
    quad[1].color[0] = quad[1].color[1] = lightning_glow_color | ((alpha >> 1) << 24);
    FastVecSub(&flash_to_world[0], lightning_arc_start_pos, lightning_arc_end_pos);
    vec_scale_to_length(&flash_to_world[0], &flash_to_world[0], 1.0f);
    flash_to_world[0].f[3] = 0.0f;
    flash_to_world[2].f[0] = 1.0f;
    flash_to_world[2].f[1] = 0.0f;
    flash_to_world[2].f[2] = 0.0f;
    flash_to_world[2].f[3] = 0.0f;
    FastVecCross(&flash_to_world[1], &flash_to_world[0], &flash_to_world[2]);
    vec_scale_to_length(&flash_to_world[1], &flash_to_world[1], 1.0f);
    flash_to_world[1].f[3] = 0.0f;
    FastVecCross(&flash_to_world[2], &flash_to_world[1], &flash_to_world[0]);
    flash_to_world[2].f[3] = 0.0f;
    qcopy(&flash_to_world[3], lightning_arc_end_pos);
    *(quad_zero *)&half_width[0] = 0;
    half_width[0].f[2] = lightning_arc_outer_half_width_start_gp;
    half_width[0].f[3] = 1.0f;
    *(quad_zero *)&half_width[1] = 0;
    half_width[1].f[2] = lightning_arc_outer_half_width_start_gp * lightning_arc_glow_width_scale;
    half_width[1].f[3] = 1.0f;
    qcopy(&quad[0].corner[0], &half_width[0]);
    FastVecScale(&quad[0].corner[1], &quad[0].corner[0], -1.0f);
    qcopy_nc(&quad[1].corner[0], &half_width[1]);
    FastVecScale(&quad[1].corner[1], &quad[1].corner[0], -1.0f);
    second_point = &lightning_main_arc_points[1];
    transform_vector(&at[0], second_point, &flash_to_world[0]);
    transform_vector(&at[1], second_point + 1, &flash_to_world[0]);
    qcopy(&to_world[0], &flash_to_world[0]);
    FastVecSub(&to_world[1], oltanis_camera_pos, &at[0]);
    vec_scale_to_length(&to_world[1], &to_world[1], 1.0f);
    FastVecCross(&to_world[2], &to_world[1], &to_world[0]);
    qcopy(&to_world[3], &at[0]);
    transform_vector(&quad[0].corner[0], &quad[0].corner[0], &to_world[0]);
    transform_vector(&quad[0].corner[1], &quad[0].corner[1], &to_world[0]);
    transform_vector(&quad[1].corner[0], &quad[1].corner[0], &to_world[0]);
    transform_vector(&quad[1].corner[1], &quad[1].corner[1], &to_world[0]);
    for (i = 1; i < LIGHTNING_POINTS; i++) {
        int point_alpha;
        float *ground = lightning_arc_start_pos;
        qcopy(&quad[0].corner[2], &half_width[0]);
        FastVecScale(&quad[0].corner[3], &quad[0].corner[2], -1.0f);
        qcopy(&quad[1].corner[2], &half_width[1]);
        FastVecScale(&quad[1].corner[3], &quad[1].corner[2], -1.0f);
        if (i == LIGHTNING_POINTS - 1) {
            qcopy(&at[0], ground);
        } else {
            transform_vector(&at[0], &lightning_main_arc_points[i], &flash_to_world[0]);
        }
        qcopy(&to_world[0], &flash_to_world[0]);
        FastVecSub(&to_world[1], oltanis_camera_pos, &at[0]);
        vec_scale_to_length(&to_world[1], &to_world[1], 1.0f);
        FastVecCross(&to_world[2], &to_world[1], &to_world[0]);
        qcopy(&to_world[3], &at[0]);
        transform_vector(&quad[0].corner[2], &quad[0].corner[2], &to_world[0]);
        transform_vector(&quad[0].corner[3], &quad[0].corner[3], &to_world[0]);
        transform_vector(&quad[1].corner[2], &quad[1].corner[2], &to_world[0]);
        transform_vector(&quad[1].corner[3], &quad[1].corner[3], &to_world[0]);
        if (i == LIGHTNING_POINTS - 1) {
            point_alpha = 0;
        } else {
            point_alpha = truncate_float_to_s32(IntToFloat(((short *)lightning_main_arc_point_ages)[i]) /
                                                IntToFloat(scale_ticks(lightning_grow_ticks)) * 255.0f) -
                          lightning_arc_alpha_fade[0];
            if (point_alpha < 0)
                point_alpha = 0;
            if (point_alpha > 255)
                point_alpha = 255;
        }
        quad[0].color[2] = quad[0].color[3] = lightning_core_color | (point_alpha << 24);
        quad[1].color[2] = quad[1].color[3] = lightning_glow_color | ((point_alpha >> 1) << 24);
        draw_world_quad(&quad[0], 0, 0);
        draw_world_quad(&quad[1], 0, 0);
        quad[0].color[0] = quad[0].color[1] = quad[0].color[2];
        quad[1].color[0] = quad[1].color[1] = quad[1].color[2];
        qcopy(&quad[0].corner[0], &quad[0].corner[2]);
        qcopy(&quad[0].corner[1], &quad[0].corner[3]);
        qcopy(&quad[1].corner[0], &quad[1].corner[2]);
        qcopy(&quad[1].corner[1], &quad[1].corner[3]);
        half_width[0].f[2] =
            lightning_arc_outer_half_width_start_gp +
            (lightning_arc_outer_half_width_end_gp - lightning_arc_outer_half_width_start_gp) *
                cubic_hermite_scalar(-1.0f, 0.0f, 1.0f, 0.0f, IntToFloat(i) / IntToFloat(LIGHTNING_POINTS));
        half_width[1].f[2] = half_width[0].f[2] * lightning_arc_glow_width_scale;
    }
    qcopy(&to_world[0], &flash_to_world[0]);
    qcopy(&to_world[1], &flash_to_world[1]);
    qcopy(&to_world[2], &flash_to_world[2]);
    for (j = 0; j < LIGHTNING_BRANCHES; j++) {
        float grown;
        short *all_ages = (short *)lightning_branch_point_ages;
        QuadCorner *all_pieces = lightning_branch_points;
        QuadCorner *first_piece;

        grown = IntToFloat(all_ages[j * LIGHTNING_BRANCH_POINTS]) / IntToFloat(scale_ticks(lightning_grow_ticks));
        alpha = truncate_float_to_s32(grown * 255.0f) - lightning_arc_alpha_fade[0];
        if (alpha < 0)
            alpha = 0;
        if (alpha > 255)
            alpha = 255;
        color = lightning_core_color | (alpha << 24);
        quad[0].color[1] = color;
        quad[0].color[0] = color;
        quad[1].color[0] = quad[1].color[1] = lightning_glow_color | ((alpha >> 1) << 24);
        half_width[0].f[2] =
            (lightning_arc_outer_half_width_start_gp +
             (lightning_arc_outer_half_width_end_gp - lightning_arc_outer_half_width_start_gp) *
                 cubic_hermite_scalar(-1.0f, 0.0f, 1.0f, 0.0f,
                                      IntToFloat(lightning_branch_starts[j]) / IntToFloat(LIGHTNING_POINTS))) *
            0.75f;
        half_width[1].f[2] = half_width[0].f[2] * 4.0f;
        qcopy(&quad[0].corner[0], &half_width[0]);
        FastVecScale(&quad[0].corner[1], &quad[0].corner[0], -1.0f);
        qcopy(&quad[1].corner[0], &half_width[1]);
        FastVecScale(&quad[1].corner[1], &quad[1].corner[0], -1.0f);
        qcopy(&branch_at[0], &lightning_main_arc_points[lightning_branch_starts[j]]);
        transform_vector(&branch_at[1], &branch_at[0], &flash_to_world[0]);
        first_piece = &all_pieces[j * LIGHTNING_BRANCH_POINTS];
        branch_at[0].f[0] += first_piece->f[0];
        branch_at[0].f[2] += first_piece->f[2];
        transform_vector(&branch_at[2], &branch_at[0], &flash_to_world[0]);
        qcopy(&to_world[3], &branch_at[1]);
        transform_vector(&quad[0].corner[0], &quad[0].corner[0], &to_world[0]);
        transform_vector(&quad[0].corner[1], &quad[0].corner[1], &to_world[0]);
        transform_vector(&quad[1].corner[0], &quad[1].corner[0], &to_world[0]);
        transform_vector(&quad[1].corner[1], &quad[1].corner[1], &to_world[0]);
        piece = first_piece + 1;
        age = &all_ages[j * LIGHTNING_BRANCH_POINTS + 1];
        for (i = 1; i < LIGHTNING_BRANCH_POINTS; i++) {
            qcopy(&quad[0].corner[2], &half_width[0]);
            FastVecScale(&quad[0].corner[3], &quad[0].corner[2], -1.0f);
            qcopy(&quad[1].corner[2], &half_width[1]);
            FastVecScale(&quad[1].corner[3], &quad[1].corner[2], -1.0f);
            qcopy_nc(&branch_at[1], &branch_at[2]);
            branch_at[0].f[0] += piece->f[0];
            branch_at[0].f[2] += piece->f[2];
            transform_vector(&branch_at[2], &branch_at[0], &flash_to_world[0]);
            qcopy(&to_world[3], &branch_at[1]);
            transform_vector(&quad[0].corner[2], &quad[0].corner[2], &to_world[0]);
            transform_vector(&quad[0].corner[3], &quad[0].corner[3], &to_world[0]);
            transform_vector(&quad[1].corner[2], &quad[1].corner[2], &to_world[0]);
            transform_vector(&quad[1].corner[3], &quad[1].corner[3], &to_world[0]);
            grown = IntToFloat(*age) / IntToFloat(scale_ticks(lightning_grow_ticks));
            alpha = truncate_float_to_s32(grown * 255.0f) - lightning_arc_alpha_fade[0];
            if (alpha < 0)
                alpha = 0;
            if (alpha > 255)
                alpha = 255;
            color = lightning_core_color | (alpha << 24);
            quad[0].color[3] = color;
            quad[0].color[2] = color;
            quad[1].color[2] = quad[1].color[3] = lightning_glow_color | ((alpha >> 1) << 24);
            draw_world_quad(&quad[0], 0, 0);
            draw_world_quad(&quad[1], 0, 0);
            quad[0].color[0] = quad[0].color[1] = quad[0].color[2];
            quad[1].color[0] = quad[1].color[1] = quad[1].color[2];
            qcopy(&quad[0].corner[0], &quad[0].corner[2]);
            qcopy(&quad[0].corner[1], &quad[0].corner[3]);
            qcopy(&quad[1].corner[0], &quad[1].corner[2]);
            qcopy(&quad[1].corner[1], &quad[1].corner[3]);
            half_width[0].f[2] *= 0.95f;
            half_width[1].f[2] = half_width[0].f[2] * 4.0f;
            age++;
            piece++;
        }
    }
}

extern float lightning_arc_particle_speed_range_start_gp SDATA(lightning_arc_particle_speed_range_start_gp); /* 0.05 */
extern float lightning_arc_particle_speed_range_end_gp SDATA(lightning_arc_particle_speed_range_end_gp); /* 0.5 */
extern float lightning_spark_gravity SDATA(lightning_spark_gravity); /* how much they fall each frame */
extern float lightning_arc_particle_scale_range_start_gp SDATA(lightning_arc_particle_scale_range_start_gp); /* 5 */
extern float lightning_arc_particle_scale_range_end_gp SDATA(lightning_arc_particle_scale_range_end_gp); /* 20 */

/* Throws `count` pairs of sparks up from `pos`, a blue one with a smaller white one in it that turns the other way.
   BUG: pos itself moves a little at random for each pair, and pos is the start of the flash. */
void spawn_lightning_arc_particle_pairs(float *pos, int count) {
    float velocity[4];
    float old_pos[4];
    float size, yaw, pitch;
    int spin, unused, i, life;
    Particle *particle;
    if (count > 0) {
        i = count;
        do {
            size = random_float_between(lightning_arc_particle_scale_range_start_gp,
                                        lightning_arc_particle_scale_range_end_gp);
            spin = random_integer_below(2);
            if (spin == 0)
                spin--;
            yaw = random_angle_radians();
            pitch = random_float_between(DEG(20), DEG(88));
            BuildSphericalOffset(velocity,
                                 random_float_between(lightning_arc_particle_speed_range_start_gp,
                                                      lightning_arc_particle_speed_range_end_gp),
                                 yaw, pitch);
            qcopy(old_pos, pos);
            pos[0] += randf_sym(0.0f, 0.15f);
            pos[1] += randf_sym(0.0f, 0.15f);
            pos[2] += randf_sym(0.0f, 0.15f);
            life = scale_ticks(60);
            particle = spawn_flare_particle(pos, life, size * 0.1f, size, 0x7F7F2020, 0, spin, velocity,
                                            lightning_spark_gravity);
            if (particle != 0) {
                particle->draw_range = truncate_float_to_s32(4.0f) + 112;
            }
            spin = -spin;
            particle = spawn_flare_particle(pos, scale_ticks(60), size * 0.07f, size * 0.7f, 0x7F7F7F7F, 1, spin,
                                            velocity, lightning_spark_gravity);
            if (particle != 0) {
                particle->draw_range = truncate_float_to_s32(4.0f) + 112;
            }
        } while (--i != 0);
    }
}

/* ---- The lift to the upper city and to Qwark (moby 685) ---- */

/* It has two ways up from the same place at the bottom: one to the upper city and one to Qwark. */
typedef struct CityLiftVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    MobyRide ride; /* 0x060 */
    s32 city_path; /* 0x0A0 row of oltanis_paths */
    s32 point; /* 0x0A4 the piece of the path it is on */
    f32 point_distance; /* 0x0A8 on that piece */
    f32 direction; /* 0x0AC 1 up, or at the top; -1 down, or at the bottom */
    f32 travelled; /* 0x0B0 on this ride */
    f32 city_length; /* 0x0B4 of city_path */
    s32 qwark_path; /* 0x0B8 */
    f32 qwark_length; /* 0x0BC */
    f32 velocity[3]; /* 0x0C0 of the springs that move it */
    u8 pad_0CC[4];
    f32 bottom_rot[3]; /* 0x0D0 its angles at the bottom */
    u8 pad_0DC[4];
    Vec4A city_rot; /* 0x0E0 at the top of each path */
    Vec4A qwark_rot; /* 0x0F0 */
    f32 rot_velocity[3]; /* 0x100 */
    u8 pad_10C[4];
    s32 qwark_mission; /* 0x110 done once the hero has come to Qwark */
    s32 rail_path; /* 0x114 the path that the hero on it may not leave */
    s32 bottom_cuboid; /* 0x118 when the hero is in one of these, the lift comes there; < 0 for none */
    s32 city_cuboid; /* 0x11C */
    s32 qwark_cuboid; /* 0x120 */
    s16 goes_to_qwark; /* 0x124 up from the bottom: the hero knows Qwark's place but has not bought the PDA */
    s16 volume; /* 0x126 of its sound, while it stops */
    f32 volume_velocity; /* 0x128 */
    s32 voice; /* 0x12C -1 none */
    s32 loop_volume; /* 0x130 below 0: not set yet */
    s32 clunk_volume; /* 0x134 of the sound when the hero steps on it */
    f32 glow_phase; /* 0x138 */
    u8 pad_13C[4];
} CityLiftVars;
typedef char city_lift_vars_size[(0x140 == sizeof(CityLiftVars)) ? 1 : -1];

enum CityLiftState {
    CITY_LIFT_SETS_UP = 0,
    CITY_LIFT_WAITS = 1,
    CITY_LIFT_RIDES = 2,
    CITY_LIFT_STOPS = 3, /* it is at the end and swings out */
    CITY_LIFT_ARRIVED = 4 /* until the hero steps off */
};

/* Moby.command of the lift */
enum CityLiftWay {
    LIFT_WAY_CITY = 0,
    LIFT_WAY_QWARK = 1,
    LIFT_WAY_QWARK_FROM_TOP = 2 /* it first goes to the top of qwark_path when it was at the bottom */
};

#define LIFT_RAIL_POINTS 11
#define LAST_PIECE(path) ((path)->count - 2)

#define VOICE_ROW_SIZE 112 /* of voice_pool, structs/voice.h */
/* Stops a voice if it still plays a sound of this moby. */
#define STOP_VOICE_OF(moby, voice)                                                   \
    if ((voice) != -1) {                                                             \
        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + (voice) * VOICE_ROW_SIZE); \
        if (row->owner == (moby) && row->state != VOICE_FREE) {                      \
            Sound_StopSlot(voice);                                                   \
        }                                                                            \
    }

extern s32 level_moby_killed[][64]; /* a bit for each save id */

/* KEPT: [level][mission] and [level][id >> 5] give other code. */
#define MISSION_STATE(mission) saved_mission_state[(mission) + (g_current_level_index << 4)]
#define KILLED_BITS_OF(id) (*(int *)((char *)level_moby_killed + (((id) >> 5) * 4 + (g_current_level_index << 8))))
#define KILLED_BITS(save_id) KILLED_BITS_OF((short)(save_id))
extern char *g_hero_ground_moby;

/* Lift: takes the hero up or down when they step on it, and waits where they are.
   - Up it goes to the upper city, or to Qwark while goes_to_qwark is set.
   - It glows while the hero is near, and brighter during the ride. Its sound gets softer while it stops.
   - The hero cannot walk off during the ride (lay_city_lift_rail_path).
   Once the hero has ridden it up to Qwark, the first ride down ends at once: Moby.command is still
   LIFT_WAY_QWARK_FROM_TOP, so the block at the start puts it back to the top. When the hero steps off and on again, it
   goes. (Read from the code, not seen in the game.) */
void city_lift_update(Moby *moby) {
    CityLiftVars *vars;
    LevelPath *path;
    float direction;
    float value;
    float speed;
    int cuboid;
    int voice;
    char old_pos[16];
    char old_rot[16];
    char step[16];
    float volume;

    vars = (CityLiftVars *)moby->pvars;
    if (moby->state != CITY_LIFT_SETS_UP) {
        if (moby->command == LIFT_WAY_QWARK_FROM_TOP) {
            if (vars->direction < 0.0f) {
                path = oltanis_paths[vars->qwark_path];
                vars->direction = -vars->direction;
                vars->point = LAST_PIECE(path);
                vars->point_distance = path->points[vars->point].w;
                moby->command = LIFT_WAY_QWARK;
            }
        }
    }
    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);

    switch (moby->state) {
        case CITY_LIFT_SETS_UP:
            moby->state = CITY_LIFT_WAITS;
            moby->command = LIFT_WAY_CITY;
            init_city_lift_paths(moby);
            qcopy(&moby->pos, &oltanis_paths[vars->city_path]->points[0]);
            qcopy(&moby->rot, vars->bottom_rot);
            {
                /* Killed means here: the hero has bought the PDA (send_city_lift_to_city_for_good). */
                unsigned short save_id = moby->save_id;
                int id = (short)save_id;
                if (oltanis_checkpoint_level_state.collected[id]) {
                    vars->goes_to_qwark = 0;
                } else if (((KILLED_BITS_OF(id) >> (save_id & 0x1F)) ^ 1) & 1) {
                    if (MISSION_STATE(vars->qwark_mission) != MISSION_DONE) {
                        vars->goes_to_qwark = 0;
                    } else {
                        vars->goes_to_qwark = 1;
                    }
                } else {
                    vars->goes_to_qwark = 0;
                }
            }
            moby->update_dist = 255;
            moby->glow_color = 0x80303030;
            vars->voice = -1;
            vars->loop_volume = -1;
            vars->clunk_volume = -1;
            vars->glow_phase = 0.0f;
            break;
        case CITY_LIFT_WAITS:
            pulse_city_lift_glow(moby);
            cuboid = vars->bottom_cuboid;
            if (cuboid >= 0) {
                if (is_point_in_cuboid(hero_pos, cuboid) != 0) {
                    moby->command = LIFT_WAY_CITY;
                    vars->direction = -1.0f;
                    vars->point = 0;
                    vars->point_distance = 0.0f;
                }
            }
            cuboid = vars->city_cuboid;
            if (cuboid >= 0 && is_point_in_cuboid(hero_pos, cuboid) != 0) {
                moby->command = LIFT_WAY_CITY;
                vars->point = LAST_PIECE(oltanis_paths[vars->city_path]);
                vars->point_distance = oltanis_paths[vars->city_path]->points[vars->point].w;
                vars->direction = 1.0f;
            }
            cuboid = vars->qwark_cuboid;
            if (cuboid >= 0 && is_point_in_cuboid(hero_pos, cuboid) != 0) {
                moby->command = LIFT_WAY_QWARK;
                vars->point = LAST_PIECE(oltanis_paths[vars->qwark_path]);
                vars->point_distance = oltanis_paths[vars->qwark_path]->points[vars->point].w;
                vars->direction = 1.0f;
            }
            if (g_hero.ground_moby == moby && g_hero.frames_off_ground.s == 0) {
                /* Not when they stand on it with their head down. US and PAL v1.00 do not look at that. */
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                if (0.0f < FastVecDot(&moby->rot_row2, &g_hero.moby->rot_row2))
#endif
                {
                    value = vec_distance_xy(&g_hero.motion.pos, &moby->pos);
                    if (value < 1.0f) {
                        voice = Moby_PlaySound(1, 0, (int)moby);
                        if (voice >= 0) {
                            if (vars->clunk_volume < 0) {
                                /* BUG: the volume that voice 1 has now, whatever it plays, and further down that
                                   of voice 0. Sounds 1 and 0 of the moby are meant (assumed). */
                                vars->clunk_volume = VOICE_ROW(1)->volume;
                            }
                            Sound_SetVolume(voice, vars->clunk_volume);
                        }
                        direction = vars->direction;
                        if (direction == -1.0f) {
                            if (vars->goes_to_qwark != 0) {
                                moby->command = LIFT_WAY_QWARK_FROM_TOP;
                            } else {
                                moby->command = LIFT_WAY_CITY;
                            }
                        }
                        moby->state = CITY_LIFT_RIDES;
                        vars->travelled = 0.0f;
                        vars->direction = -vars->direction;
                    }
                }
            }
            break;
        case CITY_LIFT_RIDES:
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(0, 4, (int)moby);
                /* BUG: -1 is "no voice", and 0 is a voice like the others: that one keeps its own volume. */
                if (vars->voice != 0) {
                    if (vars->loop_volume < 0) {
                        vars->loop_volume = VOICE_ROW(0)->volume;
                    }
                    Sound_SetVolume(vars->voice, vars->loop_volume);
                }
            }
            moby->glow_color = FastTweenColor(moby->glow_color, 0x80808040, 0.1f);
            if (move_city_lift(moby) != 0) {
                moby->state = CITY_LIFT_STOPS;
                vars->volume = vars->loop_volume;
            }
            lay_city_lift_rail_path(moby);
            FastVecSub(step, &moby->pos, old_pos);
            get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
            break;
        case CITY_LIFT_STOPS:
            speed = FastVecLength(vars->velocity);
            if (0.001f <= speed) {
                if (voice_is_playing(moby, vars->voice) == 0) {
                    vars->voice = Moby_PlaySound(0, 4, (int)moby);
                }
                volume = IntToFloat(vars->volume);
                {
                    float *volume_place = &volume;
                    value = IntToFloat(vars->loop_volume);
                    Spring(volume_place, &vars->volume_velocity, value * 0.25f, 0.003f, 0.2f, 0.0f);
                }
                vars->volume = truncate_float_to_s32(volume);
                if (vars->voice >= 0) {
                    Sound_SetVolume(vars->voice, vars->volume);
                }
                lay_city_lift_rail_path(moby);
            } else {
                pulse_city_lift_glow(moby);
                cuboid = vars->voice;
                STOP_VOICE_OF(moby, cuboid)
                vars->voice = -1;
                voice = Moby_PlaySound(1, 0, (int)moby);
                if (voice >= 0) {
                    Sound_SetVolume(voice, vars->clunk_volume / 3);
                }
                moby->state = CITY_LIFT_ARRIVED;
                if (g_hero_ground_moby != moby) {
                    moby->state = CITY_LIFT_WAITS;
                }
            }
            break;
        case CITY_LIFT_ARRIVED:
            pulse_city_lift_glow(moby);
            if (g_hero_ground_moby != moby) {
                moby->state = CITY_LIFT_WAITS;
            }
            break;
        default:
            break;
    }

    if (moby->state != CITY_LIFT_RIDES) {
        if (moby->state != CITY_LIFT_SETS_UP) {
            settle_city_lift(moby);
            if (g_hero_ground_moby == moby) {
                FastVecSub(step, &moby->pos, old_pos);
                get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
            }
        }
    }
}

/* Works out how long both paths and their pieces are and puts the lift at the bottom. Without a path for the way up,
   or with another number of points than 11 for the rail path, the lift is deleted.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002eef60. */
void init_city_lift_paths(struct Moby *m) {
    CityLiftVars *vars = (CityLiftVars *)m->pvars;
    LevelPath *path;
    LevelPath *city_path;
    Vec4A *first;
    int i;

    if (vars->city_path == -1) {
        DeleteMoby(m);
        return;
    }
    city_path = oltanis_paths[vars->city_path];
    if (city_path->count == 0 || vars->rail_path == -1 || oltanis_paths[vars->rail_path]->count != LIFT_RAIL_POINTS) {
        DeleteMoby(m);
        return;
    }

    vars->city_length = 0.0f;
    path = city_path;
    first = &path->points[0];
    for (i = 0; i < path->count - 1; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
        vars->city_length += path->points[i].w;
    }
    {
        f32 length = fast_vec_dist(&city_path->points[i], first);
        city_path->points[i].w = length;
    }

    path = oltanis_paths[vars->qwark_path];
    vars->qwark_length = 0.0f;
    for (i = 0; i < path->count - 1; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
        vars->qwark_length += path->points[i].w;
    }
    {
        f32 length = fast_vec_dist(&path->points[i], &path->points[0]);
        path->points[i].w = length;
    }
    vars->direction = -1.0f;
    vars->point_distance = 0.0f;
    vars->point = 0;
}

extern float city_lift_speed SDATA(city_lift_speed); /* 4 metres per second */

/* Moves the lift along its path in this frame and turns it from its angles at the bottom to those at the top; around x
   it turns only in the upper half. Returns 1 when it is at the end. */
int move_city_lift(char *m) {
    struct Moby *lift = (struct Moby *)m;
    CityLiftVars *vars = (CityLiftVars *)lift->pvars;
    float top_rot[4];
    float target[4];
    LevelPath *path;
    float length;
    float step;
    float part; /* of the way: 0 at the bottom, 1 at the top */
    float x_part;
    int at_end;
    if (lift->command == LIFT_WAY_CITY) {
        path = oltanis_paths[vars->city_path];
        length = vars->city_length;
        qcopy(top_rot, &vars->city_rot);
    } else {
        path = oltanis_paths[vars->qwark_path];
        length = vars->qwark_length;
        qcopy(top_rot, &vars->qwark_rot);
    }
    step = city_lift_speed * g_frame_time;
    at_end = sample_path(path, target, &vars->point, &vars->point_distance, 0, step * vars->direction);
    Spring(&lift->pos.x, &vars->velocity[0], target[0], 0.003f, 0.2f, 0.0f);
    Spring(&lift->pos.y, &vars->velocity[1], target[1], 0.003f, 0.2f, 0.0f);
    Spring(&lift->pos.z, &vars->velocity[2], target[2], 0.003f, 0.2f, 0.0f);
    vars->travelled += step;
    part = vars->travelled / length;
    if (1.0f < part)
        part = 1.0f;
    if (at_end != 0)
        part = 1.0f;
    if (vars->direction < 0.0f)
        part = 1.0f - part;
    if (0.0f < vars->direction) {
        x_part = 0.0f;
        if (0.5f < part)
            x_part = (part - 0.5f) + (part - 0.5f);
    } else {
        /* BUG: on the way down it is turned around x in the lower half, not in the upper one. */
        x_part = 1.0f;
        if (part <= 0.5f)
            x_part = part + part;
    }
    if (1.0f < x_part)
        x_part = 1.0f;
    lift->rot.x = interpolate_angle(vars->bottom_rot[0], top_rot[0], x_part);
    lift->rot.y = interpolate_angle(vars->bottom_rot[1], top_rot[1], part);
    lift->rot.z = interpolate_angle(vars->bottom_rot[2], top_rot[2], part);
    if (at_end != 0) {
        if (0.0f < vars->direction) {
            int last = LAST_PIECE(path);
            vars->point = last;
            vars->point_distance = path->points[last].w;
        } else {
            vars->point = 0;
            vars->point_distance = 0.0f;
        }
        return 1;
    }
    return 0;
}

/* Pulls the lift to the end of its path where it stands, or to which it was called; at the top also to its angles
   there. */
void settle_city_lift(Moby *m) {
    CityLiftVars *vars = (CityLiftVars *)m->pvars;
    float target[4];
    float top_rot[4];
    LevelPath *path;
    if (m->command == LIFT_WAY_CITY) {
        path = oltanis_paths[vars->city_path];
        qcopy(top_rot, &vars->city_rot);
    } else {
        path = oltanis_paths[vars->qwark_path];
        qcopy(top_rot, &vars->qwark_rot);
    }
    if (vars->direction > 0.0f) {
        qcopy(target, &path->points[path->count - 1]);
    } else {
        qcopy(target, &path->points[0]);
    }
    Spring(&m->pos.x, &vars->velocity[0], target[0], 0.003f, 0.2f, 0.0f);
    Spring(&m->pos.y, &vars->velocity[1], target[1], 0.003f, 0.2f, 0.0f);
    Spring(&m->pos.z, &vars->velocity[2], target[2], 0.003f, 0.2f, 0.0f);
    if (0.0f < vars->direction) {
        Spring(&m->rot.x, &vars->rot_velocity[0], top_rot[0], 0.003f, 0.2f, 0.0f);
        Spring(&m->rot.y, &vars->rot_velocity[1], top_rot[1], 0.003f, 0.2f, 0.0f);
        Spring(&m->rot.z, &vars->rot_velocity[2], top_rot[2], 0.003f, 0.2f, 0.0f);
    }
}

/* The hero stands before Qwark: the lift comes up to them, and takes the hero back to Qwark from the bottom.
   qwark_oltanis_update calls it in each frame that the hero is there, until the first talk. */
void call_city_lift_to_qwark(Moby *moby) {
    CityLiftVars *vars = (CityLiftVars *)moby->pvars;
    moby->command = vars->direction < 0.0f ? LIFT_WAY_QWARK_FROM_TOP : LIFT_WAY_QWARK;
    vars->goes_to_qwark = 1;
}

/* The hero has bought the PDA: from now on the lift goes to the city only, also after loading.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002ef5a8. */
void send_city_lift_to_city_for_good(Moby *m) {
    m->command = LIFT_WAY_CITY;
    ((CityLiftVars *)m->pvars)->goes_to_qwark = 0;
    level_moby_killed[g_current_level_index][(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
    oltanis_moby_killed[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
}

/* The 11 points around the floor of the lift, in its own space */
extern float city_lift_rail_points[LIFT_RAIL_POINTS][4];

/* Lays the rail path around the lift where it is now, and lets the hero not leave it in this frame. */
void lay_city_lift_rail_path(Moby *moby) {
    CityLiftVars *vars = (CityLiftVars *)moby->pvars;
    char *local = city_lift_rail_points;
    Vec4A *world = oltanis_paths[vars->rail_path]->points;
    int i = LIFT_RAIL_POINTS - 1;
    float one = 1.0f;
    struct Hero *hero;
    do {
        transform_vector_by_basis(world, local, &moby->rot_row0);
        local += 16;
        i--;
        FastVecAdd(world, world, &moby->pos);
        world->w = one;
        world++;
    } while (i >= 0);
    hero = &g_hero;
    hero->path_constrain_pending = vars->rail_path;
}

/* The light of the lift when it stands: pulses once a second while the hero is within 40 metres, else dark grey. */
void pulse_city_lift_glow(char *moby) {
    CityLiftVars *vars = (CityLiftVars *)((struct Moby *)moby)->pvars;
    struct Hero *hero = &g_hero;
    if (absolute_float(((struct Moby *)moby)->pos.x - hero->motion.pos.f[0]) > 40.0f ||
        absolute_float(((struct Moby *)moby)->pos.y - hero->motion.pos.f[1]) > 40.0f) {
        ((struct Moby *)moby)->glow_color = FastTweenColor(((struct Moby *)moby)->glow_color, 0x80303030, 0.1f);
    } else {
        int grey, color;
        float phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(360));
        vars->glow_phase = phase;
        grey = truncate_float_to_s32((FastSin(phase) * 4.0f - 3.0f) * 128.0f);
        if (grey > 128)
            grey = 128;
        else if (grey < 32)
            grey = 32;
        color = (grey << 16) | 0x80000000 | (grey << 8) | grey;
        ((struct Moby *)moby)->glow_color = FastTweenColor(((struct Moby *)moby)->glow_color, color, 0.1f);
    }
}

/* ---- Taxi (moby 712) ---- */

/* The taxi of Oltanis is one moby; it goes to where the hero is. */
typedef struct OltanisTaxiVars {
    TaxiVars taxi; /* 0x00 */
    Vec4A turn_pos; /* 0xE0 where it was when the hero sent it back while it landed */
    Vec4A turn_rot; /* 0xF0 */
    s32 call_cuboid[3]; /* 0x100 the hero in one of them calls it: by the ship, the upper city, the third stop */
    s32 pad_10C;
} OltanisTaxiVars;
typedef char oltanis_taxi_vars_size[(0x110 == sizeof(OltanisTaxiVars)) ? 1 : -1];

/* TaxiVars.stop here. The shared pvars/taxi.h has the names of the stops of Rilgar. */
enum OltanisTaxiStop {
    OLTANIS_STOP_SHIP = 0,
    OLTANIS_STOP_UPPER_CITY = 1,
    OLTANIS_STOP_SHIP_2 = 2, /* the same place as OLTANIS_STOP_SHIP; from here it goes to OLTANIS_STOP_THIRD */
    OLTANIS_STOP_THIRD = 3, /* at 242, 243, 56 */
    OLTANIS_STOP_RACEWAY = 4 /* none is placed */
};

enum OltanisTaxiState {
    OLTANIS_TAXI_SETS_UP = 0,
    OLTANIS_TAXI_WAITS = 1,
    OLTANIS_TAXI_HIDES = 2, /* for a second taxi, as on Rilgar; there is none here */
    OLTANIS_TAXI_STARTS = 3,
    OLTANIS_TAXI_FOLLOWS_PATH = 4,
    OLTANIS_TAXI_LANDS = 5,
    OLTANIS_TAXI_NOT_THERE_YET = 6, /* nothing here sets it */
    OLTANIS_TAXI_TURNS_BACK = 7 /* from where it was, to the start of the way back */
};

#define HELP_TAXI 4 /* the first number of try_set_help_message, and what oltanis_shown_help_message then has */

void initialize_taxi_stop_state_l14(char *);
void select_taxi_route_l14(char *);
void ask_taxi_destination_l14(char *);
Moby *find_taxi_at_stop_l14(char *, int);

/* KEPT: the floats first in both; the order of the arguments decides the order of the code. */
extern float ApproachWithVelocity_v(float, float, float, float, float *, float *) __asm__("func_00214D88");
extern void sample_camera_path_r2(float, int *, int, void *, float *, int) __asm__("func_00215CA8");

extern int oltanis_frame_count MACRO_ADDR;
extern int oltanis_shown_help_message MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern PadState g_controller_state;

#define STOP_CUBOID(vars, number) l14_cuboids[(vars)->taxi.stop[number]]

/* Puts the taxi at a stop at once: the level has only just begun. */
#define PUT_TAXI_AT(number)                                                        \
    vars->taxi.end_stop = number;                                                  \
    vars->taxi.start_stop = number;                                                \
    qcopy_nc(&moby->pos, &STOP_CUBOID(vars, vars->taxi.start_stop).pos);           \
    qcopy_nc(&moby->rot, &STOP_CUBOID(vars, vars->taxi.start_stop).rot);           \
    moby->state = OLTANIS_TAXI_WAITS;                                              \
    qcopy_nc(&vars->taxi.base_pos, &STOP_CUBOID(vars, vars->taxi.start_stop).pos); \
    qcopy_nc(&vars->taxi.base_rot, &STOP_CUBOID(vars, vars->taxi.start_stop).rot)

/* From one pose to the other: `part` 0 to 1. */
#define BLEND_TAXI_POSE(part)                                                                       \
    lerp_vector(&vars->taxi.base_pos, from_pos, to_pos, part);                                      \
    vars->taxi.base_rot.y = FastAddRots(FastSubRots(to_rot[1], from_rot[1]) * (part), from_rot[1]); \
    vars->taxi.base_rot.z = FastAddRots(FastSubRots(to_rot[2], from_rot[2]) * (part), from_rot[2])

/* Taxi: the hero stands on it and presses Triangle: it goes to the other end of its route. It also comes when it is
   called: the hero walks into the cuboid of a stop where it is not. In the first 10 ticks of the level it is put there
   at once. taxi_update_l05 (electric_gate.c) is the same for Rilgar, where each stop has a taxi of its own.
   BUG (assumed): start_stop 2 and 3 look mixed up when the hero is at the ship. A taxi at the third stop takes the way
   from the upper city, so it jumps to that first; one at stop 2, which is there already, starts from the third stop. */
void taxi_update_l14(Moby *moby) {
    OltanisTaxiVars *vars = (OltanisTaxiVars *)moby->pvars;
    float old_pos[4], old_rot[4], step[4], from_pos[4], to_pos[4], from_rot[4], to_rot[4], hero_offset[4];
    float to_taxi[16];
    /* KEPT: the literals stay in locals: this keeps the GCSE table size, and so the register order of moby->pos and
       moby->rot, as in the matched code. */
    int ticks = 10;
    int button = PAD_TRIANGLE;
    int loops = 0;
    int flags = 0;
    qcopy(old_pos, &moby->pos);
    qcopy(old_rot, &moby->rot);
    set_moby_map_point_state(moby, (moby->flags ^ 1) & 1);
    switch (moby->state) {
        case OLTANIS_TAXI_SETS_UP:
            vars->taxi.unk_B0 = -1;
            vars->taxi.voice = -1;
            initialize_taxi_stop_state_l14((char *)moby);
            break;
        case OLTANIS_TAXI_WAITS: {
            Hero *hero = &g_hero;
            if (hero->ground_moby == moby && hero->air_frames.s == 0) {
                /* The matrix is 16 floats: it takes from_pos and the three after it. */
                matrix_from_basis_rows(from_pos, &moby->rot_row0);
                FastVecSub(hero_offset, hero->motion.pos.f, &moby->pos);
                hero_offset[3] = 0;
                transform_vector(hero_offset, hero_offset, from_pos);
                if (absolute_float(hero_offset[1]) < 1.2f) {
                    select_taxi_route_l14((char *)moby);
                    ask_taxi_destination_l14((char *)moby);
                    if ((g_controller_state.pressed & button) && oltanis_shown_help_message == HELP_TAXI) {
                        Moby *other;
                        moby->state = OLTANIS_TAXI_STARTS;
                        other = find_taxi_at_stop_l14((char *)moby, vars->taxi.end_stop);
                        if (other != 0) {
                            other->state = OLTANIS_TAXI_HIDES;
                            other->flags |= MOBY_HIDDEN;
                            other->visible = 0;
                            other->collision = 0;
                        }
                        vars->taxi.unk_B0 = -1;
                    }
                }
            } else {
                if (vars->call_cuboid[0] >= 0 && vars->taxi.start_stop != OLTANIS_STOP_SHIP &&
                    is_point_in_cuboid(&g_hero.motion.pos, vars->call_cuboid[0])) {
                    if (oltanis_frame_count < scale_ticks(ticks)) {
                        PUT_TAXI_AT(OLTANIS_STOP_SHIP);
                    } else {
                        if (vars->taxi.start_stop == OLTANIS_STOP_SHIP_2) {
                            vars->taxi.start_stop = OLTANIS_STOP_THIRD;
                        } else {
                            vars->taxi.start_stop = OLTANIS_STOP_UPPER_CITY;
                        }
                        select_taxi_route_l14((char *)moby);
                        moby->state = OLTANIS_TAXI_STARTS;
                    }
                }
                if (vars->call_cuboid[1] >= 0 && vars->taxi.start_stop != OLTANIS_STOP_UPPER_CITY &&
                    is_point_in_cuboid(&g_hero.motion.pos, vars->call_cuboid[1])) {
                    if (oltanis_frame_count < scale_ticks(ticks)) {
                        PUT_TAXI_AT(OLTANIS_STOP_UPPER_CITY);
                    } else {
                        vars->taxi.start_stop = OLTANIS_STOP_SHIP;
                        select_taxi_route_l14((char *)moby);
                        moby->state = OLTANIS_TAXI_STARTS;
                    }
                }
                if (vars->call_cuboid[2] >= 0 && vars->taxi.start_stop < OLTANIS_STOP_SHIP_2 &&
                    is_point_in_cuboid(&g_hero.motion.pos, vars->call_cuboid[2])) {
                    if (oltanis_frame_count < scale_ticks(ticks)) {
                        PUT_TAXI_AT(OLTANIS_STOP_SHIP_2);
                    } else {
                        vars->taxi.start_stop = OLTANIS_STOP_SHIP_2;
                        select_taxi_route_l14((char *)moby);
                        moby->state = OLTANIS_TAXI_STARTS;
                    }
                }
            }
            break;
        }
        case OLTANIS_TAXI_STARTS: {
            Hero *hero = &g_hero;
            if (hero->ground_moby == moby && hero->air_frames.s == 0) {
                follow_camera_set_distance(7.0f, 0.002f, 0);
            }
            ApproachWithVelocity_v(1.0f, g_frame_time_sq, g_frame_time_sq, g_frame_time * 0.5f, &vars->taxi.blend,
                                   &vars->taxi.blend_vel);
            qcopy_nc(from_pos, &STOP_CUBOID(vars, vars->taxi.start_stop).pos);
            qcopy_nc(from_rot, &STOP_CUBOID(vars, vars->taxi.start_stop).rot);
            sample_camera_path_r2(0.0f, vars->taxi.path, loops, to_pos, to_rot, flags);
            BLEND_TAXI_POSE(vars->taxi.blend);
            if (1.0f <= vars->taxi.blend) {
                vars->taxi.blend = 0.0f;
                vars->taxi.blend_vel = 0.0f;
                moby->state = OLTANIS_TAXI_FOLLOWS_PATH;
            }
            break;
        }
        case OLTANIS_TAXI_TURNS_BACK: {
            float part;
            ApproachWithVelocity_v(1.0f, g_frame_time_sq, g_frame_time_sq, g_frame_time * 0.5f, &vars->taxi.blend,
                                   &vars->taxi.blend_vel);
            qcopy(from_pos, &vars->turn_pos);
            qcopy(from_rot, &vars->turn_rot);
            sample_camera_path(vars->taxi.path, loops, to_pos, to_rot, flags, 0.0f);
            part = cubic_hermite_scalar(1.0f, 0.0f, 1.0f, 0.0f, vars->taxi.blend);
            BLEND_TAXI_POSE(part);
            if (1.0f <= vars->taxi.blend) {
                vars->taxi.blend = 0.0f;
                vars->taxi.blend_vel = 0.0f;
                moby->state = OLTANIS_TAXI_FOLLOWS_PATH;
            }
            break;
        }
        case OLTANIS_TAXI_FOLLOWS_PATH: {
            Hero *hero = &g_hero;
            if (hero->ground_moby == moby && hero->air_frames.s == 0) {
                follow_camera_set_distance(7.0f, 0.003f, 0);
            }
            if (advance_taxi_on_route((char *)moby)) {
                vars->taxi.blend = 0.0f;
                vars->taxi.blend_vel = 0.0f;
                moby->state = OLTANIS_TAXI_LANDS;
            }
            break;
        }
        case OLTANIS_TAXI_LANDS: {
            Hero *hero;
            ApproachWithVelocity_v(1.0f, g_frame_time_sq, g_frame_time_sq, g_frame_time * 0.25f, &vars->taxi.blend,
                                   &vars->taxi.blend_vel);
            qcopy_nc(to_pos, &STOP_CUBOID(vars, vars->taxi.end_stop).pos);
            qcopy_nc(to_rot, &STOP_CUBOID(vars, vars->taxi.end_stop).rot);
            sample_camera_path(vars->taxi.path, loops, from_pos, from_rot, flags, (float)vars->taxi.path->count);
            BLEND_TAXI_POSE(vars->taxi.blend);
            if (1.0f <= vars->taxi.blend) {
                vars->taxi.blend = 0.0f;
                vars->taxi.blend_vel = 0.0f;
                moby->state = OLTANIS_TAXI_WAITS;
                move_hidden_taxi_to_free_stop((char *)moby);
            }
            hero = &g_hero;
            if (hero->ground_moby == moby && hero->air_frames.s == 0) {
                matrix_from_basis_rows(to_taxi, &moby->rot_row0);
                FastVecSub(hero_offset, hero->motion.pos.f, &moby->pos);
                hero_offset[3] = 0;
                transform_vector(hero_offset, hero_offset, to_taxi);
                if (absolute_float(hero_offset[1]) < 1.2f) {
                    ask_taxi_destination_l14((char *)moby);
                    if (g_controller_state.pressed & button) {
                        qcopy(&vars->turn_pos, &vars->taxi.base_pos);
                        qcopy(&vars->turn_rot, &vars->taxi.base_rot);
                        initialize_taxi_stop_state_l14((char *)moby);
                        vars->taxi.start_stop = vars->taxi.end_stop;
                        select_taxi_route_l14((char *)moby);
                        moby->state = OLTANIS_TAXI_TURNS_BACK;
                        qcopy(&vars->taxi.base_pos, &vars->turn_pos);
                        qcopy(&vars->taxi.base_rot, &vars->turn_rot);
                        {
                            Moby *other = find_taxi_at_stop_l14((char *)moby, vars->taxi.end_stop);
                            if (other != 0) {
                                other->state = OLTANIS_TAXI_HIDES;
                                other->flags |= MOBY_HIDDEN;
                                other->visible = 0;
                                other->collision = 0;
                            }
                        }
                    }
                }
            }
            break;
        }
        case OLTANIS_TAXI_NOT_THERE_YET: {
            unsigned char *t = saved_mission_state;
            int k = g_current_level_index * 16;
            if (t[vars->taxi.mission_a + k] == MISSION_DONE || t[vars->taxi.mission_b + k] == MISSION_DONE) {
                struct MobyClass *model = moby->pclass;
                unsigned short bits = moby->flags;
                int value = model->collision;
                moby->visible = 1;
                moby->collision = value;
                moby->flags = bits & (u16)~MOBY_HIDDEN;
                moby->state = OLTANIS_TAXI_WAITS;
            }
            break;
        }
    }
    sway_taxi((char *)moby);
    if (moby->state >= OLTANIS_TAXI_STARTS && moby->state <= OLTANIS_TAXI_FOLLOWS_PATH) {
        Hero *hero = &g_hero;
        if (hero->ground_moby == moby && hero->air_frames.s == 0) {
            hero->jump_lock_timer = 2;
            hero->carried_timer = 2;
            lay_taxi_barrier_path((char *)moby);
        }
        if (voice_is_playing(moby, vars->taxi.voice) == 0) {
            vars->taxi.voice = Moby_PlaySound(0, 4, moby);
        }
    } else if (voice_is_playing(moby, vars->taxi.voice) != 0) {
        int voice = vars->taxi.voice;
        STOP_VOICE_OF(moby, voice)
        vars->taxi.voice = -1;
    }
    FastVecSub(step, &moby->pos, old_pos);
    get_moby_ride_from_poses(&vars->taxi.ride, step, old_rot, &moby->rot);
}

/* Finds the stop that the taxi stands at and puts it there. The place by the ship is found as OLTANIS_STOP_SHIP.
   BUG: at no stop, start_stop is -1, and the end reads the word before stop[]; and the test of the fifth stop, which
   has the number -1, reads before the cuboids. The one taxi is placed at the ship.
   Adapted from Lombyte's project (the US decompilation): FUN_L14_002f1040. */
void initialize_taxi_stop_state_l14(char *m) {
    Moby *moby = (Moby *)m;
    TaxiVars *vars = (TaxiVars *)moby->pvars;
    int i;
    vars->start_stop = -1;
    for (i = 0; i < 5; i++) {
        if (fast_vec_dist(&moby->pos, &l14_cuboids[vars->stop[i]].pos) < 1.0f) {
            vars->start_stop = i;
            break;
        }
    }
    moby->state = OLTANIS_TAXI_WAITS;
    {
        int number = vars->stop[vars->start_stop];
        LevelCuboid *cuboids = l14_cuboids;
        qcopy(&vars->base_pos, &cuboids[number].pos);
        qcopy(&vars->base_rot, &cuboids[number].rot);
    }
}

/* Picks the route from the stop where the taxi stands and how fast it goes: at most 5 metres per second, if all pieces
   of the path were as long as the first. */
void select_taxi_route_l14(char *moby) {
    TaxiVars *vars = (TaxiVars *)((struct Moby *)moby)->pvars;
    LevelPath *path;
    float length;
    float speed;
    float accel;
    float inverse;

    switch (vars->start_stop) {
        case OLTANIS_STOP_SHIP:
            vars->path = oltanis_paths[vars->route[0]];
            vars->end_stop = OLTANIS_STOP_UPPER_CITY;
            break;
        case OLTANIS_STOP_UPPER_CITY:
            vars->path = oltanis_paths[vars->route[1]];
            vars->end_stop = OLTANIS_STOP_SHIP;
            break;
        case OLTANIS_STOP_SHIP_2:
            vars->path = oltanis_paths[vars->route[2]];
            vars->end_stop = OLTANIS_STOP_THIRD;
            break;
        case OLTANIS_STOP_THIRD:
            vars->path = oltanis_paths[vars->route[3]];
            vars->end_stop = OLTANIS_STOP_SHIP;
            break;
        case OLTANIS_STOP_RACEWAY:
            break;
    }
    path = vars->path;
    length = fast_vec_dist(&path->points[0], &path->points[1]);
    length = length * (float)vars->path->count;
    speed = g_frame_time * 5.0f;
    accel = g_frame_time_sq * 2.5f;
    inverse = 1.0f / length;
    *(int *)&vars->blend_vel = 0;
    *(int *)&vars->blend = 0;
    vars->path_speed = speed * inverse;
    vars->path_accel = accel * inverse;
}

extern int oltanis_moby_group_count MACRO_ADDR;
extern unsigned short *oltanis_moby_groups[];

/* Returns the taxi of the same group that stands at `stop`, or 0. The one taxi here is in no group, so it is always 0.
   find_taxi_at_stop (trigger_switches_and_hoverboard.c) does the same. */
Moby *find_taxi_at_stop_l14(char *moby, int stop) {
    u16 *entry;
    struct Moby *mobys;
    int index;

    if (((Moby *)moby)->group < oltanis_moby_group_count && (entry = oltanis_moby_groups[((Moby *)moby)->group]) != 0) {
        mobys = oltanis_mobys;
        do {
            index = *entry & 0x7FFF;
            if (((TaxiVars *)mobys[index].pvars)->start_stop == stop) {
                goto found;
            }
        } while ((s16)*entry++ >= 0); /* the top bit marks the last one */
    }
    return 0;
found:
    return &oltanis_mobys[index];
}

/* Asks the player whether to fly from the stop where the taxi is, or where it lands. */
void ask_taxi_destination_l14(char *moby) {
    TaxiVars *vars = (TaxiVars *)((Moby *)moby)->pvars;
    int stop = vars->start_stop;
    if (((Moby *)moby)->state == OLTANIS_TAXI_LANDS) {
        stop = vars->end_stop;
    }
    switch (stop) {
        case OLTANIS_STOP_SHIP:
            try_set_help_message(HELP_TAXI, TEXT_ASK_TAXI_TO_UPPER_CITY);
            break;
        case OLTANIS_STOP_UPPER_CITY:
            try_set_help_message(HELP_TAXI, TEXT_ASK_TAXI_TO_SHIP);
            break;
        case OLTANIS_STOP_SHIP_2:
            try_set_help_message(HELP_TAXI, TEXT_ASK_TAXI_TO_SHIP);
            break;
        case OLTANIS_STOP_THIRD:
            try_set_help_message(HELP_TAXI, TEXT_ASK_TAXI_TO_SHIP);
            break;
        case OLTANIS_STOP_RACEWAY:
            try_set_help_message(HELP_TAXI, TEXT_ASK_GO_TO_RACEWAY);
            break;
        default:
            try_set_help_message(HELP_TAXI, TEXT_ASK_TAKE_TAXI);
            break;
    }
}

/* ---- Qwark, who sells the PDA (moby 851) ---- */

typedef struct QwarkOltanisVars {
    DialogState dialog; /* 0x00 */
    s32 near_cuboid; /* 0x40 where the hero can talk to him; to come here is a mission */
    s32 lift; /* 0x44 number of the lift (moby 685) */
    s32 checkpoint_cuboid; /* 0x48 where the hero then comes back after death */
    u8 pad_4C[52];
    JointTurn head; /* 0x80 */
    JointTurn waist; /* 0x100 */
    Vec4A look_place; /* 0x180 what he looks at while the hero stands still */
    u8 pad_190[4];
    s32 moving_timer; /* 0x194 while it runs, he looks at the hero */
    s32 look_timer; /* 0x198 until he looks somewhere else */
    s32 pad_19C;
} QwarkOltanisVars;
typedef char qwark_oltanis_vars_size[(0x1A0 == sizeof(QwarkOltanisVars)) ? 1 : -1];

enum QwarkOltanisState {
    QWARK_SETS_UP = 0,
    QWARK_WAITS = 1,
    QWARK_TALKS = 2,
    QWARK_GOES = 3 /* nothing here sets it */
};

/* DialogState.last_step after the talk */
#define QWARK_SOLD_PDA 3
#define QWARK_SOLD_PDA_AGAIN 4 /* the hero has it from an earlier game (assumed) */

/* KEPT: this function reaches both tables through one base. */
#define MISSION_STATE_VIA(mission) VIA_BASE(saved_mission_state)[(mission) + (g_current_level_index << 4)]
#define KILLED_BITS_VIA(save_id) \
    (*(int *)(VIA_BASE(level_moby_killed) + (((short)(save_id) >> 5) * 4 + (g_current_level_index << 8))))
extern unsigned char help_stats_base[] NOT_SDA;

extern char qwark_oltanis_dialogue_name[];
extern unsigned char gCheats[] MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;

/* Qwark in disguise, high above the upper city. When the hero comes near for the first time, that mission is done, the
   checkpoint is here and the lift comes up. After the talk the hero has the PDA, the game is saved and he is gone for
   good. While he stands, he looks at a hero who moves in front of him, within 8 metres, else at random places.
   shady_salesman_update of Rilgar looks around in the same way. */
void qwark_oltanis_update(Moby *m) {
    QwarkOltanisVars *vars = (QwarkOltanisVars *)m->pvars;
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    if (m->visible != 0) {
        if (fast_vec_dist(&m->pos, oltanis_camera_pos) < 28.0f) {
            set_ground_height_band(m);
            m->shadow_range = 22;
        }
    }
    switch (m->state) {
        case QWARK_SETS_UP: {
            unsigned short save_id;
            if (oltanis_checkpoint_level_state.collected[(short)(save_id = m->save_id)] != 0 ||
                (KILLED_BITS_VIA(save_id) >> (save_id & 0x1F)) & 1) {
                DeleteMoby(m);
                return;
            }
            if (vars->lift == -1 || vars->checkpoint_cuboid == -1) {
                DeleteMoby(m);
                return;
            }
            vars->dialog.name = qwark_oltanis_dialogue_name;
            DialogRequest_Init(m, &vars->dialog);
            vars->dialog.starts_itself = 1;
            m->state = QWARK_WAITS;
            break;
        }
        case QWARK_WAITS:
            /* The first talk starts by itself as soon as the hero is in near_cuboid: the range is 255. */
            if (vars->dialog.starts_itself == 1 && is_point_in_cuboid(&g_hero.motion.pos, vars->near_cuboid) != 0) {
                if (MISSION_STATE_VIA(m->mission) != MISSION_DONE) {
                    LevelCuboid *place;
                    mission_set_done((unsigned char)m->mission);
                    place = &l14_cuboids[vars->checkpoint_cuboid];
                    set_checkpoint(&place->pos, &place->rot);
                }
                call_city_lift_to_qwark(&oltanis_mobys[vars->lift]);
                vars->dialog.range = 255.0f;
            } else {
                vars->dialog.range = 1.7f;
            }
            if (Npc_TryStartDialog(m, &vars->dialog) != 0) {
                set_hero_in_front_of_moby_after_scene(3.0f, m);
                m->state = QWARK_TALKS;
            }
            break;
        case QWARK_TALKS:
            if (oltanis_game_mode == GAME_MODE_CUTSCENE)
                break;
            m->state = QWARK_WAITS;
            if (vars->dialog.last_step != QWARK_SOLD_PDA && vars->dialog.last_step != QWARK_SOLD_PDA_AGAIN)
                break;
            if (vars->dialog.last_step == QWARK_SOLD_PDA_AGAIN) {
                queue_dialogue_message(TEXT_GOT_PDA_AGAIN, -1);
            } else {
                queue_dialogue_message(TEXT_BOUGHT_PDA, -1);
            }
            grant_inventory_item(ITEM_PDA, 1);
            send_city_lift_to_city_for_good(&oltanis_mobys[vars->lift]);
            KILLED_BITS_VIA(m->save_id) |= 1 << (m->save_id & 0x1F);
            oltanis_moby_killed[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
            memcard_Save(0, -1);
            DeleteMoby(m);
            return;
        case QWARK_GOES:
            DeleteMoby(m);
            return;
    }
    {
        float target[4];
        float rate = 0.02f;
        float max_rate = 0.3f;
        int looks = 0;
        if (m->next_seq == 0) {
            char *hero_place = &g_hero.motion.pos;
            Hero *hero;
            looks = 1;
            if (vec_distance_xy(&m->pos, hero_place) < 8.0f &&
                FastDiffRots(m->rot.z,
                             fast_atan2((hero = (Hero *)(hero_place - 128))->motion.body_center.f[0] - m->pos.x,
                                        hero->motion.body_center.f[1] - m->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(&g_hero.motion.displacement)) {
                    vars->moving_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->moving_timer);
                }
            } else if (vars->moving_timer != 0) {
                vars->moving_timer = 0;
                qcopy(&vars->look_place, &g_hero.motion.body_center);
            }
            if (fast_dec_timer(&vars->look_timer) != 0) {
                float yaw;
                float pitch;
                float ticks = random_float_between(180.0f, 300.0f);
                vars->look_timer = truncate_float_to_s32(scale_frames(ticks));
                yaw = FastAddRots(m->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(&vars->look_place, 6.0f, yaw, pitch);
                FastVecAdd(&vars->look_place, &vars->look_place, &m->pos);
            }
            if (vars->moving_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                max_rate = 0.3f;
            } else {
                qcopy(target, &vars->look_place);
            }
        }
        if (looks != 0) {
            float eye[4];
            float to_target[4];
            float yaw;
            float pitch;
            qcopy(eye, &m->pos);
            eye[2] = eye[2] + 1.0f;
            FastVecSub(to_target, target, eye);
            yaw = FastSubRots(fast_atan2(to_target[0], to_target[1]), m->rot.z);
            pitch = -fast_atan2(vector_length_xy(to_target), to_target[2]);
            if (yaw > DEG(90))
                yaw = DEG(90);
            else if (yaw < -DEG(90))
                yaw = -DEG(90);
            if (pitch > DEG(30))
                pitch = DEG(30);
            else if (pitch < -DEG(30))
                pitch = -DEG(30);
            vars->head.pitch = pitch;
            vars->head.yaw = yaw * 0.6f;
            vars->waist.yaw = yaw * 0.4f;
        }
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
            vars->head.scale = 2.75f;
        update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, max_rate * g_frame_scale_sq);
        update_joint_turn(m, &vars->waist, 1, rate * g_frame_scale_sq, max_rate * g_frame_scale_sq);
    }
}

/* ---- Fighters (mobys 908 and 921) ---- */

/* Both fly along a path. Class 921 has more: it comes when three missions are done and fires a rocket. */
typedef struct FighterVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 point; /* 0x60 the piece of the path it is on */
    f32 point_distance; /* 0x64 on that piece */
    s32 path; /* 0x68 row of oltanis_paths */
    s32 voice; /* 0x6C the engine, -1 none */
    f32 velocity[3]; /* 0x70 of the springs that move it */
    s32 away_timer; /* 0x7C until it comes back after it was shot down */
    f32 rot_velocity[3]; /* 0x80 */
    /* Only moby 921 */
    s32 rocket; /* 0x8C number of the rocket (moby 922) that it carries */
    s32 camera; /* 0x90 camera row of the path camera that films it */
    s32 rocket_step; /* 0x94 enum RocketStep */
    s32 missions[3]; /* 0x98 all must be done */
    s32 start_cuboid; /* 0xA4 it comes when the hero stands in it */
    u8 pad_A8[8];
} FighterVars;
typedef char fighter_vars_size[(0xB0 == sizeof(FighterVars)) ? 1 : -1];

/* The rocket of the fighter (moby 921) */
typedef struct RocketVars {
    s32 goal_cuboid; /* 0x00 */
    s32 target; /* 0x04 number of the moby that it destroys: the statue */
    s32 voice; /* 0x08 */
    s32 timer; /* 0x0C runs while it flies; nothing asks for it */
} RocketVars;

/* Moby.state of the fighter (moby 908) */
enum FighterState { FIGHTER_SETS_UP = 0, FIGHTER_FLIES = 1, FIGHTER_SHOT_DOWN = 2 };

/* Moby.state of the one with the rocket (moby 921) */
enum RocketFighterState {
    ROCKET_FIGHTER_SETS_UP = 0,
    ROCKET_FIGHTER_WAITS = 1, /* hidden */
    ROCKET_FIGHTER_FLIES = 2,
    ROCKET_FIGHTER_SHOT_DOWN = 3
};

enum RocketStep { ROCKET_CARRIED = 0, ROCKET_FIRE_NOW = 1, ROCKET_FIRED = 2 };

#define ROCKET_FIRE_POINT 56 /* of the path */
#define FIGHTER_SKILL_POINT 24 /* gSkillPoints: three fighters shot down */

/* KEPT: the name SpawnExplosionFx is another address in this level's copy. */
extern void spawn_small_explosion_r(float, float, struct Moby *, void *, int) __asm__("func_L00_00260108");
extern int fighter_shot_down_count MACRO_ADDR;
extern unsigned char gSkillPoints[];
extern s32 enemy_fighter_respawn_delay SDATA(enemy_fighter_respawn_delay); /* 500 ticks */
extern char enemy_fighter_no_path_msg[];
extern char enemy_fighter_path_unset_msg[];

void advance_enemy_fighter_along_flight_path(char *m);
void initialize_flight_path_state(Moby *moby);
void spawn_enemy_fighter_exhaust(struct Moby *m);

/* One more fighter shot down. BUG: the count is never set back to 0 here, so it goes on after the hero has died. */
#define COUNT_FIGHTER                                                                 \
    if (g_current_level_index == LEVEL_OLTANIS) {                                     \
        fighter_shot_down_count = fighter_shot_down_count + 1;                        \
        if (fighter_shot_down_count >= 3 && gSkillPoints[FIGHTER_SKILL_POINT] == 0) { \
            gSkillPoints[FIGHTER_SKILL_POINT] = 1;                                    \
            Moby_PlayCommonSound(1, 0, 0);                                            \
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);                         \
        }                                                                             \
    }

/* Fighter: flies its path again and again. One hit from a blast is enough: it explodes and is back after 8 seconds.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002fc0f0. */
void enemy_fighter_update(struct Moby *moby) {
    FighterVars *vars = (FighterVars *)moby->pvars;
    int hit = MobyGetHitMessage(moby, HIT_FROM_BLAST & ~HIT_FROM_MOBY, 0);
    int voice;
    int path_number;
    LevelPath *path;
    moby->hit_slot = MOBY_NO_HIT;
    if (hit && moby->state != FIGHTER_SHOT_DOWN) {
        COUNT_FIGHTER
        moby->state = FIGHTER_SHOT_DOWN;
        spawn_small_explosion_r(5.0f, 13.0f, moby, &moby->pos, -1);
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        voice = vars->voice;
        STOP_VOICE_OF(moby, voice)
        vars->voice = -1;
    }
    switch (moby->state) {
        case FIGHTER_SETS_UP:
            path_number = vars->path;
            if (path_number == -1) {
                STUB_printf(enemy_fighter_no_path_msg, (s16)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (oltanis_paths[path_number]->count == 0) {
                STUB_printf(enemy_fighter_path_unset_msg, (s16)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            initialize_flight_path_state(moby);
            moby->state = FIGHTER_FLIES;
            moby->update_dist = 255;
            moby->draw_dist = 255;
            vars->voice = -1;
            vars->away_timer = scale_ticks(enemy_fighter_respawn_delay);
            break;
        case FIGHTER_FLIES:
            advance_enemy_fighter_along_flight_path(moby);
            break;
        case FIGHTER_SHOT_DOWN:
            if (fast_dec_timer(&vars->away_timer)) {
                path = oltanis_paths[vars->path];
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->collision = moby->pclass->collision;
                vars->away_timer = scale_ticks(enemy_fighter_respawn_delay);
                moby->state = FIGHTER_FLIES;
                vars->point = 0;
                vars->point_distance = 0;
                qcopy(&moby->pos, &path->points[0]);
                moby->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
                vars->rot_velocity[0] = vars->rot_velocity[1] = vars->rot_velocity[2] = vars->velocity[0] =
                    vars->velocity[1] = vars->velocity[2] = 0.0f;
            }
            break;
    }
    spawn_enemy_fighter_exhaust(moby);
    if (moby->state != FIGHTER_SETS_UP && moby->state != FIGHTER_SHOT_DOWN && voice_is_playing(moby, vars->voice) == 0)
        vars->voice = Moby_PlaySound(0, 4, moby);
}
/* Where the engines are, in metres along the axes of the moby */
extern f32 enemy_fighter_exhaust_base_row0_offset_gp SDATA(enemy_fighter_exhaust_base_row0_offset_gp); /* -3.75 */
extern f32 enemy_fighter_exhaust_paired_emitter_offset_gp
    SDATA(enemy_fighter_exhaust_paired_emitter_offset_gp); /* .35 */
extern f32 enemy_fighter_exhaust_base_row2_offset_gp SDATA(enemy_fighter_exhaust_base_row2_offset_gp); /* 1.05 */
extern f32 enemy_fighter_exhaust_ring_row0_offset_gp SDATA(enemy_fighter_exhaust_ring_row0_offset_gp); /* 0.25 */
extern s32 enemy_fighter_exhaust_paired_puff_color_gp SDATA(enemy_fighter_exhaust_paired_puff_color_gp);
extern char oltanis_zero_vector[] MACRO_ADDR;

/* What comes out of each of the two engines in each frame: two short orange lights, and three white ones that turn
   against each other and last 2, 4 and 8 ticks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002fc3e8. */
void spawn_enemy_fighter_exhaust(struct Moby *m) {
    Vec4 step;
    Vec4 pos;
    Vec4 middle;
    Particle *puff;
    int i;
    int j;
    int r;
    int spin;
    int life;
    float size;

    if (m->state == FIGHTER_SETS_UP || m->state == FIGHTER_SHOT_DOWN || m->visible == 0)
        return;
    FastVecScale(&step, &m->rot_row0, enemy_fighter_exhaust_base_row0_offset_gp);
    FastVecAdd(&pos, &m->pos, &step);
    FastVecScale(&step, &m->rot_row2, enemy_fighter_exhaust_base_row2_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    qcopy(&middle, &pos);
    FastVecScale(&step, &m->rot_row1, enemy_fighter_exhaust_paired_emitter_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    for (j = 0; j < 2; j++) {
        spin = random_integer_below(16);
        puff = spawn_drifting_glow_particle(&pos, 0.2f, 1.0f, 0.9f, random_integer_below(2) == 0 ? spin : -spin,
                                            oltanis_zero_vector, 200000.0f, enemy_fighter_exhaust_paired_puff_color_gp);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            puff->timer = scale_ticks(12);
            *(s8 *)&puff->draw_range = (m->draw_dist >> 5 << 4) + truncate_float_to_s32(4.0f);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
    }
    spin = 16;
    size = 100000.0f;
    FastVecScale(&step, &m->rot_row0, enemy_fighter_exhaust_ring_row0_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    life = scale_ticks(2);
    for (i = 0; i < 3; i++) {
        puff = spawn_drifting_glow_particle(&pos, 0.05f, 1.0f, 1.0f, spin, oltanis_zero_vector, size, 0x7FFFFFFF);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            *(s8 *)&puff->draw_range = (m->draw_dist >> 5 << 4) + truncate_float_to_s32(4.0f);
            puff->timer = life;
            puff->spin = random_integer_below(255);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
        spin = -spin;
        life *= 2;
        size -= 20000.0f;
    }
    FastVecScale(&step, &m->rot_row1, enemy_fighter_exhaust_paired_emitter_offset_gp);
    FastVecSub(&pos, &middle, &step);
    for (j = 0; j < 2; j++) {
        spin = random_integer_below(16);
        puff = spawn_drifting_glow_particle(&pos, 0.2f, 1.0f, 0.9f, random_integer_below(2) == 0 ? spin : -spin,
                                            oltanis_zero_vector, 200000.0f, enemy_fighter_exhaust_paired_puff_color_gp);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            *(s8 *)&puff->draw_range = (m->draw_dist >> 5 << 4) + truncate_float_to_s32(4.0f);
            puff->timer = scale_ticks(12);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
    }
    spin = 16;
    size = 100000.0f;
    FastVecScale(&step, &m->rot_row0, enemy_fighter_exhaust_ring_row0_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    life = scale_ticks(2);
    for (i = 0; i < 3; i++) {
        puff = spawn_drifting_glow_particle(&pos, 0.05f, 1.0f, 1.0f, spin, oltanis_zero_vector, size, 0x7FFFFFFF);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            *(s8 *)&puff->draw_range = (m->draw_dist >> 5 << 4) + truncate_float_to_s32(4.0f);
            puff->timer = life;
            puff->spin = random_integer_below(255);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
        spin = -spin;
        life *= 2;
        size -= 20000.0f;
    }
}

/* Works out the length of each piece of the path and puts the fighter at its start, looking along it. */
void initialize_flight_path_state(Moby *moby) {
    FighterVars *vars = (FighterVars *)moby->pvars;
    LevelPath *path = oltanis_paths[vars->path];
    int i;
    for (i = 0; i < path->count - 1; i++) {
        path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
    }
    vars->point = 0;
    vars->point_distance = 0;
    qcopy(&moby->pos, &path->points[0]);
    moby->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
    vars->rot_velocity[0] = vars->rot_velocity[1] = vars->rot_velocity[2] = vars->velocity[0] = vars->velocity[1] =
        vars->velocity[2] = 0.0f;
}

extern float enemy_fighter_path_step_rate_gp SDATA(enemy_fighter_path_step_rate_gp); /* 12 metres per second */
extern float enemy_fighter_flight_spring_strength_gp SDATA(enemy_fighter_flight_spring_strength_gp); /* 0.01 */
extern float enemy_fighter_flight_spring_damping_gp SDATA(enemy_fighter_flight_spring_damping_gp); /* 0.2 */
extern float enemy_fighter_bank_angle_scale_gp SDATA(enemy_fighter_bank_angle_scale_gp); /* it leans 50 degrees */
extern float enemy_fighter_bank_yaw_error_scale_gp SDATA(enemy_fighter_bank_yaw_error_scale_gp); /* at 1.45 to turn */

/* Moves the fighter after a point that goes along the path, round and round; it looks at that point and leans into
   the turn. */
void advance_enemy_fighter_along_flight_path(char *m) {
    struct Moby *moby = (struct Moby *)m;
    FighterVars *vars = (FighterVars *)moby->pvars;
    float target[3];
    float way[3];
    float yaw, lean, pitch;
    sample_path((int)oltanis_paths[vars->path], (char *)target, (char *)&vars->point, (char *)&vars->point_distance, 1,
                enemy_fighter_path_step_rate_gp * g_frame_time);
    Spring(&moby->pos.x, &vars->velocity[0], target[0], enemy_fighter_flight_spring_strength_gp,
           enemy_fighter_flight_spring_damping_gp, 0.0f);
    Spring(&moby->pos.y, &vars->velocity[1], target[1], enemy_fighter_flight_spring_strength_gp,
           enemy_fighter_flight_spring_damping_gp, 0.0f);
    Spring(&moby->pos.z, &vars->velocity[2], target[2], enemy_fighter_flight_spring_strength_gp,
           enemy_fighter_flight_spring_damping_gp, 0.0f);
    FastVecSub(way, target, &moby->pos);
    if (absolute_float(way[0]) > 0.01f) {
        if (absolute_float(way[1]) > 0.01f) {
            yaw = fast_atan2(way[0], way[1]);
            lean = FastSubRots(moby->rot.z, yaw);
            MobySpringTurn(m, &vars->rot_velocity[2], yaw, enemy_fighter_flight_spring_strength_gp,
                           enemy_fighter_flight_spring_damping_gp, 0.0f);
            pitch = fast_atan2(vector_length_xy(way), way[2]);
            Spring(&moby->rot.y, &vars->rot_velocity[1], -pitch, enemy_fighter_flight_spring_strength_gp,
                   enemy_fighter_flight_spring_damping_gp, 0.0f);
            lean = lean / enemy_fighter_bank_yaw_error_scale_gp;
            if (lean > 1.0f)
                lean = 1.0f;
            if (lean < -1.0f)
                lean = -1.0f;
            Spring(&moby->rot.x, &vars->rot_velocity[0], lean * enemy_fighter_bank_angle_scale_gp, 0.003f,
                   enemy_fighter_flight_spring_damping_gp, 0.0f);
        }
    }
}

/* The fighter that blows up the statue */

extern int statue_fighter_away_ticks SDATA(statue_fighter_away_ticks); /* 500 ticks */
extern char enemy_fighter_921_no_path_msg[];
extern char enemy_fighter_921_path_unset_msg[];

int advance_rocket_strike_fighter_along_flight_path(char *m);
void spawn_rocket_strike_fighter_exhaust(struct Moby *m);

/* Fighter with a rocket: hidden until three missions of the level are done and the hero stands on the ground near the
   ship with the statue in the picture (yaw within 28 degrees, pitch within 20, and nothing between). Then a path
   camera films it: it flies along its path, fires its rocket at point 56 and is gone at the end. This happens once.
   One without a rocket flies like moby 908 and was meant to be shot down (see BUG); none is placed.
   BUG: one that carries a rocket cannot be hit, but the test for that is rocket == -1, while the set-up takes 0 for
   none, so a fighter with 0 cannot be hit and one with -1 waits as if it had a rocket. */
void statue_fighter_update(Moby *m) {
    float goal[4] __attribute__((aligned(16)));
    float rocket_pos[4] __attribute__((aligned(16)));
    FighterVars *vars = (FighterVars *)m->pvars;
    unsigned short save_id;

    if (m->state == ROCKET_FIGHTER_SETS_UP &&
        (oltanis_checkpoint_level_state.collected[(short)(save_id = m->save_id)] != 0 ||
         (KILLED_BITS(save_id) >> (save_id & 0x1F)) & 1)) {
        delete_rocket_and_statue(&oltanis_mobys[vars->rocket]);
        DeleteMoby(m);
        return;
    }
    {
        void *hit = MobyGetHitMessage(m, HIT_FROM_BLAST & ~HIT_FROM_MOBY, 0);
        m->hit_slot = MOBY_NO_HIT;
        if (hit != 0 && vars->rocket == -1 && m->state != ROCKET_FIGHTER_SHOT_DOWN) {
            COUNT_FIGHTER
            m->state = ROCKET_FIGHTER_SHOT_DOWN;
            spawn_small_explosion(m, &m->pos, -1, 5.0f, 13.0f);
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            m->collision = 0;
            STOP_VOICE_OF(m, vars->voice)
            vars->voice = -1;
        }
    }
    switch (m->state) {
        case ROCKET_FIGHTER_SETS_UP:
            if (vars->path == -1) {
                STUB_printf(enemy_fighter_921_no_path_msg, (short)m->save_id);
                DeleteMoby(m);
                return;
            }
            if (oltanis_paths[vars->path]->count == 0) {
                STUB_printf(enemy_fighter_921_path_unset_msg, (short)m->save_id);
                DeleteMoby(m);
                return;
            }
            if (vars->missions[0] < 0 || vars->missions[1] < 0 || vars->missions[2] < 0) {
                DeleteMoby(m);
                return;
            }
            initialize_flight_path_state(m);
            if (vars->rocket != 0) {
                m->state = ROCKET_FIGHTER_WAITS;
                m->update_dist = 255;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                m->collision = 0;
                LEVEL_MOBY(vars->rocket)->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                vars->rocket_step = ROCKET_CARRIED;
            } else {
                m->state = ROCKET_FIGHTER_FLIES;
                m->update_dist = 128;
            }
            m->draw_dist = 128;
            vars->voice = -1;
            vars->away_timer = scale_ticks(statue_fighter_away_ticks);
            break;
        case ROCKET_FIGHTER_WAITS: {
            unsigned char first, second, third;
            first = MISSION_STATE(vars->missions[0]);
            if (first == MISSION_DONE) {
                second = MISSION_STATE(vars->missions[1]);
                if (second == first) {
                    third = MISSION_STATE(vars->missions[2]);
                    if (third == second && g_hero.frames_off_ground.s == 0 && ((int)g_hero.ground_moby) == 0 &&
                        is_point_in_cuboid(&g_hero.motion.pos, vars->start_cuboid) != 0) {
                        Moby *rocket = &oltanis_mobys[vars->rocket];
                        Moby *statue = &oltanis_mobys[((RocketVars *)rocket->pvars)->target];
                        float pitch, yaw;
                        qcopy(goal, &statue->pos);
                        goal[2] = goal[2] + 4.0f;
                        pitch = FastDiffRots(l14_camera.rot.f[1], -fast_atan2(vec_distance_xy(&l14_camera.pos, goal),
                                                                              goal[2] - l14_camera.pos.f[2]));
                        yaw = FastDiffRots(l14_camera.rot.f[2], fast_atan2(statue->pos.x - l14_camera.pos.f[0],
                                                                           statue->pos.y - l14_camera.pos.f[1]));
                        if (yaw < DEG(28) && pitch < DEG(20) &&
                            coll_line(&l14_camera.pos, goal, COLL_NO_SHAPES | COLL_BOTH_SIDES, statue, 0) == 0) {
                            KILLED_BITS(m->save_id) |= 1 << (m->save_id & 0x1F);
                            oltanis_moby_killed[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
                            m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                            m->collision = m->pclass->collision;
                            rocket->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                            m->state = ROCKET_FIGHTER_FLIES;
                            start_path_camera(vars->camera);
                            statue->draw_dist = 255;
                            statue->update_dist = 255;
                        }
                    }
                }
            }
            break;
        }
        case ROCKET_FIGHTER_FLIES:
            if (advance_rocket_strike_fighter_along_flight_path(m) != 0) {
                return;
            }
            if (vars->rocket != 0 && vars->rocket_step < ROCKET_FIRED) {
                if (vars->rocket_step == ROCKET_CARRIED && vars->point >= ROCKET_FIRE_POINT) {
                    vars->rocket_step = ROCKET_FIRE_NOW;
                }
                FastVecScale(rocket_pos, &m->rot_row0, 0.21f);
                FastVecScale(goal, &m->rot_row2, -1.24f);
                FastVecAdd(rocket_pos, rocket_pos, goal);
                FastVecAdd(rocket_pos, &m->pos, rocket_pos);
                {
                    Moby *rocket = &oltanis_mobys[vars->rocket];
                    qcopy(&rocket->pos, rocket_pos);
                    qcopy(&rocket->rot, &m->rot);
                    if (vars->rocket_step == ROCKET_FIRE_NOW) {
                        set_moby_state_two(rocket); /* ROCKET_FLIES */
                        vars->rocket_step = ROCKET_FIRED;
                    }
                }
            }
            break;
        case ROCKET_FIGHTER_SHOT_DOWN:
            if (fast_dec_timer(&vars->away_timer) != 0) {
                LevelPath *path = oltanis_paths[vars->path];
                m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                m->collision = m->pclass->collision;
                vars->away_timer = scale_ticks(statue_fighter_away_ticks);
                m->state = ROCKET_FIGHTER_FLIES;
                vars->point = 0;
                vars->point_distance = 0;
                qcopy(&m->pos, &path->points[0]);
                m->rot.z = fast_atan2(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
                vars->rot_velocity[0] = vars->rot_velocity[1] = vars->rot_velocity[2] = vars->velocity[0] =
                    vars->velocity[1] = vars->velocity[2] = 0.0f;
            }
            break;
    }
    spawn_rocket_strike_fighter_exhaust(m);
    if (m->state != ROCKET_FIGHTER_SETS_UP && m->state != ROCKET_FIGHTER_SHOT_DOWN &&
        m->state != ROCKET_FIGHTER_WAITS && voice_is_playing(m, vars->voice) == 0) {
        vars->voice = Moby_PlaySound(0, 4, m);
    }
}

extern f32 rocket_strike_fighter_exhaust_base_row0_offset_gp SDATA(rocket_strike_fighter_exhaust_base_row0_offset_gp);
extern f32 rocket_strike_fighter_exhaust_paired_emitter_offset_gp
    SDATA(rocket_strike_fighter_exhaust_paired_emitter_offset_gp);
extern f32 rocket_strike_fighter_exhaust_base_row2_offset_gp SDATA(rocket_strike_fighter_exhaust_base_row2_offset_gp);
extern f32 rocket_strike_fighter_exhaust_ring_row0_offset_gp SDATA(rocket_strike_fighter_exhaust_ring_row0_offset_gp);
extern f32 rocket_strike_fighter_exhaust_grey_puff_row0_offset_gp
    SDATA(rocket_strike_fighter_exhaust_grey_puff_row0_offset_gp);
extern s32 rocket_strike_fighter_exhaust_paired_puff_color_gp SDATA(rocket_strike_fighter_exhaust_paired_puff_color_gp);

/* As spawn_enemy_fighter_exhaust, for the fighter (moby 921), further apart, and in two of three frames a grey puff of
   smoke between the engines.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l14/gameplay/entities/002df080.c, FUN_L14_002fd310. */
void spawn_rocket_strike_fighter_exhaust(struct Moby *m) {
    Vec4 step;
    Vec4 pos;
    Vec4 middle;
    Particle *puff;
    int i;
    int j;
    int spin;
    int life;
    int grey;
    float size;

    if (m->state == ROCKET_FIGHTER_SETS_UP || m->state == ROCKET_FIGHTER_SHOT_DOWN || m->state == ROCKET_FIGHTER_WAITS)
        return;
    FastVecScale(&step, &m->rot_row0, rocket_strike_fighter_exhaust_base_row0_offset_gp);
    FastVecAdd(&pos, &m->pos, &step);
    FastVecScale(&step, &m->rot_row2, rocket_strike_fighter_exhaust_base_row2_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    qcopy(&middle, &pos);
    FastVecScale(&step, &m->rot_row1, rocket_strike_fighter_exhaust_paired_emitter_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    for (j = 0; j < 2; j++) {
        spin = random_integer_below(16);
        puff = spawn_drifting_glow_particle(&pos, 0.2f, 1.0f, 0.9f, random_integer_below(2) == 0 ? spin : -spin,
                                            oltanis_zero_vector, 200000.0f,
                                            rocket_strike_fighter_exhaust_paired_puff_color_gp);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            puff->timer = scale_ticks(12);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
    }
    size = 100000.0f;
    FastVecScale(&step, &m->rot_row0, rocket_strike_fighter_exhaust_ring_row0_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    spin = 16;
    life = scale_ticks(2);
    for (i = 0; i < 3; i++) {
        puff = spawn_drifting_glow_particle(&pos, 0.05f, 1.0f, 1.0f, spin, oltanis_zero_vector, size, 0x7FFFFFFF);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            puff->timer = life;
            puff->spin = random_integer_below(255);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
        spin = -spin;
        life *= 2;
        size -= 20000.0f;
    }
    size = 300000.0f;
    FastVecScale(&step, &m->rot_row0, rocket_strike_fighter_exhaust_grey_puff_row0_offset_gp);
    FastVecAdd(&pos, &middle, &step);
    grey = random_int_between(64, 128);
    grey = 0x7F000000 | grey << 16 | grey << 8 | grey;
    if (random_integer_below(3) != 0) {
        Particle *p;
        spin = random_integer_below(4);
        p = spawn_drifting_glow_particle(&pos, 0.05f, 1.0f, 1.0f, random_integer_below(2) == 0 ? spin : -spin,
                                         oltanis_zero_vector, size, grey);
        if (p != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)p->data;
            p->timer = scale_ticks(60);
            if (random_integer_below(2) != 0)
                p->blend = PART_BLENDS;
            glow->max_alpha = 64;
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_timer = scale_ticks(60);
        }
    }
    FastVecScale(&step, &m->rot_row1, rocket_strike_fighter_exhaust_paired_emitter_offset_gp);
    FastVecSub(&pos, &middle, &step);
    for (j = 0; j < 2; j++) {
        spin = random_integer_below(16);
        puff = spawn_drifting_glow_particle(&pos, 0.2f, 1.0f, 0.9f, random_integer_below(2) == 0 ? spin : -spin,
                                            oltanis_zero_vector, 200000.0f,
                                            rocket_strike_fighter_exhaust_paired_puff_color_gp);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            puff->timer = scale_ticks(12);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
    }
    size = 100000.0f;
    FastVecScale(&step, &m->rot_row0, rocket_strike_fighter_exhaust_ring_row0_offset_gp);
    FastVecAdd(&pos, &pos, &step);
    spin = 16;
    life = scale_ticks(2);
    for (i = 0; i < 3; i++) {
        puff = spawn_drifting_glow_particle(&pos, 0.05f, 1.0f, 1.0f, spin, oltanis_zero_vector, size, 0x7FFFFFFF);
        if (puff != 0) {
            DriftingGlowData *glow = (DriftingGlowData *)puff->data;
            puff->timer = life;
            puff->spin = random_integer_below(255);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = 127;
            glow->max_timer = puff->timer;
        }
        spin = -spin;
        life *= 2;
        size -= 20000.0f;
    }
}

extern Camera *oltanis_current_camera; /* the camera that is on now: CameraSystem.current */
extern float rocket_strike_fighter_path_step_rate_gp SDATA(rocket_strike_fighter_path_step_rate_gp);
extern float rocket_strike_fighter_flight_spring_strength_gp SDATA(rocket_strike_fighter_flight_spring_strength_gp);
extern float rocket_strike_fighter_flight_spring_damping_gp SDATA(rocket_strike_fighter_flight_spring_damping_gp);
extern float rocket_strike_fighter_bank_angle_scale_gp SDATA(rocket_strike_fighter_bank_angle_scale_gp);
extern float rocket_strike_fighter_bank_yaw_error_scale_gp SDATA(rocket_strike_fighter_bank_yaw_error_scale_gp);

/* The same as advance_enemy_fighter_along_flight_path, with numbers of its own that are the same. With a rocket it
   flies the path only once: at its end, or when the path camera is no longer on, it ends that camera, is deleted and
   this returns 1. */
int advance_rocket_strike_fighter_along_flight_path(char *m) {
    struct Moby *moby = (struct Moby *)m;
    FighterVars *vars = (FighterVars *)moby->pvars;
    float target[4];
    float way[4];
    float angle;
    float lean;
    int at_end;
    /* It flies round and round only when rocket is below 0. */
    at_end = sample_path(oltanis_paths[vars->path], target, &vars->point, &vars->point_distance,
                         (unsigned int)vars->rocket >> 31, rocket_strike_fighter_path_step_rate_gp * g_frame_time);
    if (vars->rocket != 0 && (at_end != 0 || oltanis_current_camera->id != CAMERA_ID_PATH)) {
        end_path_camera(vars->camera);
        STOP_VOICE_OF(moby, vars->voice)
        vars->voice = -1;
        DeleteMoby(moby);
        return 1;
    }
    Spring(&moby->pos.x, &vars->velocity[0], target[0], rocket_strike_fighter_flight_spring_strength_gp,
           rocket_strike_fighter_flight_spring_damping_gp, 0.0f);
    Spring(&moby->pos.y, &vars->velocity[1], target[1], rocket_strike_fighter_flight_spring_strength_gp,
           rocket_strike_fighter_flight_spring_damping_gp, 0.0f);
    Spring(&moby->pos.z, &vars->velocity[2], target[2], rocket_strike_fighter_flight_spring_strength_gp,
           rocket_strike_fighter_flight_spring_damping_gp, 0.0f);
    FastVecSub(way, target, &moby->pos);
    if (0.01f < absolute_float(way[0])) {
        if (0.01f < absolute_float(way[1])) {
            angle = fast_atan2(way[0], way[1]);
            lean = FastSubRots(moby->rot.z, angle);
            MobySpringTurn(moby, &vars->rot_velocity[2], angle, rocket_strike_fighter_flight_spring_strength_gp,
                           rocket_strike_fighter_flight_spring_damping_gp, 0.0f);
            angle = fast_atan2(vector_length_xy(way), way[2]);
            Spring(&moby->rot.y, &vars->rot_velocity[1], -angle, rocket_strike_fighter_flight_spring_strength_gp,
                   rocket_strike_fighter_flight_spring_damping_gp, 0.0f);
            lean = lean / rocket_strike_fighter_bank_yaw_error_scale_gp;
            if (1.0f < lean)
                lean = 1.0f;
            if (lean < -1.0f)
                lean = -1.0f;
            Spring(&moby->rot.x, &vars->rot_velocity[0], lean * rocket_strike_fighter_bank_angle_scale_gp, 0.003f,
                   rocket_strike_fighter_flight_spring_damping_gp, 0.0f);
        }
    }
    return 0;
}

/* ---- The rocket of that fighter (moby 922) ---- */

enum RocketState {
    ROCKET_SETS_UP = 0,
    ROCKET_WAITS = 1, /* at the fighter, which moves it */
    ROCKET_FLIES = 2
};

extern s32 statue_rocket_timer_ticks SDATA(statue_rocket_timer_ticks);
extern f32 statue_rocket_speed SDATA(statue_rocket_speed); /* 24 metres per second */
extern f32 statue_rocket_turn_rate SDATA(statue_rocket_turn_rate); /* 0.025 of the difference per frame */

/* KEPT: spawn_explosion with s32 where the header has float; the code is not the same with that. */
extern void spawn_explosion_i(void *, void *, void *, float, float, int, int, int, float, float, float, int, float,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");

/* Rocket: flies to its cuboid, where the statue stands, turning slowly to it, and there blows up itself and the
   statue.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l14/gameplay/entities/002df080.c, FUN_L14_002fdbb8. */
void statue_rocket_update(struct Moby *moby) {
    RocketVars *vars = (RocketVars *)moby->pvars;
    Vec4f way;
    Vec4 step;
    f32 distance;
    f32 speed;
    struct Moby *target;

    switch (moby->state) {
        case ROCKET_SETS_UP:
            if (vars->goal_cuboid < 0 || vars->target < 0) {
                DeleteMoby(moby);
                return;
            }
            moby->state = ROCKET_WAITS;
            moby->update_dist = 255;
            moby->pos.z += 1.5f;
            vars->voice = -1;
            vars->timer = scale_ticks(statue_rocket_timer_ticks);
            return;
        case ROCKET_WAITS:
            return;
        case ROCKET_FLIES:
            FastVecSub(&way, &l14_cuboids[vars->goal_cuboid].pos, &moby->pos);
            distance = FastVecLength(&way);
            fast_dec_timer(&vars->timer);
            speed = statue_rocket_speed * g_frame_time;
            if (distance < speed || distance <= 0.0f) {
                STOP_VOICE_OF(moby, vars->voice)
                target = &oltanis_mobys[vars->target];
                vars->voice = -1;
                if (target != 0) {
                    DeleteMoby(target);
                }
                qcopy(&moby->pos, &l14_cuboids[vars->goal_cuboid].pos);
                qcopy(&step, &moby->rot_row0);
                step.f[2] = 1.0f;
                spawn_explosion_i(moby, &step, &moby->pos, 0.0f, 0.0f, 20, 10, 12, 10.0f, 6.0f, 9.0f, 0, 1.0f, 30.0f, 1,
                                  10, -1, 0);
                DeleteMoby(moby);
                return;
            }
            moby->rot.x = FastAddRots(moby->rot.x, 2.0f * DEG_TO_RAD);
            moby->rot.y =
                interpolate_angle(moby->rot.y, -fast_atan2(vector_length_xy(&way), way.z), statue_rocket_turn_rate);
            moby->rot.z = interpolate_angle(moby->rot.z, fast_atan2(way.x, way.y), statue_rocket_turn_rate);
            FastVecScale(&step, &moby->rot_row0, speed);
            FastVecAdd((u8 *)&moby->pos, (u8 *)&moby->pos, (u8 *)&step);
            spawn_statue_rocket_exhaust(moby);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(1, 4, (int)moby);
            }
            return;
    }
}
