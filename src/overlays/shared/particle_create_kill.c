/* The level's own copy of the code that gets and frees a particle, and the update of one type. A particle has 64 bytes;
   there is room for 2048 of them, and particle_slot_bitmap has a bit for each one that is used. Its second half, from
   0x100 on, has a bit for those that might be given away when all are used, but nothing sets one here. Starts at
   0x00268760 (was pad_00268760.c). */
#include "common.h"
#include "include_asm.h"

/* create_part2(type, 0): a free particle, or 0 when all are used. Dead: the code that would then give one away again;
   a jump goes past it.
   BUG: it sets the first 16 bytes to 0 once and the next 16 three times, so the other 32 keep old values. */
ASM_FUNC("asm/overlays", func_L00_00268760);

/* KillPart(particle): frees it. */
ASM_FUNC("asm/overlays", func_L00_002688A8);

/* update_growing_particle(particle), type 22 (spawn_growing_particle makes it): flies, falls, grows, and goes from one
   colour to the other; it fades out in its last 8 frames. */
ASM_FUNC("asm/overlays", func_L00_002689B0);
/* Not a function: the code above jumps here at the end of the life, and this calls KillPart. */
INCLUDE_ASM("asm/overlays", func_L00_00268A88);
