#ifndef STRUCTS_HELP_H
#define STRUCTS_HELP_H

#include "common.h"
#include "structs/usage_stats.h"

/* What the help window does (HelpState.state). */
enum HelpWindowState {
    HELP_CLOSED = 0,
    HELP_OPENING = 1, /* a small frame that grows */
    HELP_PROMPT = 2, /* only the Triangle button */
    HELP_GROWING = 3, /* the frame grows to the size of the text */
    HELP_FADE_IN = 4,
    HELP_READING = 5,
    HELP_FADE_OUT = 6,
    HELP_CLOSING = 7,
    HELP_WAITING = 8 /* closed, for the hint of the jet camera */
};

/* A help voice is stream 30000 plus the voice of the message. */
#define HELP_VOICE_FIRST_TRACK 30000

/* The help window: g_help_state, and help_popup_state in the levels. Sizes are from the middle to the edge. */
typedef struct HelpState {
    s32 state; /* 0x00: enum HelpWindowState */
    s32 timer; /* 0x04: frames in this state */
    s32 full_half_width; /* 0x08: the size that fits the text */
    s32 full_half_height; /* 0x0C */
    s32 x; /* 0x10: the middle */
    s32 y; /* 0x14 */
    s32 half_width; /* 0x18: the size now */
    s32 half_height; /* 0x1C */
    s32 msg; /* 0x20: row of help_msgs that is shown, -1 none */
    s32 pending; /* 0x24: id of the message to show next, -1 none */
    s32 record; /* 0x28: its row of help_records */
    s32 count; /* 0x2C: rows of help_msgs */
    s32 started; /* 0x30: 0 until 120 ticks after the player first moved: no help before that */
    s32 delay; /* 0x34 */
    s16 jet_hint; /* 0x38: the jet camera shows its own hint */
    s16 shown_again; /* 0x3A: the message came back after that hint */
    s32 jet_hint_timer; /* 0x3C */
} HelpState;

/* A help message (help_msgs, and help_text_entries in the levels). help_records counts how often each was shown; with a
   count of 0xFFFF it is not shown any more. */
typedef struct HelpText {
    char *text; /* 0x00: an offset until the file is loaded */
    s32 id;
    s32 voice; /* 0x08: the line that is spoken with it, -1 none */
    s32 pad_0C; /* 0x0C: 0 in the texts of all levels */
} HelpText;

#endif /* STRUCTS_HELP_H */
