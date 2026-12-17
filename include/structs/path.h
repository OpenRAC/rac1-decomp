#ifndef STRUCTS_PATH_H
#define STRUCTS_PATH_H

#include "common.h"
#include "structs/vector.h"

/* A path of the level: points joined by straight pieces. */
typedef struct LevelPath {
    s32 count;
    s32 pad04[3];
    /* 0x10 count of them. w is the length of the piece that starts here; until the camera starts it can be a field of
       view in degrees (0 for none). */
    Vec4A points[1];
} LevelPath;

#endif /* STRUCTS_PATH_H */
