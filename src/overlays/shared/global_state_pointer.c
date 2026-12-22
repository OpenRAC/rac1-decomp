/* The game mode under a message. Starts at 0x002016D0 (was framebuf_002016D0.c). */
#include "common.h"
#include "include_asm.h"

extern int freeze_mode_before;

/* Which game mode (enum GameMode) stopped for the message that is open now, so that its picture can be drawn behind the
   message. The name comes from a caller that then draws the debug profiler; it is no debug mode. */
int get_mode_before_message(void) {
    return freeze_mode_before;
}
