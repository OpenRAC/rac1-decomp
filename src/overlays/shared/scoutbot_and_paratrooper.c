/* The Scoutbot, the shell of the turret that the hero fires on Batalia and Hoven, and the Blarg paratrooper with its
   fire bolts; and scenery of Batalia that other levels use too: textures that slide over meshes, sparks, rain and snow,
   and the wind. Starts at 0x002D3DF8. */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/effect_particle_updates.h"
#include "asm_functions/level_08.h"
#include "asm_functions/shared_levels.h"
#include "data/level_08.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "structs/small_records.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "game/render/partupd.h"
#include "overlays/shared/type_49_particle.h"
#include "overlays/shared/span_particle.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "structs/moby_anim.h"
#include "structs/hit_message.h"
#include "structs/camera.h"
#include "structs/voice.h"
#include "enums/game_mode.h"
#include "structs/world_quad.h"
#include "structs/target_lock.h"
#include "structs/target_info.h"
#include "structs/suck_record.h"
#include "structs/path.h"
#include "structs/moby_motion.h"
#include "structs/manipulator.h"
#include "structs/knockback.h"
#include "structs/hit_response.h"
#include "structs/gs_packet.h"
#include "structs/color_fade.h"
#include "structs/collision.h"
#include "structs/particle.h"
#include "enums/ground_type.h"

extern int truncate_float_to_s32(float);


extern Hero g_hero;

/* ---- Scoutbot ---- */

typedef struct ScoutbotVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    SuckRecord suck; /* 0x60 */
    Knockback knockback; /* 0x110: for the Suck Cannon; no other hit throws it */
    TargetLock lock; /* 0x170 */
    Vec4 home; /* 0x1C0: where it was placed; z: the ground there, or its own height with none within 10 below */
    Vec4 beam_near; /* 0x1D0: a bend of its beam. x of it is not used; w: how far along, from 0 to 1 */
    Vec4 beam_far; /* 0x1E0: the other */
    Vec4 goal; /* 0x1F0: a place near home to fly to */
    f32 hover_height; /* 0x200: above the ground */
    f32 bob_angle; /* 0x204 */
    f32 bob_size; /* 0x208 */
    f32 bob_speed; /* 0x20C */
    f32 turn_velocity; /* 0x210 */
    s16 voice; /* 0x214: of its alarm */
    s16 has_ground; /* 0x216: hover_height counts from it */
    Moby *target; /* 0x218: lock.moby */
    s32 path; /* 0x21C: the edge of the place where it sees targets, in the paths of the level */
    Vec4 lamp_pos; /* 0x220 */
    Manip lamp; /* 0x230 */
} ScoutbotVars;

/* Moby.state of the Scoutbot */
enum ScoutbotState {
    SCOUTBOT_STARTS = 0,
    SCOUTBOT_WAITS = 1,
    SCOUTBOT_FOLLOWS = 2,
    SCOUTBOT_GOES_HOME = 3,
    SCOUTBOT_FIRES = 4,
    SCOUTBOT_CARRIED = 5, /* by the Suck Cannon */
    SCOUTBOT_ALARMS = 6, /* it makes a sound before it fires */
    SCOUTBOT_ROAMS = 7,
    SCOUTBOT_DEAD = 99
};

enum ScoutbotAnim { SCOUTBOT_ANIM_WAIT = 0, SCOUTBOT_ANIM_FLY = 2, SCOUTBOT_ANIM_FIRE = 3 };


#define SCOUTBOT_LAMP 0x7F20FF20 /* green */
#define SCOUTBOT_LAMP_ALARM 0x7F2828A0 /* red */
#define SCOUTBOT_SIGHT 14.0f
#define SCOUTBOT_SPEED 3.0f /* per second */
#define EFFECT_BEAM 14 /* numbers for GetEffectTex */
#define EFFECT_GLOW 11

extern void MobySpringTurn_v(void *, float, float *, float, float, float) __asm__("func_L00_002592B0");


void draw_target_beam(Moby *m);
void draw_scoutbot_glow_quad(Moby *arg);
extern char batalia_camera_pos[];
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern short scoutbot_suck_anims;
void update_scoutbot_health_and_target(char *m);
void update_scoutbot_movement(char *m);

/* The Scoutbot flies about within 3 of its home, 4 above the ground. It goes low to a target it sees; from 3 away it
   sounds an alarm, turns its lamp red and fires a beam that hurts the target if that is still within 3. Then it goes
   home, also when the target is more than 15 away from there. */
void scoutbot_update(Moby *moby) {
    ScoutbotVars *d = (ScoutbotVars *)moby->pvars;
    float target_pos[4];
    float offset[4];
    float hit_place[4];

    apply_big_head_cheat(3.6f, moby, 2, &d->lamp);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, batalia_camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    update_scoutbot_health_and_target((char *)moby);
    d->target = d->lock.moby;
    qcopy(target_pos, d->lock.pos.f);
    switch (moby->state) {
        case SCOUTBOT_STARTS:
            if (d->path == -1) {
                DeleteMoby(moby);
                return;
            }
            moby->flags |= MOBY_IS_TARGET;
            moby->rot.z = random_angle_radians();
            d->hover_height = 4.0f;
            d->bob_angle = random_angle_radians();
            d->bob_size = 0.5f;
            clear_u64_value(&d->info.velocity);
            d->bob_speed = g_frame_time * DEG(120);
            d->info.look_range = truncate_float_to_s32(15.0f);
            d->info.look_height = truncate_float_to_s32(9.6f);
            d->suck.anims = &scoutbot_suck_anims;
            if (moby->next_seq != SCOUTBOT_ANIM_WAIT) {
                MobyBlendAnimation(moby, SCOUTBOT_ANIM_WAIT, 0, 0);
            }
            moby->state = SCOUTBOT_WAITS;
            qcopy(d->home.f, &moby->pos);
            if (probe_ground_height(&moby->pos, 0, 0.5f) > moby->pos.z - 10.0f) {
                d->home.f[2] = probe_ground_height(&moby->pos, 0, 0.5f);
                d->has_ground = 1;
            } else {
                d->home.f[2] = moby->pos.z;
                d->has_ground = 0;
            }
            qcopy(d->goal.f, d->home.f);
            d->info.wrench_sound = 0;
            break;
        case SCOUTBOT_WAITS:
            if (d->lock.result != LOCK_NONE) {
                d->hover_height = 0.0f;
                d->bob_size = 0.1f;
                if (moby->next_seq != SCOUTBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_FLY, 0, 6);
                }
                moby->state = SCOUTBOT_FOLLOWS;
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                float angle = random_angle_radians();
                float distance = random_float_between(0.0f, 3.0f);

                offset[0] = FastCos(angle) * distance;
                offset[1] = FastSin(angle) * distance;
                offset[2] = 0.0f;
                FastVecAdd(d->goal.f, d->home.f, offset);
                if (moby->next_seq != SCOUTBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_FLY, 0, 6);
                }
                moby->state = SCOUTBOT_ROAMS;
            }
            break;
        case SCOUTBOT_ROAMS: {
            float yaw = fast_atan2(d->goal.f[0] - moby->pos.x, d->goal.f[1] - moby->pos.y);

            MobySpringTurn_v(moby, yaw, &d->turn_velocity, 0.01f, 0.3f, 0.05f);
            if (FastDiffRots(moby->rot.z, yaw) < DEG(45)) {
                d->info.velocity.x += FastCos(moby->rot.z) * (g_frame_time_sq * 12.0f);
                d->info.velocity.y += FastSin(moby->rot.z) * (g_frame_time_sq * 12.0f);
            }
            if (vec_distance_xy(&moby->pos, d->goal.f) < 0.5f) {
                if (moby->next_seq != SCOUTBOT_ANIM_WAIT) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_WAIT, 0, 3);
                }
                moby->state = SCOUTBOT_WAITS;
            }
            break;
        }
        case SCOUTBOT_FOLLOWS: {
            float yaw = fast_atan2(target_pos[0] - moby->pos.x, target_pos[1] - moby->pos.y);

            MobySpringTurn_v(moby, yaw, &d->turn_velocity, 0.01f, 0.3f, 0.05f);
            if (FastDiffRots(moby->rot.z, yaw) < DEG(45)) {
                d->info.velocity.x += FastCos(moby->rot.z) * (g_frame_time_sq * 12.0f);
                d->info.velocity.y += FastSin(moby->rot.z) * (g_frame_time_sq * 12.0f);
            }
            if (vec_distance_xy(&moby->pos, &d->target->pos) < 3.0f &&
                absolute_float(d->target->pos.z - moby->pos.z) < 2.0f) {
                d->voice = Moby_PlaySound(0, 0, moby);
                moby->state = SCOUTBOT_ALARMS;
            } else if (vec_distance_xy(target_pos, d->home.f) > 15.0f ||
                       absolute_float(d->home.f[2] - target_pos[2]) > 4.0f) {
                d->hover_height = 4.0f;
                d->bob_size = 0.5f;
                if (moby->next_seq != SCOUTBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_FLY, 0, 6);
                }
                moby->state = SCOUTBOT_GOES_HOME;
            }
            break;
        }
        case SCOUTBOT_GOES_HOME: {
            float yaw = fast_atan2(d->home.f[0] - moby->pos.x, d->home.f[1] - moby->pos.y);

            d->hover_height = 4.0f;
            d->bob_size = 0.5f;
            MobySpringTurn_v(moby, yaw, &d->turn_velocity, 0.01f, 0.3f, 0.05f);
            if (FastDiffRots(moby->rot.z, yaw) < DEG(45)) {
                d->info.velocity.x += FastCos(moby->rot.z) * (g_frame_time_sq * 12.0f);
                d->info.velocity.y += FastSin(moby->rot.z) * (g_frame_time_sq * 12.0f);
            }
            /* BUG (assumed): one with no ground below hovers at the height of home, and never gets out of here. */
            if (vec_distance_xy(&moby->pos, d->home.f) < 1.0f && absolute_float(d->home.f[2] - moby->pos.z) >= 3.9f) {
                if (moby->next_seq != SCOUTBOT_ANIM_WAIT) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_WAIT, 0, 3);
                }
                moby->state = SCOUTBOT_WAITS;
            }
            break;
        }
        case SCOUTBOT_FIRES: {
            float yaw = fast_atan2(target_pos[0] - moby->pos.x, target_pos[1] - moby->pos.y);
            float frame;

            MobySpringTurn_v(moby, yaw, &d->turn_velocity, 0.01f, 0.3f, 0.05f);
            frame = get_moby_anim_frame(moby);
            if (moby->seq == moby->next_seq && frame >= 9.0f && frame <= 14.0f) {
                float part = (frame - 9.0f) / 5.0f;
                float turn;

                d->beam_near.f[3] = part / 3.0f;
                d->beam_far.f[3] = (part * 2.0f) / 3.0f;
                turn = random_angle_radians();
                d->beam_near.f[1] = FastSin(turn) * 0.25f * part;
                d->beam_near.f[2] = FastCos(turn) * 0.25f * part;
                d->beam_far.f[1] = FastSin(turn) * 0.25f * part;
                d->beam_far.f[2] = FastCos(turn) * 0.25f * part;
                AddDrawCallback(draw_target_beam, moby);
            }
            if (moby_anim_passes_frame(moby, 14.0f)) {
                if (vec_distance_xy(&d->lock.moby->pos, &moby->pos) < 3.0f &&
                    absolute_float(d->target->pos.z - moby->pos.z) < 1.0f) {
                    offset[0] = FastCos(moby->rot.z) * 0.2f;
                    offset[1] = FastSin(moby->rot.z) * 0.2f;
                    offset[2] = 0.0f;
                    qcopy(hit_place, target_pos);
                    hit_place[2] += 0.75f;
                    PostHitMessage(d->target, moby, HIT_HURTS_HERO, hit_place, offset, 1.0f);
                }
                d->hover_height = 4.0f;
                d->bob_size = 0.5f;
                if (moby->next_seq != SCOUTBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_FLY, 0, 3);
                }
                moby->state = SCOUTBOT_GOES_HOME;
            }
            break;
        }
        case SCOUTBOT_ALARMS: {
            float yaw = fast_atan2(target_pos[0] - moby->pos.x, target_pos[1] - moby->pos.y);

            MobySpringTurn_v(moby, yaw, &d->turn_velocity, 0.01f, 0.3f, 0.05f);
            if (voice_is_playing(moby, d->voice) == 0) {
                if (moby->next_seq != SCOUTBOT_ANIM_FIRE) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_FIRE, 0, 3);
                }
                moby->state = SCOUTBOT_FIRES;
            }
            break;
        }
        case SCOUTBOT_CARRIED:
            if (CarriedMobyUpdate(moby, &d->knockback)) {
                d->hover_height = 4.0f;
                d->bob_size = 0.5f;
                if (moby->next_seq != SCOUTBOT_ANIM_FLY) {
                    MobyBlendAnimation(moby, SCOUTBOT_ANIM_FLY, 0, 3);
                }
                d->suck.state = SUCK_FREE;
            }
            break;
        case SCOUTBOT_DEAD:
            qcopy(offset, &moby->pos);
            offset[2] += 1.0f;
            Moby_PlaySound(1, 0, moby);
            spawn_explosion(moby, &d->info.velocity, offset, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, -1, 0.0f, 0,
                            1, -1, 0);
            DeleteMoby(moby);
            return;
    }
    update_scoutbot_movement((char *)moby);
    if (moby->state != SCOUTBOT_CARRIED && (signed char)moby->state >= 0) {
        int color = SCOUTBOT_LAMP;

        if (moby->state == SCOUTBOT_FIRES || moby->state == SCOUTBOT_ALARMS) {
            color = SCOUTBOT_LAMP_ALARM;
        }
        moby->glow_color = FastTweenColor(moby->glow_color, color, 0.1f);
        moby_point_position(moby, 3, d->lamp_pos.f);
        AddDrawCallback(draw_scoutbot_glow_quad, moby);
    }
}
extern char hero_globals_base[];
extern char *l08_paths[];

extern int FindNearestEligibleMoby_f(char *, void *, float, int, int, void *, int) __asm__("func_L00_00260FB0");

/* Takes the hits on a Scoutbot, and looks for its target: in the place its path goes around, within SCOUTBOT_SIGHT of
   home, and at most 3 higher or lower. Any hit that counts kills it, whatever health is left. */
void update_scoutbot_health_and_target(char *m) {
    ScoutbotVars *d = (ScoutbotVars *)((Moby *)m)->pvars;
    int hit_result;
    float damage;
    int response;
    damage = 0.0f;
    response = ComputeHitResponse(m, MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0), &d->info.health, 0, &hit_result,
                                  &damage, 0, 4);
    if (hit_result != HIT_RESULT_NONE && ((Moby *)m)->state != SCOUTBOT_DEAD) {
        d->info.health -= damage;
        if (d->info.health <= 0.0f)
            response = HIT_KILLS;
        if (response < HIT_AGAIN_WEAK_SHOT) {
            if (response >= HIT_NOTHING) {
                SetDeathBits(m, 0, -1);
                ((Moby *)m)->state = SCOUTBOT_DEAD;
            }
        }
    }
    ((Moby *)m)->hit_slot = MOBY_NO_HIT;
    if (((Moby *)m)->state != SCOUTBOT_STARTS && ((Moby *)m)->state != SCOUTBOT_FIRES) {
        LevelPath *place = (LevelPath *)l08_paths[d->path];
        if (FindNearestEligibleMoby_f(m, d->lock.pos.f, SCOUTBOT_SIGHT, 0, 0, place->points, place->count) !=
            LOCK_NONE) {
            if (SCOUTBOT_SIGHT < vec_distance_xy(d->home.f, d->lock.pos.f)) {
                d->lock.result = LOCK_NONE;
            } else if (3.0f < absolute_float(d->home.f[2] - d->lock.pos.f[2])) {
                d->lock.result = LOCK_NONE;
            }
        }
    }
    if (*(int *)&d->lock.moby == 0) {
        *(int *)&d->lock.moby = *(int *)&g_hero.moby;
    }
}
extern void ClampVectorLength_v(float, void *) __asm__("func_L00_002607A8");
extern short scoutbot_beam_colors; /* KEPT: four colours; a short makes the address in two parts */
extern float scoutbot_beam_base_z;

/* Draws the beam of a Scoutbot from its joint 2 to the target, at most 3 long: three pieces between two bends that turn
   at random. Each piece is two crossed strips. The last one ends at three times beam_near.w. */
void draw_target_beam(Moby *m) {
    ScoutbotVars *data = (ScoutbotVars *)m->pvars;
    CornerQuad pk;
    QuadCorner matrix[3], origin, pos, delta, angles;
    float length;
    long tex0;
    int i;

    tex0 = ((long (*)(int))GetEffectTex)(EFFECT_BEAM);
    pk.color[0] = ((int *)&scoutbot_beam_colors)[0];
    pk.color[1] = ((int *)&scoutbot_beam_colors)[1];
    pk.color[2] = ((int *)&scoutbot_beam_colors)[2];
    pk.color[3] = ((int *)&scoutbot_beam_colors)[3];
    pk.tex0 = tex0;
    pk.tex1 = GS_TEX1_SMOOTH;
    pk.clamp = GS_CLAMP_EDGE;
    pk.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    pk.uv[0][0] = 0.0f;
    pk.uv[0][1] = 0.0f;
    pk.uv[1][0] = 1.0f;
    pk.uv[1][1] = 0.0f;
    pk.uv[2][0] = 0.0f;
    pk.uv[2][1] = 1.0f;
    pk.uv[3][0] = 1.0f;
    pk.uv[3][1] = 1.0f;
    moby_point_position(m, 2, &pos);
    FastVecSub(&delta, &data->target->pos, &pos);
    ClampVectorLength_v(3.0f, &delta);
    delta.f[2] = (data->target->pos.z + 0.25f) - pos.f[2];
    delta.f[3] = 1.0f;
    length = FastVecLength(&delta);
    clear_u64_value(&angles);
    angles.f[1] = -fast_atan2(vector_length_xy(&delta), delta.f[2]);
    angles.f[2] = fast_atan2(delta.f[0], delta.f[1]);
    euler_to_matrix(matrix, &angles);
    qcopy(&origin, &pos);
    origin.f[3] = 1.0f;

    clear_u64_value(&pk.corner[0]);
    pk.corner[0].f[2] = scoutbot_beam_base_z;
    pk.corner[0].f[3] = 1.0f;
    qcopy(&pk.corner[1], data->beam_near.f);
    pk.corner[1].f[0] = length * data->beam_near.f[3];
    pk.corner[1].f[2] += -0.25f;
    pk.corner[1].f[3] = 1.0f;
    clear_u64_value(&pk.corner[2]);
    pk.corner[2].f[2] = 0.0f;
    pk.corner[2].f[3] = 1.0f;
    qcopy(&pk.corner[3], data->beam_near.f);
    pk.corner[3].f[0] = length * data->beam_near.f[3];
    pk.corner[3].f[2] += 0.25f;
    pk.corner[3].f[3] = 1.0f;
    draw_world_quad(&pk, matrix, 1);
    for (i = 1; i < 4; i += 2) {
        if (i < 2) {
            pk.corner[i].f[1] += -0.25f;
            pk.corner[i].f[2] += 0.25f;
        } else {
            pk.corner[i].f[1] += 0.25f;
            pk.corner[i].f[2] += -0.25f;
        }
    }
    draw_world_quad(&pk, matrix, 1);

    qcopy(&pk.corner[0], data->beam_near.f);
    pk.corner[0].f[0] = length * data->beam_near.f[3];
    pk.corner[0].f[2] += -0.25f;
    pk.corner[0].f[3] = 1.0f;
    qcopy(&pk.corner[1], data->beam_far.f);
    pk.corner[1].f[0] = length * data->beam_far.f[3];
    pk.corner[1].f[2] += -0.25f;
    pk.corner[1].f[3] = 1.0f;
    qcopy(&pk.corner[2], data->beam_near.f);
    pk.corner[2].f[0] = length * data->beam_near.f[3];
    pk.corner[2].f[2] += 0.25f;
    pk.corner[2].f[3] = 1.0f;
    qcopy(&pk.corner[3], data->beam_far.f);
    pk.corner[3].f[0] = length * data->beam_far.f[3];
    pk.corner[3].f[2] += 0.25f;
    pk.corner[3].f[3] = 1.0f;
    draw_world_quad(&pk, matrix, 1);
    {
        float *v;
        for (i = 0, v = pk.corner[0].f; i < 4; i++, v += 4) {
            if (i < 2) {
                v[1] += -0.25f;
                v[2] += 0.25f;
            } else {
                v[1] += 0.25f;
                v[2] += -0.25f;
            }
        }
    }
    draw_world_quad(&pk, matrix, 1);

    qcopy(&pk.corner[0], data->beam_far.f);
    pk.corner[0].f[0] = length * data->beam_far.f[3];
    pk.corner[0].f[2] += -0.25f;
    pk.corner[0].f[3] = 1.0f;
    clear_u64_value(&pk.corner[1]);
    pk.corner[1].f[0] = length * data->beam_near.f[3] * 3.0f;
    pk.corner[1].f[2] += scoutbot_beam_base_z;
    pk.corner[1].f[3] = 1.0f;
    qcopy(&pk.corner[2], data->beam_far.f);
    pk.corner[2].f[0] = length * data->beam_far.f[3];
    pk.corner[2].f[2] += 0.25f;
    pk.corner[2].f[3] = 1.0f;
    clear_u64_value(&pk.corner[3]);
    pk.corner[3].f[0] = length * data->beam_near.f[3] * 3.0f;
    pk.corner[3].f[2] = 0.0f;
    pk.corner[3].f[3] = 1.0f;
    draw_world_quad(&pk, matrix, 1);
    {
        float *v;
        for (i = 0, v = pk.corner[0].f; i < 4; i += 2, v += 8) {
            if (i < 2) {
                v[1] += -0.25f;
                v[2] += 0.25f;
            } else {
                v[1] += 0.25f;
                v[2] += -0.25f;
            }
        }
    }
    draw_world_quad(&pk, matrix, 1);
}
extern float scoutbot_probe_correction_target_position[];

/* Moves a Scoutbot by its velocity, which its brakes make smaller each frame, and up or down to the height it hovers
   and bobs at. What it touches pushes it away. */
void update_scoutbot_movement(char *m) {
    ScoutbotVars *s = (ScoutbotVars *)((Moby *)m)->pvars;
    float speed = FastVecLength(&s->info.velocity) - g_frame_time_sq * 6.0f;
    float max_speed = g_frame_time * SCOUTBOT_SPEED;
    float height;
    float rise;
    float push[4];
    float *velocity;
    if (max_speed < speed) {
        speed = max_speed;
    } else if (speed < 0.0f) {
        speed = 0.0f;
    }
    velocity = &s->info.velocity;
    vec_scale_to_length(velocity, velocity, speed);
    FastVecAdd(&((Moby *)m)->pos, &((Moby *)m)->pos, velocity);
    s->bob_angle = FastAddRots(s->bob_angle, s->bob_speed);
    height = s->home.f[2] + s->bob_size * FastSin(s->bob_angle);
    if (s->has_ground)
        height += s->hover_height;
    rise = height - ((Moby *)m)->pos.z;
    {
        float max_rise = g_frame_time * SCOUTBOT_SPEED;
        if (max_rise < rise) {
            rise = max_rise;
        } else {
            max_rise = -max_rise;
            if (rise < max_rise)
                rise = max_rise;
        }
    }
    s->info.velocity.z = rise;
    qcopy(push, &((Moby *)m)->pos);
    push[2] += 0.5f;
    if (coll_point_query_stub(push, 400, 0, m, 0)) {
        float max_push;
        FastVecSub(push, scoutbot_probe_correction_target_position, &((Moby *)m)->pos);
        max_push = g_frame_time * SCOUTBOT_SPEED;
        if (max_push < push[2]) {
            push[2] = max_push;
        } else if (push[2] < -max_push) {
            push[2] = -max_push;
        }
        FastVecAdd(&((Moby *)m)->pos, &((Moby *)m)->pos, push);
    }
}

/* SuckHooks.cancel of the Scoutbot: the Suck Cannon lets it go, and it flies home. Returns what
   cancel_suck_cannon_suction does. */
void *enter_scoutbot_return_home_state(Moby *arg) {
    void *result = cancel_suck_cannon_suction(arg);
    ScoutbotVars *d = (ScoutbotVars *)arg->pvars;
    arg->state = SCOUTBOT_GOES_HOME;
    d->hover_height = 4.0f;
    d->bob_size = 0.5f;
    if ((unsigned char)arg->next_seq != SCOUTBOT_ANIM_FLY) {
        MobyBlendAnimation(arg, SCOUTBOT_ANIM_FLY, 0, 3);
    }
    d->suck.state = SUCK_FREE;
    return result;
}
typedef int ti_002d4108 __attribute__((mode(TI)));
extern float batalia_glow_quad_corners[4][4];
extern float scoutbot_glow_position_offset_scale_gp SDATA(scoutbot_glow_position_offset_scale_gp);
extern float scoutbot_glow_quad_vertex_scale_gp SDATA(scoutbot_glow_quad_vertex_scale_gp);

/* Draws the glow of the lamp: a picture that faces the camera.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002937a0.c, FUN_L08_002d4108. */
void draw_scoutbot_glow_quad(Moby *arg) {
    ScoutbotVars *d = (ScoutbotVars *)arg->pvars;
    CornerQuad pk;
    float up[4];
    float matrix[4][4];
    float forward[4];
    s32 i;
    ti_002d4108 zero = 0;
    u32 color;

    *(ti_002d4108 *)up = zero;
    up[2] = 1.0f;
    up[3] = 1.0f;
    pk.tex0 = GetEffectTex(EFFECT_GLOW);
    pk.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    pk.tex1 = GS_TEX1_SMOOTH;
    pk.clamp = GS_CLAMP_EDGE;
    pk.uv[0][0] = 0.0f;
    pk.uv[0][1] = 0.0f;
    pk.uv[1][0] = 0.0f;
    pk.uv[1][1] = 1.0f;
    pk.uv[2][0] = 1.0f;
    pk.uv[2][1] = 0.0f;
    pk.uv[3][0] = 1.0f;
    pk.uv[3][1] = 1.0f;
    qcopy(matrix[3], &d->lamp_pos);
    FastVecSub(matrix[0], batalia_camera_pos, matrix[3]);
    vec_scale_to_length(matrix[0], matrix[0], 1.0f);
    FastVecCross(matrix[1], matrix[0], up);
    vec_scale_to_length(matrix[1], matrix[1], 1.0f);
    FastVecCross(matrix[2], matrix[1], matrix[0]);
    FastVecScale(forward, matrix[0], scoutbot_glow_position_offset_scale_gp);
    FastVecAdd(matrix[3], matrix[3], forward);
    color = ((u32)arg->glow_color & 0xFFFFFF) | 0x40000000;
    pk.color[3] = color;
    pk.color[2] = color;
    pk.color[1] = color;
    pk.color[0] = color;
    for (i = 0; i < 4; i++) {
        FastVecScale(&pk.corner[i], batalia_glow_quad_corners[i], scoutbot_glow_quad_vertex_scale_gp);
        transform_vector(&pk.corner[i], &pk.corner[i], matrix);
    }
    draw_world_quad(&pk, 0, 0);
}
/* ---- Turret shell ---- */

typedef u32 u128_E9288 __attribute__((mode(TI), aligned(16)));
extern f32 g_frame_time MACRO_ADDR;


extern int batalia_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float moby_creation_default_timer_frames_gp SDATA(moby_creation_default_timer_frames_gp);
extern float moby_creation_particle_count_limit_gp SDATA(moby_creation_particle_count_limit_gp);
extern int moby_creation_initial_spark_word_gp SDATA(moby_creation_initial_spark_word_gp);
extern int moby_creation_second_spark_word_gp SDATA(moby_creation_second_spark_word_gp);
extern int moby_creation_initial_particle_word_gp SDATA(moby_creation_initial_particle_word_gp);
extern int moby_creation_second_particle_word_gp SDATA(moby_creation_second_particle_word_gp);
extern float moby_creation_particle_spread_speed_base_gp SDATA(moby_creation_particle_spread_speed_base_gp);
extern int l08_turret_rocket_spark_first_frame_count_base SDATA(l08_turret_rocket_spark_first_frame_count_base);
extern int l08_turret_rocket_spark_second_frame_count_base SDATA(l08_turret_rocket_spark_second_frame_count_base);
extern int l08_turret_rocket_spark_third_frame_count_base SDATA(l08_turret_rocket_spark_third_frame_count_base);
extern float moby_creation_particle_primary_motion_w_gp SDATA(moby_creation_particle_primary_motion_w_gp);
extern float moby_creation_particle_secondary_motion_w_gp SDATA(moby_creation_particle_secondary_motion_w_gp);

typedef struct ShellVars {
    Vec4 velocity; /* 0x00: per frame */
    Moby *target; /* 0x10: a rocket that comes at the turret, or 0 */
    Moby *owner; /* 0x14 */
    s32 timer; /* 0x18: frames it has left */
    s32 spin; /* 0x1C: 1 or -1, which way it turns */
} ShellVars;

/* Fires a shell (MOBY_CLASS_TURRET_SHELL) of a turret with a flash of sparks around its nose. `velocity_in` is the
   velocity. 0 when no moby is free.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002937a0.c, FUN_L08_002e7eb0. */
char *spawn_turret_shell(int owner, float *position, float *velocity_in, int target) {
    float position_copy[4] __attribute__((aligned(16)));
    float velocity_copy[4] __attribute__((aligned(16)));
    float matrix[4][4] __attribute__((aligned(16)));
    float velocity[4] __attribute__((aligned(16)));
    float offset[4] __attribute__((aligned(16)));
    float angle, magnitude;
    int i, in_ticks, mid_ticks, out_ticks;
    Moby *moby;
    ShellVars *data;
    float *up_row;
    float *spark_velocity, *spark_end, *side_row;

    *(u128_E9288 *)position_copy = *(u128_E9288 *)position;
    *(u128_E9288 *)velocity_copy = *(u128_E9288 *)velocity_in;
    position = position_copy;
    velocity_in = velocity_copy;
    moby = CreateMoby(MOBY_CLASS_TURRET_SHELL);
    if (moby != 0) {
        data = moby->pvars;
        data->owner = (Moby *)owner;
        data->target = (Moby *)target;
        set_moby_color(moby, 160, 160, 160);
        *(int *)&moby->rot.x = 0;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->rot.y = -fast_atan2(vector_length_xy(velocity_copy), velocity_in[2]);
        moby->rot.z = fast_atan2(velocity_in[0], velocity_in[1]);
        qcopy(&moby->pos, position_copy);
        qcopy(data, velocity_copy);
        if (batalia_frame_count & 1)
            data->spin = 1;
        else
            data->spin = -1;
        euler_to_matrix(matrix, &moby->rot);
        i = 0;
        if ((float)i < moby_creation_particle_count_limit_gp) {
            /* KEPT: pointers to the rows of the matrix: the sparks fly to its sides. */
            up_row = matrix[2];
            spark_velocity = velocity;
            spark_end = offset;
            side_row = matrix[1];
            do {
                angle = random_angle_radians();
                {
                    float spread = (moby_creation_particle_spread_speed_base_gp);
                    magnitude = random_float_between(spread, spread + spread) * g_frame_time;
                }
                vec_scale_to_length(spark_velocity, up_row, magnitude * FastCos(angle));
                vec_scale_to_length(spark_end, side_row, magnitude * FastSin(angle));
                FastVecAdd(spark_velocity, spark_velocity, spark_end);
                qcopy(spark_end, spark_velocity);
                velocity[3] = (moby_creation_particle_primary_motion_w_gp);
                offset[3] = (moby_creation_particle_secondary_motion_w_gp);
                i++;
                spawn_spark_particle(&moby->pos, spark_velocity, moby_creation_initial_particle_word_gp,
                                     moby_creation_second_particle_word_gp,
                                     random_int_between(scale_ticks(10), scale_ticks(20)), 1, 20000.0f);
                in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                    random_float_between((float)l08_turret_rocket_spark_first_frame_count_base,
                                         (float)l08_turret_rocket_spark_first_frame_count_base * 1.2f)));
                mid_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                    random_float_between((float)l08_turret_rocket_spark_second_frame_count_base,
                                         (float)l08_turret_rocket_spark_second_frame_count_base * 1.2f)));
                out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                    random_float_between((float)l08_turret_rocket_spark_third_frame_count_base,
                                         (float)l08_turret_rocket_spark_third_frame_count_base * 1.5f)));
                PartType02Spawn(&moby->pos, spark_velocity, spark_end, moby_creation_initial_spark_word_gp,
                                moby_creation_second_spark_word_gp, in_ticks, mid_ticks, out_ticks, -1);
            } while ((float)i < moby_creation_particle_count_limit_gp);
        }
        if (g_current_level_index == LEVEL_HOVEN)
            data->timer = scale_ticks(120);
        else
            data->timer = truncate_float_to_s32(scale_by_frame_scale_sq(moby_creation_default_timer_frames_gp));
        moby_build_matrix(moby);
    }
    return moby;
}


extern int coll_line_r(void *, void *, int, void *, void *) __asm__("func_L00_001EFFF0");

extern void ClampVectorLength_v(float, void *) __asm__("func_L00_002607A8");
extern void spawn_explosion_v(void *, void *, void *, float, float, int, int, int, float, float, float, int, float,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");
extern float homing_projectile_trail_particle_count_limit_gp SDATA(homing_projectile_trail_particle_count_limit_gp);
extern float homing_projectile_spin_rate_degrees_gp SDATA(homing_projectile_spin_rate_degrees_gp);
extern int homing_projectile_trail_initial_spark_word_gp SDATA(homing_projectile_trail_initial_spark_word_gp);
extern int homing_projectile_trail_second_spark_word_gp SDATA(homing_projectile_trail_second_spark_word_gp);
extern float homing_projectile_trail_spread_speed_limit_gp SDATA(homing_projectile_trail_spread_speed_limit_gp);
extern int l08_turret_rocket_spark_first_frame_count_base SDATA(l08_turret_rocket_spark_first_frame_count_base);
extern int l08_turret_rocket_spark_second_frame_count_base SDATA(l08_turret_rocket_spark_second_frame_count_base);
extern int l08_turret_rocket_spark_third_frame_count_base SDATA(l08_turret_rocket_spark_third_frame_count_base);
extern float homing_projectile_trail_primary_motion_w_gp SDATA(homing_projectile_trail_primary_motion_w_gp);
extern float homing_projectile_trail_secondary_motion_w_gp SDATA(homing_projectile_trail_secondary_motion_w_gp);
extern float batalia_coll_hit_point[4];

/* The part of the vars of a rocket (MOBY_CLASS_ROCKET_435) that its hunter reads: Projectile1B3Vars of
   bomb_and_scoutbot.c */
struct TargetRocketVars {
    u8 pad_00[32];
    Vec4 velocity; /* 0x20 */
};

#define SHELL_TURN 3.7f /* per second: so much its velocity can change */
#define SHELL_HIT (HIT_FROM_MOBY | HIT_FROM_GUN | HIT_HURTS_HERO)

/* Flies a shell. It leaves a trail of puffs, turns around its nose, and bends its way to where the rocket it is aimed
   at will be. It vanishes at the edge of the level or when its time is over, and explodes at the first thing it
   touches, with a blast that does not reach outside of the level. KEPT: qcopy of `offset` to itself. BUG: so the puffs
   do not keep their speed at the end, but go sideways (assumed: the source should be `velocity`, as in
   spawn_turret_shell).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002937a0.c, FUN_L08_002e8210. */
void turret_shell_update(Moby *moby) {
    char *position_ptr = &moby->pos;
    ShellVars *data = moby->pvars;
    float old_position[4] __attribute__((aligned(16)));
    float position[4] __attribute__((aligned(16)));
    float direction[4] __attribute__((aligned(16)));
    float velocity[4] __attribute__((aligned(16)));
    float offset[4] __attribute__((aligned(16)));
    float angle, magnitude, length, radius, spread;
    int i, in_ticks, mid_ticks, out_ticks;
    int *timer_ptr;
    Moby *target;

    qcopy(old_position, position_ptr);
    FastVecAdd(position_ptr, position_ptr, data);
    if (moby->pos.x < 10.0f || moby->pos.y < 10.0f || moby->pos.z < 10.0f || 500.0f < moby->pos.x ||
        500.0f < moby->pos.y || 500.0f < moby->pos.z) {
        DeleteMoby(moby);
        return;
    }
    FastVecScale(direction, data, -1.0f / homing_projectile_trail_particle_count_limit_gp);
    qcopy(position, position_ptr);
    i = 0;
    timer_ptr = &data->timer;
    while ((float)i < homing_projectile_trail_particle_count_limit_gp) {
        FastVecAdd(position, position, direction);
        angle = random_angle_radians();
        spread = (homing_projectile_trail_spread_speed_limit_gp);
        magnitude = random_float_between(0.0f, spread) * g_frame_time;
        vec_scale_to_length(velocity, &moby->rot_row2, magnitude * FastCos(angle));
        vec_scale_to_length(offset, &moby->rot_row1, magnitude * FastSin(angle));
        FastVecAdd(velocity, velocity, offset);
        qcopy(offset, offset);
        velocity[3] = (homing_projectile_trail_primary_motion_w_gp);
        offset[3] = (homing_projectile_trail_secondary_motion_w_gp);
        i++;
        in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
            random_float_between((float)(l08_turret_rocket_spark_first_frame_count_base),
                                 (float)(l08_turret_rocket_spark_first_frame_count_base) * 1.2f)));
        mid_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
            random_float_between((float)(l08_turret_rocket_spark_second_frame_count_base),
                                 (float)(l08_turret_rocket_spark_second_frame_count_base) * 1.2f)));
        out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
            random_float_between((float)(l08_turret_rocket_spark_third_frame_count_base),
                                 (float)(l08_turret_rocket_spark_third_frame_count_base) * 1.5f)));
        PartType02Spawn(position, velocity, offset, homing_projectile_trail_initial_spark_word_gp,
                        homing_projectile_trail_second_spark_word_gp, in_ticks, mid_ticks, out_ticks, -1);
    }
    moby->rot.x = FastAddRots(moby->rot.x,
                              homing_projectile_spin_rate_degrees_gp * DEG_TO_RAD * g_frame_time * (float)data->spin);
    target = data->target;
    if (target != 0) {
        if ((unsigned char)target->state == MOBY_FREE)
            goto clear_target;
        if ((unsigned char)target->state == MOBY_DELETED)
            goto clear_target;
        if (target->oclass != MOBY_CLASS_ROCKET_435)
            goto clear_target;
        {
            struct TargetRocketVars *target_data = (struct TargetRocketVars *)target->pvars;
            length = FastVecLength(data);
            spread = fast_vec_dist(&moby->pos, &data->target->pos);
            FastVecScale(position, &target_data->velocity, spread / length);
            FastVecAdd(position, position, &data->target->pos);
            FastVecSub(direction, position, &moby->pos);
            vec_scale_to_length(direction, direction, length);
            FastVecSub(velocity, direction, data);
            ClampVectorLength_v(g_frame_time * SHELL_TURN, velocity);
            FastVecAdd(data, data, velocity);
            vec_scale_to_length(data, data, length);
        }
        goto target_done;
    clear_target:
        *(int *)&data->target = 0;
    }
target_done:
    /* `velocity`, `direction` and `position` are used again: one HitInfo for coll_line_r. `position` is its push. */
    ((int *)direction)[1] = SHELL_HIT;
    ((int *)direction)[0] = (int)moby;
    direction[3] = 2.0f;
    ((int *)velocity)[0] = 1;
    qcopy(position, data);
    if (fast_dec_timer(timer_ptr) == 0)
        goto collision;
remove:
    DeleteMoby(moby);
    return;
collision:
    if (coll_line_r(old_position, &moby->pos, 0, moby, position) == 0)
        return;
    qcopy(&moby->pos, batalia_coll_hit_point);
    if (15.0f < moby->pos.x && 15.0f < moby->pos.y && 15.0f < moby->pos.z) {
        radius = 24.0f;
        if (moby->pos.x - 2.0f < radius)
            radius = moby->pos.x - 2.0f;
        if (moby->pos.y - 2.0f < radius)
            radius = moby->pos.y - 2.0f;
        if (moby->pos.z - 2.0f < radius)
            radius = moby->pos.z - 2.0f;
        spawn_explosion_v(moby, data, &moby->pos, 3.0f, 3.0f, 0, 10, 20, 5.0f, 3.0f, 9.0f, -1, 1.0f, radius, 1, 1, -1,
                          0);
    }
    DeleteMoby(moby);
}

/* ---- Meshes with textures that slide ---- */

/* Three meshes of Batalia, in pieces. The scenery of Pokitaru uses the last two as well. For each piece there is a
   table of places, one of colours and one of places in the texture. `layer` is the row in the table of how far the
   texture has gone, so that one mesh can be drawn more than once with different speeds. */
#define SCROLLED_MESH_PIECES 13
#define SECOND_MESH_PIECES 11
#define THIRD_MESH_PIECES 8

extern int scrolled_mesh_uv_source_streams[];

extern int scrolled_mesh_position_streams[];

extern char batalia_scrolled_uvs[];
extern IntPair batalia_uv_scroll[];

/* Draws the first mesh. */
void draw_scrolled_mesh_batch(int layer) {
    int i;
    for (i = 0; i < SCROLLED_MESH_PIECES; i++) {
        add_uv_scroll_offset(batalia_scrolled_uvs, scrolled_mesh_uv_source_streams[i],
                             scrolled_mesh_batch_vertex_counts[i], &batalia_uv_scroll[layer]);
        draw_env_overlay_mesh(scrolled_mesh_batch_vertex_counts[i], scrolled_mesh_position_streams[i],
                              scrolled_mesh_batch_colour_tables[i], batalia_scrolled_uvs, 1);
    }
}

extern int eleven_entry_scrolled_base_uv_tables[];

extern int eleven_entry_scrolled_vertex_position_tables[];

extern IntPair scroll_pos_x[] MACRO_ADDR;

/* Draws the second mesh. */
void draw_eleven_entry_scrolled_texture_batch(int layer) {
    int i;
    for (i = 0; i < SECOND_MESH_PIECES; i++) {
        add_uv_scroll_offset(batalia_scrolled_uvs, eleven_entry_scrolled_base_uv_tables[i],
                             eleven_entry_batch_vertex_counts[i], &scroll_pos_x[layer]);
        draw_env_overlay_mesh(eleven_entry_batch_vertex_counts[i], eleven_entry_scrolled_vertex_position_tables[i],
                              eleven_entry_batch_colour_tables[i], batalia_scrolled_uvs, 1);
    }
}
extern int pair_offset_batch_input_pair_streams[];

extern int pair_offset_batch_packet_triplet_streams[];

extern IntPair batalia_mesh8_scroll_offset[] MACRO_ADDR;

/* Draws the third mesh. */
void draw_eight_entry_scrolled_texture_batch(int layer) {
    int i;
    for (i = 0; i < THIRD_MESH_PIECES; i++) {
        add_uv_scroll_offset(batalia_scrolled_uvs, pair_offset_batch_input_pair_streams[i],
                             pair_offset_batch_vertex_counts[i], &batalia_mesh8_scroll_offset[layer]);
        draw_env_overlay_mesh(pair_offset_batch_vertex_counts[i], pair_offset_batch_packet_triplet_streams[i],
                              pair_offset_batch_colour_tables[i], batalia_scrolled_uvs, 1);
    }
}


/* Multiplies the colours in `n` tables, with counts[i] colours each. With `flat` the colours become r, g, b times 255,
   and only the alpha keeps its own value. */
void scale_rgba_tables(int **tables, int n, int *counts, int flat, float r, float g, float b, float a) {
    int i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < counts[i]; j++) {
            int color = tables[i][j];
            int old_r = color & 0xFF;
            int old_g = (color & 0xFF00) >> 8;
            int old_b = ((unsigned)color >> 16) & 0xFF;
            int old_a = (unsigned)color >> 24;
            float new_r, new_g, new_b, new_a;
            if (flat == 0) {
                new_r = r * IntToFloat(old_r);
                new_g = g * IntToFloat(old_g);
                new_b = b * IntToFloat(old_b);
                new_a = a * IntToFloat(old_a);
            } else {
                new_r = r * 255.0f;
                new_g = g * 255.0f;
                new_b = b * 255.0f;
                new_a = a * IntToFloat(old_a);
            }
            tables[i][j] = (truncate_float_to_s32(new_a) << 24) + (truncate_float_to_s32(new_b) << 16) +
                           (truncate_float_to_s32(new_g) << 8) + truncate_float_to_s32(new_r);
        }
    }
}

extern float frame_delta_time MACRO_ADDR;

/* Two waves: adds the speeds to the phases (-1 to 1 is a full turn) and gives their sines times `scale`. */
void advance_wrapped_sine_pair(float *out, float *phase, float speed_x, float speed_y, float scale) {
    phase[0] += speed_x * frame_delta_time;
    if (phase[0] > 1.0f) {
        phase[0] -= 2.0f;
    }
    if (phase[0] < -1.0f) {
        phase[0] += 2.0f;
    }
    phase[1] += speed_y * frame_delta_time;
    if (phase[1] > 1.0f) {
        phase[1] -= 2.0f;
    }
    if (phase[1] < -1.0f) {
        phase[1] += 2.0f;
    }
    out[0] = FastSin(phase[0] * DEG(180)) * scale;
    out[1] = FastSin(phase[1] * DEG(180)) * scale;
}
typedef struct {
    float x, y;
} V2;
/* Each row is x and y. Both are 0 to 1 of the texture per second. */
extern V2 l08_scroll_pair_rates[];

/* Slides the texture of a layer of the first mesh. */
void advance_scroll_offsets(int layer) {
    *(float *)&batalia_uv_scroll[layer].a =
        *(float *)&batalia_uv_scroll[layer].a + l08_scroll_pair_rates[layer].x * frame_delta_time;
    if (*(float *)&batalia_uv_scroll[layer].a > 1.0f)
        *(float *)&batalia_uv_scroll[layer].a = *(float *)&batalia_uv_scroll[layer].a - 1.0f;
    if (*(float *)&batalia_uv_scroll[layer].a < -1.0f)
        *(float *)&batalia_uv_scroll[layer].a = *(float *)&batalia_uv_scroll[layer].a + 1.0f;
    *(float *)&batalia_uv_scroll[layer].b =
        *(float *)&batalia_uv_scroll[layer].b + l08_scroll_pair_rates[layer].y * frame_delta_time;
    if (*(float *)&batalia_uv_scroll[layer].b > 1.0f)
        *(float *)&batalia_uv_scroll[layer].b = *(float *)&batalia_uv_scroll[layer].b - 1.0f;
    if (*(float *)&batalia_uv_scroll[layer].b < -1.0f)
        *(float *)&batalia_uv_scroll[layer].b = *(float *)&batalia_uv_scroll[layer].b + 1.0f;
}
extern float scroll_entry_x_rates_gp SDATA(scroll_entry_x_rates_gp);
extern float scroll_speed_y[] MACRO_ADDR;
extern float scroll_pos_x_r[] __asm__("D_L08_00161EA0") MACRO_ADDR;
extern float scroll_pos_y[] MACRO_ADDR;

/* Slides the texture of a layer of the second mesh.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002937a0.c, FUN_L08_002f1378. */
void advance_scroll_entry(int layer) {
    float *offset;
    offset = &scroll_pos_x_r[layer * 2];
    *offset += (&scroll_entry_x_rates_gp)[layer * 2] * frame_delta_time;
    if (*offset > 1.0f)
        *offset -= 1.0f;
    if (*offset < -1.0f)
        *offset += 1.0f;
    offset = &scroll_pos_y[layer * 2];
    *offset += scroll_speed_y[layer * 2] * frame_delta_time;
    if (*offset > 1.0f)
        *offset -= 1.0f;
    if (*offset < -1.0f)
        *offset += 1.0f;
}


/* ---- Spark emitter ---- */

/* All speeds are per second. A particle goes from the start values to the end values. */
struct SparkEmitterVars {
    s32 start_color; /* 0x00 */
    s32 end_color; /* 0x04 */
    s32 in_ticks; /* 0x08 */
    s32 mid_ticks; /* 0x0C */
    s32 out_ticks; /* 0x10 */
    s32 interval; /* 0x14: frames between two particles */
    f32 start_speed; /* 0x18: the way it faces */
    f32 start_rise; /* 0x1C */
    f32 end_speed; /* 0x20 */
    f32 end_rise; /* 0x24 */
    f32 start_size; /* 0x28 */
    f32 end_size; /* 0x2C */
    f32 start_spread; /* 0x30: sideways */
    f32 end_spread; /* 0x34 */
    s32 use_defaults; /* 0x38: not 0: all but `timer` comes from the data of the level */
    s32 timer; /* 0x3C */
};

extern s32 spark_emitter_default_initial_spark_word_gp SDATA(spark_emitter_default_initial_spark_word_gp);
extern s32 spark_emitter_default_second_spark_word_gp SDATA(spark_emitter_default_second_spark_word_gp);
extern f32 spark_emitter_default_primary_z_increment_base_gp SDATA(spark_emitter_default_primary_z_increment_base_gp);
extern f32 spark_emitter_default_primary_magnitude_base_gp SDATA(spark_emitter_default_primary_magnitude_base_gp);
extern f32 spark_emitter_default_secondary_z_increment_base_gp
    SDATA(spark_emitter_default_secondary_z_increment_base_gp);
extern f32 spark_emitter_default_secondary_magnitude_base_gp SDATA(spark_emitter_default_secondary_magnitude_base_gp);
extern s32 spark_emitter_default_frame_count_base_gp SDATA(spark_emitter_default_frame_count_base_gp);
extern s32 spark_emitter_default_second_frame_count_base_gp SDATA(spark_emitter_default_second_frame_count_base_gp);
extern s32 spark_emitter_default_third_frame_count_base_gp SDATA(spark_emitter_default_third_frame_count_base_gp);
extern s32 spark_emitter_default_timer_reset_gp SDATA(spark_emitter_default_timer_reset_gp);
extern f32 spark_emitter_default_primary_motion_w_gp SDATA(spark_emitter_default_primary_motion_w_gp);
extern f32 spark_emitter_default_secondary_motion_w_gp SDATA(spark_emitter_default_secondary_motion_w_gp);
extern f32 spark_emitter_default_primary_spread_limit_gp SDATA(spark_emitter_default_primary_spread_limit_gp);
extern f32 spark_emitter_default_secondary_spread_limit_gp SDATA(spark_emitter_default_secondary_spread_limit_gp);

/* A place that throws sparks the way it faces (class 648), one after every `interval` frames. KEPT: a random number
   that nothing uses. BUG: with the defaults, x gets its second push where z should.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002937a0.c, FUN_L08_002f5830. */
void directional_spark_emitter_update(Moby *m) {
    f32 start[4], end[4], pos[4], side[4], matrix[16];
    struct SparkEmitterVars *v;
    s32 in_ticks, mid_ticks, out_ticks;

    v = (struct SparkEmitterVars *)m->pvars;
    if (fast_dec_timer(&v->timer) == 0)
        return;
    if (v->use_defaults != 0) {
        v->timer = (spark_emitter_default_timer_reset_gp);
        euler_to_matrix(matrix, &m->rot);
        qcopy(pos, &m->pos);
        pos[0] += random_float_between(-0.05f, 0.05f);
        pos[1] += random_float_between(-0.05f, 0.05f);
        pos[0] += random_float_between(-0.05f, 0.05f);
        random_float_between(-DEG(10), DEG(10));
        vec_scale_to_length(start, matrix,
                            random_float_between(spark_emitter_default_primary_magnitude_base_gp,
                                                 spark_emitter_default_primary_magnitude_base_gp * 1.2f) *
                                g_frame_time);
        vec_scale_to_length(side, matrix + 4,
                            random_float_between(-spark_emitter_default_primary_spread_limit_gp,
                                                 spark_emitter_default_primary_spread_limit_gp) *
                                g_frame_time);
        FastVecAdd(start, start, side);
        start[2] += random_float_between(spark_emitter_default_primary_z_increment_base_gp,
                                         spark_emitter_default_primary_z_increment_base_gp * 1.2f) *
                    g_frame_time;
        qcopy(end, start);
        vec_scale_to_length(end, matrix,
                            random_float_between(spark_emitter_default_secondary_magnitude_base_gp,
                                                 spark_emitter_default_secondary_magnitude_base_gp * 1.5f) *
                                g_frame_time);
        vec_scale_to_length(side, matrix + 4,
                            random_float_between(-spark_emitter_default_secondary_spread_limit_gp,
                                                 spark_emitter_default_secondary_spread_limit_gp) *
                                g_frame_time);
        FastVecAdd(end, end, side);
        end[2] += random_float_between(spark_emitter_default_secondary_z_increment_base_gp,
                                       spark_emitter_default_secondary_z_increment_base_gp * 1.5f) *
                  g_frame_time;
        start[3] = (spark_emitter_default_primary_motion_w_gp);
        end[3] = (spark_emitter_default_secondary_motion_w_gp);
        in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(
            (f32)spark_emitter_default_frame_count_base_gp, (f32)spark_emitter_default_frame_count_base_gp * 1.2f)));
        mid_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
            random_float_between((f32)spark_emitter_default_second_frame_count_base_gp,
                                 (f32)spark_emitter_default_second_frame_count_base_gp * 1.2f)));
        out_ticks = truncate_float_to_s32(
            scale_by_frame_scale_sq(random_float_between((f32)spark_emitter_default_third_frame_count_base_gp,
                                                         (f32)spark_emitter_default_third_frame_count_base_gp * 1.2f)));
        PartType02Spawn(pos, start, end, spark_emitter_default_initial_spark_word_gp,
                        spark_emitter_default_second_spark_word_gp, in_ticks, mid_ticks, out_ticks, -1);
    } else {
        v->timer = v->interval;
        euler_to_matrix(matrix, &m->rot);
        qcopy(pos, &m->pos);
        pos[0] += random_float_between(-0.05f, 0.05f);
        pos[1] += random_float_between(-0.05f, 0.05f);
        pos[2] += random_float_between(-0.05f, 0.05f);
        random_float_between(-DEG(10), DEG(10));
        vec_scale_to_length(start, matrix, random_float_between(v->start_speed, v->start_speed * 1.2f) * g_frame_time);
        vec_scale_to_length(side, matrix + 4, random_float_between(-v->start_spread, v->start_spread) * g_frame_time);
        FastVecAdd(start, start, side);
        start[2] += random_float_between(v->start_rise, v->start_rise * 1.2f) * g_frame_time;
        qcopy(end, start);
        vec_scale_to_length(end, matrix, random_float_between(v->end_speed, v->end_speed * 1.5f) * g_frame_time);
        vec_scale_to_length(side, matrix + 4, random_float_between(-v->end_spread, v->end_spread) * g_frame_time);
        FastVecAdd(end, end, side);
        end[2] += random_float_between(v->end_rise, v->end_rise * 1.5f) * g_frame_time;
        start[3] = v->start_size;
        end[3] = v->end_size;
        in_ticks = truncate_float_to_s32(
            scale_by_frame_scale_sq(random_float_between((f32)v->in_ticks, (f32)v->in_ticks * 1.2f)));
        mid_ticks = truncate_float_to_s32(
            scale_by_frame_scale_sq(random_float_between((f32)v->mid_ticks, (f32)v->mid_ticks * 1.2f)));
        out_ticks = truncate_float_to_s32(
            scale_by_frame_scale_sq(random_float_between((f32)v->out_ticks, (f32)v->out_ticks * 1.2f)));
        PartType02Spawn(pos, start, end, v->start_color, v->end_color, in_ticks, mid_ticks, out_ticks, -1);
    }
}
/* ---- Paratrooper ---- */

extern int batalia_game_mode MACRO_ADDR;
extern char paratrooper_invalid_wake_path_format[], paratrooper_invalid_jump_path_format[];
extern char *batalia_coll_hit_moby NOT_SDA;
extern float batalia_frame_cpu_load MACRO_ADDR;
extern float batalia_draw_frame_load MACRO_ADDR;
extern float draw_load_gp SDATA(D_L08_0015F6B8); /* batalia_draw_frame_load. KEPT: from $gp */
extern float paratrooper_shot_speed SDATA(paratrooper_shot_speed);
extern float paratrooper_shot_drop_step SDATA(paratrooper_shot_drop_step);
extern int paratrooper_fire_delay SDATA(paratrooper_fire_delay);
extern int paratrooper_max_hops SDATA(paratrooper_max_hops);
extern float paratrooper_melee_range SDATA(paratrooper_melee_range);
extern float paratrooper_hop_height SDATA(paratrooper_hop_height);
extern float paratrooper_shove_dist SDATA(paratrooper_shove_dist);
extern float paratrooper_shove_rate SDATA(paratrooper_shove_rate);
extern float batalia_zero_vec[4] MACRO_ADDR;


extern float SteerAngleWithVelocity_v(void *, float, void *, float, float, float) __asm__("func_L00_0025CE58");


extern char *spawn_fire_bolt(char *pos, char *dir, int a2, int a3, int a4, int a5);
extern void update_blarg_paratrooper_damage_and_state(Moby *m);

typedef struct ParatrooperVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Knockback knockback; /* 0x70 */
    MobyWalk walk; /* 0xD0 */
    TargetLock lock; /* 0x120 */
    Manip head; /* 0x170: 2.5 times as big as the model has it */
    u8 pad_1B0[16];
    Vec4 jump_start; /* 0x1C0 */
    s32 sight_path; /* 0x1D0: the edge of the place where it sees targets. All three are numbers in the paths of the level */
    s32 jump_path; /* 0x1D4: its two points are where it stands to fire; it jumps from one to the other */
    s16 alarm_timer; /* 0x1D8: after a Taunter called it; while it runs, it sees 6 further */
    s16 jumps; /* 0x1DA: since it rested */
    f32 sight_range; /* 0x1DC */
    f32 turn_velocity; /* 0x1E0 */
    f32 base_range; /* 0x1E4: sight_range without the alarm */
    f32 shot_reach; /* 0x1E8: how far the next bolt goes while it falls 1 */
    s32 shot_timer; /* 0x1EC */
    s32 wait_timer; /* 0x1F0 */
    s32 point; /* 0x1F4: of the path it uses */
    Moby *gun; /* 0x1F8 */
    s32 patrol_path; /* 0x1FC: -1 none */
    u8 pad_200[12];
    s16 direction; /* 0x20C: 1 or -1, how it goes along patrol_path */
    s16 shots; /* 0x20E: 0 to 4, starts again */
} ParatrooperVars;

/* Moby.state of the paratrooper */
enum ParatrooperState {
    PARATROOPER_STARTS = 0,
    PARATROOPER_PATROLS = 1,
    PARATROOPER_GOES_TO_JUMP = 2, /* to the nearer point of jump_path */
    PARATROOPER_WAITS = 3, /* on it */
    PARATROOPER_JUMPS = 4, /* to the other one */
    PARATROOPER_FIRES = 5,
    PARATROOPER_GOES_BACK = 6, /* to the first point of jump_path. Nothing here starts it */
    PARATROOPER_STRIKES = 7,
    PARATROOPER_CHEERS = 8, /* the hero dies */
    PARATROOPER_RESTS = 9,
    PARATROOPER_THROWN = 10,
    PARATROOPER_DIES = 11
};

/* Animations of the paratrooper. What 10 and 14 look like is assumed. */
enum ParatrooperAnim {
    PARATROOPER_ANIM_STAND = 0,
    PARATROOPER_ANIM_STAND_2 = 1,
    PARATROOPER_ANIM_WALK = 2,
    PARATROOPER_ANIM_FIRE = 6,
    PARATROOPER_ANIM_THROWN = 8,
    PARATROOPER_ANIM_REST = 10,
    PARATROOPER_ANIM_DIE = 12,
    PARATROOPER_ANIM_STRIKE = 13,
    PARATROOPER_ANIM_CHEER = 14,
    PARATROOPER_ANIM_JUMP_LEFT = 16,
    PARATROOPER_ANIM_JUMP_RIGHT = 18
};

#define PARATROOPER_PIECE 1692 /* and the next two classes */
#define PATH_POINT(path, i) ((path) + 16 + (i) * 16) /* KEPT: by bytes */

/* The Blarg paratrooper of Batalia and Gaspar. It patrols, and goes to one of its two firing places when it sees a
   target. There it waits, jumps to the other place, and fires bolts whose reach grows from shot to shot, so that they
   come nearer to the target along the ground. After more than paratrooper_max_hops jumps it rests. It strikes who comes
   near. A hit throws it, and the last one breaks it into three pieces. One that turned into a chicken (info.morph is 2)
   deletes itself. */
void blarg_paratrooper_update(Moby *m) {
    ParatrooperVars *d = (ParatrooperVars *)m->pvars;
    char *path;
    Moby *target;
    Hero *hero;
    float pos[4] __attribute__((aligned(16)));
    float dir[4] __attribute__((aligned(16)));
    HitInfo hit __attribute__((aligned(16)));
    if (m->visible == 0 && fast_vec_dist(&m->pos, batalia_camera_pos) > 40.0f)
        return;
    apply_big_head_cheat(2.5f, m, 6, &d->head);
    if (m->visible != 0 && fast_vec_dist(&m->pos, batalia_camera_pos) < 29.0f) {
        set_ground_height_band(m);
        m->shadow_range = 23;
    }
    if (batalia_game_mode == GAME_MODE_CUTSCENE)
        return;
    path = 0;
    update_blarg_paratrooper_damage_and_state(m);
    target = d->lock.moby;
    if (d->patrol_path != -1)
        path = l08_paths[d->patrol_path];
    hero = &g_hero;
    if (hero->state.current == HERO_STATE_DYING && hero->state_timer < scale_ticks(30) &&
        m->state != PARATROOPER_CHEERS && m->state != PARATROOPER_THROWN && m->state != PARATROOPER_JUMPS &&
        m->state != PARATROOPER_DIES && vec_distance_xy(&m->pos, &hero->motion.pos) < 25.0f &&
        !random_integer_below(49)) {
        if (m->next_seq != PARATROOPER_ANIM_CHEER)
            MobyBlendAnimation(m, PARATROOPER_ANIM_CHEER, 0, scale_ticks(11));
        m->state = PARATROOPER_CHEERS;
    }
    if (m->state != PARATROOPER_STARTS && d->info.morph == 2) {
        DeleteMoby(m);
        if (d->gun)
            DeleteMoby(d->gun);
        return;
    }
    switch (m->state) {
        case PARATROOPER_STARTS: {
            float turn_rate;
            d->info.wrench_sound = 0;
            d->info.weight = 1;
            d->info.morph = 1;
            d->info.health = 2.0f;
            d->info.max_health = 2;
            d->info.look_range = truncate_float_to_s32(15.0f);
            d->info.look_height = truncate_float_to_s32(12.0f);
            if (d->sight_path == -1) {
                STUB_printf(paratrooper_invalid_wake_path_format, (short)m->save_id);
                goto delete_self;
            }
            if (d->jump_path == -1) {
                STUB_printf(paratrooper_invalid_jump_path_format, (short)m->save_id);
                goto delete_self;
            }
            MoveCtl_Init(&d->walk);
            d->walk.max_step_up = 0.5f;
            d->walk.max_step_down = 0.5f;
            d->walk.radius = truncate_float_to_s32(512.0f);
            turn_rate = g_frame_time_sq * DEG(400);
            d->walk.turn_damping = d->walk.turn_accel = turn_rate;
            d->walk.turn_max = g_frame_time * DEG(500);
            d->walk.walk_angle = DEG(20);
            d->walk.arrive_distance = 0.2f;
            if (rand() & 1)
                m->flags |= MOBY_MIRRORED;
            qcopy(&m->pos, PATH_POINT(l08_paths[d->jump_path], 0));
            if (path) {
                int index;
                short direction;
                d->direction = 2 * (rand() & 1) - 1;
                index = select_point_index_by_distance(&m->pos, path, 0.0f) + d->direction;
                direction = d->direction;
                d->point = index;
                if (index >= *(int *)path || index < 0) {
                    d->direction = -direction;
                    d->point = index + 2 * d->direction;
                }
                if (m->next_seq != PARATROOPER_ANIM_WALK)
                    MobyBlendAnimation(m, PARATROOPER_ANIM_WALK, 0, rand() % 4 + 7);
                m->state = PARATROOPER_PATROLS;
            } else
                m->state = PARATROOPER_WAITS;
            d->jumps = 0;
            break;
        }
        case PARATROOPER_PATROLS:
            if (vec_distance_xy(&m->pos, PATH_POINT(path, d->point)) < d->walk.speed) {
                short direction = d->direction;
                int index = d->point + direction;
                d->point = index;
                if (index >= *(int *)path || index < 0) {
                    d->walk.speed = 0.0f;
                    d->direction = -direction;
                    d->point = index + 2 * d->direction;
                }
            }
            ClassifyTargetInCone(m, &d->walk, PATH_POINT(path, d->point), pos);
            if (target && d->lock.result != LOCK_NONE && fast_dec_timer(&d->wait_timer)) {
                d->point = select_point_index_by_distance(&m->pos, l08_paths[d->jump_path], 0.0f);
                m->state = PARATROOPER_GOES_TO_JUMP;
            }
            break;
        case PARATROOPER_GOES_TO_JUMP: {
            float distance;
            d->point = select_point_index_by_distance(&m->pos, l08_paths[d->jump_path], 0.0f);
            distance = vec_distance_xy(&m->pos, PATH_POINT(l08_paths[d->jump_path], d->point));
            if (distance < 1.0f || distance < d->walk.speed) {
                d->walk.speed = 0.0f;
                m->state = PARATROOPER_WAITS;
            } else {
                ClassifyTargetInCone(m, &d->walk, PATH_POINT(l08_paths[d->jump_path], d->point), pos);
                if (m->next_seq != PARATROOPER_ANIM_WALK)
                    MobyBlendAnimation(m, PARATROOPER_ANIM_WALK, 0, rand() % 4 + 7);
            }
            break;
        }
        case PARATROOPER_WAITS: {
            float *rotation = &m->rot.z;
            float heading;
            float frame;
            heading = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            SteerAngleWithVelocity_v(rotation, heading, &d->turn_velocity, g_frame_time_sq * DEG(500),
                                     g_frame_time_sq * DEG(500), g_frame_time * DEG(720));
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                int oldanim = m->next_seq;
                if (oldanim != (rand() & 1)) {
                    int newanim = rand() & 1;
                    int ticks = scale_ticks(7);
                    MobyBlendAnimation(m, newanim, 0, ticks + rand() % 7);
                }
            }
            if (paratrooper_max_hops < d->jumps) {
                d->jumps = 0;
                if (m->next_seq != PARATROOPER_ANIM_REST) {
                    int ticks = scale_ticks(7);
                    MobyBlendAnimation(m, PARATROOPER_ANIM_REST, 2, ticks + random_int_between(0, scale_ticks(5)));
                }
                m->state = PARATROOPER_RESTS;
            } else if (target) {
                if (d->lock.result != LOCK_NONE && fast_dec_timer(&d->wait_timer)) {
                    qcopy(&d->jump_start, &m->pos);
                    d->point = (d->point + 1) & 1;
                    m->state = PARATROOPER_JUMPS;
                    FastVecSub(pos, PATH_POINT(l08_paths[d->jump_path], d->point), &m->pos);
                    if (FastVecDot(&m->rot_row1, pos) < 0.0f) {
                        if (m->next_seq != PARATROOPER_ANIM_JUMP_RIGHT)
                            MobyBlendAnimation(m, PARATROOPER_ANIM_JUMP_RIGHT, 0, scale_ticks(5));
                    } else if (m->next_seq != PARATROOPER_ANIM_JUMP_LEFT)
                        MobyBlendAnimation(m, PARATROOPER_ANIM_JUMP_LEFT, 0, scale_ticks(5));
                } else if (target && vec_distance_xy(&m->pos, &target->pos) < paratrooper_melee_range) {
                    m->state = PARATROOPER_STRIKES;
                    if (m->next_seq != PARATROOPER_ANIM_STRIKE)
                        MobyBlendAnimation(m, PARATROOPER_ANIM_STRIKE, 0, scale_ticks(10));
                }
            }
            break;
        }
        case PARATROOPER_JUMPS: {
            float *rotation = &m->rot.z;
            float heading;
            float frame;
            heading = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            SteerAngleWithVelocity_v(rotation, heading, &d->turn_velocity, g_frame_time_sq * DEG(500),
                                     g_frame_time_sq * DEG(500), g_frame_time * DEG(720));
            frame = get_moby_anim_frame(m);
            if (frame > 12.0f && frame < 23.0f && m->seq == m->next_seq) {
                float t = 1.0f - (23.0f - frame) / 11.0f;
                float x;
                if (t > 1.0f)
                    t = 1.0f;
                else if (t < 0.0f)
                    t = 0.0f;
                lerp_vector(pos, &d->jump_start, PATH_POINT(l08_paths[d->jump_path], d->point), t);
                x = 2.0f * (t - 0.5f);
                pos[2] += paratrooper_hop_height * (1.0f - x * x);
                qcopy(&m->pos, pos);
            } else if (m->anim_flags & MOBY_ANIM_LOOPED) {
                qcopy(pos, &m->pos);
                qcopy(dir, &target->pos);
                pos[2] += 1.0f;
                dir[2] += 0.75f;
                coll_line(pos, dir, 0, m, 0);
                if (paratrooper_max_hops < d->jumps) {
                    d->jumps = 0;
                    if (m->next_seq != PARATROOPER_ANIM_REST) {
                        MobyBlendAnimation(m, PARATROOPER_ANIM_REST, 2, rand() % 4 + 5);
                    }
                    m->state = PARATROOPER_RESTS;
                } else if (vec_distance_xy(&m->pos, &target->pos) < paratrooper_melee_range) {
                    goto melee_state;
                } else if (batalia_coll_hit_moby != target) {
                    m->state = PARATROOPER_WAITS;
                    if (m->next_seq != PARATROOPER_ANIM_STAND)
                        MobyBlendAnimation(m, PARATROOPER_ANIM_STAND, 0, scale_ticks(5));
                    d->wait_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(45.0f, 90.0f)));
                } else {
                    d->shot_reach = 1.0f;
                    m->state = PARATROOPER_FIRES;
                    d->shots = 0;
                    if (m->next_seq != PARATROOPER_ANIM_FIRE)
                        MobyBlendAnimation(m, PARATROOPER_ANIM_FIRE, 0, scale_ticks(10));
                }
            }
            break;
        }
        case PARATROOPER_FIRES:
            if (vec_distance_xy(&m->pos, &target->pos) < paratrooper_melee_range) {
                m->state = PARATROOPER_STRIKES;
                d->shot_timer = 0;
                if (m->next_seq == PARATROOPER_ANIM_STRIKE)
                    break;
                goto animate_melee;
            } else if (fast_dec_timer(&d->shot_timer)) {
                d->shot_timer = scale_ticks(paratrooper_fire_delay +
                                            truncate_float_to_s32(draw_load_gp * 1.3f + batalia_frame_cpu_load));
                d->shot_reach += paratrooper_shot_drop_step;
                if ((batalia_draw_frame_load < 0.8f && batalia_frame_cpu_load < 0.8f) ||
                    !((*(unsigned short *)&d->shots) & 1)) {
                    char *shot;
                    moby_point_position(d->gun, 0, pos);
                    dir[0] = FastCos(m->rot.z) * (paratrooper_shot_speed * g_frame_time);
                    dir[1] = FastSin(m->rot.z) * (paratrooper_shot_speed * g_frame_time);
                    dir[2] = 0.0f;
                    dir[2] = (-1.0f / d->shot_reach) * (paratrooper_shot_speed * g_frame_time);
                    shot = spawn_fire_bolt(dir, pos, m, target, scale_ticks(180), d->shots);
                    if (shot)
                        ((Moby *)shot)->scale *= 1.7f;
                }
                d->shots = (*(unsigned short *)&d->shots) + 1;
                if (d->shots >= 5)
                    d->shots = 0;
                if (d->shot_reach > 20.0f) {
                    qcopy(&d->jump_start, &m->pos);
                    (*(unsigned short *)&d->jumps)++;
                    d->point = (d->point + 1) & 1;
                    m->state = PARATROOPER_JUMPS;
                    FastVecSub(pos, PATH_POINT(l08_paths[d->jump_path], d->point), &m->pos);
                    if (FastVecDot(&m->rot_row1, pos) < 0.0f) {
                        if (m->next_seq != PARATROOPER_ANIM_JUMP_RIGHT)
                            MobyBlendAnimation(m, PARATROOPER_ANIM_JUMP_RIGHT, 0, scale_ticks(5));
                    } else if (m->next_seq != PARATROOPER_ANIM_JUMP_LEFT)
                        MobyBlendAnimation(m, PARATROOPER_ANIM_JUMP_LEFT, 0, scale_ticks(5));
                }
            }
            break;
        case PARATROOPER_GOES_BACK: {
            float *rotation = &m->rot.z;
            float heading;
            float frame;
            heading = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            SteerAngleWithVelocity_v(rotation, heading, &d->turn_velocity, g_frame_time_sq * DEG(500),
                                     g_frame_time_sq * DEG(500), g_frame_time * DEG(720));
            frame = get_moby_anim_frame(m);
            if (frame > 12.0f && frame < 23.0f && m->anim_time == 0.0f) {
                FastVecSub(pos, PATH_POINT(l08_paths[d->jump_path], 0), &m->pos);
                ClampVectorLength(pos, g_frame_time * 24.0f);
                MoveMobyWithCollision(m, pos, paratrooper_shove_dist, paratrooper_shove_rate, 0.0f, 0);
            } else if (m->anim_flags & MOBY_ANIM_LOOPED) {
                d->wait_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(45.0f, 90.0f)));
                m->state = PARATROOPER_WAITS;
                if (m->next_seq != PARATROOPER_ANIM_STAND)
                    MobyBlendAnimation(m, PARATROOPER_ANIM_STAND, 0, scale_ticks(10));
            }
            break;
        }
        case PARATROOPER_STRIKES: {
            float *rotation = &m->rot.z;
            float heading;
            float frame;
            heading = fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y);
            SteerAngleWithVelocity_v(rotation, heading, &d->turn_velocity, g_frame_time_sq * DEG(500),
                                     g_frame_time_sq * DEG(500), g_frame_time * DEG(720));
            frame = get_moby_anim_frame(m);
            if (frame > 16.5f && frame < 20.0f) {
                moby_point_position(m, 4, pos);
                FastVecSub(dir, pos, &m->pos);
                dir[2] = 0.0f;
                vec_scale_to_length(dir, dir, 1.0f);
                dir[2] = 1.0f;
                pos[2] -= 0.25f;
                make_hit_descriptor(&hit, m, HIT_HURTS_HERO, 1.0f, dir);
                coll_sphere_mobys(0.8f, pos, 0, m, &hit);
            }
            if (m->anim_flags & MOBY_ANIM_LOOPED)
                m->state = PARATROOPER_GOES_TO_JUMP;
            break;
        }
        case PARATROOPER_CHEERS:
        case PARATROOPER_RESTS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = PARATROOPER_WAITS;
                if (m->next_seq != PARATROOPER_ANIM_STAND)
                    MobyBlendAnimation(m, PARATROOPER_ANIM_STAND, 0, scale_ticks(10));
            }
            break;
        case PARATROOPER_THROWN: {
            int flags = step_moby_motion(m, &d->knockback);
            if (flags & KNOCK_ANIM_ENDED) {
                if (vec_distance_xy(&m->pos, &target->pos) < paratrooper_melee_range) {
                melee_state:
                    m->state = PARATROOPER_STRIKES;
                    if (m->next_seq != PARATROOPER_ANIM_STRIKE) {
                    animate_melee:
                        MobyBlendAnimation(m, PARATROOPER_ANIM_STRIKE, 0, rand() % 4 + 8);
                    }
                } else {
                    d->shot_reach = 1.0f;
                    m->state = PARATROOPER_FIRES;
                    d->shots = 0;
                    if (m->next_seq != PARATROOPER_ANIM_FIRE) {
                        int ticks = scale_ticks(10);
                        MobyBlendAnimation(m, PARATROOPER_ANIM_FIRE, 0, ticks + random_int_between(0, scale_ticks(7)));
                    }
                }
            } else if (flags & (KNOCK_LOST | KNOCK_NEVER)) {
            delete_self:
                DeleteMoby(m);
            }
        } break;
        case PARATROOPER_DIES:
            if (step_moby_motion(m, &d->knockback) & (KNOCK_LOST | KNOCK_ANIM_ENDED | KNOCK_NEVER)) {
                float *color;
                void *rotation;
                clear_u64_value(pos);
                color = batalia_zero_vec;
                SetDeathBits(m, 0, -1);
                spawn_small_explosion(m, &m->pos, 0, 0.5f, 13.0f);
                rotation = &m->rot;
                SpawnBreakFragment(m, PARATROOPER_PIECE, &m->pos, rotation, 0, 0, 0.0f, color, color, color);
                SpawnBreakFragment(m, PARATROOPER_PIECE + 1, &m->pos, rotation, 0, 0, 0.0f, color, color, color);
                SpawnBreakFragment(m, PARATROOPER_PIECE + 2, &m->pos, rotation, 0, 0, 0.0f, color, color, color);
                DeleteMoby(m);
                if (d->gun)
                    DeleteMoby(d->gun);
            }
            break;
    }
}

extern int FindNearestEligibleMoby_v(char *, void *, float, int, int, void *, int) __asm__("func_L00_00260FB0");

extern float l08_paratrooper_model_scale_multiplier SDATA(l08_paratrooper_model_scale_multiplier);
extern float paratrooper_move_speed SDATA(paratrooper_move_speed);
extern float paratrooper_knock_gravity SDATA(paratrooper_knock_gravity);
extern float l08_paratrooper_recovery_knockback_xy_speed SDATA(l08_paratrooper_recovery_knockback_xy_speed);
extern float l08_paratrooper_death_knockback_xy_speed SDATA(l08_paratrooper_death_knockback_xy_speed);
extern float l08_paratrooper_death_knockback_z_speed SDATA(l08_paratrooper_death_knockback_z_speed);
extern char hero_globals_base[] NOT_SDA;

/* The part of the paratrooper's frame that is the same in all states: its gun, which is a moby of its own in its hand
   (joint 4), the hits on it, and its target. The wrench always throws it. One frame in four it looks for the target, in
   the place its sight_path goes around and at most 3 higher or lower. */
/* FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
void update_blarg_paratrooper_damage_and_state(Moby *m) {
    ParatrooperVars *d;
    char *p, *hit, *gun, *t;
    float place[4];
    float joint[16];
    float damage, throw_yaw, death_yaw;
    int hit_result, response, radius, state;
    float value, distance, ground, from_x, from_y;

    d = (ParatrooperVars *)m->pvars;
    if (m->state == PARATROOPER_STARTS)
        return;
    {
        float t = paratrooper_move_speed * g_frame_time;
        m->scale = m->pclass->scale * l08_paratrooper_model_scale_multiplier;
        d->walk.max_speed = t;
    }

    if (d->gun == 0) {
        t = CreateMoby(MOBY_CLASS_PARATROOPER_GUN);
        d->gun = t;
        if (t != 0) {
            ((Moby *)t)->draw_dist = 64;
            d->gun->update_dist = 64;
            d->gun->visible = 1;
            d->gun->flags |= MOBY_OWN_MATRIX;
            moby_point_position(m, 4, place);
            qcopy(&d->gun->pos, place);
        }
        m->flags |= MOBY_IS_TARGET;
    } else {
        moby_point_position(m, 4, place);
        get_moby_joint_matrix_in_level(m, 4, (char *)joint);
        copy_matrix3x4(&d->gun->rot_row0, joint);
        gun = d->gun;
        qcopy(&((Moby *)gun)->pos, place);
        moby_build_matrix(gun);
    }

    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &d->info.health, 0, &hit_result, &damage, 0, 4);
    if (hit_result != HIT_RESULT_NONE && m->state != PARATROOPER_DIES) {
        {
            float t = d->info.health - damage;
            d->info.health = t;
            if (((Moby *)((HitMessage *)hit)->source)->oclass == MOBY_CLASS_WRENCH)
                response = HIT_THROWS;
            if (t <= 0.0f)
                response = HIT_KILLS;
        }

        radius = truncate_float_to_s32(512.0f);
        {
            float t = paratrooper_knock_gravity * g_frame_time_sq;
            d->knockback.radius = radius;
            d->knockback.height = 0.5f;
            d->knockback.flags = 0x8 | 0x1;
            d->knockback.gravity = t;
        }
        d->knockback.unk_3D = 0;

        if ((unsigned)response < HIT_AGAIN_WEAK_SHOT) {
            switch (response) {
                case HIT_NOTHING:
                case HIT_IGNORED:
                    break;
                case HIT_FLASHES:
                case HIT_FLASHES_TARGET:
                    d->color_fade.color[0] = 250;
                    break;
                case HIT_THROWS:
                case HIT_THROWS_UP:
                case HIT_THROWS_FAR:
                case HIT_DROPS:
                case HIT_SHAKES:
                case HIT_SHAKES_UP: {
                    float a0 = l08_paratrooper_recovery_knockback_xy_speed * g_frame_time;
                    float a1 = g_frame_time * 3.0f;
                    d->knockback.speed = a0;
                    d->knockback.rise_speed = a1;
                    d->knockback.top_anim_time = 5.0f;
                    d->knockback.land_anim_time = 10.0f;
                }
                    {
                        Moby *source = (Moby *)((HitMessage *)hit)->source;
                        from_x = m->pos.x - source->pos.x;
                        from_y = m->pos.y - source->pos.y;
                    }
                    value = fast_atan2(from_x, from_y);
                    *(VecQuad *)place = *(VecQuad *)&((HitMessage *)hit)->push;
                    throw_yaw = value;
                    split_hit_push(place, &throw_yaw, &d->knockback.speed, &d->knockback.rise_speed);
                    InitKnockback(m, &d->knockback, throw_yaw, PARATROOPER_ANIM_THROWN, 1, 0);
                    m->state = PARATROOPER_THROWN;
                    d->color_fade.color[0] = 120;
                    break;
                case HIT_KILLS:
                case HIT_KILLS_AND_THROWS: {
                    float k16 = 16.0f;
                    float x4 = paratrooper_knock_gravity;
                    float x2 = l08_paratrooper_death_knockback_xy_speed;
                    float x1 = l08_paratrooper_death_knockback_z_speed;
                    float a3, a4, a2, a1;
                    m->flags &= ~MOBY_IS_TARGET;
                    a3 = g_frame_time;
                    a4 = x4 * g_frame_time_sq;
                    a2 = x2 * a3;
                    a1 = x1 * a3;
                    d->knockback.height = 0.25f;
                    d->knockback.rise_speed = a1;
                    d->knockback.gravity = a4;
                    d->knockback.speed = a2;
                    d->knockback.top_anim_time = 11.0f;
                    d->knockback.land_anim_time = k16;
                    d->knockback.radius = 512;
                }
                    {
                        Moby *source = (Moby *)((HitMessage *)hit)->source;
                        from_x = m->pos.x - source->pos.x;
                        from_y = m->pos.y - source->pos.y;
                    }
                    value = fast_atan2(from_x, from_y);
                    *(VecQuad *)place = *(VecQuad *)&((HitMessage *)hit)->push;
                    death_yaw = value;
                    split_hit_push(place, &death_yaw, &d->knockback.speed, &d->knockback.rise_speed);
                    InitKnockback(m, &d->knockback, death_yaw, PARATROOPER_ANIM_DIE, 1, 0);
                    m->state = PARATROOPER_DIES;
                    d->color_fade.color[0] = 240;
                    spawn_randomized_bolt_drop(m, 2, 3, 0, -1);
                    break;
                default:
                    break;
            }
        }
        StartColorFade(m, &d->color_fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &d->color_fade);

    if (d->info.taunter != 0) {
        value = random_float_between(180.0f, 240.0f);
        value = scale_by_frame_scale_sq(value);
        d->alarm_timer = (short)truncate_float_to_s32(value);
        d->info.taunter = 0;
    }
    FastDecTimer(&d->alarm_timer);
    if (d->alarm_timer != 0)
        d->sight_range = d->base_range + 6.0f;
    else
        d->sight_range = d->base_range;

    if (random_integer_below(4) == 0) {
        {
            LevelPath *place_path = (LevelPath *)l08_paths[d->sight_path];
            response = FindNearestEligibleMoby_v(m, d->lock.pos.f, d->sight_range, 0, 0, place_path->points,
                                                 place_path->count);
        }
        if (response != LOCK_NONE) {
            distance = vec_distance_xy(&m->pos, d->lock.pos.f);
            if (d->sight_range < distance || 3.0f < absolute_float(m->pos.z - d->lock.pos.f[2]))
                d->lock.result = LOCK_NONE;
        }
    } else {
        p = d->lock.moby;
        if (p != 0 && ((Moby *)p)->state != MOBY_FREE && ((Moby *)p)->state != MOBY_DELETED) {
            qcopy(d->lock.pos.f, &((Moby *)p)->pos);
        } else {
            d->lock.moby = 0;
            d->lock.result = LOCK_NONE;
        }
    }
    if (*(int *)&d->lock.moby == 0)
        *(int *)&d->lock.moby = *(int *)&g_hero.moby;

    state = m->state;
    if (state == PARATROOPER_STARTS || state == PARATROOPER_FIRES || state == PARATROOPER_STRIKES ||
        state == PARATROOPER_JUMPS) {
        ground = probe_ground_height(&m->pos, 0, 0.5f);
        if (ground < m->pos.z)
            m->pos.z = ground;
    }
}

/* ---- Fire bolt ---- */

struct FireBoltVars {
    Vec4A vel; /* 0x00: per frame */
    s32 owner; /* 0x10: the moby that fired it */
    Moby *target; /* 0x14: the bolt ends when that is gone */
    s32 life; /* 0x18: frames left */
    u8 pad_1C[12];
    s32 unk_28; /* 0x28: only set to 0 */
    s32 shot; /* 0x2C: ParatrooperVars.shots. Number 1 always ends with the bright explosion */
};

#define FIRE_BOLT_FLASH 0x6F00AFFF /* yellow */

enum FireBoltState { FIRE_BOLT_FLIES = 1, FIRE_BOLT_ENDS = 2 };

/* Fires a fire bolt (class 1292). `life` is scaled already by who calls, so it is scaled
   twice; it matters only in PAL. 0 when no moby is free. */
/* FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
char *spawn_fire_bolt(char *velocity, char *pos, int owner, int target, int life, int shot) {
    Moby *m = CreateMoby(MOBY_CLASS_FIRE_BOLT);
    if (m != 0) {
        struct FireBoltVars *d;
        m->update_dist = 255;
        m->draw_dist = 126;
        d = (struct FireBoltVars *)m->pvars;
        m->visible = 1;
        m->state = FIRE_BOLT_FLIES;
        qcopy(&m->pos, pos);
        qcopy(&d->vel, velocity);
        d->life = scale_ticks(life);
        d->owner = owner;
        *(int *)&d->target = target;
        d->shot = shot;
        d->unk_28 = 0;
        m->rot.z = fast_atan2(*(float *)((char *)d), d->vel.y);
        m->rot.y = -fast_atan2(vector_length_xy(&d->vel), d->vel.z);
        moby_build_matrix(m);
    }
    return m;
}
extern char batalia_coll_hit[];

/* Flies a fire bolt until it hits something, its time is over or its target is gone; then it explodes. When the last
   frame took too long (the *_load are parts of a frame), it leaves no trail and the explosion has no light.
   `off` is where the trail starts: add_vectors adds to its second argument, and leaves `tmp` alone. */
void fire_bolt_update(Moby *m) {
    struct FireBoltVars *d = (struct FireBoltVars *)m->pvars;
    float prev[4];
    float sc[4];
    float off[4];
    float tmp[4];
    Moby *target;
    switch (m->state) {
        case FIRE_BOLT_FLIES:
            qcopy(prev, &m->pos);
            target = d->target;
            if (target == 0 || target->state == MOBY_FREE || target->state == MOBY_DELETED) {
                m->state = FIRE_BOLT_ENDS;
            }
            if (batalia_draw_frame_load < 0.9f && batalia_frame_cpu_load < 0.9f) {
                int a;
                float f = random_float_between(0.95f, 0.985f);
                FastVecScale(sc, &d->vel, f);
                vec_scale_to_length(off, &d->vel, -0.1f);
                add_vectors(tmp, off, &m->pos);
                a = scale_ticks(random_int_between(15, 20));
                spawn_growing_spark_particle(off, sc, FIRE_BOLT_FLASH, 255, a, 40,
                                             scale_ticks(random_int_between(7, 10)), 1);
            }
            FastVecAdd(&m->pos, &m->pos, &d->vel);
            if (coll_line(&m->pos, prev, COLL_BOTH_SIDES, d->owner, 0) != 0) {
                char *t = batalia_coll_hit;
                if (*(int *)(t + 24) != d->owner) {
                    if (*(int *)(t + 24) != 0) {
                        PostHitMessage(*(void **)(t + 24), (int)m, HIT_FROM_MOBY | HIT_HURTS_HERO, t + 32, ((char *)d),
                                       1.0f);
                    }
                    m->state = FIRE_BOLT_ENDS;
                }
            }
            if (fast_dec_timer(&d->life) != 0)
                m->state = FIRE_BOLT_ENDS;
            break;
        case FIRE_BOLT_ENDS:
            if ((batalia_draw_frame_load < 0.85f && batalia_frame_cpu_load < 0.85f) || d->shot == 1) {
                spawn_small_explosion(m, &m->pos, -1, 0.25f, 13.0f);
            } else {
                spawn_small_explosion(m, &m->pos, -1, 0.25f, 0.0f);
            }
            DeleteMoby(m);
            break;
    }
}

/* ---- Rain and snow ---- */

/* It rains on Batalia and snows on Hoven (class 1400). The wind changes now and then, and with more wind more falls. */

extern float rain_and_snow_wind[2] MACRO_ADDR;
extern float ground_particle_scatter_refresh_countdown MACRO_ADDR;
extern int ground_particle_scatter_base_attempt_count MACRO_ADDR;
extern float ground_particle_scatter_count_interpolation_start_override_gp
    SDATA(ground_particle_scatter_count_interpolation_start_override_gp);
extern float ground_particle_scatter_count_interpolation_end_override_gp
    SDATA(ground_particle_scatter_count_interpolation_end_override_gp);

/* Picks the next wind (both values per frame) and how long it stays, and from its strength how many drops or flakes
   come each frame. `snow` is 1 on Hoven: less wind, and fewer of them. The two values of the level, when they are not
   below 0, replace the fewest and the most. */
void pick_next_wind(int snow) {
    float max_wind, min_time, most, fewest;
    float limit[2];
    float strength;
    if (snow == 0) {
        max_wind = 5.0f;
        min_time = 2.0f;
        most = 8.0f;
        fewest = 4.0f;
    } else {
        max_wind = 2.5f;
        min_time = 20.0f;
        most = 3.0f;
        fewest = 2.0f;
    }
    if (ground_particle_scatter_count_interpolation_start_override_gp >= 0.0f)
        fewest = ground_particle_scatter_count_interpolation_start_override_gp;
    if (ground_particle_scatter_count_interpolation_end_override_gp >= 0.0f)
        most = ground_particle_scatter_count_interpolation_end_override_gp;
    rain_and_snow_wind[0] = random_float_between(-(max_wind * g_frame_time), max_wind * g_frame_time);
    rain_and_snow_wind[1] = random_float_between(-(max_wind * g_frame_time), max_wind * g_frame_time);
    min_time = scale_by_frame_scale_sq(min_time);
    /* In snow the least time, 20, is longer than the most, 10. */
    ground_particle_scatter_refresh_countdown = random_float_between(min_time, scale_by_frame_scale_sq(10.0f));
    limit[0] = max_wind * g_frame_time;
    limit[1] = limit[0];
    /* BUG (assumed): FastVecLength takes three numbers and limit has two. */
    strength = vector_length_xy(rain_and_snow_wind) / FastVecLength(limit);
    ground_particle_scatter_base_attempt_count = (int)(strength * (most - fewest) + fewest);
}
typedef int u128_3091B0 __attribute__((mode(TI)));
typedef struct WeatherVars {
    u8 pad_00[48];
    Vec4A last_eye; /* 0x30: where the camera was a frame ago */
} WeatherVars;

enum WeatherState { WEATHER_STARTS = 0, WEATHER_FALLS = 2 };

#define FULL_SPEED_DISTANCE 8.0f /* from the camera; farther away it falls slower, so that it looks far away */
#define EYE ((CameraSystem *)(batalia_camera_pos - 320))

extern u128_3091B0 batalia_ground_scatter_hero_offset MACRO_ADDR;
extern float ground_particle_scatter_spawn_vector_y_bias_r __asm__("D_L08_001623F4") MACRO_ADDR;
/* Short names for the values of the level, all from $gp */
extern float min_fall_speed_gp SDATA(ground_particle_scatter_minimum_z_scale_gp);
extern float sky_height_gp SDATA(ground_particle_scatter_reference_height_offset_gp);
extern float far_radius_gp SDATA(ground_particle_scatter_xy_offset_random_range_gp);
extern float min_fall_override_gp SDATA(ground_particle_scatter_minimum_z_scale_override_gp);
extern void *far_drop_arg_gp SDATA(ground_particle_scatter_distant_spawn_argument_gp);
extern float floor_depth_gp SDATA(ground_particle_scatter_ground_height_floor_offset_gp);
extern float weather_floor_z SDATA(ground_particle_scatter_floor_z);

extern void spawn_rain_drop_r(void *, void *, float, void *) __asm__("func_L08_00273A80");

/* Makes the drops or flakes of one frame: some far in front of the camera, 1.4 times as many close around it, and in
   the rain the splashes on the ground, within 30 and within 8. Each falls from sky_height_gp above the camera to the
   ground, or to floor_depth_gp below the camera. Under a roof none falls. */
void rain_and_snow_update(Moby *m) {
    Vec4A top;
    Vec4A dv;
    Vec4A base;
    Vec4A off;
    Vec4A velocity;
    int snow;
    int splashes;
    int count;
    int left;
    WeatherVars *vars;
    float min_fall_speed;
    float fall_speed;
    float slower;
    float spread;
    float ground;
    float w;
    float zero;

    if (g_current_level_index == LEVEL_HOVEN || g_current_level_index == 512 /* no level has this number */) {
        snow = 1;
    } else {
        snow = 0;
    }
    switch (snow) {
        case 1:
            slower = 0.2f;
            splashes = 0;
            fall_speed = 5.0f;
            spread = g_frame_time;
            min_fall_speed = 0.5f;
            break;
        case 0:
        default: {
            float k = g_frame_time;
            splashes = 1;
            spread = k + k;
        }
            slower = 0.15f;
            fall_speed = 18.0f;
            min_fall_speed = min_fall_speed_gp;
            break;
    }
    {
        float k = min_fall_override_gp;
        zero = 0.0f;
        if (zero <= k)
            min_fall_speed = k;
    }
    vars = (WeatherVars *)m->pvars;
    switch (m->state) {
        case WEATHER_STARTS:
            m->state = WEATHER_FALLS;
            m->update_dist = 255;
            pick_next_wind(snow);
            break;
        case WEATHER_FALLS:
            if (update_float_countdown(&ground_particle_scatter_refresh_countdown))
                pick_next_wind(snow);
            FastVecSub(&dv, batalia_camera_pos, &vars->last_eye);
            batalia_ground_scatter_hero_offset = *(u128_3091B0 *)&dv;
            *(u128_3091B0 *)&base = *(u128_3091B0 *)batalia_camera_pos;
            count = ground_particle_scatter_base_attempt_count;
            AddSphericalOffset(&base, &base, 16.0f, EYE->rot.f[2], EYE->rot.f[1]);
            base.z = EYE->pos.f[2] + sky_height_gp;
            if (count > 0) {
                Vec4A *po = &off;
                left = count;
                do {
                    float distance;
                    float t;
                    float u;
                    *(u128_3091B0 *)&top = *(u128_3091B0 *)&base;
                    w = FastCos(random_float_between(0.0f, DEG(360)));
                    w = w * random_float_between(0.0f, far_radius_gp);
                    top.x += w;
                    w = FastSin(random_float_between(0.0f, DEG(360)));
                    w = w * random_float_between(0.0f, far_radius_gp);
                    top.y += w;
                    FastVecSub(po, &top, batalia_camera_pos);
                    distance = vector_length_xy(po);
                    if (distance <= FULL_SPEED_DISTANCE) {
                        w = -spread;
                        velocity.x = rain_and_snow_wind[0] + random_float_between(w, spread);
                        velocity.y = ground_particle_scatter_spawn_vector_y_bias_r + random_float_between(w, spread);
                        velocity.z = -(fall_speed * g_frame_time);
                        velocity.w = 0.0f;
                    } else {
                        float h = (distance - FULL_SPEED_DISTANCE) * slower;
                        h = fall_speed - h;
                        if (h < min_fall_speed)
                            h = min_fall_speed;
                        w = spread;
                        w = -w;
                        velocity.x = rain_and_snow_wind[0] + random_float_between(w, spread);
                        velocity.y = ground_particle_scatter_spawn_vector_y_bias_r + random_float_between(w, spread);
                        velocity.z = -(h * g_frame_time);
                        velocity.w = 0.0f;
                    }
                    weather_floor_z = EYE->pos.f[2] - floor_depth_gp;
                    ground = ground_height_at(&top);
                    if (ground < EYE->pos.f[2] + sky_height_gp) {
                        void *arg;
                        if (ground < weather_floor_z) {
                            w = weather_floor_z;
                        } else {
                            w = ground;
                        }
                        arg = 0;
                        if (FULL_SPEED_DISTANCE < distance)
                            arg = far_drop_arg_gp;
                        if (snow == 0)
                            spawn_rain_drop_r(&top, arg, w, &velocity);
                        if (snow == 1)
                            spawn_weather_particle(&top, arg, w, &velocity);
                    }
                } while (--left != 0);
            }
            count = (int)((float)count * 1.4f);
            *(u128_3091B0 *)&base = *(u128_3091B0 *)batalia_camera_pos;
            base.z = EYE->pos.f[2] + sky_height_gp;
            if (count > 0) {
                float s = -spread;
                left = count;
                do {
                    float u;
                    float t;
                    off.x = rain_and_snow_wind[0] + random_float_between(s, spread);
                    u = random_float_between(s, spread);
                    t = fall_speed * g_frame_time;
                    *(int *)&off.w = 0;
                    *(u128_3091B0 *)&top = *(u128_3091B0 *)&base;
                    off.y = ground_particle_scatter_spawn_vector_y_bias_r + u;
                    off.z = -t;
                    w = FastCos(random_float_between(0.0f, DEG(360)));
                    w = w * random_float_between(0.0f, 8.0f);
                    top.x += w;
                    w = FastSin(random_float_between(0.0f, DEG(360)));
                    w = w * random_float_between(0.0f, 8.0f);
                    top.y += w;
                    weather_floor_z = EYE->pos.f[2] - floor_depth_gp;
                    ground = ground_height_at(&top);
                    if (ground < EYE->pos.f[2] + sky_height_gp) {
                        if (ground < weather_floor_z) {
                            w = weather_floor_z;
                        } else {
                            w = ground;
                        }
                        if (snow == 0)
                            spawn_rain_drop_r(&top, 0, w, &off);
                        if (snow == 1)
                            spawn_weather_particle(&top, WEATHER_SMALL, w, &off);
                    }
                } while (--left != 0);
            }
            if (splashes != 0) {
                int sign;
                int h;
                w = 30.0f;
                *(u128_3091B0 *)&base = *(u128_3091B0 *)batalia_camera_pos;
                AddSphericalOffset(&base, &base, w, EYE->rot.f[2], EYE->rot.f[1]);
                sign = count >> 31;
                base.z = EYE->pos.f[2] + sky_height_gp;
                if (count > 0) {
                    left = count;
                    do {
                        *(u128_3091B0 *)&top = *(u128_3091B0 *)&base;
                        w = FastCos(random_float_between(0.0f, DEG(360)));
                        w = w * random_float_between(0.0f, 30.0f);
                        top.x += w;
                        w = FastSin(random_float_between(0.0f, DEG(360)));
                        w = w * random_float_between(0.0f, 30.0f);
                        top.y += w;
                        spawn_rain_splash(&top);
                    } while (--left != 0);
                }
                *(u128_3091B0 *)&base = *(u128_3091B0 *)batalia_camera_pos;
                AddSphericalOffset(&base, &base, 4.0f, EYE->rot.f[2], EYE->rot.f[1]);
                base.z = EYE->pos.f[2] + sky_height_gp;
                h = (count - sign) >> 1;
                if (h > 0) {
                    left = h;
                    do {
                        *(u128_3091B0 *)&top = *(u128_3091B0 *)&base;
                        w = FastCos(random_float_between(0.0f, DEG(360)));
                        w = w * random_float_between(0.0f, 8.0f);
                        top.x += w;
                        w = FastSin(random_float_between(0.0f, DEG(360)));
                        w = w * random_float_between(0.0f, 8.0f);
                        top.y += w;
                        spawn_rain_splash(&top);
                    } while (--left != 0);
                }
            }
            break;
    }
    qcopy(&vars->last_eye, batalia_camera_pos);
}
typedef int u128 __attribute__((mode(TI)));
extern float ground_particle_scatter_spawn_vector_y_bias MACRO_ADDR;

struct RadialParticleVars {
    s32 drop_arg; /* 0x00: spawn_rain_drop gets it */
    f32 range; /* 0x04: it rains while the camera is this near */
    f32 radius_max; /* 0x08 */
    f32 radius_min; /* 0x0C */
    f32 camera_clear; /* 0x10: no drops this close to the camera */
    s32 count; /* 0x14: per frame */
    f32 fall_min; /* 0x18: per second */
    f32 fall_max; /* 0x1C */
    f32 floor; /* 0x20: how far below the moby the drops end */
    f32 jitter; /* 0x24: per second */
    f32 arc_start; /* 0x28: degrees */
    f32 arc_end; /* 0x2C */
};

/* Rain that falls in a ring, or a part of one, around a place (class 1629), in the same wind. */
void local_rain_update(Moby *moby) {
    float drop[4];
    float pos[4];
    float to_drop[4];
    float velocity[4];
    struct RadialParticleVars *d = (struct RadialParticleVars *)moby->pvars;
    int i;
    FastVecSub(drop, batalia_camera_pos, &moby->pos);
    drop[2] = 0.0f;
    if (FastVecDot(drop, drop) < d->range * d->range) {
        float from, to, jitter;
        i = 0;
        jitter = d->jitter * g_frame_time;
        *(u128 *)pos = *(u128 *)(&moby->pos);
        from = (d->arc_start - 180.0f) / 180.0f * DEG(180);
        to = (d->arc_end - 180.0f) / 180.0f * DEG(180);
        for (; i < d->count; i++) {
            float angle, radius;
            *(u128 *)drop = *(u128 *)pos;
            angle = random_float_between(from, to);
            radius = random_float_between(d->radius_min, d->radius_max);
            drop[0] = drop[0] + FastCos(angle) * radius;
            drop[1] = drop[1] + FastSin(angle) * radius;
            FastVecSub(to_drop, drop, batalia_camera_pos);
            if (!(vector_length_xy(to_drop) <= d->camera_clear)) {
                velocity[0] = rain_and_snow_wind[0] + random_float_between(-jitter, jitter);
                velocity[1] = ground_particle_scatter_spawn_vector_y_bias + random_float_between(-jitter, jitter);
                velocity[2] = -(random_float_between(d->fall_min, d->fall_max) * g_frame_time);
                velocity[3] = 0.0f;
                spawn_rain_drop(drop, (void *)d->drop_arg, velocity, moby->pos.z - d->floor);
            }
        }
    }
}
extern char *batalia_player_camera_current;

/* ---- Camera and wind ---- */

/* Lets the camera of a scene jump to its place in the next frame (Camera.mode, of a pose camera). */
void snap_scripted_camera_to_pose(void) {
    ((Camera *)batalia_player_camera_current)->mode = POSE_CAMERA_SNAP;
}
extern float smoothed_below_reference_ground_fraction_gp SDATA(smoothed_below_reference_ground_fraction_gp);

typedef struct WindVars {
    VoiceDefinition *sound; /* 0x00 */
    f32 low; /* 0x04: the pitch goes from low / (low + 1) to 1 */
    s32 voice; /* 0x08 */
} WindVars;

#define WIND_PROBES 20

/* The sound of the wind, a SoundUpdater of the level (assumed). It looks at 20 places in a circle of 4 around the
   camera: the more of them have their ground below the camera, the more open the place is, and the higher the wind
   sounds. It gets higher in 5 seconds and lower in a bit more than one. */
void update_wind_sound(char *m) {
    float place[4];
    float off[4];
    float axis[4];
    WindVars *d = *(WindVars **)(m + 8);
    float angle = 0.0f;
    float open = angle;
    off[0] = 4.0f;
    off[1] = open;
    off[2] = open;
    off[3] = 1.0f;
    axis[0] = open;
    axis[1] = open;
    axis[2] = 1.0f;
    do {
        rotate_vector_around_axis(place, off, axis, angle);
        FastVecAdd(place, batalia_camera_pos, place);
        if (ground_height_at(place) < EYE->pos.f[2])
            open += 1.0f / WIND_PROBES;
        angle += DEG(18);
    } while (angle < DEG(360));
    if (smoothed_below_reference_ground_fraction_gp < open) {
        smoothed_below_reference_ground_fraction_gp += frame_delta_time * 0.2f;
    } else {
        smoothed_below_reference_ground_fraction_gp -= frame_delta_time * 0.75f;
    }
    if (1.0f < smoothed_below_reference_ground_fraction_gp) {
        smoothed_below_reference_ground_fraction_gp = 1.0f;
    } else if (smoothed_below_reference_ground_fraction_gp < 0.0f) {
        smoothed_below_reference_ground_fraction_gp = 0.0f;
    }
    {
        char *row = VIA_BASE(voice_pool) + d->voice * 112;
        if ((char *)((VoicePoolRow *)row)->owner_context == m && ((VoicePoolRow *)row)->state != 0) {
            Sound_SetPitchBend(
                d->voice, (int)((d->low + smoothed_below_reference_ground_fraction_gp) / (d->low + 1.0f) * 1024.0f));
        }
    }
    qcopy_nc(VIA_BASE(voice_positions) + d->voice * 112, batalia_camera_pos);
    {
        char *row = VIA_BASE(voice_pool) + d->voice * 112;
        if ((char *)((VoicePoolRow *)row)->owner_context != m || ((VoicePoolRow *)row)->state == 0) {
            d->voice = play_voice((int)d->sound, 21, (int)m, 1024);
        }
    }
}
