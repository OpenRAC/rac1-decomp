#ifndef EE_TIMER_H
#define EE_TIMER_H

/* Timer 1 of the EE. The game sets it to 0 at the start of a frame, so it tells how long the frame has taken. */
#define EE_TIMER1_COUNT (*(volatile int *)0x10000800)
#define EE_TIMER1_MODE (*(volatile int *)0x10000810)
#define EE_TIMER_RUN_SLOW 130 /* on, one step for each 256 of the bus */

/* One frame in these units. */
#define FRAME_TICKS_50HZ 11520
#define FRAME_TICKS_60HZ 9600

#endif /* EE_TIMER_H */
