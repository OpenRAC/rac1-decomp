/* Memory at the end of the packets of a frame. Starts at 0x00203970 (was freeze_00203970.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/level_memory.h"

extern LevelMemory lvl_resource_buffers;
extern int lvl_vu_chain_buffer_size MACRO_ADDR;

#define MOST_BYTES 0x20000

/* Gives the last BYTES bytes of the two packets of a frame, one for each, and returns 0. For more than 128 KB it
   gives 0 twice and returns -1. The memory card uses them for its work: the copies of memcard_restore_new_game and
   memcard_update_state in the level call it. */
int get_vu_chain_tail_buffers(unsigned int bytes, int *first, int *second) {
    if (bytes > MOST_BYTES) {
        *first = 0;
        *second = 0;
        return -1;
    }
    *first = lvl_resource_buffers.draw_lists[0] + lvl_vu_chain_buffer_size - bytes;
    *second = lvl_resource_buffers.draw_lists[1] + lvl_vu_chain_buffer_size - bytes;
    return 0;
}

/* Another way to ask for memory, which always fails: gives 0 twice and returns -1. Nothing calls it. */
int vu_chain_tail_buffers_fail_stub(int unused_0, int unused_1, int *first, int unused_3, int *second) {
    *second = 0;
    *first = 0;
    return -1;
}
