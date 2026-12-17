#ifndef STRUCTS_SPLINE_H
#define STRUCTS_SPLINE_H

#include "structs/vector.h"

/* A path through the level: rails, camera flights and the ways mobies walk. w of a point is the length from it to the
 * next one. */
typedef struct Spline {
    s32 count;      /* 0x00: number of points */
    u8 pad_04[12];
    Vec4 points[1]; /* 0x10 */
} Spline;

#endif /* STRUCTS_SPLINE_H */
