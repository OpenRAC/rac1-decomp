#ifndef PVARS_SNAGGLEBEAST_H
#define PVARS_SNAGGLEBEAST_H

#include "structs/color_fade.h"
#include "structs/joint_turn.h"
#include "structs/manipulator.h"
#include "structs/moby_motion.h"
#include "structs/target_info.h"
#include "structs/vector.h"

/* Moby.state of the Snagglebeast, the boss of Umbris. Below SNAGGLEBEAST_DIES it can fight. */
enum SnagglebeastState {
    SNAGGLEBEAST_STARTS = 0,
    SNAGGLEBEAST_WAITS = 1, /* and chooses the next attack */
    SNAGGLEBEAST_THROWS = 2, /* glow balls, from one hand after the other */
    SNAGGLEBEAST_STOMPS = 3, /* sends out four shock waves */
    SNAGGLEBEAST_SWEEPS = 4, /* a beam goes over the ground at the target */
    SNAGGLEBEAST_CHASES = 5,
    SNAGGLEBEAST_LEAVES_PIT = 6, /* the same code, right after it climbed out */
    SNAGGLEBEAST_TURNS = 7, /* on the spot */
    SNAGGLEBEAST_SUCKS = 8, /* pulls the hero in and shakes ammo out of him */
    SNAGGLEBEAST_BREAKS_PILLAR = 9, /* the one that the hero stands on */
    SNAGGLEBEAST_DIES = 10,
    SNAGGLEBEAST_IS_HURT = 11, /* it lost a part of the health meter */
    SNAGGLEBEAST_STARTS_FALL = 12, /* set by the middle plate of a bridge */
    SNAGGLEBEAST_FALLS = 13,
    SNAGGLEBEAST_IN_PIT = 14, /* loses another part of the meter */
    SNAGGLEBEAST_CLIMBS_OUT = 15,
    SNAGGLEBEAST_IS_GONE = 16,
    SNAGGLEBEAST_STATE_17 = 17 /* does nothing */
};

/* Moby.command of the Snagglebeast is the stage of the fight, 0 to 8: three rounds of the first three. It dies in
   the third fall, stage 8, or by a weapon that takes all its health while the shield is down. */
enum SnagglebeastStage {
    STAGE_OPEN = 0, /* it can be hurt */
    STAGE_SHIELDED = 1, /* it must be led over a bridge */
    STAGE_FALLEN = 2,
    STAGE_LAST_FALL = 8
};

/* Its animations; 0 and 1 are for when it waits */
enum SnagglebeastAnim {
    BEAST_ANIM_HURT = 2, /* also when a weapon kills it */
    BEAST_ANIM_TURNS_RIGHT = 3, /* its yaw gets smaller */
    BEAST_ANIM_STOMPS = 4,
    BEAST_ANIM_SWEEPS = 5,
    BEAST_ANIM_SUCKS = 6,
    BEAST_ANIM_BREAKS_PILLAR = 7,
    BEAST_ANIM_LAST_FALL = 8,
    BEAST_ANIM_THROWS = 9,
    BEAST_ANIM_RUNS = 10,
    BEAST_ANIM_FALLS = 11, /* and climbs out */
    BEAST_ANIM_RUNS_AND_THROWS = 12,
    BEAST_ANIM_TURNS_AND_THROWS = 13,
    BEAST_ANIM_TURNS_LEFT = 14
};

/* SnagglebeastVars.phase in SNAGGLEBEAST_SWEEPS */
enum SweepPhase { SWEEP_AIMS = 0, SWEEP_READY = 1, SWEEP_RUNS = 2 };

/* SnagglebeastVars.phase in SNAGGLEBEAST_BREAKS_PILLAR */
enum PillarAttackPhase {
    PILLAR_ATTACK_STARTS = 0,
    PILLAR_ATTACK_AIMS = 1,
    PILLAR_ATTACK_CHARGES = 2, /* its hands glow */
    PILLAR_ATTACK_GROWS = 3, /* the cone, until it reaches the target */
    PILLAR_ATTACK_FADES = 4,
    PILLAR_ATTACK_ENDS = 5
};

/* SnagglebeastVars.shield_mode */
enum SnagglebeastShield { SHIELD_STAYS = 0, SHIELD_GROWS = 1, SHIELD_SHRINKS = 2 };

#define SNAGGLEBEAST_METER_PARTS 6 /* of the health meter: 3 for weapons, 3 for falls */
#define SNAGGLEBEAST_PITS 3

/* Snagglebeast (boss of Umbris). The attack_ fields serve three attacks: the sweep beam, the cone that breaks a pillar,
   and the suction beam, whose own points are not here but in snagglebeast.c. */
typedef struct SnagglebeastVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    MobyWalk walk; /* 0x70 */
    Vec4 turn_target; /* 0xC0 the place it turns to; after a pit, w is the yaw it stands up with */
    u8 pad_D0[31];
    u8 unk_EF; /* 0xEF from 2 on, fallen bridge plates come back while it is still in the pit */
    u8 pad_F0[16];
    Vec4 move; /* 0x100 its step of this frame */
    Vec4 attack_start; /* 0x110 of the sweep line and the cone; where the caught hero is held now */
    Vec4
        attack_end; /* 0x120 the other end; where the caught hero is lifted to; in a pit, z is the height to climb to */
    Vec4 attack_dir; /* 0x130 of the cone; the step per frame of the sweep beam */
    Vec4 attack_point; /* 0x140 where the sweep beam points now; in a chase, the next point to walk to */
    Vec4 mark; /* 0x150 the pillar it aims at; the last place the sweep beam burnt, w is not 0 when there is one */
    s32 phase_timer; /* 0x160 counts down; in SNAGGLEBEAST_SWEEPS it counts up */
    s32 phase; /* 0x164 step of the state; balls thrown; row of the weapon; health to lose in the pit */
    f32 turn_vel; /* 0x168 */
    f32 attack_reach; /* 0x16C how long the suction beam or the cone is by now */
    s32 wall_paths[SNAGGLEBEAST_PITS]; /* 0x170 it cannot cross them; -1 none */
    s32 pit_paths[SNAGGLEBEAST_PITS]; /* 0x17C the same, when the bridge is gone */
    s32 waypoint_path; /* 0x188 the points it walks between */
    s32 ammo_path; /* 0x18C ammo that it shakes out of the hero lands on it, -1 anywhere */
    f32 ammo_path_length; /* 0x190 */
    s16 stomp_cooldown; /* 0x194 */
    s16 suction_cooldown; /* 0x196 no code reads it */
    s16 throw_cooldown; /* 0x198 */
    s16 sweep_cooldown; /* 0x19A */
    u8 standing_bridges; /* 0x19C a bit for each pit */
    u8 pit; /* 0x19D the one it fell into, set by the bridge */
    s16 ammo_per_drop; /* 0x19E */
    s32 exit_path; /* 0x1A0 points beside the pits: the height it climbs to, and goals of a chase round the middle */
    s32 arena_cuboid; /* 0x1A4 it does nothing while the hero is outside, -1 none */
    s32 exit_goal; /* 0x1A8 the waypoint it goes to after it climbed out, -1 none */
    f32 ammo_path_distance; /* 0x1AC where on it the next ammo lands */
    s32 hud_element; /* 0x1B0 the health meter, -1 none */
    s32 hud_value; /* 0x1B4 health in 16ths; the low 4 bits fill the last part */
    f32 pit_floor_z; /* 0x1B8 */
    f32 chase_speed; /* 0x1BC no code reads it */
    s32 start_waypoint; /* 0x1C0 no code reads it */
    u8 hero_caught; /* 0x1C4 */
    u8 shield_mode; /* 0x1C5 SHIELD_* */
    u8 shield_brightness; /* 0x1C6 255 after a hit, then it fades; draw_snagglebeast_sphere_quad_strips reads it */
    u8 wants_suction; /* 0x1C7 */
    f32 shield_size; /* 0x1C8 0 to 1 */
    s32 reward_moby; /* 0x1CC the infobot shown when it dies, -1 none */
    s32 raised_moby; /* 0x1D0 comes up when it is gone, -1 none */
    u8 exit_waypoints[4]; /* 0x1D4 of each pit; the fourth is not used */
    s32 fall_scenes[2 * SNAGGLEBEAST_PITS]; /* 0x1D8 cutscene triggers, two for each pit: n and n + 3; -1 none */
    s32 checkpoint_cuboid; /* 0x1F0 set when it dies, -1 none */
    u8 state_after_turn; /* 0x1F4 */
    u8 turn_target_fixed; /* 0x1F5 0: it turns to the hero */
    u8 seq_after_turn; /* 0x1F6 */
    u8 blocked_wait; /* 0x1F7 frames until it may chase again, after it arrived or was blocked */
    s32 voice; /* 0x1F8 of the shield or the suction, -1 none */
    f32 recoil_pitch; /* 0x1FC how far a hit threw its head back */
    JointTurn head; /* 0x200 */
    s16 light_slot; /* 0x280 its light, -1 none */
    s16 light_owner; /* 0x282 which attack uses it */
    s16 light_timer; /* 0x284 */
    s16 light_duration; /* 0x286 */
    s32 light_color; /* 0x288 */
    s32 light_end_color; /* 0x28C */
    s32 chase_path; /* 0x290 round the arena: it chases to the point of it nearest to the target */
    s32 suction_started; /* 0x294 */
    s32 chase_frame; /* 0x298 it looks for the way again on every 4th */
    s32 middle_cuboid; /* 0x29C between the first two pits: used when both bridges are gone */
    Manip scale_manip; /* 0x2A0 for the big head cheat */
} SnagglebeastVars;
typedef char snagglebeast_vars_size[(sizeof(SnagglebeastVars) == 0x2E0) ? 1 : -1];

#endif /* PVARS_SNAGGLEBEAST_H */
