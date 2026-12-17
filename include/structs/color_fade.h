#ifndef STRUCTS_COLOR_FADE_H
#define STRUCTS_COLOR_FADE_H

#include "common.h"

/* Lets the light on a moby go to a colour and back, for a hit (RerollEffectCounter starts it, StepColorFade). */
typedef struct ColorFade {
    s16 timer; /* 0x00 frames left of this half, 0 none */
    s16 goes_back; /* 0x02 */
    u8 normal[3]; /* 0x04 red, green, blue */
    u8 color[3]; /* 0x07 the same of the hit; 0: this part stays as it is */
    u8 pad_A[2];
    s16 in_ticks; /* 0x0C how long it takes */
    s16 out_ticks; /* 0x0E */
} ColorFade;

#endif /* STRUCTS_COLOR_FADE_H */
