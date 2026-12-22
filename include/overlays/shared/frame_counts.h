#ifndef OVERLAYS_SHARED_FRAME_COUNTS_H
#define OVERLAYS_SHARED_FRAME_COUNTS_H

/* A level has its own copies of the scaling functions of fastfunc.c. They differ only in the number that they read, so
   the project gives them one symbol. All level code calls the copies for inv_frame_scale (1 at 60 Hz, 1 / 1.2 at 50):
   scale_ticks(n) in a level is what scale_game_frame_count(n) is in the main program, and scale_frames(x) is the same
   without the rounding. A time in ticks of 1/60 second becomes a number of frames that lasts as long at 50 Hz. */
#include "asm_functions/executable.h"

#define scale_frames scale_by_frame_scale_sq /* x * inv_frame_scale */

#endif /* OVERLAYS_SHARED_FRAME_COUNTS_H */
