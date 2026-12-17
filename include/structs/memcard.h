#ifndef MEMCARD_H
#define MEMCARD_H

#include "common.h"

/* The saves on a memory card. */
#define MEMORY_CARD_SLOTS 5

/* MemoryCardState.state: the steps of memcard_update_state. Some of them are also a job (MemoryCardState.job) that the
   menus ask for. */
enum CardStep {
    CARD_GET_INFO = 0, /* of each card */
    CARD_GOT_INFO = 1,
    CARD_IDLE = 2, /* starts the job that is asked for */
    CARD_FORMAT = 3,
    CARD_FORMATTING = 4,
    CARD_UNFORMAT = 5,
    CARD_UNFORMATTING = 6,
    CARD_LOOK_FOR_SAVES = 7,
    CARD_CHECK_SAVES = 8,
    CARD_CREATE_SAVE = 9, /* the folder, its icons and five empty saves */
    CARD_CREATING = 10,
    CARD_DELETE_SAVE = 11,
    CARD_DELETING = 12,
    CARD_JOB_LOAD = 13,
    CARD_LOADING = 14,
    CARD_SAVE_GAME = 15, /* the data of the game and of the level that memcard_Save made */
    CARD_SAVING_GAME = 16,
    CARD_READ_EMPTY_SAVE = 17, /* from the disc */
    CARD_EMPTY_SAVE_READ = 18,
    CARD_JOB_SAVE = 19, /* MemoryCardState.buf, a whole save */
    CARD_SAVING = 20,
    CARD_READ_SLOTS = 21, /* what each of the five saves has, for the menu */
    CARD_NEXT_SLOT = 22,
    CARD_READING_SLOT = 23
};

/* The modes of sce_mc_open */
#define MC_READ 1
#define MC_WRITE 2
#define MC_CREATE 0x200

/* sce_mc results */
#define MC_NO_FORMAT -2
#define MC_FULL -3
#define MC_NOT_FOUND -4
#define MC_NO_CARD -5
#define MC_DENIED -7

#define CARD_SAVE_KB 350 /* what the save folder takes */
#define SAVE_SLOTS 5
#define SAVE_FILES 10 /* five saves, three icons and the folder (assumed) */

/* McCard.x14 */
#define CARD_SLOT_NONE -1 /* the saves are there, none chosen yet */
#define CARD_NO_SAVES -2
#define CARD_ERROR -4

typedef struct McSaveSlot {
    s32 level;        /* 0x00: where the hero was; -1: the save is empty */
    s32 bolts;        /* 0x04 */
    s32 challenge_mode_count; /* 0x08: how often the game was started again in challenge mode */
    s32 time;         /* 0x0C: play time in ticks (hours = time / 216000, minutes = (time / 3600) % 60) */
    union {
        char bytes[8];
        struct {
            u8 pad_0[5];
            u8 b15;
            u8 b16;
            u8 b17;
        } date;
    } name;           /* 0x10 */
    s32 valid;        /* 0x18: 1 if valid, 0 otherwise */
} McSaveSlot;         /* 0x1C */

typedef struct McCard {
    s32 port;                 /* 0x00 */
    s32 slot;                 /* 0x04 */
    s32 type;                 /* 0x08: 2 for PS2 memory card */
    s32 free;                 /* 0x0C: free blocks */
    s32 format;               /* 0x10: formatted state */
    union {
        s32 x14;              /* 0x14: card error status */
        s32 save_index;
    };
    s32 x18;                  /* 0x18 */
    s32 result;               /* 0x1C: last card result (-2 unformatted, 0 formatted, -1 error) */
    McSaveSlot slots[MEMORY_CARD_SLOTS];      /* 0x20: 5 save slots, 0x1C bytes each */
    s32 used_blocks;          /* 0xAC */
    s32 request;              /* 0xB0: card request status (0 idle, 1 pending, 2 active) */
    s32 outdated_parts;       /* 0xB4: how many of the two sizes on the card differ from this game's */
    s32 game_data_size;       /* 0xB8: as the save on the card has them */
    s32 level_data_size;      /* 0xBC */
} McCard;                     /* 0xC0 */

typedef struct MemoryCardState {
    McCard card[1];           /* 0x00: primary card (0xC0 bytes) */
#if !defined(VERSION_PAL_V1) && !defined(VERSION_US)
    s32 cmd;                  /* 0xC0 */
    s32 result;               /* 0xC4 */
#endif /* US and PAL v1.00 do not have these two: what follows is 8 bytes lower there. */
    s32 xC8;                  /* 0xC8 */
    s32 cur;                  /* 0xCC: current card/slot index */
    s32 xD0;                  /* 0xD0 */
    s32 busy;                 /* 0xD4: 1 if async op is busy */
    s32 fd;                   /* 0xD8: file descriptor */
    s32 state;                /* 0xDC: state machine state */
    s32 sub;                  /* 0xE0: sub-state */
    s32 job;                  /* 0xE4: what to do next: a state, CARD_JOB_..., -1: nothing */
    s32 job_card;             /* 0xE8 */
    s32 error;                /* 0xEC: CARD_ERROR_..., 0: none */
    s32 error_card;           /* 0xF0 */
    void *buf;                /* 0xF4: what is read or written now; the save to write */
    s32 size;                 /* 0xF8: its bytes */
    s32 save_requests;        /* 0xFC: memcard_Save adds its slot; also passed to mode_freeze_init */
} MemoryCardState;            /* 0x100 */

#endif /* MEMCARD_H */
