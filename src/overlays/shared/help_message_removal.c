/* Shared level code following mobyutil: takes a help message away, and runs all mobys. Starts at 0x00265558 (was
   mobyutil_00265558.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "game/ui/hud.h"
#include "asm_functions/shared_levels.h"

extern int timed_hud_visible MACRO_ADDR;
extern int timed_hud_frames_left MACRO_ADDR;
extern int timed_hud_handle MACRO_ADDR;

/* Takes the timed help message away if it is the one with this number. Returns 1 when it did. */
int remove_help_message_for_selector(int message) {
    if (timed_hud_visible == message) {
        if (timed_hud_handle != -1) {
            timed_hud_frames_left = 0;
            timed_hud_visible = 0;
            remove_hud_item(timed_hud_handle);
            timed_hud_handle = -1;
            return 1;
        }
    }
    return 0;
}

extern int active_mobies;
extern Moby *suck_moby_list MACRO_ADDR;
extern Moby *moby_array_start MACRO_ADDR;

/* Runs all mobys for a frame: puts the ones that want it in a list, and then for each of them moves its animation on,
   calls its update function and works out its matrix. */
void link_and_update_all_mobys(void) {
    Moby *cur;
    Moby *m;
    Moby *prev;
    unsigned char state;

    active_mobies = 0;
    suck_moby_list = 0;

    m = moby_array_start;
    prev = 0;
    state = m->state;
    if (state != MOBY_LIST_END) {
        do {
            if (!(state & MOBY_GONE)) {
                if (!(m->flags & MOBY_NO_UPDATE)) {
                    if (prev != 0)
                        prev->next = m;
                    else
                        suck_moby_list = m;
                    prev = m;
                }
            }
            m++;
            state = m->state;
        } while (state != MOBY_LIST_END);
    }
    if (prev != 0)
        prev->next = 0;

    cur = suck_moby_list;
    if (cur != 0) {
        do {
            if ((signed char)cur->state >= 0) {
                if (!(cur->flags & MOBY_NO_ANIM)) {
                    MobyAnimAdvance(cur);
                }
                /* inline asm: hook call (beq/move/jal with empty slots). The original used inline asm here too: GCC
                   2.95 reorg leaves both slots empty only next to asm (see reorg.c stop_search_p). */
                {
                    int r;
                    __asm__ volatile("beq %1,$0,1f\n\tmove $4,%2\n\tjal $31,%1\n1:"
                                     : "=r"(r)
                                     : "r"(cur->update), "r"(cur)
                                     : "$4", "$31", "memory");
                }
                if (!(cur->flags & MOBY_NO_BOUNDS)) {
                    moby_build_matrix(cur);
                }
            }
            cur = cur->next;
        } while (cur != 0);
    }
}
