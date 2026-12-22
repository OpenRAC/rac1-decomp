#ifndef STRUCTS_FREEZE_SCREEN_H
#define STRUCTS_FREEZE_SCREEN_H

#include "common.h"

/* Why the game stands still (mode_freeze_init): each has its own text and its own buttons. */
enum FreezeReason {
    FREEZE_RACE = 0, /* a hoverboard race: its end, or the player wants to stop */
    FREEZE_LEAVE_FLIGHT = 1, /* asks if the player wants to stop the flight */
    FREEZE_TITLE_ONLY = 2,
    FREEZE_CARD = 3, /* the memory card menu: mode_freeze_state says which question */
    FREEZE_LEAVE_GIANT_CLANK = 4,
    FREEZE_SAVE_ICON = 5, /* tells what the icon is that shows while the game saves */
    FREEZE_VIDEO_MODE = 6, /* asks if the picture is good at 60 Hz */
    FREEZE_CARD_REMOVED =
        7, /* the last two come at the save before challenge mode: the player goes on without a save */
    FREEZE_SAVE_FAILED = 8 /* the save went wrong */
};

/* The steps of FREEZE_RACE. */
enum FreezeRaceStep { RACE_BOX_OPENS = 0, RACE_BOX_WAITS = 1, RACE_BOX_QUITS = 2, RACE_BOX_CONTINUES = 3 };

/* The steps of FREEZE_VIDEO_MODE. */
enum FreezeVideoStep { VIDEO_BOX_OPENS = 0, VIDEO_ASKS_TO_TRY = 1, VIDEO_ASKS_TO_KEEP = 2, VIDEO_IS_BACK = 3 };

/* The message that is on the screen while the game stands still (mode_freeze_info). */
typedef struct FreezeScreen {
    s32 reason; /* 0x00: enum FreezeReason */
    s32 open_timer; /* 0x04: frames until the box is there */
    char *title; /* 0x08: the texts of the reasons that only have text */
    char *line1;
    char *line2; /* 0x10 */
    s32 mode_before; /* 0x14: the game mode to go back to */
    s32 page; /* 0x18: the page of the menu that opens when the card is good */
    s32 step; /* 0x1C */
    union {
        s32 frames; /* 0x20: since the message opened; for the video mode: that are left to answer */
        s32 box_size; /* FREEZE_RACE: up to 8 */
    };
    union {
        s32 button_timer; /* 0x24: frames until a button works */
        s32 text_flash; /* FREEZE_RACE: up to 8 */
    };
    s32 unk_28; /* 0x28: only set to 0 */
    s32 card_timer; /* 0x2C: frames until the first message of the card shows */
    s32 auto_save; /* 0x30: FREEZE_SAVE_FAILED: the game saved by itself */
} FreezeScreen;

#endif /* STRUCTS_FREEZE_SCREEN_H */
