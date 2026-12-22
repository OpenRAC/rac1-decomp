#ifndef STRUCTS_LEVEL_MEMORY_H
#define STRUCTS_LEVEL_MEMORY_H

#include "common.h"

/* How the memory behind the program is divided (level_resource_buffers, and lvl_resource_buffers in the levels).
   InitMemSlots sets it up. */
typedef struct LevelMemory {
    s32 start; /* 0x00 */
    s32 draw_lists[2]; /* 0x04 one is drawn while the other is filled */
    s32 hud; /* 0x0C */
    s32 class_buffers; /* 0x10 two buffers for classes that are not in the level all the time, such as the weapons
                             that the menu and the vendor show (select_world_object_resource_tables) */
    u8 *assets; /* 0x14 the file of the level, unpacked */
    s32 assets_end; /* 0x18 */
    s32 end; /* 0x1C end of everything that the level uses */
    s32 debug[3]; /* 0x20 past the memory of a normal PS2 */
} LevelMemory;

#define MEMORY_START(end_of_program) ((int)(end_of_program) & 0xFFFFC000) /* a multiple of 16384 */
#define BOOT_CHAIN_SIZE 0x160000 /* a draw list, until select_level_vu_chain sets the size for each level */
#define BOOT_ARCHIVE_OFFSET (2 * BOOT_CHAIN_SIZE) /* where InitOnce leaves the BootArchive, behind the draw lists */

#endif /* STRUCTS_LEVEL_MEMORY_H */
