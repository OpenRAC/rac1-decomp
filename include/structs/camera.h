#ifndef CAMERA_H
#define CAMERA_H

/*
 * The camera system: the 48 camera slots, the camera-type table and the
 * 0x3A0-byte camera block the renderer reads. Map, callers and evidence:
 * docs/game/camera.md.
 *
 * Types only, like the other shared headers: a file declares the globals
 * it uses itself (`extern CameraSystem D_00187040;`, readable name gCamera).
 * The executable's camera code (src/game/gameplay/camera.c) and the level copy of it
 * (src/overlays/shared/camera_*.c) share these layouts; only the addresses
 * differ (executable D_00187040, level 00 D_L00_00166D80, other levels
 * packed elsewhere).
 *
 * Offsets are checked at compile time (the CAMERA_AT lines); a wrong field
 * stops the build instead of changing code. Field names are what the
 * matched code shows; unk_XX = accessed, meaning unknown; padXX = not
 * accessed by the camera code.
 */

#include "common.h"
#include "structs/path.h"
#include "structs/vector.h"
#include "enums/camera_mode.h"

struct Moby;

#define CAMERA_SLOT_COUNT 48
#define CAMERA_STATE_SIZE 0x280 /* bytes in one Camera.state_buf */

/* Camera ids the camera code treats in a special way (Camera.id). */
#define CAMERA_ID_BEHIND_HERO 0
#define CAMERA_ID_POSE 5     /* held at a pose by scripts (PoseCameraState) */
#define CAMERA_ID_NO_SHAKE 6 /* the orbit camera (OrbitCameraState); also skips the underwater test */
#define CAMERA_ID_PATH 19          /* flies along a path (PathCameraState) */
#define CAMERA_ID_RACE_INTRO 20    /* the same, before the grind race on Oltanis */
#define CAMERA_ID_RACE 21          /* that race (RaceCameraState) */

/* CamBlend.phase. */
enum CamBlendPhase {
    CAM_BLEND_NONE = 0,
    CAM_BLEND_START = 1,   /* the view comes from a camera at rest */
    CAM_BLEND_RESTART = 2, /* the view comes from a blend that was still running */
    CAM_BLEND_RUNNING = 3
};

/* CamBlend.kind and next_kind. */
enum CamBlendKind {
    CAM_BLEND_LERP = 0,      /* straight line, CamBlend.lerp */
    CAM_BLEND_ORBIT = 1,     /* around the new camera, CamBlend.orbit */
    CAM_BLEND_ORBIT_HERO = 2 /* around the hero, CamBlend.orbit */
};

/* CameraInfo.blend_kind: how the view moves to a camera that becomes current. */
enum CameraSwitchKind {
    CAMERA_SWITCH_LERP = 1,
    CAMERA_SWITCH_HANDOFF = 3, /* the new camera starts where the old one was */
    CAMERA_SWITCH_ORBIT = 5,
    CAMERA_SWITCH_HANDOFF_LERP = 6
};

/* Camera.handoff_state */
enum CameraHandoffState {
    CAMERA_NOT_HANDED_OFF = 0,
    CAMERA_POSED = 1, /* the pose camera got its place from a script */
    CAMERA_HANDED_OFF = 2 /* it began from the view of the camera before (CAMERA_TRANSITION_HANDOFF) */
};

/* Camera.transition_state: how the view leaves this camera. Any value but 0 lets an eligible camera take over. */
enum CameraTransition {
    CAMERA_TRANSITION_NONE = 0,
    CAMERA_TRANSITION_RELEASED = 1,
    CAMERA_TRANSITION_BLEND = 2,
    CAMERA_TRANSITION_HANDOFF = 3,
    CAMERA_TRANSITION_CUT = 4,
    CAMERA_TRANSITION_HANDOFF_LERP = 5
};

#define CAMERA_AT(type, field, off) \
    typedef char camera_at_##type##_##field[((unsigned long)&((type *)0)->field == (off)) ? 1 : -1]
#define CAMERA_SIZE(type, size) typedef char camera_size_##type[(sizeof(type) == (size)) ? 1 : -1]

/* Three floats with 4-byte alignment. */
typedef struct {
    f32 x;
    f32 y;
    f32 z;
} CameraVec3;

/* One camera slot, 0xA0 bytes: camera_selection_records[48] (D_00187510; level code
   D_L00_00167250). setup_level_cameras fills one per row of the level's camera
   table (gCameraDefs). */
typedef struct Camera {
    VecQuad basis[3];          /* 0x00 rotation rows; update_camera copies them to gCamera.matrix */
    Vec4f pos;                 /* 0x30 position */
    u8 type_data[36];        /* 0x40 per-type state (read by the type's hooks) */
    CameraVec3 prev_pos;       /* 0x64 pos as of the last frame or switch */
    void *state_buf;           /* 0x70 the type's 0x280-byte state: gCamCurState while current */
    s32 activation;            /* 0x74 enum CameraActivationMode, from CameraInfo.activation */
    f32 blend_time;            /* 0x78 blend rate or frames for the switch to it; <= 0: default */
    u8 priority;               /* 0x7C 0 = never activates; higher wins (CameraInfo.priority) */
    u8 handoff_state;          /* 0x7D enum CameraHandoffState; rules 1 and 2 only activate once it is set */
    s16 transition_state;      /* 0x7E enum CameraTransition */
    s16 unk_80; /* 0x80 only set to -1 (setup_level_cameras) */
    s16 unk_82; /* 0x82 the same */
    s16 def_index;             /* 0x84 row of gCameraDefs */
    s16 id;                    /* 0x86 camera id (CameraDef.id): 0 behind the hero; 6 turns shake off */
    u8 mode;                   /* 0x88 enum PoseCameraMode, for the pose camera (id 5) */
    u8 hit_wall;               /* 0x89 resolve_camera_movement_collisions hit something */
    s16 snap;                  /* 0x8A nonzero: resolve_camera_movement_collisions jumps to the target once */
    s16 type;                  /* 0x8C index into camera_types (find_camera_table_index_by_id(id)) */
    s16 hard_cut;              /* 0x8E 1 when it became current without a blend */
    u8 pad90[16];
} Camera;
CAMERA_AT(Camera, pos, 0x30);
CAMERA_AT(Camera, prev_pos, 0x64);
CAMERA_AT(Camera, state_buf, 0x70);
CAMERA_AT(Camera, activation, 0x74);
CAMERA_AT(Camera, priority, 0x7C);
CAMERA_AT(Camera, def_index, 0x84);
CAMERA_AT(Camera, id, 0x86);
CAMERA_AT(Camera, type, 0x8C);
CAMERA_AT(Camera, hard_cut, 0x8E);
CAMERA_SIZE(Camera, 0xA0);

/* What CameraType.check answers: whether the camera takes over from the current one */
enum CameraCheck {
    CAMERA_CHECK_NEVER = -1,
    CAMERA_CHECK_RULE_DECIDES = 0, /* Camera.activation; any other number is the same */
    CAMERA_CHECK_ALWAYS = 1
};

/* A camera type, one 0x14-byte row of the camera-type table (the camvtbl
   record: executable D_001E8F80, level D_L00_001EAC00), id -1 ends it. Each
   hook gets the camera; a null hook is skipped. */
typedef struct CameraType {
    s32 id;                                        /* 0x00 Camera.id this type serves; -1 ends the table */
    s32 (*check)(Camera *cam, Camera *current);    /* 0x04 enum CameraCheck */
    void (*activate)(Camera *cam);                 /* 0x08 when it becomes current (Camera_runSetupToNewCam) */
    void (*update)(Camera *cam);                   /* 0x0C each frame while current (UpdateAllCameras) */
    void (*exit)(Camera *cam);                     /* 0x10 Camera_Exit; UpdateAllCameras calls it first each frame */
} CameraType;
CAMERA_AT(CameraType, check, 0x04);
CAMERA_AT(CameraType, exit, 0x10);
CAMERA_SIZE(CameraType, 0x14);

/* The level's parameters for one camera, pointed at by CameraDef.info. */
typedef struct CameraInfo {
    u8 pad00[4];
    Camera *slot;              /* 0x04 the slot setup_level_cameras gave it */
    u8 pad08[4];
    s32 clip_volume;           /* 0x0C rule 4: it can only take over while the hero is inside this cuboid */
    u8 pad10[12];
    u8 priority;               /* 0x1C copied to Camera.priority */
    u8 blend_kind;             /* 0x1D enum CameraSwitchKind */
    u8 pad1E;
    u8 activation;             /* 0x1F copied to Camera.activation */
    u8 pad20[4];
    s32 rule7_index;           /* 0x24 rule 7: row of D_0015F040, < 0 none */
} CameraInfo;
CAMERA_AT(CameraInfo, clip_volume, 0x0C);
CAMERA_AT(CameraInfo, blend_kind, 0x1D);
CAMERA_AT(CameraInfo, rule7_index, 0x24);

/* One row of the level's camera table (gCameraDefs, D_0015F090; level
   D_L00_0015F050, gCameraDefCountLvl rows). */
typedef struct CameraDef {
    u8 pad00[12];
    u16 id;                    /* 0x0C copied to Camera.id */
    u8 pad0E[2];
    s32 unk_10; /* 0x10 from the level data, nothing reads it */
    u8 pad14[8];
    CameraInfo *info;          /* 0x1C */
} CameraDef;
CAMERA_AT(CameraDef, id, 0x0C);
CAMERA_AT(CameraDef, info, 0x1C);
CAMERA_SIZE(CameraDef, 0x20);

/* A shake channel (gCamera.shake[0], [1]; apply_camera_shake). */
typedef struct CameraShake {
    f32 amplitude;             /* 0x0 */
    f32 offset;                /* 0x4 this frame's sample, added along a view row */
    s32 frames;                /* 0x8 countdown */
    s32 frames_max;            /* 0xC longest countdown since it started */
} CameraShake;
CAMERA_SIZE(CameraShake, 0x10);

/* What update_camera_tracking_state tracks of the hero each frame: gCamera.follow
   (D_001871D0, level D_L00_00166F10). */
typedef struct CameraFollow {
    Vec4 pos;                  /* 0x00 hero position, z sprung (w: raw z) */
    f32 z_vel;                 /* 0x10 spring velocity of pos.z */
    u8 pad14[12];
    Vec4 up;                   /* 0x20 sprung up direction (minus the hero's gravity_dir) */
    Vec4 up_target;            /* 0x30 this frame's up */
    Vec4 up_target_prev;       /* 0x40 last frame's up */
    f32 up_vel[4];             /* 0x50 spring velocities of up */
    Vec4 hero_prev;            /* 0x60 hero position last frame */
    Vec4 hero_delta;           /* 0x70 hero movement this frame */
    Vec4 hero_delta_side;      /* 0x80 its part across up, then normalised */
    Vec4 hero_delta_up;        /* 0x90 its part along up */
    f32 hero_dist;             /* 0xA0 |hero_delta| */
    f32 side_dist;             /* 0xA4 |part across up| */
    f32 up_dist;               /* 0xA8 part along up */
    f32 yaw_hist[5];           /* 0xAC hero yaw (motion.rot.z), oldest first */
    s32 coll_bits;             /* 0xC0 ground-type bits ORed into cam_coll_mode */
    struct Moby *hero_coll_moby; /* 0xC4 for camera id 0; always 0, as what should make it (noop_callback_l) is empty */
    f32 fade_rate; /* 0xC8 advance_timed_camera_control takes it off gFade each frame */
    struct Moby *look_moby; /* 0xCC the follow camera turns to it, 0 none; set by the helicopters of Hoven */
    s32 look_frames; /* 0xD0 how long it has done that; the turn gets faster until 400 ticks */
    struct Moby *ground_moby; /* 0xD4 moby the hero stands on (not class 0x4BA/0x336) */
    f32 ground_z; /* 0xD8 its z last frame */
    f32 ground_dz; /* 0xDC its z change this frame (0 under 0.001) */
} CameraFollow;
CAMERA_AT(CameraFollow, up_vel, 0x50);
CAMERA_AT(CameraFollow, yaw_hist, 0xAC);
CAMERA_AT(CameraFollow, coll_bits, 0xC0);
CAMERA_AT(CameraFollow, ground_moby, 0xD4);
CAMERA_SIZE(CameraFollow, 0xE0);

/* The eased blend step_camera_blend runs (gCamera.blend.lerp). */
typedef struct CamBlendLerp {
    f32 rot_t; /* 0x00 rotation progress 0..1 */
    f32 rot_rate; /* 0x04 per frame, times frame_scale */
    f32 rot_rate_cfg; /* 0x08 set by the switch (0.018, 0.01, or Camera.blend_time); first person 0.05 */
    f32 pos_t; /* 0x0C position progress 0..1 */
    f32 pos_rate; /* 0x10 */
    f32 pos_rate_cfg; /* 0x14 */
    u8 pad18[8];
    Vec4 from_rot; /* 0x20 quaternion it starts from */
    Vec4 from_pos; /* 0x30 position it starts from */
    Vec4 pos; /* 0x40 blended position */
    Vec4 rot; /* 0x50 blended rotation quaternion */
} CamBlendLerp;
CAMERA_AT(CamBlendLerp, from_rot, 0x20);
CAMERA_SIZE(CamBlendLerp, 0x60);

/* The yaw/pitch/distance blend step_camera_orbit_blend runs (gCamera.blend.orbit). */
typedef struct CamBlendOrbit {
    f32 yaw; /* 0x00 */
    f32 pitch; /* 0x04 */
    f32 dist; /* 0x08 */
    s32 frames_left; /* 0x0C counted down (fast_dec_timer) */
    f32 inv_frames; /* 0x10 1 / frames_left at the start */
    s32 frames; /* 0x14 length; the switch sets it (40, or Camera.blend_time); target camera 60 or 45 */
    u8 pad18[8];
    Vec4 fwd; /* 0x20 axes the angles are measured in */
    Vec4 up; /* 0x30 */
    Vec4 rot; /* 0x40 rotation quaternion */
    Vec4 pos; /* 0x50 position */
    Vec4 saved_rot; /* 0x60 quaternion kept across a restart */
} CamBlendOrbit;
CAMERA_AT(CamBlendOrbit, fwd, 0x20);
CAMERA_SIZE(CamBlendOrbit, 0x70);

/* The switch blend: gCamera.blend (D_001872B0, level D_L00_00166FF0). */
typedef struct CamBlend {
    s16 phase; /* 0x00 enum CamBlendPhase */
    u8 kind; /* 0x02 enum CamBlendKind of the running blend */
    u8 next_kind; /* 0x03 the kind the switch asked for */
    u8 pad04[12];
    CamBlendLerp lerp; /* 0x10 */
    CamBlendOrbit orbit; /* 0x70 */
} CamBlend;
CAMERA_AT(CamBlend, lerp, 0x10);
CAMERA_AT(CamBlend, orbit, 0x70);
CAMERA_SIZE(CamBlend, 0xE0);

/* The last block of CameraSystem: while a target for the Swingshot is near, the follow camera looks at a higher point,
   so that the player sees it. */
typedef struct TargetLook {
    Camera *camera; /* 0x00 0 when no target was found in this frame */
    struct Moby *target; /* 0x04 the nearest one */
    f32 distance; /* 0x08 from the camera */
    f32 strength; /* 0x0C 0 to 1: how much of the 0.35 the point looked at goes up */
    void (*apply)(void); /* 0x10 the follow camera calls it each frame when it is set */
} TargetLook;

/* The camera block, 0x3A0 bytes: gCamera (D_00187040; level 00
   D_L00_00166D80, gCameraLvl). transition.c clears it on a level load. */
typedef struct CameraSystem {
    f32 to_view[4][4]; /* 0x000 from the level to the view, without the place of the eye */
    f32 view_matrix[4][4]; /* 0x040 to_view, then ViewParams.projection: to pixels, w has the fog (draw.c) */
    f32 offset_matrix[4][4]; /* 0x080 the same without the fog, with the offset of the screen */
    f32 clip_matrix[4][4]; /* 0x0C0 -1 to 1 is the area that may be drawn, ViewParams.guard_x times the picture */
    f32 screen_matrix[4][4]; /* 0x100 -1 to 1 is the picture; for places measured from the eye, as all of these */
    Vec4 pos; /* 0x140 eye position (D_00187180) */
    Vec4 rot; /* 0x150 Euler angles of matrix; z is the yaw (D_00187198) */
    CameraShake shake[2]; /* 0x160 (D_001871A0) */
    Camera *current; /* 0x180 (D_001871C0) */
    Camera *previous; /* 0x184 */
    u8 pad188[8];
    CameraFollow follow; /* 0x190 (D_001871D0) */
    CamBlend blend; /* 0x270 (D_001872B0) */
    Vec4 matrix[3]; /* 0x350 view rotation rows (D_00187390, D_001873A0, D_001873B0) */
    TargetLook target_look; /* 0x380 */
    s32 underwater; /* 0x394 the eye is under water (D_001873D4) */
    s32 frames; /* 0x398 frames since the last switch */
    u8 pad39C[4];
} CameraSystem;
CAMERA_AT(CameraSystem, view_matrix, 0x40);
CAMERA_AT(CameraSystem, pos, 0x140);
CAMERA_AT(CameraSystem, shake, 0x160);
CAMERA_AT(CameraSystem, current, 0x180);
CAMERA_AT(CameraSystem, follow, 0x190);
CAMERA_AT(CameraSystem, blend, 0x270);
CAMERA_AT(CameraSystem, matrix, 0x350);
CAMERA_AT(CameraSystem, underwater, 0x394);
CAMERA_AT(CameraSystem, frames, 0x398);
CAMERA_SIZE(CameraSystem, 0x3A0);

/* The address of `wanted`, from the address of another field of the same CameraSystem: the game often keeps only one
   of them in a register. */
#define CAMERA_FROM(address, field, wanted) \
    ((char *)(address) + (int)&((CameraSystem *)0)->wanted - (int)&((CameraSystem *)0)->field)

/*
 * The states that Camera.state_buf points to. Each camera type has its own layout in the same CAMERA_STATE_SIZE bytes.
 */

/* The first-person camera. */
typedef struct FirstPersonCameraState {
    f32 yaw_input; /* 0x00 smoothed stick, -1..1 */
    f32 yaw_vel; /* 0x04 */
    f32 pitch_input; /* 0x08 */
    f32 pitch_vel; /* 0x0C */
    f32 pitch; /* 0x10 how far the view is turned up or down */
    f32 push; /* 0x14 how far the eye moves along the view */
    f32 push_vel; /* 0x18 */
} FirstPersonCameraState;

/* How the pose camera gets to its goal (Camera.mode). Any other value uses the springs. */
enum PoseCameraMode {
    POSE_CAMERA_SNAP = 1,
    POSE_CAMERA_EASE = 2, /* in a straight line, over PoseCameraMove.frames */
    POSE_CAMERA_ORBIT = 3 /* around the hero, over PoseCameraMove.frames */
};

typedef struct PoseCameraTurn {
    f32 vel[3]; /* 0x00 */
    u8 pad0C[20];
    f32 stiffness; /* 0x20 */
    f32 damping; /* 0x24 */
    f32 max_speed; /* 0x28 */
    s16 enabled; /* 0x2C */
    u8 pad2E[2];
} PoseCameraTurn;
CAMERA_SIZE(PoseCameraTurn, 0x30);

typedef struct PoseCameraGoal {
    Vec4 pos; /* 0x00 */
    Vec4 rot; /* 0x10 Euler angles */
} PoseCameraGoal;

typedef struct PoseCameraMove {
    s32 frames_left; /* 0x00 */
    s32 frames; /* 0x04 */
    f32 goal_polar[3]; /* 0x08 yaw, pitch and distance of the goal, seen from the hero */
    u8 pad14[8];
    f32 polar[3]; /* 0x1C the same for the camera now */
    u8 pad28[8];
    Vec4 center; /* 0x30 what the camera turns around; eased to the hero */
    s32 collide; /* 0x40 nonzero: the camera stops at walls */
    f32 start_slope; /* 0x44 how the distance eases: the value of the curve before its start; 1 starts at rest */
    f32 end_slope; /* 0x48 and the one after its end */
} PoseCameraMove;
CAMERA_AT(PoseCameraMove, polar, 0x1C);
CAMERA_AT(PoseCameraMove, end_slope, 0x48);

/* Camera id 5. */
typedef struct PoseCameraState {
    f32 pos_vel[3]; /* 0x00 */
    u8 pad0C[4];
    f32 pos_stiffness; /* 0x10 */
    f32 pos_damping; /* 0x14 */
    f32 pos_max_speed; /* 0x18 */
    s16 pos_enabled; /* 0x1C */
    u8 pad1E[18];
    PoseCameraTurn turn; /* 0x30 */
    u8 pad60[32];
    PoseCameraGoal goal; /* 0x80 */
    u8 padA0[32];
    s32 unk_C0; /* 0xC0 only set to 4 */
    u8 padC4[28];
    PoseCameraMove move; /* 0xE0 */
} PoseCameraState;
CAMERA_AT(PoseCameraState, goal, 0x80);
CAMERA_AT(PoseCameraState, unk_C0, 0xC0);
CAMERA_AT(PoseCameraState, move, 0xE0);

/* The five values an orbit camera eases: yaw, pitch and distance around its origin, then the extra pitch and yaw of
   the view. */
#define ORBIT_YAW 0
#define ORBIT_PITCH 1
#define ORBIT_DIST 2
#define ORBIT_VIEW_PITCH 3
#define ORBIT_VIEW_YAW 4
#define ORBIT_VALUES 5

typedef struct OrbitCameraOrigin {
    Vec4 pos; /* 0x00 */
    f32 rot[4]; /* 0x10 Euler angles; the goal yaw is measured from rot[2] */
} OrbitCameraOrigin;

/* Camera id 6, and the other cameras that use the orbit functions. */
typedef struct OrbitCameraState {
    f32 vel[ORBIT_VALUES]; /* 0x00 */
    f32 goal[ORBIT_VALUES]; /* 0x14 */
    f32 stiffness[ORBIT_VALUES]; /* 0x28 */
    f32 damping[ORBIT_VALUES]; /* 0x3C */
    f32 max_speed[ORBIT_VALUES]; /* 0x50 */
    f32 start[ORBIT_VALUES]; /* 0x64 the values it starts at around a moby */
    u8 pad78[8];
    f32 origin_goal[4]; /* 0x80 */
    f32 origin_vel[3]; /* 0x90 */
    s32 origin_snap; /* 0x9C nonzero: origin takes origin_goal at once */
    f32 origin_stiffness; /* 0xA0 */
    f32 origin_damping; /* 0xA4 */
    f32 origin_max_speed; /* 0xA8 */
    f32 roll; /* 0xAC */
    OrbitCameraOrigin origin; /* 0xB0 */
    u8 padD0[32];
    s32 unk_F0; /* 0xF0 only cleared (initialize_orbit_camera_state) */
} OrbitCameraState;
CAMERA_AT(OrbitCameraState, start, 0x64);
CAMERA_AT(OrbitCameraState, origin_goal, 0x80);
CAMERA_AT(OrbitCameraState, roll, 0xAC);
CAMERA_AT(OrbitCameraState, origin, 0xB0);
CAMERA_AT(OrbitCameraState, unk_F0, 0xF0);

typedef struct TargetCameraFollow {
    u8 pad00[48];
    Vec4 dir; /* 0x30 level direction from the camera to the hero (to the target when a pull starts) */
    s32 use_hero_moby_yaw; /* 0x40 1: turn to hero_moby's yaw, not the hero's motion yaw */
    struct Moby *hero_moby; /* 0x44 */
    f32 unk_48; /* 0x48 only set, 12 degrees */
    f32 look_height; /* 0x4C height above the hero that the view looks at */
    u8 pad50[8];
    f32 unk_58; /* 0x58 only set, 0.1 degrees */
    f32 unk_5C; /* 0x5C only set, -0.25 degrees */
} TargetCameraFollow;
CAMERA_SIZE(TargetCameraFollow, 0x60);

/* The camera while the hero swings from, or is pulled to, a target (Swingshot and grapple). The unknown ones are only
   set (setup in camera_modes_and_scripts.c); 0x00 to 0x1C lie like the first spring of PoseCameraState. */
typedef struct TargetCameraState {
    f32 unk_00[3]; /* 0x00 cleared */
    u8 pad0C[4];
    f32 unk_10; /* 0x10 0.01 */
    f32 unk_14; /* 0x14 0.3 */
    s32 unk_18; /* 0x18 0 */
    s16 unk_1C; /* 0x1C 0 */
    s16 unk_1E; /* 0x1E 120 ticks */
    u8 pad20[16];
    f32 view_turn; /* 0x30 turn speed toward the hero; a 0..1 share of the turn in state 0x25 */
    f32 unk_34; /* 0x34 0.02 */
    f32 unk_38; /* 0x38 0.2 */
    s32 unk_3C; /* 0x3C 0 */
    TargetCameraFollow follow; /* 0x40 */
    f32 distance; /* 0xA0 */
    f32 unk_A4; /* 0xA4 0.5 */
    u8 padA8[8];
    f32 height; /* 0xB0 */
    f32 unk_B4; /* 0xB4 0.05 */
    f32 yaw; /* 0xB8 */
    f32 yaw_vel; /* 0xBC */
    struct Moby *target; /* 0xC0 what the state was set up for */
} TargetCameraState;
CAMERA_AT(TargetCameraState, follow, 0x40);
CAMERA_AT(TargetCameraState, distance, 0xA0);
CAMERA_AT(TargetCameraState, yaw, 0xB8);
CAMERA_AT(TargetCameraState, target, 0xC0);

/* Where the follow camera's view is, under its basis. */
typedef struct FollowCameraView {
    s16 blend_frames; /* 0x00 frames left to blend from the view kept in Camera.type_data */
    s16 pitch_down; /* 0x02 1 while the camera goes below level, so it looks up; never read */
    f32 look_height; /* 0x04 eased FollowCameraTarget.look_height */
    f32 height; /* 0x08 eased FollowCameraOrbit.height */
    f32 look_height_vel; /* 0x0C */
    f32 height_vel; /* 0x10 */
    f32 tilt; /* 0x14 taken off the pitch when the camera is below the orbit's centre */
    f32 tilt_vel; /* 0x18 */
    u8 pad1C[4];
} FollowCameraView;
CAMERA_SIZE(FollowCameraView, 0x20);

/* FollowCameraTarget.mode: what the follow camera does with the height of the hero (CamAttach_UpdateMode picks it). In
   the modes with "moves" the height goes evenly from move_from to move_to, whatever the hero does. */
enum FollowCameraMode {
    FOLLOW_CAMERA_ON_GROUND = 0, /* follows the hero */
    FOLLOW_CAMERA_FALL = 1,
    FOLLOW_CAMERA_JUMP = 2, /* a plain jump: the height stays, until the hero sinks below the middle of the view */
    FOLLOW_CAMERA_HELI_JUMP = 3, /* moves up */
    FOLLOW_CAMERA_MOVE_DONE = 4, /* after the move of 3, 5 or 7: follows the hero again */
    FOLLOW_CAMERA_DOUBLE_JUMP = 5, /* moves up; also the jump with the Thruster-Pack */
    FOLLOW_CAMERA_HIGH_JUMP_UP = 6, /* moves up */
    FOLLOW_CAMERA_HIGH_JUMP_DOWN = 7, /* moves back down */
    FOLLOW_CAMERA_JUMP_12 = 8, /* holds the height; nothing starts that state of the hero */
    FOLLOW_CAMERA_SLAM = 9, /* a wrench slam: between where it was and the hero */
    FOLLOW_CAMERA_SLAM_ENDS = 10,
    FOLLOW_CAMERA_FATAL_FALL = 11 /* stays and looks after the hero */
};

/* A place that the follow camera stays out of (camera_collision_grid). */
typedef struct CameraVolume {
    f32 center[3]; /* 0x00 sphere around it */
    f32 radius; /* 0x0C */
    s32 shape; /* 0x10 enum CameraVolumeShape */
    s32 number; /* 0x14 in the array of the level for that shape */
    s32 flags; /* 0x18 1: no first person in here */
    u8 pad1C[20];
} CameraVolume;
CAMERA_SIZE(CameraVolume, 0x30);

enum CameraVolumeShape {
    CAMERA_VOLUME_CUBOID = 3,
    CAMERA_VOLUME_SPHERE = 5,
    CAMERA_VOLUME_CYLINDER = 6,
    CAMERA_VOLUME_CLIP = 7 /* a cylinder with round ends */
};

/* A cell of the grid: 16 units wide, 64 by 64 of them. The volumes come after the count. */
typedef struct CameraVolumeCell {
    s32 count;
    s32 pad04[3];
    CameraVolume volumes[1]; /* 0x10 */
} CameraVolumeCell;
#define CAMERA_GRID_SIZE 64

/* What the follow camera keeps in view. "Up" is the up direction in CameraFollow, which is not always the z axis. */
typedef struct FollowCameraTarget {
    Vec4 pos; /* 0x00 */
    Vec4 pos_up; /* 0x10 its part along up */
    Vec4 move_from; /* 0x20 pos_up at the start and end of a move (modes 3, 5, 6 and 7); 9 and 10 use only the start */
    Vec4 move_to; /* 0x30 */
    Vec4 look; /* 0x40 the point looked at */
    Vec4 origin; /* 0x50 what the camera orbits */
    Vec4 eased; /* 0x60 pos, behind by two springs */
    f32 side_vel[4]; /* 0x70 */
    f32 up_vel[4]; /* 0x80 */
    Vec4 eased_look; /* 0x90 pos plus look_height, behind by its own spring; the view does not use it */
    f32 eased_look_vel[4]; /* 0xA0 */
    f32 look_height; /* 0xB0 height of look above pos */
    f32 look_height_goal; /* 0xB4 */
    f32 look_height_stiffness; /* 0xB8 */
    f32 look_height_vel; /* 0xBC */
    struct Moby *moby; /* 0xC0 the hero's */
    u8 mode; /* 0xC4 enum FollowCameraMode */
    s8 prev_mode; /* 0xC5 */
    s16 blend_frames; /* 0xC6 frames left of the blend between two modes */
    f32 blend_rate; /* 0xC8 1 / all of them */
    f32 move_rate; /* 0xCC the same for a move */
    f32 move_offset; /* 0xD0 */
    s16 move_frames; /* 0xD4 */
    u8 sliding; /* 0xD6 set each frame by follow_camera_start_slide: look goes from pos to eased, so it lags behind */
    u8 move_hit; /* 0xD7 the camera touched something during the move */
    s16 slide_frames; /* 0xD8 how far that is; it counts back down when nothing asks for it */
    s16 look_height_set; /* 0xDA look_height_goal was set this frame */
    f32 side_stiffness; /* 0xDC */
    f32 side_damping; /* 0xE0 */
    f32 up_stiffness; /* 0xE4 */
    f32 up_damping; /* 0xE8 */
    u8 padEC[4];
} FollowCameraTarget;
CAMERA_AT(FollowCameraTarget, look_height, 0xB0);
CAMERA_AT(FollowCameraTarget, side_stiffness, 0xDC);
CAMERA_SIZE(FollowCameraTarget, 0xF0);

typedef struct FollowCameraOrbit {
    Vec4 offset; /* 0x00 from FollowCameraTarget.origin to the camera */
    Vec4 eased_offset; /* 0x10 */
    f32 yaw_vel; /* 0x20 the three springs of eased_offset */
    f32 pitch_vel; /* 0x24 */
    f32 dist_vel; /* 0x28 */
    f32 distance; /* 0x2C */
    f32 height; /* 0x30 height of origin above pos */
    f32 yaw_step; /* 0x34 this frame's turn from the stick */
    f32 pitch_step; /* 0x38 */
    s16 distance_set; /* 0x3C distance_goal was set this frame; else it goes back to the default */
    s16 height_set; /* 0x3E */
    f32 distance_goal; /* 0x40 */
    f32 distance_vel; /* 0x44 */
    f32 distance_stiffness; /* 0x48 */
    f32 height_goal; /* 0x4C */
    f32 height_vel; /* 0x50 */
    f32 height_stiffness; /* 0x54 */
    f32 rest_distance; /* 0x58 the distance when the camera is not pulled back */
    u8 pad5C[4];
} FollowCameraOrbit;
CAMERA_AT(FollowCameraOrbit, distance_set, 0x3C);
CAMERA_SIZE(FollowCameraOrbit, 0x60);

/* Set up, but no code here reads it. */
typedef struct FollowCameraUnused {
    s32 unk_00; /* 0x00 0 */
    s32 unk_04; /* 0x04 0 */
    f32 unk_08; /* 0x08 0.005 */
    f32 unk_0C; /* 0x0C 0.2 */
    f32 unk_10; /* 0x10 9 degrees */
    f32 unk_14; /* 0x14 14.2857 */
} FollowCameraUnused;

/* FollowCameraTurn.flags */
#define FOLLOW_CAMERA_LOCK_YAW 1 /* the stick does not turn the camera */
#define FOLLOW_CAMERA_LOCK_PITCH 2

typedef struct FollowCameraTurn {
    f32 yaw; /* 0x00 eased stick, -1..1 */
    f32 yaw_vel; /* 0x04 */
    f32 pitch; /* 0x08 */
    f32 pitch_vel; /* 0x0C */
    s32 flags; /* 0x10 */
    f32 yaw_speed; /* 0x14 radians a frame at full stick */
    f32 unk_18; /* 0x18 only set, 30 degrees */
    f32 auto_yaw; /* 0x1C used as the stick while the player does not touch it */
    f32 carry_yaw; /* 0x20 turn of the platform the hero stands on */
    f32 auto_pitch; /* 0x24 angle the view goes to while the player does not touch the stick */
} FollowCameraTurn;
CAMERA_SIZE(FollowCameraTurn, 0x28);

typedef struct FollowCameraCollision {
    u8 pad00[16];
    f32 unk_10[4]; /* 0x10 only cleared */
    Vec4 eye; /* 0x20 where the camera ended up */
    f32 pull_in; /* 0x30 how much closer than the orbit's distance it is */
    s16 pull_in_frames; /* 0x34 ticks left of the way back out */
    s16 unk_36; /* 0x36 only set to 0 */
    s16 surface; /* 0x38 1 at a ceiling, -1 at a floor, 0 at a wall or nothing */
    s16 let_out; /* 0x3A goes back out whatever is hit and whatever the stick does, twice as fast */
    f32 step_growth; /* 0x3C the sweep from the origin to the camera: how the probes get bigger */
    f32 steps; /* 0x40 number of probes + 1 */
    f32 probe_scale; /* 0x44 */
    s32 mask; /* 0x48 COLL_* */
    s32 blocked_frames; /* 0x4C frames the hero has been out of sight */
} FollowCameraCollision;
CAMERA_AT(FollowCameraCollision, pull_in, 0x30);
CAMERA_SIZE(FollowCameraCollision, 0x50);

/* FollowCameraControl.mode */
enum FollowCameraControlMode {
    FOLLOW_CONTROL_NONE = 0,
    FOLLOW_CONTROL_NEAR_MOBY = 1, /* a moby within 15 of the hero has MobyTargetInfo.steers_camera set */
    FOLLOW_CONTROL_GIANT_CLANK = 2, /* a swing camera for Giant Clank steers it */
    FOLLOW_CONTROL_LOCKED = 333 /* a swing camera that takes the stick away steers it */
};
typedef struct FollowCameraControl {
    s32 volume; /* 0x00 the volume camera (Camera *) that steers it now, or 0 */
    s16 pull_back_frames; /* 0x04 nonzero while it is pulled back because the hero runs toward it */
    s16 no_pull_back; /* 0x06 set each frame by follow_camera_no_pull_back */
    f32 pull_back; /* 0x08 the distance then */
    f32 pull_back_goal; /* 0x0C */
    s32 mode; /* 0x10 enum FollowCameraControlMode */
    u8 pad14[12];
} FollowCameraControl;
CAMERA_SIZE(FollowCameraControl, 0x20);

typedef struct FollowCameraUnused2 {
    f32 unk_00[4]; /* 0x00 the hero's position at the start */
    f32 unk_10[4]; /* 0x10 the same */
    u8 pad20[4];
    s32 unk_24; /* 0x24 0 */
    s16 unk_28; /* 0x28 0 */
    u8 pad2A[6];
} FollowCameraUnused2;

/* Camera id 0, the one behind the hero. */
typedef struct FollowCameraState {
    Vec4 eye; /* 0x000 last frame's orbit.origin + offset: where the camera goes to, before the springs */
    s16 keep_orbit; /* 0x010 above 0: the offset follows last frame's position. Set again each frame */
    s16 turn_frames; /* 0x012 the three timers of follow_camera_apply_overrides */
    s16 turn_fade_frames; /* 0x014 */
    s16 turn_rise_frames; /* 0x016 */
    u8 pad18[8];
    FollowCameraView view; /* 0x020 */
    FollowCameraTarget target; /* 0x040 */
    FollowCameraOrbit orbit; /* 0x130 */
    FollowCameraUnused unused; /* 0x190 */
    FollowCameraTurn turn; /* 0x1A8 */
    FollowCameraCollision collision; /* 0x1D0 */
    FollowCameraControl control; /* 0x220 */
    FollowCameraUnused2 unused_2; /* 0x240 */
} FollowCameraState;
CAMERA_AT(FollowCameraState, target, 0x40);
CAMERA_AT(FollowCameraState, orbit, 0x130);
CAMERA_AT(FollowCameraState, turn, 0x1A8);
CAMERA_AT(FollowCameraState, collision, 0x1D0);
CAMERA_AT(FollowCameraState, control, 0x220);
CAMERA_AT(FollowCameraState, unused_2, 0x240);

/* CameraInfo of the camera behind the hoverboard (id 8). The second three values are for the air. */
typedef struct HoverboardCameraInfo {
    f32 unk_00; /* 0x00 copied to HoverboardCameraSide.unk_10, which nothing reads */
    u8 pad04[28]; /* as in CameraInfo */
    f32 side_stiffness; /* 0x20 */
    f32 side_damping; /* 0x24 */
    f32 distance; /* 0x28 */
    f32 height; /* 0x2C */
    f32 look_height; /* 0x30 */
    f32 air_distance; /* 0x34 */
    f32 air_height; /* 0x38 */
    f32 air_look_height; /* 0x3C */
    f32 stiffness; /* 0x40 < 0 for the default */
    f32 damping; /* 0x44 */
    f32 height_velocity; /* 0x48 not a setting: the spring of the height keeps its speed here */
} HoverboardCameraInfo;
CAMERA_AT(HoverboardCameraInfo, side_stiffness, 0x20);
CAMERA_AT(HoverboardCameraInfo, height_velocity, 0x48);

/* Camera.type_data of that camera. The angles and the distance are from its target, while it is overhead. */
typedef struct HoverboardCameraPlace {
    Vec4f view; /* 0x00 written when it starts, and not read by its own code */
    f32 yaw; /* 0x10 */
    f32 pitch; /* 0x14 */
    f32 distance; /* 0x18 */
} HoverboardCameraPlace;

/* HoverboardCameraState.mode */
enum HoverboardCameraMode {
    HOVERBOARD_CAMERA_BEHIND = 0,
    HOVERBOARD_CAMERA_OVERHEAD = 1 /* while the hero flies up from a steep ramp */
};

/* Set up, but no code here reads it. 0x00 to 0x2C lie like PoseCameraTurn. */
typedef struct HoverboardCameraUnused {
    Vec4 unk_00; /* 0x00 cleared */
    u8 pad10[16];
    f32 unk_20; /* 0x20 0.8 */
    f32 unk_24; /* 0x24 0.3 */
    s32 unk_28; /* 0x28 0 */
    s16 unk_2C; /* 0x2C 0 */
    u8 pad2E[18];
    f32 unk_40; /* 0x40 4 : 3 */
    u8 pad44[12];
} HoverboardCameraUnused;
CAMERA_SIZE(HoverboardCameraUnused, 0x50);

typedef struct HoverboardCameraTarget {
    Vec4A pos; /* 0x00 a point above the hero; on Rilgar and Kalebo III kept above a fixed height */
    u8 pad10[16];
    Vec4A up; /* 0x20 minus the hero's gravity */
    Vec4A start; /* 0x30 the direction where yaw is 0 */
    s32 unk_40; /* 0x40 only set, 5; in TargetCameraFollow this place is use_hero_moby_yaw */
    struct Moby *moby; /* 0x44 the hero's */
    f32 unk_48; /* 0x48 only set, an angle */
    f32 look_height; /* 0x4C it looks at a point so far above pos */
    u8 pad50[8];
    f32 unk_58; /* 0x58 only set */
    f32 unk_5C; /* 0x5C only set */
} HoverboardCameraTarget;
CAMERA_SIZE(HoverboardCameraTarget, 0x60);

/* Where it wants to be: behind the target, and above it. */
typedef struct HoverboardCameraOffset {
    f32 distance; /* 0x00 */
    f32 unk_04; /* 0x04 only set, 0.5 */
    u8 pad08[8];
    f32 height; /* 0x10 */
    u8 pad14[12];
} HoverboardCameraOffset;
CAMERA_SIZE(HoverboardCameraOffset, 0x20);

/* The point it looks at moves to the side that the board points to. */
typedef struct HoverboardCameraSide {
    Vec4 unk_00; /* 0x00 only cleared */
    f32 unk_10; /* 0x10 only set, from HoverboardCameraInfo.unk_00 */
    u8 pad14[12];
    f32 velocity[4]; /* 0x20 only the first is used */
    u8 pad30[4];
    f32 stiffness; /* 0x34 */
    f32 damping; /* 0x38 */
    f32 max_speed; /* 0x3C */
    f32 offset; /* 0x40 */
    u8 pad44[12];
} HoverboardCameraSide;
CAMERA_SIZE(HoverboardCameraSide, 0x50);

/* How it swings to its place overhead. Each three are yaw, pitch and distance. */
typedef struct HoverboardCameraSwing {
    f32 goal[3]; /* 0x00 */
    f32 velocity[3]; /* 0x0C */
    f32 stiffness[3]; /* 0x18 */
    f32 damping[3]; /* 0x24 */
} HoverboardCameraSwing;

typedef struct HoverboardCameraState {
    Vec4f velocity; /* 0x000 */
    f32 stiffness; /* 0x010 */
    f32 damping; /* 0x014 */
    f32 max_speed; /* 0x018 0 for none */
    s16 mode; /* 0x01C enum HoverboardCameraMode */
    u8 pad1E[18];
    HoverboardCameraUnused unused; /* 0x030 */
    HoverboardCameraTarget target; /* 0x080 */
    HoverboardCameraOffset offset; /* 0x0E0 */
    HoverboardCameraSide side; /* 0x100 */
    HoverboardCameraSwing swing; /* 0x150 */
    f32 look_height; /* 0x180 these six are from HoverboardCameraInfo */
    f32 distance; /* 0x184 */
    f32 height; /* 0x188 */
    f32 air_look_height; /* 0x18C */
    f32 air_distance; /* 0x190 */
    f32 air_height; /* 0x194 */
    u8 pad198[8];
    Vec4A board_up; /* 0x1A0 kept in the overhead mode, not read */
    Vec4A bias; /* 0x1B0 is added to its goal; nothing sets it but to 0 */
    Vec4f bias_velocity; /* 0x1C0 */
    Vec4A target_pos; /* 0x1D0 target.pos before it was kept above that height */
} HoverboardCameraState;
CAMERA_AT(HoverboardCameraState, target, 0x80);
CAMERA_AT(HoverboardCameraState, side, 0x100);
CAMERA_AT(HoverboardCameraState, swing, 0x150);
CAMERA_AT(HoverboardCameraState, look_height, 0x180);
CAMERA_AT(HoverboardCameraState, target_pos, 0x1D0);

typedef LevelPath CameraPath;
CAMERA_AT(CameraPath, points, 0x10);

/* CameraInfo of the cameras that fly along a path (ids 19 and 20). */
typedef struct PathCameraInfo {
    u8 pad00[8];
    s32 sphere; /* 0x08 where the hero must be, < 0 for none.
                   Only one counts: clip_volume, cylinder, sphere, area_path */
    s32 clip_volume; /* 0x0C a cuboid */
    s32 cylinder; /* 0x10 */
    s32 area_path; /* 0x14 a path used as the outline of an area */
    u8 pad18[8];
    s32 path; /* 0x20 the path of the camera */
    s32 look_path; /* 0x24 the path of the point looked at, used without look_moby */
    s32 look_moby; /* 0x28 index of the moby looked at; < 0 for none */
    f32 look_offset[3]; /* 0x2C from that moby, along the axes of the view */
    u8 started; /* 0x38 */
    u8 finished; /* 0x39 ends the flight */
    s16 frames; /* 0x3A how long the flight takes, in ticks; 0 uses speed as it is */
    f32 speed; /* 0x3C per second */
    s32 move_in_fade; /* 0x40 id 19: keeps flying while the picture fades at the end */
    s32 required_hero_state; /* 0x44 < 0 for any */
    s32 required_control_mode; /* 0x48 < 0 for any */
    s32 keep_hero_state; /* 0x4C id 19, 0: the hero waits during the flight and is idle after it */
    s32 racer_moby; /* 0x50 id 20: the moby whose group goes to the hero's rail at the end */
    s32 hero_cuboid; /* 0x54 id 20: where the hero is put */
} PathCameraInfo;
CAMERA_AT(PathCameraInfo, path, 0x20);
CAMERA_AT(PathCameraInfo, started, 0x38);
CAMERA_AT(PathCameraInfo, speed, 0x3C);
CAMERA_AT(PathCameraInfo, hero_cuboid, 0x54);

/* A spring the path cameras set up. Nothing seen here reads it. */
typedef struct PathCameraSpring {
    f32 stiffness; /* 0x00 */
    f32 damping; /* 0x04 */
    u8 pad08[8];
    u8 vel[16]; /* 0x10 */
} PathCameraSpring;

/* How far the flight is. */
typedef struct PathCameraRun {
    s32 segment; /* 0x00 piece of the path */
    f32 segment_dist; /* 0x04 distance on it */
    f32 path_length; /* 0x08 */
    f32 look_path_length; /* 0x0C */
    f32 dist; /* 0x10 flown so far */
    s16 stage; /* 0x14 enum PathCameraStage */
    s16 timer; /* 0x16 frames left */
} PathCameraRun;

/* The path's points that set a field of view. */
typedef struct PathCameraZoom {
    s16 point[8]; /* 0x00 -1 ends the list */
    f32 fov[8]; /* 0x10 degrees */
    f32 old_fov; /* 0x30 radians, from before the flight; put back at the end */
} PathCameraZoom;

enum PathCameraStage {
    PATH_CAMERA_START = 0, /* id 19 first fades out */
    PATH_CAMERA_FLY = 1,
    PATH_CAMERA_FADE = 2, /* id 19 only, as the next one */
    PATH_CAMERA_DONE = 3
};

/* State of the cameras that fly along a path (ids 19 and 20). */
typedef struct PathCameraState {
    PathCameraSpring spring[2]; /* 0x00 */
    PathCameraRun run; /* 0x40 */
    PathCameraZoom zoom; /* 0x58 */
} PathCameraState;
CAMERA_AT(PathCameraState, run, 0x40);
CAMERA_AT(PathCameraState, zoom, 0x58);

/* RaceCameraInfo.stage: the camera flies once, after the one before it (id 20) */
enum RaceCameraStage {
    RACE_CAMERA_WAITS = 0,
    RACE_CAMERA_IS_READY = 1, /* the one before it runs or ran */
    RACE_CAMERA_RUNS = 2
};

/* CameraInfo of the grind race camera on Oltanis (id 21). */
typedef struct RaceCameraInfo {
    u8 pad00[32];
    s32 stage; /* 0x20 enum RaceCameraStage */
    s32 mobys[3]; /* 0x24 one racer for each rail */
    s16 racer_event; /* 0x30 next row of the racer events */
    s16 lean_event; /* 0x32 next row of the lean events */
    s32 rails[3]; /* 0x34 */
} RaceCameraInfo;
CAMERA_AT(RaceCameraInfo, rails, 0x34);

/* Where the race camera is, seen from the hero. */
typedef struct RaceCameraPose {
    f32 yaw; /* 0x00 radians, from the hero's side (Moby.rot_row1): where the camera is, seen from above */
    f32 elevation; /* 0x04 */
    f32 distance; /* 0x08 */
    f32 tilt; /* 0x0C turn of the view around its right axis */
    f32 turn; /* 0x10 turn of the view around the up axis */
} RaceCameraPose;

/* A row of the race camera's table. Angles in degrees. */
typedef struct RaceCameraKey {
    RaceCameraPose pose; /* 0x00 */
    s32 duration; /* 0x14 RACE_KEY_NO_DURATION when the level gives none: do not move on to this row */
    f32 heading[3]; /* 0x18 for each rail: a way in the level from hero to camera (radians), 0 to go by pose.yaw */
    f32 progress[3]; /* 0x24 for each rail: part of the rail done when this row starts */
} RaceCameraKey;
CAMERA_SIZE(RaceCameraKey, 0x30);
#define RACE_KEY_NO_DURATION 10000

/* The row in use. */
typedef struct RaceCameraRun {
    s32 frames; /* 0x00 */
    s32 key; /* 0x04 */
    f32 heading_from; /* 0x08 */
    f32 heading_to; /* 0x0C */
    f32 heading_blend; /* 0x10 0 by pose.yaw, 1 the row's heading */
} RaceCameraRun;

/* State of the race camera (id 21). */
typedef struct RaceCameraState {
    u8 pad00[96];
    RaceCameraPose pose; /* 0x60 */
    f32 vel[5]; /* 0x74 spring speeds of the pose */
    RaceCameraRun run; /* 0x88 */
} RaceCameraState;
CAMERA_AT(RaceCameraState, pose, 0x60);
CAMERA_AT(RaceCameraState, run, 0x88);

/* CameraInfo of the camera on Quartu that turns the follow camera to a target. It never becomes current itself. */
typedef struct LookCameraInfo {
    f32 turn_speed; /* 0x00 degrees a frame, at its fastest */
    u8 pad04[4];
    s32 sphere; /* 0x08 where the hero must be, as in PathCameraInfo */
    s32 clip_volume; /* 0x0C */
    s32 cylinder; /* 0x10 */
    s32 area_path; /* 0x14 */
    u8 pad18[4];
    u8 priority; /* 0x1C */
    u8 pad1D[3];
    s16 frames; /* 0x20 how long it has been turning; < 0 turns this camera off */
    u8 pad22[6];
    s32 keep_out; /* 0x28 a cylinder where it does not work; < 0 for none */
    u8 pad2C[8];
    f32 distance; /* 0x34 of the follow camera; 0 leaves it alone, as with height and look_height */
    f32 height; /* 0x38 */
    s32 stick_frames; /* 0x3C how long the player has had the camera */
    u8 pad40[4];
    f32 look_height; /* 0x44 */
    s32 target_cuboid; /* 0x48 its centre is the target */
} LookCameraInfo;
CAMERA_AT(LookCameraInfo, priority, 0x1C);
CAMERA_AT(LookCameraInfo, frames, 0x20);
CAMERA_AT(LookCameraInfo, keep_out, 0x28);
CAMERA_AT(LookCameraInfo, distance, 0x34);
CAMERA_AT(LookCameraInfo, target_cuboid, 0x48);

/* The parameters of camera cam in the level's table. */
#define CAMERA_INFO(type, table, cam) ((type *)((CameraDef *)(table))[((Camera *)(cam))->def_index].info)

#undef CAMERA_AT
#undef CAMERA_SIZE

/* The camera system again from &camera->pos (0x140), for code that keeps only that address */
#define CAMERA_OF_POS(pos) ((CameraSystem *)((char *)(pos) - 0x140))

#endif /* CAMERA_H */
