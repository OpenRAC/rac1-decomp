#ifndef PVARS_SENTRYBOT_H
#define PVARS_SENTRYBOT_H

#include "structs/color_fade.h"
#include "structs/joint_turn.h"
#include "structs/knockback.h"
#include "structs/moby.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"

/* Moby.state of a Sentrybot */
enum SentrybotState {
    SENTRYBOT_STARTS = 0,
    SENTRYBOT_SLEEPS = 1, /* until one of wake_mobys is on */
    SENTRYBOT_STANDS = 2,
    SENTRYBOT_WAITS = 3, /* at a point of its path */
    SENTRYBOT_WALKS = 4,
    SENTRYBOT_SALUTES = 5, /* the hero as Hologuise; then it turns its force fields off */
    SENTRYBOT_TURNS_RIGHT = 6,
    SENTRYBOT_TURNS_LEFT = 7,
    SENTRYBOT_TURNS_AROUND = 8,
    SENTRYBOT_GOES_HOME = 9,
    SENTRYBOT_LOOKS = 10, /* at something it noticed */
    SENTRYBOT_WAKES = 11, /* before its first attack since it was calm */
    SENTRYBOT_GUARDS = 12, /* knows that the hero is somewhere */
    SENTRYBOT_RUNS = 13, /* along its path, to look for the hero */
    SENTRYBOT_RUNS_TO_ALARM = 14,
    SENTRYBOT_RAISES_ALARM = 15,
    SENTRYBOT_AIMS_A = 16, /* with one arm */
    SENTRYBOT_SHOOTS_A = 17,
    SENTRYBOT_AIMS_B = 18, /* and with the other */
    SENTRYBOT_SHOOTS_B = 19,
    SENTRYBOT_RUNS_HOME = 20,
    SENTRYBOT_KNOCKED = 21,
    SENTRYBOT_DIES = 23
};

/* Its animations */
enum SentrybotAnim {
    SENTRYBOT_ANIM_STAND = 0,
    SENTRYBOT_ANIM_WAKE = 1,
    SENTRYBOT_ANIM_SALUTE = 2,
    SENTRYBOT_ANIM_AIM_A = 3,
    SENTRYBOT_ANIM_SHOOT_A = 4,
    SENTRYBOT_ANIM_AIM_B = 5,
    SENTRYBOT_ANIM_SHOOT_B = 6,
    SENTRYBOT_ANIM_KNOCKED = 7,
    SENTRYBOT_ANIM_DIE = 8,
    SENTRYBOT_ANIM_ALARM = 9,
    SENTRYBOT_ANIM_TURN_RIGHT = 10,
    SENTRYBOT_ANIM_TURN_LEFT = 11,
    SENTRYBOT_ANIM_TURN_AROUND = 12,
    SENTRYBOT_ANIM_WALK = 13,
    SENTRYBOT_ANIM_RUN = 14,
    SENTRYBOT_ANIM_LOOK = 15
};

/* Sentrybot: walks along a path, turns to what it notices, raises the alarm and shoots when it sees the hero. Numbers
   of other mobys are -1 when there is none. */
typedef struct SentrybotVars {
    u8 pad_00[32];
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    Knockback knock; /* 0x70 */
    TargetLock lock; /* 0xD0 */
    s32 search_path; /* 0x120 it can only see the hero inside this path */
    s32 patrol_path; /* 0x124 -1 it stands still */
    s32 alarm; /* 0x128 the alarm that it runs to */
    s32 force_field_a; /* 0x12C it can look through this one */
    f32 taunt_timer; /* 0x130 starts when a Taunter calls it; nothing uses it */
    f32 speed; /* 0x134 */
    f32 turn_velocity; /* 0x138 */
    s32 patrol_point; /* 0x13C */
    u8 pad_140[4];
    s32 at_point; /* 0x144 1: it is at patrol_point */
    s32 wait_ticks; /* 0x148 at each point, 5 at least */
    s32 wait_timer; /* 0x14C */
    s32 force_field_b; /* 0x150 */
    s16 salute_wait; /* 0x154 frames until it salutes again */
    s16 alert_timer; /* 0x156 frames until it forgets the hero */
    s16 sees_hologuise; /* 0x158 1: the hero looks like a robot and is no enemy */
    u8 can_see; /* 0x15A nothing is between it and the hero */
    u8 lost_target; /* 0x15B */
    u8 next_state; /* 0x15C after the animation */
    u8 next_anim; /* 0x15D */
    u8 decoy_count; /* 0x15E not 0: a Decoy fooled it; 2: the hero was lost then */
    u8 woke; /* 0x15F 1: SENTRYBOT_WAKES has begun, or is over */
    Vec3f home_pos; /* 0x160 */
    f32 home_yaw; /* 0x16C */
    f32 turn_start; /* 0x170 yaw before it turned */
    f32 turn_goal; /* 0x174 only written */
    f32 turn_angle; /* 0x178 from the one to the other */
    s32 attention_group; /* 0x17C group of mobys that it likes to look at */
    s32 wake_mobys[4]; /* 0x180 */
    Moby *attention; /* 0x190 one of attention_group */
    s16 attention_locked; /* 0x194 1: that one does something that it wants to see */
    s16 attention_timer; /* 0x196 frames until it looks again */
    Moby *noticed; /* 0x198 another Sentrybot that saw the hero */
    s16 noticed_timer; /* 0x19C */
    u8 fired; /* 0x19E */
    u8 sees_aim_point; /* 0x19F */
    JointTurn head; /* 0x1A0 */
    JointTurn body; /* 0x220 */
    Vec4A lights[3]; /* 0x2A0 */
    s32 show_volume[2]; /* 0x2D0 it is only there while the camera is in one of these volumes */
    /* 0x2D8 or: not there while it is in one of these. The first is never looked at (BUG, assumed) */
    s32 hide_volume[2];
} SentrybotVars;

/* Moby.state of the alarm of the Sentrybots */
enum SentrybotAlarmState {
    ALARM_STARTS = 0,
    ALARM_IS_UP = 1, /* nothing in sentrybot.c sets it */
    ALARM_COMES_UP = 2, /* then ALARM_IS_DOWN */
    ALARM_IS_DOWN = 3,
    ALARM_OPENS = 4,
    ALARM_FLASHES = 5,
    ALARM_MINES_CLOSED = 6, /* the hole where the seeking mines come out */
    ALARM_MINES_OPEN = 7,
    ALARM_SENDS_MINES = 8,
    ALARM_MINES_CLOSE = 9,
    ALARM_CLOSES = 10
};

/* Alarm of the Sentrybots, in Quartu and the fleet. */
typedef struct SentrybotAlarmVars {
    s32 kind; /* 0x00 1: sends mines while it is on, 2: it is only a hole for mines, else it only flashes */
    s32 mine_group; /* 0x04 group of the mines */
    s32 on; /* 0x08 */
    s32 mine_timer; /* 0x0C frames until the next mine */
    s32 mine_time; /* 0x10 */
    f32 flash_phase; /* 0x14 */
    s32 timer; /* 0x18 frames that it stays on */
    u8 pad_1C[12];
} SentrybotAlarmVars;

#endif /* PVARS_SENTRYBOT_H */
