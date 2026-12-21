#ifndef STRUCTS_CHECKPOINT_H
#define STRUCTS_CHECKPOINT_H

#include "structs/vector.h"

/* The value of a mission in saved_mission_state when it is done, and of Moby.mission when it belongs to none */
#define MISSION_DONE 255
#define MISSION_NONE 255

/* A few bytes of a moby that must stay as they are after the hero dies. */
typedef struct MobyStateEntry {
    s32 offset; /* 0x0 */
    s32 value; /* 0x4 */
    u16 size; /* 0x8 in bytes */
    s16 in_moby; /* 0xA 1: offset is in the moby; else in its variables */
    s16 save_id; /* 0xC of the moby */
    s16 unkE;
} MobyStateEntry;

typedef struct MobyStates {
    s32 count;
    MobyStateEntry entries[64]; /* 0x004 */
    u8 killed[2047]; /* 0x404 for each save id: 0 no, 1 yes, else yes and it belongs to mission n - 2 */
} MobyStates;

/* Where and how the hero comes back after they die (checkpoint_level_state, current_level_state). */
typedef struct CheckpointState {
    s32 valid;
    u8 pad_04[12];
    Vec4 hero_position; /* 0x10 */
    Vec4 hero_rot; /* 0x20 */
    s32 hero_light[2]; /* 0x30 Moby.spawn_frame of the hero: its colour */
    s32 hero_unk80; /* 0x38 */
    s32 reverb_depth; /* 0x3C */
    u8 reverb_type;
    u8 reverb_delay;
    u8 reverb_feedback;
    u8 pad_43[1];
    s32 vehicle_mode; /* 0x44 */
    s32 hero_moby; /* 0x48 */
    s32 vehicle_start_state; /* 0x4C */
    MobyStates mobys; /* 0x50 */
    s32 music_track; /* 0xC54 */
} CheckpointState;

#endif /* STRUCTS_CHECKPOINT_H */
