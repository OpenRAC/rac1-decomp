#ifndef STRUCTS_USAGE_STATS_H
#define STRUCTS_USAGE_STATS_H

#include "common.h"

/* How often a move or an item was used, and when. */
struct MoveUsage {
    u16 count;
    u16 last_time;  /* play time of the last use, in units of 10 seconds */
    s32 level_mask; /* one bit for each level it was used on; bit 31 (USAGE_ANYWHERE) is set at each use */
};

typedef struct MoveUsage MoveUsage;

#define USAGE_TIME_UNIT 600 /* ticks in a unit of last_time: 10 seconds */
#define USAGE_ANYWHERE 0x80000000 /* in level_mask */

/* item_usage. KEPT: as a struct; with an index the code of some functions is different. */
typedef struct UsageTable {
    MoveUsage item[40]; /* by ItemId */
} UsageTable;

/* The rows of usage_stats that have a name. item_usage has one row for each item (ItemId). */
enum MoveUsageId {
    USAGE_WRENCH_SLAM = 0,
    USAGE_WRENCH_THROW = 1,
    USAGE_JUMP_SLOT = 3, /* was at the top of the jump slot of Kerwan */
    USAGE_TURN_CAMERA = 8, /* turned the camera for a second; counts to three */
    USAGE_MAP = 9, /* not a use: every frame of play in a level that has its map (MapState.available) */
    USAGE_LONG_FLAME = 10, /* held the button of the Pyrocitor for two seconds */
    USAGE_SWIM_HARD_PRESS = 11, /* Cross held hard while swimming */
    USAGE_DROWN = 12,
    USAGE_NANOTECH_HINT = 13, /* of a hint on Novalis */
    USAGE_SWINGSHOT = 15, /* was behind the Swingshot targets of Kerwan */
    USAGE_ZIPLINE = 16, /* was on a zip line */
    USAGE_LOCK_SOLVED = 17, /* with the Trespasser */
    USAGE_LOOK = 18, /* stood with L1 or L2 for a second */
    USAGE_AIM = 19, /* frames in HERO_STATE_LOOK_WITH_WEAPON at the lesson on Kerwan */
    USAGE_QUICK_SELECT = 20,     /* took an item from the quick select */
    USAGE_QUICK_SELECT_SET = 21, /* put an item in the quick select */
    USAGE_DIVE_HINT = 22, /* of a hint on Novalis, in the first water */
    USAGE_DIVE_HINT_2 = 23, /* in the second one */
    USAGE_MISSION_TRIES = 24, /* came to the place of a mission on Eudora */
    USAGE_WALL_CLIMBED = 25, /* stood on top of the wall for the wall kick */
    USAGE_LONG_BEAM = 26, /* held the button of the Tesla Claw for more than a second */
    USAGE_RACE_ROCKET = 27,      /* fired a rocket in a hoverboard race */
    USAGE_JET_BOOST = 28, /* of the jet of Pokitaru */
    USAGE_DROWN_TAPPING_CROSS = 29, /* they tapped Cross at least three times */
    USAGE_BOARD_TRICK = 30, /* did a trick on the hoverboard */
    USAGE_QUICK_SWAP = 31, /* went back to the last item with a short press */
    USAGE_O2_MASK_TEXT = 32 /* not a use: the frames that Orxon said they need the O2 Mask */
};

/* Counts one use. Not one statement: after an if without braces, only the count depends on it, as in the game.
   BUG: scale_ticks turns ticks into frames, but here it gets frames. At 60 Hz they are the same; at 50 Hz a unit of
   last_time becomes 14.4 seconds. */
#define COUNT_USE(usage)                                                               \
    if ((usage).count < 0xFFFF)                                                        \
        (usage).count++;                                                               \
    if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT > (usage).last_time) \
        (usage).last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT; \
    (usage).level_mask = (usage).level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;

#endif /* STRUCTS_USAGE_STATS_H */
