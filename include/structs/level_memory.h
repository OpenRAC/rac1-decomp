#ifndef STRUCTS_LEVEL_MEMORY_H
#define STRUCTS_LEVEL_MEMORY_H

#include "common.h"

/* How the memory behind the program is divided (level_resource_buffers, and lvl_resource_buffers in the levels).
   InitMemSlots sets it up. */
typedef struct LevelMemory {
    s32 start; /* 0x00 */
    s32 draw_lists[2]; /* 0x04 one is drawn while the other is filled */
    s32 hud; /* 0x0C */
    s32 class_buffers; /* 0x10 two buffers for the mobys that the menu shows */
    u8 *assets; /* 0x14 the file of the level, unpacked */
    s32 assets_end; /* 0x18 */
    s32 end; /* 0x1C end of everything that the level uses */
    s32 debug[3]; /* 0x20 past the memory of a normal PS2 */
} LevelMemory;

#endif /* STRUCTS_LEVEL_MEMORY_H */
