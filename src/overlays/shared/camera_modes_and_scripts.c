/*
 * The camera types that all levels have, and the hooks and scripts that use them (docs/game/camera.md):
 *   - the follow camera's update hook, id 0 (its steps are in follow_camera.c);
 *   - first person, id 4: the eye is at the hero's head and the sticks turn it;
 *   - pose, id 5: a script sends it to a place and an angle;
 *   - orbit, id 6: around a point, by yaw, pitch and distance;
 *   - target, id 7: behind a hero who hangs from the Swingshot or is pulled by it;
 *   - swing and aim cameras: these never become the current camera. While the hero is in one of their volumes they
 *     steer the follow camera with its setters.
 * Last are the sound emitters of the level, which retail put behind them. The states are in structs/camera.h.
 * Starts at 0x002EB0D8 (was vendor_002EB0D8.c).
 */
#include "common.h"
#include "structs/vector.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/camera.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/lights.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/follow_camera.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/level.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/audio/sound.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/collision_queries.h"
#include "overlays/shared/small_word_helpers.h"
#include "overlays/shared/fast_vector_math.h"
#include "game/system/stub.h"
#include "enums/ground_type.h"
extern char g_hero[];
extern u8 hero_pos[];
extern PadState g_controller_state;
extern char hero_motion_rotation_for_local_pivot[];
extern s32 hero_control_mode[];
extern unsigned char hero_vehicle_mode NOT_SDA;
extern int pad_held NOT_SDA;

extern int vendor_stock[] MACRO_ADDR;
/* A word behind the vendor's stock: how fast the camera turns, 0 to 2, the third entry of the camera options in the
   menu. The game starts with 1. */
#define CAMERA_SPEED_SETTING vendor_stock[5]
extern float follow_camera_yaw_rate_table[3] SDATA(follow_camera_yaw_rate_table); /* 1, 1.3 and 1.6 degrees a frame */
extern float follow_camera_yaw_speed SDATA(follow_camera_yaw_speed); /* the one in use */
extern void apply_follow_camera_translation();

/* The follow camera's update hook, one frame: moves it with the platform under the hero, asks for what the hero's state
   needs, works out the target, then the view, and last eases the settings and resets the requests. Profile_Mark does
   nothing. */
void follow_camera_update(Camera *camera) {
    char *collision = *(char **)&camera->state_buf + 464; /* FollowCameraState.collision */
    follow_camera_yaw_speed = follow_camera_yaw_rate_table[CAMERA_SPEED_SETTING];
    apply_follow_camera_translation(camera);
    follow_camera_apply_overrides(camera);
    Profile_Mark(camera);
    follow_camera_springs(camera);
    Profile_Mark(camera, collision);
    update_follow_camera_pose(camera);
    Profile_Mark(camera);
    follow_camera_approach(camera);
}

/* ---- First person (HERO_CAMERA_LOOK) ---- */

extern char hero_globals_base[] NOT_SDA;
extern int gCheats_3 MACRO_ADDR; /* gCheats[CHEAT_BIG_HEAD_CLANK], read as a byte */

/* How high the eye is above the hero's position. */
#define EYE_HEIGHT_RATCHET 1.6f
#define EYE_HEIGHT_CLANK 0.9f
#define EYE_HEIGHT_BIG_HEAD_CLANK 1.2f
#define EYE_HEIGHT_GIANT_CLANK 9.5f

/* Puts the first-person eye above the hero, along the hero's up axis. The height depends on the vehicle. */
void update_first_person_camera_position(char *camera) {
    char up[16] __attribute__((aligned(16)));
    char eye[16] __attribute__((aligned(16)));
    struct Hero *hero = (struct Hero *)g_hero;
    int form;
    vec_scale_to_length(up, &hero->moby->rot_row2, 1.0f);
    form = hero->vehicle_mode;
    if (form == HERO_AS_GIANT_CLANK) {
        FastVecScale(eye, up, EYE_HEIGHT_GIANT_CLANK);
    } else if (form == HERO_AS_CLANK) {
        if (*(unsigned char *)&gCheats_3) {
            FastVecScale(eye, up, EYE_HEIGHT_BIG_HEAD_CLANK);
        } else {
            FastVecScale(eye, up, EYE_HEIGHT_CLANK);
        }
    } else {
        FastVecScale(eye, up, EYE_HEIGHT_RATCHET);
    }
    camera += 48; /* Camera.pos */
    FastVecAdd(camera, (char *)&hero_pos, eye);
    FastVecAdd(camera, (char *)&hero_pos + 192, camera); /* HeroMotion.platform_carry */
}

extern void *level_previous_camera; /* gCameraLvl.previous */

/* Starts the first-person view: the way the last camera looked, but level. Camera.type_data keeps that direction. The
   Clank with a big head starts lower here, and the first update moves the eye up. */
void initialize_first_person_camera_pose(char *camera) {
    float up[4];
    float eye[4];
    struct Hero *hero = (struct Hero *)g_hero;
    Camera *side; /* KEPT: camera + 16 as a camera: its basis[0] is basis[1], the side */
    int form;
    void *previous;
    char *up_row;
    vec_scale_to_length(up, &hero->moby->rot_row2, 1.0f);
    form = hero->vehicle_mode;
    if (form == HERO_AS_GIANT_CLANK) {
        FastVecScale(eye, up, EYE_HEIGHT_GIANT_CLANK);
    } else if (form == HERO_AS_CLANK) {
        FastVecScale(eye, up, EYE_HEIGHT_CLANK);
    } else {
        FastVecScale(eye, up, EYE_HEIGHT_RATCHET);
    }
    FastVecAdd(camera + 48, g_hero + 128, eye);
    previous = level_previous_camera;
    up_row = camera + 32;
    qcopy(up_row, up);
    side = (Camera *)(camera + 16);
    FastVecCross(side->basis, previous, up);
    vec_scale_to_length(side->basis, side->basis, 1.0f);
    FastVecCross(camera, up, side->basis);
    qcopy(camera + 64, camera);
}
/* clang-format off */
/* The first-person camera's reset: no input, no turn, and the view it starts with. Adapted from Lombyte's project
   (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002e9ef0. */
void reset_hero_aligned_camera(camera)
    char *camera;
{
    /* clang-format on */
    int *state = *(int **)&((Camera *)camera)->state_buf; /* FirstPersonCameraState, cleared as words */
    state[0] = 0;
    state[2] = 0;
    state[1] = 0;
    state[3] = 0;
    state[4] = 0;
    state[5] = 0;
    state[6] = 0;
    initialize_first_person_camera_pose(camera);
    ((Camera *)camera)->transition_state = CAMERA_TRANSITION_NONE;
}
extern Hero g_hero_r __asm__("D_0013F450");
extern CameraSystem gCameraLvl_r __asm__("D_L00_00166D80");
extern int aim_is_inverted MACRO_ADDR;
extern float hero_aligned_camera_rotation_gain_at_zero_input_gp
    SDATA(hero_aligned_camera_rotation_gain_at_zero_input_gp);
extern float hero_aligned_camera_rotation_gain_at_unit_input_gp
    SDATA(hero_aligned_camera_rotation_gain_at_unit_input_gp);
extern float hero_aligned_camera_input_stiffness_gp SDATA(hero_aligned_camera_input_stiffness_gp);
extern float hero_aligned_camera_input_damping_gp SDATA(hero_aligned_camera_input_damping_gp);
extern float hero_aligned_camera_input_step_limit_gp SDATA(hero_aligned_camera_input_step_limit_gp);
void update_first_person_camera_position_v(void *) __asm__("func_L00_002EB170");

float Cam_InterpValues_v(float, float, float, float, float, float *) __asm__("func_001EC120");

int coll_sphere_v(void *, int, void *, float) __asm__("func_L00_001F10E0");

/* The speed of a turn in radians a frame: it grows with the eased stick. */
#define TURN_SPEED(stick)                                                                                           \
    (hero_aligned_camera_rotation_gain_at_zero_input_gp) + ((hero_aligned_camera_rotation_gain_at_unit_input_gp) -  \
                                                            (hero_aligned_camera_rotation_gain_at_zero_input_gp)) * \
                                                               (stick)
/* An eased stick, one frame on. */
#define EASE_STICK(eased, input, speed)                                                                                \
    Cam_InterpValues_v(eased, input, (hero_aligned_camera_input_stiffness_gp), (hero_aligned_camera_input_damping_gp), \
                       (hero_aligned_camera_input_step_limit_gp), speed)
/* 1 while a button is held; bit is its number in PadState.held. */
#define BUTTON_HELD(bit) IntToFloat((g_controller_state.held >> (bit)) & 1)
#define BIT_UP 12
#define BIT_RIGHT 13
#define BIT_DOWN 14
#define BIT_LEFT 15

#define PITCH_SLOW DEG(64) /* from here on the pitch gets slower, */
#define PITCH_SLOW_RANGE 0.3490659f /* DEG(20), until it would stop here; */
#define MAX_PITCH DEG(84) /* and this is the end */

/* The first-person camera's update hook: turns the view with the sticks or the buttons, and hides the hero once the
   view has arrived.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002e9f38. */
void update_first_person_camera(Camera *camera) {
    Vec4 up;
    Vec4 side;
    Vec4 forward;
    FirstPersonCameraState *state;
    float input, eased, speed;
    state = (FirstPersonCameraState *)camera->state_buf;
    update_first_person_camera_position_v(camera);
    vec_scale_to_length(&up, &g_hero_r.moby->rot_row2, 1.0f);
    if (gCameraLvl_r.blend.phase == CAM_BLEND_NONE && g_hero_r.hide_hero == 0)
        g_hero_r.hide_hero = 1;
    /* Yaw: the left stick, else the right stick, else the left and right buttons. */
    input = -g_controller_state.analog[2];
    if (input == 0.0f)
        input = -g_controller_state.analog[0];
    if (input == 0.0f)
        input = BUTTON_HELD(BIT_LEFT);
    if (input == 0.0f)
        input = -BUTTON_HELD(BIT_RIGHT);
    eased = absolute_float(state->yaw_input);
    speed = TURN_SPEED(eased);
    state->yaw_input = eased = EASE_STICK(state->yaw_input, input, &state->yaw_vel);
    if (eased != 0.0f)
        rotate_vector_around_axis(camera->basis, camera->basis, &up, speed * eased);
    /* It also turns with the platform the hero stands on. */
    if (g_hero_r.motion.platform_carry.f[3] != 0.0f && g_hero_r.magnet_mode == 0)
        rotate_vector_around_axis(camera->basis, camera->basis, &up, g_hero_r.motion.platform_carry.f[3]);
    /* Pitch, in the same order. A hero who was running has the stick pushed, so it waits for the blend to end. */
    input = -g_controller_state.analog[3];
    if (input == 0.0f)
        input = -g_controller_state.analog[1];
    if (input == 0.0f)
        input = BUTTON_HELD(BIT_UP);
    if (input == 0.0f)
        input = -BUTTON_HELD(BIT_DOWN);
    if (gCameraLvl_r.blend.phase != CAM_BLEND_NONE && g_hero_r.state.prev == HERO_STATE_RUN)
        input = 0.0f;
    if (aim_is_inverted == 0)
        input = -input;
    eased = absolute_float(state->pitch_input);
    speed = TURN_SPEED(eased);
    state->pitch_input = EASE_STICK(state->pitch_input, input, &state->pitch_vel);
    if (state->pitch_input != 0.0f) {
        float turn, angle, zero;
        FastVecCross(&side, camera->basis, &up);
        turn = speed * state->pitch_input;
        angle = absolute_float(FastAddRots(state->pitch, turn));
        if (PITCH_SLOW < angle && absolute_float(state->pitch) < angle)
            turn += (0.0f - turn) * (FastSubRots(angle, PITCH_SLOW) / PITCH_SLOW_RANGE);
        /* Looking steeply down moves the eye up to 0.5 to the front, not up or down. 1.1152654 is just under 64
           degrees. */
        if (angle >= 1.1152654f && state->pitch > 0.0f)
            state->push = Cam_InterpValues_v(state->push, 0.5f, 0.005f, 0.2f, 0.0f, &state->push_vel);
        else
            state->push = Cam_InterpValues_v(state->push, 0.0f, 0.005f, 0.2f, 0.0f, &state->push_vel);
        zero = 0.0f;
        forward.f[0] = *(float *)&camera->basis[0];
        forward.f[1] = *(float *)((u8 *)camera + 4); /* KEPT: basis is a 128-bit integer, so its y has no field */
        forward.f[3] = zero;
        forward.f[2] = zero;
        vec_scale_to_length(&forward, &forward, state->push);
        FastVecAdd(&camera->pos, &camera->pos, &forward);
        if (coll_sphere_v(&camera->pos, COLL_NO_SHAPES | COLL_BOTH_SIDES, (u8 *)g_hero_r.moby, 0.3f))
            state->push = Cam_InterpValues_v(state->push, zero, 0.005f, 0.2f, zero, &state->push_vel);
        angle = FastAddRots(state->pitch, turn);
        if (absolute_float(angle) > MAX_PITCH) {
            float limit = MAX_PITCH;
            if (!(zero < angle))
                limit = -MAX_PITCH;
            turn = FastSubRots(limit, state->pitch);
        }
        rotate_vector_around_axis(camera->basis, camera->basis, &side, turn);
        state->pitch = FastAddRots(state->pitch, turn);
    }
    vec_scale_to_length(camera->basis, camera->basis, 1.0f);
    FastVecCross(&camera->basis[1], camera, &up);
    vec_scale_to_length(&camera->basis[1], &camera->basis[1], 1.0f);
    FastVecCross(&camera->basis[2], &camera->basis[1], camera);
}
typedef int QuadInt __attribute__((mode(TI))); /* KEPT: copies a whole vector at once */
/* The level's parameters for this camera, as far as the check uses them. */
typedef struct {
    u8 pad00[32];
    s16 asked_frames; /* 0x20: frames the hero has asked for the camera in a row */
    s16 asked; /* 0x22: nonzero after a frame in which the hero asked */
    s32 turn_frames; /* 0x24: frames left to turn the follow camera back behind the hero */
} FirstPersonCheckInfo;
typedef struct {
    u8 pad00[28];
    FirstPersonCheckInfo *info; /* 0x1C */
} FirstPersonCheckDef;
extern Hero g_hero_r2 __asm__("D_0013F450") NOT_SDA;
extern QuadInt hero_pos_r __asm__("D_0013F4D0") NOT_SDA;
extern FirstPersonCheckDef *camera_descriptors_r __asm__("D_L00_0015F050") MACRO_ADDR;
extern char *g_current_follow_cam_r __asm__("D_L00_00166F00") NOT_SDA;
extern char level_camera_follow[] NOT_SDA;

#define HERO_ASKS_TICKS 7 /* in a row, before the view goes to first person */
#define TURN_BACK_TICKS 30 /* the follow camera's turn after it */
/* Cameras that can go to first person: they all follow the hero. */
#define FOLLOWS_HERO(id) ((id) == CAMERA_ID_BEHIND_HERO || (id) == 10 || (id) == 14 || (id) == 2)

/* The first-person camera's check hook: ALWAYS once the hero has asked for it long enough. In the frames before
   that, and for a while after the hero lets go, the follow camera turns to behind the hero. Some volumes of the level
   do not allow first person. Adapted from Lombyte's project (GPL-3.0) for PAL:
   overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002ea488. */
int first_person_camera_check(Camera *camera, Camera *best) {
    FirstPersonCheckInfo *info;
    Camera *current;
    char *volume;
    s32 asked;
    int best_id;
    int id;
    Vec4 v;
    Vec4 view_flat, hero_flat;
    f32 length, angle;
    Hero *hero;
    char *follow, *system, *up;

    info = camera_descriptors_r[camera->def_index].info;
    hero = &g_hero_r2;
    asked = hero->camera_id;
    if (asked == camera->id || asked == HERO_CAMERA_LOOK_WITH_WEAPON) {
        current = g_current_follow_cam_r;
        best_id = best->id;
        if (!FOLLOWS_HERO(best_id))
            goto off;
        id = current->id;
        if (!FOLLOWS_HERO(id))
            goto off;
        *(QuadInt *)&v = hero_pos_r;
        volume = find_camera_collision_volume_for_point(&v, 0.25f);
        if (volume && (((CameraVolume *)volume)->flags & 1))
            return CAMERA_CHECK_RULE_DECIDES;
        info->turn_frames = 0;
        info->asked = 1;
        info->asked_frames++;
        if (info->asked_frames >= scale_ticks(HERO_ASKS_TICKS)) {
            if (current->id == CAMERA_ID_BEHIND_HERO)
                camera->priority = 5;
            return CAMERA_CHECK_ALWAYS;
        }
        v.f[0] = FastCos(g_hero_r2.motion.rot.f[2]);
        v.f[1] = FastSin(g_hero_r2.motion.rot.f[2]);
        *(s32 *)&v.f[2] = 0;
        set_follow_camera_angle_blend_from_direction(&v, DEG(4), v.f[2]);
        goto turn;
    off:
        info->asked_frames = 0;
        info->asked = 0;
        goto turn;
    }
    info->asked_frames = 0;
    if (info->asked == 0)
        goto turn;
    info->asked = 0;
    /* KEPT: level_camera_follow is gCameraLvl.follow, and the block is reached from it as retail does. */
    follow = level_camera_follow;
    system = follow - 400;
    up = (char *)&((CameraFollow *)follow)->up_target;
    FastVecScale(&v, up, FastVecDot(up, ((CameraSystem *)system)->current));
    FastVecSub(&view_flat, ((CameraSystem *)system)->current, &v);
    FastVecScale(&v, up, FastVecDot(up, &hero->moby->rot_row0));
    FastVecSub(&hero_flat, &hero->moby->rot_row0, &v);
    /* The way the view and the hero face, both without their up part. */
    length = FastVecLength(&hero_flat);
    if (length != 0.0f) {
        length *= FastVecLength(&view_flat);
    }
    if (length != 0.0f) {
        angle = FastArcSin(FastVecDot(&hero_flat, &view_flat) / length);
        /* 80 degrees or more apart: a cut to the camera behind the hero, not a turn. */
        if (DEG(80) <= DEG(90) - angle) {
            init_camera_system();
            return CAMERA_CHECK_RULE_DECIDES;
        }
    }
    info->turn_frames = scale_ticks(TURN_BACK_TICKS);
turn:
    if (info->turn_frames) {
        fast_dec_timer(&info->turn_frames);
        v.f[0] = FastCos(g_hero_r2.motion.rot.f[2]);
        v.f[1] = FastSin(g_hero_r2.motion.rot.f[2]);
        *(s32 *)&v.f[2] = 0;
        set_follow_camera_angle_blend_from_direction(&v, DEG(8), v.f[2]);
    }
    return CAMERA_CHECK_RULE_DECIDES;
}
extern CameraSystem gCameraLvl;
extern void reset_hero_aligned_camera(char *);

/* Default rate of a blend between two cameras: 56 frames. */
#define BLEND_RATE 0.018f

/* The first-person camera's activate hook: a quick blend into the view, and its sound. */
void activate_first_person_camera(char *camera) {
    CameraSystem *cameras = &gCameraLvl;
    CameraSystem *cameras2;
    if (cameras->blend.phase == CAM_BLEND_NONE)
        cameras->blend.phase = CAM_BLEND_START;
    else
        cameras->blend.phase = CAM_BLEND_RESTART;
    cameras2 = &gCameraLvl;
    cameras2->blend.next_kind = CAM_BLEND_LERP;
    cameras2->blend.lerp.pos_rate_cfg = 0.05f;
    cameras2->blend.lerp.rot_rate_cfg = 0.05f;
    reset_hero_aligned_camera(camera);
    if (cameras2->follow.hero_coll_moby != 0)
        Moby_PlaySound(0, 0, (int)cameras2->follow.hero_coll_moby);
}

/* Lets go of the first-person camera once the hero no longer asks for it: with a cut when it was still blending and
   looks 80 degrees or more away from the hero's forward, with a blend otherwise. */
void select_camera_mode_by_hero_vector_alignment(Camera *camera) {
    Hero *hero = (Hero *)g_hero;
    CameraSystem *cameras;
    CameraSystem *cameras2;
    Vec4A along_up, view_flat, hero_flat;
    char *up;
    float length, angle;
    int asked = hero->camera_id;
    if (asked == HERO_CAMERA_LOOK_WITH_WEAPON || asked == HERO_CAMERA_LOOK)
        return;
    cameras = &gCameraLvl;
    if (cameras->blend.phase == CAM_BLEND_NONE) {
        cameras->blend.next_kind = CAM_BLEND_LERP;
        camera->transition_state = CAMERA_TRANSITION_BLEND;
        cameras->blend.lerp.pos_rate_cfg = BLEND_RATE;
        cameras->blend.lerp.rot_rate_cfg = BLEND_RATE;
        return;
    }
    /* The way the view and the hero face, both without their up part. */
    up = (char *)&cameras->follow.up_target;
    FastVecScale(&along_up, up, FastVecDot(up, camera));
    FastVecSub(&view_flat, camera, &along_up);
    FastVecScale(&along_up, up, FastVecDot(up, &hero->moby->rot_row0));
    FastVecSub(&hero_flat, &hero->moby->rot_row0, &along_up);
    length = FastVecLength(&hero_flat);
    if (length != 0.0f) {
        length *= FastVecLength(&view_flat);
        if (length != 0.0f) {
            angle = DEG(90) - FastArcSin(FastVecDot(&hero_flat, &view_flat) / length);
            if (DEG(80) <= angle) {
                cameras->blend.phase = CAM_BLEND_NONE;
                camera->transition_state = CAMERA_TRANSITION_CUT;
                return;
            }
        }
    }
    cameras2 = &gCameraLvl;
    cameras2->blend.next_kind = CAM_BLEND_LERP;
    camera->transition_state = CAMERA_TRANSITION_BLEND;
    cameras2->blend.lerp.pos_rate_cfg = BLEND_RATE;
    cameras2->blend.lerp.rot_rate_cfg = BLEND_RATE;
}
extern char *g_current_follow_cam; /* gCameraLvl.current */

/* ---- The pose camera: for scripts ---- */

/* Sets where the pose camera goes, whether or not it is the current one. */
void set_camera_position(char *position) {
    Camera *current = g_current_follow_cam;
    Camera *camera;
    if (current->id != CAMERA_ID_POSE)
        camera = (Camera *)find_camera_record_by_id(CAMERA_ID_POSE);
    else
        camera = current;
    qcopy(&((PoseCameraState *)camera->state_buf)->goal.pos, position);
}
/* Sets the Euler angles the pose camera turns to. */
void set_camera_rotation(char *rotation) {
    Camera *current = g_current_follow_cam;
    Camera *camera;
    if (current->id != CAMERA_ID_POSE)
        camera = (Camera *)find_camera_record_by_id(CAMERA_ID_POSE);
    else
        camera = current;
    qcopy(&((PoseCameraState *)camera->state_buf)->goal.rot, rotation);
}
LINKER_REMNANT("asm/overlays", func_L00_002EBF38);
extern Vec4 level_camera_pos_v2[2] __asm__("D_L00_00166EC0") NOT_SDA; /* gCameraLvl.pos and .rot */
u8 *find_camera_record_by_id_v(s32) __asm__("func_L00_001EB578");
void SwitchCamera_v(u8 *) __asm__("func_L00_001EB890");
void compute_spherical_offset_from_positions_v(void *, Vec4 *, Vec4 *) __asm__("func_L00_001ED9B0");
/* Switches to the pose camera at a position and rotation. mode is a PoseCameraMode, frames how long the move takes,
   and collide whether walls stop it. In orbit mode it moves there from the present view; else it is there at once.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002eaaa0. */
void pose_camera_start(Vec4 *position, Vec4 *rotation, s32 mode, s32 frames, s32 collide) {
    Camera *camera = (Camera *)find_camera_record_by_id_v(CAMERA_ID_POSE);
    Vec4 new_pos, new_rot, old_pos, old_rot;
    PoseCameraState *state;
    PoseCameraMove *move;
    PoseCameraGoal *goal;
    /* The view as it is now, before the switch moves it. */
    qcopy(&new_pos, position);
    qcopy(&new_rot, rotation);
    qcopy(&old_pos, &level_camera_pos_v2[0]);
    qcopy(&old_rot, &level_camera_pos_v2[1]);
    SwitchCamera_v((u8 *)camera);
    state = (PoseCameraState *)camera->state_buf;
    move = &state->move;
    goal = &state->goal;
    camera->priority = 7;
    camera->handoff_state = CAMERA_POSED;
    qcopy(&camera->pos, &new_pos);
    qcopy(&level_camera_pos_v2[0], &new_pos);
    qcopy(camera->type_data, &new_rot);
    qcopy(&goal->pos, &new_pos);
    qcopy(&state->goal.rot, &new_rot);
    move->collide = collide;
    camera->mode = mode;
    if (mode != POSE_CAMERA_EASE) {
        if (mode != POSE_CAMERA_ORBIT)
            return;
        /* An orbit starts from the old view, so the camera goes back there. */
        move->start_slope = 1.0f;
        move->end_slope = 0.0f;
        qcopy(&camera->pos, &old_pos);
        qcopy(camera->type_data, &old_rot);
        qcopy(&state->move.center, &hero_pos);
        compute_spherical_offset_from_positions_v(state->move.polar, &old_pos, &hero_pos);
    }
    move->frames = frames;
    state->move.frames_left = frames;
}

extern char hero_globals_base[];

/* How the next camera takes over after pose_camera_end. Any other number (the Hydrodisplacer gives 3) only lets go of
   the camera, which is a cut. */
enum PoseCameraEnd {
    POSE_END_BEHIND_HERO = 0, /* this one goes behind the hero, and the next starts there */
    POSE_END_FROM_HERE = 1,
    POSE_END_BLEND = 2,
    POSE_END_FROM_HERE_BLEND = 4
};

/* Lets go of the pose camera. */
void pose_camera_end(int how) {
    CameraSystem *cameras = (CameraSystem *)((char *)&gCameraLvl);
    Camera *camera = *(char **)&cameras->current;
    float up[4];
    float back[4];
    float hero_rows[16];
    release_current_camera();
    if (how == POSE_END_BEHIND_HERO) {
        /* 1 behind the hero and 1.2 up, which the next camera takes over at once. */
        char *position = (char *)camera + 48;
        char *hero_rotation = hero_motion_rotation_for_local_pivot;
        euler_to_matrix(hero_rows, hero_rotation);
        copy_matrix3x4(camera, hero_rows);
        vec_scale_to_length(back, hero_rows, -1.0f);
        vec_scale_to_length(up, hero_rows + 8, 1.2f);
        FastVecAdd(position, hero_rotation - 16, up); /* the hero's position is right before the rotation */
        FastVecAdd(position, position, back);
        cameras->current->snap = 1;
    } else if (how == POSE_END_BLEND) {
        cameras->blend.next_kind = CAM_BLEND_LERP;
        camera->transition_state = how; /* the same number as CAMERA_TRANSITION_BLEND */
        cameras->blend.lerp.pos_rate_cfg = BLEND_RATE;
        cameras->blend.lerp.rot_rate_cfg = BLEND_RATE;
    } else if (how == POSE_END_FROM_HERE) {
        camera->transition_state = CAMERA_TRANSITION_HANDOFF;
    } else if (how == POSE_END_FROM_HERE_BLEND) {
        cameras->blend.next_kind = CAM_BLEND_LERP;
        camera->transition_state = CAMERA_TRANSITION_HANDOFF_LERP;
        cameras->blend.lerp.pos_rate_cfg = BLEND_RATE;
        cameras->blend.lerp.rot_rate_cfg = BLEND_RATE;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_002EC208);

/* Starts the pose camera with both springs on. Its view is built from the angles it already holds. */
void initialize_camera_pose_springs(Camera *camera) {
    float rows[16];
    PoseCameraTurn *turn;
    PoseCameraState *state;
    ((PoseCameraState *)camera->state_buf)->unk_C0 = 4;
    turn = &((PoseCameraState *)camera->state_buf)->turn;
    turn->stiffness = 0.05f;
    turn->damping = 0.3f;
    turn->max_speed = 1.0f;
    turn->enabled = 1;
    clear_vector(turn->vel);
    state = (PoseCameraState *)camera->state_buf;
    state->pos_stiffness = 0.3f;
    state->pos_damping = 0.3f;
    state->pos_max_speed = 1.0f;
    state->pos_enabled = 1;
    clear_vector(state->pos_vel);
    euler_to_matrix(rows, camera->type_data);
    copy_matrix3x4(camera, rows);
    camera->transition_state = CAMERA_TRANSITION_NONE;
}

extern float Cam_InterpValues(void *, float, float, float, float, float);

extern char hero_globals_base[] __attribute__((section(".data")));
extern float camera_yaw;

/* The pose camera's view angles. */
#define POSE_ROT(cam) ((f32 *)(cam)->type_data)

/* One frame of the pose camera: moves it toward its goal in the way Camera.mode says, then rebuilds the view. */
void update_camera_pose_from_targets(void *camera_address) {
    Camera *camera = camera_address;
    float rows[16];
    PoseCameraState *state = (PoseCameraState *)camera->state_buf;
    PoseCameraTurn *turn = &state->turn;
    PoseCameraGoal *goal = &state->goal;
    PoseCameraMove *move = &state->move;
    int mode = camera->mode;
    if (mode == POSE_CAMERA_SNAP) {
        qcopy(&camera->pos, &goal->pos);
        qcopy(camera->type_data, &state->goal.rot);
    } else if (mode == POSE_CAMERA_EASE) {
        float share;
        fast_dec_timer(&move->frames_left);
        share = (float)(move->frames - state->move.frames_left) / IntToFloat(move->frames);
        interpolate_vector_xyz_cosine_eased(&camera->pos, &camera->pos, &goal->pos, share);
        interpolate_wrapped_rotations_cosine_eased(POSE_ROT(camera), POSE_ROT(camera), state->goal.rot.f, share);
    } else if (mode == POSE_CAMERA_ORBIT) {
        if (fast_dec_timer(&move->frames_left) != 0) {
            qcopy(&camera->pos, &goal->pos);
            qcopy(camera->type_data, &state->goal.rot);
        } else {
            float share, way, view_turn, long_way, zero;
            share = (float)(move->frames - state->move.frames_left) / IntToFloat(move->frames);
            compute_spherical_offset_from_positions(state->move.goal_polar, &goal->pos, (char *)&hero_pos);
            /* When the way round and the turn of the view disagree by more than 0.349 (20 degrees) each, go the long
               way round, so the view does not spin against the orbit. */
            way = FastSubRots(move->goal_polar[0], move->polar[0]);
            view_turn = FastSubRots(goal->rot.f[2], camera_yaw);
            if ((way > DEG(20) && view_turn < -DEG(20)) || (way < -DEG(20) && view_turn > DEG(20))) {
                long_way = move->goal_polar[0] - move->polar[0];
                zero = 0;
                if (long_way < zero && view_turn > zero) {
                    long_way = -long_way;
                } else if (long_way > zero && view_turn < zero) {
                    long_way = -long_way;
                }
                move->polar[0] += cosine_interpolate(0, long_way, share);
            } else {
                move->polar[0] = interpolate_wrapped_angle_cosine_eased(move->polar[0], move->goal_polar[0], share);
            }
            move->polar[2] =
                move->polar[2] + (move->goal_polar[2] - move->polar[2]) *
                                     cubic_hermite_scalar(move->start_slope, 0, 1.0f, move->end_slope, share);
            move->polar[1] = interpolate_wrapped_angle_cosine_eased(move->polar[1], move->goal_polar[1], share);
            interpolate_vector_xyz_cosine_eased(&move->center, &move->center, (char *)&hero_pos, share);
            compute_position_from_spherical_offset(&camera->pos, move->polar, &move->center);
            interpolate_wrapped_rotations_cosine_eased(POSE_ROT(camera), POSE_ROT(camera), goal->rot.f, share);
        }
    } else {
        if (state->pos_enabled == 1) {
            camera->pos.x = Cam_InterpValues(&state->pos_vel[0], camera->pos.x, goal->pos.f[0], state->pos_stiffness,
                                             state->pos_damping, state->pos_max_speed);
            camera->pos.y = Cam_InterpValues(&state->pos_vel[1], camera->pos.y, goal->pos.f[1], state->pos_stiffness,
                                             state->pos_damping, state->pos_max_speed);
            camera->pos.z = Cam_InterpValues(&state->pos_vel[2], camera->pos.z, goal->pos.f[2], state->pos_stiffness,
                                             state->pos_damping, state->pos_max_speed);
        }
        if (turn->enabled == 1) {
            POSE_ROT(camera)
            [0] = camera_smooth_angle(turn->vel, POSE_ROT(camera)[0], goal->rot.f[0], turn->stiffness, turn->damping,
                                      turn->max_speed);
            POSE_ROT(camera)
            [1] = camera_smooth_angle(&state->turn.vel[1], POSE_ROT(camera)[1], goal->rot.f[1], turn->stiffness,
                                      turn->damping, turn->max_speed);
            POSE_ROT(camera)
            [2] = camera_smooth_angle(&state->turn.vel[2], POSE_ROT(camera)[2], goal->rot.f[2], turn->stiffness,
                                      turn->damping, turn->max_speed);
        }
    }
    euler_to_matrix(rows, camera->type_data);
    copy_matrix3x4(camera, rows);
}
/* The pose camera's update hook: moves it, then stops it at walls if the script asked for that. */
void update_camera_pose_with_optional_collision(Camera *camera) {
    PoseCameraMove *move = &((PoseCameraState *)camera->state_buf)->move;
    update_camera_pose_from_targets(camera);
    if (move->collide != 0) {
        camera->hit_wall = 0;
        resolve_camera_movement_collisions(&camera->pos, 0.5f);
    }
}

/* ---- The orbit camera ---- */

/* An orbit camera slot: a Camera whose type_data holds the view angles and the five orbit values. */
typedef struct OrbitCamObj {
    u8 pad_00[48];
    f32 pos[4]; /* 0x30 */
    f32 rot[4]; /* 0x40: Euler angles of the view */
    f32 values[ORBIT_VALUES]; /* 0x50: indexed by ORBIT_YAW and so on */
    u8 pad_64[12];
    OrbitCameraState *state; /* 0x70 */
} OrbitCamObj;

/* Puts an orbit camera at its values at once and turns it to look back at the origin (half a turn from its yaw). */
void initialize_orbit_camera_pose(void *camera_address) {
    OrbitCamObj *camera = camera_address;
    float rows[16];
    OrbitCameraOrigin *origin = &camera->state->origin;
    compute_position_from_spherical_offset(camera->pos, camera->values, &origin->pos);
    camera->values[ORBIT_YAW] = FastAddRots(camera->values[ORBIT_YAW], origin->rot[2]);
    *(int *)&camera->rot[0] = 0;
    camera->rot[1] = FastAddRots(camera->values[ORBIT_PITCH], camera->values[ORBIT_VIEW_PITCH]);
    camera->rot[2] = FastAddRots(DEG(180), camera->values[ORBIT_YAW]);
    camera->rot[2] = FastAddRots(camera->rot[2], camera->values[ORBIT_VIEW_YAW]);
    *(int *)&camera->rot[3] = 0;
    euler_to_matrix(rows, camera->rot);
    copy_matrix3x4(camera, rows);
}

/* Puts an orbit camera at rest at the five values, around a place with a yaw. */
void initialize_orbit_camera_from_parameters(OrbitCamObj *camera, void *values, void *place, float yaw) {
    OrbitCameraState *state = camera->state;
    OrbitCameraOrigin *origin = &state->origin;
    qcopy(&origin->pos, place);
    qcopy(state->origin_goal, place);
    origin->rot[2] = yaw;
    copy_five_floats_with_rotation_offset(state->goal, values, yaw);
    copy_five_floats_with_rotation_offset(camera->values, values, 0.0f);
    zero_five_words(state->vel);
    clear_twelve_bytes(state->origin_vel);
    initialize_orbit_camera_pose(camera);
}
/* From Lombyte's project (GPL-3.0), FUN_L00_002eb3b0 (PR #66), adapted to PAL. */

/* Gives an orbit camera its default springs, with no speed limits, and puts it at its values. */
void initialize_orbit_camera_state(void *camera_address) {
    Camera *camera = (Camera *)camera_address;
    OrbitCameraState *state;
    ((OrbitCameraState *)camera->state_buf)->unk_F0 = 0;
    state = (OrbitCameraState *)camera->state_buf;
    state->origin_snap = 0;
    *(int *)&state->origin_max_speed = 0;
    *(int *)&state->roll = 0;
    state->origin_stiffness = 0.3f;
    state->origin_damping = 0.3f;
    state->damping[ORBIT_VIEW_PITCH] = 0.99f;
    state->damping[ORBIT_YAW] = 0.04f;
    state->damping[ORBIT_PITCH] = 0.04f;
    state->damping[ORBIT_DIST] = 0.04f;
    state->damping[ORBIT_VIEW_YAW] = 0.04f;
    state->stiffness[ORBIT_YAW] = 0.07f;
    state->stiffness[ORBIT_PITCH] = 1.0f;
    state->stiffness[ORBIT_DIST] = 0.07f;
    state->stiffness[ORBIT_VIEW_PITCH] = 1.0f;
    state->stiffness[ORBIT_VIEW_YAW] = 0.07f;
    zero_five_words(state->max_speed);
    zero_five_words(state->vel);
    clear_twelve_bytes(state->origin_vel);
    initialize_orbit_camera_pose(camera);
    camera->transition_state = CAMERA_TRANSITION_NONE;
}

/* One frame of an orbit camera: eases the five values and the origin to their goals, then rebuilds the view. */
void update_orbit_camera_pose(OrbitCamObj *camera_object) {
    OrbitCameraState *state = camera_object->state;
    f32 *origin = state->origin.pos.f;
    OrbitCamObj *obj = camera_object;
    f32 rows[16];
    f32 yaw_goal;
    yaw_goal = FastAddRots(origin[6], state->goal[ORBIT_YAW]); /* origin.rot[2] */
    obj->values[ORBIT_YAW] = camera_smooth_angle(state->vel, obj->values[ORBIT_YAW], yaw_goal, state->stiffness[0],
                                                 state->damping[0], state->max_speed[0]);
    obj->values[ORBIT_PITCH] = camera_smooth_angle(state->vel + 1, obj->values[ORBIT_PITCH], state->goal[ORBIT_PITCH],
                                                   state->stiffness[1], state->damping[1], state->max_speed[1]);
    obj->values[ORBIT_DIST] = Cam_InterpValues(state->vel + 2, obj->values[ORBIT_DIST], state->goal[ORBIT_DIST],
                                               state->stiffness[2], state->damping[2], state->max_speed[2]);
    obj->values[ORBIT_VIEW_PITCH] =
        camera_smooth_angle(state->vel + 3, obj->values[ORBIT_VIEW_PITCH], state->goal[ORBIT_VIEW_PITCH],
                            state->stiffness[3], state->damping[3], state->max_speed[3]);
    obj->values[ORBIT_VIEW_YAW] =
        camera_smooth_angle(state->vel + 4, obj->values[ORBIT_VIEW_YAW], state->goal[ORBIT_VIEW_YAW],
                            state->stiffness[4], state->damping[4], state->max_speed[4]);
    if (state->origin_snap == 0) {
        origin[0] = Cam_InterpValues(state->origin_vel, origin[0], state->origin_goal[0], state->origin_stiffness,
                                     state->origin_damping, state->origin_max_speed);
        origin[1] = Cam_InterpValues(state->origin_vel + 1, origin[1], state->origin_goal[1], state->origin_stiffness,
                                     state->origin_damping, state->origin_max_speed);
        origin[2] = Cam_InterpValues(state->origin_vel + 2, origin[2], state->origin_goal[2], state->origin_stiffness,
                                     state->origin_damping, state->origin_max_speed);
    } else {
        qcopy(origin, state->origin_goal);
    }
    compute_position_from_spherical_offset(obj->pos, obj->values, origin);
    obj->rot[0] = state->roll;
    obj->rot[1] = FastAddRots(obj->values[ORBIT_PITCH], obj->values[ORBIT_VIEW_PITCH]);
    /* Half a turn from the orbit's yaw, to look back at the origin. */
    obj->rot[2] = FastAddRots(DEG(180), obj->values[ORBIT_YAW]);
    obj->rot[2] = FastAddRots(obj->rot[2], obj->values[ORBIT_VIEW_YAW]);
    euler_to_matrix(rows, obj->rot);
    copy_matrix3x4(camera_object, rows);
}
extern float orbit_cam_target_offset_x;
extern char gCameraLvl_c[] __asm__("D_L00_00166D80") NOT_SDA;

/* The pvars of the moby an orbit camera circles, as far as the camera uses them. */
typedef struct OrbitTargetVars {
    u8 pad00[4];
    f32 dist_speed; /* 0x04: dies out by 3% a frame */
    u8 pad08[8];
    s32 phase; /* 0x10: -1 starts the orbit; above 0 the moby's own rotation steers the camera */
    u8 pad14[4];
    f32 roll_speed; /* 0x18: dies out by 3% a frame */
} OrbitTargetVars;

#define ORBIT_KEEP_AWAY 0.77f /* nearer than this, the camera moves back until 0.7 */
#define DIES_OUT 0.97f

/* Keeps an orbit camera on its target moby. Returns 1 when the target steers it or there is none, 0 while it turns
   freely.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002eb648. */
int update_orbit_camera_from_target_moby(OrbitCamObj *camera, Moby *moby) {
    QuadInt offset[1];
    QuadInt place[1];
    OrbitCameraState *state;
    float *start;
    OrbitTargetVars *vars;
    QuadInt *place_address;
    struct Hero *hero;
    CameraSystem *cameras;
    char *hero_place;
    char *eye;
    float angle, hero_distance, near;
    state = camera->state;
    start = state->start;
    if (!moby)
        goto steered;
    offset[0] = 0;
    ((float *)offset)[2] = 0.12f;
    ((float *)offset)[0] = orbit_cam_target_offset_x;
    vars = (OrbitTargetVars *)moby->pvars;
    transform_vector_by_basis(offset, offset, &moby->rot_row0);
    FastVecAdd(place, &moby->pos, offset);
    place_address = place;
    if (vars->phase == -1) {
        copy_five_floats_with_rotation_offset(start, camera->values, 0.0f);
        start[ORBIT_DIST] = 6.0f;
        start[ORBIT_PITCH] = start[ORBIT_VIEW_PITCH];
        start[ORBIT_VIEW_PITCH] = 0.0f;
        initialize_orbit_camera_from_parameters(camera, start, place, 0.0f);
    }
    if (vars->phase > 0)
        goto moby_steers;
    state->roll = FastAddRots(state->roll, vars->roll_speed);
    vars->roll_speed *= DIES_OUT;
    hero = (struct Hero *)g_hero;
    cameras = (CameraSystem *)gCameraLvl_c;
    hero_place = (char *)&hero->motion.pos;
    eye = (char *)&cameras->pos;
    angle = fast_atan2(cameras->pos.f[0] - hero->motion.pos.f[0], cameras->pos.f[1] - hero->motion.pos.f[1]);
    angle = FastDiffRots(angle, cameras->rot.f[2]);
    /* The nearer of the hero and what is in the hero's hand must not get into the view. */
    hero_distance = vec_distance_xy(hero_place, eye);
    if (hero_distance < vec_distance_xy(&hero->items[0].moby->pos, eye)) {
        near = vec_distance_xy(hero_place, eye);
    } else {
        near = vec_distance_xy(&hero->items[0].moby->pos, eye);
    }
    if (near < ORBIT_KEEP_AWAY) {
        /* Too close: move away from the hero, in or out depending on which side the camera looks to. */
        if (angle < DEG(90)) {
            state->goal[ORBIT_DIST] -= 0.7f - near;
            *(int *)&vars->dist_speed = 0;
        } else {
            state->goal[ORBIT_DIST] += 0.7f - near;
        }
    } else {
        state->goal[ORBIT_DIST] += vars->dist_speed;
        vars->dist_speed *= DIES_OUT;
    }
    qcopy(state->origin_goal, place_address);
    return 0;
moby_steers:
    state->roll = moby->rot.x * 0.5f;
    state->goal[ORBIT_VIEW_PITCH] += (moby->rot.y - state->goal[ORBIT_VIEW_PITCH]) * 0.05f;
    qcopy(state->origin_goal, place);
    qcopy(state->origin.rot, &moby->rot);
steered:
    return 1;
}
extern short camera_blend_phase[];
/* The five values of the camera around a moby, and its springs: half a turn, 15 degrees up, 0.01 away. */
extern char orbit_camera_initial_values[];
extern char orbit_camera_stiffness[];
extern char orbit_camera_damping[];

/* Cuts to the orbit camera around a moby, with no blend. Returns the camera. */
char *start_orbit_camera(char *moby) {
    OrbitCamObj *camera = find_camera_record_by_id(CAMERA_ID_NO_SHAKE);
    OrbitCameraState *state;
    char *goal;
    camera_blend_phase[0] = CAM_BLEND_NONE;
    SwitchCamera(camera);
    update_orbit_camera_from_target_moby(camera, moby);
    state = camera->state;
    qcopy(&state->origin.pos, state->origin_goal);
    goal = (char *)state->goal;
    copy_five_floats_with_rotation_offset(goal, orbit_camera_initial_values, 0.0f);
    copy_five_floats_with_rotation_offset(camera->values, goal, 0.0f);
    initialize_orbit_camera_state(camera);
    state->origin_snap = 1;
    copy_five_floats_with_rotation_offset(state->stiffness, orbit_camera_stiffness, 0.0f);
    copy_five_floats_with_rotation_offset(state->damping, orbit_camera_damping, 0.0f);
    zero_five_words(state->max_speed);
    return camera;
}

/* Lets go of a camera: with a blend when the hero is within 8 and 32 degrees of the view, with a cut otherwise. */
void select_camera_mode_by_hero_alignment_and_distance(Camera *camera) {
    struct Hero *hero = (struct Hero *)g_hero;
    CameraSystem *cameras = (CameraSystem *)((char *)&gCameraLvl);
    Moby *moby = hero->moby;
    float to_hero = fast_atan2(moby->pos.x - cameras->pos.f[0], moby->pos.y - cameras->pos.f[1]);
    float off_view = FastDiffRots(cameras->rot.f[2], to_hero);
    if (off_view < DEG(32) && fast_vec_dist(&hero->motion.pos, &cameras->pos) < 8.0f) {
        cameras->blend.next_kind = CAM_BLEND_LERP;
        camera->transition_state = CAMERA_TRANSITION_BLEND;
        cameras->blend.lerp.pos_rate_cfg = BLEND_RATE;
        cameras->blend.lerp.rot_rate_cfg = BLEND_RATE;
    } else {
        camera->transition_state = CAMERA_TRANSITION_CUT;
    }
    camera->handoff_state = CAMERA_NOT_HANDED_OFF;
}
#define DEFAULT_DISTANCE 4.639999866485596f /* as the camera behind the hero has */

/* Starts an orbit camera around a point 2 above the hero, 4.64 away. */
void initialize_orbit_camera_from_hero(void *camera_address) {
    OrbitCamObj *camera = camera_address;
    char *hero_motion = (char *)&((Hero *)g_hero)->motion;
    OrbitCameraState *state = camera->state;
    OrbitCameraOrigin *origin = &state->origin;
    OrbitCameraState *state2;
    qcopy(&origin->pos, hero_motion);
    origin->pos.f[2] += 2.0f;
    qcopy(state->origin.rot, hero_motion + 16); /* HeroMotion.rot */
    state2 = camera->state;
    qcopy(state2->origin_goal, &origin->pos);
    zero_five_words(state2->goal);
    state2->goal[ORBIT_DIST] = DEFAULT_DISTANCE;
    copy_five_floats_with_rotation_offset(camera->values, state2->goal, 0.0f);
    initialize_orbit_camera_state(camera);
}
extern int g_current_level_index MACRO_ADDR;

/* ---- The target camera (HERO_CAMERA_SWINGSHOT) ---- */

/* HERO_STATE_GRAPPLE_SWING or the state after it. */
#define HERO_SWINGS(state) ((unsigned)((state) - HERO_STATE_GRAPPLE_SWING) < 2)

/* Starts the target camera for what the hero swings from or is pulled to, with an orbit blend of 60 ticks. The fields
   named unk are set here and never read. */
void initialize_target_tracking_camera(void *camera_address) {
    Camera *camera = (Camera *)camera_address;
    struct Hero *hero;
    int level = g_current_level_index;
    int hero_state;
    TargetCameraFollow *follow = &((TargetCameraState *)camera->state_buf)->follow;
    float normal_height;
    TargetCameraState *state, *state2, *state3;
    float *turn, *yaw;
    Camera *previous;
    char *cameras, *cameras2;
    Hero *swinging;
    follow->use_hero_moby_yaw = 0;
    normal_height = 1.5f; /* not used */
    /* Oltanis looks higher while the hero swings. */
    if (level == LEVEL_OLTANIS && (swinging = (Hero *)g_hero, HERO_SWINGS(swinging->state.current)))
        follow->look_height = 2.0f;
    else
        follow->look_height = 1.5f;
    hero = (struct Hero *)g_hero;
    follow->unk_48 = DEG(12);
    follow->unk_58 = 0.001745329238474369f;
    follow->unk_5C = -0.004363323096185923f;
    *(int *)&follow->hero_moby = *(int *)&hero->moby;
    {
        float *distance = &((TargetCameraState *)camera->state_buf)->distance;
        distance[0] = DEFAULT_DISTANCE;
        distance[1] = 0.5f; /* unk_A4 */
        distance[4] = 2.0f; /* height */
        distance[5] = 0.05f; /* unk_B4 */
    }
    state2 = (TargetCameraState *)camera->state_buf;
    state2->unk_18 = 0;
    state2->unk_10 = 0.01f;
    state2->unk_14 = 0.3f;
    state2->unk_1E = scale_ticks(120);
    state2->unk_1C = 0;
    clear_vector(state2);
    state = (TargetCameraState *)camera->state_buf;
    turn = &state->view_turn;
    turn[1] = 0.02f; /* unk_34 */
    turn[2] = 0.2f; /* unk_38 */
    *(int *)&turn[3] = 0; /* unk_3C */
    *(int *)&state->view_turn = 0;
    state3 = (TargetCameraState *)camera->state_buf;
    yaw = &state3->yaw;
    *(int *)&yaw[1] = 0; /* yaw_vel */
    cameras2 = (char *)&gCameraLvl;
    /* It starts where the last camera was, so that it does not jump. */
    previous = ((CameraSystem *)cameras2)->previous;
    qcopy(&camera->pos, &previous->pos);
    qcopy(camera->basis, previous);
    qcopy(&camera->basis[1], &previous->basis[1]);
    qcopy(&camera->basis[2], &previous->basis[2]);
    qcopy(camera->type_data, (char *)camera);
    camera->transition_state = CAMERA_TRANSITION_NONE;
    hero_state = hero->state.current;
    if (HERO_SWINGS(hero_state)) {
        follow->dir.f[0] = FastCos(hero->swing_yaw);
        follow->dir.f[1] = FastSin(hero->swing_yaw);
        *(int *)&follow->dir.f[2] = 0;
        state3->yaw = hero->swing_yaw;
        ((int *)yaw)[2] = *(int *)&hero->swing_target_moby; /* target */
    } else {
        FastVecSub(&follow->dir, &((Moby *)hero->grapple_target)->pos, &camera->pos);
        *(int *)&follow->dir.f[2] = 0;
        *(int *)&follow->dir.f[3] = 0;
        vec_scale_to_length(&follow->dir, &follow->dir, 1.0f);
        state3->yaw = fast_atan2(follow->dir.f[0], follow->dir.f[1]);
        ((int *)yaw)[2] = *(int *)&hero->grapple_target; /* target */
    }
    cameras = (char *)&gCameraLvl;
    ((CameraSystem *)cameras)->blend.next_kind = CAM_BLEND_ORBIT_HERO;
    ((CameraSystem *)cameras)->blend.phase = CAM_BLEND_START;
    ((CameraSystem *)cameras)->blend.orbit.frames = scale_ticks(60);
}
extern Hero g_hero_h __asm__("D_0013F450");
extern CameraSystem gCameraLvl_h __asm__("D_L00_00166D80");
extern f32 g_frame_time MACRO_ADDR;
extern void ApproachValue_v(float, float, float *) __asm__("func_00214D28");

extern void vec_scale_to_length_f(float, void *, void *) __asm__("func_L00_001FF4B0");
extern void FastVecScale_f(float, void *, void *) __asm__("func_001F9C30");

extern unsigned short *level_moby_groups[];
extern char *moby_array_start MACRO_ADDR;
extern QuadInt level_coll_hit_point; /* level_coll_resolved_pos is right after it */
extern float pull_turn_stiffness SDATA(D_L00_00161EA8); /* stiffness of the turn while the hero is pulled */

#define SWING_TURN_STIFFNESS 0.00125f
#define SWING_TURN_DAMPING 0.175f

/* Places the target camera behind the hero, level. The distance and heights go with how low the hero hangs. It turns to
   the way the hero faces; on Oltanis, Umbris and Gaspar it turns to the next target of the same chain instead. When
   something is between the old place and the new one, it stops in front of that.
   Adapted from Lombyte's project (GPL-3.0) for
   PAL: src/overlays/shared/gameplay/camera/follow_camera_update.c, FUN_L00_002ebe70. */
void update_target_tracking_camera_position(Camera *cam) {
    TargetCameraState *state = (TargetCameraState *)cam->state_buf;
    TargetCameraFollow *follow = &state->follow;
    float *distance = &state->distance;
    float *angle = &state->yaw;
    float position[4] __attribute__((aligned(16)));
    float offset[4] __attribute__((aligned(16)));
    float direction[4] __attribute__((aligned(16)));
    float aim[4] __attribute__((aligned(16)));
    float target, rate, fraction, score, best, length;
    char *candidate, *chosen, *current_target;
    float *turn;
    QuadInt *collision_position;
    unsigned short *neighbours;
    int i;

    /* The lower the hero hangs below the target, the farther back and higher the camera. */
    if (g_hero_h.swing_target_moby != 0 && g_hero_h.state.current == HERO_STATE_GRAPPLE_SWING) {
        fraction = ((Moby *)g_hero_h.swing_target_moby)->pos.z - g_hero_h.motion.pos.f[2];
        if (fraction > g_hero_h.swing_rest_length)
            fraction = g_hero_h.swing_rest_length;
        else if (fraction < 0.0f)
            fraction = 0.0f;
        fraction /= g_hero_h.swing_rest_length;
        target = fraction + 3.65f;
        rate = fraction + fraction;
    } else {
        target = 4.64f;
        rate = 2.0f;
    }
    ApproachValue_v(target, g_frame_time * 8.0f, &((TargetCameraState *)gCameraLvl_h.current->state_buf)->distance);
    ApproachValue_v(rate, g_frame_time * 4.0f, &((TargetCameraState *)gCameraLvl_h.current->state_buf)->height);
    if (g_current_level_index == LEVEL_OLTANIS && g_hero_h.state.current == HERO_STATE_GRAPPLE_SWING)
        ApproachValue_v(rate + 0.25f, g_frame_time * 8.0f,
                        &((TargetCameraState *)gCameraLvl_h.current->state_buf)->follow.look_height);
    else
        ApproachValue_v(rate - 0.5f, g_frame_time * 8.0f,
                        &((TargetCameraState *)gCameraLvl_h.current->state_buf)->follow.look_height);

    if (g_hero_h.state.current == HERO_STATE_GRAPPLE_SWING) {
        if ((g_current_level_index != LEVEL_OLTANIS && g_current_level_index != LEVEL_UMBRIS &&
             g_current_level_index != LEVEL_GASPAR) ||
            (g_hero_h.swing_target_moby != 0 && ((Moby *)g_hero_h.swing_target_moby)->group == 255)) {
            *angle = camera_smooth_angle(angle + 1, *angle, g_hero_h.motion.rot.f[2], SWING_TURN_STIFFNESS,
                                         SWING_TURN_DAMPING, 0.0f);
        } else {
            chosen = 0;
            turn = angle + 1;
            best = 1000.0f;
            current_target = (char *)g_hero_h.swing_target_moby;
            /* FAKEMATCH: a dead compare with 10.0f loads that constant early, which fixes the
             * register order of the loop constants and of turn (179 bytes; 28 when turn is set before chosen). */
            if (target == 10.0f) {
            }
            /* The targets of one chain share a group: turn toward the next one the hero faces, the near ones and those
               straight ahead first. */
            neighbours = level_moby_groups[*(unsigned char *)(current_target + 33)];
            if (neighbours != 0) {
                do {
                    candidate = moby_array_start + (*neighbours & 0x7fff) * 256;
                    if (candidate != current_target &&
                        (((Moby *)candidate)->oclass == MOBY_CLASS_SWINGSHOT_SWINGING_VERSATARGET ||
                         ((Moby *)candidate)->oclass == MOBY_CLASS_SWINGSHOT_VERSATARGET)) {
                        FastVecSub(offset, &((Moby *)candidate)->pos, &((Moby *)current_target)->pos);
                        vec_scale_to_length_f(1.0f, direction, offset);
                        aim[0] = FastCos(g_hero_h.motion.rot.f[2]);
                        aim[1] = FastSin(g_hero_h.motion.rot.f[2]);
                        aim[2] = 0.0f;
                        score = FastVecDot(direction, aim);
                        if (score > 0.0f) {
                            target = FastVecLength(offset) - score * 10.0f;
                            if (target < best) {
                                chosen = candidate;
                                best = target;
                            }
                        }
                    }
                } while ((short)*neighbours++ >= 0);
            }
            if (chosen != 0) {
                FastVecSub(offset, &((Moby *)chosen)->pos, &((Moby *)current_target)->pos);
                *angle = camera_smooth_angle(turn, *angle, fast_atan2(offset[0], offset[1]), SWING_TURN_STIFFNESS,
                                             SWING_TURN_DAMPING, 0.0f);
            } else if (follow->use_hero_moby_yaw == 1)
                *angle = camera_smooth_angle(turn, *angle, follow->hero_moby->rot.z, SWING_TURN_STIFFNESS,
                                             SWING_TURN_DAMPING, 0.0f);
            else
                *angle = camera_smooth_angle(turn, *angle, g_hero_h.motion.rot.f[2], SWING_TURN_STIFFNESS,
                                             SWING_TURN_DAMPING, 0.0f);
        }
    } else if (g_hero_h.state.current == HERO_STATE_GRAPPLE_PULL) {
        if (follow->use_hero_moby_yaw == 1)
            *angle = camera_smooth_angle(angle + 1, *angle, follow->hero_moby->rot.z, pull_turn_stiffness,
                                         SWING_TURN_DAMPING, 0.0f);
        else
            *angle = camera_smooth_angle(angle + 1, *angle, g_hero_h.motion.rot.f[2], pull_turn_stiffness,
                                         SWING_TURN_DAMPING, 0.0f);
    }
    follow->dir.f[0] = FastCos(*angle);
    follow->dir.f[1] = FastSin(*angle);
    *(int *)&follow->dir.f[2] = 0;
    follow->dir.f[3] = follow->dir.f[2];
    vec_scale_to_length_f(-*distance, position, &follow->dir);
    position[2] += distance[4]; /* height */
    FastVecAdd(position, position, &g_hero_h.motion.pos);
    /* Something is in the way: stop 0.5 short of it, then push the eye out of any wall, five times at most. */
    if (coll_line(&cam->pos, position, COLL_NO_SHAPES | COLL_BOTH_SIDES, 0, 0) != 0) {
        FastVecSub(offset, &level_coll_hit_point, &cam->pos);
        collision_position = &level_coll_hit_point;
        length = FastVecLength(offset);
        if (length > 0.5f) {
            FastVecScale_f((length - 0.5f) / length, offset, offset);
            FastVecAdd(position, &cam->pos, offset);
            for (i = 0; i < 5; i++) {
                if (coll_sphere(0.75f, position, 0, 0) != 0)
                    qcopy(position, collision_position + 1);
                else
                    break;
            }
        }
        qcopy(&cam->pos, position);
        FastVecSub(offset, &g_hero_h.motion.pos, &cam->pos);
        *angle = fast_atan2(offset[0], offset[1]);
        *(int *)(angle + 1) = 0;
    } else
        qcopy(&cam->pos, position);
}

extern char camera_view_up_axis[] NOT_SDA;
/* Turns the view toward a point above the hero. While the hero is pulled in, the share of the turn that it makes grows
   to all of it in about a second. Otherwise a spring makes it. */
void turn_camera_view_toward_hero(Camera *camera) {
    TargetCameraState *state = (TargetCameraState *)camera->state_buf;
    TargetCameraFollow *follow = &state->follow;
    char *hero_place = (char *)&hero_pos;
    float look_at[4];
    float to_look[4];
    float axis[4];
    float turn;
    float angle;
    float *view_turn = &state->view_turn;
    qcopy(look_at, hero_place);
    look_at[2] += follow->look_height;
    FastVecSub(to_look, look_at, &camera->pos);
    vec_scale_to_length(to_look, to_look, 1.0f);
    angle = DEG(90) - FastArcSin(FastVecDot(to_look, camera->basis));
    /* KEPT: hero_place + 0x2004 is g_hero.state.current, read from the position pointer as retail does. */
    if (*(int *)(hero_place + 8196) == HERO_STATE_GRAPPLE_PULL) {
        *view_turn = *view_turn + 0.017f;
        if (*view_turn > 1.0f)
            *view_turn = 1.0f;
        turn = angle * *view_turn;
    } else {
        turn = camera_smooth_angle(view_turn, 0.0f, angle, 0.02f, 0.175f, 0.0f);
    }
    FastVecCross(axis, to_look, camera->type_data);
    rotate_vector_around_axis(camera->basis, camera->type_data, axis, turn);
    vec_scale_to_length(camera->type_data, camera, 1.0f);
    qcopy(camera->basis, camera->type_data);
    FastVecCross(&camera->basis[1], camera, camera_view_up_axis);
    vec_scale_to_length(&camera->basis[1], &camera->basis[1], 1.0f);
    FastVecCross(&camera->basis[2], &camera->basis[1], camera);
}
/* Two stripped store-word slots; InitCamera_7 begins at +0x10 and is
 * an independent placement of the existing return-zero noop_callback_l. */
LINKER_REMNANT("asm/overlays", func_L00_002EDB58);
extern char gCameraLvl_c[] __asm__("D_L00_00166D80");
extern Hero g_hero_v __asm__("D_0013F450");

/* Calls the two functions above. KEPT: its symbol has the name of another small function with the same code. */
#define place_and_turn_target_camera RefreshPointLight

/* The target camera's update hook. While the hero swings or is pulled (HERO_STATE_GRAPPLE_SHOOT and the two states
   after it), it starts over when the target is another one. */
void update_target_tracking_camera(char *camera_address) {
    Hero *hero_now = &g_hero_v;
    Camera *camera = (Camera *)camera_address;
    float *state_yaw = &((TargetCameraState *)camera->state_buf)->yaw;
    int hero_state = hero_now->state.current;
    char *camera_position;
    int old_target, new_target;
    if (hero_state == HERO_STATE_GRAPPLE_SWING) {
        camera_position = (char *)&camera->pos;
        old_target = ((int *)state_yaw)[2]; /* target */
        new_target = (int)((void *)hero_now->swing_target_moby);
    } else {
        camera_position = (char *)&camera->pos;
        if ((unsigned)(hero_state - HERO_STATE_GRAPPLE_SHOOT) >= 3)
            goto done;
        old_target = ((int *)state_yaw)[2]; /* target */
        new_target = (int)((void *)hero_now->grapple_target);
    }
    /* A new target: start over, with this view as the one to blend from. */
    if (old_target != new_target) {
        CameraSystem *cameras = (CameraSystem *)gCameraLvl_c;
        Camera *previous = cameras->previous;
        qcopy(&previous->pos, camera_position);
        qcopy(previous, camera_address);
        qcopy(&previous->basis[1], &camera->basis[1]);
        qcopy(&previous->basis[2], &camera->basis[2]);
        initialize_target_tracking_camera(camera_address);
        cameras->blend.orbit.frames = scale_ticks(45);
    }
done:
    place_and_turn_target_camera((int)camera_address);
    resolve_camera_movement_collisions(camera_position, 0.5f);
    ((TargetCameraState *)camera->state_buf)->follow.use_hero_moby_yaw = 0;
}
/* Hands the view to the next camera once the hero no longer asks for this one. A falling hero keeps it. */
void hand_off_target_camera(Camera *camera) {
    struct Hero *hero = (struct Hero *)g_hero;
    if (hero->camera_id != camera->id && hero->state.current != HERO_STATE_FALL) {
        camera->handoff_state = CAMERA_NOT_HANDED_OFF;
        camera->transition_state = CAMERA_TRANSITION_HANDOFF;
    }
}

/* ---- Cameras that belong to a volume of the level ---- */

/* The volumes of one volume camera: it is active while the hero is inside any of them. Below 0 is none. */
typedef struct VolumeCameraVolumes {
    s32 sphere; /* 0x08 */
    s32 clip_volume; /* 0x0C */
    s32 cylinder; /* 0x10 */
} VolumeCameraVolumes;

/* How a swing camera behaves (SwingCameraParams.type). Only what the code here shows; any other number turns once. Of
   the four that repeat, 1, 7 and 9 stop when the turn is done or the player moves the camera, and start again after a
   while; 10 goes on turning. */
enum SwingCameraType {
    SWING_CAMERA_REPEATS = 1, /* not in the air */
    SWING_CAMERA_ZIPLINE = 2, /* only on a zipline; lasts until its end. The stick is locked */
    SWING_CAMERA_INSTANT = 3, /* turns at full speed at once */
    SWING_CAMERA_RAIL = 4, /* lasts while the hero asks for HERO_CAMERA_RAIL. The stick is locked */
    SWING_CAMERA_CUT = 5, /* puts the follow camera in place at once */
    SWING_CAMERA_NOT_NEAR_MOBY = 6, /* only while FollowCameraControl.mode is 0 */
    SWING_CAMERA_REPEATS_7 = 7, /* as 1, also in the air */
    SWING_CAMERA_NEAR_MOBY = 8, /* only while that is not 0 */
    SWING_CAMERA_REPEATS_9 = 9, /* as 7, but the side spring stays, and without a distance the camera may pull back */
    SWING_CAMERA_LOCKED = 10, /* as 1, and the stick is locked */
    SWING_CAMERA_GIANT_CLANK = 11 /* only for Giant Clank. The stick is locked */
};
#define SWING_TICKS 200 /* until the turn is at its full speed; then the time is over */
#define SWING_AGAIN_TICKS 400 /* when one that repeats starts again */
#define SWING_SPRING_TICKS 120 /* how long the side spring takes to its new values */

/* The level's parameters of a swing camera. Angles are in degrees. */
typedef struct {
    f32 swing; /* 0x00: the full speed of the turn, in degrees a frame */
    u8 pad04[4];
    VolumeCameraVolumes volumes; /* 0x08 */
    s32 path; /* 0x14: a closed path the hero has to be inside of; below 0 is none */
    u8 pad18[8];
    f32 max_angle; /* 0x20: with a bigger angle than this left it does not turn; 0 is no limit */
    f32 distance; /* 0x24: 0 keeps the follow camera's own, as for the next two */
    f32 height; /* 0x28 */
    union {
        s16 s;
        u16 u;
    } type; /* 0x2C: enum SwingCameraType */
    s16 timer; /* 0x2E: frames it has been active */
    f32 look_height; /* 0x30 */
    s16 keep_orbit_clamp; /* 0x34 */
    s16 check_yaw; /* 0x36: nonzero ends it when the view is 80 degrees or more off */
    f32 lateral_stiffness; /* 0x38 */
    f32 lateral_damping; /* 0x3C */
    f32 start_lateral_stiffness; /* 0x40: what the follow camera had before */
    f32 start_lateral_damping; /* 0x44 */
    s16 l_buttons_end; /* 0x48: 1 makes it run once only; nonzero lets L1 or L2 end SWING_CAMERA_CUT */
    s16 done; /* 0x4A: it has run and ended */
    s32 clip_volume2; /* 0x4C */
    f32 view_pitch; /* 0x50: for FollowCameraTurn.auto_pitch, 0 leaves it */
    s16 lock_pitch; /* 0x54: takes the pitch away from the stick */
    s16 lock_yaw; /* 0x56: the same for the yaw */
} SwingCameraParams;

/* The level's parameters of an aim camera. It starts at its own place, and then keeps that distance and height from the
   hero. */
typedef struct {
    u8 pad00[8];
    VolumeCameraVolumes volumes; /* 0x08 */
    u8 pad14[12];
    s32 timer; /* 0x20: frames it has been active */
    s16 keep_orbit_clamp; /* 0x24 */
    s16 done; /* 0x26: the hero was outside its volumes, or L1 or L2 ended it. Nothing known clears it */
    f32 view_pitch; /* 0x28: for FollowCameraTurn.auto_pitch, in degrees; 0 leaves it */
    f32 angle; /* 0x2C: pitch, in radians */
    u8 pad30[4];
    s32 need_still; /* 0x34: nonzero waits until the follow camera has stopped */
    f32 distance; /* 0x38: worked out from its place when it starts, as are the next two */
    f32 height; /* 0x3C */
    f32 look_height; /* 0x40 */
    s16 not_as_clank; /* 0x44: nonzero: not while the player is Clank */
    s16 only_as_clank; /* 0x46: nonzero: only then */
} AimCameraParams;

/* A row of the level's camera table (CameraDef), with the fields a volume camera uses. */
typedef struct {
    f32 pos[3]; /* 0x00 */
    u8 pad0C[12];
    f32 yaw; /* 0x18 */
    void *params; /* 0x1C */
} VolumeCameraDef;

extern u8 *g_current_follow_cam_r2[] __asm__("D_L00_00166F00");
extern u8 *camera_descriptors_r2 __asm__("D_L00_0015F050") MACRO_ADDR;
extern u8 *level_paths[];
extern s32 hero_requested_camera_mode[];

/* Whether the hero is where a swing camera works. Only the camera behind the hero can be swung.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002ec7e8. */
s32 volume_camera_swing_active(Camera *cam) {
    SwingCameraParams *params;
    s32 always = 0; /* it runs on a zipline or a rail, and lasts until that ends */
    u16 type;

    params = ((VolumeCameraDef *)&camera_descriptors_r2[cam->def_index * sizeof(VolumeCameraDef)])->params;
    if (((Camera *)g_current_follow_cam_r2[0])->id != CAMERA_ID_BEHIND_HERO) {
        return 0;
    }
    type = params->type.u;
    if (params->type.s == SWING_CAMERA_ZIPLINE && hero_control_mode[0] == HERO_MODE_ZIPLINE && params->timer > 0) {
        always = 1;
    } else if ((s16)type == SWING_CAMERA_RAIL && hero_requested_camera_mode[0] == HERO_CAMERA_RAIL) {
        always = 0 < params->timer;
    }
    if (params->volumes.clip_volume >= 0 && (always || is_point_in_cuboid(&hero_pos[0], params->volumes.clip_volume)))
        return 1;
    if (params->clip_volume2 >= 0 && (always || is_point_in_cuboid(&hero_pos[0], params->clip_volume2)))
        return 1;
    if (params->volumes.cylinder >= 0 && (always || is_point_in_cylinder(&hero_pos[0], params->volumes.cylinder)))
        return 1;
    if (params->volumes.sphere >= 0 && (always || is_point_in_sphere(&hero_pos[0], params->volumes.sphere)))
        return 1;
    if (params->path >= 0 &&
        (always || point_in_path_xy(&hero_pos[0], level_paths[params->path] + 16, *(s32 *)level_paths[params->path])))
        return 1;
    return 0;
}
typedef float CameraVec[4] __attribute__((aligned(16)));

/* The follow camera, which is the current camera here, and its state. */
#define CURRENT ((Camera *)g_current_follow_cam)
#define FOLLOW_CAM_STATE(camera) ((FollowCameraState *)(camera)->state_buf)

extern char *camera_descriptors MACRO_ADDR;
extern float camera_yaw MACRO_ADDR; /* gCameraLvl.rot.f[2] */
extern float camera_hero_side_dist; /* gCameraLvl.follow.side_dist: how far the hero moved, across up */

#define pad_held_r ((s32 *)(&pad_held))
#define THIS_DEF(camera) (((VolumeCameraDef *)camera_descriptors)[(camera)->def_index])
#define TYPE_IS(number) (params->type.s == (number))

extern void follow_camera_set_distance_v(s32, f32, f32) __asm__("func_L00_002E9900");

/* One frame of a swing camera: while the hero is in its volume, turns the follow camera to the angle, distance and
   height the level gives, and lets go of it after that. */
void volume_camera_swing(char *arg) {
    Camera *cam = (Camera *)arg;
    CameraVec dir;
    SwingCameraParams *params;
    Camera *follow_camera;
    Vec4f *pos;
    FollowCameraState *state0;
    FollowCameraState *state;
    FollowCameraTarget *target;
    FollowCameraOrbit *orbit;
    FollowCameraCollision *collision;
    FollowCameraView *view;
    s32 at_end;
    f32 total;
    f32 swing;
    f32 share;

    params = THIS_DEF(cam).params;
    if (TYPE_IS(SWING_CAMERA_NEAR_MOBY) && FOLLOW_CAM_STATE(CURRENT)->control.mode == FOLLOW_CONTROL_NONE) {
        return;
    }
    if (TYPE_IS(SWING_CAMERA_NOT_NEAR_MOBY) && FOLLOW_CAM_STATE(CURRENT)->control.mode != FOLLOW_CONTROL_NONE) {
        return;
    }
    if (volume_camera_swing_active((void *)cam) == 0) {
        goto stop;
    }
    if (try_select_follow_camera_volume(cam) <= 0) {
        if (params->timer != 0) {
            params->done = 1;
        }
        params->timer = 0;
        return;
    }
    if (params->check_yaw != 0 && FastDiffRots(THIS_DEF(cam).yaw, camera_yaw) >= DEG(80)) {
        goto stop;
    }
    if (params->l_buttons_end != 0 && TYPE_IS(SWING_CAMERA_CUT) && (pad_held_r[0] & (PAD_L2 | PAD_L1))) {
    stop:
        if (params->timer != 0) {
            params->done = 1;
        }
        params->timer = 0;
        clear_follow_camera_volume_if_current(cam);
        return;
    }
    /* First frame: remember the follow camera's spring, to ease from it. */
    if (params->timer == 0) {
        CameraSystem *cameras = (CameraSystem *)((u8 *)&gCameraLvl);
        params->start_lateral_stiffness = FOLLOW_CAM_STATE(*(Camera **)&cameras->current)->target.side_stiffness;
        params->start_lateral_damping = FOLLOW_CAM_STATE(*(Camera **)&cameras->current)->target.side_damping;
    }
    /* KEPT: type and timer are tested as one word, so this is SWING_CAMERA_CUT on its first frame. */
    if (*(s32 *)&params->type == SWING_CAMERA_CUT) {
        *(s32 *)&params->swing = 0;
        follow_camera = CURRENT;
        state0 = FOLLOW_CAM_STATE(follow_camera);
        target = &state0->target;
        orbit = &state0->orbit;
        collision = &state0->collision;
        state = state0;
        view = &state->view;
        vec_scale_to_length(&orbit->offset, &orbit->offset, params->distance);
        orbit->distance = params->distance;
        orbit->height = params->height;
        target->look_height = params->look_height;
        qcopy(&state->orbit.eased_offset, &orbit->offset);
        FastVecScale(dir, (VIA_BASE(hero_gravity_dir)), -orbit->height);
        pos = &follow_camera->pos;
        FastVecAdd(&state->target.origin, (VIA_BASE(hero_pos)), dir);
        FastVecAdd(pos, &state->target.origin, &orbit->offset);
        FastVecScale(dir, (VIA_BASE(hero_gravity_dir)), -target->look_height);
        FastVecAdd(&state->target.look, (VIA_BASE(hero_pos)), dir);
        qcopy(&state->target.eased_look, &state->target.look);
        qcopy(&target->pos, (VIA_BASE(hero_pos)));
        qcopy(&state->target.eased, &target->pos);
        qcopy(&state->eye, pos);
        qcopy(&state->collision.eye, pos);
        collision->pull_in = orbit->distance - FastVecLength(&orbit->offset);
        *(s32 *)&view->tilt = 0;
        view->look_height = target->look_height;
        {
            f32 zero = view->tilt;
            f32 distance = orbit->height;
            view->height = distance;
            view->tilt_vel = zero;
            view->height_vel = zero;
            view->look_height_vel = zero;
        }
    }
    /* The types differ in what happens after that, and in what cuts it short. */
    at_end = 0;
    total = IntToFloat(scale_ticks(SWING_TICKS));
    params->timer++;
    if (TYPE_IS(SWING_CAMERA_LOCKED)) {
        follow_camera_lock_stick();
        FOLLOW_CAM_STATE(CURRENT)->control.mode = FOLLOW_CONTROL_LOCKED;
    }
    if (TYPE_IS(SWING_CAMERA_GIANT_CLANK)) {
        follow_camera_lock_stick();
        FOLLOW_CAM_STATE(CURRENT)->control.mode = FOLLOW_CONTROL_GIANT_CLANK;
    }
    if (TYPE_IS(SWING_CAMERA_ZIPLINE) || TYPE_IS(SWING_CAMERA_RAIL)) {
        {
            FollowCameraTurn *turn = &FOLLOW_CAM_STATE(CURRENT)->turn;
            turn->flags |= FOLLOW_CAMERA_LOCK_YAW | FOLLOW_CAMERA_LOCK_PITCH;
        }
        if (params->timer > scale_ticks(SWING_TICKS)) {
            at_end = 1;
            params->timer = scale_ticks(SWING_TICKS);
        }
        follow_camera_no_pull_back();
    } else if (TYPE_IS(SWING_CAMERA_REPEATS) || TYPE_IS(SWING_CAMERA_REPEATS_7) || TYPE_IS(SWING_CAMERA_LOCKED) ||
               TYPE_IS(SWING_CAMERA_REPEATS_9)) {
        /* The player moves the camera: skip to the end, and wait. The wait only goes on while the hero stands still. */
        PadState *pad = &g_controller_state;
        if (pad->analog[0] != 0.0f || pad->analog[1] != 0.0f) {
            params->timer = scale_ticks(SWING_TICKS);
        }
        if (params->timer >= scale_ticks(SWING_TICKS)) {
            at_end = 1;
            if (camera_hero_side_dist > 0.0f) {
                params->timer = scale_ticks(SWING_TICKS);
            }
        }
        if (params->timer >= scale_ticks(SWING_AGAIN_TICKS)) {
            at_end = 0;
            params->timer = 1;
        }
    } else if (TYPE_IS(SWING_CAMERA_INSTANT)) {
        total = IntToFloat(scale_ticks(1));
        if (params->timer > scale_ticks(1)) {
            at_end = 1;
            params->timer = scale_ticks(1);
        }
    } else {
        if (params->timer > scale_ticks(SWING_TICKS)) {
            at_end = 1;
            params->timer = scale_ticks(SWING_TICKS);
        }
    }
    dir[0] = FastCos(THIS_DEF(cam).yaw);
    dir[1] = FastSin(THIS_DEF(cam).yaw);
    *(s32 *)&dir[2] = 0;
    swing = params->swing * DEG_TO_RAD * (params->timer / total);
    if ((!TYPE_IS(SWING_CAMERA_REPEATS) && !TYPE_IS(SWING_CAMERA_REPEATS_7) && !TYPE_IS(SWING_CAMERA_REPEATS_9)) ||
        at_end == 0) {
        set_follow_camera_angle_blend_from_direction(dir, swing, params->max_angle * DEG_TO_RAD);
    }
    if (params->distance != 0.0f) {
        if (TYPE_IS(SWING_CAMERA_NOT_NEAR_MOBY) || TYPE_IS(SWING_CAMERA_NEAR_MOBY)) {
            follow_camera_set_distance_v(0, params->distance, 0.002f);
            follow_camera_set_pull_back_distance(params->distance + 1.36f);
        } else {
            follow_camera_set_distance_v(0, params->distance, 0.003f);
            follow_camera_no_pull_back();
        }
    }
    if (params->height != 0.0f) {
        if (TYPE_IS(SWING_CAMERA_NOT_NEAR_MOBY) || TYPE_IS(SWING_CAMERA_NEAR_MOBY)) {
            follow_camera_set_height(params->height, 0.002f);
        } else {
            follow_camera_set_height(params->height, 0.003f);
        }
    }
    if (params->look_height != 0.0f) {
        if (TYPE_IS(SWING_CAMERA_NOT_NEAR_MOBY) || TYPE_IS(SWING_CAMERA_NEAR_MOBY)) {
            follow_camera_set_look_height(0, params->look_height, 0.002f);
        } else {
            follow_camera_set_look_height(0, params->look_height, 0.005f);
        }
    }
    if (params->view_pitch != 0.0f) {
        follow_camera_set_auto_pitch(params->view_pitch * DEG_TO_RAD);
    }
    if (params->lock_pitch != 0) {
        {
            FollowCameraTurn *turn = &FOLLOW_CAM_STATE(CURRENT)->turn;
            turn->flags |= FOLLOW_CAMERA_LOCK_PITCH;
        }
    }
    if (params->lock_yaw != 0) {
        {
            FollowCameraTurn *turn = &FOLLOW_CAM_STATE(CURRENT)->turn;
            turn->flags |= FOLLOW_CAMERA_LOCK_YAW;
        }
    }
    if (params->keep_orbit_clamp == 0) {
        follow_camera_set_keep_orbit(0);
    }
    /* The side spring eases to its new values over 120 ticks. */
    if (params->lateral_stiffness != 0.0f || params->lateral_damping != 0.0f) {
        if (params->timer >= scale_ticks(SWING_SPRING_TICKS)) {
            follow_camera_set_lateral_spring(params->lateral_stiffness, params->lateral_damping);
        } else {
            share = params->timer / IntToFloat(scale_ticks(SWING_SPRING_TICKS));
            follow_camera_set_lateral_spring(
                params->start_lateral_stiffness + (params->lateral_stiffness - params->start_lateral_stiffness) * share,
                params->start_lateral_damping + (params->lateral_damping - params->start_lateral_damping) * share);
        }
    }
    if (TYPE_IS(SWING_CAMERA_REPEATS) || TYPE_IS(SWING_CAMERA_REPEATS_7) || TYPE_IS(SWING_CAMERA_LOCKED)) {
        follow_camera_no_pull_back();
        follow_camera_start_slide();
        follow_camera_set_up_spring(0.01f, 0.2f);
    }
}
/* A swing camera's check hook. It always answers 0: it never becomes current, it only steers the follow camera. */
int volume_camera_swing_check(char *camera) {
    Camera *cam = (Camera *)camera;
    SwingCameraParams *params = THIS_DEF(cam).params;
    short type;
    if (params->l_buttons_end == 1 && params->done != 0)
        return 0;
    if (TYPE_IS(SWING_CAMERA_GIANT_CLANK) && hero_vehicle_mode != HERO_AS_GIANT_CLANK)
        return 0;
    type = params->type.u;
    if (type == SWING_CAMERA_REPEATS || type == SWING_CAMERA_LOCKED) {
        /* These do not start in the air, except on Oltanis while the hero hangs from a ledge. */
        if (params->timer == 0) {
            struct Hero *hero_now = (struct Hero *)g_hero;
            if (hero_now->frames_off_ground.s != 0) {
                if (*(int *)&g_current_level_index != LEVEL_OLTANIS)
                    return 0;
                if (hero_now->camera_id != HERO_CAMERA_LEDGE)
                    return 0;
            }
        }
    }
    if ((short)params->type.u == SWING_CAMERA_ZIPLINE && *(int *)(&hero_control_mode) != HERO_MODE_ZIPLINE) {
        params->timer = 0;
    } else {
        volume_camera_swing(camera);
    }
    return 0;
}

/* g_hero.vehicle_mode, read from the hero globals as retail does. */
#define HERO_GLOBALS_VEHICLE_MODE (((u8 *)hero_globals_base)[0x2EC1])

/* Whether the hero is where aim camera arg works. Outside all its volumes it is marked as done. */
int volume_camera_aim_active(void *camera) {
    Camera *cam = camera;
    Camera *follow_camera = CURRENT;
    AimCameraParams *params = THIS_DEF(cam).params;
    FollowCameraState *state = follow_camera->state_buf;
    FollowCameraOrbit *orbit = &state->orbit;
    FollowCameraTurn *turn = &state->turn;
    if (follow_camera->id != CAMERA_ID_BEHIND_HERO)
        return 0;
    if (params->only_as_clank != 0 && HERO_GLOBALS_VEHICLE_MODE != HERO_AS_CLANK)
        return 0;
    if (params->not_as_clank != 0 && HERO_GLOBALS_VEHICLE_MODE == HERO_AS_CLANK)
        return 0;
    if (params->need_still != 0) {
        float still = 0.01f;
        if (absolute_float(orbit->yaw_step) > still)
            return 0;
        if (absolute_float(turn->pitch) > still)
            return 0;
    }
    if (params->volumes.clip_volume >= 0) {
        if (is_point_in_cuboid((char *)&hero_pos, params->volumes.clip_volume) != 0)
            return 1;
    }
    if (params->volumes.cylinder >= 0) {
        if (is_point_in_cylinder((char *)&hero_pos, params->volumes.cylinder) != 0)
            return 1;
    }
    if (params->volumes.sphere >= 0) {
        if (is_point_in_sphere((float *)(&hero_pos), params->volumes.sphere) != 0)
            return 1;
    }
    params->done = 1;
    return 0;
}
/* One frame of an aim camera, for a hero in its volume. In the first two frames it puts the follow camera at this
   camera's place; after that it asks for the same distance and height, so the view moves along with the hero. L1 or L2
   ends it. */
void volume_camera_aim(void *camera) {
    Camera *cam = camera;
    CameraVec pos;
    CameraVec to_pos;
    CameraVec gravity_offset;
    CameraVec level;
    AimCameraParams *params;
    Camera *follow_camera;
    Vec4f *follow_pos;
    FollowCameraState *state0;
    FollowCameraState *state;
    FollowCameraTarget *target;
    FollowCameraOrbit *orbit;
    FollowCameraCollision *collision;
    FollowCameraView *view;
    f32 up;
    f32 angle;

    params = THIS_DEF(cam).params;
    if (volume_camera_aim_active(cam)) {
        if (try_select_follow_camera_volume(cam) <= 0) {
            if (params->timer) {
                params->done = 1;
            }
            params->timer = 0;
            return;
        }
        if (!(pad_held & (PAD_L2 | PAD_L1))) {
            goto run;
        }
    }
    if (params->timer) {
        params->done = 1;
    }
    params->timer = 0;
    clear_follow_camera_volume_if_current(cam);
    return;
run:
    /* At the start, work out the distance and heights that put the follow camera exactly at this camera's place. */
    if (params->timer < 2) {
        {
            pos[0] = THIS_DEF(cam).pos[0];
            pos[1] = THIS_DEF(cam).pos[1];
            pos[2] = THIS_DEF(cam).pos[2];
        }
        *(s32 *)&pos[3] = 0;
        FastVecSub(to_pos, pos, &((Hero *)g_hero)->motion.pos);
        up = FastVecDot(to_pos, ((Hero *)g_hero)->gravity_dir.f);
        FastVecScale(gravity_offset, ((Hero *)g_hero)->gravity_dir.f, up);
        FastVecSub(level, to_pos, gravity_offset);
        params->distance = FastVecLength(level);
        params->height = -up;
        angle = params->angle;
        /* Straight up or down: the division below would be by 0. */
        if (absolute_float(angle) == DEG(90)) {
            *(s32 *)&params->look_height = 0;
        } else {
            params->look_height = params->height - params->distance * (FastSin(angle) / FastCos(angle));
        }
        follow_camera = CURRENT;
        state0 = (FollowCameraState *)follow_camera->state_buf;
        follow_pos = &follow_camera->pos;
        target = &state0->target;
        orbit = &state0->orbit;
        collision = &state0->collision;
        state = state0;
        view = &state->view;
        qcopy(follow_pos, pos);
        orbit->distance = params->distance;
        orbit->height = params->height;
        target->look_height = params->look_height;
        FastVecScale(gravity_offset, ((Hero *)g_hero)->gravity_dir.f, -orbit->height);
        FastVecAdd(&state->target.origin, &((Hero *)g_hero)->motion.pos, gravity_offset);
        FastVecSub(&orbit->offset, pos, &state->target.origin);
        qcopy(&state->orbit.eased_offset, &orbit->offset);
        FastVecScale(gravity_offset, ((Hero *)g_hero)->gravity_dir.f, -target->look_height);
        FastVecAdd(&state->target.look, &((Hero *)g_hero)->motion.pos, gravity_offset);
        qcopy(&state->target.eased_look, &state->target.look);
        qcopy(&target->pos, &((Hero *)g_hero)->motion.pos);
        qcopy(&state->target.eased, &target->pos);
        qcopy(&state->eye, follow_pos);
        qcopy(&state->collision.eye, follow_pos);
        *(s32 *)&collision->pull_in = 0;
        *(s32 *)&view->tilt = 0;
        view->look_height = target->look_height;
        {
            f32 zero = view->tilt;
            f32 distance = orbit->height;
            view->height = distance;
            view->pitch_down = 0;
            view->tilt_vel = zero;
            view->height_vel = zero;
            view->look_height_vel = zero;
        }
    }
    params->timer += 1;
    if (scale_ticks(SWING_TICKS) < params->timer) {
        params->timer = scale_ticks(SWING_TICKS);
    }
    if (params->distance != 0.0f) {
        follow_camera_set_distance_v(0, params->distance, 0.003f);
        follow_camera_no_pull_back();
    }
    if (params->height != 0.0f) {
        follow_camera_set_height(params->height, 0.003f);
    }
    if (params->look_height != 0.0f) {
        follow_camera_set_look_height(0, params->look_height, 0.005f);
    }
    if (params->view_pitch != 0.0f) {
        follow_camera_set_auto_pitch(params->view_pitch * DEG_TO_RAD);
    }
    if (params->keep_orbit_clamp == 0) {
        follow_camera_set_keep_orbit(0);
    }
}
extern int level_game_mode MACRO_ADDR;
/* An aim camera's check hook. It always answers 0: it never becomes current, it only steers the follow camera. */
int volume_camera_aim_check(char *camera) {
    Camera *cam = (Camera *)camera;
    AimCameraParams *params = THIS_DEF(cam).params;
    if (params->done != 0)
        return 0;
    /* A cinematic with the hero inside does not use the camera up: it starts fresh after it. done is 0 here already. */
    if (level_game_mode != 0) {
        if (volume_camera_aim_active(cam) != 0) {
            params->done = 0;
            params->timer = 0;
            return 0;
        }
    }
    volume_camera_aim(cam);
    return 0;
}
/* ---- Sound emitters ---- */

typedef struct {
    s32 snd; /* 0x00: sound the emitter plays (play_voice) */
    s32 lo; /* 0x04: the shortest wait before it plays again, in seconds */
    s32 hi; /* 0x08: the longest; 0 or less: no wait */
    s32 timer; /* 0x0C: frames until the next playback */
    s32 h; /* 0x10: voice handle of the playing sound, -1 when none */
} SoundEmitterPlayback;

/* A place in the level that plays a sound again and again. */
typedef struct SoundEmitter {
    u8 pad_00[8];
    SoundEmitterPlayback *playback; /* 0x08 playback state */
    f32 range; /* 0x0C how far it is heard, from its place or from its box */
    f32 basis[3][4]; /* 0x10 rows that turn the random offset into world space */
    f32 pos[4]; /* 0x40 emitter position */
    f32 inv_basis[3][4]; /* 0x50 rows that turn the listener delta into emitter space */
} SoundEmitter;

extern u8 level_camera_pos_r2[] __asm__("D_L00_00166EC0");
extern VoicePoolRow voice_pool[];
extern VoiceDefinition *level_sound_slots MACRO_ADDR;

s32 play_voice_v(s32, s32, void *, s32) __asm__("func_L00_0028F0B0");

#define EMITTER_VOLUME 1024
/* A sound's row in voice_pool, by its handle. */
#define VOICE_ROW(handle) ((VoicePoolRow *)((u8 *)voice_pool + (handle) * 112))

/* Plays an emitter's sound while the view is in range, with a random wait between two, and stops it out of range. The
   wait is in seconds.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002ed950. */
void update_sound_emitter_playback_by_distance(SoundEmitter *emitter) {
    SoundEmitterPlayback *playback = emitter->playback;
    f32 distance, range;
    if (playback->snd < 0)
        return;
    distance = fast_vec_dist(level_camera_pos_r2, emitter->pos);
    range = emitter->range;
    if (distance < range) {
        VoicePoolRow *voice = VOICE_ROW(playback->h);
        s32 flags = 0;
        s32 flag_4 = VOICE_LOOPS;
        if (level_sound_slots[playback->snd].loops)
            flags = flag_4;
        if (voice->owner_context == emitter && voice->state)
            return; /* it still plays */
        if (!fast_dec_timer(&playback->timer))
            return;
        playback->h = play_voice_v(playback->snd, flags, emitter, EMITTER_VOLUME);
        if (playback->hi > 0) {
            playback->timer = scale_ticks(playback->lo + random_integer_below(playback->hi - playback->lo)) * 60.0f;
        }
    } else if (range + 1.0f < distance) {
        /* The extra 1 stops it from starting and stopping at the edge. */
        s32 handle = playback->h;
        if (handle != -1) {
            VoicePoolRow *voice = VOICE_ROW(handle);
            if (voice->owner_context == emitter && voice->state)
                Sound_StopSlot(handle);
        }
        playback->h = -1;
    }
}
extern float level_camera_pos[]; /* gCameraLvl.pos */

/* A row of voice_pool (VoicePoolRow), seen from 28 bytes before it. */
typedef struct SoundSlot {
    u8 pad_00[116];
    u8 flag74; /* 0x74 nonzero while the slot is active */
    u8 pad_75[23];
    char *owner; /* 0x8C emitter that started the sound */
    f32 pos[4]; /* 0x90 world position of the playing sound */
} SoundSlot;

/* Plays an emitter's sound at a random place in its box while the view is in the box or no further than range from it,
   with a random wait between two. */
void update_sound_emitter_playback_at_random_position(SoundEmitter *emitter) {
    Vec4 reference_position_delta;
    Vec4 uniform_range_vector;
    Vec4 transformed_reference_position_delta;
    Vec4 b;
    Vec4 r;
    SoundEmitterPlayback *playback_state = emitter->playback;
    SoundSlot *sound_slot_entry;
    float *p;
    {
        f32 g = emitter->range;
        uniform_range_vector.f[0] = g;
        uniform_range_vector.f[1] = g;
        uniform_range_vector.f[2] = g;
    }
    FastVecSub(reference_position_delta.f, level_camera_pos, emitter->pos);
    reference_position_delta.f[3] = 0;
    transform_vector_by_basis(transformed_reference_position_delta.f, reference_position_delta.f, emitter->inv_basis);
    transform_vector_by_basis(b.f, uniform_range_vector.f, emitter->inv_basis);
    if (!(absolute_float(transformed_reference_position_delta.f[0]) <= absolute_float(b.f[0]) + 1.0f))
        return;
    if (!(absolute_float(transformed_reference_position_delta.f[1]) <= absolute_float(b.f[1]) + 1.0f))
        return;
    if (!(absolute_float(transformed_reference_position_delta.f[2]) <= absolute_float(b.f[2]) + 1.0f))
        return;
    sound_slot_entry = (SoundSlot *)((u8 *)VIA_BASE(voice_pool) + playback_state->h * 112);
    if (sound_slot_entry->owner == emitter && sound_slot_entry->flag74 != 0)
        return;
    if (fast_dec_timer(&playback_state->timer)) {
        playback_state->h = play_voice(playback_state->snd, 0, (int)emitter, 1024);
        if (playback_state->h != -1) {
            r.f[0] = random_float_between(-1.0f, 1.0f);
            r.f[1] = random_float_between(-1.0f, 1.0f);
            r.f[2] = random_float_between(-1.0f, 1.0f);
            p = r.f;
            transform_vector_by_basis(p, p, emitter->basis);
            FastVecAdd(p, p, emitter->pos);
            qcopy(((SoundSlot *)((u8 *)VIA_BASE(voice_pool) + playback_state->h * 112))->pos, p);
        }
        if (playback_state->hi > 0) {
            int t = random_integer_below(playback_state->hi - playback_state->lo);
            playback_state->timer = (int)((float)scale_ticks(playback_state->lo + t) * 60.0f);
        }
    } else {
        playback_state->h = -1;
    }
}
