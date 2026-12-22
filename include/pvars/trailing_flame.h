#ifndef PVARS_TRAILING_FLAME_H
#define PVARS_TRAILING_FLAME_H

#include "structs/moby.h"

/* The flame at the back of a missile or at the muzzle of the Pyrocitor (MOBY_CLASS_TRAILING_FLAME). */
typedef struct TrailingFlameVars {
    s32 pad_00; /* 0x00 */
    s32 scroll; /* 0x04 how far its texture has moved, 0 to 4096 */
    Moby *parent; /* 0x08 */
    f32 size; /* 0x0C also how fast it turns */
} TrailingFlameVars;

#endif /* PVARS_TRAILING_FLAME_H */
