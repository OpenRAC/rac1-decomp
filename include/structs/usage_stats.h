#ifndef STRUCTS_USAGE_STATS_H
#define STRUCTS_USAGE_STATS_H

#include "common.h"

/* How often a move or an item was used, and when. */
struct MoveUsage {
    u16 count;
    u16 last_time;  /* play time of the last use, in units of 10 seconds */
    s32 level_mask; /* one bit for each level it was used on; bit 31 is always set */
};

typedef struct MoveUsage MoveUsage;

/* The rows of usage_stats that have a name. item_usage has one row for each item (ItemId). */
enum MoveUsageId {
    USAGE_WRENCH_SLAM = 0,
    USAGE_CROUCH_SWING = 1,
    USAGE_TURN_CAMERA = 8, /* turned the camera for a second; counts to three */
    USAGE_MAP = 9, /* opened the map (assumed) */
    USAGE_LONG_FLAME = 10, /* held the button of the Pyrocitor for two seconds */
    USAGE_SWIM_HARD_PRESS = 11, /* Cross held hard while swimming */
    USAGE_DROWN = 12,
    USAGE_LOOK = 18, /* stood with L1 or L2 for a second */
    USAGE_QUICK_SELECT = 20,     /* took an item from the quick select */
    USAGE_QUICK_SELECT_SET = 21, /* put an item in the quick select */
    USAGE_LONG_BEAM = 26, /* held the button of the Tesla Claw for more than a second */
    USAGE_RACE_ROCKET = 27,      /* fired a rocket in a hoverboard race */
    USAGE_DROWN_TAPPING_CROSS = 29, /* they tapped Cross at least three times */
    USAGE_BOARD_TRICK = 30, /* did a trick on the hoverboard */
    USAGE_QUICK_SWAP = 31 /* went back to the last item with a short press */
};

/* Counts one use. Not one statement: after an if without braces, only the count depends on it, as in the game. */
#define COUNT_USE(usage)                                                   \
    if ((usage).count < 0xFFFF)                                            \
        (usage).count++;                                                   \
    if (scale_ticks(gameplay_event_frame_count) / 600 > (usage).last_time) \
        (usage).last_time = scale_ticks(gameplay_event_frame_count) / 600; \
    (usage).level_mask = (usage).level_mask | (1 << g_current_level_index) | 0x80000000;

#endif /* STRUCTS_USAGE_STATS_H */
