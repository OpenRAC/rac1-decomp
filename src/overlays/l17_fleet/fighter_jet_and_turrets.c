/* Drek's Fleet (level 17): the moving beams, the turrets and their shots, the turning blades and the mines in the
   water, the doors, the fighter jet that the hero flies (flight, weapons, radar and the rest of its display), the
   lifts for the Magneboots, and the update of the robot dogs (the rest of them is in robot_dog_and_shuttle.c).

   In this file, in order:
     Moving beams: fleet_beam_update
     Turrets: dreks_fleet_turret_update
     Turning blades: spinning_blades_update
     Mines in the water: floating_mine_update
     Doors: fleet_door_update
     Shots of the turrets: fleet_turret_shot_update
     The jet of the hero: its display: Effect_DrawFourQuadStar
     The jet of the hero: weapons and flight: update_fighter_jet_aim_and_fire_projectile
     Lifts for the Magneboots: magnet_elevator_update
     Robot dogs: update: robot_dog_1382_update */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/help_message_removal.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/moby_group_flags.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/ship_pickup_and_rocket.h"
#include "asm_functions/shared_levels.h"
#include "data/level_17.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "enums/hero_state.h"
#include "enums/moby_class.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/animation_frame_range.h"
#include "overlays/l17_fleet/robot_dog_and_shuttle.h"
#include "overlays/l17_fleet/hero_idle_and_items.h"
#include "overlays/l17_fleet/trail_particles.h"
#include "overlays/l17_fleet/moby_class_flag_update.h"
#include "game/ui/help.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/pad.h"
#include "enums/help_record.h"
#include "structs/usage_stats.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/world_quad.h"
#include "structs/radar.h"
#include "structs/level_file.h"
#include "structs/palette.h"
#include "enums/game_mode.h"
#include "enums/occlusion.h"
#include "pvars/blarg_ship.h"
#include "pvars/fleet.h"
#include "enums/ground_type.h"
#include "overlays/shared/frame_counts.h"

extern int frame_size;
extern PadState g_controller_state;
extern Hero g_hero;
extern char g_screen_extent[];
extern MoveUsage help_records[];
extern char pad0_pressed[];
extern int pad_held;
extern char voice_pool[];

/* A place with a direction that the level gives */
#define PLACE(number) (&((LevelCuboid *)fleet_cuboids)[number])

/* A row of voice_pool */
#define VOICE(number) ((VoicePoolRow *)(voice_pool + (number) * 112))

/* An entry of fleet_moby_groups is the number of a moby. The last one of a group is below 0. */
#define GROUP_MOBY 0x7FFF

extern void draw_fleet_beam_quad(Moby *moby);
extern char *fleet_cuboids MACRO_ADDR;
extern char *fleet_mobys MACRO_ADDR;
/* KEPT: as another type here. */
extern char (*fleet_mobys_t)[256] __asm__("D_L17_00160058") MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern unsigned char hero_globals_base[];
extern char fleet_coll_hit_point[];
extern float fleet_beam_endpoint_axis_offset SDATA(fleet_beam_endpoint_axis_offset);

/* A beam of light that hurts. It stands still, or its foot moves to and fro between two places. */
typedef struct FleetBeamVars {
    f32 start[4]; /* 0x00 where the level put it: one end of its way */
    f32 foot[4]; /* 0x10 a little behind Moby.pos */
    f32 end[4]; /* 0x20 where it hits something, at most 13 away */
    f32 way[4]; /* 0x30 from Moby.pos to the end */
    s32 box; /* 0x40 cuboid: only there while the hero is in it; -1 always */
    s32 goal_place; /* 0x44 the other end of its way: a place, -1 none */
    f32 speed; /* 0x48 per second */
    f32 half_width; /* 0x4C */
    f32 progress; /* 0x50 on its way, 0 to 1 */
    f32 step; /* 0x54 of that per frame, below 0 on the way back */
    f32 anim_start; /* 0x58 the width pulses with the animation */
    f32 anim_scale; /* 0x5C frames of it for each radian */
    struct FleetBeamVars *next; /* 0x60 a beam whose foot goes where this one ends; nothing sets it but to 0 */
    u8 pad_64[4];
    s32 goal_moby; /* 0x68 or the other end is where the level put this beam; -1 none */
} FleetBeamVars;

/* Moby.state */
enum BeamState { BEAM_STARTS = 0, BEAM_STANDS = 1, BEAM_MOVES = 2, BEAM_OFF = 3 };

#define BEAM_LENGTH 13.0f
#define BEAM_TEXTURE 14
#define BEAM_COLOR 0x80243278 /* alpha, blue, green, red */

/* ---- Moving beams ---- */

/* Update of a beam: moves it, finds what it hits, and makes its lights. A hit pushes the hero away from the beam
   and does 1 point of damage. */
void fleet_beam_update(char *moby) {
    Moby *self = (Moby *)moby;
    float point[4];
    float axis[4];
    float sum[4];
    float to_hero[4];
    float along[4];
    float from[4];
    HitInfo hit;
    FleetBeamVars *vars;
    FleetBeamVars *next;
    int is_on;
    int i;
    int place;
    int goal;
    float length;

    if (self->state == BEAM_OFF)
        return;
    is_on = 0;
    vars = self->pvars;
    switch (self->state) {
        case BEAM_STARTS:
            vars->anim_start = animation_start(self->class_slot, 0);
            vars->anim_scale = (animation_end(self->class_slot, 0) - vars->anim_start) / DEG(360);
            place = vars->goal_place;
            if (place != -1) {
                qcopy(vars->start, &self->pos);
                vars->step = vars->speed * g_frame_time / fast_vec_dist(vars->start, &PLACE(place)->pos);
                self->state = BEAM_MOVES;
            } else if ((goal = vars->goal_moby) != -1) {
                qcopy(vars->start, &self->pos);
                vars->step = vars->speed * g_frame_time /
                             fast_vec_dist(vars->start, &((Moby *)(fleet_mobys + (goal << 8)))->pos);
                self->state = BEAM_MOVES;
            } else {
                self->state = BEAM_STANDS;
            }
            vars->next = 0;
            vars->half_width = 0.1f;
            *(VecQuad *)axis = 0;
            axis[0] = BEAM_LENGTH;
            transform_vector_by_basis(axis, axis, &self->rot_row0);
            FastVecAdd(sum, &self->pos, axis);
            *(VecQuad *)point = *(VecQuad *)sum;
            if (coll_line(&self->pos, point, COLL_NO_SHAPES, 0, 0)) {
                *(VecQuad *)point = *(VecQuad *)fleet_coll_hit_point;
            }
            FastVecSub(sum, point, &self->pos);
            *(VecQuad *)vars->way = *(VecQuad *)sum;
            break;
        case BEAM_STANDS:
            if (vars->box == -1 || is_point_in_cuboid(&g_hero.motion.pos, vars->box)) {
                is_on = 1;
            }
            break;
        case BEAM_MOVES:
            vars->progress += vars->step;
            if (vars->progress > 1.0f) {
                vars->progress = 1.0f;
                vars->step = -vars->step;
            } else if (vars->progress < 0.0f) {
                vars->progress = 0.0f;
                vars->step = -vars->step;
            }
            if (vars->goal_moby != -1) {
                lerp_vector(&self->pos, vars->start, *(char **)(fleet_mobys_t[vars->goal_moby] + 120) /* its start */,
                            vars->progress);
            } else {
                lerp_vector(&self->pos, vars->start, &PLACE(vars->goal_place)->pos, vars->progress);
            }
            if (vars->box == -1 || is_point_in_cuboid(&g_hero.motion.pos, vars->box)) {
                *(VecQuad *)axis = 0;
                axis[0] = BEAM_LENGTH;
                transform_vector_by_basis(axis, axis, &self->rot_row0);
                FastVecAdd(sum, &self->pos, axis);
                *(VecQuad *)point = *(VecQuad *)sum;
                if (coll_line(&self->pos, point, COLL_NO_SHAPES, 0, 0)) {
                    *(VecQuad *)point = *(VecQuad *)fleet_coll_hit_point;
                }
                is_on = 1;
                FastVecSub(sum, point, &self->pos);
                *(VecQuad *)vars->way = *(VecQuad *)sum;
            }
            break;
    }
    *(VecQuad *)axis = 0;
    axis[0] = 12.0f;
    transform_vector_by_basis(axis, axis, &self->rot_row0);
    FastVecAdd(sum, &self->pos, vars->way);
    *(VecQuad *)point = *(VecQuad *)sum;
    if (vars->next != 0) {
        vec_scale_to_length(vars->end, axis, -(fleet_beam_endpoint_axis_offset - 0.2f));
        vec_scale_to_length(vars->next->foot, axis, -fleet_beam_endpoint_axis_offset);
        FastVecAdd(sum, vars->end, point);
        next = vars->next;
        *(VecQuad *)vars->end = *(VecQuad *)sum;
        FastVecAdd(sum, next->foot, point);
        *(VecQuad *)next->foot = *(VecQuad *)sum;
    } else {
        *(VecQuad *)vars->end = *(VecQuad *)point;
    }
    if (is_on) {
        vars->half_width =
            FastCos(FastAddRots(DEG(180), (get_moby_anim_frame(self) - vars->anim_start) / vars->anim_scale)) * 0.02f +
            0.09f;
        vec_scale_to_length(vars->foot, axis, 0.2f);
        FastVecSub(from, &self->pos, vars->foot);
        *(VecQuad *)vars->foot = *(VecQuad *)from;
        length = FastVecLength(vars->way);
        lerp_vector(sum, vars->foot, vars->end, 0.5f);
        sum[3] = length * 0.5f;
        if (FastBSphereCheck((char *)sum, 32.0f) != -1) {
            FastVecSub(to_hero, &g_hero.motion.pos, &self->pos);
            vec_scale_to_length(along, &self->rot_row0, FastVecDot(&self->rot_row0, to_hero));
            FastVecSub(to_hero, to_hero, along);
            make_hit_descriptor((char *)&hit, (int)self, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, to_hero);
            coll_line(&self->pos, vars->end, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, self, &hit);
            length = FastVecLength(vars->way);
            *(VecQuad *)from = *(VecQuad *)vars->foot;
            for (i = 0; i < 7; i++) {
                FastVecScale(point, vars->way, random_float_between(0.0f, 0.9f));
                add_vectors(&hit.push, point, from);
                vec_scale_to_length(axis, vars->way, random_float_between(g_frame_time * 10.0f, length / 20.0f));
                spawn_beam_glow_particle(self, point, axis);
            }
            length = -length;
            *(VecQuad *)from = *(VecQuad *)vars->end;
            for (i = 0; i < 8; i++) {
                FastVecScale(point, vars->way, random_float_between(0.0f, 0.9f));
                FastVecSub(&hit.push, from, point);
                *(VecQuad *)point = hit.push.q;
                vec_scale_to_length(axis, vars->way, random_float_between(g_frame_time * 10.0f, length / 20.0f));
                spawn_beam_glow_particle(self, point, axis);
            }
            vec_scale_to_length(axis, vars->way, -random_float_between(g_frame_time * 0.5f, g_frame_time));
            axis[0] += random_float_between(-0.01f, 0.01f);
            axis[1] += random_float_between(-0.01f, 0.01f);
            axis[2] += random_float_between(-0.01f, 0.01f);
            spawn_beam_glow_particle(0, vars->end, axis);
        }
        AddDrawCallback(draw_fleet_beam_quad, self);
    }
}

extern struct {
    float a, b;
} fleet_beam_quad_uvs[4];

/* WorldQuad with its corners as bytes */
typedef struct BeamQuad {
    char corner[64];
    u32 color[4];
    struct {
        float a, b;
    } uv[4];
    long clamp;
    long tex0;
    long tex1;
    long alpha;
} BeamQuad;

/* Draws a beam as a flat picture that faces the camera. */
void draw_fleet_beam_quad(Moby *moby) {
    FleetBeamVars *vars = (FleetBeamVars *)moby->pvars;
    BeamQuad quad;
    char foot_side[16];
    char end_side[16];
    char way[16];
    char corner[16];
    int i;
    FastVecSub(way, vars->foot, vars->end);
    FastVecSub(foot_side, vars->foot, fleet_camera_pos);
    FastVecSub(end_side, vars->end, fleet_camera_pos);
    FastVecCross(foot_side, foot_side, way);
    vec_scale_to_length(foot_side, foot_side, vars->half_width);
    FastVecCross(end_side, end_side, way);
    vec_scale_to_length(end_side, end_side, vars->half_width);
    quad.tex0 = GetEffectTex(BEAM_TEXTURE);
    quad.tex1 = 0xFF9000000260L;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.clamp = 0;
    quad.color[3] = BEAM_COLOR;
    quad.color[2] = BEAM_COLOR;
    quad.color[1] = BEAM_COLOR;
    quad.color[0] = BEAM_COLOR;
    for (i = 0; i < 4; i++) {
        quad.uv[i].a = fleet_beam_quad_uvs[i].a;
        quad.uv[i].b = fleet_beam_quad_uvs[i].b;
    }
    FastVecSub(corner, vars->foot, foot_side);
    *(VecQuad *)(quad.corner + 0) = *(VecQuad *)corner;
    FastVecAdd(corner, vars->foot, foot_side);
    *(VecQuad *)(quad.corner + 16) = *(VecQuad *)corner;
    FastVecSub(corner, vars->end, end_side);
    *(VecQuad *)(quad.corner + 32) = *(VecQuad *)corner;
    FastVecAdd(corner, vars->end, end_side);
    *(VecQuad *)(quad.corner + 48) = *(VecQuad *)corner;
    draw_world_quad(&quad, 0, 0);
}

/* ---- Turrets ---- */

extern void process_dreks_fleet_turret_hits(Moby *moby);
extern void spread_blarg_ships_on_path(Moby *moby);

extern int truncate_float_to_s32(float);

extern char *spawn_fleet_turret_shot(Moby *turret, char *start, float *target, float speed);

extern int g_current_level_index MACRO_ADDR;
extern unsigned char help_stats_base[] NOT_SDA;
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern int fleet_frame_count MACRO_ADDR;
extern float fleet_zero_vec[] MACRO_ADDR;
extern short fleet_turret_aim_joints;

/* Variables of a turret. The level gives the place, the first timer and the groups. */
typedef struct TurretVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade fade; /* 0x60 of a hit */
    s32 place; /* 0x70 cuboid where it shoots when the hero is on foot */
    s32 fire_timer; /* 0x74 at the start: which of the 90 frames it fires in, so that they take turns */
    f32 turn_velocity; /* 0x78 */
    s32 hunters; /* 0x7C group of Blarg ships that it can send after the jet, 0 none */
    s16 ships; /* 0x80 group of Blarg ships that fly round, -1 none */
    s32 ships_path; /* 0x84 */
    u8 pad_88[8];
    JointTurn barrel; /* 0x90 */
} TurretVars;
typedef char turret_vars_size[(sizeof(TurretVars) == 272) ? 1 : -1];

/* Moby.state of a turret */
enum TurretState {
    TURRET_STARTS = 0,
    TURRET_WAITS = 1,
    TURRET_FIRES_AT_PLACE = 2, /* while the hero walks on the hull with the Magneboots */
    TURRET_FIRES_AT_JET = 3,
    TURRET_EXPLODES = 4
};

#define TURRET_HEALTH 15
#define TURRET_FIRE_FRAMES 90
#define CLASS_TURRET_PIECE 1594
#define CLASS_TURRET_PIECE_2 1595

/* Update of a turret of the fleet. It fires at a place on the outside of the ship while the hero walks there, or at
   the jet when it is near, and then it also sends ships. When its mission is done it is gone from the start. */
void dreks_fleet_turret_update(Moby *moby) {
    float way[4];
    float muzzle[4];
    TurretVars *vars = ((TurretVars *)moby->pvars);

    process_dreks_fleet_turret_hits(moby);
    switch (moby->state) {
        case TURRET_STARTS:
            moby->state = TURRET_WAITS;
            vars->info.health = 15.0f;
            vars->info.max_health = TURRET_HEALTH;
            spread_blarg_ships_on_path(moby);
            if ((VIA_BASE(saved_mission_state))[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                DeleteMoby(moby);
            }
            break;
        case TURRET_WAITS: {
            Hero *hero = (Hero *)VIA_BASE(g_hero);
            if (hero->magnet_mode != 0) {
                qcopy(way, &moby->pos);
                way[2] += 10.0f;
                FastVecSub(muzzle, &PLACE(vars->place)->pos, way);
                FastVecScale(muzzle, muzzle, 0.9f);
                FastVecAdd(muzzle, muzzle, way);
                muzzle[2] += 0.5f;
                if (coll_line(way, muzzle, COLL_NO_SHAPES, moby, 0) == 0) {
                    moby->state = TURRET_FIRES_AT_PLACE;
                }
            } else if (hero->state.current == HERO_STATE_RIDE) {
                Moby *ship = hero->ship_moby;
                if (ship != 0 && ship->oclass == MOBY_CLASS_FIGHTER_JET_1379) {
                    if (vec_distance_xy(&moby->pos, &hero->motion.pos) < 254.0f) {
                        moby->state = TURRET_FIRES_AT_JET;
                    }
                }
            }
            break;
        }
        case TURRET_FIRES_AT_PLACE: {
            if (((Hero *)VIA_BASE(g_hero))->magnet_mode == 0) {
                moby->state = TURRET_WAITS;
            }
            {
                float joint[8];
                float aim[4];
                float offset[4];
                float zero[4];
                float *yaw;
                float goal_yaw;
                float accel;
                float pitch_error;

                get_moby_joint_places(moby, 2, &fleet_turret_aim_joints, (char *)joint);
                FastVecScale(offset, &PLACE(vars->place)->axis[0], random_float_between(0.0f, 1.0f));
                FastVecAdd(aim, offset, &PLACE(vars->place)->pos);
                FastVecScale(offset, &PLACE(vars->place)->axis[1], random_float_between(0.0f, 1.0f));
                FastVecAdd(aim, aim, offset);
                FastVecScale(offset, &PLACE(vars->place)->axis[2], random_float_between(0.0f, 1.0f));
                FastVecAdd(aim, aim, offset);
                FastVecSub(way, aim, joint);
                qcopy(muzzle, joint + 4);
                yaw = &moby->rot.z;
                goal_yaw = fast_atan2(way[0], way[1]);
                accel = g_frame_time_sq * DEG(30);
                SteerAngleWithVelocity(yaw, goal_yaw, &vars->turn_velocity, accel, accel, g_frame_time * DEG(60));
                vars->barrel.pitch = -fast_atan2(vector_length_xy(way), way[2]);
                update_joint_turn(moby, &vars->barrel, 0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f);
                pitch_error = FastDiffRots(vars->barrel.rot[1], -fast_atan2(vector_length_xy(way), way[2]));
                if (fleet_frame_count % scale_ticks(TURRET_FIRE_FRAMES) == vars->fire_timer && pitch_error < DEG(2)) {
                    if (FastDiffRots(moby->rot.z, fast_atan2(PLACE(vars->place)->pos.f[0] - moby->pos.x,
                                                             PLACE(vars->place)->pos.f[1] - moby->pos.y)) < DEG(2)) {
                        char *flash;
                        vec_scale_to_length(joint, way, g_frame_time * 60.0f);
                        FastVecAdd(joint + 4, joint, joint + 4);
                        qzero(zero);
                        flash = spawn_fading_particle((char *)(joint + 4), (char *)zero, 0x80FF8F6F, 3, 1260000.0f);
                        if (flash != 0) {
                            flash[9] = truncate_float_to_s32(4.0f) + 112;
                        }
                        Moby_PlaySound(0, 0, moby);
                        spawn_fleet_turret_shot(moby, (char *)muzzle, (float *)(&PLACE(vars->place)->pos),
                                                g_frame_time * 60.0f);
                    }
                }
            }
            break;
        }
        case TURRET_FIRES_AT_JET: {
            Hero *hero = (Hero *)VIA_BASE(g_hero);
            if (hero->state.current != HERO_STATE_RIDE || hero->ship_moby == 0 ||
                hero->ship_moby->oclass != MOBY_CLASS_FIGHTER_JET_1379) {
                moby->state = TURRET_WAITS;
            } else {
                TargetLock target;
                float joint[8];
                float zero[4];
                float offset[4];
                float *yaw;
                float goal_yaw;
                float accel;
                float pitch_error;

                get_moby_joint_places(moby, 2, &fleet_turret_aim_joints, (char *)joint);
                FindNearestTargetMoby(moby, 512.0f, &target);
                FastVecSub(way, &target.pos, joint);
                qcopy(muzzle, joint + 4);
                yaw = &moby->rot.z;
                goal_yaw = fast_atan2(way[0], way[1]);
                accel = g_frame_time_sq * DEG(30);
                SteerAngleWithVelocity(yaw, goal_yaw, &vars->turn_velocity, accel, accel, g_frame_time * DEG(60));
                vars->barrel.pitch = -fast_atan2(vector_length_xy(way), way[2]);
                update_joint_turn(moby, &vars->barrel, 0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f);
                pitch_error = FastDiffRots(vars->barrel.rot[1], -fast_atan2(vector_length_xy(way), way[2]));
                if (fast_dec_timer(&vars->fire_timer) && pitch_error < DEG(2)) {
                    if (FastDiffRots(moby->rot.z, fast_atan2(target.pos.f[0] - moby->pos.x,
                                                             target.pos.f[1] - moby->pos.y)) < DEG(2)) {
                        if (coll_line(muzzle, &target.pos, COLL_NO_SHAPES, hero->ship_moby, 0) == 0) {
                            char *flash;
                            qzero(zero);
                            FastVecSub(offset, joint + 4, joint);
                            vec_scale_to_length(offset, offset, 250.0f);
                            FastVecAdd(offset, offset, joint + 4);
                            flash = spawn_fading_particle((char *)(joint + 4), (char *)zero, 0x80FF8F6F, 3, 1260000.0f);
                            if (flash != 0) {
                                flash[9] = truncate_float_to_s32(4.0f) + 112;
                            }
                            vars->fire_timer = scale_ticks(TURRET_FIRE_FRAMES) / 2;
                            Moby_PlaySound(0, 0, moby);
                            spawn_fleet_turret_shot(moby, (char *)muzzle, offset, g_frame_time * 60.0f);
                        }
                    }
                }
                if (vars->hunters != 0 && random_integer_below(500) == 0) {
                    try_activate_blarg_ship_from_list(vars->hunters);
                }
            }
            break;
        }
        case TURRET_EXPLODES:
            SpawnBreakFragment(moby, CLASS_TURRET_PIECE, (float *)(&moby->pos), &moby->rot, 0, 0, 0.0f, fleet_zero_vec,
                               fleet_zero_vec, fleet_zero_vec);
            SpawnBreakFragment(moby, CLASS_TURRET_PIECE_2, (float *)(&moby->pos), &moby->rot, 0, 0, 0.0f,
                               fleet_zero_vec, fleet_zero_vec, fleet_zero_vec);
            spawn_small_explosion(moby, &moby->pos, -1, 10.0f, 13.0f);
            DeleteMoby(moby);
            break;
    }
}

/* Takes the hits of a turret. Only the weapons of the jet hurt it. */
void process_dreks_fleet_turret_hits(Moby *moby) {
    TurretVars *vars;
    char *fade;
    HitMessage *hit;
    int result;
    float damage;
    int kind;
    vars = (TurretVars *)moby->pvars;
    if (moby->state != TURRET_STARTS) {
        damage = 0.0f;
        hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
        if (hit != 0) {
            if (hit->source != 0) {
                int source_class = ((Moby *)hit->source)->oclass;
                if (source_class != MOBY_CLASS_FIGHTER_JET_MISSILE) {
                    if (source_class != MOBY_CLASS_ROCKET_295)
                        hit = 0;
                }
            }
        }
        fade = (char *)&vars->fade;
        ComputeHitResponse(moby, hit, &vars->info.health, 0, &result, &damage, 0, 4);
        if (result != HIT_RESULT_NONE && moby->state != TURRET_EXPLODES) {
            float health = vars->info.health - damage;
            vars->info.health = health;
            kind = HIT_IGNORED;
            if (health <= 0.0f)
                kind = HIT_KILLS;
            if (kind == HIT_KILLS) {
                moby->state = TURRET_EXPLODES;
                *(short *)&moby->flags &= ~MOBY_IS_TARGET;
            }
            vars->fade.color[0] = 240;
            StartColorFade(moby, (short *)fade);
        }
        moby->hit_slot = MOBY_NO_HIT;
        StepColorFade(moby, fade);
    }
}

/* Spreads the Blarg ships of a turret evenly over the points of their path. */
void spread_blarg_ships_on_path(Moby *moby) {
    TurretVars *vars = (TurretVars *)moby->pvars;
    short count = 0;
    short point = 0;
    short *number;
    int group = vars->ships;

    if (group != -1) {
        number = fleet_moby_groups[group];
        if (number != 0) {
            unsigned short entry;
            LevelPath *path;
            short between;

            do {
                entry = *number;
                if (*(short *)(fleet_mobys + (entry & GROUP_MOBY) * 256 + 166) == MOBY_CLASS_BLARG_SHIP_1843) {
                    count++;
                }
                number++;
            } while ((short)entry >= 0);
            path = *(LevelPath **)(fleet_paths + vars->ships_path * 4);
            between = path->count / count;
            number = fleet_moby_groups[group];
            do {
                /* KEPT: the group again, now the offset of a ship in the table of the mobys */
                group = (*number & GROUP_MOBY) << 8;
                if (*(short *)(166 + group + fleet_mobys) == MOBY_CLASS_BLARG_SHIP_1843) {
                    char *ship = fleet_mobys + group;
                    BlargShipVars *ship_vars = ((BlargShipVars *)((Moby *)ship)->pvars);
                    qcopy_nc(ship + 16, &path->points[point]);
                    ship_vars->path = vars->ships_path;
                    ship_vars->point = point;
                    ship_vars->progress = 0.0f;
                    point = point + between;
                }
            } while (*number++ >= 0);
        }
    }
}

/* ---- Turning blades ---- */

extern unsigned char *spawn_fading_glow_particle(float *pos, char *vel, int color, unsigned char life, unsigned char b,
                                                 int mode, float scale);
extern float spinning_blades_turn_speed_scale SDATA(spinning_blades_turn_speed_scale);
extern float spinning_blades_base_elevation_degrees SDATA(spinning_blades_base_elevation_degrees);
extern float spinning_blades_arc_deg SDATA(spinning_blades_arc_deg);
extern float spinning_blades_radius SDATA(spinning_blades_radius);
extern int spinning_blades_particles_per_emission SDATA(spinning_blades_particles_per_emission);
extern float spinning_blades_particle_scale SDATA(spinning_blades_particle_scale);
extern float spinning_blades_particle_lifetime_max SDATA(spinning_blades_particle_lifetime_max);
extern int spinning_blades_particle_color SDATA(spinning_blades_particle_color);
extern void draw_spinning_blades(Moby *);

/* The three blades of energy that turn in the water. They hurt, but only exist while the hero is in the water. */
typedef struct BladesVars {
    f32 speed; /* 0x00 the level gives it, 28 to 87.5 either way; times 1.35 it is degrees per second */
    f32 step; /* 0x04 per frame */
} BladesVars;

/* Moby.state */
enum BladesState { BLADES_START = 0, BLADES_TURN = 1 };

#define BLADES 3
#define BLADE_LINES 5 /* the lines from the middle that hit; the first and the last also make lights */
#define BLADE_LAYERS 2
#define BLADE_TEXTURE 40
#define BLADES_HIT_RANGE 30.0f /* the lines only hit while the hero is this near */

/* Update of the blades: turns them, looks for what they hit, and makes lights that run along their edges. */
void spinning_blades_update(Moby *moby) {
    VecQuad to_hero[1];
    VecQuad facing[1];
    HitInfo hit;
    VecQuad basis[3];
    VecQuad matrix[4];
    VecQuad spoke[1];
    VecQuad sphere[1];
    VecQuad origin[1];
    VecQuad velocity[1];
    VecQuad delta[1];
    int line;
    int count;
    BladesVars *vars;
    float length;
    float first_angle;
    float line_angle;
    float side;
    int life;
    char *from;

    vars = (BladesVars *)moby->pvars;
    if (is_hero_in_water_or_dying() != 0) {
        switch (moby->state) {
            case BLADES_START:
                moby->update_dist = 255;
                moby->state = BLADES_TURN;
                vars->step = vars->speed * spinning_blades_turn_speed_scale * DEG_TO_RAD * g_frame_time;
                break;
            case BLADES_TURN:
                moby->rot.x = FastAddRots(moby->rot.x, vars->step);
                AddDrawCallback(draw_spinning_blades, moby);
                break;
        }
        FastVecSub(to_hero, &g_hero.motion.pos, &moby->pos);
        if (FastVecDot(to_hero, &moby->rot_row0) > 0.0f) {
            vec_scale_to_length(facing, &moby->rot_row0, 1.0f);
        } else {
            vec_scale_to_length(facing, &moby->rot_row0, -1.0f);
        }
        {
            int blade;
            hit.source = (char *)moby;
            hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
            hit.has_push = 1;
            hit.kind = HIT_KIND_SHOT;
            hit.damage = 1.0f;
            hit.push.f[2] = 1.0f;
            hit.push.f[3] = HIT_PUSH_MARK;
            hit.strength = 1;
            hit.source_class = *(unsigned short *)&moby->oclass;
            euler_rotation_basis(basis, &moby->rot);
            normalize_vector_triplet(basis);
            copy_matrix_rotation(matrix, basis);
            blade = 0;
            do {
                line = 0;
                do {
                    line_angle = FastNormalizeAngle(spinning_blades_arc_deg * DEG_TO_RAD * IntToFloat(line) * 0.5f) -
                                 spinning_blades_arc_deg * DEG_TO_RAD;
                    first_angle = spinning_blades_base_elevation_degrees * DEG_TO_RAD;
                    BuildSphericalOffset(
                        spoke, spinning_blades_radius, DEG(90),
                        FastAddRots(FastAddRots(first_angle, FastNormalizeAngle(IntToFloat(blade) * DEG(360 / BLADES))),
                                    line_angle));
                    transform_vector(spoke, spoke, matrix);
                    add_vectors(sphere, spoke, &moby->pos);
                    if (fast_vec_dist(&moby->pos, &g_hero.motion.pos) < BLADES_HIT_RANGE) {
                        coll_line(&moby->pos, spoke, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, moby, &hit);
                    }
                    sphere[0] = *(VecQuad *)&moby->pos;
                    *(float *)((char *)sphere + 12) = spinning_blades_radius;
                    if (FastBSphereCheck((char *)sphere, 20.0f) != -1 && (line == 0 || line == BLADE_LINES - 1)) {
                        velocity[0] = 0;
                        *(float *)((char *)velocity + 8) = 12.0f;
                        transform_vector_by_basis(velocity, velocity, &moby->rot_row0);
                        {
                            for (count = 0; count < spinning_blades_particles_per_emission; count++) {
                                side = -1.0f;
                                if (rand() & 1)
                                    side = 1.0f;
                                life = truncate_float_to_s32(
                                    scale_frames(random_float_between(spinning_blades_particle_lifetime_max * 0.5f,
                                                                      spinning_blades_particle_lifetime_max)));
                                if (life <= 0)
                                    life = 1;
                                FastVecSub(delta, spoke, &moby->pos);
                                velocity[0] = delta[0];
                                FastVecScale(velocity, velocity, side);
                                length = FastVecLength(velocity);
                                if (side < 0.0f)
                                    origin[0] = spoke[0];
                                else
                                    origin[0] = *(VecQuad *)&moby->pos;
                                FastVecScale(velocity, velocity, random_float_between(0.0f, 0.9f));
                                from = (char *)delta;
                                add_vectors(from, origin, velocity);
                                side = g_frame_time;
                                side *= 10.0f;
                                vec_scale_to_length(velocity, velocity,
                                                    random_float_between(side, length / IntToFloat(life * 4)));
                                spawn_fading_glow_particle(
                                    (float *)origin, (char *)velocity, spinning_blades_particle_color, life & 0xFF,
                                    random_integer_below(255) & 0xFF, 0, spinning_blades_particle_scale);
                            }
                        }
                    }
                    line++;
                } while (line < BLADE_LINES);
                blade++;
            } while (blade < BLADES);
        }
    }
}

/* WorldQuad with its uv as structs */
typedef struct BladeQuad {
    float corner[4][4];
    int color[4];
    struct {
        float x, y;
    } uv[4];
    long clamp;
    long tex0;
    long tex1;
    long alpha;
} BladeQuad;

extern struct {
    float x, y;
} spinning_blades_quad_base_uvs[4];
extern LayerSpeed spinning_blades_v_scroll_scale;
extern LayerSpeed spinning_blades_u_scroll_scale;
extern int spinning_blades_blend_a SDATA(spinning_blades_blend_a);
extern int spinning_blades_blend_b SDATA(spinning_blades_blend_b);
extern int spinning_blades_blend_c SDATA(spinning_blades_blend_c);
extern int spinning_blades_blend_d SDATA(spinning_blades_blend_d);
extern int spinning_blades_quad_color SDATA(spinning_blades_quad_color);
extern float spinning_blades_scroll_rate SDATA(spinning_blades_scroll_rate);

/* Draws the blades: each is a quad with one corner in the middle, in two layers that slide over it. */
void draw_spinning_blades(Moby *moby) {
    BladeQuad quad;
    float matrix[16];
    float slide;
    int layer;
    int blade;
    int corner;
    int uv;

    slide = IntToFloat(fleet_frame_count) * (spinning_blades_scroll_rate * g_frame_time);
    slide = fast_fmod(slide, 1.0f);
    euler_to_matrix(matrix, (float *)&moby->rot.x);
    *(VecQuad *)&matrix[12] = *(VecQuad *)&moby->pos;
    matrix[15] = 1.0f;
    quad.tex0 = GetEffectTex(BLADE_TEXTURE);
    quad.tex1 = 0xFF9000000260L;
    quad.alpha = (long)spinning_blades_blend_a | ((long)spinning_blades_blend_b << 2) |
                 ((long)spinning_blades_blend_c << 4) | ((long)spinning_blades_blend_d << 6) | 0x8000000000L;
    quad.clamp = 0;
    for (layer = 0; layer < BLADE_LAYERS; layer++) {
        for (uv = 0; uv < 4; uv++) {
            LayerSpeed speeds = spinning_blades_v_scroll_scale;

            quad.uv[uv].y = spinning_blades_quad_base_uvs[uv].y + slide * speeds.v[layer];
        }
        for (blade = 0; blade < BLADES; blade++) {
            for (corner = 0; corner < 4; corner++) {
                LayerSpeed speeds = spinning_blades_u_scroll_scale;
                float corner_angle[4] = {0.0f, -spinning_blades_arc_deg * DEG_TO_RAD,
                                         spinning_blades_arc_deg * DEG_TO_RAD, 0.0f};
                float *pos;
                float radius;

                quad.uv[corner].x = spinning_blades_quad_base_uvs[corner].x + slide * speeds.v[layer];
                radius = 0.0f;
                if (corner != 0) {
                    radius = spinning_blades_radius;
                }
                pos = quad.corner[corner];
                BuildSphericalOffset(pos, radius, DEG(90),
                                     FastNormalizeAngle(spinning_blades_base_elevation_degrees * DEG_TO_RAD +
                                                        IntToFloat(blade) * DEG(360 / BLADES) + corner_angle[corner]));
                pos[3] = 1.0f;
            }
            quad.color[3] = spinning_blades_quad_color;
            quad.color[2] = spinning_blades_quad_color;
            quad.color[1] = spinning_blades_quad_color;
            quad.color[0] = spinning_blades_quad_color;
            draw_world_quad(&quad, matrix, 0);
        }
    }
}

/* ---- Mines in the water ---- */

extern float floating_mine_bob_vertical_amplitude SDATA(floating_mine_bob_vertical_amplitude);
extern float floating_mine_bob_phase_rate_degrees SDATA(floating_mine_bob_phase_rate_degrees);
extern char *fleet_coll_hit_moby;

/* A mine that floats in the water */
typedef struct FloatingMineVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    f32 phase; /* 0x60 as it goes up and down */
    f32 offset; /* 0x64 */
} FloatingMineVars;

/* Moby.state */
enum FloatingMineState { MINE_STARTS = 0, MINE_FLOATS = 1 };

#define HIT_HURTS_MINES (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_ELECTRIC) /* a mask for MobyGetHitMessage */
#define MINE_BUBBLES 150

/* Update of a floating mine: it explodes when something other than a mine hits or touches it. */
void floating_mine_update(Moby *moby) {
    float no_push[4];
    HitInfo hit;
    float middle[4];
    float ground[4];
    float bubble_step[4];
    float way[4];
    int result;
    FloatingMineVars *vars = (FloatingMineVars *)moby->pvars;
    HitMessage *message;
    Hero *hero;
    float surface;
    int bubbles;
    clear_vector(no_push);
    message = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_MINES, 0);
    ComputeHitResponse(moby, message, &vars->info.health, 0, &result, 0, 0, 4);
    if (result >= HIT_RESULT_HIT && message != 0 && ((Moby *)message->source)->oclass != MOBY_CLASS_FLOATING_MINE) {
        spawn_explosion(moby, no_push, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 1, 7.0f, 0, 1, -1, 0);
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case MINE_STARTS:
            vars->phase = random_angle_radians();
            *(int *)&vars->offset = 0;
            moby->state = MINE_FLOATS;
            break;
        case MINE_FLOATS:
            bob_moby(floating_mine_bob_vertical_amplitude,
                     floating_mine_bob_phase_rate_degrees * DEG_TO_RAD * g_frame_time, moby, &vars->phase,
                     &vars->offset);
            make_hit_descriptor((char *)&hit, (int)moby, HIT_FROM_MOBY | HIT_HURTS_HERO, 1.0f, no_push);
            qcopy(middle, &moby->pos);
            middle[2] = middle[2] + 0.75f;
            hero = &g_hero;
            if (hero->coll_hit_moby == moby || hero->moby_ahead == moby ||
                coll_sphere_mobys(middle, 1.0f, COLL_BOTH_SIDES, moby, &hit)) {
                if (fleet_coll_hit_moby != 0 && ((Moby *)fleet_coll_hit_moby)->oclass != MOBY_CLASS_FLOATING_MINE) {
                    spawn_explosion(moby, no_push, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, 1, 7.0f, 0, 1, -1,
                                    0);
                    moby->pos.z = moby->pos.z + 1.0f;
                    surface = resolve_camera_surface_height((float *)(&moby->pos), ground);
                    moby->pos.z = moby->pos.z - 1.0f;
                    bubbles = MINE_BUBBLES - 1;
                    do {
                        *(VecQuad *)way = 0;
                        way[0] = random_float_between(-1.0f, 1.0f);
                        way[1] = random_float_between(-1.0f, 1.0f);
                        way[2] = random_float_between(-0.5f, 2.0f);
                        *(VecQuad *)bubble_step = *(VecQuad *)way;
                        vec_scale_to_length(bubble_step, bubble_step,
                                            random_float_between(g_frame_time * 4.0f, g_frame_time * 8.0f));
                        spawn_bubble_particle(&moby->pos, bubble_step, random_float_between(0.05f, 0.1f) * 210000.0f,
                                              surface);
                    } while (--bubbles >= 0);
                    DeleteMoby(moby);
                }
            }
            break;
    }
}

/* ---- Doors ---- */

extern char *fleet_mobys MACRO_ADDR;
extern int fleet_game_mode MACRO_ADDR;

/* Half of a door. The level gives the boxes, and a moby that opens it like the hero. */
typedef struct DoorVars {
    Vec4A start_pos; /* 0x00 */
    s32 opener; /* 0x10 number in fleet_mobys, -1 none */
    f32 offset; /* 0x14 how far it has slid */
    s32 open_box; /* 0x18 cuboid: opens when the hero is in it */
    s32 close_box; /* 0x1C cuboid: closes when nobody is in it */
    s32 sound; /* 0x20 row of voice_pool, -1 none */
} DoorVars;

/* Moby.state */
enum DoorState {
    DOOR_STARTS = 0,
    DOOR_IS_CLOSED = 1,
    DOOR_OPENS = 2,
    DOOR_STAYS = 3, /* nothing found sets it */
    DOOR_IS_OPEN = 4,
    DOOR_CLOSES = 5
};

#define DOOR_WIDTH 2.0f
#define DOOR_SPEED 3.0f /* per second */

/* Classes of doors. The others, 1359, 1362, 1364, 1369 and 1372, are the second halves. */

/* Doors whose model faces across their way. Moby.command tells the two halves apart: 1 slides forward. */
#define DOOR_SLIDES_SIDEWAYS(oclass)                                                                             \
    ((oclass) == MOBY_CLASS_DOOR_1372 || (oclass) == MOBY_CLASS_DOOR_1373 || (oclass) == MOBY_CLASS_DOOR_1367 || \
     (oclass) == MOBY_CLASS_DOOR_1369)
#define DOOR_SLIDES_FORWARD(oclass)                                                                              \
    ((oclass) == MOBY_CLASS_DOOR_1360 || (oclass) == MOBY_CLASS_DOOR_1361 || (oclass) == MOBY_CLASS_DOOR_1363 || \
     (oclass) == MOBY_CLASS_DOOR_1367 || (oclass) == MOBY_CLASS_DOOR_1373)

/* Moby.command of half a door: the way it slides when it opens */
#define DOOR_HALF_BACKWARD 0
#define DOOR_HALF_FORWARD 1

/* Stops the sound of a door, if the moby still has it */
#define STOP_DOOR_SOUND(moby, vars, number)                         \
    number = (vars)->sound;                                         \
    if (number != -1) {                                             \
        VoicePoolRow *voice = VOICE(number);                        \
        if (voice->owner == (moby) && voice->state != VOICE_FREE) { \
            Sound_StopSlot(number);                                 \
        }                                                           \
    }                                                               \
    (vars)->sound = -1
#define START_DOOR_SOUND(moby, vars)                                                          \
    if (*(int *)&(moby)->pclass->sounds != 0 && voice_is_playing(moby, (vars)->sound) == 0) { \
        (vars)->sound = Moby_PlaySound(0, 4, moby);                                           \
    }

/* Update of half a door. It slides away when the hero or its opener comes near, and back when they and the camera are
   gone. A door that hangs upside down only opens for a hero with the Magneboots on.
   KEPT: the length of a step has two names. */
void fleet_door_update(Moby *moby) {
    DoorVars *vars = (DoorVars *)moby->pvars;
    float slide[4];
    float pos[4];
    float yaw;
    float step;
    float back_step;
    float offset;
    int number;

    if (vars->open_box == -1 || vars->close_box == -1) {
        DeleteMoby(moby);
        return;
    }
    if (fleet_game_mode == GAME_MODE_CUTSCENE)
        return;
    switch (moby->state) {
        case DOOR_STARTS:
            if (DOOR_SLIDES_FORWARD(moby->oclass)) {
                moby->command = DOOR_HALF_FORWARD;
            }
            *(VecQuad *)&vars->start_pos.x = *(VecQuad *)&moby->pos;
            moby->state = DOOR_IS_CLOSED;
            break;
        case DOOR_OPENS:
            START_DOOR_SOUND(moby, vars);
            step = g_frame_time * DOOR_SPEED;
            offset = vars->offset;
            if (moby->command == DOOR_HALF_BACKWARD)
                step = -step;
            vars->offset = offset + step;
            if (DOOR_SLIDES_SIDEWAYS(moby->oclass)) {
                yaw = FastAddRots(DEG(90), moby->rot.z);
                slide[0] = FastCos(yaw) * vars->offset;
                slide[1] = FastSin(yaw) * vars->offset;
                slide[2] = 0.0f;
            } else {
                slide[0] = FastCos(moby->rot.z) * vars->offset;
                slide[1] = FastSin(moby->rot.z) * vars->offset;
                slide[2] = 0.0f;
            }
            FastVecAdd(pos, &vars->start_pos, slide);
            *(VecQuad *)&moby->pos = *(VecQuad *)pos;
            if (absolute_float(vars->offset) > DOOR_WIDTH) {
                STOP_DOOR_SOUND(moby, vars, number);
                moby->state = DOOR_IS_OPEN;
            }
            break;
        case DOOR_IS_CLOSED:
            vars->offset = 0.0f;
            STOP_DOOR_SOUND(moby, vars, number);
            if (absolute_float(moby->rot.x) < DEG(45) || g_hero.magnet_mode != 0) {
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->open_box) == 0) {
                    if (vars->opener == -1)
                        break;
                    if (is_point_in_cuboid(fleet_mobys + vars->opener * 256 + 16, vars->open_box) == 0)
                        break;
                }
                START_DOOR_SOUND(moby, vars);
                moby->state = DOOR_OPENS;
            }
            break;
        case DOOR_STAYS:
            break;
        case DOOR_IS_OPEN:
            STOP_DOOR_SOUND(moby, vars, number);
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->close_box))
                break;
            if (is_point_in_cuboid(fleet_camera_pos, vars->close_box))
                break;
            if (vars->opener != -1 && is_point_in_cuboid(fleet_mobys + vars->opener * 256 + 16, vars->open_box))
                break;
            START_DOOR_SOUND(moby, vars);
            moby->state = DOOR_CLOSES;
            break;
        case DOOR_CLOSES:
            START_DOOR_SOUND(moby, vars);
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->open_box) ||
                is_point_in_cuboid(fleet_camera_pos, vars->open_box) ||
                (vars->opener != -1 && is_point_in_cuboid(fleet_mobys + vars->opener * 256 + 16, vars->open_box))) {
                moby->state = DOOR_OPENS;
                break;
            }
            offset = absolute_float(vars->offset);
            back_step = g_frame_time * DOOR_SPEED;
            if (offset > back_step) {
                float now = vars->offset;
                float next;
                if (moby->command == DOOR_HALF_BACKWARD) {
                    float minus_step = -back_step;
                    next = now - minus_step;
                } else {
                    next = now - back_step;
                }
                vars->offset = next;
            } else {
                vars->offset = 0.0f;
            }
            if (DOOR_SLIDES_SIDEWAYS(moby->oclass)) {
                yaw = FastAddRots(DEG(90), moby->rot.z);
                slide[0] = FastCos(yaw) * vars->offset;
                slide[1] = FastSin(yaw) * vars->offset;
                slide[2] = 0.0f;
            } else {
                slide[0] = FastCos(moby->rot.z) * vars->offset;
                slide[1] = FastSin(moby->rot.z) * vars->offset;
                slide[2] = 0.0f;
            }
            FastVecAdd(pos, &vars->start_pos, slide);
            *(VecQuad *)&moby->pos = *(VecQuad *)pos;
            if (vars->offset == 0.0f) {
                STOP_DOOR_SOUND(moby, vars, number);
                moby->state = DOOR_IS_CLOSED;
            }
            break;
    }
}

/* ---- Shots of the turrets ---- */

extern char fleet_coll_hit[];
extern int gameplay_event_frame_count MACRO_ADDR;

/* A shot of a turret */
typedef struct TurretShotVars {
    Vec4A step; /* 0x00 per frame */
    Vec4A goal; /* 0x10 */
    u8 pad_20[24];
    s32 timer; /* 0x38 */
    char *turret; /* 0x3C the one that fired it */
    f32 speed; /* 0x40 */
} TurretShotVars;

/* Moby.state */
enum TurretShotState { SHOT_FLIES = 0, SHOT_HITS = 1 /* only its lights */ };

/* Counts the first time that a shot hits a hero with the Magneboots on */
#define COUNT_TURRET_SHOT_HIT(now)                                                                                 \
    MoveUsage *rec = help_records;                                                                                 \
    if (rec[HELP_RECORD_TURRETS_DETOUR].count == 0) {                                                              \
        rec[HELP_RECORD_TURRETS_DETOUR].count++;                                                                   \
        now = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;                                           \
        if (rec[HELP_RECORD_TURRETS_DETOUR].last_time < now) {                                                     \
            rec[HELP_RECORD_TURRETS_DETOUR].last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT; \
        }                                                                                                          \
        rec[HELP_RECORD_TURRETS_DETOUR].level_mask =                                                               \
            rec[HELP_RECORD_TURRETS_DETOUR].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;            \
    }

/* Whether a shot is outside a box round the level */
#define OUTSIDE(moby, low, high)                                                                           \
    (moby)->pos.x > (high) || (moby)->pos.y > (high) || (moby)->pos.z > (high) || (moby)->pos.x < (low) || \
        (moby)->pos.x < (low) || (moby)->pos.y < (low) || (moby)->pos.z < (low)

/* Update of a shot of a turret. It can still turn a little to the hero, and explodes on what it hits, which can not
   be its own turret. */
void fleet_turret_shot_update(Moby *moby) {
    float pos[4];
    float tail[4];
    float way[4];
    float hero_middle[4];
    float middle[4];
    HitInfo hit;
    TurretShotVars *vars = (TurretShotVars *)moby->pvars;
    char *goal;
    Hero *hero;
    Hero *hero_2;
    CollisionHit *result;
    int age;
    int hit_moby;
    int now;

    switch (moby->state) {
        case SHOT_FLIES:
            moby->draw_dist = 0;
            moby->visible = 0;
            goal = (char *)&vars->goal;
            *(VecQuad *)hero_middle = *(VecQuad *)&g_hero.motion.body_center.i[0];
            hero_middle[2] = hero_middle[2] - 0.5f;
            if (vec_distance_xy(hero_middle, goal) < 8.0f) {
                lerp_vector(goal, hero_middle, goal, 0.99f);
            }
            if (vec_distance_xy(&moby->pos, goal) > 4.0f) {
                if (FastDiffRots(moby->rot.z, fast_atan2(vars->goal.x - moby->pos.x, vars->goal.y - moby->pos.y)) <
                    DEG(45)) {
                    FastVecSub(way, goal, &moby->pos);
                    vec_scale_to_length(&vars->step, way, vars->speed);
                }
            }
            FastVecScale(way, &vars->step, -20.0f);
            age = 0;
            FastVecAdd(pos, &moby->pos, &vars->step);
            FastVecAdd(tail, &moby->pos, way);
            lerp_vector(middle, pos, &moby->pos, 0.5f);
            if (vars->timer < 60) {
                age = (60 - vars->timer) >> 2;
            }
            spawn_jet_trail_particle((char *)pos, 1, age);
            spawn_jet_trail_particle((char *)middle, 1, age);
            spawn_jet_trail_particle((char *)pos, 0, age);
            tail[2] = tail[2] + 0.25f;
            make_hit_descriptor((char *)&hit, (int)moby, HIT_HURTS_HERO, 6.0f, ((char *)vars));
            hit.source_class = moby->oclass;
            qcopy(&moby->pos, pos);
            result = (CollisionHit *)fleet_coll_hit;
            result->moby = 0;
            if (coll_line(tail, pos, 0, moby, &hit) != 0 || coll_sphere(&moby->pos, 0.5f, 0, moby) != 0) {
                hit_moby = result->moby;
                if (hit_moby != 0) {
                    if (hit_moby != *(int *)&vars->turret) {
                        hero = &g_hero;
                        if (hero->magnet_mode != 0 && hit_moby == *(int *)&hero->moby) {
                            COUNT_TURRET_SHOT_HIT(now);
                        }
                        qcopy(&moby->pos, fleet_coll_hit_point);
                        MobySphereHitDirectional((int)moby, 0.75f, &moby->pos, HIT_HURTS_HERO, 6.0f, 0.0f,
                                                 HIT_KIND_WRENCH, 1, 0);
                        hero_2 = &g_hero;
                        if (hero_2->magnet_mode != 0 && *(int *)(fleet_coll_hit_point - 8) == *(int *)&hero_2->moby) {
                            COUNT_TURRET_SHOT_HIT(now);
                        }
                        vars->timer = scale_ticks(30);
                        moby->state = SHOT_HITS;
                        return;
                    }
                } else if (vec_distance_xy(&moby->pos, &((Moby *)vars->turret)->pos) > 10.0f) {
                    qcopy(&moby->pos, &result->point);
                    vars->timer = scale_ticks(30);
                    moby->state = SHOT_HITS;
                    return;
                }
            }
            if (scale_ticks(70) < vars->timer) {
                if (OUTSIDE(moby, 80.0f, 890.0f)) {
                    vars->timer = scale_ticks(70);
                }
            }
            if (fast_dec_timer(&vars->timer) != 0 || OUTSIDE(moby, 10.0f, 968.0f)) {
                DeleteMoby(moby);
            }
            break;
        case SHOT_HITS: {
            float x = random_float_between(g_frame_time + g_frame_time, g_frame_time * 10.0f);
            float y = random_float_between(-DEG(180), DEG(180));
            BuildSphericalOffset(pos, x, y, random_float_between(-DEG(180), DEG(180)));
            spawn_fading_glow_particle(&moby->pos.x, (char *)pos, 0x60FF3020, 15, random_integer_below(255), 0, 3.0f);
            if (fast_dec_timer(&vars->timer) != 0) {
                DeleteMoby(moby);
            }
            break;
        }
    }
}

/* Fires a shot of a turret from a place to another. It flies for 10 seconds at most. */
char *spawn_fleet_turret_shot(Moby *turret, char *start, float *target, float speed) {
    Moby *shot = CreateMoby(MOBY_CLASS_FLEET_TURRET_SHOT);
    if (shot != 0) {
        TurretShotVars *vars;
        f32 *pos = (f32 *)&shot->pos;
        float way[4];
        shot->update_dist = 255;
        shot->draw_dist = 255;
        shot->visible = 1;
        shot->state = SHOT_FLIES;
        shot->light = turret->light;
        qcopy(pos, start);
        vars = (TurretShotVars *)shot->pvars;
        vars->speed = speed;
        qcopy(&vars->goal, target);
        vars->timer = scale_ticks(600);
        vars->turret = turret;
        FastVecSub(way, (float *)&vars->goal, pos);
        vec_scale_to_length(vars, way, vars->speed);
        shot->rot.z = fast_atan2(target[0] - shot->pos.x, target[1] - shot->pos.y);
        shot->rot.y = -fast_atan2(vec_distance_xy(pos, target), target[2] - shot->pos.z);
    }
    return (char *)shot;
}

/* ---- The jet of the hero: its display ---- */

#define LOCK_TEXTURE 46

/* Draws the four corners of a sight round x, y: the same picture four times, each a quarter turn further. */
void Effect_DrawFourQuadStar(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, float x,
                             float y, float size, float angle) {
    int texture;
    float width;
    texture = GetEffectTex(LOCK_TEXTURE);
    width = size * 20.0f;
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
    angle = FastAddRots(angle, DEG(90));
    append_rotated_textured_screen_quad(x, y, width, width, angle, 63, 63, texture, 0xFFFFF3, red, green, blue, alpha);
}

extern unsigned char gCheats[] MACRO_ADDR;

/* Variables of the jet (MOBY_CLASS_FIGHTER_JET_1379). The level gives the places, the group and the texture. */
typedef struct FighterJetVars {
    Vec4A step; /* 0x000 per frame */
    Vec4A way; /* 0x010 the same with length 1 */
    f32 camera_rot[4]; /* 0x020 */
    f32 rot[4]; /* 0x030 the way it flies. Moby.rot is this and a lean for the look of it. */
    f32 start_pos[4]; /* 0x040 where the level put it */
    f32 start_rot[4]; /* 0x050 */
    u8 view; /* 0x060 which camera place: 0 behind it; 1 is close, but nothing sets it */
    u8 gun; /* 0x061 the side that fires next */
    s16 respawn_timer; /* 0x062 */
    f32 speed; /* 0x064 */
    s16 launch_frames; /* 0x068 it can not be steered at first */
    u16 rocket_tube; /* 0x06A 0 to 3 */
    f32 steer_x; /* 0x06C -1 to 1, follows the stick */
    f32 steer_y; /* 0x070 */
    u8 pad_074[12];
    s32 gun_timer; /* 0x080 */
    s32 rocket_timer; /* 0x084 */
    Moby *lock; /* 0x088 the target in the sight, 0 none */
    s32 lock_timer; /* 0x08C */
    f32 steer_x_velocity; /* 0x090 */
    f32 steer_y_velocity; /* 0x094 */
    f32 roll_velocity; /* 0x098 */
    u8 pad_09C[4];
    f32 camera_rot_velocity[3]; /* 0x0A0 */
    f32 start_fov; /* 0x0AC */
    f32 fov; /* 0x0B0 */
    f32 camera_offset[3]; /* 0x0B4 */
    f32 fov_velocity; /* 0x0C0 */
    f32 boost; /* 0x0C4 0 at the normal speed, 1 at the highest one */
    f32 camera_offset_velocity[3]; /* 0x0C8 */
    u8 pad_0D4[8];
    s32 crash_timer; /* 0x0DC a crash hurts when this has run out */
    s32 sight_x; /* 0x0E0 on the screen */
    s32 sight_y; /* 0x0E4 */
    s32 targets_left; /* 0x0E8 */
    Moby *rocket_target; /* 0x0EC the lock, when it is ready */
    f32 shown_health; /* 0x0F0 goes to the health of the ship */
    s32 bar_level; /* 0x0F4 of the health bar as it was drawn */
    s32 end_timer; /* 0x0F8 */
    s32 exit_place; /* 0x0FC where the hero gets out */
    s32 end_place; /* 0x100 where the jet stands after the mission */
    s32 first_texture; /* 0x104 of the display, counted from RADAR_TEXTURE */
    s32 engine_sound; /* 0x108 rows of voice_pool, -1 none */
    s32 boost_sound; /* 0x10C */
    s32 middle_place; /* 0x110 cuboid: far from its middle the jet slowly turns back to it */
    f32 arrow_phase; /* 0x114 */
    s32 lost_frames; /* 0x118 since the locked target left the sight */
    s32 group; /* 0x11C mobys that only exist during the flight, -1 none */
    s32 start_place; /* 0x120 */
    s32 unk_124; /* 0x124 only set, to -1 */
    s32 lock_class; /* 0x128 class of the locked target, -1 none */
    s32 bounds; /* 0x12C cuboid: the jet is steered back at its edge */
    f32 fade; /* 0x130 of the picture, 0 to 1 */
    u8 pad_134[12];
} FighterJetVars;
typedef char fighter_jet_vars_size[(sizeof(FighterJetVars) == 320) ? 1 : -1];

/* Moby.state of the jet */
enum FighterJetState {
    JET_STARTS = 0,
    JET_WAITS = 1, /* for the hero to get in */
    JET_FADES_OUT = 2,
    JET_STATE_3 = 3, /* nothing sets this one, 6 or 10 */
    JET_FLIES = 4,
    JET_IS_LEFT = 5, /* the hero gets out before the end */
    JET_STATE_6 = 6,
    JET_DESTROYED = 7,
    JET_MISSION_DONE = 8,
    JET_GONE = 9,
    JET_STATE_10 = 10
};

/* Moby.command of the jet. Nothing here holds it; on Gemlik the tractor beam does (FighterJetCommand in
   pvars/gemlik.h). */
#define JET_IS_FREE 0

/* Textures of the display */
#define RADAR_TEXTURE 40 /* two pictures, one over the other; its icons come after them */
#define SIGHT_TEXTURE 17 /* two pictures */
#define SIGHT_DOT_TEXTURE 8

/* The radar */
#define RADAR_X 432
#define RADAR_BOTTOM 80 /* its middle is this far above the lower edge of the picture */
#define RADAR_RADIUS 46.0f
#define RADAR_FADE 8.0f /* the icons fade in this part of the edge */

/* Radar icons: rows of l17_fighter_jet_radar_contact_icon_definitions */
enum RadarIcon { RADAR_TARGET = 0, RADAR_ENEMY = 1, RADAR_CRATE = 2 };

/* Colours are alpha, blue, green, red */
#define RADAR_GREY 0x70808080
#define RADAR_ORANGE 0x70004080
#define RADAR_YELLOW 0x70007080

extern RadarIconPicture l17_fighter_jet_radar_contact_icon_definitions[];

/* Draws the icon of a moby on the radar, which turns with the camera. 14 units of the level are one pixel. */
void draw_fighter_jet_radar_contact_icon(float *camera_rot, char *camera_pos, Moby *moby, int icon, long color,
                                         int first_texture) {
    float turn[4];
    float matrix[16];
    float way[4];
    float pos[4];
    float length;
    float side;
    int x, y;
    RadarIconPicture *picture;

    qzero(turn);
    turn[2] = camera_rot[2];
    turn[2] = FastSubRots(DEG(90), turn[2]);
    euler_to_matrix(matrix, turn);
    FastVecSub(way, &moby->pos, camera_pos);
    way[2] = 0.0f;
    transform_vector(pos, way, matrix);
    FastVecScale(pos, pos, 1.0f / 14.0f);
    length = FastVecLength(pos);
    side = 1.0f;
    if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
        side = -1.0f;
    }
    x = truncate_float_to_s32(side * pos[0]);
    y = truncate_float_to_s32(-pos[1]);
    if (length < RADAR_RADIUS) {
        if (length > RADAR_RADIUS - RADAR_FADE) {
            float f;
            length = RADAR_RADIUS - length;
            f = IntToFloat(((unsigned long)color >> 24) & 0xFF) * length;
            color &= 0xFFFFFF;
            color = (truncate_float_to_s32(f * 0.125f) << 24) | color;
        }
        picture = &l17_fighter_jet_radar_contact_icon_definitions[icon];
        y -= RADAR_BOTTOM;
        y += frame_size;
        x += RADAR_X;
        DrawTexturedQuad(x - picture->x, y - picture->y, picture->width, picture->height, picture->u, picture->v,
                         picture->width, picture->height, color,
                         GetEffectTex(first_texture + RADAR_TEXTURE + picture->texture));
    }
}

extern char *fleet_updated_mobys MACRO_ADDR;
extern float fleet_camera_lateral_axis[];
extern char l17_fighter_jet_target_marker_vertices[];
extern char fleet_camera_matrix[];
extern short l17_fighter_jet_offscreen_arrow_vertices;

/* Draws a ring that turns round a target on the screen */
#define DRAW_TARGET_RING(color, size, turns)                                                                      \
    {                                                                                                             \
        float x = (v[0] - scr[4]) * 0.0625f;                                                                      \
        float y = (v[1] - scr[5]) * 0.0625f;                                                                      \
        float ang = normalize_angle(IntToFloat(fleet_frame_count) / 20.0f);                                       \
        draw_turned_shape_2d(l17_fighter_jet_target_marker_vertices, 30, 0xFFFFF3, color, x, y, size, turns ang); \
    }
#define RED_RING 0x500000FF
#define TURRET_RING 0x400000FF
#define GREEN_RING 0xFF00FF00

/* Finds the target nearest to the sight, draws the creatures and crates on the radar and a ring round the targets, and
   counts the turrets in targets_left. With no turret in the picture an arrow points to the nearest one. `lock` is the
   target to keep, `skipped` one not to take. The fleet has only turrets and Blarg ships: the other classes belong to
   other levels.
   BUG: a turret is put on the radar with its own place in place of the camera's, so its icon is always in the middle.
   */
int select_fighter_jet_target_and_draw_contacts(Moby *jet, FighterJetVars *vars, char *camera_pos, float *camera_rot,
                                                float unused_0, float unused_1, float unused_2, Moby *lock,
                                                Moby *skipped) {
    float v[4];
    float above[4];
    float matrix[16];
    float arrow_goal[4];
    int x_on_screen, y_on_screen, edge_x, edge_y;
    Moby *moby;
    Moby *target;
    int sees_turret;
    Moby *nearest;
    int best;
    int *scr;
    float nearest_dist;
    int dx, dy, reach, sight_dist;
    float x, y, angle, hero_dist, dist, yaw_error, pitch_error, error, phase;

    moby = fleet_updated_mobys;
    best = 0x7FFFFFFF;
    target = 0;
    vars->targets_left = 0;
    sees_turret = 0;
    nearest_dist = 100000.0f;
    nearest = 0;
    while (moby != 0) {
        scr = (int *)g_screen_extent;
        if ((moby->flags & MOBY_IS_TARGET) && moby->visible != 0 && moby != 0 && moby->pclass != 0 &&
            moby->pclass->type == MOBY_TYPE_CREATURE) {
            project_world_point_to_screen_pixels(&moby->pos, &x_on_screen, &y_on_screen, 0);
            dx = x_on_screen - vars->sight_x;
            dy = y_on_screen - vars->sight_y;
            if (dx < 0)
                dx = -dx;
            if (dy < 0)
                dy = -dy;
            qcopy(v, fleet_camera_lateral_axis);
            FastVecScale(v, fleet_camera_lateral_axis, moby->bsphere.w / 1280.0f);
            FastVecAdd(v, v, &moby->pos);
            project_world_point_to_screen_pixels(v, &edge_x, &edge_y, 0);
            edge_x -= x_on_screen;
            edge_y -= y_on_screen;
            reach = truncate_float_to_s32(square_root(IntToFloat(edge_x * edge_x + edge_y * edge_y))) + 28;
            if (dx < reach && dy < reach) {
                if (lock != 0) {
                    if (moby == lock) {
                        best = 0;
                        target = moby;
                    }
                } else if (moby != skipped) {
                    sight_dist = dx * dx + dy * dy;
                    if (sight_dist < best) {
                        target = moby;
                        best = sight_dist;
                    }
                }
            }
        }
        switch (moby->oclass) {
            case MOBY_CLASS_SHIP_AMMO_PICKUP:
            case MOBY_CLASS_SHIP_CRATE_MISSILES:
                draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_CRATE, RADAR_GREY,
                                                    vars->first_texture);
                break;
            case MOBY_CLASS_SHIP_HEALTH_PICKUP:
            case MOBY_CLASS_SHIP_CRATE_HEALTH:
                draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_CRATE, RADAR_GREY,
                                                    vars->first_texture);
                break;
            case MOBY_CLASS_STARFIGHTER_HOMING_ROCKET:
                draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_ORANGE,
                                                    vars->first_texture);
                break;
            case MOBY_CLASS_STARFIGHTER_MINE:
                draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_YELLOW,
                                                    vars->first_texture);
                break;
            case MOBY_CLASS_UNMARKED_COUNTED_TARGET:
            case MOBY_CLASS_STARFIGHTER_WEAK_SPOT:
            case MOBY_CLASS_PRIORITY_LOCK_TARGET:
            case MOBY_CLASS_MARKED_COUNTED_TARGET:
                project_to_screen(v, &moby->pos);
                if (moby->oclass != MOBY_CLASS_UNMARKED_COUNTED_TARGET) {
                    if (moby->visible != 0) {
                        DRAW_TARGET_RING(RED_RING, 1.0f, +);
                        DRAW_TARGET_RING(RED_RING, 1.3f, -);
                    }
                }
                if (moby->oclass != MOBY_CLASS_STARFIGHTER_WEAK_SPOT) {
                    vars->targets_left = vars->targets_left + 1;
                }
                draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_TARGET, RADAR_GREY,
                                                    vars->first_texture);
                break;
            case MOBY_CLASS_DREKS_FLEET_TURRET:
                qcopy(above, &moby->pos);
                above[2] += 4.0f;
                project_to_screen(v, above);
                if (moby->visible != 0) {
                    sees_turret = 1;
                    DRAW_TARGET_RING(TURRET_RING, 2.0f, +);
                    DRAW_TARGET_RING(TURRET_RING, 2.5f, -);
                }
                hero_dist = fast_vec_dist(&moby->pos, &g_hero.motion.pos);
                if (hero_dist < nearest_dist) {
                    nearest = moby;
                    nearest_dist = hero_dist;
                }
                draw_fighter_jet_radar_contact_icon(camera_rot, (char *)above, moby, RADAR_TARGET, RADAR_GREY,
                                                    vars->first_texture);
                vars->targets_left = vars->targets_left + 1;
                break;
            case MOBY_CLASS_STARFIGHTER_ESCORT:
            case MOBY_CLASS_FLAG_GATED_SCREEN_MARKER_TARGET:
                if (!(moby->flags & MOBY_HIDDEN)) {
                    project_to_screen(v, &moby->pos);
                    if (moby->visible != 0) {
                        DRAW_TARGET_RING(GREEN_RING, 1.0f, -);
                    }
                    draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_GREY,
                                                        vars->first_texture);
                }
                break;
            case MOBY_CLASS_STATE_GATED_MARKED_TARGET:
                if (!(moby->flags & MOBY_HIDDEN) && moby->state >= 2) {
                    project_to_screen(v, &moby->pos);
                    if (moby->visible != 0) {
                        DRAW_TARGET_RING(GREEN_RING, 1.0f, -);
                    }
                    draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_GREY,
                                                        vars->first_texture);
                }
                break;
            case MOBY_CLASS_EXCLUDED_FROM_RADAR:
            case MOBY_CLASS_RADAR_RENDER_BYPASS:
            case MOBY_CLASS_RADAR_ICON_SUPPRESSED:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_392:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_393:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_394:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_395:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_396:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_399:
            case MOBY_CLASS_QWARKS_STARFIGHTER_PART_400:
            case MOBY_CLASS_RADAR_DRAW_SUPPRESSED:
            case 1333:
            case 1334:
            case 1335:
            case 1336:
            case 1337:
            case 1338:
                break;
            default:
                if (moby != 0 && moby->pclass != 0 && moby->pclass->type == MOBY_TYPE_CREATURE) {
                    draw_fighter_jet_radar_contact_icon(camera_rot, camera_pos, moby, RADAR_ENEMY, RADAR_GREY,
                                                        vars->first_texture);
                }
                break;
        }
        moby = moby->next;
    }
    if (sees_turret == 0 && nearest != 0) {
        char *nearest_pos;
        char *jet_pos;
        qcopy(arrow_goal, &nearest->pos);
        nearest_pos = &nearest->pos;
        arrow_goal[2] += 4.0f;
        jet_pos = &jet->pos;
        project_to_screen(above, arrow_goal);
        matrix_from_basis_rows(matrix, fleet_camera_matrix);
        FastVecSub(v, nearest_pos, &g_hero.motion.pos);
        transform_vector(v, v, matrix);
        v[0] = -v[1];
        v[1] = -v[2];
        v[2] = 0.0f;
        vec_scale_to_length(v, v, 160.0f);
        angle = FastAddRots(fast_atan2(v[0], v[1]), DEG(90));
        v[0] += 256.0f;
        v[1] += 208.0f;
        dist = fast_vec_dist(jet_pos, nearest_pos);
        yaw_error = absolute_float(
            FastSubRots(fast_atan2(nearest->pos.x - jet->pos.x, nearest->pos.y - jet->pos.y), vars->rot[2]));
        pitch_error = absolute_float(
            FastSubRots(-fast_atan2(vec_distance_xy(jet_pos, nearest_pos), nearest->pos.z - jet->pos.z), vars->rot[1]));
        error = square_root(yaw_error * yaw_error + pitch_error * pitch_error);
        phase = FastAddRots(vars->arrow_phase, 0.1f / (error / DEG(180)));
        vars->arrow_phase = phase;
        draw_turned_shape_2d(&l17_fighter_jet_offscreen_arrow_vertices, 3, 0xFFFFF3,
                             (truncate_float_to_s32((FastSin(phase) + 1.4f) * 53.0f) << 24) | 0x8000, v[0], v[1],
                             240.0f / dist + 1.5f, angle);
    }
    return (int)target;
}

extern int l17_fighter_jet_lock_timer_reload SDATA(l17_fighter_jet_lock_timer_reload);

/* Lets go of the target */
#define DROP_LOCK(vars)        \
    (vars)->rocket_target = 0; \
    (vars)->lock_class = -1;   \
    (vars)->lock = 0
#define SHIP_AMMO (((u8 *)hero_globals_base)[0x2413]) /* Hero.ship_ammo */
/* Whether a target is not there any more. KEPT: the state is read in two ways, or the two tests become one. */
#define TARGET_IS_GONE(moby) ((moby)->state == MOBY_FREE || *(u8 *)&(moby)->state == MOBY_DELETED)

/* Keeps the target of the rockets or looks for a new one. It is dropped when it is gone or not drawn, when it leaves
   the sight (for a second, once the lock is ready), after 600 frames, when there are no rockets, or with Right on the
   pad, which then looks for another one.
   KEPT: the jumps. */
void update_fighter_jet_target_lock(Moby *jet, FighterJetVars *vars) {
    Moby *skipped = 0;
    PadState *pad;
    Moby *lock;
    Moby *found;
    float camera_rot[4];
    int time;
    if (!(fleet_game_mode >= GAME_MODE_MENU && fleet_game_mode <= GAME_MODE_MESSAGE)) {
        fast_dec_timer(&vars->lock_timer);
    }
    if (vars->lock_timer != 0 && vars->lock != 0 && vars->lock->oclass == vars->lock_class &&
        !TARGET_IS_GONE(vars->lock)) {
        pad = &g_controller_state;
        if (vars->lock->visible != 0) {
            if (pad->raw_pressed & PAD_RIGHT) {
                goto take;
            }
            if (SHIP_AMMO != 0) {
                goto skip;
            }
        }
    }
    pad = &g_controller_state;
    if (pad->raw_pressed & PAD_RIGHT) {
    take:
        skipped = vars->lock;
    }
    DROP_LOCK(vars);
skip:
    qcopy(camera_rot, fleet_camera_rot);
    found = (Moby *)select_fighter_jet_target_and_draw_contacts(jet, vars, fleet_camera_rot - 16, camera_rot,
                                                                0.19634955f, 0.19634955f, 255.0f, vars->lock, skipped);
    if ((found != vars->lock && vars->lock_timer >= 501) || SHIP_AMMO == 0) {
        DROP_LOCK(vars);
    }
    if (found != 0 &&
        (vars->lock == 0 ||
         (vars->lock->oclass != MOBY_CLASS_PRIORITY_LOCK_TARGET && found->oclass == MOBY_CLASS_PRIORITY_LOCK_TARGET)) &&
        SHIP_AMMO != 0) {
        vars->lock = found;
        time = l17_fighter_jet_lock_timer_reload;
        vars->lock_class = found->oclass;
        vars->lock_timer = time;
    }
    if (found != vars->lock) {
        vars->lost_frames = vars->lost_frames + 1;
        if (scale_ticks(60) < vars->lost_frames) {
            DROP_LOCK(vars);
        }
    } else {
        vars->lost_frames = 0;
    }
    lock = vars->lock;
    if (lock != 0 && vars->rocket_timer == 0) {
        if (lock->oclass != vars->lock_class || TARGET_IS_GONE(lock)) {
            vars->lock = 0;
            vars->lock_class = -1;
        }
    }
}

/* KEPT: the arguments in another order. */
extern void Effect_DrawFourQuadStar_f(float, float, float, float, unsigned char, unsigned char, unsigned char,
                                      unsigned char) __asm__("func_L17_002EBF08");

extern char fleet_hud_ammo_pip_shape[];
extern int fleet_hud_health_clut_backup[];
extern int fleet_jet_lock_anim_start SDATA(fleet_jet_lock_anim_start);
extern int fleet_jet_lock_anim_frames SDATA(fleet_jet_lock_anim_frames);
extern short fleet_hud_health_clut;

#define HUD_GREEN 0xFF20FF20
#define ROCKET_LEFT_COLOR 0x50008F00
#define ROCKET_USED_COLOR 0x20004F00
#define SHOWN_HEALTH_STEPS 251.0f

/* Draws the display (HUD) of the jet: the radar, the lock on a target, the rockets that are left, the sight, warnings,
   and the health. The health bar is a picture whose colours after the level of the health are black. */
void DrawFleetHud(Moby *moby) {
    FighterJetVars *vars = (FighterJetVars *)moby->pvars;
    char *screen;
    Hero *hero;
    Hero *hero_2;
    Hero *hero_4;
    Hero *hero_3;
    int screen_x;
    int screen_y;
    int texture;
    int i;
    unsigned char max_ammo;
    unsigned char alpha;
    int step;
    int x;
    int y;
    int sight_x;
    int sight_y;
    int green;
    int level;
    int low;
    int high;
    int color;
    float part;
    float size;
    float fade;
    float change;
    float size_of_change;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    DrawTexturedQuad(368, (screen = g_screen_extent, *(int *)(screen + 4)) - 144, 128, 128, 0, 0, 128, 128, RADAR_GREY,
                     GetEffectTex64(vars->first_texture + RADAR_TEXTURE));
    DrawTexturedQuad(368, *(int *)(screen + 4) - 144, 128, 128, 0, 0, 128, 128, RADAR_GREY,
                     GetEffectTex64(vars->first_texture + RADAR_TEXTURE + 1));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
    update_fighter_jet_target_lock(moby, vars);
    if (*(int *)&vars->lock != 0) {
        project_world_point_to_screen_pixels(&vars->lock->pos, &screen_x, &screen_y, 0);
        if (vars->lock_timer > fleet_jet_lock_anim_start) {
            part = IntToFloat(vars->lock_timer - fleet_jet_lock_anim_start);
            part = part / IntToFloat(fleet_jet_lock_anim_frames);
            fade = 2.0f * (1.0f - part);
            size = part * 5.0f + 1.0f;
            if (fade > 1.0f)
                fade = 1.0f;
            alpha = truncate_float_to_s32(fade * 96.0f);
            Effect_DrawFourQuadStar_f(IntToFloat(screen_x), IntToFloat(screen_y), size,
                                      normalize_angle(IntToFloat(fleet_frame_count) / 30.0f), 0, 255, 0, alpha);
            vars->rocket_target = 0;
        } else {
            green = 255;
            if ((vars->lock_timer / scale_ticks(20)) & 1)
                green = 0;
            Effect_DrawFourQuadStar_f(IntToFloat(screen_x), IntToFloat(screen_y), 1.0f, 0.0f, 255, green, 0, 96);
            vars->rocket_target = vars->lock;
        }
    }
    y = 64;
    x = 24;
    hero = &g_hero;
    max_ammo = hero->ship_ammo_max;
    for (i = 0; i < max_ammo; i++) {
        hero_2 = &g_hero;
        if (i < hero_2->ship_ammo) {
            append_scaled_screen_triangle_strip(fleet_hud_ammo_pip_shape, 25, x, y, 0xFFFFF3, ROCKET_LEFT_COLOR, 0.5f);
        } else {
            append_scaled_screen_triangle_strip(fleet_hud_ammo_pip_shape, 25, x, y, 0xFFFFF3, ROCKET_USED_COLOR, 0.5f);
        }
        max_ammo = hero_2->ship_ammo_max;
        if (i == max_ammo >> 1) {
            y = 46;
            x += 30;
        }
        y += 18;
    }
    sight_x = vars->sight_x;
    sight_y = vars->sight_y;
    texture = GetEffectTex(SIGHT_TEXTURE);
    append_rotated_sprite_quad(sight_x, sight_y, 40.0f, 40.0f, 0.0f, 63, 63, texture, 0xFFFFF3, HUD_GREEN, 0, 0, 0.5f,
                               0.5f);
    append_rotated_sprite_quad(sight_x, sight_y, 40.0f, 40.0f, 0.0f, 63, 63, GetEffectTex(SIGHT_TEXTURE + 1), 0xFFFFF3,
                               HUD_GREEN, 0, 0, 0.5f, 0.5f);
    append_rotated_sprite_quad(sight_x, sight_y, 10.0f, 10.0f, 0.0f, 31, 31, GetEffectTex(SIGHT_DOT_TEXTURE), 0xFFFFF3,
                               HUD_GREEN, 0, 0, 0.5f, 0.5f);
    hero_3 = &g_hero;
    if (hero_3->ship_hp < hero_3->ship_hp_max / 10.0f && (fleet_frame_count / 90) & 1) {
        FontPrintCenterSmall(256, 390, 0x80000080L, msg_string(TEXT_SHIP_NEEDS_REPAIR), 100);
    }
    if (moby->state == JET_MISSION_DONE) {
        FontPrintCenterSmall(256, 200, 0x80005080L, msg_string(TEXT_MISSION_COMPLETED), 100);
    }
    hero_4 = &g_hero;
    change = hero_4->ship_hp - vars->shown_health;
    change *= 0.2f;
    size_of_change = absolute_float(change);
    if (size_of_change > 1.0f)
        change /= size_of_change;
    vars->shown_health += change;
    level = truncate_float_to_s32(vars->shown_health * SHOWN_HEALTH_STEPS / hero_4->ship_hp_max) + 2;
    if (level > 253)
        level = 253;
    if (level < 2)
        level = 2;
    low = vars->bar_level <= level ? vars->bar_level : level;
    high = vars->bar_level < level ? level : vars->bar_level;
    for (step = low; step <= high; step++) {
        color = (step & 0xE7) | ((step & 0x10) >> 1) | ((step & 8) << 1);
        if (step < level) {
            (*(int **)&fleet_hud_health_clut)[color] = fleet_hud_health_clut_backup[color];
        } else {
            (*(int **)&fleet_hud_health_clut)[color] = 0x80000000;
        }
    }
    vars->bar_level = level;
}

/* ---- The jet of the hero: weapons and flight ---- */

/* Sounds of the jet */
enum JetSound { JET_SOUND_ENGINE = 0, JET_SOUND_BOOST = 1, JET_SOUND_ROCKET = 2, JET_SOUND_GUN = 3 };

/* Joints of the jet */
#define JET_GUN_JOINT 3 /* 2 of them */
#define JET_ROCKET_JOINT 7 /* 4 of them */

extern float fighter_jet_shot_speed SDATA(fighter_jet_shot_speed);
extern int l17_fighter_jet_projectile_cooldown_reload SDATA(l17_fighter_jet_projectile_cooldown_reload);
extern float fleet_frame_scale SDATA(fleet_frame_scale);

/* Fires the guns of the jet with L1 or Square, in turn from both sides, and works out where the sight is on the
   screen: 23 units ahead. */
void update_fighter_jet_aim_and_fire_projectile(Moby *moby, FighterJetVars *vars, float yaw, float pitch) {
    char step[16];
    char muzzle[16];
    char ahead[16];
    char sight[16];
    BuildSphericalOffset(step, fighter_jet_shot_speed * fleet_frame_scale, yaw, pitch);
    FastVecAdd(step, step, vars);
    if (fast_dec_timer(&vars->gun_timer) && (g_controller_state.raw_held & (PAD_L1 | PAD_SQUARE))) {
        Moby_PlaySound(JET_SOUND_GUN, 0, moby);
        vec_scale_to_length(ahead, step, 2.2f);
        moby_point_position(moby, JET_GUN_JOINT + (vars->gun & 1), muzzle);
        FastVecAdd(muzzle, muzzle, ahead);
        spawn_fighter_jet_missile(moby, step, muzzle, 200.0f, -1.0f);
        vars->gun_timer = l17_fighter_jet_projectile_cooldown_reload;
        vars->gun ^= 1;
    }
    vec_scale_to_length(step, step, 23.0f);
    FastVecAdd(sight, step, &moby->pos);
    project_world_point_to_screen_pixels(sight, &vars->sight_x, &vars->sight_y, 0);
}
extern float fighter_jet_rocket_speed SDATA(fighter_jet_rocket_speed);
extern int l17_fighter_jet_rocket_cooldown_reload SDATA(l17_fighter_jet_rocket_cooldown_reload);

/* Fires a rocket of the jet with R1 or Circle, in turn from four tubes. It follows the locked target. */
void try_fire_fighter_jet_rocket(Moby *moby, FighterJetVars *vars) {
    char start[16];
    char ahead[16];
    if (fast_dec_timer(&vars->rocket_timer) && (g_controller_state.raw_held & (PAD_R1 | PAD_CIRCLE))) {
        Hero *hero = &g_hero;
        if (hero->ship_ammo != 0) {
            char *rot = (char *)&moby->rot;
            float speed;
            int life;
            unsigned short tube = (vars->rocket_tube + 1) & 3;
            vars->rocket_tube = tube;
            moby_point_position(moby, tube + JET_ROCKET_JOINT, start);
            vec_scale_to_length(ahead, vars, 0.3f);
            FastVecAdd(start, start, ahead);
            speed = fighter_jet_rocket_speed * fleet_frame_scale;
            life = scale_ticks(300);
            if (spawn_fighter_jet_rocket(moby, start, speed, vars->rocket_target, rot, life)) {
                Moby_PlaySound(JET_SOUND_ROCKET, 0, moby);
                hero->ship_ammo -= 1;
                vars->rocket_timer = l17_fighter_jet_rocket_cooldown_reload;
            }
        }
    }
}
void adjust_fighter_jet_steering_for_flight_bounds(Moby *moby, float *steer_x, float *steer_y);

extern void DrawFleetHud();
extern float fleet_view_tan_half_fov[];
extern float fighter_jet_startup_speed_step_gp SDATA(fighter_jet_startup_speed_step_gp);
extern float fighter_jet_cruise_speed_step_gp SDATA(fighter_jet_cruise_speed_step_gp);
extern int l17_fighter_jet_startup_speed_ramp_count_limit SDATA(l17_fighter_jet_startup_speed_ramp_count_limit);
extern float fighter_jet_cruise_speed_gp SDATA(fighter_jet_cruise_speed_gp);
extern float fighter_jet_boost_speed_limit_gp SDATA(fighter_jet_boost_speed_limit_gp);
extern float fighter_jet_boost_speed_step_gp SDATA(fighter_jet_boost_speed_step_gp);
extern float fighter_jet_cruise_speed_return_factor_gp SDATA(fighter_jet_cruise_speed_return_factor_gp);
extern int l17_fighter_jet_steering_start_frame SDATA(l17_fighter_jet_steering_start_frame);
extern float fighter_jet_impact_yaw_response_scale_gp SDATA(fighter_jet_impact_yaw_response_scale_gp);
extern float fighter_jet_impact_pitch_response_scale_gp SDATA(fighter_jet_impact_pitch_response_scale_gp);
extern float fleet_jet_pitch_rate SDATA(fleet_jet_pitch_rate);
extern float fleet_jet_yaw_rate SDATA(fleet_jet_yaw_rate);
extern float fleet_jet_sharp_pitch_rate SDATA(fleet_jet_sharp_pitch_rate);
extern float fleet_jet_sharp_yaw_rate SDATA(fleet_jet_sharp_yaw_rate);
extern float fighter_jet_camera_base_offset_x_gp SDATA(fighter_jet_camera_base_offset_x_gp);
extern float fighter_jet_camera_base_offset_z_gp SDATA(fighter_jet_camera_base_offset_z_gp);
/* The US version has it at an address of its own that the tools cannot find. */
#if defined(VERSION_US)
extern float fleet_jet_near_cam_x SDATA(D_U_L17_0016203C);
#else
extern float fleet_jet_near_cam_x SDATA(fleet_jet_near_cam_x);
#endif
extern float fleet_jet_near_cam_z SDATA(fleet_jet_near_cam_z);
extern float fleet_jet_cam_roll_per_yaw_steer SDATA(fleet_jet_cam_roll_per_yaw_steer);
extern float fleet_jet_cam_roll_follow SDATA(fleet_jet_cam_roll_follow);
extern float fighter_jet_camera_pitch_bias_gp SDATA(fighter_jet_camera_pitch_bias_gp);
extern float fleet_jet_bounce_speed_scale SDATA(fleet_jet_bounce_speed_scale);
extern float fighter_jet_collision_damage_gp SDATA(fighter_jet_collision_damage_gp);
extern float fleet_jet_roll_per_yaw_steer SDATA(fleet_jet_roll_per_yaw_steer);
extern float fleet_jet_cam_y_per_yaw_steer SDATA(fleet_jet_cam_y_per_yaw_steer);
extern float fighter_jet_scale SDATA(fighter_jet_scale);
extern float fighter_jet_horizontal_steering_stiffness_gp SDATA(fighter_jet_horizontal_steering_stiffness_gp);
extern float fighter_jet_horizontal_steering_velocity_damping_gp
    SDATA(fighter_jet_horizontal_steering_velocity_damping_gp);
extern float fighter_jet_horizontal_steering_max_speed_gp SDATA(fighter_jet_horizontal_steering_max_speed_gp);
extern float fighter_jet_sharp_horizontal_steering_max_speed_gp
    SDATA(fighter_jet_sharp_horizontal_steering_max_speed_gp);
extern float fighter_jet_vertical_steering_stiffness_gp SDATA(fighter_jet_vertical_steering_stiffness_gp);
extern float fighter_jet_vertical_steering_velocity_damping_gp SDATA(fighter_jet_vertical_steering_velocity_damping_gp);
extern float fighter_jet_vertical_steering_max_speed_gp SDATA(fighter_jet_vertical_steering_max_speed_gp);
extern float fighter_jet_sharp_vertical_steering_max_speed_gp SDATA(fighter_jet_sharp_vertical_steering_max_speed_gp);
extern float fighter_jet_roll_stiffness_gp SDATA(fighter_jet_roll_stiffness_gp);
extern float fighter_jet_roll_velocity_damping_gp SDATA(fighter_jet_roll_velocity_damping_gp);
extern float fighter_jet_roll_max_speed_gp SDATA(fighter_jet_roll_max_speed_gp);
extern float fighter_jet_camera_roll_stiffness_gp SDATA(fighter_jet_camera_roll_stiffness_gp);
extern float fighter_jet_camera_roll_velocity_damping_gp SDATA(fighter_jet_camera_roll_velocity_damping_gp);
extern float fighter_jet_camera_roll_max_speed_gp SDATA(fighter_jet_camera_roll_max_speed_gp);
extern float fighter_jet_camera_pitch_stiffness_gp SDATA(fighter_jet_camera_pitch_stiffness_gp);
extern float fighter_jet_camera_pitch_velocity_damping_gp SDATA(fighter_jet_camera_pitch_velocity_damping_gp);
extern float fighter_jet_camera_pitch_max_speed_gp SDATA(fighter_jet_camera_pitch_max_speed_gp);
extern float fighter_jet_camera_yaw_stiffness_gp SDATA(fighter_jet_camera_yaw_stiffness_gp);
extern float fighter_jet_camera_yaw_velocity_damping_gp SDATA(fighter_jet_camera_yaw_velocity_damping_gp);
extern float fighter_jet_camera_yaw_max_speed_gp SDATA(fighter_jet_camera_yaw_max_speed_gp);
extern float fighter_jet_camera_offset_x_stiffness_gp SDATA(fighter_jet_camera_offset_x_stiffness_gp);
extern float fighter_jet_camera_offset_x_velocity_damping_gp SDATA(fighter_jet_camera_offset_x_velocity_damping_gp);
extern float fighter_jet_camera_offset_x_max_speed_gp SDATA(fighter_jet_camera_offset_x_max_speed_gp);
extern float fighter_jet_camera_offset_y_stiffness_gp SDATA(fighter_jet_camera_offset_y_stiffness_gp);
extern float fighter_jet_camera_offset_y_velocity_damping_gp SDATA(fighter_jet_camera_offset_y_velocity_damping_gp);
extern float fighter_jet_camera_offset_y_max_speed_gp SDATA(fighter_jet_camera_offset_y_max_speed_gp);
extern float fighter_jet_camera_offset_z_stiffness_gp SDATA(fighter_jet_camera_offset_z_stiffness_gp);
extern float fighter_jet_camera_offset_z_velocity_damping_gp SDATA(fighter_jet_camera_offset_z_velocity_damping_gp);
extern float fighter_jet_camera_offset_z_max_speed_gp SDATA(fighter_jet_camera_offset_z_max_speed_gp);
extern float fleet_jet_cam_x_per_pitch_steer SDATA(fleet_jet_cam_x_per_pitch_steer);
extern float fleet_jet_cam_z_per_pitch_steer SDATA(fleet_jet_cam_z_per_pitch_steer);
extern float fleet_jet_cam_x_per_speed SDATA(fleet_jet_cam_x_per_speed);
extern float fighter_jet_cruise_fov_gp SDATA(fighter_jet_cruise_fov_gp);
extern float fighter_jet_boost_fov_gp SDATA(fighter_jet_boost_fov_gp);
extern float fighter_jet_fov_stiffness_gp SDATA(fighter_jet_fov_stiffness_gp);
extern float fighter_jet_fov_velocity_damping_gp SDATA(fighter_jet_fov_velocity_damping_gp);
extern float fighter_jet_fov_max_speed_gp SDATA(fighter_jet_fov_max_speed_gp);
extern int l17_fighter_jet_collision_damage_cooldown_reload SDATA(l17_fighter_jet_collision_damage_cooldown_reload);
extern float fleet_jet_model_roll_per_yaw_steer SDATA(fleet_jet_model_roll_per_yaw_steer);
extern float fleet_jet_model_pitch_per_pitch_steer SDATA(fleet_jet_model_pitch_per_pitch_steer);
extern float fleet_jet_model_yaw_per_yaw_steer SDATA(fleet_jet_model_yaw_per_yaw_steer);
extern short l17_fighter_jet_collision_death_respawn_delay;
extern Vec4 fleet_jet_default_heading_target SDATA(fleet_jet_default_heading_target);

typedef float VecA[4] __attribute__((aligned(16)));

/* Stops a sound of the jet, if the jet still has it. `field` is where its row of voice_pool is kept. */
#define STOP_JET_SOUND(moby, field)                                 \
    number = field;                                                 \
    if (number != -1) {                                             \
        voice = VOICE(number);                                      \
        if (voice->owner == (moby) && voice->state != VOICE_FREE) { \
            Sound_StopSlot(number);                                 \
        }                                                           \
    }                                                               \
    field = -1

#define JET_MAX_PITCH DEG(80)
/* From this far from the middle of the level on the jet turns back to it, very little at first */
#define JET_TURN_BACK_FROM 50.0f
#define JET_TURN_BACK_SOFTNESS 5
#define JET_EXPLODES(moby, push) \
    spawn_explosion(moby, push, 0, 8.0f, 100.0f, 30, 10, 24, 16.0f, 8.0f, 9.0f, 1.0f, -1, 50.0f, 1, 1, -1, 0)

#define CLASS_402 402 /* no level has this class */
/* What does not stop the jet: things of the other levels with a flight */
#define JET_FLIES_THROUGH(oclass)                                                                       \
    ((oclass) == 0 || (oclass) == CLASS_402 || (oclass) == MOBY_CLASS_SHIP_CRATE_MISSILES ||            \
     (oclass) == MOBY_CLASS_SHIP_CRATE_PARACHUTE || (oclass) == MOBY_CLASS_STARFIGHTER_HOMING_ROCKET || \
     (oclass) == MOBY_CLASS_STARFIGHTER_MINE)

/* Flies the jet for a frame: its speed (Cross goes faster), the steering, the way back to the middle of the level,
   the camera behind it, what it hits, and its weapons. A crash into a moby costs health; one into the level itself
   or a turret destroys the jet. */
void fly_fighter_jet_l17(Moby *moby, FighterJetVars *vars) {
    float frame_scale = fleet_frame_scale;
    VecA old_pos;
    VecA push = {0.0f, 0.0f, g_frame_time * 8.0f * frame_scale, 0.0f};
    VecA step;
    VecA hit_way;
    VecA up = {0.0f, 0.0f, 1.0f, 0.0f};
    VecA camera_rot;
    VecA middle;
    VecA offset;
    float steer_x;
    float steer_y;
    float settle_x;
    float settle_y;
    float height;
    float radius;
    float dist;
    float height_off, height_off_2;
    float stick_x, stick_y;
    float half_fov, tangent;
    float boost;
    float pitch;
    float speed;
    PadState *pad;
    Hero *hero;
    VoicePoolRow *voice;
    CollisionHit *hit;
    int number;
    int hit_class;

    moby->flags &= ~MOBY_OWN_MATRIX;
    if (moby->command == JET_IS_FREE) {
        if (l17_fighter_jet_startup_speed_ramp_count_limit < vars->launch_frames) {
            pad = &g_controller_state;
            if (pad->raw_pressed & PAD_CROSS) {
                STOP_JET_SOUND(moby, vars->boost_sound);
                vars->boost_sound = Moby_PlaySound(JET_SOUND_BOOST, 4, moby);
            } else if (pad->raw_released & PAD_CROSS) {
                STOP_JET_SOUND(moby, vars->boost_sound);
            }
            pad = &g_controller_state;
            if (pad->raw_held & PAD_CROSS) {
                float faster = vars->speed + fighter_jet_boost_speed_step_gp * fleet_frame_scale;
                float max = fighter_jet_boost_speed_limit_gp * fleet_frame_scale;
                vars->speed = faster;
                if (max < faster) {
                    vars->speed = max;
                }
            } else {
                float cruise = fighter_jet_cruise_speed_gp * fleet_frame_scale;
                float gain = fighter_jet_cruise_speed_step_gp * fleet_frame_scale;
                float now = vars->speed;
                if (now < cruise - gain) {
                    vars->speed = now + gain;
                } else if (cruise < now) {
                    vars->speed = now + (cruise - now) * fighter_jet_cruise_speed_return_factor_gp;
                } else {
                    vars->speed = cruise;
                }
            }
        } else {
            vars->speed += fighter_jet_startup_speed_step_gp * frame_scale;
            vars->launch_frames += 1;
        }
    } else {
        vars->speed = 0.0001f;
    }

    if (l17_fighter_jet_steering_start_frame < vars->launch_frames) {
        hero = &g_hero;
        stick_x = hero->stick_x;
        stick_y = hero->stick_y;
        settle_x = fighter_jet_horizontal_steering_max_speed_gp;
        settle_y = fighter_jet_vertical_steering_max_speed_gp;
        steer_x = stick_x;
        steer_y = stick_y;
        if (pad_held & PAD_L3) {
            steer_x = stick_x / fleet_jet_yaw_rate * fleet_jet_sharp_yaw_rate;
            steer_y = stick_y / fleet_jet_pitch_rate * fleet_jet_sharp_pitch_rate;
            settle_x = fighter_jet_sharp_horizontal_steering_max_speed_gp;
            settle_y = fighter_jet_sharp_vertical_steering_max_speed_gp;
        }
        adjust_fighter_jet_steering_for_flight_bounds(moby, &steer_x, &steer_y);
        Spring(&vars->steer_x, steer_x, &vars->steer_x_velocity, fighter_jet_horizontal_steering_stiffness_gp,
               fighter_jet_horizontal_steering_velocity_damping_gp, settle_x);
        Spring(&vars->steer_y, steer_y, &vars->steer_y_velocity, fighter_jet_vertical_steering_stiffness_gp,
               fighter_jet_vertical_steering_velocity_damping_gp, settle_y);
        spring_angle((char *)&vars->rot[0], vars->steer_x * fleet_jet_roll_per_yaw_steer, (char *)&vars->roll_velocity,
                     0, fighter_jet_roll_stiffness_gp, fighter_jet_roll_velocity_damping_gp,
                     fighter_jet_roll_max_speed_gp);
        vars->rot[1] = FastSubRots(vars->rot[1], vars->steer_y * fleet_jet_pitch_rate);
        vars->rot[2] = FastSubRots(vars->rot[2], vars->steer_x * fleet_jet_yaw_rate);
        if (vars->rot[1] > JET_MAX_PITCH) {
            vars->rot[1] = JET_MAX_PITCH;
        } else if (vars->rot[1] < -JET_MAX_PITCH) {
            vars->rot[1] = -JET_MAX_PITCH;
        }
        if (moby->rot.y > JET_MAX_PITCH) {
            moby->rot.y = JET_MAX_PITCH;
        } else if (moby->rot.y < -JET_MAX_PITCH) {
            moby->rot.y = -JET_MAX_PITCH;
        }
    }

    height = 310.0f;
    radius = 500.0f;
    if (vars->middle_place != -1) {
        /* KEPT: the place of the cuboid is worked out in three ways. */
        int row = vars->middle_place << 7;
        char *places = fleet_cuboids;
        qcopy(middle, &((LevelCuboid *)places)[vars->middle_place].pos);
        height = FastVecLength(((LevelCuboid *)(places + row))->axis[2].f);
        FastVecAdd(offset, (vars->middle_place << 7) + fleet_cuboids,
                   (vars->middle_place << 7) + fleet_cuboids + sizeof(Vec4));
        radius = FastVecLength(offset);
    } else {
        qcopy(middle, &fleet_jet_default_heading_target);
    }

    /* the further from the middle, the more it turns back */
    dist = vec_distance_xy(&moby->pos, &fleet_jet_default_heading_target);
    vars->rot[2] =
        ease_between(1, JET_TURN_BACK_SOFTNESS, dist, vars->rot[2],
                     fast_atan2(middle[0] - moby->pos.x, middle[1] - moby->pos.y), JET_TURN_BACK_FROM, radius);
    moby->rot.z =
        ease_between(1, JET_TURN_BACK_SOFTNESS, dist, moby->rot.z,
                     fast_atan2(middle[0] - moby->pos.x, middle[1] - moby->pos.y), JET_TURN_BACK_FROM, radius);
    height_off = absolute_float(middle[2] - moby->pos.z);
    vars->rot[1] = ease_between(1, JET_TURN_BACK_SOFTNESS, height_off, vars->rot[1],
                                -fast_atan2(vec_distance_xy(&moby->pos, middle), middle[2] - moby->pos.z),
                                JET_TURN_BACK_FROM, height);
    height_off_2 = absolute_float(middle[2] - moby->pos.z);
    moby->rot.y = ease_between(1, JET_TURN_BACK_SOFTNESS, height_off_2, moby->rot.y,
                               -fast_atan2(vec_distance_xy(&moby->pos, middle), middle[2] - moby->pos.z),
                               JET_TURN_BACK_FROM, height);
    BuildSphericalOffset(step, vars->speed, vars->rot[2], -vars->rot[1]);
    vec_scale_to_length(&vars->way, step, 1.0f);
    qcopy(old_pos, &moby->pos);
    if (moby->command == JET_IS_FREE) {
        FastVecAdd(&moby->pos, &moby->pos, step);
    }
    {
        float cruise = fighter_jet_cruise_speed_gp;
        float faster = vars->speed - cruise;
        float range = fighter_jet_boost_speed_limit_gp - cruise;
        if (faster < 0.0f) {
            boost = 0.0f / range;
        } else {
            boost = faster / range;
        }
    }
    vars->boost = boost;
    {
        /* The two places of the camera, from the jet. The first one moves with the steering and the speed. */
        VecA views[2] = {{(fighter_jet_camera_base_offset_x_gp - vars->steer_y * fleet_jet_cam_x_per_pitch_steer -
                           boost * fleet_jet_cam_x_per_speed) *
                              fighter_jet_scale,
                          vars->steer_x * fleet_jet_cam_y_per_yaw_steer * fighter_jet_scale,
                          (fighter_jet_camera_base_offset_z_gp + vars->steer_y * fleet_jet_cam_z_per_pitch_steer) *
                              fighter_jet_scale},
                         {fleet_jet_near_cam_x * fighter_jet_scale, 0.0f, fleet_jet_near_cam_z * fighter_jet_scale}};
        float basis[12];
        VecA camera_pos;
        VecA goal_rot;
        Spring(&vars->camera_offset[0], views[vars->view][0], &vars->camera_offset_velocity[0],
               fighter_jet_camera_offset_x_stiffness_gp, fighter_jet_camera_offset_x_velocity_damping_gp,
               fighter_jet_camera_offset_x_max_speed_gp);
        Spring(&vars->camera_offset[1], views[vars->view][1], &vars->camera_offset_velocity[1],
               fighter_jet_camera_offset_y_stiffness_gp, fighter_jet_camera_offset_y_velocity_damping_gp,
               fighter_jet_camera_offset_y_max_speed_gp);
        Spring(&vars->camera_offset[2], views[vars->view][2], &vars->camera_offset_velocity[2],
               fighter_jet_camera_offset_z_stiffness_gp, fighter_jet_camera_offset_z_velocity_damping_gp,
               fighter_jet_camera_offset_z_max_speed_gp);
        offset[0] = vars->camera_offset[0];
        offset[1] = vars->camera_offset[1];
        offset[2] = vars->camera_offset[2];
        offset[3] = 0.0f;
        euler_rotation_basis(basis, (char *)&vars->rot[0]);
        transform_vector_by_basis(middle, offset, basis);
        FastVecAdd(camera_pos, &moby->pos, middle);
        set_camera_position(camera_pos);
        goal_rot[0] =
            FastAddRots(vars->rot[0] * fleet_jet_cam_roll_follow, vars->steer_x * fleet_jet_cam_roll_per_yaw_steer);
        goal_rot[1] = FastSubRots(FastAddRots(vars->rot[1], fighter_jet_camera_pitch_bias_gp),
                                  vars->steer_y * fleet_jet_pitch_rate);
        goal_rot[2] = vars->rot[2];
        spring_angle((char *)&vars->camera_rot[0], goal_rot[0], (char *)&vars->camera_rot_velocity[0], 0,
                     fighter_jet_camera_roll_stiffness_gp, fighter_jet_camera_roll_velocity_damping_gp,
                     fighter_jet_camera_roll_max_speed_gp);
        spring_angle((char *)&vars->camera_rot[1], goal_rot[1], (char *)&vars->camera_rot_velocity[1], 0,
                     fighter_jet_camera_pitch_stiffness_gp, fighter_jet_camera_pitch_velocity_damping_gp,
                     fighter_jet_camera_pitch_max_speed_gp);
        spring_angle((char *)&vars->camera_rot[2], goal_rot[2], (char *)&vars->camera_rot_velocity[2], 0,
                     fighter_jet_camera_yaw_stiffness_gp, fighter_jet_camera_yaw_velocity_damping_gp,
                     fighter_jet_camera_yaw_max_speed_gp);
    }
    camera_rot[0] = vars->camera_rot[0];
    camera_rot[2] = vars->camera_rot[2];
    camera_rot[1] = vars->camera_rot[1];
    set_camera_rotation(camera_rot);
    Spring(&vars->fov, fighter_jet_cruise_fov_gp + (fighter_jet_boost_fov_gp - fighter_jet_cruise_fov_gp) * boost,
           &vars->fov_velocity, fighter_jet_fov_stiffness_gp, fighter_jet_fov_velocity_damping_gp,
           fighter_jet_fov_max_speed_gp);
    half_fov = vars->fov * 0.5f;
    tangent = FastSin(half_fov) / FastCos(half_fov);
    fleet_view_tan_half_fov[0] = tangent;
    UpdateViewContext();
    moby->rot.x = FastAddRots(vars->rot[0], vars->steer_x * fleet_jet_model_roll_per_yaw_steer);
    moby->rot.y = FastAddRots(vars->rot[1], -vars->steer_y * fleet_jet_model_pitch_per_pitch_steer);
    moby->rot.z = FastAddRots(vars->rot[2], -vars->steer_x * fleet_jet_model_yaw_per_yaw_steer);
    if (coll_sphere(&moby->pos, 1.2f, 0, moby)) {
        hit = (CollisionHit *)fleet_coll_hit;
        if (hit->moby == 0 || (hit_class = ((Moby *)hit->moby)->oclass, !JET_FLIES_THROUGH(hit_class))) {
            qcopy(&moby->pos, hit->pushed.f);
            reflect_vector(step, step, hit->normal.f);
            vars->rot[2] = FastAddRots(vars->rot[2], FastSubRots(fast_atan2(step[0], step[1]), vars->rot[2]) *
                                                         fighter_jet_impact_yaw_response_scale_gp);
            pitch = FastAddRots(vars->rot[1], FastSubRots(-fast_atan2(vector_length_xy(step), step[2]), vars->rot[1]) *
                                                  fighter_jet_impact_pitch_response_scale_gp);
            speed = vars->speed * fleet_jet_bounce_speed_scale;
            vars->rot[1] = pitch;
            vars->speed = speed;
            if (hit->moby != 0 && ((Moby *)hit->moby)->oclass != MOBY_CLASS_DREKS_FLEET_TURRET) {
                if (vars->crash_timer == 0) {
                    hero = &g_hero;
                    hero->ship_hp = hero->ship_hp - fighter_jet_collision_damage_gp;
                    if (hero->ship_hp < 0.0f) {
                        FastVecSub(hit_way, hit->corner_0.f, hit->corner_1.f);
                        vec_scale_to_length(hit_way, hit_way, 1.0f);
                        reflect_vector(push, step, hit->normal.f);
                        vec_scale_to_length(push, push, g_frame_time + g_frame_time);
                        vec_scale_to_length(up, hit->normal.f, 1.0f);
                        JET_EXPLODES(moby, push);
                        moby->state = JET_DESTROYED;
                    }
                    vars->crash_timer = l17_fighter_jet_collision_damage_cooldown_reload;
                }
            } else {
                *(int *)&g_hero.ship_hp = 0;
                JET_EXPLODES(moby, push);
                vars->respawn_timer = l17_fighter_jet_collision_death_respawn_delay;
                moby->state = JET_DESTROYED;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
        }
    }
    AddDrawCallback(DrawFleetHud, moby);
    try_fire_fighter_jet_rocket(moby, vars);
    update_fighter_jet_aim_and_fire_projectile(moby, vars, FastAddRots(vars->camera_rot[2], -vars->steer_x / 7.0f),
                                               -FastAddRots(vars->camera_rot[1], -(vars->steer_y / 7.0f) - 0.1f));
}

extern char l17_camera[];
extern unsigned char saved_mission_state[][16] NOT_SDA;
extern char *fleet_effect_texture_data_base MACRO_ADDR;
extern char voice_pool[];
extern char hero_pos[];
extern float fleet_fade_level MACRO_ADDR;
extern int fleet_occl_fallback_mode MACRO_ADDR; /* enum OcclFallback: occl_fallback_mode of the level */
extern char fleet_jet_err_no_jet_point[];
extern char fleet_jet_err_no_exit_point[];
/* Seven of the level's tuning floats are read below as the scalar variables they are in retail: a
 * typed read lets the scheduler and CSE treat them as retail's compile did (a store through a struct
 * pointer does not disturb them), which a cast read through `extern short` cannot (SDATA, common.h). */
extern float fleet_jet_hit_deflect_per_damage SDATA(fleet_jet_hit_deflect_per_damage);
extern float fleet_jet_max_health SDATA(fleet_jet_max_health);
extern int fleet_hud_health_clut_saved SDATA(fleet_hud_health_clut_saved);
extern float fleet_jet_board_radius SDATA(fleet_jet_board_radius);
extern float fleet_jet_ground_shadow_size SDATA(fleet_jet_ground_shadow_size);
extern unsigned char fleet_jet_max_ammo;
extern unsigned char fleet_jet_start_ammo;
extern float fleet_jet_start_health SDATA(fleet_jet_start_health);
extern float fleet_jet_launch_speed SDATA(fleet_jet_launch_speed);
extern int fleet_jet_exit_fade_delay SDATA(fleet_jet_exit_fade_delay);
extern LevelTextureRow fleet_effect_textures[];

/* STOP_JET_SOUND without a variable for the number */
#define STOP_JET_SOUND_HERE(moby, field)                          \
    if (field != -1) {                                            \
        VoicePoolRow *voice = VOICE(field);                       \
        if (voice->owner == moby && voice->state != VOICE_FREE) { \
            Sound_StopSlot(field);                                \
        }                                                         \
    }                                                             \
    field = -1

#define HIT_HURTS_JET (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_HURTS_HERO) /* a mask for MobyGetHitMessage */
#define HELP_SLOT_FLIGHT 6 /* kept empty during the flight */
#define HELP_SLOT_GET_IN 7
#define JET_FADE_SPEED 4.0f /* of the picture, per second */
/* It never gets closer to the edges of the map of the level */
#define JET_MIN_POS 15.0f
#define JET_MAX_POS 1008.0f

/* Update of the fighter jet. With Triangle the hero gets in, and the jet starts outside in front of the turrets.
   When all of them are gone the mission is done and both stand on the deck again; when the jet is destroyed the
   hero comes back at the last checkpoint and it waits as before. */
void fleet_fighter_jet_update(Moby *moby) {
    FighterJetVars *vars;
    HitMessage *message;
    float way[4];
    int state;
    int state_now;

    if (moby != 0) {
        vars = (FighterJetVars *)moby->pvars;
        fast_dec_timer(&vars->crash_timer);
        state = moby->state;
        /* Hits: they take health and push it off its way. The last one ends the flight. */
        if (state != JET_DESTROYED && state != JET_WAITS && state != JET_FADES_OUT) {
            message = (HitMessage *)MobyGetHitMessage(moby, HIT_HURTS_JET, 0);
            if (message != 0 && moby->state == JET_FLIES) {
                Hero *hero = &g_hero;
                if (message->damage < hero->ship_hp) {
                    hero->ship_hp = hero->ship_hp - message->damage;
                    if (message->has_push & 1) {
                        char *push;
                        CameraSystem *camera = (CameraSystem *)l17_camera;
                        float turn;
                        camera->shake[0].amplitude = 1.0f;
                        push = (char *)&message->push;
                        camera->shake[0].frames = scale_ticks(4);
                        turn = message->damage * fleet_jet_hit_deflect_per_damage;
                        BuildSphericalOffset(way, vars->speed, vars->rot[2], -vars->rot[1]);
                        clamp_vec_length(push, push, g_frame_time * 3.0f);
                        FastVecAdd(&moby->pos, &moby->pos, push);
                        reflect_vector(way, way, push);
                        vars->rot[2] = FastAddRots(vars->rot[2], FastSubRots(fast_atan2(way[0], way[1]), vars->rot[2]) *
                                                                     fighter_jet_impact_yaw_response_scale_gp * turn);
                        vars->rot[1] = FastAddRots(
                            vars->rot[1], FastSubRots(fast_atan2(vector_length_xy(way), way[2]), vars->rot[1]) *
                                              fighter_jet_impact_pitch_response_scale_gp * turn);
                    }
                } else {
                    CameraSystem *camera;
                    BuildSphericalOffset(way, vars->speed, vars->rot[2], -vars->rot[1]);
                    camera = (CameraSystem *)l17_camera;
                    camera->shake[0].amplitude = 0.2f;
                    camera->shake[0].frames = scale_ticks(5);
                    hero->ship_hp = 0.0f;
                    moby->state = JET_DESTROYED;
                    vars->respawn_timer = scale_ticks(30);
                    hero->motion.pos.f[2] = hero->motion.pos.f[2] + 0.2f;
                    hero->moby->collision_disable = 0;
                    l17_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                    hero->ship_moby = 0;
                    hero->ship_oclass = -1;
                    spawn_explosion(moby, way, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1, -1,
                                    0);
                    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                }
            }
        }
        moby->hit_slot = MOBY_NO_HIT;
        {
            Hero *hero = &g_hero;
            if (hero->ship_moby == moby) {
                hero->ship_hp_percent = (int)(hero->ship_hp / fleet_jet_max_health * 200.0f);
            }
        }
        switch (moby->state) {
            /* Once, and again after it was destroyed: its values and the place where it stands. With the mission
               done it is gone. */
            case JET_STARTS:
                moby->state = JET_WAITS;
                vars->view = 0;
                moby->scale = moby->pclass->scale;
                vars->camera_rot[0] = vars->rot[0];
                vars->camera_rot[1] = vars->rot[1];
                {
                    float fov = fast_atan2(1.0f, fleet_view_tan_half_fov[0]);
                    fov = fov + fov;
                    vars->fov_velocity = 0.0f;
                    vars->start_fov = fov;
                    vars->fov = fov;
                }
                qcopy(vars->rot, &moby->rot);
                qcopy(vars->start_rot, &moby->rot);
                qcopy(vars->start_pos, &moby->pos);
                {
                    /* the colours of the health bar, which is the first picture of the radar */
                    int texture = vars->first_texture + RADAR_TEXTURE;
                    *(char **)&fleet_hud_health_clut =
                        fleet_effect_texture_data_base + (u16)(fleet_effect_textures + texture)->palette_block * 16;
                }
                if (fleet_hud_health_clut_saved == 0) {
                    *(Palette *)fleet_hud_health_clut_backup = **(Palette **)&fleet_hud_health_clut;
                }
                fleet_hud_health_clut_saved = 1;
                vars->end_timer = 1;
                vars->targets_left = 1;
                if (moby->mission != MISSION_NONE &&
                    saved_mission_state[g_current_level_index][moby->mission] == MISSION_DONE) {
                    moby->state = JET_GONE;
                }
                if (vars->group > 0) {
                    set_group_updated_drawn_solid(vars->group, 0, 0, 0);
                }
                set_class_mobys_flags_and_collision(MOBY_CLASS_CHECKPOINT, 1, 1, -1);
                vars->unk_124 = -1;
                break;
            /* The hero gets in with Triangle when they are near. */
            case JET_WAITS: {
                Hero *hero = &g_hero;
                int gets_in = 0;
                if (moby_bounds_distance(moby, hero->moby) < fleet_jet_board_radius) {
                    int hero_state = hero->state.current;
                    if (
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                        /* later versions: not from another ride, with the Visibomb or in a disguise */
                        hero_state != HERO_STATE_RIDE && hero_state != HERO_STATE_VISIBOMB &&
                        hero->vehicle_mode == HERO_AS_RATCHET &&
#endif
                        try_set_help_message(HELP_SLOT_GET_IN, TEXT_ASK_ENTER_SHIP) != 0) {
                        int pressed = *(int *)pad0_pressed & PAD_TRIANGLE;
                        gets_in = pressed != 0;
                    }
                }
                if (gets_in) {
                    remove_help_message_for_selector(HELP_SLOT_GET_IN);
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
                    l17_HeroEnterMoveState(HERO_STATE_RIDE, 1);
#endif
                    moby->state = JET_FADES_OUT;
                    vars->unk_124 = -1;
                } else if (vars->fade != 0.0f) {
                    ApproachValue(&vars->fade, 0.0f, g_frame_time * JET_FADE_SPEED);
                    fleet_fade_level = vars->fade;
                }
                add_ground_shadow((unsigned char *)moby, fleet_jet_ground_shadow_size * fighter_jet_scale);
                break;
            }
            /* The picture gets dark. Then the hero, the jet and the camera are at the start, and the values of the
               flight are set. */
            case JET_FADES_OUT: {
                float fade;
                ApproachValue(&vars->fade, 1.0f, g_frame_time * JET_FADE_SPEED);
                fade = vars->fade;
                fleet_fade_level = fade;
                if (fade == 1.0f) {
                    Hero *hero = &g_hero;
                    hero->ship_moby = moby;
                    hero->ship_oclass = moby->oclass;
                    hero->ship_ammo = fleet_jet_start_ammo;
                    hero->unk_160E = 1;
                    hero->ship_ammo_max = fleet_jet_max_ammo;
                    hero->unk_15F8 = fleet_jet_max_ammo;
                    hero->ship_hp = fleet_jet_start_health;
                    vars->shown_health = 0.0f;
                    vars->bar_level = 255;
                    hero->ship_hp_max = fleet_jet_max_health;
                    hero->unk_1604 = 100.0f;
                    hero->unk_15F9 = 3;
                    hero->unk_15FA = 3;
                    hero->unk_15FB = 3;
                    hero->ship_flags = 0;
                    request_music_track(2, 4);
                    if (vars->start_place != -1) {
                        char *place = fleet_cuboids + vars->start_place * 128;
                        place_hero(&((LevelCuboid *)place)->pos, &((LevelCuboid *)place)->rot, HERO_STATE_RIDE, 1);
                        {
                            int number = vars->start_place;
                            char *places = fleet_cuboids;
                            qcopy(&moby->pos, &((LevelCuboid *)places)[number].pos);
                            qcopy(&moby->rot, &((LevelCuboid *)places)[number].rot);
                        }
                    }
                    force_help_message(HELP_SLOT_FLIGHT, 0);
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
                    l17_HeroEnterMoveState(HERO_STATE_RIDE, 1);
#endif
                    pose_camera_start(&moby->pos, &moby->rot, 1, 0, 0);
                    vars->speed = fleet_jet_launch_speed;
                    vars->launch_frames = 0;
                    vars->steer_x = 0.0f;
                    vars->steer_y = 0.0f;
                    vars->rocket_timer = 0;
                    vars->gun_timer = 0;
                    moby->draw_dist = 255;
                    moby->update_dist = 255;
                    vars->rot[2] = moby->rot.z;
                    vars->camera_rot[2] = vars->rot[2];
                    vars->camera_offset[0] = fighter_jet_camera_base_offset_x_gp * fighter_jet_scale;
                    vars->camera_offset[2] = fighter_jet_camera_base_offset_z_gp * fighter_jet_scale;
                    vars->camera_offset[1] = 0.0f;
                    hero->moby->collision_disable = -1;
                    BuildSphericalOffset(&vars->step, fleet_jet_launch_speed, vars->rot[2], -vars->rot[1]);
                    if (vars->group > 0) {
                        set_group_updated_drawn_solid(vars->group, 1, 1, 1);
                    }
                    set_class_mobys_flags_and_collision(MOBY_CLASS_CHECKPOINT, 0, 0, -1);
                    moby->pos.z = moby->pos.z + 3.0f;
                    moby->scale = moby->pclass->scale * fighter_jet_scale;
                    hero->hide_hero = 1;
                    if (vars->engine_sound == -1) {
                        vars->engine_sound = Moby_PlaySound(JET_SOUND_ENGINE, 4, moby);
                    }
                    jet_camera_mode();
                    fleet_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                    fly_fighter_jet_l17(moby, vars);
                    moby->state = JET_FLIES;
                }
                break;
            }
            /* Flies until no target is left, or the hero gets out through the menu. */
            case JET_FLIES: {
                VoicePoolRow *voice;
                force_help_message(HELP_SLOT_FLIGHT, 0);
                fleet_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                voice = VOICE(vars->engine_sound);
                if (voice->owner != moby || voice->state == VOICE_FREE) {
                    vars->engine_sound = -1;
                    vars->engine_sound = Moby_PlaySound(JET_SOUND_ENGINE, 4, moby);
                }
                fly_fighter_jet_l17(moby, vars);
                if (vars->targets_left <= 0) {
                    vars->end_timer = fleet_jet_exit_fade_delay;
                    moby->state = JET_MISSION_DONE;
                }
                if (vars->fade != 0.0f) {
                    ApproachValue(&vars->fade, 0.0f, g_frame_time * JET_FADE_SPEED);
                    fleet_fade_level = vars->fade;
                }
                {
                    Hero *hero = &g_hero;
                    if (hero->ship_flags & SHIP_IS_LEFT) {
                        moby->state = JET_IS_LEFT;
                    }
                }
                break;
            }
            /* Back to where it stood, and the hero beside it. */
            case JET_IS_LEFT: {
                Hero *hero = &g_hero;
                char *place;
                hero->hide_hero = 0;
                hero->moby->collision_disable = 0;
                l17_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                pose_camera_end(0);
                set_hud_element_flags(hero->ship_hud_element, 0);
                qcopy(&moby->pos, vars->start_pos);
                qcopy(&moby->rot, vars->start_rot);
                moby->scale = moby->pclass->scale;
                refresh_moby_spatial_bounds_from_basis(moby);
                place = fleet_cuboids + vars->exit_place * 128;
                place_hero(place + 48, place + 112, HERO_STATE_IDLE, 1);
                request_music_track(0, 5);
                STOP_JET_SOUND_HERE(moby, vars->engine_sound);
                STOP_JET_SOUND_HERE(moby, vars->boost_sound);
                moby->state = JET_WAITS;
                vars->fade = 0.99f;
                fleet_fade_level = 0.99f;
                break;
            }
            /* A short time later it counts as a death, and the jet starts again. */
            case JET_DESTROYED:
                force_help_message(HELP_SLOT_FLIGHT, 0);
                fleet_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                if (FastDecTimer(&vars->respawn_timer) != 0) {
                    clear_jet_camera_mode_latch();
                    {
                        Hero *hero = &g_hero;
                        hero->moby->collision_disable = 0;
                    }
                    count_hero_death();
                    pose_camera_end(0);
                    request_music_track(0, 5);
                    qcopy(&moby->pos, vars->start_pos);
                    qcopy(&moby->rot, vars->start_rot);
                    refresh_moby_spatial_bounds_from_basis(moby);
                    STOP_JET_SOUND_HERE(moby, vars->engine_sound);
                    STOP_JET_SOUND_HERE(moby, vars->boost_sound);
                    moby->state = JET_STARTS;
                }
                break;
            /* Flies on for a while, then the picture gets dark. Both are on the deck again and the checkpoint is
               here. */
            case JET_MISSION_DONE:
                force_help_message(HELP_SLOT_FLIGHT, 0);
                fleet_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                fly_fighter_jet_l17(moby, vars);
                if (fast_dec_timer(&vars->end_timer) != 0) {
                    ApproachValue(&vars->fade, 1.0f, g_frame_time * JET_FADE_SPEED);
                    fleet_fade_level = vars->fade;
                }
                if (vars->fade >= 1.0f) {
                    Hero *hero = &g_hero;
                    int number;
                    hero->hide_hero = 0;
                    hero->moby->collision_disable = 0;
                    l17_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                    pose_camera_end(0);
                    request_music_track(0, 5);
                    number = vars->end_place;
                    if (number == -1) {
                        STUB_printf(fleet_jet_err_no_jet_point);
                        qcopy(&moby->pos, vars->start_pos);
                        qcopy(&moby->rot, vars->start_rot);
                    } else {
                        char *places = fleet_cuboids;
                        qcopy(&moby->pos, &((LevelCuboid *)places)[number].pos);
                        qcopy(&moby->rot, &((LevelCuboid *)places)[number].rot);
                        moby->pos.z = moby->pos.z + 0.57318f;
                    }
                    moby->scale = moby->pclass->scale;
                    refresh_moby_spatial_bounds_from_basis(moby);
                    if (vars->exit_place == -1) {
                        STUB_printf(fleet_jet_err_no_exit_point);
                    } else {
                        char *place;
                        if (vars->group > 0) {
                            set_group_updated_drawn_solid(vars->group, 0, 0, 0);
                        }
                        set_class_mobys_flags_and_collision(MOBY_CLASS_CHECKPOINT, 1, 1, -1);
                        place = fleet_cuboids + vars->exit_place * 128;
                        place_hero(place + 48, place + 112, HERO_STATE_IDLE, 1);
                    }
                    if (moby->mission != MISSION_NONE) {
                        mission_set_done(moby->mission);
                    }
                    STOP_JET_SOUND_HERE(moby, vars->engine_sound);
                    STOP_JET_SOUND_HERE(moby, vars->boost_sound);
                    set_checkpoint(hero_pos, hero_pos + 16);
                    moby->state = JET_GONE;
                }
                break;
            /* The picture gets light again, then the jet is deleted. */
            case JET_GONE:
                if (vars->fade == 0.0f) {
                    DeleteMoby(moby);
                    return;
                }
                ApproachValue(&vars->fade, 0.0f, g_frame_time * JET_FADE_SPEED);
                fleet_fade_level = vars->fade;
                break;
            case JET_STATE_3:
            case JET_STATE_6:
            case JET_STATE_10:
                break;
        }
        if (moby->pos.x < JET_MIN_POS)
            moby->pos.x = JET_MIN_POS;
        if (moby->pos.x > JET_MAX_POS)
            moby->pos.x = JET_MAX_POS;
        if (moby->pos.y < JET_MIN_POS)
            moby->pos.y = JET_MIN_POS;
        if (moby->pos.y > JET_MAX_POS)
            moby->pos.y = JET_MAX_POS;
        if (moby->pos.z < JET_MIN_POS)
            moby->pos.z = JET_MIN_POS;
        if (moby->pos.z > JET_MAX_POS)
            moby->pos.z = JET_MAX_POS;
        state_now = moby->state;
        /* The hero is where the jet is, so all that looks for them finds it. */
        if (state_now == JET_FLIES) {
            qcopy(hero_pos, &moby->pos);
            qcopy(hero_pos + 16, vars->rot);
        }
        if (state_now >= JET_STATE_3 && state_now <= JET_FLIES) {
            emit_jet_flames(moby, vars);
        }
    }
}
extern char *fleet_cuboids MACRO_ADDR;
/* KEPT: as another type here. */
extern char (*fleet_camera_points_t)[128] __asm__("D_L17_0016016C") MACRO_ADDR;

#define JET_EDGE 10.0f /* how far from the edge the jet starts to be steered back */
#define ALMOST_PI 3.14159f

/* Turns the steering of the jet back where it would leave its cuboid within a second: sideways at the round edge,
   up or down at the top and the bottom. */
void adjust_fighter_jet_steering_for_flight_bounds(Moby *moby, float *steer_x, float *steer_y) {
    FighterJetVars *vars = (FighterJetVars *)moby->pvars;
    float ahead[4];
    float ahead_z, dist, radius, half_height, middle_z, way_back, top, bottom, part, side;
    Hero *hero;
    FastVecScale(ahead, &vars->way, vars->speed * (float)scale_ticks(60));
    FastVecAdd(ahead, ahead, &moby->pos);
    ahead_z = ahead[2];
    FastVecSub(ahead, ahead, (vars->bounds << 7) + fleet_cuboids + 48 /* its middle */);
    dist = vector_length_xy(ahead);
    radius = vector_length_xy((vars->bounds << 7) + fleet_cuboids);
    half_height = ((LevelCuboid *)fleet_camera_points_t[vars->bounds])->axis[2].f[2];
    middle_z = ((LevelCuboid *)fleet_camera_points_t[vars->bounds])->pos.f[2];
    top = half_height + middle_z;
    bottom = -half_height + middle_z;
    way_back = FastAddRots(fast_atan2(ahead[0], ahead[1]), ALMOST_PI);
    if (radius - JET_EDGE < dist) {
        part = (dist - radius + JET_EDGE) / JET_EDGE;
        side = FastSubRots(way_back, vars->rot[2]);
        if (part > 1.0f)
            part = 1.0f;
        else if (part < 0.0f)
            part = 0.0f;
        if (side > 0.0f) {
            *steer_x = (-1.0f - *steer_x) * part + *steer_x;
        } else {
            *steer_x = (1.0f - *steer_x) * part + *steer_x;
        }
        hero = &g_hero;
        hero->ship_flags |= SHIP_IS_STEERED;
    }
    if (top - JET_EDGE < ahead_z) {
        float q, w;
        q = (ahead_z - top + JET_EDGE) / JET_EDGE;
        w = (DEG(30) - vars->rot[1]) / DEG(30);
        if (q > 1.0f)
            q = 1.0f;
        else if (q < 0.0f)
            q = 0.0f;
        if (w > 1.0f)
            w = 1.0f;
        else if (w < 0.0f)
            w = 0.0f;
        q = q * w;
        *steer_y = (-1.0f - *steer_y) * q + *steer_y;
        {
            Hero *p = &g_hero;
            p->ship_flags |= SHIP_IS_STEERED;
        }
    } else if (ahead_z < bottom + JET_EDGE) {
        float q, w;
        q = (bottom - ahead_z + JET_EDGE) / JET_EDGE;
        w = (vars->rot[1] + DEG(30)) / DEG(30);
        if (q > 1.0f)
            q = 1.0f;
        else if (q < 0.0f)
            q = 0.0f;
        if (w > 1.0f)
            w = 1.0f;
        else if (w < 0.0f)
            w = 0.0f;
        q = q * w;
        *steer_y = (1.0f - *steer_y) * q + *steer_y;
        {
            Hero *p = &g_hero;
            p->ship_flags |= SHIP_IS_STEERED;
        }
    }
}

/* ---- Lifts for the Magneboots ---- */

/* A lift for the Magneboots: it turns over on its way, so the hero gets out on a ceiling. The level gives the heights
   and the path. */
typedef struct MagnetElevatorVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
    f32 top; /* 0x60 */
    f32 bottom; /* 0x64 */
    f32 speed; /* 0x68 */
    s32 sound; /* 0x6C row of voice_pool, -1 none */
    f32 blend; /* 0x70 of the camera, 0 to 1 */
    f32 blend_velocity; /* 0x74 */
    f32 glow_phase; /* 0x78 */
    s32 no_turn; /* 0x7C not 0: it stays upright, and only works with the Magneboots on */
    s32 path_index; /* 0x80 the path that holds the hero on it */
} MagnetElevatorVars;

/* Moby.state */
enum MagnetElevatorState {
    LIFT_STARTS = 0,
    LIFT_TURNS_CAMERA = 1, /* then goes to the state in Moby.command; nothing here sets it */
    LIFT_CARRIES_UP = 2, /* with the hero, or called by them */
    LIFT_CARRIES_DOWN = 3,
    LIFT_RISES = 4, /* empty */
    LIFT_SINKS = 5,
    LIFT_WAITS_AT_TOP = 6,
    LIFT_WAITS_AT_BOTTOM = 7,
    LIFT_ARRIVED_AT_TOP = 8, /* until the hero gets off */
    LIFT_ARRIVED_AT_BOTTOM = 9
};

/* Moby.command of the lift: while it takes the camera, the state that comes next; then one of these. */
#define LIFT_WITHOUT_HERO 0
#define LIFT_WITH_HERO 1

#define LIFT_PATH_POINTS 11
#define LIFT_CALL_DIST 32.0f
#define LIFT_MOVES_COLOR 0x80808040

/* Hero from motion.pos on */
typedef struct HeroGround {
    f32 pos[4]; /* 0x000 */
    u8 pad_10[584];
    f32 ground_z; /* 0x258 */
} HeroGround;

extern void build_magnet_elevator_camera_pose(Moby *moby, float *pos, float *rot);
extern void rebuild_magnet_elevator_world_path(Moby *moby);

/* Update of a lift for the Magneboots. It leaves when the hero stands on its middle, comes when they are near at the
   other end, and turns over on the way, unless the level says no_turn. Its light pulses while it waits. */
void magnet_elevator_update(Moby *moby) {
    MagnetElevatorVars *vars = (MagnetElevatorVars *)moby->pvars;
    float step[4];
    float old_rot[4];
    float way[4];
    float camera_pos[4];
    float camera_rot[4];

    FastVecScale(step, &moby->pos, -1.0f);
    qcopy(old_rot, &moby->rot);
    if (vars->no_turn == 0) {
        float down = 1.0f - (moby->pos.z - vars->bottom) / (vars->top - vars->bottom);
        if (down > 1.0f) {
            down = 1.0f;
        } else if (down < 0.0f) {
            down = 0.0f;
        }
        moby->rot.y = down * DEG(180);
        moby->rot.y = normalize_angle(down * DEG(180));
    }
    switch (moby->state) {
        case LIFT_STARTS:
            vars->glow_phase = random_angle_radians();
            vars->sound = -1;
            if (vars->path_index == -1 || ((LevelPath **)fleet_paths)[vars->path_index]->count != LIFT_PATH_POINTS) {
                DeleteMoby(moby);
                return;
            }
            moby->state = LIFT_WAITS_AT_TOP;
            break;
        case LIFT_TURNS_CAMERA: {
            float old_blend = vars->blend;
            ApproachWithVelocity(&vars->blend, 1.0f, &vars->blend_velocity, g_frame_time_sq * 4.0f,
                                 g_frame_time_sq * 4.0f, g_frame_time * 4.0f);
            if (vars->blend < 1.0f) {
                float left = (1.0f - vars->blend) / (1.0f - old_blend);
                CameraSystem *camera;
                build_magnet_elevator_camera_pose(moby, camera_pos, camera_rot);
                FastVecSub(way, fleet_camera_pos, camera_pos);
                camera = (CameraSystem *)(fleet_camera_pos - 320);
                FastVecScale(way, way, left);
                FastVecAdd(camera_pos, camera_pos, way);
                camera_rot[1] = FastAddRots(FastSubRots(camera->rot.f[1], camera_rot[1]) * left, camera_rot[1]);
                camera_rot[2] = FastAddRots(FastSubRots(camera->rot.f[2], camera_rot[2]) * left, camera_rot[2]);
                set_camera_position(camera_pos);
                set_camera_rotation(camera_rot);
            } else {
                unsigned char next = moby->command;
                moby->command = LIFT_WITH_HERO;
                moby->state = next;
            }
            break;
        }
        case LIFT_CARRIES_UP:
        case LIFT_CARRIES_DOWN:
            rebuild_magnet_elevator_world_path(moby);
            /* fall through */
        case LIFT_RISES:
        case LIFT_SINKS: {
            float goal;
            int state;
            moby->glow_color = FastTweenColor(moby->glow_color, LIFT_MOVES_COLOR, 0.1f);
            if (moby->state == LIFT_CARRIES_UP && g_hero.ground_moby != moby) {
                moby->state = LIFT_RISES;
            }
            if (moby->state == LIFT_CARRIES_DOWN && g_hero.ground_moby != moby) {
                moby->state = LIFT_SINKS;
            }
            if (!voice_is_playing(moby, vars->sound)) {
                vars->sound = Moby_PlaySound(0, 4, moby);
            }
            if (moby->state == LIFT_CARRIES_UP || moby->state == LIFT_RISES) {
                goal = vars->top;
            } else {
                goal = vars->bottom;
            }
            ApproachWithVelocity(&moby->pos.z, goal, &vars->speed, g_frame_time_sq * 0.3f, g_frame_time_sq * 0.3f,
                                 g_frame_time * 3.0f);
            if (absolute_float(moby->pos.z - goal) == 0.0f) {
                state = moby->state;
                if (state == LIFT_RISES) {
                    moby->state = LIFT_WAITS_AT_TOP;
                } else if (state == LIFT_SINKS) {
                    moby->state = LIFT_WAITS_AT_BOTTOM;
                } else if (state == LIFT_CARRIES_UP) {
                    moby->state = LIFT_ARRIVED_AT_TOP;
                } else {
                    moby->state = LIFT_ARRIVED_AT_BOTTOM;
                }
                if (moby->command != LIFT_WITHOUT_HERO) {
                    l17_HeroEnterMoveState(HERO_STATE_IDLE, 0);
                }
                if (voice_is_playing(moby, vars->sound)) {
                    Sound_StopSlot(vars->sound);
                    vars->sound = -1;
                }
            }
            break;
        }
        case LIFT_ARRIVED_AT_TOP:
        case LIFT_ARRIVED_AT_BOTTOM:
            if (voice_is_playing(moby, vars->sound)) {
                Sound_StopSlot(vars->sound);
                vars->sound = -1;
            }
            if (g_hero.ground_moby != moby) {
                if (moby->state == LIFT_ARRIVED_AT_BOTTOM) {
                    moby->state = LIFT_WAITS_AT_BOTTOM;
                } else {
                    moby->state = LIFT_WAITS_AT_TOP;
                }
            }
            break;
        case LIFT_WAITS_AT_TOP:
        case LIFT_WAITS_AT_BOTTOM: {
            int light;
            Hero *hero;
            vars->glow_phase = FastAddRots(vars->glow_phase, g_frame_time * DEG(360));
            light = truncate_float_to_s32((FastSin(vars->glow_phase) * 4.0f - 3.0f) * 128.0f);
            if (light > 128) {
                light = 128;
            } else if (light < 32) {
                light = 32;
            }
            moby->glow_color = 0x80000000 | (light << 16) | (light << 8) | light;
            hero = &g_hero;
            if (hero->magnet_mode != 0 || vars->no_turn == 0) {
                if (hero->ground_moby == moby && hero->air_frames.s == 0 &&
                    vec_distance_xy(&hero->motion.pos, &moby->pos) < 0.5f) {
                    Moby_PlaySound(1, 0, moby);
                    if (moby->state == LIFT_WAITS_AT_BOTTOM) {
                        moby->state = LIFT_CARRIES_UP;
                    } else {
                        moby->state = LIFT_CARRIES_DOWN;
                    }
                } else if (moby->state == LIFT_WAITS_AT_TOP) {
                    HeroGround *ground = (HeroGround *)&g_hero.motion.pos;
                    float dist = vec_distance_xy(&moby->pos, ground);
                    float height = absolute_float(ground->ground_z - vars->bottom);
                    if (height < absolute_float(vars->top - vars->bottom) * 0.5f && dist < LIFT_CALL_DIST &&
                        dist > 2.0f) {
                        moby->command = LIFT_WITHOUT_HERO;
                        moby->state = LIFT_CARRIES_DOWN;
                        vars->speed = 0.0f;
                    }
                } else if (moby->state == LIFT_WAITS_AT_BOTTOM) {
                    HeroGround *ground = (HeroGround *)&g_hero.motion.pos;
                    float dist = vec_distance_xy(&moby->pos, ground);
                    float height = absolute_float(ground->ground_z - vars->top);
                    if (height < absolute_float(vars->top - vars->bottom) * 0.5f && dist < LIFT_CALL_DIST &&
                        dist > 2.0f) {
                        moby->command = LIFT_WITHOUT_HERO;
                        moby->state = LIFT_CARRIES_UP;
                        vars->speed = 0.0f;
                    }
                }
            }
            break;
        }
    }
    FastVecAdd(step, step, &moby->pos);
    get_moby_ride_from_poses(&vars->ride, step, old_rot, &moby->rot);
}

/* A place for the camera beside a lift: 2.5 from its middle on the side where the camera is, 1.5 above it, turned
   to the hero. */
void build_magnet_elevator_camera_pose(Moby *moby, float *pos, float *rot) {
    FastVecSub(pos, fleet_camera_pos, &moby->pos);
    vec_set_length_xy(pos, pos, 2.5f);
    pos[2] = 1.5f;
    FastVecAdd(pos, pos, &moby->pos);
    clear_vector(rot);
    rot[2] = fast_atan2(g_hero.motion.body_center.f[0] - pos[0], g_hero.motion.body_center.f[1] - pos[1]);
    rot[1] = 0.0f;
}
extern char magnet_elevator_local_path_points[];

/* While the hero hangs on a lift, puts its path where the lift is now and asks to keep the hero on it. */
void rebuild_magnet_elevator_world_path(Moby *moby) {
    MagnetElevatorVars *vars = (MagnetElevatorVars *)moby->pvars;
    if (g_hero.magnet_mode && g_hero.ground_moby == moby) {
        char *to = *(char **)(fleet_paths + vars->path_index * 4) + 16;
        char *basis = (char *)&moby->rot_row0;
        int i;
        for (i = LIFT_PATH_POINTS - 1; i >= 0; i--) {
            transform_vector_by_basis(to, magnet_elevator_local_path_points + (LIFT_PATH_POINTS - 1 - i) * 16, basis);
            FastVecAdd(to, to, &moby->pos);
            *(float *)(to + 12) = 1.0f;
            to += 16;
        }
        g_hero.path_constrain_pending = *(unsigned short *)&vars->path_index;
    }
}

/* ---- Robot dogs: update ---- */

/* Starts an animation, if the dog does not play it yet or go to it */
#define PLAY_DOG_ANIM(moby, number, frame)                        \
    if ((moby)->next_seq != (number)) {                           \
        MobyBlendAnimation(moby, number, frame, scale_ticks(10)); \
    }
#define DOG_IDLE_FRAMES(moby) (*(unsigned char *)(*(char **)&(moby)->pclass->seqs[DOG_ANIM_IDLE] + 16))
/* Whether the hero is in the place that the dog guards */
#define HERO_IN_DOG_AREA(vars)                                                    \
    point_in_path_xy(&g_hero.motion.pos, ((int **)fleet_paths)[(vars)->area] + 4, \
                     ((int **)fleet_paths)[(vars)->area][0])
#define HERO_AS (hero_globals_base[11969]) /* Hero.vehicle_mode */
#define DOG_WATCH_FRAMES 120
#define DOG_BITE_FRAME 17.5f
#define STEP_LANDED \
    (KNOCK_NEVER | KNOCK_ANIM_ENDED) /* of step_moby_motion: it lies on the ground, the animation is over */
#define CLASS_DOG_PIECE 1742
#define CLASS_DOG_PIECE_2 1743
#define CLASS_DOG_SCRAP 1917

extern short robot_dog_1382_suck_anims;

/* Update of a robot dog. It is only there while the camera is in its rooms. It notices a hero near it, greets one in
   the Hologuise and threatens any other; the Hologuise counts only at that moment. It attacks when the hero steps into
   its place, in the Hologuise too, or when a Taunter calls it.
   BUG: calm_timer is set but never counts down, so a dog that watches does not go back to idle through it.
   BUG: the test for hide_room asks for cuboid -1 (the value of `room`). No dog of the level has one. */
void robot_dog_1382_update(Moby *moby) {
    RobotDogVars *vars;
    unsigned char *target;
    int is_hidden;
    int number;
    int other;
    float way[4];
    float bite_pos[4];

    is_hidden = 0;
    vars = ((RobotDogVars *)moby->pvars);
    if (moby->state != DOG_IN_CANNON) {
        number = vars->room;
        if (number != -1) {
            is_hidden = is_point_in_cuboid(fleet_camera_pos, number) == 0;
            other = vars->other_room;
            if (other != -1) {
                is_hidden &= is_point_in_cuboid(fleet_camera_pos, other) == 0;
            }
        } else if (vars->hide_room != -1) {
            is_hidden = is_point_in_cuboid(fleet_camera_pos, number);
            other = vars->other_hide_room;
            if (other != -1) {
                is_hidden |= is_point_in_cuboid(fleet_camera_pos, other);
            }
        }
    }
    update_robot_dog_hit_reaction_and_target_detection(moby, is_hidden);
    if (is_hidden != 0 && moby->state != DOG_THROWN) {
        moby->visible = 0;
        moby->flags |= MOBY_HIDDEN;
        return;
    }
    moby->visible = 1;
    moby->flags &= ~MOBY_HIDDEN;
    update_robot_dog_aim_joint(moby);
    update_robot_dog_glow_effects(moby);
    target = vars->target.moby;
    set_joint_turn_cheat_scale(&vars->head, 2.1f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, fleet_camera_pos) < 29.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 23;
    }
    switch (moby->state) {
        case DOG_STARTS:
            moby->flags |= MOBY_IS_TARGET;
            qcopy(&vars->home, &moby->pos);
            vars->info.look_range = 8;
            vars->info.look_height = 7;
            vars->info.wrench_sound = 0;
            vars->info.max_health = 1;
            vars->info.health = 1.0f;
            vars->suck.anims = &robot_dog_1382_suck_anims;
            vars->run_speed = random_float_between(g_frame_time * 7.2f, g_frame_time * 8.7f);
            moby->state = DOG_IDLE;
            MobyBlendAnimation(moby, DOG_ANIM_IDLE, random_integer_below(DOG_IDLE_FRAMES(moby)), 0);
            if (vars->unk_1E8 == -1) {
                vars->unk_1E8 = vars->area;
            }
            break;
        case DOG_IN_CANNON:
            if (CarriedMobyUpdate(moby, &vars->knockback)) {
                moby->state = DOG_STARTS;
                vars->suck.state = SUCK_FREE;
            }
            break;
        case DOG_IDLE:
            if (vars->sight != DOG_SEES_NOTHING && random_integer_below(31) == 0) {
                moby->state = DOG_NOTICES;
                PLAY_DOG_ANIM(moby, DOG_ANIM_NOTICE, 0);
            }
            break;
        case DOG_NOTICES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                int sight = vars->sight;
                if (sight == DOG_SEES_HERO) {
                    if (random_integer_below(3)) {
                        PLAY_DOG_ANIM(moby, sight, 0);
                    } else if (HERO_AS != HERO_AS_HOLOGUISE) {
                        moby->state = DOG_THREATENS;
                        PLAY_DOG_ANIM(moby, DOG_ANIM_THREATEN, 0);
                    } else {
                        moby->state = DOG_GREETS;
                        PLAY_DOG_ANIM(moby, DOG_ANIM_GREET, 0);
                    }
                } else {
                    moby->state = DOG_WATCHES;
                    PLAY_DOG_ANIM(moby, DOG_ANIM_STAND, 0);
                    vars->calm_timer = scale_ticks(DOG_WATCH_FRAMES);
                    vars->watch_timer = scale_ticks(DOG_WATCH_FRAMES);
                }
            }
            break;
        case DOG_WATCHES:
            if (target != 0) {
                float accel;
                float yaw;
                float *rot_z = &moby->rot.z;
                int sight;
                yaw = fast_atan2(*(float *)(target + 16) - moby->pos.x, *(float *)(target + 20) - moby->pos.y);
                accel = g_frame_time_sq * DEG(270);
                SteerAngleWithVelocity(rot_z, yaw, &vars->turn_velocity, accel, accel, g_frame_time * DEG(200));
                if (absolute_float(vars->turn_velocity) > g_frame_time * DEG(5)) {
                    if (vars->turn_velocity < 0.0f) {
                        PLAY_DOG_ANIM(moby, DOG_ANIM_TURN_RIGHT, 0);
                    } else {
                        PLAY_DOG_ANIM(moby, DOG_ANIM_TURN_LEFT, 0);
                    }
                } else {
                    PLAY_DOG_ANIM(moby, DOG_ANIM_STAND, 0);
                }
                moby->anim_speed = 1.7f;
                sight = vars->sight;
                if (sight == DOG_SEES_HERO && (FastDecTimer(&vars->watch_timer) || HERO_AS != HERO_AS_HOLOGUISE)) {
                    if (random_integer_below(3) == 0) {
                        PLAY_DOG_ANIM(moby, sight, 0);
                    } else if (HERO_AS != HERO_AS_HOLOGUISE) {
                        moby->state = DOG_THREATENS;
                        PLAY_DOG_ANIM(moby, DOG_ANIM_THREATEN, 0);
                    } else {
                        moby->state = DOG_GREETS;
                        PLAY_DOG_ANIM(moby, DOG_ANIM_GREET, 0);
                    }
                } else if (vars->calm_timer == 0 && vars->sight == DOG_SEES_NOTHING) {
                    moby->state = DOG_CALMS_DOWN;
                    if (moby->next_seq != 0) {
                        number = random_integer_below(DOG_IDLE_FRAMES(moby));
                        MobyBlendAnimation(moby, DOG_ANIM_IDLE, number, scale_ticks(10));
                    }
                }
            } else if (random_integer_below(31) == 0) {
                moby->state = DOG_CALMS_DOWN;
                if (moby->next_seq != 0) {
                    number = random_integer_below(DOG_IDLE_FRAMES(moby));
                    MobyBlendAnimation(moby, DOG_ANIM_IDLE, number, scale_ticks(10));
                }
            }
            break;
        case DOG_CALMS_DOWN:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = DOG_IDLE;
                if (moby->next_seq != 0) {
                    number = random_integer_below(DOG_IDLE_FRAMES(moby) - 1);
                    MobyBlendAnimation(moby, DOG_ANIM_IDLE, number, scale_ticks(10));
                }
            }
            break;
        case DOG_GREETS:
        case DOG_THREATENS: {
            int sight = vars->sight;
            if (sight != DOG_SEES_HERO) {
                if (random_integer_below(20) == 0) {
                    moby->state = DOG_WATCHES;
                    PLAY_DOG_ANIM(moby, DOG_ANIM_STAND, 0);
                    vars->watch_timer = scale_ticks(DOG_WATCH_FRAMES);
                    vars->calm_timer = scale_ticks(DOG_WATCH_FRAMES);
                }
                break;
            }
            if (vars->taunted_timer != 0.0f || HERO_IN_DOG_AREA(vars) != 0) {
                if (random_integer_below(20) == 0) {
                    moby->state = DOG_GETS_READY;
                    PLAY_DOG_ANIM(moby, DOG_ANIM_NOTICE, 0);
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (random_integer_below(3) == 0) {
                    PLAY_DOG_ANIM(moby, sight, 0);
                } else if (random_integer_below(7) == 0) {
                    PLAY_DOG_ANIM(moby, DOG_ANIM_THREATEN, 0);
                } else {
                    PLAY_DOG_ANIM(moby, DOG_ANIM_GREET, 0);
                }
            }
            break;
        }
        case DOG_GETS_READY: {
            float yaw;
            yaw = fast_atan2(vars->target.pos.f[0] - moby->pos.x, vars->target.pos.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, 0.03f, 0.3f, g_frame_time * DEG(450));
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->taunted_timer == 0.0f) {
                    if (HERO_IN_DOG_AREA(vars) == 0) {
                        moby->state = DOG_GOES_HOME;
                        PLAY_DOG_ANIM(moby, DOG_ANIM_RUN, 0);
                        break;
                    }
                }
                moby->state = DOG_RUNS;
                PLAY_DOG_ANIM(moby, DOG_ANIM_RUN, 0);
            }
            break;
        }
        case DOG_RUNS:
            move_robot_dog_toward_position((char *)moby, vars->target.pos.f, vars->run_speed);
            moby->anim_speed = 1.8f;
            if (HERO_IN_DOG_AREA(vars) == 0 && vars->taunted_timer == 0.0f) {
                moby->state = DOG_GOES_HOME;
            } else if (vec_distance_xy(&moby->pos, vars->target.pos.f) < 1.8f) {
                moby->state = DOG_BITES;
                PLAY_DOG_ANIM(moby, DOG_ANIM_BITE, 5);
            } else if (fast_vec_dist(vars->target.pos.f, &vars->home) > 32.0f ||
                       absolute_float(vars->target.pos.f[2] - moby->pos.z) > 3.0f) {
                moby->state = DOG_GOES_HOME;
            }
            break;
        case DOG_BITES:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = DOG_GOES_HOME;
                PLAY_DOG_ANIM(moby, DOG_ANIM_RUN, 0);
            } else if (absolute_float(get_moby_anim_frame(moby) - DOG_BITE_FRAME) <= 0.25f &&
                       absolute_float(vars->target.pos.f[2] - moby->pos.z) < 1.0f &&
                       FastDiffRots(
                           fast_atan2(vars->target.pos.f[0] - moby->pos.x, vars->target.pos.f[1] - moby->pos.y),
                           moby->rot.z) < DEG(15) &&
                       vars->target.moby != 0 && vec_distance_xy(&moby->pos, vars->target.pos.f) < 2.75f) {
                way[0] = FastCos(moby->rot.z) * 0.2f;
                way[1] = FastSin(moby->rot.z) * 0.2f;
                way[2] = 0.0f;
                qcopy(bite_pos, vars->target.pos.f);
                bite_pos[2] += 0.75f;
                PostHitMessage((int)vars->target.moby, (int)moby, HIT_HURTS_HERO, bite_pos, way, 1.0f);
            }
            break;
        case DOG_GOES_HOME: {
            float dist;
            float far;
            float frames;
            float more_frames;
            float step;
            move_robot_dog_toward_position((char *)moby, (float *)&vars->home, g_frame_time * 5.0f);
            moby->anim_speed = 1.35f;
            dist = vec_distance_xy(&moby->pos, &vars->home);
            if ((dist < 1.4f && (moby->anim_flags & MOBY_ANIM_LOOPED)) || dist < 0.3f) {
                moby->state = DOG_WATCHES;
                PLAY_DOG_ANIM(moby, DOG_ANIM_STAND, 0);
                vars->watch_timer = scale_ticks(DOG_WATCH_FRAMES);
                vars->calm_timer = scale_ticks(DOG_WATCH_FRAMES);
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                far = vec_distance_xy(&moby->pos, vars->target.pos.f);
                frames = scale_frames(40.0f);
                more_frames = scale_frames(10.0f);
                step = vars->speed * g_frame_time;
                if (far < step * frames * 0.5f + step * more_frames + 1.5f) {
                    if (HERO_IN_DOG_AREA(vars) != 0) {
                        moby->state = DOG_BITES;
                        PLAY_DOG_ANIM(moby, DOG_ANIM_BITE, 0);
                    }
                }
            }
            break;
        }
        case DOG_FALLS:
            if (step_moby_motion(moby, &vars->knockback) & STEP_LANDED) {
                clear_vector(way);
                moby->state = DOG_WATCHES;
                PLAY_DOG_ANIM(moby, DOG_ANIM_STAND, 0);
                vars->watch_timer = scale_ticks(DOG_WATCH_FRAMES);
                vars->calm_timer = scale_ticks(DOG_WATCH_FRAMES);
            } else if (moby->pos.z < 2.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
            }
            break;
        case DOG_THROWN:
            moby->flags &= ~MOBY_IS_TARGET;
            if (step_moby_motion(moby, &vars->knockback) & STEP_LANDED) {
                float *zero;
                clear_vector(way);
                zero = fleet_zero_vec;
                spawn_small_explosion(moby, &moby->pos, -1, 0.5f, 13.0f);
                SpawnBreakFragment((char *)moby, CLASS_DOG_PIECE, &moby->pos.x, &moby->rot, 0, 0, 0.0f, zero, zero,
                                   zero);
                SpawnBreakFragment((char *)moby, CLASS_DOG_PIECE_2, &moby->pos.x, &moby->rot, 0, 0, 0.0f, zero, zero,
                                   zero);
                spawn_moby_break_fragments(moby, CLASS_DOG_SCRAP, 1, CLASS_DOG_SCRAP, 1, 3, 2);
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
            } else if (moby->pos.z < 2.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
            }
            break;
    }
}
