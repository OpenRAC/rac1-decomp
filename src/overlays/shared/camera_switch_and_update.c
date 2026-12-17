/*
 * The level build's copy of the camera update, shared by all levels. The executable's is src/game/gameplay/camera.c;
 * docs/game/camera.md says which functions have one copy and which have two.
 * Starts at 0x001EB508 (was camera_001EB508.c).
 */
#include "common.h"
#include "include_asm.h"
#include "structs/camera.h"
#include "structs/debug_menu.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/gameplay/camera.h"
#include "game/render/effects.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/shared_levels.h"
#include "data/shared_levels.h"
#include "game/math/fastfunc.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "enums/ground_type.h"
#include "enums/cheat.h"
extern Hero g_hero;

/* The level copies of the camera tables (include/structs/camera.h). */
extern Camera gCameraSlotsLvl[];
extern CameraDef *camera_descriptors MACRO_ADDR;
extern CameraType gCameraTypesLvl[];
extern DebugMenu gDebugFreeCamLvl;

extern int gCamPostUpdCountLvl MACRO_ADDR;
extern void (*gCamPostUpdFuncsLvl[])(void);

/* Runs the callbacks queued for after the camera update, then empties the queue. */
void Camera_RunQueuedCallbacks(void) {
    int i;
    for (i = 0; i < gCamPostUpdCountLvl; i++) {
        gCamPostUpdFuncsLvl[i]();
    }
    gCamPostUpdCountLvl = 0;
}
INCLUDE_ASM("asm/overlays", func_L00_001EB564);
/* Returns the camera slot (gCameraSlotsLvl) whose id is id, or 0 when none.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/camera/001eb188.c, FUN_L00_001eb1f8. */
Camera *find_camera_record_by_id(int id) {
    s32 p;
    s32 e;
    s16 v;
    p = (s32)&gCameraSlotsLvl[0];
    e = p + CAMERA_SLOT_COUNT * (s32)sizeof(Camera);
    for (;;) {
        v = ((Camera *)p)->id;
        if (v != id) {
            p += sizeof(Camera);
            if (p < e)
                continue;
            return 0;
        }
        return (Camera *)p;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_001EB598);
INCLUDE_ASM("asm/overlays", func_L00_001EB5A8);
LINKER_REMNANT("asm/overlays", func_L00_001EB5B0);

/* Cam_InterpValues for angles: steers vel toward the angle to (the shortest way round, from
   the current angle from), clamps the step to max when max is set, and returns the angle plus vel
   through FastAddRots. Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/camera/init_camera_system.c, FUN_L00_001eb328. */
float rope_spring_turn(float *vel, float from, float to, float stiffness, float damping, float max) {
    float t = FastSubRots(to, from);
    *vel = *vel + (stiffness * t - damping * *vel);
    if (max != 0.0f) {
        if (*vel > max)
            *vel = max;
        else if (*vel < -max)
            *vel = -max;
    }
    if (*vel > absolute_float(t))
        *vel = absolute_float(t);
    else if (*vel < -absolute_float(t))
        *vel = -absolute_float(t);
    return FastAddRots(from, *vel);
}
extern CameraSystem gCameraLvl;

/* Lets any eligible camera take over from the current one. */
void initialize_camera_record_handoff_defaults(void) {
    CameraSystem *g = &gCameraLvl;
    g->current->transition_state = CAMERA_TRANSITION_RELEASED;
    g->current->handoff_state = 0;
}
/* Plain declarations SwitchCamera needs before it (the level names are macros in include/names.h). */
extern u8 gCamPrevStateLvl[];

extern s32 truncate_float_to_s32(f32);
extern s32 g_current_level_index MACRO_ADDR;

/* Switches the active camera to next_camera: picks the blend from the old camera's transition_state and the new one's info->blend_kind (1 eased, 5 orbit, 3/6 hand-off), then installs it and swaps the state buffers. Level copy of switch_active_camera_record. Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/fun_001ebf10.c, switch_active_camera_record. */
void SwitchCamera(Camera *next_camera) {
    Camera *previous_camera;
    CameraInfo *info;
    f32 transition_duration;
    f32 mode_one_duration;
    f32 handoff_duration;
    f32 *previous_position;
    Vec4f *position;
    s32 blend_kind = 0;
    s32 previous_transition_state;

    info = camera_descriptors[next_camera->def_index].info;
    previous_camera = gCameraLvl.current;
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
            gCameraLvl.blend.next_kind = CAM_BLEND_LERP;
            if (mode_one_duration > 0.0f) {
                gCameraLvl.blend.lerp.pos_rate_cfg = mode_one_duration;
                gCameraLvl.blend.lerp.rot_rate_cfg = mode_one_duration;
            } else {
                gCameraLvl.blend.lerp.pos_rate_cfg = 0.018f;
                gCameraLvl.blend.lerp.rot_rate_cfg = 0.018f;
            }
        } else if (blend_kind == CAMERA_SWITCH_ORBIT) {
            transition_duration = next_camera->blend_time;
            gCameraLvl.blend.next_kind = CAM_BLEND_ORBIT_HERO;
            if (transition_duration > 0.0f) {
                gCameraLvl.blend.orbit.frames = truncate_float_to_s32(transition_duration);
            } else {
                gCameraLvl.blend.orbit.frames = 40;
            }
        }
        if (gCameraLvl.blend.phase == CAM_BLEND_NONE) {
            gCameraLvl.blend.phase = CAM_BLEND_START;
        } else {
            gCameraLvl.blend.phase = CAM_BLEND_RESTART;
        }
    } else if (previous_transition_state == CAMERA_TRANSITION_HANDOFF ||
               previous_transition_state == CAMERA_TRANSITION_HANDOFF_LERP || blend_kind == CAMERA_SWITCH_HANDOFF ||
               blend_kind == CAMERA_SWITCH_HANDOFF_LERP) {
        /* The new camera starts from the old one's view, then moves by its own rules. */
        qcopy(&next_camera->pos, &previous_camera->pos);
        qcopy(&next_camera->basis[0], &previous_camera->basis[0]);
        qcopy(&next_camera->basis[1], &previous_camera->basis[1]);
        qcopy(&next_camera->basis[2], &previous_camera->basis[2]);
        next_camera->handoff_state = 2;
        if (previous_camera->transition_state == CAMERA_TRANSITION_HANDOFF_LERP ||
            blend_kind == CAMERA_SWITCH_HANDOFF_LERP) {
            handoff_duration = next_camera->blend_time;
            gCameraLvl.blend.next_kind = CAM_BLEND_LERP;
            if (handoff_duration > 0.0f) {
                gCameraLvl.blend.lerp.pos_rate_cfg = handoff_duration;
                gCameraLvl.blend.lerp.rot_rate_cfg = handoff_duration;
            } else {
                gCameraLvl.blend.lerp.pos_rate_cfg = 0.018f;
                gCameraLvl.blend.lerp.rot_rate_cfg = 0.018f;
                if (g_current_level_index == LEVEL_NOVALIS) {
                    gCameraLvl.blend.lerp.pos_rate_cfg = 0.01f;
                    gCameraLvl.blend.lerp.rot_rate_cfg = 0.01f;
                }
            }
            if (gCameraLvl.blend.phase == CAM_BLEND_NONE) {
                gCameraLvl.blend.phase = CAM_BLEND_START;
            } else {
                gCameraLvl.blend.phase = CAM_BLEND_RESTART;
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
    previous_camera->handoff_state = 0;
    previous_camera->hard_cut = 0;
    gCameraLvl.previous = previous_camera;
    FastMemCopy(gCamPrevStateLvl, gCamPrevStateLvl - CAMERA_STATE_SIZE, CAMERA_STATE_SIZE);
    gCameraLvl.previous->state_buf = gCamPrevStateLvl;
    gCameraLvl.current = next_camera;
    next_camera->state_buf = gCamPrevStateLvl - CAMERA_STATE_SIZE;
    gCameraLvl.frames = 0;
    Camera_runSetupToNewCam(next_camera);
    BackupCurrentCam();
    /* The debug free camera owns the view while it is on. */
    if (gDebugFreeCamLvl.control == 0) {
        qcopy(&gCameraLvl.pos, &next_camera->pos);
    }
    previous_position = &next_camera->prev_pos.x;
    previous_position[0] = next_camera->pos.x;
    previous_position[1] = position->y;
    previous_position[2] = position->z;
}

/* Picks this frame's camera from the slots, switches to it if it changed, and updates it. Level copy of
   UpdateAllCameras. */
int UpdateAllCamerasLvl(void) {
    Camera *best = gCameraLvl.current;
    int i;
    int found = 0;
    void (*fn)(Camera *);
    float *p;
    float *q;

    /* This runs the exit hook: in level code the two hook wrappers share one name (docs/game/camera.md, section 1). */
    Camera_runSetupToNewCam(best);
    /* Each winner has to be beaten by the next one, so the slot order settles ties. */
    for (i = 0; i < CAMERA_SLOT_COUNT; i++) {
        if (level_camera_present_flags[i] != 0) {
            Camera *slot = &gCameraSlotsLvl[i];
            if (slot != best && Camera_ActivationCheckPriority(slot, best) != 0) {
                best = slot;
                found = 1;
            }
        }
    }
    if (found) {
        SwitchCamera(best);
    }
    fn = gCameraTypesLvl[best->type].update;
    Camera_handleCollWithHero(best);
    if (fn) {
        fn(best);
    }
    p = &best->pos.x;
    q = &best->prev_pos.x;
    q[0] = p[0];
    q[1] = p[1];
    q[2] = p[2];
    Camera_RunQueuedCallbacks();
    return -1;
}

/* Starts an orbit around the hero: keeps the hero's axes, and the yaw, pitch and distance the view has from there.
   Joined to the fragment that follows it (config/overlays/joined.tsv): the catalogue splits the delay slot of the
   final jr off. */
void Camera_CaptureHeroRelativeView(void) {
    float a[4];
    float b[4];
    float c[4];
    struct Hero *g = &g_hero;
    CamBlend *d = &gCameraLvl.blend;

    vec_scale_to_length(a, &g->moby->rot_row0, 1.0f);
    vec_scale_to_length(b, &g->moby->rot_row1, 1.0f);
    vec_scale_to_length(c, &g->moby->rot_row2, 1.0f);
    qcopy(&d->orbit.fwd, a);
    qcopy(&d->orbit.up, c);
    compute_camera_angles(&d->orbit.yaw, &d->orbit.pos, &g->motion.pos, a, b, c);
    qcopy(&d->orbit.rot, &d->orbit.saved_rot);
}
/* gCameraLvl.blend.phase under its own symbol: through the struct, the compiler keeps the address in a register across
   the calls, and retail does not. */
extern short camera_blend_phase NOT_SDA;

/* Starts the blend the switch asked for. It keeps the view to leave: from, the previous camera, or the blend that was
   still running. Level copy of start_camera_blend. */
void Camera_CaptureTransform(Camera *from) {
    CamBlend *r = &gCameraLvl.blend;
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
            Camera_CaptureHeroRelativeView();
        } else {
            struct Hero *g = &g_hero;

            vec_scale_to_length(local0, &g->moby->rot_row0, 1.0f);
            vec_scale_to_length(local1, &g->moby->rot_row1, 1.0f);
            vec_scale_to_length(local2, &g->moby->rot_row2, 1.0f);
            /* KEPT: r - 0xF0 is &gCameraLvl.current, read through the blend pointer as retail does. */
            compute_camera_angles(&r->orbit.yaw, &from->pos, &(*(Camera **)((char *)r - 0xF0))->pos, local0, local1,
                                  local2);
            extract_matrix_rotation_quaternion(&r->orbit.rot, from);
            qcopy(&r->orbit.saved_rot, &r->orbit.rot);
        }
    } else {
        /* A blend was cut short: go on from where it got to, in the form the new kind needs. */
        sub = r->next_kind;
        if (sub == CAM_BLEND_ORBIT_HERO) {
            save_camera_vectors();
            Camera_CaptureHeroRelativeView();
        } else if (sub == CAM_BLEND_ORBIT) {
            save_camera_vectors();
            qcopy(&r->orbit.rot, &r->orbit.saved_rot);
        } else if (sub == CAM_BLEND_LERP) {
            restore_camera_vectors();
        }
    }
    camera_blend_phase = CAM_BLEND_RUNNING;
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

        o->frames_left = scale_ticks(n);
        o->inv_frames = 1.0f / IntToFloat(o->frames_left);
    }
}
extern int camera_collision_mask SDATA(camera_collision_mask);
extern int gCamSphereMaskBaseLvl MACRO_ADDR;
extern int gCamSphereMaskLvl_w __asm__("D_L00_0015F05C") MACRO_ADDR;
extern int D_L00_0015F05C_g SDATA(D_L00_0015F05C);

/* Picks what the camera's collision probes can hit, from the hero's mode and the ground type. Level copy of
   refresh_camera_control_flags, joined with the two pieces after it (config/overlays/joined.tsv). */
void Camera_PickCollisionMasksLvl(void) {
    CameraFollow *d = &gCameraLvl.follow;

    D_L00_0015F05C_g = 20;
    /* In water (HERO_MODE_SWIM, HERO_MODE_WATER_SURFACE) the probes also hit what bit 0x20 stands for: the surface
       (assumed). */
    {
        Hero *g = &g_hero;
        if ((unsigned int)(g->state.control_mode - HERO_MODE_SWIM) < 2 || g->state.current == HERO_STATE_WADE) {
            gCamSphereMaskLvl_w = 0x34;
        }
    }
    {
        Hero *g = &g_hero;
        /* A hero at the surface with the eye above the water: the surface must not stop the camera. */
        if (g->state.control_mode != HERO_MODE_SWIM) {
            if (g->water_surface_z < gCameraLvl.pos.f[2]) {
                gCamSphereMaskLvl_w = 0x14;
            }
        }
    }
    {
        int v = gCamSphereMaskLvl_w;
        gCamSphereMaskBaseLvl = v;
        gCamSphereMaskLvl_w = v | 0x80;
    }
    /* The line probe also carries a ground type, in bits 8 and up. It stays until the hero is on another one. */
    camera_collision_mask = 0xB4;
    {
        Hero *g = &g_hero;
        if (g->on_burning_ground) {
            d->coll_bits = COLL_GROUND(GROUND_BURNING);
            camera_collision_mask = 0xB4 | COLL_GROUND(GROUND_BURNING);
            return;
        }
        if (g->on_deadly_ground) {
            d->coll_bits = COLL_GROUND(GROUND_DEADLY);
            camera_collision_mask = 0xB4 | COLL_GROUND(GROUND_DEADLY);
            return;
        }
        if (g->on_quicksand) {
            d->coll_bits = COLL_GROUND(GROUND_QUICKSAND);
            camera_collision_mask = 0xB4 | COLL_GROUND(GROUND_QUICKSAND);
            return;
        }
        if (g->on_sink_ground) {
            d->coll_bits = COLL_GROUND(GROUND_SINK);
            camera_collision_mask = 0xB4 | COLL_GROUND(GROUND_SINK);
            return;
        }
        if (g->base_condition != 0) {
            d->coll_bits = 0;
            camera_collision_mask = 0xB4;
            return;
        }
        camera_collision_mask = d->coll_bits | 0xB4;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_001ED380);
INCLUDE_ASM("asm/overlays", func_L00_001ED3D4);
extern int cinematic_mode MACRO_ADDR;
extern int vendor_menu_field_40;
extern unsigned char gCheats[] MACRO_ADDR;

/* The whole camera update, once per frame. Level copy of update_camera, joined with Camera_UpdateFrame_store_tail and
   Camera_UpdateFrame_body_tail (config/overlays/joined.tsv). */
void Camera_UpdateFrame(void) {
    CameraSystem *c;
    Camera *target;
    CameraShake *v;
    float m[16];

    /* Mode 5 cuts between its cameras, and an open menu stops them. */
    if (cinematic_mode == 5) {
        if (vendor_menu_field_40 != 0) {
            return;
        }
        {
            CamBlend *b = &gCameraLvl.blend;
            b->phase = CAM_BLEND_NONE;
            b->kind = CAM_BLEND_LERP;
        }
    }
    c = &gCameraLvl;
    c->frames++;
    advance_timed_camera_control();
    Camera_PickCollisionMasksLvl();
    update_camera_tracking_state();
    UpdateAllCamerasLvl();
    target = c->current;
    /* The switch asked for a blend: CAM_BLEND_START or CAM_BLEND_RESTART. */
    if ((unsigned short)(c->blend.phase - 1) < 2) {
        Camera_CaptureTransform(c->previous);
    }
    if (c->blend.phase == CAM_BLEND_RUNNING) {
        update_camera_blend((char *)target);
    } else {
        DebugMenu *st = &gDebugFreeCamLvl;
        if (st->control != 0) {
            goto frozen;
        }
        qcopy(&c->pos, &target->pos);
        qcopy(&c->matrix[0], &target->basis[0]);
        qcopy(&c->matrix[1], &target->basis[1]);
        qcopy(&c->matrix[2], &target->basis[2]);
    }
    {
        DebugMenu *st = &gDebugFreeCamLvl;
        if (st->control == 0) {
            copy_matrix_rotation(m, gCameraLvl.matrix);
            matrix_to_euler(m, &gCameraLvl.rot);
        }
    }
frozen:
    /* KEPT: the view's fields are reached from the shake pointer, as retail does. */
    v = gCameraLvl.shake;
    apply_camera_shake((char *)&v[0], 0);
    apply_camera_shake((char *)&v[1], 1);
    update_camera_underwater_flag();
    update_camera_environment_from_regions((char *)v - 0x20); /* &gCameraLvl.pos */
    /* A mirrored level flips the view, so its side vector has to turn round too. */
    if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
        FastVecCross((char *)v + 0x200, (char *)v + 0x210, (char *)v + 0x1F0); /* matrix[1] = matrix[2] x matrix[0] */
    }
}
INCLUDE_ASM("asm/overlays", func_L00_001ED460);
INCLUDE_ASM("asm/overlays", func_L00_001ED464);

/* Returns the row of gCameraTypesLvl for a camera id, or the row of the -1 that ends the table. */
int find_camera_table_index_by_id(int key) {
    int i = 0;
    while (gCameraTypesLvl[i].id != -1 && gCameraTypesLvl[i].id != key) {
        i++;
    }
    return i;
}
extern char active_camera_saved_state_storage[];

/* Cuts to the camera behind the hero, as after a load or a respawn. */
void init_camera_system(void) {
    CameraSystem *g = &gCameraLvl;
    float *s, *d, *t, *u;
    Camera *a;
    if (g->current != 0) {
        g->current->hard_cut = 0;
        g->current->handoff_state = 0;
        g->current->transition_state = CAMERA_TRANSITION_NONE;
    }
    g->current = find_camera_record_by_id(CAMERA_ID_BEHIND_HERO);
    g->current->hard_cut = 1;
    g->current->state_buf = active_camera_saved_state_storage;
    g->blend.phase = CAM_BLEND_NONE;
    update_camera_tracking_state();
    Camera_runSetupToNewCam(g->current);
    BackupCurrentCam();
    a = g->current;
    s = g->pos.f;
    qcopy(s, &a->pos);
    d = &a->prev_pos.x;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    t = (float *)(&g_hero.motion.pos);
    u = g->follow.pos.f;
    u[0] = t[0];
    u[1] = t[1];
    u[2] = t[2];
}

/* Inverse of compute_camera_angles: out = origin + the point at polar (yaw, pitch, distance). */
void compute_position_from_spherical_offset(float *out, float *polar, void *origin) {
    out[0] = polar[2] * FastCos(polar[1]) * FastCos(polar[0]);
    out[1] = polar[2] * FastCos(polar[1]) * FastSin(polar[0]);
    out[2] = polar[2] * FastSin(polar[1]);
    *(int *)(out + 3) = 0;
    FastVecAdd(out, out, origin);
}
typedef float W[4] __attribute__((aligned(16)));

extern void FastVecSub_3(float *, float *, float *) __asm__("func_001F9BF0");
/* polar = (yaw, pitch, distance) of pos as seen from origin. */
int compute_spherical_offset_from_positions(float *polar, float *pos, float *origin) {
    W v;
    float t;
    FastVecSub_3(v, pos, origin);
    polar[1] = fast_atan2(vector_length_xy(v), v[2]);
    t = fast_atan2(v[0], v[1]);
    /* BUG: the result is dropped, so the yaw jumps by a full turn where it wraps. */
    FastSubRots(t, polar[0]);
    polar[0] = t;
    polar[2] = FastVecLength(v);
    return 0;
}
extern void FastVecSub_3(float *, float *, float *) __asm__("func_001F9BF0");
extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern int coll_sphere_v(void *, int, void *, float) __asm__("func_L00_001F10E0");
extern W coll_hit_position;
extern int gCamSphereMaskLvl SDATA(gCamSphereMaskLvl);

/* Moves the view from its last position to pos in steps of 0.9 * r, so that a sphere of radius r cannot pass through
   a wall. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_camera_001eb188.c, FUN_L00_001ed6a8. */
void resolve_camera_movement_collisions(float *pos, float r) {
    W d;
    W v;
    Camera *o = gCameraLvl.current;
    float *src = &o->prev_pos.x;
    int n, i, j;
    struct Hero *base;
    float *q;

    v[0] = src[0];
    v[1] = src[1];
    v[2] = src[2];
    ((int *)v)[3] = 0;
    /* snap asks for the exact position once, walls or not. */
    if (o->snap != 0) {
        if (gDebugFreeCamLvl.control == 0) {
            qcopy(&gCameraLvl.pos, pos);
        }
        o->snap = 0;
        return;
    }
    FastVecSub_3(d, pos, v);
    n = truncate_float_to_s32_r(FastVecLength(d) / (r * 0.9f)) + 1;
    divide_vector_xyz(d, d, IntToFloat(n));
    qcopy(pos, v);
    for (i = 0; i < n; i++) {
        q = coll_hit_position;
        FastVecAdd(pos, pos, d);
        base = &g_hero;
        /* Each hit pushes the sphere out, which can push it into another wall; six tries at most. */
        for (j = 0; j < 6 && coll_sphere_v(pos, gCamSphereMaskLvl, *(void **)&base->moby, r); j++) {
            qcopy(pos, q);
            {
                Camera *t = gCameraLvl.current;
                if (t->hit_wall == 0) {
                    t->hit_wall = 1;
                }
            }
        }
    }
    if (gDebugFreeCamLvl.control == 0) {
        qcopy(&gCameraLvl.pos, pos);
    }
}
LINKER_REMNANT("asm/overlays", func_L00_001EDBF8);
