#ifndef STRUCTS_MOBY_ARRAY_H
#define STRUCTS_MOBY_ARRAY_H

#include "common.h"
#include "structs/moby.h"

/* The array of mobys that is in use. Other files declare each address by its own name. */
typedef struct MobyArrayInUse {
    Moby *start; /* 0x00 */
    Moby *level_end; /* 0x04 level_mobys_end */
    Moby *last; /* 0x08 moby_array_last */
    void *updated; /* 0x0C updated_mobys: not swapped */
    void *memory_end; /* 0x10 level_moby_memory_end */
} MobyArrayInUse;

/* The array that waits */
typedef struct MobyArrayWaiting {
    Moby *start; /* 0x00 */
    Moby *level_end; /* 0x04 */
    Moby *last; /* 0x08 */
    void *memory_end; /* 0x0C */
} MobyArrayWaiting;

#endif /* STRUCTS_MOBY_ARRAY_H */
