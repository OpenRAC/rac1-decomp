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
 * matched code shows; unkXXX = accessed, meaning unknown; padXXX = not
 * accessed by the camera code.
 */

#include "common.h"
#include "structs/vector.h"
#include "enums/camera_mode.h"

struct Moby;

#define CAMERA_SLOT_COUNT 48
#define CAMERA_STATE_SIZE 0x280 /* bytes in one Camera.state_buf */

/* Camera ids the camera code treats in a special way (Camera.id). */
#define CAMERA_ID_BEHIND_HERO 0
#define CAMERA_ID_POSE 5     /* held at a pose by scripts (PoseCameraState) */
#define CAMERA_ID_NO_SHAKE 6 /* the orbit camera (OrbitCameraState); also skips the underwater test */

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
    u8 type_data[0x24];        /* 0x40 per-type state (read by the type's hooks) */
    CameraVec3 prev_pos;       /* 0x64 pos as of the last frame or switch */
    void *state_buf;           /* 0x70 the type's 0x280-byte state: gCamCurState while current */
    s32 activation;            /* 0x74 enum CameraActivationMode, from CameraInfo.activation */
    f32 blend_time;            /* 0x78 blend rate or frames for the switch to it; <= 0: default */
    u8 priority;               /* 0x7C 0 = never activates; higher wins (CameraInfo.priority) */
    u8 handoff_state;          /* 0x7D rules 1 and 2 only activate once it is set */
    s16 transition_state;      /* 0x7E enum CameraTransition */
    s16 unk80;                 /* 0x80 -1 after setup_level_cameras */
    s16 unk82;                 /* 0x82 -1 after setup_level_cameras */
    s16 def_index;             /* 0x84 row of gCameraDefs */
    s16 id;                    /* 0x86 camera id (CameraDef.id): 0 behind the hero; 6 turns shake off */
    u8 mode;                   /* 0x88 enum PoseCameraMode, for the pose camera (id 5) */
    u8 hit_wall;               /* 0x89 resolve_camera_movement_collisions hit something */
    s16 snap;                  /* 0x8A nonzero: resolve_camera_movement_collisions jumps to the target once */
    s16 type;                  /* 0x8C index into camera_types (find_camera_table_index_by_id(id)) */
    s16 hard_cut;              /* 0x8E 1 when it became current without a blend */
    u8 pad90[0x10];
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

/* A camera type, one 0x14-byte row of the camera-type table (the camvtbl
   record: executable D_001E8F80, level D_L00_001EAC00), id -1 ends it. Each
   hook gets the camera; a null hook is skipped. */
typedef struct CameraType {
    s32 id;                                        /* 0x00 Camera.id this type serves; -1 ends the table */
    s32 (*check)(Camera *cam, Camera *current);    /* 0x04 -1 never, 1 always, else the activation rule decides */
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
    s32 clip_volume;           /* 0x0C rule 4: active while the hero is inside it */
    u8 pad10[0xC];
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
    u8 pad00[0xC];
    u16 id;                    /* 0x0C copied to Camera.id */
    u8 pad0E[2];
    s32 unk10;                 /* 0x10 */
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
    u8 pad14[0xC];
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
    struct Moby *hero_coll_moby; /* 0xC4 collision moby kept for camera id 0 */
    f32 fade_rate;             /* 0xC8 advance_timed_camera_control takes it off gFade each frame */
    s32 unkCC;                 /* 0xCC */
    s32 unkD0;                 /* 0xD0 */
    struct Moby *ground_moby;  /* 0xD4 moby the hero stands on (not class 0x4BA/0x336) */
    f32 ground_z;              /* 0xD8 its z last frame */
    f32 ground_dz;             /* 0xDC its z change this frame (0 under 0.001) */
} CameraFollow;
CAMERA_AT(CameraFollow, up_vel, 0x50);
CAMERA_AT(CameraFollow, yaw_hist, 0xAC);
CAMERA_AT(CameraFollow, coll_bits, 0xC0);
CAMERA_AT(CameraFollow, ground_moby, 0xD4);
CAMERA_SIZE(CameraFollow, 0xE0);

/* The eased blend step_camera_blend runs (gCamera.blend.lerp). */
typedef struct CamBlendLerp {
    f32 rot_t;                 /* 0x00 rotation progress 0..1 */
    f32 rot_rate;              /* 0x04 per frame, times frame_scale */
    f32 rot_rate_cfg;          /* 0x08 set by the switch (0.018, 0.01, or Camera.blend_time) */
    f32 pos_t;                 /* 0x0C position progress 0..1 */
    f32 pos_rate;              /* 0x10 */
    f32 pos_rate_cfg;          /* 0x14 */
    u8 pad18[8];
    Vec4 from_rot;             /* 0x20 quaternion it starts from */
    Vec4 from_pos;             /* 0x30 position it starts from */
    Vec4 pos;                  /* 0x40 blended position */
    Vec4 rot;                  /* 0x50 blended rotation quaternion */
} CamBlendLerp;
CAMERA_AT(CamBlendLerp, from_rot, 0x20);
CAMERA_SIZE(CamBlendLerp, 0x60);

/* The yaw/pitch/distance blend advance_alternate_camera_transition runs (gCamera.blend.orbit). */
typedef struct CamBlendOrbit {
    f32 yaw;                   /* 0x00 */
    f32 pitch;                 /* 0x04 */
    f32 dist;                  /* 0x08 */
    s32 frames_left;           /* 0x0C counted down (FastDecTimer) */
    f32 inv_frames;            /* 0x10 1 / frames_left at the start */
    s32 frames;                /* 0x14 length; the switch sets it (40, or Camera.blend_time) */
    u8 pad18[8];
    Vec4 fwd;                  /* 0x20 axes the angles are measured in */
    Vec4 up;                   /* 0x30 */
    Vec4 rot;                  /* 0x40 rotation quaternion */
    Vec4 pos;                  /* 0x50 position */
    Vec4 saved_rot;            /* 0x60 quaternion kept across a restart */
} CamBlendOrbit;
CAMERA_AT(CamBlendOrbit, fwd, 0x20);
CAMERA_SIZE(CamBlendOrbit, 0x70);

/* The switch blend: gCamera.blend (D_001872B0, level D_L00_00166FF0). */
typedef struct CamBlend {
    s16 phase;                 /* 0x00 enum CamBlendPhase */
    u8 kind;                   /* 0x02 enum CamBlendKind of the running blend */
    u8 next_kind;              /* 0x03 the kind the switch asked for */
    u8 pad04[0xC];
    CamBlendLerp lerp;         /* 0x10 */
    CamBlendOrbit orbit;       /* 0x70 */
} CamBlend;
CAMERA_AT(CamBlend, lerp, 0x10);
CAMERA_AT(CamBlend, orbit, 0x70);
CAMERA_SIZE(CamBlend, 0xE0);

/* The camera block, 0x3A0 bytes: gCamera (D_00187040; level 00
   D_L00_00166D80, gCameraLvl). transition.c clears it on a level load. */
typedef struct CameraSystem {
    u8 pad000[0x40];
    f32 view_matrix[4][4];     /* 0x040 the renderer's view matrix (draw.c) */
    u8 pad080[0xC0];
    Vec4 pos;                  /* 0x140 eye position (D_00187180) */
    Vec4 rot;                  /* 0x150 Euler angles of matrix; z is the yaw (D_00187198) */
    CameraShake shake[2];      /* 0x160 (D_001871A0) */
    Camera *current;           /* 0x180 (D_001871C0) */
    Camera *previous;          /* 0x184 */
    u8 pad188[8];
    CameraFollow follow;       /* 0x190 (D_001871D0) */
    CamBlend blend;            /* 0x270 (D_001872B0) */
    Vec4 matrix[3];            /* 0x350 view rotation rows (D_00187390, D_001873A0, D_001873B0) */
    s32 unk380[5];             /* 0x380 zeroed by setup_level_cameras */
    s32 underwater;            /* 0x394 the eye is under water (D_001873D4) */
    s32 frames;                /* 0x398 frames since the last switch */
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

/* The debug free camera (D_0018C418, level D_L00_0016C158; update_debug_camera). */
typedef struct DebugFreeCam {
    u8 pad00[8];
    s32 flags;                 /* 0x08 bit 3 read by update_debug_camera */
    u8 pad0C[8];
    s32 active;                /* 0x14 nonzero: the camera code stops writing gCamera's view */
    u8 pad18[4];
    s32 unk1C;                 /* 0x1C cleared on a level load (transition.c) */
} DebugFreeCam;
CAMERA_AT(DebugFreeCam, active, 0x14);

/*
 * The states that Camera.state_buf points to. Each camera type has its own layout in the same CAMERA_STATE_SIZE bytes.
 */

/* The first-person camera. */
typedef struct FirstPersonCameraState {
    f32 yaw_input;             /* 0x00 smoothed stick, -1..1 */
    f32 yaw_vel;               /* 0x04 */
    f32 pitch_input;           /* 0x08 */
    f32 pitch_vel;             /* 0x0C */
    f32 pitch;                 /* 0x10 how far the view is turned up or down */
    f32 push;                  /* 0x14 how far the eye moves along the view */
    f32 push_vel;              /* 0x18 */
} FirstPersonCameraState;

/* How the pose camera gets to its goal (Camera.mode). Any other value uses the springs. */
enum PoseCameraMode {
    POSE_CAMERA_SNAP = 1,
    POSE_CAMERA_EASE = 2, /* in a straight line, over PoseCameraMove.frames */
    POSE_CAMERA_ORBIT = 3 /* around the hero, over PoseCameraMove.frames */
};

typedef struct PoseCameraTurn {
    f32 vel[3];                /* 0x00 */
    u8 pad0C[0x14];
    f32 stiffness;             /* 0x20 */
    f32 damping;               /* 0x24 */
    f32 max_speed;             /* 0x28 */
    s16 enabled;               /* 0x2C */
    u8 pad2E[2];
} PoseCameraTurn;
CAMERA_SIZE(PoseCameraTurn, 0x30);

typedef struct PoseCameraGoal {
    Vec4 pos;                  /* 0x00 */
    Vec4 rot;                  /* 0x10 Euler angles */
} PoseCameraGoal;

typedef struct PoseCameraMove {
    s32 frames_left;           /* 0x00 */
    s32 frames;                /* 0x04 */
    f32 goal_polar[3];         /* 0x08 yaw, pitch and distance of the goal, seen from the hero */
    u8 pad14[8];
    f32 polar[3];              /* 0x1C the same for the camera now */
    u8 pad28[8];
    Vec4 center;               /* 0x30 what the camera turns around; eased to the hero */
    s32 collide;               /* 0x40 nonzero: the camera stops at walls */
    f32 start_slope;           /* 0x44 how the distance eases: the curve's slope at the start */
    f32 end_slope;             /* 0x48 and at the end */
} PoseCameraMove;
CAMERA_AT(PoseCameraMove, polar, 0x1C);
CAMERA_AT(PoseCameraMove, end_slope, 0x48);

/* Camera id 5. */
typedef struct PoseCameraState {
    f32 pos_vel[3];            /* 0x00 */
    u8 pad0C[4];
    f32 pos_stiffness;         /* 0x10 */
    f32 pos_damping;           /* 0x14 */
    f32 pos_max_speed;         /* 0x18 */
    s16 pos_enabled;           /* 0x1C */
    u8 pad1E[0x12];
    PoseCameraTurn turn;       /* 0x30 */
    u8 pad60[0x20];
    PoseCameraGoal goal;       /* 0x80 */
    u8 padA0[0x20];
    s32 unkC0;                 /* 0xC0 set to 4, never read here */
    u8 padC4[0x1C];
    PoseCameraMove move;       /* 0xE0 */
} PoseCameraState;
CAMERA_AT(PoseCameraState, goal, 0x80);
CAMERA_AT(PoseCameraState, unkC0, 0xC0);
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
    Vec4 pos;                  /* 0x00 */
    f32 rot[4];                /* 0x10 Euler angles; the goal yaw is measured from rot[2] */
} OrbitCameraOrigin;

/* Camera id 6, and the other cameras that use the orbit functions. */
typedef struct OrbitCameraState {
    f32 vel[ORBIT_VALUES];       /* 0x00 */
    f32 goal[ORBIT_VALUES];      /* 0x14 */
    f32 stiffness[ORBIT_VALUES]; /* 0x28 */
    f32 damping[ORBIT_VALUES];   /* 0x3C */
    f32 max_speed[ORBIT_VALUES]; /* 0x50 */
    f32 start[ORBIT_VALUES];     /* 0x64 the values it starts at around a moby */
    u8 pad78[8];
    f32 origin_goal[4];          /* 0x80 */
    f32 origin_vel[3];           /* 0x90 */
    s32 origin_snap;             /* 0x9C nonzero: origin takes origin_goal at once */
    f32 origin_stiffness;        /* 0xA0 */
    f32 origin_damping;          /* 0xA4 */
    f32 origin_max_speed;        /* 0xA8 */
    f32 roll;                    /* 0xAC */
    OrbitCameraOrigin origin;    /* 0xB0 */
    u8 padD0[0x20];
    s32 unkF0;                   /* 0xF0 cleared by initialize_orbit_camera_state */
} OrbitCameraState;
CAMERA_AT(OrbitCameraState, start, 0x64);
CAMERA_AT(OrbitCameraState, origin_goal, 0x80);
CAMERA_AT(OrbitCameraState, roll, 0xAC);
CAMERA_AT(OrbitCameraState, origin, 0xB0);
CAMERA_AT(OrbitCameraState, unkF0, 0xF0);

typedef struct TargetCameraFollow {
    u8 pad00[0x30];
    Vec4 dir;                  /* 0x30 level direction from the camera to the target */
    s32 use_hero_moby_yaw;     /* 0x40 1: turn to hero_moby's yaw, not the hero's motion yaw */
    struct Moby *hero_moby;    /* 0x44 */
    f32 unk48;                 /* 0x48 */
    f32 look_height;           /* 0x4C height above the hero that the view looks at */
    u8 pad50[8];
    f32 unk58;                 /* 0x58 */
    f32 unk5C;                 /* 0x5C */
} TargetCameraFollow;
CAMERA_SIZE(TargetCameraFollow, 0x60);

/* The camera while the hero swings from, or is pulled to, a target (Swingshot and grapple). */
typedef struct TargetCameraState {
    f32 unk00[3];              /* 0x00 */
    u8 pad0C[4];
    f32 unk10;                 /* 0x10 */
    f32 unk14;                 /* 0x14 */
    s32 unk18;                 /* 0x18 */
    s16 unk1C;                 /* 0x1C */
    s16 unk1E;                 /* 0x1E */
    u8 pad20[0x10];
    f32 view_turn;             /* 0x30 turn speed toward the hero; a 0..1 share of the turn in state 0x25 */
    f32 unk34;                 /* 0x34 */
    f32 unk38;                 /* 0x38 */
    s32 unk3C;                 /* 0x3C */
    TargetCameraFollow follow; /* 0x40 */
    f32 distance;              /* 0xA0 */
    f32 unkA4;                 /* 0xA4 */
    u8 padA8[8];
    f32 height;                /* 0xB0 */
    f32 unkB4;                 /* 0xB4 */
    f32 yaw;                   /* 0xB8 */
    f32 yaw_vel;               /* 0xBC */
    struct Moby *target;       /* 0xC0 what the state was set up for */
} TargetCameraState;
CAMERA_AT(TargetCameraState, follow, 0x40);
CAMERA_AT(TargetCameraState, distance, 0xA0);
CAMERA_AT(TargetCameraState, yaw, 0xB8);
CAMERA_AT(TargetCameraState, target, 0xC0);

#undef CAMERA_AT
#undef CAMERA_SIZE

#endif /* CAMERA_H */
