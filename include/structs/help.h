#ifndef STRUCTS_HELP_H
#define STRUCTS_HELP_H

#include "common.h"

/* The box with a help message (help_popup_state). */
typedef struct HelpPopup {
    s32 state;        /* 0x00 0 none, 1 to 5 coming or shown, 6 and 7 going away, 8 only for the jet camera hint */
    s32 frames;       /* 0x04 frames in this state */
    s32 unk08[6];     /* 0x08 */
    s32 entry;        /* 0x20 row of help_text_entries that it shows, -1 none */
    s32 request;      /* 0x24 message that waits to be shown, -1 none */
    s32 request_slot; /* 0x28 its row of help_records */
    s32 unk2C[3];     /* 0x2C */
    s16 jet_hint;     /* 0x38 */
    s16 unk3A;        /* 0x3A */
    s32 jet_hint_timer; /* 0x3C */
} HelpPopup;

/* How often a help message was shown (help_records). */
typedef struct HelpRecord {
    u16 count; /* 0x00 0xFFFF: never show it again (assumed) */
    u16 best;  /* 0x02 */
    u32 flags; /* 0x04 */
} HelpRecord;

/* A help message (help_text_entries). */
typedef struct HelpText {
    s32 text; /* 0x00 the string; an offset until the level is loaded */
    s32 unk04;
    s32 voice; /* 0x08 the line that is spoken with it, -1 none */
    s32 unk0C;
} HelpText;

#endif /* STRUCTS_HELP_H */
