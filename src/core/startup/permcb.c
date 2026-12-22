#include "common.h"
#include "ee_timer.h"
#include "callees.h"
#include "structs/misc.h"

/*
 * permcb.cpp (0x12F308-0x12F348): the game's own V-sync callback. InitOnce, bmain.c, space.c and the cutscenes give it
 * to sceGsSyncVCallback. Name from the NTSC split.
 */

/* The three counters are 64-bit. EE_TIMER1_COUNT is the count of the EE's timer 1 (0x10000800). */
extern long frm_clock_time MACRO_ADDR;
extern long frm_vsync_cnt MACRO_ADDR;
extern long frm_vsync_time MACRO_ADDR;

/* VSync interrupt: counts the V-syncs and keeps the time of this one. */
int vsync_callback(void) {
    frm_vsync_cnt++;
    frm_vsync_time = frm_clock_time + (unsigned int)EE_TIMER1_COUNT;
    return 0;
}
