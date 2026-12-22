/*
 * The shadows of mobys, in assembly: outlines of spheres and capsules on the ground, drawn as strips.
 *
 * shadowproc.cpp in the original source; text 0x228A58-0x229C08. Name and boundary from the NTSC split of this
 * game, mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* build_shadow_command_stream: for each moby on the shadow list of moby_proc, writes what draw_shadow_volumes reads:
   from which height to which the shadow goes, the direction of its light, and the balls and capsules it is made of, at
   the places of the joints. 0 after the last one. */
ASM_FUNC("asm/handwritten/text", func_00228A58);

/* project_shadow_lines_to_screen(lines, count, clip): moves the lines of a shadow in the scratchpad from the level to
   the screen. */
ASM_FUNC("asm/handwritten/text", func_00228D20);

/* build_shadow_sphere_outline(part): the outline of a ball as the light sees it, a closed ring. Leaves a line for each
   point of it in the scratchpad: the point, and the point moved along the light. */
ASM_FUNC("asm/handwritten/text", func_00229098);

/* build_shadow_capsule_outline(part): the same for a capsule, two balls with a tube between them: half a ring at each
   end. When one ball hides the other, only the ring of that one. */
ASM_FUNC("asm/handwritten/text", func_002291E8);

/* stretch_shadow_lines_to_heights(first, second): moves the ends of each line in the scratchpad along the line,
   to the heights in the z of the two. */
ASM_FUNC("asm/handwritten/text", func_00229838);

/* emit_shadow_volume_side(kind, colour): writes the sides of the volume that face one way, as strips, and the end
   that does too, into the packet. */
ASM_FUNC("asm/handwritten/text", func_002298B0);
