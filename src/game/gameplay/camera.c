/*
 * The executable's cameras: picking the current one, blending between two, shake and the underwater test.
 * Each level has its own copy of part of this file. Map: docs/game/camera.md.
 *
 * camera.cpp in the original source; text 0x1EC038-0x1EDFF8. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/vector.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "structs/camera.h"
#include "structs/debug_menu.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/level_rail.h"
#include "game/gameplay/camera.h"
#include "game/render/effects.h"
#include "game/moby/mobyutil.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/system/stub.h"
#include "enums/hero_state.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "enums/ground_type.h"

/* The camera block and the debug free camera (include/structs/camera.h). */
extern CameraSystem gCamera;
extern DebugMenu debug_menu_state;

extern Camera backup_cam;
extern char gCamBackupState[];

/* Keeps a copy of the current camera and its state. */
void BackupCurrentCam(void) {
    FastMemCopy(&backup_cam, gCamera.current, sizeof(Camera));
    /* The current state buffer sits two buffers before the backup. */
    FastMemCopy(gCamBackupState, gCamBackupState - 2 * CAMERA_STATE_SIZE, CAMERA_STATE_SIZE);
    backup_cam.state_buf = gCamBackupState;
}

extern int cam_post_upd_routine_cnt MACRO_ADDR;
extern void (*gCamPostUpdFuncs[])(void);

/* Runs the callbacks queued for after the camera update, then empties the queue. */
void ExecuteCamPostUpdFuncs(void) {
    int i;

    for (i = 0; i < cam_post_upd_routine_cnt; i++) {
        gCamPostUpdFuncs[i]();
    }
    cam_post_upd_routine_cnt = 0;
}

/* Leftover code with no return; nothing calls it. */
LINKER_REMNANT("asm/remnants/text", func_001EC108);

/* Moves from one step toward to, like a damped spring whose speed is kept in *vel. max limits the speed; 0 is no
   limit. */
float Cam_InterpValues(float from, float to, float *vel, float stiffness, float damping, float max) {
    float diff = to - from;
    float v = *vel;

    v = v + (stiffness * diff - damping * v);
    *vel = v;
    if (max != 0.0f) {
        if (max < v) {
            *vel = max;
        } else if (v < -max) {
            *vel = -max;
        }
    }
    /* Never step past the target. */
    if (absolute_float(diff) < *vel) {
        *vel = absolute_float(diff);
    } else if (-absolute_float(diff) > *vel) {
        *vel = -absolute_float(diff);
    }
    return from + *vel;
}

/* Leftover code with no return; nothing calls it. */
LINKER_REMNANT("asm/remnants/text", func_001EC208);

/* Keeps the hero collision moby alive only while the camera behind the hero is current. */
void Camera_handleCollWithHero(Camera *cam) {
    CameraFollow *f = &gCamera.follow;

    if (cam->id == CAMERA_ID_BEHIND_HERO) {
        if (f->hero_coll_moby == 0) {
            f->hero_coll_moby = (struct Moby *)noop_callback_l(CAMERA_FROM(f, follow, pos));
        }
    } else {
        if (f->hero_coll_moby != 0) {
            DeleteMoby(f->hero_coll_moby);
            f->hero_coll_moby = 0;
        }
    }
}

/* Indexed by Camera.type. It has to be a typed array: a char pointer plus an offset swaps the operands of an add. */
extern CameraType camera_types[];

/* Tells a camera that it is now the current one. */
void Camera_runSetupToNewCam(Camera *cam) {
    void (*fn)(Camera *) = camera_types[cam->type].activate;
    if (fn != 0) {
        fn(cam);
    }
}

extern CameraDef *gCameraDefs MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern u8 gCamPrevState[];

extern s32 truncate_float_to_s32(f32 transition_duration);

/* Makes next_camera the current one. How the view gets there depends on how the old camera lets go
   (transition_state) and on what the new one asks for (blend_kind).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_001ebf10.c, switch_active_camera_record. */
void switch_active_camera_record(Camera *next_camera) {

    Camera *previous_camera;
    CameraInfo *info;
    f32 transition_duration;
    f32 mode_one_duration;
    f32 handoff_duration;
    f32 *previous_position;
    Vec4f *position;
    s32 blend_kind = 0;
    s32 previous_transition_state;

    info = gCameraDefs[next_camera->def_index].info;
    previous_camera = gCamera.current;
    previous_transition_state = previous_camera->transition_state;
    if (info != 0) {
        blend_kind = info->blend_kind;
    }
    if (previous_transition_state == CAMERA_TRANSITION_CUT) {
        next_camera->hard_cut = 1;
    } else if (previous_transition_state == CAMERA_TRANSITION_BLEND || blend_kind == CAMERA_SWITCH_LERP ||
               blend_kind == CAMERA_SWITCH_ORBIT) {
        /* A camera released with no switch kind of its own keeps the last blend settings. */
        if (blend_kind == CAMERA_SWITCH_LERP) {
            mode_one_duration = next_camera->blend_time;
            gCamera.blend.next_kind = CAM_BLEND_LERP;
            if (mode_one_duration > 0.0f) {
                gCamera.blend.lerp.pos_rate_cfg = mode_one_duration;
                gCamera.blend.lerp.rot_rate_cfg = mode_one_duration;
            } else {
                gCamera.blend.lerp.pos_rate_cfg = 0.018f;
                gCamera.blend.lerp.rot_rate_cfg = 0.018f;
            }
        } else if (blend_kind == CAMERA_SWITCH_ORBIT) {
            transition_duration = next_camera->blend_time;
            gCamera.blend.next_kind = CAM_BLEND_ORBIT_HERO;
            if (transition_duration > 0.0f) {
                gCamera.blend.orbit.frames = truncate_float_to_s32(transition_duration);
            } else {
                gCamera.blend.orbit.frames = 40;
            }
        }
        if (gCamera.blend.phase == CAM_BLEND_NONE) {
            gCamera.blend.phase = CAM_BLEND_START;
        } else {
            gCamera.blend.phase = CAM_BLEND_RESTART;
        }
    } else if (previous_transition_state == CAMERA_TRANSITION_HANDOFF ||
               previous_transition_state == CAMERA_TRANSITION_HANDOFF_LERP || blend_kind == CAMERA_SWITCH_HANDOFF ||
               blend_kind == CAMERA_SWITCH_HANDOFF_LERP) {
        /* The new camera starts from the old one's view, then moves by its own rules. */
        qcopy(&next_camera->pos, &previous_camera->pos);
        qcopy(&next_camera->basis[0], &previous_camera->basis[0]);
        qcopy(&next_camera->basis[1], &previous_camera->basis[1]);
        qcopy(&next_camera->basis[2], &previous_camera->basis[2]);
        next_camera->handoff_state = CAMERA_HANDED_OFF;
        if (previous_camera->transition_state == CAMERA_TRANSITION_HANDOFF_LERP ||
            blend_kind == CAMERA_SWITCH_HANDOFF_LERP) {
            handoff_duration = next_camera->blend_time;
            gCamera.blend.next_kind = CAM_BLEND_LERP;
            if (handoff_duration > 0.0f) {
                gCamera.blend.lerp.pos_rate_cfg = handoff_duration;
                gCamera.blend.lerp.rot_rate_cfg = handoff_duration;
            } else {
                gCamera.blend.lerp.pos_rate_cfg = 0.018f;
                gCamera.blend.lerp.rot_rate_cfg = 0.018f;
                if (g_current_level_index == LEVEL_NOVALIS) {
                    gCamera.blend.lerp.pos_rate_cfg = 0.01f;
                    gCamera.blend.lerp.rot_rate_cfg = 0.01f;
                }
            }
            if (gCamera.blend.phase == CAM_BLEND_NONE) {
                gCamera.blend.phase = CAM_BLEND_START;
            } else {
                gCamera.blend.phase = CAM_BLEND_RESTART;
            }
        }
    } else {
        next_camera->hard_cut = 1;
    }

    /*
     * There are two state buffers: the current camera's and, right after it, the previous one's.
     * The old state moves over before the new camera's activate hook writes its own.
     */
    position = &next_camera->pos;
    previous_camera->transition_state = CAMERA_TRANSITION_NONE;
    previous_camera->handoff_state = CAMERA_NOT_HANDED_OFF;
    previous_camera->hard_cut = 0;
    gCamera.previous = previous_camera;
    FastMemCopy(gCamPrevState, gCamPrevState - CAMERA_STATE_SIZE, CAMERA_STATE_SIZE);
    gCamera.previous->state_buf = gCamPrevState;
    gCamera.current = next_camera;
    next_camera->state_buf = gCamPrevState - CAMERA_STATE_SIZE;
    gCamera.frames = 0;
    Camera_runSetupToNewCam(next_camera);
    BackupCurrentCam();
    /* The debug free camera owns the view while it is on. */
    if (debug_menu_state.control == 0) {
        qcopy(&gCamera.pos, &next_camera->pos);
    }
    previous_position = &next_camera->prev_pos.x;
    previous_position[0] = next_camera->pos.x;
    previous_position[1] = position->y;
    previous_position[2] = position->z;
}

extern LevelRail *cam_activation_rule7_table MACRO_ADDR;
extern char g_hero[];
extern char hero_pos[];

/* Whether cur should take over from other, the current camera. The camera's type may decide; if not, its activation
   rule does. */
int Camera_ActivationCheckPriority(Camera *cur, Camera *other) {
    unsigned char *state = (unsigned char *)&cur->activation; /* state[8] priority, state[9] handoff_state */

    if (cur->priority == 0) {
        return 0;
    }
    /* The type's own check comes first; any other answer leaves it to the rule. */
    {
        int (*fn)(Camera *, Camera *) = camera_types[cur->type].check;
        if (fn != 0) {
            switch (fn(cur, other)) {
                case CAMERA_CHECK_NEVER:
                    return 0;
                case CAMERA_CHECK_ALWAYS:
                    return 1;
            }
        }
    }
    switch (*(int *)state) {
        case CAMERA_ACTIVATION_HANDOFF_GATED_PRIORITY:
        case CAMERA_ACTIVATION_REQUIRE_HANDOFF_PRIORITY:
            if (state[9] == CAMERA_NOT_HANDED_OFF) { /* handoff_state */
                return 0;
            }
            /* fall through */
        case CAMERA_ACTIVATION_BY_PRIORITY:
            if (other == 0) {
                return 1;
            }
            if (other->transition_state != 0) {
                return 1;
            }
            if (state[8] > other->priority) {
                return 1;
            }
            break;
        case CAMERA_ACTIVATION_IN_CLIP_VOLUME: {
            CameraInfo *info = gCameraDefs[cur->def_index].info;

            if (other != 0 && other->transition_state == 0 && !(state[8] > other->priority)) {
                return 0;
            }
            if (is_point_in_cuboid(hero_pos, info->clip_volume)) {
                return 1;
            }
            break;
        }
        case CAMERA_ACTIVATION_MATCH_LISTENER_GROUP: {
            struct Hero *base = (struct Hero *)g_hero;
            short e = cur->id;

            if (e != base->camera_id) {
                return 0;
            }
            if (other->transition_state == 0 && !(state[8] > other->priority)) {
                return 0;
            }
            if (e != 3) {
                return 1;
            }
            /* Camera 3 follows a rail: it also has to be the rail the hero is on. */
            {
                CameraDef *rec = &gCameraDefs[cur->def_index];
                int g = rec->info->rule7_index;

                if (g < 0 ||
                    (base->rail_spline == (int)cam_activation_rule7_table[g].spline && base->rail_off_frames == 0)) {
                    return 1;
                }
            }
            break;
        }
    }
    return 0;
}
__asm__(".section .text\n\tnop\n");

/* Runs the exit hook of the camera's type. UpdateAllCameras calls it every frame, not only when a camera is left. */
void Camera_Exit(Camera *cam) {
    void (*fn)(Camera *) = camera_types[cam->type].exit;
    if (fn != 0) {
        fn(cam);
    }
}

extern int camera_selectable_flags[];
extern Camera camera_selection_records[];

/* Picks this frame's camera from the slots, switches to it if it changed, and updates it. Always returns -1; the one
   caller ignores it. */
int UpdateAllCameras(void) {
    Camera *cur = gCamera.current;
    int changed = 0;
    Camera *rec;
    int i;

    Camera_Exit(cur);

    /* Each winner has to be beaten by the next one, so the slot order settles ties. */
    for (i = 0; i < CAMERA_SLOT_COUNT; i++) {
        if (camera_selectable_flags[i] != 0) {
            rec = &camera_selection_records[i];
            if (rec != cur) {
                if (Camera_ActivationCheckPriority(rec, cur)) {
                    cur = rec;
                    changed = 1;
                }
            }
        }
    }

    if (changed) {
        switch_active_camera_record(cur);
    }
    {
        void (*update)(Camera *) = camera_types[cur->type].update;
        float *src;
        float *dst;
        float v;

        Camera_handleCollWithHero(cur);
        if (update != 0) {
            update(cur);
        }
        src = &cur->pos.x;
        dst = &cur->prev_pos.x;
        v = src[0];
        cur->prev_pos.x = v;
        dst[1] = src[1];
        dst[2] = src[2];
    }
    ExecuteCamPostUpdFuncs();
    return -1;
}

/* The way from p1 to p0 as yaw, pitch and distance (out[0..2]). dir0, dir1 and axis are the forward, side and up of
   the frame the angles are measured in. */
void compute_camera_angles(float *out, void *p0, void *p1, void *dir0, void *dir1, void *axis) {
    char diff[16];
    char proj[16];
    char perp[16];
    char unit[16];
    char rotated[16];
    float d1, d2, d3, d4, d5;
    float lenPerp, lenDiff;
    float angle1, angle2;
    float a0, a1;

    FastVecSub(diff, p0, p1);
    d1 = FastVecDot(diff, axis);
    fast_vec_normalize(proj, axis, d1);
    FastVecSub(perp, diff, proj);

    d2 = FastVecDot(dir0, perp);
    lenPerp = FastVecLength(perp);
    /* p0 is straight above or below p1: any yaw will do, but the division must not be by 0. */
    if (lenPerp == 0.0f) {
        lenPerp = 0.0001f;
    }
    /* An arc cosine has no sign; the side vector tells left from right. */
    angle1 = FastArcSin(d2 / lenPerp);
    a0 = DEG(90) - angle1;

    fast_vec_normalize(unit, perp, 1.0f);
    d3 = FastVecDot(dir1, unit);
    if (d3 < 0.0f) {
        a0 = -a0;
    }
    out[0] = a0;

    /* The pitch is measured from the forward vector turned by that yaw. */
    rotate_vector_around_axis(rotated, dir0, axis, a0);
    d4 = FastVecDot(rotated, diff);
    lenDiff = FastVecLength(diff);
    if (lenDiff == 0.0f) {
        lenDiff = 0.0001f;
    }
    angle2 = FastArcSin(d4 / lenDiff);
    a1 = -(DEG(90) - angle2);

    fast_vec_normalize(unit, diff, 1.0f);
    d5 = FastVecDot(axis, unit);
    if (d5 < 0.0f) {
        a1 = DEG(90) - angle2;
    }
    out[1] = a1;

    out[2] = FastVecLength(diff);
}

/* Starts an orbit around the hero: keeps the hero's axes, and the yaw, pitch and distance the view has from there. */
void capture_camera_orientation(void) {
    struct Hero *g = (struct Hero *)g_hero;
    CamBlend *r = &gCamera.blend;
    char row0[16];
    char row1[16];
    char row2[16];

    fast_vec_normalize(row0, &g->moby->rot_row0, 1.0f);
    fast_vec_normalize(row1, &g->moby->rot_row1, 1.0f);
    fast_vec_normalize(row2, &g->moby->rot_row2, 1.0f);

    qcopy(&r->orbit.fwd, row0);
    qcopy(&r->orbit.up, row2);

    compute_camera_angles((float *)&r->orbit.yaw, &r->orbit.pos, &g->motion, row0, row1, row2);

    qcopy(&r->orbit.rot, &r->orbit.saved_rot);
}

extern char g_hero_platform_carry[];

/* Moves the view of a cut-short straight blend into the orbit fields, so that an orbit can go on from it. */
void save_camera_vectors(void) {
    CamBlend *b = &gCamera.blend;
    if (b->kind == CAM_BLEND_LERP) {
        qcopy(&b->orbit.pos, &b->lerp.pos);
        /* An orbit around the hero has to move with the platform the hero stands on. */
        if (b->next_kind == CAM_BLEND_ORBIT_HERO) {
            FastVecAdd(&b->orbit.pos, g_hero_platform_carry, &b->orbit.pos);
        }
        qcopy(&b->orbit.saved_rot, &b->lerp.rot);
    }
}

/* The other way round: moves the view of a cut-short orbit into the straight blend's fields. */
void restore_camera_vectors(void) {
    CamBlend *b = &gCamera.blend;
    if (b->kind != CAM_BLEND_LERP) {
        qcopy(&b->lerp.pos, &b->orbit.pos);
        qcopy(&b->lerp.rot, &b->orbit.saved_rot);
    }
}

/* gCamera.blend.phase under its own symbol: through the struct, the compiler keeps the address in a register across
   the calls, and retail does not. */
extern short cam_trans_state NOT_SDA;

/* Starts the blend the switch asked for. It keeps the view to leave: from, the previous camera, or the blend that was
   still running. */
void start_camera_blend(Camera *from) {
    CamBlend *r = &gCamera.blend;
    char local0[16];
    char local1[16];
    char local2[16];
    unsigned char sub;

    if (r->phase == CAM_BLEND_START) {
        /* Nothing was blending, so the view to leave is the old camera's own. */
        sub = r->next_kind;
        if (sub == CAM_BLEND_LERP) {
            qcopy(&r->lerp.pos, &from->pos);
            extract_matrix_rotation_quaternion(&r->lerp.rot, from);
        } else if (sub == CAM_BLEND_ORBIT_HERO) {
            qcopy(&r->orbit.pos, &from->pos);
            extract_matrix_rotation_quaternion(&r->orbit.saved_rot, from);
            capture_camera_orientation();
        } else {
            struct Hero *g = (struct Hero *)g_hero;

            fast_vec_normalize(local0, &g->moby->rot_row0, 1.0f);
            fast_vec_normalize(local1, &g->moby->rot_row1, 1.0f);
            fast_vec_normalize(local2, &g->moby->rot_row2, 1.0f);
            /* KEPT: gCamera.current is read through the blend pointer, as retail does. */
            compute_camera_angles((float *)&r->orbit.yaw, &from->pos,
                                  &(*(Camera **)CAMERA_FROM(r, blend, current))->pos, local0, local1, local2);
            extract_matrix_rotation_quaternion(&r->orbit.rot, from);
            qcopy(&r->orbit.saved_rot, &r->orbit.rot);
        }
    } else {
        /* A blend was cut short: go on from where it got to, in the form the new kind needs. */
        sub = r->next_kind;
        if (sub == CAM_BLEND_ORBIT_HERO) {
            save_camera_vectors();
            capture_camera_orientation();
        } else if (sub == CAM_BLEND_ORBIT) {
            save_camera_vectors();
            qcopy(&r->orbit.rot, &r->orbit.saved_rot);
        } else if (sub == CAM_BLEND_LERP) {
            restore_camera_vectors();
        }
    }
    cam_trans_state = CAM_BLEND_RUNNING;
    r->kind = r->next_kind;
    if (r->kind == CAM_BLEND_LERP) {
        CamBlendLerp *a = &r->lerp;

        a->pos_rate = a->pos_rate_cfg;
        a->pos_t = 0;
        qcopy(&r->lerp.from_pos, &r->lerp.pos);
        a->rot_t = 0;
        a->rot_rate = a->rot_rate_cfg;
        qcopy(&r->lerp.from_rot, &r->lerp.rot);
    } else {
        CamBlendOrbit *o = &r->orbit;
        int n = ++o->frames;

        o->frames_left = scale_game_frame_count(n);
        o->inv_frames = 1.0f / IntToFloat(o->frames_left);
    }
}

extern float frame_scale MACRO_ADDR;

/* One frame of the straight blend toward camera to. Position and rotation run at their own rates; returns 1 once both
   are done. */
int step_camera_blend(Camera *to, CamBlendLerp *lerp) {
    float m[4];
    float q[16];
    DebugMenu *st;
    float t;
    float *rot;

    if (lerp->pos_t == 1.0f && lerp->rot_t == 1.0f) {
        return 1;
    }
    /* The start point rides along with the platform the hero stands on. */
    t = cosine_interpolate(0.0f, 1.0f, lerp->pos_t);
    FastVecAdd(&lerp->from_pos, g_hero_platform_carry, &lerp->from_pos);
    st = &debug_menu_state;
    lerp->pos.f[0] = lerp->from_pos.f[0] + (to->pos.x - lerp->from_pos.f[0]) * t;
    lerp->pos.f[1] = lerp->from_pos.f[1] + (to->pos.y - lerp->from_pos.f[1]) * t;
    lerp->pos.f[2] = lerp->from_pos.f[2] + (to->pos.z - lerp->from_pos.f[2]) * t;
    if (st->control == 0) {
        qcopy(&gCamera.pos, &lerp->pos);
    }
    extract_matrix_rotation_quaternion(m, to);
    rot = lerp->rot.f;
    t = cosine_interpolate(0.0f, 1.0f, lerp->rot_t);
    quaternion_nlerp(rot, &lerp->from_rot, m, t);
    quaternion_to_matrix(rot, q);
    if (st->control == 0) {
        copy_matrix3x4(gCamera.matrix, q);
    }
    lerp->pos_t += lerp->pos_rate * frame_scale;
    if (1.0f < lerp->pos_t) {
        lerp->pos_t = 1.0f;
    }
    lerp->rot_t += lerp->rot_rate * frame_scale;
    if (1.0f < lerp->rot_t) {
        lerp->rot_t = 1.0f;
    }
    return 0;
}

extern char hero_gravity_dir[];

typedef struct {
    float v[4];
} Vec;

/* One frame of the orbit blend toward cam: turns yaw, pitch and distance a step closer and rebuilds the view from
   them. Returns 1 once its frames are used up.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/gameplay/camera/fun_001eccd8.c, FUN_001eccd8. */
int step_camera_orbit_blend(Camera *cam, CamBlendOrbit *orbit) {
    Vec goal;
    Vec fwd;
    Vec side;
    Vec up;
    Vec target;
    Vec pos;
    Vec diff;
    Vec proj;
    Vec view[3];
    Vec new_fwd;
    Vec new_side;
    Vec turned_fwd; /* first the quaternion of `turn` */
    Vec turn_quat;
    float step;
    float dyaw;
    float dpitch;
    float yaw;
    float turn;
    float sign;
    float pitch_sign;
    float dot;
    struct Hero *hero;

    if (orbit->frames_left <= 0) {
        return 1;
    }
    step = 1.0f / cosine_interpolate(1.0f, (float)orbit->frames, (float)orbit->frames_left * orbit->inv_frames);
    if (gCamera.blend.kind == CAM_BLEND_ORBIT_HERO) {
        qcopy(&target, hero_pos);
        qcopy(&fwd, &orbit->fwd);
        qcopy(&up, &orbit->up);
        FastVecCross(&side, &fwd, &up);
        compute_camera_angles(goal.v, &cam->pos, &target, &fwd, &side, &up);
    } else {
        /* Around the new camera the goal is distance 0, half a turn from the hero's forward. */
        qcopy(&target, &cam->pos);
        hero = (struct Hero *)g_hero;
        fast_vec_normalize(&fwd, &hero->moby->rot_row0, 1.0f);
        fast_vec_normalize(&up, &hero->moby->rot_row2, 1.0f);
        goal.v[2] = 0.0f;
        goal.v[1] = 0.0f;
        goal.v[0] = DEG(180);
    }
    dyaw = FastSubRots(goal.v[0], orbit->yaw);
    orbit->yaw = FastAddRots(orbit->yaw, dyaw * step);
    dpitch = FastSubRots(goal.v[1], orbit->pitch);
    orbit->pitch = FastAddRots(orbit->pitch, dpitch * step);
    orbit->dist = orbit->dist + (goal.v[2] - orbit->dist) * step;
    fast_vec_normalize(&pos, &fwd, orbit->dist);
    rotate_vector_around_axis(&pos, &pos, &up, orbit->yaw);
    FastVecCross(&side, &pos, &up);
    fast_vec_normalize(&side, &side, 1.0f);
    rotate_vector_around_axis(&pos, &pos, &side, orbit->pitch);
    FastVecAdd(&orbit->pos, &target, &pos);
    if (debug_menu_state.control == 0) {
        qcopy(&gCamera.pos, &orbit->pos);
    }
    /* The turn left to the new camera's forward, about the view's own up axis (view[2]). `yaw` is that turn; after it
       the turn up or down. */
    quaternion_to_rotation_basis(&orbit->rot, view);
    dot = FastVecDot(&view[2], cam);
    FastVecScale(&proj, &view[2], dot);
    FastVecSub(&diff, cam, &proj);
    yaw = DEG(90) - FastArcSin(FastVecDot(&view[0], &diff) / FastVecLength(&diff));
    sign = -1.0f;
    if (FastVecDot(&diff, &view[1]) >= 0.0f) {
        sign = 1.0f;
    }
    yaw = yaw * sign;
    /* Past a quarter turn, turn the view the same way round as the orbit goes. */
    if (absolute_float(dyaw) > DEG(90) && ((dyaw >= 0.0f && sign < 0.0f) || (dyaw < 0.0f && sign >= 0.0f))) {
        if (yaw < 0.0f) {
            yaw += DEG(360);
        } else {
            yaw -= DEG(360);
        }
    }
    turn = yaw * step;
    /* A turn this small gives no usable quaternion axis (assumed). */
    if (absolute_float(turn) < 1e-5f) {
        qcopy(&new_fwd, &view[0]);
        qcopy(&new_side, &view[1]);
    } else {
        build_quaternion_from_axis_angle(&turned_fwd, &view[2], turn);
        rotate_vector_by_quaternion(&new_fwd, &view[0], &turned_fwd);
        rotate_vector_by_quaternion(&new_side, &view[1], &turned_fwd);
    }
    if (absolute_float(yaw) < 1e-5f) {
        qcopy(&turned_fwd, &view[0]);
    } else {
        build_quaternion_from_axis_angle(&turn_quat, &view[2], yaw);
        rotate_vector_by_quaternion(&turned_fwd, &view[0], &turn_quat);
    }
    yaw = DEG(90) - FastArcSin(FastVecDot(&turned_fwd, cam));
    dot = FastVecDot(&turned_fwd, &cam->basis[2]);
    pitch_sign = -1.0f;
    if (dot >= 0.0f) {
        pitch_sign = 1.0f;
    }
    yaw *= pitch_sign;
    rotate_vector_around_axis(&new_fwd, &new_fwd, &new_side, yaw * step);
    /* Side and up are rebuilt from gravity, so the view never rolls. */
    fast_vec_normalize(&gCamera.matrix[0], &new_fwd, 1.0f);
    FastVecCross(&gCamera.matrix[1], &gCamera.matrix[0], hero_gravity_dir);
    fast_vec_normalize(&gCamera.matrix[1], &gCamera.matrix[1], -1.0f);
    FastVecCross(&gCamera.matrix[2], &gCamera.matrix[1], &gCamera.matrix[0]);
    extract_matrix_rotation_quaternion(&orbit->saved_rot, gCamera.matrix);
    extract_matrix_rotation_quaternion(&orbit->rot, gCamera.matrix);
    fast_dec_timer(&orbit->frames_left);
    return 0;
}

/* Steps the running blend toward cam. When it is done, the view becomes exactly the camera's and the blend ends. */
void update_camera_blend(Camera *cam) {
    CamBlend *b = &gCamera.blend;
    int result;

    if (b->kind == CAM_BLEND_LERP) {
        result = step_camera_blend(cam, &b->lerp);
    } else {
        result = step_camera_orbit_blend(cam, &b->orbit);
    }
    if (result != 0) {
        if (debug_menu_state.control == 0) {
            qcopy(&gCamera.matrix[0], &cam->basis[0]);
            qcopy(&gCamera.matrix[1], &cam->basis[1]);
            qcopy(&gCamera.matrix[2], &cam->basis[2]);
            qcopy(&gCamera.pos, &cam->pos);
        }
        b->phase = CAM_BLEND_NONE;
        b->kind = CAM_BLEND_LERP;
    }
}

/* One frame of one shake channel: a cosine that dies out as the square of the frames left. It moves the eye along the
   view's up (matrix[2]), or along its forward (matrix[0]) when along_row0 is set. */
void apply_camera_shake(CameraShake *s, int along_row0) {
    char buf[16];

    if (gCamera.current != 0 && gCamera.current->id == CAMERA_ID_NO_SHAKE) {
        s->frames = 0;
        s->frames_max = 0;
    } else if (s->frames != 0) {
        float ratio;
        float shake;

        /* A new or longer shake sets the length that the fade is measured against. */
        if (s->frames_max < s->frames) {
            s->frames_max = s->frames;
        }
        fast_dec_timer(&s->frames);
        ratio = IntToFloat(s->frames) / IntToFloat(s->frames_max);
        shake = s->amplitude * FastCos(FastNormalizeAngle(IntToFloat(s->frames) * 2.0f)) * ratio * ratio;
        s->offset = shake;
        if (along_row0 == 0) {
            fast_vec_normalize(buf, &gCamera.matrix[2], shake);
        } else {
            fast_vec_normalize(buf, &gCamera.matrix[0], shake);
        }
        FastVecAdd(&gCamera.pos, &gCamera.pos, buf);
    } else {
        s->frames_max = 0;
    }
}
__asm__(".section .text\n\tnop\n");

extern struct Hero g_hero_r __asm__("D_0013F450");
extern f32 Cam_InterpValues_r(f32 *vel, f32 from, f32 to, f32 stiffness, f32 damping, f32 max) __asm__("func_001EC120");

/* Tracks the hero for the cameras: a smoothed up direction and height, the movement along and across up, the last
   yaws, and the moby the hero stands on.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/gameplay/camera/fun_001ed470.c, FUN_001ed470. */
void update_camera_tracking_state(void) {
    Vec4 dir;
    Vec4 proj;
    CameraFollow *f;
    f32 d;
    s32 i;
    struct Moby *m;

    f = &gCamera.follow;
    fast_vec_normalize(&dir, &g_hero_r.gravity_dir, -1.0f);
    qcopy(&f->up_target_prev, &f->up_target);
    qcopy(&f->up_target, &dir);
    /* Gravity flipped over: nudge the goal sideways, or the spring would go straight through zero. */
    if (FastVecDot(&f->up, &dir) < -0.98f) {
        dir.f[0] += 0.2f;
        dir.f[1] += 0.2f;
        dir.f[2] += 0.2f;
    }
    f->up.f[0] = Cam_InterpValues_r(&f->up_vel[0], f->up.f[0], dir.f[0], 0.015f, 0.2f, 0.0f);
    f->up.f[1] = Cam_InterpValues_r(&f->up_vel[1], f->up.f[1], dir.f[1], 0.015f, 0.2f, 0.0f);
    f->up.f[2] = Cam_InterpValues_r(&f->up_vel[2], f->up.f[2], dir.f[2], 0.015f, 0.2f, 0.0f);
    fast_vec_normalize(&f->up, &f->up, 1.0f);

    FastVecSub(&f->hero_delta, &g_hero_r.motion.pos, &f->hero_prev);
    f->hero_dist = FastVecLength(&f->hero_delta);
    d = FastVecDot(&f->hero_delta, &dir);
    f->up_dist = d;
    fast_vec_normalize(&proj, &dir, d);
    qcopy(&f->hero_delta_up, &proj);
    FastVecSub(&f->hero_delta_side, &f->hero_delta, &proj);
    f->side_dist = FastVecLength(&f->hero_delta_side);
    FastVecScale(&f->hero_delta_side, &f->hero_delta_side, 1.0f / f->side_dist);
    qcopy(&f->hero_prev, &g_hero_r.motion.pos);

    if (g_hero_r.camera_id != HERO_CAMERA_JUMP || g_hero_r.state.current == HERO_STATE_WALL_JUMP) {
        f->pos.f[0] = g_hero_r.motion.pos.f[0];
        f->pos.f[1] = g_hero_r.motion.pos.f[1];
        f->pos.f[2] = Cam_InterpValues_r(&f->z_vel, f->pos.f[2], g_hero_r.motion.pos.f[2], 0.0075f, 0.175f, 0.0f);
        f->pos.f[3] = g_hero_r.motion.pos.f[2];
    } else {
        f->pos.f[0] = g_hero_r.motion.pos.f[0];
        f->pos.f[1] = g_hero_r.motion.pos.f[1];
    }

    for (i = 0; i < 4; i++) {
        f->yaw_hist[i] = f->yaw_hist[i + 1];
    }
    f->yaw_hist[i] = g_hero_r.motion.rot.f[2];

    /* The trains move too fast to follow as ground (assumed), so they count as no moby. */
    m = g_hero_r.ground_moby;
    if (m != 0 && m->oclass != MOBY_CLASS_METROPOLIS_TRAIN_CARRIAGE &&
        m->oclass != MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE) {
        if (m == f->ground_moby) {
            f->ground_dz = m->pos.z - f->ground_z;
            /* Too small to be real movement. */
            if (absolute_float(f->ground_dz) < 0.001f) {
                f->ground_dz = 0.0f;
            }
            f->ground_z = f->ground_moby->pos.z;
        } else {
            f->ground_moby = m;
            f->ground_dz = 0.0f;
            f->ground_z = m->pos.z;
        }
    } else {
        f->ground_dz = 0.0f;
        f->ground_moby = 0;
        f->ground_z = g_hero_r.motion.pos.f[2];
    }
}

extern int g_game_mode MACRO_ADDR;

/* Sets gCamera.underwater when the eye is below the water surface. The probe goes from 0.75 above the eye to 0.75
   below it. */
void update_camera_underwater_flag(void) {
    CameraSystem *cam = &gCamera;
    float from[4];
    float to[4];
    int i;

    if (cam->current->id == CAMERA_ID_NO_SHAKE || g_game_mode != GAME_MODE_PLAY) {
        cam->underwater = 0;
        return;
    }
    qcopy(from, &cam->pos);
    qcopy(to, &cam->pos);
    from[2] += 0.75f;
    to[2] -= 0.75f;
    /* Only the surface of water counts. Any other hit is stepped through, six times at most. */
    i = 0;
    while (i < 6 && coll_line_fix(from, to, COLL_NO_SHAPES | COLL_BOTH_SIDES, 0, 0) != 0) {
        if (collision_hit_material() == GROUND_WATER) {
            /* 0.04 of margin, so the near plane does not show through the surface (assumed). */
            float surface = resolve_camera_surface_height(coll_hit_pos, 0) + 0.04f;
            CameraSystem *system = &gCamera;

            if (system->pos.f[2] < surface) {
                system->underwater = 1;
            } else {
                system->underwater = 0;
            }
            return;
        }
        qcopy(from, coll_hit_pos);
        i++;
        from[2] -= 0.01f;
    }
}

extern int cam_coll_flag MACRO_ADDR;
extern int cam_coll_flag_prev MACRO_ADDR;
extern int cam_coll_mode MACRO_ADDR;

extern Hero g_hero_HERO __asm__("D_0013F450");

/* The collision flags of all probes of the camera. */
#define PROBE (COLL_MOVES | COLL_BOTH_SIDES)

/* Picks what the camera's collision probes can hit, from the hero's mode and the ground type. cam_coll_flag is for the
   sphere probe, cam_coll_mode for the line probe. */
void refresh_camera_control_flags(void) {
    CameraFollow *f = &gCamera.follow;
    Hero *g = &g_hero_HERO;
    int st;

    cam_coll_flag = PROBE;
    st = g->state.control_mode;
    /* In water the probes go through the surface. */
    if (st == HERO_MODE_SWIM || st == HERO_MODE_WATER_SURFACE || g->state.current == HERO_STATE_WADE) {
        cam_coll_flag = PROBE | COLL_SKIPS_GROUND;
    }
    {
        /* A hero at the surface with the eye above the water: the surface stops the camera. */
        Hero *g2 = &g_hero_HERO;
        if (g2->state.control_mode != HERO_MODE_SWIM && g2->water_surface_z < gCamera.pos.f[2]) {
            cam_coll_flag = PROBE;
        }
    }
    {
        Hero *g3 = &g_hero_HERO;
        cam_coll_flag_prev = cam_coll_flag;
        cam_coll_flag |= COLL_SKIPS_OPEN;
        /* The line probe goes through the ground type the hero is in, and keeps that until the hero is in another one.
           */
        cam_coll_mode = PROBE | COLL_SKIPS_GROUND | COLL_SKIPS_OPEN;
        if (g3->on_burning_ground) {
            f->coll_bits = COLL_GROUND(GROUND_BURNING);
            cam_coll_mode |= f->coll_bits;
        } else if (g3->on_deadly_ground) {
            f->coll_bits = COLL_GROUND(GROUND_DEADLY);
            cam_coll_mode |= f->coll_bits;
        } else if (g3->on_quicksand) {
            f->coll_bits = COLL_GROUND(GROUND_QUICKSAND);
            cam_coll_mode |= f->coll_bits;
        } else if (g3->on_ice_water) {
            f->coll_bits = COLL_GROUND(GROUND_ICE_WATER);
            cam_coll_mode |= f->coll_bits;
        } else if (g3->in_water) {
            f->coll_bits = 0;
            cam_coll_mode |= f->coll_bits;
        } else {
            cam_coll_mode |= f->coll_bits;
        }
    }
}

extern float gFade MACRO_ADDR;

/* Fades the screen back in: takes fade_rate off gFade each frame until it is 0. */
void advance_timed_camera_control(void) {
    CameraSystem *c = &gCamera;
    float a = c->follow.fade_rate;

    if (a != 0.0f) {
        float t = gFade - a;
        gFade = t;
        if (t <= 0.0f) {
            c->follow.fade_rate = 0.0f;
            gFade = 0.0f;
        }
    }
}

extern int vendor_is_portable;
extern unsigned char gCheats[] MACRO_ADDR;

/* The whole camera update, once per frame: picks the camera, moves the view to it, then adds shake and the underwater
   test. */
void update_camera(void) {
    CameraSystem *c;
    Camera *target;
    CameraShake *v;
    float m[16];

    /* With the vendor open the view cuts from camera to camera. When the PDA opened it, the camera stays where it
       is. */
    if (g_game_mode == GAME_MODE_VENDOR) {
        if (vendor_is_portable != 0) {
            return;
        }
        {
            CamBlend *b = &gCamera.blend;
            b->phase = CAM_BLEND_NONE;
            b->kind = CAM_BLEND_LERP;
        }
    }
    c = &gCamera;
    c->frames++;
    advance_timed_camera_control();
    refresh_camera_control_flags();
    update_camera_tracking_state();
    UpdateAllCameras();
    target = c->current;
    /* The switch asked for a blend: CAM_BLEND_START or CAM_BLEND_RESTART. */
    if ((unsigned short)(c->blend.phase - CAM_BLEND_START) < 2) {
        start_camera_blend(c->previous);
    }
    if (c->blend.phase == CAM_BLEND_RUNNING) {
        update_camera_blend(target);
    } else {
        DebugMenu *st = &debug_menu_state;
        if (st->control != 0) {
            goto frozen;
        }
        qcopy(&c->pos, &target->pos);
        qcopy(&c->matrix[0], &target->basis[0]);
        qcopy(&c->matrix[1], &target->basis[1]);
        qcopy(&c->matrix[2], &target->basis[2]);
    }
    {
        DebugMenu *st = &debug_menu_state;
        if (st->control == 0) {
            copy_matrix_rotation(m, camera_rows);
            matrix_to_euler(m, CAMERA_FROM(camera_rows, matrix, rot));
        }
    }
frozen:
    /* KEPT: the view's fields are reached from the shake pointer, as retail does. */
    v = gCamera.shake;
    apply_camera_shake(&v[0], 0);
    apply_camera_shake(&v[1], 1);
    update_camera_underwater_flag();
    update_camera_environment_from_regions(CAMERA_FROM(v, shake, pos));
    /* A mirrored level flips the view, so its side vector has to turn round too. */
    if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
        FastVecCross(CAMERA_FROM(v, shake, matrix[1]), CAMERA_FROM(v, shake, matrix[2]),
                     CAMERA_FROM(v, shake, matrix[0]));
    }
}

LINKER_REMNANT("asm/remnants/text", func_001EDFD8);
