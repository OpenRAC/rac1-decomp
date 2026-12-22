#ifndef PVARS_BLARG_H
#define PVARS_BLARG_H

#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby.h"
#include "structs/moby_motion.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/vector.h"
#include "structs/wander.h"

/* Mobys of the Blarg station (level 6) that Orxon (level 10) and other levels have too. */

/* ---- Frog ---- */

/* Moby.state of a frog (MOBY_CLASS_FROG). */
enum FrogState {
    FROG_STARTS = 0,
    FROG_IN_CRATE = 1, /* until its target is near */
    FROG_WAITS_ON_PATH = 3, /* until the hero is near */
    FROG_FOLLOWS_PATH = 4,
    FROG_JUMPS = 5, /* off the end of its path */
    FROG_FALLS = 6, /* in a Knockback, until it is on the ground */
    FROG_LANDS = 7,
    FROG_WANDERS = 8,
    FROG_CHASES = 9,
    FROG_IS_TAUNTED = 10, /* a Taunter called it: it chases with nothing in sight too */
    FROG_AT_EDGE = 11, /* it was taunted to the edge of its place and stops there for a moment */
    FROG_BITES = 12,
    FROG_GOES_HOME = 13,
    FROG_CANNOT_BE_HURT = 14, /* nothing here sets it */
    FROG_WAITS_HIDDEN = 15, /* not in the game now: before it is let out, and after a death while it has lives left */
    FROG_IN_SUCK_CANNON = 16 /* CarriedMobyUpdate moves it */
};

typedef struct FrogVars {
    u8 pad_00[32]; /* MobyBlocks */
    MobyTargetInfo info; /* 0x20 */
    SuckRecord suck; /* 0x60 */
    u8 light[16]; /* 0x110 its colour is at 4, 5 and 6 (MobyBlocks.color) */
    Knockback knock; /* 0x120 */
    TargetLock lock; /* 0x180 */
    u8 pad_1D0[4];
    f32 turn_offset; /* 0x1D4 it goes this far beside the way to its target */
    f32 turn_range; /* 0x1D8 the most of that, degrees */
    f32 sight; /* 0x1DC how far it sees */
    f32 sight_now; /* 0x1E0 more after a Taunter called it */
    f32 speed; /* 0x1E4 per second */
    s16 taunt_timer; /* 0x1E8 */
    s16 hidden_by_scene; /* 0x1EA a scene plays and hides it */
    s32 edge_path; /* 0x1EC it does not cross this one */
    s32 unk_1F0; /* 0x1F0 -1 in the data of all of them; nothing reads it */
    s32 target_path; /* 0x1F4 it only sees what is inside of this one */
    s32 walk_path; /* 0x1F8 the way from where it waits to its home, -1 none */
    s32 wander_timer; /* 0x1FC until it picks another place near its home */
    s16 in_crate; /* 0x200 it starts in a bolt crate */
    s16 starts_hidden; /* 0x202 until something lets it out (frog_spawner_update) */
    s32 prey; /* 0x204 number of the one moby that it attacks, -1 none */
    s16 path_point; /* 0x208 of walk_path */
    s16 look_turn; /* 0x20A 0 to 7: for Clank it looks for a target in every eighth frame, not all in the same one */
    Moby *crate; /* 0x20C */
    Vec4A home; /* 0x210 */
    Vec4A placed_rot; /* 0x220 */
    Vec4A wander_goal; /* 0x230 */
    s16 lives; /* 0x240 how often it comes back */
    s16 second_visit; /* 0x242 1: only there while blarg_shuttle_at_warship is set, 0: only while it is not */
    f32 edge_dist; /* 0x244 how near the edge it stops when it is taunted */
    f32 glow_angle; /* 0x248 */
    f32 wake_dist; /* 0x24C of the hero, in FROG_WAITS_ON_PATH */
    Manip scale; /* 0x250 */
} FrogVars;
typedef char frog_vars_size[(sizeof(FrogVars) == 656) ? 1 : -1];

/* ---- Gadgebot ---- */

/* gadgebot_command_chosen: what the hero wants of the Gadgebots near them. */
enum GadgebotOrder {
    GADGEBOT_ORDER_NONE = 0,
    GADGEBOT_ORDER_FOLLOW = 1,
    GADGEBOT_ORDER_STAY = 2,
    GADGEBOT_ORDER_ATTACK = 3,
    GADGEBOT_ORDER_USE = 4 /* go into a Bot-Port or a Bot-Device */
};

/* Moby.state of a Gadgebot (MOBY_CLASS_GADGEBOT_857). */
enum GadgebotState {
    GADGEBOT_STARTS = 0,
    GADGEBOT_IN_CONTAINER = 1,
    GADGEBOT_WANDERS = 2, /* nothing here sets it */
    GADGEBOT_FOLLOWS = 3, /* Moby.command: GadgebotFollow */
    GADGEBOT_STAYS = 4,
    GADGEBOT_ATTACKS = 5, /* Moby.command: GadgebotAttack */
    GADGEBOT_STATE_6 = 6, /* nothing here sets it; it takes orders and glows as when it follows */
    GADGEBOT_USES = 7, /* Moby.command: GadgebotUse */
    GADGEBOT_PULLED_IN = 8, /* by a Bot-Device: it is used up */
    GADGEBOT_THROWN = 9 /* by a hit: it explodes and is back where it started */
};

enum GadgebotFollow { FOLLOW_STARTS = 0, FOLLOW_WALKS = 1, FOLLOW_STANDS = 2 };
enum GadgebotAttack {
    ATTACK_STARTS = 0,
    ATTACK_RUNS = 1, /* to its target */
    ATTACK_HITS = 2,
    ATTACK_RESTS = 3, /* after a hit */
    ATTACK_NO_TARGET = 4 /* it goes back to the hero when none comes in time */
};
enum GadgebotUse { USE_STARTS = 0, USE_WALKS = 1, USE_DONE = 2 };

#define GADGEBOT_PLACES 16
#define GADGEBOT_STOPS 8
#define GADGEBOT_CANDIDATES 8

typedef struct GadgebotVars {
    struct WanderState wander; /* 0x000 */
    MobyWalk walk; /* 0x030 */
    Knockback knock; /* 0x080 */
    Vec4A start_pos; /* 0x0E0 it comes back here after an explosion */
    Vec4A old_pos; /* 0x0F0 to see that it does not get further */
    Manip head; /* 0x100 for the cheat with the big head */
    Vec4A lamps[3]; /* 0x140 places of its lights */
    Moby *container; /* 0x170 */
    Moby *target; /* 0x174 creature to hit, or thing to use; 0 none */
    Moby *next_target; /* 0x178 while the targets are shared out */
    f32 side_angle; /* 0x17C it goes this far beside the straight way */
    s32 pad_180;
    s32 follow_frames; /* 0x184 */
    f32 stop_dist; /* 0x188 how far from the hero it was when it could not get further */
    s32 target_frame; /* 0x18C of the last time that targets were shared out */
    s16 was_stuck; /* 0x190 only ever 0 */
    s16 candidate_count; /* 0x192 */
    s32 timer; /* 0x194 */
    s16 had_target; /* 0x198 then it looks for the next one nearer */
    s16 target_searched; /* 0x19A 1: `target` is the result of a new search */
    Moby *ground_moby; /* 0x19C only written: what it touched last, 0 none */
    Moby *candidates[GADGEBOT_CANDIDATES]; /* 0x1A0 the best first */
    f32 candidate_scores[GADGEBOT_CANDIDATES]; /* 0x1C0 */
    s32 edge_paths[GADGEBOT_PLACES]; /* 0x1E0 the edges of the places it can be in, -1 none */
    s32 walk_paths[GADGEBOT_PLACES]; /* 0x220 and the points to go along in each */
    s32 unk_260[7]; /* 0x260 from the level data, nothing reads it: 14 to 20 in some of Orxon, else -1 */
    s32 place; /* 0x27C which of the places it is in, -1 none */
    s32 pad_280;
    f32 push_speed; /* 0x284 when something else pushes it */
    f32 rise_speed; /* 0x288 out of the ground */
    f32 glow_angle; /* 0x28C */
    s32 glow_color; /* 0x290 */
    s32 *lamp_frame; /* 0x294 the frame in which the lights of its group were drawn; the group has one for all */
    s32 pad_298[2];
    s32 stop_doors[GADGEBOT_STOPS]; /* 0x2A0 it does not follow the hero through these doors before they are open */
    s32 stop_volumes[GADGEBOT_STOPS]; /* 0x2C0 the boxes behind them */
    Vec4 pos_now; /* 0x2E0 */
    Vec4 pos_before; /* 0x2F0 a frame ago */
    f32 max_step; /* 0x300 up or down */
    Moby *device; /* 0x304 the Bot-Device that pulls it in */
    f32 head_scale; /* 0x308 */
    s32 use_group; /* 0x30C the things that it can use, -1 all in the level */
    s32 place_count; /* 0x310 */
} GadgebotVars;

/* The first pvars of a Bot-Port (1301), its pad (351) and class 945. */
typedef struct BotPortVars {
    s32 exit; /* 0x00 number of the moby where one comes out; below 0: this is an exit */
    s32 used; /* 0x04 how many went through */
} BotPortVars;

/* The same of a Bot-Device (1302) and class 1024. */
typedef struct BotDeviceVars {
    u8 pad_00[20];
    s32 needed; /* 0x14 how many Gadgebots it still needs */
} BotDeviceVars;

/* ---- Iris door ---- */

#define IRIS_BLADES 7

/* Moby.state of an iris door (MOBY_CLASS_IRIS_DOOR) and, one higher, of its blades. */
enum IrisDoorState {
    IRIS_DOOR_STARTS = 0,
    IRIS_BLADE_STARTS = 1,
    IRIS_DOOR_SHUT = 2,
    IRIS_BLADE_SHUT = 3,
    IRIS_DOOR_OPENS = 4,
    IRIS_BLADE_OPENS = 5,
    IRIS_DOOR_OPEN = 6, /* hidden */
    IRIS_BLADE_OPEN = 7,
    IRIS_DOOR_SHUTS = 8,
    IRIS_BLADE_SHUTS = 9
};


/* Moby.command of an iris door: from then on it opens and shuts only when it is told, not for the hero */
#define IRIS_DOOR_OBEYS 1
/* The pvars of an iris door and of each blade, which it makes of the same class. */
struct IrisDoorVars {
    Vec4A placed_pos; /* 0x00 */
    f32 shut_roll; /* 0x10: Moby.rot.x when it is shut */
    f32 turn; /* 0x14: 0 shut, 60 degrees open */
    f32 unk_18; /* 0x18: only set to 0 */
    s32 opener; /* 0x1C: a moby: the door opens with its state or command, or, if that is a shuttle, when the hero
                    is near it; -1: when the hero is near the door */
    f32 turn_velocity; /* 0x20 */
    Moby *blades[IRIS_BLADES]; /* 0x24: the door itself is the eighth */
};

#endif /* PVARS_BLARG_H */
