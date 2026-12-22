#ifndef STRUCTS_BOLT_SOURCE_H
#define STRUCTS_BOLT_SOURCE_H

#include "common.h"

#define BOLT_SOURCES 64 /* in a level */

/* A row of bolt_source_stats: how many bolts came out of something in a level. Moby.bolt_source is
   the number of the row. */
typedef struct BoltSource {
    s16 save_id; /* 0x00 that of the moby plus 1; 0: the row is free */
    u16 bolts; /* 0x02 */
} BoltSource;

#endif /* STRUCTS_BOLT_SOURCE_H */
