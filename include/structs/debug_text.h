#ifndef STRUCTS_DEBUG_TEXT_H
#define STRUCTS_DEBUG_TEXT_H

#include "common.h"

/* A text to draw at the end of the frame. */
typedef struct DebugText {
    s32 x;
    s32 y;
    s32 color;
    char *text; /* its own copy */
} DebugText;

#endif /* STRUCTS_DEBUG_TEXT_H */
