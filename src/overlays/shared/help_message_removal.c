/* Two functions that have nothing to do with each other: one takes a help message away, the other runs all mobys of
   the level for a frame. */
#include "common.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "game/ui/hud.h"
#include "asm_functions/shared_levels.h"

/* The help message that shows for some time: the number of the one that asked for it, the frames that are left, and its
   HUD element (-1 none). */
extern int level_help_message_owner MACRO_ADDR;
extern int help_message_frames_left MACRO_ADDR;
extern int timed_hud_handle MACRO_ADDR;

/* Takes the timed help message away if the one with this number asked for it. Returns 1 when it did. */
int remove_help_message_for_selector(int owner) {
    if (level_help_message_owner == owner) {
        if (timed_hud_handle != -1) {
            help_message_frames_left = 0;
            level_help_message_owner = 0;
            remove_hud_item(timed_hud_handle);
            timed_hud_handle = -1;
            return 1;
        }
    }
    return 0;
}

extern int active_mobies; /* a list of mobys that ends with 0, for weapons and traps; it starts empty in each frame */
extern Moby *updated_mobys MACRO_ADDR;
extern Moby *moby_array_start MACRO_ADDR;

/* Runs all mobys for a frame: puts the ones that want it in a list (Moby.next), and then for each of them moves its
   animation on, calls its update function and works out its matrix. The list is made first, so a moby that is made in
   this frame runs in the next one, and one that goes away meanwhile is only skipped (its state is then MOBY_GONE or
   more). */
void link_and_update_all_mobys(void) {
    Moby *moby;
    Moby *slot;
    Moby *last;
    unsigned char state;

    active_mobies = 0;
    updated_mobys = 0;

    slot = moby_array_start;
    last = 0;
    state = slot->state;
    if (state != MOBY_LIST_END) {
        do {
            if (!(state & MOBY_GONE)) {
                if (!(slot->flags & MOBY_NO_UPDATE)) {
                    if (last != 0)
                        last->next = slot;
                    else
                        updated_mobys = slot;
                    last = slot;
                }
            }
            slot++;
            state = slot->state;
        } while (state != MOBY_LIST_END);
    }
    if (last != 0)
        last->next = 0;

    moby = updated_mobys;
    if (moby != 0) {
        do {
            if ((signed char)moby->state >= 0) {
                if (!(moby->flags & MOBY_NO_ANIM)) {
                    MobyAnimAdvance(moby);
                }
                /* inline asm: hook call (beq/move/jal with empty slots). The original used inline asm here too: GCC
                   2.95 reorg leaves both slots empty only next to asm (see reorg.c stop_search_p). */
                {
                    int r;
                    __asm__ volatile("beq %1,$0,1f\n\tmove $4,%2\n\tjal $31,%1\n1:"
                                     : "=r"(r)
                                     : "r"(moby->update), "r"(moby)
                                     : "$4", "$31", "memory");
                }
                if (!(moby->flags & MOBY_NO_BOUNDS)) {
                    moby_build_matrix(moby);
                }
            }
            moby = moby->next;
        } while (moby != 0);
    }
}
