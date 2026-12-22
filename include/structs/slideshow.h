#ifndef STRUCTS_SLIDESHOW_H
#define STRUCTS_SLIDESHOW_H

#include "common.h"

enum SlideshowState {
    SLIDESHOW_SHOWS = 0,
    SLIDESHOW_CHANGES = 1 /* copies the next picture over the one on the screen, a column at a time */
};

/* The slideshow with the credits (slideshow). */
typedef struct Slideshow {
    s16 state; /* 0x0: SlideshowState */
    s16 slide; /* 0x2: number of the picture */
    s16 column; /* 0x4: the next one of the 32 columns to copy */
    s16 time; /* 0x6: in frames */
    s32 shown; /* 0x8: address of the picture on the screen */
    s32 next; /* 0xC: address of the next one */
} Slideshow;

/* TimedText.align */
enum TextAlign {
    TEXT_LEFT = -1, /* starts at x */
    TEXT_CENTER = 0,
    TEXT_RIGHT = 1 /* ends at x */
};

/* A text of the slideshow (timed_text_records); a negative text ends the list, but the US and PAL v1.00 draw a
   fixed number of them. */
typedef struct TimedText {
    s32 text; /* 0x0: text id */
    s16 x;
    s16 y;
    s16 start; /* 0x8: in Slideshow.time */
    s16 length; /* 0xA: how long it is there, in frames */
    s16 align; /* 0xC: TextAlign */
    s16 one_line; /* 0xE: 1 writes " - " for a new line */
} TimedText;

#endif /* STRUCTS_SLIDESHOW_H */
