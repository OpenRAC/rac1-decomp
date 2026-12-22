/* Novalis (level 1): one small function that birdbot_update calls. */
#include "common.h"
#include "include_asm.h"
#include "structs/moby.h"

LINKER_REMNANT("asm/overlays", func_L01_0026FFC0);

/* Sets the two heights of a moby to 0.2 below and above `value`, which is the ground under it (assumed: they limit
   where its shadow falls). */
void set_moby_height_range_around(char *arg, float value) {
    ((Moby *)arg)->height_min = value - 0.2f;
    ((Moby *)arg)->height_max = value + 0.2f;
}
