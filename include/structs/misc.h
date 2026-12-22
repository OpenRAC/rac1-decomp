#ifndef STRUCTS_H
#define STRUCTS_H

/*
 * Recovered struct layouts.
 *
 * These exist to retire the wall of `*(int *)(s + 0x174)` in src/, which
 * is the long-term goal for this project. They are held to one hard
 * rule: **introducing a struct must not change a single byte**. Field
 * access through a correctly-laid-out struct compiles identically to the
 * offset arithmetic it replaces, so every conversion is verified with
 * tools/sweep_matches.py and reverted if the count moves.
 *
 * Fields are named only where their purpose is actually established.
 * `unkNN` is deliberate: a wrong name is worse than no name, and this
 * file is read as documentation.
 */


/* The numbers of the values in a save (SavedData.id in src/game/system/memcard.c, from the lists mc_gamedata and
   mc_leveldata). Not all have a name here: docs/game/disc_and_memory_card.md has the whole lists. */
typedef enum SaveGameBlockId {
    SAVE_BLOCK_LEVEL = 0, /* the level where the hero is */
    SAVE_BLOCK_BOLT_COUNT = 1,
    SAVE_BLOCK_GAME_COMPLETES = 2, /* challenge_mode_count */
    SAVE_BLOCK_ELAPSED_TIME = 3, /* game_clock_ticks */
    SAVE_BLOCK_LAST_SAVE_TIME = 4, /* sceCdCLOCK */
    SAVE_BLOCK_GLOBAL_FLAGS = 5, /* gSpecialItems, a byte for each */
    SAVE_BLOCK_CHEATS_ACTIVATED = 7, /* gCheats, a byte for each: the ones that are on */
    SAVE_BLOCK_SKILL_POINTS = 8, /* a byte for each */
    SAVE_BLOCK_AMMO = 9, /* of each item */
    SAVE_BLOCK_UNLOCKS = 10, /* item_available, a byte for each: the items that the hero has */
    SAVE_BLOCK_PURCHASABLE_VENDOR_ITEMS = 12, /* vendor_stock */
    SAVE_BLOCK_LEVEL_AVAILABLE = 14, /* a byte for each level: the hero can fly there */
    SAVE_BLOCK_HELP_MESSAGES = 16, /* help_records */
    SAVE_BLOCK_HELP_MISC = 17, /* usage_stats */
    SAVE_BLOCK_HELP_GADGETS = 18, /* item_usage */
    SAVE_BLOCK_CAMERA_UP_DOWN_MODE = 25,
    SAVE_BLOCK_CAMERA_LEFT_RIGHT_MODE = 26,
    SAVE_BLOCK_CAMERA_ROTATION_SPEED = 27, /* 0 to 2, set in the options; follow_camera_update has a table for it */
    SAVE_BLOCK_CHEATS_UNLOCKED = 37, /* selector_available, a byte for each: the ones that the player may turn on */
    SAVE_BLOCK_TOTAL_PLAY_TIME = 1003, /* gameplay_event_frame_count, in frames */
    SAVE_BLOCK_TOTAL_DEATHS = 1005,
    SAVE_BLOCK_HELP_LOG = 1010, /* help_history */
    SAVE_BLOCK_HELP_LOG_POS = 1011 /* how many there are */
} SaveGameBlockId;

typedef enum SaveLevelBlockId {
    SAVE_LEVEL_BLOCK_VISITED = 3001, /* 0 not visited, 1 visited, 2 finished */
    SAVE_LEVEL_BLOCK_GOLD_BOLTS = 3003, /* four bytes, one for each */
    SAVE_LEVEL_BLOCK_SEGMENTS_COMPLETED = 3004, /* saved_mission_state */
    SAVE_LEVEL_BLOCK_TOTAL_BOLTS = 4000, /* level_bolts */
    SAVE_LEVEL_BLOCK_TOTAL_DEATHS = 4002 /* hero_respawn_counts_by_level */
} SaveLevelBlockId;

/*
 * IOP Stash subsystem structures and enums.
 * Recovered from unstripped IOPSTASH.IRX STABS debug symbols in the June 25, 2002 prototype.
 * Original source path: C:\code\i5\stash\iopstash.c
 */
enum { IOP_STASH_SEND = 0, IOP_STASH_FETCH = 1, IOP_STASH_INFO = 2 };

typedef struct StashBlock {
    /* 0x00 */ int ram;      /* IOP stash RAM address */
    /* 0x04 */ int qwc;      /* quadword count (16 bytes per unit) */
    /* 0x08 */ int comment;  /* char* debug comment / tag */
    /* 0x0C */ int pad;
} StashBlock;

typedef struct StashFetch {
    /* 0x00 */ int ram;
    /* 0x04 */ int pad[3];
} StashFetch;

typedef struct StashGetInfo {
    /* 0x00 */ int base;
    /* 0x04 */ int size;
    /* 0x08 */ int pad[2];
} StashGetInfo;

#include "core/sif/rpc.h"

typedef struct StashInfo {
    /* 0x00 */ int base;
    /* 0x04 */ int size;
    /* 0x08 */ struct SifRpcClient cd; /* bound to the stash server on the IOP */
    /* 0x30 */ int free;     /* next free address in stash RAM */
    /* 0x34 */ int block;    /* allocated block count (max 0x40) */
} StashInfo;

#include "structs/help.h"

#endif /* STRUCTS_H */
