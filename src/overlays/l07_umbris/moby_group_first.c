/* Level 07 (Umbris): a question about a group of mobys. Starts at 0x00282EB0 (was mobyutil_00282EB0.c). */
#include "common.h"
#include "include_asm.h"
#include "overlays/shared/moby_ground_collision.h"

/* 1 when `moby` (an address) is the first one of its group. The water tiles use it: the first one gives its command to
   the others (WaterPlateUpdate). With `all`, mobys that are gone (Moby.state from
   128 on) count too, with `only_gone` as well just those. */
int is_first_moby_in_group(int moby, int group, int all, int only_gone) {
    int first;
    get_first_moby_in_group(&first, group, all, only_gone);
    return first == moby;
}
