/*
 * The camera types, and the scripts that use them: first person, pose, orbit, target tracking and the cameras that
 * belong to a volume in the level. Also the sound emitters, which retail put behind them. The states are in
 * structs/camera.h. Starts at 0x002EB0D8 (was vendor_002EB0D8.c).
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
extern char g_hero[];
extern u8 hero_pos[];
extern PadState g_controller_state;
extern char hero_motion_rotation_for_local_pivot[];
extern s32 hero_control_mode[];
extern unsigned char hero_vehicle_mode NOT_SDA;
extern int pad_held NOT_SDA;

extern int vendor_stock[] MACRO_ADDR;
extern short follow_camera_yaw_rate_table;
extern float follow_cam_setting_value SDATA(follow_cam_setting_value);
extern void apply_follow_camera_translation();

extern void Profile_Mark();

extern void follow_camera_approach(void *);
/* The follow camera's update hook: runs its steps in order. */
void follow_camera_update(char *m) {
    char *p = *(char **)&((Camera *)m)->state_buf + 0x1D0;
    follow_cam_setting_value = ((float *)&follow_camera_yaw_rate_table)[vendor_stock[5]];
    apply_follow_camera_translation(m);
    follow_camera_apply_overrides(m);
    Profile_Mark(m);
    follow_camera_springs(m);
    Profile_Mark(m, p);
    update_follow_camera_pose(m);
    Profile_Mark(m);
    follow_camera_approach(m);
}
extern char hero_globals_base[] NOT_SDA;
extern int gCheats_3 MACRO_ADDR;

/* Puts the first-person eye above the hero, along the hero's up axis. The height depends on the vehicle. */
void update_hero_aligned_camera_position(char *p) {
    char a[16] __attribute__((aligned(16)));
    char b[16] __attribute__((aligned(16)));
    struct Hero *g = (struct Hero *)g_hero;
    int m;
    vec_scale_to_length(a, &g->moby->rot_row2, 1.0f);
    m = g->vehicle_mode;
    if (m == 2) {
        FastVecScale(b, a, 9.5f);
    } else if (m == 1) {
        if (*(unsigned char *)&gCheats_3) {
            FastVecScale(b, a, 1.2f);
        } else {
            FastVecScale(b, a, 0.9f);
        }
    } else {
        FastVecScale(b, a, 1.6f);
    }
    p += 0x30;
    FastVecAdd(p, (char *)&hero_pos, b);
    FastVecAdd(p, (char *)&hero_pos + 0xC0, p);
}

extern void *camera_cross_axis_ptr;

/* Starts the first-person view: level, above the hero, and kept in the camera's type data as the rest direction. */
void initialize_hero_aligned_camera_pose(char *m) {
    float a[4];
    float b[4];
    struct Hero *g = (struct Hero *)g_hero;
    Camera *p;
    int c;
    void *q;
    char *d;
    vec_scale_to_length(a, &g->moby->rot_row2, 1.0f);
    c = g->vehicle_mode;
    if (c == 2) {
        FastVecScale(b, a, 9.5f);
    } else if (c == 1) {
        FastVecScale(b, a, 0.9f);
    } else {
        FastVecScale(b, a, 1.6f);
    }
    FastVecAdd(m + 0x30, g_hero + 0x80, b);
    q = camera_cross_axis_ptr;
    d = m + 0x20;
    qcopy(d, a);
    p = (Camera *)(m + 0x10);
    FastVecCross(p->basis, q, a);
    vec_scale_to_length(p->basis, p->basis, 1.0f);
    FastVecCross(m, a, p->basis);
    qcopy(m + 0x40, m);
}
/* clang-format off */
/* The first-person camera's reset: no input, no turn, and the view it starts with. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002e9ef0. */
void func_L00_002EB3A0(p)
    char *p;
{
    /* clang-format on */
    int *q = *(int **)&((Camera *)p)->state_buf; /* FirstPersonCameraState, cleared as words */
    q[0] = 0;
    q[2] = 0;
    q[1] = 0;
    q[3] = 0;
    q[4] = 0;
    q[5] = 0;
    q[6] = 0;
    initialize_hero_aligned_camera_pose(p);
    ((Camera *)p)->transition_state = CAMERA_TRANSITION_NONE;
}
typedef struct {
    float f[4];
} __attribute__((aligned(16))) V;
extern Hero g_hero_r __asm__("D_0013F450");
extern CameraSystem player_camera_r __asm__("D_L00_00166D80");
extern int invert52 MACRO_ADDR;
extern float hero_aligned_camera_rotation_gain_at_zero_input_gp
    SDATA(hero_aligned_camera_rotation_gain_at_zero_input_gp);
extern float hero_aligned_camera_rotation_gain_at_unit_input_gp
    SDATA(hero_aligned_camera_rotation_gain_at_unit_input_gp);
extern float hero_aligned_camera_input_stiffness_gp SDATA(hero_aligned_camera_input_stiffness_gp);
extern float hero_aligned_camera_input_damping_gp SDATA(hero_aligned_camera_input_damping_gp);
extern float hero_aligned_camera_input_step_limit_gp SDATA(hero_aligned_camera_input_step_limit_gp);
void func_L00_002EB170_EB3E8(void *) __asm__("func_L00_002EB170");

float func_001EC120_EB3E8(float, float, float, float, float, float *) __asm__("func_001EC120");

int coll_sphere_v(void *, int, void *, float) __asm__("func_L00_001F10E0");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002e9f38. */
/* The first-person camera's update hook: turns the view with the sticks or the buttons. */
void update_hero_aligned_camera_from_input(Camera *o) {
    V up;
    V side;
    V d;
    FirstPersonCameraState *st;
    float t, r, k;
    st = (FirstPersonCameraState *)o->state_buf;
    func_L00_002EB170_EB3E8(o);
    vec_scale_to_length(&up, &g_hero_r.moby->rot_row2, 1.0f);
    if (player_camera_r.blend.phase == 0 && g_hero_r.unk20A5 == 0)
        g_hero_r.unk20A5 = 1;
    /* Yaw: the right stick, else the left stick, else the left and right buttons. */
    t = -g_controller_state.analog[2];
    if (t == 0.0f)
        t = -g_controller_state.analog[0];
    if (t == 0.0f)
        t = IntToFloat((g_controller_state.held >> 15) & 1 /* PAD_LEFT */);
    if (t == 0.0f)
        t = -IntToFloat((g_controller_state.held >> 13) & 1 /* PAD_RIGHT */);
    r = absolute_float(st->yaw_input);
    k = (hero_aligned_camera_rotation_gain_at_zero_input_gp) +
        ((hero_aligned_camera_rotation_gain_at_unit_input_gp) - (hero_aligned_camera_rotation_gain_at_zero_input_gp)) *
            r;
    st->yaw_input = r = func_001EC120_EB3E8(st->yaw_input, t, (hero_aligned_camera_input_stiffness_gp),
                                            (hero_aligned_camera_input_damping_gp),
                                            (hero_aligned_camera_input_step_limit_gp), &st->yaw_vel);
    if (r != 0.0f)
        build_look_at_matrix(o->basis, o->basis, &up, k * r);
    /* The view turns with the platform the hero stands on. */
    if (g_hero_r.motion.platform_carry.f[3] != 0.0f && g_hero_r.unk308 == 0)
        build_look_at_matrix(o->basis, o->basis, &up, g_hero_r.motion.platform_carry.f[3]);
    /* Pitch, in the same order. A hero who was running has the stick pushed, so it waits for the blend to end. */
    t = -g_controller_state.analog[3];
    if (t == 0.0f)
        t = -g_controller_state.analog[1];
    if (t == 0.0f)
        t = IntToFloat((g_controller_state.held >> 12) & 1 /* PAD_UP */);
    if (t == 0.0f)
        t = -IntToFloat((g_controller_state.held >> 14) & 1 /* PAD_DOWN */);
    if (player_camera_r.blend.phase != 0 && g_hero_r.state.prev == HERO_STATE_RUN)
        t = 0.0f;
    if (invert52 == 0)
        t = -t;
    r = absolute_float(st->pitch_input);
    k = (hero_aligned_camera_rotation_gain_at_zero_input_gp) +
        ((hero_aligned_camera_rotation_gain_at_unit_input_gp) - (hero_aligned_camera_rotation_gain_at_zero_input_gp)) *
            r;
    st->pitch_input = func_001EC120_EB3E8(st->pitch_input, t, (hero_aligned_camera_input_stiffness_gp),
                                          (hero_aligned_camera_input_damping_gp),
                                          (hero_aligned_camera_input_step_limit_gp), &st->pitch_vel);
    if (st->pitch_input != 0.0f) {
        float a, n, z;
        FastVecCross(&side, o->basis, &up);
        a = k * st->pitch_input;
        n = absolute_float(FastAddRots(st->pitch, a));
        /* Slow down from 64 degrees on, over 20 degrees. */
        if (1.1170107f < n && absolute_float(st->pitch) < n)
            a += (0.0f - a) * (FastSubRots(n, 1.1170107f) / 0.3490659f);
        /* Looking steeply one way pushes the eye up to 0.5 forward, out of the hero's body (assumed). */
        if (n >= 1.1152654f && st->pitch > 0.0f)
            st->push = func_001EC120_EB3E8(st->push, 0.5f, 0.005f, 0.2f, 0.0f, &st->push_vel);
        else
            st->push = func_001EC120_EB3E8(st->push, 0.0f, 0.005f, 0.2f, 0.0f, &st->push_vel);
        z = 0.0f;
        d.f[0] = *(float *)&o->basis[0];
        d.f[1] = *(float *)((u8 *)o + 4); /* KEPT: basis is a 128-bit integer, so its y has no field */
        d.f[3] = z;
        d.f[2] = z;
        vec_scale_to_length(&d, &d, st->push);
        FastVecAdd(&o->pos, &o->pos, &d);
        if (coll_sphere_v(&o->pos, 0x12, (u8 *)g_hero_r.moby, 0.3f))
            st->push = func_001EC120_EB3E8(st->push, z, 0.005f, 0.2f, z, &st->push_vel);
        n = FastAddRots(st->pitch, a);
        /* Never past 84 degrees. */
        if (absolute_float(n) > 1.4660766f) {
            float m = 1.4660766f;
            if (!(z < n))
                m = -1.4660766f;
            a = FastSubRots(m, st->pitch);
        }
        build_look_at_matrix(o->basis, o->basis, &side, a);
        st->pitch = FastAddRots(st->pitch, a);
    }
    vec_scale_to_length(o->basis, o->basis, 1.0f);
    FastVecCross(&o->basis[1], o, &up);
    vec_scale_to_length(&o->basis[1], &o->basis[1], 1.0f);
    FastVecCross(&o->basis[2], &o->basis[1], o);
}
typedef int q_2eb938 __attribute__((mode(TI)));
typedef struct {
    f32 f[4];
} V_2eb938;
/* The level's parameters for this camera, as far as the check uses them. */
typedef struct {
    u8 pad00[0x20];
    s16 asked_frames; /* 0x20: frames the hero has asked for the camera in a row */
    s16 asked; /* 0x22: nonzero after a frame in which the hero asked */
    s32 turn_frames; /* 0x24: frames left to turn the follow camera back behind the hero */
} FirstPersonCheckInfo;
typedef struct {
    u8 pad00[0x1C];
    FirstPersonCheckInfo *info; /* 0x1C */
} FirstPersonCheckDef;
extern Hero g_hero_r2 __asm__("D_0013F450") NOT_SDA;
extern q_2eb938 gHeroPos_r __asm__("D_0013F4D0") NOT_SDA;
extern FirstPersonCheckDef *camera_descriptors_r __asm__("D_L00_0015F050") MACRO_ADDR;
extern char *g_current_follow_cam_r __asm__("D_L00_00166F00") NOT_SDA;
extern char camera_view[] NOT_SDA;

extern void fast_dec_timer_r(void *) __asm__("func_001F9908");
#define P g_hero_r2
/* The first-person camera's check hook: 1 once the hero has asked for it long enough, else 0. When the hero lets go,
   the follow camera turns back behind the hero. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002ea488. */
int camera_transition_update(u8 *m, char *a1) {
    FirstPersonCheckInfo *q;
    char *o;
    char *r;
    s32 st;
    int t;
    int s;
    V_2eb938 v;
    V_2eb938 d1, d2;
    f32 l, x;
    Hero *g;
    char *b, *b2, *vec;

    q = camera_descriptors_r[((Camera *)m)->def_index].info;
    g = &P;
    st = g->unk2284;
    if (st == ((Camera *)m)->id || st == 0x51) {
        o = g_current_follow_cam_r;
        /* Only from a camera that follows the hero, and only after 7 ticks in a row. */
        t = ((Camera *)a1)->id;
        if (t != 0 && t != 10 && t != 14 && t != 2)
            goto off;
        s = ((Camera *)o)->id;
        if (s != 0 && s != 10 && s != 14 && s != 2)
            goto off;
        *(q_2eb938 *)&v = gHeroPos_r;
        r = find_camera_collision_volume_for_point(&v, 0.25f);
        if (r && (*(s32 *)(r + 0x18) & 1))
            return 0;
        q->turn_frames = 0;
        q->asked = 1;
        q->asked_frames++;
        if (q->asked_frames >= scale_ticks(7)) {
            if (((Camera *)o)->id == CAMERA_ID_BEHIND_HERO)
                ((Camera *)m)->priority = 5;
            return 1;
        }
        v.f[0] = FastCos(P.motion.rot.f[2]);
        v.f[1] = FastSin(P.motion.rot.f[2]);
        *(s32 *)&v.f[2] = 0;
        set_follow_camera_angle_blend_from_direction(&v, 0.06981316953897476f, v.f[2]);
        goto tail;
    off:
        q->asked_frames = 0;
        q->asked = 0;
        goto tail;
    }
    q->asked_frames = 0;
    if (q->asked == 0)
        goto tail;
    q->asked = 0;
    /* KEPT: camera_view is gCameraLvl.follow, and the block is reached from it as retail does. */
    b = camera_view;
    b2 = b - 0x190;
    vec = (char *)&((CameraFollow *)b)->up_target;
    FastVecScale(&v, vec, FastVecDot(vec, ((CameraSystem *)b2)->current));
    FastVecSub(&d1, ((CameraSystem *)b2)->current, &v);
    FastVecScale(&v, vec, FastVecDot(vec, &g->moby->rot_row0));
    FastVecSub(&d2, &g->moby->rot_row0, &v);
    /* The way the view and the hero face, both without their up part. */
    l = FastVecLength(&d2);
    if (l != 0.0f) {
        l *= FastVecLength(&d1);
    }
    if (l != 0.0f) {
        x = FastArcSin(FastVecDot(&d2, &d1) / l);
        /* 80 degrees or more apart: cut to the camera behind the hero, as a turn that far looks bad (assumed). */
        if (1.3962633609771729f <= 1.5707964f - x) {
            init_camera_system();
            return 0;
        }
    }
    q->turn_frames = scale_ticks(30);
tail:
    if (q->turn_frames) {
        fast_dec_timer_r(&q->turn_frames);
        v.f[0] = FastCos(P.motion.rot.f[2]);
        v.f[1] = FastSin(P.motion.rot.f[2]);
        *(s32 *)&v.f[2] = 0;
        set_follow_camera_angle_blend_from_direction(&v, 0.13962633907794952f, v.f[2]);
    }
    return 0;
}
extern CameraSystem gCameraLvl;
extern void reset_hero_aligned_camera(char *);

/* The first-person camera's activate hook: a quick blend into the view, and its sound. */
void initialize_hero_aligned_camera_mode(char *cam) {
    CameraSystem *g = &gCameraLvl;
    CameraSystem *h;
    if (g->blend.phase == CAM_BLEND_NONE)
        g->blend.phase = CAM_BLEND_START;
    else
        g->blend.phase = CAM_BLEND_RESTART;
    h = &gCameraLvl;
    h->blend.next_kind = CAM_BLEND_LERP;
    h->blend.lerp.pos_rate_cfg = 0.05f;
    h->blend.lerp.rot_rate_cfg = 0.05f;
    reset_hero_aligned_camera(cam);
    if (h->follow.hero_coll_moby != 0)
        Moby_PlaySound(0, 0, (int)h->follow.hero_coll_moby);
}

/* Lets go of the first-person camera once the hero no longer asks for it: with a cut when it was still blending and
   looks 80 degrees or more away from the hero's forward, with a blend otherwise. */
void select_camera_mode_by_hero_vector_alignment(char *m) {
    Hero *p = (Hero *)g_hero;
    CameraSystem *g;
    CameraSystem *h;
    Vec4A a, b, c;
    char *v;
    float len, t;
    int st = p->unk2284;
    if (st == 0x51 || st == 4)
        return;
    g = &gCameraLvl;
    if (g->blend.phase == CAM_BLEND_NONE) {
        g->blend.next_kind = CAM_BLEND_LERP;
        ((Camera *)m)->transition_state = CAMERA_TRANSITION_BLEND;
        g->blend.lerp.pos_rate_cfg = 0.018f;
        g->blend.lerp.rot_rate_cfg = 0.018f;
        return;
    }
    /* The way the view and the hero face, both without their up part. */
    v = (char *)&g->follow.up_target;
    FastVecScale(&a, v, FastVecDot(v, m));
    FastVecSub(&b, m, &a);
    FastVecScale(&a, v, FastVecDot(v, &p->moby->rot_row0));
    FastVecSub(&c, &p->moby->rot_row0, &a);
    len = FastVecLength(&c);
    if (len != 0.0f) {
        len *= FastVecLength(&b);
        if (len != 0.0f) {
            t = 1.5707964f - FastArcSin(FastVecDot(&c, &b) / len);
            if (1.3962634f <= t) {
                g->blend.phase = CAM_BLEND_NONE;
                ((Camera *)m)->transition_state = CAMERA_TRANSITION_CUT;
                return;
            }
        }
    }
    h = &gCameraLvl;
    h->blend.next_kind = CAM_BLEND_LERP;
    ((Camera *)m)->transition_state = CAMERA_TRANSITION_BLEND;
    h->blend.lerp.pos_rate_cfg = 0.018f;
    h->blend.lerp.rot_rate_cfg = 0.018f;
}
extern char *g_current_follow_cam;

/* Sets where the pose camera goes, whether or not it is the current one. */
void set_camera_position(char *src) {
    char *g = g_current_follow_cam;
    Camera *p;
    if (((Camera *)g)->id != CAMERA_ID_POSE)
        p = (Camera *)find_camera_record_by_id(CAMERA_ID_POSE);
    else
        p = (Camera *)g;
    qcopy(&((PoseCameraState *)p->state_buf)->goal.pos, src);
}
/* Sets the Euler angles the pose camera turns to. */
void set_camera_rotation(char *src) {
    char *g = g_current_follow_cam;
    Camera *p;
    if (((Camera *)g)->id != CAMERA_ID_POSE)
        p = (Camera *)find_camera_record_by_id(CAMERA_ID_POSE);
    else
        p = (Camera *)g;
    qcopy(&((PoseCameraState *)p->state_buf)->goal.rot, src);
}
LINKER_REMNANT("asm/overlays", func_L00_002EBF38);
typedef struct {
    f32 v[4];
} __attribute__((aligned(16))) V_2ebf50;
extern V_2ebf50 g_debug_camera_r[2] __asm__("D_L00_00166EC0") NOT_SDA;
extern V_2ebf50 gHeroPos_r2 __asm__("D_0013F4D0") NOT_SDA;
u8 *func_L00_001EB578_2ebf50(s32) __asm__("func_L00_001EB578");
void func_L00_001EB890_2ebf50(u8 *) __asm__("func_L00_001EB890");
void func_L00_001ED9B0_2ebf50(void *, V_2ebf50 *, V_2ebf50 *) __asm__("func_L00_001ED9B0");
/* Switches to the pose camera at position pa and rotation pb. mode is a PoseCameraMode, frames how long the move
   takes, and collide whether walls stop it. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002eaaa0. */
void jet_mount(V_2ebf50 *pa, V_2ebf50 *pb, s32 mode, s32 frames, s32 collide) {
    Camera *cam = (Camera *)func_L00_001EB578_2ebf50(CAMERA_ID_POSE);
    V_2ebf50 a, b, c, d;
    PoseCameraState *state;
    PoseCameraMove *move;
    PoseCameraGoal *goal;
    /* The view as it is now, before the switch moves it. */
    qcopy(&a, pa);
    qcopy(&b, pb);
    qcopy(&c, &g_debug_camera_r[0]);
    qcopy(&d, &g_debug_camera_r[1]);
    func_L00_001EB890_2ebf50((u8 *)cam);
    state = (PoseCameraState *)cam->state_buf;
    move = &state->move;
    goal = &state->goal;
    cam->priority = 7;
    cam->handoff_state = 1;
    qcopy(&cam->pos, &a);
    qcopy(&g_debug_camera_r[0], &a);
    qcopy(cam->type_data, &b);
    qcopy(&goal->pos, &a);
    qcopy(&state->goal.rot, &b);
    move->collide = collide;
    cam->mode = mode;
    if (mode != POSE_CAMERA_EASE) {
        if (mode != POSE_CAMERA_ORBIT)
            return;
        /* An orbit starts from the old view, so the camera goes back there. */
        move->start_slope = 1.0f;
        move->end_slope = 0.0f;
        qcopy(&cam->pos, &c);
        qcopy(cam->type_data, &d);
        qcopy(&state->move.center, &gHeroPos_r2);
        func_L00_001ED9B0_2ebf50(state->move.polar, &c, &gHeroPos_r2);
    }
    move->frames = frames;
    state->move.frames_left = frames;
}

extern char hero_globals_base[];

/* Lets go of the pose camera. mode picks how the next camera takes over: 0 from behind the hero, 1 from this view, 2
   with a blend, 4 from this view with a blend. */
void jet_end_mount(int mode) {
    CameraSystem *g = (CameraSystem *)((char *)&gCameraLvl);
    char *obj = *(char **)&g->current;
    float a[4];
    float b[4];
    float mx[16];
    initialize_camera_record_handoff_defaults();
    if (mode == 0) {
        /* 1 behind the hero and 1.2 up, which the next camera takes over at once. */
        char *p = obj + 0x30;
        char *t = hero_motion_rotation_for_local_pivot;
        euler_to_matrix(mx, t);
        copy_matrix3x4(obj, mx);
        vec_scale_to_length(b, mx, -1.0f);
        vec_scale_to_length(a, mx + 8, 1.2f);
        FastVecAdd(p, t - 0x10, a); /* the hero's position is right before the rotation */
        FastVecAdd(p, p, b);
        g->current->snap = 1;
    } else if (mode == 2) {
        g->blend.next_kind = CAM_BLEND_LERP;
        ((Camera *)obj)->transition_state = mode; /* CAMERA_TRANSITION_BLEND */
        g->blend.lerp.pos_rate_cfg = 0.018f;
        g->blend.lerp.rot_rate_cfg = 0.018f;
    } else if (mode == 1) {
        ((Camera *)obj)->transition_state = CAMERA_TRANSITION_HANDOFF;
    } else if (mode == 4) {
        g->blend.next_kind = CAM_BLEND_LERP;
        ((Camera *)obj)->transition_state = CAMERA_TRANSITION_HANDOFF_LERP;
        g->blend.lerp.pos_rate_cfg = 0.018f;
        g->blend.lerp.rot_rate_cfg = 0.018f;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_002EC208);

/* Starts the pose camera with both springs on. Its view is built from the angles it already holds. */
void initialize_camera_pose_springs(Camera *m) {
    float v[16];
    PoseCameraTurn *q;
    PoseCameraState *p;
    ((PoseCameraState *)m->state_buf)->unkC0 = 4;
    q = &((PoseCameraState *)m->state_buf)->turn;
    q->stiffness = 0.05f;
    q->damping = 0.3f;
    q->max_speed = 1.0f;
    q->enabled = 1;
    clear_u64_value(q->vel);
    p = (PoseCameraState *)m->state_buf;
    p->pos_stiffness = 0.3f;
    p->pos_damping = 0.3f;
    p->pos_max_speed = 1.0f;
    p->pos_enabled = 1;
    clear_u64_value(p->pos_vel);
    euler_to_matrix(v, m->type_data);
    copy_matrix3x4(m, v);
    m->transition_state = CAMERA_TRANSITION_NONE;
}

extern float Cam_InterpValues_v(void *, float, float, float, float, float) __asm__("func_001EC120");

extern char hero_globals_base[] __attribute__((section(".data")));
extern float camera_yaw;

/* The pose camera's view angles. */
#define POSE_ROT(cam) ((f32 *)(cam)->type_data)

/* One frame of the pose camera: moves it toward its goal in the way Camera.mode says, then rebuilds the view. */
void update_camera_pose_from_targets(void *arg) {
    Camera *m = arg;
    float mtx[16];
    PoseCameraState *d = (PoseCameraState *)m->state_buf;
    PoseCameraTurn *a = &d->turn;
    PoseCameraGoal *b = &d->goal;
    PoseCameraMove *c = &d->move;
    int t = m->mode;
    if (t == POSE_CAMERA_SNAP) {
        qcopy(&m->pos, &b->pos);
        qcopy(m->type_data, &d->goal.rot);
    } else if (t == POSE_CAMERA_EASE) {
        float u;
        fast_dec_timer(&c->frames_left);
        u = (float)(c->frames - d->move.frames_left) / IntToFloat(c->frames);
        interpolate_vector_xyz_cosine_eased(&m->pos, &m->pos, &b->pos, u);
        interpolate_wrapped_rotations_cosine_eased(POSE_ROT(m), POSE_ROT(m), d->goal.rot.f, u);
    } else if (t == POSE_CAMERA_ORBIT) {
        if (fast_dec_timer(&c->frames_left) != 0) {
            qcopy(&m->pos, &b->pos);
            qcopy(m->type_data, &d->goal.rot);
        } else {
            float t, x, y, diff, z;
            t = (float)(c->frames - d->move.frames_left) / IntToFloat(c->frames);
            compute_spherical_offset_from_positions(d->move.goal_polar, &b->pos, (char *)&hero_pos);
            /* When the way round and the turn of the view disagree by more than 0.349 (20 degrees) each, go the long
               way round, so the view does not spin against the orbit. */
            x = FastSubRots(c->goal_polar[0], c->polar[0]);
            y = FastSubRots(b->rot.f[2], camera_yaw);
            if ((x > 0.34906584f && y < -0.34906584f) || (x < -0.34906584f && y > 0.34906584f)) {
                diff = c->goal_polar[0] - c->polar[0];
                z = 0;
                if (diff < z && y > z) {
                    diff = -diff;
                } else if (diff > z && y < z) {
                    diff = -diff;
                }
                c->polar[0] += cosine_interpolate(0, diff, t);
            } else {
                c->polar[0] = interpolate_wrapped_angle_cosine_eased(c->polar[0], c->goal_polar[0], t);
            }
            c->polar[2] = c->polar[2] + (c->goal_polar[2] - c->polar[2]) *
                                            cubic_hermite_scalar(c->start_slope, 0, 1.0f, c->end_slope, t);
            c->polar[1] = interpolate_wrapped_angle_cosine_eased(c->polar[1], c->goal_polar[1], t);
            interpolate_vector_xyz_cosine_eased(&c->center, &c->center, (char *)&hero_pos, t);
            compute_position_from_spherical_offset(&m->pos, c->polar, &c->center);
            interpolate_wrapped_rotations_cosine_eased(POSE_ROT(m), POSE_ROT(m), b->rot.f, t);
        }
    } else {
        if (d->pos_enabled == 1) {
            m->pos.x = Cam_InterpValues_v(&d->pos_vel[0], m->pos.x, b->pos.f[0], d->pos_stiffness, d->pos_damping,
                                          d->pos_max_speed);
            m->pos.y = Cam_InterpValues_v(&d->pos_vel[1], m->pos.y, b->pos.f[1], d->pos_stiffness, d->pos_damping,
                                          d->pos_max_speed);
            m->pos.z = Cam_InterpValues_v(&d->pos_vel[2], m->pos.z, b->pos.f[2], d->pos_stiffness, d->pos_damping,
                                          d->pos_max_speed);
        }
        if (a->enabled == 1) {
            POSE_ROT(m)
            [0] = rope_spring_turn(a->vel, POSE_ROT(m)[0], b->rot.f[0], a->stiffness, a->damping, a->max_speed);
            POSE_ROT(m)
            [1] =
                rope_spring_turn(&d->turn.vel[1], POSE_ROT(m)[1], b->rot.f[1], a->stiffness, a->damping, a->max_speed);
            POSE_ROT(m)
            [2] =
                rope_spring_turn(&d->turn.vel[2], POSE_ROT(m)[2], b->rot.f[2], a->stiffness, a->damping, a->max_speed);
        }
    }
    euler_to_matrix(mtx, m->type_data);
    copy_matrix3x4(m, mtx);
}
/* The pose camera's update hook: moves it, then stops it at walls if the script asked for that. */
void update_camera_pose_with_optional_collision(Camera *a) {
    PoseCameraMove *p = &((PoseCameraState *)a->state_buf)->move;
    update_camera_pose_from_targets(a);
    if (p->collide != 0) {
        a->hit_wall = 0;
        resolve_camera_movement_collisions(&a->pos, 0.5f);
    }
}

/* An orbit camera slot: a Camera whose type_data holds the view angles and the five orbit values. */
typedef struct OrbitCamObj {
    u8 pad_00[0x30];
    f32 pos[4]; /* 0x30 */
    f32 rot[4]; /* 0x40: Euler angles of the view */
    f32 values[ORBIT_VALUES]; /* 0x50: indexed by ORBIT_YAW and so on */
    u8 pad_64[0xC];
    OrbitCameraState *state; /* 0x70 */
} OrbitCamObj;

/* Puts an orbit camera at its values at once and turns it to look back at the origin (half a turn from its yaw). */
void initialize_orbit_camera_pose(void *arg) {
    OrbitCamObj *a = arg;
    float m[16];
    OrbitCameraOrigin *p = &a->state->origin;
    compute_position_from_spherical_offset(a->pos, a->values, &p->pos);
    a->values[ORBIT_YAW] = FastAddRots(a->values[ORBIT_YAW], p->rot[2]);
    *(int *)&a->rot[0] = 0;
    a->rot[1] = FastAddRots(a->values[ORBIT_PITCH], a->values[ORBIT_VIEW_PITCH]);
    a->rot[2] = FastAddRots(3.14159274101257324f, a->values[ORBIT_YAW]);
    a->rot[2] = FastAddRots(a->rot[2], a->values[ORBIT_VIEW_YAW]);
    *(int *)&a->rot[3] = 0;
    euler_to_matrix(m, a->rot);
    copy_matrix3x4(a, m);
}

/* Puts an orbit camera at rest at the five values b, around origin c with yaw f. */
void initialize_orbit_camera_from_parameters(char *a, void *b, void *c, float f) {
    OrbitCameraState *p = ((OrbitCamObj *)a)->state;
    OrbitCameraOrigin *q = &p->origin;
    qcopy(&q->pos, c);
    qcopy(p->origin_goal, c);
    q->rot[2] = f;
    copy_five_floats_with_rotation_offset(p->goal, b, f);
    copy_five_floats_with_rotation_offset(((OrbitCamObj *)a)->values, b, 0.0f);
    zero_five_words(p->vel);
    clear_twelve_bytes(p->origin_vel);
    initialize_orbit_camera_pose(a);
}
/* From Lombyte's project (GPL-3.0), FUN_L00_002eb3b0 (PR #66), adapted to PAL. */

/* Gives an orbit camera its default springs, with no speed limits, and puts it at its values. */
void initialize_orbit_camera_state(void *arg) {
    Camera *p = (Camera *)arg;
    OrbitCameraState *m;
    ((OrbitCameraState *)p->state_buf)->unkF0 = 0;
    m = (OrbitCameraState *)p->state_buf;
    m->origin_snap = 0;
    *(int *)&m->origin_max_speed = 0;
    *(int *)&m->roll = 0;
    m->origin_stiffness = 0.3f;
    m->origin_damping = 0.3f;
    m->damping[ORBIT_VIEW_PITCH] = 0.99f;
    m->damping[ORBIT_YAW] = 0.04f;
    m->damping[ORBIT_PITCH] = 0.04f;
    m->damping[ORBIT_DIST] = 0.04f;
    m->damping[ORBIT_VIEW_YAW] = 0.04f;
    m->stiffness[ORBIT_YAW] = 0.07f;
    m->stiffness[ORBIT_PITCH] = 1.0f;
    m->stiffness[ORBIT_DIST] = 0.07f;
    m->stiffness[ORBIT_VIEW_PITCH] = 1.0f;
    m->stiffness[ORBIT_VIEW_YAW] = 0.07f;
    zero_five_words(m->max_speed);
    zero_five_words(m->vel);
    clear_twelve_bytes(m->origin_vel);
    initialize_orbit_camera_pose(p);
    p->transition_state = CAMERA_TRANSITION_NONE;
}

/* One frame of an orbit camera: eases the five values and the origin to their goals, then rebuilds the view. */
void update_orbit_camera_pose(char *camera_object) {
    OrbitCameraState *state = ((OrbitCamObj *)camera_object)->state;
    f32 *origin = state->origin.pos.f;
    OrbitCamObj *obj = (OrbitCamObj *)camera_object;
    f32 rotation_matrix[16];
    f32 t;
    t = FastAddRots(origin[6], state->goal[ORBIT_YAW]); /* origin.rot[2] */
    obj->values[0] =
        rope_spring_turn(state->vel, obj->values[0], t, state->stiffness[0], state->damping[0], state->max_speed[0]);
    obj->values[1] = rope_spring_turn(state->vel + 1, obj->values[1], state->goal[1], state->stiffness[1],
                                      state->damping[1], state->max_speed[1]);
    obj->values[2] = Cam_InterpValues_v(state->vel + 2, obj->values[2], state->goal[2], state->stiffness[2],
                                        state->damping[2], state->max_speed[2]);
    obj->values[3] = rope_spring_turn(state->vel + 3, obj->values[3], state->goal[3], state->stiffness[3],
                                      state->damping[3], state->max_speed[3]);
    obj->values[4] = rope_spring_turn(state->vel + 4, obj->values[4], state->goal[4], state->stiffness[4],
                                      state->damping[4], state->max_speed[4]);
    if (state->origin_snap == 0) {
        origin[0] = Cam_InterpValues_v(state->origin_vel, origin[0], state->origin_goal[0], state->origin_stiffness,
                                       state->origin_damping, state->origin_max_speed);
        origin[1] = Cam_InterpValues_v(state->origin_vel + 1, origin[1], state->origin_goal[1], state->origin_stiffness,
                                       state->origin_damping, state->origin_max_speed);
        origin[2] = Cam_InterpValues_v(state->origin_vel + 2, origin[2], state->origin_goal[2], state->origin_stiffness,
                                       state->origin_damping, state->origin_max_speed);
    } else {
        qcopy(origin, state->origin_goal);
    }
    compute_position_from_spherical_offset(obj->pos, obj->values, origin);
    obj->rot[0] = state->roll;
    obj->rot[1] = FastAddRots(obj->values[ORBIT_PITCH], obj->values[ORBIT_VIEW_PITCH]);
    /* Half a turn from the orbit's yaw, to look back at the origin. */
    obj->rot[2] = FastAddRots(3.1415927f, obj->values[ORBIT_YAW]);
    obj->rot[2] = FastAddRots(obj->rot[2], obj->values[ORBIT_VIEW_YAW]);
    euler_to_matrix(rotation_matrix, obj->rot);
    copy_matrix3x4(camera_object, rotation_matrix);
}
typedef int u128 __attribute__((mode(TI)));

extern float orbit_cam_target_offset_x;
extern char player_camera_c[] __asm__("D_L00_00166D80") NOT_SDA;

/* The pvars of the moby an orbit camera circles, as far as the camera uses them. */
typedef struct OrbitTargetVars {
    u8 pad00[4];
    f32 dist_speed; /* 0x04: dies out by 3% a frame */
    u8 pad08[8];
    s32 phase; /* 0x10: -1 starts the orbit; above 0 the moby's own rotation steers the camera */
    u8 pad14[4];
    f32 roll_speed; /* 0x18: dies out by 3% a frame */
} OrbitTargetVars;

/* Keeps orbit camera a on target moby t. Returns 1 when the target steers it or there is none, 0 while it turns freely.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002eb648. */
int update_orbit_camera_from_target_moby(char *a, char *t) {
    u128 v[1];
    u128 w[1];
    OrbitCameraState *m;
    float *c;
    OrbitTargetVars *n;
    u128 *pw;
    struct Hero *g;
    CameraSystem *cam;
    char *pp;
    char *cp;
    float ang, d1, x;
    m = ((OrbitCamObj *)a)->state;
    c = m->start;
    if (!t)
        goto one;
    v[0] = 0;
    ((float *)v)[2] = 0.12f;
    ((float *)v)[0] = orbit_cam_target_offset_x;
    n = (OrbitTargetVars *)((Moby *)t)->pvars;
    transform_vector_by_basis(v, v, &((Moby *)t)->rot_row0);
    FastVecAdd(w, &((Moby *)t)->pos, v);
    pw = w;
    if (n->phase == -1) {
        copy_five_floats_with_rotation_offset(c, ((OrbitCamObj *)a)->values, 0.0f);
        c[ORBIT_DIST] = 6.0f;
        c[ORBIT_PITCH] = c[ORBIT_VIEW_PITCH];
        c[ORBIT_VIEW_PITCH] = 0.0f;
        initialize_orbit_camera_from_parameters(a, c, w, 0.0f);
    }
    if (n->phase > 0)
        goto pos;
    m->roll = FastAddRots(m->roll, n->roll_speed);
    n->roll_speed *= 0.97f;
    g = (struct Hero *)g_hero;
    cam = (CameraSystem *)player_camera_c;
    pp = (char *)&g->motion.pos;
    cp = (char *)&cam->pos;
    ang = fast_atan2(cam->pos.f[0] - g->motion.pos.f[0], cam->pos.f[1] - g->motion.pos.f[1]);
    ang = FastDiffRots(ang, cam->rot.f[2]);
    /* The nearer of the hero and what is in the hero's hand must not get into the view. */
    d1 = vec_distance_xy(pp, cp);
    if (d1 < vec_distance_xy(&g->items[0].moby->pos, cp)) {
        x = vec_distance_xy(pp, cp);
    } else {
        x = vec_distance_xy(&g->items[0].moby->pos, cp);
    }
    if (x < 0.77f) {
        /* Too close: move away from the hero, in or out depending on which side the camera looks to. */
        if (ang < 1.5707964f) {
            m->goal[ORBIT_DIST] -= 0.7f - x;
            *(int *)&n->dist_speed = 0;
        } else {
            m->goal[ORBIT_DIST] += 0.7f - x;
        }
    } else {
        m->goal[ORBIT_DIST] += n->dist_speed;
        n->dist_speed *= 0.97f;
    }
    qcopy(m->origin_goal, pw);
    return 0;
pos:
    m->roll = ((Moby *)t)->rot.x * 0.5f;
    m->goal[ORBIT_VIEW_PITCH] += (((Moby *)t)->rot.y - m->goal[ORBIT_VIEW_PITCH]) * 0.05f;
    qcopy(m->origin_goal, w);
    qcopy(m->origin.rot, &((Moby *)t)->rot);
one:
    return 1;
}
extern short camera_blend_phase[];
extern char mode6_orbit_initial_values[];
extern char mode6_orbit_spring_stiffness_values[];
extern char mode6_orbit_spring_damping_values[];

/* Cuts to the orbit camera around moby a, with no blend. Returns the camera. */
char *initialize_mode6_orbit_camera(char *a) {
    char *m = find_camera_record_by_id(CAMERA_ID_NO_SHAKE);
    OrbitCameraState *p;
    char *q;
    camera_blend_phase[0] = CAM_BLEND_NONE;
    SwitchCamera(m);
    update_orbit_camera_from_target_moby(m, a);
    p = ((OrbitCamObj *)m)->state;
    qcopy(&p->origin.pos, p->origin_goal);
    q = (char *)p->goal;
    copy_five_floats_with_rotation_offset(q, mode6_orbit_initial_values, 0.0f);
    copy_five_floats_with_rotation_offset(((OrbitCamObj *)m)->values, q, 0.0f);
    initialize_orbit_camera_state(m);
    p->origin_snap = 1;
    copy_five_floats_with_rotation_offset(p->stiffness, mode6_orbit_spring_stiffness_values, 0.0f);
    copy_five_floats_with_rotation_offset(p->damping, mode6_orbit_spring_damping_values, 0.0f);
    zero_five_words(p->max_speed);
    return m;
}

/* Lets go of camera m: with a blend when the hero is within 8 and 32 degrees of the view, with a cut otherwise. */
void select_camera_mode_by_hero_alignment_and_distance(char *m) {
    struct Hero *g = (struct Hero *)g_hero;
    CameraSystem *s = (CameraSystem *)((char *)&gCameraLvl);
    Moby *t = g->moby;
    float a = fast_atan2(t->pos.x - s->pos.f[0], t->pos.y - s->pos.f[1]);
    float b = FastDiffRots(s->rot.f[2], a);
    if (b < 0.55850536f && fast_vec_dist(&g->motion.pos, &s->pos) < 8.0f) {
        s->blend.next_kind = CAM_BLEND_LERP;
        ((Camera *)m)->transition_state = CAMERA_TRANSITION_BLEND;
        s->blend.lerp.pos_rate_cfg = 0.018f;
        s->blend.lerp.rot_rate_cfg = 0.018f;
    } else {
        ((Camera *)m)->transition_state = CAMERA_TRANSITION_CUT;
    }
    ((Camera *)m)->handoff_state = 0;
}
/* Starts an orbit camera around a point 2 above the hero, 4.64 away. */
void initialize_orbit_camera_from_hero(void *arg) {
    OrbitCamObj *a = arg;
    char *g = (char *)&((Hero *)g_hero)->motion;
    OrbitCameraState *p0 = a->state;
    OrbitCameraOrigin *q = &p0->origin;
    OrbitCameraState *p;
    qcopy(&q->pos, g);
    q->pos.f[2] += 2.0f;
    qcopy(p0->origin.rot, g + 0x10); /* HeroMotion.rot */
    p = a->state;
    qcopy(p->origin_goal, &q->pos);
    zero_five_words(p->goal);
    p->goal[ORBIT_DIST] = 4.639999866485596f;
    copy_five_floats_with_rotation_offset(a->values, p->goal, 0.0f);
    initialize_orbit_camera_state(a);
}
extern int g_current_level_index MACRO_ADDR;

/* Starts the target camera for what the hero swings from or is pulled to, with an orbit blend of 60 ticks. */
void initialize_target_tracking_camera(void *arg) {
    Camera *m = (Camera *)arg;
    struct Hero *g;
    int lvl0 = g_current_level_index;
    int lvl;
    TargetCameraFollow *p = &((TargetCameraState *)m->state_buf)->follow;
    float f;
    TargetCameraState *q, *r, *s19;
    float *t, *w;
    Camera *src;
    char *gg, *gg0;
    Hero *h;
    p->use_hero_moby_yaw = 0;
    f = 1.5f;
    /* Oltanis looks higher while the hero swings. */
    if (lvl0 == LEVEL_OLTANIS &&
        (h = (Hero *)g_hero, (unsigned)(h->state.current - HERO_STATE_GRAPPLE_SWING_ENTRY) < 2))
        p->look_height = 2.0f;
    else
        p->look_height = 1.5f;
    g = (struct Hero *)g_hero;
    p->unk48 = 0.20943951606750488f;
    p->unk58 = 0.001745329238474369f;
    p->unk5C = -0.004363323096185923f;
    *(int *)&p->hero_moby = *(int *)&g->moby;
    {
        float *q0 = &((TargetCameraState *)m->state_buf)->distance;
        q0[0] = 4.639999866485596f;
        q0[1] = 0.5f; /* unkA4 */
        q0[4] = 2.0f; /* height */
        q0[5] = 0.05f; /* unkB4 */
    }
    r = (TargetCameraState *)m->state_buf;
    r->unk18 = 0;
    r->unk10 = 0.01f;
    r->unk14 = 0.3f;
    r->unk1E = scale_ticks(0x78);
    r->unk1C = 0;
    clear_u64_value(r);
    q = (TargetCameraState *)m->state_buf;
    t = &q->view_turn;
    t[1] = 0.02f; /* unk34 */
    t[2] = 0.2f; /* unk38 */
    *(int *)&t[3] = 0; /* unk3C */
    *(int *)&q->view_turn = 0;
    s19 = (TargetCameraState *)m->state_buf;
    w = &s19->yaw;
    *(int *)&w[1] = 0; /* yaw_vel */
    gg0 = (char *)&gCameraLvl;
    /* It starts where the last camera was, so that it does not jump. */
    src = ((CameraSystem *)gg0)->previous;
    qcopy(&m->pos, &src->pos);
    qcopy(m->basis, src);
    qcopy(&m->basis[1], &src->basis[1]);
    qcopy(&m->basis[2], &src->basis[2]);
    qcopy(m->type_data, (char *)m);
    m->transition_state = CAMERA_TRANSITION_NONE;
    lvl = g->state.current;
    if ((unsigned)(lvl - HERO_STATE_GRAPPLE_SWING_ENTRY) < 2) {
        p->dir.f[0] = FastCos(g->swing_yaw);
        p->dir.f[1] = FastSin(g->swing_yaw);
        *(int *)&p->dir.f[2] = 0;
        s19->yaw = g->swing_yaw;
        ((int *)w)[2] = *(int *)&g->swing_target_moby; /* target */
    } else {
        FastVecSub(&p->dir, &((Moby *)g->grapple_target)->pos, &m->pos);
        *(int *)&p->dir.f[2] = 0;
        *(int *)&p->dir.f[3] = 0;
        vec_scale_to_length(&p->dir, &p->dir, 1.0f);
        s19->yaw = fast_atan2(p->dir.f[0], p->dir.f[1]);
        ((int *)w)[2] = *(int *)&g->grapple_target; /* target */
    }
    gg = (char *)&gCameraLvl;
    ((CameraSystem *)gg)->blend.next_kind = CAM_BLEND_ORBIT_HERO;
    ((CameraSystem *)gg)->blend.phase = CAM_BLEND_START;
    ((CameraSystem *)gg)->blend.orbit.frames = scale_ticks(0x3C);
}
typedef int OvlQuad_2ED320 __attribute__((mode(TI)));

extern Hero hero_2ED320 __asm__("D_0013F450");
extern CameraSystem cam_globals_2ED320 __asm__("D_L00_00166D80");
extern s32 current_level_2ED320 __asm__("D_0015EE84") MACRO_ADDR;
extern f32 g_frame_time MACRO_ADDR;
extern void ApproachValue_v(float, float, float *) __asm__("func_00214D28");

extern void normalize_2ED320(float, void *, void *) __asm__("func_L00_001FF4B0");
extern void FastVecScale_2ED320(float, void *, void *) __asm__("func_001F9C30");

extern int coll_sphere_2ED320(float, void *, int, int) __asm__("func_L00_001F10E0");

extern unsigned short *level_moby_groups[];
extern char *moby_array_start MACRO_ADDR;
extern OvlQuad_2ED320 collision_hit_point;
extern float rope_turn_k_2ED320 SDATA(D_L00_00161EA8);

/* Follow camera on a rope or a swing: eases the distance, height and lag toward the hero's rope state, turns the
   camera toward the next rope anchor the hero faces (the anchor's neighbour list, classes 0x323/0x2F6) or toward
   the hero's yaw, then places it behind the hero and pulls it in front of geometry. Adapted from Lombyte's project (GPL-3.0) for
   PAL: src/overlays/shared/gameplay/camera/follow_camera_update.c, FUN_L00_002ebe70. The moby list pointer
   D_L00_00160098 is MACRO_ADDR (retail loads it with its lui into one register). */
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
    OvlQuad_2ED320 *collision_position;
    unsigned short *neighbours;
    int i;

    /* The lower the hero hangs below the target, the farther back and higher the camera. */
    if (hero_2ED320.swing_target_moby != 0 && hero_2ED320.state.current == HERO_STATE_GRAPPLE_SWING_ENTRY) {
        fraction = ((Moby *)hero_2ED320.swing_target_moby)->pos.z - hero_2ED320.motion.pos.f[2];
        if (fraction > hero_2ED320.unk9A0)
            fraction = hero_2ED320.unk9A0;
        else if (fraction < 0.0f)
            fraction = 0.0f;
        fraction /= hero_2ED320.unk9A0;
        target = fraction + 3.65f;
        rate = fraction + fraction;
    } else {
        target = 4.64f;
        rate = 2.0f;
    }
    ApproachValue_v(target, g_frame_time * 8.0f,
                    &((TargetCameraState *)cam_globals_2ED320.current->state_buf)->distance);
    ApproachValue_v(rate, g_frame_time * 4.0f, &((TargetCameraState *)cam_globals_2ED320.current->state_buf)->height);
    if (current_level_2ED320 == LEVEL_OLTANIS && hero_2ED320.state.current == HERO_STATE_GRAPPLE_SWING_ENTRY)
        ApproachValue_v(rate + 0.25f, g_frame_time * 8.0f,
                        &((TargetCameraState *)cam_globals_2ED320.current->state_buf)->follow.look_height);
    else
        ApproachValue_v(rate - 0.5f, g_frame_time * 8.0f,
                        &((TargetCameraState *)cam_globals_2ED320.current->state_buf)->follow.look_height);

    if (hero_2ED320.state.current == HERO_STATE_GRAPPLE_SWING_ENTRY) {
        if ((current_level_2ED320 != LEVEL_OLTANIS && current_level_2ED320 != LEVEL_UMBRIS &&
             current_level_2ED320 != LEVEL_GASPAR) ||
            (hero_2ED320.swing_target_moby != 0 &&
             *(unsigned char *)((char *)hero_2ED320.swing_target_moby + 0x21) == 255)) {
            *angle = rope_spring_turn(angle + 1, *angle, hero_2ED320.motion.rot.f[2], 0.00125f, 0.175f, 0.0f);
        } else {
            chosen = 0;
            turn = angle + 1;
            best = 1000.0f;
            current_target = (char *)hero_2ED320.swing_target_moby;
            /* FAKEMATCH: a dead compare with 10.0f loads that constant early, which fixes the
             * register order of the loop constants and of turn. */
            if (target == 10.0f) {
            }
            /* The targets of one chain share a group: turn toward the next one the hero faces, the near ones and those
               straight ahead first. */
            neighbours = level_moby_groups[*(unsigned char *)(current_target + 0x21)];
            if (neighbours != 0) {
                do {
                    candidate = moby_array_start + (*neighbours & 0x7fff) * 0x100;
                    if (candidate != current_target &&
                        (((Moby *)candidate)->oclass == MOBY_CLASS_SWINGSHOT_SWINGING_VERSATARGET ||
                         ((Moby *)candidate)->oclass == MOBY_CLASS_SWINGSHOT_VERSATARGET)) {
                        FastVecSub(offset, &((Moby *)candidate)->pos, &((Moby *)current_target)->pos);
                        normalize_2ED320(1.0f, direction, offset);
                        aim[0] = FastCos(hero_2ED320.motion.rot.f[2]);
                        aim[1] = FastSin(hero_2ED320.motion.rot.f[2]);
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
                *angle = rope_spring_turn(turn, *angle, fast_atan2(offset[0], offset[1]), 0.00125f, 0.175f, 0.0f);
            } else if (follow->use_hero_moby_yaw == 1)
                *angle = rope_spring_turn(turn, *angle, follow->hero_moby->rot.z, 0.00125f, 0.175f, 0.0f);
            else
                *angle = rope_spring_turn(turn, *angle, hero_2ED320.motion.rot.f[2], 0.00125f, 0.175f, 0.0f);
        }
    } else if (hero_2ED320.state.current == HERO_STATE_APPROACH_TARGET_MOBY) {
        if (follow->use_hero_moby_yaw == 1)
            *angle = rope_spring_turn(angle + 1, *angle, follow->hero_moby->rot.z, rope_turn_k_2ED320, 0.175f, 0.0f);
        else
            *angle = rope_spring_turn(angle + 1, *angle, hero_2ED320.motion.rot.f[2], rope_turn_k_2ED320, 0.175f, 0.0f);
    }
    follow->dir.f[0] = FastCos(*angle);
    follow->dir.f[1] = FastSin(*angle);
    *(int *)&follow->dir.f[2] = 0;
    follow->dir.f[3] = follow->dir.f[2];
    normalize_2ED320(-*distance, position, &follow->dir);
    position[2] += distance[4]; /* height */
    FastVecAdd(position, position, &hero_2ED320.motion.pos);
    /* Something is in the way: stop 0.5 short of it, then push the eye out of any wall, five times at most. */
    if (coll_line(&cam->pos, position, 0x12, 0, 0) != 0) {
        FastVecSub(offset, &collision_hit_point, &cam->pos);
        collision_position = &collision_hit_point;
        length = FastVecLength(offset);
        if (length > 0.5f) {
            FastVecScale_2ED320((length - 0.5f) / length, offset, offset);
            FastVecAdd(position, &cam->pos, offset);
            for (i = 0; i < 5; i++) {
                if (coll_sphere_2ED320(0.75f, position, 0, 0) != 0)
                    qcopy(position, collision_position + 1);
                else
                    break;
            }
        }
        qcopy(&cam->pos, position);
        FastVecSub(offset, &hero_2ED320.motion.pos, &cam->pos);
        *angle = fast_atan2(offset[0], offset[1]);
        *(int *)(angle + 1) = 0;
    } else
        qcopy(&cam->pos, position);
}

extern char camera_view_up_axis[] NOT_SDA;
/* Turns the view a step toward a point above the hero. While the hero is pulled in, the step grows to the whole turn
   over about a second. Otherwise a spring makes it. */
void turn_camera_view_toward_hero(Camera *m) {
    TargetCameraState *p = (TargetCameraState *)m->state_buf;
    TargetCameraFollow *q = &p->follow;
    char *g = (char *)&hero_pos;
    float a[4];
    float b[4];
    float c[4];
    float ang;
    float t;
    float *s = &p->view_turn;
    qcopy(a, g);
    a[2] += q->look_height;
    FastVecSub(b, a, &m->pos);
    vec_scale_to_length(b, b, 1.0f);
    t = 1.5707964f - FastArcSin(FastVecDot(b, m->basis));
    /* KEPT: g + 0x2004 is g_hero.state.current, read from the position pointer as retail does. */
    if (*(int *)(g + 0x2004) == HERO_STATE_APPROACH_TARGET_MOBY) {
        *s = *s + 0.017f;
        if (*s > 1.0f)
            *s = 1.0f;
        ang = t * *s;
    } else {
        ang = rope_spring_turn(s, 0.0f, t, 0.02f, 0.175f, 0.0f);
    }
    FastVecCross(c, b, m->type_data);
    build_look_at_matrix(m->basis, m->type_data, c, ang);
    vec_scale_to_length(m->type_data, m, 1.0f);
    qcopy(m->basis, m->type_data);
    FastVecCross(&m->basis[1], m, camera_view_up_axis);
    vec_scale_to_length(&m->basis[1], &m->basis[1], 1.0f);
    FastVecCross(&m->basis[2], &m->basis[1], m);
}
/* Two stripped store-word slots; InitCamera_7 begins at +0x10 and is
 * an independent placement of the existing return-zero noop_callback_l. */
LINKER_REMNANT("asm/overlays", func_L00_002EDB58);
extern char player_camera_c[] __asm__("D_L00_00166D80");
extern Hero hero __asm__("D_0013F450");

/* The target camera's update hook. It only looks for a new target while the hero swings (0x2C) or is pulled
   (0x24 to 0x26). */
void update_target_tracking_camera(char *m) {
    Hero *b = &hero;
    Camera *cam = (Camera *)m;
    float *state_yaw = &((TargetCameraState *)cam->state_buf)->yaw;
    int hero_state = b->state.current;
    char *camera_position;
    int x, y;
    if (hero_state == HERO_STATE_GRAPPLE_SWING_ENTRY) {
        camera_position = (char *)&cam->pos;
        x = ((int *)state_yaw)[2]; /* target */
        y = (int)((void *)b->swing_target_moby);
    } else {
        camera_position = (char *)&cam->pos;
        if ((unsigned)(hero_state - HERO_STATE_GRAPPLE_TARGET_ENTRY) >= 3)
            goto done;
        x = ((int *)state_yaw)[2]; /* target */
        y = (int)((void *)b->grapple_target);
    }
    /* A new target: start over, with this view as the one to blend from. */
    if (x != y) {
        CameraSystem *g = (CameraSystem *)player_camera_c;
        Camera *r = g->previous;
        qcopy(&r->pos, camera_position);
        qcopy(r, m);
        qcopy(&r->basis[1], &cam->basis[1]);
        qcopy(&r->basis[2], &cam->basis[2]);
        initialize_target_tracking_camera(m);
        g->blend.orbit.frames = scale_ticks(0x2D);
    }
done:
    RefreshPointLight((int)m);
    resolve_camera_movement_collisions(camera_position, 0.5f);
    ((TargetCameraState *)cam->state_buf)->follow.use_hero_moby_yaw = 0;
}
/* Hands the view to the next camera once the hero no longer asks for this one. A falling hero keeps it. */
void conditionally_set_camera_state_three(char *a) {
    struct Hero *g = (struct Hero *)g_hero;
    if (g->unk2284 != ((Camera *)a)->id && g->state.current != HERO_STATE_FALL) {
        ((Camera *)a)->handoff_state = 0;
        ((Camera *)a)->transition_state = CAMERA_TRANSITION_HANDOFF;
    }
}
/* The volumes of one volume camera: it is active while the hero is inside any of them. Below 0 is none. */
typedef struct VolumeCameraVolumes {
    s32 sphere; /* 0x08 */
    s32 clip_volume; /* 0x0C */
    s32 cylinder; /* 0x10 */
} VolumeCameraVolumes;

/* How a swing camera behaves (SwingCameraParams.type). Only what the code here shows. */
enum SwingCameraType {
    SWING_CAMERA_FOLLOW_PATH = 2, /* only while the hero follows a path */
    SWING_CAMERA_INSTANT = 3, /* turns in one tick */
    SWING_CAMERA_CUT = 5, /* puts the follow camera in place at once */
    SWING_CAMERA_VEHICLE = 11 /* only in vehicle mode 2 */
};

/* The level's parameters of a swing camera. Angles are in degrees. */
typedef struct {
    f32 swing; /* 0x00: how far to turn */
    u8 pad04[4];
    VolumeCameraVolumes volumes; /* 0x08 */
    s32 path; /* 0x14: a closed path the hero has to be inside of; below 0 is none */
    u8 pad18[8];
    f32 pitch; /* 0x20 */
    f32 distance; /* 0x24: 0 keeps the follow camera's own, as for the next two */
    f32 height; /* 0x28 */
    union {
        s16 s;
        u16 u;
    } type; /* 0x2C: enum SwingCameraType */
    s16 timer; /* 0x2E: frames it has been active */
    f32 offset_scale; /* 0x30 */
    s16 keep_orbit_clamp; /* 0x34 */
    s16 check_yaw; /* 0x36: nonzero ends it when the view is 80 degrees or more off */
    f32 lateral_stiffness; /* 0x38 */
    f32 lateral_damping; /* 0x3C */
    f32 start_lateral_stiffness; /* 0x40: what the follow camera had before */
    f32 start_lateral_damping; /* 0x44 */
    s16 l_buttons_end; /* 0x48: 1 makes it run once only; nonzero lets L1 or L2 end type 5 */
    s16 done; /* 0x4A: it has run and ended */
    s32 clip_volume2; /* 0x4C */
    f32 unk50; /* 0x50: angle for set_follow_camera_angle_1cc */
    s16 set_flag1; /* 0x54: sets bit 1 of the follow camera's flags */
    s16 set_flag0; /* 0x56: sets bit 0 */
} SwingCameraParams;

/* The level's parameters of an aim camera, which stands still and looks at the hero. */
typedef struct {
    u8 pad00[8];
    VolumeCameraVolumes volumes; /* 0x08 */
    u8 pad14[0xC];
    s32 timer; /* 0x20: frames it has been active */
    s16 keep_orbit_clamp; /* 0x24 */
    s16 done; /* 0x26: the hero has left it, so it does not come back */
    f32 unk28; /* 0x28: angle for set_follow_camera_angle_1cc, in degrees */
    f32 angle; /* 0x2C: pitch, in radians */
    u8 pad30[4];
    s32 need_still; /* 0x34: nonzero waits until the follow camera has stopped */
    f32 distance; /* 0x38: worked out from its place when it starts, as are the next two */
    f32 height; /* 0x3C */
    f32 offset_scale; /* 0x40 */
    s16 not_in_mode_1; /* 0x44: nonzero: not in vehicle mode 1 */
    s16 only_in_mode_1; /* 0x46: nonzero: only in vehicle mode 1 */
} AimCameraParams;

/* A row of the level's camera table (CameraDef), with the fields a volume camera uses. */
typedef struct {
    f32 pos[3]; /* 0x00 */
    u8 pad0C[0xC];
    f32 yaw; /* 0x18 */
    void *params; /* 0x1C */
} VolumeCameraDef;

extern u8 *g_current_follow_cam_r2[] __asm__("D_L00_00166F00");
extern u8 *camera_descriptors_r2 __asm__("D_L00_0015F050") MACRO_ADDR;
extern u8 *toad_paths[];
extern s32 hero_requested_camera_mode[];

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002ec7e8. */
/* Whether the hero is where swing camera cam works. Only the camera behind the hero can be swung. */
s32 volume_camera_swing_active(Camera *cam) {
    SwingCameraParams *params;
    s32 always = 0; /* it started on a path or by request, and lasts until that ends */
    u16 w;

    params = ((VolumeCameraDef *)&camera_descriptors_r2[cam->def_index * sizeof(VolumeCameraDef)])->params;
    if (((Camera *)g_current_follow_cam_r2[0])->id != CAMERA_ID_BEHIND_HERO) {
        return 0;
    }
    w = params->type.u;
    if (params->type.s == SWING_CAMERA_FOLLOW_PATH && hero_control_mode[0] == HERO_MODE_FOLLOW_PATH &&
        params->timer > 0) {
        always = 1;
    } else if ((s16)w == 4 && hero_requested_camera_mode[0] == 3) {
        always = 0 < params->timer;
    }
    if (params->volumes.clip_volume >= 0 &&
        (always || is_point_inside_clip_volume(&hero_pos[0], params->volumes.clip_volume)))
        return 1;
    if (params->clip_volume2 >= 0 && (always || is_point_inside_clip_volume(&hero_pos[0], params->clip_volume2)))
        return 1;
    if (params->volumes.cylinder >= 0 &&
        (always || test_point_in_transformed_unit_cylinder(&hero_pos[0], params->volumes.cylinder)))
        return 1;
    if (params->volumes.sphere >= 0 &&
        (always || test_point_in_transformed_unit_sphere(&hero_pos[0], params->volumes.sphere)))
        return 1;
    if (params->path >= 0 &&
        (always || point_in_path_xy(&hero_pos[0], toad_paths[params->path] + 0x10, *(s32 *)toad_paths[params->path])))
        return 1;
    return 0;
}
typedef float CameraVec[4] __attribute__((aligned(16)));

typedef struct {
    f32 focus[4];
    f32 velocity[4];
    u8 pad60[0x20];
    f32 look_target[4];
    f32 eye[4];
    f32 offset[4];
    f32 lateral_ease[4];
    f32 up_ease[4];
    f32 unkD0[4];
    u8 padE0[0x10];
    f32 look_height;
    u8 padF4[0x22];
    u8 blending_in;
    u8 pad117;
    s16 blend_timer;
    u8 pad11A[2];
    f32 lateral_stiffness;
    f32 lateral_damping;
    f32 up_stiffness;
    f32 up_damping;
    u8 pad12C[4];
} FollowCamBlock;
typedef struct {
    u8 pad1A8[8];
    f32 unk1B0;
    u8 pad1B4[4];
    s32 flags;
} FollowCamFlags;
typedef struct {
    u8 pad1D0[0x20];
    f32 unk1F0[4];
    f32 unk200;
    u8 pad204[8];
} FollowCamSnap;
typedef struct {
    f32 unk130[4];
    f32 unk140[4];
    u8 pad150[0xC];
    f32 unk15C;
    f32 distance;
    f32 unk164;
    u8 pad168[0x40];
    FollowCamFlags ctl;
    u8 pad1BC[0x10];
    f32 unk1CC;
    FollowCamSnap snap;
    f32 zoom_scale;
    f32 zoom;
    f32 zoom_range;
    u8 pad218[0xE];
    s16 unk226;
    u8 pad228[4];
    f32 unk22C;
    s32 mode;
} FollowCamTail;
typedef struct {
    u8 pad20[2];
    s16 unk22;
    f32 look_height;
    f32 distance;
    f32 unk2C;
    f32 unk30;
    f32 unk34;
    f32 unk38;
    u8 pad3C[4];
} FollowCamReset;
typedef struct FollowCamState {
    f32 position[4];
    s16 unk10;
    u8 pad12[0xE];
    FollowCamReset reset;
    FollowCamBlock follow;
    FollowCamTail tail;
} FollowCamState;
/* A camera slot whose state is the follow camera's (Camera in structs/camera.h). */
struct UpdateCam {
    u8 pad0[0x30];
    Vec4f pos;
    u8 pad40[0x24];
    f32 prev_pos[3];
    void *saved_state;
    u8 pad74[0x10];
    s16 descriptor_index;
    s16 id;
    u8 pad88[0x14];
};
#define FOLLOW_CAM_STATE(cam) ((FollowCamState *)(cam)->saved_state)
typedef struct {
    u8 pad0[0x100];
    f32 analog[4];
} PadSt;

extern char *camera_descriptors MACRO_ADDR;
extern float camera_yaw MACRO_ADDR;
extern float camera_view_field_a4;

#define DEG_TO_RAD 0.017453292f

#define pad_held_r ((s32 *)(&D_0013CBE0))
#define controller_state (*(PadSt *)(&g_controller_state))

extern void Cam_SetDistanceGoal_v(s32, f32, f32) __asm__("func_L00_002E9900");

/* One frame of a swing camera: while the hero is in its volume, turns the follow camera to the angle, distance and
   height the level gives, and lets go of it after that. */
void volume_camera_swing(char *arg) {
    struct UpdateCam *cam = (struct UpdateCam *)arg;
    CameraVec dir;
    SwingCameraParams *params;
    struct UpdateCam *rec;
    Vec4f *pos;
    FollowCamState *rig;
    FollowCamState *state;
    FollowCamBlock *follow;
    FollowCamTail *tail;
    FollowCamSnap *snap;
    FollowCamReset *reset;
    s32 at_end;
    f32 total;
    f32 swing;
    f32 t;

    params = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].params;
    if (params->type.s == 8 && FOLLOW_CAM_STATE(((struct UpdateCam *)g_current_follow_cam))->tail.mode == 0) {
        return;
    }
    if (params->type.s == 6 && FOLLOW_CAM_STATE(((struct UpdateCam *)g_current_follow_cam))->tail.mode != 0) {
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
    if (params->check_yaw != 0 &&
        FastDiffRots(((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].yaw, camera_yaw) >= 1.3962634f) {
        goto stop;
    }
    if (params->l_buttons_end != 0 && params->type.s == SWING_CAMERA_CUT && (pad_held_r[0] & (PAD_L2 | PAD_L1))) {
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
        CameraSystem *g = (CameraSystem *)((u8 *)&gCameraLvl);
        params->start_lateral_stiffness = FOLLOW_CAM_STATE(*(struct UpdateCam **)&g->current)->follow.lateral_stiffness;
        params->start_lateral_damping = FOLLOW_CAM_STATE(*(struct UpdateCam **)&g->current)->follow.lateral_damping;
    }
    /* KEPT: type and timer are tested as one word, so this is type 5 on its first frame. */
    if (*(s32 *)&params->type == SWING_CAMERA_CUT) {
        *(s32 *)&params->swing = 0;
        rec = ((struct UpdateCam *)g_current_follow_cam);
        rig = FOLLOW_CAM_STATE(rec);
        follow = &rig->follow;
        tail = &rig->tail;
        snap = &rig->tail.snap;
        state = rig;
        reset = &state->reset;
        vec_scale_to_length(tail->unk130, tail->unk130, params->distance);
        tail->unk15C = params->distance;
        tail->distance = params->height;
        follow->look_height = params->offset_scale;
        qcopy(state->tail.unk140, tail->unk130);
        FastVecScale(dir, (hero_globals_base + 0x10AD), -tail->distance);
        pos = &rec->pos;
        FastVecAdd(state->follow.eye, (hero_globals_base + 0xE9D), dir);
        FastVecAdd(pos, state->follow.eye, tail->unk130);
        FastVecScale(dir, (hero_globals_base + 0x10AD), -follow->look_height);
        FastVecAdd(state->follow.look_target, (hero_globals_base + 0xE9D), dir);
        qcopy(state->follow.unkD0, state->follow.look_target);
        qcopy(follow->focus, (hero_globals_base + 0xE9D));
        qcopy(state->follow.offset, follow->focus);
        qcopy(state->position, pos);
        qcopy(state->tail.snap.unk1F0, pos);
        snap->unk200 = tail->unk15C - FastVecLength(tail->unk130);
        *(s32 *)&reset->unk34 = 0;
        reset->look_height = follow->look_height;
        {
            f32 zero = reset->unk34;
            f32 distance = tail->distance;
            reset->distance = distance;
            reset->unk38 = zero;
            reset->unk30 = zero;
            reset->unk2C = zero;
        }
    }
    /* The turn takes 200 ticks. The types differ in what happens after that, and in what cuts it short. */
    at_end = 0;
    total = IntToFloat(scale_ticks(200));
    params->timer++;
    if (params->type.s == 10) {
        set_follow_camera_blend_output_flags();
        FOLLOW_CAM_STATE(((struct UpdateCam *)g_current_follow_cam))->tail.mode = 0x14D;
    }
    if (params->type.s == SWING_CAMERA_VEHICLE) {
        set_follow_camera_blend_output_flags();
        FOLLOW_CAM_STATE(((struct UpdateCam *)g_current_follow_cam))->tail.mode = 2;
    }
    if (params->type.s == SWING_CAMERA_FOLLOW_PATH || params->type.s == 4) {
        {
            FollowCamFlags *ctl = &FOLLOW_CAM_STATE(((struct UpdateCam *)g_current_follow_cam))->tail.ctl;
            ctl->flags |= 3;
        }
        if (params->timer > scale_ticks(200)) {
            at_end = 1;
            params->timer = scale_ticks(200);
        }
        set_follow_camera_flag_226();
    } else if (params->type.s == 1 || params->type.s == 7 || params->type.s == 10 || params->type.s == 9) {
        /* The player moves the camera: skip to the end, and stop pushing until 400 ticks. */
        PadSt *pad = &controller_state;
        if (pad->analog[0] != 0.0f || pad->analog[1] != 0.0f) {
            params->timer = scale_ticks(200);
        }
        if (params->timer >= scale_ticks(200)) {
            at_end = 1;
            if (camera_view_field_a4 > 0.0f) {
                params->timer = scale_ticks(200);
            }
        }
        if (params->timer >= scale_ticks(400)) {
            at_end = 0;
            params->timer = 1;
        }
    } else if (params->type.s == SWING_CAMERA_INSTANT) {
        total = IntToFloat(scale_ticks(1));
        if (params->timer > scale_ticks(1)) {
            at_end = 1;
            params->timer = scale_ticks(1);
        }
    } else {
        if (params->timer > scale_ticks(200)) {
            at_end = 1;
            params->timer = scale_ticks(200);
        }
    }
    dir[0] = FastCos(((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].yaw);
    dir[1] = FastSin(((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].yaw);
    *(s32 *)&dir[2] = 0;
    swing = params->swing * DEG_TO_RAD * (params->timer / total);
    if ((params->type.s != 1 && params->type.s != 7 && params->type.s != 9) || at_end == 0) {
        set_follow_camera_angle_blend_from_direction(dir, swing, params->pitch * DEG_TO_RAD);
    }
    if (params->distance != 0.0f) {
        if (params->type.s == 6 || params->type.s == 8) {
            Cam_SetDistanceGoal_v(0, params->distance, 0.002f);
            set_follow_camera_float_22c(params->distance + 1.36f);
        } else {
            Cam_SetDistanceGoal_v(0, params->distance, 0.003f);
            set_follow_camera_flag_226();
        }
    }
    if (params->height != 0.0f) {
        if (params->type.s == 6 || params->type.s == 8) {
            follow_camera_set_height(params->height, 0.002f);
        } else {
            follow_camera_set_height(params->height, 0.003f);
        }
    }
    if (params->offset_scale != 0.0f) {
        if (params->type.s == 6 || params->type.s == 8) {
            follow_camera_set_offset_scale(0, params->offset_scale, 0.002f);
        } else {
            follow_camera_set_offset_scale(0, params->offset_scale, 0.005f);
        }
    }
    if (params->unk50 != 0.0f) {
        set_follow_camera_angle_1cc(params->unk50 * DEG_TO_RAD);
    }
    if (params->set_flag1 != 0) {
        {
            FollowCamFlags *ctl = &FOLLOW_CAM_STATE(((struct UpdateCam *)g_current_follow_cam))->tail.ctl;
            ctl->flags |= 2;
        }
    }
    if (params->set_flag0 != 0) {
        {
            FollowCamFlags *ctl = &FOLLOW_CAM_STATE(((struct UpdateCam *)g_current_follow_cam))->tail.ctl;
            ctl->flags |= 1;
        }
    }
    if (params->keep_orbit_clamp == 0) {
        set_follow_camera_orbit_clamp_mode(0);
    }
    /* The side spring eases to its new values over 120 ticks. */
    if (params->lateral_stiffness != 0.0f || params->lateral_damping != 0.0f) {
        if (params->timer >= scale_ticks(120)) {
            follow_camera_set_lateral_spring(params->lateral_stiffness, params->lateral_damping);
        } else {
            t = params->timer / IntToFloat(scale_ticks(120));
            follow_camera_set_lateral_spring(
                params->start_lateral_stiffness + (params->lateral_stiffness - params->start_lateral_stiffness) * t,
                params->start_lateral_damping + (params->lateral_damping - params->start_lateral_damping) * t);
        }
    }
    if (params->type.s == 1 || params->type.s == 7 || params->type.s == 10) {
        set_follow_camera_flag_226();
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.01f, 0.2f);
    }
}
/* A swing camera's check hook. It always answers 0: it never becomes current, it only steers the follow camera. */
int volume_camera_swing_check(char *m) {
    struct UpdateCam *cam = (struct UpdateCam *)m;
    SwingCameraParams *params = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].params;
    short k;
    if (params->l_buttons_end == 1 && params->done != 0)
        return 0;
    if (params->type.s == SWING_CAMERA_VEHICLE && hero_vehicle_mode != 2)
        return 0;
    k = params->type.u;
    if (k == 1 || k == 10) {
        /* These do not start in the air, except on Oltanis in camera mode 13. */
        if (params->timer == 0) {
            struct Hero *hero_data = (struct Hero *)g_hero;
            if (hero_data->frames_off_ground.s != 0) {
                if (*(int *)&g_current_level_index != LEVEL_OLTANIS)
                    return 0;
                if (hero_data->unk2284 != 13)
                    return 0;
            }
        }
    }
    if ((short)params->type.u == SWING_CAMERA_FOLLOW_PATH && *(int *)(&hero_control_mode) != HERO_MODE_FOLLOW_PATH) {
        params->timer = 0;
    } else {
        volume_camera_swing(m);
    }
    return 0;
}

/* g_hero.vehicle_mode, read from the hero globals as retail does. */
#define HERO_GLOBALS_VEHICLE_MODE (((u8 *)hero_globals_base)[0x2EC1])

/* Whether the hero is where aim camera arg works. Outside all its volumes it is marked as done. */
int volume_camera_aim_active(void *arg) {
    struct UpdateCam *cam = arg;
    struct UpdateCam *rec = (struct UpdateCam *)g_current_follow_cam;
    AimCameraParams *params = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].params;
    FollowCamState *state = rec->saved_state;
    FollowCamTail *tail = &state->tail;
    FollowCamFlags *ctl = &state->tail.ctl;
    if (rec->id != CAMERA_ID_BEHIND_HERO)
        return 0;
    if (params->only_in_mode_1 != 0 && HERO_GLOBALS_VEHICLE_MODE != 1)
        return 0;
    if (params->not_in_mode_1 != 0 && HERO_GLOBALS_VEHICLE_MODE == 1)
        return 0;
    if (params->need_still != 0) {
        float c = 0.01f;
        if (absolute_float(tail->unk164) > c)
            return 0;
        if (absolute_float(ctl->unk1B0) > c)
            return 0;
    }
    if (params->volumes.clip_volume >= 0) {
        if (is_point_inside_clip_volume((char *)&hero_pos, params->volumes.clip_volume) != 0)
            return 1;
    }
    if (params->volumes.cylinder >= 0) {
        if (test_point_in_transformed_unit_cylinder((char *)&hero_pos, params->volumes.cylinder) != 0)
            return 1;
    }
    if (params->volumes.sphere >= 0) {
        if (test_point_in_transformed_unit_sphere((float *)(&hero_pos), params->volumes.sphere) != 0)
            return 1;
    }
    params->done = 1;
    return 0;
}
/* One frame of an aim camera: while the hero is in its volume, holds the follow camera at this camera's place. L1 or L2
   ends it. */
void volume_camera_aim(void *cam_) {
    struct UpdateCam *cam = cam_;
    CameraVec pos;
    CameraVec to_pos;
    CameraVec gravity_offset;
    CameraVec level;
    AimCameraParams *params;
    struct UpdateCam *rec;
    Vec4f *rec_pos;
    FollowCamState *rig;
    FollowCamState *state;
    FollowCamBlock *follow;
    FollowCamTail *tail;
    FollowCamSnap *snap;
    FollowCamReset *reset;
    f32 up;
    f32 angle;

    params = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].params;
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
            pos[0] = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].pos[0];
            pos[1] = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].pos[1];
            pos[2] = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].pos[2];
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
        if (absolute_float(angle) == 1.5707964f) {
            *(s32 *)&params->offset_scale = 0;
        } else {
            params->offset_scale = params->height - params->distance * (FastSin(angle) / FastCos(angle));
        }
        rec = (struct UpdateCam *)g_current_follow_cam;
        rig = (FollowCamState *)rec->saved_state;
        rec_pos = &rec->pos;
        follow = &rig->follow;
        tail = &rig->tail;
        snap = &rig->tail.snap;
        state = rig;
        reset = &state->reset;
        qcopy(rec_pos, pos);
        tail->unk15C = params->distance;
        tail->distance = params->height;
        follow->look_height = params->offset_scale;
        FastVecScale(gravity_offset, ((Hero *)g_hero)->gravity_dir.f, -tail->distance);
        FastVecAdd(state->follow.eye, &((Hero *)g_hero)->motion.pos, gravity_offset);
        FastVecSub(tail->unk130, pos, state->follow.eye);
        qcopy(state->tail.unk140, tail->unk130);
        FastVecScale(gravity_offset, ((Hero *)g_hero)->gravity_dir.f, -follow->look_height);
        FastVecAdd(state->follow.look_target, &((Hero *)g_hero)->motion.pos, gravity_offset);
        qcopy(state->follow.unkD0, state->follow.look_target);
        qcopy(follow->focus, &((Hero *)g_hero)->motion.pos);
        qcopy(state->follow.offset, follow->focus);
        qcopy(state->position, rec_pos);
        qcopy(state->tail.snap.unk1F0, rec_pos);
        *(s32 *)&snap->unk200 = 0;
        *(s32 *)&reset->unk34 = 0;
        reset->look_height = follow->look_height;
        {
            f32 zero = reset->unk34;
            f32 distance = tail->distance;
            reset->distance = distance;
            reset->unk22 = 0;
            reset->unk38 = zero;
            reset->unk30 = zero;
            reset->unk2C = zero;
        }
    }
    params->timer += 1;
    if (scale_ticks(200) < params->timer) {
        params->timer = scale_ticks(200);
    }
    if (params->distance != 0.0f) {
        Cam_SetDistanceGoal_v(0, params->distance, 0.003f);
        set_follow_camera_flag_226();
    }
    if (params->height != 0.0f) {
        follow_camera_set_height(params->height, 0.003f);
    }
    if (params->offset_scale != 0.0f) {
        follow_camera_set_offset_scale(0, params->offset_scale, 0.005f);
    }
    if (params->unk28 != 0.0f) {
        set_follow_camera_angle_1cc(params->unk28 * DEG_TO_RAD);
    }
    if (params->keep_orbit_clamp == 0) {
        set_follow_camera_orbit_clamp_mode(0);
    }
}
extern int cinematic_mode MACRO_ADDR;
/* An aim camera's check hook. It always answers 0: it never becomes current, it only steers the follow camera. */
int volume_camera_check(char *a) {
    struct UpdateCam *cam = (struct UpdateCam *)a;
    AimCameraParams *params = ((VolumeCameraDef *)camera_descriptors)[cam->descriptor_index].params;
    if (params->done != 0)
        return 0;
    /* A cinematic must not use the camera up: it starts fresh after it. */
    if (cinematic_mode != 0) {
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
    s32 lo; /* 0x04: lower bound of the random timer span */
    s32 hi; /* 0x08: upper bound of the random timer span */
    s32 timer; /* 0x0C: frames until the next playback */
    s32 h; /* 0x10: voice handle of the playing sound, -1 when none */
} SoundEmitterPlayback;

/* A place in the level that plays a sound again and again. */
typedef struct SoundEmitter {
    u8 pad_00[0x8];
    SoundEmitterPlayback *playback; /* 0x08 playback state */
    f32 range; /* 0x0C how far it is heard, or half the size of its box */
    f32 basis[3][4]; /* 0x10 rows that turn the random offset into world space */
    f32 pos[4]; /* 0x40 emitter position */
    f32 inv_basis[3][4]; /* 0x50 rows that turn the listener delta into emitter space */
} SoundEmitter;

/* The level's table of sounds. */
typedef struct {
    u8 pad00[0x18];
    u8 unk18; /* 0x18: nonzero plays the sound with flag 4 */
    u8 pad19[7];
} LevelSoundSlot;
extern u8 g_debug_camera_r2[] __asm__("D_L00_00166EC0");
extern VoicePoolRow voice_pool[];
extern LevelSoundSlot *level_sound_slots MACRO_ADDR;

s32 func_L00_0028F0B0_EEE00(s32, s32, void *, s32) __asm__("func_L00_0028F0B0");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002e9010.c, FUN_L00_002ed950. */
/* Plays an emitter's sound while the view is in range, with a random wait between two, and stops it out of range. */
void update_sound_emitter_playback_by_distance(u8 *m) {
    SoundEmitterPlayback *s = ((SoundEmitter *)m)->playback;
    f32 d, r;
    if (s->snd < 0)
        return;
    d = fast_vec_dist(g_debug_camera_r2, ((SoundEmitter *)m)->pos);
    r = ((SoundEmitter *)m)->range;
    if (d < r) {
        VoicePoolRow *e = ((VoicePoolRow *)((u8 *)voice_pool + (s->h) * 0x70));
        s32 fl = 0;
        s32 four = 4;
        if (level_sound_slots[s->snd].unk18)
            fl = four;
        if (e->reserved8C == m && e->state)
            return;
        if (!fast_dec_timer(&s->timer))
            return;
        s->h = func_L00_0028F0B0_EEE00(s->snd, fl, m, 0x400);
        if (s->hi > 0) {
            s->timer = scale_ticks(s->lo + random_integer_below(s->hi - s->lo)) * 60.0f;
        }
    } else if (r + 1.0f < d) {
        /* The extra 1 stops it from starting and stopping at the edge. */
        s32 h = s->h;
        if (h != -1) {
            VoicePoolRow *e = ((VoicePoolRow *)((u8 *)voice_pool + (h) * 0x70));
            if (e->reserved8C == m && e->state)
                Sound_StopSlot(h);
        }
        s->h = -1;
    }
}
extern float g_debug_camera[];

typedef struct {
    f32 f[4];
} V_2edad8;

/* One 0x70-byte entry of the sound slot table at hero_globals_base + 0x1D. */
typedef struct SoundSlot {
    u8 pad_00[0x74];
    u8 flag74; /* 0x74 nonzero while the slot is active */
    u8 pad_75[0x8C - 0x75];
    char *owner; /* 0x8C emitter that started the sound */
    f32 pos[4]; /* 0x90 world position of the playing sound */
} SoundSlot;

/* Plays an emitter's sound at a random place in its box while the view is inside the box, with a random wait between
   two. */
void update_sound_emitter_playback_at_random_position(char *m) {
    V_2edad8 reference_position_delta;
    V_2edad8 uniform_range_vector;
    V_2edad8 transformed_reference_position_delta;
    V_2edad8 b;
    V_2edad8 r;
    SoundEmitterPlayback *playback_state = ((SoundEmitter *)m)->playback;
    SoundSlot *sound_slot_entry;
    float *p;
    {
        f32 g = ((SoundEmitter *)m)->range;
        uniform_range_vector.f[0] = g;
        uniform_range_vector.f[1] = g;
        uniform_range_vector.f[2] = g;
    }
    FastVecSub(reference_position_delta.f, g_debug_camera, ((SoundEmitter *)m)->pos);
    reference_position_delta.f[3] = 0;
    transform_vector_by_basis(transformed_reference_position_delta.f, reference_position_delta.f,
                              ((SoundEmitter *)m)->inv_basis);
    transform_vector_by_basis(b.f, uniform_range_vector.f, ((SoundEmitter *)m)->inv_basis);
    if (!(absolute_float(transformed_reference_position_delta.f[0]) <= absolute_float(b.f[0]) + 1.0f))
        return;
    if (!(absolute_float(transformed_reference_position_delta.f[1]) <= absolute_float(b.f[1]) + 1.0f))
        return;
    if (!(absolute_float(transformed_reference_position_delta.f[2]) <= absolute_float(b.f[2]) + 1.0f))
        return;
    sound_slot_entry = (SoundSlot *)((u8 *)hero_globals_base + 0x1D + playback_state->h * 0x70);
    if (sound_slot_entry->owner == m && sound_slot_entry->flag74 != 0)
        return;
    if (fast_dec_timer(&playback_state->timer)) {
        playback_state->h = play_voice(playback_state->snd, 0, (int)m, 0x400);
        if (playback_state->h != -1) {
            r.f[0] = random_float_between(-1.0f, 1.0f);
            r.f[1] = random_float_between(-1.0f, 1.0f);
            r.f[2] = random_float_between(-1.0f, 1.0f);
            p = r.f;
            transform_vector_by_basis(p, p, ((SoundEmitter *)m)->basis);
            FastVecAdd(p, p, ((SoundEmitter *)m)->pos);
            qcopy(((SoundSlot *)((u8 *)hero_globals_base + 0x1D + playback_state->h * 0x70))->pos, p);
        }
        if (playback_state->hi > 0) {
            int t = random_integer_below(playback_state->hi - playback_state->lo);
            playback_state->timer = (int)((float)scale_ticks(playback_state->lo + t) * 60.0f);
        }
    } else {
        playback_state->h = -1;
    }
}
