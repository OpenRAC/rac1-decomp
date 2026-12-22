#ifndef STRUCTS_PATH_H
#define STRUCTS_PATH_H

#include "common.h"
#include "structs/vector.h"

/* A path of the level: points joined by straight pieces. */
typedef struct LevelPath {
    s32 count;
    s32 pad04[3];
    /* 0x10 count of them. w is the length of the piece that starts here; until the camera starts it can be a field of
       view in degrees (0 for none). In a path that is a wall it is not 0 where the wall stands: a floor button sets it
       to 0 (FloorButtonVars.wall_mark). On Rilgar also: how far a scenery ship leans at the point, -1 in the first one
       until that is worked out; on the way round of the hoverboard race the number of the branch that starts there, 0
       for none; and on such a branch 1 where the jump starts and 2 where it lands. Some mobys of Hoven, Gaspar and
       Pokitaru read other marks from it. */
    Vec4A points[1];
} LevelPath;

/* Something on its way along a path. */
typedef struct PathWalk {
    s32 point; /* 0x00: the point it comes from, or goes to */
    s8 state; /* 0x04: the way it goes: below 0 backwards; most add it to `point` for the next one, so 1 or -1 */
    u8 started; /* 0x05: 0 at the start, then 2 */
    s32 unk_08; /* 0x08: only set to 0 */
    f32 distance; /* 0x0C: to `point` when it started */
    LevelPath *path; /* 0x10 */
    s32 path_number; /* 0x14: in the paths of the level */
    f32 yaw; /* 0x18: to `point` when it started */
    s32 unk_1C; /* 0x1C: only set to 0 */
} PathWalk;

#endif /* STRUCTS_PATH_H */
