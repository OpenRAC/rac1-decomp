/*
 * The level build's copy of the camera update, shared by all levels. The executable's is src/game/gameplay/camera.c;
 * docs/game/camera.md says which functions have one copy and which have two.
 * Starts at 0x001EB508 (was camera_001EB508.c).
 */
#include "common.h"
#include "include_asm.h"
#include "enums/game_mode.h"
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
/* Not a function: the end of the one before it, as all the pieces of this kind in this file. */
INCLUDE_ASM("asm/overlays", func_L00_001EB564);
/* Returns the camera slot (gCameraSlotsLvl) whose id is id, or 0 when none.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/camera/001eb188.c, FUN_L00_001eb1f8.
   */
Camera *find_camera_record_by_id(int id) {
    s32 slot;
    s32 end;
    s16 slot_id;
    slot = (s32)&gCameraSlotsLvl[0];
    end = slot + CAMERA_SLOT_COUNT * (s32)sizeof(Camera);
    for (;;) {
        slot_id = ((Camera *)slot)->id;
        if (slot_id != id) {
            slot += sizeof(Camera);
            if (slot < end)
                continue;
            return 0;
        }
        return (Camera *)slot;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_001EB598);
INCLUDE_ASM("asm/overlays", func_L00_001EB5A8);
LINKER_REMNANT("asm/overlays", func_L00_001EB5B0);

/* One frame of a spring for an angle: returns `from` moved toward `to`, the shorter way round. vel is its speed; the
   step never goes past the goal, nor over max when that is not 0. Cam_InterpValues does the same for a plain number.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/camera/init_camera_system.c, FUN_L00_001eb328. */
float camera_smooth_angle(float *vel, float from, float to, float stiffness, float damping, float max) {
    float left = FastSubRots(to, from);
    *vel = *vel + (stiffness * left - damping * *vel);
    if (max != 0.0f) {
        if (*vel > max)
            *vel = max;
        else if (*vel < -max)
            *vel = -max;
    }
    if (*vel > absolute_float(left))
        *vel = absolute_float(left);
    else if (*vel < -absolute_float(left))
        *vel = -absolute_float(left);
    return FastAddRots(from, *vel);
}
extern CameraSystem gCameraLvl;

/* Lets any eligible camera take over from the current one. */
void release_current_camera(void) {
    CameraSystem *cameras = &gCameraLvl;
    cameras->current->transition_state = CAMERA_TRANSITION_RELEASED;
    cameras->current->handoff_state = CAMERA_NOT_HANDED_OFF;
}
/* Plain declarations SwitchCamera needs before it (the level names are macros in include/names.h). */
extern u8 gCamPrevStateLvl[];

extern s32 truncate_float_to_s32(f32);
extern s32 g_current_level_index MACRO_ADDR;

/* Rate of an eased blend between two cameras: 56 frames. */
#define BLEND_RATE 0.018f
#define BLEND_RATE_NOVALIS 0.01f /* after a hand-off on Novalis: 100 */
#define ORBIT_BLEND_FRAMES 40

/* Makes next_camera the current one. How the view gets there comes from what the old camera asked for
   (transition_state) and from the new one's row (info->blend_kind); without either it is a cut. Level copy of
   switch_active_camera_record. Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/fun_001ebf10.c,
   switch_active_camera_record. */
void SwitchCamera(Camera *next_camera) {
    Camera *previous_camera;
    CameraInfo *info;
    f32 orbit_frames;
    f32 lerp_rate;
    f32 handoff_rate;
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
        /* When the old camera asked for a blend and the new one has no kind of its own, the last blend settings
           stay. */
        if (blend_kind == CAMERA_SWITCH_LERP) {
            lerp_rate = next_camera->blend_time;
            gCameraLvl.blend.next_kind = CAM_BLEND_LERP;
            if (lerp_rate > 0.0f) {
                gCameraLvl.blend.lerp.pos_rate_cfg = lerp_rate;
                gCameraLvl.blend.lerp.rot_rate_cfg = lerp_rate;
            } else {
                gCameraLvl.blend.lerp.pos_rate_cfg = BLEND_RATE;
                gCameraLvl.blend.lerp.rot_rate_cfg = BLEND_RATE;
            }
        } else if (blend_kind == CAMERA_SWITCH_ORBIT) {
            orbit_frames = next_camera->blend_time;
            gCameraLvl.blend.next_kind = CAM_BLEND_ORBIT_HERO;
            if (orbit_frames > 0.0f) {
                gCameraLvl.blend.orbit.frames = truncate_float_to_s32(orbit_frames);
            } else {
                gCameraLvl.blend.orbit.frames = ORBIT_BLEND_FRAMES;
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
        next_camera->handoff_state = CAMERA_HANDED_OFF;
        if (previous_camera->transition_state == CAMERA_TRANSITION_HANDOFF_LERP ||
            blend_kind == CAMERA_SWITCH_HANDOFF_LERP) {
            handoff_rate = next_camera->blend_time;
            gCameraLvl.blend.next_kind = CAM_BLEND_LERP;
            if (handoff_rate > 0.0f) {
                gCameraLvl.blend.lerp.pos_rate_cfg = handoff_rate;
                gCameraLvl.blend.lerp.rot_rate_cfg = handoff_rate;
            } else {
                gCameraLvl.blend.lerp.pos_rate_cfg = BLEND_RATE;
                gCameraLvl.blend.lerp.rot_rate_cfg = BLEND_RATE;
                if (g_current_level_index == LEVEL_NOVALIS) {
                    gCameraLvl.blend.lerp.pos_rate_cfg = BLEND_RATE_NOVALIS;
                    gCameraLvl.blend.lerp.rot_rate_cfg = BLEND_RATE_NOVALIS;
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
    previous_camera->handoff_state = CAMERA_NOT_HANDED_OFF;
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

/* Calls the exit hook of a camera's type, as Camera_Exit does in the main program. It differs from the level's
   Camera_runSetupToNewCam only in the offset of the hook, so the two have one symbol. */
#define Camera_ExitLvl Camera_runSetupToNewCam

/* Picks this frame's camera from the slots, switches to it if it changed, and updates it. Level copy of
   UpdateAllCameras. */
int UpdateAllCamerasLvl(void) {
    Camera *best = gCameraLvl.current;
    int i;
    int found = 0;
    void (*update)(Camera *);
    float *pos;
    float *prev_pos;

    Camera_ExitLvl(best);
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
    update = gCameraTypesLvl[best->type].update;
    Camera_handleCollWithHero(best);
    if (update) {
        update(best);
    }
    pos = &best->pos.x;
    prev_pos = &best->prev_pos.x;
    prev_pos[0] = pos[0];
    prev_pos[1] = pos[1];
    prev_pos[2] = pos[2];
    Camera_RunQueuedCallbacks();
    return -1;
}

/* Starts an orbit around the hero: keeps the hero's axes, and the yaw, pitch and distance the view has from there. */
void Camera_CaptureHeroRelativeView(void) {
    float forward[4];
    float side[4];
    float up[4];
    struct Hero *hero = &g_hero;
    CamBlend *blend = &gCameraLvl.blend;

    vec_scale_to_length(forward, &hero->moby->rot_row0, 1.0f);
    vec_scale_to_length(side, &hero->moby->rot_row1, 1.0f);
    vec_scale_to_length(up, &hero->moby->rot_row2, 1.0f);
    qcopy(&blend->orbit.fwd, forward);
    qcopy(&blend->orbit.up, up);
    compute_camera_angles(&blend->orbit.yaw, &blend->orbit.pos, &hero->motion.pos, forward, side, up);
    qcopy(&blend->orbit.rot, &blend->orbit.saved_rot);
}
/* gCameraLvl.blend.phase under its own symbol: through the struct, the compiler keeps the address in a register across
   the calls, and retail does not. */
extern short camera_blend_phase NOT_SDA;

/* Starts the blend the switch asked for. It keeps the view to leave: from, the previous camera, or the blend that was
   still running. Level copy of start_camera_blend. */
void Camera_CaptureTransform(Camera *from) {
    CamBlend *blend = &gCameraLvl.blend;
    char forward[16];
    char side[16];
    char up[16];
    unsigned char kind;

    if (blend->phase == CAM_BLEND_START) {
        /* Nothing was blending, so the view to leave is the old camera's own. */
        kind = blend->next_kind;
        if (kind == CAM_BLEND_LERP) {
            qcopy(&blend->lerp.pos, &from->pos);
            extract_matrix_rotation_quaternion(&blend->lerp.rot, from);
        } else if (kind == CAM_BLEND_ORBIT_HERO) {
            qcopy(&blend->orbit.pos, &from->pos);
            extract_matrix_rotation_quaternion(&blend->orbit.saved_rot, from);
            Camera_CaptureHeroRelativeView();
        } else {
            struct Hero *hero = &g_hero;

            vec_scale_to_length(forward, &hero->moby->rot_row0, 1.0f);
            vec_scale_to_length(side, &hero->moby->rot_row1, 1.0f);
            vec_scale_to_length(up, &hero->moby->rot_row2, 1.0f);
            /* KEPT: blend - 0xF0 is &gCameraLvl.current, read through the blend pointer as retail does. */
            compute_camera_angles(&blend->orbit.yaw, &from->pos, &(*(Camera **)((char *)blend - 240))->pos, forward,
                                  side, up);
            extract_matrix_rotation_quaternion(&blend->orbit.rot, from);
            qcopy(&blend->orbit.saved_rot, &blend->orbit.rot);
        }
    } else {
        /* A blend was cut short: go on from where it got to, in the form the new kind needs. */
        kind = blend->next_kind;
        if (kind == CAM_BLEND_ORBIT_HERO) {
            save_camera_vectors();
            Camera_CaptureHeroRelativeView();
        } else if (kind == CAM_BLEND_ORBIT) {
            save_camera_vectors();
            qcopy(&blend->orbit.rot, &blend->orbit.saved_rot);
        } else if (kind == CAM_BLEND_LERP) {
            restore_camera_vectors();
        }
    }
    camera_blend_phase = CAM_BLEND_RUNNING;
    blend->kind = blend->next_kind;
    if (blend->kind == CAM_BLEND_LERP) {
        CamBlendLerp *lerp = &blend->lerp;

        lerp->pos_rate = lerp->pos_rate_cfg;
        lerp->pos_t = 0;
        qcopy(&blend->lerp.from_pos, &blend->lerp.pos);
        lerp->rot_t = 0;
        lerp->rot_rate = lerp->rot_rate_cfg;
        qcopy(&blend->lerp.from_rot, &blend->lerp.rot);
    } else {
        CamBlendOrbit *orbit = &blend->orbit;
        int frames = ++orbit->frames;

        orbit->frames_left = scale_ticks(frames);
        orbit->inv_frames = 1.0f / IntToFloat(orbit->frames_left);
    }
}
extern int camera_collision_mask SDATA(camera_collision_mask);
extern int gCamSphereMaskBaseLvl MACRO_ADDR;
extern int gCamSphereMaskLvl_w __asm__("D_L00_0015F05C") MACRO_ADDR;
extern int gCamSphereMaskLvl_gp SDATA(D_L00_0015F05C);

/* The collision flags of the two kinds of probe. */
#define SPHERE_MASK (COLL_MOVES | COLL_BOTH_SIDES)
#define SPHERE_MASK_WATER (SPHERE_MASK | COLL_SKIPS_GROUND)
#define LINE_MASK (SPHERE_MASK_WATER | COLL_SKIPS_OPEN)

/* Picks what the camera's collision probes can hit, from the hero's mode and the ground type. Level copy of
   refresh_camera_control_flags. */
void Camera_PickCollisionMasksLvl(void) {
    CameraFollow *follow = &gCameraLvl.follow;

    gCamSphereMaskLvl_gp = SPHERE_MASK;
    /* In water (HERO_MODE_SWIM, HERO_MODE_WATER_SURFACE) the probes go through its surface. */
    {
        Hero *hero = &g_hero;
        if ((unsigned int)(hero->state.control_mode - HERO_MODE_SWIM) < 2 || hero->state.current == HERO_STATE_WADE) {
            gCamSphereMaskLvl_w = SPHERE_MASK_WATER;
        }
    }
    {
        Hero *hero = &g_hero;
        /* A hero at the surface with the eye above the water: the surface stops the camera. */
        if (hero->state.control_mode != HERO_MODE_SWIM) {
            if (hero->water_surface_z < gCameraLvl.pos.f[2]) {
                gCamSphereMaskLvl_w = SPHERE_MASK;
            }
        }
    }
    {
        int mask = gCamSphereMaskLvl_w;
        gCamSphereMaskBaseLvl = mask;
        gCamSphereMaskLvl_w = mask | COLL_SKIPS_OPEN;
    }
    /* The line probe goes through the ground type the hero is in, and keeps that until the hero is in another one. */
    camera_collision_mask = LINE_MASK;
    {
        Hero *hero = &g_hero;
        if (hero->on_burning_ground) {
            follow->coll_bits = COLL_GROUND(GROUND_BURNING);
            camera_collision_mask = LINE_MASK | COLL_GROUND(GROUND_BURNING);
            return;
        }
        if (hero->on_deadly_ground) {
            follow->coll_bits = COLL_GROUND(GROUND_DEADLY);
            camera_collision_mask = LINE_MASK | COLL_GROUND(GROUND_DEADLY);
            return;
        }
        if (hero->on_quicksand) {
            follow->coll_bits = COLL_GROUND(GROUND_QUICKSAND);
            camera_collision_mask = LINE_MASK | COLL_GROUND(GROUND_QUICKSAND);
            return;
        }
        if (hero->on_ice_water) {
            follow->coll_bits = COLL_GROUND(GROUND_ICE_WATER);
            camera_collision_mask = LINE_MASK | COLL_GROUND(GROUND_ICE_WATER);
            return;
        }
        if (hero->in_water != 0) {
            follow->coll_bits = 0;
            camera_collision_mask = LINE_MASK;
            return;
        }
        camera_collision_mask = follow->coll_bits | LINE_MASK;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_001ED380);
INCLUDE_ASM("asm/overlays", func_L00_001ED3D4);
extern int level_game_mode MACRO_ADDR;
extern int vendor_menu_is_portable;
extern unsigned char gCheats[] MACRO_ADDR;

/* The whole camera update, once per frame: the hero's movement (update_camera_tracking_state), the cameras, a running
   blend, and what comes on top: shake, water and the level's regions. Level copy of update_camera. */
void Camera_UpdateFrame(void) {
    CameraSystem *cameras;
    Camera *target;
    CameraShake *shake;
    float view[16];

    /* With the vendor open the camera changes with a cut, and when it was opened with the PDA it does not move at
       all. */
    if (level_game_mode == GAME_MODE_VENDOR) {
        if (vendor_menu_is_portable != 0) {
            return;
        }
        {
            CamBlend *blend = &gCameraLvl.blend;
            blend->phase = CAM_BLEND_NONE;
            blend->kind = CAM_BLEND_LERP;
        }
    }
    cameras = &gCameraLvl;
    cameras->frames++;
    advance_timed_camera_control();
    Camera_PickCollisionMasksLvl();
    update_camera_tracking_state();
    UpdateAllCamerasLvl();
    target = cameras->current;
    /* The switch asked for a blend: CAM_BLEND_START or CAM_BLEND_RESTART. */
    if ((unsigned short)(cameras->blend.phase - 1) < 2) {
        Camera_CaptureTransform(cameras->previous);
    }
    if (cameras->blend.phase == CAM_BLEND_RUNNING) {
        update_camera_blend((char *)target);
    } else {
        DebugMenu *debug = &gDebugFreeCamLvl;
        if (debug->control != 0) {
            goto frozen;
        }
        qcopy(&cameras->pos, &target->pos);
        qcopy(&cameras->matrix[0], &target->basis[0]);
        qcopy(&cameras->matrix[1], &target->basis[1]);
        qcopy(&cameras->matrix[2], &target->basis[2]);
    }
    {
        DebugMenu *debug = &gDebugFreeCamLvl;
        if (debug->control == 0) {
            copy_matrix_rotation(view, gCameraLvl.matrix);
            matrix_to_euler(view, &gCameraLvl.rot);
        }
    }
frozen:
    /* KEPT: the view's fields are reached from the shake pointer, as retail does. */
    shake = gCameraLvl.shake;
    apply_camera_shake((char *)&shake[0], 0);
    apply_camera_shake((char *)&shake[1], 1);
    update_camera_underwater_flag();
    update_camera_environment_from_regions((char *)shake - 32); /* &gCameraLvl.pos */
    /* A mirrored level flips the view, so its side vector has to turn round too. */
    if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
        FastVecCross((char *)shake + 512, (char *)shake + 528,
                     (char *)shake + 496); /* matrix[1] = matrix[0] x matrix[2] */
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

/* Starts the camera system over: a cut to the camera behind the hero, as after a load or a respawn. */
void init_camera_system(void) {
    CameraSystem *cameras = &gCameraLvl;
    float *eye, *prev_pos, *hero_place, *follow_pos;
    Camera *camera;
    if (cameras->current != 0) {
        cameras->current->hard_cut = 0;
        cameras->current->handoff_state = CAMERA_NOT_HANDED_OFF;
        cameras->current->transition_state = CAMERA_TRANSITION_NONE;
    }
    cameras->current = find_camera_record_by_id(CAMERA_ID_BEHIND_HERO);
    cameras->current->hard_cut = 1;
    cameras->current->state_buf = active_camera_saved_state_storage;
    cameras->blend.phase = CAM_BLEND_NONE;
    update_camera_tracking_state();
    Camera_runSetupToNewCam(cameras->current);
    BackupCurrentCam();
    camera = cameras->current;
    eye = cameras->pos.f;
    qcopy(eye, &camera->pos);
    prev_pos = &camera->prev_pos.x;
    prev_pos[0] = eye[0];
    prev_pos[1] = eye[1];
    prev_pos[2] = eye[2];
    hero_place = (float *)(&g_hero.motion.pos);
    follow_pos = cameras->follow.pos.f;
    follow_pos[0] = hero_place[0];
    follow_pos[1] = hero_place[1];
    follow_pos[2] = hero_place[2];
}

/* Inverse of compute_camera_angles: out = origin + the point at polar (yaw, pitch, distance). */
void compute_position_from_spherical_offset(float *out, float *polar, void *origin) {
    out[0] = polar[2] * FastCos(polar[1]) * FastCos(polar[0]);
    out[1] = polar[2] * FastCos(polar[1]) * FastSin(polar[0]);
    out[2] = polar[2] * FastSin(polar[1]);
    *(int *)(out + 3) = 0;
    FastVecAdd(out, out, origin);
}
typedef float AlignedVec[4] __attribute__((aligned(16)));

extern void FastVecSub_3(float *, float *, float *) __asm__("func_001F9BF0");
/* polar = (yaw, pitch, distance) of pos as seen from origin. */
int compute_spherical_offset_from_positions(float *polar, float *pos, float *origin) {
    AlignedVec offset;
    float yaw;
    FastVecSub_3(offset, pos, origin);
    polar[1] = fast_atan2(vector_length_xy(offset), offset[2]);
    yaw = fast_atan2(offset[0], offset[1]);
    /* BUG: the result is dropped, so the yaw jumps by a full turn where it wraps. */
    FastSubRots(yaw, polar[0]);
    polar[0] = yaw;
    polar[2] = FastVecLength(offset);
    return 0;
}
extern void FastVecSub_3(float *, float *, float *) __asm__("func_001F9BF0");

extern int coll_sphere_v(void *, int, void *, float) __asm__("func_L00_001F10E0");
extern AlignedVec level_coll_resolved_pos;
extern int gCamSphereMaskLvl SDATA(gCamSphereMaskLvl);

/* Moves the view from its last position to pos in steps of 0.9 times the radius, so that a sphere of that size cannot
   pass through a wall. Camera.hit_wall says that there was one. Adapted from Lombyte's project (GPL-3.0) for PAL:
   overlays/shared/gameplay_camera_001eb188.c, FUN_L00_001ed6a8. */
void resolve_camera_movement_collisions(float *pos, float radius) {
    AlignedVec step;
    AlignedVec start;
    Camera *camera = gCameraLvl.current;
    float *prev_pos = &camera->prev_pos.x;
    int steps, i, tries;
    struct Hero *hero;
    float *pushed;

    start[0] = prev_pos[0];
    start[1] = prev_pos[1];
    start[2] = prev_pos[2];
    ((int *)start)[3] = 0;
    /* snap asks for the exact position once, walls or not. */
    if (camera->snap != 0) {
        if (gDebugFreeCamLvl.control == 0) {
            qcopy(&gCameraLvl.pos, pos);
        }
        camera->snap = 0;
        return;
    }
    FastVecSub_3(step, pos, start);
    steps = truncate_float_to_s32(FastVecLength(step) / (radius * 0.9f)) + 1;
    divide_vector_xyz(step, step, IntToFloat(steps));
    qcopy(pos, start);
    for (i = 0; i < steps; i++) {
        pushed = level_coll_resolved_pos;
        FastVecAdd(pos, pos, step);
        hero = &g_hero;
        /* Each hit pushes the sphere out, which can push it into another wall; six tries at most. */
        for (tries = 0; tries < 6 && coll_sphere_v(pos, gCamSphereMaskLvl, *(void **)&hero->moby, radius); tries++) {
            qcopy(pos, pushed);
            {
                Camera *current = gCameraLvl.current;
                if (current->hit_wall == 0) {
                    current->hit_wall = 1;
                }
            }
        }
    }
    if (gDebugFreeCamLvl.control == 0) {
        qcopy(&gCameraLvl.pos, pos);
    }
}
LINKER_REMNANT("asm/overlays", func_L00_001EDBF8);
