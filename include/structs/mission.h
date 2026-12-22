#ifndef STRUCTS_MISSION_H
#define STRUCTS_MISSION_H

#include "common.h"

/* What a mission looks at (check_mission_condition). */
enum MissionCondition {
    MISSION_IF_ALWAYS = 0,
    MISSION_IF_LEVEL_OPEN = 1,
    MISSION_IF_HAS_ITEM = 2,
    MISSION_IF_GOT_ITEM = 3, /* items_acquired */
    MISSION_IF_POINT_CHANGED = 4, /* a row of level_object_states */
    MISSION_IF_POINT_DONE = 5,
    MISSION_IF_SPECIAL_ITEM = 6,
    MISSION_IF_FUNCTION = 7,
    MISSION_IF_GOLD_BOLT = 8, /* level << 16 | its number */
    MISSION_IF_NEVER = 9
};

/* Mission.flags */
enum MissionFlags {
    MISSION_HIDE_WHEN_DONE = 1,
    MISSION_HIDDEN = 2,
    MISSION_NEEDS_VISIT = 4 /* unknown until the hero was in the level */
};

enum MissionStatus { MISSION_IS_UNKNOWN = 0, MISSION_IS_OPEN = 1, MISSION_IS_DONE = 2 };

/* A mission of a level. The list of a level ends with an id of 0. */
typedef struct Mission {
    s16 id; /* 0x00: its text */
    s16 known_if; /* 0x02: enum MissionCondition, and what it looks at */
    s32 known_arg; /* 0x04 */
    s16 done_if; /* 0x08: the same */
    s32 done_arg; /* 0x0C */
    u16 flags; /* 0x10: enum MissionFlags */
    s16 first_map_point; /* 0x12 */
    s16 texts[4]; /* 0x14: what to do, for each step */
    s32 (*get_step)(s32); /* 0x1C: may be NULL */
    s32 step_arg; /* 0x20 */
    s16 status; /* 0x24: enum MissionStatus */
    s16 step; /* 0x26: index of texts */
} Mission;

/* In the mask of the missions that are done (collect_mission_ids): there is nothing left to do. */
#define ALL_MISSIONS_DONE 0x80000000

/* mission_list_state: the missions of the level on the map screen. */
typedef struct MissionList {
    u8 pad00[12];
    s32 open_count; /* 0x0C */
    Mission *missions; /* 0x10 */
} MissionList;

#endif /* STRUCTS_MISSION_H */
